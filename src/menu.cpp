#include <Geode/Geode.hpp>
#include <Geode/binding/PlatformToolbox.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/ui/OverlayManager.hpp>

#include "state.hpp"

using namespace geode::prelude;

#define NOVA_BOOLS(X) \
    X(noclip) X(noDeathEffect) X(speedhack) X(hideAttempts) \
    X(showFps) X(showCps) X(showPercent) X(cheatIndicator)

void State::load() {
    auto mod = Mod::get();
    #define NOVA_LOAD(n) n = mod->getSavedValue<bool>(#n, n);
    NOVA_BOOLS(NOVA_LOAD)
    #undef NOVA_LOAD
    speed = mod->getSavedValue<float>("speed", speed);
}

void State::save() const {
    auto mod = Mod::get();
    #define NOVA_SAVE(n) mod->setSavedValue<bool>(#n, n);
    NOVA_BOOLS(NOVA_SAVE)
    #undef NOVA_SAVE
    mod->setSavedValue<float>("speed", speed);
}

namespace {
    struct Row { char const* title; bool* value; };

    class NovaMenu : public CCLayerColor {
    protected:
        std::vector<bool*> m_values;
        CCLabelBMFont* m_speedLabel = nullptr;

        bool init() {
            if (!CCLayerColor::initWithColor({0, 0, 0, 150})) return false;
            this->setTouchEnabled(true);
            this->setKeypadEnabled(true);

            auto& s = State::get();
            auto const win = CCDirector::get()->getWinSize();

            auto* panel = CCScale9Sprite::create("GJ_square01.png");
            panel->setContentSize({340.f, 270.f});
            panel->setPosition(win / 2);
            this->addChild(panel);

            auto* title = CCLabelBMFont::create("Nova Menu", "goldFont.fnt");
            title->setScale(0.8f);
            title->setPosition(win.width / 2, win.height / 2 + 115.f);
            this->addChild(title);

            auto* menu = CCMenu::create();
            menu->setPosition(0.f, 0.f);
            menu->setTouchPriority(-501);
            this->addChild(menu);

            Row const rows[] = {
                {"Noclip", &s.noclip},
                {"Sin efecto de muerte", &s.noDeathEffect},
                {"Speedhack", &s.speedhack},
                {"Ocultar intentos", &s.hideAttempts},
                {"Mostrar FPS", &s.showFps},
                {"Mostrar CPS", &s.showCps},
                {"Mostrar porcentaje", &s.showPercent},
                {"Indicador de trampas", &s.cheatIndicator},
            };

            float y = win.height / 2 + 85.f;
            int tag = 0;
            for (auto const& row : rows) {
                auto* label = CCLabelBMFont::create(row.title, "bigFont.fnt");
                label->setScale(0.5f);
                label->setAnchorPoint({0.f, 0.5f});
                label->setPosition(win.width / 2 - 150.f, y);
                this->addChild(label);

                auto* toggler = CCMenuItemToggler::createWithStandardSprites(
                    this, menu_selector(NovaMenu::onToggle), 0.6f);
                toggler->setPosition(win.width / 2 + 135.f, y);
                toggler->toggle(*row.value);
                toggler->setTag(tag++);
                menu->addChild(toggler);
                m_values.push_back(row.value);
                y -= 24.f;
            }

            // Velocidad del speedhack
            m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
            m_speedLabel->setScale(0.5f);
            m_speedLabel->setPosition(win.width / 2, y - 6.f);
            this->addChild(m_speedLabel);
            this->refreshSpeed();

            auto* minus = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("-"), this, menu_selector(NovaMenu::onSpeedDown));
            minus->setPosition(win.width / 2 - 90.f, y - 6.f);
            menu->addChild(minus);
            auto* plus = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("+"), this, menu_selector(NovaMenu::onSpeedUp));
            plus->setPosition(win.width / 2 + 90.f, y - 6.f);
            menu->addChild(plus);

            auto* close = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Cerrar"), this, menu_selector(NovaMenu::onClose));
            close->setPosition(win.width / 2, win.height / 2 - 118.f);
            menu->addChild(close);

            return true;
        }

        void refreshSpeed() {
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "Velocidad: %.1fx", State::get().speed);
            m_speedLabel->setString(buffer);
        }

        void changeSpeed(float delta) {
            auto& s = State::get();
            s.speed = std::clamp(std::round((s.speed + delta) * 10.f) / 10.f, 0.1f, 5.0f);
            s.save();
            this->refreshSpeed();
        }

        void onSpeedDown(CCObject*) { this->changeSpeed(-0.1f); }
        void onSpeedUp(CCObject*) { this->changeSpeed(0.1f); }

        void onToggle(CCObject* sender) {
            auto const tag = static_cast<CCNode*>(sender)->getTag();
            if (tag >= 0 && tag < static_cast<int>(m_values.size())) {
                *m_values[tag] = !*m_values[tag];
                State::get().save();
            }
        }

        void onClose(CCObject*) { toggleMenu(); }

        // Se queda con los toques para que no lleguen al juego
        void registerWithTouchDispatcher() override {
            CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);
        }
        bool ccTouchBegan(CCTouch*, CCEvent*) override { return true; }
        void keyBackClicked() override { toggleMenu(); }

    public:
        static NovaMenu* create() {
            auto* ret = new NovaMenu();
            if (ret->init()) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }
    };

    NovaMenu* s_menu = nullptr;
}

void toggleMenu() {
    if (s_menu) {
        s_menu->removeFromParent();
        s_menu = nullptr;
        State::get().save();
        return;
    }
    s_menu = NovaMenu::create();
    if (!s_menu) return;
    OverlayManager::get()->addChild(s_menu, 1000);
#ifdef GEODE_IS_DESKTOP
    PlatformToolbox::showCursor();
#endif
}

$on_mod(Loaded) {
    State::get().load();
}

$on_game(Loaded) {
    listenForKeybindSettingPresses("toggle-menu",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) toggleMenu();
        });
}
