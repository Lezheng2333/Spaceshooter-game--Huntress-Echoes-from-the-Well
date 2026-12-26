#!/usr/bin/env python3
"""Rebuild the v1.3.2 final Chapter 3 QA PNG set + contact sheets.

Default use (rebuild the 9 contact sheets from the 235 final frames already in shots/):
    python3 make_contact_sheets.py

Full recapture (tests/ch3_qa.cpp writes 235 BMPs + shot_manifest.txt):
    SDL_VIDEODRIVER=dummy /tmp/ch3_qa art/readme/v1.3.2_ch3/_bmp --all --tag=after
    python3 art/readme/v1.3.2_ch3/make_contact_sheets.py --final
    # == --bmp art/readme/v1.3.2_ch3/_bmp, then convert BMP -> PNG in shots/, rebuild sheets,
    #    carry shot_manifest.txt (with the v1.3.2 header) and remove the repo-local _bmp/.
    # If the QA run wrote BMPs elsewhere:
    python3 art/readme/v1.3.2_ch3/make_contact_sheets.py --bmp /tmp/ch3_qa_out --final

Options:
    --bmp DIR     convert DIR/*.bmp -> shots/<name>.png first (repo-local _bmp is removed after success)
    --shots DIR   PNG input dir (default: <this dir>/shots)
    --out DIR     output dir for the 9 sheets (default: this directory)
    --final       compatibility flag: if <this dir>/_bmp exists, convert it; always rebuild all 9 sheets
    --keep-bmp    keep the source BMP directory after conversion

Sheets written (same layout / ordering / fonts as the 2026-12-26 final capture, originally
/tmp/qa_sheet.py; only paths are made repo-relative; regenerating is byte-identical):
    rooms_contact.png        room_* except room_1A_* / room_1B_*   (4 cols x 400x300)
    scene_1a1b_contact.png   room_1A_* + room_1B_*                (3 cols x 480x360)
    boss_contact.png         boss_*                               (3 cols x 400x300)
    cutscene_contact.png     cut_*                                (3 cols x 400x300)
    lock_contact.png         lock_*                               (3 cols x 400x300)
    ui_contact.png           ui_*                                 (4 cols x 400x300)
    affordance_contact.png   aff_*                                (4 cols x 400x300)
    map_contact.png          map_*                                (3 cols x 480x360)
    contact_all_rooms.png    21-room overview (3 cols x 480x360, one frame per room)

This script does NOT recreate curated copies / before_after_art.png / perf tables — those are
checked-in release assets. Requires Pillow.
"""
import argparse
import os
import shutil
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))

MANIFEST_HEADER = [
    "# v1.3.2 FINAL — Cold Glass UI/art round — captured 2026-12-26 — 235 shots / 513 checks / 0 failed",
    "# 800x600 in-engine frames (tests/ch3_qa.cpp --all, -O1); name matches shots/<name>.png",
    "# columns: <shot name>TAB<functional description>. Colour words follow the Cold Glass semantic palette",
    "#   (amber/gold = interactive or ready, steel/cyan = structure, emerald = solved energy, crimson = danger, violet = mirror/echo).",
    "# contact sheets: python3 make_contact_sheets.py   |   see README.txt for the full inventory and provenance",
]

SHEETS = [
    ("rooms_contact.png", lambda n: n.startswith("room_") and not (n.startswith("room_1A_") or n.startswith("room_1B_")), 4, 400, 300),
    ("scene_1a1b_contact.png", lambda n: n.startswith("room_1A_") or n.startswith("room_1B_"), 3, 480, 360),
    ("boss_contact.png", lambda n: n.startswith("boss_"), 3, 400, 300),
    ("cutscene_contact.png", lambda n: n.startswith("cut_"), 3, 400, 300),
    ("lock_contact.png", lambda n: n.startswith("lock_"), 3, 400, 300),
    ("ui_contact.png", lambda n: n.startswith("ui_"), 4, 400, 300),
    ("affordance_contact.png", lambda n: n.startswith("aff_"), 4, 400, 300),
    ("map_contact.png", lambda n: n.startswith("map_"), 3, 480, 360),
]
ALL_ROOMS = [
    ("1A", "room_1A_mirror_near"), ("1B", "room_1B_core_split"), ("1C", "room_1C_orbs"),
    ("1D", "room_1D_before"), ("1E", "room_1E_stair"), ("1F", "room_1F_echo"),
    ("1G", "room_1G_chart"), ("1H", "room_1H_echo_tile"), ("1J", "room_1J_ambush"),
    ("1K", "room_1K_chest"), ("1L", "room_1L_dark"), ("1M", "room_1M_urns"),
    ("1N", "room_1N_clear"), ("1O", "room_1O_lit"), ("1P", "room_1P_shard"),
    ("2A", "room_2A_landing"), ("2B", "room_2B_plates"), ("2C", "room_2C_orbs"),
    ("2D", "room_2D_crimson"), ("2E", "room_2E_swarm"), ("2F", "boss_2F_intro"),
]


def font(sz=13):
    for p in ("/System/Library/Fonts/Supplemental/Arial.ttf", "/System/Library/Fonts/SFNSMono.ttf",
              "/Library/Fonts/Arial.ttf"):
        if os.path.exists(p):
            try:
                return ImageFont.truetype(p, sz)
            except Exception:
                pass
    return ImageFont.load_default()


def convert_bmp(bmp_dir, shot_dir, out_dir, keep=False):
    """BMP -> PNG in shot_dir; carry QA's shot_manifest.txt to out_dir with the release header."""
    files = sorted(f for f in os.listdir(bmp_dir) if f.endswith(".bmp"))
    if not files:
        sys.exit("no .bmp files in " + bmp_dir)
    os.makedirs(shot_dir, exist_ok=True)
    for f in files:
        n = f[:-4]
        Image.open(os.path.join(bmp_dir, f)).convert("RGB").save(os.path.join(shot_dir, n + ".png"))
    print("converted", len(files), "BMP -> PNG in", shot_dir)
    mp = os.path.join(bmp_dir, "shot_manifest.txt")
    if os.path.exists(mp):
        body = [l.rstrip("\n") for l in open(mp) if l.strip()]
        with open(os.path.join(out_dir, "shot_manifest.txt"), "w") as f:
            f.write("\n".join(MANIFEST_HEADER + body) + "\n")
        print("shot_manifest.txt:", len(body), "entries (+5-line v1.3.2 header)")
    if not keep and os.path.abspath(bmp_dir) == os.path.join(HERE, "_bmp"):
        shutil.rmtree(bmp_dir)
        print("removed repo-local _bmp/")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bmp", default=None, help="BMP input dir from tests/ch3_qa.cpp (convert before sheets)")
    ap.add_argument("--shots", default=os.path.join(HERE, "shots"), help="PNG dir (default: shots/)")
    ap.add_argument("--out", default=HERE, help="output dir (default: this directory)")
    ap.add_argument("--final", action="store_true", help="compat: convert _bmp/ if present; rebuild all sheets")
    ap.add_argument("--keep-bmp", action="store_true", help="keep the BMP dir after conversion")
    args = ap.parse_args()
    out = args.out
    os.makedirs(out, exist_ok=True)
    bmp = args.bmp
    if bmp is None and args.final and os.path.isdir(os.path.join(HERE, "_bmp")):
        bmp = os.path.join(HERE, "_bmp")
    if bmp:
        convert_bmp(bmp, args.shots, out, args.keep_bmp)

    names = sorted(f[:-4] for f in os.listdir(args.shots) if f.endswith(".png"))
    print("frames:", len(names), "in", args.shots)
    if len(names) != 235:
        print("WARNING: expected 235 shots, found", len(names), file=sys.stderr)
    missing = [n for _, n in ALL_ROOMS if n not in names]
    if missing:
        print("WARNING: all-rooms sources missing:", missing, file=sys.stderr)

    F = font(13)

    def sheet(path, items, cols, cw, ch, label=True):
        rows = (len(items) + cols - 1) // cols
        cap = 22 if label else 0
        im = Image.new("RGB", (cols * cw, rows * (ch + cap)), (8, 10, 16))
        d = ImageDraw.Draw(im)
        for i, (name, img) in enumerate(items):
            x = (i % cols) * cw
            y = (i // cols) * (ch + cap)
            im.paste(img.resize((cw, ch), Image.LANCZOS), (x, y))
            if label:
                d.text((x + 5, y + ch + 4), name, fill=(190, 224, 240), font=F)
        im.save(path)
        print("sheet", os.path.basename(path), len(items))

    for fn, sel, cols, cw, ch in SHEETS:
        sel_names = [n for n in names if sel(n)]
        items = [(n, Image.open(os.path.join(args.shots, n + ".png")).convert("RGB")) for n in sel_names]
        if items:
            sheet(os.path.join(out, fn), items, cols, cw, ch)
    items = []
    for code, n in ALL_ROOMS:
        if n in names:
            items.append((code + "  " + n, Image.open(os.path.join(args.shots, n + ".png")).convert("RGB")))
    if items:
        sheet(os.path.join(out, "contact_all_rooms.png"), items, 3, 480, 360, True)


if __name__ == "__main__":
    main()
