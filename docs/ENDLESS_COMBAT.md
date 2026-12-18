# Blackthorn Hollow combat pass

## Scope and changes

The reference encounter is the first three Endless waves on the four roads around the Bastion. UE 5.9 C++ drives the session. The Third Person pawn retains CharacterMovement. The Motion level adds [procedural skeletal animation](BLACKTHORN_HOLLOW.md#skeletal-animation) for the leader, first-person arms and nearby friendly and hostile units. No template map, class stats, shop costs, rewards or wave composition changed.

- [Endless](../Source/Bastionfall/Blackthorn/Endless.cpp) rechecks the intended defender, facing for melee, visibility and range on the host. A Wisp’s close swing can no longer hit at casting range. Units accelerate into their lane and leave more space around Wardens. The host stops resolving attacks when the Bastion falls.
- [Melee](../Source/Bastionfall/Blackthorn/VillageMelee.h) and [hands](../Source/Bastionfall/Blackthorn/VillageHands.cpp) start a remote player's opening wind-up locally. The host accepts or rejects it and starts buffered follow-ups. Right mouse cancels the queue while preserving a committed strike. Empty attacks can retry for 95 ms after slash contact or 75 ms after thrust contact. One success consumes the hit. Timing still depends on the host's 20 Hz siege update. A first sample up to 105 ms after contact can still land once. Longer hitches can skip an active window.
- [Guard](../Source/Bastionfall/Blackthorn/VillageGuard.cpp) and [pose](../Source/Bastionfall/Blackthorn/VillagePose.h) smooth motion, scale strides, pitch feet on the southern grade and vary breathing, anticipation, recoil and falls. The Archer draws a bow and the Wisp raises a focus. Shots leave at 0.18 s and reach the original target at 0.46 s. Flight is cosmetic and tracks the actor. Range and sight at contact decide damage. These are not free-flying collision projectiles.
- [HUD](../Source/Bastionfall/Blackthorn/VillageHUD.cpp) shows one incoming direction at a time. Amber brackets signal a close swing and green signals a cast. Contact ticks are cream on hit, blue on block and gold on parry. The hand pauses briefly on a confirmed strike without stopping world time. The camera impulse leaves control rotation alone.
- [Effects](../Source/Bastionfall/Blackthorn/VillageEffects.cpp) and [shared rules](../Source/Bastionfall/Blackthorn/VillageCombat.h) use one reusable instanced mesh component, the level’s cube and uniform material. Local trails, metal fragments, magical flecks, masonry debris and death dust expire without spawning particle actors or lights. Cosmetic contacts use an unreliable multicast. Missing packets can suppress sparks, reactions or sounds without changing health. The guard replicates its focus and reuses the existing action clock. The [audio bank](../Audio/README.md) adds nine original cues. Nearby sounds have distance falloff, pitch variation and a six-start limit per 100 ms.

## Phase 1, Part 2 — player combat

The first two strikes accept one buffered follow-up from 80 ms after the start. A fresh press within 420 ms after recovery continues the chain. Guard clears the queue and takes effect 140 ms after slash contact or 160 ms after thrust contact. Pressing up to 85 ms before guard becomes available can still earn a timed parry. Earlier holds block normally. The 200 ms melee parry window has a 720 ms cooldown.

The host favours targets near the aim direction and allows for the edge of a torso within the existing reach and sight checks. Movement input eases down at contact and while guarding. The HUD notch marks the last 200 ms before impact, regardless of shield cooldown. Gold warns of melee and green warns of a ranged attack. Confirmed hits briefly catch the wrist and leave a marker for 220 ms.

In Windows Play, try a three-hit chain and then guard during the second swing. Check that the second hit lands, the third cancels and the shield rises. Try an early hold, a timed parry, a second immediate block and a rear attack. Aim between two close enemies, then repeat with cover. Check diagonal movement and sprint recovery in both views. Repeat as a guest under latency and compare host damage with the local cues.

## Phase 1, Part 3 — combat presentation

Parries, counters and armour hits throw sparks. Blocks shed wood splinters. Nearby strides kick up small dust bursts and heavy hits scatter a wider ring. Footsteps stop adding marks when the shared pool is two thirds full. A separate random stream keeps fragment quality independent of combat rolls.

The red chevron shows the latest damaging blow for 1.2 seconds, relative to the current view. Blocked chip damage counts. A successful parry does not. A small lateral camera impulse follows the attack direction and respects `bf.ImpactKick`.

Raiders finish their existing fall and hold the last pose without collision. They fade over the final 1.5 seconds of a 5-second lifetime. The oldest leaves early when a seventeenth body arrives. Defenders still use their downed and recovery rules.

In Windows Play, compare parry and block contacts in first person and from above. Turn after a side hit and check the chevron follows the original bearing. Check the hill and bridge for floating dust or bodies. Verify that the next wave starts while bodies remain, including on a guest joining after a fall.

## Verification

Linux source checks passed with Python unittest discovery and GCC C++20. The [skeleton test](../Tools/Blackthorn/test_skeleton.py) samples eight actions at 120 Hz across the five roles, three heights, three sides and two distances. It checks joint continuity, planted feet and first-person contact timing. The [encounter test](../Tools/Blackthorn/test_combat.py) also passed with address and undefined-behaviour sanitizers. It samples timing offsets, poses, effect quotas and lifetimes. It does not run Unreal, physics, actual replication or GPU code.

### Windows checklist

1. Close Unreal. In PowerShell run the following on a clean checkout.

```powershell
Set-Location C:\Dev\Bastionfall
git switch m1/blackthorn-hollow
git pull --ff-only
git lfs pull
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Tools\Open-Blackthorn.ps1
```

2. Confirm the Motion map opens and the Rigs folder contains three skeletal meshes. Check the Output Log for missing bones or centimetre scale warnings. The launcher builds BastionfallEditor Win64 Development and imports missing WAVs. Use Play in Selected Viewport. Choose Endless and hire a Footman and Archer during preparation. Wait at least 30 seconds and verify that both purchases leave the panel open and no enemies arrive. Exit and press Enter to start wave one. Follow the north approach on foot. Move forward, strafe, back up and hold Shift. Check hand lag on turns, steps and sprint transitions.
3. Strafe left and right, aiming high and low before swinging. Compare the wind-up, follow-through and return to idle. Click left during recovery twice for the three-hit chain. Repeat with right mouse held after queuing. Confirm only the committed blow lands. Strike empty air and behind cover. Expect a swing without contact ticks or impact audio. Raise right mouse in the last 0.20 s before a frontal melee hit. Compare the gold parry with an earlier blue block. Step out of reach during wind-up. Check that no other unit inherits the hit.
4. In wave two watch arrow and Wisp releases. Break sight during flight. Confirm a blocked path causes no damage. In wave three compare Warden spacing, recoil, dust and slower fall. Press Tab for command view, T for rain and Y to advance time on the host. Inspect both bridge and southern slope. Let one lane reach the keep. Check the HP change, debris and crack cue, then defeat and restart. Verify each player receives 85, 90 and 95 crowns for the first three clears, once each. Compare the preparation arrows and deployment roads on host and guest.
5. In the console compare `bf.CombatFX 0`, `1` and `2` (off, 48 or 128 marks). Trails use at most half the pool. Bursts reduce beyond 11 m and 22.5 m and stop beyond 42 m. Compare `bf.ImpactKick 0` with the default `bf.ImpactKick 0.55`. Use `stat unit`, `stat game`, `stat RHI` and `stat memory` on a quiet road and at the same camera position during repeated busy waves. Check that the fragment component count stays at one after its first use and no marks remain visible after a second of calm.
6. Repeat with two PIE players, Play As Listen Server and separate windows. Start Endless on the host and enter the village on the guest. Watch the guest from the host window. Check for a single visible leader and compare the direction of a guest attack, parry, rejected purchase, simultaneous hits and wave rewards. Add latency and packet loss through network emulation. Disconnect the guest during a cast, verify no retargeted damage or lingering recruits, then test a late join. Check a packaged Windows build separately, including cooked audio.

## Remaining production work

Windows build, editor play, packaged build, multiplayer and frame cost are unverified. The highest priority is a two-player capture comparing input, contact and sound under latency. Check predicted swing corrections, shot tracking near cover, crowd intersections and ground contact on uneven paving. Blade arcs still use reach and angle checks with line of sight. Pose recoil is cosmetic. Authored attack montages, full-body foot IK, cloth simulation, recorded performance audio and custom Niagara assets would need content production and editor validation.

The current encounter has a damageable keep. It has no firing towers, explosion abilities, critical-hit roll or dedicated dodge action. Those events were left out to preserve balance and avoid misleading cues.


## Checking close combat in Play

The editor reads the installed modular clips at session start. It measures pelvis and shoulder turns across the full take, torso inversion, the blade or maul tip crossing the centre line, and the raised guard. The automatic review excludes turns over 105 degrees at the hips or 142 degrees at the shoulders. All melee attacks also have cumulative travel limits of 180 degrees at the hips and 260 at the shoulders. The four-slot kit always excludes its Slash 2 return. Rejected slots use the approved take with the least combined travel and its own contact timing when available. If none pass, the role uses the map defaults. Check the Play log for `BHDuel` assignments. Falls may go horizontal. The selection is local to the session and leaves source animations untouched.

Search the Output Log for `BHDuel`. Each melee role reports the chosen takes and contact fractions. Exclusions list motion measurements. If essential clips or all attacks fail review, the role retains its map defaults. Original map clips already use authored contact frames.

1. Start Endless with one Footman. Watch from the side. Both fighters should settle into range before contact. Look for the raised defence and the incoming weapon arriving together, with no sideways dodge during contact.
2. On a parry, check for one recoil and one counter. The first contact is due at 0.32 seconds and the reply at 0.71 seconds on the same host clock. These are timing targets. Reach depends on model proportions and terrain.
3. Check a Warden and two-on-one fights. Verify that a second target or a death cannot transfer a pending hit. Repeat with a guest and check that the same action resolves on both machines.

For a local check, face an open street on foot in Endless. Set `bf.CombatFX 2` and then `bf.PreviewCombatFX 1` in the console. Look for sparks on the left, splinters on the right, dust below and a right-hand damage chevron with camera feedback. This preview leaves health and attack timers unchanged.
