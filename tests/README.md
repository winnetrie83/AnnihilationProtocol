# Headless regression tests – Annihilation Protocol 0.3.4

Run from the root of the full project (including its original maps).

- Windows CMD / MinGW: `tests\run_headless.cmd`
- Linux / GCC: `bash tests/run_headless.sh`

Tests compile only the map, simulation and networking code and require C++17,
not raylib. Temporary builds and map files are removed. The local networking
test uses UDP discovery port 27644 and TCP port 28749; close other copies of
the game first. Firewall or sandbox restrictions can prevent socket tests.

## Verified in the development environment
- Explosive crate destruction produces no salvage or resources; safe opening pays out, and respawn restores the configuration.
- Engineers only capture on foot: exact one-third rate at six seconds, completion after eighteen seconds, mounted engineers and non-engineers cannot capture, friendly non-engineers add no speed, enemy infantry still contests.
- HQ emergency Electronics starts from zero, caps at the full engineer cost, replenishes after spending, does not stack per HQ, and does not change ordinary production of an Electronics Plant.
- AI chooses a missing engineer and buys one after the emergency reserve recovers; LAN synchronization includes the new HQ income.
- All nine existing .json map and prefab files load.
- Bundled JSON seeding, user-file preservation, adding defaults on subsequent starts, missing bundle, identical source/destination and invalid destination handling.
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
- Local UDP discovery, genuine TCP client/host, map transfer and 340+ synchronized
  simulation ticks.
- The developer and portable map-path selection was separately checked with C++17 and mocked raylib path/settings functions. The full headless suite passed again for 0.3.4.
- All C++ translation units pass a C++17 syntax check with the upstream raylib 5.5 header; two pre-existing misleading-indentation warnings remain in unmodified editor code. The native graphical build remains unverified.

Native graphics/audio, Windows build and discovery between physical machines
are not verified by these tests. The CMD script is provided for target-PC testing.

This incremental patch includes the previous 0.3.3 Windows portable distribution changes and is based on the repository version 0.3.2. Extract it into the repository root, not into a new blank game
folder. It does not replace maps or existing assets; no new assets are needed. All clients must use LAN protocol 62.

## Windows x64 portable release acceptance test (target PC)

1. Run `packaging\build_release.cmd` from the full source repository; verify it exits successfully and creates the version-labelled ZIP in `dist/`.
2. Extract on a clean Windows x64 10/11 test machine with no IDE, compiler or raylib installed. Disconnect from the Internet. Start the EXE from Explorer and from CMD with a different current directory; the main menu must load.
3. Check bundled maps and prefabs in the editor and LAN lobby. Save a custom map/prefab and change settings; restart and overlay a fresh release. The user files and settings must survive.
4. Check that the release ZIP contains no development files, compiler executables or non-system DLL requirements. Verify normal game exit, a singleplayer match, and host/join with two PCs on the same LAN.

The native portable build and clean-PC checks are pending. The release packaging is separate from the headless C++17 simulation tests.

