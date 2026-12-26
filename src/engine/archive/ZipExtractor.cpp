#include "ZipExtractor.hpp"

#include "../filesystem/filesystem.hpp"

#include <zip.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <fstream>
#include <iterator>
#include <memory>
#include <set>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace
{
    constexpr size_t BUFFER_SIZE = 64 * 1024;
    constexpr uint32_t MAX_NESTED_DEPTH = 4;

    struct ZipDeleter
    {
        void operator()(zip_t* z) const noexcept
        {
            if (z)
                zip_discard(z);
        }
    };

    struct ZipFileDeleter
    {
        void operator()(zip_file_t* f) const noexcept
        {
            if (f)
                (void)zip_fclose(f);
        }
    };

    using ZipPtr = std::unique_ptr<zip_t, ZipDeleter>;
    using ZipFilePtr = std::unique_ptr<zip_file_t, ZipFileDeleter>;

    struct CancelException {};

    struct Entry
    {
        zip_uint64_t index;
        fs::path path;
        uint64_t size;
        bool directory;
    };

    struct ExtractionTarget
    {
        fs::path destination;
        fs::path prefix;
        std::vector<const Entry*> entries;
    };

    struct TempDirectoryGuard
    {
        fs::path path;

        ~TempDirectoryGuard()
        {
            std::error_code ec;
            fs::remove_all(path, ec);
        }
    };

    std::string lowerAscii(std::string value)
    {
        std::transform(
            value.begin(),
            value.end(),
            value.begin(),
            [](unsigned char c)
            {
                return static_cast<char>(std::tolower(c));
            }
        );

        return value;
    }

    [[noreturn]] void fail(const std::string& message)
    {
        throw std::runtime_error(message);
    }

    bool isArchiveFile(const fs::path& path)
    {
        const std::string ext = lowerAscii(pathToUtf8(path.extension()));
        return ext == ".osz" || ext == ".zip";
    }

    bool isOsuFile(const fs::path& path)
    {
        return lowerAscii(pathToUtf8(path.extension())) == ".osu";
    }

    size_t componentCount(const fs::path& path)
    {
        return static_cast<size_t>(std::distance(path.begin(), path.end()));
    }

    std::string firstComponent(const fs::path& path)
    {
        if (path.empty())
            return {};

        return pathToUtf8(*path.begin());
    }

    fs::path stripPrefix(const fs::path& path, const fs::path& prefix)
    {
        if (prefix.empty())
            return path;

        auto it = path.begin();
        auto prefixIt = prefix.begin();

        for (; prefixIt != prefix.end(); ++prefixIt, ++it)
        {
            if (it == path.end() || *it != *prefixIt)
                return {};
        }

        fs::path result;

        for (; it != path.end(); ++it)
            result /= *it;

        return result;
    }

    bool isReservedWindowsName(const std::string& name)
    {
        const auto dot = name.find('.');
        const auto base = lowerAscii(name.substr(0, dot));

        if (base == "con" || base == "prn" ||
            base == "aux" || base == "nul" ||
            base == "conin$" || base == "conout$")
        {
            return true;
        }

        if (base.size() == 4 &&
            (base.starts_with("com") || base.starts_with("lpt")) &&
            base[3] >= '1' && base[3] <= '9')
        {
            return true;
        }

        return false;
    }

    void validateComponent(const std::string& part)
    {
        if (part.empty() || part == "." || part == "..")
            fail("Invalid path component");

        if (part.back() == '.' || part.back() == ' ')
            fail("Trailing dot or space in filename");

        for (unsigned char c : part)
        {
            if (c < 32 || c == 127)
                fail("Control character in filename");

            switch (c)
            {
                case '<':
                case '>':
                case ':':
                case '"':
                case '|':
                case '?':
                case '*':
                    fail("Forbidden character in filename");
            }
        }

        if (isReservedWindowsName(part))
            fail("Reserved Windows filename");
    }

    fs::path validateZipPath(
        std::string name,
        bool& isDirectory,
        uint32_t maxLength
    )
    {
        if (name.empty() || name.size() > maxLength)
            fail("Invalid or excessively long ZIP path");

        // ZIP uses forward slashes.
        // Backslashes are rejected to prevent Windows path tricks.
        if (name.front() == '/' ||
            name.find('\\') != std::string::npos)
        {
            fail("Absolute or invalid ZIP path");
        }

        isDirectory = name.back() == '/';

        if (isDirectory)
            name.pop_back();

        if (name.empty())
            fail("Empty ZIP entry path");

        size_t start = 0;

        while (true)
        {
            const size_t end = name.find('/', start);

            const std::string part = name.substr(
                start,
                end == std::string::npos
                    ? std::string::npos
                    : end - start
            );

            validateComponent(part);

            if (end == std::string::npos)
                break;

            start = end + 1;
        }

        const fs::path result = fs::u8path(name);

        if (result.is_absolute() ||
            result.has_root_name() ||
            result.has_root_directory())
        {
            fail("ZIP path escaped destination");
        }

        return result;
    }

    std::string normalizedKey(const std::string& name)
    {
        std::string key;
        key.reserve(name.size());

        for (unsigned char c : name)
        {
            if (c >= 'A' && c <= 'Z')
                c = static_cast<unsigned char>(c + 32);

            key.push_back(static_cast<char>(c));
        }

        return key;
    }

    bool pathEntryExists(const fs::path& path)
    {
        std::error_code ec;
        const auto status = fs::symlink_status(path, ec);

        if (ec == std::errc::no_such_file_or_directory)
            return false;

        if (ec)
            fail("Cannot inspect path: " + ec.message());

        return status.type() != fs::file_type::not_found;
    }

    fs::path createTempDirectory(const fs::path& root)
    {
        static std::atomic_uint64_t counter{ 0 };

        const auto stamp =
            std::chrono::steady_clock::now()
                .time_since_epoch()
                .count();

        for (uint32_t i = 0; i < 128; ++i)
        {
            const auto id = counter.fetch_add(1);

            const fs::path candidate = root /
                (".taiko_extract_" +
                 std::to_string(stamp) + "_" +
                 std::to_string(id));

            std::error_code ec;

            if (fs::create_directory(candidate, ec))
                return candidate;

            if (ec && ec != std::errc::file_exists)
                fail("Cannot create temporary directory: " +
                     ec.message());
        }

        fail("Cannot allocate unique temporary directory");
    }

    fs::path uniquePath(const fs::path& directory, const fs::path& filename)
    {
        fs::path candidate = directory / filename;

        if (!pathEntryExists(candidate))
            return candidate;

        const std::string stem = pathToUtf8(filename.stem());
        const std::string ext = pathToUtf8(filename.extension());

        for (uint32_t i = 1; i < 10000; ++i)
        {
            candidate = directory / fs::u8path(
                stem + " (" + std::to_string(i) + ")" + ext
            );

            if (!pathEntryExists(candidate))
                return candidate;
        }

        fail("Cannot allocate unique archive name");
    }

    void moveToFailed(const fs::path& archive, const fs::path& songsDir)
    {
        const fs::path failedDir = songsDir / "failed";

        std::error_code ec;
        fs::create_directories(failedDir, ec);

        if (ec)
            fail("Cannot create Songs/failed/: " + ec.message());

        const fs::path target = uniquePath(failedDir, archive.filename());

        fs::rename(archive, target, ec);

        if (ec)
            fail("Cannot move archive to Songs/failed/: " + ec.message());
    }

    // Merge a fully extracted temp folder into an existing beatmap folder.
    // Existing files are never overwritten; only missing files are added.
    void mergeDirectory(const fs::path& from, const fs::path& to)
    {
        std::error_code ec;

        fs::create_directories(to, ec);

        if (ec || !fs::is_directory(to, ec))
            fail("Cannot create destination folder: " + ec.message());

        // Collect first: the tree is modified while files are moved.
        std::vector<std::pair<fs::path, bool>> files;

        for (
            fs::recursive_directory_iterator it(from, ec), end;
            !ec && it != end;
            it.increment(ec)
        )
        {
            if (ec)
                fail("Cannot walk extracted files: " + ec.message());

            files.push_back({ it->path(), it->is_directory(ec) });
        }

        for (const auto& item : files)
        {
            const fs::path relative =
                fs::relative(item.first, from, ec);

            if (ec)
                fail("Cannot resolve extracted file path");

            const fs::path destination = to / relative;

            if (item.second)
            {
                fs::create_directories(destination, ec);

                if (ec)
                    fail("Cannot create destination subdirectory");

                continue;
            }

            std::error_code typeEc;

            if (!fs::is_regular_file(item.first, typeEc) || typeEc)
                fail("Unexpected file type in extracted archive");

            std::error_code existsEc;

            if (fs::exists(destination, existsEc))
                continue; // Never replace an existing file.

            if (existsEc)
                fail("Cannot inspect destination file");

            fs::rename(item.first, destination, ec);

            if (ec)
            {
                fs::copy_file(
                    item.first,
                    destination,
                    fs::copy_options::skip_existing,
                    ec
                );

                if (ec)
                    fail("Cannot add missing file: " + ec.message());

                fs::remove(item.first, ec);
            }
        }
    }

    // Extract one archive. Nested archives are written into pendingDir and
    // returned in nestedArchives for the caller to process.
    bool extractOne(
        const fs::path& archivePath,
        const fs::path& songsDir,
        const fs::path& pendingDir,
        std::vector<fs::path>& nestedArchives,
        std::string& error,
        const ZipExtractionLimits& limits,
        const ZipProgressCallback& progress
    )
    {
        try
        {
            // =========================================
            // 1. Validate source archive
            // =========================================

            std::error_code ec;

            if (!fs::is_regular_file(archivePath, ec) || ec)
                fail("Archive is not a regular file");

            const uint64_t archiveSize =
                fs::file_size(archivePath, ec);

            if (ec)
                fail("Cannot read archive size");

            if (archiveSize > limits.maxArchiveSize)
                fail("Archive exceeds size limit");

            if (!fs::exists(songsDir, ec) ||
                !fs::is_directory(songsDir, ec))
            {
                ec.clear();
                fs::create_directories(songsDir, ec);

                if (ec || !fs::is_directory(songsDir, ec))
                    fail("Cannot access Songs directory");
            }

            // =========================================
            // 2. Open archive read-only
            // =========================================

            int openError = 0;

            const std::string archiveUtf8 =
                pathToUtf8(archivePath);

            ZipPtr zip(
                zip_open(
                    archiveUtf8.c_str(),
                    ZIP_RDONLY | ZIP_CHECKCONS,
                    &openError
                )
            );

            if (!zip)
            {
                fail("Cannot open ZIP archive. libzip error: " +
                     std::to_string(openError));
            }

            const zip_int64_t count =
                zip_get_num_entries(zip.get(), 0);

            if (count <= 0 ||
                static_cast<uint64_t>(count) > limits.maxEntries)
            {
                fail("Invalid entry count");
            }

            // =========================================
            // 3. Validate ALL entries before writing
            // =========================================

            std::vector<Entry> entries;
            entries.reserve(static_cast<size_t>(count));

            std::unordered_set<std::string> paths;
            uint64_t declaredTotal = 0;

            for (zip_uint64_t i = 0; i <
                 static_cast<zip_uint64_t>(count); ++i)
            {
                const char* rawName =
                    zip_get_name(zip.get(), i, ZIP_FL_ENC_GUESS);

                if (!rawName)
                    fail("Cannot read ZIP entry filename");

                std::string name(rawName);

                bool isDirectory = false;

                fs::path relativePath = validateZipPath(
                    name,
                    isDirectory,
                    limits.maxPathLength
                );

                const std::string key =
                    normalizedKey(name.back() == '/'
                        ? name.substr(0, name.size() - 1)
                        : name);

                if (!paths.insert(key).second)
                    fail("Duplicate ZIP entry path");

                zip_stat_t stat;
                zip_stat_init(&stat);

                if (zip_stat_index(
                    zip.get(),
                    i,
                    ZIP_FL_UNCHANGED,
                    &stat
                ) != 0)
                {
                    fail("Cannot read ZIP entry metadata");
                }

                constexpr zip_uint64_t requiredFlags =
                    ZIP_STAT_SIZE |
                    ZIP_STAT_COMP_SIZE |
                    ZIP_STAT_COMP_METHOD |
                    ZIP_STAT_ENCRYPTION_METHOD;

                if ((stat.valid & requiredFlags) != requiredFlags)
                    fail("Incomplete ZIP metadata");

                if (stat.encryption_method != ZIP_EM_NONE)
                    fail("Encrypted ZIP entries are not supported");

                if (stat.comp_method != ZIP_CM_STORE &&
                    stat.comp_method != ZIP_CM_DEFLATE)
                {
                    fail("Unsupported compression method");
                }

                zip_uint8_t opsys = 0;
                zip_uint32_t attributes = 0;

                if (zip_file_get_external_attributes(
                    zip.get(),
                    i,
                    ZIP_FL_UNCHANGED,
                    &opsys,
                    &attributes
                ) != 0)
                {
                    fail("Cannot inspect ZIP entry attributes");
                }

                if (opsys == ZIP_OPSYS_UNIX)
                {
                    const uint32_t mode = attributes >> 16;
                    const uint32_t type = mode & 0170000u;

                    if (type != 0 &&
                        type != 0100000u &&
                        type != 0040000u)
                    {
                        fail("Symlink or special file in archive");
                    }

                    if (type == 0040000u && !isDirectory)
                        fail("Invalid directory metadata");

                    if (type == 0100000u && isDirectory)
                        fail("Invalid file metadata");
                }

                if (isDirectory && stat.size != 0)
                    fail("Directory entry contains data");

                if (stat.size > limits.maxFileSize)
                    fail("File exceeds size limit");

                if (stat.size > 0)
                {
                    if (stat.comp_size == 0)
                        fail("Invalid compressed size");

                    if (limits.maxCompressionRatio > 0 &&
                        stat.comp_size <=
                            UINT64_MAX / limits.maxCompressionRatio &&
                        stat.size >
                            stat.comp_size * limits.maxCompressionRatio)
                    {
                        fail("Compression ratio exceeds limit");
                    }
                }

                if (!isDirectory)
                {
                    if (stat.size >
                        limits.maxTotalSize - declaredTotal)
                    {
                        fail("Archive exceeds total extraction limit");
                    }

                    declaredTotal += stat.size;
                }

                entries.push_back({
                    i,
                    std::move(relativePath),
                    stat.size,
                    isDirectory
                });
            }

            // =========================================
            // 4. Decide archive layout
            // =========================================

            std::set<std::string> topDirs;
            std::set<std::string> beatmapDirs;

            uint64_t rootFiles = 0;
            bool hasNestedArchives = false;

            for (const Entry& entry : entries)
            {
                if (entry.path.empty())
                    continue;

                const size_t components = componentCount(entry.path);
                const std::string first = firstComponent(entry.path);

                if (components == 1)
                {
                    if (!entry.directory)
                        rootFiles++;

                    continue;
                }

                topDirs.insert(first);

                if (!entry.directory &&
                    components == 2 &&
                    isOsuFile(entry.path))
                {
                    beatmapDirs.insert(first);
                }
            }

            for (const Entry& entry : entries)
            {
                if (!entry.directory && isArchiveFile(entry.path))
                    hasNestedArchives = true;
            }

            bool allTopDirsAreBeatmaps = !topDirs.empty();

            for (const std::string& dir : topDirs)
            {
                if (!beatmapDirs.count(dir))
                {
                    allTopDirsAreBeatmaps = false;
                    break;
                }
            }

            // Bundle: several beatmap folders and/or nested .osz/.zip files.
            const bool bundleMode =
                hasNestedArchives || allTopDirsAreBeatmaps;

            // Wrapper: one folder at the root that is not a plain beatmapset.
            const bool wrapperMode =
                !bundleMode &&
                topDirs.size() == 1 &&
                rootFiles == 0;

            std::string folderName;

            if (!bundleMode && !wrapperMode)
            {
                folderName = pathToUtf8(archivePath.stem());

                if (folderName.empty() ||
                    folderName.size() > limits.maxPathLength ||
                    folderName.find('/') != std::string::npos ||
                    folderName.find('\\') != std::string::npos)
                {
                    fail("Invalid archive filename");
                }

                validateComponent(folderName);
            }

            auto isNestedEntry = [](const Entry& entry)
            {
                return !entry.directory &&
                       isArchiveFile(entry.path);
            };

            std::vector<ExtractionTarget> targets;

            if (bundleMode)
            {
                for (const std::string& dir : beatmapDirs)
                {
                    ExtractionTarget target;
                    target.destination = songsDir / fs::u8path(dir);
                    target.prefix = fs::u8path(dir);

                    if (pathToUtf8(target.destination.filename()).size() >
                        limits.maxPathLength)
                    {
                        fail("Beatmap folder name is too long");
                    }

                    targets.push_back(std::move(target));
                }
            }
            else if (wrapperMode)
            {
                ExtractionTarget target;
                target.destination =
                    songsDir / fs::u8path(*topDirs.begin());
                target.prefix = fs::u8path(*topDirs.begin());

                targets.push_back(std::move(target));
            }

            // Everything else stays inside a folder named after the archive
            // so no data is lost.
            std::vector<const Entry*> leftovers;

            for (const Entry& entry : entries)
            {
                if (isNestedEntry(entry) || entry.path.empty())
                    continue;

                const std::string first = firstComponent(entry.path);

                bool addedToTarget = false;

                for (ExtractionTarget& target : targets)
                {
                    if (target.prefix.empty() ||
                        pathToUtf8(*target.prefix.begin()) != first)
                    {
                        continue;
                    }

                    target.entries.push_back(&entry);
                    addedToTarget = true;
                    break;
                }

                if (!addedToTarget)
                    leftovers.push_back(&entry);
            }

            if (!leftovers.empty())
            {
                std::string leftoversName = folderName;

                if (leftoversName.empty())
                {
                    leftoversName = pathToUtf8(archivePath.stem());

                    if (leftoversName.empty() ||
                        leftoversName.size() > limits.maxPathLength)
                    {
                        fail("Invalid archive filename");
                    }

                    validateComponent(leftoversName);
                }

                ExtractionTarget target;
                target.destination =
                    songsDir / fs::u8path(leftoversName);

                target.entries = std::move(leftovers);
                targets.push_back(std::move(target));
            }

            // =========================================
            // 5. Extract with progress + safety limits
            // =========================================

            ZipProgress stats;

            for (const Entry& entry : entries)
            {
                if (!entry.directory)
                    stats.filesTotal++;

                stats.bytesTotal += entry.size;
            }

            auto report = [&]()
            {
                ZipProgress current = stats;

                if (progress && !progress(current))
                    throw CancelException{};
            };

            report();

            std::array<char, BUFFER_SIZE> buffer{};
            uint64_t actualTotal = 0;
            uint64_t nextReportAt = 1024 * 1024;

            auto writeEntry = [&](
                const Entry& entry,
                const fs::path& outputPath
            )
            {
                ZipFilePtr input(
                    zip_fopen_index(
                        zip.get(),
                        entry.index,
                        ZIP_FL_UNCHANGED
                    )
                );

                if (!input)
                    fail("Cannot open ZIP entry");

                std::ofstream output(
                    outputPath,
                    std::ios::binary | std::ios::out
                );

                if (!output)
                    fail("Cannot create output file");

                uint64_t actualFile = 0;

                while (true)
                {
                    const zip_int64_t bytesRead =
                        zip_fread(
                            input.get(),
                            buffer.data(),
                            buffer.size()
                        );

                    if (bytesRead < 0)
                    {
                        fail(
                            std::string("ZIP read error: ") +
                            zip_file_strerror(input.get())
                        );
                    }

                    if (bytesRead == 0)
                        break;

                    const uint64_t bytes =
                        static_cast<uint64_t>(bytesRead);

                    if (bytes > limits.maxFileSize - actualFile ||
                        bytes > limits.maxTotalSize - actualTotal)
                    {
                        fail("Actual extraction size exceeds limit");
                    }

                    if (bytes > entry.size - actualFile)
                        fail("Actual size exceeds declared size");

                    output.write(
                        buffer.data(),
                        static_cast<std::streamsize>(bytesRead)
                    );

                    if (!output)
                        fail("Disk write error");

                    actualFile += bytes;
                    actualTotal += bytes;
                    stats.bytesProcessed += bytes;

                    if (stats.bytesProcessed >= nextReportAt)
                    {
                        report();
                        nextReportAt =
                            stats.bytesProcessed + 1024 * 1024;
                    }
                }

                if (actualFile != entry.size)
                    fail("Declared and actual file sizes differ");

                output.flush();

                if (!output)
                    fail("Cannot flush output file");

                output.close();

                if (!output)
                    fail("Cannot close output file");

                const int closeResult =
                    zip_fclose(input.release());

                if (closeResult != 0)
                    fail("ZIP entry close failed (possible CRC error)");

                stats.filesProcessed++;
                report();
            };

            // Nested archives (.osz/.zip inside .osz/.zip) are kept aside
            // and processed by the caller as normal archives.
            for (const Entry& entry : entries)
            {
                if (!isNestedEntry(entry))
                    continue;

                if (entry.size > limits.maxArchiveSize)
                    fail("Nested archive exceeds size limit");

                if (pendingDir.empty())
                    fail("Nested archive cannot be extracted here");

                const fs::path nestedPath =
                    uniquePath(pendingDir, entry.path.filename());

                writeEntry(entry, nestedPath);
                nestedArchives.push_back(nestedPath);
            }

            TempDirectoryGuard guard;

            if (!targets.empty())
                guard.path = createTempDirectory(songsDir);

            for (size_t i = 0; i < targets.size(); ++i)
            {
                const ExtractionTarget& target = targets[i];

                const fs::path targetTemp =
                    guard.path / (std::to_string(i));

                std::error_code mkdirEc;
                fs::create_directories(targetTemp, mkdirEc);

                if (mkdirEc)
                    fail("Cannot create extraction directory");

                for (const Entry* entryPtr : target.entries)
                {
                    const Entry& entry = *entryPtr;

                    const fs::path relative =
                        stripPrefix(entry.path, target.prefix);

                    if (relative.empty())
                        continue;

                    const fs::path outputPath =
                        targetTemp / relative;

                    if (entry.directory)
                    {
                        std::error_code dirEc;
                        fs::create_directories(outputPath, dirEc);

                        if (dirEc)
                            fail("Cannot create directory: " +
                                 dirEc.message());

                        continue;
                    }

                    std::error_code parentEc;
                    fs::create_directories(
                        outputPath.parent_path(),
                        parentEc
                    );

                    if (parentEc)
                        fail("Cannot create parent directory");

                    if (pathEntryExists(outputPath))
                        fail("Output path collision");

                    writeEntry(entry, outputPath);
                }

                mergeDirectory(targetTemp, target.destination);
            }

            error.clear();
            return true;
        }
        catch (const CancelException&)
        {
            error = "Cancelled";
            return false;
        }
        catch (const std::exception& e)
        {
            error = e.what();
            return false;
        }
    }
}

bool ZipExtractor::extractOsz(
    const fs::path& archive,
    const fs::path& songsDirectory,
    std::string& error,
    const ZipExtractionLimits& limits,
    const ZipProgressCallback& progress
)
{
    const auto summary = extractPendingArchives(
        songsDirectory,
        progress,
        limits,
        { archive }
    );

    error = summary.lastError;

    return summary.archivesFailed == 0 &&
           summary.archivesExtracted > 0;
}

ZipExtractionSummary ZipExtractor::extractPendingArchives(
    const fs::path& songsDirectory,
    const ZipProgressCallback& progress,
    const ZipExtractionLimits& limits,
    const std::vector<fs::path>& archives
)
{
    ZipExtractionSummary summary;

    std::error_code ec;

    if (!fs::exists(songsDirectory, ec) ||
        !fs::is_directory(songsDirectory, ec))
    {
        ec.clear();
        fs::create_directories(songsDirectory, ec);

        if (ec || !fs::is_directory(songsDirectory, ec))
        {
            summary.lastError = "Cannot access Songs directory";
            return summary;
        }
    }

    const fs::path pendingDir =
        songsDirectory / ".taiko_pending";

    TempDirectoryGuard pendingGuard{ pendingDir };

    fs::create_directories(pendingDir, ec);

    if (ec)
    {
        summary.lastError = "Cannot create pending directory";
        return summary;
    }

    // Never lose nested archives if extraction is cancelled or fails.
    auto salvagePending = [&]()
    {
        std::error_code walkEc;

        for (
            fs::directory_iterator it(
                pendingDir,
                fs::directory_options::skip_permission_denied,
                walkEc
            ),
            end;
            !walkEc && it != end;
            it.increment(walkEc)
        )
        {
            std::error_code statusEc;

            if (it->symlink_status(statusEc).type() !=
                fs::file_type::regular)
            {
                continue;
            }

            try
            {
                moveToFailed(it->path(), songsDirectory);
            }
            catch (const std::exception&)
            {
                // Keep the original file in place as a last resort.
            }
        }
    };

    struct QueueItem
    {
        fs::path path;
        uint32_t depth;
    };

    std::vector<QueueItem> queue;

    if (archives.empty())
    {
        for (
            fs::directory_iterator it(
                songsDirectory,
                fs::directory_options::skip_permission_denied,
                ec
            ),
            end;
            !ec && it != end;
            it.increment(ec)
        )
        {
            std::error_code statusEc;

            const auto status = it->symlink_status(statusEc);

            if (statusEc ||
                status.type() != fs::file_type::regular)
            {
                continue;
            }

            if (isArchiveFile(it->path()))
                queue.push_back({ it->path(), 0 });
        }

        std::sort(
            queue.begin(),
            queue.end(),
            [](const QueueItem& a, const QueueItem& b)
            {
                return pathToUtf8(a.path.filename()) <
                       pathToUtf8(b.path.filename());
            }
        );
    }
    else
    {
        for (const fs::path& archive : archives)
            queue.push_back({ archive, 0 });
    }

    summary.archivesFound =
        static_cast<uint64_t>(queue.size());

    size_t index = 0;

    while (index < queue.size())
    {
        const QueueItem item = queue[index];

        auto makeProgress = [&](size_t currentIndex)
        {
            return [&, currentIndex](const ZipProgress& p)
            {
                ZipProgress result = p;
                result.archiveIndex = currentIndex;
                result.archiveTotal = queue.size();
                result.archiveName =
                    pathToUtf8(item.path.filename());

                return progress ? progress(result) : true;
            };
        };

        if (item.depth >= MAX_NESTED_DEPTH)
        {
            summary.archivesFailed++;
            summary.lastError = "Nested archive depth limit exceeded";

            try
            {
                moveToFailed(item.path, songsDirectory);
            }
            catch (const std::exception& e)
            {
                summary.lastError +=
                    " | Could not move to failed: " +
                    std::string(e.what());
            }

            index++;
            continue;
        }

        std::string error;
        std::vector<fs::path> nested;

        const bool extracted = extractOne(
            item.path,
            songsDirectory,
            pendingDir,
            nested,
            error,
            limits,
            makeProgress(index)
        );

        if (!extracted)
        {
            if (error == "Cancelled")
            {
                salvagePending();
                break;
            }

            summary.archivesFailed++;
            summary.lastError = error;

            try
            {
                moveToFailed(item.path, songsDirectory);
            }
            catch (const std::exception& e)
            {
                summary.lastError +=
                    " | Could not move to failed: " +
                    std::string(e.what());
            }

            index++;
            continue;
        }

        summary.archivesExtracted++;

        // A successfully processed archive must not stay in Songs.
        std::error_code removeEc;
        fs::remove(item.path, removeEc);

        if (removeEc)
        {
            try
            {
                moveToFailed(item.path, songsDirectory);
            }
            catch (const std::exception& e)
            {
                summary.lastError +=
                    " | Could not remove archive: " +
                    std::string(e.what());
            }
        }

        for (const fs::path& nestedPath : nested)
            queue.push_back({ nestedPath, item.depth + 1 });

        index++;
    }

    // Includes archives discovered inside other archives.
    summary.archivesFound =
        static_cast<uint64_t>(queue.size());

    return summary;
}
