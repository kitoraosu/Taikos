#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include <cstdint>

namespace fs = std::filesystem;

struct SavedScore {
    std::string id;
    std::string beatmapPath;
    std::string beatmapTitle;
    std::string beatmapDiff;
    std::string playerName;
    uint64_t timestamp = 0;
    std::string dateFormatted;
    int totalScore = 0;
    int maxCombo = 0;
    int count300 = 0;
    int count100 = 0;
    int countMiss = 0;
    double accuracy = 0.0;
    double pp = 0.0;
    std::string grade = "D";
};

class ScoreDatabase {
public:
    static fs::path getDefaultDatabasePath();
    static bool loadAllScores(const fs::path& path, std::vector<SavedScore>& outScores);
    static bool saveAllScores(const fs::path& path, const std::vector<SavedScore>& scores);
    static bool addScore(const fs::path& path, const SavedScore& newScore);
    static std::vector<SavedScore> getScoresForBeatmap(const fs::path& path, const std::string& beatmapPath);
};
