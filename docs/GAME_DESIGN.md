# Bastionfall · Game design

[Overview](../README.md) · [Art direction](ART_DIRECTION.md) · [Milestones](MILESTONES.md)

This is the design target for the Unreal edition. Named mechanics and balance figures come from the original brief and Alpha 0.15. The numbers are starting values for playtests. The [first encounter](#first-encounter) is intentionally much smaller than the full game.

## The Seventeenth Winter

The Veil has hidden the sun for seventeen years. The dead walk the roads and the last villages shelter beneath stone sanctuaries called Bastions. The players are the Bound, incorporeal commanders who can inhabit the people sworn to defend them. The enemy host is known as the Forsaken.

A defender has a name, a post and orders. A player who leaves that person behind should still recognise them from the next hilltop. **Binding** is the act of taking direct control. It connects the strategy game to the third-person game without pausing the battle.

## First encounter

Blackthorn Hollow, north road. One player, one defender class, one enemy type and one Incursion.

1. Show the threatened road, the Bastion's health, the player's Crowns and a valid patch of ground. Allow time to inspect the map before starting.
2. Deploy a Footman for 100 Crowns. A rejected placement gives a reason and spends nothing. Set a post and start the Incursion.
3. The Waxbound advance. Watch the Footman engage autonomously, then Bind and move away from the post. Health, cooldowns and identity persist.
4. Release control. The camera returns to command and the Footman finds a path back to the assigned post. The Incursion keeps running throughout.
5. Defeat the attackers to win. In a separate run, leave the lane open and let the Bastion fall. Restart either result without retaining actors, timers, orders or rewards from the previous run.

The first encounter is a repeatable test. Keep its rewards temporary until persistent progression is implemented.

## Full match

| Phase | Player decision | Outcome |
| --- | --- | --- |
| War room | Choose a map, difficulty, mode, relic and Retinue. Invite friends or play solo. | Each player enters with their own loadout and match purse. |
| Construction | Read the threatened approaches. Deploy, set priorities and build around chokepoints. | The first wave waits for readiness. Later breaks can have a timer. |
| Incursion | Decide which defence can hold autonomously and where to Bind. | Enemies advance, break through, divert or bypass. Downed defenders can be revived. |
| Recovery | Repair, reassign, upgrade, rescue villagers or transfer Crowns. | Award income per player and record the cleared wave once. |
| Finale | Split attention between the boss objective and the Bastion. | A final clear wins a finite siege. Losing the Bastion ends the match. |

Aim for 20–35 minutes across 16 Incursions in a standard siege. Retain a four-wave introduction, Campaign, Custom, Sandbox and **The Long Night** for endless survival. In the prototype, Sandbox offers 50,000 Crowns, all classes and six slots, with no permanent rewards. The Long Night brings a major boss every six waves.

## Two ways to play

| View | Actions | Prototype inputs to preserve where practical |
| --- | --- | --- |
| Command | Pan, rotate, tilt, zoom, recentre | WASD, Q/E, right drag, wheel, Home |
| Command | Deploy, fortify, rotate, snap, set height | 1–6, B, R, G, V |
| Command | Select, set post, upgrade, Bind, signal, ready | Left click, right click, U, F, middle click, Enter |
| Bound | Move, aim, act, sprint, dodge | WASD, mouse, left click, Shift, Space |
| Bound | Class ability, Ascension, revive | Q, R, E |
| Bound | Transfer to a visible defender, choose on a wheel, release | Tab, hold C, F |

Use distinct input contexts and offer rebinding. There is no separate commander body. The overhead camera can rotate freely and descend close to the ground. A bound character can traverse the battlefield with stamina, manual aim, a class action and a charged ultimate called Ascension.

**Transfer example.** An Archer is holding the east tower. A teammate marks the western breach. Transfer into an owned Knight, then into a Cleric to recover a fallen defender. The Archer and Knight resume their orders. Show the teammate who is bound. Reject invalid ownership, a downed target or a transfer during cooldown without losing the current character.

## Defenders and orders

One equipped Retinue slot holds one class. A player can deploy multiple named instances up to that class's cap. Vary faces, clothing wear and heraldry while retaining recognisable silhouettes. Allow names and house colours to be customised.

- **Guard** protects the area around a post. **Stationary** holds position. **Patrol** follows a local route. **Aggressive** pursues threats farther afield.
- Offer first along the route, nearest, strongest, weakest and flying priorities. Keep orders and targeting separate.
- On Story and Normal, recover downed defenders between waves. Grim and Abyssal require revival. A nearby ally can help. Loss of a bound defender returns control to a usable view.

### Retinue reference

The table uses Alpha 0.15's effective purchase level, one-time Seal price, per-instance Crown cost and per-player deployment cap. Purchases open at player level 2, so the Archer is first purchasable then. The Footman is owned from the start.

| Class | Group | Level | Seals | Crowns | Cap | Class action |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| Footman | Vanguard | 1 | 0 | 100 | 12 | Hold the line |
| Archer | Marksmen | 2 | 100 | 150 | 10 | Black rain |
| Cleric | Support | 2 | 150 | 175 | 5 | Sanctuary |
| Knight | Vanguard | 3 | 250 | 220 | 8 | Kingsguard |
| Ranger | Marksmen | 4 | 300 | 210 | 8 | Briar snare |
| Sentinel | Vanguard | 5 | 350 | 230 | 6 | Rampart |
| Alchemist | Specialists | 5 | 350 | 215 | 5 | Vitriol |
| Longbowman | Marksmen | 6 | 400 | 230 | 6 | Far sight |
| Blacksmith | Support | 7 | 450 | 250 | 3 | Reforge |
| Berserker | Vanguard | 8 | 500 | 240 | 6 | Blood rite |
| Hunter | Marksmen | 9 | 550 | 245 | 5 | Quarry |
| Banner Bearer | Support | 10 | 600 | 240 | 3 | Rally |
| Pyromancer | Arcanists | 12 | 750 | 255 | 5 | Cinder storm |
| Cryomancer | Arcanists | 12 | 750 | 255 | 5 | White silence |
| Warden | Vanguard | 13 | 800 | 285 | 5 | Thorn wall |
| Druid | Support | 14 | 900 | 280 | 4 | Green renewal |
| Engineer | Specialists | 15 | 1000 | 295 | 4 | Overclock |
| Assassin | Specialists | 16 | 1100 | 275 | 4 | Vanishing step |
| Stormcaller | Arcanists | 18 | 1250 | 315 | 4 | Thunderhead |
| Beastmaster | Specialists | 19 | 1400 | 310 | 3 | Wolf call |
| Paladin | Support | 20 | 1500 | 360 | 3 | Dawn oath |
| Inquisitor | Marksmen | 22 | 1750 | 340 | 3 | Judgement |
| Necromancer | Arcanists | 25 | 2000 | 380 | 2 | Grave pact |
| Runekeeper | Arcanists | 25 | 2000 | 395 | 2 | Rune prison |
| Voidwalker | Specialists | 25 | 2500 | 450 | 2 | Fold the Veil |

## Progression

**During a siege**, Crowns pay for recruitment, structures, repairs and upgrades. Each defender advances independently through ten stages. Oaths at stages 3, 6 and 8 must affect later actions, appearance and final performance. A new match resets individual upgrades.

| Archer stage | Investment in Crowns | Decision or milestone |
| --- | ---: | --- |
| 1 | 150 | Recruit |
| 2 | 75 | Trained |
| 3 | 125 | Precision or Rapid fire |
| 4 | 200 | Seasoned |
| 5 | 300 | Veteran |
| 6 | 450 | Frost or Fire |
| 7 | 600 | Master |
| 8 | 850 | Single-target mastery or Crowd control |
| 9 | 1,200 | Ascended |
| 10 | 2,000 | Legendary |

The full Archer investment is **5,950 Crowns**, including recruitment. Compare a rapid frost build that controls a column with a precision fire build that concentrates on an elite. Make the difference visible in play. Give other classes choices tailored to their roles.

**Between sieges**, Renown increases player level and Seals buy eligible classes. Start with one slot. Add slots at levels 3, 6, 10, 15 and 20. Track class mastery, challenges, titles, cosmetics, achievements and campaign progress separately from match state. The prototype uses 260 Renown per player level, level 30 for Abyssal and level 50 for prestige. Keep earned classes valuable throughout the campaign. All gameplay unlocks come from play.

A small relic selection can modify a build. The initial references are the Iron locket for health, Winter thorn for slowing targets and Pilgrim's wick for ability recovery. Keep profiles versioned and reward transactions repeatable without duplicate payouts.

## Construction and settlement

Combine modular defences with complete functional buildings. Free placement and optional grid snapping share the same validation. Preview footprint, cost, rotation, elevation and rejection reason before confirming. Support damage, repair, upgrades, sale and destruction.

| Purpose | Build options | Interaction to prove |
| --- | --- | --- |
| Redirect the approach | Timber wall, stone wall, iron gate, barricade, boulders | Attackers find a route or breach a blocker. Allies can use gates. |
| Control ground | Watchtower, spike trap, Veil barrier | A defender can occupy a tower. Effects follow their actual ground area. |
| Sustain the settlement | Shrine, tithe mill, workshop, barracks | Healing, income, repairs and local bonuses have legible sources. |
| Change access | Bridge, raised platform | The surface supports defenders. Removing it updates navigation and visuals. |

Villagers can carry supplies, work, repair, flee and be rescued. Their movement should show the cost of a breach without blocking an order or hiding a target. Preserve useful building plots as the settlement fills up.

## Campaign and encounters

| Settlement | Pressure on the player | Boss reference |
| --- | --- | --- |
| Blackthorn Hollow | Four approaches, woodland, chapel and eastern crossing | Bell Saint |
| The Drowned Parish | Alternating floods slow movement away from crossings | Drowned King |
| Frostgrave Pass | Blizzards reduce ranged reach | Harrow Queen |
| The Ashen Fields | Fire spreads and closes safe ground | Bell Saint |
| Cathedral of Silence | Underground arrivals inside the outer line | Drowned King |
| The Last Bastion | Simultaneous threats around a ruined capital | Harrow Queen |

Introduce enemies through a change in the player's decision. Waxbound apply steady pressure. Briar hounds outrun the column. Caskets absorb punishment. Shrouds fly over obstacles. Cantors sustain nearby enemies. Later introduce Moleborn, Grave mothers, Hush, Iron pilgrims, Coalhearts, Rams, Witchfinders, elite variants and the High Sexton mini-boss.

**Bell Saint.** Signal the toll with a tilted bell and a visible ground ring. Around two-thirds health, two chain altars protect the Saint. Let a solo player transfer between posts or a party divide the objectives. Break both altars to resume the fight. Below one-third health the procession accelerates. The keep still needs protection. Differentiate later bosses through the Drowned King's pull and the Harrow Queen's summons.

## Private co-op

Support one to four players with a player-hosted session. Keep lobby readiness, loadouts, party markers, individual Crowns, transfers, shared rewards, cooperative revival and rejoining. Allow the host to configure friendly fire for selected powerful abilities.

The host resolves ownership, placement, navigation, damage, weather hazards, money and match transitions. Clients request actions and display the confirmed result. On disconnect, restore autonomous defenders and preserve the returning player's seat, balance and progress. Test a duplicate order, simultaneous attempts on one plot, an unauthorised transfer and a late join. A rejoin must never award earlier rewards twice.

The original invitation flow had a reported two-PC failure after accepting the guest reply. Treat it as a regression scenario for testing the new session experience. Choose the Unreal networking provider separately. Validate private LAN and internet joining independently.

## Later scope

Expand into a 3D war room, class synergies, difficulty unlocks, challenge records, leaderboards, time-of-day changes under the Veil and destructible terrain after the core loop is proven. Revisit procedural maps, raids, trading and daily challenges later.
