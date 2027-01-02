# Classic War Zones v0.33

A standalone, experimental free-roam combat plugin for original Windows GTA III and Vice City 1.0 English. The [install guide](INSTALL.txt) covers controls, settings and a first test. The Install directory contains both game builds. No game content, ASI loader or Classic Ragdolls binaries are bundled.

## Changes in v0.33

Vice City only. Not played yet.

- `Mob` in `Encounter.h` is where the story is with Sonny: `Away`, `Moved` (Rub Out, global 956), `Beaten` (Keep Your Friends Close, global 1080). `followMob()` in `Classic.cpp` reads it every tick. `nativeCrew()` gives Viceport to Diaz or the Forellis. Nothing is written to the script or the save.
- `Holdings`: Diaz cannot hold or win a block once he is dead. After the finale the Forellis win nothing and only Tommy can take their last block. `mobGone()` then takes them out of every rotation.
- `Respect.h`: sixth side, `Forellis`. -30 after Rub Out, enemies after Cap the Collector (global 1076). Files of v0.32 with five numbers still load.
- The Forellis share ped type 11 with every security guard. `MobTally` counts them by their two models instead (0x7D8E30, the game's counter of dead by model), and the type's own orders are ignored for them.
- `dgoona` and `dgoonc`, the men of Bar Brawl, load into free special-character slots like the Forellis do. `barGuy()` returns 0 until one is there, and nobody waits for it, except a war, for 0.9 s.
- `ModelBatch` and `SceneLoads` have room for ten models instead of seven.
- Tests: story and blocks in `tests/turf.cpp` and `tests/respect.cpp`, slots in `tests/wardrobe.cpp`, corners, docks and the one-in-three mix in `tests/street.cpp`. The story was also run inside the original `gta-vc.exe`, loaded but not playing.

## Changes in v0.32

Vice City gets respect. GTA III had it since v0.28; until now it was not compiled into the Vice City plugin. Not played yet.

- `Respect.h`: `Feel`, `Standing`, `Deeds` and `Memory` are shared. Each game has its own sides, story and bonds. Vice City: Cubans, Haitians, Sharks, Bikers, Diaz. Not included: the Forellis, who have no blocks here, and Tommy's own men.
- `story[]` maps Vice City's "mission passed" globals. Enemies for good: Diaz after Rub Out, Haitians after Trojan Voodoo. A gang that still has missions for him never falls below -45, so nobody is shot at on the way to a mission.
- `Respect.inl`: order "attack the player" in the ped types (0xA0DA64, +0x18, bit 0), kills by type (0x94DB64), rampage state (0xA10A72), meters from the HUD hook (0x557320). Orders that exist only during a mission are ignored.
- Kills in a war for a block weigh 2 instead of 12.
- Both games: an insult at a working place is kept until respect is next updated. Before, it could fall between two updates and be lost.
- Saved in `ViceCityWarZones.rsp` next to the plugin. Saved games are not touched.
- Tests: `tests/respect.cpp` and `tests/street.cpp` run for both games. The live side was also run inside the original `gta-vc.exe`, loaded but not playing.

## Changes in v0.31

- With Classic Emotes v0.2 the whole crew can join your party: guards at the doors, workers, men on patrol, people on the corners and your bodyguards. Only the ones who dance are left out of their routine, and afterwards each goes back to his own place.
- No automatic war starts next to you while people are dancing.
- Nothing else changed: positions, wars, respect and the INI are the same.

## Changes in v0.30

- Works together with Classic Emotes: whoever dances puts down his cup, crate or clipboard and gets up from his seat, and picks it up again afterwards.
- GTA III: gangs that dislike you do not join your party.
- Nothing else changed. The old INI keeps working.

## Changes in v0.29

- The respect meters use the game's own screen parts: heading font with outline, the colours of the clock, health and armour, and the bar missions use for damage. Same width as the radar and right above it. Radar and text sizes are read through the operands of the game's code (0x4A5055, 0x4A5075, 0x4A508B, 0x506B48, 0x506B5E), which the widescreen fix redirects.
- They come up for seven seconds when another gang's streets begin or respect changes by three points or more, and the changed part is lit before the bar catches up. `RespectMeters=2` keeps them on.

## Changes in v0.28

GTA III: respect, after GTA 2, driven by the story. Vice City only shares the version number: its places, crews and rules are unchanged.

- `Respect.h` (rules, tested on their own): eight sides, with the Hoods split into Red Jacks and Nines. `story[]` maps the "mission passed" globals of `main.scm` to what each mission means to which gang. `standing()` gives the story's base value and the limits the player can move inside. A gang the story makes an enemy is fixed at -100. A gang whose boss still needs him never goes below -45. Without a mission for them, nobody gets past neutral.
- `Respect.inl` (live side): reads the script variables (0x74B248), the order "attack the player" in the ped types (0x941594, +0x18, bit 0), kills by type (0x880DBC) and by model (0x6EDBE0). Kills during missions and rampages do not count. If the variables hold anything but 0 or 1 where `main.scm` 1.0 keeps its flags, only the game's own orders are used. Nothing of this is ever written.
- Killing one of a gang: -12, up to +5 with its enemies, -3 with its partners. Burning or stealing a vehicle at their working place: -20. It fades by one point in 90 seconds.
- Reactions in `GangLife.inl` and `Works.inl`: hated = attacked on sight, disliked = the warnings Vice City has, liked = a raised hand and free access, respected = a corner crew joins in when a gang attacks him.
- `planRaid(..., posse)`: three men and their car after a gang comes to hate him, at most every eight minutes.
- Meters: `CHud::Draw` (0x5052A0) is hooked and drawn over, above the radar.
- Street wars follow the story: Yardies against Cartel is gone (they are partners). New: Yardies-Diablos, Mafia-Cartel, Triads-Diablos, Yakuza-Yardies. Only Red Jacks fight the Cartel. After "Rumble" there are no Nines on the corners.
- `.rsp`: a text file next to the plugin, by the clock of the save, like the `.trf`.
- Tests: `tests/respect.cpp` plays the story from the first mission to the last; `respectScenario` in `tests/street.cpp`; 80 simulated visits in `tests/raid.cpp`. The live side was also run inside the original `gta3.exe` (frozen, not played).

## Changes in v0.27

GTA III only, after the first log of v0.26 (props, seats and crews all worked). Vice City's places, poses and crews are byte for byte the same.

- `Rig::sit` takes the place in front of the seat and what he looks at. He is drawn there, even when the game stopped him up to 1.3 m short, and turned to the table. The hand with the bottle uses the same place (`Arm::hold`).
- The upper body is straightened on a seat: `idle_tired` bends double.
- Seated members walk to within 0.4 m (was 1.05 m), and stand up first when they are pushed away.
- Operations start 104 m away (was 66 m), so a car does not arrive before the crew. The planned vehicle gets 5 s to load before a substitute is used.
- `Daylight`: props take the colour of the game's ambient and direct light; fire and embers do not.

## Changes in v0.26

Audit of what the two games share, against both original executables.

- GTA III: `hookBodies()` runs on the first game tick instead of at load. Renderer mods (Skin and Bones) may replace `CPed::Render` while the game loads; a hook placed before that is lost. Vice City still hooks at load.
- Ped type numbers mean other gangs in the other game: `smgShare()` per game, and `ForelliSkins` is ignored in GTA III, where number 11 is the Yardies.
- The Vice City bone lookup (0x646390) is no longer compiled into the GTA III build.
- A seated man who is hit leaves the seat pose at once.
- Checked with the real executables loaded but not run: both plugins in either order change no common code at load, a plugin in the wrong game changes nothing, and the poses run through GTA III's own drawing functions for gang01 to gang14, also with another detour on the same function.

## Changes in v0.25

Not run in the games. Addresses were read from the original `gta3.exe`.

- GTA III gets the scenes, props, hands and working crews of Vice City. `Scenery art` in `Classic.cpp` holds the drawing addresses of both games. In GTA III the body hook is `CPed::Render` (0x4D03F0), because heads and hands are drawn after the clump from the same bones.
- `Rig::sit` in `Hands.h`: GTA III has no sitting animation, so hips, legs and resting hands are placed by turning the bones. `Arm::attach` maps the 16 bones to the numbers the poses use. `Build::of` has measurements for gang01 to gang14 of the skinned models.
- `District.h`: 25 areas from `gta3.zon`, owners from the zone set-up in `main.scm` (command 0x015C). Areas without gangs there are neutral. Areas 0 to 8 keep their numbers in the `.trf`.
- `operations[]` and `plans[]` for GTA III in `Works.h`, checked against the map collision and rendered with the real models.
- Tests: districts, sitting, operations and scenes now run for both games.

## Changes in v0.24

Not run in the games.

- `Road.h`: `gangCar()` (one car per gang) and `pickLane()`, which reads the road graph the game keeps in memory (node links, car path links, lanes per direction) and refuses directions without a lane.
- `stayAboard()` in `Motorcade.inl`: command 0x01C2 gives a passenger the objective "leave car" (`CleanUpThisPed`, 0x45EB10 / 0x45479x). He is now handed back without it.
- Tests: `tests/road.cpp`, passenger and car checks in `tests/ride.cpp`.

## Changes in v0.23

- Gang operations: `operations[]` and `rivalPlans[]` in `Works.h`, run by the same `Works` crew code with the owner of the district as staff. Placed and checked against the map collision.
- `Alarm` in `Classic.cpp`: a player war is announced 12-15 s ahead; one support car joins the first wave.
- Tests: `operationScenario` in `tests/street.cpp`.

## Changes in v0.22

- The beach side and the airport are neutral (`calm()` in `District.h`), as in the original `main.scm` zone set-up.
- `Ledger`: every change of turf is stored with the game clock, which is part of the save. Loading a game restores the blocks of that moment.

## Changes in v0.21

- Bought properties are Tommy's own blocks inside other gangs' districts (`blocks[]` in `District.h`): turf, passers-by, the game's street gangs and the coloured map all use them. Player wars still concern the district around a block.

## Changes in v0.20

- Turf map (Vice City): `0x4C4200` (blips) is hooked and the blocks are painted under the blips, on the radar and in the pause menu. Screen position is read from the operands of the game's own code, so widescreen fixes are followed. `Turfmap.h`, `Turfmap.inl`, `Land.h`.
- Area borders come from `navig.zon`; Leaf Links and Escobar Airport are new areas at the end of the list, old `.trf` files stay valid.
- A beaten gang leaves: landmark corners, passers-by, patrols, the game's gang cars and people left on the street (`Leavers.inl`).
- Tests: `tests/turfmap.cpp`, clean-up scenario in `tests/soldiers.cpp`.

## Changes in v0.19

Not run in the games. Addresses and commands were read from the original `gta-vc.exe`.

- `District.h`: nine areas per game, `Holdings` (who took what, text file, two losses in a row), `KillWatch` (three kills in a minute, from the game's own counters at 0x94DB64), `handOver` (zone shares).
- `zoneInfo` hooks 0x4DC500 (`GetZoneInfoForTimeOfDay`) and changes the returned copy, so the game's own pedestrians and model streaming follow the turf. The stored zones and the save keep the story's gangs. The hook is skipped if the first 13 bytes differ.
- `Raid.inl`: the three waves inside `Fight`. The player and his men are `guest` actors: targets for `battle`, never ordered. A new approach is searched for each wave and whenever he moves 20 m.
- `Soldiers.inl`: commands 0x01DF/0x01E0 (leader), 0x01D4/0x01D3 (car), 0x0187/0x0164 (radar). A man who stops following is called over.
- `GangLife::resent`: look, warn, shoot. `detach` takes a man out of his crew, his place is refilled the usual way.
- `Cover.inl` asks for standing cars (`parked`). In the simulated battles men are behind cover 26 % of the time, 17 % in v0.18.
- New tests: `turf`, `raid` (160 simulated wars), `soldiers`, and the warnings in `street`.

## Changes in v0.18

Not run in the games. `Act::Guard` takes the twist of about 16 degrees out of the idle animation's shoulders (spine and chest half each, head direction kept) before the arms are solved, and both wrists mirror each other about the middle line.

## Changes in v0.17

Not run in the games. `Act::Guard` is measured from the spine and the depth of the stomach (`Build::belly`) instead of from each shoulder; the idle animation turns the shoulders by about 11 cm. `Native::onMap` guards the sphere, ground and sight tests: the game clamps its sector index to 80 (100 in GTA III) instead of 79 (99).

## Changes in v0.16

Not run in the games. `gta3.dir` lists chef, PGa and PGb twice; the game uses the first entry, the offline tools had read the last one. `Build` in `Leisure.h` now holds lips, fist depth and finger position per gang model, measured on the first entries.

## Changes in v0.15

Not run in the games. Checked by posing the original gang models offline with the plugin's own code.

- `Hands.h` holds the skeleton maths without game memory: `Rig::reach` solves one arm for a wrist position and turns the hand to a wanted frame, fingers open by an angle. `Serving.inl` only attaches it to the live clump.
- Props are placed first and the hand follows: filter, rim or straw to the mouth of the head bone, pen tip to the page (`Pad`), flat hands to the sides of `halfWidth(goods)`.
- `beatOf` gives the rhythm of a drag or a sip. `Serving::haze` draws smoke into its own mesh, after everything solid and without writing depth.
- `Cost::ms` subtracts integer ticks first; with the x87 unit at single precision the old value was 0 or 64 ms.

## Changes in v0.14 (both games)

- `record` keeps the log open. `canRead` remembers an answer for one clock tick.
- `Cost` times the add-on per tick and reports it in the "Street war" line.
- The v0.13 session ended in a crash inside Classic Ragdolls v0.77, not in this add-on.

## Changes in v0.13 (both games)

Not run in the games. Evidence: v0.12 and Ragdolls v0.76 logs, and the player's words, that crews walk at each other and shoot, and that wars cost a lot of FPS.

- `Source/Cover.inl`: `scoutOne` looks for waist-high cover with a low and a high ray, for a way round the side, and for spread places in the open. It runs a few tries per tick, starting in the standoff. `battle` sends men there, holds them, and moves one or two at a time.
- `Native::hold` is script command 0x0350. Disassembly of both executables shows it sets one ped flag that keeps the kill objective from walking to the target. The game then alternates bursts and ducking. The flag is cleared before every run, on release, in a rout and in the aftermath.
- `LivePerCrew` (8) replaces `ActivePerCrew` (12). The roster size is unchanged.
- `tests/cover.cpp` fights 60 simulated battles with the old and the new rules. It is a simple stand-in for the game: it shows movement and spacing, not real fight lengths.
- The "Fight duration" log line also counts places, cover, flanks, pushes and men who fell back.

## Changes in v0.12 (Vice City)

Not run in the game. Evidence: the v0.11 log and the player's words, that the crews stand in odd places and in Tommy's way, sit inside the couch, and are far too many.

- The v0.11 search for free space was run offline against the collision data of the player's own game files and gave the coordinates in his log. It is replaced by `plans` in `Source/Works.h`: positions, directions, doors and guard posts set by hand for all 11 places. The same offline check places every job.
- `Works.inl`: `arrange` and `place` only confirm the floor. `crosses` keeps walks out of the doorway. A man steps aside when the player pushes into him.
- `CardTable.h`, `Mansion.h`: `SEAT_idle` puts the hips 42 cm behind the ped position and the thighs 46 cm above the floor. Seats are built around those numbers.
- Crew size 6, `MenPerBusiness` and `MansionPairs` replace the old INI names. Corners, hangouts and foot patrols stay away from a staffed business.

## Changes in v0.11 (Vice City)

Not run in the game. Evidence: a v0.10 log and the player's words, that the businesses feel lifeless and the guards are badly placed. In that log one Sunshine Autos guard stood 6.8 m from the marker and the other 2.7 m, and one Cherry Popper guard had three spots in three visits.

- `Source/Works.h`: work poses, props and the job plan of each business. Pure code, covered by `tests/street.cpp`.
- `Source/Works.inl`: finds space once per business and keeps it for the session. It checks ground, walls, the road, the way to the door and the other places. Then it parks vehicles and runs each man's routine.
- `Source/Workshop.inl`: business vehicles. They are created by script command and released at once, because the game saves mission vehicles. `bIsLocked` keeps them from being cleaned up. The hood is raised by turning its frame.
- `Source/Serving.inl`, `Arm::work`: bends the torso in two steps and solves both arms on the skinned pose for one draw, then restores it.
- Guards: `Works::findPosts` looks for the wall behind the marker and uses one mirrored pair of posts. `StreetLife::attend` turns a guard back to the street.
- `Frame::peace` in `Encounter.h`: no automatic war near a business, and none in the first 20 seconds after leaving.
- Offsets for the vehicle, door, hood frame and flags are from Plugin-SDK.

## Changes in v0.10 (both games)

Neither game was run for this version. Evidence: v0.9 logs from both games and the player's own words, that wars start at random, end too fast, and only the Vercetti crew feels alive. The old timers allowed a war every 18 to 34 seconds or on any change of block.

- `Source/Standoff.inl`: `Fight` now has the stages Standoff, War and Aftermath. `brood` walks the first group in and runs the build-up, `open` staggers the first shots, `rout` breaks a beaten crew, `holdStreet` keeps the winners there. `BuildUp=0` restores shooting on arrival. The v0.9 encounter tests still run against that mode.
- `Source/GangLife.inl`: corners are hashed from the map position, so a corner keeps its place, gang and scene. Members can always walk in from out of view. Furniture only appears out of view.
- `Source/District.h`: `turf` gives every block one owner. The areas are approximations of the story map, not read from the game's zone data.
- `Native::keep`: GTA III logged 14 and 13 arrivals with never more than one per side alive. The likely cause is the game's own cleanup of random pedestrians that are out of view and more than about 25 m away. Members out there are temporarily marked as in use (offset 0x160), and handed back when near, in view, dead or released.
- New INI names for the war timers (`QuietMin`, `QuietMax`, `FirstWarDelay`, `SameSpotDelay`, `NewBlockWar`, `MaxShootout`), so an older INI does not bring the short ones back.
- Script command numbers and the clock address were checked against Plugin-SDK.

## Changes in v0.9 (both games)

Six of the eight finished fights in the v0.7 log lasted under six seconds with three to six fighters per side. In all six the player was 170 to 437 m away moments later: the war had started while they drove past. Neither game was run for this version.

- Automatic wars wait until the player is slower than `WarMaxSpeedKmh` (32 by default, 0 = never wait). Keys work at any speed. The log says `War ready - waiting for the player to slow down`.
- Driving 69 m away pauses the arrivals instead of cancelling them for good. The fight still ends at 100 m.
- A fight that ends because the player left says `Player drove on`, not `Fight resolved`.
- Includes the v0.8 streaming work for the airport crew, unchanged.

## Vice City changes in v0.8

The v0.7 play report showed repeated timeouts after both airport outfits were found. The Malibu exterior and bar also waited for models. The log did not capture the exact reason for each delay. This build addresses the gap between requesting a model and creating a ped, with more detail in the next log.

- SceneLoads.h adds temporary streaming requirements for missing property crew models, their basic weapons, the Kaufman cab and both airport peds. It tracks up to seven slots. Requirements expire after 6.5 seconds unless a battle still uses them for its opening. A mission, an unsupported interior or disabling the plugin ends these holds. The code leaves pre-existing requirements alone and checks the identity of each special slot before releasing it. A world reset discards old handles.
- Wardrobe.inl verifies the two outfits separately. A special model bound by name with no queued load gets a direct request. The fight planner gives the pair up to 3.2 seconds to load before choosing another matchup. Recycled slots invalidate a pending plan. The log identifies the load state of each variant.
- The Malibu entry fade permits screened placement while the screen is black. Distance, floor, collision and ownership checks remain active. Render.inl records a successful mesh submission separately from the hand poses for cards and chess. A submission alone does not establish visibility.
- Tests cover arriving at an owned club with both ped models absent, crossing into the bar during a load, preserving an existing weapon reservation, a fight borrowing a model, staggered airport loads and reused slots. The games themselves still require a live test. The v0.7 settings are compatible. GTA III gameplay is unchanged.

## Build and test

Use Bash, a host C++17 compiler and the 32-bit MinGW-w64 cross compiler. Run these commands from this directory.

```sh
cd Source
./test.sh
./build.sh
```

The build defaults to i686-w64-mingw32-gcc-posix and i686-w64-mingw32-g++-posix. Set CC and CXX for alternate x86 Windows compilers, and HOST_CXX for the native tests. The build writes the ASIs, default INIs and third-party license under Install. Keep personalized INIs elsewhere.

## What runs in the game

- Classic.cpp holds the version checks, x86 interfaces, input, streaming adapter, collision and logging. The code runs after the stock population update. The existing Classic Ragdolls plugin can stay installed. Check for conflicts if another ASI also intercepts RenderEffects.
- Encounter.h schedules one fight at a time. Automatic searches normally start after six seconds of eligible game time. A seated pair gets up to 22 seconds to play the first hand. Manual fights leave the automatic timer running. There is a short quiet period after either type of encounter. Moving to another block can trigger an earlier search. The INI controls group size, reserves, active limits and timing.
- Entrances.inl finds two separate entry points, each with a route to its side of the street. The planner alternates intersections, flanks and bends. In a long unobstructed street it can start a fight behind the player. It verifies ground, occupancy and clearance before sending two scouts. Later checks add at most one regular fighter per side per step. A separate emergency call can bring two more. Entrants get staggered movement orders or start with an exchange of fire if their initial sight line permits it.
- View.h uses screen coordinates with a margin for movement. Classic.cpp projects through CSprite::CalcScreenCoors and uses the native camera position and RsGlobal dimensions. A position inside the frame must be screened on multiple sight lines. The same camera test applies to foot backup and the support vehicle. A turning camera can postpone an arrival. Finite checks cannot guarantee perfect concealment with every camera mod or moving object.
- The default opening roster is 10 to 12 per side plus four reserve slots per side, with an active limit of 12 foot fighters per side. The drive-by and backup cars each seat two. Dismounted backup counts towards the active foot limit. Ambient groups and responding police are separate. The planner stops adding regular troops after 34 seconds or when the player travels too far. Peak counts are sampled, not simultaneous totals. The streamed models are retained through the initial entrance window for up to 12 seconds.
- Tactics.inl handles arrivals, tactical movement, target changes, backup and retreats. It checks active actors every 450 ms. Only one discretionary maneuver is started per check and each retarget tests at most three candidate sight lines. A movement order can be delayed by an injury. Suspected recycled or script-owned peds are skipped. Group sizes and weapon counts in the initial log message describe the plan. The deployment log shows actual arrivals.
- Models.h prioritizes one skin per side and the basic weapons, with a same-gang fallback after 550 ms. An optional priority-only pass after 950 ms is exclusive to manual requests. Model flags are shared bits. The code releases temporary script requirements it added. Other mods concurrently manipulating the same flags can affect retention.
- Ride.h checks road nodes, spawn clearance and the moving passenger's firing arc. Motorcade.inl wraps the games' built-in script commands in a separate short-lived script context with local output and saves the parameter scratch space used by these commands. GTA III uses fixed-point script floats. Vice City uses 32-bit floats. Calls use the version-specific addresses for the original games.
- Support.inl keeps the drive-by and the reinforcement delivery in separate controllers. Each has its own seats, handle checks and team. A regular drive-by can still have foot reinforcements. A delivery can fall back to foot backup before dispatch. The controller checks the handles, model, seats, health and motion before firing. It uses the engine's single-round, particle and tracer functions for at most three three-shot bursts. It checks the player's proximity to the line of fire, but other native combat and stray shots can still hurt the player. No custom shooting animation or audio track is included.
- Reinforcement passengers enter the foot roster only after exiting the car and returning to ambient status. The controller relinquishes surviving vehicles and occupants using native cleanup commands. A fight can finish before the car reaches the scene. Native AI, vehicle routing and population culling can interrupt an encounter.

## Mansion life in Vice City

The estate has its own schedule in Residents.inl. The front court, rear garden and interior use separate sets of candidate positions. The owner check accepts the estate radar marker or an acquired business. PropertyGuards=2 bypasses this check without editing the save or unlocking any doors. The user can disable these additions with MansionLife=0.

- Two guards stay at their posts. Two other members walk a checked route, stop briefly at each end and head back. Ground samples along the route check for abrupt elevation changes. The nearest crew members can glance at the player, with a shared cooldown to avoid synchronized reactions.
- Up to three additional pairs use a game table, an open pizza box and a bench. Each pair has independent placement, health and handle checks. The director tries at most one new pair per population poll. A busy ped pool, visibility, native AI or unsuitable ground can reduce the head count. A full scene has ten controlled peds. Native pedestrians and previously released actors are separate.
- Mansion.h draws the furniture and plays two scripted chess lines. The pair starts with chess indoors and cards outside. Once a minute the pair can change games when the table is out of view. Serving.inl temporarily adjusts the right arm during turns and bites. The hand follows a reachable target, with no finger or grip simulation. The furniture is decorative. Chips and pieces animate independently of the hand.
- The camera fade permits placement while entering the hall. The normal ground and collision checks still run. Area changes, mission starts and disabling the mod clear the furniture and return living actors to ambient AI. Only the current area is populated. QuietEstate=1 defers new automatic wars on the grounds. Manual outdoor requests remain available.

## Street life

- District.h picks local crews and checks pairs of positions before spawning. The road and footpath searches use different path node types. Street.inl polls every 245 ms of eligible game time and tries one background placement per poll. The scheduler allows one walking pair, one social pair and one guard pair outside the estate. A cruising sedan is handed back to normal traffic immediately and tracked by a weak handle. Population density, streaming and camera position can delay any group.
- Properties.h covers all 15 CStats purchase flags, the estate, Ocean View Hotel and a second scene inside the Malibu. Site selection checks eligibility before distance. The estate uses the nearby V or save icon, or acquisition of a business in the normal story. A custom save or changed storyline may require PropertyGuards=2. Only the nearest location is active. The first 25.5 seconds at a property postpone new automatic fights. Manual requests still work outdoors.
- Guards use models 95 and 96, with position and collision checks per guard. When a doorway stays in view, alternate approaches let the pair walk in. After casualties a surviving guard can get a replacement. Gang response is limited to hostile participants enrolled by the director. The existing game AI handles other reactions. Kaufman Cabs uses traffic model 216 and the normal driving AI. A cab patrol needs a safe road and available vehicle slots.
- Wardrobe.inl handles the two airport crew models used by the Vice City intro. It checks the character archive, ped type, slot name, active references and streaming state before requesting sgoona and sgoonb. Club staff slots are excluded. Both variants must be resident before a Forelli fight or patrol can proceed. If they cannot be loaded, the encounter planner picks a different rivalry. ForelliSkins=0 removes that faction. Gang type 11 can share relationship rules with existing security guards.
- CardTable.h generates table and card geometry. Leisure.h computes arm targets and builds cocktails, cones, coffee cups and a clipboard. Serving.inl checks identity, clump and skeleton, poses the right arm for one draw, then restores the matrices. Render.inl draws the temporary meshes through RenderWare before effects. The meshes have no collision or saved game objects. Refreshments=0 skips the clump hook. Hangouts=0 skips both rendering hooks. If the props are unavailable, groups can use conversation at regular venues. The estate skips groups that require missing furniture. Hand props can be absent if a replacement model or renderer is incompatible.
- Classic.cpp enables Malibu staff in area 17 and the mansion crew in area 2. No war, police response or car starts inside. Missions and cutscenes suspend the director. The mod never writes ownership flags. Leaving the area hands the remaining peds to the game. Existing traffic and pedestrians can linger.
- Classic III keeps its original gangs and uses conversations instead of seated scenes. No user save changes or extra game assets are required.

## Test coverage and limits

The host tests use simulated worlds and a stub command interpreter. They exercise automatic timing, a narrow road, simulated camera turns, staggered deployment, active caps and reserves up to the 16-per-side setting. They cover randomized layouts at all sizes, rifle streaks, target changes, injury recovery, retreats, single-wave backup, rejected spawns, streaming and mission transitions. The vehicle tests exercise both script encodings, seat loss, blocked roads, driver death, missions, pool pressure, movement-gated bursts, exits and invalidated handles. The street and leisure simulations cover all purchase flags, indoor transitions, independent guard placement, interruptions, controlled slot reuse, serving gestures, bone lengths, mesh bounds, missing models, police response and the conversational fallback. The mansion simulations exercise the two areas, simultaneous groups, gesture timing, ownership, chess captures, mesh limits, reduced population and cleanup. These tests do not execute the retail engines. The ABI, physics, actual animation, audio, traffic behavior, FPS and interaction with third-party mods require live testing.

First test without keys in outdoor free roam. Use M on a long street for a drive-by test. To favor backup vehicles set BackupChance and BackupCarChance to 100 and DriveByChance to zero. Check the log for whether the car was dispatched, whether shots were attempted and how many reinforcements joined. To check property guards without a completed save, set PropertyGuards=2. To see the outfit fallback, set ForelliSkins=0.

## References

The interfaces were checked against [Plugin-SDK for III](https://github.com/DK22Pac/plugin-sdk/tree/master/plugin_III/game_III), [Plugin-SDK for VC](https://github.com/DK22Pac/plugin-sdk/tree/master/plugin_vc/game_vc) and the existing Classic Ragdolls adapters. The script formats and commands were cross-checked with [Plugin-SDK's command interface](https://github.com/DK22Pac/plugin-sdk/tree/master/shared/extensions) and [Sanny Builder Library](https://github.com/sannybuilder/library). The x86 portion of [MinHook v1.3.4](https://github.com/TsudaKageyu/minhook/tree/v1.3.4) is included with its license under Source/vendor/minhook.


The location and model checks also used the [VC-Practice script references](https://github.com/MhmdFVC/VC-Practice) and the [Cheat Menu VC data index](https://github.com/user-grinch/Cheat-Menu/tree/master/resource/CheatMenuVC/data). The airport model names were checked against the [intro script](https://github.com/x87/gta-extended/blob/miami/gta3script/main/intro.sc). The projects and game assets are not included.

The estate coordinates and transitions were checked against the [mansion mission](https://github.com/x87/gta-extended/blob/miami/gta3script/main/baron5.sc), [finale](https://github.com/x87/gta-extended/blob/miami/gta3script/main/finale.sc) and [interior transitions](https://github.com/MhmdFVC/VC-Practice/blob/master/main/interiors.sc). No mission code or game assets are bundled.
