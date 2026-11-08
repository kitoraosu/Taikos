#pragma once

#include "IScreen.hpp"
#include "../ui/Button.hpp"
#include "../ui/ColorPicker.hpp"
#include "../ui/BackgroundRenderer.hpp"
#include <vector>
#include <memory>
#include <string>

enum class RebindTarget {
    None,
    KatLeft,
    DonLeft,
    DonRight,
    KatRight
};

class SettingsScreen : public IScreen {
private:
    const sf::Font& font;
    BackgroundRenderer bgRenderer;

    sf::Text titleText;
    sf::Text sectionKeybinds;
    sf::Text sectionAudio;
    sf::Text sectionGameplay;
    sf::Text sectionColors;

    // Keybind buttons
    std::unique_ptr<Button> btnKeyKatL;
    std::unique_ptr<Button> btnKeyDonL;
    std::unique_ptr<Button> btnKeyDonR;
    std::unique_ptr<Button> btnKeyKatR;

    // Audio controls
    sf::Text musicVolText;
    std::unique_ptr<Button> btnMusicMinus;
    std::unique_ptr<Button> btnMusicPlus;

    sf::Text hitsoundVolText;
    std::unique_ptr<Button> btnHitsoundMinus;
    std::unique_ptr<Button> btnHitsoundPlus;

    // Feature toggles
    std::unique_ptr<Button> btnStoryboard;
    std::unique_ptr<Button> btnMenuStoryboard;
    std::unique_ptr<Button> btnVideo;
    std::unique_ptr<Button> btnNoteLimiter;
    sf::Text noteLimitText;
    std::unique_ptr<Button> btnLimitMinus;
    std::unique_ptr<Button> btnLimitPlus;
    std::unique_ptr<Button> btnLimitPreset25;
    std::unique_ptr<Button> btnLimitPreset50;
    std::unique_ptr<Button> btnLimitPreset100;
    std::unique_ptr<Button> btnLimitPreset15k;
    std::unique_ptr<Button> btnLimitPresetInf;

    // FPS Limit
    sf::Text fpsLimitText;
    std::unique_ptr<Button> btnFps60;
    std::unique_ptr<Button> btnFps120;
    std::unique_ptr<Button> btnFps240;
    std::unique_ptr<Button> btnFpsUnlimit;

    // Skin Selector
    sf::Text skinTitleText;
    sf::Text currentSkinLabel;
    std::unique_ptr<Button> btnPrevSkin;
    std::unique_ptr<Button> btnNextSkin;

    // Colors
    sf::RectangleShape donColorBox;
    sf::RectangleShape kaColorBox;
    std::unique_ptr<Button> btnDonColorToggle;
    std::unique_ptr<Button> btnKaColorToggle;
    ColorPicker colorPicker;

    // Navigation
    std::unique_ptr<Button> btnBack;

    RebindTarget currentRebind = RebindTarget::None;

    std::vector<Button*> allButtons;

    void refreshUI(GameContext& ctx);
    void playTestSound(GameContext& ctx);

public:
    SettingsScreen(const sf::Font& font);

    void onEnter(GameContext& ctx) override;
    void onExit(GameContext& ctx) override;
    void handleEvent(const sf::Event& event, GameContext& ctx) override;
    void update(float dt, GameContext& ctx) override;
    void render(sf::RenderTarget& target, GameContext& ctx) override;

    GameState getState() const override { return GameState::SettingsMain; }
};

