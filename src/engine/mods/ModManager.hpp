#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <sstream>
#include <bitset>
#include <cmath>
#include <algorithm>

enum class Mod : uint8_t {
    // 0. Difficulty reduction
    Easy = 0,
    NoFail,
    HalfTime,
    Daycore,
    Half,
    NoFinishers,

    // 1. Difficulty increase
    HardRock,
    SuddenDeath,
    Perfect,
    DoubleTime,
    Nightcore,
    Hidden,
    Flashlight,
    Precise,
    GreatOrNothing,

    // 2. Automation and conversion
    Relax,
    Autoplay,
    Swap,
    Random,
    ConstantSpeed,
    Alternate,
    WindUp,
    WindDown,
    AllBig,
    OdOverride,

    // 3. Scroll speed tricks
    Accel,
    Brake,
    Wave,
    Pulse,
    Stutter,
    SvChaos,
    Crescendo,
    Drop,
    Gearbox,
    Roulette,
    Tact,

    // 4. SV experiments
    AntiSv,
    HyperSv,
    Even,
    Split,
    Swing,
    Leapfrog,
    Panic,
    Mercy,
    LagSpike,
    Moonwalk,
    SnapSpeed,

    // 5. Visual tricks
    Sudden,
    Blink,
    Blackout,
    Spotlight,
    Colorless,
    Memory,
    Decoy,
    Party,
    Overtime,
    Liar,
    Radar,
    Echo,

    // 6. Rails: the lane bent into a shape
    Zigzag,
    UTurn,
    Spiral,
    Loop,
    Elbow,
    Shapeshift,
    Snake,
    Maze,
    Crossfire,

    // 7. Playfield moves
    Mirror,
    Tilt,
    Spin,
    Mania,
    BarrelRoll,
    FlipFlop,
    Shatter,
    Cracked,
    Crumble,
    Portal,
    Multiverse,

    Count
};

struct ModGroupInfo {
    const char* name;
    uint32_t colorHex;
};

inline const ModGroupInfo MOD_GROUPS[8] = {
    { "REDUCTION",  0x86E05Aff },
    { "INCREASE",   0xEB452Cff },
    { "CONVERSION", 0x4FB4FFff },
    { "SCROLL",     0xFFD34Dff },
    { "SV LAB",     0xFF8A3Dff },
    { "VISUAL",     0xC77DFFff },
    { "RAILS",      0x5EE6C8ff },
    { "PLAYFIELD",  0xFF5FA2ff }
};

struct ModDefinition {
    Mod id;
    const char* acronym;
    const char* name;
    const char* desc;
    uint8_t group; // 0..7
    double multiplier;
};

inline const ModDefinition MOD_DEFS[static_cast<size_t>(Mod::Count)] = {
    // REDUCTION
    { Mod::Easy, "EZ", "Easy", "Wider timing windows (OD x0.5), slower notes, a kinder HP bar.", 0, 0.50 },
    { Mod::NoFail, "NF", "No Fail", "You can't fail, whatever the HP bar says.", 0, 0.50 },
    { Mod::HalfTime, "HT", "Half Time", "0.75x speed, same pitch.", 0, 0.30 },
    { Mod::Daycore, "DC", "Daycore", "0.75x speed, lower pitch.", 0, 0.30 },
    { Mod::Half, "HA", "Half Notes", "Streams lose their finest notes, on the beat. For learning hard maps.", 0, 0.50 },
    { Mod::NoFinishers, "NB", "No Finishers", "Big notes become normal ones.", 0, 0.90 },

    // INCREASE
    { Mod::HardRock, "HR", "Hard Rock", "Tighter windows (OD x1.4), much faster notes, a stricter HP bar.", 1, 1.06 },
    { Mod::SuddenDeath, "SD", "Sudden Death", "The first miss fails the play.", 1, 1.00 },
    { Mod::Perfect, "PF", "Perfect", "Anything but a GREAT fails the play.", 1, 1.00 },
    { Mod::DoubleTime, "DT", "Double Time", "1.5x speed, same pitch.", 1, 1.12 },
    { Mod::Nightcore, "NC", "Nightcore", "1.5x speed, higher pitch.", 1, 1.12 },
    { Mod::Hidden, "HD", "Hidden", "Notes fade out long before they reach the drum.", 1, 1.06 },
    { Mod::Flashlight, "FL", "Flashlight", "Only a circle around the drum is lit; it shrinks at 100 and 200 combo.", 1, 1.12 },
    { Mod::Precise, "PR", "Precise", "OD +2.0.", 1, 1.06 },
    { Mod::GreatOrNothing, "GN", "Great or Nothing", "An OK counts as a miss (but doesn't fail you).", 1, 1.04 },

    // CONVERSION
    { Mod::Relax, "RX", "Relax", "Colours don't matter: any key hits any note.", 2, 1.00 },
    { Mod::Autoplay, "AT", "Autoplay", "Watch the map play itself.", 2, 1.00 },
    { Mod::Swap, "SW", "Swap", "Dons become kats and kats become dons.", 2, 1.00 },
    { Mod::Random, "RD", "Random", "Every note gets a random colour.", 2, 1.04 },
    { Mod::ConstantSpeed, "CS", "Constant Speed", "All notes scroll at one speed: no SV changes.", 2, 0.90 },
    { Mod::Alternate, "AL", "Alternate", "Hands must alternate; either may follow a finisher, drumroll or swell.", 2, 1.06 },
    { Mod::WindUp, "WU", "Wind Up", "The song speeds up from 1.0x to 1.5x of your speed.", 2, 1.06 },
    { Mod::WindDown, "WD", "Wind Down", "The song slows down from 1.0x to 0.75x of your speed.", 2, 0.85 },
    { Mod::AllBig, "AB", "All Big", "Every don and kat is a big note.", 2, 1.02 },
    { Mod::OdOverride, "OU", "OD Override", "Play at the OD you pick, 0 to 10.", 2, 1.00 },

    // SCROLL
    { Mod::Accel, "AC", "Accel", "Notes start slow and rush in near the drum.", 3, 1.04 },
    { Mod::Brake, "BR", "Brake", "Notes fly in fast and brake near the drum.", 3, 1.04 },
    { Mod::Wave, "WV", "Wave", "Note speed swells and falls along the song.", 3, 1.02 },
    { Mod::Pulse, "PU", "Pulse", "Notes jump forward on every beat.", 3, 1.04 },
    { Mod::Stutter, "ST", "Stutter", "Notes freeze for half a beat, then catch up.", 3, 1.06 },
    { Mod::SvChaos, "CH", "SV Chaos", "Every note gets its own speed (+-30%): they overtake each other.", 3, 1.08 },
    { Mod::Crescendo, "CC", "Crescendo", "Notes speed up steadily over the map, from 0.8x to 1.6x.", 3, 1.04 },
    { Mod::Drop, "DR", "Drop", "Notes freeze two beats before every kiai, then slam in 1.4x faster.", 3, 1.04 },
    { Mod::Gearbox, "GB", "Gearbox", "Every beat of a bar shifts up a gear (+15%); next bar starts over.", 3, 1.04 },
    { Mod::Roulette, "RL", "Roulette", "Every 4 bars a random speed (0.5x-2x).", 3, 1.06 },
    { Mod::Tact, "TC", "Tact", "Notes crawl through each bar, then rush to where they belong.", 3, 1.06 },

    // SV LAB
    { Mod::AntiSv, "AS", "Anti-SV", "Speed changes are inverted: 2x becomes 0.5x.", 4, 1.04 },
    { Mod::HyperSv, "HS", "Hyper SV", "Speed changes are exaggerated: 1.5x becomes 2.25x.", 4, 1.06 },
    { Mod::Even, "EV", "Even", "Notes are evenly spaced: bursts fly in fast, slow parts crawl.", 4, 1.08 },
    { Mod::Split, "SL", "Split", "Dons are 20% faster and kats 15% slower: colours overtake each other.", 4, 1.06 },
    { Mod::Swing, "SG", "Swing", "Notes on the beat are faster, notes between beats slower.", 4, 1.04 },
    { Mod::Leapfrog, "LF", "Leapfrog", "Every other note is faster: pairs swap places on the way in.", 4, 1.06 },
    { Mod::Panic, "PN", "Panic", "Every miss makes notes 15% faster for 4 seconds; misses stack.", 4, 1.04 },
    { Mod::Mercy, "MC", "Mercy", "Every miss slows notes down for a few seconds.", 4, 0.90 },
    { Mod::LagSpike, "LG", "Lag Spike", "The lane freezes now and then, then skips ahead. Like a bad stream.", 4, 1.06 },
    { Mod::Moonwalk, "MW", "Moonwalk", "On every bar the notes slide backwards for a moment.", 4, 1.06 },
    { Mod::SnapSpeed, "SR", "Snap Speed", "Speed by rhythm: 1/3s slower, 1/6s faster, 1/8s a bit faster.", 4, 1.04 },

    // VISUAL
    { Mod::Sudden, "SU", "Sudden", "Notes only show up close to the drum.", 5, 1.06 },
    { Mod::Blink, "BL", "Blink", "Approaching notes vanish on the second half of every beat.", 5, 1.06 },
    { Mod::Blackout, "BO", "Blackout", "Kiai time turns the lights off: only the drum stays lit.", 5, 1.10 },
    { Mod::Spotlight, "SP", "Spotlight", "Flashlight whose circle breathes with the beat.", 5, 1.10 },
    { Mod::Colorless, "CL", "Colorless", "Dons and kats look the same. Play by ear and memory.", 5, 1.10 },
    { Mod::Memory, "MM", "Memory", "Notes are only shown for the first 15 seconds.", 5, 1.10 },
    { Mod::Decoy, "DY", "Decoy", "See-through fake notes fly in between real ones and vanish.", 5, 1.06 },
    { Mod::Party, "PY", "Party", "Everything flashy at once; notes pulse in cycling rainbow colors.", 5, 1.02 },
    { Mod::Overtime, "OT", "Overtime", "It's me.", 5, 1.00 },
    { Mod::Liar, "LI", "Liar", "Far off, triplets are spaced like 1/4s; real spacing shows near drum.", 5, 1.06 },
    { Mod::Radar, "RA", "Radar", "The lane is dark: a beam sweeps it and lights notes up as it passes.", 5, 1.06 },
    { Mod::Echo, "EC", "Echo", "Notes are grey; the next bar shows in colour under the lane.", 5, 1.06 },

    // RAILS
    { Mod::Zigzag, "ZZ", "Zigzag", "The lane zigzags across the screen.", 6, 1.02 },
    { Mod::UTurn, "UT", "U-Turn", "Notes come in along the top, make a U-turn and come back to drum.", 6, 1.04 },
    { Mod::Spiral, "SI", "Spiral", "The lane coils into a spiral; notes wind their way in.", 6, 1.06 },
    { Mod::Loop, "LP", "Loop", "The lane has a loop-the-loop in the middle.", 6, 1.04 },
    { Mod::Elbow, "EB", "Elbow", "Notes fall from top and turn into the lane at a corner.", 6, 1.02 },
    { Mod::Shapeshift, "SS", "Shapeshift", "Every few bars the lane bends into another rails shape.", 6, 1.06 },
    { Mod::Snake, "SK", "Snake", "Streams slither along the lane in a sine wave; 1/1 notes fly straight.", 6, 1.04 },
    { Mod::Maze, "MZ", "Maze", "The lane winds round corner after corner across the screen.", 6, 1.06 },
    { Mod::Crossfire, "XF", "Crossfire", "Drum sits in middle: kats from left, dons from right.", 6, 1.04 },

    // PLAYFIELD
    { Mod::Mirror, "MR", "Mirror", "The lane is flipped: notes come from the left.", 7, 1.02 },
    { Mod::Tilt, "TL", "Tilt", "The lane rocks from side to side with the beat.", 7, 1.02 },
    { Mod::Spin, "SN", "Spin", "The lane moves to middle and turns full circle every 24 seconds.", 7, 1.06 },
    { Mod::Mania, "MN", "Mania", "The lane stands up: notes fall down onto the drum.", 7, 1.02 },
    { Mod::BarrelRoll, "BA", "Barrel Roll", "Every kiai starts with a full 360-degree spin of the lane.", 7, 1.02 },
    { Mod::FlipFlop, "FF", "Flip Flop", "Every 8 bars the lane flips over to the other side.", 7, 1.04 },
    { Mod::Shatter, "SH", "Shatter", "The lane breaks into pieces that slide apart and back.", 7, 1.04 },
    { Mod::Cracked, "CK", "Cracked", "Every miss cracks the lane and knocks a piece out of line.", 7, 1.02 },
    { Mod::Crumble, "CR", "Crumble", "Hits knock pieces out of the lane; miss puts them back.", 7, 1.04 },
    { Mod::Portal, "PT", "Portal", "Notes dive into one portal and come out of another.", 7, 1.06 },
    { Mod::Multiverse, "MU", "Multiverse", "Multiple playfield lanes circle about.", 7, 1.12 }
};

class ModManager {
private:
    std::bitset<static_cast<size_t>(Mod::Count)> active;

public:
    ModManager() = default;

    static const ModDefinition& getDef(Mod m) {
        return MOD_DEFS[static_cast<size_t>(m)];
    }

    bool has(Mod m) const {
        size_t idx = static_cast<size_t>(m);
        return idx < active.size() && active.test(idx);
    }

    void clear() {
        active.reset();
    }

    std::vector<Mod> conflicts(Mod m) const {
        std::vector<Mod> list;
        switch (m) {
        case Mod::Easy: list.push_back(Mod::HardRock); break;
        case Mod::HardRock: list.push_back(Mod::Easy); break;
        case Mod::NoFail:
            list.push_back(Mod::SuddenDeath);
            list.push_back(Mod::Perfect);
            list.push_back(Mod::Relax);
            list.push_back(Mod::Autoplay);
            break;
        case Mod::SuddenDeath:
            list.push_back(Mod::NoFail);
            list.push_back(Mod::Perfect);
            list.push_back(Mod::Relax);
            list.push_back(Mod::Autoplay);
            break;
        case Mod::Perfect:
            list.push_back(Mod::NoFail);
            list.push_back(Mod::SuddenDeath);
            list.push_back(Mod::Relax);
            list.push_back(Mod::Autoplay);
            break;
        case Mod::HalfTime:
        case Mod::Daycore:
            list.push_back(Mod::DoubleTime);
            list.push_back(Mod::Nightcore);
            list.push_back(Mod::WindUp);
            list.push_back(Mod::WindDown);
            if (m == Mod::HalfTime) list.push_back(Mod::Daycore);
            else list.push_back(Mod::HalfTime);
            break;
        case Mod::DoubleTime:
        case Mod::Nightcore:
            list.push_back(Mod::HalfTime);
            list.push_back(Mod::Daycore);
            list.push_back(Mod::WindUp);
            list.push_back(Mod::WindDown);
            if (m == Mod::DoubleTime) list.push_back(Mod::Nightcore);
            else list.push_back(Mod::DoubleTime);
            break;
        case Mod::WindUp:
        case Mod::WindDown:
            list.push_back(Mod::HalfTime);
            list.push_back(Mod::Daycore);
            list.push_back(Mod::DoubleTime);
            list.push_back(Mod::Nightcore);
            if (m == Mod::WindUp) list.push_back(Mod::WindDown);
            else list.push_back(Mod::WindUp);
            break;
        case Mod::Relax:
            list.push_back(Mod::Autoplay);
            list.push_back(Mod::NoFail);
            list.push_back(Mod::SuddenDeath);
            list.push_back(Mod::Perfect);
            list.push_back(Mod::Alternate);
            break;
        case Mod::Autoplay:
            list.push_back(Mod::Relax);
            list.push_back(Mod::NoFail);
            list.push_back(Mod::SuddenDeath);
            list.push_back(Mod::Perfect);
            list.push_back(Mod::Alternate);
            break;
        case Mod::Alternate:
            list.push_back(Mod::Relax);
            list.push_back(Mod::Autoplay);
            break;
        case Mod::Swap: list.push_back(Mod::Random); break;
        case Mod::Random: list.push_back(Mod::Swap); break;
        case Mod::NoFinishers: list.push_back(Mod::AllBig); break;
        case Mod::AllBig: list.push_back(Mod::NoFinishers); break;
        case Mod::Accel: list.push_back(Mod::Brake); break;
        case Mod::Brake: list.push_back(Mod::Accel); break;
        case Mod::Pulse: list.push_back(Mod::Stutter); list.push_back(Mod::Tact); break;
        case Mod::Stutter: list.push_back(Mod::Pulse); list.push_back(Mod::Tact); break;
        case Mod::Tact: list.push_back(Mod::Pulse); list.push_back(Mod::Stutter); break;
        case Mod::Hidden: list.push_back(Mod::Sudden); list.push_back(Mod::Memory); list.push_back(Mod::Radar); break;
        case Mod::Sudden: list.push_back(Mod::Hidden); list.push_back(Mod::Memory); list.push_back(Mod::Radar); break;
        case Mod::Memory: list.push_back(Mod::Hidden); list.push_back(Mod::Sudden); list.push_back(Mod::Radar); break;
        case Mod::Flashlight: list.push_back(Mod::Spotlight); list.push_back(Mod::Radar); break;
        case Mod::Spotlight: list.push_back(Mod::Flashlight); list.push_back(Mod::Radar); break;
        case Mod::ConstantSpeed: list.push_back(Mod::AntiSv); list.push_back(Mod::HyperSv); break;
        case Mod::AntiSv: list.push_back(Mod::HyperSv); list.push_back(Mod::ConstantSpeed); break;
        case Mod::HyperSv: list.push_back(Mod::AntiSv); list.push_back(Mod::ConstantSpeed); break;
        case Mod::Panic: list.push_back(Mod::Mercy); break;
        case Mod::Mercy: list.push_back(Mod::Panic); break;
        case Mod::Cracked: list.push_back(Mod::Crumble); break;
        case Mod::Crumble: list.push_back(Mod::Cracked); break;
        // Mutual exclusion of unique rail shapes
        case Mod::Zigzag:
        case Mod::UTurn:
        case Mod::Spiral:
        case Mod::Loop:
        case Mod::Elbow:
        case Mod::Maze:
        case Mod::Shapeshift: {
            Mod shapes[] = { Mod::Zigzag, Mod::UTurn, Mod::Spiral, Mod::Loop, Mod::Elbow, Mod::Maze, Mod::Shapeshift };
            for (Mod s : shapes) if (s != m) list.push_back(s);
            break;
        }
        default: break;
        }
        return list;
    }

    bool incompatible(Mod m) const {
        if (has(m)) return false;
        auto cList = conflicts(m);
        for (Mod c : cList) {
            if (has(c)) return true;
        }
        return false;
    }

    void add(Mod m) {
        auto cList = conflicts(m);
        for (Mod c : cList) {
            remove(c);
        }
        active.set(static_cast<size_t>(m));
    }

    void remove(Mod m) {
        active.reset(static_cast<size_t>(m));
    }

    void toggle(Mod m) {
        if (has(m)) remove(m);
        else add(m);
    }

    double getMultiplier() const {
        double mult = 1.0;
        for (size_t i = 0; i < static_cast<size_t>(Mod::Count); ++i) {
            if (active.test(i)) {
                mult *= MOD_DEFS[i].multiplier;
            }
        }
        return mult;
    }

    // Standard osu! 32-bit flags for rosu-pp
    uint32_t getOsuStandardModsMask() const {
        uint32_t mask = 0;
        if (has(Mod::NoFail))      mask |= 1 << 0;
        if (has(Mod::Easy))        mask |= 1 << 1;
        if (has(Mod::Hidden))      mask |= 1 << 3;
        if (has(Mod::HardRock))    mask |= 1 << 4;
        if (has(Mod::SuddenDeath)) mask |= 1 << 5;
        if (has(Mod::DoubleTime))  mask |= 1 << 6;
        if (has(Mod::Relax))       mask |= 1 << 7;
        if (has(Mod::HalfTime))    mask |= 1 << 8;
        if (has(Mod::Nightcore))   mask |= (1 << 9) | (1 << 6); // NC implies DT
        if (has(Mod::Flashlight))  mask |= 1 << 10;
        if (has(Mod::Autoplay))    mask |= 1 << 11;
        if (has(Mod::Perfect))     mask |= (1 << 14) | (1 << 5); // PF implies SD
        return mask;
    }

    std::string getActiveModsLabel() const {
        std::string s;
        for (size_t i = 0; i < static_cast<size_t>(Mod::Count); ++i) {
            if (active.test(i)) {
                s += MOD_DEFS[i].acronym;
            }
        }
        return s;
    }

    std::string getModString() const {
        return getActiveModsLabel();
    }

    double getScoreMultiplier() const {
        return getMultiplier();
    }

    uint32_t getMask() const {
        return getOsuStandardModsMask();
    }

    uint32_t getRosuModsMask() const {
        return getOsuStandardModsMask();
    }

    float getSpeedRate() const {
        if (has(Mod::DoubleTime) || has(Mod::Nightcore)) return 1.5f;
        if (has(Mod::HalfTime) || has(Mod::Daycore)) return 0.75f;
        return 1.0f;
    }

    std::string toConfig() const {
        std::string s;
        for (size_t i = 0; i < static_cast<size_t>(Mod::Count); ++i) {
            if (active.test(i)) {
                if (!s.empty()) s += ",";
                s += MOD_DEFS[i].acronym;
            }
        }
        return s;
    }

    void fromConfig(const std::string& str) {
        clear();
        std::stringstream ss(str);
        std::string item;
        while (std::getline(ss, item, ',')) {
            // Trim
            while (!item.empty() && (item.front() == ' ' || item.front() == '\t')) item.erase(item.begin());
            while (!item.empty() && (item.back() == ' ' || item.back() == '\t')) item.pop_back();
            for (size_t i = 0; i < static_cast<size_t>(Mod::Count); ++i) {
                if (item == MOD_DEFS[i].acronym) {
                    add(static_cast<Mod>(i));
                    break;
                }
            }
        }
    }

    void shuffle(uint64_t seed) {
        clear();
        uint64_t rng = seed | 1;
        auto next = [&](uint32_t n) -> uint32_t {
            if (n == 0) return 0;
            rng ^= rng >> 12;
            rng ^= rng << 25;
            rng ^= rng >> 27;
            return static_cast<uint32_t>((rng * 0x2545F4914F6CDD1DULL >> 33) % n);
        };

        // Pick 2 to 4 mods from different categories
        int want = 2 + (next(3));
        std::vector<int> groups = { 0, 1, 2, 3, 4, 5, 6, 7 };
        for (size_t i = groups.size() - 1; i > 0; --i) {
            std::swap(groups[i], groups[next(static_cast<uint32_t>(i + 1))]);
        }

        int count = 0;
        for (int g : groups) {
            if (count >= want) break;
            std::vector<Mod> candidates;
            for (size_t i = 0; i < static_cast<size_t>(Mod::Count); ++i) {
                if (MOD_DEFS[i].group == g && !incompatible(static_cast<Mod>(i))) {
                    candidates.push_back(static_cast<Mod>(i));
                }
            }
            if (!candidates.empty()) {
                Mod chosen = candidates[next(static_cast<uint32_t>(candidates.size()))];
                add(chosen);
                count++;
            }
        }
    }
};
