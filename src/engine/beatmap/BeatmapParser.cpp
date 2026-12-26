#include "../archive/ZipExtractor.hpp"

#include "BeatmapParser.hpp"
#include "../filesystem/filesystem.hpp"
#include "../logger.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

static std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

static std::string getLowerExtension(const fs::path& path)
{
    std::string ext = pathToUtf8(path.extension());

    std::transform(
        ext.begin(),
        ext.end(),
        ext.begin(),
        [](unsigned char c)
        {
            return static_cast<char>(std::tolower(c));
        }
    );

    return ext;
}

std::optional<Beatmap> BeatmapParser::parseFile(const fs::path& osuFilePath) {
    std::ifstream file(osuFilePath);
    if (!file.is_open()) {
        return std::nullopt;
    }

    Beatmap beatmap;
    beatmap.filePath = osuFilePath;
    beatmap.songDirectory = osuFilePath.parent_path();

    std::string line;
    std::string currentSection;

    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line.rfind("//", 0) == 0) continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.length() - 2);
            continue;
        }

        if (currentSection == "Events") {
            if (line.rfind("0,0,", 0) == 0 || line.rfind("0,", 0) == 0) {
                auto parts = split(line, ',');
                if (parts.size() >= 3 && beatmap.backgroundFilename.empty()) {
                    std::string bg = parts[2];
                    if (!bg.empty() && bg.front() == '"') bg.erase(0, 1);
                    if (!bg.empty() && bg.back() == '"') bg.pop_back();
                    beatmap.backgroundFilename = trim(bg);
                }
            } else if (line.rfind("1,", 0) == 0 || line.rfind("Video,", 0) == 0) {
                auto parts = split(line, ',');
                if (parts.size() >= 3 && beatmap.videoFilename.empty()) {
                    try {
                        beatmap.videoOffset = std::stoi(parts[1]);
                    } catch (...) {
                        beatmap.videoOffset = 0;
                    }
                    std::string vid = parts[2];
                    if (!vid.empty() && vid.front() == '"') vid.erase(0, 1);
                    if (!vid.empty() && vid.back() == '"') vid.pop_back();
                    beatmap.videoFilename = trim(vid);
                }
            }
        } else if (currentSection == "General") {
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string key = trim(line.substr(0, colon));
                std::string val = trim(line.substr(colon + 1));
                if (key == "AudioFilename") beatmap.audioFilename = val;
                else if (key == "AudioLeadIn") {
                    try { beatmap.audioLeadIn = std::stoi(val); } catch (...) {}
                }
                else if (key == "PreviewTime") {
                    try { beatmap.previewTime = std::stoi(val); } catch (...) {}
                }
                else if (key == "Mode") {
                    try { beatmap.mode = std::stoi(val); } catch (...) {}
                }
            }
        } else if (currentSection == "Metadata") {
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string key = trim(line.substr(0, colon));
                std::string val = trim(line.substr(colon + 1));
                if (key == "Title") beatmap.title = val;
                else if (key == "TitleUnicode") beatmap.titleUnicode = val;
                else if (key == "Artist") beatmap.artist = val;
                else if (key == "ArtistUnicode") beatmap.artistUnicode = val;
                else if (key == "Creator") beatmap.creator = val;
                else if (key == "Version") beatmap.version = val;
            }
        } else if (currentSection == "Difficulty") {
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string key = trim(line.substr(0, colon));
                std::string val = trim(line.substr(colon + 1));
                try {
                    if (key == "HPDrainRate") beatmap.hpDrainRate = std::stof(val);
                    else if (key == "CircleSize") beatmap.circleSize = std::stof(val);
                    else if (key == "OverallDifficulty") beatmap.overallDifficulty = std::stof(val);
                    else if (key == "ApproachRate") beatmap.approachRate = std::stof(val);
                    else if (key == "SliderMultiplier") beatmap.sliderMultiplier = std::stof(val);
                    else if (key == "SliderTickRate") beatmap.sliderTickRate = std::stof(val);
                } catch (...) {}
            }
        } else if (currentSection == "TimingPoints") {
            std::vector<std::string> parts = split(line, ',');
            if (parts.size() >= 2) {
                TimingPoint tp;
                try {
                    tp.time = static_cast<int>(std::round(std::stod(parts[0])));
                    tp.beatLength = std::stod(parts[1]);
                    if (parts.size() >= 3) tp.meter = std::stoi(parts[2]);
                    if (parts.size() >= 4) tp.sampleSet = std::stoi(parts[3]);
                    if (parts.size() >= 5) tp.sampleIndex = std::stoi(parts[4]);
                    if (parts.size() >= 6) tp.volume = std::stoi(parts[5]);
                    if (parts.size() >= 7) tp.uninherited = (std::stoi(parts[6]) != 0);
                    if (parts.size() >= 8) tp.effects = std::stoi(parts[7]);
                    beatmap.timingPoints.push_back(tp);
                } catch (...) {}
            }
        } else if (currentSection == "HitObjects") {
            std::vector<std::string> parts = split(line, ',');
            if (parts.size() >= 5) {
                try {
                    int time = std::stoi(parts[2]);
                    int typeRaw = std::stoi(parts[3]);
                    int soundRaw = std::stoi(parts[4]);

                    TaikoHitObject obj;
                    obj.time = time;
                    obj.endTime = time;
                    obj.soundFlags = static_cast<HitSoundFlags>(soundRaw);

                    bool isWhistle = (soundRaw & 2) != 0;
                    bool isClap    = (soundRaw & 8) != 0;
                    bool isFinish  = (soundRaw & 4) != 0;

                    obj.isBig = isFinish;
                    obj.color = (isWhistle || isClap) ? TaikoColor::Kat : TaikoColor::Don;

                    if ((typeRaw & 1) != 0) {
                        obj.type = HitObjectType::Circle;
                    } else if ((typeRaw & 2) != 0) {
                        obj.type = HitObjectType::Slider;
                        if (parts.size() >= 8) {
                            try { obj.length = std::stod(parts[7]); } catch (...) {}
                        }
                    } else if ((typeRaw & 8) != 0) {
                        obj.type = HitObjectType::Spinner;
                        if (parts.size() >= 6) {
                            try { obj.endTime = std::stoi(parts[5]); } catch (...) {}
                        }
                    }

                    beatmap.hitObjects.push_back(obj);
                } catch (...) {}
            }
        }
    }

    if (beatmap.hitObjects.empty()) {
        return std::nullopt;
    }

    // Сортировка по времени
    std::sort(beatmap.timingPoints.begin(), beatmap.timingPoints.end(),
              [](const TimingPoint& a, const TimingPoint& b) {
                  if (a.time != b.time) return a.time < b.time;
                  return a.uninherited > b.uninherited; // uninherited первыми
              });

    std::sort(beatmap.hitObjects.begin(), beatmap.hitObjects.end(),
              [](const TaikoHitObject& a, const TaikoHitObject& b) {
                  return a.time < b.time;
              });

    beatmap.computeObjectVelocities();
    return beatmap;
}

std::vector<Beatmap> BeatmapParser::scanSongsDirectory(
    const fs::path& songsDir
)
{
    std::vector<Beatmap> maps;
    std::error_code ec;

    // =============================================
    // 1. Ensure Songs directory exists
    // =============================================

    if (!fs::exists(songsDir, ec) ||
        !fs::is_directory(songsDir, ec))
    {
        ec.clear();
        fs::create_directories(songsDir, ec);

        if (ec)
            return maps;
    }

    // =============================================
    // 2. Extract pending OSZ/ZIP archives
    // =============================================

    ZipExtractor::extractPendingArchives(songsDir);

    // =============================================
    // 3. Scan extracted .osu files
    // =============================================

    ec.clear();

    for (
        fs::recursive_directory_iterator it(
            songsDir,
            fs::directory_options::skip_permission_denied,
            ec
        ),
        end;
        !ec && it != end;
        it.increment(ec)
    )
    {
        const fs::path relative = fs::relative(it->path(), songsDir, ec);

        if (!relative.empty() &&
            *relative.begin() == fs::path("failed"))
        {
            it.disable_recursion_pending();
            continue;
        }

        std::error_code statusEc;

        const auto status = it->symlink_status(statusEc);

        if (statusEc ||
            status.type() != fs::file_type::regular)
        {
            continue;
        }

        if (getLowerExtension(it->path()) != ".osu")
            continue;

        auto bmap = parseFile(it->path());

        if (bmap.has_value())
        {
            // Taiko maps and standard maps converted to Taiko.
            if (bmap->mode == 1 || bmap->mode == 0)
            {
                maps.push_back(std::move(*bmap));
            }
        }
    }

    // =============================================
    // 4. Sort by Title
    // =============================================

    std::sort(
        maps.begin(),
        maps.end(),
        [](const Beatmap& a, const Beatmap& b)
        {
            return a.title < b.title;
        }
    );

    return maps;
}