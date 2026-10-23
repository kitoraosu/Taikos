#pragma once

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <algorithm>
#include <cstdint>
#include "../filesystem/filesystem.hpp"

namespace fs = std::filesystem;

class BackgroundRenderer {
private:
    sf::Texture texture;
    sf::Sprite sprite;
    sf::RectangleShape dimRect;
    sf::RectangleShape defaultBg;
    bool hasTexture = false;
    fs::path currentPath;

public:
    BackgroundRenderer() : sprite(texture) {
        dimRect.setSize({ 1280.0f, 720.0f });
        dimRect.setPosition({ 0.0f, 0.0f });

        defaultBg.setSize({ 1280.0f, 720.0f });
        defaultBg.setFillColor(sf::Color(20, 20, 28));
    }

    void load(const fs::path& imagePath) {
        if (imagePath.empty() || !checkFileExist(imagePath)) {
            hasTexture = false;
            currentPath.clear();
            return;
        }

        if (currentPath == imagePath && hasTexture) {
            return;
        }

        if (texture.loadFromFile(imagePath)) {
            currentPath = imagePath;
            hasTexture = true;
            sprite.setTexture(texture, true);

            // Масштабирование Cover под 1280x720
            sf::Vector2u texSize = texture.getSize();
            if (texSize.x > 0 && texSize.y > 0) {
                float scaleX = 1280.0f / static_cast<float>(texSize.x);
                float scaleY = 720.0f / static_cast<float>(texSize.y);
                float scale = std::max(scaleX, scaleY);

                sprite.setScale({ scale, scale });
                float displayedW = static_cast<float>(texSize.x) * scale;
                float displayedH = static_cast<float>(texSize.y) * scale;
                sprite.setPosition({ (1280.0f - displayedW) / 2.0f, (720.0f - displayedH) / 2.0f });
            }
        } else {
            hasTexture = false;
            currentPath.clear();
        }
    }

    void draw(sf::RenderTarget& target, float dimFactor = 0.45f) {
        if (hasTexture) {
            target.draw(sprite);
        } else {
            target.draw(defaultBg);
        }

        std::uint8_t alpha = static_cast<std::uint8_t>(std::clamp(dimFactor, 0.0f, 1.0f) * 255.0f);
        dimRect.setFillColor(sf::Color(0, 0, 0, alpha));
        target.draw(dimRect);
    }
};
