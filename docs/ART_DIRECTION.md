# Bastionfall · Art direction

[Overview](../README.md) · [Game design](GAME_DESIGN.md) · [Milestones](MILESTONES.md)

## Blackthorn Hollow in one image

Stand on the north road just after rain. Cart wheels have cut through the mud to the stone beneath. The branches above the road pull apart to reveal an eclipse. Ahead, a pair of lanterns picks out repairs to the gate. A Footman in a quilted coat crosses the light. Behind them, pale wax faces emerge between the trunks.

A player should be able to point to the safe way home, the approaching threat and the person they can Bind before any labels appear.

## Visual identity

The mark of the Bound combines an eclipse, a gate and one spire. Repeat those shapes sparingly in seals, door fittings and the war table. The village has endured seventeen winters without sunrise. Show the labour of keeping it alive through patched roofs, replacement timbers, stacked firewood, a recently mended banner and worn paths to the gate.

| Swatch from the visual guide | Value | Primary use |
| --- | --- | --- |
| Iron | `#0B1015` | Deep UI panels and dark fittings |
| Slate | `#384C5B` | Roofs, mist shadows and secondary panels |
| Brass | `#DFBE81` | Important actions, trim and selected costs |
| Oxblood | `#963E34` | Cloth, heraldry and restrained warning accents |
| Binding | `#93C7CF` | Control transfer, owned selection and focus |
| Wax | `#EFE8D9` | Legible text, pale linen and funerary wax |

Use the world swatches for the environment and its fittings. Test contrast against moving scenery. Pair colour with a shape, icon, text or motion cue.

## Village interface

The supplied [Becastled UX/UI boards](https://www.behance.net/gallery/240132011/Becastled-Game-UXUI-Design) guide the left-hand title menu, cut corners, gold selection, circular portraits, bars and resource counters. Use midnight violet `#030017` under milk text `#FFFAF2`, graphite `#464552` for dim edges, rusty gold `#99733B` for trim and saffron `#FFBF4A` for the selected action. Health uses `#70DB49`. Use warm red for warnings and keep a readable reason on unavailable offers.

- The [interface](../Source/Bastionfall/Blackthorn/VillageDraw.cpp) uses the original [icon sheet](../Tools/Blackthorn/VillageIcons.svg) and [border sheet](../Tools/Blackthorn/VillageTrim.svg). Export at their native sizes with Inkscape to `Icons.png` and `Trim.png`. Keep the tile positions stable.
- The portraits are Blender renders of the [Footman and Archer poses](../Source/Bastionfall/Blackthorn/VillagePose.h) in their class colours. They identify a class. Individual trim and equipment can differ in the world. The title scene is a night render of the [village layout](../Tools/Blackthorn/hollow.py). The illustrations and renders were made for Bastionfall. No artwork from the reference boards is included.
- Alegreya SC Bold for titles and Andika Regular for text come from [Google Fonts](https://github.com/google/fonts/tree/main/ofl). Both allow redistribution under the SIL Open Font License 1.1. Ship the [Alegreya SC notice](../Resources/Village/alegreyasc-OFL.txt) and [Andika notice](../Resources/Village/andika-OFL.txt) with the unchanged fonts. [Build rules](../Source/Bastionfall/Bastionfall.Build.cs) stage the files in `Resources/Village`.

## Build one coherent place

| Landmark | Close view | Command view |
| --- | --- | --- |
| North road | Bramble clumps, exposed roots, slick ruts and the last intact lamp | An unbroken approach with an open patch for the first post |
| Bastion | Worn steps, iron straps, patched gate and a sheltered threshold | One dominant spire and a warm entrance visible from every approach |
| West chapel | Broken arch, damp stone, narrow lancets and leaning grave markers | A roofline distinct from the keep, a usable flank and clear plots |
| East crossing | Reeds, pebbles, wet deck edges, foam around supports | Readable bridge ends, bank height and alternate access |
| Southern rise | A cart track passes out of shelter into exposed rock | A different approach angle, visible elevation and room to build |

Give each building a purpose before adding detail. Cottages need modest roof pitches, lit kitchens and dry stacks of timber. Barns need broad gables, exposed framing and a yard large enough to work in. A chapel should read as a chapel in silhouette. Keep the strongest fractured rose window for Cathedral of Silence.

Place vegetation in groups that follow moisture and shade. Vary tree age, crown shape and spacing. Keep the lane readable from above. Check the side of the road at shoulder height for flat, intersecting foliage. Reduce growth locally around doors, construction previews, bridge ends and built structures. Decorative props should never take an apparently valid plot away from the player.

## Lighting, atmosphere and water

- **Clear weather.** Establish a cool sky, a readable road and warm shelter. Light the steps and door recesses. Allow the roofline and armoured shoulders to catch a thin edge of sky. Preserve shadow detail on the defender facing away from the gate.
- **Storm.** Let mist settle on low ground. Run cloth, canopy motion and rain in the same wind. Add drips under exposed eaves, small road splashes and a sheen that fades after rain. Keep the aiming area and distant tactical view clear enough to play.
- **River.** Orient ripples along bends. Darken the deeper channel, soften the shallows and interrupt the current around posts. Let reflected light break up with the surface. Review the deck at both ends, including at high water in the Parish and under rotated construction.
- **Hazards.** Keep the damaging edge of live fire distinct from drifting ash. Show the blizzard range warning with snow turned off. A player who disables effects must still see high water, attack warnings and valid placement.
- **Scalability.** Evaluate Lumen and Nanite on suitable content. Compare against a cheaper lighting and geometry configuration on the same route. Reduce distant vegetation, particle counts, reflection detail and shadows before sacrificing a gameplay cue.

## People and the Forsaken

Use grounded proportions and believable weight shifts. Give a named defender the same equipment, proportions and state before and after Binding. A transfer should be brief, with a cool accent that resolves on the new defender. Reserve prolonged camera motion for optional inspection.

| First defenders | Recognition cue | First enemies | Recognition cue |
| --- | --- | --- | --- |
| Footman | Quilted coat, round shield, planted stance | Waxbound | Funeral wax over the face, measured procession |
| Archer | Rain-dark hood, high curved silhouette | Briar hound | Low shoulders, root-like limbs and a sudden stride |
| Cleric | Pale linen and a raised lantern | Casket | Heavy coffin-shaped outline and slow weight transfer |
| Knight | Pointed shield and deep red mantle | Shroud | Ragged cloth suspended above the road |
| Ranger | Feathers interrupting one shoulder | Cantor | A cluster of faces above a hood, gathering allies |

For the Bell Saint, establish the tilt of the bell before the toll. Keep the warning ring visible through rain and on sloped ground. The two chain altars should be recognisable from opposite sides of the settlement.

## Regional differences

Frostgrave Pass uses wind-scoured ridges and snow collected behind roof edges. The Ashen Fields use burnt hedges and collapsed barn timbers. The Drowned Parish has tide marks, submerged courtyards and reed beds. Cathedral of Silence uses interrupted cloisters and repeated arches around open emergence points. The Last Bastion layers distant roofs behind its walls and gives the four approaches distinct standards.

## Review the work in motion

1. Save matching cameras for the north road at defender height, the four approaches from above and the gate from the village. Use the same field of view, time, position and weather for comparisons.
2. Capture a clear and a wet pass on Medium and High. Include a run with the HUD on. Track a moving target, rotate the command view, preview a wall, Bind and release. Check for camera clipping, hidden threats, harsh exposure shifts and vegetation popping.
3. Compare the new route with Alpha 0.15. Note the clearest improvement and the biggest remaining distraction. Include hardware, resolution and measured timings with each performance comparison.
4. Label concept art, offline renders, editor captures and packaged gameplay accurately. A still can establish mood. The acceptance test is a readable encounter in motion on the intended PC.
