#include "SongSelectScreen.hpp"
#include "ScreenManager.hpp"
#include "../../app/GameContext.hpp"
#include "../filesystem/filesystem.hpp"
#include "../beatmap/BeatmapParser.hpp"
#include "../beatmap/BeatmapDatabase.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>

namespace {
    sf::Color getDifficultyColor(float od, float hp) {
        float metric = (od + hp) * 0.5f;
        if (metric < 3.0f) {
            return sf::Color(80, 200, 120); // Easy Green
        } else if (metric < 5.0f) {
            return sf::Color(70, 150, 240); // Normal Blue
        } else if (metric < 7.0f) {
            return sf::Color(240, 180, 50); // Hard Yellow
        } else if (metric < 8.5f) {
            return sf::Color(230, 80, 80);  // Insane Red
        } else {
            return sf::Color(170, 70, 220); // Expert Purple
        }
    }
}

SongSelectScreen::SongSelectScreen(const sf::Font& f)
    : font(f),
      songTitleText(font),
      songArtistText(font),
      songDiffText(font),
      songCreatorText(font),
      songStatsText(font),
      emptyTitleText(font),
      emptyDescText(font)
{
    // Info panel background (Left side)
    infoPanelBg.setSize({ 480.0f, 620.0f });
    infoPanelBg.setFillColor(sf::Color(20, 20, 25, 230));
    infoPanelBg.setOutlineThickness(1.5f);
    infoPanelBg.setOutlineColor(sf::Color(60, 60, 80));
    infoPanelBg.setPosition({ 20.0f, 20.0f });

    // Typography
    songTitleText.setCharacterSize(26);
    songTitleText.setFillColor(sf::Color(255, 255, 255));
    songTitleText.setPosition({ 40.0f, 40.0f });

    songArtistText.setCharacterSize(18);
    songArtistText.setFillColor(sf::Color(200, 200, 210));
    songArtistText.setPosition({ 40.0f, 80.0f });

    songDiffText.setCharacterSize(20);
    songDiffText.setFillColor(sf::Color(240, 200, 80));
    songDiffText.setPosition({ 40.0f, 115.0f });

    songCreatorText.setCharacterSize(15);
    songCreatorText.setFillColor(sf::Color(160, 160, 175));
    songCreatorText.setPosition({ 40.0f, 150.0f });

    songStatsText.setCharacterSize(16);
    songStatsText.setFillColor(sf::Color(210, 210, 220));
    songStatsText.setLineSpacing(1.3f);
    songStatsText.setPosition({ 40.0f, 235.0f });

    // Tabs for Left Panel
    tabInfoBtn = std::make_unique<Button>(sf::Vector2f(35.0f, 185.0f), sf::Vector2f(215.0f, 36.0f), "Beatmap Info", font, 16, sf::Color(55, 95, 160));
    tabRecordsBtn = std::make_unique<Button>(sf::Vector2f(255.0f, 185.0f), sf::Vector2f(225.0f, 36.0f), "Local Records", font, 16, sf::Color(35, 35, 45));

    emptyTitleText.setString("No Beatmaps Found");
    emptyTitleText.setCharacterSize(28);
    emptyTitleText.setFillColor(sf::Color(255, 100, 100));
    emptyTitleText.setPosition({ 40.0f, 40.0f });

    emptyDescText.setString("Press F5 to update beatmaps\nPlace .osz or folders into Songs/");
    emptyDescText.setCharacterSize(18);
    emptyDescText.setFillColor(sf::Color(180, 180, 190));
    emptyDescText.setPosition({ 40.0f, 90.0f });

    // Buttons
    backButton = std::make_unique<Button>(sf::Vector2f(20.0f, 655.0f), sf::Vector2f(110.0f, 45.0f), "Back", font, 19);
    modsButton = std::make_unique<Button>(sf::Vector2f(140.0f, 655.0f), sf::Vector2f(130.0f, 45.0f), "Mods [F1]", font, 19, sf::Color(65, 80, 130));
    modsButton->setColors(sf::Color(65, 80, 130), sf::Color(85, 105, 170), sf::Color::White);
    randomButton = std::make_unique<Button>(sf::Vector2f(280.0f, 655.0f), sf::Vector2f(140.0f, 45.0f), "Random [F2]", font, 19, sf::Color(55, 105, 95));
    randomButton->setColors(sf::Color(55, 105, 95), sf::Color(75, 135, 120), sf::Color::White);
    refreshButton = std::make_unique<Button>(sf::Vector2f(430.0f, 655.0f), sf::Vector2f(130.0f, 45.0f), "F5 Update", font, 19);
    playButton = std::make_unique<Button>(sf::Vector2f(570.0f, 655.0f), sf::Vector2f(150.0f, 45.0f), "PLAY", font, 22, sf::Color(235, 75, 50));
    playButton->setColors(sf::Color(235, 75, 50), sf::Color(255, 100, 70), sf::Color::White);

    initModButtons();
}

void SongSelectScreen::initModButtons() {
    modButtons.clear();

    float startX = 56.0f;
    float startY = 106.0f;
    float cardW = 138.0f;
    float cardH = 34.0f;
    float gapX = 8.0f;
    float gapY = 4.0f;

    for (uint8_t g = 0; g < 8; ++g) {
        float colX = startX + g * (cardW + gapX);
        int row = 0;
        for (size_t i = 0; i < static_cast<size_t>(Mod::Count); ++i) {
            if (MOD_DEFS[i].group == g) {
                float rowY = startY + row * (cardH + gapY);
                ModButton btn;
                btn.mod = MOD_DEFS[i].id;
                btn.acronym = MOD_DEFS[i].acronym;
                btn.name = MOD_DEFS[i].name;
                btn.description = MOD_DEFS[i].desc;
                btn.group = MOD_DEFS[i].group;
                btn.multiplier = MOD_DEFS[i].multiplier;
                btn.bounds = sf::FloatRect({ colX, rowY }, { cardW, cardH });
                modButtons.push_back(btn);
                row++;
            }
        }
    }

    modShuffleBtn = std::make_unique<Button>(sf::Vector2f(810.0f, 600.0f), sf::Vector2f(115.0f, 38.0f), "Shuffle [R]", font, 16, sf::Color(65, 45, 95));
    modResetBtn = std::make_unique<Button>(sf::Vector2f(940.0f, 600.0f), sf::Vector2f(115.0f, 38.0f), "Clear [Del]", font, 16, sf::Color(80, 40, 45));
    modCloseBtn = std::make_unique<Button>(sf::Vector2f(1070.0f, 600.0f), sf::Vector2f(115.0f, 38.0f), "Close [Esc]", font, 16, sf::Color(45, 60, 95));
}

SongSelectScreen::~SongSelectScreen() {
    cancelStoryboardLoading(true);
}

void SongSelectScreen::cancelStoryboardLoading(bool waitToFinish) {
    sbCancelToken = true;
    if (sbWorkerThread.joinable()) {
        if (waitToFinish) {
            sbWorkerThread.join();
        } else {
            sbWorkerThread.detach();
        }
    }
    sbResultReady = false;
    {
        std::lock_guard<std::mutex> lock(sbMutex);
        StoryboardRenderer::freeAsyncResult(std::move(pendingSbResult));
    }
}

void SongSelectScreen::requestStoryboardForMapset(size_t setIndex, GameContext& ctx) {
    if (setIndex >= mapsets.size()) return;
    const auto& set = mapsets[setIndex];

    if (!ctx.config.isStoryboardEnabled() || !ctx.config.isMenuStoryboardEnabled()) return;
    if (set.storyboardFilename.empty() && set.difficulties.empty()) return;

    cancelStoryboardLoading(false);

    fs::path songDir = set.songDirectory;
    fs::path osuPath;
    fs::path osbPath;

    if (!set.storyboardFilename.empty()) {
        if (set.storyboardFilename.ends_with(".osb")) {
            osbPath = songDir / set.storyboardFilename;
            if (!set.difficulties.empty()) {
                osuPath = set.difficulties[0].filePath;
            }
        } else {
            osuPath = songDir / set.storyboardFilename;
        }
    } else if (!set.difficulties.empty()) {
        osuPath = set.difficulties[0].filePath;
    }

    currentSbTaskId++;
    uint64_t taskId = currentSbTaskId;
    activeSbTaskId = taskId;
    sbCancelToken = false;
    sbResultReady = false;

    sbWorkerThread = std::thread([this, osuPath, osbPath, songDir, taskId]() {
        auto res = StoryboardRenderer::loadAsyncData(osuPath, osbPath, songDir, sbCancelToken);
        if (sbCancelToken.load() || activeSbTaskId.load() != taskId) {
            StoryboardRenderer::freeAsyncResult(std::move(res));
            return;
        }
        if (res && res->success) {
            std::lock_guard<std::mutex> lock(sbMutex);
            pendingSbResult = std::move(res);
            sbResultReady = true;
        }
    });
}

void SongSelectScreen::buildMapsets() {
    mapsets.clear();
    std::unordered_map<std::string, size_t> folderToSetIndex;

    for (const auto& bmap : beatmaps) {
        std::string folderKey = pathToUtf8(bmap.songDirectory.filename());
        if (folderKey.empty()) {
            folderKey = bmap.artist + " - " + bmap.title;
        }

        auto it = folderToSetIndex.find(folderKey);
        if (it == folderToSetIndex.end()) {
            MapsetGroup group;
            group.title = bmap.title.empty() ? "Unknown Title" : bmap.title;
            group.artist = bmap.artist.empty() ? "Unknown Artist" : bmap.artist;
            group.creator = bmap.creator.empty() ? "Unknown Mapper" : bmap.creator;
            group.songDirectory = bmap.songDirectory;
            group.storyboardFilename = bmap.storyboardFilename;
            group.difficulties.push_back(bmap);
            group.isExpanded = false; // Initially collapsed (closed)

            folderToSetIndex[folderKey] = mapsets.size();
            mapsets.push_back(std::move(group));
        } else {
            auto& group = mapsets[it->second];
            if (group.storyboardFilename.empty() && !bmap.storyboardFilename.empty()) {
                group.storyboardFilename = bmap.storyboardFilename;
            }
            group.difficulties.push_back(bmap);
        }
    }
}

void SongSelectScreen::rebuildCarouselItems() {
    carouselItems.clear();

    for (size_t s = 0; s < mapsets.size(); ++s) {
        const auto& set = mapsets[s];

        CarouselItem setHeader;
        setHeader.type = CarouselItem::Type::Mapset;
        setHeader.setIndex = s;
        setHeader.diffIndex = 0;
        setHeader.mainText = set.title;
        setHeader.subText = set.artist + "  (" + std::to_string(set.difficulties.size()) + " diffs)";
        setHeader.badgeColor = sf::Color(100, 100, 120);
        setHeader.height = 80.0f;
        carouselItems.push_back(setHeader);

        if (set.isExpanded) {
            for (size_t d = 0; d < set.difficulties.size(); ++d) {
                const auto& diff = set.difficulties[d];
                CarouselItem diffItem;
                diffItem.type = CarouselItem::Type::Difficulty;
                diffItem.setIndex = s;
                diffItem.diffIndex = d;
                diffItem.mainText = diff.version.empty() ? "Normal" : diff.version;
                diffItem.subText = "Mapped by " + diff.creator;
                diffItem.badgeColor = getDifficultyColor(diff.overallDifficulty, diff.hpDrainRate);
                diffItem.starRating = diff.starRating;
                diffItem.height = 56.0f;
                carouselItems.push_back(diffItem);
            }
        }
    }

    float curY = 0.0f;
    const float spacing = 5.0f;
    for (auto& itm : carouselItems) {
        itm.yPos = curY;
        curY += itm.height + spacing;
    }

    if (selectedCarouselIndex >= static_cast<int>(carouselItems.size())) {
        selectedCarouselIndex = std::max(0, static_cast<int>(carouselItems.size()) - 1);
    }
    if (!carouselItems.empty()) {
        targetScrollPos = carouselItems[selectedCarouselIndex].yPos + carouselItems[selectedCarouselIndex].height * 0.5f;
    }
}

void SongSelectScreen::reloadSongs(GameContext& ctx) {
    fs::path targetBeatmapPath;
    if (ctx.selectedBeatmap.has_value()) {
        targetBeatmapPath = ctx.selectedBeatmap->filePath;
    }

    fs::path dbPath = BeatmapDatabase::getDefaultDatabasePath();
    beatmaps.clear();

    if (BeatmapDatabase::loadFromDatabase(dbPath, beatmaps) && !beatmaps.empty()) {
        buildMapsets();

        // Check if we need to restore selection to played beatmap
        int targetCarouselIdx = 0;
        if (!targetBeatmapPath.empty()) {
            bool found = false;
            for (size_t s = 0; s < mapsets.size(); ++s) {
                for (size_t d = 0; d < mapsets[s].difficulties.size(); ++d) {
                    if (mapsets[s].difficulties[d].filePath == targetBeatmapPath) {
                        mapsets[s].isExpanded = true;
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
            rebuildCarouselItems();

            for (size_t i = 0; i < carouselItems.size(); ++i) {
                const auto& item = carouselItems[i];
                if (item.type == CarouselItem::Type::Difficulty && item.setIndex < mapsets.size()) {
                    const auto& diffs = mapsets[item.setIndex].difficulties;
                    if (item.diffIndex < diffs.size() && diffs[item.diffIndex].filePath == targetBeatmapPath) {
                        targetCarouselIdx = static_cast<int>(i);
                        break;
                    }
                }
            }
        } else {
            rebuildCarouselItems();
        }

        if (!carouselItems.empty()) {
            selectedCarouselIndex = targetCarouselIdx;
            targetScrollPos = carouselItems[targetCarouselIdx].yPos + carouselItems[targetCarouselIdx].height * 0.5f;
            currentScrollPos = targetScrollPos;
            selectCarouselItem(targetCarouselIdx, ctx, true);
        }
    } else if (!fs::exists(dbPath)) {
        ctx.screenManager.requestChangeScreen(GameState::UpdateMaps);
    } else {
        buildMapsets();
        rebuildCarouselItems();
    }
}

void SongSelectScreen::selectCarouselItem(int index, GameContext& ctx, bool instantMedia) {
    if (index < 0 || index >= static_cast<int>(carouselItems.size())) return;

    selectedCarouselIndex = index;
    targetScrollPos = carouselItems[selectedCarouselIndex].yPos + carouselItems[selectedCarouselIndex].height * 0.5f;
    if (instantMedia) {
        currentScrollPos = targetScrollPos;
    }

    const auto& item = carouselItems[selectedCarouselIndex];
    if (item.setIndex >= mapsets.size()) return;
    auto& set = mapsets[item.setIndex];

    // Immediately update text details on Left Panel (pure in-memory, 0 latency)
    if (item.type == CarouselItem::Type::Difficulty) {
        if (item.diffIndex < set.difficulties.size()) {
            const auto& bmap = set.difficulties[item.diffIndex];
            ctx.selectedBeatmap = bmap;

            std::string dispTitle = bmap.title;
            if (dispTitle.length() > 24) dispTitle = dispTitle.substr(0, 22) + "...";
            songTitleText.setString(dispTitle);

            songArtistText.setString("Artist: " + bmap.artist);
            songDiffText.setString("[" + bmap.version + "]");
            songCreatorText.setString("Mapped by " + bmap.creator);

            std::ostringstream ss;
            ss << "Star Rating: " << std::fixed << std::setprecision(2) << bmap.starRating << " Stars\n\n"
               << "Overall Difficulty (OD): " << std::fixed << std::setprecision(1) << bmap.overallDifficulty << "\n"
               << "HP Drain Rate: " << bmap.hpDrainRate << "\n"
               << "Hit Window 300: +/- " << static_cast<int>(bmap.hitWindow300) << " ms\n"
               << "Hit Window 100: +/- " << static_cast<int>(bmap.hitWindow100) << " ms\n"
               << "Hit Objects: " << bmap.hitObjects.size() << "\n\n"
               << "Mode: " << (bmap.mode == 1 ? "osu!taiko (Native)" : "osu!standard (Auto-Converted)") << "\n";

            std::string audioName = bmap.audioFilename;
            if (audioName.length() > 36) audioName = audioName.substr(0, 33) + "...";
            ss << "Audio File: " << audioName;

            if (!bmap.storyboardFilename.empty()) {
                std::string sbName = bmap.storyboardFilename;
                if (sbName.length() > 36) sbName = sbName.substr(0, 33) + "...";
                ss << "\nStoryboard: " << sbName;
            }
            songStatsText.setString(ss.str());

            updateScoresForCurrentSelection();
        }
    } else {
        std::string dispTitle = set.title;
        if (dispTitle.length() > 24) dispTitle = dispTitle.substr(0, 22) + "...";
        songTitleText.setString(dispTitle);
        songArtistText.setString("Artist: " + set.artist);
        songDiffText.setString(std::to_string(set.difficulties.size()) + " Difficulties Available");
        songCreatorText.setString("Mapped by " + set.creator);

        std::ostringstream ss;
        std::string folderName = pathToUtf8(set.songDirectory.filename());
        if (folderName.length() > 36) folderName = folderName.substr(0, 33) + "...";
        ss << "Folder: " << folderName << "\n"
           << "Difficulties: " << set.difficulties.size() << "\n";
        if (!set.storyboardFilename.empty()) {
            std::string sbName = set.storyboardFilename;
            if (sbName.length() > 36) sbName = sbName.substr(0, 33) + "...";
            ss << "Storyboard: " << sbName << "\n";
        }
        ss << "\nClick to expand / collapse this mapset!";
        songStatsText.setString(ss.str());
    }

    if (instantMedia) {
        previewDebounceTimer = 0.0f;
        applySelectionMedia(ctx);
    } else {
        // Debounce media loading (120ms): scrolling is completely stutter-free
        previewDebounceTimer = 0.12f;
    }
}

void SongSelectScreen::applySelectionMedia(GameContext& ctx) {
    if (selectedCarouselIndex < 0 || selectedCarouselIndex >= static_cast<int>(carouselItems.size())) return;

    const auto& item = carouselItems[selectedCarouselIndex];
    if (item.setIndex >= mapsets.size()) return;
    auto& set = mapsets[item.setIndex];

    // Background image
    if (item.type == CarouselItem::Type::Difficulty && item.diffIndex < set.difficulties.size()) {
        const auto& bmap = set.difficulties[item.diffIndex];
        if (!bmap.backgroundFilename.empty()) {
            bgRenderer.load(bmap.songDirectory / bmap.backgroundFilename);
        }
    } else if (!set.difficulties.empty()) {
        const auto& bmap = set.difficulties[0];
        if (!bmap.backgroundFilename.empty()) {
            bgRenderer.load(bmap.songDirectory / bmap.backgroundFilename);
        }
    }

    // Audio preview
    if (lastPreviewedSetIndex != static_cast<int>(item.setIndex)) {
        lastPreviewedSetIndex = static_cast<int>(item.setIndex);
        if (ctx.audio.checkMusicIsActive()) {
            ctx.audio.stopAudio();
        }
        if (!set.difficulties.empty()) {
            const auto& bmap = set.difficulties[0];
            fs::path musicPath = bmap.songDirectory / bmap.audioFilename;
            if (checkFileExist(musicPath)) {
                ctx.audio.loadAudio(musicPath);
                if (bmap.previewTime > 0) {
                    ctx.audio.setPos(bmap.previewTime / 1000.0);
                }
                ctx.audio.playAudio();
            }
        }
    }

    // Storyboard loading for mapset (only when switching to another mapset)
    if (currentLoadedMapsetIndex != static_cast<int>(item.setIndex)) {
        currentLoadedMapsetIndex = static_cast<int>(item.setIndex);
        isStoryboardActive = false;
        storyboardRenderer.unload();
        cancelStoryboardLoading(false);
        requestStoryboardForMapset(item.setIndex, ctx);
    }
}

void SongSelectScreen::playCurrentSelection(GameContext& ctx) {
    if (selectedCarouselIndex < 0 || selectedCarouselIndex >= static_cast<int>(carouselItems.size())) return;

    const auto& item = carouselItems[selectedCarouselIndex];
    if (item.setIndex >= mapsets.size()) return;
    auto& set = mapsets[item.setIndex];

    Beatmap bmap;
    if (item.type == CarouselItem::Type::Difficulty) {
        bmap = set.difficulties[item.diffIndex];
    } else {
        if (!set.difficulties.empty()) {
            bmap = set.difficulties[0];
        } else return;
    }

    if (bmap.hitObjects.empty()) {
        auto full = BeatmapParser::parseFile(bmap.filePath);
        if (full) bmap = *full;
    }
    ctx.selectedBeatmap = bmap;
    cancelStoryboardLoading(false);
    ctx.screenManager.requestChangeScreen(GameState::GamePlaying);
}

void SongSelectScreen::updateScoresForCurrentSelection() {
    currentScores.clear();
    recordScrollPos = 0.0f;
    if (selectedCarouselIndex < 0 || selectedCarouselIndex >= static_cast<int>(carouselItems.size())) return;
    const auto& item = carouselItems[selectedCarouselIndex];
    if (item.setIndex >= mapsets.size()) return;
    const auto& set = mapsets[item.setIndex];

    std::string bmapPath;
    if (item.type == CarouselItem::Type::Difficulty) {
        if (item.diffIndex < set.difficulties.size()) {
            bmapPath = pathToUtf8(set.difficulties[item.diffIndex].filePath);
        }
    } else if (!set.difficulties.empty()) {
        bmapPath = pathToUtf8(set.difficulties[0].filePath);
    }

    if (!bmapPath.empty()) {
        currentScores = ScoreDatabase::getScoresForBeatmap(ScoreDatabase::getDefaultDatabasePath(), bmapPath);
    }
}

void SongSelectScreen::selectRandomBeatmap(GameContext& ctx) {
    if (mapsets.empty()) return;
    int rndSet = rand() % mapsets.size();
    mapsets[rndSet].isExpanded = true;
    rebuildCarouselItems();

    int rndDiff = 0;
    if (!mapsets[rndSet].difficulties.empty()) {
        rndDiff = rand() % mapsets[rndSet].difficulties.size();
    }

    for (size_t i = 0; i < carouselItems.size(); ++i) {
        if (carouselItems[i].type == CarouselItem::Type::Difficulty &&
            carouselItems[i].setIndex == static_cast<size_t>(rndSet) &&
            carouselItems[i].diffIndex == static_cast<size_t>(rndDiff)) {
            selectCarouselItem(static_cast<int>(i), ctx, true);
            break;
        }
    }
}

void SongSelectScreen::onEnter(GameContext& ctx) {
    ctx.window.setTitle("Taikos - Song Selection");

    reloadSongs(ctx);

    modsButton->setCallback([this]() {
        isModSelectOpen = true;
    });

    randomButton->setCallback([this, &ctx]() {
        selectRandomBeatmap(ctx);
    });

    modShuffleBtn->setCallback([this, &ctx]() {
        ctx.mods.shuffle(static_cast<uint64_t>(std::time(nullptr)));
        applySelectionMedia(ctx);
    });

    modResetBtn->setCallback([this, &ctx]() {
        ctx.mods.clear();
        applySelectionMedia(ctx);
    });

    modCloseBtn->setCallback([this]() {
        isModSelectOpen = false;
    });

    tabInfoBtn->setCallback([this]() {
        currentTab = LeftPanelTab::Info;
        tabInfoBtn->setColors(sf::Color(55, 95, 160), sf::Color(70, 115, 185), sf::Color::White);
        tabRecordsBtn->setColors(sf::Color(35, 35, 45), sf::Color(45, 45, 60), sf::Color(180, 180, 190));
    });

    tabRecordsBtn->setCallback([this]() {
        currentTab = LeftPanelTab::Records;
        tabRecordsBtn->setColors(sf::Color(55, 95, 160), sf::Color(70, 115, 185), sf::Color::White);
        tabInfoBtn->setColors(sf::Color(35, 35, 45), sf::Color(45, 45, 60), sf::Color(180, 180, 190));
        updateScoresForCurrentSelection();
    });

    backButton->setCallback([this, &ctx]() {
        cancelStoryboardLoading(false);
        ctx.screenManager.requestChangeScreen(GameState::MenuIntro);
    });

    refreshButton->setCallback([this, &ctx]() {
        cancelStoryboardLoading(false);
        ctx.screenManager.requestChangeScreen(GameState::UpdateMaps);
    });

    playButton->setCallback([this, &ctx]() {
        playCurrentSelection(ctx);
    });
}

void SongSelectScreen::onExit(GameContext& ctx) {
    if (ctx.audio.checkMusicIsActive()) {
        ctx.audio.stopAudio();
    }
    cancelStoryboardLoading(false);
    storyboardRenderer.unload();
    isStoryboardActive = false;
    currentLoadedMapsetIndex = -1;
}

void SongSelectScreen::handleEvent(const sf::Event& event, GameContext& ctx) {
    if (isModSelectOpen) {
        if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>()) {
            sf::Vector2f mPos = ctx.window.mapPixelToCoords(mouseMoved->position);
            modShuffleBtn->updateHover(mPos);
            modResetBtn->updateHover(mPos);
            modCloseBtn->updateHover(mPos);

            hoveredModIndex = -1;
            for (size_t i = 0; i < modButtons.size(); ++i) {
                if (modButtons[i].bounds.contains(mPos)) {
                    hoveredModIndex = static_cast<int>(i);
                    break;
                }
            }
        }

        if (const auto* mousePress = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (mousePress->button == sf::Mouse::Button::Left) {
                sf::Vector2f mPos = ctx.window.mapPixelToCoords(mousePress->position);
                if (modShuffleBtn->handleClick(mPos)) return;
                if (modResetBtn->handleClick(mPos)) return;
                if (modCloseBtn->handleClick(mPos)) return;

                for (size_t i = 0; i < modButtons.size(); ++i) {
                    if (modButtons[i].bounds.contains(mPos)) {
                        ctx.mods.toggle(modButtons[i].mod);
                        applySelectionMedia(ctx);
                        return;
                    }
                }

                sf::FloatRect modalRect({ 40.0f, 30.0f }, { 1200.0f, 660.0f });
                if (!modalRect.contains(mPos)) {
                    isModSelectOpen = false;
                    return;
                }
            }
        }

        if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
            if (keyPressed->code == sf::Keyboard::Key::Escape || keyPressed->code == sf::Keyboard::Key::F1) {
                isModSelectOpen = false;
                return;
            }
            if (keyPressed->code == sf::Keyboard::Key::R) {
                ctx.mods.shuffle(static_cast<uint64_t>(std::time(nullptr)));
                applySelectionMedia(ctx);
                return;
            }
            if (keyPressed->code == sf::Keyboard::Key::Delete || keyPressed->code == sf::Keyboard::Key::Backspace) {
                ctx.mods.clear();
                applySelectionMedia(ctx);
                return;
            }
        }
        return;
    }

    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>()) {
        sf::Vector2f mPos = ctx.window.mapPixelToCoords(mouseMoved->position);
        backButton->updateHover(mPos);
        modsButton->updateHover(mPos);
        randomButton->updateHover(mPos);
        refreshButton->updateHover(mPos);
        playButton->updateHover(mPos);
        tabInfoBtn->updateHover(mPos);
        tabRecordsBtn->updateHover(mPos);

        // Check hover on local records
        hoveredScoreIndex = -1;
        if (currentTab == LeftPanelTab::Records && infoPanelBg.getGlobalBounds().contains(mPos) && mPos.y >= 235.0f && mPos.y <= 630.0f) {
            float startY = 235.0f - recordScrollPos;
            for (size_t i = 0; i < currentScores.size(); ++i) {
                float rowY = startY + i * 64.0f;
                sf::FloatRect rowRect({ 35.0f, rowY }, { 445.0f, 58.0f });
                if (rowRect.contains(mPos)) {
                    hoveredScoreIndex = static_cast<int>(i);
                    break;
                }
            }
        }

        // Check hover over carousel cards
        hoveredCarouselIndex = -1;
        for (int i = 0; i < static_cast<int>(carouselItems.size()); ++i) {
            const auto& item = carouselItems[i];
            float itemCenterY = 360.0f + (item.yPos + item.height * 0.5f - currentScrollPos);
            if (itemCenterY < -100.0f || itemCenterY > 820.0f) continue;

            float distY = std::abs(itemCenterY - 360.0f);
            float curveOffset = (distY * distY) / 1100.0f;
            float baseX = (i == selectedCarouselIndex) ? 520.0f : 570.0f;
            float itemX = baseX + curveOffset;
            float itemHeight = (i == selectedCarouselIndex) ? (item.height + 6.0f) : item.height;
            float itemY = itemCenterY - itemHeight * 0.5f;
            float itemWidth = 1280.0f - itemX + 30.0f;

            sf::FloatRect cardRect({ itemX, itemY }, { itemWidth, itemHeight });
            if (cardRect.contains(mPos)) {
                hoveredCarouselIndex = i;
                break;
            }
        }
    }

    if (const auto* mousePress = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mousePress->button == sf::Mouse::Button::Left) {
            sf::Vector2f mPos = ctx.window.mapPixelToCoords(mousePress->position);
            if (backButton->handleClick(mPos)) return;
            if (modsButton->handleClick(mPos)) return;
            if (randomButton->handleClick(mPos)) return;
            if (refreshButton->handleClick(mPos)) return;
            if (playButton->handleClick(mPos)) return;
            if (tabInfoBtn->handleClick(mPos)) return;
            if (tabRecordsBtn->handleClick(mPos)) return;

            // Clicked a local score record to open ResultScreen
            if (currentTab == LeftPanelTab::Records && hoveredScoreIndex >= 0 && hoveredScoreIndex < static_cast<int>(currentScores.size())) {
                const auto& s = currentScores[hoveredScoreIndex];
                TaikoScore ts;
                ts.totalScore = s.totalScore;
                ts.maxCombo = s.maxCombo;
                ts.count300 = s.count300;
                ts.count100 = s.count100;
                ts.countMiss = s.countMiss;
                ts.pp = s.pp;
                ctx.lastScore = ts;
                cancelStoryboardLoading(false);
                ctx.screenManager.requestChangeScreen(GameState::GameResults);
                return;
            }

            // Clicked a carousel card
            if (hoveredCarouselIndex >= 0 && hoveredCarouselIndex < static_cast<int>(carouselItems.size())) {
                if (hoveredCarouselIndex == selectedCarouselIndex) {
                    const auto& item = carouselItems[hoveredCarouselIndex];
                    if (item.type == CarouselItem::Type::Difficulty) {
                        playCurrentSelection(ctx);
                    } else {
                        // Toggle mapset expansion
                        mapsets[item.setIndex].isExpanded = !mapsets[item.setIndex].isExpanded;
                        rebuildCarouselItems();
                    }
                } else {
                    selectCarouselItem(hoveredCarouselIndex, ctx, true);
                }
            }
        }
    }

    if (const auto* scroll = event.getIf<sf::Event::MouseWheelScrolled>()) {
        sf::Vector2f mPos = ctx.window.mapPixelToCoords(scroll->position);
        if (currentTab == LeftPanelTab::Records && infoPanelBg.getGlobalBounds().contains(mPos)) {
            float maxScroll = std::max(0.0f, static_cast<float>(currentScores.size()) * 64.0f - 380.0f);
            recordScrollPos = std::clamp(recordScrollPos - scroll->delta * 45.0f, 0.0f, maxScroll);
            return;
        }

        if (!carouselItems.empty()) {
            if (scroll->delta > 0) {
                if (selectedCarouselIndex > 0) {
                    selectCarouselItem(selectedCarouselIndex - 1, ctx, false);
                }
            } else if (scroll->delta < 0) {
                if (selectedCarouselIndex + 1 < static_cast<int>(carouselItems.size())) {
                    selectCarouselItem(selectedCarouselIndex + 1, ctx, false);
                }
            }
        }
    }

    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        switch (keyPressed->code) {
            case sf::Keyboard::Key::Escape:
                cancelStoryboardLoading(false);
                ctx.screenManager.requestChangeScreen(GameState::MenuIntro);
                break;

            case sf::Keyboard::Key::F1:
                isModSelectOpen = true;
                break;

            case sf::Keyboard::Key::F2:
                selectRandomBeatmap(ctx);
                break;

            case sf::Keyboard::Key::F5:
                cancelStoryboardLoading(false);
                ctx.screenManager.requestChangeScreen(GameState::UpdateMaps);
                break;

            case sf::Keyboard::Key::Up:
                if (!carouselItems.empty() && selectedCarouselIndex > 0) {
                    selectCarouselItem(selectedCarouselIndex - 1, ctx, false);
                }
                break;

            case sf::Keyboard::Key::Down:
                if (!carouselItems.empty() && selectedCarouselIndex + 1 < static_cast<int>(carouselItems.size())) {
                    selectCarouselItem(selectedCarouselIndex + 1, ctx, false);
                }
                break;

            case sf::Keyboard::Key::Enter:
                if (selectedCarouselIndex >= 0 && selectedCarouselIndex < static_cast<int>(carouselItems.size())) {
                    const auto& item = carouselItems[selectedCarouselIndex];
                    if (item.type == CarouselItem::Type::Mapset) {
                        mapsets[item.setIndex].isExpanded = !mapsets[item.setIndex].isExpanded;
                        rebuildCarouselItems();
                    } else {
                        playCurrentSelection(ctx);
                    }
                }
                break;

            case sf::Keyboard::Key::Right:
                if (selectedCarouselIndex >= 0 && selectedCarouselIndex < static_cast<int>(carouselItems.size())) {
                    const auto& item = carouselItems[selectedCarouselIndex];
                    if (item.type == CarouselItem::Type::Mapset && !mapsets[item.setIndex].isExpanded) {
                        mapsets[item.setIndex].isExpanded = true;
                        rebuildCarouselItems();
                    }
                }
                break;

            case sf::Keyboard::Key::Left:
                if (selectedCarouselIndex >= 0 && selectedCarouselIndex < static_cast<int>(carouselItems.size())) {
                    const auto& item = carouselItems[selectedCarouselIndex];
                    if (item.type == CarouselItem::Type::Mapset && mapsets[item.setIndex].isExpanded) {
                        mapsets[item.setIndex].isExpanded = false;
                        rebuildCarouselItems();
                    }
                }
                break;

            default: break;
        }
    }
}

void SongSelectScreen::update(float dt, GameContext& ctx) {
    backButton->update(dt);
    modsButton->update(dt);
    randomButton->update(dt);
    refreshButton->update(dt);
    playButton->update(dt);
    tabInfoBtn->update(dt);
    tabRecordsBtn->update(dt);

    if (isModSelectOpen) {
        modShuffleBtn->update(dt);
        modResetBtn->update(dt);
        modCloseBtn->update(dt);
    }

    // Debounce media application (static BG + preview music + storyboard load)
    if (previewDebounceTimer > 0.0f) {
        previewDebounceTimer -= dt;
        if (previewDebounceTimer <= 0.0f) {
            previewDebounceTimer = 0.0f;
            applySelectionMedia(ctx);
        }
    }

    // Check if background storyboard loading finished
    if (sbResultReady.load()) {
        std::unique_ptr<StoryboardAsyncResult> res;
        {
            std::lock_guard<std::mutex> lock(sbMutex);
            if (sbResultReady.load()) {
                res = std::move(pendingSbResult);
                sbResultReady = false;
            }
        }
        if (res && res->success) {
            storyboardRenderer.applyAsyncResult(std::move(res));
            isStoryboardActive = true;
        }
    }

    // Smooth carousel lerp interpolation (McOsu / osu! style inertia)
    currentScrollPos += (targetScrollPos - currentScrollPos) * std::clamp(dt * 15.0f, 0.0f, 1.0f);
}

void SongSelectScreen::renderLocalRecords(sf::RenderTarget& target) {
    if (currentScores.empty()) {
        sf::Text noScore(font, "No Local Records Yet\nPlay this beatmap to set a score!", 17);
        noScore.setFillColor(sf::Color(160, 160, 175));
        noScore.setPosition({ 50.0f, 260.0f });
        target.draw(noScore);
        return;
    }

    float startY = 235.0f;
    float panelBottom = 635.0f;

    for (size_t i = 0; i < currentScores.size(); ++i) {
        float rowY = startY + static_cast<float>(i) * 64.0f - recordScrollPos;
        if (rowY + 58.0f < startY || rowY > panelBottom) continue;

        const auto& s = currentScores[i];
        bool isHovered = (static_cast<int>(i) == hoveredScoreIndex);

        // Row background
        sf::RectangleShape rowBg({ 445.0f, 58.0f });
        rowBg.setPosition({ 35.0f, rowY });
        rowBg.setFillColor(isHovered ? sf::Color(48, 52, 70, 240) : sf::Color(28, 28, 38, 220));
        rowBg.setOutlineThickness(1.0f);
        rowBg.setOutlineColor(isHovered ? sf::Color(130, 150, 220) : sf::Color(60, 60, 75));
        target.draw(rowBg);

        // Grade Badge
        sf::RectangleShape gradeBadge({ 38.0f, 38.0f });
        gradeBadge.setPosition({ 45.0f, rowY + 10.0f });
        sf::Color gradeColor = sf::Color(255, 215, 60);
        if (s.grade == "SS") gradeColor = sf::Color(255, 225, 60);
        else if (s.grade == "S") gradeColor = sf::Color(255, 195, 45);
        else if (s.grade == "A") gradeColor = sf::Color(80, 220, 100);
        else if (s.grade == "B") gradeColor = sf::Color(70, 160, 255);
        else if (s.grade == "C") gradeColor = sf::Color(200, 100, 255);
        else gradeColor = sf::Color(255, 75, 75);

        gradeBadge.setFillColor(sf::Color(gradeColor.r / 4, gradeColor.g / 4, gradeColor.b / 4, 180));
        gradeBadge.setOutlineThickness(1.5f);
        gradeBadge.setOutlineColor(gradeColor);
        target.draw(gradeBadge);

        sf::Text gradeTxt(font, s.grade, 18);
        gradeTxt.setStyle(sf::Text::Bold);
        gradeTxt.setFillColor(gradeColor);
        sf::FloatRect gb = gradeTxt.getLocalBounds();
        gradeTxt.setOrigin({ gb.position.x + gb.size.x * 0.5f, gb.position.y + gb.size.y * 0.5f });
        gradeTxt.setPosition({ 45.0f + 19.0f, rowY + 10.0f + 19.0f });
        target.draw(gradeTxt);

        // Score & combo
        std::ostringstream ssTop;
        ssTop << s.totalScore << " (" << s.maxCombo << "x)";
        sf::Text txtTop(font, ssTop.str(), 17);
        txtTop.setStyle(sf::Text::Bold);
        txtTop.setFillColor(sf::Color::White);
        txtTop.setPosition({ 95.0f, rowY + 6.0f });
        target.draw(txtTop);

        // Acc & date
        std::ostringstream ssBot;
        ssBot << std::fixed << std::setprecision(2) << s.accuracy << "%  |  " << s.dateFormatted;
        sf::Text txtBot(font, ssBot.str(), 13);
        txtBot.setFillColor(sf::Color(180, 180, 195));
        txtBot.setPosition({ 95.0f, rowY + 32.0f });
        target.draw(txtBot);

        // PP on the right
        std::ostringstream ssPP;
        ssPP << std::fixed << std::setprecision(1) << s.pp << " pp";
        sf::Text txtPP(font, ssPP.str(), 17);
        txtPP.setStyle(sf::Text::Bold);
        txtPP.setFillColor(sf::Color(255, 215, 60)); // Gold PP
        sf::FloatRect ppb = txtPP.getLocalBounds();
        txtPP.setPosition({ 470.0f - ppb.size.x, rowY + 18.0f });
        target.draw(txtPP);
    }
}

void SongSelectScreen::render(sf::RenderTarget& target, GameContext& ctx) {
    // 0. Static background image with 45% dimming (always shown immediately while browsing)
    bgRenderer.draw(target, 0.45f);

    // 0.1 Storyboard preview (shown only when async load finishes and setting enabled)
    if (isStoryboardActive && ctx.config.isStoryboardEnabled() && ctx.config.isMenuStoryboardEnabled()) {
        int previewPos = 0;
        if (ctx.audio.checkMusicIsActive()) {
            previewPos = ctx.audio.getMusicPos();
        }
        storyboardRenderer.drawUnderlay(target, previewPos);
    }

    // 1. Left Info Panel
    if (!beatmaps.empty()) {
        target.draw(infoPanelBg);
        target.draw(songTitleText);
        target.draw(songArtistText);
        target.draw(songDiffText);
        target.draw(songCreatorText);

        tabInfoBtn->draw(target);
        tabRecordsBtn->draw(target);

        if (currentTab == LeftPanelTab::Info) {
            target.draw(songStatsText);
        } else {
            renderLocalRecords(target);
        }
    } else {
        target.draw(emptyTitleText);
        target.draw(emptyDescText);
    }

    // 2. Carousel Cards (McOsu / osu! style curved carousel)
    for (int i = 0; i < static_cast<int>(carouselItems.size()); ++i) {
        const auto& item = carouselItems[i];
        bool isSelected = (i == selectedCarouselIndex);
        bool isHovered = (i == hoveredCarouselIndex);

        float itemCenterY = 360.0f + (item.yPos + item.height * 0.5f - currentScrollPos);
        if (itemCenterY < -100.0f || itemCenterY > 820.0f) continue;

        float distY = std::abs(itemCenterY - 360.0f);
        float curveOffset = (distY * distY) / 1100.0f;
        float baseX = isSelected ? 520.0f : 570.0f;
        float itemX = baseX + curveOffset;

        float itemHeight = isSelected ? (item.height + 6.0f) : item.height;
        float itemY = itemCenterY - itemHeight * 0.5f;
        float itemWidth = 1280.0f - itemX + 30.0f;

        // Card background
        sf::RectangleShape cardShape({ itemWidth, itemHeight });
        cardShape.setPosition({ itemX, itemY });

        sf::Color bgColor;
        if (item.type == CarouselItem::Type::Mapset) {
            bgColor = isSelected ? sf::Color(45, 45, 62, 245) : sf::Color(26, 26, 36, 225);
        } else {
            bgColor = isSelected ? sf::Color(55, 45, 52, 245) : sf::Color(32, 28, 36, 225);
        }

        if (isHovered && !isSelected) {
            bgColor.r = static_cast<uint8_t>(std::min(255, bgColor.r + 20));
            bgColor.g = static_cast<uint8_t>(std::min(255, bgColor.g + 20));
            bgColor.b = static_cast<uint8_t>(std::min(255, bgColor.b + 20));
        }
        cardShape.setFillColor(bgColor);

        if (isSelected) {
            cardShape.setOutlineThickness(2.5f);
            cardShape.setOutlineColor(sf::Color(255, 100, 70));
        } else {
            cardShape.setOutlineThickness(1.0f);
            cardShape.setOutlineColor(sf::Color(70, 70, 85, 180));
        }
        target.draw(cardShape);

        // Difficulty / Category badge
        sf::RectangleShape badge({ 8.0f, itemHeight });
        badge.setPosition({ itemX, itemY });
        badge.setFillColor(item.badgeColor);
        target.draw(badge);

        float textStartX = itemX + 22.0f;

        // Draw Mapset Thumbnail on the left of the card
        if (item.type == CarouselItem::Type::Mapset) {
            const auto& set = mapsets[item.setIndex];
            if (!set.difficulties.empty() && !set.difficulties[0].backgroundFilename.empty()) {
                fs::path bgPath = set.songDirectory / set.difficulties[0].backgroundFilename;
                std::string bgKey = bgPath.string();
                auto it = thumbnailCache.find(bgKey);
                if (it == thumbnailCache.end()) {
                    CachedThumbnail entry;
                    std::error_code ec;
                    if (fs::exists(bgPath, ec) && !fs::is_directory(bgPath, ec)) {
#ifdef _WIN32
                        if (entry.texture.loadFromFile(bgPath.wstring())) {
                            entry.loaded = true;
                        }
#else
                        if (entry.texture.loadFromFile(bgPath.string())) {
                            entry.loaded = true;
                        }
#endif
                    }
                    auto res = thumbnailCache.emplace(bgKey, std::move(entry));
                    it = res.first;
                }

                if (it != thumbnailCache.end() && it->second.loaded) {
                    const sf::Texture& tex = it->second.texture;
                    sf::Sprite thumbSprite(tex);
                    float thumbW = 74.0f;
                    float thumbH = itemHeight - 14.0f;
                    sf::Vector2u sz = tex.getSize();
                    if (sz.x > 0 && sz.y > 0) {
                        thumbSprite.setScale({ thumbW / sz.x, thumbH / sz.y });
                    }
                    float thumbX = itemX + 14.0f;
                    float thumbY = itemY + 7.0f;
                    thumbSprite.setPosition({ thumbX, thumbY });
                    target.draw(thumbSprite);

                    sf::RectangleShape thumbBorder({ thumbW, thumbH });
                    thumbBorder.setPosition({ thumbX, thumbY });
                    thumbBorder.setFillColor(sf::Color::Transparent);
                    thumbBorder.setOutlineThickness(1.0f);
                    thumbBorder.setOutlineColor(sf::Color(120, 120, 160, 200));
                    target.draw(thumbBorder);

                    textStartX = itemX + 98.0f;
                }
            }
        }

        // Text
        sf::Text mainText(font);
        mainText.setCharacterSize(isSelected ? 20 : 18);
        mainText.setFillColor(sf::Color::White);
        std::string txt = item.mainText;
        if (txt.length() > 34) txt = txt.substr(0, 32) + "...";
        mainText.setString(txt);
        mainText.setPosition({ textStartX, itemY + (isSelected ? 8.0f : 6.0f) });
        target.draw(mainText);

        sf::Text subText(font);
        subText.setCharacterSize(isSelected ? 14 : 12);
        subText.setFillColor(sf::Color(180, 180, 195));
        std::string sub = item.subText;
        if (sub.length() > 40) sub = sub.substr(0, 38) + "...";
        subText.setString(sub);
        float subY = (item.type == CarouselItem::Type::Mapset) ?
                     (itemY + (isSelected ? 42.0f : 38.0f)) :
                     (itemY + (isSelected ? 32.0f : 28.0f));
        subText.setPosition({ textStartX, subY });
        target.draw(subText);

        // Star rating badge for difficulty cards
        if (item.type == CarouselItem::Type::Difficulty) {
            std::ostringstream ssStar;
            ssStar << "Stars: " << std::fixed << std::setprecision(2) << item.starRating;
            sf::Text starText(font, ssStar.str(), 14);
            starText.setStyle(sf::Text::Bold);
            starText.setFillColor(sf::Color(255, 215, 60)); // Star gold
            sf::FloatRect sb = starText.getLocalBounds();
            starText.setPosition({ 1235.0f - sb.size.x - sb.position.x, itemY + (itemHeight - sb.size.y) * 0.5f - sb.position.y });
            target.draw(starText);
        }
    }

    // 3. Bottom controls
    backButton->draw(target);
    modsButton->draw(target);
    randomButton->draw(target);
    refreshButton->draw(target);
    playButton->draw(target);

    // Active mods badges display on bottom bar
    if (ctx.mods.getMask() != 0) {
        float badgeX = 735.0f;
        float badgeY = 660.0f;

        std::string modStr = ctx.mods.getModString();
        std::ostringstream ssBadge;
        ssBadge << modStr << " (" << std::fixed << std::setprecision(2) << ctx.mods.getScoreMultiplier() << "x)";
        std::string badgeLabel = ssBadge.str();

        sf::Text badgeText(font);
        badgeText.setCharacterSize(16);
        badgeText.setFillColor(sf::Color(240, 240, 255));
        badgeText.setString(badgeLabel);
        auto bb = badgeText.getLocalBounds();

        float badgeW = std::max(120.0f, bb.size.x + 24.0f);
        sf::RectangleShape badgeBg({ badgeW, 36.0f });
        badgeBg.setPosition({ badgeX, badgeY });
        badgeBg.setFillColor(sf::Color(35, 45, 75, 230));
        badgeBg.setOutlineThickness(1.5f);
        badgeBg.setOutlineColor(sf::Color(100, 140, 230));
        target.draw(badgeBg);

        badgeText.setPosition({ badgeX + 12.0f, badgeY + 6.0f });
        target.draw(badgeText);
    }

    // 4. Mod Selection Modal Dialog
    if (isModSelectOpen) {
        renderModSelector(target, ctx);
    }
}

void SongSelectScreen::renderModSelector(sf::RenderTarget& target, GameContext& ctx) {
    // Backdrop dimming
    sf::RectangleShape backdrop({ 1280.0f, 720.0f });
    backdrop.setFillColor(sf::Color(0, 0, 0, 205));
    target.draw(backdrop);

    // Modal background panel (1200 x 660, centered on screen)
    sf::RectangleShape panel({ 1200.0f, 660.0f });
    panel.setPosition({ 40.0f, 30.0f });
    panel.setFillColor(sf::Color(16, 18, 25, 250));
    panel.setOutlineThickness(2.0f);
    panel.setOutlineColor(sf::Color(55, 65, 95));
    target.draw(panel);

    // Title
    sf::Text titleText(font, "GAMEPLAY MODIFIERS", 20);
    titleText.setStyle(sf::Text::Bold);
    titleText.setFillColor(sf::Color::White);
    titleText.setPosition({ 56.0f, 42.0f });
    target.draw(titleText);

    sf::Text subTitleText(font, "Taiko mechanics, scroll tricks, visual effects & playfield transforms", 12);
    subTitleText.setFillColor(sf::Color(150, 155, 175));
    subTitleText.setPosition({ 330.0f, 47.0f });
    target.draw(subTitleText);

    // Score multiplier at top right
    std::ostringstream ssTopMult;
    ssTopMult << "Score: " << std::fixed << std::setprecision(2) << ctx.mods.getMultiplier() << "x";
    if (ctx.mods.has(Mod::Autoplay) || ctx.mods.has(Mod::Relax)) {
        ssTopMult << " (Unranked)";
    }
    sf::Text topMultText(font, ssTopMult.str(), 18);
    topMultText.setStyle(sf::Text::Bold);
    topMultText.setFillColor(sf::Color(255, 215, 60));
    sf::FloatRect tmb = topMultText.getLocalBounds();
    topMultText.setPosition({ 1224.0f - tmb.size.x, 43.0f });
    target.draw(topMultText);

    // Column Headers for the 8 groups
    float startX = 56.0f;
    float cardW = 138.0f;
    float gapX = 8.0f;

    for (uint8_t g = 0; g < 8; ++g) {
        float colX = startX + g * (cardW + gapX);

        sf::Color groupColor(MOD_GROUPS[g].colorHex);

        sf::RectangleShape headerBar({ cardW, 24.0f });
        headerBar.setPosition({ colX, 74.0f });
        headerBar.setFillColor(sf::Color(groupColor.r / 5, groupColor.g / 5, groupColor.b / 5, 220));
        headerBar.setOutlineThickness(1.0f);
        headerBar.setOutlineColor(groupColor);
        target.draw(headerBar);

        sf::Text headerText(font, MOD_GROUPS[g].name, 12);
        headerText.setStyle(sf::Text::Bold);
        headerText.setFillColor(groupColor);
        sf::FloatRect hb = headerText.getLocalBounds();
        headerText.setOrigin({ hb.position.x + hb.size.x * 0.5f, hb.position.y + hb.size.y * 0.5f });
        headerText.setPosition({ colX + cardW * 0.5f, 74.0f + 12.0f });
        target.draw(headerText);
    }

    // Render Mod Buttons
    for (size_t i = 0; i < modButtons.size(); ++i) {
        const auto& mb = modButtons[i];
        bool isActive = ctx.mods.has(mb.mod);
        bool isIncomp = ctx.mods.incompatible(mb.mod);
        bool isHovered = (hoveredModIndex == static_cast<int>(i));
        sf::Color groupColor(MOD_GROUPS[mb.group].colorHex);

        sf::RectangleShape card(mb.bounds.size);
        card.setPosition(mb.bounds.position);

        if (isActive) {
            card.setFillColor(sf::Color(35, 55, 95, 245));
            card.setOutlineThickness(1.8f);
            card.setOutlineColor(sf::Color(120, 190, 255));
        } else if (isIncomp) {
            card.setFillColor(sf::Color(20, 22, 28, 160));
            card.setOutlineThickness(1.0f);
            card.setOutlineColor(sf::Color(35, 38, 48));
        } else if (isHovered) {
            card.setFillColor(sf::Color(42, 46, 62, 235));
            card.setOutlineThickness(1.2f);
            card.setOutlineColor(sf::Color(110, 130, 175));
        } else {
            card.setFillColor(sf::Color(25, 27, 38, 210));
            card.setOutlineThickness(1.0f);
            card.setOutlineColor(sf::Color(45, 48, 65));
        }
        target.draw(card);

        // Pill badge for acronym
        sf::RectangleShape pill({ 34.0f, 22.0f });
        pill.setPosition({ mb.bounds.position.x + 5.0f, mb.bounds.position.y + 6.0f });

        if (isActive) {
            pill.setFillColor(groupColor);
        } else if (isIncomp) {
            pill.setFillColor(sf::Color(35, 37, 45));
        } else {
            pill.setFillColor(sf::Color(35, 40, 56));
            pill.setOutlineThickness(1.0f);
            pill.setOutlineColor(sf::Color(65, 75, 100));
        }
        target.draw(pill);

        sf::Text acroText(font, mb.acronym, 11);
        acroText.setStyle(sf::Text::Bold);
        if (isActive) {
            acroText.setFillColor(sf::Color(15, 15, 22));
        } else if (isIncomp) {
            acroText.setFillColor(sf::Color(90, 95, 105));
        } else {
            acroText.setFillColor(sf::Color(230, 235, 245));
        }
        sf::FloatRect ab = acroText.getLocalBounds();
        acroText.setOrigin({ ab.position.x + ab.size.x * 0.5f, ab.position.y + ab.size.y * 0.5f });
        acroText.setPosition({ mb.bounds.position.x + 5.0f + 17.0f, mb.bounds.position.y + 6.0f + 11.0f });
        target.draw(acroText);

        // Mod Name (Short/Trimmed)
        sf::Text nameText(font, mb.name, 11);
        if (isActive) {
            nameText.setStyle(sf::Text::Bold);
            nameText.setFillColor(sf::Color::White);
        } else if (isIncomp) {
            nameText.setFillColor(sf::Color(90, 95, 105));
        } else {
            nameText.setFillColor(sf::Color(190, 195, 210));
        }
        nameText.setPosition({ mb.bounds.position.x + 44.0f, mb.bounds.position.y + 8.0f });
        target.draw(nameText);
    }

    // Bottom Info Bar & Description
    sf::RectangleShape divider({ 1168.0f, 1.0f });
    divider.setPosition({ 56.0f, 580.0f });
    divider.setFillColor(sf::Color(50, 55, 75));
    target.draw(divider);

    if (hoveredModIndex >= 0 && hoveredModIndex < static_cast<int>(modButtons.size())) {
        const auto& hm = modButtons[hoveredModIndex];
        std::ostringstream ssHeader;
        ssHeader << "[" << hm.acronym << "] " << hm.name << "  (" << MOD_GROUPS[hm.group].name << ")  •  Score: "
                 << std::fixed << std::setprecision(2) << hm.multiplier << "x";
        sf::Text hText(font, ssHeader.str(), 16);
        hText.setStyle(sf::Text::Bold);
        hText.setFillColor(sf::Color(MOD_GROUPS[hm.group].colorHex));
        hText.setPosition({ 56.0f, 592.0f });
        target.draw(hText);

        sf::Text dText(font, hm.description, 13);
        dText.setFillColor(sf::Color(200, 205, 220));
        dText.setPosition({ 56.0f, 620.0f });
        target.draw(dText);
    } else {
        std::string activeLabel = ctx.mods.getActiveModsLabel();
        if (activeLabel.empty()) activeLabel = "None";
        std::ostringstream ssActive;
        ssActive << "Active Mods: " << activeLabel << "  •  Score Multiplier: "
                 << std::fixed << std::setprecision(2) << ctx.mods.getMultiplier() << "x";
        sf::Text hText(font, ssActive.str(), 16);
        hText.setStyle(sf::Text::Bold);
        hText.setFillColor(sf::Color(255, 215, 60));
        hText.setPosition({ 56.0f, 592.0f });
        target.draw(hText);

        sf::Text hintText(font, "Hover over any modifier to view details • [R] Shuffle • [Del] Clear • [Esc] Close", 13);
        hintText.setFillColor(sf::Color(140, 145, 165));
        hintText.setPosition({ 56.0f, 620.0f });
        target.draw(hintText);
    }

    modShuffleBtn->draw(target);
    modResetBtn->draw(target);
    modCloseBtn->draw(target);
}
