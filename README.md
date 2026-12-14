# Bastionfall

**The Seventeenth Winter** · Unreal Engine 5 · Windows x64 · Solo and private co-op for up to four players

The sun has not risen in seventeen years. From above the last village, you post a Footman at the ford. When the line buckles, you take control of that same defender. When you leave, the Footman returns to the post and the siege continues.

## Start here

This repository starts the Unreal edition. The design and development instructions are in place. The Third Person C++ template passed M0. Blackthorn Hollow is pending. Alpha 0.15 is a separate JavaScript/WebGL prototype and a reference for controls, rules and pacing.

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

### Repository checks

    git lfs fsck
    git diff --check
    git diff --cached --check

Keep generated build files and caches outside version control.
Track Unreal assets through Git LFS.
Record Windows playtests separately from cloud verification.
