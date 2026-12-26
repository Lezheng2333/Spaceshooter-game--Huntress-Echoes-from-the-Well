#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Build docs/第三章镜宫流程_大白话.docx from the TXT walkthrough + real QA screenshots
+ generated 1F/2F overview maps.  Run from repo root:
    python3 art/readme/ch3_walkthrough/build_docx.py

FROZEN (2026-12-26, user request): docs/第三章镜宫流程_大白话.docx is a FROZEN deliverable.
It is marked read-only (chmod 444) and MUST NOT be regenerated automatically by art/QA/docs
passes.  This script refuses to write it unless the operator explicitly opts in with:
    HUNTRESS_WALKTHROUGH_DOCX_REBUILD=1 python3 art/readme/ch3_walkthrough/build_docx.py
Changing game art/UI does not require touching the DOCX.
"""
import os, re, copy, sys
from docx import Document
from docx.shared import Cm, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_TAB_ALIGNMENT, WD_LINE_SPACING
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_ALIGN_VERTICAL
from docx.enum.section import WD_SECTION
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
TXT = os.path.join(ROOT, 'docs', '第三章镜宫流程_大白话.txt')
OUT = os.path.join(ROOT, 'docs', '第三章镜宫流程_大白话.docx')
SHOTS = os.path.join(ROOT, 'art', 'readme', 'v1.3.2_ch3', 'shots')
ART = os.path.join(ROOT, 'art', 'readme', 'ch3_walkthrough')

# ---------------- palette ----------------
NAVY = RGBColor(0x11, 0x2A, 0x43)
BLUE = RGBColor(0x14, 0x47, 0x63)
TEAL = RGBColor(0x0F, 0x6B, 0x6B)
GOLD = RGBColor(0xA8, 0x76, 0x18)
AMBER = RGBColor(0xA6, 0x5E, 0x10)
ROSE = RGBColor(0xA8, 0x35, 0x55)
GREY = RGBColor(0x5E, 0x6E, 0x7C)
DARK = RGBColor(0x1E, 0x2A, 0x35)
WHITE = RGBColor(0xFF, 0xFF, 0xFF)
HDR_BG = '123B57'
HDR_BG2 = '1B4E6E'
ALT_BG = 'F5F9FC'
GOLD_BG = 'FFF8E8'
ROSE_BG = 'FDF1F4'
PURPLE_BG = 'F5F0FF'
GREEN_BG = 'F0FAF5'
CARD_BG = 'F4F8FB'
BORDER = 'C9D6E2'

EA_FONT = 'PingFang SC'
ASCII_FONT = 'Calibri'

# ---------------- docx low-level helpers ----------------
def _set_rfonts(rPr, ascii_font=ASCII_FONT, ea_font=EA_FONT):
    rFonts = rPr.find(qn('w:rFonts'))
    if rFonts is None:
        rFonts = OxmlElement('w:rFonts'); rPr.append(rFonts)
    for k in ('asciiTheme', 'hAnsiTheme', 'eastAsiaTheme', 'cstheme'):
        if rFonts.get(qn('w:' + k)) is not None:
            del rFonts.attrib[qn('w:' + k)]
    rFonts.set(qn('w:ascii'), ascii_font); rFonts.set(qn('w:hAnsi'), ascii_font)
    rFonts.set(qn('w:eastAsia'), ea_font); rFonts.set(qn('w:cs'), ascii_font)

def set_run_font(run, size=None, bold=None, italic=None, color=None,
                 ascii_font=ASCII_FONT, ea_font=EA_FONT, spacing=None):
    run.font.name = ascii_font
    rPr = run._element.get_or_add_rPr()
    _set_rfonts(rPr, ascii_font, ea_font)
    if size is not None: run.font.size = Pt(size)
    if bold is not None: run.font.bold = bold
    if italic is not None: run.font.italic = italic
    if color is not None:
        run.font.color.rgb = color
    if spacing is not None:
        sp = OxmlElement('w:spacing'); sp.set(qn('w:val'), str(spacing)); rPr.append(sp)
    return run

def style_font(style, size, bold=None, color=None, ascii_font=ASCII_FONT, ea_font=EA_FONT):
    style.font.name = ascii_font
    style.font.size = Pt(size)
    if bold is not None: style.font.bold = bold
    if color is not None: style.font.color.rgb = color
    rPr = style.element.get_or_add_rPr()
    _set_rfonts(rPr, ascii_font, ea_font)

def set_cell_shading(cell, fill):
    tcPr = cell._tc.get_or_add_tcPr()
    for old in tcPr.findall(qn('w:shd')):
        tcPr.remove(old)
    shd = OxmlElement('w:shd'); shd.set(qn('w:val'), 'clear')
    shd.set(qn('w:color'), 'auto'); shd.set(qn('w:fill'), fill)
    tcPr.append(shd)

def set_cell_margins(cell, top=70, bottom=70, left=100, right=100):
    tcPr = cell._tc.get_or_add_tcPr()
    tcMar = tcPr.find(qn('w:tcMar'))
    if tcMar is None:
        tcMar = OxmlElement('w:tcMar'); tcPr.append(tcMar)
    for side, val in (('top', top), ('bottom', bottom), ('left', left), ('right', right)):
        el = tcMar.find(qn('w:' + side))
        if el is None:
            el = OxmlElement('w:' + side); tcMar.append(el)
        el.set(qn('w:w'), str(val)); el.set(qn('w:type'), 'dxa')

def set_cell_borders(cell, **kwargs):
    """kwargs: top/bottom/left/right = (sz_eighths, color) or None"""
    tcPr = cell._tc.get_or_add_tcPr()
    tcBorders = tcPr.find(qn('w:tcBorders'))
    if tcBorders is None:
        tcBorders = OxmlElement('w:tcBorders'); tcPr.append(tcBorders)
    for side in ('top', 'left', 'bottom', 'right'):
        if side in kwargs:
            el = tcBorders.find(qn('w:' + side))
            if el is None:
                el = OxmlElement('w:' + side); tcBorders.append(el)
            spec = kwargs[side]
            if spec is None:
                el.set(qn('w:val'), 'nil')
            else:
                sz, col = spec
                el.set(qn('w:val'), 'single'); el.set(qn('w:sz'), str(sz))
                el.set(qn('w:space'), '0'); el.set(qn('w:color'), col)

def set_table_borders(table, sz=4, color=BORDER, outside=True):
    tbl = table._tbl; tblPr = tbl.tblPr
    for old in tblPr.findall(qn('w:tblBorders')):
        tblPr.remove(old)
    b = OxmlElement('w:tblBorders')
    sides = ['top', 'left', 'bottom', 'right', 'insideH', 'insideV']
    for s in sides:
        el = OxmlElement('w:' + s)
        el.set(qn('w:val'), 'single'); el.set(qn('w:sz'), str(sz))
        el.set(qn('w:space'), '0'); el.set(qn('w:color'), color)
        b.append(el)
    tblPr.append(b)

def set_table_fixed(table, widths_cm):
    table.autofit = False
    tbl = table._tbl; tblPr = tbl.tblPr
    layout = OxmlElement('w:tblLayout'); layout.set(qn('w:type'), 'fixed'); tblPr.append(layout)
    tblW = tblPr.find(qn('w:tblW'))
    if tblW is None:
        tblW = OxmlElement('w:tblW'); tblPr.append(tblW)
    tblW.set(qn('w:type'), 'dxa'); tblW.set(qn('w:w'), str(int(sum(widths_cm) / 2.54 * 1440)))
    for i, w in enumerate(widths_cm):
        table.columns[i].width = Cm(w)
        for cell in table.columns[i].cells:
            cell.width = Cm(w)

def set_repeat_header(row):
    trPr = row._tr.get_or_add_trPr()
    el = OxmlElement('w:tblHeader'); el.set(qn('w:val'), 'true'); trPr.append(el)

def set_cant_split(row):
    trPr = row._tr.get_or_add_trPr()
    el = OxmlElement('w:cantSplit'); el.set(qn('w:val'), 'true'); trPr.append(el)

def add_bottom_border(paragraph, color='D5B36A', sz=12, space=6):
    pPr = paragraph._p.get_or_add_pPr()
    pBdr = pPr.find(qn('w:pBdr'))
    if pBdr is None:
        pBdr = OxmlElement('w:pBdr'); pPr.append(pBdr)
    bottom = OxmlElement('w:bottom')
    bottom.set(qn('w:val'), 'single'); bottom.set(qn('w:sz'), str(sz))
    bottom.set(qn('w:space'), str(space)); bottom.set(qn('w:color'), color)
    pBdr.append(bottom)

def add_top_border(paragraph, color='D5DEE7', sz=4, space=4):
    pPr = paragraph._p.get_or_add_pPr()
    pBdr = pPr.find(qn('w:pBdr'))
    if pBdr is None:
        pBdr = OxmlElement('w:pBdr'); pPr.append(pBdr)
    top = OxmlElement('w:top')
    top.set(qn('w:val'), 'single'); top.set(qn('w:sz'), str(sz))
    top.set(qn('w:space'), str(space)); top.set(qn('w:color'), color)
    pBdr.append(top)

def add_left_border(paragraph, color='D5B36A', sz=18, space=8):
    pPr = paragraph._p.get_or_add_pPr()
    pBdr = pPr.find(qn('w:pBdr'))
    if pBdr is None:
        pBdr = OxmlElement('w:pBdr'); pPr.append(pBdr)
    left = OxmlElement('w:left')
    left.set(qn('w:val'), 'single'); left.set(qn('w:sz'), str(sz))
    left.set(qn('w:space'), str(space)); left.set(qn('w:color'), color)
    pBdr.append(left)

def add_field(paragraph, instr, size=8, color=GREY, bold=False):
    run = paragraph.add_run()
    set_run_font(run, size=size, color=color, bold=bold)
    r = run._r
    fld1 = OxmlElement('w:fldChar'); fld1.set(qn('w:fldCharType'), 'begin')
    it = OxmlElement('w:instrText'); it.set(qn('xml:space'), 'preserve'); it.text = ' %s ' % instr
    fld2 = OxmlElement('w:fldChar'); fld2.set(qn('w:fldCharType'), 'separate')
    t = OxmlElement('w:t'); t.text = '1'
    fld3 = OxmlElement('w:fldChar'); fld3.set(qn('w:fldCharType'), 'end')
    r.append(fld1); r.append(it); r.append(fld2); r.append(t); r.append(fld3)

def add_hyperlink(paragraph, text, url, size=9, color=RGBColor(0x0B, 0x5F, 0x7A)):
    part = paragraph.part
    r_id = part.relate_to(url, 'http://schemas.openxmlformats.org/officeDocument/2006/relationships/hyperlink', is_external=True)
    hl = OxmlElement('w:hyperlink'); hl.set(qn('r:id'), r_id)
    new_run = OxmlElement('w:r'); rPr = OxmlElement('w:rPr')
    rFonts = OxmlElement('w:rFonts')
    for k in ('ascii', 'hAnsi'): rFonts.set(qn('w:' + k), ASCII_FONT)
    rFonts.set(qn('w:eastAsia'), EA_FONT); rPr.append(rFonts)
    c = OxmlElement('w:color'); c.set(qn('w:val'), '%02X%02X%02X' % (color[0], color[1], color[2])); rPr.append(c)
    sz = OxmlElement('w:sz'); sz.set(qn('w:val'), str(int(size * 2))); rPr.append(sz)
    u = OxmlElement('w:u'); u.set(qn('w:val'), 'single'); rPr.append(u)
    new_run.append(rPr)
    t = OxmlElement('w:t'); t.text = text; t.set(qn('xml:space'), 'preserve'); new_run.append(t)
    hl.append(new_run); paragraph._p.append(hl)

# ---------------- image / table helpers ----------------
class Builder:
    def __init__(self):
        self.doc = Document()
        self.fig = 0
        self.tbl = 0
        self._setup()

    def _setup(self):
        doc = self.doc
        sec = doc.sections[0]
        sec.page_width = Cm(21.0); sec.page_height = Cm(29.7)
        sec.top_margin = Cm(2.0); sec.bottom_margin = Cm(1.75)
        sec.left_margin = Cm(2.0); sec.right_margin = Cm(2.0)
        sec.header_distance = Cm(0.85); sec.footer_distance = Cm(0.8)
        sec.different_first_page_header_footer = True
        self._setup_styles()
        self._setup_header_footer(sec)
        cp = doc.core_properties
        cp.title = '第三章 · 镜宫 大白话流程攻略（图文版）'
        cp.subject = 'HUNTRESS: ECHOES FROM THE WELL — Chapter III Glass Palace walkthrough'
        cp.author = 'Huntress project'
        cp.keywords = '第三章, 镜宫, 流程攻略, 东方神殿, 镜之布莱萨, v1.3.2-dev, 1A 巨镜, 1B 水晶'
        cp.comments = '依据 v1.3.2-dev 工作树代码/数据（1A/1B 改版；其余同 v1.3.1）与 v1.3.2 QA 实机截图整理；配 1F/2F 地图总览。'

    def _setup_styles(self):
        st = self.doc.styles
        normal = st['Normal']
        style_font(normal, 10.5, color=DARK)
        pf = normal.paragraph_format
        pf.line_spacing = 1.32; pf.space_after = Pt(3.5); pf.space_before = Pt(0)
        for name, size, color in (('Heading 1', 19, NAVY), ('Heading 2', 14.5, BLUE), ('Heading 3', 11.8, TEAL)):
            h = st[name]
            style_font(h, size, bold=True, color=color)
            h.font.italic = False
            h.paragraph_format.keep_with_next = True
            h.paragraph_format.space_before = Pt(14 if name != 'Heading 1' else 4)
            h.paragraph_format.space_after = Pt(7 if name == 'Heading 1' else 5)
            h.paragraph_format.line_spacing = 1.15
        st['Heading 1'].paragraph_format.page_break_before = True
        st['Heading 1'].paragraph_format.space_before = Pt(0)
        st['Heading 1'].paragraph_format.space_after = Pt(10)

    def _setup_header_footer(self, sec):
        # header
        hp = sec.header.paragraphs[0]
        hp.paragraph_format.tab_stops.add_tab_stop(Cm(17.0), WD_TAB_ALIGNMENT.RIGHT)
        r = hp.add_run('第三章 · 镜宫｜大白话流程攻略（图文版）')
        set_run_font(r, size=8, color=GREY)
        r = hp.add_run('\tHUNTRESS: ECHOES FROM THE WELL · v1.3.2-dev')
        set_run_font(r, size=8, color=GREY)
        add_bottom_border(hp, color='D5DEE7', sz=4, space=4)
        # footer
        fp = sec.footer.paragraphs[0]
        fp.paragraph_format.tab_stops.add_tab_stop(Cm(8.5), WD_TAB_ALIGNMENT.CENTER)
        fp.paragraph_format.tab_stops.add_tab_stop(Cm(17.0), WD_TAB_ALIGNMENT.RIGHT)
        r = fp.add_run('HUNTRESS: ECHOES FROM THE WELL'); set_run_font(r, size=7.5, color=GREY)
        r = fp.add_run('\t第 '); set_run_font(r, size=8, color=GREY)
        add_field(fp, 'PAGE', size=8, color=GREY)
        r = fp.add_run(' 页 / 共 '); set_run_font(r, size=8, color=GREY)
        add_field(fp, 'NUMPAGES', size=8, color=GREY)
        r = fp.add_run(' 页'); set_run_font(r, size=8, color=GREY)
        r = fp.add_run('\t2026-12-26'); set_run_font(r, size=7.5, color=GREY)
        add_top_border(fp, color='D5DEE7', sz=4, space=4)

    # ---- paragraph builders ----
    def p(self, text='', size=10.5, bold=False, color=DARK, align=None,
          before=None, after=None, line=None, indent_cm=None, first_cm=None,
          keep_with_next=False, italic=False):
        par = self.doc.add_paragraph()
        pf = par.paragraph_format
        if align is not None: par.alignment = align
        if before is not None: pf.space_before = Pt(before)
        if after is not None: pf.space_after = Pt(after)
        if line is not None: pf.line_spacing = line
        if indent_cm is not None: pf.left_indent = Cm(indent_cm)
        if first_cm is not None: pf.first_line_indent = Cm(first_cm)
        pf.keep_with_next = keep_with_next
        if text:
            r = par.add_run(text)
            set_run_font(r, size=size, bold=bold, color=color, italic=italic)
        return par

    def rich(self, parts, size=10.5, color=DARK, align=None, before=None, after=None,
             indent_cm=None, first_cm=None, keep_with_next=False):
        """parts: list of (text, bold, color) or (text, bold)"""
        par = self.doc.add_paragraph()
        pf = par.paragraph_format
        if align is not None: par.alignment = align
        if before is not None: pf.space_before = Pt(before)
        if after is not None: pf.space_after = Pt(after)
        if indent_cm is not None: pf.left_indent = Cm(indent_cm)
        if first_cm is not None: pf.first_line_indent = Cm(first_cm)
        pf.keep_with_next = keep_with_next
        for part in parts:
            text = part[0]; bold = part[1] if len(part) > 1 else False
            col = part[2] if len(part) > 2 else color
            r = par.add_run(text); set_run_font(r, size=size, bold=bold, color=col)
        return par

    def h1(self, text, page_break=True, number=None):
        par = self.doc.add_paragraph(style='Heading 1')
        par.paragraph_format.page_break_before = page_break
        if not page_break:
            par.paragraph_format.space_before = Pt(20)
        if number:
            r = par.add_run(number + '  '); set_run_font(r, size=19, bold=True, color=GOLD)
            r = par.add_run(text); set_run_font(r, size=19, bold=True, color=NAVY)
        else:
            r = par.add_run(text); set_run_font(r, size=19, bold=True, color=NAVY)
        add_bottom_border(par, color='D5B36A', sz=12, space=5)
        return par

    def h2(self, text, page_break=False, number=None):
        par = self.doc.add_paragraph(style='Heading 2')
        par.paragraph_format.page_break_before = page_break
        par.paragraph_format.keep_with_next = True
        if number:
            r = par.add_run(number + '  '); set_run_font(r, size=14.5, bold=True, color=GOLD)
            r = par.add_run(text); set_run_font(r, size=14.5, bold=True, color=BLUE)
        else:
            r = par.add_run(text); set_run_font(r, size=14.5, bold=True, color=BLUE)
        add_bottom_border(par, color='D9E3EC', sz=6, space=4)
        return par

    def h3(self, text):
        par = self.doc.add_paragraph(style='Heading 3')
        par.paragraph_format.keep_with_next = True
        r = par.add_run(text); set_run_font(r, size=11.8, bold=True, color=TEAL)
        return par

    def bullet(self, text, level=1, size=10.2, color=DARK):
        if level == 1:
            left, first, prefix = 0.62, -0.40, '•  '
        else:
            left, first, prefix = 1.18, -0.36, '–  '
        par = self.doc.add_paragraph()
        pf = par.paragraph_format
        pf.left_indent = Cm(left); pf.first_line_indent = Cm(first)
        pf.space_before = Pt(1); pf.space_after = Pt(2.2); pf.line_spacing = 1.28
        pf.keep_with_next = text.rstrip().endswith('：')
        r = par.add_run(prefix); set_run_font(r, size=size, bold=(level == 1), color=(GOLD if level == 1 else TEAL))
        r = par.add_run(text); set_run_font(r, size=size, color=color)
        return par

    def caption(self, text, size=8.5, before=2, after=9, align=WD_ALIGN_PARAGRAPH.CENTER):
        par = self.doc.add_paragraph()
        par.alignment = align
        par.paragraph_format.space_before = Pt(before)
        par.paragraph_format.space_after = Pt(after)
        par.paragraph_format.line_spacing = 1.1
        r = par.add_run(text); set_run_font(r, size=size, color=GREY)
        return par

    def image(self, path, width_cm=15.4, caption=None, center=True, keep=True):
        par = self.doc.add_paragraph()
        if center: par.alignment = WD_ALIGN_PARAGRAPH.CENTER
        par.paragraph_format.space_before = Pt(4)
        par.paragraph_format.space_after = Pt(1)
        par.paragraph_format.keep_with_next = keep
        run = par.add_run()
        run.add_picture(path, width=Cm(width_cm))
        if caption:
            self.fig += 1
            self.caption('图 %d｜%s' % (self.fig, caption))
        return par

    def two_images(self, items, width_cm=7.55, captions=True):
        """items: [(path, caption), (path, caption)]"""
        table = self.doc.add_table(rows=1, cols=2)
        table.alignment = WD_TABLE_ALIGNMENT.CENTER
        table.autofit = False
        set_table_borders(table, sz=0, color='FFFFFF')
        # remove outside borders
        for cell in table.rows[0].cells:
            set_cell_borders(cell, top=None, bottom=None, left=None, right=None)
            set_cell_margins(cell, top=30, bottom=30, left=60, right=60)
            cell.width = Cm(width_cm + 0.25)
        for i, (path, cap) in enumerate(items[:2]):
            cell = table.rows[0].cells[i]
            cp = cell.paragraphs[0]
            cp.alignment = WD_ALIGN_PARAGRAPH.CENTER
            cp.paragraph_format.space_before = Pt(2); cp.paragraph_format.space_after = Pt(1)
            cp.paragraph_format.keep_with_next = True
            run = cp.add_run(); run.add_picture(path, width=Cm(width_cm))
            if captions and cap:
                self.fig += 1
                np = cell.add_paragraph(); np.alignment = WD_ALIGN_PARAGRAPH.CENTER
                np.paragraph_format.space_before = Pt(0); np.paragraph_format.space_after = Pt(4)
                np.paragraph_format.line_spacing = 1.08
                r = np.add_run('图 %d｜%s' % (self.fig, cap)); set_run_font(r, size=8.1, color=GREY)
        table.columns[0].width = Cm(width_cm + 0.25)
        table.columns[1].width = Cm(width_cm + 0.25)
        set_cant_split(table.rows[0])
        # small spacer
        sp = self.doc.add_paragraph(); sp.paragraph_format.space_after = Pt(2); sp.paragraph_format.space_before = Pt(0)
        return table

    def table_caption(self, text):
        self.tbl += 1
        p = self.doc.add_paragraph()
        p.paragraph_format.space_before = Pt(4); p.paragraph_format.space_after = Pt(3)
        p.paragraph_format.keep_with_next = True
        r = p.add_run(text); set_run_font(r, size=8.8, bold=True, color=GREY)
        return p

    def table(self, headers, rows, widths, font_size=8.8, header_bg=HDR_BG,
              row_fills=None, aligns=None, bold_first_col=True, header_size=8.8,
              cant_split=True, merge_col=None):
        """merge_col: optional (col, start_row, end_row) to merge cells vertically (data row indexes)."""
        t = self.doc.add_table(rows=1 + len(rows), cols=len(headers))
        t.alignment = WD_TABLE_ALIGNMENT.CENTER
        t.style = 'Table Grid'
        set_table_borders(t, sz=4, color=BORDER)
        set_table_fixed(t, widths)
        # header
        hdr = t.rows[0]
        for i, h in enumerate(headers):
            c = hdr.cells[i]
            set_cell_shading(c, header_bg)
            set_cell_margins(c, top=80, bottom=80, left=90, right=90)
            c.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
            pp = c.paragraphs[0]; pp.alignment = WD_ALIGN_PARAGRAPH.CENTER
            pp.paragraph_format.space_after = Pt(0); pp.paragraph_format.line_spacing = 1.1
            r = pp.add_run(h); set_run_font(r, size=header_size, bold=True, color=WHITE)
        set_repeat_header(hdr); set_cant_split(hdr)
        row_fills = row_fills or {}
        for ri, row in enumerate(rows):
            tr = t.rows[ri + 1]
            if cant_split: set_cant_split(tr)
            fill = row_fills.get(ri)
            for ci in range(len(headers)):
                val = row[ci] if ci < len(row) else ''
                c = tr.cells[ci]
                if fill: set_cell_shading(c, fill)
                set_cell_margins(c, top=65, bottom=65, left=90, right=90)
                c.vertical_alignment = WD_ALIGN_VERTICAL.CENTER if ci <= 2 else WD_ALIGN_VERTICAL.TOP
                # first paragraph
                lines = str(val).split('\n')
                pp = c.paragraphs[0]
                pp.paragraph_format.space_after = Pt(0); pp.paragraph_format.line_spacing = 1.18
                if aligns and aligns[ci] == 'c': pp.alignment = WD_ALIGN_PARAGRAPH.CENTER
                for li, line in enumerate(lines):
                    if li > 0:
                        pp = c.add_paragraph()
                        pp.paragraph_format.space_after = Pt(0); pp.paragraph_format.line_spacing = 1.18
                        if aligns and aligns[ci] == 'c': pp.alignment = WD_ALIGN_PARAGRAPH.CENTER
                    r = pp.add_run(line)
                    set_run_font(r, size=font_size, bold=(bold_first_col and ci == 0), color=DARK)
        if merge_col:
            ci, r0, r1 = merge_col
            a = t.cell(r0 + 1, ci); b = t.cell(r1 + 1, ci)
            merged = a.merge(b)
            # keep text from a; remove extra empty paragraphs from merged cell
            if len(merged.paragraphs) > 1:
                for extra in merged.paragraphs[1:]:
                    if not extra.text.strip():
                        p_el = extra._p; p_el.getparent().remove(p_el)
        # spacing after table
        sp = self.doc.add_paragraph(); sp.paragraph_format.space_after = Pt(4); sp.paragraph_format.space_before = Pt(0)
        sp.paragraph_format.line_spacing = 0.8
        return t

    def callout(self, title, blocks, accent='D5B36A', fill=CARD_BG, title_color=NAVY, size=10.0):
        """blocks: list of ('p', text) / ('bullet', text) / ('label', label, text) / ('quote', text)"""
        t = self.doc.add_table(rows=1, cols=1)
        t.alignment = WD_TABLE_ALIGNMENT.CENTER
        t.autofit = False
        set_table_fixed(t, [17.0])
        c = t.rows[0].cells[0]
        set_cell_shading(c, fill)
        set_cell_margins(c, top=150, bottom=140, left=230, right=210)
        set_cell_borders(c, top=None, bottom=None, right=None, left=(28, accent))
        set_cant_split(t.rows[0])
        p0 = c.paragraphs[0]
        p0.paragraph_format.space_after = Pt(4); p0.paragraph_format.line_spacing = 1.12
        r = p0.add_run(title); set_run_font(r, size=11.2, bold=True, color=title_color)
        for blk in blocks:
            kind = blk[0]
            par = c.add_paragraph()
            pf = par.paragraph_format
            pf.space_before = Pt(1); pf.space_after = Pt(2); pf.line_spacing = 1.28
            if kind == 'p':
                r = par.add_run(blk[1]); set_run_font(r, size=size, color=DARK)
            elif kind == 'bullet':
                pf.left_indent = Cm(0.48); pf.first_line_indent = Cm(-0.32)
                r = par.add_run('•  '); set_run_font(r, size=size, bold=True, color=GOLD)
                r = par.add_run(blk[1]); set_run_font(r, size=size, color=DARK)
            elif kind == 'label':
                r = par.add_run(blk[1] + '：'); set_run_font(r, size=size, bold=True, color=NAVY)
                r = par.add_run(blk[2]); set_run_font(r, size=size, color=DARK)
            elif kind == 'quote':
                pf.left_indent = Cm(0.35)
                r = par.add_run(blk[1]); set_run_font(r, size=size, color=DARK)
            elif kind == 'note':
                r = par.add_run(blk[1]); set_run_font(r, size=size - 0.7, color=GREY)
        sp = self.doc.add_paragraph(); sp.paragraph_format.space_after = Pt(5); sp.paragraph_format.space_before = Pt(0)
        sp.paragraph_format.line_spacing = 0.8
        return t

# ============================================================================
#  TXT parsing helpers
# ============================================================================
DECOR = re.compile(r'^[-=]{6,}$')
LABEL_RE = re.compile(r'^([^：]{1,24})：(.*)$')
DIALOGUE_RE = re.compile(r'^\s{4,}((?:Mirror Bryssa|Martha（回声）|Bryssa（回声）|Martha|Bryssa|[A-Z][A-Za-z .]*))：(.*)$')
PAREN_RE = re.compile(r'^(\(\d+\))\s*(.*)$')

def join_cn(a, b):
    if not a: return b
    if not b: return a
    def aw(ch): return ch.isascii() and (ch.isalnum() or ch in '+#%')
    def cj(ch): return '\u4e00' <= ch <= '\u9fff'
    x, y = a[-1], b[0]
    if (aw(x) and (aw(y) or cj(y))) or (cj(x) and aw(y)):
        return a + ' ' + b
    if x in '/,' and (aw(y) or cj(y)):
        return a + ' ' + b
    if x in '→←' and (aw(y) or cj(y)):
        return a + ' ' + b
    return a + b

def parse_blocks(lines, nested=False):
    blocks = []; cur = None
    for raw in lines:
        if not raw.strip(): continue
        s = raw.rstrip(); stripped = s.strip()
        if DECOR.match(stripped): continue
        indent = len(s) - len(s.lstrip(' '))
        m = DIALOGUE_RE.match(s)
        if m:
            blocks.append({'kind': 'dialogue', 'speaker': m.group(1), 'text': m.group(2), 'indent': indent}); cur = blocks[-1]; continue
        if stripped.startswith('- '):
            txt = stripped[2:].strip(); lvl = 1
            if blocks and blocks[-1]['kind'] in ('bullet', 'b2') and blocks[-1]['text'].endswith('：') and indent >= 4:
                lvl = 2
            blocks.append({'kind': 'bullet' if lvl == 1 else 'b2', 'text': txt, 'indent': indent}); cur = blocks[-1]; continue
        m = PAREN_RE.match(stripped)
        if m and indent == 0:
            blocks.append({'kind': 'h3', 'text': stripped, 'indent': indent}); cur = blocks[-1]; continue
        if m:
            blocks.append({'kind': 'p', 'text': stripped, 'indent': 1}); cur = blocks[-1]; continue
        if stripped.startswith('【') and stripped.endswith('】') and indent == 0:
            blocks.append({'kind': 'h3', 'text': stripped.strip('【】'), 'indent': indent}); cur = blocks[-1]; continue
        m = LABEL_RE.match(stripped)
        if m and indent <= 3 and not stripped.startswith(('（', '(')):
            blocks.append({'kind': 'label', 'label': m.group(1), 'text': m.group(2), 'indent': indent}); cur = blocks[-1]; continue
        if cur is not None and indent >= 2:
            ct = cur.get('text', '')
            if cur['kind'] == 'dialogue':
                blocks.append({'kind': 'p', 'text': stripped, 'indent': 1}); cur = blocks[-1]; continue
            if cur['kind'] == 'h3':
                blocks.append({'kind': 'p', 'text': stripped, 'indent': 1}); cur = blocks[-1]; continue
            if cur['kind'] == 'label' and ct.strip():
                cur['text'] = join_cn(cur['text'], stripped); continue
            if cur['kind'] == 'b2' and indent >= 4 and ct.endswith(('。', '！', '？')):
                blocks.append({'kind': 'b2', 'text': stripped, 'indent': indent}); cur = blocks[-1]; continue
            if cur['kind'] == 'b2' and indent >= 4 and ct.endswith('：'):
                blocks.append({'kind': 'b2', 'text': stripped, 'indent': indent}); cur = blocks[-1]; continue
            if cur['kind'] in ('bullet', 'b2') and ct.endswith('：') and indent >= 4:
                blocks.append({'kind': 'b2', 'text': stripped, 'indent': indent}); cur = blocks[-1]; continue
            if cur['kind'] in ('bullet', 'b2') and cur.get('indent', 0) <= 3:
                if cur.get('indent', 0) == 3 and indent == 3 and ct.endswith(('。', '！', '？')):
                    blocks.append({'kind': 'p', 'text': stripped, 'indent': 1}); cur = blocks[-1]; continue
                cur['text'] = join_cn(cur['text'], stripped); continue
            if ct.endswith(('。', '！', '？')) or (cur['kind'] == 'label' and not ct.strip()):
                blocks.append({'kind': 'p', 'text': stripped, 'indent': 1}); cur = blocks[-1]; continue
            cur['text'] = join_cn(cur['text'], stripped); continue
        blocks.append({'kind': 'p', 'text': stripped, 'indent': 1 if indent >= 4 else 0}); cur = blocks[-1]
    return blocks

def render_blocks(b, blocks, size=10.4, first_para_after=None):
    for blk in blocks:
        k = blk['kind']
        if k == 'label':
            lbl, txt = blk['label'], blk['text']
            if txt:
                b.rich([(lbl + '：', True, NAVY), (txt, False, DARK)], size=size, before=3, after=2)
            else:
                b.rich([(lbl + '：', True, NAVY)], size=size, before=4, after=1, keep_with_next=True)
        elif k == 'bullet':
            b.bullet(blk['text'], level=1, size=size - 0.2)
        elif k == 'b2':
            b.bullet(blk['text'], level=2, size=size - 0.4)
        elif k == 'h3':
            b.h3(blk['text'])
        elif k == 'dialogue':
            par = b.doc.add_paragraph()
            pf = par.paragraph_format
            pf.left_indent = Cm(1.05); pf.first_line_indent = Cm(-0.35)
            pf.space_before = Pt(1); pf.space_after = Pt(2); pf.line_spacing = 1.28
            r = par.add_run(blk['speaker'] + '：'); set_run_font(r, size=size - 0.2, bold=True, color=NAVY)
            r = par.add_run(blk['text']); set_run_font(r, size=size - 0.2, color=DARK)
        elif k == 'p':
            b.p(blk['text'], size=size, indent_cm=(0.4 if blk.get('indent') else None), before=1, after=2)

def load_sections():
    raw = open(TXT, encoding='utf-8').read().splitlines()
    # locate top-level sections
    idxs = []
    for i, l in enumerate(raw):
        if re.match(r'^[一二三四五六七八九十]、', l):
            idxs.append(i)
    front = raw[:idxs[0]]
    secs = {}
    for k, i in enumerate(idxs):
        end = idxs[k + 1] if k + 1 < len(idxs) else len(raw)
        title = raw[i].strip()
        secs[title[0]] = (title, raw[i + 1:end])
    return raw, front, secs

# ============================================================================
#  CONTENT DATA
# ============================================================================
STATION_IMAGES = {
 1: [('room_1A_mirror_near.png', '1A 门槛：空厅中央的巨镜与 Bryssa 倒影（靠近按 Shift 触发演出）'),
     ('room_1A_mirror_done.png', '巨镜完成：辐射裂纹保留（不碎裂）、自然弯曲的绿色能量电缆点亮北门')],
 2: [('room_1B_crystal_one_full.png', '1B 玻璃桥：左侧水晶20 打满 20 发 → 电缆全绿、水晶8 到 50%'),
     ('room_1B_core_split.png', '水晶8 觉醒后进入范围2：分裂成 8 个三棱锥让路（两侧为旧版虚空+优化锯齿边沿）')],
 3: [('room_1C_orbs.png', '1C 滚球回廊：上下层滚球与东侧碎片宝箱（682,354）')],
 4: [('room_1D_before.png', '1D 镜之大殿（初到）：6 罐、沉睡镜卫与中央大宝箱；先开东侧罐下开关')],
 5: [('room_1E_stair.png', '1E 棱镜阶梯：6 块棱镜柱与通往 1F / 1G / 1L 的枢纽门')],
 6: [('room_1F_echo.png', '1F 初响室：5 只罐子（中间罐下藏开关）与 1 只虚镜灵')],
 7: [('room_1G_chart.png', '1G 星图室：北侧宝箱 = 宫殿地图 + 碎片 1')],
 8: [('room_1D_switches.png', '1D：打碎两侧罐子并踩下开关，四扇侧门（7/8/9/10）全部点亮')],
 9: [('room_1H_echo_tile.png', '1H 回声大厅：4 只镜骨兵与东南角回声地砖（620,430）')],
 10: [('room_1J_ambush.png', '1J 寂室：进门即封门，4 只镜骨兵伏击')],
 11: [('room_1K_chest.png', '1K 罗盘室：北侧宝箱 = 罗盘 + 碎片 2')],
 12: [('room_1H_telepathy.png', '1H 回声地砖：踩下后播放 Martha 的 3 句回声（可选）')],
 13: [('room_1L_dark.png', '1L 幽暗回廊：暗房、东门旁地砖（618,300）与波波 / 虚镜灵')],
 14: [('room_1M_urns.png', '1M 瓮室：8 只罐子与 3 只镜骨兵'),
      ('room_1M_key.png', '打碎右上角罐子（580,220）→ 小钥匙掉落（"A KEY!"）')],
 15: [('room_1N_clear.png', '1N 清场完成：虚镜灵散去，踩中央地砖（400,370）'),
      ('room_1N_bigkey_get.png', '大钥匙箱落到 400,300，按 E 拿大钥匙（"BIG KEY!"）')],
 16: [('room_1D_skulls.png', '带大钥匙靠近大宝箱 → 4 只镜骷髅伏击（"THE MIRROR BITES BACK"）'),
      ('room_1D_cannon_get.png', '全清后按 E 打开大宝箱 → 棱镜炮（"PRISM CANNON"）')],
 17: [('room_1O_key.png', '1O 烛暗厅：四火盆全亮后，击杀北侧金镜卫并拾取小钥匙')],
 18: [('room_2A_switch.png', '2A 上层平台：打碎西南角罐子（430,440）踩开关，西侧门打开')],
 19: [('room_2B_plates.png', '2B 哨卫地板：4 块中性砖 + 3 只镜卫；南砖正确但被守卫')],
 20: [('room_2C_solved.png', '2C 上层回廊：踩中左上正确砖（178,170），西侧门打开')],
 21: [('room_2D_crimson.png', '2D 绯红守望：2 只镜骨兵 + 1 只赤镜卫（基础弹免疫）')],
 22: [('room_2E_swarm.png', '2E 最后之镜：6 只波波 + 2 只赤镜卫，清场开门')],
 23: [('boss_2F_intro.png', '2F 镜之厅：镜之布莱萨从大镜中走出（登场对白）')],
}
STATION_SHORT = {
 1: '1A 门槛', 2: '1B 玻璃桥', 3: '1C 滚球回廊', 4: '1D 镜之大殿（初到）', 5: '1E 棱镜阶梯',
 6: '1F 初响室', 7: '1G 星图室', 8: '回 1E→1D 开西侧开关', 9: '1H 回声大厅', 10: '1J 寂室',
 11: '1K 罗盘室', 12: '回 1H→1D→1E→1L', 13: '1L 幽暗回廊', 14: '1M 瓮室', 15: '1L→1C→1N 拿大钥匙',
 16: '1H→1D 拿棱镜炮', 17: '1O 烛暗厅', 18: '2A 上层平台', 19: '2B 哨卫地板', 20: '2C 上层回廊',
 21: '2D 绯红守望', 22: '2E 最后之镜', 23: '2F 镜之厅（Boss）',
}

ITEM_ROWS = [
 ('宫殿地图 + 碎片 1', '1G 宝箱 560,168', 'E 开箱', '① hasMap：TAB/M 开 21 房地图（门锁 / 已访 / 当前 / 清场 / 图例）；② 碎片 1 效果；③ 自动存档。'),
 ('罗盘 + 碎片 2', '1K 宝箱 400,164', 'E 开箱', '① hasCompass：目标优先级、顶栏目标芯片、门上金色箭头、房内金圈、进房提示、地图目标 / 路径 / 玫瑰；② 碎片 2 效果；③ 自动存档。'),
 ('小钥匙 #1', '1M 罐 580,220', 'Space 打碎罐子捡', '开一扇小钥匙门：1C↔1L（门对 5）或 1O↔2A（门对 22）；消耗；HUD 显示数量；自动存档。'),
 ('小钥匙 #2', '1O 金镜卫 400,170', '击杀后捡起', '同上；两把钥匙通用。'),
 ('大钥匙', '1N 宝箱 400,300', '清场 → 踩 400,370 → E 开箱', '开 1H↔1N 门（门对 17）+ 1D 大宝箱；不消耗；可同时开两处。'),
 ('棱镜炮', '1D 大宝箱 400,300', '大钥匙 + 清 4 骷髅 → E 开箱', 'Shift 锁定 2.0s → 开炮；普通敌人必杀 + 48px 溅射 2 伤；击杀且按住 Shift 自动续锁（22 帧）；Boss 每发 24；红镜卫 / Boss 唯一有效武器。'),
 ('能量触发碎片 0', '1C 宝箱 682,354', 'E 开箱', '每片：+2 HP（上限 6）、无敌 24 帧、清除全部敌弹、普通敌人眩晕 90 帧、虚镜灵眩晕 120 帧、白闪 / 震屏、自动存档。\n4 片全拿：弹 "RESONANCE 4 / 4"；没有额外属性 / 通关加成（只是收集反馈）。'),
 ('能量触发碎片 1', '1G 宝箱（随地图）', 'E 开箱', ''),
 ('能量触发碎片 2', '1K 宝箱（随罗盘）', 'E 开箱', ''),
 ('能量触发碎片 3', '1P 基座下 400,326', '走过去捡', ''),
 ('心（小回复）', '罐子 / 敌人掉落', '走过去捡', '+1 HP；满血时不捡。'),
]

DOOR_ROWS = [
 ('1', '1A 北 ↔ 1B 南', '机关封印', '1A 中央巨镜演出完成（Shift 触发，约 9.7 秒）→ 北门点亮'),
 ('2', '1B 北 ↔ 1C 南', '机关封印', '1B 两枚水晶20 各打满 20 发 → 水晶8 觉醒 → 底座管线充能 1.2 秒 → 北门点亮'),
 ('3', '1C 北 ↔ 1D 南', '常开', '—'),
 ('4', '1C 西 ↔ 1N 东', '常开', '—'),
 ('5', '1C 东 ↔ 1L 西', '小钥匙', '1C↔1L 近路；用 1 把小钥匙（消耗）'),
 ('6', '1D 北 ↔ 1O 南', '常开', '—'),
 ('7', '1D 西上 ↔ 1H 东上', '机关封印', '1D 西开关 170,315（同时开 7+8）'),
 ('8', '1D 西下 ↔ 1H 东下', '机关封印', '1D 西开关 170,315（同时开 7+8）；1H 侧本来就是开的（可 1H→1D 下层）'),
 ('9', '1D 东上 ↔ 1E 西上', '机关封印', '1D 东开关 630,315（同时开 9+10）'),
 ('10', '1D 东下 ↔ 1E 西下', '机关封印', '1D 东开关 630,315（同时开 9+10）；1E 侧本来就是开的（可 1E→1D 下层）'),
 ('11', '1E 东上 ↔ 1F 西', '常开', '—'),
 ('12', '1E 东下 ↔ 1G 西', '常开', '—（所以 1E 可直接到 1G）'),
 ('13', '1E 南 ↔ 1L 北', '常开', '—'),
 ('14', '1F 南 ↔ 1G 北', '机关封印', '1F 中间罐 400,345 打碎后踩开关'),
 ('15', '1H 西上 ↔ 1K 东', '单向镜缝', '只能 1K→1H；1H 侧走不过去（ONE-WAY MIRROR）'),
 ('16', '1H 西下 ↔ 1J 东', '常开/伏击', '1H 侧可进 1J；进 1J 触发伏击后，1J 侧封门，清完 4 只镜骨兵才解除'),
 ('17', '1H 南 ↔ 1N 北', '大钥匙', '碰门用大钥匙解锁（不消耗）；解锁后再碰一次通过'),
 ('18', '1J 北 ↔ 1K 南', '机关封印', '1J 清掉 4 只伏击镜骨兵后打开'),
 ('19', '（保留未用）', '—', '—'),
 ('20', '1L 东 ↔ 1M 西', '机关封印', '1L 东门旁地砖 618,300 踩下'),
 ('21', '1O 东 ↔ 1P 西', '常开', '—'),
 ('22', '1O 西 ↔ 2A 东', '小钥匙', '上 2F 的必经门；用 1 把小钥匙（消耗）'),
 ('23', '2A 西 ↔ 2B 东', '机关封印', '2A 西南罐 430,440 打碎后踩开关'),
 ('24', '2B 西 ↔ 2C 东', '机关封印', '2B 南侧正确砖 400,430（被镜卫守着）'),
 ('25', '2C 西 ↔ 2D 东', '机关封印', '2C 左上正确砖 178,170'),
 ('26', '2D 北 ↔ 2E 南', '机关封印', '2D 清场（2 镜骨兵 + 1 红镜卫）'),
 ('27', '2E 北 ↔ 2F 南', '机关封印', '2E 清场（6 波波 + 2 红镜卫）；进入 2F 后从里面封死（BOSS SEAL）'),
]

ENEMY_ROWS = [
 ('镜面波波\nPopo', '3', '1 心', '每 40–63 帧换方向；离你 <220px 速度 1.9，否则 1.3；会弹跳着追；可被基础弹 / 棱镜炮杀。'),
 ('镜骨兵\nStalfos', '4', '1 心', '保持 135–215px 距离并侧移（速度约 0.85–1.0）；离你 <430px 时每 108–143 帧射 1 发骨弹（速度 3.1，伤害 1 心）；可被基础弹 / 棱镜炮杀。'),
 ('镜卫\nEyegore', '6', '1 心', '睡着；你靠近 <108px 会醒（38 帧起身）；醒来后以 1.15 速度追到 42px 内；接触 1 心；可被基础弹 / 棱镜炮杀。'),
 ('赤镜卫\nRed Eyegore', '8', '1 心', '睡着；靠近 <120px 醒；速度 1.5；离你 <450px 时每 138–177 帧射 3 连发弹（±0.19 弧度，速度 3.2，每发 1 心）；基础弹免疫（IMMUNE），只有棱镜炮有效（1 发直击必杀；溅射 2 伤）。'),
 ('虚镜灵\nBubble', '999', '1 心', '不可锁定、不可击杀、子弹穿过；速度 0.55 + 漂移；接触 1 心；房间清场（非虚镜灵全死）后自动散去；1N 的 4 只会绕着中央地砖转；1F / 1P / 2A 只有它们，不参与"清场"条件，可以无视。'),
 ('镜骷髅\nSkull', '2', '1 心', '1D 大宝箱伏击；速度 2.0，蛇形飞扑；接触 1 心；共 4 只（延迟 12/24/36/48 帧）；基础弹 2 发。'),
]

BOSS_CYCLE_ROWS = [
 ('P1', '120–81（开局）', '扇 → 环 → 扇 → 激光', '104 帧（1.73 秒）'),
 ('P2', '≤80（实际 72 起）', '扇 → 环 → 激光 → 扇 → 环', '88 帧（1.47 秒）'),
 ('P3', '≤40（实际 24 起）', '环 → 扇 → 激光 → 环 → 扇 → 激光', '70 帧（1.17 秒）'),
]

CUT_TIMELINE = [
 ('0–120', '镜面裂纹 0→22%，倒影消散 0→15%，镜之布莱萨睁眼'),
 ('120–300', '倒影消散到 100%，镜面裂纹加深，镜面开始清明（280 帧起）'),
 ('300–480', '镜面清明 0→100%，白线开始展开'),
 ('480–660', 'Martha 的手从白线里伸出'),
 ('660–800', 'Bryssa 伸手'),
 ('800–980', '镜面合拢 / 碎裂，白场'),
 ('980–1040', '白场保持'),
 ('1040–1120', '白场退去、黑场压入、余晖'),
 ('1120–1140', '黑场；结束'),
]

CUT_SUBS = [
 ('18–116', '0.30–1.93', 'MIRROR BRYSSA', '"You\'re still here."', '“你还在这儿。”'),
 ('126–226', '2.10–3.77', 'BRYSSA', '"I\'m still here."', '“我还在。”'),
 ('238–372', '3.97–6.20', 'MIRROR BRYSSA', '"Then go... before the mirror remembers you."', '“那就走吧……趁镜子还没记住你。”'),
 ('386–520', '6.43–8.67', 'MARTHA', '"Bryssa! Can you see me?"', '“布莱萨！你能看见我吗？”'),
 ('534–602', '8.90–10.03', 'BRYSSA', '"Martha."', '“玛莎。”'),
 ('616–752', '10.27–12.53', 'MARTHA', '"Take my hand!"', '“抓住我的手！”'),
]

CLOSING_PAGES = [
 ('The glass palace came apart / in a storm of mirrors.', '镜宫在镜之风暴中崩解。'),
 ('At the center of the white line, / a hand reached through.', '白线中央，一只手伸了进来。'),
 ('Martha\'s voice: "I\'ve got you. Hold on."', 'Martha 的声音：“我抓到你了。撑住。”'),
 ('Bryssa reached for the hand. / The mirror closed around her.', 'Bryssa 伸手去够那只手。镜面在她周围合拢。'),
 ('The signal had led Martha to her. / It was not enough.', '信号把 Martha 引到了她身边。但这还不够。'),
]

# ============================================================================
#  Section helpers
# ============================================================================
def split_subsections(lines, pattern=r'^(\d+\.\d+)\s+(.*)$'):
    subs = []; cur = None; pre = []
    for ln in lines:
        m = re.match(pattern, ln)
        if m:
            cur = {'num': m.group(1), 'title': m.group(2).strip(), 'lines': []}
            subs.append(cur)
        elif cur is not None:
            cur['lines'].append(ln)
        else:
            pre.append(ln)
    return pre, subs

def lines_between(lines, start_pat, end_pat=None):
    out = []; on = False
    for ln in lines:
        if re.search(start_pat, ln): on = True; continue
        if on and end_pat and re.search(end_pat, ln): break
        if on: out.append(ln)
    return out

def parse_stations(lines):
    sts = []; cur = None
    for ln in lines:
        m = re.match(r'^【第 (\d+) 站】(.*)$', ln)
        if m:
            cur = {'n': int(m.group(1)), 'title': m.group(2).strip(), 'body': []}
            sts.append(cur)
        elif cur is not None:
            cur['body'].append(ln)
    return sts

def parse_rooms(lines):
    groups = {'1F': [], '2F': []}; floor = None; cur = None; last = None
    for ln in lines:
        st = ln.strip()
        if not st or DECOR.match(st): continue
        if st == '1F：': floor = '1F'; continue
        if st == '2F：': floor = '2F'; continue
        if st.startswith('（'): continue
        m = re.match(r'^([12][A-P]) (.*)$', ln.rstrip())
        if m and not ln.startswith(' '):
            cur = {'title': m.group(1) + ' ' + m.group(2), 'enemy': '', 'mech': '', 'door': ''}
            groups[floor].append(cur); last = None; continue
        m = re.match(r'^\s+(敌人|机关/道具|门)：(.*)$', ln.rstrip())
        if m and cur is not None:
            last = {'敌人': 'enemy', '机关/道具': 'mech', '门': 'door'}[m.group(1)]
            cur[last] = m.group(2).strip(); continue
        if cur is not None and last:
            cur[last] = join_cn(cur[last], st)
    return groups

def room_cell(title):
    m = re.match(r'^([12][A-P]) (.*?)（(.*?)）$', title)
    if m:
        return '%s %s\n%s' % (m.group(1), m.group(3), m.group(2))
    return title

def parse_numbered(lines):
    items = []; cur = None
    for ln in lines:
        if not ln.strip() or DECOR.match(ln.strip()): continue
        m = re.match(r'^(\d+)\.\s+(.*)$', ln.rstrip())
        if m and not ln.startswith(' '):
            cur = {'n': int(m.group(1)), 'text': m.group(2).strip()}; items.append(cur)
        elif cur is not None:
            cur['text'] = join_cn(cur['text'], ln.strip())
    return items

# ============================================================================
#  Build document
# ============================================================================
def build():
    raw, front, secs = load_sections()
    b = Builder()
    doc = b.doc

    # ---------------- COVER ----------------
    for _ in range(2):
        p = b.p('', after=0); p.paragraph_format.line_spacing = 1.0
    r = b.rich([('HUNTRESS: ECHOES FROM THE WELL', True, GOLD), ('  ·  CHAPTER III', False, GREY)], size=10.5, after=10)
    r.paragraph_format.space_before = Pt(6)
    # letter-spacing-ish via runs
    b.p('第三章 · 镜宫', size=40, bold=True, color=NAVY, before=6, after=2, line=1.05)
    b.p('大白话流程攻略（图文版）', size=22, bold=True, color=TEAL, before=2, after=8)
    line = b.p('', after=6); add_bottom_border(line, color='D5B36A', sz=18, space=3)
    b.p('从 1A 巨镜到 2F 镜之布莱萨：21 间房 · 关键道具 · 门锁机关 · Boss 数值 · 全实机配图', size=12.5, color=GREY, after=14)
    b.image(os.path.join(ART, 'cover_strip.png'), width_cm=17.0, caption=None, keep=False)
    b.caption('实机画面（左 → 右）：1A 巨镜（红眼）/ 1D 镜骷髅伏击 / 2F 镜之布莱萨', size=8.5, after=14)

    meta_rows = [
        ('适用版本', 'v1.3.1 发布版 + 1A/1B 改版（v1.3.2-dev；存档 v10）', '整理日期', '2026-12-26'),
        ('文档类型', 'TXT 转 Word · 图文流程攻略', '配图', '实机 800×600 截图 + 1F / 2F 结构总览图'),
        ('数据依据', 'v1.3.2-dev 工作树（ch3_rooms.h、ch3_mirror.h、ch3_crystal.h、ch3_glass_palace*、ch3_map.h）', '开发版默认存档', 'saves/n35_ch3_start.sav（迷宫门口）'),
    ]
    t = doc.add_table(rows=3, cols=4); t.alignment = WD_TABLE_ALIGNMENT.CENTER
    set_table_fixed(t, [2.7, 5.8, 2.9, 5.6])
    set_table_borders(t, sz=0, color='FFFFFF')
    for ri, row in enumerate(meta_rows):
        for ci, val in enumerate(row):
            c = t.cell(ri, ci)
            set_cell_borders(c, top=None, bottom=None, left=None, right=None)
            set_cell_margins(c, top=55, bottom=55, left=100, right=80)
            set_cell_shading(c, 'F1F6FA' if ci % 2 == 0 else 'FFFFFF')
            pp = c.paragraphs[0]; pp.paragraph_format.space_after = Pt(0); pp.paragraph_format.line_spacing = 1.1
            r = pp.add_run(val); set_run_font(r, size=8.6, bold=(ci % 2 == 0), color=(NAVY if ci % 2 == 0 else DARK))
    b.p('', after=2)
    b.p('依据当前 v1.3.2-dev 工作树代码与 v1.3.2 QA 实机画面整理（1A/1B 为 2026-12 改版，其余房间同 v1.3.1）· 若与代码 / 测试不一致以当前代码与测试为准', size=8.2, color=GREY, align=WD_ALIGN_PARAGRAPH.CENTER, before=8)
    b.p('存档：写盘保留隐藏 .bak 备份；主存档损坏会自动回退备份并提示 LOADED FROM BACKUP（旧版 v9 及更早仍不兼容）。无障碍：OPTIONS 的 REDUCE SHAKE / REDUCE FLASH 默认关闭，只减弱画面震动 / 白闪。', size=8.0, color=GREY, align=WD_ALIGN_PARAGRAPH.CENTER, before=2, after=2)
    doc.add_page_break()

    # ---------------- 写在前面 ----------------
    b.h1('写在前面', page_break=False)
    b.p('本文是《第三章 · 镜宫》的大白话流程攻略：从 1A 门槛一路讲到 2F 镜之布莱萨与结局。全书按 23 站主线展开，每一站都配实机截图；另附一楼（1F）与二楼（2F）两张地图总览，以及 21 间房速查、道具 / 门锁 / 敌人 / Boss 数值和常见卡关。', size=10.5, after=6)
    b.p('这是一份「照着走就能通关」的文档：第一次玩可以按第二节一路读下去；卡住了直接翻第七节；需要查数字时用第四、五、六节。', size=10.5, after=6)

    # 使用说明 table
    info_rows = [
        ('适用版本', 'v1.3.1 发布版 + 1A/1B 改版（v1.3.2-dev 工作树，2026-12-26 修订；存档 v10 / SAVE_GAME_VERSION 10302；1A/1B 为 2026-12 新机制，其余同 v1.3.1）'),
        ('阅读对象', '第一次玩、想弄明白"这一关到底怎么走"的玩家；也方便策划 / 测试查漏'),
        ('数据依据', 'ch3_rooms.h、ch3_mirror.h、ch3_crystal.h、ch3_glass_palace.h / _explore.inc / _boss.inc、ch3_types.h、ch3_map.h；docs/CH3_1A_1B_REDESIGN.md 与 CH3_* 文档；v1.3.2 QA 截图'),
        ('配图来源', 'art/readme/v1.3.2_ch3/shots/ 实机 800×600 截图（235 张巡检帧中精选；1A/1B 为新版实机，其余房间同 v1.3.1）；地图为 art/readme/ch3_walkthrough/map_1F.png、map_2F.png（按 ch3_rooms.h / ch3_map.h 布局绘制）'),
        ('开发版默认存档', 'saves/n35_ch3_start.sav（1A 入口；主菜单 → LOAD GAME → BROWSE FILE；发行版不预置默认存档）'),
    ]
    t = doc.add_table(rows=len(info_rows), cols=2); t.alignment = WD_TABLE_ALIGNMENT.CENTER
    set_table_fixed(t, [3.0, 14.0]); set_table_borders(t, sz=0, color='FFFFFF')
    for ri, (k, v) in enumerate(info_rows):
        c0, c1 = t.cell(ri, 0), t.cell(ri, 1)
        for c in (c0, c1):
            set_cell_borders(c, top=None, bottom=None, left=None, right=None)
            set_cell_margins(c, top=55, bottom=55, left=100, right=90)
        set_cell_shading(c0, 'F1F6FA')
        p0 = c0.paragraphs[0]; p0.paragraph_format.space_after = Pt(0)
        r = p0.add_run(k); set_run_font(r, size=9.0, bold=True, color=NAVY)
        p1 = c1.paragraphs[0]; p1.paragraph_format.space_after = Pt(0); p1.paragraph_format.line_spacing = 1.22
        r = p1.add_run(v); set_run_font(r, size=9.0, color=DARK)
    b.p('', after=2)

    b.h3('怎么用这份文档')
    for s_ in [
        '第一次玩：先看「地图总览」两张图建立空间感，再从「二、主线一条龙」第 1 站读到第 23 站。',
        '每站结构统一：怎么来的 / 这里有什么 / 要做的事 / 打开了什么 / 拿到什么 / 要注意；配图为对应房间的实机画面。',
        '卡住了：翻「七、常见卡关点 / 容易误会的地方」（25 条），多数卡关都在里面。',
        '速查：三、21 间房速查；四、道具 / 钥匙 / 门锁（含 27 对门）；五、敌人 / 机关数值；六、Boss 专章。',
        '地图与门对编号：地图上的圈内数字 = 门对编号，与 4.3 门对总表一致；★ = 推荐 / 必拿道具。',
        'Word 导航：视图 → 导航窗格，可按标题直接跳转；目录页列有全部章节与 23 站一览。',
    ]:
        b.bullet(s_, size=10.0)

    b.callout('关键澄清：本关没有"两间房同时踩机关"的设计', [
        ('p', '你或许会以为需要两间房同时解锁才能触发什么——本关没有这种"双房间同时操作"的机关。真正需要"两处都完成"的，是下面前几组先后关系：'),
        ('bullet', '两把小钥匙（1M、1O 各一把）→ 两扇小钥匙门：1C↔1L（近路）与 1O↔2A（上 2F 的必经门）；两把钥匙通用。'),
        ('bullet', '1D 同一个房间有两个开关：西开关同时开 1D↔1H 的上下两扇门（7+8）；东开关同时开 1D↔1E 的上下两扇门（9+10）。'),
        ('bullet', '2B 踩对正确砖 → 开 2B↔2C；2C 踩对正确砖 → 开 2C↔2D；两间房各解一个谜题，顺序不能反。'),
        ('bullet', '2D 清场 → 开 2D↔2E；2E 清场 → 开 2E↔2F；两个房间都要清场才能见到 Boss。'),
        ('bullet', '1N 先清场、再踩地砖 → 大钥匙箱才落下；1D 先用大钥匙触发并清掉 4 只镜骷髅 → 大宝箱才开。都是"先 A 后 B"。'),
    ], accent='D5B36A', fill='FFFBF2')

    b.callout('一句话流程', [
        ('p', '1A 靠近中央巨镜按 Shift 触发演出、点亮北门 → 1B 用 Space 把左右两枚水晶20 各打满 20 发、充盈水晶8 点亮北门 → 1C 绕滚球去 1D → 1D 东侧罐下开关打开去 1E 的门 → 1E→1F 踩中间罐下开关 → 1G 拿宫殿地图 → 回 1E→1D 踩西侧开关 → 1H→1J 清伏击 → 1K 拿罗盘 → 1L 踩地砖→1M 拿小钥匙 → 回 1L 开 1C 小钥匙门 → 1C→1N 清场踩砖拿大钥匙 → 1N→1H→1D 用大钥匙打 4 只镜骷髅、开大宝箱拿棱镜炮 → 1D→1O 打金镜卫拿第二把小钥匙（可选去 1P 拿碎片 3）→ 1O 用小钥匙开 2A 门 → 2A 踩西南罐下开关 → 2B 引开/打死守南砖的镜卫、踩正确砖 → 2C 踩左上正确砖 → 2D 用棱镜炮清场 → 2E 用棱镜炮清场 → 2F 打镜之布莱萨（5 发）→ 19 秒过场 → 5 页收束旁白 → MISSION COMPLETE。'),
    ], accent='5CC2B4', fill='F2FBF8', title_color=TEAL)

    b.callout('想直接到迷宫门口（开发版默认存档）', [
        ('p', '读档 saves/n35_ch3_start.sav（主菜单 → LOAD GAME → BROWSE FILE...）。开场旁白和醒来演出已经跳过，你直接站在 1A THE THRESHOLD 入口：6 心、无道具、所有门锁初始状态，中央巨镜待互动、1B 双水晶未充能（存档 v10）。'),
        ('note', '发行版不预置默认存档；如需在槽位里直接看到，可按 saves/NODES_README.txt 把它复制成 slotN.sav。本文档的 n35 节点由 ./shooter --mknodes 生成，n01–n34 为 Ch1/Ch2 节点。'),
    ], accent='7C9DB5', fill='F4F7FA', title_color=NAVY)

    # ---------------- 目录 ----------------
    b.h1('目录', page_break=True)
    toc = [
        ('一、先看这里', '10 条最重要的规则：操作、6 心、钥匙 / 道具、地图 / 罗盘、存档与死亡'),
        ('地图总览', '一楼（1F）与二楼（2F）两张结构总览图：房间、门对编号、机关与关键道具'),
        ('二、主线一条龙', '第 1–23 站逐站图文流程（每站配对应房间实机截图）'),
        ('三、21 间房速查表', '按房间号列出敌人、机关 / 道具、门'),
        ('四、道具、钥匙、门锁总表', '4.1 道具效果 · 4.2 钥匙与门 · 4.3 门对总表（1–27）· 4.4 机关规律'),
        ('五、敌人、机关数值表', '5.1 玩家 · 5.2 小怪 · 5.3 滚球 / 陷阱 / 火盆 / 暗度'),
        ('六、Boss 专章：镜之布莱萨', '6.1 设计 · 6.2 数值 · 6.3 循环 · 6.4 招式 · 6.5 打法 · 6.6 击破与过场'),
        ('七、常见卡关点', '25 条容易误会 / 卡住的地方'),
        ('八、可选内容与全收集', '4 碎片、地图 / 罗盘、1P、火盆、传心砖与最省路走法'),
        ('九、坐标速查', '开发 / 查漏用：房间、开关、地砖、宝箱、Boss 坐标'),
        ('十、资料来源与校验', '代码 / 文档 / 测试依据与生成说明'),
    ]
    t = doc.add_table(rows=len(toc), cols=2); t.alignment = WD_TABLE_ALIGNMENT.CENTER
    set_table_fixed(t, [5.4, 11.6]); set_table_borders(t, sz=0, color='FFFFFF')
    for ri, (k, v) in enumerate(toc):
        c0, c1 = t.cell(ri, 0), t.cell(ri, 1)
        for c in (c0, c1):
            set_cell_borders(c, top=None, bottom=None, left=None, right=None)
            set_cell_margins(c, top=70, bottom=70, left=100, right=80)
            set_cell_shading(c, 'F5F9FC' if ri % 2 == 0 else 'FFFFFF')
        p0 = c0.paragraphs[0]; p0.paragraph_format.space_after = Pt(0)
        r = p0.add_run(k); set_run_font(r, size=10.2, bold=True, color=NAVY)
        p1 = c1.paragraphs[0]; p1.paragraph_format.space_after = Pt(0); p1.paragraph_format.line_spacing = 1.18
        r = p1.add_run(v); set_run_font(r, size=9.2, color=GREY)
    b.p('', after=2)
    b.h2('主线 23 站一览')
    sts_all = parse_stations(secs['二'][1])
    half = (len(sts_all) + 1) // 2
    rows = []
    for i in range(half):
        left = sts_all[i]; right = sts_all[i + half] if i + half < len(sts_all) else None
        rows.append(('第 %d 站｜%s' % (left['n'], STATION_SHORT[left['n']]),
                     ('第 %d 站｜%s' % (right['n'], STATION_SHORT[right['n']])) if right else ''))
    t = doc.add_table(rows=len(rows), cols=2); t.alignment = WD_TABLE_ALIGNMENT.CENTER
    set_table_fixed(t, [8.5, 8.5]); set_table_borders(t, sz=0, color='FFFFFF')
    for ri, (a, c_) in enumerate(rows):
        for ci, val in enumerate((a, c_)):
            c = t.cell(ri, ci)
            set_cell_borders(c, top=None, bottom=None, left=None, right=None)
            set_cell_margins(c, top=62, bottom=62, left=100, right=80)
            set_cell_shading(c, 'F5F9FC' if ri % 2 == 0 else 'FFFFFF')
            pp = c.paragraphs[0]; pp.paragraph_format.space_after = Pt(0)
            r = pp.add_run(val); set_run_font(r, size=9.4, color=DARK)
    b.p('提示：目录不显示页码；在 Word 中可用「视图 → 导航窗格」按标题跳转，或按 Ctrl/⌘+F 搜索房间号 / 关键词。', size=8.8, color=GREY, before=6)

    # ---------------- 地图总览 ----------------
    b.h1('地图总览：一楼（1F）与二楼（2F）', page_break=True)
    b.p('两张图都按游戏内地图的同一套 21 房布局绘制（1F 15 间 + 2F 6 间；无 1I）。圈内数字 = 门对编号，与 4.3 门对总表一致；颜色 / 线型表示门锁类型；房间底色表示起点、关键道具、清场或 Boss 房。', size=10.2, after=3)
    for s_ in [
        '实线青绿 = 常开；橙色虚线 = 机关门（打碎罐子 / 踩砖后开）；亮绿 = 能量门（1A 巨镜 / 1B 双水晶点亮）或进 2F 门（小钥匙）；金色 = 小钥匙门；橙金粗线 = 大钥匙门；紫色箭头 = 单向镜缝；玫红 = 伏击 / 清场门。',
        '房间备注里的坐标是开关 / 地砖 / 宝箱 / 敌人的像素位置（1A/1B 为巨镜与水晶位置，见第 1/2 站）；门对编号 5、17、22 分别对应小钥匙、大钥匙、上楼门。',
        '★ = 推荐 / 必拿道具；未标★的碎片房（1C 碎片 0、1P 碎片 3）为可选，不卡主线。',
        '2F 只有一条路：2A→2B→2C→2D→2E→2F；唯一入口是 1F 的 1O 西门（小钥匙门 22）。',
    ]:
        b.bullet(s_, size=9.8)

    b.h2('一楼（1F LOWER PALACE）：15 间房', page_break=False)
    b.image(os.path.join(ART, 'map_1F.png'), width_cm=16.8, caption='一楼（1F）结构总览：15 间房、22 对门（门对 1–22）与关键道具；1A 巨镜 / 1B 双水晶为能量门；推荐主线见底部', keep=False)
    b.p('1F 结构要点：1A 起点在中央最下方（中央巨镜，按 Shift 演出点亮北门）；1B 玻璃桥在 1A 正上方（左右水晶20 → 中央水晶8 → 北门）；1D 是东西两向的十字路口（西开 1H、东开 1E）；1G（地图）与 1K（罗盘）在右上方与左上角；1M 小钥匙在右侧，1N 大钥匙在左中，1O 小钥匙与上楼口在左上。反复进出 1D / 1E / 1H 是正常的。', size=9.8, before=2, after=6)

    b.h2('二楼（2F UPPER PALACE）：6 间房', page_break=True)
    b.image(os.path.join(ART, 'map_2F.png'), width_cm=16.8, caption='二楼（2F）结构总览：6 间房、门对 23–27 与 Boss 房；唯一入口为 1O 西门（小钥匙 22）', keep=False)
    b.p('2F 结构要点：从 1O 西门用一把小钥匙进入 2A，之后单线推进；2A→2B→2C 是三段机关，2D→2E 是两段清场，2F 是 Boss 房。进 2F 后南门封死、地图 / 罗盘禁用；Boss 战死亡只重打 Boss，不用重跑迷宫。', size=9.8, before=2, after=6)

    # ---------------- 一、先看这里 ----------------
    b.h1('先看这里：10 条最重要的规则', number='一、')
    body = secs['一'][1]
    rules = []; cur = None
    for ln in body:
        m = re.match(r'^(\d+)\.\s+(.*)$', ln.rstrip())
        if m and not ln.startswith(' '):
            cur = {'n': int(m.group(1)), 'title': m.group(2).strip(), 'lines': []}; rules.append(cur)
        elif cur is not None:
            cur['lines'].append(ln)
    for r_ in rules:
        b.h3('%d. %s' % (r_['n'], r_['title']))
        render_blocks(b, parse_blocks(r_['lines']), size=10.3)

    # ---------------- 二、主线一条龙 ----------------
    b.h1('主线一条龙（照着走就能通关）', number='二、', page_break=False)
    b.p('路线总览：推荐第一次玩照下面这条走；会经过 20 间房（1P 可选），加上 1P 就是全 21 间。反复进出 1D / 1E / 1H 是正常的。', size=10.2, after=3)
    b.callout('路线总览｜1A → 2F', [
        ('p', '1A → 1B → 1C → 1D → 1E → 1F → 1G → 1E → 1D → 1H → 1J → 1K → 1H → 1D → 1E → 1L → 1M → 1L → 1C → 1N → 1H → 1D → 1O →（1P 可选）→ 2A → 2B → 2C → 2D → 2E → 2F。'),
        ('note', '读图方式：每一站先说"怎么来的 / 这里有什么"，再列"要做的事"，最后写"打开了什么 / 拿到什么 / 要注意"。配图为对应房间的实机画面；地图总览见前一节。'),
    ], accent='D5B36A', fill='FFFBF2', title_color=NAVY)
    sts = sts_all
    for st in sts:
        b.h2('第 %d 站｜%s' % (st['n'], st['title']))
        imgs = STATION_IMAGES.get(st['n'], [])
        if len(imgs) == 1:
            b.image(os.path.join(SHOTS, imgs[0][0]), width_cm=15.3, caption=imgs[0][1])
        elif len(imgs) >= 2:
            b.two_images([(os.path.join(SHOTS, p_), cap) for p_, cap in imgs[:2]], width_cm=7.45)
        render_blocks(b, parse_blocks(st['body']), size=10.3)

    # ---------------- 三、21 间房速查表 ----------------
    b.h1('21 间房速查表（按房间号）', number='三、')
    b.p('"敌人"只列会主动挡路 / 需要处理的；虚镜灵单列。门对编号见 4.3 门对总表；各房实机图见第二节对应站点。', size=9.8, after=4)
    rooms = parse_rooms(secs['三'][1])
    for fl, label in (('1F', '一楼（1F）· 15 间房'), ('2F', '二楼（2F）· 6 间房')):
        b.h2(label)
        rows = []; fills = {}
        for i, r_ in enumerate(rooms[fl]):
            rows.append((room_cell(r_['title']), r_['enemy'], r_['mech'], r_['door']))
            if r_['title'].startswith('1P'): fills[i] = 'FFFBF0'
            if r_['title'].startswith('2F'): fills[i] = 'FDF1F4'
            elif i % 2 == 1: fills[i] = 'F7FAFC'
        b.table_caption('表 3-%d｜%s：房间 / 敌人 / 机关·道具 / 门' % (1 if fl == '1F' else 2, label))
        b.table(['房间', '敌人', '机关 / 道具', '门'], rows, [2.7, 3.5, 5.2, 5.6], font_size=8.5,
                row_fills=fills, aligns=['l', 'l', 'l', 'l'], cant_split=False)

    # ---------------- 四、道具、钥匙、门锁总表 ----------------
    b.h1('道具、钥匙、门锁总表', number='四、')
    pre, subs = split_subsections(secs['四'][1])
    for sub in subs:
        b.h2('%s %s' % (sub['num'], sub['title']))
        if sub['num'] == '4.1':
            b.table_caption('表 4-1｜道具效果表（位置、取得方式与效果）')
            fills = {i: 'FFFBF0' for i in range(11)}
            fills[0] = fills[1] = 'FFFDF6'; fills[4] = 'FFF8E8'; fills[5] = 'FFF6DE'; fills[10] = 'FFFFFF'
            b.table(['道具', '位置', '取得方式', '效果 / 用途'], [list(r_) for r_ in ITEM_ROWS],
                    [2.75, 3.35, 3.45, 7.45], font_size=8.5, row_fills=fills,
                    aligns=['l', 'l', 'l', 'l'], merge_col=(3, 6, 9), cant_split=False)
        elif sub['num'] == '4.2':
            render_blocks(b, parse_blocks(sub['lines']), size=10.2)
        elif sub['num'] == '4.3':
            b.table_caption('表 4-3｜门对总表（编号 1–27；19 号保留未用）')
            fills = {}
            for i, row in enumerate(DOOR_ROWS):
                typ = row[2]
                if typ == '小钥匙': fills[i] = 'FFF4D8'
                elif typ == '大钥匙': fills[i] = 'FFEBC8'
                elif typ == '单向镜缝': fills[i] = 'F5F0FF'
                elif typ == '常开/伏击': fills[i] = 'FDF0F4'
                elif typ == '机关封印': fills[i] = 'FFF9EE'
                elif typ == '—': fills[i] = 'F0F2F5'
                elif i % 2 == 1: fills[i] = 'F7FAFC'
            b.table(['门对', '连接', '类型', '怎么开 / 备注'], [list(r_) for r_ in DOOR_ROWS],
                    [1.05, 3.55, 2.15, 10.25], font_size=8.5, row_fills=fills,
                    aligns=['c', 'l', 'c', 'l'], bold_first_col=True, cant_split=False)
            b.p('注：7/8 与 9/10 是 1D 同侧上下两扇门，由同一个开关开启；8 号与 10 号在 1H / 1E 一侧恒开，可从 1H / 1E 回 1D 下层。15 号 1H 侧不可通行（只能 1K→1H）。', size=8.6, color=GREY, before=1, after=4)
        elif sub['num'] == '4.4':
            render_blocks(b, parse_blocks(sub['lines']), size=10.2)

    # ---------------- 五、敌人、机关数值表 ----------------
    b.h1('敌人、机关数值表', number='五、')
    pre, subs = split_subsections(secs['五'][1])
    for sub in subs:
        b.h2('%s %s' % (sub['num'], sub['title']))
        if sub['num'] == '5.1' or sub['num'] == '5.3':
            render_blocks(b, parse_blocks(sub['lines']), size=10.2)
        elif sub['num'] == '5.2':
            b.table_caption('表 5-2｜小怪数值表（血量 / 接触伤害 / 行为与攻击）')
            fills = {3: 'FDF1F4', 4: 'F7F9FB'}
            b.table(['敌人', '血量', '接触伤害', '行为 / 攻击（数值）'], [list(r_) for r_ in ENEMY_ROWS],
                    [2.75, 1.1, 1.55, 11.6], font_size=8.7, row_fills=fills,
                    aligns=['l', 'c', 'c', 'l'], bold_first_col=True)

    # ---------------- 六、Boss 专章 ----------------
    b.h1('Boss 专章：镜之布莱萨（MIRROR BRYSSA）', number='六、')
    pre, subs = split_subsections(secs['六'][1])
    for sub in subs:
        b.h2('%s %s' % (sub['num'], sub['title']))
        if sub['num'] in ('6.1',):
            render_blocks(b, parse_blocks(sub['lines']), size=10.2)
            b.image(os.path.join(SHOTS, 'boss_phaseI.png'), width_cm=15.0, caption='P1 战斗：黑玻璃镜厅、大镜与镜弹扇（MIRROR FAN）')
        elif sub['num'] == '6.2':
            render_blocks(b, parse_blocks(sub['lines']), size=10.2)
        elif sub['num'] == '6.3':
            b.table_caption('表 6-3｜三阶段攻击循环总表')
            b.table(['阶段', '血量（进入条件）', '攻击循环（反复）', '循环间隔'], [list(r_) for r_ in BOSS_CYCLE_ROWS],
                    [1.3, 3.2, 7.2, 5.3], font_size=9.0,
                    row_fills={0: 'F7FAFC', 1: 'F3F8FC', 2: 'FDF1F4'}, aligns=['c', 'c', 'c', 'c'], bold_first_col=True)
            b.p('注：每轮攻击计时到 0 时按上表循环选下一招；激光从预警开始到结束约占一轮的大部分时间。P2 / P3 在阶段转场结束后立刻生成 ECHO 分身。', size=8.8, color=GREY, before=1, after=4)
            b.two_images([(os.path.join(SHOTS, 'boss_phaseII.png'), 'P2：2 只 ECHO 镜分身 + 镜片环（SHARD RING）'),
                          (os.path.join(SHOTS, 'boss_laser.png'), '镜光扫射 ACTIVE：白紫光束与地面灼痕')], width_cm=7.45)
        elif sub['num'] == '6.4':
            render_blocks(b, parse_blocks(sub['lines'], nested=True), size=10.2)
        elif sub['num'] == '6.5':
            render_blocks(b, parse_blocks(sub['lines']), size=10.2)
        elif sub['num'] == '6.6':
            render_6_6(b)

    # ---------------- 七、常见卡关点 ----------------
    b.h1('常见卡关点 / 容易误会的地方', number='七、')
    items = parse_numbered(secs['七'][1])
    for it in items:
        par = doc.add_paragraph()
        pf = par.paragraph_format
        pf.left_indent = Cm(0.82); pf.first_line_indent = Cm(-0.82)
        pf.space_before = Pt(1.5); pf.space_after = Pt(4); pf.line_spacing = 1.3
        num = '%2d.' % it['n']
        r = par.add_run(num + '  '); set_run_font(r, size=10.2, bold=True, color=GOLD)
        r = par.add_run(it['text']); set_run_font(r, size=10.2, color=DARK)

    # ---------------- 八、可选内容 ----------------
    b.h1('可选内容与全收集', number='八、')
    blocks8 = parse_blocks(secs['八'][1])
    for blk in blocks8:
        render_blocks(b, [blk], size=10.2)
        if blk['kind'] == 'bullet' and blk['text'].startswith('1P：'):
            b.image(os.path.join(SHOTS, 'room_1P_shard.png'), width_cm=14.6, caption='1P 光之宝库：基座下的碎片 3（400,326）；两只虚镜灵打不死，可直接走过去捡')

    # ---------------- 九、坐标速查 ----------------
    b.h1('坐标速查（开发 / 查漏用；普通玩家可跳过）', number='九、')
    render_blocks(b, parse_blocks(secs['九'][1]), size=9.6)

    # ---------------- 十、资料来源与校验 ----------------
    b.h1('资料来源与校验', number='十、')
    blocks10 = [x for x in parse_blocks(secs['十'][1]) if x.get('text', '').strip() != '（全文完）']
    render_blocks(b, blocks10, size=9.9)
    b.p('（全文完）', size=10, color=GREY, align=WD_ALIGN_PARAGRAPH.CENTER, before=12, after=4)
    b.p('图文版由 docs/第三章镜宫流程_大白话.txt 转换生成；1A/1B 配图为 v1.3.2 QA 实机帧（其余房间同 v1.3.1），地图与生成脚本见 art/readme/ch3_walkthrough/。', size=8.3, color=GREY, align=WD_ALIGN_PARAGRAPH.CENTER, after=0)

    doc.save(OUT)
    print('saved', OUT)

def render_6_6(b):
    b.bullet('击破瞬间：白闪 / 震屏；120 帧（2.0 秒）镜面碎裂——镜面裂纹扩散 → 镜之布莱萨消散 → 白闪 → 进入 1140 帧过场。', size=10.0)
    b.bullet('之后 1140 帧（19.0 秒）过场（PH_ENDING）：从倒影消散到白线、伸手、镜面合拢，最后白场 / 余晖 / 黑场。', size=10.0)
    b.table_caption('表 6-4｜PH_ENDING 时间轴（1140 帧 = 19.0 秒）')
    b.table(['帧段', '画面内容'], [list(r_) for r_ in CUT_TIMELINE], [2.4, 14.6], font_size=8.9,
            row_fills={i: ('F7FAFC' if i % 2 else 'FFFFFF') for i in range(len(CUT_TIMELINE))},
            aligns=['c', 'l'], bold_first_col=True)
    b.table_caption('表 6-5｜过场 6 条字幕（帧段 / 秒 / 说话人 / 英文原文 / 中文意思）')
    b.table(['帧段', '秒', '说话人', '英文原文', '中文意思'], [list(r_) for r_ in CUT_SUBS],
            [1.65, 2.05, 2.6, 6.2, 4.5], font_size=8.5,
            row_fills={i: ('F7FAFC' if i % 2 else 'FFFFFF') for i in range(len(CUT_SUBS))},
            aligns=['c', 'c', 'c', 'l', 'l'], bold_first_col=True)
    b.p('752–1140 帧（12.53–19.0 秒）：无字幕；白场 / 余晖 / 淡出黑场。', size=8.8, color=GREY, before=1, after=4)
    b.two_images([(os.path.join(SHOTS, 'cut_0760_beat4_reach.png'), '过场 beat 4：Bryssa 伸手，两只手几乎碰到'),
                  (os.path.join(SHOTS, 'cut_0820_beat5_shatter.png'), '过场 beat 5：镜面合拢 / 碎裂，白场')], width_cm=7.45)
    b.h3('过场结束：5 页收束旁白')
    for i, (en, zh) in enumerate(CLOSING_PAGES, 1):
        b.rich([('%d)  ' % i, True, GOLD), (en, False, DARK)], size=9.9, indent_cm=0.35, before=2, after=0)
        b.p('      ' + zh, size=9.2, color=GREY, indent_cm=0.8, after=3)
    b.rich([('→ ', True, TEAL), ('MISSION COMPLETE → NEXT → 第四章开场（Ch4 从外部救援接上）。', True, NAVY)], size=10.2, before=4, after=4)
    b.p('注：Ch3 开场 12 页旁白（标题 + 7 页 Ch2 收尾 + 4 页 Ch3 开场）自 v1.2.31 起逐字未改；Ch3 收束 5 页是 v1.3.0 改写，为了和 Ch4 的 "The comms array came home. / Bryssa did not." 对齐（Ch3 是镜内视角，Ch4 才是外部救援）。', size=9.0, color=GREY, before=2, after=2)

if __name__ == '__main__':
    if os.path.exists(OUT) and os.environ.get('HUNTRESS_WALKTHROUGH_DOCX_REBUILD') != '1':
        print('FROZEN: %s is a read-only deliverable; refusing to overwrite.' % OUT)
        print('        Set HUNTRESS_WALKTHROUGH_DOCX_REBUILD=1 only if the user explicitly asks to rebuild it.')
        sys.exit(0)
    build()
