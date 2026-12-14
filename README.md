# KNIGHTSHADE

A pixel-art roguelike dungeon shooter in the style of Soul Knight, rebuilt for mouse and keyboard. Pick a hero, dive through three areas of five floors each, grab whatever guns, staffs and swords the dungeon throws at you, and take down the guardian at the end of every area.

![icon](res/icon48.png)

## Download

**[Knightshade.ex_](https://github.com/binjin-maker/knight/raw/main/Knightshade.ex_)** (Windows 10/11, 64-bit)

Rename `Knightshade.ex_` to `Knightshade.exe` after downloading, then run it. It checks this repo every launch and updates itself automatically (the new version installs from the title screen or on the next launch).

## Controls

| Input | Action |
| --- | --- |
| WASD / arrows | Move |
| Mouse | Aim |
| Left click (hold) | Fire / swing. Bows and other charge weapons fire on release |
| Right click / Space / Shift | Hero skill |
| Q / mouse wheel | Swap weapon |
| E / F | Interact: open chests, pick up or buy weapons, statues, heroes, codex |
| Tab (hold) | Full map |
| Esc | Pause / settings |
| F11 | Fullscreen |

With a gun out, clicking while an enemy is right next to you does a free melee bash (toggle **Auto melee** in settings).

## The game

- **The hall.** Every run starts in the hall: walk up to a hero and press E to play as them (or unlock them with gems), browse the weapon codex at the bookstand, try your gun on the training dummy, then step into the portal.
- **12 heroes**, each with their own stats, starting weapon and skill: Vanguard (Dual Wield), Drifter (Combat Roll, 2 charges), Hexer (Chain Lightning), Ranger (Thornbind), Alchemist (Toxic Flask), Tinker (Auto-Turret), Nocturne (Blood Drain), Templar (Holy Aegis, reflects bullets), Cleric (Sanctuary), Berserker (Whirlwind), Unit-7 (Missile Swarm), Shade (Shadow Strike, kills refresh it). The first three are free.
- **471 weapons** across 21 classes: pistols, SMGs, rifles, shotguns, snipers, machine guns (with spin-up), continuous lasers, blasters, rocket and grenade launchers, bows and crossbows (charge shots), staffs, wands and spellbooks, swords (some fire sword waves), spears, axes, hammers, daggers, fists, throwing weapons (shuriken, boomerangs, chakrams...) and joke weapons (frying pan, baguette, wet fish, air guitar, plunger...). Six rarities (white, green, blue, purple, orange, red), elemental versions (fire burns, ice freezes, poison, shock chains), plus homing, piercing, bouncing, splitting, exploding and lobbed shots.
- **Armed enemies.** Goblins swing clubs and fire pistols, shamans and cultists cast from staffs and spellbooks, skeleton archers draw bows, knights fight with swords, halberds and shields, yetis and golems slam hammers, bots carry pulse rifles and railguns, drones and turrets have mounted guns, and the guardians wield a hammer, scythe, scepter, claymore or gatling. Their shots come out of their weapons, melee enemies wind up and swing (or thrust) in a locked direction you can dodge, and elites sometimes drop the weapon they were holding. Creatures (slimes, bats, beasts, plants) still bite, spit and charge.
- **Muzzle flashes** for every gun (flame bursts sized by weapon), energy flashes for blasters and staffs, plus ejected brass, red shotgun shells and gun smoke.
- **Runs save automatically** at the start of every floor (and whenever you pick a blessing). Quit any time — Esc → Save & Quit, or just close the window — and pick **CONTINUE** on the title screen to resume from the start of that floor with the same layout, weapons, blessings, gold and health. Dying, winning or abandoning ends the run; starting a new run from the hall abandons the saved one (you still get its gems). The checkpoint lives next to your save as `run.txt`.
- **Energy** powers most weapons. Your starter is free, melee is free, and enemies drop blue energy orbs.
- **Armor** soaks hits and regenerates a point per second once you stop getting hit; health only comes back from potions, skills and blessings.
- **3 areas x 5 floors.** Each area rolls one of its biomes: Verdant Ruins or Frostbite Caverns, then Sunken Crypt, Sandscour Tomb or Toxic Mire, then Ember Depths, Iron Citadel or Neon Laboratory. Every biome has its own tileset, lighting, music and six enemy types. Elite (gold-outlined) enemies get more health and extra bullets.
- **Rooms lock** when you walk in and enemies warp in over 2-4 waves. Clear them to open the doors and get a reward chest. The exit portal is in the farthest room.
- **Every floor has a treasure room** (red rug, chest in the middle with a basic or uncommon weapon; deeper floors sometimes have a second one or a better iron chest) **and a merchant** (two weapons plus potions for gold). Statue rooms bless you for the floor. Guardian floors have a merchant and a treasure room right before the lair. Special rooms show on the minimap as soon as you've seen them.
- **8 guardians**, one per biome, each with its own attack patterns and an enraged second phase. When a guardian enrages it sprays enough energy orbs across the arena to fully refill you, and it drops another full refill when it dies: Thornmaw, Yeti Monarch, Bone Tyrant, Dune Pharaoh, Bog Queen, Magma Colossus, Grand Warden and Overseer X.
- **Telegraphed guardian attacks.** Guardians mark their big attacks on the floor before they hit. A red zone fills up, flashes white just before it lands, and only hurts at the moment it fires. Charge and dash lanes, jump landings and teleport spots are marked too, and summoned minions rise out of glowing circles. Every guardian has two signature attacks on top of its old moves, and the second one unlocks when it enrages:
  - **Thornmaw:** Root Eruption sends rows of thorns bursting outward toward you. Thorn Bloom drops snaring vine circles and fires interlocking orb rings.
  - **Yeti Monarch:** Icicle Rain drops icicles on marked spots, and they shatter into shards. Frost Breath is a sweeping stream of ice. His charges lock their direction at the start of the windup and show their lane.
  - **Bone Tyrant:** Grave Spikes ripples three rings of bone spikes outward, each with a gap. Death March sweeps walls of bones across the arena from both sides; find the gap in each.
  - **Dune Pharaoh:** Wrath of Ra is a sun beam that slowly turns to follow you, so outrun it or put a wall between you. Quicksand opens pits that slow you and summons mummies.
  - **Bog Queen:** Geyser Line erupts acid geysers in a line that leave poison behind. Bubble Barrage fills the arena with huge slow bubbles that pop into droplets.
  - **Magma Colossus:** Lava Fissures split cracks outward from him that leave burning lava. Volcanic Core pulses fire rings and calls meteors down around you.
  - **Grand Warden:** Judgment Slams are three hammer slams that send out shockwaves. Iron Rain drops two rings of swords: the first says get out, the second says stay put.
  - **Overseer X:** Orbital Strike fires sky lasers that hunt you and burst into bolts. Laser Grid lights the arena up in a grid of lasers twice, so stand in a gap.
- **Hero upgrades.** Walk up to your current hero's pedestal in the hall and press E to open its upgrade panel, then spend gems to level it from 1 to 8 (200 / 400 / 650 / 1000 / 1400 / 1900 / 2500 gems, 8050 total). The levels give, in order: +1 max HP, +1 max armor, a rare starting weapon, +5% crit, +1 max HP, a 15% faster skill, and +1 armor with +60 energy. The 3rd upgrade swaps the hero's starting weapon for a rare one of the same type: Vanguard gets the Elite Pistol, Drifter the Desert Hawk, Hexer the Thunder Staff, Ranger the Hunter's Bow, Alchemist the Toxic Revolver, Tinker the Rivet Driver, Nocturne the Feather Darts, Templar the Morning Star, Cleric the Wizard's Wand, Berserker the Viking Axe, Unit-7 the Ion Blaster and Shade the Ninja Stars. Each hero levels up separately, the pedestal card shows its level, and upgrades apply from your next run.
- **Allies draw fire.** Enemies and guardians pick a target every half second or so. They go after the Tinker's turret (or any other ally) when it's closer than you and they can see it. They chase it, shoot it and hit it, and when it breaks they come back for you. The turret has 30 HP (45 with Pack Leader) and an HP bar. It only aims at enemies it can actually see, so it no longer turns or fires through walls.
- **Animated heavy weapons.** Gatlings spin their barrels while firing, faster as they spin up (enemy gatlings spin too). Bows pull the string back with a nocked arrow while you charge. Crossbows and rocket launchers look empty after a shot until they reload. Bows and crossbows fire arrows that match the size and material of the loaded one, so the Siege Ballista launches a huge iron bolt.
- **Fair boss hitboxes.** A guardian's body hitbox matches its 32px sprite, so charges like the Yeti Monarch's connect when he actually runs through you. Charges also sweep along their whole path.
- **DIE OF DOOM.** The green portal on the left side of the hall leads to Doom dungeons. Each one starts in a merchant's bazaar (3 Doom-rarity weapons and 4 potions, with prices that rise with depth), and every Doom run starts with 100 gold to spend there. Then come three boss arenas in a row. Each arena rolls its own environment (an area-1 biome, then area 2, then area 3), with that biome's tiles, lighting and guardian. Every guardian you kill drops a big Doom chest with 4 different weapons, each rare (about 72%), epic (25%) or legendary (3%); legendaries get a little more common the deeper you go. Clear all three and you pick 2 blessings, then a green portal takes you to the next dungeon. A dungeon never repeats the guardians of the one before it, and every dungeon makes guardians tougher: health goes up 35% per dungeon (compounding, so about 3.3x by dungeon 5) and they move and attack 10% faster per dungeon (capped at 60%). It never ends, so you keep fighting until you die. You get one blessing when you start, and the hall shows your deepest dungeon. Doom runs save too: when you enter an arena, when you kill its guardian and when you open its chest.
- **32 blessings.** Pick one of three at the start of every area (more pellets, bouncing bullets, a third weapon slot, fireproof, vampiric kills, faster skills and more).
- **Gems** are earned from every run (gold collected, kills, guardians) and unlock heroes in the hall. The **weapon codex** tracks every weapon you've found.
- **Dev menu:** type `2323` in the hall or a run.

Saves live in `%APPDATA%\Knightshade\save.txt`.

## Building

`./build.sh win` cross-compiles the Windows exe with zig (`pip install ziglang pillow`), `./build.sh linux` builds a Linux binary. Pure C + raylib 5.5. All sprites (heroes, enemies, guardians, tiles and props) are original pixel art generated by `tools/gen_assets.py`. Every one of the 471 weapons has its own hand-designed model built from shaded pixel parts by the weapon smith in `tools/weapon_art.py` + `tools/wa_*.py` (designs live in `tools/wa_designs.py`; `python3 tools/wa_preview.py pistol,smg out.png` renders a contact sheet).

## Music and sound

Every variant of every section has its own 3-track playlist; each floor plays a different one (order shuffles per run), and guardians have their own themes. All tracks are free-use from OpenGameArt — CC0 unless marked **CC-BY** (credited here as the license asks).

**Verdant Ruins (tribal jungle)**
- *Bamboo Blitz* — [Tsorthan Grove](https://opengameart.org/content/bamboo-blitz)
- *Junglexcessive* — [Tozan](https://opengameart.org/content/junglexcessive)
- *Tribal* — [Of Far Different Nature](https://opengameart.org/content/tribal)

**Frostbite Caverns (arctic)**
- *Fields of Ice* — [Jonathan So](https://opengameart.org/content/fields-of-ice)
- *8 bit lofi - Ice Cave* — [TAD](https://opengameart.org/content/8-bit-lofi-ice-cave)
- *A Night on the Ice* — [Umplix](https://opengameart.org/content/a-night-on-the-ice)

**Sunken Crypt (haunted)**
- *Spooky Dungeon* — [Memoraphile / You're Perfect Studio](https://opengameart.org/content/spooky-dungeon)
- *Zelda-like Dungeon theme* — [genderfreak](https://opengameart.org/node/165776)
- *Haunting Chiptune Loop [Void Estate]* — [Zane Little Music](https://opengameart.org/node/153209)

**Sandscour Tomb (desert)**
- *Desert Theme* — [Wolfgang_](https://opengameart.org/users/wolfgang)
- *Suez Crisis* — [Spring Spring](https://opengameart.org/content/suez-crisis)
- *Desert Loop* — [iamoneabe](https://opengameart.org/content/desert-loop)

**Toxic Mire (swamp)**
- *Alien Swamp* — [Spring Spring](https://opengameart.org/content/alien-swamp) (**CC-BY 3.0**)
- *Sewer Tunnel II* — [Tozan](https://opengameart.org/content/sewer-tunnel-ii)
- *Mysterious Sewer* — [smark](https://opengameart.org/content/mysterious-sewer)

**Ember Depths (volcano)**
- *Fire Level (VRC6 Rearrange)* — [Spring Spring](https://opengameart.org/content/fire-level)
- *Lava Area Theme* — [Wolfgang_](https://opengameart.org/content/lava-area-theme) (**CC-BY 4.0**)
- *Lava Cube* — [ThorneStarr](https://opengameart.org/content/lava-cube) (**CC-BY 3.0**)

**Iron Citadel (castle)**
- *8-bit Haunted House Theme* — [Wolfgang_](https://opengameart.org/node/126767)
- *Medieval: Battle* — [RandomMind](https://opengameart.org/content/medieval-battle)
- *[Chiptune] Medieval: The Bard's Tale* — [RandomMind](https://opengameart.org/content/chiptune-medieval-the-bards-tale)

**Neon Laboratory (sci-fi)**
- *2D Metroid-like or shooter music* — [StormKMD](https://opengameart.org/content/2d-metroid-like-or-shooter-music)
- *Experiment G* (T & T Free Cyberpunk Pack) — [tricksntraps](https://opengameart.org/content/t-t-free-cyberpunk-pack)
- *Space City* — [MintoDog](https://opengameart.org/node/169155)

**Everything else**
- [Juhani Junkala (SubspaceAudio)](https://opengameart.org/users/subspaceaudio): *Retro Game Music Pack* (title, ending), *Chiptune Adventures* (hall, area 1 guardians) and *The Essential Retro Video Game Sound Effects Collection* (all sound effects)
- [HydroGene](https://opengameart.org/content/zelda-style-8-bit-boss-theme): *Zelda Style 8-bit Boss Theme* (area 2 guardians)
- [MintoDog](https://opengameart.org/content/8bit-action-boss-battle): *8bit Action Boss Battle* and its *Climax* version (area 3 guardians, which switch to the climax when enraged)
