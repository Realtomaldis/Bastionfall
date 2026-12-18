# Bastionfall

**The Seventeenth Winter** · Unreal Engine 5 · Windows x64 · Solo and private co-op for up to four players

The sun has not risen in seventeen years. From above the last village, you post a Footman at the ford. When the line buckles, you take control of that same defender. When you leave, the Footman returns to the post and the siege continues.

## Start here

The Third Person C++ template passed M0. [Blackthorn Hollow](docs/BLACKTHORN_HOLLOW.md) is in progress. The M1 walkthrough has a separate level and keeps the Third Person map as the project default. Alpha 0.15 is a separate JavaScript/WebGL prototype and a reference for controls, rules and pacing.

| If you want to… | Read |
| --- | --- |
| Understand Binding, the economy, classes and enemies | [Game design](docs/GAME_DESIGN.md) |
| Build the first environment or review a screenshot | [Art direction](docs/ART_DIRECTION.md) |
| Find the next task and its acceptance checks | [Development milestones](docs/MILESTONES.md) |
| Work on the project with a coding agent | [Repository instructions](AGENTS.md) |

## First playable goal

Build **one complete encounter in Blackthorn Hollow**. Start on the north road with a clear view of the keep. Place a Footman, defend against the Waxbound, take direct control, then release the defender and watch them return. The encounter needs a win, a loss and a clean restart. The same road must read well from the command camera and at eye level in the rain.

## Build and play on Windows

### Verified development environment

| Component | Version |
| --- | --- |
| Unreal Engine | 5.9.0 |
| Engine build | 61469031 |
| Visual Studio Community | 18.x |
| MSVC | 14.52.37032 |
| Windows SDK | 10.0.26100.0 |
| Platform | Windows x64 |
| Build target | BastionfallEditor |
| Configuration | Development |

### Building from a fresh checkout

Install Git LFS and the Visual Studio Game development with C++ workload.
Close Unreal Editor before compiling.

Run from the repository root in PowerShell, adjusting the engine path if necessary.

    git lfs pull
    git lfs fsck
    & "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" BastionfallEditor Win64 Development "-Project=$PWD\Bastionfall.uproject" -WaitMutex

Open Bastionfall.uproject after a successful build.
Press Play, verify movement, camera rotation and jumping.
Stop and repeat the test.

### Open Blackthorn Hollow on Windows

Close Unreal Editor and run this from the repository root on the M1 branch after Git LFS has downloaded the template.

    powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Tools\Open-Blackthorn.ps1

The launcher builds the editor target and creates [Blackthorn Hollow Endless](docs/BLACKTHORN_HOLLOW.md#endless) in `Content/BlackthornHollow_Reform` on the first run. It builds the scenery and imports the [skeletal meshes](docs/BLACKTHORN_HOLLOW.md#skeletal-animation) locally. Choose **Endless** to try directional combat. Earlier maps stay in place. Press **Play** at the default Player Start and choose **Enter village**. Press **M** twice to find the barracks. Walk between the red standards and through the doors. Compare the Footman and Archer portraits, roles, stats and prices. Select a card with the mouse or **1** and **2**, then click the gold button or press **Enter** to recruit. The [new recruit](docs/BLACKTHORN_HOLLOW.md#watch-the-patrol) salutes outside before setting off. See [village services](docs/BLACKTHORN_HOLLOW.md#village-services) for the five locations and a short purchase test. Each session starts with a fresh roster. The host can press **Y** to advance three hours, **U** to step through the [weather](docs/BLACKTHORN_HOLLOW.md#time-weather-and-performance) or **T** to toggle a storm.

### Repository checks

    git lfs fsck
    git diff --check
    git diff --cached --check

Check the M1 layout with Python 3.9 or later, without launching Unreal. With a C++20-capable `g++` on the path, the suite also exercises the patrol routes and poses.

    python -B -m unittest discover -s Tools/Blackthorn -v

Keep generated build files and caches outside version control.
Track Unreal assets through Git LFS.
Record Windows playtests separately from cloud verification.

### Animation tools and Mixamo

The project requests the bundled animation, camera, cloth and effects plugins where installed. Run the following in Windows PowerShell from the project root to check engine plugin descriptors and open Adobe Mixamo and the local inbox. Use `-EngineRoot` for a custom engine folder.

    .\Tools\Prepare-Animation.ps1

Sign in directly at [Mixamo](https://www.mixamo.com/). Use one character for the whole batch. Download a T-pose with skin as `Art/Mixamo/Base.fbx`. Download motions without skin into that folder with distinct names. Choose FBX Binary, 30 fps and in-place for locomotion where supported. Start with idle, walk and run. Keep only one skeleton per batch. Close Unreal and run the normal project build before importing.

    .\Tools\Prepare-Animation.ps1 -Import

Inspect the source skeleton and preview clips under `/Game/MixamoLocal/Batch1`. Each import creates a fresh batch. These files stay local. Do not reference them from shared maps or redistribute raw Adobe files. The importer leaves the active animation graphs unchanged. Retarget from the Mixamo skeleton to the intended character with IK Rig and IK Retargeter, then check foot contact, root movement and weapon grip before replacing gameplay clips.

[Blender](https://www.blender.org/download/) is used for FBX authoring. Epic's Game Animation Sample is a separate reference project available through Fab. Keep it outside this checkout. Check license terms before using third-party content or Cascadeur exports.

### Preview Sword and Shield on the Footman

Close Unreal after generating the Reform level and importing the Mixamo pack. Run from the project root in Windows PowerShell.

    powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Tools\Prepare-Animation.ps1 -Retarget

The tool selects the latest batch with Sword and Shield clips. Override with `-Batch 2`. Each attempt creates a fresh local Footman folder. The original Blackthorn body, sword and shield come from `Tools/Blackthorn/footman_v2.py` and share a 20-bone T-pose skeleton. Regenerate the three project-owned FBXs with `blender -b --python-exit-code 1 -P Tools/Blackthorn/footman_v2.py`. Mixamo source copies and generated animations stay local under MixamoLocal.

The editor bake transfers component rotations and checks ten limb directions against X Bot on every key. A mismatch of one degree or more fails verification. In the reported Clips folder select one FM_V2_FK_ animation in the Content Browser. The body alone is unarmed. To preview the equipment, face an open space in a realtime perspective viewport, then choose **File → Execute Python Script** and run `Tools/Preview-Footman.py`. Both separate meshes follow the body's pose. Delete the three selected transient actors before previewing another clip. Alternatively add BH_FootmanV2Sword and BH_FootmanV2Shield from Rig under **Preview Scene Settings → Additional Meshes** in the animation editor.

Check idle, walk, block and slash for shoulder twist, foot sliding and weapon clearance. The map retains its authored Footman by default.

### Play with the modular Footman

Close Unreal after checking the FK clips. Run these commands in Windows PowerShell from the project root.

    powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Tools\Prepare-Animation.ps1 -ApplyFootman
    powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Tools\Open-Blackthorn.ps1

Wait for `Footman gameplay ready` before launching. The first command builds a local Animation Blueprint, Blend Space and gameplay copies from the newest numbered FK run. AI controls horizontal travel. Play screens 039 Slash, Slash 3 (035 or 036) and 005 Attack 4 for spins. The return slot (035 Slash 2 on disk) and any rejected attacks use the approved take with the least combined hip and shoulder travel. To update existing active melee kits from their retargeted clips, run the same command with `-RefreshMelee` in place of `-ApplyFootman`. The refresh prints the exact FK assets. Check the Play log for `BHDuel` exclusions and final assignments. Block variants cover guard and parry, impact variants cover rebounds, crouch idle covers kneeling and block idle stands in for the greeting. Unused pack actions such as spell casting have no gameplay trigger.

Press Play, recruit a Footman and check marching, sprinting, blocking, attacks and equipment. Look for `BHCompany activated` and `BH_FootmanV2` in the Output Log. This override applies in editor builds only. To restore the map default, close Unreal and rename `Saved/FootmanLoadout.txt` to `FootmanLoadout.disabled`. Keep all Mixamo assets local.

### Grounded gameplay copies and Archers

Close Unreal, run `-ApplyFootman` again to refresh existing gameplay copies, then run the following command with the imported X Bot archery pack present.

    powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Tools\Prepare-Animation.ps1 -Archers

This selects the highest numbered import batch containing standing animations. Use `-Batch 2` to select a specific batch. The command retargets into a fresh Archer folder, creates an Animation Blueprint and Blend Space and activates the local Archer loadout. The original hooded Archer and separate bow are generated from the project's road company art with `blender -b -P Tools/Blackthorn/footman_v2.py -- --archer`. The bowstring follows the hands at runtime. The standing block and looking idle substitute for the Archer's kneel and greeting.

Each gameplay bake checks the lower boot sole against the animation origin at every key. Check terrain transitions and blends separately in Play. Recruit both roles, watch them form up on the hill and follow the Archer's release during a wave. To disable the Archer override, rename `Saved/ArcherLoadout.txt` while the editor is closed. Each role can be enabled independently.

### Enemy animation sets

With the local Footman and Archer loadouts active, close Unreal and run the following in Windows PowerShell.

    powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Tools\Prepare-Animation.ps1 -Enemies

Wait for `Enemy gameplay ready`, then launch Blackthorn Hollow as usual. The installer reads the FK runs selected by the two friendly loadouts. It builds new local Animation Blueprints, Blend Spaces and action copies for all three enemy types. The player body, Footmen, Waxbound and Wardens share the same attack screening. Wisps use an aiming walk. The editor bakes posture and movement changes into the local copies before correcting foot height. The original Mixamo assets remain local. No shared map resave is needed.

In Endless, check the Waxbound's low lunge, the Warden's wide maul swing and the Wisp's draw and recoil. Watch weapon visibility during spawn and death. Check each enemy on the hill and look for the three `BHCompany activated` paths in the Output Log. To revert one role, close Unreal and rename its file in Saved (`WaxboundLoadout.txt`, `WardenLoadout.txt` or `WispLoadout.txt`) to end in .disabled.

The original project models and weapons come from `Tools/Blackthorn/raiders.py`. Generate their modular versions using `blender -b --python-exit-code 1 -P Tools/Blackthorn/raiders_v2.py`.

### Sword and Shield player and village AI

Close Unreal first. The player installer needs the working local Footman loadout and its original FK clips on this computer. It keeps those assets intact and creates a separate numbered Player folder, Animation Blueprint, Blend Space, first-person arms and gameplay clips. The new arms come from the project's own modular Footman design and can be regenerated with `blender -b --python-exit-code 1 -P Tools/Blackthorn/footman_v2.py -- --player`. The body, sword and shield share the Footman's skeleton. Local Mixamo content stays off Git and loads only in the editor.

    powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Tools\Prepare-Animation.ps1 -Player
    powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Tools\Open-Blackthorn.ps1

Wait for `Player gameplay ready` before launching. Look for `BHCompany activated /Game/MixamoLocal/Player` and `BHPlayer bound` in the Output Log. To return to the previous player presentation, close the editor and rename `Saved/PlayerLoadout.txt` to `PlayerLoadout.disabled`.

First-person combat uses the camera-mounted weapon kit and articulated arms. The imported player clips and modular equipment remain on the world body in command view. Start Endless and check for `BHPlayer camera sword and shield` in the Output Log. No animation reimport is needed for this change.

#### Play checks

- Before Endless, hire both classes. Watch a patrol through the barracks yard and past the forge. Look for paired drills, conversations, archery practice, prayer, food stops, rain shelter and the watch fire. Practice uses existing combat and idle poses without applying damage.
- Start Endless and listen for one bell per muster. In the first-person view check shield visibility, the three swings, guard, parry, jump with a jump clip installed, sprint and entering a shop. Switch to command view and check for one body, both weapons and no floating first-person arms.
- Test a crowded bridge, obstruct a route with the player, then step away. The host uses available NavMesh paths checked against the village's walkable cells. On levels without navigation data it searches those cells directly. Check weapons, feet and slopes on the southern road.
- During a multi-road wave, watch a cleared squad reinforce a pressured road, then regroup on the next warning. Try drawing a grunt away and dodging a brute. The original attack target must still be visible and in reach at contact. Watch archers retreat and melee soldiers move around a stationary caster.
- Repeat with a guest in a separate process. Check that guards agree on targets and health, an out-of-range swing cannot deal damage, a disconnect releases recruits, and rewards arrive once per completed round.
