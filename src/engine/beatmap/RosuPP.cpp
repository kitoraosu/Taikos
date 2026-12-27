// Taiko performance and difficulty calculation.
//
// The C ABI below is kept for source compatibility with the previous
// rosu-pp (Rust) implementation.  The calculations themselves are performed
// by oppai-ng, a single file C89 osu! difficulty and pp calculator that is
// vendored in thirdparty/oppai and released into the public domain.
//
// The values differ slightly from rosu-pp, because oppai implements its own
// version of the osu! taiko difficulty algorithm.

#include "RosuPP.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

extern "C" {
#define OPPAI_STATIC_HEADER
#include "oppai.c"
}

namespace {

// The game uses the classic osu! 32 bit mod flags.  oppai uses the same bit
// positions for every mod the game can produce, the mapping is written out
// so that the two layouts cannot drift apart unnoticed.
int to_oppai_mods(uint32_t mods) {
    int result = 0;
    if (mods & (1u << 0))  result |= MODS_NF;  // NoFail
    if (mods & (1u << 1))  result |= MODS_EZ;  // Easy
    if (mods & (1u << 3))  result |= MODS_HD;  // Hidden
    if (mods & (1u << 4))  result |= MODS_HR;  // HardRock
    if (mods & (1u << 5))  result |= MODS_SD;  // SuddenDeath
    if (mods & (1u << 6))  result |= MODS_DT;  // DoubleTime
    if (mods & (1u << 7))  result |= MODS_RX;  // Relax
    if (mods & (1u << 8))  result |= MODS_HT;  // HalfTime
    if (mods & (1u << 9))  result |= MODS_NC;  // Nightcore
    if (mods & (1u << 10)) result |= MODS_FL;  // Flashlight
    if (mods & (1u << 11)) result |= MODS_AT;  // Autoplay
    if (mods & (1u << 14)) result |= MODS_PF;  // Perfect
    return result;
}

struct TaikoCalculator {
    ezpp_t ez = nullptr;
    std::vector<char> data;  // own copy of the .osu file
    int last_nmiss = -1;
};

// Triggers a recalculation.  The map is re-parsed when a mod changed the
// difficulty, otherwise the cached objects are reused.
bool recalculate(TaikoCalculator* calc) {
    if (!calc || !calc->ez) return false;
    return ezpp_data(calc->ez, calc->data.data(), static_cast<int>(calc->data.size())) >= 0;
}

// Applies the mods and recomputes the difficulty stars.
double compute_stars(TaikoCalculator* calc, uint32_t mods) {
    if (!calc || !calc->ez) return 0.0;
    ezpp_set_mods(calc->ez, to_oppai_mods(mods));
    if (!recalculate(calc)) return 0.0;
    return static_cast<double>(ezpp_stars(calc->ez));
}

// Applies the mods and the current judgement counts and recomputes the
// performance points.
double compute_pp(TaikoCalculator* calc, uint32_t mods, int combo, int n300, int n100, int nMiss) {
    if (!calc || !calc->ez) return 0.0;

    ezpp_set_mods(calc->ez, to_oppai_mods(mods));

    // oppai assumes that every note that was not judged is a perfect hit.
    // The notes that are still pending are therefore counted as misses so
    // that the accuracy reflects the state of the running score.
    const int total = ezpp_nobjects(calc->ez);
    const int judged = n300 + n100 + nMiss;
    const int pending = total > judged ? total - judged : 0;
    const int misses = nMiss + pending;

    ezpp_set_accuracy(calc->ez, n100, 0);
    if (calc->last_nmiss != misses) {
        ezpp_set_nmiss(calc->ez, misses);
        calc->last_nmiss = misses;
    }
    ezpp_set_combo(calc->ez, combo > 0 ? combo : -1);

    if (!recalculate(calc)) return 0.0;
    return static_cast<double>(ezpp_pp(calc->ez));
}

}  // namespace

extern "C" {

void* rosu_beatmap_from_bytes(const uint8_t* bytes, size_t len) {
    if (!bytes || len == 0) return nullptr;

    auto* calc = new TaikoCalculator();
    calc->data.assign(reinterpret_cast<const char*>(bytes),
                       reinterpret_cast<const char*>(bytes) + len);
    calc->ez = ezpp_new();
    if (!calc->ez) {
        delete calc;
        return nullptr;
    }

    // The game is a taiko game, standard maps are converted by oppai.
    ezpp_set_mode(calc->ez, MODE_TAIKO);
    ezpp_set_mode_override(calc->ez, MODE_TAIKO);
    ezpp_set_mods(calc->ez, MODS_NOMOD);
    ezpp_set_accuracy(calc->ez, 0, 0);
    ezpp_set_nmiss(calc->ez, 0);
    calc->last_nmiss = 0;
    ezpp_set_combo(calc->ez, -1);

    if (ezpp_data(calc->ez, calc->data.data(), static_cast<int>(calc->data.size())) < 0) {
        ezpp_free(calc->ez);
        delete calc;
        return nullptr;
    }

    return calc;
}

void rosu_beatmap_free(void* bm_ptr) {
    auto* calc = static_cast<TaikoCalculator*>(bm_ptr);
    if (!calc) return;
    if (calc->ez) ezpp_free(calc->ez);
    delete calc;
}

double rosu_beatmap_taiko_stars(const void* bm_ptr) {
    return rosu_beatmap_taiko_stars_with_mods(bm_ptr, 0);
}

double rosu_beatmap_taiko_stars_with_mods(const void* bm_ptr, uint32_t mods) {
    return compute_stars(static_cast<TaikoCalculator*>(const_cast<void*>(bm_ptr)), mods);
}

double rosu_beatmap_taiko_pp(const void* bm_ptr, uint32_t combo, uint32_t n300, uint32_t n100,
                             uint32_t n_misses) {
    return rosu_beatmap_taiko_pp_with_mods(bm_ptr, combo, n300, n100, n_misses, 0);
}

double rosu_beatmap_taiko_pp_with_mods(const void* bm_ptr, uint32_t combo, uint32_t n300,
                                       uint32_t n100, uint32_t n_misses, uint32_t mods) {
    return compute_pp(static_cast<TaikoCalculator*>(const_cast<void*>(bm_ptr)), mods,
                       static_cast<int>(combo), static_cast<int>(n300), static_cast<int>(n100),
                       static_cast<int>(n_misses));
}

double rosu_calculate_taiko_stars_from_bytes(const uint8_t* bytes, size_t len) {
    void* handle = rosu_beatmap_from_bytes(bytes, len);
    if (!handle) return 0.0;
    const double stars = compute_stars(static_cast<TaikoCalculator*>(handle), 0);
    rosu_beatmap_free(handle);
    return stars;
}

}  // extern "C"
