#pragma once

// ============================================================================
// Ch4Nest — Chapter 4 "THE NEST / 万殖之巢"  (rough but fully completable)
//
// Vertical shooter (bottom-to-top, 雷霆战机 style). The player pilots a
// top-down NightElf (nose up) drawn entirely in this module; Vera's Lance and
// Nora's Kite fly as cosmetic wingmen. Flow:
//
//   INTRO  -> ZONE1(throat) -> BOSS1(Fornax)    -> CP1
//   CP1    -> ZONE2(church) -> BOSS2(Chorus)    -> CP2
//   CP2    -> ZONE3(gate)   -> BOSS3(Portcullis)-> CP3
//   CP3    -> PROLIFERATRIX (hit to 1/3, unkillable, escapes) -> WELL
//   WELL   (4 tide rings -> seam -> glass shatter) -> RESCUE -> ESCAPE(90s)
//   ESCAPE -> FINISHED
//
// Every mid-boss clear grants CHECKPOINT (full heal + autoSaveRequest).
// Player death respawns at the nearest checkpoint (no Game gameOver).
// All mutable state is serialized via visit(); draw() is const/deterministic.
//
// Self-contained: includes ../* relative headers like the ch2/ files, wraps
// internal helpers in namespace ch4, uses only existing AudioEngine snd*
// methods and no new image/audio assets. Single translation unit, C++11.
// ============================================================================

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../constants.h"
#include "../types.h"
#include "../font.h"
#include "../renderer.h"
#include "../particles.h"
#include "../audio.h"
#include "../dialogue.h"
#include "../floating_text.h"
#include "../art_fx.h"
#include "../ch2/ch2_hud.h"

// --------------------------------------------------------------------------
// Internal helpers (avoid symbol clashes with other chapters)
// --------------------------------------------------------------------------
namespace ch4 {

static const double PI  = 3.14159265358979323846;
static const double D2R = PI / 180.0;

struct V2 {
    double x, y;
    V2() : x(0), y(0) {}
    V2(double xx, double yy) : x(xx), y(yy) {}
};
inline V2 operator+(const V2& a, const V2& b) { return V2(a.x + b.x, a.y + b.y); }
inline V2 operator-(const V2& a, const V2& b) { return V2(a.x - b.x, a.y - b.y); }
inline V2 operator*(const V2& a, double s)    { return V2(a.x * s, a.y * s); }
inline double len(const V2& a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline V2 norm(const V2& a) {
    double l = len(a);
    return l > 1e-9 ? V2(a.x / l, a.y / l) : V2(0, 0);
}
inline double clampd(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline int A(int alpha) { return clampi(alpha, 0, 255); }
inline double hash01(int x) { return ArtFX::hash01(x); }

inline bool circleHit(double x1, double y1, double r1, double x2, double y2, double r2) {
    double dx = x1 - x2, dy = y1 - y2, rr = r1 + r2;
    return dx * dx + dy * dy <= rr * rr;
}

// fill a polygon from a small SDL_Point array
inline void fillPts(SDL_Renderer* r, const SDL_Point* p, int n, int cr, int cg, int cb, int ca = 255) {
    ArtFX::fillPoly(r, p, n, cr, cg, cb, ca);
}

// Pure-draw curve helpers (no state, no rand). Used for the well shell / furnace.
inline void fillCircle(SDL_Renderer* r, int cx, int cy, int radius, int cr, int cg, int cb, int ca) {
    if (radius < 1) return;
    const int N = 40;
    SDL_Point p[N];
    for (int i = 0; i < N; ++i) {
        double a = 2.0 * PI * i / N;
        p[i].x = cx + (int)(radius * std::cos(a));
        p[i].y = cy + (int)(radius * std::sin(a));
    }
    ArtFX::fillPoly(r, p, N, cr, cg, cb, ca);
}

inline void drawCircleOutline(SDL_Renderer* r, int cx, int cy, int radius,
                              int cr, int cg, int cb, int ca, int segs = 56) {
    if (radius < 1) return;
    SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
    double step = 2.0 * PI / segs;
    double px = cx + radius, py = cy;
    for (int i = 1; i <= segs; ++i) {
        double a = step * i;
        double x = cx + radius * std::cos(a);
        double y = cy + radius * std::sin(a);
        SDL_RenderDrawLine(r, (int)px, (int)py, (int)x, (int)y);
        px = x; py = y;
    }
}

inline void drawEllipseOutline(SDL_Renderer* r, int cx, int cy, double rx, double ry, double rotRad,
                               int cr, int cg, int cb, int ca, int segs = 40) {
    if (rx < 0.5 || ry < 0.5) return;
    SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
    double c = std::cos(rotRad), s = std::sin(rotRad);
    double step = 2.0 * PI / segs;
    double px = cx + c * rx, py = cy + s * rx;
    for (int i = 1; i <= segs; ++i) {
        double a = step * i;
        double lx = rx * std::cos(a), ly = ry * std::sin(a);
        double x = cx + c * lx - s * ly;
        double y = cy + s * lx + c * ly;
        SDL_RenderDrawLine(r, (int)px, (int)py, (int)x, (int)y);
        px = x; py = y;
    }
}

inline void drawArc(SDL_Renderer* r, int cx, int cy, int radius, double a0, double a1,
                    int cr, int cg, int cb, int ca, int segs = 28) {
    if (radius < 1) return;
    SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
    double px = cx + radius * std::cos(a0), py = cy + radius * std::sin(a0);
    for (int i = 1; i <= segs; ++i) {
        double a = a0 + (a1 - a0) * i / segs;
        double x = cx + radius * std::cos(a), y = cy + radius * std::sin(a);
        SDL_RenderDrawLine(r, (int)px, (int)py, (int)x, (int)y);
        px = x; py = y;
    }
}

// ---------------------------------------------------------------------------
// 2026-12-26 Ch4 art pass ("cold glass, quiet signal" × nest organic-horror):
//   palette + pure-draw helpers. Visual-only: no state, no rand(), deterministic
//   (frame / hash01 only). Meaning -> colour:
//     ink / navy / obsidian  = the Nest's dark architecture & flesh shadows
//     cold steel / ice / cyan = hulls, machinery, neutral enemies, player shots
//     controlled crimson / maroon = hostile flesh, danger, enemy shots, alarms
//     amber / gold = weak points, targets, exit, restrained player accents
//     violet = well / void / eggs / decoys
// ---------------------------------------------------------------------------
struct Col { int r, g, b; };

static const Col C_INK      = {6, 8, 13};
static const Col C_NAVY     = {12, 18, 30};
static const Col C_CRIMSON  = {196, 58, 66};
static const Col C_CRIM_HI  = {244, 120, 118};
static const Col C_STEEL    = {80, 98, 116};
static const Col C_STEEL_HI = {148, 174, 194};
static const Col C_WHITE    = {246, 252, 255};
static const Col C_CYAN     = {112, 204, 222};
static const Col C_CYAN_HI  = {198, 236, 244};
static const Col C_AMBER    = {246, 198, 124};
static const Col C_AMBER_HI = {255, 238, 200};
static const Col C_AMBER_LO = {126, 88, 44};
static const Col C_VIOLET   = {140, 118, 206};
static const Col C_MINT     = {112, 226, 174};

inline Col mixCol(const Col& a, const Col& b, double t) {
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    return Col{(int)(a.r + (b.r - a.r) * t),
               (int)(a.g + (b.g - a.g) * t),
               (int)(a.b + (b.b - a.b) * t)};
}
inline void setCol(SDL_Renderer* r, const Col& c, int a = 255) {
    SDL_SetRenderDrawColor(r, (Uint8)clampi(c.r, 0, 255), (Uint8)clampi(c.g, 0, 255),
                           (Uint8)clampi(c.b, 0, 255), (Uint8)clampi(a, 0, 255));
}
inline void rectA(SDL_Renderer* r, int x, int y, int w, int h, const Col& c, int a = 255) {
    if (w <= 0 || h <= 0 || a <= 0) return;
    setCol(r, c, a);
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderFillRect(r, &rr);
}
inline void lineA(SDL_Renderer* r, double x0, double y0, double x1, double y1, const Col& c, int a = 255) {
    if (a <= 0) return;
    setCol(r, c, a);
    SDL_RenderDrawLine(r, (int)std::lround(x0), (int)std::lround(y0),
                       (int)std::lround(x1), (int)std::lround(y1));
}
inline void dotA(SDL_Renderer* r, int x, int y, const Col& c, int a = 255) {
    if (a <= 0) return;
    setCol(r, c, a);
    SDL_RenderDrawPoint(r, x, y);
}
inline void polyA(SDL_Renderer* r, const SDL_Point* p, int n, const Col& c, int a = 255) {
    ArtFX::fillPoly(r, p, n, c.r, c.g, c.b, a);
}
// small-N filled disc (cheap for bullets / rivets / lamps)
inline void discN(SDL_Renderer* r, double cx, double cy, double rad, const Col& c, int a = 255, int segs = 16) {
    if (rad < 0.6 || a <= 0) return;
    if (segs > 32) segs = 32;
    if (segs < 6) segs = 6;
    SDL_Point p[32];
    for (int i = 0; i < segs; ++i) {
        double ang = 2.0 * PI * i / segs;
        p[i].x = (int)std::lround(cx + rad * std::cos(ang));
        p[i].y = (int)std::lround(cy + rad * std::sin(ang));
    }
    ArtFX::fillPoly(r, p, segs, c.r, c.g, c.b, a);
}
// soft radial glow: stacked discs with rising alpha toward the centre (restrained; no bloom soup).
// Large radii auto-add layers so the falloff stays smooth instead of reading as a flat disc.
inline void glowDisc(SDL_Renderer* r, double cx, double cy, double rad, const Col& c, int a, int layers = 3) {
    if (rad < 1.0 || a <= 0) return;
    int L = layers;
    if (rad >= 100.0 && L < 5) L = 5;
    else if (rad >= 40.0 && L < 4) L = 4;
    if (L < 1) L = 1;
    if (L > 6) L = 6;
    for (int i = 0; i < L; ++i) {
        double k = 1.0 - (double)i / (double)L * 0.70;
        int aa = a * (i + 1) / (L + 1);
        discN(r, cx, cy, rad * k, c, aa, 20);
    }
}
// tapered beam quad between two points (tentacles / fire pillars / chain links)
inline void taperQuad(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                      double w0, double w1, const Col& c, int a = 255) {
    double dx = x1 - x0, dy = y1 - y0;
    double l = std::sqrt(dx * dx + dy * dy);
    if (l < 0.5 || a <= 0) return;
    double nx = -dy / l, ny = dx / l;
    SDL_Point p[4];
    p[0].x = (int)std::lround(x0 + nx * w0 * 0.5); p[0].y = (int)std::lround(y0 + ny * w0 * 0.5);
    p[1].x = (int)std::lround(x1 + nx * w1 * 0.5); p[1].y = (int)std::lround(y1 + ny * w1 * 0.5);
    p[2].x = (int)std::lround(x1 - nx * w1 * 0.5); p[2].y = (int)std::lround(y1 - ny * w1 * 0.5);
    p[3].x = (int)std::lround(x0 - nx * w0 * 0.5); p[3].y = (int)std::lround(y0 - ny * w0 * 0.5);
    ArtFX::fillPoly(r, p, 4, c.r, c.g, c.b, a);
}
// filled rotated ellipse (egg / membranes / portals)
inline void fillEllipse(SDL_Renderer* r, double cx, double cy, double rx, double ry,
                        const Col& c, int a = 255, int segs = 32, double rot = 0.0) {
    if (rx < 0.6 || ry < 0.6 || a <= 0) return;
    if (segs > 32) segs = 32;
    SDL_Point p[32];
    double cr = std::cos(rot), sr = std::sin(rot);
    for (int i = 0; i < segs; ++i) {
        double ang = 2.0 * PI * i / segs;
        double lx = rx * std::cos(ang), ly = ry * std::sin(ang);
        p[i].x = (int)std::lround(cx + cr * lx - sr * ly);
        p[i].y = (int)std::lround(cy + sr * lx + cr * ly);
    }
    ArtFX::fillPoly(r, p, segs, c.r, c.g, c.b, a);
}
// ellipse / circle outline arcs (raw lines; caller owns BlendGuard)
inline void arcA(SDL_Renderer* r, double cx, double cy, double rx, double ry, double rot,
                 double a0, double a1, const Col& c, int a, int segs = 28) {
    if (rx < 0.8 || ry < 0.8 || a <= 0 || segs < 2) return;
    if (segs > 64) segs = 64;
    setCol(r, c, a);
    double cr = std::cos(rot), sr = std::sin(rot);
    double px = 0, py = 0;
    for (int i = 0; i <= segs; ++i) {
        double ang = a0 + (a1 - a0) * i / segs;
        double lx = rx * std::cos(ang), ly = ry * std::sin(ang);
        double x = cx + cr * lx - sr * ly;
        double y = cy + sr * lx + cr * ly;
        if (i > 0) SDL_RenderDrawLine(r, (int)std::lround(px), (int)std::lround(py),
                                      (int)std::lround(x), (int)std::lround(y));
        px = x; py = y;
    }
}
inline void ringA(SDL_Renderer* r, double cx, double cy, double rad, const Col& c, int a, int segs = 40) {
    if (rad < 0.8 || a <= 0) return;
    arcA(r, cx, cy, rad, rad, 0.0, 0.0, 2.0 * PI, c, a, segs);
}
// vertical gradient backdrop (a few bands; cheap, dark, no per-pixel loops)
inline void vGradient(SDL_Renderer* r, const Col& top, const Col& bot, int bands = 14) {
    if (bands < 2) bands = 2;
    for (int i = 0; i < bands; ++i) {
        double t = (double)i / (bands - 1);
        Col c = mixCol(top, bot, t);
        rectA(r, 0, i * WIN_HEIGHT / bands, WIN_WIDTH, WIN_HEIGHT / bands + 1, c, 255);
    }
}
// glowing weak point (amber/gold = target): dark socket + gold ring + white-gold core + pulse
inline void weakAmber(SDL_Renderer* r, double cx, double cy, double rad, int pulsePhase) {
    double pr = rad + 4.0 + (pulsePhase % 4) * 1.1;
    ringA(r, cx, cy, pr, C_AMBER, 74 + (pulsePhase % 4) * 18, 24);
    glowDisc(r, cx, cy, rad * 1.9, C_AMBER, 42, 3);
    discN(r, cx, cy, rad + 2.0, Col{26, 20, 16}, 255, 20);
    discN(r, cx, cy, rad, Col{126, 88, 44}, 255, 20);
    discN(r, cx, cy, rad - 2.0, C_AMBER, 255, 20);
    discN(r, cx, cy, rad - 4.6, C_AMBER_HI, 255, 18);
    discN(r, cx, cy, rad - 7.6, Col{255, 251, 238}, 255, 14);
    for (int i = 0; i < 4; ++i) {
        double a = i * PI * 0.5 + 0.4;
        lineA(r, cx + (rad + 4) * std::cos(a), cy + (rad + 4) * std::sin(a),
              cx + (rad + 9) * std::cos(a), cy + (rad + 9) * std::sin(a), C_AMBER_HI, 150);
    }
}
// destroyed weak point: dark socket, jagged rim, dying embers
inline void weakDead(SDL_Renderer* r, double cx, double cy, double rad, int seed) {
    glowDisc(r, cx, cy, rad * 1.4, Col{84, 40, 40}, 18, 2);
    discN(r, cx, cy, rad + 1.0, Col{20, 16, 18}, 255, 16);
    for (int i = 0; i < 7; ++i) {
        double a = i * 2.0 * PI / 7 + 0.3 * seed;
        lineA(r, cx + (rad - 1) * std::cos(a), cy + (rad - 1) * std::sin(a),
              cx + (rad + 4) * std::cos(a + 0.3), cy + (rad + 4) * std::sin(a + 0.3), Col{100, 54, 52}, 170);
    }
    discN(r, cx, cy, rad * 0.45, Col{44, 26, 24}, 255, 12);
    for (int i = 0; i < 3; ++i) {
        double a = i * 2.1 + seed * 1.3;
        dotA(r, (int)std::lround(cx + rad * 0.6 * std::cos(a)), (int)std::lround(cy + rad * 0.6 * std::sin(a)),
             Col{228, 132, 78}, 170);
    }
}

// ---------------- serializable gameplay structs ----------------

struct Bullet {
    double x, y, vx, vy;
    int r, g, b;      // draw color
    int size;         // radius
    bool enemy;       // true = damages player
    bool active;
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(x); ar.ioNum(y); ar.ioNum(vx); ar.ioNum(vy);
        ar.ioNum(r); ar.ioNum(g); ar.ioNum(b); ar.ioNum(size);
        ar.ioBool(enemy); ar.ioBool(active);
    }
};

struct Enemy {
    int type;         // 0 diamond, 1 jelly, 2 heavy, 3 sound, 4 drone, 5 decoy
    double x, y, vx, vy;
    double baseX, baseY;
    double phase;     // oscillation / spin phase
    int hp, maxHp;
    int fireTimer, fireInterval;
    double fireAngle;
    int flash;
    bool active, entering;
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(type); ar.ioNum(x); ar.ioNum(y); ar.ioNum(vx); ar.ioNum(vy);
        ar.ioNum(baseX); ar.ioNum(baseY); ar.ioNum(phase);
        ar.ioNum(hp); ar.ioNum(maxHp);
        ar.ioNum(fireTimer); ar.ioNum(fireInterval); ar.ioNum(fireAngle);
        ar.ioNum(flash); ar.ioBool(active); ar.ioBool(entering);
    }
};

struct Obstacle {
    double x, y, w, h, vy;   // escape debris (falls toward player)
    int kind;                // 0 rock, 1 beam, 2 laser wall
    int laserPhase;
    bool active;
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(x); ar.ioNum(y); ar.ioNum(w); ar.ioNum(h); ar.ioNum(vy);
        ar.ioNum(kind); ar.ioNum(laserPhase); ar.ioBool(active);
    }
};

// ---------------- boss data (pure state, logic lives in Ch4Nest) ----------------

struct FornaxBoss {
    int state;            // 0 idle, 1 fight, 2 dying
    int timer;
    int towerHp[4];       // four cooling towers (weak points)
    int coreHp, coreMaxHp;
    bool coreExposed;
    double armAngle;      // rotating fire pillar
    int fireTimer;
    int deathTimer;
    void reset() {
        state = 0; timer = 0;
        for (int i = 0; i < 4; ++i) towerHp[i] = 12;
        coreHp = 40; coreMaxHp = 40; coreExposed = false;
        armAngle = 0; fireTimer = 50; deathTimer = 0;
    }
    bool towersDown() const { return towerHp[0] <= 0 && towerHp[1] <= 0 && towerHp[2] <= 0 && towerHp[3] <= 0; }
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(state); ar.ioNum(timer);
        for (int i = 0; i < 4; ++i) ar.ioNum(towerHp[i]);
        ar.ioNum(coreHp); ar.ioNum(coreMaxHp); ar.ioBool(coreExposed);
        ar.ioNum(armAngle); ar.ioNum(fireTimer); ar.ioNum(deathTimer);
    }
};

struct ChorusBoss {
    int state, timer;
    int pipeHp[5];        // organ pipes (weak points)
    int coreHp, coreMaxHp;
    bool coreExposed;
    int ringTimer;        // expanding sound rings
    int fireTimer;
    int decoyTimer;       // fake shimmer
    int deathTimer;
    void reset() {
        state = 0; timer = 0;
        for (int i = 0; i < 5; ++i) pipeHp[i] = 10;
        coreHp = 50; coreMaxHp = 50; coreExposed = false;
        ringTimer = 40; fireTimer = 20; decoyTimer = 0; deathTimer = 0;
    }
    bool pipesDown() const {
        for (int i = 0; i < 5; ++i) if (pipeHp[i] > 0) return false;
        return true;
    }
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(state); ar.ioNum(timer);
        for (int i = 0; i < 5; ++i) ar.ioNum(pipeHp[i]);
        ar.ioNum(coreHp); ar.ioNum(coreMaxHp); ar.ioBool(coreExposed);
        ar.ioNum(ringTimer); ar.ioNum(fireTimer); ar.ioNum(decoyTimer); ar.ioNum(deathTimer);
    }
};

struct PortcullisBoss {
    int state, timer;
    int chainHp[3];       // three lock chains (left / right / bottom)
    int coreHp, coreMaxHp;
    bool coreExposed;
    int gridTimer;        // laser grid cycle (telegraph -> active)
    int droneTimer;       // spawns repair drones
    int deathTimer;
    void reset() {
        state = 0; timer = 0;
        for (int i = 0; i < 3; ++i) chainHp[i] = 12;
        coreHp = 60; coreMaxHp = 60; coreExposed = false;
        gridTimer = 0; droneTimer = 120; deathTimer = 0;
    }
    bool chainsDown() const { return chainHp[0] <= 0 && chainHp[1] <= 0 && chainHp[2] <= 0; }
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(state); ar.ioNum(timer);
        for (int i = 0; i < 3; ++i) ar.ioNum(chainHp[i]);
        ar.ioNum(coreHp); ar.ioNum(coreMaxHp); ar.ioBool(coreExposed);
        ar.ioNum(gridTimer); ar.ioNum(droneTimer); ar.ioNum(deathTimer);
    }
};

struct ProliferatrixBoss {
    int state, timer;
    int dimpleHp[3];      // three glowing dimples (weak points), total = maxHp
    int maxHp;
    int ringTimer;        // multi-ring bullets
    int tentacleTimer;    // aimed tentacle shots
    int spawnTimer;       // diamond swarm
    double spinAngle;
    bool escaping;
    int escapeTimer;
    void reset() {
        state = 0; timer = 0;
        for (int i = 0; i < 3; ++i) dimpleHp[i] = 30;
        maxHp = 90;
        ringTimer = 60; tentacleTimer = 90; spawnTimer = 150;
        spinAngle = 0; escaping = false; escapeTimer = 0;
    }
    int totalHp() const {
        int s = 0; for (int i = 0; i < 3; ++i) s += dimpleHp[i] > 0 ? dimpleHp[i] : 0;
        return s;
    }
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(state); ar.ioNum(timer);
        for (int i = 0; i < 3; ++i) ar.ioNum(dimpleHp[i]);
        ar.ioNum(maxHp);
        ar.ioNum(ringTimer); ar.ioNum(tentacleTimer); ar.ioNum(spawnTimer);
        ar.ioNum(spinAngle); ar.ioBool(escaping); ar.ioNum(escapeTimer);
    }
};

struct WellBoss {
    int state;            // 0 rings, 1 seam, 2 shatter
    int timer;
    double ringAngle[4];
    int ringHp[4];
    bool ringAlive[4];
    int seamHp, seamMaxHp;
    bool seamOpen;
    int repairTimer;      // seam "self-repairs" (flavor)
    int crackTimer;       // shatter animation
    int flashTimer;
    void reset() {
        state = 0; timer = 0;
        for (int i = 0; i < 4; ++i) { ringAngle[i] = i * 90.0; ringHp[i] = 12; ringAlive[i] = true; }
        seamHp = 40; seamMaxHp = 40; seamOpen = false;
        repairTimer = 0; crackTimer = 0; flashTimer = 0;
    }
    bool ringsDown() const {
        for (int i = 0; i < 4; ++i) if (ringAlive[i]) return false;
        return true;
    }
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(state); ar.ioNum(timer);
        for (int i = 0; i < 4; ++i) ar.ioNum(ringAngle[i]);
        for (int i = 0; i < 4; ++i) ar.ioNum(ringHp[i]);
        for (int i = 0; i < 4; ++i) ar.ioBool(ringAlive[i]);
        ar.ioNum(seamHp); ar.ioNum(seamMaxHp); ar.ioBool(seamOpen);
        ar.ioNum(repairTimer); ar.ioNum(crackTimer); ar.ioNum(flashTimer);
    }
};

} // namespace ch4


// ============================================================================
// Ch4Nest
// ============================================================================
class Ch4Nest {
public:
    enum Phase {
        INTRO = 0,
        ZONE1 = 1, BOSS1 = 2, CP1 = 3,
        ZONE2 = 4, BOSS2 = 5, CP2 = 6,
        ZONE3 = 7, BOSS3 = 8, CP3 = 9,
        PROLIFERATRIX = 10,
        WELL = 11,
        RESCUE = 12,
        ESCAPE = 13,
        FINISHED = 14
    };

    // ---- tuning ----
    static const int PLAYER_MAX_HP  = 5;
    static const int INVULN_FRAMES  = 90;
    static const int FIRE_INTERVAL  = 6;
    static const int PULSE_MAX      = 900;   // 15s shift pulse
    static const int INTRO_FRAMES   = 180;
    static const int ZONE_FRAMES    = 1500;  // 25s per zone
    static const int CP_FRAMES      = 120;
    static const int RESCUE_FRAMES  = 300;
    static const int ESCAPE_SECONDS = 90;
    static const int ESCAPE_FRAMES  = ESCAPE_SECONDS * 60;

    Ch4Nest() : godMode(false), reduceShakeFlag(false), reduceFlashFlag(false) { reset(); }

    void reset() {
        phase = INTRO; frame = 0; phaseTimer = 0; checkpoint = 0;
        autoSaveRequest = false; finished = false;
        px = 400; py = 640; hp = PLAYER_MAX_HP;
        invuln = 0; fireTimer = 0;
        pulseCharge = 0; pulseAnim = 0;
        shakeTimer = 0; shakeX = 0; shakeY = 0; flashTimer = 0;
        scrollY = 0; deathCount = 0; score = 0;
        for (int i = 0; i < 16; ++i) said[i] = false;
        pBullets.clear(); eBullets.clear(); enemies.clear(); obstacles.clear();
        fornax.reset(); chorus.reset(); portcullis.reset(); pro.reset(); well.reset();
        escapeTimeLeft = ESCAPE_FRAMES; escapeSpawnTimer = 0;
    }

    // ---- query interface (Game integration) ----
    bool isFinished() const { return finished; }
    bool consumeAutoSaveRequest() { bool r = autoSaveRequest; autoSaveRequest = false; return r; }
    int  getPhase() const { return (int)phase; }

    // ---- QA-only helpers (not serialized; do not affect save/load) ----
    void debugGodMode(bool on) { godMode = on; }
    void debugSkipTo(int p) {
        if (p < INTRO || p > FINISHED) return;
        reset();
        phase = (Phase)p;
        px = 400; py = 520; hp = PLAYER_MAX_HP;
        if (phase == ZONE1) enterZone(1);
        else if (phase == ZONE2) { checkpoint = 1; enterZone(2); }
        else if (phase == ZONE3) { checkpoint = 2; enterZone(3); }
        else if (phase == BOSS1) startFornax();
        else if (phase == BOSS2) { checkpoint = 1; startChorus(); }
        else if (phase == BOSS3) { checkpoint = 2; startPortcullis(); }
        else if (phase == PROLIFERATRIX) { checkpoint = 3; startPro(); }
        else if (phase == WELL) { checkpoint = 3; startWell(); }
        else if (phase == RESCUE) { checkpoint = 3; phase = RESCUE; phaseTimer = 0; }
        else if (phase == ESCAPE) { checkpoint = 3; startEscape(); }
        else if (phase == FINISHED) { finished = true; }
    }
    void debugWin() { finished = true; phase = FINISHED; }
    // QA：读取 / 注入顶层冲击白闪计时（环破 =20、井壳碎裂 =40、FINISHED =60；不入档、不改玩法）。
    int  debugFlashTimer() const { return flashTimer; }
    void debugSetFlashTimer(int v) { flashTimer = v < 0 ? 0 : v; }
    // QA：读取 / 注入震动位移（不入档、不改玩法）。
    int  debugShakeX() const { return shakeX; }
    int  debugShakeY() const { return shakeY; }
    void debugSetShakeTimer(int v) { shakeTimer = v < 0 ? 0 : v; }
    // QA：有效白闪 alpha（与 drawScreenFx/drawWell/drawRescue/drawFinalFlash 同一公式）
    int  debugEffFlashAlpha(int a) const { return effFlashAlpha(a); }
    // 无障碍：REDUCE SHAKE / REDUCE FLASH（运行态，不入档；由 Game::applyAccessibility 调用）。
    // 默认 OFF 时所有绘制/更新逐字节不变；开启后震屏位移归零、白闪 alpha 压到 35%（保留节拍）。
    void setFxAccessibility(bool reduceShake, bool reduceFlash) {
        reduceShakeFlag = reduceShake;
        reduceFlashFlag = reduceFlash;
    }
    bool isReduceShake() const { return reduceShakeFlag; }
    bool isReduceFlash() const { return reduceFlashFlag; }

    // ==============================================================
    // update — module-internal logic only. Does NOT call dlg.update /
    // pm.update / ft.update (Game owns those).
    // ==============================================================
    void update(const Uint8* keys, AudioEngine& audio, ParticleManager& pm,
                DialogueSystem& dlg, FloatingTextManager& ft) {
        frame++;
        if (phase == FINISHED) return;

        // screen shake (randomized here; stored so draw() stays deterministic)
        if (shakeTimer > 0) { shakeTimer--; shakeX = (rand() % 7) - 3; shakeY = (rand() % 7) - 3; }
        else { shakeX = 0; shakeY = 0; }
        // 无障碍：减少震动只清位移（shakeTimer 衰减与 rand() 消耗保持不变 → 节奏/RNG 序列不变）
        if (reduceShakeFlag) { shakeX = 0; shakeY = 0; }
        if (flashTimer > 0) flashTimer--;
        if (invuln > 0) invuln--;
        if (pulseAnim > 0) pulseAnim++;
        ambientParticles(pm);

        switch (phase) {
        case INTRO:          updateIntro(audio, dlg); break;
        case ZONE1:
        case ZONE2:
        case ZONE3:          stepPlayable(keys, audio, pm, ft);
                             updateZonePhase(audio, pm, dlg, ft); break;
        case BOSS1:          stepPlayable(keys, audio, pm, ft); updateFornax(audio, pm, ft, dlg); break;
        case BOSS2:          stepPlayable(keys, audio, pm, ft); updateChorus(audio, pm, ft, dlg); break;
        case BOSS3:          stepPlayable(keys, audio, pm, ft); updatePortcullis(audio, pm, ft, dlg); break;
        case CP1:
        case CP2:
        case CP3:            updateCheckpoint(dlg, ft); break;
        case PROLIFERATRIX:  stepPlayable(keys, audio, pm, ft); updatePro(audio, pm, ft, dlg); break;
        case WELL:           stepPlayable(keys, audio, pm, ft); updateWell(audio, pm, ft, dlg); break;
        case RESCUE:         updateRescue(audio, dlg); break;
        case ESCAPE:         stepPlayable(keys, audio, pm, ft); updateEscape(audio, pm, ft, dlg); break;
        default: break;
        }
    }

    // ==============================================================
    // visit — full mutable state, fixed order (byte order = save order)
    // ==============================================================
    template <class Ar> void visit(Ar& ar) {
        ar.ioEnum(phase);
        ar.ioNum(frame); ar.ioNum(phaseTimer); ar.ioNum(checkpoint);
        ar.ioBool(autoSaveRequest); ar.ioBool(finished);
        ar.ioNum(px); ar.ioNum(py); ar.ioNum(hp);
        ar.ioNum(invuln); ar.ioNum(fireTimer);
        ar.ioNum(pulseCharge); ar.ioNum(pulseAnim);
        ar.ioNum(shakeTimer); ar.ioNum(shakeX); ar.ioNum(shakeY);
        ar.ioNum(flashTimer); ar.ioNum(scrollY);
        ar.ioNum(deathCount); ar.ioNum(score);
        for (int i = 0; i < 16; ++i) ar.ioBool(said[i]);
        ar.ioVecObj(pBullets);
        ar.ioVecObj(eBullets);
        ar.ioVecObj(enemies);
        ar.ioVecObj(obstacles);
        ar.ioObj(fornax);
        ar.ioObj(chorus);
        ar.ioObj(portcullis);
        ar.ioObj(pro);
        ar.ioObj(well);
        ar.ioNum(escapeTimeLeft);
        ar.ioNum(escapeSpawnTimer);
    }

    // ==============================================================
    // draw — const, deterministic, may be called repeatedly
    // ==============================================================
    void draw(SDL_Renderer* r, const Font& font) const {
        if (!r) return;

        drawBackground(r);

        if (phase == RESCUE) { drawRescue(r); drawScreenFx(r); drawHUD(r, font); return; }

        drawWingmen(r);
        drawEnemies(r);
        drawBoss(r);
        drawObstacles(r);
        drawBullets(r);
        drawPlayer(r);

        if (phase == ESCAPE) drawExitGlow(r);
        if (phase == FINISHED) drawFinalFlash(r);

        drawScreenFx(r);
        drawHUD(r, font);
    }

private:
    // ---------------- serialized state ----------------
    Phase phase;
    int frame;
    int phaseTimer;
    int checkpoint;
    bool autoSaveRequest;
    bool finished;
    double px, py;
    double hp;
    int invuln;
    int fireTimer;
    int pulseCharge;
    int pulseAnim;
    int shakeTimer, shakeX, shakeY;
    int flashTimer;
    double scrollY;
    int deathCount;
    int score;
    bool said[16];
    std::vector<ch4::Bullet> pBullets;
    std::vector<ch4::Bullet> eBullets;
    std::vector<ch4::Enemy> enemies;
    std::vector<ch4::Obstacle> obstacles;
    ch4::FornaxBoss fornax;
    ch4::ChorusBoss chorus;
    ch4::PortcullisBoss portcullis;
    ch4::ProliferatrixBoss pro;
    ch4::WellBoss well;
    int escapeTimeLeft;
    int escapeSpawnTimer;

    // ---------------- non-serialized (QA only) ----------------
    bool godMode;
    bool reduceShakeFlag;   // 无障碍：减少震动（运行态，不入档）
    bool reduceFlashFlag;   // 无障碍：减少闪屏（运行态，不入档）

    // line-slot indices for one-shot dialogue flags
    enum { L_INTRO = 0, L_ZONE1, L_FORNAX, L_CHORUS, L_PORTCULLIS, L_PRO,
           L_PRO_ESCAPE, L_WELL, L_WELL_SEAM, L_RESCUE, L_ESCAPE, L_ESCAPE_END };

    // ==============================================================
    // helpers
    // ==============================================================
    bool lineGate(int slot, DialogueSystem& dlg) {
        if (slot < 0 || slot >= 16) return false;
        if (said[slot]) return false;
        if (dlg.isActive()) return false;
        said[slot] = true;
        return true;
    }

    void goTo(Phase p) { phase = p; phaseTimer = 0; }

    bool playable() const {
        return phase == ZONE1 || phase == BOSS1 || phase == CP1 ||
               phase == ZONE2 || phase == BOSS2 || phase == CP2 ||
               phase == ZONE3 || phase == BOSS3 || phase == CP3 ||
               phase == PROLIFERATRIX || phase == WELL || phase == ESCAPE;
    }

    // Background/environment theme keyed purely off `phase` (already serialized).
    // No new state — safe for visit byte-identical round trips.
    int theme() const {
        switch (phase) {
        case ZONE2: case BOSS2: case CP2: return 1;  // church
        case ZONE3: case BOSS3: case CP3: return 2;  // core gate
        case PROLIFERATRIX: case WELL: return 3;     // core well
        case RESCUE: case ESCAPE: return 4;          // collapse
        case FINISHED: return 5;
        default: return 0;                            // throat
        }
    }

    // Ambient atmosphere particles (background life). Uses deterministic hash01
    // instead of rand() so the gameplay RNG stream is completely untouched.
    void ambientParticles(ParticleManager& pm) {
        if (frame % 4 != 0) return;
        double fx = ch4::hash01(frame * 7);
        double fy = ch4::hash01(frame * 13);
        int th = theme();
        if (th == 0) {
            pm.spawnRedParticle(20 + fx * 760, WIN_HEIGHT + 6, (fy - 0.5) * 0.6, -(1.0 + fy * 2.5), 26);
        } else if (th == 1) {
            pm.spawnWhiteParticle(20 + fx * 760, WIN_HEIGHT + 6, 0, -(0.7 + fy * 0.6), 34);
        } else if (th == 2) {
            pm.spawnGoldParticle(20 + fx * 760, -6, 0, 0.9 + fy * 0.8, 24);
        } else if (th == 3) {
            pm.spawnWhiteParticle(20 + fx * 760, fy * 600, 0, 0.2, 40);
        } else if (th == 4) {
            pm.spawnRedParticle(20 + fx * 760, -6, (fy - 0.5) * 1.4, 1.8 + fy * 2.4, 26);
        }
    }

    static double enemyRadius(int type) {
        switch (type) {
        case 0: return 12; case 1: return 16; case 2: return 20;
        case 3: return 14; case 4: return 10; case 5: return 12;
        }
        return 12;
    }

    // ---------------- spawning ----------------
    void spawnEnemyBullet(double x, double y, double vx, double vy, int r, int g, int b, int size) {
        ch4::Bullet bl;
        bl.x = x; bl.y = y; bl.vx = vx; bl.vy = vy;
        bl.r = r; bl.g = g; bl.b = b; bl.size = size;
        bl.enemy = true; bl.active = true;
        eBullets.push_back(bl);
    }

    void spawnPlayerBullets(AudioEngine& audio) {
        ch4::Bullet b;
        b.x = px - 6; b.y = py - 20; b.vx = 0; b.vy = -11;
        b.r = 150; b.g = 220; b.b = 255; b.size = 3; b.enemy = false; b.active = true;
        pBullets.push_back(b);
        b.x = px + 6;
        pBullets.push_back(b);
        audio.sndShoot();
    }

    void spawnZoneWave(int z) {
        int n = 2 + (rand() % 3);
        for (int i = 0; i < n; ++i) {
            ch4::Enemy e;
            e.active = true; e.entering = true; e.flash = 0;
            e.phase = (rand() % 628) / 100.0;
            e.baseX = 60 + rand() % 680;
            e.baseY = 60 + rand() % 130;
            e.x = e.baseX; e.y = -30;
            e.vx = 0; e.vy = 0;
            e.fireAngle = 0;
            if (z == 1)      e.type = (rand() % 2 == 0) ? 0 : 1;
            else if (z == 2) e.type = (rand() % 2 == 0) ? 3 : 0;
            else             e.type = (rand() % 2 == 0) ? 2 : 4;
            e.hp = (e.type == 0) ? 3 : (e.type == 1 ? 4 : (e.type == 2 ? 6 : (e.type == 3 ? 4 : 3)));
            e.maxHp = e.hp;
            e.fireInterval = 60 + rand() % 60;
            e.fireTimer = 30 + rand() % 40;
            enemies.push_back(e);
        }
    }

    void enemyFire(ch4::Enemy& e, AudioEngine& audio) {
        if (e.type == 5) return;
        if (e.type == 0) {
            ch4::V2 d = ch4::norm(ch4::V2(px - e.x, py - e.y));
            spawnEnemyBullet(e.x, e.y, d.x * 2.6, d.y * 2.6, 255, 90, 90, 4);
        } else if (e.type == 1) {
            for (int k = -1; k <= 1; ++k) {
                double a = std::atan2(py - e.y, px - e.x) + k * 0.35;
                spawnEnemyBullet(e.x, e.y, std::cos(a) * 2.2, std::sin(a) * 2.2, 255, 160, 60, 4);
            }
        } else if (e.type == 2) {
            ch4::V2 d = ch4::norm(ch4::V2(px - e.x, py - e.y));
            spawnEnemyBullet(e.x, e.y, d.x * 2.8, d.y * 2.8, 200, 60, 60, 5);
            spawnEnemyBullet(e.x, e.y, d.x * 2.0, d.y * 2.0, 200, 60, 60, 5);
        } else if (e.type == 3) {
            int total = 14;
            int gapStart = (int)(ch4::hash01((int)(e.phase * 100)) * total);
            for (int i = 0; i < total; ++i) {
                if (i == gapStart || i == (gapStart + 1) % total) continue;
                double a = i * 2 * ch4::PI / total;
                spawnEnemyBullet(e.x, e.y, std::cos(a) * 2.0, std::sin(a) * 2.0, 120, 220, 255, 4);
            }
        } else if (e.type == 4) {
            ch4::V2 d = ch4::norm(ch4::V2(px - e.x, py - e.y));
            spawnEnemyBullet(e.x, e.y, d.x * 3.2, d.y * 3.2, 255, 80, 80, 3);
        }
        audio.sndEnemyShoot();
    }

    // ---------------- player ----------------
    void updatePlayer(const Uint8* keys, AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        if (!playable()) return;
        double dx = 0, dy = 0;
        if (keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A]) dx -= 1;
        if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) dx += 1;
        if (keys[SDL_SCANCODE_UP]    || keys[SDL_SCANCODE_W]) dy -= 1;
        if (keys[SDL_SCANCODE_DOWN]  || keys[SDL_SCANCODE_S]) dy += 1;
        double sp = (phase == ESCAPE) ? 6.0 : 5.0;
        if (dx || dy) { double l = std::sqrt(dx * dx + dy * dy); px += dx / l * sp; py += dy / l * sp; }
        px = ch4::clampd(px, 24, 776);
        double minY = (phase == ESCAPE) ? 120 : 360;
        py = ch4::clampd(py, minY, 560);

        if (fireTimer > 0) fireTimer--;
        bool fire = keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_LCTRL];
        if (fire && fireTimer <= 0) { fireTimer = FIRE_INTERVAL; spawnPlayerBullets(audio); }

        if (pulseCharge < PULSE_MAX) pulseCharge++;
        bool shift = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
        if (shift && pulseCharge >= PULSE_MAX && pulseAnim <= 0) {
            pulseCharge = 0; pulseAnim = 1;
            audio.sndShockwave();
            for (auto& b : eBullets) {
                if (!b.active || !b.enemy) continue;
                double ddx = b.x - px, ddy = b.y - py;
                if (ddx * ddx + ddy * ddy <= 200.0 * 200.0) b.active = false;
            }
            for (auto& e : enemies) {
                if (!e.active) continue;
                if (ch4::circleHit(px, py, 200, e.x, e.y, 10)) {
                    e.hp -= 2; e.flash = 6;
                    if (e.hp <= 0) killEnemy(e, pm, audio, ft);
                }
            }
        }
        (void)pm;
    }

    void updatePlayerBullets() {
        for (auto& b : pBullets) {
            if (!b.active) continue;
            b.x += b.vx; b.y += b.vy;
            if (b.y < -20 || b.x < -20 || b.x > 820) b.active = false;
        }
        pBullets.erase(std::remove_if(pBullets.begin(), pBullets.end(),
            [](const ch4::Bullet& b) { return !b.active; }), pBullets.end());
    }

    void updateEnemies(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        (void)pm;
        for (auto& e : enemies) {
            if (!e.active) continue;
            if (e.flash > 0) e.flash--;
            if (e.entering) {
                e.y += 2.2;
                if (e.y >= e.baseY) { e.y = e.baseY; e.entering = false; }
                continue;
            }
            e.phase += 0.03;
            switch (e.type) {
            case 0: e.x = e.baseX + std::sin(e.phase) * 40; e.y += 0.4; break;
            case 1: e.x = e.baseX + std::sin(e.phase) * 70; e.y += 0.6; break;
            case 2: e.y += 0.5; break;
            case 3: e.x = e.baseX + std::sin(e.phase) * 80; e.y += 0.15; break;
            case 4: e.y += 1.2; e.x += std::sin(e.phase) * 3; break;
            case 5: e.y += 0.2; break;
            }
            if (e.y > 640 || e.y < -60 || e.x < -60 || e.x > 860) { e.active = false; continue; }
            if (e.fireTimer > 0) e.fireTimer--;
            if (e.fireTimer <= 0) { e.fireTimer = e.fireInterval; enemyFire(e, audio); }
            if (ch4::circleHit(e.x, e.y, enemyRadius(e.type), px, py, 10)) {
                damagePlayer(1, audio, ft);
                if (e.type != 5) e.active = false;
            }
        }
        enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
            [](const ch4::Enemy& e) { return !e.active; }), enemies.end());
    }

    void updateEnemyBullets(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        for (auto& b : eBullets) {
            if (!b.active) continue;
            b.x += b.vx; b.y += b.vy;
            if (b.y > 620 || b.y < -40 || b.x < -40 || b.x > 840) b.active = false;
            else if (ch4::circleHit(b.x, b.y, b.size, px, py, 10)) {
                b.active = false;
                damagePlayer(1, audio, ft);
            }
        }
        eBullets.erase(std::remove_if(eBullets.begin(), eBullets.end(),
            [](const ch4::Bullet& b) { return !b.active; }), eBullets.end());
        (void)pm;
    }

    void collideBulletsEnemies(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        for (auto& e : enemies) {
            if (!e.active || e.hp <= 0) continue;
            for (auto& b : pBullets) {
                if (!b.active || b.enemy) continue;
                if (ch4::circleHit(b.x, b.y, b.size, e.x, e.y, enemyRadius(e.type))) {
                    b.active = false;
                    e.hp--; e.flash = 6;
                    audio.sndHit();
                    pm.spawnWhiteParticle(b.x, b.y, 0, 0, 8);
                    if (e.hp <= 0) killEnemy(e, pm, audio, ft);
                    break;
                }
            }
        }
    }

    void killEnemy(ch4::Enemy& e, ParticleManager& pm, AudioEngine& audio, FloatingTextManager& ft) {
        e.active = false;
        pm.spawnExplosion(e.x, e.y, 10);
        audio.sndExplosionSmall();
        ft.spawn(e.x, e.y, "+1", 120, 240, 120);
        score += 100;
    }

    void damagePlayer(int dmg, AudioEngine& audio, FloatingTextManager& ft) {
        if (godMode) return;
        if (invuln > 0) return;
        hp -= dmg;
        invuln = INVULN_FRAMES;
        shakeTimer = 8;
        audio.sndPlayerHit();
        ft.spawn(px, py - 24, "HIT", 255, 90, 90);
        if (hp <= 0) { hp = 0; playerDeath(audio, ft); }
    }

    void playerDeath(AudioEngine& audio, FloatingTextManager& ft) {
        deathCount++;
        audio.sndExplosionBig();
        ft.spawn(px, py, "SIGNAL LOST", 255, 160, 160);
        int respawnPhase = (int)phase;
        hp = PLAYER_MAX_HP; invuln = INVULN_FRAMES;
        px = 400; py = 520;
        pBullets.clear(); eBullets.clear(); enemies.clear(); obstacles.clear();
        pulseCharge = 0; pulseAnim = 0;
        if (respawnPhase == ESCAPE) { startEscape(); }
        else if (respawnPhase == WELL || respawnPhase == RESCUE) { startWell(); }
        else {
            if (checkpoint >= 3) startPro();
            else if (checkpoint == 2) enterZone(3);
            else if (checkpoint == 1) enterZone(2);
            else enterZone(1);
        }
        ft.spawn(px, py - 20, "BEACON", 140, 255, 160);
    }

    // ---------------- phase entry ----------------
    void enterZone(int z) {
        phase = (z == 1 ? ZONE1 : (z == 2 ? ZONE2 : ZONE3));
        phaseTimer = 0;
        enemies.clear(); eBullets.clear(); pBullets.clear();
        scrollY = 0;
        spawnZoneWave(z);
    }

    void startFornax() {
        goTo(BOSS1); fornax.reset(); fornax.state = 1;
        enemies.clear(); eBullets.clear(); pBullets.clear();
    }
    void startChorus() {
        goTo(BOSS2); chorus.reset(); chorus.state = 1;
        enemies.clear(); eBullets.clear(); pBullets.clear();
    }
    void startPortcullis() {
        goTo(BOSS3); portcullis.reset(); portcullis.state = 1;
        enemies.clear(); eBullets.clear(); pBullets.clear();
    }
    void startPro() {
        goTo(PROLIFERATRIX); pro.reset(); pro.state = 1;
        enemies.clear(); eBullets.clear(); pBullets.clear();
    }
    void startWell() {
        goTo(WELL); well.reset();
        enemies.clear(); eBullets.clear(); pBullets.clear();
    }
    void startEscape() {
        goTo(ESCAPE);
        escapeTimeLeft = ESCAPE_FRAMES;
        escapeSpawnTimer = 0;
        obstacles.clear(); eBullets.clear(); enemies.clear();
        scrollY = 0;
    }

    // ---------------- phase updates ----------------
    void updateIntro(AudioEngine& audio, DialogueSystem& dlg) {
        phaseTimer++;
        py += (520 - py) * 0.05;
        if (py > 519) py = 520;
        if (lineGate(L_INTRO, dlg)) {
            dlg.queueDialogue("Vera", "Formation. Lance front, Kite mid, NightElf rear.");
            dlg.queueDialogue("Vera", "This is rescue, not revenge. Find Bryssa first.");
            dlg.queueDialogue("Nora", "So much has died here.");
            dlg.queueDialogue("Martha", "We don't stop. Not until she's out.");
            dlg.start();
        }
        (void)audio;
        if (phaseTimer >= INTRO_FRAMES) {
            enterZone(1);
            if (lineGate(L_ZONE1, dlg)) {
                dlg.queueDialogue("Nora", "The throat. Watch the walls.");
                dlg.start();
            }
        }
    }

    void stepPlayable(const Uint8* keys, AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        updatePlayer(keys, audio, pm, ft);
        updatePlayerBullets();
        updateEnemies(audio, pm, ft);
        updateEnemyBullets(audio, pm, ft);
        collideBulletsEnemies(audio, pm, ft);
    }

    void updateZonePhase(AudioEngine& audio, ParticleManager& pm, DialogueSystem& dlg, FloatingTextManager& ft) {
        phaseTimer++;
        scrollY += 1.5;
        if (phaseTimer % 90 == 0) spawnZoneWave(phase == ZONE1 ? 1 : (phase == ZONE2 ? 2 : 3));
        (void)pm; (void)dlg; (void)ft;
        if (phaseTimer >= ZONE_FRAMES) {
            if (phase == ZONE1) startFornax();
            else if (phase == ZONE2) startChorus();
            else startPortcullis();
            audio.sndBossEntrance();
        }
    }

    void reachCheckpoint(int n, AudioEngine& audio, FloatingTextManager& ft) {
        checkpoint = n;
        hp = PLAYER_MAX_HP;
        autoSaveRequest = true;
        eBullets.clear(); pBullets.clear(); enemies.clear();
        ft.spawn(400, 300, "CHECKPOINT REACHED", 140, 255, 160);
        audio.sndUpgradeComplete();
        goTo(n == 1 ? CP1 : (n == 2 ? CP2 : CP3));
    }

    void updateCheckpoint(DialogueSystem& dlg, FloatingTextManager& ft) {
        phaseTimer++;
        (void)dlg; (void)ft;
        if (phaseTimer >= CP_FRAMES) {
            if (checkpoint == 1) enterZone(2);
            else if (checkpoint == 2) enterZone(3);
            else startPro();
        }
    }

    // ---- Fornax ----
    void updateFornax(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft, DialogueSystem& dlg) {
        if (lineGate(L_FORNAX, dlg)) {
            dlg.queueDialogue("Nora", "Fornax. A furnace. It melts ships into paste.");
            dlg.queueDialogue("Nora", "Break the four cooling towers. Then the core.");
            dlg.start();
        }
        if (fornax.state == 2) {
            fornax.deathTimer++;
            pm.spawnExplosion(400, 140, (fornax.deathTimer % 8 == 0) ? 14 : 2);
            if (fornax.deathTimer >= 90) reachCheckpoint(1, audio, ft);
            return;
        }
        fornax.timer++;
        fornax.armAngle += 0.02;
        if (fornax.fireTimer > 0) fornax.fireTimer--;
        if (fornax.fireTimer <= 0) {
            fornax.fireTimer = 50;
            ch4::V2 d = ch4::norm(ch4::V2(px - 400, py - 140));
            spawnEnemyBullet(400, 140, d.x * 2.6, d.y * 2.6, 255, 120, 40, 5);
            spawnEnemyBullet(400, 140, d.x * 2.0, d.y * 2.0, 255, 80, 40, 4);
            double a = fornax.armAngle;
            spawnEnemyBullet(400, 140, std::cos(a) * 2.8, std::sin(a) * 2.8, 255, 180, 60, 5);
            spawnEnemyBullet(400, 140, std::cos(a + ch4::PI) * 2.8, std::sin(a + ch4::PI) * 2.8, 255, 180, 60, 5);
            audio.sndEnemyShoot();
        }
        for (auto& b : pBullets) {
            if (!b.active || b.enemy) continue;
            bool consumed = false;
            for (int i = 0; i < 4 && !consumed; ++i) {
                if (fornax.towerHp[i] <= 0) continue;
                double tx, ty; fornaxTowerPos(i, tx, ty);
                if (ch4::circleHit(b.x, b.y, b.size, tx, ty, 18)) {
                    b.active = false; consumed = true;
                    fornax.towerHp[i]--;
                    audio.sndBossHit();
                    pm.spawnExplosion(tx, ty, 4);
                    if (fornax.towerHp[i] <= 0) { audio.sndExplosionSmall(); pm.spawnExplosion(tx, ty, 12); }
                }
            }
            if (consumed) continue;
            if (fornax.coreExposed && ch4::circleHit(b.x, b.y, b.size, 400, 140, 36)) {
                b.active = false;
                fornax.coreHp--;
                audio.sndBossHit();
                pm.spawnExplosion(b.x, b.y, 3);
                if (fornax.coreHp <= 0) { fornax.coreHp = 0; fornax.state = 2; fornax.deathTimer = 0; audio.sndExplosionBig(); shakeTimer = 20; }
            }
        }
        if (!fornax.coreExposed && fornax.towersDown()) {
            fornax.coreExposed = true;
            audio.sndBossEnrage();
            ft.spawn(400, 110, "CORE EXPOSED", 255, 200, 80);
        }
    }
    void fornaxTowerPos(int i, double& tx, double& ty) const {
        switch (i) {
        case 0: tx = 336; ty = 114; break;
        case 1: tx = 464; ty = 114; break;
        case 2: tx = 336; ty = 166; break;
        default: tx = 464; ty = 166; break;
        }
    }

    // ---- Chorus ----
    void updateChorus(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft, DialogueSystem& dlg) {
        if (lineGate(L_CHORUS, dlg)) {
            dlg.queueDialogue("Chorus", "Welcome, friends of Number Seven. You're late.");
            dlg.queueDialogue("Martha", "Where is Bryssa?");
            dlg.queueDialogue("Chorus", "She doesn't want to see you. Don't come.");
            dlg.queueDialogue("Martha", "Bryssa calls me 21395. That's not her.");
            dlg.start();
        }
        if (chorus.state == 2) {
            chorus.deathTimer++;
            if (chorus.deathTimer >= 90) reachCheckpoint(2, audio, ft);
            return;
        }
        chorus.timer++;
        if (chorus.ringTimer > 0) chorus.ringTimer--;
        if (chorus.fireTimer > 0) chorus.fireTimer--;
        if (chorus.ringTimer <= 0) {
            chorus.ringTimer = 70;
            int total = 18;
            int gapStart = (int)(ch4::hash01(chorus.timer) * total);
            for (int i = 0; i < total; ++i) {
                if (i == gapStart || i == (gapStart + 1) % total || i == (gapStart + 2) % total) continue;
                double a = i * 2 * ch4::PI / total;
                spawnEnemyBullet(400, 200, std::cos(a) * 2.2, std::sin(a) * 2.2, 120, 220, 255, 4);
            }
            audio.sndEnemyShoot();
        }
        if (chorus.fireTimer <= 0) {
            chorus.fireTimer = 55;
            int alive = 0; for (int i = 0; i < 5; ++i) if (chorus.pipeHp[i] > 0) alive++;
            if (alive > 0) {
                int pi = chorus.timer % 5;
                double pxx = 250 + pi * 75;
                ch4::V2 d = ch4::norm(ch4::V2(px - pxx, py - 110));
                spawnEnemyBullet(pxx, 110, d.x * 2.4, d.y * 2.4, 140, 200, 255, 4);
                audio.sndEnemyShoot();
            }
        }
        for (auto& b : pBullets) {
            if (!b.active || b.enemy) continue;
            bool consumed = false;
            for (int i = 0; i < 5 && !consumed; ++i) {
                if (chorus.pipeHp[i] <= 0) continue;
                double pxx = 250 + i * 75;
                if (ch4::circleHit(b.x, b.y, b.size, pxx, 110, 15)) {
                    b.active = false; consumed = true;
                    chorus.pipeHp[i]--;
                    audio.sndBossHit();
                    pm.spawnExplosion(pxx, 110, 4);
                    if (chorus.pipeHp[i] <= 0) { audio.sndExplosionSmall(); pm.spawnExplosion(pxx, 110, 10); }
                }
            }
            if (consumed) continue;
            if (chorus.coreExposed && ch4::circleHit(b.x, b.y, b.size, 400, 200, 30)) {
                b.active = false;
                chorus.coreHp--;
                audio.sndBossHit();
                pm.spawnExplosion(b.x, b.y, 3);
                if (chorus.coreHp <= 0) { chorus.coreHp = 0; chorus.state = 2; chorus.deathTimer = 0; audio.sndExplosionBig(); shakeTimer = 20; }
            }
        }
        if (!chorus.coreExposed && chorus.pipesDown()) {
            chorus.coreExposed = true;
            audio.sndBossEnrage();
            ft.spawn(400, 170, "VOICE CUT", 140, 220, 255);
        }
    }

    // ---- Portcullis ----
    void updatePortcullis(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft, DialogueSystem& dlg) {
        if (lineGate(L_PORTCULLIS, dlg)) {
            dlg.queueDialogue("Portcullis", "Trespassers. Entry denied.");
            dlg.queueDialogue("Martha", "We're here for our friend.");
            dlg.queueDialogue("Portcullis", "No friends. Only assets.");
            dlg.queueDialogue("Vera", "Then watch an asset hit back.");
            dlg.start();
        }
        if (portcullis.state == 2) {
            portcullis.deathTimer++;
            if (portcullis.deathTimer >= 90) reachCheckpoint(3, audio, ft);
            return;
        }
        portcullis.timer++;
        portcullis.gridTimer = (portcullis.gridTimer + 1) % 240;
        if (portcullis.droneTimer > 0) portcullis.droneTimer--;
        if (portcullis.droneTimer <= 0) {
            portcullis.droneTimer = 160;
            ch4::Enemy e;
            e.active = true; e.entering = false; e.flash = 0;
            e.type = 4; e.x = 80 + rand() % 640; e.y = -20;
            e.baseX = e.x; e.baseY = 80; e.vx = 0; e.vy = 0;
            e.phase = 0; e.hp = 3; e.maxHp = 3;
            e.fireInterval = 70; e.fireTimer = 40; e.fireAngle = 0;
            enemies.push_back(e);
            audio.sndAlienWarp();
        }
        // grid laser damage (active half of the cycle)
        if (portcullis.gridTimer >= 120) {
            static const int gx[3] = {240, 480, 640};
            static const int gy[2] = {220, 360};
            bool inBeam = false;
            for (int i = 0; i < 3; ++i) if (std::abs(px - gx[i]) < 7) inBeam = true;
            for (int i = 0; i < 2; ++i) if (std::abs(py - gy[i]) < 7) inBeam = true;
            if (inBeam) damagePlayer(1, audio, ft);
        }
        for (auto& b : pBullets) {
            if (!b.active || b.enemy) continue;
            bool consumed = false;
            for (int i = 0; i < 3 && !consumed; ++i) {
                if (portcullis.chainHp[i] <= 0) continue;
                double cx, cy; portcullisChainPos(i, cx, cy);
                if (ch4::circleHit(b.x, b.y, b.size, cx, cy, 16)) {
                    b.active = false; consumed = true;
                    portcullis.chainHp[i]--;
                    audio.sndBossHit();
                    pm.spawnExplosion(cx, cy, 4);
                    if (portcullis.chainHp[i] <= 0) { audio.sndExplosionSmall(); pm.spawnExplosion(cx, cy, 10); }
                }
            }
            if (consumed) continue;
            if (portcullis.coreExposed && ch4::circleHit(b.x, b.y, b.size, 400, 180, 28)) {
                b.active = false;
                portcullis.coreHp--;
                audio.sndBossHit();
                pm.spawnExplosion(b.x, b.y, 3);
                if (portcullis.coreHp <= 0) { portcullis.coreHp = 0; portcullis.state = 2; portcullis.deathTimer = 0; audio.sndExplosionBig(); shakeTimer = 20; }
            }
        }
        if (!portcullis.coreExposed && portcullis.chainsDown()) {
            portcullis.coreExposed = true;
            audio.sndBossEnrage();
            ft.spawn(400, 150, "LOCK EXPOSED", 255, 220, 120);
        }
    }
    void portcullisChainPos(int i, double& cx, double& cy) const {
        switch (i) {
        case 0: cx = 220; cy = 150; break;
        case 1: cx = 580; cy = 150; break;
        default: cx = 400; cy = 250; break;
        }
    }

    // ---- Proliferatrix ----
    void updatePro(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft, DialogueSystem& dlg) {
        (void)ft;
        if (lineGate(L_PRO, dlg)) {
            dlg.queueDialogue("Proliferatrix", "You came. I waited a long time.");
            dlg.queueDialogue("Martha", "Give us Bryssa.");
            dlg.queueDialogue("Proliferatrix", "I need her. To be a mother.");
            dlg.queueDialogue("Martha", "You're not life. You're hunger.");
            dlg.queueDialogue("Proliferatrix", "I am many lives. I am what they add up to.");
            dlg.start();
        }
        if (pro.escaping) {
            pro.escapeTimer++;
            if (pro.escapeTimer >= 150) startWell();
            return;
        }
        pro.timer++;
        pro.spinAngle += 0.012;
        if (pro.ringTimer > 0) pro.ringTimer--;
        if (pro.tentacleTimer > 0) pro.tentacleTimer--;
        if (pro.spawnTimer > 0) pro.spawnTimer--;
        if (pro.ringTimer <= 0) {
            pro.ringTimer = 60;
            int total = 16;
            for (int i = 0; i < total; ++i) {
                double a = i * 2 * ch4::PI / total + pro.spinAngle;
                spawnEnemyBullet(400, 170, std::cos(a) * 2.0, std::sin(a) * 2.0, 255, 140, 200, 4);
            }
            audio.sndEnemyShoot();
        }
        if (pro.tentacleTimer <= 0) {
            pro.tentacleTimer = 90;
            ch4::V2 d = ch4::norm(ch4::V2(px - 400, py - 170));
            spawnEnemyBullet(400, 170, d.x * 3.0, d.y * 3.0, 255, 60, 120, 5);
            spawnEnemyBullet(400, 170, d.x * 2.4, d.y * 2.4, 255, 60, 120, 4);
            audio.sndEnemyShoot();
        }
        if (pro.spawnTimer <= 0) {
            pro.spawnTimer = 150;
            for (int k = 0; k < 2; ++k) {
                ch4::Enemy e;
                e.active = true; e.entering = false; e.flash = 0;
                e.type = 0; e.x = 200 + rand() % 400; e.y = -20;
                e.baseX = e.x; e.baseY = 60; e.vx = 0; e.vy = 0;
                e.phase = (rand() % 628) / 100.0; e.hp = 3; e.maxHp = 3;
                e.fireInterval = 90; e.fireTimer = 50; e.fireAngle = 0;
                enemies.push_back(e);
            }
        }
        for (auto& b : pBullets) {
            if (!b.active || b.enemy) continue;
            for (int i = 0; i < 3; ++i) {
                if (pro.dimpleHp[i] <= 0) continue;
                double dx, dy; proDimplePos(i, dx, dy);
                if (ch4::circleHit(b.x, b.y, b.size, dx, dy, 20)) {
                    b.active = false;
                    pro.dimpleHp[i]--;
                    audio.sndBossHit();
                    pm.spawnExplosion(dx, dy, 3);
                    break;
                }
            }
        }
        // escape at 1/3 hp
        if (!pro.escaping && pro.totalHp() <= pro.maxHp / 3) {
            pro.escaping = true; pro.escapeTimer = 0;
            eBullets.clear();
            audio.sndAlienEscape();
            if (lineGate(L_PRO_ESCAPE, dlg)) {
                dlg.queueDialogue("Proliferatrix", "You're too late. She is already part of me.");
                dlg.start();
            }
        }
    }
    void proDimplePos(int i, double& dx, double& dy) const {
        double a = (i == 0) ? -90.0 : (i == 1 ? 30.0 : 150.0);
        double rad = a * ch4::D2R;
        dx = 400 + 52 * std::cos(rad);
        dy = 170 + 52 * std::sin(rad);
    }

    // ---- Well shell ----
    void updateWell(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft, DialogueSystem& dlg) {
        if (lineGate(L_WELL, dlg)) {
            dlg.queueDialogue("Nora", "It's turning the well into a weapon!");
            dlg.queueDialogue("Nora", "Break the four tide rings. The seam will open.");
            dlg.start();
        }
        if (well.state == 2) {
            well.crackTimer++;
            well.flashTimer = (well.crackTimer < 60) ? 220 : 0;
            pm.spawnWhiteParticle(400 + (rand() % 80 - 40), 200 + (rand() % 60 - 30),
                                  (rand() % 5 - 2) * 0.4, (rand() % 5 - 2) * 0.4, 30);
            if (well.crackTimer == 1) { audio.sndCrystalCrush(); shakeTimer = 30; flashTimer = 40; }
            if (well.crackTimer >= 180) { phase = RESCUE; phaseTimer = 0; }
            return;
        }
        well.timer++;
        for (int i = 0; i < 4; ++i) if (well.ringAlive[i]) well.ringAngle[i] += 0.012;
        // rings fire
        if (well.timer % 45 == 0) {
            for (int i = 0; i < 4; ++i) {
                if (!well.ringAlive[i]) continue;
                double a = well.ringAngle[i] * ch4::D2R;
                double rx = 400 + 70 * std::cos(a);
                double ry = 200 + 70 * std::sin(a);
                ch4::V2 d = ch4::norm(ch4::V2(px - rx, py - ry));
                spawnEnemyBullet(rx, ry, d.x * 2.4, d.y * 2.4, 200, 230, 255, 4);
            }
            audio.sndEnemyShoot();
        }
        for (auto& b : pBullets) {
            if (!b.active || b.enemy) continue;
            if (well.state == 0) {
                bool consumed = false;
                for (int i = 0; i < 4 && !consumed; ++i) {
                    if (!well.ringAlive[i]) continue;
                    double a = well.ringAngle[i] * ch4::D2R;
                    double rx = 400 + 70 * std::cos(a);
                    double ry = 200 + 70 * std::sin(a);
                    if (ch4::circleHit(b.x, b.y, b.size, rx, ry, 16)) {
                        b.active = false; consumed = true;
                        well.ringHp[i]--;
                        audio.sndSphereCrystalHit();
                        pm.spawnExplosion(rx, ry, 4);
                        if (well.ringHp[i] <= 0) {
                            well.ringAlive[i] = false;
                            audio.sndExplosionSmall();
                            flashTimer = 20;
                            pm.spawnWhiteParticle(rx, ry, 0, 0, 40);
                            if (lineGate(L_WELL_SEAM, dlg)) {
                                dlg.queueDialogue("Bryssa", "I'm holding. Hit it.");
                                dlg.start();
                            }
                        }
                    }
                }
                if (consumed) continue;
                if (well.ringsDown()) { well.state = 1; well.seamOpen = true; audio.sndBossEnrage(); ft.spawn(400, 160, "THE SEAM", 200, 235, 255); }
            } else if (well.state == 1) {
                // seam core (self-repairs)
                if (ch4::circleHit(b.x, b.y, b.size, 400, 200, 30)) {
                    b.active = false;
                    well.seamHp--;
                    well.repairTimer = 0;
                    audio.sndBossHit();
                    pm.spawnExplosion(b.x, b.y, 3);
                    if (well.seamHp <= 0) { well.seamHp = 0; well.state = 2; well.crackTimer = 0; }
                }
            }
        }
        if (well.state == 1) {
            well.repairTimer++;
            if (well.repairTimer >= 180 && well.seamHp < well.seamMaxHp) { well.seamHp++; well.repairTimer = 0; }
        }
    }

    // ---- Rescue ----
    void updateRescue(AudioEngine& audio, DialogueSystem& dlg) {
        phaseTimer++;
        if (lineGate(L_RESCUE, dlg)) {
            dlg.queueDialogue("Bryssa", "...you came.");
            dlg.queueDialogue("Martha", "I'm not leaving her.");
            dlg.queueDialogue("Nora", "Self-destruct! Ninety seconds!");
            dlg.queueDialogue("Vera", "Go! Down, toward the throat!");
            dlg.start();
        }
        if (phaseTimer == 1) { audio.sndBaseDamage(); }
        if (phaseTimer % 60 == 0) audio.sndBaseDamage();
        if (phaseTimer >= RESCUE_FRAMES) startEscape();
    }

    // ---- Escape ----
    void updateEscape(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft, DialogueSystem& dlg) {
        phaseTimer++;
        escapeTimeLeft--;
        scrollY += 6.0;
        if (lineGate(L_ESCAPE, dlg)) {
            dlg.queueDialogue("Vera", "Just fly. Don't look back.");
            dlg.start();
        }
        if (escapeTimeLeft <= 180 && lineGate(L_ESCAPE_END, dlg)) {
            dlg.queueDialogue("Martha", "Do you trust me?");
            dlg.queueDialogue("Ally", "I do.");
            dlg.start();
        }
        // spawn debris
        if (escapeSpawnTimer > 0) escapeSpawnTimer--;
        if (escapeSpawnTimer <= 0) {
            escapeSpawnTimer = 28 + (rand() % 22);
            spawnObstacle();
        }
        for (auto& o : obstacles) {
            if (!o.active) continue;
            o.y += o.vy + 2.0;
            if (o.laserPhase < 100000) o.laserPhase++;
            if (o.y > 660) o.active = false;
            else if (ch4::circleHit(px, py, 12, o.x + o.w / 2, o.y + o.h / 2, (o.w + o.h) / 4.0)) {
                damagePlayer(1, audio, ft);
                o.active = false;
            }
        }
        obstacles.erase(std::remove_if(obstacles.begin(), obstacles.end(),
            [](const ch4::Obstacle& o) { return !o.active; }), obstacles.end());
        (void)pm;
        if (escapeTimeLeft <= 0) finish(audio, ft);
    }

    void spawnObstacle() {
        ch4::Obstacle o;
        o.active = true;
        o.kind = rand() % 3;
        o.y = -40 - rand() % 40;
        o.vy = 2.0 + (rand() % 30) / 10.0;
        o.laserPhase = 0;
        if (o.kind == 0) { o.w = 40 + rand() % 50; o.h = 26 + rand() % 20; o.x = rand() % 760; }
        else if (o.kind == 1) { o.w = 90 + rand() % 80; o.h = 16; o.x = rand() % 700; }
        else { o.w = 14; o.h = 120 + rand() % 80; o.x = rand() % 786; }
        obstacles.push_back(o);
    }

    void finish(AudioEngine& audio, FloatingTextManager& ft) {
        finished = true;
        phase = FINISHED;
        flashTimer = 60;
        audio.sndUpgradeComplete();
        ft.spawn(400, 300, "ESCAPED", 180, 255, 255);
    }

    // ==============================================================
    // drawing (const)
    //
    // 2026-12-26 art pass — visual-only restyle so Ch4 "THE NEST" sits in the
    // same "cold glass, quiet signal" universe as Ch1–Ch3 / the UI while keeping
    // its dark organic-horror identity:
    //   · deep ink / obsidian / navy fields, layered thin steel-cyan linework
    //   · controlled crimson-maroon flesh / hazards / enemy fire (no neon pink)
    //   · amber-gold reserved for weak points, targets, exit and restrained accents
    //   · violet for the well / void / egg sac / decoys
    //   · player ship, player shots and weak points are the highest-contrast reads
    // Geometry / hit positions / flash formulas / update() logic are unchanged.
    // ==============================================================

    void drawBackground(SDL_Renderer* r) const {
        if (phase == RESCUE) return;   // drawRescue paints its own collapsing chamber
        int th = theme();
        ch4::Col top = ch4::C_INK, bot = ch4::C_NAVY;
        switch (th) {
        case 0: top = ch4::Col{9, 5, 9};   bot = ch4::Col{28, 10, 15}; break;   // throat: maroon-obsidian
        case 1: top = ch4::Col{7, 10, 20}; bot = ch4::Col{16, 23, 40}; break;   // church: cold navy
        case 2: top = ch4::Col{6, 7, 11};  bot = ch4::Col{16, 15, 22}; break;   // gate: gunmetal
        case 3: top = ch4::Col{4, 5, 11};  bot = ch4::Col{10, 11, 24}; break;   // well: void violet-navy
        case 4: top = ch4::Col{11, 6, 9};  bot = ch4::Col{26, 10, 13}; break;   // collapse
        default: top = ch4::Col{6, 10, 18}; bot = ch4::Col{13, 19, 32}; break;  // escaped: open space
        }
        ch4::vGradient(r, top, bot, 14);

        ArtFX::BlendGuard guard(r);
        int sc = (int)scrollY;
        int offFar  = (sc / 3) % 200;
        int offMid  = (sc / 2) % 160;
        int offNear = sc % 120;

        if (th == 0)      drawThroatLayers(r, offFar, offMid, offNear);
        else if (th == 1) drawChurchLayers(r, offFar, offMid, offNear);
        else if (th == 2) drawGateLayers(r, offFar, offMid, offNear);
        else if (th == 3) drawWellLayers(r, offFar);
        else if (th == 4) drawEscapeLayers(r, offFar, offNear);
        else              drawFinishedLayers(r);
    }

    // ---- throat: obsidian/maroon organic cavity, rib arches, steel pipes, sparse amber lamps ----
    void drawThroatLayers(SDL_Renderer* r, int offFar, int offMid, int offNear) const {
        // 1) deep maw glow from above (restrained; the throat leads up into the nest)
        for (int k = 0; k < 3; ++k) {
            ch4::discN(r, 400, -30 + offFar * 0.35, 280.0 - k * 62.0, ch4::Col{128, 32, 38}, 5 + k * 4, 28);
        }
        // 2) central depth shaft: the cavity narrows toward the top, keeps the firing lane calm
        {
            SDL_Point shaft[4] = {{232, -10}, {568, -10}, {684, 620}, {116, 620}};
            ch4::polyA(r, shaft, 4, ch4::Col{8, 5, 8}, 120);
            ch4::lineA(r, 232, -10, 116, 620, ch4::Col{82, 26, 34}, 70);
            ch4::lineA(r, 568, -10, 684, 620, ch4::Col{82, 26, 34}, 70);
            ch4::lineA(r, 246, -10, 136, 620, ch4::Col{150, 62, 66}, 32);
            ch4::lineA(r, 554, -10, 664, 620, ch4::Col{150, 62, 66}, 32);
        }
        // 3) obsidian flesh walls: layered dark lobes hugging the edges
        for (int side = 0; side < 2; ++side) {
            int dir = side == 0 ? 1 : -1;
            int edge = side == 0 ? 0 : WIN_WIDTH;
            for (int k = 0; k < 7; ++k) {
                int y = -offMid + k * 96 - 30;
                double wob = 8.0 * std::sin((y + offFar) * 0.021 + k * 1.7);
                int reach = 62 + (int)wob + (k % 2) * 14;
                SDL_Point p[6] = {
                    {edge, y - 34},
                    {edge + dir * (reach - 26), y - 40},
                    {edge + dir * reach, y - 6},
                    {edge + dir * (reach - 12), y + 34},
                    {edge + dir * (reach - 44), y + 46},
                    {edge, y + 54}
                };
                ch4::polyA(r, p, 6, ch4::Col{34, 12, 17}, 235);
                ch4::lineA(r, p[2].x, p[2].y, p[3].x, p[3].y, ch4::Col{122, 50, 54}, 120);
                ch4::lineA(r, p[1].x, p[1].y, p[2].x, p[2].y, ch4::Col{150, 68, 66}, 70);
            }
        }
        // 4) rib arches (dim bone/rose ribs curving across both walls)
        for (int k = 0; k < 8; ++k) {
            int y = -offFar + k * 84 - 20;
            int reach = (k % 2) ? 132 : 108;
            for (int side = 0; side < 2; ++side) {
                int dir = side == 0 ? 1 : -1;
                int edge = side == 0 ? 0 : WIN_WIDTH;
                SDL_Point rib[6] = {
                    {edge, y + 16},
                    {edge + dir * (reach * 38 / 100), y + 6},
                    {edge + dir * (reach * 76 / 100), y - 12},
                    {edge + dir * reach, y - 26},
                    {edge + dir * (reach * 74 / 100), y - 8},
                    {edge + dir * (reach * 34 / 100), y + 20}
                };
                ch4::polyA(r, rib, 6, ch4::Col{52, 18, 23}, 240);
                ch4::lineA(r, rib[0].x, rib[0].y, rib[1].x, rib[1].y, ch4::Col{116, 52, 54}, 110);
                ch4::lineA(r, rib[1].x, rib[1].y, rib[2].x, rib[2].y, ch4::Col{154, 80, 74}, 130);
                ch4::lineA(r, rib[2].x, rib[2].y, rib[3].x, rib[3].y, ch4::Col{186, 116, 102}, 120);
                ch4::lineA(r, rib[4].x, rib[4].y, rib[5].x, rib[5].y, ch4::Col{24, 8, 11}, 160);
            }
        }
        // 5) thin steel pipes grafted onto the flesh + sparse amber hazard lamps
        for (int side = 0; side < 2; ++side) {
            int x = side == 0 ? 104 : 696;
            ch4::lineA(r, x, 0, x, WIN_HEIGHT, ch4::Col{46, 56, 68}, 220);
            ch4::lineA(r, x + 2, 0, x + 2, WIN_HEIGHT, ch4::Col{118, 138, 156}, 120);
            ch4::lineA(r, x - 2, 0, x - 2, WIN_HEIGHT, ch4::Col{14, 16, 20}, 180);
            for (int k = 0; k < 5; ++k) {   // pipe clamps scrolling
                int y = -offNear + k * 140 + 30;
                ch4::rectA(r, x - 5, y, 14, 7, ch4::Col{58, 70, 84}, 230);
                ch4::lineA(r, x - 5, y, x + 8, y, ch4::Col{146, 168, 186}, 120);
                ch4::dotA(r, x + 1, y + 3, ch4::Col{196, 214, 228}, 170);
            }
            for (int k = 0; k < 2; ++k) {   // sparse amber hazard lamps
                int ly = -offMid + k * 300 + 128;
                int lx = side == 0 ? 70 : 730;
                int pulse = 130 + ((frame / 14 + k * 3) % 4) * 18;
                ch4::glowDisc(r, lx, ly, 13, ch4::C_AMBER, 26 + (pulse - 130) / 2, 2);
                ch4::rectA(r, lx - 3, ly - 3, 6, 6, ch4::Col{58, 44, 24}, 255);
                ch4::rectA(r, lx - 2, ly - 2, 4, 4, ch4::C_AMBER, pulse);
                ch4::dotA(r, lx, ly - 1, ch4::C_AMBER_HI, 230);
            }
        }
        // 6) near-layer fibrous strands (fast parallax)
        for (int side = 0; side < 2; ++side) {
            int dir = side == 0 ? 1 : -1;
            int edge = side == 0 ? 0 : WIN_WIDTH;
            for (int k = 0; k < 4; ++k) {
                int y = -offNear + k * 160 + 24;
                int x0 = edge + dir * (16 + k * 4);
                int x1 = edge + dir * (74 + k * 6);
                int x2 = edge + dir * (52 + k * 5);
                ch4::lineA(r, x0, y, x1, y + 16, ch4::Col{94, 34, 40}, 150);
                ch4::lineA(r, x0, y + 9, x2, y + 24, ch4::Col{64, 22, 28}, 160);
            }
        }
        // 7) drifting embers (sparse; deterministic via hash01, no rand)
        for (int i = 0; i < 12; ++i) {
            double px = 40 + ch4::hash01(i * 37 + 3) * 720;
            double sp = 0.5 + ch4::hash01(i * 53 + 7) * 0.8;
            double py = std::fmod(ch4::hash01(i * 71 + 11) * 660.0 - frame * sp * 0.9, 660.0);
            if (py < 0) py += 660.0;
            py -= 30;
            int aa = 40 + (int)(ch4::hash01(i * 23 + 5) * 90);
            ch4::Col ec = (i % 3 == 0) ? ch4::C_AMBER : ch4::Col{214, 96, 76};
            ch4::rectA(r, (int)px, (int)py, 2, 2, ec, aa);
            if (i % 4 == 0) ch4::dotA(r, (int)px + 1, (int)py - 1, ch4::C_AMBER_HI, aa + 40);
        }
    }

    // ---- church: cold gothic nave, slender columns, muted cyan/violet glass, sparse dust ----
    void drawChurchLayers(SDL_Renderer* r, int offFar, int offMid, int offNear) const {
        // 1) far pointed vault arches scrolling slowly (thin steel double line)
        for (int k = 0; k < 3; ++k) {
            int baseY = -offFar + k * 250 + 40;
            if (baseY < -220 || baseY > WIN_HEIGHT + 120) continue;
            int springY = baseY + 26;
            int apexY = baseY - 88;
            for (int pass = 0; pass < 2; ++pass) {
                int inset = pass * 10;
                ch4::Col ac = pass == 0 ? ch4::Col{74, 98, 130} : ch4::Col{50, 68, 96};
                int aa = pass == 0 ? 88 : 60;
                int lx = 26 + inset;
                int py = springY;
                int plx = lx, prx = WIN_WIDTH - lx;
                for (int s = 1; s <= 14; ++s) {
                    double t = (double)s / 14.0;
                    int xx = (int)(lx + (400 - lx) * t);
                    int yy = (int)(springY + (apexY + inset - springY) * std::pow(t, 1.7));
                    ch4::lineA(r, plx, py, xx, yy, ac, aa);
                    ch4::lineA(r, prx, py, WIN_WIDTH - xx, yy, ac, aa);
                    plx = xx; prx = WIN_WIDTH - xx; py = yy;
                }
            }
            // keystone at the apex
            ch4::rectA(r, 395, apexY - 8, 10, 14, ch4::Col{40, 52, 72}, 220);
            ch4::lineA(r, 395, apexY - 8, 405, apexY - 8, ch4::Col{116, 140, 170}, 150);
        }
        // 2) rose windows (muted cyan / violet glass, thin tracery; far layer)
        for (int k = 0; k < 2; ++k) {
            int wy = -offFar + k * 420 + 210;
            if (wy < -130 || wy > WIN_HEIGHT + 130) continue;
            int wx = 400, wr = 86;
            ch4::glowDisc(r, wx, wy, wr + 18, ch4::Col{70, 120, 150}, 20, 3);
            ch4::discN(r, wx, wy, wr, ch4::Col{12, 19, 34}, 96, 32);
            // eight stained-glass petals (alternating muted cyan / violet)
            for (int i = 0; i < 8; ++i) {
                double a = i * ch4::PI / 4.0 + 0.393;
                double ca = std::cos(a), sa = std::sin(a);
                double px = -sa, py = ca;   // perpendicular
                double r0 = wr * 0.26, r1 = wr * 0.58, r2 = wr * 0.90;
                double wHalf = wr * 0.115;
                SDL_Point pet[6] = {
                    {(int)std::lround(wx + ca * r0), (int)std::lround(wy + sa * r0)},
                    {(int)std::lround(wx + ca * r1 + px * wHalf), (int)std::lround(wy + sa * r1 + py * wHalf)},
                    {(int)std::lround(wx + ca * r2), (int)std::lround(wy + sa * r2)},
                    {(int)std::lround(wx + ca * r1 - px * wHalf), (int)std::lround(wy + sa * r1 - py * wHalf)},
                    {(int)std::lround(wx + ca * r0), (int)std::lround(wy + sa * r0)},
                    {(int)std::lround(wx + ca * r0), (int)std::lround(wy + sa * r0)}
                };
                ch4::Col gc = (i % 2 == 0) ? ch4::Col{84, 168, 196} : ch4::Col{122, 104, 190};
                ch4::polyA(r, pet, 4, gc, 74);
                ch4::lineA(r, pet[1].x, pet[1].y, pet[2].x, pet[2].y, ch4::Col{158, 186, 212}, 130);
                ch4::lineA(r, pet[3].x, pet[3].y, pet[2].x, pet[2].y, ch4::Col{134, 160, 186}, 120);
                ch4::lineA(r, (pet[0].x + pet[2].x) / 2, (pet[0].y + pet[2].y) / 2, pet[2].x, pet[2].y,
                           ch4::Col{206, 228, 240}, 80);
            }
            // tracery rings + outer ticks
            ch4::ringA(r, wx, wy, wr, ch4::Col{112, 140, 172}, 150, 40);
            ch4::ringA(r, wx, wy, wr - 7, ch4::Col{64, 86, 114}, 130, 36);
            ch4::ringA(r, wx, wy, wr * 0.36, ch4::Col{104, 130, 160}, 110, 26);
            for (int i = 0; i < 16; ++i) {
                double a = i * ch4::PI / 8.0;
                ch4::lineA(r, wx + (wr - 3) * std::cos(a), wy + (wr - 3) * std::sin(a),
                           wx + (wr + 5) * std::cos(a), wy + (wr + 5) * std::sin(a), ch4::Col{96, 120, 150}, 100);
            }
            // central boss
            ch4::discN(r, wx, wy, 13, ch4::Col{38, 54, 74}, 200, 18);
            ch4::ringA(r, wx, wy, 13, ch4::Col{146, 174, 200}, 150, 18);
            ch4::discN(r, wx, wy, 6, ch4::Col{206, 228, 240}, 150, 12);
        }
        // 3) slender fluted columns (far pair + mid pair), replacing blocky slabs
        for (int side = 0; side < 2; ++side) {
            for (int layer = 0; layer < 2; ++layer) {
                int cx = side == 0 ? (layer == 0 ? 26 : 82) : (layer == 0 ? 774 : 718);
                int w = layer == 0 ? 10 : 16;
                int cxp = cx - w / 2;
                ch4::rectA(r, cxp, 0, w, WIN_HEIGHT, layer == 0 ? ch4::Col{12, 17, 29} : ch4::Col{24, 33, 51}, 255);
                ch4::lineA(r, cxp + 1, 0, cxp + 1, WIN_HEIGHT, ch4::Col{68, 90, 116}, layer == 0 ? 90 : 140);
                ch4::lineA(r, cxp + w - 2, 0, cxp + w - 2, WIN_HEIGHT, ch4::Col{44, 60, 84}, layer == 0 ? 100 : 150);
                ch4::lineA(r, cxp + w / 2, 0, cxp + w / 2, WIN_HEIGHT, ch4::Col{92, 116, 142}, layer == 0 ? 60 : 100);
            }
        }
        // splayed capitals scrolling on the near columns
        for (int k = 0; k < 3; ++k) {
            int y = -offMid + k * 210 + 40;
            for (int side = 0; side < 2; ++side) {
                int cx = side == 0 ? 82 : 718;
                ch4::lineA(r, cx - 4, y, cx - 16, y - 10, ch4::Col{112, 136, 162}, 130);
                ch4::lineA(r, cx + 4, y, cx + 16, y - 10, ch4::Col{112, 136, 162}, 130);
                ch4::lineA(r, cx - 16, y - 10, cx + 16, y - 10, ch4::Col{138, 162, 186}, 140);
                ch4::rectA(r, cx - 13, y - 10, 26, 5, ch4::Col{48, 62, 84}, 230);
                ch4::rectA(r, cx - 11, y - 9, 22, 2, ch4::Col{152, 176, 200}, 110);
            }
        }
        // 4) stained-glass light shafts (cold, low alpha, restrained)
        for (int k = 0; k < 4; ++k) {
            int x0 = 144 + k * 152;
            ch4::Col sc = (k % 2 == 0) ? ch4::Col{92, 176, 210} : ch4::Col{126, 112, 200};
            SDL_Point beam[4] = {{x0, 0}, {x0 + 44, 0}, {x0 + 118, WIN_HEIGHT}, {x0 + 76, WIN_HEIGHT}};
            ch4::polyA(r, beam, 4, sc, 13);
            SDL_Point beam2[4] = {{x0 + 10, 0}, {x0 + 34, 0}, {x0 + 100, WIN_HEIGHT}, {x0 + 78, WIN_HEIGHT}};
            ch4::polyA(r, beam2, 4, sc, 10);
        }
        // 5) soft sound ripples from the organ loft (replaces square ring placeholders)
        for (int k = 0; k < 3; ++k) {
            int rr = 44 + ((frame / 3 + k * 34) % 140);
            ch4::arcA(r, 400, 150, rr * 1.5, rr * 0.82, 0.0, 0.0, 2.0 * ch4::PI,
                      ch4::Col{120, 190, 226}, 34 - k * 8, 30);
        }
        // 6) drifting dust motes (sparse)
        for (int i = 0; i < 14; ++i) {
            double px = 40 + ch4::hash01(i * 41 + 13) * 720;
            double sp = 0.35 + ch4::hash01(i * 29 + 7) * 0.6;
            double py = std::fmod(ch4::hash01(i * 61 + 17) * 640.0 + frame * sp * 0.7, 640.0);
            int aa = 50 + (int)(ch4::hash01(i * 19 + 3) * 90);
            ch4::dotA(r, (int)px, (int)py - 20, ch4::Col{186, 210, 232}, aa);
            if (i % 5 == 0) ch4::dotA(r, (int)px + 1, (int)py - 20, ch4::Col{222, 240, 252}, aa + 40);
        }
        (void)offNear;
    }

    // ---- core gate: dark steel blast gate, thin riveted bands, sparse amber/crimson seams, chains ----
    void drawGateLayers(SDL_Renderer* r, int offFar, int offMid, int offNear) const {
        // 0) faint forge glow from below the gate (boss core lives here)
        for (int k = 0; k < 3; ++k) ch4::discN(r, 400, 640, 300 - k * 70, ch4::Col{200, 120, 52}, 7 + k * 4, 28);
        for (int k = 0; k < 2; ++k) ch4::discN(r, 400, 610, 180 - k * 55, ch4::Col{240, 160, 80}, 7 + k * 3, 24);
        // 1) two massive blast-gate leaves meeting at the centre seam
        ch4::rectA(r, 0, 0, 396, WIN_HEIGHT, ch4::Col{15, 17, 23}, 255);
        ch4::rectA(r, 404, 0, 396, WIN_HEIGHT, ch4::Col{14, 16, 22}, 255);
        for (int side = 0; side < 2; ++side) {
            int x0 = side == 0 ? 300 : 404;
            for (int k = 0; k < 4; ++k) {
                ch4::rectA(r, x0 + (side == 0 ? k * 12 : k * 24), 0, 24, WIN_HEIGHT,
                           ch4::Col{34, 40, 52}, 46 - k * 10);
            }
        }
        // 2) horizontal riveted bands (thin, sparse; scroll with the descent)
        for (int k = -1; k < 9; ++k) {
            int y = k * 76 + (WIN_HEIGHT - offMid) % 76 - 18;
            if (y < -10 || y > WIN_HEIGHT) continue;
            ch4::rectA(r, 0, y, 396, 6, ch4::Col{30, 35, 46}, 240);
            ch4::rectA(r, 404, y, 396, 6, ch4::Col{28, 33, 44}, 240);
            ch4::lineA(r, 0, y, 396, y, ch4::Col{84, 100, 118}, 110);
            ch4::lineA(r, 0, y + 5, 396, y + 5, ch4::Col{7, 8, 12}, 200);
            ch4::lineA(r, 404, y, 800, y, ch4::Col{76, 92, 110}, 100);
            ch4::lineA(r, 404, y + 5, 800, y + 5, ch4::Col{7, 8, 12}, 200);
            for (int x = 24; x < 396; x += 48) {
                ch4::dotA(r, x, y + 2, ch4::Col{112, 130, 148}, 190);
                ch4::dotA(r, x, y + 3, ch4::Col{40, 48, 60}, 220);
            }
            for (int x = 428; x < 800; x += 48) {
                ch4::dotA(r, x, y + 2, ch4::Col{106, 124, 142}, 180);
                ch4::dotA(r, x, y + 3, ch4::Col{38, 46, 58}, 220);
            }
        }
        // 3) vertical panel ribs + edge bevels
        for (int side = 0; side < 2; ++side) {
            int xs[2] = {side == 0 ? 168 : 654, side == 0 ? 300 : 524};
            for (int q = 0; q < 2; ++q) {
                int x = xs[q];
                ch4::lineA(r, x, 0, x, WIN_HEIGHT, ch4::Col{8, 9, 13}, 210);
                ch4::lineA(r, x + 1, 0, x + 1, WIN_HEIGHT, ch4::Col{64, 76, 92}, 130);
                ch4::lineA(r, x + 2, 0, x + 2, WIN_HEIGHT, ch4::Col{40, 48, 60}, 130);
            }
        }
        // giant vault wheel embedded in the gate (gives CORE GATE a strong architectural silhouette)
        {
            int cx = 400, cy = 330;
            ch4::ringA(r, cx, cy, 152, ch4::Col{48, 58, 74}, 170, 44);
            ch4::ringA(r, cx, cy, 140, ch4::Col{32, 40, 54}, 210, 44);
            ch4::ringA(r, cx, cy, 114, ch4::Col{42, 52, 68}, 150, 40);
            ch4::ringA(r, cx, cy, 104, ch4::Col{20, 26, 36}, 210, 40);
            for (int i = 0; i < 12; ++i) {
                double a = i * 2.0 * ch4::PI / 12.0 + 0.26;
                ch4::lineA(r, cx + 114 * std::cos(a), cy + 114 * std::sin(a),
                           cx + 152 * std::cos(a), cy + 152 * std::sin(a), ch4::Col{56, 68, 86}, 160);
                ch4::dotA(r, (int)std::lround(cx + 146 * std::cos(a)), (int)std::lround(cy + 146 * std::sin(a)),
                          ch4::Col{112, 130, 148}, 150);
            }
            for (int i = 0; i < 4; ++i) {   // heavy spokes
                double a = i * ch4::PI / 2.0 + 0.42;
                ch4::lineA(r, cx + 44 * std::cos(a), cy + 44 * std::sin(a),
                           cx + 104 * std::cos(a), cy + 104 * std::sin(a), ch4::Col{54, 64, 80}, 170);
                ch4::lineA(r, cx + 44 * std::cos(a) + 1, cy + 44 * std::sin(a) + 1,
                           cx + 104 * std::cos(a) + 1, cy + 104 * std::sin(a) + 1, ch4::Col{92, 108, 126}, 80);
            }
            ch4::discN(r, cx, cy, 44, ch4::Col{20, 24, 32}, 190, 28);
            ch4::ringA(r, cx, cy, 44, ch4::Col{66, 78, 96}, 170, 28);
            ch4::discN(r, cx, cy, 12, ch4::Col{32, 38, 50}, 210, 18);
            for (int i = 0; i < 8; ++i) {   // sparse amber hazard ticks on the rim
                double a = i * ch4::PI / 4.0 + 0.2;
                ch4::rectA(r, (int)std::lround(cx + 121 * std::cos(a)) - 2,
                           (int)std::lround(cy + 121 * std::sin(a)) - 2, 5, 5, ch4::C_AMBER_LO, 190);
            }
        }
        // centre seam (the gate splits here)
        ch4::lineA(r, 398, 0, 398, WIN_HEIGHT, ch4::Col{8, 9, 13}, 230);
        ch4::lineA(r, 399, 0, 399, WIN_HEIGHT, ch4::Col{98, 114, 132}, 120);
        ch4::lineA(r, 401, 0, 401, WIN_HEIGHT, ch4::Col{78, 92, 108}, 100);
        ch4::lineA(r, 402, 0, 402, WIN_HEIGHT, ch4::Col{6, 7, 10}, 230);
        // sparse amber seam markers
        for (int k = 0; k < 6; ++k) {
            int y = -offNear + k * 116 + 30;
            if (y < -20 || y > WIN_HEIGHT) continue;
            double pulse = 0.55 + 0.25 * std::sin((frame + k * 23) * 0.06);
            ch4::rectA(r, 396, y, 3, 12, ch4::C_AMBER, (int)(150 * pulse) + 40);
            ch4::rectA(r, 401, y, 3, 12, ch4::C_AMBER, (int)(130 * pulse) + 30);
            ch4::glowDisc(r, 400, y + 6, 12, ch4::C_AMBER, (int)(18 * pulse) + 10, 2);
        }
        // 4) hanging chains (cold steel, welded to the gate; fast parallax)
        for (int side = 0; side < 2; ++side) {
            int cx = side == 0 ? 86 : 714;
            ch4::rectA(r, cx - 9, 0, 18, 12, ch4::Col{44, 52, 64}, 255);
            ch4::lineA(r, cx - 9, 0, cx + 9, 0, ch4::Col{126, 144, 162}, 150);
            ch4::glowDisc(r, cx, 16, 10, ch4::C_AMBER, 22, 2);
            ch4::rectA(r, cx - 2, 13, 4, 4, ch4::C_AMBER, 190);
            for (int k = 0; k < 13; ++k) {
                int y = -offNear + k * 46 + 18;
                if (y < -8 || y > WIN_HEIGHT) continue;
                if (k % 2 == 0) {
                    ch4::rectA(r, cx - 2, y, 4, 18, ch4::Col{44, 52, 64}, 240);
                    ch4::lineA(r, cx - 2, y, cx - 2, y + 18, ch4::Col{122, 140, 158}, 140);
                    ch4::lineA(r, cx + 1, y, cx + 1, y + 18, ch4::Col{16, 18, 24}, 200);
                } else {
                    ch4::rectA(r, cx - 4, y + 2, 8, 14, ch4::Col{44, 52, 64}, 240);
                    ch4::lineA(r, cx - 4, y + 2, cx - 4, y + 16, ch4::Col{122, 140, 158}, 140);
                    ch4::lineA(r, cx + 3, y + 2, cx + 3, y + 16, ch4::Col{16, 18, 24}, 200);
                    ch4::dotA(r, cx, y + 9, ch4::Col{90, 106, 122}, 190);
                }
            }
        }
        // 5) sparse crimson hazard strobes low on the gate (controlled)
        for (int k = 0; k < 2; ++k) {
            int y = 430 + k * 120 - (offNear % 120);
            if (y < -20 || y > WIN_HEIGHT) continue;
            for (int side = 0; side < 2; ++side) {
                int x = side == 0 ? 40 : 748;
                int blink = ((frame / 10) + k) % 3;
                int aa = blink == 0 ? 190 : (blink == 1 ? 120 : 70);
                ch4::glowDisc(r, x, y, 16, ch4::C_CRIMSON, aa / 5, 2);
                ch4::rectA(r, x - 5, y - 8, 10, 16, ch4::Col{36, 20, 22}, 255);
                ch4::rectA(r, x - 3, y - 5, 6, 10, ch4::C_CRIMSON, aa);
                ch4::rectA(r, x - 1, y - 3, 2, 6, ch4::C_CRIM_HI, aa);
            }
        }
        // 6) rising forge embers
        for (int i = 0; i < 12; ++i) {
            double px = 60 + ch4::hash01(i * 31 + 7) * 680;
            double sp = 0.4 + ch4::hash01(i * 47 + 5) * 0.8;
            double py = 640 - std::fmod(ch4::hash01(i * 59 + 13) * 640.0 + frame * sp * 0.8, 640.0);
            int aa = 36 + (int)(ch4::hash01(i * 17 + 3) * 80);
            ch4::Col ec = (i % 2 == 0) ? ch4::C_AMBER : ch4::Col{220, 104, 70};
            ch4::rectA(r, (int)px, (int)py, 2, 2, ec, aa);
        }
        (void)offFar;
    }

    // ---- core well: deep-space black-hole chamber, cold violet accretion hints, clear centre ----
    void drawWellLayers(SDL_Renderer* r, int offFar) const {
        // 1) cold gravity haze around the well chamber (very quiet)
        for (int k = 0; k < 3; ++k) ch4::discN(r, 400, 200, 250 - k * 46, ch4::Col{56, 62, 128}, 7 + k * 4, 30);
        ch4::discN(r, 400, 200, 170, ch4::Col{90, 74, 160}, 10, 28);
        ch4::discN(r, 400, 200, 130, ch4::Col{40, 34, 80}, 18, 26);
        // 2) sparse starfield (dimmed near the boss centre; a few bright with cross glints)
        for (int i = 0; i < 54; ++i) {
            double px = ch4::hash01(i * 43 + 5) * WIN_WIDTH;
            double py = std::fmod(ch4::hash01(i * 71 + 11) * 640.0 + frame * 0.06, 640.0) - 20.0;
            double dx = px - 400, dy = py - 200;
            double dist = std::sqrt(dx * dx + dy * dy);
            int aa = 46 + (int)(ch4::hash01(i * 17 + 3) * 110);
            if (dist < 118) aa = 26;
            ch4::Col sc = (i % 5 == 0) ? ch4::Col{206, 222, 246} : ch4::Col{150, 170, 214};
            ch4::dotA(r, (int)px, (int)py, sc, aa);
            if (i % 9 == 0 && dist > 150) {
                ch4::lineA(r, px - 3, py, px + 3, py, ch4::Col{196, 214, 244}, aa / 2);
                ch4::lineA(r, px, py - 3, px, py + 3, ch4::Col{196, 214, 244}, aa / 2);
            }
        }
        // 3) cold accretion hints (tilted arcs; Ch2-ending black-hole language)
        for (int k = 0; k < 4; ++k) {
            ch4::arcA(r, 400, 200, 205 + k * 30, 58 + k * 7, -0.10, 0.0, 2.0 * ch4::PI,
                      (k % 2 == 0) ? ch4::Col{104, 140, 224} : ch4::Col{150, 128, 220}, 34 - k * 6, 40);
        }
        for (int k = 0; k < 2; ++k) {
            ch4::arcA(r, 400, 200, 190 + k * 26, 52 + k * 8, -0.10, ch4::PI, 2.0 * ch4::PI,
                      ch4::Col{206, 176, 140}, 26 - k * 8, 30);
        }
        // slow spiral inflows
        for (int k = 0; k < 4; ++k) {
            double base = k * 2.0 * ch4::PI / 4.0 + frame * 0.004;
            double px = 0, py = 0;
            for (int q = 0; q <= 14; ++q) {
                double f = (double)q / 14.0;
                double rr = 236.0 * (1.0 - f) + 150.0 * f;
                double ang = base + 1.7 * f;
                double x = 400 + std::cos(ang) * rr * 1.18;
                double y = 200 + std::sin(ang) * rr * 0.62;
                if (q > 0) ch4::lineA(r, px, py, x, y, ch4::Col{110, 132, 214}, 26 + (int)(f * 30));
                px = x; py = y;
            }
        }
        // 4) installation lattice ring around the chamber (cold steel arcs + ticks)
        ch4::ringA(r, 400, 200, 262, ch4::Col{74, 96, 140}, 58, 48);
        ch4::arcA(r, 400, 200, 262, 262, 0.0, 0.55, 1.75, ch4::Col{130, 156, 198}, 84, 24);
        ch4::arcA(r, 400, 200, 262, 262, 0.0, 3.70, 4.90, ch4::Col{130, 156, 198}, 84, 24);
        ch4::ringA(r, 400, 200, 286, ch4::Col{54, 68, 104}, 40, 48);
        for (int i = 0; i < 12; ++i) {
            double a = i * 2.0 * ch4::PI / 12.0 + 0.26;
            ch4::lineA(r, 400 + 258 * std::cos(a), 200 + 258 * std::sin(a),
                       400 + 268 * std::cos(a), 200 + 268 * std::sin(a), ch4::Col{112, 136, 174}, 92);
        }
        // 5) drifting motes
        for (int i = 0; i < 12; ++i) {
            double px = 90 + ch4::hash01(i * 37 + 9) * 620;
            double py = 70 + ch4::hash01(i * 53 + 15) * 460 + std::sin(frame * 0.02 + i * 1.7) * 8;
            int aa = 50 + (int)(ch4::hash01(i * 23 + 1) * 80);
            ch4::Col mc = (i % 3 == 0) ? ch4::Col{196, 176, 240} : ch4::Col{150, 186, 232};
            ch4::rectA(r, (int)px, (int)py, 2, 2, mc, aa);
        }
        (void)offFar;
    }

    // ---- collapse: fast-scrolling cold steel wreckage + controlled crimson hazard + embers ----
    void drawEscapeLayers(SDL_Renderer* r, int offFar, int offNear) const {
        int fast = (offNear * 3) % 104;
        // 1) far collapsing ribs (huge, very dark; fast parallax)
        for (int k = 0; k < 4; ++k) {
            int y = -((offFar * 2) % 160) + k * 160 - 20;
            for (int side = 0; side < 2; ++side) {
                int dir = side == 0 ? 1 : -1;
                int edge = side == 0 ? 0 : WIN_WIDTH;
                SDL_Point rib[5] = {
                    {edge, y + 40},
                    {edge + dir * 92, y + 8},
                    {edge + dir * 150, y - 26},
                    {edge + dir * 118, y - 2},
                    {edge + dir * 66, y + 52}
                };
                ch4::polyA(r, rib, 5, ch4::Col{32, 15, 19}, 150);
                ch4::lineA(r, rib[1].x, rib[1].y, rib[2].x, rib[2].y, ch4::Col{104, 44, 48}, 70);
            }
        }
        // 2) side bulkheads: cold steel wreckage sliding past (no flat red blocks)
        for (int side = 0; side < 2; ++side) {
            int dir = side == 0 ? 1 : -1;
            int edge = side == 0 ? 0 : WIN_WIDTH;
            ch4::rectA(r, side == 0 ? 0 : 736, 0, 64, WIN_HEIGHT, ch4::Col{16, 12, 15}, 255);
            for (int k = 0; k < 7; ++k) {
                int y = -fast + k * 104 - 30;
                if (y < -70 || y > WIN_HEIGHT + 20) continue;
                SDL_Point p[6] = {
                    {edge, y},
                    {edge + dir * 40, y - 6},
                    {edge + dir * 62, y + 8},
                    {edge + dir * 66, y + 34},
                    {edge + dir * 44, y + 48},
                    {edge, y + 56}
                };
                ch4::polyA(r, p, 6, ch4::Col{28, 32, 41}, 248);
                ch4::lineA(r, p[2].x, p[2].y, p[3].x, p[3].y, ch4::Col{102, 120, 138}, 150);
                ch4::lineA(r, p[3].x, p[3].y, p[4].x, p[4].y, ch4::Col{78, 94, 112}, 120);
                ch4::lineA(r, p[1].x, p[1].y, p[2].x, p[2].y, ch4::Col{128, 148, 166}, 110);
                ch4::lineA(r, edge, y + 18, edge + dir * 40, y + 22, ch4::Col{52, 64, 78}, 200);
                if (k % 3 == 0) {
                    ch4::rectA(r, side == 0 ? 55 : 736, y + 16, 8, 22, ch4::Col{168, 52, 58}, 175);
                    ch4::rectA(r, side == 0 ? 57 : 736, y + 18, 4, 18, ch4::C_CRIM_HI, 80);
                } else if (k % 3 == 1) {
                    int sy = y + 24;
                    int blink = ((frame / 8) + k) % 3;
                    int aa = blink == 0 ? 190 : (blink == 1 ? 120 : 70);
                    ch4::glowDisc(r, side == 0 ? 58 : 742, sy, 12, ch4::C_AMBER, aa / 6, 2);
                    ch4::rectA(r, side == 0 ? 55 : 739, sy - 3, 6, 6, ch4::Col{54, 42, 24}, 255);
                    ch4::rectA(r, side == 0 ? 56 : 740, sy - 2, 4, 4, ch4::C_AMBER, aa);
                }
            }
        }
        // 3) mid-layer truss rails
        for (int side = 0; side < 2; ++side) {
            int x = side == 0 ? 76 : 724;
            ch4::lineA(r, x, 0, x, WIN_HEIGHT, ch4::Col{58, 70, 84}, 210);
            ch4::lineA(r, x + (side == 0 ? 2 : -2), 0, x + (side == 0 ? 2 : -2), WIN_HEIGHT,
                       ch4::Col{116, 134, 152}, 110);
            for (int k = 0; k < 9; ++k) {
                int y = -fast + k * 82;
                ch4::lineA(r, x, y, x + (side == 0 ? 26 : -26), y + 26, ch4::Col{48, 58, 72}, 180);
                ch4::dotA(r, x, y, ch4::Col{150, 170, 188}, 160);
                ch4::dotA(r, x, y + 1, ch4::Col{20, 24, 30}, 200);
            }
        }
        // 4) ember / spark field (fast, sparse; kept out of the central escape lane)
        for (int i = 0; i < 16; ++i) {
            double px = ch4::hash01(i * 29 + 7) * WIN_WIDTH;
            if (px > 150 && px < 650 && i % 3 != 0) continue;
            double sp = 2.2 + ch4::hash01(i * 43 + 5) * 2.6;
            double py = std::fmod(ch4::hash01(i * 67 + 13) * 700.0 + frame * sp, 700.0) - 40.0;
            int aa = 46 + (int)(ch4::hash01(i * 19 + 3) * 100);
            ch4::Col ec = (i % 3 == 0) ? ch4::C_AMBER : ch4::Col{220, 100, 72};
            ch4::rectA(r, (int)px, (int)py, 2, 2, ec, aa);
            if (i % 5 == 0) ch4::lineA(r, px, py, px, py + 8, ec, aa / 2);
        }
    }

    // ---- escaped: open cold space after the Nest; pale dawn cone from the breach above ----
    void drawFinishedLayers(SDL_Renderer* r) const {
        // smooth top light band (20 thin bands -> no stepped cone silhouette)
        for (int i = 0; i < 20; ++i) {
            double t = 1.0 - (double)i / 20.0;
            ch4::Col c = ch4::mixCol(ch4::Col{6, 10, 18}, ch4::Col{58, 78, 102}, t * t);
            ch4::rectA(r, 0, i * 6, WIN_WIDTH, 7, c, 255);
        }
        // warm breach glow at the top centre (smooth ellipse stack)
        ch4::fillEllipse(r, 400, -4, 190, 36, ch4::Col{150, 136, 112}, 60, 30);
        ch4::fillEllipse(r, 400, -6, 136, 27, ch4::Col{214, 186, 146}, 90, 28);
        ch4::fillEllipse(r, 400, -8, 90, 17, ch4::Col{250, 230, 196}, 130, 24);
        ch4::fillEllipse(r, 400, -10, 48, 8, ch4::Col{255, 248, 230}, 190, 18);
        // stars below / beside the dawn
        for (int i = 0; i < 74; ++i) {
            int x = (int)(ch4::hash01(i * 37 + 11) * WIN_WIDTH);
            int y = (int)(ch4::hash01(i * 53 + 23) * WIN_HEIGHT);
            int b = 60 + (int)(ch4::hash01(i * 13 + 5) * 140);
            if (y < 150 && std::abs(x - 400) < 250) continue;
            ch4::dotA(r, x, y, ch4::Col{b + 20, b + 30, b + 55}, 160);
            if (i % 11 == 0) {
                ch4::lineA(r, x - 3, y, x + 3, y, ch4::Col{214, 232, 250}, 110);
                ch4::lineA(r, x, y - 3, x, y + 3, ch4::Col{214, 232, 250}, 110);
            }
        }
        // faint far horizon (open sky)
        ch4::lineA(r, 0, 214, WIN_WIDTH, 214, ch4::Col{104, 132, 164}, 30);
    }

    // ---- post-process: vignette + subtle scanlines (deterministic) ----
    void drawVignette(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        for (int i = 0; i < 10; ++i) {
            int a = 2 + i * 3;
            ch4::rectA(r, 0, i * 7, WIN_WIDTH, 7, ch4::Col{0, 0, 0}, a);
            ch4::rectA(r, 0, WIN_HEIGHT - (i + 1) * 7, WIN_WIDTH, 7, ch4::Col{0, 0, 0}, a);
        }
        for (int i = 0; i < 8; ++i) {
            int a = 3 + i * 4;
            ch4::rectA(r, i * 9, 0, 9, WIN_HEIGHT, ch4::Col{0, 0, 0}, a);
            ch4::rectA(r, WIN_WIDTH - (i + 1) * 9, 0, 9, WIN_HEIGHT, ch4::Col{0, 0, 0}, a);
        }
        // corner falloff (small triangles; deepens the frame without a full-screen loop)
        for (int c = 0; c < 4; ++c) {
            int sx = (c & 1) ? WIN_WIDTH : 0;
            int sy = (c & 2) ? WIN_HEIGHT : 0;
            int dx = (c & 1) ? -1 : 1;
            int dy = (c & 2) ? -1 : 1;
            SDL_Point tri[3] = {{sx, sy}, {sx + dx * 120, sy}, {sx, sy + dy * 120}};
            ch4::polyA(r, tri, 3, ch4::Col{0, 0, 0}, 28);
            SDL_Point tri2[3] = {{sx, sy}, {sx + dx * 64, sy}, {sx, sy + dy * 64}};
            ch4::polyA(r, tri2, 3, ch4::Col{0, 0, 0}, 20);
        }
    }

    void drawScanlines(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 14);
        for (int y = 0; y < WIN_HEIGHT; y += 3) SDL_RenderDrawLine(r, 0, y, WIN_WIDTH, y);
    }

    void drawScreenFx(SDL_Renderer* r) const {
        // 冲击白闪：环破（flashTimer=20）与井壳碎裂（flashTimer=40）此前只赋值、从未绘制。
        // 与 drawFinalFlash 同一公式（α = flashTimer*4）；FINISHED 由 drawFinalFlash 负责（含黑底星空），
        // 这里不重复叠加，避免白闪被算两次。reduce-flash 时经 effFlashAlpha 压到 35%（保留节拍）。
        if (phase != FINISHED && flashTimer > 0) {
            int a = effFlashAlpha(flashTimer * 4);
            if (a > 255) a = 255;
            ArtFX::BlendGuard g(r);
            SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)a);
            SDL_Rect full = {0, 0, WIN_WIDTH, WIN_HEIGHT};
            SDL_RenderFillRect(r, &full);
        }
        drawVignette(r);
        drawScanlines(r);
    }

    // 无障碍：把白闪 alpha（0..255）在 reduce-flash 下压到 35%（保留节拍；0 仍为 0；不修改任何状态）。
    int effFlashAlpha(int a) const {
        if (a <= 0) return 0;
        if (!reduceFlashFlag) return a > 255 ? 255 : a;
        int v = (int)(a * 35 / 100);
        if (v < 1) v = 1;
        return v > 255 ? 255 : v;
    }

    // ---- wingmen: Vera's Lance (steel dart) + Nora's Kite (cyan kite) ----
    void drawWingmen(SDL_Renderer* r) const {
        if (!playable() || phase == CP1 || phase == CP2 || phase == CP3) return;
        int bob = (frame / 6) % 2;
        int wy = (int)py + 18 + bob;
        drawSmallShip(r, (int)px - 34, wy, 0);
        drawSmallShip(r, (int)px + 34, wy, 1);
    }

    void drawSmallShip(SDL_Renderer* r, int x, int y, int kind) const {
        ArtFX::BlendGuard g(r);
        if (kind == 0) {
            // Vera's Lance: narrow steel dart
            ch4::glowDisc(r, x, y + 2, 14, ch4::Col{120, 170, 200}, 24, 2);
            SDL_Point fl[3] = {{x - 2, y + 5}, {x + 2, y + 5}, {x, y + 12}};
            ch4::polyA(r, fl, 3, ch4::Col{96, 208, 250}, 220);
            SDL_Point w[7] = {{x, y - 9}, {x + 3, y - 2}, {x + 8, y + 4}, {x + 6, y + 7},
                              {x + 2, y + 5}, {x - 2, y + 5}, {x - 6, y + 7}};
            ch4::polyA(r, w, 7, ch4::Col{66, 84, 104}, 255);
            SDL_Point wl[4] = {{x, y - 9}, {x - 3, y - 2}, {x - 8, y + 4}, {x - 6, y + 7}};
            ch4::polyA(r, wl, 4, ch4::Col{38, 52, 68}, 255);
            SDL_Point hull[5] = {{x, y - 11}, {x + 3, y - 3}, {x + 2, y + 8}, {x - 2, y + 8}, {x - 3, y - 3}};
            ch4::polyA(r, hull, 5, ch4::Col{168, 184, 200}, 255);
            ch4::lineA(r, x, y - 11, x - 3, y - 3, ch4::Col{238, 248, 255}, 230);
            ch4::lineA(r, x, y - 11, x + 3, y - 3, ch4::Col{176, 198, 216}, 190);
            ch4::lineA(r, x, y - 8, x, y - 4, ch4::C_AMBER, 180);
            ch4::dotA(r, x, y - 6, ch4::Col{140, 224, 244}, 240);
            ch4::dotA(r, x - 7, y + 6, ch4::Col{255, 108, 104}, 210);
            ch4::dotA(r, x + 7, y + 6, ch4::Col{124, 238, 186}, 210);
        } else {
            // Nora's Kite: cyan delta kite
            ch4::glowDisc(r, x, y + 2, 14, ch4::Col{90, 190, 220}, 26, 2);
            SDL_Point fl[3] = {{x - 2, y + 5}, {x + 2, y + 5}, {x, y + 13}};
            ch4::polyA(r, fl, 3, ch4::Col{104, 216, 250}, 230);
            SDL_Point w[5] = {{x, y - 10}, {x + 9, y + 3}, {x + 3, y + 7}, {x - 3, y + 7}, {x - 9, y + 3}};
            ch4::polyA(r, w, 5, ch4::Col{40, 86, 104}, 255);
            SDL_Point hull[5] = {{x, y - 12}, {x + 4, y - 2}, {x + 2, y + 9}, {x - 2, y + 9}, {x - 4, y - 2}};
            ch4::polyA(r, hull, 5, ch4::Col{112, 196, 218}, 255);
            SDL_Point hl[4] = {{x, y - 12}, {x - 4, y - 2}, {x - 2, y + 9}, {x, y + 9}};
            ch4::polyA(r, hl, 4, ch4::Col{198, 236, 244}, 255);
            ch4::lineA(r, x, y - 12, x - 4, y - 2, ch4::Col{236, 252, 255}, 240);
            ch4::lineA(r, x + 9, y + 3, x + 3, y + 7, ch4::Col{150, 214, 232}, 180);
            ch4::lineA(r, x - 9, y + 3, x - 3, y + 7, ch4::Col{150, 214, 232}, 180);
            ch4::dotA(r, x, y - 5, ch4::C_CYAN_HI, 250);
            ch4::dotA(r, x - 2, y + 1, ch4::C_AMBER, 190);
            ch4::dotA(r, x + 2, y + 1, ch4::C_AMBER, 190);
        }
    }

    // ---- player: top-down NightElf (ice-silver hull, cyan canopy, restrained amber edges) ----
    void drawPlayer(SDL_Renderer* r) const {
        if (phase == FINISHED) return;
        if (phase == INTRO && py > 600) return;
        if (invuln > 0 && (invuln / 4) % 2 == 0 && !godMode) return;
        int x = (int)px + shakeX, y = (int)py + shakeY;
        int fl = (frame / 3) % 2;
        ArtFX::BlendGuard g(r);

        // under-glow: lifts the ship off the dark field
        ch4::glowDisc(r, x, y + 4, 32, ch4::Col{84, 170, 214}, 26, 3);

        // engine flames (behind the hull): two wingtip pods + centre main
        {
            int L = 15 + fl * 5;
            for (int s = -1; s <= 1; s += 2) {
                int ex = x + s * 17;
                SDL_Point f1[4] = {{ex - 3, y + 11}, {ex + 3, y + 11}, {ex + 2, y + 11 + L - 3}, {ex - 2, y + 11 + L - 3}};
                ch4::polyA(r, f1, 4, ch4::Col{84, 190, 240}, 180);
                SDL_Point f2[3] = {{ex - 2, y + 11}, {ex + 2, y + 11}, {ex, y + 12 + L}};
                ch4::polyA(r, f2, 3, ch4::Col{84, 206, 255}, 230);
                SDL_Point f3[3] = {{ex - 1, y + 11}, {ex + 1, y + 11}, {ex, y + 10 + L / 2}};
                ch4::polyA(r, f3, 3, ch4::Col{230, 248, 255}, 245);
                ch4::glowDisc(r, ex, y + 13, 9, ch4::Col{96, 208, 250}, 46, 2);
            }
            int Lc = 18 + fl * 6;
            SDL_Point c1[4] = {{x - 3, y + 15}, {x + 3, y + 15}, {x + 2, y + 15 + Lc - 4}, {x - 2, y + 15 + Lc - 4}};
            ch4::polyA(r, c1, 4, ch4::Col{96, 206, 250}, 190);
            SDL_Point c2[3] = {{x - 2, y + 15}, {x + 2, y + 15}, {x, y + 17 + Lc}};
            ch4::polyA(r, c2, 3, ch4::Col{104, 224, 255}, 235);
            SDL_Point c3[3] = {{x - 1, y + 15}, {x + 1, y + 15}, {x, y + 12 + Lc / 2}};
            ch4::polyA(r, c3, 3, ch4::Col{244, 252, 255}, 255);
            ch4::glowDisc(r, x, y + 17, 11, ch4::Col{110, 214, 250}, 52, 2);
        }

        // swept wings: dark navy plates, ice-steel leading edge, thin amber forward accent
        for (int s = -1; s <= 1; s += 2) {
            SDL_Point w[7] = {
                {x + s * 4, y - 11}, {x + s * 10, y - 6}, {x + s * 20, y + 3}, {x + s * 22, y + 9},
                {x + s * 17, y + 13}, {x + s * 8, y + 13}, {x + s * 5, y + 5}
            };
            ch4::polyA(r, w, 7, ch4::Col{24, 35, 50}, 255);
            SDL_Point le[7] = {
                {x + s * 4, y - 11}, {x + s * 10, y - 6}, {x + s * 20, y + 3}, {x + s * 22, y + 9},
                {x + s * 19, y + 7}, {x + s * 9, y - 3}, {x + s * 5, y - 8}
            };
            ch4::polyA(r, le, 7, ch4::Col{62, 84, 108}, 255);
            SDL_Point tr[4] = {{x + s * 10, y + 13}, {x + s * 17, y + 13}, {x + s * 21, y + 9}, {x + s * 13, y + 9}};
            ch4::polyA(r, tr, 4, ch4::Col{12, 18, 27}, 230);
            // ice rim, fading toward the tip
            ch4::lineA(r, x + s * 4, y - 11, x + s * 10, y - 6, ch4::Col{232, 246, 255}, 240);
            ch4::lineA(r, x + s * 10, y - 6, x + s * 20, y + 3, ch4::Col{182, 214, 234}, 200);
            ch4::lineA(r, x + s * 20, y + 3, x + s * 22, y + 9, ch4::Col{132, 170, 196}, 150);
            // restrained amber forward-edge accent
            ch4::lineA(r, x + s * 6, y - 7, x + s * 16, y + 2, ch4::C_AMBER, 150);
            // root structural line
            ch4::lineA(r, x + s * 6, y + 6, x + s * 14, y + 10, ch4::Col{66, 92, 118}, 150);
            // wingtip engine pod
            SDL_Point pod[5] = {{x + s * 16, y + 5}, {x + s * 22, y + 7}, {x + s * 22, y + 12},
                                {x + s * 18, y + 14}, {x + s * 15, y + 11}};
            ch4::polyA(r, pod, 5, ch4::Col{40, 56, 74}, 255);
            ch4::lineA(r, x + s * 16, y + 5, x + s * 22, y + 7, ch4::Col{196, 226, 244}, 200);
            ch4::rectA(r, x + s * 17 + (s > 0 ? 0 : 1), y + 8, 3, 2, ch4::C_AMBER, 210);   // intake amber ring
            ch4::dotA(r, x + s * 20, y + 11, ch4::C_CYAN_HI, 230);
        }

        // fuselage: ice-silver needle (lit left half, shadowed right half)
        {
            SDL_Point full[10] = {
                {x, y - 21}, {x + 3, y - 15}, {x + 5, y - 8}, {x + 6, y + 2}, {x + 5, y + 11},
                {x + 4, y + 16}, {x - 4, y + 16}, {x - 5, y + 11}, {x - 6, y + 2}, {x - 5, y - 8}
            };
            ch4::polyA(r, full, 10, ch4::Col{136, 154, 172}, 255);
            SDL_Point lit[7] = {{x, y - 21}, {x - 3, y - 15}, {x - 5, y - 8}, {x - 6, y + 2},
                                {x - 5, y + 11}, {x - 2, y + 16}, {x, y + 16}};
            ch4::polyA(r, lit, 7, ch4::Col{206, 222, 236}, 255);
            SDL_Point shd[6] = {{x, y - 21}, {x + 3, y - 15}, {x + 5, y - 8}, {x + 6, y + 2},
                                {x + 5, y + 11}, {x + 2, y + 16}};
            ch4::polyA(r, shd, 6, ch4::Col{84, 102, 122}, 255);
            // ice rim along the nose
            ch4::lineA(r, x, y - 21, x - 3, y - 15, ch4::Col{250, 254, 255}, 255);
            ch4::lineA(r, x - 3, y - 15, x - 5, y - 8, ch4::Col{222, 240, 252}, 230);
            ch4::lineA(r, x, y - 21, x + 3, y - 15, ch4::Col{190, 214, 232}, 210);
            ch4::lineA(r, x + 3, y - 15, x + 5, y - 8, ch4::Col{140, 168, 190}, 180);
            // amber spine tick (restrained; echoes the NightElf gold ridge)
            ch4::lineA(r, x, y - 17, x, y - 11, ch4::C_AMBER, 180);
            // dark cockpit frame + cyan canopy
            SDL_Point fr[5] = {{x, y - 12}, {x + 4, y - 7}, {x + 3, y - 1}, {x - 3, y - 1}, {x - 4, y - 7}};
            ch4::polyA(r, fr, 5, ch4::Col{7, 12, 19}, 255);
            SDL_Point glass[5] = {{x, y - 10}, {x + 3, y - 7}, {x + 2, y - 2}, {x - 2, y - 2}, {x - 3, y - 7}};
            ch4::polyA(r, glass, 5, ch4::Col{72, 178, 204}, 245);
            SDL_Point glint[5] = {{x, y - 9}, {x + 2, y - 7}, {x + 1, y - 4}, {x - 1, y - 4}, {x - 2, y - 7}};
            ch4::polyA(r, glint, 5, ch4::Col{150, 228, 242}, 230);
            ch4::dotA(r, x, y - 8, ch4::Col{250, 255, 255}, 250);
            // rear deck / centre nozzle
            SDL_Point deck[4] = {{x - 4, y + 12}, {x + 4, y + 12}, {x + 3, y + 17}, {x - 3, y + 17}};
            ch4::polyA(r, deck, 4, ch4::Col{38, 52, 68}, 255);
            ch4::rectA(r, x - 3, y + 14, 6, 3, ch4::Col{10, 14, 20}, 255);
            ch4::rectA(r, x - 2, y + 14, 4, 1, ch4::C_AMBER, 200);
            // wingtip nav lights: red (port) / mint (starboard)
            ch4::dotA(r, x - 20, y + 5, ch4::Col{255, 108, 104}, 240);
            ch4::dotA(r, x + 20, y + 5, ch4::Col{124, 238, 186}, 240);
            // bright ice edge glints at the wing roots
            ch4::dotA(r, x - 6, y - 8, ch4::Col{246, 252, 255}, 230);
            ch4::dotA(r, x + 6, y - 8, ch4::Col{246, 252, 255}, 230);
        }
    }

    // ---- enemies: clean crisp cores/rims; diamond cyan, jelly amber, heavy hex crimson,
    //      sound cyan, drone crimson, decoy violet ----
    void drawEnemies(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        for (const auto& e : enemies) {
            if (!e.active) continue;
            int x = (int)e.x + shakeX, y = (int)e.y + shakeY;
            bool hit = e.flash > 0;
            switch (e.type) {
            case 0: {   // diamond crystal drone (cyan / ice)
                ch4::glowDisc(r, x, y, 20, ch4::Col{90, 190, 220}, 22, 2);
                double a = e.phase;
                SDL_Point p[4];
                for (int i = 0; i < 4; ++i) {
                    double aa = a + i * ch4::PI / 2;
                    p[i].x = x + (int)std::lround(15 * std::cos(aa));
                    p[i].y = y + (int)std::lround(15 * std::sin(aa));
                }
                ch4::polyA(r, p, 4, hit ? ch4::C_WHITE : ch4::Col{18, 50, 66}, 255);
                SDL_Point f1[3] = {p[0], p[1], {x, y}};
                ch4::polyA(r, f1, 3, hit ? ch4::C_WHITE : ch4::Col{54, 136, 162}, 255);
                SDL_Point f2[3] = {p[1], p[2], {x, y}};
                ch4::polyA(r, f2, 3, hit ? ch4::C_WHITE : ch4::Col{32, 86, 108}, 255);
                SDL_Point c[4];
                for (int i = 0; i < 4; ++i) {
                    double aa = a + i * ch4::PI / 2;
                    c[i].x = x + (int)std::lround(7 * std::cos(aa));
                    c[i].y = y + (int)std::lround(7 * std::sin(aa));
                }
                ch4::polyA(r, c, 4, hit ? ch4::C_WHITE : ch4::Col{172, 232, 248}, 255);
                for (int i = 0; i < 4; ++i)
                    ch4::lineA(r, p[i].x, p[i].y, p[(i + 1) % 4].x, p[(i + 1) % 4].y,
                               hit ? ch4::C_WHITE : ch4::Col{206, 242, 252}, 220);
                ch4::dotA(r, x, y, ch4::Col{250, 255, 255}, 250);
                break;
            }
            case 1: {   // amber jelly (bell + wavy tentacles)
                ch4::glowDisc(r, x, y + 2, 24, ch4::Col{240, 170, 80}, 26, 2);
                for (int i = 0; i < 5; ++i) {
                    int bx = x - 8 + i * 4;
                    int sw = (int)std::lround(std::sin(e.phase * 3.0 + frame * 0.14 + i * 1.1) * 3.0);
                    int len = 12 + ((i == 2) ? 7 : 0) + (int)std::lround(std::sin(e.phase + i) * 2.0);
                    int midx = bx + sw, midy = y + 8 + len / 2;
                    int tipx = bx + (int)std::lround(std::sin(e.phase * 2.0 + frame * 0.12 + i * 1.4) * 4.0);
                    int tipy = y + 8 + len;
                    ch4::taperQuad(r, bx, y + 5, midx, midy, 3.4, 2.4,
                                   hit ? ch4::C_WHITE : ch4::Col{226, 160, 82}, 200);
                    ch4::taperQuad(r, midx, midy, tipx, tipy, 2.4, 1.0,
                                   hit ? ch4::C_WHITE : ch4::Col{236, 190, 120}, 170);
                }
                SDL_Point bell[9] = {
                    {x - 14, y + 4}, {x - 12, y - 5}, {x - 7, y - 12}, {x, y - 15}, {x + 7, y - 12},
                    {x + 12, y - 5}, {x + 14, y + 4}, {x + 8, y + 8}, {x - 8, y + 8}
                };
                ch4::polyA(r, bell, 9, hit ? ch4::C_WHITE : ch4::Col{120, 74, 30}, 255);
                SDL_Point dome[6] = {{x - 10, y - 1}, {x - 6, y - 10}, {x, y - 13}, {x + 6, y - 10}, {x + 10, y - 1}, {x, y + 4}};
                ch4::polyA(r, dome, 6, hit ? ch4::C_WHITE : ch4::Col{214, 148, 68}, 210);
                SDL_Point core[4] = {{x, y - 8}, {x + 5, y - 1}, {x, y + 3}, {x - 5, y - 1}};
                ch4::polyA(r, core, 4, hit ? ch4::C_WHITE : ch4::Col{255, 226, 160}, 235);
                ch4::lineA(r, x - 12, y - 5, x - 7, y - 12, ch4::Col{255, 234, 190}, hit ? 255 : 190);
                ch4::lineA(r, x - 7, y - 12, x, y - 15, ch4::Col{255, 240, 205}, hit ? 255 : 170);
                ch4::lineA(r, x - 14, y + 4, x - 12, y - 5, ch4::Col{240, 190, 120}, 150);
                for (int i = -2; i <= 2; ++i) ch4::dotA(r, x + i * 4, y - 5 + ((i * i) % 3), ch4::Col{255, 246, 214}, 200);
                break;
            }
            case 2: {   // heavy hex (crimson core, cold steel armour)
                ch4::glowDisc(r, x, y, 28, ch4::Col{220, 70, 76}, 26, 2);
                double a = e.phase;
                SDL_Point o[6], in[6], core[6];
                for (int i = 0; i < 6; ++i) {
                    double aa = a + i * ch4::PI / 3;
                    o[i].x = x + (int)std::lround(20 * std::cos(aa));
                    o[i].y = y + (int)std::lround(20 * std::sin(aa));
                    in[i].x = x + (int)std::lround(14 * std::cos(aa));
                    in[i].y = y + (int)std::lround(14 * std::sin(aa));
                    core[i].x = x + (int)std::lround(7 * std::cos(aa));
                    core[i].y = y + (int)std::lround(7 * std::sin(aa));
                }
                ch4::polyA(r, o, 6, hit ? ch4::C_WHITE : ch4::Col{44, 38, 46}, 255);
                ch4::polyA(r, in, 6, hit ? ch4::C_WHITE : ch4::Col{104, 32, 40}, 255);
                ch4::polyA(r, core, 6, hit ? ch4::C_WHITE : ch4::Col{224, 84, 88}, 255);
                for (int i = 0; i < 6; ++i) {
                    bool litEdge = std::sin(a + i * ch4::PI / 3 + ch4::PI / 3) < -0.1;
                    ch4::lineA(r, o[i].x, o[i].y, o[(i + 1) % 6].x, o[(i + 1) % 6].y,
                               litEdge ? ch4::Col{142, 156, 170} : ch4::Col{20, 20, 26}, litEdge ? 180 : 220);
                    ch4::lineA(r, in[i].x, in[i].y, in[(i + 1) % 6].x, in[(i + 1) % 6].y, ch4::Col{226, 96, 96}, 150);
                }
                for (int i = 0; i < 6; ++i) {
                    double aa = a + i * ch4::PI / 3 + ch4::PI / 6;
                    ch4::dotA(r, x + (int)std::lround(17 * std::cos(aa)), y + (int)std::lround(17 * std::sin(aa)),
                              ch4::Col{180, 190, 200}, 190);
                }
                ch4::dotA(r, x, y, ch4::Col{255, 236, 210}, 250);
                break;
            }
            case 3: {   // sound emitter (cold cyan rings + steel diamond body)
                ch4::glowDisc(r, x, y, 22, ch4::Col{110, 200, 230}, 22, 2);
                int rr = 8 + (frame / 8 + (int)(e.phase * 10)) % 8;
                ch4::ringA(r, x, y, rr + 5, ch4::Col{140, 214, 244}, 150 - (rr - 8) * 10, 20);
                ch4::ringA(r, x, y, rr + 11, ch4::Col{110, 180, 220}, 80 - (rr - 8) * 7, 20);
                SDL_Point b[4] = {{x, y - 11}, {x + 8, y}, {x, y + 11}, {x - 8, y}};
                ch4::polyA(r, b, 4, hit ? ch4::C_WHITE : ch4::Col{32, 46, 62}, 255);
                SDL_Point bi[4] = {{x, y - 6}, {x + 4, y}, {x, y + 6}, {x - 4, y}};
                ch4::polyA(r, bi, 4, hit ? ch4::C_WHITE : ch4::Col{72, 158, 184}, 255);
                for (int i = 0; i < 4; ++i)
                    ch4::lineA(r, b[i].x, b[i].y, b[(i + 1) % 4].x, b[(i + 1) % 4].y, ch4::Col{176, 228, 246}, 210);
                ch4::lineA(r, x - 11, y - 4, x - 11, y + 4, ch4::C_CYAN_HI, 200);
                ch4::lineA(r, x + 11, y - 4, x + 11, y + 4, ch4::C_CYAN_HI, 200);
                ch4::dotA(r, x, y, ch4::Col{244, 252, 255}, 250);
                break;
            }
            case 4: {   // drone (crimson arrowhead with side pods)
                ch4::glowDisc(r, x, y, 16, ch4::Col{220, 76, 80}, 22, 2);
                SDL_Point lp[4] = {{x - 9, y - 4}, {x - 5, y - 6}, {x - 5, y + 4}, {x - 9, y + 3}};
                SDL_Point rp[4] = {{x + 9, y - 4}, {x + 5, y - 6}, {x + 5, y + 4}, {x + 9, y + 3}};
                ch4::polyA(r, lp, 4, hit ? ch4::C_WHITE : ch4::Col{52, 40, 46}, 255);
                ch4::polyA(r, rp, 4, hit ? ch4::C_WHITE : ch4::Col{52, 40, 46}, 255);
                SDL_Point b[6] = {{x, y - 8}, {x + 5, y - 3}, {x + 4, y + 4}, {x, y + 9}, {x - 4, y + 4}, {x - 5, y - 3}};
                ch4::polyA(r, b, 6, hit ? ch4::C_WHITE : ch4::Col{138, 40, 48}, 255);
                SDL_Point bl[4] = {{x, y - 8}, {x - 5, y - 3}, {x - 2, y + 2}, {x, y - 1}};
                ch4::polyA(r, bl, 4, hit ? ch4::C_WHITE : ch4::Col{208, 78, 82}, 255);
                for (int i = 0; i < 6; ++i)
                    ch4::lineA(r, b[i].x, b[i].y, b[(i + 1) % 6].x, b[(i + 1) % 6].y, ch4::Col{244, 130, 128}, 190);
                ch4::discN(r, x, y + 1, 2.6, ch4::C_CRIM_HI, 255, 10);
                ch4::dotA(r, x, y, ch4::Col{255, 244, 226}, 250);
                ch4::lineA(r, x - 3, y - 7, x - 6, y - 11, ch4::Col{180, 90, 92}, 200);
                ch4::lineA(r, x + 3, y - 7, x + 6, y - 11, ch4::Col{180, 90, 92}, 200);
                ch4::rectA(r, x - 2, y - 12, 4, 2, ch4::C_AMBER, 200);
                break;
            }
            case 5: {   // decoy: violet ghost echo (flickering, glitch gaps)
                if ((frame / 6) % 2) break;
                ch4::glowDisc(r, x, y, 22, ch4::Col{140, 118, 206}, 28, 2);
                SDL_Point p[4] = {{x, y - 15}, {x + 12, y}, {x, y + 15}, {x - 12, y}};
                ch4::polyA(r, p, 4, ch4::Col{140, 118, 206}, 82);
                for (int i = 0; i < 4; ++i)
                    ch4::lineA(r, p[i].x, p[i].y, p[(i + 1) % 4].x, p[(i + 1) % 4].y, ch4::Col{196, 180, 246}, 180);
                ch4::rectA(r, x - 13, y - 4, 26, 2, ch4::C_INK, 160);
                ch4::rectA(r, x - 13, y + 3, 26, 2, ch4::C_INK, 140);
                ch4::discN(r, x, y, 4, ch4::Col{206, 190, 252}, 200, 12);
                break;
            }
            }
        }
    }

    // enemy bullet colour -> curated palette (spawn colours stay untouched in state)
    static int enemyBulletKind(int r, int g, int b) {
        (void)r;
        if (b > 170 && g > 170) return 2;    // cold sonic / tide shot
        if (g >= 110 && b < 170) return 1;   // amber furnace / jelly shot
        return 0;                            // crimson hostile shot
    }

    void drawEnemyBullet(SDL_Renderer* r, int x, int y, int size, int r0, int g0, int b0) const {
        int kind = enemyBulletKind(r0, g0, b0);
        ch4::Col rim, body, hi;
        if (kind == 2)      { rim = ch4::Col{30, 82, 112};  body = ch4::Col{130, 214, 246}; hi = ch4::Col{236, 252, 255}; }
        else if (kind == 1) { rim = ch4::Col{120, 66, 22};  body = ch4::Col{244, 170, 72};  hi = ch4::Col{255, 244, 208}; }
        else                { rim = ch4::Col{94, 20, 28};   body = ch4::Col{230, 74, 82};   hi = ch4::Col{255, 196, 188}; }
        double s = size;
        ch4::glowDisc(r, x, y, s + 6.0, body, 40, 2);
        ch4::discN(r, x, y, s + 1.6, rim, 255, 14);
        ch4::discN(r, x, y, s, body, 255, 14);
        ch4::discN(r, x - s * 0.28, y - s * 0.28, s * 0.62, hi, 210, 10);
        ch4::discN(r, x, y, s * 0.42, hi, 255, 10);
        ch4::dotA(r, x, y, ch4::Col{255, 255, 255}, 255);
    }

    void drawPlayerBullet(SDL_Renderer* r, int x, int y) const {
        // cyan-ice bolt: soft trail + bright body + white-hot core + nose glint
        ch4::glowDisc(r, x, y + 3, 10, ch4::Col{104, 200, 240}, 34, 2);
        SDL_Point body[5] = {{x, y - 11}, {x + 3, y - 4}, {x + 2, y + 8}, {x - 2, y + 8}, {x - 3, y - 4}};
        ch4::polyA(r, body, 5, ch4::Col{132, 214, 246}, 235);
        SDL_Point core[4] = {{x, y - 9}, {x + 1, y - 3}, {x + 1, y + 7}, {x - 1, y + 7}};
        ch4::polyA(r, core, 4, ch4::Col{244, 252, 255}, 255);
        SDL_Point nose[3] = {{x, y - 11}, {x + 2, y - 5}, {x - 2, y - 5}};
        ch4::polyA(r, nose, 3, ch4::Col{210, 246, 255}, 255);
        ch4::lineA(r, x, y + 8, x, y + 15, ch4::Col{120, 208, 244}, 120);
        ArtFX::starGlint(r, x, y - 9, 3, 190, 236, 255, 120);
    }

    void drawBullets(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        for (const auto& b : pBullets) {
            if (!b.active) continue;
            drawPlayerBullet(r, (int)b.x + shakeX, (int)b.y + shakeY);
        }
        for (const auto& b : eBullets) {
            if (!b.active) continue;
            drawEnemyBullet(r, (int)b.x + shakeX, (int)b.y + shakeY, b.size, b.r, b.g, b.b);
        }
    }

    // ---- escape obstacles: cold wreckage + hazard striping + crimson laser barriers ----
    void drawObstacles(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        for (const auto& o : obstacles) {
            if (!o.active) continue;
            int x = (int)o.x + shakeX, y = (int)o.y + shakeY;
            int w = (int)o.w, h = (int)o.h;
            if (o.kind == 0) {
                // obsidian wreck chunk: beveled facets, hazard rim, amber chevrons
                ch4::glowDisc(r, x + w / 2, y + h / 2, w * 0.62, ch4::Col{210, 70, 76}, 22, 2);
                SDL_Point base[6] = {
                    {x + 4, y + 2}, {x + w - 8, y}, {x + w, y + h / 3},
                    {x + w - 5, y + h - 2}, {x + 8, y + h}, {x, y + h * 2 / 3}
                };
                ch4::polyA(r, base, 6, ch4::Col{34, 38, 48}, 255);
                SDL_Point f1[4] = {{x + 4, y + 2}, {x + w - 8, y}, {x + w - 14, y + h / 2 - 2}, {x + 8, y + h / 2}};
                ch4::polyA(r, f1, 4, ch4::Col{62, 70, 84}, 255);
                SDL_Point f2[4] = {{x + w - 14, y + h / 2 - 2}, {x + w, y + h / 3}, {x + w - 5, y + h - 2}, {x + 14, y + h - 4}};
                ch4::polyA(r, f2, 4, ch4::Col{18, 20, 26}, 255);
                for (int i = 0; i < 6; ++i)
                    ch4::lineA(r, base[i].x, base[i].y, base[(i + 1) % 6].x, base[(i + 1) % 6].y, ch4::Col{214, 92, 96}, 170);
                int cx = x + w / 2, cy = y + h / 2;
                for (int i = -1; i <= 1; ++i) {
                    int sx = cx + i * 16;
                    ch4::lineA(r, sx - 5, cy + 6, sx, cy - 5, ch4::C_AMBER, 190);
                    ch4::lineA(r, sx, cy - 5, sx + 5, cy + 6, ch4::C_AMBER, 190);
                }
                int blink = (frame / 7 + o.kind) % 3;
                int aa = blink == 0 ? 220 : 120;
                ch4::glowDisc(r, x + 8, y + 8, 8, ch4::C_CRIMSON, aa / 5, 2);
                ch4::rectA(r, x + 6, y + 6, 4, 4, ch4::C_CRIM_HI, aa);
            } else if (o.kind == 1) {
                // steel girder with amber/crimson hazard chevrons
                ch4::glowDisc(r, x + w / 2, y + h / 2, w * 0.56, ch4::Col{230, 150, 66}, 18, 2);
                int cy = y + h / 2;
                SDL_Point g1[5] = {{x + 6, y + 2}, {x + w - 6, y + 2}, {x + w, y + h - 2}, {x + 8, y + h - 2}, {x + 2, cy}};
                ch4::polyA(r, g1, 5, ch4::Col{28, 34, 44}, 255);
                ch4::lineA(r, x + 6, y + 2, x + w - 6, y + 2, ch4::Col{118, 138, 158}, 210);
                ch4::lineA(r, x + 8, y + h - 2, x + w, y + h - 2, ch4::Col{8, 10, 14}, 230);
                int n = (int)(w / 22);
                for (int i = 0; i < n; ++i) {
                    int sx = x + 12 + i * 22;
                    if (sx + 14 > x + w - 10) break;
                    ch4::Col hc = (i % 2 == 0) ? ch4::Col{214, 80, 84} : ch4::C_AMBER;
                    SDL_Point ch[4] = {{sx, y + 4}, {sx + 8, y + 4}, {sx + 14, y + h - 4}, {sx + 6, y + h - 4}};
                    ch4::polyA(r, ch, 4, hc, 205);
                }
                ch4::rectA(r, x, y + 1, 8, h - 2, ch4::Col{40, 48, 60}, 255);
                ch4::rectA(r, x + w - 8, y + 1, 8, h - 2, ch4::Col{40, 48, 60}, 255);
                ch4::lineA(r, x, y + 1, x, y + h - 2, ch4::Col{140, 160, 178}, 180);
                ch4::lineA(r, x + w - 1, y + 1, x + w - 1, y + h - 2, ch4::Col{140, 160, 178}, 180);
                int blink = (frame / 6) % 2;
                ch4::rectA(r, x + 3, cy - 2, 3, 4, ch4::C_AMBER, blink ? 230 : 120);
                ch4::rectA(r, x + w - 6, cy - 2, 3, 4, ch4::C_AMBER, blink ? 120 : 230);
            } else {
                // vertical laser barrier: emitter caps + hot beam (always reads dangerous)
                int on = (o.laserPhase / 12) % 2 == 0;
                int cx = x + w / 2;
                ch4::rectA(r, cx - 7, y, 14, h, ch4::Col{232, 70, 78}, on ? 46 : 30);
                ch4::rectA(r, cx - 4, y, 8, h, ch4::Col{240, 96, 96}, on ? 96 : 58);
                ch4::rectA(r, cx - 2, y + 4, 4, h - 8, ch4::Col{255, 190, 170}, on ? 215 : 140);
                ch4::rectA(r, cx - 1, y + 6, 2, h - 12, ch4::Col{255, 250, 236}, on ? 255 : 190);
                for (int k = 0; k < 4; ++k) {
                    int by = y + 10 + ((frame * 5 + k * 37) % (h - 20 > 1 ? h - 20 : 1));
                    ch4::rectA(r, cx - 2, by, 4, 7, ch4::Col{255, 240, 214}, on ? 220 : 120);
                }
                for (int e = 0; e < 2; ++e) {
                    int ey = e == 0 ? y - 4 : y + h - 8;
                    ch4::rectA(r, cx - 9, ey, 18, 12, ch4::Col{42, 48, 60}, 255);
                    ch4::lineA(r, cx - 9, ey, cx + 9, ey, ch4::Col{132, 150, 168}, 180);
                    ch4::lineA(r, cx - 9, ey + 11, cx + 9, ey + 11, ch4::Col{10, 12, 16}, 230);
                    int blink = ((frame / 6) + e) % 2;
                    ch4::rectA(r, cx - 4, ey + 4, 8, 4, ch4::Col{236, 80, 84}, blink ? 220 : 130);
                    ch4::rectA(r, cx - 2, ey + 5, 4, 2, ch4::Col{255, 214, 190}, 220);
                }
            }
        }
    }

    void drawBoss(SDL_Renderer* r) const {
        switch (phase) {
        case BOSS1: drawFornax(r); break;
        case BOSS2: drawChorus(r); break;
        case BOSS3: drawPortcullis(r); break;
        case PROLIFERATRIX: drawPro(r); break;
        case WELL: drawWell(r); break;
        default: break;
        }
    }

    // ---- FORNAX: furnace fortress. Cold steel armour + amber/crimson furnace core; four
    //      cooling towers are amber weak points at the exact hit positions (336/464, 114/166). ----
    void drawFornax(SDL_Renderer* r) const {
        int x = 400 + shakeX, y = 140 + shakeY;
        ArtFX::BlendGuard g(r);
        bool dying = fornax.state == 2;
        bool exposed = fornax.coreExposed;

        // furnace heat aura (restrained)
        ch4::glowDisc(r, x, y, 112, ch4::Col{220, 100, 50}, 26, 3);
        for (int k = 0; k < 2; ++k) {
            int rr = 74 + ((frame / 4 + k * 28) % 42);
            ch4::ringA(r, x, y, rr, ch4::Col{255, 138, 72}, 74 - k * 26, 40);
            ch4::ringA(r, x, y, rr + 3, ch4::Col{255, 110, 56}, 34 - k * 10, 36);
        }

        // rotating fire pillars (telegraph the two arm-aligned shots; behind the hull)
        {
            double a = fornax.armAngle;
            for (int s = 0; s < 2; ++s) {
                double ang = a + s * ch4::PI;
                double ex = x + 170 * std::cos(ang), ey = y + 170 * std::sin(ang);
                ch4::taperQuad(r, x, y, ex, ey, 9.0, 2.0, ch4::Col{255, 138, 58}, dying ? 90 : 66);
                ch4::taperQuad(r, x, y, ex, ey, 4.0, 1.2, ch4::Col{255, 196, 110}, 170);
                ch4::lineA(r, x, y, ex, ey, ch4::Col{255, 236, 190}, 200);
                ch4::glowDisc(r, ex, ey, 8, ch4::C_AMBER, 80, 2);
            }
        }

        // cold steel armour hull (wide fortress slab)
        SDL_Point hull[12] = {
            {x - 98, y - 12}, {x - 78, y - 46}, {x - 44, y - 58}, {x + 44, y - 58},
            {x + 78, y - 46}, {x + 98, y - 12}, {x + 92, y + 26}, {x + 58, y + 52},
            {x + 18, y + 60}, {x - 18, y + 60}, {x - 58, y + 52}, {x - 92, y + 26}
        };
        ch4::polyA(r, hull, 12, ch4::Col{32, 40, 52}, 255);
        SDL_Point bevel[6] = {
            {x - 78, y - 46}, {x - 44, y - 58}, {x + 44, y - 58}, {x + 78, y - 46},
            {x + 66, y - 34}, {x - 66, y - 34}
        };
        ch4::polyA(r, bevel, 6, ch4::Col{64, 80, 98}, 255);
        SDL_Point low[6] = {
            {x - 88, y + 26}, {x - 56, y + 50}, {x - 18, y + 58}, {x + 18, y + 58},
            {x + 56, y + 50}, {x + 88, y + 26}
        };
        ch4::polyA(r, low, 6, ch4::Col{16, 20, 28}, 255);
        // rim lines (rim light from upper-left)
        ch4::lineA(r, x - 78, y - 46, x - 44, y - 58, ch4::Col{196, 218, 234}, 200);
        ch4::lineA(r, x - 44, y - 58, x + 44, y - 58, ch4::Col{176, 200, 218}, 180);
        ch4::lineA(r, x + 44, y - 58, x + 78, y - 46, ch4::Col{122, 146, 168}, 150);
        ch4::lineA(r, x - 98, y - 12, x - 78, y - 46, ch4::Col{150, 176, 198}, 170);
        ch4::lineA(r, x + 78, y - 46, x + 98, y - 12, ch4::Col{96, 118, 140}, 150);
        // hull panel seams + rivets
        for (int s = -1; s <= 1; s += 2) {
            ch4::lineA(r, x + s * 62, y - 40, x + s * 70, y + 40, ch4::Col{18, 22, 30}, 220);
            ch4::lineA(r, x + s * 63, y - 40, x + s * 71, y + 40, ch4::Col{84, 102, 120}, 110);
            for (int k = 0; k < 5; ++k) {
                ch4::dotA(r, x + s * (58 + k * 2), y - 32 + k * 15, ch4::Col{140, 160, 178}, 170);
            }
        }
        // side exhaust vents (controlled crimson glow)
        for (int s = -1; s <= 1; s += 2) {
            for (int k = 0; k < 3; ++k) {
                ch4::rectA(r, x + s * 82 - 5, y - 8 + k * 9, 10, 5, ch4::Col{24, 14, 16}, 255);
                ch4::rectA(r, x + s * 82 - 4, y - 7 + k * 9, 8, 3, ch4::Col{168, 56, 54},
                           150 + (int)(30 * std::sin(frame * 0.1 + k)));
            }
        }

        // furnace throat + core
        {
            SDL_Point house[8] = {
                {x - 52, y - 38}, {x + 52, y - 38}, {x + 62, y - 8}, {x + 58, y + 28},
                {x + 32, y + 44}, {x - 32, y + 44}, {x - 58, y + 28}, {x - 62, y - 8}
            };
            ch4::polyA(r, house, 8, ch4::Col{44, 24, 26}, 255);
            ch4::lineA(r, x - 52, y - 38, x + 52, y - 38, ch4::Col{142, 92, 80}, 160);
            ch4::lineA(r, x - 52, y - 38, x - 62, y - 8, ch4::Col{120, 78, 70}, 140);
            ch4::discN(r, x, y, 46, ch4::Col{12, 8, 10}, 255, 28);
            ch4::discN(r, x, y, 42, ch4::Col{96, 36, 24}, 220, 28);
            for (int i = 0; i < 8; ++i) {   // rotating furnace blades
                double a = fornax.armAngle * 1.5 + i * ch4::PI / 4;
                ch4::lineA(r, x + 34 * std::cos(a), y + 34 * std::sin(a),
                           x + 46 * std::cos(a + 0.35), y + 46 * std::sin(a + 0.35), ch4::Col{186, 66, 36}, 190);
            }
            int pulse = (frame / 6) % 4;
            ch4::glowDisc(r, x, y, 44, ch4::Col{255, 140, 56}, 70, 3);
            ch4::discN(r, x, y, 31, ch4::Col{236, 96, 34}, 255, 24);
            ch4::discN(r, x, y, 24 + pulse, ch4::Col{255, 160, 58}, 255, 22);
            ch4::discN(r, x, y, 16, ch4::Col{255, 214, 108}, 255, 20);
            ch4::discN(r, x, y, 9, ch4::Col{255, 248, 218}, 255, 16);
            for (int i = 0; i < 6; ++i) {
                double a = fornax.armAngle * 0.5 + i * ch4::PI / 3;
                ch4::lineA(r, x + 12 * std::cos(a), y + 12 * std::sin(a),
                           x + 30 * std::cos(a), y + 30 * std::sin(a), ch4::Col{150, 62, 26}, 150);
            }
        }

        // armour plate over the core (sealed) / open clamps (exposed)
        if (!exposed) {
            SDL_Point plate[8] = {
                {x - 24, y - 32}, {x + 24, y - 32}, {x + 34, y - 14}, {x + 34, y + 16},
                {x + 22, y + 32}, {x - 22, y + 32}, {x - 34, y + 16}, {x - 34, y - 14}
            };
            ch4::polyA(r, plate, 8, ch4::Col{56, 60, 70}, 255);
            SDL_Point plit[6] = {{x - 24, y - 32}, {x + 24, y - 32}, {x + 34, y - 14},
                                 {x + 10, y - 18}, {x - 12, y - 18}, {x - 34, y - 14}};
            ch4::polyA(r, plit, 6, ch4::Col{94, 100, 112}, 255);
            for (int i = 0; i < 8; ++i)
                ch4::lineA(r, plate[i].x, plate[i].y, plate[(i + 1) % 8].x, plate[(i + 1) % 8].y,
                           i < 4 ? ch4::Col{160, 178, 194} : ch4::Col{20, 22, 28}, i < 4 ? 190 : 230);
            ch4::lineA(r, x - 26, y, x + 26, y, ch4::Col{164, 46, 48}, 220);
            ch4::lineA(r, x, y - 28, x, y + 28, ch4::Col{164, 46, 48}, 220);
            ch4::lineA(r, x - 26, y - 1, x + 26, y - 1, ch4::Col{240, 110, 104}, 130);
            ch4::lineA(r, x - 1, y - 28, x - 1, y + 28, ch4::Col{240, 110, 104}, 130);
            for (int i = 0; i < 4; ++i) {
                double a = ch4::PI / 4 + i * ch4::PI / 2;
                ch4::discN(r, x + 24 * std::cos(a), y + 24 * std::sin(a), 3.2, ch4::Col{140, 158, 174}, 255, 12);
                ch4::dotA(r, x + (int)std::lround(24 * std::cos(a)), y + (int)std::lround(24 * std::sin(a)),
                          ch4::Col{232, 242, 250}, 220);
            }
            ch4::ringA(r, x, y, 37, ch4::Col{236, 96, 82}, 46, 36);
            ch4::ringA(r, x, y, 40, ch4::Col{200, 60, 56}, 26, 36);
        } else {
            for (int i = 0; i < 4; ++i) {   // rotated clamps
                double a = ch4::PI / 4 + i * ch4::PI / 2 + fornax.armAngle * 0.4;
                double cxp = x + 44 * std::cos(a), cyp = y + 44 * std::sin(a);
                double ca = std::cos(a), sa = std::sin(a);
                SDL_Point cl[4] = {
                    {(int)std::lround(cxp - 8 * ca + 3 * sa), (int)std::lround(cyp - 8 * sa - 3 * ca)},
                    {(int)std::lround(cxp + 8 * ca + 3 * sa), (int)std::lround(cyp + 8 * sa - 3 * ca)},
                    {(int)std::lround(cxp + 8 * ca - 3 * sa), (int)std::lround(cyp + 8 * sa + 3 * ca)},
                    {(int)std::lround(cxp - 8 * ca - 3 * sa), (int)std::lround(cyp - 8 * sa + 3 * ca)}
                };
                ch4::polyA(r, cl, 4, ch4::Col{64, 72, 84}, 255);
                ch4::lineA(r, cl[0].x, cl[0].y, cl[1].x, cl[1].y, ch4::Col{168, 186, 202}, 190);
            }
            for (int i = 0; i < 8; ++i) {
                double a = i * ch4::PI / 4 + frame * 0.012;
                ch4::lineA(r, x + 34 * std::cos(a), y + 34 * std::sin(a),
                           x + 46 * std::cos(a), y + 46 * std::sin(a), ch4::Col{255, 222, 160}, 150);
            }
            ch4::ringA(r, x, y, 36 + (frame / 6) % 5, ch4::C_AMBER, 150, 32);
            ch4::ringA(r, x, y, 44 + (frame / 6) % 6, ch4::C_AMBER, 74, 32);
            ch4::glowDisc(r, x, y, 52, ch4::Col{255, 190, 100}, 50, 3);
            ch4::discN(r, x, y, 26, ch4::C_AMBER, 255, 22);
            ch4::discN(r, x, y, 18, ch4::C_AMBER_HI, 255, 20);
            ch4::discN(r, x, y, 10, ch4::Col{255, 252, 240}, 255, 16);
        }

        // four cooling towers (weak points at exact hit centres)
        for (int i = 0; i < 4; ++i) {
            double tx, ty; fornaxTowerPos(i, tx, ty);
            int txx = (int)tx + shakeX, tyy = (int)ty + shakeY;
            if (fornax.towerHp[i] <= 0) {
                ch4::weakDead(r, txx, tyy, 12, i);
                int sy = tyy - 10 - ((frame / 8 + i * 5) % 10);
                ch4::discN(r, txx + (i % 2 ? 2 : -2), sy, 5, ch4::Col{70, 64, 66}, 34, 12);
                continue;
            }
            SDL_Point hous[8];
            for (int k = 0; k < 8; ++k) {
                double a = k * ch4::PI / 4 + ch4::PI / 8;
                hous[k].x = txx + (int)std::lround(16 * std::cos(a));
                hous[k].y = tyy + (int)std::lround(16 * std::sin(a));
            }
            ch4::polyA(r, hous, 8, ch4::Col{42, 52, 66}, 255);
            ch4::lineA(r, hous[4].x, hous[4].y, hous[5].x, hous[5].y, ch4::Col{150, 172, 192}, 180);
            ch4::lineA(r, hous[5].x, hous[5].y, hous[6].x, hous[6].y, ch4::Col{116, 138, 158}, 150);
            for (int k = 0; k < 3; ++k) {   // vent fins / rising heat
                int vy = tyy - 16 - k * 4 - ((frame / 8 + i) % 3) * 2;
                ch4::rectA(r, txx - 7, vy, 14, 2, ch4::Col{110, 124, 140}, 90 + k * 14);
            }
            ch4::weakAmber(r, txx, tyy, 12, (frame / 6 + i * 3) % 4);
        }

        if (dying) {
            for (int k = 0; k < 7; ++k) {
                double a = k * 2.0 * ch4::PI / 7 + 0.4;
                ch4::lineA(r, x + 20 * std::cos(a), y + 20 * std::sin(a),
                           x + 86 * std::cos(a + 0.18), y + 58 * std::sin(a + 0.18), ch4::Col{255, 214, 150}, 190);
                ch4::lineA(r, x + 46 * std::cos(a + 0.2), y + 34 * std::sin(a + 0.2),
                           x + 70 * std::cos(a + 0.35), y + 48 * std::sin(a + 0.35), ch4::Col{255, 170, 96}, 160);
            }
            ch4::glowDisc(r, x, y, 66, ch4::Col{255, 230, 180}, 46, 3);
        }
        // drifting embers
        for (int i = 0; i < 10; ++i) {
            double a = i * 0.9 + frame * 0.02;
            double r0 = 74 + (i % 3) * 16;
            double ex = x + r0 * std::cos(a), ey = y + 26 * std::sin(a) - 8 - ((frame / 5 + i * 11) % 26);
            int aa = 80 + (i % 4) * 24;
            ch4::rectA(r, (int)ex, (int)ey, 2, 2, (i % 3 == 0) ? ch4::C_AMBER : ch4::Col{236, 120, 72}, aa);
        }
    }

    // ---- CHORUS: gothic organ. Cold steel console + glass pipes (amber collars at y=110,
    //      x=250+75i) + cyan voice core at (400,200). ----
    void drawChorus(SDL_Renderer* r) const {
        int x = 400 + shakeX, y = 200 + shakeY;
        ArtFX::BlendGuard g(r);
        bool dying = chorus.state == 2;
        bool exposed = chorus.coreExposed;

        // back arch + side buttress towers (gothic silhouette)
        for (int side = 0; side < 2; ++side) {
            int bx = side == 0 ? 196 : 604;
            int dir = side == 0 ? 1 : -1;
            ch4::rectA(r, bx - 9, 46, 18, 206, ch4::Col{22, 28, 42}, 255);
            ch4::rectA(r, bx - 9, 46, 5, 206, ch4::Col{40, 50, 70}, 255);
            ch4::lineA(r, bx + 9, 46, bx + 9, 252, ch4::Col{96, 118, 148}, 130);
            ch4::lineA(r, bx - 9, 46, bx - 9, 252, ch4::Col{66, 84, 110}, 150);
            SDL_Point cap[3] = {{bx - 11, 48}, {bx, 22}, {bx + 11, 48}};
            ch4::polyA(r, cap, 3, ch4::Col{32, 40, 58}, 255);
            ch4::lineA(r, bx - 11, 48, bx, 22, ch4::Col{150, 176, 204}, 180);
            ch4::lineA(r, bx, 22, bx + 11, 48, ch4::Col{96, 118, 148}, 150);
            ch4::rectA(r, bx - 15, 246, 30, 10, ch4::Col{34, 42, 58}, 255);
            ch4::lineA(r, bx - 15, 246, bx + 15, 246, ch4::Col{136, 160, 186}, 150);
            // stained glass slit (muted cyan / violet)
            ch4::rectA(r, bx - 4, 96, 8, 76, ch4::Col{10, 14, 22}, 255);
            SDL_Point slit[4] = {{bx, 98}, {bx + 4, 116}, {bx, 168}, {bx - 4, 116}};
            ch4::polyA(r, slit, 4, (side == 0) ? ch4::Col{86, 168, 194} : ch4::Col{118, 102, 188}, 95);
            ch4::lineA(r, bx - 4, 100, bx - 4, 166, ch4::Col{120, 146, 176}, 120);
            ch4::lineA(r, bx + 4, 100, bx + 4, 166, ch4::Col{120, 146, 176}, 120);
            ch4::lineA(r, bx + dir * 9, 60, 400, 10, ch4::Col{74, 96, 126}, 100);
            ch4::lineA(r, bx + dir * 9, 66, 400, 18, ch4::Col{54, 72, 98}, 80);
        }
        // organ backboard (dark steel with pointed gable)
        {
            SDL_Point back[5] = {{228, 132}, {228, 84}, {400, 30}, {572, 84}, {572, 132}};
            ch4::polyA(r, back, 5, ch4::Col{20, 26, 40}, 255);
            ch4::lineA(r, 228, 84, 400, 30, ch4::Col{104, 126, 156}, 160);
            ch4::lineA(r, 400, 30, 572, 84, ch4::Col{78, 96, 122}, 140);
            ch4::lineA(r, 228, 84, 228, 132, ch4::Col{70, 86, 112}, 150);
            ch4::lineA(r, 572, 84, 572, 132, ch4::Col{70, 86, 112}, 140);
            for (int i = 0; i < 4; ++i) {   // small gothic finials between the pipes
                int fx = 288 + i * 75;
                SDL_Point fin[3] = {{fx - 7, 86}, {fx, 66}, {fx + 7, 86}};
                ch4::polyA(r, fin, 3, ch4::Col{26, 34, 50}, 255);
                ch4::lineA(r, fx - 7, 86, fx, 66, ch4::Col{126, 150, 178}, 160);
                ch4::lineA(r, fx, 66, fx + 7, 86, ch4::Col{84, 104, 132}, 130);
            }
        }
        // expanding sound ripples from the core
        for (int k = 0; k < 3; ++k) {
            int rr = 26 + ((frame / 4 + k * 26) % 78);
            ch4::ringA(r, x, y, rr, ch4::Col{140, 208, 242}, (exposed ? 86 : 46) - k * 12, 28);
            if (exposed) ch4::ringA(r, x, y, rr + 6, ch4::Col{110, 180, 224}, 34 - k * 8, 24);
        }
        // console casing
        {
            SDL_Point b2[8] = {
                {222, 132}, {578, 132}, {590, 150}, {590, 236},
                {574, 250}, {226, 250}, {210, 236}, {210, 150}
            };
            ch4::polyA(r, b2, 8, ch4::Col{28, 36, 52}, 255);
            SDL_Point tb[4] = {{222, 132}, {578, 132}, {582, 142}, {218, 142}};
            ch4::polyA(r, tb, 4, ch4::Col{60, 76, 98}, 255);
            ch4::lineA(r, 222, 132, 578, 132, ch4::Col{178, 200, 222}, 190);
            ch4::lineA(r, 218, 142, 582, 142, ch4::Col{104, 126, 152}, 140);
            ch4::rectA(r, 204, 244, 392, 14, ch4::Col{22, 28, 40}, 255);
            ch4::lineA(r, 204, 244, 596, 244, ch4::Col{142, 164, 188}, 160);
            ch4::lineA(r, 204, 257, 596, 257, ch4::Col{6, 8, 12}, 240);
            for (int k = 0; k < 10; ++k) ch4::dotA(r, 222 + k * 40, 251, ch4::Col{130, 148, 168}, 170);
            for (int side = 0; side < 2; ++side) {   // grooved side panels
                int sx = side == 0 ? 226 : 510;
                for (int k = 0; k < 4; ++k) {
                    ch4::lineA(r, sx + k * 14, 152, sx + k * 14, 238, ch4::Col{16, 20, 30}, 210);
                    ch4::lineA(r, sx + k * 14 + 1, 152, sx + k * 14 + 1, 238, ch4::Col{80, 98, 124}, 110);
                }
                ch4::rectA(r, sx - 2, 148, 60, 6, ch4::Col{38, 48, 66}, 255);
                ch4::lineA(r, sx - 2, 148, sx + 58, 148, ch4::Col{120, 142, 168}, 140);
            }
            // gothic niche around the core
            SDL_Point niche[8] = {
                {400, 148}, {432, 160}, {448, 190}, {448, 234},
                {432, 242}, {368, 242}, {352, 234}, {352, 190}
            };
            ch4::polyA(r, niche, 8, ch4::Col{10, 14, 22}, 255);
            ch4::lineA(r, 400, 148, 432, 160, ch4::Col{128, 152, 180}, 180);
            ch4::lineA(r, 432, 160, 448, 190, ch4::Col{104, 128, 156}, 160);
            ch4::lineA(r, 448, 190, 448, 234, ch4::Col{84, 106, 132}, 150);
            ch4::lineA(r, 400, 148, 368, 160, ch4::Col{128, 152, 180}, 160);
            ch4::lineA(r, 368, 160, 352, 190, ch4::Col{104, 128, 156}, 140);
            ch4::lineA(r, 352, 190, 352, 234, ch4::Col{84, 106, 132}, 130);
            for (int i = 0; i < 3; ++i) {
                double a = -ch4::PI / 2 + (i - 1) * 0.9;
                ch4::discN(r, 400 + 64 * std::cos(a), 200 + 44 * std::sin(a), 3, ch4::Col{96, 118, 146}, 200, 10);
            }
        }
        // five glass organ pipes (weak-point collars at y=110)
        for (int i = 0; i < 5; ++i) {
            int px2 = 250 + i * 75 + shakeX;
            int py2 = 110 + shakeY;
            if (chorus.pipeHp[i] <= 0) {
                // shattered glass pipe: lower stump + jagged glass teeth + dark socket at (px2, 110)
                SDL_Point st2[7] = {
                    {px2 - 11, 130}, {px2 - 11, 108}, {px2 - 7, 100}, {px2 - 2, 108},
                    {px2 + 2, 96}, {px2 + 7, 108}, {px2 + 11, 103}
                };
                ch4::polyA(r, st2, 7, ch4::Col{22, 26, 36}, 255);
                SDL_Point glassStub[4] = {{px2 - 9, 130}, {px2 - 9, 111}, {px2 - 3, 112}, {px2 - 3, 130}};
                ch4::polyA(r, glassStub, 4, ch4::Col{30, 50, 62}, 255);
                ch4::lineA(r, px2 - 11, 108, px2 - 7, 100, ch4::Col{122, 144, 166}, 190);
                ch4::lineA(r, px2 - 7, 100, px2 - 2, 108, ch4::Col{170, 192, 214}, 170);
                ch4::lineA(r, px2 + 2, 96, px2 + 7, 108, ch4::Col{150, 176, 198}, 160);
                ch4::dotA(r, px2 - 4, 92, ch4::Col{190, 226, 242}, 170);
                ch4::dotA(r, px2 + 6, 98, ch4::Col{150, 190, 214}, 130);
                // base collar remains bolted to the console
                ch4::rectA(r, px2 - 13, 124, 26, 9, ch4::Col{36, 44, 58}, 255);
                ch4::lineA(r, px2 - 13, 124, px2 + 13, 124, ch4::Col{128, 150, 172}, 160);
                ch4::weakDead(r, px2, py2, 8, i);
                continue;
            }
            ch4::rectA(r, px2 - 11, 42, 22, 86, ch4::Col{16, 32, 44}, 255);
            ch4::rectA(r, px2 - 7, 46, 14, 78, ch4::Col{38, 92, 116}, 255);
            ch4::rectA(r, px2 - 7, 46, 4, 78, ch4::Col{104, 180, 206}, 210);
            ch4::rectA(r, px2 - 6, 46, 2, 78, ch4::Col{206, 238, 248}, 160);
            ch4::lineA(r, px2 + 11, 42, px2 + 11, 128, ch4::Col{96, 138, 164}, 170);
            ch4::lineA(r, px2 - 11, 42, px2 - 11, 128, ch4::Col{72, 110, 134}, 160);
            ch4::rectA(r, px2 - 12, 38, 24, 8, ch4::Col{34, 44, 60}, 255);
            ch4::rectA(r, px2 - 8, 40, 16, 4, ch4::Col{6, 10, 16}, 255);
            ch4::lineA(r, px2 - 12, 38, px2 + 12, 38, ch4::Col{168, 190, 214}, 190);
            int flow = 54 + ((frame / 4 + i * 11) % 56);
            ch4::rectA(r, px2 - 5, flow, 10, 9, ch4::Col{170, 226, 246}, 150);
            ch4::rectA(r, px2 - 3, flow + 2, 6, 5, ch4::Col{240, 252, 255}, 210);
            // steel base collar seated on the console
            ch4::rectA(r, px2 - 13, 124, 26, 9, ch4::Col{40, 48, 62}, 255);
            ch4::lineA(r, px2 - 13, 124, px2 + 13, 124, ch4::Col{136, 158, 180}, 170);
            ch4::lineA(r, px2 - 13, 132, px2 + 13, 132, ch4::Col{8, 10, 14}, 220);
            // amber weak-point collar at the exact hit centre (px2, 110)
            ch4::rectA(r, px2 - 12, 102, 24, 16, ch4::Col{40, 34, 28}, 255);
            ch4::rectA(r, px2 - 12, 102, 24, 2, ch4::Col{120, 90, 48}, 255);
            ch4::weakAmber(r, px2, py2, 10, (frame / 6 + i * 2) % 4);
        }
        // voice core (cyan-ice) / sealed rose shutter
        {
            int pulse = (frame / 6) % 4;
            if (exposed || dying) {
                ch4::glowDisc(r, x, y, 42, ch4::Col{110, 200, 236}, 60, 3);
                int rr = chorus.coreExposed ? 30 : 22;
                for (int i = 0; i < 8; ++i) {
                    double a = i * ch4::PI / 4 + (frame / 30) * 0.1;
                    ch4::lineA(r, x + (rr - 4) * std::cos(a), y + (rr - 4) * std::sin(a),
                               x + (rr + 12) * std::cos(a), y + (rr + 12) * std::sin(a), ch4::Col{160, 224, 250}, 130);
                }
                ch4::ringA(r, x, y, 30 + pulse, ch4::Col{160, 226, 250}, 150, 28);
                ch4::ringA(r, x, y, 38 + pulse, ch4::Col{112, 196, 236}, 74, 28);
                ch4::discN(r, x, y, 22, ch4::Col{72, 168, 204}, 255, 22);
                ch4::discN(r, x, y, 17, ch4::Col{160, 226, 248}, 255, 20);
                ch4::discN(r, x, y, 11, ch4::Col{232, 250, 255}, 255, 16);
                ch4::discN(r, x, y, 5, ch4::Col{255, 255, 255}, 255, 12);
            } else {
                ch4::glowDisc(r, x, y, 36, ch4::Col{90, 180, 216}, 26, 2);
                ch4::discN(r, x, y, 28, ch4::Col{34, 42, 58}, 255, 24);
                ch4::discN(r, x, y, 24, ch4::Col{46, 56, 76}, 255, 22);
                for (int i = 0; i < 8; ++i) {
                    double a = i * ch4::PI / 4 + 0.3927;
                    ch4::lineA(r, x + 7 * std::cos(a), y + 7 * std::sin(a),
                               x + 24 * std::cos(a), y + 24 * std::sin(a), ch4::Col{110, 130, 160}, 170);
                }
                ch4::ringA(r, x, y, 28, ch4::Col{96, 116, 146}, 190, 26);
                ch4::ringA(r, x, y, 24, ch4::Col{56, 72, 98}, 160, 24);
                ch4::discN(r, x, y, 9, ch4::Col{28, 44, 60}, 210, 14);
                ch4::ringA(r, x, y, 10, ch4::Col{140, 214, 242}, 150, 16);
                ch4::dotA(r, x, y, ch4::Col{150, 224, 246}, 200);
                for (int i = 0; i < 4; ++i) {
                    double a = i * ch4::PI / 2 + 0.785;
                    ch4::dotA(r, x + (int)std::lround(24 * std::cos(a)), y + (int)std::lround(24 * std::sin(a)),
                              ch4::Col{160, 226, 250}, 160);
                }
            }
        }
        if (dying) {
            for (int k = 0; k < 7; ++k) {
                double a = k * 2.0 * ch4::PI / 7 + 0.2;
                ch4::lineA(r, x + 18 * std::cos(a), y + 18 * std::sin(a),
                           x + 150 * std::cos(a + 0.1), y + 80 * std::sin(a + 0.1), ch4::Col{214, 240, 255}, 190);
            }
            ch4::glowDisc(r, x, y, 60, ch4::Col{214, 242, 255}, 44, 3);
        }
        // drifting cold motes
        for (int i = 0; i < 8; ++i) {
            double px = x + (i - 3.5) * 32 + std::sin(frame * 0.03 + i * 1.7) * 8;
            double py = 70 + ((i * 53 + frame) % 150);
            ch4::dotA(r, (int)px, (int)py, (i % 2) ? ch4::Col{190, 220, 246} : ch4::Col{160, 150, 224}, 120);
        }
    }

    // ---- PORTCULLIS: blast-gate lock boss. Steel gate bars + pillars; three amber lock
    //      clasps at (220,150)/(580,150)/(400,250); vault lock core at (400,180);
    //      crimson laser grid at x=240/480/640, y=220/360 (telegraph <120, active >=120). ----
    void drawPortcullis(SDL_Renderer* r) const {
        int x = 400 + shakeX, y = 180 + shakeY;
        ArtFX::BlendGuard g(r);
        bool dying = portcullis.state == 2;
        bool exposed = portcullis.coreExposed;

        // gate pillars (heavy steel with hazard bands + warning strobes)
        for (int side = 0; side < 2; ++side) {
            int px2 = side == 0 ? 206 : 594;
            int w = 42;
            ch4::rectA(r, px2 - w / 2, 0, w, 286, ch4::Col{28, 34, 44}, 255);
            ch4::rectA(r, px2 - w / 2, 0, 8, 286, ch4::Col{44, 54, 68}, 255);
            ch4::rectA(r, px2 + w / 2 - 6, 0, 6, 286, ch4::Col{16, 20, 26}, 255);
            ch4::lineA(r, px2 - w / 2, 0, px2 - w / 2, 286, ch4::Col{112, 132, 150}, 160);
            ch4::lineA(r, px2 + w / 2, 0, px2 + w / 2, 286, ch4::Col{10, 12, 16}, 230);
            for (int k = 0; k < 7; ++k) {
                int ry = 22 + k * 38;
                ch4::rectA(r, px2 - w / 2 + 6, ry, w - 12, 7, ch4::Col{40, 48, 62}, 255);
                ch4::lineA(r, px2 - w / 2 + 6, ry, px2 + w / 2 - 6, ry, ch4::Col{120, 138, 158}, 120);
                for (int q = 0; q < 3; ++q) ch4::dotA(r, px2 - 10 + q * 10, ry + 3, ch4::Col{142, 160, 178}, 180);
            }
            // amber hazard band near the chain anchor height
            for (int k = 0; k < 4; ++k) {
                int hx = px2 - 13 + k * 8;
                ch4::lineA(r, hx, 142, hx + 5, 158, ch4::C_AMBER_LO, 230);
                ch4::lineA(r, hx, 142, hx + 5, 158, ch4::C_AMBER, 110);
            }
            int blink = ((frame / 10) + side) % 3;
            int aa = blink == 0 ? 190 : (blink == 1 ? 120 : 66);
            ch4::glowDisc(r, px2, 206, 15, ch4::C_CRIMSON, aa / 6, 2);
            ch4::rectA(r, px2 - 5, 198, 10, 16, ch4::Col{36, 20, 22}, 255);
            ch4::rectA(r, px2 - 3, 201, 6, 10, ch4::C_CRIMSON, aa);
            ch4::rectA(r, px2 - 1, 203, 2, 6, ch4::C_CRIM_HI, aa);
            ch4::rectA(r, px2 - w / 2 - 4, 0, w + 8, 16, ch4::Col{36, 44, 58}, 255);
            ch4::lineA(r, px2 - w / 2 - 4, 16, px2 + w / 2 + 4, 16, ch4::Col{10, 12, 16}, 220);
        }
        // header beam + recessed gate + portcullis bars
        ch4::rectA(r, 226, 0, 348, 20, ch4::Col{30, 36, 48}, 255);
        ch4::lineA(r, 226, 20, 574, 20, ch4::Col{114, 134, 154}, 150);
        ch4::rectA(r, 232, 20, 336, 118, ch4::Col{8, 9, 13}, 250);
        ch4::lineA(r, 232, 20, 232, 138, ch4::Col{70, 82, 98}, 200);
        ch4::lineA(r, 568, 20, 568, 138, ch4::Col{70, 82, 98}, 200);
        for (int i = 0; i < 7; ++i) {
            int bx = 250 + i * 50;
            ch4::rectA(r, bx - 5, 16, 10, 114, ch4::Col{24, 28, 36}, 255);
            ch4::rectA(r, bx - 5, 16, 3, 114, ch4::Col{58, 68, 82}, 255);
            ch4::lineA(r, bx - 5, 16, bx - 5, 130, ch4::Col{124, 142, 160}, 130);
            SDL_Point tip[3] = {{bx - 6, 130}, {bx + 6, 130}, {bx, 142}};
            ch4::polyA(r, tip, 3, ch4::Col{34, 40, 52}, 255);
            ch4::lineA(r, bx - 6, 130, bx, 142, ch4::Col{130, 148, 166}, 150);
        }
        for (int k = 0; k < 2; ++k) {
            int by = k == 0 ? 52 : 106;
            ch4::rectA(r, 232, by, 336, 9, ch4::Col{32, 38, 50}, 255);
            ch4::lineA(r, 232, by, 568, by, ch4::Col{120, 138, 158}, 140);
            ch4::lineA(r, 232, by + 8, 568, by + 8, ch4::Col{8, 10, 14}, 220);
            for (int q = 0; q < 11; ++q) ch4::dotA(r, 250 + q * 30, by + 4, ch4::Col{148, 166, 184}, 190);
        }
        // chain anchor blocks at (220,150) / (580,150)
        for (int side = 0; side < 2; ++side) {
            int ax = side == 0 ? 220 : 580;
            ch4::rectA(r, ax - 15, 136, 30, 28, ch4::Col{40, 48, 62}, 255);
            ch4::lineA(r, ax - 15, 136, ax + 15, 136, ch4::Col{142, 162, 182}, 160);
            ch4::lineA(r, ax - 15, 164, ax + 15, 164, ch4::Col{8, 10, 14}, 230);
            for (int q = 0; q < 2; ++q) ch4::dotA(r, ax - 9 + q * 18, 141, ch4::Col{150, 168, 186}, 190);
        }
        // three lock chains + amber clasp weak points
        for (int i = 0; i < 3; ++i) {
            double cx, cy; portcullisChainPos(i, cx, cy);
            int cxx = (int)cx + shakeX, cyy = (int)cy + shakeY;
            bool alive = portcullis.chainHp[i] > 0;
            double dx = cxx - x, dy = cyy - y;
            double len = std::sqrt(dx * dx + dy * dy);
            if (len < 1.0) len = 1.0;
            double ux = dx / len, uy = dy / len;
            double start = 36.0;
            double end = alive ? len - 16.0 : len * 0.45;
            if (end < start + 6.0) end = start + 6.0;
            ch4::lineA(r, x + ux * start, y + uy * start, x + ux * end, y + uy * end, ch4::Col{6, 8, 11}, 235);
            ch4::lineA(r, x + ux * start, y + uy * start, x + ux * end, y + uy * end, ch4::Col{64, 78, 94}, 235);
            ch4::lineA(r, x + ux * start - 1, y + uy * start - 1, x + ux * end - 1, y + uy * end - 1,
                       ch4::Col{150, 172, 190}, 150);
            int links = (int)((end - start) / 13.0);
            for (int k = 0; k < links; ++k) {
                double d0 = start + k * 13.0 + 2.0;
                double px0 = x + ux * d0, py0 = y + uy * d0;
                if (k % 2 == 0) {
                    ch4::taperQuad(r, px0, py0, px0 + ux * 9.0, py0 + uy * 9.0, 7.0, 7.0, ch4::Col{48, 60, 74}, 255);
                    ch4::lineA(r, px0, py0, px0 + ux * 9.0, py0 + uy * 9.0, ch4::Col{140, 162, 180}, 150);
                } else {
                    double nx = -uy, ny = ux;
                    SDL_Point q[4] = {
                        {(int)std::lround(px0 - ux * 2 + nx * 5), (int)std::lround(py0 - uy * 2 + ny * 5)},
                        {(int)std::lround(px0 + ux * 6 + nx * 5), (int)std::lround(py0 + uy * 6 + ny * 5)},
                        {(int)std::lround(px0 + ux * 6 - nx * 5), (int)std::lround(py0 + uy * 6 - ny * 5)},
                        {(int)std::lround(px0 - ux * 2 - nx * 5), (int)std::lround(py0 - uy * 2 - ny * 5)}
                    };
                    ch4::polyA(r, q, 4, ch4::Col{40, 50, 64}, 255);
                    ch4::lineA(r, q[0].x, q[0].y, q[1].x, q[1].y, ch4::Col{128, 148, 166}, 130);
                }
            }
            if (alive) {
                ch4::weakAmber(r, cxx, cyy, 12, (frame / 6 + i * 2) % 4);
                ch4::discN(r, cxx, cyy + 1, 2.4, ch4::Col{60, 40, 20}, 230, 10);
            } else {
                ch4::weakDead(r, cxx, cyy, 11, i + 4);
                ch4::lineA(r, cxx - 4, cyy + 12, cxx - 7, cyy + 22, ch4::Col{74, 88, 104}, 200);
                ch4::lineA(r, cxx - 7, cyy + 22, cxx - 3, cyy + 30, ch4::Col{58, 70, 84}, 180);
                ch4::dotA(r, cxx - 7, cyy + 22, ch4::Col{140, 160, 178}, 160);
            }
        }
        // central vault lock (core at 400,180, hit r28)
        {
            int pulse = (frame / 6) % 4;
            ch4::glowDisc(r, x, y, 50, exposed ? ch4::Col{250, 200, 130} : ch4::Col{210, 80, 84}, exposed ? 42 : 20, 3);
            ch4::discN(r, x, y, 40, ch4::Col{32, 38, 50}, 255, 28);
            ch4::discN(r, x, y, 35, ch4::Col{46, 54, 68}, 255, 26);
            ch4::ringA(r, x, y, 40, ch4::Col{142, 162, 182}, 200, 28);
            ch4::ringA(r, x, y, 35, ch4::Col{80, 96, 114}, 170, 26);
            for (int i = 0; i < 8; ++i) {
                double a = i * ch4::PI / 4;
                ch4::dotA(r, x + (int)std::lround(37 * std::cos(a)), y + (int)std::lround(37 * std::sin(a)),
                          ch4::Col{172, 190, 206}, 210);
            }
            if (exposed || dying) {
                for (int i = 0; i < 4; ++i) {
                    double a = i * ch4::PI / 2 + frame * 0.02;
                    ch4::arcA(r, x, y, 32, 32, 0.0, a, a + 1.05, ch4::C_AMBER_HI, 220, 14);
                }
                ch4::ringA(r, x, y, 30 + pulse, ch4::C_AMBER, 150, 28);
                ch4::ringA(r, x, y, 38 + pulse, ch4::C_AMBER, 74, 28);
                ch4::discN(r, x, y, 26, ch4::Col{126, 88, 44}, 255, 22);
                ch4::discN(r, x, y, 22, ch4::C_AMBER, 255, 22);
                ch4::discN(r, x, y, 16, ch4::C_AMBER_HI, 255, 20);
                ch4::discN(r, x, y, 9, ch4::Col{255, 252, 240}, 255, 16);
                for (int i = 0; i < 8; ++i) {
                    double a = i * ch4::PI / 4 - frame * 0.015;
                    ch4::lineA(r, x + 28 * std::cos(a), y + 28 * std::sin(a),
                               x + 42 * std::cos(a), y + 42 * std::sin(a), ch4::Col{255, 232, 180}, 150);
                }
            } else {
                ch4::discN(r, x, y, 29, ch4::Col{34, 40, 52}, 255, 24);
                ch4::discN(r, x, y, 25, ch4::Col{44, 52, 68}, 255, 22);
                for (int i = 0; i < 6; ++i) {
                    double a = i * ch4::PI / 3 + 0.3;
                    ch4::lineA(r, x + 8 * std::cos(a), y + 8 * std::sin(a),
                               x + 25 * std::cos(a), y + 25 * std::sin(a), ch4::Col{112, 132, 158}, 180);
                }
                ch4::ringA(r, x, y, 29, ch4::Col{104, 122, 148}, 190, 24);
                ch4::ringA(r, x, y, 25, ch4::Col{54, 66, 86}, 170, 22);
                SDL_Point dia[4] = {{x, y - 11}, {x + 11, y}, {x, y + 11}, {x - 11, y}};
                ch4::polyA(r, dia, 4, ch4::Col{112, 30, 36}, 255);
                for (int i = 0; i < 4; ++i)
                    ch4::lineA(r, dia[i].x, dia[i].y, dia[(i + 1) % 4].x, dia[(i + 1) % 4].y, ch4::Col{236, 104, 100}, 220);
                ch4::lineA(r, x - 5, y, x + 5, y, ch4::Col{255, 170, 160}, 220);
                ch4::lineA(r, x, y - 5, x, y + 5, ch4::Col{255, 170, 160}, 220);
                ch4::dotA(r, x, y, ch4::Col{255, 224, 206}, 250);
                ch4::ringA(r, x, y, 32, ch4::C_CRIMSON, 58, 28);
                for (int i = 0; i < 4; ++i) {
                    double a = ch4::PI / 4 + i * ch4::PI / 2;
                    ch4::glowDisc(r, x + 29 * std::cos(a), y + 29 * std::sin(a), 7, ch4::C_CRIMSON, 46, 2);
                }
            }
        }
        if (dying) {
            for (int k = 0; k < 7; ++k) {
                double a = k * 2.0 * ch4::PI / 7 + 0.5;
                ch4::lineA(r, x + 24 * std::cos(a), y + 24 * std::sin(a),
                           x + 150 * std::cos(a + 0.12), y + 90 * std::sin(a + 0.12), ch4::Col{255, 226, 170}, 190);
            }
            ch4::glowDisc(r, x, y, 64, ch4::Col{255, 226, 170}, 44, 3);
        }
        // laser grid (telegraph < 120; active >= 120; collision geometry unchanged)
        {
            static const int gx[3] = {240, 480, 640};
            static const int gy[2] = {220, 360};
            bool active = portcullis.gridTimer >= 120;
            int blink = (portcullis.gridTimer / 12) % 2;
            if (!active) {
                int scroll = (frame * 2) % 16;
                for (int i = 0; i < 3; ++i) {
                    int lx = gx[i];
                    ch4::lineA(r, lx, 0, lx, WIN_HEIGHT, ch4::Col{220, 84, 90}, 26);
                    for (int yy = -scroll; yy < WIN_HEIGHT; yy += 16) {
                        int y0 = yy < 0 ? 0 : yy, y1 = yy + 8 > WIN_HEIGHT ? WIN_HEIGHT : yy + 8;
                        if (y1 > y0) ch4::lineA(r, lx, y0, lx, y1, ch4::Col{236, 104, 104}, 86);
                    }
                }
                for (int i = 0; i < 2; ++i) {
                    int ly = gy[i];
                    ch4::lineA(r, 0, ly, WIN_WIDTH, ly, ch4::Col{220, 84, 90}, 26);
                    for (int xx = -scroll; xx < WIN_WIDTH; xx += 16) {
                        int x0 = xx < 0 ? 0 : xx, x1 = xx + 8 > WIN_WIDTH ? WIN_WIDTH : xx + 8;
                        if (x1 > x0) ch4::lineA(r, x0, ly, x1, ly, ch4::Col{236, 104, 104}, 86);
                    }
                }
                for (int i = 0; i < 3; ++i) {
                    int lx = gx[i];
                    ch4::rectA(r, lx - 6, 0, 12, 10, ch4::Col{40, 32, 38}, 255);
                    ch4::rectA(r, lx - 3, 2, 6, 6, ch4::C_CRIMSON, 150);
                    ch4::rectA(r, lx - 6, WIN_HEIGHT - 10, 12, 10, ch4::Col{40, 32, 38}, 255);
                    ch4::rectA(r, lx - 3, WIN_HEIGHT - 8, 6, 6, ch4::C_CRIMSON, 150);
                }
                for (int i = 0; i < 2; ++i) {
                    int ly = gy[i];
                    ch4::rectA(r, 0, ly - 6, 10, 12, ch4::Col{40, 32, 38}, 255);
                    ch4::rectA(r, 2, ly - 3, 6, 6, ch4::C_CRIMSON, 150);
                    ch4::rectA(r, WIN_WIDTH - 10, ly - 6, 10, 12, ch4::Col{40, 32, 38}, 255);
                    ch4::rectA(r, WIN_WIDTH - 8, ly - 3, 6, 6, ch4::C_CRIMSON, 150);
                }
            } else {
                int coreA = blink ? 255 : 190;
                for (int i = 0; i < 3; ++i) {
                    int lx = gx[i];
                    ch4::rectA(r, lx - 7, 0, 14, WIN_HEIGHT, ch4::Col{236, 74, 82}, 40);
                    ch4::rectA(r, lx - 4, 0, 8, WIN_HEIGHT, ch4::Col{244, 96, 96}, blink ? 104 : 70);
                    ch4::rectA(r, lx - 2, 0, 4, WIN_HEIGHT, ch4::Col{255, 196, 176}, coreA);
                    ch4::rectA(r, lx - 1, 0, 2, WIN_HEIGHT, ch4::Col{255, 250, 236}, 255);
                    for (int k = 0; k < 4; ++k) {
                        int py2 = (frame * 9 + k * 150) % 600;
                        ch4::rectA(r, lx - 2, py2, 4, 22, ch4::Col{255, 250, 230}, blink ? 255 : 200);
                    }
                    ch4::rectA(r, lx - 7, 0, 14, 12, ch4::Col{44, 34, 40}, 255);
                    ch4::rectA(r, lx - 4, 2, 8, 7, ch4::Col{255, 160, 140}, 240);
                    ch4::rectA(r, lx - 7, WIN_HEIGHT - 12, 14, 12, ch4::Col{44, 34, 40}, 255);
                    ch4::rectA(r, lx - 4, WIN_HEIGHT - 9, 8, 7, ch4::Col{255, 160, 140}, 240);
                }
                for (int i = 0; i < 2; ++i) {
                    int ly = gy[i];
                    ch4::rectA(r, 0, ly - 7, WIN_WIDTH, 14, ch4::Col{236, 74, 82}, 40);
                    ch4::rectA(r, 0, ly - 4, WIN_WIDTH, 8, ch4::Col{244, 96, 96}, blink ? 104 : 70);
                    ch4::rectA(r, 0, ly - 2, WIN_WIDTH, 4, ch4::Col{255, 196, 176}, coreA);
                    ch4::rectA(r, 0, ly - 1, WIN_WIDTH, 2, ch4::Col{255, 250, 236}, 255);
                    for (int k = 0; k < 5; ++k) {
                        int pxs = (frame * 9 + k * 170) % 800;
                        ch4::rectA(r, pxs, ly - 2, 22, 4, ch4::Col{255, 250, 230}, blink ? 255 : 200);
                    }
                    ch4::rectA(r, 0, ly - 7, 12, 14, ch4::Col{44, 34, 40}, 255);
                    ch4::rectA(r, 2, ly - 4, 7, 8, ch4::Col{255, 160, 140}, 240);
                    ch4::rectA(r, WIN_WIDTH - 12, ly - 7, 12, 14, ch4::Col{44, 34, 40}, 255);
                    ch4::rectA(r, WIN_WIDTH - 9, ly - 4, 7, 8, ch4::Col{255, 160, 140}, 240);
                }
                for (int i = 0; i < 3; ++i) {
                    for (int j = 0; j < 2; ++j) {
                        ch4::glowDisc(r, gx[i], gy[j], 10, ch4::Col{255, 200, 170}, blink ? 70 : 44, 2);
                        ch4::discN(r, gx[i], gy[j], 3, ch4::Col{255, 250, 236}, blink ? 255 : 200, 10);
                    }
                }
            }
        }
    }

    // ---- PROLIFERATRIX: violet-black egg sac with amber dimple weak points at
    //      (400,118)/(445,196)/(355,196); shrinks & is pulled into the well when escaping. ----
    void drawPro(SDL_Renderer* r) const {
        int x = 400 + shakeX, y = 170 + shakeY;
        double shrink = pro.escaping ? (1.0 - pro.escapeTimer / 150.0) : 1.0;
        if (shrink < 0.05) shrink = 0.05;
        double esc = pro.escaping ? ch4::clampd(pro.escapeTimer / 150.0, 0.0, 1.0) : 0.0;
        int R = (int)(95 * shrink);
        ArtFX::BlendGuard g(r);

        // escape vortex: the well pulls her in
        if (esc > 0.0) {
            ch4::fillEllipse(r, x, y - 6, 150 * esc + 10, 120 * esc + 8, ch4::Col{4, 4, 9},
                             (int)(180 * esc), 28);
            ch4::ringA(r, x, y, 120 * esc + 14, ch4::Col{120, 96, 190}, (int)(70 * esc), 34);
            ch4::ringA(r, x, y, 146 * esc + 18, ch4::Col{80, 62, 140}, (int)(50 * esc), 34);
            for (int i = 0; i < 12; ++i) {
                double a = i * 2.0 * ch4::PI / 12 + esc * 2.6;
                double r0 = (R + 66) * (1.0 - 0.25 * esc);
                double r1 = r0 + 34 + 10 * std::sin(frame * 0.2 + i);
                ch4::taperQuad(r, x + r0 * std::cos(a), y + r0 * std::sin(a) * 0.86,
                               x + r1 * std::cos(a + 0.24), y + r1 * std::sin(a + 0.24) * 0.86,
                               4.0, 1.0, (i % 3 == 0) ? ch4::Col{190, 160, 246} : ch4::Col{110, 88, 176},
                               (int)(50 + 100 * esc));
            }
            ch4::glowDisc(r, x, y, 40 + 26 * esc, ch4::Col{170, 140, 240}, (int)(26 + 70 * esc), 3);
        } else {
            ch4::glowDisc(r, x, y, R + 36, ch4::Col{96, 74, 160}, 34, 3);
            for (int k = 0; k < 3; ++k) {
                double rx = R + 14 + ((frame / 3 + k * 22) % 42);
                ch4::arcA(r, x, y, rx, rx * 0.74, 0.0, 0.0, 2.0 * ch4::PI,
                          ch4::Col{140, 118, 206}, 42 - k * 12, 30);
            }
        }

        // tentacles behind the egg (tapering, swaying; retract while escaping)
        for (int i = 0; i < 8; ++i) {
            double a = i * ch4::PI / 4 + pro.spinAngle * (1.0 + esc * 2.5);
            double sway = 0.22 * std::sin(frame * 0.06 + i * 1.3);
            double r0 = R * 0.58;
            double r1 = (R + 32) * (1.0 - 0.45 * esc);
            double r2 = (R + 62) * (1.0 - 0.55 * esc);
            if (r2 < R * 0.7) r2 = R * 0.7;
            double x0 = x + r0 * std::cos(a), y0 = y + r0 * std::sin(a) * 0.86;
            double x1 = x + r1 * std::cos(a + sway), y1 = y + r1 * std::sin(a + sway) * 0.86;
            double x2 = x + r2 * std::cos(a + sway * 2.0), y2 = y + r2 * std::sin(a + sway * 2.0) * 0.86;
            ch4::taperQuad(r, x0, y0, x1, y1, 10.0 * shrink + 2.0, 6.0 * shrink + 1.0, ch4::Col{42, 26, 66}, 245);
            ch4::taperQuad(r, x1, y1, x2, y2, 6.0 * shrink + 1.0, 1.6, ch4::Col{56, 34, 84}, 235);
            ch4::lineA(r, x0, y0 - 2, x1, y1 - 2, ch4::Col{112, 88, 178}, 130);
            ch4::glowDisc(r, x2, y2, 8, ch4::Col{196, 168, 246}, 70, 2);
            ch4::discN(r, x2, y2, 2.6, ch4::Col{226, 208, 255}, 220, 10);
        }

        // the egg: layered violet-black membrane
        {
            ch4::fillEllipse(r, x, y, R, R * 0.82, ch4::Col{20, 13, 30}, 255, 32);
            ch4::arcA(r, x, y, R, R * 0.82, 0.0, ch4::PI * 1.02, ch4::PI * 1.78, ch4::Col{150, 128, 214}, 190, 26);
            ch4::arcA(r, x, y, R - 3, R * 0.82 - 2, 0.0, ch4::PI * 1.06, ch4::PI * 1.62, ch4::Col{206, 190, 248}, 120, 22);
            ch4::arcA(r, x, y, R - 1, R * 0.82 - 1, 0.0, -0.35, 0.95, ch4::Col{6, 4, 10}, 200, 20);
            ch4::fillEllipse(r, x, y + R * 0.06, R * 0.72, R * 0.58, ch4::Col{48, 32, 76}, 220, 28);
            ch4::fillEllipse(r, x, y + R * 0.14, R * 0.5, R * 0.38, ch4::Col{74, 48, 106}, 150, 24);
            for (int i = 0; i < 8; ++i) {   // veins from the crown
                double a = i * ch4::PI / 4 + 0.35 + pro.spinAngle * 0.4;
                double rr = R * (0.34 + 0.5 * ch4::hash01(i * 7 + 3));
                ch4::lineA(r, x + R * 0.18 * std::cos(a), y + R * 0.14 * std::sin(a),
                           x + rr * std::cos(a + 0.22), y + rr * 0.84 * std::sin(a + 0.22),
                           (i % 3 == 0) ? ch4::Col{118, 40, 54} : ch4::Col{88, 66, 128}, 130);
            }
            for (int i = 0; i < 8; ++i) {   // subtle diamond membrane scales
                double a = i * ch4::PI / 4 + pro.spinAngle;
                int sx2 = x + (int)std::lround(R * 0.58 * std::cos(a));
                int sy2 = y + (int)std::lround(R * 0.48 * std::sin(a));
                SDL_Point p[4] = {{sx2 - 8, sy2}, {sx2, sy2 - 9}, {sx2 + 8, sy2}, {sx2, sy2 + 9}};
                ch4::polyA(r, p, 4, ch4::Col{46, 32, 70}, 235);
                ch4::lineA(r, p[0].x, p[0].y, p[1].x, p[1].y, ch4::Col{116, 92, 172}, 120);
                ch4::lineA(r, p[1].x, p[1].y, p[2].x, p[2].y, ch4::Col{72, 54, 110}, 120);
            }
            ch4::arcA(r, x, y, R * 0.82, R * 0.66, 0.0, ch4::PI * 1.14, ch4::PI * 1.42, ch4::Col{214, 200, 250}, 110, 12);
            ch4::discN(r, x - R * 0.44, y - R * 0.4, 4, ch4::Col{214, 200, 250}, 130, 10);
            for (int i = 0; i < 5; ++i) {   // pustule bumps low on the sac
                double a = 0.4 + i * 0.55;
                double bx = x + R * 0.58 * std::cos(a), by = y + R * 0.5 * std::sin(a) + R * 0.12;
                ch4::discN(r, bx, by, 6.5, ch4::Col{34, 22, 52}, 240, 12);
                ch4::discN(r, bx - 1, by - 1, 3.2, ch4::Col{76, 56, 110}, 200, 10);
            }
        }

        // three amber dimples (weak points; exact hit positions when not escaping)
        for (int i = 0; i < 3; ++i) {
            double dx, dy; proDimplePos(i, dx, dy);
            int dxx = (int)(x + (dx - 400.0) * shrink);
            int dyy = (int)(y + (dy - 170.0) * shrink);
            if (pro.dimpleHp[i] <= 0) {
                ch4::weakDead(r, dxx, dyy, 12, i + 2);
                continue;
            }
            ch4::weakAmber(r, dxx, dyy, 14, (frame / 6 + i * 2) % 4);
        }

        // escaping collapse flash
        if (esc > 0.78) {
            double k = (esc - 0.78) / 0.22;
            ch4::glowDisc(r, x, y, 30 + 40 * k, ch4::Col{214, 196, 255}, (int)(30 + 80 * k), 3);
            ch4::ringA(r, x, y, 20 + 70 * k, ch4::Col{224, 210, 255}, (int)(160 * (1.0 - k) + 40), 26);
        }
    }

    // one tide ring: tilted elliptical halo + amber-gold weak-point core at the exact hit centre
    void drawTideRing(SDL_Renderer* r, int x, int y, int i, double a, int alpha) const {
        int rx = x + (int)std::lround(70 * std::cos(a));
        int ry = y + (int)std::lround(70 * std::sin(a));
        double tilt = i * ch4::PI / 4;
        bool front = alpha > 200;
        ch4::glowDisc(r, rx, ry, 20, ch4::C_AMBER, front ? 54 : 36, 2);
        ch4::arcA(r, rx, ry, 20, 12, tilt, 0.0, 2.0 * ch4::PI,
                  front ? ch4::Col{150, 198, 232} : ch4::Col{108, 154, 190}, front ? 210 : 150, 24);
        ch4::arcA(r, rx, ry, 16, 9.5, tilt, -0.6, 1.5, ch4::Col{214, 240, 252}, front ? 230 : 160, 16);
        ch4::arcA(r, rx, ry, 16, 9.5, tilt, ch4::PI - 0.6, ch4::PI + 1.5, ch4::Col{170, 214, 240}, front ? 170 : 110, 14);
        ch4::ringA(r, rx, ry, 10.5, ch4::Col{126, 88, 44}, front ? 220 : 170, 18);
        ch4::ringA(r, rx, ry, 9.5, ch4::C_AMBER, front ? 235 : 190, 18);
        ch4::discN(r, rx, ry, 6.2, ch4::C_AMBER, 255, 16);
        ch4::discN(r, rx, ry, 4.2, ch4::C_AMBER_HI, 255, 14);
        ch4::discN(r, rx, ry, 2.2, ch4::Col{255, 252, 240}, 255, 10);
        for (int k = 0; k < 2; ++k) {   // small tide beads orbiting opposite
            double ba = a * 1.8 + k * ch4::PI + frame * 0.05;
            ch4::dotA(r, rx + (int)std::lround(20 * std::cos(ba)),
                      ry + (int)std::lround(12 * std::sin(ba + tilt)), ch4::Col{196, 232, 250}, front ? 200 : 130);
        }
    }

    // ---- THE WELL: cold black hole + warm photon ring in a glass containment shell;
    //      four orbiting tide-ring weak points; seam core at (400,200); shatter sequence. ----
    void drawWell(SDL_Renderer* r) const {
        int x = 400 + shakeX, y = 200 + shakeY;
        ArtFX::BlendGuard g(r);
        if (well.state == 2) {
            // shattering glass shell: cold void + escaping warm well-light + crack web + shards
            int n = well.crackTimer;
            ch4::rectA(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, ch4::Col{6, 6, 12}, 255);
            double u = ch4::clampd(n / 180.0, 0.0, 1.0);
            ch4::glowDisc(r, x, y, 150, ch4::Col{72, 60, 150}, (int)(42 * (1.0 - 0.4 * u)) + 10, 3);
            ch4::glowDisc(r, x, y, 86 - 20 * u, ch4::Col{255, 206, 148}, (int)(120 * (1.0 - 0.5 * u)), 3);
            for (int i = 0; i < 26; ++i) {   // sparse cold stars in the opened void
                int sx2 = (int)(ch4::hash01(i * 37 + 3) * WIN_WIDTH);
                int sy2 = (int)(ch4::hash01(i * 53 + 9) * WIN_HEIGHT);
                ch4::dotA(r, sx2, sy2, ch4::Col{160, 184, 226}, 100 + (i % 3) * 30);
            }
            for (int i = 0; i < 18; ++i) {   // radial crack web (jagged, expanding)
                double a = i * 2.0 * ch4::PI / 18 + ch4::hash01(i * 11 + 5) * 0.5;
                double r1 = 26 + n * 1.15 + (i % 4) * 14;
                if (r1 > 360) r1 = 360;
                double px0 = x + 14 * std::cos(a), py0 = y + 14 * std::sin(a);
                double midx = x + r1 * 0.55 * std::cos(a + 0.1), midy = y + r1 * 0.55 * std::sin(a + 0.1);
                double px1 = x + r1 * std::cos(a + 0.04), py1 = y + r1 * std::sin(a + 0.04);
                ch4::lineA(r, px0, py0, midx, midy, ch4::Col{214, 234, 255}, 190);
                ch4::lineA(r, midx, midy, px1, py1, ch4::Col{186, 214, 248}, 170);
                if (i % 2 == 0) {
                    ch4::lineA(r, midx, midy, midx + r1 * 0.3 * std::cos(a + 0.5),
                               midy + r1 * 0.3 * std::sin(a + 0.5), ch4::Col{170, 204, 244}, 120);
                }
            }
            for (int k = 0; k < 3; ++k) {   // expanding fracture rings
                int rr = 30 + k * 28 + n / 2;
                ch4::ringA(r, x, y, rr, ch4::Col{200, 226, 255}, 110 - k * 26, 36);
            }
            for (int i = 0; i < 18; ++i) {   // flying glass shards (polygonal, cold + a few warm)
                double a = i * 0.72 + ch4::hash01(i * 7 + 3) * 0.6;
                double rr = 34 + std::fmod(n * (1.8 + (i % 3) * 0.4) + i * 17.0, 250.0);
                double sx2 = x + rr * std::cos(a), sy2 = y + rr * std::sin(a);
                double sz = 4.0 + (i % 4) * 2.2;
                double rot = a + n * 0.03 + i;
                SDL_Point sh[4];
                for (int q = 0; q < 4; ++q) {
                    double qa = rot + q * 1.45;
                    double qr = (q == 1) ? sz * 0.5 : sz;
                    sh[q].x = (int)std::lround(sx2 + qr * std::cos(qa));
                    sh[q].y = (int)std::lround(sy2 + qr * std::sin(qa));
                }
                ch4::Col sc = (i % 5 == 0) ? ch4::Col{255, 220, 160} : ch4::Col{170, 206, 240};
                ch4::polyA(r, sh, 4, sc, 185);
                ch4::lineA(r, sh[0].x, sh[0].y, sh[1].x, sh[1].y, ch4::Col{240, 250, 255}, 210);
            }
            // bright breach at the centre (life escaping the shell)
            int coreR = 16 + (int)(10 * std::sin(n * 0.12));
            ch4::glowDisc(r, x, y, 60, ch4::Col{255, 226, 170}, 96, 3);
            ch4::discN(r, x, y, coreR + 8, ch4::Col{255, 206, 140}, 170, 20);
            ch4::discN(r, x, y, coreR, ch4::Col{255, 244, 214}, 240, 18);
            ch4::discN(r, x, y, coreR * 0.5, ch4::Col{255, 255, 250}, 255, 12);
            for (int i = 0; i < 8; ++i) {
                double a = i * ch4::PI / 4 + n * 0.02;
                ch4::lineA(r, x + coreR * 1.2 * std::cos(a), y + coreR * 1.2 * std::sin(a),
                           x + coreR * 2.4 * std::cos(a), y + coreR * 2.4 * std::sin(a),
                           ch4::Col{255, 236, 190}, 170);
            }
            if (well.flashTimer > 0) {
                // 井壳碎裂 60f 整屏白：reduce-flash 时压到 35%（206→77），保留节拍仍可读
                SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)effFlashAlpha(well.flashTimer));
                SDL_Rect full = {0, 0, WIN_WIDTH, WIN_HEIGHT};
                SDL_RenderFillRect(r, &full);
            }
            return;
        }
        bool seamOpen = well.seamOpen;

        // back tide rings (upper half of the orbit, behind the shell)
        for (int i = 0; i < 4; ++i) {
            if (!well.ringAlive[i]) continue;
            double a = well.ringAngle[i] * ch4::D2R;
            if (std::sin(a) >= 0) continue;
            drawTideRing(r, x, y, i, a, 150);
        }

        // black hole: shadow, cool lensing, warm photon ring
        {
            int pulse = (frame / 8) % 3;
            ch4::glowDisc(r, x, y, 78, ch4::Col{2, 2, 5}, 110, 3);
            ch4::arcA(r, x, y, 62, 58, 0.0, ch4::PI * 1.06, ch4::PI * 1.72, ch4::Col{152, 190, 244}, 110, 26);
            ch4::arcA(r, x, y, 68, 64, 0.0, ch4::PI * 1.12, ch4::PI * 1.6, ch4::Col{112, 148, 214}, 70, 22);
            ch4::arcA(r, x, y, 76, 70, 0.0, -0.5, 0.55, ch4::Col{200, 220, 250}, 66, 18);
            for (int k = 0; k < 3; ++k) {   // back accretion arcs
                ch4::arcA(r, x, y, 58 + k * 7, 20 + k * 4, -0.10, ch4::PI, 2.0 * ch4::PI,
                          ch4::Col{255, 200 - k * 22, 136 - k * 24}, 120 - k * 28, 30);
            }
            ch4::discN(r, x, y, 42, ch4::Col{1, 1, 4}, 255, 30);
            ch4::discN(r, x, y, 40, ch4::Col{0, 0, 0}, 255, 28);
            ch4::ringA(r, x, y, 41.5, ch4::Col{86, 66, 54}, 200, 28);
            ch4::ringA(r, x, y, 44, ch4::Col{240, 164, 92}, 150, 30);
            ch4::ringA(r, x, y, 46, ch4::Col{255, 196, 126}, 90, 30);
            ch4::arcA(r, x, y, 44, 44, 0.0, -0.30, 1.15, ch4::Col{255, 226, 176}, 235, 20);
            ch4::arcA(r, x, y, 46.5, 46.5, 0.0, -0.05, 0.85, ch4::Col{255, 244, 214}, 210, 16);
            ch4::arcA(r, x, y, 48, 48, 0.0, 0.65, 1.6, ch4::Col{255, 176, 108}, 130, 18);
            ch4::ringA(r, x, y, 42.5, ch4::Col{255, 236, 206}, 120 + pulse * 26, 26);
        }

        // glass containment shell
        {
            ch4::discN(r, x, y, 95, ch4::Col{38, 56, 92}, 26, 32);
            ch4::discN(r, x, y, 88, ch4::Col{48, 66, 104}, 16, 30);
            ch4::ringA(r, x, y, 95, ch4::Col{168, 204, 234}, 195, 44);
            ch4::ringA(r, x, y, 90, ch4::Col{116, 158, 202}, 120, 40);
            ch4::arcA(r, x, y, 91, 91, 0.0, ch4::PI * 1.12, ch4::PI * 1.66, ch4::Col{224, 242, 255}, 175, 26);
            ch4::arcA(r, x, y, 86, 86, 0.0, ch4::PI * 1.18, ch4::PI * 1.46, ch4::Col{240, 250, 255}, 110, 16);
            ch4::arcA(r, x, y, 88, 88, 0.0, -0.32, 0.72, ch4::Col{8, 10, 18}, 130, 20);
            ch4::arcA(r, x, y, 92, 92, 0.0, 0.95, 1.42, ch4::Col{150, 130, 220}, 70, 16);
            ch4::arcA(r, x, y, 74, 74, 0.0, ch4::PI * 1.2, ch4::PI * 1.42, ch4::Col{206, 230, 250}, 70, 14);
            ch4::dotA(r, x - 54, y - 58, ch4::Col{240, 250, 255}, 190);
            ch4::dotA(r, x - 49, y - 63, ch4::Col{206, 232, 250}, 140);
        }

        // seam cracks + bright seam core (when the four tide rings are down)
        if (seamOpen) {
            double dmg = 1.0 - ch4::clampd((double)well.seamHp / (double)(well.seamMaxHp > 0 ? well.seamMaxHp : 1), 0.0, 1.0);
            for (int i = 0; i < 8; ++i) {   // glass fracture web radiating through the shell
                double a = i * ch4::PI / 4 + 0.28;
                double r1 = 62.0 + 26.0 * dmg + (i % 2) * 8;
                double mx = x + r1 * 0.55 * std::cos(a + 0.12), my = y + r1 * 0.55 * std::sin(a + 0.12);
                double ex = x + r1 * std::cos(a), ey = y + r1 * std::sin(a);
                ch4::lineA(r, x + 44 * std::cos(a), y + 44 * std::sin(a), mx, my, ch4::Col{214, 236, 255}, 190);
                ch4::lineA(r, mx, my, ex, ey, ch4::Col{176, 210, 244}, 160);
                if (i % 2 == 0) {
                    ch4::lineA(r, mx, my, mx + 14 * std::cos(a + 0.7), my + 14 * std::sin(a + 0.7),
                               ch4::Col{190, 220, 250}, 130);
                }
            }
            int pulse = (frame / 5) % 4;
            ch4::glowDisc(r, x, y, 46, ch4::Col{255, 210, 140}, 70, 3);
            for (int i = 0; i < 4; ++i) {   // glowing seam cross (hit r30 at exact centre)
                double a = i * ch4::PI / 2 + 0.14;
                double ex = x + 52 * std::cos(a), ey = y + 52 * std::sin(a);
                ch4::taperQuad(r, x, y, ex, ey, 5.0, 1.5, ch4::Col{255, 214, 150}, 140);
                ch4::lineA(r, x, y, ex, ey, ch4::Col{255, 244, 214}, 235);
                ch4::glowDisc(r, ex, ey, 6, ch4::C_AMBER, 100, 2);
            }
            for (int i = 0; i < 4; ++i) {
                double a = ch4::PI / 4 + i * ch4::PI / 2 + 0.14;
                ch4::lineA(r, x + 30 * std::cos(a), y + 30 * std::sin(a),
                           x + 42 * std::cos(a), y + 42 * std::sin(a), ch4::Col{255, 226, 174}, 180);
            }
            ch4::ringA(r, x, y, 28 + pulse, ch4::C_AMBER, 130, 28);
            ch4::discN(r, x, y, 18, ch4::Col{255, 198, 120}, 210, 20);
            ch4::discN(r, x, y, 13, ch4::Col{255, 236, 194}, 255, 18);
            ch4::discN(r, x, y, 7, ch4::Col{255, 252, 240}, 255, 14);
        }

        // front tide rings (lower half of the orbit, in front of the shell)
        for (int i = 0; i < 4; ++i) {
            if (!well.ringAlive[i]) continue;
            double a = well.ringAngle[i] * ch4::D2R;
            if (std::sin(a) < 0) continue;
            drawTideRing(r, x, y, i, a, 255);
        }
        // ambient motes near the shell
        for (int i = 0; i < 8; ++i) {
            double a = i * 0.79 + frame * 0.008;
            double rr = 104 + (i % 3) * 14;
            int mx = x + (int)std::lround(rr * std::cos(a));
            int my = y + (int)std::lround(rr * 0.82 * std::sin(a));
            ch4::rectA(r, mx, my, 2, 2, (i % 3 == 0) ? ch4::Col{206, 186, 246} : ch4::Col{170, 204, 242},
                       70 + (i % 4) * 26);
        }
    }

    // ---- RESCUE: collapsing core chamber, restrained crimson alarm, amber extraction beam,
    //      Bryssa's broken trainer + mint life-sign pulse. ----
    void drawRescue(SDL_Renderer* r) const {
        ch4::vGradient(r, ch4::Col{7, 7, 11}, ch4::Col{17, 9, 12}, 14);
        ArtFX::BlendGuard g(r);
        // cool haze + faint warm floor bounce (cheap layered discs; keeps Rescue draw < 2.5 ms)
        ch4::discN(r, 400, 300, 160, ch4::Col{34, 30, 36}, 14, 18);
        ch4::discN(r, 400, 300, 104, ch4::Col{42, 36, 40}, 16, 16);
        ch4::discN(r, 400, 420, 120, ch4::Col{64, 36, 32}, 16, 16);
        ch4::discN(r, 400, 448, 74, ch4::Col{84, 44, 34}, 16, 14);
        // far chamber bulkhead: cold steel ribs + collapsed trusses in the upper corners
        for (int k = 0; k < 3; ++k) {
            int y = 132 + k * 28;
            ch4::lineA(r, 92, y, 708, y, ch4::Col{48, 56, 68}, 90);
            ch4::lineA(r, 92, y + 2, 708, y + 2, ch4::Col{12, 14, 18}, 150);
        }
        {
            SDL_Point trL[5] = {{0, 0}, {214, 0}, {180, 26}, {96, 62}, {0, 88}};
            SDL_Point trR[5] = {{800, 0}, {586, 0}, {620, 26}, {704, 62}, {800, 88}};
            ch4::polyA(r, trL, 5, ch4::Col{20, 22, 28}, 235);
            ch4::polyA(r, trR, 5, ch4::Col{20, 22, 28}, 235);
            ch4::lineA(r, 214, 0, 180, 26, ch4::Col{94, 110, 128}, 140);
            ch4::lineA(r, 180, 26, 96, 62, ch4::Col{76, 90, 106}, 120);
            ch4::lineA(r, 96, 62, 0, 88, ch4::Col{58, 70, 84}, 110);
            ch4::lineA(r, 586, 0, 620, 26, ch4::Col{94, 110, 128}, 140);
            ch4::lineA(r, 620, 26, 704, 62, ch4::Col{76, 90, 106}, 120);
            ch4::lineA(r, 704, 62, 800, 88, ch4::Col{58, 70, 84}, 110);
        }
        // far gantry beams
        for (int k = 0; k < 2; ++k) {
            int gy = k == 0 ? 96 : 420;
            ch4::rectA(r, 0, gy, WIN_WIDTH, 10, ch4::Col{24, 28, 36}, 240);
            ch4::lineA(r, 0, gy, WIN_WIDTH, gy, ch4::Col{92, 108, 126}, 140);
            ch4::lineA(r, 0, gy + 9, WIN_WIDTH, gy + 9, ch4::Col{6, 8, 12}, 230);
            for (int x = 30; x < WIN_WIDTH; x += 58) ch4::dotA(r, x, gy + 4, ch4::Col{134, 152, 170}, 180);
        }
        // side pylons with pulsing emergency strips (restrained crimson)
        for (int side = 0; side < 2; ++side) {
            int dir = side == 0 ? 1 : -1;
            int edge = side == 0 ? 0 : WIN_WIDTH;
            SDL_Point py[5] = {
                {edge, -10}, {edge + dir * 86, -10}, {edge + dir * 64, 300},
                {edge + dir * 88, 610}, {edge, 610}
            };
            ch4::polyA(r, py, 5, ch4::Col{20, 22, 28}, 255);
            ch4::lineA(r, edge + dir * 86, -10, edge + dir * 64, 300, ch4::Col{86, 100, 118}, 150);
            ch4::lineA(r, edge + dir * 64, 300, edge + dir * 88, 610, ch4::Col{64, 78, 94}, 130);
            for (int k = 0; k < 4; ++k) {
                int yy = 60 + k * 110;
                ch4::lineA(r, edge + dir * 12, yy, edge + dir * 76, yy + 8, ch4::Col{42, 48, 58}, 200);
                ch4::dotA(r, edge + dir * 70, yy + 8, ch4::Col{128, 144, 160}, 160);
            }
            int blink = ((frame / 10) + side) % 2;
            int aa = blink ? 190 : 110;
            ch4::glowDisc(r, edge + dir * 34, 210, 44, ch4::C_CRIMSON, aa / 6, 3);
            ch4::rectA(r, side == 0 ? 30 : 762, 120, 8, 200, ch4::Col{42, 22, 24}, 255);
            ch4::rectA(r, side == 0 ? 31 : 763, 124, 6, 192, ch4::C_CRIMSON, aa);
            ch4::rectA(r, side == 0 ? 33 : 764, 130, 2, 180, ch4::C_CRIM_HI, aa);
        }
        // foreground wreckage in the lower corners
        {
            SDL_Point l[6] = {{0, 610}, {0, 500}, {46, 476}, {126, 512}, {168, 566}, {150, 610}};
            SDL_Point rr2[6] = {{800, 610}, {800, 492}, {752, 470}, {676, 508}, {634, 566}, {652, 610}};
            ch4::polyA(r, l, 6, ch4::Col{18, 20, 26}, 255);
            ch4::polyA(r, rr2, 6, ch4::Col{18, 20, 26}, 255);
            ch4::lineA(r, 46, 476, 126, 512, ch4::Col{88, 104, 122}, 140);
            ch4::lineA(r, 752, 470, 676, 508, ch4::Col{88, 104, 122}, 120);
            ch4::lineA(r, 0, 500, 46, 476, ch4::Col{60, 72, 88}, 130);
            ch4::lineA(r, 800, 492, 752, 470, ch4::Col{60, 72, 88}, 120);
            for (int i = 0; i < 5; ++i) {
                ch4::dotA(r, 24 + i * 16 + (i % 2) * 6, 528 - i * 5, ch4::Col{224, 130, 78}, 150);
                ch4::dotA(r, 776 - i * 16, 522 - i * 5, ch4::Col{224, 130, 78}, 140);
            }
        }
        // foreground deck clutter: fallen girder, snapped cables, low smoke, embers
        {
            ch4::fillEllipse(r, 400, 574, 300, 46, ch4::Col{10, 9, 12}, 170, 30);
            SDL_Point g[4] = {{236, 566}, {560, 548}, {566, 562}, {244, 582}};
            ch4::polyA(r, g, 4, ch4::Col{26, 26, 32}, 245);
            ch4::lineA(r, 238, 566, 560, 548, ch4::Col{92, 100, 112}, 130);
            ch4::lineA(r, 244, 582, 566, 562, ch4::Col{5, 5, 8}, 230);
            for (int k = 0; k < 5; ++k) ch4::dotA(r, 270 + k * 58, 570 - k * 3, ch4::Col{130, 140, 152}, 160);
            for (int k = 0; k < 4; ++k) {   // snapped cables hanging from the gantry
                int cx0 = 120 + k * 150;
                ch4::lineA(r, cx0, 420, cx0 + 10, 452, ch4::Col{40, 46, 56}, 210);
                ch4::lineA(r, cx0 + 10, 452, cx0 - 2, 482 + (k % 2) * 16, ch4::Col{34, 40, 50}, 200);
                ch4::dotA(r, cx0 - 2, 482 + (k % 2) * 16, ch4::Col{196, 128, 84}, 160);
            }
            for (int k = 0; k < 4; ++k) {   // low smoke along the deck
                double sx = 200 + k * 120 + std::sin(frame * 0.03 + k * 1.6) * 10;
                double sy = 520 + (k % 2) * 14;
                ch4::discN(r, sx, sy, 26 - k * 3, ch4::Col{66, 54, 56}, 22, 16);
                ch4::discN(r, sx + 18, sy - 8, 16, ch4::Col{76, 62, 62}, 18, 14);
            }
            for (int k = 0; k < 6; ++k) {   // scattered deck embers
                int ex = 180 + k * 84 + (k % 2) * 14;
                int ey = 548 + (k * 7) % 16;
                ch4::glowDisc(r, ex, ey, 7, ch4::C_AMBER, 44, 2);
                ch4::rectA(r, ex - 1, ey - 1, 2, 2, ch4::C_AMBER_HI, 190);
            }
        }
        // falling dust / embers
        for (int i = 0; i < 14; ++i) {
            double px = 70 + ch4::hash01(i * 31 + 7) * 660;
            double py = std::fmod(ch4::hash01(i * 47 + 13) * 640.0 + frame * (0.6 + (i % 3) * 0.4), 640.0);
            int aa = 40 + (int)(ch4::hash01(i * 17 + 5) * 90);
            ch4::rectA(r, (int)px, (int)py, 2, 2, (i % 4 == 0) ? ch4::C_AMBER : ch4::Col{206, 104, 82}, aa);
        }
        // restrained crimson alarm wash — same alpha formula, now actually blended (was NONE/opaque)
        {
            int a = effFlashAlpha((frame / 10) % 2 ? 40 : 22);   // 无障碍：救援段红闪同样按 35% 保留节拍
            ch4::rectA(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, ch4::Col{232, 56, 54}, a);
        }
        // extraction beam from above: layered soft cone + bright core (amber = rescue / exit)
        {
            for (int i = 0; i < 5; ++i) {
                double topH = 42.0 - i * 6.0;
                double botH = 106.0 - i * 17.0;
                double botY = 352.0 - i * 14.0;
                SDL_Point beam[4] = {
                    {(int)std::lround(400 - topH), -8}, {(int)std::lround(400 + topH), -8},
                    {(int)std::lround(400 + botH), (int)botY}, {(int)std::lround(400 - botH), (int)botY}
                };
                ch4::polyA(r, beam, 4, (i >= 4) ? ch4::C_AMBER_HI : ch4::C_AMBER, 5 + i);
            }
            ch4::lineA(r, 362, 0, 316, 340, ch4::C_AMBER, 70);
            ch4::lineA(r, 438, 0, 484, 340, ch4::C_AMBER, 70);
            ch4::lineA(r, 382, 0, 356, 340, ch4::C_AMBER_HI, 46);
            ch4::lineA(r, 418, 0, 444, 340, ch4::C_AMBER_HI, 46);
            // extraction ring on the deck under the trainer
            ch4::arcA(r, 400, 316, 74, 20, 0.0, 0.0, 2.0 * ch4::PI, ch4::C_AMBER, 90, 30);
            ch4::arcA(r, 400, 316, 58, 15, 0.0, 0.0, 2.0 * ch4::PI, ch4::C_AMBER_HI, 70, 26);
            ch4::glowDisc(r, 400, 300, 64, ch4::C_AMBER, 18, 3);
            for (int i = 0; i < 6; ++i) {
                int py2 = 320 - ((frame * 2 + i * 47) % 280);
                int spread = (int)((320 - py2) * 0.16);
                ch4::dotA(r, 400 + ((i % 2) ? spread : -spread) + (int)std::lround(std::sin(frame * 0.05 + i) * 6),
                          py2, ch4::C_AMBER_HI, 150);
            }
        }
        // Bryssa's broken trainer + life-sign pulse (focal point; kept brighter than the warm beam)
        {
            int x = 400, y = 264 + (int)std::lround(std::sin(frame * 0.045) * 2.0);
            // cool separation glow behind the hull so the ice-silver reads against the warm beam
            ch4::glowDisc(r, x, y, 62, ch4::Col{86, 150, 180}, 26, 3);
            ch4::fillEllipse(r, x, y + 34, 52, 12, ch4::Col{8, 8, 10}, 170, 20);
            // left wing (intact, drooping)
            SDL_Point lw[6] = {{x - 5, y - 5}, {x - 18, y + 2}, {x - 34, y + 10}, {x - 36, y + 17}, {x - 20, y + 20}, {x - 8, y + 12}};
            ch4::polyA(r, lw, 6, ch4::Col{96, 114, 134}, 255);
            SDL_Point lwLit[5] = {{x - 5, y - 5}, {x - 18, y + 2}, {x - 34, y + 10}, {x - 32, y + 12}, {x - 8, y + 1}};
            ch4::polyA(r, lwLit, 5, ch4::Col{170, 194, 214}, 255);
            ch4::lineA(r, x - 5, y - 5, x - 18, y + 2, ch4::Col{248, 253, 255}, 250);
            ch4::lineA(r, x - 18, y + 2, x - 34, y + 10, ch4::Col{220, 238, 250}, 230);
            ch4::lineA(r, x - 14, y + 8, x - 28, y + 13, ch4::Col{112, 204, 222}, 180);
            ch4::rectA(r, x - 12, y + 4, 5, 3, ch4::Col{246, 198, 126}, 230);
            // right wing (snapped)
            SDL_Point rw[6] = {{x + 5, y - 5}, {x + 16, y + 1}, {x + 26, y + 7}, {x + 23, y + 13}, {x + 14, y + 17}, {x + 7, y + 11}};
            ch4::polyA(r, rw, 6, ch4::Col{84, 100, 118}, 255);
            ch4::lineA(r, x + 5, y - 5, x + 16, y + 1, ch4::Col{232, 246, 255}, 240);
            ch4::lineA(r, x + 16, y + 1, x + 26, y + 7, ch4::Col{178, 206, 228}, 190);
            SDL_Point brk[4] = {{x + 26, y + 7}, {x + 32, y + 14}, {x + 27, y + 19}, {x + 21, y + 14}};
            ch4::polyA(r, brk, 4, ch4::Col{62, 74, 90}, 255);
            ch4::lineA(r, x + 26, y + 7, x + 32, y + 14, ch4::Col{212, 234, 250}, 200);
            ch4::lineA(r, x + 32, y + 14, x + 27, y + 19, ch4::Col{132, 156, 176}, 170);
            ch4::fillEllipse(r, x + 42, y + 28, 9, 5, ch4::Col{60, 72, 86}, 245, 14, 0.5);
            ch4::lineA(r, x + 36, y + 22, x + 44, y + 26, ch4::Col{112, 132, 152}, 160);
            ch4::discN(r, x + 22, y + 6, 7, ch4::Col{26, 24, 28}, 180, 12);
            ch4::discN(r, x - 16, y + 8, 5, ch4::Col{32, 28, 30}, 160, 10);
            // fuselage (ice-silver trainer, nose up, cracked)
            SDL_Point fu[8] = {
                {x, y - 26}, {x + 5, y - 12}, {x + 7, y + 2}, {x + 6, y + 15},
                {x + 3, y + 22}, {x - 3, y + 22}, {x - 6, y + 15}, {x - 6, y - 3}
            };
            ch4::polyA(r, fu, 8, ch4::Col{176, 192, 208}, 255);
            SDL_Point ful[6] = {{x, y - 26}, {x - 5, y - 12}, {x - 6, y - 3}, {x - 6, y + 15}, {x - 3, y + 22}, {x, y + 22}};
            ch4::polyA(r, ful, 6, ch4::Col{236, 244, 250}, 255);
            ch4::lineA(r, x, y - 26, x - 5, y - 12, ch4::Col{255, 255, 255}, 255);
            ch4::lineA(r, x - 5, y - 12, x - 6, y - 3, ch4::Col{232, 244, 252}, 235);
            ch4::lineA(r, x, y - 26, x + 5, y - 12, ch4::Col{196, 216, 232}, 220);
            ch4::lineA(r, x + 5, y - 12, x + 6, y + 2, ch4::Col{132, 156, 178}, 190);
            ch4::lineA(r, x - 4, y + 2, x + 2, y + 8, ch4::Col{44, 52, 64}, 220);
            ch4::lineA(r, x + 2, y + 8, x - 1, y + 14, ch4::Col{44, 52, 64}, 200);
            ch4::lineA(r, x + 3, y - 6, x + 5, y + 1, ch4::Col{52, 60, 74}, 190);
            // broken canopy (dark frame + cracked cyan glass)
            SDL_Point cf[5] = {{x, y - 17}, {x + 5, y - 11}, {x + 4, y - 3}, {x - 4, y - 3}, {x - 5, y - 11}};
            ch4::polyA(r, cf, 5, ch4::Col{8, 12, 18}, 255);
            SDL_Point cg[4] = {{x, y - 15}, {x + 3, y - 11}, {x + 2, y - 5}, {x - 3, y - 5}};
            ch4::polyA(r, cg, 4, ch4::Col{84, 188, 214}, 250);
            ch4::lineA(r, x - 2, y - 13, x + 1, y - 8, ch4::Col{12, 20, 28}, 230);
            ch4::lineA(r, x + 2, y - 12, x - 1, y - 6, ch4::Col{12, 20, 28}, 210);
            ch4::dotA(r, x - 1, y - 11, ch4::Col{236, 252, 255}, 250);
            // dead engine + broken nacelle
            ch4::rectA(r, x - 4, y + 19, 8, 6, ch4::Col{30, 38, 50}, 255);
            SDL_Point nac[5] = {{x - 30, y + 15}, {x - 22, y + 11}, {x - 16, y + 15}, {x - 20, y + 21}, {x - 28, y + 22}};
            ch4::polyA(r, nac, 5, ch4::Col{68, 82, 98}, 255);
            ch4::lineA(r, x - 30, y + 15, x - 22, y + 11, ch4::Col{184, 206, 224}, 190);
            // life-sign pulse: Bryssa is alive inside (mint = awake/signal)
            int pp = (frame / 9) % 4;
            ch4::ringA(r, x, y - 2, 36 + pp * 3, ch4::C_MINT, 150 - pp * 30, 26);
            ch4::ringA(r, x, y - 2, 27 + pp * 2, ch4::Col{166, 244, 212}, 105 - pp * 20, 22);
            ch4::glowDisc(r, x, y - 2, 18, ch4::C_MINT, 34, 2);
            int hb = frame % 40;
            if (hb < 10) {
                int k = hb < 3 ? hb : (hb < 6 ? 5 - hb + 2 : 0);
                if (k > 0) ch4::glowDisc(r, x, y - 11, 9 + k * 2, ch4::C_MINT, 130, 2);
            }
            // sparks at the broken wing
            int sp = (frame / 7) % 4;
            if (sp < 2) {
                int sx2 = x + 30 + (sp ? 4 : -2), sy2 = y + 14 + (sp ? -3 : 2);
                ch4::glowDisc(r, sx2, sy2, 11, ch4::C_AMBER, 120, 2);
                ch4::discN(r, sx2, sy2, 2.4, ch4::Col{255, 248, 220}, 255, 10);
                ch4::lineA(r, sx2, sy2, sx2 + (sp ? 8 : -6), sy2 - 6, ch4::C_AMBER_HI, 210);
                ch4::lineA(r, sx2, sy2, sx2 + (sp ? 3 : 2), sy2 + 8, ch4::C_AMBER, 180);
            }
            // smoke wisps from the scorched hull
            for (int k = 0; k < 3; ++k) {
                int sy3 = y - 24 - ((frame / 5 + k * 9) % 26);
                int sx3 = x + 18 + k * 4 + (int)std::lround(std::sin(frame * 0.06 + k * 1.4) * 5);
                ch4::discN(r, sx3, sy3, 8 - k * 2, ch4::Col{112, 106, 110}, 30 - k * 7, 12);
            }
            // floating debris chunks
            for (int k = 0; k < 4; ++k) {
                int dx2 = x - 56 + k * 38 + (int)std::lround(std::sin(frame * 0.03 + k * 1.9) * 4);
                int dy2 = y + 40 + ((k % 2) ? 10 : -4) + (int)std::lround(std::sin(frame * 0.04 + k * 1.1) * 3);
                SDL_Point d[4] = {{dx2 - 5, dy2}, {dx2, dy2 - 3}, {dx2 + 6, dy2 + 1}, {dx2 - 1, dy2 + 4}};
                ch4::polyA(r, d, 4, ch4::Col{52, 62, 76}, 220);
                ch4::lineA(r, d[0].x, d[0].y, d[1].x, d[1].y, ch4::Col{148, 168, 186}, 160);
            }
        }
    }

    // ---- escape exit: warm amber-gold breach at the top (below the HUD countdown) ----
    void drawExitGlow(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        int pulse = (frame / 8) % 2;
        // downward light shaft from the breach: 7 nested low-alpha cones -> soft falloff
        {
            for (int i = 0; i < 8; ++i) {
                double topH = 58.0 - i * 5.0;
                double botH = 164.0 - i * 16.0;
                double botY = 214.0 - i * 11.0;
                SDL_Point s[4] = {
                    {(int)std::lround(400 - topH), 34}, {(int)std::lround(400 + topH), 34},
                    {(int)std::lround(400 + botH), (int)botY}, {(int)std::lround(400 - botH), (int)botY}
                };
                ch4::polyA(r, s, 4, (i >= 5) ? ch4::C_AMBER_HI : ch4::C_AMBER, 3 + i);
            }
            ch4::lineA(r, 338, 44, 258, 190, ch4::C_AMBER, 95 + pulse * 30);
            ch4::lineA(r, 462, 44, 542, 190, ch4::C_AMBER, 95 + pulse * 30);
            ch4::lineA(r, 346, 44, 288, 176, ch4::Col{176, 138, 82}, 110);
            ch4::lineA(r, 454, 44, 512, 176, ch4::Col{176, 138, 82}, 110);
            ch4::lineA(r, 372, 46, 336, 168, ch4::C_AMBER_HI, 80);
            ch4::lineA(r, 428, 46, 464, 168, ch4::C_AMBER_HI, 80);
        }
        // the breach mouth (sits just below the HUD tag so it stays readable)
        {
            int cy = 42;
            ch4::glowDisc(r, 400, cy, 78, ch4::C_AMBER, 40 + pulse * 12, 3);
            for (int side = 0; side < 2; ++side) {
                int jx = side == 0 ? 336 : 460;
                ch4::rectA(r, jx, 22, 8, 34, ch4::Col{44, 52, 64}, 255);
                ch4::lineA(r, jx, 22, jx, 56, ch4::Col{176, 196, 214}, 190);
                ch4::lineA(r, jx + 7, 22, jx + 7, 56, ch4::Col{12, 14, 18}, 230);
                ch4::rectA(r, jx + 2, 34, 4, 10, ch4::C_AMBER, 210 + pulse * 30);
            }
            ch4::fillEllipse(r, 400, cy, 58, 11, ch4::Col{126, 88, 44}, 230, 28);
            ch4::fillEllipse(r, 400, cy, 54, 8.5, ch4::C_AMBER, 255, 28);
            ch4::fillEllipse(r, 400, cy, 46, 6.0, ch4::C_AMBER_HI, 255, 26);
            ch4::fillEllipse(r, 400, cy, 34, 3.2, ch4::Col{255, 252, 240}, 255, 22);
            for (int k = 0; k < 3; ++k) {   // rising chevrons pointing into the breach
                int yy = 66 + k * 14 - ((frame / 5 + k * 4) % 14);
                int aa = 200 - k * 44;
                ch4::lineA(r, 388, yy + 6, 400, yy, ch4::C_AMBER_HI, aa);
                ch4::lineA(r, 400, yy, 412, yy + 6, ch4::C_AMBER_HI, aa);
            }
            for (int i = 0; i < 7; ++i) {   // rising motes
                int py = 176 - ((frame * 3 + i * 29) % 150);
                int spread = (int)((180 - py) * 0.36);
                int px = 400 + ((i % 2) ? spread : -spread) + (int)std::lround(std::sin(frame * 0.07 + i * 1.3) * 5);
                ch4::dotA(r, px, py, (i % 2) ? ch4::C_AMBER_HI : ch4::C_AMBER, 150 - (180 - py) / 2);
            }
        }
    }

    // ---- FINISHED: white-out flash formula kept exact (α = flashTimer*4, reduce-flash ×0.35);
    //      stars/glints drawn after it in a mid cold steel so they read on white AND open space. ----
    void drawFinalFlash(SDL_Renderer* r) const {
        int a = effFlashAlpha(flashTimer > 0 ? (int)(flashTimer * 4) : 0);   // 无障碍：结算白闪压到 35%
        if (a > 255) a = 255;
        ArtFX::BlendGuard g(r);
        ch4::rectA(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, ch4::Col{255, 255, 255}, a);
        int bright = a > 128 ? 1 : 0;
        for (int i = 0; i < 40; ++i) {
            int sx2 = (int)(ch4::hash01(i * 7 + 3) * WIN_WIDTH);
            int sy2 = (int)(ch4::hash01(i * 13 + 5) * WIN_HEIGHT);
            int dx = sx2 - 400, dy = sy2 - 60;
            if (dx * dx + dy * dy < 110 * 110) continue;
            ch4::Col sc = bright ? ch4::Col{52, 110, 140} : ch4::Col{196, 226, 248};
            int aa = bright ? 200 : 170;
            ch4::dotA(r, sx2, sy2, sc, aa);
            if (i % 7 == 0) {
                ch4::lineA(r, sx2 - 4, sy2, sx2 + 4, sy2, sc, aa);
                ch4::lineA(r, sx2, sy2 - 4, sx2, sy2 + 4, sc, aa);
                ch4::dotA(r, sx2, sy2, ch4::Col{bright ? 90 : 246, bright ? 160 : 252, bright ? 186 : 255}, 240);
            }
        }
        ch4::lineA(r, 0, 60, WIN_WIDTH, 60, bright ? ch4::Col{150, 190, 210} : ch4::C_AMBER_HI, 90);
    }

    // boss bar info for HUD
    void bossBarInfo(int& hpOut, int& maxOut) const {
        switch (phase) {
        case BOSS1:
            maxOut = 4 * 12 + 40;
            hpOut = fornax.coreHp;
            for (int i = 0; i < 4; ++i) hpOut += fornax.towerHp[i] > 0 ? fornax.towerHp[i] : 0;
            break;
        case BOSS2:
            maxOut = 5 * 10 + 50;
            hpOut = chorus.coreHp;
            for (int i = 0; i < 5; ++i) hpOut += chorus.pipeHp[i] > 0 ? chorus.pipeHp[i] : 0;
            break;
        case BOSS3:
            maxOut = 3 * 12 + 60;
            hpOut = portcullis.coreHp;
            for (int i = 0; i < 3; ++i) hpOut += portcullis.chainHp[i] > 0 ? portcullis.chainHp[i] : 0;
            break;
        case PROLIFERATRIX: maxOut = pro.maxHp; hpOut = pro.totalHp(); break;
        case WELL:
            maxOut = 4 * 12 + 40;
            hpOut = well.seamHp;
            for (int i = 0; i < 4; ++i) hpOut += well.ringAlive[i] ? well.ringHp[i] : 0;
            break;
        default: maxOut = 1; hpOut = 0; break;
        }
    }

    void drawHUD(SDL_Renderer* r, const Font& font) const {
        // 2026-12-26 UI 统一：与 Ch1/Ch2 共用同一套"HUNTRESS 仪器"语法——
        // 墨玻璃面板 + 冷钢细线 + 冰白读数；绯红=危险（Boss/逃亡），薄荷=能量。
        // 只重绘 HUD：数值、位置、绘制顺序与确定性（不读 wall-clock）全部不变。

        // ---- 左上：SCORE 仪器板（冷青信息刻度 + 冰白读数） ----
        {
            uistyle::panel(r, 4, 4, 164, 30, uistyle::LINE, 240);
            uistyle::fill(r, 10, 12, 2, 12, uistyle::CYAN, 205);
            uistyle::fill(r, 10, 12, 2, 4, uistyle::CYAN_HI, 185);
            char buf[32];
            snprintf(buf, sizeof(buf), "SCORE %d", score);
            font.drawStringColor(r, buf, 18, 12, 2,
                                 uistyle::TEXT_HI.r, uistyle::TEXT_HI.g, uistyle::TEXT_HI.b, 255);
        }

        // ---- 右上：生命爱心（复用 Ch2 状态板与半心绘制，位置不变） ----
        HUDBase::drawStatusPanel(r, WIN_WIDTH - 10, 4, 32);
        HUDBase::drawHPHearts(r, font, hp, PLAYER_MAX_HP, WIN_WIDTH - 16, 12, true);

        // ---- 顶部中央：区域钢标 / 逃亡倒计时 / Boss 血槽 ----
        const char* zone = nullptr;
        switch (phase) {
        case INTRO: case ZONE1: case BOSS1: case CP1: zone = "THROAT"; break;
        case ZONE2: case BOSS2: case CP2: zone = "CHURCH"; break;
        case ZONE3: case BOSS3: case CP3: zone = "CORE GATE"; break;
        case PROLIFERATRIX: case WELL: zone = "CORE WELL"; break;
        case RESCUE: zone = "COLLAPSE"; break;
        default: break;
        }
        if (zone) {
            int zw = (int)strlen(zone) * 12 + 14;
            uistyle::tag(r, font, CENTER_X - zw / 2, 6, zone, uistyle::LINE_HI, uistyle::TEXT, 232, 24);
        } else if (phase == ESCAPE) {
            int s = escapeTimeLeft / 60;
            char t[32];
            snprintf(t, sizeof(t), "ESCAPE %d:%02d", s / 60, s % 60);
            int tw = (int)strlen(t) * 12 + 14;
            uistyle::tag(r, font, CENTER_X - tw / 2, 6, t, uistyle::DANGER, uistyle::DANGER_HI, 248, 24);
        }
        const char* name = nullptr;
        if (phase == BOSS1) name = "FORNAX";
        else if (phase == BOSS2) name = "CHORUS";
        else if (phase == BOSS3) name = "PORTCULLIS";
        else if (phase == PROLIFERATRIX) name = "PROLIFERATRIX";
        else if (phase == WELL) name = "THE WELL";
        if (name) {
            int hpB, maxB; bossBarInfo(hpB, maxB);
            if (maxB <= 0) maxB = 1;
            // 血槽底板：宽度固定，Boss 名称长度变化时面板不跳动。
            uistyle::panel(r, 88, 35, 462, 29, uistyle::LINE, 235);
            HUDBase::drawBossBar(r, font, name, hpB, maxB, 260, 40, 280, 10);
        }
        // checkpoint 横幅（短暂、随 phaseTimer 淡出）：墨玻璃 + 薄荷"就绪"语义。
        if (phase == CP1 || phase == CP2 || phase == CP3) {
            char c[40];
            snprintf(c, sizeof(c), "CHECKPOINT %d", checkpoint);
            int a = 255 - (phaseTimer > 60 ? (phaseTimer - 60) * 4 : 0);
            if (a < 0) a = 0;
            if (a > 0) {
                int tw = (int)strlen(c) * 12 + 14;
                uistyle::tag(r, font, CENTER_X - tw / 2, 247, c, uistyle::MINT, uistyle::MINT_HI, a, 28);
            }
        }
        // ---- 左下：PULSE 能量（墨玻璃底板 + 薄荷能量条） ----
        uistyle::panel(r, 4, 558, 106, 34, uistyle::LINE, 240);
        font.drawStringColor(r, "PULSE", 12, 565, 1,
                             uistyle::DIM.r, uistyle::DIM.g, uistyle::DIM.b, 225);
        HUDBase::drawEnergyBar(r, 100, WIN_HEIGHT - 22, 90, 8,
                               pulseCharge / (float)PULSE_MAX, pulseCharge >= PULSE_MAX);
    }
};
