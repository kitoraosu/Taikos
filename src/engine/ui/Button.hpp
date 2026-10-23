#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

class Button {
private:
    sf::RectangleShape shape;
    sf::Text text;
    sf::Color baseColor;
    sf::Color hoverColor;
    sf::Color textColor;
    std::function<void()> onClick;
    bool hovered = false;
    float animProgress = 0.0f;
    sf::Vector2f basePosition;

public:
    Button(const sf::Vector2f& position, const sf::Vector2f& size,
           const std::string& label, const sf::Font& font, unsigned int charSize = 22,
           const sf::Color& color = sf::Color(70, 70, 110, 220),
           std::function<void()> callback = nullptr);

    void setPosition(const sf::Vector2f& pos);
    sf::Vector2f getPosition() const { return basePosition; }
    sf::Vector2f getSize() const { return shape.getSize(); }

    void setText(const std::string& label);
    std::string getText() const { return text.getString(); }

    void setColors(const sf::Color& base, const sf::Color& hover, const sf::Color& textCol);
    void setCallback(std::function<void()> callback) { onClick = callback; }

    bool contains(const sf::Vector2f& point) const;
    void updateHover(const sf::Vector2f& mousePos);
    void update(float dt);
    bool handleClick(const sf::Vector2f& mousePos);

    void draw(sf::RenderTarget& target) const;
};

