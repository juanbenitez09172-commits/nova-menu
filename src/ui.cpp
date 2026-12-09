#include <Geode/Geode.hpp>
#include <Geode/binding/PlatformToolbox.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/utils/string.hpp>
#include <imgui-cocos.hpp>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>

#include "state.hpp"

using namespace geode::prelude;

// ---------------------------------------------------------------- Guardado

#define NOVA_FIELDS(X)  \
    X(noclip)           \
    X(noDeathEffect)    \
    X(speedhack)        \
    X(speed)            \
    X(hideAttempts)     \
    X(hidePauseMenu)    \
    X(showFps)          \
    X(showCps)          \
    X(showPercent)      \
    X(cheatIndicator)   \
    X(lightTheme)       \
    X(uiScale)

void State::load() {
    auto mod = Mod::get();
    #define NOVA_LOAD(name) name = mod->getSavedValue<decltype(name)>(#name, name);
    NOVA_FIELDS(NOVA_LOAD)
    #undef NOVA_LOAD
    accent[0] = mod->getSavedValue<float>("accent-r", accent[0]);
    accent[1] = mod->getSavedValue<float>("accent-g", accent[1]);
    accent[2] = mod->getSavedValue<float>("accent-b", accent[2]);
}

void State::save() const {
    auto mod = Mod::get();
    #define NOVA_SAVE(name) mod->setSavedValue<decltype(name)>(#name, name);
    NOVA_FIELDS(NOVA_SAVE)
    #undef NOVA_SAVE
    mod->setSavedValue<float>("accent-r", accent[0]);
    mod->setSavedValue<float>("accent-g", accent[1]);
    mod->setSavedValue<float>("accent-b", accent[2]);
}

// ---------------------------------------------------------------- Menu

namespace {
    bool s_styleDirty = true;
    float s_scale = 1.0f;
    float s_lastHeight = 0.0f;
    float s_fade = 0.0f;
    ImGuiTextFilter s_search;

    ImVec4 accentColor(float alpha = 1.0f) {
        auto const& s = State::get();
        return ImVec4(s.accent[0], s.accent[1], s.accent[2], alpha);
    }

    void applyStyle() {
        auto& s = State::get();
        float const height = ImGui::GetIO().DisplaySize.y;
        s_scale = std::max(0.5f, height / 720.0f) * s.uiScale;
        s_lastHeight = height;

        ImGuiStyle style;
        if (s.lightTheme) ImGui::StyleColorsLight(&style);
        else ImGui::StyleColorsDark(&style);

        style.WindowRounding = 10.0f;
        style.FrameRounding = 6.0f;
        style.GrabRounding = 6.0f;
        style.PopupRounding = 8.0f;
        style.ScrollbarRounding = 8.0f;
        style.WindowBorderSize = 0.0f;
        style.WindowPadding = ImVec2(10.0f, 10.0f);
        style.FramePadding = ImVec2(8.0f, 4.0f);
        style.ItemSpacing = ImVec2(8.0f, 8.0f);
        style.WindowTitleAlign = ImVec2(0.5f, 0.5f);

        auto* c = style.Colors;
        c[ImGuiCol_WindowBg] = s.lightTheme
            ? ImVec4(0.97f, 0.96f, 0.99f, 0.97f)
            : ImVec4(0.08f, 0.07f, 0.10f, 0.96f);
        c[ImGuiCol_TitleBg] = accentColor(0.85f);
        c[ImGuiCol_TitleBgActive] = accentColor(1.0f);
        c[ImGuiCol_TitleBgCollapsed] = accentColor(0.65f);
        c[ImGuiCol_FrameBg] = accentColor(0.16f);
        c[ImGuiCol_FrameBgHovered] = accentColor(0.26f);
        c[ImGuiCol_FrameBgActive] = accentColor(0.36f);
        c[ImGuiCol_Button] = accentColor(0.35f);
        c[ImGuiCol_ButtonHovered] = accentColor(0.55f);
        c[ImGuiCol_ButtonActive] = accentColor(0.75f);
        c[ImGuiCol_SliderGrab] = accentColor(0.80f);
        c[ImGuiCol_SliderGrabActive] = accentColor(1.0f);
        c[ImGuiCol_ResizeGrip] = accentColor(0.20f);
        c[ImGuiCol_ResizeGripHovered] = accentColor(0.60f);
        c[ImGuiCol_ResizeGripActive] = accentColor(0.90f);

        style.ScaleAllSizes(s_scale);
        style.FontSizeBase = 17.0f;
        style.FontScaleMain = s_scale;
        ImGui::GetStyle() = style;
        s_styleDirty = false;
    }

    // Interruptor estilo Material con animacion y brillo
    bool switchWidget(char const* label, bool* value) {
        if (!s_search.PassFilter(label)) return false;

        float const h = ImGui::GetFrameHeight() * 0.80f;
        float const w = h * 1.85f;
        float const rowWidth = ImGui::GetContentRegionAvail().x;
        ImVec2 const pos = ImGui::GetCursorScreenPos();

        ImGui::PushID(label);
        bool const clicked = ImGui::InvisibleButton("##switch", ImVec2(rowWidth, h));
        if (clicked) *value = !*value;
        bool const hovered = ImGui::IsItemHovered();

        // Animacion guardada por widget
        ImGuiStorage* storage = ImGui::GetStateStorage();
        ImGuiID const id = ImGui::GetID("##anim");
        float t = storage->GetFloat(id, *value ? 1.0f : 0.0f);
        float const step = ImGui::GetIO().DeltaTime * 9.0f;
        t = *value ? std::min(1.0f, t + step) : std::max(0.0f, t - step);
        storage->SetFloat(id, t);
        ImGui::PopID();

        ImDrawList* draw = ImGui::GetWindowDrawList();
        ImVec2 const track(pos.x + rowWidth - w, pos.y);
        ImVec4 const off(0.45f, 0.43f, 0.50f, 0.55f);
        ImVec4 const on = accentColor(0.90f);
        ImVec4 const mix(
            off.x + (on.x - off.x) * t,
            off.y + (on.y - off.y) * t,
            off.z + (on.z - off.z) * t,
            off.w + (on.w - off.w) * t
        );
        draw->AddRectFilled(track, ImVec2(track.x + w, track.y + h),
                            ImGui::GetColorU32(mix), h * 0.5f);

        ImVec2 const knob(track.x + h * 0.5f + (w - h) * t, track.y + h * 0.5f);
        if (hovered || t > 0.0f) {
            float const glow = hovered ? 0.30f : 0.18f * t;
            draw->AddCircleFilled(knob, h * 0.68f, ImGui::GetColorU32(accentColor(glow)));
        }
        draw->AddCircleFilled(knob, h * 0.38f, IM_COL32(255, 255, 255, 255));

        float const textY = pos.y + (h - ImGui::GetFontSize()) * 0.5f;
        draw->AddText(ImVec2(pos.x, textY), ImGui::GetColorU32(ImGuiCol_Text), label);

        return clicked;
    }

    bool beginColumn(char const* title, float x, float y, float width) {
        ImGui::SetNextWindowPos(ImVec2(x * s_scale, y * s_scale), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSizeConstraints(
            ImVec2(width * s_scale, 0.0f),
            ImVec2(width * s_scale, ImGui::GetIO().DisplaySize.y * 0.9f)
        );
        return ImGui::Begin(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    }

    void drawWindows() {
        auto& s = State::get();
        bool changed = false;

        if (beginColumn("Jugador", 20, 20, 240)) {
            changed |= switchWidget("Noclip", &s.noclip);
            changed |= switchWidget("Sin efecto de muerte", &s.noDeathEffect);
        }
        ImGui::End();

        if (beginColumn("Nivel", 275, 20, 240)) {
            changed |= switchWidget("Ocultar intentos", &s.hideAttempts);
            changed |= switchWidget("Ocultar menú de pausa", &s.hidePauseMenu);
        }
        ImGui::End();

        if (beginColumn("Global", 530, 20, 240)) {
            changed |= switchWidget("Speedhack", &s.speedhack);
            if (s_search.PassFilter("Speedhack")) {
                ImGui::SetNextItemWidth(-1.0f);
                changed |= ImGui::SliderFloat("##speed", &s.speed, 0.1f, 5.0f, "%.2fx",
                                              ImGuiSliderFlags_AlwaysClamp);
                if (ImGui::Button("Restablecer a 1x", ImVec2(-1.0f, 0.0f))) {
                    s.speed = 1.0f;
                    changed = true;
                }
            }
        }
        ImGui::End();

        if (beginColumn("Etiquetas", 785, 20, 240)) {
            changed |= switchWidget("FPS", &s.showFps);
            changed |= switchWidget("CPS", &s.showCps);
            changed |= switchWidget("Porcentaje", &s.showPercent);
            changed |= switchWidget("Indicador de trampas", &s.cheatIndicator);
        }
        ImGui::End();

        if (beginColumn("Nova Menu", 20, 210, 240)) {
            ImGui::TextUnformatted("Buscar");
            s_search.Draw("##search", -1.0f);

            ImGui::Separator();
            if (switchWidget("Tema claro", &s.lightTheme)) {
                changed = true;
                s_styleDirty = true;
            }

            ImGui::TextUnformatted("Color");
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::ColorEdit3("##accent", s.accent, ImGuiColorEditFlags_NoInputs)) {
                changed = true;
                s_styleDirty = true;
            }

            ImGui::TextUnformatted("Escala");
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::SliderFloat("##scale", &s.uiScale, 0.7f, 1.6f, "%.2f",
                               ImGuiSliderFlags_AlwaysClamp);
            // Se aplica al soltar para que el control no se mueva mientras se arrastra
            if (ImGui::IsItemDeactivatedAfterEdit()) {
                changed = true;
                s_styleDirty = true;
            }

            ImGui::Separator();
            ImGui::TextDisabled("Safe mode: siempre activo");
            if (ImGui::Button("Cerrar", ImVec2(-1.0f, 0.0f))) {
                toggleMenu();
            }
        }
        ImGui::End();

        if (changed) s.save();
    }

    void drawLabels() {
        auto& s = State::get();
        ImDrawList* draw = ImGui::GetBackgroundDrawList();
        auto* play = PlayLayer::get();

        float const lineHeight = ImGui::GetFontSize() + 2.0f * s_scale;
        ImVec2 pos(8.0f * s_scale, 8.0f * s_scale);

        auto line = [&](char const* text, ImU32 color) {
            draw->AddText(ImVec2(pos.x + 1.0f, pos.y + 1.0f), IM_COL32(0, 0, 0, 200), text);
            draw->AddText(pos, color, text);
            pos.y += lineHeight;
        };
        ImU32 const white = IM_COL32(255, 255, 255, 230);
        char buffer[64];

        if (s.cheatIndicator && play) {
            bool const cheated = s.tainted || s.cheatsActive();
            line(cheated ? "TRAMPAS (no se guarda)" : "LIMPIO",
                 cheated ? IM_COL32(255, 80, 80, 255) : IM_COL32(90, 230, 120, 255));
        }
        if (s.showFps) {
            std::snprintf(buffer, sizeof(buffer), "FPS: %.0f", ImGui::GetIO().Framerate);
            line(buffer, white);
        }
        if (s.showCps && play) {
            std::snprintf(buffer, sizeof(buffer), "CPS: %d", currentCps());
            line(buffer, white);
        }
        if (s.showPercent && play) {
            std::snprintf(buffer, sizeof(buffer), "%.2f%%", play->getCurrentPercent());
            line(buffer, white);
        }
    }

#ifdef GEODE_IS_MOBILE
    // En el celular no hay Tab: boton flotante que se puede arrastrar
    void drawMobileButton() {
        ImGui::SetNextWindowPos(ImVec2(10.0f * s_scale, 300.0f * s_scale), ImGuiCond_FirstUseEver);
        ImGui::Begin("##nova-button", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoBackground);

        static bool dragged = false;
        bool const released = ImGui::Button("N", ImVec2(44.0f * s_scale, 44.0f * s_scale));
        if (ImGui::IsItemActivated()) dragged = false;
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            ImVec2 const delta = ImGui::GetIO().MouseDelta;
            ImVec2 const p = ImGui::GetWindowPos();
            ImGui::SetWindowPos(ImVec2(p.x + delta.x, p.y + delta.y));
            dragged = true;
        }
        if (released && !dragged) toggleMenu();
        ImGui::End();
    }
#endif

    void drawFrame() {
        auto& s = State::get();
        if (s_styleDirty || s_lastHeight != ImGui::GetIO().DisplaySize.y) {
            applyStyle();
        }

        drawLabels();
#ifdef GEODE_IS_MOBILE
        drawMobileButton();
#endif

        if (!s.menuOpen) {
            s_fade = 0.0f;
            return;
        }

#ifdef GEODE_IS_DESKTOP
        PlatformToolbox::showCursor();
#endif
        s_fade = std::min(1.0f, s_fade + ImGui::GetIO().DeltaTime * 7.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, s_fade);
        drawWindows();
        ImGui::PopStyleVar();
    }

    void setupImGui() {
        ImGuiIO& io = ImGui::GetIO();

        // Posiciones de las ventanas guardadas entre sesiones
        static std::string iniPath;
        iniPath = utils::string::pathToString(Mod::get()->getSaveDir() / "imgui.ini");
        io.IniFilename = iniPath.c_str();

        auto const fontPath = Mod::get()->getResourcesDir() / "Roboto-Medium.ttf";
        std::error_code error;
        if (std::filesystem::exists(fontPath, error)) {
            auto const path = utils::string::pathToString(fontPath);
            io.FontDefault = io.Fonts->AddFontFromFileTTF(path.c_str(), 17.0f);
        }
        s_styleDirty = true;
    }
}

void toggleMenu() {
    auto& s = State::get();
    s.menuOpen = !s.menuOpen;

    if (!s.menuOpen) {
        s.save();
#ifdef GEODE_IS_DESKTOP
        // Volver a ocultar el cursor si se esta jugando
        auto* play = PlayLayer::get();
        if (play && !play->m_isPaused &&
            !GameManager::sharedState()->getGameVariable("0024")) {
            PlatformToolbox::hideCursor();
        }
#endif
    }
}

$on_mod(Loaded) {
    State::get().load();
    ImGuiCocos::get().setup(setupImGui).draw(drawFrame);
}

$on_game(Loaded) {
    listenForKeybindSettingPresses("toggle-menu",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) toggleMenu();
        });
}
