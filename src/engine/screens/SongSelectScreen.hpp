#pragma once

#include "IScreen.hpp"
#include "../beatmap/Beatmap.hpp"
#include "../score/ScoreDatabase.hpp"
#include "../mods/ModManager.hpp"
#include "../ui/Button.hpp"
#include "../ui/BackgroundRenderer.hpp"
#include "../storyboard/StoryboardRenderer.hpp"
#include <vector>
#include <unordered_map>
#include <memory>
#include <string>
#include <thread>
#include <atomic>
#include <mutex>

enum class LeftPanelTab {
    Info,
    Records
};

struct MapsetGroup {
    std::string title;
    std::string artist;
    std::string creator;
    fs::path songDirectory;
    std::vector<Beatmap> difficulties;
    bool isExpanded = false; // Initially collapsed
    std::string storyboardFilename;
};

struct CarouselItem {
    enum class Type { Mapset, Difficulty } type;
    size_t setIndex = 0;
    size_t diffIndex = 0;
    std::string mainText;
    std::string subText;
    sf::Color badgeColor;
    double starRating = 0.0;
    float height = 56.0f;
    float yPos = 0.0f;
};

struct CachedThumbnail {
    sf::Texture texture;
    bool loaded = false;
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
    std::unique_ptr<Button> modsButton;
    std::unique_ptr<Button> randomButton;
    std::unique_ptr<Button> refreshButton;
    std::unique_ptr<Button> playButton;

    // Mod Selector Modal
    bool isModSelectOpen = false;
    struct ModButton {
        Mod mod;
        std::string acronym;
        std::string name;
        std::string description;
        uint8_t group;
        double multiplier;
        sf::FloatRect bounds;
    };
    std::vector<ModButton> modButtons;
    std::unique_ptr<Button> modResetBtn;
    std::unique_ptr<Button> modShuffleBtn;
    std::unique_ptr<Button> modCloseBtn;
    int hoveredModIndex = -1;

    void initModButtons();
    void renderModSelector(sf::RenderTarget& target, GameContext& ctx);
    void selectRandomBeatmap(GameContext& ctx);

    // Left info panel
    sf::RectangleShape infoPanelBg;
    sf::Text songTitleText;
    sf::Text songArtistText;
    sf::Text songDiffText;
    sf::Text songCreatorText;
    sf::Text songStatsText;

    // Tabs & Local Records
    LeftPanelTab currentTab = LeftPanelTab::Info;
    std::unique_ptr<Button> tabInfoBtn;
    std::unique_ptr<Button> tabRecordsBtn;
    std::vector<SavedScore> currentScores;
    float recordScrollPos = 0.0f;
    int hoveredScoreIndex = -1;

    // Mapset Thumbnail Cache
    std::unordered_map<std::string, CachedThumbnail> thumbnailCache;
    void renderLocalRecords(sf::RenderTarget& target);
    void updateScoresForCurrentSelection();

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
