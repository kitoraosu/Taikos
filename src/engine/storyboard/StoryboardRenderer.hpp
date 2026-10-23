#pragma once

#include "StoryBoardJIT.hpp"
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <unordered_map>
#include <vector>
#include <string>
#include <atomic>
#include <memory>

struct StoryboardAsyncResult {
    StoryboardContext* ctx = nullptr;
    std::vector<std::pair<uint32_t, sf::Image>> images;
    bool success = false;
};

class StoryboardRenderer {
public:
    StoryboardRenderer() = default;
    ~StoryboardRenderer() {
        unload();
    }

    bool load(const std::filesystem::path& osuPath, const std::filesystem::path& songDir);

    // Asynchronous loader (safe to call on background thread)
    static std::unique_ptr<StoryboardAsyncResult> loadAsyncData(
        const std::filesystem::path& osuPath,
        const std::filesystem::path& osbPath,
        const std::filesystem::path& songDir,
        const std::atomic<bool>& cancelToken
    );

    // Applies loaded result on main thread (creates OpenGL textures from sf::Image)
    void applyAsyncResult(std::unique_ptr<StoryboardAsyncResult> result);

    static void freeAsyncResult(std::unique_ptr<StoryboardAsyncResult> result);

    void unload();

    // Layers 0..3: Background, Fail, Pass, Foreground (drawn under the playfield)
    void drawUnderlay(sf::RenderTarget& target, int32_t offsetMs);

    // Layer 4: Overlay (drawn over the playfield, below HUD/pause)
    void drawOverlay(sf::RenderTarget& target, int32_t offsetMs);

    bool isLoaded() const { return m_ctx != nullptr; }

private:
    void renderLayerRange(sf::RenderTarget& target, int32_t offsetMs, uint8_t minLayer, uint8_t maxLayer);

    StoryboardContext* m_ctx = nullptr;
    std::unordered_map<uint32_t, sf::Texture> m_textures;
};
