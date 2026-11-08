#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <numeric>
#include <algorithm>

struct HitErrorTick {
    float offsetMs;
    float alpha;
    sf::Color color;
};

class HitErrorBar {
private:
    sf::Vector2f position; // Center of the bar
    float barWidth = 300.0f;
    float barHeight = 8.0f;
    float maxWindowMs = 120.0f;

    double window300 = 35.0;
    double window100 = 80.0;
    double window50 = 95.0;

    std::vector<HitErrorTick> ticks;
    std::vector<float> allOffsets; // For standard deviation / UR

    sf::Text urText;
    float currentUR = 0.0f;
    float avgOffset = 0.0f;

public:
    HitErrorBar(const sf::Font& font, sf::Vector2f centerPos = { 640.0f, 680.0f })
        : position(centerPos), urText(font, "UR: 0.00", 14)
    {
        urText.setFillColor(sf::Color(220, 220, 220, 200));
    }

    void setWindows(double w300, double w100, double w50) {
        window300 = std::max(1.0, w300);
        window100 = std::max(window300, w100);
        window50 = std::max(window100, w50);
        maxWindowMs = static_cast<float>(window50 * 1.25);
    }

    void setPosition(sf::Vector2f pos) {
        position = pos;
    }

    void reset() {
        ticks.clear();
        allOffsets.clear();
        currentUR = 0.0f;
        avgOffset = 0.0f;
        urText.setString("UR: 0.00");
    }

    void addHit(float offsetMs, sf::Color color) {
        // Ticks appear instantly at full opacity
        ticks.push_back({ offsetMs, 255.0f, color });
        allOffsets.push_back(offsetMs);

        // Recalculate UR: 10 * standard_deviation(offsets)
        if (allOffsets.size() >= 2) {
            double sum = std::accumulate(allOffsets.begin(), allOffsets.end(), 0.0);
            double mean = sum / allOffsets.size();
            avgOffset = static_cast<float>(mean);

            double variance = 0.0;
            for (float o : allOffsets) {
                variance += (o - mean) * (o - mean);
            }
            variance /= allOffsets.size();
            currentUR = static_cast<float>(std::sqrt(variance) * 10.0);

            std::ostringstream ss;
            ss << "UR: " << std::fixed << std::setprecision(2) << currentUR;
            urText.setString(ss.str());
        }
    }

    void update(float dt) {
        // Fade out ticks smoothly over ~1.2 seconds
        const float fadeRate = 255.0f / 1.2f;
        for (auto it = ticks.begin(); it != ticks.end();) {
            it->alpha -= fadeRate * dt;
            if (it->alpha <= 0.0f) {
                it = ticks.erase(it);
            } else {
                ++it;
            }
        }
    }

    void draw(sf::RenderTarget& target) const {
        float halfW = barWidth * 0.5f;

        // Background base bar
        sf::RectangleShape bgBar({ barWidth, barHeight });
        bgBar.setOrigin({ halfW, barHeight * 0.5f });
        bgBar.setPosition(position);
        bgBar.setFillColor(sf::Color(20, 20, 30, 180));
        bgBar.setOutlineThickness(1.5f);
        bgBar.setOutlineColor(sf::Color(80, 80, 100, 200));
        target.draw(bgBar);

        // Helper to convert offset to X coordinate
        auto offsetToX = [this, halfW](float offset) -> float {
            float norm = std::clamp(offset / maxWindowMs, -1.0f, 1.0f);
            return position.x + norm * halfW;
        };

        // 50 zone (Miss/Bad boundary)
        float x50L = offsetToX(static_cast<float>(-window50));
        float x50R = offsetToX(static_cast<float>(window50));
        sf::RectangleShape zone50({ x50R - x50L, barHeight });
        zone50.setOrigin({ (x50R - x50L) * 0.5f, barHeight * 0.5f });
        zone50.setPosition({ (x50L + x50R) * 0.5f, position.y });
        zone50.setFillColor(sf::Color(180, 120, 40, 140)); // subtle yellow-orange
        target.draw(zone50);

        // 100 zone (Good)
        float x100L = offsetToX(static_cast<float>(-window100));
        float x100R = offsetToX(static_cast<float>(window100));
        sf::RectangleShape zone100({ x100R - x100L, barHeight });
        zone100.setOrigin({ (x100R - x100L) * 0.5f, barHeight * 0.5f });
        zone100.setPosition({ (x100L + x100R) * 0.5f, position.y });
        zone100.setFillColor(sf::Color(40, 160, 60, 160)); // green
        target.draw(zone100);

        // 300 zone (Great)
        float x300L = offsetToX(static_cast<float>(-window300));
        float x300R = offsetToX(static_cast<float>(window300));
        sf::RectangleShape zone300({ x300R - x300L, barHeight });
        zone300.setOrigin({ (x300R - x300L) * 0.5f, barHeight * 0.5f });
        zone300.setPosition({ (x300L + x300R) * 0.5f, position.y });
        zone300.setFillColor(sf::Color(40, 130, 220, 200)); // blue / cyan
        target.draw(zone300);

        // Center line (0 ms)
        sf::RectangleShape centerLine({ 2.0f, barHeight + 8.0f });
        centerLine.setOrigin({ 1.0f, (barHeight + 8.0f) * 0.5f });
        centerLine.setPosition(position);
        centerLine.setFillColor(sf::Color::White);
        target.draw(centerLine);

        // Ticks
        for (const auto& tick : ticks) {
            float tickX = offsetToX(tick.offsetMs);
            sf::RectangleShape tickLine({ 2.0f, barHeight + 6.0f });
            tickLine.setOrigin({ 1.0f, (barHeight + 6.0f) * 0.5f });
            tickLine.setPosition({ tickX, position.y });
            sf::Color c = tick.color;
            c.a = static_cast<uint8_t>(std::clamp(tick.alpha, 0.0f, 255.0f));
            tickLine.setFillColor(c);
            target.draw(tickLine);
        }

        // Draw live UR text
        sf::FloatRect bounds = urText.getLocalBounds();
        sf::Vector2f textPos = { position.x - bounds.size.x * 0.5f, position.y - barHeight * 0.5f - 18.0f };
        const_cast<sf::Text&>(urText).setPosition(textPos);
        target.draw(urText);
    }
};
