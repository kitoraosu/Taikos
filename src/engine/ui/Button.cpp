#include "Button.hpp"
#include <algorithm>
#include <cmath>

Button::Button(const sf::Vector2f& position, const sf::Vector2f& size,
               const std::string& label, const sf::Font& font, unsigned int charSize,
               const sf::Color& color, std::function<void()> callback)
    : shape(size), text(font, label, charSize), baseColor(color), onClick(callback)
{
    hoverColor = sf::Color(
        std::min(baseColor.r + 40, 255),
        std::min(baseColor.g + 40, 255),
        std::min(baseColor.b + 40, 255),
        baseColor.a
    );
    textColor = sf::Color::White;

    shape.setFillColor(baseColor);
    shape.setOutlineThickness(1.5f);
    shape.setOutlineColor(sf::Color(255, 255, 255, 70));
    text.setFillColor(textColor);

    setPosition(position);
}

void Button::setPosition(const sf::Vector2f& pos) {
    basePosition = pos;
    shape.setPosition(pos);

    sf::FloatRect textBounds = text.getLocalBounds();
    sf::Vector2f shapeSize = shape.getSize();

    float textX = pos.x + (shapeSize.x - textBounds.size.x) / 2.0f - textBounds.position.x;
    float textY = pos.y + (shapeSize.y - textBounds.size.y) / 2.0f - textBounds.position.y;
    text.setPosition({ std::round(textX), std::round(textY) });
}

void Button::setText(const std::string& label) {
    text.setString(label);
    setPosition(basePosition);
}

void Button::setColors(const sf::Color& base, const sf::Color& hover, const sf::Color& textCol) {
    baseColor = base;
    hoverColor = hover;
    textColor = textCol;
    shape.setFillColor(hovered ? hoverColor : baseColor);
    text.setFillColor(textColor);
}

bool Button::contains(const sf::Vector2f& point) const {
    return shape.getGlobalBounds().contains(point);
}

void Button::updateHover(const sf::Vector2f& mousePos) {
    hovered = contains(mousePos);
}

void Button::update(float dt) {
    if (hovered) {
        animProgress = std::min(1.0f, animProgress + dt * 10.0f);
    } else {
        animProgress = std::max(0.0f, animProgress - dt * 8.0f);
    }

    // Плавная интерполяция цвета
    sf::Color currentBg(
        static_cast<std::uint8_t>(baseColor.r + (hoverColor.r - baseColor.r) * animProgress),
        static_cast<std::uint8_t>(baseColor.g + (hoverColor.g - baseColor.g) * animProgress),
        static_cast<std::uint8_t>(baseColor.b + (hoverColor.b - baseColor.b) * animProgress),
        baseColor.a
    );
    shape.setFillColor(currentBg);

    std::uint8_t outlineAlpha = static_cast<std::uint8_t>(70 + 130 * animProgress);
    shape.setOutlineColor(sf::Color(255, 255, 255, outlineAlpha));

    // Небольшой подъем на 2.5px вверх при наведении
    float offsetY = -2.5f * animProgress;
    shape.setPosition({ basePosition.x, basePosition.y + offsetY });

    sf::FloatRect textBounds = text.getLocalBounds();
    sf::Vector2f shapeSize = shape.getSize();
    float textX = basePosition.x + (shapeSize.x - textBounds.size.x) / 2.0f - textBounds.position.x;
    float textY = basePosition.y + offsetY + (shapeSize.y - textBounds.size.y) / 2.0f - textBounds.position.y;
    text.setPosition({ std::round(textX), std::round(textY) });
}

bool Button::handleClick(const sf::Vector2f& mousePos) {
    if (contains(mousePos)) {
        if (onClick) onClick();
        return true;
    }
    return false;
}

void Button::draw(sf::RenderTarget& target) const {
    target.draw(shape);
    target.draw(text);
}
