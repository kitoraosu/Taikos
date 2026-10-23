#include "MenuIntroScreen.hpp"
#include "../../app/GameContext.hpp"
#include "ScreenManager.hpp"

MenuIntroScreen::MenuIntroScreen(const sf::Font& font)
    : titleText(font, "TAIKOS", 64), subText(font, "A pure osu!taiko engine", 20)
{
    titleText.setFillColor(sf::Color(255, 100, 100));
    titleText.setStyle(sf::Text::Bold);
    sf::FloatRect tb = titleText.getLocalBounds();
    titleText.setPosition({ (1280.0f - tb.size.x) / 2.0f - tb.position.x, 160.0f });

    subText.setFillColor(sf::Color(200, 200, 220, 200));
    sf::FloatRect sb = subText.getLocalBounds();
    subText.setPosition({ (1280.0f - sb.size.x) / 2.0f - sb.position.x, 240.0f });

    // Кнопки
    buttons.push_back(std::make_unique<Button>(
        sf::Vector2f(490.0f, 310.0f), sf::Vector2f(300.0f, 52.0f),
        "Play", font, 24, sf::Color(70, 70, 120, 220),
        []{}
    ));

    buttons.push_back(std::make_unique<Button>(
        sf::Vector2f(490.0f, 380.0f), sf::Vector2f(300.0f, 52.0f),
        "Settings", font, 24, sf::Color(60, 100, 120, 220),
        []{}
    ));

    buttons.push_back(std::make_unique<Button>(
        sf::Vector2f(490.0f, 450.0f), sf::Vector2f(300.0f, 52.0f),
        "Exit", font, 24, sf::Color(90, 50, 60, 220),
        []{}
    ));
}

void MenuIntroScreen::onEnter(GameContext& ctx) {
    ctx.window.setTitle("Taikos - Main Menu");
    if (ctx.audio.checkMusicIsActive()) {
        ctx.audio.stopAudio();
    }

    if (ctx.selectedBeatmap && !ctx.selectedBeatmap->backgroundFilename.empty()) {
        bgRenderer.load(ctx.selectedBeatmap->songDirectory / ctx.selectedBeatmap->backgroundFilename);
    }

    buttons[0]->setCallback([&ctx]() {
        ctx.screenManager.requestChangeScreen(GameState::MenuSongSelection);
    });

    buttons[1]->setCallback([&ctx]() {
        ctx.screenManager.requestChangeScreen(GameState::SettingsMain);
    });

    buttons[2]->setCallback([&ctx]() {
        ctx.window.close();
    });
}

void MenuIntroScreen::handleEvent(const sf::Event& event, GameContext& ctx) {
    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>()) {
        sf::Vector2f mousePos = ctx.window.mapPixelToCoords(mouseMoved->position);
        for (auto& btn : buttons) {
            btn->updateHover(mousePos);
        }
    }

    if (const auto* mousePress = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mousePress->button == sf::Mouse::Button::Left) {
            sf::Vector2f mousePos = ctx.window.mapPixelToCoords(mousePress->position);
            for (auto& btn : buttons) {
                if (btn->handleClick(mousePos)) break;
            }
        }
    }

    if (const auto* keyPress = event.getIf<sf::Event::KeyPressed>()) {
        if (keyPress->code == sf::Keyboard::Key::Escape) {
            ctx.window.close();
        } else if (keyPress->code == sf::Keyboard::Key::Enter || keyPress->code == sf::Keyboard::Key::Space) {
            ctx.screenManager.requestChangeScreen(GameState::MenuSongSelection);
        }
    }
}

void MenuIntroScreen::update(float dt, GameContext& ctx) {
    for (auto& btn : buttons) {
        btn->update(dt);
    }
}

void MenuIntroScreen::render(sf::RenderTarget& target, GameContext& ctx) {
    bgRenderer.draw(target, 0.45f);
    target.draw(titleText);
    target.draw(subText);
    for (const auto& btn : buttons) {
        btn->draw(target);
    }
}

