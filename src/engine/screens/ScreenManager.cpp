#include "ScreenManager.hpp"
#include "../../app/GameContext.hpp"

void ScreenManager::registerScreen(GameState state, std::unique_ptr<IScreen> screen) {
    screens[state] = std::move(screen);
}

void ScreenManager::setInitialScreen(GameState state, GameContext& ctx) {
    auto it = screens.find(state);
    if (it != screens.end()) {
        currentScreen = it->second.get();
        currentState = state;
        currentScreen->onEnter(ctx);
    }
}

void ScreenManager::doChangeScreen(GameState nextState, GameContext& ctx) {
    if (currentScreen) {
        currentScreen->onExit(ctx);
    }

    auto it = screens.find(nextState);
    if (it != screens.end()) {
        currentState = nextState;
        currentScreen = it->second.get();
        currentScreen->onEnter(ctx);
    }
}

void ScreenManager::requestChangeScreen(GameState nextState) {
    if (nextState == currentState) return;
    if (switchTriggered && pendingTargetState == nextState) return;

    pendingTargetState = nextState;
    switchTriggered = true;
}

void ScreenManager::handleEvent(const sf::Event& event, GameContext& ctx) {
    if (transition.isTransitioning()) return; // Блокируем ввод во время перехода

    if (currentScreen) {
        currentScreen->handleEvent(event, ctx);
    }
}

void ScreenManager::update(float dt, GameContext& ctx) {
    if (switchTriggered) {
        switchTriggered = false;
        transition.startTransition([this, &ctx]() {
            doChangeScreen(pendingTargetState, ctx);
        }, 0.20f);
    }

    transition.update(dt);

    if (currentScreen) {
        currentScreen->update(dt, ctx);
    }
}

void ScreenManager::render(sf::RenderTarget& target, GameContext& ctx) {
    if (currentScreen) {
        currentScreen->render(target, ctx);
    }
    transition.draw(target);
}
