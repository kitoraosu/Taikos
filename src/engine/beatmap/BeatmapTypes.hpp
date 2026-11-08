#pragma once

#include <cstdint>
#include <string>
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

enum class HitObjectType : uint8_t {
    Circle  = 1 << 0,
    Slider  = 1 << 1,
    Spinner = 1 << 3
};

enum class HitSoundFlags : uint8_t {
    None    = 0,
    Normal  = 1 << 0,
    Whistle = 1 << 1,
    Finish  = 1 << 2,
    Clap    = 1 << 3
};

inline HitSoundFlags operator|(HitSoundFlags a, HitSoundFlags b) {
    return static_cast<HitSoundFlags>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

inline HitSoundFlags operator&(HitSoundFlags a, HitSoundFlags b) {
    return static_cast<HitSoundFlags>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
}

enum class TaikoColor : uint8_t {
    Don, // Красная нота
    Kat  // Синяя нота
};

enum class Judgement : uint8_t {
    None,
    Miss,  // 0
    Good,  // 100
    Great  // 300
};

enum class TaikoKey : uint8_t {
    None     = 0,
    DonLeft  = 1 << 0,
    DonRight = 1 << 1,
    KatLeft  = 1 << 2,
    KatRight = 1 << 3
};

inline TaikoKey operator|(TaikoKey a, TaikoKey b) {
    return static_cast<TaikoKey>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

inline TaikoKey operator&(TaikoKey a, TaikoKey b) {
    return static_cast<TaikoKey>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
}

struct TimingPoint {
    int time = 0;              // мс
    double beatLength = 600.0; // длительность удара или множитель SV (если < 0)
    int meter = 4;
    int sampleSet = 0;
    int sampleIndex = 0;
    int volume = 100;
    bool uninherited = true;   // true = красный тайминг (BPM), false = зеленый тайминг (SV)
    int effects = 0;           // kiai и т.д.
};

struct ScrollPoint {
    double time = 0.0;
    double velocity = 1.0;     // px/ms
};

struct TaikoHitObject {
    int time = 0;              // мс начала
    int endTime = 0;           // мс окончания (для слайдера/спиннера)
    HitObjectType type = HitObjectType::Circle;
    HitSoundFlags soundFlags = HitSoundFlags::Normal;
    TaikoColor color = TaikoColor::Don;
    bool isBig = false;
    double speed = 1.0;        // Скорость скролла (px/ms)
    double length = 0.0;       // Для drumroll

    // Игровое состояние
    bool hit = false;
    bool hitSecond = false;    // Для Big нот (второй одновременный удар)
    Judgement judgement = Judgement::None;
    int hitOffset = 0;         // Смещение от идеального времени (ms)
};

struct TaikoScore {
    int count300 = 0;
    int count100 = 0;
    int countMiss = 0;
    int combo = 0;
    int maxCombo = 0;
    long long totalScore = 0;
    double pp = 0.0;

    double getAccuracy() const {
        int totalNotes = count300 + count100 + countMiss;
        if (totalNotes == 0) return 100.0;
        return (count300 * 300.0 + count100 * 150.0) / (totalNotes * 300.0) * 100.0;
    }

    std::string getGrade() const {
        double acc = getAccuracy();
        if (countMiss == 0 && count100 == 0) return "SS";
        if (countMiss == 0 && acc > 95.0) return "S";
        if (acc > 90.0 || (countMiss == 0 && acc > 80.0)) return "A";
        if (acc > 80.0) return "B";
        if (acc > 70.0) return "C";
        return "D";
    }
};

