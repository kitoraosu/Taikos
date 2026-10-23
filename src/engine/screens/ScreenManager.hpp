#pragma once

#include "IScreen.hpp"
#include "../ui/ScreenTransition.hpp"
#include <unordered_map>
#include <memory>

class ScreenManager {
private:
    std::unordered_map<GameState, std::unique_ptr<IScreen>> screens;
    IScreen* currentScreen = nullptr;
    GameState currentState = GameState::Loading;
    GameState pendingTargetState = GameState::Loading;
    bool switchTriggered = false;
    ScreenTransition transition;

    void doChangeScreen(GameState nextState, GameContext& ctx);

public:
    ScreenManager() = default;

    void registerScreen(GameState state, std::unique_ptr<IScreen> screen);
    void setInitialScreen(GameState state, GameContext& ctx);
    void requestChangeScreen(GameState nextState);

    void handleEvent(const sf::Event& event, GameContext& ctx);
    void update(float dt, GameContext& ctx);
    void render(sf::RenderTarget& target, GameContext& ctx);

    GameState getCurrentState() const { return currentState; }
    IScreen* getCurrentScreen() const { return currentScreen; }
};

