#include "GameApp.hpp"
#include "../engine/filesystem/filesystem.hpp"
#include "../engine/screens/MenuIntroScreen.hpp"
#include "../engine/screens/SongSelectScreen.hpp"
#include "../engine/screens/GameplayScreen.hpp"
#include "../engine/screens/ResultScreen.hpp"
#include "../engine/screens/SettingsScreen.hpp"
#include "../engine/screens/UpdateMapsScreen.hpp"
#include <iostream>

GameApp::GameApp()
    : window(sf::VideoMode({ 1280, 720 }), "Taikos", sf::Style::Titlebar | sf::Style::Resize | sf::Style::Close),
      view(sf::FloatRect({ 0.0f, 0.0f }, { 1280.0f, 720.0f })),
      font(resolve_asset_path("assets/arial.ttf")),
      fpsCounter(font)
{
    // Ограничение кадров из конфига (0 = unlimit, 60, 120, 240)
    int fpsLimit = config.getFpsLimit();
    window.setFramerateLimit(fpsLimit > 0 ? fpsLimit : 0);
    window.setView(view);

    // Инициализация звуков и громкости из конфига
    audio.loadDefault();
    audio.setSoundsVolume(config.getSoundsVol());
    audio.setAudioVolume(config.getMisucVol());

    // Создаем экраны
    screenManager.registerScreen(GameState::MenuIntro, std::make_unique<MenuIntroScreen>(font));
    screenManager.registerScreen(GameState::MenuSongSelection, std::make_unique<SongSelectScreen>(font));
    screenManager.registerScreen(GameState::GamePlaying, std::make_unique<GameplayScreen>(font));
    screenManager.registerScreen(GameState::GameResults, std::make_unique<ResultScreen>(font));
    screenManager.registerScreen(GameState::SettingsMain, std::make_unique<SettingsScreen>(font));
    screenManager.registerScreen(GameState::UpdateMaps, std::make_unique<UpdateMapsScreen>(font));

    // Убедимся, что папка Songs существует
    get_songs_path();
}

void GameApp::updateViewSize(unsigned int winWidth, unsigned int winHeight) {
    if (winWidth == 0 || winHeight == 0) return;

    float targetRatio = 1280.0f / 720.0f;
    float currentRatio = static_cast<float>(winWidth) / static_cast<float>(winHeight);

    float viewWidth = 1.0f;
    float viewHeight = 1.0f;
    float viewX = 0.0f;
    float viewY = 0.0f;

    if (currentRatio >= targetRatio) {
        viewWidth = targetRatio / currentRatio;
        viewX = (1.0f - viewWidth) / 2.0f;
    } else {
        viewHeight = currentRatio / targetRatio;
        viewY = (1.0f - viewHeight) / 2.0f;
    }

    view.setViewport(sf::FloatRect({ viewX, viewY }, { viewWidth, viewHeight }));
    window.setView(view);
}

void GameApp::handleGlobalEvent(const sf::Event& event, GameContext& ctx) {
    if (event.is<sf::Event::Closed>()) {
        window.close();
        return;
    }

    if (const auto* resized = event.getIf<sf::Event::Resized>()) {
        updateViewSize(resized->size.x, resized->size.y);
    }

    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        if (keyPressed->code == sf::Keyboard::Key::LAlt || keyPressed->code == sf::Keyboard::Key::RAlt) {
            isAltDown = true;
        } else if (keyPressed->code == sf::Keyboard::Key::LControl || keyPressed->code == sf::Keyboard::Key::RControl) {
            isCtrlDown = true;
        }
    }

    if (const auto* keyReleased = event.getIf<sf::Event::KeyReleased>()) {
        if (keyReleased->code == sf::Keyboard::Key::LAlt || keyReleased->code == sf::Keyboard::Key::RAlt) {
            isAltDown = false;
        } else if (keyReleased->code == sf::Keyboard::Key::LControl || keyReleased->code == sf::Keyboard::Key::RControl) {
            isCtrlDown = false;
        }
    }

    // Регулировка громкости: Alt + скролл (музыка), Ctrl + скролл (звуки)
    if (const auto* scroll = event.getIf<sf::Event::MouseWheelScrolled>()) {
        if (isAltDown) {
            if (scroll->delta > 0) audio.upAudioVol();
            else if (scroll->delta < 0) audio.downAudioVol();
            config.setMisucVol(audio.getMusicVolume());
            volumeOverlay.trigger();
        } else if (isCtrlDown) {
            if (scroll->delta > 0) audio.upSoundsVol();
            else if (scroll->delta < 0) audio.downSoundsVol();
            config.setSoundsVol(audio.getSoundVolume());
            volumeOverlay.trigger();
        }
    }
}

void GameApp::run() {
    GameContext ctx{
        window,
        audio,
        config,
        font,
        screenManager,
        std::nullopt,
        TaikoScore(),
        ModManager()
    };

    // Стартовый экран: Главное меню
    screenManager.setInitialScreen(GameState::MenuIntro, ctx);

    sf::Clock clock;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.1f) dt = 0.1f; // Защита от спайков

        // Опрос событий
        while (std::optional<sf::Event> event = window.pollEvent()) {
            handleGlobalEvent(*event, ctx);
            screenManager.handleEvent(*event, ctx);
        }

        // Обновление
        audio.update(dt);
        screenManager.update(dt, ctx);
        fpsCounter.update(dt);
        volumeOverlay.update(audio.getSoundVolume(), audio.getMusicVolume());

        // Отрисовка
        window.clear(sf::Color(15, 15, 20));

        screenManager.render(window, ctx);
        volumeOverlay.draw(window);
        fpsCounter.draw(window);

        window.display();
    }

    // Сохранение конфига при выходе
    config.saveConfig();
}

void GameApp::runScreenshots() {
    GameContext ctx{
        window,
        audio,
        config,
        font,
        screenManager,
        std::nullopt,
        TaikoScore(),
        ModManager()
    };

    auto saveShot = [&](const std::string& path) {
        window.clear(sf::Color(15, 15, 20));
        screenManager.render(window, ctx);
        sf::Texture tex(window.getSize());
        tex.update(window);
        window.display();
        std::error_code ec;
        fs::create_directories(fs::path(path).parent_path(), ec);
        tex.copyToImage().saveToFile(path);
    };

    screenManager.setInitialScreen(GameState::MenuIntro, ctx);
    for (int i = 0; i < 5; ++i) screenManager.update(0.05f, ctx);
    saveShot("assets/screenshots/menu.png");

    screenManager.setInitialScreen(GameState::SettingsMain, ctx);
    for (int i = 0; i < 5; ++i) screenManager.update(0.05f, ctx);
    saveShot("assets/screenshots/settings.png");

    screenManager.setInitialScreen(GameState::MenuSongSelection, ctx);
    for (int i = 0; i < 5; ++i) screenManager.update(0.05f, ctx);
    sf::Event keyDown = sf::Event::KeyPressed{ sf::Keyboard::Key::Down, sf::Keyboard::Scancode::Down, false, false, false, false };
    screenManager.handleEvent(keyDown, ctx);
    sf::Event keyEnter = sf::Event::KeyPressed{ sf::Keyboard::Key::Enter, sf::Keyboard::Scancode::Enter, false, false, false, false };
    screenManager.handleEvent(keyEnter, ctx);
    screenManager.handleEvent(keyDown, ctx);
    for (int i = 0; i < 20; ++i) screenManager.update(0.05f, ctx);
    saveShot("assets/screenshots/song_select.png");

    // Open Mods Modal and capture screenshot
    sf::Event keyF1 = sf::Event::KeyPressed{ sf::Keyboard::Key::F1, sf::Keyboard::Scancode::F1, false, false, false, false };
    screenManager.handleEvent(keyF1, ctx);
    screenManager.update(0.05f, ctx);
    saveShot("assets/screenshots/mod_select.png");
}

