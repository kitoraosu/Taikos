#pragma once

#include "Beatmap.hpp"
#include <vector>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

class BeatmapDatabase {
public:
    static bool saveToDatabase(const fs::path& dbPath, const std::vector<Beatmap>& beatmaps);
    static bool loadFromDatabase(const fs::path& dbPath, std::vector<Beatmap>& outBeatmaps);
    static fs::path getDefaultDatabasePath();
};

