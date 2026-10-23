#include "StoryboardRenderer.hpp"
#include <algorithm>
#include <iostream>

void StoryboardRenderer::unload() {
    if (m_ctx) {
        SBFree(m_ctx);
        m_ctx = nullptr;
    }
    m_textures.clear();
}

std::unique_ptr<StoryboardAsyncResult> StoryboardRenderer::loadAsyncData(
    const std::filesystem::path& osuPath,
    const std::filesystem::path& osbPath,
    const std::filesystem::path& songDir,
    const std::atomic<bool>& cancelToken)
{
    if (cancelToken.load()) return nullptr;

    std::filesystem::path actualOsb = osbPath;
    if (actualOsb.empty()) {
        try {
            if (std::filesystem::exists(songDir)) {
                for (const auto& entry : std::filesystem::directory_iterator(songDir)) {
                    if (entry.is_regular_file() && entry.path().extension() == ".osb") {
                        actualOsb = entry.path();
                        break;
                    }
                }
            }
        } catch (...) {}
    }

    if (cancelToken.load()) return nullptr;

    std::string osuStr = osuPath.string();
    std::string osbStr = actualOsb.empty() ? "" : actualOsb.string();

    StoryboardContext* ctx = SBLoadFromFiles(osuStr.c_str(), osbStr.c_str());
    if (!ctx) {
        return nullptr;
    }

    if (cancelToken.load()) {
        SBFree(ctx);
        return nullptr;
    }

    auto result = std::make_unique<StoryboardAsyncResult>();
    result->ctx = ctx;

    uint32_t texCount = SBGetTextureCount(ctx);
    for (uint32_t i = 0; i < texCount; ++i) {
        if (cancelToken.load()) {
            SBFree(result->ctx);
            result->ctx = nullptr;
            return nullptr;
        }

        const char* relPathRaw = SBGetTexturePath(ctx, i);
        if (!relPathRaw || relPathRaw[0] == '\0') continue;

        std::string relStr = relPathRaw;
        // Normalize path separators
        for (char& c : relStr) {
            if (c == '\\') c = '/';
        }

        std::filesystem::path fullPath = songDir / relStr;
        if (!std::filesystem::exists(fullPath)) {
            for (const char* ext : {".png", ".jpg", ".jpeg", ".PNG", ".JPG", ".JPEG"}) {
                std::filesystem::path candidate = fullPath;
                candidate += ext;
                if (std::filesystem::exists(candidate)) {
                    fullPath = candidate;
                    break;
                }
            }
        }

        if (std::filesystem::exists(fullPath)) {
            sf::Image img;
            if (img.loadFromFile(fullPath)) {
                result->images.emplace_back(i, std::move(img));
            }
        }
    }

    result->success = true;
    return result;
}

void StoryboardRenderer::applyAsyncResult(std::unique_ptr<StoryboardAsyncResult> result) {
    unload();
    if (!result || !result->success || !result->ctx) {
        return;
    }

    m_ctx = result->ctx;
    result->ctx = nullptr; // Take ownership

    for (auto& item : result->images) {
        sf::Texture tex;
        if (tex.loadFromImage(item.second)) {
            tex.setSmooth(true);
            m_textures.emplace(item.first, std::move(tex));
        }
    }
}

void StoryboardRenderer::freeAsyncResult(std::unique_ptr<StoryboardAsyncResult> result) {
    if (result) {
        if (result->ctx) {
            SBFree(result->ctx);
            result->ctx = nullptr;
        }
        result->images.clear();
    }
}

bool StoryboardRenderer::load(const std::filesystem::path& osuPath, const std::filesystem::path& songDir) {
    std::atomic<bool> dummyCancel{false};
    auto res = loadAsyncData(osuPath, "", songDir, dummyCancel);
    if (res && res->success) {
        applyAsyncResult(std::move(res));
        return true;
    }
    unload();
    return false;
}

void StoryboardRenderer::drawUnderlay(sf::RenderTarget& target, int32_t offsetMs) {
    renderLayerRange(target, offsetMs, 0, 3);
}

void StoryboardRenderer::drawOverlay(sf::RenderTarget& target, int32_t offsetMs) {
    renderLayerRange(target, offsetMs, 4, 4);
}

void StoryboardRenderer::renderLayerRange(sf::RenderTarget& target, int32_t offsetMs, uint8_t minLayer, uint8_t maxLayer) {
    if (!m_ctx) return;

    uint32_t count = 0;
    const RenderInstance* instances = SBAt(m_ctx, offsetMs, &count);
    if (!instances || count == 0) return;

    constexpr float S = 1.5f;

    for (uint32_t i = 0; i < count; ++i) {
        const RenderInstance& inst = instances[i];

        if (inst.layer < minLayer || inst.layer > maxLayer) continue;
        if (inst.alpha <= 0.002f) continue;
        if (inst.scale_x == 0.0f || inst.scale_y == 0.0f) continue;

        auto it = m_textures.find(inst.texture_id);
        if (it == m_textures.end()) continue;

        const sf::Texture& tex = it->second;
        sf::Sprite sprite(tex);

        sf::Vector2u texSize = tex.getSize();
        float w = static_cast<float>(texSize.x);
        float h = static_cast<float>(texSize.y);

        float ox = 0.0f;
        float oy = 0.0f;

        switch (inst.origin) {
            case 0: ox = 0.0f;       oy = 0.0f;       break; // TopLeft
            case 1: ox = w * 0.5f;   oy = h * 0.5f;   break; // Centre
            case 2: ox = 0.0f;       oy = h * 0.5f;   break; // CentreLeft
            case 3: ox = w;          oy = 0.0f;       break; // TopRight
            case 4: ox = w * 0.5f;   oy = h;          break; // BottomCentre
            case 5: ox = w * 0.5f;   oy = 0.0f;       break; // TopCentre
            case 6: ox = 0.0f;       oy = 0.0f;       break; // Custom
            case 7: ox = w;          oy = h * 0.5f;   break; // CentreRight
            case 8: ox = 0.0f;       oy = h;          break; // BottomLeft
            case 9: ox = w;          oy = h;          break; // BottomRight
            default: ox = w * 0.5f;  oy = h * 0.5f;   break; // Centre
        }

        sprite.setOrigin({ ox, oy });

        float sx = inst.scale_x * S;
        float sy = inst.scale_y * S;
        if (inst.flags & 2) sx = -sx;
        if (inst.flags & 4) sy = -sy;
        sprite.setScale({ sx, sy });

        sprite.setRotation(sf::radians(inst.rotation));

        // Widescreen osu! coordinate transformation:
        // Playfield is 640x480, widescreen 853.333x480 (-106.6667 offset).
        // At 1280x720 (S = 1.5): X_screen = inst.x * 1.5 + 160, Y_screen = inst.y * 1.5.
        float x = inst.x * S + 160.0f;
        float y = inst.y * S;
        sprite.setPosition({ x, y });

        uint8_t a = static_cast<uint8_t>(std::clamp(inst.alpha, 0.0f, 1.0f) * 255.0f);
        uint8_t r = static_cast<uint8_t>(std::clamp(inst.r, 0.0f, 1.0f) * 255.0f);
        uint8_t g = static_cast<uint8_t>(std::clamp(inst.g, 0.0f, 1.0f) * 255.0f);
        uint8_t b = static_cast<uint8_t>(std::clamp(inst.b, 0.0f, 1.0f) * 255.0f);
        sprite.setColor(sf::Color(r, g, b, a));

        sf::RenderStates states;
        if (inst.flags & 1) {
            states.blendMode = sf::BlendAdd;
        } else {
            states.blendMode = sf::BlendAlpha;
        }

        target.draw(sprite, states);
    }
}
