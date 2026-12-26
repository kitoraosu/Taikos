#pragma once

#include "IScreen.hpp"
#include "../beatmap/Beatmap.hpp"
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <thread>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

class UpdateMapsScreen : public IScreen {
public:
    explicit UpdateMapsScreen(const sf::Font& font);
    ~UpdateMapsScreen() override;

    void onEnter(GameContext& ctx) override;
    void onExit(GameContext& ctx) override;

    void handleEvent(const sf::Event& event, GameContext& ctx) override;
    void update(float dt, GameContext& ctx) override;
    void render(sf::RenderTarget& target, GameContext& ctx) override;

    GameState getState() const override { return GameState::UpdateMaps; }

private:
    void startWorker();
    void stopWorker();
    void runScanWorker();
    void runScanWorkerImpl();

    const sf::Font& font;

    // Visual elements
    sf::RectangleShape bgShape;
    sf::RectangleShape barOutline;
    sf::RectangleShape barFill;

    sf::Text titleText;
    sf::Text statusText;
    sf::Text countText;
    sf::Text currentMapText;
    sf::Text hintText;

    // Multi-threading state
    std::thread workerThread;
    std::atomic<bool> isRunning{false};
    std::atomic<bool> shouldCancel{false};
    std::atomic<bool> isDone{false};
    std::atomic<int> currentCount{0};
    std::atomic<int> totalCount{-1}; // -1 means counting in progress

    // Phase 0 = extracting archives, phase 1 = parsing .osu files.
    std::atomic<int> scanPhase{0};
    std::atomic<float> extractProgress{0.0f};
    std::atomic<uint64_t> extractArchiveIndex{0};
    std::atomic<uint64_t> extractArchiveTotal{0};
    std::atomic<uint64_t> extractFailedCount{0};

    std::mutex statusMutex;
    std::string currentSongTitle;
    std::string extractArchiveName;

    float smoothProgress = 0.0f;
    float pulseTimer = 0.0f;
    int renderedPhase = -1;
    bool hasRequestedExit = false;
};

