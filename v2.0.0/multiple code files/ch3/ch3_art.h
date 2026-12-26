#pragma once

// ============================================================================
// ch3_art.h — Chapter 3「镜宫 / THE GLASS PALACE」· non-boss, non-cutscene art
//
//   ART DIRECTION 2026-12-26 — "COLD GLASS, QUIET SIGNAL"
//     Ch3 keeps its palace grandeur through GEOMETRY (pilasters, cornices,
//     arches, mirror frames, sigils, chandeliers, mosaics) rendered in cold
//     pewter / blue-steel / ice / cyan / violet with 2–3 line weights and
//     generous negative space — not through warm rose-gold fills or bloom.
//     Semantic colour: AMBER/GOLD = interactive / ready / collectible / focus
//     ONLY; FRAME/SILVER/STEEL/CYAN = structure + non-interactive decor;
//     EMERALD = awake / solved energy; CRIMSON = danger; VIOLET = mirror/echo.
//
//   ch3art::drawGame(r, font, v)  renders PH_INTRO + PH_EXPLORE:
//     · 21 hand-built Mirror Palace rooms (calm dark-glass floor, thin pewter
//       filigree, cold steel arches, sparse ice highlights, violet shadow) —
//       every room has its own restrained focal floor motif; amber appears
//       only where a real interactable / ready state lives.
//     · Mirror walls / solids, abyss pits, cold arches & door states
//       (open = cool/mint, key locks = amber, sealed = steel/violet,
//       one-way = violet, ambush/boss = crimson), walk-through portal mirrors,
//       wall mirrors, banners, chandeliers, chains.
//     · Props: altars, displays, pedestals, statues, knights, sleeping Eyegore
//       idols, bones, trainer wreck, stairs, tracks, mosaics, braziers, pots,
//       plates, telepathy tile, ledges over the abyss.
//     · Actors: Bryssa (ch3paint), Popo, Stalfos, Eyegore / key-bearer /
//       Red Eyegore, Bubble, Skull; chests, pickups, hazards, bullets.
//     · Lock-on / prism beam (ch3paint), dark-room lighting, room fade,
//       white flash, death fade, vignette, restrained cool corner light.
//     · Intro: 1A giant mirror (see ch3_scenes_1a1b.h), title card.
//
//   Pure drawing: no state mutation, no rand(), deterministic from the view.
//   Boss arena (2F) and cutscene live in ch3_cinema.h and reuse ch3_paint.h.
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
#include "ch3_paint.h"

namespace ch3art {

using namespace ch3paint;

// ---- layout constants -------------------------------------------------------
static const double FX0 = 38.0, FY0 = 62.0, FX1 = 762.0, FY1 = 562.0;   // floor rect
static const double PX0 = 56.0, PY0 = 84.0, PX1 = 744.0, PY1 = 540.0;   // play rect

// ============================================================================
//  Scene context
// ============================================================================
struct Scene {
    SDL_Renderer* r;
    const Font* font;
    const ch3::Ch3View* v;
    const ch3::Ch3RoomDef* room;
    const ch3::Ch3RoomState* rs;
    const ch3::Ch3RoomState* emptyRs;
    int anim, rt, roomId, floorNum;
    int darkLevel;
    int openLocks;
    double sx, sy; // camera shake offset (world space)

    void init(SDL_Renderer* rr, const Font* ff, const ch3::Ch3View& vv, const ch3::Ch3RoomState& empty) {
        r = rr; font = ff; v = &vv;
        room = vv.room ? vv.room : &ch3::roomDef(vv.roomId);
        emptyRs = &empty;
        rs = vv.roomState ? vv.roomState : &empty;
        anim = vv.animTimer; rt = vv.roomTimer;
        roomId = room->id; floorNum = room->floorNum;
        darkLevel = vv.darkLevel != 0 ? vv.darkLevel : (room->dark ? 70 : 0);
        openLocks = (int)vv.openLocks;
        sx = 0.0; sy = 0.0;
    }
    bool pot(int i) const { return i >= 0 && i < 31 && ((rs->pots >> i) & 1u) != 0u; }
    bool plate(int i) const { return i >= 0 && i < 31 && ((rs->plates >> i) & 1u) != 0u; }
    bool lockOn(int pairId) const { return pairId > 0 && pairId < 31 && (((unsigned)openLocks >> pairId) & 1u) != 0u; }
    const ch3::Ch3RoomDef& rd() const { return *room; }
    double px() const { return v->px; }
    double py() const { return v->py; }
};

static inline bool doorOpenFor(const Scene& s, const ch3::Ch3DoorDef& d) {
    return ch3::doorPassable(s.roomId, d, *s.rs, (unsigned)s.openLocks);
}
static inline int doorStateFor(const Scene& s, const ch3::Ch3DoorDef& d) {
    return ch3::doorArtState(s.roomId, d, *s.rs, (unsigned)s.openLocks);
}

// ============================================================================
//  Small drawing helpers
// ============================================================================
static inline void ellRing(SDL_Renderer* r, double cx, double cy, double rx, double ry,
                           const Col& c, int a, double thick = 1.0, int segs = 56) {
    if (a <= 0 || rx <= 0.5 || ry <= 0.5) return;
    int passes = (int)std::ceil(thick);
    if (passes < 1) passes = 1;
    for (int p = 0; p < passes; ++p) {
        double off = (passes == 1) ? 0.0 : ((double)p - (passes - 1) * 0.5) * 0.8;
        double nrx = rx + off, nry = ry + off;
        if (nrx < 0.5 || nry < 0.5) continue;
        int aa = (passes > 1) ? (int)(a * (0.65 + 0.35 * (p == 0 || p == passes - 1 ? 1.0 : 0.8))) : a;
        double px = cx + nrx, py = cy;
        for (int i = 1; i <= segs; ++i) {
            double t = 2.0 * ch3::PI * i / segs;
            double nx = cx + nrx * std::cos(t), ny = cy + nry * std::sin(t);
            lineC(r, px, py, nx, ny, c, aa);
            px = nx; py = ny;
        }
    }
}
static inline void ellArc(SDL_Renderer* r, double cx, double cy, double rx, double ry,
                          double a0, double a1, const Col& c, int a, double thick = 1.0, int segs = 28) {
    if (a <= 0 || rx <= 0.5 || ry <= 0.5) return;
    int passes = (int)std::ceil(thick);
    if (passes < 1) passes = 1;
    for (int p = 0; p < passes; ++p) {
        double off = (passes == 1) ? 0.0 : ((double)p - (passes - 1) * 0.5) * 0.8;
        double nrx = rx + off, nry = ry + off;
        if (nrx < 0.5 || nry < 0.5) continue;
        double px = cx + nrx * std::cos(a0), py = cy + nry * std::sin(a0);
        for (int i = 1; i <= segs; ++i) {
            double t = a0 + (a1 - a0) * i / segs;
            double nx = cx + nrx * std::cos(t), ny = cy + nry * std::sin(t);
            lineC(r, px, py, nx, ny, c, a);
            px = nx; py = ny;
        }
    }
}
static inline void quad(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                        double x2, double y2, double x3, double y3, const Col& c, int a) {
    SDL_Point p[4] = {{(int)std::lround(x0), (int)std::lround(y0)}, {(int)std::lround(x1), (int)std::lround(y1)},
                      {(int)std::lround(x2), (int)std::lround(y2)}, {(int)std::lround(x3), (int)std::lround(y3)}};
    polyC(r, p, 4, c, a);
}
static inline void tri(SDL_Renderer* r, double x0, double y0, double x1, double y1, double x2, double y2,
                       const Col& c, int a) {
    SDL_Point p[3] = {{(int)std::lround(x0), (int)std::lround(y0)}, {(int)std::lround(x1), (int)std::lround(y1)},
                      {(int)std::lround(x2), (int)std::lround(y2)}};
    polyC(r, p, 3, c, a);
}
// chevron arrow pointing along angle (0 = +x, -PI/2 = up)
static inline void chevron(SDL_Renderer* r, double x, double y, double size, double ang, const Col& c, int a, double thick = 2.0) {
    double bx = x - std::cos(ang) * size * 0.5, by = y - std::sin(ang) * size * 0.5;
    double nx = -std::sin(ang), ny = std::cos(ang);
    double tx = x + std::cos(ang) * size * 0.5, ty = y + std::sin(ang) * size * 0.5;
    thickC(r, bx + nx * size * 0.55, by + ny * size * 0.55, tx, ty, thick, c, a);
    thickC(r, bx - nx * size * 0.55, by - ny * size * 0.55, tx, ty, thick, c, a);
}
// keyhole: circle + tapered slot
static inline void keyhole(SDL_Renderer* r, double cx, double cy, double s, const Col& c, int a) {
    disc(r, cx, cy - s * 0.35, s * 0.62, c, a);
    tri(r, cx - s * 0.34, cy + s * 0.05, cx + s * 0.34, cy + s * 0.05, cx, cy + s * 1.15, c, a);
}
// 4-point mini rune star
static inline void runeStar(SDL_Renderer* rr_, double x, double y, double rad, const Col& c, int a, double rot = 0.0) {
    for (int i = 0; i < 4; ++i) {
        double ang = rot + i * ch3::PI * 0.5;
        double rr = (i & 1) ? rad * 0.62 : rad;
        lineC(rr_, x - std::cos(ang) * rr, y - std::sin(ang) * rr, x + std::cos(ang) * rr, y + std::sin(ang) * rr, c, a);
    }
}
// small eye glyph (used on floors / seals)
static inline void eyeGlyph(SDL_Renderer* r, double cx, double cy, double rx, double ry, const Col& rim, const Col& iris, int a) {
    ellRing(r, cx, cy, rx, ry, rim, a, 1.6, 36);
    ellArc(r, cx, cy, rx * 0.82, ry * 0.82, -1.1, 1.1, rim, (int)(a * 0.55), 1.0, 14);
    ellArc(r, cx, cy, rx * 0.82, ry * 0.82, ch3::PI - 1.1, ch3::PI + 1.1, rim, (int)(a * 0.55), 1.0, 14);
    disc(r, cx, cy, ry * 0.52, iris, a);
    disc(r, cx + rx * 0.04, cy - ry * 0.04, ry * 0.27, INK, a);
    disc(r, cx - rx * 0.12, cy - ry * 0.14, ry * 0.14, WHITE, (int)(a * 0.85));
}
// deterministic crack polyline
static inline void crackLine(SDL_Renderer* r, double x0, double y0, double ang, double len, int seed,
                             const Col& c, int a, double thick = 1.0, int segs = 6) {
    double x = x0, y = y0;
    for (int i = 0; i < segs; ++i) {
        double aa = ang + (phash01((unsigned)(seed * 131 + i * 17)) - 0.5) * 0.8;
        double l = len / segs * (0.65 + 0.7 * phash01((unsigned)(seed * 71 + i * 29)));
        double nx = x + std::cos(aa) * l, ny = y + std::sin(aa) * l;
        if (thick <= 1.0) lineC(r, x, y, nx, ny, c, a);
        else thickC(r, x, y, nx, ny, thick, c, a);
        x = nx; y = ny;
        if (i == 2 && phash01((unsigned)(seed * 13 + 5)) > 0.4) {
            double ba = aa + (phash01((unsigned)(seed + 51)) > 0.5 ? 0.9 : -0.9);
            lineC(r, x, y, x + std::cos(ba) * l * 0.7, y + std::sin(ba) * l * 0.7, c, (int)(a * 0.8));
        }
    }
}
static inline void softShadow(SDL_Renderer* r, double cx, double cy, double rx, double ry, int a = 110) {
    ellipseC(r, cx, cy, rx, ry, INK, a);
    ellipseC(r, cx, cy, rx * 0.7, ry * 0.7, INK, (int)(a * 0.5));
}

// Room structural accent (COLD): ties a room's architecture / door frames /
// stairs together without spending warm amber on decoration. Amber is never a
// room accent — it is reserved for real interactables, cues and ready states.
static inline Col roomAccent(int id) {
    switch (id) {
        case ch3::R_1A: return CYAN;
        case ch3::R_1B: return CYAN;
        case ch3::R_1C: return FRAME;
        case ch3::R_1D: return FRAME;
        case ch3::R_1E: return VIOLET_HI;
        case ch3::R_1F: return CYAN;
        case ch3::R_1G: return CYAN;
        case ch3::R_1H: return CYAN;
        case ch3::R_1J: return VIOLET;
        case ch3::R_1K: return CYAN;
        case ch3::R_1L: return CYAN;
        case ch3::R_1M: return FRAME;
        case ch3::R_1N: return FRAME_HI;
        case ch3::R_1O: return FRAME;
        case ch3::R_1P: return CYAN;
        case ch3::R_2A: return FRAME;
        case ch3::R_2B: return FRAME;
        case ch3::R_2C: return FRAME;
        case ch3::R_2D: return CRIMSON;
        case ch3::R_2E: return FRAME;
        case ch3::R_2F: return FRAME;
        default: return CYAN;
    }
}

// ============================================================================
//  0.5  3D DIORAMA HELPERS — projection, material, classification, light
//       ("3渲2 black-glass & pewter diorama": stage floor = play rect 56..744 /
//        84..540; north wall face y 56..86; side pilasters x 0..56 / 744..800;
//        south foreground lip y 540..600. Solids extrude upward inside their
//        collision footprint; key light upper-left cool ice/cyan; cold steel
//        bounce lower-right; cast shadows fall lower-right; amber/gold = interact.)
// ============================================================================
static inline bool onSolid(const Scene& s, double x, double y) {
    for (size_t i = 0; i < s.rd().solids.size(); ++i) {
        const ch3::Ch3Rect& b = s.rd().solids[i];
        if (x >= b.x - 3 && x <= b.x + b.w + 3 && y >= b.y - 3 && y <= b.y + b.h + 3) return true;
    }
    return false;
}
static inline bool isWallMirrorProp(const ch3::Ch3PropDef& p) {
    if (p.type != ch3::PROP_MIRROR_PANEL) return false;
    if (p.variant == 7) return false;
    return (p.y - p.h * 0.5) <= 120.0;
}
static inline bool isPortalMirrorProp(const Scene& s, const ch3::Ch3PropDef& p) {
    if (p.type != ch3::PROP_MIRROR_PANEL) return false;
    for (size_t i = 0; i < s.rd().doors.size(); ++i) {
        const ch3::Ch3DoorDef& d = s.rd().doors[i];
        if (d.side == ch3::SIDE_N && std::fabs(d.pos - p.x) < 24.0 && p.y - p.h * 0.5 < 172.0) return true;
    }
    return false;
}
static inline bool isFloorMirrorPool(const Scene& s, const ch3::Ch3PropDef& p) {
    if (p.type != ch3::PROP_MIRROR_PANEL) return false;
    if (p.variant == 7) return false;
    if (isWallMirrorProp(p)) return false;
    if (isPortalMirrorProp(s, p)) return false;
    return true;
}

// Fake-perspective floor mapping: rows widen toward the viewer (bottom).
static inline double perspS(double y) {
    double t = ch3::clamp01((y - 84.0) / 456.0);
    return 0.86 + 0.36 * t;
}

// 3D block classification (see drawWallBlock):
//   0 wall / mirror-wall mass, 1 pedestal/plinth, 2 dais/table/altar base,
//   3 heavy sentinel bench (2D), 4 prism crystal on pedestal (1E)
static inline int classifyBlock(const Scene& s, const ch3::Ch3Rect& b) {
    int id = s.roomId;
    if (id == ch3::R_1E && b.w >= 56 && b.h >= 40) return 4;
    if (id == ch3::R_2D && b.w >= 70 && b.h <= 40) return 3;
    bool dais = false;
    if (id == ch3::R_1D && std::fabs(b.x - 350) < 1 && std::fabs(b.y - 270) < 1) dais = true;
    if (id == ch3::R_1C && std::fabs(b.x - 350) < 1 && std::fabs(b.y - 290) < 1) dais = true;
    if (id == ch3::R_1N && std::fabs(b.x - 350) < 1 && std::fabs(b.y - 280) < 1) dais = true;
    if (id == ch3::R_2C && std::fabs(b.x - 350) < 1 && std::fabs(b.y - 285) < 1) dais = true;
    if (id == ch3::R_1H && b.w >= 100) dais = true;
    if (id == ch3::R_1F && b.w >= 55 && b.h >= 34) dais = true;
    if (id == ch3::R_1J && b.w >= 60 && b.h >= 40) dais = true;
    if (id == ch3::R_1K && b.w >= 70) dais = true;
    if (id == ch3::R_1O && b.w >= 50 && b.h >= 38) dais = true;
    if (id == ch3::R_1M && b.w >= 100) dais = true;
    if (dais) return 2;
    if (b.w <= 56 && b.h <= 48) return 1;
    return 0;
}

// Soft colored floor light pool (low-key cool pools; amber only for interactables).
static inline void lightPool(SDL_Renderer* r, double cx, double cy, double rx, double ry, const Col& c, int a) {
    glow(r, cx, cy, rx, c, a, ry / std::max(1.0, rx));
    ellRingC(r, cx, cy, rx * 0.74, ry, c, (int)(a * 0.34), 1.2, 32);
}

// ============================================================================
//  1. BACKDROP + 3D PROSCENIUM STAGE
// ============================================================================
static inline void drawBackdrop(const Scene& s) {
    SDL_Renderer* r = s.r;
    // Deep near-black navy (Chapter 2 calm): the stage architecture carries the palace.
    vgrad(r, 0, 0, 800, 600, Col{6, 10, 17}, 255, Col{2, 3, 6}, 255);
    // faint cool stage bloom behind the proscenium + soft cold corner vignettes
    glow(r, 400, 70, 420, Col{18, 38, 56}, 22, 0.5);
    double p = 0.5 + 0.5 * std::sin(s.anim * 0.012);
    glow(r, 0, 60, 230, CYAN, (int)(10 + 5 * p));
    glow(r, 800, 70, 230, Col{72, 112, 152}, (int)(10 + 5 * p));
    glow(r, 0, 600, 210, VIOLET, (int)(11 + 5 * p));
    glow(r, 800, 600, 210, CYAN, (int)(8 + 4 * p));
}

// 3D proscenium: cold black-glass & pewter architecture — side pilasters
// (base/shaft/fluting/glass-slit light inlay/capital), north wall face + slim
// steel cornice + sparse dentils, corner blocks, south foreground lip.
// Grandeur through silhouette & proportion; 2-3 line weights, sparse ice
// highlights, NO candle sconces, NO gold studs/glows. The HUD-safe top band
// (x 62..150 and 650..738, y 60..82) stays plain and quiet.
static inline void drawOuterFrame(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const int id = s.roomId;
    const bool danger = (id == ch3::R_2D);
    const Col rim  = danger ? CRIMSON_HI : FRAME;
    const Col rimD = danger ? CRIMSON : FRAME_LO;

    // ---------- floor-edge AO (drawn first; sits on the floor) ----------
    for (int i = 0; i < 18; ++i) fillR(r, 56, 84 + i, 688, 1, INK, (int)(92 * (1.0 - i / 18.0)));
    for (int i = 0; i < 14; ++i) fillR(r, 56 + i, 84, 1, 456, INK, (int)(82 * (1.0 - i / 14.0)));
    for (int i = 0; i < 14; ++i) fillR(r, 743 - i, 84, 1, 456, INK, (int)(82 * (1.0 - i / 14.0)));
    for (int i = 0; i < 13; ++i) fillR(r, 56, 540 - i, 688, 1, INK, (int)(88 * (1.0 - i / 13.0)));

    // ---------- north wall: face y 66..86, cornice y 56..66 ----------
    {
        // wall face panels
        vgrad(r, 0, 56, 800, 30, Col{15, 22, 34}, 255, Col{6, 9, 16}, 255);
        // recessed panels only in the central span; HUD-safe bands stay plain/quiet.
        for (int x = 166; x + 54 <= 640; x += 78) {
            fillR(r, x, 68, 54, 13, Col{10, 15, 25}, 175);
            fillR(r, x, 68, 54, 1, SILVER_LO, 52);
            fillR(r, x, 80, 54, 1, KEYLIGHT, 24);
            fillR(r, x, 68, 1, 13, SILVER_LO, 40);
            fillR(r, x + 53, 68, 1, 13, SHADOW_C, 150);
            diamond(r, x + 27, 75, 2.2, 2.8, FRAME_LO, 190);
            diamond(r, x + 27, 75, 0.9, 1.2, FRAME_HI, 140);
        }
        // slim cold steel cornice (2 molding bands + 1 shadow, no warm)
        vgrad(r, 0, 56, 800, 9, Col{50, 60, 76}, 255, Col{18, 24, 36}, 255);
        fillR(r, 0, 56, 800, 1, KEYLIGHT, 130);
        fillR(r, 0, 58, 800, 1, FRAME, 170);
        fillR(r, 0, 60, 800, 1, FRAME_LO, 210);
        fillR(r, 0, 62, 800, 2, Col{12, 16, 24}, 225);
        fillR(r, 0, 64, 800, 1, FRAME_LO, 135);
        fillR(r, 0, 65, 800, 1, SHADOW_C, 220);
        // sparse dentil brackets under the cornice (central span only; HUD bands quiet)
        for (int x = 168; x < 636; x += 52) {
            fillR(r, x, 62, 10, 4, Col{34, 44, 58}, 225);
            fillR(r, x, 62, 10, 1, FRAME_HI, 95);
            fillR(r, x + 8, 63, 2, 3, SHADOW_C, 175);
        }
        // base trim where the wall meets the floor
        fillR(r, 0, 83, 800, 1, rim, 205);
        fillR(r, 0, 84, 800, 2, Col{12, 13, 18}, 240);
        fillR(r, 0, 86, 800, 1, rimD, 165);
        // cool ambient wall light bands from upper-left (4, low alpha)
        for (int i = 0; i < 4; ++i) fillR(r, 150 + i * 70, 66 + i, 26, 1, KEYLIGHT, 24 - i * 4);
    }

    // ---------- side pilasters (x 0..56 / 744..800) ----------
    for (int side = 0; side < 2; ++side) {
        int px = side ? 744 : 0;
        int w = 56;
        // shadow cast by pilaster onto floor
        for (int i = 0; i < 16; ++i) fillR(r, side ? 728 : 56, 88, 16 - i, 448, INK, (int)(80 * (1.0 - i / 16.0)));
        // column body
        vgrad(r, px, 56, w, 544, Col{18, 26, 38}, 255, Col{5, 8, 14}, 255);
        // outer dark reveal
        fillR(r, side ? px + w - 5 : px, 96, 5, 448, Col{3, 6, 11}, 220);
        fillR(r, side ? px + w - 6 : px + 5, 96, 1, 448, SILVER_LO, 64);
        // ---- base block y 468..566 ----
        vgrad(r, px + 2, 468, w - 4, 100, Col{38, 48, 62}, 255, Col{11, 15, 24}, 255);
        fillR(r, px + 2, 468, w - 4, 2, rim, 225);
        fillR(r, px + 2, 470, w - 4, 2, rimD, 210);
        fillR(r, px + 2, 472, w - 4, 1, KEYLIGHT, 95);
        fillR(r, px + 2, 486, w - 4, 2, rimD, 190);
        for (int k = 0; k < 3; ++k) {
            int bx = px + 9 + k * 14;
            fillR(r, bx, 492, 9, 44, Col{6, 9, 16}, 235);
            fillR(r, bx, 492, 2, 44, KEYLIGHT, 56);
            fillR(r, bx + 7, 492, 2, 44, FRAME_LO, 110);
            diamond(r, bx + 4, 548, 3.0, 3.6, rim, 185);
        }
        fillR(r, px + 6, 558, w - 12, 3, rimD, 220);
        fillR(r, px + 6, 558, w - 12, 1, rim, 145);
        // ---- shaft y 100..468 ----
        vgrad(r, px + 8, 100, w - 16, 368, side ? Col{15, 23, 35} : Col{23, 34, 49}, 255,
              side ? Col{7, 11, 19} : Col{10, 16, 26}, 255);
        // inner lit face (toward floor)
        {
            int inx = side ? 744 : 48;
            hgrad(r, inx, 96, 8, 440, side ? Col{28, 44, 62} : Col{10, 16, 26}, 255,
                  side ? Col{10, 16, 26} : Col{28, 44, 62}, 255);
            fillR(r, side ? 744 : 55, 96, 1, 436, rim, 185);
            fillR(r, side ? 745 : 56, 96, 1, 436, KEYLIGHT, 62);
        }
        // fluting (3 shallow cold flutes)
        for (int k = 0; k < 3; ++k) {
            int fx = px + 14 + k * 10;
            fillR(r, fx, 112, 6, 350, Col{5, 8, 14}, 155);
            fillR(r, fx, 112, 1, 350, KEYLIGHT, 44);
            fillR(r, fx + 5, 112, 1, 350, FRAME_LO, 90);
        }
        // one subtle cool light inlay: tall black-glass slit with slow sheen
        {
            int gx = px + 24, gy = 124, gw = 10, gh = 320;
            vgrad(r, gx, gy, gw, gh, Col{30, 60, 80}, 255, Col{8, 20, 32}, 255);
            fillR(r, gx, gy, gw, 1, KEYLIGHT, 135);
            fillR(r, gx, gy, 1, gh, FRAME_LO, 190);
            fillR(r, gx + gw - 1, gy, 1, gh, SHADOW_C, 210);
            for (int k = 0; k < 3; ++k) {
                double ph = std::fmod(anim * 0.006 + k * 0.2 + side * 0.13, 1.0);
                int yy = gy + (int)(ph * (gh - 18));
                fillR(r, gx + 2, yy, gw - 4, 8, CYAN_HI, 32);
            }
            glow(r, gx + 5, 300, 24, CYAN, 17, 1.6);
        }
        // slim pewter collar bands (3, no studs / no warm glow)
        for (int k = 0; k < 3; ++k) {
            int ry = 156 + k * 136;
            fillR(r, px + 6, ry, w - 12, 3, rimD, 215);
            fillR(r, px + 6, ry, w - 12, 1, rim, 190);
            fillR(r, px + 6, ry + 3, w - 12, 1, SHADOW_C, 200);
            fillR(r, px + 6, ry, 2, 3, KEYLIGHT, 60);
            diamond(r, px + w / 2, ry + 1, 2.6, 3.0, FRAME_HI, 165);
        }
        // capital y 62..104
        vgrad(r, px, 62, w, 42, Col{56, 66, 82}, 255, Col{20, 26, 38}, 255);
        fillR(r, px, 62, w, 2, rim, 225);
        fillR(r, px + 2, 66, w - 4, 2, danger ? CRIMSON_HI : FRAME_HI, 120);
        fillR(r, px + 4, 72, w - 8, 2, rimD, 205);
        fillR(r, px + 4, 78, w - 8, 1, KEYLIGHT, 80);
        // volutes
        ellArc(r, px + (side ? 15 : w - 15), 86, 9, 9, side ? -1.2 : ch3::PI - 1.2, side ? 1.2 : ch3::PI + 1.2, rim, 220, 2.2, 12);
        ellArc(r, px + (side ? 15 : w - 15), 86, 5, 5, 0, 2 * ch3::PI, FRAME_LO, 190, 1.4, 12);
        diamond(r, px + (side ? 15 : w - 15), 86, 2.4, 2.8, danger ? CRIMSON_HI : FRAME_HI, 190);
        fillR(r, px + 4, 100, w - 8, 3, rimD, 220);
        // one sparse ice glint per pilaster (slow, low alpha)
        {
            double tw = 0.5 + 0.5 * std::sin(anim * 0.03 + side * 1.7);
            if (tw > 0.74) star(r, px + 28, 402, 3.2 + 2.0 * (tw - 0.74) / 0.26, CYAN_HI, (int)(70 + 100 * (tw - 0.74) / 0.26));
        }
    }

    // ---------- corner blocks (pilaster meets north wall) ----------
    for (int side = 0; side < 2; ++side) {
        int cx = side ? 744 : 0;
        vgrad(r, cx, 52, 56, 54, Col{46, 56, 72}, 255, Col{14, 19, 29}, 255);
        fillR(r, cx, 52, 56, 2, rim, 225);
        fillR(r, cx, 54, 56, 1, danger ? CRIMSON_HI : FRAME_HI, 130);
        fillR(r, cx, 84, 56, 2, rimD, 210);
        fillR(r, cx, 86, 56, 3, SHADOW_C, 200);
        ellRingC(r, cx + 28, 71, 13, 13, rim, 210, 2.0, 24);
        ellRingC(r, cx + 28, 71, 6.5, 6.5, FRAME_LO, 195, 1.4, 18);
        diamond(r, cx + 28, 71, 3.4, 4.0, danger ? CRIMSON_HI : FRAME_HI, 210);
        diamond(r, cx + 28, 71, 1.2, 1.5, KEYLIGHT, 160);
        // cast shadow of corner block onto floor (lower-right)
        for (int i = 0; i < 12; ++i) fillR(r, side ? 716 : 56, 88 + i, 32, 1, INK, (int)(68 * (1.0 - i / 12.0)));
    }

    // ---------- south foreground lip (y 540..600) ----------
    {
        // top ledge
        vgrad(r, 0, 540, 800, 16, Col{38, 46, 60}, 255, Col{14, 18, 28}, 255);
        fillR(r, 0, 540, 800, 1, KEYLIGHT, 130);
        fillR(r, 0, 542, 800, 1, rim, 165);
        fillR(r, 0, 546, 800, 1, rimD, 145);
        fillR(r, 0, 552, 800, 2, rimD, 205);
        fillR(r, 0, 554, 800, 1, danger ? CRIMSON_HI : FRAME_HI, 115);
        // front face
        vgrad(r, 0, 556, 800, 44, Col{14, 19, 30}, 255, Col{3, 5, 10}, 255);
        // sparse brackets + pewter diamonds along the lip (no gold)
        for (int x = 22; x < 788; x += 64) {
            fillR(r, x, 545, 16, 7, Col{22, 28, 40}, 240);
            fillR(r, x, 545, 16, 1, KEYLIGHT, 82);
            fillR(r, x, 551, 16, 1, SHADOW_C, 210);
            diamond(r, x + 8, 548, 2.8, 2.8, rim, 170);
            diamond(r, x + 8, 548, 1.1, 1.1, FRAME_HI, 150);
        }
        for (int x = 38; x < 782; x += 128) fillR(r, x, 558, 3, 14, rimD, 150);
        // stage corner blocks
        for (int side = 0; side < 2; ++side) {
            int cx = side ? 736 : 0;
            vgrad(r, cx, 536, 64, 64, Col{42, 50, 64}, 255, Col{10, 13, 22}, 255);
            fillR(r, cx, 536, 64, 2, rim, 225);
            fillR(r, cx, 538, 64, 1, danger ? CRIMSON_HI : FRAME_HI, 125);
            fillR(r, cx, 548, 64, 2, rimD, 205);
            fillR(r, cx, 550, 64, 1, SHADOW_C, 200);
            diamond(r, cx + 32, 543, 7.4, 5.4, rimD, 235);
            diamond(r, cx + 32, 543, 4.0, 3.0, danger ? CRIMSON_HI : FRAME_HI, 205);
            diamond(r, cx + 32, 543, 1.4, 1.1, KEYLIGHT, 160);
            if (side) fillR(r, cx, 536, 1, 64, rim, 150); else fillR(r, cx + 63, 536, 1, 64, rim, 150);
        }
        fillR(r, 0, 599, 800, 1, rimD, 100);
    }
}

// ============================================================================
//  2. FLOOR — polished black glass, perspective grid, inlays, sheen, AO
// ============================================================================
static inline void drawFloorBase(Scene& s) {
    SDL_Renderer* r = s.r;
    const int id = s.roomId;
    const int anim = s.anim;
    const double fx0 = 56.0, fy0 = 84.0, fx1 = 744.0, fy1 = 540.0;

    // base glass gradient: deep near-black steel-navy, tinted per floor / room mood
    // (low saturation so the field reads as calm dark glass, not coloured wash)
    Col top = Col{13, 18, 25}, bot = Col{5, 6, 10};
    if (s.floorNum == 2) { top = Col{15, 18, 28}; bot = Col{6, 8, 14}; }
    if (id == ch3::R_1J) { top = Col{14, 14, 27}; bot = Col{5, 6, 13}; }
    if (id == ch3::R_1L || id == ch3::R_1M) { top = Col{8, 12, 19}; bot = Col{4, 6, 10}; }
    if (id == ch3::R_1O) { top = Col{12, 13, 21}; bot = Col{5, 6, 11}; }
    if (id == ch3::R_2D) { top = Col{26, 15, 21}; bot = Col{9, 6, 10}; }
    if (id == ch3::R_2E) { top = Col{19, 14, 26}; bot = Col{7, 6, 12}; }
    vgrad(r, (int)fx0, (int)fy0, (int)(fx1 - fx0), (int)(fy1 - fy0), top, 255, bot, 255);

    // ---- perspective grid: rows compress toward the top, rays fan from top-centre ----
    const int ROWS = 9, COLS = 11;
    double rowY[ROWS + 1];
    for (int i = 0; i <= ROWS; ++i) {
        double t = (double)i / (double)ROWS;
        rowY[i] = fy0 + (fy1 - fy0) * std::pow(t, 1.22);
    }
    auto rayX = [&](int j, double y) -> double {
        double gx = fx0 + (fx1 - fx0) * ((double)j / (double)COLS);
        double t = ch3::clamp01((y - fy0) / (fy1 - fy0));
        // top: compressed toward centre; bottom: widened beyond the edges
        double sc = 0.80 + 0.48 * t;
        return 400.0 + (gx - 400.0) * sc;
    };
    // per-tile tint (glass panes catching different light) — sparse & whisper-quiet
    for (int i = 0; i < ROWS; ++i) {
        double yA = rowY[i], yB = rowY[i + 1];
        for (int j = 0; j < COLS; ++j) {
            double xa0 = rayX(j, yA), xa1 = rayX(j + 1, yA);
            double xb0 = rayX(j, yB), xb1 = rayX(j + 1, yB);
            double hsh = phash01((unsigned)((j + 1) * 37 + (i + 1) * 53 + id * 17));
            if (hsh > 0.84) quad(r, xa0 + 1, yA + 1, xa1 - 1, yA + 1, xb1 - 1, yB - 1, xb0 + 1, yB - 1, SILVER_HI, 6);
            else if (hsh < 0.16) quad(r, xa0 + 1, yA + 1, xa1 - 1, yA + 1, xb1 - 1, yB - 1, xb0 + 1, yB - 1, INK, 24);
            else if (hsh > 0.64) quad(r, xa0 + 1, yA + 1, xa1 - 1, yA + 1, xb1 - 1, yB - 1, xb0 + 1, yB - 1, CYAN, 4);
        }
    }
    // horizontal grooves (faint bevel: highlight above, dark below)
    for (int i = 0; i <= ROWS; ++i) {
        int y = (int)std::lround(rowY[i]);
        fillR(r, (int)fx0, y - 1, (int)(fx1 - fx0), 1, KEYLIGHT, 16);
        fillR(r, (int)fx0, y, (int)(fx1 - fx0), 1, CYAN_LO, 36);
        fillR(r, (int)fx0, y + 1, (int)(fx1 - fx0), 1, INK, 90);
    }
    // vertical ray grooves
    for (int j = 0; j <= COLS; ++j) {
        double xa = rayX(j, fy0), xb = rayX(j, fy1);
        // clip to floor rect (rays widen past the edges at the bottom)
        double tA = 0.0, tB = 1.0;
        auto clipT = [&](double xAt, double& tLo, double& tHi) {
            if (xAt < fx0 && xb > xa) { double tt = (fx0 - xa) / (xb - xa); if (tt > tLo) tLo = tt; }
            if (xAt > fx1 && xb > xa) { double tt = (fx1 - xa) / (xb - xa); if (tt < tHi) tHi = tt; }
            if (xAt < fx0 && xb < xa) { double tt = (fx1 - xa) / (xb - xa); if (tt > tLo) tLo = tt; }
            if (xAt > fx1 && xb < xa) { double tt = (fx0 - xa) / (xb - xa); if (tt < tHi) tHi = tt; }
        };
        clipT(xa, tA, tB);
        clipT(xb, tA, tB);
        if (tB <= tA) continue;
        double x0 = xa + (xb - xa) * tA, y0 = fy0 + (fy1 - fy0) * tA;
        double x1 = xa + (xb - xa) * tB, y1 = fy0 + (fy1 - fy0) * tB;
        lineC(r, x0 - 1, y0, x1 - 1, y1, KEYLIGHT, 14);
        lineC(r, x0, y0, x1, y1, CYAN_LO, 32);
        lineC(r, x0 + 1, y0, x1 + 1, y1, INK, 84);
    }

    // ---- glass sheen: one static diagonal whisper + one slow moving band ----
    quad(r, fx0, 312, fx1, 96, fx1, 150, fx0, 372, CYAN_HI, 5);
    quad(r, fx0, 474, fx1, 250, fx1, 284, fx0, 508, SILVER_HI, 4);
    {
        double ph = std::fmod(anim * 0.0016, 1.0);
        double sx = fx0 - 180 + ph * (fx1 - fx0 + 360);
        quad(r, sx, fy0, sx + 120, fy0, sx + 40, fy1, sx - 80, fy1, CYAN_HI, 3);
    }

    // ---- edge AO (walls & lip) ----
    for (int i = 0; i < 18; ++i) fillR(r, (int)fx0, (int)fy0 + i, (int)(fx1 - fx0), 1, INK, (int)(66 * (1.0 - i / 18.0)));
    for (int i = 0; i < 14; ++i) fillR(r, (int)fx0 + i, (int)fy0, 1, (int)(fy1 - fy0), INK, (int)(58 * (1.0 - i / 14.0)));
    for (int i = 0; i < 14; ++i) fillR(r, (int)fx1 - 1 - i, (int)fy0, 1, (int)(fy1 - fy0), INK, (int)(58 * (1.0 - i / 14.0)));
    for (int i = 0; i < 12; ++i) fillR(r, (int)fx0, (int)fy1 - 1 - i, (int)(fx1 - fx0), 1, INK, (int)(62 * (1.0 - i / 12.0)));

    // ---- flush inlaid frame: single cold pewter hairline + subtle corner brackets ----
    const double ix0 = 72, iy0 = 98, ix1 = 728, iy1 = 528;
    fillR(r, (int)ix0, (int)iy0, (int)(ix1 - ix0), 1, FRAME_LO, 115);
    fillR(r, (int)ix0, (int)iy0 + 1, (int)(ix1 - ix0), 1, KEYLIGHT, 26);
    fillR(r, (int)ix0, (int)iy1, (int)(ix1 - ix0), 1, FRAME_LO, 115);
    fillR(r, (int)ix0, (int)iy1 - 1, (int)(ix1 - ix0), 1, KEYLIGHT, 24);
    fillR(r, (int)ix0, (int)iy0, 1, (int)(iy1 - iy0), FRAME_LO, 115);
    fillR(r, (int)ix1, (int)iy0, 1, (int)(iy1 - iy0), FRAME_LO, 115);
    for (int c = 0; c < 4; ++c) {
        double cx = (c & 1) ? ix1 : ix0, cy = (c & 2) ? iy1 : iy0;
        double dx = (c & 1) ? -1.0 : 1.0, dy = (c & 2) ? -1.0 : 1.0;
        thickC(r, cx, cy, cx + dx * 28, cy, 2.0, FRAME_LO, 160);
        thickC(r, cx, cy, cx, cy + dy * 28, 2.0, FRAME_LO, 160);
        thickC(r, cx + dx * 1, cy + dy * 1, cx + dx * 28, cy + dy * 1, 1.0, KEYLIGHT, 52);
        diamond(r, cx + dx * 12, cy + dy * 12, 3.2, 3.2, FRAME, 140);
        diamond(r, cx + dx * 12, cy + dy * 12, 1.2, 1.2, KEYLIGHT, 110);
    }
}

// ---- per-room floor motifs ---------------------------------------------------
static inline void theme1A(Scene& s) {
    SDL_Renderer* r = s.r;
    const double cx = 400, cy = 330;
    // three-way threshold sigil
    ellRing(r, cx, cy, 98, 74, ROSE_LO, 150, 2.0, 56);
    ellRing(r, cx, cy, 90, 67, ROSE, 120, 1.0, 56);
    ellRing(r, cx, cy, 64, 48, SILVER, 100, 1.0, 48);
    ellRing(r, cx, cy, 30, 23, CYAN, 90, 1.0, 32);
    for (int k = 0; k < 8; ++k) {
        double a = k * ch3::PI * 0.25 + ch3::PI * 0.125;
        double r0 = (k & 1) ? 35.0 : 48.0, r1 = (k & 1) ? 70.0 : 82.0;
        lineC(r, cx + std::cos(a) * r0, cy + std::sin(a) * r0 * 0.78, cx + std::cos(a) * r1, cy + std::sin(a) * r1 * 0.78,
              (k & 1) ? CYAN : FRAME, 100);
    }
    // three ways north: rune paths from the sigil to the centre door and the two ledges
    struct Path { double tx; };
    const double targets[3] = {198.0, 400.0, 602.0};
    for (int i = 0; i < 3; ++i) {
        double tx = targets[i];
        double mx = (tx + 400.0) * 0.5;
        double turnY = 190.0;
        // curved path approximated with 3 segments
        double p0x = 400 + (tx - 400) * 0.28, p0y = 290;
        double p1x = tx + (tx - 400) * 0.06, p1y = 220;
        double p2x = tx, p2y = 150;
        thickC(r, p0x, p0y, p1x, p1y, 5.0, ROSE_LO, 55);
        thickC(r, p1x, p1y, p2x, p2y, 5.0, ROSE_LO, 55);
        thickC(r, p0x, p0y, p1x, p1y, 2.0, FRAME, 105);
        thickC(r, p1x, p1y, p2x, p2y, 2.0, FRAME, 105);
        thickC(r, p0x, p0y, p1x, p1y, 0.8, CYAN_HI, 140);
        thickC(r, p1x, p1y, p2x, p2y, 0.8, CYAN_HI, 140);
        for (int k = 0; k < 3; ++k) {
            double t = 0.35 + k * 0.24;
            double qx = tx * t + 400 * (1 - t);
            double qy = 290 + (150 - 290) * t;
            chevron(r, qx, qy, 12.0, -ch3::PI * 0.5, CYAN_HI, 150, 2.0);
        }
        diamond(r, tx, 120, 4.4, 5.8, FRAME_HI, 140);
        (void)mx; (void)turnY; (void)p0x;
    }
    // crash site (wreck at 333,466): scorch, gouges, shards
    ellipseC(r, 336, 470, 98, 44, INK, 100);
    ellipseC(r, 333, 468, 68, 28, Col{32, 15, 16}, 80);
    ellipseC(r, 338, 466, 40, 16, ROSE_LO, 32);
    for (int k = 0; k < 9; ++k) {
        double a = -ch3::PI * 0.5 + (k - 4) * 0.44;
        crackLine(r, 333 + std::cos(a) * 38, 468 + std::sin(a) * 13, a, 46 + 26 * phash01((unsigned)(k * 17 + 2)), k + 11,
                  SILVER_LO, 100, 1.0, 4);
        crackLine(r, 333 + std::cos(a) * 38, 468 + std::sin(a) * 13, a, 40, k + 31, CYAN, 46, 1.0, 4);
    }
    // skid gouges from the south-east
    thickC(r, 392, 538, 356, 488, 3.2, INK, 115);
    thickC(r, 408, 536, 372, 486, 2.6, INK, 105);
    thickC(r, 392, 538, 356, 488, 1.2, ROSE_LO, 75);
    // scattered glass shards
    for (int k = 0; k < 12; ++k) {
        double hx = phash01((unsigned)(k * 37 + 9)), hy = phash01((unsigned)(k * 53 + 4));
        double x = 246 + hx * 178, y = 438 + hy * 78;
        double sz = 2.2 + 2.8 * phash01((unsigned)(k * 19 + 7));
        Col sc = (k % 3 == 0) ? CYAN : ((k % 3 == 1) ? ROSE : SILVER_HI);
        double nearHull = (std::fabs(x - 333) < 56 && std::fabs(y - 468) < 34) ? 0.35 : 1.0;
        diamond(r, x, y, sz, sz * 1.4, sc, (int)(160 * nearHull));
        if (k % 4 == 0 && nearHull > 0.5) star(r, x, y, sz * 1.4, WHITE, 70);
    }
    // side mirror glints on floor
    ellipseC(r, 150, 292, 36, 14, CYAN, 22);
    ellipseC(r, 650, 292, 36, 14, CYAN, 22);
}

static inline void theme1B(Scene& s) {
    SDL_Renderer* r = s.r;
    // bridge deck (x 358..442, y 236..394)
    vgrad(r, 358, 236, 84, 158, Col{20, 42, 58}, 255, Col{10, 22, 34}, 255);
    for (int y = 250; y < 394; y += 26) {
        fillR(r, 360, y, 80, 1, SILVER_LO, 95);
        fillR(r, 360, y + 1, 80, 1, INK, 80);
    }
    for (int x = 358; x <= 442; x += 21) fillR(r, x, 236, 1, 158, CYAN_LO, 60);
    // rails
    fillR(r, 357, 236, 3, 158, ROSE_LO, 220);
    fillR(r, 358, 236, 1, 158, ROSE_HI, 160);
    fillR(r, 440, 236, 3, 158, ROSE_LO, 220);
    fillR(r, 441, 236, 1, 158, ROSE_HI, 160);
    // glass edge glow
    addBand(r, 360, 240, 360, 392, 8, CYAN, 46);
    addBand(r, 440, 240, 440, 392, 8, CYAN, 46);
    for (int k = 0; k < 5; ++k) {
        double y = 250 + k * 31;
        diamond(r, 400, y, 3.2, 4.0, CYAN, 90);
    }
    // top platform inlay
    fillR(r, 84, 104, 632, 1, SILVER_LO, 60);
    fillR(r, 84, 216, 632, 1, ROSE_LO, 70);
    fillR(r, 84, 104, 1, 112, SILVER_LO, 50);
    fillR(r, 715, 104, 1, 112, SILVER_LO, 50);
    ellRing(r, 400, 124, 46, 22, ROSE, 110, 1.6, 32);
    ellRing(r, 400, 124, 32, 15, CYAN, 100, 1.0, 24);
    diamond(r, 400, 124, 5.0, 6.4, FRAME_HI, 140);
    // tall mirror floor reflections (mirrors at 170,160 and 630,160)
    for (int side = 0; side < 2; ++side) {
        double mx = side ? 630 : 170;
        quad(r, mx - 36, 190, mx + 36, 190, mx + 46, 350, mx - 46, 350, CYAN, 9);
        for (int k = 0; k < 4; ++k) fillR(r, (int)(mx - 26 + k * 14), 194, 2, 110 - k * 14, CYAN_HI, 15);
    }
    // bottom platform inlay
    fillR(r, 84, 408, 632, 1, SILVER_LO, 60);
    fillR(r, 84, 520, 632, 1, ROSE_LO, 70);
    ellRing(r, 400, 512, 46, 22, ROSE, 110, 1.6, 32);
    ellRing(r, 400, 512, 32, 15, CYAN, 100, 1.0, 24);
    diamond(r, 400, 512, 5.0, 6.4, FRAME_HI, 140);
    // pit-edge chevrons along the chasm rims
    for (int k = 0; k < 7; ++k) {
        chevron(r, 100 + k * 34, 228, 9.0, ch3::PI * 0.5, CYAN, 70, 1.8);
        chevron(r, 510 + k * 34, 228, 9.0, ch3::PI * 0.5, CYAN, 70, 1.8);
        chevron(r, 100 + k * 34, 402, 9.0, -ch3::PI * 0.5, CYAN, 70, 1.8);
        chevron(r, 510 + k * 34, 402, 9.0, -ch3::PI * 0.5, CYAN, 70, 1.8);
    }
    // statue plinth rings
    ellRing(r, 140, 460, 28, 13, ROSE_LO, 100, 1.4, 24);
    ellRing(r, 660, 460, 28, 13, ROSE_LO, 100, 1.4, 24);
}

static inline void theme1C(Scene& s) {
    SDL_Renderer* r = s.r;
    // central gear-dais ring around (400,322) — cold pewter/steel engine motif
    const double cx = 400, cy = 322;
    ellRing(r, cx, cy, 86, 60, FRAME_LO, 140, 2.0, 48);
    ellRing(r, cx, cy, 76, 53, SILVER_LO, 90, 1.0, 44);
    for (int k = 0; k < 12; ++k) {
        double a = k * (ch3::PI / 6.0) + s.anim * 0.004;
        double r0 = 84, r1 = 94;
        lineC(r, cx + std::cos(a) * r0, cy + std::sin(a) * r0 * 0.7, cx + std::cos(a) * r1, cy + std::sin(a) * r1 * 0.7,
              (k & 1) ? FRAME : CYAN_LO, 105);
    }
    // rotating cyan arc ticks (2)
    for (int k = 0; k < 2; ++k) {
        double a0 = s.anim * 0.012 + k * ch3::PI;
        ellArc(r, cx, cy, 90, 62, a0, a0 + 0.8, CYAN_HI, 85, 1.2, 14);
    }
    // chest landing circle at (682,354) — a real chest spawns here: amber landing (interactive)
    ellRing(r, 682, 354, 46, 28, AMBER_LO, 105, 1.6, 32);
    ellRing(r, 682, 354, 34, 20, AMBER, 75, 1.0, 24);
    for (int k = 0; k < 8; ++k) {
        double a = k * ch3::PI * 0.25;
        lineC(r, 682 + std::cos(a) * 38, 354 + std::sin(a) * 22, 682 + std::cos(a) * 48, 354 + std::sin(a) * 30, AMBER, 85);
    }
    // stair-base shadows / inlays
    ellRing(r, 118, 452, 44, 22, SILVER_LO, 66, 1.2, 28);
    ellRing(r, 682, 452, 44, 22, SILVER_LO, 66, 1.2, 28);
    // corner statue-pair rings (2, faint)
    ellRing(r, 148, 490, 34, 20, FRAME_LO, 90, 1.4, 28);
    ellRing(r, 652, 490, 34, 20, FRAME_LO, 90, 1.4, 28);
    // skid arcs in the lanes (4, subtle)
    for (int k = 0; k < 4; ++k) {
        double x = 130 + k * 74 + 20 * phash01((unsigned)(k * 23 + 1));
        double y = 238 + (phash01((unsigned)(k * 41 + 3)) - 0.5) * 20;
        thickC(r, x, y, x + 22, y + 4, 2.0, INK, 55);
        thickC(r, x + 3, y + 6, x + 26, y + 8, 1.4, FRAME_LO, 55);
        double y2 = 400 + (phash01((unsigned)(k * 67 + 2)) - 0.5) * 34;
        double x2 = 150 + k * 68;
        thickC(r, x2, y2, x2 + 26, y2 + 3, 2.2, INK, 55);
    }
    // mirror sheen in the middle
    quad(r, 120, 300, 300, 280, 320, 300, 140, 326, CYAN_HI, 6);
}

static inline void theme1D(Scene& s) {
    SDL_Renderer* r = s.r;
    const double cx = 400, cy = 305;
    const double R = 156.0;
    // octagon (2 passes: cold pewter outer + steel inner)
    for (int pass = 0; pass < 2; ++pass) {
        double rr = R - pass * 8.0;
        Col c = pass == 0 ? FRAME_LO : SILVER_LO;
        int a = pass == 0 ? 150 : 100;
        double px = cx + rr * std::cos(ch3::PI * 0.125 + 0.0), py = cy + rr * std::sin(ch3::PI * 0.125);
        for (int k = 1; k <= 8; ++k) {
            double a2 = ch3::PI * 0.125 + k * ch3::PI * 0.25;
            double nx = cx + rr * std::cos(a2), ny = cy + rr * std::sin(a2);
            thickC(r, px, py, nx, ny, pass == 0 ? 2.2 : 1.2, c, a);
            px = nx; py = ny;
        }
    }
    // 8-point silver star + inner ring (cold focal sigil; no gold)
    for (int k = 0; k < 8; ++k) {
        double a = ch3::PI * 0.125 + k * ch3::PI * 0.25;
        double r1 = (k & 1) ? 96.0 : 122.0;
        thickC(r, cx + std::cos(a) * 44, cy + std::sin(a) * 44, cx + std::cos(a) * r1, cy + std::sin(a) * r1,
               2.0, (k & 1) ? SILVER : FRAME, 110);
        lineC(r, cx + std::cos(a) * 44, cy + std::sin(a) * 44, cx + std::cos(a) * r1, cy + std::sin(a) * r1, CYAN_HI, 46);
        diamond(r, cx + std::cos(a) * 108, cy + std::sin(a) * 108, 4.2, 5.2, (k & 1) ? FRAME_HI : CYAN_HI, 130);
    }
    ellRing(r, cx, cy, 100, 100, CYAN, 56, 1.0, 56);
    // rotating cyan arcs on the outer ring (2)
    for (int k = 0; k < 2; ++k) {
        double a0 = s.anim * 0.008 + k * ch3::PI;
        ellArc(r, cx, cy, 138, 138, a0, a0 + 0.5, CYAN_HI, 85, 1.6, 14);
    }
    // processional runners: south -> dais, and from the side doors (cold)
    struct Band { double x0, y0, x1, y1; };
    const Band bands[3] = {
        {376, 372, 424, 538}, {372, 360, 384, 538}, {416, 360, 428, 538},
    };
    for (int b = 0; b < 3; ++b) {
        const Band& q = bands[b];
        fillR(r, (int)q.x0, (int)q.y0, (int)(q.x1 - q.x0), (int)(q.y1 - q.y0), Col{20, 26, 38}, b == 0 ? 130 : 95);
        fillR(r, (int)q.x0, (int)q.y0, 1, (int)(q.y1 - q.y0), FRAME_LO, 105);
        fillR(r, (int)q.x1, (int)q.y0, 1, (int)(q.y1 - q.y0), FRAME_LO, 105);
    }
    for (int k = 0; k < 3; ++k) {
        diamond(r, 400, 388 + k * 44, 4.0, 4.8, FRAME_HI, 110);
        lineC(r, 400, 394 + k * 44, 400, 410 + k * 44, FRAME_LO, 95);
    }
    // side-door runners (cold)
    for (int side = 0; side < 2; ++side) {
        double x0 = side ? 560.0 : 66.0, x1 = side ? 734.0 : 240.0;
        for (int k = 0; k < 2; ++k) {
            double y = (k == 0) ? 197.0 : 397.0;
            fillR(r, (int)x0, (int)y, (int)(x1 - x0), 14, Col{20, 26, 38}, 95);
            fillR(r, (int)x0, (int)y, (int)(x1 - x0), 1, FRAME_LO, 95);
            fillR(r, (int)x0, (int)y + 13, (int)(x1 - x0), 1, FRAME_LO, 95);
            for (double xx = x0 + 20; xx < x1 - 12; xx += 44) diamond(r, xx, y + 7, 3.4, 4.2, FRAME_HI, 100);
        }
    }
    // chandelier light pools (cool, faint)
    const double chx[4] = {260, 540, 260, 540};
    const double chy[4] = {260, 260, 410, 410};
    for (int k = 0; k < 4; ++k) {
        glow(r, chx[k], chy[k], 58, CYAN, 12, 0.9);
        ellRing(r, chx[k], chy[k], 32, 20, SILVER_LO, 46, 1.0, 24);
    }
    // statue plinth rings (2, faint)
    const double stx[4] = {130, 670, 130, 670};
    const double sty[4] = {180, 180, 460, 460};
    for (int k = 0; k < 4; ++k) ellRing(r, stx[k], sty[k] + 22, 28, 14, FRAME_LO, 80, 1.4, 24);
}

static inline void theme1E(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    // restrained cool prism fan from the north mirror: ice -> violet -> cyan
    tri(r, 400, 132, 170, 524, 300, 530, CYAN, 11);
    tri(r, 400, 132, 300, 530, 420, 534, VIOLET, 10);
    tri(r, 400, 132, 470, 530, 620, 522, Col{150, 190, 222}, 9);
    // caustic arcs under the six floating prism blocks (2 layers, cool)
    const double bx[6] = {292, 400, 508, 292, 400, 508};
    const double by[6] = {281, 281, 281, 368, 368, 368};
    for (int k = 0; k < 6; ++k) {
        for (int j = 0; j < 2; ++j) {
            Col c = (j == 0) ? CYAN : VIOLET_HI;
            ellArc(r, bx[k], by[k] + 34, 34 + j * 8, 12 + j * 2, 0.15, ch3::PI - 0.15, c, 66 - j * 16, 1.4, 20);
        }
        diamond(r, bx[k], by[k] + 46, 2.8, 3.4, CYAN_HI, 105);
    }
    // stairwell arcs rising from the south stair (4, cool)
    for (int k = 0; k < 4; ++k) {
        double ry = 70 + k * 44;
        int a = 62 - k * 8;
        ellArc(r, 400, 560, 170 + k * 28, ry, ch3::PI * 1.08, ch3::PI * 1.92, (k & 1) ? SILVER_LO : FRAME_LO, a, 1.4, 40);
    }
    // guide paths from the west / east doors to the centre (thin cold lines + 2 chevrons)
    for (int side = 0; side < 2; ++side) {
        for (int k = 0; k < 2; ++k) {
            double y = (k == 0) ? 203.0 : 407.0;
            fillR(r, (int)(side ? 560 : 64), (int)y, 176, 1, FRAME_LO, 80);
            fillR(r, (int)(side ? 560 : 64), (int)y + 14, 176, 1, FRAME_LO, 80);
            for (int j = 0; j < 2; ++j) {
                double xx = side ? (592 + j * 42) : (212 - j * 42);
                chevron(r, xx, y + 7, 8.0, side ? 0.0 : ch3::PI, CYAN, 82, 1.8);
            }
        }
    }
    // a few drifting crystal glints (4, cold; the prism blocks are the focal)
    for (int k = 0; k < 4; ++k) {
        double hx = phash01((unsigned)(k * 37 + 3)), hy = phash01((unsigned)(k * 71 + 9));
        double x = 90 + hx * 620, y = 110 + hy * 420;
        double tw = 0.5 + 0.5 * std::sin(anim * 0.03 + k * 1.7);
        if (tw > 0.45) star(r, x, y, 2.6 + 1.8 * tw, (k & 1) ? CYAN_HI : VIOLET_HI, (int)(34 + 70 * tw));
    }
}

static inline void theme1F(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const double cx = 400, cy = 195;
    // expanding echo ring (2)
    for (int k = 0; k < 2; ++k) {
        double phase = std::fmod(anim * 0.012 + k * 0.5, 1.0);
        double rr = 46 + phase * 150;
        int a = (int)((1.0 - phase) * 88);
        ellRing(r, cx, cy + 20, rr, rr * 0.62, CYAN, a, 1.4, 48);
    }
    // static echo rings (2)
    ellRing(r, cx, cy + 30, 88, 58, FRAME_LO, 95, 1.6, 48);
    ellRing(r, cx, cy + 30, 118, 76, CYAN, 46, 1.0, 56);
    // rune petals around the altar base (6, cold)
    for (int k = 0; k < 6; ++k) {
        double a = k * ch3::PI / 3.0 + 0.25;
        diamond(r, cx + std::cos(a) * 102, cy + 30 + std::sin(a) * 68, 3.0, 3.8, (k & 1) ? CYAN : SILVER, 105);
    }
    // wisp motes drifting around the altar (6, quiet)
    for (int k = 0; k < 6; ++k) {
        double a = anim * 0.014 + k * (2.0 * ch3::PI / 6.0);
        double rad = 74 + 16 * std::sin(k * 1.3 + anim * 0.025);
        double x = 400 + std::cos(a) * rad * 1.3, y = 260 + std::sin(a) * rad * 0.62;
        glow(r, x, y, 8.0, CYAN, 54);
        disc(r, x, y, 1.6, CYAN_HI, 165);
    }
    // urn pedestal rings
    const double px[5] = {300, 500, 400, 300, 500};
    const double py[5] = {255, 255, 345, 440, 440};
    for (int k = 0; k < 5; ++k) {
        ellRing(r, px[k], py[k] + 10, 23, 11, SILVER_LO, 86, 1.4, 24);
        diamond(r, px[k], py[k] + 10, 2.6, 3.2, FRAME, 95);
    }
    // flanking arcs from the corner pillars
    ellArc(r, 159, 149, 40, 40, 0.2, 1.7, SILVER_LO, 60, 1.2, 16);
    ellArc(r, 641, 149, 40, 40, 1.4, 2.9, SILVER_LO, 60, 1.2, 16);
    ellArc(r, 159, 469, 40, 40, -1.7, -0.2, SILVER_LO, 60, 1.2, 16);
    ellArc(r, 641, 469, 40, 40, 0.2, 1.7, SILVER_LO, 60, 1.2, 16);
}

static inline void theme1G(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    // upper chart platform (x 300..660, y 84..250) — cold slate landing
    fillR(r, 300, 84, 360, 166, Col{13, 21, 33}, 130);
    fillR(r, 300, 250, 360, 1, FRAME_LO, 180);
    fillR(r, 300, 251, 360, 1, SILVER_LO, 95);
    for (int x = 310; x < 660; x += 22) fillR(r, x, 253, 2, 4, FRAME_LO, 100);
    fillR(r, 300, 84, 2, 166, FRAME_LO, 130);
    fillR(r, 658, 84, 2, 166, FRAME_LO, 130);
    ellRing(r, 560, 168, 34, 18, CYAN, 105, 1.6, 28);
    ellRing(r, 560, 168, 22, 12, SILVER_LO, 85, 1.0, 20);
    // (no floor-wide star dust: the chart inlays are the celestial content)
    // orbital rings around the big star chart at (540,360) — one ring + one slow cold arc
    ellRing(r, 540, 360, 164, 100, SILVER_LO, 62, 1.2, 60);
    ellArc(r, 540, 360, 180, 112, anim * 0.004, anim * 0.004 + 1.1, CYAN, 100, 1.4, 20);
    // small western constellation at (230, 330) — cold stars
    const double cx2[7] = {160, 195, 228, 270, 246, 214, 186};
    const double cy2[7] = {380, 330, 362, 320, 300, 286, 300};
    for (int k = 0; k < 6; ++k) lineC(r, cx2[k], cy2[k], cx2[k + 1], cy2[k + 1], SILVER, 78);
    for (int k = 0; k < 7; ++k) {
        double tw = 0.5 + 0.5 * std::sin(anim * 0.03 + k * 1.9);
        glow(r, cx2[k], cy2[k], 7, CYAN, (int)(22 + 26 * tw));
        diamond(r, cx2[k], cy2[k], 2.4, 3.0, (k & 1) ? CYAN_HI : FRAME_HI, 180);
    }
    ellRing(r, 218, 330, 78, 60, CYAN_LO, 60, 1.0, 36);
    // astrolabe compass at top-left of the platform
    ellRing(r, 350, 160, 30, 22, FRAME, 85, 1.2, 24);
    for (int k = 0; k < 4; ++k) {
        double a = k * ch3::PI * 0.5 + 0.25;
        lineC(r, 350 + std::cos(a) * 8, 160 + std::sin(a) * 6, 350 + std::cos(a) * 28, 160 + std::sin(a) * 20, FRAME_LO, 85);
    }
    // suspended displays (drawn overhead): only a faint light pool reaches the floor
    glow(r, 170, 250, 32, Col{160, 196, 214}, 20, 0.62);
    glow(r, 690, 290, 32, Col{160, 196, 214}, 20, 0.62);
    // stair-base inlay
    ellRing(r, 500, 278, 58, 18, FRAME_LO, 100, 1.6, 32);
}

static inline void theme1H(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const double cx = 400, cy = 322;
    // mirror-water ripples around the long mirror table (2)
    for (int k = 0; k < 2; ++k) {
        double phase = std::fmod(anim * 0.009 + k * 0.5, 1.0);
        double rx = 40 + phase * 150, ry = rx * 0.42;
        int a = (int)((1.0 - phase) * 74);
        ellRing(r, cx, cy, rx, ry, CYAN, a, 1.3, 48);
    }
    ellRing(r, cx, cy, 150, 62, FRAME_LO, 75, 1.2, 56);
    for (int k = 0; k < 6; ++k) {
        double a = k * ch3::PI / 3.0 + 0.3;
        diamond(r, cx + std::cos(a) * 160, cy + std::sin(a) * 67, 3.0, 3.8, (k & 1) ? CYAN : FRAME, 100);
    }
    // vertical reflection band from the north mirror
    quad(r, 356, 150, 444, 150, 470, 360, 330, 360, CYAN, 9);
    for (int k = 0; k < 3; ++k) fillR(r, 372 + k * 22, 154, 2, 176 - k * 14, CYAN_HI, 12);
    // mirror water wave filigree (3 rows, quiet)
    for (int k = 0; k < 3; ++k) {
        double y = 344 + k * 30;
        for (double x = 120; x < 690; x += 22) {
            double yy = y + std::sin(x * 0.05 + k * 1.1 + anim * 0.02) * 3.0;
            lineC(r, x, yy, x + 14, yy + std::sin((x + 14) * 0.05 + k * 1.1 + anim * 0.02) * 3.0, SILVER_LO, 24);
        }
    }
    // echo tile inlay around (620, 434) is drawn flush by drawTelepathyTile
    // south corridor guard rails flanking the big-key stair
    thickC(r, 356, 472, 356, 538, 2.4, FRAME_LO, 130);
    thickC(r, 444, 472, 444, 538, 2.4, FRAME_LO, 130);
    thickC(r, 356, 472, 356, 538, 1.0, FRAME, 100);
    thickC(r, 444, 472, 444, 538, 1.0, FRAME, 100);
    // side block shadows are cast by drawSolidShadows; 1H pillars are wall pilasters.
    // faint lock emblem before the big-key south door (cold structure inlay; the
    // door lock itself carries the amber interactive signal)
    ellRing(r, 400, 516, 28, 14, FRAME_LO, 105, 1.4, 24);
    diamond(r, 400, 516, 4.4, 5.6, FRAME, 115);
}

static inline void theme1J(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const bool active = s.rs->ambushStarted && !s.rs->cleared;
    const double acx = 336.0, acy = 322.0;   // altar at (336,322) per room def
    // dark violet wash
    quad(r, FX0, FY0, FX1, FY0, FX1, FY1, FX0, FY1, VIOLET_LO, 30);
    quad(r, 120, 300, 320, 100, 420, 100, 220, 300, INK, 54);
    // cracks radiating from the altar (8)
    for (int k = 0; k < 8; ++k) {
        double a = k * (2.0 * ch3::PI / 8.0) + 0.17;
        crackLine(r, acx + std::cos(a) * 50, acy + std::sin(a) * 32, a, 120 + 80 * phash01((unsigned)(k * 23 + 3)), k + 5,
                  SILVER_LO, 92, 1.0, 6);
        if (k % 2 == 0) crackLine(r, acx + std::cos(a) * 50, acy + std::sin(a) * 32, a, 110, k + 55, VIOLET_HI, 58, 1.0, 5);
    }
    // ritual ring under the altar (2 rings: violet/echo -> crimson when ambush live)
    ellRing(r, acx, acy, 126, 86, (active ? CRIMSON : VIOLET), 112, 2.0, 56);
    ellRing(r, acx, acy, 64, 44, SILVER_LO, 84, 1.2, 36);
    for (int k = 0; k < 6; ++k) {
        double a = k * (ch3::PI / 3.0) + 0.2;
        double x = acx + std::cos(a) * 118, y = acy + std::sin(a) * 80;
        double p = 0.5 + 0.5 * std::sin(anim * 0.07 + k * 1.3);
        diamond(r, x, y, 4.2, 5.2, (active ? CRIMSON_HI : VIOLET_HI), (int)(95 + 80 * (active ? p : 0.2)));
        if (active) glow(r, x, y, 12, CRIMSON, (int)(54 + 48 * p));
    }
    // broken mirror facets (3)
    for (int k = 0; k < 3; ++k) {
        double hx = phash01((unsigned)(k * 47 + 5)), hy = phash01((unsigned)(k * 71 + 3));
        double x = 130 + hx * 540, y = 150 + hy * 340;
        if (x > 220 && x < 470 && y > 230 && y < 400) continue;
        double sz = 12 + 14 * phash01((unsigned)(k * 13 + 1));
        tri(r, x, y - sz, x + sz * 0.8, y + sz * 0.5, x - sz * 0.7, y + sz * 0.3, Col{34, 46, 68}, 95);
        lineC(r, x, y - sz, x + sz * 0.8, y + sz * 0.5, SILVER, 75);
        lineC(r, x - sz * 0.7, y + sz * 0.3, x, y - sz, VIOLET_HI, 58);
    }
    // pot rings
    const double px[4] = {180, 620, 180, 620};
    const double py[4] = {195, 195, 445, 445};
    for (int k = 0; k < 4; ++k) ellRing(r, px[k], py[k] + 10, 23, 11, VIOLET_LO, 120, 1.4, 24);
    // bone plinth ellipses (2)
    ellRing(r, 180, 470, 40, 20, SILVER_LO, 66, 1.2, 28);
    ellRing(r, 620, 470, 40, 20, SILVER_LO, 66, 1.2, 28);
    // corner shadows
    for (int c = 0; c < 4; ++c) {
        double x = (c & 1) ? 740 : 60, y = (c & 2) ? 536 : 88;
        glow(r, x, y, 110, INK, 74);
    }
}

static inline void theme1K(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const double cx = 400, cy = 330;
    // astrolabe: 2 outer rings + 24 degree ticks (cold; no gold)
    ellRing(r, cx, cy, 152, 118, FRAME_LO, 145, 2.4, 72);
    ellRing(r, cx, cy, 132, 102, SILVER_LO, 90, 1.2, 64);
    for (int k = 0; k < 24; ++k) {
        double a = k * (2.0 * ch3::PI / 24.0);
        double len = (k % 3 == 0) ? 11.0 : 5.5;
        lineC(r, cx + std::cos(a) * 131, cy + std::sin(a) * 100, cx + std::cos(a) * (131 + len), cy + std::sin(a) * (100 + len * 0.78),
              (k % 3 == 0) ? CYAN : SILVER_LO, 105);
    }
    // orbit ellipse (1)
    ellRing(r, cx, cy, 176, 64, CYAN_LO, 66, 1.2, 64);
    // rotating zodiac ring: 8 cold diamonds + subtle ring
    ellRing(r, cx, cy, 112, 86, FRAME_LO, 66, 1.0, 56);
    for (int k = 0; k < 8; ++k) {
        double a = anim * 0.006 + k * (ch3::PI / 4.0);
        double x = cx + std::cos(a) * 112, y = cy + std::sin(a) * 86;
        double p = 0.5 + 0.5 * std::sin(anim * 0.04 + k * 1.1);
        diamond(r, x, y, 4.2, 5.0, (k & 1) ? CYAN_HI : FRAME_HI, (int)(110 + 60 * p));
        lineC(r, cx + std::cos(a) * 96, cy + std::sin(a) * 74, x, y, FRAME_LO, 65);
    }
    // 8-point compass rose (cold silver/steel; the compass is a structure relic)
    for (int k = 0; k < 8; ++k) {
        double a = -ch3::PI * 0.5 + k * ch3::PI * 0.25;
        double r1 = (k & 1) ? 66.0 : 96.0;
        double w = 0.09;
        tri(r, cx + std::cos(a) * r1, cy + std::sin(a) * r1,
            cx + std::cos(a + w) * 30, cy + std::sin(a + w) * 30,
            cx + std::cos(a - w) * 30, cy + std::sin(a - w) * 30,
            (k & 1) ? FRAME_LO : SILVER, (k & 1) ? 82 : 105);
        lineC(r, cx + std::cos(a) * 22, cy + std::sin(a) * 22, cx + std::cos(a) * r1, cy + std::sin(a) * r1, CYAN_HI, 68);
    }
    // slowly turning needles
    for (int k = 0; k < 2; ++k) {
        double a = anim * 0.004 * (k == 0 ? 1.0 : -1.6) + k * 0.8;
        thickC(r, cx - std::cos(a) * 58, cy - std::sin(a) * 58, cx + std::cos(a) * 58, cy + std::sin(a) * 58, 2.0,
               k == 0 ? CYAN_HI : FRAME_HI, 130);
        diamond(r, cx + std::cos(a) * 58, cy + std::sin(a) * 58, 4.0, 5.0, WHITE, 160);
    }
    ellRing(r, cx, cy, 42, 34, FRAME, 125, 2.0, 32);
    ellRing(r, cx, cy, 30, 24, SILVER_LO, 95, 1.0, 24);
    disc(r, cx, cy, 8, Col{22, 34, 48}, 180);
    disc(r, cx, cy, 4, CYAN_HI, 210);
    // moon phases ring (4)
    for (int k = 0; k < 4; ++k) {
        double a = k * ch3::PI * 0.5 + 0.35;
        double x = cx + std::cos(a) * 72, y = cy + std::sin(a) * 56;
        disc(r, x, y, 4.6, (k < 2) ? SILVER_HI : SILVER_LO, 110);
        disc(r, x + ((k % 2) == 0 ? 1.6 : -1.6), y, 3.8, GLASS_D, 175);
    }
    // rays toward the chest dais at the north (3, cold)
    for (int k = -1; k <= 1; ++k) {
        double x0 = cx + k * 26, y0 = cy - 118;
        lineC(r, x0, y0, 400 + k * 11, 150, FRAME_LO, 72);
    }
    // suspended displays (overhead): faint floor light pools only
    glow(r, 150, 340, 32, Col{160, 196, 214}, 20, 0.62);
    glow(r, 650, 340, 32, Col{160, 196, 214}, 20, 0.62);
    // stair threshold
    ellArc(r, 400, 560, 82, 40, ch3::PI * 1.12, ch3::PI * 1.88, FRAME_LO, 115, 1.8, 28);
    ellArc(r, 400, 560, 68, 32, ch3::PI * 1.12, ch3::PI * 1.88, CYAN, 86, 1.2, 24);
    // corner pillar rings (2)
    const double qx[4] = {237, 563, 237, 563};
    const double qy[4] = {257, 257, 417, 417};
    for (int k = 0; k < 2; ++k) ellRing(r, qx[k], qy[k], 28, 22, SILVER_LO, 72, 1.2, 24);
}

static inline void theme1L(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    // dark gallery: cracked mirror floor, faint sheen, gallery inlay
    quad(r, FX0, FY0, FX1, FY0, FX1, FY1, FX0, FY1, Col{8, 11, 24}, 72);
    // big central crack web (7 main cracks)
    for (int k = 0; k < 7; ++k) {
        double a = k * (2.0 * ch3::PI / 7.0) + 0.28;
        crackLine(r, 400 + std::cos(a) * 48, 305 + std::sin(a) * 26, a, 110 + 70 * phash01((unsigned)(k * 29 + 2)), k + 9,
                  SILVER_LO, 92, 1.0, 6);
        if (k % 3 == 0) crackLine(r, 400, 305, a, 160, k + 77, CYAN, 50, 1.0, 7);
    }
    // mosaic mirror pool (variant 4 drawn separately) — ripple rings
    for (int k = 0; k < 2; ++k) {
        double ph = std::fmod(anim * 0.008 + k * 0.5, 1.0);
        ellRing(r, 400, 302, 54 + ph * 90, 26 + ph * 44, CYAN, (int)((1 - ph) * 56), 1.2, 44);
    }
    ellRing(r, 400, 302, 104, 52, FRAME_LO, 92, 1.6, 48);
    ellRing(r, 400, 302, 92, 46, SILVER_LO, 80, 1.0, 44);
    // side floor mirror pools (150/650,430) are drawn flush by drawFloorMirrorPools;
    // two cold glints remain on the inlaid glass around them.
    for (int side = 0; side < 2; ++side) {
        double mx = side ? 650 : 150;
        for (int k = 0; k < 1; ++k) {
            double tw = 0.5 + 0.5 * std::sin(anim * 0.03 + k * 2.1 + side);
            star(r, mx - 38 + k * 38, 396 + k * 7, 2.6 + 1.6 * tw, CYAN_HI, (int)(32 + 60 * tw));
        }
    }
    // moon shafts from above
    quad(r, 280, 100, 360, 100, 330, 460, 240, 460, CYAN, 6);
    quad(r, 470, 100, 540, 100, 600, 440, 520, 440, VIOLET_HI, 5);
    // pillar rings & side edges (2)
    const double qx[4] = {258, 542, 258, 542};
    const double qy[4] = {218, 218, 438, 438};
    for (int k = 0; k < 2; ++k) ellRing(r, qx[k], qy[k], 28, 22, SILVER_LO, 72, 1.2, 24);
    // dark corner shading
    glow(r, 70, 100, 140, INK, 110);
    glow(r, 730, 100, 140, INK, 110);
    glow(r, 70, 530, 140, INK, 110);
    glow(r, 730, 530, 140, INK, 110);
}

static inline void theme1M(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    // long runner from the west door through the centre (cold pewter, no gold)
    fillR(r, 64, 282, 552, 36, Col{17, 22, 34}, 130);
    fillR(r, 64, 282, 552, 1, FRAME_LO, 130);
    fillR(r, 64, 317, 552, 1, FRAME_LO, 130);
    for (double x = 90; x < 600; x += 84) {
        diamond(r, x, 300, 4.4, 5.6, FRAME_HI, 105);
        lineC(r, x + 12, 300, x + 34, 300, FRAME_LO, 75);
    }
    // vertical cross runner
    fillR(r, 386, 190, 28, 300, Col{16, 20, 32}, 105);
    fillR(r, 386, 190, 1, 300, FRAME_LO, 100);
    fillR(r, 413, 190, 1, 300, FRAME_LO, 100);
    // urn niches for the 8 pots (cold rings; the switch/key urn tells are on the urn itself)
    for (size_t i = 0; i < s.rd().pots.size(); ++i) {
        double x = s.rd().pots[i].x, y = s.rd().pots[i].y;
        fillR(r, (int)(x - 27), (int)(y + 8), 54, 12, INK, 70);
        ellRing(r, x, y + 12, 25, 11, SILVER_LO, 105, 1.4, 26);
        diamond(r, x, y + 12, 2.6, 3.2, FRAME, 100);
    }
    // top shelf shadow + cool glass flasks along the shelf (no warm flame on a solid)
    for (int i = 0; i < 10; ++i) fillR(r, 300, 166 + i, 200, 1, INK, (int)(80 * (1 - i / 10.0)));
    for (int k = 0; k < 5; ++k) {
        double x = 320 + k * 40;
        double f = 0.5 + 0.5 * std::sin(anim * 0.1 + k * 1.4);
        ellipseC(r, x, 176, 5.0, 6.4, Col{28, 56, 70}, 240);
        fillR(r, (int)x - 3, 167, 6, 4, Col{36, 74, 90}, 235);
        fillR(r, (int)x - 3, 167, 6, 1, KEYLIGHT, 165);
        fillR(r, (int)x - 3, 168, 1, 9, SILVER_HI, 130);
        diamond(r, x, 174, 2.4, 3.0, (k & 1) ? CYAN_HI : FRAME_HI, (int)(130 + 50 * f));
        glow(r, x, 172, 10, CYAN, (int)(18 + 14 * f), 0.8);
    }
    // suspended displays (overhead): faint floor light pools only
    glow(r, 170, 330, 32, Col{160, 196, 214}, 20, 0.62);
    glow(r, 630, 330, 32, Col{160, 196, 214}, 20, 0.62);
    // corner pillar rings (2)
    const double qx[4] = {168, 632, 168, 632};
    const double qy[4] = {168, 168, 468, 468};
    for (int k = 0; k < 2; ++k) ellRing(r, qx[k], qy[k], 26, 20, SILVER_LO, 70, 1.2, 24);
    // ambient dark corners
    glow(r, 70, 100, 140, INK, 110);
    glow(r, 730, 100, 140, INK, 110);
    glow(r, 70, 530, 140, INK, 110);
    glow(r, 730, 530, 140, INK, 110);
}

static inline void theme1N(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const bool cleared = s.rs->cleared;
    const bool dropped = s.rs->chestDropped;
    const bool ready = cleared && !dropped;     // vault ready: the ONLY amber state
    const double cx = 400, cy = 300;
    // vault lock rings around the empty tile (2 cold + 1 state ring)
    ellRing(r, cx, cy, 116, 86, FRAME_LO, 155, 2.4, 64);
    ellRing(r, cx, cy, 92, 68, SILVER_LO, 90, 1.2, 56);
    ellRing(r, cx, cy, 70, 52, ready ? GOLD_LO : (cleared ? SILVER_LO : VIOLET_LO), ready ? 110 : 85, 1.4, 48);
    for (int k = 0; k < 6; ++k) {
        double a = k * (ch3::PI / 3.0) + 0.13;
        double x = cx + std::cos(a) * 104, y = cy + std::sin(a) * 78;
        diamond(r, x, y, 3.8, 4.8, (k & 1) ? FRAME : CYAN, 120);
        lineC(r, cx + std::cos(a) * 74, cy + std::sin(a) * 54, x, y, FRAME_LO, 85);
    }
    // four cardinal lock emblems: cold/violet until cleared, amber ONLY when ready
    for (int k = 0; k < 4; ++k) {
        double a = k * ch3::PI * 0.5;
        double x = cx + std::cos(a) * 92, y = cy + std::sin(a) * 68;
        Col ringC = ready ? GOLD : (cleared ? SILVER_LO : VIOLET_LO);
        Col keyC  = ready ? GOLD_HI : (cleared ? FRAME : VIOLET_HI);
        ellRing(r, x, y, 13, 13, ringC, ready ? 170 : 120, 1.6, 20);
        keyhole(r, x, y - 1, 6.0, keyC, ready ? 200 : 120);
    }
    // centre socket: state-dependent glow
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.09);
    if (!cleared) {
        ellRing(r, cx, cy, 36, 28, VIOLET_LO, 150, 2.0, 32);
        ellRing(r, cx, cy, 28, 22, SILVER_LO, 140, 1.2, 28);
        disc(r, cx, cy, 18, Col{10, 12, 24}, 220);
        eyeGlyph(r, cx, cy, 18, 12, VIOLET, VIOLET_HI, 140);
    } else if (!dropped) {
        glow(r, cx, cy, 54, GOLD, (int)(72 + 60 * pulse), 0.8);
        ellRing(r, cx, cy, 36, 28, GOLD_HI, (int)(185 + 55 * pulse), 2.6, 36);
        ellRing(r, cx, cy, 28, 22, WHITE, (int)(140 + 55 * pulse), 1.6, 28);
        disc(r, cx, cy, 16, GOLD, (int)(150 + 55 * pulse));
        diamond(r, cx, cy, 10, 13, GOLD_HI, (int)(205 + 40 * pulse));
        keyhole(r, cx, cy - 1, 9.0, INK, 200);
        for (int k = 0; k < 4; ++k) {
            double a = k * ch3::PI * 0.5 + 0.4 + anim * 0.02;
            double rr = 42 + 5 * std::sin(anim * 0.1 + k);
            star(r, cx + std::cos(a) * rr, cy + std::sin(a) * rr * 0.76, 3.6 + 1.8 * pulse, GOLD_HI, (int)(105 + 90 * pulse));
        }
    } else {
        ellRing(r, cx, cy, 38, 30, SILVER_LO, 150, 1.8, 32);
        disc(r, cx, cy, 22, INK, 150);
    }
    // rays from the vault to the four corners (cold; faint amber only when ready)
    for (int k = 0; k < 4; ++k) {
        double a = ch3::PI * 0.25 + k * ch3::PI * 0.5;
        thickC(r, cx + std::cos(a) * 122, cy + std::sin(a) * 90, cx + std::cos(a) * 250, cy + std::sin(a) * 210,
               (k & 1) ? 1.2 : 1.8, FRAME_LO, 80);
        if (ready) lineC(r, cx + std::cos(a) * 122, cy + std::sin(a) * 90, cx + std::cos(a) * 250, cy + std::sin(a) * 210, AMBER, 38);
    }
    // statue plinth rings (2, faint)
    const double stx[4] = {110, 690, 110, 690};
    const double sty[4] = {190, 190, 400, 400};
    for (int k = 0; k < 2; ++k) ellRing(r, stx[k], sty[k] + 26, 28, 14, FRAME_LO, 85, 1.4, 24);
    // pot rings
    ellRing(r, 210, 322, 24, 12, FRAME_LO, 95, 1.4, 24);
    ellRing(r, 590, 322, 24, 12, FRAME_LO, 95, 1.4, 24);
    // corner shadow wash
    glow(r, 70, 100, 130, INK, 74);
    glow(r, 730, 100, 130, INK, 74);
}

static inline void theme1O(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const bool lit[4] = {s.pot(0), s.pot(1), s.pot(2), s.pot(3)};
    const double bx[4] = {230, 570, 230, 570};
    const double by[4] = {200, 200, 420, 420};
    // dark wash
    quad(r, FX0, FY0, FX1, FY0, FX1, FY1, FX0, FY1, Col{10, 8, 26}, 64);
    // ritual square linking the four braziers: cold steel while unlit; warm amber
    // only when the braziers are actually lit (they are the interactive ritual focus).
    const double x0 = 230, x1 = 570, y0 = 200, y1 = 420;
    for (int edge = 0; edge < 4; ++edge) {
        bool aLit = false, bLit = false;
        double ax, ay, bx2, by2;
        switch (edge) {
            case 0: ax = x0; ay = y0; bx2 = x1; by2 = y0; aLit = lit[0]; bLit = lit[1]; break;
            case 1: ax = x1; ay = y0; bx2 = x1; by2 = y1; aLit = lit[1]; bLit = lit[3]; break;
            case 2: ax = x0; ay = y1; bx2 = x1; by2 = y1; aLit = lit[2]; bLit = lit[3]; break;
            default: ax = x0; ay = y0; bx2 = x0; by2 = y1; aLit = lit[0]; bLit = lit[2]; break;
        }
        int lvl = (aLit ? 1 : 0) + (bLit ? 1 : 0);
        Col c = lvl == 2 ? GOLD : (lvl == 1 ? GOLD_LO : Col{48, 56, 70});
        int a = lvl == 2 ? 185 : (lvl == 1 ? 120 : 95);
        thickC(r, ax, ay, bx2, by2, lvl == 2 ? 3.4 : 2.0, c, a);
        thickC(r, ax, ay, bx2, by2, 1.0, lvl == 2 ? AMBER_HI : (lvl == 1 ? FRAME_LO : FRAME_LO), lvl == 2 ? 140 : 80);
        // rune ticks along the edge
        int n = 6;
        for (int k = 1; k < n; ++k) {
            double t = (double)k / n;
            double x = ax + (bx2 - ax) * t, y = ay + (by2 - ay) * t;
            diamond(r, x, y, 3.4, 4.2, lvl == 2 ? GOLD_HI : (lvl == 1 ? GOLD_LO : FRAME), lvl == 2 ? 170 : 105);
            if (lvl == 2) glow(r, x, y, 9, GOLD, 40);
        }
    }
    // corner brazier rings: cold when unlit, amber when lit (contained bloom)
    for (int k = 0; k < 4; ++k) {
        ellRing(r, bx[k], by[k] + 10, 34, 22, lit[k] ? GOLD : FRAME_LO, lit[k] ? 170 : 100, 1.8, 28);
        ellRing(r, bx[k], by[k] + 10, 24, 15, lit[k] ? AMBER_HI : SILVER_LO, lit[k] ? 135 : 80, 1.0, 24);
        if (lit[k]) {
            double fl = 0.5 + 0.5 * std::sin(anim * 0.18 + k * 1.9);
            glow(r, bx[k], by[k] + 6, 44, GOLD, (int)(34 + 18 * fl), 0.9);
        }
    }
    // inner ritual circle around the central dark mirror (cold; 2 rings)
    ellRing(r, 400, 300, 88, 60, FRAME_LO, 118, 2.0, 48);
    ellRing(r, 400, 300, 46, 30, SILVER_LO, 92, 1.0, 32);
    for (int k = 0; k < 8; ++k) {
        double a = k * ch3::PI * 0.25 + 0.2;
        double x = 400 + std::cos(a) * 84, y = 300 + std::sin(a) * 56;
        diamond(r, x, y, 3.6, 4.4, (k & 1) ? FRAME : CYAN, 115);
    }
    // dark mirror pool under the altar
    ellipseC(r, 400, 260, 72, 44, Col{8, 8, 20}, 180);
    ellRing(r, 400, 260, 72, 44, VIOLET_LO, 130, 1.6, 40);
    for (int k = 0; k < 2; ++k) {
        double ph = std::fmod(anim * 0.008 + k * 0.5, 1.0);
        ellRing(r, 400, 260, 24 + ph * 48, 14 + ph * 28, VIOLET_HI, (int)((1 - ph) * 56), 1.2, 32);
    }
    // (no floor-wide ember field: lit braziers + their pools carry the warmth)
    // statue plinth rings (2, cold)
    ellRing(r, 120, 294, 28, 14, FRAME_LO, 90, 1.4, 24);
    ellRing(r, 680, 294, 28, 14, FRAME_LO, 90, 1.4, 24);
    // dark corners
    glow(r, 70, 100, 140, INK, 110);
    glow(r, 730, 100, 140, INK, 110);
    glow(r, 70, 530, 140, INK, 110);
    glow(r, 730, 530, 140, INK, 110);
}

static inline void theme1P(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const double cx = 400, cy = 326;
    // sunburst floor (cold; kept subordinate to the pedestal/shard focal)
    for (int k = 0; k < 8; ++k) {
        double a = k * (ch3::PI / 4.0) + 0.12;
        double r0 = 42, r1 = (k & 1) ? 98.0 : 120.0;
        Col c = (k & 1) ? SILVER : CYAN;
        thickC(r, cx + std::cos(a) * r0, cy + std::sin(a) * r0 * 0.68, cx + std::cos(a) * r1, cy + std::sin(a) * r1 * 0.68,
               1.6, c, (k & 1) ? 46 : 40);
        lineC(r, cx + std::cos(a) * r0, cy + std::sin(a) * r0 * 0.68, cx + std::cos(a) * r1, cy + std::sin(a) * r1 * 0.68, WHITE, 22);
    }
    ellRing(r, cx, cy, 100, 68, FRAME_LO, 140, 2.2, 56);
    ellRing(r, cx, cy, 74, 50, SILVER_LO, 90, 1.2, 44);
    ellRing(r, cx, cy, 50, 34, CYAN, 95, 1.4, 32);
    for (int k = 0; k < 4; ++k) {
        double a = k * ch3::PI * 0.5 + 0.26;
        diamond(r, cx + std::cos(a) * 93, cy + std::sin(a) * 63, 3.2, 4.0, (k & 1) ? FRAME_HI : CYAN_HI, 95);
    }
    // pedestal plinth: shard pickup sits here, so its landing carries a subtle amber rim
    ellRing(r, 400, 268, 40, 22, FRAME_LO, 125, 1.8, 32);
    ellRing(r, 400, 268, 30, 16, AMBER, 85, 1.2, 26);
    // 5 cold motes orbiting the shard (trimmed so the shard/pedestal stays the focal)
    for (int k = 0; k < 5; ++k) {
        double a = anim * 0.021 + k * (2.0 * ch3::PI / 5.0);
        double rad = 94 + 10 * std::sin(k * 1.7 + anim * 0.025);
        double x = cx + std::cos(a) * rad * 1.18;
        double y = cy + std::sin(a) * rad * 0.72 + 4.0 * std::sin(anim * 0.07 + k * 1.3);
        double tw = 0.55 + 0.45 * std::sin(anim * 0.09 + k * 2.1);
        glow(r, x, y, 9.0 + 2.0 * tw, CYAN, (int)(32 + 24 * tw));
        disc(r, x, y, 1.8 + 0.5 * tw, CYAN_HI, 205);
        disc(r, x - 0.5, y - 0.5, 0.8, WHITE, 235);
        if (k % 3 == 0) star(r, x, y, 3.2 + 1.6 * tw, WHITE, (int)(64 + 60 * tw));
    }
    // cool floor glints (3, trimmed)
    for (int k = 0; k < 3; ++k) {
        double hx = phash01((unsigned)(k * 37 + 5)), hy = phash01((unsigned)(k * 61 + 9));
        double x = 90 + hx * 620, y = 120 + hy * 400;
        if (std::fabs(x - 400) < 140 && std::fabs(y - 326) < 104) continue;
        double tw = 0.5 + 0.5 * std::sin(anim * 0.035 + k * 1.4);
        if (tw > 0.55) star(r, x, y, 2.2 + 1.4 * tw, CYAN_HI, (int)(26 + 46 * tw));
    }
    // suspended displays (overhead): faint floor light pools only
    glow(r, 150, 330, 32, Col{160, 196, 214}, 20, 0.62);
    glow(r, 650, 330, 32, Col{160, 196, 214}, 20, 0.62);
    // corner blocks' plinths (2)
    const double qx[4] = {223, 577, 223, 577};
    const double qy[4] = {168, 168, 464, 464};
    for (int k = 0; k < 2; ++k) ellRing(r, qx[k], qy[k], 28, 20, SILVER_LO, 70, 1.2, 24);
}

static inline void theme2A(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const double cx = 400, cy = 300;
    // landing medallion (cold pewter/steel sigil; 2 rings + 6 spokes)
    ellRing(r, cx, cy, 120, 88, FRAME_LO, 155, 2.4, 56);
    ellRing(r, cx, cy, 88, 64, SILVER_LO, 88, 1.2, 48);
    for (int k = 0; k < 8; ++k) {
        double a = k * ch3::PI * 0.25 + ch3::PI * 0.125;
        double r1 = (k & 1) ? 82.0 : 108.0;
        thickC(r, cx + std::cos(a) * 40, cy + std::sin(a) * 30, cx + std::cos(a) * r1, cy + std::sin(a) * r1 * 0.74,
               (k & 1) ? 1.8 : 2.4, (k & 1) ? SILVER : FRAME, 112);
        diamond(r, cx + std::cos(a) * 96, cy + std::sin(a) * 71, 3.8, 4.8, (k & 1) ? FRAME_HI : CYAN_HI, 130);
    }
    for (int k = 0; k < 2; ++k) {
        double a0 = anim * 0.009 + k * ch3::PI;
        ellArc(r, cx, cy, 126, 93, a0, a0 + 0.7, CYAN_HI, 82, 1.4, 16);
    }
    // runner from east door to centre
    fillR(r, 470, 286, 262, 26, Col{18, 24, 36}, 120);
    fillR(r, 470, 286, 262, 1, FRAME_LO, 115);
    fillR(r, 470, 311, 262, 1, FRAME_LO, 115);
    for (double x = 500; x < 730; x += 64) diamond(r, x, 299, 3.8, 4.6, FRAME_HI, 105);
    // north approach to the mirror
    fillR(r, 386, 168, 28, 92, Col{17, 23, 35}, 95);
    fillR(r, 386, 168, 1, 92, FRAME_LO, 100);
    fillR(r, 413, 168, 1, 92, FRAME_LO, 100);
    ellRing(r, 400, 146, 36, 18, CYAN, 92, 1.4, 28);
    // pot rings
    const double px[4] = {430, 510, 430, 510};
    const double py[4] = {350, 350, 440, 440};
    for (int k = 0; k < 4; ++k) ellRing(r, px[k], py[k] + 10, 23, 11, FRAME_LO, 92, 1.4, 24);
    // statue plinths (2)
    const double stx[4] = {230, 570, 230, 570};
    const double sty[4] = {198, 198, 452, 452};
    for (int k = 0; k < 4; ++k) ellRing(r, stx[k], sty[k] + 24, 28, 14, FRAME_LO, 88, 1.4, 24);
    // stairs at top-right: balcony arc
    ellArc(r, 660, 190, 58, 42, ch3::PI * 0.9, ch3::PI * 1.7, FRAME_LO, 125, 2.0, 24);
    ellArc(r, 660, 190, 46, 32, ch3::PI * 0.9, ch3::PI * 1.7, CYAN, 82, 1.2, 20);
    // corner fan inlays (1 arc each, quiet)
    for (int c = 0; c < 4; ++c) {
        double x = (c & 1) ? 716 : 84, y = (c & 2) ? 520 : 110;
        double dx = (c & 1) ? -1 : 1, dy = (c & 2) ? -1 : 1;
        ellArc(r, x, y, 30, 30, std::atan2(dy, dx) - 0.8, std::atan2(dy, dx) + 0.8, FRAME_LO, 80, 1.4, 12);
    }
}

static inline void theme2B(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const double cx = 400, cy = 300;
    // sentinel floor: watch-ring around the central pedestal (neutral pewter/cyan;
    // every candidate plate stays identical — no pre-highlight, no warm accent)
    ellRing(r, cx, cy, 170, 108, FRAME_LO, 150, 2.4, 64);
    ellRing(r, cx, cy, 104, 66, SILVER_LO, 86, 1.2, 52);
    ellRing(r, cx, cy, 188, 120, CYAN_LO, 62, 1.2, 68);
    // radial channels toward the four mirror-glyph plates (identical for all four)
    const double plx[4] = {400, 240, 560, 400};
    const double ply[4] = {430, 300, 300, 175};
    for (int k = 0; k < 4; ++k) {
        double dx = plx[k] - cx, dy = ply[k] - cy;
        double len = std::sqrt(dx * dx + dy * dy);
        double ux = dx / len, uy = dy / len;
        double x0 = cx + ux * 68, y0 = cy + uy * 46;
        double x1 = plx[k] - ux * 28, y1 = ply[k] - uy * 28;
        thickC(r, x0, y0, x1, y1, 7.0, FRAME_LO, 38);
        thickC(r, x0, y0, x1, y1, 1.2, FRAME, 72);
        thickC(r, x0, y0, x1, y1, 0.8, CYAN_LO, 56);
        // (no chevrons here: the four glyph plates are the only arrow/socket shapes)
    }
    // watch arcs only; no decorative eyes or extra sockets (keeps 4 candidates unique)
    for (int k = 0; k < 4; ++k) {
        double a = ch3::PI * 0.25 + k * ch3::PI * 0.5;
        double x = cx + std::cos(a) * 146, y = cy + std::sin(a) * 94;
        diamond(r, x, y, 3.0, 3.6, FRAME_LO, 82);
        diamond(r, x, y, 1.4, 1.8, SILVER_LO, 78);
    }
    // rotating watch arcs (2)
    for (int k = 0; k < 2; ++k) {
        double a0 = anim * 0.01 + k * ch3::PI;
        ellArc(r, cx, cy, 178, 114, a0, a0 + 0.65, CYAN, 92, 1.6, 18);
    }
    // statue plinths
    ellRing(r, 110, 250, 28, 14, FRAME_LO, 95, 1.4, 24);
    ellRing(r, 690, 250, 28, 14, FRAME_LO, 95, 1.4, 24);
    // corner fans (1 arc each)
    for (int c = 0; c < 4; ++c) {
        double x = (c & 1) ? 716 : 84, y = (c & 2) ? 520 : 110;
        double dx = (c & 1) ? -1 : 1, dy = (c & 2) ? -1 : 1;
        ellArc(r, x, y, 30, 30, std::atan2(dy, dx) - 0.8, std::atan2(dy, dx) + 0.8, FRAME_LO, 80, 1.4, 12);
    }
}

static inline void theme2C(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    // dais ring around (400,315) — cold neutral (2 rings, 2 arcs)
    ellRing(r, 400, 315, 86, 60, FRAME_LO, 150, 2.0, 48);
    ellRing(r, 400, 315, 76, 53, SILVER_LO, 88, 1.0, 44);
    for (int k = 0; k < 2; ++k) {
        double a0 = anim * 0.011 + k * ch3::PI;
        ellArc(r, 400, 315, 90, 63, a0, a0 + 0.8, CYAN, 90, 1.4, 16);
    }
    for (int k = 0; k < 8; ++k) {
        double a = k * ch3::PI * 0.25 + s.anim * 0.003;
        lineC(r, 400 + std::cos(a) * 84, 315 + std::sin(a) * 58, 400 + std::cos(a) * 94, 315 + std::sin(a) * 65,
              (k & 1) ? FRAME : SILVER_LO, 100);
    }
    // runners from the west and east doors (cold; all four glyph plates stay neutral)
    for (int side = 0; side < 2; ++side) {
        int x0 = side ? 480 : 64, w = side ? 254 : 300;
        fillR(r, x0, 287, w, 24, Col{17, 23, 35}, 110);
        fillR(r, x0, 287, w, 1, FRAME_LO, 110);
        fillR(r, x0, 310, w, 1, FRAME_LO, 110);
        for (double x = x0 + 26; x < x0 + w - 12; x += 56) diamond(r, x, 299, 3.6, 4.4, FRAME_HI, 100);
    }
    // stair threshold
    ellArc(r, 360, 548, 74, 36, ch3::PI * 1.1, ch3::PI * 1.9, FRAME_LO, 115, 1.8, 26);
    ellArc(r, 360, 548, 60, 28, ch3::PI * 1.1, ch3::PI * 1.9, CYAN, 82, 1.2, 22);
    // statue plinths
    ellRing(r, 100, 250, 28, 14, FRAME_LO, 92, 1.4, 24);
    ellRing(r, 700, 250, 28, 14, FRAME_LO, 92, 1.4, 24);
    // corner blocks plinths
    const double qx[2] = {140, 660};
    for (int k = 0; k < 2; ++k) ellRing(r, qx[k], 154, 28, 18, SILVER_LO, 72, 1.2, 24);
    // corner fans (1 arc each)
    for (int c = 0; c < 4; ++c) {
        double x = (c & 1) ? 716 : 84, y = (c & 2) ? 520 : 110;
        double dx = (c & 1) ? -1 : 1, dy = (c & 2) ? -1 : 1;
        ellArc(r, x, y, 30, 30, std::atan2(dy, dx) - 0.8, std::atan2(dy, dx) + 0.8, FRAME_LO, 80, 1.4, 12);
    }
}

static inline void theme2D(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    // crimson wash & processional runner (E door -> centre -> N door) — danger room:
    // controlled crimson, no warm gold
    quad(r, FX0, FY0, FX1, FY0, FX1, FY1, FX0, FY1, Col{56, 14, 22}, 30);
    fillR(r, 388, 92, 24, 210, Col{58, 16, 24}, 155);
    fillR(r, 388, 92, 2, 210, CRIMSON_LO, 160);
    fillR(r, 410, 92, 2, 210, CRIMSON_LO, 160);
    fillR(r, 420, 288, 316, 24, Col{58, 16, 24}, 155);
    fillR(r, 420, 288, 316, 2, CRIMSON_LO, 160);
    fillR(r, 420, 310, 316, 2, CRIMSON_LO, 160);
    for (double x = 452; x < 730; x += 58) diamond(r, x, 300, 4.0, 4.8, CRIMSON_HI, 125);
    for (double y = 116; y < 290; y += 52) diamond(r, 400, y, 4.0, 4.8, CRIMSON_HI, 125);
    // crimson watch pool at the centre (400,310) — 2 rings + cracks + 2 pulses
    ellRing(r, 400, 310, 92, 64, CRIMSON_LO, 170, 2.4, 48);
    ellRing(r, 400, 310, 80, 55, CRIMSON, 118, 1.2, 44);
    for (int k = 0; k < 6; ++k) {
        double a = k * (ch3::PI / 3.0) + 0.3;
        crackLine(r, 400 + std::cos(a) * 40, 310 + std::sin(a) * 28, a, 46 + 34 * phash01((unsigned)(k * 31 + 7)), k + 13,
                  CRIMSON_HI, 80, 1.0, 4);
    }
    for (int k = 0; k < 2; ++k) {
        double ph = std::fmod(anim * 0.01 + k * 0.5, 1.0);
        ellRing(r, 400, 310, 30 + ph * 62, 21 + ph * 42, CRIMSON_HI, (int)((1 - ph) * 64), 1.2, 36);
    }
    // knight echo rings are drawn by the spectral knights themselves
    // pot rings
    ellRing(r, 170, 464, 24, 12, CRIMSON_LO, 105, 1.4, 24);
    ellRing(r, 630, 464, 24, 12, CRIMSON_LO, 105, 1.4, 24);
    // thorny crimson watch filigree along the sides (2 per side, contained)
    for (int side = 0; side < 2; ++side) {
        double mx = side ? 714 : 86;
        for (int k = 0; k < 2; ++k) {
            ellArc(r, mx, 190 + k * 170, 30, 28, side ? ch3::PI * 0.5 : -ch3::PI * 0.5, side ? ch3::PI * 1.5 : ch3::PI * 0.5, CRIMSON_LO, 100, 1.4, 16);
        }
    }
    // urn shadows (pots at 170/630,452 are drawn in the prop pass)
    glow(r, 70, 100, 140, INK, 74);
    glow(r, 730, 100, 140, INK, 74);
}

static inline void theme2E(Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    // grand processional runner S door -> N door (cold pewter; no gold)
    fillR(r, 378, 90, 44, 446, Col{19, 24, 37}, 135);
    fillR(r, 378, 90, 2, 446, FRAME_LO, 125);
    fillR(r, 420, 90, 2, 446, FRAME_LO, 125);
    for (double y = 116; y < 500; y += 58) {
        diamond(r, 400, y, 5.2, 6.6, FRAME_HI, 118);
        lineC(r, 387, y, 396, y, FRAME_LO, 85);
        lineC(r, 404, y, 413, y, FRAME_LO, 85);
    }
    // grand rings (3, cold) + 8-point star (8 -> 8 spokes but cold, fewer diamonds)
    const double cx = 400, cy = 340;
    ellRing(r, cx, cy, 156, 108, FRAME_LO, 158, 2.6, 64);
    ellRing(r, cx, cy, 124, 86, SILVER_LO, 92, 1.2, 56);
    ellRing(r, cx, cy, 100, 70, CYAN_LO, 62, 1.4, 48);
    for (int k = 0; k < 8; ++k) {
        double a = k * ch3::PI * 0.25 + ch3::PI * 0.125;
        double r1 = (k & 1) ? 96.0 : 138.0;
        thickC(r, cx + std::cos(a) * 44, cy + std::sin(a) * 32, cx + std::cos(a) * r1, cy + std::sin(a) * r1 * 0.72,
               (k & 1) ? 1.8 : 2.4, (k & 1) ? SILVER : FRAME, 115);
        diamond(r, cx + std::cos(a) * 126, cy + std::sin(a) * 90, 4.0, 5.0, (k & 1) ? FRAME_HI : CYAN_HI, 130);
    }
    for (int k = 0; k < 2; ++k) {
        double a0 = anim * 0.008 + k * ch3::PI;
        ellArc(r, cx, cy, 162, 112, a0, a0 + 0.55, CYAN_HI, 90, 1.6, 16);
    }
    // crimson pools near the two red sentinels (hazard/immune = controlled crimson)
    for (int k = 0; k < 2; ++k) {
        double ex = k ? 480 : 320, ey = 260;
        ellRing(r, ex, ey, 36, 22, CRIMSON, 135, 2.0, 28);
        ellRing(r, ex, ey, 26, 16, CRIMSON_LO, 125, 1.2, 24);
        glow(r, ex, ey, 34, CRIMSON, 28, 0.8);
    }
    // knight echo rings are drawn by the spectral knights themselves
    const double kx[4] = {120, 680, 120, 680};
    const double ky[4] = {160, 160, 390, 390};
    for (int k = 0; k < 4; ++k) ellRing(r, kx[k], ky[k] + 28, 30, 15, FRAME_LO, 100, 1.6, 26);
    // pot rings
    const double px[6] = {160, 240, 560, 640, 160, 640};
    const double py[6] = {486, 486, 486, 486, 420, 420};
    for (int k = 0; k < 6; ++k) ellRing(r, px[k], py[k] + 10, 22, 11, FRAME_LO, 88, 1.4, 22);
    // mirror light shafts from the north
    for (int k = 0; k < 3; ++k) fillR(r, 360 + k * 30, 96, 2, 170 - k * 14, CYAN_HI, 10);
    quad(r, 340, 96, 460, 96, 500, 300, 300, 300, CYAN, 6);
    // corner fans (1 arc each)
    for (int c = 0; c < 4; ++c) {
        double x = (c & 1) ? 716 : 84, y = (c & 2) ? 520 : 110;
        double dx = (c & 1) ? -1 : 1, dy = (c & 2) ? -1 : 1;
        ellArc(r, x, y, 30, 30, std::atan2(dy, dx) - 0.8, std::atan2(dy, dx) + 0.8, FRAME_LO, 80, 1.4, 12);
    }
}

static inline void theme2F(Scene& s) {
    SDL_Renderer* r = s.r;
    const double cx = 400, cy = 340;
    // Mirror Bryssa's arena bed: cold violet/pewter mirror sigil (no gold)
    ellRing(r, cx, cy, 172, 120, FRAME_LO, 160, 2.6, 64);
    ellRing(r, cx, cy, 132, 92, VIOLET_LO, 92, 1.2, 56);
    for (int k = 0; k < 8; ++k) {
        double a = k * ch3::PI * 0.25 + ch3::PI * 0.125;
        thickC(r, cx + std::cos(a) * 44, cy + std::sin(a) * 32, cx + std::cos(a) * 150, cy + std::sin(a) * 108,
               (k & 1) ? 1.8 : 2.4, (k & 1) ? VIOLET_HI : FRAME, 112);
        diamond(r, cx + std::cos(a) * 140, cy + std::sin(a) * 100, 4.2, 5.2, (k & 1) ? VIOLET_HI : CYAN_HI, 128);
    }
    fillR(r, 382, 90, 36, 450, Col{19, 20, 34}, 120);
    fillR(r, 382, 90, 2, 450, VIOLET_LO, 120);
    fillR(r, 416, 90, 2, 450, VIOLET_LO, 120);
}

static inline void drawFloorTheme(Scene& s) {
    switch (s.roomId) {
        case ch3::R_1A: theme1A(s); break;
        case ch3::R_1B: theme1B(s); break;
        case ch3::R_1C: theme1C(s); break;
        case ch3::R_1D: theme1D(s); break;
        case ch3::R_1E: theme1E(s); break;
        case ch3::R_1F: theme1F(s); break;
        case ch3::R_1G: theme1G(s); break;
        case ch3::R_1H: theme1H(s); break;
        case ch3::R_1J: theme1J(s); break;
        case ch3::R_1K: theme1K(s); break;
        case ch3::R_1L: theme1L(s); break;
        case ch3::R_1M: theme1M(s); break;
        case ch3::R_1N: theme1N(s); break;
        case ch3::R_1O: theme1O(s); break;
        case ch3::R_1P: theme1P(s); break;
        case ch3::R_2A: theme2A(s); break;
        case ch3::R_2B: theme2B(s); break;
        case ch3::R_2C: theme2C(s); break;
        case ch3::R_2D: theme2D(s); break;
        case ch3::R_2E: theme2E(s); break;
        case ch3::R_2F: theme2F(s); break;
        default: break;
    }
}

// Glossy floor reflections under doors, chandeliers, portals & focal light — kept
// sparse and low-alpha so the dark glass stays quiet.
static inline void drawGlossReflections(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const bool dark = s.darkLevel > 0;
    // chandeliers (cold, faint)
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        if (p.type == ch3::PROP_CHANDELIER) {
            floorReflect(r, p.x, p.y + 14, 30, 11, Col{176, 204, 224}, dark ? 14 : 24, 18);
        }
    }
    // open doors spill light / reflections onto the floor
    for (size_t i = 0; i < s.rd().doors.size(); ++i) {
        const ch3::Ch3DoorDef& d = s.rd().doors[i];
        int st = doorStateFor(s, d);
        double bx = d.pos, by = 0;
        if (d.side == ch3::SIDE_N) { bx = d.pos; by = 108; }
        else if (d.side == ch3::SIDE_S) { bx = d.pos; by = 516; }
        else if (d.side == ch3::SIDE_W) { bx = 82; by = d.pos; }
        else { bx = 718; by = d.pos; }
        Col cc = CYAN; int aa = 42;
        if (st == 1) { cc = AMBER_LO; aa = 16; }          // key-locked: faint amber hint
        else if (st == 2) { cc = AMBER_LO; aa = 20; }
        else if (st == 3) { cc = SILVER; aa = 20; }       // sealed: cold, dim
        else if (st == 4) { cc = VIOLET_HI; aa = 34; }    // one-way mirror: violet
        else if (st == 5) { cc = (s.roomId == ch3::R_1J || s.roomId == ch3::R_2F) ? CRIMSON : VIOLET_HI; aa = 34; }
        floorReflect(r, bx, by, st == 0 ? 34 : 24, 13, cc, aa, st == 0 ? 26 : 14);
    }
    // altars / pedestals / shrines: faint pooled glow at their base
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        if (p.type == ch3::PROP_ALTAR) floorReflect(r, p.x, p.y + p.h * 0.5 + 12, 34, 11, roomAccent(s.roomId), 22, 14);
        if (p.type == ch3::PROP_PEDESTAL) floorReflect(r, p.x, p.y + 44, 30, 11, CYAN, 32, 16);
    }
    // 1E prism crystals: restrained cool caustic pools under the monoliths
    if (s.roomId == ch3::R_1E) {
        for (size_t i = 0; i < s.rd().solids.size(); ++i) {
            const ch3::Ch3Rect& b = s.rd().solids[i];
            floorReflect(r, b.cx(), b.y + b.h + 12, 28, 9, (i & 1) ? VIOLET_HI : CYAN_HI, 22, 14);
        }
    }
    // 1P treasury: cool pool under the shard
    if (s.roomId == ch3::R_1P) floorReflect(r, 400, 350, 52, 18, CYAN, 22, 20);
    // 1F first echo: cyan pool under altar
    if (s.roomId == ch3::R_1F) floorReflect(r, 400, 214, 46, 16, CYAN, 28, 20);
    (void)anim;
}


// Flush floor mirror pools for freestanding PROP_MIRROR_PANEL (1A 150/650,250;
// 1L 150/650,430 and 400,210). Walkable: inlaid pewter border, reflective
// black glass, slow sheen, ripples when the player walks over / near.
static inline void drawFloorMirrorPool(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double cx = p.x, cy = p.y;
    double rx = std::max(30.0, p.w * 0.56), ry = std::max(24.0, p.h * 0.34);
    int vidx = (int)(&p - &s.rd().props[0]);
    // soft floor glow (cool, not an interactable)
    glow(r, cx, cy, rx * 1.25, CYAN, 30, ry / rx);
    // outer pewter inlaid border (flush, beveled)
    ellRingC(r, cx, cy, rx + 4, ry + 4, ROSE_LO, 230, 2.6, 48);
    ellRingC(r, cx, cy, rx + 2.5, ry + 2.5, ROSE, 215, 1.4, 48);
    ellRingC(r, cx, cy, rx + 7, ry + 7, ROSE_LO, 110, 1.2, 48);
    ellRingC(r, cx - 2, cy - 2, rx + 4, ry + 4, KEYLIGHT, 55, 1.0, 44);
    // glass surface: perspective gradient (bright back -> deep front); brighter in dark rooms
    const bool darkRoom = (s.darkLevel > 0);
    for (int yy = -(int)ry; yy <= (int)ry; ++yy) {
        double t = (double)(yy + ry) / (2.0 * ry);
        double hw = rx * std::sqrt(std::max(0.0, 1.0 - std::pow((double)yy / ry, 2.0)));
        if (hw < 1.0) continue;
        Col c = darkRoom ? mixCol(Col{112, 170, 196}, Col{28, 62, 92}, t) : mixCol(Col{84, 140, 166}, Col{18, 40, 62}, t);
        fillR(r, (int)(cx - hw), (int)(cy + yy), (int)(hw * 2), 1, c, 246);
    }
    // reflected ceiling: cold arches + chandelier halo + cool glints inside the glass
    {
        ellArc(r, cx, cy + ry * 0.12, rx * 0.56, ry * 0.68, ch3::PI * 1.04, ch3::PI * 1.96, ROSE_LO, 165, 1.8, 16);
        ellArc(r, cx, cy + ry * 0.12, rx * 0.42, ry * 0.52, ch3::PI * 1.10, ch3::PI * 1.90, ROSE, 135, 1.2, 14);
        fillR(r, (int)(cx - rx * 0.36), (int)(cy - ry * 0.34), 2, (int)(ry * 0.55), CYAN_HI, 80);
        fillR(r, (int)(cx + rx * 0.28), (int)(cy - ry * 0.30), 2, (int)(ry * 0.46), ROSE_HI, 70);
        double cph = 0.5 + 0.5 * std::sin(anim * 0.05 + vidx);
        for (int k = -1; k <= 1; ++k) {
            double gx = cx + k * rx * 0.36, gy = cy - ry * 0.32;
            glow(r, gx, gy, 8 + 2 * cph, CYAN_HI, (int)((70 + 40 * cph) * (darkRoom ? 1.2 : 1.0)));
            fillR(r, (int)gx - 1, (int)gy - 2, 2, 4, WHITE, 195);
        }
    }
    // reflected ceiling lights / depth inside the pool (cold)
    for (int k = 0; k < 4; ++k) {
        double ph = std::fmod(anim * 0.006 + k * 0.25 + vidx * 0.13, 1.0);
        double bx = cx - rx * 0.72 + ph * rx * 1.44;
        double by = cy - ry * 0.45 + std::sin(k * 1.9 + vidx) * ry * 0.25;
        quad(r, bx - 4, by, bx + 4, by, bx + 1, by + ry * 0.55, bx - 7, by + ry * 0.55, FRAME_HI, 22);
    }
    for (int k = 0; k < 3; ++k) {
        double gx = cx + (k - 1) * rx * 0.42, gy = cy - ry * 0.25 + (k & 1) * ry * 0.2;
        glow(r, gx, gy, 9, CYAN, 32);
        fillR(r, (int)gx - 1, (int)gy - 2, 3, 4, CYAN_HI, 150);
    }
    // specular sweep + ripple arcs
    ellArc(r, cx, cy, rx * 0.82, ry * 0.78, 0.25, 1.55, WHITE, 175, 2.0, 16);
    ellArc(r, cx, cy, rx * 0.62, ry * 0.58, ch3::PI + 0.3, ch3::PI + 1.25, CYAN_HI, 140, 1.5, 14);
    fillR(r, (int)(cx - rx * 0.5), (int)(cy - ry * 0.5), 3, (int)(ry * 0.42), WHITE, 170);
    // ripples when the player walks over / near the pool
    {
        double dx = s.px() - cx, dy = s.py() - cy;
        double d2 = dx * dx + dy * dy;
        double reach = (rx + 34.0) * (rx + 34.0);
        if (d2 < reach) {
            double k = 1.0 - std::sqrt(d2) / (rx + 34.0);
            double walk = 0.6 + 0.4 * std::sin(s.v->walkPhase);
            for (int j = 0; j < 3; ++j) {
                double ph = std::fmod(anim * 0.022 + j * 0.333, 1.0);
                double rr = 8 + ph * (rx * 0.92);
                int aa = (int)(110 * (1.0 - ph) * k * walk);
                if (aa > 2) ellRingC(r, cx, cy, rr, rr * (ry / rx), CYAN_HI, aa, 1.4, 30);
            }
            glow(r, cx, cy, rx * 0.9, CYAN_HI, (int)(36 * k));
        } else {
            // idle breathing shimmer
            double br = 0.5 + 0.5 * std::sin(anim * 0.05 + vidx);
            ellArc(r, cx, cy, rx * 0.9, ry * 0.88, 0.2, 0.9 + 0.4 * br, CYAN_HI, 55, 1.2, 12);
        }
    }
    // rim highlight top-left and warm bounce bottom-right (flush, no shadow)
    ellArc(r, cx, cy, rx + 4, ry + 4, ch3::PI * 1.05, ch3::PI * 1.85, KEYLIGHT, 150, 2.0, 18);
    ellArc(r, cx, cy, rx + 4, ry + 4, 0.15, 0.9, RIMWARM, 130, 2.0, 14);
    star(r, cx - rx * 0.62 + 4.0 * std::sin(anim * 0.04), cy - ry * 0.5, 4.6 + 1.6 * std::sin(anim * 0.07 + vidx), WHITE, 150);
    // floor-level "walkable" cue (cool, never amber): small chevrons at the edge;
    // they brighten + ripple when the player is near / standing on the pool.
    {
        double dxp = s.px() - cx, dyp = s.py() - cy;
        bool nearP = (dxp * dxp + dyp * dyp) < (rx + 58.0) * (rx + 58.0);
        double wv = 0.5 + 0.5 * std::sin(s.anim * 0.08 + vidx);
        int ca = nearP ? (int)(150 + 70 * wv) : 82;
        for (int k = 0; k < 3; ++k) {
            chevron(r, cx - 20 + k * 20, cy + ry + 13 + (nearP ? 2 : 0), 6.6, ch3::PI * 0.5, nearP ? CYAN_HI : SILVER, ca - (k == 1 ? 0 : 25), 1.8);
        }
        if (nearP) {
            ellRingC(r, cx, cy + 2, rx * 0.55, ry * 0.55, CYAN_HI, (int)(55 + 45 * wv), 1.4, 28);
            ellRingC(r, cx, cy + 2, rx * 0.8, ry * 0.8, SILVER_HI, (int)(40 + 34 * wv), 1.2, 30);
        }
    }
}

// Wall mirror pane recessed into the north wall face (y 56..94) — elevation, NOT floor.
// Cold pewter/ice frame + still black glass; no rose-gold, no candles (mirrors are
// non-interactive architecture; the only warm pixel is nothing at all here).
static inline void drawWallMirrorPane(const Scene& s, double cx, double w, int variant) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double x0 = cx - w * 0.5, x1 = cx + w * 0.5;
    double top = 60.0, bot = 96.0;
    // cast shadow of the frame onto wall / floor line
    fillR(r, (int)x0 + 3, (int)top + 3, (int)w, (int)(bot - top), INK, 110);
    // cold pewter arched frame
    vgrad(r, (int)x0, (int)top, (int)w, (int)(bot - top), Col{46, 58, 76}, 255, Col{18, 24, 36}, 255);
    fillR(r, (int)x0, (int)top, (int)w, 2, FRAME, 235);
    fillR(r, (int)x0 + 2, (int)top + 2, (int)w - 4, 1, FRAME_HI, 150);
    fillR(r, (int)x0, (int)bot - 2, (int)w, 2, FRAME_LO, 235);
    fillR(r, (int)x0, (int)top, 3, (int)(bot - top), FRAME, 220);
    fillR(r, (int)x0 + 1, (int)top, 1, (int)(bot - top), FRAME_HI, 130);
    fillR(r, (int)x1 - 3, (int)top, 3, (int)(bot - top), FRAME_LO, 230);
    fillR(r, (int)x1 - 1, (int)top, 1, (int)(bot - top), SHADOW_C, 180);
    // silver inner bezel
    fillR(r, (int)x0 + 5, (int)top + 5, (int)w - 10, 1, SILVER_LO, 170);
    fillR(r, (int)x0 + 5, (int)bot - 7, (int)w - 10, 1, SILVER_LO, 160);
    fillR(r, (int)x0 + 5, (int)top + 5, 1, (int)(bot - top - 12), SILVER_LO, 140);
    fillR(r, (int)x1 - 6, (int)top + 5, 1, (int)(bot - top - 12), SILVER_LO, 140);
    // glass (in perspective: lighter top reflecting ceiling light, deep bottom)
    double gx0 = x0 + 7, gx1 = x1 - 7, gy0 = top + 7, gy1 = bot - 9;
    double gw = gx1 - gx0, gh = gy1 - gy0;
    if (gw > 4 && gh > 4) {
        vgrad(r, (int)gx0, (int)gy0, (int)gw, (int)gh, Col{88, 130, 158}, 255, Col{16, 32, 52}, 255);
        quad(r, gx0 + 1, gy0 + gh * 0.52, gx0 + gw * 0.5, gy0 + 1, gx0 + gw * 0.78, gy0 + 1, gx0 + gw * 0.22, gy1 - 1, WHITE, 62);
        quad(r, gx0 + gw * 0.6, gy1 - 1, gx0 + gw * 0.86, gy0 + 3, gx1 - 2, gy0 + 3, gx0 + gw * 0.8, gy1 - 1, CYAN_HI, 34);
        quad(r, gx0 + 1, gy0 + gh * 0.66, gx0 + gw * 0.26, gy0 + 2, gx0 + gw * 0.36, gy0 + 2, gx0 + gw * 0.1, gy1 - 1, CYAN_HI, 34);
        // moving shimmer
        for (int k = 0; k < 2; ++k) {
            double ph = std::fmod(anim * 0.007 + k * 0.5 + variant * 0.13, 1.0);
            double bx = gx0 + ph * (gw + 22) - 11;
            int a = (int)(24 + 18 * std::sin(anim * 0.04 + k * 1.7));
            if (a > 0) quad(r, bx, gy0 + 1, bx + 7, gy0 + 1, bx - 2, gy1 - 1, bx - 9, gy1 - 1, WHITE, a);
        }
        // reflected cold ceiling glints (no candle glints)
        for (int k = 0; k < 2; ++k) {
            double gxx = gx0 + gw * (0.28 + 0.42 * k), gyy = gy0 + gh * (0.32 + 0.16 * (k & 1));
            double tw = 0.5 + 0.5 * std::sin(anim * 0.05 + k * 2.0 + variant);
            glow(r, gxx, gyy, 7, CYAN, (int)(28 + 26 * tw));
            fillR(r, (int)gxx - 1, (int)gyy - 2, 2, 4, CYAN_HI, (int)(120 + 50 * tw));
        }
        // ripple arcs near the base
        for (int k = 0; k < 2; ++k) {
            double yy = gy1 - 4 - k * 5;
            ellArc(r, gx0 + gw * 0.5, yy, gw * (0.32 - k * 0.06), 3.4, 0.0, ch3::PI, CYAN_HI, 70 - k * 20, 1.0, 14);
        }
        fillR(r, (int)gx0 + 2, (int)gy0 + 2, 2, (int)(gh * 0.42), WHITE, 155);
        fillR(r, (int)gx0, (int)gy0, (int)gw, 1, KEYLIGHT, 140);
        fillR(r, (int)gx0, (int)gy0, 1, (int)gh, KEYLIGHT, 120);
    }
    // crest + scroll ornaments (cold pewter + ice; no gold)
    diamond(r, cx, top - 5, 7.0, 8.0, FRAME_LO, 255);
    diamond(r, cx, top - 5, 4.6, 5.6, FRAME, 245);
    diamond(r, cx, top - 5, 2.4, 3.0, CYAN_HI, 240);
    glow(r, cx, top - 5, 12, CYAN, 40);
    for (int side = 0; side < 2; ++side) {
        double sx = side ? x1 - 5 : x0 + 5;
        ellArc(r, sx, top + 2, 6, 5, 0, ch3::PI, FRAME, 205, 1.6, 10);
    }
    // small cold crystal finials at the frame base (no side candles)
    for (int side = 0; side < 2; ++side) {
        double sx = side ? x1 + 3 : x0 - 3;
        fillR(r, (int)sx - 2, (int)bot - 13, 4, 7, Col{34, 48, 64}, 250);
        fillR(r, (int)sx - 2, (int)bot - 13, 4, 1, FRAME, 210);
        diamond(r, sx, bot - 17, 2.6, 3.8, CYAN_HI, 220);
        glow(r, sx, bot - 17, 9, CYAN, 32);
    }
    // cool light spill on the wall base / floor edge
    glow(r, cx, bot + 4, w * 0.6, CYAN, 22, 0.4);
}

// Wall-attached pilaster on the north wall line (1H PROP_PILLAR at 150/650,112).
static inline void drawWallPilaster(const Scene& s, double cx) {
    SDL_Renderer* r = s.r;
    (void)s.anim;
    double x0 = cx - 16;
    // shadow on wall
    fillR(r, (int)x0 + 4, 58, 32, 38, INK, 110);
    // shaft on wall face (y 56..94)
    vgrad(r, (int)x0, 56, 32, 40, Col{48, 60, 78}, 255, Col{18, 24, 36}, 255);
    // fluting
    for (int k = 0; k < 3; ++k) {
        int fx = (int)x0 + 7 + k * 8;
        fillR(r, fx, 62, 4, 28, Col{8, 12, 20}, 185);
        fillR(r, fx, 62, 1, 28, KEYLIGHT, 80);
        fillR(r, fx + 3, 62, 1, 28, RIMWARM, 86);
    }
    fillR(r, (int)x0, 56, 32, 2, FRAME, 235);
    fillR(r, (int)x0 + 1, 58, 30, 1, FRAME_HI, 140);
    fillR(r, (int)x0, 64, 32, 3, FRAME_LO, 230);
    fillR(r, (int)x0, 64, 32, 1, FRAME, 180);
    fillR(r, (int)x0, 90, 32, 3, FRAME_LO, 235);
    fillR(r, (int)x0, 90, 32, 1, FRAME_HI, 120);
    // projecting base at floor line
    vgrad(r, (int)x0 - 3, 92, 38, 10, Col{48, 50, 62}, 255, Col{16, 18, 28}, 255);
    fillR(r, (int)x0 - 3, 92, 38, 1, KEYLIGHT, 120);
    fillR(r, (int)x0 - 3, 94, 38, 1, FRAME, 205);
    fillR(r, (int)x0 - 1, 101, 34, 2, SHADOW_C, 220);
    // capital volute + cold ice sconce (no candle)
    ellArc(r, cx, 62, 9, 6, ch3::PI, 2.0 * ch3::PI, FRAME, 220, 2.0, 12);
    diamond(r, cx, 74, 4.0, 4.6, FRAME, 220);
    diamond(r, cx, 74, 1.8, 2.2, CYAN_HI, 220);
    glow(r, cx, 74, 10, CYAN, 34);
    fillR(r, (int)cx - 2, 82, 4, 8, Col{38, 52, 68}, 245);
    fillR(r, (int)cx - 2, 82, 1, 8, FRAME_HI, 160);
    triC(r, cx - 2.4, 81, cx + 2.4, 81, cx, 75, CYAN_HI, 220);
    glow(r, cx, 78, 9, CYAN, 28);
}


// ============================================================================
//  3. PITS — 3D abyss: rim lip, inner walls, deep void, mist, floating glass
// ============================================================================
static inline void drawPits(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    for (size_t i = 0; i < s.rd().pits.size(); ++i) {
        const ch3::Ch3Rect& p = s.rd().pits[i];
        int x = (int)p.x, y = (int)p.y, w = (int)p.w, h = (int)p.h;
        // deep void
        vgrad(r, x, y, w, h, Col{4, 9, 19}, 255, Col{1, 2, 6}, 255);
        glow(r, x + w * 0.5, y + h * 0.6, h * 0.72, VIOLET_LO, 66, 0.72);
        glow(r, x + w * 0.28, y + h * 0.76, h * 0.5, CYAN_LO, 60, 0.68);
        glow(r, x + w * 0.74, y + h * 0.38, h * 0.44, CYAN_LO, 46, 0.68);
        glow(r, x + w * 0.5, y + h * 0.88, h * 0.34, Col{24, 66, 108}, 46, 0.5);
        // drifting mist
        for (int k = 0; k < 8; ++k) {
            double t = anim * 0.012 + k * 1.37 + i * 2.1;
            double yy = y + h * (0.14 + 0.11 * k) + std::sin(t) * 6.0;
            double xx = x + std::fmod(anim * (0.35 + 0.1 * k) + k * 73.0 + i * 41.0, (double)w + 140.0) - 70.0;
            glow(r, xx, yy, 58, (k & 1) ? CYAN : VIOLET, (int)(26 + 12 * std::sin(t * 1.7)), 0.32);
        }
        // inner abyss walls (top/left faces visible from our camera)
        {
            int wallH = 14, wallL = 10;
            for (int k = 0; k < wallH; ++k) {
                int a = (int)(255 * (1.0 - k / (double)wallH));
                fillR(r, x, y + k, w, 1, Col{10, 18, 30}, a);
            }
            for (int k = 0; k < wallL; ++k) {
                int a = (int)(220 * (1.0 - k / (double)wallL));
                fillR(r, x + k, y, 1, h, Col{8, 15, 26}, a);
            }
            // faint rim light on the inner wall edge
            fillR(r, x, y, w, 1, CYAN, 90);
            fillR(r, x, y, 1, h, CYAN, 60);
        }
        // abyss stars
        for (int k = 0; k < 26; ++k) {
            double gx = x + 12 + phash01((unsigned)(k * 37 + i * 91 + 7)) * (w - 24);
            double gy = y + 10 + phash01((unsigned)(k * 53 + i * 47 + 3)) * (h - 20);
            double tw = 0.5 + 0.5 * std::sin(anim * 0.03 + k * 1.7);
            if (tw > 0.3) fillR(r, (int)gx, (int)gy, 2, 2, (k & 1) ? CYAN_HI : VIOLET_HI, (int)(34 + 100 * tw));
            if (k % 8 == 0 && tw > 0.55) star(r, gx, gy, 4.0 + 2.0 * tw, CYAN_HI, (int)(70 + 100 * tw));
        }
        // floating glass shards in the chasm
        for (int k = 0; k < 6; ++k) {
            double gx = x + 20 + phash01((unsigned)(k * 71 + i * 13 + 5)) * (w - 40);
            double gy = y + 24 + phash01((unsigned)(k * 29 + i * 83 + 9)) * (h - 48) + std::sin(anim * 0.02 + k * 1.9) * 5;
            double sz = 3.4 + 3.4 * phash01((unsigned)(k * 11 + 3));
            double gl = 0.5 + 0.5 * std::sin(anim * 0.025 + k * 2.3 + i);
            diamond(r, gx, gy, sz, sz * 1.7, (k & 1) ? CYAN : ROSE, (int)(50 + 70 * gl));
            lineC(r, gx - sz * 0.7, gy - sz * 0.9, gx + sz * 0.7, gy + sz * 0.9, WHITE, (int)(60 + 70 * gl));
            if (gl > 0.6) star(r, gx, gy, sz * 1.6, CYAN_HI, (int)(90 * gl));
        }
        // 3D broken rim: beveled lip all around (top/left cool key light, bottom/right warm)
        for (int k = 0; k < 5; ++k) {
            fillR(r, x, y + k, w, 1, INK, (int)(150 * (1.0 - k / 5.0)));
            fillR(r, x + k, y, 1, h, INK, (int)(110 * (1.0 - k / 5.0)));
            fillR(r, x + w - 1 - k, y, 1, h, INK, (int)(95 * (1.0 - k / 5.0)));
            fillR(r, x, y + h - 1 - k, w, 1, INK, (int)(95 * (1.0 - k / 5.0)));
        }
        // raised rim blocks along the top edge
        fillR(r, x - 1, y - 3, w + 2, 4, Col{24, 38, 54}, 255);
        fillR(r, x - 1, y - 3, w + 2, 1, KEYLIGHT, 175);
        fillR(r, x - 1, y - 2, w + 2, 1, ROSE, 130);
        fillR(r, x - 1, y + 1, w + 2, 1, SHADOW_C, 235);
        fillR(r, x - 4, y - 3, 5, h + 4, Col{20, 34, 50}, 255);
        fillR(r, x - 4, y - 3, 1, h + 4, KEYLIGHT, 150);
        fillR(r, x - 1, y - 1, 2, h + 2, ROSE, 160);
        fillR(r, x + w - 2, y - 1, 3, h + 3, Col{10, 18, 30}, 235);
        fillR(r, x + w - 1, y - 1, 1, h + 3, ROSE_LO, 200);
        fillR(r, x - 3, y + h - 2, w + 6, 3, Col{14, 22, 34}, 245);
        fillR(r, x - 3, y + h + 1, w + 6, 2, SHADOW_C, 220);
        // broken glass teeth along the rims
        for (int k = 0; k < (w / 20); ++k) {
            double tx = x + 10 + k * 20.0 + 6 * phash01((unsigned)(k * 17 + i * 7));
            double ts = 3.0 + 4.0 * phash01((unsigned)(k * 31 + 5));
            tri(r, tx - ts, y - 2, tx + ts, y - 2, tx + 0.6 * ts * (phash01((unsigned)(k * 13)) - 0.5), y + 3 + ts, SILVER, 210);
            lineC(r, tx - ts, y - 2, tx + 0.6 * ts * (phash01((unsigned)(k * 13)) - 0.5), y + 3 + ts, WHITE, 140);
            tri(r, tx - ts, y + h + 1, tx + ts, y + h + 1, tx, y + h - 3 - ts * 0.6, ROSE_LO, 180);
        }
        // reflected rim glow from the chamber
        for (int k = 0; k < 12; ++k) fillR(r, x + 8 + k * 2, y + 6, 2, 2, CYAN_HI, 26);
    }
}

// ============================================================================
//  4. SOLIDS — 3D extruded mirror-wall architecture, piers, daises, benches,
//     prism crystals and the wreck barricade. Footprint = collision rect.
// ============================================================================
static inline void drawSolidShadows(const Scene& s) {
    SDL_Renderer* r = s.r;
    for (size_t i = 0; i < s.rd().solids.size(); ++i) {
        const ch3::Ch3Rect& b = s.rd().solids[i];
        int kind = classifyBlock(s, b);
        double dx = 12.0, dy = 14.0;
        if (kind == 4) { dx = 17.0; dy = 19.0; }
        else if (kind == 3) { dx = 16.0; dy = 18.0; }
        else if (kind == 1) { dx = 9.0; dy = 11.0; }
        else if (b.h <= 30) { dx = 9.0; dy = 10.0; }
        if (s.roomId == ch3::R_1A && std::fabs(b.x - 295) < 1 && std::fabs(b.y - 448) < 1) { dx = 15.0; dy = 17.0; }
        castShadow(r, b.x, b.y, b.w, b.h, dx, dy, 96);
        groundAO(r, b.x, b.y, b.w, b.h, 118);
    }
}

static inline void drawBorderWalls(const Scene& s) { (void)s; }   // proscenium lives in drawOuterFrame()

// ---- shared wall-block decor helpers ----------------------------------------
static inline void wallPane3D(SDL_Renderer* r, int px, int py, int pw, int ph, const Col& acc, int idx, int anim) {
    if (pw < 8 || ph < 6) return;
    // recessed dark glass
    vgrad(r, px, py, pw, ph, Col{32, 60, 82}, 255, Col{8, 18, 30}, 255);
    // sheen sweeps
    quad(r, px + 2, py + ph * 0.28, px + pw * 0.62, py + 2, px + pw * 0.82, py + 2, px + pw * 0.24, py + ph - 2, CYAN_HI, 24);
    quad(r, px + pw * 0.54, py + ph - 2, px + pw * 0.86, py + 4, px + pw - 2, py + 4, px + pw * 0.68, py + ph - 2, ROSE_HI, 15);
    // moving shimmer
    for (int k = 0; k < 2; ++k) {
        double phs = std::fmod(anim * 0.006 + k * 0.41 + idx * 0.17, 1.0);
        int bx = px + (int)(phs * (pw + 16)) - 8;
        quad(r, bx, py + 2, bx + 6, py + 2, bx - 2, py + ph - 2, bx - 8, py + ph - 2, WHITE, 26);
    }
    // reflected mist / horizon + small silver arcade inlay
    if (pw >= 22 && ph >= 20) {
        ellArc(r, px + pw * 0.5, py + ph * 0.46, pw * 0.30, ph * 0.28, ch3::PI, 2.0 * ch3::PI, SILVER, 120, 1.6, 14);
        ellArc(r, px + pw * 0.5, py + ph * 0.46, pw * 0.20, ph * 0.18, ch3::PI, 2.0 * ch3::PI, acc, 100, 1.3, 12);
        diamond(r, px + pw * 0.5, py + ph * 0.52, 4.0, 4.8, SILVER, 200);
        diamond(r, px + pw * 0.5, py + ph * 0.52, 1.8, 2.2, WHITE, 190);
        // bottom rail inlay
        fillR(r, px + 6, py + ph - 5, pw - 12, 1, ROSE_LO, 160);
        fillR(r, px + 6, py + ph - 4, pw - 12, 1, KEYLIGHT, 45);
    } else if (pw >= 14) {
        diamond(r, px + pw * 0.5, py + ph * 0.5, std::min(5.0, pw * 0.28), std::min(5.0, ph * 0.3), SILVER, 190);
    }
    // recessed frame: dark inner edge + rose-gold outer
    fillR(r, px - 2, py - 2, pw + 4, 2, SHADOW_C, 220);
    fillR(r, px - 2, py + ph, pw + 4, 2, SHADOW_C, 200);
    fillR(r, px - 2, py - 2, 2, ph + 4, SHADOW_C, 200);
    fillR(r, px + pw, py - 2, 2, ph + 4, SHADOW_C, 190);
    fillR(r, px - 1, py - 1, pw + 2, 1, ROSE, 200);
    fillR(r, px - 1, py + ph, pw + 2, 1, ROSE_LO, 220);
    fillR(r, px - 1, py - 1, 1, ph + 2, ROSE, 180);
    fillR(r, px + pw, py - 1, 1, ph + 2, ROSE_LO, 200);
    fillR(r, px, py, pw, 1, KEYLIGHT, 120);
    fillR(r, px, py, 1, ph, KEYLIGHT, 90);
    fillR(r, px + pw - 1, py, 1, ph, RIMWARM, 80);
    // rivets at pane corners
    fillR(r, px + 2, py + 2, 2, 2, SILVER_HI, 170);
    fillR(r, px + pw - 4, py + 2, 2, 2, SILVER_HI, 140);
    fillR(r, px + 2, py + ph - 4, 2, 2, SILVER, 130);
    fillR(r, px + pw - 4, py + ph - 4, 2, 2, SILVER, 110);
}

static inline void drawWallMass(const Scene& s, const ch3::Ch3Rect& b, int idx, double H) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const int id = s.roomId;
    int x = (int)b.x, y = (int)b.y, w = (int)b.w, h = (int)b.h;
    Col acc = roomAccent(id);
    Col topA = Col{32, 52, 72}, topB = Col{13, 28, 44}, frontA = Col{20, 36, 54}, frontB = Col{5, 10, 19};
    if (s.floorNum == 2) { topA = Col{40, 48, 68}; topB = Col{16, 22, 38}; frontA = Col{24, 28, 46}; frontB = Col{7, 8, 16}; }
    if (id == ch3::R_1J) { topA = Col{32, 36, 62}; topB = Col{13, 15, 32}; }
    if (id == ch3::R_2D) { topA = Col{58, 32, 44}; topB = Col{22, 12, 22}; frontA = Col{34, 18, 26}; frontB = Col{8, 5, 10}; }
    if (id == ch3::R_1L || id == ch3::R_1M || id == ch3::R_1O) { topA = Col{22, 34, 50}; topB = Col{9, 15, 26}; frontA = Col{13, 22, 34}; frontB = Col{4, 7, 13}; }
    bevelBlock(r, b.x, b.y, b.w, b.h, H, topA, topB, frontA, frontB, (id == ch3::R_2D) ? CRIMSON_HI : ROSE, 205, 4.0);
    int topH = h - (int)std::lround(H);
    // ---- top face: mirror-wall architecture ----
    {
        int pad = 5;
        int ix = x + pad, iy = y + pad, iw = w - pad * 2, ih = topH - pad * 2;
        if (iw >= 16 && ih >= 10) {
            // rose-gold border rail around the top face
            fillR(r, ix, iy, iw, 1, ROSE, 200);
            fillR(r, ix, iy, 1, ih, ROSE, 170);
            fillR(r, ix, iy + ih, iw, 1, ROSE_LO, 220);
            fillR(r, ix + iw, iy, 1, ih, ROSE_LO, 190);
            fillR(r, ix + 1, iy + 1, iw - 2, 1, ROSE_HI, 120);
            // number of panes
            int cols = 1, rows = 1;
            if (iw >= 170) cols = 3;
            else if (iw >= 86) cols = 2;
            if (ih >= 86) rows = 2;
            int gap = 7;
            int pw = (iw - gap * (cols - 1)) / cols;
            int ph = (ih - gap * (rows - 1)) / rows;
            for (int rr = 0; rr < rows; ++rr) {
                for (int cc = 0; cc < cols; ++cc) {
                    int px = ix + cc * (pw + gap);
                    int py = iy + rr * (ph + gap);
                    wallPane3D(r, px, py, pw, ph, acc, idx * 7 + rr * 3 + cc, anim);
                }
            }
            // cold pewter pilasters between panes
            for (int cc = 0; cc <= cols; ++cc) {
                int cx0 = ix + cc * (pw + gap) - gap / 2 - 1;
                if (cc > 0 && cc < cols) {
                    vgrad(r, cx0, iy, 4, ih, Col{58, 70, 88}, 255, Col{20, 26, 38}, 255);
                    fillR(r, cx0, iy, 1, ih, FRAME_HI, 150);
                    fillR(r, cx0 + 3, iy, 1, ih, SHADOW_C, 200);
                    for (int ry = iy + 10; ry < iy + ih - 4; ry += 26) {
                        fillR(r, cx0 + 1, ry, 2, 2, FRAME_HI, 135);
                        fillR(r, cx0 + 1, ry + 1, 2, 1, SHADOW_C, 180);
                    }
                }
            }
            // corner brackets & rivets on the top rail
            for (int c = 0; c < 4; ++c) {
                int qx = (c & 1) ? ix + iw - 7 : ix + 2;
                int qy = (c & 2) ? iy + ih - 7 : iy + 2;
                fillR(r, qx, qy, 6, 1, FRAME_HI, 185);
                fillR(r, qx, qy, 1, 6, FRAME_HI, 165);
                fillR(r, qx + 2, qy + 2, 2, 2, FRAME_HI, 140);
            }
        }
    }
    // ---- front face: wall base with pilasters, panels, rivets, AO ----
    {
        int fy = y + topH;
        int fh = h - topH;
        // inner panel (between the top molding and the base)
        if (w >= 26 && fh >= 10) {
            int px0 = x + 5, pw0 = w - 10, py0 = fy + 4, ph0 = fh - 8;
            if (ph0 >= 4) {
                for (int yy = 0; yy < ph0; ++yy) {
                    double t = (double)yy / (double)(ph0 - 1);
                    fillR(r, px0, py0 + yy, pw0, 1, mixCol(Col{20, 38, 56}, Col{7, 13, 24}, t), 235);
                }
                fillR(r, px0, py0, pw0, 1, SHADOW_C, 210);
                fillR(r, px0, py0, 1, ph0, KEYLIGHT, 80);
                fillR(r, px0 + pw0 - 1, py0, 1, ph0, RIMWARM, 90);
                fillR(r, px0, py0 + ph0 - 1, pw0, 1, KEYLIGHT, 60);
                // cold pilasters along the front face, aligned with the panes above
                int cols = (w >= 170) ? 2 : ((w >= 86) ? 1 : 0);
                for (int cc = 1; cc <= cols; ++cc) {
                    int cx0 = x + (int)((double)w * cc / (cols + 1)) - 3;
                    vgrad(r, cx0, fy + 3, 6, fh - 6, Col{56, 68, 86}, 255, Col{20, 26, 38}, 255);
                    fillR(r, cx0, fy + 3, 1, fh - 6, FRAME_HI, 140);
                    fillR(r, cx0 + 5, fy + 3, 1, fh - 6, SHADOW_C, 210);
                    fillR(r, cx0 + 2, fy + 6, 2, 2, FRAME_HI, 135);
                }
                // base molding
                fillR(r, x + 4, y + h - 4, w - 8, 1, ROSE, 190);
                fillR(r, x + 4, y + h - 3, w - 8, 1, ROSE_LO, 220);
                fillR(r, x + 4, y + h - 2, w - 8, 1, SHADOW_C, 230);
                // rivets (sparse)
                for (int rx = x + 12; rx < x + w - 8; rx += 32) {
                    fillR(r, rx, fy + 6, 2, 2, SILVER_HI, 160);
                    fillR(r, rx + 1, fy + 7, 1, 1, SHADOW_C, 200);
                }
            }
        }
    }
    // ---- wreck barricade override (1A solid 295,448) ----
    if (id == ch3::R_1A && std::fabs(b.x - 295) < 1 && std::fabs(b.y - 448) < 1) {
        // hull plating on the raised wreck block
        for (int i = 0; i < 3; ++i) fillR(r, x + 6, y + 6 + i * 5, w - 12, 2, (i == 0) ? ROSE_LO : Col{90, 104, 120}, 150);
        fillR(r, x + 8, y + 6, w - 16, 1, KEYLIGHT, 120);
        fillR(r, x + w / 2, y + 10, 2, topH - 14, ROSE, 140);
        // hazard stripes on the front face
        for (int k = 0; k < 5; ++k) {
            int sx = x + 8 + k * 14;
            fillR(r, sx, y + topH + 4, 7, 4, ((k & 1) ? AMBER : Col{40, 34, 30}), 180);
        }
        fillR(r, x + 4, y + topH, w - 8, 1, ROSE, 220);
    }
}

// Short matte pylon / plinth (small solids): plain beveled cap + silver hairline,
// dark neutral inlay only, taller front face (reads as raised stone pylon, not a
// chest/cabinet/socket). NO framed panel, NO rose band/studs, NO candle, NO glow.
static inline void drawPedestal3D(const Scene& s, const ch3::Ch3Rect& b, int idx, double H) {
    SDL_Renderer* r = s.r;
    (void)idx;
    const int id = s.roomId;
    int x = (int)b.x, y = (int)b.y, w = (int)b.w, h = (int)b.h;
    Col topA = Col{38, 46, 60}, topB = Col{17, 23, 35}, frontA = Col{26, 32, 46}, frontB = Col{7, 10, 18};
    if (s.floorNum == 2) { topA = Col{44, 46, 62}; topB = Col{19, 21, 34}; frontA = Col{29, 31, 46}; frontB = Col{8, 9, 17}; }
    if (id == ch3::R_2D) { topA = Col{56, 34, 44}; topB = Col{22, 13, 22}; frontA = Col{36, 20, 28}; frontB = Col{9, 5, 10}; }
    if (id == ch3::R_1L || id == ch3::R_1M || id == ch3::R_1O) { topA = Col{28, 36, 50}; topB = Col{11, 16, 26}; frontA = Col{17, 24, 36}; frontB = Col{4, 7, 13}; }
    Col rim = (id == ch3::R_2D) ? CRIMSON : ROSE_LO;
    bevelBlock(r, b.x, b.y, b.w, b.h, H, topA, topB, frontA, frontB, rim, 165, 4.0);
    int topH = h - (int)std::lround(H);
    // ---- plain beveled cap: top face stays the bevelBlock surface; only a small
    //      flush silver diamond + faint hairline (no framed inset slab / seam) ----
    {
        int ix = x + 5, iy = y + 5, iw = w - 10, ih = topH - 10;
        if (iw >= 8 && ih >= 8) {
            fillR(r, ix, iy + ih - 1, iw, 1, SILVER_LO, 110);
            fillR(r, ix + iw - 1, iy, 1, ih, SILVER_LO, 100);
            fillR(r, ix, iy, iw, 1, KEYLIGHT, 60);
            int cxm = ix + iw / 2, cym = iy + ih / 2;
            int hw = std::min(5, iw / 5), hh = std::min(4, ih / 5);
            if (hw >= 2 && hh >= 2) {
                diamond(r, cxm, cym, hw, hh, Col{14, 20, 32}, 235);
                diamondO(r, cxm, cym, hw, hh, SILVER_LO, 185);
                diamond(r, cxm, cym, hw * 0.4, hh * 0.4, SILVER, 175);
            }
        }
    }
    // ---- front face: plain pylon shaft: flutes + base course + top bevel; no panel/studs ----
    {
        int fy = y + topH, fh = h - topH;
        if (w >= 20 && fh >= 8) {
            // two shallow vertical flutes
            int fx1 = x + w / 3 - 2, fx2 = x + (w * 2) / 3 - 1;
            fillR(r, fx1, fy + 3, 3, fh - 6, Col{8, 12, 20}, 165);
            fillR(r, fx1, fy + 3, 1, fh - 6, KEYLIGHT, 78);
            fillR(r, fx2, fy + 3, 3, fh - 6, Col{8, 12, 20}, 165);
            fillR(r, fx2, fy + 3, 1, fh - 6, KEYLIGHT, 78);
            // base course (slightly lighter plinth foot with top bevel)
            fillR(r, x + 3, y + h - 6, w - 6, 1, KEYLIGHT, 85);
            fillR(r, x + 3, y + h - 5, w - 6, 1, rim, 175);
            fillR(r, x + 3, y + h - 4, w - 6, 2, Col{10, 14, 22}, 235);
            fillR(r, x + 3, y + h - 2, w - 6, 1, SHADOW_C, 240);
            // subtle top shadow under the cap
            fillR(r, x + 2, fy + 3, w - 4, 1, SHADOW_C, 170);
        }
    }
}

static inline void drawDais3D(const Scene& s, const ch3::Ch3Rect& b, int idx, double H) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    (void)idx;
    const int id = s.roomId;
    int x = (int)b.x, y = (int)b.y, w = (int)b.w, h = (int)b.h;
    Col topA = Col{38, 58, 78}, topB = Col{15, 30, 46}, frontA = Col{24, 40, 58}, frontB = Col{6, 11, 20};
    if (id == ch3::R_2D) { topA = Col{60, 34, 46}; topB = Col{24, 13, 22}; frontA = Col{38, 20, 28}; frontB = Col{9, 5, 10}; }
    if (id == ch3::R_1O) { topA = Col{30, 30, 50}; topB = Col{12, 12, 28}; frontA = Col{17, 17, 34}; frontB = Col{5, 5, 12}; }
    if (id == ch3::R_1J) { topA = Col{36, 34, 62}; topB = Col{14, 13, 32}; frontA = Col{20, 18, 40}; frontB = Col{6, 5, 14}; }
    if (id == ch3::R_1L || id == ch3::R_1M || id == ch3::R_1O) { }
    bevelBlock(r, b.x, b.y, b.w, b.h, H, topA, topB, frontA, frontB, (id == ch3::R_2D) ? CRIMSON_HI : ROSE, 200, 4.0);
    int topH = h - (int)std::lround(H);
    bool isTable = (id == ch3::R_1H && w >= 100);
    bool isShelf = (id == ch3::R_1M && w >= 100);
    bool isGrandDais = (id == ch3::R_1D || id == ch3::R_1C || id == ch3::R_1N || id == ch3::R_2C);
    if (isTable) {
        // long mirror-table: polished glass top with rails & shimmer
        int ix = x + 7, iy = y + 5, iw = w - 14, ih = topH - 9;
        if (iw > 10 && ih > 6) {
            vgrad(r, ix, iy, iw, ih, Col{70, 122, 150}, 255, Col{14, 32, 52}, 255);
            quad(r, ix + 2, iy + ih * 0.6, ix + iw * 0.45, iy + 2, ix + iw * 0.68, iy + 2, ix + iw * 0.22, iy + ih - 2, WHITE, 55);
            for (int k = 0; k < 4; ++k) {
                double ph = std::fmod(anim * 0.008 + k * 0.25, 1.0);
                int bx = ix + (int)(ph * (iw + 16)) - 8;
                quad(r, bx, iy + 2, bx + 7, iy + 2, bx - 3, iy + ih - 2, bx - 10, iy + ih - 2, CYAN_HI, 46);
            }
            ellArc(r, x + w * 0.5, iy + ih * 0.55, iw * 0.34, ih * 0.6, ch3::PI + 0.3, ch3::PI + 1.4, CYAN_HI, 110, 1.4, 14);
            fillR(r, ix, iy, iw, 1, KEYLIGHT, 150);
            fillR(r, ix, iy, 1, ih, ROSE, 190);
            fillR(r, ix + iw - 1, iy, 1, ih, ROSE_LO, 200);
            fillR(r, ix, iy + ih - 1, iw, 1, ROSE_LO, 210);
            for (int side = 0; side < 2; ++side) {
                int rx0 = side ? ix + iw - 7 : ix;
                vgrad(r, rx0, iy - 2, 7, ih + 4, Col{74, 88, 108}, 255, Col{26, 34, 48}, 255);
                fillR(r, rx0, iy - 2, 7, 2, FRAME, 225);
                fillR(r, rx0, iy - 2, 1, ih + 4, FRAME_HI, 140);
                diamond(r, rx0 + 3, iy + ih * 0.5, 3.2, 3.6, FRAME_HI, 200);
            }
        }
    } else if (isShelf) {
        // urn-gallery shelf top: molding + shallow niches (no candles)
        int ix = x + 6, iy = y + 5, iw = w - 12, ih = topH - 9;
        if (iw > 10 && ih > 6) {
            vgrad(r, ix, iy, iw, ih, Col{34, 44, 60}, 255, Col{14, 20, 32}, 255);
            fillR(r, ix, iy, iw, 1, KEYLIGHT, 140);
            fillR(r, ix, iy + ih - 1, iw, 1, ROSE, 200);
            fillR(r, ix, iy + ih - 2, iw, 1, ROSE_LO, 190);
            for (int k = 0; k < 5; ++k) {
                double cx = ix + iw * (0.1 + 0.2 * k);
                ellArc(r, cx, iy + ih * 0.55, iw * 0.07, ih * 0.5, ch3::PI, 2.0 * ch3::PI, ROSE_LO, 180, 1.6, 10);
                diamond(r, cx, iy + ih * 0.55, 2.6, 3.0, ROSE, 190);
            }
        }
    } else {
        // stone dais top: blank matte frame + stepped inner platform; NO circular acc rings/eyes
        int pad = 6;
        int ix = x + pad, iy = y + pad, iw = w - pad * 2, ih = topH - pad * 2;
        if (iw >= 12 && ih >= 8) {
            for (int yy = 0; yy < ih; ++yy) {
                double t = (double)yy / (double)std::max(1, ih - 1);
                fillR(r, ix, iy + yy, iw, 1, mixCol(Col{26, 42, 60}, Col{10, 18, 30}, t), 238);
            }
            fillR(r, ix, iy, iw, 1, ROSE, 200);
            fillR(r, ix, iy, 1, ih, ROSE, 165);
            fillR(r, ix, iy + ih - 1, iw, 1, ROSE_LO, 220);
            fillR(r, ix + iw - 1, iy, 1, ih, ROSE_LO, 200);
            fillR(r, ix, iy, iw, 1, KEYLIGHT, 120);
            if (isGrandDais && iw >= 48 && ih >= 24) {
                int sx0 = ix + 8, sy0 = iy + 6, sw = iw - 16, sh = ih - 12;
                for (int yy = 0; yy < sh; ++yy) {
                    double t = (double)yy / (double)std::max(1, sh - 1);
                    fillR(r, sx0, sy0 + yy, sw, 1, mixCol(Col{34, 54, 74}, Col{14, 26, 42}, t), 250);
                }
                fillR(r, sx0, sy0, sw, 1, KEYLIGHT, 160);
                fillR(r, sx0, sy0, 1, sh, KEYLIGHT, 105);
                fillR(r, sx0 + sw - 1, sy0, 1, sh, RIMWARM, 100);
                fillR(r, sx0, sy0 + sh - 1, sw, 1, SHADOW_C, 200);
                fillR(r, sx0 - 2, sy0 - 2, sw + 4, 1, ROSE, 200);
                fillR(r, sx0 - 2, sy0 - 2, 1, sh + 4, ROSE, 165);
                fillR(r, sx0 - 2, sy0 + sh + 1, sw + 4, 1, ROSE_LO, 225);
                fillR(r, sx0 + sw + 1, sy0 - 2, 1, sh + 4, ROSE_LO, 200);
                int cxm = sx0 + sw / 2, cym = sy0 + sh / 2;
                // neutral inlay: square + linear 4-way chevrons (no circles)
                int q = std::min(sw, sh) / 5;
                if (q >= 3) {
                    boxR(r, cxm - q, cym - q, q * 2, q * 2, SILVER_LO, 175);
                    fillR(r, cxm - q, cym - q, q * 2, 1, KEYLIGHT, 90);
                }
                diamond(r, cxm, cym, std::min(7.0, q * 1.1), std::min(6.0, q * 1.0), SILVER, 185);
                diamond(r, cxm, cym, 2.4, 2.8, ROSE_LO, 190);
                for (int k = 0; k < 4; ++k) {
                    double a = k * ch3::PI * 0.5;
                    chevron(r, cxm + std::cos(a) * (q + 8), cym + std::sin(a) * (q + 8), 5.0, a, SILVER_LO, 135, 1.6);
                }
            } else if (id == ch3::R_2C) {
                // 2C centre: matte top with linear 4-way orientation chevrons only
                int cxm = ix + iw / 2, cym = iy + ih / 2;
                int q = std::min(iw, ih) / 5;
                boxR(r, cxm - q, cym - q, q * 2, q * 2, SILVER_LO, 160);
                fillR(r, cxm - q, cym - q, q * 2, 1, KEYLIGHT, 85);
                diamond(r, cxm, cym, 6.0, 5.0, SILVER_LO, 185);
                for (int k = 0; k < 4; ++k) {
                    double a = k * ch3::PI * 0.5;
                    chevron(r, cxm + std::cos(a) * (q + 10), cym + std::sin(a) * (q + 10), 5.0, a, SILVER_LO, 140, 1.6);
                }
            } else {
                int cxm = ix + iw / 2, cym = iy + ih / 2;
                int hw = std::min(iw / 5, 10), hh = std::min(ih / 4, 7);
                if (hw >= 3 && hh >= 2) {
                    boxR(r, cxm - hw, cym - hh, hw * 2, hh * 2, SILVER_LO, 140);
                    fillR(r, cxm - hw, cym - hh, hw * 2, 1, KEYLIGHT, 80);
                    diamond(r, cxm, cym, hw * 0.6, hh * 0.7, SILVER, 160);
                }
            }
        }
    }
    // ---- front face: carved molding, arches & legs ----
    {
        int fy = y + topH, fh = h - topH;
        if (w >= 24 && fh >= 8) {
            if (isTable) {
                for (int k = 0; k < 2; ++k) {
                    int ax = x + 12 + k * (w - 44);
                    int aw = w - 44 + 12;
                    int ah = fh - 7;
                    if (aw > 10 && ah > 4) {
                        fillR(r, ax, fy + 5, aw, ah, Col{8, 12, 20}, 240);
                        ellArc(r, ax + aw / 2, fy + 6 + ah * 0.5, aw / 2, ah * 0.62, ch3::PI, 2.0 * ch3::PI, ROSE_LO, 215, 2.0, 14);
                    }
                }
                for (int k = 0; k < 3; ++k) {
                    int lx = (k == 0) ? x + 4 : ((k == 1) ? x + w - 12 : x + w / 2 - 4);
                    vgrad(r, lx, fy + 4, 8, fh - 6, Col{56, 68, 86}, 255, Col{14, 19, 28}, 255);
                    fillR(r, lx, fy + 4, 1, fh - 6, FRAME_HI, 130);
                    diamond(r, lx + 4, fy + fh / 2, 2.8, 3.2, FRAME, 190);
                }
            } else {
                int px0 = x + 6, pw0 = w - 12, py0 = fy + 4, ph0 = fh - 8;
                if (pw0 > 8 && ph0 >= 3) {
                    for (int yy = 0; yy < ph0; ++yy) {
                        double t = (double)yy / (double)std::max(1, ph0 - 1);
                        fillR(r, px0, py0 + yy, pw0, 1, mixCol(Col{22, 36, 52}, Col{7, 12, 22}, t), 235);
                    }
                    fillR(r, px0, py0, pw0, 1, SHADOW_C, 220);
                    fillR(r, px0, py0, 1, ph0, KEYLIGHT, 80);
                    fillR(r, px0 + pw0 - 1, py0, 1, ph0, RIMWARM, 82);
                    int arches = std::max(1, pw0 / 34);
                    for (int k = 0; k < arches; ++k) {
                        int ax = px0 + (int)((double)pw0 * (k + 0.5) / arches);
                        ellArc(r, ax, py0 + ph0 * 0.55, std::min(11.0, pw0 / arches * 0.28), ph0 * 0.42, ch3::PI, 2.0 * ch3::PI, ROSE_LO, 200, 1.8, 12);
                        diamond(r, ax, py0 + ph0 * 0.58, 2.8, 3.2, ROSE, 215);
                    }
                    fillR(r, x + 4, y + h - 4, w - 8, 1, ROSE, 195);
                    fillR(r, x + 4, y + h - 3, w - 8, 1, ROSE_LO, 225);
                    fillR(r, x + 4, y + h - 2, w - 8, 1, SHADOW_C, 235);
                    for (int rx = x + 10; rx < x + w - 8; rx += 20) fillR(r, rx, fy + 6, 2, 2, SILVER_HI, 150);
                }
            }
        }
    }
}

// 2D heavy sentinel benches (240,452,82,36)/(478,452,82,36): tall, solid, unmistakable.
// 2D heavy sentinel benches: tall heavy 3D stone; dark iron finials (NO warm flames
// on solids), dim crimson carved eye/rune inlay, legs/arches, strong shadow/AO.
static inline void drawBench3D(const Scene& s, const ch3::Ch3Rect& b, int idx, double H) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    int x = (int)b.x, y = (int)b.y, w = (int)b.w, h = (int)b.h;
    bevelBlock(r, b.x, b.y, b.w, b.h, H, Col{74, 38, 48}, Col{30, 15, 24}, Col{50, 24, 32}, Col{10, 5, 10}, CRIMSON_HI, 225, 3.0);
    int topH = h - (int)std::lround(H);
    {
        int ix = x + 5, iy = y + 4, iw = w - 10, ih = topH - 7;
        if (iw > 10 && ih > 6) {
            for (int yy = 0; yy < ih; ++yy) {
                double t = (double)yy / (double)std::max(1, ih - 1);
                fillR(r, ix, iy + yy, iw, 1, mixCol(Col{96, 48, 56}, Col{38, 20, 28}, t), 250);
            }
            fillR(r, ix, iy, iw, 1, KEYLIGHT, 150);
            fillR(r, ix, iy, 1, ih, KEYLIGHT, 90);
            fillR(r, ix + iw - 1, iy, 1, ih, RIMWARM, 110);
            fillR(r, ix, iy + ih - 1, iw, 1, SHADOW_C, 220);
            fillR(r, ix - 2, iy - 2, iw + 4, 1, CRIMSON_HI, 225);
            fillR(r, ix - 2, iy - 2, 1, ih + 4, CRIMSON_HI, 190);
            fillR(r, ix - 2, iy + ih + 1, iw + 4, 1, CRIMSON, 220);
            fillR(r, ix + iw + 1, iy - 2, 1, ih + 4, CRIMSON, 200);
            // carved sentinel eye inlay (dim matte crimson — not glowing)
            int cxm = ix + iw / 2, cym = iy + ih / 2;
            eyeGlyph(r, cxm, cym + 1, std::min(16.0, iw * 0.22), std::min(11.0, ih * 0.42), Col{112, 56, 64}, Col{132, 40, 50}, 185);
            for (int k = 0; k < 5; ++k) {
                int rx = ix + 8 + k * (iw - 16) / 4;
                if (std::abs(rx - cxm) < 20) continue;
                diamond(r, rx, cym + 1, 4.6, 5.6, CRIMSON_LO, 220);
                diamond(r, rx, cym + 1, 2.2, 2.8, CRIMSON, 175);
            }
            fillR(r, ix + 6, iy + ih - 4, iw - 12, 1, CRIMSON_LO, 200);
            fillR(r, ix + 6, iy + ih - 3, iw - 12, 1, ROSE_LO, 170);
            // cold iron finials (unlit bowls — no warm flame on a solid)
            for (int side = 0; side < 2; ++side) {
                double sx = side ? ix + iw - 11 : ix + 11;
                double sy = iy + ih * 0.42;
                ellipseC(r, sx, sy + 3, 6.4, 3.2, Col{26, 24, 30}, 255);
                ellRingC(r, sx, sy + 3, 6.4, 3.2, ROSE_LO, 235, 1.6, 14);
                ellRingC(r, sx, sy + 3, 4.4, 2.2, SILVER_LO, 190, 1.0, 12);
                ellipseC(r, sx, sy + 2, 3.4, 1.8, Col{12, 12, 18}, 255);
                diamond(r, sx, sy + 1, 2.4, 3.0, SILVER, 210);
                // faint crimson ember glint (cool, dim)
                double tw = 0.5 + 0.5 * std::sin(anim * 0.07 + side * 1.7 + idx);
                fillR(r, (int)sx - 1, (int)sy, 2, 2, CRIMSON, (int)(90 + 60 * tw));
            }
        }
    }
    {
        int fy = y + topH, fh = h - topH;
        fillR(r, x + 5, fy + 4, w - 10, fh - 6, Col{8, 6, 10}, 245);
        for (int side = 0; side < 2; ++side) {
            int lx = side ? x + w - 20 : x + 5;
            vgrad(r, lx, fy + 3, 15, fh - 5, Col{80, 46, 54}, 255, Col{20, 10, 16}, 255);
            fillR(r, lx, fy + 3, 1, fh - 5, ROSE_HI, 160);
            fillR(r, lx + 13, fy + 3, 2, fh - 5, SHADOW_C, 210);
            fillR(r, lx, fy + fh - 4, 15, 2, ROSE_LO, 230);
            for (int ry = fy + 7; ry < fy + fh - 6; ry += 7) fillR(r, lx + 4, ry, 7, 1, CRIMSON_LO, 190);
        }
        int cxm = x + w / 2;
        fillR(r, cxm - 13, fy + 5, 26, fh - 8, Col{30, 12, 18}, 245);
        ellArc(r, cxm, fy + 5 + (fh - 8) * 0.5, 13, (fh - 8) * 0.62, ch3::PI, 2.0 * ch3::PI, CRIMSON_HI, 210, 2.0, 12);
        diamond(r, cxm, fy + 5 + (fh - 8) * 0.52, 4.4, 5.2, CRIMSON_LO, 235);
        diamond(r, cxm, fy + 5 + (fh - 8) * 0.52, 2.0, 2.6, CRIMSON_HI, 200);
        fillR(r, x + 3, fy + 1, w - 6, 2, ROSE, 225);
        fillR(r, x + 3, fy + 3, w - 6, 1, ROSE_LO, 220);
        fillR(r, x + 3, y + h - 4, w - 6, 2, ROSE_LO, 235);
        fillR(r, x + 3, y + h - 4, w - 6, 1, ROSE_HI, 150);
        for (int rx = x + 8; rx < x + w - 6; rx += 12) fillR(r, rx, fy + 3, 2, 2, SILVER_HI, 140);
    }
}

// 1E prism monolith: a NON-interactive structural solid — dark glass/pewter pedestal
// anchored to the collision footprint + embedded ice-prism cluster with subtle cool
// refraction. No gold caps/studs, no pickup halo.
static inline void drawPrismBlock3D(const Scene& s, const ch3::Ch3Rect& b, int idx, double H) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    int x = (int)b.x, y = (int)b.y, w = (int)b.w, h = (int)b.h;
    // dark glass / pewter pedestal (full footprint)
    bevelBlock(r, b.x, b.y, b.w, b.h, H, Col{38, 50, 68}, Col{15, 22, 36}, Col{22, 28, 44}, Col{7, 9, 16}, FRAME, 205, 5.0);
    int topH = h - (int)std::lround(H);
    int cx = x + w / 2;
    int baseY = y + topH - 2;
    // top cap: dark glass slab + pewter collar + prism channel
    {
        int ix = x + 8, iy = y + 6, iw = w - 16, ih = topH - 12;
        if (iw > 8 && ih > 4) {
            vgrad(r, ix, iy, iw, ih, Col{46, 60, 84}, 255, Col{16, 23, 40}, 255);
            fillR(r, ix, iy, iw, 1, KEYLIGHT, 120);
            fillR(r, ix, iy, 1, ih, ROSE, 170); fillR(r, ix + iw - 1, iy, 1, ih, ROSE_LO, 190);
            fillR(r, ix, iy + ih - 1, iw, 1, ROSE_LO, 210);
            quad(r, ix + 3, iy + ih * 0.7, ix + iw * 0.45, iy + 2, ix + iw * 0.62, iy + 2, ix + iw * 0.24, iy + ih - 2, ROSE_HI, 30);
            quad(r, ix + iw * 0.62, iy + ih - 2, ix + iw * 0.82, iy + 2, ix + iw - 3, iy + 2, ix + iw * 0.72, iy + ih - 2, CYAN_HI, 30);
        }
    }
    // front face: prismatic channel + rune bands (cold)
    {
        int fy = y + topH, fh = h - topH;
        fillR(r, cx - 12, fy + 4, 24, fh - 7, Col{10, 14, 30}, 235);
        fillR(r, cx - 10, fy + 5, 20, 2, FRAME_HI, 170);
        fillR(r, cx - 10, fy + 8, 20, 1, CYAN_HI, 170);
        fillR(r, cx - 10, fy + 11, 20, 1, VIOLET_HI, 150);
        fillR(r, x + 6, fy + 4, 6, fh - 8, ROSE_LO, 200);
        fillR(r, x + w - 12, fy + 4, 6, fh - 8, ROSE_LO, 200);
        for (int k = 0; k < 4; ++k) fillR(r, x + 14 + k * (w - 34) / 3, fy + 6, 2, 2, CYAN_HI, 135);
    }
    // pewter collar ring on top where the crystal is anchored
    ellRingC(r, cx, baseY, 24, 9.5, ROSE_LO, 245, 3.0, 26);
    ellRingC(r, cx, baseY - 1, 24, 9.5, ROSE, 235, 1.8, 26);
    ellRingC(r, cx, baseY - 1, 18, 7.0, ROSE_HI, 160, 1.2, 22);
    // crystal cluster (anchored, full-height, faceted)
    struct Cr { double dx, h, w, tilt; int c; };
    const Cr crs[5] = {
        {0.0, 34.0, 10.0, 0.0, 0},
        {-13.0, 24.0, 8.0, -0.22, 1},
        {13.0, 26.0, 8.4, 0.20, 2},
        {-5.0, 19.0, 7.0, 0.12, 3},
        {7.0, 17.0, 6.4, -0.14, 4}
    };
    for (int k = 4; k >= 0; --k) {
        const Cr& c = crs[k];
        double bx = cx + c.dx, by = baseY - 2;
        double tx = bx + std::sin(c.tilt) * c.h, ty = by - c.h;
        double hw = c.w;
        // faint cool refraction halo (structural solid, not a pickup glow)
        glow(r, (bx + tx) * 0.5, (by + ty) * 0.5, hw * 2.2, (c.c == 2) ? CYAN : VIOLET_HI, 24);
        // left facet (violet-cyan) & right facet (ice-silver), kite shape
        SDL_Point lf[4] = {
            {(int)std::lround(tx), (int)std::lround(ty)},
            {(int)std::lround(bx - hw), (int)std::lround(by - c.h * 0.42)},
            {(int)std::lround(bx - hw * 0.62), (int)std::lround(by)},
            {(int)std::lround(bx), (int)std::lround(by + 4)}
        };
        SDL_Point rf[4] = {
            {(int)std::lround(tx), (int)std::lround(ty)},
            {(int)std::lround(bx + hw), (int)std::lround(by - c.h * 0.42)},
            {(int)std::lround(bx + hw * 0.62), (int)std::lround(by)},
            {(int)std::lround(bx), (int)std::lround(by + 4)}
        };
        polyC(r, lf, 4, mixCol(CYAN, VIOLET, 0.55), 222);
        polyC(r, rf, 4, mixCol(SILVER, VIOLET_HI, 0.42), 222);
        // inner bright facets
        SDL_Point cf[4] = {
            {(int)std::lround(tx + (bx - tx) * 0.14), (int)std::lround(ty + (by - ty) * 0.14)},
            {(int)std::lround(bx - hw * 0.34), (int)std::lround(by - c.h * 0.34)},
            {(int)std::lround(bx - hw * 0.18), (int)std::lround(by - 3)},
            {(int)std::lround(bx + hw * 0.30), (int)std::lround(by - c.h * 0.36)}
        };
        polyC(r, cf, 4, mixCol(CYAN_HI, WHITE, 0.22), 160);
        // ridges & rim light
        lineC(r, tx, ty, bx, by + 4, WHITE, 180);
        lineC(r, tx, ty, bx - hw, by - c.h * 0.42, KEYLIGHT, 175);
        lineC(r, tx, ty, bx + hw, by - c.h * 0.42, SILVER_HI, 175);
        lineC(r, bx - hw, by - c.h * 0.42, bx - hw * 0.62, by, CYAN_HI, 180);
        lineC(r, bx + hw, by - c.h * 0.42, bx + hw * 0.62, by, SILVER_HI, 170);
        lineC(r, bx - hw * 0.62, by, bx, by + 4, VIOLET_HI, 170);
        lineC(r, bx + hw * 0.62, by, bx, by + 4, CYAN_HI, 165);
        // specular streaks
        lineC(r, tx + (bx - tx) * 0.32 - 2, ty + (by - ty) * 0.32, bx - hw * 0.5, by - c.h * 0.55, WHITE, 145);
        // moving prism glint
        double tw = 0.5 + 0.5 * std::sin(anim * 0.055 + idx * 1.3 + k * 1.7);
        if (tw > 0.72 && k < 2) star(r, tx + (bx - tx) * 0.35, ty + (by - ty) * 0.35, 3.4 + 1.8 * tw, CYAN_HI, (int)(66 + 62 * tw));
    }
    // base contact shadow / seam glow (anchors crystal to pedestal, no hover)
    fillR(r, cx - 22, baseY + 1, 44, 1, SHADOW_C, 220);
    glow(r, cx, baseY - 1, 30, CYAN, 26, 0.42);
    glow(r, cx, baseY - 1, 24, VIOLET, 22, 0.42);
}

// 1A ledge gap: collapsed wall gap with a crumbling 3D lip, broken crimson rail,
// abyss starfield. NO gold gem (it is a hazard / dead end, not a pickup).
static inline void drawLedgeGap(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double cx = p.x, w = p.w > 0 ? p.w : 104.0;
    double x0 = cx - w * 0.5, x1 = cx + w * 0.5;
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.1);

    // ---- abyss opening in the wall gap (deep, starfield) ----
    int ix = (int)x0 + 11, iw = (int)w - 22;
    vgrad(r, ix, 56, iw, 32, Col{4, 8, 18}, 255, Col{1, 2, 6}, 255);
    glow(r, cx, 78, 44, CYAN_LO, 62, 0.55);
    glow(r, cx + 14, 82, 34, VIOLET_LO, 58, 0.55);
    glow(r, cx - 16, 86, 26, Col{22, 70, 110}, 44, 0.5);
    for (int k = 0; k < 16; ++k) {
        double gx = ix + 5 + phash01((unsigned)(k * 31 + 7)) * (iw - 10);
        double gy = 60 + phash01((unsigned)(k * 53 + 3)) * 26;
        double tw = 0.5 + 0.5 * std::sin(anim * 0.045 + k * 1.9);
        int sz = (k % 5 == 0) ? 2 : 1;
        fillR(r, (int)gx, (int)gy, sz, sz, (k & 1) ? CYAN_HI : ((k % 3 == 0) ? VIOLET_HI : SILVER_HI), (int)(34 + 130 * tw));
        if (k % 7 == 0) star(r, gx, gy, 3.4 + 1.8 * tw, CYAN_HI, (int)(70 + 100 * tw));
    }
    for (int k = 0; k < 5; ++k) {
        double t = std::fmod(anim * 0.015 + k * 0.2, 1.0);
        double yy = 88 - t * 26;
        glow(r, cx + std::sin(anim * 0.03 + k * 1.7) * 24, yy, 16 + 7 * t, CYAN, (int)((1 - t) * 46), 0.5);
    }
    // inner cliff walls (3D thickness)
    for (int side = 0; side < 2; ++side) {
        int ex = side ? ix + iw - 8 : ix;
        vgrad(r, ex, 56, 8, 32, Col{22, 40, 56}, 255, Col{5, 11, 20}, 255);
        fillR(r, ex + (side ? 7 : 0), 56, 1, 32, KEYLIGHT, 150);
        fillR(r, ex + (side ? 6 : 1), 56, 1, 32, ROSE_LO, 150);
    }

    // ---- crumbling 3D floor lip (ragged notch cut into the walkable plane) ----
    {
        static const double DY[9] = {4, 13, 7, 17, 10, 19, 9, 14, 5};
        SDL_Point lip[16];
        int n = 0;
        lip[n++] = {(int)(x0 + 10), 86};
        for (int k = 0; k < 9; ++k) lip[n++] = {(int)(x0 + 11 + k * (w - 22) / 8.0), (int)(86 + DY[k])};
        lip[n++] = {(int)(x1 - 10), 86};
        lip[n++] = {(int)(x1 - 10), 106};
        lip[n++] = {(int)(x0 + 10), 106};
        if (n > 16) n = 16;
        polyC(r, lip, n, Col{2, 4, 10}, 255);
        // inner void depth
        polyC(r, lip, n, Col{1, 2, 6}, 60);
        for (int k = 0; k < 9; ++k) {
            int lx = (int)(x0 + 11 + k * (w - 22) / 8.0);
            int ly = (int)(86 + DY[k]);
            // 3D lip edge: cool top bevel + crimson hazard edge
            fillR(r, lx - 7, ly - 3, 14, 3, Col{26, 40, 56}, 245);
            fillR(r, lx - 7, ly - 3, 14, 1, KEYLIGHT, 190);
            fillR(r, lx - 7, ly, 14, 2, Col{10, 8, 12}, 230);
            fillR(r, lx - 6, ly, 12, 1, CRIMSON, 220);
            fillR(r, lx - 6, ly + 1, 12, 1, CRIMSON_LO, 230);
            diamond(r, lx, ly + 2, 2.6, 3.0, CRIMSON_HI, 230);
        }
        // bright broken lip corners (stone chunks with 3D top)
        tri(r, x0 + 9, 86, x0 + 26, 86, x0 + 12, 96, Col{40, 58, 76}, 255);
        tri(r, x1 - 9, 86, x1 - 26, 86, x1 - 12, 96, Col{40, 58, 76}, 255);
        lineC(r, x0 + 9, 86, x0 + 12, 96, CRIMSON_HI, 225);
        lineC(r, x1 - 9, 86, x1 - 12, 96, CRIMSON_HI, 225);
        lineC(r, x0 + 9, 86, x0 + 26, 86, KEYLIGHT, 180);
        lineC(r, x1 - 9, 86, x1 - 26, 86, KEYLIGHT, 180);
        // teetering chunks
        tri(r, x0 + 30, 88, x0 + 42, 88, x0 + 37, 98, Col{54, 70, 88}, 245);
        lineC(r, x0 + 30, 88, x0 + 37, 98, CRIMSON, 200);
        tri(r, x1 - 36, 88, x1 - 24, 88, x1 - 29, 97, Col{54, 70, 88}, 245);
        lineC(r, x1 - 36, 88, x1 - 29, 97, CRIMSON, 200);
    }

    // ---- collapsed wall stubs (shattered, not a door arch) ----
    for (int side = 0; side < 2; ++side) {
        double px = side ? x1 - 10 : x0;
        vgrad(r, (int)px, 56, 10, 32, Col{30, 50, 68}, 255, Col{9, 18, 30}, 255);
        fillR(r, (int)px, 56, 2, 32, KEYLIGHT, 165);
        fillR(r, (int)px + (side ? 7 : 0), 56, 3, 32, ROSE_LO, 240);
        fillR(r, (int)px + (side ? 8 : 0), 56, 1, 32, ROSE_HI, 180);
        tri(r, px - 2, 56, px + 12, 56, px + 4, 48, Col{36, 54, 72}, 255);
        lineC(r, px + 4, 48, px + 12, 56, ROSE_HI, 210);
        diamond(r, px + 5, 54, 3.0, 3.4, ROSE, 190);
        // rubble at the foot
        tri(r, px - 4, 86, px + 6, 86, px + 1, 94, Col{52, 68, 86}, 245);
        lineC(r, px - 4, 86, px + 1, 94, KEYLIGHT, 150);
        diamond(r, px + 8, 91, 4.4, 4.8, Col{74, 92, 110}, 240);
        diamond(r, px + 8, 91, 2.2, 2.6, CRIMSON, 220);
        if (!side) { tri(r, px - 2, 56, px + 26, 56, px + 24, 64, Col{26, 44, 62}, 255); lineC(r, px + 24, 64, px + 26, 56, ROSE, 200); }
        else { tri(r, px + 12, 56, px - 16, 56, px - 14, 64, Col{26, 44, 62}, 255); lineC(r, px - 14, 64, px - 16, 56, ROSE, 200); }
    }
    fillR(r, (int)x0 + 10, 56, (int)w - 20, 2, Col{7, 14, 24}, 240);

    // ---- broken crimson hazard rail (snapped posts + ragged chain) ----
    for (int side = 0; side < 2; ++side) {
        double px = side ? x1 - 18 : x0 + 18;
        // snapped post: leaning outward with jagged top
        double lean = side ? 3.0 : -3.0;
        vgrad(r, (int)(px - 3 + lean * 0.3), 72, 6, 16, Col{34, 34, 44}, 255, Col{10, 10, 18}, 255);
        fillR(r, (int)(px - 3 + lean * 0.3), 72, 2, 16, KEYLIGHT, 150);
        fillR(r, (int)(px - 4 + lean * 0.3), 71, 8, 3, CRIMSON, 245);
        diamond(r, px + lean * 0.4, 70, 4.0, 4.4, CRIMSON_HI, 250);
        tri(r, px + lean - 4, 71, px + lean + 4, 71, px + lean + 1, 64, CRIMSON_LO, 245);
        glow(r, px, 72, 12, CRIMSON, (int)(60 + 36 * pulse));
        // warning ribbon
        thickC(r, px + (side ? -6 : 6), 74, px + (side ? -9 : 9) + lean, 86 + 2 * std::sin(anim * 0.07 + side), 2.4, CRIMSON, 235);
        tri(r, px + (side ? -12 : 12), 86, px + (side ? -7 : 7), 82, px + (side ? -8 : 8), 90, CRIMSON_HI, 235);
    }
    {
        // ragged chain: broken in the middle, slack ends hanging into the abyss
        double ax = x0 + 18, bx = x1 - 18, ay = 80;
        for (int half = 0; half < 2; ++half) {
            double px = half ? bx : ax;
            double dir = half ? -1.0 : 1.0;
            for (int k = 1; k <= 6; ++k) {
                double t = k / 6.0;
                double xx = px + dir * t * (w * 0.31);
                double yy = ay + std::sin(t * ch3::PI * 0.8) * 7.0 + t * t * 14.0 + std::sin(anim * 0.04 + t * 5) * 1.0;
                double xp = px + dir * ((k - 1) / 6.0) * (w * 0.31);
                double yp = ay + std::sin(((k - 1) / 6.0) * ch3::PI * 0.8) * 7.0 + ((k - 1) / 6.0) * ((k - 1) / 6.0) * 14.0;
                thickC(r, xp, yp, xx, yy, 2.2, Col{96, 52, 58}, 235);
                lineC(r, xp, yp - 0.6, xx, yy - 0.6, ROSE_HI, 130);
                if (k % 2 == 0) diamond(r, xx, yy, 2.2, 2.8, ROSE, 210);
            }
        }
    }
    // crimson hazard pulses: no gold; hazard X chevrons over the void
    {
        double gy = 91 + 2.0 * std::sin(anim * 0.08);
        for (int k = 0; k < 2; ++k) {
            double ox = (k == 0) ? -11.0 : 11.0;
            chevron(r, cx + ox, gy, 9.0, ch3::PI * 0.5, CRIMSON_HI, (int)(150 + 80 * pulse), 2.2);
        }
        glow(r, cx, gy, 22 + 6 * pulse, CRIMSON, (int)(58 + 40 * pulse), 0.8);
        diamond(r, cx, gy, 4.6 + 1.2 * pulse, 5.8 + 1.4 * pulse, CRIMSON, 240);
        diamond(r, cx, gy, 2.2, 3.0, CRIMSON_HI, 250);
        // dashed red danger line along the lip
        for (int k = 0; k < 7; ++k) {
            double lx = x0 + 26 + k * (w - 52) / 6.0;
            fillR(r, (int)lx - 4, 88, 8, 1, CRIMSON, 150);
            fillR(r, (int)lx - 4, 89, 8, 1, CRIMSON_LO, 170);
        }
    }
    glow(r, cx, 94, 46, CYAN, 36, 0.42);
    for (int k = 0; k < 3; ++k) {
        double t = std::fmod(anim * 0.012 + k * 0.33, 1.0);
        double x = x0 + 26 + k * 24 + std::sin(anim * 0.04 + k * 1.7) * 6;
        double y = 94 - t * 20;
        star(r, x, y, 3.0 * (1 - t * 0.5), CYAN_HI, (int)((1 - t) * 170));
    }
}

// 1B low bridge bollards (PROP_PILLAR at bridge corners) with rail chain to the bridge.
static inline void drawBridgeBollards(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const ch3::Ch3PropDef* bp[4] = {nullptr, nullptr, nullptr, nullptr};
    int n = 0;
    for (size_t i = 0; i < s.rd().props.size() && n < 4; ++i) {
        if (s.rd().props[i].type == ch3::PROP_PILLAR && s.roomId == ch3::R_1B) bp[n++] = &s.rd().props[i];
    }
    if (n == 0) return;
    // low rope chains along the bridge edges between bollards
    for (int side = 0; side < 2; ++side) {
        double ex = side ? 441.0 : 359.0;
        double yA = 238.0, yB = 392.0;
        // posts/rails already part of bridge deck; add sagging chain
        for (int k = 0; k < 3; ++k) {
            double t0 = k / 3.0, t1 = (k + 1) / 3.0;
            double ya = yA + (yB - yA) * t0 + 6, yb = yA + (yB - yA) * t1 + 6;
            thickC(r, ex, ya + 4, ex + (side ? 2 : -2), (ya + yb) * 0.5 + 6, 2.2, Col{100, 92, 92}, 220);
            thickC(r, ex + (side ? 2 : -2), (ya + yb) * 0.5 + 6, ex, yb + 4, 2.2, Col{80, 76, 80}, 210);
            diamond(r, ex, (ya + yb) * 0.5 + 6, 2.6, 3.2, ROSE, 205);
        }
        (void)anim;
    }
    // 3D bollards: stone post + rose-gold cap + cool beacon + chain hook
    for (int i = 0; i < n; ++i) {
        const ch3::Ch3PropDef& p = *bp[i];
        double cx = p.x, cy = p.y;
        // cast shadow to lower-right
        castShadow(r, cx - 9, cy - 8, 18, 22, 9, 11, 88);
        // base + shaft (3D: top + front)
        double bx = cx - 9, by = cy - 8, bw = 18, bh = 22;
        vgrad(r, (int)bx, (int)by, (int)bw, (int)(bh - 8), Col{44, 58, 74}, 255, Col{20, 30, 44}, 255);
        fillR(r, (int)bx, (int)by, (int)bw, 2, Col{64, 76, 92}, 255);
        fillR(r, (int)bx, (int)by, (int)bw, 1, KEYLIGHT, 190);
        fillR(r, (int)bx, (int)by, 2, (int)bh, KEYLIGHT, 110);
        fillR(r, (int)bx + (int)bw - 2, (int)by, 2, (int)bh, RIMWARM, 110);
        // front face
        vgrad(r, (int)bx, (int)(by + bh - 9), (int)bw, 9, Col{24, 34, 48}, 255, Col{7, 11, 19}, 255);
        fillR(r, (int)bx, (int)(by + bh - 9), (int)bw, 1, ROSE, 220);
        fillR(r, (int)bx, (int)(by + bh - 1), (int)bw, 1, ROSE_LO, 220);
        // rose-gold cap + small cool lamp
        ellRingC(r, cx, by + 1, 8.6, 4.6, ROSE_LO, 245, 2.2, 18);
        ellRingC(r, cx, by + 1, 8.6, 4.6, ROSE, 235, 1.4, 18);
        ellRingC(r, cx, by + 1, 5.6, 3.0, ROSE_HI, 170, 1.0, 14);
        double tw = 0.5 + 0.5 * std::sin(anim * 0.07 + i * 1.7);
        glow(r, cx, by + 1, 13, CYAN_HI, (int)(70 + 50 * tw));
        diamond(r, cx, by + 1, 3.4, 3.8, CYAN_HI, 245);
        diamond(r, cx, by + 1, 1.5, 1.7, WHITE, 245);
        // chain rings on the bridge side
        double sideX = (p.x < 400) ? (bx + bw) : bx;
        diamond(r, sideX, by + 12, 3.0, 3.6, SILVER, 230);
    }
}

static inline void drawWallBlock(const Scene& s, const ch3::Ch3Rect& b, int idx) {
    int kind = classifyBlock(s, b);
    double H;
    if (kind == 0) H = std::min(22.0, std::max(13.0, b.h * 0.42));
    else if (kind == 1) H = std::min(20.0, std::max(13.0, b.h * 0.46));
    else if (kind == 2) H = std::min(18.0, std::max(14.0, b.h * 0.38));
    else if (kind == 3) H = 24.0;
    else H = 15.0;
    if (H > b.h * 0.55) H = b.h * 0.55;
    if (H < 4.0) H = 4.0;
    if (kind == 0) drawWallMass(s, b, idx, H);
    else if (kind == 1) drawPedestal3D(s, b, idx, H);
    else if (kind == 2) drawDais3D(s, b, idx, H);
    else if (kind == 3) drawBench3D(s, b, idx, H);
    else drawPrismBlock3D(s, b, idx, H);
}

static inline void drawSolids(const Scene& s) {
    for (size_t i = 0; i < s.rd().solids.size(); ++i) {
        drawWallBlock(s, s.rd().solids[i], (int)i + 1);
    }
}

// ============================================================================
//  5. DOORS — open arch, small-key lock, big-key lock, sealed shutter,
//             one-way mirror seam, ambush/boss seal.
// ============================================================================
struct DoorGeom {
    double cx, cy;
    int side;
    double ex0, ey0, ex1, ey1;   // outer surround
    double ox0, oy0, ox1, oy1;   // opening
    double inx, iny;             // into-room unit vector
    bool horizontal;             // door on N/S wall (opening is horizontal)
};
static inline DoorGeom doorGeom(const ch3::Ch3DoorDef& d) {
    DoorGeom g;
    g.side = d.side;
    g.horizontal = (d.side == ch3::SIDE_N || d.side == ch3::SIDE_S);
    if (d.side == ch3::SIDE_N) {
        g.cx = d.pos; g.cy = 76.0; g.inx = 0; g.iny = 1;
        g.ex0 = d.pos - 44; g.ex1 = d.pos + 44; g.ey0 = 56; g.ey1 = 94;
        g.ox0 = d.pos - 28; g.ox1 = d.pos + 28; g.oy0 = 60; g.oy1 = 90;
    } else if (d.side == ch3::SIDE_S) {
        g.cx = d.pos; g.cy = 544.0; g.inx = 0; g.iny = -1;
        g.ex0 = d.pos - 44; g.ex1 = d.pos + 44; g.ey0 = 526; g.ey1 = 562;
        g.ox0 = d.pos - 28; g.ox1 = d.pos + 28; g.oy0 = 530; g.oy1 = 560;
    } else if (d.side == ch3::SIDE_W) {
        g.cx = 36.0; g.cy = d.pos; g.inx = 1; g.iny = 0;
        g.ex0 = 10; g.ex1 = 68; g.ey0 = d.pos - 44; g.ey1 = d.pos + 44;
        g.ox0 = 14; g.ox1 = 54; g.oy0 = d.pos - 28; g.oy1 = d.pos + 28;
    } else {
        g.cx = 764.0; g.cy = d.pos; g.inx = -1; g.iny = 0;
        g.ex0 = 732; g.ex1 = 790; g.ey0 = d.pos - 44; g.ey1 = d.pos + 44;
        g.ox0 = 746; g.ox1 = 786; g.oy0 = d.pos - 28; g.oy1 = d.pos + 28;
    }
    return g;
}

static inline void doorPillars(const Scene& s, const DoorGeom& g, bool grand, const Col& acc, int glowA) {
    SDL_Renderer* r = s.r;
    double pw = grand ? 13.0 : 10.0;
    for (int side = 0; side < 2; ++side) {
        double px, py, w, h;
        if (g.horizontal) {
            px = side ? g.ox1 : g.ox0 - pw;
            py = g.ey0 + (g.side == ch3::SIDE_N ? 2 : 0);
            w = pw; h = g.ey1 - py;
            if (g.side == ch3::SIDE_S) { py = g.ey0; h = g.ey1 - g.ey0 - 2; }
        } else {
            py = side ? g.oy1 : g.oy0 - pw;
            px = g.ex0 + 2;
            w = g.ex1 - g.ex0 - 4; h = pw;
            if (g.side == ch3::SIDE_W) { px = g.ex0; w = g.ex1 - g.ex0; }
        }
        // body (cold steel; the lock emblem carries the interactive amber signal)
        vgrad(r, (int)px, (int)py, (int)w, (int)h, Col{24, 34, 48}, 255, Col{9, 14, 24}, 255);
        fillR(r, (int)px, (int)py, (int)w, (int)h, acc, 14 + glowA / 4);
        // pewter trim & silver inner edges (no gold studs)
        if (g.horizontal) {
            fillR(r, (int)px, (int)py, (int)w, 1, SILVER_HI, 140);
            fillR(r, (int)px + (side ? 0 : 1), (int)py, 2, (int)h, FRAME, 180);
            fillR(r, (int)px + (side ? (int)w - 2 : 0), (int)py, 2, (int)h, FRAME_LO, 200);
            fillR(r, (int)px + (int)(w * 0.5) - 1, (int)py + 4, 2, (int)h - 8, FRAME_LO, 140);
            diamond(r, px + w * 0.5, py + 10, 2.4, 3.0, FRAME_HI, 185);
            diamond(r, px + w * 0.5, py + h - 10, 2.4, 3.0, FRAME_HI, 185);
        } else {
            fillR(r, (int)px, (int)py, (int)w, 1, SILVER_HI, 130);
            fillR(r, (int)px, (int)py + (int)h - 2, (int)w, 2, FRAME_LO, 200);
            fillR(r, (int)px + (int)w * 0.5 - 1, (int)py + 0, 2, (int)h, FRAME_LO, 130);
            diamond(r, px + 10, py + h * 0.5, 2.4, 3.0, FRAME_HI, 185);
            diamond(r, px + w - 10, py + h * 0.5, 2.4, 3.0, FRAME_HI, 185);
        }
        // capital
        diamond(r, g.horizontal ? px + w * 0.5 : px + 10, g.horizontal ? g.ey0 + 4 : py + h * 0.5, 3.0, 3.4, FRAME_HI, 200);
    }
}

static inline void drawDoor(const Scene& s, const ch3::Ch3DoorDef& d, bool grand) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const ch3::Ch3View& v = *s.v;
    DoorGeom g = doorGeom(d);
    int st = doorStateFor(s, d);
    bool passable = doorOpenFor(s, d);
    Col acc = roomAccent(s.roomId);
    const int lx = (int)std::lround(g.cx), ly = (int)std::lround(g.cy);
    const bool haveKey = (st == 1) ? (v.smallKeys > 0) : (st == 2 ? (v.bigKey != 0) : false);
    const bool crimsonSeal = (s.roomId == ch3::R_1J || s.roomId == ch3::R_2F);

    // ---- arch surround: wall-side lintel + pillars ---------------------------
    // lintel on the wall side
    int archY0, archY1, archX0, archX1;
    if (g.side == ch3::SIDE_N) { archX0 = (int)g.ex0; archX1 = (int)g.ex1; archY0 = 58; archY1 = 66; }
    else if (g.side == ch3::SIDE_S) { archX0 = (int)g.ex0; archX1 = (int)g.ex1; archY0 = 554; archY1 = 562; }
    else if (g.side == ch3::SIDE_W) { archX0 = 12; archX1 = 20; archY0 = (int)g.ey0; archY1 = (int)g.ey1; }
    else { archX0 = 780; archX1 = 788; archY0 = (int)g.ey0; archY1 = (int)g.ey1; }
    if (g.horizontal) {
        vgrad(r, archX0, archY0, archX1 - archX0, archY1 - archY0, Col{26, 36, 50}, 255, Col{9, 14, 24}, 255);
        fillR(r, archX0, archY0, archX1 - archX0, 1, SILVER_HI, 140);
        fillR(r, archX0, archY1 - 1, archX1 - archX0, 1, FRAME, 190);
        // cold filigree scrolls (3; no gold)
        for (int k = 0; k < 3; ++k) {
            int fx = archX0 + 12 + k * (archX1 - archX0 - 24) / 2;
            if (std::abs(fx - lx) < 12) continue;
            ellArc(r, fx, archY1 - 4, 7, 5, ch3::PI, 2.0 * ch3::PI, FRAME, 150, 1.4, 10);
            diamond(r, fx, archY1 - 4, 2.0, 2.4, FRAME_HI, 170);
        }
    } else {
        hgrad(r, archX0, archY0, archX1 - archX0, archY1 - archY0, Col{26, 36, 50}, 255, Col{9, 14, 24}, 255);
        fillR(r, archX0, archY0, 1, archY1 - archY0, SILVER_HI, 140);
        fillR(r, archX1 - 1, archY0, 1, archY1 - archY0, FRAME, 190);
        for (int k = 0; k < 3; ++k) {
            int fy = archY0 + 12 + k * (archY1 - archY0 - 24) / 2;
            if (std::abs(fy - ly) < 12) continue;
            ellArc(r, archX1 - 4, fy, 5, 7, -ch3::PI * 0.5, ch3::PI * 0.5, FRAME, 150, 1.4, 10);
            diamond(r, archX1 - 4, fy, 2.0, 2.4, FRAME_HI, 170);
        }
    }
    doorPillars(s, g, grand, acc, 0);
    // keystone gem on the lintel center
    {
        double kx = g.horizontal ? lx : (g.side == ch3::SIDE_W ? archX1 - 4 : archX0 + 4);
        double ky = g.horizontal ? (g.side == ch3::SIDE_N ? archY0 + 4 : archY1 - 4) : ly;
        // keystone gem colour = door state semantic:
        // open = cyan; key locks = amber (ready) / muted amber (missing key);
        // sealed = cold/violet; one-way = violet; ambush/boss = crimson
        Col gemC = CYAN_HI, gemGlow = CYAN;
        if (st == 1) { gemC = haveKey ? AMBER_HI : AMBER_LO; gemGlow = haveKey ? AMBER : AMBER_LO; }
        else if (st == 2) { gemC = haveKey ? GOLD_HI : AMBER_LO; gemGlow = haveKey ? GOLD : AMBER_LO; }
        else if (st == 3) { gemC = (s.roomId == ch3::R_1B) ? CYAN : mixCol(CYAN, VIOLET_HI, 0.4); gemGlow = VIOLET; }
        else if (st == 4) { gemC = VIOLET_HI; gemGlow = VIOLET; }
        else if (st == 5) { gemC = crimsonSeal ? CRIMSON_HI : VIOLET_HI; gemGlow = crimsonSeal ? CRIMSON : VIOLET; }
        diamond(r, kx, ky, 6.6, 6.6, FRAME_LO, 255);
        diamond(r, kx, ky, 4.8, 4.8, FRAME, 255);
        diamond(r, kx, ky, 2.6, 3.0, gemC, 255);
        glow(r, kx, ky, 12, gemGlow, (passable ? 80 : 48));
        if (grand) {
            // crown finials (cold pewter + ice accent; no gold)
            for (int side = 0; side < 2; ++side) {
                double fx = g.horizontal ? (side ? g.ex1 - 6 : g.ex0 + 6) : g.cx;
                double fy = g.horizontal ? (g.side == ch3::SIDE_N ? archY0 + 3 : archY1 - 3)
                                         : (side ? g.ey1 - 6 : g.ey0 + 6);
                diamond(r, fx, fy, 4.6, 6.0, FRAME, 220);
                diamond(r, fx, fy, 2.0, 2.6, CYAN_HI, 220);
                star(r, fx, fy, 4.4, CYAN_HI, 150);
            }
        }
    }

    // ---- opening -------------------------------------------------------------
    int ox0 = (int)g.ox0, oy0 = (int)g.oy0, ox1 = (int)g.ox1, oy1 = (int)g.oy1, ow = (int)(g.ox1 - g.ox0), oh = (int)(g.oy1 - g.oy0);
    // shared dark backing
    fillR(r, ox0 - 1, oy0 - 1, ow + 2, oh + 2, INK, 235);

    if (st == 0) {
        // ---- open arch: glowing passage + light spill -------------------------
        // interior gradient: deep at wall side -> glowing at room side
        if (g.side == ch3::SIDE_N) vgrad(r, ox0, oy0, ow, oh, Col{4, 12, 20}, 255, Col{26, 92, 104}, 255);
        else if (g.side == ch3::SIDE_S) vgrad(r, ox0, oy0, ow, oh, Col{26, 92, 104}, 255, Col{4, 12, 20}, 255);
        else if (g.side == ch3::SIDE_W) hgrad(r, ox0, oy0, ow, oh, Col{4, 12, 20}, 255, Col{26, 92, 104}, 255);
        else hgrad(r, ox0, oy0, ow, oh, Col{26, 92, 104}, 255, Col{4, 12, 20}, 255);
        // glowing inner light
        glow(r, lx, ly, 32, CYAN, 92, 0.8);
        glow(r, lx, ly, 20, CYAN_HI, 86, 0.8);
        // shimmering light curtain
        for (int k = 0; k < 3; ++k) {
            double ph = std::fmod(anim * 0.03 + k * 0.33, 1.0);
            double a = (int)((0.5 + 0.5 * std::sin(anim * 0.09 + k * 1.9)) * 90);
            if (g.horizontal) {
                int xx = ox0 + 7 + k * (ow - 14) / 2;
                fillR(r, xx, oy0 + 2, 2, oh - 4, CYAN_HI, (int)(a * (1 - 0.4 * ph)));
            } else {
                int yy = oy0 + 7 + k * (oh - 14) / 2;
                fillR(r, ox0 + 2, yy, ow - 4, 2, CYAN_HI, (int)(a * (1 - 0.4 * ph)));
            }
        }
        // threshold steps on the room side
        if (g.side == ch3::SIDE_N) {
            fillR(r, ox0, oy1 - 2, ow, 2, CYAN_HI, 150);
            fillR(r, ox0, oy1 + 2, ow, 1, SILVER_HI, 130);
            fillR(r, ox0, oy1 + 5, ow, 1, FRAME_LO, 130);
        } else if (g.side == ch3::SIDE_S) {
            fillR(r, ox0, oy0, ow, 2, CYAN_HI, 150);
            fillR(r, ox0, oy0 - 3, ow, 1, SILVER_HI, 130);
            fillR(r, ox0, oy0 - 6, ow, 1, FRAME_LO, 130);
        } else if (g.side == ch3::SIDE_W) {
            fillR(r, ox1 - 2, oy0, 2, oh, CYAN_HI, 150);
            fillR(r, ox1 + 2, oy0, 1, oh, SILVER_HI, 130);
            fillR(r, ox1 + 5, oy0, 1, oh, FRAME_LO, 130);
        } else {
            fillR(r, ox0, oy0, 2, oh, CYAN_HI, 150);
            fillR(r, ox0 - 3, oy0, 1, oh, SILVER_HI, 130);
            fillR(r, ox0 - 6, oy0, 1, oh, FRAME_LO, 130);
        }
        // light spill onto the floor
        if (g.horizontal) {
            double yA = g.side == ch3::SIDE_N ? g.oy1 : g.oy0;
            double dir = g.side == ch3::SIDE_N ? 1.0 : -1.0;
            quad(r, ox0, yA, g.ox1, yA, g.ox1 + 26, yA + dir * 52, ox0 - 26, yA + dir * 52, CYAN, 26);
            quad(r, ox0 + 8, yA, g.ox1 - 8, yA, g.ox1 + 6, yA + dir * 34, ox0 - 6, yA + dir * 34, CYAN_HI, 18);
            glow(r, lx, yA + dir * 14, 52, CYAN, 88, 0.5);
            // drifting motes in the spill
            for (int k = 0; k < 3; ++k) {
                double t = std::fmod(anim * 0.014 + k * 0.33, 1.0);
                double mx = lx + std::sin(k * 2.1 + anim * 0.03) * 22;
                double my = yA + dir * (6 + t * 34);
                disc(r, mx, my, 1.6, CYAN_HI, (int)((1 - t) * 180));
            }
        } else {
            double xA = g.side == ch3::SIDE_W ? g.ox1 : g.ox0;
            double dir = g.side == ch3::SIDE_W ? 1.0 : -1.0;
            quad(r, xA, oy0, xA, oy1, xA + dir * 52, oy1 + 26, xA + dir * 52, oy0 - 26, CYAN, 26);
            quad(r, xA, oy0 + 8, xA, oy1 - 8, xA + dir * 34, oy1 - 6, xA + dir * 34, oy0 + 6, CYAN_HI, 18);
            glow(r, xA + dir * 14, ly, 52, CYAN, 88, 0.5);
            for (int k = 0; k < 3; ++k) {
                double t = std::fmod(anim * 0.014 + k * 0.33, 1.0);
                double my = ly + std::sin(k * 2.1 + anim * 0.03) * 22;
                double mx = xA + dir * (6 + t * 34);
                disc(r, mx, my, 1.6, CYAN_HI, (int)((1 - t) * 180));
            }
        }
        // passable chevrons
        for (int k = 0; k < 2; ++k) {
            double d0 = 14 + k * 14;
            chevron(r, lx + g.inx * d0, ly + g.iny * d0, 10.0, std::atan2(g.iny, g.inx), CYAN_HI, 170 - k * 50, 2.0);
        }
        // arch inner edge highlight
        fillR(r, ox0 - 1, oy0 - 1, ow + 2, 1, FRAME, 195);
        fillR(r, ox0 - 1, oy0 + oh, ow + 2, 1, FRAME_LO, 190);
        fillR(r, ox0 - 1, oy0 - 1, 1, oh + 2, FRAME, 155);
        fillR(r, ox0 + ow, oy0 - 1, 1, oh + 2, FRAME, 155);
        return;
    }

    // ---- closed / sealed states -------------------------------------------------
    // base double-door / mirror shutter surface
    if (g.horizontal) {
        // two leaves split at center
        int half = ow / 2;
        for (int leaf = 0; leaf < 2; ++leaf) {
            int px = leaf ? ox0 + half : ox0;
            int w = leaf ? ow - half : half;
            vgrad(r, px, oy0, w, oh, Col{22, 38, 56}, 255, Col{8, 16, 28}, 255);
            // diagonal sheen
            quad(r, px + 1, oy0 + oh * 0.5, px + w * 0.7, oy0 + 2, px + w * 0.95, oy0 + 2, px + w * 0.35, oy0 + oh - 2, SILVER_HI, 16);
            fillR(r, px, oy0, w, 1, SILVER_LO, 120);
            fillR(r, px, oy0 + oh - 1, w, 1, FRAME_LO, 165);
            // cold filigree on the leaf (lock emblem below carries amber)
            if (w > 20 && oh > 20) {
                ellArc(r, px + w * 0.5, oy0 + oh * 0.28, w * 0.30, oh * 0.18, ch3::PI, 2.0 * ch3::PI, FRAME, 120, 1.4, 12);
                ellArc(r, px + w * 0.5, oy0 + oh * 0.78, w * 0.30, oh * 0.16, 0.0, ch3::PI, FRAME, 100, 1.3, 12);
                diamond(r, px + w * 0.5, oy0 + oh * 0.55, 3.2, 4.0, FRAME_HI, 150);
            }
        }
        // center seam
        fillR(r, ox0 + half - 1, oy0, 2, oh, FRAME, 200);
        fillR(r, ox0 + half, oy0, 1, oh, FRAME_HI, 135);
    } else {
        int half = oh / 2;
        for (int leaf = 0; leaf < 2; ++leaf) {
            int py = leaf ? oy0 + half : oy0;
            int h = leaf ? oh - half : half;
            hgrad(r, ox0, py, ow, h, Col{22, 38, 56}, 255, Col{8, 16, 28}, 255);
            quad(r, ox0 + 2, py + h * 0.4, ox0 + ow - 2, py + h * 0.2, ox0 + ow - 2, py + h * 0.55, ox0 + 2, py + h * 0.8, SILVER_HI, 14);
            fillR(r, ox0, py, 1, h, SILVER_LO, 120);
            fillR(r, ox0 + ow - 1, py, 1, h, FRAME_LO, 165);
            if (h > 20 && ow > 20) {
                ellArc(r, ox0 + ow * 0.26, py + h * 0.5, ow * 0.16, h * 0.32, ch3::PI * 0.5, ch3::PI * 1.5, FRAME, 112, 1.3, 10);
                ellArc(r, ox0 + ow * 0.78, py + h * 0.5, ow * 0.16, h * 0.32, -ch3::PI * 0.5, ch3::PI * 0.5, FRAME, 102, 1.3, 10);
                diamond(r, ox0 + ow * 0.55, py + h * 0.5, 3.0, 3.8, FRAME_HI, 145);
            }
        }
        fillR(r, ox0, oy0 + half - 1, ow, 2, FRAME, 200);
        fillR(r, ox0, oy0 + half, ow, 1, FRAME_HI, 130);
    }

    // per-state emblem / seal / lock
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.11);
    if (st == 1) {
        // small-key lock: AMBER lock plate + keyhole + small-key icon (interactive lock;
        // brighter/pulsing when the key is held, muted amber when missing)
        glow(r, lx, ly, 26, haveKey ? AMBER : AMBER_LO, (int)(haveKey ? 60 + 64 * pulse : 26));
        ellRing(r, lx, ly, 14, 14, FRAME_LO, 240, 3.0, 24);
        ellRing(r, lx, ly, 12, 12, haveKey ? AMBER : AMBER_LO, 255, 2.0, 24);
        disc(r, lx, ly, 10.5, Col{30, 24, 18}, 255);
        ellRing(r, lx, ly, 10.5, 10.5, haveKey ? AMBER_HI : GOLD_LO, 170, 1.2, 22);
        keyhole(r, lx, ly - 1, 7.5, haveKey ? AMBER_HI : AMBER, 245);
        if (haveKey) {
            double rr = 15 + 3 * std::sin(anim * 0.14);
            ringC(r, lx, ly, rr, AMBER, (int)(100 + 90 * pulse), 28);
            keyhole(r, lx, ly - 1, 7.5, WHITE, 200);
        }
        drawSmallKeyIcon(r, lx, ly - 17, 0.8, true, 210, 0.2);
    } else if (st == 2) {
        // big-key lock: GOLD/AMBER diamond plate, crown spikes, big keyhole
        glow(r, lx, ly, 32, haveKey ? GOLD : AMBER_LO, (int)(haveKey ? 80 + 80 * pulse : 28));
        for (int k = 0; k < 8; ++k) {
            double a = k * ch3::PI * 0.25 + (k & 1 ? 0.2 : 0.0);
            double r0 = 15, r1 = (k & 1) ? 19.0 : 23.0;
            thickC(r, lx + std::cos(a) * r0, ly + std::sin(a) * r0, lx + std::cos(a) * r1, ly + std::sin(a) * r1, 2.2, haveKey ? GOLD : GOLD_LO, 210);
        }
        diamond(r, lx, ly, 15, 17, GOLD_LO, 255);
        diamond(r, lx, ly, 12.5, 14.5, haveKey ? GOLD : AMBER_LO, 255);
        diamond(r, lx, ly, 9.5, 11.5, Col{26, 20, 16}, 255);
        ellRing(r, lx, ly, 9.5, 11.5, haveKey ? GOLD_HI : GOLD, 220, 1.6, 22);
        keyhole(r, lx, ly - 1, 9.0, haveKey ? GOLD_HI : AMBER, 250);
        if (haveKey) {
            double rr = 18 + 3.5 * std::sin(anim * 0.13);
            ringC(r, lx, ly, rr, GOLD_HI, (int)(100 + 100 * pulse), 28);
            keyhole(r, lx, ly - 1, 9.0, WHITE, 230);
        }
        drawBigKeyIcon(r, lx, ly - 22, 0.72, true, 215, 0.25);
    } else if (st == 4) {
        // one-way mirror seam: violet mirror language (violet seam + into-room arrow)
        // overwrite with mirror surface
        if (g.horizontal) {
            hgrad(r, ox0, oy0, ow, oh, Col{86, 122, 162}, 255, Col{38, 60, 100}, 255);
            quad(r, ox0 + 2, oy0 + oh * 0.72, ox0 + ow * 0.55, oy0 + 2, ox0 + ow * 0.8, oy0 + 2, ox0 + ow * 0.3, oy0 + oh * 0.86, WHITE, 60);
            quad(r, ox0 + ow * 0.52, oy0 + oh - 2, ox0 + ow * 0.84, oy0 + 5, ox0 + ow * 0.95, oy0 + 5, ox0 + ow * 0.68, oy0 + oh - 2, VIOLET_HI, 46);
            fillR(r, ox0 + ow / 2, oy0, 2, oh, SILVER_HI, 230);
            fillR(r, ox0 + ow / 2 - 2, oy0, 1, oh, CYAN_HI, 150);
            fillR(r, ox0 + ow / 2 + 2, oy0, 1, oh, VIOLET_HI, 150);
            // moving shimmer
            double sx = ox0 + 4 + std::fmod(anim * 0.9, (double)ow - 8);
            fillR(r, (int)sx, oy0 + 2, 3, oh - 4, WHITE, 90);
        } else {
            vgrad(r, ox0, oy0, ow, oh, Col{86, 122, 162}, 255, Col{38, 60, 100}, 255);
            quad(r, ox0 + ow * 0.7, oy0 + 2, ox0 + ow - 2, oy0 + oh * 0.55, ox0 + ow - 2, oy0 + oh * 0.8, ox0 + ow * 0.3, oy0 + oh - 2, WHITE, 60);
            quad(r, ox0 + 2, oy0 + oh * 0.5, ox0 + ow * 0.55, oy0 + 5, ox0 + ow * 0.78, oy0 + 5, ox0 + ow * 0.25, oy0 + oh - 3, VIOLET_HI, 44);
            fillR(r, ox0, oy0 + oh / 2, ow, 2, SILVER_HI, 230);
            fillR(r, ox0, oy0 + oh / 2 - 2, ow, 1, CYAN_HI, 150);
            fillR(r, ox0, oy0 + oh / 2 + 2, ow, 1, VIOLET_HI, 150);
            double sy = oy0 + 4 + std::fmod(anim * 0.9, (double)oh - 8);
            fillR(r, ox0 + 2, (int)sy, ow - 4, 3, WHITE, 90);
        }
        // arrow pointing into the room
        for (int k = 0; k < 2; ++k) {
            double d0 = 10 + k * 12;
            chevron(r, lx + g.inx * d0, ly + g.iny * d0, 12.0, std::atan2(g.iny, g.inx), VIOLET_HI, 210 - k * 60, 2.4);
        }
        star(r, lx + g.inx * 6, ly + g.iny * 6, 8.0 + 2.0 * pulse, WHITE, (int)(140 + 80 * pulse));
        glow(r, lx, ly, 26, VIOLET_HI, 64);
    } else if (st == 5) {
        // ambush / boss seal: spiked gate + violet/crimson energy lattice
        bool crimson = crimsonSeal;
        Col e1 = crimson ? CRIMSON_HI : VIOLET_HI;
        Col e2 = crimson ? CRIMSON : VIOLET;
        // dark backing with bars
        if (g.horizontal) {
            for (int k = 0; k < 4; ++k) {
                int bx = ox0 + 6 + k * (ow - 12) / 3;
                fillR(r, bx - 2, oy0 + 1, 4, oh - 2, Col{24, 26, 38}, 255);
                fillR(r, bx - 2, oy0 + 1, 1, oh - 2, FRAME, 160);
                diamond(r, bx, oy0 + 4, 2.8, 3.2, FRAME_HI, 200);
                diamond(r, bx, oy0 + oh - 4, 2.8, 3.2, FRAME_HI, 200);
            }
            // energy bars
            for (int k = 0; k < 5; ++k) {
                double yy = oy0 + 8 + k * (oh - 16) / 4.0;
                double ph = std::fmod(anim * 0.05 + k * 0.2, 1.0);
                addLine(r, ox0 + 2 + ph * (ow - 4), yy, ox0 + ow - 2 - (1 - ph) * (ow - 4) * 0.0, yy, e1, (int)(130 + 80 * std::sin(anim * 0.2 + k)), 2.0);
            }
            for (int k = 0; k < 3; ++k) {
                double xx = ox0 + 8 + k * (ow - 16) / 2.0;
                int a = (int)(120 + 90 * std::sin(anim * 0.16 + k * 1.4));
                thickC(r, xx, oy0 + 3, xx + std::sin(anim * 0.1 + k) * 4, oy0 + oh - 3, 2.0, e1, a);
            }
            // diagonal chains
            thickC(r, ox0 + 2, oy0 + 2, ox0 + ow - 2, oy0 + oh - 2, 2.0, FRAME_LO, 210);
            thickC(r, ox0 + ow - 2, oy0 + 2, ox0 + 2, oy0 + oh - 2, 2.0, FRAME_LO, 210);
        } else {
            for (int k = 0; k < 4; ++k) {
                int by = oy0 + 6 + k * (oh - 12) / 3;
                fillR(r, ox0 + 1, by - 2, ow - 2, 4, Col{24, 26, 38}, 255);
                fillR(r, ox0 + 1, by - 2, ow - 2, 1, FRAME, 160);
                diamond(r, ox0 + 4, by, 2.8, 3.2, FRAME_HI, 200);
                diamond(r, ox0 + ow - 4, by, 2.8, 3.2, FRAME_HI, 200);
            }
            for (int k = 0; k < 5; ++k) {
                double xx = ox0 + 8 + k * (ow - 16) / 4.0;
                addLine(r, xx, oy0 + 2, xx + std::sin(anim * 0.14 + k) * 4, oy0 + oh - 2, e1, (int)(130 + 80 * std::sin(anim * 0.2 + k)), 2.0);
            }
            for (int k = 0; k < 3; ++k) {
                double yy = oy0 + 8 + k * (oh - 16) / 2.0;
                thickC(r, ox0 + 3, yy, ox0 + ow - 3, yy + std::sin(anim * 0.1 + k) * 4, 2.0, e1, (int)(120 + 90 * std::sin(anim * 0.16 + k * 1.4)));
            }
            thickC(r, ox0 + 2, oy0 + 2, ox0 + ow - 2, oy0 + oh - 2, 2.0, FRAME_LO, 210);
            thickC(r, ox0 + ow - 2, oy0 + 2, ox0 + 2, oy0 + oh - 2, 2.0, FRAME_LO, 210);
        }
        // central seal ring
        glow(r, lx, ly, 30, e2, (int)(80 + 50 * pulse));
        ellRing(r, lx, ly, 15, 15, e1, (int)(210 + 40 * pulse), 2.6, 26);
        ellRing(r, lx, ly, 11, 11, FRAME, 210, 1.8, 22);
        disc(r, lx, ly, 8.5, Col{20, 14, 26}, 250);
        eyeGlyph(r, lx, ly, 7.0, 4.6, e1, (crimson ? CRIMSON_HI : VIOLET_HI), 235);
        for (int k = 0; k < 4; ++k) {
            double a = anim * 0.05 + k * (ch3::PI * 0.5);
            star(r, lx + std::cos(a) * 19, ly + std::sin(a) * 19, 4.0 + 1.5 * pulse, e1, (int)(150 + 80 * pulse));
        }
    } else {
        // st == 3: sealed mirror shutter with rune lock
        // cold/violet seal language; 1J seal is violet, 2D/2F danger-adjacent seals crimson
        Col rc = (s.roomId == ch3::R_1B) ? CYAN
               : ((s.roomId == ch3::R_1J) ? VIOLET
               : ((s.roomId == ch3::R_2D) ? CRIMSON : mixCol(CYAN, VIOLET_HI, 0.42)));
        // moving sheen across the shutter
        double sp = std::fmod(anim * 0.012, 1.0);
        if (g.horizontal) {
            int sx = ox0 + (int)(sp * (ow + 20)) - 10;
            quad(r, sx, oy0 + 1, sx + 12, oy0 + 1, sx + 4, (int)g.oy1, sx - 8, (int)g.oy1, SILVER_HI, 40);
        } else {
            int sy = oy0 + (int)(sp * (oh + 20)) - 10;
            quad(r, ox0 + 1, sy, ox0 + 1, sy + 10, (int)g.ox1, sy + 2, (int)g.ox1, sy - 8, SILVER_HI, 36);
        }
        glow(r, lx, ly, 28, rc, (int)(55 + 35 * pulse));
        ellRing(r, lx, ly, 14, 14, SILVER_LO, 250, 3.0, 24);
        ellRing(r, lx, ly, 12, 12, SILVER, 255, 2.0, 24);
        disc(r, lx, ly, 10.0, Col{18, 30, 44}, 255);
        ellRing(r, lx, ly, 10.0, 10.0, rc, (int)(170 + 70 * pulse), 1.6, 22);
        eyeGlyph(r, lx, ly, 7.6, 5.0, rc, rc, 235);
        // seal spikes
        for (int k = 0; k < 4; ++k) {
            double a = k * ch3::PI * 0.5 + ch3::PI * 0.25;
            diamond(r, lx + std::cos(a) * 17, ly + std::sin(a) * 17, 2.8, 3.4, FRAME, 200);
        }
    }

    // ---- arch inner edge + label ------------------------------------------------
    fillR(r, ox0 - 1, oy0 - 1, ow + 2, 1, FRAME, 195);
    fillR(r, ox0 - 1, oy0 + oh, ow + 2, 1, FRAME_LO, 190);
    fillR(r, ox0 - 1, oy0 - 1, 1, oh + 2, FRAME, 155);
    fillR(r, ox0 + ow, oy0 - 1, 1, oh + 2, FRAME, 155);

    const char* lbl = nullptr;
    Col lc = SILVER_HI;
    switch (st) {
        case 1: lbl = "SMALL KEY"; lc = haveKey ? AMBER_HI : AMBER_LO; break;
        case 2: lbl = "BIG KEY"; lc = haveKey ? GOLD_HI : AMBER_LO; break;
        case 3: lbl = "SEALED"; lc = mixCol(CYAN, VIOLET_HI, 0.3); break;
        case 4: lbl = "ONE-WAY"; lc = VIOLET_HI; break;
        case 5: lbl = "SEALED"; lc = crimsonSeal ? CRIMSON_HI : VIOLET_HI; break;
        default: break;
    }
    if (lbl) {
        double tx, ty;
        if (g.side == ch3::SIDE_N) { tx = g.cx; ty = 99; }
        else if (g.side == ch3::SIDE_S) { tx = g.cx; ty = 514; }
        else { tx = g.cx; ty = g.cy + 20; }
        if (g.side == ch3::SIDE_W) tx = 60; else if (g.side == ch3::SIDE_E) tx = 740;
        int tw = textW(lbl, 1);
        int bx = (int)tx - tw / 2 - 6;
        int byy = (int)ty - 4;
        // keep label on-screen
        if (bx < 2) bx = 2;
        if (bx + tw + 12 > 798) bx = 798 - tw - 12;
        fillR(r, bx, byy, tw + 12, 13, Col{6, 10, 18}, 205);
        fillR(r, bx, byy, tw + 12, 1, lc, 150);
        fillR(r, bx, byy + 12, tw + 12, 1, lc, 80);
        text(r, *s.font, lbl, bx + 6, byy + 3, 1, lc, 240, true);
    }
}

static inline void drawDoors(const Scene& s) {
    for (size_t i = 0; i < s.rd().doors.size(); ++i) {
        const ch3::Ch3DoorDef& d = s.rd().doors[i];
        bool grand = false;
        for (size_t j = 0; j < s.rd().props.size(); ++j) {
            const ch3::Ch3PropDef& p = s.rd().props[j];
            if (p.type == ch3::PROP_ARCH && d.side == ch3::SIDE_N && std::fabs(p.x - d.pos) < 22.0) { grand = true; break; }
        }
        drawDoor(s, d, grand);
    }
}

// ============================================================================
//  6. PORTAL MIRRORS, WALL MIRRORS, BANNERS
// ============================================================================
static inline const ch3::Ch3DoorDef* portalDoorFor(const Scene& s, const ch3::Ch3PropDef& p) {
    if (p.type != ch3::PROP_MIRROR_PANEL) return nullptr;
    for (size_t i = 0; i < s.rd().doors.size(); ++i) {
        const ch3::Ch3DoorDef& d = s.rd().doors[i];
        if (d.side == ch3::SIDE_N && std::fabs(d.pos - p.x) < 24.0) {
            if (p.y - p.h * 0.5 < 172.0) return &d;
        }
    }
    return nullptr;
}

// Walk-through mirror veil placed in front of a north door (1D/1J/1N/2D/2E).
static inline void drawPortalMirrors(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        const ch3::Ch3DoorDef* pd = portalDoorFor(s, p);
        if (!pd) continue;
        double cx = pd->pos;
        double top = 92.0;
        double bottom = p.y + p.h * 0.5 + 2.0;
        if (bottom < 152.0) bottom = 152.0;
        if (bottom > 186.0) bottom = 186.0;
        double hw = 29.0;
        // ---- shimmering glass veil over the corridor ----
        vgrad(r, (int)(cx - hw), (int)top, (int)(hw * 2), (int)(bottom - top), Col{86, 156, 180}, 58, Col{48, 110, 140}, 28);
        for (int k = 0; k < 3; ++k) {
            double ph = std::fmod(anim * 0.013 + k * 0.33, 1.0);
            int yy = (int)(top + 6 + ph * (bottom - top - 16));
            fillR(r, (int)(cx - hw + 3), yy, (int)(hw * 2 - 6), 2, WHITE, (int)(34 + 22 * std::sin(anim * 0.06 + k * 1.7)));
        }
        for (int k = 0; k < 4; ++k) {
            double x = cx - hw + 8 + k * (hw * 2 - 16) / 3.0 + std::sin(anim * 0.035 + k * 1.5) * 3.0;
            for (int yy = (int)top + 4; yy < (int)bottom - 4; yy += 6) {
                fillR(r, (int)x, yy, 1, 4, CYAN_HI, 40 + 26 * (int)(0.5 + 0.5 * std::sin(anim * 0.05 + k + yy * 0.06)));
            }
        }
        // floating prismatic sparks on the veil (3, cold)
        for (int k = 0; k < 3; ++k) {
            double ph = std::fmod(anim * 0.008 + k * 0.167 + i * 0.1, 1.0);
            double x = cx + (phash01((unsigned)(k * 17 + i * 7 + 3)) - 0.5) * (hw * 2 - 12);
            double y = top + 12 + ph * (bottom - top - 24) + std::sin(anim * 0.05 + k * 2.1) * 4;
            double tw = 0.5 + 0.5 * std::sin(anim * 0.11 + k * 1.7);
            star(r, x, y, 2.8 + 2.0 * tw, (k & 1) ? CYAN_HI : VIOLET_HI, (int)(56 + 96 * tw));
        }
        // ---- cold pewter/ice frame: posts + bottom bar + crown (no gold) ----
        for (int side = 0; side < 2; ++side) {
            double px = side ? cx + hw : cx - hw - 6;
            vgrad(r, (int)px, (int)top - 4, 6, (int)(bottom - top + 10), Col{42, 54, 70}, 255, Col{18, 24, 36}, 255);
            fillR(r, (int)px, (int)top - 4, 2, (int)(bottom - top + 10), FRAME, 220);
            fillR(r, (int)px + 1, (int)top - 4, 1, (int)(bottom - top + 10), FRAME_HI, 140);
            fillR(r, (int)px + 4, (int)top - 4, 1, (int)(bottom - top + 10), FRAME_LO, 180);
            // base foot + capital
            fillR(r, (int)px - 2, (int)bottom + 2, 10, 5, FRAME_LO, 255);
            fillR(r, (int)px - 2, (int)bottom + 2, 10, 2, FRAME, 220);
            diamond(r, px + 3, top - 5, 4.6, 5.2, FRAME_HI, 225);
            glow(r, px + 3, top - 5, 9, CYAN, 44);
            for (int k = 1; k <= 2; ++k) {
                diamond(r, px + 3, top + (bottom - top) * k / 3.0, 2.4, 3.0, FRAME_HI, 185);
            }
            double tw = 0.5 + 0.5 * std::sin(anim * 0.08 + side);
            if (tw > 0.64) star(r, px + 3, top + (bottom - top) * 0.5, 3.4 + 1.4 * tw, CYAN_HI, (int)(70 + 70 * tw));
        }
        // bottom bar
        vgrad(r, (int)(cx - hw - 6), (int)bottom + 2, (int)(hw * 2 + 12), 6, Col{42, 52, 68}, 255, Col{16, 22, 34}, 255);
        fillR(r, (int)(cx - hw - 6), (int)bottom + 2, (int)(hw * 2 + 12), 1, FRAME, 210);
        fillR(r, (int)(cx - hw - 6), (int)bottom + 7, (int)(hw * 2 + 12), 1, FRAME_LO, 205);
        diamond(r, cx, bottom + 5, 5.4, 4.0, CYAN_HI, 220);
        glow(r, cx, bottom + 5, 12, CYAN, 44);
        // top lintel joining the door arch
        fillR(r, (int)(cx - hw - 6), (int)top - 4, (int)(hw * 2 + 12), 3, FRAME_LO, 225);
        fillR(r, (int)(cx - hw - 6), (int)top - 4, (int)(hw * 2 + 12), 1, FRAME_HI, 165);
    }
}

static inline void drawBanner(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double w = p.w > 0 ? p.w : 36.0, h = p.h > 0 ? p.h : 66.0;
    double top = (p.y - h * 0.5 < 146.0) ? 84.0 : p.y - h * 0.5;
    double x0 = p.x - w * 0.5;
    double sway = std::sin(anim * 0.032 + p.x * 0.021) * 2.0 + std::sin(anim * 0.055 + p.y * 0.03) * 1.1;
    // Banner cloth = cold heraldry (deep steel / teal / violet / crimson); no gold trim.
    Col c1 = Col{54, 66, 88}, c2 = Col{24, 32, 50}, trim = FRAME, emb = SILVER_HI;
    switch (p.variant % 6) {
        case 0: c1 = Col{40, 58, 84}; c2 = Col{17, 27, 46}; trim = FRAME; emb = CYAN_HI; break;
        case 1: c1 = Col{20, 86, 94}; c2 = Col{10, 44, 52}; trim = CYAN; emb = CYAN_HI; break;
        case 2: c1 = Col{64, 46, 110}; c2 = Col{30, 20, 58}; trim = VIOLET_HI; emb = VIOLET_HI; break;
        case 3: c1 = Col{48, 60, 82}; c2 = Col{22, 28, 44}; trim = FRAME_HI; emb = SILVER_HI; break;
        case 4: c1 = Col{104, 28, 40}; c2 = Col{50, 14, 24}; trim = CRIMSON_HI; emb = CRIMSON_HI; break;
        default: c1 = Col{54, 66, 88}; c2 = Col{24, 32, 50}; trim = SILVER; emb = WHITE; break;
    }
    // shadow behind
    fillR(r, (int)x0 + 2, (int)top + 4, (int)w, (int)h, INK, 110);
    // rod (cold pewter)
    fillR(r, (int)(x0 - 6), (int)top, (int)(w + 12), 4, FRAME_LO, 255);
    fillR(r, (int)(x0 - 6), (int)top, (int)(w + 12), 1, FRAME_HI, 200);
    diamond(r, x0 - 7, top + 2, 3.6, 4.0, FRAME_HI, 220);
    diamond(r, x0 + w + 7, top + 2, 3.6, 4.0, FRAME_HI, 220);
    // fabric body (with sway and swallow-tail hem)
    {
        double bx0 = x0 + sway * 0.4, bx1 = x0 + w + sway * 0.4;
        double by1 = top + h;
        double midx = (bx0 + bx1) * 0.5 + sway;
        SDL_Point pts[8] = {
            {(int)bx0, (int)(top + 4)}, {(int)bx1, (int)(top + 4)},
            {(int)(bx1 + sway * 0.7), (int)(by1 - 6)},
            {(int)(bx1 - w * 0.16 + sway), (int)(by1)},
            {(int)midx, (int)(by1 - 7)},
            {(int)(bx0 + w * 0.16 + sway), (int)(by1)},
            {(int)(bx0 + sway * 0.7), (int)(by1 - 6)},
            {(int)bx0, (int)(top + 4)}
        };
        polyC(r, pts, 7, c2, 250);
        // inner cloth
        SDL_Point in[8] = {
            {(int)(bx0 + 3), (int)(top + 5)}, {(int)(bx1 - 3), (int)(top + 5)},
            {(int)(bx1 - 3 + sway * 0.6), (int)(by1 - 8)},
            {(int)(bx1 - w * 0.2 + sway), (int)(by1 - 2)},
            {(int)midx, (int)(by1 - 9)},
            {(int)(bx0 + w * 0.2 + sway), (int)(by1 - 2)},
            {(int)(bx0 + 3 + sway * 0.6), (int)(by1 - 8)},
            {(int)(bx0 + 3), (int)(top + 5)}
        };
        polyC(r, in, 7, c1, 250);
        // folds
        for (int k = 1; k <= 3; ++k) {
            double fx = bx0 + w * k / 4.0 + sway * 0.5;
            lineC(r, fx, top + 6, fx + sway * 0.4, by1 - 8, c2, 160);
            lineC(r, fx + 2, top + 8, fx + 2 + sway * 0.4, by1 - 10, ROSE_HI, 42);
        }
        // trim edges
        lineC(r, bx0 + 1, top + 5, bx0 + 1 + sway * 0.7, by1 - 8, trim, 200);
        lineC(r, bx1 - 1, top + 5, bx1 - 1 + sway * 0.7, by1 - 8, trim, 200);
        fillR(r, (int)(bx0 + 1), (int)(top + 4), (int)(w - 2), 2, trim, 210);
        // emblem: mirror eye / diamond
        double ex = midx, ey = top + 4 + h * 0.36;
        ellRing(r, ex, ey, w * 0.24, w * 0.24, emb, 220, 1.8, 22);
        ellRing(r, ex, ey, w * 0.15, w * 0.15, trim, 190, 1.0, 16);
        diamond(r, ex, ey, w * 0.10, w * 0.14, emb, 235);
        diamond(r, ex, ey, w * 0.04, w * 0.06, WHITE, 220);
        // lower chevrons
        for (int k = 0; k < 2; ++k) {
            double cy2 = top + h * 0.62 + k * 9;
            chevron(r, ex, cy2, 9.0, ch3::PI * 0.5, trim, 170 - k * 50, 1.6);
        }
        // tassels (cold)
        for (int side = 0; side < 2; ++side) {
            double tx = side ? bx1 - w * 0.16 + sway : bx0 + w * 0.16 + sway;
            double ty = by1 - 2;
            lineC(r, tx, ty, tx + sway * 0.3, ty + 9, trim, 220);
            diamond(r, tx + sway * 0.3, ty + 10, 2.2, 3.0, trim, 220);
        }
    }
}

// ---- walkable floor mirror pools, wall mirror stage, suspended displays ----
static inline void drawFloorMirrorPools(const Scene& s) {
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        if (isFloorMirrorPool(s, p)) drawFloorMirrorPool(s, p);
    }
}

// Wall stage (drawn after proscenium, before solids): recessed north-wall mirrors
// and wall-attached pilasters (1H). Walkable/ethereal props never get shadows here.
static inline void drawWallStage(const Scene& s) {
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        if (isWallMirrorProp(p) && !isPortalMirrorProp(s, p)) {
            drawWallMirrorPane(s, p.x, std::max(84.0, p.w + 10.0), p.variant);
        }
    }
    // wall-attached pilasters (1H moved PROP_PILLAR to wall line 150/650,112)
    if (s.roomId == ch3::R_1H) {
        for (size_t i = 0; i < s.rd().props.size(); ++i) {
            const ch3::Ch3PropDef& p = s.rd().props[i];
            if (p.type == ch3::PROP_PILLAR && p.y < 150.0) drawWallPilaster(s, p.x);
        }
    }
}

// Banners (hanging cloth) — drawn after solids/doors.
static inline void drawWallProps(const Scene& s) {
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        if (p.type == ch3::PROP_BANNER) drawBanner(s, p);
    }
}

// Suspended glass reliquary on ceiling chains (PROP_DISPLAY) — overhead layer.
// Ground only gets a faint light pool + soft shadow spot; never a floor obstacle.
static inline void drawSuspendedDisplay(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    int idx = (int)(&p - &s.rd().props[0]);
    double bob = std::sin(anim * 0.032 + idx * 1.3) * 2.6;
    double sway = std::sin(anim * 0.026 + idx * 0.9) * 2.2;
    double cx = p.x + sway, cy = p.y + bob;
    double w = p.w > 0 ? p.w : 48.0, h = p.h > 0 ? p.h : 68.0;
    // ground light pool + faint shadow spot (shows it hangs above the floor)
    lightPool(r, p.x, p.y + 22, 32, 13, CYAN, 26);
    ellipseC(r, p.x + 5, p.y + 24, 14, 5.0, SHADOW_C, 46);
    // chain from the cornice down to the case
    {
        double topY = 58.0;
        double botY = cy - h * 0.5 - 4;
        double prevX = p.x, prevY = topY;
        for (double t = 0.1; t <= 1.001; t += 0.1) {
            double nx = p.x + sway * t * t;
            double ny = topY + (botY - topY) * t;
            thickC(r, prevX, prevY, nx, ny, 2.2, Col{74, 86, 104}, 235);
            lineC(r, prevX, prevY, nx, ny, SILVER_HI, 110);
            int k = (int)(t * 10);
            if (k % 2 == 0) diamond(r, nx, ny, 2.4, 3.0, SILVER, 210);
            prevX = nx; prevY = ny;
        }
        // hanging hook (cold pewter)
        ellRingC(r, cx, cy - h * 0.5 - 5, 5, 5, FRAME, 225, 1.8, 14);
        diamond(r, cx, cy - h * 0.5 - 5, 2.8, 3.2, FRAME_HI, 225);
    }
    // glass reliquary: 3D-ish hanging case (top cap, front bevel, glass, item)
    double x0 = cx - w * 0.5, x1 = cx + w * 0.5, y0 = cy - h * 0.5 + 6, y1 = cy + h * 0.5 - 4;
    // outer shadow/backing
    fillR(r, (int)x0 + 4, (int)y0 + 5, (int)w, (int)(y1 - y0), SHADOW_C, 92);
    // cold pewter + silver frame (glass reliquary = structure, not loot)
    vgrad(r, (int)x0, (int)y0, (int)w, (int)(y1 - y0), Col{58, 62, 78}, 255, Col{20, 24, 36}, 255);
    fillR(r, (int)x0, (int)y0, (int)w, 2, FRAME, 240);
    fillR(r, (int)x0, (int)y0, (int)w, 1, KEYLIGHT, 150);
    fillR(r, (int)x0, (int)y1 - 2, (int)w, 2, FRAME_LO, 235);
    fillR(r, (int)x0, (int)y0, 2, (int)(y1 - y0), FRAME, 225);
    fillR(r, (int)x0 + 1, (int)y0, 1, (int)(y1 - y0), FRAME_HI, 135);
    fillR(r, (int)x1 - 2, (int)y0, 2, (int)(y1 - y0), FRAME_LO, 230);
    fillR(r, (int)x1 - 1, (int)y0, 1, (int)(y1 - y0), SHADOW_C, 170);
    // glass pane
    double gx0 = x0 + 6, gx1 = x1 - 6, gy0 = y0 + 6, gy1 = y1 - 6;
    if (gx1 - gx0 > 4 && gy1 - gy0 > 4) {
        vgrad(r, (int)gx0, (int)gy0, (int)(gx1 - gx0), (int)(gy1 - gy0), Col{30, 62, 78}, 245, Col{8, 22, 34}, 250);
        // inside relic
        double rx = (gx0 + gx1) * 0.5, ry = (gy0 + gy1) * 0.5;
        Col itemC = CYAN_HI;
        glow(r, rx, ry, 24, itemC, 90);
        switch (p.variant % 4) {
            case 0: { // star chart scroll (cool silver-blue, not gold/loot)
                fillR(r, (int)(rx - 12), (int)(ry - 8), 24, 16, Col{164, 196, 214}, 248);
                fillR(r, (int)(rx - 12), (int)(ry - 8), 24, 3, Col{78, 110, 134}, 240);
                fillR(r, (int)(rx - 12), (int)(ry + 5), 24, 3, Col{78, 110, 134}, 240);
                for (int k = 0; k < 5; ++k) fillR(r, (int)(rx - 8 + k * 4), (int)(ry - 2 + std::sin(k * 1.7) * 3), 2, 2, CYAN_HI, 235);
                lineC(r, rx - 7, ry - 2, rx + 7, ry + 2, SILVER_HI, 210);
                break;
            }
            case 1: { // armillary sphere (silver + cyan)
                disc(r, rx, ry, 4.0, CYAN_HI, 245);
                ellRingC(r, rx, ry, 14, 5.5, SILVER, 235, 1.8, 22);
                ellRingC(r, rx, ry, 5.5, 14, CYAN, 220, 1.8, 22);
                ellArc(r, rx, ry, 12, 12, anim * 0.02, anim * 0.02 + 2.4, WHITE, 200, 1.6, 14);
                diamond(r, rx, ry, 2.2, 2.6, CYAN_HI, 235);
                break;
            }
            case 2: { // urn (celadon glaze + rose-gold rim)
                ellipseC(r, rx, ry + 4, 8.5, 10.5, Col{46, 100, 114}, 248);
                fillR(r, (int)rx - 3, (int)ry - 9, 6, 5, Col{40, 92, 104}, 245);
                fillR(r, (int)rx - 6, (int)ry - 11, 12, 3, SILVER_HI, 245);
                fillR(r, (int)rx - 6, (int)ry + 2, 2, 8, SILVER_HI, 150);
                diamond(r, rx, ry + 2, 3.0, 3.8, CYAN_HI, 225);
                break;
            }
            default: { // cool light motes / prisms (not gold coins)
                for (int k = 0; k < 3; ++k) {
                    double a = anim * 0.03 + k * 2.094;
                    disc(r, rx + std::cos(a) * 7, ry - 2 + std::sin(a) * 5, 2.2, CYAN_HI, 245);
                }
                disc(r, rx, ry - 2, 3.6, WHITE, 245);
                fillR(r, (int)rx - 10, (int)(ry + 7), 20, 5, FRAME_LO, 235);
                for (int k = 0; k < 4; ++k) fillR(r, (int)(rx - 8 + k * 4.5), (int)(ry + 6), 4, 5, FRAME_HI, 190);
                break;
            }
        }
        // moving glass sheen
        double ph = std::fmod(anim * 0.01 + idx * 0.17, 1.0);
        double sx = gx0 + ph * (gx1 - gx0);
        quad(r, sx, gy0, sx + 5, gy0, sx - 5, gy1, sx - 10, gy1, WHITE, 50);
        fillR(r, (int)gx0 + 2, (int)gy0 + 2, 2, (int)((gy1 - gy0) * 0.5), WHITE, 130);
        fillR(r, (int)gx0, (int)gy0, (int)(gx1 - gx0), 1, KEYLIGHT, 150);
        fillR(r, (int)gx0, (int)gy0, 1, (int)(gy1 - gy0), KEYLIGHT, 110);
        fillR(r, (int)gx0, (int)gy1 - 1, (int)(gx1 - gx0), 1, FRAME_LO, 190);
    }
    // crown finial + corner fittings
    diamond(r, cx, y0 - 5, 6.0, 6.8, FRAME_LO, 255);
    diamond(r, cx, y0 - 5, 4.0, 4.6, FRAME, 240);
    diamond(r, cx, y0 - 5, 2.0, 2.4, SILVER_HI, 250);
    for (int c = 0; c < 4; ++c) {
        double qx = (c & 1) ? x1 - 4 : x0 + 4, qy = (c & 2) ? y1 - 4 : y0 + 4;
        diamond(r, qx, qy, 2.6, 2.6, SILVER_HI, 220);
    }
    // floating sparkles around the case (2, cold)
    for (int k = 0; k < 2; ++k) {
        double ph = std::fmod(anim * 0.012 + k * 0.25 + idx * 0.13, 1.0);
        double tw = 0.5 + 0.5 * std::sin(anim * 0.08 + k * 2.1);
        star(r, p.x + std::sin(k * 2.0 + anim * 0.03) * (w * 0.7), cy + h * 0.42 - ph * 26, 2.8 + 1.6 * tw, (k & 1) ? SILVER_HI : CYAN_HI, (int)((1 - ph) * (60 + 70 * tw)));
    }
}

// 3D walkable stairs. Aligned stairs (leading to a N/S door) are proper 3D
// treads with top faces, risers, cheeks and rose-gold nosings. Orphan stairs
// (decoration / landings that lead nowhere: 1C 118/682,420; 1G 500,246;
// 2A 660,150; 2C 360,480) become low flush relief landings: shallow glass
// treads, no chevrons, no glow, no exit-arch read.
static inline void drawStairs(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    (void)anim;
    double w = p.w > 0 ? p.w : 100.0, h = p.h > 0 ? p.h : 46.0;
    double x0 = p.x - w * 0.5, x1 = p.x + w * 0.5, y0 = p.y - h * 0.5, y1 = p.y + h * 0.5;
    bool nearS = false, nearN = false;
    for (size_t i = 0; i < s.rd().doors.size(); ++i) {
        const ch3::Ch3DoorDef& d = s.rd().doors[i];
        if (d.side == ch3::SIDE_S && std::fabs(d.pos - p.x) < 46.0 && p.y > 450.0) nearS = true;
        if (d.side == ch3::SIDE_N && std::fabs(d.pos - p.x) < 46.0 && p.y < 180.0) nearN = true;
    }
    bool aligned = nearS || nearN;
    bool ascSouth = nearS && !nearN;      // lowest step at north, door at south
    Col acc = roomAccent(s.roomId);

    if (!aligned) {
        // ---------------- orphan: low flush relief landing (walkable, not an exit) ----------------
        // soft contact shadow / AO only
        ellipseC(r, p.x + 2, y1 - 2, w * 0.52, h * 0.42, INK, 70);
        // 3 shallow relief steps: only 4px risers, top faces flush with floor
        const int STEPS = 3;
        double sh = h / STEPS;
        for (int i = 0; i < STEPS; ++i) {
            double yy = y0 + i * sh;
            double inset = i * 5.0;
            // tread top face (dark glass with subtle sheen)
            vgrad(r, (int)(x0 + inset), (int)yy, (int)(w - inset * 2), (int)sh, Col{24, 42, 60}, 255, Col{13, 26, 40}, 255);
            fillR(r, (int)(x0 + inset), (int)yy, (int)(w - inset * 2), 1, KEYLIGHT, 110);
            fillR(r, (int)(x0 + inset), (int)yy, 1, (int)sh, KEYLIGHT, 70);
            fillR(r, (int)(x1 - inset), (int)yy, 1, (int)sh, RIMWARM, 70);
            // low riser (only ~4px, reads walkable)
            fillR(r, (int)(x0 + inset), (int)(yy + sh - 4), (int)(w - inset * 2), 4, Col{34, 52, 70}, 255);
            fillR(r, (int)(x0 + inset), (int)(yy + sh - 4), (int)(w - inset * 2), 1, ROSE, 205);
            fillR(r, (int)(x0 + inset), (int)(yy + sh - 3), (int)(w - inset * 2), 1, ROSE_LO, 200);
            fillR(r, (int)(x0 + inset), (int)(yy + sh - 1), (int)(w - inset * 2), 1, SHADOW_C, 200);
            // beveled corner brackets
            for (int side = 0; side < 2; ++side) {
                double bx = side ? (x1 - inset - 7) : (x0 + inset + 1);
                fillR(r, (int)bx, (int)(yy + 2), 6, 2, ROSE, 190);
                fillR(r, (int)bx, (int)(yy + 2), 1, (int)(sh - 6), ROSE_LO, 175);
            }
        }
        // landing inlay (flush rosette: not an arrow, not a portal)
        double cx = p.x, cy = y0 + h * 0.36;
        ellRingC(r, cx, cy, w * 0.30, h * 0.26, ROSE_LO, 120, 1.4, 26);
        diamond(r, cx, cy, 7.0, 5.6, SILVER_LO, 150);
        diamond(r, cx, cy, 3.4, 2.8, acc, 150);
        // tiny low side curbs (6px high 3D blocks)
        for (int side = 0; side < 2; ++side) {
            double bx = side ? x1 + 2 : x0 - 9;
            vgrad(r, (int)bx, (int)(y0 + 4), 7, (int)(h - 8), Col{42, 56, 74}, 255, Col{16, 24, 36}, 255);
            fillR(r, (int)bx, (int)(y0 + 4), 7, 1, KEYLIGHT, 165);
            fillR(r, (int)bx, (int)(y0 + 4), 1, (int)(h - 8), KEYLIGHT, 100);
            fillR(r, (int)bx, (int)(y1 - 4), 7, 1, ROSE, 200);
            fillR(r, (int)bx, (int)(y1 - 3), 7, 2, SHADOW_C, 190);
        }
        return;
    }

    // ---------------- aligned stair: 3D walkable treads rising toward the door ----------------
    // side cheek walls (3D: top face + outer/inner faces + cast shadow)
    for (int side = 0; side < 2; ++side) {
        double bx = side ? x1 - 8 : x0;
        castShadow(r, bx, y0, 8, h, 7, 8, 80);
        vgrad(r, (int)bx + 1, (int)y0, 7, (int)h, Col{46, 58, 76}, 255, Col{14, 22, 34}, 255);
        fillR(r, (int)bx + 1, (int)y0, 7, 2, KEYLIGHT, 150);
        fillR(r, (int)bx + 1, (int)y0, 1, (int)h, KEYLIGHT, 105);
        fillR(r, (int)bx + 6, (int)y0, 2, (int)h, SHADOW_C, 200);
        fillR(r, (int)bx, (int)y0, 9, 2, ROSE, 235);
        fillR(r, (int)bx, (int)(y1 - 2), 9, 2, ROSE_LO, 235);
        // cold pewter newel caps at the bottom end
        double ny = ascSouth ? y0 - 2 : y1 + 2;
        vgrad(r, (int)bx - 2, (int)ny - 5, 13, 10, Col{64, 76, 92}, 255, Col{20, 26, 38}, 255);
        fillR(r, (int)bx - 2, (int)ny - 5, 13, 1, FRAME_HI, 195);
        fillR(r, (int)bx - 2, (int)ny, 13, 1, SHADOW_C, 210);
        diamond(r, bx + 4.5, ny - 1, 3.0, 3.2, FRAME_HI, 210);
    }
    // treads: each = top face (bright, walkable) + riser (vertical, darker)
    const int STEPS = 5;
    double sh = (h - 4) / STEPS;
    for (int i = 0; i < STEPS; ++i) {
        double t = (double)i / (STEPS - 1);
        double f = ascSouth ? t : (1.0 - t);      // brightness at the ascending end
        double yy = y0 + 2 + i * sh;
        // tread top face: perspective trapezoid (further from viewer slightly inset)
        double inset = 3.0 + (1.0 - f) * 3.0;
        Col top = mixCol(Col{22, 42, 60}, Col{54, 88, 112}, f * 0.8 + 0.15);
        Col topF = mixCol(Col{14, 28, 44}, Col{34, 62, 86}, f * 0.8 + 0.15);
        for (int yy2 = 0; yy2 < (int)(sh - 4); ++yy2) {
            double tt = (double)yy2 / std::max(1.0, sh - 5);
            fillR(r, (int)(x0 + 8 + inset), (int)(yy + yy2), (int)(w - 16 - inset * 2), 1, mixCol(top, topF, tt), 250);
        }
        fillR(r, (int)(x0 + 8 + inset), (int)yy, (int)(w - 16 - inset * 2), 1, KEYLIGHT, (int)(110 + 90 * f));
        fillR(r, (int)(x0 + 8 + inset), (int)yy, 1, (int)(sh - 4), KEYLIGHT, 90);
        fillR(r, (int)(x1 - 9 - inset), (int)yy, 1, (int)(sh - 4), RIMWARM, 95);
        // glass sheen on the top face
        quad(r, x0 + 12 + inset, yy + 1, x0 + w * 0.55, yy + 1, x0 + w * 0.42, yy + sh - 5, x0 + 12 + inset, yy + sh - 5, CYAN_HI, (int)(16 + 22 * f));
        quad(r, x0 + w * 0.62, yy + 1, x1 - 12 - inset, yy + 1, x1 - 12 - inset, yy + sh - 5, x0 + w * 0.55, yy + sh - 5, SILVER_HI, (int)(8 + 10 * f));
        // riser (vertical face below the tread; catches cool light at top edge)
        int ry = (int)(yy + sh - 4);
        int rh = (int)4 + (int)(f * 3.0);
        for (int k = 0; k < rh; ++k) {
            double tt = (double)k / (double)std::max(1, rh - 1);
            fillR(r, (int)(x0 + 8 + inset * 0.6), ry + k, (int)(w - 16 - inset * 1.2), 1, mixCol(Col{30, 48, 66}, Col{7, 12, 22}, tt), 255);
        }
        fillR(r, (int)(x0 + 8 + inset * 0.6), ry, (int)(w - 16 - inset * 1.2), 1, ROSE, (int)(195 + 40 * f));
        fillR(r, (int)(x0 + 8 + inset * 0.6), ry + 1, (int)(w - 16 - inset * 1.2), 1, ROSE_LO, 225);
        fillR(r, (int)(x0 + 8 + inset * 0.6), ry + rh - 1, (int)(w - 16 - inset * 1.2), 1, SHADOW_C, 220);
        // engraved step-center motif (small diamond, no gold)
        if ((i & 1) == 0) {
            diamond(r, p.x, yy + (sh - 4) * 0.5, 4.2, 3.0, SILVER, (int)(120 + 70 * f));
            diamond(r, p.x, yy + (sh - 4) * 0.5, 1.8, 1.4, acc, (int)(130 + 60 * f));
        }
        // AO where the step meets the cheeks
        fillR(r, (int)(x0 + 8), yy, 4, (int)sh, INK, 75);
        fillR(r, (int)(x1 - 12), yy, 4, (int)sh, INK, 75);
    }
    // ground AO under the whole flight (cast toward lower-right)
    fillR(r, (int)x0 + 8, (int)y1 - 2, (int)w - 8, 4, SHADOW_C, 100);
    // cold ice-crystal finials on the bottom newels (no warm candles on stairs)
    for (int side = 0; side < 2; ++side) {
        double bx = side ? x1 - 4 : x0 + 4;
        double ny = ascSouth ? y0 - 3 : y1 + 3;
        double fl = 0.5 + 0.5 * std::sin(s.anim * 0.2 + side * 1.7 + p.x * 0.02);
        fillR(r, (int)bx - 2, (int)ny - 9, 4, 7, Col{42, 58, 74}, 245);
        fillR(r, (int)bx - 2, (int)ny - 9, 1, 7, FRAME_HI, 170);
        glow(r, bx, ny - 12, 11 + 3 * fl, CYAN, (int)(26 + 16 * fl));
        triC(r, bx - 2.2, ny - 10, bx + 2.2, ny - 10, bx, ny - 16 - 2.2 * fl, CYAN_HI, 230);
        triC(r, bx - 1.0, ny - 10, bx + 1.0, ny - 10, bx, ny - 13 - 1.0 * fl, WHITE, 220);
    }
}

// Recessed 3D rail channels for rolling orbs: raised channel lips, sunken
// channel bed, 3D sleepers, beveled cold steel rails and bolts. Structure only:
// no warm gold (the iron orbs carry the restrained crimson hazard cue).
static inline void drawTracks(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    Col acc = roomAccent(s.roomId);
    for (size_t ti = 0; ti < s.rd().tracks.size(); ++ti) {
        const ch3::Ch3BallTrack& t = s.rd().tracks[ti];
        bool giant = t.giant != 0;
        double halfH = giant ? 31.0 : 17.0;
        double x0 = t.x0, x1 = t.x1, y = t.y;
        double yT = y - halfH, yB = y + halfH;
        // cast shadow under the raised channel (lower-right)
        fillR(r, (int)x0 + 6, (int)(yT + 6), (int)(x1 - x0), (int)(halfH * 2 + 4), SHADOW_C, 70);
        // channel bed (sunken)
        for (int yy = 0; yy < (int)(halfH * 2); ++yy) {
            double tt = (double)yy / std::max(1.0, halfH * 2 - 1);
            fillR(r, (int)x0, (int)(yT + yy), (int)(x1 - x0), 1, mixCol(Col{8, 16, 28}, Col{4, 8, 16}, tt), 255);
        }
        // inner top wall (visible vertical face of the lip, lit) and bottom wall shadow
        for (int k = 0; k < 7; ++k) {
            int a = (int)(230 * (1.0 - k / 7.0));
            fillR(r, (int)x0, (int)yT + k, (int)(x1 - x0), 1, Col{20, 34, 50}, a);
        }
        fillR(r, (int)x0, (int)yB - 5, (int)(x1 - x0), 5, Col{2, 4, 9}, 200);
        // raised channel lips (3D: top face + front face)
        for (int lip = 0; lip < 2; ++lip) {
            double ly = lip ? yB : yT - 7;
            // top face
            vgrad(r, (int)x0, (int)ly, (int)(x1 - x0), 7, lip ? Col{32, 40, 54} : Col{38, 48, 64}, 255, lip ? Col{18, 24, 34} : Col{24, 31, 44}, 255);
            fillR(r, (int)x0, (int)ly, (int)(x1 - x0), 1, KEYLIGHT, lip ? 62 : 112);
            fillR(r, (int)x0, (int)ly, (int)(x1 - x0), 2, FRAME, lip ? 110 : 140);
            // inner front face (vertical)
            int fy = lip ? (int)ly - 4 : (int)(ly + 7);
            fillR(r, (int)x0, fy, (int)(x1 - x0), 4, lip ? Col{22, 30, 44} : Col{34, 46, 62}, 255);
            fillR(r, (int)x0, fy + (lip ? 0 : 0), (int)(x1 - x0), 1, KEYLIGHT, 110);
            fillR(r, (int)x0, (int)(lip ? ly + 6 : ly + 10), (int)(x1 - x0), 1, SHADOW_C, 220);
            // rivets along the lip (sparse, cold)
            for (double xx = x0 + 24; xx < x1 - 10; xx += 62) {
                fillR(r, (int)xx, (int)ly + 2, 2, 2, FRAME_HI, 195);
                fillR(r, (int)xx + 1, (int)ly + 3, 1, 1, SHADOW_C, 220);
            }
        }
        // sleepers (3D cross ties, slightly raised; sparse so the lane stays quiet)
        for (double xx = x0 + 14; xx < x1 - 10; xx += 42) {
            int sx = (int)xx, sy = (int)(yT + 5), sh2 = (int)(halfH * 2 - 10);
            vgrad(r, sx, sy, 5, sh2, Col{40, 48, 64}, 255, Col{20, 26, 38}, 255);
            fillR(r, sx, sy, 5, 1, KEYLIGHT, 140);
            fillR(r, sx + 4, sy, 1, sh2, SHADOW_C, 200);
            fillR(r, sx, sy + sh2 - 1, 5, 1, FRAME_LO, 170);
        }
        // 3D rails: top face (cold steel), side face (dark), specular line, sparse bolts
        for (int rail = 0; rail < 2; ++rail) {
            double ry = rail ? y + halfH - 8 : y - halfH + 4;
            // rail shadow on bed
            fillR(r, (int)x0 + 2, (int)ry + 5, (int)(x1 - x0) - 4, 3, SHADOW_C, 120);
            // side face
            vgrad(r, (int)x0, (int)(ry + 2), (int)(x1 - x0), 4, Col{34, 42, 56}, 255, Col{12, 15, 24}, 255);
            // top face
            vgrad(r, (int)x0, (int)ry, (int)(x1 - x0), 4, Col{102, 116, 136}, 255, Col{50, 62, 80}, 255);
            fillR(r, (int)x0, (int)ry, (int)(x1 - x0), 1, KEYLIGHT, 125);
            fillR(r, (int)x0, (int)ry + 1, (int)(x1 - x0), 1, FRAME_HI, 125);
            fillR(r, (int)x0, (int)ry + 4, (int)(x1 - x0), 1, SHADOW_C, 220);
            // moving specular sheen along the rail
            for (int k = 0; k < 3; ++k) {
                double ph = std::fmod(anim * 0.004 + k * 0.33 + ti * 0.17, 1.0);
                int sx = (int)(x0 + ph * (x1 - x0 - 40));
                fillR(r, sx, (int)ry + 1, 34, 2, WHITE, 120);
            }
            // bolts (sparse, cold)
            for (double xx = x0 + 28; xx < x1 - 10; xx += 68) {
                fillR(r, (int)xx, (int)ry + 1, 3, 2, FRAME_HI, 210);
                fillR(r, (int)xx + 1, (int)ry + 2, 1, 1, SILVER_HI, 200);
                fillR(r, (int)xx, (int)ry + 4, 4, 1, SHADOW_C, 200);
            }
        }
        // direction chevrons: subtle cold inlays (one chevron per beat, sparse)
        double dir = t.speed >= 0 ? 1.0 : -1.0;
        int rows = giant ? 2 : 1;
        for (int row = 0; row < rows; ++row) {
            double yy = giant ? (row == 0 ? y - 13 : y + 13) : y;
            double d = (giant && row == 1) ? -dir : dir;
            for (double xx = x0 + 48 + row * 16; xx < x1 - 34; xx += 104) {
                double tw = 0.5 + 0.5 * std::sin(anim * 0.08 - xx * 0.02 + row);
                chevron(r, xx, yy, 10.0, d > 0 ? 0.0 : ch3::PI, CYAN, (int)(92 + 62 * tw), 2.0);
            }
        }
        // scuffs
        for (int k = 0; k < 8; ++k) {
            double sx = x0 + 20 + phash01((unsigned)(k * 31 + ti * 17 + 7)) * (x1 - x0 - 40);
            double sy = y + (phash01((unsigned)(k * 53 + ti * 29 + 3)) - 0.5) * (halfH * 1.2);
            thickC(r, sx, sy, sx + 14 + 16 * phash01((unsigned)(k * 11 + 5)), sy + 2, 1.6, INK, 100);
        }
        // 3D end bumpers
        for (int side = 0; side < 2; ++side) {
            double bx = side ? x1 - 12 : x0;
            double bw = 12.0, bh = halfH * 2 + 8;
            castShadow(r, bx, yT - 4, bw, bh, 6, 7, 80);
            vgrad(r, (int)bx, (int)(yT - 4), (int)bw, (int)(bh - 8), Col{64, 72, 90}, 255, Col{26, 32, 46}, 255);
            fillR(r, (int)bx, (int)(yT - 4), (int)bw, 2, KEYLIGHT, 170);
            fillR(r, (int)bx, (int)(yT - 4), 2, (int)(bh - 8), KEYLIGHT, 110);
            fillR(r, (int)bx, (int)(yT - 4), (int)bw, 1, FRAME, 200);
            vgrad(r, (int)bx, (int)(yB + 7), (int)bw, 9, Col{34, 42, 58}, 255, Col{10, 14, 24}, 255);
            fillR(r, (int)bx, (int)(yB + 7), (int)bw, 1, FRAME, 215);
            fillR(r, (int)bx, (int)(yB + 7), (int)bw, 1, FRAME_HI, 135);
            diamond(r, bx + bw * 0.5, y, 4.0, 4.8, FRAME, 220);
            diamond(r, bx + bw * 0.5, y, 2.0, 2.4, acc, 235);
        }
    }
}

// 3D altar / shrine on dais top: 2-tier matte stone block with rose-gold moldings;
// cool inlays / basin / astrolabe / big-key relief per variant. No circular eyes,
// no gold gems; dim candles only where the room is candlelit (1J, 1O).
static inline void drawAltar(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const int id = s.roomId;
    int v = ((p.variant % 8) + 8) % 8;
    double w = p.w > 0 ? p.w : 84.0, h = p.h > 0 ? p.h : 50.0;
    double cx = p.x, gy = p.y + h * 0.18;
    Col stoneA = Col{44, 54, 70}, stoneB = Col{18, 24, 36}, frontA = Col{28, 36, 50}, frontB = Col{8, 12, 20};
    if (id == ch3::R_2D) { stoneA = Col{62, 34, 44}; stoneB = Col{24, 13, 22}; frontA = Col{38, 20, 28}; frontB = Col{9, 5, 10}; }
    if (id == ch3::R_1J) { stoneA = Col{40, 38, 66}; stoneB = Col{16, 15, 34}; frontA = Col{24, 22, 44}; frontB = Col{7, 6, 16}; }
    if (id == ch3::R_1O) { stoneA = Col{38, 34, 48}; stoneB = Col{15, 13, 24}; frontA = Col{23, 20, 32}; frontB = Col{6, 5, 12}; }
    Col rim = (id == ch3::R_2D) ? CRIMSON_HI : ROSE;

    // ---- ground contact: cast shadow + AO on the dais top ----
    quad(r, cx - w * 0.48 + 4, gy - 2, cx + w * 0.48 + 4, gy - 2, cx + w * 0.48 + 11, gy + 5, cx - w * 0.48 + 10, gy + 5, SHADOW_C, 92);
    ellipseC(r, cx + 4, gy + 2, w * 0.54, 7.0, SHADOW_C, 115);
    ellipseC(r, cx, gy + 1, w * 0.46, 4.6, INK, 90);

    // ---- tier 1: broad step ----
    double s1w = w * 0.98, s1h = std::max(12.0, h * 0.26), s1y = gy - s1h;
    bevelBlock(r, cx - s1w * 0.5, s1y, s1w, s1h, std::min(6.0, s1h * 0.5), mixCol(stoneA, Col{60, 60, 76}, 0.3), stoneB, frontA, frontB, rim, 175, 3.0);
    // ---- tier 2: altar body ----
    double s2w = w * 0.76, s2h = std::max(16.0, h * 0.46), s2y = s1y - s2h + 6.0;
    double H2 = std::min(11.0, s2h * 0.42);
    bevelBlock(r, cx - s2w * 0.5, s2y, s2w, s2h, H2, stoneA, stoneB, frontA, frontB, rim, 205, 4.0);
    int topH = (int)std::lround(s2h - H2);
    double tx0 = cx - s2w * 0.5, ty0 = s2y;

    // ---- front: carved panel (rose-gold frame + arches) ----
    {
        double fy = s2y + topH, fh = s2h - topH;
        if (fh >= 7 && s2w >= 26) {
            int px0 = (int)(tx0 + 6), py0 = (int)(fy + 3), pw0 = (int)(s2w - 12), ph0 = (int)(fh - 6);
            if (pw0 > 8 && ph0 >= 3) {
                for (int yy = 0; yy < ph0; ++yy) {
                    double t = (double)yy / (double)std::max(1, ph0 - 1);
                    fillR(r, px0, py0 + yy, pw0, 1, mixCol(Col{26, 36, 52}, Col{8, 12, 22}, t), 240);
                }
                fillR(r, px0, py0, pw0, 1, SHADOW_C, 220);
                fillR(r, px0, py0, 1, ph0, KEYLIGHT, 85);
                fillR(r, px0 + pw0 - 1, py0, 1, ph0, RIMWARM, 85);
                int arches = std::max(1, pw0 / 30);
                for (int k = 0; k < arches; ++k) {
                    int ax = px0 + (int)((double)pw0 * (k + 0.5) / arches);
                    ellArc(r, ax, py0 + ph0 * 0.56, std::min(9.0, pw0 / arches * 0.26), ph0 * 0.42, ch3::PI, 2.0 * ch3::PI, rim, 195, 1.8, 12);
                    diamond(r, ax, py0 + ph0 * 0.58, 2.6, 3.0, rim, 205);
                }
                fillR(r, (int)tx0 + 4, (int)(gy - s1h + 4), (int)(s2w - 8), 1, rim, 190);
                fillR(r, (int)tx0 + 4, (int)(gy - s1h + 5), (int)(s2w - 8), 1, ROSE_LO, 220);
            }
        }
    }

    // ---- top slab + per-variant centerpiece ----
    {
        int ix = (int)(tx0 + 6), iy = (int)(ty0 + 4), iw = (int)(s2w - 12), ih = topH - 7;
        if (iw >= 8 && ih >= 5) {
            for (int yy = 0; yy < ih; ++yy) {
                double t = (double)yy / (double)std::max(1, ih - 1);
                fillR(r, ix, iy + yy, iw, 1, mixCol(Col{24, 38, 54}, Col{10, 17, 28}, t), 244);
            }
            fillR(r, ix, iy, iw, 1, KEYLIGHT, 130);
            fillR(r, ix, iy, 1, ih, KEYLIGHT, 95);
            fillR(r, ix, iy + ih - 1, iw, 1, rim, 190);
            fillR(r, ix + iw - 1, iy, 1, ih, RIMWARM, 95);
            int cxm = ix + iw / 2, cym = iy + ih / 2;
            if (v == 1 || v == 6) {
                // echo / mirror basin: cool dark-glass oval + cyan rings (no eye)
                double rx = std::min(iw * 0.34, 20.0), ry = std::max(4.0, std::min(ih * 0.36, 7.0));
                ellipseC(r, cxm, cym, rx + 2, ry + 2, Col{18, 22, 32}, 255);
                ellRingC(r, cxm, cym, rx + 2, ry + 2, rim, 235, 2.0, 26);
                ellRingC(r, cxm, cym, rx, ry, CYAN, 215, 1.4, 24);
                ellipseC(r, cxm, cym, rx - 2, std::max(2.0, ry - 1.5), mixCol(CYAN, Col{10, 28, 44}, 0.55), 250);
                ellRingC(r, cxm, cym, rx * 0.62, std::max(1.5, ry * 0.6), CYAN_HI, 210, 1.2, 20);
                diamond(r, cxm, cym, 3.4, 3.8, CYAN_HI, 235);
                double pu = 0.5 + 0.5 * std::sin(anim * 0.08);
                glow(r, cxm, cym, rx * 1.5, CYAN, (int)(46 + 26 * pu), 0.6);
                for (int k = 0; k < 3; ++k) {
                    double ph = std::fmod(anim * 0.014 + k * 0.33, 1.0);
                    star(r, cxm + std::sin(anim * 0.04 + k * 2.0) * rx * 0.7, cym - 2 - ph * 18, 3.0 * (1 - ph * 0.5), CYAN_HI, (int)((1 - ph) * 190));
                }
            } else if (v == 2) {
                // 1J silent altar: dim crimson rune + two low red candles
                ellRingC(r, cxm, cym, std::min(iw * 0.32, 22.0), std::max(3.0, ih * 0.34), CRIMSON, 210, 1.8, 24);
                diamond(r, cxm, cym, 6.0, 5.2, CRIMSON_LO, 240);
                diamond(r, cxm, cym, 2.6, 2.8, CRIMSON_HI, 225);
                glow(r, cxm, cym, 26, CRIMSON, 42, 0.6);
                for (int side = -1; side <= 1; side += 2) {
                    double sx = cxm + side * std::min(iw * 0.36, 24.0);
                    double fl = 0.5 + 0.5 * std::sin(anim * 0.2 + side * 1.3);
                    ellipseC(r, sx, cym + 2, 4.6, 2.4, Col{34, 26, 30}, 255);
                    ellRingC(r, sx, cym + 2, 4.6, 2.4, ROSE_LO, 230, 1.2, 12);
                    fillR(r, (int)sx - 1, (int)cym - 7, 3, 9, Col{196, 186, 168}, 245);
                    glow(r, sx, cym - 10, 12 + 4 * fl, CRIMSON_HI, (int)(70 + 40 * fl));
                    triC(r, sx - 2.0, cym - 8, sx + 2.0, cym - 8, sx + 0.4 * std::sin(anim * 0.3 + side), cym - 14 - 3 * fl, Col{255, 180, 150}, 245);
                }
            } else if (v == 3) {
                // 1K astrolabe plinth: cold pewter/silver rings + ice needle (structure, no gold)
                int rr = std::max(7, std::min(iw, ih * 2) / 3);
                ellRingC(r, cxm, cym, rr + 3, std::max(4.0, rr * 0.5 + 2), Col{28, 38, 54}, 240, 3.0, 26);
                ellRingC(r, cxm, cym, rr + 2, std::max(3.0, rr * 0.5 + 1), FRAME, 235, 1.8, 24);
                ellRingC(r, cxm, cym, rr, std::max(2.5, rr * 0.5), SILVER, 215, 1.4, 22);
                thickC(r, cxm - rr * 0.7, cym + 1, cxm + rr * 0.7, cym - 2, 2.0, CYAN_HI, 215);
                diamond(r, cxm, cym, 4.0, 4.4, FRAME_HI, 230);
                diamond(r, cxm, cym, 1.8, 2.0, CYAN_HI, 235);
                glow(r, cxm, cym, rr * 1.6, CYAN, 34, 0.6);
            } else if (v == 4) {
                // 1N vault altar: big-key relief on cold pewter; amber ONLY when the vault is ready
                bool vaultReady = s.rs->cleared && !s.rs->chestDropped;
                drawBigKeyIcon(r, cxm, cym - 1, std::min(0.95, iw / 70.0), true, 225, 0.2);
                ellRingC(r, cxm, cym, std::min(iw * 0.32, 24.0), std::max(3.0, ih * 0.34), vaultReady ? GOLD_LO : FRAME_LO, 190, 1.4, 24);
                glow(r, cxm, cym, 22, vaultReady ? AMBER : CYAN, vaultReady ? 40 : 18, 0.6);
            } else if (v == 5) {
                // 1O candlelit altar: ember bowl + two dim candles
                ellipseC(r, cxm, cym, 12.0, 4.6, Col{20, 16, 18}, 255);
                ellRingC(r, cxm, cym, 12.0, 4.6, ROSE, 235, 1.8, 22);
                ellipseC(r, cxm, cym - 0.6, 8.0, 2.8, Col{150, 74, 38}, 240);
                glow(r, cxm, cym - 2, 24, AMBER, 62, 0.7);
                for (int side = -1; side <= 1; side += 2) {
                    double sx = cxm + side * std::min(iw * 0.36, 26.0);
                    double fl = 0.5 + 0.5 * std::sin(anim * 0.2 + side * 1.3);
                    fillR(r, (int)sx - 2, (int)cym - 6, 4, 9, Col{206, 198, 180}, 245);
                    fillR(r, (int)sx - 2, (int)cym - 6, 1, 9, WHITE, 185);
                    glow(r, sx, cym - 10, 13 + 4 * fl, AMBER, (int)(80 + 44 * fl));
                    triC(r, sx - 2.2, cym - 7, sx + 2.2, cym - 7, sx + 0.4 * std::sin(anim * 0.3 + side), cym - 14 - 3 * fl, AMBER_HI, 242);
                }
            } else if (v == 7) {
                // 2C centre altar: matte top with linear 4-way chevrons (no circles / no glow)
                int q = std::max(4, std::min(iw, ih * 2) / 6);
                boxR(r, cxm - q, cym - std::max(3, q / 2), q * 2, std::max(6, q), SILVER_LO, 170);
                fillR(r, cxm - q, cym - std::max(3, q / 2), q * 2, 1, KEYLIGHT, 85);
                diamond(r, cxm, cym, 6.0, 5.0, SILVER_LO, 185);
                diamond(r, cxm, cym, 2.6, 2.2, ROSE_LO, 190);
                for (int k = 0; k < 4; ++k) {
                    double a = k * ch3::PI * 0.5;
                    chevron(r, cxm + std::cos(a) * (q + 8), cym + std::sin(a) * (q + 8), 5.0, a, SILVER_LO, 150, 1.6);
                }
            } else {
                // v0 (1C) / default: cool mirror basin with pewter rim + rune diamonds (no eye, no gold)
                double rx = std::min(iw * 0.34, 20.0), ry = std::max(4.0, std::min(ih * 0.36, 7.0));
                ellipseC(r, cxm, cym, rx + 2, ry + 2, Col{18, 20, 30}, 255);
                ellRingC(r, cxm, cym, rx + 2, ry + 2, rim, 235, 2.0, 26);
                ellipseC(r, cxm, cym, rx, ry, mixCol(Col{38, 78, 102}, Col{10, 22, 36}, 0.5), 250);
                ellRingC(r, cxm, cym, rx * 0.62, std::max(1.6, ry * 0.6), SILVER, 210, 1.2, 20);
                for (int k = -1; k <= 1; ++k) diamond(r, cxm + k * rx * 0.46, cym, 2.6, 3.0, k == 0 ? CYAN_HI : FRAME_HI, 200);
                glow(r, cxm, cym, rx * 1.3, CYAN, 34, 0.6);
            }
        }
    }
}

static inline void drawPedestal(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double w = p.w > 0 ? p.w : 60.0, h = p.h > 0 ? p.h : 58.0;
    double x0 = p.x - w * 0.5, y0 = p.y - h * 0.5, y1 = p.y + h * 0.5;
    fillR(r, (int)x0 + 4, (int)y0 + 6, (int)w, (int)h, INK, 100);
    ellipseC(r, p.x, y1 + 2, w * 0.6, 7.0, INK, 105);
    // stepped base
    vgrad(r, (int)x0 + 2, (int)y1 - 12, (int)w - 4, 14, Col{44, 54, 72}, 255, Col{14, 20, 32}, 255);
    fillR(r, (int)x0 + 2, (int)y1 - 12, (int)w - 4, 2, ROSE, 235);
    fillR(r, (int)x0 + 2, (int)y1 + 1, (int)w - 4, 1, ROSE_LO, 230);
    // shaft
    vgrad(r, (int)(p.x - 13), (int)y0 + 14, 26, (int)(h - 28), Col{30, 48, 66}, 255, Col{12, 24, 38}, 255);
    fillR(r, (int)(p.x - 13), (int)y0 + 14, 2, (int)(h - 28), ROSE, 220);
    fillR(r, (int)(p.x + 11), (int)y0 + 14, 2, (int)(h - 28), ROSE_LO, 220);
    fillR(r, (int)(p.x - 8), (int)y0 + 18, 2, (int)(h - 36), SILVER_HI, 150);
    for (int k = 0; k < 3; ++k) {
        int yy = (int)(y0 + 22 + k * (h - 42) / 2.0);
        diamond(r, p.x, yy, 3.6, 4.2, (k & 1) ? CYAN : SILVER, 185);
    }
    // bowl / dish on top
    ellipseC(r, p.x, y0 + 12, 25, 10, Col{30, 54, 74}, 255);
    ellRing(r, p.x, y0 + 12, 25, 10, ROSE, 235, 2.0, 28);
    ellRing(r, p.x, y0 + 12, 18, 7, SILVER, 190, 1.2, 22);
    // mirror gem
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.09);
    glow(r, p.x, y0 + 2, 26, CYAN, (int)(85 + 55 * pulse));
    diamond(r, p.x, y0 + 2, 8.0, 10.0, CYAN, 240);
    diamond(r, p.x, y0 + 2, 3.6, 4.6, WHITE, 240);
    star(r, p.x, y0 - 4, 7.0 + 3.0 * pulse, CYAN_HI, 200);
    // levitating rings
    for (int k = 0; k < 3; ++k) {
        double ph = std::fmod(anim * 0.012 + k * 0.33, 1.0);
        ellRing(r, p.x, y0 + 12, 20 + ph * 16, 7 + ph * 5, CYAN_HI, (int)((1 - ph) * 120), 1.2, 24);
    }
}

// ---- spectral mirror echoes (off-solid statues / knights): translucent, rim-lit,
//      no opaque base or cast shadow; floor echo ring + rising motes. ----
static inline bool findSupportSolid(const Scene& s, double x, double y, ch3::Ch3Rect& out) {
    for (size_t i = 0; i < s.rd().solids.size(); ++i) {
        const ch3::Ch3Rect& b = s.rd().solids[i];
        if (x >= b.x - 4 && x <= b.x + b.w + 4 && y >= b.y - 4 && y <= b.y + b.h + 4) { out = b; return true; }
    }
    return false;
}

static inline void drawSpectralRing(const Scene& s, double cx, double cy, const Col& c, int seed) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.06 + seed * 1.7);
    glow(r, cx, cy, 34, c, (int)(38 + 20 * pulse), 0.42);
    ellRingC(r, cx, cy, 30 + 2 * pulse, 11 + pulse, c, (int)(150 + 70 * pulse), 1.8, 32);
    ellRingC(r, cx, cy, 22 + 2 * pulse, 8 + pulse, SILVER_HI, (int)(90 + 50 * pulse), 1.2, 26);
    for (int k = 0; k < 6; ++k) {
        double a = k * ch3::PI / 3.0 + anim * 0.02 + seed;
        diamond(r, cx + std::cos(a) * 27, cy + std::sin(a) * 10, 2.8, 3.2, c, 190);
    }
    // rising motes
    for (int k = 0; k < 4; ++k) {
        double ph = std::fmod(anim * 0.012 + k * 0.25 + seed * 0.13, 1.0);
        star(r, cx + std::sin(k * 2.1 + seed) * 16, cy - 6 - ph * 44, 3.0 * (1 - ph * 0.5), c, (int)((1 - ph) * 200));
    }
}

static inline void drawStatue(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double w = p.w > 0 ? p.w : 40.0, h = p.h > 0 ? p.h : 56.0;
    double cx = p.x, base = p.y + h * 0.5;
    int v = ((p.variant % 8) + 8) % 8;
    // Statues are NON-interactive palace ornament: cold pewter / silver / ice /
    // violet only. No warm gold trim or gold-lit props (amber belongs to interactables).
    Col trim = FRAME, glowC = CYAN;
    if (v == 2) { trim = SILVER; glowC = CYAN_HI; }
    if (v == 3) { trim = FRAME_HI; glowC = VIOLET_HI; }
    if (v == 4) { trim = FRAME; glowC = CYAN; }
    if (v == 5) { trim = VIOLET_HI; glowC = VIOLET_HI; }
    if (v == 6) { trim = CYAN; glowC = CYAN_HI; }
    ch3::Ch3Rect sup;
    bool physical = findSupportSolid(s, p.x, p.y, sup);
    if (physical) {
        // on-solid physical 3D statue standing on the solid's top face
        double H = std::min(18.0, std::max(14.0, sup.h * 0.38));
        double topBase = sup.y + sup.h - H * 0.72;
        base = topBase;
        // contact AO on the solid top
        ellipseC(r, cx + 3, base - 2, w * 0.46, 5.0, SHADOW_C, 110);
    } else {
        // spectral mirror echo: translucent, cool rim, no opaque base/shadow
        double seed = p.x * 0.013 + p.y * 0.017;
        drawSpectralRing(s, cx, base - 2, (v == 5) ? VIOLET_HI : CYAN, (int)(seed * 100));
        glow(r, cx, base - h * 0.42, w * 0.95, (v == 5) ? VIOLET : CYAN, 38, 1.0);
    }
    double al = physical ? 1.0 : 0.44;
    auto A = [&](int a) -> int { return ch3::clampi((int)(a * al), 0, 255); };
    auto F = [&](const Col& c) -> Col { return physical ? c : mixCol(c, (v == 5) ? VIOLET_HI : CYAN_HI, 0.42); };
    // spectral vertical fade mask: draw a soft additive ghost column first
    if (!physical) {
        for (int k = 0; k < 4; ++k) {
            double t = (double)k / 3.0;
            fillR(r, (int)(cx - w * 0.42 + k), (int)(base - h * (0.76 + 0.2 * t)), (int)(w * 0.84 - k * 2), 3, CYAN_HI, 22 - k * 4);
        }
        // translucent halo behind the figure
        ellRingC(r, cx, base - h * 0.52, w * 0.62, h * 0.56, (v == 5) ? VIOLET : CYAN, 105, 1.8, 26);
        ellRingC(r, cx, base - h * 0.52, w * 0.48, h * 0.44, SILVER_HI, 70, 1.2, 22);
    } else {
        // physical: small plinth + floor shadow edge
        ellipseC(r, cx + 4, base + 2, w * 0.5, 5.0, SHADOW_C, 120);
    }
    // plinth (physical) or ethereal base rings (spectral)
    if (physical) {
        vgrad(r, (int)(cx - w * 0.44), (int)(base - 10), (int)(w * 0.88), 12, Col{52, 62, 80}, 255, Col{16, 22, 34}, 255);
        fillR(r, (int)(cx - w * 0.44), (int)(base - 10), (int)(w * 0.88), 2, trim, 240);
        fillR(r, (int)(cx - w * 0.44), (int)(base - 10), (int)(w * 0.88), 1, KEYLIGHT, 160);
        fillR(r, (int)(cx - w * 0.44), (int)(base), (int)(w * 0.88), 1, FRAME_LO, 220);
        diamond(r, cx, base - 4, 4.4, 4.0, (v == 5) ? VIOLET_HI : FRAME_HI, 215);
    } else {
        ellRingC(r, cx, base - 3, w * 0.42, 7, (v == 5) ? VIOLET_HI : CYAN_HI, 145, 1.6, 22);
        ellRingC(r, cx, base - 6, w * 0.30, 5, SILVER_HI, 100, 1.2, 18);
    }
    // robe / body
    double bodyTop = base - 10 - (h * 0.42);
    {
        SDL_Point body[6] = {
            {(int)(cx - w * 0.24), (int)(base - 10)},
            {(int)(cx - w * 0.30), (int)(bodyTop + 10)},
            {(int)(cx - w * 0.34), (int)(bodyTop)},
            {(int)(cx + w * 0.34), (int)(bodyTop)},
            {(int)(cx + w * 0.30), (int)(bodyTop + 10)},
            {(int)(cx + w * 0.24), (int)(base - 10)}
        };
        polyC(r, body, 6, Col{96, 112, 132}, A(255));
        tri(r, cx + w * 0.02, bodyTop, cx + w * 0.34, bodyTop, cx + w * 0.24, base - 10, Col{42, 54, 72}, A(200));
        tri(r, cx - w * 0.26, bodyTop + 6, cx - w * 0.14, bodyTop + 4, cx - w * 0.18, base - 12, SILVER_HI, A(110));
        // rim light (cool left, warm right)
        lineC(r, cx - w * 0.33, bodyTop + 2, cx - w * 0.30, bodyTop + 10, KEYLIGHT, A(200));
        lineC(r, cx - w * 0.30, bodyTop + 10, cx - w * 0.24, base - 10, KEYLIGHT, A(160));
        lineC(r, cx + w * 0.34, bodyTop + 2, cx + w * 0.30, bodyTop + 10, RIMWARM, A(180));
        lineC(r, cx + w * 0.30, bodyTop + 10, cx + w * 0.24, base - 10, RIMWARM, A(150));
        // belt
        fillR(r, (int)(cx - w * 0.28), (int)(bodyTop + (base - 10 - bodyTop) * 0.52), (int)(w * 0.56), 4, trim, A(230));
        diamond(r, cx, bodyTop + (base - 10 - bodyTop) * 0.52 + 2, 3.6, 4.0, F((v == 5) ? VIOLET_HI : FRAME_HI), A(235));
        // cloak panel
        SDL_Point cloak[4] = {
            {(int)(cx - w * 0.30), (int)(bodyTop + 8)}, {(int)(cx - w * 0.20), (int)(bodyTop + 6)},
            {(int)(cx - w * 0.14), (int)(base - 12)}, {(int)(cx - w * 0.28), (int)(base - 12)}
        };
        polyC(r, cloak, 4, Col{22, 36, 52}, A(230));
        lineC(r, cx - w * 0.28, bodyTop + 9, cx - w * 0.17, bodyTop + 8, trim, A(200));
        // head: hooded mirror mask
        double hx = cx, hy = bodyTop - 6;
        ellipseC(r, hx, hy, w * 0.24, h * 0.17, Col{80, 96, 116}, A(255));
        ellipseC(r, hx - w * 0.04, hy - 2, w * 0.14, h * 0.10, SILVER_HI, A(130));
        ellArc(r, hx, hy - 1, w * 0.30, h * 0.22, ch3::PI, 2.0 * ch3::PI, trim, A(230), 2.2, 16);
        ellipseC(r, hx, hy + 1, w * 0.16, h * 0.12, Col{24, 52, 68}, A(255));
        ellRingC(r, hx, hy + 1, w * 0.16, h * 0.12, SILVER, A(210), 1.2, 16);
        double ep = 0.5 + 0.5 * std::sin(anim * 0.06 + p.x * 0.02);
        glow(r, hx - w * 0.06, hy + 1, 6, F(glowC), A((int)(80 + 60 * ep)));
        glow(r, hx + w * 0.06, hy + 1, 6, F(glowC), A((int)(80 + 60 * ep)));
        fillR(r, (int)(hx - w * 0.09), (int)(hy), 3, 2, F(glowC), A(240));
        fillR(r, (int)(hx + w * 0.06), (int)(hy), 3, 2, F(glowC), A(240));
        if (v == 2 || v == 3 || v == 5) {
            for (int k = -1; k <= 1; ++k) {
                tri(r, hx + k * 7 - 3, hy - h * 0.15, hx + k * 7 + 3, hy - h * 0.15, hx + k * 7, hy - h * 0.15 - 7 - (k == 0 ? 5 : 0), trim, A(240));
            }
            diamond(r, hx, hy - h * 0.17 - 5, 2.8, 3.6, F((v == 5) ? VIOLET_HI : CYAN_HI), A(240));
        }
        // staff / cold crystal lamp / astrolabe / mirror-orb (no warm candles on statues)
        if (v == 4) {
            double dx = cx + w * 0.34, dy = bodyTop + 2;
            thickC(r, cx + w * 0.26, base - 22, dx, dy + 4, 4.0, Col{88, 104, 124}, A(255));
            thickC(r, cx + w * 0.26, base - 22, dx, dy + 4, 1.6, SILVER_HI, A(190));
            fillR(r, (int)dx - 3, (int)dy - 6, 6, 12, Col{42, 58, 74}, A(250));
            fillR(r, (int)dx - 3, (int)dy - 6, 2, 12, CYAN_HI, A(190));
            double fl = 0.5 + 0.5 * std::sin(anim * 0.2 + 1.0);
            glow(r, dx, dy - 12, 18, CYAN, (int)(66 + 36 * fl));
            triC(r, dx - 3.0, dy - 7, dx + 3.0, dy - 7, dx + 0.6 * std::sin(anim * 0.32), dy - 15 - 3 * fl, CYAN_HI, 235);
            triC(r, dx - 1.4, dy - 7, dx + 1.4, dy - 7, dx, dy - 11 - 2 * fl, WHITE, 230);
        } else if (v == 2) {
            double dx = cx + w * 0.36, dy = bodyTop + 2;
            thickC(r, cx + w * 0.24, base - 24, dx, dy + 6, 4.0, Col{88, 104, 124}, A(255));
            thickC(r, cx + w * 0.24, base - 24, dx, dy + 6, 1.6, SILVER_HI, A(190));
            ellRingC(r, dx, dy, 10, 10, SILVER, A(240), 2.0, 20);
            ellArc(r, dx, dy, 10, 10, anim * 0.03, anim * 0.03 + 2.4, CYAN_HI, A(210), 1.4, 12);
            disc(r, dx, dy, 3.0, F(CYAN_HI), A(245));
            glow(r, dx, dy, 13, F(CYAN), A(60));
        } else if (v == 3) {
            double dx = cx + w * 0.34, dy = bodyTop - 6;
            thickC(r, cx + w * 0.26, base - 20, dx, dy + 8, 4.0, Col{88, 104, 124}, A(255));
            thickC(r, cx + w * 0.26, base - 20, dx, dy + 8, 1.6, SILVER_HI, A(190));
            ringC(r, dx, dy, 6.5, F(VIOLET_HI), A(240), 16);
            ringC(r, dx, dy, 4.0, F(CYAN_HI), A(220), 14);
            diamond(r, dx, dy, 2.4, 2.8, CYAN_HI, A(245));
            glow(r, dx, dy, 13, F(VIOLET), A(62));
        } else if (v == 6) {
            eyeGlyph(r, cx, bodyTop + (base - 10 - bodyTop) * 0.32, 8.0, 5.0, trim, F(glowC), A(220));
            double dx = cx + w * 0.36, dy = bodyTop - 12;
            thickC(r, cx + w * 0.28, base - 18, dx, dy, 3.0, Col{88, 104, 124}, A(255));
            tri(r, dx - 3, dy + 2, dx + 3, dy + 2, dx, dy - 10, SILVER_HI, A(245));
            diamond(r, dx, dy + 5, 2.6, 3.4, trim, A(240));
        } else {
            double dx = cx + w * 0.34, dy = bodyTop - 4;
            thickC(r, cx + w * 0.26, base - 20, dx, dy + 10, 4.0, Col{88, 104, 124}, A(255));
            thickC(r, cx + w * 0.26, base - 20, dx, dy + 10, 1.6, SILVER_HI, A(190));
            diamond(r, dx, dy, 7.0, 9.0, (v == 5) ? VIOLET : FRAME, A(240));
            diamond(r, dx, dy, 4.0, 5.2, (v == 5) ? VIOLET_HI : CYAN_HI, A(245));
            diamond(r, dx, dy, 1.8, 2.2, WHITE, A(240));
            glow(r, dx, dy, 13, (v == 5) ? VIOLET : CYAN, A(64));
        }
        if (v == 5) {
            for (int side = 0; side < 2; ++side) {
                double sx = side ? cx + w * 0.26 : cx - w * 0.26;
                double d = side ? 1 : -1;
                SDL_Point wg[4] = {
                    {(int)sx, (int)(bodyTop + 6)}, {(int)(sx + d * w * 0.42), (int)(bodyTop - 12)},
                    {(int)(sx + d * w * 0.5), (int)(bodyTop + 6)}, {(int)(sx + d * w * 0.22), (int)(bodyTop + 22)}
                };
                polyC(r, wg, 4, Col{110, 130, 152}, A(240));
                lineC(r, sx, bodyTop + 6, sx + d * w * 0.42, bodyTop - 12, SILVER_HI, A(200));
                lineC(r, sx + d * 8, bodyTop + 8, sx + d * w * 0.38, bodyTop + 14, VIOLET_HI, A(160));
            }
        }
    }
    // ambient glow
    if (physical) glow(r, cx, bodyTop + 8, w * 0.8, glowC, (int)(22 + 14 * std::sin(anim * 0.05 + p.x * 0.02)), 0.9);
    else {
        // spectral shimmer band + faint floor reflection
        double sh = 0.5 + 0.5 * std::sin(anim * 0.06 + p.x * 0.03);
        quad(r, cx - w * 0.34, base - h * 0.55, cx + w * 0.34, base - h * 0.55, cx + w * 0.30, base - h * 0.30, cx - w * 0.30, base - h * 0.30, (v == 5) ? VIOLET_HI : CYAN_HI, (int)(18 + 16 * sh));
        lineC(r, cx, base - 2, cx, base + 16, (v == 5) ? VIOLET_HI : CYAN_HI, 56);
        glow(r, cx, base + 2, 22, (v == 5) ? VIOLET : CYAN, (int)(30 + 16 * sh), 0.5);
        star(r, cx + w * 0.36, base - h * 0.74, 4.4 + 2.2 * sh, WHITE, (int)(110 + 100 * sh));
    }
}

// 1C sleeping Eyegore idol — physical 3D statue on its solid (never a floor button)
static inline void drawEyegoreIdol(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double w = p.w > 0 ? p.w : 42.0, h = p.h > 0 ? p.h : 50.0;
    double cx = p.x, base = p.y + h * 0.5;
    ch3::Ch3Rect sup;
    bool physical = findSupportSolid(s, p.x, p.y, sup);
    if (physical) {
        double H = std::min(16.0, std::max(12.0, sup.h * 0.38));
        base = sup.y + sup.h - H * 0.72;
        ellipseC(r, cx + 3, base - 1, w * 0.5, 5.0, SHADOW_C, 115);
    } else {
        drawSpectralRing(s, cx, base - 2, CYAN, 31);
    }
    double al = physical ? 1.0 : 0.5;
    auto A = [&](int a) -> int { return ch3::clampi((int)(a * al), 0, 255); };
    // plinth
    if (physical) {
        vgrad(r, (int)(cx - w * 0.5), (int)(base - 10), (int)w, 12, Col{54, 62, 78}, 255, Col{16, 22, 32}, 255);
        fillR(r, (int)(cx - w * 0.5), (int)(base - 10), (int)w, 2, ROSE, 240);
        fillR(r, (int)(cx - w * 0.5), (int)(base - 10), (int)w, 1, KEYLIGHT, 160);
        fillR(r, (int)(cx - w * 0.5), (int)(base), (int)w, 1, ROSE_LO, 230);
        diamond(r, cx, base - 4, 4.6, 4.4, ROSE_HI, 230);
    } else {
        ellRingC(r, cx, base - 3, w * 0.44, 7, CYAN_HI, 150, 1.6, 22);
    }
    // squat idol body
    double bodyTop = base - 10 - h * 0.55;
    SDL_Point body[8] = {
        {(int)(cx - w * 0.40), (int)(base - 11)}, {(int)(cx - w * 0.44), (int)(bodyTop + 14)},
        {(int)(cx - w * 0.34), (int)(bodyTop + 2)}, {(int)(cx - w * 0.16), (int)(bodyTop)},
        {(int)(cx + w * 0.16), (int)(bodyTop)}, {(int)(cx + w * 0.34), (int)(bodyTop + 2)},
        {(int)(cx + w * 0.44), (int)(bodyTop + 14)}, {(int)(cx + w * 0.40), (int)(base - 11)}
    };
    polyC(r, body, 8, Col{104, 118, 136}, A(255));
    tri(r, cx + w * 0.06, bodyTop, cx + w * 0.34, bodyTop + 2, cx + w * 0.42, base - 11, Col{48, 60, 78}, A(190));
    tri(r, cx - w * 0.34, bodyTop + 6, cx - w * 0.2, bodyTop + 3, cx - w * 0.24, base - 15, SILVER_HI, A(100));
    lineC(r, cx - w * 0.43, bodyTop + 4, cx - w * 0.36, bodyTop + 2, KEYLIGHT, A(200));
    lineC(r, cx + w * 0.43, bodyTop + 4, cx + w * 0.36, bodyTop + 2, RIMWARM, A(180));
    // shoulder horns
    for (int side = 0; side < 2; ++side) {
        double d = side ? 1 : -1;
        tri(r, cx + d * w * 0.36, bodyTop + 8, cx + d * w * 0.54, bodyTop - 4, cx + d * w * 0.30, bodyTop + 16, Col{66, 84, 104}, A(250));
        lineC(r, cx + d * w * 0.36, bodyTop + 8, cx + d * w * 0.54, bodyTop - 4, ROSE, A(200));
    }
    // closed eye
    double ey = bodyTop + (base - 11 - bodyTop) * 0.46;
    ellRingC(r, cx, ey, w * 0.26, h * 0.15, SILVER, A(210), 2.0, 22);
    ellRingC(r, cx, ey, w * 0.20, h * 0.11, Col{34, 44, 58}, A(245), 3.0, 20);
    lineC(r, cx - w * 0.20, ey, cx + w * 0.20, ey, Col{20, 26, 38}, A(255));
    lineC(r, cx - w * 0.20, ey, cx + w * 0.20, ey, SILVER_LO, A(190));
    glow(r, cx, ey, 14, CYAN, A((int)(25 + 15 * std::sin(anim * 0.04))));
    lineC(r, cx - w * 0.30, ey - h * 0.15, cx, ey - h * 0.20, ROSE, A(190));
    lineC(r, cx, ey - h * 0.20, cx + w * 0.30, ey - h * 0.15, ROSE, A(190));
    diamond(r, cx, bodyTop + 4, 3.6, 4.4, ROSE_HI, A(225));
    for (int k = -1; k <= 1; ++k) diamond(r, cx + k * 11, base - 6, 2.6, 2.8, ROSE_HI, A(200));
    if (!physical) {
        double sh = 0.5 + 0.5 * std::sin(anim * 0.06 + 1.3);
        quad(r, cx - w * 0.4, bodyTop + 6, cx + w * 0.4, bodyTop + 6, cx + w * 0.36, base - 8, cx - w * 0.36, base - 8, CYAN_HI, (int)(18 + 14 * sh));
    }
}

static inline void drawKnight(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double w = p.w > 0 ? p.w : 44.0, h = p.h > 0 ? p.h : 62.0;
    double cx = p.x, base = p.y + h * 0.5;
    int v = p.variant % 3;
    bool crimsonTint = (s.roomId == ch3::R_2D);
    Col rimC = crimsonTint ? CRIMSON_HI : ((s.floorNum == 2) ? ROSE_HI : CYAN_HI);
    Col ghostC = mixCol(ROSE, CYAN, crimsonTint ? 0.75 : 0.35);
    ch3::Ch3Rect sup;
    bool physical = findSupportSolid(s, p.x, p.y, sup);
    if (physical) {
        double H = std::min(18.0, std::max(14.0, sup.h * 0.38));
        base = sup.y + sup.h - H * 0.72;
        ellipseC(r, cx + 4, base - 1, w * 0.5, 5.5, SHADOW_C, 115);
    } else {
        // spectral mirror echo: crimson-rose/cool knight with halo + echo ring
        drawSpectralRing(s, cx, base - 2, rimC, (int)(p.x * 0.05 + p.y * 0.03));
        glow(r, cx, base - h * 0.5, w * 1.05, ghostC, 48, 1.0);
    }
    double al = physical ? 1.0 : 0.48;
    auto A = [&](int a) -> int { return ch3::clampi((int)(a * al), 0, 255); };
    auto F = [&](const Col& c) -> Col { return physical ? c : mixCol(c, rimC, 0.45); };
    Col plume = crimsonTint ? CRIMSON_HI : ((v == 0) ? ROSE_HI : ((v == 1) ? CRIMSON_HI : ROSE));
    if (!physical) {
        // halo ring behind the spectral knight
        ellRingC(r, cx, base - h * 0.52, w * 0.66, h * 0.58, rimC, 120, 2.0, 28);
        ellRingC(r, cx, base - h * 0.52, w * 0.5, h * 0.44, SILVER_HI, 80, 1.3, 22);
        for (int k = 0; k < 5; ++k) {
            double t = (double)k / 4.0;
            fillR(r, (int)(cx - w * 0.44 + k), (int)(base - h * (0.78 + 0.18 * t)), (int)(w * 0.88 - k * 2), 3, rimC, 22 - k * 4);
        }
    } else {
        vgrad(r, (int)(cx - w * 0.5), (int)(base - 12), (int)w, 14, Col{56, 60, 76}, 255, Col{14, 18, 28}, 255);
        fillR(r, (int)(cx - w * 0.5), (int)(base - 12), (int)w, 2, ROSE, 240);
        fillR(r, (int)(cx - w * 0.5), (int)(base - 12), (int)w, 1, KEYLIGHT, 160);
        fillR(r, (int)(cx - w * 0.5), (int)(base), (int)w, 1, ROSE_LO, 235);
        diamond(r, cx, base - 5, 5.0, 4.6, ROSE_HI, 235);
    }
    // legs
    for (int side = 0; side < 2; ++side) {
        double lx = cx + (side ? 5 : -11);
        vgrad(r, (int)lx, (int)(base - 34), 7, 19, F(Col{112, 126, 144}), A(255), F(Col{46, 58, 74}), A(255));
        fillR(r, (int)lx, (int)(base - 34), 2, 19, KEYLIGHT, A(150));
        fillR(r, (int)lx, (int)(base - 21), 7, 3, ROSE_LO, A(230));
        fillR(r, (int)lx - 2, (int)(base - 18), 11, 5, F(Col{72, 86, 104}), A(255));
        fillR(r, (int)lx - 2, (int)(base - 18), 11, 1, KEYLIGHT, A(180));
    }
    // cuirass
    double torsoTop = base - 50;
    SDL_Point torso[6] = {
        {(int)(cx - w * 0.30), (int)(base - 18)}, {(int)(cx - w * 0.34), (int)(torsoTop + 8)},
        {(int)(cx - w * 0.22), (int)(torsoTop)}, {(int)(cx + w * 0.22), (int)(torsoTop)},
        {(int)(cx + w * 0.34), (int)(torsoTop + 8)}, {(int)(cx + w * 0.30), (int)(base - 18)}
    };
    polyC(r, torso, 6, F(Col{142, 156, 174}), A(255));
    tri(r, cx + w * 0.04, torsoTop, cx + w * 0.22, torsoTop, cx + w * 0.30, base - 18, F(Col{66, 80, 98}), A(200));
    lineC(r, cx - w * 0.33, torsoTop + 4, cx - w * 0.31, base - 20, KEYLIGHT, A(190));
    lineC(r, cx + w * 0.34, torsoTop + 6, cx + w * 0.31, base - 18, RIMWARM, A(180));
    eyeGlyph(r, cx, torsoTop + 15, 8.5, 5.0, ROSE, F(rimC), A((int)(190 + 50 * (0.5 + 0.5 * std::sin(anim * 0.05 + p.x * 0.02)))));
    fillR(r, (int)(cx - w * 0.3), (int)(base - 23), (int)(w * 0.6), 4, ROSE_LO, A(245));
    fillR(r, (int)(cx - w * 0.3), (int)(base - 23), (int)(w * 0.6), 1, ROSE, A(220));
    diamond(r, cx, base - 21, 4.0, 4.4, F(SILVER_HI), A(235));
    // pauldrons
    for (int side = 0; side < 2; ++side) {
        double d = side ? 1 : -1;
        SDL_Point pd[5] = {
            {(int)(cx + d * w * 0.26), (int)(torsoTop + 2)}, {(int)(cx + d * w * 0.50), (int)(torsoTop + 4)},
            {(int)(cx + d * w * 0.54), (int)(torsoTop + 14)}, {(int)(cx + d * w * 0.34), (int)(torsoTop + 15)},
            {(int)(cx + d * w * 0.24), (int)(torsoTop + 10)}
        };
        polyC(r, pd, 5, F(Col{170, 184, 200}), A(255));
        lineC(r, cx + d * w * 0.26, torsoTop + 4, cx + d * w * 0.5, torsoTop + 6, KEYLIGHT, A(220));
        lineC(r, cx + d * w * 0.34, torsoTop + 15, cx + d * w * 0.54, torsoTop + 14, ROSE, A(220));
        diamond(r, cx + d * w * 0.44, torsoTop + 9, 3.0, 3.4, F(plume), A(235));
    }
    // helmet
    double hy = torsoTop - 9;
    ellipseC(r, cx, hy, w * 0.24, h * 0.15, F(Col{150, 164, 182}), A(255));
    ellipseC(r, cx - w * 0.06, hy - 3, w * 0.13, h * 0.08, SILVER_HI, A(160));
    fillR(r, (int)(cx - w * 0.17), (int)(hy + 1), (int)(w * 0.34), 4, Col{16, 24, 36}, A(250));
    fillR(r, (int)(cx - w * 0.14), (int)(hy + 2), (int)(w * 0.28), 1, F(rimC), A((int)(150 + 90 * (0.5 + 0.5 * std::sin(anim * 0.06 + p.y * 0.02)))));
    {
        SDL_Point pl[4] = {{(int)cx, (int)(hy - h * 0.14)}, {(int)(cx + w * 0.14), (int)(hy - h * 0.30)},
                           {(int)(cx + w * 0.06), (int)(hy - h * 0.32)}, {(int)cx, (int)(hy - h * 0.17)}};
        polyC(r, pl, 4, F(plume), A(240));
        lineC(r, cx, hy - h * 0.16, cx + w * 0.12, hy - h * 0.3, RIMWARM, A(190));
    }
    // sword point-down + shield
    {
        double sx = cx - w * 0.42, sy0 = torsoTop - 4, sy1 = base - 12;
        thickC(r, sx, sy0, sx, sy1, 3.6, F(SILVER), A(255));
        thickC(r, sx, sy0, sx, sy1, 1.4, SILVER_HI, A(230));
        fillR(r, (int)sx - 5, (int)sy0 + 2, 10, 3, ROSE, A(240));
        tri(r, sx - 3.4, sy1, sx + 3.4, sy1, sx, sy1 + 9, F(SILVER_HI), A(245));
        diamond(r, sx, sy0 - 2, 2.8, 3.4, F(SILVER_HI), A(235));
        double shx = cx + w * 0.36, shy = torsoTop + 20;
        SDL_Point sh[6] = {{(int)(shx - 9), (int)(shy - 11)}, {(int)(shx + 9), (int)(shy - 11)},
                           {(int)(shx + 10), (int)(shy + 2)}, {(int)shx, (int)(shy + 14)}, {(int)(shx - 10), (int)(shy + 2)},
                           {(int)(shx - 9), (int)(shy - 11)}};
        polyC(r, sh, 5, F(Col{40, 58, 78}), A(255));
        lineC(r, shx - 9, shy - 11, shx + 9, shy - 11, ROSE, A(235));
        lineC(r, shx + 9, shy - 11, shx + 10, shy + 2, ROSE, A(220));
        lineC(r, shx + 10, shy + 2, shx, shy + 14, ROSE, A(220));
        lineC(r, shx, shy + 14, shx - 10, shy + 2, ROSE, A(220));
        lineC(r, shx - 10, shy + 2, shx - 9, shy - 11, ROSE, A(220));
        eyeGlyph(r, shx, shy - 1, 6.0, 4.0, SILVER, F(rimC), A(220));
    }
    if (!physical) {
        double sh = 0.5 + 0.5 * std::sin(anim * 0.06 + p.x * 0.03 + p.y * 0.02);
        quad(r, cx - w * 0.42, base - h * 0.58, cx + w * 0.42, base - h * 0.58, cx + w * 0.36, base - h * 0.30, cx - w * 0.36, base - h * 0.30, rimC, (int)(18 + 16 * sh));
        glow(r, cx, base - h * 0.52, w * 1.05, ghostC, (int)(34 + 20 * sh), 1.0);
        // faint reflection streak on the floor
        for (int k = 0; k < 4; ++k) fillR(r, (int)(cx - 8 + k * 4), (int)(base + 2 + k), 2, 12 - k * 2, rimC, 40 - k * 7);
        star(r, cx + w * 0.42, base - h * 0.7, 4.6 + 2.4 * sh, WHITE, (int)(110 + 100 * sh));
    } else {
        glow(r, cx, torsoTop + 10, w * 0.8, FRAME, 18, 0.9);
    }
}


static inline void drawBones(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double w = p.w > 0 ? p.w : 64.0, h = p.h > 0 ? p.h : 40.0;
    double cx = p.x, cy = p.y;
    int v = p.variant % 4;
    ellipseC(r, cx + 2, cy + h * 0.32, w * 0.48, 7.0, INK, 105);
    // scattered cloth / relic base
    quad(r, cx - w * 0.36, cy + 4, cx + w * 0.28, cy - 6, cx + w * 0.42, cy + 8, cx - w * 0.24, cy + 14, Col{44, 30, 62}, 190);
    // bones (deterministic)
    for (int k = 0; k < 7; ++k) {
        double hx = phash01((unsigned)(k * 37 + v * 17 + 5)), hy = phash01((unsigned)(k * 53 + v * 29 + 3));
        double bx = cx - w * 0.38 + hx * w * 0.76, by = cy - 6 + hy * h * 0.6;
        double a = phash01((unsigned)(k * 71 + 7)) * ch3::PI;
        double len = 9 + 9 * phash01((unsigned)(k * 13 + 2));
        thickC(r, bx - std::cos(a) * len * 0.5, by - std::sin(a) * len * 0.5,
               bx + std::cos(a) * len * 0.5, by + std::sin(a) * len * 0.5, 2.6, Col{206, 214, 222}, 245);
        thickC(r, bx - std::cos(a) * len * 0.5, by - std::sin(a) * len * 0.5,
               bx + std::cos(a) * len * 0.5, by + std::sin(a) * len * 0.5, 1.0, WHITE, 190);
        disc(r, bx - std::cos(a) * len * 0.5, by - std::sin(a) * len * 0.5, 2.2, Col{190, 200, 210}, 245);
        disc(r, bx + std::cos(a) * len * 0.5, by + std::sin(a) * len * 0.5, 2.2, Col{190, 200, 210}, 245);
    }
    // skull
    {
        double sx = cx - w * 0.16 + (v & 1 ? 6 : -4), sy = cy - h * 0.16;
        ellipseC(r, sx, sy, 11, 9.5, Col{214, 220, 228}, 255);
        ellipseC(r, sx - 3, sy - 3, 5, 3.6, WHITE, 170);
        fillR(r, (int)sx - 8, (int)(sy + 4), 16, 7, Col{200, 208, 218}, 255);
        fillR(r, (int)sx - 6, (int)(sy + 8), 3, 4, Col{196, 204, 214}, 255);
        fillR(r, (int)sx - 1, (int)(sy + 8), 3, 4, Col{196, 204, 214}, 255);
        fillR(r, (int)sx + 4, (int)(sy + 8), 3, 4, Col{196, 204, 214}, 255);
        // sockets
        ellipseC(r, sx - 4.4, sy - 1, 3.4, 3.6, Col{10, 12, 20}, 255);
        ellipseC(r, sx + 4.4, sy - 1, 3.4, 3.6, Col{10, 12, 20}, 255);
        double g = 0.5 + 0.5 * std::sin(anim * 0.06 + v * 1.7);
        fillR(r, (int)(sx - 5), (int)(sy - 2), 2, 2, VIOLET_HI, (int)(120 + 90 * g));
        fillR(r, (int)(sx + 4), (int)(sy - 2), 2, 2, VIOLET_HI, (int)(120 + 90 * g));
        fillR(r, (int)sx - 1, (int)(sy + 3), 2, 3, Col{20, 20, 28}, 255);
        // crack
        lineC(r, sx + 1, sy - 9, sx + 4, sy - 5, Col{80, 88, 100}, 200);
        lineC(r, sx + 4, sy - 5, sx + 2, sy - 2, Col{80, 88, 100}, 180);
    }
    // broken mirror shards
    for (int k = 0; k < 4; ++k) {
        double hx = phash01((unsigned)(k * 41 + v * 13 + 9)), hy = phash01((unsigned)(k * 59 + v * 7 + 1));
        double bx = cx - w * 0.3 + hx * w * 0.6, by = cy + 2 + hy * h * 0.36;
        double sz = 4.0 + 4.0 * phash01((unsigned)(k * 19 + 5));
        tri(r, bx, by - sz, bx + sz * 0.8, by + sz * 0.5, bx - sz * 0.6, by + sz * 0.3, Col{70, 104, 130}, 210);
        lineC(r, bx, by - sz, bx + sz * 0.8, by + sz * 0.5, CYAN_HI, 190);
        lineC(r, bx - sz * 0.6, by + sz * 0.3, bx, by - sz, ROSE_HI, 160);
    }
    // cold glass shard / votive (decorative: no warm flame among the bones)
    {
        double fx = cx + w * 0.24, fy = cy + 4;
        fillR(r, (int)fx - 2, (int)fy - 4, 4, 9, Col{34, 50, 66}, 240);
        fillR(r, (int)fx - 2, (int)fy - 4, 1, 9, FRAME_HI, 150);
        double fl = 0.5 + 0.5 * std::sin(anim * 0.17 + v * 1.3);
        glow(r, fx, fy - 8, 10, CYAN, (int)(22 + 18 * fl));
        diamond(r, fx, fy - 9, 2.2, 3.2, CYAN_HI, (int)(160 + 50 * fl));
    }
}

// 1A trainer wreck: broken fuselage, wing, glass shards, smoke & sparks.

// 1A trainer wreck: a 3D crashed hull embedded on the raised wreck block
// (solid 295,448,76,34). No pickup-like gold/cyan glow — smoke, embers, glass.
static inline void drawWreck(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double cx = p.x, cy = p.y;
    // ground contact AO + scorch on the raised block
    ellipseC(r, cx + 3, cy + 8, 46, 13, SHADOW_C, 120);
    ellipseC(r, cx + 2, cy + 7, 34, 9, Col{24, 12, 14}, 100);
    // --- tail fin (back-left, 3D) ---
    {
        SDL_Point fin[4] = {{(int)(cx - 40), (int)(cy + 3)}, {(int)(cx - 31), (int)(cy - 20)}, {(int)(cx - 17), (int)(cy - 15)}, {(int)(cx - 19), (int)(cy + 7)}};
        polyC(r, fin, 4, Col{122, 136, 152}, 255);
        polyC(r, (SDL_Point[]){{(int)(cx - 36), (int)(cy - 1)}, {(int)(cx - 31), (int)(cy - 18)}, {(int)(cx - 25), (int)(cy - 15)}, {(int)(cx - 27), (int)(cy - 1)}}, 4, ROSE, 235);
        lineC(r, cx - 40, cy + 3, cx - 31, cy - 20, KEYLIGHT, 235);
        lineC(r, cx - 31, cy - 20, cx - 17, cy - 15, ROSE_HI, 205);
        lineC(r, cx - 19, cy + 7, cx - 17, cy - 15, SHADOW_C, 190);
    }
    // --- broken wing (up-left, bent, with dark underside) ---
    {
        SDL_Point wg[5] = {{(int)(cx - 24), (int)(cy - 3)}, {(int)(cx - 50), (int)(cy - 25)}, {(int)(cx - 39), (int)(cy - 33)}, {(int)(cx - 12), (int)(cy - 11)}, {(int)(cx - 8), (int)(cy - 4)}};
        polyC(r, wg, 5, Col{136, 148, 164}, 255);
        polyC(r, (SDL_Point[]){{(int)(cx - 46), (int)(cy - 26)}, {(int)(cx - 39), (int)(cy - 32)}, {(int)(cx - 24), (int)(cy - 20)}, {(int)(cx - 28), (int)(cy - 16)}}, 4, Col{28, 126, 140}, 240);
        lineC(r, cx - 50, cy - 25, cx - 39, cy - 33, KEYLIGHT, 245);
        lineC(r, cx - 39, cy - 33, cx - 12, cy - 11, ROSE_HI, 190);
        tri(r, cx - 50, cy - 25, cx - 56, cy - 18, cx - 45, cy - 21, Col{140, 154, 170}, 245);
        // wing strut shadow
        thickC(r, cx - 20, cy - 10, cx - 34, cy - 22, 2.4, Col{96, 108, 124}, 220);
    }
    // --- fuselage: 3D hull (top face + front side) ---
    {
        SDL_Point hull[8] = {
            {(int)(cx - 22), (int)(cy + 3)}, {(int)(cx - 14), (int)(cy - 11)},
            {(int)(cx + 10), (int)(cy - 10)}, {(int)(cx + 32), (int)(cy - 4)},
            {(int)(cx + 39), (int)(cy + 3)}, {(int)(cx + 27), (int)(cy + 11)},
            {(int)(cx - 8), (int)(cy + 12)}, {(int)(cx - 20), (int)(cy + 9)}
        };
        polyC(r, hull, 8, Col{154, 164, 178}, 255);
        // side / underside (3D thickness)
        quad(r, cx - 20, cy + 9, cx + 27, cy + 11, cx + 24, cy + 17, cx - 14, cy + 15, Col{62, 72, 88}, 255);
        quad(r, cx - 14, cy + 15, cx + 24, cy + 17, cx + 22, cy + 19, cx - 12, cy + 17, SHADOW_C, 200);
        // soot / scorch patches on the raised hull top
        ellipseC(r, cx - 8, cy + 1, 11, 4.4, Col{28, 26, 30}, 150);
        ellipseC(r, cx + 13, cy + 3, 8, 3.6, Col{24, 20, 22}, 170);
        ellipseC(r, cx + 2, cy - 6, 7, 2.6, Col{46, 38, 38}, 120);
        // teal livery stripe + lower shade
        quad(r, cx - 18, cy + 4, cx + 30, cy + 5, cx + 26, cy + 11, cx - 8, cy + 12, Col{84, 102, 122}, 205);
        quad(r, cx - 14, cy - 2, cx + 30, cy + 1, cx + 32, cy + 4, cx - 12, cy + 2, Col{28, 126, 140}, 240);
        lineC(r, cx - 14, cy - 11, cx + 10, cy - 10, KEYLIGHT, 245);
        lineC(r, cx + 10, cy - 10, cx + 32, cy - 4, WHITE, 225);
        lineC(r, cx - 22, cy + 3, cx - 20, cy + 9, ROSE, 235);
        // cracked canopy / cockpit (dark glass with reflections)
        ellipseC(r, cx + 2, cy - 3, 12.5, 7.2, Col{18, 40, 56}, 255);
        ellRingC(r, cx + 2, cy - 3, 12.5, 7.2, SILVER, 235, 1.8, 18);
        ellArc(r, cx + 2, cy - 3, 9.5, 5.2, 0.4, 1.7, CYAN_HI, 180, 1.6, 10);
        lineC(r, cx - 2, cy - 7, cx + 3, cy - 2, CYAN_HI, 225);
        lineC(r, cx + 3, cy - 2, cx + 8, cy - 6, CYAN_HI, 195);
        lineC(r, cx + 2, cy - 3, cx + 7, cy - 2, WHITE, 185);
        fillR(r, (int)(cx - 2), (int)(cy - 5), 7, 5, Col{32, 44, 58}, 255);
        // nose crumple (3D)
        tri(r, cx + 32, cy - 4, cx + 39, cy + 3, cx + 27, cy + 11, Col{102, 114, 132}, 255);
        quad(r, cx + 32, cy - 4, cx + 39, cy + 3, cx + 34, cy + 6, cx + 29, cy + 1, Col{206, 214, 224}, 225);
        lineC(r, cx + 32, cy - 4, cx + 39, cy + 3, ROSE_HI, 220);
        // exposed engine + embers (small, not a pickup glow)
        fillR(r, (int)(cx + 20), (int)(cy + 1), 8, 7, Col{46, 40, 42}, 255);
        double em = 0.5 + 0.5 * std::sin(anim * 0.23);
        glow(r, cx + 24, cy + 4, 9 + 4 * em, ROSE, (int)(90 + 60 * em));
        fillR(r, (int)(cx + 22), (int)(cy + 3), 4, 3, AMBER_HI, (int)(170 + 60 * em));
    }
    // --- scattered debris plates & glass chips on the block ---
    for (int k = 0; k < 10; ++k) {
        double hx = phash01((unsigned)(k * 37 + 9)), hy = phash01((unsigned)(k * 53 + 3));
        double x = cx - 52 + hx * 104, y = cy + 3 + hy * 22;
        if (std::fabs(x - cx) < 30 && std::fabs(y - cy) < 10) continue;
        double sz = 3.0 + 4.0 * phash01((unsigned)(k * 19 + 5));
        double a = phash01((unsigned)(k * 23 + 7)) * ch3::PI;
        tri(r, x + std::cos(a) * sz, y + std::sin(a) * sz, x + std::cos(a + 2.2) * sz, y + std::sin(a + 2.2) * sz,
            x + std::cos(a + 4.1) * sz, y + std::sin(a + 4.1) * sz, (k & 1) ? Col{60, 86, 108} : Col{150, 164, 180}, 235);
        lineC(r, x + std::cos(a) * sz, y + std::sin(a) * sz, x + std::cos(a + 2.2) * sz, y + std::sin(a + 2.2) * sz, CYAN_HI, 180);
        lineC(r, x + std::cos(a) * sz, y + std::sin(a) * sz, x + std::cos(a + 4.1) * sz, y + std::sin(a + 4.1) * sz, ROSE_HI, 140);
    }
    // --- smoke plumes (soft, cooled) ---
    for (int k = 0; k < 4; ++k) {
        double t = std::fmod(anim * 0.012 + k * 0.25, 1.0);
        double sx = cx - 6 + std::sin(anim * 0.03 + k * 1.7) * 10 + t * 10;
        double sy = cy - 10 - t * 38;
        glow(r, sx, sy, 15 + t * 13, Col{92, 102, 120}, (int)((1 - t) * 44), 0.8);
    }
    // --- flickering sparks / emergency light ---
    for (int k = 0; k < 3; ++k) {
        double t = std::fmod(anim * 0.05 + k * 0.25, 1.0);
        double x = cx + 22 + (phash01((unsigned)(k * 31 + 7)) - 0.5) * 18;
        double y = cy - 4 - t * 26 + (phash01((unsigned)(k * 17 + 3)) - 0.5) * 8;
        star(r, x, y, 2.8 * (1 - t * 0.5), AMBER_HI, (int)((1 - t) * 210));
    }
    double blink = (anim / 18) % 2 == 0 ? 1.0 : 0.35;
    glow(r, cx - 12, cy + 1, 12, CYAN, (int)(52 * blink));
    fillR(r, (int)cx - 14, (int)(cy - 1), 4, 3, CYAN_HI, (int)(210 * blink));
    // (no star glints on the hull: wreck is a solid barricade, not a pickup)
}


// ============================================================================
//  8. PLATES, SWITCHES, TELEPATHY TILE
// ============================================================================

// 3D recessed floor plates / switches / pads. Neutral until pressed; the only
// round pressable sockets in 2B/2C are the glyph trial plates.
static inline void drawPlateRecess(SDL_Renderer* r, double x, double y, double w, double h, bool pressed, const Col& rim, int rimA) {
    // beveled recessed frame: outer lip, inner shadow, inner floor plate
    double x0 = x - w * 0.5, x1 = x + w * 0.5, y0 = y - h * 0.5, y1 = y + h * 0.5;
    // outer lip (raised stone border)
    vgrad(r, (int)x0 - 4, (int)y0 - 4, (int)(w + 8), 3, Col{46, 58, 76}, 255, Col{24, 32, 46}, 255);
    fillR(r, (int)x0 - 4, (int)y0 - 4, (int)(w + 8), 1, KEYLIGHT, 150);
    fillR(r, (int)x0 - 4, (int)y0 - 4, 3, (int)(h + 8), Col{40, 52, 70}, 255);
    fillR(r, (int)x0 - 4, (int)y0 - 4, 1, (int)(h + 8), KEYLIGHT, 120);
    fillR(r, (int)x0 - 4, (int)y1 + 1, (int)(w + 8), 3, Col{18, 24, 36}, 255);
    fillR(r, (int)x0 - 4, (int)y1 + 3, (int)(w + 8), 1, ROSE_LO, 220);
    fillR(r, (int)x1 + 1, (int)y0 - 4, 3, (int)(h + 8), Col{22, 28, 40}, 255);
    fillR(r, (int)x1 + 3, (int)y0 - 4, 1, (int)(h + 8), RIMWARM, 100);
    // recess shadow (top/left darker, bottom/right lit = sunken)
    fillR(r, (int)x0, (int)y0, (int)w, 3, SHADOW_C, 200);
    fillR(r, (int)x0, (int)y0, 3, (int)h, SHADOW_C, 170);
    fillR(r, (int)x0, (int)y1 - 2, (int)w, 2, KEYLIGHT, 90);
    fillR(r, (int)x1 - 2, (int)y0, 2, (int)h, RIMWARM, 80);
    // inner floor surface
    for (int yy = 0; yy < (int)h - 4; ++yy) {
        double t = (double)yy / (double)std::max(1, (int)h - 5);
        fillR(r, (int)x0 + 3, (int)y0 + 3 + yy, (int)w - 6, 1, mixCol(Col{18, 28, 44}, Col{8, 14, 26}, t), 250);
    }
    fillR(r, (int)x0 + 3, (int)y0 + 3, (int)w - 6, 1, rim, (int)(rimA * 0.65));
    fillR(r, (int)x0 + 3, (int)y1 - 5, (int)w - 6, 1, rim, (int)(rimA * 0.35));
    fillR(r, (int)x0 + 3, (int)y0 + 3, 1, (int)h - 8, rim, (int)(rimA * 0.45));
    fillR(r, (int)x1 - 4, (int)y0 + 3, 1, (int)h - 8, rim, (int)(rimA * 0.45));
    (void)pressed;
}

static inline void drawPlates(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const int id = s.roomId;
    for (size_t i = 0; i < s.rd().plates.size(); ++i) {
        const ch3::Ch3PlateDef& p = s.rd().plates[i];
        bool pressed = s.plate((int)i) || (p.lockId > 0 && s.lockOn(p.lockId));
        double pulse = 0.5 + 0.5 * std::sin(anim * 0.11 + i * 1.3);
        double x = p.x, y = p.y;

        // ================= SWITCHES (hidden under urns) =================
        if (p.style == ch3::PL_UNDER_POT) {
            if (p.potIndex >= 0 && !s.pot(p.potIndex)) continue;   // still hidden under an urn
            bool lit = pressed;
            // recessed stone socket
            ellRingC(r, x, y + 4, 21, 12, Col{20, 28, 40}, 245, 4.0, 26);
            ellRingC(r, x, y + 4, 21, 12, Col{56, 68, 86}, 240, 2.0, 26);
            ellRingC(r, x, y + 2, 17, 10, SHADOW_C, 200, 2.6, 24);
            ellipseC(r, x, y + 4, 14, 7.0, Col{8, 12, 20}, 245);
            // raised 3D rune button (top ellipse + front rim)
            if (!lit) {
                // near/prompted switch: the cue badge + bottom prompt carry the call to
                // action, so the prop keeps only a modest amber halo (no stacked bloom).
                glow(r, x, y + 2, 30, AMBER, (int)(40 + 30 * pulse));
                glow(r, x, y + 2, 16, AMBER_HI, (int)(24 + 20 * pulse));
                quad(r, x - 9, y - 30, x + 9, y - 30, x + 14, y + 2, x - 14, y + 2, AMBER, (int)(20 + 10 * pulse));
                for (int k = 0; k < 2; ++k) {
                    double a = anim * 0.06 + k * ch3::PI;
                    star(r, x + std::cos(a) * (19 + 2 * pulse), y + 2 + std::sin(a) * 8, 3.2 + 1.4 * pulse, AMBER_HI, (int)(96 + 76 * pulse));
                }
                // button side (3D height)
                fillR(r, (int)(x - 11), (int)(y - 1), 22, 5, Col{96, 64, 34}, 255);
                fillR(r, (int)(x - 11), (int)(y + 3), 22, 2, Col{30, 20, 12}, 245);
                ellipseC(r, x, y - 2, 11, 6.2, Col{150, 102, 50}, 255);
                ellipseC(r, x, y - 3, 10.4, 5.8, Col{236, 178, 92}, 255);
                ellipseC(r, x - 2.4, y - 4.2, 7.0, 3.6, Col{255, 224, 158}, 225);
                ellRingC(r, x, y - 3, 10.4, 5.8, ROSE_HI, 235, 1.4, 22);
                diamond(r, x, y - 3, 4.4, 5.2, Col{90, 58, 26}, 245);
                diamond(r, x, y - 3, 3.0, 3.8, AMBER_HI, 255);
                diamond(r, x, y - 3, 1.2, 1.6, WHITE, 250);
                star(r, x - 4.6, y - 4.6, 4.6 + 2.0 * pulse, WHITE, (int)(150 + 90 * pulse));
            } else {
                glow(r, x, y + 2, 46, CYAN, 118);
                glow(r, x, y + 2, 24, CYAN_HI, 82);
                quad(r, x - 10, y - 40, x + 10, y - 40, x + 16, y + 2, x - 16, y + 2, CYAN, 44);
                // sunken button ring
                ellRingC(r, x, y + 4, 16, 9, CYAN_HI, 245, 2.4, 26);
                ellipseC(r, x, y + 5, 12, 6.4, Col{14, 40, 52}, 255);
                ellRingC(r, x, y + 5, 12, 6.4, CYAN, 240, 1.8, 22);
                diamond(r, x, y + 4, 4.8, 5.6, CYAN_HI, 255);
                diamond(r, x, y + 4, 2.0, 2.6, WHITE, 250);
                star(r, x, y + 2, 8.0 + 2.5 * pulse, WHITE, 210);
                ellRingC(r, x, y + 4, 24 + 4 * pulse, 13 + 2 * pulse, CYAN_HI, (int)(110 + 80 * pulse), 1.8, 28);
            }
            continue;
        }

        // ================= 1B DARK BRIDGE SLAB =================
        if (p.style == ch3::PL_BRIDGE) {
            bool lit = pressed;
            Col rimC = lit ? CYAN_HI : Col{124, 122, 176};
            drawPlateRecess(r, x, y, 56, 24, lit, rimC, 210);
            // dark indigo slab surface
            for (int yy = 0; yy < 16; ++yy) {
                double t = (double)yy / 15.0;
                fillR(r, (int)x - 25, (int)y - 9 + yy, 50, 1, mixCol(lit ? Col{24, 70, 86} : Col{26, 28, 68}, lit ? Col{10, 34, 48} : Col{10, 12, 34}, t), 248);
            }
            // slab bevel (raised above channel: top/left light, bottom/right dark)
            fillR(r, (int)x - 25, (int)y - 9, 50, 1, lit ? CYAN_HI : Col{140, 138, 196}, 215);
            fillR(r, (int)x - 25, (int)y - 9, 1, 16, lit ? CYAN_HI : Col{140, 138, 196}, 180);
            fillR(r, (int)x - 25, (int)y + 6, 50, 1, INK, 220);
            fillR(r, (int)x + 24, (int)y - 9, 1, 16, INK, 200);
            // eye rune + slab seams
            diamond(r, x, y, 12, 7.6, Col{8, 10, 30}, 255);
            diamondO(r, x, y, 12, 7.6, lit ? CYAN_HI : VIOLET_HI, 225);
            eyeGlyph(r, x, y, 7.0, 4.2, lit ? CYAN_HI : VIOLET_HI, lit ? CYAN_HI : VIOLET, lit ? 245 : 175);
            lineC(r, x - 25, y - 9, x - 17, y + 7, ROSE_LO, 150);
            lineC(r, x + 25, y - 9, x + 17, y + 7, ROSE_LO, 150);
            if (!lit) {
                glow(r, x, y, 26, VIOLET, (int)(26 + 26 * pulse));
                for (int k = 0; k < 2; ++k) chevron(r, x, y + 12 + 2 * std::sin(anim * 0.08 + k), 7.0, ch3::PI * 0.5, VIOLET_HI, (int)(100 + 60 * pulse), 1.6);
            } else {
                glow(r, x, y, 40, CYAN, 110, 0.65);
                star(r, x, y, 10.0 + 3.0 * pulse, WHITE, 225);
                ellRingC(r, x, y, 32 + 4 * pulse, 17 + 2 * pulse, CYAN_HI, 140, 2.0, 30);
            }
            continue;
        }

        // ================= 1L FLOOR TILE (idle / near / pressed states) =================
        if (p.style == ch3::PL_FLOOR) {
            bool lit = pressed;
            double dpx = s.px() - x, dpy = s.py() - y;
            bool near = (dpx * dpx + dpy * dpy) < 78.0 * 78.0;
            if (lit) {
                // pressed: full golden-cyan pillar + flare + light link to the east door
                glow(r, x, y, 72, GOLD, (int)(130 + 40 * pulse));
                glow(r, x, y, 46, CYAN_HI, (int)(70 + 30 * pulse));
                // pillar of light
                for (int k = 0; k < 4; ++k) {
                    int ww = 26 - k * 5;
                    quad(r, x - ww, y - 4, x + ww, y - 4, x + ww * 0.5, y - 150 - 12 * pulse, x - ww * 0.5, y - 150 - 12 * pulse, (k & 1) ? AMBER_HI : CYAN_HI, 46 - k * 7);
                }
                // light link across the floor to the east door (1M unlock)
                {
                    double ex = 740.0, ey = 300.0;
                    for (int k = 0; k < 3; ++k) {
                        double t = (k + 0.5) / 3.0;
                        double lx = x + (ex - x) * t, ly = y + (ey - y) * t + std::sin(t * 9.0 + anim * 0.18) * 6.0;
                        glow(r, lx, ly, 16, AMBER_HI, 96);
                        star(r, lx, ly, 4.4 + 2.0 * pulse, WHITE, 220);
                    }
                    thickC(r, x, y, ex, ey, 4.0, AMBER, 100);
                    thickC(r, x, y, ex, ey, 1.8, AMBER_HI, 200);
                    for (int k = 0; k < 5; ++k) {
                        double t = std::fmod(anim * 0.018 + k * 0.2, 1.0);
                        star(r, x + (ex - x) * t, y + (ey - y) * t + std::sin(t * 9.0 + anim * 0.18) * 6.0, 4.6, WHITE, (int)((1 - t) * 230));
                    }
                }
            } else if (near) {
                // near: brighter rune + thin rising beam + persistent STEP ring (cue adds amber ring)
                glow(r, x, y, 58, CYAN_HI, (int)(64 + 34 * pulse));
                quad(r, x - 10, y - 50, x + 10, y - 50, x + 16, y, x - 16, y, CYAN, (int)(20 + 10 * pulse));
                ellRingC(r, x, y + 2, 27 + 3 * pulse, 27 + 3 * pulse, CYAN_HI, (int)(90 + 70 * pulse), 1.8, 30);
                ellRingC(r, x, y + 2, 34 + 3 * pulse, 34 + 3 * pulse, AMBER_HI, (int)(65 + 55 * pulse), 1.4, 32);
            } else {
                // idle: dim breathing cyan/silver rune + very thin beam (still visible in the dark)
                glow(r, x, y, 34, CYAN, (int)(26 + 20 * pulse + (s.darkLevel > 0 ? 22 : 0)));
                quad(r, x - 8, y - 40, x + 8, y - 40, x + 12, y, x - 12, y, CYAN, (int)(9 + 5 * pulse));
                ellRingC(r, x, y + 2, 24 + 2 * pulse, 24 + 2 * pulse, CYAN, (int)(40 + 40 * pulse + (s.darkLevel > 0 ? 26 : 0)), 1.2, 28);
            }
            drawPlateRecess(r, x, y, 40, 40, lit, lit ? AMBER_HI : (near ? CYAN_HI : SILVER), lit ? 240 : (near ? 225 : 170));
            // raised pad (sinks when pressed)
            double padY = lit ? y + 2 : y;
            for (int yy = 0; yy < 30; ++yy) {
                double t = (double)yy / 29.0;
                Col pa = lit ? Col{80, 66, 38} : (near ? Col{30, 72, 90} : Col{20, 44, 58});
                Col pb = lit ? Col{30, 24, 14} : (near ? Col{8, 26, 40} : Col{7, 16, 26});
                fillR(r, (int)x - 15, (int)padY - 15 + yy, 30, 1, mixCol(pa, pb, t), 252);
            }
            fillR(r, (int)x - 15, (int)padY - 15, 30, 1, lit ? AMBER_HI : (near ? CYAN_HI : SILVER), 240);
            fillR(r, (int)x - 15, (int)padY - 15, 1, 30, lit ? AMBER_HI : (near ? CYAN_HI : SILVER), 200);
            fillR(r, (int)x - 15, (int)padY + 14, 30, 1, INK, 220);
            fillR(r, (int)x + 14, (int)padY - 15, 1, 30, INK, 200);
            ellRingC(r, x, padY, 11, 11, lit ? AMBER_HI : (near ? CYAN_HI : CYAN), 240, 2.2, 24);
            ellRingC(r, x, padY, 7, 7, lit ? WHITE : (near ? GOLD_HI : SILVER_LO), 220, 1.4, 18);
            diamond(r, x, padY, 4.6, 5.6, lit ? WHITE : (near ? CYAN_HI : CYAN), 250);
            // press chevrons
            for (int k = 0; k < 2; ++k) chevron(r, x, padY + 20 + k * 5, 6.0, ch3::PI * 0.5, lit ? AMBER_HI : (near ? CYAN_HI : CYAN), (lit ? 190 : (near ? 190 : 110)) - k * 50, 1.6);
            if (lit) {
                star(r, x, y, 13.0 + 4.0 * pulse, WHITE, 240);
                ellRingC(r, x, y, 30 + 4 * pulse, 30 + 4 * pulse, AMBER_HI, 185, 2.0, 28);
                for (int k = 0; k < 6; ++k) {
                    double a = k * ch3::PI / 3.0 + anim * 0.04;
                    star(r, x + std::cos(a) * 30, y + std::sin(a) * 30, 4.8 + 2.2 * pulse, AMBER_HI, 230);
                }
            } else {
                star(r, x, y, (near ? 10.0 : 6.0) + 4.0 * pulse, near ? CYAN_HI : CYAN, (int)((near ? 140 : 70) + 100 * pulse));
            }
            continue;
        }

        // ================= 2B / 2C / 1N MIRROR-GLYPH PLATES =================
        {
            bool isTrap = (p.trap != 0);
            bool isCorrect = (p.correct != 0);
            bool is1N = (id == ch3::R_1N);
            bool lit = pressed;
            double arrowAng = -ch3::PI * 0.5;
            if (id == ch3::R_2B) {
                if (p.y > 400) arrowAng = ch3::PI * 0.5;         // south
                else if (p.x < 350) arrowAng = ch3::PI;          // west
                else if (p.x > 450) arrowAng = 0.0;              // east
                else arrowAng = -ch3::PI * 0.5;                  // north
            } else if (id == ch3::R_2C) {
                if (p.x < 260) arrowAng = ch3::PI;               // west
                else if (p.y > 400) arrowAng = ch3::PI * 0.5;    // south
                else arrowAng = -ch3::PI * 0.5;                  // north
            }
            // 1N: gated eye-socket (glows only once the room is cleared / pressed).
            // Once the chest is opened the socket settles to dim silver (no gold beacon).
            // 2B/2C: trial-and-error — every glyph plate is NEUTRAL and IDENTICAL
            // (restrained amber rim + amber arrow + amber press chevrons on a cold
            // stone socket) so the steppable puzzle is the clearest interactable,
            // without pre-highlighting correct vs trap; correct/trap is revealed
            // only by the press reaction (amber-cyan vs crimson+cracks).
            bool activeGlow = false;
            if (is1N) activeGlow = s.rs->cleared;
            bool chestDone = (is1N && s.rs->chestOpened);
            Col rimC, glyphC, edgeC, innerC;
            double gk;
            if (is1N) {
                if (isTrap) { rimC = CRIMSON; glyphC = CRIMSON_HI; edgeC = CRIMSON_LO; innerC = CRIMSON_LO; gk = lit ? 1.0 : 0.36; }
                else if (chestDone) { rimC = Col{124, 136, 160}; glyphC = Col{150, 162, 184}; edgeC = SILVER_LO; innerC = Col{52, 64, 88}; gk = 0.20; }
                else if (activeGlow || lit) { rimC = GOLD_HI; glyphC = GOLD_HI; edgeC = ROSE_LO; innerC = GOLD_LO; gk = lit ? 1.0 : (0.55 + 0.45 * pulse); }
                else { rimC = Col{132, 144, 168}; glyphC = SILVER; edgeC = SILVER_LO; innerC = Col{52, 64, 88}; gk = 0.24 + 0.08 * pulse; }
            } else {
                double np = 0.5 + 0.5 * std::sin(anim * 0.08);   // shared breathing: identical on all candidates
                if (pressed && isTrap) { rimC = CRIMSON_HI; glyphC = CRIMSON_HI; edgeC = CRIMSON_LO; innerC = CRIMSON_LO; gk = 1.0; }
                else if (pressed && isCorrect) { rimC = GOLD_HI; glyphC = CYAN_HI; edgeC = ROSE_LO; innerC = GOLD_LO; gk = 1.0; }
                else { rimC = AMBER_LO; glyphC = AMBER; edgeC = Col{58, 50, 40}; innerC = Col{64, 52, 36}; gk = 0.62 + 0.12 * np; }
            }
            // recessed 3D socket (outer beveled frame + sunken slab)
            double padY = pressed ? y + 2.0 : y;      // press sink
            drawPlateRecess(r, x, padY, 44, 44, pressed, (is1N ? rimC : (pressed ? rimC : Col{134, 142, 158})), 240);
            // inner floor plate (slightly raised inside recess)
            for (int yy = 0; yy < 34; ++yy) {
                double t = (double)yy / 33.0;
                fillR(r, (int)x - 17, (int)padY - 17 + yy, 34, 1, mixCol(pressed ? mixCol(Col{26, 40, 56}, isTrap ? Col{74, 20, 28} : Col{76, 62, 34}, 0.55) : Col{20, 32, 48}, Col{8, 14, 26}, t), 250);
            }
            fillR(r, (int)x - 17, (int)padY - 17, 34, 1, rimC, (int)(140 + 100 * gk));
            fillR(r, (int)x - 17, (int)padY - 17, 1, 34, rimC, (int)(130 + 90 * gk));
            fillR(r, (int)x - 17, (int)padY + 16, 34, 1, edgeC, 230);
            fillR(r, (int)x + 16, (int)padY - 17, 1, 34, edgeC, 230);
            fillR(r, (int)x - 17, (int)padY - 17, 34, 1, KEYLIGHT, 60);
            // engraved square groove + center disc
            ellRingC(r, x, padY, 14.5, 14.5, rimC, (int)(160 + 85 * gk), 2.0, 26);
            disc(r, x, padY, 12.0, Col{8, 16, 26}, 242);
            ellRingC(r, x, padY, 12.0, 12.0, innerC, 205, 1.2, 22);
            if (is1N) {
                keyhole(r, x, padY - 1, 8.2, glyphC, (int)(160 + 85 * gk));
                eyeGlyph(r, x, padY - 2, 9.6, 6.2, rimC, glyphC, (int)(120 + 100 * gk));
            } else {
                // directional arrow glyph — identical candidate look for correct & trap
                double ux = std::cos(arrowAng), uy = std::sin(arrowAng);
                double nx = -uy, ny = ux;
                thickC(r, x - ux * 7, padY - uy * 7, x + ux * 8, padY + uy * 8, 3.0, glyphC, (int)(150 + 100 * gk));
                thickC(r, x + ux * 8, padY + uy * 8, x + ux * 1.5 + nx * 6.5, padY + uy * 1.5 + ny * 6.5, 3.0, glyphC, (int)(150 + 100 * gk));
                thickC(r, x + ux * 8, padY + uy * 8, x + ux * 1.5 - nx * 6.5, padY + uy * 1.5 - ny * 6.5, 3.0, glyphC, (int)(150 + 100 * gk));
                lineC(r, x - ux * 7, padY - uy * 7, x + ux * 8, padY + uy * 8, WHITE, (int)(90 * gk));
                diamond(r, x - ux * 11, padY - uy * 11, 2.8, 3.2, glyphC, (int)(140 + 80 * gk));
                // down-chevron press mark (all candidates share it)
                for (int k = 0; k < 2; ++k) {
                    chevron(r, x, padY + 15.5 + k * 3.6, 6.0, ch3::PI * 0.5, pressed ? (isTrap ? CRIMSON_HI : CYAN_HI) : (is1N ? SILVER : AMBER_LO), pressed ? 230 : 175, 1.6);
                }
            }
            // trap cracks appear only once the trap has been stepped on
            if (isTrap && pressed) {
                for (int k = 0; k < 4; ++k) {
                    double a = k * 1.57 + 0.5 + i;
                    crackLine(r, x + std::cos(a) * 10, padY + std::sin(a) * 8, a, 20 + 8 * phash01((unsigned)(k * 17 + i * 7)), k + 3 + (int)i,
                              CRIMSON_HI, (int)(120 + 70 * gk), 1.0, 3);
                }
            }
            // pressed / 1N-active glow (suppressed once 1N's chest is open)
            if ((activeGlow || lit) && !chestDone) {
                Col gc = is1N ? GOLD : (isTrap ? CRIMSON : GOLD);
                glow(r, x, padY, isTrap ? 34 : 42, gc, (int)((lit ? 120 : 46) + (lit ? 30 * pulse : 40 * gk)));
                if (!isTrap && (isCorrect || is1N)) {
                    ellRingC(r, x, padY, 26 + 3 * pulse, 26 + 3 * pulse, is1N ? CYAN_HI : GOLD_HI, (int)(70 + 60 * gk), 1.5, 28);
                    for (int k = 0; k < 4; ++k) {
                        double a = k * ch3::PI * 0.5 + anim * 0.03;
                        star(r, x + std::cos(a) * 27, padY + std::sin(a) * 27, 4.0 + 2.0 * gk, is1N ? GOLD_HI : CYAN_HI, (int)(80 + 110 * gk));
                    }
                }
            }
            if (lit && !chestDone) {
                star(r, x, padY, 10.0 + 3.0 * pulse, WHITE, 220);
                ellRingC(r, x, padY, 24 + 3 * pulse, 24 + 3 * pulse, isTrap ? CRIMSON_HI : (is1N ? CYAN_HI : GOLD_HI), 150, 1.6, 26);
            }
            if (isTrap && pressed) {
                glow(r, x, padY, 42, CRIMSON, (int)(90 + 50 * pulse));
                for (int k = 0; k < 6; ++k) {
                    double a = k * ch3::PI / 3.0 + anim * 0.06;
                    star(r, x + std::cos(a) * 26, padY + std::sin(a) * 26, 5.0, CRIMSON_HI, (int)(130 + 80 * pulse));
                }
            }
        }
    }
}

// 1H telepathy: flush mirror-pool pad (walkable, interactive) — no standing mirror.
static inline void drawTelepathyTile(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const ch3::Ch3View& v = *s.v;
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        if (p.type != ch3::PROP_TELEPATHY) continue;
        double x = p.x, y = p.y + 4.0;
        bool used = s.rs->telepathyUsed;
        int pulse = v.telepathyPulse;
        double breath = 0.5 + 0.5 * std::sin(anim * 0.075);
        double g = used ? 0.28 : (0.55 + 0.45 * breath);
        if (pulse > 0) g = 1.0;
        glow(r, x, y, 48 + (pulse > 0 ? 34 * (pulse / 60.0) : 0), (pulse > 0 ? CYAN : AMBER), (int)(44 + (used ? 10 : 66) * g));
        glow(r, x, y, 34, CYAN, (int)((used ? 10 : 40) * g));
        // flush violet/pewter inlaid border (echo tile: violet mirror language)
        ellRingC(r, x, y, 25, 21, VIOLET_LO, 240, 2.8, 34);
        ellRingC(r, x, y, 23.5, 19.5, VIOLET, 220, 1.5, 34);
        ellRingC(r, x, y, 27, 23, VIOLET_LO, 120, 1.2, 34);
        ellRingC(r, x - 1, y - 2, 24, 20, KEYLIGHT, 70, 1.0, 30);
        // mirror-pool glass
        for (int yy = -18; yy <= 18; ++yy) {
            double t = (double)(yy + 18) / 36.0;
            double hw = 22.0 * std::sqrt(std::max(0.0, 1.0 - std::pow((double)yy / 19.0, 2.0)));
            if (hw < 1.0) continue;
            Col c = mixCol(used ? Col{40, 62, 80} : Col{64, 120, 146}, Col{10, 24, 42}, t);
            fillR(r, (int)(x - hw), (int)(y + yy), (int)(hw * 2), 1, c, 244);
        }
        // rune rings + eye glyph
        ellRingC(r, x, y, 14, 12, used ? SILVER_LO : CYAN, (int)(140 + 100 * g), 2.0, 26);
        ellRingC(r, x, y, 9, 7.6, used ? SILVER_LO : CYAN_HI, (int)(110 + 100 * g), 1.4, 22);
        eyeGlyph(r, x, y, 8.0, 5.0, used ? SILVER_LO : CYAN_HI, used ? SILVER_LO : CYAN_HI, (int)(120 + 110 * g));
        // specular sweep
        ellArc(r, x, y, 19, 16, 0.3, 1.4, WHITE, 130, 1.6, 14);
        fillR(r, (int)(x - 12), (int)(y - 12), 3, 8, WHITE, 120);
        // ripples
        for (int k = 0; k < 3; ++k) {
            double ph = std::fmod(anim * 0.009 + k * 0.333, 1.0);
            double rr = 15 + ph * (used ? 24 : 38);
            int a = (int)((1.0 - ph) * (used ? 45 : 110) * (pulse > 0 ? 1.4 : 1.0));
            ellRingC(r, x, y, rr, rr * 0.78, used ? SILVER : CYAN_HI, a, 1.4, 30);
        }
        // press chevrons (step cue)
        if (!used) {
            for (int k = 0; k < 2; ++k) chevron(r, x, y + 19 + k * 4, 6.0, ch3::PI * 0.5, CYAN_HI, (int)((120 + 70 * g) - k * 40), 1.6);
        }
        // pulse burst
        if (pulse > 0) {
            double k2 = 1.0 - ch3::clamp01(pulse / 60.0);
            for (int j = 0; j < 3; ++j) {
                double rr = 18 + (k2 + j * 0.14) * 74;
                int a = (int)(220 * (1.0 - (k2 + j * 0.14)));
                if (a > 4) ellRingC(r, x, y, rr, rr * 0.76, CYAN_HI, a, 2.2, 36);
            }
            for (int j = 0; j < 10; ++j) {
                double a = j * (ch3::PI * 0.2) + anim * 0.02;
                double rr = 22 + k2 * 58;
                star(r, x + std::cos(a) * rr, y + std::sin(a) * rr * 0.76 - k2 * 10, 4.0 + 2.0 * (1 - k2), WHITE, (int)(210 * (1 - k2)));
            }
            glow(r, x, y, 84 + 30 * k2, CYAN_HI, (int)(100 * (1 - k2)));
        }
        if (!used) {
            double a = anim * 0.05;
            star(r, x + std::cos(a) * 26, y + std::sin(a) * 17, 4.4 + 2.4 * breath, AMBER_HI, (int)(110 + 100 * breath));
        }
    }
}


// ============================================================================
//  9. POTS / URNS + BRAZIERS
// ============================================================================

// 3D glazed ceramic urns: cold celadon / blue-steel / violet-slate glaze with
// pewter collar + cast shadow/AO. Every unbroken urn is shootable, so it carries
// a small AMBER rune glyph; hidden-switch urns add an amber base rune ring +
// motes; the 1M key urn shows an amber keyhole. (No rainbow jars, no gold body.)
static inline void drawPotShards(const Scene& s, const ch3::Ch3PotDef& p, int idx) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    Col glaze, glazeD, glowC;
    switch (((p.variant % 3) + 3) % 3) {
        case 1: glaze = Col{110, 126, 148}; glazeD = Col{44, 54, 72}; glowC = FRAME_HI; break;
        case 2: glaze = Col{114, 108, 154}; glazeD = Col{46, 42, 80}; glowC = VIOLET_HI; break;
        default: glaze = Col{94, 134, 136}; glazeD = Col{34, 62, 66}; glowC = CYAN_HI; break;
    }
    // contact shadow + spilled light puddle
    ellipseC(r, p.x + 4, p.y + 9, 20, 8, SHADOW_C, 110);
    ellipseC(r, p.x, p.y + 8, 15, 6.5, INK, 105);
    glow(r, p.x, p.y + 7, 24, glowC, (int)(30 + 12 * std::sin(anim * 0.06 + idx)));
    ellipseC(r, p.x, p.y + 8, 11, 4.6, glowC, 28);
    // glazed ceramic shards (each with a lit face + dark face)
    for (int k = 0; k < 9; ++k) {
        double hx = phash01((unsigned)(k * 37 + idx * 17 + 3)) - 0.5;
        double hy = phash01((unsigned)(k * 53 + idx * 29 + 7)) - 0.5;
        double x = p.x + hx * 34, y = p.y + 5 + hy * 17;
        double sz = 4.0 + 4.0 * phash01((unsigned)(k * 71 + idx * 11 + 5));
        double a = phash01((unsigned)(k * 23 + idx * 7 + 1)) * 6.28;
        double ax = x + std::cos(a) * sz, ay = y + std::sin(a) * sz * 0.62;
        double bx = x + std::cos(a + 2.2) * sz, by = y + std::sin(a + 2.2) * sz * 0.62;
        double cxp = x + std::cos(a + 4.1) * sz, cyp = y + std::sin(a + 4.1) * sz * 0.62;
        tri(r, ax, ay, bx, by, cxp, cyp, glazeD, 245);
        tri(r, ax, ay, bx, by, x, y - 1, glaze, 235);
        lineC(r, ax, ay, bx, by, glowC, 190);
        lineC(r, x, y - 1, ax, ay, WHITE, 140);
        if (k == 0) { // pewter collar fragment
            lineC(r, ax, ay, cxp, cyp, FRAME_HI, 215);
            lineC(r, ax, ay + 1, cxp, cyp + 1, FRAME_LO, 200);
        }
        if (k < 2) star(r, x, y, 3.0 + 1.4 * std::sin(anim * 0.07 + k * 1.7), glowC, 110);
    }
    for (int k = 0; k < 6; ++k) {
        double x = p.x + (phash01((unsigned)(k * 19 + idx * 13 + 2)) - 0.5) * 40;
        double y = p.y + (phash01((unsigned)(k * 31 + idx * 5 + 9)) - 0.5) * 22 + 5;
        fillR(r, (int)x, (int)y, 2, 2, (k & 1) ? glowC : SILVER, 130);
    }
    for (int k = 0; k < 3; ++k) {
        double t = std::fmod(anim * 0.015 + k * 0.33 + idx * 0.17, 1.0);
        glow(r, p.x + std::sin(anim * 0.04 + k * 2.0) * 7, p.y - 2 - t * 22, 8 + 4 * t, glowC, (int)((1 - t) * 55), 0.9);
    }
}

static inline void drawUrn(const Scene& s, const ch3::Ch3PotDef& p, int idx) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    int v = ((p.variant % 3) + 3) % 3;
    Col glazeA, glazeB, glazeHi, glowC;
    switch (v) {
        case 1: glazeA = Col{124, 140, 162}; glazeB = Col{48, 58, 78}; glazeHi = Col{206, 220, 238}; glowC = FRAME_HI; break;
        case 2: glazeA = Col{126, 118, 168}; glazeB = Col{48, 44, 86}; glazeHi = Col{206, 200, 242}; glowC = VIOLET_HI; break;
        default: glazeA = Col{104, 148, 148}; glazeB = Col{32, 68, 72}; glazeHi = Col{198, 240, 236}; glowC = CYAN_HI; break;
    }
    double x = p.x, y = p.y;
    double bob = std::sin(anim * 0.05 + idx * 1.7) * 0.6;
    bool switchUrn = (p.hidesSwitch >= 0);
    bool keyUrn = (p.drop == 2);
    // Interactive signal discipline: ordinary urns stay cold ceramic at idle and only
    // show a restrained amber glyph/rim when the player is near; hidden-switch urns
    // always carry the amber base rune ring; the 1M key urn shows a cold engraved
    // keyhole at idle and an amber keyhole glint only when near/prompted.
    double dpx = s.px() - x, dpy = s.py() - y;
    bool nearP = (dpx * dpx + dpy * dpy) < 68.0 * 68.0;
    // cast shadow (lower-right) + contact AO + glossy floor reflection
    castShadow(r, x - 9, y - 9, 18, 24, 9, 10, 86);
    ellipseC(r, x, y + 14, 12.5, 4.8, SHADOW_C, 120);
    ellipseC(r, x - 1, y + 13.2, 8.5, 3.0, glowC, 32);
    // ---- foot / base ring (pewter + dark ceramic) ----
    fillR(r, (int)(x - 8), (int)(y + 10), 16, 4, Col{34, 40, 50}, 255);
    fillR(r, (int)(x - 8), (int)(y + 10), 16, 1, FRAME_HI, 185);
    fillR(r, (int)(x - 7), (int)(y + 13), 14, 1, FRAME_LO, 215);
    ellipseC(r, x, y + 11, 9.0, 3.4, glazeB, 255);
    // ---- body: glazed ceramic (lit left, dark right) ----
    double by = y + bob;
    if (v == 0) {
        // tall slender amphora
        ellipseC(r, x, by + 1, 9.6, 11.4, glazeB, 255);
        ellipseC(r, x - 0.8, by, 9.0, 10.8, glazeA, 255);
        ellipseC(r, x - 3.4, by - 3.0, 3.2, 5.6, glazeHi, 170);
        // neck
        fillR(r, (int)(x - 3.4), (int)(by - 11), 7, 6, glazeB, 255);
        fillR(r, (int)(x - 3.4), (int)(by - 11), 4, 6, glazeA, 255);
        fillR(r, (int)(x - 3.4), (int)(by - 11), 1, 6, glazeHi, 200);
    } else if (v == 1) {
        // round wide urn
        ellipseC(r, x, by + 2, 11.6, 10.4, glazeB, 255);
        ellipseC(r, x - 0.8, by + 1, 11.0, 9.8, glazeA, 255);
        ellipseC(r, x - 4.0, by - 1.8, 4.0, 5.4, glazeHi, 170);
        fillR(r, (int)(x - 3.4), (int)(by - 9), 7, 5, glazeB, 255);
        fillR(r, (int)(x - 3.4), (int)(by - 9), 4, 5, glazeA, 255);
        fillR(r, (int)(x - 3.4), (int)(by - 9), 1, 5, glazeHi, 200);
    } else {
        // handled amphora
        ellipseC(r, x, by + 2, 9.6, 10.8, glazeB, 255);
        ellipseC(r, x - 0.8, by + 1, 9.0, 10.2, glazeA, 255);
        ellipseC(r, x - 3.4, by - 2.0, 3.2, 5.2, glazeHi, 170);
        fillR(r, (int)(x - 3.0), (int)(by - 10), 6, 5, glazeB, 255);
        fillR(r, (int)(x - 3.0), (int)(by - 10), 3, 5, glazeA, 255);
        for (int side = 0; side < 2; ++side) {
            double d = side ? 1 : -1;
            ellArc(r, x + d * 9.0, by - 5, 4.2, 4.6, side ? -1.2 : ch3::PI - 1.2, side ? 1.2 : ch3::PI + 1.2, glazeB, 250, 2.6, 10);
            ellArc(r, x + d * 9.0, by - 5, 4.2, 4.6, side ? -1.1 : ch3::PI - 1.1, side ? 1.1 : ch3::PI + 1.1, glazeA, 220, 1.4, 8);
        }
    }
    // glaze shading: right side dark, vertical specular streak, inner glow
    ellipseC(r, x + 4.4, by + 2, 3.4, 7.6, glazeB, 130);
    fillR(r, (int)(x - 5.6), (int)(by - 6), 2, 12, WHITE, 155);
    fillR(r, (int)(x - 7.4), (int)(by - 3), 1, 7, WHITE, 110);
    ellipseC(r, x + 5.0, by - 2.0, 2.6, 4.2, glowC, 80);
    // painted band (cold silver wave + dots) and pewter collar ring
    for (int k = 0; k < 7; ++k) {
        double a = -1.15 + k * 0.38;
        double bx = x + std::sin(a) * 9.4, byy = by + 4.2 + std::cos(a) * 2.4;
        diamond(r, bx, byy, 1.8, 2.0, FRAME_HI, 195);
    }
    fillR(r, (int)(x - 8.4), (int)(by + 2.2), 17, 1, FRAME, 225);
    fillR(r, (int)(x - 8.0), (int)(by + 3.2), 16, 1, FRAME_LO, 210);
    // pewter collar / rim
    fillR(r, (int)(x - 7.2), (int)(by - 13.6), 14, 3, Col{104, 120, 140}, 255);
    fillR(r, (int)(x - 7.2), (int)(by - 13.6), 14, 1, FRAME_HI, 235);
    fillR(r, (int)(x - 6.6), (int)(by - 10.4), 13, 1, FRAME_LO, 225);
    // rim inner (dark opening)
    ellipseC(r, x, by - 12.4, 5.6, 1.8, Col{16, 12, 12}, 235);
    // key urn idle tell: cold engraved keyhole mark (no warm pre-halo)
    if (keyUrn) keyhole(r, x, by + 2.6, 4.2, FRAME_HI, 145);
    // near prompt: restrained amber glyph + faint base rim (ordinary / key / switch)
    if (nearP) {
        glow(r, x, by - 1.2, 9, AMBER_LO, 36);
        diamond(r, x, by - 1.2, 2.4, 3.0, AMBER, 230);
        diamond(r, x, by - 1.2, 1.1, 1.5, AMBER_HI, 245);
        ellRingC(r, x, y + 12.6, 11.4, 4.2, AMBER_LO, 105, 1.2, 20);
        double tw = 0.5 + 0.5 * std::sin(anim * 0.06 + idx * 2.3);
        if (tw > 0.55) star(r, x - 5.4, by - 10.2, 2.6 + 1.6 * tw, AMBER_HI, (int)(58 + 76 * tw));
    }
    // hidden-switch tell: amber rune ring at the base + rising motes (always visible)
    if (switchUrn) {
        double gp = 0.5 + 0.5 * std::sin(anim * 0.1 + idx);
        glow(r, x, y + 13.5, 18, AMBER, (int)(62 + 50 * gp));
        ellRingC(r, x, y + 13.2, 12.5 + gp, 4.6 + gp * 0.5, AMBER_HI, (int)(160 + 90 * gp), 1.6, 22);
        diamond(r, x, y + 13.2, 2.8, 2.4, AMBER_HI, (int)(170 + 80 * gp));
        for (int k = 0; k < 2; ++k) {
            double ph = std::fmod(anim * 0.013 + k * 0.5 + idx * 0.17, 1.0);
            star(r, x + (k ? 8 : -7) + std::sin(anim * 0.05 + k * 2) * 3, y + 8 - ph * 26, 2.6, AMBER_HI, (int)((1 - ph) * 170));
        }
    } else if (keyUrn && nearP) {
        // amber keyhole glint on the front of the key urn — only when near/prompted
        double gp = 0.5 + 0.5 * std::sin(anim * 0.1 + idx * 1.3);
        glow(r, x, by + 4, 13, AMBER, (int)(56 + 44 * gp));
        keyhole(r, x, by + 2.6, 4.6, AMBER_HI, (int)(170 + 70 * gp));
        for (int k = 0; k < 2; ++k) {
            double ph = std::fmod(anim * 0.013 + k * 0.5 + idx * 0.17, 1.0);
            star(r, x + (k ? 9 : -8) + std::sin(anim * 0.05 + k * 2) * 3, y + 6 - ph * 24, 2.6, AMBER_HI, (int)((1 - ph) * 160));
        }
    }
}


static inline void drawPots(const Scene& s) {
    for (size_t i = 0; i < s.rd().pots.size(); ++i) {
        const ch3::Ch3PotDef& p = s.rd().pots[i];
        if (s.pot((int)i)) drawPotShards(s, p, (int)i);
        else drawUrn(s, p, (int)i);
    }
}


static inline void drawBraziers(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    for (size_t i = 0; i < s.rd().braziers.size(); ++i) {
        const ch3::Ch3BrazierDef& b = s.rd().braziers[i];
        bool lit = s.pot((int)i);
        double x = b.x, y = b.y;
        double fl = 0.5 + 0.5 * std::sin(anim * 0.19 + i * 1.7);
        // cast shadow + contact AO
        castShadow(r, x - 16, y - 2, 32, 22, 12, 13, 92);
        groundAO(r, x - 16, y - 2, 32, 22, 100);
        if (lit) {
            glow(r, x, y + 4, 62 + 8 * fl, AMBER, (int)(74 + 34 * fl), 0.78);
            ellipseC(r, x, y + 10, 26, 10, AMBER, (int)(34 + 16 * fl));
        }
        // 3D tripod legs (dark iron with rose-gold caps + feet)
        for (int k = -1; k <= 1; ++k) {
            double lx0 = x + k * 10, ly0 = y + 1;
            double lx1 = x + k * 15, ly1 = y + 15;
            thickC(r, lx0, ly0, lx1, ly1, 3.6, Col{26, 26, 32}, 255);
            thickC(r, lx0 - 0.6, ly0, lx1 - 0.6, ly1, 1.4, Col{110, 118, 132}, 190);
            thickC(r, lx0 + 1.4, ly0, lx1 + 1.4, ly1, 1.2, Col{8, 8, 12}, 220);
            ellipseC(r, lx1 + 1, ly1 + 1, 4.6, 2.4, Col{18, 16, 20}, 250);
            fillR(r, (int)lx1 - 3, (int)ly1 - 1, 7, 2, ROSE, 230);
            diamond(r, lx1, ly1 + 1, 2.8, 2.8, ROSE_HI, 230);
        }
        // bowl: outer rim (top face) + dark inner + embossed rim band
        ellipseC(r, x, y + 2, 18.5, 8.6, Col{34, 32, 38}, 255);
        ellRingC(r, x, y + 2, 18.5, 8.6, ROSE, 245, 2.4, 28);
        ellRingC(r, x, y + 2, 15.5, 6.8, ROSE_LO, 225, 1.6, 24);
        // bowl front face (thickness)
        for (int yy = 0; yy < 7; ++yy) {
            double t = (double)yy / 6.0;
            fillR(r, (int)(x - 17 + t * 3), (int)(y + 5 + yy), (int)(34 - t * 6), 1, mixCol(Col{54, 46, 48}, Col{16, 14, 18}, t), 250);
        }
        fillR(r, (int)x - 14, (int)(y + 11), 28, 1, ROSE_LO, 230);
        for (int k = -2; k <= 2; ++k) diamond(r, x + k * 6.2, y + 8.4, 2.4, 2.8, ROSE_HI, 200);
        // inner bowl
        ellipseC(r, x, y - 1, 15.0, 6.4, Col{14, 12, 14}, 255);
        ellRingC(r, x, y - 1, 15.0, 6.4, ROSE_HI, 215, 1.6, 26);
        if (lit) {
            // glowing coals + tall layered flame
            ellipseC(r, x, y - 1, 11.5, 4.8, Col{220, 120, 52}, 250);
            ellipseC(r, x, y - 1.4, 8.0, 3.2, AMBER_HI, 250);
            double sway = std::sin(anim * 0.17 + i * 2.1) * 3.0;
            double hgt = 24 + 7 * fl;
            triC(r, x - 8, y - 2, x + 8, y - 2, x + sway * 0.4, y - 2 - hgt, Col{255, 122, 58}, 238);
            triC(r, x - 5.6, y - 2, x + 5.6, y - 2, x + sway * 0.7, y - 2 - hgt * 0.8, AMBER, 250);
            triC(r, x - 3.4, y - 2, x + 3.4, y - 2, x + sway, y - 2 - hgt * 0.55, AMBER_HI, 255);
            triC(r, x - 1.8, y - 2, x + 1.8, y - 2, x + sway * 1.2, y - 2 - hgt * 0.34, WHITE, 250);
            glow(r, x + sway * 0.3, y - 12, 26 + 8 * fl, AMBER, (int)(118 + 60 * fl));
            star(r, x + sway * 0.5, y - 10, 6.5 + 3.0 * fl, AMBER_HI, 200);
            for (int k = 0; k < 6; ++k) {
                double t = std::fmod(anim * 0.018 + k * 0.2 + i * 0.13, 1.0);
                double ex = x + std::sin(anim * 0.05 + k * 2.1 + i) * 11 + (k - 2) * 2;
                double ey = y - 10 - t * 36;
                double a = (1 - t) * (0.6 + 0.4 * std::sin(anim * 0.2 + k));
                glow(r, ex, ey, 5 + 3 * t, AMBER_HI, (int)(130 * a));
                fillR(r, (int)ex, (int)ey, 2, 2, AMBER_HI, (int)(230 * a));
            }
        } else {
            // dark embers + pulsing gold rune ring + ember glow (findable in the dark)
            ellipseC(r, x, y - 1, 9.5, 4.0, Col{26, 22, 22}, 255);
            for (int k = 0; k < 5; ++k) {
                double tw = 0.5 + 0.5 * std::sin(anim * 0.07 + k * 1.9 + i);
                fillR(r, (int)(x - 7 + k * 3.6), (int)(y - 2.4), 2, 2, (k & 1) ? Col{150, 64, 44} : Col{90, 38, 30}, (int)(120 + 90 * tw));
            }
            glow(r, x, y - 1, 21, CRIMSON, (int)(28 + 14 * fl));
            glow(r, x, y - 4, 17, AMBER, (int)(36 + 24 * fl));
            // rune glyph on bowl front
            diamond(r, x, y + 7.4, 4.2, 4.8, GOLD_LO, 230);
            diamond(r, x, y + 7.4, 2.2, 2.6, AMBER, (int)(170 + 60 * fl));
            // two tiny signal sparks
            for (int k = 0; k < 2; ++k) {
                double t = std::fmod(anim * 0.012 + k * 0.5 + i * 0.21, 1.0);
                star(r, x + (k ? 6 : -6), y - 6 - t * 14, 2.8, CRIMSON_HI, (int)((1 - t) * 150));
            }
        }
    }
}


// ============================================================================
//  10. CHESTS
// ============================================================================

// Unmistakable 3D treasure chest: wide wood body, domed barrel lid with top
// highlight, thick gold straps wrapping lid->body, big keyhole lock plate on
// the lid seam, hinge caps, side ring handles, corner posts, feet, amber seam
// glow + motes + floor ring. Sizes: small 60×46, big (1D/1N) 88×62 with crown
// + prism / big-key emblem. States: idle / openable / need-key / skulls-blocked
// / opened (tilted lid + golden interior + beam) / dropping (1N shockwave).
static inline void chestGoldBand(SDL_Renderer* r, double x0, double x1, double y0, double y1, int alpha = 255) {
    int ix0 = (int)std::lround(x0), ix1 = (int)std::lround(x1), iy0 = (int)std::lround(y0), iy1 = (int)std::lround(y1);
    int w = ix1 - ix0, h = iy1 - iy0;
    if (w < 1 || h < 1) return;
    for (int i = 0; i < w; ++i) {
        double t = (double)i / (double)std::max(1, w - 1);
        Col c = mixCol(Col{252, 214, 140}, Col{124, 82, 34}, t);
        fillR(r, ix0 + i, iy0, 1, h, c, alpha);
    }
    fillR(r, ix0, iy0, w, 1, AMBER_HI, (int)(alpha * 0.95));
    fillR(r, ix0, iy0 + 1, w, 1, Col{255, 232, 178}, (int)(alpha * 0.55));
    fillR(r, ix0, iy1 - 1, w, 1, Col{74, 44, 18}, (int)(alpha * 0.95));
    fillR(r, ix0, iy0, 1, h, Col{255, 240, 200}, (int)(alpha * 0.7));
    fillR(r, ix1 - 1, iy0, 1, h, Col{74, 44, 18}, (int)(alpha * 0.85));
}

// East-gate map scroll emblem (1G chest: Palace Map + shard 1)
static inline void drawMapScrollIcon(SDL_Renderer* r, double cx, double cy, double sc, int alpha, double pulse) {
    if (alpha <= 0) return;
    double w = 22.0 * sc, h = 15.0 * sc;
    glow(r, cx, cy, 20 * sc, CYAN, (int)(alpha * (0.32 + 0.16 * pulse)));
    // parchment
    fillR(r, (int)(cx - w * 0.5), (int)(cy - h * 0.5), (int)w, (int)h, Col{216, 206, 176}, alpha);
    fillR(r, (int)(cx - w * 0.5), (int)(cy - h * 0.5), (int)w, 2, Col{246, 238, 210}, alpha);
    fillR(r, (int)(cx - w * 0.5), (int)(cy + h * 0.5 - 2), (int)w, 2, Col{138, 122, 92}, alpha);
    // map lines + route + X
    for (int k = 0; k < 3; ++k) {
        int yy = (int)(cy - h * 0.28 + k * h * 0.26);
        fillR(r, (int)(cx - w * 0.36), yy, (int)(w * 0.72), 1, Col{132, 118, 92}, (int)(alpha * 0.8));
    }
    thickC(r, cx - w * 0.28, cy + h * 0.18, cx - w * 0.05, cy - h * 0.05, 1.8, CYAN, alpha);
    thickC(r, cx - w * 0.05, cy - h * 0.05, cx + w * 0.22, cy - h * 0.18, 1.8, CYAN, alpha);
    star(r, cx + w * 0.26, cy - h * 0.2, 5.0 * sc, AMBER_HI, alpha);
    // warm brass rollers (collectible map scroll: amber/gold family)
    for (int side = 0; side < 2; ++side) {
        double rx = side ? cx + w * 0.54 : cx - w * 0.54;
        fillR(r, (int)rx - 3, (int)(cy - h * 0.62), 6, (int)(h * 1.24), GOLD_LO, alpha);
        fillR(r, (int)rx - 3, (int)(cy - h * 0.62), 6, 2, AMBER_HI, alpha);
        fillR(r, (int)rx - 3, (int)(cy - h * 0.62), 1, (int)(h * 1.24), AMBER_HI, alpha);
        diamond(r, rx, cy - h * 0.68, 3.4 * sc, 3.4 * sc, AMBER_HI, alpha);
        diamond(r, rx, cy + h * 0.68, 3.4 * sc, 3.4 * sc, AMBER_HI, alpha);
    }
}
// Compass rose emblem (1K chest: Compass + shard 2)
static inline void drawCompassRoseIcon(SDL_Renderer* r, double cx, double cy, double sc, int alpha, double pulse) {
    if (alpha <= 0) return;
    double R = 10.5 * sc;
    glow(r, cx, cy, 22 * sc, AMBER, (int)(alpha * (0.34 + 0.18 * pulse)));
    ellipseC(r, cx, cy, R + 3.0 * sc, R + 3.0 * sc, Col{28, 26, 34}, alpha);
    ellRingC(r, cx, cy, R + 3.0 * sc, R + 3.0 * sc, GOLD, alpha, 2.6, 28);
    ellRingC(r, cx, cy, R + 0.6 * sc, R + 0.6 * sc, AMBER, alpha, 1.6, 24);
    ellipseC(r, cx, cy, R - 1.0 * sc, R - 1.0 * sc, Col{16, 30, 44}, alpha);
    // 8-point star rose: cardinal long, diagonal short
    for (int k = 0; k < 8; ++k) {
        double a = k * ch3::PI * 0.25 + 0.05 * std::sin(pulse * 6.0);
        double L = (k % 2 == 0) ? R : R * 0.58;
        double hw = (k % 2 == 0) ? 3.4 * sc : 2.4 * sc;
        double tx = cx + std::cos(a) * L, ty = cy + std::sin(a) * L;
        double nx = -std::sin(a), ny = std::cos(a);
        SDL_Point t1[3] = {{(int)tx, (int)ty}, {(int)(cx + nx * hw), (int)(cy + ny * hw)}, {(int)cx, (int)cy}};
        SDL_Point t2[3] = {{(int)tx, (int)ty}, {(int)(cx - nx * hw), (int)(cy - ny * hw)}, {(int)cx, (int)cy}};
        polyC(r, t1, 3, (k % 2 == 0) ? AMBER_HI : CYAN_HI, alpha);
        polyC(r, t2, 3, (k % 2 == 0) ? GOLD_LO : CYAN, alpha);
    }
    disc(r, cx, cy, 3.0 * sc, GOLD, alpha);
    disc(r, cx, cy, 1.6 * sc, AMBER_HI, alpha);
    star(r, cx + R * 0.72, cy - R * 0.72, 4.2 * sc, WHITE, (int)(alpha * (0.7 + 0.3 * pulse)));
}

static inline void drawChestAt(const Scene& s, const ch3::Ch3ChestDef& c, double x, double y, bool dropping, int idx) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const ch3::Ch3View& v = *s.v;
    bool big = c.big != 0 || c.kind == ch3::CHEST_BIGKEY;
    bool opened = s.rs->chestOpened;
    int kind = c.kind;
    bool mapChest = (s.roomId == ch3::R_1G);        // 1G: Palace Map + shard 1
    bool compassChest = (s.roomId == ch3::R_1K);    // 1K: Compass + shard 2
    Col emblem = (kind == ch3::CHEST_BIGKEY) ? AMBER_HI : ((kind == ch3::CHEST_CANNON) ? CYAN_HI : shardAccent(c.shardIndex));
    Col glowC = (kind == ch3::CHEST_BIGKEY) ? AMBER : ((kind == ch3::CHEST_CANNON) ? AMBER : shardAccent(c.shardIndex));
    if (mapChest) { emblem = CYAN_HI; glowC = mixCol(CYAN, AMBER, 0.35); }
    if (compassChest) { emblem = AMBER_HI; glowC = mixCol(AMBER, CYAN, 0.30); }
    bool canOpen = (v.nearChest == 1);
    bool needKey = (v.nearChest == 2);
    bool blocked = (v.nearChest == 4);
    // locked (Big Key missing): muted amber/gold "key needed" aura (never the bright
    // ready glow, never a cold frame colour on an interactive lock)
    Col auraC = needKey ? AMBER_LO : glowC;
    Col ringC2 = needKey ? GOLD_LO : glowC;
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.1 + idx);
    double flashK = v.interactFlash > 0 ? (double)v.interactFlash / 25.0 : 0.0;
    double w = big ? 88.0 : 60.0, h = big ? 62.0 : 46.0;
    double gy = y + h * 0.34;                 // body bottom / ground line
    double bodyH = big ? 28.0 : 20.0;
    double lidH = big ? 30.0 : 21.0;
    double bodyTop = gy - bodyH;
    double seamY = bodyTop + 1.0;             // lid / body seam
    double lidTop = seamY - lidH;
    double bx0 = x - w * 0.42, bx1 = x + w * 0.42;
    double lx0 = x - w * 0.47, lx1 = x + w * 0.47;

    // ---------- ground: cast shadow + contact AO + warm floor pool/ring ----------
    {
        double k = dropping ? 0.75 : 1.0;
        // cast shadow lower-right
        quad(r, bx0 + 5, gy - 3, bx1 + 6, gy - 2, bx1 + 15, gy + 7, bx0 + 12, gy + 8, SHADOW_C, 105);
        fillR(r, (int)(bx0 + 6), (int)(gy + 2), (int)(w * 0.94), 6, SHADOW_C, 100);
        ellipseC(r, x + 5, gy + 5, w * 0.54 * k, 7.5 * k, SHADOW_C, 135);
        ellipseC(r, x, gy + 4, w * 0.44 * k, 5.0 * k, INK, 95);
        if (!opened) {
            int ga = (int)((canOpen ? 86 + 44 * pulse : (needKey ? 48 : 34)) + 65 * flashK + 18 * pulse);
            glow(r, x, gy + 2, (big ? 74 : 54) + 6 * pulse, auraC, ga);
            ellipseC(r, x, gy + 3, w * 0.62, 11, auraC, (int)(24 + 14 * pulse));
            ellRingC(r, x, gy + 4, w * (0.66 + 0.05 * pulse), 12.5, ringC2, (int)((canOpen ? 175 + 65 * pulse : (needKey ? 150 + 50 * pulse : 78)) + 70 * flashK), 2.0, 34);
            ellRingC(r, x, gy + 4, w * 0.82, 15.5, needKey ? GOLD_LO : AMBER_LO, (int)((needKey ? 115 : 80) + 30 * pulse), 1.2, 34);
        }
    }
    if (v.chestShake > 0 && dropping) {
        double k = 1.0 - ch3::clamp01(v.chestShake / 40.0);
        ellRingC(r, x, gy + 2, 22 + k * 72, 9 + k * 28, AMBER_HI, (int)(235 * (1 - k)), 2.8, 38);
        ellRingC(r, x, gy + 2, 13 + k * 48, 5 + k * 20, CYAN_HI, (int)(195 * (1 - k)), 2.0, 32);
        for (int i = 0; i < 8; ++i) {
            double a = i * 0.785 + k * 1.2;
            star(r, x + std::cos(a) * (28 + k * 48), gy + 4 + std::sin(a) * (10 + k * 16), 5.0 * (1 - k * 0.5), AMBER_HI, (int)(220 * (1 - k)));
        }
    }

    // ---------- opened: tilted-back lid, golden interior, beam, floating item ----------
    if (opened) {
        // tilted lid (opened up-back, showing inner face)
        double tiltY = lidTop - lidH * 0.62 - 10.0;
        SDL_Point back[6] = {
            {(int)lx0, (int)(seamY - 2)}, {(int)(lx0 + 3), (int)(tiltY + 5)},
            {(int)(lx0 + w * 0.26), (int)tiltY}, {(int)(lx1 - w * 0.26), (int)tiltY},
            {(int)(lx1 - 3), (int)(tiltY + 5)}, {(int)lx1, (int)(seamY - 2)}
        };
        polyC(r, back, 6, Col{58, 34, 22}, 255);
        // inner liner (rose-gold + dark velvet)
        SDL_Point lin[4] = {
            {(int)(lx0 + 7), (int)(seamY - 5)}, {(int)(lx0 + 10), (int)(tiltY + 9)},
            {(int)(lx1 - 10), (int)(tiltY + 9)}, {(int)(lx1 - 7), (int)(seamY - 5)}
        };
        polyC(r, lin, 4, Col{36, 22, 20}, 255);
        for (int k = 0; k < 3; ++k) {
            int xb = (int)(x + (k - 1) * w * 0.24);
            quad(r, xb - 5, seamY - 5, xb - 4, tiltY + 9, xb + 4, tiltY + 9, xb + 5, seamY - 5, Col{196, 146, 74}, 245);
        }
        lineC(r, lx0 + 3, seamY - 3, lx0 + 6, tiltY + 5, AMBER_HI, 230);
        lineC(r, lx1 - 3, seamY - 3, lx1 - 6, tiltY + 5, AMBER_HI, 230);
        fillR(r, (int)(lx0 + 10), (int)(tiltY + 7), (int)(w * 0.88 - 20), 2, AMBER_HI, 230);
        fillR(r, (int)(lx0 + 12), (int)(tiltY + 9), (int)(w * 0.88 - 24), 1, GOLD, 200);
        ellRingC(r, x, tiltY + 12, 12, 7, GOLD, 220, 1.6, 22);
        diamond(r, x, tiltY + 12, 5.0, 5.6, AMBER_HI, 240);

        // light beam + glow from the interior
        glow(r, x, bodyTop - 8, big ? 60 : 44, glowC, (int)(104 + 42 * pulse));
        quad(r, x - w * 0.34, bodyTop - 2, x + w * 0.34, bodyTop - 2, x + w * 0.60, bodyTop - 86, x - w * 0.60, bodyTop - 86, glowC, 62);
        quad(r, x - w * 0.22, bodyTop - 2, x + w * 0.22, bodyTop - 2, x + w * 0.36, bodyTop - 86, x - w * 0.36, bodyTop - 86, AMBER_HI, 54);
        quad(r, x - w * 0.10, bodyTop - 2, x + w * 0.10, bodyTop - 2, x + w * 0.16, bodyTop - 86, x - w * 0.16, bodyTop - 86, WHITE, 46);
        for (int k = 0; k < 4; ++k) {
            double a = (int)(52 - k * 10) * (0.6 + 0.4 * pulse);
            quad(r, x - 12 - k * 6, bodyTop - 4, x + 12 + k * 6, bodyTop - 4, x + 20 + k * 8, bodyTop - 64, x - 20 - k * 8, bodyTop - 64, glowC, (int)a);
        }
        // floating item
        double bobL = std::sin(anim * 0.08) * 3.0;
        double iy = lidTop - 6 + bobL;
        if (kind == ch3::CHEST_CANNON) {
            glow(r, x, iy, 30, CYAN_HI, 135);
            diamond(r, x, iy, 10.0, 12.6, AMBER_HI, 250);
            diamond(r, x, iy, 6.0, 8.0, CYAN_HI, 250);
            diamond(r, x, iy, 2.6, 3.6, CYAN_HI, 250);
            star(r, x, iy, 15.0 + 3.0 * pulse, WHITE, 235);
            for (int k = 0; k < 6; ++k) {
                double a = anim * 0.05 + k * 1.047;
                diamond(r, x + std::cos(a) * 24, iy + std::sin(a) * 15, 3.4, 4.4, (k & 1) ? CYAN_HI : AMBER_HI, 220);
            }
        } else if (kind == ch3::CHEST_BIGKEY) {
            drawBigKeyIcon(r, x, iy + 5, 1.45, true, 255, 0.35 + 0.25 * pulse);
            glow(r, x, iy, 30, AMBER, 130);
            for (int k = 0; k < 6; ++k) {
                double a = anim * 0.04 + k * 1.047;
                star(r, x + std::cos(a) * 28, iy + std::sin(a) * 16, 5.0, AMBER_HI, 205);
            }
        } else if (mapChest || compassChest) {
            for (int k = 0; k < 3; ++k) {
                double a = k * 6.2832 / 3.0 + anim * 0.05;
                glow(r, x + std::cos(a) * 16, iy + 2 + std::sin(a) * 10, 12, (k & 1) ? AMBER_HI : CYAN_HI, (int)(50 + 28 * pulse), 0.8);
            }
            if (mapChest) drawMapScrollIcon(r, x, iy, 1.12, 255, pulse);
            else drawCompassRoseIcon(r, x, iy, 1.1, 255, pulse);
            drawPrismShard(r, x + (big ? 0 : 20), iy + 15, 7.6, anim * 0.015 + idx, 255, 190);
            glow(r, x, iy + 2, 26, glowC, 115);
        } else {
            drawPrismShard(r, x, iy + 2, 13.5, anim * 0.015 + idx, 255, 205);
            glow(r, x, iy + 2, 26, glowC, 115);
        }
        // rising sparkles
        for (int k = 0; k < 12; ++k) {
            double ph = std::fmod(anim * 0.01 + k * 0.083 + idx * 0.07, 1.0);
            double sx = x + (phash01((unsigned)(k * 31 + idx * 17 + 5)) - 0.5) * w * 1.5;
            double sy = gy - 8 - ph * (big ? 64 : 48);
            star(r, sx, sy, 3.2 + 2.4 * (1 - ph), (k & 1) ? glowC : AMBER_HI, (int)((1 - ph) * 235));
        }
        // open interior seen above the front wall
        for (int yy = 0; yy < 8; ++yy) {
            double t = (double)yy / 7.0;
            fillR(r, (int)(bx0 + 8), (int)(bodyTop - 6 + yy), (int)(w * 0.84 - 16), 1, mixCol(Col{255, 216, 140}, Col{150, 90, 38}, t), 250);
        }
        fillR(r, (int)(bx0 + 8), (int)(bodyTop - 6), (int)(w * 0.84 - 16), 1, AMBER_HI, 255);
        glow(r, x, bodyTop - 2, w * 0.42, AMBER_HI, (int)(120 + 40 * pulse), 0.6);
    }

    // ---------- body (front face) ----------
    {
        // feet (3D gold blocks)
        for (int side = 0; side < 2; ++side) {
            int fx = side ? (int)(bx1 - 18) : (int)(bx0 + 5);
            fillR(r, fx, (int)gy, 13, 5, Col{78, 50, 24}, 255);
            fillR(r, fx, (int)gy, 13, 2, AMBER, 245);
            fillR(r, fx, (int)gy + 4, 13, 1, Col{20, 12, 8}, 230);
            fillR(r, fx, (int)gy, 2, 5, AMBER_HI, 200);
        }
        // front planks (rich walnut → dark bottom)
        for (int yy = 0; yy < (int)bodyH; ++yy) {
            double t = (double)yy / std::max(1.0, bodyH - 1);
            fillR(r, (int)bx0, (int)bodyTop + yy, (int)(bx1 - bx0), 1, mixCol(Col{146, 88, 48}, Col{58, 32, 20}, t * t * 0.7 + t * 0.3), 255);
        }
        // plank seams
        for (int k = 1; k < 4; ++k) {
            int px = (int)(bx0 + (bx1 - bx0) * k / 4.0);
            fillR(r, px, (int)bodyTop + 2, 1, (int)bodyH - 5, Col{46, 24, 14}, 190);
            fillR(r, px + 1, (int)bodyTop + 2, 1, (int)bodyH - 5, Col{206, 138, 82}, 70);
        }
        // side shading (3D: left lit, right dark) + bottom AO
        for (int k = 0; k < 7; ++k) fillR(r, (int)bx0, (int)bodyTop, k + 1, (int)bodyH, Col{255, 214, 160}, 14);
        for (int k = 0; k < 10; ++k) fillR(r, (int)(bx1 - k - 1), (int)bodyTop, 1, (int)bodyH, Col{14, 8, 6}, 120 - k * 8);
        fillR(r, (int)bx0, (int)gy - 2, (int)(bx1 - bx0), 2, Col{16, 9, 7}, 220);
        // bottom gold band + top lip
        chestGoldBand(r, bx0, bx1, gy - 8, bodyH > 22 ? 7 : 6);
        // corner posts (rose-gold, bevel + rivets)
        for (int side = 0; side < 2; ++side) {
            double px = side ? bx1 - 8 : bx0;
            chestGoldBand(r, px, px + 8, bodyTop, (int)bodyH);
            fillR(r, (int)(px + 2), (int)(bodyTop + 4), 2, 2, AMBER_HI, 235);
            fillR(r, (int)(px + 2), (int)(bodyTop + bodyH - 8), 2, 2, AMBER_HI, 235);
        }
        // side ring handles
        for (int side = 0; side < 2; ++side) {
            double hx = side ? bx1 + 2 : bx0 - 2, hy = bodyTop + bodyH * 0.45;
            fillR(r, (int)hx - 3, (int)hy - 3, 6, 6, Col{78, 48, 24}, 255);
            fillR(r, (int)hx - 3, (int)hy - 3, 6, 2, AMBER, 245);
            ringC(r, hx + (side ? 3 : -3), hy + 3, 5.0, Col{52, 32, 16}, 255, 16);
            ringC(r, hx + (side ? 3 : -3), hy + 3, 4.4, GOLD, 255, 16);
            ringC(r, hx + (side ? 3 : -3), hy + 2, 4.2, AMBER_HI, 210, 16);
        }
        // body front base scroll inlay (small brass diamond chain)
        for (int k = 0; k < 4; ++k) {
            int dx = (int)(bx0 + (bx1 - bx0) * (k + 0.5) / 4.0);
            diamond(r, dx, bodyTop + bodyH * 0.36, 2.6, 3.0, AMBER_HI, 200);
        }
    }

    if (!opened) {
        // ---------- closed domed lid ----------
        double archTop = lidTop;
        SDL_Point arch[8] = {
            {(int)lx0, (int)(seamY)}, {(int)lx0, (int)(seamY - lidH * 0.40)},
            {(int)(lx0 + w * 0.055), (int)(seamY - lidH * 0.76)},
            {(int)(lx0 + w * 0.22), (int)(archTop + 1)},
            {(int)(lx1 - w * 0.22), (int)(archTop + 1)},
            {(int)(lx1 - w * 0.055), (int)(seamY - lidH * 0.76)},
            {(int)lx1, (int)(seamY - lidH * 0.40)}, {(int)lx1, (int)(seamY)}
        };
        polyC(r, arch, 8, Col{108, 62, 36}, 255);
        // curvature shading: lighter crown strip + dark flanks (clipped by arch shape)
        {
            SDL_Point sh[6] = {
                {(int)(lx0 + w * 0.10), (int)(seamY - lidH * 0.76)},
                {(int)(lx0 + w * 0.24), (int)(archTop + 4)},
                {(int)(lx1 - w * 0.24), (int)(archTop + 4)},
                {(int)(lx1 - w * 0.10), (int)(seamY - lidH * 0.76)},
                {(int)(lx1 - w * 0.18), (int)(seamY - lidH * 0.46)},
                {(int)(lx0 + w * 0.18), (int)(seamY - lidH * 0.46)}
            };
            polyC(r, sh, 6, Col{186, 116, 64}, 235);
            SDL_Point hi[4] = {
                {(int)(lx0 + w * 0.26), (int)(archTop + 5)},
                {(int)(lx1 - w * 0.30), (int)(archTop + 5)},
                {(int)(lx1 - w * 0.40), (int)(archTop + 10)},
                {(int)(lx0 + w * 0.36), (int)(archTop + 10)}
            };
            polyC(r, hi, 4, Col{255, 206, 144}, 190);
        }
        // stave lines following the barrel curve
        for (int k = 1; k < 6; ++k) {
            double u = (double)k / 6.0;
            double sx = lx0 + (lx1 - lx0) * u;
            double topY = archTop + 2 + std::fabs(u - 0.5) * lidH * 0.9;
            thickC(r, sx, topY, sx, seamY - 2, 1.4, Col{48, 26, 16}, 150);
            thickC(r, sx + 1.0, topY, sx + 1.0, seamY - 2, 1.0, Col{230, 168, 108}, 70);
        }
        // dark underside near the seam + bright top rim
        for (int k = 0; k < 5; ++k) fillR(r, (int)(lx0 + 3), (int)(seamY - 2 - k), (int)(lx1 - lx0 - 6), 1, Col{24, 13, 10}, 190 - k * 34);
        lineC(r, lx0 + w * 0.20, archTop + 1, lx1 - w * 0.20, archTop + 1, AMBER_HI, 235);
        lineC(r, lx0 + w * 0.12, archTop + 3, lx1 - w * 0.12, archTop + 3, WHITE, 110);
        lineC(r, lx0 + w * 0.06, seamY - lidH * 0.76, lx0 + w * 0.20, archTop + 1, AMBER_HI, 215);
        lineC(r, lx1 - w * 0.06, seamY - lidH * 0.76, lx1 - w * 0.20, archTop + 1, AMBER_HI, 215);
        // gold straps wrapping over the lid and down the body
        for (int side = 0; side < 2; ++side) {
            double bx = x + (side ? 1 : -1) * w * 0.27;
            double bwid = big ? 10.0 : 8.0;
            // lid portion: follows the arch; draw as 3 segments (lower / mid / top)
            SDL_Point st[8] = {
                {(int)(bx - bwid * 0.5), (int)(seamY)},
                {(int)(bx - bwid * 0.5), (int)(seamY - lidH * 0.44)},
                {(int)(bx - bwid * 0.40), (int)(seamY - lidH * 0.76)},
                {(int)(bx - bwid * 0.30), (int)(archTop + 3)},
                {(int)(bx + bwid * 0.30), (int)(archTop + 3)},
                {(int)(bx + bwid * 0.40), (int)(seamY - lidH * 0.76)},
                {(int)(bx + bwid * 0.5), (int)(seamY - lidH * 0.44)},
                {(int)(bx + bwid * 0.5), (int)(seamY)}
            };
            polyC(r, st, 8, Col{198, 148, 76}, 255);
            fillR(r, (int)(bx - bwid * 0.5), (int)(seamY - lidH * 0.42), 2, (int)(lidH * 0.42), AMBER_HI, 235);
            fillR(r, (int)(bx + bwid * 0.5) - 2, (int)(seamY - lidH * 0.42), 2, (int)(lidH * 0.42), Col{90, 58, 24}, 235);
            thickC(r, bx - bwid * 0.5, seamY - lidH * 0.44, bx - bwid * 0.38, seamY - lidH * 0.76, 2.0, AMBER_HI, 235);
            thickC(r, bx - bwid * 0.38, seamY - lidH * 0.76, bx - bwid * 0.30, archTop + 4, 2.0, AMBER_HI, 225);
            thickC(r, bx + bwid * 0.5, seamY - lidH * 0.44, bx + bwid * 0.38, seamY - lidH * 0.76, 2.0, Col{90, 58, 24}, 230);
            // rivets along the strap
            for (int k = 0; k < 3; ++k) {
                double ry = seamY - lidH * (0.14 + 0.26 * k);
                fillR(r, (int)(bx - 2), (int)ry, 4, 4, AMBER_HI, 235);
                fillR(r, (int)(bx - 1), (int)(ry + 2), 2, 2, Col{92, 58, 24}, 220);
            }
            // body portion of the strap
            chestGoldBand(r, bx - bwid * 0.5, bx + bwid * 0.5, bodyTop + 1, bodyH - 2);
            fillR(r, (int)(bx - 2), (int)(bodyTop + 6), 4, 4, AMBER_HI, 230);
            fillR(r, (int)(bx - 2), (int)(bodyTop + bodyH - 10), 4, 4, AMBER_HI, 220);
        }
        // hinge caps at both ends of the seam
        for (int side = 0; side < 2; ++side) {
            double hx = side ? lx1 - 2 : lx0 + 2;
            ellipseC(r, hx, seamY, 4.6, 4.6, Col{84, 54, 26}, 255);
            ellipseC(r, hx, seamY - 0.6, 4.0, 4.0, AMBER, 255);
            ellipseC(r, hx - 1.0, seamY - 1.6, 1.8, 1.8, AMBER_HI, 245);
        }

        // ---------- warm amber light leaking from the lid seam ----------
        {
            double sg = canOpen ? 1.0 : (needKey ? 0.30 : 0.72);
            double sp = 0.72 + 0.28 * pulse;
            // seam line
            fillR(r, (int)(bx0 + 9), (int)seamY, (int)(w * 0.84 - 18), 2, AMBER_HI, (int)(220 * sg * sp + 30));
            fillR(r, (int)(bx0 + 9), (int)(seamY + 1), (int)(w * 0.84 - 18), 1, WHITE, (int)(190 * sg * sp));
            glow(r, x, seamY + 1, w * 0.62, AMBER, (int)((canOpen ? 100 + 46 * pulse : 58 + 20 * pulse) * sg));
            // light leak rays / rising motes
            for (int k = 0; k < (big ? 7 : 5); ++k) {
                double lx = bx0 + 12 + (w * 0.84 - 24) * (k + 0.5) / (big ? 7.0 : 5.0);
                double ph = std::fmod(anim * 0.014 + k * 0.19 + idx * 0.11, 1.0);
                glow(r, lx + std::sin(anim * 0.05 + k * 2.0) * 3, seamY - 4 - ph * (big ? 24 : 17), 7 + 4 * ph, AMBER_HI, (int)((1 - ph) * 170 * sg));
                if ((k & 1) == 0) star(r, lx, seamY - 2 - ph * (big ? 18 : 13), 3.2 * (1 - ph * 0.6), AMBER_HI, (int)((1 - ph) * 210 * sg));
            }
            // warm rays flaring out sideways from the seam when openable
            if (canOpen) {
                for (int side = 0; side < 2; ++side) {
                    double d = side ? 1 : -1;
                    for (int k = 0; k < 3; ++k) {
                        double len = 12 + 8 * pulse + k * 5;
                        thickC(r, x + d * (w * 0.44), seamY + 1, x + d * (w * 0.44 + len), seamY + 1 - (k - 1) * 4, 1.8,
                               mixCol(AMBER_HI, WHITE, 0.3), (int)(165 * (0.6 + 0.4 * pulse)));
                    }
                }
            }
        }

        // ---------- big lock plate on the seam (square gold plate + keyhole) ----------
        {
            double plW = big ? 32.0 : 23.0, plH = big ? 34.0 : 25.0;
            double pcx = x, pcy = seamY + bodyH * 0.30;
            // shadow + outer rim
            fillR(r, (int)(pcx - plW * 0.5 + 2), (int)(pcy - plH * 0.5 + 3), (int)plW, (int)plH, SHADOW_C, 150);
            // rounded gold plate (cut corners)
            for (int yy = 0; yy < (int)plH; ++yy) {
                double t = (double)yy / std::max(1.0, plH - 1);
                int inset = 0;
                if (yy < 3) inset = 3 - yy;
                if (yy >= (int)plH - 3) inset = yy - ((int)plH - 4);
                fillR(r, (int)(pcx - plW * 0.5) + inset, (int)(pcy - plH * 0.5) + yy, (int)plW - inset * 2, 1, mixCol(Col{255, 214, 142}, Col{140, 92, 38}, t), 255);
            }
            // bevel highlights & dark edges
            fillR(r, (int)(pcx - plW * 0.5 + 3), (int)(pcy - plH * 0.5), (int)plW - 6, 1, AMBER_HI, 250);
            fillR(r, (int)(pcx - plW * 0.5), (int)(pcy - plH * 0.5 + 3), 2, (int)plH - 6, AMBER_HI, 235);
            fillR(r, (int)(pcx + plW * 0.5 - 2), (int)(pcy - plH * 0.5 + 3), 2, (int)plH - 6, Col{86, 54, 24}, 245);
            fillR(r, (int)(pcx - plW * 0.5 + 3), (int)(pcy + plH * 0.5 - 1), (int)plW - 6, 1, Col{86, 54, 24}, 245);
            // engraved inner border
            boxR(r, (int)(pcx - plW * 0.5 + 3), (int)(pcy - plH * 0.5 + 3), (int)plW - 6, (int)plH - 6, Col{104, 66, 28}, 230);
            fillR(r, (int)(pcx - plW * 0.5 + 4), (int)(pcy - plH * 0.5 + 4), (int)plW - 8, 1, Col{255, 236, 190}, 150);
            // corner rivets
            for (int cc = 0; cc < 4; ++cc) {
                int rx = (cc & 1) ? (int)(pcx + plW * 0.5 - 5) : (int)(pcx - plW * 0.5 + 4);
                int ry = (cc & 2) ? (int)(pcy + plH * 0.5 - 5) : (int)(pcy - plH * 0.5 + 4);
                fillR(r, rx, ry, 2, 2, AMBER_HI, 245);
                fillR(r, rx + 1, ry + 1, 1, 1, Col{84, 54, 24}, 220);
            }
            // keyhole (big, dark, unmistakable)
            double kh = big ? 1.5 : 1.15;
            // dark recess plate
            disc(r, pcx, pcy - 2 * kh, 7.0 * kh, Col{30, 18, 10}, 255);
            disc(r, pcx, pcy - 2 * kh, 6.2 * kh, Col{12, 8, 6}, 255);
            ellRingC(r, pcx, pcy - 2 * kh, 7.0 * kh, 7.0 * kh, AMBER_HI, 230, 1.6, 22);
            keyhole(r, pcx, pcy - 0.5 * kh, 9.0 * kh, Col{8, 5, 4}, 255);
            keyhole(r, pcx, pcy - 0.5 * kh, 9.0 * kh, Col{40, 24, 12}, 160);
            fillR(r, (int)(pcx - 3 * kh), (int)(pcy - 4 * kh), 2, (int)(3 * kh), WHITE, 130);
            // locked (Big Key missing): muted amber seal ring + big-key glyph on the lock plate
            if (needKey) {
                double rr = (big ? 16.0 : 12.5) + 2.0 * pulse;
                ellRingC(r, pcx, pcy - 1, rr + 5, rr + 5, GOLD_LO, 200, 2.4, 22);
                ellRingC(r, pcx, pcy - 1, rr, rr, AMBER, (int)(175 + 55 * pulse), 2.2, 22);
                drawBigKeyIcon(r, pcx, pcy - 2, 0.52, true, 240, 0.3 + 0.3 * pulse);
                glow(r, pcx, pcy - 2, 20, AMBER_LO, (int)(64 + 36 * pulse));
            }
            // big chests carry a crown/prism/big-key crest above the plate
            if (big) {
                for (int k = -2; k <= 2; ++k) {
                    double cx0 = x + k * 9.0;
                    double hgt = (k == 0) ? 15.0 : ((std::abs(k) == 1) ? 11.0 : 8.0);
                    triC(r, cx0 - 4.0, seamY - bodyH * 0.0 - 2.0, cx0 + 4.0, seamY - 2.0, cx0, seamY - 2.0 - hgt, (k & 1) ? GOLD : GOLD_HI, 250);
                    lineC(r, cx0 - 4.0, seamY - 2.0, cx0, seamY - 2.0 - hgt, AMBER_HI, 240);
                    lineC(r, cx0 + 4.0, seamY - 2.0, cx0, seamY - 2.0 - hgt, Col{100, 62, 26}, 230);
                    diamond(r, cx0, seamY - 2.0 - hgt, 2.8, 3.4, emblem, 250);
                    diamond(r, cx0, seamY - 2.0 - hgt, 1.2, 1.6, WHITE, 245);
                }
                glow(r, x, seamY - 10, 22, AMBER, 86);
            }
        }

        // ---------- lid crest gem ----------
        {
            double cy2 = lidTop + (big ? 9.0 : 6.6);
            // rose-gold setting
            diamond(r, x, cy2, big ? 10.0 : 7.4, big ? 10.4 : 8.0, Col{90, 58, 26}, 255);
            diamond(r, x, cy2, big ? 8.0 : 5.8, big ? 8.2 : 6.2, GOLD_HI, 255);
            diamond(r, x, cy2, big ? 5.0 : 3.6, big ? 5.2 : 3.8, emblem, 255);
            diamond(r, x, cy2 - 0.6, big ? 2.2 : 1.6, big ? 2.4 : 1.8, WHITE, 245);
            glow(r, x, cy2, big ? 22 : 15, auraC, (int)(canOpen ? 120 + 50 * pulse : 70 + 24 * pulse));
            if (canOpen) star(r, x + 8, cy2 - 4, 6.0 + 3.0 * pulse, AMBER_HI, 220);
        }
        // 1G map scroll / 1K compass rose emblem floating above the lid (what's inside)
        if (mapChest || compassChest) {
            double ey = lidTop - 17.0 + std::sin(anim * 0.07 + idx) * 2.0;
            if (mapChest) drawMapScrollIcon(r, x, ey, 0.86, 245, pulse);
            else drawCompassRoseIcon(r, x, ey, 0.84, 245, pulse);
            for (int k = 0; k < 5; ++k) {
                double a = anim * 0.04 + k * 1.2566;
                star(r, x + std::cos(a) * 26, ey - 2 + std::sin(a) * 12, 4.0 + 2.0 * pulse, (k & 1) ? AMBER_HI : CYAN_HI, (int)(90 + 90 * pulse));
            }
        }
        // big chest: prism / big-key emblem above the crown
        if (big && !opened) {
            double ey = lidTop - 16.0 + std::sin(anim * 0.07 + idx) * 2.0;
            glow(r, x, ey, 26, glowC, (int)(80 + 40 * pulse));
            if (kind == ch3::CHEST_CANNON) {
                // prism cannon emblem: twin prism triangles + gem
                for (int side = 0; side < 2; ++side) {
                    double d = side ? 1 : -1;
                    SDL_Point p[3] = {{(int)(x + d * 3), (int)(ey - 11)}, {(int)(x + d * 19), (int)(ey + 8)}, {(int)(x + d * 4), (int)(ey + 8)}};
                    polyC(r, p, 3, side ? CYAN_HI : AMBER_HI, 250);
                    lineC(r, x + d * 3, ey - 11, x + d * 19, ey + 8, WHITE, 235);
                    lineC(r, x + d * 3, ey - 11, x + d * 4, ey + 8, AMBER_HI, 235);
                }
                diamond(r, x, ey - 2, 5.0, 6.4, AMBER_HI, 255);
                diamond(r, x, ey - 2, 2.4, 3.2, WHITE, 250);
            } else if (kind == ch3::CHEST_BIGKEY) {
                drawBigKeyIcon(r, x, ey, 1.15, true, 255, 0.3 + 0.3 * pulse);
            } else {
                diamond(r, x, ey, 7.4, 9.0, emblem, 250);
                diamond(r, x, ey, 3.4, 4.4, WHITE, 245);
            }
        }
        // state rings around the chest
        if (needKey) {
            double rr = 12 + 3 * pulse;
            ellRingC(r, x, seamY + 2, w * 0.58, rr, AMBER, (int)(120 + 60 * pulse), 2.0, 30);
            double by2 = lidTop - (big ? 40 : 34) + std::sin(anim * 0.07) * 2.2;
            drawBigKeyIcon(r, x, by2, 0.92, true, 240, pulse);
            glow(r, x, by2, 20, AMBER, 70);
        } else if (blocked) {
            for (int k = 0; k < 3; ++k) {
                double a = anim * 0.05 + k * 2.094;
                arcC(r, x, seamY - 2, w * 0.54, a, a + 0.9, CRIMSON, 155, 12, 2.0);
            }
        }
        if (canOpen) {
            // rising golden motes + orbit sparks
            for (int k = 0; k < 8; ++k) {
                double ph = std::fmod(anim * 0.016 + k * 0.125 + idx * 0.09, 1.0);
                double sx = x + (phash01((unsigned)(k * 41 + idx * 7 + 3)) - 0.5) * w * 1.25;
                double sy = gy - 6 - ph * (big ? 52 : 40);
                star(r, sx, sy, 3.8 * (1 - ph * 0.5), (k & 1) ? AMBER_HI : glowC, (int)((1 - ph) * 240));
            }
            for (int k = 0; k < 4; ++k) {
                double a = anim * 0.035 + k * 1.571;
                double sx = x + std::cos(a) * w * 0.62, sy = seamY + 2 + std::sin(a) * 9;
                star(r, sx, sy, 5.0 + 2.0 * pulse, AMBER, (int)(150 + 80 * pulse));
            }
        }
    } else {
        // opened: front void with golden glow rim (interior)
        fillR(r, (int)(bx0 + 8), (int)(bodyTop - 1), (int)(w * 0.84 - 16), 3, AMBER_HI, 255);
        for (int yy = 0; yy < 6; ++yy) {
            double t = (double)yy / 5.0;
            fillR(r, (int)(bx0 + 9), (int)(bodyTop + 2 + yy), (int)(w * 0.84 - 18), 1, mixCol(Col{255, 224, 150}, Col{140, 86, 36}, t), 240);
        }
        glow(r, x, bodyTop + 2, w * 0.46, AMBER_HI, (int)(110 + 40 * pulse), 0.7);
    }

    if (flashK > 0.01) {
        double rr = 26 + (1 - flashK) * 40;
        ellRingC(r, x, seamY + 2, rr, rr * 0.62, AMBER_HI, (int)(235 * flashK), 2.8, 34);
        star(r, x, seamY - 6, 16 + 9 * flashK, WHITE, (int)(240 * flashK));
    }
}

static inline void drawChests(const Scene& s) {
    const ch3::Ch3ChestDef& c = s.rd().chest;
    if (!c.present) return;
    const ch3::Ch3View& v = *s.v;
    if (s.roomId == ch3::R_1N && !(s.rs->cleared && s.rs->chestDropped)) return;
    double x = c.x, y = c.y;
    bool dropping = false;
    if (v.chestShake > 0) {
        if (s.roomId == ch3::R_1N && v.chestShake > 30) {
            dropping = true;
            y -= ((v.chestShake - 30) / 10.0) * 28.0;
        } else {
            double k = ch3::clamp01(v.chestShake / 40.0);
            x += ((v.chestShake / 2) % 2 ? 2.6 : -2.6) * (0.4 + 0.6 * k);
            y += ((v.chestShake / 3) % 2 ? 1.8 : -1.8) * (0.4 + 0.6 * k);
        }
    }
    drawChestAt(s, c, x, y, dropping, 0);
}


// ============================================================================
//  11. ROLLING ORBS (hazards) + PICKUPS
// ============================================================================
static inline void drawHazards(const Scene& s) {
    if (!s.v->hazards) return;
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const std::vector<ch3::Ch3Hazard>& hs = *s.v->hazards;
    for (size_t i = 0; i < hs.size(); ++i) {
        const ch3::Ch3Hazard& h = hs[i];
        if (!h.active) continue;
        double x = h.x, y = h.y, rad = h.r;
        bool giant = h.kind != 0;
        // shadow + floor reflection (cold iron; a restrained crimson rim is the hazard cue)
        ellipseC(r, x + 3, y + rad * 0.72, rad * 1.02, rad * 0.42, INK, 130);
        ellipseC(r, x, y + rad * 0.66, rad * 0.82, rad * 0.3, giant ? CRIMSON_LO : CYAN_LO, 34);
        // motion streaks (cold, faint)
        for (int k = 0; k < 3; ++k) {
            double off = (k - 1) * rad * 0.4;
            lineC(r, x - rad * 1.7, y + off, x - rad * 0.9, y + off, giant ? CRIMSON_HI : CYAN_HI, 48 - k * 10);
        }
        // core sphere: cold forged iron / blue steel (NOT a coloured urn; hazard reads
        // from the crimson rune + rim, not from warm body colour)
        Col base = giant ? Col{32, 35, 46} : Col{40, 46, 56};
        Col mid = giant ? Col{72, 78, 96} : Col{82, 94, 108};
        Col hi = giant ? Col{176, 190, 208} : Col{188, 204, 220};
        disc(r, x + 1, y + 1, rad, INK, 235);
        disc(r, x, y, rad, base, 255);
        disc(r, x - rad * 0.12, y - rad * 0.14, rad * 0.84, mid, 245);
        disc(r, x - rad * 0.22, y - rad * 0.24, rad * 0.56, mixCol(mid, hi, 0.55), 225);
        // iron bands (rotated with angle)
        for (int b = 0; b < 2; ++b) {
            double a = h.angle * (giant ? 0.5 : 1.0) + b * ch3::PI * 0.5;
            double ux = std::cos(a), uy = std::sin(a);
            thickC(r, x - ux * rad * 0.94, y - uy * rad * 0.94, x + ux * rad * 0.94, y + uy * rad * 0.94, giant ? 3.4 : 2.6, FRAME_LO, 210);
            thickC(r, x - ux * rad * 0.94, y - uy * rad * 0.94, x + ux * rad * 0.94, y + uy * rad * 0.94, 1.0, FRAME_HI, 140);
        }
        // central rune: restrained crimson hazard mark
        double a2 = h.angle * 1.4;
        diamond(r, x + std::cos(a2) * rad * 0.34, y + std::sin(a2) * rad * 0.34, rad * 0.2, rad * 0.2, giant ? CRIMSON_HI : CRIMSON, 215);
        if (giant) {
            ellRing(r, x, y, rad * 0.64, rad * 0.64, CRIMSON, 170, 2.0, 26);
            for (int k = 0; k < 4; ++k) {
                double a = h.angle + k * (ch3::PI * 0.5) + 0.4;
                diamond(r, x + std::cos(a) * rad * 0.76, y + std::sin(a) * rad * 0.76, 3.6, 4.2, CRIMSON_HI, 185);
            }
            glow(r, x, y, rad * 1.9, CRIMSON, 36);
        } else {
            ellRing(r, x, y, rad * 0.72, rad * 0.72, CRIMSON_LO, 125, 1.6, 22);
        }
        // specular highlights
        ellipseC(r, x - rad * 0.34, y - rad * 0.4, rad * 0.34, rad * 0.2, WHITE, 190);
        ellipseC(r, x - rad * 0.44, y - rad * 0.46, rad * 0.16, rad * 0.09, WHITE, 230);
        ellArc(r, x, y, rad * 0.84, rad * 0.84, 0.2, 1.5, hi, 150, 1.8, 14);
        ellArc(r, x, y, rad * 0.84, rad * 0.84, ch3::PI + 0.2, ch3::PI + 1.2, giant ? CRIMSON : FRAME, 115, 1.6, 12);
        // sparse glint
        double tw = 0.5 + 0.5 * std::sin(anim * 0.08 + i * 1.7 + h.angle);
        if (tw > 0.74) star(r, x - rad * 0.36, y - rad * 0.42, 3.2 + 1.8 * (tw - 0.74) / 0.26, WHITE, (int)(110 + 90 * (tw - 0.74) / 0.26));
    }
}

static inline void drawPickups(const Scene& s) {
    if (!s.v->pickups) return;
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const std::vector<ch3::Ch3Pickup>& ps = *s.v->pickups;
    for (size_t i = 0; i < ps.size(); ++i) {
        const ch3::Ch3Pickup& p = ps[i];
        if (!p.active) continue;
        int alpha = 255;
        if (p.timer > 0 && p.timer < 80) {
            double bl = 0.5 + 0.5 * std::sin(anim * 0.35 + i);
            alpha = (int)(150 + 105 * bl);
        }
        double bob = std::sin(anim * 0.07 + p.bobSeed * 0.7 + i * 1.3) * 2.6;
        double x = p.x, y = p.y + bob;
        double pulse = 0.5 + 0.5 * std::sin(anim * 0.11 + p.bobSeed + i);
        // shadow + floor glint
        ellipseC(r, p.x, p.y + 12, 10, 3.6, INK, 110);
        if (p.kind == ch3::PICK_HEART) {
            glow(r, x, y, 24 + 4 * pulse, CRIMSON_HI, (int)(alpha * (0.38 + 0.22 * pulse)));
            drawHeartIcon(r, x, y, 2, true, pulse);
            star(r, x + 8, y - 8, 4.0 + 2.0 * pulse, CRIMSON_HI, (int)(alpha * (0.5 + 0.4 * pulse)));
        } else if (p.kind == ch3::PICK_KEY) {
            // key = collectible: warm amber halo under the (amber) key icon
            glow(r, x, y, 28 + 4 * pulse, AMBER, (int)(alpha * (0.46 + 0.22 * pulse)));
            glow(r, x, y, 16, GOLD_HI, (int)(alpha * 0.28));
            drawSmallKeyIcon(r, x, y - 1, 1.35, true, alpha, pulse);
            star(r, x - 9, y - 11, 4.2 + 2.0 * pulse, AMBER_HI, (int)(alpha * (0.55 + 0.35 * pulse)));
            for (int k = 0; k < 3; ++k) {
                double a = anim * 0.04 + k * 2.094 + i;
                star(r, x + std::cos(a) * 17, y + std::sin(a) * 11, 2.6, AMBER_HI, (int)(alpha * (0.36 + 0.28 * std::sin(anim * 0.1 + k))));
            }
        } else {
            // PICK_SHARD: prism shard collectible — cyan shard + warm amber pickup halo
            double size = 11.0 + 1.2 * pulse;
            glow(r, x, y, 36 + 8 * pulse, AMBER, (int)(alpha * (0.34 + 0.2 * pulse)));
            glow(r, x, y, 24, CYAN, (int)(alpha * 0.42));
            drawPrismShard(r, x, y, size, anim * 0.014 + p.bobSeed * 0.2 + i * 0.3, alpha, 210);
            for (int k = 0; k < 4; ++k) {
                double a = anim * 0.03 + k * ch3::PI * 0.5 + p.bobSeed;
                star(r, x + std::cos(a) * 20, y + std::sin(a) * 13, 3.0 + 1.8 * pulse, (k & 1) ? AMBER_HI : CYAN_HI, (int)(alpha * (0.46 + 0.36 * pulse)));
            }
            // small prismatic ring
            ellRing(r, p.x, p.y + 10, 16 + 2 * pulse, 6 + pulse, AMBER_HI, (int)(alpha * 0.35), 1.4, 24);
        }
    }
}

// ============================================================================
//  12. ENEMIES
// ============================================================================
static inline Col flashCol(const Col& c, double fk) {
    if (fk <= 0.001) return c;
    return mixCol(c, WHITE, ch3::clamp01(fk * 0.82));
}
static inline void enemyStun(SDL_Renderer* r, double x, double y, int anim, int seed) {
    for (int k = 0; k < 3; ++k) {
        double a = anim * 0.12 + k * 2.094 + seed;
        double sx = x + std::cos(a) * 13, sy = y + std::sin(a) * 4.5;
        star(r, sx, sy, 4.0, SILVER_HI, 210);
        diamond(r, sx, sy, 2.0, 2.4, WHITE, 220);
    }
}
static inline void drawEnemyPips(const Scene& s, const ch3::Ch3Enemy& e, double cx, double topY, bool hide) {
    if (hide || e.type == ch3::EN_BUBBLE) return;
    int mh = e.maxHp, hp = ch3::clampi(e.hp, 0, mh);
    if (mh <= 0 || hp >= mh) return;
    int n = std::min(mh, 10);
    double step = 7.0;
    double x0 = cx - (n - 1) * step * 0.5;
    for (int i = 0; i < n; ++i) {
        bool on = i < hp;
        double px = x0 + i * step, py = topY;
        if (on) {
            diamond(s.r, px, py, 3.0, 3.6, CRIMSON, 255);
            diamond(s.r, px, py, 1.6, 2.0, CRIMSON_HI, 255);
        } else {
            diamond(s.r, px, py, 3.0, 3.6, Col{22, 14, 22}, 235);
            diamondO(s.r, px, py, 3.0, 3.6, Col{110, 74, 84}, 190);
        }
    }
    fillR(s.r, (int)(x0 - 6), (int)topY + 6, (int)(n * step + 12), 1, INK, 130);
}
static inline void drawSpawnShimmer(const Scene& s, const ch3::Ch3Enemy& e) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double x = e.homeX, y = e.homeY;
    double prog = 1.0 - ch3::clamp01((double)e.spawnDelay / 40.0);
    bool skull = (e.type == ch3::EN_SKULL);
    Col warm = skull ? CRIMSON : CYAN;
    Col warmHi = skull ? CRIMSON_HI : CYAN_HI;
    Col cold = skull ? CRIMSON_LO : FRAME_LO;
    // floor crack + warning ripple
    ellRing(r, x, y + 10, 22 + 10 * prog, 9 + 4 * prog, cold, 210, 1.8, 26);
    ellRing(r, x, y + 10, 13 + 6 * prog, 5 + 2.5 * prog, warmHi, 235, 1.8, 22);
    for (int k = 0; k < 4; ++k) {
        double a = k * 1.57 + 0.5 + e.id;
        crackLine(r, x + std::cos(a) * 10, y + 10 + std::sin(a) * 4, a, 16 + 8 * prog, k + e.id * 7 + 3, skull ? CRIMSON_HI : SILVER, 160, 1.0, 3);
    }
    // rising glass column
    quad(r, x - 16, y + 12, x + 16, y + 12, x + 6, y - 26 - 12 * prog, x - 6, y - 26 - 12 * prog, warmHi, 72);
    quad(r, x - 9, y + 12, x + 9, y + 12, x + 3, y - 22 - 10 * prog, x - 3, y - 22 - 10 * prog, WHITE, 46);
    // glass shards rising & spinning
    for (int k = 0; k < 9; ++k) {
        double ph = std::fmod(anim * 0.032 + k * 0.137 + e.id * 0.11, 1.0);
        double a = k * 0.897 + anim * 0.05 + e.id;
        double rr = 10 + 12 * phash01((unsigned)(k * 17 + e.id * 7 + 3));
        double sx = x + std::cos(a) * rr;
        double sy = y + 8 - ph * (28 + 18 * prog) + std::sin(a) * rr * 0.4;
        double sz = 4.0 + 4.5 * phash01((unsigned)(k * 13 + 5));
        double rot = anim * 0.06 + k;
        SDL_Point pts[3] = {
            {(int)std::lround(sx + std::cos(rot) * sz), (int)std::lround(sy + std::sin(rot) * sz)},
            {(int)std::lround(sx + std::cos(rot + 2.2) * sz * 0.72), (int)std::lround(sy + std::sin(rot + 2.2) * sz * 0.72)},
            {(int)std::lround(sx + std::cos(rot + 4.1) * sz * 0.8), (int)std::lround(sy + std::sin(rot + 4.1) * sz * 0.8)}
        };
        polyC(r, pts, 3, (k & 1) ? CYAN : VIOLET, (int)(230 * (1.0 - ph * 0.4)));
        lineC(r, pts[0].x, pts[0].y, pts[1].x, pts[1].y, WHITE, 210);
        glow(r, sx, sy, sz * 2.0, (k & 1) ? CYAN_HI : VIOLET_HI, (int)((1.0 - ph) * 100));
    }
    // red/cyan glint + pulsing warning diamond
    glow(r, x, y - 2, 34 + 10 * prog, warm, (int)(100 + 60 * prog));
    glow(r, x, y - 2, 18, WHITE, (int)(80 + 70 * prog));
    star(r, x, y - 4 - prog * 8, 9.0 + 6.0 * prog + 2.0 * std::sin(anim * 0.3), warmHi, 240);
    double py = y - 34 - 10 * prog;
    glow(r, x, py, 14, warm, 120);
    diamond(r, x, py, 5.0 + 1.4 * std::sin(anim * 0.28), 6.4 + 1.6 * std::sin(anim * 0.28), warmHi, 250);
    diamond(r, x, py, 2.4, 3.2, WHITE, 250);
    ellRing(r, x, py, 11 + 3 * std::sin(anim * 0.22), 11 + 3 * std::sin(anim * 0.22), warmHi, 190, 1.4, 18);
}

static inline void drawPopo(const Scene& s, const ch3::Ch3Enemy& e, double fk) {
    SDL_Renderer* r = s.r;
    double t = s.anim * 0.115 + e.phase * 1.7 + e.id * 0.7;
    double hop = std::fabs(std::sin(t));
    double yoff = -hop * 6.0;
    double sx = 1.0 + 0.14 * (1 - hop), sy = 1.0 - 0.17 * (1 - hop);
    double x = e.x, y = e.y + yoff;
    ellipseC(r, e.x + 1.5, e.y + 11.0, 13.5 * (1 - 0.25 * hop), 4.8 * (1 - 0.2 * hop), INK, 132);
    ellipseC(r, e.x, e.y + 10.6, 11.0 * (1 - 0.2 * hop), 3.4, CYAN, 32);
    double rx = 12.6 * sx, ry = 10.6 * sy;
    Col cA = flashCol(Col{32, 70, 90}, fk), cB = flashCol(Col{58, 128, 148}, fk), cC = flashCol(Col{120, 210, 220}, fk);
    ellipseC(r, x, y + 1.5, rx + 1.7, ry + 1.5, flashCol(Col{8, 16, 26}, fk), 250);
    ellipseC(r, x, y, rx, ry, cA, 255);
    ellipseC(r, x - 0.8, y - 0.8, rx * 0.84, ry * 0.84, cB, 250);
    ellipseC(r, x - 2.0, y - 2.0, rx * 0.56, ry * 0.56, cC, 190);
    ellArc(r, x, y, rx * 0.86, ry * 0.86, 0.18, 2.5, SILVER_HI, 190, 2.0, 16);
    ellArc(r, x, y, rx * 0.72, ry * 0.66, 0.5, 1.8, SILVER_HI, 150, 1.4, 12);
    ellArc(r, x, y, rx, ry, 0.1, 1.9, CYAN_HI, 175, 1.8, 16);
    ellipseC(r, x - 4.6, y - 4.2, 4.4, 2.8, WHITE, 215);
    ellipseC(r, x - 5.6, y - 4.8, 2.0, 1.2, WHITE, 245);
    ellipseC(r, x + 5.2, y - 1.0, 2.8, 4.2, CYAN_HI, 105);
    // face toward player
    double lx = ch3::clampd((s.v->px - e.x) / 34.0, -1.0, 1.0) * 2.2;
    double ly = ch3::clampd((s.v->py - e.y) / 34.0, -1.0, 1.0) * 1.4;
    ellipseC(r, x - 3.6 + lx, y - 1.4 + ly, 2.0, 2.7, Col{8, 14, 22}, 245);
    ellipseC(r, x + 3.6 + lx, y - 1.4 + ly, 2.0, 2.7, Col{8, 14, 22}, 245);
    ellipseC(r, x - 3.4 + lx, y - 1.8 + ly, 1.0, 1.3, CYAN_HI, 245);
    ellipseC(r, x + 3.8 + lx, y - 1.8 + ly, 1.0, 1.3, CYAN_HI, 245);
    ellArc(r, x + lx * 0.4, y + 3.2 + ly * 0.5, 3.2, 2.0, 0.2, ch3::PI - 0.2, Col{8, 14, 22}, 230, 1.5, 10);
    if (hop < 0.32) {
        double d = (0.32 - hop) / 0.32;
        for (int k = -1; k <= 1; k += 2) {
            ellipseC(r, x + k * (rx + 4 + 3 * d), y - 2 - 3 * d, 2.2, 2.6, cB, (int)(200 * d));
            ellipseC(r, x + k * (rx + 3.4 + 3 * d), y - 2.8 - 3 * d, 0.9, 1.0, WHITE, (int)(220 * d));
        }
    }
    if (fk > 0.01) {
        glow(r, x, y, 24, WHITE, (int)(150 * fk));
        ellipseC(r, x, y, rx * 0.9, ry * 0.9, WHITE, (int)(190 * fk));
        star(r, x, y, 12 + 6 * fk, WHITE, (int)(230 * fk));
    }
    if (e.stunTimer > 0) enemyStun(r, x, y - ry - 9, s.anim, e.id);
}

static inline void drawStalfos(const Scene& s, const ch3::Ch3Enemy& e, double fk) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double dir = std::cos(e.facing) >= -0.001 ? 1.0 : -1.0;
    double sway = std::sin(anim * 0.13 + e.id * 1.3) * 2.4;
    double bob = std::fabs(std::sin(anim * 0.11 + e.id * 0.9)) * 2.0;
    double x = e.x + sway, y = e.y - bob;
    Col bone = flashCol(Col{210, 218, 228}, fk);
    Col boneD = flashCol(Col{142, 154, 168}, fk);
    Col boneHi = flashCol(WHITE, fk);
    Col obs = flashCol(Col{26, 30, 44}, fk);
    Col eyeC = flashCol(CYAN_HI, fk);
    // shadow
    ellipseC(r, e.x + 1, e.y + 14, 14, 5.0, INK, 130);
    ellipseC(r, e.x, e.y + 13.5, 10, 3.0, CYAN, 26);
    // legs (bone)
    for (int k = 0; k < 2; ++k) {
        double lx = x + (k ? 4.5 : -5.5);
        double lift = std::max(0.0, std::sin(anim * 0.15 + k * 3.14 + e.id)) * 2.4;
        thickC(r, lx, y + 2, lx + (k ? 1.5 : -1.5), y + 10 - lift, 3.2, boneD, 255);
        thickC(r, lx, y + 2, lx + (k ? 1.5 : -1.5), y + 10 - lift, 1.2, bone, 220);
        ellipseC(r, lx + (k ? 2.6 : -2.4), y + 12 - lift, 4.2, 2.6, bone, 255);
        fillR(r, (int)(lx + (k ? 0.4 : -5.6)), (int)(y + 11 - lift), 6, 2, obs, 240);
    }
    // pelvis / spine
    ellipseC(r, x, y + 1, 6.2, 3.6, obs, 255);
    ellRing(r, x, y + 1, 6.2, 3.6, boneD, 230, 1.4, 16);
    thickC(r, x, y - 8, x, y + 1, 3.0, bone, 255);
    thickC(r, x, y - 8, x, y + 1, 1.0, boneHi, 210);
    // ribcage (dark glass body + silver ribs)
    ellipseC(r, x, y - 4, 9.0, 8.2, obs, 250);
    for (int k = 0; k < 4; ++k) {
        double ry2 = y - 10.0 + k * 3.4;
        ellArc(r, x, ry2, 8.6 - k * 0.4, 3.2, 0.15, ch3::PI - 0.15, bone, 240, 2.0, 12);
        ellArc(r, x, ry2 - 0.6, 7.4 - k * 0.4, 2.6, 0.25, ch3::PI - 0.25, boneHi, 190, 1.0, 10);
    }
    // shoulder pads (obsidian + glass)
    for (int k = 0; k < 2; ++k) {
        double d = k ? 1 : -1;
        ellipseC(r, x + d * 11.0, y - 9.0, 5.4, 4.6, obs, 255);
        ellArc(r, x + d * 11.0, y - 9.0, 5.4, 4.6, k ? -1.2 : ch3::PI - 1.2, k ? 1.2 : ch3::PI + 1.2, FRAME, 220, 1.8, 10);
        diamond(r, x + d * 11.0, y - 9.5, 2.4, 3.0, SILVER, 210);
        // arms
        thickC(r, x + d * 11.5, y - 7, x + d * (13.5 + sway * 0.4), y + 1.5, 2.8, boneD, 255);
        thickC(r, x + d * 11.5, y - 7, x + d * (13.5 + sway * 0.4), y + 1.5, 1.0, bone, 200);
    }
    // weapon: glass/bone shard in the facing hand
    {
        double wx = x + dir * 15.5, wy = y - 2.0;
        double wrot = std::sin(anim * 0.09 + e.id * 1.1) * 0.4 - 0.5;
        double tipx = wx + dir * std::cos(wrot) * 13.0 - std::sin(wrot) * dir * 0 + std::sin(wrot) * 3.0;
        double tipy = wy + std::sin(wrot) * 12.0 - 4.0;
        tri(r, wx - 2.4, wy + 2.6, wx + 2.4, wy + 2.6, tipx, tipy, Col{92, 150, 178}, 245);
        lineC(r, wx, wy + 2, tipx, tipy, CYAN_HI, 230);
        lineC(r, wx - 2.0, wy + 2.4, tipx, tipy, WHITE, 150);
        glow(r, (wx + tipx) * 0.5, (wy + tipy) * 0.5, 12, CYAN, 60);
        diamond(r, wx, wy + 2.5, 3.0, 2.6, SILVER, 225);
    }
    // skull
    {
        double hx = x + dir * 1.0, hy = y - 17.0;
        // obsidian helm / crown
        tri(r, hx - 7.4, hy - 5.4, hx - 9.4, hy - 13.5, hx - 2.4, hy - 8.0, obs, 255);
        tri(r, hx + 7.4, hy - 5.4, hx + 9.4, hy - 13.5, hx + 2.4, hy - 8.0, obs, 255);
        lineC(r, hx - 9.4, hy - 13.5, hx - 2.4, hy - 8.0, FRAME, 210);
        lineC(r, hx + 9.4, hy - 13.5, hx + 2.4, hy - 8.0, FRAME, 210);
        diamond(r, hx, hy - 10.5, 2.6, 3.2, SILVER_HI, 230);
        // cranium
        ellipseC(r, hx, hy, 9.2, 8.4, bone, 255);
        ellipseC(r, hx - 2.6, hy - 2.6, 4.6, 2.8, boneHi, 190);
        ellArc(r, hx, hy, 9.2, 8.4, 0.2, 2.0, boneD, 220, 1.8, 14);
        // jaw
        fillR(r, (int)hx - 6, (int)hy + 5, 12, 5, boneD, 255);
        fillR(r, (int)hx - 5, (int)hy + 5, 10, 2, bone, 240);
        for (int k = 0; k < 4; ++k) fillR(r, (int)hx - 4 + k * 3, (int)hy + 6, 1, 3, obs, 230);
        // eye sockets
        ellipseC(r, hx - 3.8, hy + 0.4, 3.0, 3.4, Col{8, 10, 18}, 255);
        ellipseC(r, hx + 3.8, hy + 0.4, 3.0, 3.4, Col{8, 10, 18}, 255);
        double ep = 0.5 + 0.5 * std::sin(anim * 0.11 + e.id * 1.7);
        glow(r, hx - 3.8, hy + 0.4, 8, CYAN, (int)(90 + 60 * ep));
        glow(r, hx + 3.8, hy + 0.4, 8, CYAN, (int)(90 + 60 * ep));
        ellipseC(r, hx - 3.6, hy + 0.6, 1.4, 1.7, eyeC, 250);
        ellipseC(r, hx + 4.0, hy + 0.6, 1.4, 1.7, eyeC, 250);
        // nose
        tri(r, hx - 1.4, hy + 3.2, hx + 1.4, hy + 3.2, hx, hy + 5.4, Col{10, 12, 20}, 240);
        // crack
        lineC(r, hx + 3.6, hy - 7.4, hx + 1.6, hy - 4.6, boneD, 230);
        lineC(r, hx + 1.6, hy - 4.6, hx + 3.0, hy - 3.0, boneD, 200);
    }
    if (fk > 0.01) {
        glow(r, x, y - 5, 26, WHITE, (int)(140 * fk));
        star(r, x, y - 6, 13 + 6 * fk, WHITE, (int)(220 * fk));
    }
    if (e.stunTimer > 0) enemyStun(r, x, y - 28, anim, e.id);
}

static inline void drawEyegore(const Scene& s, const ch3::Ch3Enemy& e, double fk) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    bool red = (e.type == ch3::EN_RED_EYEGORE);
    bool key = (e.keyBearer != 0);
    bool waking = (e.state == 1) || (!e.awake && e.stateTimer > 0);
    double wake = 1.0 - ch3::clamp01((double)e.stateTimer / 40.0);
    bool asleep = (!e.awake && !waking);
    bool eyeOpen = (!asleep) && (!waking || wake > 0.55);
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.09 + e.id * 1.4);
    double bob = asleep ? 0 : std::sin(anim * 0.06 + e.id * 1.1) * 1.8;
    double x = e.x, y = e.y + bob;
    double rise = waking ? (1.0 - ch3::easeOutCubic(wake)) * 6.0 : 0.0;
    y += rise;
    // shadow
    ellipseC(r, e.x + 1.5, e.y + 17, 21, 7.5, INK, 130);
    ellipseC(r, e.x, e.y + 16.6, 16, 4.6, red ? CRIMSON : CYAN, asleep ? 18 : 30);
    // waking dust (cold; only the key-bearer carries warm gold)
    if (waking) {
        for (int k = 0; k < 5; ++k) {
            double a = k * 1.25 + anim * 0.04;
            double rr = 16 + 10 * wake;
            glow(r, x + std::cos(a) * rr, e.y + 12 + std::sin(a) * rr * 0.4 - 4 * (1 - wake), 10, key ? GOLD_HI : CYAN_HI, (int)(70 * (1 - wake) + 30));
        }
    }
    // aura: key-bearer gold / crimson sentinel
    if (key) {
        glow(r, e.x, y, 46, GOLD, (int)(66 + 34 * pulse));
        ellRing(r, e.x, e.y + 16, 24 + 2 * pulse, 8 + pulse, GOLD_HI, (int)(120 + 70 * pulse), 1.6, 28);
    }
    if (red) {
        glow(r, e.x, y, 46, CRIMSON, (int)(56 + 34 * pulse));
        ellRing(r, e.x, e.y + 16, 24 + 2 * pulse, 8 + pulse, CRIMSON_HI, (int)(110 + 70 * pulse), 1.6, 28);
    }
    Col body = red ? Col{104, 32, 44} : Col{98, 114, 134};
    Col dark = red ? Col{54, 14, 24} : Col{42, 54, 72};
    Col hi = red ? Col{226, 100, 108} : Col{190, 204, 220};
    Col trim = red ? CRIMSON_HI : (key ? GOLD_HI : FRAME);
    Col eyeIris = red ? CRIMSON_HI : (key ? GOLD_HI : CYAN_HI);
    Col eyeGlow = red ? CRIMSON : (key ? GOLD : CYAN);
    Col cBody = flashCol(body, fk), cDark = flashCol(dark, fk), cHi = flashCol(hi, fk), cTrim = flashCol(trim, fk);

    // side mirror-shard shoulder plates
    for (int k = 0; k < 2; ++k) {
        double d = k ? 1 : -1;
        SDL_Point sp[5] = {
            {(int)(x + d * 15), (int)(y - 5)}, {(int)(x + d * 26), (int)(y - 14)},
            {(int)(x + d * 30), (int)(y - 2)}, {(int)(x + d * 24), (int)(y + 9)}, {(int)(x + d * 14), (int)(y + 8)}
        };
        polyC(r, sp, 5, cDark, 255);
        polyC(r, (SDL_Point[]){{(int)(x + d * 18), (int)(y - 5)}, {(int)(x + d * 26), (int)(y - 12)}, {(int)(x + d * 28), (int)(y - 3)}, {(int)(x + d * 22), (int)(y + 4)}}, 4, cBody, 255);
        lineC(r, x + d * 26, y - 14, x + d * 30, y - 2, cTrim, 230);
        lineC(r, x + d * 30, y - 2, x + d * 24, y + 9, cTrim, 210);
        diamond(r, x + d * 25, y - 6, 3.2, 3.8, cTrim, 235);
    }
    // lower body / torso
    SDL_Point torso[8] = {
        {(int)(x - 17), (int)(y + 14)}, {(int)(x - 21), (int)(y + 2)}, {(int)(x - 16), (int)(y - 9)},
        {(int)(x - 8), (int)(y - 13)}, {(int)(x + 8), (int)(y - 13)}, {(int)(x + 16), (int)(y - 9)},
        {(int)(x + 21), (int)(y + 2)}, {(int)(x + 17), (int)(y + 14)}
    };
    polyC(r, torso, 8, cDark, 255);
    polyC(r, (SDL_Point[]){{(int)(x - 15), (int)(y + 10)}, {(int)(x - 18), (int)(y + 1)}, {(int)(x - 13), (int)(y - 8)}, {(int)(x - 3), (int)(y - 11)}, {(int)(x + 2), (int)(y - 4)}, {(int)(x - 3), (int)(y + 9)}}, 6, cBody, 255);
    polyC(r, (SDL_Point[]){{(int)(x + 4), (int)(y - 11)}, {(int)(x + 14), (int)(y - 7)}, {(int)(x + 18), (int)(y + 3)}, {(int)(x + 14), (int)(y + 12)}, {(int)(x + 6), (int)(y + 12)}, {(int)(x + 9), (int)(y + 2)}}, 6, Col{36, 42, 58}, 150);
    lineC(r, x - 15, y + 10, x - 18, y + 1, cHi, 170);
    lineC(r, x - 18, y + 1, x - 13, y - 8, cHi, 140);
    // chest trim band
    fillR(r, (int)(x - 16), (int)(y + 7), 32, 3, cTrim, 220);
    fillR(r, (int)(x - 16), (int)(y + 7), 32, 1, cHi, 210);
    for (int k = -1; k <= 1; ++k) diamond(r, x + k * 9, y + 8.5, 2.8, 3.0, cTrim, 240);
    // feet / base
    ellipseC(r, x - 9, y + 15, 6.0, 3.6, cDark, 255);
    ellipseC(r, x + 9, y + 15, 6.0, 3.6, cDark, 255);
    fillR(r, (int)(x - 13), (int)(y + 15), 8, 2, cTrim, 220);
    fillR(r, (int)(x + 5), (int)(y + 15), 8, 2, cTrim, 220);
    // head / brow
    SDL_Point head[7] = {
        {(int)(x - 12), (int)(y - 8)}, {(int)(x - 13), (int)(y - 17)}, {(int)(x - 6), (int)(y - 22)},
        {(int)(x + 6), (int)(y - 22)}, {(int)(x + 13), (int)(y - 17)}, {(int)(x + 12), (int)(y - 8)},
        {(int)(x), (int)(y - 5)}
    };
    polyC(r, head, 7, cBody, 255);
    polyC(r, (SDL_Point[]){{(int)(x - 12), (int)(y - 8)}, {(int)(x - 13), (int)(y - 17)}, {(int)(x - 6), (int)(y - 22)}, {(int)(x - 4), (int)(y - 18)}, {(int)(x - 8), (int)(y - 12)}}, 5, cHi, 150);
    // horns
    for (int k = 0; k < 2; ++k) {
        double d = k ? 1 : -1;
        tri(r, x + d * 7, y - 21, x + d * 16, y - 31, x + d * 13, y - 19, cDark, 255);
        lineC(r, x + d * 16, y - 31, x + d * 13, y - 19, cTrim, 240);
        diamond(r, x + d * 16, y - 31, 2.6, 3.2, cTrim, 240);
    }
    // forehead crest gem
    diamond(r, x, y - 19.5, 3.4, 4.0, cTrim, 240);
    glow(r, x, y - 19.5, 10, eyeGlow, 70);

    // ---- big eye ----
    double ey = y - 11.5;
    // socket rim
    ellRing(r, x, ey, 11.8, 11.8, flashCol(Col{40, 48, 62}, fk), 255, 3.0, 26);
    ellRing(r, x, ey, 10.6, 10.6, cTrim, 230, 1.8, 26);
    if (!eyeOpen) {
        // closed lid
        disc(r, x, ey, 9.6, flashCol(Col{22, 28, 40}, fk), 250);
        ellArc(r, x, ey - 4, 10.0, 8.0, 0.25, ch3::PI - 0.25, cHi, 230, 2.2, 18);
        ellArc(r, x, ey + 2.0, 9.0, 5.0, 0.3, ch3::PI - 0.3, cDark, 240, 2.0, 16);
        lineC(r, x - 8, ey - 1, x + 8, ey - 1, flashCol(Col{16, 20, 30}, fk), 240);
        // lashes
        for (int k = -2; k <= 2; ++k) {
            lineC(r, x + k * 3.6, ey - 5.4, x + k * 4.4, ey - 8.2, cTrim, 210);
        }
        if (waking) {
            double g = ch3::clamp01(wake);
            glow(r, x, ey, 14 + 10 * g, eyeGlow, (int)(90 * g));
        }
    } else {
        // open eye: sclera, iris, slit pupil tracking the player
        disc(r, x, ey, 9.8, flashCol(Col{12, 18, 28}, fk), 255);
        ellipseC(r, x, ey, 8.8, 8.8, flashCol(red ? Col{52, 16, 26} : Col{18, 38, 52}, fk), 255);
        double pdx = s.v->px - e.x, pdy = s.v->py - e.y;
        double pl = std::sqrt(pdx * pdx + pdy * pdy);
        if (pl > 0.01) { pdx /= pl; pdy /= pl; }
        double ox = pdx * 2.8, oy = pdy * 2.4;
        // iris rings
        disc(r, x + ox, ey + oy, 6.6, flashCol(mixCol(eyeGlow, eyeIris, 0.4), fk), 255);
        disc(r, x + ox, ey + oy, 5.0, flashCol(eyeIris, fk), 255);
        disc(r, x + ox - 0.8, ey + oy - 0.8, 3.2, flashCol(WHITE, fk), 180);
        // slit pupil
        ellipseC(r, x + ox, ey + oy, 1.7, 4.0, Col{8, 10, 16}, 250);
        // highlights
        ellipseC(r, x + ox - 2.6, ey + oy - 2.8, 1.8, 1.4, WHITE, 240);
        ellipseC(r, x + ox + 2.4, ey + oy + 2.0, 1.0, 0.9, eyeIris, 200);
        // glow
        glow(r, x + ox, ey + oy, 20 + 4 * pulse, eyeGlow, (int)(100 + 50 * pulse));
        star(r, x + ox - 2.4, ey + oy - 2.6, 5.0 + 2.0 * pulse, WHITE, 190);
        // eyelid arc
        ellArc(r, x, ey, 10.0, 10.0, ch3::PI * 1.05, ch3::PI * 1.95, flashCol(Col{80, 96, 116}, fk), 230, 2.2, 16);
    }
    // fine cracks (red: glowing immune fissures; normal: stone cracks)
    if (red) {
        Col cc = flashCol(CRIMSON_HI, fk);
        double cg = 0.55 + 0.45 * pulse;
        thickC(r, x - 15, y + 1, x - 9, y - 4, 1.8, cc, (int)(160 + 80 * cg));
        thickC(r, x - 9, y - 4, x - 11, y - 9, 1.8, cc, (int)(150 + 80 * cg));
        thickC(r, x + 14, y + 4, x + 9, y - 1, 1.8, cc, (int)(160 + 80 * cg));
        thickC(r, x + 9, y - 1, x + 12, y - 7, 1.8, cc, (int)(150 + 80 * cg));
        thickC(r, x - 4, y + 12, x + 1, y + 8, 1.6, cc, (int)(150 + 70 * cg));
        glow(r, x - 11, y - 2, 12, CRIMSON, (int)(60 + 50 * cg));
        glow(r, x + 11, y + 1, 12, CRIMSON, (int)(60 + 50 * cg));
        // rune shards orbiting
        for (int k = 0; k < 4; ++k) {
            double a = anim * 0.05 + k * ch3::PI * 0.5;
            star(r, x + std::cos(a) * 27, y - 4 + std::sin(a) * 16, 4.0 + 2.0 * pulse, CRIMSON_HI, (int)(120 + 80 * pulse));
        }
    } else {
        lineC(r, x - 14, y + 3, x - 10, y, SILVER_LO, 170);
        lineC(r, x + 15, y + 2, x + 11, y - 2, SILVER_LO, 150);
        lineC(r, x - 2, y + 13, x + 2, y + 10, SILVER_LO, 140);
    }
    // key-bearer: floating gold key sigil above
    if (key) {
        double ky = y - 36 + std::sin(anim * 0.08 + e.id) * 2.4;
        glow(r, x, ky, 20, GOLD, (int)(100 + 60 * pulse));
        ringC(r, x, ky - 4.5, 4.2, GOLD_HI, 245, 16);
        ringC(r, x, ky - 4.5, 2.6, GOLD_LO, 230, 14);
        thickC(r, x, ky - 1, x, ky + 7, 2.8, GOLD_HI, 245);
        thickC(r, x, ky - 1, x, ky + 7, 1.2, WHITE, 220);
        fillR(r, (int)x + 1, (int)ky + 2, 4, 2, GOLD_HI, 245);
        fillR(r, (int)x + 1, (int)ky + 5, 3, 2, GOLD_HI, 245);
        diamond(r, x, ky - 4.5, 1.8, 2.2, CYAN_HI, 250);
        star(r, x + 7, ky - 7, 4.5 + 2.0 * pulse, GOLD_HI, 220);
    }
    if (fk > 0.01) {
        glow(r, x, y - 4, 30, WHITE, (int)(150 * fk));
        ellipseC(r, x, y - 4, 20, 22, WHITE, (int)(90 * fk));
        star(r, x, y - 10, 15 + 7 * fk, WHITE, (int)(230 * fk));
        if (red) {
            // immune shield flash when bullets bounce off
            ellRing(r, x, y - 4, 30 + 3 * fk, 26 + 3 * fk, CRIMSON_HI, (int)(210 * fk), 2.6, 30);
            for (int k = 0; k < 6; ++k) {
                double a = k * ch3::PI / 3.0 + 0.4;
                lineC(r, x + std::cos(a) * 30, y - 4 + std::sin(a) * 26, x + std::cos(a) * 38, y - 4 + std::sin(a) * 33, CRIMSON_HI, (int)(200 * fk));
            }
        }
    }
    if (e.stunTimer > 0) enemyStun(r, x, y - 34, anim, e.id);
}

static inline void drawBubble(const Scene& s, const ch3::Ch3Enemy& e, double fk) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double t = anim * 0.055 + e.phase * 2.1 + e.id * 0.9;
    double x = e.x + std::sin(t * 0.7) * 4.0;
    double y = e.y + std::sin(t) * 4.5;
    // trailing ribbons
    for (int k = 0; k < 3; ++k) {
        double off = (k - 1) * 3.4;
        double px = x + off, py = y + 8;
        for (int j = 1; j <= 8; ++j) {
            double f = j / 8.0;
            double nx = x + off + std::sin(t * 1.6 + k * 1.7 + f * 4.2) * (5.0 + 3.0 * f);
            double ny = y + 8 + f * 24.0 + (k - 1) * 2.0;
            int a = (int)((1.0 - f) * (k == 1 ? 130 : 90));
            thickC(r, px, py, nx, ny, 3.2 - f * 1.8, mixCol(BUBBLE, CYAN, f * 0.5), a);
            px = nx; py = ny;
        }
    }
    // halo glow
    glow(r, x, y, 34, BUBBLE, (int)(70 + 24 * std::sin(t * 1.3)));
    glow(r, x, y, 20, CYAN_HI, 60);
    // orb
    ellipseC(r, x, y, 13.2, 13.8, Col{64, 108, 134}, 190);
    ellipseC(r, x, y, 12.0, 12.8, Col{120, 186, 210}, 220);
    ellipseC(r, x - 2.0, y - 2.4, 9.2, 9.8, Col{182, 234, 248}, 210);
    ellipseC(r, x - 4.4, y - 5.0, 3.6, 3.0, WHITE, 235);
    ellArc(r, x, y, 12.4, 13.0, 0.3, 1.7, WHITE, 190, 1.8, 14);
    ellArc(r, x, y, 12.4, 13.0, ch3::PI + 0.3, ch3::PI + 1.4, VIOLET_HI, 150, 1.6, 12);
    // skull-ish face inside
    ellipseC(r, x - 3.8, y - 1.0, 3.0, 3.6, Col{20, 34, 50}, 235);
    ellipseC(r, x + 3.8, y - 1.0, 3.0, 3.6, Col{20, 34, 50}, 235);
    double ep = 0.5 + 0.5 * std::sin(t * 1.8);
    fillR(r, (int)(x - 4), (int)(y - 1.6), 2, 2, CYAN_HI, (int)(170 + 70 * ep));
    fillR(r, (int)(x + 3), (int)(y - 1.6), 2, 2, CYAN_HI, (int)(170 + 70 * ep));
    tri(r, x - 1.6, y + 2.4, x + 1.6, y + 2.4, x, y + 4.4, Col{20, 34, 50}, 230);
    for (int k = 0; k < 3; ++k) fillR(r, (int)(x - 3 + k * 2.4), (int)(y + 6.4), 2, 2, Col{20, 34, 50}, 210);
    // crack
    lineC(r, x + 5.4, y - 9.0, x + 2.4, y - 5.0, WHITE, 200);
    lineC(r, x + 2.4, y - 5.0, x + 4.2, y - 2.6, WHITE, 170);
    // orbiting sparkles / ribbons of light
    for (int k = 0; k < 5; ++k) {
        double a = t * 1.4 + k * 1.257;
        double rr = 21 + 3.5 * std::sin(t * 2.0 + k);
        star(r, x + std::cos(a) * rr, y + std::sin(a) * rr * 0.72, 3.2 + 1.8 * std::sin(t * 2.4 + k), (k & 1) ? WHITE : BUBBLE, (int)(120 + 90 * std::sin(t * 1.7 + k)));
    }
    // soft floor shimmer
    ellipseC(r, e.x, e.y + 20, 12, 3.6, CYAN, 26);
    (void)fk;
}

static inline void drawSkull(const Scene& s, const ch3::Ch3Enemy& e, double fk) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double t = anim * 0.075 + e.id * 1.2;
    double bob = std::sin(t) * 3.6;
    double x = e.x + std::sin(t * 0.6) * 2.0, y = e.y + bob;
    Col bone = flashCol(Col{220, 228, 238}, fk);
    Col boneD = flashCol(Col{140, 152, 168}, fk);
    Col boneHi = flashCol(WHITE, fk);
    Col glass = flashCol(Col{84, 142, 170}, fk);
    // shadow on floor
    ellipseC(r, e.x + 2, e.y + 17, 12, 4.2, INK, 105);
    // trailing glass shards
    for (int k = 0; k < 4; ++k) {
        double ph = std::fmod(anim * 0.03 + k * 0.25, 1.0);
        double sx = e.x - 8 - ph * 22 + std::sin(anim * 0.08 + k * 1.7) * 4;
        double sy = e.y + 6 + std::sin(anim * 0.09 + k * 2.3) * 5 + ph * 6;
        double sz = 4.0 - ph * 2.0;
        diamond(r, sx, sy, sz * 0.7, sz * 1.4, CYAN_HI, (int)((1 - ph) * 180));
        if (k == 0) glow(r, sx, sy, 10, CYAN, 50);
    }
    // crystal wings
    for (int k = 0; k < 2; ++k) {
        double d = k ? 1 : -1;
        double flap = std::sin(anim * 0.28 + e.id * 1.3 + k * 0.3) * 0.45;
        double wx = x + d * 10, wy = y - 2;
        double tipx = wx + d * (17.0 + 4.0 * std::cos(flap)), tipy = wy - 9.0 - 8.0 * std::sin(flap + 0.5) - 3.0;
        SDL_Point wg[4] = {{(int)wx, (int)(wy - 5)}, {(int)tipx, (int)tipy}, {(int)(tipx - d * 5.0), (int)(tipy + 11.0)}, {(int)(wx + d * 4.0), (int)(wy + 4.0)}};
        polyC(r, wg, 4, mixCol(glass, CYAN, 0.35), 210);
        lineC(r, wx, wy - 5, tipx, tipy, WHITE, 220);
        lineC(r, wx, wy - 5, wx + d * 4, wy + 4, CYAN_HI, 190);
        lineC(r, tipx, tipy, tipx - d * 5, tipy + 11, VIOLET_HI, 170);
        glow(r, (wx + tipx) * 0.5, (wy + tipy) * 0.5, 12, CYAN, 55);
    }
    // mirror skull
    ellipseC(r, x, y, 13.0, 12.0, boneD, 255);
    ellipseC(r, x, y - 1.0, 12.4, 11.0, bone, 255);
    ellipseC(r, x - 3.2, y - 4.4, 6.0, 4.0, boneHi, 190);
    ellArc(r, x, y - 1, 12.4, 11.0, 0.2, 1.8, boneD, 220, 1.8, 16);
    // jaw / teeth
    fillR(r, (int)x - 8, (int)y + 6, 16, 6, boneD, 255);
    fillR(r, (int)x - 7, (int)y + 6, 14, 2, bone, 245);
    for (int k = 0; k < 5; ++k) fillR(r, (int)x - 6 + k * 3, (int)y + 8, 2, 4, flashCol(Col{26, 30, 44}, fk), 230);
    // eye sockets
    ellipseC(r, x - 5.0, y - 0.6, 4.0, 4.4, Col{8, 10, 18}, 255);
    ellipseC(r, x + 5.0, y - 0.6, 4.0, 4.4, Col{8, 10, 18}, 255);
    double ep = 0.5 + 0.5 * std::sin(anim * 0.13 + e.id * 1.7);
    // skulls: silver bone + crimson eyes (danger), never gold
    Col ec = (e.hp <= 1) ? CRIMSON_HI : CRIMSON;
    glow(r, x - 5, y - 0.6, 10, CRIMSON, (int)(90 + 70 * ep));
    glow(r, x + 5, y - 0.6, 10, CRIMSON, (int)(90 + 70 * ep));
    ellipseC(r, x - 4.8, y - 0.4, 1.8, 2.2, ec, 255);
    ellipseC(r, x + 5.2, y - 0.4, 1.8, 2.2, ec, 255);
    // nose + crack
    tri(r, x - 1.8, y + 3.0, x + 1.8, y + 3.0, x, y + 5.8, Col{10, 12, 20}, 245);
    lineC(r, x + 4.6, y - 9.6, x + 2.2, y - 6.0, boneD, 240);
    lineC(r, x + 2.2, y - 6.0, x + 4.4, y - 4.0, boneD, 210);
    // mirror glint
    star(r, x - 5.0, y - 6.4, 5.0 + 2.0 * ep, WHITE, (int)(140 + 90 * ep));
    if (fk > 0.01) {
        glow(r, x, y, 26, WHITE, (int)(150 * fk));
        ellipseC(r, x, y, 12, 11, WHITE, (int)(190 * fk));
        star(r, x, y, 14 + 6 * fk, WHITE, (int)(230 * fk));
    }
    if (e.stunTimer > 0) enemyStun(r, x, y - 22, anim, e.id);
}

static inline void drawEnemies(const Scene& s) {
    SDL_Renderer* r = s.r;
    if (!s.v->enemies) return;
    const std::vector<ch3::Ch3Enemy>& es = *s.v->enemies;
    const ch3::Ch3LockView& lk = s.v->lock;
    for (size_t i = 0; i < es.size(); ++i) {
        const ch3::Ch3Enemy& e = es[i];
        if (!e.active) continue;
        if (e.spawnDelay > 0) { drawSpawnShimmer(s, e); continue; }
        double fk = e.flashTimer > 0 ? ch3::clamp01((double)e.flashTimer / 8.0) : 0.0;
        bool lockedHere = (lk.active != 0 && lk.targetKind == ch3::LT_ENEMY && lk.targetIndex == (int)i);
        double pipTop = e.y - 30;
        // 3D cast shadow (lower-right) + contact AO so enemies sit on the polished floor
        if (e.type == ch3::EN_BUBBLE) {
            ellipseC(r, e.x + 4, e.y + 20, 12, 4.0, SHADOW_C, 68);
        } else if (e.type == ch3::EN_SKULL) {
            ellipseC(r, e.x + 5, e.y + 13, 15, 5.4, SHADOW_C, 105);
            ellipseC(r, e.x + 2, e.y + 12, 10, 3.2, INK, 85);
        } else {
            quad(r, e.x - 14, e.y + 13, e.x + 14, e.y + 13, e.x + 22, e.y + 20, e.x + 4, e.y + 20, SHADOW_C, 82);
            ellipseC(r, e.x + 5, e.y + 16.5, 18, 6.4, SHADOW_C, 104);
            ellipseC(r, e.x + 2, e.y + 15.0, 12, 4.0, INK, 78);
        }
        switch (e.type) {
            case ch3::EN_POPO: drawPopo(s, e, fk); pipTop = e.y - 24; break;
            case ch3::EN_STALFOS: drawStalfos(s, e, fk); pipTop = e.y - 40; break;
            case ch3::EN_EYEGORE: drawEyegore(s, e, fk); pipTop = e.y - 48; break;
            case ch3::EN_RED_EYEGORE: drawEyegore(s, e, fk); pipTop = e.y - 48; break;
            case ch3::EN_BUBBLE: drawBubble(s, e, fk); break;
            case ch3::EN_SKULL: drawSkull(s, e, fk); pipTop = e.y - 32; break;
            default: break;
        }
        if (e.type != ch3::EN_BUBBLE) drawEnemyPips(s, e, e.x, pipTop, lockedHere);
    }
}

// ============================================================================
//  13. PLAYER + BULLETS
// ============================================================================
static inline void drawPlayer(const Scene& s) {
    SDL_Renderer* r = s.r;
    const ch3::Ch3View& v = *s.v;
    double x = v.px, y = v.py;
    // floor reflection: cast shadow lower-right + soft puddle + vertical mirror smear
    quad(r, x - 9, y + 13, x + 9, y + 13, x + 16, y + 19, x + 2, y + 19, SHADOW_C, 72);
    ellipseC(r, x + 4, y + 16.5, 13, 4.6, SHADOW_C, 84);
    ellipseC(r, x, y + 15.5, 12, 4.4, INK, 110);
    ellipseC(r, x + 1, y + 15.0, 8, 2.4, CYAN, 30);
    for (int k = 0; k < 4; ++k) fillR(r, (int)(x - 6 + k * 3), (int)(y + 16 + k), 2, 4 - (k > 1 ? 2 : 0), SILVER_HI, 26 - k * 4);
    ch3paint::setBryssaCannon(v.hasCannon != 0);
    ch3paint::drawBryssaImpl(r, x, y, v.facing, v.walkPhase, v.invFrames, 1.0, 255, v.hasCannon != 0);
    // low-hp warning halo
    if (v.hp <= 2 && v.hp > 0) {
        double p = 0.5 + 0.5 * std::sin(s.anim * 0.2);
        ellRing(r, x, y + 3, 20 + 2 * p, 10 + p, CRIMSON_HI, (int)(50 + 55 * p), 1.4, 22);
    }
}

static inline void drawBulletOne(SDL_Renderer* r, const ch3::Ch3Bullet& b, int anim, bool enemy, bool boss, bool shard, bool dart) {
    (void)anim;
    double x = b.x, y = b.y;
    double sp = std::sqrt(b.vx * b.vx + b.vy * b.vy);
    double ux = sp > 0.01 ? b.vx / sp : 1.0, uy = sp > 0.01 ? b.vy / sp : 0.0;
    double nx = -uy, ny = ux;
    if (!enemy) {
        // player basic bolt: small clumsy cyan/white pellet
        double wob = std::sin(b.age * 0.55 + b.seed * 0.7) * 1.6;
        double px = x + nx * wob, py = y + ny * wob;
        // short trail
        for (int k = 3; k >= 1; --k) {
            double t = k * 3.2;
            disc(r, px - ux * t, py - uy * t, 2.6 - k * 0.6, CYAN, 70 - k * 18);
        }
        glow(r, px, py, 12, CYAN, 120);
        ellipseC(r, px, py, 4.2, 2.6, CYAN, 230);
        ellipseC(r, px - ux * 1.2, py - uy * 1.2, 2.6, 1.7, CYAN_HI, 250);
        ellipseC(r, px - ux * 1.8, py - uy * 1.8, 1.4, 1.0, WHITE, 255);
        // tiny wobble spark
        star(r, px + nx * (wob * 1.8), py + ny * (wob * 1.8), 3.0, WHITE, 150);
        star(r, px - ux * 5.0 + nx * wob, py - uy * 5.0 + ny * wob, 2.6, CYAN_HI, 120);
        return;
    }
    if (dart) {
        // mechanism dart: slim needle
        for (int k = 4; k >= 1; --k) lineC(r, x - ux * k * 4.5, y - uy * k * 4.5, x - ux * (k + 1) * 4.5, y - uy * (k + 1) * 4.5, VIOLET, 90 - k * 16);
        glow(r, x, y, 12, VIOLET_HI, 100);
        thickC(r, x - ux * 8, y - uy * 8, x + ux * 7, y + uy * 7, 3.0, VIOLET, 230);
        thickC(r, x - ux * 8, y - uy * 8, x + ux * 7, y + uy * 7, 1.4, VIOLET_HI, 250);
        tri(r, x + ux * 7, y + uy * 7, x + ux * 2 + nx * 3.4, y + uy * 2 + ny * 3.4, x + ux * 2 - nx * 3.4, y + uy * 2 - ny * 3.4, WHITE, 245);
        star(r, x + ux * 8, y + uy * 8, 4.5, WHITE, 200);
        return;
    }
    if (shard || boss) {
        // mirror shard / boss bolt: silver-violet prismatic shard (never warm)
        double ph = b.age * 0.22 + b.seed;
        double ang = std::atan2(uy, ux);
        for (int k = 4; k >= 1; --k) {
            double t = k * 5.0;
            disc(r, x - ux * t, y - uy * t, 3.6 - k * 0.6, shard ? VIOLET : CYAN, 80 - k * 17);
        }
        glow(r, x, y, 20, shard ? VIOLET_HI : CYAN_HI, 120);
        glow(r, x, y, 12, CYAN, 90);
        // diamond body rotated with direction
        double sz = shard ? 7.2 : 6.0;
        double ca = std::cos(ang), sa = std::sin(ang);
        double px = x + ux * 2.0, py = y + uy * 2.0;
        SDL_Point body[4] = {
            {(int)std::lround(px + ca * sz * 1.5), (int)std::lround(py + sa * sz * 1.5)},
            {(int)std::lround(px - sa * sz * 0.72), (int)std::lround(py + ca * sz * 0.72)},
            {(int)std::lround(px - ca * sz * 1.3), (int)std::lround(py - sa * sz * 1.3)},
            {(int)std::lround(px + sa * sz * 0.72), (int)std::lround(py - ca * sz * 0.72)}
        };
        polyC(r, body, 4, shard ? mixCol(VIOLET, SILVER, 0.4) : mixCol(CYAN, VIOLET, 0.35), 235);
        polyC(r, (SDL_Point[]){{body[0].x, body[0].y}, {(int)std::lround(px + sa * sz * 0.3), (int)std::lround(py - ca * sz * 0.3)}, {(int)std::lround(px - ca * sz * 0.6), (int)std::lround(py - sa * sz * 0.6)}}, 3, WHITE, 190);
        lineC(r, body[0].x, body[0].y, body[2].x, body[2].y, WHITE, 220);
        lineC(r, body[1].x, body[1].y, body[3].x, body[3].y, CYAN_HI, 200);
        diamond(r, px, py, sz * 0.36, sz * 0.36, WHITE, 250);
        star(r, px + nx * 6, py + ny * 6, 4.5 + 2.0 * std::sin(ph * 3.0), shard ? VIOLET_HI : CYAN_HI, 200);
        star(r, px - nx * 6, py - ny * 6, 3.6 + 1.6 * std::sin(ph * 2.3 + 1), VIOLET_HI, 170);
        return;
    }
    // standard enemy bolt: crimson orb with dark rim & bright core
    double p = 0.5 + 0.5 * std::sin(b.age * 0.32 + b.seed);
    for (int k = 4; k >= 1; --k) {
        double t = k * 4.0;
        disc(r, x - ux * t, y - uy * t, 4.6 - k * 0.75, CRIMSON, 85 - k * 18);
    }
    glow(r, x, y, 18 + 3 * p, CRIMSON, (int)(110 + 40 * p));
    glow(r, x, y, 11, CRIMSON_HI, 90);
    disc(r, x, y, 7.4, Col{40, 8, 16}, 255);
    disc(r, x, y, 6.2, CRIMSON, 255);
    disc(r, x - 0.8, y - 0.8, 4.0, mixCol(CRIMSON, AMBER_HI, 0.45), 255);
    disc(r, x - 1.4, y - 1.4, 2.0, WHITE, 245);
    ellArc(r, x, y, 6.6, 6.6, 0.3, 1.9, CRIMSON_HI, 220, 1.6, 14);
    star(r, x - 2.2, y - 2.2, 4.6 + 2.0 * p, WHITE, 210);
    for (int k = 0; k < 2; ++k) {
        double a = b.age * 0.18 + k * ch3::PI + b.seed;
        star(r, x + std::cos(a) * 9.0, y + std::sin(a) * 9.0, 2.8, CRIMSON_HI, 190);
    }
}

static inline void drawBullets(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    if (s.v->pBullets) {
        for (size_t i = 0; i < s.v->pBullets->size(); ++i) {
            const ch3::Ch3Bullet& b = (*s.v->pBullets)[i];
            if (b.active) drawBulletOne(r, b, anim, false, false, false, false);
        }
    }
    if (s.v->eBullets) {
        for (size_t i = 0; i < s.v->eBullets->size(); ++i) {
            const ch3::Ch3Bullet& b = (*s.v->eBullets)[i];
            if (!b.active) continue;
            drawBulletOne(r, b, anim, true, b.kind == ch3::BK_BOSS_BOLT, b.kind == ch3::BK_BOSS_SHARD, b.kind == ch3::BK_DART);
        }
    }
}

// ============================================================================
//  14. OVERHEAD: chains, chandeliers, ambient motes
// ============================================================================
// ============================================================================
//  14. OVERHEAD LAYER — chains, crystal chandeliers, suspended reliquaries,
//      volumetric shafts, drifting dust. Drawn above actors, mostly additive.
// ============================================================================
// Ceiling chandelier: ceiling rose -> dark iron chain/rod -> wrought pewter wheel
// with 6 cold crystal lamps + hanging crystal drops + centre crystal. Cold
// crystal/silver fixture, low glow, no warm gold: reads as architecture hanging
// from the ceiling, never as a pickup or a candle sconce.
static inline void drawChandelierCool(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    int idx = (int)(&p - &s.rd().props[0]);
    int v = ((p.variant % 4) + 4) % 4;
    const int rid = s.roomId;
    // 1P's fixture sits on the player's south approach path; the pedestal/shard is the focal.
    if (rid == ch3::R_1P) return;
    // Room-specific suspension height / scale / alpha: keep chandeliers subordinate to
    // interactables, plates and enemies; fainter in the dark rooms (1L/1M/1O).
    double shift = 24.0, ksc = 0.82, ka = 0.78;
    switch (rid) {
        case ch3::R_1A: shift = 30.0; ksc = 0.80; ka = 0.74; break;
        case ch3::R_1B: shift = 16.0; ksc = 0.76; ka = 0.74; break;
        case ch3::R_1D: shift = 84.0; ksc = 0.70; ka = 0.62; break;
        case ch3::R_1G: shift = 26.0; ksc = 0.80; ka = 0.76; break;
        case ch3::R_1H: shift = 20.0; ksc = 0.78; ka = 0.72; break;
        case ch3::R_1J: shift = 28.0; ksc = 0.78; ka = 0.72; break;
        case ch3::R_1L: case ch3::R_1O: shift = 22.0; ksc = 0.62; ka = 0.46; break;
        case ch3::R_1M: shift = 26.0; ksc = 0.56; ka = 0.34; break;
        case ch3::R_2A: shift = 30.0; ksc = 0.78; ka = 0.74; break;
        case ch3::R_2E: shift = 34.0; ksc = 0.70; ka = 0.62; break;
        default: break;
    }
    double R0 = (23.0 + v * 2.2) * ksc;
    double sway = std::sin(anim * 0.022 + idx * 1.3) * 2.6;
    double x = p.x + sway, y = (p.y - shift) + std::sin(anim * 0.03 + idx * 0.9) * 1.4;
    double flick = 0.5 + 0.5 * std::sin(anim * 0.17 + idx * 1.7);

    // ---- ceiling rose + chain/rod (clear, high-contrast connection to the ceiling) ----
    {
        double topY = 57.0, botY = y - R0 - 2;
        // ceiling mount plate (cold pewter, small ice crystal at the hub)
        ellipseC(r, p.x, topY + 2, 17, 6.0, Col{28, 36, 48}, 255);
        ellRingC(r, p.x, topY + 2, 17, 6.0, FRAME_LO, 255, 2.2, 22);
        ellRingC(r, p.x, topY + 1, 12, 4.0, FRAME, 215, 1.6, 18);
        ellipseC(r, p.x, topY + 2, 5.6, 2.2, CYAN_HI, 200);
        fillR(r, (int)p.x - 2, (int)topY + 2, 4, 8, Col{62, 70, 84}, 255);
        fillR(r, (int)p.x - 2, (int)topY + 2, 1, 8, SILVER_HI, 190);
        // rod: dark iron core + silver highlight + chain links (swaying)
        double prevX = p.x, prevY = topY + 8;
        const int LINKS = 9;
        for (int k = 1; k <= LINKS; ++k) {
            double t = (double)k / LINKS;
            double nx = p.x + sway * t * t;
            double ny = (topY + 8) + (botY - (topY + 8)) * t;
            thickC(r, prevX, prevY, nx, ny, 3.2, Col{26, 30, 40}, 255);
            thickC(r, prevX - 0.7, prevY, nx - 0.7, ny, 1.2, Col{116, 130, 150}, 220);
            thickC(r, prevX + 1.0, prevY, nx + 1.0, ny, 1.0, Col{8, 10, 16}, 220);
            if (k % 2 == 0) {
                ellipseC(r, nx, ny, 3.2, 4.4, Col{52, 58, 72}, 255);
                ellipseC(r, nx, ny, 2.4, 3.6, Col{4, 6, 10}, 255);
                ellRingC(r, nx, ny, 3.2, 4.4, SILVER, 230, 1.2, 12);
            }
            prevX = nx; prevY = ny;
        }
        // hook
        ellRingC(r, x, y - R0 - 2, 5.0, 5.0, FRAME, 235, 2.2, 16);
        diamond(r, x, y - R0 - 2, 3.0, 3.4, FRAME_HI, 235);
    }

    // ---- low cool bloom (subordinate to interactables & enemies) ----
    glow(r, x, y - 2, R0 * 2.0, Col{160, 200, 224}, (int)((14 + 5 * flick) * ka));
    glow(r, x, y - 2, R0 * 1.1, CYAN_HI, (int)((11 + 4 * flick) * ka));

    // ---- wrought pewter wheel (dark rim + steel top edge + sparse studs) ----
    ringC(r, x, y, R0 + 2.6, Col{14, 16, 24}, 210, 40);
    ringC(r, x, y, R0 + 1.4, Col{58, 68, 84}, 255, 40);
    ringC(r, x, y, R0 + 0.2, FRAME, 240, 40);
    ringC(r, x, y, R0 - 1.4, Col{26, 32, 44}, 230, 40);
    for (int k = 0; k < 6; ++k) {
        double a = k * (2.0 * ch3::PI / 6.0) + 0.26 + ch3::PI / 6.0;
        double sx = x + std::cos(a) * R0, sy = y + std::sin(a) * R0;
        fillR(r, (int)sx - 1, (int)sy - 1, 2, 2, FRAME_HI, 200);
    }
    // arms: dark iron spokes with highlight
    for (int k = 0; k < 6; ++k) {
        double a = k * (2.0 * ch3::PI / 6.0) + 0.26;
        double ax = x + std::cos(a) * (R0 - 2), ay = y + std::sin(a) * (R0 - 2);
        thickC(r, x, y, ax, ay, 3.0, Col{30, 32, 42}, 255);
        thickC(r, x - 0.6, y - 0.6, ax - 0.6, ay - 0.6, 1.0, Col{110, 122, 140}, 210);
        thickC(r, x + 1.0, y + 0.8, ax + 1.0, ay + 0.8, 1.0, Col{8, 10, 16}, 220);
    }
    // centre hub: iron boss + pewter cap + small ice crystal
    ringC(r, x, y, 9.0, Col{22, 22, 30}, 255, 22);
    ringC(r, x, y, 7.4, FRAME_LO, 255, 20);
    ringC(r, x, y, 5.8, FRAME, 235, 18);
    diamond(r, x, y, 4.0, 4.8, FRAME_HI, 245);
    diamond(r, x, y, 2.2, 2.8, CYAN_HI, 255);
    diamond(r, x, y, 0.9, 1.2, WHITE, 250);
    // centre crystal drop under the hub
    thickC(r, x, y + 6, x + sway * 0.25, y + 14, 1.4, SILVER, 235);
    diamond(r, x + sway * 0.25, y + 19, 4.2, 6.4, CYAN_HI, 245);
    diamond(r, x + sway * 0.25, y + 18, 1.8, 3.0, WHITE, 240);
    glow(r, x + sway * 0.25, y + 19, 10, CYAN_HI, (int)((42 + 14 * flick) * ka));

    // ---- 6 cold crystal lamps on the wheel (pale ice, no flame) + 3 hanging drops ----
    for (int k = 0; k < 6; ++k) {
        double a = k * (2.0 * ch3::PI / 6.0) + 0.26;
        double ax = x + std::cos(a) * R0, ay = y + std::sin(a) * R0;
        double fl = 0.5 + 0.5 * std::sin(anim * 0.23 + k * 1.9 + idx * 0.7);
        // pewter cup (saucer) — keep above the ring
        ellipseC(r, ax, ay - 3.0, 6.0, 2.6, Col{26, 32, 44}, 255);
        ellRingC(r, ax, ay - 3.0, 6.0, 2.6, FRAME, 230, 1.4, 14);
        ellRingC(r, ax, ay - 3.4, 4.2, 1.6, FRAME_LO, 190, 1.0, 12);
        // faceted ice lamp (cold crystal, no wax/flame)
        triC(r, ax - 3.0, ay - 4.0, ax + 3.0, ay - 4.0, ax, ay - 13.0 - 1.6 * fl, CYAN_HI, 235);
        triC(r, ax - 1.6, ay - 4.0, ax + 1.6, ay - 4.0, ax, ay - 9.4 - 1.0 * fl, WHITE, 230);
        lineC(r, ax, ay - 13.0 - 1.6 * fl, ax, ay - 4.0, SILVER_HI, 190);
        // soft, low, cool local glow
        glow(r, ax, ay - 9, 8 + 2 * fl, CYAN_HI, (int)((28 + 12 * fl) * ka));
        // 3 crystal drops hanging between lamps (every other arm)
        if ((k & 1) == 0) {
            double da = a + ch3::PI / 6.0;
            double dx = x + std::cos(da) * R0, dy = y + std::sin(da) * R0;
            thickC(r, dx, dy, dx + sway * 0.25, dy + 7, 1.2, SILVER, 220);
            diamond(r, dx + sway * 0.25, dy + 11, 2.6, 3.8, CYAN_HI, 215);
            fillR(r, (int)(dx + sway * 0.25) - 1, (int)(dy + 9), 2, 2, WHITE, 210);
            double tw = 0.5 + 0.5 * std::sin(anim * 0.07 + k * 1.7 + idx);
            if (ka > 0.6 && tw > 0.82) star(r, dx + sway * 0.25, dy + 11, 3.2, CYAN_HI, (int)(64 + 64 * (tw - 0.82) / 0.18));
        }
    }
}

static inline void drawOverhead(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    // ---------- volumetric shafts: cold ice/cyan only, low alpha (no warm beams) ----------
    switch (s.roomId) {
        case ch3::R_1A:
            addShaft(r, 400, 96, 76, 400, 52, 40, CYAN, 16, 1.5);
            break;
        case ch3::R_1D:
            addShaft(r, 400, 96, 92, 400, 52, 44, CYAN_HI, 17, 1.4);
            break;
        case ch3::R_1E:
            addShaft(r, 400, 430, 250, 400, 66, 54, VIOLET_HI, 12, 1.25);
            addShaft(r, 400, 430, 140, 400, 66, 30, CYAN_HI, 11, 1.25);
            break;
        case ch3::R_1F:
            addShaft(r, 400, 220, 78, 400, 60, 26, CYAN, 17, 1.4);
            break;
        case ch3::R_1G:
            addShaft(r, 560, 220, 120, 560, 58, 46, CYAN, 12, 1.5);
            break;
        case ch3::R_1H:
            addShaft(r, 400, 240, 120, 400, 64, 42, CYAN_HI, 15, 1.4);
            break;
        case ch3::R_1J:
            addShaft(r, 336, 340, 110, 336, 70, 38, VIOLET_HI, 16, 1.4);
            addShaft(r, 336, 340, 70, 336, 70, 24, CRIMSON_HI, 12, 1.4);
            break;
        case ch3::R_1K:
            addShaft(r, 400, 300, 170, 400, 58, 40, CYAN_HI, 12, 1.35);
            break;
        case ch3::R_1L:
            addShaft(r, 400, 250, 100, 400, 56, 34, CYAN, 11, 1.4);
            break;
        case ch3::R_1N:
            addShaft(r, 400, 320, 110, 400, 58, 28, CYAN_HI, 12, 1.35);
            break;
        case ch3::R_1O:
            for (size_t i = 0; i < s.rd().braziers.size(); ++i) {
                if (!s.pot((int)i)) continue;
                double bx = s.rd().braziers[i].x, by = s.rd().braziers[i].y;
                double fl = 0.5 + 0.5 * std::sin(anim * 0.19 + i * 1.7);
                addShaft(r, bx, by - 4, 44, bx, by - 120, 12, AMBER, (int)(14 + 6 * fl), 1.5);
            }
            break;
        case ch3::R_1P:
            addShaft(r, 400, 270, 78, 400, 56, 26, CYAN_HI, 16, 1.4);
            break;
        case ch3::R_2A:
            addShaft(r, 400, 190, 110, 400, 58, 40, CYAN, 12, 1.5);
            break;
        case ch3::R_2B:
            break;   // no on-axis shaft: the 4 glyph plates must stay neutral/identical
        case ch3::R_2D:
            addShaft(r, 400, 260, 110, 400, 58, 36, CRIMSON_HI, 15, 1.4);
            addShaft(r, 400, 260, 150, 400, 58, 56, VIOLET_HI, 10, 1.4);
            break;
        case ch3::R_2E:
            addShaft(r, 400, 300, 160, 400, 58, 58, CYAN_HI, 12, 1.4);
            break;
        default: break;
    }
    // ---------- chains, chandeliers, suspended displays ----------
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        if (p.type == ch3::PROP_CHAIN) {
            double sway = std::sin(anim * 0.026 + p.x * 0.02) * 6.0;
            double topX = p.x - sway * 0.4, botX = p.x + sway;
            double topY = 58.0, botY = p.y + 34.0;
            for (double t = 0; t <= 1.0001; t += 0.055) {
                double xx = topX + (botX - topX) * t;
                double yy = topY + (botY - topY) * t;
                int k = (int)(t * 18);
                if (k & 1) ellipseC(r, xx, yy, 2.8, 3.8, Col{116, 132, 150}, 235);
                else ellipseC(r, xx, yy, 3.4, 2.6, Col{160, 176, 192}, 235);
                if ((k & 3) == 0) fillR(r, (int)xx - 1, (int)yy - 1, 2, 2, SILVER_HI, 200);
            }
            double tw = 0.5 + 0.5 * std::sin(anim * 0.05 + i * 1.7);
            // cold glass lantern (no warm censer ember on decorative chains)
            ellRingC(r, botX, botY + 7, 7.0, 8.0, FRAME_LO, 235, 2.6, 18);
            ellRingC(r, botX, botY + 7, 6.0, 7.0, FRAME, 210, 1.6, 16);
            ellipseC(r, botX, botY + 15, 6.4, 5.0, Col{28, 36, 48}, 250);
            ellRingC(r, botX, botY + 15, 6.4, 5.0, FRAME, 205, 1.6, 14);
            glow(r, botX, botY + 13, 10 + 3 * tw, CYAN, (int)(24 + 16 * tw));
            diamond(r, botX, botY + 13, 2.8, 3.6, CYAN_HI, (int)(170 + 40 * tw));
            ellipseC(r, p.x + sway * 0.4, p.y + 44, 9, 3.2, SHADOW_C, 70);
        } else if (p.type == ch3::PROP_CHANDELIER) {
            drawChandelierCool(s, p);
        } else if (p.type == ch3::PROP_DISPLAY) {
            drawSuspendedDisplay(s, p);
        }
    }
    // ---------- drifting dust motes caught in the light (8, cold, quiet) ----------
    for (int k = 0; k < 8; ++k) {
        double hx = phash01((unsigned)(k * 53 + 7)), hy = phash01((unsigned)(k * 97 + 11));
        double x = 76 + hx * 648 + std::sin(anim * 0.011 + k * 1.7) * 16;
        double y = 96 + hy * 380 + std::cos(anim * 0.014 + k * 2.3) * 10 - std::fmod(anim * 0.14 + k * 11.0, 26.0);
        double tw = 0.5 + 0.5 * std::sin(anim * 0.035 + k * 1.37);
        Col c = (k % 2 == 0) ? SILVER_HI : CYAN_HI;
        int a = (int)((s.darkLevel > 0 ? 18 : 24) + 38 * tw);
        fillR(r, (int)x, (int)y, 2, 2, c, a);
        if (k == 0 && tw > 0.66) star(r, x, y, 3.2 + 1.6 * tw, c, (int)(40 + 64 * tw));
    }
}

// ============================================================================
//  15. DARK ROOM PASS — darkness overlay + additive light pools
// ============================================================================
static inline void drawDarkPass(const Scene& s) {
    if (s.darkLevel <= 0) return;
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const ch3::Ch3View& v = *s.v;
    int dl = ch3::clampi(s.darkLevel, 0, 100);
    // darkness overlay over the world (HUD drawn later, unaffected)
    fillR(r, 0, 56, 800, 544, Col{2, 4, 11}, (int)(dl * 1.46));
    fillR(r, 0, 56, 800, 544, Col{14, 9, 34}, (int)(dl * 0.32));
    // world-edge darkening
    for (int i = 0; i < 40; ++i) {
        int a = (int)((1.0 - i / 40.0) * 90);
        fillR(r, 0, 56 + i, 800, 1, INK, a);
        fillR(r, 0, 600 - 1 - i, 800, 1, INK, a);
        fillR(r, i, 56, 1, 544, INK, a);
        fillR(r, 799 - i, 56, 1, 544, INK, a);
    }
    double breath = 0.5 + 0.5 * std::sin(anim * 0.07);
    // player lamp: cool white-cyan core, warm rim
    double px = v.px, py = v.py;
    glow(r, px, py, 138 + 10 * breath, Col{214, 240, 255}, 84, 0.72);
    glow(r, px, py, 92 + 6 * breath, CYAN, 52, 0.82);
    glow(r, px, py, 48, WHITE, 38, 0.82);
    // lit braziers: big warm pools
    for (size_t i = 0; i < s.rd().braziers.size(); ++i) {
        if (!s.pot((int)i)) continue;
        double bx = s.rd().braziers[i].x, by = s.rd().braziers[i].y;
        double fl = 0.5 + 0.5 * std::sin(anim * 0.19 + i * 1.7);
        glow(r, bx, by, 138 + 10 * fl, GOLD, 100, 0.76);
        glow(r, bx, by, 88 + 6 * fl, GOLD_HI, 60, 0.82);
        glow(r, bx, by, 44, Col{255, 232, 190}, 46, 0.85);
    }
    // chandeliers (cold fixtures: only a faint cool spill reaches the dark)
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        if (p.type == ch3::PROP_CHANDELIER) glow(r, p.x, p.y, 78, CYAN, 11, 0.8);
    }
    // glowing interactive things
    for (size_t i = 0; i < s.rd().plates.size(); ++i) {
        const ch3::Ch3PlateDef& p = s.rd().plates[i];
        if (p.style == ch3::PL_UNDER_POT && p.potIndex >= 0 && !s.pot(p.potIndex)) continue;
        bool pressed = s.plate((int)i) || (p.lockId > 0 && s.lockOn(p.lockId));
        if (p.style == ch3::PL_FLOOR) {
            double bp = 0.5 + 0.5 * std::sin(anim * 0.11 + i * 1.3);
            glow(r, p.x, p.y, 106 + 10 * bp, CYAN, 96 + 16 * bp, 0.85);
            glow(r, p.x, p.y, 54, CYAN_HI, 76, 0.85);
            quad(r, p.x - 12, p.y - 48, p.x + 12, p.y - 48, p.x + 20, p.y, p.x - 20, p.y, CYAN, 34);
            star(r, p.x, p.y, 11.0 + 3.0 * bp, CYAN_HI, 200);
        } else if (pressed || (s.roomId == ch3::R_1N && p.correct && s.rs->cleared)) glow(r, p.x, p.y, 54, GOLD, 60, 0.8);
    }
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        if (p.type == ch3::PROP_TELEPATHY) glow(r, p.x, p.y, 64 + 8 * breath, CYAN, 70, 0.8);
    }
    // open doors shed light inward
    for (size_t i = 0; i < s.rd().doors.size(); ++i) {
        const ch3::Ch3DoorDef& d = s.rd().doors[i];
        if (ch3::doorArtState(s.roomId, d, *s.rs, (unsigned)s.openLocks) != 0) continue;
        double dx = d.pos, dy = 0;
        if (d.side == ch3::SIDE_N) { dx = d.pos; dy = 100; }
        else if (d.side == ch3::SIDE_S) { dx = d.pos; dy = 524; }
        else if (d.side == ch3::SIDE_W) { dx = 76; dy = d.pos; }
        else { dx = 724; dy = d.pos; }
        glow(r, dx, dy, 86, CYAN, 70, 0.75);
    }
    // chest glow
    if (s.rd().chest.present && v.nearChest > 0 && v.nearChest != 3) {
        glow(r, s.rd().chest.x, s.rd().chest.y, 70, GOLD, 66, 0.8);
    }
    // room-specific accents: mirror sheen (1L) / cool glass flasks on the shelf (1M)
    if (s.roomId == ch3::R_1L) {
        glow(r, 150, 300, 78, CYAN, 26, 0.9);
        glow(r, 650, 300, 78, CYAN, 24, 0.9);
        glow(r, 400, 215, 72, CYAN, 22, 0.9);
    } else if (s.roomId == ch3::R_1M) {
        for (int k = 0; k < 5; ++k) {
            double fx = 320 + k * 40;
            double fl = 0.5 + 0.5 * std::sin(anim * 0.17 + k * 1.4);
            glow(r, fx, 170, 30, CYAN, (int)(20 + 12 * fl), 0.9);
        }
        glow(r, 170, 300, 56, CYAN, 14, 0.9);
        glow(r, 630, 300, 56, CYAN, 14, 0.9);
    }
    // unlit braziers: faint amber ember rim so the interactive ritual focus can be found
    for (size_t i = 0; i < s.rd().braziers.size(); ++i) {
        if (s.pot((int)i)) continue;
        double bx = s.rd().braziers[i].x, by = s.rd().braziers[i].y;
        glow(r, bx, by, 48, ROSE_LO, 30, 0.8);
        glow(r, bx, by, 26, GOLD, 26, 0.8);
        diamond(r, bx, by - 2, 3.0, 3.4, GOLD_HI, (int)(110 + 70 * breath));
    }
    // enemy rim lights: key-bearer golden beacon + awake sentinel eyes
    if (v.enemies) {
        for (size_t i = 0; i < v.enemies->size(); ++i) {
            const ch3::Ch3Enemy& e = (*v.enemies)[i];
            if (!e.active || e.spawnDelay > 0) continue;
            if (e.keyBearer) {
                glow(r, e.x, e.y, 88 + 6 * breath, GOLD, 66, 0.85);
                glow(r, e.x, e.y, 48, GOLD_HI, 48, 0.85);
                star(r, e.x, e.y - 36 + 2.4 * std::sin(anim * 0.08 + e.id), 9.0 + 3.0 * breath, GOLD_HI, (int)(150 + 70 * breath));
            } else if (e.type == ch3::EN_EYEGORE || e.type == ch3::EN_RED_EYEGORE) {
                if (e.awake || e.state == 1)
                    glow(r, e.x, e.y - 11, 24 + 4 * breath, (e.type == ch3::EN_RED_EYEGORE) ? CRIMSON : CYAN, 36, 0.9);
            }
        }
    }
    // player-side dust in the lamp (4)
    for (int k = 0; k < 4; ++k) {
        double a = anim * 0.02 + k * 1.571;
        double rr = 30 + 40 * phash01((unsigned)(k * 17 + 5));
        double mx = px + std::cos(a) * rr, my = py - 10 + std::sin(a * 1.3) * rr * 0.55;
        double tw = 0.5 + 0.5 * std::sin(anim * 0.09 + k * 1.9);
        fillR(r, (int)mx, (int)my, 2, 2, (k & 1) ? CYAN_HI : WHITE, (int)(32 + 64 * tw));
    }
}

// ============================================================================
//  16. SCREEN OVERLAYS
// ============================================================================
static inline void drawOverlays1A1B(const Scene& s);

static inline void drawOverlays(const Scene& s) {
    SDL_Renderer* r = s.r;
    const ch3::Ch3View& v = *s.v;
    // subtle vignette around the world (the Renderer adds CRT on top)
    for (int i = 0; i < 30; ++i) {
        int a = (int)((1.0 - i / 30.0) * 56);
        fillR(r, 0, 56 + i, 800, 1, INK, a);
        fillR(r, 0, 600 - 1 - i, 800, 1, INK, a);
    }
    for (int i = 0; i < 26; ++i) {
        int a = (int)((1.0 - i / 26.0) * 42);
        fillR(r, i, 56, 1, 544, INK, a);
        fillR(r, 799 - i, 56, 1, 544, INK, a);
    }
    // ambush flash: crimson/violet edge pulse
    if (v.ambushFlash > 0) {
        double k = ch3::clamp01((double)v.ambushFlash / 35.0);
        int a = (int)(160 * k);
        for (int i = 0; i < 44; ++i) {
            int aa = (int)((1.0 - i / 44.0) * a);
            fillR(r, 0, 56 + i, 800, 1, CRIMSON_LO, aa);
            fillR(r, 0, 600 - 1 - i, 800, 1, CRIMSON_LO, aa);
            fillR(r, i, 56, 1, 544, CRIMSON_LO, aa);
            fillR(r, 799 - i, 56, 1, 544, CRIMSON_LO, aa);
        }
        fillR(r, 0, 56, 800, 544, CRIMSON, (int)(24 * k));
    }
    // key / item pickup edge glows (warm amber = collectible, paired with cool cyan)
    if (v.itemFlash > 0) {
        double k = ch3::clamp01((double)v.itemFlash / 70.0);
        int a = (int)(96 * k);
        for (int i = 0; i < 36; ++i) {
            int aa = (int)((1.0 - i / 36.0) * a);
            fillR(r, 0, 56 + i, 800, 1, AMBER, aa);
            fillR(r, 0, 600 - 1 - i, 800, 1, CYAN, aa);
            fillR(r, i, 56, 1, 544, FRAME_HI, aa);
            fillR(r, 799 - i, 56, 1, 544, CYAN_HI, aa);
        }
    } else if (v.keyFlash > 0) {
        double k = ch3::clamp01((double)v.keyFlash / 45.0);
        int a = (int)(72 * k);
        for (int i = 0; i < 26; ++i) {
            int aa = (int)((1.0 - i / 26.0) * a);
            fillR(r, 0, 56 + i, 800, 1, AMBER_HI, aa);
            fillR(r, 0, 600 - 1 - i, 800, 1, CYAN, aa);
        }
    }
    // dialogue open: gently dim the world
    if (v.dialogueBlocked) fillR(r, 0, 56, 800, 508, INK, 78);
    // death fade: crimson/black wash
    if (v.deadFade > 0) {
        int a = ch3::clampi(v.deadFade, 0, 255);
        fillR(r, 0, 0, 800, 600, Col{46, 6, 14}, (int)(a * 0.68));
        fillR(r, 0, 0, 800, 600, INK, (int)(a * 0.30));
        for (int i = 0; i < 70; ++i) {
            int aa = (int)((1.0 - i / 70.0) * a * 0.8);
            fillR(r, 0, 0 + i, 800, 1, INK, aa);
            fillR(r, 0, 600 - 1 - i, 800, 1, INK, aa);
            fillR(r, i, 0, 1, 600, INK, aa);
            fillR(r, 799 - i, 0, 1, 600, INK, aa);
        }
    }
    // 1A/1B dedicated overlay accents (1A mirror-sequence letterbox)
    if (s.roomId == ch3::R_1A || s.roomId == ch3::R_1B) drawOverlays1A1B(s);
    // room fade-in (roomFade frames remaining, 18 = opaque)
    if (v.roomFade > 0) {
        int a = ch3::clampi((int)((double)v.roomFade * 255.0 / 18.0), 0, 255);
        fillR(r, 0, 0, 800, 600, INK, a);
    }
    if (v.fadeAlpha > 0) fillR(r, 0, 0, 800, 600, INK, ch3::clampi(v.fadeAlpha, 0, 255));
}

// ============================================================================
//  17. FLOOR MOSAICS (ornamental overlays driven by PROP_MOSAIC)
// ============================================================================
static inline void drawMosaic(const Scene& s, const ch3::Ch3PropDef& p) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    double cx = p.x, cy = p.y, w = p.w > 0 ? p.w : 120.0, h = p.h > 0 ? p.h : 70.0;
    int v = ((p.variant % 12) + 12) % 12;
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.06 + p.x * 0.01);
    switch (v) {
        case 0: { // 1A threshold mosaic band (cold; 1A routes through its own world art)
            ellRing(r, cx, cy, w * 0.44, h * 0.42, FRAME_LO, 100, 1.6, 44);
            ellRing(r, cx, cy, w * 0.36, h * 0.32, SILVER_LO, 78, 1.0, 36);
            for (int k = 0; k < 5; ++k) {
                double x = cx - w * 0.36 + k * w * 0.72 / 4.0;
                diamond(r, x, cy, 3.0, 3.8, (k & 1) ? FRAME_HI : CYAN, 105);
            }
            break;
        }
        case 1: { // 1C gear rosette (cold pewter gear; chest + orbs carry warm/danger)
            for (int k = 0; k < 8; ++k) {
                double a = k * ch3::PI / 4.0;
                lineC(r, cx + std::cos(a) * w * 0.3, cy + std::sin(a) * h * 0.3,
                      cx + std::cos(a) * w * 0.44, cy + std::sin(a) * h * 0.42, FRAME_LO, 95);
                diamond(r, cx + std::cos(a) * w * 0.44, cy + std::sin(a) * h * 0.42, 2.8, 3.4, FRAME, 115);
            }
            ellRing(r, cx, cy, w * 0.42, h * 0.4, FRAME_LO, 105, 1.8, 40);
            ellRing(r, cx, cy, w * 0.24, h * 0.24, SILVER_LO, 85, 1.2, 28);
            break;
        }
        case 2: { // 1D long filigree arcade (cold; 5 arches, no gold)
            ellRing(r, cx, cy, w * 0.5, h * 0.44, FRAME_LO, 88, 1.4, 56);
            int n = 5;
            for (int k = 0; k < n; ++k) {
                double x = cx - w * 0.42 + k * (w * 0.84 / (n - 1));
                ellArc(r, x, cy + 4, 14, 13, ch3::PI, 2.0 * ch3::PI, FRAME, 112, 1.8, 12);
                ellArc(r, x, cy + 4, 9, 8, ch3::PI, 2.0 * ch3::PI, CYAN, 82, 1.2, 10);
                diamond(r, x, cy + 6, 3.0, 3.4, FRAME_HI, 115);
                lineC(r, x - 13, cy + 10, x + 13, cy + 10, FRAME_LO, 100);
            }
            break;
        }
        case 3: { // 1G star chart: the big COLD celestial map (focal motif of the room)
            ellRing(r, cx, cy, w * 0.47, h * 0.45, FRAME_LO, 138, 2.0, 64);
            ellRing(r, cx, cy, w * 0.38, h * 0.34, SILVER_LO, 88, 1.2, 52);
            // celestial grid (2 layers)
            for (int k = 0; k < 2; ++k) {
                ellArc(r, cx, cy, w * (0.44 - k * 0.08), h * (0.4 - k * 0.09), 0.0, ch3::PI, CYAN_LO, 62, 1.0, 24);
                ellArc(r, cx, cy, w * (0.44 - k * 0.08), h * (0.4 - k * 0.09), ch3::PI, 2.0 * ch3::PI, CYAN_LO, 52, 1.0, 24);
            }
            // one slow cold orbit arc
            ellArc(r, cx, cy, w * 0.30, h * 0.24, anim * 0.003, anim * 0.003 + 2.2, CYAN, 92, 1.6, 24);
            // constellation (cold silver/cyan points + links; no gold)
            double PX[9] = {-0.36, -0.26, -0.13, -0.04, 0.08, 0.20, 0.31, 0.37, 0.24};
            double PY[9] = {-0.16, 0.14, 0.04, -0.24, -0.08, 0.18, 0.04, -0.24, -0.32};
            for (int k = 0; k < 8; ++k) {
                double x0 = cx + PX[k] * w, y0 = cy + PY[k] * h;
                double x1 = cx + PX[k + 1] * w, y1 = cy + PY[k + 1] * h;
                lineC(r, x0, y0, x1, y1, SILVER, 112);
                lineC(r, x0, y0, x1, y1, CYAN_HI, 48);
            }
            for (int k = 0; k < 9; ++k) {
                double x = cx + PX[k] * w, y = cy + PY[k] * h;
                double tw = 0.5 + 0.5 * std::sin(anim * 0.035 + k * 1.9);
                glow(r, x, y, 8 + 2.5 * tw, CYAN, (int)(26 + 28 * tw));
                diamond(r, x, y, 2.8 + tw * 1.0, 3.6 + tw * 1.2, (k % 3 == 0) ? CYAN_HI : SILVER_HI, 220);
                if (k % 3 == 0) star(r, x, y, 4.4 + 2.0 * tw, WHITE, (int)(90 + 80 * tw));
            }
            // sun & moon marks (cold ice sun + pale moon; no gold)
            disc(r, cx - w * 0.38, cy + h * 0.3, 4.6, SILVER_HI, 210);
            for (int k = 0; k < 4; ++k) {
                double a = k * ch3::PI * 0.5 + ch3::PI * 0.25;
                lineC(r, cx - w * 0.38 + std::cos(a) * 7.4, cy + h * 0.3 + std::sin(a) * 7.4,
                      cx - w * 0.38 + std::cos(a) * 10.4, cy + h * 0.3 + std::sin(a) * 10.4, SILVER, 170);
            }
            disc(r, cx + w * 0.38, cy + h * 0.28, 5.0, SILVER_HI, 190);
            disc(r, cx + w * 0.38 + 2.4, cy + h * 0.28 - 1.2, 4.6, Col{14, 28, 44}, 240);
            // (no extra star-dust field: the constellation is the content)
            break;
        }
        case 4: { // 1L dark mirror pool
            ellRing(r, cx, cy, w * 0.46, h * 0.42, FRAME_LO, 115, 2.0, 48);
            ellRing(r, cx, cy, w * 0.40, h * 0.36, SILVER_LO, 95, 1.2, 44);
            for (int k = 0; k < 4; ++k) {
                double a = k * ch3::PI * 0.5 + 0.2;
                diamond(r, cx + std::cos(a) * w * 0.42, cy + std::sin(a) * h * 0.38, 3.0, 3.8, (k & 1) ? CYAN : VIOLET_HI, 110);
            }
            break;
        }
        case 5: { // 1N vault band: amber ONLY when the vault is ready (cleared && !dropped)
            bool ready = s.rs->cleared && !s.rs->chestDropped;
            ellRing(r, cx, cy, w * 0.46, h * 0.44, ready ? GOLD : FRAME_LO, ready ? 140 : 105, 2.0, 52);
            int n = 4;
            for (int k = 0; k < n; ++k) {
                double x = cx - w * 0.38 + k * (w * 0.76 / (n - 1));
                ellRing(r, x, cy, 12, 12, ready ? GOLD : FRAME, ready ? 160 : 108, 1.6, 18);
                keyhole(r, x, cy - 1, 6.0, ready ? GOLD_HI : FRAME_HI, ready ? 190 : 108);
                if (k < n - 1) diamond(r, x + (w * 0.76 / (n - 1)) * 0.5, cy, 3.0, 3.6, CYAN, 100);
            }
            if (ready) glow(r, cx, cy, w * 0.42, GOLD, 24, h / std::max(1.0, w));
            break;
        }
        case 6: { // 1P treasury sunburst overlay (cold; the shard pickup is the warm focus)
            for (int k = 0; k < 8; ++k) {
                double a = k * ch3::PI / 4.0 + 0.1;
                double r0 = w * 0.24, r1 = (k & 1) ? w * 0.44 : w * 0.50;
                thickC(r, cx + std::cos(a) * r0, cy + std::sin(a) * r0 * 0.68, cx + std::cos(a) * r1, cy + std::sin(a) * r1 * 0.68,
                       1.6, (k & 1) ? SILVER : CYAN, 84);
            }
            ellRing(r, cx, cy, w * 0.5, h * 0.5, FRAME_LO, 105, 1.8, 48);
            ellRing(r, cx, cy, w * 0.44, h * 0.44, SILVER_LO, 78, 1.0, 42);
            for (int k = 0; k < 8; ++k) {
                double a = k * ch3::PI / 4.0 + 0.1;
                diamond(r, cx + std::cos(a) * w * 0.47, cy + std::sin(a) * h * 0.47, 2.8, 3.4, (k & 1) ? FRAME_HI : CYAN_HI, (int)(95 + 55 * pulse));
            }
            break;
        }
        case 7: { // 2B sentinel mosaic: watch arcs + small diamonds only (plates are the only sockets)
            for (int k = 0; k < 4; ++k) {
                double a = ch3::PI * 0.25 + k * ch3::PI * 0.5;
                double x = cx + std::cos(a) * w * 0.40, y = cy + std::sin(a) * h * 0.40;
                ellRing(r, x, y, 22, 14, FRAME_LO, 68, 1.2, 22);
                diamond(r, x, y, 3.6, 4.2, FRAME_LO, 92);
                diamond(r, x, y, 1.6, 2.0, SILVER_LO, 86);
            }
            ellArc(r, cx, cy, w * 0.46, h * 0.44, anim * 0.006, anim * 0.006 + 0.9, CYAN, 94, 1.8, 22);
            ellArc(r, cx, cy, w * 0.46, h * 0.44, anim * 0.006 + ch3::PI, anim * 0.006 + ch3::PI + 0.9, CYAN, 94, 1.8, 22);
            break;
        }
        case 8: { // 2C rosette (cold, neutral for the four glyph candidates)
            ellRing(r, cx, cy, w * 0.46, h * 0.44, FRAME_LO, 118, 1.8, 40);
            ellRing(r, cx, cy, w * 0.38, h * 0.36, SILVER_LO, 86, 1.0, 34);
            for (int k = 0; k < 8; ++k) {
                double a = k * ch3::PI * 0.25 + anim * 0.004;
                lineC(r, cx + std::cos(a) * w * 0.2, cy + std::sin(a) * h * 0.2, cx + std::cos(a) * w * 0.43, cy + std::sin(a) * h * 0.42, FRAME_LO, 90);
                diamond(r, cx + std::cos(a) * w * 0.42, cy + std::sin(a) * h * 0.4, 3.6, 4.2, (k & 1) ? FRAME_HI : CYAN_HI, 128);
            }
            break;
        }
        case 9: { // 2D crimson watch eye (controlled crimson danger; no gold)
            ellRing(r, cx, cy, w * 0.46, h * 0.44, CRIMSON_LO, 158, 2.4, 44);
            ellRing(r, cx, cy, w * 0.40, h * 0.38, CRIMSON, 122, 1.2, 40);
            eyeGlyph(r, cx, cy, w * 0.22, h * 0.26, CRIMSON_HI, CRIMSON, 170);
            for (int k = 0; k < 6; ++k) {
                double a = k * ch3::PI / 3.0;
                crackLine(r, cx + std::cos(a) * w * 0.28, cy + std::sin(a) * h * 0.28, a, 22, k + 31, CRIMSON_HI, 86, 1.0, 3);
            }
            for (int k = 0; k < 4; ++k) {
                double a = k * ch3::PI * 0.5 + 0.3 + anim * 0.01;
                diamond(r, cx + std::cos(a) * w * 0.42, cy + std::sin(a) * h * 0.4, 3.0, 3.6, CRIMSON_HI, 138);
            }
            break;
        }
        case 10: { // 2E last mirror gate (violet/pewter mirror language)
            for (int k = 0; k < 4; ++k) {
                double x = cx - w * 0.36 + k * w * 0.24;
                ellArc(r, x, cy, 12, 12, ch3::PI, 2.0 * ch3::PI, VIOLET, 132, 1.8, 12);
                diamond(r, x, cy + 2, 3.0, 3.6, VIOLET_HI, 136);
            }
            ellRing(r, cx, cy, w * 0.48, h * 0.42, FRAME_LO, 105, 1.6, 40);
            break;
        }
        case 11: { // 2F grand mirror bed (violet/pewter; Boss + cutscene live in ch3_cinema.h)
            ellRing(r, cx, cy, w * 0.46, h * 0.44, VIOLET_LO, 118, 2.0, 52);
            ellRing(r, cx, cy, w * 0.40, h * 0.38, FRAME_LO, 94, 1.2, 44);
            for (int k = 0; k < 8; ++k) {
                double a = k * ch3::PI * 0.25 + ch3::PI * 0.125;
                thickC(r, cx + std::cos(a) * w * 0.16, cy + std::sin(a) * h * 0.16, cx + std::cos(a) * w * 0.42, cy + std::sin(a) * h * 0.4, 2.0, (k & 1) ? VIOLET_HI : FRAME, 98);
                diamond(r, cx + std::cos(a) * w * 0.44, cy + std::sin(a) * h * 0.42, 3.6, 4.4, (k & 1) ? VIOLET_HI : CYAN_HI, 122);
            }
            break;
        }
        default: break;
    }
}

// ============================================================================
//  18. INTRO — wreck, floating glass shards, Bryssa waking, title card
// ============================================================================
// Title card: calm cold smoked-glass plaque w/ thin pewter frame, ice prism
// crest and embossed ice-white title. One restrained warm accent (CHAPTER 3)
// marks the focal beat; no rose-gold bevel, no chromatic fringe, no ray burst.
static inline void drawTitleCard(SDL_Renderer* r, const Font& font, int t, int anim) {
    double ta = ch3::clamp01((t - 18) / 52.0) * ch3::clamp01((254.0 - t) / 46.0);
    if (ta <= 0.01) return;
    int A = (int)(255 * ta);
    double g = 0.5 + 0.5 * std::sin(anim * 0.03);
    double openK = ch3::easeOutCubic(ch3::clamp01((t - 18) / 46.0));
    const int px = 132, py = 92, pw = 536, ph = 162;

    // ---- soft cold volumetric beams behind the plaque ----
    addShaft(r, 400, 262, 330, 400, 40, 90, CYAN, (int)(16 * ta), 1.3);
    glow(r, 400, 172, 360, CYAN, (int)(22 * ta), 0.5);
    glow(r, 400, 172, 240, Col{90, 130, 170}, (int)(16 * ta), 0.5);

    // ---- feathered dark wings so the stage stays visible but the card reads ----
    for (int i = 0; i < 12; ++i) {
        int wIn = (int)((1.0 - openK) * 150.0);
        int x0 = px - 46 - i * 5 + wIn, x1 = px + pw + 46 + i * 5 - wIn;
        if (x1 <= x0) continue;
        int aa = (int)(ta * (0.42 - i * 0.032));
        fillR(r, x0, py + 10 + i, x1 - x0, 1, Col{4, 7, 13}, aa);
        fillR(r, x0, py + ph - 11 - i, x1 - x0, 1, Col{4, 7, 13}, aa);
    }
    // ---- 3D smoked-glass plaque (thin cold pewter bevel, hairline sheen) ----
    glassBevel(r, px, py, pw, ph, (int)(A * 0.97), FRAME, 16);
    // inner recessed title plate
    {
        int ix = px + 16, iy = py + 14, iw = pw - 32, ih = ph - 28;
        for (int yy = 0; yy < ih; ++yy) {
            double tt = (double)yy / (double)std::max(1, ih - 1);
            fillR(r, ix, iy + yy, iw, 1, mixCol(Col{13, 20, 32}, Col{4, 7, 13}, tt), (int)(A * 0.78));
        }
        fillR(r, ix, iy, iw, 1, SHADOW_C, (int)(A * 0.85));
        fillR(r, ix, iy, 1, ih, SHADOW_C, (int)(A * 0.7));
        fillR(r, ix, iy + ih - 1, iw, 1, FRAME_LO, (int)(A * 0.7));
        fillR(r, ix + iw - 1, iy, 1, ih, FRAME_LO, (int)(A * 0.62));
        fillR(r, ix + 1, iy + 1, iw - 2, 1, KEYLIGHT, (int)(A * 0.14));
        for (int yy = 4; yy < ih - 2; yy += 6) fillR(r, ix + 2, iy + yy, iw - 4, 1, INK, (int)(A * 0.10));
    }
    // corner fittings
    for (int c = 0; c < 4; ++c) {
        int qx = (c & 1) ? px + pw - 12 : px + 12;
        int qy = (c & 2) ? py + ph - 12 : py + 12;
        diamond(r, qx, qy, 6.4, 7.0, FRAME_LO, (int)(A * 0.92));
        diamond(r, qx, qy, 3.8, 4.4, FRAME, A);
        diamond(r, qx, qy, 1.5, 1.9, KEYLIGHT, A);
    }

    // ---- top crest: prism shard medallion with rays ----
    {
        double cy = py - 2;
        diamond(r, 400, cy, 17.0, 16.0, Col{22, 30, 42}, (int)(A * 0.96));
        diamondO(r, 400, cy, 17.0, 16.0, FRAME, A);
        diamond(r, 400, cy, 12.0, 11.2, FRAME_LO, A);
        diamond(r, 400, cy, 7.4, 9.4, CYAN, A);
        diamond(r, 400, cy, 4.4, 5.8, CYAN_HI, A);
        diamond(r, 400, cy, 1.8, 2.6, WHITE, A);
        glow(r, 400, cy, 24, CYAN, (int)(A * 0.42));
        for (int k = 0; k < 4; ++k) {
            double a = -ch3::PI * 0.5 + (k - 1.5) * 0.62 + std::sin(anim * 0.04) * 0.06;
            double l0 = 22, l1 = 34 + ((k == 1 || k == 2) ? 6 : 0) + 3 * g;
            thickC(r, 400 + std::cos(a) * l0, cy + std::sin(a) * l0, 400 + std::cos(a) * l1, cy + std::sin(a) * l1, 1.8, (k & 1) ? CYAN_HI : SILVER_HI, (int)(A * (0.5 + 0.26 * g)));
        }
        ellRingC(r, 400, cy, 24, 12, FRAME_LO, (int)(A * 0.5), 1.4, 26);
    }

    // ---- CHAPTER 3 (single warm focus accent on the cold plaque) ----
    {
        const char* ch = "CHAPTER 3";
        int cw = textW(ch, 2);
        textC(r, font, ch, 400, 108, 2, AMBER_HI, A, true);
        fillR(r, 400 - cw / 2 - 46, 115, 30, 1, FRAME_LO, (int)(A * 0.7));
        fillR(r, 400 + cw / 2 + 16, 115, 30, 1, FRAME_LO, (int)(A * 0.7));
        diamond(r, 400 - cw / 2 - 52, 115, 3.0, 2.8, FRAME_HI, A);
        diamond(r, 400 + cw / 2 + 52, 115, 3.0, 2.8, FRAME_HI, A);
    }
    // ---- title: single cold edge ghost + embossed ice-white main ----
    glow(r, 400, 150, 270, CYAN, (int)(A * 0.11), 0.36);
    textC(r, font, "THE GLASS PALACE", 398, 132, 4, CYAN_HI, (int)(A * 0.34), false);
    textC(r, font, "THE GLASS PALACE", 400, 131, 4, Col{8, 12, 20}, (int)(A * 0.8), false);
    textC(r, font, "THE GLASS PALACE", 400, 129, 4, SILVER_HI, A, true);
    // ---- divider with prism shard ----
    fillR(r, 214, 174, 140, 1, FRAME, (int)(A * 0.72));
    fillR(r, 446, 174, 140, 1, FRAME, (int)(A * 0.72));
    fillR(r, 214, 175, 140, 1, FRAME_LO, (int)(A * 0.4));
    fillR(r, 446, 175, 140, 1, FRAME_LO, (int)(A * 0.4));
    for (int k = 0; k < 2; ++k) {
        double a = k * ch3::PI + 0.5 + anim * 0.01;
        star(r, 400 + std::cos(a) * 24, 174 + std::sin(a) * 14, 3.4 + 1.5 * g, CYAN_HI, (int)(A * (0.5 + 0.26 * g)));
    }
    glow(r, 400, 174, 22, CYAN, (int)(A * 0.36));
    diamond(r, 400, 174, 7.4, 9.6, CYAN, A);
    diamond(r, 400, 174, 4.4, 6.0, CYAN_HI, A);
    diamond(r, 400, 174, 1.8, 2.6, WHITE, A);
    // ---- MIRROR PALACE ----
    textC(r, font, "M I R R O R   P A L A C E", 400, 186, 2, mixCol(CYAN, SILVER_HI, 0.35 + 0.2 * g), A, true);
    // ---- lower hint ----
    fillR(r, 300, 214, 200, 1, FRAME_LO, (int)(A * 0.5));
    textC(r, font, "THE THRESHOLD  -  A MIRROR IN THE DARK", 400, 221, 1, mixCol(SILVER, CYAN, 0.45), (int)(A * 0.92), true);
    (void)font;
}

#include "ch3_scenes_1a1b.h"

static inline void drawWorld(Scene& s);

static inline void drawIntro(const Scene& s0) {
    if (s0.roomId == ch3::R_1A) { drawIntro1A(s0); return; }
    Scene s = s0;
    SDL_Renderer* r = s.r;
    const Font& font = *s.font;
    const ch3::Ch3View& v = *s.v;
    int t = v.introTimer;
    const int anim = s.anim;

    drawBackdrop(s);
    drawWorld(s);

    // ---- light from the wreck (cool emergency light; old 1A intro branch, unused) ----
    glow(r, 333, 466, 180, CYAN, (int)(32 + 10 * std::sin(anim * 0.05)), 0.72);
    glow(r, 333, 466, 120, ROSE, 28, 0.72);
    glow(r, 333, 470, 60, Col{90, 130, 160}, (int)(40 + 14 * std::sin(anim * 0.13)), 0.62);
    floorReflect(r, 333, 488, 52, 16, CYAN, 44, 26);
    floorReflect(r, 333, 490, 34, 10, CYAN, 30, 20);

    // ---- floating glass shards (deterministic drift) ----
    for (int k = 0; k < 38; ++k) {
        double hx = phash01((unsigned)(k * 37 + 3)), hy = phash01((unsigned)(k * 71 + 5));
        double speed = 0.0024 + 0.0032 * phash01((unsigned)(k * 11 + 1));
        double rise = std::fmod(anim * speed + k * 0.137, 1.0);
        double baseX = 130 + hx * 440;
        double x = baseX + std::sin(anim * 0.018 + k * 1.7) * 18;
        double y = 494 - rise * 356 + (hy - 0.5) * 44;
        if (y < 94) continue;
        double a = std::sin(rise * ch3::PI);
        if (a <= 0.02) continue;
        double sz = 3.2 + 5.6 * phash01((unsigned)(k * 23 + 9));
        Col c = (k % 3 == 0) ? ROSE_HI : ((k % 3 == 1) ? CYAN_HI : SILVER_HI);
        double ang = anim * (0.008 + 0.02 * phash01((unsigned)(k * 13 + 3))) + k * 1.3;
        double ca = std::cos(ang), sa = std::sin(ang);
        SDL_Point pts[3] = {
            {(int)std::lround(x + ca * sz), (int)std::lround(y + sa * sz)},
            {(int)std::lround(x + std::cos(ang + 2.2) * sz * 0.76), (int)std::lround(y + std::sin(ang + 2.2) * sz * 0.76)},
            {(int)std::lround(x + std::cos(ang + 4.1) * sz * 0.82), (int)std::lround(y + std::sin(ang + 4.1) * sz * 0.82)}
        };
        polyC(r, pts, 3, mixCol(c, CYAN, 0.35), (int)(a * 195));
        lineC(r, pts[0].x, pts[0].y, pts[1].x, pts[1].y, WHITE, (int)(a * 210));
        lineC(r, pts[0].x, pts[0].y, pts[2].x, pts[2].y, c, (int)(a * 170));
        glow(r, x, y, sz * 2.6, c, (int)(a * 58));
        if (k % 5 == 0) star(r, x, y, sz * 1.9, WHITE, (int)(a * 210));
    }
    // rising embers / motes from the wreck
    for (int k = 0; k < 14; ++k) {
        double ph = std::fmod(anim * 0.011 + k * 0.0714, 1.0);
        double x = 333 + (phash01((unsigned)(k * 41 + 7)) - 0.5) * 130 + std::sin(anim * 0.03 + k * 1.3) * 18;
        double y = 478 - ph * 130;
        double a = std::sin(ph * ch3::PI);
        glow(r, x, y, 8 + 6 * ph, (k & 1) ? CYAN : VIOLET, (int)(a * 75));
        fillR(r, (int)x, (int)y, 2, 2, (k & 1) ? CYAN_HI : VIOLET_HI, (int)(a * 200));
    }

    // ---- Bryssa waking ----
    {
        double wake = ch3::clamp01((t - 38) / 92.0);
        double sink = (1.0 - ch3::easeOutCubic(wake)) * 9.0;
        int al = (int)(255 * ch3::clamp01((t - 8) / 36.0));
        if (al > 0) {
            int blink = (t < 128 && ((t / 7) % 4 == 0)) ? 6 : 0;
            double bobK = std::sin(anim * 0.045) * 0.7;
            ellipseC(r, v.px, v.py + 15.5, 12.5, 4.6, INK, 130);
            ellipseC(r, v.px, v.py + 15, 8, 2.4, CYAN, 26);
            ch3paint::drawBryssaImpl(r, v.px, v.py + sink + bobK, v.facing, 0.0, blink, 1.0, al, false);
            // waking motes
            for (int k = 0; k < 8; ++k) {
                double ph = std::fmod(anim * 0.014 + k * 0.125, 1.0);
                double x = v.px + std::sin(k * 1.9 + anim * 0.03) * 18;
                double y = v.py + 12 - ph * 42;
                double a = (1 - ph) * (0.5 + 0.5 * wake);
                glow(r, x, y, 7, CYAN, (int)(a * 100));
                fillR(r, (int)x, (int)y, 2, 2, CYAN_HI, (int)(a * 220));
            }
            if (wake < 0.72) glow(r, v.px, v.py + 4, 30, CYAN, (int)(70 * (1 - wake)));
            // visor glint when she stands
            if (wake > 0.85) {
                double tw = 0.5 + 0.5 * std::sin(anim * 0.1);
                star(r, v.px - 2, v.py - 12, 5.0 + 2.5 * tw, CYAN_HI, (int)(120 + 100 * tw));
            }
        }
    }

    // ---- cinematic vignette ----
    for (int i = 0; i < 60; ++i) {
        int a = (int)((1.0 - i / 60.0) * 155);
        fillR(r, 0, 56 + i, 800, 1, INK, a);
        fillR(r, 0, 600 - 1 - i, 800, 1, INK, a);
        fillR(r, i, 56, 1, 544, INK, a);
        fillR(r, 799 - i, 56, 1, 544, INK, a);
    }
    // prismatic corner accents
    glow(r, 30, 80, 160, CYAN, 26);
    glow(r, 770, 80, 160, ROSE, 24);

    // ---- title card + HUD ----
    drawTitleCard(r, font, t, anim);
    if (t >= 222) ch3paint::drawHUD(r, font, v, false);

    // ---- opening fade from black + crash white flash ----
    if (t < 38) {
        int a = ch3::clampi((int)(255.0 * (1.0 - (double)t / 38.0)), 0, 255);
        fillR(r, 0, 0, 800, 600, INK, a);
    }
    if (t >= 8 && t < 46) {
        double k = std::sin((double)(t - 8) / 38.0 * ch3::PI);
        fillR(r, 0, 0, 800, 600, Col{226, 240, 252}, (int)(140 * k));
    }
}

// ============================================================================
//  19. WORLD ASSEMBLY + PUBLIC ENTRY
// ============================================================================
// ============================================================================
//  15.5 INTERACTION CUES — nearest interactable only: warm amber floor ring +
//       floating 3D keycap/label. STEP for switches/plates/tiles/pads; E for
//       chests; SPACE for urns/braziers; labels for shards/keys/doors/abyss.
//       (Warm gold/amber + white sparkle = interactable; cyan/silver = structure;
//        crimson = hazard; violet = echo.) 2B/2C plates stay neutral — the STEP
//        cue is purely proximity based and treats every candidate identically.
// ============================================================================
struct CueCandidate {
    int type;
    double tx, ty, rx, ry;
    double dist;
    Col accent;
    const char* keycap;
    char label[48];
};

static inline void drawCueBadge(const Scene& s, const CueCandidate& c) {
    SDL_Renderer* r = s.r;
    const Font& f = *s.font;
    const int anim = s.anim;
    // amber floor ring at the target
    floorRing(r, c.tx, c.ty, c.rx, c.ry, c.accent, 235, 0.5, anim);
    glow(r, c.tx, c.ty, c.rx * 1.5, c.accent, 46, c.ry / c.rx);
    // locked big-key chest: show a big-key icon chip instead of an [E] keycap
    // (E only denies when the Big Key is missing).
    const bool bigKeyLock = (c.keycap == nullptr || !c.keycap[0]) && c.label[0] && strncmp(c.label, "BIG KEY", 7) == 0;
    // layout keycap + label above (clamped below the title-card band, inside play area)
    const int kcW = bigKeyLock ? 40 : (c.keycap && c.keycap[0] ? textW(c.keycap, 2) + 22 : 0);
    const int lblW = c.label[0] ? textW(c.label, 1) + 14 : 0;
    const int gap = (kcW && lblW) ? 8 : 0;
    int totalW = kcW + gap + lblW;
    if (totalW < 10) totalW = 10;
    double bob = std::sin(anim * 0.09) * 2.2;
    const double plx = s.px(), ply = s.py();
    // Placement: switches put their badge SIDE-ways (clear of the "A SWITCH" float
    // above and the player below); other cues default above, flipping below when
    // they would sit on the player or an enemy, or run into the title band.
    bool side = (c.type == 3) || (c.label[0] && strstr(c.label, "GUARDED") != nullptr);
    bool below = false;
    double x0 = c.tx - totalW * 0.5;
    double cyy = c.ty - c.ry - 38 + bob;
    if (side) {
        // switches / guarded plates: sit beside the prop, slightly low & offset so the
        // reveal float ("A SWITCH" above the prop) stays clear of the keycap + label.
        cyy = c.ty - 8 + bob;
        if (c.tx < 560) x0 = c.tx + 46; else x0 = c.tx - 46 - totalW;
        if (x0 < 66 || x0 + totalW > 734) { side = false; cyy = c.ty - c.ry - 38 + bob; }
    }
    if (!side) {
        // keep world badges clear of the north wall band / hanging banners (y<188 flips below)
        if (cyy < 188) { below = true; cyy = c.ty + c.ry + 40 + bob; }
        // avoid sitting on the player (e.g. 1H pad, 1N tile, 1A switch)
        bool onPlayer = (std::fabs(c.tx - plx) < 42 && std::fabs(cyy - ply) < 26);
        bool onEnemy = false;
        if (s.v->enemies) {
            for (size_t ei = 0; ei < s.v->enemies->size(); ++ei) {
                const ch3::Ch3Enemy& e = (*s.v->enemies)[ei];
                if (!e.active) continue;
                if (std::fabs(e.x - c.tx) < 40 && std::fabs(e.y - cyy) < 30) { onEnemy = true; break; }
            }
        }
        if (onPlayer || onEnemy) {
            if (below) cyy = std::max(188.0, c.ty - c.ry - 40 + bob);
            else { below = true; cyy = c.ty + c.ry + 40 + bob; }
        }
        if (cyy > 486) { cyy = 486; below = (c.ty < cyy); }
        if (c.tx > 650) x0 = std::min(x0, c.tx - c.rx - 8 - totalW);
        if (c.tx < 150) x0 = std::max(x0, c.tx + c.rx + 8);
    }
    if (x0 < 66) x0 = 66;
    if (x0 + totalW > 734) x0 = 734 - totalW;
    double x = x0;
    if (bigKeyLock) {
        // muted-amber lock chip + floating big-key icon (lock = interactive, missing key)
        double lx = x + 17, ly = cyy;
        glow(r, lx, ly, 22, AMBER_LO, 70, 0.7);
        fillR(r, (int)lx - 15, (int)ly - 12, 30, 24, Col{26, 22, 16}, 250);
        fillR(r, (int)lx - 15, (int)ly - 12, 30, 1, AMBER, 220);
        fillR(r, (int)lx - 15, (int)ly + 11, 30, 1, GOLD_LO, 240);
        fillR(r, (int)lx - 15, (int)ly - 12, 1, 24, AMBER_LO, 220);
        fillR(r, (int)lx + 14, (int)ly - 12, 1, 24, GOLD_LO, 240);
        fillR(r, (int)lx - 15, (int)ly - 12, 2, 2, INK, 255);
        fillR(r, (int)lx + 13, (int)ly - 12, 2, 2, INK, 255);
        fillR(r, (int)lx - 15, (int)ly + 10, 2, 2, INK, 255);
        fillR(r, (int)lx + 13, (int)ly + 10, 2, 2, INK, 255);
        drawBigKeyIcon(r, lx, ly, 0.62, true, 255, 0.35);
        x += kcW + gap;
    } else if (kcW) {
        keycap3D(r, f, x + kcW * 0.5, cyy, c.keycap, c.accent, 255, 0.0);
        x += kcW + gap;
    }
    if (lblW) {
        labelPill(r, f, c.label, (int)(x + lblW * 0.5), (int)(cyy - 10), c.accent, 250, 1);
    }
    // small pointer chevrons between the badge and the target
    if (side) {
        double sx = (x0 > c.tx) ? (x0 - 4) : (x0 + totalW + 4);
        diamond(r, sx, cyy, 4.4, 4.4, c.accent, 220);
        diamond(r, sx, cyy, 1.8, 1.8, WHITE, 220);
    } else if (!below) {
        for (int k = 0; k < 2; ++k) chevron(r, c.tx, c.ty - c.ry - 12 - k * 7 + bob, 7.0, -ch3::PI * 0.5, c.accent, 170 - k * 60, 1.8);
    } else {
        for (int k = 0; k < 2; ++k) chevron(r, c.tx, c.ty + c.ry + 12 + k * 7 + bob, 7.0, ch3::PI * 0.5, c.accent, 170 - k * 60, 1.8);
    }
}

static inline void drawInteractionCues(const Scene& s) {
    const ch3::Ch3View& v = *s.v;
    SDL_Renderer* r = s.r;
    if (v.dialogueBlocked) return;
    if (v.roomNameTimer > 40) return;         // never stack on the room title card
    if (v.interactFlash > 6) return;          // let reveal floats ("A SWITCH", "A DOOR OPENS"...) read first
    if (v.phase != ch3::PH_EXPLORE) return;
    if (s.roomId == ch3::R_1A || s.roomId == ch3::R_1B) { drawCues1A1B(s); return; }
    double px = v.px, py = v.py;
    CueCandidate cand[12];
    int nc = 0;
    auto add = [&](int type, double tx, double ty, double rx, double ry, double dist, const Col& acc, const char* key, const char* label) {
        if (nc >= 12) return;
        CueCandidate& c = cand[nc++];
        c.type = type; c.tx = tx; c.ty = ty; c.rx = rx; c.ry = ry; c.dist = dist; c.accent = acc; c.keycap = key;
        snprintf(c.label, sizeof(c.label), "%s", label ? label : "");
    };
    auto d2 = [&](double x, double y) { double dx = px - x, dy = py - y; return std::sqrt(dx * dx + dy * dy); };
    const ch3::Ch3RoomDef& rd = s.rd();

    // ---- chests ----
    if (rd.chest.present && v.nearChest != 0) {
        bool chestVisible = true;
        if (s.roomId == ch3::R_1N && !(s.rs->cleared && s.rs->chestDropped)) chestVisible = false;
        if (chestVisible) {
            double cx = rd.chest.x, cy = rd.chest.y;
            double d = d2(cx, cy);
            const char* key = nullptr; const char* lbl = nullptr; Col acc = AMBER;
            if (v.nearChest == 1) {
                key = "E"; acc = AMBER;
                if (s.roomId == ch3::R_1D) lbl = "OPEN - PRISM CANNON";
                else if (s.roomId == ch3::R_1N) lbl = "CLAIM BIG KEY";
                else if (s.roomId == ch3::R_1G) lbl = "OPEN - PALACE MAP";
                else if (s.roomId == ch3::R_1K) lbl = "OPEN - COMPASS";
                else lbl = "OPEN CHEST";
            } else if (v.nearChest == 2) { key = nullptr; lbl = "BIG KEY REQUIRED"; acc = AMBER_LO; }
            else if (v.nearChest == 4) { key = nullptr; lbl = ""; acc = CRIMSON_HI; }   // crimson ring only; prompt shows the skull count
            if (lbl) add(0, cx, cy + 14, 36, 15, d - 14.0, acc, key, lbl);
        }
    }
    // ---- urns (unbroken) ----
    if (s.roomId != ch3::R_1O) {
        for (size_t i = 0; i < rd.pots.size(); ++i) {
            if (s.pot((int)i)) continue;
            const ch3::Ch3PotDef& p = rd.pots[i];
            double d = d2(p.x, p.y);
            if (d > 64.0) continue;
            const char* lbl = "SHOOT URN";
            if (p.hidesSwitch >= 0) lbl = "SHOOT URN - SWITCH BELOW";
            else if (p.drop == 2) lbl = "SHOOT URN - KEY WITHIN";
            add(1, p.x, p.y + 14, 22, 11, d - 4.0, AMBER, "SPACE", lbl);
        }
    }
    // ---- braziers (1O, unlit) ----
    for (size_t i = 0; i < rd.braziers.size(); ++i) {
        if (s.pot((int)i)) continue;
        const ch3::Ch3BrazierDef& b = rd.braziers[i];
        double d = d2(b.x, b.y);
        if (d > 70.0) continue;
        add(2, b.x, b.y + 14, 24, 11, d - 2.0, AMBER, "SPACE", "SHOOT THE BRAZIER");
    }
    // ---- plates / tiles / switches ----
    for (size_t i = 0; i < rd.plates.size(); ++i) {
        const ch3::Ch3PlateDef& p = rd.plates[i];
        bool pressed = s.plate((int)i) || (p.lockId > 0 && s.lockOn(p.lockId));
        double d = d2(p.x, p.y);
        if (d > 70.0) continue;
        if (p.style == ch3::PL_UNDER_POT) {
            if (p.potIndex >= 0 && !s.pot(p.potIndex)) continue;   // hidden under an urn
            if (!pressed) add(3, p.x, p.y + 8, 19, 11, d - 10.0, AMBER, "STEP", "PRESS THE SWITCH");
        } else if (p.style == ch3::PL_BRIDGE) {
            if (!pressed) add(4, p.x, p.y + 4, 32, 16, d - 6.0, AMBER, "STEP", "DARK BRIDGE SLAB");
        } else if (p.style == ch3::PL_FLOOR) {
            if (!pressed) add(5, p.x, p.y + 6, 25, 14, d - 8.0, AMBER, "STEP", "FLOOR TILE");
        } else if (p.style == ch3::PL_MIRROR_GLYPH) {
            if (s.roomId == ch3::R_1N) {
                if (s.rs->cleared && !s.rs->chestDropped && !pressed) add(6, p.x, p.y + 6, 25, 14, d - 8.0, AMBER, "STEP", "DROP THE CHEST");
            } else if (!pressed && d < 48.0) {
                // guard Eyegore standing on this candidate? Then say so (identically for all
                // candidates) and side-place the badge so it never sits under the guard.
                bool guarded = false;
                if (s.v->enemies) {
                    for (size_t ei = 0; ei < s.v->enemies->size(); ++ei) {
                        const ch3::Ch3Enemy& e = (*s.v->enemies)[ei];
                        if (!e.active || e.type == ch3::EN_BUBBLE) continue;
                        double ex = e.x - p.x, ey = e.y - p.y;
                        if (ex * ex + ey * ey < 34.0 * 34.0) { guarded = true; break; }
                    }
                }
                add(7, p.x, p.y + 4, 25, 14, d + 2.0, AMBER, "STEP", guarded ? "TEST PLATE - GUARDED" : "TEST PLATE");
            }
        }
    }
    // ---- 1H telepathy pad ----
    for (size_t i = 0; i < rd.props.size(); ++i) {
        const ch3::Ch3PropDef& p = rd.props[i];
        if (p.type != ch3::PROP_TELEPATHY || s.rs->telepathyUsed) continue;
        double d = d2(p.x, p.y + 4);
        if (d < 62.0) add(8, p.x, p.y + 10, 25, 14, d - 8.0, AMBER, "STEP", "ECHO TILE");
    }
    // ---- 1O key bearer: unmistakable gold key glyph + beacon (survives dark pass) ----
    if (v.enemies) {
        for (size_t i = 0; i < v.enemies->size(); ++i) {
            const ch3::Ch3Enemy& e = (*v.enemies)[i];
            if (!e.active || !e.keyBearer) continue;
            double d = d2(e.x, e.y);
            double near = ch3::clamp01(1.0 - (d - 60.0) / 120.0);
            double pulse = 0.5 + 0.5 * std::sin(s.anim * 0.09 + e.id * 1.4);
            double kx = e.x, ky = e.y - 50 + std::sin(s.anim * 0.06 + e.id) * 2.4;
            // floor halo around the bearer (amber = key carrier, the 1O focal beat)
            floorRing(r, e.x, e.y + 16, 28 + 2 * pulse, 11 + pulse, AMBER, (int)(170 + 70 * pulse + 60 * near), 0.5, s.anim);
            glow(r, e.x, e.y - 4, 50 + 12 * near, AMBER, (int)(60 + 34 * pulse + 38 * near));
            // upward light shaft marking the carrier
            addShaft(r, e.x, e.y + 10, 42, e.x, e.y - 120, 14, AMBER, (int)(20 + 14 * near + 8 * pulse), 1.5);
            // floating 3D gold key
            for (int k = 0; k < 3; ++k) {
                double a = s.anim * 0.03 + k * 2.094;
                star(r, kx + std::cos(a) * (26 + 4 * near), ky - 2 + std::sin(a) * 11, 3.4 + 2.2 * pulse, AMBER_HI, (int)(90 + 100 * pulse + 40 * near));
            }
            glow(r, kx, ky, 24 + 8 * near, AMBER, (int)(110 + 50 * pulse));
            // dark backing silhouette so the gold key stays crisp over lit braziers/altars
            disc(r, kx, ky - 6, 16.5, Col{8, 7, 9}, 155);
            ringC(r, kx + 1, ky - 11, 9.6, Col{8, 6, 6}, 200, 18);
            fillR(r, (int)kx - 4, (int)ky - 8, 9, 25, Col{8, 6, 6}, 200);
            fillR(r, (int)kx - 1, (int)ky + 2, 14, 14, Col{8, 6, 6}, 170);
            // key bow (ring) + shaft + bit
            fillR(r, (int)kx - 2, (int)ky - 6, 5, 20, GOLD_HI, 250);
            fillR(r, (int)kx - 2, (int)ky - 6, 2, 20, AMBER_HI, 255);
            ringC(r, kx, ky - 12, 8.0, GOLD, 255, 18);
            ringC(r, kx, ky - 12, 5.4, AMBER_HI, 245, 14);
            ringC(r, kx, ky - 12, 2.6, Col{40, 28, 16}, 230, 10);
            fillR(r, (int)kx + 2, (int)ky + 4, 7, 3, GOLD_HI, 250);
            fillR(r, (int)kx + 2, (int)ky + 10, 8, 3, GOLD_HI, 250);
            fillR(r, (int)kx + 2, (int)ky + 4, 7, 1, AMBER_HI, 230);
            diamond(r, kx, ky - 4, 3.4, 4.0, WHITE, 240);
            // label pill under the key (above the head)
            labelPill(r, *s.font, "KEY BEARER", (int)kx, (int)(ky - 30), AMBER_HI, 250, 1);
            // candidacy for the nearest-cue ring when close (no extra label)
            if (d < 96.0) add(13, e.x, e.y + 16, 28, 12, d - 16.0, AMBER, nullptr, "");
            break;
        }
    }
    // ---- 1A abyss ledges (hazard warning) ----
    if (s.roomId == ch3::R_1A && py < 178.0) {
        for (size_t i = 0; i < rd.props.size(); ++i) {
            const ch3::Ch3PropDef& p = rd.props[i];
            if (p.type != ch3::PROP_LEDGE_GAP) continue;
            double d = d2(p.x, p.y + 4);
            if (d < 96.0) add(9, p.x, p.y + 2, 34, 15, d - 10.0, CRIMSON_HI, nullptr, "ABYSS - NO CROSSING");
        }
    }
    // ---- pickups: shard / key ----
    if (v.pickups) {
        for (size_t i = 0; i < v.pickups->size(); ++i) {
            const ch3::Ch3Pickup& pk = (*v.pickups)[i];
            if (!pk.active) continue;
            double d = d2(pk.x, pk.y);
            if (pk.kind == ch3::PICK_SHARD && d < 74.0) add(10, pk.x, pk.y + 12, 26, 14, d - 12.0, AMBER, nullptr, "ENERGY TRIGGER SHARD");
            else if (pk.kind == ch3::PICK_KEY && d < 62.0) add(11, pk.x, pk.y + 12, 22, 12, d - 10.0, AMBER, nullptr, "SMALL KEY");
        }
    }
    // ---- locked doors / seals ----
    for (size_t i = 0; i < rd.doors.size(); ++i) {
        const ch3::Ch3DoorDef& d = rd.doors[i];
        int st = doorStateFor(s, d);
        if (st != 1 && st != 2) continue;     // SEALED / ONE-WAY labels + prompts already tell the story
        double tx = d.pos, ty = 0;
        if (d.side == ch3::SIDE_N) { tx = d.pos; ty = 102; }
        else if (d.side == ch3::SIDE_S) { tx = d.pos; ty = 520; }
        else if (d.side == ch3::SIDE_W) { tx = 76; ty = d.pos; }
        else { tx = 724; ty = d.pos; }
        double dist = d2(tx, ty);
        if (dist > 70.0) continue;
        const char* lbl = "SEALED"; Col acc = AMBER; const char* key = nullptr;
        if (st == 1) { lbl = (v.smallKeys > 0) ? "SMALL KEY - TOUCH TO UNLOCK" : "SMALL KEY LOCK"; acc = (v.smallKeys > 0) ? AMBER : AMBER_LO; }
        else if (st == 2) { lbl = (v.bigKey > 0) ? "BIG KEY - TOUCH TO UNLOCK" : "BIG KEY LOCK"; acc = (v.bigKey > 0) ? AMBER : AMBER_LO; }
        else if (st == 3) { lbl = "SEALED - PUZZLE LOCK"; acc = CYAN; }
        else if (st == 4) { lbl = "ONE-WAY MIRROR"; acc = VIOLET_HI; }
        else { lbl = "SEALED"; acc = CRIMSON_HI; }
        (void)key;
        add(12, tx, ty, 26, 12, dist + 14.0, acc, nullptr, lbl);
    }
    if (nc == 0) return;
    // nearest only (with per-type priority offsets already folded into dist)
    int best = 0;
    for (int i = 1; i < nc; ++i) if (cand[i].dist < cand[best].dist) best = i;
    if (cand[best].dist > 120.0) return;
    if (cand[best].type == 13) {
        floorRing(r, cand[best].tx, cand[best].ty, cand[best].rx, cand[best].ry, AMBER_HI, 240, 0.5, s.anim);
        return;
    }
    drawCueBadge(s, cand[best]);
}

// ============================================================================
//  19. WORLD ASSEMBLY + PUBLIC ENTRY
// ============================================================================
static inline void drawWorld(Scene& s) {
    const ch3::Ch3View& v = *s.v;
    bool intro = (v.phase == ch3::PH_INTRO);
    if (s.roomId == ch3::R_1A) { drawWorld1A(s); return; }
    if (s.roomId == ch3::R_1B) { drawWorld1B(s); return; }

    drawFloorBase(s);
    drawFloorTheme(s);
    for (size_t i = 0; i < s.rd().props.size(); ++i)
        if (s.rd().props[i].type == ch3::PROP_MOSAIC) drawMosaic(s, s.rd().props[i]);
    drawFloorMirrorPools(s);
    drawPlates(s);
    drawTelepathyTile(s);
    drawPits(s);
    drawSolidShadows(s);
    drawOuterFrame(s);          // 3D proscenium: side pilasters, north wall, south lip
    drawWallStage(s);           // recessed wall mirrors + wall-attached pilasters
    drawSolids(s);
    for (size_t i = 0; i < s.rd().props.size(); ++i)
        if (s.rd().props[i].type == ch3::PROP_LEDGE_GAP) drawLedgeGap(s, s.rd().props[i]);
    drawPortalMirrors(s);
    drawDoors(s);
    drawWallProps(s);           // hanging banners
    drawBridgeBollards(s);
    drawTracks(s);

    // floor props (walkable stairs, altars, pedestals, statues/echoes, bones, wreck)
    for (size_t i = 0; i < s.rd().props.size(); ++i) {
        const ch3::Ch3PropDef& p = s.rd().props[i];
        switch (p.type) {
            case ch3::PROP_STAIRS: drawStairs(s, p); break;
            case ch3::PROP_ALTAR: drawAltar(s, p); break;
            case ch3::PROP_PEDESTAL: drawPedestal(s, p); break;
            case ch3::PROP_STATUE: drawStatue(s, p); break;
            case ch3::PROP_STATUE_EYEGORE: drawEyegoreIdol(s, p); break;
            case ch3::PROP_STATUE_KNIGHT: drawKnight(s, p); break;
            case ch3::PROP_BONES: drawBones(s, p); break;
            case ch3::PROP_WRECK: drawWreck(s, p); break;
            default: break;
        }
    }
    drawPots(s);
    drawBraziers(s);
    drawChests(s);
    drawHazards(s);
    drawPickups(s);
    if (!intro) {
        drawEnemies(s);
        drawPlayer(s);
        drawBullets(s);
    }
    drawOverhead(s);
}

static inline void drawGame(SDL_Renderer* r, const Font& font, const ch3::Ch3View& v) {
    if (!r) return;
    ch3::Ch3RoomState empty;
    Scene s;
    s.init(r, &font, v, empty);
    PaintGuard pg(r);
    ch3paint::setBryssaCannon(v.hasCannon != 0);

    if (v.phase == ch3::PH_INTRO) {
        drawIntro(s);
        return;
    }

    drawBackdrop(s);

    // camera shake applies to the world (and lock/beam/cues), never to the HUD
    bool shake = (v.shakeX != 0 || v.shakeY != 0);
    SDL_Rect prevVp;
    SDL_RenderGetViewport(r, &prevVp);
    if (shake) {
        SDL_Rect vp = {(int)v.shakeX, (int)v.shakeY, 800, 600};
        SDL_RenderSetViewport(r, &vp);
    }
    drawWorld(s);
    drawDarkPass(s);
    drawInteractionCues(s);
    if (s.roomId != ch3::R_1A) {
        ch3paint::drawLockOn(r, v);
        ch3paint::drawPrismBeam(r, v);
    }
    SDL_RenderSetViewport(r, &prevVp);

    drawOverlays(s);
    ch3paint::drawHUD(r, font, v, false);

    // full-screen white flash (shard pickup / major events) on top of everything
    if (v.whiteFlash > 0) {
        int a = ch3::clampi((int)(v.whiteFlash * 2.2), 0, 225);
        fillR(r, 0, 0, 800, 600, Col{232, 244, 255}, a);
        glow(r, 400, 300, 340, WHITE, (int)(v.whiteFlash * 0.8), 0.8);
    }
}

} // namespace ch3art
