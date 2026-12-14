# Bastionfall

**The Seventeenth Winter** · Unreal Engine 5 · Windows x64 · Solo and private co-op for up to four players

The sun has not risen in seventeen years. From above the last village, you post a Footman at the ford. When the line buckles, you take control of that same defender. When you leave, the Footman returns to the post and the siege continues.

## Start here

This repository starts the Unreal edition. The design and development instructions are in place. The first Unreal project and playable map are still to come. Alpha 0.15 is a separate JavaScript/WebGL prototype and a reference for controls, rules and pacing.

| If you want to… | Read |
| --- | --- |
| Understand Binding, the economy, classes and enemies | [Game design](docs/GAME_DESIGN.md) |
| Build the first environment or review a screenshot | [Art direction](docs/ART_DIRECTION.md) |
| Find the next task and its acceptance checks | [Development milestones](docs/MILESTONES.md) |
| Work on the project with a coding agent | [Repository instructions](AGENTS.md) |

## First playable goal

Build **one complete encounter in Blackthorn Hollow**. Start on the north road with a clear view of the keep. Place a Footman, defend against the Waxbound, take direct control, then release the defender and watch them return. The encounter needs a win, a loss and a clean restart. The same road must read well from the command camera and at eye level in the rain.

## Bring the Unreal project into this repository

1. Clone the repository on the Windows development PC. Keep the original prototype elsewhere.
2. Record the installed UE5 version and check that the matching Windows C++ tools are available. If you already have a working Unreal project, use that copy as the starting point.
3. For a new project, create **Games → Third Person → C++** with the standard variant in a separate, empty working folder. Name it **Bastionfall**. Launch the template, press Play, verify movement and close the editor.
4. Copy the project files into the clone so that `Bastionfall.uproject` sits beside this README. Bring across the authored `Config/`, `Content/`, `Source/` and any required project plugins and build resources. Keep the repository's Git metadata and documentation intact.
5. Review `git status --short`. Check asset provenance and large-file handling before staging binary content. Leave engine installations, caches, generated output and credentials outside the commit.
6. Open the project from the clone and repeat the movement test. Once the project is committed, verify the same result from a clean checkout. Record the toolchain and the commands that actually worked here.

## Cloud and Windows checks

For a documentation-only checkout, the initial cloud check is small. Run these commands from the repository root in a POSIX shell.

```sh
git ls-files --error-unmatch README.md AGENTS.md .gitignore docs/GAME_DESIGN.md docs/ART_DIRECTION.md docs/MILESTONES.md
git diff --check
```

An empty diff passes the second check. Repeat it after edits. A cloud checkout can support design, source review and tests that its installed tools can run. Record an Unreal build, editor session or Windows performance result only after running it on a machine with the required tools. See [M0](docs/MILESTONES.md#m0-windows-project) for the first local check.
