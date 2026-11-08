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

void Beatmap::buildScrollTable() {
    scrollTable.clear();
    double sm = sliderMultiplier * 1.4; // TAIKO_VELOCITY_MULTIPLIER = 1.4

    if (timingPoints.empty()) {
        scrollTable.push_back({ 0.0, (sm * 100.0) / 500.0 });
        return;
    }

    // Stable sort timing points by time so file order is preserved for simultaneous points
    std::vector<TimingPoint> raw = timingPoints;
    std::stable_sort(raw.begin(), raw.end(), [](const TimingPoint& a, const TimingPoint& b) {
        return a.time < b.time;
    });

    double beat = 500.0;
    for (const auto& p : raw) {
        if (p.uninherited && p.beatLength > 0.0) {
            beat = p.beatLength;
            break;
        }
    }

    // Group timing points by timestamp (matching taiko-rs chunk_by)
    size_t i = 0;
    while (i < raw.size()) {
        int groupTime = raw[i].time;
        size_t j = i;
        double sv = 1.0;

        while (j < raw.size() && raw[j].time == groupTime) {
            if (raw[j].uninherited && raw[j].beatLength > 0.0) {
                beat = raw[j].beatLength;
            }
            if (!raw[j].uninherited && raw[j].beatLength < 0.0) {
                sv = -100.0 / raw[j].beatLength;
            }
            j++;
        }

        // Green line SV on a red line's ms wins over red line's 1x reset
        double clampedSv = std::max(sv, 0.01);
        double clampedBeat = std::max(beat, 1e-4);
        double velocity = (sm * 100.0 * clampedSv) / clampedBeat;

        scrollTable.push_back({ static_cast<double>(groupTime), velocity });
        i = j;
    }

    if (scrollTable.empty()) {
        scrollTable.push_back({ 0.0, (sm * 100.0) / std::max(beat, 1e-4) });
    }
}

double Beatmap::getSliderVelocityAt(double time) const {
    if (scrollTable.empty()) {
        double sm = sliderMultiplier * 1.4;
        return (sm * 100.0) / 500.0;
    }

    auto it = std::upper_bound(scrollTable.begin(), scrollTable.end(), time,
        [](double t, const ScrollPoint& sp) {
            return t < sp.time;
        });

    if (it == scrollTable.begin()) {
        return scrollTable.front().velocity;
    }
    return std::prev(it)->velocity;
}

void Beatmap::computeObjectVelocities() {
    calculateDifficultyVariables();
    buildScrollTable();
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
