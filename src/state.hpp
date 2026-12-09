#pragma once

struct State {
    bool noclip = false;
    bool noDeathEffect = false;
    bool speedhack = false;
    float speed = 1.0f;
    bool hideAttempts = false;
    bool showFps = false;
    bool showCps = false;
    bool showPercent = false;
    bool cheatIndicator = true;

    // En memoria (no se guarda)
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

int currentCps();
void toggleMenu();
