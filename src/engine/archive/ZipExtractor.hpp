#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

struct ZipExtractionLimits
{
    uint64_t maxArchiveSize = 512ull * 1024 * 1024;
    uint64_t maxFileSize = 512ull * 1024 * 1024;
    uint64_t maxTotalSize = 2ull * 1024 * 1024 * 1024;

    uint64_t maxCompressionRatio = 1000;

    uint32_t maxEntries = 10000;
    uint32_t maxPathLength = 240;
};

struct ZipProgress
{
    // Current archive (0-based index / total number of archives in the queue).
    uint64_t archiveIndex = 0;
    uint64_t archiveTotal = 0;
    std::string archiveName;

    // Progress inside the current archive.
    uint64_t filesProcessed = 0;
    uint64_t filesTotal = 0;
    uint64_t bytesProcessed = 0;
    uint64_t bytesTotal = 0;
};

// Returning false cancels the extraction.
using ZipProgressCallback = std::function<bool(const ZipProgress&)>;

struct ZipExtractionSummary
{
    uint64_t archivesFound = 0;
    uint64_t archivesExtracted = 0;
    uint64_t archivesFailed = 0;
    std::string lastError;
};

class ZipExtractor
{
public:
    // Extract one archive and any nested archives it contains.
    static bool extractOsz(
        const std::filesystem::path& archive,
        const std::filesystem::path& songsDirectory,
        std::string& error,
        const ZipExtractionLimits& limits = {},
        const ZipProgressCallback& progress = {}
    );

    // Extract every .osz/.zip lying at the root of Songs.
    // Failed archives are moved to Songs/failed/, successful ones are deleted.
    // Passing archives non-empty processes exactly those archives instead.
    static ZipExtractionSummary extractPendingArchives(
        const std::filesystem::path& songsDirectory,
        const ZipProgressCallback& progress = {},
        const ZipExtractionLimits& limits = {},
        const std::vector<std::filesystem::path>& archives = {}
    );
};
