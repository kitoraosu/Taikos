#include "UpdateMapsScreen.hpp"
#include "ScreenManager.hpp"
#include "../../app/GameContext.hpp"
#include "../filesystem/filesystem.hpp"
#include "../beatmap/BeatmapParser.hpp"
#include "../beatmap/BeatmapDatabase.hpp"
#include "../beatmap/RosuPP.hpp"
#include <algorithm>
#include <iostream>
#include <fstream>

UpdateMapsScreen::UpdateMapsScreen(const sf::Font& f)
    : font(f),
      titleText(font),
      statusText(font),
      countText(font),
      currentMapText(font),
      hintText(font)
{
    bgShape.setSize({ 1280.0f, 720.0f });
    bgShape.setFillColor(sf::Color(15, 15, 20));

    titleText.setString("Updating Beatmaps");
    titleText.setCharacterSize(38);
    titleText.setFillColor(sf::Color(255, 255, 255));
    sf::FloatRect tb = titleText.getLocalBounds();
    titleText.setOrigin({ tb.position.x + tb.size.x * 0.5f, tb.position.y + tb.size.y * 0.5f });
    titleText.setPosition({ 640.0f, 250.0f });

    // Progress bar outline
    barOutline.setSize({ 700.0f, 26.0f });
    barOutline.setFillColor(sf::Color(30, 30, 40));
    barOutline.setOutlineThickness(2.0f);
    barOutline.setOutlineColor(sf::Color(70, 70, 90));
    barOutline.setOrigin({ 350.0f, 13.0f });
    barOutline.setPosition({ 640.0f, 360.0f });

    // Progress bar fill
    barFill.setSize({ 0.0f, 26.0f });
    barFill.setFillColor(sf::Color(235, 75, 50));
    barFill.setOrigin({ 0.0f, 13.0f });
    barFill.setPosition({ 640.0f - 350.0f, 360.0f });

    // Status / Percentage text
    statusText.setCharacterSize(22);
    statusText.setFillColor(sf::Color(220, 220, 220));

    // Count text
    countText.setCharacterSize(18);
    countText.setFillColor(sf::Color(160, 160, 175));

    // Current map text
    currentMapText.setCharacterSize(16);
    currentMapText.setFillColor(sf::Color(140, 140, 155));

    hintText.setString("Press Escape to cancel");
    hintText.setCharacterSize(15);
    hintText.setFillColor(sf::Color(100, 100, 115));
    sf::FloatRect hb = hintText.getLocalBounds();
    hintText.setOrigin({ hb.position.x + hb.size.x * 0.5f, hb.position.y + hb.size.y * 0.5f });
    hintText.setPosition({ 640.0f, 660.0f });
}

UpdateMapsScreen::~UpdateMapsScreen() {
    stopWorker();
}

void UpdateMapsScreen::onEnter(GameContext& ctx) {
    ctx.window.setTitle("Taikos - Updating Beatmaps");
    smoothProgress = 0.0f;
    pulseTimer = 0.0f;
    hasRequestedExit = false;
    startWorker();
}

void UpdateMapsScreen::onExit(GameContext& ctx) {
    stopWorker();
}

void UpdateMapsScreen::startWorker() {
    stopWorker();

    isRunning = true;
    shouldCancel = false;
    isDone = false;
    hasRequestedExit = false;
    currentCount = 0;
    totalCount = -1; // -1 indicates counting stage (nothing shown below title)

    {
        std::lock_guard<std::mutex> lock(statusMutex);
        currentSongTitle = "";
    }

    workerThread = std::thread(&UpdateMapsScreen::runScanWorker, this);
}

void UpdateMapsScreen::stopWorker() {
    shouldCancel = true;
    if (workerThread.joinable()) {
        workerThread.join();
    }
    isRunning = false;
}

void UpdateMapsScreen::runScanWorker() {
    fs::path songsDir = get_songs_path();
    std::vector<fs::path> osuFiles;

    // Phase 1: Count all .osu files across Songs directory
    try {
        if (fs::exists(songsDir) && fs::is_directory(songsDir)) {
            for (const auto& entry : fs::recursive_directory_iterator(songsDir)) {
                if (shouldCancel.load()) break;
                if (entry.is_regular_file() && entry.path().extension() == ".osu") {
                    osuFiles.push_back(entry.path());
                }
            }
        }
    } catch (...) {}

    if (shouldCancel.load()) {
        isRunning = false;
        return;
    }

    // Now totalCount is known! The UI can now display progress bar and counters
    totalCount = static_cast<int>(osuFiles.size());

    std::vector<Beatmap> parsedBeatmaps;
    parsedBeatmaps.reserve(osuFiles.size());

    // Phase 2: Parse each beatmap
    for (size_t i = 0; i < osuFiles.size(); ++i) {
        if (shouldCancel.load()) break;

        const auto& path = osuFiles[i];

        auto bmapOpt = BeatmapParser::parseFile(path);
        if (bmapOpt) {
            Beatmap bmap = std::move(*bmapOpt);

            // Check for storyboard (.osb or in .osu)
            std::string sbFile;
            try {
                if (fs::exists(bmap.songDirectory)) {
                    for (const auto& entry : fs::directory_iterator(bmap.songDirectory)) {
                        if (entry.is_regular_file() && entry.path().extension() == ".osb") {
                            sbFile = entry.path().filename().string();
                            break;
                        }
                    }
                }
            } catch (...) {}

            if (sbFile.empty()) {
                // Check if .osu has storyboard sprite events
                std::ifstream osuStream(bmap.filePath);
                std::string line;
                bool inEvents = false;
                while (std::getline(osuStream, line)) {
                    if (line.rfind("[Events]", 0) == 0) {
                        inEvents = true;
                        continue;
                    }
                    if (inEvents) {
                        if (!line.empty() && line[0] == '[') break;
                        if (line.rfind("Sprite,", 0) == 0 || line.rfind("Animation,", 0) == 0) {
                            sbFile = bmap.filePath.filename().string();
                            break;
                        }
                    }
                }
            }
            bmap.storyboardFilename = sbFile;

            // Calculate Taiko Star Rating using rosu-pp
            bmap.starRating = RosuBeatmapHandle::calculateStarsForFile(bmap.filePath);

            {
                std::lock_guard<std::mutex> lock(statusMutex);
                currentSongTitle = bmap.title + " [" + bmap.version + "]";
            }

            parsedBeatmaps.push_back(std::move(bmap));
        }

        currentCount++;
    }

    if (!shouldCancel.load()) {
        // Save database
        BeatmapDatabase::saveToDatabase(BeatmapDatabase::getDefaultDatabasePath(), parsedBeatmaps);
        isDone = true;
    }

    isRunning = false;
}

void UpdateMapsScreen::handleEvent(const sf::Event& event, GameContext& ctx) {
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        if (keyPressed->code == sf::Keyboard::Key::Escape) {
            if (!hasRequestedExit) {
                hasRequestedExit = true;
                shouldCancel = true;
                ctx.screenManager.requestChangeScreen(GameState::MenuSongSelection);
            }
        }
    }
}

void UpdateMapsScreen::update(float dt, GameContext& ctx) {
    pulseTimer += dt;

    if (totalCount.load() > 0) {
        float target = static_cast<float>(currentCount.load()) / static_cast<float>(totalCount.load());
        smoothProgress += (target - smoothProgress) * std::clamp(dt * 10.0f, 0.0f, 1.0f);
    } else {
        smoothProgress = 0.0f;
    }

    if (isDone.load() && !hasRequestedExit) {
        hasRequestedExit = true;
        stopWorker();
        ctx.screenManager.requestChangeScreen(GameState::MenuSongSelection);
    }
}

void UpdateMapsScreen::render(sf::RenderTarget& target, GameContext& ctx) {
    target.draw(bgShape);
    target.draw(titleText);
    target.draw(hintText);

    int total = totalCount.load();

    // "как только посчиталось кол-во карт, а до просто ничего"
    if (total >= 0) {
        int current = currentCount.load();
        int pct = (total > 0) ? static_cast<int>((static_cast<float>(current) / total) * 100.0f) : 100;

        // Progress bar
        float fillW = std::clamp(smoothProgress, 0.0f, 1.0f) * 700.0f;
        barFill.setSize({ fillW, 26.0f });

        target.draw(barOutline);
        target.draw(barFill);

        // Status text (Percentage)
        statusText.setString(std::to_string(pct) + "%");
        sf::FloatRect sb = statusText.getLocalBounds();
        statusText.setOrigin({ sb.position.x + sb.size.x * 0.5f, sb.position.y + sb.size.y * 0.5f });
        statusText.setPosition({ 640.0f, 410.0f });
        target.draw(statusText);

        // Count text
        countText.setString("Processed: " + std::to_string(current) + " / " + std::to_string(total));
        sf::FloatRect cb = countText.getLocalBounds();
        countText.setOrigin({ cb.position.x + cb.size.x * 0.5f, cb.position.y + cb.size.y * 0.5f });
        countText.setPosition({ 640.0f, 445.0f });
        target.draw(countText);

        // Current map
        std::string curSong;
        {
            std::lock_guard<std::mutex> lock(statusMutex);
            curSong = currentSongTitle;
        }
        if (!curSong.empty()) {
            if (curSong.length() > 60) curSong = curSong.substr(0, 57) + "...";
            currentMapText.setString(curSong);
            sf::FloatRect mb = currentMapText.getLocalBounds();
            currentMapText.setOrigin({ mb.position.x + mb.size.x * 0.5f, mb.position.y + mb.size.y * 0.5f });
            currentMapText.setPosition({ 640.0f, 480.0f });
            target.draw(currentMapText);
        }
    }
}

