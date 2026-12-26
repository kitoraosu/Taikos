#include "GameplayScreen.hpp"
#include "../../app/GameContext.hpp"
#include "ScreenManager.hpp"
#include "../filesystem/filesystem.hpp"
#include "../score/ScoreDatabase.hpp"
#include "../skin/SkinManager.hpp"
#include "../animations/easing.h"
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <cmath>

static inline double mapDifficultyRange(double od, double min, double mid, double max) {
    if (od > 5.0)
        return mid + (max - mid) * (od - 5.0) / 5.0;
    if (od < 5.0)
        return mid - (mid - min) * (5.0 - od) / 5.0;
    return mid;
}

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
      modsHudText(font, "", 20),
      songTitleText(font, "", 20),
      pauseTitle(font, "PAUSED", 52),
      hitErrorBar(font, { 640.0f, 675.0f })
{
    // Загрузка текстур нот через SkinManager
    texturesLoaded = hitCircleTex.loadFromFile(SkinManager::resolveTexture("Default", "hitcircle.png").string()) &&
                     hitCircleOverTex.loadFromFile(SkinManager::resolveTexture("Default", "hitcircleover.png").string());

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

    modsHudText.setFillColor(sf::Color(140, 205, 255));
    modsHudText.setStyle(sf::Text::Bold);
    modsHudText.setPosition({ 1140.0f, 125.0f });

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

    // Загрузка текстур нот активного скина
    std::string currentSkin = ctx.config.getCurrentSkin();
    texturesLoaded = hitCircleTex.loadFromFile(SkinManager::resolveTexture(currentSkin, "hitcircle.png").string()) &&
                     hitCircleOverTex.loadFromFile(SkinManager::resolveTexture(currentSkin, "hitcircleover.png").string());

    // Расчет хит-окон с учетом модов (HR / EZ / Precise)
    float od = beatmap.overallDifficulty;
    if (ctx.mods.has(Mod::HardRock)) {
        od = std::min(10.0f, od * 1.4f);
    } else if (ctx.mods.has(Mod::Easy)) {
        od = od * 0.5f;
    }
    if (ctx.mods.has(Mod::Precise)) {
        od = std::min(10.0f, od + 2.0f);
    }
    hitWindow50  = mapDifficultyRange(od, 135.0, 95.0, 70.0);
    hitWindow100 = mapDifficultyRange(od, 120.0, 80.0, 50.0);
    hitWindow300 = mapDifficultyRange(od, 50.0, 35.0, 20.0);

    // Модификаторы скорости скролла (HR / EZ)
    noteSpeedMultiplier = 1.0f;
    if (ctx.mods.has(Mod::HardRock)) noteSpeedMultiplier = 1.4f;
    else if (ctx.mods.has(Mod::Easy)) noteSpeedMultiplier = 0.8f;

    // Скорость воспроизведения
    initialSongSpeed = ctx.mods.getSpeedRate();

    // Модификаторы нот Swap / Random / AllBig / NoFinishers / ConstantSpeed
    if (ctx.mods.has(Mod::Swap)) {
        for (auto& obj : beatmap.hitObjects) {
            obj.color = (obj.color == TaikoColor::Don) ? TaikoColor::Kat : TaikoColor::Don;
        }
    } else if (ctx.mods.has(Mod::Random)) {
        for (auto& obj : beatmap.hitObjects) {
            obj.color = (rand() % 2 == 0) ? TaikoColor::Don : TaikoColor::Kat;
        }
    }

    if (ctx.mods.has(Mod::AllBig)) {
        for (auto& obj : beatmap.hitObjects) {
            obj.isBig = true;
        }
    } else if (ctx.mods.has(Mod::NoFinishers)) {
        for (auto& obj : beatmap.hitObjects) {
            obj.isBig = false;
        }
    }

    if (ctx.mods.has(Mod::ConstantSpeed)) {
        for (auto& obj : beatmap.hitObjects) {
            obj.speed = 1.0;
        }
    }

    // Отображение активных модов в HUD
    if (ctx.mods.getMask() != 0) {
        std::ostringstream ssMods;
        ssMods << "+" << ctx.mods.getModString();
        modsHudText.setString(ssMods.str());
    } else {
        modsHudText.setString("");
    }

    hitErrorBar.setWindows(hitWindow300, hitWindow100, hitWindow50);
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
        ctx.audio.setAudioSpeed(ctx.mods.getSpeedRate());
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
    ctx.audio.setAudioSpeed(1.0f);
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
        if (note.time > currentAudioPos + hitWindow50) {
            break;
        }

        if (diff <= hitWindow50) {
            if (diff < bestDiff) {
                bestDiff = diff;
                bestIndex = static_cast<int>(i);
            }
        }
    }

    if (bestIndex != -1) {
        auto& note = beatmap.hitObjects[bestIndex];

        // Relax mod: any key hits the right note color
        if (ctx.mods.has(Mod::Relax)) {
            keyColor = note.color;
        }

        double scoreMult = ctx.mods.getScoreMultiplier();

        if (note.color == keyColor) {
            note.hit = true;

            sf::Color effCol = (keyColor == TaikoColor::Don) ? ctx.config.getDonColour() : ctx.config.getKaColour();
            float effRad = note.isBig ? 68.0f : 48.0f;
            triggerHitEffect({ TARGET_X, NOTE_Y }, effCol, effRad);

            float hitOffset = static_cast<float>(currentAudioPos - note.time);

            if (bestDiff <= hitWindow300) {
                note.judgement = Judgement::Great;
                score.count300++;
                score.combo++;
                score.totalScore += static_cast<long long>(300 * std::min(score.combo, 100) * scoreMult);
                triggerJudgementEffect(Judgement::Great, static_cast<int>(note.time - currentAudioPos));
                hitErrorBar.addHit(hitOffset, sf::Color(60, 200, 255));
            } else if (bestDiff <= hitWindow100) {
                note.judgement = Judgement::Good;
                score.count100++;
                score.combo++;
                score.totalScore += static_cast<long long>(100 * std::min(score.combo, 100) * scoreMult);
                triggerJudgementEffect(Judgement::Good, static_cast<int>(note.time - currentAudioPos));
                hitErrorBar.addHit(hitOffset, sf::Color(80, 220, 90));

                if (ctx.mods.has(Mod::Perfect)) {
                    isFinished = true; // Perfect fail on Good (100)
                }
            } else {
                note.judgement = Judgement::Miss;
                score.countMiss++;
                score.combo = 0;
                triggerJudgementEffect(Judgement::Miss, static_cast<int>(note.time - currentAudioPos));
                hitErrorBar.addHit(hitOffset, sf::Color(255, 80, 80));

                if (ctx.mods.has(Mod::SuddenDeath) || ctx.mods.has(Mod::Perfect)) {
                    isFinished = true; // SuddenDeath / Perfect fail on Miss
                }
            }

            if (score.combo > score.maxCombo) {
                score.maxCombo = score.combo;
            }

            if (rosuHandle.isValid()) {
                currentPP = rosuHandle.calculatePP(score.maxCombo, score.count300, score.count100, score.countMiss, ctx.mods.getRosuModsMask());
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

            if (ctx.mods.has(Mod::SuddenDeath) || ctx.mods.has(Mod::Perfect)) {
                isFinished = true; // SuddenDeath / Perfect fail on Miss
            }

            if (rosuHandle.isValid()) {
                currentPP = rosuHandle.calculatePP(score.maxCombo, score.count300, score.count100, score.countMiss, ctx.mods.getRosuModsMask());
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

    // Autoplay mod: automatic hits
    if (ctx.mods.has(Mod::Autoplay)) {
        while (nextNoteIndex < beatmap.hitObjects.size()) {
            auto& note = beatmap.hitObjects[nextNoteIndex];
            if (note.hit) {
                nextNoteIndex++;
                continue;
            }
            if (currentAudioPos >= note.time) {
                processHit(note.color, ctx);
            } else {
                break;
            }
        }
    }

    // Пропуск нот (Miss по тайм-ауту)
    for (size_t i = nextNoteIndex; i < beatmap.hitObjects.size(); ++i) {
        auto& note = beatmap.hitObjects[i];
        if (note.hit) continue;

        if (currentAudioPos > note.time + hitWindow50) {
            note.hit = true;
            note.judgement = Judgement::Miss;
            score.countMiss++;
            score.combo = 0;
            triggerJudgementEffect(Judgement::Miss, 0);

            if (ctx.mods.has(Mod::SuddenDeath) || ctx.mods.has(Mod::Perfect)) {
                isFinished = true; // SuddenDeath / Perfect fail on Miss
            }

            if (rosuHandle.isValid()) {
                currentPP = rosuHandle.calculatePP(score.maxCombo, score.count300, score.count100, score.countMiss, ctx.mods.getRosuModsMask());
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
        s.beatmapPath = pathToUtf8(beatmap.filePath);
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
            float bx = TARGET_X + static_cast<float>(t - currentAudioPos) * static_cast<float>(sv * noteSpeedMultiplier);
            if (bx >= TARGET_X - 100.0f && bx <= 1280.0f) {
                barline.setPosition({ bx, TRACK_Y + 4.0f });
                target.draw(barline);
            }
        }
    }

    // Отрисовка мишени
    target.draw(hitTargetOuter);
    target.draw(hitTargetInner);

    // Beat phase for pulse/stutter/blink/wave
    double beatLength = beatmap.getBeatLengthAt(currentAudioPos, false);
    if (beatLength <= 1.0) beatLength = 500.0;
    double beatPhase = fmod(std::max(0.0, currentAudioPos), beatLength) / beatLength;

    // Curved Rail Track rendering (behind notes)
    if (ctx.mods.has(Mod::Zigzag) || ctx.mods.has(Mod::UTurn) || ctx.mods.has(Mod::Spiral) ||
        ctx.mods.has(Mod::Loop) || ctx.mods.has(Mod::Elbow) || ctx.mods.has(Mod::Maze)) {
        const auto& curve = railManager.getActiveCurve(ctx.mods);
        if (!curve.pts.empty()) {
            sf::VertexArray railLine(sf::PrimitiveType::LineStrip);
            for (const auto& pt : curve.pts) {
                railLine.append(sf::Vertex{ { pt.x, pt.y }, sf::Color(80, 95, 130, 160) });
            }
            target.draw(railLine);
        }
    }

    // 3. Ноты (движутся по рельсам к TARGET_X)
    std::vector<int> visibleIndices;
    visibleIndices.reserve(64);
    int maxNotes = (ctx.config.isNoteLimiterEnabled() && ctx.config.getMaxNotesOnScreen() < 15000)
                   ? ctx.config.getMaxNotesOnScreen()
                   : 999999;

    float laneDist = 1280.0f - TARGET_X;

    for (size_t i = nextNoteIndex; i < beatmap.hitObjects.size(); ++i) {
        const auto& note = beatmap.hitObjects[i];
        if (note.hit) continue;

        float speed = static_cast<float>(note.speed) * noteSpeedMultiplier;
        float ahead = static_cast<float>(note.time - currentAudioPos) * speed;
        float u = ahead / laneDist;

        if (u < -0.15f) continue;
        if (u > 1.25f) {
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
        float speed = static_cast<float>(note.speed) * noteSpeedMultiplier;
        float ahead = static_cast<float>(note.time - currentAudioPos) * speed;
        float u = ahead / laneDist;

        bool isKat = (note.color == TaikoColor::Kat);
        sf::Vector2f notePos = railManager.getNotePosition(u, ctx.mods, currentAudioPos, beatPhase, isKat, idx);

        // Visual mods: Hidden / Sudden / Blink
        float alphaMult = 1.0f;
        if (ctx.mods.has(Mod::Hidden)) {
            alphaMult = std::clamp((u - 0.625f) / 0.375f, 0.0f, 1.0f);
        } else if (ctx.mods.has(Mod::Sudden)) {
            alphaMult = std::clamp((0.40f - u) / 0.25f, 0.0f, 1.0f);
        }

        if (ctx.mods.has(Mod::Blink) && beatPhase > 0.5) {
            alphaMult = 0.0f;
        }

        if (alphaMult <= 0.005f) continue;

        // Крупный канонический размер нот!
        float radius = note.isBig ? 68.0f : 48.0f;

        // Цвет ноты: Colorless / Party / Standard
        sf::Color baseNoteColor;
        if (ctx.mods.has(Mod::Colorless)) {
            baseNoteColor = sf::Color(170, 175, 185);
        } else if (ctx.mods.has(Mod::Party)) {
            float hue = fmod(static_cast<float>(currentAudioPos * 0.002 + idx * 0.2), 1.0f);
            float h = hue * 6.0f;
            int hi = static_cast<int>(h);
            float f = h - hi;
            float q = 1.0f - f;
            float r = 0, g = 0, b = 0;
            switch (hi % 6) {
                case 0: r = 1; g = f; b = 0; break;
                case 1: r = q; g = 1; b = 0; break;
                case 2: r = 0; g = 1; b = f; break;
                case 3: r = 0; g = q; b = 1; break;
                case 4: r = f; g = 0; b = 1; break;
                case 5: r = 1; g = 0; b = q; break;
            }
            baseNoteColor = sf::Color(static_cast<uint8_t>(r * 255), static_cast<uint8_t>(g * 255), static_cast<uint8_t>(b * 255));
        } else {
            baseNoteColor = isKat ? ctx.config.getKaColour() : ctx.config.getDonColour();
        }

        sf::Color noteColor(baseNoteColor.r, baseNoteColor.g, baseNoteColor.b, static_cast<uint8_t>(baseNoteColor.a * alphaMult));
        sf::Color overColor(255, 255, 255, static_cast<uint8_t>(255 * alphaMult));

        if (texturesLoaded) {
            sf::Sprite noteSprite(hitCircleTex);
            sf::Vector2u texSize = hitCircleTex.getSize();
            float scale = (radius * 2.0f) / static_cast<float>(texSize.x);
            noteSprite.setScale({ scale, scale });
            noteSprite.setOrigin({ texSize.x / 2.0f, texSize.y / 2.0f });
            noteSprite.setPosition(notePos);
            noteSprite.setColor(noteColor);
            target.draw(noteSprite);

            sf::Sprite overSprite(hitCircleOverTex);
            sf::Vector2u overSize = hitCircleOverTex.getSize();
            float scaleOver = (radius * 2.0f) / static_cast<float>(overSize.x);
            overSprite.setScale({ scaleOver, scaleOver });
            overSprite.setOrigin({ overSize.x / 2.0f, overSize.y / 2.0f });
            overSprite.setPosition(notePos);
            overSprite.setColor(overColor);
            target.draw(overSprite);
        } else {
            sf::CircleShape fallbackCircle(radius);
            fallbackCircle.setOrigin({ radius, radius });
            fallbackCircle.setPosition(notePos);
            fallbackCircle.setFillColor(noteColor);
            fallbackCircle.setOutlineThickness(3.5f);
            fallbackCircle.setOutlineColor(overColor);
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

    // 6.8. Flashlight mod overlay
    if (ctx.mods.has(Mod::Flashlight)) {
        float visRadius = 220.0f;
        sf::Color flDark(5, 5, 8, 252);

        // Top band
        sf::RectangleShape maskTop({ 1280.0f, NOTE_Y - visRadius });
        maskTop.setFillColor(flDark);
        target.draw(maskTop);

        // Bottom band
        sf::RectangleShape maskBottom({ 1280.0f, 720.0f - (NOTE_Y + visRadius) });
        maskBottom.setPosition({ 0.0f, NOTE_Y + visRadius });
        maskBottom.setFillColor(flDark);
        target.draw(maskBottom);

        // Left band (before drum)
        sf::RectangleShape maskLeft({ 0.0f, visRadius * 2.0f });
        if (TARGET_X - visRadius > 0.0f) {
            maskLeft.setSize({ TARGET_X - visRadius, visRadius * 2.0f });
            maskLeft.setPosition({ 0.0f, NOTE_Y - visRadius });
            maskLeft.setFillColor(flDark);
            target.draw(maskLeft);
        }

        // Right band (hiding incoming notes beyond circle)
        float rStart = TARGET_X + visRadius;
        if (rStart < 1280.0f) {
            sf::RectangleShape maskRight({ 1280.0f - rStart, visRadius * 2.0f });
            maskRight.setPosition({ rStart, NOTE_Y - visRadius });
            maskRight.setFillColor(flDark);
            target.draw(maskRight);
        }
    }

    // 7. HUD
    target.draw(progressBarBg);
    target.draw(progressBar);
    target.draw(songTitleText);
    target.draw(scoreText);
    target.draw(comboText);
    target.draw(accText);
    target.draw(ppText);
    target.draw(modsHudText);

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
