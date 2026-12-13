# One-off: converts the downloaded CC0 packs into res/music and res/sfx (sources listed in README).
import json, subprocess, sys, os
M = "/tmp/mus"
S = "/tmp/sfx512/The Essential Retro Video Game Sound Effects Collection [512 sounds] By Juhani Junkala"
OUT = os.path.join(os.path.dirname(__file__), "..", "res")
music = {
    "title":   f"{M}/act/Juhani Junkala [Retro Game Music Pack] Title Screen.wav",
    "lobby":   f"{M}/adv/Juhani Junkala [Chiptune Adventures] 4. Stage Select.ogg",
    "forest":  f"{M}/act/Juhani Junkala [Retro Game Music Pack] Level 1.wav",
    "ice":     f"{M}/ice/ice.wav",
    "crypt":   f"{M}/spooky/sd.ogg",
    "desert":  f"{M}/desert/db.wav",
    "swamp":   f"{M}/adv/Juhani Junkala [Chiptune Adventures] 2. Stage 2.ogg",
    "volcano": f"{M}/fire/vrc6.mp3",
    "castle":  f"{M}/haunt/hc.wav",
    "lab":     f"{M}/lab/loop3.ogg",
    "alt1":    f"{M}/adv/Juhani Junkala [Chiptune Adventures] 1. Stage 1.ogg",
    "alt2":    f"{M}/act/Juhani Junkala [Retro Game Music Pack] Level 2.wav",
    "alt3":    f"{M}/act/Juhani Junkala [Retro Game Music Pack] Level 3.wav",
    "boss1":   f"{M}/adv/Juhani Junkala [Chiptune Adventures] 3. Boss Fight.ogg",
    "boss2":   f"{M}/hydro/boss.mp3",
    "boss3":   f"{M}/boss/boss.ogg",
    "boss3b":  f"{M}/boss/climax.ogg",
    "ending":  f"{M}/act/Juhani Junkala [Retro Game Music Pack] Ending.wav",
}
sfx = {
    "shot_light": "Weapons/Single Shot Sounds/sfx_weapon_singleshot14.wav",
    "shot_light2": "Weapons/Single Shot Sounds/sfx_weapon_singleshot16.wav",
    "shot_mid": "Weapons/Single Shot Sounds/sfx_weapon_singleshot13.wav",
    "shot_mid2": "Weapons/Single Shot Sounds/sfx_weapon_singleshot17.wav",
    "shot_heavy": "Weapons/Single Shot Sounds/sfx_weapon_singleshot21.wav",
    "shot_smg": "Weapons/Single Shot Sounds/sfx_weapon_singleshot20.wav",
    "shot_enemy": "Weapons/Single Shot Sounds/sfx_weapon_singleshot5.wav",
    "shotgun": "Weapons/Shotgun/sfx_weapon_shotgun1.wav",
    "shotgun2": "Weapons/Shotgun/sfx_weapon_shotgun3.wav",
    "laser_s": "Weapons/Lasers/sfx_wpn_laser2.wav",
    "laser_s2": "Weapons/Lasers/sfx_wpn_laser10.wav",
    "laser_m": "Weapons/Lasers/sfx_wpn_laser9.wav",
    "laser_b": "Weapons/Lasers/sfx_wpn_laser4.wav",
    "beam": "Weapons/Lasers/sfx_wpn_laser8.wav",
    "magic": "Weapons/Lasers/sfx_wpn_laser1.wav",
    "magic2": "Weapons/Lasers/sfx_wpn_laser7.wav",
    "zap": "Weapons/Lasers/sfx_wpn_laser3.wav",
    "rocket": "Weapons/Grenade Whistles/sfx_wpn_missilelaunch.wav",
    "cannon": "Weapons/Cannon/sfx_wpn_cannon4.wav",
    "swing": "Weapons/Melee/sfx_wpn_sword1.wav",
    "swing2": "Weapons/Melee/sfx_wpn_sword2.wav",
    "swing_heavy": "Weapons/Melee/sfx_wpn_punch4.wav",
    "stab": "Weapons/Melee/sfx_wpn_dagger.wav",
    "bonk": "Weapons/Melee/sfx_wpn_punch3.wav",
    "bow": "Weapons/Melee/sfx_wpn_sword3.wav",
    "noammo": "Weapons/Out of Ammo/sfx_wpn_noammo1.wav",
    "swap": "Weapons/Out of Ammo/sfx_wpn_reload.wav",
    "exp_s": "Explosions/Shortest/sfx_exp_shortest_hard5.wav",
    "exp_s2": "Explosions/Shortest/sfx_exp_shortest_hard4.wav",
    "exp_m": "Explosions/Short/sfx_exp_short_hard8.wav",
    "exp_m2": "Explosions/Short/sfx_exp_short_hard10.wav",
    "exp_big": "Explosions/Long/sfx_exp_long1.wav",
    "exp_cluster": "Explosions/Clusters/sfx_exp_cluster3.wav",
    "pop": "Explosions/Shortest/sfx_exp_shortest_soft7.wav",
    "hit": "General Sounds/Simple Damage Sounds/sfx_damage_hit4.wav",
    "hit2": "General Sounds/Simple Damage Sounds/sfx_damage_hit1.wav",
    "hit3": "General Sounds/Simple Damage Sounds/sfx_damage_hit9.wav",
    "wall": "General Sounds/Impacts/sfx_sounds_impact3.wav",
    "slam": "General Sounds/Impacts/sfx_sounds_impact12.wav",
    "thud": "General Sounds/Impacts/sfx_sounds_impact15.wav",
    "hurt": "General Sounds/Negative Sounds/sfx_sounds_damage1.wav",
    "armor": "General Sounds/Negative Sounds/sfx_sounds_damage3.wav",
    "die_mon": "Death Screams/Alien/sfx_deathscream_alien6.wav",
    "die_mon2": "Death Screams/Alien/sfx_deathscream_alien5.wav",
    "die_bot": "Death Screams/Robot/sfx_deathscream_robot1.wav",
    "die_hum": "Death Screams/Human/sfx_deathscream_human4.wav",
    "die_player": "Death Screams/Human/sfx_deathscream_human1.wav",
    "coin": "General Sounds/Coins/sfx_coin_single3.wav",
    "coin2": "General Sounds/Coins/sfx_coin_single5.wav",
    "coins": "General Sounds/Coins/sfx_coin_cluster3.wav",
    "energy": "General Sounds/High Pitched Sounds/sfx_sounds_high2.wav",
    "heal": "General Sounds/Positive Sounds/sfx_sounds_powerup6.wav",
    "buff": "General Sounds/Fanfares/sfx_sounds_fanfare1.wav",
    "fanfare": "General Sounds/Fanfares/sfx_sounds_fanfare3.wav",
    "chest": "General Sounds/Interactions/sfx_sounds_interaction9.wav",
    "pickup": "General Sounds/Interactions/sfx_sounds_interaction5.wav",
    "door": "Movement/Opening Doors/sfx_movement_dooropen1.wav",
    "portal": "Movement/Portals and Transitions/sfx_movement_portal2.wav",
    "teleport": "Movement/Portals and Transitions/sfx_movement_portal5.wav",
    "menu_move": "General Sounds/Menu Sounds/sfx_menu_move1.wav",
    "menu_sel": "General Sounds/Menu Sounds/sfx_menu_select1.wav",
    "pause_in": "General Sounds/Pause Sounds/sfx_sounds_pause1_in.wav",
    "pause_out": "General Sounds/Pause Sounds/sfx_sounds_pause1_out.wav",
    "error": "General Sounds/Negative Sounds/sfx_sounds_error3.wav",
    "skill": "General Sounds/Positive Sounds/sfx_sounds_powerup13.wav",
    "skill2": "General Sounds/Positive Sounds/sfx_sounds_powerup5.wav",
    "clear": "General Sounds/Positive Sounds/sfx_sounds_powerup12.wav",
    "alarm": "General Sounds/Alarms/Alarms/sfx_alarm_loop1.wav",
    "lowhp": "General Sounds/Alarms/Low health Alarms/sfx_lowhealth_alarmloop1.wav",
    "dodge": "Movement/Jumping and Landing/sfx_movement_jump3.wav",
    "spawn": "General Sounds/Weird Sounds/sfx_sound_bling.wav",
    "freeze": "General Sounds/High Pitched Sounds/sfx_sounds_high5.wav",
    "shock": "Weapons/Lasers/sfx_wpn_laser11.wav",
    "blip": "General Sounds/Simple Bleeps/sfx_sounds_Blip7.wav",
    "buy": "General Sounds/Coins/sfx_coin_double2.wav",
    "levelup": "General Sounds/Positive Sounds/sfx_sounds_powerup2.wav",
}
def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)
for name, src in music.items():
    r = run(["ffmpeg", "-hide_banner", "-i", src, "-af", "loudnorm=I=-15:TP=-1.5:LRA=11:print_format=json", "-f", "null", "-"])
    js = r.stderr[r.stderr.rfind("{"):r.stderr.rfind("}") + 1]
    m = json.loads(js)
    af = (f"loudnorm=I=-15:TP=-1.5:LRA=11:measured_I={m['input_i']}:measured_TP={m['input_tp']}:"
          f"measured_LRA={m['input_lra']}:measured_thresh={m['input_thresh']}:offset={m['target_offset']}:linear=true")
    out = os.path.join(OUT, "music", name + ".ogg")
    r = run(["ffmpeg", "-y", "-hide_banner", "-i", src, "-af", af, "-ar", "44100", "-ac", "2", "-c:a", "libvorbis", "-q:a", "3", out])
    if r.returncode: print(r.stderr[-800:]); sys.exit(1)
    print("music", name, os.path.getsize(out))
for name, rel in sfx.items():
    out = os.path.join(OUT, "sfx", name + ".ogg")
    r = run(["ffmpeg", "-y", "-hide_banner", "-i", os.path.join(S, rel), "-ac", "1", "-ar", "44100", "-c:a", "libvorbis", "-q:a", "4", out])
    if r.returncode: print(name, r.stderr[-500:]); sys.exit(1)
print("sfx", len(sfx))
