# One-off: loudness-normalizes the per-variant playlists into res/music/<biome>_<a|b|c>.ogg (sources in README).
import json, subprocess, os, sys
D = "/tmp/mus2/dl"
OUT = os.path.join(os.path.dirname(__file__), "..", "res", "music")
# name: (source, max seconds or 0)
NEW = {
    "forest_a": ("forest_a.flac", 0),      # Bamboo Blitz - Tsorthan Grove
    "forest_b": ("forest_b.ogg", 0),       # Junglexcessive - Tozan
    "forest_c": ("forest_t.mp3", 120),     # Tribal - Of Far Different Nature
    "ice_b": ("ice_b.mp3", 120),           # 8 bit lofi Ice Cave - TAD
    "ice_c": ("ice_c.wav", 0),             # A Night on the Ice - Umplix
    "crypt_b": ("crypt_b.wav", 0),         # Zelda-like Dungeon theme - genderfreak
    "crypt_c": ("crypt_c.ogg", 0),         # Haunting Chiptune Loop [Void Estate] - Zane Little
    "desert_b": ("desert_b.ogg", 0),       # Suez Crisis - Spring Spring
    "desert_c": ("desert_c.mp3", 0),       # Desert Loop - iamoneabe
    "swamp_a": ("swamp_a.ogg", 0),         # Alien Swamp - Spring Spring
    "swamp_b": ("swamp_st.ogg", 120),      # Sewer Tunnel II - Tozan
    "swamp_c": ("swamp_c.mp3", 0),         # Mysterious Sewer - smark
    "volcano_b": ("volcano_b.ogg", 0),     # Lava Area Theme - Wolfgang_
    "volcano_c": ("volcano_c.mp3", 120),   # Lava Cube - ThorneStarr
    "castle_b": ("castle_bt.mp3", 0),      # Medieval: Battle - RandomMind
    "castle_c": ("castle_bard.mp3", 0),    # [Chiptune] Medieval: The Bard's Tale - RandomMind
    "lab_b": ("lab_eg.ogg", 0),            # Experiment G - tricksntraps
    "lab_c": ("lab_c.ogg", 0),             # Space City - MintoDog
}
def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)
for name, (src, mx) in NEW.items():
    inp = os.path.join(D, src)
    pre = ["-t", str(mx)] if mx else []
    fade = f"afade=t=out:st={mx - 3}:d=3," if mx else ""
    r = run(["ffmpeg", "-hide_banner", "-y", *pre, "-i", inp, "-af", fade + "loudnorm=I=-15:TP=-1.5:LRA=11:print_format=json", "-f", "null", "-"])
    js = r.stderr[r.stderr.rindex("{"):r.stderr.rindex("}") + 1]
    m = json.loads(js)
    ln = (f"loudnorm=I=-15:TP=-1.5:LRA=11:measured_I={m['input_i']}:measured_TP={m['input_tp']}:measured_LRA={m['input_lra']}"
          f":measured_thresh={m['input_thresh']}:offset={m['target_offset']}:linear=true")
    out = os.path.join(OUT, name + ".ogg")
    r = run(["ffmpeg", "-hide_banner", "-y", *pre, "-i", inp, "-af", fade + ln + ",aresample=44100", "-ac", "2", "-c:a", "libvorbis", "-q:a", "1", out])
    if r.returncode: print(r.stderr[-800:]); sys.exit(1)
    print(f"{name:10s} {os.path.getsize(out)/1e6:5.2f} MB  in_I={m['input_i']}")
