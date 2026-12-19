# Blackthorn Hollow · M1 walkthrough

[Project setup](../README.md) · [Milestone](MILESTONES.md#m1-blackthorn-hollow) · [Visual review](ART_DIRECTION.md#review-the-work-in-motion)

The walk starts on the north road facing the Bastion. Look for a tall central spire between two gate towers, a lamp beside a timber cottage on the right and a clearing on the left. This pass tests scale, sightlines, camera movement and light in the rain. The Reform level includes both the Company recruits and the three skeletal enemies in Endless. Placement and Binding remain future work.

## Residents

[Open-Blackthorn.ps1](../Tools/Open-Blackthorn.ps1) imports new or updated [resident FBXs](../Art/Blackthorn/Residents) into the local `/Game/BlackthornResidents` folder. Use the new Hearth map for routines. Existing Vale maps retain stationary residents. In Play, look for `BHResidents placed 16 of 16` in the Output Log. The four shopkeepers visit their forecourts within 5.4 metres of their doors. The other twelve alternate work, errands and roaming, then sleep in nine homes. Residents turn and nod to nearby people. Walking speeds are 1.2–1.45 m/s and evacuation speeds are 3.8–4.1 m/s on open ground. They slow for turns and doors. Steering is soft so a player cannot permanently block an evacuation.

| Who | Where to look |
| --- | --- |
| Priest, blacksmith, merchant and armorer | Chapel, forge, food shop and barracks, respectively. Approach each entrance to open the doors. |
| Three labourers | Woodcutters, cart and cooper |
| Six villagers | Well, bakehouse, scribe, potter, spinner and weavers |
| Three farmers | Croft, orchard and market |

For the Windows check, enter each shop on foot. Check feet against the rug, door clearance, the shop menu and weapon visibility. Use Tab to check street silhouettes from above. Start a wave during an errand. Check all 16 return inside, doors swing closed after everyone clears them and daytime routines resume after the wave. Watch the shared entrances at the cooper, scribe and bakehouse. Repeat with a late guest, then disconnect the guest in a doorway and check it closes. Restart Play to check the count stays at 16.

The 12 meshes are original Bastionfall work based on the supplied character sheets. The innkeeper inspired one villager variant. The armorer is an original design for the barracks. No external mesh or texture dependencies are required. Artists can rebuild the exports with Blender 4.3 from the repository root using `blender -b --factory-startup --python-exit-code 1 -P Tools/Blackthorn/residents.py`. This also reopens each FBX and checks its bind pose, weights, vertex colours and arm deformation.

## Endless

See the [combat pass and Windows checklist](ENDLESS_COMBAT.md) for timing, feedback and performance controls.

Close the editor and use the launcher below. The new folder includes the Wilds layout, four screens of thorn and a material that fades figures into view. The host selects **Endless** on the title screen. **Enter village** keeps the peaceful walkthrough available.

Hire guards and prepare for as long as needed. Outside menus, the host presses **Enter** on foot or in command view to start each wave, including the first. Recruits attack automatically. On foot, face a nearby enemy and click the left mouse button. Click again during recovery to queue a return cut and again for a straight thrust. The host checks the nearest visible target in the forward arc during the active window (2.26 to 2.75 metres). Hold the right button in a high diagonal guard to reduce frontal damage or raise the guard in the last 0.20 seconds to parry a melee hit. A parry delays the next attack. Step away during the wind-up to evade. Test misses behind a wall and verify that shop clicks and command view never start a swing. Watch the four approaches in command view with Tab. Follow a raider from the southern rise and another over the wide bridge. Check the fade, foot contact, attack motion and hit flash. Confirm that the HUD prompts the host to start each wave and shows remaining enemies and Bastion health.

Waxbound march in from wave one. Fragile Wisps attack at range from wave two. Heavy Wardens join in wave three. Each player earns 150 crowns for clearing wave one and 10 more for each successive wave. While troops reform, the banner lists roads in opening order with arrows relative to your camera. Each class deploys only on these roads. Waves 1–2 use one road, 3–4 use two, 5–6 use three and later waves use all four. The host shuffles the roads, opens each front 3.5 seconds apart and draws the remaining spawns randomly from those roads. Once a road has no living or scheduled enemies, its defenders reinforce threatened roads. Footmen move up to engage exposed Wisps while Archers provide cover. Downed recruits return at half health between waves. The leader recovers after seven seconds. At zero Bastion health the siege ends. Stop Play and start again to retry. The keep remains standing visually.

### Watching a duel
In Endless, check the host log for `BHCombat v3 host`. With three footmen approaching a lone raider, watch for one direct approach and a second fighter taking an open shoulder. The third should cover or find another opponent. Block a formation post, then move away and check that the waiting soldier returns. On a split wave, watch reinforcements favour the more urgent road and reform after the wave.

Hire a Footman and follow a patrol to a road during Endless. Watch in first person and from a low command view. Look for alternating swings, a raised guard, recoil and a return stroke. Archers and Wisps switch to melee against troops within 1.85 metres. Wardens favour blocking. Attacks from behind bypass the automated defence.

The host checks the original target again at contact, 0.32 seconds into a cut. A block takes one quarter damage rounded down with a minimum of one. A parry prevents damage and sets up a single counter at 0.71 seconds, dealing 150% damage rounded up if the attacker is still in reach and visible. Compare the same exchange on host and guest, including a downed recruit and a target leaving reach. Check for sliding feet, clipping and abrupt transitions into patrol.

## Environment rebuild

The launcher generates a separate `BlackthornHollow_Hearth` level. Close the editor before launching. Reuse the existing local recruit and enemy loadouts. Keep the earlier maps and their material assets. To revisit an existing Duels level, pass `-Folder BlackthornHollow_Duels`.

The [carved details](../Tools/Blackthorn/craft.py) and [landscape meshes](../Tools/Blackthorn/wild_meshes.py) are original geometry generated for Bastionfall. The concept images guided the silhouettes and materials. No image sheets are applied to the scenery.

1. Walk the north road in clear weather and rain. Check the tower slates, moving pennant, leaded glass and ridge dormers. Look along the paving at a low angle for flicker.
2. Cross both bridges. Walk down each bank and check the water stays below the deck. The arched rails follow the original flat walking surface.
3. Enter each shop and the keep. Check door swings, the menu and troop spawning. Use **Tab** to verify all four plots and approach lanes stay readable.
4. Check frame time with **stat unit** and **stat gpu** on the village walk and during a busy wave. Source triangle limits do not predict Windows frame time.

## Wilds walk

Hearth retains the chapel memorials and adds working doors to the nine assigned homes. The four shops and the castle still provide services.

1. On the north approach, look for the weaver’s hanging cloth and the croft’s stack of split logs. Check the exposed roots beside the pasture fence. Follow the wheel tracks to the gate.
2. Circle the keep to the west. A lane beyond the well leads to the orchard house. Continue past the barracks and chapel to the chandler’s shelves of wax pillars.
3. Take the road east across the wide bridge to the fisher’s house. Follow the bank path north to the footbridge and return beside the bakehouse. The river has a solid bed 70 cm below the water. Walk out on either sloping bank. Recruits use the main bridge.
4. Follow the southern lane past the smith to the woodcutter’s lean-to. Climb the rise to the cairns and turn towards the keep. Press **Tab** to inspect the route from above.

The cooper, scribe, potter and spinner occupy the former marked plots. Four unmarked sites remain reserved farther out. The [woodland pass](../Tools/Blackthorn/woodland.py) protects these plots, the lanes, eaves, patrol stops and bridge approaches. Spruce, fir, bare thorn and copper rowan have separate silhouettes. Trees use simple upright collision cores. Short grass, flowers and ferns have no player collision. The [crossing geometry](../Tools/Blackthorn/crossings.py) defines the banks, bridge fittings and the southern ramp.

## Dusk village

From the north road, the cottage on the right has a thick straw roof with a rolled ridge, crossed wooden spars and uneven eaves. The food shop opposite has blue slate and a striped awning. The bakehouse, west yard and far bank also use thatch. The barracks and chapel keep their slate roofs.

Plaster, cloth and water have clean colours. Boards, tiles and straw bundles vary slightly from piece to piece. Grass has broad patches, soil has smaller patches and masonry has faint grain. Rain leaves straw mostly matte while slate and wheel tracks catch more light.

The launcher defaults to `Content/BlackthornHollow_Hearth`. If you have a previous version, close the editor, check that you are on `m1/blackthorn-hollow`, run `git pull --ff-only` and continue at step 2. The maps share the same tab name. Check the Content Browser folder. Wilds includes the Living level’s shop doors, materials and clock. Opening the older saved level will show its original scenery. Earlier levels keep their original entrances. For fixed lighting comparisons, turn off **Living Village** on **Blackthorn Survey** and use **Dusk Lighting** before playing.

## Open the level

1. Use the M0 Windows checkout with Unreal Engine 5.9.0, the C++ toolchain and Git LFS. Close Unreal Editor. If the checkout is still on the M0 branch, run the following from PowerShell. Review any changes before switching. Leave your local Visual Studio files alone.

   ```powershell
   Set-Location C:\Dev\Bastionfall
   git status --short --branch
   git fetch origin
   git switch --track origin/m1/blackthorn-hollow
   ```

   If the branch already exists locally, use `git switch m1/blackthorn-hollow` and `git pull --ff-only` instead of creating it again.

2. From the repository root, run each command in turn. Stop on an error.

   ```powershell
   git lfs pull
   git lfs fsck
   powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Tools\Open-Blackthorn.ps1
   ```

   The [launcher](../Tools/Open-Blackthorn.ps1) looks under `$env:USERPROFILE\Epic Games\UE_5.9`. For a different installation, append `-EngineRoot "D:\Epic Games\UE_5.9"` using the actual engine folder. The first run builds `BastionfallEditor`, starts an unattended editor with Unreal's Python scripting plugin, creates static meshes, materials and the map, then reopens the saved level to count instances, lights, the survey actor and the player start. Allow the first editor to close by itself. The next editor opens for you. No separate Python installation is needed to generate the map.

3. Check the tab says **L_BlackthornHollow**. Choose **Play → Selected Viewport** with **Default Player Start** and one local player. Choose **Enter village** with the mouse or **Enter**. Walk forward, look around, and stop before the inner door. The outer gate is open. Walk back out and check the cottage and both verges.

### Repeat or recover

- The launcher reuses an existing level. The normal project startup map remains Third Person. Open the saved map again through the launcher or the Content Browser under `Content/BlackthornHollow_Hearth`. For an existing earlier version, append `-Folder BlackthornHollow_Raiders`, `-Folder BlackthornHollow_Company2`, `-Folder BlackthornHollow_Motion`, `-Folder BlackthornHollow_Harness`, `-Folder BlackthornHollow_Wilds`, `-Folder BlackthornHollow_Living`, `-Folder BlackthornHollow_Patrol`, `-Folder BlackthornHollow_Trades`, `-Folder BlackthornHollow_Thatch`, `-Folder BlackthornHollow_Dusk` or `-Folder BlackthornHollow`. An unused folder always generates the latest version.
- The generator leaves occupied folders untouched. To test a revised generator or recover from a partial run, append `-Folder BlackthornHollow_Hearth2` to the launcher command. Use an unused suffix. Keep existing work until the new version is reviewed.
- If compilation fails, keep the first compiler error. For an editor failure, check `Saved/Logs/Bastionfall.log` for `LogPython: Error` or a traceback. A file named `Saved/BlackthornHollow_Hearth.pending` means the first run did not confirm success. A partially written map may exist.
- The generated map and materials are local Unreal assets. Review them in the editor before adding them to Git. Keep the chosen map and its Materials folder together under Git LFS. Leave alternate drafts, logs and build output out of the commit.

## Start screen and HUD

On Wilds or Living, press **Play** to open Bastionfall over a night view of Blackthorn Hollow. Click an option or use **Q** and **E** to move the gold selection and **Enter** to choose. **Field guide** shows the controls. **Credits** lists the art reference and typefaces. **P** on foot returns to the menu with **Resume**. Time, weather and other players keep moving. Stopping Play ends the session.

The upper corners show your purse, roster size, weather and village time. **Tab** switches to a command overview with camera controls. The **N** and **G** viewpoints stay clear for screenshots. The [interface artwork](ART_DIRECTION.md#village-interface) and typefaces ship with the code. The launcher builds the editor target. The new scenery requires a fresh Wilds level. No Windows font installation is needed.

## Village services

This walkthrough starts you with **600 Crowns** and **Mara**, a Footman at 55/100 HP. Press **M** while walking to cycle the five entrances and switch off the guide. The arrow points straight towards the entrance. Follow the roads around buildings. Approach the barracks, food shop, chapel or smithy. The two doors swing inwards. Walk through and the service panel opens once. Use **F** to dismiss or reopen it. Close the panel to resume walking. The doors close when everyone moves clear. At the castle, press **F** by the ledger. The manual shortcut works within 2.8 metres of a clear service point. Exit the panel before switching cameras.

**Compare before buying.** Click a card or press **1** or **2** to select. Only the gold action button or **Enter** sends an order. The preview shows the cost and balance after purchase. An unavailable card shows the reason and stays readable. If the barracks yard is blocked, wait for space and retry.

Both barracks cards show the class portrait, duty, starting health, power and armour. New recruits join at full health. There is no troop cap. Use Q and E to move through the castle ledger, which shows eleven defenders per page. At the other shops, the arrows or **Q** and **E** change the named defender. Compare the current and projected values for that person. For example, a stew offers up to 60 HP but heals the starting Mara by 45. A locket also raises current HP. The hearthstone affects both meals. At the castle, click a roster row or use **Q** and **E** to review a defender's equipment and live duty. In Endless, recruits form up on the four incoming roads during preparation. Footmen fill the front ranks and Archers cover them from behind.

| Building | Where to look | 1 | 2 |
| --- | --- | --- | --- |
| Castle | Ledger inside the open gate, beside the lit inner door | Review the roster, health, upgrades, charms and spending with Q and E | No purchases |
| Barracks | Two red standards and a muster board on the west road | Footman for 100 Crowns | Archer for 150 Crowns |
| Food shop | Striped awning on the left going towards the castle | Rye loaf for 10 Crowns, heals up to 25 HP | Stew for 20 Crowns, heals up to 60 HP |
| Chapel | Hanging charms beside the doors near the graveyard | Iron locket for 60 Crowns, adds 20 current and maximum HP | Hearthstone for 35 Crowns, adds 15 HP to each meal |
| Blacksmith | Open hearth at the end of the southeast stone path | Weapon upgrade adds 2 power | Gear upgrade adds 3 armour |

A defender can wear both charms once each. Each upgrade track costs 40, 60 and 80 Crowns for successive tiers. Full health, duplicate charms, capped upgrades, full rosters and unaffordable orders leave your purse untouched.

**Try a complete round.** Buy Mara a loaf, recruit an Archer, then open the chapel panel, select Oswin with E and give him the locket. Upgrade his weapon and armour once each. At the castle, check for 300 Crowns remaining, Mara at 80/100 HP and Oswin at 100/100 HP, 16 power and 5 armour. Walk away and return to confirm both records. Stop Play and start again to reset.

The [roster](../Source/Bastionfall/Blackthorn/VillageRoster.cpp) lasts for this play session. The [ledger](../Source/Bastionfall/Blackthorn/VillageLedger.cpp) checks the order and range on the host. Each controller owns its own purse. The [panel](../Source/Bastionfall/Blackthorn/VillageHUD.cpp) presents the confirmed stats. Combat, Binding and permanent campaign progression remain future milestones.

## Watch the patrol

1. From the starting view, press **M** twice to guide you to the red standards on the west road. Walk in and press **1** for a red Footman or **2** for a green Archer. Confirm with **Enter**.
2. Check the receipt and updated balance. Hire another without reopening the panel. Click **Exit** or press **F** to leave and watch the recruits outside. Each new hire adds one [village guard](../Source/Bastionfall/Blackthorn/VillageGuard.cpp). Mara starts in the ledger and stays there. A blocked yard leaves the roster and purse unchanged.
3. Follow on foot or press **Tab**, pan to the barracks and zoom in. Footmen favour gate duty and reading orders. Archers favour lookout points. Both can greet a visitor, stretch, eat, drink at the well, pray near the chapel and warm up at the forge. During showers and storms the forge and shelter are more attractive stops. These activities are visual and leave health and Crowns unchanged.
4. Visit the castle. Use **Q** and **E** to check each recruit's current activity. A first armour upgrade adds metal knee guards and gold trim. The iron locket appears on the chest. Equipment changes follow the same individual.

The [generated street grid](../Tools/Blackthorn/patrol.py) has eight muster positions and 24 stops. It keeps troop centres away from structures and small scenery, including pieces without player collision. The [host route finder](../Source/Bastionfall/Blackthorn/VillagePaths.h) checks diagonal corners and avoids other walkers. Recruits take turns, step aside and use swept movement against physical obstacles. Moving scenery by hand after generation can invalidate those clearances. Regenerate from the edited layout in a fresh folder when changing streets.


## Time, weather and performance

The [clock](../Source/Bastionfall/Blackthorn/VillageCycle.h) starts at 17:00 under the Veil. A full day takes 12 real minutes. Change **Start Hour**, **Day Minutes** and **Transition Seconds** on **Blackthorn Survey** before Play. The host picks the first weather change after 36 seconds and subsequent events every 42–94 seconds. Clear skies, cloud, mist, showers and squalls blend over four seconds by default. Surfaces dry more slowly. The host controls the time and weather shortcuts. Testing a weather event starts a new interval.

The [materials](../Tools/Blackthorn/motion.py) move the treetops, grasses, flag, market valance, river glints and flames. Lantern light and window glow respond to daylight. The [batch plan](../Tools/Blackthorn/draw_plan.py) keeps collision, major silhouettes and shop entrances while limiting fine details to 44–86 metres. Tiny objects skip shadows. Lantern light fades before 65 metres. A shared material groups visible parts of each [recruit](../Source/Bastionfall/Blackthorn/VillageGuard.cpp) by shape. Pose sampling targets 48, 30, 18 or 9 updates per second by camera distance. Patrol decisions and collisions remain on the host.

The default Wilds plan has 28,164 placements in 207 batches. Of these, 14,507 pieces of foliage and water detail have a 48 metre cutoff. The previous Living plan had 16,551 placements in 190 batches. These counts describe generated components. Measure actual draw calls with `stat scenerendering` and frame times with `stat unit` on Windows. Compare an empty north road and five recruits in the yard in the same weather, then repeat in command view. The [door and detail tests](../Tools/Blackthorn/test_village.py) cover the generated geometry. Shader compilation, GPU performance and real network behaviour require Unreal.

## Controls

| Input | Effect |
| --- | --- |
| M | Cycle through destinations while walking, then turn the guide off |
| F | Open or close the nearby service |
| P | Show the menu on foot, resume or back out of a panel |
| Q / E | Change the recipient, switch recruit cards or browse the title menu |
| 1 / 2 or click a card | Select an offer without spending |
| Enter or click the gold button | Confirm the displayed offer or activate the menu selection |
| Mouse, W A S D | Look and walk at defender height |
| Tab | Enter the command view or resume walking where you left off |
| Home | Restore the centred overview |
| W A S D, Q / E, Page Up / Page Down, wheel | Pan, rotate, tilt and zoom while in command view |
| N or G | Lock the north approach or the view out through the gate. Tab resumes walking |
| T | Host toggles clear weather and a squall |
| U | Host cycles clear, cloud, fog, showers and squall |
| Y | Host advances the clock by three hours |
| V | Show or hide a 1.8 m human marker and 4 m × 2 m wall on the northern plot |

The markers are non-colliding scale references. Review keys and transition time are editable on **Blackthorn Survey** in the Outliner. The rain darkens exposed surfaces and lowers their roughness according to their material. At command height the drops are hidden to keep the roads visible.

## Windows review still needed

- [ ] Verify the first Wilds bake creates 16 meshes in the level’s `Meshes` folder. Check faces from both sides of a tree, lighting on the chipped paving, blade colours, water reflections and distance transitions. Check all six residential steps and look for foliage clipping through the buildings.
- [ ] Walk into the river away from the decks and back up each bank. Cross both bridges on foot. In a storm, compare the direction of the rain and grass gusts. Stand under the arch and market canopy, then step back into the open.
- [ ] Open Wilds in Play, use the field guide, enter the village and reopen the menu with P. Check both typefaces, all portraits and icons, cursor visibility, action remapping and movement after closing. Check the command overlay and both clean viewpoints.
- [ ] Try mouse and keyboard at 1280 × 720, 1920 × 1080 and an ultrawide resolution. Switch cards and recipients repeatedly. Expect no charge until confirmation. Check both meal previews against actual healing and a full-health refusal. Inspect the packaged resources and text in a Windows build.

- [ ] Approach and enter all four shops. Dismiss the panel and stand still. Check it stays closed until you press F or leave and enter again. Have a second player hold the doorway open. Check the castle ledger separately.
- [ ] Use Y and U from both cameras. Confirm the host and a late guest agree on the time, rain and open doors. Check the material colours on each troop, water at the bridge, fire at the forge, the chapel candles and shadows at night. Check the log for shader compile errors.

- [ ] Run `Automation RunTests Bastionfall.Village.Trades` in the Unreal Editor console. Check the log for a passing result.
- [ ] Hire three Footmen and two Archers in quick succession. Expect five salutes, six roster entries including Mara, zero Crowns and a refusal on the next attempt. Check traffic at the steps, gate towers, well and main bridge in both views. Stand in the path, step aside and watch recruits resume. Check feet against the paving and hands near signs and railings.
- [ ] In listen-server play have a guest recruit, then join with another client. Confirm one shared figure per hire and matching activity at the owner's castle panel. Disconnect the guest and check that only their recruits disappear. Compare frame timings with an empty street and the busiest yard.
- [ ] Walk the five stops in solo Play and verify the example balance above. Confirm that old maps keep their existing controls. Repeat in a listen-server session with a guest. Check separate purses, a denied purchase, closing the menu on leaving range and a guest disconnect. Reconnection persistence is outside this temporary walkthrough.
- [ ] Build and reopen the generated map. Stop and play twice. Check movement, the view height and the return from each bookmark. Confirm that reopening the project normally still allows the M0 map to run.
- [ ] With the guide hidden, pick out the entrance, the road and an open plot. Rotate all the way round at the widest zoom. Check the west chapel and graveyard, both eastern crossings and the southern rise. Check the high end of the ramp for exposed gaps and the road ends for abrupt cutoffs. Check all four plots at close range.
- [ ] Press **N**, **G** and **Home** in turn. At each position capture clear and wet frames at the same 16:9 resolution. Wait for the transition to settle. Repeat on Medium and High. Compare lantern exposure, the roofline, surface reflections, sightlines and any near-camera clipping.
- [ ] Walk past the cottage and turn towards the food shop. Compare their roofs in dry weather and rain. Check that the plaster stays smooth, the straw keeps its warm colour and the ridge bindings stay still as you move. Compare both roofs from above.
- [ ] Look slightly down the north road, sidestep and turn slowly across the wheel tracks, stones, verges and gate threshold. Repeat in rain, then pan from above. Watch for flashing or crawling edges. If it persists, record a few seconds with the location and weather. The source test checks for overlapping surfaces within 12 mm of each other. It cannot rule out unstable shadows, reflections or temporal anti-aliasing.
- [ ] Record a continuous walk from spawn along the verge, past the cottage and through the arch. Repeat in rain. Walk across both decks and the raised road. Use **V** to compare scale. The articulated patrol figures are prototypes.
- [ ] Once shaders have settled, open the console and run `stat unit`. Record frame, game, draw and GPU milliseconds on a repeatable stretch, including resolution, preset, CPU, GPU and whether VSync or a frame cap was active. Record editor and packaged measurements separately. Optional captures with `csvprofile start` and `csvprofile stop` go to `Saved/Profiling/CSV`.

## Source and asset origin

[Layout](../Tools/Blackthorn/hollow.py) uses metres, with north along +X and east along +Y. The [walk-in halls and hinged leaves](../Tools/Blackthorn/entrances.py) share the same thresholds as the HUD and host. The [village buildings](../Tools/Blackthorn/village.py) are assembled in local coordinates and rotated into place. The [editor script](../Tools/Blackthorn/generate.py) converts dimensions to centimetres and builds the materials from the [surface finishes](../Tools/Blackthorn/finishes.py). The [survey actor](../Source/Bastionfall/Blackthorn/BlackthornSurvey.cpp) handles the cameras, inspection controls and weather in this map. The [source tests](../Tools/Blackthorn/test_hollow.py) check bounds and projections independently of Unreal physics.

The [articulated figures and poses](../Source/Bastionfall/Blackthorn/VillagePose.h), layout, structures, foliage arrangements, material graphs and colour palette were authored for Bastionfall. The 16 [environment shapes](../Tools/Blackthorn/wild_meshes.py) are original procedural geometry with vertex tints. The [editor mesh builder](../Source/Bastionfall/Blackthorn/BlackthornShapes.cpp) saves one reusable static mesh per shape. [Shape and route checks](../Tools/Blackthorn/test_wilds.py) validate the geometry before editor testing. The four primitive meshes reference Unreal Engine's built-in BasicShapes. Movement and the pawn come from the project's existing Epic Third Person template. Use those references under the project's Unreal Engine licence. No externally sourced art or additional attribution was introduced.

## Skeletal animation

### Reform level · combat motion

The [combat curves](../Tools/Blackthorn/combat_motion.py) drive the Footman, Archer, Waxbound, Wisp and Warden at 30 fps. The lead foot steps in while the rear foot stays planted in local space. The torso leads the wrist. A parry flows into Counter and a deflected attack flows into Rebound or ReboundBack on the original host clock. Both sides can stagger between attacks. Guard and parry cues suppress full hit reactions. Combat timing and damage remain host decisions.

To rebuild all five original exports, run the Blender commands for both raiders and recruits below. The [round-trip checks](../Tools/Blackthorn/build_rig.py) compare each branch through frame 10, verify the rear ankle and check the return to rest. The animations use authored contact poses. There is no runtime hand or foot IK to correct for every opponent distance or slope.

In Endless, recruit both classes and watch a duel from street height and command view. Check a parry into a counter, both recoil directions, a stagger after an unguarded hit, and the Archer and Wisp releases. Check a moving target and a Warden on the hill. Repeat as a guest joining during combat and compare hit timing with the host. The older Raiders map keeps the previous clips.

### Endless enemies

With Unreal closed, run the launcher to generate `BlackthornHollow_Hearth`. Older saved levels keep the previous enemies. The generator saves each mesh, skeleton and animation sequence before building the Animation Blueprint and one-dimensional blend space in `Company/<role>`. Check for `BHCompany` entries in the Output Log when each role first appears.

| First wave | Role | Recognition and motion | Bones | Triangles |
| --- | --- | --- | --- | --- |
| 1 | Waxbound | Candle crown, funeral mask, rust-red plates and a forward lean | 17 | 13,644 |
| 2 | Wisp | Swept hood, exposed ribs, blue-green lights and a moving bowstring | 18 | 10,456 |
| 3 | Warden | Broken horn, layered pauldrons and heavy marching gait | 17 | 12,796 |

Each role has idle, walk, run, two attack directions, guard, parry, counter, stagger and fall. The Wisp also has a ranged release. Ground Pace maps local travel to 0, 50 and 100 for the blend space. The Warden normally marches at its existing wave speed. Each mesh stays active through the masked arrival and ash fade. The existing host simulation determines hits and removes defeated enemies from combat.

The models and motions are original Bastionfall work. No third-party assets or additional attribution are needed. Rebuild the three FBX files with `blender -b --python-exit-code 1 -P Tools/Blackthorn/raiders.py`. The [sculpt script](../Tools/Blackthorn/raiders.py) shares the [pose authoring code](../Tools/Blackthorn/friendly.py) and [FBX round-trip checks](../Tools/Blackthorn/build_rig.py) with the recruits.

**Windows checks**

1. Restart the editor and reopen Reform. Inspect `BS_Waxbound`, `BS_Wisp` and `BS_Warden` for three populated samples each. Check the corresponding `ABP_` graphs compile. Look for missing packages after the restart.
2. Play Endless through wave three. Check both street and command views for duplicate bodies, fade continuity, feet on the slope, hit timing and a single fall before each enemy disappears. Confirm friendly patrols and combat still work.
3. Compare a listen host and a late guest, including a denied purchase and a disconnect. Verify that a fallen unit cannot deal further damage or pay twice. Compare frame times on patrol and in a crowded wave. The rigs have no dedicated distance meshes or terrain IK yet.

### Company level · friendly troops

Run the launcher with Unreal closed. The Reform level includes both friendly rigs. Company2 remains available if already generated. The previous Company folder may have missing animation packages. Keep it separate and decline any prompt to save broken references there. The generator now saves and checks every clip on disk before building the blend spaces. The [editor builder](../Source/Bastionfall/Blackthorn/CompanyEditor.cpp) makes a separate Animation Blueprint and one-dimensional blend space under `Company/Footman` and `Company/Archer`. The map stores both sets on Blackthorn Survey. The launcher stops if imported clips are missing or graph assembly fails.

- Inspect `ABP_Footman` and `ABP_Archer`. Ground Pace drives the matching blend space at 0, 50 and 100 for idle, walk and run. The DefaultSlot node blends full-body actions over locomotion. The existing guard actor provides movement and the replicated action clock. Animation cannot award a hit.
- Recruit one of each in Play. Look for `BHCompany` in the Output Log with the mesh and generated instance names. Check the red shield and the green hood at street level and in command view. Follow the salute into a walk and watch the sprint into formation. Check the transition back to idle, the coat hems and both feet on the slope.
- During Endless, watch cuts from both sides, guard, parry into counter, the Archer’s release and incapacitation. Repeat on a guest joining during a wave. Check that a denied purchase and a disconnect leave no duplicate meshes. Compare frame times on patrol and in a busy wave.
- These outfits are fixed. Equipment stats still apply. The new rigs use idle for several ambient tasks such as eating and reading. Terrain IK, animated upgrade variants and dedicated distance meshes remain open. The earlier equipment review below applies to Motion.

The original models and 30 fps actions were made for Bastionfall in [friendly.py](../Tools/Blackthorn/friendly.py) using [build_rig.py](../Tools/Blackthorn/build_rig.py). No outside models or motion clips were used. No additional attribution is required. The Footman has 17 bones and 9,916 triangles. The Archer has an extra bowstring bone and 9,212 triangles. The FBX files contain all takes. To regenerate and check weights, loop endpoints, planted ankle height and forearm deformation, run `blender -b --python-exit-code 1 -P Tools/Blackthorn/friendly.py` from the repository root. Unreal generation and Play testing require the Windows editor.

### Motion level

The Motion level imports three original, weighted [FBX meshes](../Art/Blackthorn) with the same 17-bone hierarchy. The [Blender source](../Tools/Blackthorn/build_rig.py) uses only geometry authored for Bastionfall. No third-party animation or extra attribution is required. Blender is only needed to rebuild the FBX files. Run `blender -b --factory-startup -P Tools/Blackthorn/build_rig.py` from the repository root to export and reimport them and check forearm deformation.

The [runtime](../Source/Bastionfall/Blackthorn/BlackthornSkin.cpp) poses the existing pawn and troop actors using joint targets in centimetres. The player has camera arms in Endless and a crested leader in command view and on other clients. The leader model has a fixed outfit. First-person gear and troop armour still reflect upgrades. Nearby troops share a skinned base under role-specific rigid equipment. Distant troops, enemy fade transitions, deaths and older levels retain the instanced figures. Check the changeover at 48 metres.

The host sends attack timing and direction. Each viewer solves the joints locally. Aim up or down and strafe before starting a cut. A moving target can leave the original swing path. Host checks still decide hits. See the [combat checklist](ENDLESS_COMBAT.md#windows-checklist) for both cameras and multiplayer.

## Character equipment review

The Motion and Harness maps bake 18 original modular meshes from [harness.py](../Tools/Blackthorn/harness.py) using the project’s editor mesh builder. No third-party assets were imported. The generator and [pose code](../Source/Bastionfall/Blackthorn/VillagePose.h) share an ordered list of slots after the original four primitives. Older saved maps keep the earlier figures. The Harness level uses the earlier rigid figures.

The Footman sets the benchmark. Look for a slotted visor, narrow brass brow band, layered shoulder plates and a red coat. Upgrades introduce steel forearm plates, a crested helm and a shaped breastplate. The Archer keeps a forest hood. The Waxbound wear scarred funeral masks. The Wisp has tall swept horns and the Warden has broken horns and broad layered shoulders. First-person equipment follows the leader’s stored tiers.

### Windows acceptance pass

1. Open the Motion map via the launcher with `-Folder BlackthornHollow_Motion` if already generated. In Play, recruit both classes. Follow them during a salute, patrol and idle from street height and command view. Cross the 48 metre boundary and check silhouette changes.
2. Compare each affordable forge tier on the leader and recruits. Inspect both sides of the shield, check the grip through the full combat sequence and verify the old meshes disappear. Attempt an unaffordable upgrade. Gold, stats and equipment should stay unchanged.
3. Press T to toggle rain and Y to advance time. Watch highlights on the guards change gradually. Check that cloth remains duller than metal. Test a wave and verify each death counts once, stops blocking movement immediately and fades within 1.35 seconds. Check the last enemy as the wave changes.
4. Repeat on a listen host and guest, including a late join, denied purchase and disconnect. Verify matching equipment and remaining enemy totals. Compare frame time, instance counts and draw calls during a quiet patrol and a crowded wave using the same camera path and graphics preset. Test packaging separately.

### Production art still needed

Refine the shared body with role-specific deformation loops, fitted mail, a separate quilted skirt and leather straps. Bake normal, occlusion and roughness maps from sculpted source onto UV-mapped game meshes. Validate shoulder deformation in a high guard across all roles. Author cloth constraints, terrain-aware foot placement, hand sockets and animation blueprints. Build silhouette-preserving LOD meshes and measure their cost before increasing crowd density. Mud, dust, contact effects, additional dodges and individual facial variation remain open.

The following are design proposals only. They need roster definitions and bespoke assets before implementation.

- For allied ranks, use a short riding mantle and high visor on knights, a broad rectangular shield on shield bearers, open-sided coats on spearmen, a split crimson sash on captains and a pale apron with satchels on support units.
- Distinguish goblins by long fingers and low crouches, hobgoblins by upright posture and overlapping salvage plates, orcs by heavy jaws and uneven hide layers, trolls by long forelimbs and mossed backs, ogres by barrel chests and weighted steps, and feral creatures by a four-footed gait.
- An elite bell keeper could carry a crooked bell frame over one shoulder with a limping recovery. A boss called the Procession could have a fused rib cage, four load-bearing arms and a suspended funeral shrine. Both require separate motion studies and readable attack silhouettes.
