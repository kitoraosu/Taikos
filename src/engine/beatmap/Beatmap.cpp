#include "Beatmap.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

static double mapDifficultyRange(double od, double min, double mid, double max) {
    if (od > 5.0)
        return mid + (max - mid) * (od - 5.0) / 5.0;
    if (od < 5.0)
        return mid - (mid - min) * (5.0 - od) / 5.0;
    return mid;
}

void Beatmap::calculateDifficultyVariables() {
    // Формулы хит-окон osu!taiko из HitObjectManagerTaiko.cs в osu!stable:
    hitWindow50  = mapDifficultyRange(overallDifficulty, 135.0, 95.0, 70.0);
    hitWindow100 = mapDifficultyRange(overallDifficulty, 120.0, 80.0, 50.0);
    hitWindow300 = mapDifficultyRange(overallDifficulty, 50.0, 35.0, 20.0);
}

double Beatmap::getBeatLengthAt(double time, bool allowMultiplier) const {
    if (timingPoints.empty()) return 600.0;

    int point = 0;
    int samplePoint = 0;

    // В точности как в Beatmap.cs:1301-1316 в osu!stable
    for (size_t i = 0; i < timingPoints.size(); ++i) {
        if (timingPoints[i].time <= time) {
            if (timingPoints[i].uninherited)
                point = static_cast<int>(i);
            else
                samplePoint = static_cast<int>(i);
        }
    }

    double mult = 1.0;
    if (allowMultiplier && samplePoint > point && timingPoints[samplePoint].beatLength < 0.0) {
        double clampedBl = std::clamp(-timingPoints[samplePoint].beatLength, 10.0, 1000.0);
        mult = clampedBl / 100.0;
    }

    double baseBl = timingPoints[point].beatLength;
    if (baseBl <= 0.0) baseBl = 600.0;

    return baseBl * mult;
}

double Beatmap::getBpmMultiplierAt(double time) const {
    if (timingPoints.empty()) return 1.0;

    int point = 0;
    int samplePoint = 0;

    for (size_t i = 0; i < timingPoints.size(); ++i) {
        if (timingPoints[i].time <= time) {
            if (timingPoints[i].uninherited)
                point = static_cast<int>(i);
            else
                samplePoint = static_cast<int>(i);
        }
    }

    if (samplePoint > point && timingPoints[samplePoint].beatLength < 0.0) {
        return std::clamp(-timingPoints[samplePoint].beatLength, 10.0, 1000.0) / 100.0;
    }

    return 1.0;
}

double Beatmap::getSliderVelocityAt(double time) const {
    // В osu!taiko sliderMultiplier умножается на 1.4f (HitObjectManagerTaiko.cs:88)
    double taikoSliderMultiplier = sliderMultiplier * 1.4;
    double bl = getBeatLengthAt(time, true);
    if (bl <= 0.0) bl = 600.0;

    // Скорость скролла ноты в пикселях за миллисекунду:
    // sv = (SliderScoringPointDistance * SliderTickRate) / bl = (100 * taikoSliderMultiplier) / bl
    double speedPxPerMs = (100.0 * taikoSliderMultiplier) / bl;
    return std::clamp(speedPxPerMs, 0.05, 10.0);
}

void Beatmap::computeObjectVelocities() {
    calculateDifficultyVariables();
    for (auto& obj : hitObjects) {
        obj.speed = getSliderVelocityAt(obj.time);
    }
}

int Beatmap::getFirstObjectTime() const {
    if (hitObjects.empty()) return 0;
    return hitObjects.front().time;
}

int Beatmap::getLastObjectTime() const {
    if (hitObjects.empty()) return 0;
    return hitObjects.back().endTime > 0 ? hitObjects.back().endTime : hitObjects.back().time;
}

std::string Beatmap::getDisplayTitle() const {
    std::ostringstream oss;
    std::string art = artist.empty() ? "Unknown Artist" : artist;
    std::string tit = title.empty() ? "Unknown Title" : title;
    std::string ver = version.empty() ? "Normal" : version;
    oss << art << " - " << tit << " [" << ver << "]";
    return oss.str();
}
