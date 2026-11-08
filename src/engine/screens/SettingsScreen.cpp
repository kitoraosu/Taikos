#include "SettingsScreen.hpp"
#include "../../app/GameContext.hpp"
#include "ScreenManager.hpp"
#include "../skin/SkinManager.hpp"
#include <iomanip>
#include <sstream>

SettingsScreen::SettingsScreen(const sf::Font& f)
    : font(f),
      titleText(font, "SETTINGS & OPTIONS", 36),
      sectionKeybinds(font, "KEY BINDINGS (TAIKO CONTROLS)", 22),
      sectionAudio(font, "AUDIO VOLUMES (STEP: 2.5%)", 22),
      sectionGameplay(font, "STORYBOARD & PERFORMANCE", 22),
      sectionColors(font, "NOTE COLOURS", 22),
      musicVolText(font, "Music: 10.0%", 20),
      hitsoundVolText(font, "HitSounds: 10.0%", 20),
      noteLimitText(font, "Max Notes on Screen: 50", 20),
      fpsLimitText(font, "Frame Rate Limit: Unlimited", 20),
      skinTitleText(font, "Active Skin:", 20),
      currentSkinLabel(font, "Default", 20),
      colorPicker(f)
{
    // Title styling
    titleText.setFillColor(sf::Color(255, 200, 100));
    titleText.setStyle(sf::Text::Bold);
    titleText.setPosition({ 80.0f, 35.0f });

    // Section headers
    auto setupHeader = [](sf::Text& t, float x, float y) {
        t.setFillColor(sf::Color(180, 200, 240));
        t.setStyle(sf::Text::Bold);
        t.setPosition({ x, y });
    };

    setupHeader(sectionKeybinds, 80.0f, 100.0f);
    setupHeader(sectionAudio, 80.0f, 240.0f);
    setupHeader(sectionColors, 80.0f, 400.0f);
    setupHeader(sectionGameplay, 680.0f, 100.0f);

    musicVolText.setFillColor(sf::Color::White);
    musicVolText.setPosition({ 80.0f, 285.0f });

    hitsoundVolText.setFillColor(sf::Color::White);
    hitsoundVolText.setPosition({ 80.0f, 345.0f });

    noteLimitText.setFillColor(sf::Color::White);
    noteLimitText.setPosition({ 680.0f, 345.0f });

    // Keybind buttons
    btnKeyKatL = std::make_unique<Button>(sf::Vector2f(80.0f, 140.0f), sf::Vector2f(125.0f, 50.0f), "Kat L: D", font, 20, sf::Color(40, 80, 140));
    btnKeyDonL = std::make_unique<Button>(sf::Vector2f(215.0f, 140.0f), sf::Vector2f(125.0f, 50.0f), "Don L: F", font, 20, sf::Color(140, 50, 60));
    btnKeyDonR = std::make_unique<Button>(sf::Vector2f(350.0f, 140.0f), sf::Vector2f(125.0f, 50.0f), "Don R: J", font, 20, sf::Color(140, 50, 60));
    btnKeyKatR = std::make_unique<Button>(sf::Vector2f(485.0f, 140.0f), sf::Vector2f(125.0f, 50.0f), "Kat R: K", font, 20, sf::Color(40, 80, 140));

    // Audio +/- buttons
    btnMusicMinus = std::make_unique<Button>(sf::Vector2f(360.0f, 280.0f), sf::Vector2f(45.0f, 35.0f), "-", font, 22, sf::Color(70, 70, 90));
    btnMusicPlus  = std::make_unique<Button>(sf::Vector2f(415.0f, 280.0f), sf::Vector2f(45.0f, 35.0f), "+", font, 22, sf::Color(70, 70, 90));

    btnHitsoundMinus = std::make_unique<Button>(sf::Vector2f(360.0f, 340.0f), sf::Vector2f(45.0f, 35.0f), "-", font, 22, sf::Color(70, 70, 90));
    btnHitsoundPlus  = std::make_unique<Button>(sf::Vector2f(415.0f, 340.0f), sf::Vector2f(45.0f, 35.0f), "+", font, 22, sf::Color(70, 70, 90));

    // Colors
    donColorBox.setSize({ 35.0f, 35.0f });
    donColorBox.setPosition({ 80.0f, 440.0f });
    donColorBox.setOutlineThickness(2.0f);
    donColorBox.setOutlineColor(sf::Color::White);

    btnDonColorToggle = std::make_unique<Button>(sf::Vector2f(125.0f, 440.0f), sf::Vector2f(180.0f, 35.0f), "Pick Don Color", font, 18, sf::Color(140, 50, 60));

    kaColorBox.setSize({ 35.0f, 35.0f });
    kaColorBox.setPosition({ 340.0f, 440.0f });
    kaColorBox.setOutlineThickness(2.0f);
    kaColorBox.setOutlineColor(sf::Color::White);

    btnKaColorToggle = std::make_unique<Button>(sf::Vector2f(385.0f, 440.0f), sf::Vector2f(180.0f, 35.0f), "Pick Ka Color", font, 18, sf::Color(40, 80, 140));

    // Gameplay & Visual toggles
    btnStoryboard     = std::make_unique<Button>(sf::Vector2f(680.0f, 140.0f), sf::Vector2f(280.0f, 40.0f), "Storyboard: ON", font, 18, sf::Color(50, 110, 80));
    btnMenuStoryboard = std::make_unique<Button>(sf::Vector2f(680.0f, 190.0f), sf::Vector2f(280.0f, 40.0f), "Menu Storyboard: ON", font, 18, sf::Color(50, 110, 80));
    btnVideo          = std::make_unique<Button>(sf::Vector2f(680.0f, 240.0f), sf::Vector2f(280.0f, 40.0f), "Video: ON", font, 18, sf::Color(50, 110, 80));
    btnNoteLimiter    = std::make_unique<Button>(sf::Vector2f(680.0f, 295.0f), sf::Vector2f(280.0f, 40.0f), "Note Limiter: OFF", font, 18, sf::Color(90, 70, 60));

    btnLimitMinus = std::make_unique<Button>(sf::Vector2f(960.0f, 340.0f), sf::Vector2f(45.0f, 35.0f), "-", font, 22, sf::Color(70, 70, 90));
    btnLimitPlus  = std::make_unique<Button>(sf::Vector2f(1015.0f, 340.0f), sf::Vector2f(45.0f, 35.0f), "+", font, 22, sf::Color(70, 70, 90));

    btnLimitPreset25  = std::make_unique<Button>(sf::Vector2f(680.0f, 400.0f), sf::Vector2f(60.0f, 35.0f), "25", font, 18, sf::Color(60, 60, 80));
    btnLimitPreset50  = std::make_unique<Button>(sf::Vector2f(750.0f, 400.0f), sf::Vector2f(60.0f, 35.0f), "50", font, 18, sf::Color(60, 60, 80));
    btnLimitPreset100 = std::make_unique<Button>(sf::Vector2f(820.0f, 400.0f), sf::Vector2f(60.0f, 35.0f), "100", font, 18, sf::Color(60, 60, 80));
    btnLimitPreset15k = std::make_unique<Button>(sf::Vector2f(890.0f, 400.0f), sf::Vector2f(60.0f, 35.0f), "15k", font, 18, sf::Color(60, 60, 80));
    btnLimitPresetInf = std::make_unique<Button>(sf::Vector2f(960.0f, 400.0f), sf::Vector2f(60.0f, 35.0f), "Inf", font, 18, sf::Color(60, 60, 80));

    // FPS Limit
    fpsLimitText.setFillColor(sf::Color::White);
    fpsLimitText.setPosition({ 680.0f, 455.0f });

    btnFps60      = std::make_unique<Button>(sf::Vector2f(680.0f, 490.0f), sf::Vector2f(70.0f, 35.0f), "60", font, 18, sf::Color(60, 60, 80));
    btnFps120     = std::make_unique<Button>(sf::Vector2f(760.0f, 490.0f), sf::Vector2f(70.0f, 35.0f), "120", font, 18, sf::Color(60, 60, 80));
    btnFps240     = std::make_unique<Button>(sf::Vector2f(840.0f, 490.0f), sf::Vector2f(70.0f, 35.0f), "240", font, 18, sf::Color(60, 60, 80));
    btnFpsUnlimit = std::make_unique<Button>(sf::Vector2f(920.0f, 490.0f), sf::Vector2f(100.0f, 35.0f), "Unlimit", font, 18, sf::Color(60, 60, 80));

    // Skin Selector
    skinTitleText.setFillColor(sf::Color::White);
    skinTitleText.setPosition({ 680.0f, 535.0f });

    btnPrevSkin = std::make_unique<Button>(sf::Vector2f(680.0f, 565.0f), sf::Vector2f(45.0f, 35.0f), "<", font, 18, sf::Color(60, 60, 80));
    currentSkinLabel.setFillColor(sf::Color(255, 215, 60));
    currentSkinLabel.setPosition({ 735.0f, 570.0f });
    btnNextSkin = std::make_unique<Button>(sf::Vector2f(975.0f, 565.0f), sf::Vector2f(45.0f, 35.0f), ">", font, 18, sf::Color(60, 60, 80));

    // Back button
    btnBack = std::make_unique<Button>(sf::Vector2f(490.0f, 620.0f), sf::Vector2f(300.0f, 50.0f), "Back to Main Menu", font, 22, sf::Color(80, 80, 110));

    // Register all buttons for hover/update
    allButtons = {
        btnKeyKatL.get(), btnKeyDonL.get(), btnKeyDonR.get(), btnKeyKatR.get(),
        btnMusicMinus.get(), btnMusicPlus.get(), btnHitsoundMinus.get(), btnHitsoundPlus.get(),
        btnDonColorToggle.get(), btnKaColorToggle.get(),
        btnStoryboard.get(), btnMenuStoryboard.get(), btnVideo.get(), btnNoteLimiter.get(),
        btnLimitMinus.get(), btnLimitPlus.get(),
        btnLimitPreset25.get(), btnLimitPreset50.get(), btnLimitPreset100.get(), btnLimitPreset15k.get(), btnLimitPresetInf.get(),
        btnFps60.get(), btnFps120.get(), btnFps240.get(), btnFpsUnlimit.get(),
        btnPrevSkin.get(), btnNextSkin.get(),
        btnBack.get()
    };
}

void SettingsScreen::playTestSound(GameContext& ctx) {
    ctx.audio.playSound("hitZ");
}

void SettingsScreen::refreshUI(GameContext& ctx) {
    // Keybind labels
    btnKeyKatL->setText(currentRebind == RebindTarget::KatLeft ? "[ PRESS KEY ]" : "Kat L: " + keyToString(ctx.config.getKeyKatLeft()));
    btnKeyDonL->setText(currentRebind == RebindTarget::DonLeft ? "[ PRESS KEY ]" : "Don L: " + keyToString(ctx.config.getKeyDonLeft()));
    btnKeyDonR->setText(currentRebind == RebindTarget::DonRight ? "[ PRESS KEY ]" : "Don R: " + keyToString(ctx.config.getKeyDonRight()));
    btnKeyKatR->setText(currentRebind == RebindTarget::KatRight ? "[ PRESS KEY ]" : "Kat R: " + keyToString(ctx.config.getKeyKatRight()));

    // Audio text
    std::ostringstream ssMusic;
    ssMusic << "Music: " << std::fixed << std::setprecision(1) << (ctx.config.getMusicVol() * 100.0f) << "%";
    musicVolText.setString(ssMusic.str());

    std::ostringstream ssHits;
    ssHits << "HitSounds: " << std::fixed << std::setprecision(1) << (ctx.config.getSoundsVol() * 100.0f) << "%";
    hitsoundVolText.setString(ssHits.str());

    // Storyboard button
    bool sb = ctx.config.isStoryboardEnabled();
    btnStoryboard->setText(sb ? "Storyboard: ENABLED" : "Storyboard: DISABLED");
    btnStoryboard->setColors(sb ? sf::Color(40, 110, 60) : sf::Color(80, 50, 50),
                             sb ? sf::Color(60, 140, 80) : sf::Color(100, 70, 70), sf::Color::White);

    // Menu Storyboard preview button
    bool msb = ctx.config.isMenuStoryboardEnabled();
    btnMenuStoryboard->setText(msb ? "Menu Storyboard: ENABLED" : "Menu Storyboard: DISABLED");
    btnMenuStoryboard->setColors(msb ? sf::Color(40, 110, 60) : sf::Color(80, 50, 50),
                                 msb ? sf::Color(60, 140, 80) : sf::Color(100, 70, 70), sf::Color::White);

    // Video button
    bool vid = ctx.config.isVideoEnabled();
    btnVideo->setText(vid ? "Video: ENABLED" : "Video: DISABLED");
    btnVideo->setColors(vid ? sf::Color(40, 110, 60) : sf::Color(80, 50, 50),
                        vid ? sf::Color(60, 140, 80) : sf::Color(100, 70, 70), sf::Color::White);

    // Note limiter button
    bool nl = ctx.config.isNoteLimiterEnabled();
    btnNoteLimiter->setText(nl ? "Note Limiter: ENABLED" : "Note Limiter: DISABLED");
    btnNoteLimiter->setColors(nl ? sf::Color(40, 110, 60) : sf::Color(80, 50, 50),
                              nl ? sf::Color(60, 140, 80) : sf::Color(100, 70, 70), sf::Color::White);

    // Note limit count
    int limit = ctx.config.getMaxNotesOnScreen();
    if (limit >= 15000) {
        noteLimitText.setString("Max Notes on Screen: Unlimited (inf)");
    } else {
        noteLimitText.setString("Max Notes on Screen: " + std::to_string(limit));
    }

    // FPS Limit
    int fps = ctx.config.getFpsLimit();
    if (fps <= 0) {
        fpsLimitText.setString("Frame Rate Limit: Unlimited");
    } else {
        fpsLimitText.setString("Frame Rate Limit: " + std::to_string(fps) + " FPS");
    }

    auto setFpsBtnColor = [](Button* btn, bool active) {
        if (active) {
            btn->setColors(sf::Color(40, 110, 60), sf::Color(60, 140, 80), sf::Color::White);
        } else {
            btn->setColors(sf::Color(60, 60, 80), sf::Color(80, 80, 105), sf::Color(200, 200, 210));
        }
    };
    setFpsBtnColor(btnFps60.get(), fps == 60);
    setFpsBtnColor(btnFps120.get(), fps == 120);
    setFpsBtnColor(btnFps240.get(), fps == 240);
    setFpsBtnColor(btnFpsUnlimit.get(), fps <= 0);

    // Skin label
    std::string skin = ctx.config.getCurrentSkin();
    if (skin.length() > 16) skin = skin.substr(0, 14) + "...";
    currentSkinLabel.setString(skin);

    // Color previews
    donColorBox.setFillColor(ctx.config.getDonColour());
    kaColorBox.setFillColor(ctx.config.getKaColour());
}

void SettingsScreen::onEnter(GameContext& ctx) {
    ctx.window.setTitle("Taikos - Settings");
    currentRebind = RebindTarget::None;

    if (ctx.selectedBeatmap && !ctx.selectedBeatmap->backgroundFilename.empty()) {
        bgRenderer.load(ctx.selectedBeatmap->songDirectory / ctx.selectedBeatmap->backgroundFilename);
    }

    // Setup callbacks
    btnKeyKatL->setCallback([this, &ctx]() { currentRebind = RebindTarget::KatLeft; refreshUI(ctx); });
    btnKeyDonL->setCallback([this, &ctx]() { currentRebind = RebindTarget::DonLeft; refreshUI(ctx); });
    btnKeyDonR->setCallback([this, &ctx]() { currentRebind = RebindTarget::DonRight; refreshUI(ctx); });
    btnKeyKatR->setCallback([this, &ctx]() { currentRebind = RebindTarget::KatRight; refreshUI(ctx); });

    // Music volume +/-
    btnMusicMinus->setCallback([this, &ctx]() {
        float v = std::max(0.0f, ctx.config.getMusicVol() - 0.025f);
        ctx.config.setMusicVol(v);
        ctx.audio.setAudioVolume(v);
        refreshUI(ctx);
    });
    btnMusicPlus->setCallback([this, &ctx]() {
        float v = std::min(1.0f, ctx.config.getMusicVol() + 0.025f);
        ctx.config.setMusicVol(v);
        ctx.audio.setAudioVolume(v);
        refreshUI(ctx);
    });

    // HitSound volume +/-
    btnHitsoundMinus->setCallback([this, &ctx]() {
        float v = std::max(0.0f, ctx.config.getSoundsVol() - 0.025f);
        ctx.config.setSoundsVol(v);
        ctx.audio.setSoundsVolume(v);
        playTestSound(ctx);
        refreshUI(ctx);
    });
    btnHitsoundPlus->setCallback([this, &ctx]() {
        float v = std::min(1.0f, ctx.config.getSoundsVol() + 0.025f);
        ctx.config.setSoundsVol(v);
        ctx.audio.setSoundsVolume(v);
        playTestSound(ctx);
        refreshUI(ctx);
    });

    // Color pickers
    btnDonColorToggle->setCallback([this, &ctx]() {
        colorPicker.open("PICK DON COLOR", ctx.config.getDonColour(), [this, &ctx](sf::Color col) {
            ctx.config.setDonColour(col);
            refreshUI(ctx);
        });
    });

    btnKaColorToggle->setCallback([this, &ctx]() {
        colorPicker.open("PICK KAT COLOR", ctx.config.getKaColour(), [this, &ctx](sf::Color col) {
            ctx.config.setKaColour(col);
            refreshUI(ctx);
        });
    });

    // Storyboard toggle
    btnStoryboard->setCallback([this, &ctx]() {
        ctx.config.setStoryboardEnabled(!ctx.config.isStoryboardEnabled());
        refreshUI(ctx);
    });

    // Menu Storyboard toggle
    btnMenuStoryboard->setCallback([this, &ctx]() {
        ctx.config.setMenuStoryboardEnabled(!ctx.config.isMenuStoryboardEnabled());
        refreshUI(ctx);
    });

    // Video toggle
    btnVideo->setCallback([this, &ctx]() {
        ctx.config.setVideoEnabled(!ctx.config.isVideoEnabled());
        refreshUI(ctx);
    });

    // Note limiter toggle
    btnNoteLimiter->setCallback([this, &ctx]() {
        ctx.config.setNoteLimiterEnabled(!ctx.config.isNoteLimiterEnabled());
        refreshUI(ctx);
    });

    // Limiter adjustments
    btnLimitMinus->setCallback([this, &ctx]() {
        int cur = ctx.config.getMaxNotesOnScreen();
        if (cur > 100) cur -= 50;
        else if (cur > 20) cur -= 10;
        else cur = std::max(1, cur - 1);
        ctx.config.setMaxNotesOnScreen(cur);
        refreshUI(ctx);
    });

    btnLimitPlus->setCallback([this, &ctx]() {
        int cur = ctx.config.getMaxNotesOnScreen();
        if (cur >= 100) cur = std::min(15000, cur + 50);
        else cur += 10;
        ctx.config.setMaxNotesOnScreen(cur);
        refreshUI(ctx);
    });

    // Presets
    btnLimitPreset25->setCallback([this, &ctx]() { ctx.config.setMaxNotesOnScreen(25); refreshUI(ctx); });
    btnLimitPreset50->setCallback([this, &ctx]() { ctx.config.setMaxNotesOnScreen(50); refreshUI(ctx); });
    btnLimitPreset100->setCallback([this, &ctx]() { ctx.config.setMaxNotesOnScreen(100); refreshUI(ctx); });
    btnLimitPreset15k->setCallback([this, &ctx]() { ctx.config.setMaxNotesOnScreen(15000); refreshUI(ctx); });
    btnLimitPresetInf->setCallback([this, &ctx]() { ctx.config.setMaxNotesOnScreen(20000); refreshUI(ctx); });

    // FPS Limit callbacks
    btnFps60->setCallback([this, &ctx]() {
        ctx.config.setFpsLimit(60);
        ctx.window.setFramerateLimit(60);
        refreshUI(ctx);
    });
    btnFps120->setCallback([this, &ctx]() {
        ctx.config.setFpsLimit(120);
        ctx.window.setFramerateLimit(120);
        refreshUI(ctx);
    });
    btnFps240->setCallback([this, &ctx]() {
        ctx.config.setFpsLimit(240);
        ctx.window.setFramerateLimit(240);
        refreshUI(ctx);
    });
    btnFpsUnlimit->setCallback([this, &ctx]() {
        ctx.config.setFpsLimit(0);
        ctx.window.setFramerateLimit(0);
        refreshUI(ctx);
    });

    // Skin switcher callbacks
    btnPrevSkin->setCallback([this, &ctx]() {
        auto skins = SkinManager::getAvailableSkins();
        if (skins.empty()) return;
        std::string cur = ctx.config.getCurrentSkin();
        auto it = std::find(skins.begin(), skins.end(), cur);
        size_t idx = (it != skins.end()) ? static_cast<size_t>(std::distance(skins.begin(), it)) : 0;
        idx = (idx == 0) ? (skins.size() - 1) : (idx - 1);
        ctx.config.setCurrentSkin(skins[idx]);
        refreshUI(ctx);
    });

    btnNextSkin->setCallback([this, &ctx]() {
        auto skins = SkinManager::getAvailableSkins();
        if (skins.empty()) return;
        std::string cur = ctx.config.getCurrentSkin();
        auto it = std::find(skins.begin(), skins.end(), cur);
        size_t idx = (it != skins.end()) ? static_cast<size_t>(std::distance(skins.begin(), it)) : 0;
        idx = (idx + 1) % skins.size();
        ctx.config.setCurrentSkin(skins[idx]);
        refreshUI(ctx);
    });

    // Back button
    btnBack->setCallback([&ctx]() {
        ctx.config.saveConfig();
        ctx.screenManager.requestChangeScreen(GameState::MenuIntro);
    });

    refreshUI(ctx);
}

void SettingsScreen::onExit(GameContext& ctx) {
    ctx.config.saveConfig();
}

void SettingsScreen::handleEvent(const sf::Event& event, GameContext& ctx) {
    if (colorPicker.handleEvent(event, ctx.window)) return;

    // If currently rebinding a key, intercept KeyPressed
    if (currentRebind != RebindTarget::None) {
        if (const auto* keyPress = event.getIf<sf::Event::KeyPressed>()) {
            if (keyPress->code != sf::Keyboard::Key::Escape && keyPress->code != sf::Keyboard::Key::Unknown) {
                switch (currentRebind) {
                    case RebindTarget::KatLeft:  ctx.config.setKeyKatLeft(keyPress->code); break;
                    case RebindTarget::DonLeft:  ctx.config.setKeyDonLeft(keyPress->code); break;
                    case RebindTarget::DonRight: ctx.config.setKeyDonRight(keyPress->code); break;
                    case RebindTarget::KatRight: ctx.config.setKeyKatRight(keyPress->code); break;
                    default: break;
                }
            }
            currentRebind = RebindTarget::None;
            refreshUI(ctx);
            return;
        }
    }

    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>()) {
        sf::Vector2f mousePos = ctx.window.mapPixelToCoords(mouseMoved->position);
        for (auto* btn : allButtons) {
            btn->updateHover(mousePos);
        }
    }

    if (const auto* mousePress = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mousePress->button == sf::Mouse::Button::Left) {
            sf::Vector2f mousePos = ctx.window.mapPixelToCoords(mousePress->position);

            if (donColorBox.getGlobalBounds().contains(mousePos)) {
                colorPicker.open("PICK DON COLOR", ctx.config.getDonColour(), [this, &ctx](sf::Color col) {
                    ctx.config.setDonColour(col);
                    refreshUI(ctx);
                });
                return;
            }
            if (kaColorBox.getGlobalBounds().contains(mousePos)) {
                colorPicker.open("PICK KAT COLOR", ctx.config.getKaColour(), [this, &ctx](sf::Color col) {
                    ctx.config.setKaColour(col);
                    refreshUI(ctx);
                });
                return;
            }

            for (auto* btn : allButtons) {
                if (btn->handleClick(mousePos)) break;
            }
        }
    }

    if (const auto* keyPress = event.getIf<sf::Event::KeyPressed>()) {
        if (keyPress->code == sf::Keyboard::Key::Escape) {
            ctx.config.saveConfig();
            ctx.screenManager.requestChangeScreen(GameState::MenuIntro);
        }
    }
}

void SettingsScreen::update(float dt, GameContext& ctx) {
    for (auto* btn : allButtons) {
        btn->update(dt);
    }
    colorPicker.update(dt);
}

void SettingsScreen::render(sf::RenderTarget& target, GameContext& ctx) {
    bgRenderer.draw(target, 0.65f);

    target.draw(titleText);
    target.draw(sectionKeybinds);
    target.draw(sectionAudio);
    target.draw(sectionColors);
    target.draw(sectionGameplay);

    target.draw(musicVolText);
    target.draw(hitsoundVolText);
    target.draw(noteLimitText);
    target.draw(fpsLimitText);
    target.draw(skinTitleText);
    target.draw(currentSkinLabel);

    target.draw(donColorBox);
    target.draw(kaColorBox);

    for (auto* btn : allButtons) {
        btn->draw(target);
    }

    colorPicker.draw(target);
}

