#pragma once

// ============================================================================
// ch3_paint.h — Chapter 3「镜宫 / THE GLASS PALACE」shared paint kit
//
//   ART DIRECTION 2026-12-26 — "COLD GLASS, QUIET SIGNAL"
//   Chapter 3 is re-based on Chapter 2's deep-space calm: near-black ink/navy,
//   thin cold cyan/silver linework, generous negative space, restrained accents.
//   The palace stays ornate through geometry (arches, mirror frames, filigree,
//   sigils) but NOT through warm rose-gold fills or bloom.
//
//   SEMANTIC COLOUR SYSTEM (strict; matches D34):
//     · AMBER / GOLD family  = interactive / ready / collectible / focus.
//       ONLY for things the player can act on or is prompted toward.
//     · FRAME / SILVER / STEEL / CYAN = structure, walkable ground, neutral
//       architecture, non-interactive decoration.  Never warm-glowing.
//     · EMERALD (mint)       = awake / solved energy signal (conduit, crystals,
//       live doors) — the same green energy language as Chapter 2.
//     · CRIMSON              = danger / hazard / immune / enemy attack.
//     · VIOLET               = mirror / echo / one-way.
//     · Player               = ice-silver suit + cyan visor + muted auburn hair.
//
//   Legacy source names ROSE / ROSE_HI / ROSE_LO are kept as aliases for the
//   cold mirror-frame pewter so existing call sites can be migrated gradually;
//   new code should use FRAME / FRAME_HI / FRAME_LO.
//
//   · Deterministic, read-only paint primitives (no state mutation, no rand()).
//   · Bryssa (top-down 4-facing sprite), lock-on reticle + 2.0s prism charge,
//     prism cannon beam + impact, and the shared HUD.
//
//   Used by ch3_art.h (intro / exploration rooms) and ch3_cinema.h (2F boss
//   arena + post-boss cutscene).  Include from a ch3_* header only.
// ============================================================================

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../art_fx.h"
#include "../font.h"
#include "../renderer.h"
#include "ch3_types.h"
#include "ch3_rooms.h"

namespace ch3paint {

// ---- Palette ----------------------------------------------------------------
struct Col { int r, g, b; };

static const Col INK        = {4, 7, 12};
static const Col VOID       = {6, 10, 17};
static const Col GLASS_D    = {8, 15, 25};
static const Col GLASS_M    = {13, 25, 38};
static const Col GLASS_L    = {24, 44, 60};
static const Col SILVER      = {176, 196, 212};
static const Col SILVER_HI   = {228, 240, 248};
static const Col SILVER_LO   = {84, 104, 122};
static const Col STEEL       = {118, 138, 158};
static const Col CYAN        = {96, 196, 212};
static const Col CYAN_HI     = {196, 234, 242};
static const Col CYAN_LO     = {28, 88, 104};
static const Col TEAL        = {26, 82, 92};
static const Col TEAL_D      = {10, 38, 46};
static const Col TEAL_DD     = {6, 22, 28};
static const Col VIOLET      = {124, 104, 188};
static const Col VIOLET_HI   = {188, 174, 234};
static const Col VIOLET_LO   = {52, 44, 92};
// Cold mirror-frame pewter (new canonical names).  Old ROSE* names alias these
// so legacy call sites stop painting rose-gold by inertia.
static const Col FRAME       = {118, 136, 156};
static const Col FRAME_HI    = {202, 220, 234};
static const Col FRAME_LO    = {54, 70, 88};
static const Col ROSE        = FRAME;
static const Col ROSE_HI     = FRAME_HI;
static const Col ROSE_LO     = FRAME_LO;
// Interactive / ready / collectible champagne-amber (reserved, warm).
static const Col GOLD        = {224, 182, 112};
static const Col GOLD_HI     = {255, 230, 180};
static const Col GOLD_LO     = {118, 86, 44};
static const Col CRIMSON     = {206, 58, 78};
static const Col CRIMSON_HI  = {255, 132, 142};
static const Col CRIMSON_LO  = {92, 22, 34};
static const Col AUBURN      = {182, 92, 58};
static const Col AUBURN_HI   = {230, 150, 100};
static const Col AUBURN_LO   = {98, 44, 30};
static const Col WHITE       = {255, 255, 255};
static const Col BUBBLE      = {176, 226, 244};
static const Col SKIN        = {238, 202, 178};
static const Col SKIN_HI     = {255, 230, 210};
static const Col SKIN_LO     = {176, 126, 106};
static const Col EMERALD     = {88, 216, 168};
// 3D diorama ("3渲2") palette: obsidian mass, cool key light, warm rose-gold bounce,
// deep cast shadows, amber/gold interaction language.
static const Col OBSIDIAN    = {10, 14, 24};
static const Col OBSIDIAN_HI = {30, 42, 60};
static const Col OBSIDIAN_LO = {5, 8, 14};
static const Col KEYLIGHT    = {222, 240, 250};
// Architecture bounce is cold in the new direction; warm light is reserved for
// AMBER/GOLD interactables.  Name kept for source compatibility.
static const Col RIMWARM     = {176, 190, 204};
static const Col SHADOW_C    = {3, 5, 12};
static const Col AO_C        = {2, 4, 9};
static const Col AMBER       = {246, 198, 124};
static const Col AMBER_HI    = {255, 238, 198};
static const Col AMBER_LO    = {132, 92, 44};
static const Col GLASS_SHEEN = {160, 214, 232};
static const Col CERAMIC     = {174, 184, 192};

// ---- Small math helpers -----------------------------------------------------
static inline int pclampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline double pclamp01(double v) { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); }
static inline double pclampd(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline double plerp(double a, double b, double t) { return a + (b - a) * t; }
static inline double pmixd(double a, double b, double t) { return a + (b - a) * t; }
static inline Col mixCol(const Col& a, const Col& b, double t) {
    t = pclamp01(t);
    Col c;
    c.r = (int)(a.r + (b.r - a.r) * t);
    c.g = (int)(a.g + (b.g - a.g) * t);
    c.b = (int)(a.b + (b.b - a.b) * t);
    return c;
}
static inline Col shadeCol(const Col& a, double k) {
    Col c; c.r = pclampI((int)(a.r * k), 0, 255); c.g = pclampI((int)(a.g * k), 0, 255); c.b = pclampI((int)(a.b * k), 0, 255);
    return c;
}
static inline unsigned int phashU(unsigned int x) { return ArtFX::hashU(x); }
static inline double phash01(unsigned int x) { return (double)(ArtFX::hashU(x) & 0xFFFFu) / 65535.0; }
static inline Col shardAccent(int idx) {
    switch (((idx % 4) + 4) % 4) {
        case 1: return AMBER;
        case 2: return CYAN_HI;
        case 3: return VIOLET_HI;
        default: return AMBER_HI;
    }
}
// Prism ramp (restrained): ice-cyan core -> cyan-white -> pale violet -> ice-white -> cyan.
// The prism cannon stays prismatic, but no longer sprays five saturated hues.
static inline Col prismRamp(double t) {
    t = t - std::floor(t);
    if (t < 0.28) return mixCol(CYAN, CYAN_HI, t / 0.28);
    if (t < 0.5) return mixCol(CYAN_HI, VIOLET_HI, (t - 0.28) / 0.22);
    if (t < 0.72) return mixCol(VIOLET_HI, SILVER_HI, (t - 0.5) / 0.22);
    return mixCol(SILVER_HI, CYAN_HI, (t - 0.72) / 0.28);
}

// RAII blend guard: public entry points draw with normal alpha blending.
struct PaintGuard {
    SDL_Renderer* r;
    SDL_BlendMode prev;
    explicit PaintGuard(SDL_Renderer* rr) : r(rr) {
        prev = SDL_BLENDMODE_BLEND;
        if (r) SDL_GetRenderDrawBlendMode(r, &prev);
        if (r) SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    }
    ~PaintGuard() { if (r) SDL_SetRenderDrawBlendMode(r, prev); }
};

// ---- Colour / rect / line primitives ---------------------------------------
static inline void setCol(SDL_Renderer* r, const Col& c, int a = 255) {
    if (!r) return;
    SDL_SetRenderDrawColor(r, (Uint8)pclampI(c.r, 0, 255), (Uint8)pclampI(c.g, 0, 255),
                           (Uint8)pclampI(c.b, 0, 255), (Uint8)pclampI(a, 0, 255));
}
static inline void fillR(SDL_Renderer* r, int x, int y, int w, int h, const Col& c, int a = 255) {
    if (!r || w <= 0 || h <= 0 || a <= 0) return;
    setCol(r, c, a);
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderFillRect(r, &rr);
}
static inline void fillRf(SDL_Renderer* r, double x, double y, double w, double h, const Col& c, int a = 255) {
    if (!r || w <= 0 || h <= 0 || a <= 0) return;
    int ix = (int)std::floor(x + 0.5), iy = (int)std::floor(y + 0.5);
    int iw = (int)std::ceil(x + w - ix), ih = (int)std::ceil(y + h - iy);
    fillR(r, ix, iy, iw, ih, c, a);
}
static inline void boxR(SDL_Renderer* r, int x, int y, int w, int h, const Col& c, int a = 255) {
    if (!r || w <= 0 || h <= 0 || a <= 0) return;
    setCol(r, c, a);
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderDrawRect(r, &rr);
}
static inline void lineC(SDL_Renderer* r, double x0, double y0, double x1, double y1, const Col& c, int a = 255) {
    if (!r || a <= 0) return;
    setCol(r, c, a);
    SDL_RenderDrawLine(r, (int)std::floor(x0 + 0.5), (int)std::floor(y0 + 0.5),
                       (int)std::floor(x1 + 0.5), (int)std::floor(y1 + 0.5));
}
static inline void thickC(SDL_Renderer* r, double x0, double y0, double x1, double y1, double thick, const Col& c, int a = 255) {
    if (!r || a <= 0 || thick <= 0) return;
    ch3::lineThick(r, x0, y0, x1, y1, c.r, c.g, c.b, a, thick);
}
// Additive line (must be used with ADD-aware helpers; restores blend mode).
static inline void addLine(SDL_Renderer* r, double x0, double y0, double x1, double y1, const Col& c, int a, double thick = 1.0) {
    if (!r || a <= 0) return;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    setCol(r, c, a);
    if (thick <= 1.0) {
        SDL_RenderDrawLine(r, (int)std::lround(x0), (int)std::lround(y0), (int)std::lround(x1), (int)std::lround(y1));
    } else {
        double dx = x1 - x0, dy = y1 - y0;
        double len = std::sqrt(dx * dx + dy * dy);
        if (len > 0.001) {
            double nx = -dy / len, ny = dx / len;
            int n = (int)std::ceil(thick);
            if (n < 2) n = 2;
            for (int i = 0; i <= n; ++i) {
                double o = -thick * 0.5 + thick * i / n;
                SDL_RenderDrawLine(r, (int)std::lround(x0 + nx * o), (int)std::lround(y0 + ny * o),
                                   (int)std::lround(x1 + nx * o), (int)std::lround(y1 + ny * o));
            }
        }
    }
    SDL_SetRenderDrawBlendMode(r, prev);
}
// Additive soft band along a segment: layered parallel lines with falloff.
static inline void addBand(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                           double halfW, const Col& c, int a) {
    if (!r || a <= 0 || halfW <= 0) return;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    double dx = x1 - x0, dy = y1 - y0;
    double len = std::sqrt(dx * dx + dy * dy);
    if (len > 0.001) {
        double nx = -dy / len, ny = dx / len;
        int n = (int)std::ceil(halfW);
        for (int i = -n; i <= n; ++i) {
            double f = 1.0 - std::fabs((double)i) / (double)(n + 1);
            if (f <= 0.0) continue;
            int aa = (int)(a * f * f);
            if (aa <= 0) continue;
            setCol(r, c, aa);
            SDL_RenderDrawLine(r, (int)std::lround(x0 + nx * i), (int)std::lround(y0 + ny * i),
                               (int)std::lround(x1 + nx * i), (int)std::lround(y1 + ny * i));
        }
    }
    SDL_SetRenderDrawBlendMode(r, prev);
}
static inline void ringC(SDL_Renderer* r, double cx, double cy, double rad, const Col& c, int a = 255, int segs = 40) {
    ch3::ring(r, cx, cy, rad, c.r, c.g, c.b, a, segs);
}
static inline void arcC(SDL_Renderer* r, double cx, double cy, double rad, double a0, double a1,
                        const Col& c, int a = 255, int segs = 20, double thick = 1.0) {
    if (!r || rad <= 0.5 || a <= 0) return;
    if (thick <= 1.0) { ch3::ringSegment(r, cx, cy, rad, a0, a1, c.r, c.g, c.b, a, segs); return; }
    double half = thick * 0.5;
    int layers = (int)std::ceil(thick);
    if (layers < 2) layers = 2;
    for (int i = 0; i < layers; ++i) {
        double rr = rad - half + thick * (i + 0.5) / layers;
        if (rr < 0.5) continue;
        ch3::ringSegment(r, cx, cy, rr, a0, a1, c.r, c.g, c.b, a, segs);
    }
}
static inline void disc(SDL_Renderer* r, double cx, double cy, double rad, const Col& c, int a = 255) {
    ch3::fillCircle(r, cx, cy, rad, c.r, c.g, c.b, a);
}
static inline void ellipseC(SDL_Renderer* r, double cx, double cy, double rx, double ry, const Col& c, int a = 255) {
    ch3::fillEllipse(r, cx, cy, rx, ry, c.r, c.g, c.b, a);
}
static inline void polyC(SDL_Renderer* r, const SDL_Point* pts, int n, const Col& c, int a = 255) {
    ch3::fillPoly(r, pts, n, c.r, c.g, c.b, a);
}
static inline void diamond(SDL_Renderer* r, double cx, double cy, double hw, double hh, const Col& c, int a = 255) {
    ch3::fillDiamond(r, cx, cy, hw, hh, c.r, c.g, c.b, a);
}
static inline void diamondO(SDL_Renderer* r, double cx, double cy, double hw, double hh, const Col& c, int a = 255) {
    ch3::diamondOutline(r, cx, cy, hw, hh, c.r, c.g, c.b, a);
}

// Global restraint (2026-12-26 art direction): additive light is ~40% quieter
// across Chapter 3 so only focal interactables / hazards compete for attention.
// Focal elements can opt back into full strength with glowKey()/starKey().
static const double GLOW_RESTRAINT = 0.62;
static const double STAR_RESTRAINT = 0.58;

// Additive soft radial glow (layered ellipses, ADD blend).
static inline void glow(SDL_Renderer* r, double cx, double cy, double rad, const Col& c, int a = 255, double squashY = 1.0) {
    if (!r || rad <= 1.0 || a <= 0) return;
    a = (int)(a * GLOW_RESTRAINT);
    if (a <= 0) return;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    static const double F[5] = {1.0, 0.74, 0.52, 0.34, 0.18};
    static const double A[5] = {0.10, 0.14, 0.20, 0.28, 0.38};
    for (int i = 0; i < 5; ++i) {
        double rr = rad * F[i];
        if (rr < 0.6) continue;
        int aa = (int)(a * A[i]);
        if (aa <= 0) continue;
        ch3::fillEllipse(r, cx, cy, rr, rr * squashY, c.r, c.g, c.b, aa);
    }
    SDL_SetRenderDrawBlendMode(r, prev);
}

// Focal-strength glow (unrestrained): for the few key beats that must stay
// bright against the calmer scene (prompted object, hit flash, eyes, beam core).
static inline void glowKey(SDL_Renderer* r, double cx, double cy, double rad, const Col& c, int a = 255, double squashY = 1.0) {
    int boosted = (int)(a / GLOW_RESTRAINT);
    glow(r, cx, cy, rad, c, boosted > 255 ? 255 : boosted, squashY);
}

// Four-point glint (additive).
static inline void star(SDL_Renderer* r, double x, double y, double rad, const Col& c, int a = 255, double rot = 0.0) {
    if (!r || rad <= 0.8 || a <= 0) return;
    a = (int)(a * STAR_RESTRAINT);
    if (a <= 0) return;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    double ca = std::cos(rot), sa = std::sin(rot);
    // long axis
    setCol(r, c, (int)(a * 0.55));
    SDL_RenderDrawLine(r, (int)std::lround(x - ca * rad * 1.7), (int)std::lround(y - sa * rad * 1.7),
                       (int)std::lround(x + ca * rad * 1.7), (int)std::lround(y + sa * rad * 1.7));
    SDL_RenderDrawLine(r, (int)std::lround(x - sa * rad * 1.7), (int)std::lround(y + ca * rad * 1.7),
                       (int)std::lround(x + sa * rad * 1.7), (int)std::lround(y - ca * rad * 1.7));
    // short bright axis
    setCol(r, c, a);
    SDL_RenderDrawLine(r, (int)std::lround(x - ca * rad * 0.85), (int)std::lround(y - sa * rad * 0.85),
                       (int)std::lround(x + ca * rad * 0.85), (int)std::lround(y + sa * rad * 0.85));
    SDL_RenderDrawLine(r, (int)std::lround(x - sa * rad * 0.85), (int)std::lround(y + ca * rad * 0.85),
                       (int)std::lround(x + sa * rad * 0.85), (int)std::lround(y - ca * rad * 0.85));
    setCol(r, WHITE, a);
    SDL_RenderDrawPoint(r, (int)std::lround(x), (int)std::lround(y));
    SDL_SetRenderDrawBlendMode(r, prev);
}

static inline void starKey(SDL_Renderer* r, double x, double y, double rad, const Col& c, int a = 255, double rot = 0.0) {
    int boosted = (int)(a / STAR_RESTRAINT);
    star(r, x, y, rad, c, boosted > 255 ? 255 : boosted, rot);
}

// Vertical gradient strip (top color -> bottom color), integer x/y/w/h.
static inline void vgrad(SDL_Renderer* r, int x, int y, int w, int h, const Col& top, int at, const Col& bot, int ab) {
    if (!r || w <= 0 || h <= 0) return;
    for (int i = 0; i < h; ++i) {
        double t = (h > 1) ? (double)i / (double)(h - 1) : 0.0;
        Col c = mixCol(top, bot, t);
        int a = (int)(at + (ab - at) * t);
        fillR(r, x, y + i, w, 1, c, a);
    }
}
// Horizontal gradient strip (left -> right).
static inline void hgrad(SDL_Renderer* r, int x, int y, int w, int h, const Col& left, int al, const Col& right, int ar) {
    if (!r || w <= 0 || h <= 0) return;
    for (int i = 0; i < w; ++i) {
        double t = (w > 1) ? (double)i / (double)(w - 1) : 0.0;
        Col c = mixCol(left, right, t);
        int a = (int)(al + (ar - al) * t);
        fillR(r, x + i, y, 1, h, c, a);
    }
}

// ---- Text helpers -----------------------------------------------------------
static inline int textW(const char* s, int scale) {
    if (!s || !*s) return 0;
    int n = (int)strlen(s);
    return (n * 6 - 1) * scale;
}
static inline void text(SDL_Renderer* r, const Font& f, const char* s, int x, int y, int scale,
                        const Col& c, int a = 255, bool shadow = true) {
    if (!r || !s || !*s || a <= 0) return;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (shadow) f.drawStringColor(r, s, x + 1, y + 1, scale, 2, 4, 9, (int)(a * 0.88));
    f.drawStringColor(r, s, x, y, scale, pclampI(c.r, 0, 255), pclampI(c.g, 0, 255), pclampI(c.b, 0, 255), pclampI(a, 0, 255));
    SDL_SetRenderDrawBlendMode(r, prev);
}
static inline void textC(SDL_Renderer* r, const Font& f, const char* s, int cx, int y, int scale,
                         const Col& c, int a = 255, bool shadow = true) {
    text(r, f, s, cx - textW(s, scale) / 2, y, scale, c, a, shadow);
}
static inline void textR(SDL_Renderer* r, const Font& f, const char* s, int rx, int y, int scale,
                         const Col& c, int a = 255, bool shadow = true) {
    text(r, f, s, rx - textW(s, scale), y, scale, c, a, shadow);
}

// ---- Cut-corner glass pane ---------------------------------------------------
static inline void glassPanel(SDL_Renderer* r, int x, int y, int w, int h, const Col& fill, int fillA,
                              const Col& rim, int rimA, int cut = 9, bool roseCorners = true) {
    if (!r || w < 6 || h < 6) return;
    if (cut * 2 > w - 4) cut = (w - 4) / 2;
    if (cut * 2 > h - 4) cut = (h - 4) / 2;
    if (cut < 1) cut = 1;
    SDL_Point p[8] = {
        {x + cut, y}, {x + w - cut, y}, {x + w, y + cut}, {x + w, y + h - cut},
        {x + w - cut, y + h}, {x + cut, y + h}, {x, y + h - cut}, {x, y + cut}
    };
    // body
    polyC(r, p, 8, fill, fillA);
    // subtle top sheen
    for (int i = 0; i < 10 && i < h; ++i) {
        int inset = (i < cut) ? (cut - i) : 0;
        fillR(r, x + inset + 1, y + i, w - inset * 2 - 2, 1, SILVER_HI, (int)(10 * (1.0 - i / 10.0) * fillA / 255));
    }
    // rim
    setCol(r, rim, rimA);
    for (int i = 0; i < 8; ++i)
        SDL_RenderDrawLine(r, p[i].x, p[i].y, p[(i + 1) % 8].x, p[(i + 1) % 8].y);
    // inner hairline
    int ix = 3, iy = 3;
    if (w > 14 && h > 14) {
        int ic = cut > 5 ? cut - 2 : 2;
        SDL_Point q[8] = {
            {x + ix + ic, y + iy}, {x + w - ix - ic, y + iy},
            {x + w - ix, y + iy + ic}, {x + w - ix, y + h - iy - ic},
            {x + w - ix - ic, y + h - iy}, {x + ix + ic, y + h - iy},
            {x + ix, y + h - iy - ic}, {x + ix, y + iy + ic}
        };
        setCol(r, rim, (int)(rimA * 0.32));
        for (int i = 0; i < 8; ++i)
            SDL_RenderDrawLine(r, q[i].x, q[i].y, q[(i + 1) % 8].x, q[(i + 1) % 8].y);
    }
    if (roseCorners) {
        // rose-gold corner ticks
        const Col& rc = ROSE;
        setCol(r, rc, (int)(rimA * 0.92));
        int L = cut + 4;
        SDL_RenderDrawLine(r, x + 1, y + cut + 1, x + 1, y + cut + L);
        SDL_RenderDrawLine(r, x + cut + 1, y + 1, x + cut + L, y + 1);
        SDL_RenderDrawLine(r, x + w - 2, y + cut + 1, x + w - 2, y + cut + L);
        SDL_RenderDrawLine(r, x + w - cut - 1, y + 1, x + w - cut - L, y + 1);
        SDL_RenderDrawLine(r, x + 1, y + h - cut - 1, x + 1, y + h - cut - L);
        SDL_RenderDrawLine(r, x + cut + 1, y + h - 2, x + cut + L, y + h - 2);
        SDL_RenderDrawLine(r, x + w - 2, y + h - cut - 1, x + w - 2, y + h - cut - L);
        SDL_RenderDrawLine(r, x + w - cut - 1, y + h - 2, x + w - cut - L, y + h - 2);
    }
}

// ============================================================================
//  3D DIORAMA TOOLKIT ("3渲2") — shared by ch3_art.h and ch3_cinema.h
//   All helpers are deterministic/read-only and restore the blend mode.
// ============================================================================

// Elliptical ring (thin, anti-aliased-ish multi-pass line loop).
static inline void ellRingC(SDL_Renderer* r, double cx, double cy, double rx, double ry,
                            const Col& c, int a = 255, double thick = 1.4, int segs = 44) {
    if (!r || a <= 0 || rx <= 0.5 || ry <= 0.5) return;
    int passes = (int)std::ceil(thick);
    if (passes < 1) passes = 1;
    for (int p = 0; p < passes; ++p) {
        double off = (passes == 1) ? 0.0 : ((double)p - (passes - 1) * 0.5) * 0.85;
        double nrx = rx + off, nry = ry + off;
        if (nrx < 0.5 || nry < 0.5) continue;
        double px = cx + nrx, py = cy;
        for (int i = 1; i <= segs; ++i) {
            double t = 2.0 * ch3::PI * i / segs;
            double nx = cx + nrx * std::cos(t), ny = cy + nry * std::sin(t);
            lineC(r, px, py, nx, ny, c, a);
            px = nx; py = ny;
        }
    }
}

// Small polygon helpers (paint-local; ch3_art.h has its own quad/tri wrappers).
static inline void quadC(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                         double x2, double y2, double x3, double y3, const Col& c, int a = 255) {
    SDL_Point p[4] = {{(int)std::lround(x0), (int)std::lround(y0)}, {(int)std::lround(x1), (int)std::lround(y1)},
                      {(int)std::lround(x2), (int)std::lround(y2)}, {(int)std::lround(x3), (int)std::lround(y3)}};
    polyC(r, p, 4, c, a);
}
static inline void triC(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                        double x2, double y2, const Col& c, int a = 255) {
    SDL_Point p[3] = {{(int)std::lround(x0), (int)std::lround(y0)}, {(int)std::lround(x1), (int)std::lround(y1)},
                      {(int)std::lround(x2), (int)std::lround(y2)}};
    polyC(r, p, 3, c, a);
}

// Two-layer cast shadow falling to the lower-right (key light upper-left).
// footprint (x,y,w,h); shadow extends by (dx,dy). Draw BEFORE the object.
static inline void castShadow(SDL_Renderer* r, double x, double y, double w, double h,
                              double dx = 13.0, double dy = 15.0, int alpha = 92) {
    if (!r || alpha <= 0) return;
    // soft outer layer
    fillRf(r, x + dx * 0.45, y + dy * 0.55, w + dx * 0.75, h + dy * 0.6, SHADOW_C, (int)(alpha * 0.55));
    // core shifted footprint
    fillRf(r, x + dx, y + dy, w, h, SHADOW_C, alpha);
    // side sweep (right face) + front sweep (bottom face) along the light direction
    {
        SDL_Point q1[4] = {
            {(int)std::lround(x + w), (int)std::lround(y)},
            {(int)std::lround(x + w + dx), (int)std::lround(y + dy)},
            {(int)std::lround(x + w + dx), (int)std::lround(y + h + dy)},
            {(int)std::lround(x + w), (int)std::lround(y + h)}
        };
        polyC(r, q1, 4, SHADOW_C, (int)(alpha * 0.85));
        SDL_Point q2[4] = {
            {(int)std::lround(x), (int)std::lround(y + h)},
            {(int)std::lround(x + w), (int)std::lround(y + h)},
            {(int)std::lround(x + w + dx), (int)std::lround(y + h + dy)},
            {(int)std::lround(x + dx), (int)std::lround(y + h + dy)}
        };
        polyC(r, q2, 4, SHADOW_C, (int)(alpha * 0.8));
    }
}

// Ambient-occlusion contact band around a footprint (drawn before the block).
static inline void groundAO(SDL_Renderer* r, double x, double y, double w, double h, int a = 110) {
    if (!r || a <= 0) return;
    for (int i = 0; i < 6; ++i) {
        int aa = (int)(a * (1.0 - i / 6.0));
        fillRf(r, x - i + 1, y + h - 2, w + i * 2 - 2, 2, AO_C, aa);
        fillRf(r, x - i + 1, y - 1, w + i * 2 - 2, 2, AO_C, (int)(aa * 0.55));
        fillRf(r, x - 1, y + h - 4 - i, 2, 4 + i, AO_C, (int)(aa * 0.7));
        fillRf(r, x + w - 1, y + h - 4 - i, 2, 4 + i, AO_C, (int)(aa * 0.7));
    }
}

// Extruded 3D block: top face = perspective trapezoid (back edge inset), front face
// = vertical south face of height H, plus crisp bevels/rim. Footprint stays (x,y,w,h).
//  topA/topB: top-face gradient (back -> front); frontA/frontB: front-face gradient.
static inline void bevelBlock(SDL_Renderer* r, double x, double y, double w, double h, double H,
                              const Col& topA, const Col& topB, const Col& frontA, const Col& frontB,
                              const Col& rim, int rimA = 190, double inset = 4.0) {
    if (!r || w < 3.0 || h < 3.0) return;
    if (H > h * 0.55) H = h * 0.55;
    if (H < 3.0) H = 3.0;
    if (inset > w * 0.2) inset = w * 0.2;
    int ix = (int)std::lround(x), iy = (int)std::lround(y);
    int iw = (int)std::lround(w), ih = (int)std::lround(h);
    int fh = (int)std::lround(H);
    int th = ih - fh;
    if (th < 3) th = 3;
    // ---- top face: strips clipped to trapezoid (back inset -> front full width) ----
    for (int yy = 0; yy < th; ++yy) {
        double t = (double)yy / (double)(th - 1);
        double l = x + inset * (1.0 - t);
        double rr = x + w - inset * (1.0 - t);
        Col c = mixCol(topA, topB, t * t * 0.6 + t * 0.4);
        fillR(r, (int)std::lround(l), iy + yy, (int)std::lround(rr - l) + 1, 1, c, 255);
    }
    // ---- front face ----
    for (int yy = 0; yy < fh; ++yy) {
        double t = (fh > 1) ? (double)yy / (double)(fh - 1) : 0.0;
        Col c = mixCol(frontA, frontB, t);
        fillR(r, ix, iy + th + yy, iw, 1, c, 255);
    }
    // ---- bevels & rim lights ----
    // cool key light on the top/back edge (trapezoid back edge) and left edge
    fillR(r, ix + (int)inset, iy, iw - (int)inset * 2, 1, KEYLIGHT, 150);
    fillR(r, ix + (int)inset + 4, iy + 1, iw - (int)inset * 2 - 8, 1, KEYLIGHT, 52);
    for (int yy = 0; yy < th; ++yy) {
        double t = (double)yy / (double)(th - 1);
        double l = x + inset * (1.0 - t);
        fillR(r, (int)std::lround(l), iy + yy, 1, 1, KEYLIGHT, (int)(115 - 55 * t));
    }
    // warm rose-gold bounce on right edge
    for (int yy = 0; yy < th; ++yy) {
        double t = (double)yy / (double)(th - 1);
        double rr = x + w - inset * (1.0 - t);
        fillR(r, (int)std::lround(rr), iy + yy, 1, 1, RIMWARM, (int)(80 + 60 * t));
    }
    // front-face top bevel (bright lip) and rim molding
    fillR(r, ix, iy + th, iw, 1, KEYLIGHT, 120);
    fillR(r, ix, iy + th + 1, iw, 1, rim, rimA);
    fillR(r, ix, iy + th + 2, iw, 1, shadeCol(rim, 0.45), (int)(rimA * 0.75));
    // front-face bottom dark contact edge
    fillR(r, ix, iy + ih - 2, iw, 2, AO_C, 190);
    fillR(r, ix + 1, iy + ih - 4, iw - 2, 1, SHADOW_C, 110);
    // front-face left/right bevels
    fillR(r, ix, iy + th, 2, fh, KEYLIGHT, 64);
    fillR(r, ix + iw - 2, iy + th, 2, fh, RIMWARM, 72);
    fillR(r, ix + iw - 1, iy + th, 1, fh, SHADOW_C, 120);
}

// Additive volumetric light shaft: trapezoid from base (x1,y1,w1) up to (x0,y0,w0).
static inline void addShaft(SDL_Renderer* r, double x1, double y1, double w1,
                            double x0, double y0, double w0, const Col& c, int alpha, double power = 1.3) {
    if (!r || alpha <= 0 || y1 <= y0) return;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    int yTop = (int)std::floor(y0), yBot = (int)std::ceil(y1);
    for (int yy = yTop; yy <= yBot; ++yy) {
        double t = (double)(yy - yTop) / (double)std::max(1, yBot - yTop);   // 0 top -> 1 base
        double cx = x0 + (x1 - x0) * t;
        double ww = w0 + (w1 - w0) * t;
        double fade = std::pow(t, power) * (0.82 + 0.18 * std::sin(yy * 0.11 + x1 * 0.03));
        int aa = (int)(alpha * fade);
        if (aa <= 0) continue;
        setCol(r, c, aa);
        SDL_RenderDrawLine(r, (int)std::lround(cx - ww * 0.5), yy, (int)std::lround(cx + ww * 0.5), yy);
    }
    SDL_SetRenderDrawBlendMode(r, prev);
}

// Glossy floor reflection streak: soft ellipse + vertical smear under a light source.
static inline void floorReflect(SDL_Renderer* r, double cx, double cy, double rx, double ry,
                                const Col& c, int alpha, double streakH = 18.0) {
    if (!r || alpha <= 0) return;
    glow(r, cx, cy, rx * 1.3, c, alpha, ry / std::max(1.0, rx));
    for (int k = 0; k < 5; ++k) {
        double t = (double)k / 4.0;
        double w = rx * (0.62 - 0.5 * t);
        int aa = (int)(alpha * (0.32 - 0.24 * t));
        if (aa <= 0) continue;
        quadC(r, cx - w, cy, cx + w, cy, cx + w * 0.45, cy + streakH * (0.5 + 0.7 * t), cx - w * 0.45, cy + streakH * (0.5 + 0.7 * t), c, aa);
    }
}

// Elliptical interaction floor ring (warm gold for interactables, cyan for structure).
static inline void floorRing(SDL_Renderer* r, double cx, double cy, double rx, double ry,
                             const Col& c, int alpha = 200, double pulse = 0.5, int anim = 0) {
    if (!r || alpha <= 0) return;
    double p = 0.5 + 0.5 * std::sin(anim * 0.11);
    double rr = 1.0 + 0.05 * p;
    ellRingC(r, cx, cy, rx * rr, ry * rr, c, (int)(alpha * (0.55 + 0.45 * p)), 1.8, 40);
    ellRingC(r, cx, cy, rx * 0.78 * rr, ry * 0.78 * rr, c, (int)(alpha * 0.45), 1.2, 32);
    for (int k = 0; k < 4; ++k) {
        double a = k * ch3::PI * 0.5 + anim * 0.02;
        double x = cx + std::cos(a) * rx * 1.06 * rr, y = cy + std::sin(a) * ry * 1.06 * rr;
        diamond(r, x, y, 3.4, 3.8, c, (int)(alpha * (0.6 + 0.4 * p)));
    }
    (void)pulse;
}

// Compact dark label pill (centered at cx, top y) with a colored hairline.
static inline int labelPill(SDL_Renderer* r, const Font& f, const char* str, int cx, int y,
                            const Col& c, int alpha = 240, int scale = 1) {
    if (!r || !str || !str[0] || alpha <= 0) return 0;
    int tw = textW(str, scale);
    int h = 7 * scale + 7;
    int x = cx - tw / 2 - 7;
    fillR(r, x, y, tw + 14, h, Col{6, 10, 18}, (int)(alpha * 0.86));
    fillR(r, x, y, tw + 14, 1, c, (int)(alpha * 0.75));
    fillR(r, x, y + h - 1, tw + 14, 1, c, (int)(alpha * 0.4));
    fillR(r, x, y, 1, h, c, (int)(alpha * 0.45));
    fillR(r, x + tw + 13, y, 1, h, c, (int)(alpha * 0.45));
    text(r, f, str, cx - tw / 2, y + 4, scale, c, alpha, true);
    return h;
}

// Floating 3D keycap cue: amber/gold beveled cap with glow, drop shadow and bob.
// (cx, cy) is the visual center; the cap auto-sizes to `label`. Returns total width.
static inline int keycap3D(SDL_Renderer* r, const Font& f, double cx, double cy, const char* label,
                           const Col& accent, int alpha = 255, double bob = 0.0) {
    if (!r || !label || !label[0] || alpha <= 0) return 0;
    int tw = textW(label, 2);
    int w = tw + 22, h = 26;
    int x = (int)std::lround(cx - w * 0.5), y = (int)std::lround(cy - h * 0.5 + bob);
    // glow + shadow
    glow(r, cx, cy + bob, (double)w * 0.78, AMBER, (int)(alpha * 0.42), 0.6);
    fillR(r, x + 2, y + 4, w, h, SHADOW_C, (int)(alpha * 0.55));
    // dark body with amber bevel
    for (int i = 0; i < h; ++i) {
        double t = (double)i / (h - 1);
        Col c = mixCol(Col{46, 34, 22}, Col{20, 15, 12}, t);
        fillR(r, x, y + i, w, 1, c, alpha);
    }
    // bevel highlights: top/left light, bottom/right dark, amber rim
    fillR(r, x, y, w, 1, AMBER_HI, (int)(alpha * 0.9));
    fillR(r, x, y, 1, h, AMBER, (int)(alpha * 0.78));
    fillR(r, x + w - 1, y, 1, h, AMBER_LO, (int)(alpha * 0.9));
    fillR(r, x, y + h - 1, w, 1, AMBER_LO, (int)(alpha * 0.95));
    fillR(r, x + 1, y + 1, w - 2, 1, AMBER_HI, (int)(alpha * 0.35));
    boxR(r, x, y, w, h, AMBER, (int)(alpha * 0.85));
    // cut corners
    fillR(r, x, y, 2, 2, INK, alpha);
    fillR(r, x + w - 2, y, 2, 2, INK, alpha);
    fillR(r, x, y + h - 2, 2, 2, INK, alpha);
    fillR(r, x + w - 2, y + h - 2, 2, 2, INK, alpha);
    // embossed label (dark drop + warm face)
    text(r, f, label, x + 11 + 1, y + 6 + 1, 2, Col{12, 8, 4}, (int)(alpha * 0.9), false);
    text(r, f, label, x + 11, y + 6, 2, AMBER_HI, alpha, false);
    // small pointer triangle under the cap
    triC(r, cx - 5, y + h + 1, cx + 5, y + h + 1, cx, y + h + 8, accent, (int)(alpha * 0.9));
    triC(r, cx - 2, y + h + 1, cx + 2, y + h + 1, cx, y + h + 5, AMBER_HI, (int)(alpha * 0.9));
    return w;
}

// 3D smoked-glass beveled panel (HUD bars / cards). Cut corners, top sheen, bevel rim,
// rose-gold corner fittings and tiny rivets.
static inline void glassBevel(SDL_Renderer* r, int x, int y, int w, int h, int alpha = 255,
                              const Col& rim = ROSE, double cut = 10.0) {
    if (!r || w < 8 || h < 8 || alpha <= 0) return;
    int c = (int)cut;
    if (c * 2 > h - 4) c = (h - 4) / 2;
    if (c * 2 > w - 4) c = (w - 4) / 2;
    if (c < 2) c = 2;
    SDL_Point p[8] = {
        {x + c, y}, {x + w - c, y}, {x + w, y + c}, {x + w, y + h - c},
        {x + w - c, y + h}, {x + c, y + h}, {x, y + h - c}, {x, y + c}
    };
    // drop shadow
    fillR(r, x + 1, y + h - 1, w, 3, SHADOW_C, (int)(alpha * 0.55));
    // body: vertical gradient (smoked obsidian glass)
    for (int yy = 0; yy < h; ++yy) {
        int inset = 0;
        if (yy < c) inset = c - yy;
        if (yy >= h - c) inset = yy - (h - c) + 1;
        double t = (double)yy / (double)std::max(1, h - 1);
        Col cc = mixCol(Col{26, 40, 58}, Col{7, 12, 21}, t * t * 0.65 + t * 0.35);
        int a = (int)(alpha * (0.90 + 0.06 * (1.0 - t)));
        fillR(r, x + inset, y + yy, w - inset * 2, 1, cc, a);
    }
    // top glass sheen + subtle scanline texture
    for (int yy = 0; yy < 9 && yy < h; ++yy) {
        int inset = yy < c ? c - yy : 0;
        fillR(r, x + inset + 3, y + yy, w - inset * 2 - 6, 1, KEYLIGHT, (int)(alpha * (0.17 - yy * 0.016)));
    }
    for (int yy = 4; yy < h - 3; yy += 4) fillR(r, x + c, y + yy, w - c * 2, 1, INK, (int)(alpha * 0.10));
    // bevel: bright top/left, dark bottom/right, colored rim
    setCol(r, rim, (int)(alpha * 0.82));
    for (int i = 0; i < 8; ++i) SDL_RenderDrawLine(r, p[i].x, p[i].y, p[(i + 1) % 8].x, p[(i + 1) % 8].y);
    SDL_RenderDrawLine(r, x + c + 2, y + 1, x + w - c - 2, y + 1);
    setCol(r, KEYLIGHT, (int)(alpha * 0.55));
    SDL_RenderDrawLine(r, x + c + 2, y + 1, x + w - c - 2, y + 1);
    SDL_RenderDrawLine(r, x + 1, y + c + 2, x + 1, y + h - c - 2);
    setCol(r, SHADOW_C, (int)(alpha * 0.7));
    SDL_RenderDrawLine(r, x + c + 2, y + h - 2, x + w - c - 2, y + h - 2);
    SDL_RenderDrawLine(r, x + w - 2, y + c + 2, x + w - 2, y + h - c - 2);
    // inner hairline
    if (w > 30 && h > 18) {
        int ic = c > 5 ? c - 2 : 2;
        SDL_Point q[8] = {
            {x + 3 + ic, y + 3}, {x + w - 3 - ic, y + 3},
            {x + w - 3, y + 3 + ic}, {x + w - 3, y + h - 3 - ic},
            {x + w - 3 - ic, y + h - 3}, {x + 3 + ic, y + h - 3},
            {x + 3, y + h - 3 - ic}, {x + 3, y + 3 + ic}
        };
        setCol(r, rim, (int)(alpha * 0.26));
        for (int i = 0; i < 8; ++i) SDL_RenderDrawLine(r, q[i].x, q[i].y, q[(i + 1) % 8].x, q[(i + 1) % 8].y);
    }
    // rose-gold corner fittings + rivets
    setCol(r, rim, (int)(alpha * 0.95));
    int L = c + 5;
    SDL_RenderDrawLine(r, x + 1, y + c + 1, x + 1, y + c + L);
    SDL_RenderDrawLine(r, x + c + 1, y + 1, x + c + L, y + 1);
    SDL_RenderDrawLine(r, x + w - 2, y + c + 1, x + w - 2, y + c + L);
    SDL_RenderDrawLine(r, x + w - c - 1, y + 1, x + w - c - L, y + 1);
    SDL_RenderDrawLine(r, x + 1, y + h - c - 1, x + 1, y + h - c - L);
    SDL_RenderDrawLine(r, x + c + 1, y + h - 2, x + c + L, y + h - 2);
    SDL_RenderDrawLine(r, x + w - 2, y + h - c - 1, x + w - 2, y + h - c - L);
    SDL_RenderDrawLine(r, x + w - c - 1, y + h - 2, x + w - c - L, y + h - 2);
    fillR(r, x + c + 3, y + 4, 2, 2, AMBER_HI, (int)(alpha * 0.65));
    fillR(r, x + w - c - 5, y + 4, 2, 2, AMBER_HI, (int)(alpha * 0.65));
}


// ---- Icons (shared by HUD / pickups / cinema) --------------------------------
static inline void drawHeartIcon(SDL_Renderer* r, double cx, double cy, int cell, bool full, double pulse = 0.0) {
    static const char* M[7] = {
        ".##..##.",
        "########",
        "########",
        "########",
        ".######.",
        "..####..",
        "...##..."
    };
    int W = 8 * cell, H = 7 * cell;
    int x0 = (int)std::floor(cx - W * 0.5 + 0.5);
    int y0 = (int)std::floor(cy - H * 0.5 + 0.5);
    int pf = pclampI((int)(pulse * 100.0), 0, 100);
    for (int row = 0; row < 7; ++row) {
        for (int col = 0; col < 8; ++col) {
            if (M[row][col] != '#') continue;
            int px = x0 + col * cell, py = y0 + row * cell;
            if (!full) {
                // empty socket: dark glass with faint crimson rim
                bool rimCell = (row == 0 || col == 0 || col == 7 || row == 6);
                fillR(r, px, py, cell, cell, rimCell ? Col{70, 30, 40} : Col{26, 14, 20}, 255);
            } else {
                Col c;
                if (row <= 1 && col >= 1 && col <= 2) c = Col{255, 168, 174};        // top-left shine
                else if (row == 0 || col == 0 || col == 7 || row == 6) c = CRIMSON_LO;
                else if (row >= 4) c = Col{176, 28, 52};
                else c = mixCol(CRIMSON, Col{240, 70, 88}, 0.35);
                if (pf > 0) c = mixCol(c, Col{255, 190, 180}, pf * 0.35);
                fillR(r, px, py, cell, cell, c, 255);
            }
        }
    }
    if (full) {
        // tiny specular pixel
        fillR(r, x0 + cell, y0 + cell, cell, cell, Col{255, 236, 236}, pf > 0 ? 255 : 210);
        glow(r, cx, cy, cell * 7.0, CRIMSON_HI, 26 + pf / 2, 0.8);
    }
}

// Small silver key: bow ring + shaft + teeth.  cy centered on the icon.
static inline void drawSmallKeyIcon(SDL_Renderer* r, double cx, double cy, double sc, bool filled, int alpha, double pulse = 0.0) {
    if (alpha <= 0) return;
    int a = pclampI(alpha, 0, 255);
    // Interactive/collectible = warm champagne-amber (matches the HUD key language).
    Col body = filled ? GOLD_HI : Col{78, 70, 58};
    Col dark = filled ? GOLD_LO : Col{46, 42, 36};
    Col gem = filled ? AMBER_HI : Col{48, 44, 38};
    double s = sc;
    // bow ring
    ringC(r, cx, cy - 5.4 * s, 3.6 * s, dark, a, 18);
    ringC(r, cx, cy - 5.4 * s, 2.7 * s, body, a, 18);
    if (filled) {
        disc(r, cx, cy - 5.4 * s, 1.5 * s, gem, a);
        glow(r, cx, cy - 5.4 * s, 7.0 * s, AMBER, (int)(90 + pulse * 80), 1.0);
    }
    // shaft + crossguard + teeth
    thickC(r, cx, cy - 1.6 * s, cx, cy + 7.6 * s, 2.2 * s, dark, a);
    thickC(r, cx, cy - 1.6 * s, cx, cy + 7.2 * s, 1.3 * s, body, a);
    thickC(r, cx - 2.0 * s, cy - 1.0 * s, cx + 2.0 * s, cy - 1.0 * s, 1.8 * s, body, a);
    fillR(r, (int)std::lround(cx + 0.6 * s), (int)std::lround(cy + 2.6 * s), (int)std::ceil(2.6 * s), (int)std::ceil(1.8 * s), body, a);
    fillR(r, (int)std::lround(cx + 0.6 * s), (int)std::lround(cy + 5.4 * s), (int)std::ceil(2.2 * s), (int)std::ceil(1.8 * s), body, a);
    if (filled) star(r, cx - 1.0 * s, cy - 7.2 * s, 2.4 * s, AMBER_HI, (int)(120 + pulse * 100));
}

// Ornate Big Key (champagne-gold bow with mirror-eye gem) — collectible = amber.
static inline void drawBigKeyIcon(SDL_Renderer* r, double cx, double cy, double sc, bool filled, int alpha, double pulse = 0.0) {
    if (alpha <= 0) return;
    int a = pclampI(alpha, 0, 255);
    double s = sc;
    Col gold = filled ? GOLD_HI : Col{74, 68, 60};
    Col goldD = filled ? GOLD_LO : Col{42, 40, 38};
    Col goldM = filled ? GOLD : Col{56, 52, 46};
    Col gem = filled ? AMBER_HI : Col{48, 44, 38};
    // ornate bow: crown + ring
    ringC(r, cx, cy - 5.2 * s, 5.2 * s, goldD, a, 20);
    ringC(r, cx, cy - 5.2 * s, 4.2 * s, goldM, a, 20);
    ringC(r, cx, cy - 5.2 * s, 3.0 * s, goldD, a, 20);
    diamond(r, cx, cy - 5.2 * s, 2.5 * s, 3.2 * s, gem, a);
    if (filled) {
        diamond(r, cx, cy - 5.2 * s, 1.2 * s, 1.7 * s, WHITE, a);
        glow(r, cx, cy - 5.2 * s, 11.0 * s, GOLD, (int)(90 + pulse * 80), 1.0);
        glow(r, cx, cy - 5.2 * s, 6.0 * s, AMBER, (int)(80 + pulse * 70), 1.0);
    }
    // crown spikes on bow
    for (int i = -1; i <= 1; ++i) {
        double ang = -ch3::PI * 0.5 + i * 0.62;
        thickC(r, cx + std::cos(ang) * 4.6 * s, cy - 5.2 * s + std::sin(ang) * 4.6 * s,
               cx + std::cos(ang) * 7.0 * s, cy - 5.2 * s + std::sin(ang) * 7.0 * s, 1.5 * s, gold, a);
    }
    // shaft
    thickC(r, cx, cy - 0.2 * s, cx, cy + 9.4 * s, 2.8 * s, goldD, a);
    thickC(r, cx, cy - 0.2 * s, cx, cy + 9.0 * s, 1.7 * s, gold, a);
    // crossguard
    diamond(r, cx, cy + 0.3 * s, 4.2 * s, 2.0 * s, goldM, a);
    // teeth
    fillR(r, (int)std::lround(cx + 0.8 * s), (int)std::lround(cy + 4.2 * s), (int)std::ceil(3.2 * s), (int)std::ceil(2.0 * s), goldM, a);
    fillR(r, (int)std::lround(cx + 0.8 * s), (int)std::lround(cy + 7.4 * s), (int)std::ceil(2.6 * s), (int)std::ceil(2.0 * s), goldM, a);
    if (filled) star(r, cx + 3.2 * s, cy - 11.0 * s, 3.0 * s, GOLD_HI, (int)(140 + pulse * 110));
}

// Prismatic energy shard (collectible pickup / chest reward).  phase animates the
// glints.  Collectible = warm ivory-amber on the lit facet + ice-violet on the
// shadow facet, so pickups stay semantically warm against cold architecture.
static inline void drawPrismShard(SDL_Renderer* r, double cx, double cy, double size, double phase,
                                  int alpha = 255, int glowA = 170) {
    if (alpha <= 0) return;
    int a = pclampI(alpha, 0, 255);
    double hw = size * 0.56, hh = size;
    if (glowA > 0) {
        glow(r, cx, cy, size * 2.5, CYAN, (int)(glowA * 0.62 * a / 255));
        glow(r, cx, cy, size * 1.7, AMBER, (int)(glowA * 0.55 * a / 255));
    }
    // main crystal body: kite
    SDL_Point body[4] = {
        {(int)std::lround(cx), (int)std::lround(cy - hh)},
        {(int)std::lround(cx + hw), (int)std::lround(cy - hh * 0.12)},
        {(int)std::lround(cx), (int)std::lround(cy + hh)},
        {(int)std::lround(cx - hw), (int)std::lround(cy - hh * 0.12)}
    };
    // left facet (violet-cyan), right facet (warm ivory-amber = collectible)
    SDL_Point lf[3] = {body[0], body[3], body[2]};
    SDL_Point rf[3] = {body[0], body[1], body[2]};
    polyC(r, lf, 3, mixCol(CYAN, VIOLET, 0.50), (int)(a * 0.92));
    polyC(r, rf, 3, mixCol(AMBER_HI, WHITE, 0.38), (int)(a * 0.94));
    // inner bright core facet
    SDL_Point cf[3] = {
        {(int)std::lround(cx), (int)std::lround(cy - hh * 0.86)},
        {(int)std::lround(cx + hw * 0.38), (int)std::lround(cy - hh * 0.10)},
        {(int)std::lround(cx), (int)std::lround(cy + hh * 0.78)}
    };
    polyC(r, cf, 3, CYAN_HI, (int)(a * 0.86));
    SDL_Point cf2[3] = {cf[0], cf[1], {(int)std::lround(cx), (int)std::lround(cy + hh * 0.78)}};
    (void)cf2;
    // rim
    setCol(r, WHITE, (int)(a * 0.85));
    SDL_RenderDrawLine(r, body[0].x, body[0].y, body[1].x, body[1].y);
    SDL_RenderDrawLine(r, body[1].x, body[1].y, body[2].x, body[2].y);
    setCol(r, CYAN_HI, (int)(a * 0.7));
    SDL_RenderDrawLine(r, body[2].x, body[2].y, body[3].x, body[3].y);
    SDL_RenderDrawLine(r, body[3].x, body[3].y, body[0].x, body[0].y);
    // ridge highlight
    lineC(r, cx, cy - hh * 0.86, cx, cy + hh * 0.78, WHITE, (int)(a * 0.55));
    // orbiting sparkle
    double ang = phase * 2.0 * ch3::PI;
    star(r, cx + std::cos(ang) * hw * 1.55, cy - hh * 0.35 + std::sin(ang) * hw * 0.8, size * 0.42,
         CYAN_HI, (int)(a * (0.55 + 0.35 * std::sin(phase * 3.1))));
    star(r, cx - std::cos(ang + 1.3) * hw * 1.25, cy + hh * 0.25 + std::sin(ang + 1.3) * hw * 0.6, size * 0.30,
         AMBER_HI, (int)(a * (0.45 + 0.3 * std::sin(phase * 2.3 + 1.0))));
}

// HUD shard socket (diamond socket + prismatic crystal if filled).
static inline void drawShardIcon(SDL_Renderer* r, double cx, double cy, double size, int idx, bool filled, int alpha, double pulse = 0.0) {
    if (alpha <= 0) return;
    int a = pclampI(alpha, 0, 255);
    Col acc = shardAccent(idx);
    // socket: dark diamond with silver rim
    diamond(r, cx, cy, size * 1.34, size * 1.34, INK, (int)(a * 0.85));
    diamondO(r, cx, cy, size * 1.34, size * 1.34, filled ? acc : Col{62, 78, 94}, (int)(a * (filled ? 0.9 : 0.65)));
    if (!filled) {
        diamond(r, cx, cy, size * 0.62, size * 0.62, Col{20, 34, 46}, (int)(a * 0.8));
        return;
    }
    if (pulse > 0.01) {
        glow(r, cx, cy, size * (2.6 + pulse * 1.4), acc, (int)(a * (0.5 + 0.4 * pulse)));
    } else {
        glow(r, cx, cy, size * 2.1, acc, (int)(a * 0.34));
    }
    // crystal: left facet acc, right facet lighter, core white
    double hw = size * 0.72, hh = size;
    SDL_Point p0 = {(int)std::lround(cx), (int)std::lround(cy - hh)};
    SDL_Point p1 = {(int)std::lround(cx + hw), (int)std::lround(cy - hh * 0.1)};
    SDL_Point p2 = {(int)std::lround(cx), (int)std::lround(cy + hh)};
    SDL_Point p3 = {(int)std::lround(cx - hw), (int)std::lround(cy - hh * 0.1)};
    SDL_Point lf[3] = {p0, p3, p2};
    SDL_Point rf[3] = {p0, p1, p2};
    polyC(r, lf, 3, mixCol(acc, VIOLET, 0.35), a);
    polyC(r, rf, 3, mixCol(acc, WHITE, 0.42), a);
    diamond(r, cx, cy - hh * 0.08, hw * 0.34, hh * 0.66, CYAN_HI, (int)(a * 0.92));
    lineC(r, cx, cy - hh * 0.86, cx, cy + hh * 0.8, WHITE, (int)(a * 0.7));
    star(r, cx + hw * 0.5, cy - hh * 0.72, size * 0.42 + pulse * size * 0.3, WHITE, (int)(a * (0.7 + 0.3 * pulse)));
}

// ============================================================================
//  BRYSSA — top-down 4-facing sprite (~33 px tall at scale 1.0)
//    facing: 0=down, 1=up, 2=left, 3=right.
//    White/silver suit + dark teal underlayer, cyan visor, auburn hair/scarf,
//    prism-cannon arm when the shared cannon flag is on.
//    (cx, cy) is body centre; feet ~cy+15.
//
//  The required API has no hasCannon parameter, so the cannon arm is driven by
//  a tiny namespace-level flag: drawGame()/drawHUD() sync it from v.hasCannon
//  every frame; cinema can call setBryssaCannon(true/false) explicitly.
// ============================================================================
inline bool& bryssaCannonFlag() {
    static bool v = false;
    return v;
}
static inline void setBryssaCannon(bool on) { bryssaCannonFlag() = on; }

static inline void drawBryssaImpl(SDL_Renderer* r, double cx, double cy, int facing, double walkPhase,
                                  int invulnFrames, double scale, int alpha, bool hasCannon) {
    if (!r || alpha <= 0) return;
    if (scale <= 0.05) scale = 1.0;
    PaintGuard pg(r);
    int a0 = pclampI(alpha, 0, 255);
    bool blink = (invulnFrames > 0 && (((invulnFrames / 4) & 1) != 0));
    if (blink) a0 = a0 * 34 / 100;
    if (a0 <= 3) return;

    const int dir = (facing == 2) ? -1 : 1;
    const int f = (facing == 2) ? 3 : (facing == 3 ? 3 : (facing == 1 ? 1 : 0));
    const double s = scale;
    const double walk = walkPhase;
    const double bob = std::sin(walk) * 1.15;
    const double step = std::sin(walk);
    const double stepB = -step;
    const double wave = std::sin(walk + 0.9) * 1.6;

    struct Xf {
        double cx, cy, s, bob; int dir;
        double X(double x) const { return cx + x * s * dir; }
        double Y(double y) const { return cy + (y + bob) * s; }
    } xf = {cx, cy, s, bob, dir};

    auto A = [a0](int a) -> int { return pclampI(a * a0 / 255, 0, 255); };
    auto R = [&](double x, double y, double w, double h, const Col& c, int a) {
        double px = (dir > 0) ? xf.X(x) : xf.X(x + w);
        fillRf(r, px, xf.Y(y) + 0.001, w * s, h * s, c, A(a));
    };
    auto P = [&](const double* xy, int n, const Col& c, int a) {
        SDL_Point pts[24];
        if (n > 24) n = 24;
        for (int i = 0; i < n; ++i) {
            pts[i].x = (int)std::lround(xf.X(xy[i * 2]));
            pts[i].y = (int)std::lround(xf.Y(xy[i * 2 + 1]));
        }
        if (n >= 3) polyC(r, pts, n, c, A(a));
    };
    auto L = [&](double x0, double y0, double x1, double y1, double th, const Col& c, int a) {
        thickC(r, xf.X(x0), xf.Y(y0), xf.X(x1), xf.Y(y1), th * s, c, A(a));
    };
    auto D = [&](double x, double y, double hw, double hh, const Col& c, int a) {
        diamond(r, xf.X(x), xf.Y(y), hw * s, hh * s, c, A(a));
    };
    auto DG = [&](double x, double y, double rad, const Col& c, int a) {
        glow(r, xf.X(x), xf.Y(y), rad * s, c, A(a));
    };
    auto ST = [&](double x, double y, double rad, const Col& c, int a) {
        star(r, xf.X(x), xf.Y(y), rad * s, c, A(a), 0.0);
    };

    // ---- ground shadow + soft reflected sheen -------------------------------
    ellipseC(r, cx, cy + 15.6 * s, 12.6 * s, 4.6 * s, INK, A(140));
    ellipseC(r, cx + 1.0 * s * dir, cy + 15.1 * s, 8.6 * s, 2.6 * s, CYAN, A(26));
    ellipseC(r, cx - 3.0 * s * dir, cy + 14.7 * s, 5.0 * s, 1.8 * s, SILVER_HI, A(22));

    if (f == 0) {
        // ============================ FACING DOWN ============================
        // scarf tails behind
        double tl[] = {-7.0, -6.4, -13.2, -4.8 + wave * 0.5, -15.4, -1.2 + wave, -14.0, 2.6 + wave * 0.8, -10.8, 0.2 + wave * 0.4, -7.8, -3.2};
        P(tl, 6, AUBURN, 255);
        double tr[] = {7.0, -6.4, 13.0, -5.0 - wave * 0.4, 15.2, -1.6 - wave * 0.8, 13.8, 2.2 - wave * 0.6, 10.6, 0.0 - wave * 0.3, 7.8, -3.2};
        P(tr, 6, AUBURN, 255);
        L(-8.4, -5.0, -13.2, -1.8 + wave, 1.1, AUBURN_HI, 190);
        L(8.4, -5.0, 13.0, -2.2 - wave, 1.1, AUBURN_HI, 160);

        // legs
        double lLift = std::max(0.0, step) * 2.0;
        double rLift = std::max(0.0, stepB) * 2.0;
        R(-5.7, 8.0 - lLift, 4.4, 4.4, TEAL, 255);
        R(-5.5, 11.6 - lLift, 4.0, 2.6, TEAL_D, 255);
        R(-6.0, 13.6 - lLift, 5.0, 2.4, SILVER_LO, 255);
        R(-5.8, 14.0 - lLift, 4.4, 1.2, SILVER, 190);
        R(1.3, 8.0 - rLift, 4.4, 4.4, TEAL, 255);
        R(1.5, 11.6 - rLift, 4.0, 2.6, TEAL_D, 255);
        R(1.0, 13.6 - rLift, 5.0, 2.4, SILVER_LO, 255);
        R(1.2, 14.0 - rLift, 4.4, 1.2, SILVER, 190);
        R(-5.0, 11.5 - lLift, 2.6, 1.6, SILVER, 220);
        R(1.8, 11.5 - rLift, 2.6, 1.6, SILVER, 220);

        // torso
        double torso[] = {-6.2, -8.2, 6.2, -8.2, 8.0, -4.8, 7.2, 4.0, 5.0, 7.4, -5.0, 7.4, -7.2, 4.0, -8.0, -4.8};
        P(torso, 8, Col{214, 224, 236}, 255);
        double shR[] = {3.4, -8.0, 6.2, -8.0, 8.0, -4.8, 7.2, 4.0, 5.0, 7.4, 3.8, 7.4};
        P(shR, 6, Col{140, 158, 178}, 150);
        double shL[] = {-6.2, -8.0, -4.6, -8.0, -3.8, 4.4, -5.4, 6.0, -7.0, 3.8, -8.0, -4.8};
        P(shL, 6, SILVER_HI, 150);
        // teal underlayer waist
        R(-6.6, 4.0, 13.2, 3.6, TEAL_D, 255);
        R(-6.6, 4.0, 13.2, 1.1, TEAL, 255);
        // chest plate
        double chest[] = {-4.6, -7.6, 4.6, -7.6, 6.0, -4.6, 5.2, -0.2, 2.2, 1.8, -2.2, 1.8, -5.2, -0.2, -6.0, -4.6};
        P(chest, 8, SILVER_HI, 255);
        double chestSh[] = {2.6, -7.4, 4.6, -7.4, 6.0, -4.6, 5.2, -0.2, 2.2, 1.8, 2.4, 0.2, 3.0, -4.2};
        P(chestSh, 7, Col{154, 172, 192}, 150);
        // collar
        R(-3.4, -9.2, 6.8, 2.0, TEAL_D, 255);
        // prism core emblem
        DG(0, -2.8, 8.0, CYAN, 105);
        D(0, -2.8, 2.1, 2.9, CYAN, 255);
        D(0, -2.8, 0.9, 1.3, CYAN_HI, 255);
        ST(0, -3.4, 3.2, CYAN_HI, 130);
        // cyan seams
        L(-3.8, -6.0, -1.8, -2.4, 0.8, CYAN, 150);
        L(3.8, -6.0, 1.8, -2.4, 0.8, CYAN, 150);
        // belt
        R(-6.8, 4.1, 13.6, 1.4, ROSE_LO, 255);
        R(-6.8, 4.1, 13.6, 0.6, ROSE, 210);
        D(0, 4.8, 1.9, 2.0, GOLD, 255);
        D(0, 4.8, 0.9, 1.0, GOLD_HI, 255);

        // shoulder pads
        double spL[] = {-9.4, -8.0, -5.4, -8.7, -4.8, -5.6, -7.4, -4.8, -9.4, -5.8};
        P(spL, 5, SILVER, 255);
        P((const double[]){-9.2, -7.8, -6.4, -8.4, -6.2, -6.8, -8.4, -6.8}, 4, SILVER_HI, 210);
        R(-9.4, -5.2, 4.2, 0.9, ROSE_LO, 230);
        double spR[] = {9.4, -8.0, 5.4, -8.7, 4.8, -5.6, 7.4, -4.8, 9.4, -5.8};
        P(spR, 5, SILVER, 255);
        P((const double[]){9.2, -7.8, 6.4, -8.4, 6.2, -6.8, 8.4, -6.8}, 4, SILVER_HI, 180);
        R(5.2, -5.2, 4.2, 0.9, ROSE_LO, 230);

        // left arm (viewer left)
        double sw = step * 1.0;
        R(-11.7, -4.8 - sw, 3.4, 7.2, SILVER, 255);
        R(-11.9, -4.8 - sw, 1.0, 7.2, SILVER_HI, 180);
        R(-11.9, 1.8 - sw, 3.8, 3.0, TEAL_D, 255);
        R(-11.9, 1.8 - sw, 3.8, 1.0, TEAL, 255);
        // right arm / prism cannon
        if (hasCannon) {
            double can[] = {8.0, -3.6, 11.2, -4.5, 13.8, -2.6, 14.0, 4.2, 11.8, 7.2, 8.4, 6.4, 7.4, 1.6};
            P(can, 7, SILVER, 255);
            P((const double[]){8.4, -3.4, 10.2, -3.8, 10.6, 6.0, 8.8, 6.2, 8.0, 1.6}, 5, SILVER_HI, 235);
            P((const double[]){12.0, -4.0, 13.8, -2.6, 14.0, 4.2, 11.8, 7.0, 11.2, 3.8, 11.4, -1.6}, 6, STEEL, 210);
            R(7.8, 0.2, 6.0, 1.4, ROSE, 255);
            R(7.8, 0.2, 6.0, 0.5, ROSE_HI, 200);
            R(7.8, 3.6, 6.0, 1.3, ROSE_LO, 255);
            R(10.1, 0.8, 1.4, 6.0, CYAN, 255);
            R(10.35, 0.8, 0.65, 5.6, CYAN_HI, 255);
            R(8.6, 4.7, 4.4, 2.4, TEAL_D, 255);
            DG(11.0, 7.4, 10.0, CYAN, 150);
            disc(r, xf.X(11.0), xf.Y(7.4), 2.2 * s, CYAN_HI, A(255));
            ST(11.0, 7.6, 4.6, CYAN_HI, 190);
        } else {
            R(8.3, -4.8 + sw, 3.4, 7.2, SILVER, 255);
            R(8.5, -4.8 + sw, 1.0, 7.2, SILVER_HI, 180);
            R(8.1, 1.8 + sw, 3.8, 3.0, TEAL_D, 255);
            R(8.1, 1.8 + sw, 3.8, 1.0, TEAL, 255);
        }

        // head
        double hair[] = {-8.6, -11.6, -8.8, -15.6, -6.0, -19.0, -1.8, -20.0, 2.4, -19.6, 6.3, -18.2,
                         8.6, -15.4, 8.6, -11.8, 7.6, -9.0, 3.0, -8.0, -3.0, -8.0, -7.6, -9.0};
        P(hair, 12, AUBURN, 255);
        P((const double[]){-7.6, -9.6, -3.0, -8.4, 3.0, -8.4, 7.6, -9.6, 7.2, -11.4, 3.0, -10.4, -3.0, -10.4, -7.2, -11.4}, 8, AUBURN_LO, 160);
        P((const double[]){-6.6, -17.2, -2.4, -19.6, 1.8, -19.2, -0.4, -17.2, -3.8, -17.8}, 5, AUBURN_HI, 220);
        R(-9.4, -14.8, 2.2, 7.4, AUBURN, 255);
        R(-9.4, -14.8, 0.9, 7.4, AUBURN_HI, 160);
        R(7.2, -14.8, 2.2, 7.4, AUBURN, 255);
        R(8.4, -14.8, 0.9, 7.4, AUBURN_LO, 160);
        // face
        R(-5.2, -15.4, 10.4, 7.4, SKIN, 255);
        R(-5.2, -15.4, 10.4, 1.2, SKIN_LO, 120);
        R(3.8, -14.8, 1.6, 6.2, SKIN_LO, 75);
        R(-2.6, -8.6, 5.2, 1.4, SKIN_LO, 230);
        R(-0.8, -10.4, 1.6, 0.8, SKIN_LO, 230);
        // visor
        R(-6.6, -13.8, 13.2, 3.8, TEAL_D, 255);
        R(-6.6, -13.9, 13.2, 0.8, SILVER_LO, 190);
        R(-5.6, -13.2, 11.2, 2.6, CYAN, 255);
        R(-5.6, -13.2, 11.2, 1.1, CYAN_HI, 255);
        R(-4.6, -13.0, 2.8, 1.0, WHITE, 240);
        R(3.4, -13.0, 1.8, 1.0, VIOLET_HI, 190);
        DG(0, -11.9, 11.0, CYAN, 85);
        // bangs over forehead
        double bangs[] = {-7.8, -15.2, -6.8, -18.4, -2.4, -17.0, -0.4, -15.4, 0.8, -16.8, 3.6, -18.2,
                          7.2, -17.6, 8.0, -14.8, 6.0, -14.0, 2.6, -15.0, 0.0, -14.4, -2.6, -15.0, -6.0, -14.0};
        P(bangs, 13, AUBURN, 255);
        P((const double[]){-5.4, -16.8, -2.6, -18.2, -1.0, -16.6, -3.6, -16.0}, 4, AUBURN_HI, 210);
        P((const double[]){3.0, -17.4, 5.6, -17.2, 6.2, -15.4, 4.0, -15.6}, 4, AUBURN_HI, 150);
        // scarf neck
        double scf[] = {-6.8, -8.4, 6.8, -8.4, 7.6, -5.6, 4.2, -4.6, -4.2, -4.6, -7.6, -5.6};
        P(scf, 6, AUBURN, 255);
        P((const double[]){-6.8, -8.4, 6.8, -8.4, 7.0, -7.4, -7.0, -7.4}, 4, AUBURN_HI, 200);
        R(-9.4, -7.5, 3.0, 3.1, AUBURN, 255);
        R(-9.2, -7.3, 1.9, 1.5, AUBURN_HI, 230);
    } else if (f == 1) {
        // ============================= FACING UP =============================
        // legs
        double lLift = std::max(0.0, step) * 2.0;
        double rLift = std::max(0.0, stepB) * 2.0;
        R(-5.7, 8.0 - lLift, 4.4, 4.4, TEAL, 255);
        R(-5.5, 11.6 - lLift, 4.0, 2.6, TEAL_D, 255);
        R(-6.0, 13.6 - lLift, 5.0, 2.4, SILVER_LO, 255);
        R(-5.8, 14.0 - lLift, 4.4, 1.2, SILVER, 190);
        R(1.3, 8.0 - rLift, 4.4, 4.4, TEAL, 255);
        R(1.5, 11.6 - rLift, 4.0, 2.6, TEAL_D, 255);
        R(1.0, 13.6 - rLift, 5.0, 2.4, SILVER_LO, 255);
        R(1.2, 14.0 - rLift, 4.4, 1.2, SILVER, 190);

        // torso (back)
        double torso[] = {-6.2, -8.2, 6.2, -8.2, 8.0, -4.8, 7.2, 4.0, 5.0, 7.4, -5.0, 7.4, -7.2, 4.0, -8.0, -4.8};
        P(torso, 8, Col{206, 216, 228}, 255);
        P((const double[]){3.4, -8.0, 6.2, -8.0, 8.0, -4.8, 7.2, 4.0, 5.0, 7.4, 3.8, 7.4}, 6, Col{134, 152, 172}, 160);
        P((const double[]){-6.2, -8.0, -4.6, -8.0, -3.8, 4.4, -5.4, 6.0, -7.0, 3.8, -8.0, -4.8}, 6, SILVER_HI, 150);
        // back plate
        double bp[] = {-4.8, -7.4, 4.8, -7.4, 5.6, -4.0, 4.6, 2.6, 2.0, 4.4, -2.0, 4.4, -4.6, 2.6, -5.6, -4.0};
        P(bp, 8, SILVER, 255);
        R(-1.4, -6.8, 2.8, 8.8, TEAL_D, 255);
        R(-0.7, -6.8, 1.4, 8.8, TEAL, 210);
        R(-6.6, 4.0, 13.2, 3.6, TEAL_D, 255);
        R(-6.6, 4.0, 13.2, 1.1, TEAL, 255);
        // prism cell on back
        DG(0, -2.2, 8.5, CYAN, 85);
        D(0, -2.2, 2.2, 3.0, CYAN, 235);
        D(0, -2.2, 1.0, 1.5, CYAN_HI, 255);
        R(-6.8, 4.1, 13.6, 1.4, ROSE_LO, 255);
        R(-6.8, 4.1, 13.6, 0.6, ROSE, 210);
        D(0, 4.8, 1.9, 2.0, GOLD, 255);
        // shoulders
        double spL[] = {-9.4, -8.0, -5.4, -8.7, -4.8, -5.6, -7.4, -4.8, -9.4, -5.8};
        P(spL, 5, SILVER, 255);
        R(-9.4, -5.2, 4.2, 0.9, ROSE_LO, 230);
        double spR[] = {9.4, -8.0, 5.4, -8.7, 4.8, -5.6, 7.4, -4.8, 9.4, -5.8};
        P(spR, 5, SILVER, 255);
        R(5.2, -5.2, 4.2, 0.9, ROSE_LO, 230);

        // left arm
        double sw = step * 1.0;
        R(-11.7, -4.8 - sw, 3.4, 7.2, SILVER, 255);
        R(-11.9, -4.8 - sw, 1.0, 7.2, SILVER_HI, 180);
        R(-11.9, 1.8 - sw, 3.8, 3.0, TEAL_D, 255);
        R(-11.9, 1.8 - sw, 3.8, 1.0, TEAL, 255);
        // right arm / cannon aiming up
        if (hasCannon) {
            double canU[] = {8.2, 4.8, 7.6, 2.4, 8.8, -2.4, 9.4, -6.8, 12.4, -6.8, 12.8, -2.0, 13.6, 2.8, 12.8, 5.4};
            P(canU, 8, SILVER, 255);
            R(8.6, -5.8, 1.6, 10.0, SILVER_HI, 190);
            R(11.8, -5.8, 1.0, 10.0, STEEL, 210);
            R(8.5, -2.6, 4.2, 1.4, ROSE, 255);
            R(8.5, -2.6, 4.2, 0.5, ROSE_HI, 200);
            R(8.7, 1.2, 4.4, 1.3, ROSE_LO, 255);
            R(10.2, -4.4, 1.2, 6.6, CYAN, 255);
            R(10.4, -4.4, 0.6, 6.6, CYAN_HI, 255);
            R(8.8, 4.2, 4.0, 2.2, TEAL_D, 255);
            DG(10.9, -7.2, 10.0, CYAN, 150);
            disc(r, xf.X(10.9), xf.Y(-7.0), 2.2 * s, CYAN_HI, A(255));
            ST(10.9, -7.8, 4.6, CYAN_HI, 190);
        } else {
            R(8.3, -4.8 + sw, 3.4, 7.2, SILVER, 255);
            R(8.5, -4.8 + sw, 1.0, 7.2, SILVER_HI, 180);
            R(8.1, 1.8 + sw, 3.8, 3.0, TEAL_D, 255);
            R(8.1, 1.8 + sw, 3.8, 1.0, TEAL, 255);
        }
        // scarf tails (peeking at the sides / below)
        double tl[] = {-6.6, 0.6, -12.2, 2.4 + wave * 0.5, -14.2, 5.6 + wave, -12.0, 8.0 + wave * 0.7, -8.8, 5.8 + wave * 0.3, -6.2, 3.6};
        P(tl, 6, AUBURN, 240);
        double tr[] = {6.6, 0.6, 12.0, 2.6 - wave * 0.4, 13.8, 5.8 - wave, 11.8, 8.2 - wave * 0.5, 8.8, 5.8 - wave * 0.2, 6.2, 3.6};
        P(tr, 6, AUBURN, 240);
        L(-7.6, 3.4, -11.6, 5.6 + wave, 1.0, AUBURN_HI, 170);

        // head (back of head)
        double hair[] = {-8.6, -11.0, -8.8, -15.8, -5.8, -19.2, -1.4, -20.2, 3.0, -19.8, 6.8, -18.2,
                         8.8, -15.4, 8.6, -11.4, 7.8, -8.4, 3.0, -7.4, -3.0, -7.4, -7.8, -8.4};
        P(hair, 12, AUBURN, 255);
        P((const double[]){-2.8, -18.6, 0.0, -20.0, 2.0, -19.0, 0.4, -16.6, -1.8, -16.8}, 5, AUBURN_HI, 210);
        P((const double[]){-6.8, -17.0, -3.2, -19.4, -1.6, -17.8, -4.6, -16.6}, 4, AUBURN_HI, 160);
        P((const double[]){4.4, -17.6, 6.8, -16.2, 6.2, -13.4, 4.2, -13.8}, 4, AUBURN_LO, 150);
        R(-6.8, -11.6, 2.4, 3.8, AUBURN_LO, 170);
        R(4.4, -11.6, 2.4, 3.8, AUBURN_LO, 170);
        // visor strap across the back of the head
        R(-8.0, -13.8, 16.0, 2.6, TEAL_D, 255);
        R(-8.0, -13.8, 16.0, 0.9, TEAL, 210);
        R(-7.6, -13.5, 1.4, 2.0, SILVER_LO, 230);
        R(5.0, -13.6, 2.4, 2.2, CYAN, 255);
        R(5.4, -13.4, 1.4, 1.4, CYAN_HI, 255);
        DG(6.2, -12.5, 8.0, CYAN, 120);
        // scarf neck
        double scf[] = {-6.8, -8.4, 6.8, -8.4, 7.6, -5.4, 4.2, -4.4, -4.2, -4.4, -7.6, -5.4};
        P(scf, 6, AUBURN, 255);
        P((const double[]){-6.6, -8.4, 6.6, -8.4, 6.8, -7.4, -6.8, -7.4}, 4, AUBURN_HI, 190);
        // braid
        double braid[] = {-2.2, -9.8, 2.2, -9.8, 2.9, -6.2, 1.3, -3.6, -1.3, -3.6, -2.9, -6.2};
        P(braid, 6, AUBURN, 255);
        R(-2.0, -8.8, 4.0, 1.2, ROSE_LO, 230);
        P((const double[]){-1.8, -7.2, 0.2, -7.0, 0.8, -5.4, -0.6, -5.6}, 4, AUBURN_HI, 190);
        R(-9.4, -7.5, 3.0, 3.1, AUBURN, 255);
        R(-9.2, -7.3, 1.9, 1.5, AUBURN_HI, 230);
    } else {
        // ========================= FACING RIGHT (mirrored) ====================
        // scarf tails trailing behind
        double t1[] = {-3.4, -6.4, -9.0, -4.4 + wave * 0.3, -15.2, -3.2 + wave, -16.8, -0.2 + wave, -13.4, 1.8 + wave * 0.7, -8.8, 1.0 + wave * 0.5, -4.6, -2.6};
        P(t1, 7, AUBURN, 255);
        double t2[] = {-3.8, -5.4, -7.4, -2.8 + wave * 0.5, -11.8, -0.8 + wave * 0.9, -12.8, 2.2 + wave * 0.8, -9.6, 2.0 + wave * 0.5, -6.0, -0.6};
        P(t2, 6, AUBURN_LO, 240);
        L(-5.0, -5.4, -12.8, -2.6 + wave, 1.1, AUBURN_HI, 190);

        // legs (back leg first)
        double lLift = std::max(0.0, stepB) * 2.0;
        double rLift = std::max(0.0, step) * 2.0;
        R(-4.6, 7.8 - lLift, 4.2, 5.0, TEAL_D, 255);
        R(-4.4, 11.8 - lLift, 3.8, 2.4, TEAL_DD, 255);
        R(-3.6, 13.4 - lLift, 5.8, 2.4, SILVER_LO, 250);
        R(0.4, 7.8 - rLift, 4.8, 5.0, TEAL, 255);
        R(0.6, 11.6 - rLift, 4.6, 2.8, TEAL_D, 255);
        R(1.2, 13.4 - rLift, 6.6, 2.6, SILVER_LO, 255);
        R(1.4, 13.7 - rLift, 6.2, 1.1, SILVER, 200);
        R(2.6, 9.2 - rLift, 2.6, 2.2, SILVER, 230);

        // torso side
        double torso[] = {-5.2, -8.2, 3.6, -8.4, 5.8, -5.0, 5.2, 3.6, 3.4, 7.2, -3.6, 7.2, -5.6, 3.4, -6.2, -4.6};
        P(torso, 8, Col{214, 224, 236}, 255);
        P((const double[]){-5.4, -7.8, -3.4, -8.0, -2.6, 7.0, -3.8, 7.0, -5.6, 3.2, -6.0, -4.6}, 6, Col{138, 156, 176}, 155);
        R(-4.6, 3.8, 9.8, 3.6, TEAL_D, 255);
        R(-4.6, 3.8, 9.8, 1.1, TEAL, 255);
        double chest[] = {0.6, -7.6, 4.0, -7.2, 5.4, -4.0, 4.8, 0.2, 2.4, 1.8, 0.4, 0.6, -0.4, -3.4};
        P(chest, 7, SILVER_HI, 255);
        P((const double[]){2.4, -7.0, 4.0, -6.8, 5.2, -4.0, 4.6, 0.0, 3.0, 1.0}, 5, Col{154, 172, 192}, 140);
        R(-5.4, 4.0, 10.6, 1.4, ROSE_LO, 255);
        R(-5.4, 4.0, 10.6, 0.6, ROSE, 210);
        D(2.6, 4.7, 1.8, 1.9, GOLD, 255);
        DG(3.0, -3.4, 6.0, CYAN, 95);
        D(3.0, -3.4, 1.5, 2.0, CYAN, 255);
        D(3.0, -3.4, 0.7, 1.0, CYAN_HI, 255);
        // shoulder pad
        double sp[] = {-1.0, -8.8, 4.4, -8.6, 5.2, -5.6, 1.4, -4.8, -1.4, -5.8};
        P(sp, 5, SILVER, 255);
        P((const double[]){-0.6, -8.6, 3.8, -8.4, 4.0, -7.2, 0.2, -7.2}, 4, SILVER_HI, 210);
        R(-0.8, -5.0, 5.6, 0.9, ROSE_LO, 230);

        // back arm
        R(-8.2, -4.2 - step * 1.0, 3.2, 6.8, mixCol(SILVER, STEEL, 0.45), 255);
        R(-8.4, 1.8 - step * 1.0, 3.6, 2.8, TEAL_D, 255);

        // front arm / cannon
        if (hasCannon) {
            double can[] = {2.4, -3.8, 8.2, -4.2, 12.4, -3.0, 15.4, -1.4, 15.6, 1.4, 13.6, 3.6, 9.0, 3.8, 4.0, 3.0, 2.8, -0.4};
            P(can, 9, SILVER, 255);
            P((const double[]){2.8, -0.2, 8.4, -1.0, 13.4, -0.2, 14.8, 1.4, 13.2, 2.6, 8.8, 2.4, 3.6, 1.8}, 7, STEEL, 160);
            L(3.6, -3.5, 12.0, -2.7, 1.2, SILVER_HI, 235);
            R(7.4, -4.2, 1.6, 8.0, ROSE, 255);
            R(7.4, -4.2, 1.6, 1.4, ROSE_HI, 190);
            R(10.8, -3.4, 1.5, 7.0, ROSE_LO, 255);
            R(10.8, -3.4, 1.5, 1.1, ROSE, 220);
            R(4.4, -0.8, 7.2, 1.7, CYAN, 255);
            R(4.6, -0.8, 6.8, 0.7, CYAN_HI, 255);
            DG(12.0, 0.4, 9.0, CYAN, 110);
            R(3.2, 1.6, 4.0, 2.6, TEAL_D, 255);
            DG(16.0, 0.6, 11.0, CYAN, 155);
            disc(r, xf.X(15.6), xf.Y(0.6), 2.1 * s, CYAN_HI, A(255));
            ST(16.8, 0.6, 4.8, CYAN_HI, 200);
        } else {
            R(2.4, -3.8, 6.2, 3.4, SILVER, 255);
            R(2.6, -3.8, 5.8, 1.0, SILVER_HI, 200);
            R(7.6, -3.2, 3.2, 3.8, TEAL_D, 255);
            R(7.8, -3.2, 2.6, 1.2, TEAL, 255);
        }

        // head side
        double hair[] = {-7.2, -11.2, -7.8, -15.8, -5.4, -19.0, -1.0, -20.2, 3.2, -19.4, 5.8, -17.0,
                         6.0, -13.8, 4.8, -10.0, 2.2, -7.8, -3.0, -7.8, -6.2, -9.4};
        P(hair, 11, AUBURN, 255);
        P((const double[]){-5.6, -17.0, -2.2, -19.4, 0.8, -19.0, -0.8, -16.8, -3.6, -16.4}, 5, AUBURN_HI, 210);
        R(-7.4, -14.0, 2.2, 7.0, AUBURN_LO, 170);
        // face profile
        double face[] = {1.4, -15.4, 5.6, -15.0, 6.8, -12.6, 6.6, -10.4, 5.2, -8.8, 2.0, -8.4, 0.6, -10.2, 0.4, -13.2};
        P(face, 8, SKIN, 255);
        R(2.2, -9.2, 3.6, 1.6, SKIN_LO, 220);
        // visor
        R(1.0, -13.8, 6.2, 3.6, TEAL_D, 255);
        R(1.8, -13.2, 5.2, 2.4, CYAN, 255);
        R(1.8, -13.2, 5.2, 1.0, CYAN_HI, 255);
        R(2.6, -13.0, 2.0, 0.9, WHITE, 235);
        R(6.0, -13.0, 1.0, 0.9, VIOLET_HI, 190);
        R(-5.2, -13.6, 6.4, 1.6, TEAL_D, 230);
        DG(4.2, -12.0, 10.0, CYAN, 85);
        // bangs
        double bangs[] = {-0.6, -16.6, 2.6, -18.6, 6.4, -17.4, 6.6, -14.8, 4.2, -14.4, 2.4, -15.8, 0.4, -15.0, -1.4, -13.8};
        P(bangs, 8, AUBURN, 255);
        P((const double[]){1.4, -16.8, 3.6, -17.8, 4.6, -16.8, 2.4, -16.0}, 4, AUBURN_HI, 190);
        // scarf neck
        double scf[] = {-4.8, -8.4, 5.4, -8.4, 6.0, -5.6, 3.0, -4.6, -3.4, -4.6, -5.4, -5.6};
        P(scf, 6, AUBURN, 255);
        P((const double[]){-4.6, -8.4, 5.2, -8.4, 5.4, -7.4, -4.8, -7.4}, 4, AUBURN_HI, 190);
        R(-7.0, -7.6, 3.0, 3.0, AUBURN, 255);
        R(-6.8, -7.4, 1.8, 1.4, AUBURN_HI, 220);
    }

    // invulnerability shimmer
    if (invulnFrames > 0) {
        double p = 0.5 + 0.5 * std::sin((double)invulnFrames * 0.45);
        ringC(r, cx, cy - 1.0 * s, 17.0 * s, CYAN_HI, A((int)(36 + 40 * p)), 24);
        star(r, cx - 12.0 * s * dir, cy - 9.0 * s, 3.2 * s, CYAN_HI, A((int)(70 + 70 * p)));
    }
}

static inline void drawBryssa(SDL_Renderer* r, double cx, double cy, int facing, double walkPhase,
                              int invulnFrames, double scale, int alpha) {
    drawBryssaImpl(r, cx, cy, facing, walkPhase, invulnFrames, scale, alpha, bryssaCannonFlag());
}

// ============================================================================
//  LOCK-ON — Z-targeting reticle, tether, 2.0s prismatic charge, chain flash,
//  search ring, target HP pips + name (ECHO label).
// ============================================================================
static inline const Font& lockFont() {
    static Font f;
    return f;
}

static inline const char* lockDefaultName(const ch3::Ch3LockView& lk) {
    if (lk.targetIsEcho || lk.targetKind == ch3::LT_CLONE) return "ECHO";
    switch (lk.targetKind) {
        case ch3::LT_BOSS: return "MIRROR BRYSSA";
        case ch3::LT_ENEMY: return "TARGET";
        default: return "";
    }
}

static inline void drawLockOn(SDL_Renderer* r, const ch3::Ch3View& v) {
    if (!r) return;
    const ch3::Ch3LockView& lk = v.lock;
    if (!lk.active && !lk.search && !lk.suppressed && lk.chainFlash <= 0) return;
    PaintGuard pg(r);
    const int anim = v.animTimer;
    const double px = v.px, py = v.py;
    double mx = px, my = py;
    switch (v.facing) {
        case 0: my += 10.5; break;
        case 1: my -= 7.5; break;
        case 2: mx -= 12.5; break;
        case 3: mx += 12.5; break;
        default: break;
    }
    const bool echo = (lk.targetIsEcho != 0) || (lk.targetKind == ch3::LT_CLONE);
    const bool boss = (lk.targetKind == ch3::LT_BOSS);
    const bool chain = (lk.chain != 0) || (lk.chainFlash > 0);
    // Lock-on is an interaction: enemies read cyan, the boss reads champagne-amber,
    // echoes read violet, chain-lock warms toward gold.  (ROSE* is cold structure now.)
    Col base = echo ? VIOLET : (boss ? GOLD : CYAN);
    Col hi = echo ? VIOLET_HI : (boss ? AMBER_HI : CYAN_HI);
    if (chain) { base = mixCol(base, GOLD, 0.6); hi = mixCol(hi, GOLD_HI, 0.6); }

    // ---- no active lock: search ring / lock-lost feedback -------------------
    if (!lk.active) {
        if (lk.search && lk.hasCannon) {
            double dx = 0.0, dy = 1.0;
            switch (v.facing) {
                case 1: dx = 0.0; dy = -1.0; break;
                case 2: dx = -1.0; dy = 0.0; break;
                case 3: dx = 1.0; dy = 0.0; break;
                default: dx = 0.0; dy = 1.0; break;
            }
            double sx = ch3::clampd(px + dx * 58.0, 88.0, 712.0);
            double sy = ch3::clampd(py + dy * 56.0, 112.0, 514.0);
            // faint dotted tether
            for (int k = 0; k < 5; ++k) {
                double t = (anim * 0.018 + k * 0.2);
                t = t - std::floor(t);
                double ax = mx + (sx - mx) * t, ay = my + (sy - my) * t;
                disc(r, ax, ay, 1.6, CYAN_HI, 120);
            }
            double rot = anim * 0.055;
            glow(r, sx, sy, 30.0, CYAN, (int)(42 + 10 * std::sin(anim * 0.11)));
            // outer dashed ring
            for (int i = 0; i < 8; ++i) {
                double a0 = rot + i * (ch3::PI / 4.0);
                arcC(r, sx, sy, 21.0, a0, a0 + 0.42, CYAN, 165, 6, 1.6);
            }
            // inner counter-rotating arcs
            for (int i = 0; i < 4; ++i) {
                double a0 = -rot * 1.5 + i * (ch3::PI / 2.0);
                arcC(r, sx, sy, 14.0, a0, a0 + 0.62, CYAN_HI, 125, 5, 1.4);
            }
            // radar sweep
            double sw = anim * 0.11;
            arcC(r, sx, sy, 18.0, sw, sw + 0.95, CYAN, 75, 8, 5.0);
            disc(r, sx + std::cos(sw) * 18.0, sy + std::sin(sw) * 18.0, 2.0, CYAN_HI, 220);
            disc(r, sx, sy, 1.6, CYAN_HI, 230);
            // cardinal ticks
            for (int i = 0; i < 4; ++i) {
                double a = i * (ch3::PI / 2.0) + rot * 0.6;
                lineC(r, sx + std::cos(a) * 24.0, sy + std::sin(a) * 24.0,
                      sx + std::cos(a) * 29.0, sy + std::sin(a) * 29.0, CYAN_HI, 160);
            }
            return;
        }
        if (lk.suppressed && (lk.x > 1.0 || lk.y > 1.0)) {
            // lock lost: fractured crimson ring at last target
            double tx = lk.x, ty = lk.y;
            double p = 0.5 + 0.5 * std::sin(anim * 0.42);
            for (int i = 0; i < 4; ++i) {
                double a0 = -0.35 + i * (ch3::PI / 2.0) + 0.5 * p;
                arcC(r, tx, ty, 24.0, a0, a0 + 0.55, CRIMSON_HI, (int)(130 + 90 * p), 6, 2.0);
            }
            for (int i = 0; i < 4; ++i) {
                double a = i * (ch3::PI / 2.0) + 0.45;
                lineC(r, tx + std::cos(a) * 20.0, ty + std::sin(a) * 20.0,
                      tx + std::cos(a) * 28.0, ty + std::sin(a) * 28.0, AMBER_HI, (int)(130 + 80 * p));
            }
            glow(r, tx, ty, 26.0, CRIMSON, (int)(40 + 30 * p));
        }
        return;
    }

    // ---- active lock ---------------------------------------------------------
    double tx = lk.tx, ty = lk.ty;
    if (tx <= 0.0 && ty <= 0.0) { tx = lk.x; ty = lk.y; }
    const double prog = pclamp01((double)lk.timer / (double)ch3::LOCK_FRAMES);
    const bool ready = (lk.timer >= ch3::LOCK_FRAMES);
    double R = 26.0;
    if (boss || lk.targetMaxHp > 8) R = 38.0;
    else if (echo) R = 30.0;
    const double pul = 1.0 + 0.05 * std::sin(anim * 0.2);
    const double rot = anim * 0.032 * (echo ? -1.0 : 1.0) * (chain ? 1.7 : 1.0);

    // tether line from cannon muzzle to target
    {
        double ddx = tx - mx, ddy = ty - my;
        double len = std::sqrt(ddx * ddx + ddy * ddy);
        if (len > 4.0) {
            // stop slightly short of the target
            double ex = tx - ddx / len * (R * 0.55), ey = ty - ddy / len * (R * 0.55);
            // soft aura
            addBand(r, mx, my, ex, ey, 7.0, base, (int)(30 + (ready ? 22 : 0)));
            // main strands
            thickC(r, mx, my, ex, ey, 3.6, base, 96);
            thickC(r, mx, my, ex, ey, 1.8, hi, 205);
            thickC(r, mx, my, ex, ey, 0.9, WHITE, 190);
            if (chain) {
                double nx = -ddy / len, ny = ddx / len;
                thickC(r, mx + nx * 4.0, my + ny * 4.0, ex + nx * 4.0, ey + ny * 4.0, 1.2, GOLD, 190);
                thickC(r, mx - nx * 4.0, my - ny * 4.0, ex - nx * 4.0, ey - ny * 4.0, 1.2, GOLD, 190);
            }
            // travelling prismatic dashes
            for (int k = 0; k < 5; ++k) {
                double t = anim * 0.052 + k * 0.2;
                t = t - std::floor(t);
                if (t > 0.94) continue;
                double ax = mx + (ex - mx) * t, ay = my + (ey - my) * t;
                double bx = mx + (ex - mx) * (t + 0.05), by = my + (ey - my) * (t + 0.05);
                Col pc = prismRamp(t * 2.0 + anim * 0.01 + k * 0.17);
                thickC(r, ax, ay, bx, by, 2.4, pc, 220);
                star(r, ax, ay, 3.4, WHITE, 180);
            }
            // muzzle origin flare
            glow(r, mx, my, 14.0, base, 120);
            star(r, mx, my, 6.0 + 2.0 * std::sin(anim * 0.25), hi, 210);
        }
    }

    // target reticle
    {
        // 3D ground reticle: flattened shadow + ring on the polished floor
        ellipseC(r, tx + 4, ty + R * 0.92 + 4, R * 1.15, R * 0.42, SHADOW_C, 72);
        ellRingC(r, tx, ty + R * 0.95, R * 1.52 * pul, R * 0.52 * pul, base, 150, 1.8, 34);
        ellRingC(r, tx, ty + R * 0.95, R * 1.22 * pul, R * 0.42 * pul, hi, 95, 1.2, 28);
        // soft glow under reticle
        glow(r, tx, ty, R * 2.3, base, (int)(34 + (ready ? 34 : 0) + (chain ? 16 : 0)));
        // outer rotating dashed ring
        for (int i = 0; i < 12; ++i) {
            double a0 = rot + i * (ch3::PI / 6.0);
            arcC(r, tx, ty, R * 1.06 * pul, a0, a0 + 0.32, base, 190, 5, 1.7);
        }
        // corner brackets
        for (int i = 0; i < 4; ++i) {
            double a0 = rot * 1.6 + i * (ch3::PI / 2.0) + ch3::PI / 4.0;
            arcC(r, tx, ty, R * 1.28 * pul, a0 - 0.26, a0 + 0.26, hi, 235, 8, 2.6);
            arcC(r, tx, ty, R * 1.34 * pul, a0 - 0.16, a0 + 0.16, base, 130, 6, 1.2);
            // outward tick
            lineC(r, tx + std::cos(a0) * R * 1.40, ty + std::sin(a0) * R * 1.40,
                  tx + std::cos(a0) * R * 1.56, ty + std::sin(a0) * R * 1.56, hi, 150);
        }
        // cardinal ticks
        for (int i = 0; i < 4; ++i) {
            double a = i * (ch3::PI / 2.0);
            lineC(r, tx + std::cos(a) * R * 1.08, ty + std::sin(a) * R * 1.08,
                  tx + std::cos(a) * R * 1.20, ty + std::sin(a) * R * 1.20, hi, 190);
        }
        // inner rotating diamond
        for (int i = 0; i < 4; ++i) {
            double a0 = -rot * 2.1 + i * (ch3::PI / 2.0);
            double a1 = a0 + ch3::PI / 2.0;
            lineC(r, tx + std::cos(a0) * R * 0.46, ty + std::sin(a0) * R * 0.46,
                  tx + std::cos(a1) * R * 0.46, ty + std::sin(a1) * R * 0.46, hi, 170);
        }
        disc(r, tx, ty, 1.8, hi, 220);
        // crosshair
        lineC(r, tx - 4.0, ty, tx + 4.0, ty, WHITE, 190);
        lineC(r, tx, ty - 4.0, tx, ty + 4.0, WHITE, 190);

        // ---- 2.0s prismatic circular charge ---------------------------------
        const double cr = R * 1.62;
        // 3D recessed track: dark outer rim, inner shadow, bevel highlights
        ringC(r, tx, ty, cr + 3.2, Col{5, 8, 14}, 210, 44);
        ringC(r, tx, ty, cr + 2.0, Col{30, 38, 52}, 230, 44);
        ringC(r, tx, ty, cr + 1.0, FRAME_LO, 170, 44);
        ringC(r, tx, ty, cr, INK, 225, 44);
        ringC(r, tx, ty, cr - 1.6, Col{18, 26, 38}, 210, 44);
        const int SEGS = 12;
        const double slot = 2.0 * ch3::PI / SEGS;
        for (int i = 0; i < SEGS; ++i) {
            double f = ch3::clamp01(prog * SEGS - i);
            if (f <= 0.001) continue;
            double a0 = -ch3::PI / 2.0 + i * slot + 0.07;
            double a1 = a0 + (slot - 0.14) * f;
            Col sc = ready ? prismRamp(anim * 0.012 + i / (double)SEGS) : prismRamp(i / (double)SEGS + anim * 0.004);
            if (chain && !ready) sc = mixCol(sc, GOLD_HI, 0.35);
            // bevel: dark lower edge + cool top highlight around a bright core
            arcC(r, tx, ty, cr - 2.0, a0, a1, shadeCol(sc, 0.32), 230, 5, ready ? 2.2 : 1.8);
            arcC(r, tx, ty, cr, a0, a1, sc, ready ? 255 : 238, 6, ready ? 4.4 : 3.4);
            arcC(r, tx, ty, cr + 2.0, a0, a1, mixCol(sc, WHITE, 0.62), 225, 5, 1.4);
            if (f > 0.35) {
                double mid = (a0 + a1) * 0.5;
                glow(r, tx + std::cos(mid) * cr, ty + std::sin(mid) * cr, 8.0, sc, ready ? 150 : 95);
            }
        }
        // leading spark on the charge ring
        if (!ready && prog > 0.01) {
            double la = -ch3::PI / 2.0 + prog * 2.0 * ch3::PI;
            star(r, tx + std::cos(la) * cr, ty + std::sin(la) * cr, 6.5, WHITE, 235);
            glow(r, tx + std::cos(la) * cr, ty + std::sin(la) * cr, 13.0, hi, 150);
        }
        // final convergence (last 18 frames)
        if (!ready && lk.timer > ch3::LOCK_FRAMES - 18) {
            double k = (lk.timer - (ch3::LOCK_FRAMES - 18)) / 18.0;
            double r0 = cr + (1.0 - k) * 26.0;
            for (int i = 0; i < 4; ++i) {
                double a0 = -ch3::PI / 2.0 + i * (ch3::PI / 2.0) + 0.25;
                arcC(r, tx, ty, r0, a0, a0 + 0.55, CYAN_HI, (int)(110 + 130 * k), 8, 2.2);
            }
        }
        // ready pulse
        if (ready) {
            double rp = 0.5 + 0.5 * std::sin(anim * 0.42);
            ringC(r, tx, ty, cr + 4.0 + rp * 3.0, prismRamp(anim * 0.02), (int)(90 + 100 * rp), 44);
            for (int i = 0; i < 4; ++i) {
                double a = anim * 0.07 + i * (ch3::PI / 2.0);
                star(r, tx + std::cos(a) * (cr + 6.0), ty + std::sin(a) * (cr + 6.0), 7.0 + 3.0 * rp, GOLD_HI, 230);
            }
            glow(r, tx, ty, R * 2.9, hi, 95);
        }

        // ---- target name -----------------------------------------------------
        const char* rawName = (lk.targetName && lk.targetName[0]) ? lk.targetName : lockDefaultName(lk);
        char nameBuf[96];
        if (echo && rawName && rawName[0] && !strstr(rawName, "ECHO")) {
            snprintf(nameBuf, sizeof(nameBuf), "ECHO - %s", rawName);
        } else if (rawName && rawName[0]) {
            snprintf(nameBuf, sizeof(nameBuf), "%s", rawName);
        } else {
            snprintf(nameBuf, sizeof(nameBuf), "TARGET");
        }
        if (!boss) {
            const int ns = 2;
            int nw = textW(nameBuf, ns);
            int nx = (int)tx - nw / 2;
            int ny = (int)(ty - R * 1.62 - 26.0);
            if (ny < 62) ny = (int)(ty + R * 1.62 + 16.0);
            Col nc = echo ? VIOLET_HI : (boss ? AMBER_HI : SILVER_HI);
            if (chain) nc = mixCol(nc, GOLD_HI, 0.55);
            // 3D smoked-glass target card with bevel + rose-gold fittings
            glassBevel(r, nx - 13, ny - 7, nw + 26, 28, 238, echo ? VIOLET : (chain ? GOLD : base), 7.0);
            fillR(r, nx - 6, ny - 4, nw + 12, 1, nc, 110);
            fillR(r, nx - 6, ny + 17, nw + 12, 1, nc, 65);
            // end diamonds
            diamond(r, nx - 19, ny + 7, 3.6, 3.8, nc, 240);
            diamond(r, nx - 19, ny + 7, 1.4, 1.6, WHITE, 230);
            diamond(r, nx + nw + 19, ny + 7, 3.6, 3.8, nc, 240);
            diamond(r, nx + nw + 19, ny + 7, 1.4, 1.6, WHITE, 230);
            text(r, lockFont(), nameBuf, nx, ny, ns, nc, 255);
        }

        // ---- HP pips / mini bar ---------------------------------------------
        const int mh = lk.targetMaxHp;
        const int hp = ch3::clampi(lk.targetHp, 0, mh > 0 ? mh : 0);
        if (mh > 0 && !boss) {
            if (mh <= 8) {
                const int pipW = 9;
                const int total = mh * pipW;
                int sx = (int)tx - total / 2 + pipW / 2;
                int sy = (int)(ty + R * 1.62 + 12.0);
                for (int i = 0; i < mh; ++i) {
                    int cx0 = sx + i * pipW;
                    if (i < hp) {
                        diamond(r, cx0, sy, 3.6, 4.2, CRIMSON, 255);
                        diamond(r, cx0, sy, 2.0, 2.5, CRIMSON_HI, 255);
                        diamond(r, cx0 - 0.8, sy - 1.0, 0.8, 1.0, Col{255, 226, 220}, 230);
                    } else {
                        diamond(r, cx0, sy, 3.6, 4.2, Col{26, 16, 24}, 235);
                        diamondO(r, cx0, sy, 3.6, 4.2, Col{120, 78, 88}, 190);
                    }
                }
                fillR(r, sx - pipW / 2 - 4, sy + 6, total + 8, 1, INK, 130);
            } else {
                int bw = 64, bh = 6;
                int bx = (int)tx - bw / 2, by = (int)(ty + R * 1.62 + 10.0);
                fillR(r, bx - 3, by - 3, bw + 6, bh + 6, Col{8, 11, 18}, 235);
                boxR(r, bx - 3, by - 3, bw + 6, bh + 6, FRAME_LO, 225);
                fillR(r, bx - 3, by - 3, bw + 6, 1, KEYLIGHT, 95);
                fillR(r, bx - 3, by + bh + 2, bw + 6, 1, SHADOW_C, 220);
                int fw = (int)((double)bw * hp / (double)mh);
                fillR(r, bx, by, fw, bh, CRIMSON, 255);
                fillR(r, bx, by, fw, 2, CRIMSON_HI, 230);
                fillR(r, bx + fw - 2, by, 2, bh, AMBER_HI, 200);
            }
        }

        // ---- chain flash -----------------------------------------------------
        if (lk.chainFlash > 0) {
            double k = pclamp01(lk.chainFlash / 20.0);
            double rr = cr + (1.0 - k) * 30.0;
            ringC(r, tx, ty, rr, GOLD_HI, (int)(230 * k), 40);
            ringC(r, tx, ty, rr + 5.0, CYAN_HI, (int)(150 * k), 40);
            star(r, tx, ty, 14.0 + (1.0 - k) * 22.0, GOLD_HI, (int)(240 * k));
            for (int i = 0; i < 8; ++i) {
                double a = i * (ch3::PI / 4.0) + 0.2;
                double d0 = rr + 4.0, d1 = rr + 14.0 + (1.0 - k) * 12.0;
                thickC(r, tx + std::cos(a) * d0, ty + std::sin(a) * d0,
                       tx + std::cos(a) * d1, ty + std::sin(a) * d1, 2.0, GOLD_HI, (int)(230 * k));
            }
            if (!boss) {
                int tyy = (int)(ty - R * 1.62 - 50.0);
                if (tyy < 62) tyy = (int)(ty + R * 1.62 + 26.0);
                textC(r, lockFont(), "CHAIN LOCK", (int)tx, tyy, 2, mixCol(GOLD_HI, WHITE, 0.2), (int)(255 * k));
            }
        }

        // visor-HUD arc around Bryssa
        {
            double vr = 17.0 + 1.5 * std::sin(anim * 0.18);
            arcC(r, px, py, vr, anim * 0.1, anim * 0.1 + 1.1, base, 150, 10, 1.8);
            arcC(r, px, py, vr, anim * 0.1 + ch3::PI, anim * 0.1 + ch3::PI + 0.8, hi, 110, 8, 1.4);
            for (int i = 0; i < 3; ++i) {
                double a = anim * 0.13 + i * 2.094;
                disc(r, px + std::cos(a) * vr, py + std::sin(a) * vr, 1.8, hi, 210);
            }
        }
    }
}

// ============================================================================
//  PRISM CANNON BEAM — layered white core + refracted edges, muzzle flare,
//  impact starburst, chromatic afterglow.  (v.beam: timer starts 22 → 0)
// ============================================================================
static inline void drawPrismBeam(SDL_Renderer* r, const ch3::Ch3View& v) {
    const ch3::Ch3BeamView& b = v.beam;
    if (!r || !b.active) return;
    PaintGuard pg(r);
    double age = (double)b.age;
    if (age <= 0.0) age = (double)(22 - b.timer);
    age = ch3::clampd(age, 0.0, 22.0);
    const double p = age / 22.0;
    double env;
    if (age < 2.0) env = 0.62 + 0.38 * (age / 2.0);
    else if (age < 12.0) env = 1.0;
    else env = ch3::clamp01(1.0 - (age - 12.0) / 10.0);
    env = ch3::easeOutCubic(env);
    const double powerK = ch3::clamp01((double)b.power / 100.0);
    env *= powerK;
    if (env <= 0.01) return;

    const bool chain = (b.chain != 0);
    const Col accA = chain ? GOLD : CYAN_HI;
    const Col accB = chain ? GOLD_HI : VIOLET_HI;
    const Col accC = chain ? GOLD_HI : CYAN_HI;
    const double x0 = b.x0, y0 = b.y0, x1 = b.x1, y1 = b.y1;
    double dx = x1 - x0, dy = y1 - y0;
    double len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0) { len = 1.0; dx = 1.0; dy = 0.0; }
    const double ux = dx / len, uy = dy / len;
    const double nx = -uy, ny = ux;
    const double flash = (age < 5.0) ? (1.0 - age / 5.0) : 0.0;

    // ---- screen-space chromatic wash / afterglow -----------------------------
    {
        // faint additive wash along the beam's corridor
        addBand(r, x0, y0, x1, y1, 46.0, accB, (int)(20 * env));
        addBand(r, x0, y0, x1, y1, 34.0, accC, (int)(22 * env));
        // full-screen flash on the first frames (very subtle)
        if (flash > 0.01) {
            SDL_BlendMode prev;
            SDL_GetRenderDrawBlendMode(r, &prev);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
            setCol(r, mixCol(CYAN, AMBER_HI, 0.35), (int)(16 * flash));
            SDL_Rect full = {0, 56, 800, 508};
            SDL_RenderFillRect(r, &full);
            SDL_SetRenderDrawBlendMode(r, prev);
        }
        // chromatic ghost lines offset perpendicular
        double go = 3.0 + 2.0 * p;
        addLine(r, x0 + nx * go, y0 + ny * go, x1 + nx * go, y1 + ny * go, AMBER, (int)(44 * env), 3.0);
        addLine(r, x0 - nx * go, y0 - ny * go, x1 - nx * go, y1 - ny * go, CYAN, (int)(52 * env), 3.0);
    }

    // ---- outer aura bands -----------------------------------------------------
    addBand(r, x0, y0, x1, y1, 24.0 * (0.7 + 0.3 * env), VIOLET, (int)(28 * env));
    addBand(r, x0, y0, x1, y1, 17.0, accA, (int)(30 * env));
    addBand(r, x0, y0, x1, y1, 12.5, CYAN, (int)(34 * env));
    addBand(r, x0, y0, x1, y1, 7.0, CYAN_HI, (int)(52 * env));
    addBand(r, x0, y0, x1, y1, 3.0, WHITE, (int)(96 * env));

    // ---- solid layered beam ---------------------------------------------------
    {
        double w1 = (2.4 + 2.8 * env) * (0.8 + 0.35 * flash);
        thickC(r, x0, y0, x1, y1, w1 + 5.0, VIOLET, (int)(70 * env));
        thickC(r, x0, y0, x1, y1, w1 + 2.6, accA, (int)(120 * env));
        thickC(r, x0, y0, x1, y1, w1 + 0.8, CYAN, (int)(225 * env));
        thickC(r, x0, y0, x1, y1, w1 * 0.56, CYAN_HI, (int)(245 * env));
        thickC(r, x0, y0, x1, y1, std::max(1.2, w1 * 0.28), WHITE, (int)(255 * env));
        if (chain) {
            thickC(r, x0, y0, x1, y1, w1 + 1.8, GOLD, (int)(110 * env));
        }
    }

    // ---- refracted prism ribbons along the beam ------------------------------
    {
        static const Col RIB[3] = {{255, 224, 172}, {188, 250, 255}, {206, 180, 255}};
        const int SAMPLES = 16;
        for (int rib = 0; rib < 3; ++rib) {
            double prevX = 0.0, prevY = 0.0;
            bool hasPrev = false;
            for (int i = 0; i <= SAMPLES; ++i) {
                double s = (double)i / (double)SAMPLES;
                double phase = s * 9.0 - age * 0.72 + rib * 2.13;
                double off = std::sin(phase) * (4.5 + 2.2 * std::sin(s * 5.0 + rib * 1.7 + age * 0.2));
                off += (rib - 1) * 2.0;
                double px = x0 + dx * s + nx * off;
                double py = y0 + dy * s + ny * off;
                if (hasPrev) {
                    addLine(r, prevX, prevY, px, py, RIB[rib], (int)(150 * env * (1.0 - 0.35 * std::fabs(s - 0.55))), 1.8);
                }
                prevX = px; prevY = py; hasPrev = true;
            }
        }
    }

    // ---- muzzle flare ---------------------------------------------------------
    {
        double ma = env * (0.75 + 0.5 * flash);
        glow(r, x0, y0, 34.0 + 10.0 * flash, CYAN_HI, (int)(120 * ma));
        glow(r, x0, y0, 24.0, AMBER, (int)(80 * ma));
        glow(r, x0, y0, 18.0, VIOLET_HI, (int)(70 * ma));
        disc(r, x0, y0, 4.0 + 2.5 * flash, WHITE, (int)(240 * ma));
        star(r, x0, y0, 14.0 + 8.0 * flash, CYAN_HI, (int)(230 * ma), age * 0.12);
        // expanding muzzle ring
        double mr = 8.0 + age * 3.0;
        ringC(r, x0, y0, mr, accC, (int)(190 * (1.0 - p) * env), 28);
        // short forward spikes
        for (int i = 0; i < 6; ++i) {
            double a = std::atan2(uy, ux) + (i - 2.5) * 0.34;
            double l0 = 8.0, l1 = 18.0 + 10.0 * flash;
            thickC(r, x0 + std::cos(a) * l0, y0 + std::sin(a) * l0,
                   x0 + std::cos(a) * l1, y0 + std::sin(a) * l1, 1.8, accC, (int)(190 * ma));
        }
    }

    // ---- impact starburst -----------------------------------------------------
    {
        const double ia = env;
        const double ix = x1, iy = y1;
        // big glow
        glow(r, ix, iy, 62.0 + 18.0 * flash, CYAN_HI, (int)(105 * ia));
        glow(r, ix, iy, 46.0, accA, (int)(88 * ia));
        glow(r, ix, iy, 40.0, VIOLET_HI, (int)(66 * ia));
        glow(r, ix, iy, 24.0, WHITE, (int)(120 * ia));

        // expanding rings
        double r1 = 9.0 + age * 2.4;
        ringC(r, ix, iy, r1, WHITE, (int)(235 * (1.0 - p) * ia), 44);
        ringC(r, ix, iy, r1 + 4.0, accC, (int)(180 * (1.0 - p) * ia), 44);
        double r2 = 5.0 + age * 1.7;
        ringC(r, ix, iy, r2, accA, (int)(215 * (1.0 - p * 0.85) * ia), 36);
        double r3 = 14.0 + age * 3.3;
        ringC(r, ix, iy, r3, accB, (int)(150 * (1.0 - p) * ia), 44);
        // chromatic split rings
        ringC(r, ix + 2.4, iy + 1.4, r1 + 1.0, AMBER, (int)(150 * (1.0 - p) * ia), 36);
        ringC(r, ix - 2.4, iy - 1.4, r1 + 1.0, CYAN, (int)(160 * (1.0 - p) * ia), 36);

        // radial starburst spikes (two rotated passes for prismatic feel)
        const int RAYS = 14;
        for (int pass = 0; pass < 2; ++pass) {
            for (int i = 0; i < RAYS; ++i) {
                double a = i * (2.0 * ch3::PI / RAYS) + age * 0.045 + pass * 0.12;
                double hsh = phash01((unsigned)(i * 37 + pass * 101 + 7));
                double l0 = 6.0 + 4.0 * p;
                double l1 = 16.0 + 24.0 * ia * (0.55 + 0.75 * hsh) + 8.0 * flash;
                Col rc = (pass == 0) ? ((i & 1) ? CYAN_HI : WHITE) : ((i % 3 == 0) ? accA : ((i % 3 == 1) ? accB : accC));
                double ca2 = (pass == 0) ? 1.0 : 0.72;
                thickC(r, ix + std::cos(a) * l0, iy + std::sin(a) * l0,
                       ix + std::cos(a) * l1, iy + std::sin(a) * l1,
                       (pass == 0 ? 2.4 : 3.4), rc, (int)(225 * ia * ca2 * (1.0 - 0.55 * p)));
                if (pass == 0 && (i & 1) == 0) {
                    star(r, ix + std::cos(a) * l1, iy + std::sin(a) * l1, 4.5 + 2.0 * (1.0 - p), rc, (int)(210 * ia));
                }
            }
        }

        // prismatic petals flying outward
        for (int i = 0; i < 9; ++i) {
            double a = i * (2.0 * ch3::PI / 9.0) + 0.3 + age * 0.03;
            double d = 12.0 + ch3::easeOutCubic(p) * (26.0 + 18.0 * phash01((unsigned)(i * 17 + 5)));
            double px = ix + std::cos(a) * d, py = iy + std::sin(a) * d;
            Col pc = prismRamp(i / 9.0 + age * 0.02);
            double sz = (6.5 - 3.0 * p) * ia;
            diamond(r, px, py, sz * 0.62, sz * 1.25, pc, (int)(225 * (1.0 - 0.6 * p) * ia));
            diamond(r, px, py, sz * 0.28, sz * 0.62, WHITE, (int)(210 * (1.0 - 0.6 * p) * ia));
            glow(r, px, py, 12.0, pc, (int)(95 * (1.0 - p) * ia));
        }

        // deterministic sparks
        for (int i = 0; i < 16; ++i) {
            double a = phash01((unsigned)(i * 53 + 11)) * 2.0 * ch3::PI;
            double spd = 22.0 + 34.0 * phash01((unsigned)(i * 29 + 3));
            double d = 6.0 + ch3::easeOutCubic(p) * spd;
            double px = ix + std::cos(a) * d, py = iy + std::sin(a) * d + 10.0 * p * p;
            Col sc = prismRamp(i / 16.0 + 0.1);
            int sa = (int)(240 * (1.0 - p) * ia);
            if (sa <= 0) continue;
            thickC(r, px, py, px - std::cos(a) * 5.0, py - std::sin(a) * 5.0, 1.8, sc, sa);
            disc(r, px, py, 1.5, WHITE, sa);
        }

        // scorch mark + dust shock ring on the floor under the impact
        ellipseC(r, ix + 6, iy + 18, 34 * (0.5 + 0.5 * env), 12 * (0.5 + 0.5 * env), SHADOW_C, (int)(95 * env));
        ellipseC(r, ix + 3, iy + 16, 22 * (0.5 + 0.5 * env), 8 * (0.5 + 0.5 * env), Col{44, 22, 16}, (int)(110 * env));
        ellRingC(r, ix, iy + 16, (30 + 40 * p) * env, (11 + 14 * p) * env, accC, (int)(150 * env * (1 - p * 0.5)), 2.4, 32);
        ellRingC(r, ix, iy + 16, (18 + 26 * p) * env, (7 + 9 * p) * env, AMBER_HI, (int)(120 * env * (1 - p * 0.5)), 1.8, 28);
        // ground ring (flattened ellipse) at the impact
        ellipseC(r, ix, iy + 10.0, 14.0 + 24.0 * p, 5.0 + 8.0 * p, accB, (int)(90 * (1.0 - p) * ia));
        ellipseC(r, ix, iy + 10.0, 10.0 + 16.0 * p, 3.2 + 5.0 * p, accA, (int)(130 * (1.0 - p) * ia));

        // white-hot core
        if (p < 0.72) {
            double cs = (1.0 - p / 0.72);
            disc(r, ix, iy, 5.0 + 11.0 * cs * (0.6 + 0.4 * flash), WHITE, (int)(235 * cs * ia));
            star(r, ix, iy, 18.0 + 16.0 * cs, WHITE, (int)(235 * cs * ia), age * 0.09);
        }
        // lingering embers
        if (p > 0.45) {
            double k = (p - 0.45) / 0.55;
            for (int i = 0; i < 6; ++i) {
                double a = i * 1.047 + 0.6;
                double d = 8.0 + 14.0 * k;
                star(r, ix + std::cos(a) * d, iy + std::sin(a) * d - 8.0 * k, 3.0 * (1.0 - k * 0.5),
                     prismRamp(i / 6.0 + 0.2), (int)(160 * (1.0 - k)));
            }
        }
    }
}

// (namespace continues — HUD below)

// ============================================================================
//  HUD — "HUNTRESS terminal, cold with warm focus" (2026-12-26 art direction)
//    · top bar: calm ink-glass strip + cold steel hairline; red hearts in simple
//      wells; amber keys / Big Key / shards (interactive / collectible); room
//      code + name in ice-cyan / silver; cold prism-cannon instrument readout
//      (amber = READY / chain, cyan = locking / search, crimson = lost / cool).
//      No rose-gold bevels, jewels, gold studs or ornate frames.
//    · bottom strip: dark glass prompt pill with amber keycap + amber prompt
//      (interactive), restrained contextual lock line, cold control chips.
//    · room toast: clean glass plaque, cold hairline rule, ice/cyan type.
//  bossMode=true: only the left cluster + bottom strip are drawn; the region
//  x >= 320, y < 56 is left empty for the cinema boss bar.
// ============================================================================
static inline void hudIconWell(SDL_Renderer* r, double cx, double cy, double w, double h, const Col& rim, int alpha = 255) {
    int x = (int)std::lround(cx - w * 0.5), y = (int)std::lround(cy - h * 0.5);
    int iw = (int)std::lround(w), ih = (int)std::lround(h);
    // simple recessed socket: flat dark glass, one cold hairline; the rim only
    // warms when the collectible in it is held.
    for (int yy = 0; yy < ih; ++yy) {
        double t = (double)yy / (double)std::max(1, ih - 1);
        fillR(r, x, y + yy, iw, 1, mixCol(Col{14, 23, 34}, Col{6, 10, 17}, t), (int)(alpha * 0.92));
    }
    fillR(r, x, y, iw, 1, SHADOW_C, (int)(alpha * 0.78));
    fillR(r, x, y, 1, ih, SHADOW_C, (int)(alpha * 0.6));
    boxR(r, x, y, iw, ih, mixCol(SILVER_LO, rim, 0.42), (int)(alpha * 0.40));
    fillR(r, x + 1, y + ih - 1, iw - 2, 1, rim, (int)(alpha * 0.20));
}

static inline void hudDivider(SDL_Renderer* r, int x, int y0, int y1, bool warm = false) {
    // quiet 1px cold rule between HUD clusters (no 3D bar, no diamond stud)
    (void)warm;
    fillR(r, x, y0, 1, y1 - y0, mixCol(STEEL, SILVER_LO, 0.35), 120);
    fillR(r, x + 1, y0, 1, y1 - y0, SHADOW_C, 80);
}

static inline int drawKeycap(SDL_Renderer* r, const Font& f, int x, int y, const char* label, int alpha = 255) {
    int w = textW(label, 1) + 12;
    // clean cold keycap: dark ink glass body, steel hairline, ice-white legend
    fillR(r, x + 1, y + 2, w, 17, SHADOW_C, (int)(alpha * 0.5));
    for (int i = 0; i < 17; ++i) {
        double t = (double)i / 16.0;
        fillR(r, x, y + i, w, 1, mixCol(Col{26, 38, 54}, Col{12, 18, 28}, t), (int)(alpha * 0.96));
    }
    fillR(r, x + 1, y + 1, w - 2, 1, KEYLIGHT, (int)(alpha * 0.22));
    fillR(r, x, y + 16, w, 1, SILVER_LO, (int)(alpha * 0.55));
    boxR(r, x, y, w, 17, STEEL, (int)(alpha * 0.72));
    text(r, f, label, x + 6, y + 4, 1, SILVER_HI, alpha, true);
    return w;
}

// Prompt keycap: clean amber interactive cap (the primary "you can act" signal).
static inline int drawPromptKeycap(SDL_Renderer* r, const Font& f, int x, int y, const char* label, int alpha = 255) {
    int tw = textW(label, 2);
    int w = tw + 22, h = 24;
    // restrained warm halo + shadow
    glow(r, x + w * 0.5, y + h * 0.5, w * 0.62, AMBER, (int)(alpha * 0.26), 0.62);
    fillR(r, x + 2, y + 3, w, h, SHADOW_C, (int)(alpha * 0.55));
    for (int i = 0; i < h; ++i) {
        double t = (double)i / (h - 1);
        fillR(r, x, y + i, w, 1, mixCol(Col{52, 39, 22}, Col{22, 16, 10}, t), alpha);
    }
    fillR(r, x + 1, y + 1, w - 2, 1, AMBER_HI, (int)(alpha * 0.55));
    fillR(r, x, y + h - 1, w, 1, AMBER_LO, alpha);
    boxR(r, x, y, w, h, AMBER_HI, (int)(alpha * 0.92));
    fillR(r, x + 1, y + 1, 2, h - 2, AMBER, (int)(alpha * 0.7));
    fillR(r, x, y, 2, 2, INK, alpha);
    fillR(r, x + w - 2, y, 2, 2, INK, alpha);
    fillR(r, x, y + h - 2, 2, 2, INK, alpha);
    fillR(r, x + w - 2, y + h - 2, 2, 2, INK, alpha);
    text(r, f, label, x + 11 + 1, y + 6 + 1, 2, Col{16, 10, 4}, (int)(alpha * 0.9), false);
    text(r, f, label, x + 11, y + 6, 2, AMBER_HI, alpha, false);
    return w;
}

static inline void drawHudControls(SDL_Renderer* r, const Font& f, int cx, int y, int alpha, bool noUse = false) {
    // [WASD] MOVE   [SPACE] FIRE   [E] OPEN   [SHIFT] LOCK
    struct Chip { const char* key; const char* lbl; };
    static const Chip CH[4] = {
        {"WASD", "MOVE"}, {"SPACE", "FIRE"}, {"E", "OPEN"}, {"SHIFT", "LOCK"}
    };
    // Boss mode: no chests/urns to open — drop the inapplicable [E] OPEN chip.
    int order[4] = {0, 1, 2, 3};
    int n = 4;
    if (noUse) { order[0] = 0; order[1] = 1; order[2] = 3; n = 3; }
    int widths[4], labels[4];
    int total = 0;
    for (int i = 0; i < n; ++i) {
        widths[i] = textW(CH[order[i]].key, 1) + 12;
        labels[i] = textW(CH[order[i]].lbl, 1);
        total += widths[i] + 6 + labels[i];
        if (i < n - 1) total += 16;
    }
    int x = cx - total / 2;
    for (int i = 0; i < n; ++i) {
        x += drawKeycap(r, f, x, y, CH[order[i]].key, alpha);
        x += 6;
        text(r, f, CH[order[i]].lbl, x, y + 5, 1, mixCol(SILVER, SILVER_HI, 0.35), alpha, true);
        x += labels[i] + 16;
    }
}

static inline void drawHudCannonPanel(SDL_Renderer* r, const Font& f, const ch3::Ch3View& v) {
    const ch3::Ch3LockView& lk = v.lock;
    const int anim = v.animTimer;
    const int bx = 552, bw = 234;
    // status LED + header (cold instrument readout)
    Col hc = v.hasCannon ? mixCol(SILVER, STEEL, 0.45) : SILVER_LO;
    {
        double led = 0.5 + 0.5 * std::sin(anim * 0.14);
        Col lc = !v.hasCannon ? SILVER_LO
               : (lk.active ? (lk.timer >= ch3::LOCK_FRAMES ? GOLD_HI : CYAN_HI)
                            : (lk.cooldown > 0 ? CRIMSON : CYAN));
        glow(r, bx - 7, 16, 8, lc, (int)(32 + 28 * led));
        disc(r, bx - 7, 16, 2.2, lc, 230);
        disc(r, bx - 8, 15, 0.8, WHITE, 200);
    }
    text(r, f, "PRISM CANNON", bx, 11, 1, hc, 255, true);
    char st[48];
    Col sc = SILVER_LO;
    double remain = (double)(ch3::LOCK_FRAMES - lk.timer) / 60.0;
    if (remain < 0.0) remain = 0.0;
    if (!v.hasCannon) {
        snprintf(st, sizeof(st), "LOCK 2.0s");
        sc = SILVER_LO;
    } else if (lk.chainFlash > 0) {
        snprintf(st, sizeof(st), "CHAIN LOCK");
        sc = mixCol(GOLD_HI, WHITE, 0.25 + 0.25 * std::sin(anim * 0.5));
    } else if (lk.active) {
        if (lk.timer >= ch3::LOCK_FRAMES) {
            double pu = 0.5 + 0.5 * std::sin(anim * 0.42);
            snprintf(st, sizeof(st), "READY");
            sc = mixCol(GOLD_HI, WHITE, 0.35 + 0.45 * pu);
        } else if (lk.chain) {
            snprintf(st, sizeof(st), "CHAIN %.1fs", remain);
            sc = GOLD_HI;
        } else {
            snprintf(st, sizeof(st), "LOCKING %.1fs", remain);
            sc = CYAN_HI;
        }
    } else if (lk.cooldown > 0) {
        snprintf(st, sizeof(st), "RECHARGING");
        sc = mixCol(CRIMSON, SILVER, 0.42);
    } else if (lk.suppressed) {
        snprintf(st, sizeof(st), "LOCK LOST");
        sc = CRIMSON_HI;
    } else if (lk.search) {
        snprintf(st, sizeof(st), "SEARCHING");
        sc = CYAN;
    } else {
        snprintf(st, sizeof(st), "HOLD SHIFT");
        sc = mixCol(SILVER, CYAN, 0.12);
    }
    textR(r, f, st, bx + bw, 11, 1, sc, 255, true);

    // ---- cold instrument charge bar: 1px steel frame + dark recess, 20 segments ----
    const int by = 23, bh = 11;
    fillR(r, bx - 1, by - 1, bw + 2, bh + 2, Col{6, 10, 17}, 235);
    boxR(r, bx - 1, by - 1, bw + 2, bh + 2, STEEL, 76);
    for (int i = 0; i < bh; ++i) {
        double t = (double)i / (bh - 1);
        fillR(r, bx, by + i, bw, 1, mixCol(Col{4, 7, 12}, Col{8, 13, 21}, t), 255);
    }
    const int SEG = 20;
    double segW = (double)(bw - 2) / SEG;
    double frac = 0.0;
    int mode = 0; // 0 idle, 1 charging, 2 ready, 3 cooldown, 4 search, 5 locked(no cannon)
    if (!v.hasCannon) mode = 5;
    else if (lk.active && lk.timer >= ch3::LOCK_FRAMES) { mode = 2; frac = 1.0; }
    else if (lk.active) { mode = 1; frac = ch3::clamp01((double)lk.timer / (double)ch3::LOCK_FRAMES); }
    else if (lk.cooldown > 0) { mode = 3; frac = ch3::clamp01(1.0 - (double)lk.cooldown / (double)ch3::LOCK_COOLDOWN); }
    else if (lk.search) mode = 4;

    auto segFill = [&](int sx, int sw, int sy, int sh, const Col& c, int a, bool brightTop) {
        if (sw < 1 || sh < 2) return;
        fillR(r, sx, sy, sw, sh, shadeCol(c, 0.46), a);
        fillR(r, sx, sy + 1, sw, sh - 3 > 0 ? sh - 3 : 1, c, a);
        if (brightTop) fillR(r, sx, sy + 1, sw, 1, mixCol(c, WHITE, 0.66), (int)(a * 0.9));
        fillR(r, sx, sy + sh - 1, sw, 1, shadeCol(c, 0.32), a);
    };
    for (int i = 0; i < SEG; ++i) {
        int sx = bx + 2 + (int)std::lround(i * segW);
        int sw = (int)segW - 2;
        if (sw < 1) sw = 1;
        double fg = ch3::clamp01(frac * SEG - i);
        double segT = (SEG > 1) ? (double)i / (double)(SEG - 1) : 0.0;
        if (mode == 5) {
            // empty offline bar: just quiet segment gaps over the dark recess
            fillR(r, sx + sw, by + 2, 1, bh - 4, Col{3, 5, 8}, 255);
        } else if (mode == 3) {
            fillR(r, sx, by + 2, sw, bh - 4, Col{10, 15, 23}, 255);
            if (fg > 0.02) segFill(sx, (int)(sw * fg + 0.5), by + 2, bh - 4, mixCol(CRIMSON, CRIMSON_LO, 0.42), 220, true);
        } else if (mode == 2) {
            double pu = 0.5 + 0.5 * std::sin(anim * 0.42);
            Col c = mixCol(AMBER, GOLD_HI, 0.35 + 0.35 * pu);
            c = mixCol(c, AMBER_HI, segT * 0.55);
            segFill(sx, sw, by + 2, bh - 4, c, (int)(238 + 14 * pu), true);
        } else if (mode == 1) {
            if (fg > 0.02) {
                // charging = cyan; chain charge = amber (matches READY / chain status)
                Col c = lk.chain ? mixCol(AMBER, GOLD_HI, segT) : mixCol(CYAN, CYAN_HI, segT);
                segFill(sx, (int)(sw * fg + 0.5), by + 2, bh - 4, c, 245, true);
            } else {
                fillR(r, sx, by + 2, sw, bh - 4, Col{9, 16, 25}, 255);
                fillR(r, sx, by + 2, sw, 1, SILVER_LO, 28);
            }
        } else if (mode == 4) {
            double sh = 0.5 + 0.5 * std::sin(anim * 0.16 - i * 0.55);
            fillR(r, sx, by + 2, sw, bh - 4, Col{9, 20, 30}, 255);
            fillR(r, sx, by + 2, sw, bh - 4, CYAN, (int)(18 + 34 * sh));
            fillR(r, sx, by + 2, sw, 1, CYAN_HI, (int)(42 + 52 * sh));
        } else {
            // idle: quiet segment gaps only (no bright segment caps)
            fillR(r, sx + sw, by + 2, 1, bh - 4, Col{3, 5, 8}, 255);
        }
    }
    // tick marks under the bar
    for (int i = 0; i <= 2; ++i) fillR(r, bx + (int)(i * (bw - 1) / 2.0), by + bh + 2, 1, 2, SILVER_LO, 70);
    if (mode == 1 || mode == 2) {
        // leading edge: clean 2px tick + restrained halo (no star / rainbow)
        int lx = bx + 2 + (int)(frac * (bw - 4));
        Col lc = (mode == 2) ? GOLD_HI : (lk.chain ? GOLD_HI : CYAN_HI);
        glow(r, lx, by + bh * 0.5, 11.0, lc, mode == 2 ? 82 : 58, 0.8);
        fillR(r, lx - 1, by + 1, 2, bh - 2, mixCol(lc, WHITE, 0.55), 235);
        if (mode == 2) {
            double pu = 0.5 + 0.5 * std::sin(anim * 0.42);
            boxR(r, bx - 2, by - 2, bw + 4, bh + 4, GOLD_HI, (int)(48 + 74 * pu));
        }
    }
    // row 3: helper text
    const char* hint = "";
    Col hcol = SILVER_LO;
    if (!v.hasCannon) { hint = "NOT YET FOUND"; hcol = SILVER_LO; }
    else if (lk.active) {
        if (lk.timer >= ch3::LOCK_FRAMES) { hint = "TARGET LOCKED - FIRE"; hcol = GOLD_HI; }
        else if (lk.chain) { hint = "CHAIN LOCK - HOLD SHIFT"; hcol = GOLD; }
        else { hint = "HOLD SHIFT - 2.0s CHARGE"; hcol = CYAN; }
    } else if (lk.cooldown > 0) { hint = "PRISM CORE RECHARGING"; hcol = mixCol(CRIMSON, SILVER, 0.42); }
    else if (lk.suppressed) { hint = "RELEASE SHIFT TO RESET"; hcol = CRIMSON_HI; }
    else if (lk.search) { hint = "NO LOCK - FACE A TARGET"; hcol = CYAN; }
    else { hint = "HOLD SHIFT TO LOCK  -  2.0s CHARGE"; hcol = mixCol(SILVER_LO, SILVER, 0.42); }
    text(r, f, hint, bx, 39, 1, hcol, 218, true);
}

static inline void drawHudTopBar(SDL_Renderer* r, const Font& f, const ch3::Ch3View& v, bool bossMode) {
    const int anim = v.animTimer;
    // backdrop: calm ink-glass strip — subtle navy gradient + cold steel hairline.
    // No bevels, rose-gold fittings, jewels, gold studs or ornate frames.
    vgrad(r, 0, 0, 800, 56, Col{8, 13, 21}, 248, Col{3, 5, 9}, 255);
    fillR(r, 0, 0, 800, 1, SILVER_HI, 20);
    fillR(r, 0, 54, 800, 1, SHADOW_C, 150);
    fillR(r, 0, 55, 800, 1, mixCol(STEEL, CYAN_LO, 0.35), 120);
    fillR(r, 300, 55, 200, 1, CYAN, 52);
    fillR(r, 360, 55, 80, 1, CYAN_HI, 82);

    // ---- left: hearts (red pixel hearts in simple dark wells) ----
    int maxH = ch3::clampi(v.maxHp, 1, 8);
    int hp = ch3::clampi(v.hp, 0, maxH);
    double lowPulse = (hp <= 2) ? (0.5 + 0.5 * std::sin(anim * 0.24)) : 0.0;
    for (int i = 0; i < maxH && i < 6; ++i) {
        bool full = (i < hp);
        double hx = 28.0 + i * 19.0;
        hudIconWell(r, hx, 26.5, 17, 17, full ? CRIMSON : SILVER_LO, 255);
        if (full) glow(r, hx, 26.5, 10 + 4 * lowPulse, CRIMSON, (int)(10 + 24 * lowPulse), 0.9);
        drawHeartIcon(r, hx, 26.5, 2, full, full ? lowPulse : 0.0);
    }
    // ---- separator -----------------------------------------------------------
    hudDivider(r, 139, 13, 41, false);

    // ---- left: small keys (amber = interactive / collectible) ----------------
    double kp = (v.keyFlash > 0) ? (double)v.keyFlash / 45.0 : 0.0;
    for (int i = 0; i < ch3::SMALL_KEY_TOTAL && i < 3; ++i) {
        bool have = i < v.smallKeys;
        double kx = 152.0 + i * 18.0;
        hudIconWell(r, kx, 25.0, 15, 18, have ? mixCol(AMBER, GOLD_LO, 0.3) : SILVER_LO, 255);
        if (have) glow(r, kx, 25, 8.5, AMBER, (int)(9 + 16 * kp));
        drawSmallKeyIcon(r, kx, 25.0, 1.05, have, 255, have ? kp : 0.0);
    }
    hudDivider(r, 185, 13, 41, false);

    // ---- left: Big Key -------------------------------------------------------
    double bp = (v.itemFlash > 0) ? (double)v.itemFlash / 70.0 : kp;
    hudIconWell(r, 198.0, 27.0, 22, 22, v.bigKey ? mixCol(AMBER, GOLD_LO, 0.3) : SILVER_LO, 255);
    if (v.bigKey) glow(r, 198, 27, 12, AMBER, (int)(12 + 18 * bp));
    drawBigKeyIcon(r, 198.0, 27.0, 0.98, v.bigKey != 0, 255, v.bigKey ? bp : 0.0);
    hudDivider(r, 215, 13, 41, false);

    // ---- left: 4 Energy Trigger Shard slots ----------------------------------
    double sp = (v.itemFlash > 0) ? (double)v.itemFlash / 70.0 : 0.0;
    for (int i = 0; i < ch3::SHARD_COUNT && i < 4; ++i) {
        bool have = ((v.shardMask >> i) & 1u) != 0u;
        double pulse = sp > 0.01 ? sp : (have ? 0.18 + 0.18 * std::sin(anim * 0.11 + i * 1.3) : 0.0);
        double sx = 230.0 + i * 20.0;
        hudIconWell(r, sx, 27.0, 17, 20, have ? mixCol(AMBER, GOLD_LO, 0.35) : SILVER_LO, 255);
        if (have) glow(r, sx, 27, 10 + 2 * pulse, shardAccent(i), (int)(6 + 14 * pulse));
        drawShardIcon(r, sx, 27.0, 7.2, i, have, 255, pulse);
    }

    if (bossMode) return;

    // ---- right: room block (ice-cyan floor / ice-white code / silver name) ----
    const ch3::Ch3RoomDef* room = v.room ? v.room : &ch3::roomDef(v.roomId);
    hudDivider(r, 354, 13, 41, false);
    hudDivider(r, 541, 13, 41, false);
    {
        // flat ink-glass room plate: subtle shade + cold hairline (no bevel/studs)
        for (int yy = 0; yy < 32; ++yy) {
            double t = (double)yy / 31.0;
            fillR(r, 364, 11 + yy, 168, 1, mixCol(Col{11, 19, 30}, Col{5, 9, 15}, t), 200);
        }
        fillR(r, 364, 11, 168, 1, SHADOW_C, 180);
        fillR(r, 364, 42, 168, 1, STEEL, 100);
        fillR(r, 365, 42, 166, 1, KEYLIGHT, 28);
        fillR(r, 364, 11, 1, 32, SHADOW_C, 140);
        char fl[8];
        snprintf(fl, sizeof(fl), "%dF", room->floorNum);
        int x = 372;
        text(r, f, fl, x, 10, 2, mixCol(CYAN, STEEL, 0.18), 255, true);
        fillR(r, x + 33, 14, 1, 15, STEEL, 115);
        text(r, f, room->code ? room->code : "??", x + 39, 10, 2, mixCol(SILVER_HI, SILVER, 0.58), 255, true);
        fillR(r, x, 30, 152, 1, STEEL, 55);
        if (room->name) text(r, f, room->name, x, 32, 1, mixCol(SILVER, STEEL, 0.45), 232, true);
    }
    // ---- right: prism cannon panel ------------------------------------------
    drawHudCannonPanel(r, f, v);
}

// Bottom strip: calm dark glass ledge + prompt plate (amber keycap + amber
// prompt text = interactive) or contextual lock line (boss mode / missing
// cannon) or cold control chips.
static inline void drawHudBottomStrip(SDL_Renderer* r, const Font& f, const ch3::Ch3View& v, bool bossMode) {
    if (v.dialogueBlocked) return;
    const ch3::Ch3LockView& lk = v.lock;
    const int anim = v.animTimer;
    // strip background: calm dark ink glass ledge with a cold steel hairline
    vgrad(r, 0, 558, 800, 42, Col{9, 14, 22}, 250, Col{2, 4, 8}, 255);
    fillR(r, 0, 558, 800, 1, STEEL, 140);
    fillR(r, 0, 559, 800, 1, KEYLIGHT, 38);
    fillR(r, 0, 560, 800, 1, SHADOW_C, 170);
    // small cold centre notch (no gold diamond / corner jewellery)
    fillR(r, 382, 558, 36, 1, CYAN, 100);
    fillR(r, 390, 558, 20, 1, CYAN_HI, 140);
    fillR(r, 8, 558, 2, 2, INK, 255);
    fillR(r, 790, 558, 2, 2, INK, 255);

    const int cy = 576;

    // 1) prompt from main logic (keycap chips for `[KEY] ...` prompts; amber = interactive)
    if (v.prompt && v.prompt[0]) {
        const char* pr = v.prompt;
        char keyBuf[16];
        keyBuf[0] = 0;
        const char* rest = pr;
        if (pr[0] == '[') {
            const char* rb = strchr(pr + 1, ']');
            if (rb && (rb - pr - 1) < 14) {
                int n = (int)(rb - pr - 1);
                memcpy(keyBuf, pr + 1, n);
                keyBuf[n] = 0;
                rest = rb + 1;
                while (*rest == ' ') ++rest;
            }
        }
        const int sc = 2;
        int kcW = keyBuf[0] ? (textW(keyBuf, 2) + 22 + 10) : 0;
        int w = kcW + textW(rest, sc);
        double pu = 0.5 + 0.5 * std::sin(anim * 0.28);
        bool hot = (v.promptTimer > 0);
        // Interactive = the player can act right now ([KEY] prompts + touch / step /
        // shoot prompts) -> amber warm pill + amber keycap.  Everything else is a
        // status / requirement / objective line -> calm cold glass with ice text.
        const bool interactive = keyBuf[0] != 0 ||
                                 strncmp(rest, "TOUCH TO UNLOCK", 15) == 0 ||
                                 strncmp(rest, "STEP ON", 7) == 0 ||
                                 strncmp(rest, "SHOOT THE URN", 13) == 0;
        Col pc = hot ? mixCol(AMBER_HI, WHITE, 0.25 + 0.35 * pu) : AMBER_HI;
        int pw = w + 44;
        if (pw > 720) pw = 720;
        int px = 400 - pw / 2;
        int py = cy - 8;
        fillR(r, px + 2, py + 3, pw, 28, SHADOW_C, 150);
        int x = px + 22;
        if (interactive) {
            // dark warm-ink prompt pill with restrained amber rim (no heavy rose-gold frame)
            for (int yy = 0; yy < 28; ++yy) {
                double t = (double)yy / 27.0;
                fillR(r, px, py + yy, pw, 1, mixCol(Col{25, 21, 15}, Col{8, 9, 12}, t), 240);
            }
            fillR(r, px, py, pw, 1, AMBER_HI, 180);
            fillR(r, px, py + 1, pw, 1, AMBER, 105);
            fillR(r, px, py + 27, pw, 1, AMBER_LO, 215);
            fillR(r, px, py, 2, 28, AMBER, 150);
            fillR(r, px + pw - 2, py, 2, 28, AMBER_LO, 195);
            fillR(r, px, py, 4, 4, INK, 255);
            fillR(r, px + pw - 4, py, 4, 4, INK, 255);
            fillR(r, px, py + 24, 4, 4, INK, 255);
            fillR(r, px + pw - 4, py + 24, 4, 4, INK, 255);
            glow(r, 400, cy + 6, 170.0, AMBER, (int)(11 + (hot ? 13 * pu : 0)), 0.32);
            if (keyBuf[0]) {
                drawPromptKeycap(r, f, x, cy - 5, keyBuf, 255);
                x += kcW;
            }
            // restrained amber end-caps (replaces the double gold diamonds)
            fillR(r, px + 9, cy + 5, 4, 2, AMBER_HI, 200);
            fillR(r, px + pw - 13, cy + 5, 4, 2, AMBER_HI, 200);
            text(r, f, rest, x, cy, sc, pc, 255, true);
        } else {
            // non-interactive status / requirement line: cold ink glass + ice text
            Col tc = hot ? mixCol(SILVER_HI, CYAN_HI, 0.28 + 0.22 * pu) : SILVER_HI;
            for (int yy = 0; yy < 28; ++yy) {
                double t = (double)yy / 27.0;
                fillR(r, px, py + yy, pw, 1, mixCol(Col{17, 25, 37}, Col{5, 8, 13}, t), 238);
            }
            fillR(r, px, py, pw, 1, STEEL, 155);
            fillR(r, px, py + 1, pw, 1, CYAN, 55);
            fillR(r, px, py + 27, pw, 1, SHADOW_C, 200);
            fillR(r, px, py, 2, 28, mixCol(STEEL, CYAN, 0.35), 125);
            fillR(r, px + pw - 2, py, 2, 28, STEEL, 95);
            fillR(r, px, py, 4, 4, INK, 255);
            fillR(r, px + pw - 4, py, 4, 4, INK, 255);
            fillR(r, px, py + 24, 4, 4, INK, 255);
            fillR(r, px + pw - 4, py + 24, 4, 4, INK, 255);
            // small cyan status ticks at both ends
            fillR(r, px + 9, cy + 5, 4, 2, CYAN, 185);
            fillR(r, px + pw - 13, cy + 5, 4, 2, CYAN, 185);
            text(r, f, rest, x, cy, sc, tc, 255, true);
        }
        // keep a compact ESC hint on the right when the plate leaves room (the
        // prompt itself already carries its keycap — never double "SHIFT").
        if (px + pw <= 690) textR(r, f, "ESC", 782, 578, 1, SILVER_LO, 160, true);
        (void)bossMode;
        return;
    }

    // 2) contextual prism/lock line (boss mode: boss bar replaces the cannon panel;
    //    non-boss: the top-right cannon panel already shows the status, so show
    //    the controls instead — only "cannon required" remains here as feedback).
    char ctx[72];
    ctx[0] = 0;
    Col cc = CYAN_HI;
    double remain = (double)(ch3::LOCK_FRAMES - lk.timer) / 60.0;
    if (remain < 0.0) remain = 0.0;
    if (!v.hasCannon && (lk.held || lk.search || lk.suppressed)) {
        snprintf(ctx, sizeof(ctx), "PRISM CANNON REQUIRED");
        cc = mixCol(SILVER_HI, CRIMSON_HI, 0.5);
    } else if (bossMode) {
        if (lk.chainFlash > 0) {
            double pu = 0.5 + 0.5 * std::sin(anim * 0.5);
            snprintf(ctx, sizeof(ctx), "CHAIN LOCK");
            cc = mixCol(GOLD_HI, WHITE, 0.2 + 0.3 * pu);
        } else if (lk.active) {
            if (lk.timer >= ch3::LOCK_FRAMES) {
                double pu = 0.5 + 0.5 * std::sin(anim * 0.42);
                snprintf(ctx, sizeof(ctx), "PRISM CANNON - READY");
                cc = mixCol(GOLD_HI, WHITE, 0.35 + 0.45 * pu);
            } else if (lk.chain) {
                snprintf(ctx, sizeof(ctx), "PRISM CANNON - CHAIN LOCKING %.1fs", remain);
                cc = GOLD_HI;
            } else {
                snprintf(ctx, sizeof(ctx), "PRISM CANNON - LOCKING %.1fs", remain);
                cc = CYAN_HI;
            }
        } else if (lk.cooldown > 0) {
            snprintf(ctx, sizeof(ctx), "PRISM CANNON - RECHARGING");
            cc = mixCol(CRIMSON, SILVER, 0.42);
        } else if (lk.suppressed) {
            snprintf(ctx, sizeof(ctx), "LOCK LOST - RELEASE SHIFT");
            cc = CRIMSON_HI;
        } else if (lk.search) {
            snprintf(ctx, sizeof(ctx), "SEARCHING FOR TARGET...");
            cc = CYAN;
        }
    }
    if (ctx[0]) {
        const int sc = 2;
        int w = textW(ctx, sc);
        int x = 400 - w / 2;
        int pw = w + 52;
        int px = 400 - pw / 2;
        int py = cy - 8;
        fillR(r, px + 2, py + 3, pw, 28, SHADOW_C, 150);
        for (int yy = 0; yy < 28; ++yy) {
            double t = (double)yy / 27.0;
            fillR(r, px, py + yy, pw, 1, mixCol(Col{16, 24, 36}, Col{5, 8, 13}, t), 238);
        }
        fillR(r, px, py, pw, 1, cc, 165);
        fillR(r, px, py + 27, pw, 1, cc, 75);
        fillR(r, px, py, 2, 28, cc, 125);
        fillR(r, px + pw - 2, py, 2, 28, cc, 95);
        fillR(r, px, py, 4, 4, INK, 255);
        fillR(r, px + pw - 4, py, 4, 4, INK, 255);
        double pu = 0.5 + 0.5 * std::sin(anim * 0.3);
        // status dots carry the semantic colour; no double diamond clutter
        disc(r, px + 13, cy + 6, 2.6, cc, (int)(180 + 60 * pu));
        disc(r, px + 13, cy + 6, 1.0, WHITE, 220);
        disc(r, px + pw - 13, cy + 6, 2.0, cc, (int)(150 + 55 * pu));
        text(r, f, ctx, x, cy, sc, cc, 255, true);
        // no separate SHIFT hint here: the status line already names the key
        // where it matters (LOCK LOST - RELEASE SHIFT) and the controls row
        // carries [SHIFT] LOCK otherwise.
        return;
    }

    // 3) default cold control chips
    drawHudControls(r, f, 400, cy - 1, 245, bossMode);
    textR(r, f, "ESC PAUSE", 782, 578, 1, SILVER_LO, 165, true);
}

static inline void drawHudRoomToast(SDL_Renderer* r, const Font& f, const ch3::Ch3View& v) {
    if (v.roomNameTimer <= 0) return;
    if (v.phase == ch3::PH_INTRO || v.phase != ch3::PH_EXPLORE) return;
    const ch3::Ch3RoomDef* room = v.room ? v.room : &ch3::roomDef(v.roomId);
    // short card: fade in over 10f, hold ~50f, fade out over 42f (gone by timer 36)
    double fadeIn = ch3::clamp01((120.0 - v.roomNameTimer) / 10.0);
    double fadeOut = ch3::clamp01((v.roomNameTimer - 36.0) / 42.0);
    double t = std::min(fadeIn, fadeOut);
    int a = (int)(232.0 * t);
    if (a <= 2) return;

    // Visual-only conflict guard: 1J (ambush) and 1N (skull ambush + banners) are
    // always eventful on entry, and any room with a live fight / ambush flash /
    // reveal float ("A SWITCH", "THE DOORS SEAL", "THE MIRROR BITES BACK", "THE
    // SKULLS FALL SILENT" ...) skips the toast — the room code/name is already in
    // the HUD top bar, so only ONE big text layer owns the screen.  Calm rooms
    // (1A, 1B, 1G, 1K, 1P, 2A ...) keep the compact card at y 88..136.
    if (v.roomId == ch3::R_1J || v.roomId == ch3::R_1N) return;
    int foes = 0;
    if (v.enemies) {
        for (int i = 0; i < (int)v.enemies->size(); ++i) {
            const ch3::Ch3Enemy& e = (*v.enemies)[i];
            if (e.active && e.type != ch3::EN_BUBBLE) foes++;
        }
    }
    const bool busy = (foes > 0) || v.interactFlash > 4 || v.ambushFlash > 4;
    if (busy) return;
    const char* rcode = room->code ? room->code : "??";
    char fl[8];
    snprintf(fl, sizeof(fl), "%dF", room->floorNum);
    const int flw2 = textW(fl, 2);

    // full compact card: feathered ink backing + cut-corner cold glass, 3 short
    // lines inside y 88..136 (no rose-gold wings / gold jewels, no bloom).
    const int px = 190, py = 88, pw = 420, ph = 48;
    for (int i = 0; i < 7; ++i) {
        int x0 = 166 + i * 6, x1 = 634 - i * 6;
        int aa = (int)(a * (0.34 - i * 0.045));
        fillR(r, x0, py + i, x1 - x0, 1, Col{3, 5, 9}, aa);
        fillR(r, x0, py + ph - 1 - i, x1 - x0, 1, Col{3, 5, 9}, aa);
    }
    glassPanel(r, px, py, pw, ph, Col{10, 17, 28}, (int)(a * 0.97), STEEL, (int)(a * 0.68), 8, false);
    fillR(r, px + 22, py + 2, pw - 44, 1, KEYLIGHT, (int)(a * 0.12));
    // cold top notch (cyan; no rose-gold / gold jewels)
    diamond(r, 400, py, 4.0, 3.0, Col{20, 34, 50}, (int)(a * 0.95));
    diamond(r, 400, py, 1.8, 1.4, CYAN_HI, (int)(a * 0.78));

    // code row: 1F / 1A (floor cyan, thin steel slash, ice-white code)
    int cw = flw2 + 14 + textW(rcode, 2);
    int cx0 = 400 - cw / 2;
    text(r, f, fl, cx0, py + 5, 2, CYAN, a, true);
    fillR(r, cx0 + flw2 + 7, py + 11, 1, 11, STEEL, (int)(a * 0.75));
    text(r, f, rcode, cx0 + flw2 + 14, py + 5, 2, SILVER_HI, a, true);
    // room name: compact scale-2 ice white (no heavy scale-3 banner, no bloom)
    if (room->name) textC(r, f, room->name, 400, py + 20, 2, SILVER_HI, a, true);
    // cold rule under the name
    fillR(r, 300, py + 35, 200, 1, STEEL, (int)(a * 0.42));
    fillR(r, 372, py + 35, 56, 1, CYAN, (int)(a * 0.52));
    diamond(r, 294, py + 35, 2.0, 2.0, CYAN, (int)(a * 0.58));
    diamond(r, 506, py + 35, 2.0, 2.0, CYAN, (int)(a * 0.58));
    if (room->hint && room->hint[0]) {
        int hw = textW(room->hint, 1);
        text(r, f, room->hint, 400 - hw / 2, py + 38, 1, mixCol(CYAN, SILVER_HI, 0.4), (int)(a * 0.88), true);
    }
}

static inline void drawHUD(SDL_Renderer* r, const Font& font, const ch3::Ch3View& v, bool bossMode) {
    if (!r) return;
    PaintGuard pg(r);
    setBryssaCannon(v.hasCannon != 0);
    drawHudTopBar(r, font, v, bossMode);
    if (!bossMode) drawHudRoomToast(r, font, v);
    drawHudBottomStrip(r, font, v, bossMode);
}

} // namespace ch3paint
