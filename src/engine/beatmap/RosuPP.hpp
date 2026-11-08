#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <fstream>
#include <filesystem>

extern "C" {
    void* rosu_beatmap_from_bytes(const uint8_t* bytes, size_t len);
    void rosu_beatmap_free(void* bm_ptr);
    double rosu_beatmap_taiko_stars(const void* bm_ptr);
    double rosu_beatmap_taiko_stars_with_mods(const void* bm_ptr, uint32_t mods);
    double rosu_beatmap_taiko_pp(const void* bm_ptr, uint32_t combo, uint32_t n300, uint32_t n100, uint32_t n_misses);
    double rosu_beatmap_taiko_pp_with_mods(const void* bm_ptr, uint32_t combo, uint32_t n300, uint32_t n100, uint32_t n_misses, uint32_t mods);
    double rosu_calculate_taiko_stars_from_bytes(const uint8_t* bytes, size_t len);
}

class RosuBeatmapHandle {
private:
    void* handle = nullptr;

public:
    RosuBeatmapHandle() = default;

    explicit RosuBeatmapHandle(const std::filesystem::path& osuPath) {
        loadFromFile(osuPath);
    }

    ~RosuBeatmapHandle() {
        reset();
    }

    RosuBeatmapHandle(const RosuBeatmapHandle&) = delete;
    RosuBeatmapHandle& operator=(const RosuBeatmapHandle&) = delete;

    RosuBeatmapHandle(RosuBeatmapHandle&& other) noexcept : handle(other.handle) {
        other.handle = nullptr;
    }

    RosuBeatmapHandle& operator=(RosuBeatmapHandle&& other) noexcept {
        if (this != &other) {
            reset();
            handle = other.handle;
            other.handle = nullptr;
        }
        return *this;
    }

    bool loadFromFile(const std::filesystem::path& osuPath) {
        reset();
        std::ifstream file(osuPath, std::ios::binary | std::ios::ate);
        if (!file.is_open()) return false;
        std::streamsize size = file.tellg();
        if (size <= 0) return false;
        file.seekg(0, std::ios::beg);
        std::vector<uint8_t> buffer(static_cast<size_t>(size));
        if (!file.read(reinterpret_cast<char*>(buffer.data()), size)) return false;
        handle = rosu_beatmap_from_bytes(buffer.data(), buffer.size());
        return handle != nullptr;
    }

    bool isValid() const { return handle != nullptr; }

    void reset() {
        if (handle) {
            rosu_beatmap_free(handle);
            handle = nullptr;
        }
    }

    double getStars(uint32_t mods = 0) const {
        if (!handle) return 0.0;
        if (mods == 0) return rosu_beatmap_taiko_stars(handle);
        return rosu_beatmap_taiko_stars_with_mods(handle, mods);
    }

    double calculatePP(uint32_t combo, uint32_t n300, uint32_t n100, uint32_t nMisses, uint32_t mods = 0) const {
        if (!handle) return 0.0;
        if (mods == 0) return rosu_beatmap_taiko_pp(handle, combo, n300, n100, nMisses);
        return rosu_beatmap_taiko_pp_with_mods(handle, combo, n300, n100, nMisses, mods);
    }

    static double calculateStarsForFile(const std::filesystem::path& osuPath) {
        std::ifstream file(osuPath, std::ios::binary | std::ios::ate);
        if (!file.is_open()) return 0.0;
        std::streamsize size = file.tellg();
        if (size <= 0) return 0.0;
        file.seekg(0, std::ios::beg);
        std::vector<uint8_t> buffer(static_cast<size_t>(size));
        if (!file.read(reinterpret_cast<char*>(buffer.data()), size)) return 0.0;
        return rosu_calculate_taiko_stars_from_bytes(buffer.data(), buffer.size());
    }
};
