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

    sf::Text fpsText;
    sf::Text msText;

public:
    FPSCounter(const sf::Font& font)
        : lastTime(clock::now()), fpsText(font, "FPS: 0", 16), msText(font, "0.0 ms", 14)
    {
        fpsText.setFillColor(sf::Color(255, 255, 255, 200));
        fpsText.setPosition({ 15.0f, 15.0f });

        msText.setFillColor(sf::Color(180, 180, 180, 180));
        msText.setPosition({ 15.0f, 35.0f });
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
            ssFps << "FPS: " << static_cast<int>(currentFps);
            fpsText.setString(ssFps.str());

            std::ostringstream ssMs;
            ssMs << std::fixed << std::setprecision(1) << frameTimeMs << " ms";
            msText.setString(ssMs.str());
        }
    }

    float getFps() const { return currentFps; }

    void draw(sf::RenderTarget& target) const {
        target.draw(fpsText);
        target.draw(msText);
    }
};

