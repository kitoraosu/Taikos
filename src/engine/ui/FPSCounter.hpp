#pragma once

#include <SFML/Graphics.hpp>
#include <chrono>
#include <sstream>
#include <iomanip>

class FPSCounter {
private:
    using clock = std::chrono::steady_clock;
    clock::time_point lastTime;
    float currentFps = 0.0f;
    float frameTimeMs = 0.0f;
    int frameCount = 0;
    float accumulatedTime = 0.0f;

    sf::RectangleShape bgBox;
    sf::Text fpsText;
    sf::Text msText;

public:
    FPSCounter(const sf::Font& font)
        : lastTime(clock::now()),
          bgBox({ 96.0f, 42.0f }),
          fpsText(font, "0 fps", 14),
          msText(font, "0.0 ms", 13)
    {
        // osu! style bottom-right HUD badge
        const float boxW = 96.0f;
        const float boxH = 42.0f;
        const float posX = 1280.0f - boxW - 8.0f;
        const float posY = 720.0f - boxH - 6.0f;

        bgBox.setPosition({ posX, posY });
        bgBox.setFillColor(sf::Color(15, 15, 20, 200));
        bgBox.setOutlineThickness(1.5f);
        bgBox.setOutlineColor(sf::Color(240, 160, 40, 180)); // gold/amber border

        fpsText.setFillColor(sf::Color(255, 255, 255, 240));
        fpsText.setStyle(sf::Text::Bold);
        fpsText.setPosition({ posX + 8.0f, posY + 4.0f });

        msText.setFillColor(sf::Color(255, 195, 60, 230)); // amber frame-time
        msText.setPosition({ posX + 8.0f, posY + 22.0f });
    }

    void update(float dt) {
        auto now = clock::now();
        std::chrono::duration<float> delta = now - lastTime;
        lastTime = now;

        float frameDt = delta.count();
        accumulatedTime += frameDt;
        frameCount++;

        if (accumulatedTime >= 0.25f) {
            currentFps = static_cast<float>(frameCount) / accumulatedTime;
            frameTimeMs = (accumulatedTime / static_cast<float>(frameCount)) * 1000.0f;
            frameCount = 0;
            accumulatedTime = 0.0f;

            std::ostringstream ssFps;
            ssFps << static_cast<int>(currentFps) << " fps";
            fpsText.setString(ssFps.str());

            std::ostringstream ssMs;
            ssMs << std::fixed << std::setprecision(1) << frameTimeMs << " ms";
            msText.setString(ssMs.str());
        }
    }

    float getFps() const { return currentFps; }

    void draw(sf::RenderTarget& target) const {
        target.draw(bgBox);
        target.draw(fpsText);
        target.draw(msText);
    }
};
