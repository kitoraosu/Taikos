#pragma once

#include <SFML/Graphics.hpp>
#include "../gamestates.hpp"

struct GameContext;

class IScreen {
public:
    virtual ~IScreen() = default;

    virtual void onEnter(GameContext& ctx) {}
    virtual void onExit(GameContext& ctx) {}

    virtual void handleEvent(const sf::Event& event, GameContext& ctx) = 0;
    virtual void update(float dt, GameContext& ctx) = 0;
    virtual void render(sf::RenderTarget& target, GameContext& ctx) = 0;

    virtual GameState getState() const = 0;
};

