#pragma once

#include "IScreen.hpp"
#include "../ui/Button.hpp"
#include "../ui/BackgroundRenderer.hpp"
#include <vector>
#include <memory>

class MenuIntroScreen : public IScreen {
private:
    sf::Text titleText;
    sf::Text subText;
    std::vector<std::unique_ptr<Button>> buttons;
    BackgroundRenderer bgRenderer;

public:
    MenuIntroScreen(const sf::Font& font);

    void onEnter(GameContext& ctx) override;
    void handleEvent(const sf::Event& event, GameContext& ctx) override;
    void update(float dt, GameContext& ctx) override;
    void render(sf::RenderTarget& target, GameContext& ctx) override;

    GameState getState() const override { return GameState::MenuIntro; }
};

