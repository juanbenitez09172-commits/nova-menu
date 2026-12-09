# Nova Menu

Mod menu para Geode (Geometry Dash 2.2091, Geode 6.0.0) con ventanas flotantes e
interruptores, inspirado en el estilo de GDH. Codigo propio, no usa codigo de GDH.

**Estado: todavia no fue compilado contra el SDK real ni probado en el juego.**

## Funciones

| Ventana | Opciones |
| --- | --- |
| Jugador | Noclip, sin efecto de muerte |
| Nivel | Ocultar intentos, ocultar menu de pausa |
| Global | Speedhack (0.1x a 5x) |
| Etiquetas | FPS, CPS, porcentaje, indicador de trampas |
| Nova Menu | Buscador, tema claro/oscuro, color, escala |

- Abrir/cerrar: **Tab** (se cambia en los ajustes del mod). En Android, boton **N**.
- **Safe mode automatico:** si en un intento usas noclip o speedhack, se juega como
  test mode para no guardar progreso. No se puede desactivar.
- El menu de pausa oculto se cierra con la tecla de reanudar de siempre (en celular
  no conviene activarlo, porque no ves los botones).

## Compilar sin instalar nada (GitHub Actions)

1. Cambia `id` y `developer` en `mod.json`.
2. Crea un repositorio en GitHub y subi **todo** el contenido, incluida la carpeta
   `.github` (esta oculta en algunos exploradores).
3. En la pestana **Actions**, espera a que termine "Build Geode Mod".
4. Descarga el artefacto **Build Output**, descomprimilo y copia el `.geode` a
   `Geometry Dash/geode/mods/`.

## Compilar en tu PC

Necesitas Visual Studio (C++), CMake y Geode CLI 4.0.0 o mas nuevo.

    geode sdk install
    geode sdk install-binaries
    geode build

## Antes de confiar en el safe mode

Hace una copia de tu partida y proba en un nivel creado por vos: activa noclip,
completa el nivel y confirma que el progreso no se guarda.

## Si falla la compilacion

- Error en `hooks.cpp`: alguna firma o miembro (`m_anticheatSpike`, `m_isTestMode`,
  `savePercentage`) no coincide con los bindings de 2.2091.
- Error dentro de `imgui-cocos`: la libreria puede no estar adaptada todavia a
  Geode 6.
- Error en `listenForKeybindSettingPresses` o `PlatformToolbox`: cambio la API.

Copia el primer error completo del log para corregirlo.
