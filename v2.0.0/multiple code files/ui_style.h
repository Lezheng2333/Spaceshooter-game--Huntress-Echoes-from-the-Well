#pragma once

// ============================================================================
// ui_style.h — shared HUNTRESS UI language ("cold terminal, warm signal")
//
//   One visual system for every menu, overlay and HUD across Ch1–Ch4:
//     · ink-glass panels + cold steel hairlines + ice-white pixel titles
//     · AMBER champagne = selection / focus / interactive / ready
//     · MINT green      = enabled / success / energy (same green as Ch2)
//     · CYAN            = information / navigation
//     · CRIMSON         = danger / failure / locked hazard
//   Decoration stays geometric and sparse: one hairline, corner brackets,
//   a small diamond/status dot — no extra text, no rainbow accents.
//
//   This header is additive: legacy UIRenderer / ArtFX helpers stay valid.
// ============================================================================

#include <SDL.h>
#include <cstring>
#include <algorithm>

#include "art_fx.h"
#include "constants.h"
#include "font.h"

namespace uistyle {

struct C { int r, g, b; };

static const C INK       = {5, 8, 13};
static const C VOID      = {7, 11, 18};
static const C PANEL     = {9, 15, 23};
static const C PANEL_HI  = {15, 25, 37};
static const C LINE      = {78, 99, 118};
static const C LINE_HI   = {150, 176, 196};
static const C TEXT      = {228, 240, 248};
static const C TEXT_HI   = {246, 252, 255};
static const C DIM       = {142, 162, 178};
static const C FAINT     = {88, 108, 124};
static const C AMBER     = {246, 198, 124};
static const C AMBER_HI  = {255, 238, 200};
static const C AMBER_LO  = {126, 88, 44};
static const C MINT      = {112, 226, 174};
static const C MINT_HI   = {196, 255, 220};
static const C CYAN      = {112, 204, 222};
static const C CYAN_HI   = {198, 236, 244};
static const C DANGER    = {232, 92, 104};
static const C DANGER_HI = {255, 150, 156};
static const C VIOLET    = {140, 118, 206};

static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static inline void set(SDL_Renderer* r, const C& c, int a = 255) {
    if (!r) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(c.r, 0, 255), (Uint8)clampi(c.g, 0, 255),
                           (Uint8)clampi(c.b, 0, 255), (Uint8)clampi(a, 0, 255));
}

static inline void fill(SDL_Renderer* r, int x, int y, int w, int h, const C& c, int a = 255) {
    if (!r || w <= 0 || h <= 0 || a <= 0) return;
    set(r, c, a);
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderFillRect(r, &rr);
}

static inline void line(SDL_Renderer* r, int x0, int y0, int x1, int y1, const C& c, int a = 255) {
    if (!r || a <= 0) return;
    set(r, c, a);
    SDL_RenderDrawLine(r, x0, y0, x1, y1);
}

static inline void box(SDL_Renderer* r, int x, int y, int w, int h, const C& c, int a = 255) {
    if (!r || w <= 0 || h <= 0 || a <= 0) return;
    set(r, c, a);
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderDrawRect(r, &rr);
}

// Cut-corner glass panel.  accent controls the hairline + faint top tint only;
// the body stays dark ink so text remains the brightest thing on screen.
static inline void panel(SDL_Renderer* r, int x, int y, int w, int h,
                         const C& accent = LINE, int alpha = 245) {
    if (!r || w <= 8 || h <= 8 || alpha <= 0) return;
    ArtFX::techPanel(r, x, y, w, h, INK.r, INK.g, INK.b, accent.r, accent.g, accent.b, alpha);
}

// Focus / selected row: amber hairline + warm glass + short left tick.
// Slightly inset brackets make the row read as the active control.
static inline void selection(SDL_Renderer* r, int x, int y, int w, int h, int alpha = 255) {
    if (!r || w <= 0 || h <= 0 || alpha <= 0) return;
    ArtFX::techPanel(r, x, y, w, h, 16, 14, 13, AMBER.r, AMBER.g, AMBER.b, alpha);
    fill(r, x + 3, y + 6, 2, h - 12, AMBER_HI, (int)(235 * alpha / 255));
    ArtFX::bracket(r, x - 2, y - 2, w + 4, h + 4, 8, AMBER.r, AMBER.g, AMBER.b, 140 * alpha / 255);
}

// Thin horizontal rule with a small centre diamond.
static inline void rule(SDL_Renderer* r, int cx, int y, int halfW, const C& c = LINE, int alpha = 140, bool diamondMark = true) {
    if (!r || halfW <= 0 || alpha <= 0) return;
    if (diamondMark) {
        line(r, cx - halfW, y, cx - 9, y, c, alpha);
        line(r, cx + 9, y, cx + halfW, y, c, alpha);
        SDL_Point dia[4] = {{cx, y - 4}, {cx + 4, y}, {cx, y + 4}, {cx - 4, y}};
        set(r, AMBER, alpha);
        SDL_RenderDrawLines(r, dia, 4);
        SDL_RenderDrawLine(r, dia[3].x, dia[3].y, dia[0].x, dia[0].y);
    } else {
        line(r, cx - halfW, y, cx + halfW, y, c, alpha);
    }
}

static inline void title(SDL_Renderer* r, const Font& font, const char* text, int y, int scale = 4,
                         const C& col = TEXT_HI, int cx = CENTER_X) {
    if (!r || !text || !text[0]) return;
    int w = (int)std::strlen(text) * 6 * scale;
    int x = cx - w / 2;
    font.drawStringColor(r, text, x + 2, y + 3, scale, 2, 4, 8, 210);
    font.drawStringColor(r, text, x, y, scale, col.r, col.g, col.b, 255);
}

static inline void centered(SDL_Renderer* r, const Font& font, const char* text, int y, int scale,
                            const C& col = TEXT, int alpha = 255, int cx = CENTER_X) {
    if (!r || !text || !text[0]) return;
    int w = (int)std::strlen(text) * 6 * scale;
    font.drawStringColor(r, text, cx - w / 2, y, scale, col.r, col.g, col.b, alpha);
}

// Footer hint line with a faint rule above it (consistent across screens).
static inline void hint(SDL_Renderer* r, const Font& font, const char* text, int y = 548,
                        const C& col = DIM, int alpha = 220, bool withRule = true) {
    if (!r || !text || !text[0]) return;
    int w = (int)std::strlen(text) * 6 * 2;
    if (withRule) {
        int ry = y - 12;
        line(r, 64, ry, CENTER_X - 16, ry, LINE, 70);
        line(r, CENTER_X + 16, ry, WIN_WIDTH - 64, ry, LINE, 70);
        fill(r, CENTER_X - 4, ry - 2, 8, 4, AMBER, 160);
    }
    font.drawStringColor(r, text, CENTER_X - w / 2, y, 2, col.r, col.g, col.b, alpha);
}

// ON/OFF pill: ON = mint (enabled / active), OFF = dim steel.
static inline void togglePill(SDL_Renderer* r, const Font& font, int x, int y, int w, int h,
                              bool on, const char* label, int alpha = 255) {
    if (!r) return;
    const C& ac = on ? MINT : LINE;
    ArtFX::techPanel(r, x, y, w, h, 8, 14, 18, ac.r, ac.g, ac.b, alpha);
    if (on) fill(r, x + 4, y + 4, 2, h - 8, MINT_HI, 220);
    int tw = (int)std::strlen(label) * 6 * 2;
    font.drawStringColor(r, label, x + (w - tw) / 2, y + (h - 14) / 2, 2,
                         on ? 128 : DIM.r, on ? 244 : DIM.g, on ? 184 : DIM.b, (Uint8)alpha);
}

// Corner brackets (cold) used to frame screens / panels.
static inline void frame(SDL_Renderer* r, int x, int y, int w, int h, int len = 22, int alpha = 105) {
    ArtFX::bracket(r, x, y, w, h, len, LINE_HI.r, LINE_HI.g, LINE_HI.b, alpha);
}

// Small status dot with a restrained halo.
static inline void dot(SDL_Renderer* r, int cx, int cy, const C& c, int alpha = 230) {
    if (!r || alpha <= 0) return;
    fill(r, cx - 2, cy - 2, 4, 4, c, alpha);
    if (alpha > 120) fill(r, cx - 1, cy - 3, 2, 1, TEXT_HI, alpha);
}

// Deterministic sparse starfield for static menus (matches Ch2's quiet space).
static inline void starfield(SDL_Renderer* r, int count = 110, int seed = 37) {
    if (!r) return;
    for (int i = 0; i < count; ++i) {
        int x = (int)(ArtFX::hash01(i * seed + 11) * WIN_WIDTH);
        int y = (int)(ArtFX::hash01(i * (seed + 34) + 23) * WIN_HEIGHT);
        int b = 38 + (int)(ArtFX::hash01(i * 13 + 5) * 120);
        set(r, C{b, (int)(b * 1.02), (int)(b * 1.12)}, 170);
        SDL_RenderDrawPoint(r, x, y);
    }
}

// ---- additive helpers (2026-12-26 UI unification; existing API above stays stable) ----

// Vertical gradient fill (one draw call per row; only used for static menu backdrops
// and small HUD panels, never inside per-pixel loops).
static inline void gradientV(SDL_Renderer* r, int x, int y, int w, int h,
                             const C& top, const C& bot, int aTop = 255, int aBot = 255) {
    if (!r || w <= 0 || h <= 0) return;
    if (h == 1) { fill(r, x, y, w, 1, top, aTop); return; }
    for (int i = 0; i < h; ++i) {
        int t = i * 256 / (h - 1);
        int cr = top.r + (bot.r - top.r) * t / 256;
        int cg = top.g + (bot.g - top.g) * t / 256;
        int cb = top.b + (bot.b - top.b) * t / 256;
        int ca = aTop + (aBot - aTop) * t / 256;
        fill(r, x, y + i, w, 1, C{cr, cg, cb}, ca);
    }
}

// Full-screen ink scrim (cold, slightly blue-black) used to quiet the backdrop
// under menus without hiding the stars / planet completely.
static inline void scrim(SDL_Renderer* r, int alpha = 120) {
    if (!r || alpha <= 0) return;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    fill(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, INK, alpha);
    SDL_SetRenderDrawBlendMode(r, prev);
}

// Small status tag (e.g. BACKUP / DAMAGED / OPEN / LOCKED): ink cell + tinted
// hairline + scale-2 label.  Returns the drawn width (0 when text is empty).
static inline int tag(SDL_Renderer* r, const Font& font, int x, int y, const char* text,
                      const C& borderCol, const C& textCol, int alpha = 255, int h = 20) {
    if (!r || !text || !text[0] || alpha <= 0) return 0;
    int w = (int)std::strlen(text) * 12 + 14;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    fill(r, x, y, w, h, INK, 228 * alpha / 255);
    box(r, x, y, w, h, borderCol, 205 * alpha / 255);
    fill(r, x + 1, y + 1, w - 2, 1, borderCol, 46 * alpha / 255);
    SDL_SetRenderDrawBlendMode(r, prev);
    font.drawStringColor(r, text, x + 7, y + (h - 14) / 2, 2, textCol.r, textCol.g, textCol.b,
                         (Uint8)clampi(alpha, 0, 255));
    return w;
}

// Thin cold rule with a short amber tick at the left (instrument divider).
static inline void hairline(SDL_Renderer* r, int x, int y, int w, int alpha = 120, bool amberTick = false) {
    if (!r || w <= 0 || alpha <= 0) return;
    line(r, x, y, x + w, y, LINE, alpha);
    if (amberTick) fill(r, x, y - 1, 8, 3, AMBER, 200 * alpha / 255);
}

} // namespace uistyle
