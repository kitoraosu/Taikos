#include "UpdateMapsScreen.hpp"
#include "ScreenManager.hpp"
#include "../../app/GameContext.hpp"
#include "../filesystem/filesystem.hpp"
#include "../beatmap/BeatmapParser.hpp"
#include "../beatmap/BeatmapDatabase.hpp"
#include "../beatmap/RosuPP.hpp"
#include "../archive/ZipExtractor.hpp"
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

    scanPhase = 0;
    extractProgress = 0.0f;
    extractArchiveIndex = 0;
    extractArchiveTotal = 0;
    extractFailedCount = 0;

    {
        std::lock_guard<std::mutex> lock(statusMutex);
        currentSongTitle = "";
        extractArchiveName = "";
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
    try {
        runScanWorkerImpl();
    } catch (const std::exception& e) {
        // An uncaught exception in a worker thread calls std::terminate
        // and aborts the whole game (0xc0000409 on Windows).
        {
            std::lock_guard<std::mutex> lock(statusMutex);
            currentSongTitle = std::string("Error: ") + e.what();
        }

        isDone = true;
    }

    isRunning = false;
}

void UpdateMapsScreen::runScanWorkerImpl() {
    fs::path songsDir = get_songs_path();
    std::vector<fs::path> osuFiles;

    // =============================================
    // Phase 0: unpack .osz/.zip archives
    // =============================================

    scanPhase = 0;
    extractProgress = 0.0f;

    const ZipExtractionSummary extraction =
        ZipExtractor::extractPendingArchives(
            songsDir,
            [this](const ZipProgress& p)
            {
                if (shouldCancel.load())
                    return false;

                const float perArchive =
                    p.bytesTotal > 0
                        ? static_cast<float>(p.bytesProcessed) /
                          static_cast<float>(p.bytesTotal)
                        : 0.0f;

                const float overall =
                    p.archiveTotal > 0
                        ? (static_cast<float>(p.archiveIndex) +
                           std::min(perArchive, 1.0f)) /
                          static_cast<float>(p.archiveTotal)
                        : 0.0f;

                extractProgress.store(
                    std::clamp(overall, 0.0f, 1.0f)
                );
                extractArchiveIndex.store(p.archiveIndex);
                extractArchiveTotal.store(p.archiveTotal);

                {
                    std::lock_guard<std::mutex> lock(statusMutex);
                    extractArchiveName = p.archiveName;
                }

                return true;
            }
        );

    extractFailedCount.store(extraction.archivesFailed);

    if (shouldCancel.load()) {
        isRunning = false;
        return;
    }

    scanPhase = 1;

    // =============================================
    // Phase 1: Count all .osu files across Songs directory
    // =============================================
    try {
        if (fs::exists(songsDir) && fs::is_directory(songsDir)) {
            std::error_code walkEc;

            for (
                fs::recursive_directory_iterator it(
                    songsDir,
                    fs::directory_options::skip_permission_denied,
                    walkEc
                ),
                end;
                !walkEc && it != end;
                it.increment(walkEc)
            )
            {
                if (shouldCancel.load())
                    break;

                // Songs/failed/ stores broken archives, never beatmaps.
                const fs::path relative =
                    fs::relative(it->path(), songsDir, walkEc);

                if (!relative.empty() &&
                    *relative.begin() == fs::path("failed"))
                {
                    it.disable_recursion_pending();
                    continue;
                }

                if (it->is_regular_file(walkEc) &&
                    pathToUtf8(it->path().extension()) == ".osu")
                {
                    osuFiles.push_back(it->path());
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
                            sbFile = pathToUtf8(entry.path().filename());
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
                            sbFile = pathToUtf8(bmap.filePath.filename());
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

    const int phase = scanPhase.load();

    if (phase != renderedPhase) {
        renderedPhase = phase;

        titleText.setString(
            phase == 0 ? "Unpacking Beatmaps" : "Updating Beatmaps"
        );

        const sf::FloatRect tb = titleText.getLocalBounds();
        titleText.setOrigin({
            tb.position.x + tb.size.x * 0.5f,
            tb.position.y + tb.size.y * 0.5f
        });

        smoothProgress = phase == 0 ? extractProgress.load() : 0.0f;
    }

    float target = 0.0f;

    if (phase == 0) {
        target = extractProgress.load();
    } else if (totalCount.load() > 0) {
        target = static_cast<float>(currentCount.load()) /
                 static_cast<float>(totalCount.load());
    }

    smoothProgress +=
        (target - smoothProgress) *
        std::clamp(dt * 10.0f, 0.0f, 1.0f);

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

    const bool extracting = scanPhase.load() == 0;

    // During extraction the archive count is known immediately.
    // During scanning -1 means the .osu count is not ready yet.
    int total = extracting
        ? static_cast<int>(extractArchiveTotal.load())
        : totalCount.load();

    if (total < 0)
        return;

    const int current = extracting
        ? static_cast<int>(extractArchiveIndex.load()) + 1
        : currentCount.load();

    const int pct = static_cast<int>(
        std::clamp(smoothProgress, 0.0f, 1.0f) * 100.0f
    );

    float fillW = std::clamp(smoothProgress, 0.0f, 1.0f) * 700.0f;
    barFill.setSize({ fillW, 26.0f });

    target.draw(barOutline);
    target.draw(barFill);

    auto drawCentered = [&](sf::Text& text, const std::string& value, float y)
    {
        text.setString(value);

        const sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin({
            bounds.position.x + bounds.size.x * 0.5f,
            bounds.position.y + bounds.size.y * 0.5f
        });
        text.setPosition({ 640.0f, y });
        target.draw(text);
    };

    drawCentered(statusText, std::to_string(pct) + "%", 410.0f);

    std::string counterText = extracting
        ? "Unpacking: " + std::to_string(current) + " / " +
          std::to_string(total)
        : "Processed: " + std::to_string(current) + " / " +
          std::to_string(total);

    if (extracting) {
        const uint64_t failed = extractFailedCount.load();

        if (failed > 0) {
            counterText += "  (failed: " +
                std::to_string(failed) + " -> Songs/failed/)";
        }
    }

    drawCentered(countText, counterText, 445.0f);

    std::string detail;

    {
        std::lock_guard<std::mutex> lock(statusMutex);
        detail = extracting ? extractArchiveName : currentSongTitle;
    }

    if (!detail.empty()) {
        if (detail.length() > 60)
            detail = detail.substr(0, 57) + "...";

        drawCentered(currentMapText, detail, 480.0f);
    }
}

