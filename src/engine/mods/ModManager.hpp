#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <sstream>

enum class Mod : uint32_t {
    None         = 0,
    NoFail       = 1 << 0,
    Easy         = 1 << 1,
    Hidden       = 1 << 3,
    HardRock     = 1 << 4,
    SuddenDeath  = 1 << 5,
    DoubleTime   = 1 << 6,
    Relax        = 1 << 7,
    HalfTime     = 1 << 8,
    Nightcore    = 1 << 9,
    Flashlight   = 1 << 10,
    Autoplay     = 1 << 11,
    Perfect      = 1 << 14,
    // Taiko specific mods from taiko-rs
    Swap         = 1 << 16,
    Random       = 1 << 17
};

inline Mod operator|(Mod a, Mod b) {
    return static_cast<Mod>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

inline Mod operator&(Mod a, Mod b) {
    return static_cast<Mod>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
}

inline Mod operator~(Mod a) {
    return static_cast<Mod>(~static_cast<uint32_t>(a));
}

class ModManager {
private:
    uint32_t activeMods = 0;

public:
    ModManager() = default;

    bool has(Mod m) const {
        return (activeMods & static_cast<uint32_t>(m)) != 0;
    }

    void add(Mod m) {
        // Handle mutual exclusions
        if (m == Mod::Easy) {
            remove(Mod::HardRock);
        } else if (m == Mod::HardRock) {
            remove(Mod::Easy);
        } else if (m == Mod::DoubleTime) {
            remove(Mod::HalfTime);
        } else if (m == Mod::Nightcore) {
            remove(Mod::HalfTime);
            activeMods |= static_cast<uint32_t>(Mod::DoubleTime);
        } else if (m == Mod::HalfTime) {
            remove(Mod::DoubleTime);
            remove(Mod::Nightcore);
        } else if (m == Mod::SuddenDeath) {
            remove(Mod::Perfect);
        } else if (m == Mod::Perfect) {
            remove(Mod::SuddenDeath);
            activeMods |= static_cast<uint32_t>(Mod::SuddenDeath);
        } else if (m == Mod::Autoplay) {
            remove(Mod::Relax);
        } else if (m == Mod::Relax) {
            remove(Mod::Autoplay);
        }

        activeMods |= static_cast<uint32_t>(m);
    }

    void remove(Mod m) {
        if (m == Mod::DoubleTime) {
            activeMods &= ~static_cast<uint32_t>(Mod::Nightcore);
        } else if (m == Mod::SuddenDeath) {
            activeMods &= ~static_cast<uint32_t>(Mod::Perfect);
        }
        activeMods &= ~static_cast<uint32_t>(m);
    }

    void toggle(Mod m) {
        if (has(m)) {
            remove(m);
        } else {
            add(m);
        }
    }

    void clear() {
        activeMods = 0;
    }

    uint32_t getMask() const {
        return activeMods;
    }

    void setMask(uint32_t mask) {
        activeMods = mask;
    }

    float getSpeedRate() const {
        if (has(Mod::DoubleTime) || has(Mod::Nightcore)) return 1.5f;
        if (has(Mod::HalfTime)) return 0.75f;
        return 1.0f;
    }

    double getScoreMultiplier() const {
        if (has(Mod::Autoplay) || has(Mod::Relax)) return 0.0;

        double mult = 1.0;
        if (has(Mod::NoFail)) mult *= 0.5;
        if (has(Mod::Easy)) mult *= 0.5;
        if (has(Mod::HalfTime)) mult *= 0.3;
        if (has(Mod::HardRock)) mult *= 1.06;
        if (has(Mod::Hidden)) mult *= 1.06;
        if (has(Mod::DoubleTime) || has(Mod::Nightcore)) mult *= 1.12;
        if (has(Mod::Flashlight)) mult *= 1.12;

        return mult;
    }

    // Returns standard osu! mod bitmask for rosu-pp
    uint32_t getRosuModsMask() const {
        // Filter out Taiko-specific custom mods (bits >= 16)
        return activeMods & 0xFFFF;
    }

    std::string getModString() const {
        if (activeMods == 0) return "None";

        std::vector<std::string> mods;
        if (has(Mod::Autoplay)) mods.push_back("AT");
        if (has(Mod::Relax)) mods.push_back("RX");
        if (has(Mod::NoFail)) mods.push_back("NF");
        if (has(Mod::Easy)) mods.push_back("EZ");
        if (has(Mod::Hidden)) mods.push_back("HD");
        if (has(Mod::HardRock)) mods.push_back("HR");
        if (has(Mod::Perfect)) mods.push_back("PF");
        else if (has(Mod::SuddenDeath)) mods.push_back("SD");
        if (has(Mod::Nightcore)) mods.push_back("NC");
        else if (has(Mod::DoubleTime)) mods.push_back("DT");
        if (has(Mod::HalfTime)) mods.push_back("HT");
        if (has(Mod::Flashlight)) mods.push_back("FL");
        if (has(Mod::Swap)) mods.push_back("SW");
        if (has(Mod::Random)) mods.push_back("RD");

        std::ostringstream ss;
        for (size_t i = 0; i < mods.size(); ++i) {
            if (i > 0) ss << ",";
            ss << mods[i];
        }
        return ss.str();
    }
};
