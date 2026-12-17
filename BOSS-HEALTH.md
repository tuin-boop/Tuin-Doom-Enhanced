# Ammo-scaled Doom boss encounters

F4 > Gameplay > Combat and arenas offers two independent switches:

- **Boss HP: base + 40% carried ammo** starts off.
- **Boss health bars** starts on and works with ordinary boss health too.

The first positive player hit in E1M8, E2M8, E3M8 or E4M8 locks the encounter's maximum HP. With scaling enabled it is the boss's base health plus 40% of estimated damage from currently carried ammo, using weapons the player already owns. Uncollected pickups, map weapons, secrets and future monster drops do not contribute. The triggering hit is then deducted normally. Later hits, pickups and switching options do not refill or recalculate an active encounter. Already locked encounters loaded from a save retain their saved health; test a new formula from before the first hit.

E1M8 shares the one pool equally among the living Barons, with a one-point rounding difference where necessary. Each Baron has its own pool and bar under **BRUISER BROTHERS**; their combined maximum is both base HP pools plus one shared carried-ammo bonus. E2M8 uses **THE CYBERDEMON**; E3M8 and E4M8 use **THE SPIDER MASTERMIND**. The compact Doom-font bar appears after the first player hit and hides when the group is dead. Arena monsters are excluded.

The estimate counts shared ammunition once, using the best owned weapon that can spend it: bullets average 10 damage; shotgun shells 70, or 200 per two shells with a super shotgun; plasma cells 22.5. Rockets average 90 direct damage, plus an estimated 128 blast damage against Barons; Cyberdemons and Spider Masterminds retain their native splash immunity. A full BFG shot counts its mean direct hit and all forty mean spray rays (3150 damage for 40 cells); remaining cells count through an owned plasma gun. The carried-ammo estimate is multiplied by 40%, rounded to a whole point, and added to base HP. Real damage depends on aim, spread and BFG positioning. Melee and ammo without an owned weapon are excluded.

Health is rounded to a whole point, with at least one HP per living boss. With no usable carried ammo, bosses retain their base HP. Single player only; scaling is disabled in network games, classic demos and scored Arcade.

The encounter lock and bar maximum have a tagged save extension, leaving native player/actor layouts unchanged. Old saves have no encounter lock. Rewind restores the calculation state, including crossing back before the first hit. Clean runs store the scaling option and checkpoint state.

The startup guide covers this feature and experimental split sliding doors. GPU integration checks cover all four boss maps, shared ammunition and Baron health, normal-health mode, mode guards, names, first-hit locking, save/load and rewind across the first hit.

Existing clean runs retain their recorded 85%-carried, 75%-combined, 40%-combined or 40%-carried-plus-25%-map calculation. The live option always selects base HP plus 40% carried ammo; there is no percentage selector.

## Optional second phases

**Boss attack phases (50% / 25%)** in the same F4 section starts off and works with either ordinary or ammo-scaled HP. It applies only to E1M8, E2M8, E3M8 and E4M8. Each Baron checks its own locked maximum; the others check their encounter maximum. At or below half health:

- Each Bruiser Brother's ranged attack becomes a three-ball fan. Melee remains unchanged.
- The Cyberdemon periodically moos with a one-second on-screen ROCKET BARRAGE warning, then fires three rockets every ten game ticks for five seconds. It pauses movement during the warning/barrage and recovers for ten to sixteen seconds before warning again. Its ordinary rocket attacks continue between specials.
- The Spider Mastermind replaces its chaingun attacks with three plasma shots, one aimed and two scattered around the player. Occasionally its sight sound and BFG CHARGING text give about 1.5 seconds to hide before one enemy-owned BFG shot. Plasma pauses during the warning; BFG specials have a ten-to-sixteen-second recovery.

The initial special waits three to five seconds after entering the second phase. Warnings use the original boss sounds (the Spider uses its sight/see sound for the BFG warning). At half HP the Cyberdemon also gains 50% faster movement and attack animation timing. Chase and attack state durations are divided by 1.5, rounded to whole game ticks; pain/death animations, warning time and the five-second barrage retain their durations. The BFG uses native projectile and spray rules, so cover matters. Timers, projectile ownership and private pattern RNG are retained in saves and rewind. Clean runs store the phase switch; older recordings leave it off. Multiplayer, classic demos and scored Arcade retain their normal attacks.

At 25% HP in E3M8/E4M8, the Spider has one guardian intermission per fight. It unlinks from rendering and collision and pauses its AI while retaining its location, angle and health. Three Cacodemons appear at valid, visible arena positions. Each has 1.3 times the normal dimensions, triple movement/float speed, four times normal HP (1600 with stock Doom data), and triple ranged fireballs. These guardian HP amounts are additional to the Spider's weighted ammo-based pool.

After all three die, the Spider returns to the saved spot with its unchanged health and resumes its half-health attacks with 50% faster movement and attack animation timing. An occupied return point delays the return instead of telefragging the player. Toggling attack phases off cancels the guardians and safely restores the Spider. Guardian identities, enlarged collision dimensions, hidden/return state and the once-only flag survive saves and rewind. Scaled VoxelDoom guardians use the existing CPU mesh path; ordinary voxel models keep GPU instancing.
