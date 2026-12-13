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
- **Energy** powers most weapons. Your starter is free, melee is free, and enemies drop blue energy orbs.
- **Armor** soaks hits and regenerates a point per second once you stop getting hit; health only comes back from potions, skills and blessings.
- **3 areas x 5 floors.** Each area rolls one of its biomes: Verdant Ruins or Frostbite Caverns, then Sunken Crypt, Sandscour Tomb or Toxic Mire, then Ember Depths, Iron Citadel or Neon Laboratory. Every biome has its own tileset, lighting, music and six enemy types. Elite (gold-outlined) enemies get more health and extra bullets.
- **Rooms lock** when you walk in and enemies warp in over 2-4 waves. Clear them to open the doors and get a reward chest. The exit portal is in the farthest room.
- **Every floor has a treasure room** (red rug, chest in the middle with a basic or uncommon weapon; deeper floors sometimes have a second one or a better iron chest) **and a merchant** (two weapons plus potions for gold). Statue rooms bless you for the floor. Guardian floors have a merchant and a treasure room right before the lair. Special rooms show on the minimap as soon as you've seen them.
- **8 guardians**, one per biome, each with its own attack patterns and an enraged second phase: Thornmaw, Yeti Monarch, Bone Tyrant, Dune Pharaoh, Bog Queen, Magma Colossus, Grand Warden and Overseer X.
- **32 blessings.** Pick one of three at the start of every area (more pellets, bouncing bullets, a third weapon slot, fireproof, vampiric kills, faster skills and more).
- **Gems** are earned from every run (gold collected, kills, guardians) and unlock heroes in the hall. The **weapon codex** tracks every weapon you've found.
- **Dev menu:** type `2323` in the hall or a run.

Saves live in `%APPDATA%\Knightshade\save.txt`.

## Building

`./build.sh win` cross-compiles the Windows exe with zig (`pip install ziglang pillow`), `./build.sh linux` builds a Linux binary. Pure C + raylib 5.5. All sprites (heroes, enemies, guardians, tiles, props and every weapon) are original pixel art generated by `tools/gen_assets.py`.

## Music and sound

All free-use (CC0) game music and sounds:

- [Juhani Junkala (SubspaceAudio)](https://opengameart.org/users/subspaceaudio): *Retro Game Music Pack* (title, Verdant Ruins, area 2 and 3 tracks, ending), *Chiptune Adventures* (hall, Toxic Mire, area 1 track, area 1 guardian) and *The Essential Retro Video Game Sound Effects Collection* (all sound effects)
- [MintoDog](https://opengameart.org/content/8bit-action-boss-battle): *8bit Action Boss Battle* and its *Climax* version (area 3 guardians, which switch to the climax when enraged)
- [HydroGene](https://opengameart.org/content/zelda-style-8-bit-boss-theme): *Zelda Style 8-bit Boss Theme* (area 2 guardians)
- [Jonathan So](https://opengameart.org/content/fields-of-ice): *Fields of Ice* (Frostbite Caverns)
- [Memoraphile / You're Perfect Studio](https://opengameart.org/content/spooky-dungeon): *Spooky Dungeon* (Sunken Crypt)
- [Wolfgang_](https://opengameart.org/users/wolfgang): *8-bit Haunted House Theme* (Iron Citadel) and *Desert Theme* (Sandscour Tomb)
- [Spring Spring](https://opengameart.org/content/fire-level): *Fire Level (VRC6 Rearrange)* (Ember Depths)
- [StormKMD](https://opengameart.org/content/2d-metroid-like-or-shooter-music): *2D Metroid-like or shooter music* (Neon Laboratory)
