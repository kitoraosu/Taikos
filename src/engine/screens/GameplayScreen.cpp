#include "GameplayScreen.hpp"
#include "../../app/GameContext.hpp"
#include "ScreenManager.hpp"
#include "../filesystem/filesystem.hpp"
#include "../animations/easing.h"
#include <cstdint>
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
      songTitleText(font, "", 20),
      pauseTitle(font, "PAUSED", 52)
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

    // Анимация подскока комбо и барабана
    comboScale = 1.35f;
    drumScale = 1.15f;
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

            if (bestDiff <= beatmap.hitWindow300) {
                note.judgement = Judgement::Great;
                score.count300++;
                score.combo++;
                score.totalScore += 300 * std::min(score.combo, 100);
                triggerJudgementEffect(Judgement::Great, static_cast<int>(note.time - currentAudioPos));
            } else if (bestDiff <= beatmap.hitWindow100) {
                note.judgement = Judgement::Good;
                score.count100++;
                score.combo++;
                score.totalScore += 100 * std::min(score.combo, 100);
                triggerJudgementEffect(Judgement::Good, static_cast<int>(note.time - currentAudioPos));
            } else {
                note.judgement = Judgement::Miss;
                score.countMiss++;
                score.combo = 0;
                triggerJudgementEffect(Judgement::Miss, static_cast<int>(note.time - currentAudioPos));
            }

            if (score.combo > score.maxCombo) {
                score.maxCombo = score.combo;
            }
        } else {
            note.hit = true;
            note.judgement = Judgement::Miss;
            score.countMiss++;
            score.combo = 0;
            triggerJudgementEffect(Judgement::Miss, static_cast<int>(note.time - currentAudioPos));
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

        // Custom Keybinds
        if (keyPress->code == ctx.config.getKeyKatLeft()) {
            keyKatLeftDown = true;
            processHit(TaikoColor::Kat, ctx);
        } else if (keyPress->code == ctx.config.getKeyDonLeft()) {
            keyDonLeftDown = true;
            processHit(TaikoColor::Don, ctx);
        } else if (keyPress->code == ctx.config.getKeyDonRight()) {
            keyDonRightDown = true;
            processHit(TaikoColor::Don, ctx);
        } else if (keyPress->code == ctx.config.getKeyKatRight()) {
            keyKatRightDown = true;
            processHit(TaikoColor::Kat, ctx);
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
            currentAudioPos = elapsed - leadInMs;
        } else {
            leadInMs = 0;
            currentAudioPos = 0;
            ctx.audio.playAudio();
            audioStarted = true;
        }
    } else {
        if (!audioStarted) {
            ctx.audio.playAudio();
            audioStarted = true;
        }
        currentAudioPos = ctx.audio.getMusicPos();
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
        } else {
            nextNoteIndex = i;
            break;
        }
    }

    // Затухание анимаций скейла комбо и барабана к 1.0f
    if (comboScale > 1.0f) {
        comboScale = std::max(1.0f, comboScale - dt * 2.5f);
    }
    if (drumScale > 1.0f) {
        drumScale = std::max(1.0f, drumScale - dt * 2.0f);
    }

    // Пульсация барабана в бит
    double beatLength = beatmap.getBeatLengthAt(currentAudioPos, false);
    if (beatLength > 100.0) {
        double beatProgress = std::fmod(std::max(0, currentAudioPos), beatLength) / beatLength;
        float pulse = static_cast<float>(1.0 - beatProgress);
        drumScale = std::max(drumScale, 1.0f + 0.05f * pulse);
    }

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
        videoPlayer.update(currentAudioPos);
    }

    // Проверка окончания карты
    int lastTime = beatmap.getLastObjectTime();
    if (currentAudioPos > lastTime + 1000 || (audioStarted && !ctx.audio.checkMusicIsActive() && currentAudioPos > 1000)) {
        isFinished = true;
        ctx.lastScore = score;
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
        storyboardRenderer.drawUnderlay(target, currentAudioPos);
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

    // 5. Барабан слева с пульсацией
    drumRim.setScale({ drumScale, drumScale });
    drumCenter.setScale({ drumScale, drumScale });
    target.draw(drumRim);

    if (keyKatLeftDown || keyKatRightDown) {
        sf::CircleShape hl(64.0f);
        hl.setOrigin({ 64.0f, 64.0f });
        hl.setScale({ drumScale, drumScale });
        hl.setPosition({ 90.0f, NOTE_Y });
        hl.setFillColor(ctx.config.getKaColour());
        target.draw(hl);
    }

    target.draw(drumCenter);

    if (keyDonLeftDown || keyDonRightDown) {
        sf::CircleShape hd(38.0f);
        hd.setOrigin({ 38.0f, 38.0f });
        hd.setScale({ drumScale, drumScale });
        hd.setPosition({ 90.0f, NOTE_Y });
        hd.setFillColor(ctx.config.getDonColour());
        target.draw(hd);
    }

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
        storyboardRenderer.drawOverlay(target, currentAudioPos);
    }

    // 7. HUD
    target.draw(progressBarBg);
    target.draw(progressBar);
    target.draw(songTitleText);
    target.draw(scoreText);
    target.draw(comboText);
    target.draw(accText);

    // 8. Пауза
    if (isPaused) {
        target.draw(pauseOverlay);
        target.draw(pauseTitle);
        resumeBtn->draw(target);
        retryBtn->draw(target);
        quitBtn->draw(target);
    }
}
