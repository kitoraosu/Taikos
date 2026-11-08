#pragma once

#include "IScreen.hpp"
#include "../beatmap/BeatmapTypes.hpp"
#include "../ui/Button.hpp"
#include "../ui/BackgroundRenderer.hpp"
#include <memory>

class ResultScreen : public IScreen {
private:
    const sf::Font& font;
    TaikoScore score;
    BackgroundRenderer bgRenderer;

    sf::Text titleText;
    sf::Text mapText;
    sf::Text gradeText;
    sf::Text scoreText;
    sf::Text accText;
    sf::Text comboText;
    sf::Text countsText;
    sf::Text ppText;

    std::unique_ptr<Button> retryBtn;
    std::unique_ptr<Button> backBtn;

public:
    ResultScreen(const sf::Font& font);

    void onEnter(GameContext& ctx) override;
    void handleEvent(const sf::Event& event, GameContext& ctx) override;
    void update(float dt, GameContext& ctx) override;
    void render(sf::RenderTarget& target, GameContext& ctx) override;

    GameState getState() const override { return GameState::GameResults; }
};

