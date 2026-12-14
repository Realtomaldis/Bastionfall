# Bastionfall · Development milestones

[Overview](../README.md) · [Game design](GAME_DESIGN.md) · [Art direction](ART_DIRECTION.md)

The Unreal edition starts with Blackthorn Hollow. Alpha 0.15 remains a separate reference. Milestone numbers describe work in the new engine and carry no assumptions about completed ports.

## Current position

| Work | State |
| --- | --- |
| Repository, design reference and agent guidance | Initial groundwork |
| M0 Windows project and editor build | Passed |
| M1 Blackthorn Hollow | [Walkthrough in progress](BLACKTHORN_HOLLOW.md) · Windows review pending |
| M2 first Incursion | Pending |
| Windows frame rates, live LAN and internet sessions | Unverified |

## M0 Windows project

**PASSED - 14 December 2026**

Tested commit 328474f. Unreal Engine 5.9.0. Fresh Windows checkout compiled successfully. Repeated movement, camera and jumping tests passed. All 753 Git LFS assets independently verified in Codex Cloud.

- Confirm the installed UE5 version and Windows C++ toolchain. Follow the [project setup](../README.md) and record the exact version in the README when established.
- Open the standard Third Person C++ template, build the editor target and press Play. Confirm that the character can move, turn and jump. Stop and repeat.
- Check in the project descriptor, source, project configuration and required content. Check that the generated folders stay untracked and any large assets have a workable transfer plan.
- Verify a clean checkout on Windows. Record the commit, build result, editor version and any local prerequisites. If a cloud checkout lacks Unreal, report its source checks separately.

**Exit check.** Launch from the clone without relying on the temporary template directory. Play twice. No missing modules or required assets.

## M1 Blackthorn Hollow

**In progress.** The [level generator and walkthrough](BLACKTHORN_HOLLOW.md) cover the first layout and camera pass. The first Windows build and level generation were reported working. Editor screenshots show the daylight layout. The [Living level](BLACKTHORN_HOLLOW.md#time-weather-and-performance) adds hinged shop doors, automatic service panels, animated scenery, time and changing weather. The [village interface](BLACKTHORN_HOLLOW.md#start-screen-and-hud) adds a title menu, class and item previews, explicit payment and a garrison ledger. The [Wilds walk](BLACKTHORN_HOLLOW.md#wilds-walk) adds six homes, planted verges, a continuous route around the keep, new riverbanks and a supported southern rise. Geometry and patrol checks pass in source. Unreal asset creation, movement, wet and clear captures, network behaviour and frame times still need Windows verification.

**Outcome.** A player can read the village from above and walk one finished stretch of it in the rain.

1. Block out the Bastion and four roads. Mark the chapel, graveyard, eastern river, bridge and southern rise with simple shapes. Reserve usable plots.
2. Finish the north road to the gate first. Give the gate a distinctive silhouette and build one detailed cottage. Use representative ground materials, grouped foliage and a working clear-to-rain transition.
3. Establish the rotating command camera, defender-height view and repeatable comparison positions. Test the scale of the road against the Footman and a wall preview.
4. Check that the widest zoom still shows the approaches. Walk beside the gate and along the verge. Correct camera obstructions before expanding decoration.

**Exit check.** Review matching clear and wet captures in both views, a short continuous walk and a first frame-time baseline. Identify the entrance, the approach and an open plot with labels hidden. Keep unfinished areas clearly identified.

## M2 First playable Incursion

**Outcome.** One short siege proves the identity of the game.

- Implement the [first encounter](GAME_DESIGN.md#first-encounter) with host-owned state. Include one named Footman, Waxbound, post assignment, a modest Crown budget and visible Bastion health.
- Add Binding, movement, a class action, release and return to post. Keep the simulation running while the camera changes. Ensure autonomous and player control never run simultaneously.
- Add one timber wall and a placement preview. Show the reason for an invalid placement. Verify a successful purchase charges once. Check path changes after construction and destruction.

**Exit check.** Save a win and a loss as test results. Restart both. Confirm stable identity, health and orders through three control changes. Repeat with a local host and guest to check that only the owner can Bind.

## M3 First private siege

**Outcome.** Two people on separate Windows PCs can complete the four-wave introduction.

- Add a private lobby, loadouts, readiness, pings, currency transfer, cooperative revival, a guest disconnect and a return to the same seat.
- Add Archer and Cleric play, a watchtower, a bridge, one upgrade path and possession chains. Test transferring from an elevated post to the road.
- End with the Bell Saint. Test the telegraphed toll, both altars and the last phase. Cover both a solo clear and a split-party clear.
- Package a Windows build and give both players the same revision. Test the point immediately after a guest is accepted, where the prototype previously failed. Record the join stage and error without private session codes.

**Exit check.** Compare party size, active defender, structure ownership, health and balances after joining and after reconnecting. Finish the wave together and award progress once. A same-machine test is useful but leaves the two-PC result open.

## M4 Four-player and performance checks

**Outcome.** The same encounter remains playable and legible on different PCs.

| Run | Procedure | Evidence |
| --- | --- | --- |
| Standard route | At 1920 × 1080 on Medium, repeat the north road, chapel, gate and bridge three times in each camera. Use a warm-up pass and record cold-start stalls separately. | GPU, CPU, RAM, build, resolution scale, preset, weather, average FPS, 99th percentile frame time and worst stall |
| Crowd | Repeat a fixed encounter with 4 players, 40 defenders, 100 player-built structures and 200 active enemies in heavy weather. Count entities at capture time. | Rendering and simulation costs, memory, network traffic and peak frame time, separate from ordinary play |
| Mixed quality | Compare Low and High during the same storm and flood. Place, rotate, cross and remove a player-built bridge. | Same hazards, collision, placement and traversal results. Intact bridge decks stay visible. |
| Network | Test two, three and four players. Include a late join, a guest disconnect and rejoin, and separate LAN and internet sessions. | Join outcomes, latency, corrections, duplicate payments, ownership and reward checks |

The standard-route target on a representative mid-range PC is **at least 60 FPS with a 99th percentile frame time of 25 ms or less**. Live measurements are pending. Capture the expensive frames and address the measured bottleneck. Record missing hardware tests explicitly.

## M5 Campaign and progression

Extend the proven encounter into a 16-wave siege. Introduce the rest of the roster in small groups with distinct actions, readable silhouettes and meaningful oaths at stages 3, 6 and 8. Add persistent Renown, Seals, mastery, unlocks, profile upgrades and Sandbox isolation. Expand the settlement kit to the remaining five maps one regional mechanic at a time.

**Exit check.** Validate save migration, no duplicate rewards, solo and party clears, profile persistence and a fresh install. Cover Campaign, Custom, Sandbox and The Long Night before calling the Windows release complete.

## Record each playtest

Use a short entry with the build or commit, machine, mode, map, camera, graphics preset, test steps, expected outcome, observed outcome and evidence. Mark the result **Passed**, **Failed** or **Untested**. Link a reproducible failure to the next change and rerun the same check.
