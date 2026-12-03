## 0.2.35 - Strategic bases and resource control
- Replace free Engineer construction with fixed team-owned typed sites, contextual cursor and construction sidebar for infantry. Pay at start; no cancellation or refund on destruction. Construction is vulnerable, grows HP while preserving damage, activates only when finished, and can be rebuilt after destruction. Ruins hold for 25 seconds and fade for 5 seconds.
- Add Command Center, Power Plant, Helipad, Repair Facility, Hospital and capturable Resource Nodes, new procedural modular sprites, damage states and team variants. Reuse fan animations and add helipad beacon effects; aircraft remain planned.
- Scale production, radar, income and local repair/healing with Power Plant health. Replace factory income with Command Center base income and uncontested neutral resource-node capture. Remove building capture.
- Expand roster and maps to eight spawn slots. Add map format v8, active editor team, two-team base template, draft save/load, match validation and validated local Match launch. Preserve older maps and debug playtests. LAN and victory rules remain pending.
- Core C++17 checks and linked map/construction/capture/destruction/fog regression tests passed. All translation units checked with temporary raylib API declarations; native graphics/runtime not verified. Artwork and gameplay balance provisional.

## 0.2.34 - Wreck memory and fog testing
- Retain observed destroyed units under explored fog and on tactical maps; never reveal unseen enemy deaths.
- Tank wrecks hold for 25 simulation seconds, fade for 5 seconds, then disappear visually; stable entity IDs retained.
- Increase local player sensor radius from 160 to 240; allied halos and radar unchanged.
- Configurable F12 test-only fog cycle: normal, explored-only shading, fully disabled. Debug visibility does not alter reconnaissance memory. Settings v4 migrates v1–v3.
- Core C++17 compilation, linked combat/repair regression and tactical intel tests passed; native graphics and Windows runtime not verified. No changed assets or maps.

## 0.2.33 - Repair audio and radar alignment
- Add four original repair WAV sounds: start, seamless energy loop, separate contact loop and stop. Maintain spatial streams per active Engineer, fade contact gain and clean up streams when the beam or match ends. Preserve repair rules and existing audio settings.
- Register all 112 radar dish frames to the fixed mounting ring, preserve the original artwork scale with padded frames, and synchronize rendering coordinates and layout metadata. Keep the eight directional poses and existing radar behavior.
- Linked C++17 combat and beam regression tests, mock-raylib audio lifecycle tests, radar mounting-ring equality and WAV validation passed. Native graphics/audio and Windows runtime not verified. No changed maps or other assets.

## 0.2.32 - Combat tuning and independent Mammoth barrels
- Swap Crewman/Engineer weapon sprites, projectile profiles, audio and HUD labels without changing class IDs or abilities. Crewman: six-shell shotgun, 0.32 s spacing; Engineer: pistol and repair tool.
- Animate the repair beam with pulsing layered light, traveling packets, a moving filament and repair-contact sparks. No repair balance changes.
- Alternate Mammoth main barrels left/right per successful shot, independent one-round magazines, 1.15 s reloads, 0.16 s minimum spacing, separate recoil and individual shot events. Preserve the next barrel on trigger release and use the single heavy cannon fire sample; retain MAG behavior.
- Speed up tank reloads and firing for player and AI: Light 0.35 s, Medium 0.55 s, Heavy 0.85 s. Add separate Mammoth barrel HUD progress.
- Core C++17 warning-as-error compilation and linked combat integration checks passed. Native graphical/audio and Windows runtime not verified. No changed assets or maps.

## 0.2.31 - Production, Engineering & Base Warfare
- Extend the existing Engineer with a selectable continuous repair beam, first-contact collision, friendly-only healing and Metal consumption. Add dedicated HUD state and reticle.
- Add validated four-entry production queues, typed team resource purchases/refunds, sequential timed orders, blocked-exit waiting and safe external spawning. Preserve closed building collision, team gate animation and damage thresholds.
- Add Engineer construction menu, rotated grid preview, footprint/spawn validation, twelve-second construction and progress rendering. Newly constructed buildings activate radar, income and machinery only after completion.
- Add provisional passive production-building income, timed uncontested infantry capture and ownership transfer; cancel orders on capture/destruction.
- Add AI fallback targeting of hostile buildings and simple local obstacle avoidance. No full pathfinding, strategic AI, new building artwork, aircraft or LAN replication.
- Add rebindable F5/F9 menus and migrate settings v1/v2 to v3. Preserve map v7, all original assets and a single C++17 target.
- Linked simulation, original PNG mask and settings tests passed; all translation units passed mock-raylib syntax validation with warnings as errors. Native graphics/audio and Windows runtime not verified.

## 0.2.30 - Building visibility, layering and scale fixes
- Reduce factory default canvas from 800 to 267 world pixels; allow standard 50–200% editor scaling.
- Reveal building footprint edges rather than requiring the anchor to enter sensor range. Keep fog masking and last-known memory.
- Render buildings above units and weapons; align door sprites to bevelled openings.
- Make doors visual only; keep closed collision mask regardless of animation. Wreck collision unchanged.
- Preserve map IDs, map format and all other textures. Production remains pending.
- Linked C++17 core regression tests pass (factory size, edge visibility and memory, actual closed alpha mask at both gate states, render queue ordering). Native graphical/Windows runtime not tested.

## 0.2.29 - Modular Buildings
- Add Vehicle Plant, Android Barracks and Radar Station as appended map objects, with editor palette, team colors, independent door/fan/dish layers and four health stages.
- Add projectile damage, proximity gates, open-door collision masks, non-solid wrecks, steam/smoke effects, radar shared sight and finer Fog of War sampling.
- Preserve old map IDs and map v7, one CMake target and existing assets. No production, LAN replication or AI building targeting. Linked headless core tests pass. Native graphical/audio and Windows runtime not verified.

## 0.2.28 - Custom weapon and turret audio
- Integrate CustomSounds v1: exact weapon-based selection, five randomized shot variants and two reload variants, including individual tank cannons and Phantom silencer.
- Emit reload-start events for manual and automatic reloads; distinguish the Mammoth MAG and main cannon; one audio trigger per twin-barrel shot.
- Add independently spatialized start/loop/stop turret sounds based on actual hull-relative rotation. Bounded overlapping playback voices; keep engine pitch and existing volume settings.
- Preserve fallback sounds, stop active audio outside gameplay and release playback resources before the cache and audio device.
- Linked simulation tests and mock-raylib audio tests pass; native graphics/audio and Windows runtime not verified. No WAV files duplicated, no changed maps or other assets.

## 0.2.27 - Multi-resource economy and Sci-Fi presentation
- Introduce typed team stockpiles and atomic multi-resource class costs; preserve two free classes and typed salvage pickups.
- Integrate original Kenney Generic Items, UI Pack - Sci-fi, Game Icons, Crosshair Pack, Particle Pack and Smoke Particles assets; resource/tooltips and consistent shared UI skin.
- Add weapon-dependent dynamic crosshairs, readiness colors, reload progress and actual turret aim; apply configured MAG spread.
- Use original paired tank track textures as distance-based fading decals. Light: Small, Medium/Heavy: Large, Mammoth: Double.
- Replace primitive particles with texture-based effects and animate smoke; separate twin-barrel muzzle flash without duplicate sound.
- Distinct motor pitch for every tank type, with existing motion and audio settings retained.
- Keep existing viewport, Fog of War, map v7, collision masks, assets and maps. No LAN/production update.
- Linked core tests pass; warning-as-error syntax checks with temporary raylib declarations pass. Native graphical/audio and Windows runtime remain unverified.

## 0.2.26 - Deployment, economy and combat polish
- Keep full local sensor and use compact body-sized friendly halos, double for structures.
- Add class selection, team resource costs, salvage pickups, respawn delay and scoreboard. Crewman and Assault remain free.
- Add projectile spread, turret turn rates, armor modifiers and explosive splash; retain one HP pool and existing collision masks.
- Add barrel recoil, animated tread bars, temporary tracks, dust, smoke/fire, differentiated flashes and casing marks.
- Add positional audio, weapon sound variations, engine playback and persistent engine volume (v1 config migration).
- Add terrain brush sizes and editor layer visibility. Preserve map v7, all assets and maps. LAN, full multi-object editor and tank production remain pending.
- Linked headless core tests and warning-clean mock-raylib syntax checks pass; graphical/audio runtime and Windows build not verified.

## 0.2.25 - Shared team vision
- Share current vision from all living present friendly units, including owned parked vehicles; exclude dead and embarked units.
- Use 160-world-pixel unit sensors and double-radius 320-world-pixel structure sensors (existing stationary defense turrets). Preserve the smooth fog mask, using a proportional 20% fade; share detection and terrain memory across all three views.
- Update observer cache on position or range changes; retain enemy stealth rules and explored terrain. Update tactical map legend.
- Preserve v0.2.24 compact settings and previous fixes. C++17 mock-raylib syntax and linked headless regression checks pass. No assets, maps, collision or AI changes. Real graphical runtime remains untested.

## 0.2.24 - Smooth fog and compact settings
- Replace tile-rectangle fog with a fine, bilinearly filtered shared mask; blend current detection and persistent exploration using a 64-pixel smooth falloff. Keep the 320-pixel detection range and existing visibility rules.
- Reuse the fog texture across battlefield and both maps; refresh only when sensor positions or map/team change. Retain last observed object state outside detection range.
- Compact settings into a centered 640 x 440 maximum panel with fixed tabs/footer, clipped scroll content, wheel navigation, draggable scrollbar, and independent tab offsets. Replace keybind pagination with one list.
- Preserve settings file format, assets, maps, collision and AI. All C++17 translation units syntax-checked with mock raylib; linked headless fog/scroll and existing map/input regressions passed. Actual graphical runtime and FPS remain to be checked locally.

## 0.2.23.1 - MinGW compatibility hotfix
- Guard Windows macros `NOMINMAX` and `WIN32_LEAN_AND_MEAN` against redefinition.
- Preserve keyboard behavior, settings and gameplay.
- Verify both predefined and undefined macro cases with GCC and a mock Windows header.

## 0.2.23 - Battlefield fog, tactical navigation and settings
- Apply shared reconnaissance to battlefield rendering; remember last-seen static map cells, hide unseen hostile units and effects, darken unexplored and dim explored terrain. Preserve editor visibility and existing collision/AI behavior.
- Add independent tactical map panning, cursor-centered zoom (100–800%), zoom buttons and fit/reset, with clipping and map-bound constraints. Keep minimap fitted to the entire map.
- Resolve Windows keyboard layout via native layout translation; correct AZERTY M, display physical movement keys as ZQSD and offer manual QWERTY/AZERTY presets.
- Add persistent controls/audio/display settings to main and pause menus; allow rebinding 26 actions, swapping conflicts, resetting keys, and update HUD/debug hints. Keep Esc, F11, mouse and editor controls fixed.
- Add master/weapon/effects volume, mute and existing impact/explosion audio. Preserve asset paths and map format; no new dependencies beyond the Windows system user32 library.
- C++17 syntax and linked headless tests passed, including visibility, memory, navigation, keybind storage/capture and simulated Windows keyboard translation. Native Windows and real graphical/audio tests remain local tasks.

## 0.2.22 - Minimap and tactical map
- Add a dedicated minimap to the right sidebar with responsive equipment layout; preserve the separate battlefield viewport and camera zoom.
- Add a full-window tactical screen opened with M or the sidebar button and closed with M, Esc or Close. Pause the local simulation while viewing it and block battlefield input.
- Share aspect-ratio-preserving map projection, clipping, simplified terrain, friendly/hostile/empty vehicle markers, local player heading and camera bounds across both views.
- Track unknown, explored and visible tiles with a provisional 320-pixel friendly sensor radius and the existing 96-pixel stealth reveal distance. Hide lost enemy contacts; no main-world fog, occlusion or AI changes.
- Rebind Engineer mines to B; retain M for object movement in the editor. Reset reconnaissance on reset, map load and team change.
- Keep existing assets, maps, collision and one CMake target. Changed translation units syntax-checked; linked headless detection, layout, clipping and button tests passed. Real graphical runtime still requires local testing.

## 0.2.21 - Dedicated battlefield viewport and Kenney UI
- Add a responsive game layout with top bar, bottom bar, right sidebar and a clipped battlefield viewport; use the actual viewport center for camera and mouse transforms.
- Clip all world draws and debug geometry, use viewport-aware culling and restrict mouse aim/fire/wheel zoom and directional deployment to the battlefield.
- Add clickable pause and zoom controls; preserve keyboard movement, vehicle/crew controls and training shortcuts.
- Add shared cached Kenney UI skin with nine-slice panels/buttons, input frames, dividers and textured health/ammunition/reload bars. Restyle menus and editor controls; show unit portrait and equipment in the sidebar.
- Preserve all v0.2.20.1 simulation, collision, asset and map data; no new dependencies or assets. Retain one CMake target.
- Syntax checks and temporary headless layout/render-scope/input tests passed at 18 resolution/zoom combinations; graphical runtime still requires local verification.

## 0.2.20.1 - Sprite-mask collisions and close-range firing
- Build cached alpha masks from the actual source PNGs; use a quadtree of occupied pixels for precise scaled/rotated collision, raycasts and map bounds.
- Use only the body sprite for tank collisions; retain separate turret transforms, one HP pool, the existing spatial grid and non-solid decorations.
- Use the mask for movement, rotation, vehicle clearance and sentry placement; allow non-penetrating contact and retry a blocked turn after movement.
- Replace muzzle firing cancellation with a swept launch segment and immediate impact; retain ammo/cooldown and stop shots at the first actual opaque obstacle. Add projectile impact effects.
- Display true mask contours with F6. Preserve v7 maps, assets, and the existing crew/AI policy; no additional dependencies.
- Existing core, four-player and legacy map tests passed; check real sprite masks and point-blank fire; graphical runtime and frame performance still require local verification.

## 0.2.20 - Engine overhaul
- Replace separate player/AI tank state with a persistent entity registry and stable runtime IDs; keep health, weapon state and crew on the same entity.
- Add four-player roster, validated player commands, independent input and shared Mammoth seats; retain one local graphical player and test passenger. No LAN transport yet.
- Centralize unit and tank-driver stats; restore Combat Android with a separate Phantom type; save v7 maps and read legacy v1–v6.
- Add oriented tank colliders, circle/box overlap, swept projectile raycasts, trigger queries and 128-pixel dynamic spatial grid. Preserve one HP pool and existing AI policy.
- Add fixed-step helper, typed events, resource caches, rendering layers, shared turret transforms, camera culling, basic moving shadows, explosion animation and cosmetic particles.
- Add F6/F7/F8/F10 debug views and measured CPU/frame/candidate metrics. Keep source-only single-target distribution, no unchanged assets or maps.
- Temporary core regressions and four-player/two-crew tests passed; all translation units syntax-checked using raylib API stubs. Real graphical build/runtime and performance benchmark remain to be verified locally.

## 0.2.19.2 - Hull-relative idle MAG
- Carry the front Mammoth turret with hull rotation whenever no new aim input is received, keeping its last hull-relative angle.
- Preserve independent active aiming, turret position, crew and ammunition behavior.
- No asset or map changes.

## 0.2.19.1 - Soldier palette and Mammoth MAG fix
- Recolor both custom Soldier 1 weapon poses with all 14 existing team palettes, preserving native dimensions and alpha.
- Remove silent cross-team texture fallbacks.
- Shift Mammoth front turret mount back five world pixels; preserve absolute MAG heading when the mouse is stationary or passenger provides no aim input.
- Preserve rear turret layering, maps and gameplay balance.

## v0.2.19 - Infantry classes, stealth and Mammoth layering
- Replace the temporary infantry cycle with five class/loadout identities: Crewman, Engineer, Assault soldier, Anti-tank soldier and Phantom operative.
- Use Soldier 1 textures for the playable infantry set: gun, machine, silencer, custom RPG and custom shotgun.
- Rework infantry movement so W/S moves forward/backward relative to mouse aim and A/D strafes while keeping aim on the mouse.
- Restrict vehicle operation to Crewman and Engineer; allow Engineer to hack and capture empty enemy vehicles.
- Keep Assault as the sentry carrier (Q) and add Engineer anti-tank mines (M, 3 per reset).
- Add stealth camouflage after 3 seconds standing still for the Phantom operative; render teammates translucently and enemies as bush camouflage.
- Expand HUD text so the active class and its special ability are visible.
- Draw the Mammoth front turret further forward and render the rear twin-barrel turret above the front mount.

# Changelog

## 0.2.18.1 - SpecialBarrel orientation fix
- Rotate the native downward-facing tank and sentry barrels by 180 degrees and correct their mounting pivots.
- Preserve muzzle direction, mirrored Mammoth barrels, turret positions and existing scale.
- No asset or map changes.

## 0.2.18 - Mammoth dual turrets and crew
- Two independent Mammoth turrets with separate aim, ammunition and reload. Rear twin cannon and front MAG.
- Shared player, AI and editor tank rendering and muzzle offsets.
- Dedicated MAG projectile with reduced damage against medium/heavy armor; correct native sentry barrel orientation.
- Local second-seat test, automatic return to main upon admission, passenger-exclusive MAG. LAN not implemented.
- Swap Medium/Heavy hull sprites and use requested special barrels; retain existing assets and map format.

## 0.2.17.3 - Turret size adjustment
- Render all four tank turret bases at 80% of their original v0.2.17.1 size in both renderers.
- Leave barrel scales, assets and maps unchanged.

## 0.2.17.2 - Smaller tank turret bases
- Reduced turret base scale to 50% in both renderers.

## 0.2.17.1 - Build fix
- Remove duplicate renderer `isTank` and explicitly call `Battlefield::isTank`.
- Restore historical README and changelog entries accidentally omitted or mislabeled in 0.2.17.

## 0.2.17 - Tank turrets and sentry update
- Replaced the sentry weapon sprite with `specialBarrel3_outline`.
- Added a rotating colored turret base for all tanks using `towerDefense_tile181`.
- Tanks now use four distinct body textures instead of two scaled duplicates.
- Adjusted turret and barrel alignment for player tanks and placed tank units.

## 0.2.16 - Ammunition, reload and HUD
- Add finite per-weapon and per-unit magazines, reserve rounds and timed automatic/manual reloads (R).
- Preserve ammunition across weapon switching and tank entry/exit; one shotgun blast consumes one shell.
- Give AI units and deployed sentries finite ammo and automatic reloads.
- Extract the game HUD into its own source/header and show health, loaded/reserve ammunition, reload progress and sentry availability.
- Preserve map format, all maps, Kenney assets, requirement comments and the single CMake target.
- Ship full source but no unchanged assets or maps. Core checks pass; graphical build not verified.

## 0.2.15 - Playable infantry & vehicle interaction
- Spawn as a controllable rifle soldier; move independently from mouse aim and cycle four infantry weapons with F3.
- Enter and exit nearby friendly unmanned tanks with E; preserve vehicle type, size, health, cooldown and orientation without resetting the world.
- Add editor AI/unmanned property for tanks and backward-compatible map format v6.
- Deploy one friendly autonomous Sentry Gun per reset using Q; reject blocked positions.
- Follow the controlled unit with the camera; add context hints and HP to the HUD.
- Add four unmanned tanks to training and a vehicle_demo map; preserve existing maps and all Kenney assets.
- Keep one executable and existing requirement comments. Core simulation checks pass; graphical build not verified.

## 0.2.14 - Turret alignment & projectiles
- Use the neutral Kenney metal barricade as the sentry stand; calibrate individual weapon pivots for all four defense turrets.
- Separate AI hull movement from turret aiming; stationary and blocked tanks retain hull heading.
- Add seven typed projectile visuals with existing Kenney art; preserve gameplay stats and shotgun spread.
- Space editor tabs, fit button labels and highlight the selected tab.
- Keep existing maps, assets, requirement comments and single CMake target.

## 0.2.13 - Placeable combat units
- Add a Units palette with fourteen placeable unit and turret types, team properties and backward-compatible map format v5.
- Add Light and Mammoth playable tank classes and cycle four tank types with F3.
- Simulate local team combat, simple mobile AI, fixed rotating turrets, projectiles, health and destruction.
- Reuse original Kenney sprites and provide unit_demo map; no new high-resolution artwork.
- Preserve existing assets, map IDs, requirement comments and one CMake target.
- Update README and CHANGELOG; no LAN or player-controlled infantry yet.

## 0.2.12 - Kenney assets and local combat
- Restore the original Kenney style and retain all 1,778 committed team-color variants.
- Archive custom prototype artwork outside the game project; omit duplicate Remastered root files and non-outline vehicle sprites.
- Expose all 40 original terrain tiles and 32 object types in the map editor without changing existing map IDs.
- Add six native-resolution crate/barrel wreck sprites and local destruction rules; animate existing explosion frames separately.
- Reset damage and effects with F2/F3 without changing saved maps; add destroyed-target counter.
- Preserve the committed custom map and project requirement comments.
- Update README and version. Core simulation checks pass; graphical build not verified.

## 0.2.11 - Blue team prototype assets
- Add nine blue team prototype sprites and one neutral wreck as individual transparent PNG files.
- Preserve existing assets and gameplay; vehicles are combined prototype sprites pending review.
- Update version and README.

## 0.2.10 - Extended team assets
- Add 336 Hitman and Robot sprites, 448 marked platform sprites and 27 outline bullet variants.
- Use central Remastered color folders for all new assets; preserve originals, alpha and dimensions.
- Gameplay and asset loading remain unchanged; merge into v0.2.9.

## 0.2.9 - Infantry and defense team colors
- Add 336 infantry and 420 Tower Defense team-color textures.
- Preserve alpha, dimensions and original assets; retain existing gameplay.
- Include previously delivered special barrels for users updating from the committed version.

## 0.2.8 - Special barrel team colors
- Add seven special outline barrel variants in each of the 14 team color folders (98 files).
- Preserve neutral parts, dimensions, transparency and original assets.
- No gameplay changes. Update ZIP contains only new assets; retain existing assets and maps.

## 0.2.7 – Additional large team-color body variants
- Add team-color variants of `tankBody_huge_outline.png` for all 14 color folders.
- Add team-color variants of `tankBody_darkLarge_outline.png` for all 14 color folders.
- Keep the current asset folder structure (`colors`, `neutral`, `tiles`, `map_objects`) and existing load paths unchanged.
- Update version strings and README.

## 0.2.6 – Asset organization
- Sort Retina tank bodies, gun barrels and bullets by team color; separate neutral sprites, terrain tiles and map objects.
- Retain outline-only tank parts and all existing generated team colors; update texture paths without changing gameplay or map IDs.
- Replace the Remastered asset pack folder; other packs unchanged.

## 0.2.5 – Team colors
- Add 14 outline PNG color variants for the medium and heavy bodies and three barrel styles, preserving alpha and dimensions.
- F4 cycles the local team-color preview without resetting gameplay; F3 changes tank type independently.
- Separate team color from tank type using a one-byte enum. Future multiplayer host assigns team colors; no individual color selection menu.
- Original assets and map format remain unchanged. Only new assets are included in the update ZIP.

## 0.2.4 – Native object proportions
- Preserve original Retina PNG proportions and relative sizes using a shared 0.5 base scale.
- Match rectangular collision, selection, spawn clearance and ghost bounds to object dimensions and quarter-turn rotation.
- Keep terrain, tank rendering, map format and assets unchanged. Older maps retain their scale percentages but object footprints may change.

## 0.2.3 – Object editing and map browser
- Move existing objects and numbered spawns using M or the context menu, with cancellable ghost placement.
- Toggle grid snapping for object centres; set scale from 50% to 200%; preserve background and copied properties.
- Store offsets and scale in map format v4, read v1–v3; update rendering, selection and conservative square collision.
- Add 30-step undo/redo and paginated saved-map browser.
- Keep one anchor per cell, existing assets and one executable. No shipped tests.

## 0.2.2 – Player spawns and larger maps
- Add numbered spawn slots 1–4, context menu assignment, unique slot validation and capacity calculation for future LAN hosting.
- Select any available player spawn for local playtesting. LAN remains unimplemented.
- Add independent width/height controls (8–128 tiles per axis), preserve existing cells, refuse destructive shrinking.
- Add editor zoom, middle-button pan and Fit; render only the visible map region.
- Use actual map dimensions for collision and keep camera centered on local tank from the first game frame.
- Save map format v3; load legacy v1/v2 maps with up to four numbered spawns.
- Preserve assets, one executable and C++ requirement comments; no new shipped tests.

## 0.2.1 – Editor interaction and tank orientation
- Separate terrain and object painting; background is preserved by object edits.
- Thumbnail palettes with 22 terrain types and 21 object types from existing Retina PNG assets.
- Grid-snapped ghost placement, Escape to exit build mode, selection highlight, Ctrl+C / Ctrl+V, Delete.
- Right-click object properties: rotation, collision and deletion.
- Version 2 map files preserve properties; version 1 maps remain readable.
- Correct tank body orientation by adding 180 degrees to rendering only.
- Keep one executable and existing assets; no new tests or documentation files.

## 0.2.0 - Map editor
- Add an integrated map editor with terrain and obstacle tools, spawn markers and a fixed 24 × 16 grid.
- Save and load named JSON maps with input validation and overwrite confirmation.
- Playtest an independent copy of the map in the existing tank simulation; return to editor from pause menu.
- Separate map data, file I/O and editor UI; share terrain rendering and keep one executable.
- Preserve original training layout, spawn, controls, tank statistics and assets. Assets omitted from ZIP.
- Annotate C++ requirements and update README. Core compilation and temporary map smoke check passed; full graphical build not verified.

## 0.1.5 - Code quality and requirements
- Replace ap with AnnihilationProtocol, Vehicles, Battlefield, Rendering, Weapons and UI namespaces.
- Separate shared math, projectile data, asset loading, menu drawing and world rendering from the application loop.
- Review all 60 assignment criteria, update source comments and add a status overview to README.
- Update displayed version, retain one executable and explicit header listings.
- Keep gameplay, tank statistics and assets unchanged; assets omitted from ZIP.
- Core C++17 syntax check passed; full graphical build not verified.

## 0.1.4 - Simplified project structure
- Combine all game sources into one executable target; remove ap_core and core_tests targets and the obsolete test source.
- Group source and header files into application, world, tanks and rendering folders.
- Explicitly list all headers in CMake for IDE visibility.
- Keep gameplay and assets unchanged; assets omitted from this update ZIP.
- Update build instructions for existing installations and clean checkouts.

## 0.1.3 - Tank inheritance and rendering
- Extract abstract Tank base class with common movement, aiming and firing logic.
- Add MediumTank and HeavyTank with distinct statistics and matching outlined Retina PNGs.
- Move tank drawing to tank_renderer.cpp, use point filtering for tanks and align barrel pivot and projectile spawn.
- Use outlined projectile PNG; add F3 training tank switch with reset and active type display.
- World owns the active concrete tank via unique_ptr; add assignment annotations for inheritance, abstract base and dynamic polymorphism.
- Update existing test accessor; core builds and existing test passes. Graphical build and visual fix not verified.

## 0.1.2 - Tank rendering fix
- Use matching outlined Kenney chassis and barrel sprites to avoid visually cut-off edges.
- Preserve native sprite proportions at a shared scale and adjust turret pivot.
- Clamp texture sampling at sprite edges.
- No simulation changes; graphical build and in-game appearance not verified.

## 0.1.1 — Annihilation Protocol
- Renamed project, executable, window, menu, build options and namespace (`ap`).
- Moved application lifecycle and graphical loop out of main into GameApplication.
- Encapsulated World state and added checked map indexing and collision input validation.
- Used byte-sized terrain/object enums and automatic sound/texture cleanup.
- Added the complete Topdown Shooter pack and retained all existing assets and licenses.
- Added source annotations for applicable assignment criteria and updated build instructions.
- Preserved the existing core test (updated accessor names); core build and test pass. Graphical build not verified.
- LAN, map editor and playable infantry remain planned.

## 0.1.0
- C++17/CMake foundation and graphics-independent world simulation.
- Training arena with Retina sprites, separate chassis/turret, movement, shooting, solid obstacles and camera zoom.
- Main menu, pause menu, session sound settings, fullscreen and grid toggle.
- Original asset packs and licenses included.
- LAN and editor menu placeholders only; no networking or map editing yet.
