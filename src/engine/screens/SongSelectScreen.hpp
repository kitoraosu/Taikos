#pragma once

#include "IScreen.hpp"
#include "../beatmap/Beatmap.hpp"
#include "../ui/Button.hpp"
#include "../ui/BackgroundRenderer.hpp"
#include "../storyboard/StoryboardRenderer.hpp"
#include <vector>
#include <memory>
#include <string>
#include <thread>
#include <atomic>
#include <mutex>

struct MapsetGroup {
    std::string title;
    std::string artist;
    std::string creator;
    fs::path songDirectory;
    std::vector<Beatmap> difficulties;
    bool isExpanded = true;
    std::string storyboardFilename;
};

struct CarouselItem {
    enum class Type { Mapset, Difficulty } type;
    size_t setIndex = 0;
    size_t diffIndex = 0;
    std::string mainText;
    std::string subText;
    sf::Color badgeColor;
};

class SongSelectScreen : public IScreen {
private:
    const sf::Font& font;
    std::vector<Beatmap> beatmaps;
    std::vector<MapsetGroup> mapsets;
    std::vector<CarouselItem> carouselItems;

    BackgroundRenderer bgRenderer;
    StoryboardRenderer storyboardRenderer;

    int selectedCarouselIndex = 0;
    float currentScrollPos = 0.0f;
    float targetScrollPos = 0.0f;
    int hoveredCarouselIndex = -1;

    std::unique_ptr<Button> backButton;
    std::unique_ptr<Button> refreshButton;
    std::unique_ptr<Button> playButton;

    // Left info panel
    sf::RectangleShape infoPanelBg;
    sf::Text songTitleText;
    sf::Text songArtistText;
    sf::Text songDiffText;
    sf::Text songCreatorText;
    sf::Text songStatsText;

    // Status / empty messages
    sf::Text emptyTitleText;
    sf::Text emptyDescText;

    int lastPreviewedSetIndex = -1;
    bool hasLoadedOnce = false;

    // Async storyboard loading & debounce
    std::thread sbWorkerThread;
    std::atomic<bool> sbCancelToken{false};
    std::atomic<bool> sbResultReady{false};
    std::atomic<uint64_t> activeSbTaskId{0};
    uint64_t currentSbTaskId = 0;
    std::mutex sbMutex;
    std::unique_ptr<StoryboardAsyncResult> pendingSbResult;

    int currentLoadedMapsetIndex = -1;
    bool isStoryboardActive = false;
    float previewDebounceTimer = 0.0f;

    void cancelStoryboardLoading(bool waitToFinish = false);
    void requestStoryboardForMapset(size_t setIndex, GameContext& ctx);
    void applySelectionMedia(GameContext& ctx);

    void buildMapsets();
    void rebuildCarouselItems();
    void selectCarouselItem(int index, GameContext& ctx, bool instantMedia = false);
    void playCurrentSelection(GameContext& ctx);

public:
    SongSelectScreen(const sf::Font& font);
    ~SongSelectScreen() override;

    void reloadSongs(GameContext& ctx);

    void onEnter(GameContext& ctx) override;
    void onExit(GameContext& ctx) override;
    void handleEvent(const sf::Event& event, GameContext& ctx) override;
    void update(float dt, GameContext& ctx) override;
    void render(sf::RenderTarget& target, GameContext& ctx) override;

    GameState getState() const override { return GameState::MenuSongSelection; }
};
