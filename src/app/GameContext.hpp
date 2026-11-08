#pragma once

#include <SFML/Graphics.hpp>
#include <optional>
#include "../engine/audio/audio.hpp"
#include "../engine/configmanager/configmanager.hpp"
#include "../engine/beatmap/Beatmap.hpp"
#include "../engine/mods/ModManager.hpp"

class ScreenManager;

struct GameContext {
    sf::RenderWindow& window;
    Audio& audio;
    ConfigFile& config;
    const sf::Font& font;
    ScreenManager& screenManager;

    std::optional<Beatmap> selectedBeatmap;
    TaikoScore lastScore;
    ModManager mods;
};

