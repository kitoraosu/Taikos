#include "ScoreDatabase.hpp"
#include "../filesystem/filesystem.hpp"
#include <fstream>
#include <iostream>
#include <cstring>
#include <algorithm>

namespace {
    const char SCORE_MAGIC[8] = {'T', 'A', 'I', 'K', 'S', 'C', 'O', 'R'};
    const uint32_t SCORE_DB_VERSION = 1;

    void writeString(std::ostream& os, const std::string& str) {
        uint32_t len = static_cast<uint32_t>(str.size());
        os.write(reinterpret_cast<const char*>(&len), sizeof(len));
        if (len > 0) {
            os.write(str.data(), len);
        }
    }

    std::string readString(std::istream& is) {
        uint32_t len = 0;
        is.read(reinterpret_cast<char*>(&len), sizeof(len));
        if (!is || len == 0) return "";
        if (len > 1000000) return "";
        std::string s(len, '\0');
        is.read(&s[0], len);
        return s;
    }
}

fs::path ScoreDatabase::getDefaultDatabasePath() {
    return get_executable_path() / "scores.db";
}

bool ScoreDatabase::loadAllScores(const fs::path& path, std::vector<SavedScore>& outScores) {
    if (!fs::exists(path)) return false;

    std::ifstream is(path, std::ios::binary);
    if (!is.is_open()) return false;

    char magic[8];
    is.read(magic, 8);
    if (std::memcmp(magic, SCORE_MAGIC, 8) != 0) return false;

    uint32_t version = 0;
    is.read(reinterpret_cast<char*>(&version), sizeof(version));
    if (version != SCORE_DB_VERSION) return false;

    uint32_t count = 0;
    is.read(reinterpret_cast<char*>(&count), sizeof(count));

    outScores.clear();
    outScores.reserve(count);

    for (uint32_t i = 0; i < count; ++i) {
        SavedScore s;
        s.id = readString(is);
        s.beatmapPath = readString(is);
        s.beatmapTitle = readString(is);
        s.beatmapDiff = readString(is);
        s.playerName = readString(is);
        is.read(reinterpret_cast<char*>(&s.timestamp), sizeof(s.timestamp));
        s.dateFormatted = readString(is);

        is.read(reinterpret_cast<char*>(&s.totalScore), sizeof(s.totalScore));
        is.read(reinterpret_cast<char*>(&s.maxCombo), sizeof(s.maxCombo));
        is.read(reinterpret_cast<char*>(&s.count300), sizeof(s.count300));
        is.read(reinterpret_cast<char*>(&s.count100), sizeof(s.count100));
        is.read(reinterpret_cast<char*>(&s.countMiss), sizeof(s.countMiss));
        is.read(reinterpret_cast<char*>(&s.accuracy), sizeof(s.accuracy));
        is.read(reinterpret_cast<char*>(&s.pp), sizeof(s.pp));
        s.grade = readString(is);

        outScores.push_back(s);
    }
    return true;
}

bool ScoreDatabase::saveAllScores(const fs::path& path, const std::vector<SavedScore>& scores) {
    std::ofstream os(path, std::ios::binary | std::ios::trunc);
    if (!os.is_open()) return false;

    os.write(SCORE_MAGIC, 8);
    os.write(reinterpret_cast<const char*>(&SCORE_DB_VERSION), sizeof(SCORE_DB_VERSION));

    uint32_t count = static_cast<uint32_t>(scores.size());
    os.write(reinterpret_cast<const char*>(&count), sizeof(count));

    for (const auto& s : scores) {
        writeString(os, s.id);
        writeString(os, s.beatmapPath);
        writeString(os, s.beatmapTitle);
        writeString(os, s.beatmapDiff);
        writeString(os, s.playerName);
        os.write(reinterpret_cast<const char*>(&s.timestamp), sizeof(s.timestamp));
        writeString(os, s.dateFormatted);

        os.write(reinterpret_cast<const char*>(&s.totalScore), sizeof(s.totalScore));
        os.write(reinterpret_cast<const char*>(&s.maxCombo), sizeof(s.maxCombo));
        os.write(reinterpret_cast<const char*>(&s.count300), sizeof(s.count300));
        os.write(reinterpret_cast<const char*>(&s.count100), sizeof(s.count100));
        os.write(reinterpret_cast<const char*>(&s.countMiss), sizeof(s.countMiss));
        os.write(reinterpret_cast<const char*>(&s.accuracy), sizeof(s.accuracy));
        os.write(reinterpret_cast<const char*>(&s.pp), sizeof(s.pp));
        writeString(os, s.grade);
    }
    return true;
}

bool ScoreDatabase::addScore(const fs::path& path, const SavedScore& newScore) {
    std::vector<SavedScore> scores;
    loadAllScores(path, scores);
    scores.push_back(newScore);
    return saveAllScores(path, scores);
}

std::vector<SavedScore> ScoreDatabase::getScoresForBeatmap(const fs::path& path, const std::string& beatmapPath) {
    std::vector<SavedScore> allScores;
    loadAllScores(path, allScores);

    std::vector<SavedScore> matched;
    // Normalize target path comparison
    fs::path targetNorm = pathFromStored(beatmapPath).lexically_normal();

    for (const auto& s : allScores) {
        fs::path sNorm = pathFromStored(s.beatmapPath).lexically_normal();
        if (sNorm == targetNorm || s.beatmapPath == beatmapPath) {
            matched.push_back(s);
        }
    }

    // Sort by totalScore descending (then pp descending)
    std::sort(matched.begin(), matched.end(), [](const SavedScore& a, const SavedScore& b) {
        if (a.totalScore != b.totalScore) return a.totalScore > b.totalScore;
        return a.pp > b.pp;
    });

    return matched;
}
