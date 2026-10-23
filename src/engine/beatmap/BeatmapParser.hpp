#pragma once

#include "Beatmap.hpp"
#include <vector>
#include <optional>
#include <filesystem>

namespace fs = std::filesystem;

class BeatmapParser {
public:
    static std::optional<Beatmap> parseFile(const fs::path& osuFilePath);
    static std::vector<Beatmap> scanSongsDirectory(const fs::path& songsDir);
};

