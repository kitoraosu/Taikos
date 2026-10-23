#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include "GameContext.hpp"
#include "../engine/screens/ScreenManager.hpp"
#include "../engine/audio/audio.hpp"
#include "../engine/configmanager/configmanager.hpp"
#include "../engine/ui/FPSCounter.hpp"
#include "../engine/ui/VolumeOverlay.hpp"

class GameApp {
private:
    sf::RenderWindow window;
    sf::View view;
    sf::Font font;
    Audio audio;
    ConfigFile config;
    ScreenManager screenManager;

    FPSCounter fpsCounter;
    VolumeOverlay volumeOverlay;

    bool isAltDown = false;
    bool isCtrlDown = false;

    void handleGlobalEvent(const sf::Event& event, GameContext& ctx);
    void updateViewSize(unsigned int width, unsigned int height);

public:
    GameApp();
    ~GameApp() = default;

    void run();
    void runScreenshots();
};

