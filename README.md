# Annihilation Protocol v0.2.11 — Blue team prototype assets

C++17 / CMake / raylib 5.5. Windows + Qt Creator (Desktop MinGW).

## Blue team prototype assets

Ten individual transparent PNG sprites are provided for visual review: flag, emblem, command base, repair station, supply depot, radar tower, scout, artillery, wreck and control point. Nine blue sprites are in `assets/Topdown Tanks Remastered/PNG/Retina/colors/blue/`; the neutral wreck is in `neutral/`. These are AI-generated prototype sprites, not yet integrated into gameplay. Vehicles and turret artwork are combined in this prototype. Other team colors will be produced after visual approval. Merge this update into the existing asset library; do not delete existing assets or custom maps.

## Build

Vereiste 20: 20. working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC)

Install Qt Creator with a Desktop MinGW C++ kit and CMake before following these steps.
1. Extract the ZIP into a writable directory. For an update, preserve `assets/` and replace the old `src/` directory with the new one; remove the obsolete `tests/` directory and use a fresh CMake build directory.
2. Open `CMakeLists.txt` in Qt Creator and choose a Desktop MinGW kit.
3. Configure, build and run the `AnnihilationProtocol` target. First configure downloads raylib 5.5 from GitHub if not installed. Internet access is required for that step. No Qt UI library is needed.

Or from CMD with CMake and MinGW on PATH:

```
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j 4
build\AnnihilationProtocol.exe
```

The v0.2.10 update adds special infantry, robots, marked platforms and missing outline bullet colors. It requires the existing v0.2.9 assets and does not restore deleted assets. Merge into the existing assets folder; do not delete existing assets or custom maps. CMake copies assets next to the executable. Tank chassis and gun barrels use only outline Retina PNGs. Original dimensions, rendering scale and gameplay remain unchanged.

## Asset organization
Within `assets/Topdown Tanks Remastered/PNG/Retina/`, `colors/<color>/` contains team-colored chassis, gun barrels and available bullet sprites; `neutral/` holds non-team assets (special gun barrels, tracks, effects and unassigned chassis); `tiles/` holds terrain; `map_objects/` holds scenery including oil drums and crates, regardless of their decorative color. Original sprite names and generated team-color names are preserved. All 14 outline bullet palettes are now available; projectile rendering is unchanged. Other asset packs remain unchanged. The license and reference sheets remain in the pack. Use a fresh build directory to avoid stale copies of old assets.

## Team colors
The 14 team color variants use matching outline PNG bodies and barrels with the original dimensions and alpha. F4 is a local preview only, not a player color selection feature. A future host will assign colors by team. Three barrel styles are supplied; barrel 1 is currently used by both tank types. Projectiles are unchanged.


## Asset updates
- Added `tankBody_huge_outline.png` in all 14 team-color folders.
- Added `tankBody_darkLarge_outline.png` in all 14 team-color folders.
- Existing folder structure remains the same: `colors/<team>/`, `neutral/`, `tiles/`, `map_objects/`.
- Gameplay code is unchanged; these are extra selectable assets for future vehicle variants.

## Special barrel assets
Seven outline special barrel models are available in each of the 14 `colors/<team>/` folders. The original red accents are recolored to match the existing barrel palette; neutral pixels and alpha are preserved. Original textures in `neutral/` remain unchanged. These assets are not yet selectable in gameplay.

## Infantry and defense assets
- 24 infantry sprites (Soldier 1/2 and Survivor 1/2, six poses each) originally in `Topdown Shooter/PNG/colors/<team>/`, now intended for the central Remastered color folders.
- 30 selected Tower Defense sprites originally in `Tower Defense/PNG/Retina/colors/<team>/`, now intended for the central Remastered color folders.
- Original assets remain in place; generated assets are not yet used by gameplay.

## Extended team assets
All new team assets use `assets/Topdown Tanks Remastered/PNG/Retina/colors/<team>/`. Add 24 Hitman/Robot poses, 32 marked platform tiles and 27 missing outline bullet variants. Existing infantry and defense assets from v0.2.9 should be moved into the same color folders. Original dimensions and alpha are preserved. These new sprites are not yet used by gameplay.

## Controls
W/S drive, A/D rotate chassis, mouse aims turret, left mouse fires, scroll zooms, G toggles grid, F2 resets current tank, F3 switches between medium and heavy (resets training state), F4 cycles 14 team colors in training or playtest without resetting the tank, Esc pauses, F11 fullscreen. Training range has solid obstacles, map boundaries and projectile collisions. No opponents or damage system yet.

## Architecture
`AnnihilationProtocol::GameApplication` manages the game loop, input and audio lifetime. `UI` draws menus, `Rendering` loads textures and draws the battlefield, `Battlefield::World` owns the simulation, `Vehicles::Tank` implements shared tank behavior and `Weapons::Shot` represents a projectile. `MediumTank` and `HeavyTank` retain their existing statistics. Shared vector math lives in `common/math.hpp`. One executable, no separate core library or test target. Headers are explicitly listed in CMake. The host will run inside the graphical game, not as a separate server executable.

The original training layout, controls and tank stats are retained. Tank body rendering now adds 180 degrees, without changing turret aim or movement. LAN remains a placeholder; damage, opponents and persistent settings are not implemented. Map data, file I/O and simulation compiled with C++17 and passed a temporary local smoke check (not shipped); the full graphical build and runtime have not been verified in this environment.

## Map editor
Open Map Editor in the main menu. The editor starts with a copy of the training map. Terrain and Objects tabs contain paginated thumbnail palettes (22 terrain tiles and 21 object types); the Spawn point tool is separate. Terrain painting changes only the background. Physical objects and spawn markers are placed by clicking an empty cell, with a transparent preview. Snap on centres objects in their cell; Snap off permits integer world-unit positions within the cell. Spawn markers always stay centred. Esc cancels placement or selection; Back returns to the main menu. In Select mode, click an object to highlight its bounds. Right-click an object to open its properties (rotation in 90-degree steps, collision on/off, delete); close the menu to keep the selection. Ctrl+C copies the selected object and its properties; Ctrl+V starts placement of that copy. Delete removes only the selected object or marker, leaving terrain unchanged. Oil spills and twigs start with collision disabled. Object sprites use half their original Retina PNG dimensions at 100% size. Collision and selection use matching rectangular bounds (including quarter-turn rotation); transparent pixels are not excluded. Terrain retains its fixed tile size. One object or spawn marker per cell (64 world units per cell). The W and H +/- buttons above the map change dimensions independently in steps of 8 tiles (8–128 per axis); the default is 24 × 16. Existing tiles are preserved; shrinking is rejected if it would remove non-default terrain, an object or spawn. Scroll to zoom the editor, drag with the middle mouse button to pan, and click Fit to restore the overview.

Click the name field to enter a name (1–32 ASCII letters, digits, hyphen or underscore). Save and Load use `maps/custom/<name>.json` in the configured source directory. Confirm before overwriting or discarding unsaved edits with New/Load. Playtest loads an independent copy; Esc and Return to editor return to the draft. F2/F3 reset the tank at the custom spawn. Training restores the original training map. Spawn validation is conservative: the spawn cell and four neighbours must have no objects. Each map supports up to four unique numbered spawns (players 1–4). New markers use the first free slot; right-click a marker and click Player to cycle its number (swaps with another marker if occupied). Copying a spawn assigns a new free number. Slots shows the number of available player positions, and Test P cycles available spawns for Playtest. A map may use non-consecutive player numbers. The game camera follows the locally controlled tank, including after entering a playtest or resetting. Only the local tank is currently simulated; a future LAN lobby must assign unused map slots and enforce the map capacity via MapData::playerCapacity().

Map JSON version 4 stores width, height and `[terrain, object, spawn, rotation, solid, offsetX, offsetY, sizePercent]` per cell. Versions 1–3 remain readable; older objects default to centre offsets 32 and size 100%. Spawn is 0 (none) or 1–4 (player number). Rotation is 0–3 quarter turns; solid is 0 or 1. Version 1 and 2 maps remain readable at their original 24 × 16 dimensions; legacy spawn markers are numbered in row order. Legacy maps with more than four spawn markers are rejected. Version 1 defaults to rotation 0 and collision enabled. Stable asset IDs are listed in `src/map/map_catalog.hpp`; append entries instead of reordering. The editor and game share `Rendering::drawMap`: background first, then objects. The editor input and palette are split into `editor_objects.cpp`, `editor_palette.cpp` and `editor_view.cpp`. No additional dependency or CMake target. Saving writes directly to the chosen file; keep backups of important maps.

Right-click an object and use Size +/- to scale it from 50% to 200% in steps of 25%. Select an object and press M (or Move in its context menu), then click its new position; Esc cancels without modifying the original. Ctrl+Z/Ctrl+Y undo and redo up to 30 map snapshots per direction; a continuous terrain stroke is one action. Loading a map clears history. Browse lists saved JSON files by name with pagination and confirms discarding unsaved edits. One object or spawn anchor per grid cell remains a deliberate limitation; scaled objects can overlap adjacent cells. Spawn validation rejects scaled blocking objects that are too close.

Existing map files retain their format and size percentages; objects saved in older versions will now display at their native relative sizes, which may change their collision footprints.

## Roadmap
Local combat, LAN multiplayer, vehicles and infantry, then game modes. No new assets or tests in this release.

## C++ assignment — requirements overview
Search for `Vereiste X:` in the source or this README. The English descriptions are taken from the official assignment. **Aanwezig** means an implementation is visible in the source, not that the teacher has awarded the point. **Deels** means incomplete or awaiting verification; **Open** means not implemented. Green criteria (1, 20, 54, 55) belong in README; red criteria (10–12, 14–19) need no source marker. The table intentionally lists all 60, including incomplete criteria.

| Vereiste | Omschrijving | Status | Locatie / toelichting |
|---|---|---|---|
| Vereiste 1: | 1. UML diagram of the entire planned project | Open | Complete planned UML still needed |
| Vereiste 2: | 2. useful and correct abstraction (explain why) | Aanwezig | application/game_application.hpp — hides lifecycle |
| Vereiste 3: | 3. useful and correct encapsulation (explain why) | Aanwezig | world/world.hpp |
| Vereiste 4: | 4. useful and correct inheritance (explain why) | Aanwezig | tanks/medium_tank.hpp, heavy_tank.hpp |
| Vereiste 5: | 5. useful and correct polymorphism (explain why) | Aanwezig | world/world.cpp — virtual stats |
| Vereiste 6: | 6. useful and correct object composition (explain why) | Aanwezig | world/world.hpp |
| Vereiste 7: | 7. useful and correct base class | Aanwezig | tanks/tank.hpp |
| Vereiste 8: | 8. useful and correct abstract base class | Aanwezig | tanks/tank.hpp |
| Vereiste 9: | 9. useful and correct virtual function | Aanwezig | tanks/tank.hpp |
| Vereiste 10: | 10. no mistake in object-oriented programming | Deels | Further review needed |
| Vereiste 11: | 11. clean main (i.e. nothing in the main that should be in a class) | Aanwezig | main.cpp |
| Vereiste 12: | 12. no globals, but statics if needed | Aanwezig | No mutable global game state; immutable constants |
| Vereiste 13: | 13. correct protections (for header files) | Aanwezig | All headers |
| Vereiste 14: | 14. maintainability by clean uniform code style and good function naming and/or comments everywhere | Deels | Refactored; continue review |
| Vereiste 15: | 15. separate header files | Aanwezig | Headers next to source |
| Vereiste 16: | 16. one complete project that compiles and does not crash | Deels | Core syntax check only; Windows build pending |
| Vereiste 17: | 17. fully working project | Deels | Training and map editor; planned combat and LAN features missing |
| Vereiste 18: | 18. sufficient git commits (+/- weekly) | Open | User maintains weekly Git commits |
| Vereiste 19: | 19. correct files on git | Deels | .gitignore present; repository not supplied |
| Vereiste 20: | 20. working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC) | Deels | Build section above; clean PC verification pending |
| Vereiste 21: | 21. at least 2 default constructors | Aanwezig | World and GameAssets default constructors |
| Vereiste 22: | 22. at least 2 parameterized constructors | Aanwezig | map/map_data.hpp and map/map_file.hpp — map dimensions, cells and storage directory |
| Vereiste 23: | 23. at least 2 copy constructors | Deels | map/map_data.hpp — independent map copy; second useful copy constructor pending |
| Vereiste 24: | 24. at least 2 destructors | Aanwezig | GameAssets and SoundResource destructors |
| Vereiste 25: | 25. member initialization in constructors (the stuff behind a colon) | Aanwezig | world/world.cpp |
| Vereiste 26: | 26. constructor forwarding | Deels | map/map_data.cpp — delegating constructor; confirm grading interpretation |
| Vereiste 27: | 27. useful proven (dynamic) polymorphism | Aanwezig | world/world.cpp; F3 selects dynamic tank type |
| Vereiste 28: | 28. useful usage of "this" (if the code does not work without it) | Open | Not yet implemented |
| Vereiste 29: | 29. useful member function | Aanwezig | application/game_application.cpp |
| Vereiste 30: | 30. default values in function definition | Aanwezig | rendering/world_renderer.cpp |
| Vereiste 31: | 31. useful member variabel | Aanwezig | tanks/tank.hpp |
| Vereiste 32: | 32. useful getters and setters for member variables | Aanwezig | map/map_data.hpp — read and change cells; tanks/tank.hpp — position |
| Vereiste 33: | 33. correct usage of inline function | Aanwezig | common/math.hpp |
| Vereiste 34: | 34. useful template function or class | Open | Not yet implemented |
| Vereiste 35: | 35. useful friend function or class | Open | Not yet implemented |
| Vereiste 36: | 36. everything in one or more self-made useful namespace(s) | Aanwezig | world/world.hpp; meaningful namespaces |
| Vereiste 37: | 37. 2 useful unsigned chars or other better usage of memory efficient type | Aanwezig | map/map_data.hpp; Terrain and Object; tanks/team_color.hpp |
| Vereiste 38: | 38. at least 4 useful const references for variables | Aanwezig | tank.cpp, tank_renderer.cpp, world_renderer.cpp (two) |
| Vereiste 39: | 39. at least 4 useful const references for functions | Aanwezig | Tank::step, drawTank, drawWorld (two parameters); also GameAssets::load |
| Vereiste 40: | 40. 2 useful and correct smart pointers | Deels | One unique_ptr in World; second use pending |
| Vereiste 41: | 41. dynamic memory allocation (new) | Deels | make_unique allocates dynamically; explicit new not present |
| Vereiste 42: | 42. dynamic memory removing (delete or kill children) | Deels | unique_ptr destroys old tank; confirm grading of RAII |
| Vereiste 43: | 43. 2 useful (modern) call-by-references | Aanwezig | ui/menus.cpp — volume and paused references |
| Vereiste 44: | 44. useful string class usage (c++ functionality) | Aanwezig | rendering/game_assets.cpp |
| Vereiste 45: | 45. useful container class | Aanwezig | world/world.hpp |
| Vereiste 46: | 46. useful usage of nullptr | Open | Not yet implemented |
| Vereiste 47: | 47. useful usage of (modern) file-I/O | Aanwezig | map/map_file.cpp — JSON file saving/loading |
| Vereiste 48: | 48. useful exception handling | Aanwezig | application/game_application.cpp |
| Vereiste 49: | 49. useful usage of a lambda function | Aanwezig | world/world.cpp |
| Vereiste 50: | 50. useful usage of threads | Open | Not yet implemented |
| Vereiste 51: | 51. useful Qt class (self made) | Open | Not yet implemented |
| Vereiste 52: | 52. useful usage of signals/slots | Open | Not yet implemented |
| Vereiste 53: | 53. test-driven development (= written test plan or unit tests) | Open | No tests/test plan per project agreement |
| Vereiste 54: | 54. solve bug ticket (with pull request or commit message issue link and issue branch) | Open | User must solve real issue in issue branch |
| Vereiste 55: | 55. report a bug ticket on another project | Open | User must report real issue in another project |
| Vereiste 56: | 56. meaningful usage of a GUI (not just a screen that shows some text and a textfield) | Aanwezig | rendering/world_renderer.cpp |
| Vereiste 57: | 57. usage of OpenGL or other 3D engine | Deels | raylib uses OpenGL internally; confirm whether sufficient |
| Vereiste 58: | 58. useful (non trivial) usage of an external library (not Qt) | Aanwezig | rendering/world_renderer.cpp — raylib |
| Vereiste 59: | 59. project that communicates (e.g. UART, BT) with hardware | Open | Not yet implemented |
| Vereiste 60: | 60. a nice extra that you think that should deserve grading (stuff you put time in and is not rewarded by an item above) | Open | Extra feature not yet delivered |
