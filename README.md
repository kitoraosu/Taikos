![Status](https://github.com/dimosikrus/Taikos/actions/workflows/multi-os-ci.yml/badge.svg)
# Taikos 2.0.0

A high-performance pure **osu!taiko** rhythm game engine written in C++20 and SFML 3 with BASS audio and JIT storyboard acceleration.

---

## Features

- **Accurate Taiko Gameplay:**
  - Full timing points support: uninherited (BPM changes) and inherited (SV multipliers).
  - Exact osu! hit windows (Great ±35ms, Good ±80ms, Meh ±95ms).
  - Native taiko maps & auto-converts with drum rolls and spinners.
  - Smooth 240 FPS frame cap with letterbox presentation (1280x720 canvas).

- **Modern McOsu / osu! Style Song Selection:**
  - Curved parabolic carousel with smooth inertia lerp scrolling.
  - Mapset grouping: collapse and expand difficulties under each song.
  - Color-coded difficulty badges (Easy, Normal, Hard, Insane, Expert).
  - Selection and scroll memory: automatically re-focuses on the played beatmap on return.

- **Fast Beatmap Database (`songs.db`):**
  - Binary database cache for near-instant game startup.
  - **`UpdateMapsScreen`:** multithreaded scanning screen displaying total progress, counter, and currently processed map.
  - `F5` shortcut for instant rescanning.

- **High-Performance Storyboards (`StoryBoardJIT`):**
  - C++ JIT timeline compiler for `.osb` and `.osu` storyboards.
  - Asynchronous background loading with instant cancel tokens (zero scrolling stutter).
  - Both menu preview and in-game playback support with underlay/overlay layers.

- **Silent Background Video Support:**
  - Background video playback using hardware Windows Media Foundation.
  - Video streams decoded silently so beatmap music remains clean and unhindered.

- **Interactive Settings Menu:**
  - Full custom key binding (Don Left/Right, Kat Left/Right).
  - Note Limiter toggle & slider (1 to 15,000+ / Unlimited).
  - Storyboard and Menu Storyboard toggles.
  - Video playback toggle.
  - Custom note color customization (Don, Kat, Slider, Spinner).
  - Persistent `config.ini` configuration.

---

## Controls

| Key / Action | Function |
|---|---|
| **D, F** (Customizable) | Left Don / Right Don (Red) |
| **S, K** (Customizable) | Left Kat / Right Kat (Blue) |
| **Mouse Wheel / Up / Down** | Smooth carousel scroll in Song Select |
| **Enter / Click** | Expand mapset or launch beatmap |
| **F5** | Open `UpdateMaps` to rescan beatmaps into `songs.db` |
| **Alt + Mouse Scroll** | Adjust music volume (±0.025 step) |
| **Ctrl + Mouse Scroll** | Adjust hitsound volume (±0.025 step) |
| **Esc** | Pause / Unpause / Back / Cancel scanning |
| **R** | Quick restart beatmap during gameplay |
| **Q** | Exit to song selection from gameplay |

---

## Build Instructions

### Prerequisites
- CMake 3.16+
- C++20 compatible compiler (MSVC 2022, GCC 11+, Clang 13+)

### Windows (MSVC)
```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/bin/Release/Taikos.exe
```

---

## Screenshots

### Song Selection
<img width="1280" height="720" alt="Song Selection" src="assets/screenshots/song_select.png" />

### Updating Beatmaps
<img width="1280" height="720" alt="Updating Beatmaps" src="assets/screenshots/updating.png" />

### Settings Menu
<img width="1280" height="720" alt="Settings Menu" src="assets/screenshots/settings.png" />

### Main Menu
<img width="1280" height="720" alt="Main Menu" src="assets/screenshots/menu.png" />
