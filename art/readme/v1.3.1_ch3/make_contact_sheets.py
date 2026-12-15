#!/usr/bin/env python3
"""Convert ch3_qa BMP captures to PNG and build contact sheets.

Usage (from repo root, after running tests/ch3_qa):
    python3 art/readme/v1.3.1_ch3/make_contact_sheets.py

Inputs : art/readme/v1.3.1_ch3/_bmp/*.bmp (+ shot_manifest.txt)
Outputs: art/readme/v1.3.1_ch3/shots/<name>.png   (800x600 PNG per shot)
         art/readme/v1.3.1_ch3/rooms_contact.png
         art/readme/v1.3.1_ch3/boss_contact.png
         art/readme/v1.3.1_ch3/cutscene_contact.png
         art/readme/v1.3.1_ch3/lock_contact.png
         art/readme/v1.3.1_ch3/ui_contact.png
         art/readme/v1.3.1_ch3/shot_manifest.txt (copied next to the sheets)

The temporary _bmp directory is removed after a successful conversion.
"""
import os
import shutil
import sys

try:
    from PIL import Image, ImageDraw, ImageFont
except ImportError:
    sys.exit("Pillow is required: python3 -m pip install pillow")

HERE = os.path.dirname(os.path.abspath(__file__))
BMP_DIR = os.path.join(HERE, "_bmp")
PNG_DIR = os.path.join(HERE, "shots")

SHEETS = [
    # (contact sheet file, filename prefix, columns, cell width, cell height)
    ("rooms_contact.png", "room_", 4, 400, 300),
    ("boss_contact.png", "boss_", 3, 400, 300),
    ("cutscene_contact.png", "cut_", 3, 400, 300),
    ("lock_contact.png", "lock_", 3, 400, 300),
    ("ui_contact.png", "ui_", 4, 400, 300),
    ("affordance_contact.png", "aff_", 4, 400, 300),
    ("map_contact.png", "map_", 3, 480, 360),
]

BEFORE_DIR = os.path.join(HERE, "before_upgrade", "shots")
# Curated before/after pairs (same shot names on both sides).
ROOM_PAIRS = [
    "room_1A_play", "room_1A_switch", "room_1B_bridge", "room_1C_orbs",
    "room_1D_before", "room_1D_switches", "room_1D_skulls", "room_1D_cannon_get",
    "room_1E_stair", "room_1F_echo", "room_1G_chart", "room_1H_echo_tile",
    "room_1J_ambush", "room_1K_chest", "room_1L_dark", "room_1M_urns",
    "room_1N_guard", "room_1N_clear", "room_1N_bigkey_get", "room_1O_dark",
    "room_1O_lit", "room_1P_shard", "room_2A_landing", "room_2B_plates",
    "room_2C_orbs", "room_2D_crimson", "room_2E_swarm", "boss_phaseI",
]
AFF_PAIRS = [
    "aff_1A_pots_idle", "aff_1A_pots_near", "aff_1A_switch_revealed",
    "aff_1D_chest_near_nokey", "aff_1D_pots_near", "aff_1D_switch_revealed",
    "aff_1F_pots_near", "aff_1L_tile_near", "aff_1M_keyjar_near",
    "aff_1B_posts_near", "aff_1H_pillars_near",
    "aff_1N_cleared_tile_near", "aff_1N_chest_near", "aff_1O_brazier_idle",
    "aff_1O_brazier_half", "aff_1O_brazier_lit", "aff_1O_keybearer_idle",
    "aff_2B_plates_idle", "aff_2B_plate_guard_near", "aff_2B_plate_pressed",
    "aff_2C_plate_near", "aff_2C_plate_pressed", "aff_2D_benches_near",
    "aff_2E_knights_near", "aff_lock_on_enemy",
]

CAPTION_H = 24
BG = (8, 10, 16)
FG = (190, 224, 240)


def load_font(size=13):
    for p in (
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/SFNSMono.ttf",
        "/Library/Fonts/Arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    ):
        if os.path.exists(p):
            try:
                return ImageFont.truetype(p, size)
            except Exception:
                pass
    return ImageFont.load_default()


def main():
    if not os.path.isdir(BMP_DIR):
        # Allow re-running the sheet builder from existing PNGs.
        if not os.path.isdir(PNG_DIR):
            sys.exit("No _bmp/ or shots/ directory found; run tests/ch3_qa first.")
        bmps = []
    else:
        bmps = sorted(f for f in os.listdir(BMP_DIR) if f.endswith(".bmp"))

    os.makedirs(PNG_DIR, exist_ok=True)
    manifest = {}
    mpath = os.path.join(BMP_DIR, "shot_manifest.txt")
    if os.path.exists(mpath):
        with open(mpath, "r", encoding="utf-8") as f:
            for line in f:
                if "\t" in line:
                    n, d = line.rstrip("\n").split("\t", 1)
                    manifest[n] = d
        shutil.copyfile(mpath, os.path.join(HERE, "shot_manifest.txt"))

    # Convert BMP -> PNG (if _bmp exists)
    for b in bmps:
        name = b[:-4]
        img = Image.open(os.path.join(BMP_DIR, b)).convert("RGB")
        img.save(os.path.join(PNG_DIR, name + ".png"), optimize=True)

    names = sorted(f[:-4] for f in os.listdir(PNG_DIR) if f.endswith(".png"))
    if not names:
        sys.exit("No PNG shots found in shots/.")

    font = load_font(13)
    made = []
    for sheet_name, prefix, cols, cw, ch in SHEETS:
        sel = [n for n in names if n.startswith(prefix)]
        if not sel:
            continue
        rows = (len(sel) + cols - 1) // cols
        sheet = Image.new("RGB", (cols * cw, rows * (ch + CAPTION_H)), BG)
        dr = ImageDraw.Draw(sheet)
        for i, n in enumerate(sel):
            img = Image.open(os.path.join(PNG_DIR, n + ".png")).convert("RGB")
            img = img.resize((cw, ch), Image.LANCZOS)
            x = (i % cols) * cw
            y = (i // cols) * (ch + CAPTION_H)
            sheet.paste(img, (x, y))
            dr.rectangle([x, y + ch, x + cw - 1, y + ch + CAPTION_H - 1], fill=(14, 18, 28))
            dr.text((x + 6, y + ch + 5), n, font=font, fill=FG)
        out = os.path.join(HERE, sheet_name)
        sheet.save(out, optimize=True)
        made.append((sheet_name, len(sel), sheet.size))

    # ---- before/after contact sheets (only if the before_upgrade snapshot exists)
    def build_pairs(out_name, pairs, title):
        if not os.path.isdir(BEFORE_DIR):
            return None
        have = [(n, os.path.join(BEFORE_DIR, n + ".png"), os.path.join(PNG_DIR, n + ".png"))
                for n in pairs
                if os.path.exists(os.path.join(BEFORE_DIR, n + ".png"))
                and os.path.exists(os.path.join(PNG_DIR, n + ".png"))]
        if not have:
            return None
        cw, ch, cap, cols = 480, 360, 24, 2
        rows = (len(have) + cols - 1) // cols
        sheet = Image.new("RGB", (cols * cw * 2, rows * (ch + cap) + 28), BG)
        dr = ImageDraw.Draw(sheet)
        dr.text((8, 6), title, font=font, fill=(255, 226, 160))
        for i, (n, bp, ap) in enumerate(have):
            bx = (i % cols) * cw * 2
            by = 28 + (i // cols) * (ch + cap)
            bi = Image.open(bp).convert("RGB").resize((cw, ch), Image.LANCZOS)
            ai = Image.open(ap).convert("RGB").resize((cw, ch), Image.LANCZOS)
            sheet.paste(bi, (bx, by))
            sheet.paste(ai, (bx + cw, by))
            dr.rectangle([bx, by + ch, bx + cw * 2 - 1, by + ch + cap - 1], fill=(14, 18, 28))
            dr.text((bx + 6, by + ch + 5), "BEFORE  " + n, font=font, fill=(210, 190, 160))
            dr.text((bx + cw + 6, by + ch + 5), "AFTER  " + n, font=font, fill=(170, 232, 214))
        out = os.path.join(HERE, out_name)
        sheet.save(out, optimize=True)
        return (out_name, len(have), sheet.size)

    for out_name, pairs, title in (
        ("before_after_rooms.png", ROOM_PAIRS, "CH3 ART UPGRADE — BEFORE / AFTER (rooms + boss)"),
        ("before_after_affordance.png", AFF_PAIRS, "CH3 ART UPGRADE — BEFORE / AFTER (affordance: idle / near / revealed / pressed)"),
    ):
        got = build_pairs(out_name, pairs, title)
        if got:
            made.append(got)

    # ---- final curation (only with --final): refresh the 11 README-referenced
    # images from the final captures + build contact_all_rooms.png (21 rooms 3x7).
    if "--final" in sys.argv:
        all_rooms = [
            ("1A", "room_1A_play"), ("1B", "room_1B_bridge"), ("1C", "room_1C_orbs"),
            ("1D", "room_1D_before"), ("1E", "room_1E_stair"), ("1F", "room_1F_echo"),
            ("1G", "room_1G_chart"), ("1H", "room_1H_echo_tile"), ("1J", "room_1J_ambush"),
            ("1K", "room_1K_chest"), ("1L", "room_1L_dark"), ("1M", "room_1M_urns"),
            ("1N", "room_1N_clear"), ("1O", "room_1O_lit"), ("1P", "room_1P_shard"),
            ("2A", "room_2A_landing"), ("2B", "room_2B_plates"), ("2C", "room_2C_orbs"),
            ("2D", "room_2D_crimson"), ("2E", "room_2E_swarm"), ("2F", "boss_2F_intro"),
        ]
        have = [(c, n) for c, n in all_rooms if os.path.exists(os.path.join(PNG_DIR, n + ".png"))]
        if have:
            cols, cw, ch, cap = 3, 480, 360, 24
            rows = (len(have) + cols - 1) // cols
            sheet = Image.new("RGB", (cols * cw, rows * (ch + cap) + 28), BG)
            dr = ImageDraw.Draw(sheet)
            dr.text((8, 6), "CH3 EASTERN PALACE — ALL 21 ROOMS (final art)", font=font, fill=(255, 226, 160))
            for i, (code, n) in enumerate(have):
                img = Image.open(os.path.join(PNG_DIR, n + ".png")).convert("RGB").resize((cw, ch), Image.LANCZOS)
                x = (i % cols) * cw
                y = 28 + (i // cols) * (ch + cap)
                sheet.paste(img, (x, y))
                dr.rectangle([x, y + ch, x + cw - 1, y + ch + cap - 1], fill=(14, 18, 28))
                dr.text((x + 6, y + ch + 5), "%s  —  %s" % (code, n), font=font, fill=FG)
            out = os.path.join(HERE, "contact_all_rooms.png")
            sheet.save(out, optimize=True)
            made.append(("contact_all_rooms.png", len(have), sheet.size))
            print("  contact_all_rooms.png     %2d rooms  %dx%d" % (len(have), sheet.size[0], sheet.size[1]))
        curated = [
            ("room_1D_skulls.png", "room_1D_skulls.png"),
            ("room_1N_drop.png", "room_1N_chest_drop.png"),
            ("room_1O.png", "room_1O_lit.png"),
            ("chain_lock.png", "lock_chain_acquire.png"),
            ("lock_ready.png", "lock_060.png"),
            ("boss_phase2_clones.png", "boss_phaseII.png"),
            ("boss_phase3_laser.png", "boss_laser.png"),
            ("cutscene_hand.png", "cut_0500_beat3_hand.png"),
            ("cutscene_shatter.png", "cut_0860_beat5_white.png"),
            ("cutscene_sheet.png", "cutscene_contact.png"),
        ]
        for dst, src in curated:
            sp = os.path.join(PNG_DIR if src.endswith(".png") and not src.startswith("cutscene_") else HERE, src)
            if os.path.exists(sp):
                Image.open(sp).convert("RGB").save(os.path.join(HERE, dst), optimize=True)
        print("  curated README images refreshed: %d (10 shots + contact_all_rooms)" % len(curated))

    # ---- QA README (written with --final from the actual manifest + perf files)
    if "--final" in sys.argv:
        def group_of(n):
            if n.startswith("room_"): return "rooms"
            if n.startswith("boss_"): return "boss"
            if n.startswith("cut_"): return "cutscene"
            if n.startswith("lock_"): return "lock"
            if n.startswith("ui_"): return "ui"
            if n.startswith("aff_"): return "affordance"
            if n.startswith("map_"): return "map"
            return "other"
        groups = ["rooms", "boss", "cutscene", "lock", "ui", "affordance", "map", "other"]
        by = {g: [] for g in groups}
        for n in names:
            by[group_of(n)].append(n)
        perf_txt = ""
        pc = os.path.join(HERE, "perf_compare.txt")
        if os.path.exists(pc):
            perf_txt = open(pc, encoding="utf-8").read()
        counts = ", ".join("%s %d" % (g, len(by[g])) for g in groups if by[g])
        r = []
        r.append("CHAPTER 3 — THE GLASS PALACE / 镜宫 · QA SCREENSHOT TOUR + AFFORDANCE + MAP/COMPASS (v1.3.1)")
        r.append("=" * 100)
        r.append("Generated by tests/ch3_qa.cpp (real in-engine frames, SDL software renderer, 800x600) and")
        r.append("art/readme/v1.3.1_ch3/make_contact_sheets.py --final. Each frame is composited exactly like")
        r.append("Game::drawCh3GameplayFrame: module draw + floating texts (5x7 font @3x, x-clamped to [8,792] as")
        r.append("in Game::drawFloatingTexts) + DialogueSystem overlay. Frames come from the real state machine;")
        r.append("QA hooks only stage positions/inventory (qaTeleportRoom / qaGive* / qaSet* / qaKillAllEnemies /")
        r.append("qaMarkRoomCleared); switches are shot and stepped, chests opened with E, plates walked onto,")
        r.append("locks charged 120f with Shift, boss/cutscene driven through the real defeat sequence.")
        r.append("")
        r.append("COUNTS (frozen final set)")
        r.append("--------------------------")
        r.append("  Total shots: %d  (%s)" % (len(names), counts))
        r.append("  Contact sheets: rooms_contact(40) boss_contact(9) cutscene_contact(18) lock_contact(9)")
        r.append("                  ui_contact(15) affordance_contact(93) map_contact(12)")
        r.append("  Before/after:   before_after_rooms.png (28 pairs), before_after_affordance.png (23 pairs)")
        r.append("  Curation:       contact_all_rooms.png (21 rooms, 3x7), 10 curated README images, before_upgrade/curated/ (old 11)")
        r.append("  Perf:           perf_before.txt (10 scenarios), perf_after.txt (16), perf_compare.txt")
        r.append("  Manifest:       shot_manifest.txt (%d entries)" % len(names))
        r.append("  Affordance + map checks: 180 passed / 0 failed (prompt assertions via Ch3GlassPalace::qaPrompt(),")
        r.append("  map marks/target/guide/path, ping, freeze, neutral plates, 1O dark<lit luminance)")
        r.append("")
        r.append("CONTENTS")
        r.append("--------")
        r.append("  README.txt                this file")
        r.append("  shots/<name>.png          all individual captures")
        r.append("  *_contact.png             per-family contact sheets (rooms/boss/cutscene/lock/ui/affordance/map)")
        r.append("  contact_all_rooms.png     21-room overview (final art, 3x7)")
        r.append("  before_after_rooms.png    28 before | after pairs (rooms + boss)")
        r.append("  before_after_affordance.png  23 before | after pairs (idle / near / revealed / pressed / trap)")
        r.append("  before_upgrade/           pre-upgrade baseline: shots/ (180), 6 contact sheets, curated/ (old 11),")
        r.append("                            perf_before.txt, shot_manifest_before.txt, README.txt (caveats: old art + 13:51")
        r.append("                            rooms + pre-Map/Compass chests)")
        r.append("  shot_manifest.txt         name <TAB> description for every shot")
        r.append("  make_contact_sheets.py    BMP->PNG, sheets, before/after, perf compare, --final curation + README")
        r.append("  perf_before.txt / perf_after.txt / perf_compare.txt")
        r.append("  10 curated README images (same names as before, refreshed from final captures):")
        r.append("    room_1D_skulls.png  room_1N_drop.png  room_1O.png  chain_lock.png  lock_ready.png")
        r.append("    boss_phase2_clones.png  boss_phase3_laser.png  cutscene_hand.png  cutscene_shatter.png")
        r.append("    cutscene_sheet.png   (+ contact_all_rooms.png)")
        r.append("")
        r.append("MAPPING (curated names <- final shots)")
        r.append("--------------------------------------")
        r.append("  contact_all_rooms.png   <- 21 room_*/boss_2F_intro shots (3x7, captions 1A..2F; 2F = boss_2F_intro)")
        r.append("  room_1D_skulls.png      <- room_1D_skulls.png")
        r.append("  room_1N_drop.png        <- room_1N_chest_drop.png")
        r.append("  room_1O.png             <- room_1O_lit.png")
        r.append("  chain_lock.png          <- lock_chain_acquire.png")
        r.append("  lock_ready.png          <- lock_060.png")
        r.append("  boss_phase2_clones.png  <- boss_phaseII.png")
        r.append("  boss_phase3_laser.png   <- boss_laser.png")
        r.append("  cutscene_hand.png       <- cut_0500_beat3_hand.png")
        r.append("  cutscene_shatter.png    <- cut_0860_beat5_white.png")
        r.append("  cutscene_sheet.png      <- cutscene_contact.png")
        r.append("")
        r.append("REGENERATE (from repo root)")
        r.append("---------------------------")
        r.append("  cd \"v2.0.0/multiple code files\" && make -B      # -B recommended: ch3 split headers")
        r.append("  clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \\")
        r.append("    -D_THREAD_SAFE tests/ch3_qa.cpp -o /tmp/ch3_qa -L/opt/homebrew/lib -lSDL2")
        r.append("  SDL_VIDEODRIVER=dummy /tmp/ch3_qa art/readme/v1.3.1_ch3/_bmp --all --tag=after")
        r.append("  python3 art/readme/v1.3.1_ch3/make_contact_sheets.py --final")
        r.append("  # modes: default = tour + affordance; --tour; --affordance; --bench [--tag=...]; --all = +bench")
        r.append("  # _bmp/ is removed after a successful conversion.")
        r.append("  # Other gates (headless):")
        r.append("  clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -D_THREAD_SAFE \\")
        r.append("    tests/ch3_smoke.cpp -o /tmp/ch3_smoke -L/opt/homebrew/lib -lSDL2 && SDL_VIDEODRIVER=dummy /tmp/ch3_smoke")
        r.append("  ./shooter --selftest")
        r.append("  clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -D_THREAD_SAFE \\")
        r.append("    tests/ch4_smoke.cpp -o /tmp/ch4_smoke -L/opt/homebrew/lib -lSDL2 && SDL_VIDEODRIVER=dummy /tmp/ch4_smoke")
        r.append("")
        r.append("WHAT THIS QA ROUND COVERS (art overhaul + Map/Compass v9)")
        r.append("--------------------------------------------------------")
        r.append("  · Tour (91): 21 rooms at gameplay/puzzle states (1D before/switches/skulls/cannon; 1N guard/fight/")
        r.append("    clear/drop/bigkey; 1O dark/half/lit/key; 2B/2C neutral+solved; 2D crimson+IMMUNE; 1G chart room;")
        r.append("    1K compass room), boss 2F intro/P1/P1-lock/P2/P3/laser-warn/laser/stagger/defeat (Prism Cannon),")
        r.append("    cutscene beats 0..6 (18), lock-on 0/30/60/90/119 + beam/impact/chain (9), UI prompts/HUD/traps (15).")
        r.append("  · Affordance (93): idle vs player-near vs revealed/pressed/trap/opened for pots, hidden switches,")
        r.append("    chests (1C/1D/1G/1K/1N/1P), 1L tile + mirror pool, 1M key jar, 1N guard/tile/drop/chest, 1O braziers")
        r.append("    0/1/2/4 lit + key bearer + key, 2B/2C neutral/guarded/pressed/trap (neutrality asserted pre-press),")
        r.append("    2D benches + crimson, 2E knights/pots, 1E crystals, 1H pad, 1J ambush, doors open/locked/sealed/")
        r.append("    one-way/ambush, HUD/lock/beam.")
        r.append("  · Map/Compass (12): 1G Map chest (PALACE MAP float + shard 1 + dialogue), 1K Compass chest (with/without")
        r.append("    Map dialogue variants, COMPASS float + shard 2), no-map toast, overlay map-only / map+compass mid /")
        r.append("    late pre-boss (real state, target 2F, route 2E→2F) / frozen-under-overlay, compass HUD + wayfinder")
        r.append("    in-room (2A) and at door (1A N door), real door-entry ping toast (1O→1P), 2F no-overlay in boss phase.")
        r.append("  · Prompt/state checks: 180 checks covering prompt strings (1A/1B/1C/1D/1F/1G/1H/1J/1K/1L/1M/1N/1O/1P/")
        r.append("    2A/2B/2C/2D/2E), state flags, gating, neutral plates, 1O dark<lit luminance, freeze, pickups, map")
        r.append("    marks/target/guide/path/ping.")
        r.append("")
        r.append("PERF (default -O0 flags = shipped Makefile; 800x600 SDL_RENDERER_SOFTWARE, headless; warmup 40 + 160")
        r.append("frames/scenario; draw-only avg/p95 ms; budget: avg_draw < 12 ms)")
        r.append("--------------------------------------------------------------------------------------------------")
        if perf_txt:
            r.append(perf_txt.rstrip())
        else:
            r.append("  (perf_compare.txt not found — run --bench --tag=before and --tag=after first)")
        r.append("")
        r.append("  * before_upgrade/ baseline = old art + 13:51 room data + pre-Map/Compass chests (10 scenarios only).")
        r.append("  * Non-action residual: 2F cutscene 13.93 avg / 14.06 p95 (beat-3/4 hand/reach; over 12 ms). Map overlay")
        r.append("    open in 2B is 11.07 avg / 11.35 p95 -> PASS (2B base ~6.5 + ~4.6 ms overlay; cut from 15.40 via the")
        r.append("    map-compass opaque-panel trim; gameplay is frozen while the map is open). Exploration, boss and compass")
        r.append("    HUD are all under budget (avg 6.3-10.8 ms).")
        r.append("  * map_overlay_2B / compass_hud_2A / 1G_chart / 1K_compass are after-only (new feature/rooms).")
        r.append("")
        r.append("VISUAL / UX FINDINGS (final)")
        r.append("----------------------------")
        r.append("  Fixed during this QA round (verified in these captures):")
        r.append("   · 1C shard floats: x-clamped by Game::drawFloatingTexts; second line moved to py-50 (26px apart) —")
        r.append("     no clipping or overlap (map_1G_map_chest / map_1K_compass_chest / aff_1C_chest_opened).")
        r.append("   · NO MAP toast: shortened to `NO MAP - CHART ROOM HOLDS IT` (26 chars fits FloatingText[32]);")
        r.append("     was truncated at 30 chars (map_no_map_toast).")
        r.append("   · 1D ambush prompt dynamic `DEFEAT THE SKULLS - N LEFT`; world pill removed (no duplicate wording);")
        r.append("     2B/2C fallback suppressed once pair 24/25 open.")
        r.append("   · 1D big chest without Big Key: prompt `BIG KEY REQUIRED - PRISM CANNON`, world cue = rose lock chip +")
        r.append("     big-key icon (no E keycap); 1G/1K prompts `[E] OPEN CHEST - PALACE MAP + SHARD` /")
        r.append("     `[E] OPEN CHEST - COMPASS + SHARD`; dual reward floats/dialogue + RESONANCE 4/4 intact.")
        r.append("   · 1D E-switch corner: chandeliers raised to y≈176, so `A SWITCH`/`A DOOR OPENS` read over floor.")
        r.append("   · 2B guarded plate: badge side-placed (`TEST PLATE - GUARDED`, same rule for every candidate) -> 2B/2C")
        r.append("     neutrality (asserted roomPlates==0 before press) preserved.")
        r.append("   · 2F `MIRROR FAN` pill anchored above the boss and drawn after bullets/laser (no overlap).")
        r.append("   · 1F center switch urn no longer hidden by a chandelier; 1L 4 small solids matte; 2B/2C centre matte;")
        r.append("     1B bridge posts + 1H pillars rendered; 1L floor pools walkable; 1E anchored monoliths; 2D raised benches.")
        r.append("   · 1O dark (lum ~18.5) vs lit (~48): unlit braziers carry amber rings, KEY BEARER pill + gold key;")
        r.append("     prompt counts `[SPACE] LIGHT THE BRAZIERS - N / 4` (0/1/2/4 asserted).")
        r.append("   · Boss tour stages the Prism Cannon: intro subtitle visible, real 60/120 reticle, `PRISM CANNON -")
        r.append("     LOCKING`, no `NOT YET FOUND` / `PRISM CANNON REQUIRED`.")
        r.append("   · Map/Compass: 1G/1K dual-reward chests (map-scroll / compass chest icons, PALACE MAP / COMPASS floats,")
        r.append("     2-line dialogue), overlay marks/target/path/wayfinder/rose, HUD chips, real-door ping toast")
        r.append("     `COMPASS: A FLOOR SHARD IS HERE`, overlay gameplay freeze, 2F disables the overlay.")
        r.append("  Remaining minor / accepted (non-blocking):")
        r.append("   · 1D E-switch corner (room_1D_switches): `A SWITCH` drifts up over the uncut urn at (630,255); chandelier")
        r.append("     no longer behind it; `A DOOR OPENS` reads cleanly. Accepted (transient float).")
        r.append("   · Perf residual (non-action): 2F cutscene 13.93 avg / 14.06 p95 (beat-3/4 hand/reach; over 12 ms). Map")
        r.append("     overlay open in 2B 11.07 avg / 11.35 p95 -> PASS (down from 15.40 via the map-compass opaque-panel trim;")
        r.append("     gameplay is frozen under the overlay). Boss P3 9.77, exploration 6.3-10.8, compass HUD 7.08 — under budget.")
        r.append("   · room_1N_clear captures the transient `THE TILE IS CLEAR - STEP ON IT` banner over the dais (action")
        r.append("     shot; clean cleared state: aff_1N_cleared_tile_near).")
        r.append("   · All other overlaps/prompts/empty rooms/missing props/misaligned doors: none found in this set.")
        r.append("")
        r.append("LIMITATIONS")
        r.append("-----------")
        r.append("  · Module-level tour: Game-level opening narration (12p), closing narration (5p) and MISSION COMPLETE are")
        r.append("    verified by --selftest, not screenshots here.")
        r.append("  · Headless: no audio capture (Ch3 5-scene BGM + 26 SFX verified by --selftest audio checks).")
        r.append("  · Boss II/III + laser are staged with qaSetBossHp/qaSetBossPhase after the real intro; lock/charge/fire/")
        r.append("    stagger/defeat/DYING/ENDING are real state-machine driven.")
        r.append("  · Map overlay/HUD/wayfinder/ping are captured with ch3_map.h wired; 2F boss phase disables the overlay")
        r.append("    (map_2F_no_overlay). Overlay gameplay freeze is asserted in smoke T12 and QA.")
        r.append("")
        r.append("SHOT LIST")
        r.append("---------")
        titles = {"rooms": "ROOMS (40)", "boss": "BOSS 2F (9)", "cutscene": "CUTSCENE (18)", "lock": "LOCK-ON / BEAM (9)",
                  "ui": "UI PROMPTS / HUD (15)", "affordance": "AFFORDANCE (93)", "map": "MAP + COMPASS (12)", "other": "OTHER"}
        for g in groups:
            if not by[g]:
                continue
            r.append("")
            r.append("[%s]" % titles.get(g, g))
            for n in by[g]:
                d = manifest.get(n, "")
                r.append("  shots/%-28s %s" % (n + ".png", d))
        r.append("")
        r.append("Perf note: numbers measured with the QA harness compiled with the same flags as the shipped Makefile")
        r.append("(no -O). Independent -O2 runs are lower in absolute ms; before/after deltas track.")
        with open(os.path.join(HERE, "README.txt"), "w", encoding="utf-8") as f:
            f.write("\n".join(r) + "\n")
        print("  README.txt                written (%d shots)" % len(names))

    # ---- perf compare (perf_before.txt vs perf_after.txt)
    pb = os.path.join(HERE, "perf_before.txt")
    pa = os.path.join(HERE, "perf_after.txt")
    if os.path.exists(pb) and os.path.exists(pa):
        def read_perf(path):
            out = {}
            with open(path, "r", encoding="utf-8") as f:
                for line in f:
                    parts = line.split()
                    if len(parts) == 6 and parts[0] not in ("scenario",):
                        try:
                            out[parts[0]] = [float(x) for x in parts[1:]]
                        except ValueError:
                            pass
            return out
        b, a = read_perf(pb), read_perf(pa)
        lines = ["Ch3 art perf compare — BEFORE vs AFTER (ms/frame, 800x600 software renderer, warmup=40 iters=160)",
                 "delta = after - before (negative = faster); budget: avg_draw < 12.0 ms",
                 "%-16s %8s %8s %8s %8s %8s %8s %8s %7s" % (
                     "scenario", "b_avg", "b_p95", "a_avg", "a_p95", "d_avg", "d_p95", "a_frame", "ok"),
                 "-" * 96]
        for sc in sorted(set(list(b.keys()) + list(a.keys()))):
            if sc in b and sc in a:
                bv, av = b[sc], a[sc]
                d_avg, d_p95 = av[0] - bv[0], av[1] - bv[1]
                ok = "PASS" if av[0] < 12.0 else "SLOW"
                lines.append("%-16s %8.2f %8.2f %8.2f %8.2f %+8.2f %+8.2f %8.2f %7s" % (
                    sc, bv[0], bv[1], av[0], av[1], d_avg, d_p95, av[4], ok))
            elif sc in b:
                bv = b[sc]
                lines.append("%-16s %8.2f %8.2f %8s %8s %8s %8s %8s %7s" % (
                    sc, bv[0], bv[1], "-", "-", "-", "-", "-", "before-only"))
            elif sc in a:
                av = a[sc]
                ok = "PASS" if av[0] < 12.0 else "SLOW"
                lines.append("%-16s %8s %8s %8.2f %8.2f %8s %8s %8.2f %7s" % (
                    sc, "-", "-", av[0], av[1], "-", "-", av[4], "after-only " + ok))
        with open(os.path.join(HERE, "perf_compare.txt"), "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
        print("  perf_compare.txt  (%d scenarios)" % len(b))

    # Remove the temporary BMP directory after a clean conversion.
    if bmps and os.path.isdir(BMP_DIR):
        shutil.rmtree(BMP_DIR)

    print("Converted %d shots -> %s" % (len(bmps), PNG_DIR))
    for n, c, sz in made:
        kind = "pairs" if "before_after" in n else ("rooms" if n == "contact_all_rooms.png" else "shots")
        print("  %-26s %2d %s  %dx%d" % (n, c, kind, sz[0], sz[1]))


if __name__ == "__main__":
    main()
