# Headless regression tests – Annihilation Protocol 0.3.2

Run from the root of the full project (including its original maps).

- Windows CMD / MinGW: `tests\run_headless.cmd`
- Linux / GCC: `bash tests/run_headless.sh`

Tests compile only the map, simulation and networking code and require C++17,
not raylib. Temporary builds and map files are removed. The local networking
test uses UDP discovery port 27644 and TCP port 28749; close other copies of
the game first. Firewall or sandbox restrictions can prevent socket tests.

## Verified in the development environment
- All five existing .json map and prefab files load.
- Entrance marker category, non-solid canonicalization, prefab stamp and map roundtrip.
- Crate removal and effects, initial deployment invisibility, actual combat death, sequential respawn timers and particle expiry.
- Map format 20 validation and save/load, preservation of previous terrain
  and its rotation, logical layers, opacity, compact copying and group transforms.
- Actual overlapping floor/solid/roof layers, layer-wide style changes, add/delete/reorder
  and persistence, legacy object conversion, existing hous1_floor overlap, and
  whole-roof fade isolated to the relevant prefab instance.
- Grid-aligned barrier blocks, exact merged rectangles, open doorway and raycast,
  large barrier file and LAN transfer.
- Invalid save leaves the previous map readable; failed match spawn leaves
  the previous world intact.
- All four destroyed barrel types vanish, preserving color/scale events and salvage; movement/projectile barrier collision and filtered barrier erase.
- Unlimited installed turret reserve with normal reload, exactly 600 sentry rounds, friendly engineer recovery and no repeated reward.
- Tank destruction, driver and registered passenger ejection, 75% HP loss, no death screen, collision-safe landing, knockback, scaled blast and expiring burning fragments.
- 45 roof asset aliases, category assignment, interactive layer and independent collision, loot modes, random amounts, respawn, cover and salvage.
- Local UDP discovery, genuine TCP client/host, map transfer and 120+ synchronized
  simulation ticks.
- All game source files pass C++17 syntax checking with raylib 5.5 headers.

Native graphics/audio, Windows build and discovery between physical machines
are not verified by these tests. The CMD script is provided for target-PC testing.

This incremental patch is based on the previously delivered version 0.3.1. Extract it into the repository root, not into a new blank game
folder. It does not replace maps or existing assets; no new assets are needed. All clients must use LAN protocol 61.
