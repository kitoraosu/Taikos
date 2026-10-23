#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <algorithm>
#include <cstdint>

class ScreenTransition {
public:
    enum class State {
        Idle,
        FadingOut,
        FadingIn
    };

private:
    State state = State::Idle;
    float elapsed = 0.0f;
    float duration = 0.22f;
    std::function<void()> onMidpoint;
    sf::RectangleShape fadeRect;

public:
    ScreenTransition() {
        fadeRect.setSize({ 1280.0f, 720.0f });
        fadeRect.setPosition({ 0.0f, 0.0f });
        fadeRect.setFillColor(sf::Color(0, 0, 0, 0));
    }

    bool isTransitioning() const {
        return state != State::Idle;
    }

    void startTransition(std::function<void()> midpointCallback, float transitionDuration = 0.22f) {
        onMidpoint = midpointCallback;
        duration = std::max(0.05f, transitionDuration);
        elapsed = 0.0f;
        state = State::FadingOut;
    }

    void update(float dt) {
        if (state == State::Idle) return;

        elapsed += dt;
        float progress = std::clamp(elapsed / duration, 0.0f, 1.0f);

        if (state == State::FadingOut) {
            float eased = progress * (2.0f - progress); // EaseOutQuad
            std::uint8_t alpha = static_cast<std::uint8_t>(eased * 255.0f);
            fadeRect.setFillColor(sf::Color(0, 0, 0, alpha));

            if (progress >= 1.0f) {
                if (onMidpoint) onMidpoint();
                state = State::FadingIn;
                elapsed = 0.0f;
            }
        } else if (state == State::FadingIn) {
            float eased = progress * (2.0f - progress); // EaseOutQuad for smooth fade in
            std::uint8_t alpha = static_cast<std::uint8_t>((1.0f - eased) * 255.0f);
            fadeRect.setFillColor(sf::Color(0, 0, 0, alpha));

            if (progress >= 1.0f) {
                state = State::Idle;
                fadeRect.setFillColor(sf::Color(0, 0, 0, 0));
            }
        }
    }

    void draw(sf::RenderTarget& target) const {
        if (state != State::Idle) {
            target.draw(fadeRect);
        }
    }
};
