#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <cstdio>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>

#include <chrono>
#include <deque>

#include "state.hpp"

using namespace geode::prelude;

namespace {
    using Clock = std::chrono::steady_clock;
    std::deque<Clock::time_point> s_clicks;

    void pruneClicks() {
        auto const limit = Clock::now() - std::chrono::seconds(1);
        while (!s_clicks.empty() && s_clicks.front() < limit) {
            s_clicks.pop_front();
        }
    }
}

int currentCps() {
    pruneClicks();
    return static_cast<int>(s_clicks.size());
}

// Speedhack + marcado del intento
class $modify(NovaScheduler, CCScheduler) {
    void update(float dt) {
        auto& s = State::get();
        if (s.cheatsActive() && PlayLayer::get()) {
            s.tainted = true;
        }
        if (s.speedhack) {
            dt *= s.speed;
        }
        CCScheduler::update(dt);
    }
};

class $modify(NovaPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* hud = nullptr;
        float fps = 60.f;
    };

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        auto* label = CCLabelBMFont::create("", "bigFont.fnt");
        label->setAnchorPoint({0.f, 1.f});
        label->setScale(0.4f);
        label->setOpacity(200);
        label->setPosition(6.f, CCDirector::get()->getWinSize().height - 6.f);
        this->addChild(label, 1000);
        m_fields->hud = label;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto& s = State::get();
        auto* hud = m_fields->hud;
        if (!hud) return;
        if (dt > 0.f) m_fields->fps = m_fields->fps * 0.9f + (1.f / dt) * 0.1f;

        std::string text;
        char buffer[64];
        if (s.cheatIndicator) text += (s.tainted || s.cheatsActive()) ? "TRAMPAS (no se guarda)\n" : "LIMPIO\n";
        if (s.showFps) { std::snprintf(buffer, sizeof(buffer), "FPS: %.0f\n", m_fields->fps); text += buffer; }
        if (s.showCps) { std::snprintf(buffer, sizeof(buffer), "CPS: %d\n", currentCps()); text += buffer; }
        if (s.showPercent) { std::snprintf(buffer, sizeof(buffer), "%.2f%%\n", this->getCurrentPercent()); text += buffer; }
        hud->setString(text.c_str());
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        auto& s = State::get();

        // El "anticheat spike" tiene que seguir su camino normal
        if (s.noclip && object != m_anticheatSpike) {
            s.tainted = true;
            return;
        }

        // Safe mode: el juego no guarda progreso en test mode
        bool const wasTestMode = m_isTestMode;
        if (s.tainted) m_isTestMode = true;
        PlayLayer::destroyPlayer(player, object);
        m_isTestMode = wasTestMode;
    }

    void levelComplete() {
        auto& s = State::get();
        if (s.cheatsActive()) s.tainted = true;

        bool const wasTestMode = m_isTestMode;
        if (s.tainted) m_isTestMode = true;
        PlayLayer::levelComplete();
        m_isTestMode = wasTestMode;
    }

    void resetLevel() {
        PlayLayer::resetLevel();

        auto& s = State::get();
        // En practica se continua desde un checkpoint, asi que la marca se mantiene
        if (!m_isPracticeMode) {
            s.tainted = s.cheatsActive();
        }
        s_clicks.clear();

        if (m_attemptLabel) {
            m_attemptLabel->setVisible(!s.hideAttempts);
        }
    }

    void onQuit() {
        PlayLayer::onQuit();
        State::get().tainted = false;
        s_clicks.clear();
    }
};

// Segunda barrera del safe mode
class $modify(NovaGameLevel, GJGameLevel) {
    void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChkValid) {
        if (State::get().tainted && PlayLayer::get()) return;
        GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChkValid);
    }
};

class $modify(NovaPlayerObject, PlayerObject) {
    void playDeathEffect() {
        if (State::get().noDeathEffect) return;
        PlayerObject::playDeathEffect();
    }
};

class $modify(NovaPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        // Boton para abrir el menu (necesario en celular, donde no hay Tab)
        auto* sprite = ButtonSprite::create("Nova");
        auto* item = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(NovaPauseLayer::onNova));
        auto* menu = CCMenu::create();
        menu->addChild(item);
        auto const size = CCDirector::get()->getWinSize();
        menu->setPosition(size.width - 50.f, 25.f);
        this->addChild(menu, 10);
    }
    void onNova(CCObject*) { toggleMenu(); }
};

class $modify(NovaBaseGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (down) {
            pruneClicks();
            s_clicks.push_back(Clock::now());
        }
    }
};
