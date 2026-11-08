#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include "Button.hpp"

class ColorPicker {
private:
    bool active = false;
    sf::Color currentColor;
    sf::Color initialColor;
    std::string title;
    std::function<void(sf::Color)> applyCallback;

    sf::RectangleShape backdrop;
    sf::RectangleShape panel;
    sf::RectangleShape previewBox;
    sf::Text titleText;
    sf::Text hexText;

    // R, G, B channels
    sf::Text rLabel, gLabel, bLabel;
    sf::RectangleShape rBarBg, gBarBg, bBarBg;
    sf::RectangleShape rBarFill, gBarFill, bBarFill;
    int draggingChannel = -1; // -1: none, 0: R, 1: G, 2: B

    std::unique_ptr<Button> btnApply;
    std::unique_ptr<Button> btnCancel;

    // Quick presets
    struct PresetBtn {
        sf::RectangleShape box;
        sf::Color color;
    };
    std::vector<PresetBtn> presets;

    void updateVisuals() {
        previewBox.setFillColor(currentColor);

        std::ostringstream ss;
        ss << "#" << std::uppercase << std::hex << std::setfill('0')
           << std::setw(2) << (int)currentColor.r
           << std::setw(2) << (int)currentColor.g
           << std::setw(2) << (int)currentColor.b;
        hexText.setString(ss.str());

        rLabel.setString("R: " + std::to_string(currentColor.r));
        gLabel.setString("G: " + std::to_string(currentColor.g));
        bLabel.setString("B: " + std::to_string(currentColor.b));

        const float barMaxW = 200.0f;
        rBarFill.setSize({ (currentColor.r / 255.0f) * barMaxW, 16.0f });
        gBarFill.setSize({ (currentColor.g / 255.0f) * barMaxW, 16.0f });
        bBarFill.setSize({ (currentColor.b / 255.0f) * barMaxW, 16.0f });
    }

public:
    ColorPicker(const sf::Font& font)
        : titleText(font, "Pick Color", 20),
          hexText(font, "#FFFFFF", 16),
          rLabel(font, "R: 255", 15),
          gLabel(font, "G: 255", 15),
          bLabel(font, "B: 255", 15)
    {
        backdrop.setSize({ 1280.0f, 720.0f });
        backdrop.setFillColor(sf::Color(0, 0, 0, 160));

        const float pW = 440.0f;
        const float pH = 340.0f;
        const float pX = (1280.0f - pW) * 0.5f;
        const float pY = (720.0f - pH) * 0.5f;

        panel.setSize({ pW, pH });
        panel.setPosition({ pX, pY });
        panel.setFillColor(sf::Color(28, 28, 38));
        panel.setOutlineThickness(2.0f);
        panel.setOutlineColor(sf::Color(100, 120, 160));

        titleText.setFillColor(sf::Color(255, 210, 100));
        titleText.setStyle(sf::Text::Bold);
        titleText.setPosition({ pX + 25.0f, pY + 20.0f });

        previewBox.setSize({ 60.0f, 60.0f });
        previewBox.setPosition({ pX + 340.0f, pY + 25.0f });
        previewBox.setOutlineThickness(2.0f);
        previewBox.setOutlineColor(sf::Color::White);

        hexText.setFillColor(sf::Color(200, 200, 200));
        hexText.setPosition({ pX + 340.0f, pY + 95.0f });

        // Sliders setup
        const float barX = pX + 110.0f;
        const float barW = 200.0f;
        const float barH = 16.0f;

        auto setupSlider = [&](float y, sf::Text& lbl, sf::RectangleShape& bg, sf::RectangleShape& fill, sf::Color barCol) {
            lbl.setFillColor(sf::Color::White);
            lbl.setPosition({ pX + 25.0f, y - 2.0f });

            bg.setSize({ barW, barH });
            bg.setPosition({ barX, y });
            bg.setFillColor(sf::Color(45, 45, 55));
            bg.setOutlineThickness(1.0f);
            bg.setOutlineColor(sf::Color(80, 80, 90));

            fill.setPosition({ barX, y });
            fill.setFillColor(barCol);
        };

        setupSlider(pY + 75.0f,  rLabel, rBarBg, rBarFill, sf::Color(230, 60, 60));
        setupSlider(pY + 115.0f, gLabel, gBarBg, gBarFill, sf::Color(60, 200, 60));
        setupSlider(pY + 155.0f, bLabel, bBarBg, bBarFill, sf::Color(60, 120, 240));

        // Presets
        std::vector<sf::Color> presetColors = {
            sf::Color(235, 45, 45),   // Red
            sf::Color(255, 120, 0),   // Orange
            sf::Color(240, 50, 130),  // Deep Pink
            sf::Color(40, 140, 255),  // Blue
            sf::Color(0, 210, 255),   // Cyan
            sf::Color(140, 60, 230),  // Purple
            sf::Color(50, 210, 80),   // Green
            sf::Color(255, 255, 255)  // White
        };

        for (size_t i = 0; i < presetColors.size(); ++i) {
            PresetBtn pb;
            pb.color = presetColors[i];
            pb.box.setSize({ 36.0f, 26.0f });
            pb.box.setPosition({ pX + 25.0f + i * 48.0f, pY + 205.0f });
            pb.box.setFillColor(presetColors[i]);
            pb.box.setOutlineThickness(1.0f);
            pb.box.setOutlineColor(sf::Color(80, 80, 80));
            presets.push_back(pb);
        }

        btnApply = std::make_unique<Button>(sf::Vector2f(pX + 70.0f, pY + 270.0f), sf::Vector2f(130.0f, 40.0f), "Apply", font, 18, sf::Color(40, 140, 70));
        btnCancel = std::make_unique<Button>(sf::Vector2f(pX + 240.0f, pY + 270.0f), sf::Vector2f(130.0f, 40.0f), "Cancel", font, 18, sf::Color(140, 60, 60));
    }

    void open(const std::string& dlgTitle, sf::Color startCol, std::function<void(sf::Color)> callback) {
        title = dlgTitle;
        titleText.setString(title);
        initialColor = startCol;
        currentColor = startCol;
        applyCallback = callback;
        active = true;
        draggingChannel = -1;
        updateVisuals();
    }

    void close() {
        active = false;
        draggingChannel = -1;
    }

    bool isOpen() const { return active; }

    bool handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
        if (!active) return false;

        if (const auto* keyPress = event.getIf<sf::Event::KeyPressed>()) {
            if (keyPress->code == sf::Keyboard::Key::Escape) {
                close();
                return true;
            }
        }

        auto updateSliderFromMouse = [this](int channel, float mouseX) {
            float barX = rBarBg.getPosition().x;
            const float barW = 200.0f;
            float ratio = std::clamp((mouseX - barX) / barW, 0.0f, 1.0f);
            uint8_t val = static_cast<uint8_t>(ratio * 255.0f);
            if (channel == 0) currentColor.r = val;
            else if (channel == 1) currentColor.g = val;
            else if (channel == 2) currentColor.b = val;
            updateVisuals();
        };

        if (const auto* mousePress = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (mousePress->button == sf::Mouse::Button::Left) {
                sf::Vector2f mPos = window.mapPixelToCoords(mousePress->position);

                if (btnApply->handleClick(mPos)) {
                    if (applyCallback) applyCallback(currentColor);
                    close();
                    return true;
                }
                if (btnCancel->handleClick(mPos)) {
                    close();
                    return true;
                }

                // Check presets
                for (const auto& p : presets) {
                    if (p.box.getGlobalBounds().contains(mPos)) {
                        currentColor = p.color;
                        updateVisuals();
                        return true;
                    }
                }

                // Check sliders click
                if (rBarBg.getGlobalBounds().contains(mPos)) {
                    draggingChannel = 0;
                    updateSliderFromMouse(0, mPos.x);
                    return true;
                }
                if (gBarBg.getGlobalBounds().contains(mPos)) {
                    draggingChannel = 1;
                    updateSliderFromMouse(1, mPos.x);
                    return true;
                }
                if (bBarBg.getGlobalBounds().contains(mPos)) {
                    draggingChannel = 2;
                    updateSliderFromMouse(2, mPos.x);
                    return true;
                }

                // Click inside panel consumed
                if (panel.getGlobalBounds().contains(mPos)) {
                    return true;
                }

                // Click outside panel closes dialog
                close();
                return true;
            }
        }

        if (const auto* mouseRel = event.getIf<sf::Event::MouseButtonReleased>()) {
            if (mouseRel->button == sf::Mouse::Button::Left) {
                draggingChannel = -1;
            }
        }

        if (const auto* mouseMove = event.getIf<sf::Event::MouseMoved>()) {
            sf::Vector2f mPos = window.mapPixelToCoords(mouseMove->position);
            if (draggingChannel >= 0) {
                updateSliderFromMouse(draggingChannel, mPos.x);
                return true;
            }
        }

        return true; // Modal blocks other inputs while active
    }

    void update(float dt) {
        if (!active) return;
        btnApply->update(dt);
        btnCancel->update(dt);
    }

    void draw(sf::RenderTarget& target) const {
        if (!active) return;
        target.draw(backdrop);
        target.draw(panel);
        target.draw(titleText);
        target.draw(previewBox);
        target.draw(hexText);

        target.draw(rLabel);
        target.draw(rBarBg);
        target.draw(rBarFill);

        target.draw(gLabel);
        target.draw(gBarBg);
        target.draw(gBarFill);

        target.draw(bLabel);
        target.draw(bBarBg);
        target.draw(bBarFill);

        for (const auto& p : presets) {
            target.draw(p.box);
        }

        btnApply->draw(target);
        btnCancel->draw(target);
    }
};
