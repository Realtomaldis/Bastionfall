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

The launcher builds the editor target and creates [Blackthorn Hollow Endless](docs/BLACKTHORN_HOLLOW.md#endless) in `Content/BlackthornHollow_Company2` on the first run. It builds the scenery and imports the [skeletal meshes](docs/BLACKTHORN_HOLLOW.md#skeletal-animation) locally. Choose **Endless** to try directional combat. Earlier maps stay in place. Press **Play** at the default Player Start and choose **Enter village**. Press **M** twice to find the barracks. Walk between the red standards and through the doors. Compare the Footman and Archer portraits, roles, stats and prices. Select a card with the mouse or **1** and **2**, then click the gold button or press **Enter** to recruit. The [new recruit](docs/BLACKTHORN_HOLLOW.md#watch-the-patrol) salutes outside before setting off. See [village services](docs/BLACKTHORN_HOLLOW.md#village-services) for the five locations and a short purchase test. Each session starts with a fresh roster. The host can press **Y** to advance three hours, **U** to step through the [weather](docs/BLACKTHORN_HOLLOW.md#time-weather-and-performance) or **T** to toggle a storm.

### Repository checks

    git lfs fsck
    git diff --check
    git diff --cached --check

Check the M1 layout with Python 3.9 or later, without launching Unreal. With a C++20-capable `g++` on the path, the suite also exercises the patrol routes and poses.

    python -B -m unittest discover -s Tools/Blackthorn -v

Keep generated build files and caches outside version control.
Track Unreal assets through Git LFS.
Record Windows playtests separately from cloud verification.
