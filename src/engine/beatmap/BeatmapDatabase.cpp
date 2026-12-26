#include "BeatmapDatabase.hpp"
#include "../filesystem/filesystem.hpp"
#include <fstream>
#include <iostream>
#include <cstring>

namespace {
    const char DB_MAGIC[8] = {'T', 'A', 'I', 'K', 'O', 'S', 'D', 'B'};
    const uint32_t DB_VERSION = 3;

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
        if (len > 1000000) return ""; // Sanity check
        std::string s(len, '\0');
        is.read(&s[0], len);
        return s;
    }
}

fs::path BeatmapDatabase::getDefaultDatabasePath() {
    return get_executable_path() / "songs.db";
}

bool BeatmapDatabase::saveToDatabase(const fs::path& dbPath, const std::vector<Beatmap>& beatmaps) {
    std::ofstream os(dbPath, std::ios::binary | std::ios::trunc);
    if (!os.is_open()) return false;

    // Header
    os.write(DB_MAGIC, 8);
    os.write(reinterpret_cast<const char*>(&DB_VERSION), sizeof(DB_VERSION));

    uint32_t count = static_cast<uint32_t>(beatmaps.size());
    os.write(reinterpret_cast<const char*>(&count), sizeof(count));

    for (const auto& bmap : beatmaps) {
        writeString(os, pathToUtf8(bmap.filePath));
        writeString(os, pathToUtf8(bmap.songDirectory));
        writeString(os, bmap.audioFilename);
        writeString(os, bmap.backgroundFilename);
        writeString(os, bmap.videoFilename);
        writeString(os, bmap.storyboardFilename);

        int32_t vidOffset = bmap.videoOffset;
        int32_t leadIn = bmap.audioLeadIn;
        int32_t preview = bmap.previewTime;
        int32_t mode = bmap.mode;

        os.write(reinterpret_cast<const char*>(&vidOffset), sizeof(vidOffset));
        os.write(reinterpret_cast<const char*>(&leadIn), sizeof(leadIn));
        os.write(reinterpret_cast<const char*>(&preview), sizeof(preview));
        os.write(reinterpret_cast<const char*>(&mode), sizeof(mode));

        writeString(os, bmap.title);
        writeString(os, bmap.titleUnicode);
        writeString(os, bmap.artist);
        writeString(os, bmap.artistUnicode);
        writeString(os, bmap.creator);
        writeString(os, bmap.version);

        os.write(reinterpret_cast<const char*>(&bmap.hpDrainRate), sizeof(bmap.hpDrainRate));
        os.write(reinterpret_cast<const char*>(&bmap.circleSize), sizeof(bmap.circleSize));
        os.write(reinterpret_cast<const char*>(&bmap.overallDifficulty), sizeof(bmap.overallDifficulty));
        os.write(reinterpret_cast<const char*>(&bmap.approachRate), sizeof(bmap.approachRate));
        os.write(reinterpret_cast<const char*>(&bmap.sliderMultiplier), sizeof(bmap.sliderMultiplier));
        os.write(reinterpret_cast<const char*>(&bmap.sliderTickRate), sizeof(bmap.sliderTickRate));
        os.write(reinterpret_cast<const char*>(&bmap.starRating), sizeof(bmap.starRating));

        os.write(reinterpret_cast<const char*>(&bmap.hitWindow300), sizeof(bmap.hitWindow300));
        os.write(reinterpret_cast<const char*>(&bmap.hitWindow100), sizeof(bmap.hitWindow100));
        os.write(reinterpret_cast<const char*>(&bmap.hitWindow50), sizeof(bmap.hitWindow50));

        // Timing points
        uint32_t tpCount = static_cast<uint32_t>(bmap.timingPoints.size());
        os.write(reinterpret_cast<const char*>(&tpCount), sizeof(tpCount));
        for (const auto& tp : bmap.timingPoints) {
            int32_t t = tp.time;
            double bl = tp.beatLength;
            int32_t meter = tp.meter;
            int32_t sampleSet = tp.sampleSet;
            int32_t sampleIndex = tp.sampleIndex;
            int32_t volume = tp.volume;
            uint8_t uninherited = tp.uninherited ? 1 : 0;
            int32_t effects = tp.effects;

            os.write(reinterpret_cast<const char*>(&t), sizeof(t));
            os.write(reinterpret_cast<const char*>(&bl), sizeof(bl));
            os.write(reinterpret_cast<const char*>(&meter), sizeof(meter));
            os.write(reinterpret_cast<const char*>(&sampleSet), sizeof(sampleSet));
            os.write(reinterpret_cast<const char*>(&sampleIndex), sizeof(sampleIndex));
            os.write(reinterpret_cast<const char*>(&volume), sizeof(volume));
            os.write(reinterpret_cast<const char*>(&uninherited), sizeof(uninherited));
            os.write(reinterpret_cast<const char*>(&effects), sizeof(effects));
        }

        // Hit objects
        uint32_t objCount = static_cast<uint32_t>(bmap.hitObjects.size());
        os.write(reinterpret_cast<const char*>(&objCount), sizeof(objCount));
        for (const auto& obj : bmap.hitObjects) {
            int32_t t = obj.time;
            int32_t et = obj.endTime;
            uint8_t type = static_cast<uint8_t>(obj.type);
            uint8_t sound = static_cast<uint8_t>(obj.soundFlags);
            uint8_t color = static_cast<uint8_t>(obj.color);
            uint8_t isBig = obj.isBig ? 1 : 0;
            double spd = obj.speed;
            double len = obj.length;

            os.write(reinterpret_cast<const char*>(&t), sizeof(t));
            os.write(reinterpret_cast<const char*>(&et), sizeof(et));
            os.write(reinterpret_cast<const char*>(&type), sizeof(type));
            os.write(reinterpret_cast<const char*>(&sound), sizeof(sound));
            os.write(reinterpret_cast<const char*>(&color), sizeof(color));
            os.write(reinterpret_cast<const char*>(&isBig), sizeof(isBig));
            os.write(reinterpret_cast<const char*>(&spd), sizeof(spd));
            os.write(reinterpret_cast<const char*>(&len), sizeof(len));
        }
    }

    return true;
}

bool BeatmapDatabase::loadFromDatabase(const fs::path& dbPath, std::vector<Beatmap>& outBeatmaps) {
    if (!fs::exists(dbPath)) return false;

    std::ifstream is(dbPath, std::ios::binary);
    if (!is.is_open()) return false;

    char magic[8];
    is.read(magic, 8);
    if (std::memcmp(magic, DB_MAGIC, 8) != 0) return false;

    uint32_t version = 0;
    is.read(reinterpret_cast<char*>(&version), sizeof(version));
    if (version != 2 && version != 3) return false;

    uint32_t count = 0;
    is.read(reinterpret_cast<char*>(&count), sizeof(count));

    std::vector<Beatmap> loaded;
    loaded.reserve(count);

    for (uint32_t i = 0; i < count; ++i) {
        Beatmap bmap;
        bmap.filePath = pathFromStored(readString(is));
        bmap.songDirectory = pathFromStored(readString(is));
        bmap.audioFilename = readString(is);
        bmap.backgroundFilename = readString(is);
        bmap.videoFilename = readString(is);
        bmap.storyboardFilename = readString(is);

        int32_t vidOffset = 0, leadIn = 0, preview = 0, mode = 1;
        is.read(reinterpret_cast<char*>(&vidOffset), sizeof(vidOffset));
        is.read(reinterpret_cast<char*>(&leadIn), sizeof(leadIn));
        is.read(reinterpret_cast<char*>(&preview), sizeof(preview));
        is.read(reinterpret_cast<char*>(&mode), sizeof(mode));

        bmap.videoOffset = vidOffset;
        bmap.audioLeadIn = leadIn;
        bmap.previewTime = preview;
        bmap.mode = mode;

        bmap.title = readString(is);
        bmap.titleUnicode = readString(is);
        bmap.artist = readString(is);
        bmap.artistUnicode = readString(is);
        bmap.creator = readString(is);
        bmap.version = readString(is);

        is.read(reinterpret_cast<char*>(&bmap.hpDrainRate), sizeof(bmap.hpDrainRate));
        is.read(reinterpret_cast<char*>(&bmap.circleSize), sizeof(bmap.circleSize));
        is.read(reinterpret_cast<char*>(&bmap.overallDifficulty), sizeof(bmap.overallDifficulty));
        is.read(reinterpret_cast<char*>(&bmap.approachRate), sizeof(bmap.approachRate));
        is.read(reinterpret_cast<char*>(&bmap.sliderMultiplier), sizeof(bmap.sliderMultiplier));
        is.read(reinterpret_cast<char*>(&bmap.sliderTickRate), sizeof(bmap.sliderTickRate));

        if (version >= 3) {
            is.read(reinterpret_cast<char*>(&bmap.starRating), sizeof(bmap.starRating));
        } else {
            bmap.starRating = 0.0;
        }

        is.read(reinterpret_cast<char*>(&bmap.hitWindow300), sizeof(bmap.hitWindow300));
        is.read(reinterpret_cast<char*>(&bmap.hitWindow100), sizeof(bmap.hitWindow100));
        is.read(reinterpret_cast<char*>(&bmap.hitWindow50), sizeof(bmap.hitWindow50));

        // Timing points
        uint32_t tpCount = 0;
        is.read(reinterpret_cast<char*>(&tpCount), sizeof(tpCount));
        bmap.timingPoints.reserve(tpCount);
        for (uint32_t j = 0; j < tpCount; ++j) {
            TimingPoint tp;
            int32_t t = 0, meter = 4, sampleSet = 0, sampleIndex = 0, volume = 100, effects = 0;
            double bl = 500.0;
            uint8_t uninherited = 1;

            is.read(reinterpret_cast<char*>(&t), sizeof(t));
            is.read(reinterpret_cast<char*>(&bl), sizeof(bl));
            is.read(reinterpret_cast<char*>(&meter), sizeof(meter));
            is.read(reinterpret_cast<char*>(&sampleSet), sizeof(sampleSet));
            is.read(reinterpret_cast<char*>(&sampleIndex), sizeof(sampleIndex));
            is.read(reinterpret_cast<char*>(&volume), sizeof(volume));
            is.read(reinterpret_cast<char*>(&uninherited), sizeof(uninherited));
            is.read(reinterpret_cast<char*>(&effects), sizeof(effects));

            tp.time = t;
            tp.beatLength = bl;
            tp.meter = meter;
            tp.sampleSet = sampleSet;
            tp.sampleIndex = sampleIndex;
            tp.volume = volume;
            tp.uninherited = (uninherited != 0);
            tp.effects = effects;
            bmap.timingPoints.push_back(tp);
        }

        // Hit objects
        uint32_t objCount = 0;
        is.read(reinterpret_cast<char*>(&objCount), sizeof(objCount));
        bmap.hitObjects.reserve(objCount);
        for (uint32_t j = 0; j < objCount; ++j) {
            TaikoHitObject obj;
            int32_t t = 0, et = 0;
            uint8_t type = 0, sound = 0, color = 0, isBig = 0;
            double spd = 1.0, len = 0.0;

            is.read(reinterpret_cast<char*>(&t), sizeof(t));
            is.read(reinterpret_cast<char*>(&et), sizeof(et));
            is.read(reinterpret_cast<char*>(&type), sizeof(type));
            is.read(reinterpret_cast<char*>(&sound), sizeof(sound));
            is.read(reinterpret_cast<char*>(&color), sizeof(color));
            is.read(reinterpret_cast<char*>(&isBig), sizeof(isBig));
            is.read(reinterpret_cast<char*>(&spd), sizeof(spd));
            is.read(reinterpret_cast<char*>(&len), sizeof(len));

            obj.time = t;
            obj.endTime = et;
            obj.type = static_cast<HitObjectType>(type);
            obj.soundFlags = static_cast<HitSoundFlags>(sound);
            obj.color = static_cast<TaikoColor>(color);
            obj.isBig = (isBig != 0);
            obj.speed = spd;
            obj.length = len;

            bmap.hitObjects.push_back(obj);
        }

        if (fs::exists(bmap.filePath)) {
            loaded.push_back(std::move(bmap));
        }
    }

    outBeatmaps = std::move(loaded);
    return true;
}
