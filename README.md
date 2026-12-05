# Annihilation Protocol v0.2.57 — Fire Asset Fix

## Current release

Install over v0.2.56, retaining the existing assets, maps, custom objects and settings. Map format remains 16; LAN protocol is 56 because the weapon simulation changed.

The specialist weapons now emit travelling pulses rather than instant full-length traces. The microwave stream has a width derived from `specialBarrel5_outline` and its actual turret scale (32 × 52/76 × 1.08 = approximately 23.65 world pixels at 100% tank size). It starts immediately, travels at 720 world pixels/s, and has a range of 520 pixels (approximately 0.72 s to full reach). Successive pulses overlap in time while firing; the tail continues travelling after release. Linear distance falloff controls both the visual intensity and the effective damage, after armor modifiers, rounded to integer HP. The base damage at the muzzle remains 8 HP against infantry and 18 against armor. The flamethrower uses moving, expanding, tinted `fire_01` / `fire_02` textures and existing smoke frames; its stream travels at 310 pixels/s with the existing 180-pixel range and 0.12 s pulse interval. The existing microwave 0.16 s pulse interval, ammunition, costs and HP remain unchanged. Both still respect solid cover, BarrierBlocks and the one-hit-per-target-per-pulse rule. There is no lingering burn damage or EMP effect. The two original fire PNGs are included in the update. If either is missing or fails to load, the renderer uses the existing muzzle/fire texture as a fallback.

Headless C++ tests verify delayed contact, barrel-width geometry, decreasing damage with distance, range, barrier blocking, continuous stream coverage, pulse cleanup and TCP synchronization. The projectile renderer was syntax-checked with temporary raylib declarations; the actual visual effect has not been tested in a native raylib window.

### Custom Object Editing (v0.2.55)

Install over v0.2.54 and preserve assets, maps, custom object files, settings and .git. Map format 16 and LAN protocol 55 retain a separate editor-only prefab ID for each placed custom object, its terrain tiles and BarrierBlocks. These IDs are independent of gameplay destruction links. Existing maps and custom object definitions can still be loaded; old placed compositions were flattened without an ID, so re-stamp them from the Custom library or select their loose object parts and use **Group selected objects**. The latter does not automatically recover old terrain or BarrierBlocks.

Click a component of a grouped Custom Object to select the whole instance. Drag to move all components (or use Move custom object), including its terrain and barriers. Object-only and barrier-only groups support free movement with Object Snap off; groups containing actual terrain tiles move in 64-pixel steps to keep terrain grid-aligned. Moving/deleting owned terrain resets its previous cells to grass; existing ungrouped destination terrain is replaced as with ordinary prefab placement, and terrain owned by a different prefab is protected. Ctrl+C/V copies the selected instance with independent prefab and destruction-link IDs. The Inspector supports owner, applicable scenery collision/surface/concealment/explosion/loot settings, tank control, component rotation and component size (not a whole-composition rotation or resize), destruction links, ungroup and delete. Mixed group settings apply to eligible components, not to terrain or BarrierBlocks. Changes are undoable. Native raylib mouse interactions/rendering were not tested; the full editor passed syntax checking against temporary declarations. Headless C++ prefab, map, editor-layer, specialist and three-peer LAN regressions passed, including persistent prefab IDs during map transfer.

### Specialist Tanks (v0.2.54)

Install over v0.2.53. Preserve all existing assets, maps, settings and .git. This update adds two specialist tank models to the existing Tank hierarchy, the deployment menu and editor Units palette. Both use the installed team-colored Kenney hulls and barrels, with the same collider and movement as their corresponding medium/heavy chassis. New map IDs 591 and 592 are appended without shifting existing assets; saves use map format 15 and load older maps. All LAN peers must use protocol 54.

| Tank | Hull | Barrel | HP | Range from muzzle | Damage per pulse |
|---|---|---|---:|---:|---:|
| Flamethrower | Medium | specialBarrel7_outline | 460 | 180 | 14 infantry / 3 armor |
| Microwave | Heavy | specialBarrel5_outline | 700 | 340 | 8 infantry / 18 armor |

Flamethrower: 44-degree cone, 0.12 s pulse interval, 50 loaded / 150 reserve, 2.4 s reload; cost 110 credits, 25 metal, 5 electronics, 20 oil. Microwave: 72 px wide parallel beam, 0.16 s pulse interval, 40 loaded / 120 reserve, 2.8 s reload; cost 170 credits, 45 metal, 30 electronics, 15 oil. Both are held-fire weapons using nine collision-tested rays per pulse, with at most one hit per target per pulse and no splash or lingering damage. Existing solid cover and BarrierBlocks stop the rays; existing friendly-fire rules remain. Armor damage includes defense turrets and heavy androids. Values are provisional.

Light tank now uses specialBarrel2_outline, Medium uses specialBarrel3_outline, Heavy uses specialBarrel6_outline. Barrel dimensions and muzzle layout are updated. Mammoth main and MAG remain unchanged. All five named Retina barrels exist in the 14 team-color asset folders. No new PNGs or sounds are needed. Beam effects are drawn in code; temporary firing sounds reuse existing Sci-Fi Sounds, not dedicated flame/microwave recordings. The AI Armor deployment preference includes both specialist vehicles. Headless C++17 simulation and TCP tests passed, including map roundtrip, beam damage, barrier interception and synchronized specialist deployments; existing editor, commander AI and LAN smoke regressions passed. Native raylib build and visual/audio quality are not verified (raylib unavailable locally, dependency host DNS resolution failed).

### Settings Background (v0.2.53)

Install over v0.2.52. The shared UI Skin now draws the existing battlefield illustration behind the Settings screen as well, whether opened from the main menu or the in-game pause menu. All three settings tabs retain their existing layout and controls. The texture is reused without an additional load; aspect-ratio-preserving cover scaling and fallback remain unchanged. No new assets, map or LAN protocol changes. Native graphical rendering was not tested.

### Main Menu Background (v0.2.52)

Install over v0.2.51 by extracting the update into the project root. The supplied battlefield illustration is loaded once by the shared UI Skin, drawn behind the main menu, and center-cropped to fill the window without distortion. Missing or invalid background images fall back to the existing theme background. The original PNG is included at `assets/UITheme/main_menu_background.png`. Preserve all other assets and maps. Rebuild the project. LAN protocol 51 and map format 14 remain unchanged. Native graphical rendering was not tested.

### Free Placement & BarrierBlocks (v0.2.51)

Install over v0.2.50: extract into the project root and overwrite source files, CMakeLists.txt, README and CHANGELOG. Preserve existing assets, maps, settings and .git. Clean and rebuild. All LAN peers require protocol 51. Existing maps load; new saves use v14. The existing Topdown Shooter asset directory (524 PNGs in PNG/Tiles) must be present. No new asset files are included.

- Keep 64/32 px grid and independent object snapping; free placement/movement at one world-pixel resolution for props, bases, units and custom object parts. Terrain remains grid-aligned. Allow 16 object anchors per original tile, including overlapping objects; Alt-click cycles overlapping selections. Custom assemblies preserve offsets, link groups and barrier rectangles.
- Inspector gives scenery exactly one effective movement mode: Walk under (optional 45% canopy opacity when friendly units are underneath), Walk on top (sticky: 55% speed; slippery: velocity smoothing for player-controlled and commander units), or Block (optional explosion, one resource loot type/amount, indestructibility). Preserve existing unit/building rules and legacy map defaults. Conceal enemies under canopy from rendering, tactical markers and AI targeting; allied unit information remains available. This is concealment, not projectile immunity. Legacy props retain original behavior until edited.
- New explicit Block props use existing crate/barrel hit thresholds or 3 hits for generic scenery; explosions have up to 100 damage over a 96 px radius with falloff and cover checks, can chain to nearby explosive props. Indestructible props cannot be destroyed directly or by links. Loot defaults to off for new explicit objects.
- Add 524 Topdown Shooter tiles as terrain and as freely placeable props, stable numeric IDs from existing asset filenames. Reuse installed PNGs under assets/Topdown Shooter/PNG/Tiles; no duplicate assets included.
- Add independent BarrierBlocks brush, size 1–128 world pixels, continuous square strokes, right-button eraser, per-stroke undo and editor visibility toggle. Barriers block movement and shots, are not rendered in gameplay and are considered by AI navigation when observed. 65,535 rectangles maximum; dense maps need performance testing.
- Map format v14, LAN protocol 51. Tested overlapping positions, serialization/resize, canopy/surface mechanics, barriers, explosive chains and loot, linked destruction, three-peer LAN map transfer, commander AI, 12-player lockstep and LAN discovery/lobby. Native graphical editor, actual sprite alpha rendering and large-map performance remain unverified; raylib dependency unavailable in test environment.

### Previous release notes

### Editor Workshop (v0.2.50)

- Equal left asset palette and right inspector; the central map viewport fits the available space. Categories have larger buttons and 20 items per page. The right-click properties popup is retired. Right-click deletes the object under the cursor; on the Tiles tab it restores that background tile to grass. In the Object Creator it also clears the explicit terrain flag. Objects and terrain remain separate layers.
- Escape exits the placement tool. Select with left click; Ctrl+click toggles membership; Shift+drag (or drag from empty ground on an object layer) selects a rectangle. Drag an already selected object/tile to move the selection together. A move is applied atomically on release, with a translucent preview and a single undo action; an occupied destination or out-of-bounds destination is rejected for objects. Tile moves replace the destination terrain, without moving objects. Delete removes the selection; Ctrl+C/V still copies a single object; M retains click-to-move. Undo/redo remains Ctrl+Z/Y.
- The right inspector shows selected asset, position, size, rotation, ownership and eligible control/collision options. Rotate, resize, set owner, link/unlink and delete can act on multiple selected objects. Group link labels use L plus a local numeric ID; scenery without a link remains unlabeled. Linking existing groups merges them; unlinking removes selected members. Linked destruction propagates once, including map-placed units, destructible props and completed buildings; their ordinary wreck/platform rules apply. Construction platforms remain immune as before and are detached from a triggered group. Non-destructible scenery cannot trigger destruction on its own but is removed when a linked destructible member is destroyed.
- Grid 64/32 toggles the visual grid and placement/drag snap increment. Changing it does not change any existing positions, collision or terrain. Terrain stays 64 px. The existing map still supports one object anchor per original 64 px cell; the 32 px option is finer placement within that cell, not four independent object slots.
- Object Creator opens a separate draft tab with its own map, filename, and undo/redo history. Compose existing terrain and object assets, edit properties/link groups, and save a named reusable assembly in `maps/objects/` (or corresponding writable app-data folder). Grass may be painted explicitly; empty draft cells do not overwrite the target terrain. In Map Editor choose Custom, select the saved object and place its preview. Placement validates all object anchors and boundaries, then copies the constituent cells in one undoable operation. Each copy receives fresh link IDs; map and LAN transfers contain the expanded components, so peers do not need the creator file. A custom object is a reusable assembly of existing parts, not a new flattened PNG or single collider. After placement the parts remain editable; terrain and object moves remain separate.
- Audio: bound active weapon voices per source, stop that source's outstanding firing/reload voices on unit destruction, and scale concurrent one-shot volumes against a shared peak budget. Lower impact/explosion gains leave headroom for ambient loops. Master volume/mute settings remain intact. This is a mitigation for possible clipping/overlap, not a confirmed reproduction of the reported distortion.
- Tested compiled C++ headless: link-group destruction from a real projectile, v13 save/load, LAN transfer with new fields, 12-player lockstep, lobby features and commander AI. A temporary presentation-double harness tested multi-selection, atomic half-grid moves, tab draft preservation, explicit grass and fresh prefab link groups. Changed editor and audio code syntax checked using temporary raylib declarations. Native raylib graphics and actual sound output not tested (raylib unavailable; dependency download failed DNS). 

### Previous release notes

### Tactical Commander AI (v0.2.49)

- The host plans AI actions for both LAN and singleplayer. Each AI team has its own reconnaissance memory, refreshed about five times per second. It shares friendly positions/status and observed enemy contacts; unseen enemies are not tracked live. Last observed contacts expire after ten seconds. The existing radial fog-of-war sensor model is used, including the Phantom's 96 px camouflage reveal distance. Disabling visual fog does not grant bots omniscience. This is radial sensing, not wall-occluded vision; solid obstacles still block shots.
- Bots score competing goals using distance, threat, unit health/ammo, role, strategic value, allied requests and remembered exploration. They explore unknown/stale sectors, investigate approximate gunfire sectors (64 px quantization), respond to allied damage and HQ alerts, engage observed enemies, lead moving targets, collect visible salvage, capture discovered sites, purchase construction with team resources, and return to friendly HQs for resupply. Reports expire, and gunfire is only heard within an allied sensor's hearing radius (140 px suppressed, 420 normal, 620 explosive). These are simulation-time reports, independent of presentation/audio settings.
- A* navigation uses a 32 px grid, remembered obstacles and conservative collider clearance; local avoidance and replanning handle moving obstacles. Unreachable goals are temporarily deprioritized. Tanks turn/drive using the same model as players. AI can dismount for capture, enter eligible parked tanks, use sentries and repair friendly vehicles when equipped. No extra resources, damage, HP, spawn or visibility advantages are granted to bots. Map-placed autonomous units have local sensors and normal firing/movement rules but do not use the full lobby commander planner.
- Lobby AI types: Infantry, Armor, Defense, Balanced, Aggressive, Engineer, Economic. They share the same planner with different deployment and goal priorities. Independent difficulty levels, squad formations, advanced cover tactics and large-map performance tuning are not yet implemented. Bots can still get stuck in tight passages or make poor resource decisions.
- Balance is provisional: infantry 90–120 HP, tanks 280–1000 HP, defense turrets 300–480 HP, sentry 120 HP. Tank damage/range/interval now match for human and autonomous control, with differentiated armor damage. Rifle damage is 15 against infantry; bazooka direct hit is 115 base, 172 versus armor and 57 versus unarmored infantry. HQ HP remains 5000. Small arms deal one-third base damage to intact buildings. Tank mines deal 180 damage. All weapon/unit values are in `combat_units.hpp`, `turret_layout.hpp`, `weapon_balance.hpp` and `world.cpp`; structure values remain in `structure_specs.hpp`.
- Shared sensors: ordinary infantry 420 px, Phantom 480, tanks 520/550/610/650 depending on class, defenses max(340, weapon range + 35), owned buildings 300. Camera defaults to 85%, adjustable 45–180%; HQ spawn radius remains 300. Sensor values are centralized in `world/vision.hpp`.
- When the main weapon has no ammo remaining, press Reload inside a friendly operational HQ spawn radius to refill: 10 credits on foot, 20 credits + 2 metal in a tank. Normal magazine reloads remain free. Bots use the same command. Existing redeployment rules remain unchanged. No new assets or map format changes.

### Kenney UI theme

- Text input hotfix: focused name, lobby chat and IPv4 fields no longer append a visible pipe caret. The focus outline and editing controls are unchanged.

- One shared skin supplies the bevelled Kenney panels, button states, colour-coded lobby actions, fields, progress bars, ready checkboxes and cursor. The user-selected Black & Orange palette uses charcoal bodies, burnt-orange title areas, neutral warm-grey edges and distinct green/orange/blue actions. Original Kenney bevels and transparency are preserved. Palette, semantic UI colors, skin directory, nine-patch insets, button press offset, glow radius and modal opacity are centralized in `src/ui/ui_theme.hpp`; the shared rendering, font and sound implementation is `src/ui/ui_skin.*`. The PNGs contain matching base face colors. Settings > Display shows the active theme; selecting alternate themes at runtime is not yet implemented. Future themes need matching texture sets and a runtime selection/reload mechanism. Normal buttons keep their own color when hovered, with orange glow (`#FFA459`, strength 45%). The header artwork is used as a single complete nine-sliced window with a fixed-height title region, not as a separate narrow strip. Progress bars preserve the rounded ends. Buttons have orange hover outlines/glow, a depressed click state and existing UI sounds. The lobby allocates about 27% of the window height to the bottom chat/control area; chat displays more lines and supports wheel scrolling. The existing map preview and Kenney lobby icons are preserved.
- All game text uses `UI::drawText` / `UI::measureText` (including labels), with one shared Kenney Future font loaded at startup, and freed before the graphics device closes. ASCII and Latin-1 glyphs are requested. Font paths searched: `assets/UI Pack - Sci-fi/Font/Kenney Future.ttf`, `assets/UI Pack/Font/Kenney Future.ttf`, `assets/UITheme/Kenney Future.ttf`. If none exists, extract the font from your original `UIPack.zip` to one of these paths. The update does not duplicate the font file. If missing, the game logs a warning and uses raylib’s default font.
- UI click and switch sounds use the existing Master volume and mute settings. The Kenney pointer replaces the system cursor within the game window; the gameplay aiming reticle is unchanged.
- Maximum LAN players is 12 including the host, with 11 peer sockets and a shared capacity for map validation, player roster and network messages. All 14 team colors remain available, subject to the selected map. Full lobbies reject extra connections. Match maps require 2–4 teams with an HQ each, and 12 player slots at most. The editor cycles new team ownership through T1–T4 or neutral where permitted. Old sparse logical IDs remain readable; maps with more than four distinct HQ teams must be edited before hosting. Native raylib graphics and audio still require testing on the target machine.

### HQ deployment (no spawn platforms)

- Initial deployment and respawn take place only within 300 world pixels of an operational friendly Main Building. The search tries free positions at all friendly HQs. A living player can open the same menu using F5 (rebindable), or the Deployment button when inspecting a friendly HQ, while on foot within an HQ radius. Voluntary deployment stays in a nearby HQ area rather than teleporting across the map. Exit an existing vehicle first; it remains parked. No refunds for replaced equipment. A dead player without an operational HQ must wait for one to be rebuilt; there is no off-map fallback.
- Pick an infantry class and optionally a tank. Crewman and Engineer can buy a vehicle and enter its driver seat immediately; other classes can only deploy on foot. The full combined cost is checked before any entity, ammunition or resource state is changed. The host checks ownership, class, available stock, respawn delay, and position. Failure leaves the previous unit and stock intact. Free classes can be reselected for free for this first balance pass.
- Safe spawn positions are sampled at 12-pixel ring increments with approximately 12-pixel angular spacing, up to 300. Check actual sprite-mask collisions and a conservative clearance circle, including map boundaries, solid objects and all living present units, even non-solid units. Extra clearance is 20 px for tanks and 10 px for infantry (20 px against a tank), and hostile active mines are avoided for vehicles. Blocked areas are rejected; retry after space becomes free. Initial menu placeholders are not alive combat units.

| Tank | Credits | Metal | Electronics | Oil |
|---|---:|---:|---:|---:|
| Light | 50 | 10 | 0 | 5 |
| Medium | 75 | 20 | 5 | 10 |
| Heavy | 125 | 40 | 10 | 15 |
| Mammoth | 200 | 60 | 25 | 25 |

Infantry costs are unchanged; see `src/players/deployment.hpp` for all costs. The Main Building provides 5 credits/s per operational HQ, capped at five stacks (25/s); other bonuses remain unchanged. Friendly building inspection shows HP, team stacks, active effects and the HQ spawn radius. Settings v7 adds the persistent commander name; the previous deployment binding is preserved.

### Commander profile and unified lobby

1. Set your name in the centered main menu under Welcome back Commander. Up to 10 ASCII letters, digits, spaces, `_` or `-` are accepted; a blank name becomes Player. The profile is saved in `settings.cfg` version 7 on the normal settings save/exit. Join LAN displays this name read-only. The host gives later duplicate names a unique random two-digit suffix (10–99), without changing the saved name. Match names are synchronized and displayed in the scoreboard.
2. Choose **Host LAN / Singleplayer - Game**. This opens the common lobby. Enable Singleplayer to close the LAN listener and stop discovery; no remote clients can join. Switching to singleplayer requires all remote clients to leave first. If the LAN port cannot be bound, local play is still available. Disable Singleplayer to listen again. Both modes use the same competitive simulation, HQ deployment, economy and victory rules. The local pause menu stops singleplayer simulation; LAN matches continue.
3. For each unused slot except the host, use Lock/Unlock or Add AI. Click an AI type to cycle Infantry, Armor, Defense, Balanced, Aggressive, Engineer, Economic; click its color to assign its team; Remove returns the slot to open. AI is always ready and has the map. All map teams need at least one human or AI participant to start, with 12 total occupied slots maximum. Empty/locked slots do not block starting.
4. Click **Join LAN Game** to browse the local IPv4 network. The browser sends UDP discovery probes on 27644 and receives host name, map name, active team count, occupied/free slots and actual probe RTT. Select a host to inspect game type and map details; click Join Host. Direct IPv4 joining is still supported (TCP 27643; same-PC test 127.0.0.1). On Windows allow TCP 27643 and UDP 27644 for private networks. Automatic discovery depends on the network permitting UDP broadcast; use direct IP when broadcast is blocked.
5. The host selects the map with the battlefield arrows. Map metadata and checksum are sent first. A matching local map is recognized by content; otherwise Download Map transfers verified 16 KiB chunks with acknowledgements and progress, saving a safe content-hash-based file (`lan_<hex>.json`). Preview and Ready are locked until installed. Map changes invalidate downloads and readiness; cached maps are reused.
6. Players choose colors, not logical team numbers. Same color means allies. There are 14 possible colors, but only 2, 3 or 4 simultaneous teams depending on the selected map. New colors can occupy free map teams only; when all teams are occupied, additional players must join one of the chosen colors. By default the preview renders all team-owned objects and HQ markers neutrally. The host shuffles the actual color-to-spawn mapping only when the match starts and preserves each player's chosen color. In Game Settings disable Random Spawns for manual assignment; click a numbered spawn to swap its color with the next. Settings also synchronize starting resources and visual fog of war. Changing map or settings resets readiness.
7. Human players must be ready, and clients must have the verified map. Start Match begins the same host-ordered 60 Hz simulation for both local and LAN games. Bots are generated only by the host and their validated inputs are replicated in the same frames. Periodic checksums detect desync. The HQ spawn radius remains 300; no extra spawn platforms.

Networking uses nonblocking TCP in `src/network/tcp.*` and host-ordered deterministic replication in `src/network/lan.*`, with UDP discovery in `tcp.*`. Trusted-LAN model, not an Internet-grade anti-cheat. No late join, automatic reconnect, migration, independent dedicated server or snapshot recovery; a disconnected human client ends an unfinished LAN match. The actual graphical Windows build and separate-PC discovery have not been verified here.

### Verification and limitations

- `tests/commander_ai.cpp`: headless regression for hidden enemy units/structures, audible gunfire outside sight, real combat damage reports, pathfinding around barricades, neutral plant capture/construction, and equal tank weapon ranges. Uses geometry fallback, not graphical sprite masks.

- `tests/lan_smoke.cpp`: compiled and passed with three actual loopback TCP peers; explicit map transfer, cache, readiness, chat, settings, deployments, combat and disconnect regression.
- `tests/lan_capacity.cpp`: compiled and passed with host + eleven loopback TCP clients, rejected thirteenth connection, 12 deployments and 65 lockstep ticks.
- `tests/lan_lobby_features.cpp`: compiled and passed with four-team map validation, rejection of a fifth map team, duplicate-name suffixes, actual UDP discovery (loopback/local broadcast), locked slots, map downloads, extra color rejection, random start preserving player colors, one host + four clients + AI synchronized over 90 ticks, and separate local singleplayer with two AI players.
- Settings v7 profile round-trip and v6 migration tested in a separate headless check.
- C++17 syntax checks use temporary raylib declarations; no native raylib SDK or Windows build available. Headless network/simulation tests use geometric collision fallback, not GPU-derived sprite masks. Visual layout, audio, Windows firewall and cross-PC LAN must be tested on the target machines. The tests folder remains optional and is not included in the game target.

---

# Previous release: v0.2.42a — Editor ownership cleanup

### Previous installation (historical)

Install this ownership fix over v0.2.42. Extract in the project root and overwrite the included source and documentation files. Keep all existing assets and maps; no manual deletion required. Clean and rebuild. No GitHub writes.

### Map ownership and editor

The map stores logical teams T1–T14 or N (neutral), never a chosen lobby color. Map format v12 stores N as 0 and T1–T14 as 1–14; the loader migrates the existing v11 owner indices to the same team numbers. The previous map IDs are unchanged, with three turret platform IDs appended. Editor team-related sprites are neutral-looking and show an owner label below units, buildings, platforms and defenses only. Scenery and terrain have no owner label or ownership control. Change an eligible placement brush owner with the toolbar, or an existing eligible object owner through right-click properties. Platforms and defenses default to N. Completed strategic buildings must have a team; use their neutral platforms for unowned sites. Units contains mobile units only; Bases contains the existing buildings and platforms, Gatling/Cannon/Rocket turret, Sentry gun and three turret platforms. Neutral is not a playable team. Neutral mobile units are inactive; a neutral tank is parked and may be entered by a driver. Team colors remain the previous default mapping for actual gameplay; `Vehicles::assignTeamColors` validates a future lobby color permutation. No lobby UI or networking yet.

### Defenses, spawning and victory

- Neutral sentry guns and neutral completed turrets are inactive until captured by deployed infantry on foot. Capture uses the existing 125 px radius, 6 seconds at one player, contested progress paused and multiple players accelerating it. A completed defense cannot change owner after capture. Neutral and hostile defenses can be damaged at any time, including while being captured; friendly fire remains disabled. Destroyed sentries disappear permanently, including preplaced or deployed sentries. The Assault class retains its existing single-sentry ability.
- A destroyed Gatling, Cannon or Rocket turret leaves its own neutral construction platform. Capture and pay to build it again. As with other buildings, construction is non-cancellable, invulnerable and not capturable. Neutral variants and concrete platforms are generated once at asset loading from the installed original sprites; the platform keeps the turret body alpha exactly, and both use the same collider. No new PNG files are required. Existing defense weapons, ammunition and energy bonus remain in use. AI can target an enemy completed structure when no enemy unit is detected nearby.
- Main Building HP is 5000; spawn radius is 300 world pixels. Normal matches require at least two HQ-owning teams; all participating combat/base teams must have an initial HQ. Training and editor playtest are unrestricted by victory rules. The last surviving team wins when all other teams have lost every HQ and every living combat unit (including parked tanks and defenses); other economic buildings do not count. A simultaneous elimination of all teams is a draw. Elimination is permanent for that match; the simulation stops at the result and the result screen allows returning to the editor. Without an operational HQ, players cannot respawn. Existing match and playtest spawn selection uses the logical team number.

| Defense platform | HP (built) | Capture (s) | Build (s) | Cost |
|---|---:|---:|---:|---|
| Gatling | 100 | 6 | 10 | 75 CR + 10 ME + 5 EL |
| Cannon | 150 | 6 | 12 | 100 CR + 20 ME + 5 EL |
| Rocket | 130 | 7 | 14 | 120 CR + 15 ME + 15 EL |

Balance values are provisional; see `src/world/structure_specs.hpp`. Linked C++17 tests verified neutral/contested capture, ownership, destruction, turret rebuilding, build immunity, victory and reset, map v12 round-trip and color mapping. All translation units were checked using temporary raylib declarations. Native graphical runtime and visual layout are not verified; test locally. LAN lobby, live deployment menu and upgrades remain pending.

## Historical release notes (not current installation or gameplay instructions)

### v0.2.40 — RTS Sci-fi structure refinements

This update builds on v0.2.39 and its warning fix. The eight RTS Sci-fi structures (04–11) and their matching construction platforms are twice as large in world space (128 × 128 canvas at 100%, formerly 64 × 64). The original texture canvas stays unchanged. Platforms use neutral concrete with team-colored markings in all 14 team colors. The platform and completed structure share an identical CPU alpha collision mask. The radar antenna (12) mounts on the white rectangle of structure 04, rotates with it and renders above tanks and infantry without its own collision. The editor uses the same transform, including the placement ghost.

Empty platforms are not operational buildings. The existing radar, resource, regeneration, speed and energy benefits apply to completed buildings only. Older map versions 7–9 discard the retired building IDs; existing v10 maps retain their objects and now display the larger footprint. Check spacing on existing maps. The spawn menu redesign, construction mechanics, building damage and upgrades remain outside this release.

### Installation

Back up the current v0.2.39 project. Extract the update ZIP into the project root and overwrite the included files. Keep all other assets, source files, maps and `.git/`. No files need to be deleted. Clean/rebuild to refresh copied textures in the build output.

### Verification and limitations

Verified all 224 generated platform alpha channels against the corresponding sprites, including all 112 Retina versions against the original Kenney source assets. Linked C++17 tests passed for doubled dimensions, collision equality across rotations, inactive platforms, radar/oil/income, large main-building spawn and legacy/current map loading. All C++ translation units passed warning-as-error syntax checks using temporary raylib declarations. A native graphical build and live visual game test were not possible in this environment. No GitHub changes.

### v0.2.38 — Building system reset

#### Release summary

Based on the user-supplied local v0.2.37 source archive (including later local changes), not a rollback to GitHub. All previously implemented strategic buildings, construction platforms and resource nodes have been removed from the active game. No replacement building system or assets are introduced yet.

- Removed building-specific textures, animations, masks, damage, service, capture, income, production, construction menus, key bindings and AI targets. The editor now exposes Tiles, Props and Units only.
- The economy stockpile, deployment costs, salvage pickups, Engineer repair beam for friendly vehicles/support units, tank and infantry combat, defense turrets, fog, audio, particles and Mammoth crew remain. There is temporarily no passive resource income from buildings or nodes. No resource balance changes were made.
- Match validation requires 2–8 spawn slots on at least two teams, with the existing spawn clearance checks; it no longer requires strategic sites. The Team template creates a two-team map with eight spawn slots and no buildings.
- Map format v10 removes the obsolete site field. Older maps (versions 1–9) remain readable; removed object IDs 48–60 are cleared on import from legacy maps, preserving terrain, spawn data and IDs 0–47. Save under a new name to preserve the original map. The original file is not changed by loading it.
- Settings format v5 omits the former F5/F9 actions and migrates older settings v1–v4 while retaining other bindings and audio/layout settings. F12 fog testing remains available.
- One C++17 CMake target; `world/production.cpp` is replaced by `world/repair.cpp`. No changes to GitHub.

#### Historical installation

Back up the current project. Replace the entire `src/` directory with the one in this archive (rather than merging the directories) and overwrite `CMakeLists.txt`, `README.md` and `CHANGELOG.md`. Keep `assets/` (except the already deleted building assets), `maps/` and `.git/`. If merging instead, manually delete `src/ui/building_menu.cpp`, `src/ui/building_menu.hpp`, and `src/world/production.cpp`. Remove stale generated build directories or use a new CMake build directory so old copied assets and object files do not survive. No maps or assets are shipped in this archive. Old `README.txt` and `UPDATE_NOTES.txt` from previous asset updates are obsolete and may be deleted.

#### Historical verification

Core C++17 compiled and linked with `-Wall -Wextra -Werror`. Headless checks passed for map v7–v9 import, v10 roundtrip, eight-slot team template and match launch, fog and Engineer vehicle repair (including Metal cost). Settings v1–v5 migration/roundtrip checked with temporary API declarations. All source translation units passed syntax checks against temporary raylib declarations; no actual raylib/Windows graphics build or runtime test was possible. User assets and maps were not supplied, so their contents cannot be validated here. Actual LAN support remains a future milestone.


## v0.2.37 — Resource node correction

Extract directly over v0.2.36a; keep the existing `assets`, maps and `.git` directory. Full source and only the four updated resource-node asset families are included. No changes were made to GitHub.

- **Editor:** new Resource Nodes category with four independent object IDs and complete thumbnails: Credit Exchange (56), Metal Mine & Smelter (57), Electronics Factory (58), Oil Derrick (59). Rotate normally through 0/90/180/270 degrees; rotation is no longer an economy setting. Editor placement checks the larger footprints against reserved sites, objects and map boundaries.
- **Art:** use the complete building base on a shared 512 × 512 transparent canvas with eight separate, registered overlays. Oil pump and excavator mounting feet use fixed anchors; credits hologram and electronics conveyor/scanner animate independently. Nominal footprint: 160 × 160 world pixels (metal 176 × 176). The previous artistic redesign of Command Center, Power Plant, Repair Facility and Hospital is not replaced in this release.
- **Economy:** each captured node produces only its own resource every five simulation seconds: 14 Credits, 6 Metal, 4 Electronics or 5 Fuel. Capture is still neutral at start, contested by living infantry and takes eight seconds. Range is now 40 world pixels from the footprint, and nodes remain non-solid as before. Fog and tactical map use the last observed owner for every node type.
- **Maps:** format v9 stores type and rotation independently. v8 maps using object 56 migrate the old rotation code to the corresponding type and reset rotation to zero. Earlier generic nodes with rotation zero become Credit Exchange; maps remain editable if larger footprints require rearrangement. Base template places one of each type. The eight required base sites per team and 2–8 spawn slots remain unchanged.
- **Testing:** training and playtest reset to 10,000 of each team resource; normal validated matches retain the normal starting stock. Core linked C++17 regression covers all 16 type/rotation combinations, capture, exclusive income, team ownership, fog memory, reset, map v8 migration, v9 roundtrip and base template validation. All 36 node PNGs checked and 32 composed animation frames visually inspected outside the game. Native raylib/Windows graphical runtime not tested.

## v0.2.35 — Strategic bases and resource control

Extract over v0.2.34, retaining the existing assets, maps, and `.git` directory. New assets only: five building families, a concrete construction pad, and a resource node. Old building assets are unchanged.

- **Fixed sites:** choose the Bldgs palette in the editor, select a team, then place the desired site. Right-click a site to select `Starts empty` or `Starts built`. A foot soldier within 80 world pixels of a friendly empty/destroyed footprint can hover it, click it (or use F9 while hovering), and select Construct in the sidebar. Resources are paid at construction start, never refunded on destruction; no cancel button. The 12-second job starts at 1 HP and adds the scheduled health growth, retaining combat damage. A completed building alone becomes operational. Occupied footprints block construction. Ruins remain for 25 seconds then fade over 5 seconds; an eligible site can be reused before the fade ends.
- **Power Plant:** no additional resource. Efficiency = 0.5 + 0.5 × HP/maxHP for a completed plant, 0.5 when the reserved plant is empty, building, or destroyed. The strongest completed plant determines efficiency if multiple plants exist. Legacy training maps without any plant retain 100% efficiency. Production, radar bonus, Command Center income, repair and hospital service use this multiplier. Construction duration is fixed. Fractional Command Center income is carried forward.
- **Resource control:** each neutral Resource Node is captured by uncontested infantry within 85 px over 8 seconds, then adds 10 Credits / 4 Metal / 2 Electronics / 3 Fuel per 5 seconds. An operational Command Center adds 5 / 2 / 1 / 1 per 5 seconds at full efficiency. Old passive factory income and building capture were removed. Resource nodes have no collision and start neutral regardless of editor team metadata.
- **Buildings:** Command Center, Power Plant, Vehicle Construction Plant, Android Barracks, Radar Station, Helipad, Repair Facility and Hospital. The latter two restore friendly living tanks / playable infantry within 160 px at up to 20 HP per second, scaled by efficiency and building health. Helipad is an operational placeholder; aircraft are not implemented. New artwork is procedural and simplified, with 14 team variants, four damage states, reusable animated ventilation or runway lights.
- **Maps:** format v8 appends a `buildSite` field to the existing cell fields. Older map versions 1–7 still load; incomplete draft maps can be saved and loaded. The editor offers Base template (two teams, eight slots, all eight site types, four neutral resource nodes, command centers initially built), active team selection, `MATCH VALID` / first validation error and a separate Match button. A match needs 2–8 unique spawn slots, at least two spawn teams, every building type reserved for each spawn team, and valid non-overlapping footprints and spawns. Playtest keeps the relaxed previous spawn validation and debug fog. Actual LAN hosting/joining and victory conditions are not implemented; Match is a validated local launch. Place AI units in the editor if opponents are needed for a local match.
- **Testing:** core C++17 warning-as-error syntax check, linked strategic base/map/resource tests and previous fog regression passed. All translation units also syntax-checked against temporary raylib API declarations. No native Windows/raylib build, actual rendering or playtest in this environment. Prices, timing and sprite appearance are provisional.

## v0.2.34 — Wreck memory and fog testing

Extract over v0.2.33. Full source only; keep all existing assets and maps.

- Local controlled unit visibility radius increased from 160 to 240 world pixels (+50%); ordinary allied halos and building/radar ranges are unchanged.
- Remember destroyed units only after they are actually observed. Last known wrecks are rendered under explored fog and on the tactical map/minimap. Living enemies are still hidden outside sensor range. Debug visibility does not reveal information into the persistent memory.
- Tank wrecks remain for 25 simulation seconds, then fade linearly over 5 seconds and disappear from world and maps. Entity records remain to preserve player/entity IDs; dead units are already excluded from combat and collision. Other destroyed units remain remembered until reset. Paused simulation does not advance the fade.
- F12 (configurable in Settings, Fog of War (test)) cycles normal fog, explored shading everywhere (unknown terrain visible, unobserved objects and enemies still hidden), and no fog (all objects/units visible). Training and editor playtest only. Reset restores normal fog. Configuration version 4 accepts existing v1–v3 bindings; if F12 was assigned previously, the new action uses an available letter key.

Verification: C++17 core sources compile with warnings as errors; linked combat and repair source/release regression tests pass. Tactical intel tests cover observed/hidden wrecks, fade and expiry, fog modes, no debug memory leakage, team/reset behavior. Native graphical and Windows builds not tested.

## v0.2.33 — Repair audio and radar alignment

Extract over v0.2.32, preserving existing assets, maps and `.git`. This archive includes the full source tree and only the four new repair sounds and the 112 changed radar dish PNGs with updated radar layout metadata. Map format, building collision, radar range, damage states, weapon balance and repair costs are unchanged.

- Repair audio: original mono 48 kHz PCM WAV start, looping energy hum, looping contact sparks and stop sounds under `assets/Annihilation Protocol Sounds/Repair/`. The loop is maintained per active Engineer using simulation beam source IDs, not restarted every frame. Contact volume fades according to whether the beam can repair; spatial volume and pan follow the source and target. Effects/master settings apply. Release, weapon switch and invalid source terminate the loop; pausing or leaving gameplay releases streams without a stop cue. Missing audio files are logged and do not prevent play.
- Radar: register all eight directional dish frames using the mounting ring (horizontal corrections up to 10 texture pixels). Add 12 pixels of horizontal padding on either side, keep the same world-scale artwork, and position the widened 198 × 248 frame at (214,40). The lower mounting ring is pixel-identical for every frame of a given team color. Retain the eight original directional poses and 150 ms frame interval; minor differences in the original dish shapes can still be visible. The building footprint and collision masks are unchanged.

Verification: linked core C++17 combat regression and repair source/release tests pass with warnings as errors. Mock-raylib audio lifecycle tests cover continuous playback, contact fade, release, pause, death, multiple sources and cleanup. All 112 radar frames have identical dimensions and verified fixed lower mounting rings per team. WAV samples checked for valid format and clipping. Native graphics/audio playback and Windows build not verified.

## v0.2.32 — Combat tuning and independent Mammoth barrels

Extract over v0.2.31, preserving assets, maps and `.git`. No texture or audio files changed; existing class IDs remain stable. The Crewman now uses the existing shotgun sprite and sound, with six shells, 24 reserve shells, 0.32 s between shots and 2 s reload. The Engineer uses the existing pistol sprite and sound (12 rounds, 48 reserve, 0.36 s interval, 1.1 s reload). Class abilities, health and movement are unchanged. Weapon 2 still selects the repair beam; repair rate, range and costs are unchanged. The animated beam uses layered pulsing light, a moving filament and impact sparks, without new assets.

| Tank | Minimum shot spacing | Reload per barrel |
|---|---:|---:|
| Light | 0.35 s | 0.35 s |
| Medium | 0.55 s | 0.55 s |
| Heavy | 0.85 s | 0.85 s |
| Mammoth | 0.16 s | 1.15 s |

The Mammoth starts with its left barrel and alternates only on successful fire; releasing fire does not reset the order or queue a second shot. Both barrels hold one round plus 24 reserve rounds each and reload independently. The next barrel must be ready before firing, even if the other is ready. Recoil, muzzle flashes, sound events and ammo expenditure are per shot. The HUD shows the next barrel and individual reload progress. Manual reload requests both barrels without interrupting existing reloads. The main cannon uses the existing heavy cannon single-shot sound instead of the old double-report sample; MAG is unchanged. AI uses the same firing logic. Balance is provisional.

Verification: linked C++17 simulation test covers class mappings, single click, release/repress, alternating muzzle positions, independent reload and recoil, six-shot magazine and differentiated reload times. Core compilation uses warnings as errors. Native raylib graphics/audio and Windows runtime not verified.

## v0.2.31 — Production, Engineering & Base Warfare

Extract over v0.2.30, keeping all existing assets, maps and `.git`. This archive includes the complete source tree and updated build/documentation files, with no changed or new assets. One C++17 CMake target and map format v7 remain unchanged. Runtime orders, capture progress and constructed buildings are reset with the battlefield, not saved to the original map.

- Engineer: select primary shotgun (1) or secondary repair beam (2) using the existing weapon/turret bindings. Hold fire to emit a 160-world-pixel beam, with up to 30 HP/s at 1 team Metal per 5 HP. Repairs friendly vehicles, androids, turrets and intact damaged buildings; the first physical obstacle blocks the beam. No ammunition or new audio sample is used. Repair does not resurrect wrecks.
- F5 (rebindable): open the nearby friendly production building menu on foot. Vehicle Plant produces the four tanks; Android Barracks produces Combat/Heavy Androids. At most four queued orders per building, one active order at a time. Full refund on manual cancellation; orders lost on destruction/capture are not refunded. Heavy damage pauses production. When ready, gates animate and units spawn outside the closed collision footprint; blocked exits wait. Tanks are unmanned and androids are AI-controlled.
- F9 (rebindable): Engineer construction menu for the three existing building types. Select, rotate and preview on the tile grid; click a valid site within 80 world pixels of the Engineer measured from the footprint. Validate map bounds, existing objects, spawn points, unit collisions and team resource costs. The site reserves its footprint and is vulnerable immediately; it takes 12 seconds to become operational. The tinted base and progress bar are temporary construction visuals, not new construction-site art.
- Provisional team income every five seconds: operational Vehicle Plant adds 5 Credits, 1 Metal and 1 Fuel; Android Barracks adds 5 Credits and 1 Electronics. Heavy damage, destruction or unfinished construction disables income. Production and construction cost four existing resources; repair consumes Metal. Balance is provisional.
- Uncontested hostile buildings are captured after eight seconds within 45 world pixels of their footprint by deployed on-foot players. Contested capture resets progress. Owner, team textures and radar coverage change; captured orders are discarded. Parked unmanned units do not contest capture.
- AI falls back to hostile building targets and tries nearby alternate movement directions if blocked. Full strategic AI, pathfinding, AI production/collection, resource nodes, power grid, dedicated construction-site artwork, new building types and aircraft remain pending, as does LAN replication.
- Settings v3 adds the two menu bindings and reads v1/v2 configurations. Existing key conflict handling remains in force.
- Verification: linked headless tests passed for costs/refunds, sequential production, blocked/safe exits, capture, real projectile damage and continuous repair, construction and radar activation, income, AI targeting and reset. Actual original PNG masks were tested for factory spawning, damage and repair. Settings migration and key rebinding passed. All translation units passed warning-as-error syntax checks with temporary raylib declarations; native raylib/Windows graphical and audio runtime still require local testing.

## v0.2.30 — Building fixes

Extract over v0.2.29. The archive includes source and only the revised gate frames. Factory default canvas width is 267 instead of 800 world pixels; existing map size percentages still apply. The previous drive-through aperture rule is superseded: gates animate visually, but intact buildings retain their closed collision mask. Enemy buildings are remembered when their footprint intersects a sensor, even if the anchor is hidden; the fog still obscures unseen areas. Building artwork draws above units and weapons. The gate frame corners are clipped to match the chamfered openings. Future production should spawn vehicles outside the building; no production logic added here.

## v0.2.29 — Modular Buildings

Extract over the uploaded v0.2.28 project, preserving existing assets, maps and `.git`. Only new `assets/Buildings` textures are included. Place Vehicle Plant, Android Barracks or Radar Station via **Bldgs** in the editor; right click to set team, rotation and size. Factory uses an 800-world-pixel canvas at 100%; its 149/627 aperture is about 190 world pixels, larger than the Mammoth hull at 200% (154 px). Map v7 retains all old IDs; new IDs 48–50 require this game version. Use a sufficiently large map.

- Fixed modular base plus independent door (9 frames), fan (12) and radar (8) textures; fourteen team color variants. Separate steam and smoke particles. Normal, lightly damaged, heavily damaged and destroyed textures are selected at >2/3, >1/3, >0 and 0 HP. Provisional HP: 1500/700/900. Friendly shots do not damage buildings; wrecks are non-solid. Heavy damage stops the machinery and radar bonus.
- Nearby friendly units trigger a gate; an open alpha collision mask cuts the front doorway only. This is a shallow entrance, not a fully navigable building interior. Radar grants 600 world pixels of shared visibility; other buildings reveal their footprint. Fog sampling is finer with a shared relative fade. Editor and minimap display buildings; runtime damage and doors are not serialized into the original map.
- This release adds physical buildings, not production queues, economy purchases, network replication or AI building targeting. The damaged sprites are aligned by outer bounds; local artwork may still differ at damage transitions. Linked C++17 core tests pass for map roundtrip, radar visibility, gate trigger, projectile damage, particles and reset. Native graphical/audio and Windows runtime require playtesting.

## v0.2.28 — Custom weapon and turret audio

Extract over v0.2.27, preserving `assets/`, `maps/` and `.git`. Based on the v0.2.27 ZIP; the modified source and documentation blob hashes match repository commit `93269ffcebe2668e8e478ba307ff39eb52297773`. Requires the separately delivered CustomSounds v1 pack in `assets/Annihilation Protocol Sounds/` (Weapons, Reload and Turrets). The WAV files are not included again. One C++17 target, raylib 5.5 and map v7 unchanged.

- `Resources::weaponAudio` selects the exact source weapon rather than only the projectile category. Five fire samples and two reload samples for each of the 14 profiles, selected randomly; Androids reuse rifle/gatling profiles. Fire pitch variation is +/-3%. The Mammoth twin shot uses one already-double sound and two visual flashes.
- Reload events now identify the actual weapon and fire on successful manual or automatic reload, including the test passenger and AI automatic reloads. No repeated event for an already active reload. Reload sounds stop when their underlying reload is interrupted, the unit is destroyed/embarked or gameplay is paused. Resuming a paused reload does not replay the full clip.
- Relative turret rotation is recorded in the simulation. Separate start/loop/stop sounds for the six mechanical profiles; both Mammoth turrets use independent streaming channels. The loop runs only while the turret rotates relative to its hull. Position and gain/pan are refreshed per frame; up to 12 nearest audible rotating turrets. Start/stop cues accompany loop transitions.
- Bounded independent playback voices (64 aliases sharing cached sample data) support overlapping fire without restarting other shots. Existing master/weapon/effect/engine settings retained; reload and turret cues use the effects slider. Turret volume is intentionally lower (32% of effects before distance attenuation). Existing engine and impact sounds remain Kenney. If custom fire/reload files are missing, log a warning and fall back to the original sounds; unavailable rotation loops are omitted.
- Verification: warning-as-error compilation of the world/tank/map core and linked tests for manual/automatic reload, duplicate prevention, Mammoth twin-trigger and hull-relative rotation. Mock raylib audio tests verify all 14 fire/reload mappings, overlapping playback and independent start/loop/stop, pause and resource cleanup. The actual graphical/audio playback and native Windows/MinGW build were not tested. No assets, maps, collision or gameplay balance changed.


## v0.2.27 — Multi-resource economy and Sci-Fi presentation

Extract over v0.2.26, preserving existing assets, maps and `.git`. Repository head checked: `7ea97a29c6678e796ce1617287f81e9d608121b9` (v0.2.25); this release is based on the last delivered v0.2.26 ZIP. C++17, raylib 5.5, one target and map format v7 remain unchanged. Includes only the newly selected Kenney PNGs and their original license files, in addition to the complete source.

- `Economy::ResourceStockpile` stores Credits, Metal, Electronics and Fuel separately; `ResourceCost` supports combined prices and validates the whole debit before spending. Team starting stock is 100 CR, 20 ME, 25 EL, 20 FU. Crewman and Assault remain free. Engineer costs 50 CR + 10 EL; Phantom 75 CR + 25 EL; Anti-tank 100 CR + 20 ME. These are provisional balance values. Classes consume resources only after a successful spawn. No production buildings, fuel consumption, resource nodes or LAN protocol yet.
- Pickups: destroyed crates/barrels retain 20 CR and add 15 ME for crates or 20 FU for barrels. Destroyed units retain 15 CR (40 CR for tanks); tanks also drop 25 ME, androids and stationary defenses drop 15 EL. Walking/driving over a pickup deposits its resource type into the team stockpile once. Real Generic Items coin, ingot and circuit-board textures plus the existing barrel sprite identify pickups and topbar totals.
- Shared Sci-Fi UI skin: eight original UI Pack - Sci-fi textures for nine-slice panels, fields, buttons and cropped bars. Resource and unit-information tooltips, real resource and ability icons. Existing dedicated viewport, minimap, tactical map, scrolling settings and keybinds retained. All menus using Skin, including editor controls, inherit the new theme. Current class portraits retained; HUD shows weapon, ability, health, ammunition and status icons. Not every editor action gets a new icon.
- Crosshair Pack: eight original reticle sprites chosen per projectile type. Mouse cursor replaced only over active gameplay viewport; normal cursor restored over UI, menus and tactical map. Visual reticle size follows actual spread (including movement/shotgun pellets) and cooldown; color indicates readiness, reload/aim/cooldown and exhausted ammunition; reload bar and current tank aim marker. MAG now uses its existing configured 2-degree spread; cannon trajectory remains precise. Reticle size is capped for readability rather than a literal full ballistic cone.
- Textured particles: original transparent Particle Pack muzzle, spark, fire, dust, casing and burst textures, and five Smoke Particles frames. Both Mammoth barrels flash, with one firing sound. Existing explosion frames are preserved. Tracks use original paired `tracksSmall` (Light), `tracksLarge` (Medium/Heavy) and `tracksDouble` (Mammoth) from `neutral/`. Stamp distance is proportional to the rendered body width and sprite's 16-pixel repeat; no marks are generated for a stationary hull. Marks fade during the last three seconds of their 12-second life. Purely cosmetic, no sprite mask or collision changes.
- Engine audio keeps the existing sample and adjusts its pitch per tank and motion: Light 1.32x, Medium 1.00x, Heavy 0.78x, Mammoth 0.54x, each multiplied by the existing idle 0.82 or moving 1.12 factor. Nearest active tank audio source only, as before. Existing persistent volume settings retained.
- Verification: actual linked C++17 core tests for combined spending (including insufficient/negative cost), free classes, typed salvage collection, persistent entity ID, team separation, track variants, spacing/expiry, weapon spread, pitch ordering and personal sight. All source files pass GCC warning-as-error syntax checks using temporary raylib declarations. Selected original assets and committed track paths verified. No native Windows or graphical/audio runtime test; local MinGW build and visual/audio playtest required. No test harness, build products, unchanged assets or maps in release ZIP.

## v0.2.26 — Deployment, economy and combat polish (local gameplay milestone)

Extract over v0.2.25, preserving assets, maps and `.git`. Repository head checked: `7ea97a29c6678e796ce1617287f81e9d608121b9`. Source base is v0.2.25; checked CMake and tactical intel blob hashes match the repository. C++17, raylib 5.5, one target, map format v7.

- Fog: local controlled entity keeps a 160-world-pixel sensor (or larger for unusually scaled bodies). Other living, present, team-owned units get a radius based on the native rendered body half-diagonal plus 12 pixels, with the Light Tank body as minimum; fixed defenses get twice their computed compact radius. Standard infantry and Light Tank: about 40.5 pixels; standard Gatling/Cannon/Rocket defense: about 114.5 pixels. The compact halos use a narrow smooth fade. Visibility is shared within the viewing player's team, except that only the locally controlled entity contributes the large personal sensor. No line-of-sight occlusion. All three map views use the same mask. Wrecks and embarked soldiers contribute no sight.
- Deployment: initial class selection and a 3-second respawn delay after death; choose using the Kenney UI and original team-colored soldier portraits. Crewman and Assault cost 0; Engineer 50; Phantom 75; Anti-tank 100. Costs are provisional, deducted from the shared team pool only after a valid spawn succeeds. Each team starts with 100 resources; destructible objects drop 20, destroyed infantry/other units 15, destroyed tanks 40. Walk or drive within pickup range of the gold R marker. No factory/tank construction or resource nodes yet. F2 resets the local training match and opens class selection; F3 opens the scoreboard instead of cycling class. The respawn keeps the infantry entity ID and restores HP, ammo and class equipment. The scoreboard tracks kills (destroyed hostile units), deaths, damage, vehicles destroyed and captured, including mine/sentry damage attribution; assists and accuracy are not yet tracked.
- Combat: deterministic weapon spread (more while walking), different turret rotation rates (Light 420, Medium 300, Heavy 210, Mammoth main 150, MAG 420 degrees/s), anti-armor damage modifiers and small explosive splash, no friendly fire or separate damage zones. Inactive Mammoth turret still retains its hull-relative angle. Provisional balance. Existing collision masks and map format are unchanged.
- Visuals: barrel recoil, procedural tread bars animated by movement/rotation, temporary track marks, dust, shell casing marks, damage smoke/fire and differentiated muzzle flashes/impact particles. Original body textures remain unchanged; no water tiles/animation or custom sprite sheets added. Cosmetic effects are bounded and fog-filtered.
- Audio: original Kenney per-weapon sounds, spatial attenuation/panning, entry/exit and manual reload cues, nearest active tank engine loop-like playback with movement pitch, dedicated engine volume. Settings format v2 reads previous v1 files. No music, separate UI sounds, or simultaneous per-vehicle engine mixing yet.
- Editor: 1x1, 3x3 and 5x5 terrain brush with clipped ghost preview and stroke undo; object/unit/spawn visibility toggles also prevent selecting hidden objects. Existing map format stays v7 (one object per cell). Multi-object cells, multiselect, layer locking, auto-road tiling and team/gamemode-specific spawns remain pending.
- LAN host/join are still placeholders. The new deployment, resource and score state lives in World/PlayerState, not the UI, to prepare for authoritative synchronization. This is a staged local milestone, not a complete implementation of the six-point roadmap.
- Linked C++17 headless checks cover compact halos, own sensor, local viewpoint changes, team resources, class affordability, pickups, death/respawn, preserved ID, effects lifetimes, turn interpolation, Mammoth entity ID and relative MAG heading, recoil, and v1-to-v2 settings migration. All translation units pass warning-clean syntax checking with a mock raylib API. Actual graphical runtime, native Windows audio/build and FPS require local testing.


## v0.2.25 — Shared team vision

Extract over v0.2.24, preserving assets, maps and `.git`. The repository head at preparation was `0b48aca25d0120c8a48e33150821a0236c91d8ca` (v0.2.23.1); the source base is the delivered v0.2.24 archive so the smooth fog and compact settings are preserved. C++17, raylib 5.5, one CMake target and map format v7 remain unchanged.

- Every living, present, team-owned unit contributes sight, irrespective of its controller. This includes soldiers, androids, tanks (including friendly unmanned vehicles) and friendly fixed turrets. Soldiers aboard a vehicle do not contribute a duplicate source; the vehicle contributes sight. Destroyed units stop providing current sight; explored ground remains remembered. Enemy units and structures never provide sight to the local team.
- `TacticalIntel::sensorRange` is the central range policy. Mobile units have a 160-world-pixel outer sight radius, with the inner 128 pixels fully clear and the last 32 pixels smoothly fading. Gatling, Cannon, Rocket and Sentry turrets are treated as structures: 320-pixel radius, 256 pixels fully clear and 64-pixel fade. Both radii are provisional balance choices. Future building types should be added to `TacticalIntel::isStructure` once implemented; this release does not add actual buildings.
- The battlefield, minimap and tactical map use the same union of friendly sensors for live detection, remembered objects and the smooth fog texture. Friendly live units are rendered regardless of the local player's distance (subject to normal viewport culling); parked vehicles retain their outlined marker. Enemy contacts are restricted to the shared range and camouflaged enemies retain the existing 96-pixel reveal limit. The fog cache detects sensor range changes even if the source stays at the same position.
- The view is still client-side/presentation-only: no new LAN protocol, AI vision, collision, obstacle occlusion, map or asset changes. Same-team views given the same simulation state share the same current sight. Existing team switching resets exploration; persistent independent per-team history across test-team switches is not introduced.
- All translation units pass C++17 syntax checking with a mock raylib API and `-Wall -Wextra -Wpedantic -Werror`. Linked headless tests verify unit/structure range boundaries, same-team controllers, parked vehicles, stealth, sensor-radius invalidation, deaths, embarked soldiers, team switching, fog gradients, renderer filtering, 90 projections, 72 clipped draws and prior settings/map-navigation regressions. Real graphical runtime, native Windows compilation and FPS remain to be verified locally.

## v0.2.24 — Smooth fog and compact settings

Extract over v0.2.23.1. The repository head at preparation was `79f8f292` (v0.2.23), so the base is the delivered v0.2.23.1 hotfix archive. Preserve assets, maps and `.git`. C++17, raylib 5.5, one CMake target and map format v7 remain unchanged.

- Replace the tile-based fog visualization with an independent 8-world-pixel sample grid, a 64-world-pixel smoothstep falloff and a single bilinearly filtered RGBA texture shared by battlefield, minimap and tactical map. The 320-pixel sensor distance is unchanged; visibility is fully clear up to 256 pixels and smoothly fades to the sensor edge. Persistent exploration retains the maximum previously seen strength at each sample. Unknown areas are opaque; fully explored areas have alpha 160 when outside current sight. Overlapping observers use maximum visibility rather than stacking darkness. The texture is reused and refreshed only when observer positions, team or map change. The largest supported map produces a 1024 x 1024 mask. Rendering is clipped to the existing viewports. Tile memory is retained for static objects, and object changes are recorded when the object's anchor is in detection range. Existing unit detection, stealth, AI, physics and editor behavior remain unchanged; no line-of-sight occlusion is added.
- Center a compact settings panel (maximum 640 x 440 screen pixels) with fixed title, tabs and footer. Controls, Audio and Display share a clipped, vertically scrollable region. Mouse wheel and drag/click scrollbar work when content exceeds the available area. Each tab remembers its scroll offset while the settings menu is open. The 26 keybinds are one continuous list, with no Previous/Next pagination. Existing settings storage and keybind capture remain compatible. Clicks outside the scroll viewport cannot activate its controls.
- Linked headless tests verify the fog gradient, bounded alpha changes for one-pixel movement, persistent exploration, overlapping observers, team reset, maximum map dimensions, texture reuse, scroll bounds, drag behavior, last keybind access and fixed footer. Prior visibility, map navigation, UI clipping and keybind storage regression checks pass. All translation units pass C++17 syntax checking with a mock raylib API. Actual GPU rendering, native Windows compilation and in-game FPS are not verified here.

## v0.2.23.1 — MinGW compatibility hotfix

Extract over v0.2.23. Based on repository commit `79f8f292`. Guard `NOMINMAX` and `WIN32_LEAN_AND_MEAN` against prior definitions in the Windows keyboard-layout implementation. No keyboard behavior, gameplay, assets or maps changed. The warning was reproduced and the fix checked with GCC and a mock Windows header, both with and without predefined macros; the native MinGW build remains to be verified locally.

## v0.2.23 — Battlefield fog, tactical navigation and settings

Extract over v0.2.22, preserving `assets/`, `maps/` and `.git/`. The latest repository commit available when this update was prepared was `3df96fda` (v0.2.21); the base for this update is the delivered v0.2.22 source archive. C++17, raylib 5.5, one CMake target and map format v7 remain unchanged. No new or changed assets or maps.

- Fog of War now applies to the dedicated battlefield viewport as well as both maps. Unknown tiles are dark; explored tiles retain the last observed terrain and objects in a dimmed state. Live units, projectiles, impacts and particles are filtered by friendly sensor range. An enemy Phantom is a bush while camouflaged within ordinary detection but outside the 96-pixel reveal range. Friendly mines are shown; hostile mines are hidden. The editor remains unrestricted. Fog is still presentation-only, tile-based, and uses the existing 320-pixel radius without obstacle occlusion; it does not change AI targeting or physics.
- The full tactical map supports left-button drag panning, cursor-centered wheel zoom, plus/minus and a Fit button. Zoom is 100–800% of the fitted map, independently of battlefield zoom. Pan is constrained to the map bounds, letterboxing when appropriate. Pan/zoom persist between openings in the same match; reset on loading or resetting a match. The local simulation remains paused while the map is open. The sidebar minimap continues showing the complete map.
- Windows Auto keyboard mode reads the active OS keyboard layout using Win32 keyboard translation and converts the M letter to the corresponding GLFW physical key. On Belgian AZERTY the physical US semicolon key is the M letter, rather than the US M position (comma). Movement retains physical WASD positions (ZQSD on AZERTY), and sentry retains the physical Q position (A on AZERTY). Manual QWERTY and AZERTY presets are available; on non-Windows Auto falls back to QWERTY and the manual options/rebinding remain available. Automatic native layout detection targets the default raylib desktop GLFW backend; it is not hardware keyboard identification.
- Settings, accessible from the main menu and pause menu, has Controls, Audio and Display tabs using the existing Kenney UI textures. Twenty-six keyboard actions can be rebound, including movement, interaction, mines, sentry, map, turret/passenger controls and training/debug actions. Click an action key and press the desired key; Esc cancels capture. Conflicting bindings swap actions; selecting a different layout resets custom bindings. Reset keybinds restores the layout defaults. Esc, F11, mouse aim/fire, mouse wheel and editor controls retain their existing fixed behavior. HUD and debug hints follow the chosen bindings.
- Master, weapon and impact/explosion volumes and mute are saved locally. Existing `laserSmall_000`, `impactMetal_000` and `explosionCrunch_000` audio assets are used. Nearby detected firing and effects can be heard; no music, stereo positioning or distance attenuation is added yet. Display retains fullscreen toggle.
- Settings persist in `%LOCALAPPDATA%/AnnihilationProtocol/settings.cfg` on Windows, `$XDG_CONFIG_HOME/AnnihilationProtocol/settings.cfg` or `~/.config/AnnihilationProtocol/settings.cfg` on other platforms (application-directory fallback). Save & back writes preferences; closing normally also saves. Invalid configuration falls back to defaults. No config file is shipped.
- Verification: all source files passed C++17 syntax checking with temporary raylib declarations. Linked headless tests exercised detection, exploration and last-seen object memory, world renderer filtering, 90 map projections, 72 clipped map draws, 15 pan/zoom aspect-ratio cases, keybind capture/conflict handling and settings round trip. Win32 translation branch tested against simulated Belgian AZERTY and US QWERTY API results, not on a real Windows system. Actual GPU rendering, audio output, performance and native Windows keyboard behavior require local verification. No test harness or shim is shipped.

## v0.2.22 — Minimap and tactical map

Extract over v0.2.21, keeping the existing assets, maps and .git folders. Based on repository commit `3df96fda`. One C++17 CMake target with raylib 5.5 remains. No assets, maps or dependencies have changed.

- The right sidebar now contains a dedicated, aspect-ratio-preserving minimap above the active unit and equipment. Compact layouts reduce the portrait and equipment rows to leave room for the map and zoom controls. The battlefield viewport remains unchanged.
- Press **M** or click the sidebar's **M / Map** button to open a separate full-window tactical screen. Press **M**, **Esc** or **Close (M)** to return. The local simulation is paused while this screen is open; movement, firing, equipment deployment and battlefield zoom are disabled. The map is not an overlay on the battlefield. Future LAN sessions will need a non-pausing client view.
- **B** replaces M for deploying Engineer anti-tank mines in gameplay. The map editor keeps its existing M move shortcut. Q still deploys the Assault sentry. F2 resets the exploration state together with the battlefield. Map loading and changing the local test team also reset exploration.
- Both views share the same projection, reconnaissance model and Kenney UI skin. A white triangle marks the player and heading; a white rectangle shows the battlefield camera bounds. Blue marks friendly active units, red marks detected hostile units, and outlined amber squares mark detected empty vehicles (not a new neutral team). Friendly mines appear as amber circles. Dead units and soldiers aboard vehicles do not get duplicate markers.
- `ui/tactical_intel.hpp` records unknown, explored and currently visible map tiles. Living, present, non-empty friendly units provide a provisional 320-world-pixel sensor radius; hostile camouflaged units are detected only within the existing 96-pixel reveal range. Enemy markers disappear when contact is lost. Dark unexplored terrain and dim explored terrain are presentation-only. Obstacles are drawn in currently visible areas. The map is a simplified terrain-color schematic, not a second world renderer. Detection currently does not account for occlusion, and Fog of War does not change the main battlefield or AI. No radar buildings or LAN synchronization have been introduced.
- `ui/tactical_map.*` draws both maps inside their own scissor rectangle. The entire map remains visible without distortion, including rectangular maps and all supported sizes. The minimap remains independent of battlefield zoom. Existing collision, world simulation and map format v7 remain unchanged.
- Verification: C++17 syntax checking of the changed translation units passed with a temporary raylib declaration shim. A linked headless harness using the actual World core tested detection and stealth boundaries, exploration and reset, 90 projection combinations, 72 clipped map draws, sidebar map and close buttons, and pointer ownership. Real GPU rendering, visual appearance and performance still need local verification; no raylib installation is available in this environment. No test harness or shim is shipped.

## v0.2.21 — Game layout and UI skin

Extract over v0.2.20.1, preserving the existing `assets/`, `maps/` and `.git/` folders. C++17, raylib 5.5 and one CMake target remain. No new or changed PNG assets or map files are included; this release uses the already supplied `assets/UI Pack/PNG/` textures. Keep that asset pack installed (including its Grey, Green, Red, Blue and Extra Default PNG folders).

- `ui/game_layout.hpp` defines the responsive top bar, dedicated battlefield viewport, right sidebar and bottom bar. The camera follows the controlled entity at the center of the battlefield, not the whole window. The layout supports the existing 800 x 600 minimum window size and larger windows/fullscreen. Sidebar width varies with window width, between 224 and 310 screen pixels.
- `rendering/world_renderer.cpp` uses a scissor rectangle around the entire world render pass, including terrain, objects, units, projectiles, particles, shadows, grid and world-space debug geometry. Camera culling uses the actual viewport bounds; F10's diagnostic overlay is clipped inside the battlefield too. The editor retains its existing independent viewport and now uses it for tile culling.
- Mouse aim, mouse-wheel zoom (55–180%), firing and directional equipment placement are routed to the battlefield only. Moving the pointer over the HUD retains the current aim instead of aiming at UI controls. A left-button press beginning outside the battlefield cannot start firing by dragging into it. Keyboard movement, reload, enter/exit and the existing crew controls are retained. The right sidebar has clickable zoom minus, 100% reset and plus buttons; the top bar has a Pause button. ESC still pauses.
- The top bar shows the session, team and counters. The right sidebar shows the controlled unit's sprite, class/vehicle, weapon, crew/equipment and zoom controls. The bottom bar shows the single HP pool, magazine/reserve, reload progress, contextual messages and controls. Panels are opaque and outside the battlefield, rather than transparent overlays on it. No minimap, new inventory, class-selection screen or networking is added in this release.
- `ui/ui_skin.*` loads nine original Kenney UI Pack textures through the existing RAII TextureCache. Nine-slice panels and buttons preserve the sprite borders; progress bars use the original colored slider graphics. The main menu, pause menu, settings, planned screens and editor buttons, palette rows, property panel and name input reuse the same skin. The default raylib text font is retained for readability; no new fonts or dependencies.
- Simulation, sprite-mask collisions, muzzle handling, unit balance, teams, Mammoth controls and map format v7 remain unchanged. The changes are presentation/input routing only. The repository base is commit `cf303835` (v0.2.20.1).
- Verification: all translation units passed C++17 syntax checking with a temporary raylib declaration shim. A linked headless presentation harness checked six window sizes (800 x 600 through 3840 x 2160) at three zoom levels, scissor scope for all recorded world/debug draw calls, camera center, non-overlapping layout regions, pointer press ownership and actual HUD button actions. All nine required UI texture paths were verified against the supplied pack and committed asset tree. Real GPU rendering, visual quality, and Windows/Qt Creator build still require local verification; raylib is not installed in the test environment. No harness or stub is shipped.

## v0.2.20.1 — Collision and close-range firing hotfix

Extract over v0.2.20, preserving assets, maps and .git. This release adds no textures, map changes or dependencies. It retains C++17, raylib 5.5 and one CMake target.

- Physical collision uses each original PNG's alpha mask (alpha >= 128), with the exact render pivot, rotation and scale. The full tank hull sprite participates; independently rendered turrets, barrels, shadows and effects do not. Infantry uses its complete sprite (including any weapon baked into the texture). Static map objects and defense-turret bases use their own masks; non-solid map decorations remain non-solid. The original sprites are unchanged.
- `physics/sprite_mask.hpp` builds a CPU quadtree of occupied pixels once during asset initialization. Completely transparent areas are skipped, fully opaque regions are merged into rectangles, and existing spatial-grid / bounds checks remain broad-phase filters. There is no per-tick image decoding or GPU readback. The headless default World constructor retains primitive shapes when no mask catalog is supplied; the graphical application always supplies the complete mask catalog.
- Tank/infantry movement, hull rotation, nearby-vehicle clearance, exits, sentry placement, mine overlap and projectile hits use the real masks. Touching edges without penetration are allowed; a turn that initially fails is retried after translation. Rotation can still be blocked if opaque pixels actually intersect another solid object. The map editor retains its conservative spawn validation and selection boxes, which are not runtime colliders.
- Projectiles retain continuous segment collision, now against alpha-mask geometry with no arbitrary 3-pixel padding. The projectile centerline determines contact; projectile artwork is not a separate physical mask. Mines keep their circular trigger areas.
- Firing no longer fails because the muzzle is near or beyond an obstacle. A shot consumes ammunition normally; a sweep from the barrel mount to the muzzle handles an immediate impact if blocked, preventing shooting through walls. Otherwise the shot starts at the muzzle as before. Both Mammoth barrels, MAG and infantry share the hit logic. ProjectileImpact events show a small cosmetic impact effect.
- F6 now shows the actual alpha-mask outlines in playtest/gameplay, not coarse rectangles. F7/F8/F10 still work. No changes to damage zones, HP, team balance, AI targeting policy, map format or crew controls.
- Validation: 242 actual sprite masks loaded in a temporary core harness from existing assets; transparent corners verified on all four tank types, a tree and a barrel. Point-blank MAG consumes ammo, impacts/destroys a barrel and does not pass through it. Existing core, four-player/crew, legacy-map, mine and projectile regressions passed. All translation units syntax-checked against raylib API declarations; no real graphical build or FPS measurement in this environment.

## v0.2.20 — Engine foundation

Extract over v0.2.19.2, keeping your existing `assets/`, `maps/` and `.git/`. One C++17 CMake target with raylib 5.5 remains. The ZIP contains all source/header files, README, CHANGELOG, CMakeLists.txt and .gitignore; no unchanged assets or maps and no build products.

### Engine architecture

- `entities/`: every runtime combat unit has a unique `EntityId`. Infantry, AI units, occupied and parked tanks share one registry. Entering/exiting changes controller and seat assignments, not the vehicle object or ID. HP, ammunition, weapon cooldowns and aim remain on the vehicle. IDs are runtime identifiers, not map-file IDs, and are not reused during the lifetime of a World. The vector may relocate storage when units are added: refer to units by ID, not long-lived pointers.
- `players/`: four distinct player slots, each with a `PlayerId`, spawn slot, infantry ID, controlled vehicle, class ammunition and equipment. `World::addPlayer`, `command` and `stepPlayers` accept player-specific input. A second registered friendly player can enter an occupied Mammoth as a gunner; only qualified classes can drive/capture empty vehicles. Driver and passenger share one persistent vehicle and independent weapons. The graphical application still starts one local player; the P/arrows/right Ctrl/right Shift test remains available when player ID 2 is not registered. Networking, connection handling, join menus and per-client views are not implemented yet. Team IDs still use the existing 14 team-color indices.
- `world/`: fixed-step simulation owns the authoritative entities and player state, validates commands, handles projectiles, damage, mines, capture and AI. All tank statistics are now in `UnitSpec`, including explicitly named driver-specific values (old AI/player balance retained). Tank subclasses remain polymorphic movement models. The existing AI target/attack policy is retained; no waypoints or new pathfinding.
- `physics/`: circle/rectangle intersection, SAT for oriented boxes, segment raycasts and trigger overlap. Tanks have rotating rectangular hull collision; infantry uses circles; static map objects use quarter-turn rectangular bounds. Projectiles use a swept segment, choosing the first hit rather than fixed movement samples; box padding at corners is conservative. Mines trigger only on hostile tanks. No damage zones; one HP pool per unit. A 128-world-pixel spatial grid indexes dynamic entities for nearby queries, collision, targeting and projectile checks. Movement updates its bucket immediately. Static objects retain the map-cell broad phase.
- `engine/`: a 60 Hz fixed-step helper and typed gameplay events (`WeaponFired`, `UnitDestroyed`, `VehicleEntered`, `VehicleExited`, `MineExploded`, `PlayerDied`, `UnitCaptured`, `ObjectDestroyed`, `SentryDeployed`). The application consumes and clears events each frame; events drive sound and cosmetic particles. They are local events, not a network protocol. `World::command` is the validated discrete action API; `stepPlayers` advances continuous input. The local UI submits discrete actions before its fixed updates.
- `rendering/`: ordered render layers (terrain, decals, shadows, obstacles, units, weapons within compound models, canopy, effects, debug, UI), conservative camera culling for dynamic units/projectiles/effects and a shared local-to-world transform for turret mounts/barrels/muzzles. The rear Mammoth turret still renders above the front MAG, whose mount remains at +26 pixels. Inactive turrets follow hull rotation, maintaining their relative angle. Sprite animation selects the existing explosion frames. A bounded presentation-only particle system provides muzzle flashes and fading impact puffs; moving ellipse shadows follow units. These are simple 2D effects, not dynamic lighting or new walking/track animation artwork.
- `resources/`: RAII texture and sound caches keyed by asset path, with strict team-color loading. Shared textures are loaded/unloaded once. The existing shot sound remains; no new audio assets.
- `infantry/`: class/ability definitions have their own header. Phantom is a distinct `PhantomSoldier`; the original Combat Android (`robot1_gun`) is available again in the editor in all 14 existing colors.

### Map compatibility

New saves use map format **v7** with the same cell layout and a new appended object ID for Combat Android (47). Existing v1–v6 maps load. In v5, old object ID 41 is migrated to Combat Android. In v6, ID 41 is interpreted as Phantom, matching v0.2.19.2; older v6 maps from before the infantry change cannot distinguish these two uses automatically. Replace the affected Phantom with Combat Android in the editor if needed, then save as v7. Existing map files are not changed by this release. Retain the old game version if you need to open a v7 map with older tooling.

### Debug controls

| Key | Function |
|---|---|
| F6 | Toggle actual collider outlines |
| F7 | Toggle entity IDs and controller IDs |
| F8 | Toggle spatial grid |
| F10 | Toggle engine performance overlay |

The overlay displays measured FPS/frame time, CPU simulation/render submission time, ticks this frame, visible/present units, active projectiles, loaded textures, candidate/collision/raycast counts from the last simulation tick and player count. Render CPU time is not GPU execution time. Existing training controls and F2/F3/F4 remain. Use F6 to inspect the new rectangular colliders; collision geometry and projectile hit detection are deliberate behavior changes and may feel different from earlier versions.

### Verification and limitations

Core C++17 regression checks (temporary, not shipped) covered stable entity IDs, movement, collision/raycast geometry, munitions, crew, turret relative rotation, capture, stealth, sentries, mines, map compatibility and fixed ticks. A four-player simulation test with two real player entities sharing a Mammoth also passed. All translation units passed syntax checks against a temporary raylib API declaration stub. A full real raylib/Windows graphical build and live rendering/performance test were not available in the development environment. The project still requires local compilation and playtesting. No live LAN, adaptive AI, general-purpose dynamic lighting, walking/track animation assets or building gameplay are introduced here.


## v0.2.19.2 — Idle MAG orientation

The front Mammoth turret follows hull rotation when it receives no new aim input, keeping its last angle relative to the hull. Active driver mouse or passenger directional input overrides that angle. The turret mount, rear turret, ammunition, crew rules, textures and maps are unchanged. Extract over v0.2.19.1; keep assets, maps and .git. This supersedes the world-angle retention behavior from v0.2.19.1.


## v0.2.19.1 — Soldier palette and turret orientation

Extract over v0.2.19, keeping assets, maps and .git. This ZIP includes full source and the 28 replacement RPG/shotgun sprites (14 team colors each). Original dimensions and alpha are preserved. The colors are matched to the existing Soldier 1 palette using the original green artwork. Team-color textures are now loaded strictly from their own color folder; a missing file is reported instead of silently substituting green.

The Mammoth front MAG mount moves from +31 to +26 world pixels relative to the hull center at 100% scale. Its world-space aim is retained during hull movement and rotation unless its operator changes aim (mouse movement for the driver or directional keys for the local passenger). AI retains automatic target tracking. The rear turret remains drawn above the front turret. No other gameplay balance or map changes.



## v0.2.19 — infantry classes and control rework

Extract over v0.2.18.1, retaining assets, maps and .git. This update contains source, README, CHANGELOG and the new generated color variants for `soldier1_rpg` and `soldier1_shotgun`. It expects the standard `soldier1_gun`, `soldier1_machine` and `soldier1_silencer` sprites. If the custom RPG or shotgun textures are not present in another installation yet, the loader can still fall back to an existing placeholder sprite instead of crashing.

- Reworked the player infantry roster into five distinct classes and loadouts: **Crewman**, **Engineer**, **Assault soldier**, **Anti-tank soldier** and **Phantom operative**. Each class now has its own gameplay role, name and HUD description.
- Sprite usage updated to your requested Soldier 1 set: `soldier1_gun`, `soldier1_machine`, `soldier1_silencer`, `soldier1_rpg` and `soldier1_shotgun`.
- On-foot controls changed: **W/S move forward/backward in the mouse direction**, **A/D strafe left/right**, while the unit keeps aiming at the mouse.
- Crewman and Engineer are the vehicle-capable infantry classes. The Engineer can also **hack empty enemy vehicles** and enter them.
- Assault can deploy the existing sentry with **Q**. Engineer now carries **3 anti-tank mines** and deploys them with **M** (changed to **B** in v0.2.22).
- Added the new stealth class **Phantom operative** using the silenced weapon. After **3 seconds standing still**, the operative becomes camouflaged. Friendly rendering shows a translucent soldier; enemies are shown as a bush-like camouflage marker and AI only notices them again at close range or after they move/fire.
- HUD expanded to show the current class, its role text and class-specific action hint.
- Mammoth render order corrected so the **rear twin-barrel turret and its barrels render above the front turret**, and the **front turret mount is moved further forward** on the hull.
- Vehicle damage stays simple: one health bar / hitpoint pool, no directional damage zones.

## v0.2.18.1 — Barrel orientation

Correct the native downward-facing SpecialBarrel art: rotate 180 degrees relative to weapon aim, mount at 20% of native sprite height, and retain the forward muzzle geometry. Applies to all four tanks, both Mammoth turrets and the sentry. No assets, maps or gameplay balance changed. Extract over v0.2.18, retaining assets, maps and .git.

## v0.2.18 — Mammoth dual turrets and local crew test

Extract over v0.2.17.3, retaining existing assets, maps and .git. All required textures already exist in the 14 team colors. No asset or map changes.

- Mammoth rear main turret: two mirrored specialBarrel4 guns, fire a simultaneous two-shell volley (24 damage each; 2 loaded / 48 spare). Front MAG: specialBarrel7, 13 damage per bullet, 50 loaded / 200 spare, 2.5 s reload. MAG damage is reduced against Medium (50%) and Heavy/Mammoth (25%) tanks. Provisional gameplay balance.
- 1 selects main, 2 selects MAG when alone. Independent aim, cooldown and ammo persist across switching, parking and entry. AI Mammoths fire both weapons. All mounts use shared rendering and muzzle geometry.
- Local passenger test: enter a friendly empty Mammoth with E, then press P to admit player 2. Driver automatically returns to main, and cannot select MAG while occupied. Passenger uses arrow keys (8 directions), right Ctrl to fire and right Shift to reload. P releases the seat. Driver must wait until passenger leaves before exiting with E. This tests seat logic and simultaneous inputs, not LAN or a second on-foot character; networking is not implemented yet.
- Medium and Heavy hull sprites exchanged (statistics unchanged); Light uses specialBarrel3, Medium specialBarrel6, Heavy specialBarrel5. Existing 80% turret base scaling retained for the main mounts; smaller MAG base to fit the front panel. The sentry uses specialBarrel3 (orientation corrected in v0.2.18.1).
- Previous map and asset formats unchanged.


## v0.2.17.3 — Turret size adjustment

Tank turret bases now render at 80% of their v0.2.17.1 width and height (instead of 50% in v0.2.17.2). This applies to player tanks, AI tanks and the editor. Cannon barrels and other units are unchanged. Extract over v0.2.17.2, keeping assets, maps and .git.

## v0.2.17.2 — Smaller tank turret bases

Reduced tank turret base scale to 50% of v0.2.17.1.

## v0.2.17.1 — Build fix

Remove the duplicate local `isTank` helper in `combat_unit_renderer.cpp` and use the existing `Battlefield::isTank` function. Full source and headers included; no assets or maps changed. Extract over v0.2.17, preserving assets, maps and .git.

## v0.2.17 — Tank turrets & sentry update

- The sentry gun now uses `specialBarrel3_outline.png` as its rotating weapon on top of `barricadeMetal.png`.
- Tanks now use a colored rotating turret base based on `towerDefense_tile181.png`.
- The turret base and cannon barrel now rotate together so the barrel no longer appears loose on the hull.
- The four tank types now use four distinct Kenney body textures.
- Turret and barrel alignment was adjusted for both player tanks and placed tank units.



C++17 / CMake / raylib 5.5. Windows + Qt Creator (Desktop MinGW).

## v0.2.16 — Ammunition, reload & HUD

Update an existing v0.2.15 project by extracting this release into its root. The ZIP contains all source files, headers, CMakeLists.txt, README.md, CHANGELOG.md and .gitignore. No assets or maps changed, so they are not included. Keep your existing `assets/`, `maps/` and `.git/` folders. A clean installation still needs the assets and maps from v0.2.15.

Every player weapon and AI combat unit now has a finite magazine and reserve. The following provisional values apply to each projectile category:

| Weapon | Loaded | Reserve | Reload (seconds) |
|---|---:|---:|---:|
| Pistol | 12 | 48 | 1.1 |
| Shotgun | 6 | 24 | 2.0 |
| Rifle | 30 | 120 | 1.5 |
| Gatling / sentry | 60 | 180 | 2.5 |
| Tank / cannon turret | 1 | 24 | 1.6 |
| Rocket turret | 4 | 12 | 2.8 |
| Bazooka | 1 | 8 | 2.4 |

Press **R** to reload manually. Empty magazines reload automatically if spare rounds remain; firing is blocked until the reload and normal weapon cooldown are finished. A shotgun blast spends one shell for all five pellets. Partially loaded magazines retain their unused rounds. Moving and aiming remain possible during reload. Holding fire continues shooting when ready. AI units also reload automatically and eventually run out; no ammo pickups or resupply exist yet. F2 resets the training/playtest battle and its ammunition. Pausing freezes the simulation and reload timers.

F3 preserves the ammunition and reload state of each test infantry weapon. The reload timer of an inactive infantry weapon (or the soldier while driving) is frozen until used again. Entering and leaving an unmanned vehicle preserves its ammunition and reload state; a reload already started continues on a parked vehicle. Sentries start with their own ammunition. Existing map format v6 is unchanged; ammunition is runtime state, not stored in the editor map.

The HUD now shows health as a bar and numeric value, loaded and reserve ammunition, weapon name, reload progress, empty-ammo status, sentry availability and context hints. Armor, supplies, inventory and multiplayer are not introduced here. The local C++17 simulation and ammunition scenarios were checked with a temporary harness; the graphical build/HUD rendering could not be run because raylib is unavailable here.

### Historical release notes

## v0.2.15 — Playable infantry & vehicles

Start as a Rifle Soldier in Training or any map playtest. WASD moves the soldier in world directions; the mouse aims and left click fires. F3 cycles Rifle, Bazooka, Pistol and Shotgun as a temporary test control. It does not heal or reset the battle. Each uses the existing weapon-specific projectile and fire interval. The current sprite poses are unchanged.

Place a tank in the Units tab, right-click it, choose the same team as the player (Blue by default), and set `Control: unmanned`. AI is still the default for placed tanks and for maps from versions 1–5. An unmanned tank stays still and does not shoot, but is solid and can be damaged. Move the soldier near it and press E; eligible tanks are highlighted in gold. E exits to a free nearby position. If the exit is obstructed, the player remains inside. Tanks retain their type, position, size, hull/turret orientation, cooldown and health while changing control. The soldier retains their own health and weapon. A destroyed occupied tank ends the local life; F2 resets the battlefield, including vehicles and infantry.

Q deploys one friendly Sentry Gun in the aim direction per reset, on foot only. Deployment fails without consuming the sentry if the route or destination is blocked. The sentry has the existing neutral metal stand and rotates/fires via the local AI. F4 is a team-test shortcut only while alive and on foot. The camera follows the currently controlled unit; in a tank, W/S drives and A/D turns the hull independently of mouse aim.

Training and `vehicle_demo` offer all four friendly unmanned tanks. The new save format is v6: the tenth cell field is `unmanned` (0/1, tanks only). Versions 1–5 still load; existing saved maps and assets are unchanged. Keep your own newer map files when updating.

The local simulation is C++17; entry/exit, shot types, health/cooldown preservation, deployment and map compatibility were checked in a temporary core harness. No test files are shipped. The full graphical build still requires raylib and has not been run here. This version does not implement ammo limits, walking animation, a driver-transfer animation, LAN or vehicle capture.

### Historical release notes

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

## Controls (historical v0.2.12 baseline)
On foot: WASD move, F3 cycles infantry weapons, E enters a nearby friendly unmanned tank, Q deploys a sentry. In a tank: W/S drive, A/D turn the chassis, E exits. Both: mouse aim, left mouse fire, scroll zoom, G toggles grid, F2 resets the battlefield to infantry, F4 changes team only while alive and on foot, Esc pauses, F11 fullscreen.

## Architecture
`AnnihilationProtocol::GameApplication` manages the game loop, input and audio lifetime. `UI` draws menus, `Rendering` loads textures and draws the battlefield, `Battlefield::World` owns the simulation, `Vehicles::Tank` implements shared tank behavior and `Weapons::Shot` represents a projectile. `MediumTank` and `HeavyTank` retain their existing statistics. Shared vector math lives in `common/math.hpp`. One executable, no separate core library or test target. Headers are explicitly listed in CMake. The host will run inside the graphical game, not as a separate server executable.

The training layout contains destructible targets and four unmanned tanks. Player interaction lives in `world/player_interaction.cpp`; the `World` owns the current soldier and mounted tank, parked tanks and other combat units. The same polymorphic Tank interface drives all four tank classes. LAN remains a placeholder.

## Map editor (historical baseline; current changes above)
Open Map Editor in the main menu. The editor starts with a copy of the training map. Terrain and Objects tabs contain paginated thumbnail palettes (40 terrain tiles and 32 object types); the Spawn point tool is separate. Terrain painting changes only the background. Physical objects and spawn markers are placed by clicking an empty cell, with a transparent preview. Snap on centres objects in their cell; Snap off permits integer world-unit positions within the cell. Spawn markers always stay centred. Esc cancels placement or selection; Back returns to the main menu. In Select mode, click an object to highlight its bounds. Right-click an object to open its properties (rotation in 90-degree steps, collision on/off, delete); close the menu to keep the selection. Ctrl+C copies the selected object and its properties; Ctrl+V starts placement of that copy. Delete removes only the selected object or marker, leaving terrain unchanged. Oil spills, twigs, leaves and wrecks start with collision disabled. Object sprites use half their original Retina PNG dimensions at 100% size. Collision and selection use matching rectangular bounds (including quarter-turn rotation); transparent pixels are not excluded. Terrain retains its fixed tile size. One object or spawn marker per cell (64 world units per cell). The W and H +/- buttons above the map change dimensions independently in steps of 8 tiles (8–128 per axis); the default is 24 × 16. Existing tiles are preserved; shrinking is rejected if it would remove non-default terrain, an object or spawn. Scroll to zoom the editor, drag with the middle mouse button to pan, and click Fit to restore the overview.

Click the name field to enter a name (1–32 ASCII letters, digits, hyphen or underscore). Save and Load use `maps/custom/<name>.json` in the configured source directory. Confirm before overwriting or discarding unsaved edits with New/Load. Playtest loads an independent copy; Esc and Return to editor return to the draft. F2 resets the player to infantry and restores the map damage state at the custom spawn. Training restores the original training map. Spawn validation is conservative: the spawn cell and four neighbours must have no objects. Each map supports up to four unique numbered spawns (players 1–4). New markers use the first free slot; right-click a marker and click Player to cycle its number (swaps with another marker if occupied). Copying a spawn assigns a new free number. Slots shows the number of available player positions, and Test P cycles available spawns for Playtest. A map may use non-consecutive player numbers. The game camera follows the locally controlled soldier or tank. Placed tanks can be AI or unmanned; other placed units use local AI. A future LAN lobby must assign unused map slots and enforce the map capacity via MapData::playerCapacity().

Map JSON version 6 stores width, height and `[terrain, object, spawn, rotation, solid, offsetX, offsetY, sizePercent, team, unmanned]` per cell. Versions 1–5 remain readable; older objects default to centre offsets 32 and size 100% where absent, and tanks default to AI. Spawn is 0 (none) or 1–4 (player number). Rotation is 0–3 quarter turns; solid is 0 or 1. Version 1 and 2 maps remain readable at their original 24 × 16 dimensions; legacy spawn markers are numbered in row order. Legacy maps with more than four spawn markers are rejected. Version 1 defaults to rotation 0 and collision enabled. Stable asset IDs are listed in `src/map/map_catalog.hpp`; append entries instead of reordering. The editor and game share `Rendering::drawMap`: background first, then objects. The editor input and palette are split into `editor_objects.cpp`, `editor_palette.cpp` and `editor_view.cpp`. No additional dependency or CMake target. Saving writes directly to the chosen file; keep backups of important maps.

Right-click an object and use Size +/- to scale it from 50% to 200% in steps of 25%. Select an object and press M (or Move in its context menu), then click its new position; Esc cancels without modifying the original. Ctrl+Z/Ctrl+Y undo and redo up to 30 map snapshots per direction; a continuous terrain stroke is one action. Loading a map clears history. Browse lists saved JSON files by name with pagination and confirms discarding unsaved edits. One object or spawn anchor per grid cell remains a deliberate limitation; scaled objects can overlap adjacent cells. Spawn validation rejects scaled blocking objects that are too close.

Existing map files retain their format, IDs and size percentages. The new IDs are appended, not reordered. Maps using new IDs require this version or later.

## Roadmap
Next: ammunition, reloading and an expanded HUD; then additional AI modes, team/spawn configuration, buildings and construction, and LAN multiplayer. No separate documentation, scripts or tests are shipped.

## C++ assignment — requirements overview
Search for `Vereiste X:` in the source or this README. The English descriptions are taken from the official assignment. **Aanwezig** means an implementation is visible in the source, not that the teacher has awarded the point. **Deels** means incomplete or awaiting verification; **Open** means not implemented. Green criteria (1, 20, 54, 55) belong in README; red criteria (10–12, 14–19) need no source marker. The table intentionally lists all 60, including incomplete criteria.

| Vereiste | Omschrijving | Status | Locatie / toelichting |
|---|---|---|---|
| Vereiste 1: | 1. UML diagram of the entire planned project | Open | Complete planned UML still needed |
| Vereiste 2: | 2. useful and correct abstraction (explain why) | Aanwezig | application/game_application.hpp — hides lifecycle |
| Vereiste 3: | 3. useful and correct encapsulation (explain why) | Aanwezig | world/world.hpp |
| Vereiste 4: | 4. useful and correct inheritance (explain why) | Aanwezig | tanks/medium_tank.hpp, heavy_tank.hpp |
| Vereiste 5: | 5. useful and correct polymorphism (explain why) | Aanwezig | tanks/tank.cpp — virtual model stats |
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
| Vereiste 17: | 17. fully working project | Deels | Training, editor, infantry and tank combat; LAN pending |
| Vereiste 18: | 18. sufficient git commits (+/- weekly) | Open | User maintains weekly Git commits |
| Vereiste 19: | 19. correct files on git | Deels | .gitignore present; repository not supplied |
| Vereiste 20: | 20. working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC) | Deels | Build section above; clean PC verification pending |
| Vereiste 21: | 21. at least 2 default constructors | Aanwezig | World and GameAssets default constructors |
| Vereiste 22: | 22. at least 2 parameterized constructors | Aanwezig | map/map_data.hpp and map/map_file.hpp — map dimensions, cells and storage directory |
| Vereiste 23: | 23. at least 2 copy constructors | Deels | map/map_data.hpp — independent map copy; second useful copy constructor pending |
| Vereiste 24: | 24. at least 2 destructors | Aanwezig | resources/texture_cache.hpp and audio_cache.hpp destructors |
| Vereiste 25: | 25. member initialization in constructors (the stuff behind a colon) | Aanwezig | world/world.cpp |
| Vereiste 26: | 26. constructor forwarding | Deels | map/map_data.cpp — delegating constructor; confirm grading interpretation |
| Vereiste 27: | 27. useful proven (dynamic) polymorphism | Aanwezig | tanks/tank.cpp — base reference to concrete movement model |
| Vereiste 28: | 28. useful usage of "this" (if the code does not work without it) | Open | Not yet implemented |
| Vereiste 29: | 29. useful member function | Aanwezig | application/game_application.cpp |
| Vereiste 30: | 30. default values in function definition | Aanwezig | rendering/world_renderer.cpp |
| Vereiste 31: | 31. useful member variabel | Aanwezig | entities/entity_registry.hpp — next ID |
| Vereiste 32: | 32. useful getters and setters for member variables | Aanwezig | map/map_data.hpp — read and change cells; entities/entity_registry.hpp — lookup |
| Vereiste 33: | 33. correct usage of inline function | Aanwezig | common/math.hpp |
| Vereiste 34: | 34. useful template function or class | Aanwezig | engine/fixed_step.hpp, physics/spatial_grid.hpp |
| Vereiste 35: | 35. useful friend function or class | Open | Not yet implemented |
| Vereiste 36: | 36. everything in one or more self-made useful namespace(s) | Aanwezig | world/world.hpp; meaningful namespaces |
| Vereiste 37: | 37. 2 useful unsigned chars or other better usage of memory efficient type | Aanwezig | map/map_data.hpp; Terrain and Object; tanks/team_color.hpp |
| Vereiste 38: | 38. at least 4 useful const references for variables | Aanwezig | tank.cpp, tank_renderer.cpp, world_renderer.cpp (two) |
| Vereiste 39: | 39. at least 4 useful const references for functions | Aanwezig | Tank::step, drawTank, drawWorld (two parameters); also GameAssets::load |
| Vereiste 40: | 40. 2 useful and correct smart pointers | Open | Old per-entry unique_ptr replaced by canonical registry; do not add artificial smart pointers |
| Vereiste 41: | 41. dynamic memory allocation (new) | Open | Containers allocate dynamically, but no explicit new |
| Vereiste 42: | 42. dynamic memory removing (delete or kill children) | Deels | RAII caches and containers release resources; explicit delete not present |
| Vereiste 43: | 43. 2 useful (modern) call-by-references | Aanwezig | ui/menus.cpp — volume and paused references |
| Vereiste 44: | 44. useful string class usage (c++ functionality) | Aanwezig | rendering/game_assets.cpp |
| Vereiste 45: | 45. useful container class | Aanwezig | entities/entity_registry.hpp, editor/editor_history.cpp |
| Vereiste 46: | 46. useful usage of nullptr | Aanwezig | world/player_interaction.cpp — no eligible vehicle |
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

## v0.2.41 — Strategic construction and capture

### Previous release

Install over v0.2.40 (including its existing colored RTS Sci-fi assets). Extract the ZIP directly into the project root, overwrite source and documentation, and merge assets without deleting the other asset folders. No source files need manual deletion. Clean/rebuild to refresh copied textures. GitHub has not been changed.

### Map editor and spawning

The Bases palette contains eight neutral-by-default construction platforms and eight already completed buildings. Use the editor team selector for completed buildings; use right-click properties to change a platform's initial owner (Neutral plus all 14 team colors). Neutral is not a playable team. The old Spawn point tool has been removed. Normal matches require at least two differently owned completed Main Buildings; single-team playtests and the training range require one. All other buildings are optional. Team template produces two operational HQs. Select an HQ to show its spawn circle; the Radii toggle shows all HQ circles in the editor. Up to eight player slots are assigned round-robin to available HQ teams. Spawns search safe positions within 220 world pixels of any surviving friendly HQ; no old spawn fallback. Without an operational HQ, deployment is refused until another is built. Victory/defeat handling remains planned.

Map v11 uses owner ID 14 for neutral platforms, preserving existing structure IDs. Older maps load with terrain and objects intact (retired IDs from versions 7–9 are still discarded); legacy spawn markers are cleared, not automatically replaced. Add team Main Buildings before starting a match and save under a new map name to preserve the original. Existing team-owned completed buildings work immediately. Current simulation state is not saved in editor maps.

### Gameplay

- Walk within 125 world pixels of a site center to capture it. Only living deployed player infantry on foot count; vehicles and AI do not capture. Multiple allied infantry accelerate capture; opposing teams contest and pause it. Progress decays when no attacker is present. Neutral and owned unbuilt sites are capturable. An owned completed building must first be destroyed.
- Left-click a visible neutral or friendly site/building to select it; right-click also selects visible hostile buildings (left-click remains fire against hostile targets). The panel at the top left shows ownership, price, health or construction progress. Click Build on an owned site, if the team has enough resources. The full cost is deducted once. No cancellation, capture, damage, healthbar or bonus during construction. A tinted building preview and labeled progress bar show the process. Completed buildings receive full HP and activate effects. Enemy projectiles damage completed structures; friendly fire does not. Destruction immediately restores a neutral platform. Construction and capture continue while the tactical map/scoreboard is open; the local pause menu pauses the match as before.
- Owned structures and sites grant a small 160-pixel visibility radius to their team for remote selection. Radar unlocks both maps, not additional long-range sight. Main Building and Radar provide non-numeric redundancy. All numeric benefits use at most five completed buildings of each type per team, with no ownership limit. Healing has a global 1% max-HP/second contribution per building, plus another 1% for each in range (both counts capped at five). Oil is the display name for the existing Fuel resource slot. Resource and regeneration rates use one simulation second as the balance tick, not one 60 Hz frame. Fractions accumulate. Energy adds 20% to respawn countdown speed and defense-turret shot frequency per plant, capped at +100%; ammunition reload durations are unchanged. Vehicle speed is boosted by 10% per refinery, up to 50%.

### Provisional structure balance

| Structure | HP | Capture (s) | Build (s) | Cost | Effect per completed structure |
|---|---:|---:|---:|---|---|
| Radar Station | 600 | 6 | 10 | 75 CR + 10 EL | Map access |
| Oil Refinery | 750 | 6 | 12 | 80 CR + 10 ME | 2 oil/s, +10% vehicle speed |
| Vehicle Repair Center | 850 | 7 | 15 | 100 CR + 20 ME | 1% HP/s, 2% within 180 px |
| Hospital | 700 | 6 | 12 | 80 CR + 10 EL | 1% HP/s, 2% within 180 px |
| Electronics Plant | 650 | 6 | 10 | 65 CR + 10 ME | 2 electronics/s |
| Metal Processing Plant | 800 | 6 | 10 | 60 CR | 3 metal/s |
| Main Building | 1500 | 10 | 25 | 150 CR + 40 ME + 25 EL | Spawn reference (220 px) |
| Energy Plant | 900 | 7 | 15 | 90 CR + 15 ME + 10 EL | +20% respawn/turret rate |

See `src/world/structure_specs.hpp` for balance and `src/world/structures.cpp` for the validated simulation rules. Existing starting resources and salvage remain unchanged. Upgrade mechanics, live infantry/vehicle switching via a dedicated spawn plate, AI building attacks, engineer building repair, LAN replication and victory rules are not included.

### Verification and limitations

Linked C++17 simulation tests passed for capture, contesting, payment, projectile immunity and destruction, recapture, capped energy/oil effects, turret cooldown, healing, spawn, reset, map round-trip and friendly structure visibility. The 16 new neutral platform PNGs match the corresponding building alpha channels in both resolutions. All translation units passed C++17 syntax checks with warning-as-error using temporary raylib declarations. Native Windows/raylib rendering and performance have not been tested here. Previous release notes below are historical.

