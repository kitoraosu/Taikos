#pragma once

#include "IScreen.hpp"
#include "../beatmap/Beatmap.hpp"
#include "../beatmap/BeatmapTypes.hpp"
#include "../ui/Button.hpp"
#include "../ui/BackgroundRenderer.hpp"
#include "../storyboard/StoryboardRenderer.hpp"
#include "../video/VideoPlayer.hpp"
#include "../ui/HitErrorBar.hpp"
#include "../beatmap/RosuPP.hpp"
#include "../rails/RailSystem.hpp"
#include <vector>
#include <deque>
#include <memory>

struct HitEffect {
    sf::Vector2f position;
    sf::Color color;
    float radius;
    float lifetime = 0.0f;
    float maxLifetime = 0.35f;
};

struct JudgementEffect {
    std::string text;
    sf::Color color;
    sf::Vector2f position;
    float lifetime = 0.0f;
    float maxLifetime = 0.5f;
};

class GameplayScreen : public IScreen {
private:
    const sf::Font& font;
    Beatmap beatmap;
    TaikoScore score;
    BackgroundRenderer bgRenderer;
    StoryboardRenderer storyboardRenderer;
    VideoPlayer videoPlayer;
    float comboScale = 1.0f;
    float drumScale = 1.0f;

    // Текстуры нот
    sf::Texture hitCircleTex;
    sf::Texture hitCircleOverTex;
    bool texturesLoaded = false;

    // Элементы трека
    sf::RectangleShape trackBg;
    sf::RectangleShape trackBorderTop;
    sf::RectangleShape trackBorderBottom;
    sf::CircleShape hitTargetOuter;
    sf::CircleShape hitTargetInner;

    // Барабан слева
    sf::CircleShape drumRim;
    sf::CircleShape drumCenter;
    sf::RectangleShape drumLeftKat;
    sf::RectangleShape drumRightKat;
    sf::RectangleShape drumLeftDon;
    sf::RectangleShape drumRightDon;

    // Состояния нажатия клавиш для подсветки
    bool keyKatLeftDown = false;
    bool keyDonLeftDown = false;
    bool keyDonRightDown = false;
    bool keyKatRightDown = false;

    // HUD элементы
    sf::Text scoreText;
    sf::Text comboText;
    sf::Text accText;
    sf::Text ppText;
    sf::Text modsHudText;
    sf::Text songTitleText;
    sf::RectangleShape progressBarBg;
    sf::RectangleShape progressBar;

    // UR / Hit Error Bar & rosu-pp & Rails
    HitErrorBar hitErrorBar;
    RosuBeatmapHandle rosuHandle;
    Rails::RailManager railManager;
    double currentPP = 0.0;
    float noteSpeedMultiplier = 1.0f;
    float initialSongSpeed = 1.0f;
    double hitWindow300 = 35.0;
    double hitWindow100 = 80.0;
    double hitWindow50 = 95.0;

    // Эффекты
    std::vector<HitEffect> hitEffects;
    std::vector<JudgementEffect> judgementEffects;

    // Тайминг и состояние игры
    bool isPaused = false;
    bool isFinished = false;
    bool audioStarted = false;
    sf::Clock leadInClock;
    int leadInMs = 0;
    double currentAudioPos = 0.0;
    size_t nextNoteIndex = 0;

    // Пауза UI
    sf::RectangleShape pauseOverlay;
    sf::Text pauseTitle;
    std::unique_ptr<Button> resumeBtn;
    std::unique_ptr<Button> retryBtn;
    std::unique_ptr<Button> quitBtn;

    void processHit(TaikoColor keyColor, GameContext& ctx);
    void triggerHitEffect(const sf::Vector2f& pos, const sf::Color& col, float radius);
    void triggerJudgementEffect(Judgement j, int offset);
    void restartGame(GameContext& ctx);

public:
    GameplayScreen(const sf::Font& font);

    void onEnter(GameContext& ctx) override;
    void onExit(GameContext& ctx) override;
    void handleEvent(const sf::Event& event, GameContext& ctx) override;
    void update(float dt, GameContext& ctx) override;
    void render(sf::RenderTarget& target, GameContext& ctx) override;

    GameState getState() const override { return GameState::GamePlaying; }
};

