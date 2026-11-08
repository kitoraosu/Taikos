#include "ResultScreen.hpp"
#include "../../app/GameContext.hpp"
#include "ScreenManager.hpp"
#include <iomanip>
#include <sstream>

ResultScreen::ResultScreen(const sf::Font& font)
    : font(font),
      titleText(font, "RESULTS", 36),
      mapText(font, "", 22),
      gradeText(font, "SS", 96),
      scoreText(font, "Score: 0", 28),
      accText(font, "Accuracy: 100.00%", 24),
      comboText(font, "Max Combo: 0x", 24),
      countsText(font, "300: 0   100: 0   Miss: 0", 22),
      ppText(font, "0.00 pp", 26)
{
    titleText.setFillColor(sf::Color(255, 200, 100));
    titleText.setStyle(sf::Text::Bold);
    titleText.setPosition({ 60.0f, 40.0f });

    mapText.setFillColor(sf::Color(220, 220, 230));
    mapText.setPosition({ 60.0f, 90.0f });

    gradeText.setStyle(sf::Text::Bold);
    gradeText.setPosition({ 1000.0f, 160.0f });

    scoreText.setFillColor(sf::Color::White);
    scoreText.setPosition({ 60.0f, 180.0f });

    accText.setFillColor(sf::Color(200, 220, 255));
    accText.setPosition({ 60.0f, 230.0f });

    comboText.setFillColor(sf::Color(255, 220, 100));
    comboText.setPosition({ 60.0f, 275.0f });

    countsText.setFillColor(sf::Color(180, 200, 220));
    countsText.setPosition({ 60.0f, 330.0f });

    ppText.setFillColor(sf::Color(255, 215, 60)); // Gold PP
    ppText.setStyle(sf::Text::Bold);
    ppText.setPosition({ 60.0f, 380.0f });

    retryBtn = std::make_unique<Button>(
        sf::Vector2f(440.0f, 620.0f), sf::Vector2f(180.0f, 50.0f),
        "Retry", font, 22, sf::Color(60, 110, 80, 230)
    );

    backBtn = std::make_unique<Button>(
        sf::Vector2f(650.0f, 620.0f), sf::Vector2f(220.0f, 50.0f),
        "Song Selection", font, 22, sf::Color(70, 70, 120, 230)
    );
}

void ResultScreen::onEnter(GameContext& ctx) {
    ctx.window.setTitle("Taikos - Results");
    score = ctx.lastScore;

    if (ctx.selectedBeatmap.has_value()) {
        mapText.setString(ctx.selectedBeatmap->getDisplayTitle());
        if (!ctx.selectedBeatmap->backgroundFilename.empty()) {
            bgRenderer.load(ctx.selectedBeatmap->songDirectory / ctx.selectedBeatmap->backgroundFilename);
        }
    }

    std::string grade = score.getGrade();
    gradeText.setString(grade);

    if (grade == "SS") gradeText.setFillColor(sf::Color(255, 220, 50));
    else if (grade == "S") gradeText.setFillColor(sf::Color(255, 200, 50));
    else if (grade == "A") gradeText.setFillColor(sf::Color(80, 220, 100));
    else if (grade == "B") gradeText.setFillColor(sf::Color(80, 160, 255));
    else if (grade == "C") gradeText.setFillColor(sf::Color(200, 100, 255));
    else gradeText.setFillColor(sf::Color(255, 80, 80));

    std::ostringstream ssScore;
    ssScore << "Score: " << score.totalScore;
    scoreText.setString(ssScore.str());

    std::ostringstream ssAcc;
    ssAcc << "Accuracy: " << std::fixed << std::setprecision(2) << score.getAccuracy() << "%";
    accText.setString(ssAcc.str());

    std::ostringstream ssCombo;
    ssCombo << "Max Combo: " << score.maxCombo << "x";
    comboText.setString(ssCombo.str());

    std::ostringstream ssCounts;
    ssCounts << "GREAT (300): " << score.count300
             << "    GOOD (100): " << score.count100
             << "    MISS (0): " << score.countMiss;
    countsText.setString(ssCounts.str());

    std::ostringstream ssPP;
    ssPP << "Performance: " << std::fixed << std::setprecision(2) << score.pp << " pp";
    if (!ctx.mods.getActiveModsLabel().empty()) {
        ssPP << " (+" << ctx.mods.getActiveModsLabel() << ")";
    }
    ppText.setString(ssPP.str());

    retryBtn->setCallback([&ctx]() {
        ctx.screenManager.requestChangeScreen(GameState::GamePlaying);
    });

    backBtn->setCallback([&ctx]() {
        ctx.screenManager.requestChangeScreen(GameState::MenuSongSelection);
    });
}

void ResultScreen::handleEvent(const sf::Event& event, GameContext& ctx) {
    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>()) {
        sf::Vector2f mPos = ctx.window.mapPixelToCoords(mouseMoved->position);
        retryBtn->updateHover(mPos);
        backBtn->updateHover(mPos);
    }

    if (const auto* mousePress = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mousePress->button == sf::Mouse::Button::Left) {
            sf::Vector2f mPos = ctx.window.mapPixelToCoords(mousePress->position);
            if (retryBtn->handleClick(mPos)) return;
            if (backBtn->handleClick(mPos)) return;
        }
    }

    if (const auto* keyPress = event.getIf<sf::Event::KeyPressed>()) {
        if (keyPress->code == sf::Keyboard::Key::Escape || keyPress->code == sf::Keyboard::Key::Q) {
            ctx.screenManager.requestChangeScreen(GameState::MenuSongSelection);
        } else if (keyPress->code == sf::Keyboard::Key::R) {
            ctx.screenManager.requestChangeScreen(GameState::GamePlaying);
        }
    }
}

void ResultScreen::update(float dt, GameContext& ctx) {
    retryBtn->update(dt);
    backBtn->update(dt);
}

void ResultScreen::render(sf::RenderTarget& target, GameContext& ctx) {
    bgRenderer.draw(target, 0.65f);
    target.draw(titleText);
    target.draw(mapText);
    target.draw(gradeText);
    target.draw(scoreText);
    target.draw(accText);
    target.draw(comboText);
    target.draw(countsText);
    target.draw(ppText);

    retryBtn->draw(target);
    backBtn->draw(target);
}

