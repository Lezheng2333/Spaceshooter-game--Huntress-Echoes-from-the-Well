#!/usr/bin/env python3
"""before_after_art.png — pre-Cold-Glass baseline vs final v1.3.2 art (same QA frames).
Usage: python3 make_before_after_art.py <baseline_bmp_dir> <final_png_dir> <out.png>
Baseline: pre-Cold-Glass capture set (12-17/12-26 01:30, 235 BMP; /tmp/ch3_baseline at release time; matches the old 12-17 QA frames except 13 cut_* <=1 LSB).
Final:    /tmp/huntress_2026-12-26_qa/final_png (2026-12-26 Cold Glass capture).
"""
import os, sys
from PIL import Image, ImageDraw, ImageFont

PAIRS = [
    ("room_1A_mirror_near", "1A THE THRESHOLD — mirror near (reflection + Shift cue)"),
    ("room_1A_mirror_done", "1A — mirror cracked, conduit lit, N door open"),
    ("room_1B_crystal_one_full", "1B THE GLASS BRIDGE — left Crystal-20 full (20/20)"),
    ("room_1B_core_split", "1B — Crystal-8 split into 8 pyramids (bridge opens)"),
    ("room_1D_skulls", "1D — Mirror Eyegore skull ambush"),
    ("room_1O_lit", "1O — lit hall (key bearer)"),
    ("room_2B_plates", "2B — floor-plate room"),
    ("room_2C_orbs", "2C — orb room"),
    ("room_2E_swarm", "2E — swarm room"),
    ("boss_phaseII", "2F — Mirror Bryssa, phase II ECHO clones"),
    ("cut_0760_beat4_reach", "2F cutscene — the white line, hands meet"),
    ("map_overlay_map_compass_late", "Palace map overlay — Map + Compass late"),
]
METRICS = [
    "rooms 1C–2F: lum 37.75→23.81 · warm 6.64→1.30% · edge 11.15→7.19 · hiEdge 15.20→9.18",
    "1A: lum 34.99→23.43 · edge 10.23→6.78      1B: lum 38.95→28.78 · edge 12.34→8.52",
    "boss: lum 43.28→29.00 · edge 12.89→7.76 · hiEdge 17.16→10.61    map: warm 5.29→0.93% · edge 11.66→8.99",
    "cutscene: warm 10.34→0.06% · gold 1.91→0.02% · edge 5.77→3.45 · hiEdge 7.15→3.78    in-room UI: warm 7.24→1.34% · edge 12.28→8.05",
]

def font(sz):
    for p in ("/System/Library/Fonts/Supplemental/Arial.ttf",
              "/System/Library/Fonts/Helvetica.ttc",
              "/Library/Fonts/Arial.ttf"):
        if os.path.exists(p):
            try:
                return ImageFont.truetype(p, sz)
            except Exception:
                pass
    return ImageFont.load_default()

def main():
    base_dir, final_dir, out = sys.argv[1], sys.argv[2], sys.argv[3]
    W = 1640
    M = 24
    IW, IH = 380, 285
    GAP = 10
    pairw = IW * 2 + GAP
    colgap = 24
    Y0 = 96
    rowh = 24 + IH + 28
    rows = (len(PAIRS) + 1) // 2
    footer_h = 20 + len(METRICS) * 22 + 14
    H = Y0 + rows * rowh + footer_h + 16
    im = Image.new("RGB", (W, H), (7, 10, 17))
    d = ImageDraw.Draw(im, "RGBA")
    f_title = font(26); f_sub = font(13); f_pair = font(15); f_tag = font(12); f_met = font(13); f_small = font(11)
    d.text((M, 20), "HUNTRESS: Echoes from the Well — v1.3.2 “Cold Glass, Quiet Signal” art refresh", fill=(236, 243, 250), font=f_title)
    d.text((M, 54), "before → after · same QA frames (800×600, downscaled) · LEFT: pre-Cold-Glass baseline (12-17 capture set, 2026-12-26 01:30)   RIGHT: final v1.3.2 (2026-12-26, 235 shots / 513 checks / 0 failed)", fill=(170, 196, 214), font=f_sub)
    for i, (name, label) in enumerate(PAIRS):
        col = i % 2; row = i // 2
        x = M + col * (pairw + colgap)
        y = Y0 + row * rowh
        d.text((x, y), f"{i+1:02d}  {label}", fill=(214, 230, 242), font=f_pair)
        d.text((x + pairw - 270, y + 3), name, fill=(120, 146, 164), font=f_small)
        b = Image.open(os.path.join(base_dir, name + ".bmp")).convert("RGB").resize((IW, IH), Image.LANCZOS)
        a = Image.open(os.path.join(final_dir, name + ".png")).convert("RGB").resize((IW, IH), Image.LANCZOS)
        iy = y + 24
        im.paste(b, (x, iy)); im.paste(a, (x + IW + GAP, iy))
        for tag, tx in (("BEFORE", x), ("AFTER", x + IW + GAP)):
            tw = d.textlength(tag, font=f_tag)
            d.rectangle([tx + 4, iy + 4, tx + 4 + tw + 14, iy + 22], fill=(4, 6, 10, 210))
            d.text((tx + 11, iy + 6), tag, fill=(246, 206, 140) if tag == "BEFORE" else (140, 240, 206), font=f_tag)
        d.rectangle([x, iy, x + pairw - 1, iy + IH - 1], outline=(46, 66, 82))
    fy = Y0 + rows * rowh + 4
    d.line([(M, fy), (W - M, fy)], fill=(40, 60, 76))
    d.text((M, fy + 8), "same-frame metrics, baseline → final (mean; /tmp/huntress_2026-12-26_qa/metrics_compare.txt):", fill=(150, 180, 200), font=f_small)
    for j, t in enumerate(METRICS):
        d.text((M, fy + 28 + j * 22), t, fill=(190, 210, 224), font=f_met)
    im.save(out)
    print("wrote", out, im.size)

if __name__ == "__main__":
    main()
