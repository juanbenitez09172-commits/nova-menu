#pragma once

// Estado compartido entre la interfaz (ui.cpp) y los hooks (hooks.cpp)
struct State {
    // Jugador
    bool noclip = false;
    bool noDeathEffect = false;

    // Global
    bool speedhack = false;
    float speed = 1.0f;

    // Nivel
    bool hideAttempts = false;
    bool hidePauseMenu = false;

    // Etiquetas
    bool showFps = false;
    bool showCps = false;
    bool showPercent = false;
    bool cheatIndicator = true;

    // Interfaz
    bool lightTheme = false;
    float uiScale = 1.0f;
    float accent[3] = { 0.55f, 0.40f, 0.95f };

    // En memoria (no se guarda)
    bool menuOpen = false;
    bool tainted = false;   // el intento actual uso trampas: no se guarda progreso

    static State& get() {
        static State instance;
        return instance;
    }

    bool cheatsActive() const {
        return noclip || (speedhack && speed != 1.0f);
    }

    void load();
    void save() const;
};

// Cantidad de clicks en el ultimo segundo
int currentCps();
void toggleMenu();
