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

    Ch4Nest() : godMode(false) { reset(); }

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
    // ==============================================================
    void drawBackground(SDL_Renderer* r) const {
        int th = theme();
        if (th == 5) {
            SDL_SetRenderDrawColor(r, 235, 240, 248, 255);
            SDL_Rect full = {0, 0, WIN_WIDTH, WIN_HEIGHT};
            SDL_RenderFillRect(r, &full);
            return;
        }
        // vertical gradient base (few thick bands)
        int topR, topG, topB, botR, botG, botB;
        if (th == 0)      { topR = 10; topG = 4; topB = 6;  botR = 30; botG = 9;  botB = 13; }
        else if (th == 1) { topR = 8;  topG = 10; topB = 20; botR = 26; botG = 30; botB = 48; }
        else if (th == 2) { topR = 6;  topG = 6;  topB = 10; botR = 18; botG = 13; botB = 20; }
        else if (th == 3) { topR = 4;  topG = 4;  topB = 9;  botR = 13; botG = 11; botB = 20; }
        else              { topR = 18; topG = 5;  topB = 7;  botR = 40; botG = 10; botB = 12; }
        const int BANDS = 8;
        for (int i = 0; i < BANDS; ++i) {
            double t = (double)i / (BANDS - 1);
            int rr = topR + (int)((botR - topR) * t);
            int gg = topG + (int)((botG - topG) * t);
            int bb = topB + (int)((botB - topB) * t);
            SDL_SetRenderDrawColor(r, (Uint8)rr, (Uint8)gg, (Uint8)bb, 255);
            SDL_Rect band = {0, i * WIN_HEIGHT / BANDS, WIN_WIDTH, WIN_HEIGHT / BANDS + 1};
            SDL_RenderFillRect(r, &band);
        }

        ArtFX::BlendGuard guard(r);
        int sc = (int)scrollY;
        int offFar  = (sc / 3) % 200;
        int offMid  = (sc / 2) % 160;
        int offNear = sc % 120;

        if (th == 0) drawThroatLayers(r, offFar, offMid, offNear);
        else if (th == 1) drawChurchLayers(r, offFar, offMid, offNear);
        else if (th == 2) drawGateLayers(r, offFar, offMid, offNear);
        else if (th == 3) drawWellLayers(r, offFar);
        else drawEscapeLayers(r, offFar, offNear);
    }

    // ---- throat: dark red flesh walls / rib arches / energy pipes / deep glow ----
    void drawThroatLayers(SDL_Renderer* r, int offFar, int offMid, int offNear) const {
        for (int k = 0; k < 5; ++k) {   // deep red glow above
            SDL_SetRenderDrawColor(r, 200, 30, 42, (Uint8)(22 + k * 7));
            SDL_Rect rr = {120 - k * 50, -70 - k * 26 + offFar, 560 + k * 100, 70 + k * 22};
            SDL_RenderFillRect(r, &rr);
        }
        for (int side = 0; side < 2; ++side) {   // energy pipes
            int x = side == 0 ? 20 : 780;
            int pulse = (frame / 12) % 4;
            SDL_SetRenderDrawColor(r, 120 + pulse * 8, 22, 32, 255);
            SDL_Rect pipe = {x - 7, 0, 14, WIN_HEIGHT};
            SDL_RenderFillRect(r, &pipe);
            SDL_SetRenderDrawColor(r, 255, 80 + pulse * 30, 70, 150);
            SDL_Rect core = {x - 2, 0, 4, WIN_HEIGHT};
            SDL_RenderFillRect(r, &core);
        }
        for (int y = -offMid; y < WIN_HEIGHT + 40; y += 40) {   // rib arches
            SDL_Point p[5] = {{0, y}, {64, y - 13}, {92, y}, {64, y + 19}, {0, y}};
            ArtFX::fillPoly(r, p, 5, 46, 14, 18, 255);
            SDL_Point q[5] = {{800, y}, {736, y - 13}, {708, y}, {736, y + 19}, {800, y}};
            ArtFX::fillPoly(r, q, 5, 46, 14, 18, 255);
        }
        SDL_SetRenderDrawColor(r, 84, 22, 28, 210);   // near scrolling veins
        for (int y = -offNear; y < WIN_HEIGHT; y += 52) {
            SDL_RenderDrawLine(r, 42, y, 74, y + 15);
            SDL_RenderDrawLine(r, 758, y, 726, y + 15);
        }
    }

    // ---- church: cyan arches / stained-glass shafts / sound rings / organ pipes ----
    void drawChurchLayers(SDL_Renderer* r, int offFar, int offMid, int offNear) const {
        for (int k = 0; k < 4; ++k) {   // stained-glass light shafts
            int x0 = 140 + k * 170;
            SDL_Point p[4] = {{x0, 0}, {x0 + 60, 0}, {x0 + 150, WIN_HEIGHT}, {x0 + 90, WIN_HEIGHT}};
            ArtFX::fillPoly(r, p, 4, 90, 160, 210, 26);
        }
        for (int x = -offMid; x < WIN_WIDTH + 80; x += 80) {   // arched columns
            SDL_Point arch[4] = {{x, 0}, {x + 26, 0}, {x + 26, WIN_HEIGHT}, {x, WIN_HEIGHT}};
            ArtFX::fillPoly(r, arch, 4, 40, 58, 74, 255);
            int capY = 40 + (int)(ch4::hash01(x) * 160);
            SDL_SetRenderDrawColor(r, 120, 190, 215, 160);
            SDL_RenderDrawLine(r, x - 6, capY, x + 13, capY - 22);
            SDL_RenderDrawLine(r, x + 13, capY - 22, x + 32, capY);
        }
        for (int i = 0; i < 3; ++i) {   // sound rings
            int cy = (i * 200 + offNear * 2) % WIN_HEIGHT;
            int rr = 20 + ((frame / 6 + i * 40) % 90);
            SDL_SetRenderDrawColor(r, 130, 200, 240, (Uint8)(120 - i * 25));
            SDL_Rect ring = {400 - rr, cy - rr, rr * 2, rr * 2};
            SDL_RenderDrawRect(r, &ring);
        }
        (void)offFar;
    }

    // ---- core gate: metal gate panels / chains / grid preview / deep core light ----
    void drawGateLayers(SDL_Renderer* r, int offFar, int offMid, int offNear) const {
        for (int k = 0; k < 5; ++k) {   // deep core light
            SDL_SetRenderDrawColor(r, 220, 120, 40, (Uint8)(16 + k * 6));
            SDL_Rect rr = {280 - k * 40, WIN_HEIGHT - 60 - k * 30, 240 + k * 80, 60 + k * 26};
            SDL_RenderFillRect(r, &rr);
        }
        for (int y = -offMid; y < WIN_HEIGHT + 24; y += 48) {   // riveted metal bands
            SDL_SetRenderDrawColor(r, 44, 44, 56, 255);
            SDL_Rect band = {0, y, WIN_WIDTH, 20};
            SDL_RenderFillRect(r, &band);
            SDL_SetRenderDrawColor(r, 70, 66, 80, 255);
            for (int x = 40; x < WIN_WIDTH; x += 120) {
                SDL_Rect riv = {x, y + 6, 6, 6};
                SDL_RenderFillRect(r, &riv);
            }
        }
        SDL_SetRenderDrawColor(r, 150, 120, 70, 190);   // hanging chains
        for (int x = 60; x < WIN_WIDTH; x += 160) {
            for (int y = -offNear; y < WIN_HEIGHT; y += 30) {
                SDL_RenderDrawLine(r, x, y, x + 6, y + 8);
            }
        }
        (void)offFar;
    }

    // ---- core well: spherical space + drifting specks ----
    void drawWellLayers(SDL_Renderer* r, int offFar) const {
        SDL_SetRenderDrawColor(r, 40, 70, 120, 90);
        SDL_Rect halo = {400 - 130, 200 - 130, 260, 260};
        SDL_RenderDrawRect(r, &halo);
        SDL_SetRenderDrawColor(r, 140, 170, 230, 80);
        SDL_Rect halo2 = {400 - 170, 200 - 170, 340, 340};
        SDL_RenderDrawRect(r, &halo2);
        for (int i = 0; i < 30; ++i) {
            int y = (i * 90 + offFar) % WIN_HEIGHT;
            int x = (int)(ch4::hash01(i * 5 + frame / 240) * 800);
            SDL_SetRenderDrawColor(r, 150, 180, 230, 70);
            SDL_RenderDrawPoint(r, x, y);
        }
    }

    // ---- collapse: jagged side wall panels + wall flames (fast scroll) ----
    void drawEscapeLayers(SDL_Renderer* r, int offFar, int offNear) const {
        for (int y = -offNear * 3; y < WIN_HEIGHT + 20; y += 34) {
            SDL_Point l[4] = {{0, y}, {40 + ((y / 34) % 2) * 18, y}, {30, y + 26}, {0, y + 26}};
            ArtFX::fillPoly(r, l, 4, 66, 42, 46, 255);
            SDL_Point rr2[4] = {{800, y}, {760 - ((y / 34) % 2) * 18, y}, {770, y + 26}, {800, y + 26}};
            ArtFX::fillPoly(r, rr2, 4, 66, 42, 46, 255);
        }
        for (int k = 0; k < 6; ++k) {   // wall flames
            int y = (k * 130 + offFar * 2) % WIN_HEIGHT;
            int x = 30 + k * 140;
            if (x > 770) x = 770;
            int fl = (frame / 5 + k) % 3;
            SDL_SetRenderDrawColor(r, 255, 140 + fl * 30, 40, 180);
            SDL_Rect f = {x - 6, y - 6, 12, 12 + fl * 4};
            SDL_RenderFillRect(r, &f);
        }
    }

    // ---- post-process: vignette + subtle scanlines (deterministic) ----
    void drawVignette(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        for (int i = 0; i < 6; ++i) {
            SDL_SetRenderDrawColor(r, 0, 0, 0, (Uint8)((i + 1) * 5));
            SDL_Rect band = {0, i * 12, WIN_WIDTH, 12};
            SDL_RenderFillRect(r, &band);
            SDL_Rect band2 = {0, WIN_HEIGHT - (i + 1) * 12, WIN_WIDTH, 12};
            SDL_RenderFillRect(r, &band2);
        }
        for (int i = 0; i < 5; ++i) {
            SDL_SetRenderDrawColor(r, 0, 0, 0, (Uint8)((i + 1) * 6));
            SDL_Rect col = {i * 14, 0, 14, WIN_HEIGHT};
            SDL_RenderFillRect(r, &col);
            SDL_Rect col2 = {WIN_WIDTH - (i + 1) * 14, 0, 14, WIN_HEIGHT};
            SDL_RenderFillRect(r, &col2);
        }
    }

    void drawScanlines(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 14);
        for (int y = 0; y < WIN_HEIGHT; y += 3) SDL_RenderDrawLine(r, 0, y, WIN_WIDTH, y);
    }

    void drawScreenFx(SDL_Renderer* r) const {
        drawVignette(r);
        drawScanlines(r);
    }

    void drawWingmen(SDL_Renderer* r) const {
        if (!playable() || phase == CP1 || phase == CP2 || phase == CP3) return;
        int bob = (frame / 6) % 2;
        int wy = (int)py + 18 + bob;
        // Vera lance (gray)
        drawSmallShip(r, (int)px - 34, wy, 0);
        // Nora kite (cyan)
        drawSmallShip(r, (int)px + 34, wy, 1);
    }

    void drawSmallShip(SDL_Renderer* r, int x, int y, int kind) const {
        int cr = kind == 0 ? 190 : 120;
        int cg = kind == 0 ? 195 : 220;
        int cb = kind == 0 ? 200 : 255;
        SDL_Point p[3] = {{x, y - 8}, {x - 6, y + 5}, {x + 6, y + 5}};
        ArtFX::fillPoly(r, p, 3, cr, cg, cb, 220);
        SDL_SetRenderDrawColor(r, cr, cg, cb, 255);
        SDL_RenderDrawLine(r, x, y + 5, x, y + 10);
    }

    void drawPlayer(SDL_Renderer* r) const {
        if (phase == FINISHED) return;
        if (phase == INTRO && py > 600) return;
        if (invuln > 0 && (invuln / 4) % 2 == 0 && !godMode) return;
        int x = (int)px + shakeX, y = (int)py + shakeY;
        int fl = (frame / 3) % 2;
        // wings (dark swept) with gold leading edge
        SDL_Point lw[4] = {{x - 4, y - 2}, {x - 18, y + 6}, {x - 18, y + 10}, {x - 4, y + 12}};
        SDL_Point rw[4] = {{x + 4, y - 2}, {x + 18, y + 6}, {x + 18, y + 10}, {x + 4, y + 12}};
        ArtFX::fillPoly(r, lw, 4, 46, 52, 66, 255);
        ArtFX::fillPoly(r, rw, 4, 46, 52, 66, 255);
        SDL_SetRenderDrawColor(r, 220, 190, 90, 255);
        SDL_RenderDrawLine(r, x - 4, y - 2, x - 18, y + 6);
        SDL_RenderDrawLine(r, x + 4, y - 2, x + 18, y + 6);
        // fuselage (white)
        SDL_Point fu[5] = {{x, y - 18}, {x + 5, y - 6}, {x + 4, y + 14}, {x - 4, y + 14}, {x - 5, y - 6}};
        ArtFX::fillPoly(r, fu, 5, 235, 240, 248, 255);
        // canopy
        SDL_Point cp[4] = {{x, y - 10}, {x + 3, y - 4}, {x, y - 1}, {x - 3, y - 4}};
        ArtFX::fillPoly(r, cp, 4, 110, 200, 235, 255);
        // wingtip engines (blue glow)
        SDL_SetRenderDrawColor(r, 90, 200, 255, 255);
        for (int sx2 = -16; sx2 <= 16; sx2 += 32) {
            SDL_Rect e = {x + sx2 - 2, y + 7, 4, 4};
            SDL_RenderFillRect(r, &e);
        }
        // engine flame
        int fr = fl ? 255 : 220;
        SDL_Point flm[3] = {{x - 3, y + 14}, {x + 3, y + 14}, {x, y + 20 + fl * 4}};
        ArtFX::fillPoly(r, flm, 3, fr, 140, 40, 255);
        SDL_Point flm2[3] = {{x - 1, y + 14}, {x + 1, y + 14}, {x, y + 17 + fl * 2}};
        ArtFX::fillPoly(r, flm2, 3, 255, 240, 200, 255);
    }

    void drawEnemies(SDL_Renderer* r) const {
        for (const auto& e : enemies) {
            if (!e.active) continue;
            int x = (int)e.x + shakeX, y = (int)e.y + shakeY;
            // soft ambient glow (per type)
            int gr = 120, gg = 220, gb = 255;
            if (e.type == 1) { gr = 255; gg = 150; gb = 60; }
            else if (e.type == 2) { gr = 255; gg = 60; gb = 60; }
            else if (e.type == 4) { gr = 255; gg = 90; gb = 90; }
            SDL_SetRenderDrawColor(r, (Uint8)gr, (Uint8)gg, (Uint8)gb, 60);
            SDL_Rect glow = {x - 20, y - 20, 40, 40};
            SDL_RenderFillRect(r, &glow);
            if (e.flash > 0) {
                SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
            }
            switch (e.type) {
            case 0: { // diamond
                double a = e.phase;
                SDL_Point p[4];
                for (int i = 0; i < 4; ++i) {
                    double aa = a + i * ch4::PI / 2;
                    p[i].x = x + (int)(14 * std::cos(aa));
                    p[i].y = y + (int)(14 * std::sin(aa));
                }
                ArtFX::fillPoly(r, p, 4, e.flash > 0 ? 255 : 120, e.flash > 0 ? 255 : 220, e.flash > 0 ? 255 : 255, 255);
                break;
            }
            case 1: { // jelly
                SDL_SetRenderDrawColor(r, e.flash > 0 ? 255 : 255, e.flash > 0 ? 255 : 140, 60, 220);
                for (int i = 0; i < 6; ++i) {
                    double aa = e.phase + i * ch4::PI / 3;
                    SDL_RenderDrawLine(r, x, y, x + (int)(20 * std::cos(aa)), y + (int)(20 * std::sin(aa)));
                }
                SDL_Rect bd = {x - 8, y - 8, 16, 16};
                SDL_RenderFillRect(r, &bd);
                break;
            }
            case 2: { // heavy hexagon
                SDL_Point p[6];
                for (int i = 0; i < 6; ++i) {
                    double aa = e.phase + i * ch4::PI / 3;
                    p[i].x = x + (int)(20 * std::cos(aa));
                    p[i].y = y + (int)(20 * std::sin(aa));
                }
                ArtFX::fillPoly(r, p, 6, e.flash > 0 ? 255 : 130, e.flash > 0 ? 255 : 30, e.flash > 0 ? 255 : 30, 255);
                break;
            }
            case 3: { // sound
                int rr = 8 + (frame / 8 + (int)(e.phase * 10)) % 8;
                SDL_SetRenderDrawColor(r, e.flash > 0 ? 255 : 120, e.flash > 0 ? 255 : 220, 255, 200);
                SDL_Rect sndRing = {x - rr, y - rr, rr * 2, rr * 2};
                SDL_RenderDrawRect(r, &sndRing);
                SDL_Rect bd = {x - 5, y - 5, 10, 10};
                SDL_RenderFillRect(r, &bd);
                break;
            }
            case 4: { // drone
                SDL_SetRenderDrawColor(r, e.flash > 0 ? 255 : 200, e.flash > 0 ? 255 : 60, 60, 255);
                SDL_Rect bd = {x - 5, y - 3, 10, 6};
                SDL_RenderFillRect(r, &bd);
                SDL_RenderDrawLine(r, x - 7, y - 3, x - 7, y + 4);
                SDL_RenderDrawLine(r, x + 7, y - 3, x + 7, y + 4);
                break;
            }
            case 5: { // decoy (ghost)
                if ((frame / 6) % 2) break;
                SDL_SetRenderDrawColor(r, 180, 200, 220, 90);
                SDL_Point p[4] = {{x, y - 14}, {x + 12, y}, {x, y + 14}, {x - 12, y}};
                ArtFX::fillPoly(r, p, 4, 180, 200, 220, 70);
                break;
            }
            }
        }
    }

    void drawBullets(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        for (const auto& b : pBullets) {
            if (!b.active) continue;
            int x = (int)b.x + shakeX, y = (int)b.y + shakeY;
            ArtFX::glowLine(r, x, y + 10, x, y - 6, b.r, b.g, b.b, 130, 2);
            SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
            SDL_Rect core = {x - 1, y - 6, 2, 12};
            SDL_RenderFillRect(r, &core);
            ArtFX::starGlint(r, x, y - 7, 5, 170, 225, 255, 130);
        }
        for (const auto& b : eBullets) {
            if (!b.active) continue;
            int x = (int)b.x + shakeX, y = (int)b.y + shakeY;
            SDL_SetRenderDrawColor(r, (Uint8)b.r, (Uint8)b.g, (Uint8)b.b, 70);
            SDL_Rect halo = {x - b.size - 1, y - b.size - 1, b.size * 2 + 2, b.size * 2 + 2};
            SDL_RenderFillRect(r, &halo);
            SDL_SetRenderDrawColor(r, (Uint8)b.r, (Uint8)b.g, (Uint8)b.b, 255);
            SDL_Rect core = {x - b.size / 2, y - b.size / 2, b.size, b.size};
            SDL_RenderFillRect(r, &core);
            SDL_SetRenderDrawColor(r, 255, 255, 255, 220);
            SDL_Rect hot = {x - b.size / 4, y - b.size / 4, b.size / 2, b.size / 2};
            SDL_RenderFillRect(r, &hot);
        }
    }

    void drawObstacles(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        for (const auto& o : obstacles) {
            if (!o.active) continue;
            int x = (int)o.x + shakeX, y = (int)o.y + shakeY;
            if (o.kind == 0) {   // rock block
                SDL_SetRenderDrawColor(r, 74, 62, 68, 255);
                SDL_Rect rr = {x, y, (int)o.w, (int)o.h};
                SDL_RenderFillRect(r, &rr);
                SDL_SetRenderDrawColor(r, 40, 34, 40, 255);
                SDL_RenderDrawLine(r, x + 4, y + 4, x + (int)o.w - 4, y + (int)o.h - 4);
                SDL_RenderDrawLine(r, x + 4, y + (int)o.h - 4, x + (int)o.w - 4, y + 4);
                SDL_SetRenderDrawColor(r, 255, 80, 60, 200);   // danger outline
                SDL_RenderDrawRect(r, &rr);
            } else if (o.kind == 1) {   // beam
                SDL_SetRenderDrawColor(r, 150, 120, 60, 255);
                SDL_Rect rr = {x, y, (int)o.w, (int)o.h};
                SDL_RenderFillRect(r, &rr);
                SDL_SetRenderDrawColor(r, 255, 160, 40, 210);
                SDL_RenderDrawRect(r, &rr);
            } else {   // laser wall
                bool on = (o.laserPhase / 12) % 2 == 0;
                SDL_SetRenderDrawColor(r, on ? 255 : 90, 30, 30, on ? 220 : 90);
                SDL_Rect rr = {x, y, (int)o.w, (int)o.h};
                SDL_RenderFillRect(r, &rr);
                SDL_SetRenderDrawColor(r, 255, 120, 120, 200);
                SDL_RenderDrawRect(r, &rr);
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

    void drawFornax(SDL_Renderer* r) const {
        int x = 400 + shakeX, y = 140 + shakeY;
        ArtFX::BlendGuard g(r);
        // heat radiation rings (circle, brighter, double-outline width)
        for (int k = 0; k < 3; ++k) {
            int rr = 62 + ((frame / 4 + k * 30) % 40);
            ch4::drawCircleOutline(r, x, y, rr, 255, 130 + k * 20, 40, (Uint8)(150 - k * 35));
            ch4::drawCircleOutline(r, x, y, rr + 2, 255, 120 + k * 20, 40, (Uint8)(90 - k * 20));
        }
        // slag armor body (brightened)
        SDL_Point body[10];
        for (int i = 0; i < 10; ++i) {
            double a = i * ch4::PI / 5 + fornax.armAngle * 0.25;
            body[i].x = x + (int)(92 * std::cos(a));
            body[i].y = y + (int)(62 * std::sin(a));
        }
        ArtFX::fillPoly(r, body, 10, 54, 26, 26, 255);
        SDL_Point inner[10];
        for (int i = 0; i < 10; ++i) {
            double a = i * ch4::PI / 5 - fornax.armAngle * 0.25;
            inner[i].x = x + (int)(66 * std::cos(a));
            inner[i].y = y + (int)(44 * std::sin(a));
        }
        ArtFX::fillPoly(r, inner, 10, 80, 34, 30, 255);
        // furnace core (white-hot, pulsing)
        int pulse = (frame / 6) % 4;
        ch4::fillCircle(r, x, y, 30, 255, 150 + pulse * 20, 30, 255);
        ch4::fillCircle(r, x, y, 20, 255, 210, 90, 255);
        ch4::fillCircle(r, x, y, 10, 255, 250, 190, 255);
        if (!fornax.coreExposed) {
            // armored plate + cross over the glow (glow leaks around edges)
            SDL_SetRenderDrawColor(r, 122, 44, 40, 255);
            SDL_Rect plate = {x - 26, y - 26, 52, 52};
            SDL_RenderFillRect(r, &plate);
            SDL_SetRenderDrawColor(r, 90, 34, 34, 255);
            SDL_RenderDrawLine(r, x - 26, y, x + 26, y);
            SDL_RenderDrawLine(r, x, y - 26, x, y + 26);
        }
        // rotating fire pillar (longer, brighter)
        double a = fornax.armAngle;
        ArtFX::glowLine(r, x, y, x + (int)(170 * std::cos(a)), y + (int)(170 * std::sin(a)), 255, 150, 50, 130, 3);
        ArtFX::glowLine(r, x, y, x + (int)(170 * std::cos(a + ch4::PI)), y + (int)(170 * std::sin(a + ch4::PI)), 255, 150, 50, 130, 3);
        // four cooling towers (cyan-white outline glow)
        for (int i = 0; i < 4; ++i) {
            if (fornax.towerHp[i] <= 0) continue;
            double tx, ty; fornaxTowerPos(i, tx, ty);
            int txx = (int)tx + shakeX, tyy = (int)ty + shakeY;
            SDL_SetRenderDrawColor(r, 90, 150, 175, 255);
            SDL_Rect tr = {txx - 13, tyy - 13, 26, 26};
            SDL_RenderFillRect(r, &tr);
            SDL_SetRenderDrawColor(r, 200, 240, 255, 255);
            SDL_Rect ti = {txx - 5, tyy - 5, 10, 10};
            SDL_RenderFillRect(r, &ti);
            SDL_SetRenderDrawColor(r, 170, 230, 250, 230);
            SDL_RenderDrawRect(r, &tr);
            SDL_SetRenderDrawColor(r, 215, 235, 245, 110);
            SDL_Rect st = {txx - 9, tyy - 26 - ((frame / 8 + i) % 5) * 3, 18, 12};
            SDL_RenderFillRect(r, &st);
        }
    }

    void drawChorus(SDL_Renderer* r) const {
        int x = 400 + shakeX, y = 190 + shakeY;
        ArtFX::BlendGuard g(r);
        // organ casing (arch + base)
        SDL_SetRenderDrawColor(r, 34, 40, 56, 255);
        SDL_Rect base = {210, 80, 380, 70};
        SDL_RenderFillRect(r, &base);
        SDL_Point top[3] = {{210, 80}, {400, 26}, {590, 80}};
        ArtFX::fillPoly(r, top, 3, 44, 52, 70, 255);
        // expanding sound rings
        for (int k = 0; k < 3; ++k) {
            int rr = 18 + ((frame / 4 + k * 26) % 70);
            SDL_SetRenderDrawColor(r, 130, 200, 245, (Uint8)(110 - k * 30));
            SDL_Rect ring = {x - rr, y - rr, rr * 2, rr * 2};
            SDL_RenderDrawRect(r, &ring);
        }
        // five tall organ pipes
        for (int i = 0; i < 5; ++i) {
            if (chorus.pipeHp[i] <= 0) continue;
            int px2 = 250 + i * 75 + shakeX;
            SDL_SetRenderDrawColor(r, 150, 190, 210, 255);
            SDL_Rect pr = {px2 - 11, 40, 22, 80};
            SDL_RenderFillRect(r, &pr);
            SDL_SetRenderDrawColor(r, 215, 245, 255, 255);
            SDL_Rect pm = {px2 - 5, 46, 10, 12};
            SDL_RenderFillRect(r, &pm);
            int flow = (frame / 4 + i * 11) % 64;
            SDL_SetRenderDrawColor(r, 140, 220, 255, 160);
            SDL_Rect fl = {px2 - 7, 60 + flow, 14, 8};
            SDL_RenderFillRect(r, &fl);
        }
        // core (glowing sound figure)
        int rr = chorus.coreExposed ? 30 : 20;
        SDL_SetRenderDrawColor(r, chorus.coreExposed ? 255 : 120, chorus.coreExposed ? 255 : 205, 255, 220);
        for (int i = 0; i < 8; ++i) {
            double a = i * ch4::PI / 4 + (frame / 30) * 0.1;
            ArtFX::glowLine(r, x, y, x + (int)(rr * std::cos(a)), y + (int)(rr * std::sin(a)), 150, 210, 255, 90, 1);
        }
        SDL_Rect cr = {x - 12, y - 12, 24, 24};
        SDL_RenderFillRect(r, &cr);
        SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
        SDL_Rect ci = {x - 5, y - 5, 10, 10};
        SDL_RenderFillRect(r, &ci);
    }

    void drawPortcullis(SDL_Renderer* r) const {
        int x = 400 + shakeX, y = 180 + shakeY;
        ArtFX::BlendGuard g(r);
        // gate frame (big + arched)
        SDL_SetRenderDrawColor(r, 38, 38, 50, 255);
        SDL_Rect gf = {x - 180, 20, 360, 110};
        SDL_RenderFillRect(r, &gf);
        SDL_Point arch[3] = {{x - 180, 20}, {x, -30}, {x + 180, 20}};
        ArtFX::fillPoly(r, arch, 3, 48, 48, 62, 255);
        for (int i = 0; i < 4; ++i) {   // gate bars
            SDL_SetRenderDrawColor(r, 70, 66, 82, 255);
            SDL_Rect bar = {x - 180, 24 + i * 24, 360, 8};
            SDL_RenderFillRect(r, &bar);
        }
        SDL_SetRenderDrawColor(r, 120, 112, 130, 255);   // rivets
        for (int i = 0; i < 6; ++i) for (int j = 0; j < 4; ++j) {
            SDL_Rect riv = {x - 172 + i * 60, 26 + j * 24, 5, 5};
            SDL_RenderFillRect(r, &riv);
        }
        // heart / lock core (bigger)
        if (portcullis.coreExposed) {
            SDL_SetRenderDrawColor(r, 255, 210, 90, 255);
            SDL_Rect cr = {x - 20, y - 20, 40, 40};
            SDL_RenderFillRect(r, &cr);
            SDL_SetRenderDrawColor(r, 255, 240, 180, 255);
            SDL_Rect ci = {x - 8, y - 8, 16, 16};
            SDL_RenderFillRect(r, &ci);
        } else {
            SDL_SetRenderDrawColor(r, 60, 52, 62, 255);
            SDL_Rect cr = {x - 18, y - 18, 36, 36};
            SDL_RenderFillRect(r, &cr);
            SDL_SetRenderDrawColor(r, 210, 40, 40, 255);
            SDL_RenderDrawLine(r, x - 18, y, x + 18, y);
            SDL_RenderDrawLine(r, x, y - 18, x, y + 18);
        }
        // three chains (with links to core)
        for (int i = 0; i < 3; ++i) {
            if (portcullis.chainHp[i] <= 0) continue;
            double cx, cy; portcullisChainPos(i, cx, cy);
            int cxx = (int)cx + shakeX, cyy = (int)cy + shakeY;
            SDL_SetRenderDrawColor(r, 150, 120, 70, 200);
            SDL_RenderDrawLine(r, x, y, cxx, cyy);
            SDL_SetRenderDrawColor(r, 210, 170, 100, 255);
            SDL_Rect lr = {cxx - 10, cyy - 10, 20, 20};
            SDL_RenderFillRect(r, &lr);
            SDL_SetRenderDrawColor(r, 90, 66, 36, 255);
            SDL_Rect chainRing = {cxx - 13, cyy - 13, 26, 26};
            SDL_RenderDrawRect(r, &chainRing);
        }
        // laser grid (keep)
        int active = portcullis.gridTimer >= 120 ? 1 : 0;
        int blink = (portcullis.gridTimer / 12) % 2;
        int alpha = active ? (blink ? 220 : 160) : 70;
        SDL_SetRenderDrawColor(r, 255, 60, 60, (Uint8)alpha);
        SDL_RenderDrawLine(r, 240, 60, 240, 500);
        SDL_RenderDrawLine(r, 480, 60, 480, 500);
        SDL_RenderDrawLine(r, 640, 60, 640, 500);
        SDL_RenderDrawLine(r, 0, 220, 800, 220);
        SDL_RenderDrawLine(r, 0, 360, 800, 360);
    }

    void drawPro(SDL_Renderer* r) const {
        int x = 400 + shakeX, y = 170 + shakeY;
        double shrink = pro.escaping ? (1.0 - pro.escapeTimer / 150.0) : 1.0;
        if (shrink < 0.05) shrink = 0.05;
        int R = (int)(95 * shrink);
        ArtFX::BlendGuard g(r);
        // multi concentric rings (pulsing)
        for (int k = 0; k < 4; ++k) {
            int rr = R + 12 + ((frame / 3 + k * 22) % 40);
            SDL_SetRenderDrawColor(r, 200, 90, 140, (Uint8)(90 - k * 18));
            SDL_Rect ring = {x - rr, y - rr / 2, rr * 2, rr};
            SDL_RenderDrawRect(r, &ring);
        }
        // tentacles behind body (longer)
        SDL_SetRenderDrawColor(r, 120, 40, 90, 200);
        for (int i = 0; i < 8; ++i) {
            double a = i * ch4::PI / 4 + pro.spinAngle;
            int tx = x + (int)((R + 60) * std::cos(a));
            int ty = y + (int)((R + 50) * std::sin(a));
            SDL_RenderDrawLine(r, x, y, tx, ty);
            SDL_SetRenderDrawColor(r, 255, 120, 180, 220);
            SDL_RenderDrawPoint(r, tx, ty);
        }
        // egg body (black, layered rects)
        SDL_SetRenderDrawColor(r, 22, 16, 28, 255);
        for (int rad = R; rad > 0; rad -= 6) {
            SDL_Rect rr = {x - rad, y - (int)(rad * 0.8), rad * 2, (int)(rad * 1.6)};
            SDL_RenderFillRect(r, &rr);
        }
        // diamond scales (deterministic)
        for (int i = 0; i < 10; ++i) {
            double a = i * ch4::PI / 5 + pro.spinAngle;
            int sx2 = x + (int)(R * 0.62 * std::cos(a));
            int sy2 = y + (int)(R * 0.5 * std::sin(a));
            SDL_Point p[4] = {{sx2 - 9, sy2}, {sx2, sy2 - 11}, {sx2 + 9, sy2}, {sx2, sy2 + 11}};
            ArtFX::fillPoly(r, p, 4, 48, 32, 54, 255);
        }
        // three dimples (weak points, bigger)
        for (int i = 0; i < 3; ++i) {
            if (pro.dimpleHp[i] <= 0) continue;
            double dx, dy; proDimplePos(i, dx, dy);
            int dxx = (int)dx + shakeX, dyy = (int)dy + shakeY;
            SDL_SetRenderDrawColor(r, 255, 150, 60, 255);
            SDL_Rect dr = {dxx - 13, dyy - 13, 26, 26};
            SDL_RenderFillRect(r, &dr);
            SDL_SetRenderDrawColor(r, 255, 220, 140, 255);
            SDL_Rect di = {dxx - 6, dyy - 6, 12, 12};
            SDL_RenderFillRect(r, &di);
        }
    }

    // one tide ring: tilted elliptical ring + bright core (no tether, keeps the
    // central black hole visually clean)
    void drawTideRing(SDL_Renderer* r, int x, int y, int i, double a, int alpha) const {
        int rx = x + (int)(70 * std::cos(a));
        int ry = y + (int)(70 * std::sin(a));
        double tilt = i * ch4::PI / 4;   // distinct tilt per ring
        ch4::drawEllipseOutline(r, rx, ry, 16, 10, tilt, 220, 235, 255, alpha);
        ch4::drawEllipseOutline(r, rx, ry, 9, 6, tilt, 150, 205, 255, alpha);
        ch4::fillCircle(r, rx, ry, 4, 240, 250, 255, alpha);
    }

    void drawWell(SDL_Renderer* r) const {
        int x = 400 + shakeX, y = 200 + shakeY;
        ArtFX::BlendGuard g(r);
        if (well.state == 2) {
            // shattering glass ball
            int n = well.crackTimer;
            SDL_SetRenderDrawColor(r, 18, 18, 28, 255);
            SDL_Rect full = {0, 0, WIN_WIDTH, WIN_HEIGHT};
            SDL_RenderFillRect(r, &full);
            SDL_SetRenderDrawColor(r, 220, 235, 255, 230);   // radial crack web
            for (int i = 0; i < 16; ++i) {
                double a = i * ch4::PI / 8 + ch4::hash01(i) * 0.6;
                int r1 = 16 + n;
                SDL_RenderDrawLine(r, x, y, x + (int)(r1 * std::cos(a)), y + (int)(r1 * std::sin(a)));
            }
            for (int i = 0; i < 3; ++i) {   // expanding fracture rings (circle)
                int rr = 30 + i * 26 + n / 2;
                ch4::drawCircleOutline(r, x, y, rr, 200, 220, 255, 120);
            }
            SDL_SetRenderDrawColor(r, 230, 240, 255, 240);   // glass shards
            for (int i = 0; i < 14; ++i) {
                double a = i * 0.9 + ch4::hash01(i * 7) * 0.5;
                int r1 = 40 + (n * 2 + i * 9) % 120;
                SDL_RenderDrawPoint(r, x + (int)(r1 * std::cos(a)), y + (int)(r1 * std::sin(a)));
            }
            if (well.flashTimer > 0) {
                SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)well.flashTimer);
                SDL_RenderFillRect(r, &full);
            }
            return;
        }
        // back tide rings (upper half of orbit, behind the sphere)
        for (int i = 0; i < 4; ++i) {
            if (!well.ringAlive[i]) continue;
            double a = well.ringAngle[i] * ch4::D2R;
            if (std::sin(a) >= 0) continue;
            drawTideRing(r, x, y, i, a, 150);
        }
        // inner black hole + warm accretion photon ring
        ch4::fillCircle(r, x, y, 40, 3, 3, 7, 255);
        for (int k = 0; k < 3; ++k) {
            int rr = 44 + k * 7;
            ch4::drawCircleOutline(r, x, y, rr, 230, 150, 60, (Uint8)(130 - k * 30));
        }
        ch4::drawArc(r, x, y, 51, -2.1, -0.5, 255, 220, 150, 200);   // bright photon side
        ch4::fillCircle(r, x, y, 7, 0, 0, 0, 255);   // event horizon point
        // glass shell (translucent ball + double rim + highlight arc + dark side)
        ch4::fillCircle(r, x, y, 95, 40, 60, 90, 26);
        ch4::drawCircleOutline(r, x, y, 95, 170, 205, 235, 200);
        ch4::drawCircleOutline(r, x, y, 88, 120, 160, 205, 120);
        ch4::drawArc(r, x, y, 91, 200.0 * ch4::D2R, 300.0 * ch4::D2R, 220, 240, 255, 150);
        ch4::drawArc(r, x, y, 88, -30.0 * ch4::D2R, 60.0 * ch4::D2R, 20, 30, 50, 120);
        // front tide rings (lower half of orbit, in front)
        for (int i = 0; i < 4; ++i) {
            if (!well.ringAlive[i]) continue;
            double a = well.ringAngle[i] * ch4::D2R;
            if (std::sin(a) < 0) continue;
            drawTideRing(r, x, y, i, a, 255);
        }
        // seam (cross cracks + bright core)
        if (well.seamOpen) {
            ArtFX::glowLine(r, x, y, x + 44, y + 44, 210, 235, 255, 200, 2);
            ArtFX::glowLine(r, x, y, x - 44, y + 44, 210, 235, 255, 200, 2);
            ArtFX::glowLine(r, x, y, x + 44, y - 44, 210, 235, 255, 200, 2);
            ArtFX::glowLine(r, x, y, x - 44, y - 44, 210, 235, 255, 200, 2);
            ch4::fillCircle(r, x, y, 12, 240, 250, 255, 255);
        }
    }

    void drawRescue(SDL_Renderer* r) const {
        // dark chamber, red alarm
        SDL_SetRenderDrawColor(r, 10, 8, 12, 255);
        SDL_Rect full = {0, 0, WIN_WIDTH, WIN_HEIGHT};
        SDL_RenderFillRect(r, &full);
        int a = (frame / 10) % 2 ? 40 : 22;
        SDL_SetRenderDrawColor(r, 255, 40, 30, (Uint8)a);
        SDL_RenderFillRect(r, &full);
        // Bryssa's broken trainer near center
        int x = 400, y = 260;
        SDL_Point wl[4] = {{x - 8, y}, {x - 26, y + 12}, {x - 24, y + 18}, {x - 6, y + 14}};
        SDL_Point wr[4] = {{x + 8, y}, {x + 26, y + 12}, {x + 24, y + 18}, {x + 6, y + 14}};
        SDL_Point fu[5] = {{x, y - 20}, {x + 6, y - 4}, {x + 5, y + 16}, {x - 5, y + 16}, {x - 6, y - 4}};
        ArtFX::fillPoly(r, wl, 4, 90, 90, 100, 255);
        ArtFX::fillPoly(r, wr, 4, 90, 90, 100, 255);
        ArtFX::fillPoly(r, fu, 5, 210, 214, 220, 255);
        // broken wing + spark
        SDL_SetRenderDrawColor(r, 150, 40, 40, 200);
        SDL_RenderDrawLine(r, x - 26, y + 12, x - 34, y + 20);
        if ((frame / 8) % 2) {
            SDL_SetRenderDrawColor(r, 255, 200, 120, 255);
            SDL_RenderDrawPoint(r, x - 30, y + 16);
        }
    }

    void drawExitGlow(SDL_Renderer* r) const {
        ArtFX::BlendGuard g(r);
        int a = (frame / 8) % 2 ? 210 : 150;
        SDL_SetRenderDrawColor(r, 230, 245, 255, (Uint8)a);
        SDL_Rect e = {340, 0, 120, 14};
        SDL_RenderFillRect(r, &e);
        SDL_SetRenderDrawColor(r, 255, 255, 255, 240);
        SDL_RenderDrawLine(r, 340, 0, 340, 90);
        SDL_RenderDrawLine(r, 460, 0, 460, 90);
        SDL_Point shaft[4] = {{340, 0}, {460, 0}, {540, 140}, {260, 140}};
        ArtFX::fillPoly(r, shaft, 4, 200, 235, 255, 46);
    }

    void drawFinalFlash(SDL_Renderer* r) const {
        int a = flashTimer > 0 ? (int)(flashTimer * 4) : 0;
        if (a > 255) a = 255;
        SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)a);
        SDL_Rect full = {0, 0, WIN_WIDTH, WIN_HEIGHT};
        SDL_RenderFillRect(r, &full);
        SDL_SetRenderDrawColor(r, 40, 120, 160, 255);
        // small stars
        for (int i = 0; i < 30; ++i) {
            int x = (int)(ch4::hash01(i * 7) * 800);
            int y = (int)(ch4::hash01(i * 13) * 600);
            SDL_RenderDrawPoint(r, x, y);
        }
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
        // HP hearts (top-right)
        HUDBase::drawHPHearts(r, font, hp, PLAYER_MAX_HP, WIN_WIDTH - 16, 12, true);
        // score (top-left)
        char buf[32];
        snprintf(buf, sizeof(buf), "SCORE %d", score);
        font.drawStringColor(r, buf, 16, 12, 2, 220, 235, 225, 255);
        // boss bar (top-center)
        const char* name = nullptr;
        if (phase == BOSS1) name = "FORNAX";
        else if (phase == BOSS2) name = "CHORUS";
        else if (phase == BOSS3) name = "PORTCULLIS";
        else if (phase == PROLIFERATRIX) name = "PROLIFERATRIX";
        else if (phase == WELL) name = "THE WELL";
        if (name) {
            int hpB, maxB; bossBarInfo(hpB, maxB);
            if (maxB <= 0) maxB = 1;
            HUDBase::drawBossBar(r, font, name, hpB, maxB, 260, 40, 280, 10);
        }
        // escape countdown
        if (phase == ESCAPE) {
            int s = escapeTimeLeft / 60;
            char t[32];
            snprintf(t, sizeof(t), "ESCAPE %d:%02d", s / 60, s % 60);
            font.drawStringColor(r, t, WIN_WIDTH / 2 - 64, 12, 2, 255, 120, 120, 255);
        }
        // checkpoint banner
        if (phase == CP1 || phase == CP2 || phase == CP3) {
            char c[40];
            snprintf(c, sizeof(c), "CHECKPOINT %d", checkpoint);
            int a = 255 - (phaseTimer > 60 ? (phaseTimer - 60) * 4 : 0);
            if (a < 0) a = 0;
            font.drawStringColor(r, c, WIN_WIDTH / 2 - 60, 250, 2, 140, 255, 160, a);
        }
        // pulse bar (bottom-left)
        HUDBase::drawEnergyBar(r, 100, WIN_HEIGHT - 22, 90, 8,
                               pulseCharge / (float)PULSE_MAX, pulseCharge >= PULSE_MAX);
    }
};
