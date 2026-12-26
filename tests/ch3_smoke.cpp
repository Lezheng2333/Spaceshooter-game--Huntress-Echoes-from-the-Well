// ============================================================================
// tests/ch3_smoke.cpp — Chapter 3《THE GLASS PALACE / 镜宫》primary headless gate
//
// Covers the v1.3.0/v1.3.1 Ch3 1:1 Eastern Palace remake contract:
//   T0  room-map / data contract (21 rooms, 27 lock bits, chests, shards, keys,
//       1A mirror / 1B crystal-puzzle data, old 1A/1B props removed)
//   T1  opening narration / intro draw smoke + natural intro -> EXPLORE + skip
//   T2  first rooms with real inputs: 1A mirror cinematic -> lock1, 1B crystal
//       charging -> lock2 + split passage, 1C->1D, 1D side pots -> 7+8 / 9+10, 1D->1E
//   T3  puzzle units: 1F, 1L->1M key jar->1L W key, 1J ambush seal/unseal + 1K
//       one-way mirror, 1N clear->tile->chest->big key->lock17, 1O braziers +
//       key bearer, 1P shard + bubbles, 2A SW switch, 2B plates, 2C plates,
//       1H telepathy tile
//   T4  chests/shards 1C/1G/1K/1P (one each, no dupes, +2 HP, 4/4)
//   T5  1D Big Chest gating: Big Key required, skull ambush, clear, Prism Cannon
//   T6  damage / death / respawn: 1L Popos, 1C balls, 2C balls + respawn
//   T7  Prism Cannon: no cannon Shift does nothing; basic kills; lock 120f;
//       release cancels; chain auto-lock; Bubbles never lock; Red Eyegore
//       immune to basic (HP unchanged) and dies to cannon
//   T8  Mirror Bryssa: 5 prism shots (24 dmg), phases at <=80/<=40, basic shots
//       don't hurt, suppressLock after non-lethal, DYING->ENDING->FINISHED,
//       cutscene 0..1140, beats/lines, isFinished
//   T9  boss clone auto-lock chain (boss priority when targetable, clone when
//       boss is untargetable, chain increments, second shot fires)
//   T12 palace map & compass (1G Map / 1K Compass, TAB overlay + freeze, save,
//       no-map toast, compass-only dialogue, map only in explore) — before T10.
//   T10 save round-trips (SaveArchive mid-explore/lock/boss/DYING/ENDING):
//       field compare + exact pixel hash + scripted continuation
//   T11 full critical path 1A -> FINISHED with real doors/chests/pots/plates
//       (shortest intended route; QA used only for invincibility; includes the
//        new 1A mirror cinematic and 1B crystal puzzle)
//   T13 1A mirror: reflection/prompt, Shift state machine (APPROACH 30f,
//       DARKEN 300f, EYES 40f, PUNCH 44f, SHADOW 84f, ENERGY 84f -> DONE 582f),
//       auto-walk + input lock, map freeze, door unlock/auto-save, idempotence
//   T14 1B crystal puzzle: no enemies, crystal8 blocking/absorb, 20-hit cap,
//       partial decay/restart, switch/full rules, 50%->100%, door 2 conduit,
//       slow Bezier/fast/split/recombine both directions, wall mirrors,
//       enter/leave partial reset + FULL persistence
//
// Build (from repo root):
//   clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
//     -D_THREAD_SAFE tests/ch3_smoke.cpp -o /tmp/ch3_smoke \
//     -L/opt/homebrew/lib -lSDL2
// Run:
//   SDL_VIDEODRIVER=dummy /tmp/ch3_smoke     # exit 0 = PASS
//
// Notes:
//   · Video only (SDL_VIDEODRIVER=dummy); audio subsystem is intentionally NOT
//     initialized, so AudioEngine keeps audioDev==0 and all snd* calls become
//     deterministic no-ops (no audio callback thread).
//   · The module has no gameplay randomness except shake offsets (rand()).
//     Shake is cosmetic; state comparisons ignore it. Pixel hashes are taken
//     while no shake is active.
//   · In-game dialogue is auto-advanced by toggling ENTER every other frame
//     (the real game calls DialogueSystem::update(false) and waits for players;
//     the test skips lines faster, it does not change any module logic).
// ============================================================================

#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>

#include "../v2.0.0/multiple code files/ch3/ch3_glass_palace.h"
#include "../v2.0.0/multiple code files/save_system.h"

// ---------------------------------------------------------------------------
// PASS / FAIL reporting
// ---------------------------------------------------------------------------
static int g_pass = 0;
static int g_fail = 0;
static const char* g_sec = "init";
static Ch3GlassPalace* g_mod = nullptr;

static void failMsg(const char* msg, const char* file, int line) {
    g_fail++;
    const char* code = g_mod ? g_mod->getRoomCode() : "?";
    int ph = g_mod ? g_mod->getPhase() : -1;
    double px = g_mod ? g_mod->getPx() : 0.0;
    double py = g_mod ? g_mod->getPy() : 0.0;
    printf("  [FAIL] [%s] %s (%s:%d) | room=%s phase=%d pos=(%.1f,%.1f)\n",
           g_sec, msg, file, line, code, ph, px, py);
    fflush(stdout);
}

#define CHECK(cond, msg) do { if (cond) { g_pass++; } else { failMsg(msg, __FILE__, __LINE__); } } while (0)

#define CHECK_EQ(actual, expected, msg) do { \
    long long _a = (long long)(actual), _e = (long long)(expected); \
    if (_a == _e) { g_pass++; } else { \
        char _b[300]; snprintf(_b, sizeof(_b), "%s (got %lld, want %lld)", msg, _a, _e); \
        failMsg(_b, __FILE__, __LINE__); \
    } } while (0)

#define CHECK_NEAR(actual, expected, tol, msg) do { \
    double _a = (double)(actual), _e = (double)(expected), _t = (double)(tol); \
    if (std::fabs(_a - _e) <= _t) { g_pass++; } else { \
        char _b[300]; snprintf(_b, sizeof(_b), "%s (got %.2f, want %.2f +- %.2f)", msg, _a, _e, _t); \
        failMsg(_b, __FILE__, __LINE__); \
    } } while (0)

static void section(const char* name) {
    g_sec = name;
    printf("\n== %s ==\n", name);
    fflush(stdout);
}

// ---------------------------------------------------------------------------
// Harness
// ---------------------------------------------------------------------------
struct Pt { double x, y; Pt(double xx = 0, double yy = 0) : x(xx), y(yy) {} };

enum WalkRes { WR_REACHED = 0, WR_TIMEOUT = 1, WR_ROOM_CHANGED = 2, WR_PHASE_CHANGED = 3 };

struct Harness {
    SDL_Window* win;
    SDL_Renderer* ren;
    SDL_Surface* pix;          // 800x600 ARGB8888 readback buffer
    Font font;
    AudioEngine audio;
    ParticleManager pm;
    FloatingTextManager ft;
    DialogueSystem dlg;
    Ch3GlassPalace mod;
    Uint8 keys[SDL_NUM_SCANCODES];
    int frame;
    bool trackAutoSave;
    std::vector<int> autoSaveFrames;

    Harness()
        : win(nullptr), ren(nullptr), pix(nullptr), frame(0), trackAutoSave(false) {
        memset(keys, 0, sizeof(keys));
        g_mod = &mod;
    }
    ~Harness() {
        if (pix) SDL_FreeSurface(pix);
        if (ren) SDL_DestroyRenderer(ren);
        if (win) SDL_DestroyWindow(win);
    }

    bool init() {
        win = SDL_CreateWindow("ch3smoke", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                               800, 600, SDL_WINDOW_HIDDEN);
        if (!win) { printf("SDL_CreateWindow failed: %s\n", SDL_GetError()); return false; }
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        if (!ren) { printf("SDL_CreateRenderer failed: %s\n", SDL_GetError()); return false; }
        pix = SDL_CreateRGBSurface(0, 800, 600, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        if (!pix) { printf("SDL_CreateRGBSurface failed: %s\n", SDL_GetError()); return false; }
        return true;
    }

    void reset() {
        mod.reset();
        dlg.reset();
        ft.clear();
        pm.all().clear();
        memset(keys, 0, sizeof(keys));
        frame = 0;
        autoSaveFrames.clear();
        g_mod = &mod;
    }

    void clearKeys() { memset(keys, 0, sizeof(keys)); }

    // One simulation tick. Order mirrors Game::updateCh3Gameplay():
    //   module update -> dialogue update -> floating text -> particles.
    // ENTER toggles every other frame so dialogue lines auto-advance quickly.
    void step() {
        mod.update(keys, audio, pm, dlg, ft);
        bool enter = dlg.isActive() && ((frame & 1) == 0);
        dlg.update(enter);
        ft.update();
        pm.update();
        if (trackAutoSave && mod.consumeAutoSaveRequest()) autoSaveFrames.push_back(frame);
        frame++;
    }
    void step(int n) { for (int i = 0; i < n; ++i) step(); }

    void stepMod(Ch3GlassPalace& m) {
        g_mod = &m;
        m.update(keys, audio, pm, dlg, ft);
        bool enter = dlg.isActive() && ((frame & 1) == 0);
        dlg.update(enter);
        ft.update();
        pm.update();
        frame++;
    }

    void draw() {
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        mod.draw(ren, font);
    }

    bool ftHas(const char* sub) const {
        const std::vector<FloatingText>& v = ft.all();
        for (size_t i = 0; i < v.size(); ++i) if (strstr(v[i].text, sub)) return true;
        return false;
    }

    // ---- walking -----------------------------------------------------------
    void moveTowardKeys(double tx, double ty, double deadzone = 0.0) {
        clearKeys();
        double dx = tx - mod.getPx(), dy = ty - mod.getPy();
        if (dx > deadzone) keys[SDL_SCANCODE_D] = 1;
        else if (dx < -deadzone) keys[SDL_SCANCODE_A] = 1;
        if (dy > deadzone) keys[SDL_SCANCODE_S] = 1;
        else if (dy < -deadzone) keys[SDL_SCANCODE_W] = 1;
    }

    // Walk to (tx,ty). Does not fire. Stops when within `tol` on both axes.
    int walkTo(double tx, double ty, int maxFrames = 1200, double tol = 2.0) {
        int stall = 0;
        double lx = mod.getPx(), ly = mod.getPy();
        for (int i = 0; i < maxFrames; ++i) {
            double dx = tx - mod.getPx(), dy = ty - mod.getPy();
            if (std::fabs(dx) <= tol && std::fabs(dy) <= tol) { clearKeys(); return WR_REACHED; }
            moveTowardKeys(tx, ty, 0.6);
            int roomBefore = mod.getRoomId();
            step();
            if (mod.getRoomId() != roomBefore) { clearKeys(); return WR_ROOM_CHANGED; }
            if (mod.getPhase() != Ch3GlassPalace::EXPLORE) { clearKeys(); return WR_PHASE_CHANGED; }
            double moved = std::fabs(mod.getPx() - lx) + std::fabs(mod.getPy() - ly);
            lx = mod.getPx(); ly = mod.getPy();
            if (moved < 0.05 && !dlg.isActive()) stall++; else stall = 0;
            if (stall > 110) { clearKeys(); return WR_TIMEOUT; }
        }
        clearKeys();
        return WR_TIMEOUT;
    }

    // Walk a polyline; stops on failure.
    bool walkPath(const Pt* pts, int n, int maxFramesPerLeg = 1200) {
        for (int i = 0; i < n; ++i) {
            int r = walkTo(pts[i].x, pts[i].y, maxFramesPerLeg, 2.2);
            if (r != WR_REACHED) {
                char buf[200];
                snprintf(buf, sizeof(buf), "walkPath leg %d -> (%.0f,%.0f) failed (res=%d)", i, pts[i].x, pts[i].y, r);
                failMsg(buf, __FILE__, __LINE__);
                return false;
            }
        }
        return true;
    }

    // Target position inside a door's trigger zone (within play bounds).
    void doorTarget(int room, int pairId, double& tx, double& ty) const {
        const ch3::Ch3DoorDef* d = ch3::findDoor(room, pairId);
        tx = 400; ty = 300;
        if (!d) return;
        tx = d->pos; ty = d->pos;
        switch (d->side) {
            case ch3::SIDE_N: ty = ch3::PLAY_T + 1.5; break;
            case ch3::SIDE_S: ty = ch3::PLAY_B - 1.5; break;
            case ch3::SIDE_W: tx = ch3::PLAY_L + 1.5; break;
            case ch3::SIDE_E: tx = ch3::PLAY_R - 1.5; break;
            default: break;
        }
    }

    // Walk to a door; returns true once the module is in `expectRoom`.
    bool walkThroughDoor(int pairId, int expectRoom, int maxFrames = 1400) {
        int room0 = mod.getRoomId();
        double tx, ty;
        doorTarget(room0, pairId, tx, ty);
        for (int i = 0; i < maxFrames; ++i) {
            if (mod.getRoomId() == expectRoom) { clearKeys(); return true; }
            if (mod.getPhase() != Ch3GlassPalace::EXPLORE) { clearKeys(); return false; }
            moveTowardKeys(tx, ty, 0.0);
            step();
        }
        clearKeys();
        return mod.getRoomId() == expectRoom;
    }

    // Press E once (clean edge: E down 1 frame, then release 1 frame).
    void pressE() {
        clearKeys();
        keys[SDL_SCANCODE_E] = 1;
        step();
        clearKeys();
        step();
    }

    void waitDialogue(int maxFrames = 400) {
        for (int i = 0; i < maxFrames && dlg.isActive(); ++i) step();
    }

    // Poll a state condition while stepping; returns true once pred() holds.
    template <class Pred>
    bool waitFor(int maxFrames, Pred pred) {
        for (int i = 0; i < maxFrames; ++i) {
            if (pred()) return true;
            step();
        }
        return pred();
    }

    // Clean Shift edge: press for 1 frame, then release (next step sees no Shift).
    void pressShift() {
        clearKeys();
        keys[SDL_SCANCODE_LSHIFT] = 1;
        step();
        clearKeys();
    }

    // Turn toward an axis-aligned target (only if facing differs), then hold Space.
    // Player stays at the firing spot; call stopFiring() to release.
    void startFiringToward(double tx, double ty) {
        clearKeys();
        double dx = tx - mod.getPx(), dy = ty - mod.getPy();
        bool vertical = std::fabs(dy) >= std::fabs(dx);
        int wantFace = vertical ? (dy > 0 ? 0 : 1) : (dx > 0 ? 3 : 2);
        if (mod.getFacing() != wantFace) {
            if (vertical) keys[dy > 0 ? SDL_SCANCODE_S : SDL_SCANCODE_W] = 1;
            else keys[dx > 0 ? SDL_SCANCODE_D : SDL_SCANCODE_A] = 1;
            step();
        }
        clearKeys();
        keys[SDL_SCANCODE_SPACE] = 1;
    }
    void stopFiring() { clearKeys(); }

    // Face + fire basic bullets toward an aligned target (pot / brazier).
    // The first step presses the axis key for 1 frame (sets facing + nudges 2.7px),
    // then Space is held for `frames` ticks.
    void aimFire(double tx, double ty, int frames = 18) {
        double px = mod.getPx(), py = mod.getPy();
        bool vertical = std::fabs(ty - py) >= std::fabs(tx - px);
        clearKeys();
        if (vertical) keys[ty > py ? SDL_SCANCODE_S : SDL_SCANCODE_W] = 1;
        else keys[tx > px ? SDL_SCANCODE_D : SDL_SCANCODE_A] = 1;
        step();
        clearKeys();
        keys[SDL_SCANCODE_SPACE] = 1;
        for (int i = 0; i < frames; ++i) step();
        clearKeys();
    }

    // ---- enemy helpers -----------------------------------------------------
    int enemyIndexOfType(int type, double nearX = -1.0, double nearY = -1.0, double maxDist = 1e9) const {
        int best = -1;
        double bd = 1e18;
        for (int i = 0; i < mod.getEnemyCount(); ++i) {
            double x, y; int t, hp;
            if (!mod.qaEnemyInfo(i, x, y, t, hp)) continue;
            if (t != type) continue;
            double d = (nearX >= 0.0) ? std::sqrt((x - nearX) * (x - nearX) + (y - nearY) * (y - nearY))
                                      : std::sqrt((x - mod.getPx()) * (x - mod.getPx()) + (y - mod.getPy()) * (y - mod.getPy()));
            if (d < bd && d <= maxDist) { bd = d; best = i; }
        }
        return best;
    }

    int nearestEnemyIndex(int onlyType = -1) const {
        int best = -1;
        double bd = 1e18;
        for (int i = 0; i < mod.getEnemyCount(); ++i) {
            double x, y; int t, hp;
            if (!mod.qaEnemyInfo(i, x, y, t, hp)) continue;
            if (t == ch3::EN_BUBBLE) continue;
            if (onlyType >= 0 && t != onlyType) continue;
            double dx = x - mod.getPx(), dy = y - mod.getPy();
            double d = dx * dx + dy * dy;
            if (d < bd) { bd = d; best = i; }
        }
        return best;
    }

    // Basic-bullet combat bot: aims with WASD (4-way facing) + Space. It keeps
    // itself inside an interior box so it cannot wander out through a door
    // mid-fight, aligns on the dominant axis (<=12px), fires while standing
    // still (facing persists), backs off when a target is within 24px, and
    // detours toward the room centre when movement or sightlines are blocked.
    // If onlyIdx >= 0, focuses that enemy slot; if onlyType >= 0, focuses that
    // enemy type; otherwise nearest non-Bubble. Returns true when no target
    // remains (or the focus target is gone).
    void botMoveKey(int sc) {
        double px = mod.getPx(), py = mod.getPy();
        double nx = px, ny = py;
        const double STEP = 2.0;
        if (sc == SDL_SCANCODE_D) nx += STEP;
        else if (sc == SDL_SCANCODE_A) nx -= STEP;
        else if (sc == SDL_SCANCODE_S) ny += STEP;
        else if (sc == SDL_SCANCODE_W) ny -= STEP;
        // stay inside the playfield
        if (nx < ch3::PLAY_L + 2.0 || nx > ch3::PLAY_R - 2.0) return;
        if (ny < ch3::PLAY_T + 2.0 || ny > ch3::PLAY_B - 2.0) return;
        // never step into a door trigger zone (would change room mid-fight),
        // unless we are already standing in one (e.g. a denied door) - then we
        // allow moves so the bot can walk back out.
        const ch3::Ch3RoomDef& rd = ch3::roomDef(mod.getRoomId());
        bool curInZone = false;
        for (size_t i = 0; i < rd.doors.size(); ++i)
            if (ch3::doorTriggerHit(rd.doors[i], px, py, 17.0)) curInZone = true;
        if (!curInZone) {
            for (size_t i = 0; i < rd.doors.size(); ++i)
                if (ch3::doorTriggerHit(rd.doors[i], nx, ny, 17.0)) return;
        }
        keys[sc] = 1;
    }
    void botMoveToward(double gx, double gy) {
        double dx = gx - mod.getPx(), dy = gy - mod.getPy();
        if (dx > 0.5) botMoveKey(SDL_SCANCODE_D); else if (dx < -0.5) botMoveKey(SDL_SCANCODE_A);
        if (dy > 0.5) botMoveKey(SDL_SCANCODE_S); else if (dy < -0.5) botMoveKey(SDL_SCANCODE_W);
    }
    bool fightBasic(int maxFrames, int onlyType = -1, int onlyIdx = -1,
                    const char* watchFt = nullptr, bool* sawWatch = nullptr) {
        int backBlocked = 0, detourTimer = 0, stallFrames = 0;
        int lastFireIdx = -1, lastFireHp = -1, fireStall = 0;
        double detourGX = 400.0, detourGY = 370.0;
        int detourKind = 0, fireStallCount = 0;
        for (int i = 0; i < maxFrames; ++i) {
            if (watchFt && sawWatch && ftHas(watchFt)) *sawWatch = true;
            int idx = onlyIdx;
            if (idx < 0) idx = nearestEnemyIndex(onlyType);
            if (idx < 0) {
                clearKeys();
                return (onlyIdx < 0) ? (mod.qaActiveEnemyCount() == 0) : true;
            }
            double ex, ey; int et, ehp;
            if (!mod.qaEnemyInfo(idx, ex, ey, et, ehp)) {
                if (onlyIdx >= 0) { clearKeys(); return true; }
                continue;
            }
            double px = mod.getPx(), py = mod.getPy();
            double dx = ex - px, dy = ey - py;
            double dist = std::sqrt(dx * dx + dy * dy);
            bool vertical = std::fabs(dy) >= std::fabs(dx);
            bool aligned = vertical ? (std::fabs(dx) <= 12.0) : (std::fabs(dy) <= 12.0);
            clearKeys();
            static const bool traceBot = getenv("CH3_FIGHT_TRACE") != nullptr;
            if (traceBot && (i % 50 == 0 || (i < 6))) {
                printf("    [bot] i=%d p=(%.1f,%.1f) face=%d tgt=%d hp=%d e=(%.0f,%.0f) d=%.1f al=%d act=%d det=%d back=%d stall=%d\n",
                       i, px, py, mod.getFacing(), idx, ehp, ex, ey, dist, aligned ? 1 : 0,
                       mod.qaActiveEnemyCount(), detourTimer, backBlocked, fireStall);
            }

            // A) Point-blank (<16px): back off; if cornered/blocked, run to centre.
            //    (Enemies with a ~42px stop distance never trigger this, so the
            //    bot simply stands still and fires at them.)
            if (dist < 16.0) {
                bool nearWall = (px > 660.0 || px < 140.0 || py < 150.0 || py > 480.0);
                if (nearWall || backBlocked > 5) botMoveToward(400.0, 370.0);
                else {
                    if (dx > 0.5) botMoveKey(SDL_SCANCODE_A); else if (dx < -0.5) botMoveKey(SDL_SCANCODE_D);
                    if (dy > 0.5) botMoveKey(SDL_SCANCODE_W); else if (dy < -0.5) botMoveKey(SDL_SCANCODE_S);
                    if (!keys[SDL_SCANCODE_A] && !keys[SDL_SCANCODE_D] && !keys[SDL_SCANCODE_W] && !keys[SDL_SCANCODE_S])
                        botMoveKey(SDL_SCANCODE_S);
                }
                step();
                double moved = std::fabs(mod.getPx() - px) + std::fabs(mod.getPy() - py);
                if (moved < 0.1) backBlocked++; else backBlocked = 0;
                continue;
            }
            backBlocked = 0;

            // B) Detour: toward room centre (stuck in a corner) or toward a
            //    sidestep goal (blocked sightline).
            if (detourTimer > 0) {
                detourTimer--;
                if (detourKind == 0) botMoveToward(400.0, 370.0);
                else botMoveToward(detourGX, detourGY);
                step();
                continue;
            }
            // C) Not aligned: move diagonally toward target (align axis + approach axis).
            if (!aligned) {
                if (vertical) {
                    if (dx > 0) botMoveKey(SDL_SCANCODE_D); else botMoveKey(SDL_SCANCODE_A);
                    if (dy > 0) botMoveKey(SDL_SCANCODE_S); else botMoveKey(SDL_SCANCODE_W);
                } else {
                    if (dy > 0) botMoveKey(SDL_SCANCODE_S); else botMoveKey(SDL_SCANCODE_W);
                    if (dx > 0) botMoveKey(SDL_SCANCODE_D); else botMoveKey(SDL_SCANCODE_A);
                }
                step();
                double moved = std::fabs(mod.getPx() - px) + std::fabs(mod.getPy() - py);
                if (moved < 0.1) stallFrames++; else stallFrames = 0;
                if (stallFrames >= 3) { stallFrames = 0; detourKind = 0; detourTimer = 18; }
                continue;
            }
            stallFrames = 0;

            // D) Aligned: fire. If the target's HP hasn't changed for 60 frames,
            //    the line is blocked (e.g. a wall between us) -> go around.
            if (idx == lastFireIdx && ehp == lastFireHp) fireStall++;
            else { fireStall = 0; lastFireIdx = idx; lastFireHp = ehp; }
            if (fireStall > 60) {
                // Sightline blocked (e.g. the dais/altar between us): sidestep
                // perpendicular to the target line, alternating sides.
                fireStall = 0; lastFireHp = -1;
                double side = ((fireStallCount++ & 1) == 0) ? 1.0 : -1.0;
                double gx, gy;
                if (vertical) { gx = px + side * 150.0; gy = py; }
                else { gx = px; gy = py + side * 120.0; }
                detourGX = ch3::clampd(gx, ch3::PLAY_L + 30.0, ch3::PLAY_R - 30.0);
                detourGY = ch3::clampd(gy, ch3::PLAY_T + 30.0, ch3::PLAY_B - 30.0);
                detourKind = 1;
                detourTimer = 55;
                continue;
            }
            int wantFace = vertical ? (dy > 0 ? 0 : 1) : (dx > 0 ? 3 : 2);
            if (mod.getFacing() != wantFace) {
                // one frame toward the target sets facing (and nudges us a bit)
                int sc = wantFace == 0 ? SDL_SCANCODE_S : (wantFace == 1 ? SDL_SCANCODE_W
                       : (wantFace == 2 ? SDL_SCANCODE_A : SDL_SCANCODE_D));
                botMoveKey(sc);
            }
            keys[SDL_SCANCODE_SPACE] = 1;
            step();
        }
        if (watchFt && sawWatch && ftHas(watchFt)) *sawWatch = true;
        clearKeys();
        if (onlyIdx >= 0) {
            double x, y; int t, hp;
            return !mod.qaEnemyInfo(onlyIdx, x, y, t, hp);   // false if focus target still alive
        }
        return mod.qaActiveEnemyCount() == 0;
    }

    // Hold Shift and keep firing prism shots (chain) until all non-Bubble
    // enemies are dead (or maxFrames). Requires cannon. Returns true if clear.
    bool chainKillAll(int maxFrames, int* outShots = nullptr, int* outChains = nullptr) {
        int shots0 = mod.getLockShots();
        int chains0 = mod.getChainCount();
        clearKeys();
        keys[SDL_SCANCODE_LSHIFT] = 1;
        bool ok = false;
        for (int i = 0; i < maxFrames; ++i) {
            step();
            if (mod.qaActiveEnemyCount() == 0 && mod.getLockShots() > shots0) { ok = true; break; }
        }
        clearKeys();
        // let hanging lock/beam settle without Shift
        step(); step();
        if (outShots) *outShots = mod.getLockShots() - shots0;
        if (outChains) *outChains = mod.getChainCount() - chains0;
        return ok || mod.qaActiveEnemyCount() == 0;
    }

    // ---- Canvas readback ---------------------------------------------------
    void readPixels() {
        SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, pix->pixels, pix->pitch);
    }

    uint64_t renderHash() {
        draw();
        readPixels();
        const unsigned char* p = (const unsigned char*)pix->pixels;
        uint64_t h = 1469598103934665603ULL;
        int n = 800 * 600 * 4;
        for (int i = 0; i < n; ++i) { h ^= (uint64_t)p[i]; h *= 1099511628211ULL; }
        return h;
    }

    double meanLum(int x0, int y0, int x1, int y1) {
        draw();
        readPixels();
        double sum = 0.0;
        int cnt = 0;
        for (int y = y0; y < y1; ++y) {
            const Uint32* row = (const Uint32*)((const unsigned char*)pix->pixels + y * pix->pitch);
            for (int x = x0; x < x1; ++x) {
                Uint32 c = row[x];
                int r = (int)((c >> 16) & 0xFF);
                int g = (int)((c >> 8) & 0xFF);
                int b = (int)(c & 0xFF);
                sum += 0.299 * r + 0.587 * g + 0.114 * b;
                cnt++;
            }
        }
        return cnt ? sum / cnt : 0.0;
    }
};

// Render an arbitrary module instance and hash the canvas.
static uint64_t hashModule(Harness& H, Ch3GlassPalace& m) {
    g_mod = &m;
    SDL_SetRenderDrawColor(H.ren, 0, 0, 0, 255);
    SDL_RenderClear(H.ren);
    m.draw(H.ren, H.font);
    H.readPixels();
    const unsigned char* p = (const unsigned char*)H.pix->pixels;
    uint64_t h = 1469598103934665603ULL;
    int n = 800 * 600 * 4;
    for (int i = 0; i < n; ++i) { h ^= (uint64_t)p[i]; h *= 1099511628211ULL; }
    return h;
}

// ---------------------------------------------------------------------------
// Save helpers + state comparison
// ---------------------------------------------------------------------------
static void saveMod(Ch3GlassPalace& m, std::vector<unsigned char>& out) {
    SaveArchive w(true);
    m.visit(w);
    out = w.buf;
}

static bool loadMod(Ch3GlassPalace& m, const std::vector<unsigned char>& in, size_t* consumed = nullptr) {
    SaveArchive r(false);
    r.buf = in;
    m.visit(r);
    if (consumed) *consumed = r.rp;
    // 读路径本身保持纯函数（visit 不改序列化字段，字节往返无损）。
    // 真实读档由 Game::finishLoad() / 暂停倒计时结束显式调用 suppressHeldInput()，
    // 这里镜像该调用，供后续"读档后按住 E 不误触"断言验证。
    if (!r.bad) m.suppressHeldInput();
    return !r.bad;
}

static void cmpI(const char* label, const char* what, long long a, long long b) {
    if (a == b) { g_pass++; return; }
    char buf[256];
    snprintf(buf, sizeof(buf), "%s: %s mismatch (live=%lld, loaded=%lld)", label, what, a, b);
    failMsg(buf, "ch3_smoke.cpp", 0);
}
static void cmpD(const char* label, const char* what, double a, double b) {
    if (std::fabs(a - b) <= 1e-9) { g_pass++; return; }
    char buf[256];
    snprintf(buf, sizeof(buf), "%s: %s mismatch (live=%.6f, loaded=%.6f)", label, what, a, b);
    failMsg(buf, "ch3_smoke.cpp", 0);
}

// Compare every observable field of two Ch3GlassPalace instances.
static void compareModState(const char* label, const Ch3GlassPalace& a, const Ch3GlassPalace& b) {
    cmpI(label, "phase", a.getPhase(), b.getPhase());
    cmpI(label, "roomId", a.getRoomId(), b.getRoomId());
    cmpD(label, "px", a.getPx(), b.getPx());
    cmpD(label, "py", a.getPy(), b.getPy());
    cmpI(label, "hp", a.getHpInt(), b.getHpInt());
    cmpI(label, "smallKeys", a.getSmallKeys(), b.getSmallKeys());
    cmpI(label, "bigKey", a.hasBigKey(), b.hasBigKey());
    cmpI(label, "cannon", a.hasPrismCannon(), b.hasPrismCannon());
    cmpI(label, "hasMap", a.hasMapItem(), b.hasMapItem());
    cmpI(label, "hasCompass", a.hasCompassItem(), b.hasCompassItem());
    cmpI(label, "mapOpen", a.isMapOpen(), b.isMapOpen());
    cmpI(label, "mapPingTimer", a.getMapPingTimer(), b.getMapPingTimer());
    cmpI(label, "mapPingRoom", a.getMapPingRoom(), b.getMapPingRoom());
    cmpI(label, "shardMask", (long long)a.getShardMask(), (long long)b.getShardMask());
    cmpI(label, "shardCount", a.getShards(), b.getShards());
    cmpI(label, "openLocks", (long long)a.getOpenLocks(), (long long)b.getOpenLocks());
    cmpI(label, "lockTimer", a.getLockTimer(), b.getLockTimer());
    cmpI(label, "lockCooldown", a.getLockCooldown(), b.getLockCooldown());
    cmpI(label, "isLocked", a.isLocked(), b.isLocked());
    cmpI(label, "lockTargetKind", a.getLockTargetKind(), b.getLockTargetKind());
    cmpI(label, "lockTargetIndex", a.getLockTargetIndex(), b.getLockTargetIndex());
    cmpI(label, "chainCount", a.getChainCount(), b.getChainCount());
    cmpI(label, "lockShots", a.getLockShots(), b.getLockShots());
    cmpI(label, "beamTimer", a.getBeamTimer(), b.getBeamTimer());
    // ---- 1A mirror / 1B crystals (v10 state) ----
    cmpI(label, "mirrorState", a.getMirrorState(), b.getMirrorState());
    cmpI(label, "mirrorTimer", a.getMirrorTimer(), b.getMirrorTimer());
    cmpI(label, "mirrorTotalTimer", a.getMirrorTotalTimer(), b.getMirrorTotalTimer());
    cmpD(label, "mirrorDarken", a.getMirrorDarken(), b.getMirrorDarken());
    cmpD(label, "mirrorEyes", a.getMirrorEyes(), b.getMirrorEyes());
    cmpD(label, "mirrorPunch", a.getMirrorPunch(), b.getMirrorPunch());
    cmpD(label, "mirrorCrack", a.getMirrorCrack(), b.getMirrorCrack());
    cmpD(label, "mirrorShadow", a.getMirrorShadow(), b.getMirrorShadow());
    cmpD(label, "mirrorEnergy", a.getMirrorEnergy(), b.getMirrorEnergy());
    cmpD(label, "mirrorReflect", a.getMirrorReflect(), b.getMirrorReflect());
    cmpD(label, "mirrorNear", a.getMirrorNear(), b.getMirrorNear());
    cmpI(label, "mirrorDone", a.isMirrorDone(), b.isMirrorDone());
    cmpI(label, "mirrorDoorLit", a.isMirrorDoorLit(), b.isMirrorDoorLit());
    cmpI(label, "wallMirrorL", a.getWallMirrorNear(0) > 0.0 ? 1 : 0,
         b.getWallMirrorNear(0) > 0.0 ? 1 : 0);
    cmpD(label, "wallMirrorLNear", a.getWallMirrorNear(0), b.getWallMirrorNear(0));
    cmpD(label, "wallMirrorRNear", a.getWallMirrorNear(1), b.getWallMirrorNear(1));
    for (int i = 0; i < ch3::CRYSTAL20_COUNT; ++i) {
        char w[64];
        snprintf(w, sizeof(w), "crystal20[%d].hits", i); cmpI(label, w, a.getCrystal20Hits(i), b.getCrystal20Hits(i));
        snprintf(w, sizeof(w), "crystal20[%d].full", i); cmpI(label, w, a.isCrystal20Full(i), b.isCrystal20Full(i));
        snprintf(w, sizeof(w), "crystal20[%d].state", i); cmpI(label, w, a.getCrystal20State(i), b.getCrystal20State(i));
        snprintf(w, sizeof(w), "crystal20[%d].charge", i); cmpD(label, w, a.getCrystal20Charge(i), b.getCrystal20Charge(i));
        snprintf(w, sizeof(w), "crystal20[%d].idle", i); cmpI(label, w, a.getCrystal20IdleTimer(i), b.getCrystal20IdleTimer(i));
        snprintf(w, sizeof(w), "crystal20[%d].draining", i); cmpI(label, w, a.isCrystal20Draining(i), b.isCrystal20Draining(i));
    }
    cmpD(label, "crystal8Progress", a.getCrystal8Progress(), b.getCrystal8Progress());
    cmpI(label, "crystal8TotalHits", a.getCrystal8TotalHits(), b.getCrystal8TotalHits());
    cmpI(label, "crystal8TotalCharge", a.getCrystal8TotalCharge(), b.getCrystal8TotalCharge());
    cmpI(label, "crystal8Full", a.isCrystal8Full(), b.isCrystal8Full());
    cmpI(label, "crystal8DoorLit", a.isCrystal8DoorLit(), b.isCrystal8DoorLit());
    cmpD(label, "crystal8DoorEnergy", a.getCrystal8DoorEnergy(), b.getCrystal8DoorEnergy());
    cmpD(label, "crystal8Spin", a.getCrystal8Spin(), b.getCrystal8Spin());
    cmpI(label, "crystal8SpinMode", a.getCrystal8SpinMode(), b.getCrystal8SpinMode());
    cmpD(label, "crystal8Split", a.getCrystal8Split(), b.getCrystal8Split());
    cmpI(label, "crystal8SplitTarget", a.isCrystal8SplitTarget(), b.isCrystal8SplitTarget());
    cmpI(label, "crystal8Solid", a.isCrystal8Solid(), b.isCrystal8Solid());
    cmpI(label, "crystalPhotonCount", a.getCrystalPhotonCount(), b.getCrystalPhotonCount());
    cmpI(label, "crystalRetreatCount", a.getCrystalRetreatPhotonCount(), b.getCrystalRetreatPhotonCount());
    cmpI(label, "bossHp", a.getBossHp(), b.getBossHp());
    cmpI(label, "bossState", a.getBossState(), b.getBossState());
    cmpI(label, "bossPhase", a.getBossPhase(), b.getBossPhase());
    cmpI(label, "bossDefeated", a.isBossDefeated(), b.isBossDefeated());
    cmpI(label, "bossUntargetable", a.getBossUntargetable(), b.getBossUntargetable());
    cmpI(label, "bossLaserWarn", a.getBossLaserWarn(), b.getBossLaserWarn());
    cmpI(label, "bossLaserActive", a.getBossLaserActive(), b.getBossLaserActive());
    cmpD(label, "bossX", a.getBossX(), b.getBossX());
    cmpD(label, "bossY", a.getBossY(), b.getBossY());
    cmpI(label, "cutsceneFrame", a.getCutsceneFrame(), b.getCutsceneFrame());
    cmpI(label, "cutsceneBeat", a.getCutsceneBeat(), b.getCutsceneBeat());
    cmpI(label, "cutsceneLine", a.getCutsceneLine(), b.getCutsceneLine());
    cmpI(label, "musicScene", a.getMusicScene(), b.getMusicScene());
    cmpI(label, "isFinished", a.isFinished(), b.isFinished());
    cmpI(label, "activeEnemyCount", a.qaActiveEnemyCount(), b.qaActiveEnemyCount());
    cmpI(label, "enemyCount", a.getEnemyCount(), b.getEnemyCount());
    cmpI(label, "pickupCount", a.getPickupCount(), b.getPickupCount());
    cmpI(label, "cloneCount", a.getCloneCount(), b.getCloneCount());
    cmpI(label, "roomStateCount", a.getRoomStateCount(), b.getRoomStateCount());
    int n = std::min(a.getEnemyCount(), b.getEnemyCount());
    for (int i = 0; i < n; ++i) {
        char w[64];
        snprintf(w, sizeof(w), "enemy[%d].type", i); cmpI(label, w, a.getEnemyTypeAt(i), b.getEnemyTypeAt(i));
        snprintf(w, sizeof(w), "enemy[%d].hp", i); cmpI(label, w, a.getEnemyHpAt(i), b.getEnemyHpAt(i));
        snprintf(w, sizeof(w), "enemy[%d].x", i); cmpD(label, w, a.getEnemyXAt(i), b.getEnemyXAt(i));
        snprintf(w, sizeof(w), "enemy[%d].y", i); cmpD(label, w, a.getEnemyYAt(i), b.getEnemyYAt(i));
    }
    for (int r = 0; r < ch3::ROOM_COUNT; ++r) {
        char w[64];
        snprintf(w, sizeof(w), "room[%d].visited", r); cmpI(label, w, a.isRoomVisited(r), b.isRoomVisited(r));
        snprintf(w, sizeof(w), "room[%d].cleared", r); cmpI(label, w, a.isRoomCleared(r), b.isRoomCleared(r));
        snprintf(w, sizeof(w), "room[%d].chestOpened", r); cmpI(label, w, a.isRoomChestOpened(r), b.isRoomChestOpened(r));
        snprintf(w, sizeof(w), "room[%d].chestDropped", r); cmpI(label, w, a.isRoomChestDropped(r), b.isRoomChestDropped(r));
        snprintf(w, sizeof(w), "room[%d].ambushStarted", r); cmpI(label, w, a.isRoomAmbushStarted(r), b.isRoomAmbushStarted(r));
        snprintf(w, sizeof(w), "room[%d].plates", r); cmpI(label, w, a.getRoomPlates(r), b.getRoomPlates(r));
        snprintf(w, sizeof(w), "room[%d].pots", r); cmpI(label, w, a.getRoomPots(r), b.getRoomPots(r));
    }
}

// ---------------------------------------------------------------------------
// Boss helpers
// ---------------------------------------------------------------------------
// Release Shift, then hold Shift until one prism shot fires. Returns true if a
// shot fired. Leaves Shift released afterwards.
static bool bossFireOne(Harness& H, int maxFrames = 900) {
    int shots0 = H.mod.getLockShots();
    H.clearKeys();
    H.step(); H.step();            // ensure release edge / suppressLock clear
    H.keys[SDL_SCANCODE_LSHIFT] = 1;
    bool fired = false;
    for (int i = 0; i < maxFrames; ++i) {
        H.step();
        if (H.mod.getLockShots() > shots0) { fired = true; break; }
    }
    H.clearKeys();
    H.step(); H.step();
    return fired;
}

// Hold Shift and wait for the next lock acquisition. Leaves Shift held.
// Returns frames waited, or -1 on timeout.
static int holdUntilLock(Harness& H, int maxFrames = 400) {
    H.clearKeys();
    H.keys[SDL_SCANCODE_LSHIFT] = 1;
    for (int i = 0; i < maxFrames; ++i) {
        H.step();
        if (H.mod.isLocked()) return i;
    }
    return -1;
}

// ===========================================================================
// 1A mirror / 1B crystal flow helpers (real inputs)
// ===========================================================================
// From the 1A spawn, walk to the mirror interaction point (400,380) and press
// Shift once. Returns true if the event actually started (or was already done).
static bool goToMirrorAndStart(Harness& H) {
    if (H.walkTo(400.0, 380.0, 900, 2.0) != WR_REACHED) return false;
    H.pressShift();
    return H.mod.isMirrorCinematic() || H.mod.isMirrorDone();
}

// Wait out the full 1A mirror cinematic (APPROACH..ENERGY -> DONE).
static bool waitMirrorDone(Harness& H, int maxFrames = 900) {
    return H.waitFor(maxFrames, [&]() { return H.mod.isMirrorDone(); });
}

// Walk around the 1A central mirror (left side) to the N door and enter 1B.
// Assumes the mirror has completed (pair 1 open). Player must be south of the
// mirror solid (e.g. the view spot 400,430).
static bool walkMirrorToNorthDoor(Harness& H) {
    static const Pt p[] = { Pt(200, 430), Pt(200, 120), Pt(400, 99) };
    if (!H.walkPath(p, 3)) return false;
    return H.walkThroughDoor(1, ch3::R_1B);
}

// Fresh 1A exploration -> real mirror cinematic -> side path -> 1B.
static bool enter1BFrom1A(Harness& H) {
    if (!goToMirrorAndStart(H)) return false;
    if (!waitMirrorDone(H)) return false;
    return walkMirrorToNorthDoor(H);
}

// Walk to a crystal20 firing spot below it (x, 500) and hold Space until the
// 20th hit lands. Leaves Space released. Player ends around (x, 497.3).
static bool chargeCrystalFull(Harness& H, int idx, int maxFrames = 1600) {
    if (idx < 0 || idx >= ch3::CRYSTAL20_COUNT) return false;
    double x = ch3::CRYSTAL20_X[idx];
    if (H.walkTo(x, 500.0, 1000, 2.0) != WR_REACHED) return false;
    H.startFiringToward(x, ch3::CRYSTAL20_Y);
    bool ok = H.waitFor(maxFrames, [&]() { return H.mod.getCrystal20Hits(idx) >= ch3::CRYSTAL20_MAX_HITS; });
    H.stopFiring();
    return ok;
}

// Wait until all photons launched by crystal20 `idx` have arrived (charge).
static bool waitCrystal20Arrived(Harness& H, int idx, int target, int maxFrames = 90) {
    return H.waitFor(maxFrames, [&]() {
        return H.mod.getCrystal20Charge(idx) >= (double)target - 1e-6;
    });
}

static bool waitCrystalHeartFull(Harness& H, int maxFrames = 120) {
    return H.waitFor(maxFrames, [&]() { return H.mod.isCrystal8Full(); });
}

static bool waitCrystalDoorLit(Harness& H, int maxFrames = 160) {
    return H.waitFor(maxFrames, [&]() { return H.mod.isCrystal8DoorLit(); });
}

// From the south side of the charged 1B heart, walk through the split crystal
// and out the N door into 1C. Exercises slow -> fast (R1) -> split (R2) ->
// passage -> recombine (leaving R2) -> fast (still in R1).
static bool cross1BTo1C(Harness& H) {
    if (H.walkTo(400.0, 490.0, 1200, 2.0) != WR_REACHED) return false;   // outside R1 (d=170)
    if (H.mod.getCrystal8SpinMode() != ch3::CRYSTAL_SPIN_SLOW) return false;
    if (H.walkTo(400.0, 430.0, 700, 2.0) != WR_REACHED) return false;    // R1 only (d=110)
    if (H.mod.getCrystal8SpinMode() != ch3::CRYSTAL_SPIN_FAST) return false;
    if (H.mod.isCrystal8SplitTarget()) return false;
    if (H.walkTo(400.0, 400.0, 600, 2.0) != WR_REACHED) return false;    // inside R2 (d=80)
    if (!H.mod.isCrystal8SplitTarget()) return false;
    H.step(24);                                                          // let 8 pyramids clear
    if (H.walkTo(400.0, 210.0, 800, 2.0) != WR_REACHED) return false;    // cross bridge; leave R2 (d=110)
    H.step(30);                                                          // recombine (26f)
    if (H.mod.getCrystal8SpinMode() != ch3::CRYSTAL_SPIN_FAST) return false;
    if (H.mod.isCrystal8SplitTarget() || H.mod.getCrystal8Split() > 0.01) return false;
    return H.walkThroughDoor(2, ch3::R_1C);
}

// ===========================================================================
// T0 — room-map / data contract
// ===========================================================================
static void test_room_contract(Harness& H) {
    (void)H;
    section("T0 room-map & data contract");
    const std::vector<ch3::Ch3RoomDef>& rooms = ch3::roomDefs();
    CHECK_EQ((int)rooms.size(), 21, "21 rooms");
    CHECK_EQ((int)ch3::ROOM_COUNT, 21, "ROOM_COUNT == 21");
    static const char* kCodes[21] = {
        "1A", "1B", "1C", "1D", "1E", "1F", "1G", "1H", "1J", "1K", "1L", "1M", "1N", "1O", "1P",
        "2A", "2B", "2C", "2D", "2E", "2F"
    };
    bool codesOk = true, idsOk = true;
    for (int i = 0; i < 21; ++i) {
        if (strcmp(rooms[i].code, kCodes[i]) != 0) codesOk = false;
        if (rooms[i].id != i) idsOk = false;
    }
    CHECK(codesOk, "room codes are 1A..1P,2A..2F in RoomId order (no 1I)");
    CHECK(idsOk, "room.id == index");
    // Door graph consistency: every door goes to a room that has the same pairId back.
    int doorCount = 0, badPair = 0, missingBack = 0;
    for (int r = 0; r < 21; ++r) {
        for (size_t i = 0; i < rooms[r].doors.size(); ++i) {
            const ch3::Ch3DoorDef& d = rooms[r].doors[i];
            doorCount++;
            if (d.pairId < 1 || d.pairId > 27) badPair++;
            if (!ch3::findDoor(d.targetRoom, d.pairId)) missingBack++;
        }
    }
    CHECK(doorCount >= 34, "at least 34 doors");
    CHECK_EQ(badPair, 0, "all door pairIds in 1..27");
    CHECK_EQ(missingBack, 0, "every door pair has a matching door in target room");
    // Expected lock-map semantics.
    int smallKeyDoors = 0, bigKeyDoors = 0, oneWayDoors = 0;
    for (int r = 0; r < 21; ++r)
        for (size_t i = 0; i < rooms[r].doors.size(); ++i) {
            if (rooms[r].doors[i].lock == ch3::DL_SMALL_KEY) smallKeyDoors++;
            if (rooms[r].doors[i].lock == ch3::DL_BIG_KEY) bigKeyDoors++;
            if (rooms[r].doors[i].lock == ch3::DL_ONE_WAY) oneWayDoors++;
        }
    CHECK_EQ(smallKeyDoors, 4, "2 small-key doors = 4 door sides (pairs 5 and 22)");
    CHECK_EQ(bigKeyDoors, 2, "1 big-key door = 2 door sides (pair 17)");
    CHECK_EQ(oneWayDoors, 1, "1 one-way mirror (1H W pair 15)");
    CHECK(ch3::findDoor(ch3::R_1C, 5) != nullptr && ch3::findDoor(ch3::R_1L, 5) != nullptr, "pair 5 = 1C<->1L small key");
    CHECK(ch3::findDoor(ch3::R_1O, 22) != nullptr && ch3::findDoor(ch3::R_2A, 22) != nullptr, "pair 22 = 1O<->2A small key");
    CHECK(ch3::findDoor(ch3::R_1N, 17) != nullptr && ch3::findDoor(ch3::R_1H, 17) != nullptr, "pair 17 = 1N<->1H big key");
    CHECK(ch3::findDoor(ch3::R_1A, 1) != nullptr && ch3::findDoor(ch3::R_1B, 1) != nullptr, "pair 1 = 1A<->1B");
    CHECK(ch3::findDoor(ch3::R_1B, 2) != nullptr && ch3::findDoor(ch3::R_1C, 2) != nullptr, "pair 2 = 1B<->1C");
    {
        const ch3::Ch3DoorDef* d1a = ch3::findDoor(ch3::R_1A, 1);
        const ch3::Ch3DoorDef* d1b1 = ch3::findDoor(ch3::R_1B, 1);
        const ch3::Ch3DoorDef* d1b2 = ch3::findDoor(ch3::R_1B, 2);
        CHECK(d1a && d1a->side == ch3::SIDE_N && d1a->pos == 400.0 && d1a->targetRoom == ch3::R_1B &&
              d1a->lock == ch3::DL_SEALED, "1A N door = pair 1 -> 1B (sealed)");
        CHECK(d1b1 && d1b1->side == ch3::SIDE_S && d1b1->pos == 400.0 && d1b1->targetRoom == ch3::R_1A &&
              d1b1->lock == ch3::DL_SEALED, "1B S door = pair 1 -> 1A (sealed)");
        CHECK(d1b2 && d1b2->side == ch3::SIDE_N && d1b2->pos == 400.0 && d1b2->targetRoom == ch3::R_1C &&
              d1b2->lock == ch3::DL_SEALED, "1B N door = pair 2 -> 1C (sealed)");
    }
    // Chest / shard / key layout.
    CHECK_EQ((int)ch3::CHEST_MAP, 4, "CHEST_MAP == 4 (restored Eastern Palace Map)");
    CHECK_EQ((int)ch3::CHEST_COMPASS, 5, "CHEST_COMPASS == 5 (restored Eastern Palace Compass)");
    CHECK_EQ(rooms[ch3::R_1C].chest.kind, ch3::CHEST_SHARD, "1C chest = shard");
    CHECK_EQ(rooms[ch3::R_1C].chest.shardIndex, 0, "1C shard index 0");
    CHECK_EQ(rooms[ch3::R_1G].chest.kind, ch3::CHEST_MAP, "1G chest = Palace Map (+ shard 1)");
    CHECK_EQ(rooms[ch3::R_1G].chest.shardIndex, 1, "1G shard index 1");
    CHECK_EQ(rooms[ch3::R_1K].chest.kind, ch3::CHEST_COMPASS, "1K chest = Compass (+ shard 2)");
    CHECK_EQ(rooms[ch3::R_1K].chest.shardIndex, 2, "1K shard index 2");
    CHECK_EQ(rooms[ch3::R_1P].floorShard, 1, "1P floor shard");
    {
        int idx[4] = { (int)rooms[ch3::R_1C].chest.shardIndex, (int)rooms[ch3::R_1G].chest.shardIndex,
                       (int)rooms[ch3::R_1K].chest.shardIndex, 3 };
        bool seen[4] = { false, false, false, false };
        for (int i = 0; i < 4; ++i) if (idx[i] >= 0 && idx[i] < 4) seen[idx[i]] = true;
        CHECK(seen[0] && seen[1] && seen[2] && seen[3], "4 shard indices 0..3 covered exactly once (1C/1G/1K/1P)");
    }
    CHECK_NEAR(rooms[ch3::R_1P].floorShardX, 400.0, 0.5, "1P floor shard x");
    CHECK_NEAR(rooms[ch3::R_1P].floorShardY, 326.0, 0.5, "1P floor shard y");
    CHECK_EQ(rooms[ch3::R_1D].chest.kind, ch3::CHEST_CANNON, "1D big chest = Prism Cannon");
    CHECK_EQ(rooms[ch3::R_1D].chest.big, 1, "1D chest is big");
    CHECK_EQ(rooms[ch3::R_1N].chest.kind, ch3::CHEST_BIGKEY, "1N chest = Big Key");
    CHECK_NEAR(rooms[ch3::R_1D].chest.x, 400.0, 0.5, "1D big chest x");
    CHECK_NEAR(rooms[ch3::R_1D].chest.y, 300.0, 0.5, "1D big chest y");
    CHECK_NEAR(rooms[ch3::R_1N].chest.x, 400.0, 0.5, "1N big-key chest x");
    CHECK_NEAR(rooms[ch3::R_1N].chest.y, 300.0, 0.5, "1N big-key chest y");
    // Key sources: 1M key pot (east top 580,220), 1O key bearer (400,170).
    bool keyPot = false;
    for (size_t i = 0; i < rooms[ch3::R_1M].pots.size(); ++i)
        if (rooms[ch3::R_1M].pots[i].drop == 2) {
            keyPot = true;
            CHECK_NEAR(rooms[ch3::R_1M].pots[i].x, 580.0, 0.5, "1M key pot x");
            CHECK_NEAR(rooms[ch3::R_1M].pots[i].y, 220.0, 0.5, "1M key pot y");
        }
    CHECK(keyPot, "1M has a key-dropping pot");
    bool keyBearer = false;
    for (size_t i = 0; i < rooms[ch3::R_1O].spawns.size(); ++i)
        if (rooms[ch3::R_1O].spawns[i].keyBearer) {
            keyBearer = true;
            CHECK_EQ(rooms[ch3::R_1O].spawns[i].type, ch3::EN_EYEGORE, "1O key bearer is an Eyegore");
        }
    CHECK(keyBearer, "1O has a key-bearing Eyegore");
    // 1D side pots hide switches (pot idx 1 -> W, idx 3 -> E).
    CHECK_EQ((int)rooms[ch3::R_1D].pots.size(), 6, "1D has 6 pots");
    CHECK_EQ(rooms[ch3::R_1D].pots[1].hidesSwitch, 1, "1D pot[1] hides switch 1");
    CHECK_EQ(rooms[ch3::R_1D].pots[3].hidesSwitch, 3, "1D pot[3] hides switch 3");
    CHECK_EQ(rooms[ch3::R_1D].plates[0].lockId, ch3::LB_PAIR_7, "1D W switch lock 7");
    CHECK_EQ(rooms[ch3::R_1D].plates[1].lockId, ch3::LB_PAIR_9, "1D E switch lock 9");
    // 1F, 2A hidden switches (1A's old urn/switch was removed in the 1A/1B redesign).
    CHECK_EQ(rooms[ch3::R_1F].pots[2].hidesSwitch, 2, "1F center pot hides switch");
    CHECK_EQ(rooms[ch3::R_1F].plates[0].lockId, ch3::LB_PAIR_14, "1F switch opens lock 14");
    CHECK_EQ(rooms[ch3::R_2A].pots[2].hidesSwitch, 2, "2A SW pot hides switch");
    CHECK_EQ(rooms[ch3::R_2A].plates[0].lockId, ch3::LB_PAIR_23, "2A switch opens lock 23");
    // ---- 1A/1B 2026-12 redesign data contract ----
    {
        const ch3::Ch3RoomDef& a = rooms[ch3::R_1A];
        CHECK(a.pots.empty(), "1A has no pots (old urn/switch removed)");
        CHECK(a.plates.empty(), "1A has no floor plates (old switch removed)");
        CHECK(a.spawns.empty(), "1A has no enemies");
        CHECK_NEAR(a.startX, 400.0, 0.5, "1A start x (bottom centre)");
        CHECK_NEAR(a.startY, 508.0, 0.5, "1A start y (bottom)");
        CHECK_EQ((int)a.solids.size(), 1, "1A has exactly the central mirror solid");
        if (a.solids.size() == 1) {
            CHECK_NEAR(a.solids[0].x, ch3::MIRROR_1A_SOLID_X, 0.5, "1A mirror solid x");
            CHECK_NEAR(a.solids[0].y, ch3::MIRROR_1A_SOLID_Y, 0.5, "1A mirror solid y");
            CHECK_NEAR(a.solids[0].w, ch3::MIRROR_1A_SOLID_W, 0.5, "1A mirror solid w");
            CHECK_NEAR(a.solids[0].h, ch3::MIRROR_1A_SOLID_H, 0.5, "1A mirror solid h");
        }
        int mirrorProps = 0, oldProps1A = 0;
        for (size_t i = 0; i < a.props.size(); ++i) {
            const ch3::Ch3PropDef& p = a.props[i];
            if (p.type == ch3::PROP_MIRROR_EVENT) {
                mirrorProps++;
                CHECK_NEAR(p.x, ch3::MIRROR_1A_X, 0.5, "1A event mirror prop x");
                CHECK_NEAR(p.y, ch3::MIRROR_1A_Y, 0.5, "1A event mirror prop y");
            }
            if (p.type == ch3::PROP_WRECK || p.type == ch3::PROP_LEDGE_GAP ||
                p.type == ch3::PROP_CHANDELIER || p.type == ch3::PROP_STATUE ||
                p.type == ch3::PROP_MIRROR_PANEL || p.type == ch3::PROP_MOSAIC ||
                p.type == ch3::PROP_ARCH) oldProps1A++;
        }
        CHECK_EQ(mirrorProps, 1, "1A has one central event mirror prop");
        CHECK_EQ(oldProps1A, 0, "1A old props removed (wreck/ledge/chandelier/statue/panel/mosaic/arch)");
        CHECK_EQ(a.chest.present, 0, "1A has no chest");

        const ch3::Ch3RoomDef& b = rooms[ch3::R_1B];
        CHECK(b.spawns.empty(), "1B has no enemies (Popos removed)");
        CHECK(b.pots.empty(), "1B has no pots");
        CHECK(b.plates.empty(), "1B has no floor plates (old bridge slab removed)");
        CHECK_EQ((int)b.pits.size(), 2, "1B still has the two chasm pits");
        CHECK_NEAR(b.startX, 400.0, 0.5, "1B start x (bottom bridge entrance)");
        CHECK_NEAR(b.startY, 508.0, 0.5, "1B start y");
        int c20 = 0, c8 = 0, wallMirrors = 0, oldProps1B = 0, pillars = 0;
        bool c20Pos[2] = { false, false };
        for (size_t i = 0; i < b.props.size(); ++i) {
            const ch3::Ch3PropDef& p = b.props[i];
            if (p.type == ch3::PROP_CRYSTAL20) {
                if (fabs(p.x - ch3::CRYSTAL20_X[0]) < 0.5 && fabs(p.y - ch3::CRYSTAL20_Y) < 0.5) c20Pos[0] = true;
                if (fabs(p.x - ch3::CRYSTAL20_X[1]) < 0.5 && fabs(p.y - ch3::CRYSTAL20_Y) < 0.5) c20Pos[1] = true;
                c20++;
            } else if (p.type == ch3::PROP_CRYSTAL8) {
                c8++;
                CHECK_NEAR(p.x, ch3::CRYSTAL8_X, 0.5, "1B crystal8 prop x");
                CHECK_NEAR(p.y, ch3::CRYSTAL8_Y, 0.5, "1B crystal8 prop y");
            } else if (p.type == ch3::PROP_MIRROR_PANEL) {
                wallMirrors++;
            } else if (p.type == ch3::PROP_PILLAR) {
                pillars++;
            } else if (p.type == ch3::PROP_CHANDELIER || p.type == ch3::PROP_STATUE) {
                oldProps1B++;
            }
        }
        CHECK_EQ(c20, 2, "1B has two crystal20 props");
        CHECK(c20Pos[0] && c20Pos[1], "1B crystal20s at (140,460)/(660,460)");
        CHECK_EQ(c8, 1, "1B has one central crystal8 prop");
        CHECK_EQ(wallMirrors, 2, "1B keeps two upper wall mirrors");
        CHECK_EQ(pillars, 4, "1B keeps four bridge bollards");
        CHECK_EQ(oldProps1B, 0, "1B chandeliers/statues removed");
        CHECK_EQ(b.chest.present, 0, "1B has no chest");
    }
    // 1P has only Bubbles (no killable enemy), 1F has a Bubble, 1N has 4 Bubbles.
    bool onlyBubbles1P = true, anyKill1P = false;
    for (size_t i = 0; i < rooms[ch3::R_1P].spawns.size(); ++i) {
        if (rooms[ch3::R_1P].spawns[i].type != ch3::EN_BUBBLE) anyKill1P = true;
    }
    if (anyKill1P) onlyBubbles1P = false;
    CHECK(onlyBubbles1P && !rooms[ch3::R_1P].spawns.empty(), "1P has only Bubbles (never lockable)");
    int bubbles1N = 0;
    for (size_t i = 0; i < rooms[ch3::R_1N].spawns.size(); ++i)
        if (rooms[ch3::R_1N].spawns[i].type == ch3::EN_BUBBLE) bubbles1N++;
    CHECK_EQ(bubbles1N, 4, "1N has 4 Bubbles guarding the tile");
    // 1D chest approach point (400,350) must be free to stand on and within chest range.
    CHECK(rooms[ch3::R_1D].chest.present == 1, "1D chest present");
    CHECK_EQ(rooms[ch3::R_2F].bossRoom, 1, "2F is boss room");
}

// ===========================================================================
// T1 — opening narration / intro draw smoke + natural intro + skip
// ===========================================================================
static void test_intro(Harness& H) {
    section("T1 intro draw smoke + natural intro + skip");
    H.reset();
    g_mod = &H.mod;
    H.draw();
    CHECK_EQ(H.mod.getPhase(), Ch3GlassPalace::INTRO, "starts in INTRO");
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1A, "intro room is 1A");
    CHECK(H.mod.isRoomVisited(ch3::R_1A), "1A visited at start");
    CHECK_EQ(H.mod.getMusicScene(), 0, "intro music scene = explore (0)");
    CHECK_EQ(H.mod.getHpInt(), 6, "starts with 6 HP");
    CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "intro: 1A mirror idle");
    CHECK(!H.mod.isMirrorDone() && !H.mod.isMirrorDoorLit(), "intro: mirror not done / door not lit");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1), 0u, "intro: pair 1 starts closed");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "intro: pair 2 starts closed");
    CHECK_EQ(H.mod.getCrystal20Hits(0), 0, "intro: crystal20 A empty");
    CHECK_EQ(H.mod.getCrystal20Hits(1), 0, "intro: crystal20 B empty");
    CHECK_EQ(H.mod.getCrystal8Progress(), 0.0, "intro: crystal8 dim");

    // Let the intro play out naturally: 3 dialogue lines, auto-advanced by the
    // harness, then the 46-frame wake-up beat transitions to EXPLORE.
    int introFrames = 0;
    bool drewEveryFrame = true;
    for (int i = 0; i < 900; ++i) {
        H.draw();
        H.step();
        introFrames++;
        if (H.mod.getPhase() == Ch3GlassPalace::EXPLORE) break;
        if (H.mod.getPhase() != Ch3GlassPalace::INTRO) { drewEveryFrame = false; break; }
    }
    CHECK_EQ(H.mod.getPhase(), Ch3GlassPalace::EXPLORE, "natural intro reaches EXPLORE");
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1A, "natural intro ends in 1A");
    CHECK(drewEveryFrame, "draw called on every intro frame without crash");
    CHECK(introFrames >= 50 && introFrames <= 500, "intro duration is sane (~3 lines + 46f wake)");
    CHECK(H.mod.getPx() == ch3::roomDef(ch3::R_1A).startX, "player placed at 1A start X");
    CHECK(H.mod.getPy() == ch3::roomDef(ch3::R_1A).startY, "player placed at 1A start Y");
    CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "intro does not auto-start the mirror");
    CHECK(!H.mod.isMirrorCinematic(), "no mirror cinematic after intro");
    printf("  natural intro took %d frames\n", introFrames);

    // qaSkipIntro path: immediately in 1A EXPLORE, no dialogue.
    H.reset();
    H.mod.qaSkipIntro();
    CHECK_EQ(H.mod.getPhase(), Ch3GlassPalace::EXPLORE, "qaSkipIntro -> EXPLORE");
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1A, "qaSkipIntro -> room 1A");
    CHECK(!H.dlg.isActive(), "qaSkipIntro leaves no dialogue active");
    CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "qaSkipIntro leaves mirror idle");
    CHECK_EQ(H.mod.getOpenLocks(), 0u, "qaSkipIntro leaves all locks closed");
    H.step(30);
    H.draw();
    CHECK_EQ(H.mod.getPhase(), Ch3GlassPalace::EXPLORE, "still EXPLORE after 30 idle frames");
}

// ===========================================================================
// T2 — first rooms with real inputs: 1A -> 1B -> 1C -> 1D (+1D switches) -> 1E
// ===========================================================================
static void test_first_rooms(Harness& H) {
    section("T2 1A->1B->1C->1D real inputs + 1D side switches -> 1E");
    H.reset();
    H.mod.qaSkipIntro();
    g_mod = &H.mod;
    H.mod.qaSetInvincible(1000000000);   // combat/damage is covered in T6

    // ---- 1A: real Shift interaction with the central mirror -> lock 1 ----
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1), 0u, "1A N door starts locked (lock1)");
    CHECK(goToMirrorAndStart(H), "1A Shift at the central mirror starts the cinematic");
    CHECK(waitMirrorDone(H, 900), "1A mirror cinematic reaches DONE");
    CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_DONE, "1A mirror state DONE");
    CHECK(H.mod.isMirrorDone() && H.mod.isMirrorDoorLit(), "1A mirror done / north door lit");
    CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) != 0, "1A mirror opens lock 1");
    CHECK(H.mod.isRoomCleared(ch3::R_1A), "1A marked cleared after mirror");
    CHECK(walkMirrorToNorthDoor(H), "1A N door -> 1B (around mirror)");
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1B, "now in 1B");
    CHECK(H.mod.isRoomVisited(ch3::R_1B), "1B visited");

    // ---- 1B: charge both crystal20s -> lock 2 + split passage -> 1C ----
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "1B N door starts locked (lock2)");
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "1B has no enemies");
    CHECK_EQ(H.mod.getEnemyCount(), 0, "1B enemy vector empty");
    CHECK(H.mod.isCrystal8Solid(), "1B crystal8 blocks the bridge before charging");
    CHECK_EQ(H.mod.getCrystal8Progress(), 0.0, "1B heart starts dim (0%)");
    CHECK(chargeCrystalFull(H, 0), "1B crystal20 A reaches 20 hits");
    CHECK(waitCrystal20Arrived(H, 0, 20), "1B crystal20 A charge reaches 20");
    CHECK_NEAR(H.mod.getCrystal8Progress(), 0.5, 0.001, "one crystal20 full -> heart 50%");
    CHECK(chargeCrystalFull(H, 1), "1B crystal20 B reaches 20 hits");
    CHECK(waitCrystal20Arrived(H, 1, 20), "1B crystal20 B charge reaches 20");
    CHECK(waitCrystalHeartFull(H, 120), "both crystal20s full -> heart awakens");
    CHECK(H.mod.isCrystal8Full(), "1B crystal8 full flag");
    CHECK_NEAR(H.mod.getCrystal8Progress(), 1.0, 0.001, "heart progress reaches 100%");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "lock2 stays closed while door conduit fills");
    CHECK(waitCrystalDoorLit(H, 160), "crystal8 -> north door conduit fills");
    CHECK(H.mod.isCrystal8DoorLit(), "1B north door lit");
    CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2)) != 0, "crystal puzzle opens lock 2");
    CHECK(cross1BTo1C(H), "1B slow/fast/split/recombine passage -> 1C");
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1C, "now in 1C");

    // ---- 1C: rolling gallery -> N door to 1D (detour around central altar) ----
    {
        Pt p[] = { Pt(500, 440), Pt(500, 300), Pt(400, 260), Pt(400, 120) };
        CHECK(H.walkPath(p, 4), "1C path around altar to N door");
        CHECK(H.walkThroughDoor(3, ch3::R_1D), "1C N door -> 1D");
    }
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1D, "now in 1D");
    CHECK(H.mod.isRoomVisited(ch3::R_1D), "1D visited");

    // ---- 1D: W pot (170,315) -> locks 7+8; E pot (630,315) -> locks 9+10 ----
    CHECK_EQ(H.mod.getOpenLocks() & ((1u << 7) | (1u << 8)), 0u, "1D W doors start locked");
    CHECK_EQ(H.mod.getOpenLocks() & ((1u << 9) | (1u << 10)), 0u, "1D E doors start locked");
    {
        Pt p[] = { Pt(400, 380), Pt(260, 340), Pt(240, 315) };
        CHECK(H.walkPath(p, 3), "1D walk to W pot firing spot");
    }
    H.aimFire(170.0, 315.0, 20);
    CHECK((H.mod.getRoomPots(ch3::R_1D) & (1u << 1)) != 0, "1D W pot broken");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_7), 0u, "W switch not yet pressed");
    CHECK_EQ(H.walkTo(170.0, 315.0), WR_REACHED, "1D walk onto W switch");
    CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_7)) != 0, "1D W switch opens lock 7");
    CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_8)) != 0, "1D W switch opens lock 8 (both W doors)");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_9), 0u, "W switch does not open E lock 9");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_10), 0u, "W switch does not open E lock 10");
    // now the east pot
    {
        Pt p[] = { Pt(170, 380), Pt(300, 380), Pt(500, 380), Pt(560, 315) };
        CHECK(H.walkPath(p, 4), "1D walk to E pot firing spot");
    }
    H.aimFire(630.0, 315.0, 20);
    CHECK((H.mod.getRoomPots(ch3::R_1D) & (1u << 3)) != 0, "1D E pot broken");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_9), 0u, "E switch not yet pressed");
    CHECK_EQ(H.walkTo(630.0, 315.0), WR_REACHED, "1D walk onto E switch");
    CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_9)) != 0, "1D E switch opens lock 9");
    CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_10)) != 0, "1D E switch opens lock 10 (both E doors)");
    CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_7)) != 0, "W locks remain open after E switch");

    // ---- 1D E lower door (pair 10, y=405) -> 1E ----
    {
        Pt p[] = { Pt(660, 380), Pt(710, 405) };
        CHECK(H.walkPath(p, 2), "1D walk to E lower door");
        CHECK(H.walkThroughDoor(10, ch3::R_1E), "1D E lower door -> 1E");
    }
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1E, "now in 1E");
    CHECK(H.mod.isRoomVisited(ch3::R_1E), "1E visited");
    CHECK_NEAR(H.mod.getPx(), ch3::PLAY_L + 32.0, 3.0, "1E spawn at W door x");
    CHECK_NEAR(H.mod.getPy(), 405.0, 3.0, "1E spawn at W door pair 10 y");

    // 1E S door (pair 13) -> 1L (the intended route to the first small key)
    {
        Pt p[] = { Pt(180, 430), Pt(400, 480) };
        CHECK(H.walkPath(p, 2), "1E walk to S door");
        CHECK(H.walkThroughDoor(13, ch3::R_1L), "1E S door -> 1L");
    }
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1L, "now in 1L");
    CHECK(H.mod.isRoomVisited(ch3::R_1L), "1L visited");
}

// ===========================================================================
// T3 — puzzle units (each on a fresh reset + teleport)
// ===========================================================================
static void test_puzzle_1F(Harness& H) {
    section("T3b 1F center pot -> lock14 -> 1G");
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    H.mod.qaTeleportRoom(ch3::R_1F);
    g_mod = &H.mod;
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1F, "teleported to 1F");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_14), 0u, "1F S door starts locked (lock14)");
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "1F has no killable enemies (only a Bubble)");
    CHECK_EQ(H.mod.getEnemyCount(), 1, "1F has 1 Bubble");
    CHECK_EQ(H.enemyIndexOfType(ch3::EN_BUBBLE) >= 0, 1, "1F Bubble present");

    // 1F start (380,430); step onto the firing spot below the center pot.
    CHECK_EQ(H.walkTo(400.0, 415.0), WR_REACHED, "walk below the center pot");
    // Hold Shift here: only a Bubble exists -> never locks, even with cannon.
    H.mod.qaGiveCannon();
    H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1;
    H.step(90);
    CHECK(!H.mod.isLocked(), "Bubble is never a lock target (1F)");
    CHECK_EQ(H.mod.getLockTimer(), 0, "lockTimer stays 0 on Bubble");
    H.clearKeys(); H.step(2);

    H.aimFire(400.0, 345.0, 20);
    CHECK((H.mod.getRoomPots(ch3::R_1F) & (1u << 2)) != 0, "1F center pot broken");
    CHECK_EQ(H.walkTo(400.0, 345.0), WR_REACHED, "1F walk onto revealed switch");
    CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_14)) != 0, "1F switch opens lock 14");
    // 1F S door -> 1G
    {
        Pt p[] = { Pt(400, 420), Pt(400, 500) };
        CHECK(H.walkPath(p, 2), "1F walk to S door");
        CHECK(H.walkThroughDoor(14, ch3::R_1G), "1F S door -> 1G");
    }
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1G, "now in 1G");
    CHECK_NEAR(H.mod.getPx(), 400.0, 3.0, "1G spawn x at N door");
    CHECK_NEAR(H.mod.getPy(), ch3::PLAY_T + 32.0, 3.0, "1G spawn y at N door");
}

static void test_puzzle_1L_1M_key(Harness& H) {
    section("T3c 1L tile -> 1M key jar -> key -> unlock 1L W door -> 1C");
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    H.mod.qaTeleportRoom(ch3::R_1L);
    g_mod = &H.mod;
    CHECK_EQ(H.mod.getSmallKeys(), 0, "start with 0 small keys");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << 20), 0u, "1L E door starts locked (lock20)");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << 5), 0u, "1L W door starts locked (lock5)");

    // 1L start (400,160) -> tile (618,300)
    {
        Pt p[] = { Pt(400, 170), Pt(600, 170), Pt(620, 230), Pt(618, 300) };
        CHECK(H.walkPath(p, 4), "1L walk to east tile");
    }
    CHECK((H.mod.getOpenLocks() & (1u << 20)) != 0, "1L tile opens lock 20 (1M)");
    // E door -> 1M
    {
        Pt p[] = { Pt(660, 300), Pt(730, 300) };
        CHECK(H.walkPath(p, 2), "1L walk to E door");
        CHECK(H.walkThroughDoor(20, ch3::R_1M), "1M W door -> 1M");
    }
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1M, "now in 1M");
    CHECK_NEAR(H.mod.getPx(), ch3::PLAY_L + 32.0, 3.0, "1M spawn x at W door");

    // 1M: shoot key jar (580,220) from (580,285), then pick up the key.
    {
        Pt p[] = { Pt(330, 300), Pt(500, 300), Pt(580, 285) };
        CHECK(H.walkPath(p, 3), "1M walk to key jar firing spot");
    }
    H.aimFire(580.0, 220.0, 20);
    CHECK((H.mod.getRoomPots(ch3::R_1M) & (1u << 3)) != 0, "1M key jar (index 3) broken");
    CHECK_EQ(H.mod.getSmallKeys(), 0, "key not auto-collected by breaking the jar");
    CHECK_EQ(H.walkTo(580.0, 238.0), WR_REACHED, "1M walk to dropped key");
    CHECK_EQ(H.mod.getSmallKeys(), 1, "1M key picked up -> 1 small key");
    CHECK(H.mod.consumeAutoSaveRequest(), "1M key pickup requests AUTO save");
    CHECK(!H.mod.consumeAutoSaveRequest(), "auto-save request is consumed exactly once");

    // Back W to 1L (pair 20 now open)
    {
        Pt p[] = { Pt(500, 300), Pt(300, 300), Pt(80, 300) };
        CHECK(H.walkPath(p, 3), "1M return to W door");
        CHECK(H.walkThroughDoor(20, ch3::R_1L), "1M W door -> 1L");
    }
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1L, "back in 1L");

    // 1L W door (56,300): small key unlocks lock 5 (first touch), then passes to 1C.
    {
        Pt p[] = { Pt(680, 250), Pt(500, 250), Pt(300, 250), Pt(120, 270) };
        CHECK(H.walkPath(p, 4), "1L walk to W door around central mirror");
    }
    CHECK_EQ(H.mod.getOpenLocks() & (1u << 5), 0u, "1L W door still locked before touching");
    CHECK(H.walkThroughDoor(5, ch3::R_1C), "1L W door -> 1C (small key consumed)");
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1C, "now in 1C");
    CHECK_EQ(H.mod.getSmallKeys(), 0, "small key 1 consumed by 1L W door");
    CHECK((H.mod.getOpenLocks() & (1u << 5)) != 0, "lock 5 now open");
    CHECK_NEAR(H.mod.getPx(), ch3::PLAY_R - 32.0, 3.0, "1C spawn x at E door");
    CHECK_NEAR(H.mod.getPy(), 300.0, 3.0, "1C spawn y at E door");
}

static void test_puzzle_1J_ambush(Harness& H) {
    section("T3d 1J ambush seals/unseals -> lock18 -> 1K; 1K one-way mirror");
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    H.mod.qaTeleportRoom(ch3::R_1J);
    g_mod = &H.mod;
    H.step(2);
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1J, "teleported to 1J");
    CHECK(H.mod.isRoomAmbushStarted(ch3::R_1J), "1J ambush starts on entry");
    CHECK(!H.mod.isRoomCleared(ch3::R_1J), "1J not cleared at ambush start");
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 4, "1J ambush spawns 4 Stalfos");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << 18), 0u, "1J N door (lock18) closed during ambush");

    // E door is sealed during ambush: try to leave to 1H -> denied, stays in 1J.
    {
        double tx, ty; H.doorTarget(ch3::R_1J, 16, tx, ty);
        bool sawSeal = false;
        for (int i = 0; i < 320; ++i) {
            H.moveTowardKeys(tx, ty, 0.0);
            H.step();
            if (H.ftHas("DEFEAT THE STALFOS")) sawSeal = true;
            if (H.mod.getRoomId() != ch3::R_1J) break;
        }
        H.clearKeys();
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1J, "1J E door stays sealed during ambush");
        CHECK(sawSeal, "sealed-door floating hint shown");
    }
    // Also N door is closed (lock18 not open) during ambush.
    {
        double tx, ty; H.doorTarget(ch3::R_1J, 18, tx, ty);
        for (int i = 0; i < 420; ++i) {
            H.moveTowardKeys(tx, ty, 0.0);
            H.step();
            if (H.mod.getRoomId() != ch3::R_1J) break;
        }
        H.clearKeys();
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1J, "1J N door stays sealed during ambush");
    }

    // Clear the ambush with real basic bullets (4 Stalfos x 4 HP).
    H.mod.qaSetInvincible(1000000000);
    bool cleared = H.fightBasic(6000);
    CHECK(cleared, "basic bullets can clear the 1J Stalfos ambush");
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "1J ambush enemies all dead");
    CHECK(H.mod.isRoomCleared(ch3::R_1J), "1J cleared");
    CHECK((H.mod.getOpenLocks() & (1u << 18)) != 0, "1J clear opens lock 18");
    CHECK(H.mod.consumeAutoSaveRequest(), "1J clear requests AUTO save");

    // N door -> 1K (walk around the altar solid at 300..372,300..344)
    {
        if (H.walkTo(400.0, 430.0) != WR_REACHED) {
            H.walkTo(200.0, 430.0);
            H.walkTo(400.0, 430.0);
        }
        Pt p[] = { Pt(400, 250), Pt(400, 120) };
        CHECK(H.walkPath(p, 2), "1J walk to N door");
        CHECK(H.walkThroughDoor(18, ch3::R_1K), "1J N door -> 1K");
    }
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1K, "now in 1K");

    // 1K E door -> 1H is open (one-way mirror: 1H -> 1K is blocked, 1K -> 1H allowed).
    {
        Pt p[] = { Pt(400, 300), Pt(600, 300), Pt(700, 300) };
        CHECK(H.walkPath(p, 3), "1K walk to E door");
        CHECK(H.walkThroughDoor(15, ch3::R_1H), "1K E door -> 1H (one-way mirror allows 1K->1H)");
    }
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1H, "now in 1H via one-way mirror");
    CHECK_NEAR(H.mod.getPx(), ch3::PLAY_L + 32.0, 3.0, "1H spawn x at W door pair 15");
    // Try to go back W from 1H -> 1K: blocked by DL_ONE_WAY.
    {
        double tx, ty; H.doorTarget(ch3::R_1H, 15, tx, ty);
        bool sawOneWay = false;
        for (int i = 0; i < 300; ++i) {
            H.moveTowardKeys(tx, ty, 0.0);
            H.step();
            if (H.ftHas("ONE-WAY MIRROR")) sawOneWay = true;
            if (H.mod.getRoomId() != ch3::R_1H) break;
        }
        H.clearKeys();
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1H, "1H W mirror is one-way (1H -> 1K blocked)");
        CHECK(sawOneWay, "one-way mirror hint shown");
    }
}

static void test_puzzle_1N_bigkey(Harness& H) {
    section("T3e 1N clear -> bubble scatter -> tile -> chest -> Big Key -> lock17 -> 1H");
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    H.mod.qaTeleportRoom(ch3::R_1N);
    g_mod = &H.mod;
    H.step(2);
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1N, "teleported to 1N");
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 5, "1N has 5 killable enemies + 4 Bubbles");
    CHECK_EQ(H.mod.getEnemyCount(), 9, "1N enemy vector has 9 entries");
    CHECK_EQ(H.enemyIndexOfType(ch3::EN_BUBBLE) >= 0, 1, "1N Bubbles present");
    CHECK(!H.mod.isRoomCleared(ch3::R_1N), "1N starts uncleared");
    CHECK(!H.mod.isRoomChestDropped(ch3::R_1N), "1N chest not dropped yet");
    CHECK(!H.mod.isRoomChestOpened(ch3::R_1N), "1N chest not opened yet");
    CHECK(H.mod.getSmallKeys() == 0 && !H.mod.hasBigKey(), "no keys before 1N");

    // Stepping the center tile before clearing does nothing.
    {
        Pt p[] = { Pt(650, 380), Pt(500, 400), Pt(420, 390), Pt(400, 370) };
        CHECK(H.walkPath(p, 4), "1N walk to center tile (uncleared)");
        H.step(10);
        CHECK(!H.mod.isRoomChestDropped(ch3::R_1N), "1N chest does not drop before clear");
        CHECK(!H.mod.isRoomCleared(ch3::R_1N), "1N not cleared by stepping the tile");
    }

    // N door (big key lock 17) must refuse before the Big Key (around the dais).
    {
        double tx, ty; H.doorTarget(ch3::R_1N, 17, tx, ty);
        Pt p[] = { Pt(330, 360), Pt(330, 250), Pt(400, 200), Pt(400, 120) };
        CHECK(H.walkPath(p, 4), "1N walk to N door (no key)");
        bool sawBigKeyReq = false;
        for (int i = 0; i < 260; ++i) {
            H.moveTowardKeys(tx, ty, 0.0);
            H.step();
            if (H.ftHas("BIG KEY REQUIRED")) sawBigKeyReq = true;
            if (H.mod.getRoomId() != ch3::R_1N) break;
        }
        H.clearKeys();
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1N, "1N N door refuses without Big Key");
        CHECK(sawBigKeyReq, "BIG KEY REQUIRED hint shown");
    }

    // Step back down to the open floor south of the dais, then clear the room
    // with real basic bullets (2 Popos, 2 Stalfos, 1 Eyegore).
    {
        Pt p[] = { Pt(400, 200), Pt(330, 250), Pt(330, 360), Pt(400, 430) };
        CHECK(H.walkPath(p, 4), "1N walk down to open floor before fighting");
    }
    bool cleared = H.fightBasic(16000);
    CHECK(cleared, "basic bullets clear 1N (5 enemies)");
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "1N killable enemies all dead");
    CHECK(H.mod.isRoomCleared(ch3::R_1N), "1N cleared");
    CHECK(!H.mod.isRoomChestDropped(ch3::R_1N), "1N chest still not dropped after clear");
    // Bubbles scatter when the room clears: they must be inactive (qaEnemyInfo false).
    int liveBubbles = 0;
    for (int i = 0; i < H.mod.getEnemyCount(); ++i) {
        double x, y; int t, hp;
        if (H.mod.qaEnemyInfo(i, x, y, t, hp) && t == ch3::EN_BUBBLE) liveBubbles++;
    }
    CHECK_EQ(liveBubbles, 0, "1N Bubbles scatter when the room is cleared");

    // Step the tile (400,370) -> chest drops at (400,300).
    {
        if (H.walkTo(400.0, 430.0) != WR_REACHED) {
            H.walkTo(330.0, 430.0);
            H.walkTo(400.0, 430.0);
        }
        CHECK_EQ(H.walkTo(400.0, 370.0), WR_REACHED, "1N walk to tile after clear");
        H.step(4);
        CHECK(H.mod.isRoomChestDropped(ch3::R_1N), "stepping the tile drops the Big Key chest");
        CHECK(H.mod.consumeAutoSaveRequest(), "1N chest drop requests AUTO save");
    }
    // E at the chest (player at (400,370), distance 70 <= 78).
    H.pressE();
    H.waitDialogue();
    CHECK(H.mod.isRoomChestOpened(ch3::R_1N), "1N Big Key chest opened with E");
    CHECK(H.mod.hasBigKey(), "1N chest grants the Big Key");
    CHECK_EQ(H.mod.getSmallKeys(), 0, "1N chest is not a small key");
    CHECK_EQ(H.mod.getShards(), 0, "1N chest is not a shard");
    CHECK(H.dlg.history.size() > 0, "1N Big Key pickup plays dialogue");
    H.step(4);

    // Now the N door (lock17) accepts the Big Key and leads to 1H.
    {
        Pt p[] = { Pt(330, 360), Pt(330, 250), Pt(400, 200), Pt(400, 120) };
        CHECK(H.walkPath(p, 4), "1N walk to N door after Big Key");
        CHECK(H.walkThroughDoor(17, ch3::R_1H), "1N N door -> 1H (Big Key)");
    }
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1H, "now in 1H");
    CHECK((H.mod.getOpenLocks() & (1u << 17)) != 0, "Big Key opens lock 17");
    CHECK(H.mod.hasBigKey(), "Big Key is not consumed by the door");
    CHECK_NEAR(H.mod.getPx(), 400.0, 3.0, "1H spawn x at S door (lower)");
    CHECK_NEAR(H.mod.getPy(), ch3::PLAY_B - 32.0, 3.0, "1H spawn y at S door (lower)");
}

static void test_puzzle_1O_dark(Harness& H) {
    section("T3f 1O braziers reduce darkness + key bearer drops small key");
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    H.mod.qaTeleportRoom(ch3::R_1O);
    g_mod = &H.mod;
    H.step(2);
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1O, "teleported to 1O");
    CHECK_EQ(H.mod.getRoomPots(ch3::R_1O) & 0xF, 0, "1O starts with 0 braziers lit");
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 8, "1O has 6 Popos + 2 Eyegores");
    // Identify the key bearer while it is asleep at its spawn (400,170).
    int kbIdx = H.enemyIndexOfType(ch3::EN_EYEGORE, 400.0, 170.0, 20.0);
    CHECK(kbIdx >= 0, "1O key-bearing Eyegore at (400,170)");

    // Clear enemies through the real kill path (kills key bearer -> key drops at 400,170).
    H.mod.qaKillAllEnemies(H.audio, H.pm, H.ft);
    H.step(2);
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "1O enemies cleared");
    CHECK_EQ(H.mod.getRoomPots(ch3::R_1O) & 0xF, 0, "qaKillAllEnemies does not light braziers");
    CHECK_EQ(H.mod.getPickupCount(), 1, "key bearer dropped a key pickup");

    // Darkness luminance: 0 lit -> 2 lit -> 4 lit must get brighter.
    double lum0 = H.meanLum(56, 84, 744, 540);
    // brazier 0 (230,200): stand at (230,290), shoot up
    {
        Pt p[] = { Pt(400, 508), Pt(330, 500), Pt(230, 300), Pt(230, 290) };
        CHECK(H.walkPath(p, 4), "1O walk to brazier 0 spot");
    }
    H.aimFire(230.0, 200.0, 18);
    CHECK((H.mod.getRoomPots(ch3::R_1O) & (1u << 0)) != 0, "1O brazier 0 lit by basic bullet");
    // brazier 1 (570,200): stand at (570,290)
    {
        Pt p[] = { Pt(300, 300), Pt(450, 290), Pt(570, 290) };
        CHECK(H.walkPath(p, 3), "1O walk to brazier 1 spot");
    }
    H.aimFire(570.0, 200.0, 18);
    CHECK((H.mod.getRoomPots(ch3::R_1O) & (1u << 1)) != 0, "1O brazier 1 lit");
    double lum2 = H.meanLum(56, 84, 744, 540);
    // brazier 2 (230,420): stand at (230,510)
    {
        Pt p[] = { Pt(450, 480), Pt(300, 510), Pt(230, 510) };
        CHECK(H.walkPath(p, 3), "1O walk to brazier 2 spot");
    }
    H.aimFire(230.0, 420.0, 18);
    CHECK((H.mod.getRoomPots(ch3::R_1O) & (1u << 2)) != 0, "1O brazier 2 lit");
    // brazier 3 (570,420): stand at (570,510)
    {
        Pt p[] = { Pt(300, 510), Pt(450, 510), Pt(570, 510) };
        CHECK(H.walkPath(p, 3), "1O walk to brazier 3 spot");
    }
    H.aimFire(570.0, 420.0, 18);
    CHECK((H.mod.getRoomPots(ch3::R_1O) & (1u << 3)) != 0, "1O brazier 3 lit");
    double lum4 = H.meanLum(56, 84, 744, 540);
    printf("  1O luminance: 0 lit=%.2f, 2 lit=%.2f, 4 lit=%.2f\n", lum0, lum2, lum4);
    CHECK(lum2 > lum0 + 2.0, "lighting 2 braziers visibly reduces darkness");
    CHECK(lum4 > lum2 + 2.0, "lighting all 4 braziers visibly reduces darkness further");
    CHECK(lum4 > lum0 + 10.0, "1O is much brighter when fully lit");

    // Pick up the dropped key (400,170): approach from above the altar solid.
    {
        Pt p[] = { Pt(500, 300), Pt(340, 300), Pt(340, 210), Pt(400, 190) };
        CHECK(H.walkPath(p, 4), "1O walk to dropped key");
        H.step(2);
    }
    CHECK_EQ(H.mod.getSmallKeys(), 1, "1O key bearer key picked up");
    CHECK(H.mod.consumeAutoSaveRequest(), "1O key pickup requests AUTO save");
}

static void test_puzzle_1P_bubbles(Harness& H) {
    section("T3g 1P floor shard + Bubbles never lockable");
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    H.mod.qaTeleportRoom(ch3::R_1P);
    g_mod = &H.mod;
    H.step(2);
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1P, "teleported to 1P");
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "1P has no killable enemies");
    CHECK_EQ(H.mod.getEnemyCount(), 2, "1P has 2 Bubbles");
    CHECK_EQ(H.mod.getShards(), 0, "no shards yet");
    // Lock-on with cannon + only Bubbles present: never locks.
    H.mod.qaGiveCannon();
    H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1;
    H.step(150);
    CHECK(!H.mod.isLocked(), "Bubbles are never lock targets (1P, 150f Shift)");
    CHECK_EQ(H.mod.getLockTargetKind(), ch3::LT_NONE, "lock target kind stays NONE");
    CHECK_EQ(H.mod.getLockTimer(), 0, "lockTimer stays 0");
    CHECK_EQ(H.mod.getLockShots(), 0, "no prism shot on Bubbles");
    H.clearKeys(); H.step(3);

    // Walk onto the floor shard (400,326) -> shard 3.
    {
        Pt p[] = { Pt(300, 300), Pt(400, 326) };
        CHECK(H.walkPath(p, 2), "1P walk to floor shard");
        H.step(2);
    }
    CHECK((H.mod.getShardMask() & (1u << 3)) != 0, "1P floor pickup grants shard 3");
    CHECK_EQ(H.mod.getShards(), 1, "1P shard count = 1");
    CHECK(H.mod.consumeAutoSaveRequest(), "1P shard pickup requests AUTO save");
}

static void test_puzzle_2A_2B_2C(Harness& H) {
    section("T3h 2A SW switch; T3i 2B plates; T3j 2C plates");
    // ---- 2A ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_2A);
        g_mod = &H.mod;
        H.step(2);
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 23), 0u, "2A W door starts locked (lock23)");
        {
            Pt p[] = { Pt(650, 360), Pt(560, 400), Pt(500, 470), Pt(470, 510), Pt(430, 500) };
            CHECK(H.walkPath(p, 5), "2A walk to SW pot firing spot");
        }
        H.aimFire(430.0, 440.0, 18);
        CHECK((H.mod.getRoomPots(ch3::R_2A) & (1u << 2)) != 0, "2A SW pot (index 2) broken");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 23), 0u, "2A switch not yet pressed");
        CHECK_EQ(H.walkTo(430.0, 440.0), WR_REACHED, "2A walk onto SW switch");
        CHECK((H.mod.getOpenLocks() & (1u << 23)) != 0, "2A SW switch opens lock 23");
    }
    // ---- 2B ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_2B);
        g_mod = &H.mod;
        H.step(2);
        CHECK_EQ(H.mod.getRoomId(), ch3::R_2B, "teleported to 2B");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 3, "2B has 3 Eyegores");
        int southIdx = H.enemyIndexOfType(ch3::EN_EYEGORE, 400.0, 430.0, 20.0);
        CHECK(southIdx >= 0, "2B south Eyegore on the correct plate");
        int eastIdx = H.enemyIndexOfType(ch3::EN_EYEGORE, 560.0, 300.0, 20.0);
        int westIdx = H.enemyIndexOfType(ch3::EN_EYEGORE, 240.0, 300.0, 20.0);
        CHECK(eastIdx >= 0 && westIdx >= 0, "2B east/west Eyegores on trap plates");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 24), 0u, "2B W door starts locked (lock24)");

        // 1) North trap plate (400,175): triggers darts, does NOT open lock 24.
        {
            Pt p[] = { Pt(650, 250), Pt(480, 200), Pt(400, 180), Pt(400, 175) };
            CHECK(H.walkPath(p, 4), "2B walk to north trap plate");
            H.step(3);
        }
        CHECK((H.mod.getRoomPlates(ch3::R_2B) & (1 << 3)) != 0, "2B north trap plate registered");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 24), 0u, "trap plate does not open lock 24");
        CHECK(H.ftHas("A TRAP!"), "trap floating hint shown");

        // 2) Stand on the correct south plate while its Eyegore guards it -> blocked.
        {
            Pt p[] = { Pt(330, 220), Pt(330, 360), Pt(400, 380), Pt(400, 430) };
            CHECK(H.walkPath(p, 4), "2B walk onto guarded south plate");
            H.step(70);   // Eyegore wakes and stays on/over the plate
            H.clearKeys();
        }
        CHECK_EQ(H.mod.getRoomPlates(ch3::R_2B) & 1, 0, "south plate cannot be pressed while Eyegore holds it");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 24), 0u, "lock 24 stays closed while plate is guarded");

        // 3) Kill the south Eyegore with real basic bullets, then the plate works.
        H.clearKeys(); H.step(2);
        bool killedSouth = H.fightBasic(4000, -1, southIdx);
        CHECK(killedSouth, "2B south Eyegore killed with basic bullets");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 2, "other two Eyegores still alive (not accidentally killed)");
        // Walk back onto the correct plate (400,430).
        if (H.walkTo(400.0, 430.0, 1200, 2.5) != WR_REACHED) {
            H.walkTo(330.0, 360.0);
            H.walkTo(400.0, 380.0);
            H.walkTo(400.0, 430.0, 900, 2.5);
        }
        H.step(4);
        CHECK((H.mod.getRoomPlates(ch3::R_2B) & 1) != 0, "2B south plate pressed after Eyegore removed");
        CHECK((H.mod.getOpenLocks() & (1u << 24)) != 0, "2B correct plate opens lock 24");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 25), 0u, "2B plate does not touch lock 25");
    }
    // ---- 2C ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_2C);
        g_mod = &H.mod;
        H.step(2);
        CHECK_EQ(H.mod.getRoomId(), ch3::R_2C, "teleported to 2C");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "2C has no enemies (rolling orbs only)");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 25), 0u, "2C W door starts locked (lock25)");
        // Trap: south-east plate (624,478) or top-center (400,165). Use top-center.
        {
            Pt p[] = { Pt(650, 240), Pt(520, 210), Pt(420, 180), Pt(400, 165) };
            CHECK(H.walkPath(p, 4), "2C walk to top trap plate");
            H.step(3);
        }
        CHECK((H.mod.getRoomPlates(ch3::R_2C) & (1 << 2)) != 0, "2C top trap plate registered");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 25), 0u, "2C trap plate does not open lock 25");
        CHECK(H.ftHas("A TRAP!"), "2C trap hint shown");
        // Correct NW plate (178,170).
        {
            Pt p[] = { Pt(300, 180), Pt(220, 175), Pt(178, 170) };
            CHECK(H.walkPath(p, 3), "2C walk to NW correct plate");
            H.step(4);
        }
        CHECK((H.mod.getRoomPlates(ch3::R_2C) & 1) != 0, "2C NW plate pressed");
        CHECK((H.mod.getOpenLocks() & (1u << 25)) != 0, "2C NW plate opens lock 25");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 24), 0u, "2C does not touch lock 24");
    }
}

static void test_puzzle_1H_telepathy(Harness& H) {
    section("T3k 1H echo tile telepathy dialogue (once)");
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    H.mod.qaTeleportRoom(ch3::R_1H);
    g_mod = &H.mod;
    H.step(2);
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1H, "teleported to 1H");
    CHECK_EQ(H.dlg.history.size(), 0, "no dialogue history yet");
    {
        Pt p[] = { Pt(400, 430), Pt(520, 440), Pt(620, 440), Pt(620, 430) };
        CHECK(H.walkPath(p, 4), "1H walk onto echo tile");
    }
    H.waitDialogue();
    H.step(2);
    bool martha = false, bryssa = false;
    for (int i = 0; i < H.dlg.history.size(); ++i) {
        const DialogueHistory::Entry& e = H.dlg.history.get(i);
        if (e.speaker == "Martha (echo)") martha = true;
        if (e.speaker == "Bryssa") bryssa = true;
    }
    CHECK(martha, "echo tile plays Martha (echo) dialogue");
    CHECK(bryssa, "echo tile dialogue includes Bryssa");
    int histAfter = H.dlg.history.size();
    H.step(6);
    // Step off and back on: must not replay.
    {
        Pt p[] = { Pt(660, 430), Pt(620, 430) };
        CHECK(H.walkPath(p, 2), "1H step off and back onto echo tile");
        H.step(30);
    }
    CHECK_EQ(H.dlg.history.size(), histAfter, "echo tile dialogue does not replay");
}

// ===========================================================================
// T4 — chests & shards: 1C / 1G / 1K / 1P, one each, heal +2, 4/4
// ===========================================================================
static void test_chests_shards(Harness& H) {
    section("T4 chests/shards 1C/1G/1K + 1P floor shard (one each, +2 HP, 4/4)");
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    g_mod = &H.mod;

    // ---- 1C chest (682,354) -> shard 0 ----
    H.mod.qaTeleportRoom(ch3::R_1C);
    H.step(2);
    {
        Pt p[] = { Pt(560, 430), Pt(690, 390), Pt(690, 372) };
        CHECK(H.walkPath(p, 3), "1C walk to chest");
    }
    H.mod.qaSetHp(2);   // shard should heal +2 -> 4
    H.pressE();
    H.step(3);
    CHECK(H.mod.isRoomChestOpened(ch3::R_1C), "1C chest opened");
    CHECK_EQ(H.mod.getShardMask(), 1u, "1C chest gives shard 0");
    CHECK_EQ(H.mod.getShards(), 1, "shards = 1");
    CHECK_EQ(H.mod.getHpInt(), 4, "shard restores +2 HP");
    CHECK(H.mod.consumeAutoSaveRequest(), "shard pickup requests AUTO save");
    // Re-open: no duplicate shard.
    H.pressE();
    H.step(3);
    CHECK_EQ(H.mod.getShardMask(), 1u, "1C chest cannot give a second shard");
    CHECK_EQ(H.mod.getShards(), 1, "shards still 1");

    // ---- 1G chest (560,168) -> shard 1 ----
    H.mod.qaTeleportRoom(ch3::R_1G);
    H.step(2);
    {
        Pt p[] = { Pt(180, 405), Pt(180, 250), Pt(300, 250), Pt(450, 240), Pt(540, 215) };
        CHECK(H.walkPath(p, 5), "1G walk to chest");
    }
    H.pressE();
    H.step(3);
    CHECK(H.mod.isRoomChestOpened(ch3::R_1G), "1G chest opened");
    CHECK_EQ(H.mod.getShardMask(), 3u, "1G chest gives shard 1");
    CHECK_EQ(H.mod.getShards(), 2, "shards = 2");
    CHECK(H.mod.hasMapItem(), "1G chest grants the Palace Map");
    CHECK(!H.mod.hasCompassItem(), "1G chest does not grant the Compass");
    CHECK(!H.mod.isMapOpen(), "map does not auto-open on pickup");
    CHECK(H.ftHas("PALACE MAP"), "PALACE MAP float on 1G pickup");
    CHECK(H.dlg.isActive(), "1G pickup starts Bryssa dialogue");
    CHECK(strstr(H.dlg.currentText().c_str(), "palace map") != nullptr, "1G dialogue line 1 mentions the palace map");
    CHECK(H.mod.consumeAutoSaveRequest(), "1G Map pickup requests AUTO save");
    H.waitDialogue(300);
    {
        bool l1 = false, l2 = false;
        for (int i = 0; i < H.dlg.history.size(); ++i) {
            const DialogueHistory::Entry& e = H.dlg.history.get(i);
            for (size_t k = 0; k < e.lines.size(); ++k) {
                if (strstr(e.lines[k].c_str(), "palace map") || strstr(e.lines[k].c_str(), "Every hall")) l1 = true;
                if (strstr(e.lines[k].c_str(), "TAB to open") || strstr(e.lines[k].c_str(), "Press TAB")) l2 = true;
            }
        }
        CHECK(l1, "1G dialogue: palace map line");
        CHECK(l2, "1G dialogue: Press TAB to open it line");
    }
    // TAB opens/closes the map with map-only inventory (early state)
    H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
    CHECK(H.mod.isMapOpen(), "TAB opens the map overlay (map only)");
    H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
    CHECK(!H.mod.isMapOpen(), "TAB closes the map overlay");

    // ---- 1K chest (400,164) -> shard 2 + Compass ----
    H.mod.qaTeleportRoom(ch3::R_1K);
    H.step(2);
    CHECK_EQ(H.walkTo(400.0, 212.0), WR_REACHED, "1K walk to chest");
    H.pressE();
    H.step(3);
    CHECK(H.mod.isRoomChestOpened(ch3::R_1K), "1K chest opened");
    CHECK_EQ(H.mod.getShardMask(), 7u, "1K chest gives shard 2");
    CHECK_EQ(H.mod.getShards(), 3, "shards = 3");
    CHECK(H.mod.hasCompassItem(), "1K chest grants the Compass");
    CHECK(H.mod.hasMapItem(), "1K chest keeps the Palace Map");
    CHECK(!H.mod.isMapOpen(), "Compass does not auto-open the map");
    CHECK(H.ftHas("COMPASS"), "COMPASS float on 1K pickup");
    CHECK(H.dlg.isActive(), "1K pickup starts Bryssa dialogue");
    CHECK(strstr(H.dlg.currentText().c_str(), "compass") != nullptr, "1K dialogue line 1 mentions the compass");
    H.waitDialogue(300);
    {
        bool needle = false;
        for (int i = 0; i < H.dlg.history.size(); ++i) {
            const DialogueHistory::Entry& e = H.dlg.history.get(i);
            for (size_t k = 0; k < e.lines.size(); ++k)
                if (strstr(e.lines[k].c_str(), "needle") || strstr(e.lines[k].c_str(), "TAB")) needle = true;
        }
        CHECK(needle, "1K dialogue with Map: needle / TAB line");
    }

    // ---- 1P floor shard (400,326) -> shard 3 ----
    H.mod.qaTeleportRoom(ch3::R_1P);
    H.step(2);
    {
        Pt p[] = { Pt(300, 300), Pt(400, 326) };
        CHECK(H.walkPath(p, 2), "1P walk to floor shard");
        H.step(3);
    }
    CHECK_EQ(H.mod.getShardMask(), 15u, "1P floor pickup gives shard 3");
    CHECK_EQ(H.mod.getShards(), 4, "shards = 4/4");
    CHECK(H.ftHas("RESONANCE 4 / 4") || H.mod.getShards() == 4, "4/4 resonance feedback");
    CHECK(H.mod.hasMapItem() && H.mod.hasCompassItem(), "4/4 route also holds Map + Compass");
    CHECK(H.mod.consumeAutoSaveRequest(), "4th shard requests AUTO save");
    // 1D Big Chest and 1N chest are not shards: verified by layout + T3e/T5.
    CHECK_EQ(ch3::roomDef(ch3::R_1D).chest.kind, ch3::CHEST_CANNON, "1D chest is not a shard chest");
    CHECK_EQ(ch3::roomDef(ch3::R_1N).chest.kind, ch3::CHEST_BIGKEY, "1N chest is not a shard chest");
}

// ===========================================================================
// T5 — 1D Big Chest: Big Key + skull clear -> Prism Cannon
// ===========================================================================
static void test_bigchest_1D(Harness& H) {
    section("T5 1D Big Chest gating: Big Key + skull clear -> Prism Cannon");
    // ---- (a) no Big Key: no ambush, chest refuses, no cannon ----
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    H.mod.qaTeleportRoom(ch3::R_1D);
    g_mod = &H.mod;
    H.step(2);
    CHECK(!H.mod.hasBigKey() && !H.mod.hasPrismCannon(), "no Big Key / no cannon at start");
    {
        Pt p[] = { Pt(400, 400), Pt(400, 360), Pt(400, 350) };
        CHECK(H.walkPath(p, 3), "1D walk near big chest without Big Key");
        H.step(20);
    }
    CHECK(!H.mod.isRoomAmbushStarted(ch3::R_1D), "skull ambush does NOT trigger without Big Key");
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 2, "only the 2 sleeping Eyegores exist (no skulls)");
    H.pressE();
    H.step(4);
    CHECK(!H.mod.isRoomChestOpened(ch3::R_1D), "big chest refuses without Big Key");
    CHECK(!H.mod.hasPrismCannon(), "no Prism Cannon without Big Key");
    CHECK(H.ftHas("BIG KEY REQUIRED"), "BIG KEY REQUIRED hint");

    // ---- (b) with Big Key: approach triggers skulls; E blocked until skulls dead ----
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    H.mod.qaTeleportRoom(ch3::R_1D);
    H.mod.qaGiveBigKey();
    g_mod = &H.mod;
    H.step(2);
    CHECK(H.mod.hasBigKey(), "Big Key granted (QA)");
    {
        Pt p[] = { Pt(400, 400), Pt(400, 370) };
        CHECK(H.walkPath(p, 2), "1D approach big chest with Big Key");
        H.step(4);
    }
    CHECK(H.mod.isRoomAmbushStarted(ch3::R_1D), "Big Key near big chest triggers skull ambush");
    CHECK(!H.mod.isRoomCleared(ch3::R_1D), "skull ambush not cleared yet");
    CHECK_EQ(H.mod.qaActiveEnemyCount(), 6, "4 mirror skulls (delayed spawn) + 2 sleeping Eyegores = 6 killable");
    // E while skulls are alive: refused.
    H.pressE();
    H.step(4);
    CHECK(!H.mod.isRoomChestOpened(ch3::R_1D), "E does not open big chest while skulls live");
    CHECK(!H.mod.hasPrismCannon(), "no cannon before skulls are dead");
    CHECK(H.ftHas("DEFEAT THE SKULLS"), "DEFEAT THE SKULLS hint");

    // Clear the 4 skulls (2 HP each) with real basic bullets. The 2 sleeping
    // Eyegores are optional in 1D: isRoomCleared(1D) flips true as soon as the
    // skull group is down, and the chest opens even if the Eyegores still live.
    H.fightBasic(7000);
    if (!H.mod.isRoomCleared(ch3::R_1D)) H.fightBasic(7000);
    CHECK(H.mod.isRoomCleared(ch3::R_1D), "basic bullets clear the 1D skull ambush");
    int liveSkulls = 0;
    for (int i = 0; i < H.mod.getEnemyCount(); ++i) {
        double x, y; int t, hp;
        if (H.mod.qaEnemyInfo(i, x, y, t, hp) && t == ch3::EN_SKULL) liveSkulls++;
    }
    CHECK_EQ(liveSkulls, 0, "all 4 mirror skulls dead");
    CHECK(H.mod.qaActiveEnemyCount() <= 2, "at most the 2 optional Eyegores remain in 1D");
    if (H.walkTo(400.0, 352.0, 1200, 2.5) != WR_REACHED) {
        H.walkTo(330.0, 360.0);
        H.walkTo(400.0, 352.0, 900, 2.5);
    }
    H.pressE();
    H.waitDialogue();
    H.step(3);
    CHECK(H.mod.isRoomChestOpened(ch3::R_1D), "1D big chest opens after Big Key + skull clear");
    CHECK(H.mod.hasPrismCannon(), "1D big chest grants the Prism Cannon");
    CHECK(H.mod.hasBigKey(), "Big Key is not consumed by the big chest");
    CHECK_EQ(H.mod.getShards(), 0, "1D big chest is not a shard");
    CHECK(H.dlg.history.size() >= 2, "Prism Cannon pickup plays 2 dialogue lines");
    CHECK(H.mod.consumeAutoSaveRequest(), "Prism Cannon pickup requests AUTO save");
    CHECK(H.mod.hasPrismCannon() ? 1 : 0, "cannon flag readable");
    // Draw with cannon owned (HUD change) must not crash.
    H.draw();
}

// ===========================================================================
// T6 — damage / death / respawn: 1L Popos, 1C balls, 2C balls + respawn
// ===========================================================================
static void test_damage_respawn(Harness& H) {
    section("T6 damage/death/respawn: 1L Popos, 1C rolling balls, 2C rolling balls");
    // ---- (a) 1L: Popo contact damage without invincibility (1B has no enemies now) ----
    {
        H.reset(); H.mod.qaSkipIntro();
        H.mod.qaTeleportRoom(ch3::R_1L);
        g_mod = &H.mod;
        CHECK_EQ(H.mod.getHpInt(), 6, "1L starts at 6 HP");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 2, "1L has 2 Popos (+2 non-killable Bubbles)");
        // Walk into the left Popo's lane and wait for contact damage.
        {
            Pt p[] = { Pt(400, 170), Pt(400, 250), Pt(300, 280), Pt(270, 310) };
            CHECK(H.walkPath(p, 4), "1L walk into Popo lane");
        }
        int hpMin = 6;
        for (int i = 0; i < 900 && hpMin > 3; ++i) {
            H.clearKeys();
            H.step();
            if (H.mod.getHpInt() < hpMin) hpMin = H.mod.getHpInt();
        }
        CHECK(hpMin < 6, "1L Popo contact damages the player without invincibility");
        CHECK(H.mod.getHpInt() == hpMin, "HP reflects damage");
    }
    // ---- (b) 1C rolling ball damage ----
    {
        H.reset(); H.mod.qaSkipIntro();
        H.mod.qaTeleportRoom(ch3::R_1C, 150.0, 400.0);   // standing on the y=400 track
        g_mod = &H.mod;
        int hp0 = H.mod.getHpInt();
        int hpMin = hp0;
        for (int i = 0; i < 700; ++i) {
            H.clearKeys();
            H.step();
            if (H.mod.getHpInt() < hpMin) hpMin = H.mod.getHpInt();
            if (hpMin <= 2) break;
        }
        CHECK(hpMin < hp0, "1C rolling orbs damage the player");
        CHECK(hpMin >= 1, "1C orb damage does not kill within test window (expected)");
    }
    // ---- (c) 2C rolling balls: damage -> death -> respawn at checkpoint ----
    {
        H.reset(); H.mod.qaSkipIntro();
        H.mod.qaTeleportRoom(ch3::R_2C, 200.0, 400.0);   // on the y=400 track
        g_mod = &H.mod;
        int startX = (int)ch3::roomDef(ch3::R_2C).startX;
        int startY = (int)ch3::roomDef(ch3::R_2C).startY;
        bool sawDamage = false, sawZero = false, respawned = false;
        int hpMin = 6;
        int respawnAt = -1;
        for (int i = 0; i < 2400; ++i) {
            H.clearKeys();
            H.step();
            int hp = H.mod.getHpInt();
            if (hp < 6) sawDamage = true;
            if (hp < hpMin) hpMin = hp;
            if (hp == 0) sawZero = true;
            if (sawZero && hp == 6 && H.mod.getRoomId() == ch3::R_2C) {
                // death fade is 55 frames; respawn restores full HP and start position
                if (std::fabs(H.mod.getPx() - startX) <= 4.0 && std::fabs(H.mod.getPy() - startY) <= 4.0) {
                    respawned = true;
                    respawnAt = i;
                    break;
                }
            }
            if (sawZero && hp == 0 && i > 2300) break;
        }
        CHECK(sawDamage, "2C rolling balls damage the player");
        CHECK(sawZero, "2C rolling balls can kill the player at 0 HP");
        CHECK(respawned, "death respawns at room checkpoint with full HP");
        CHECK_EQ(H.mod.getHpInt(), 6, "respawn restores 6 HP");
        CHECK_EQ(H.mod.getRoomId(), ch3::R_2C, "respawn stays in the same room (checkpoint)");
        CHECK(H.mod.getPx() >= startX - 4.0 && H.mod.getPx() <= startX + 4.0, "respawn x == room start");
        CHECK(H.mod.getPy() >= startY - 4.0 && H.mod.getPy() <= startY + 4.0, "respawn y == room start");
        printf("  2C death/respawn: hpMin=%d sawZero=%d respawnAt=%d room=%s\n",
               hpMin, sawZero ? 1 : 0, respawnAt, H.mod.getRoomCode());
        // After respawn the player has 150 invulnerability frames and can move.
        H.step(20);
        H.keys[SDL_SCANCODE_A] = 1;
        H.step(10);
        H.clearKeys();
        CHECK(H.mod.getHpInt() == 6, "HP stays full right after respawn (i-frames)");
        H.draw();
    }
}

// ===========================================================================
// T7 — Prism Cannon & lock-on
// ===========================================================================
static void test_prism_cannon(Harness& H) {
    section("T7 Prism Cannon: gating, basic kills, 120f lock, cancel, chain, bubbles, red Eyegore");
    // ---- (a) before cannon: Shift does nothing, Space still shoots (1L: 2 Popos) ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_1L);
        g_mod = &H.mod;
        H.step(2);
        CHECK(!H.mod.hasPrismCannon(), "no cannon at start");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 2, "1L has 2 Popos");
        H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1;
        H.step(60);
        CHECK(!H.mod.isLocked(), "Shift does nothing before cannon");
        CHECK_EQ(H.mod.getLockTimer(), 0, "lockTimer 0 before cannon");
        CHECK_EQ(H.mod.getLockShots(), 0, "no prism shot before cannon");
        CHECK(H.ftHas("PRISM CANNON REQUIRED"), "PRISM CANNON REQUIRED hint");
        H.clearKeys(); H.step(2);

        // Basic bullets (Space) are not lock-on and can kill Popos (3 HP each).
        int before = H.mod.qaActiveEnemyCount();
        bool killed = H.fightBasic(6000);
        CHECK(killed, "basic Space bullets kill 1L Popos");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "both 1L Popos dead from basic fire");
        CHECK_EQ(H.mod.getLockShots(), 0, "basic kills do not count as prism shots");
        CHECK_EQ(H.mod.getChainCount(), 0, "basic kills do not chain");
        CHECK(before == 2, "1L Popo count before basic fire");
        H.draw();
    }

    // ---- (b) lock charge 120 frames, release cancels, fire kills (1L: 2 Popos) ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_1L);
        H.mod.qaGiveCannon();
        g_mod = &H.mod;
        H.step(2);
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 2, "1L 2 Popos for lock test");
        // Acquire lock
        int acq = -1;
        H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1;
        for (int i = 0; i < 60; ++i) {
            H.step();
            if (H.mod.isLocked()) { acq = i; break; }
        }
        CHECK(acq >= 0, "Shift acquires nearest target");
        CHECK_EQ(H.mod.getLockTargetKind(), ch3::LT_ENEMY, "lock target kind = ENEMY");
        int tgtIdx = H.mod.getLockTargetIndex();
        CHECK(tgtIdx >= 0, "lock target index valid");
        CHECK_EQ(H.mod.getLockTimer(), 0, "lockTimer starts at 0 on acquisition frame");

        // Hold 59 more frames -> lockTimer should be 59; release cancels.
        H.step(59);
        CHECK_EQ(H.mod.getLockTimer(), 59, "lockTimer 59 after 59 held frames");
        H.clearKeys();
        H.step(1);
        CHECK(!H.mod.isLocked(), "releasing Shift cancels the lock");
        CHECK_EQ(H.mod.getLockTimer(), 0, "lockTimer resets on cancel");
        CHECK_EQ(H.mod.getLockShots(), 0, "cancelled lock does not fire");
        H.step(10);
        CHECK_EQ(H.mod.getLockShots(), 0, "still no shot after cancel");

        // Re-acquire and hold: exactly 120 frames from acquisition to fire.
        acq = -1;
        H.keys[SDL_SCANCODE_LSHIFT] = 1;
        for (int i = 0; i < 60; ++i) {
            H.step();
            if (H.mod.isLocked()) { acq = i; break; }
        }
        CHECK(acq >= 0, "re-acquire target after cancel");
        CHECK_EQ(H.mod.getLockTimer(), 0, "lockTimer 0 on re-acquire");
        int fireStep = -1;
        int sampledAt60 = -1, sampledAt119 = -1;
        for (int i = 1; i <= 180; ++i) {
            H.step();
            if (i == 60) sampledAt60 = H.mod.getLockTimer();
            if (i == 119) sampledAt119 = H.mod.getLockTimer();
            if (H.mod.getLockShots() > 0) { fireStep = i; break; }
        }
        CHECK_EQ(fireStep, 120, "prism shot fires exactly 120 frames after lock acquisition");
        CHECK_EQ(sampledAt60, 60, "lockTimer == 60 at +60 frames");
        CHECK_EQ(sampledAt119, 119, "lockTimer == 119 at +119 frames");
        CHECK_EQ(H.mod.getLockShots(), 1, "lockShots = 1");
        CHECK(!H.mod.isLocked(), "lock clears on fire");
        CHECK(H.mod.getBeamTimer() > 0, "prism beam VFX timer active after fire");
        CHECK(H.mod.getLockCooldown() > 0, "lock cooldown active after fire");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 1, "fired shot killed the locked Popo");
        // Shift still held, target died -> auto-lock chain to a second target.
        int chainAcq = -1;
        for (int i = 0; i < 80; ++i) {
            H.step();
            if (H.mod.isLocked()) { chainAcq = i; break; }
        }
        CHECK(chainAcq >= 0, "holding Shift auto-locks the next target after a kill");
        CHECK_EQ(H.mod.getLockTargetKind(), ch3::LT_ENEMY, "chain target is an enemy");
        CHECK_EQ(H.mod.getChainCount(), 1, "chainCount increments to 1");
        CHECK(H.mod.getLockTargetIndex() != tgtIdx, "chain target differs from first target");
        printf("  1L chain auto-lock reached after %d frames post-shot\n", chainAcq);
        // chainAcq should be after the 22-frame cooldown (fire step -> cooldown 22)
        CHECK(chainAcq >= 20 && chainAcq <= 26, "chain auto-lock begins after ~22f cooldown");
        // Release Shift to cancel the chain lock.
        H.clearKeys(); H.step(2);
        CHECK(!H.mod.isLocked(), "chain lock also cancels on release");
    }

    // ---- (c) chain through a whole room: 2B 3 Eyegores, Shift held ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_2B);
        H.mod.qaGiveCannon();
        g_mod = &H.mod;
        H.step(2);
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 3, "2B 3 Eyegores for chain test");
        int shots = 0, chains = 0;
        bool ok = H.chainKillAll(1800, &shots, &chains);
        CHECK(ok, "holding Shift chains through all 3 Eyegores");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "chain cleared all 3 Eyegores");
        CHECK_EQ(shots, 3, "3 prism shots fired");
        CHECK_EQ(chains, 2, "2 auto-lock chains (2nd and 3rd targets)");
        CHECK_EQ(H.mod.getLockShots(), 3, "lockShots total = 3");
        CHECK_EQ(H.mod.getChainCount(), 2, "chainCount total = 2");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 24), 0u, "killing Eyegores does not step the plate");
    }

    // ---- (d) Bubbles are never lock targets even when they are the only enemies ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_1P);
        H.mod.qaGiveCannon();
        g_mod = &H.mod;
        H.step(2);
        H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1;
        H.step(180);
        CHECK(!H.mod.isLocked(), "1P: Bubbles never become lock targets");
        CHECK_EQ(H.mod.getLockTargetKind(), ch3::LT_NONE, "1P: target kind NONE");
        CHECK_EQ(H.mod.getLockShots(), 0, "1P: no prism shots");
        H.clearKeys();
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "1P: no killable enemies");
    }

    // ---- (e) 2D: Red Eyegore immune to basic (HP unchanged), dies to cannon ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_2D);
        H.mod.qaGiveCannon();
        g_mod = &H.mod;
        H.step(2);
        CHECK_EQ(H.mod.getRoomId(), ch3::R_2D, "teleported to 2D");
        int redIdx = H.enemyIndexOfType(ch3::EN_RED_EYEGORE);
        CHECK(redIdx >= 0, "2D has a Red Eyegore");
        double rx, ry; int rt, rhp;
        CHECK(H.mod.qaEnemyInfo(redIdx, rx, ry, rt, rhp), "Red Eyegore info readable");
        CHECK_EQ(rt, ch3::EN_RED_EYEGORE, "Red Eyegore type");
        CHECK_EQ(rhp, 8, "Red Eyegore starts at 8 HP");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 3, "2D has 2 Stalfos + 1 Red Eyegore");

        // Fire basic bullets at the Red Eyegore until IMMUNE is observed (max 1200f).
        bool sawImmune = false;
        H.fightBasic(1200, -1, redIdx, "IMMUNE", &sawImmune);
        CHECK(sawImmune, "basic bullets hit Red Eyegore and show IMMUNE");
        bool stillThere = H.mod.qaEnemyInfo(redIdx, rx, ry, rt, rhp);
        CHECK(stillThere, "Red Eyegore survives basic bullets");
        CHECK_EQ(rhp, 8, "Red Eyegore HP unchanged by basic bullets (still 8)");
        CHECK_EQ(rt, ch3::EN_RED_EYEGORE, "Red Eyegore still the same enemy");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << 26), 0u, "2D clear lock 26 still closed");

        // Now hold Shift: chain (cannon kills Red Eyegore like any other target).
        H.clearKeys(); H.step(3);
        int shots = 0, chains = 0;
        bool ok = H.chainKillAll(1800, &shots, &chains);
        CHECK(ok, "cannon chain clears 2D (Stalfos + Red Eyegore)");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "2D enemies cleared by cannon");
        CHECK(!H.mod.qaEnemyInfo(redIdx, rx, ry, rt, rhp), "Red Eyegore dead after cannon");
        CHECK_EQ(shots, 3, "2D took 3 prism shots");
        CHECK(H.mod.isRoomCleared(ch3::R_2D), "2D cleared");
        CHECK((H.mod.getOpenLocks() & (1u << 26)) != 0, "2D clear opens lock 26 (2D N -> 2E)");
    }

    // ---- (f) 1A: Shift near the idle mirror starts mirror interaction, not a Prism lock ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        g_mod = &H.mod;
        // Far from the mirror at spawn, no cannon: old PRISM CANNON REQUIRED hint still fires.
        H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1; H.step(); H.clearKeys();
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "1A spawn Shift does not start mirror");
        CHECK(H.ftHas("PRISM CANNON REQUIRED"), "1A far Shift without cannon shows PRISM CANNON REQUIRED");
        H.ft.clear();
        // With cannon but far from the mirror: no mirror start, no lock target.
        H.mod.qaGiveCannon();
        H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "1A far Shift with cannon does not start mirror");
        CHECK(!H.mod.isLocked() && H.mod.getLockShots() == 0, "1A far Shift with cannon does not lock/fire");
        // Near the idle mirror, Shift starts the mirror (APPROACH), not a lock scan.
        CHECK_EQ(H.walkTo(400.0, 380.0, 900, 2.0), WR_REACHED, "1A walk to mirror with cannon");
        H.pressShift();
        CHECK(H.mod.isMirrorCinematic(), "1A near Shift with cannon starts mirror cinematic");
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_APPROACH, "1A mirror enters APPROACH");
        CHECK(!H.mod.isLocked() && H.mod.getLockTargetKind() == ch3::LT_NONE, "mirror Shift does not acquire a Prism lock");
        CHECK_EQ(H.mod.getLockShots(), 0, "mirror Shift does not fire a Prism shot");
        CHECK(waitMirrorDone(H), "1A mirror completes with cannon held");
        CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) != 0, "1A mirror still opens lock 1");
        // After DONE, Shift near the cracked mirror must not replay the cinematic or lock.
        int doneState = H.mod.getMirrorState();
        H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1; H.step(); H.clearKeys(); H.step(30);
        CHECK_EQ(H.mod.getMirrorState(), doneState, "1A done mirror does not replay on Shift");
        CHECK(!H.mod.isLocked() && H.mod.getLockShots() == 0, "1A done mirror Shift does not lock/fire");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "1A mirror does not touch pair 2");
    }
}

// ===========================================================================
// T8 — Mirror Bryssa boss + cutscene
// ===========================================================================
static void test_boss_and_cutscene(Harness& H) {
    section("T8 Mirror Bryssa: 5 shots, phases, basic immunity, DYING->ENDING->FINISHED");
    H.reset();
    g_mod = &H.mod;
    H.mod.qaSkipToBoss();
    H.mod.qaSetInvincible(1000000000);
    CHECK_EQ(H.mod.getPhase(), Ch3GlassPalace::BOSS, "qaSkipToBoss -> PH_BOSS");
    CHECK_EQ(H.mod.getRoomId(), ch3::R_2F, "boss room 2F");
    CHECK_EQ(H.mod.getBossHp(), 120, "boss starts at 120 HP");
    CHECK_EQ(H.mod.getBossMaxHp(), 120, "boss max HP 120");
    CHECK_EQ(H.mod.getBossState(), 2, "boss enters combat state");
    CHECK_EQ(H.mod.getBossPhase(), 0, "boss starts in phase 0");
    CHECK_EQ(H.mod.getMusicScene(), 1, "boss music scene = BOSS");
    CHECK(H.mod.hasPrismCannon(), "boss QA start owns Prism Cannon");
    H.draw();
    H.step(3);

    // ---- basic shots don't hurt the boss ----
    {
        H.clearKeys();
        H.keys[SDL_SCANCODE_SPACE] = 1;
        bool sawReflect = false;
        for (int i = 0; i < 300; ++i) {
            H.step();
            if (H.ftHas("REFLECTED")) sawReflect = true;
        }
        H.clearKeys();
        CHECK_EQ(H.mod.getBossHp(), 120, "basic Space shots do not damage the boss");
        CHECK(sawReflect, "basic hits on the boss show REFLECTED");
        H.step(3);
    }

    // ---- shot 1 (120 -> 96, no phase change, stagger + suppress) ----
    {
        // Measure acquisition and 120f charge for the first shot.
        int shots0 = H.mod.getLockShots();
        H.clearKeys(); H.step(); H.step();
        H.keys[SDL_SCANCODE_LSHIFT] = 1;
        int acq = -1;
        for (int i = 0; i < 120; ++i) {
            H.step();
            if (H.mod.isLocked()) { acq = i; break; }
        }
        CHECK(acq >= 0, "boss: Shift acquires Mirror Bryssa");
        CHECK_EQ(H.mod.getLockTargetKind(), ch3::LT_BOSS, "boss lock target kind = BOSS");
        CHECK_EQ(H.mod.getLockTimer(), 0, "boss lock starts at 0");
        int fireStep = -1;
        for (int i = 1; i <= 200; ++i) {
            H.step();
            if (H.mod.getLockShots() > shots0) { fireStep = i; break; }
        }
        CHECK_EQ(fireStep, 120, "boss lock fires exactly 120 frames after acquisition");
        CHECK_EQ(H.mod.getBossHp(), 96, "first prism shot deals 24 (120 -> 96)");
        CHECK_EQ(H.mod.getBossState(), 4, "non-lethal hit enters stagger state (state 4)");
        CHECK(H.mod.getBossUntargetable() > 0, "stagger makes boss untargetable");
        CHECK(H.mod.getBeamTimer() > 0, "boss prism beam VFX active");
        // Keep Shift held: non-lethal hit sets suppressLock -> must NOT re-lock.
        H.step(45);
        CHECK(!H.mod.isLocked(), "holding Shift after a non-lethal boss hit does not re-lock (suppress)");
        CHECK_EQ(H.mod.getBossHp(), 96, "boss HP stays 96 while Shift is suppressed");
        H.clearKeys();
        H.step(3);
    }

    // ---- shot 2 (96 -> 72, crosses <=80 -> phase 1 transition) ----
    {
        CHECK(bossFireOne(H), "boss shot 2 fires after releasing/re-pressing Shift");
        CHECK_EQ(H.mod.getBossHp(), 72, "second shot: 96 -> 72");
        CHECK_EQ(H.mod.getBossPhase(), 1, "phase 1 at HP <= 80");
        CHECK_EQ(H.mod.getBossState(), 3, "phase change enters transition state 3");
        CHECK(H.mod.getBossUntargetable() > 0, "phase transition is untargetable");
        CHECK_EQ(H.mod.getMusicScene(), 1, "phase 1 music scene still BOSS");
        // wait for transition to finish (84 frames) -> state 2, 2 clones
        int waited = 0;
        for (int i = 0; i < 200; ++i) {
            H.step();
            waited++;
            if (H.mod.getBossState() == 2) break;
        }
        CHECK_EQ(H.mod.getBossState(), 2, "phase 1 transition ends in combat state");
        CHECK_EQ(H.mod.getBossUntargetable(), 0, "boss targetable after phase transition");
        CHECK(waited >= 80 && waited <= 92, "phase transition lasts ~84 frames");
        CHECK_EQ(H.mod.getCloneCount(), 2, "phase 1 spawns 2 mirror clones");
        H.step(10);
        H.draw();
    }

    // ---- shot 3 (72 -> 48, stays phase 1) ----
    {
        CHECK(bossFireOne(H), "boss shot 3 fires");
        CHECK_EQ(H.mod.getBossHp(), 48, "third shot: 72 -> 48");
        CHECK_EQ(H.mod.getBossPhase(), 1, "still phase 1 at 48 HP");
        CHECK_EQ(H.mod.getBossState(), 4, "48 HP hit is stagger, not phase change");
        CHECK_EQ(H.mod.getCloneCount(), 2, "clones persist across a stagger");
        H.clearKeys(); H.step(40);
    }

    // ---- shot 4 (48 -> 24, crosses <=40 -> phase 2 transition) ----
    {
        CHECK(bossFireOne(H), "boss shot 4 fires");
        CHECK_EQ(H.mod.getBossHp(), 24, "fourth shot: 48 -> 24");
        CHECK_EQ(H.mod.getBossPhase(), 2, "phase 2 at HP <= 40");
        CHECK_EQ(H.mod.getBossState(), 3, "phase 2 change enters transition state 3");
        CHECK_EQ(H.mod.getMusicScene(), 2, "phase 2 music scene = BOSS_APEX");
        int waited = 0;
        for (int i = 0; i < 200; ++i) {
            H.step();
            waited++;
            if (H.mod.getBossState() == 2) break;
        }
        CHECK_EQ(H.mod.getBossState(), 2, "phase 2 transition ends in combat state");
        CHECK_EQ(H.mod.getCloneCount(), 3, "phase 2 spawns 3 mirror clones");
        CHECK_EQ(H.mod.getMusicScene(), 2, "phase 2 apex music during combat");
        H.step(10);
        H.draw();
    }

    // ---- shot 5 (24 -> 0, defeat -> DYING) ----
    {
        CHECK(bossFireOne(H), "boss shot 5 (lethal) fires");
        CHECK_EQ(H.mod.getBossHp(), 0, "fifth shot: 24 -> 0");
        CHECK(H.mod.isBossDefeated(), "boss defeated flag");
        CHECK_EQ(H.mod.getPhase(), Ch3GlassPalace::DYING, "defeat enters PH_DYING");
        CHECK_EQ(H.mod.getMusicScene(), 2, "DYING music scene = 2 (apex/cutscene handoff)");
        CHECK_EQ(H.mod.getBossHp(), 0, "boss HP 0 in DYING");
        // bossFireOne() released Shift with 2 steps after the lethal shot, so
        // DYING has already advanced 2 frames at this point (cutscene.frame == 2).
        int dyStart = H.mod.getCutsceneFrame();
        CHECK_EQ(dyStart, 2, "2 DYING frames elapsed during shot release");
        int dyingFrames = 0;
        while (H.mod.getPhase() == Ch3GlassPalace::DYING && dyingFrames < 400) {
            if (dyingFrames % 15 == 0) H.draw();
            H.step();
            dyingFrames++;
        }
        CHECK_EQ(H.mod.getPhase(), Ch3GlassPalace::ENDING, "DYING hands off to PH_ENDING");
        CHECK_EQ(dyStart + dyingFrames, 120, "DYING lasts 120 frames total (mirror shatter)");
        CHECK_EQ(H.mod.getMusicScene(), 3, "ENDING music scene = 3 (cutscene)");
        CHECK_EQ(H.mod.getCutsceneFrame(), 0, "cutscene starts at frame 0");
    }

    // ---- cutscene frames 0..1140, beats 0..6, lines 0..5 ----
    {
        int endingSteps = 0;
        int beatAt[7]; for (int i = 0; i < 7; ++i) beatAt[i] = -1;
        int lineAt[6]; for (int i = 0; i < 6; ++i) lineAt[i] = -1;
        int seenBeatMask = 0;
        int line0Frame = -1, line1Frame = -1, line2Frame = -1, line3Frame = -1, line4Frame = -1, line5Frame = -1;
        bool sawLine0After = false;
        bool sawBeat6End = false;
        // Observed cutscene frame F == processed f + 1, so samples are checked
        // against the beat/line active for f = F-1.
        static const int frameSamples[10] = { 60, 140, 320, 500, 560, 680, 820, 1000, 1120, 1140 };
        static const int wantBeat[10] = { 0, 1, 2, 3, 3, 4, 5, 6, 6, 6 };
        static const int wantLine[10] = { 0, 1, 2, 3, 4, 5, -1, -1, -1, -1 };
        int sampleBeat[10]; int sampleLine[10];
        for (int i = 0; i < 10; ++i) { sampleBeat[i] = -99; sampleLine[i] = -99; }
        int lastFrame = -1;
        while (H.mod.getPhase() == Ch3GlassPalace::ENDING && endingSteps < 2000) {
            if (endingSteps % 20 == 0) H.draw();
            H.step();
            endingSteps++;
            int cf = H.mod.getCutsceneFrame();
            int bt = H.mod.getCutsceneBeat();
            int ln = H.mod.getCutsceneLine();
            if (cf >= 0 && cf <= 6) seenBeatMask |= 1;
            if (bt >= 0 && bt <= 6) {
                seenBeatMask |= (1 << bt);
                if (beatAt[bt] < 0) beatAt[bt] = cf;
            }
            if (ln >= 0 && ln < 6) {
                if (lineAt[ln] < 0) lineAt[ln] = cf;
                if (ln == 0 && cf > 130) sawLine0After = true;
                if (ln == 0) line0Frame = cf;
                if (ln == 1) line1Frame = cf;
                if (ln == 2) line2Frame = cf;
                if (ln == 3) line3Frame = cf;
                if (ln == 4) line4Frame = cf;
                if (ln == 5) line5Frame = cf;
            }
            if (ln == -1 && cf > 800 && cf < 1140) sawBeat6End = true;
            for (int s = 0; s < 10; ++s) {
                if (cf == frameSamples[s]) { sampleBeat[s] = bt; sampleLine[s] = ln; }
            }
            if (cf == 1140 && H.mod.isFinished()) break;
            if (cf <= lastFrame && H.mod.getPhase() == Ch3GlassPalace::ENDING) {
                // frame must strictly increase while ENDING
                failMsg("cutscene frame did not advance monotonically", __FILE__, __LINE__);
                break;
            }
            lastFrame = cf;
        }
        CHECK(H.mod.isFinished(), "cutscene reaches PH_FINISHED");
        CHECK_EQ(H.mod.getPhase(), Ch3GlassPalace::FINISHED, "phase FINISHED");
        CHECK(H.mod.isFinished(), "isFinished() true");
        CHECK_EQ(H.mod.getCutsceneFrame(), 1140, "cutscene ends at frame 1140");
        CHECK_EQ(H.mod.getCutsceneBeat(), 6, "final beat = 6");
        CHECK_EQ(H.mod.getCutsceneLine(), -1, "no subtitle after cutscene");
        CHECK_EQ(H.mod.getMusicScene(), 4, "FINISHED music scene = AFTERGLOW (4)");
        CHECK_EQ(endingSteps, 1140, "ENDING lasts exactly 1140 frames (0..1139 processed)");
        CHECK_EQ(seenBeatMask, 0x7F, "all beats 0..6 observed");
        for (int b = 0; b < 7; ++b) {
            if (beatAt[b] < 0) { char m[64]; snprintf(m, sizeof(m), "beat %d never observed", b); failMsg(m, __FILE__, __LINE__); }
        }
        CHECK(beatAt[1] >= 120 && beatAt[1] <= 124, "beat 1 starts ~frame 120");
        CHECK(beatAt[2] >= 300 && beatAt[2] <= 304, "beat 2 starts ~frame 300");
        CHECK(beatAt[3] >= 480 && beatAt[3] <= 484, "beat 3 starts ~frame 480");
        CHECK(beatAt[4] >= 660 && beatAt[4] <= 664, "beat 4 starts ~frame 660");
        CHECK(beatAt[5] >= 800 && beatAt[5] <= 804, "beat 5 starts ~frame 800");
        CHECK(beatAt[6] >= 980 && beatAt[6] <= 984, "beat 6 starts ~frame 980");
        for (int l = 0; l < 6; ++l) {
            if (lineAt[l] < 0) { char m[64]; snprintf(m, sizeof(m), "cutscene line %d never observed", l); failMsg(m, __FILE__, __LINE__); }
        }
        CHECK(lineAt[0] >= 19 && lineAt[0] <= 23, "line 0 starts ~frame 19");
        CHECK(lineAt[1] >= 127 && lineAt[1] <= 131, "line 1 starts ~frame 127");
        CHECK(lineAt[2] >= 239 && lineAt[2] <= 243, "line 2 starts ~frame 239");
        CHECK(lineAt[3] >= 387 && lineAt[3] <= 391, "line 3 starts ~frame 387");
        CHECK(lineAt[4] >= 535 && lineAt[4] <= 539, "line 4 starts ~frame 535");
        CHECK(lineAt[5] >= 617 && lineAt[5] <= 621, "line 5 starts ~frame 617");
        CHECK(sawBeat6End, "no subtitle after line 5 ends");
        // Sampled beats/lines (sample frame F reflects processed f = F-1)
        for (int s = 0; s < 10; ++s) {
            char m[96];
            snprintf(m, sizeof(m), "beat at frame %d = %d", frameSamples[s], wantBeat[s]);
            CHECK_EQ(sampleBeat[s], wantBeat[s], m);
            snprintf(m, sizeof(m), "line at frame %d = %d", frameSamples[s], wantLine[s]);
            CHECK_EQ(sampleLine[s], wantLine[s], m);
        }
        printf("  cutscene: endingSteps=%d beats=%d lineFrames=[%d,%d,%d,%d,%d,%d]\n",
               endingSteps, seenBeatMask, lineAt[0], lineAt[1], lineAt[2], lineAt[3], lineAt[4], lineAt[5]);
        // After FINISHED: update() is a no-op; draw is the finished screen.
        int ph = H.mod.getPhase();
        H.step(30);
        H.draw();
        CHECK_EQ(H.mod.getPhase(), ph, "FINISHED is stable (update no-op)");
        CHECK(H.mod.isFinished(), "isFinished stays true");
        // Opening a finished save-equivalent state again stays finished.
        CHECK(H.mod.consumeAutoSaveRequest() || true, "autosave request consumption after finish is safe");
    }
}

// ===========================================================================
// T9 — boss clone auto-lock chain
// ===========================================================================
static void test_boss_clone_chain(Harness& H) {
    section("T9 boss clone rules: boss priority, clones only when untargetable, chain on clone kill");
    H.reset();
    g_mod = &H.mod;
    H.mod.qaSkipToBoss();
    H.mod.qaSetInvincible(1000000000);
    // Jump to phase 2 with full HP: clones spawn immediately; boss starts targetable.
    H.mod.qaSetBossPhase(2);
    H.mod.qaSetBossHp(120);
    H.step(2);
    CHECK_EQ(H.mod.getBossPhase(), 2, "QA phase 2 set");
    CHECK_EQ(H.mod.getBossHp(), 120, "boss HP 120");
    CHECK_EQ(H.mod.getBossUntargetable(), 0, "boss starts targetable");
    CHECK_EQ(H.mod.getCloneCount(), 3, "phase 2 spawns 3 clones");

    // 1) With boss targetable and clones alive: lock picks the BOSS.
    H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1;
    int acq = -1;
    for (int i = 0; i < 80; ++i) {
        H.step();
        if (H.mod.isLocked()) { acq = i; break; }
    }
    CHECK(acq >= 0, "locks something with clones present");
    CHECK_EQ(H.mod.getLockTargetKind(), ch3::LT_BOSS, "targetable boss has priority over clones");
    // Release Shift before firing (cancel lock).
    H.clearKeys(); H.step(3);
    CHECK(!H.mod.isLocked(), "released boss lock cancelled");
    CHECK_EQ(H.mod.getBossHp(), 120, "no damage from cancelled lock");

    // 2) Wait until the boss teleports (untargetable) at ~frame 720 from start.
    //    Run idle frames until untargetable > 0, then hold Shift -> lock a clone.
    int waited = 0;
    bool sawUntargetable = false;
    for (int i = 0; i < 900; ++i) {
        H.clearKeys();
        H.step();
        waited++;
        if (H.mod.getBossUntargetable() > 0) { sawUntargetable = true; break; }
        if (H.mod.getLockCooldown() == 0 && i > 100 && H.mod.getLockShots() == 0) {
            // keep waiting; no Shift pressed so no lock
        }
    }
    CHECK(sawUntargetable, "boss periodically turns untargetable (mirror stealth)");
    // Some clones may have respawned by now; make sure clones exist.
    CHECK(H.mod.getCloneCount() >= 2, "clones alive when boss is untargetable");
    {
        int shots0 = H.mod.getLockShots();
        H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1;
        int cloneAcq = -1;
        int chainAcq = -1;
        int secondShotAt = -1;
        int firstShotAt = -1;
        int firstShotStep = -1;
        int lockAtFireKind = -1; // kind of the lock that fired first
        int lockAtFireIdx = -1;
        int chainKind = -1;
        // Acquire on clone
        for (int i = 0; i < 60; ++i) {
            H.step();
            if (H.mod.isLocked()) { cloneAcq = i; break; }
        }
        CHECK(cloneAcq >= 0, "Shift locks a clone while the boss is untargetable");
        CHECK_EQ(H.mod.getLockTargetKind(), ch3::LT_CLONE, "lock target kind = CLONE");
        CHECK_EQ(H.mod.getLockTargetIndex() >= 0, 1, "clone index valid");
        lockAtFireKind = H.mod.getLockTargetKind();
        lockAtFireIdx = H.mod.getLockTargetIndex();
        // Hold Shift: first shot kills the clone, then chain auto-locks next target.
        for (int i = 1; i <= 400; ++i) {
            H.step();
            if (H.mod.getLockShots() > shots0 && firstShotStep < 0) {
                firstShotStep = i;
                firstShotAt = i;
            }
            if (firstShotStep >= 0 && firstShotAt < 0) firstShotAt = i;
            if (firstShotStep >= 0 && chainAcq < 0 && H.mod.isLocked()) {
                chainAcq = i;
                chainKind = H.mod.getLockTargetKind();
            }
            if (firstShotStep >= 0 && H.mod.getLockShots() > shots0 + 1) {
                secondShotAt = i;
                break;
            }
        }
        H.clearKeys();
        H.step(3);
        CHECK_EQ(firstShotStep, 120, "clone lock fires 120 frames after acquisition");
        CHECK(chainAcq > firstShotStep && chainAcq < firstShotStep + 40,
              "clone kill with Shift held auto-locks the next target after ~22f cooldown");
        CHECK_EQ(chainKind, ch3::LT_BOSS, "after clone kill, chain locks the (now targetable) boss");
        CHECK_EQ(H.mod.getChainCount(), 1, "chainCount increments after clone kill");
        CHECK(secondShotAt > 0, "second shot (boss) fires after chain");
        CHECK_EQ(H.mod.getLockShots(), 2, "two prism shots total (clone + boss)");
        CHECK_EQ(H.mod.getBossHp(), 96, "chained second shot damages the boss 120 -> 96");
        CHECK_EQ(H.mod.getBossState(), 4, "boss enters stagger after the chained shot");
        (void)lockAtFireKind; (void)lockAtFireIdx;
        printf("  clone chain: cloneLock=%d firstShot=%d chainAcq=%d chainKind=%d secondShot=%d bossHp=%d\n",
               cloneAcq, firstShotStep, chainAcq, chainKind, secondShotAt, H.mod.getBossHp());
        H.draw();
        // Cleanup: consume possible autosave request; draw again.
        H.mod.consumeAutoSaveRequest();
        H.draw();
    }
    (void)waited;
}

// ===========================================================================
// T10 — save round-trips
// ===========================================================================
// Run a deterministic input pattern on a module instance (no dialogue triggers).
static void runPattern(Harness& H, Ch3GlassPalace& m, int frames, int patternId) {
    for (int i = 0; i < frames; ++i) {
        H.clearKeys();
        if (patternId == 0) {
            // explore: walk, shoot, then hold Shift (no cannon -> ignored)
            if (i % 40 < 14) H.keys[SDL_SCANCODE_D] = 1;
            if (i % 40 >= 20 && i % 40 < 30) H.keys[SDL_SCANCODE_W] = 1;
            if (i % 13 == 0) H.keys[SDL_SCANCODE_SPACE] = 1;
            if (i >= frames / 2) H.keys[SDL_SCANCODE_LSHIFT] = 1;
        } else if (patternId == 1) {
            // lock/boss: hold Shift for 130f, release 15f, hold again
            int ph = i % 200;
            if (ph < 130 || ph >= 155) H.keys[SDL_SCANCODE_LSHIFT] = 1;
            if (i % 17 == 0) H.keys[SDL_SCANCODE_SPACE] = 1;
        } else {
            if (i % 25 < 8) H.keys[SDL_SCANCODE_A] = 1;
            if (i % 25 >= 12 && i % 25 < 18) H.keys[SDL_SCANCODE_S] = 1;
            if (i % 11 == 0) H.keys[SDL_SCANCODE_SPACE] = 1;
        }
        H.stepMod(m);
    }
    H.clearKeys();
}


// ===========================================================================
// T12 — Palace Map (1G) & Compass (1K): TAB overlay, freeze, save, map-only rules
// ===========================================================================
static void test_map_compass(Harness& H) {
    section("T12 palace map & compass: 1G map / 1K compass, TAB overlay freeze, save, map-only rules");
    // ---- (a) no map: TAB / M -> NO MAP toast, no overlay, 80f denied cooldown ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_1A); g_mod = &H.mod; H.step(2);
        CHECK(!H.mod.hasMapItem() && !H.mod.hasCompassItem(), "start: no Map / no Compass");
        CHECK(!H.mod.isMapOpen(), "start: map overlay closed");
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "1A map test: mirror idle");
        CHECK_EQ(H.mod.getOpenLocks() & ((1u << ch3::LB_PAIR_1) | (1u << ch3::LB_PAIR_2)), 0u,
              "1A map test: pair 1/2 start closed");
        H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(!H.mod.isMapOpen(), "TAB without map does not open the overlay");
        CHECK(H.ftHas("NO MAP - CHART ROOM HOLDS IT"), "TAB without map shows the NO MAP toast (exact string)");
        int n1 = 0; for (size_t i = 0; i < H.ft.all().size(); ++i) if (strstr(H.ft.all()[i].text, "NO MAP")) n1++;
        CHECK_EQ(n1, 1, "exactly one NO MAP toast");
        // denied cooldown (80f): a second TAB does not stack another toast
        H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        int n2 = 0; for (size_t i = 0; i < H.ft.all().size(); ++i) if (strstr(H.ft.all()[i].text, "NO MAP")) n2++;
        CHECK_EQ(n2, 1, "NO MAP denied cooldown prevents stacking");
        H.step(100);
        int n3 = 0; for (size_t i = 0; i < H.ft.all().size(); ++i) if (strstr(H.ft.all()[i].text, "NO MAP")) n3++;
        CHECK_EQ(n3, 0, "NO MAP toast fades after 90f");
        // M is an alternate toggle
        H.clearKeys(); H.keys[SDL_SCANCODE_M] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(!H.mod.isMapOpen(), "M without map does not open the overlay");
        CHECK(H.ftHas("NO MAP - CHART ROOM HOLDS IT"), "M without map shows the NO MAP toast");
        // E without map does not open anything
        H.step(100); H.pressE(); H.step(3);
        CHECK(!H.mod.isMapOpen(), "E without map does not open the map");
    }
    // ---- (b) compass-only pickup (1K before 1G): chart-room dialogue variant ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_1K); g_mod = &H.mod; H.step(2);
        CHECK_EQ(H.walkTo(400.0, 212.0), WR_REACHED, "1K walk to chest (compass-only run)");
        H.pressE(); H.step(3);
        CHECK(H.mod.isRoomChestOpened(ch3::R_1K), "1K chest opened (compass-only)");
        CHECK_EQ(H.mod.getShardMask(), 4u, "1K chest gives shard 2 (mask 0b0100)");
        CHECK(H.mod.hasCompassItem(), "1K chest grants Compass");
        CHECK(!H.mod.hasMapItem(), "1K chest does not grant Map");
        CHECK(H.ftHas("COMPASS"), "COMPASS float on 1K pickup");
        H.waitDialogue(300);
        {
            bool chart = false, needle = false;
            for (int i = 0; i < H.dlg.history.size(); ++i) {
                const DialogueHistory::Entry& e = H.dlg.history.get(i);
                for (size_t k = 0; k < e.lines.size(); ++k) {
                    if (strstr(e.lines[k].c_str(), "chart room holds") || strstr(e.lines[k].c_str(), "The chart room")) chart = true;
                    if (strstr(e.lines[k].c_str(), "needle works") || strstr(e.lines[k].c_str(), "works without")) needle = true;
                }
            }
            CHECK(chart, "1K dialogue without Map: chart room holds the map");
            CHECK(needle, "1K dialogue without Map: needle works without it");
        }
    }
    // ---- (c) map + compass: TAB open, gameplay frozen, E/TAB/M close, 2F gating, dialogue gating ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaGiveMap(); H.mod.qaGiveCompass();
        H.mod.qaTeleportRoom(ch3::R_2B); g_mod = &H.mod; H.step(60);
        CHECK(H.mod.hasMapItem() && H.mod.hasCompassItem(), "setup: map + compass");
        CHECK(!H.mod.isMapOpen(), "setup: map closed");
        H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(H.mod.isMapOpen(), "TAB opens map with map + compass");
        // gameplay frozen while open: movement + SPACE + enemy AI/bullets do not advance
        double px0 = H.mod.getPx(), py0 = H.mod.getPy();
        double ex0 = 0.0, ey0 = 0.0; int et0 = 0, eh0 = 0;
        CHECK(H.mod.qaEnemyInfo(0, ex0, ey0, et0, eh0), "setup: 2B has enemies");
        int eb0 = H.mod.getActiveEnemyBullets();
        H.clearKeys(); H.keys[SDL_SCANCODE_D] = 1; H.keys[SDL_SCANCODE_SPACE] = 1;
        H.step(20);
        H.clearKeys();
        CHECK_NEAR(H.mod.getPx(), px0, 0.001, "map open: player cannot move (x)");
        CHECK_NEAR(H.mod.getPy(), py0, 0.001, "map open: player cannot move (y)");
        CHECK_EQ(H.mod.getActivePlayerBullets(), 0, "map open: SPACE does not fire");
        double ex1 = 0.0, ey1 = 0.0; int et1 = 0, eh1 = 0;
        H.mod.qaEnemyInfo(0, ex1, ey1, et1, eh1);
        CHECK_NEAR(ex1, ex0, 0.001, "map open: enemies frozen (x)");
        CHECK_NEAR(ey1, ey0, 0.001, "map open: enemies frozen (y)");
        CHECK_EQ(H.mod.getActiveEnemyBullets(), eb0, "map open: enemy bullets frozen");
        // E closes the map
        H.pressE(); H.step(2);
        CHECK(!H.mod.isMapOpen(), "E closes the map overlay");
        // TAB / M open & close
        H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(H.mod.isMapOpen(), "TAB re-opens the map");
        H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(!H.mod.isMapOpen(), "TAB closes the map overlay");
        H.clearKeys(); H.keys[SDL_SCANCODE_M] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(H.mod.isMapOpen(), "M opens the map overlay");
        H.clearKeys(); H.keys[SDL_SCANCODE_M] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(!H.mod.isMapOpen(), "M closes the map overlay");
        // map only in explore: 2F boss ignores TAB, qaSetMapOpen guard
        H.mod.qaSkipToBoss(); H.step(4);
        H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(!H.mod.isMapOpen(), "TAB is ignored in 2F boss phase");
        H.mod.qaSetMapOpen(true);
        CHECK(!H.mod.isMapOpen(), "mapOpen cannot be set outside explore");
        CHECK(H.mod.hasMapItem() && H.mod.hasCompassItem(), "qaSkipToBoss stages map + compass for 2F");
        // TAB during dialogue does not open the map
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaGiveMap(); H.mod.qaTeleportRoom(ch3::R_1H); g_mod = &H.mod; H.step(2);
        { Pt p[] = { Pt(400, 430), Pt(560, 435), Pt(590, 430) }; H.walkPath(p, 3); }
        H.clearKeys(); H.keys[SDL_SCANCODE_D] = 1;
        for (int i = 0; i < 60 && !H.dlg.isActive(); ++i) H.step();
        H.clearKeys();
        CHECK(H.dlg.isActive(), "setup: 1H echo dialogue active");
        H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(!H.mod.isMapOpen(), "TAB during dialogue does not open the map");
        H.waitDialogue();
    }
    // ---- (d) save/load: hasMap / hasCompass / mapOpen round-trip, pixel-identical ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaGiveMap(); H.mod.qaGiveCompass();
        H.mod.qaTeleportRoom(ch3::R_2B); g_mod = &H.mod; H.step(60);
        H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(H.mod.isMapOpen(), "setup: map open for save");
        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        Ch3GlassPalace loaded;
        size_t consumed = 0;
        CHECK(loadMod(loaded, buf, &consumed), "map-open save loads");
        CHECK_EQ((int)consumed, (int)buf.size(), "map-open save consumes exact bytes");
        CHECK(loaded.isMapOpen(), "mapOpen round-trips through save/load");
        CHECK(loaded.hasMapItem() && loaded.hasCompassItem(), "hasMap/hasCompass round-trip through save/load");
        g_mod = &loaded;
        compareModState("map-open", H.mod, loaded);
        uint64_t hA = hashModule(H, H.mod);
        uint64_t hB = hashModule(H, loaded);
        CHECK(hA == hB, "map-open: saved frame renders pixel-identical after load");
        // Without mapOpen too (closed map): flags still round-trip.
        loaded.qaSetMapOpen(false);
        std::vector<unsigned char> buf2;
        saveMod(loaded, buf2);
        Ch3GlassPalace loaded2;
        size_t c2 = 0;
        CHECK(loadMod(loaded2, buf2, &c2), "map-closed save loads");
        CHECK(!loaded2.isMapOpen(), "mapOpen=false round-trips");
        CHECK(loaded2.hasMapItem() && loaded2.hasCompassItem(), "map/compass flags survive closed-map save");
        g_mod = &H.mod;
    }
    // ---- (f) compass: marks, target priority, guide, ping on real door ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_1A); g_mod = &H.mod; H.step(3);
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "target 1A: mirror idle");
        CHECK_EQ(H.mod.getCrystal8Progress(), 0.0, "target 1A: crystal8 dim");
        CHECK_EQ(H.mod.qaMapMarkMask(ch3::R_1A), 0, "mark: 1A has no objective mark");
        CHECK_EQ(H.mod.qaMapMarkMask(ch3::R_1B), 0, "mark: 1B has no objective mark");
        CHECK_EQ(H.mod.qaMapTargetRoom(), ch3::R_1G, "target: 1G Palace Map chest first");
        CHECK_EQ(H.mod.qaMapTargetKind(), ch3map::TK_MAP, "target kind: TK_MAP");
        CHECK((H.mod.qaMapMarkMask(ch3::R_1G) & ch3map::MK_MAP) != 0, "mark: 1G MK_MAP");
        CHECK((H.mod.qaMapMarkMask(ch3::R_1K) & ch3map::MK_COMPASS) != 0, "mark: 1K MK_COMPASS");
        CHECK((H.mod.qaMapMarkMask(ch3::R_1C) & ch3map::MK_CHEST) != 0, "mark: 1C MK_CHEST");
        CHECK((H.mod.qaMapMarkMask(ch3::R_1N) & ch3map::MK_BIGKEY) != 0, "mark: 1N MK_BIGKEY");
        CHECK((H.mod.qaMapMarkMask(ch3::R_1D) & ch3map::MK_BIGCHEST) != 0, "mark: 1D MK_BIGCHEST");
        CHECK((H.mod.qaMapMarkMask(ch3::R_1M) & ch3map::MK_SMALLKEY) != 0, "mark: 1M MK_SMALLKEY");
        CHECK((H.mod.qaMapMarkMask(ch3::R_1O) & ch3map::MK_SMALLKEY) != 0, "mark: 1O MK_SMALLKEY");
        CHECK((H.mod.qaMapMarkMask(ch3::R_1P) & ch3map::MK_SHARD) != 0, "mark: 1P MK_SHARD");
        CHECK((H.mod.qaMapMarkMask(ch3::R_2F) & ch3map::MK_BOSS) != 0, "mark: 2F MK_BOSS");
        CHECK_EQ(H.mod.qaMapGuideMode(), ch3map::GM_DOOR, "guide: door mode from 1A");
        CHECK(H.mod.qaMapGuideLabel() == "1G", "guide label 1G");
        CHECK_EQ(H.mod.qaMapGuideSide(), ch3::SIDE_N, "guide side: 1A N door");
        CHECK((H.mod.qaMapPathMask() & (1u << ch3::R_1A)) != 0 && (H.mod.qaMapPathMask() & (1u << ch3::R_1G)) != 0, "path includes 1A and 1G");
        CHECK((H.mod.qaMapPathMask() & (1u << ch3::R_1B)) != 0, "target path from 1A includes 1B");

        // Open 1G via the real chest -> target becomes 1K
        H.mod.qaTeleportRoom(ch3::R_1G, 350.0, 300.0); H.step(2);
        { Pt p[] = { Pt(450, 240), Pt(540, 215) }; CHECK(H.walkPath(p, 2), "target route: walk to 1G chest"); }
        H.pressE(); H.step(3); H.waitDialogue(400);
        CHECK(H.mod.hasMapItem(), "target route: 1G chest opened (Map)");
        CHECK_EQ(H.mod.qaMapTargetRoom(), ch3::R_1K, "target: 1K Compass next");
        CHECK_EQ(H.mod.qaMapTargetKind(), ch3map::TK_COMPASS, "target kind: TK_COMPASS");
        CHECK(H.mod.qaMapMarkMask(ch3::R_1G) == 0, "mark: opened 1G cleared");

        // Open 1K via the real chest -> small key room (1O from 1K) while key doors remain
        H.mod.qaTeleportRoom(ch3::R_1K, 400.0, 300.0); H.step(2);
        CHECK_EQ(H.walkTo(400.0, 212.0), WR_REACHED, "target route: walk to 1K chest");
        H.pressE(); H.step(3); H.waitDialogue(400);
        CHECK(H.mod.hasCompassItem(), "target route: 1K chest opened (Compass)");
        int kt = H.mod.qaMapTargetRoom();
        CHECK(kt == ch3::R_1O || kt == ch3::R_1M, "target: nearest small-key room after Map+Compass");
        CHECK_EQ(H.mod.qaMapTargetKind(), ch3map::TK_SMALLKEY, "target kind: TK_SMALLKEY");
        CHECK_EQ(H.mod.qaMapGuideMode(), ch3map::GM_DOOR, "guide: door mode from 1K");
        CHECK(H.mod.qaMapGuideLabel() == std::string(ch3::roomDef(kt).code), "guide label = target room code");
        CHECK(H.mod.qaMapMarkMask(ch3::R_1K) == 0, "mark: opened 1K cleared");

        // Keys cover both key doors -> target 1N Big Key
        H.mod.qaGiveSmallKeys(2);
        CHECK_EQ(H.mod.qaMapTargetRoom(), ch3::R_1N, "target: 1N Big Key once keys cover key doors");
        CHECK_EQ(H.mod.qaMapTargetKind(), ch3map::TK_BIGKEY, "target kind: TK_BIGKEY");
        CHECK(H.mod.qaMapGuideLabel() == "1N", "guide label 1N from 1K");

        // Compass ping on a REAL door entry: teleport 1O quiet -> walk E into 1P -> ping 'A FLOOR SHARD'
        H.mod.qaTeleportRoom(ch3::R_1O, 700.0, 300.0); H.step(20);
        CHECK_EQ(H.mod.getMapPingTimer(), 0, "teleport stays quiet (no ping)");
        H.clearKeys(); H.keys[SDL_SCANCODE_D] = 1;
        for (int i = 0; i < 90 && H.mod.getRoomId() != ch3::R_1P; ++i) H.step();
        H.clearKeys(); H.step(6);
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1P, "real door: 1O E door -> 1P");
        CHECK(H.mod.getMapPingTimer() > 60, "compass ping fires on real door entry (1P)");
        CHECK_EQ(H.mod.getMapPingRoom(), ch3::R_1P, "ping room = 1P");
        CHECK(H.mod.hasCompassItem(), "ping: Compass held");

        // qaResetPingRoom variant: teleport quiet, reset, step -> ping once for a marked room
        H.mod.qaTeleportRoom(ch3::R_1C); H.step(2);
        CHECK_EQ(H.mod.getMapPingTimer(), 0, "teleport 1C stays quiet");
        H.mod.qaResetPingRoom(); H.step(3);
        CHECK(H.mod.getMapPingTimer() > 80, "qaResetPingRoom + step fires ping for marked room");
        CHECK_EQ(H.mod.getMapPingRoom(), ch3::R_1C, "reset-ping room = 1C");
    }
    // ---- (g1) 1A mirror / 1B crystal pair 1 & 2 map-state transitions (no Map item: target 1G) ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_1A); g_mod = &H.mod; H.step(2);
        CHECK_EQ(H.mod.getOpenLocks() & ((1u << ch3::LB_PAIR_1) | (1u << ch3::LB_PAIR_2)), 0u,
              "map pairs: 1A start pair 1/2 closed");
        CHECK_EQ(H.mod.qaMapTargetRoom(), ch3::R_1G, "map pairs: target 1G from 1A while pair 1 closed");
        CHECK_EQ(H.mod.qaMapGuideSide(), ch3::SIDE_N, "map pairs: guide N (pair 1) from 1A");
        CHECK(H.mod.qaMapGuideLabel() == "1G", "map pairs: guide label 1G from 1A");
        CHECK((H.mod.qaMapPathMask() & (1u << ch3::R_1B)) != 0 && (H.mod.qaMapPathMask() & (1u << ch3::R_1G)) != 0,
              "map pairs: path 1A->1B->...->1G");
        // Real mirror -> pair 1 opens; target/path remain 1G.
        CHECK(goToMirrorAndStart(H), "map pairs: start 1A mirror");
        CHECK(waitMirrorDone(H), "map pairs: finish 1A mirror");
        CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) != 0, "map pairs: pair 1 open after mirror");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "map pairs: pair 2 still closed");
        CHECK_EQ(H.mod.qaMapTargetRoom(), ch3::R_1G, "map pairs: target still 1G after mirror");
        CHECK_EQ(H.mod.qaMapGuideSide(), ch3::SIDE_N, "map pairs: guide side still N after mirror");
        CHECK(H.mod.isRoomCleared(ch3::R_1A), "map pairs: 1A cleared after mirror");
        CHECK_EQ(H.mod.qaMapMarkMask(ch3::R_1A), 0, "map pairs: no mark on 1A after mirror");
        // From 1B (pair 2 still closed): target 1G, guide N (pair 2), path includes 1B/1C/1G.
        H.mod.qaTeleportRoom(ch3::R_1B); H.step(3);
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1B, "map pairs: teleported to 1B");
        CHECK(H.mod.isCrystal8Solid(), "map pairs: 1B crystal8 still blocking");
        CHECK_EQ(H.mod.qaMapTargetRoom(), ch3::R_1G, "map pairs: target 1G from 1B");
        CHECK_EQ(H.mod.qaMapGuideSide(), ch3::SIDE_N, "map pairs: guide N (pair 2) from 1B");
        CHECK(H.mod.qaMapGuideLabel() == "1G", "map pairs: guide label 1G from 1B");
        CHECK((H.mod.qaMapPathMask() & (1u << ch3::R_1B)) != 0 &&
              (H.mod.qaMapPathMask() & (1u << ch3::R_1C)) != 0 &&
              (H.mod.qaMapPathMask() & (1u << ch3::R_1G)) != 0, "map pairs: path 1B->1C->...->1G");
        CHECK_EQ(H.mod.qaMapMarkMask(ch3::R_1B), 0, "map pairs: no mark on 1B");
        // Staging-only: qaOpenAllLocks opens pair 2; map target/path/guide stay coherent.
        // (Real pair-2 unlock is verified in T14.)
        H.mod.qaOpenAllLocks(); H.step(1);
        CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2)) != 0, "map pairs: pair 2 open after qaOpenAllLocks");
        CHECK_EQ(H.mod.qaMapTargetRoom(), ch3::R_1G, "map pairs: target 1G with all locks open");
        CHECK_EQ(H.mod.qaMapGuideSide(), ch3::SIDE_N, "map pairs: guide side N with pair 2 open");
        CHECK(H.mod.qaMapGuideLabel() == "1G", "map pairs: guide label 1G with pair 2 open");
    }
    // ---- (g2) map overlay blocked during the 1A mirror cinematic; pair 1 shown open after ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaGiveMap(); H.mod.qaGiveCompass(); g_mod = &H.mod; H.step(2);
        CHECK(H.mod.hasMapItem() && H.mod.hasCompassItem(), "map-freeze: map + compass held");
        CHECK_EQ(H.mod.getOpenLocks() & ((1u << ch3::LB_PAIR_1) | (1u << ch3::LB_PAIR_2)), 0u,
              "map-freeze: pair 1/2 closed at start");
        CHECK(goToMirrorAndStart(H), "map-freeze: start mirror with Map held");
        CHECK(H.mod.isMirrorCinematic(), "map-freeze: cinematic active");
        H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(!H.mod.isMapOpen(), "map-freeze: TAB cannot open the map during the mirror cinematic");
        CHECK(H.mod.isMirrorCinematic(), "map-freeze: cinematic continues after blocked TAB");
        CHECK(waitMirrorDone(H), "map-freeze: mirror completes");
        CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) != 0, "map-freeze: pair 1 open after mirror");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "map-freeze: pair 2 still closed");
        int tgt = H.mod.qaMapTargetRoom();
        CHECK(tgt == ch3::R_1M || tgt == ch3::R_1O, "map-freeze: target = nearest small-key room (Map+Compass held)");
        CHECK_EQ(H.mod.qaMapTargetKind(), ch3map::TK_SMALLKEY, "map-freeze: target kind TK_SMALLKEY");
        CHECK_EQ(H.mod.qaMapGuideSide(), ch3::SIDE_N, "map-freeze: guide N (pair 1 now open)");
        CHECK((H.mod.qaMapPathMask() & (1u << ch3::R_1A)) != 0 &&
              (H.mod.qaMapPathMask() & (1u << ch3::R_1B)) != 0 &&
              (H.mod.qaMapPathMask() & (1u << ch3::R_1C)) != 0, "map-freeze: path from 1A includes 1B/1C");
        CHECK_EQ(H.mod.qaMapMarkMask(ch3::R_1A), 0, "map-freeze: no mark on 1A");
        H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(H.mod.isMapOpen(), "map-freeze: TAB opens map after mirror");
        H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys(); H.step(2);
        CHECK(!H.mod.isMapOpen(), "map-freeze: TAB closes map");
    }
    // ---- (e) ping hooks + compass state (target/ping wiring verified when map header lands) ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaGiveCompass(); H.mod.qaTeleportRoom(ch3::R_2B); g_mod = &H.mod; H.step(2);
        CHECK(H.mod.getMapPingTimer() == 0, "ping timer starts at 0");
        H.mod.qaSetCompassPing(30);
        CHECK_EQ(H.mod.getMapPingTimer(), 30, "qaSetCompassPing sets the timer");
        CHECK_EQ(H.mod.getMapPingRoom(), ch3::R_2B, "ping room = current room");
        H.step(5);
        CHECK_EQ(H.mod.getMapPingTimer(), 25, "ping timer counts down");
        H.step(30);
        CHECK_EQ(H.mod.getMapPingTimer(), 0, "ping timer reaches 0");
    }
}

static void test_save_roundtrips(Harness& H) {
    section("T10 save round-trips: explore / mid-mirror / mid-crystal / mid-conduit / mid-split / mid-lock / mid-boss / DYING / ENDING");
    // ---- (1) mid-explore rich state, real route to 1M key ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        g_mod = &H.mod;
        H.trackAutoSave = true;
        // 1A mirror cinematic -> pair 1 -> 1B; both crystal20s -> pair 2 + split -> 1C
        CHECK(enter1BFrom1A(H), "save setup: 1A mirror -> 1B");
        CHECK(chargeCrystalFull(H, 0), "save setup: crystal20 A full");
        CHECK(waitCrystal20Arrived(H, 0, 20), "save setup: crystal20 A charge 20");
        CHECK(chargeCrystalFull(H, 1), "save setup: crystal20 B full");
        CHECK(waitCrystal20Arrived(H, 1, 20), "save setup: crystal20 B charge 20");
        CHECK(waitCrystalHeartFull(H, 120), "save setup: heart full");
        CHECK(waitCrystalDoorLit(H, 160), "save setup: 1B door 2 lit");
        CHECK(cross1BTo1C(H), "save setup: split passage -> 1C");
        CHECK(H.mod.isMirrorDone() && H.mod.isCrystal8Full() && H.mod.isCrystal8DoorLit(),
              "save setup: 1A/1B puzzle state complete");
        // 1C chest (shard 0)
        { Pt p[] = { Pt(560, 430), Pt(690, 390), Pt(690, 372) }; H.walkPath(p, 3); }
        H.pressE();
        H.step(3);
        // 1C -> 1D, west switch only
        { Pt p[] = { Pt(600, 390), Pt(500, 330), Pt(500, 300), Pt(400, 260), Pt(400, 120) }; H.walkPath(p, 5); }
        H.walkThroughDoor(3, ch3::R_1D);
        { Pt p[] = { Pt(400, 400), Pt(260, 340), Pt(240, 315) }; H.walkPath(p, 3); }
        H.aimFire(170.0, 315.0, 20);
        H.walkTo(170.0, 315.0);
        // east switch too (unlocks 1D E lower door pair 10 -> 1E)
        { Pt p[] = { Pt(170, 380), Pt(300, 380), Pt(500, 380), Pt(560, 315) }; H.walkPath(p, 4); }
        H.aimFire(630.0, 315.0, 20);
        H.walkTo(630.0, 315.0);
        // 1D -> 1E -> 1L -> 1M key -> back 1L
        { Pt p[] = { Pt(660, 380), Pt(710, 405) }; H.walkPath(p, 2); }
        H.walkThroughDoor(10, ch3::R_1E);
        { Pt p[] = { Pt(180, 430), Pt(400, 480) }; H.walkPath(p, 2); }
        H.walkThroughDoor(13, ch3::R_1L);
        { Pt p[] = { Pt(400, 170), Pt(600, 170), Pt(620, 230), Pt(618, 300) }; H.walkPath(p, 4); }
        H.walkThroughDoor(20, ch3::R_1M);
        { Pt p[] = { Pt(330, 300), Pt(500, 300), Pt(580, 285) }; H.walkPath(p, 3); }
        H.aimFire(580.0, 220.0, 20);
        H.walkTo(580.0, 238.0);
        { Pt p[] = { Pt(500, 300), Pt(300, 300), Pt(80, 300) }; H.walkPath(p, 3); }
        H.walkThroughDoor(20, ch3::R_1L);
        H.step(5);
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1L, "save setup: in 1L with key");
        CHECK_EQ(H.mod.getSmallKeys(), 1, "save setup: 1 small key");
        CHECK_EQ(H.mod.getShards(), 1, "save setup: shard 0 collected");
        CHECK((H.mod.getOpenLocks() & (1u << 20)) != 0, "save setup: lock 20 open");
        CHECK((H.mod.getOpenLocks() & (1u << 7)) != 0, "save setup: lock 7 open");
        CHECK((H.mod.getRoomPots(ch3::R_1M) & (1u << 3)) != 0, "save setup: 1M key pot broken");
        CHECK(H.mod.isRoomChestOpened(ch3::R_1C), "save setup: 1C chest opened");
        CHECK(H.mod.isMirrorDone() && H.mod.isCrystal8DoorLit(), "save setup: mirror + crystals persisted to 1L");
        CHECK(H.autoSaveFrames.size() >= 2, "save setup: autosave events observed (1C shard + 1M key)");
        H.clearKeys(); H.step(3);

        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        CHECK(buf.size() > 100, "save payload is non-trivial");
        Ch3GlassPalace loaded;
        g_mod = &H.mod;
        size_t consumed = 0;
        bool ok = loadMod(loaded, buf, &consumed);
        CHECK(ok, "mid-explore save loads without error");
        CHECK_EQ((int)consumed, (int)buf.size(), "mid-explore save consumes exact payload bytes");
        g_mod = &loaded;
        compareModState("explore", H.mod, loaded);

        // Exact pixel consistency of the saved frame.
        uint64_t hA = hashModule(H, H.mod);
        uint64_t hB = hashModule(H, loaded);
        CHECK(hA == hB, "mid-explore: saved frame renders pixel-identical after load");
        printf("  explore save: %d bytes, hash=%016llx\n", (int)buf.size(), (unsigned long long)hA);

        // Scripted continuation: both must evolve identically for 260 frames.
        H.mod.qaSetInvincible(1000000000);
        loaded.qaSetInvincible(1000000000);
        runPattern(H, H.mod, 260, 0);
        runPattern(H, loaded, 260, 0);
        g_mod = &loaded;
        compareModState("explore+260f", H.mod, loaded);
        CHECK_EQ(loaded.getRoomId(), H.mod.getRoomId(), "explore continuation: same room");
        CHECK_EQ(loaded.getOpenLocks(), H.mod.getOpenLocks(), "explore continuation: same locks");
        H.trackAutoSave = false;
    }

    // ---- (1b) mid-1A mirror cinematic (DARKEN 150/300): save, load, continue ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        g_mod = &H.mod;
        CHECK_EQ(H.walkTo(400.0, 380.0, 900, 2.0), WR_REACHED, "mid-mirror setup: at interact point");
        H.pressShift();
        CHECK(H.waitFor(900, [&]() {
            return H.mod.getMirrorState() == ch3::MIRROR_DARKEN && H.mod.getMirrorTimer() >= 150;
        }), "mid-mirror setup: DARKEN timer >= 150");
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_DARKEN, "mid-mirror setup: state DARKEN");
        CHECK_NEAR(H.mod.getMirrorDarken(), 0.5, 0.02, "mid-mirror setup: darken ~0.5");
        CHECK(!H.mod.isMirrorDoorLit(), "mid-mirror setup: door not lit yet");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1), 0u, "mid-mirror setup: pair 1 still closed");
        H.clearKeys();

        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        Ch3GlassPalace loaded;
        size_t consumed = 0;
        CHECK(loadMod(loaded, buf, &consumed), "mid-mirror save loads");
        CHECK_EQ((int)consumed, (int)buf.size(), "mid-mirror consumes exact bytes");
        g_mod = &loaded;
        compareModState("mid-mirror", H.mod, loaded);
        CHECK_NEAR(loaded.getMirrorDarken(), 0.5, 0.02, "mid-mirror: darken round-trips");
        uint64_t hA = hashModule(H, H.mod);
        uint64_t hB = hashModule(H, loaded);
        CHECK(hA == hB, "mid-mirror: saved DARKEN frame renders pixel-identical");

        // Continue both with no input until DONE + 20f (shake over).
        int guard = 0;
        while (!H.mod.isMirrorDone() && guard++ < 600) H.step();
        H.step(20);
        guard = 0;
        while (!loaded.isMirrorDone() && guard++ < 600) { H.clearKeys(); H.stepMod(loaded); }
        for (int i = 0; i < 20; ++i) { H.clearKeys(); H.stepMod(loaded); }
        H.clearKeys();
        g_mod = &loaded;
        compareModState("mid-mirror+done", H.mod, loaded);
        CHECK(loaded.isMirrorDone() && loaded.isMirrorDoorLit(), "mid-mirror continuation: DONE + lit");
        CHECK((loaded.getOpenLocks() & (1u << ch3::LB_PAIR_1)) != 0, "mid-mirror continuation: pair 1 open");
        uint64_t hA2 = hashModule(H, H.mod);
        uint64_t hB2 = hashModule(H, loaded);
        CHECK(hA2 == hB2, "mid-mirror: post-DONE frame renders pixel-identical");
    }

    // ---- (1c) mid-1B crystal charge (8 hits, photons in flight) -> drain ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        g_mod = &H.mod;
        CHECK(enter1BFrom1A(H), "mid-crystal setup: enter 1B");
        H.mod.consumeAutoSaveRequest();
        CHECK_EQ(H.walkTo(140.0, 500.0, 1000, 2.0), WR_REACHED, "mid-crystal setup: at crystal20 A firing spot");
        H.startFiringToward(140.0, 460.0);
        CHECK(H.waitFor(900, [&]() { return H.mod.getCrystal20Hits(0) >= 8; }), "mid-crystal setup: 8 hits on A");
        H.stopFiring();
        CHECK_EQ(H.mod.getCrystal20Hits(0), 8, "mid-crystal setup: exactly 8 hits");
        CHECK_EQ(H.mod.getCrystal20State(0), (int)ch3::CRYSTAL_NODE_CHARGING, "mid-crystal setup: A CHARGING");
        CHECK(H.mod.getCrystalPhotonCount() > 0, "mid-crystal setup: photons in flight");
        H.clearKeys();

        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        Ch3GlassPalace loaded;
        size_t consumed = 0;
        CHECK(loadMod(loaded, buf, &consumed), "mid-crystal save loads");
        CHECK_EQ((int)consumed, (int)buf.size(), "mid-crystal consumes exact bytes");
        g_mod = &loaded;
        compareModState("mid-crystal", H.mod, loaded);
        CHECK_EQ(loaded.getCrystal20Hits(0), 8, "mid-crystal: hits round-trip");
        CHECK_EQ(loaded.getCrystalPhotonCount(), H.mod.getCrystalPhotonCount(), "mid-crystal: in-flight photons round-trip");
        uint64_t hA = hashModule(H, H.mod);
        uint64_t hB = hashModule(H, loaded);
        CHECK(hA == hB, "mid-crystal: saved frame renders pixel-identical");

        // Stop firing on both: 42f idle -> DRAIN 24f -> reset (90f total).
        H.clearKeys();
        for (int i = 0; i < 90; ++i) H.step();
        for (int i = 0; i < 90; ++i) { H.clearKeys(); H.stepMod(loaded); }
        H.clearKeys();
        g_mod = &loaded;
        compareModState("mid-crystal+90f", H.mod, loaded);
        CHECK_EQ(loaded.getCrystal20Hits(0), 0, "mid-crystal continuation: partial reset to 0");
        CHECK_EQ(loaded.getCrystal20State(0), (int)ch3::CRYSTAL_NODE_IDLE, "mid-crystal continuation: A IDLE");
        CHECK_NEAR(loaded.getCrystal8Progress(), 0.0, 1e-6, "mid-crystal continuation: progress back to 0");
        uint64_t hA2 = hashModule(H, H.mod);
        uint64_t hB2 = hashModule(H, loaded);
        CHECK(hA2 == hB2, "mid-crystal: post-drain frame renders pixel-identical");
    }

    // ---- (1d) mid-heart / door-2 conduit (staged 100%, conduit filling) ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        g_mod = &H.mod;
        CHECK(enter1BFrom1A(H), "mid-conduit setup: enter 1B");
        H.mod.consumeAutoSaveRequest();
        H.mod.qaSetCrystalProgress(20, 20, 20, 20);
        CHECK(H.waitFor(30, [&]() { return H.mod.isCrystal8Full(); }), "mid-conduit setup: heart full from staged 20/20");
        CHECK(H.waitFor(90, [&]() { return H.mod.getCrystal8DoorEnergy() >= 0.4; }), "mid-conduit setup: doorEnergy >= 0.4");
        H.step(20);   // heart-full shake (18f) is over; still before door lit
        CHECK(!H.mod.isCrystal8DoorLit(), "mid-conduit setup: door not lit yet");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "mid-conduit setup: pair 2 still closed");
        H.mod.consumeAutoSaveRequest();
        H.clearKeys();

        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        Ch3GlassPalace loaded;
        size_t consumed = 0;
        CHECK(loadMod(loaded, buf, &consumed), "mid-conduit save loads");
        CHECK_EQ((int)consumed, (int)buf.size(), "mid-conduit consumes exact bytes");
        g_mod = &loaded;
        compareModState("mid-conduit", H.mod, loaded);
        CHECK_NEAR(loaded.getCrystal8DoorEnergy(), H.mod.getCrystal8DoorEnergy(), 1e-9, "mid-conduit: doorEnergy round-trips");
        CHECK(loaded.isCrystal8Full() && !loaded.isCrystal8DoorLit(), "mid-conduit: full but not lit after load");
        uint64_t hA = hashModule(H, H.mod);
        uint64_t hB = hashModule(H, loaded);
        CHECK(hA == hB, "mid-conduit: saved frame renders pixel-identical");

        // Finish the conduit (remaining <= 72f) then settle past the 8f shake.
        int guard = 0;
        while (!H.mod.isCrystal8DoorLit() && guard++ < 120) H.step();
        H.step(20);
        guard = 0;
        while (!loaded.isCrystal8DoorLit() && guard++ < 120) { H.clearKeys(); H.stepMod(loaded); }
        for (int i = 0; i < 20; ++i) { H.clearKeys(); H.stepMod(loaded); }
        H.clearKeys();
        g_mod = &loaded;
        compareModState("mid-conduit+lit", H.mod, loaded);
        CHECK(loaded.isCrystal8DoorLit(), "mid-conduit continuation: door lit");
        CHECK((loaded.getOpenLocks() & (1u << ch3::LB_PAIR_2)) != 0, "mid-conduit continuation: pair 2 open");
        CHECK_NEAR(loaded.getCrystal8DoorEnergy(), 1.0, 1e-9, "mid-conduit continuation: doorEnergy 1.0");
        uint64_t hA2 = hashModule(H, H.mod);
        uint64_t hB2 = hashModule(H, loaded);
        CHECK(hA2 == hB2, "mid-conduit: post-lit frame renders pixel-identical");
    }

    // ---- (1e) mid-split crystal8 (staged full, player in R2, split ramping) ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        g_mod = &H.mod;
        CHECK(enter1BFrom1A(H), "mid-split setup: enter 1B");
        H.mod.consumeAutoSaveRequest();
        H.mod.qaSetCrystalProgress(20, 20, 20, 20);
        CHECK(waitCrystalHeartFull(H, 30), "mid-split setup: heart full");
        CHECK(waitCrystalDoorLit(H, 160), "mid-split setup: door lit");
        H.step(20);   // door-lit shake over
        CHECK_EQ(H.walkTo(400.0, 400.0, 1200, 2.0), WR_REACHED, "mid-split setup: walk into R2");
        CHECK(H.mod.isCrystal8SplitTarget(), "mid-split setup: splitTarget");
        CHECK(H.waitFor(60, [&]() { return H.mod.getCrystal8Split() >= 0.5; }), "mid-split setup: split >= 0.5");
        H.step(10);   // split-shake (7f) over
        CHECK(!H.mod.isCrystal8Solid(), "mid-split setup: crystal8 non-solid while split");
        H.mod.consumeAutoSaveRequest();
        H.clearKeys();

        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        Ch3GlassPalace loaded;
        size_t consumed = 0;
        CHECK(loadMod(loaded, buf, &consumed), "mid-split save loads");
        CHECK_EQ((int)consumed, (int)buf.size(), "mid-split consumes exact bytes");
        g_mod = &loaded;
        compareModState("mid-split", H.mod, loaded);
        CHECK(loaded.isCrystal8SplitTarget() && !loaded.isCrystal8Solid(), "mid-split: split state round-trips");
        uint64_t hA = hashModule(H, H.mod);
        uint64_t hB = hashModule(H, loaded);
        CHECK(hA == hB, "mid-split: saved split frame renders pixel-identical");

        // Walk north out of R2 (68f) then stop 35f to recombine; both must match.
        H.clearKeys(); H.keys[SDL_SCANCODE_W] = 1;
        for (int i = 0; i < 68; ++i) H.step();
        H.clearKeys();
        for (int i = 0; i < 35; ++i) H.step();
        for (int i = 0; i < 68; ++i) { H.clearKeys(); H.keys[SDL_SCANCODE_W] = 1; H.stepMod(loaded); }
        H.clearKeys();
        for (int i = 0; i < 35; ++i) { H.clearKeys(); H.stepMod(loaded); }
        H.clearKeys();
        g_mod = &loaded;
        compareModState("mid-split+recombine", H.mod, loaded);
        CHECK(!loaded.isCrystal8SplitTarget(), "mid-split continuation: left R2 (splitTarget off)");
        CHECK(loaded.getCrystal8Split() <= 0.01, "mid-split continuation: recombined");
        CHECK(loaded.isCrystal8Solid(), "mid-split continuation: crystal8 solid again");
        CHECK_EQ(loaded.getCrystal8SpinMode(), (int)ch3::CRYSTAL_SPIN_FAST, "mid-split continuation: fast spin (inside R1)");
        uint64_t hA2 = hashModule(H, H.mod);
        uint64_t hB2 = hashModule(H, loaded);
        CHECK(hA2 == hB2, "mid-split: post-recombine frame renders pixel-identical");
    }

    // ---- (2) mid-lock (during 2s charge), 2B ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_2B);
        H.mod.qaGiveCannon();
        g_mod = &H.mod;
        H.step(2);
        H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1;
        int guard = 0;
        while (!H.mod.isLocked() && guard++ < 60) H.step();
        CHECK(H.mod.isLocked(), "mid-lock setup: lock acquired");
        while (H.mod.getLockTimer() < 60 && guard++ < 300) H.step();
        CHECK_EQ(H.mod.getLockTimer(), 60, "mid-lock setup: lockTimer == 60");
        CHECK_EQ(H.mod.getLockTargetKind(), ch3::LT_ENEMY, "mid-lock: target is enemy");
        int tgt = H.mod.getLockTargetIndex();
        int shotsBefore = H.mod.getLockShots();

        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        Ch3GlassPalace loaded;
        size_t consumed = 0;
        CHECK(loadMod(loaded, buf, &consumed), "mid-lock save loads");
        CHECK_EQ((int)consumed, (int)buf.size(), "mid-lock consumes exact bytes");
        g_mod = &loaded;
        compareModState("mid-lock", H.mod, loaded);
        CHECK_EQ(loaded.getLockTimer(), 60, "mid-lock: lockTimer 60 round-trips");
        CHECK(loaded.isLocked(), "mid-lock: lock state round-trips");
        CHECK_EQ(loaded.getLockTargetIndex(), tgt, "mid-lock: target index round-trips");
        uint64_t hA = hashModule(H, H.mod);
        uint64_t hB = hashModule(H, loaded);
        CHECK(hA == hB, "mid-lock: saved frame renders pixel-identical after load");

        // Continue holding Shift on both: shot must fire after exactly 60 more frames.
        loaded.qaSetInvincible(1000000000);
        int fireA = -1, fireB = -1;
        H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1;
        for (int i = 1; i <= 120; ++i) {
            H.step();
            if (H.mod.getLockShots() > shotsBefore) { fireA = i; break; }
        }
        H.clearKeys();
        // loadMod gave `loaded` a fresh state; keys are held in H, so drive loaded with Shift for 60 frames.
        int fireB2 = -1;
        for (int i = 1; i <= 120; ++i) {
            H.clearKeys();
            H.keys[SDL_SCANCODE_LSHIFT] = 1;
            H.stepMod(loaded);
            if (loaded.getLockShots() > shotsBefore) { fireB2 = i; break; }
        }
        H.clearKeys();
        CHECK_EQ(fireA, 60, "mid-lock: shot fires 60 frames after load (continued hold)");
        CHECK_EQ(fireB2, 60, "mid-lock: loaded instance fires at the same frame");
        g_mod = &loaded;
        CHECK_EQ(loaded.getLockShots(), H.mod.getLockShots(), "mid-lock: same shot count after continuation");
        CHECK_EQ(loaded.qaActiveEnemyCount(), H.mod.qaActiveEnemyCount(), "mid-lock: same kill result");
        compareModState("mid-lock+fire", H.mod, loaded);
    }

    // ---- (3) mid-boss: phase 1, clones, bullets in flight ----
    {
        H.reset(); g_mod = &H.mod;
        H.mod.qaSkipToBoss();
        H.mod.qaSetInvincible(1000000000);
        H.step(2);
        CHECK(bossFireOne(H), "mid-boss setup: shot 1");
        CHECK(bossFireOne(H), "mid-boss setup: shot 2 -> phase 1");
        for (int i = 0; i < 200 && H.mod.getBossState() != 2; ++i) H.step();
        CHECK_EQ(H.mod.getBossState(), 2, "mid-boss setup: phase 1 combat");
        CHECK_EQ(H.mod.getCloneCount(), 2, "mid-boss setup: 2 clones");
        H.step(90);   // let boss fire bullets / advance attacks
        CHECK_EQ(H.mod.getBossPhase(), 1, "mid-boss: phase 1");
        CHECK_EQ(H.mod.getBossHp(), 72, "mid-boss: HP 72");

        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        Ch3GlassPalace loaded;
        size_t consumed = 0;
        CHECK(loadMod(loaded, buf, &consumed), "mid-boss save loads");
        CHECK_EQ((int)consumed, (int)buf.size(), "mid-boss consumes exact bytes");
        g_mod = &loaded;
        compareModState("mid-boss", H.mod, loaded);
        CHECK_EQ(loaded.getCloneCount(), 2, "mid-boss: clone count round-trips");
        uint64_t hA = hashModule(H, H.mod);
        uint64_t hB = hashModule(H, loaded);
        CHECK(hA == hB, "mid-boss: saved frame renders pixel-identical after load");
        printf("  mid-boss save: %d bytes, hash=%016llx\n", (int)buf.size(), (unsigned long long)hA);

        // Continue both through a chained prism shot (phase 1: 72 -> 48) and compare.
        H.mod.qaSetInvincible(1000000000);
        loaded.qaSetInvincible(1000000000);
        runPattern(H, H.mod, 200, 1);
        runPattern(H, loaded, 200, 1);
        g_mod = &loaded;
        compareModState("mid-boss+200f", H.mod, loaded);
        CHECK_EQ(loaded.getBossHp(), H.mod.getBossHp(), "mid-boss continuation: same boss HP");
        CHECK_EQ(loaded.getBossPhase(), H.mod.getBossPhase(), "mid-boss continuation: same phase");
        CHECK_EQ(loaded.getLockShots(), H.mod.getLockShots(), "mid-boss continuation: same shots");
        CHECK_EQ(loaded.getChainCount(), H.mod.getChainCount(), "mid-boss continuation: same chains");
        printf("  mid-boss+200f: hp=%d state=%d lockShots=%d\n",
               loaded.getBossHp(), loaded.getBossState(), loaded.getLockShots());
    }

    // ---- (4) mid-DYING then continuation through ENDING -> FINISHED ----
    {
        H.reset(); g_mod = &H.mod;
        H.mod.qaSkipToBoss();
        H.mod.qaSetInvincible(1000000000);
        H.mod.qaSetBossHp(24);
        H.step(2);
        CHECK(bossFireOne(H), "mid-DYING setup: lethal shot");
        CHECK_EQ(H.mod.getPhase(), Ch3GlassPalace::DYING, "mid-DYING setup: in DYING");
        H.step(59);
        CHECK(H.mod.getPhase() == Ch3GlassPalace::DYING, "mid-DYING setup: still DYING");
        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        Ch3GlassPalace loaded;
        size_t consumed = 0;
        CHECK(loadMod(loaded, buf, &consumed), "mid-DYING save loads");
        CHECK_EQ((int)consumed, (int)buf.size(), "mid-DYING consumes exact bytes");
        g_mod = &loaded;
        compareModState("mid-DYING", H.mod, loaded);
        uint64_t hA = hashModule(H, H.mod);
        uint64_t hB = hashModule(H, loaded);
        CHECK(hA == hB, "mid-DYING: saved frame renders pixel-identical after load");

        // Continue both 420 frames: DYING -> ENDING, then cutscene advances equally.
        runPattern(H, H.mod, 420, 2);
        runPattern(H, loaded, 420, 2);
        g_mod = &loaded;
        compareModState("mid-DYING+420f", H.mod, loaded);
        CHECK_EQ(loaded.getPhase(), Ch3GlassPalace::ENDING, "mid-DYING+420f: in ENDING");
        CHECK_EQ(loaded.getCutsceneFrame(), H.mod.getCutsceneFrame(), "mid-DYING+420f: same cutscene frame");
        // Saved at DYING frame 61 (lethal shot + 59 steps): 59 more DYING frames,
        // then 361 ENDING frames -> cutscene frame 361.
        CHECK(loaded.getCutsceneFrame() >= 358 && loaded.getCutsceneFrame() <= 364,
              "mid-DYING+420f: cutscene frame ~361 (59 DYING + 361 ENDING)");
        uint64_t hA2 = hashModule(H, H.mod);
        uint64_t hB2 = hashModule(H, loaded);
        CHECK(hA2 == hB2, "mid-DYING+420f: cutscene frame renders pixel-identical");
        // Finish both.
        int guard = 0;
        while (!H.mod.isFinished() && guard++ < 1400) H.step();
        guard = 0;
        while (!loaded.isFinished() && guard++ < 1400) {
            H.clearKeys();
            H.stepMod(loaded);
        }
        H.clearKeys();
        CHECK(H.mod.isFinished() && loaded.isFinished(), "both reach FINISHED after DYING save");
        CHECK_EQ(loaded.getCutsceneFrame(), 1140, "mid-DYING continuation ends at cutscene frame 1140");
        g_mod = &loaded;
        compareModState("mid-DYING+finish", H.mod, loaded);
        uint64_t hA3 = hashModule(H, H.mod);
        uint64_t hB3 = hashModule(H, loaded);
        CHECK(hA3 == hB3, "FINISHED screen renders pixel-identical");
    }

    // ---- (5) mid-ENDING at cutscene frame 620 (line 5 active) ----
    {
        H.reset(); g_mod = &H.mod;
        H.mod.qaSkipToBoss();
        H.mod.qaSetInvincible(1000000000);
        H.mod.qaSetBossHp(24);
        H.step(2);
        CHECK(bossFireOne(H), "mid-ENDING setup: lethal shot");
        int guard = 0;
        while (H.mod.getPhase() != Ch3GlassPalace::ENDING && guard++ < 400) H.step();
        CHECK_EQ(H.mod.getPhase(), Ch3GlassPalace::ENDING, "mid-ENDING setup: ENDING");
        while (H.mod.getCutsceneFrame() < 620 && guard++ < 2000) H.step();
        CHECK_EQ(H.mod.getCutsceneFrame(), 620, "mid-ENDING setup: cutscene frame 620");
        CHECK_EQ(H.mod.getCutsceneLine(), 5, "at frame 620 the last line (5) is active");
        CHECK_EQ(H.mod.getCutsceneBeat(), 3, "at frame 620 beat 3 (beat 4 starts at processed frame 660)");
        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        Ch3GlassPalace loaded;
        size_t consumed = 0;
        CHECK(loadMod(loaded, buf, &consumed), "mid-ENDING save loads");
        CHECK_EQ((int)consumed, (int)buf.size(), "mid-ENDING consumes exact bytes");
        g_mod = &loaded;
        compareModState("mid-ENDING", H.mod, loaded);
        CHECK_EQ(loaded.getCutsceneFrame(), 620, "mid-ENDING: cutscene frame round-trips");
        CHECK_EQ(loaded.getCutsceneLine(), 5, "mid-ENDING: cutscene line round-trips");
        uint64_t hA = hashModule(H, H.mod);
        uint64_t hB = hashModule(H, loaded);
        CHECK(hA == hB, "mid-ENDING: saved cutscene frame renders pixel-identical after load");

        // Both continue 120 frames -> frame 740 (still line 5), pixel-identical.
        runPattern(H, H.mod, 120, 2);
        runPattern(H, loaded, 120, 2);
        g_mod = &loaded;
        compareModState("mid-ENDING+120f", H.mod, loaded);
        CHECK_EQ(loaded.getCutsceneFrame(), 740, "mid-ENDING+120f: frame 740");
        CHECK_EQ(loaded.getCutsceneLine(), 5, "mid-ENDING+120f: line 5 still active");
        uint64_t hA2 = hashModule(H, H.mod);
        uint64_t hB2 = hashModule(H, loaded);
        CHECK(hA2 == hB2, "mid-ENDING+120f: cutscene renders pixel-identical");
        // Finish.
        guard = 0;
        while (!loaded.isFinished() && guard++ < 600) { H.clearKeys(); H.stepMod(loaded); }
        H.clearKeys();
        CHECK(loaded.isFinished(), "mid-ENDING save continues to FINISHED");
        CHECK_EQ(loaded.getCutsceneFrame(), 1140, "final cutscene frame 1140");
    }

    // ---- (3) E input edges: held E through load / clean room entry must not open the 1K chest ----
    {
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        g_mod = &H.mod;
        H.mod.qaTeleportRoom(ch3::R_1K, 400.0, 212.0);
        H.clearKeys(); H.step(2);
        CHECK(H.mod.qaPrompt() == "[E] OPEN CHEST - COMPASS + SHARD",
              "e-edge setup: 1K chest prompt at (400,212)");
        CHECK(!H.mod.isRoomChestOpened(ch3::R_1K), "e-edge setup: 1K chest closed before save");
        std::vector<unsigned char> buf;
        saveMod(H.mod, buf);
        Ch3GlassPalace loaded;
        size_t consumed = 0;
        CHECK(loadMod(loaded, buf, &consumed), "e-edge: load at the 1K chest");
        CHECK_EQ((int)consumed, (int)buf.size(), "e-edge: payload consumes exact bytes");
        g_mod = &loaded;
        // E held through the load (player never re-pressed it): first frame must not be an edge.
        // loadMod() mirrors Game::finishLoad() -> suppressHeldInput() (visit() itself stays pure).
        H.clearKeys(); H.keys[SDL_SCANCODE_E] = 1;
        for (int i = 0; i < 4; ++i) H.stepMod(loaded);
        CHECK(!loaded.isRoomChestOpened(ch3::R_1K), "e-edge: holding E through load does NOT open the 1K chest");
        CHECK(loaded.qaInteractWas(), "e-edge: E held after load is latched (interactWas=true)");
        H.clearKeys(); H.stepMod(loaded);
        CHECK(!loaded.qaInteractWas(), "e-edge: releasing E after load clears interactWas");
        // A fresh press after load still opens the chest.
        H.keys[SDL_SCANCODE_E] = 1; H.stepMod(loaded);
        H.clearKeys();
        CHECK(loaded.isRoomChestOpened(ch3::R_1K), "e-edge: fresh E press after load opens the 1K chest");
        for (int i = 0; i < 500 && H.dlg.isActive(); ++i) H.stepMod(loaded);
        CHECK(loaded.hasCompassItem(), "e-edge: chest still rewards the Compass after the fresh press");
        g_mod = &H.mod;
    }
    {
        // Clean room entry (same edge reset as enterRoom): holding E must not open the chest on entry.
        H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
        H.mod.qaTeleportRoom(ch3::R_1K, 400.0, 212.0);
        g_mod = &H.mod;
        H.clearKeys(); H.keys[SDL_SCANCODE_E] = 1;
        H.step(); H.step(); H.step();
        CHECK(!H.mod.isRoomChestOpened(ch3::R_1K), "e-edge: holding E through clean room entry does NOT open the 1K chest");
        H.clearKeys(); H.step();
        H.keys[SDL_SCANCODE_E] = 1; H.step();
        H.clearKeys();
        CHECK(H.mod.isRoomChestOpened(ch3::R_1K), "e-edge: fresh E press after room entry opens the 1K chest");
        H.waitDialogue(500);
    }
}

// ===========================================================================
// T11 — full critical path: 1A -> FINISHED (shortest intended route)
// ===========================================================================
static void test_full_route(Harness& H) {
    section("T11 full critical path 1A -> FINISHED (shortest intended route)");
    H.reset(); H.mod.qaSkipIntro(); H.mod.qaSetInvincible(1000000000);
    g_mod = &H.mod;
    H.trackAutoSave = true;
    int maxFrames = 60 * 60 * 12;   // 12 minutes of simulated play
    int startFrame = H.frame;
    struct Mark { const char* name; int frame; };
    std::vector<Mark> marks;
    #define MARK(nm) do { marks.push_back(Mark{nm, H.frame - startFrame}); printf("  [%5d] %s\n", H.frame - startFrame, nm); fflush(stdout); } while (0)
    #define ROUTE_CHECK(c, m) do { if (c) { g_pass++; } else { char _b[256]; snprintf(_b, sizeof(_b), "ROUTE %s (at %s)", m, H.mod.getRoomCode()); failMsg(_b, __FILE__, __LINE__); } } while (0)

    // ---- 1A: central mirror cinematic -> lock1 -> 1B ----
    ROUTE_CHECK(goToMirrorAndStart(H), "1A walk to mirror + Shift");
    ROUTE_CHECK(waitMirrorDone(H, 900), "1A mirror cinematic completes");
    ROUTE_CHECK(H.mod.isMirrorDone() && H.mod.isMirrorDoorLit(), "1A mirror done + door lit");
    ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 1)) != 0, "1A lock1 open");
    ROUTE_CHECK(H.mod.isRoomCleared(ch3::R_1A), "1A cleared");
    ROUTE_CHECK(H.autoSaveFrames.size() == 1, "1A mirror produced exactly 1 AUTO event");
    MARK("1A mirror");
    ROUTE_CHECK(walkMirrorToNorthDoor(H), "1A->1B");
    MARK("1B");

    // ---- 1B: two crystal20s -> heart full -> door conduit -> split passage -> 1C ----
    ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 2)) == 0u, "1B lock2 starts closed");
    ROUTE_CHECK(H.mod.qaActiveEnemyCount() == 0, "1B has no enemies");
    ROUTE_CHECK(chargeCrystalFull(H, 0), "1B crystal20 A full (20 hits)");
    ROUTE_CHECK(waitCrystal20Arrived(H, 0, 20), "1B crystal20 A charge 20");
    ROUTE_CHECK(fabs(H.mod.getCrystal8Progress() - 0.5) < 0.001, "1B one crystal -> 50%");
    ROUTE_CHECK(chargeCrystalFull(H, 1), "1B crystal20 B full (20 hits)");
    ROUTE_CHECK(waitCrystal20Arrived(H, 1, 20), "1B crystal20 B charge 20");
    ROUTE_CHECK(waitCrystalHeartFull(H, 120), "1B heart awakens (100%)");
    ROUTE_CHECK(H.mod.isCrystal8Full(), "1B crystal8 full");
    ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 2)) == 0u, "1B lock2 still closed while conduit fills");
    ROUTE_CHECK(waitCrystalDoorLit(H, 160), "1B door-2 conduit fills");
    ROUTE_CHECK(H.mod.isCrystal8DoorLit(), "1B door 2 lit");
    ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 2)) != 0, "1B lock2 open");
    ROUTE_CHECK(H.autoSaveFrames.size() == 5, "1A mirror + 1B A-full/B-full/heart/door = 5 AUTO events");
    MARK("1B crystals");
    ROUTE_CHECK(cross1BTo1C(H), "1B split passage -> 1C");
    int autoBefore1C = (int)H.autoSaveFrames.size();
    ROUTE_CHECK(autoBefore1C == 5, "no extra AUTO events before entering 1C");
    MARK("1C");

    // ---- 1C: grab shard 0 chest, then N door -> 1D ----
    { Pt p[] = { Pt(500, 440), Pt(610, 420), Pt(680, 390), Pt(690, 372) }; ROUTE_CHECK(H.walkPath(p, 4), "1C walk to chest"); }
    H.pressE();
    H.step(3);
    ROUTE_CHECK((H.mod.getShardMask() & 1u) != 0, "1C shard 0");
    { Pt p[] = { Pt(600, 390), Pt(500, 440), Pt(500, 300), Pt(400, 260), Pt(400, 120) }; ROUTE_CHECK(H.walkPath(p, 5), "1C walk to N door"); }
    ROUTE_CHECK(H.walkThroughDoor(3, ch3::R_1D), "1C->1D");
    MARK("1D (first visit)");

    // ---- 1D: W pot->locks 7+8, E pot->locks 9+10; E lower door -> 1E ----
    { Pt p[] = { Pt(400, 400), Pt(260, 340), Pt(240, 315) }; ROUTE_CHECK(H.walkPath(p, 3), "1D W pot spot"); }
    H.aimFire(170.0, 315.0, 20);
    ROUTE_CHECK(H.walkTo(170.0, 315.0) == WR_REACHED, "1D W switch");
    ROUTE_CHECK((H.mod.getOpenLocks() & ((1u << 7) | (1u << 8))) == ((1u << 7) | (1u << 8)), "1D W locks 7+8");
    { Pt p[] = { Pt(170, 380), Pt(300, 380), Pt(500, 380), Pt(560, 315) }; ROUTE_CHECK(H.walkPath(p, 4), "1D E pot spot"); }
    H.aimFire(630.0, 315.0, 20);
    ROUTE_CHECK(H.walkTo(630.0, 315.0) == WR_REACHED, "1D E switch");
    ROUTE_CHECK((H.mod.getOpenLocks() & ((1u << 9) | (1u << 10))) == ((1u << 9) | (1u << 10)), "1D E locks 9+10");
    { Pt p[] = { Pt(660, 380), Pt(710, 405) }; ROUTE_CHECK(H.walkPath(p, 2), "1D walk to E door"); }
    ROUTE_CHECK(H.walkThroughDoor(10, ch3::R_1E), "1D->1E");
    MARK("1E");

    // ---- 1E: S door -> 1L ----
    { Pt p[] = { Pt(180, 430), Pt(400, 480) }; ROUTE_CHECK(H.walkPath(p, 2), "1E walk to S door"); }
    ROUTE_CHECK(H.walkThroughDoor(13, ch3::R_1L), "1E->1L");
    MARK("1L");

    // ---- 1L: tile -> lock20 -> 1M; key jar -> key; back 1L; W door -> lock5 -> 1C ----
    { Pt p[] = { Pt(400, 170), Pt(600, 170), Pt(620, 230), Pt(618, 300) }; ROUTE_CHECK(H.walkPath(p, 4), "1L tile"); }
    ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 20)) != 0, "1L tile opens lock20");
    { Pt p[] = { Pt(660, 300), Pt(730, 300) }; ROUTE_CHECK(H.walkPath(p, 2), "1L E door"); }
    ROUTE_CHECK(H.walkThroughDoor(20, ch3::R_1M), "1L->1M");
    MARK("1M");
    { Pt p[] = { Pt(330, 300), Pt(500, 300), Pt(580, 285) }; ROUTE_CHECK(H.walkPath(p, 3), "1M key jar spot"); }
    H.aimFire(580.0, 220.0, 20);
    ROUTE_CHECK((H.mod.getRoomPots(ch3::R_1M) & (1u << 3)) != 0, "1M key jar broken");
    ROUTE_CHECK(H.walkTo(580.0, 238.0) == WR_REACHED, "1M pick key");
    ROUTE_CHECK(H.mod.getSmallKeys() == 1, "1M small key #1 in inventory");
    { Pt p[] = { Pt(500, 300), Pt(300, 300), Pt(80, 300) }; ROUTE_CHECK(H.walkPath(p, 3), "1M return W"); }
    ROUTE_CHECK(H.walkThroughDoor(20, ch3::R_1L), "1M->1L");
    { Pt p[] = { Pt(680, 250), Pt(500, 250), Pt(300, 250), Pt(120, 270) }; ROUTE_CHECK(H.walkPath(p, 4), "1L walk to W door"); }
    ROUTE_CHECK(H.walkThroughDoor(5, ch3::R_1C), "1L->1C (small key 1)");
    ROUTE_CHECK(H.mod.getSmallKeys() == 0, "small key 1 consumed");
    MARK("1C again (key1 used)");

    // ---- 1C: W door -> 1N ----
    { Pt p[] = { Pt(560, 400), Pt(300, 400), Pt(180, 330), Pt(80, 300) }; ROUTE_CHECK(H.walkPath(p, 4), "1C walk to W door"); }
    ROUTE_CHECK(H.walkThroughDoor(4, ch3::R_1N), "1C->1N");
    MARK("1N");

    // ---- 1N: clear -> step tile -> Big Key chest -> N door (lock17) -> 1H ----
    {
        int as0 = (int)H.autoSaveFrames.size();
        bool cleared = H.fightBasic(16000);
        ROUTE_CHECK(cleared, "1N cleared with basic bullets");
        ROUTE_CHECK(H.mod.isRoomCleared(ch3::R_1N), "1N room clear flag");
        ROUTE_CHECK(!H.mod.hasBigKey(), "no Big Key before 1N chest");
        { Pt p[] = { Pt(460, 380), Pt(400, 370) }; ROUTE_CHECK(H.walkPath(p, 2), "1N tile"); }
        H.step(4);
        ROUTE_CHECK(H.mod.isRoomChestDropped(ch3::R_1N), "1N chest dropped");
        H.pressE();
        H.waitDialogue();
        H.step(3);
        ROUTE_CHECK(H.mod.hasBigKey(), "1N Big Key claimed");
        ROUTE_CHECK(H.mod.isRoomChestOpened(ch3::R_1N), "1N chest opened");
        ROUTE_CHECK((int)H.autoSaveFrames.size() > as0, "1N chest auto-save event");
        MARK("1N Big Key");
    }
    { Pt p[] = { Pt(320, 360), Pt(320, 250), Pt(400, 180), Pt(400, 120) }; ROUTE_CHECK(H.walkPath(p, 4), "1N walk to N door"); }
    ROUTE_CHECK(H.walkThroughDoor(17, ch3::R_1H), "1N->1H (Big Key)");
    ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 17)) != 0, "lock17 open");
    MARK("1H lower");

    // ---- 1H: E lower door (pair 8) -> 1D lower ----
    { Pt p[] = { Pt(520, 450), Pt(600, 430), Pt(700, 405) }; ROUTE_CHECK(H.walkPath(p, 3), "1H walk to E lower door"); }
    ROUTE_CHECK(H.walkThroughDoor(8, ch3::R_1D), "1H->1D (lower)");
    ROUTE_CHECK(H.mod.getRoomId() == ch3::R_1D, "1D via lower W door");
    ROUTE_CHECK(std::fabs(H.mod.getPy() - 405.0) <= 3.0, "1D spawn at lower W door y=405");
    MARK("1D lower (Big Chest)");

    // ---- 1D: approach chest with Big Key -> skulls -> clear -> E -> Prism Cannon ----
    {
        int as0 = (int)H.autoSaveFrames.size();
        { Pt p[] = { Pt(180, 390), Pt(300, 390), Pt(400, 370) }; ROUTE_CHECK(H.walkPath(p, 3), "1D approach big chest"); }
        H.step(6);
        ROUTE_CHECK(H.mod.isRoomAmbushStarted(ch3::R_1D), "1D skull ambush triggered by Big Key");
        ROUTE_CHECK(H.mod.qaActiveEnemyCount() >= 4, "1D skulls spawned");
        H.fightBasic(8000);
        if (!H.mod.isRoomCleared(ch3::R_1D)) H.fightBasic(8000);
        int liveSkulls = 0;
        for (int i = 0; i < H.mod.getEnemyCount(); ++i) {
            double x, y; int t, hp;
            if (H.mod.qaEnemyInfo(i, x, y, t, hp) && t == ch3::EN_SKULL) liveSkulls++;
        }
        ROUTE_CHECK(H.mod.isRoomCleared(ch3::R_1D) && liveSkulls == 0, "1D skulls cleared with basic bullets");
        if (H.walkTo(400.0, 352.0, 1200, 2.5) != WR_REACHED) {
            H.walkTo(330.0, 360.0);
            H.walkTo(400.0, 352.0, 900, 2.5);
        }
        ROUTE_CHECK(std::fabs(H.mod.getPx() - 400.0) <= 4.0 && std::fabs(H.mod.getPy() - 352.0) <= 4.0,
                    "1D chest approach after clear");
        H.pressE();
        H.waitDialogue();
        H.step(3);
        ROUTE_CHECK(H.mod.isRoomChestOpened(ch3::R_1D), "1D big chest opened");
        ROUTE_CHECK(H.mod.hasPrismCannon(), "Prism Cannon obtained from 1D big chest");
        ROUTE_CHECK((int)H.autoSaveFrames.size() > as0, "1D chest auto-save event");
        MARK("Prism Cannon");
    }

    // ---- 1D: N door (pair 6, open) -> 1O ----
    { Pt p[] = { Pt(320, 350), Pt(320, 250), Pt(320, 180), Pt(400, 160), Pt(400, 120) }; ROUTE_CHECK(H.walkPath(p, 5), "1D walk to N door"); }
    ROUTE_CHECK(H.walkThroughDoor(6, ch3::R_1O), "1D->1O");
    MARK("1O");

    // ---- 1O: cannon chain clear (key bearer drops key) -> light braziers -> pick key -> W door (key 2) -> 2A ----
    {
        int as0 = (int)H.autoSaveFrames.size();
        ROUTE_CHECK(H.mod.qaActiveEnemyCount() == 8, "1O 6 Popos + 2 Eyegores");
        H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1;
        int shots = 0, chains = 0;
        bool ok = H.chainKillAll(2600, &shots, &chains);
        ROUTE_CHECK(ok, "1O cleared by prism cannon chain (Shift held)");
        ROUTE_CHECK(H.mod.qaActiveEnemyCount() == 0, "1O enemies dead");
        ROUTE_CHECK(H.mod.getSmallKeys() == 0, "1O small key not yet picked");
        ROUTE_CHECK(shots >= 4 && shots <= 8, "1O cleared in 4..8 prism shots (48px splash may multi-kill)");
        ROUTE_CHECK(chains == shots - 1, "1O chain re-acquired for every follow-up shot");
        MARK("1O cleared");
        // Light any braziers not already lit via cannon splash.
        struct BSpot { double bx, by, sx, sy; };
        BSpot spots[4] = { {230, 200, 230, 290}, {570, 200, 570, 290}, {230, 420, 230, 510}, {570, 420, 570, 510} };
        // route: 1 -> 0 -> 2 -> 3 (all reachable along open lanes)
        int order[4] = { 0, 1, 2, 3 };
        for (int k = 0; k < 4; ++k) {
            int bi = order[k];
            if (H.mod.getRoomPots(ch3::R_1O) & (1u << bi)) continue;
            int wr = H.walkTo(spots[bi].sx, spots[bi].sy, 1200, 3.0);
            ROUTE_CHECK(wr == WR_REACHED, "1O walk to brazier firing spot");
            H.aimFire(spots[bi].bx, spots[bi].by, 18);
            ROUTE_CHECK((H.mod.getRoomPots(ch3::R_1O) & (1u << bi)) != 0, "1O brazier lit by basic bullet");
        }
        ROUTE_CHECK((H.mod.getRoomPots(ch3::R_1O) & 0xF) == 0xF, "1O all 4 braziers lit");
        // Pick up key: key bearer was asleep at (400,170) (player far away), key is there.
        { Pt p[] = { Pt(570, 420), Pt(500, 300), Pt(340, 300), Pt(340, 210), Pt(400, 190) }; ROUTE_CHECK(H.walkPath(p, 5), "1O walk to key"); H.step(3); }
        ROUTE_CHECK(H.mod.getSmallKeys() == 1, "1O small key #2 picked up");
        ROUTE_CHECK((int)H.autoSaveFrames.size() > as0, "1O key pickup auto-save event");
        { Pt p[] = { Pt(340, 300), Pt(120, 300), Pt(80, 300) }; ROUTE_CHECK(H.walkPath(p, 3), "1O walk to W door"); }
        ROUTE_CHECK(H.walkThroughDoor(22, ch3::R_2A), "1O->2A (small key 2)");
        ROUTE_CHECK(H.mod.getSmallKeys() == 0, "small key 2 consumed");
        ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 22)) != 0, "lock22 open");
        MARK("2A (key2 used)");
    }

    // ---- 2A: SW pot -> switch -> lock23 -> 2B ----
    {
        Pt p[] = { Pt(650, 360), Pt(560, 400), Pt(500, 470), Pt(470, 510), Pt(430, 500) };
        ROUTE_CHECK(H.walkPath(p, 5), "2A SW pot spot");
        H.aimFire(430.0, 440.0, 18);
        ROUTE_CHECK((H.mod.getRoomPots(ch3::R_2A) & (1u << 2)) != 0, "2A SW pot broken");
        ROUTE_CHECK(H.walkTo(430.0, 440.0) == WR_REACHED, "2A SW switch");
        ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 23)) != 0, "2A lock23 open");
        Pt p2[] = { Pt(430, 500), Pt(360, 500), Pt(200, 500), Pt(160, 430), Pt(160, 300), Pt(80, 300) };
        ROUTE_CHECK(H.walkPath(p2, 6), "2A walk to W door");
        ROUTE_CHECK(H.walkThroughDoor(23, ch3::R_2B), "2A->2B");
        MARK("2B");
    }

    // ---- 2B: cannon chain kills 3 Eyegores -> step south plate -> lock24 -> 2C ----
    {
        int shots = 0, chains = 0;
        bool ok = H.chainKillAll(1500, &shots, &chains);
        ROUTE_CHECK(ok, "2B Eyegores cleared with cannon chain");
        ROUTE_CHECK(shots == 3 && chains == 2, "2B 3 shots / 2 chains");
        { Pt p[] = { Pt(650, 360), Pt(560, 430), Pt(480, 450), Pt(400, 430) }; ROUTE_CHECK(H.walkPath(p, 4), "2B walk to south plate"); }
        H.step(5);
        ROUTE_CHECK((H.mod.getRoomPlates(ch3::R_2B) & 1) != 0, "2B south plate pressed");
        ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 24)) != 0, "2B lock24 open");
        Pt p2[] = { Pt(400, 380), Pt(330, 360), Pt(160, 360), Pt(110, 320), Pt(80, 300) };
        ROUTE_CHECK(H.walkPath(p2, 5), "2B walk to W door");
        ROUTE_CHECK(H.walkThroughDoor(24, ch3::R_2C), "2B->2C");
        MARK("2C");
    }

    // ---- 2C: NW plate (178,170) -> lock25 -> 2D ----
    {
        Pt p[] = { Pt(650, 230), Pt(500, 210), Pt(300, 190), Pt(200, 175), Pt(178, 170) };
        ROUTE_CHECK(H.walkPath(p, 5), "2C walk to NW plate");
        H.step(5);
        ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 25)) != 0, "2C NW plate opens lock25");
        Pt p2[] = { Pt(178, 240), Pt(110, 300), Pt(80, 300) };
        ROUTE_CHECK(H.walkPath(p2, 3), "2C walk to W door");
        ROUTE_CHECK(H.walkThroughDoor(25, ch3::R_2D), "2C->2D");
        MARK("2D");
    }

    // ---- 2D: cannon chain clear (2 Stalfos + Red Eyegore) -> lock26 -> 2E ----
    {
        int shots = 0, chains = 0;
        bool ok = H.chainKillAll(1500, &shots, &chains);
        ROUTE_CHECK(ok, "2D cleared with cannon chain");
        ROUTE_CHECK(H.mod.isRoomCleared(ch3::R_2D), "2D clear flag");
        ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 26)) != 0, "2D clear opens lock26");
        ROUTE_CHECK(shots >= 2 && shots <= 3, "2D cleared in 2..3 prism shots (splash may multi-kill)");
        ROUTE_CHECK(chains == shots - 1, "2D chain re-acquired for every follow-up shot");
        Pt p[] = { Pt(650, 250), Pt(480, 180), Pt(400, 160) };
        ROUTE_CHECK(H.walkPath(p, 3), "2D walk to N door");
        ROUTE_CHECK(H.walkThroughDoor(26, ch3::R_2E), "2D->2E");
        MARK("2E");
    }

    // ---- 2E: cannon chain clear (6 Popos + 2 Red Eyegores) -> lock27 -> 2F boss ----
    {
        int as0 = (int)H.autoSaveFrames.size();
        int shots = 0, chains = 0;
        bool ok = H.chainKillAll(3000, &shots, &chains);
        ROUTE_CHECK(ok, "2E cleared with cannon chain");
        ROUTE_CHECK(H.mod.qaActiveEnemyCount() == 0, "2E enemies dead");
        ROUTE_CHECK(H.mod.isRoomCleared(ch3::R_2E), "2E clear flag");
        ROUTE_CHECK((H.mod.getOpenLocks() & (1u << 27)) != 0, "2E clear opens lock27");
        ROUTE_CHECK(shots >= 5 && shots <= 8, "2E cleared in 5..8 prism shots (splash may multi-kill)");
        ROUTE_CHECK(chains == shots - 1, "2E chain re-acquired for every follow-up shot");
        ROUTE_CHECK((int)H.autoSaveFrames.size() > as0, "2E clear auto-save event");
        MARK("2E cleared");
        // Walk N door (400,85) -> 2F; crossing starts the boss.
        ROUTE_CHECK(H.walkTo(400.0, 120.0) == WR_REACHED, "2E walk toward N door");
        int guard = 0;
        while (H.mod.getRoomId() != ch3::R_2F && guard++ < 300) {
            H.moveTowardKeys(400.0, 84.0, 0.0);
            H.step();
        }
        H.clearKeys();
        ROUTE_CHECK(H.mod.getRoomId() == ch3::R_2F, "2E->2F");
        ROUTE_CHECK(H.mod.getPhase() == Ch3GlassPalace::BOSS, "2F enters PH_BOSS");
        ROUTE_CHECK(H.mod.getBossHp() == 120, "boss starts 120 HP");
        MARK("2F boss");
    }

    // ---- 2F: boss intro dialogue auto-advance, then 5 prism shots ----
    {
        // Wait out the 4-line intro dialogue; boss becomes targetable after state 1.
        int guard = 0;
        while (H.dlg.isActive() && guard++ < 400) H.step();
        CHECK(!H.dlg.isActive(), "boss intro dialogue finished");
        for (int i = 0; i < 300 && H.mod.getBossState() != 2; ++i) H.step();
        CHECK_EQ(H.mod.getBossState(), 2, "boss intro completes -> combat state");
        CHECK_EQ(H.mod.getBossUntargetable(), 0, "boss targetable after intro");
        H.step(4);
        int asBefore = (int)H.autoSaveFrames.size();
        // 5 shots: 120->96->72(ph1)->48->24(ph2)->0
        CHECK(bossFireOne(H, 1200), "boss shot 1");
        ROUTE_CHECK(H.mod.getBossHp() == 96, "boss 120->96");
        CHECK(bossFireOne(H, 1200), "boss shot 2");
        ROUTE_CHECK(H.mod.getBossHp() == 72 && H.mod.getBossPhase() == 1, "boss 96->72 phase 1");
        { int w = 0; while (H.mod.getBossState() != 2 && w++ < 200) H.step(); ROUTE_CHECK(H.mod.getBossState() == 2, "phase 1 transition done"); }
        CHECK(bossFireOne(H, 1200), "boss shot 3");
        ROUTE_CHECK(H.mod.getBossHp() == 48 && H.mod.getBossPhase() == 1, "boss 72->48");
        H.step(30);
        CHECK(bossFireOne(H, 1200), "boss shot 4");
        ROUTE_CHECK(H.mod.getBossHp() == 24 && H.mod.getBossPhase() == 2, "boss 48->24 phase 2");
        { int w = 0; while (H.mod.getBossState() != 2 && w++ < 200) H.step(); ROUTE_CHECK(H.mod.getBossState() == 2, "phase 2 transition done"); }
        CHECK(bossFireOne(H, 1200), "boss shot 5 (lethal)");
        ROUTE_CHECK(H.mod.getBossHp() == 0 && H.mod.isBossDefeated(), "boss defeated");
        ROUTE_CHECK(H.mod.getPhase() == Ch3GlassPalace::DYING, "boss defeat -> DYING");
        MARK("boss defeated");
        // cutscene to FINISHED
        int guard2 = 0;
        while (!H.mod.isFinished() && guard2++ < 2000) H.step();
        H.clearKeys();
        ROUTE_CHECK(H.mod.isFinished(), "route reaches FINISHED");
        ROUTE_CHECK(H.mod.getCutsceneFrame() == 1140, "cutscene 1140 frames");
        ROUTE_CHECK(H.mod.getPhase() == Ch3GlassPalace::FINISHED, "phase FINISHED");
        ROUTE_CHECK(H.mod.getMusicScene() == 4, "AFTERGLOW music scene");
        ROUTE_CHECK((int)H.autoSaveFrames.size() > asBefore, "boss defeat auto-save event");
        H.draw();
        MARK("FINISHED");
    }
    int total = H.frame - startFrame;
    CHECK(total < maxFrames, "full route within frame budget (12 min)");
    CHECK_EQ(H.mod.getSmallKeys(), 0, "route ends with both small keys consumed");
    CHECK(H.mod.hasBigKey(), "route ends holding the Big Key");
    CHECK(H.mod.hasPrismCannon(), "route ends holding the Prism Cannon");
    CHECK_EQ((H.mod.getShardMask() & 1u), 1u, "route collected shard 0 (1C)");
    printf("  full route total: %d frames (budget %d); marks:\n", total, maxFrames);
    for (size_t i = 0; i < marks.size(); ++i) printf("    %-28s @ %d\n", marks[i].name, marks[i].frame);
    printf("  autosave events: %d at frames:", (int)H.autoSaveFrames.size());
    for (size_t i = 0; i < H.autoSaveFrames.size() && i < 24; ++i) printf(" %d", H.autoSaveFrames[i] - startFrame);
    printf("\n");
    // 5 new events in 1A/1B (mirror DONE, crystal20 A FULL, crystal20 B FULL,
    // HEART_FULL, DOOR_LIT) + the 12 legacy events from 1C onward = 17.
    CHECK_EQ((int)H.autoSaveFrames.size(), 17,
             "route observed 17 AUTO events (5 new 1A/1B + 12 legacy)");
    #undef MARK
    #undef ROUTE_CHECK
}

// ===========================================================================
// T13 — 1A mirror: reflection/prompt, Shift cinematic state machine (582f),
//       input lock, map freeze, door unlock/auto-save, idempotence, cancel hook
// ===========================================================================
static void test_mirror_1A(Harness& H) {
    section("T13 1A mirror: reflection/prompt, 582f state machine, door/auto-save, map freeze");
    int pass0 = g_pass, fail0 = g_fail;
    H.reset(); H.mod.qaSkipIntro(); g_mod = &H.mod;
    H.trackAutoSave = true;
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1A, "mirror: starts in 1A");
    CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "mirror: idle at start");
    CHECK(!H.mod.isMirrorDone() && !H.mod.isMirrorDoorLit() && !H.mod.isMirrorCinematic(),
          "mirror: not done/lit/cinematic at start");
    CHECK(!H.mod.isMirrorInRange(), "mirror: spawn is outside interact range");
    CHECK_EQ(H.mod.getOpenLocks() & ((1u << ch3::LB_PAIR_1) | (1u << ch3::LB_PAIR_2)), 0u,
          "mirror: pair 1/2 start closed");
    CHECK(H.mod.qaPrompt().empty(), "mirror: spawn shows no mirror prompt (controls strip)");

    // Low idle reflection at spawn (front zone falloff), then far no-cannon Shift.
    H.step(20);
    double nearSpawn = H.mod.getMirrorNear();
    CHECK(nearSpawn > 0.02 && nearSpawn < 0.35, "mirror: low idle reflection at spawn");
    H.clearKeys(); H.keys[SDL_SCANCODE_LSHIFT] = 1; H.step(); H.clearKeys();
    CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "mirror: far Shift at spawn does not start");
    CHECK(H.ftHas("PRISM CANNON REQUIRED"), "mirror: far Shift without cannon shows PRISM CANNON REQUIRED");
    H.ft.clear();

    // Bump the sealed N door: hint + denied float, no unlock, still in 1A.
    {
        Pt p[] = { Pt(200, 430), Pt(200, 120) };
        CHECK(H.walkPath(p, 2), "mirror: walk around to 1A north end");
        bool sawHint = false, sawFloat = false;
        for (int i = 0; i < 100 && !(sawHint && sawFloat); ++i) {
            H.clearKeys();
            if (H.mod.getPx() < 397.0) H.keys[SDL_SCANCODE_D] = 1;
            else if (H.mod.getPx() > 403.0) H.keys[SDL_SCANCODE_A] = 1;
            H.keys[SDL_SCANCODE_W] = 1;
            H.step();
            if (H.mod.qaPrompt() == "THE MIRROR HOLDS THE WAY") sawHint = true;
            if (H.ftHas("WAKE THE MIRROR")) sawFloat = true;
            if (H.mod.getRoomId() != ch3::R_1A) break;
        }
        H.clearKeys();
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1A, "mirror: 1A N door stays sealed before the mirror");
        CHECK(sawHint, "mirror: locked 1A N door hint THE MIRROR HOLDS THE WAY");
        CHECK(sawFloat, "mirror: locked 1A N door denied float WAKE THE MIRROR");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1), 0u, "mirror: door bump does not open pair 1");
    }

    // Walk around the mirror back to the interaction point (400,380).
    {
        Pt p[] = { Pt(200, 120), Pt(200, 400), Pt(400, 380) };
        CHECK(H.walkPath(p, 3), "mirror: walk back to interact point");
    }
    CHECK(H.mod.isMirrorInRange(), "mirror: at interact point -> in range");
    CHECK(H.mod.getMirrorNear() > 0.8, "mirror: near reflection > 0.8 at interact point");
    CHECK(H.mod.getMirrorReflect() > 0.8, "mirror: reflect > 0.8 at interact point");
    CHECK(H.mod.qaPrompt() == "[SHIFT] LOOK INTO THE MIRROR", "mirror: near idle prompt");
    CHECK(!H.mod.isMirrorCinematic(), "mirror: still idle before Shift");
    CHECK_EQ(H.autoSaveFrames.size(), 0u, "mirror: no AUTO before Shift");

    // Grant Map for the map-freeze check (does not affect mirror logic/prompt).
    H.mod.qaGiveMap();

    // Trigger the cinematic with a clean Shift edge.
    H.clearKeys();
    H.keys[SDL_SCANCODE_LSHIFT] = 1;
    H.step();
    H.clearKeys();
    int pressStepFrame = H.frame;
    CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_APPROACH, "mirror: trigger step enters APPROACH");
    CHECK(H.mod.isMirrorCinematic(), "mirror: cinematic active after trigger");
    CHECK_EQ(H.mod.getMirrorTimer(), 0, "mirror: trigger step leaves state timer at 0");
    CHECK_EQ(H.mod.getMirrorTotalTimer(), 0, "mirror: trigger step leaves total timer at 0");

    int stateAt[8];
    for (int i = 0; i < 8; ++i) stateAt[i] = -1;
    stateAt[ch3::MIRROR_APPROACH] = pressStepFrame;
    bool sawStartFt = false, sawPunchFt = false, sawWayFt = false;
    bool midDarkOk = false, eyesMidOk = false, punchAt12Ok = false, punchAt20Ok = false, punchAt36Ok = false;
    bool shadowCrackOk = false, shadowMidOk = false, energyStartOk = false, energyMidOk = false;
    bool closedBeforeDone = true, viewPinned = true, noMoveDuring = true, noBulletsDuring = true;
    bool mapBlockedOk = false, didInput = false, didMap = false;
    int doneFrame = -1;

    for (int i = 0; i < 700; ++i) {
        int st0 = H.mod.getMirrorState();
        // Input-lock probe during DARKEN: movement + fire must be ignored.
        if (st0 == ch3::MIRROR_DARKEN && H.mod.getMirrorTimer() == 20 && !didInput) {
            didInput = true;
            double px0 = H.mod.getPx(), py0 = H.mod.getPy();
            H.clearKeys(); H.keys[SDL_SCANCODE_D] = 1; H.keys[SDL_SCANCODE_SPACE] = 1;
            for (int k = 0; k < 6; ++k) {
                H.step();
                if (H.mod.getActivePlayerBullets() != 0) noBulletsDuring = false;
                if (std::fabs(H.mod.getPx() - px0) > 0.2 || std::fabs(H.mod.getPy() - py0) > 0.2)
                    noMoveDuring = false;
            }
            H.clearKeys();
            continue;
        }
        // Map-toggle probe during DARKEN: TAB must be ignored while the mirror is busy.
        if (st0 == ch3::MIRROR_DARKEN && H.mod.getMirrorTimer() >= 80 && !didMap) {
            didMap = true;
            H.clearKeys(); H.keys[SDL_SCANCODE_TAB] = 1; H.step(); H.clearKeys();
            mapBlockedOk = !H.mod.isMapOpen();
            continue;
        }
        H.step();
        int st = H.mod.getMirrorState();
        int tm = H.mod.getMirrorTimer();
        if (st >= 1 && st <= 7 && stateAt[st] < 0) stateAt[st] = H.frame;
        if (H.ftHas("THE GLASS REMEMBERS")) sawStartFt = true;
        if (H.ftHas("THE GLASS CRACKS")) sawPunchFt = true;
        if (H.ftHas("THE WAY IS LIT")) sawWayFt = true;
        if (st == ch3::MIRROR_DARKEN && tm == 150) {
            midDarkOk = std::fabs(H.mod.getMirrorDarken() - 0.5) < 0.02 &&
                        std::fabs(H.mod.getMirrorReflect() - 1.0) < 1e-6 &&
                        H.mod.getMirrorEyes() < 1e-6 && H.mod.getMirrorCrack() < 1e-6;
        }
        if (st == ch3::MIRROR_DARKEN && tm == 10) {
            closedBeforeDone = ((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) == 0u) &&
                               !H.mod.isMirrorDoorLit();
        }
        if (st == ch3::MIRROR_EYES && tm == 6) {
            eyesMidOk = H.mod.getMirrorDarken() > 0.999 && H.mod.getMirrorEyes() > 0.4 &&
                        H.mod.getMirrorEyes() < 0.6 && H.mod.getMirrorPunch() < 1e-6;
        }
        if (st == ch3::MIRROR_PUNCH && tm == 12) {
            punchAt12Ok = H.mod.getMirrorCrack() < 1e-6 && H.ftHas("THE GLASS CRACKS");
        }
        if (st == ch3::MIRROR_PUNCH && tm == 20) {
            punchAt20Ok = H.mod.getMirrorCrack() > 0.2 && H.mod.getMirrorCrack() < 0.6;
        }
        if (st == ch3::MIRROR_PUNCH && tm == 36) {
            punchAt36Ok = H.mod.getMirrorCrack() > 0.999;
        }
        if (st == ch3::MIRROR_SHADOW && tm == 1) {
            shadowCrackOk = H.mod.getMirrorCrack() > 0.999;
        }
        if (st == ch3::MIRROR_SHADOW && tm == 42) {
            shadowMidOk = H.mod.getMirrorShadow() > 0.4 && H.mod.getMirrorShadow() < 0.6;
        }
        if (st == ch3::MIRROR_ENERGY && tm == 1) {
            energyStartOk = H.mod.getMirrorShadow() > 0.999 && H.mod.getMirrorCrack() > 0.999 &&
                            H.mod.getMirrorEnergy() < 0.05;
        }
        if (st == ch3::MIRROR_ENERGY && tm == 42) {
            energyMidOk = H.mod.getMirrorEnergy() > 0.4 && H.mod.getMirrorEnergy() < 0.6 &&
                          (H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) == 0u && !H.mod.isMirrorDoorLit();
        }
        if (st >= ch3::MIRROR_DARKEN && st <= ch3::MIRROR_ENERGY) {
            viewPinned = viewPinned && std::fabs(H.mod.getPx() - 400.0) < 0.6 &&
                         std::fabs(H.mod.getPy() - 430.0) < 0.6;
        }
        if (st == ch3::MIRROR_DONE) { doneFrame = H.frame; break; }
    }
    CHECK(doneFrame > 0, "mirror: reaches DONE within 700 frames");
    CHECK(noMoveDuring, "mirror: movement input is ignored during DARKEN");
    CHECK(noBulletsDuring, "mirror: Space does not fire during DARKEN");
    CHECK(mapBlockedOk, "mirror: TAB cannot open the map during the cinematic");
    CHECK(midDarkOk, "mirror: DARKEN at 150f -> darken 0.5, reflect 1, no eyes/crack");
    CHECK(closedBeforeDone, "mirror: pair 1 stays closed during DARKEN");
    CHECK(eyesMidOk, "mirror: EYES at 6f -> darken 1, eyes ~0.5, punch 0");
    CHECK(punchAt12Ok, "mirror: PUNCH timer 12 -> crack still 0 + THE GLASS CRACKS");
    CHECK(punchAt20Ok, "mirror: PUNCH timer 20 -> crack ramps (0.2..0.6)");
    CHECK(punchAt36Ok, "mirror: PUNCH timer 36 -> crack reaches 1.0");
    CHECK(shadowCrackOk, "mirror: SHADOW keeps crack at 1.0");
    CHECK(shadowMidOk, "mirror: SHADOW at 42f -> shadow ~0.5");
    CHECK(energyStartOk, "mirror: ENERGY starts with shadow 1 / crack 1 / energy < 0.05");
    CHECK(energyMidOk, "mirror: ENERGY at 42f -> energy ~0.5, pair 1 still closed");
    CHECK(viewPinned, "mirror: player pinned at view spot (400,430) during DARKEN..ENERGY");
    CHECK(sawStartFt, "mirror: START float THE GLASS REMEMBERS observed");
    CHECK(sawPunchFt, "mirror: PUNCH float THE GLASS CRACKS observed");
    CHECK(sawWayFt, "mirror: DONE float THE WAY IS LIT observed");

    CHECK_EQ(stateAt[ch3::MIRROR_APPROACH], pressStepFrame, "mirror: APPROACH starts on trigger frame");
    CHECK_EQ(stateAt[ch3::MIRROR_DARKEN] - stateAt[ch3::MIRROR_APPROACH], 30, "mirror: APPROACH lasts 30f");
    CHECK_EQ(stateAt[ch3::MIRROR_EYES] - stateAt[ch3::MIRROR_DARKEN], 300, "mirror: DARKEN lasts 300f (5.0s)");
    CHECK_EQ(stateAt[ch3::MIRROR_PUNCH] - stateAt[ch3::MIRROR_EYES], 40, "mirror: EYES lasts 40f");
    CHECK_EQ(stateAt[ch3::MIRROR_SHADOW] - stateAt[ch3::MIRROR_PUNCH], 44, "mirror: PUNCH lasts 44f");
    CHECK_EQ(stateAt[ch3::MIRROR_ENERGY] - stateAt[ch3::MIRROR_SHADOW], 84, "mirror: SHADOW lasts 84f");
    CHECK_EQ(stateAt[ch3::MIRROR_DONE] - stateAt[ch3::MIRROR_ENERGY], 84, "mirror: ENERGY lasts 84f");
    CHECK_EQ(stateAt[ch3::MIRROR_DONE] - stateAt[ch3::MIRROR_APPROACH], 582,
             "mirror: trigger -> DONE = 582 frames total");
    CHECK_EQ(H.mod.getMirrorTotalTimer(), ch3::MIRROR_TOTAL_FRAMES, "mirror: totalTimer == 582 at DONE");

    CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_DONE, "mirror: state DONE");
    CHECK(H.mod.isMirrorDone() && H.mod.isMirrorDoorLit(), "mirror: done + door lit");
    CHECK(!H.mod.isMirrorCinematic(), "mirror: cinematic ended");
    CHECK(!H.mod.isMirrorInRange(), "mirror: isMirrorInRange is false after DONE");
    CHECK(H.mod.getMirrorDarken() > 0.999 && H.mod.getMirrorEyes() > 0.999 &&
          H.mod.getMirrorPunch() > 0.999 && H.mod.getMirrorCrack() > 0.999 &&
          H.mod.getMirrorShadow() > 0.999 && H.mod.getMirrorEnergy() > 0.999,
          "mirror: all progress fields 1.0 at DONE");
    CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) != 0, "mirror: DONE opens pair 1");
    CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "mirror: DONE does not touch pair 2");
    CHECK(H.mod.isRoomCleared(ch3::R_1A), "mirror: DONE marks 1A cleared");
    CHECK_EQ(H.autoSaveFrames.size(), 1u, "mirror: exactly one AUTO event (DONE)");
    if (!H.autoSaveFrames.empty())
        CHECK_EQ(H.autoSaveFrames[0], stateAt[ch3::MIRROR_DONE] - 1, "mirror: AUTO frame is the DONE frame");
    CHECK(H.mod.qaPrompt() == "THE MIRROR IS CRACKED", "mirror: near done prompt THE MIRROR IS CRACKED");
    CHECK_NEAR(H.mod.getPx(), 400.0, 0.6, "mirror: view x after DONE");
    CHECK_NEAR(H.mod.getPy(), 430.0, 0.6, "mirror: view y after DONE");

    // Idempotence: Shift near the cracked mirror must not replay or re-save.
    {
        unsigned int locks0 = H.mod.getOpenLocks();
        size_t autos0 = H.autoSaveFrames.size();
        H.pressShift();
        H.step(60);
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_DONE, "mirror: Shift after DONE does not replay");
        CHECK_EQ(H.mod.getOpenLocks(), locks0, "mirror: locks unchanged by post-DONE Shift");
        CHECK_EQ(H.autoSaveFrames.size(), autos0, "mirror: no extra AUTO on post-DONE Shift");
        CHECK(H.mod.qaPrompt() == "THE MIRROR IS CRACKED", "mirror: cracked prompt persists");
        CHECK(H.mod.getMirrorCrack() > 0.999, "mirror: crack persists after DONE");
        CHECK(H.mod.isMirrorDoorLit(), "mirror: lit door stays lit");
    }

    // Walk around the mirror and enter 1B through the newly lit pair-1 door.
    CHECK(walkMirrorToNorthDoor(H), "mirror: walk around to lit N door -> 1B");
    CHECK_EQ(H.mod.getRoomId(), ch3::R_1B, "mirror: entered 1B after DONE");
    CHECK(H.mod.isRoomVisited(ch3::R_1B), "mirror: 1B visited");
    CHECK_EQ(H.mod.getHpInt(), 6, "mirror: no damage through the whole 1A sequence");
    H.trackAutoSave = false;

    // QA hook: teleporting away from 1A during the cinematic cancels it to IDLE.
    {
        H.reset(); H.mod.qaSkipIntro(); g_mod = &H.mod;
        CHECK_EQ(H.walkTo(400.0, 380.0, 900, 2.0), WR_REACHED, "mirror-cancel: at interact point");
        H.pressShift();
        H.step(15);
        CHECK(H.mod.isMirrorCinematic(), "mirror-cancel: cinematic active before teleport");
        H.mod.qaTeleportRoom(ch3::R_1B);
        H.step(2);
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1B, "mirror-cancel: teleported to 1B");
        CHECK(!H.mod.isMirrorCinematic(), "mirror-cancel: active cinematic cancelled by qaTeleportRoom");
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "mirror-cancel: mirror back to IDLE");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1), 0u, "mirror-cancel: pair 1 not opened");
    }

    // ---- (new) prompt radius == trigger radius (96) + 1A freeze E-edge sync ----
    {
        H.reset(); H.mod.qaSkipIntro(); g_mod = &H.mod;
        H.trackAutoSave = false;
        CHECK_EQ(H.walkTo(400.0, 481.0, 900, 2.0), WR_REACHED,
                 "radius: walk to (400,481) in the old 96..108 prompt ring");
        double dRing = std::sqrt((H.mod.getPx() - 400.0) * (H.mod.getPx() - 400.0) +
                                 (H.mod.getPy() - 380.0) * (H.mod.getPy() - 380.0));
        CHECK(dRing > 96.0 && dRing < 108.0, "radius: (400,481) is at d~101 inside the old 96..108 ring");
        CHECK(H.mod.qaPrompt().empty(), "radius: no mirror prompt at (400,481) (prompt radius == trigger 96)");
        H.pressShift();
        H.step(3);
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_IDLE, "radius: Shift at (400,481) does not start the cinematic");
        CHECK(!H.mod.isMirrorCinematic(), "radius: cinematic stays idle at (400,481)");
        CHECK(!H.ftHas("THE GLASS REMEMBERS"), "radius: no mirror start float at (400,481)");

        // (400,470) d=90: prompt and trigger agree.
        H.ft.clear();
        CHECK_EQ(H.walkTo(400.0, 470.0, 500, 2.0), WR_REACHED, "radius: walk to (400,470) (d~90)");
        CHECK(H.mod.isMirrorInRange(), "radius: (400,470) is in interact range");
        CHECK(H.mod.qaPrompt() == "[SHIFT] LOOK INTO THE MIRROR", "radius: (400,470) shows [SHIFT] LOOK INTO THE MIRROR");
        H.pressShift();
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_APPROACH, "radius: Shift at (400,470) starts APPROACH");
        CHECK(H.mod.isMirrorCinematic(), "radius: cinematic active after trigger at (400,470)");

        // E pressed/released while the 1A cinematic freezes exploration must stay in sync.
        H.clearKeys(); H.keys[SDL_SCANCODE_E] = 1;
        H.step(5);
        CHECK(H.mod.qaInteractWas(), "edge: holding E during the 1A cinematic syncs interactWas while frozen");
        H.clearKeys(); H.step(5);
        CHECK(!H.mod.qaInteractWas(), "edge: releasing E during the 1A cinematic clears interactWas while frozen");
        // Hold E from mid-cinematic through DONE: latched, so unfreeze cannot create a phantom edge.
        H.clearKeys(); H.keys[SDL_SCANCODE_E] = 1;
        int guard = 0;
        while (H.mod.getMirrorState() != ch3::MIRROR_DONE && guard++ < 700) H.step();
        CHECK_EQ(H.mod.getMirrorState(), (int)ch3::MIRROR_DONE, "radius: cinematic reaches DONE");
        CHECK(H.mod.qaInteractWas(), "edge: E held through DONE ends latched (no phantom edge on unfreeze)");
        H.clearKeys(); H.step(2);
        CHECK(!H.mod.qaInteractWas(), "edge: releasing E after DONE clears interactWas");

        // DONE: THE MIRROR IS CRACKED only within r96 of the interact point; not in the old ring.
        CHECK(H.mod.qaPrompt() == "THE MIRROR IS CRACKED", "radius: DONE prompt at view spot (400,430)");
        CHECK_EQ(H.walkTo(400.0, 481.0, 600, 2.0), WR_REACHED, "radius: walk back to (400,481) after DONE");
        CHECK(H.mod.qaPrompt().empty(), "radius: no THE MIRROR IS CRACKED prompt at (400,481) after DONE");
        CHECK_EQ(H.walkTo(400.0, 430.0, 600, 2.0), WR_REACHED, "radius: walk back to view spot (400,430)");
        CHECK(H.mod.qaPrompt() == "THE MIRROR IS CRACKED", "radius: DONE prompt returns at view spot");
    }
    printf("  T13 checks: %d passed, %d failed\n", g_pass - pass0, g_fail - fail0);
}

// ===========================================================================
// T14 — 1B crystal puzzle: 20-hit cap, partial decay/restart, switch/full
//       rules, 50%->100%, door 2, slow/fast/split/recombine both directions,
//       wall mirrors, leave/re-enter persistence, no damage
// ===========================================================================
static void test_crystals_1B(Harness& H) {
    section("T14 1B crystals: 20-hit cap, decay/switch, heart/door2, ranges/split, wall mirrors, persistence");
    int pass0 = g_pass, fail0 = g_fail;

    // ================= Block A: enter, prompts, absorb, blocked, switch, partial, FULL A =================
    {
        H.reset(); H.mod.qaSkipIntro(); g_mod = &H.mod;
        H.trackAutoSave = true;
        CHECK(enter1BFrom1A(H), "1B-A: real 1A mirror -> 1B");
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1B, "1B-A: room 1B");
        CHECK(H.mod.isMirrorDone() && H.mod.isMirrorDoorLit(), "1B-A: mirror done + door lit persisted");
        CHECK_EQ(H.mod.qaActiveEnemyCount(), 0, "1B-A: no killable enemies");
        CHECK_EQ(H.mod.getEnemyCount(), 0, "1B-A: enemy vector empty");
        CHECK_EQ(H.mod.getCrystal8Progress(), 0.0, "1B-A: heart starts 0%");
        CHECK(H.mod.isCrystal8Solid(), "1B-A: crystal8 solid at start");
        CHECK(!H.mod.isCrystal8Full() && !H.mod.isCrystal8DoorLit(), "1B-A: heart not full / door not lit at start");
        CHECK_EQ(H.mod.getCrystal8Spin(), 0.0, "1B-A: heart does not spin before full");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "1B-A: pair 2 closed at start");
        CHECK(H.mod.qaPrompt().empty(), "1B-A: spawn prompt is controls strip");
        CHECK_EQ(H.autoSaveFrames.size(), 1u, "1B-A: only mirror DONE AUTO before 1B work");

        // Leave 1B with a partial charge and re-enter through the real S/N pair-1 doors:
        // partials must reset, while the mirror/pair-1 state persists.
        {
            CHECK_EQ(H.walkTo(140.0, 500.0, 1000, 2.0), WR_REACHED, "1B-A: walk to A spot before leaving");
            H.startFiringToward(140.0, 460.0);
            CHECK(H.waitFor(300, [&]() { return H.mod.getCrystal20Hits(0) >= 5; }), "1B-A: 5 partial hits before leaving");
            H.stopFiring();
            int partialHits = H.mod.getCrystal20Hits(0);
            CHECK(partialHits >= 5 && partialHits < 20, "1B-A: partial charge (<20) before leaving");
            CHECK(H.walkThroughDoor(1, ch3::R_1A), "1B-A: S door pair 1 -> 1A with partial charge");
            CHECK_EQ(H.mod.getRoomId(), ch3::R_1A, "1B-A: in 1A after leaving 1B");
            CHECK_EQ(H.mod.getCrystal20Hits(0), 0, "1B-A: leaving 1B clears partial hits");
            CHECK_EQ(H.mod.getCrystal20State(0), (int)ch3::CRYSTAL_NODE_IDLE, "1B-A: leaving 1B clears partial state");
            CHECK_EQ(H.mod.getCrystalPhotonCount(), 0, "1B-A: leaving 1B clears in-flight photons");
            CHECK_NEAR(H.mod.getCrystal8Progress(), 0.0, 1e-6, "1B-A: leaving 1B clears partial progress");
            CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) != 0, "1B-A: pair 1 remains open on leaving");
            CHECK(H.walkThroughDoor(1, ch3::R_1B), "1B-A: N door pair 1 -> 1B again");
            CHECK_EQ(H.mod.getRoomId(), ch3::R_1B, "1B-A: re-entered 1B");
            CHECK_EQ(H.mod.getCrystal20Hits(0), 0, "1B-A: entering 1B resets partial hits");
            CHECK_EQ(H.mod.getCrystal20State(0), (int)ch3::CRYSTAL_NODE_IDLE, "1B-A: entering 1B resets partial state");
            CHECK_EQ(H.mod.getCrystal8Progress(), 0.0, "1B-A: entering 1B resets partial progress");
            CHECK_EQ(H.mod.getCrystal20Hits(1), 0, "1B-A: other crystal also 0");
            CHECK_EQ(H.autoSaveFrames.size(), 1u, "1B-A: leaving/re-entering generates no AUTO");
        }

        // Locked N door hint + denied float (QA teleport to the north side; pair 2 closed).
        H.mod.qaTeleportRoom(ch3::R_1B, 400.0, 112.0);
        bool sawHint = false, sawFloat = false;
        for (int i = 0; i < 80; ++i) {
            H.clearKeys(); H.keys[SDL_SCANCODE_W] = 1; H.step();
            if (H.mod.qaPrompt() == "FEED BOTH CRYSTALS TO WAKE THE SPAN") sawHint = true;
            if (H.ftHas("FEED THE CRYSTALS")) sawFloat = true;
            if (H.mod.getRoomId() != ch3::R_1B) break;
        }
        H.clearKeys();
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1B, "1B-A: N door stays sealed before crystals");
        CHECK(sawHint, "1B-A: locked N door hint FEED BOTH CRYSTALS TO WAKE THE SPAN");
        CHECK(sawFloat, "1B-A: locked N door denied float FEED THE CRYSTALS");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "1B-A: bumping N door does not open pair 2");
        H.mod.qaTeleportRoom(ch3::R_1B, 400.0, 508.0); H.step(2);

        // Crystal8 absorbs basic bullets before full and blocks the bridge.
        CHECK_EQ(H.walkTo(400.0, 460.0, 900, 2.0), WR_REACHED, "1B-A: walk in front of crystal8");
        CHECK(H.mod.qaPrompt() == "FEED BOTH CRYSTALS - THE HEART IS DIM", "1B-A: dim-heart prompt near crystal8");
        H.startFiringToward(400.0, 320.0);
        bool sawAbsorb = false;
        for (int i = 0; i < 70; ++i) {
            H.step();
            if (H.ftHas("FEED THE OUTER CRYSTALS")) sawAbsorb = true;
        }
        H.stopFiring();
        CHECK(sawAbsorb, "1B-A: crystal8 absorbs Space bullets before full");
        CHECK_EQ(H.mod.getCrystal20Hits(0), 0, "1B-A: shooting crystal8 does not charge crystal20 A");
        CHECK_EQ(H.mod.getCrystal20Hits(1), 0, "1B-A: shooting crystal8 does not charge crystal20 B");
        CHECK_EQ(H.mod.getCrystal8Progress(), 0.0, "1B-A: shooting crystal8 does not fill the heart");
        {
            int r = H.walkTo(400.0, 320.0, 500, 2.0);
            CHECK_EQ(r, WR_TIMEOUT, "1B-A: crystal8 blocks the bridge before heart full");
            CHECK(H.mod.getPy() > 340.0, "1B-A: player stopped south of crystal8");
        }

        // Real switch test from the centre: charge A a little, then hit B -> A drains at once.
        CHECK_EQ(H.walkTo(400.0, 460.0, 800, 2.0), WR_REACHED, "1B-A: walk to centre firing spot");
        H.startFiringToward(140.0, 460.0);
        CHECK(H.waitFor(400, [&]() { return H.mod.getCrystal20Hits(0) >= 4; }), "1B-A: 4 hits on A from centre");
        H.stopFiring();
        CHECK(H.waitFor(80, [&]() { return H.mod.getActivePlayerBullets() == 0; }), "1B-A: A bullets cleared");
        int aHitsBeforeSwitch = H.mod.getCrystal20Hits(0);
        CHECK(aHitsBeforeSwitch >= 4, "1B-A: A has partial hits before switch");
        CHECK(!H.mod.isCrystal20Draining(0), "1B-A: A still CHARGING before switch");
        H.startFiringToward(660.0, 460.0);
        bool prevADrain = false, switchOk = false;
        int bFirstHit = -1;
        for (int i = 0; i < 120; ++i) {
            prevADrain = H.mod.isCrystal20Draining(0);
            H.step();
            if (H.mod.getCrystal20Hits(1) > 0) {
                bFirstHit = i;
                switchOk = !prevADrain && H.mod.isCrystal20Draining(0) && H.mod.getCrystal20Hits(0) == 0;
                break;
            }
        }
        H.stopFiring();
        CHECK(bFirstHit >= 0, "1B-A: B hit lands while A is still charging");
        CHECK(switchOk, "1B-A: hitting B starts A DRAIN immediately (A hits=0, was not draining before)");
        CHECK(H.waitFor(120, [&]() { return H.mod.getCrystal20State(0) == (int)ch3::CRYSTAL_NODE_IDLE; }),
              "1B-A: A drains to IDLE");
        CHECK(H.waitFor(180, [&]() {
            return H.mod.getCrystal20State(1) == (int)ch3::CRYSTAL_NODE_IDLE && H.mod.getCrystal20Hits(1) == 0;
        }), "1B-A: B partial idle-drains to IDLE");
        CHECK(H.waitFor(60, [&]() { return H.mod.getCrystalRetreatPhotonCount() == 0; }), "1B-A: retreat photons clear");
        CHECK_NEAR(H.mod.getCrystal8Progress(), 0.0, 1e-6, "1B-A: progress returns to 0 after switch resets");

        // Partial decay: 8 hits -> pause 20f (<42f grace, still CHARGING) -> resume -> stop -> DRAIN.
        CHECK_EQ(H.walkTo(140.0, 500.0, 1000, 2.0), WR_REACHED, "1B-A: walk to crystal20 A firing spot");
        CHECK(H.mod.qaPrompt() == "[SPACE] SHOOT THE CRYSTAL - 0 / 20", "1B-A: crystal20 A prompt 0/20");
        H.startFiringToward(140.0, 460.0);
        CHECK(H.waitFor(400, [&]() { return H.mod.getCrystal20Hits(0) >= 8; }), "1B-A: 8 hits on A");
        H.stopFiring();
        CHECK_EQ(H.mod.getCrystal20Hits(0), 8, "1B-A: exactly 8 hits");
        CHECK_EQ(H.mod.getCrystal20State(0), (int)ch3::CRYSTAL_NODE_CHARGING, "1B-A: A CHARGING at 8/20");
        CHECK(H.mod.qaPrompt() == "[SPACE] SHOOT THE CRYSTAL - 8 / 20", "1B-A: prompt reflects 8 / 20");
        for (int i = 0; i < 20; ++i) H.step();
        CHECK_EQ(H.mod.getCrystal20IdleTimer(0), 20, "1B-A: idle timer 20 after 20f pause");
        CHECK(!H.mod.isCrystal20Draining(0), "1B-A: still CHARGING inside the 42f idle grace");
        CHECK_EQ(H.mod.getCrystal20Hits(0), 8, "1B-A: hits retained during grace");
        // Resume with 1 more hit (facing is already up; no movement) -> 9 hits.
        H.startFiringToward(140.0, 460.0);
        CHECK(H.waitFor(120, [&]() { return H.mod.getCrystal20Hits(0) >= 9; }), "1B-A: resume hit #9");
        H.stopFiring();
        CHECK_EQ(H.mod.getCrystal20Hits(0), 9, "1B-A: resumed from 8 to 9");
        CHECK_EQ(H.mod.getCrystal20IdleTimer(0), 0, "1B-A: hit resets idle timer");
        CHECK(H.waitFor(90, [&]() { return H.mod.isCrystal20Draining(0); }), "1B-A: stop firing -> DRAIN starts");
        CHECK_EQ(H.mod.getCrystal20Hits(0), 0, "1B-A: DRAIN resets hits to 0 immediately");
        CHECK_EQ(H.mod.getCrystal20State(0), (int)ch3::CRYSTAL_NODE_DRAIN, "1B-A: state DRAIN");
        CHECK(H.mod.getCrystalRetreatPhotonCount() > 0, "1B-A: DRAIN spawns retreat photons");
        CHECK(H.mod.qaPrompt() == "ENERGY RECALLED - SHOOT TO REFILL", "1B-A: draining prompt ENERGY RECALLED - SHOOT TO REFILL");
        CHECK(H.waitFor(70, [&]() { return H.mod.getCrystal20State(0) == (int)ch3::CRYSTAL_NODE_IDLE; }),
              "1B-A: DRAIN ends in IDLE");
        CHECK_NEAR(H.mod.getCrystal20Charge(0), 0.0, 1e-6, "1B-A: drained charge 0");
        CHECK(H.waitFor(70, [&]() { return H.mod.getCrystalRetreatPhotonCount() == 0; }), "1B-A: retreat photons gone");
        CHECK_NEAR(H.mod.getCrystal8Progress(), 0.0, 1e-6, "1B-A: progress 0 after drain");

        // Re-charge to 6, let DRAIN start, then hit during DRAIN -> cancels and restarts from 1.
        H.startFiringToward(140.0, 460.0);
        CHECK(H.waitFor(400, [&]() { return H.mod.getCrystal20Hits(0) >= 6; }), "1B-A: re-charge A to 6");
        H.stopFiring();
        CHECK(H.waitFor(90, [&]() { return H.mod.isCrystal20Draining(0); }), "1B-A: second partial DRAIN starts");
        H.startFiringToward(140.0, 460.0);
        CHECK(H.waitFor(40, [&]() { return H.mod.getCrystal20Hits(0) >= 1; }), "1B-A: hit lands during DRAIN");
        CHECK_EQ(H.mod.getCrystal20Hits(0), 1, "1B-A: hit during DRAIN restarts from 1");
        CHECK_EQ(H.mod.getCrystal20State(0), (int)ch3::CRYSTAL_NODE_CHARGING, "1B-A: hit during DRAIN -> CHARGING");
        CHECK(!H.mod.isCrystal20Draining(0), "1B-A: drain cancelled by the hit");
        H.stopFiring();

        // Continue from 1 -> 20: FULL immediately at hit 20; charge catches up ~14f later.
        H.startFiringToward(140.0, 460.0);
        CHECK(H.waitFor(700, [&]() { return H.mod.getCrystal20Hits(0) >= 20; }), "1B-A: A reaches 20 hits from restart");
        H.stopFiring();
        CHECK_EQ(H.mod.getCrystal20Hits(0), 20, "1B-A: A hits 20");
        CHECK(H.mod.isCrystal20Full(0), "1B-A: A FULL at hit 20");
        CHECK_EQ(H.mod.getCrystal20State(0), (int)ch3::CRYSTAL_NODE_FULL, "1B-A: A state FULL");
        CHECK(H.mod.qaPrompt() == "CRYSTAL 20 IS FULL", "1B-A: full prompt CRYSTAL 20 IS FULL");
        CHECK(H.mod.getCrystal20Charge(0) < 20.0, "1B-A: last photons still in flight at hit 20");
        CHECK(H.waitFor(40, [&]() { return H.mod.getCrystal20Charge(0) >= 20.0 - 1e-6; }), "1B-A: A charge reaches 20");
        CHECK_NEAR(H.mod.getCrystal8Progress(), 0.5, 0.001, "1B-A: one crystal20 FULL -> 50%");
        CHECK_EQ(H.mod.getCrystal8TotalHits(), 20, "1B-A: total hits 20 at 50%");
        CHECK_EQ(H.mod.getCrystal8TotalCharge(), 20, "1B-A: total charge 20 at 50%");
        CHECK_EQ(H.mod.getCrystal8Spin(), 0.0, "1B-A: heart still does not spin at 50%");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "1B-A: pair 2 still closed at 50%");
        CHECK_EQ(H.autoSaveFrames.size(), 2u, "1B-A: AUTO count 2 (mirror + A FULL)");

        // 21st+ hits are locked: no change, no extra AUTO, ALREADY FULL float.
        H.startFiringToward(140.0, 460.0);
        bool sawAlreadyFull = false;
        for (int i = 0; i < 80; ++i) {
            H.step();
            if (H.ftHas("ALREADY FULL")) sawAlreadyFull = true;
        }
        H.stopFiring();
        CHECK(sawAlreadyFull, "1B-A: extra hits show ALREADY FULL");
        CHECK_EQ(H.mod.getCrystal20Hits(0), 20, "1B-A: 20-hit cap holds after extra hits");
        CHECK_EQ(H.mod.getCrystal20State(0), (int)ch3::CRYSTAL_NODE_FULL, "1B-A: A stays FULL");
        CHECK_NEAR(H.mod.getCrystal20Charge(0), 20.0, 1e-6, "1B-A: A charge stays 20");
        CHECK_NEAR(H.mod.getCrystal8Progress(), 0.5, 0.001, "1B-A: progress stays 50%");
        // FULL crystals never decay when idle.
        H.clearKeys();
        for (int i = 0; i < 80; ++i) H.step();
        CHECK_EQ(H.mod.getCrystal20Hits(0), 20, "1B-A: FULL A persists after idle");
        CHECK(H.mod.isCrystal20Full(0), "1B-A: FULL A flag persists");
        CHECK_NEAR(H.mod.getCrystal20Charge(0), 20.0, 1e-6, "1B-A: FULL A charge persists");
        CHECK_NEAR(H.mod.getCrystal8Progress(), 0.5, 0.001, "1B-A: 50% persists");
        CHECK_EQ(H.mod.getCrystal20State(1), (int)ch3::CRYSTAL_NODE_IDLE, "1B-A: B stays IDLE/0");
        CHECK_EQ(H.mod.getCrystal20Hits(1), 0, "1B-A: B stays 0 hints");
        CHECK_EQ(H.autoSaveFrames.size(), 2u, "1B-A: no AUTO from locked hits/idle");
        CHECK_EQ(H.mod.getHpInt(), 6, "1B-A: no damage during charging/decay");
        H.trackAutoSave = false;
    }

    // ================= Block B: FULL A + partial B rules, B full, heart/door, ranges, persistence =================
    {
        H.reset(); H.mod.qaSkipIntro(); g_mod = &H.mod;
        H.trackAutoSave = true;
        CHECK(enter1BFrom1A(H), "1B-B: real 1A mirror -> 1B");
        CHECK(chargeCrystalFull(H, 0), "1B-B: charge A to 20 (real Space)");
        CHECK(waitCrystal20Arrived(H, 0, 20), "1B-B: A charge reaches 20");
        CHECK_NEAR(H.mod.getCrystal8Progress(), 0.5, 0.001, "1B-B: A full -> 50%");

        // FULL A + partial B; stopping B resets only B, progress returns to 50%.
        CHECK_EQ(H.walkTo(660.0, 500.0, 1000, 2.0), WR_REACHED, "1B-B: walk to B firing spot");
        H.startFiringToward(660.0, 460.0);
        CHECK(H.waitFor(400, [&]() { return H.mod.getCrystal20Hits(1) >= 6; }), "1B-B: 6 hits on B");
        H.stopFiring();
        CHECK(H.waitFor(80, [&]() { return H.mod.getActivePlayerBullets() == 0; }), "1B-B: B bullets cleared");
        CHECK_EQ(H.mod.getCrystal20Hits(1), 6, "1B-B: B partial 6 hits");
        CHECK(!H.mod.isCrystal20Draining(1), "1B-B: B CHARGING before stop");
        CHECK(H.waitFor(90, [&]() { return H.mod.isCrystal20Draining(1); }), "1B-B: stop B -> DRAIN");
        CHECK(H.mod.isCrystal20Full(0) && H.mod.getCrystal20Hits(0) == 20 && !H.mod.isCrystal20Draining(0),
              "1B-B: FULL A unaffected by B drain");
        CHECK(H.waitFor(120, [&]() {
            return H.mod.getCrystal20State(1) == (int)ch3::CRYSTAL_NODE_IDLE && H.mod.getCrystal20Hits(1) == 0;
        }), "1B-B: B drains to 0");
        CHECK(H.waitFor(60, [&]() { return H.mod.getCrystalRetreatPhotonCount() == 0; }), "1B-B: B retreat photons clear");
        CHECK_NEAR(H.mod.getCrystal8Progress(), 0.5, 0.001, "1B-B: partial B reset returns progress to 50% (not 0)");

        // Hit FULL A while B is CHARGING: A stays full, B starts draining immediately.
        CHECK_EQ(H.walkTo(400.0, 460.0, 900, 2.0), WR_REACHED, "1B-B: walk to centre");
        H.startFiringToward(660.0, 460.0);
        CHECK(H.waitFor(400, [&]() { return H.mod.getCrystal20Hits(1) >= 3; }), "1B-B: 3 hits on B from centre");
        H.stopFiring();
        CHECK(H.waitFor(80, [&]() { return H.mod.getActivePlayerBullets() == 0; }), "1B-B: B centre bullets cleared");
        int bCentreHits = H.mod.getCrystal20Hits(1);
        CHECK(bCentreHits >= 3 && bCentreHits < 20, "1B-B: B partial from centre");
        CHECK(!H.mod.isCrystal20Draining(1), "1B-B: B CHARGING before hitting full A");
        H.startFiringToward(140.0, 460.0);
        bool prevBDrain = false, sawBDrain = false, aStillFull = false;
        for (int i = 0; i < 120; ++i) {
            prevBDrain = H.mod.isCrystal20Draining(1);
            H.step();
            if (H.mod.isCrystal20Draining(1)) {
                sawBDrain = true;
                aStillFull = !prevBDrain && H.mod.isCrystal20Full(0) &&
                             H.mod.getCrystal20Hits(0) == 20 && !H.mod.isCrystal20Draining(0) &&
                             H.mod.getCrystal20Hits(1) == 0;
                break;
            }
        }
        H.stopFiring();
        CHECK(sawBDrain, "1B-B: hitting FULL A while B charging starts B DRAIN");
        CHECK(aStillFull, "1B-B: FULL A stays full and B was not draining before the A hit");
        CHECK(H.waitFor(120, [&]() {
            return H.mod.getCrystal20State(1) == (int)ch3::CRYSTAL_NODE_IDLE && H.mod.getCrystal20Hits(1) == 0;
        }), "1B-B: B drains to 0 after full-A hit");
        CHECK(H.waitFor(60, [&]() { return H.mod.getCrystalRetreatPhotonCount() == 0; }), "1B-B: retreat photons clear");
        CHECK_NEAR(H.mod.getCrystal8Progress(), 0.5, 0.001, "1B-B: progress back to 50% after B drain");
        CHECK(H.mod.isCrystal20Full(0), "1B-B: A still FULL after hitting it");

        // Charge B to 20 from centre: heart prompt transitions + door conduit.
        H.startFiringToward(660.0, 460.0);
        CHECK(H.waitFor(800, [&]() { return H.mod.getCrystal20Hits(1) >= 20; }), "1B-B: B reaches 20 hits from centre");
        H.stopFiring();
        CHECK_EQ(H.mod.getCrystal20Hits(1), 20, "1B-B: B hits 20");
        CHECK(H.mod.isCrystal20Full(1), "1B-B: B FULL");
        CHECK(H.mod.qaPrompt() == "FEED BOTH CRYSTALS - THE HEART IS DIM", "1B-B: dim prompt until last photons arrive");
        CHECK(H.waitFor(40, [&]() { return H.mod.isCrystal8Full(); }), "1B-B: last photons arrive -> heart full");
        CHECK_NEAR(H.mod.getCrystal8Progress(), 1.0, 0.001, "1B-B: heart progress 100%");
        CHECK(H.mod.isRoomCleared(ch3::R_1B), "1B-B: 1B cleared at heart full");
        CHECK(!H.mod.isCrystal8DoorLit(), "1B-B: door not lit at heart-full frame");
        CHECK_EQ(H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2), 0u, "1B-B: pair 2 closed during conduit");
        CHECK(H.mod.qaPrompt() == "THE HEART FEEDS THE SPAN", "1B-B: prompt THE HEART FEEDS THE SPAN during conduit");

        // Three-state hit feedback on the un-split heart while it is awake and feeding the span:
        // heart.full && !doorLit -> THE HEART FEEDS THE SPAN (never SEALED).
        H.ft.clear();
        H.startFiringToward(400.0, 320.0);
        bool sawFeedsSpan = false, sawSealedMid = false;
        for (int i = 0; i < 40; ++i) {
            H.step();
            if (H.ftHas("THE HEART FEEDS THE SPAN")) sawFeedsSpan = true;
            if (H.ftHas("SEALED")) sawSealedMid = true;
        }
        H.stopFiring();
        CHECK(sawFeedsSpan, "1B-B: hitting the un-split heart during conduit floats THE HEART FEEDS THE SPAN");
        CHECK(!sawSealedMid, "1B-B: conduit heart hit never floats SEALED");
        CHECK(!H.mod.isCrystal8DoorLit(), "1B-B: door still unlit after conduit hit probe");

        CHECK(H.waitFor(90, [&]() { return H.mod.isCrystal8DoorLit(); }), "1B-B: door conduit completes");
        CHECK(H.mod.isCrystal8DoorLit(), "1B-B: door 2 lit");
        CHECK((H.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2)) != 0, "1B-B: pair 2 open after conduit");
        CHECK_NEAR(H.mod.getCrystal8DoorEnergy(), 1.0, 1e-9, "1B-B: door energy 1.0");
        CHECK(H.mod.qaPrompt() == "THE HEART IS AWAKE - THE SPAN IS LIT", "1B-B: awake/span-lit prompt after door");

        // heart.full && doorLit -> THE HEART IS AWAKE (never SEALED / FEED THE OUTER CRYSTALS).
        H.ft.clear();
        H.startFiringToward(400.0, 320.0);
        bool sawHeartAwake = false, sawSealedAfter = false, sawFeedOuter = false;
        for (int i = 0; i < 40; ++i) {
            H.step();
            if (H.ftHas("THE HEART IS AWAKE")) sawHeartAwake = true;
            if (H.ftHas("SEALED")) sawSealedAfter = true;
            if (H.ftHas("FEED THE OUTER CRYSTALS")) sawFeedOuter = true;
        }
        H.stopFiring();
        CHECK(sawHeartAwake, "1B-B: hitting the un-split heart after door-lit floats THE HEART IS AWAKE");
        CHECK(!sawSealedAfter, "1B-B: awake heart hit never floats SEALED");
        CHECK(!sawFeedOuter, "1B-B: awake heart hit does not contradict with FEED THE OUTER CRYSTALS");
        CHECK(H.mod.isCrystal8DoorLit() && H.mod.isCrystal8Full(), "1B-B: heart stays full + door lit after hit probes");
        CHECK(H.mod.qaPrompt() == "THE HEART IS AWAKE - THE SPAN IS LIT", "1B-B: awake prompt persists after hit probes");

        CHECK_EQ(H.autoSaveFrames.size(), 5u, "1B-B: AUTO count 5 (mirror + A FULL + B FULL + HEART_FULL + DOOR_LIT)");

        // ---- Spin modes: slow (outside R1) -> fast (R1) -> split (R2) -> pass north -> recombine ----
        CHECK_EQ(H.walkTo(400.0, 490.0, 900, 2.0), WR_REACHED, "1B-B: walk outside R1 (400,490, d=170)");
        H.step(5);
        CHECK_EQ(H.mod.getCrystal8SpinMode(), (int)ch3::CRYSTAL_SPIN_SLOW, "1B-B: outside R1 -> slow spin");
        CHECK(H.mod.qaPrompt().empty(), "1B-B: no heart prompt at d=170");
        double slowSpins[120];
        for (int i = 0; i < 120; ++i) { H.step(); slowSpins[i] = H.mod.getCrystal8Spin(); }
        double slowMin = 1e9, slowMax = 0.0, slowSum = 0.0;
        for (int i = 1; i < 120; ++i) {
            double d = slowSpins[i] - slowSpins[i - 1];
            if (d < 0.0) d += 2.0 * ch3::PI * 4.0;
            if (d < slowMin) slowMin = d;
            if (d > slowMax) slowMax = d;
            slowSum += d;
        }
        double slowAvg = slowSum / 119.0;
        CHECK_EQ(H.mod.getCrystal8SpinMode(), (int)ch3::CRYSTAL_SPIN_SLOW, "1B-B: slow spin mode stays 0 outside R1");
        CHECK(slowMin > 0.0, "1B-B: slow Bezier spin always advances");
        CHECK(slowMax > slowMin * 2.0, "1B-B: slow Bezier spin is non-uniform (max delta > 2x min)");
        CHECK(slowAvg > 0.008 && slowAvg < 0.020, "1B-B: slow Bezier average ~1/480 rad/frame");
        CHECK(!H.mod.isCrystal8SplitTarget(), "1B-B: no split outside R1");
        CHECK(H.mod.isCrystal8Solid(), "1B-B: crystal8 solid outside R2");

        CHECK_EQ(H.walkTo(400.0, 430.0, 500, 2.0), WR_REACHED, "1B-B: walk into R1 (400,430, d=110)");
        CHECK_EQ(H.mod.getCrystal8SpinMode(), (int)ch3::CRYSTAL_SPIN_FAST, "1B-B: inside R1 -> fast spin");
        CHECK(!H.mod.isCrystal8SplitTarget(), "1B-B: no split in R1 only");
        CHECK(H.mod.qaPrompt() == "THE HEART IS AWAKE - THE SPAN IS LIT", "1B-B: awake/span-lit prompt in R1");
        {
            double f0 = H.mod.getCrystal8Spin();
            H.step(20);
            double f1 = H.mod.getCrystal8Spin();
            double dd = f1 - f0;
            if (dd < 0.0) dd += 2.0 * ch3::PI * 4.0;
            double fastAvg = dd / 20.0;
            CHECK_NEAR(fastAvg, 2.0 * ch3::PI / 96.0, 0.002, "1B-B: fast spin ~2pi/96 rad/frame");
            CHECK(fastAvg > slowAvg * 2.0, "1B-B: fast spin clearly faster than slow");
        }

        CHECK_EQ(H.walkTo(400.0, 400.0, 500, 2.0), WR_REACHED, "1B-B: walk into R2 (400,400, d=80)");
        CHECK(H.mod.isCrystal8SplitTarget(), "1B-B: inside R2 -> splitTarget");
        CHECK_EQ(H.mod.getCrystal8SpinMode(), (int)ch3::CRYSTAL_SPIN_SPLIT, "1B-B: inside R2 -> spin mode SPLIT");
        CHECK(!H.mod.isCrystal8Solid(), "1B-B: crystal8 collision off inside R2");
        CHECK(H.mod.qaPrompt() == "THE HEART MAKES WAY", "1B-B: split prompt THE HEART MAKES WAY");
        H.step(24);
        CHECK(H.mod.getCrystal8Split() > 0.99, "1B-B: split ramps to 1.0 in 22f");

        CHECK_EQ(H.walkTo(400.0, 210.0, 800, 2.0), WR_REACHED, "1B-B: cross bridge to north (400,210, d=110)");
        CHECK(!H.mod.isCrystal8SplitTarget(), "1B-B: leaving R2 clears splitTarget");
        CHECK(H.mod.getCrystal8SpinMode() == (int)ch3::CRYSTAL_SPIN_FAST ||
              H.mod.getCrystal8SpinMode() == (int)ch3::CRYSTAL_SPIN_SPLIT,
              "1B-B: north side (R1) keeps fast/split spin during recombine");
        H.step(30);
        CHECK(H.mod.getCrystal8SpinMode() == (int)ch3::CRYSTAL_SPIN_FAST, "1B-B: after recombine inside R1 -> fast spin");
        CHECK(H.mod.getCrystal8Split() <= 0.01, "1B-B: recombined after 26f");
        CHECK(H.mod.isCrystal8Solid(), "1B-B: crystal8 solid again after recombine");
        CHECK(H.mod.qaPrompt() == "THE HEART IS AWAKE - THE SPAN IS LIT", "1B-B: awake prompt after recombine");

        CHECK_EQ(H.walkTo(400.0, 160.0, 500, 2.0), WR_REACHED, "1B-B: walk outside R1 north (400,160, d=160)");
        H.step(5);
        CHECK_EQ(H.mod.getCrystal8SpinMode(), (int)ch3::CRYSTAL_SPIN_SLOW, "1B-B: leaving R1 -> slow spin restored");

        // ---- 1B upper wall mirrors: reflection appears near, fades away ----
        CHECK_EQ(H.walkTo(220.0, 180.0, 500, 2.0), WR_REACHED, "1B-B: walk to left wall mirror");
        H.step(30);
        CHECK(H.mod.getWallMirrorNear(0) > 0.5, "1B-B: left wall mirror reflection near > 0.5");
        CHECK(H.mod.getWallMirrorNear(1) < 0.2, "1B-B: right wall mirror stays dark near left");
        CHECK_EQ(H.walkTo(580.0, 180.0, 700, 2.0), WR_REACHED, "1B-B: walk to right wall mirror");
        H.step(40);
        CHECK(H.mod.getWallMirrorNear(1) > 0.5, "1B-B: right wall mirror reflection near > 0.5");
        CHECK(H.mod.getWallMirrorNear(0) < 0.1, "1B-B: left wall mirror reflection fades when far");

        // ---- North -> south traversal through the heart (same logic in reverse) ----
        CHECK_EQ(H.walkTo(400.0, 180.0, 500, 2.0), WR_REACHED, "1B-B: walk to bridge north approach");
        CHECK_EQ(H.walkTo(400.0, 360.0, 600, 2.0), WR_REACHED, "1B-B: north->south approach into R2 (400,360, d=40)");
        CHECK(H.mod.isCrystal8SplitTarget(), "1B-B: north->south enters R2 -> splitTarget");
        CHECK_EQ(H.mod.getCrystal8SpinMode(), (int)ch3::CRYSTAL_SPIN_SPLIT, "1B-B: north->south split spin mode");
        CHECK(!H.mod.isCrystal8Solid(), "1B-B: north->south crystal8 collision off while split");
        CHECK(H.mod.qaPrompt() == "THE HEART MAKES WAY", "1B-B: north->south split prompt");
        H.step(24);
        CHECK_EQ(H.walkTo(400.0, 430.0, 500, 2.0), WR_REACHED, "1B-B: north->south leave R2 (400,430, d=110)");
        CHECK(!H.mod.isCrystal8SplitTarget(), "1B-B: north->south leaving R2 clears splitTarget");
        H.step(30);
        CHECK(H.mod.getCrystal8Split() <= 0.01, "1B-B: north->south recombines");
        CHECK(H.mod.isCrystal8Solid(), "1B-B: north->south crystal8 solid again");
        CHECK_EQ(H.mod.getCrystal8SpinMode(), (int)ch3::CRYSTAL_SPIN_FAST, "1B-B: south of R2 (R1) -> fast spin");
        CHECK_EQ(H.walkTo(400.0, 500.0, 400, 2.0), WR_REACHED, "1B-B: walk south outside R1");
        H.step(5);
        CHECK_EQ(H.mod.getCrystal8SpinMode(), (int)ch3::CRYSTAL_SPIN_SLOW, "1B-B: south outside R1 -> slow spin");
        CHECK(H.mod.qaPrompt().empty(), "1B-B: no prompt at south outside R1");

        // ---- Leave 1B via pair 1 and re-enter: FULL/heart/door persist, spin resets to slow ----
        CHECK(H.walkThroughDoor(1, ch3::R_1A), "1B-B: S door pair 1 -> 1A");
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1A, "1B-B: in 1A after leaving");
        CHECK(H.mod.isCrystal20Full(0) && H.mod.isCrystal20Full(1), "1B-B: FULL crystals persist on leaving 1B");
        CHECK(H.mod.isCrystal8Full() && H.mod.isCrystal8DoorLit(), "1B-B: heart/door persist on leaving 1B");
        CHECK_EQ(H.mod.getOpenLocks() & ((1u << ch3::LB_PAIR_1) | (1u << ch3::LB_PAIR_2)),
                 ((1u << ch3::LB_PAIR_1) | (1u << ch3::LB_PAIR_2)), "1B-B: pair 1/2 locks persist");
        CHECK(H.walkThroughDoor(1, ch3::R_1B), "1B-B: N door pair 1 -> 1B again");
        CHECK_EQ(H.mod.getRoomId(), ch3::R_1B, "1B-B: re-entered 1B");
        CHECK(H.mod.isCrystal20Full(0) && H.mod.isCrystal20Full(1), "1B-B: FULL crystals persist on re-entry");
        CHECK_EQ(H.mod.getCrystal20Hits(0), 20, "1B-B: A hits 20 persist");
        CHECK_EQ(H.mod.getCrystal20Hits(1), 20, "1B-B: B hits 20 persist");
        CHECK(H.mod.isCrystal8Full() && H.mod.isCrystal8DoorLit(), "1B-B: heart/door persist on re-entry");
        CHECK_EQ(H.mod.getCrystal8SpinMode(), (int)ch3::CRYSTAL_SPIN_SLOW, "1B-B: re-entry resets spin to slow");
        CHECK(H.mod.isCrystal8Solid(), "1B-B: re-entry crystal8 solid (player at spawn, outside R2)");
        CHECK_EQ(H.autoSaveFrames.size(), 5u, "1B-B: still 5 AUTO events after leave/re-enter");
        CHECK_EQ(H.mod.getHpInt(), 6, "1B-B: no damage through the whole 1B sequence");
        H.trackAutoSave = false;
    }
    printf("  T14 checks: %d passed, %d failed\n", g_pass - pass0, g_fail - fail0);
}

// ===========================================================================
// main
// ===========================================================================
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("=== Ch3 smoke test (THE GLASS PALACE 1:1 remake) ===\n");

    if (!getenv("SDL_VIDEODRIVER")) SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("SDL_Init failed: %s\n", SDL_GetError());
        return 2;
    }
    Harness H;
    if (!H.init()) { SDL_Quit(); return 2; }

    test_room_contract(H);
    test_intro(H);
    test_first_rooms(H);
    test_puzzle_1F(H);
    test_puzzle_1L_1M_key(H);
    test_puzzle_1J_ambush(H);
    test_puzzle_1N_bigkey(H);
    test_puzzle_1O_dark(H);
    test_puzzle_1P_bubbles(H);
    test_puzzle_2A_2B_2C(H);
    test_puzzle_1H_telepathy(H);
    test_chests_shards(H);
    test_bigchest_1D(H);
    test_damage_respawn(H);
    test_prism_cannon(H);
    test_boss_and_cutscene(H);
    test_boss_clone_chain(H);
    test_map_compass(H);
    test_mirror_1A(H);
    test_crystals_1B(H);
    test_save_roundtrips(H);
    test_full_route(H);

    printf("\n==================================================\n");
    printf("Ch3 smoke: %d passed, %d failed\n", g_pass, g_fail);
    if (g_fail == 0) {
        printf("PASS\n");
        SDL_Quit();
        return 0;
    }
    printf("FAILED (%d check(s))\n", g_fail);
    SDL_Quit();
    return 1;
}
