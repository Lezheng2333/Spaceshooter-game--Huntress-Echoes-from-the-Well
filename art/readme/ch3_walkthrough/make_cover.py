#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Rebuild cover_strip.png (1A giant mirror / 1D skull ambush / 2F Mirror Bryssa)
from the current v1.3.2 QA shots. Run from repo root:
  python3 art/readme/ch3_walkthrough/make_cover.py
"""
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
SHOTS = os.path.join(ROOT, 'art', 'readme', 'v1.3.2_ch3', 'shots')
OUT = os.path.join(ROOT, 'art', 'readme', 'ch3_walkthrough', 'cover_strip.png')
F_BOLD = '/System/Library/Fonts/Hiragino Sans GB.ttc'
def font(size):
    return ImageFont.truetype(F_BOLD, size, index=2)

W, H = 2320, 790
PANEL_W, PANEL_H = 740, 555
XS = [24, 788, 1552]
Y = 58
ITEMS = [
    ('room_1A_mirror_eyes.png', '1A · 门槛 · 巨镜'),
    ('room_1D_skulls.png',      '1D · 镜骷髅伏击'),
    ('boss_phaseI.png',         '2F · 镜之布莱萨'),
]

im = Image.new('RGB', (W, H), (8, 14, 24))
d = ImageDraw.Draw(im)
# subtle vertical gradient + faint grid, matching the walkthrough maps
for y in range(H):
    t = y / (H - 1)
    c = (int(8 + 6 * t), int(14 + 14 * t), int(24 + 22 * t))
    d.line([(0, y), (W, y)], fill=c)
for x in range(0, W, 40):
    d.line([(x, 0), (x, H)], fill=(18, 32, 46), width=1)
for y in range(0, H, 40):
    d.line([(0, y), (W, y)], fill=(18, 32, 46), width=1)

f = font(30)
for i, (name, label) in enumerate(ITEMS):
    x = XS[i]
    src = Image.open(os.path.join(SHOTS, name)).convert('RGB')
    panel = src.resize((PANEL_W, PANEL_H), Image.LANCZOS)
    im.paste(panel, (x, Y))
    d.rectangle([x - 1, Y - 1, x + PANEL_W, Y + PANEL_H], outline=(118, 96, 66), width=2)
    d.text((x + 6, 22), label, font=f, fill=(232, 208, 154))

im.save(OUT, optimize=True)
print('saved', OUT, im.size)
