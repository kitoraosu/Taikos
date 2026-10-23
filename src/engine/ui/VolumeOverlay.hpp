#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>

class VolumeOverlay {
private:
    sf::RectangleShape soundRect;
    sf::RectangleShape musicRect;
    sf::RectangleShape soundBg;
    sf::RectangleShape musicBg;
    sf::Clock hideClock;
    bool visible = false;

public:
    VolumeOverlay() {
        soundBg.setSize({ 8.0f, 200.0f });
        musicBg.setSize({ 8.0f, 200.0f });
        soundBg.setFillColor(sf::Color(30, 30, 30, 160));
        musicBg.setFillColor(sf::Color(30, 30, 30, 160));

        soundBg.setPosition({ 1258.0f, 480.0f });
        musicBg.setPosition({ 1246.0f, 480.0f });

        soundRect.setFillColor(sf::Color(50, 150, 255, 230));  // Звуки
        musicRect.setFillColor(sf::Color(60, 220, 180, 230));  // Музыка
    }

    void trigger() {
        visible = true;
        hideClock.restart();
    }

    void update(float soundVol, float musicVol) {
        if (!visible) return;

        if (hideClock.getElapsedTime().asSeconds() > 2.5f) {
            visible = false;
            return;
        }

        soundVol = std::clamp(soundVol, 0.0f, 1.0f);
        musicVol = std::clamp(musicVol, 0.0f, 1.0f);

        float sH = 200.0f * soundVol;
        float mH = 200.0f * musicVol;

        soundRect.setSize({ 8.0f, sH });
        soundRect.setPosition({ 1258.0f, 680.0f - sH });

        musicRect.setSize({ 8.0f, mH });
        musicRect.setPosition({ 1246.0f, 680.0f - mH });
    }

    void draw(sf::RenderTarget& target) const {
        if (!visible) return;
        target.draw(soundBg);
        target.draw(musicBg);
        target.draw(soundRect);
        target.draw(musicRect);
    }
};

