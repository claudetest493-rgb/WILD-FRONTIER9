# WILD-FRONTIER9 🌲

**WILD-FRONTIER9** is an in-development 3D open-world survival game built in C++20 with SDL2 and OpenGL — without a commercial game engine.

The intended world is a living wilderness of mixed forests, mountain valleys, lakes, rivers and waterfalls, with wildlife, changing seasons, crafting, and expandable wooden shelters.

## Current direction

- First-person exploration in a forest-and-mountain world.
- A forest ranger survivor character with practical outdoor clothing and a backpack.
- Mixed woodland: trees, shrubs, grass, rocks, roots and fallen logs.
- Lakes, rivers and waterfalls.
- Four seasons: spring, summer, autumn and winter.
- Wildlife and survival systems.
- A medium-sized wooden cabin with a porch and chimney, designed to be expandable.
- PC and Android are target platforms.

## Technology

- **C++20** — game code.
- **SDL2** — window, input and application layer.
- **OpenGL** — rendering.
- **CMake** — build configuration.

No Unity, Unreal Engine, Godot, or other game engine is used.

## Project status

Early development. The first desktop scene prototype is now in the repository: it draws a forest, distant mountains, a lake, a stream and a wooden cabin, with basic keyboard movement and season palette switching. Wildlife, real terrain, animated water, full weather simulation, crafting, inventory, character models and Android support are still planned.

## Build (desktop prototype)

Requirements:
- A C++20 compiler.
- CMake 3.20 or newer.
- SDL2 development files.
- OpenGL development files.

Configure and build:

```sh
cmake -S . -B build
cmake --build build --config Release
```

Run the generated `wild_frontier` executable from the build output directory.

### Controls

- **W / A / S / D** — move around the prototype scene.
- **Escape** — quit.

## Platforms

- Windows / Linux desktop: initial CMake prototype target.
- Android: planned port using SDL2 and OpenGL ES; not yet configured or tested.

## Development principles

- Build the game systems directly in C++.
- Keep rendering, input and gameplay code organized and portable.
- Prefer optimized, scalable assets and rendering techniques suitable for mobile hardware.
- Do not claim a platform build is ready until it has been compiled and tested.

## License

No license has been selected yet. All rights to the project remain with its owner unless a license is added.


## Survival prototype controls

- `WASD`: move; mouse: look around; hold `Shift` while moving to sprint.
- `E`: gather one wood near a tree or one stone near a boulder.
- `F`: collect one berry portion near a berry shrub; `G`: eat one portion to restore hunger.
- `R`: refill water while standing at the lake.
- `C`: craft a campfire using 3 wood and 2 stone.
- `B`: build a wooden wall in front of you using 4 wood.
- `1`-`4`: switch seasons; `F5`: save; `F9`: load; `Esc`: quit.

Health, hunger, thirst, gathered resources, and crafted campfires are shown in the window title. Hunger and thirst decrease over time; health begins to decrease if either reaches zero. This is an early gameplay-system prototype, not the final survival game.

### Latest gameplay additions

- The deer now wanders through the forest and flees when the player approaches.
- Crafted campfires are placed at the player's current position and rendered in the world.
- Resting close to a placed campfire slowly restores a small amount of health.
- Campfire crafting still costs 3 wood and 2 stone.

These systems are gameplay prototypes and still need in-game testing and balancing.


### Save and load

- Press `F5` to save the current position, season, survival stats, resources, placed campfires and deer state to `wild_frontier9.sav` in the game's working directory.
- Press `F9` to load that save. Invalid or incomplete save files are rejected without replacing the current run. Save format version 3 also stores stamina and remains compatible with version 2 saves.
- Placed wooden walls are included in the save.


### Stamina and sprinting

- Hold **Left Shift** or **Right Shift** while moving to sprint faster.
- Sprinting drains stamina; stopping the sprint restores stamina over time.
- Stamina is displayed with the other survival values and is saved in version 3 save files.
- Existing version 2 saves remain loadable.


### Berry inventory

- Forage at a nearby berry shrub with **F** to add one portion to the carried berry inventory.
- Press **G** to eat one stored portion and restore hunger.
- The berry count appears in the game window title and is saved with the game.
- Save format version 4 stores berries and remains compatible with version 2 and version 3 saves.


### Day and night

- The sky now transitions continuously through a full 24-hour in-game day.
- The clock and day number are shown with the survival status in the window title.
- The day/night cycle follows the saved world elapsed time.


### Animated wildlife

- The deer now has a procedural walking gait, subtle body movement and head motion.
- The animation is driven by the in-game world clock and does not require external animation assets.
- The existing flee-and-wander behavior remains in place.


### Moving water

- The lake is rendered as a tessellated surface with subtle animated wind ripples.
- The stream has traveling surface ripples driven by the world clock.


## Desktop release packages

- The Windows CI job now packages `wild_frontier.exe` together with the SDL2 runtime DLL.
- After a successful Windows build, download the **WILD-FRONTIER9-Windows-x64** artifact from the repository's Actions run.
- The package is a CI artifact, not a published installer. It is only available after the Windows job completes successfully.

## Windows executable package

The Windows workflow builds `wild_frontier.exe`, places the SDL2 runtime DLL beside it, and uploads `WILD-FRONTIER9-Windows-x64.zip` as a GitHub Actions artifact when the Windows job succeeds. Download it from the successful workflow run's **Artifacts** section. This is a portable build package, not an installer.

## Android APK status

Android packaging is not enabled yet. The current renderer uses legacy desktop OpenGL immediate-mode calls (`glBegin/glEnd`, fixed-function matrices and lighting assumptions), which are not available in Android OpenGL ES 2.0. A real Android build requires porting the renderer to an OpenGL ES 2.0 shader/vertex-buffer pipeline and adding SDL2 Android activity/build configuration. An APK will only be published after that port compiles and is tested on Android.
