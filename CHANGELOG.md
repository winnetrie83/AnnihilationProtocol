## 0.5.3 - Phantom and simulation performance
- Heavy suppressed pistol deals 85 damage to infantry. Other targets retain their previous pistol damage.
- Phantom gets three C4 charges per life. Aim at an adjacent enemy structure and use the grenade binding (H). One charge per building at a time, five seconds to detonation and 500 structure damage. Placing a charge preserves stealth.
- Reuse AI sensor tests between map layers and skip multiplayer history and checksums for offline solo matches.
- Protocol 72 includes the pistol variant, inventory and active charges. Keep host and clients on the same release. Map format 20 is unchanged.

## 0.5.2 - C++ ownership and background map selection
- Hosts can browse maps while the lobby keeps processing frames and network events. The search reads and validates files off the main thread. The lobby commits the result and builds the preview.
- Prevent overlapping searches and starting a match during loading. Discard pending results on exit and wait for the worker before reusing its cancellation flag.
- Encapsulate the team palette and UI font handle. Restore preview colors automatically and document independent map and entity copies.
- Clarify prefab moves and two ambiguous editor branches. Add ownership, cancellation and map-selection tests.
- Apply over 0.5.1 with the requirements update. Protocol 71 and map format 20 are unchanged.

## 0.5.1 - Infantry, Teamplay & Match Reports
- Faster infantry (+15% base), stamina-limited sprint, Phantom cloaks while moving and becomes visible for ten seconds after an actual shot.
- Sustained flame creates bounded, temporary, non-stacking ground fire with cover-aware infantry damage. Assault frag and Engineer smoke grenades; anti-tank moving spread.
- Seven team-only tactical orders with field/minimap markers and role-aware AI response. AI also sprints, avoids visible fires, considers allied armor and enemy economy; known-obstacle navigation list.
- Scoreboard and automatic end-of-match report: damage taken/dealt, kills/deaths, tank destruction/capture, destroyed buildings, captures, repairs, collected resources, direct-hit accuracy and team totals.
- HQ resupply available before ammo runs out; proportionate rounded-up cost, full banks untouched, selected Mammoth banks independent.
- Main-menu combat training arena with six vehicle types, target lanes and sandbox resources; no changes to user maps.
- LAN protocol 71, live latency, refreshed discovery adapters, and bounded host-paused TCP reconnection with authenticated slot and up to 240 replayed ticks. No late join, host migration or recovery after application restart.
- Apply over 0.5.0. Map format 20, assets, Shroud/Fog of War geometry and roof composition unchanged. New conditions and effects use existing visibility/roof rendering path.
- Full headless suite and all 52 translation units checked; target-PC graphical and physical LAN checks remain necessary.

## 0.5.0 - Combat, Tactics & Economy
- Cumulative source update for 0.4.6a, combining the planned 0.4.7–0.5.0 development phases.
- LAN protocol 70; all peers must upgrade. Map format 20, custom maps, assets, Shroud, Fog of War and roof composition are unchanged.
- Complete headless regression suite and 52 C++17 translation units checked. Native graphics, Windows packaging and physical LAN still need target-PC validation.

### 0.4.9 phase - Economy and team tactics
- Starting stock 130/30/25/25, oil production 2.5/s, resource income HUD, specialist vehicle pricing and role-aware AI purchases.
- Resource-specific paid resupply, separate Mammoth weapon banks, alternate functioning barrel when the other is empty, no free mine-kit refill on redeployment.
- Existing HQ emergency electronics and engineer-only capture remain unchanged.

### 0.4.8 phase - Vehicle condition and combat effects
- Non-stacking burn, infantry suppression, microwave disruption, critical vehicle mobility, repair recovery, attached smoke/fire/sparks and HUD condition labels.
- Deterministic simulation and LAN state checks for status effects. Existing roof composition remains intact.

### 0.4.7 phase - Combat balance and deployment data
- Flame pulses 34 infantry / 4 armor / 4 buildings; microwave 24 / 30 / 2 before falloff. Microwave retains 40% beam strength at maximum range.
- Shared target-specific damage rules, light cannon building damage, role-aware AI target priority and range choices.
- Deployment statistics use the same combat and vehicle specifications.

## 0.4.6a - Match Map Selection Hotfix

- Skip editor-only and unreadable maps in both directions instead of getting stuck on the first invalid map. Preserve every file and keep the built-in template available.
- Add regression tests for forward/reverse cycling, wraparound, invalid-only and empty map lists. AI, fog, shroud, protocol 69 and map format 20 unchanged.
- Apply over 0.4.6.

## 0.4.6 - Tactical AI Overhaul

- Shared team intelligence, cached clearance-based A* routes, local detours, firing-position search, route recovery and contact memory.
- Coordinate Engineer deployment and spending, construction priorities, capture assignments, repairs, escort, loot collection, salvage and spent friendly sentry recovery using the normal game rules.
- Vary tank purchases with observed threats and available resources; improve targeting, retreat, support, Mammoth turret selection and Microwave heat management.
- Seven profiles with four independent difficulty levels; host-only task debug without rival intelligence when fog is enabled.
- Apply over 0.4.5a. LAN protocol 69; map format 20 unchanged. Shroud, Fog of War, roof rendering and user maps/assets unchanged.
- Expanded headless AI and LAN regression scenarios; native Windows and graphical verification remain target-PC checks.

## 0.4.5a - Building Visibility Hotfix

- Restore 0.4.4 circular team vision, Shroud and Fog of War; buildings and walls no longer cast special fog shadows. Retain physical collisions and projectile obstruction.
- Restore 45% roof fade only when a friendly living unit is under the matching roof layer, and the original entrance markers, concealment, minimap, audio and AI perception.
- Preserve the existing projectile, beam and impact cover rules and all combat and audio changes through 0.4.4.
- Apply over 0.4.5. Use LAN protocol 68 on all peers. Map format 20 is unchanged. The three indoor sight files are inactive and may be deleted.

## 0.4.5 - Fog of War & Buildings

- Block vision at walls, barriers and completed structures. Respect openings in rotated and scaled tile masks and recalculate sight when cover changes.
- Share sight across the team. Show enemies through open doors and hide them behind corners in the world, minimap and tactical map. Preserve explored terrain and the last observed state of objects.
- Fade the matching roof layer and entrance marker without exposing unseen rooms. Keep indoor projectiles and beams covered for outside viewers.
- Apply the same geometry to bot perception, turret targeting, structure selection and visibility-dependent audio. Check the firing unit's own line of fire.
- Soften visual shadow edges and update separate parts of the fog texture for distant observers.
- Apply over 0.4.4. Use LAN protocol 67 on all peers. Map format 20 is unchanged.

## 0.4.4 - Combat Effects & Audio

- Replace the segmented capture marker with a continuous two-pixel rim. Keep progress in the bar above the site or turret.
- Align infantry fire, repair rays, robots and tower weapons with the actual barrel tips. Correct the mirrored Mammoth barrels, preserve the 160 px repair limit and test point-blank cover.
- Add weapon-specific flashes, metal sparks, wood and stone debris, distance-based rocket exhaust and expanding blast waves.
- Mix three reports per weapon family and eight impact sounds. Add four personal ARGUS cues for ejection, paid resupply, armed mines and recovered sentries.
- Use protocol 66 on all peers. Map format 20 is unchanged. The source update includes 0.4.3 and can be merged into 0.4.2 or 0.4.3.

## 0.4.3 - Continuous tank beams

- Keep one continuous stream aligned with the moving muzzle of each Microwave Tank and Flamethrower Tank. Separate damage pulses retain their travel time, cadence and falloff. Recheck cover and moving targets as the final tail clears.
- Draw a narrow blue-white core with travelling waves and a contact glow. Shape the flame jet with a hot centre, rolling tips, smoke and sparks. Clip both effects at obstacles and reuse existing assets.
- Check steering, wall contact, damage and released tails in the regression suite. Synchronize active pulses on LAN protocol 65. Apply to source version 0.4.2. Map format 20 is unchanged.

## 0.4.2 - Microwave Tank and ARGUS weapon alerts

- Replace the Microwave Tank magazine and reserve with an unlimited energy feed. Retain beam range, damage and pulse timing. Track heat per tank for drivers and autonomous units.
- Show a heat bar and reticle arc. Warn at 75%. After six seconds of continuous fire from cold, lock the beam for four seconds until heat reaches zero. Parked tanks cool at the same rate. Reloading and crew changes preserve heat.
- Add five personal ARGUS cues for empty weapons, critical heat, overheating, full cooldown and depleted Engineer energy. Filter by shooter, limit repeated announcements and cancel stale queued messages.
- Check empty-trigger behavior, heat cycles, parked vehicles and synchronization over LAN. Apply to source version 0.4.1. Use protocol 64 on all peers. Map format 20 is unchanged.

## 0.4.1 - Combat & Engineer Balance

- Draw projectiles, beams and impact effects below roofs. Hide the covered portion of a beam from an outside viewer even when an ally fades the roof.
- Give each Engineer 100 repair energy. Restore up to 10 HP every 0.2 s for one energy, without spending team resources. Repair friendly buildings as well as vehicles and support units. Show energy on the HUD and crosshair.
- Start recharging at one energy per second after three seconds without repairs. Restart an empty tool at five energy. Apply the same rules to AI Engineers.
- Double health for all five infantry roles. Keep weapon damage, vehicle health and deployment costs unchanged.
- Mark the 125 px capture radius and team progress for nearby Engineers on foot. Double capture times to 36, 42 or 60 seconds. Additional Engineers do not accelerate the timer.
- Render a flowing flame jet with a hot core, moving edges, sparks and smoke. Use existing flame textures and obstacle checks. Keep damage and range unchanged.
- Apply over 0.4.0. Use LAN protocol 63 on every machine. Keep map format 20 and existing assets.

## 0.4.0 - Original Soundtrack

- Add five original instrumental tracks in stereo Ogg Vorbis at 48 kHz, totaling 9 minutes and 39 seconds before transitions.
- Play Iron Dawn in the menu and lobby. Alternate Cold Front and Relay Zero in the editor. Cycle Redline Convoy, Cold Front, Breach Vector and Relay Zero during matches.
- Crossfade tracks locally with at most two music streams. Lower the level during ARGUS messages, deployment, pause, tactical map, scoreboard and results. Skip unreadable tracks.
- Add a dedicated volume slider, music toggle, current track title and Next track button in Settings → Audio. Keep existing controls, commander names and levels when saving older profiles in format 9.
- Apply the source update over 0.3.6. Bundle all five tracks with the existing portable build. Keep LAN protocol 62, map format 20 and gameplay unchanged.

## 0.3.6 - Battlefield Audio & ARGUS

- Add 19 English ARGUS messages with team and player filtering, priority, repeat limits, cancellation and victory or defeat announcements. Let players audition and disable the voice separately.
- Add distinct engines for all six tank types, movement and damage layers, continuous flamethrower and microwave channels, hit feedback, fading wrecks, wind and localized building ambience.
- Base footsteps on travel distance and the floor under the player. Add equipment, infantry, material impacts, flybys, ejection, destruction, salvage, sentry, camouflage, deployment and mine cues. Keep the single-report Mammoth cannon behavior.
- Add eight volume controls in total. Read previous profiles and save version 8 with commander name and bindings preserved.
- Show a new startup illustration, live progress, stage, percentage and a field tip. Release startup resources when loading finishes.
- Add headless event regression checks. Keep map format 20, LAN protocol 62 and gameplay rules. Apply this source update to 0.3.5. The existing portable release process includes the new assets.

## 0.3.5 - Layered tile painting and camera alignment
- Restore 217 Walls & Doors entries under Tiles with transparent thumbnails and previews. Include 159 transparent overlays and keep the original terrain textures and IDs. Move three plain grey tiles to Floors & Ground.
- Paint walls and roofs above map terrain. In Object Creator, prefer the active solid layer or the next editable solid layer above the floor for walls.
- Fill gaps during quick drags, visit each brush cell once per stroke, and group changes into one undo step. Keep separate floor, wall and roof layers.
- Hide Roads & Markings, leaf props and crate/barrel wrecks from the palette while preserving their files and IDs for saved maps.
- Round the shared gameplay camera translation to display pixels to reduce movement shimmer. No simulation or map format changes.

## 0.3.4 - Engineer Capture & Economy
- Explosive loot crates now lose all contents when destroyed; ordinary shot crates still create salvage and safe opening still pays out. Preserve crate respawn and barrel salvage.
- Require living engineers on foot for capture of construction platforms and neutral stationary defenses (including neutral sentries); friendly non-engineers do not accelerate capture, but opposing infantry still contest it.
- Triple all platform capture durations (18–30 seconds per engineer) and neutral defense capture duration (18 seconds). Keep the original radius and cooperating engineer acceleration.
- Retain engineer deployment cost of 50 Credits and 10 Electronics. Teams with a functioning HQ and no Electronics Plant receive 1 Electronics per 5 seconds until they reach 10, per team regardless of HQ count. Normal plant production is unchanged.
- AI now chooses an engineer when the team lacks one and can afford it; bots with free classes can return to HQ after the reserve recovers. Adjust inspector and deployment information.
- Map format 20 unchanged; LAN protocol 62, all clients must update. Preserve portable-release packaging from 0.3.3. Full headless suite passed (all nine maps/prefabs and 340+ synchronized ticks); all C++ translation units passed the raylib 5.5 syntax check with two existing unrelated indentation warnings. Native Windows and real-LAN playtesting remain pending.

## 0.3.3 - Windows Portable Distribution
- Add an optional Windows x64 MinGW portable Release build and a single CMD packaging script; keep the normal developer build and one project target.
- Build raylib and the MinGW runtimes statically for the release; reject non-system DLL imports and non-x64 executables before packaging.
- Generate a versioned ZIP with the executable, complete assets, maps, prefabs, play instructions, changelog and third-party license notices. Generated build and dist directories stay out of Git.
- Portable asset lookup uses the executable directory; seed missing bundled map/prefab JSON files into writable app data without overwriting existing files. Developer maps remain in the repository.
- No changes to gameplay, assets, map format (20) or LAN protocol (61). All headless regressions passed on the pinned source snapshot, including nine existing maps/prefabs and the new map-seeding regression. Developer and portable map path selection passed with mocked raylib paths. Native Windows build, ZIP generation and clean-PC acceptance testing are required.

## 0.3.2 - Combat Destruction & Defense
- Fixed Gatling, Cannon and Rocket defense turrets reload from unlimited reserve; portable sentries have 600 total rounds (60 + 540) and cannot be resupplied.
- Engineers can dismantle nearby friendly sentries via Interact for 12 Metal and 5 Electronics. No kill, duplicate reward, or replenishment of a used sentry kit through voluntary HQ redeployment.
- All destructible colored barrels vanish and scatter matching metal fragments instead of destroyed textures. Existing configured explosions and loot stay intact.
- Replace destroyed vehicle sprites with size-scaled explosions and scattered pieces from original tank body, turret and barrel textures. Larger pieces settle, emit slowly diminishing fire/smoke, and fade out after 17–21.5 seconds; no collision or added blast damage.
- Eject living drivers and registered Mammoth passengers on tank destruction after the damage tick. Keep 25% of current infantry HP (minimum 1), separate crew, sweep knockback movement against barriers, clear vehicle references and avoid triggering respawn.
- Map format 20 unchanged; LAN protocol 61 and replicated ammo/ejection state diagnostics. No new or replaced assets or maps. Extend headless combat and particle tests.

## 0.3.1 - Gameplay & Visual Polish
- Add an original rotatable, scalable, non-solid entrance marker above roof layers, categorized under Entrances; save and group it with custom objects without changing the barrier geometry.
- Remove destroyed crate remains for configured and legacy loot crates; use material-specific fragments, sparks/dust and a short lid animation for manual opening. Keep collection, salvage amounts, respawn settings and collision rules.
- Add four matching resource icons for credits, metal, electronics and oil; retain existing assets and include editable SVG sources.
- Distinguish initial deployment placeholders from real destroyed players, including AI and tactical intel; add a 2.5-second death overlay before the existing respawn countdown.
- Add stylized infantry hit/death particles and temporary ground stains, occasional heavy explosive dispersion, and robot sparks. Preserve vehicle wrecks and existing Fog of War.
- Map format 20, LAN protocol 60; existing map IDs and backward reading retained. Extend headless tests for markers, loot, deployment and real combat death, cosmetic effects and LAN map transfer.

## 0.3.0 - Asset Library, Roof Tiles & Interactive Loot
- Append 45 roof terrain/object aliases and their original modular PNG tiles (flat, terracotta, slate and steel); preserve all existing asset IDs and graphics.
- Categorize existing shooter tiles using the repository tilesheet; searchable thumbnail grid, category filter, persistent favorites and session recents. Custom object list remains searchable.
- Add a dedicated Interactive creator layer with object-level collision; configure wood/metal crates for manual opening, shooting or both, selectable resources, fixed/min-max amount, respawn timer and explosions on destruction.
- Integrate manual opening in the existing Interact action, keep shot crates as salvage, prevent interaction through cover, avoid duplicate awards and respawn solid crates only when clear.
- Map format 19, LAN protocol 59; backward map reading retained and loot state included in lockstep diagnostics.
- Extend headless regression tests for roof IDs, assets, creator layer serialization, loot, respawn and network synchronization. Native visual and physical Windows/LAN testing remain pending.

## 0.2.6.1 - Object Creator Layers & Overlap Fix
- Fix rejected overlapping prefab placement: legacy terrain components become independent tile sprites on an object layer. Preserve base terrain and existing prefab instances; new stamps retain relative draw order and move to the top. Older placed floors are migrated in the editor when capacity permits.
- Actual creator layers: add/remove/reorder, choose active layer, hide/lock, shared Solid / Walk under / explicit Floor mode, layer opacity and optional whole-layer fade under allied units. Individual HQs, buildings and units retain their gameplay rules.
- Add a dedicated barrier grid (8/16/32/64 px), placing/removing aligned blocks. Merge exact rectangle runs per prefab at stroke end; keep doors and holes open. Larger merged barriers are indexed once per match; avoid duplicate bucket visits, handle long walls in AI and repair ray tests.
- Map format 18 and LAN protocol 58. Older map/object files remain readable. Preserve existing texture assets (including legacy terrain aliases). No graphics or sound changes.
- Extend reproducible headless tests for real overlapping prefabs, creator style persistence, layer order, migration, grid union, open door collision, whole-layer fade, map transfer and lockstep. Native UI/Windows/LAN between physical PCs still need target testing.

## 0.2.6 - Editor & LAN Update (combined 0.2.58–0.2.61)
- Make map loading transactional and map saves atomic; validate drafts separately from playable matches. Preserve wreck position, rotation, size, opacity and draw order. Index BarrierBlocks spatially.
- Preserve the original terrain and rotation under placed custom objects. Existing map formats remain readable; old prefab terrain without an underlay restores to grass.
- Extend selection, copy/paste and duplication, shared group rotation and scale, group component editing and alpha-aware picking. Keep terrain fixed to the tile grid and rotate its sprite with the group; terrain-containing groups cannot be proportionally scaled.
- Add independent draw order, editor-only layer visibility and locks, object opacity, compact clipboard drafts and bounded undo/redo. Keep collision and gameplay render categories distinct from editor layers.
- Enumerate local IPv4 subnet broadcast addresses for discovery, provide discovery diagnostics and retain direct IP joining. Add startup texture/collision mask loading progress.
- Map format 17, LAN protocol 57; all LAN players must update together. No new or replaced graphics or sounds. Add reproducible headless C++17 tests; no extra CMake target. Native Windows and real multi-PC verification remain pending.

## 0.2.57 - Fire Asset Fix
- Include the original CC0 fire_01 and fire_02 transparent PNGs from the supplied Particle Pack. These files were not included with v0.2.56.
- Make these cosmetic textures optional at startup, falling back to the existing heavy muzzle texture or the first fire texture if needed. No gameplay changes; map format 16 and LAN protocol 56 unchanged.

## 0.2.56 - Specialist Weapon Effects
- Replace instant full-length specialist weapon traces with travelling, collision-tested pulse fronts and following tails. Preserve shared per-pulse hit history and include new state in LAN synchronization checks.
- Microwave: use the actual turret barrel width (approximately 23.65 world pixels at normal scale, not 72), 720 px/s propagation, 520 px maximum reach, continuous held-fire stream, linear fade and distance-based damage after armor modifiers. No firing wind-up; full reach takes approximately 0.72 s. Existing ammo, cost and fire interval unchanged.
- Flamethrower: moving and expanding hot-core flame sprites, two existing Kenney fire textures and smoke; travel speed 310 px/s, range 180 px, unchanged base damage and ammo. No added persistent burn effect.
- Headless tests cover delayed contact, beam width, falloff, obstacles, range, continuous held-fire coverage, cleanup and TCP synchronization. Renderer syntax checked using temporary declarations; native visual/audio effects not verified. Map format 16 unchanged, LAN protocol 56. No new assets.

## 0.2.55 - Custom Object Editing
- Retain separate instance IDs for prefab objects, terrain and barriers in map format 16 and LAN protocol 55, independent of linked destruction. Older maps and prefab source files remain loadable.
- Click and drag a placed custom object as one group, including terrain and BarrierBlocks; reject invalid moves atomically. Free movement for non-terrain groups, 64 px alignment for groups containing terrain. Preserve unrelated objects. Former terrain resets to grass.
- Add group Inspector, move/delete/ungroup, component transforms, applicable owner, movement, concealment, surface, loot, explosion, indestructibility, tank and link settings. Ctrl+C/V copies grouped instances; Group selected objects can regroup previously flattened object parts, without inferring old terrain or barrier membership. Undo/redo supported.
- Headless prefab grouping, copy, move, map roundtrip, erase/ungroup, editor-layer, specialist and TCP LAN transfer regressions passed. Editor syntax checked with temporary raylib declarations; native graphics/input not tested. No assets changed.

## 0.2.54 - Specialist Tanks
- Add Flamethrower (medium chassis, specialBarrel7_outline) and Microwave (heavy chassis, specialBarrel5_outline), with team-colored textures, separate tank models, editor entries, deployment costs, ammo, HUD, AI and LAN support.
- Change Light to specialBarrel2_outline, Medium to specialBarrel3_outline, Heavy to specialBarrel6_outline; align muzzle geometry with actual barrel dimensions. Mammoth unchanged.
- Add held-fire flame cone (180 px, 44 degrees, 0.12 s pulses) and parallel microwave beam (340 px, 72 px wide, 0.16 s pulses). Nine rays per pulse, collision-clipped, at most one hit per target per pulse. Temporary visual traces and existing sci-fi sound fallbacks; no burn-over-time or special electronic disabling effect.
- Append tank catalog IDs 591 and 592, retain existing IDs and older map readers. Map format 15, LAN protocol 54. Reuse existing assets.
- Headless specialist combat, barrier, map and real TCP tests passed; editor, commander AI and three-peer LAN regressions passed. Native raylib graphics/audio not tested.

## 0.2.53 - Settings Background
- Reuse the cached battlefield illustration behind the Settings screen (from the main menu or in-game pause menu), with the same centered cover scaling and theme fallback. No additional texture load or new assets. Controls, Audio and Display tabs unchanged. Map format 14 and LAN protocol 51 unchanged. Native rendering not tested.

## 0.2.52 - Main Menu Background
- Add the supplied original battlefield illustration behind the centered main menu. Preserve aspect ratio using centered cover cropping, with the existing theme color as fallback. Cache and release the texture through the shared UI Skin. Keep the Black & Orange controls and all gameplay unchanged. Map format 14 and LAN protocol 51 unchanged. Native rendering not tested.

## 0.2.51 - Free Placement & BarrierBlocks
- Keep 64/32 px grid and independent object snapping; free placement/movement at one world-pixel resolution for props, bases, units and custom object parts. Terrain remains grid-aligned. Allow 16 object anchors per original tile, including overlapping objects; Alt-click cycles overlapping selections. Custom assemblies preserve offsets, link groups and barrier rectangles.
- Inspector gives scenery exactly one effective movement mode: Walk under (optional 45% canopy opacity when friendly units are underneath), Walk on top (sticky: 55% speed; slippery: velocity smoothing for player-controlled and commander units), or Block (optional explosion, one resource loot type/amount, indestructibility). Preserve existing unit/building rules and legacy map defaults. Conceal enemies under canopy from rendering, tactical markers and AI targeting; allied unit information remains available. This is concealment, not projectile immunity. Legacy props retain original behavior until edited.
- New explicit Block props use existing crate/barrel hit thresholds or 3 hits for generic scenery; explosions have up to 100 damage over a 96 px radius with falloff and cover checks, can chain to nearby explosive props. Indestructible props cannot be destroyed directly or by links. Loot defaults to off for new explicit objects.
- Add 524 Topdown Shooter tiles as terrain and as freely placeable props, stable numeric IDs from existing asset filenames. Reuse installed PNGs under assets/Topdown Shooter/PNG/Tiles; no duplicate assets included.
- Add independent BarrierBlocks brush, size 1–128 world pixels, continuous square strokes, right-button eraser, per-stroke undo and editor visibility toggle. Barriers block movement and shots, are not rendered in gameplay and are considered by AI navigation when observed. 65,535 rectangles maximum; dense maps need performance testing.
- Map format v14, LAN protocol 51. Tested overlapping positions, serialization/resize, canopy/surface mechanics, barriers, explosive chains and loot, linked destruction, three-peer LAN map transfer, commander AI, 12-player lockstep and LAN discovery/lobby. Native graphical editor, actual sprite alpha rendering and large-map performance remain unverified; raylib dependency unavailable in test environment.

## 0.2.50 - Editor Workshop
- Add equal editor sidebars, central viewport, larger category tabs, 20-item palette pages, persistent right inspector and right-click deletion by layer.
- Add Ctrl multi-selection, marquee selection, drag previews and atomic group movement, batch inspector edits, 64/32 placement grid and independent creator/map drafts.
- Add reusable custom assemblies with explicit terrain components, ghost previews, conflict validation, independent link IDs and a Custom palette. Retain one object anchor per 64 px cell; no new flattened sprite assets.
- Persist link groups and prefab terrain in map v13; propagate links across props, completed buildings and units. Preserve protected construction sites, normal wrecks and neutral rebuild platforms. Sync new map fields via LAN protocol 50.
- Limit simultaneous weapon voices per source, stop source voices at death and balance one-shot audio gain to mitigate possible clipping. Keep user volume settings.
- Headless model, projectile/group destruction, LAN transfer, AI, lobby and 12-player regression tests passed. Editor/audio syntax checked against temporary raylib declarations; native rendering and audio reproduction remain unverified.

## 0.2.49 - Tactical Commander AI
- Replace globally omniscient lobby bot targeting with per-team sensor observations, memory, exploration, weighted goals, approximate sound reports and allied/HQ distress. Host-only planning, normal validated simulation commands and LAN lockstep.
- Add size-aware A* routing on observed obstacles, local avoidance, stuck recovery, observed target leading, capture/construction, repair, salvage, sentry usage, vehicle mount/dismount and HQ resupply. Expand AI types to Infantry, Armor, Defense, Balanced, Aggressive, Engineer, Economic. Map-placed units use local vision and normal tank movement, not the full commander planner.
- Provisional health/damage balance: stronger tanks, infantry, turrets and androids; differentiated armor damage, stronger anti-tank weapons, lower small-arms damage to buildings, consistent human/AI tank weapon ranges and speed. Keep HQ at 5000 HP. Add paid HQ reload for completely empty main weapons.
- Shared sight radii in vision.hpp; larger camera view (85% default, 45–180% range); retain 300 px HQ spawn radius. No assets, maps or UI theme changed. Retain text input hotfix.
- LAN protocol 49; use one protocol constant for TCP and UDP discovery. Map format v12 unchanged.
- Headless tests for observation, combat reports, route/capture/build, LAN map downloads/combat, lobby discovery and 12-player capacity. Native raylib/Windows graphics, multi-PC LAN, full match strategy and balance still need playtesting.

## 0.2.48 - Text input hotfix
- Remove the appended visual pipe caret from commander name, lobby chat and direct-IP text fields; retain focus outline and keyboard editing. No network, settings or asset changes.

## 0.2.48 - Commander Lobby & LAN Discovery
- Extend the shared Black & Orange theme across UI chrome, semantic colors, selection outlines, modal opacity, skin geometry and hover/press metrics. Center the main menu and show the active theme in Display settings; future theme variants are not selectable yet.
- Replace standalone Training menu entry with Host LAN / Singleplayer - Game. Add saved 10-character commander profile (settings v7, legacy migration), read-only join name, unique two-digit suffixes for duplicate joiners, and match callsigns in the 12-player scoreboard.
- Add singleplayer toggle, per-empty-slot lock/unlock, AI add/remove/type/team assignment and always-ready AI. Use the same host simulation for local and LAN, with basic infantry, armor and defense bot input policies. Pause local play only. Maximum 12 players, 2–4 map teams; editor owner picker T1–T4.
- Default random spawn allocation at match start, hide team colors in preview until then, preserve chosen player colors; optional manual assignment in host settings. Reject unavailable extra colors after the map team limit is reached.
- Add nonblocking UDP LAN discovery, host browser with occupied/free slots, measured discovery RTT and map/game details; retain direct IPv4 join. TCP 27643, UDP 27644, protocol 48. Map format v12 unchanged.
- Headless TCP/UDP loopback tests passed: existing map download/combat regression, 12-player capacity, mixed human/AI lobby, locked slots, duplicate names, four-team cap, random spawn allocation, discovery and solo match. Settings name round-trip and v6 migration passed. Native Windows/raylib rendering and cross-PC networking still require verification. AI has no advanced pathfinding or strategic planning. No assets changed.

## 0.2.47 - Black & Orange UI
- Apply the exact user-selected base palette to the shared Kenney theme and LAN lobby: background #18191C, panels #353438, integrated headers #A94E27, edges #776A60, rows #262529, text #F9F4EB, muted text #C2B9AE, standard buttons #5D5651, Ready #328C5E, Start #D87B2B, Download #398DAD, hover #FFA459 at 45% strength. Preserve sprite shading, alpha and nine-patch geometry.
- Centralise palette constants in ui_theme.hpp; retain action button hue during hover, keep status and team colors distinct, and align shared menu/HUD outlines and text. Keep Kenney Future and existing layout.
- UI-only change: LAN protocol 46, 12-player capacity, map format v12 and gameplay unchanged. Native graphics not verified.

## 0.2.46 - Warm Command Lobby / 12 players
- Rework the shared Kenney UI colors: warm bronze title areas, warm steel-grey panel surfaces, distinct green/blue/amber actions, stronger hover glow, pressed button depth and focus outlines. Preserve Kenney Future, icons, cursor and sounds.
- Draw each lobby window from a complete Kenney large-header panel, with its title band integrated via an asymmetric nine-patch. Use rounded gloss textures for actual progress bars, not separators. Use alternating roster backgrounds, shorter upper panels, wider/taller chat with adaptive visible line count and mouse-wheel history, and a separate match control panel.
- Increase LAN capacity to 12 total (host + 11 clients), using the shared map/player capacity in roster storage and packet validation. Reject excess connections. Bump LAN protocol to 46, retain map format v12 and 14 color choices.
- Actual loopback tests: 12 connected players, reject player 13, ready/start, 12 deployments, 65 synchronized ticks; existing three-player map download/chat/settings/combat regression passed. Changed UI/network/map/application translation units passed warning-as-error C++17 syntax checks with temporary raylib declarations. Native graphical rendering and multi-PC play not verified.

## 0.2.45 - Kenney UI Theme
- Introduce a shared dark Kenney skin for the lobby, menus, editor, HUD and deployment. Use actual nine-sliced Kenney panel and button sprites, gloss progress bars, ready checkboxes and existing icons. Remove opaque rectangular overrides in the lobby.
- Centralise all font drawing and measurement around the user-supplied Kenney Future font, with fallback if missing. Add the Kenney pointer and UI click/switch sounds; respect master volume and mute.
- Keep existing gameplay, map format and LAN protocol 44 unchanged. Modified C++ translation units syntax-checked with temporary raylib declarations; native raylib visuals/audio not verified.

## 0.2.44 - LAN Command Lobby
- Replace the small text lobby with a full-screen dark sci-fi command interface using existing Kenney UI panels, actual map and unit sprites, and 15 provided Kenney CC0 game icons in `assets/Lobby/`.
- Show eight slots with player names, color-only team selection, measured RTT, map status/progress and readiness. Add host-relayed lobby chat and editable display names.
- Advertise map metadata/content hash before any data; detect matching local maps, lock missing-map preview and Ready until explicit Download Map, acknowledge bounded chunks, validate and save the complete map under a safe hash-based filename. Reuse cached maps and reset stale transfer/readiness on map changes. Share the editor custom map directory with a writable packaged-build fallback. Keep map format v12.
- Add separate host Game Settings dialog with editable starting resources, visual fog-of-war, manual spawn-color swaps and random spawn assignments. Applying settings keeps player colors, resets readiness, and synchronizes match options. Start references the verified map; preserve existing HQ deployment, gameplay lockstep and checksums. LAN protocol 44 is incompatible with 43.
- Three-peer real TCP headless regression test passed (download/cache/progress, map change, chat, ping, settings, team colors, gameplay synchronization, disconnect). Changed core and new UI syntax checks passed with warnings as errors; UI checked with temporary raylib declarations only. Native Windows/raylib rendering and multi-PC play still unverified.

## 0.2.43 - HQ deployment and LAN match foundation
- Expand deployment to infantry plus optional tank with atomic shared-resource debit, driver eligibility, full collider validation and conservative safe separation inside the 300 px operational HQ radius. No separate spawn platform or new assets. Living infantry can redeploy at nearby HQs; occupied vehicles must be exited first. Initial undeployed placeholders are not living units.
- Add rebindable F5 Deployment (settings v6 migration), combined costs and class/vehicle stats. HQ inspection shows deployment access and active bonuses. Main Buildings produce 5 CR/s each with the existing five-stack cap.
- Add nonblocking TCP host/join lobby (up to 8 players, port 27643), saved-map selection/transfer, logical team-to-color permutation, random colors, readiness and deterministic shared match initialization. Host orders validated requests and fixed 60 Hz simulation frames; clients replay them. Add periodic state checksums and disconnect handling; no automatic recovery, late join or Internet hosting. No local pause or simulated passenger controls in LAN matches.
- Keep existing single raylib CMake target, map v12, scenery ownership cleanup, building/defense gameplay and assets. Link Winsock on Windows. Include a headless TCP smoke test; core warning-as-error build, three-player loopback and settings migration tests passed. Graphical syntax checked with temporary raylib declarations; native Windows/raylib build, actual visual layout, sprite-mask runtime and multi-PC play not verified.

## 0.2.42a - Editor ownership cleanup
- Show N/T labels and owner controls only for units, buildings, platforms and defenses. Ignore legacy owner assignments on scenery without changing map format, sprites or collision.
- Targeted map/ownership tests; native editor rendering not tested.

## 0.2.42 - Numbered teams, neutral defenses and match victory
- Increase HQ spawn radius to 300 and HQ health to 5000.
- Move static defenses to Bases, add three neutral-by-default turret platforms and neutral captureable defenses. Captured defenses keep ownership; sentries disappear on destruction, while turrets restore their neutral build platform. Retain class-deployed sentries, construction immunity and existing energy boosts.
- Derive neutral art and concrete turret platforms once from installed sprites, preserving alpha; share the turret body collider. No new PNGs or changed existing assets required.
- Separate stable logical team IDs from color presentation, add editor N/T1–T14 labels and neutral previews, map v12 and v11 owner migration. Prepare validated team-color mapping for a future lobby; no actual lobby.
- Require HQs for participating teams in normal matches. End the match when only one team remains after HQ and combat-unit elimination; support draw and result screen. Add limited AI structure targeting.
- Core C++17 regression tests and mock-raylib syntax checks passed; native Windows/raylib rendering unverified. No changed maps or GitHub writes.

## 0.2.41 - Strategic capture, construction and HQ deployment
- Add neutral platform variants in Retina and Default size, preserving building alpha masks; editor Bases palette defaults platforms to Neutral and permits explicit ownership. Prebuilt team structures start operational at full health.
- Add validated capture, contested progress, atomic build costs, invulnerable non-cancellable construction, progress rendering, enemy projectile damage and neutral platform restoration on destruction. Only completed structures contribute effects.
- Centralize provisional parameters in structure_specs.hpp; cap numerical effects at five per team per structure type. Energy boosts respawn and turret fire rate by 20% per plant, up to 100%; refinery movement bonus and all income/healing effects stack.
- Replace old spawn markers with operational team Main Buildings, 220-pixel safe spawn search and visible team-colored spawn circles. Require two HQ teams for normal matches, one for training/playtest. Map v11 preserves object IDs and drops legacy spawn markers on import. Existing editor maps need team HQs before play.
- Keep existing colored assets, resource stockpile, infantry/vehicle combat and Engineer unit repair. New optional live deployment menu, upgrades, LAN and victory rules remain pending.
- Linked C++17 simulation tests, neutral PNG alpha validation and all-translation-unit warning-as-error syntax checks (temporary raylib declarations) passed; native Windows/raylib rendering remains unverified.

## 0.2.40 - Structure scale, mounting and concrete platforms
- Double the world-space size of all eight RTS Sci-fi buildings and matching platforms, preserving native PNG size and editor scale percentages. Expand collision search and spawn search to accommodate the larger footprint.
- Mount the separate radar antenna on the white roof rectangle using the original sprite coordinates and a uniform 60% overlay scale. Apply the same transform in the world, editor and placement preview. Keep the antenna above units and outside collision masks.
- Rebuild all eight platform textures as neutral concrete slabs with bevels, panel joints, anchoring sockets and team-color details, in all 14 team colors and both resolutions. Preserve exact original Retina alpha channels; each platform shares the corresponding building's CPU collision mask.
- Fix missing CPU mask registration, prevent empty platforms from granting building benefits, apply the existing energy-plant fire-rate bonus to actual stationary defense turrets, and preserve removal of old building IDs when importing map v7–v9. No changes to v10 object IDs or resource balance.
- Core linked tests and all-translation-unit warning-as-error syntax checks passed (temporary raylib declarations for graphics). Native graphical build/runtime not tested.

## 0.2.39 - RTS Sci-fi structures foundation
- Add eight new strategic RTS Sci-fi building types plus eight matching colored build-platform objects: Radar Station (04), Oil Refinery (05), Vehicle Repair Center (06), Hospital (07), Electronics Plant (08), Metal Processing Plant (09), Main Building (10) and Energy Plant (11). Keep the antenna (12) as a separate colored overlay rendered above units on the Radar Station only.
- Generate the new RTS Sci-fi structure and platform textures in all 14 existing team-color folders and load them directly from a new `assets/RTS Sci-fi/PNG/.../colors/<team>/` path.
- Extend the editor object palette so appended non-combat objects still appear under Props, with correct team-colored thumbnails.
- Use team-owned Main Buildings as respawn reference points, with safe ring-based placement around the building and automatic fallback to the original spawn slot if no Main Building exists.
- Add passive structure effects: Radar Station unlocks minimap/tactical map; Metal/Electronics/Oil buildings generate passive Metal/Electronics/Fuel income; Hospital and Vehicle Repair Center provide 1% passive regeneration and 2% in-range support regeneration; Oil Refinery gives vehicles +10% speed; Energy Plant speeds respawns up by 50% and gives defense turrets +50% fire rate.
- Preserve map format v10 and existing spawn slots; old maps still load. Native Windows/raylib runtime not verified in this environment.

## 0.2.38 - Building system reset
- Remove all strategic building, construction site and resource node types, textures, animation handling, building collision and damage state, production, capture, services, passive building income and related UI/AI logic.
- Keep tank and infantry combat, defense turrets, Engineer unit repair with Metal cost, resource stockpiles, deployment and salvage, fog, audio and effects.
- Replace production.cpp with repair.cpp; remove building_menu.cpp/.hpp and their CMake entries.
- Keep the two-team spawn template without buildings and match validation without required sites.
- Map v10 removes the site field; legacy v7–v9 maps clear removed object IDs 48–60 without altering other object IDs, terrain or spawn data. Older map formats remain supported.
- Settings v5 migrates existing v1–v4 bindings, drops production/construction controls and preserves the fog test key.
- Core linked tests and all-translation-unit syntax checks passed (temporary raylib declarations for graphics); native Windows/raylib build not tested. No assets, maps or GitHub changes included.

## 0.2.37a - Metal mine & smelter animation pass
- Reworked the Metal Mine & Smelter resource node with a full building base sprite instead of the earlier partial pieces.
- Added separate in-game animation layers for the excavator crane, ore conveyor, vent flaps, furnace window and hot chimney stacks.
- Placed the excavator on the central pedestal so it digs from the ore pit and swings toward the conveyor path.
- Kept the new node compatible with the independent resource-node object system from v0.2.37.

## 0.2.37 - Resource node correction
- Restore complete resource facility bases and separately registered animation overlays; use a fixed 512 × 512 canvas and larger 160–176 world-pixel footprints.
- Add four independent node IDs, a Resource Nodes palette with complete thumbnails, and independent rotation; migrate legacy v8 rotation-coded resource nodes to map format v9.
- Preserve resource-specific income, capture contesting and fog memory; adapt capture distance to the footprint and validate node placement.
- Keep sandbox resources at 10,000 each, and regular match stock unchanged. Update version and documentation; retain existing other building textures.
- Linked C++17 simulation/map tests passed; visual asset composites checked. Native graphics and Windows runtime not tested.

## 0.2.36a - Building art fixes
- Fix the refreshed strategic building textures so they render at the correct scale without huge transparent margins.
- Remove the accidental extra command-center radar dish overlay.
- Rebuild the construction pad and crane overlays with a more stable composition.
- Rebuild the four strategic resource node assets with corrected scale and cleaner animation frames.

## 0.2.36 - Building art refresh and strategic resource nodes
- Replace the Command Center, Power Plant, Repair Facility and Hospital art with new consistent sci-fi building sprites.
- Replace the construction platform art and add animated crane overlay frames during active construction.
- Add four dedicated capturable resource node visuals and income types: Credits, Metal, Electronics and Fuel.
- Make editor playtests and training maps start with 10 000 of every resource for faster testing; normal matches keep the regular starting stockpile.
- Add asset loading fallback so building art can use a shared base folder without duplicating all 14 team variant folders.
- Keep the existing strategic-building logic and map format intact; only changed and new files are included in this ZIP.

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


