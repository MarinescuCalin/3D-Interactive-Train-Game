# 3D Interactive Train Game

A real-time 3D management game built in C++ and OpenGL.
You control a train network across plains, mountains, and water, connect stations, transport passengers, and prevent station overcrowding.

## Gameplay Overview

- Dynamic train movement on a rail graph.
- Terrain-aware rail visuals (surface, bridge, tunnel).
- Multiple station types placed on the map.
- Passengers spawn over time and request transport between stations.
- Train capacity system with wagons and occupancy pressure.
- Minimap view and HUD text rendering.
- Game over state when a station becomes overcrowded.

## Controls

- `Left Click`: place/select rail connection points.
- `Right Click`: cancel current rail selection.
- `M`: toggle minimap camera.
- `R`: restart game after game over.
- `ESC`: exit.

## Project Structure

- `src/lab_m1/tema2`: full game logic, rendering, rail graph, and gameplay systems.
- `assets`: shaders, fonts, and models used at runtime.
- `src/core`, `src/components`, `src/utils`: engine/runtime support required by the game.
- `deps`: bundled headers and prebuilt binaries used by the build system.

## Build And Run

### Linux (Ubuntu/Debian)

1. Install dependencies:

```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config libgl1-mesa-dev libglew-dev libglfw3-dev libassimp-dev libspdlog-dev libfreetype6-dev
```

2. Configure and build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

3. Run:

```bash
./build/bin/Release/GFXFramework
```

If your generator outputs a different folder, find the binary with:

```bash
find build -type f -name GFXFramework
```

### Windows (Visual Studio)

1. Install **CMake** and **Visual Studio 2022** with Desktop C++ workload.
2. Open a terminal in the repository and run:

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

3. Run executable:

```bash
build\bin\Release\GFXFramework.exe
```

## Notes

- The game is set as the default startup scene in `src/main.cpp`.
- The repository is intentionally trimmed to keep only the train game and the required runtime/framework pieces.
