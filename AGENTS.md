# Working on Bastionfall

This file applies across the repository. Follow the current task and keep changes focused on the requested milestone.

## Find the starting point

- Read [README](README.md) and the relevant row in [Milestones](docs/MILESTONES.md). For rules, consult [Game design](docs/GAME_DESIGN.md). For a change visible on screen, consult [Art direction](docs/ART_DIRECTION.md).
- Inspect the checkout and current diff before changing files. Preserve the developer's edits and assets. Use existing folder names, module names and engine version when present.
- If there is no `.uproject`, this is the planning stage. Run the documentation checks in the README. For onboarding, report that the project is pending. Avoid installing unrelated dependencies or creating a placeholder project simply to pass a build check.
- When asked to initialise Unreal, check the exact installed engine version and project layout first. Use the locally generated template or its verified equivalent. Keep the legacy browser prototype separate.

## Implementation conventions

- Target UE5 C++ for authoritative rules and reusable systems. Expose designer-tunable data, presentation and editor assembly through supported Unreal assets and Blueprints. Keep a small, playable path through each change.
- Represent class definitions separately from named defender instances. Give definitions stable identifiers. Keep ownership, post, orders, current health and selected oaths on the correct instance across Binding.
- A player has one command view or controls one living defender they own. Transfer control explicitly. Restore autonomous behaviour on release, incapacitation or disconnect as appropriate. Do not spawn a second copy of the character.
- Treat solo as a one-player host session. The host validates placements, payments, ability use, ownership and rewards. Replicate results. Local graphics settings must leave navigation, range, hazards and damage unchanged.
- Use the existing input system and expose actions for rebinding. Keep camera, UI and effects responsive without letting presentation decide match outcomes.
- Prefer measured costs over blanket optimisations. Profile a normal route and a busy encounter separately. Preserve visibility of placement, allies, enemies and danger at every preset.

## Assets and version control

- Work in the Unreal Editor for binary assets or use supported editor automation. Never hand-edit binary maps or create text files with Unreal asset extensions.
- Keep original and permitted project assets only. Record asset origin, permitted use and any required attribution on import. Review large binary files and the repository's large-file support before pushing.
- Keep source, content, project configuration and required build resources. Exclude generated caches and packaged builds. Avoid unrelated resaves, engine upgrades, destructive Git operations and unsolicited changes to repository visibility or deployment settings.

## Verification and handoff

1. Run checks appropriate to the changed files. For documentation, verify local links and run `git diff --check`. For code, discover the available build targets and tests before running them.
2. Check both cameras for changes to gameplay or environment. For network changes, exercise host and guest separately, including a denied action and a disconnect. For progression, check that replaying an event cannot pay twice.
3. Identify the actual test environment. Distinguish a source check, an editor play session, a packaged Windows run and a two-PC session. If the engine is absent, describe the exact remaining editor check and leave the result unverified.
4. Summarise changes, checks run, outstanding risks and the next playable check. Update milestone status when evidence supports it. Keep instructions readable for a developer using the browser and Windows editor together.
