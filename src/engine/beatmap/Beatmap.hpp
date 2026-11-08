#pragma once

#include "BeatmapTypes.hpp"
#include <string>
#include <vector>
#include <filesystem>

namespace fs = std::filesystem;

class Beatmap {
public:
    fs::path filePath;
    fs::path songDirectory;

    // [General]
    std::string audioFilename;
    std::string backgroundFilename;
    std::string videoFilename;
    std::string storyboardFilename; // .osb or .osu filename containing storyboard
    int videoOffset = 0;
    int audioLeadIn = 0;
    int previewTime = -1;
    int mode = 1; // 1 = Taiko

    // [Metadata]
    std::string title;
    std::string titleUnicode;
    std::string artist;
    std::string artistUnicode;
    std::string creator;
    std::string version; // Difficulty name

    // [Difficulty]
    float hpDrainRate = 5.0f;
    float circleSize = 2.0f;
    float overallDifficulty = 5.0f;
    float approachRate = 5.0f;
    float sliderMultiplier = 1.4f;
    float sliderTickRate = 1.0f;
    double starRating = 0.0;

    // Timing & Objects
    std::vector<TimingPoint> timingPoints;
    std::vector<TaikoHitObject> hitObjects;
    std::vector<ScrollPoint> scrollTable;

    // osu!stable Taiko хит-окна (± ms)
    double hitWindow300 = 35.0;
    double hitWindow100 = 80.0;
    double hitWindow50 = 95.0;

    // Методы расчета
    void calculateDifficultyVariables();
    void buildScrollTable();
    void computeObjectVelocities();

    double getBeatLengthAt(double time, bool allowMultiplier = true) const;
    double getBpmMultiplierAt(double time) const;
    double getSliderVelocityAt(double time) const;

    int getFirstObjectTime() const;
    int getLastObjectTime() const;

    std::string getDisplayTitle() const;
};
