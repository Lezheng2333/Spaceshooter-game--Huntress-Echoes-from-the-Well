#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generate the 1F / 2F overview maps used in docs/第三章镜宫流程_大白话.docx.
Run from repo root: python3 art/readme/ch3_walkthrough/make_maps.py
"""
import os, math
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
OUT = os.path.join(ROOT, 'art', 'readme', 'ch3_walkthrough')
os.makedirs(OUT, exist_ok=True)

F_REG = '/System/Library/Fonts/Hiragino Sans GB.ttc'
F_BOLD = '/System/Library/Fonts/Hiragino Sans GB.ttc'
def font(size, bold=False):
    return ImageFont.truetype(F_BOLD if bold else F_REG, size, index=2 if bold else 0)

# ---------------- palette ----------------
BG0 = (8, 15, 26)
BG1 = (13, 27, 42)
GRID = (20, 36, 52)
PANEL = (13, 27, 42)
CARD = (20, 38, 56)
TEXT = (236, 247, 252)
MUTED = (150, 175, 192)
DIM = (105, 132, 150)
GOLD = (255, 210, 105)
AMBER = (255, 178, 88)
TEAL = (92, 226, 195)
CYAN = (124, 214, 255)
ROSE = (255, 124, 158)
PURPLE = (196, 140, 255)
RED = (255, 92, 128)
GREEN = (126, 236, 168)

def make_bg(w, h):
    im = Image.new('RGB', (w, h), BG0)
    d = ImageDraw.Draw(im)
    for y in range(h):
        t = y / max(1, h - 1)
        c = tuple(int(BG0[i] + (BG1[i] - BG0[i]) * t) for i in range(3))
        d.line([(0, y), (w, y)], fill=c)
    for x in range(0, w, 40):
        d.line([(x, 0), (x, h)], fill=GRID, width=1)
    for y in range(0, h, 40):
        d.line([(0, y), (w, y)], fill=GRID, width=1)
    return im

def rr(d, box, r, fill=None, outline=None, width=2):
    d.rounded_rectangle(box, radius=r, fill=fill, outline=outline, width=width)

def tw(d, s, f):
    b = d.textbbox((0, 0), s, font=f)
    return b[2] - b[0], b[3] - b[1]

def wrap_cn(d, s, f, maxw):
    lines, cur = [], ''
    for ch in s:
        if ch == '\n':
            lines.append(cur); cur = ''; continue
        test = cur + ch
        if tw(d, test, f)[0] > maxw and cur:
            lines.append(cur); cur = ch
        else:
            cur = test
    if cur: lines.append(cur)
    return lines

def draw_wrapped(d, x, y, s, f, fill, maxw, lh, maxlines=6):
    lines = wrap_cn(d, s, f, maxw)
    if len(lines) > maxlines:
        lines = lines[:maxlines]
        if len(lines[-1]) > 1: lines[-1] = lines[-1][:-1] + '…'
    for i, ln in enumerate(lines):
        d.text((x, y + i * lh), ln, font=f, fill=fill)
    return y + len(lines) * lh

def header(im, title, sub):
    d = ImageDraw.Draw(im)
    d.rectangle([70, 58, 80, 150], fill=GOLD)
    d.text((102, 46), title, font=font(60, True), fill=TEXT)
    d.text((104, 126), sub, font=font(30), fill=MUTED)
    d.line([(70, 172), (2130, 172)], fill=(54, 88, 112), width=2)
    return d

def footer(im, left, right):
    d = ImageDraw.Draw(im)
    y = im.height - 46
    d.line([(70, y - 12), (2130, y - 12)], fill=(42, 70, 92), width=1)
    d.text((70, y - 4), left, font=font(22), fill=DIM)
    w, _ = tw(d, right, font(22))
    d.text((2130 - w, y - 4), right, font=font(22), fill=DIM)

def pill(d, x, y, s, f, fg, bg, border=None, padx=12, pady=5, radius=10):
    tw_, th_ = tw(d, s, f)
    box = [x, y, x + tw_ + 2 * padx, y + th_ + 2 * pady]
    rr(d, box, radius, fill=bg, outline=border if border else fg, width=1)
    d.text((x + padx, y + pady - 1), s, font=f, fill=fg)
    return box[2]

def key_icon(d, cx, cy, col, big=False, s=1.0):
    r = (12 if big else 8) * s
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=col, width=max(2, int(3 * s)))
    d.line([(cx + r, cy), (cx + r + (24 if big else 16) * s, cy)], fill=col, width=max(2, int(3 * s)))
    d.line([(cx + r + (16 if big else 10) * s, cy), (cx + r + (16 if big else 10) * s, cy + (9 if big else 6) * s)], fill=col, width=max(2, int(3 * s)))
    if big:
        d.line([(cx + r + 23 * s, cy), (cx + r + 23 * s, cy + 9 * s)], fill=col, width=3)

def skull_icon(d, cx, cy, col, s=1.0):
    r = 9 * s
    d.ellipse([cx - r, cy - r, cx + r, cy + r * 0.75], fill=col)
    d.rectangle([cx - 5 * s, cy + r * 0.5, cx + 5 * s, cy + r * 1.25], fill=col)
    for ex in (-4 * s, 4 * s):
        d.ellipse([cx + ex - 2.4 * s, cy - 3 * s, cx + ex + 2.4 * s, cy + 1.6 * s], fill=BG0)
    d.line([(cx - 2 * s, cy + 9 * s), (cx - 2 * s, cy + 11 * s)], fill=BG0, width=2)
    d.line([(cx + 2 * s, cy + 9 * s), (cx + 2 * s, cy + 11 * s)], fill=BG0, width=2)

def oneway_icon(d, cx, cy, col, s=1.0):
    for k in range(2):
        x = cx - 7 * s + k * 9 * s
        d.line([(x, cy - 8 * s), (x + 7 * s, cy), (x, cy + 8 * s)], fill=col, width=max(2, int(3 * s)), joint='curve')

# ---------------- 1F data ----------------
ROOMS_1F = {
 '1A': dict(name='门槛', note=['起点｜中央巨镜', 'Shift 点亮北门'], kind='start'),
 '1B': dict(name='玻璃桥', note=['双水晶20充能', '水晶8→北门'], kind='normal'),
 '1C': dict(name='滚球回廊', note=['滚球；碎片0（可选）'], kind='optional'),
 '1D': dict(name='镜之大殿', note=['东/西罐下开关', '大宝箱=棱镜炮'], kind='key'),
 '1E': dict(name='棱镜阶梯', note=['枢纽：1F / 1G / 1L'], kind='normal'),
 '1F': dict(name='初响室', note=['中罐下开关（近路）'], kind='normal'),
 '1G': dict(name='星图室', note=['地图+碎片1 ★'], kind='key'),
 '1H': dict(name='回声大厅', note=['4 骨兵；回声砖可选'], kind='normal'),
 '1J': dict(name='寂室', note=['伏击清场 → 1K'], kind='clear'),
 '1K': dict(name='罗盘室', note=['罗盘+碎片2 ★'], kind='key'),
 '1L': dict(name='幽暗回廊', note=['踩东门旁地砖 → 1M'], kind='normal'),
 '1M': dict(name='瓮室', note=['小钥匙 #1｜右上罐'], kind='key'),
 '1N': dict(name='大钥匙库', note=['清场→踩砖→大钥匙'], kind='key'),
 '1O': dict(name='烛暗厅', note=['小钥匙 #2；火盆照明'], kind='key'),
 '1P': dict(name='光之宝库', note=['碎片3（可选）'], kind='optional'),
}
ORDER_1F = ['1A','1B','1C','1D','1E','1F','1G','1H','1J','1K','1L','1M','1N','1O','1P']
BOX = {
 '1K': (56,160,92,60), '1J': (56,230,92,60), '1H': (159,230,92,60),
 '1N': (159,300,92,60), '1O': (262,160,92,60), '1D': (262,230,92,60),
 '1C': (262,300,92,60), '1B': (262,370,92,60), '1A': (262,440,92,60),
 '1P': (365,160,92,60), '1E': (365,230,92,60), '1L': (365,300,92,60),
 '1M': (468,300,92,60), '1F': (468,160,92,60), '1G': (468,230,92,60),
}
ROUTES_1F = {
 1: (['1A','1B'], [(308,440),(308,430)]),
 2: (['1B','1C'], [(308,370),(308,360)]),
 3: (['1C','1D'], [(308,300),(308,290)]),
 4: (['1N','1C'], [(251,330),(262,330)]),
 5: (['1C','1L'], [(354,330),(365,330)]),
 6: (['1D','1O'], [(308,230),(308,220)]),
 7: (['1D','1H'], [(262,249),(251,249)]),
 8: (['1D','1H'], [(262,271),(251,271)]),
 9: (['1D','1E'], [(354,249),(365,249)]),
 10: (['1D','1E'], [(354,271),(365,271)]),
 11: (['1E','1F'], [(457,249),(462,249),(462,190),(468,190)]),
 12: (['1E','1G'], [(457,271),(468,271)]),
 13: (['1E','1L'], [(411,290),(411,300)]),
 14: (['1F','1G'], [(514,220),(514,230)]),
 15: (['1K','1H'], [(148,190),(153,190),(153,249),(159,249)]),
 16: (['1H','1J'], [(159,271),(148,271)]),
 17: (['1H','1N'], [(205,290),(205,300)]),
 18: (['1J','1K'], [(102,230),(102,220)]),
 20: (['1L','1M'], [(457,330),(468,330)]),
 21: (['1O','1P'], [(354,190),(365,190)]),
 22: (['1O','2A'], [(262,190),(244,190)]),
}
BADGE_1F = {
 1:(308,435), 2:(308,365), 3:(308,295), 4:(256,330), 5:(360,330), 6:(308,225),
 7:(256,249), 8:(256,271), 9:(360,249), 10:(360,271), 11:(462,205), 12:(462,271),
 13:(411,295), 14:(514,225), 15:(153,216), 16:(153,271), 17:(205,295), 18:(102,225),
 20:(462,330), 21:(360,190), 22:(253,190),
}
KIND = {
 1:'energy', 2:'energy', 3:'open', 4:'open', 5:'small', 6:'open', 7:'switch', 8:'switch',
 9:'switch', 10:'switch', 11:'open', 12:'open', 13:'open', 14:'switch', 15:'oneway',
 16:'ambush', 17:'big', 18:'clear', 20:'switch', 21:'open', 22:'exit',
}
DOOR_COL = {'open':TEAL, 'switch':AMBER, 'small':GOLD, 'big':(255,190,70), 'oneway':PURPLE,
            'ambush':ROSE, 'clear':ROSE, 'exit':GREEN, 'energy':GREEN}

ROOMS_2F = [
 ('2A','上层平台','4 罐；西南罐下开关 → 2B 门开', '2 虚镜灵（打不死）；门对 23 · 机关', 'switch'),
 ('2B','哨卫地板','南砖正确但被守卫；西/东/北是陷阱', '引开或打死守砖镜卫 → 踩南砖 400,430 → 2C', 'switch'),
 ('2C','上层回廊','左上砖正确；右下/上中陷阱；快速滚球', '踩左上砖 178,170 → 2D；无敌人', 'switch'),
 ('2D','绯红守望','2 镜骨兵 + 1 赤镜卫；赤镜卫只吃棱镜炮', '清场 → 2E（门对 26）；2 心罐', 'clear'),
 ('2E','最后之镜','6 波波 + 2 赤镜卫；清场 → 2F', '6 心罐；门对 27；进 2F 后南门封死', 'clear'),
 ('2F','镜之厅','Boss：镜之布莱萨（120 HP / 5 发棱镜炮）', '三阶段；进房封门；死亡只重打 Boss', 'boss'),
]
PAIR_2F = {
 '2A-2B': (23,'switch','2A 西南罐下开关'),
 '2B-2C': (24,'switch','2B 南侧正确砖（被守卫）'),
 '2C-2D': (25,'switch','2C 左上正确砖'),
 '2D-2E': (26,'clear','2D 清场（2 骨兵 + 1 赤镜卫）'),
 '2E-2F': (27,'clear','2E 清场（6 波波 + 2 赤镜卫）'),
}

# ============================================================
def draw_map_1f():
    W, H = 2200, 1660
    im = make_bg(W, H)
    d = header(im, '第三章 · 镜宫 — 一楼（1F LOWER PALACE）结构总览',
               '15 间房 · 推荐主线：1A 起点 → 1G 地图 → 1K 罗盘 → 1N 大钥匙 → 1D 棱镜炮 → 1O 小钥匙 → 2A 二楼')
    OX, OY, SC = 90, 225, 2.9
    def P(x, y):
        return (OX + (x - 56) * SC, OY + (y - 160) * SC)
    def box(rid):
        x, y, w, h = BOX[rid]
        return [OX + (x - 56) * SC, OY + (y - 160) * SC,
                OX + (x - 56 + w) * SC, OY + (y - 160 + h) * SC]

    map_l, map_t = OX - 22, OY - 14
    map_r, map_b = OX + (560 - 56) * SC + 22, OY + (500 - 160) * SC + 22
    rr(d, [map_l, map_t, map_r, map_b], 20, fill=(10, 21, 34), outline=(34, 58, 78), width=2)
    sx0, sy0 = P(166, 165); sx1, sy1 = P(166 + 78, 165 + 50)
    rr(d, [sx0, sy0, sx1, sy1], 16, fill=(16, 46, 44), outline=GREEN, width=3)
    d.text(((sx0 + sx1) / 2, sy0 + 12), 'TO 2F', font=font(42, True), fill=GREEN, anchor='ma')
    d.text(((sx0 + sx1) / 2, sy0 + 66), '1O 西门（小钥匙 22）', font=font(22), fill=(198, 244, 224), anchor='ma')
    d.text(((sx0 + sx1) / 2, sy0 + 96), '↑ 二楼唯一入口', font=font(22), fill=(198, 244, 224), anchor='ma')

    for pid, (rms, pts) in ROUTES_1F.items():
        kind = KIND[pid]
        col = DOOR_COL[kind]
        wds = 8 if kind != 'big' else 11
        p2 = [P(x, y) for x, y in pts]
        dashed = kind in ('switch',)
        if dashed:
            for i in range(len(p2) - 1):
                (x1, y1), (x2, y2) = p2[i], p2[i + 1]
                L = math.hypot(x2 - x1, y2 - y1)
                if L == 0: continue
                ux, uy = (x2 - x1) / L, (y2 - y1) / L
                t = 0
                while t < L:
                    e = min(L, t + 16)
                    d.line([(x1 + ux * t, y1 + uy * t), (x1 + ux * e, y1 + uy * e)], fill=col, width=wds)
                    t += 26
        else:
            d.line(p2, fill=(7, 14, 24), width=wds + 6, joint='curve')
            d.line(p2, fill=col, width=wds, joint='curve')
            if kind == 'big':
                d.line(p2, fill=(255, 226, 160), width=3, joint='curve')
        if kind in ('oneway', 'exit') or pid == 16:
            (x1, y1), (x2, y2) = p2[-2], p2[-1]
            L = math.hypot(x2 - x1, y2 - y1)
            if L > 0:
                ux, uy = (x2 - x1) / L, (y2 - y1) / L
                px_, py_ = -uy, ux
                tip = (x2 - ux * 6, y2 - uy * 6)
                base = (tip[0] - ux * 20, tip[1] - uy * 20)
                d.polygon([tip, (base[0] + px_ * 11, base[1] + py_ * 11), (base[0] - px_ * 11, base[1] - py_ * 11)], fill=col)

    for rid in ORDER_1F:
        meta = ROOMS_1F[rid]
        x0, y0, x1, y1 = box(rid)
        w_, h_ = x1 - x0, y1 - y0
        kind = meta['kind']
        if kind == 'start':
            oc, fc, bar = TEAL, (17, 47, 46), TEAL
        elif kind == 'key':
            oc, fc, bar = GOLD, (40, 35, 24), GOLD
        elif kind == 'optional':
            oc, fc, bar = (198, 164, 104), (31, 30, 28), (198, 164, 104)
        elif kind == 'clear':
            oc, fc, bar = ROSE, (44, 26, 36), ROSE
        else:
            oc, fc, bar = (88, 142, 176), CARD, (100, 168, 206)
        rr(d, [x0 + 5, y0 + 7, x1 + 5, y1 + 7], 16, fill=(4, 9, 16))
        rr(d, [x0, y0, x1, y1], 16, fill=fc, outline=oc, width=3)
        rr(d, [x0 + 3, y0 + 3, x1 - 3, y0 + 14], 6, fill=bar)
        d.text((x0 + 16, y0 + 18), rid, font=font(54, True), fill=TEXT)
        code_w = tw(d, rid, font(54, True))[0]
        d.text((x0 + 22 + code_w + 8, y0 + 26), meta['name'], font=font(34, True), fill=(226, 240, 248))
        note_lines = meta['note']
        nf = font(22, True if kind in ('key','start','clear') else False)
        ncol = GOLD if kind in ('key', 'start') else (ROSE if kind == 'clear' else (220, 206, 174) if kind == 'optional' else (184, 207, 222))
        for i, ln in enumerate(note_lines[:2]):
            d.text((x0 + 18, y0 + 94 + i * 28), ln, font=nf, fill=ncol)
        d.line([(x1 - 20, y1 - 14), (x1 - 12, y1 - 14), (x1 - 12, y1 - 22)], fill=oc, width=2)

    bf = font(22, True)
    for pid, (bx, by) in BADGE_1F.items():
        cx, cy = P(bx, by)
        kind = KIND[pid]
        col = DOOR_COL[kind]
        r = 20
        d.ellipse([cx - r - 3, cy - r - 3, cx + r + 3, cy + r + 3], fill=(6, 12, 21))
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(12, 24, 38), outline=col, width=4)
        s = str(pid)
        sw, sh = tw(d, s, bf)
        d.text((cx - sw / 2, cy - sh / 2 - 2), s, font=bf, fill=TEXT)

    SX0, SX1 = 1600, 2135
    def panel(y, title, h):
        rr(d, [SX0, y, SX1, y + h], 16, fill=PANEL, outline=(38, 64, 86), width=2)
        d.rectangle([SX0 + 18, y + 20, SX0 + 24, y + 48], fill=GOLD)
        d.text((SX0 + 36, y + 16), title, font=font(30, True), fill=TEXT)
        return y + 64

    y = panel(225, '图例｜门与线路', 432)
    leg = [
      ('open', '常开（直接通过）'),
      ('switch', '机关门（打碎罐/踩砖后开）'),
      ('energy', '能量门（巨镜/水晶点亮）'),
      ('small', '小钥匙门（消耗 1 把）'),
      ('big', '大钥匙门（不消耗）'),
      ('oneway', '单向镜缝（箭头方向可走）'),
      ('ambush', '伏击门（清场后解除）'),
      ('exit', '进 2F 门（小钥匙）'),
    ]
    for k, label in leg:
        col = DOOR_COL[k]
        lx = SX0 + 34
        ly = y + 16
        if k == 'switch':
            for xx in range(lx, lx + 78, 24):
                d.line([(xx, ly), (xx + 14, ly)], fill=col, width=7)
        else:
            d.line([(lx, ly), (lx + 78, ly)], fill=col, width=9 if k != 'big' else 11)
            if k == 'big':
                d.line([(lx, ly), (lx + 78, ly)], fill=(255, 230, 170), width=3)
        if k == 'oneway':
            oneway_icon(d, lx + 72, ly, col, 1.0)
        if k == 'ambush':
            skull_icon(d, lx + 72, ly - 2, col, 0.8)
        if k in ('small', 'exit'):
            key_icon(d, lx + 68, ly, col if k == 'small' else GOLD, False, 0.9)
        d.text((lx + 108, ly - 18), label, font=font(26), fill=(214, 231, 241))
        y += 38
    d.text((SX0 + 34, y + 12), '圈内数字 = 门对编号（对照正文 4.3 门对总表）', font=font(23), fill=MUTED)
    d.text((SX0 + 34, y + 44), '★ = 推荐 / 必拿道具；未标★的碎片房为可选', font=font(23), fill=MUTED)

    y = panel(672, '关键道具｜都在哪', 356)
    items = [
      ('1D', '棱镜炮（大钥匙 + 清 4 骷髅）', GOLD),
      ('1N', '大钥匙（清场 → 踩 400,370）', GOLD),
      ('1M', '小钥匙 #1（右上罐 580,220）', GOLD),
      ('1O', '小钥匙 #2（北侧金镜卫 400,170）', GOLD),
      ('1G', '宫殿地图 + 碎片1（推荐）', GOLD),
      ('1K', '罗盘 + 碎片2（推荐）', GOLD),
      ('1C', '碎片0（可选）', (214, 198, 160)),
      ('1P', '碎片3（可选，1O 东门过去）', (214, 198, 160)),
    ]
    for rid, label, col in items:
        rr(d, [SX0 + 32, y + 4, SX0 + 88, y + 40], 9, fill=(11, 23, 36), outline=col, width=2)
        cw, ch = tw(d, rid, font(24, True))
        d.text((SX0 + 60 - cw / 2, y + 8), rid, font=font(24, True), fill=col)
        d.text((SX0 + 102, y + 8), label, font=font(25), fill=(226, 239, 246))
        y += 36

    y = panel(1046, '推图提醒｜容易走冤枉路的地方', 206)
    tips = [
      '1C-1L 是近路：1E 南门也能进 1L',
      '1F 开关只是近路：1E 东下门直接到 1G',
      '1H→1K 单向：回 1K 要走 1H→1J→1K',
      '地图 / 罗盘推荐拿，但不是通关硬门槛',
    ]
    yy = y
    for n in tips:
        yy = draw_wrapped(d, SX0 + 34, yy, '• ' + n, font(23), (214, 231, 241), SX1 - SX0 - 68, 32, 2) + 8

    ry0 = 1266
    rr(d, [70, ry0, 2135, ry0 + 286], 18, fill=(11, 25, 39), outline=(52, 86, 108), width=2)
    d.rectangle([70, ry0 + 22, 78, ry0 + 58], fill=GOLD)
    d.text((96, ry0 + 14), '推荐主线（1F，第一次玩照着走；反复进出 1D / 1E / 1H 是正常的）', font=font(32, True), fill=TEXT)
    r1 = '1A → 1B → 1C → 1D → 1E → 1F → 1G → 1E → 1D → 1H → 1J → 1K → 1H → 1D → 1E → 1L →'
    r2 = '1M → 1L → 1C → 1N → 1H → 1D → 1O →（1P 可选）→ 2A（二楼）'
    d.text((96, ry0 + 70), r1, font=font(30, True), fill=(255, 226, 158))
    d.text((96, ry0 + 112), r2, font=font(30, True), fill=(255, 226, 158))
    d.text((96, ry0 + 164), '钥匙与门：小钥匙 ×2 → 1C-1L（近路）/ 1O-2A（必开）；大钥匙 ×1 → 1H-1N 门 + 1D 大宝箱（不消耗）；唯一上楼口 = 1O 西门 → 2A。', font=font(24), fill=(226, 238, 246))
    d.text((96, ry0 + 202), '路线要点：1G 地图+碎片1 → 1K 罗盘+碎片2 → 1M 小钥匙#1 → 1N 大钥匙 → 1D 棱镜炮 → 1O 小钥匙#2 → 2A；1C-1L 是近路（1E 南门也能进 1L）；1F 开关只是近路。', font=font(24), fill=MUTED)
    d.text((96, ry0 + 240), '新 1A/1B：1A 巨镜按 Shift 触发演出→点亮北门；1B 用 Space 打左右水晶20 各 20 发→充盈水晶8→开门（停火 / 换目标会回收能量）。', font=font(24), fill=(170, 240, 210))

    footer(im, '第三章 · 镜宫 一楼（1F）结构总览 ｜ 依据 ch3_rooms.h / ch3_map.h 绘制 ｜ 仅示意结构，实际以游戏内为准',
               '《第三章镜宫流程_大白话》配图 · 1F')
    out = os.path.join(OUT, 'map_1F.png')
    im.save(out, optimize=True)
    print('saved', out, im.size)

# ============================================================
def draw_map_2f():
    w, h = 2200, 1540
    im = make_bg(w, h)
    d = header(im, '第三章 · 镜宫 — 二楼（2F UPPER PALACE）结构总览',
               '6 间房 · 单线推进：2A → 2B → 2C → 2D → 2E → 2F（Boss 镜之布莱萨）')
    ey = 198
    pill(d, 100, ey, '↑ 从 1F 的 1O 西门进来', font(26, True), (198, 248, 226), (15, 44, 40), GREEN)
    key_icon(d, 452, ey + 25, GOLD, False, 0.95)
    pill(d, 478, ey, '小钥匙门 22 · 唯一入口', font(26, True), GOLD, (40, 35, 24), GOLD)
    d.text((840, ey + 6), '2F 进房后南门封死；Boss 战期间地图 / 罗盘不可用。', font=font(26), fill=MUTED)

    RX0, RX1 = 100, 790
    y = 262
    BH, GAP = 136, 42
    centers = []
    for idx, (rid, cn, note, detail, kind) in enumerate(ROOMS_2F):
        y0, y1 = y, y + BH
        if kind == 'boss':
            oc, fc, bar = RED, (45, 23, 33), RED
        elif kind == 'clear':
            oc, fc, bar = ROSE, (40, 25, 36), ROSE
        else:
            oc, fc, bar = AMBER, (36, 32, 25), AMBER
        rr(d, [RX0 + 5, y0 + 7, RX1 + 5, y1 + 7], 16, fill=(4, 9, 16))
        rr(d, [RX0, y0, RX1, y1], 16, fill=fc, outline=oc, width=3)
        rr(d, [RX0 + 3, y0 + 3, RX1 - 3, y0 + 14], 6, fill=bar)
        d.text((RX0 + 18, y0 + 20), rid, font=font(54, True), fill=TEXT)
        cw = tw(d, rid, font(54, True))[0]
        d.text((RX0 + 26 + cw + 12, y0 + 27), cn, font=font(36, True), fill=(232, 242, 248))
        if kind == 'boss':
            pill(d, RX1 - 196, y0 + 24, 'BOSS · 120 HP', font(23, True), (255, 214, 218), (58, 22, 34), RED)
        elif kind == 'clear':
            pill(d, RX1 - 196, y0 + 24, '清场门 ' + ('26' if rid == '2D' else '27'), font(23, True), (255, 214, 222), (52, 23, 34), ROSE)
        else:
            pill(d, RX1 - 196, y0 + 24, '机关门 ' + ({'2A':'23','2B':'24','2C':'25'}[rid]), font(23, True), (255, 232, 198), (46, 34, 20), AMBER)
        d.text((RX0 + 20, y0 + 78), note, font=font(26, True), fill=(228, 239, 246) if kind != 'boss' else (255, 224, 228))
        d.text((RX0 + 20, y0 + 108), detail, font=font(22), fill=(184, 207, 222) if kind != 'boss' else (238, 198, 206))
        centers.append(((RX0 + RX1) / 2, y0, y1))
        y = y1 + GAP

    bf = font(23, True)
    for i, key in enumerate(['2A-2B', '2B-2C', '2C-2D', '2D-2E', '2E-2F']):
        pid, kind, label = PAIR_2F[key]
        col = DOOR_COL[kind]
        cx = (RX0 + RX1) / 2
        yA = centers[i][2]
        yB = centers[i + 1][1]
        if kind == 'switch':
            yy = yA + 4
            while yy < yB - 2:
                d.line([(cx, yy), (cx, min(yB - 4, yy + 12))], fill=col, width=8)
                yy += 20
        else:
            d.line([(cx, yA), (cx, yB)], fill=(7, 14, 24), width=12)
            d.line([(cx, yA), (cx, yB)], fill=col, width=8)
        tip = (cx, yB - 6)
        d.polygon([tip, (cx - 11, yB - 24), (cx + 11, yB - 24)], fill=col)
        cy = (yA + yB) / 2
        r = 21
        d.ellipse([cx - r - 3, cy - r - 3, cx + r + 3, cy + r + 3], fill=(6, 12, 21))
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(12, 24, 38), outline=col, width=4)
        s = str(pid)
        sw, sh = tw(d, s, bf)
        d.text((cx - sw / 2, cy - sh / 2 - 2), s, font=bf, fill=TEXT)
        d.line([(cx + 26, cy), (cx + 52, cy)], fill=(90, 120, 140), width=2)
        d.text((cx + 60, cy - 16), f'{label}', font=font(23), fill=(202, 220, 232))

    SX0, SX1 = 860, 2135
    def panel(y, title, h):
        rr(d, [SX0, y, SX1, y + h], 16, fill=PANEL, outline=(38, 64, 86), width=2)
        d.rectangle([SX0 + 18, y + 20, SX0 + 24, y + 48], fill=GOLD)
        d.text((SX0 + 36, y + 16), title, font=font(30, True), fill=TEXT)
        return y + 66

    y = panel(262, '二楼怎么走｜单线，没有岔路', 212)
    lines = [
      '① 2A 踩西南罐下开关 → 2B 门开',
      '② 2B 引开/打死守南砖的镜卫 → 踩南砖 → 2C',
      '③ 2C 踩左上砖 → 2D；④ 2D 清场 → 2E；⑤ 2E 清场 → 2F',
      '⑥ 2F 进房即 Boss 战，南门封死；打完进结局',
    ]
    for i, ln in enumerate(lines):
        d.text((SX0 + 36, y + i * 36), ln, font=font(25), fill=(222, 236, 245))

    y = panel(492, '门对与机关｜对照正文 4.3 门对总表', 370)
    rows = [
      ('23', '2A 西南角罐子下开关', '打碎罐子 → 踩开关 → 2B', AMBER),
      ('24', '2B 南侧正确砖 400,430', '被镜卫守着，先引开/打死', AMBER),
      ('25', '2C 左上正确砖 178,170', '2C 无敌人，躲开快速滚球', AMBER),
      ('26', '2D 清场（2 骨兵 + 1 赤镜卫）', '赤镜卫只吃棱镜炮', ROSE),
      ('27', '2E 清场（6 波波 + 2 赤镜卫）', '清完开门进 2F；进房即封门', ROSE),
    ]
    for i, (pid, title, sub, col) in enumerate(rows):
        yy = y + i * 62
        rr(d, [SX0 + 32, yy + 4, SX0 + 90, yy + 40], 10, fill=(11, 23, 36), outline=col, width=2)
        cw, ch = tw(d, pid, font(24, True))
        d.text((SX0 + 61 - cw / 2, yy + 8), pid, font=font(24, True), fill=col)
        d.text((SX0 + 106, yy + 2), title, font=font(26, True), fill=(230, 241, 248))
        d.text((SX0 + 106, yy + 34), sub, font=font(22), fill=MUTED)

    y = panel(880, '2B / 2C 的“正确砖”与陷阱', 252)
    notes = [
      '2B：南（400,430）正确；西、东、北是陷阱；北边砖空着但会射飞镖。',
      '2C：左上（178,170）正确；右下（624,478）、北中（400,165）是陷阱。',
      '被守卫的砖踩不下（TEST PLATE - GUARDED）；地图/罗盘不会帮你猜砖。',
      '陷阱：踩错 → 朝你射 3 根飞镖（每根 1 心）；砖只触发一次。',
    ]
    yy = y
    for n in notes:
        yy = draw_wrapped(d, SX0 + 36, yy, '• ' + n, font(24), (214, 231, 241), SX1 - SX0 - 72, 34, 2) + 8

    y = panel(1150, 'Boss 与风险｜2F', 206)
    notes = [
      '• 赤镜卫基础弹 IMMUNE；棱镜炮直击必杀（2D / 2E）。',
      '• 进 2F 自动回满 6 心；Boss 120 HP / 5 发棱镜炮。',
      '• 死亡只重打 Boss（Boss 满血重开），不用重跑迷宫。',
      '• 2F 无道具；4 碎片可选；通关只触发结局与 5 页收束。',
    ]
    yy = y
    for n in notes:
        yy = draw_wrapped(d, SX0 + 36, yy, n, font(24), (226, 238, 246), SX1 - SX0 - 72, 34, 2) + 6

    ry0 = 1372
    rr(d, [70, ry0, 2135, ry0 + 104], 18, fill=(11, 25, 39), outline=(52, 86, 108), width=2)
    d.rectangle([70, ry0 + 20, 78, ry0 + 56], fill=GOLD)
    d.text((96, ry0 + 14), '推荐顺序：2A → 2B → 2C → 2D → 2E → 2F → 击破（5 发）→ 120 帧碎裂 + 1140 帧过场（19 秒）→ 5 页收束旁白 → MISSION COMPLETE', font=font(27, True), fill=(255, 226, 158))
    d.text((96, ry0 + 60), '2F 没有岔路；唯一入口是 1O 西门（小钥匙门 22），出口在 2F 南门（进入后封死，不能回头）。线路同 1F 图例：橙虚线=机关门，玫红=清场门，红=Boss 门。', font=font(23), fill=MUTED)

    footer(im, '第三章 · 镜宫 二楼（2F）结构总览 ｜ 依据 ch3_rooms.h / ch3_map.h 绘制 ｜ 仅示意结构，实际以游戏内为准',
               '《第三章镜宫流程_大白话》配图 · 2F')
    out = os.path.join(OUT, 'map_2F.png')
    im.save(out, optimize=True)
    print('saved', out, im.size)

if __name__ == '__main__':
    draw_map_1f()
    draw_map_2f()
