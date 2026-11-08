#include "GameplayScreen.hpp"
#include "../../app/GameContext.hpp"
#include "ScreenManager.hpp"
#include "../filesystem/filesystem.hpp"
#include "../score/ScoreDatabase.hpp"
#include "../animations/easing.h"
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <cmath>

static constexpr float TARGET_X = 200.0f;
static constexpr float TRACK_Y = 200.0f;
static constexpr float TRACK_HEIGHT = 170.0f;
static constexpr float NOTE_Y = TRACK_Y + TRACK_HEIGHT / 2.0f;

GameplayScreen::GameplayScreen(const sf::Font& font)
    : font(font),
      scoreText(font, "00000000", 30),
      comboText(font, "0x", 36),
      accText(font, "100.00%", 22),
      ppText(font, "0.0pp", 22),
      songTitleText(font, "", 20),
      pauseTitle(font, "PAUSED", 52),
      hitErrorBar(font, { 640.0f, 675.0f })
{
    // Загрузка текстур нот
    texturesLoaded = hitCircleTex.loadFromFile(resolve_asset_path("assets/hitcircle.png")) &&
                     hitCircleOverTex.loadFromFile(resolve_asset_path("assets/hitcircleover.png"));

    // Игровая дорожка (Track)
    trackBg.setSize({ 1280.0f, TRACK_HEIGHT });
    trackBg.setPosition({ 0.0f, TRACK_Y });
    trackBg.setFillColor(sf::Color(22, 22, 28, 235));

    trackBorderTop.setSize({ 1280.0f, 4.0f });
    trackBorderTop.setPosition({ 0.0f, TRACK_Y });
    trackBorderTop.setFillColor(sf::Color(80, 80, 100));

    trackBorderBottom.setSize({ 1280.0f, 4.0f });
    trackBorderBottom.setPosition({ 0.0f, TRACK_Y + TRACK_HEIGHT - 4.0f });
    trackBorderBottom.setFillColor(sf::Color(80, 80, 100));

    // Мишень попадания (Hit Target) - увеличена под новый размер нот
    hitTargetOuter.setRadius(52.0f);
    hitTargetOuter.setOrigin({ 52.0f, 52.0f });
    hitTargetOuter.setPosition({ TARGET_X, NOTE_Y });
    hitTargetOuter.setFillColor(sf::Color(35, 35, 45, 180));
    hitTargetOuter.setOutlineThickness(3.5f);
    hitTargetOuter.setOutlineColor(sf::Color(230, 230, 255));

    hitTargetInner.setRadius(30.0f);
    hitTargetInner.setOrigin({ 30.0f, 30.0f });
    hitTargetInner.setPosition({ TARGET_X, NOTE_Y });
    hitTargetInner.setFillColor(sf::Color::Transparent);
    hitTargetInner.setOutlineThickness(2.0f);
    hitTargetInner.setOutlineColor(sf::Color(150, 150, 180));

    // Барабан слева (Taiko Drum) - увеличен
    drumRim.setRadius(64.0f);
    drumRim.setOrigin({ 64.0f, 64.0f });
    drumRim.setPosition({ 90.0f, NOTE_Y });
    drumRim.setFillColor(sf::Color(45, 45, 58));
    drumRim.setOutlineThickness(3.5f);
    drumRim.setOutlineColor(sf::Color(190, 190, 220));

    drumCenter.setRadius(38.0f);
    drumCenter.setOrigin({ 38.0f, 38.0f });
    drumCenter.setPosition({ 90.0f, NOTE_Y });
    drumCenter.setFillColor(sf::Color(65, 65, 80));

    // HUD
    scoreText.setFillColor(sf::Color::White);
    scoreText.setStyle(sf::Text::Bold);
    scoreText.setPosition({ 1100.0f, 25.0f });

    comboText.setFillColor(sf::Color(255, 215, 60));
    comboText.setStyle(sf::Text::Bold);
    comboText.setPosition({ 40.0f, 385.0f });

    accText.setFillColor(sf::Color(200, 220, 255));
    accText.setPosition({ 1140.0f, 65.0f });

    ppText.setFillColor(sf::Color(255, 215, 60)); // Gold PP
    ppText.setStyle(sf::Text::Bold);
    ppText.setPosition({ 1140.0f, 95.0f });

    songTitleText.setFillColor(sf::Color(230, 230, 240));
    songTitleText.setPosition({ 40.0f, 25.0f });

    progressBarBg.setSize({ 1280.0f, 4.0f });
    progressBarBg.setPosition({ 0.0f, 0.0f });
    progressBarBg.setFillColor(sf::Color(50, 50, 60));

    progressBar.setSize({ 0.0f, 4.0f });
    progressBar.setPosition({ 0.0f, 0.0f });
    progressBar.setFillColor(sf::Color(100, 200, 255));

    // Пауза UI
    pauseOverlay.setSize({ 1280.0f, 720.0f });
    pauseOverlay.setFillColor(sf::Color(10, 10, 15, 215));

    pauseTitle.setFillColor(sf::Color::White);
    sf::FloatRect ptb = pauseTitle.getLocalBounds();
    pauseTitle.setPosition({ (1280.0f - ptb.size.x) / 2.0f - ptb.position.x, 180.0f });

    resumeBtn = std::make_unique<Button>(
        sf::Vector2f(490.0f, 280.0f), sf::Vector2f(300.0f, 50.0f),
        "Resume", font, 22, sf::Color(60, 110, 80, 230)
    );

    retryBtn = std::make_unique<Button>(
        sf::Vector2f(490.0f, 350.0f), sf::Vector2f(300.0f, 50.0f),
        "Retry", font, 22, sf::Color(70, 70, 120, 230)
    );

    quitBtn = std::make_unique<Button>(
        sf::Vector2f(490.0f, 420.0f), sf::Vector2f(300.0f, 50.0f),
        "Quit to Songs", font, 22, sf::Color(120, 50, 60, 230)
    );
}

void GameplayScreen::onEnter(GameContext& ctx) {
    if (!ctx.selectedBeatmap.has_value()) {
        ctx.screenManager.requestChangeScreen(GameState::MenuSongSelection);
        return;
    }

    beatmap = *ctx.selectedBeatmap;
    ctx.window.setTitle("Taikos - " + beatmap.getDisplayTitle());
    songTitleText.setString(beatmap.getDisplayTitle());

    // Загрузка фона карты
    if (!beatmap.backgroundFilename.empty()) {
        bgRenderer.load(beatmap.songDirectory / beatmap.backgroundFilename);
    }

    // Загрузка сториборда
    fs::path sbOsuPath = beatmap.filePath;
    if (!beatmap.storyboardFilename.empty() && !beatmap.storyboardFilename.ends_with(".osb")) {
        sbOsuPath = beatmap.songDirectory / beatmap.storyboardFilename;
    }
    storyboardRenderer.load(sbOsuPath, beatmap.songDirectory);

    // Загрузка видео-фона
    if (ctx.config.isVideoEnabled() && !beatmap.videoFilename.empty()) {
        fs::path videoPath = beatmap.songDirectory / beatmap.videoFilename;
        if (checkFileExist(videoPath)) {
            videoPlayer.load(videoPath, beatmap.videoOffset);
        }
    }

    // Загрузка rosu-pp и настройка UR бара
    rosuHandle.loadFromFile(beatmap.filePath);
    hitErrorBar.setWindows(beatmap.hitWindow300, beatmap.hitWindow100, beatmap.hitWindow50);
    hitErrorBar.reset();
    currentPP = 0.0;
    ppText.setString("0.0pp");

    resumeBtn->setCallback([this, &ctx]() {
        isPaused = false;
        ctx.audio.unPauseAudio();
    });

    retryBtn->setCallback([this, &ctx]() {
        restartGame(ctx);
    });

    quitBtn->setCallback([&ctx]() {
        ctx.audio.stopAudio();
        ctx.screenManager.requestChangeScreen(GameState::MenuSongSelection);
    });

    restartGame(ctx);
}

void GameplayScreen::restartGame(GameContext& ctx) {
    isPaused = false;
    isFinished = false;
    audioStarted = false;
    currentAudioPos = 0;
    nextNoteIndex = 0;
    comboScale = 1.0f;
    drumScale = 1.0f;
    hitEffects.clear();
    judgementEffects.clear();

    score = TaikoScore();
    currentPP = 0.0;
    ppText.setString("0.0pp");
    hitErrorBar.reset();

    for (auto& obj : beatmap.hitObjects) {
        obj.hit = false;
        obj.hitSecond = false;
        obj.judgement = Judgement::None;
    }

    if (ctx.audio.checkMusicIsActive()) {
        ctx.audio.stopAudio();
    }

    fs::path musicPath = beatmap.songDirectory / beatmap.audioFilename;
    if (checkFileExist(musicPath)) {
        ctx.audio.loadAudio(musicPath);
    }

    int firstTime = beatmap.getFirstObjectTime();
    if (firstTime < 1500) {
        leadInMs = 1500 - firstTime;
    } else {
        leadInMs = 0;
    }

    leadInClock.restart();
}

void GameplayScreen::onExit(GameContext& ctx) {
    if (ctx.audio.checkMusicIsActive()) {
        ctx.audio.stopAudio();
    }
    storyboardRenderer.unload();
    videoPlayer.unload();
}

void GameplayScreen::triggerHitEffect(const sf::Vector2f& pos, const sf::Color& col, float radius) {
    HitEffect eff;
    eff.position = pos;
    eff.color = col;
    eff.radius = radius;
    eff.maxLifetime = 0.30f;
    hitEffects.push_back(eff);

    // Анимация подскока комбо
    comboScale = 1.35f;
}

void GameplayScreen::triggerJudgementEffect(Judgement j, int offset) {
    JudgementEffect eff;
    eff.position = { TARGET_X, TRACK_Y - 35.0f };
    eff.maxLifetime = 0.55f;

    if (j == Judgement::Great) {
        eff.text = "GREAT";
        eff.color = sf::Color(255, 215, 0);
    } else if (j == Judgement::Good) {
        eff.text = "GOOD";
        eff.color = sf::Color(100, 220, 255);
    } else {
        eff.text = "MISS";
        eff.color = sf::Color(255, 80, 80);
    }

    judgementEffects.push_back(eff);
}

void GameplayScreen::processHit(TaikoColor keyColor, GameContext& ctx) {
    if (isPaused || isFinished) return;

    if (keyColor == TaikoColor::Don) {
        ctx.audio.playSound("hitZ");
    } else {
        ctx.audio.playSound("hitX");
    }

    double bestDiff = 999999.0;
    int bestIndex = -1;

    for (size_t i = nextNoteIndex; i < beatmap.hitObjects.size(); ++i) {
        auto& note = beatmap.hitObjects[i];
        if (note.hit) continue;

        double diff = std::abs(note.time - currentAudioPos);
        if (note.time > currentAudioPos + beatmap.hitWindow50) {
            break;
        }

        if (diff <= beatmap.hitWindow50) {
            if (diff < bestDiff) {
                bestDiff = diff;
                bestIndex = static_cast<int>(i);
            }
        }
    }

    if (bestIndex != -1) {
        auto& note = beatmap.hitObjects[bestIndex];

        if (note.color == keyColor) {
            note.hit = true;

            sf::Color effCol = (keyColor == TaikoColor::Don) ? ctx.config.getDonColour() : ctx.config.getKaColour();
            float effRad = note.isBig ? 68.0f : 48.0f;
            triggerHitEffect({ TARGET_X, NOTE_Y }, effCol, effRad);

            float hitOffset = static_cast<float>(currentAudioPos - note.time);

            if (bestDiff <= beatmap.hitWindow300) {
                note.judgement = Judgement::Great;
                score.count300++;
                score.combo++;
                score.totalScore += 300 * std::min(score.combo, 100);
                triggerJudgementEffect(Judgement::Great, static_cast<int>(note.time - currentAudioPos));
                hitErrorBar.addHit(hitOffset, sf::Color(60, 200, 255));
            } else if (bestDiff <= beatmap.hitWindow100) {
                note.judgement = Judgement::Good;
                score.count100++;
                score.combo++;
                score.totalScore += 100 * std::min(score.combo, 100);
                triggerJudgementEffect(Judgement::Good, static_cast<int>(note.time - currentAudioPos));
                hitErrorBar.addHit(hitOffset, sf::Color(80, 220, 90));
            } else {
                note.judgement = Judgement::Miss;
                score.countMiss++;
                score.combo = 0;
                triggerJudgementEffect(Judgement::Miss, static_cast<int>(note.time - currentAudioPos));
                hitErrorBar.addHit(hitOffset, sf::Color(255, 80, 80));
            }

            if (score.combo > score.maxCombo) {
                score.maxCombo = score.combo;
            }

            if (rosuHandle.isValid()) {
                currentPP = rosuHandle.calculatePP(score.maxCombo, score.count300, score.count100, score.countMiss);
                std::ostringstream ssPP;
                ssPP << std::fixed << std::setprecision(1) << currentPP << "pp";
                ppText.setString(ssPP.str());
            }
        } else {
            note.hit = true;
            note.judgement = Judgement::Miss;
            score.countMiss++;
            score.combo = 0;
            triggerJudgementEffect(Judgement::Miss, static_cast<int>(note.time - currentAudioPos));
            hitErrorBar.addHit(static_cast<float>(currentAudioPos - note.time), sf::Color(255, 80, 80));

            if (rosuHandle.isValid()) {
                currentPP = rosuHandle.calculatePP(score.maxCombo, score.count300, score.count100, score.countMiss);
                std::ostringstream ssPP;
                ssPP << std::fixed << std::setprecision(1) << currentPP << "pp";
                ppText.setString(ssPP.str());
            }
        }
    }
}

void GameplayScreen::handleEvent(const sf::Event& event, GameContext& ctx) {
    if (isPaused) {
        if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>()) {
            sf::Vector2f mPos = ctx.window.mapPixelToCoords(mouseMoved->position);
            resumeBtn->updateHover(mPos);
            retryBtn->updateHover(mPos);
            quitBtn->updateHover(mPos);
        }

        if (const auto* mousePress = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (mousePress->button == sf::Mouse::Button::Left) {
                sf::Vector2f mPos = ctx.window.mapPixelToCoords(mousePress->position);
                if (resumeBtn->handleClick(mPos)) return;
                if (retryBtn->handleClick(mPos)) return;
                if (quitBtn->handleClick(mPos)) return;
            }
        }

        if (const auto* keyPress = event.getIf<sf::Event::KeyPressed>()) {
            if (keyPress->code == sf::Keyboard::Key::Escape) {
                isPaused = false;
                ctx.audio.unPauseAudio();
            } else if (keyPress->code == sf::Keyboard::Key::R) {
                restartGame(ctx);
            }
        }
        return;
    }

    if (const auto* keyPress = event.getIf<sf::Event::KeyPressed>()) {
        switch (keyPress->code) {
            case sf::Keyboard::Key::Escape:
                isPaused = true;
                ctx.audio.pauseAudio();
                break;
            case sf::Keyboard::Key::R:
                restartGame(ctx);
                break;
            default: break;
        }

        // Custom Keybinds - strictly prevent auto-repeat spam when keys are held down
        if (keyPress->code == ctx.config.getKeyKatLeft()) {
            if (!keyKatLeftDown) {
                keyKatLeftDown = true;
                processHit(TaikoColor::Kat, ctx);
            }
        } else if (keyPress->code == ctx.config.getKeyDonLeft()) {
            if (!keyDonLeftDown) {
                keyDonLeftDown = true;
                processHit(TaikoColor::Don, ctx);
            }
        } else if (keyPress->code == ctx.config.getKeyDonRight()) {
            if (!keyDonRightDown) {
                keyDonRightDown = true;
                processHit(TaikoColor::Don, ctx);
            }
        } else if (keyPress->code == ctx.config.getKeyKatRight()) {
            if (!keyKatRightDown) {
                keyKatRightDown = true;
                processHit(TaikoColor::Kat, ctx);
            }
        }
    }

    if (const auto* keyRel = event.getIf<sf::Event::KeyReleased>()) {
        if (keyRel->code == ctx.config.getKeyKatLeft()) {
            keyKatLeftDown = false;
        } else if (keyRel->code == ctx.config.getKeyDonLeft()) {
            keyDonLeftDown = false;
        } else if (keyRel->code == ctx.config.getKeyDonRight()) {
            keyDonRightDown = false;
        } else if (keyRel->code == ctx.config.getKeyKatRight()) {
            keyKatRightDown = false;
        }
    }

    if (event.is<sf::Event::FocusLost>()) {
        if (!isPaused && !isFinished) {
            isPaused = true;
            ctx.audio.pauseAudio();
        }
        keyKatLeftDown = false;
        keyDonLeftDown = false;
        keyDonRightDown = false;
        keyKatRightDown = false;
    }
}

void GameplayScreen::update(float dt, GameContext& ctx) {
    if (isPaused) {
        resumeBtn->update(dt);
        retryBtn->update(dt);
        quitBtn->update(dt);
        return;
    }
    if (isFinished) return;

    if (leadInMs > 0) {
        int elapsed = static_cast<int>(leadInClock.getElapsedTime().asMilliseconds());
        if (elapsed < leadInMs) {
            currentAudioPos = static_cast<double>(elapsed - leadInMs);
        } else {
            leadInMs = 0;
            currentAudioPos = 0.0;
            ctx.audio.playAudio();
            audioStarted = true;
        }
    } else {
        if (!audioStarted) {
            ctx.audio.playAudio();
            audioStarted = true;
        }
        currentAudioPos = ctx.audio.getSmoothedMusicPos();
    }

    // Пропуск нот (Miss по тайм-ауту)
    for (size_t i = nextNoteIndex; i < beatmap.hitObjects.size(); ++i) {
        auto& note = beatmap.hitObjects[i];
        if (note.hit) continue;

        if (currentAudioPos > note.time + beatmap.hitWindow50) {
            note.hit = true;
            note.judgement = Judgement::Miss;
            score.countMiss++;
            score.combo = 0;
            triggerJudgementEffect(Judgement::Miss, 0);

            if (rosuHandle.isValid()) {
                currentPP = rosuHandle.calculatePP(score.maxCombo, score.count300, score.count100, score.countMiss);
                std::ostringstream ssPP;
                ssPP << std::fixed << std::setprecision(1) << currentPP << "pp";
                ppText.setString(ssPP.str());
            }
        } else {
            nextNoteIndex = i;
            break;
        }
    }

    // Затухание анимаций скейла комбо к 1.0f (барабан не пульсирует)
    if (comboScale > 1.0f) {
        comboScale = std::max(1.0f, comboScale - dt * 2.5f);
    }
    drumScale = 1.0f;

    // Обновление Hit Error Bar
    hitErrorBar.update(dt);

    // Обновление HUD
    std::ostringstream ssScore;
    ssScore << std::setfill('0') << std::setw(8) << score.totalScore;
    scoreText.setString(ssScore.str());

    std::ostringstream ssCombo;
    ssCombo << score.combo << "x";
    comboText.setString(ssCombo.str());
    comboText.setScale({ comboScale, comboScale });

    std::ostringstream ssAcc;
    ssAcc << std::fixed << std::setprecision(2) << score.getAccuracy() << "%";
    accText.setString(ssAcc.str());

    int totalLen = ctx.audio.GetMusicLength();
    if (totalLen > 0) {
        float progress = std::clamp(static_cast<float>(currentAudioPos) / static_cast<float>(totalLen), 0.0f, 1.0f);
        progressBar.setSize({ 1280.0f * progress, 4.0f });
    }

    // Обновление анимаций ударов
    for (auto it = hitEffects.begin(); it != hitEffects.end();) {
        it->lifetime += dt;
        if (it->lifetime >= it->maxLifetime) {
            it = hitEffects.erase(it);
        } else {
            ++it;
        }
    }

    // Обновление всплывающего текста Judgement
    for (auto it = judgementEffects.begin(); it != judgementEffects.end();) {
        it->lifetime += dt;
        it->position.y -= dt * 70.0f;
        if (it->lifetime >= it->maxLifetime) {
            it = judgementEffects.erase(it);
        } else {
            ++it;
        }
    }

    // Обновление видео-фона
    if (ctx.config.isVideoEnabled()) {
        videoPlayer.update(static_cast<int>(currentAudioPos));
    }

    // Проверка окончания карты
    int lastTime = beatmap.getLastObjectTime();
    if (currentAudioPos > lastTime + 1000 || (audioStarted && !ctx.audio.checkMusicIsActive() && currentAudioPos > 1000)) {
        isFinished = true;
        score.pp = currentPP;
        ctx.lastScore = score;

        // Сохранение локального скора
        SavedScore s;
        s.id = std::to_string(std::time(nullptr));
        s.beatmapPath = beatmap.filePath.string();
        s.beatmapTitle = beatmap.title;
        s.beatmapDiff = beatmap.version;
        s.playerName = "Player";
        s.timestamp = static_cast<uint64_t>(std::time(nullptr));

        std::time_t t = std::time(nullptr);
        std::tm tm{};
#if defined(_WIN32)
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tm);
        s.dateFormatted = buf;

        s.totalScore = static_cast<int>(score.totalScore);
        s.maxCombo = score.maxCombo;
        s.count300 = score.count300;
        s.count100 = score.count100;
        s.countMiss = score.countMiss;
        s.accuracy = score.getAccuracy();
        s.pp = currentPP;
        s.grade = score.getGrade();

        ScoreDatabase::addScore(ScoreDatabase::getDefaultDatabasePath(), s);

        ctx.screenManager.requestChangeScreen(GameState::GameResults);
    }
}

void GameplayScreen::render(sf::RenderTarget& target, GameContext& ctx) {
    // 0. Видео-фон или статичный фон с затемнением 90%
    if (ctx.config.isVideoEnabled() && videoPlayer.hasVideo()) {
        videoPlayer.draw(target, 0.90f);
    } else {
        bgRenderer.draw(target, 0.90f);
    }

    // 0.1. Сториборд под геймплеем (Underlay: слои Background, Fail, Pass, Foreground)
    if (ctx.config.isStoryboardEnabled()) {
        storyboardRenderer.drawUnderlay(target, static_cast<int>(currentAudioPos));
    }

    // 1. Трек и разметка
    target.draw(trackBg);
    target.draw(trackBorderTop);
    target.draw(trackBorderBottom);

    // 2. Барлайны (тактовые черты) из timingPoints
    sf::RectangleShape barline({ 2.5f, TRACK_HEIGHT - 8.0f });
    barline.setFillColor(sf::Color(255, 255, 255, 75));

    for (const auto& tp : beatmap.timingPoints) {
        if (!tp.uninherited) continue;
        double measureLen = tp.beatLength * tp.meter;
        if (measureLen <= 0.0) measureLen = 2000.0;

        int startTime = tp.time;
        int endTime = beatmap.getLastObjectTime() + 1000;

        for (double t = startTime; t <= endTime; t += measureLen) {
            if (t < currentAudioPos - 500) continue;
            if (t > currentAudioPos + 2500) break;

            double sv = beatmap.getSliderVelocityAt(t);
            float bx = TARGET_X + static_cast<float>(t - currentAudioPos) * static_cast<float>(sv);
            if (bx >= TARGET_X - 100.0f && bx <= 1280.0f) {
                barline.setPosition({ bx, TRACK_Y + 4.0f });
                target.draw(barline);
            }
        }
    }

    // Отрисовка мишени
    target.draw(hitTargetOuter);
    target.draw(hitTargetInner);

    // 3. Ноты (движутся справа налево к TARGET_X)
    std::vector<int> visibleIndices;
    visibleIndices.reserve(64);
    int maxNotes = (ctx.config.isNoteLimiterEnabled() && ctx.config.getMaxNotesOnScreen() < 15000)
                   ? ctx.config.getMaxNotesOnScreen()
                   : 999999;

    for (size_t i = nextNoteIndex; i < beatmap.hitObjects.size(); ++i) {
        const auto& note = beatmap.hitObjects[i];
        if (note.hit) continue;

        float nx = TARGET_X + static_cast<float>(note.time - currentAudioPos) * static_cast<float>(note.speed);
        if (nx < TARGET_X - 140.0f) continue;
        if (nx > 1340.0f) {
            if (note.time > currentAudioPos + 4000) break;
            continue;
        }

        visibleIndices.push_back(static_cast<int>(i));
        if (static_cast<int>(visibleIndices.size()) >= maxNotes) {
            break;
        }
    }

    // Отрисовка в обратном порядке: более ранние ноты рисуются поверх более поздних
    for (int idx = static_cast<int>(visibleIndices.size()) - 1; idx >= 0; --idx) {
        const auto& note = beatmap.hitObjects[visibleIndices[idx]];
        float nx = TARGET_X + static_cast<float>(note.time - currentAudioPos) * static_cast<float>(note.speed);

        // Крупный канонический размер нот!
        float radius = note.isBig ? 68.0f : 48.0f;
        sf::Color noteColor = (note.color == TaikoColor::Don) ? ctx.config.getDonColour() : ctx.config.getKaColour();

        if (texturesLoaded) {
            sf::Sprite noteSprite(hitCircleTex);
            sf::Vector2u texSize = hitCircleTex.getSize();
            float scale = (radius * 2.0f) / static_cast<float>(texSize.x);
            noteSprite.setScale({ scale, scale });
            noteSprite.setOrigin({ texSize.x / 2.0f, texSize.y / 2.0f });
            noteSprite.setPosition({ nx, NOTE_Y });
            noteSprite.setColor(noteColor);
            target.draw(noteSprite);

            sf::Sprite overSprite(hitCircleOverTex);
            sf::Vector2u overSize = hitCircleOverTex.getSize();
            float scaleOver = (radius * 2.0f) / static_cast<float>(overSize.x);
            overSprite.setScale({ scaleOver, scaleOver });
            overSprite.setOrigin({ overSize.x / 2.0f, overSize.y / 2.0f });
            overSprite.setPosition({ nx, NOTE_Y });
            target.draw(overSprite);
        } else {
            sf::CircleShape fallbackCircle(radius);
            fallbackCircle.setOrigin({ radius, radius });
            fallbackCircle.setPosition({ nx, NOTE_Y });
            fallbackCircle.setFillColor(noteColor);
            fallbackCircle.setOutlineThickness(3.5f);
            fallbackCircle.setOutlineColor(sf::Color::White);
            target.draw(fallbackCircle);
        }
    }

    // 4. Эффекты ударов (Hit Effects)
    for (const auto& eff : hitEffects) {
        float progress = eff.lifetime / eff.maxLifetime;
        float r = eff.radius + progress * 35.0f;
        std::uint8_t alpha = static_cast<std::uint8_t>((1.0f - progress) * 220.0f);

        sf::CircleShape ring(r);
        ring.setOrigin({ r, r });
        ring.setPosition(eff.position);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(5.0f * (1.0f - progress));
        ring.setOutlineColor(sf::Color(eff.color.r, eff.color.g, eff.color.b, alpha));
        target.draw(ring);
    }

    // 5. Барабан слева (Taiko Drum): 4 независимые зоны (Kat L, Kat R, Don L, Don R) БЕЗ пульсации
    sf::Vector2f drumPos(90.0f, NOTE_Y);

    auto drawSemicircle = [&target](sf::Vector2f center, float radius, bool isLeft, sf::Color color) {
        sf::VertexArray va(sf::PrimitiveType::TriangleFan);
        va.append(sf::Vertex{ center, color });
        const int segments = 28;
        float startAngle = isLeft ? 3.14159265f * 0.5f : -3.14159265f * 0.5f;
        float endAngle   = isLeft ? 3.14159265f * 1.5f : 3.14159265f * 0.5f;
        for (int i = 0; i <= segments; ++i) {
            float angle = startAngle + (endAngle - startAngle) * (static_cast<float>(i) / segments);
            sf::Vector2f pt = center + sf::Vector2f(std::cos(angle) * radius, std::sin(angle) * radius);
            va.append(sf::Vertex{ pt, color });
        }
        target.draw(va);
    };

    // Kat outer rim: Left and Right
    sf::Color katBaseColor(45, 45, 58);
    drawSemicircle(drumPos, 64.0f, true,  keyKatLeftDown  ? ctx.config.getKaColour() : katBaseColor);
    drawSemicircle(drumPos, 64.0f, false, keyKatRightDown ? ctx.config.getKaColour() : katBaseColor);

    // Don inner center: Left and Right
    sf::Color donBaseColor(65, 65, 80);
    drawSemicircle(drumPos, 38.0f, true,  keyDonLeftDown  ? ctx.config.getDonColour() : donBaseColor);
    drawSemicircle(drumPos, 38.0f, false, keyDonRightDown ? ctx.config.getDonColour() : donBaseColor);

    // Outlines & central dividing line
    sf::CircleShape outerOutline(64.0f);
    outerOutline.setOrigin({ 64.0f, 64.0f });
    outerOutline.setPosition(drumPos);
    outerOutline.setFillColor(sf::Color::Transparent);
    outerOutline.setOutlineThickness(3.5f);
    outerOutline.setOutlineColor(sf::Color(190, 190, 220));
    target.draw(outerOutline);

    sf::CircleShape innerOutline(38.0f);
    innerOutline.setOrigin({ 38.0f, 38.0f });
    innerOutline.setPosition(drumPos);
    innerOutline.setFillColor(sf::Color::Transparent);
    innerOutline.setOutlineThickness(2.0f);
    innerOutline.setOutlineColor(sf::Color(140, 140, 160));
    target.draw(innerOutline);

    sf::RectangleShape divider({ 2.0f, 128.0f });
    divider.setOrigin({ 1.0f, 64.0f });
    divider.setPosition(drumPos);
    divider.setFillColor(sf::Color(190, 190, 220, 220));
    target.draw(divider);

    // 6. Текстовые эффекты Judgement (GREAT / GOOD / MISS)
    for (const auto& eff : judgementEffects) {
        float progress = eff.lifetime / eff.maxLifetime;
        std::uint8_t alpha = static_cast<std::uint8_t>((1.0f - progress) * 255.0f);
        float jScale = 1.0f + 0.3f * (1.0f - progress);

        sf::Text jText(font, eff.text, 24);
        jText.setFillColor(sf::Color(eff.color.r, eff.color.g, eff.color.b, alpha));
        jText.setStyle(sf::Text::Bold);
        jText.setScale({ jScale, jScale });
        sf::FloatRect bounds = jText.getLocalBounds();
        jText.setOrigin({ bounds.size.x / 2.0f, bounds.size.y / 2.0f });
        jText.setPosition(eff.position);
        target.draw(jText);
    }

    // 6.5. Сториборд поверх геймплея (Overlay: слой 4)
    if (ctx.config.isStoryboardEnabled()) {
        storyboardRenderer.drawOverlay(target, static_cast<int>(currentAudioPos));
    }

    // 7. HUD
    target.draw(progressBarBg);
    target.draw(progressBar);
    target.draw(songTitleText);
    target.draw(scoreText);
    target.draw(comboText);
    target.draw(accText);
    target.draw(ppText);

    // 7.5. Hit Error / UR Bar
    hitErrorBar.draw(target);

    // 8. Пауза
    if (isPaused) {
        target.draw(pauseOverlay);
        target.draw(pauseTitle);
        resumeBtn->draw(target);
        retryBtn->draw(target);
        quitBtn->draw(target);
    }
}
