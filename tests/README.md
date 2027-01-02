# Headless regression tests – Annihilation Protocol 0.5.3

Run from the root of the full project (including its original maps).

- Windows CMD / MinGW: `tests\run_headless.cmd`
- Linux / GCC: `bash tests/run_headless.sh`

Tests compile only the map, simulation and networking code and require C++17,
not raylib. Temporary builds and map files are removed. The local networking
test uses UDP discovery port 27644 and TCP ports 28749 to 28752; close other copies of
the game first. Firewall or sandbox restrictions can prevent socket tests.

## Verified in the development environment

- Circular team vision crosses buildings and barriers as in 0.4.4; test opaque Shroud, normal light Fog of War, object memory, shared sight and reset. Physical collision and roof effect coverage remain separately tested.

- Real infantry and tank magazines reach zero. The first attempted shot on an empty weapon produces one personal warning. Reloads and the final successful shot do not.
- Check the muzzle on all five infantry classes, the mirrored barrels of the Mammoth, Engineer reticle alignment, the 160 px repair limit and a 2 px wall at point-blank range.
- Check material-specific impact particles, pressure waves, suppressed flashes behind cover and distance-based smoke on both rocket types. Pausing must not add smoke.
- Drive and turn both specialist tanks while firing. Verify a single stream at the current muzzle, propagation, clipping at a wall and recovery in open space. Compare pulse count and damage against a stationary heavy tank. Drive out of a released beam to check that old contacts do not keep causing damage.
- The Microwave Tank fires for 360 ticks from cold and locks for 240 ticks. Test idle cooling, continuous trigger, exiting and entering a locked tank, HQ reload attempts and more than 160 pulses without resupply.
- A depleted repair tool produces its own energy warning.
- Team and personal events for capture, construction, rejected purchases, match results, and safe versus explosive crate handling. The headless tests inspect events before audio playback.
- Explosive crate destruction produces no salvage or resources; safe opening pays out, and respawn restores the configuration.
- Engineers on foot take 36, 42 or 60 seconds to capture a site. Two Engineers at the same platform take the same time as one. Mounted Engineers and other classes cannot capture. Enemy infantry still contests.
- All five infantry classes deploy with twice their previous starting and maximum health.
- Each 0.2 s of useful repair spends one unit of personal energy. Test an HQ with zero Metal, depletion, automatic recharge, switching tools, redeployment, a partially damaged tank and a blocking barrier.
- The capture zone draws below infantry. Projectiles and beams draw below the canopy and entrance markers.
- HQ emergency Electronics starts from zero, caps at the full engineer cost, replenishes after spending, does not stack per HQ, and does not change ordinary production of an Electronics Plant.
- AI chooses a missing engineer and buys one after the emergency reserve recovers; LAN synchronization includes the new HQ income.
- All ten existing .json map and prefab files load.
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
- Local UDP discovery, genuine TCP client/host, map transfer, 810+ synchronized
  simulation ticks and matching HQ health, repair energy, moving beam state, microwave heat and lock state.
- The developer and portable map-path selection was separately checked with C++17 and mocked raylib path/settings functions. The full headless suite passed again for 0.3.4.
- All C++ translation units pass a C++17 syntax check with the upstream raylib 5.5 header; two pre-existing misleading-indentation warnings remain in unmodified editor code. The native graphical build remains unverified.

Native graphics/audio, Windows build and discovery between physical machines
are not verified by these tests. The CMD script is provided for target-PC testing.

Extract the 0.5.3 update over 0.5.2. Keep the original assets and maps. All clients should run the same game version on protocol 72.

## 0.5.3 checks

The headless suite checks actual Phantom pistol impact, class-specific damage, stock, stealth during placement, tick 299 versus 300, blocked placement, friendly targets, platform conversion, damage credit, class change, match reset, a solo game with a bot and C4 replication between host and client on loopback.

For the graphical test, check H and a remapped grenade key near several building edges, the timer under roofs, the explosion sound and the appearance of an enemy charge at the edge of vision. Verify on two physical computers with protocol 72.

### CPU simulation sample

Linux GCC C++17 -O2 without raylib. Five alternating runs per version. Use teamScenario resized to 96 by 96, three layers, two alternating teams and 12 bots with profile i%7+1 and difficulty i%4, starting resources (1500,500,200,500). Call runAIFrame for 650 ticks starting at 1. Clear events after each tick. Exclude the first 50 ticks. Median of the five runs for each statistic in milliseconds.

| Version | Mean per tick | 95th percentile | 99th percentile |
|---|---:|---:|---:|
| 0.5.2 | 0.346 | 2.837 | 3.040 |
| 0.5.3 | 0.169 | 0.599 | 0.642 |

Reported end positions and health agreed across runs. This benchmark excludes graphics, audio and network processing. It measures the AI and simulation changes only. Frame pacing on the target PC still needs an interactive check.

## 0.5.2 checks

The automated suite verifies independent registry and map copies, nested previews, exception unwinding, invalid palettes, concurrent request rejection, selection in both directions, template wrap, deleted or invalid files and repeated cancellation and destruction.

Manual acceptance on Windows with two PCs

1. Host a lobby with several maps including an editor draft and a large playable map. Join from the second PC.
2. Browse forward and backward. While loading, check that chat and drawing continue and that starting the match or requesting another map is disabled.
3. Return to the menu during loading and reopen the lobby. Confirm the template is selected and no earlier result is applied.
4. Choose different team colors. Compare the preview, HUD, unit colors and team assignments on both machines. Start a game and exit normally.
5. Check terrain reset, object deletion and moving a building over its previous position. Try an invalid destination and verify that the original remains intact. Use a disposable map.

## New 0.5.1 regression coverage
- Real moving/sprinting Phantom remains cloaked; only successful fire reveals, ten-second reactivation and dry trigger verified.
- Normal and sprint movement, exhaustion and recovery; partial HQ ammo purchase and no charge for a full bank.
- Sustained flame leaves bounded, expiring ground fire; a victim receives damage with proper score attribution.
- Grenade inventory and expiry, fragment damage, smoke cloud lifetime; redeployment does not replenish the kit.
- Team order validation, cooldown, expiry and actual teammate AI response.
- Separate arena with all six friendly tank types and sandbox stock.
- Real local TCP connection deliberately closed with three undelivered ticks; resume using the original token and replay the missing frames; continue synchronized play with team order and sprint.
- Windows settings migration and UI layout require target-machine validation; code compiles with the raylib header.

## Combat and economy changes in 0.5.0

- Actual flame and microwave impacts against infantry, armor and buildings; microwave range strength and wall obstruction.
- Damage-over-time attribution, status expiry, suppression and disruption multipliers, critical tank movement and repair recovery.
- Production rates, exact resource accounting, insufficient-fuel resupply, separate Mammoth main/secondary ammunition banks, firing an available cannon and preservation of the mine kit on redeployment.
- Specialist AI selection with two visible enemy target types and synchronized LAN status effects.

Target-PC checks: compare the deployment statistics and income HUD with actual combat; inspect attached smoke, fire and sparks under roofs, verify the HUD at different screen sizes and test the new costs in an extended match.

## Match map selection

- Cycle past an invalid draft and a corrupt file in either direction, wrap to the built-in template, handle empty and invalid-only lists, and preserve the original files.

## Tactical AI scenarios

- Team Engineer allocation with one affordable Engineer, and actual paid deployment.
- All seven profiles repair a damaged friendly HQ. Construction prioritizes scarce Electronics and coordinates build orders.
- AI navigates around a wall and completes a full capture; repositions to fire around cover.
- Economic AI opens explosive loot safely, breaks non-explosive loot and collects salvage; Engineer recuperates a dry allied sentry and hacks an unmanned enemy tank. Mammoth switches and fires the secondary turret; Microwave fires in cooling bursts without overheat lock.
- Twelve bots, two teams, all four difficulty levels and seven profiles over 1,800 ticks; finite movement and nonnegative resources.
- Expert Economic bot configuration reaches the client; 720 synchronized match ticks with bot orders and host-only debug.

Target-PC checks: create a singleplayer match with all four levels, observe friendly tasks via Debug, compare capture and path choices on different custom maps, check movement around narrow doors for infantry and wide passages for tanks, watch Mammoth and Microwave combat, and repeat with a physical LAN client. With fog enabled, host debug must not display enemy AI data. Compare roof transparency, Shroud and Fog of War with 0.4.5a unchanged.

## Engineer and combat effects on the target PC

1. Walk towards a neutral platform and then a neutral defence turret. Zoom between 45% and 180%. The unbroken amber ring should turn mint at 125 px. Only the bar above the target should advance. Exit the range, change class or enter a vehicle.
2. Select the repair tool with 2. Aim at a damaged friendly tank, circle it and move the cursor closer. Check the muzzle and sight alignment. Try to repair through a thin wall. No health or energy should change behind cover.
3. Shoot a wooden crate, concrete wall and armoured target. Compare flashes, splinters, stone chips, sparks and sounds. Fire rockets through a doorway and check smoke and blast visibility from both sides of the roof.
4. Check the Mammoth's alternating main barrels and secondary gun. Confirm a single report per barrel. Compare volume controls for weapons, impacts and ARGUS. Test with audio muted.
5. Resupply at HQ with no ammunition left, arm a mine, recover a sentry and survive a vehicle explosion. Only the affected player should hear the corresponding ARGUS lines. An ordinary magazine reload should not announce resupply.

## Moving beams on the target PC

1. Aim across the direction of travel. Hold fire, drive forward and reverse, then turn the turret. With each specialist tank, verify that the whole stream stays attached to the muzzle without gaps or sideways steps. Repeat with a LAN observer.
2. Watch the narrow, two-wave microwave core extend from the barrel and fade near maximum range. Check that the flames fan out smoothly. Sweep both weapons across a doorway, then against a wall at close range. No hits should register through cover.
3. Release fire and turn away. The last part of the stream should continue briefly along its old direction. Fire a fresh burst while moving and check that the old tail never snaps back to the turret.

## Microwave and voice checks on the target PC

1. Deploy a Microwave Tank. Check that the heat bar and reticle change at 75%. From cold, fire continuously for six seconds. Verify the red lock, countdown and complete four-second cooldown. Holding fire should restart the beam only at zero.
2. Repeat in bursts. Release the trigger at the amber warning, then resume after cooling. Try reloading at HQ and changing drivers during a lock.
3. With ARGUS enabled, listen for Heat critical, Overheated and Weapon ready. Spend the last repair energy to hear Energy depleted. Confirm mute, voice toggle and voice volume.
4. Empty a finite weapon. Hold the trigger and check for one Out of ammo announcement. Try both seats of a Mammoth with two LAN players. Only the shooter should hear the warning. Check that normal reloads are silent on ARGUS.

## Combat checks on the target PC

1. Fire a shell, a microwave beam and a repair beam through a doorway. Check both sides at different zoom levels. Repeat while an ally fades the roof. From outside, only the exterior parts should be visible. Move inside to see the covered part.
2. Hold the flamethrower steady and sweep across an open doorway. Verify that flame tongues stop at the wall and pass through the opening.
3. Deploy an Engineer and approach a neutral platform. Check that the amber ring turns mint at the boundary, that progress pauses when contested, and that a second Engineer does not speed it up.
4. Repair a damaged friendly HQ with zero Metal. Check that a full charge restores 1,000 HP over 20 seconds. At zero energy the beam should restart after eight seconds. Verify the crosshair, energy bar and team resources on both peers.

## Audio and startup acceptance test

1. Start the game. Confirm the illustrated background, readable stage, progress and tip. Check a second launch at another resolution.
2. Open Settings → Audio. Use Test voice, change volume, disable ARGUS and save. Restart and confirm that the voice setting, commander name and bindings persist.
3. Walk across grass, sand, concrete, wood and metal. Stand still, then enter a vehicle. Check that infantry footsteps stop. Try a custom floor beneath an overhead roof.
4. Test the six engines, vehicle damage, throttle and braking. Hold and release both specialist weapons. Check for contact sounds on a target and silence after leaving the match.
5. Open an explosive crate safely, then shoot another. Only the safe payout should produce the pickup cue. Test mines, building capture, a contested site and a prolonged HQ attack.
6. In LAN, check that only your own team receives its HQ alerts. Finish a match with Settings open on one client. Return to the results screen and check for a single announcement. Draws are silent.

## Soundtrack checks on the target PC

1. Start with a 0.3.6 profile. Verify the commander, key bindings and earlier audio levels. The new Music slider starts at 38%.
2. From the main menu, open Settings → Audio. Click Next track five times with a short pause after each click. Check all five titles and the return to Iron Dawn. Test voice should lower the music during the announcement.
3. Disable music, save and restart. Effects and ARGUS should remain audible. Enable music again. Check master mute, the independent volume slider and resuming during a transition.
4. Switch from the lobby into a match. Verify that Redline Convoy transitions to Cold Front, Breach Vector, Relay Zero and back. Check that the scoreboard, tactical map and deployment lower the volume without restarting the song.
5. The editor alternates Cold Front and Relay Zero. A playtest uses the battle playlist. Return to the main menu and listen for Iron Dawn. Repeat with headphones and check for abrupt volume changes.
6. Confirm all five OGG files are included in the offline portable folder. In a disposable copy remove one file and check that another song plays and the game remains usable.

## Windows x64 portable release acceptance test (target PC)

1. Run `packaging\build_release.cmd` from the full source repository; verify it exits successfully and creates the version-labelled ZIP in `dist/`.
2. Extract on a clean Windows x64 10/11 test machine with no IDE, compiler or raylib installed. Disconnect from the Internet. Start the EXE from Explorer and from CMD with a different current directory; the main menu must load.
3. Check bundled maps and prefabs in the editor and LAN lobby. Save a custom map/prefab and change settings; restart and overlay a fresh release. The user files and settings must survive.
4. Check that the release ZIP contains no development files, compiler executables or non-system DLL requirements. Verify normal game exit, a singleplayer match, and host/join with two PCs on the same LAN.

The native portable build and clean-PC checks are pending. The release packaging is separate from the headless C++17 simulation tests.

