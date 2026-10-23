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
    songStatsText.setPosition({ 40.0f, 195.0f });

    emptyTitleText.setString("No Beatmaps Found");
    emptyTitleText.setCharacterSize(28);
    emptyTitleText.setFillColor(sf::Color(255, 100, 100));
    emptyTitleText.setPosition({ 40.0f, 40.0f });

    emptyDescText.setString("Press F5 to update beatmaps\nPlace .osz or folders into Songs/");
    emptyDescText.setCharacterSize(18);
    emptyDescText.setFillColor(sf::Color(180, 180, 190));
    emptyDescText.setPosition({ 40.0f, 90.0f });

    // Buttons
    backButton = std::make_unique<Button>(sf::Vector2f(20.0f, 655.0f), sf::Vector2f(120.0f, 45.0f), "Back", font, 20);
    refreshButton = std::make_unique<Button>(sf::Vector2f(160.0f, 655.0f), sf::Vector2f(150.0f, 45.0f), "F5 Update", font, 20);
    playButton = std::make_unique<Button>(sf::Vector2f(330.0f, 655.0f), sf::Vector2f(170.0f, 45.0f), "PLAY", font, 22, sf::Color(235, 75, 50));
    playButton->setColors(sf::Color(235, 75, 50), sf::Color(255, 100, 70), sf::Color::White);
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
        std::string folderKey = bmap.songDirectory.filename().string();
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
            group.isExpanded = true;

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
                carouselItems.push_back(diffItem);
            }
        }
    }

    if (selectedCarouselIndex >= static_cast<int>(carouselItems.size())) {
        selectedCarouselIndex = std::max(0, static_cast<int>(carouselItems.size()) - 1);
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
            currentScrollPos = static_cast<float>(targetCarouselIdx);
            targetScrollPos = static_cast<float>(targetCarouselIdx);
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
    targetScrollPos = static_cast<float>(index);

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
            ss << "Overall Difficulty (OD): " << std::fixed << std::setprecision(1) << bmap.overallDifficulty << "\n"
               << "HP Drain Rate: " << bmap.hpDrainRate << "\n"
               << "Slider Velocity: " << bmap.sliderMultiplier << "x\n"
               << "Hit Objects: " << bmap.hitObjects.size() << "\n\n"
               << "Mode: " << (bmap.mode == 1 ? "osu!taiko (Native)" : "osu!standard (Auto-Converted)") << "\n"
               << "Audio File: " << bmap.audioFilename;
            if (!bmap.storyboardFilename.empty()) {
                ss << "\nStoryboard: " << bmap.storyboardFilename;
            }
            songStatsText.setString(ss.str());
        }
    } else {
        std::string dispTitle = set.title;
        if (dispTitle.length() > 24) dispTitle = dispTitle.substr(0, 22) + "...";
        songTitleText.setString(dispTitle);
        songArtistText.setString("Artist: " + set.artist);
        songDiffText.setString(std::to_string(set.difficulties.size()) + " Difficulties Available");
        songCreatorText.setString("Mapped by " + set.creator);

        std::ostringstream ss;
        ss << "Folder: " << set.songDirectory.filename().string() << "\n"
           << "Difficulties: " << set.difficulties.size() << "\n";
        if (!set.storyboardFilename.empty()) {
            ss << "Storyboard: " << set.storyboardFilename << "\n";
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

void SongSelectScreen::onEnter(GameContext& ctx) {
    ctx.window.setTitle("Taikos - Song Selection");

    reloadSongs(ctx);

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
    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>()) {
        sf::Vector2f mPos = ctx.window.mapPixelToCoords(mouseMoved->position);
        backButton->updateHover(mPos);
        refreshButton->updateHover(mPos);
        playButton->updateHover(mPos);

        // Check hover over carousel cards
        hoveredCarouselIndex = -1;
        for (int i = 0; i < static_cast<int>(carouselItems.size()); ++i) {
            float itemCenterY = 360.0f + (static_cast<float>(i) - currentScrollPos) * 66.0f;
            if (itemCenterY < -70.0f || itemCenterY > 790.0f) continue;

            float distY = std::abs(itemCenterY - 360.0f);
            float curveOffset = (distY * distY) / 1100.0f;
            float baseX = (i == selectedCarouselIndex) ? 520.0f : 570.0f;
            float itemX = baseX + curveOffset;
            float itemHeight = (i == selectedCarouselIndex) ? 60.0f : 52.0f;
            float itemY = itemCenterY - itemHeight / 2.0f;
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
            if (refreshButton->handleClick(mPos)) return;
            if (playButton->handleClick(mPos)) return;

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
                playCurrentSelection(ctx);
                break;

            default: break;
        }
    }
}

void SongSelectScreen::update(float dt, GameContext& ctx) {
    backButton->update(dt);
    refreshButton->update(dt);
    playButton->update(dt);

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
        target.draw(songStatsText);
    } else {
        target.draw(emptyTitleText);
        target.draw(emptyDescText);
    }

    // 2. Carousel Cards (McOsu / osu! style curved carousel)
    for (int i = 0; i < static_cast<int>(carouselItems.size()); ++i) {
        float itemCenterY = 360.0f + (static_cast<float>(i) - currentScrollPos) * 66.0f;
        if (itemCenterY < -70.0f || itemCenterY > 790.0f) continue;

        const auto& item = carouselItems[i];
        bool isSelected = (i == selectedCarouselIndex);
        bool isHovered = (i == hoveredCarouselIndex);

        float distY = std::abs(itemCenterY - 360.0f);
        float curveOffset = (distY * distY) / 1100.0f;
        float baseX = isSelected ? 520.0f : 570.0f;
        float itemX = baseX + curveOffset;

        float itemHeight = isSelected ? 60.0f : 52.0f;
        float itemY = itemCenterY - itemHeight / 2.0f;
        float itemWidth = 1280.0f - itemX + 30.0f;

        // Card background
        sf::RectangleShape cardShape({ itemWidth, itemHeight });
        cardShape.setPosition({ itemX, itemY });

        sf::Color bgColor;
        if (item.type == CarouselItem::Type::Mapset) {
            bgColor = isSelected ? sf::Color(45, 45, 60, 240) : sf::Color(25, 25, 35, 220);
        } else {
            bgColor = isSelected ? sf::Color(55, 45, 50, 240) : sf::Color(32, 28, 35, 220);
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
        sf::RectangleShape badge({ 10.0f, itemHeight });
        badge.setPosition({ itemX, itemY });
        badge.setFillColor(item.badgeColor);
        target.draw(badge);

        // Text
        sf::Text mainText(font);
        mainText.setCharacterSize(isSelected ? 20 : 18);
        mainText.setFillColor(sf::Color::White);
        std::string txt = item.mainText;
        if (txt.length() > 36) txt = txt.substr(0, 34) + "...";
        mainText.setString(txt);
        mainText.setPosition({ itemX + 22.0f, itemY + (isSelected ? 6.0f : 4.0f) });
        target.draw(mainText);

        sf::Text subText(font);
        subText.setCharacterSize(isSelected ? 14 : 12);
        subText.setFillColor(sf::Color(180, 180, 195));
        std::string sub = item.subText;
        if (sub.length() > 42) sub = sub.substr(0, 40) + "...";
        subText.setString(sub);
        subText.setPosition({ itemX + 24.0f, itemY + (isSelected ? 32.0f : 28.0f) });
        target.draw(subText);
    }

    // 3. Bottom controls
    backButton->draw(target);
    refreshButton->draw(target);
    playButton->draw(target);
}
