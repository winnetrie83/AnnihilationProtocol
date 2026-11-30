# Annihilation Protocol v0.2.14 — Turret alignment & projectiles

C++17 / CMake / raylib 5.5. Windows + Qt Creator (Desktop MinGW).

## v0.2.14 — Turret alignment & projectiles

The sentry uses the original neutral `barricadeMetal.png` as its fixed stand. Each defense turret has an individually calibrated pivot in its weapon sprite; the editor, ghost preview, palette and playtest share the same renderer. AI tank hulls follow successful movement only; their turrets aim independently, including while stationary or blocked. Infantry still turn as a whole. Stationary defense bases retain their initial orientation.

Seven projectile categories use distinct existing Kenney textures and world sizes (pistol, shotgun pellet, rifle, Gatling tracer, cannon shell, turret rocket and bazooka rocket). The two rocket textures use their visible source area, not their padded tiles. Existing weapon damage, fire intervals, speeds and shotgun spread are retained. The Terrain/Objects/Units tabs have more spacing, fitted text and a selected-tab border. Map format v5 and existing maps are unchanged. No new artwork or LAN features. The previous limitations on placeholder infantry poses and Gatling artwork remain.

## v0.2.13 — Placeable combat units

The map editor now has a Units tab: Light, Medium, Heavy and Mammoth tanks; pistol, shotgun, rifle and bazooka soldiers; two android types; Gatling, Cannon, Rocket and Sentry turrets. Place, rotate, move, copy/paste and set a team color with the right-click properties menu. Red is the default for placed units, blue is the default player team. Existing maps v1–4 load; new saves use v5 with the extra team ID. `unit_demo` contains examples of all fourteen types. Load it in the editor and click Playtest. F3 cycles all four player tank types, F4 changes the local player team, F2 resets the original map and all units.

Placed units are simulated separately from the map: mobile units approach the nearest hostile within detection distance, stationary turrets rotate and shoot, same-team units do not take friendly fire. Units have provisional hit points, damage and firing rates. Shotgun fires a spread, rocket is slower and stronger. Dead units stop firing and blocking, display a darkened static sprite and trigger an existing explosion. Player death stops movement and firing until reset. Static obstacles intercept shots; AI has no pathfinding or tactical line-of-sight planning. Infantry are AI-controlled in this version, not yet player-selectable. The artwork reuses existing Kenney assets; shotgun/bazooka use placeholder gun poses, Gatling uses the dual-barrel Tower Defense sprite and the sentry a compact platform, not a bespoke tripod. Dedicated wrecks and visual refinement are deferred. No LAN multiplayer yet. All art is retained from v0.2.12.

This ZIP is a complete project without the external prototype archive. Preserve your Git directory and newer custom maps. A fresh build folder is recommended. The earlier cleanup release instructions below are historical.

## v0.2.12 — Kenney asset cleanup and local combat

This version uses the original Kenney artwork and existing team recolors again. Custom AI-generated units, defense turrets, buildings and terrain prototypes are archived outside the game directory. The active game assets use the original native dimensions and existing filenames; no new high-resolution artwork is introduced.

The release ZIP contains two sibling folders: `AnnihilationProtocol/` (complete project with assets) and `Archived_custom_assets/` (backup of the custom prototype packs). Do not copy the archive into the game or repository. When updating a Git working copy, first move the old `assets/` outside the project as a backup, then copy the new `assets/`, `src/`, `CMakeLists.txt`, README and CHANGELOG into the working copy. Keep `.git/` and local `maps/`; the supplied `maps/custom/custom_map.json` matches the committed map at `a7b7580`. Do not overwrite any newer local maps. Use a fresh build directory so old copied textures do not survive.

## Local combat

Six destructible targets are available in the training range and in the map editor. Wood crates take 2 shots, metal crates 4, red barrels 1 and other barrels 2. These are provisional game balance values; medium and heavy currently inflict one hit per shot. On destruction a dark wreck replaces the object, collision is disabled, an existing five-frame Kenney explosion plays for 0.35 seconds, and the HUD counts destroyed targets. There is no area damage, chain reaction or tank damage yet. A non-solid object does not stop or receive projectiles. F2/F3 reset the tank, targets, effects and counters to the original training or playtest map. The editor draft and saved map are never changed by combat.

## Build

Vereiste 20: 20. working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC)

Install Qt Creator with a Desktop MinGW C++ kit and CMake before following these steps.
1. Extract the ZIP into a writable directory. For an update, follow the cleanup instructions above; use a fresh CMake build directory.
2. Open `CMakeLists.txt` in Qt Creator and choose a Desktop MinGW kit.
3. Configure, build and run the `AnnihilationProtocol` target. First configure downloads raylib 5.5 from GitHub if not installed. Internet access is required for that step. No Qt UI library is needed.

Or from CMD with CMake and MinGW on PATH:

```
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j 4
build\AnnihilationProtocol.exe
```

CMake copies assets next to the executable. The project still uses one CMake target and raylib 5.5.

## Asset organization and inventory (v0.2.12 baseline)

| Group | Available in v0.2.12 | Usage / remaining work |
|---|---|---|
| Team-colored tank bodies and barrels | 4 body families, 3 regular barrels, 7 special barrels per color | All four tank types playable in v0.2.13 |
| Outline projectiles | 3 per color | Original blue bullet in current game; team-colored projectile rendering later |
| Infantry and robots | 48 poses per color (8 Kenney models × 6 poses) | Local AI implemented; movement/weapon animations pending |
| Tower Defense | 62 recolored tiles per color, 299 original Retina tiles | Original turret parts used in v0.2.13; platforms and aircraft later |
| Terrain | All 40 original Remastered tiles | Editor supports all 40, including 18 newly exposed transitions and junctions |
| Map objects | 32 original PNGs plus 6 derived wrecks | 32 selectable entries, side-view duplicates not exposed |
| Neutral | 25 original PNGs | Tracks, explosions, smoke and unassigned parts; explosion animation used |
| Other packs | Original Topdown Shooter, Topdown Tanks, Tower Defense Retina, UI and sound assets | Original licenses retained; duplicate vector files, lower-resolution Tower Defense PNGs and unused font files not included |

The central folder is `assets/Topdown Tanks Remastered/PNG/Retina/`: `colors/<team>/`, `neutral/`, `tiles/`, and `map_objects/`. All 1,778 existing color-variant files (127 × 14) are retained from the earlier project releases; their aggregate Git blob hash checks agree with the committed inventory. The original native tank outline files from the old root are also retained in the matching color folders. Redundant Remastered root copies and non-outline tank textures are omitted. Source packs remain available in their respective folders. No generated prototype graphics are in the active game. All original licenses remain. Original UI font files are not included; the current code uses raylib's default font.

## Team colors

F4 cycles the 14 existing colors for local testing only. A future host assigns the team color. The team palette and all 14 color folder names are unchanged. Existing Medium and Heavy tank sprite dimensions and controls remain unchanged.

## Missing assets (only create when needed)

- Next vehicle combat: Kenney-based tank wrecks, damage states, appropriate projectile/impact visuals and opponent units.
- Later construction and defense: choose existing Tower Defense platforms and turrets, split rotating parts where required, derive damage states at native resolution. Large unique buildings, modular cranes/fans, a helicopter/rotor and jeep are not yet available in the new active style; do not generate replacements until their gameplay is designed.
- Later terrain: existing grass/sand and road transitions are enough for the current editor. Additional water/coast or biome transitions can be derived only if a map requires them.
- Effects: reuse available explosion, smoke and impact artwork; never bake smoke or flames into damaged sprites.

## Controls
W/S drive, A/D rotate chassis, mouse aims turret, left mouse fires, scroll zooms, G toggles grid, F2 resets current tank and map damage, F3 cycles the four player tank types (resets training state), F4 cycles 14 team colors in training or playtest without resetting the tank, Esc pauses, F11 fullscreen. Training range has solid obstacles, map boundaries and projectile collisions. Local destructible props, opponents, allied units and tank health are implemented.

## Architecture
`AnnihilationProtocol::GameApplication` manages the game loop, input and audio lifetime. `UI` draws menus, `Rendering` loads textures and draws the battlefield, `Battlefield::World` owns the simulation, `Vehicles::Tank` implements shared tank behavior and `Weapons::Shot` represents a projectile. `MediumTank` and `HeavyTank` retain their existing statistics. Shared vector math lives in `common/math.hpp`. One executable, no separate core library or test target. Headers are explicitly listed in CMake. The host will run inside the graphical game, not as a separate server executable.

The training layout now has six extra destructible targets; controls and tank stats are retained. Tank body rendering now adds 180 degrees, without changing turret aim or movement. LAN remains a placeholder; opponent/tank damage and persistent settings are not implemented. The C++17 map, tank and world sources compiled and a temporary local simulation check passed for all six destructible object types, reset, map independence and existing/new map IDs. No tests are shipped. The full graphical build has not been verified because raylib is unavailable in this environment.

## Map editor
Open Map Editor in the main menu. The editor starts with a copy of the training map. Terrain and Objects tabs contain paginated thumbnail palettes (40 terrain tiles and 32 object types); the Spawn point tool is separate. Terrain painting changes only the background. Physical objects and spawn markers are placed by clicking an empty cell, with a transparent preview. Snap on centres objects in their cell; Snap off permits integer world-unit positions within the cell. Spawn markers always stay centred. Esc cancels placement or selection; Back returns to the main menu. In Select mode, click an object to highlight its bounds. Right-click an object to open its properties (rotation in 90-degree steps, collision on/off, delete); close the menu to keep the selection. Ctrl+C copies the selected object and its properties; Ctrl+V starts placement of that copy. Delete removes only the selected object or marker, leaving terrain unchanged. Oil spills, twigs, leaves and wrecks start with collision disabled. Object sprites use half their original Retina PNG dimensions at 100% size. Collision and selection use matching rectangular bounds (including quarter-turn rotation); transparent pixels are not excluded. Terrain retains its fixed tile size. One object or spawn marker per cell (64 world units per cell). The W and H +/- buttons above the map change dimensions independently in steps of 8 tiles (8–128 per axis); the default is 24 × 16. Existing tiles are preserved; shrinking is rejected if it would remove non-default terrain, an object or spawn. Scroll to zoom the editor, drag with the middle mouse button to pan, and click Fit to restore the overview.

Click the name field to enter a name (1–32 ASCII letters, digits, hyphen or underscore). Save and Load use `maps/custom/<name>.json` in the configured source directory. Confirm before overwriting or discarding unsaved edits with New/Load. Playtest loads an independent copy; Esc and Return to editor return to the draft. F2/F3 reset the tank and damage state at the custom spawn. Training restores the original training map. Spawn validation is conservative: the spawn cell and four neighbours must have no objects. Each map supports up to four unique numbered spawns (players 1–4). New markers use the first free slot; right-click a marker and click Player to cycle its number (swaps with another marker if occupied). Copying a spawn assigns a new free number. Slots shows the number of available player positions, and Test P cycles available spawns for Playtest. A map may use non-consecutive player numbers. The game camera follows the locally controlled tank, including after entering a playtest or resetting. Only the local player tank is directly controlled; placed units use local AI. A future LAN lobby must assign unused map slots and enforce the map capacity via MapData::playerCapacity().

Map JSON version 4 stores width, height and `[terrain, object, spawn, rotation, solid, offsetX, offsetY, sizePercent]` per cell. Versions 1–3 remain readable; older objects default to centre offsets 32 and size 100%. Spawn is 0 (none) or 1–4 (player number). Rotation is 0–3 quarter turns; solid is 0 or 1. Version 1 and 2 maps remain readable at their original 24 × 16 dimensions; legacy spawn markers are numbered in row order. Legacy maps with more than four spawn markers are rejected. Version 1 defaults to rotation 0 and collision enabled. Stable asset IDs are listed in `src/map/map_catalog.hpp`; append entries instead of reordering. The editor and game share `Rendering::drawMap`: background first, then objects. The editor input and palette are split into `editor_objects.cpp`, `editor_palette.cpp` and `editor_view.cpp`. No additional dependency or CMake target. Saving writes directly to the chosen file; keep backups of important maps.

Right-click an object and use Size +/- to scale it from 50% to 200% in steps of 25%. Select an object and press M (or Move in its context menu), then click its new position; Esc cancels without modifying the original. Ctrl+Z/Ctrl+Y undo and redo up to 30 map snapshots per direction; a continuous terrain stroke is one action. Loading a map clears history. Browse lists saved JSON files by name with pagination and confirms discarding unsaved edits. One object or spawn anchor per grid cell remains a deliberate limitation; scaled objects can overlap adjacent cells. Spawn validation rejects scaled blocking objects that are too close.

Existing map files retain their format, IDs and size percentages. The new IDs are appended, not reordered. Maps using new IDs require this version or later.

## Roadmap
Next: tank health and a local enemy target, then LAN multiplayer, more playable units and game modes. Building construction follows the playable combat loop. No separate documentation, scripts or tests are shipped.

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
| Vereiste 16: | 16. one complete project that compiles and does not crash | Deels | Core compiled and simulation checked; Windows build pending |
| Vereiste 17: | 17. fully working project | Deels | Training, editor and destructible props; tank combat and LAN pending |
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
