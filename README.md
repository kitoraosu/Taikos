# Taikos 2.0.0

A high-performance pure **osu!taiko** rhythm game engine written in C++20 and SFML 3 with BASS audio, rosu-pp performance calculation, and JIT storyboard acceleration.

---

## Features

- **Accurate Taiko Gameplay & Audio Clock:**
  - **osu!-Style Audio Engine Interpolation:** Smooth continuous sub-frame note movement using high-precision audio clock with drift compensation; notes never jitter or jump backwards during rate slowdowns or seek.
  - Exact osu! hit windows (Great +/- 35ms, Good +/- 80ms, Meh +/- 95ms).
  - Native taiko maps & auto-converts with drum rolls and spinners.
  - Smooth 240 FPS frame cap with letterbox presentation (1280x720 canvas).
  - **4-Sector Drum:** Separated Kat Left, Don Left, Don Right, and Kat Right visual sectors.
  - **Hit Error Bar (UR Bar):** Instant tick spawn, smooth 1.2s fadeout, and live Unstable Rate calculation.
  - **Live PP Display:** Powered by native Rust `rosu-pp` integration.

- **Modern McOsu / osu! Style Song Selection:**
  - Curved parabolic carousel with smooth inertia lerp scrolling.
  - Mapset grouping: collapse and expand difficulties under each song.
  - Prominent mapset cards with album background art thumbnails.
  - Color-coded difficulty badges with live Star Rating display.
  - Left panel with Beatmap Info and **Local Records** tabs.
  - Selection and scroll memory: automatically re-focuses on the played beatmap on return.

- **Local Score Database (`scores.db`):**
  - Binary database storing score, max combo, 300s, 100s, misses, and PP.
  - Direct score inspection from Song Select with interactive result screen view.

- **Fast Beatmap Database (`songs.db`):**
  - Binary database cache for near-instant game startup.
  - **`UpdateMapsScreen`:** Multithreaded scanning screen with background star rating calculation.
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
  - **RGB Color Picker:** Interactive color palette picker for Don and Kat notes.
  - Persistent `config.ini` configuration.

---

## Controls

| Key / Action | Function |
|---|---|
| **D, K** (Customizable) | Left Don / Right Don (Red) |
| **S, L** (Customizable) | Left Kat / Right Kat (Blue) |
| **Mouse Wheel / Up / Down** | Smooth carousel scroll in Song Select |
| **Right / Left** | Expand / Collapse selected mapset |
| **Enter / Click** | Expand mapset or launch beatmap |
| **F5** | Open `UpdateMaps` to rescan beatmaps into `songs.db` |
| **Alt + Mouse Scroll** | Adjust music volume (+/- 0.025 step) |
| **Ctrl + Mouse Scroll** | Adjust hitsound volume (+/- 0.025 step) |
| **Esc** | Pause / Unpause / Back / Cancel scanning |
| **R** | Quick restart beatmap during gameplay |
| **Q** | Exit to song selection from gameplay |

---

## Build Instructions

### Prerequisites
- CMake 3.16+
- C++20 compatible compiler (MSVC 2022, GCC 11+, Clang 13+)
- Rust toolchain (for building `rosu-pp-ffi`)
- Git submodules checked out (`git submodule update --init --recursive`)

### 1. Build the Rust library (`rosu-pp-ffi`)

`rosu-pp-ffi` is a Rust `staticlib` that has to exist before CMake is configured.
Without it the configure step stops with an explicit error instead of failing later during the link step.

```bash
# Windows (MSVC)
rustup target add x86_64-pc-windows-msvc
cargo build --release --target x86_64-pc-windows-msvc --manifest-path thirdparty/rosu-pp-ffi/Cargo.toml

# Linux (GNU toolchain, same C library as the C++ build)
rustup target add x86_64-unknown-linux-gnu
cargo build --release --target x86_64-unknown-linux-gnu --manifest-path thirdparty/rosu-pp-ffi/Cargo.toml

# macOS (universal static library: both slices merged with lipo)
rustup target add x86_64-apple-darwin aarch64-apple-darwin
cargo build --release --target x86_64-apple-darwin --manifest-path thirdparty/rosu-pp-ffi/Cargo.toml
cargo build --release --target aarch64-apple-darwin --manifest-path thirdparty/rosu-pp-ffi/Cargo.toml
mkdir -p thirdparty/rosu-pp-ffi/target/universal
lipo -create -output thirdparty/rosu-pp-ffi/target/universal/librosu_pp_ffi.a thirdparty/rosu-pp-ffi/target/x86_64-apple-darwin/release/librosu_pp_ffi.a thirdparty/rosu-pp-ffi/target/aarch64-apple-darwin/release/librosu_pp_ffi.a
```

> The Linux build uses the GNU Rust target on purpose: a `x86_64-unknown-linux-musl`
> static library bundles the musl C runtime and cannot be linked into a glibc
> program without mixing two C libraries.

### 2. Configure and build

```bash
# Windows (MSVC, multi-config generator)
cmake -B build -S . -A x64
cmake --build build --config Release
./build/bin/Release/Taikos.exe

# Linux (GCC / Clang)
cmake -B build-linux -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux --config Release
./build-linux/bin/Taikos

# macOS (universal binary)
cmake -B build-macos -S . -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=\"x86_64;arm64\" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build-macos --config Release
./build-macos/bin/Taikos
```

### 3. Validate and package

The build stages the complete runtime layout next to the executable
(`build/bin/<Config>` for multi-config generators, `build/bin` for single-config
generators): the whole `assets/` directory including `arial.ttf`, `Skins/`, the
BASS runtime library and, on Windows, the Visual C++ runtime from `windows64req/`.
The directory that holds the layout is written to `<build>/stage-dir.txt`.

```bash
ctest --test-dir build --build-config Release --output-on-failure
python3 scripts/package_artifact.py --stage-dir-file build/stage-dir.txt --output Taikos-Windows.zip --format zip
```

### CMake options

| Option | Default | Description |
|--------|---------|-------------|
| `TAIKOS_STAGE_SKINS` | `ON` | Copy `Skins/` next to the executable |
| `TAIKOS_STAGE_SONGS` | `OFF` | Copy `Songs/` next to the executable (user beatmap data, can be large) |
| `ROSU_PP_LIB` | auto detected | Path to the `rosu-pp-ffi` static library |

`Songs/` and `Skins/` hold local user data: both are ignored by git and are not
part of the repository, so a CI artifact contains the executable, `assets/` and
the default skin. The game creates `Songs/` next to the executable when it is
missing.

### Continuous integration

`.github/workflows/multi-os-ci.yml` builds and packages the project on
`windows-latest`, `ubuntu-latest` and `macos-latest`. Every matrix entry builds
its own Rust static library, configures CMake with the matching architecture,
validates the staged runtime layout and uploads the archive. The release upload
only runs for tags.

---

## Screenshots

### Song Selection
<img width="1280" height="720" alt="Song Selection" src="assets/screenshots/song_select.png" />

### Settings Menu
<img width="1280" height="720" alt="Settings Menu" src="assets/screenshots/settings.png" />

### Main Menu
<img width="1280" height="720" alt="Main Menu" src="assets/screenshots/menu.png" />
