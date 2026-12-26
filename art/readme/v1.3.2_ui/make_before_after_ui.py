#!/usr/bin/env python3
from PIL import Image, ImageDraw, ImageFont
import os, sys

PAIRS = [
    ('01_start', 'START — cold terminal title, amber selection'),
    ('02_load_slots', 'LOAD GAME — two-line rows, overflow fixed'),
    ('03_pause_menu', 'PAUSE — ink-glass panel, semantic actions'),
    ('04_save_slots', 'SAVE GAME — two-line slot rows'),
    ('05_file_browser', 'FILE BROWSER — path breathing room fixed'),
    ('06_autosave_failed', 'AUTOSAVE FAILED — pause warning, no world ghost'),
    ('07_game_saved', 'GAME SAVED — toast on the save screen'),
    ('08_saved_toast_pause', 'GAME SAVED — toast on pause'),
    ('09_options', 'OPTIONS — aim / voice / reduce shake / reduce flash / sound'),
]
BEFORE=sys.argv[2] if len(sys.argv)>2 else '/tmp/sfss_shots_png'
AFTER=sys.argv[3] if len(sys.argv)>3 else '/tmp/huntress_2026-12-26_ui/selftest_shots'

def font(sz):
    for p in ("/System/Library/Fonts/Supplemental/Arial.ttf","/System/Library/Fonts/Helvetica.ttc","/Library/Fonts/Arial.ttf"):
        if os.path.exists(p):
            try: return ImageFont.truetype(p, sz)
            except Exception: pass
    return ImageFont.load_default()

def main(out):
    W=1640; M=24; IW,IH=380,285; GAP=10; pairw=2*IW+GAP; colgap=24; Y0=104; rowh=24+IH+28
    rows=(len(PAIRS)+1)//2; foot=70
    im=Image.new('RGB',(W,Y0+rows*rowh+foot),(7,10,17)); d=ImageDraw.Draw(im,'RGBA')
    f1=font(26); f2=font(13); fp=font(15); ft=font(12); fsm=font(11)
    d.text((M,20),'HUNTRESS: Echoes from the Well — v1.3.2 “Cold Glass, Quiet Signal” UI refresh',fill=(236,243,250),font=f1)
    d.text((M,54),'before → after · same screens (800×600, downscaled) · LEFT: pre-UI-round capture 2026-12-26 09:44 (Ver 1.3.2-dev)   RIGHT: final v1.3.2 selftest capture 10:46 (22 screens)',fill=(170,196,214),font=f2)
    for i,(name,label) in enumerate(PAIRS):
        c=i%2; r=i//2; x=M+c*(pairw+colgap); y=Y0+r*rowh
        d.text((x,y),f'{i+1:02d}  {label}',fill=(214,230,242),font=fp)
        d.text((x+pairw-150,y+3),name,fill=(120,146,164),font=fsm)
        b=Image.open(os.path.join(BEFORE,name+'.png')).convert('RGB').resize((IW,IH),Image.LANCZOS)
        a=Image.open(os.path.join(AFTER,name+'.png')).convert('RGB').resize((IW,IH),Image.LANCZOS)
        iy=y+24; im.paste(b,(x,iy)); im.paste(a,(x+IW+GAP,iy))
        for tag,tx in (('BEFORE',x),('AFTER',x+IW+GAP)):
            tw=d.textlength(tag,font=ft); d.rectangle([tx+4,iy+4,tx+4+tw+14,iy+22],fill=(4,6,10,210))
            d.text((tx+11,iy+6),tag,fill=(246,206,140) if tag=='BEFORE' else (140,240,206),font=ft)
        d.rectangle([x,iy,x+pairw-1,iy+IH-1],outline=(46,66,82))
    fy=Y0+rows*rowh+4; d.line([(M,fy),(W-M,fy)],fill=(40,60,76))
    d.text((M,fy+8),'Cold Glass semantic palette: amber = selection / interactive, steel + ice = structure, mint = enabled, crimson = danger. Load-row overflow fixed (longest line ends x=725; row 748 / panel 758).',fill=(190,210,224),font=font(13))
    d.text((M,fy+34),'In-room UI QA metrics (19 ui_* frames): warm 7.24 → 1.34% · edge 12.28 → 8.05 · hiEdge 16.44 → 10.20. More: contact_ui_final.png, README.txt.',fill=(150,180,200),font=fsm)
    im.save(out); print('wrote',out,im.size)
if __name__=='__main__': main(sys.argv[1])
