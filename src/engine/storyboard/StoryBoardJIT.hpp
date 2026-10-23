#pragma once

#include <cstdint>
#include <string>

#if defined(_WIN32)
    #define SB_EXPORT
#else
    #define SB_EXPORT
#endif

enum class StoryboardLayer : uint8_t {
    Background = 0,
    Fail       = 1,
    Pass       = 2,
    Foreground = 3,
    Overlay    = 4
};

#pragma pack(push, 1)
struct RenderInstance {
    float x, y;
    float scale_x, scale_y;
    float rotation;
    float alpha;
    float r, g, b;
    uint16_t texture_id;
    uint8_t layer;
    uint8_t origin;
    uint8_t flags; // bit 0: Additive, bit 1: FlipH, bit 2: FlipV
    uint8_t pad[3];
};
#pragma pack(pop)

struct StoryboardContext;

extern "C" {
    StoryboardContext* SBLoadFromFiles(const char* osu_path, const char* osb_path);
    const RenderInstance* SBAt(StoryboardContext* ctx, int32_t offset_ms, uint32_t* out_count);
    uint32_t SBGetTextureCount(StoryboardContext* ctx);
    const char* SBGetTexturePath(StoryboardContext* ctx, uint32_t index);
    uint32_t SBGetTotalSprites(StoryboardContext* ctx);
    void SBFree(StoryboardContext* ctx);
}

