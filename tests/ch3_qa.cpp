// ============================================================================
// tests/ch3_qa.cpp — Chapter 3《THE GLASS PALACE / 镜宫》screenshot tour harness
// (v1.3.2: 1A giant-mirror cinematic + 1B dual-crystal bridge redesign)
//
// Renders real in-engine frames (module draw + floating texts + dialogue, same
// composition as Game::drawCh3GameplayFrame) at 800x600 with the SDL software
// renderer, writes BMPs, and prints a shot manifest. Convert BMP -> PNG and
// build contact sheets with:
//   python3 art/readme/v1.3.2_ch3/make_contact_sheets.py --final
//
// Coverage:
//   · 1A THE THRESHOLD (redesign): new wake-up intro (no wreck), empty hall +
//     giant mirror (288x200 at 400,238; solid), colored reflection + SHIFT cue,
//     real Shift cinematic (30f auto-retreat -> 300f darken -> 40f red eyes ->
//     44f punch/radial cracks -> 84f shadow exit -> 84f green conduit -> DONE:
//     pair1 opens, door lit, cracks persist, THE WAY IS LIT), locked N door
//     hint/deny float, TAB blocked during cinematic, leaving cancels cleanly.
//   · 1B THE GLASS BRIDGE (redesign): zero enemies, restored deep violet/cyan
//     void (stars/mist/floating shards, raised rim + optimised broken-glass
//     teeth along the pit rims, clear of the bridge opening), wall mirrors with
//     reflections, dim Crystal-20s + blocking Crystal-8,
//     real Space shots (20 hits each), photons along cables, 42f idle grace ->
//     DRAIN + retreat photons + ENERGY RECALLED, full-locked (ALREADY FULL),
//     1 full = 50%, both full -> heart full -> slow Bezier spin -> conduit 72f
//     -> pair2/door lit, R1=150 fast, R2=88 split into 8 pyramids (passable),
//     recombine + fast, leave R1 -> slow; real door entry 1A->1B->1C.
//     (The 1B abyss was restored to the v1.3.1 void look per user feedback; only
//     the sawtooth placement was optimised. Cables are curving braided wires.)
//   · 20 other rooms at representative gameplay/puzzle states (1C..2E incl.
//     1D before/after switches, 1D skull ambush, 1D Prism Cannon pickup, 1N
//     guard/fight/clear/drop/Big Key, 1O dark/half/lit/key, 2B/2C neutral
//     plates & solved, 2D crimson Eyegore + IMMUNE)
//   · 2F Mirror Bryssa: intro, phase I/II/III, lock-on, laser warn/active,
//     stagger, defeat
//   · cutscene beats 0..6: dissolve, mirror clear, white line, hand, reach,
//     shatter, whiteout, fade
//   · Prism Cannon lock-on reticle at 0/30/60/90/119 frames, beam fire,
//     impact, chain lock, chain beam
//   · UI: prompts (1A mirror/locked door, 1B crystal/heart/locked door, keys,
//     chests, braziers, echo tile, sealed doors, traps), HUD, shard/key pickups,
//     resonance 4/4; map/compass overlay, HUD, wayfinder, ping, 2F gating.
//
// Build (from repo root):
//   clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
//     -D_THREAD_SAFE tests/ch3_qa.cpp -o /tmp/ch3_qa \
//     -L/opt/homebrew/lib -lSDL2
// Run:
//   SDL_VIDEODRIVER=dummy /tmp/ch3_qa [outdir]
//   default outdir = art/readme/v1.3.2_ch3/_bmp   (BMPs; script converts)
//   modes: default = tour + affordance; --tour; --affordance; --bench [--tag=...];
//          --all = tour + affordance + bench
//
// Staging uses the QA hooks (qaTeleportRoom/qaGive*/qaSet*/qaKillAllEnemies/
// qaMarkRoomCleared/qaStageMirror/qaSetCrystalProgress) and fast-forwards
// dialogue with ENTER edges for capture. 1A/1B states are driven by REAL input
// in the tour (Shift edge + stepped frames; Space held in place for every
// Crystal-20 hit). Map/affordance blocks additionally use qaStageMirror /
// qaSetCrystalProgress for steady-state screenshots and bench.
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
#include <type_traits>
#include <utility>
#include <sys/stat.h>

#include "../v2.0.0/multiple code files/ch3/ch3_glass_palace.h"

static const int SHOT_W = 800, SHOT_H = 600;

struct ShotInfo { std::string name, desc; };

// ---- optional qaPrompt() bridge (Ch3GlassPalace public QA hook) ------------
template <typename T>
struct HasQaPrompt {
    template <typename U> static auto test(int) -> decltype(std::declval<U&>().qaPrompt(), std::true_type());
    template <typename> static std::false_type test(...);
    static const bool value = decltype(test<T>(0))::value;
};
template <typename M> static std::string qaPromptOf(M& m, std::true_type) { return std::string(m.qaPrompt()); }
template <typename M> static std::string qaPromptOf(M&, std::false_type) { return std::string(); }

struct QA {
    SDL_Window* win;
    SDL_Renderer* ren;
    Font font;
    AudioEngine audio;
    ParticleManager pm;
    FloatingTextManager ft;
    DialogueSystem dlg;
    Ch3GlassPalace mod;
    Uint8 keys[SDL_NUM_SCANCODES];
    int frame;
    std::string outDir;
    std::vector<ShotInfo> shots;
    int checksPass, checksFail;

    QA() : win(nullptr), ren(nullptr), frame(0), checksPass(0), checksFail(0) { memset(keys, 0, sizeof(keys)); }

    void check(bool cond, const char* what) {
        if (cond) { checksPass++; printf("  [PASS] %s\n", what); }
        else { checksFail++; printf("  [FAIL] %s  (room=%s frame=%d pos=(%.1f,%.1f))\n",
                                   what, mod.getRoomCode(), frame, mod.getPx(), mod.getPy()); }
        fflush(stdout);
    }

    void checkRange(double got, double lo, double hi, const char* what) {
        char buf[320];
        snprintf(buf, sizeof(buf), "%s (got %.2f; want %.2f..%.2f)", what, got, lo, hi);
        check(got >= lo && got <= hi, buf);
    }

    bool hasPromptGetter() const { return HasQaPrompt<Ch3GlassPalace>::value; }
    std::string promptNow() {
        return qaPromptOf(mod, std::integral_constant<bool, HasQaPrompt<Ch3GlassPalace>::value>());
    }
    void checkPrompt(const char* expected, const char* what) {
        if (!hasPromptGetter()) {
            printf("  [SKIP] %s (qaPrompt() hook not present in build)\n", what);
            return;
        }
        std::string got = promptNow();
        if (got == expected) {
            checksPass++;
            printf("  [PASS] %s -> prompt \"%s\"\n", what, got.c_str());
        } else {
            checksFail++;
            printf("  [FAIL] %s -> expected prompt \"%s\", got \"%s\"  (room=%s frame=%d)\n",
                   what, expected, got.c_str(), mod.getRoomCode(), frame);
        }
        fflush(stdout);
    }

    // Mean luminance of the play area (x 56..744, y 84..540) of the current frame.
    double meanLum() {
        drawFull();
        SDL_Surface* s = SDL_CreateRGBSurface(0, SHOT_W, SHOT_H, 32,
                                              0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        if (!s) return 0.0;
        SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
        double sum = 0.0; int n = 0;
        for (int y = 84; y < 540; ++y) {
            const Uint32* row = (const Uint32*)((const unsigned char*)s->pixels + y * s->pitch);
            for (int x = 56; x < 744; ++x) {
                Uint32 c = row[x];
                sum += 0.299 * ((c >> 16) & 0xFF) + 0.587 * ((c >> 8) & 0xFF) + 0.114 * (c & 0xFF);
                n++;
            }
        }
        SDL_FreeSurface(s);
        return n ? sum / n : 0.0;
    }

    bool init() {
        win = SDL_CreateWindow("ch3qa", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                               SHOT_W, SHOT_H, SDL_WINDOW_HIDDEN);
        if (!win) { printf("SDL_CreateWindow failed: %s\n", SDL_GetError()); return false; }
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        if (!ren) { printf("SDL_CreateRenderer failed: %s\n", SDL_GetError()); return false; }
        return true;
    }

    void reset() {
        mod.reset();
        dlg.reset();
        ft.clear();
        pm.all().clear();
        memset(keys, 0, sizeof(keys));
        frame = 0;
    }
    void clearKeys() { memset(keys, 0, sizeof(keys)); }

    // One simulation tick. Dialogue only advances when the harness presses
    // ENTER (keys[RETURN]) — mirroring the game where dialogue is not skipped
    // by gameplay input; the harness toggles ENTER to fast-forward for capture.
    void step() {
        mod.update(keys, audio, pm, dlg, ft);
        bool enter = keys[SDL_SCANCODE_RETURN] != 0;
        dlg.update(enter);
        ft.update();
        pm.update();
        frame++;
    }
    void step(int n) { for (int i = 0; i < n; ++i) step(); }

    // Reveal the current dialogue line fully (skip pop-in/typewriter) and let
    // it sit in the display state.
    void revealDlg() {
        for (int k = 0; k < 3; ++k) {
            clearKeys(); keys[SDL_SCANCODE_RETURN] = 1; step();
            clearKeys(); step();
        }
        step(6);
        clearKeys();
    }
    // Fast-forward all active dialogue.
    void autoDlg(int maxFrames = 800) {
        for (int i = 0; i < maxFrames && dlg.isActive(); ++i) {
            clearKeys();
            keys[SDL_SCANCODE_RETURN] = ((frame & 1) == 0) ? 1 : 0;
            step();
        }
        clearKeys();
    }

    bool ftHas(const char* sub) const {
        const std::vector<FloatingText>& v = ft.all();
        for (size_t i = 0; i < v.size(); ++i) if (strstr(v[i].text, sub)) return true;
        return false;
    }

    // ---- movement helpers --------------------------------------------------
    void moveKeys(double tx, double ty, double deadzone = 0.0) {
        clearKeys();
        double dx = tx - mod.getPx(), dy = ty - mod.getPy();
        if (dx > deadzone) keys[SDL_SCANCODE_D] = 1; else if (dx < -deadzone) keys[SDL_SCANCODE_A] = 1;
        if (dy > deadzone) keys[SDL_SCANCODE_S] = 1; else if (dy < -deadzone) keys[SDL_SCANCODE_W] = 1;
    }
    bool walkTo(double tx, double ty, int maxFrames = 1200, double tol = 2.0) {
        int stall = 0;
        double lx = mod.getPx(), ly = mod.getPy();
        for (int i = 0; i < maxFrames; ++i) {
            double dx = tx - mod.getPx(), dy = ty - mod.getPy();
            if (std::fabs(dx) <= tol && std::fabs(dy) <= tol) { clearKeys(); return true; }
            moveKeys(tx, ty, 0.6);
            step();
            double moved = std::fabs(mod.getPx() - lx) + std::fabs(mod.getPy() - ly);
            lx = mod.getPx(); ly = mod.getPy();
            if (moved < 0.05 && !dlg.isActive()) stall++; else stall = 0;
            if (stall > 110 || dlg.isActive()) { clearKeys(); return false; }
        }
        clearKeys();
        return false;
    }
    struct Pt { double x, y; Pt(double xx = 0, double yy = 0) : x(xx), y(yy) {} };
    bool walkPath(const Pt* pts, int n) {
        for (int i = 0; i < n; ++i) if (!walkTo(pts[i].x, pts[i].y)) return false;
        return true;
    }
    // Face + fire basic bullets toward an aligned target (pot / brazier / enemy).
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
    void pressE() {
        clearKeys(); keys[SDL_SCANCODE_E] = 1; step();
        clearKeys(); step();
    }

    // ---- 1A/1B input helpers ------------------------------------------------
    void pressShift() {
        clearKeys(); keys[SDL_SCANCODE_LSHIFT] = 1; step();
        clearKeys();
    }
    // Face a direction with a 1-frame tap (0 down, 1 up, 2 left, 3 right = Ch3 facing).
    void face(int dir) {
        clearKeys();
        switch (dir) {
            case 1: keys[SDL_SCANCODE_W] = 1; break;
            case 2: keys[SDL_SCANCODE_A] = 1; break;
            case 3: keys[SDL_SCANCODE_D] = 1; break;
            default: keys[SDL_SCANCODE_S] = 1; break;
        }
        step();
        clearKeys();
    }
    // Hold Space in place (no movement keys) for `frames` ticks.
    void holdFire(int frames) {
        clearKeys(); keys[SDL_SCANCODE_SPACE] = 1;
        for (int i = 0; i < frames; ++i) step();
        clearKeys();
    }
    // Hold Space in place until a Crystal-20 reaches `target` hits (or timeout).
    bool shootUntilCrystal20(int idx, int target, int maxFrames = 460) {
        clearKeys(); keys[SDL_SCANCODE_SPACE] = 1;
        bool ok = false;
        for (int i = 0; i < maxFrames; ++i) {
            step();
            if (mod.getCrystal20Hits(idx) >= target) { ok = true; break; }
        }
        clearKeys();
        return ok;
    }
    // Hold W until the player reaches y <= targetY (for real door triggers).
    bool pressWUntilY(double targetY, int maxFrames = 24) {
        clearKeys(); keys[SDL_SCANCODE_W] = 1;
        bool ok = false;
        for (int i = 0; i < maxFrames; ++i) {
            step();
            if (mod.getPy() <= targetY) { ok = true; break; }
        }
        clearKeys();
        return ok;
    }
    // Walk to a north door and push through it; stops on room change (walkTo keeps
    // walking after a room change, which is wrong for door transitions).
    bool enterDoorNorth(double x) {
        if (!walkTo(x, 104.0, 500)) return false;
        clearKeys(); keys[SDL_SCANCODE_W] = 1;
        int room0 = mod.getRoomId();
        for (int i = 0; i < 120; ++i) {
            step();
            if (mod.getRoomId() != room0) { clearKeys(); step(2); return true; }
        }
        clearKeys();
        return false;
    }

    // ---- region colour statistics (after a full composite draw) --------------
    struct RGBStat { double r, g, b, lum; };
    RGBStat regionStat(int x0, int y0, int x1, int y1) {
        RGBStat st = {0.0, 0.0, 0.0, 0.0};
        drawFull();
        SDL_Surface* s = SDL_CreateRGBSurface(0, SHOT_W, SHOT_H, 32,
                                              0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        if (!s) return st;
        SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
        if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
        if (x1 > SHOT_W) x1 = SHOT_W; if (y1 > SHOT_H) y1 = SHOT_H;
        double r = 0.0, g = 0.0, b = 0.0; int n = 0;
        for (int y = y0; y < y1; ++y) {
            const Uint32* row = (const Uint32*)((const unsigned char*)s->pixels + y * s->pitch);
            for (int x = x0; x < x1; ++x) {
                Uint32 c = row[x];
                r += (double)((c >> 16) & 0xFF);
                g += (double)((c >> 8) & 0xFF);
                b += (double)(c & 0xFF);
                n++;
            }
        }
        SDL_FreeSurface(s);
        if (n > 0) {
            st.r = r / n; st.g = g / n; st.b = b / n;
            st.lum = 0.299 * st.r + 0.587 * st.g + 0.114 * st.b;
        }
        return st;
    }
    double meanLumRect(int x0, int y0, int x1, int y1) { return regionStat(x0, y0, x1, y1).lum; }
    // Count pixels brighter than `th` (luma) inside a rect — used to assert cracks persist.
    int brightPixels(int x0, int y0, int x1, int y1, double th = 140.0) {
        drawFull();
        int n = 0;
        SDL_Surface* s = SDL_CreateRGBSurface(0, SHOT_W, SHOT_H, 32,
                                              0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        if (!s) return 0;
        SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
        if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
        if (x1 > SHOT_W) x1 = SHOT_W; if (y1 > SHOT_H) y1 = SHOT_H;
        for (int y = y0; y < y1; ++y) {
            const Uint32* row = (const Uint32*)((const unsigned char*)s->pixels + y * s->pitch);
            for (int x = x0; x < x1; ++x) {
                Uint32 c = row[x];
                double l = 0.299 * ((c >> 16) & 0xFF) + 0.587 * ((c >> 8) & 0xFF) + 0.114 * (c & 0xFF);
                if (l > th) n++;
            }
        }
        SDL_FreeSurface(s);
        return n;
    }

    // ---- capture -----------------------------------------------------------
    // Composite exactly like Game::drawCh3GameplayFrame: black clear, module
    // draw, floating texts (5x7 font @3x, fade by life), dialogue overlay.
    void drawFull() {
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        mod.draw(ren, font);
        for (size_t i = 0; i < ft.all().size(); ++i) {
            const FloatingText& f = ft.all()[i];
            float t = (float)f.life / (float)f.totalLife;
            if (t < 0.05f) continue;
            int rv = (int)(f.r * t), gv = (int)(f.g * t), bv = (int)(f.b * t);
            SDL_SetRenderDrawColor(ren, (Uint8)rv, (Uint8)gv, (Uint8)bv, 255);
            int tw = (int)strlen(f.text) * 6 * 3;
            int cx = (int)(f.x - tw / 2);
            // mirror Game::drawFloatingTexts(): clamp float x into [8, WIN_WIDTH-8]
            if (cx < 8) cx = 8;
            if (cx + tw > SHOT_W - 8) cx = SHOT_W - 8 - tw;
            for (const char* p = f.text; *p; ++p) {
                if (*p != ' ') font.drawChar(ren, *p, cx, (int)f.y, 3);
                cx += 6 * 3;
            }
        }
        dlg.draw(ren, font);
    }

    void shot(const char* name, const char* desc) {
        drawFull();
        SDL_Surface* s = SDL_CreateRGBSurface(0, SHOT_W, SHOT_H, 32,
                                              0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        if (!s) { printf("  [ERR] surface for %s\n", name); return; }
        SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
        char path[600];
        snprintf(path, sizeof(path), "%s/%s.bmp", outDir.c_str(), name);
        SDL_SaveBMP(s, path);
        SDL_FreeSurface(s);
        ShotInfo si; si.name = name; si.desc = desc;
        shots.push_back(si);
        printf("  shot %-28s %s  [room=%s frame=%d]\n", name, desc, mod.getRoomCode(), frame);
        fflush(stdout);
    }

    // ---- staging helpers ---------------------------------------------------
    // Fresh run: reset, skip intro, invincible (affordance / bench staging).
    void fresh() { reset(); mod.qaSkipIntro(); mod.qaSetInvincible(1000000000); }
    // Walk next to an interactable and let proximity cues settle.
    void nearTo(double x, double y, int settle = 6) { walkTo(x, y); step(settle); }
    // Teleport to a room staying invincible + settle past the room-name toast, keep player invincible, settle past the room-name toast.
    void stage(int rid, double x = -1.0, double y = -1.0, int settle = 132) {
        mod.qaSetInvincible(1000000000);
        mod.qaTeleportRoom(rid, x, y);
        step(settle);
    }
};

// ===========================================================================
// 1A THE THRESHOLD (giant mirror) -> 1B THE GLASS BRIDGE (dual crystal puzzle)
// Runs as one continuous real playthrough: intro -> walk to the mirror -> real
// Shift cinematic (582 frames) -> lit N door -> real entry into 1B -> real
// Space shots on both Crystal-20s -> heart full -> conduit -> spin/split/
// recombine -> wall mirrors -> lit N door -> real entry into 1C.
// ===========================================================================
static void tour_1A_1B(QA& Q) {
    const unsigned int B1 = (1u << ch3::LB_PAIR_1);
    const unsigned int B2 = (1u << ch3::LB_PAIR_2);
    // Region rects (calibrated on the v1.3.2 cable art, 800x600; curving/sagging cables -> envelope boxes):
    //   1A mirror glass (272,156)-(528,320); eyes (380,224)-(420,252); conduit envelope (436,96)-(612,190);
    //      N door (366,58)-(434,96)
    //   1B void sample L (90,260)-(190,360) R (600,260)-(700,360); bridge deck (370,396)-(430,414);
    //      rim/teeth bands: top L (70,230)-(330,250) R (470,230)-(730,250); bottom L (70,378)-(330,398)
    //      R (470,378)-(730,398); bridge-opening gaps (372,230)-(428,250) / (372,378)-(428,398);
    //      wall mirrors L(140,112)-(200,198) R(600,112)-(660,198);
    //   C20 L(118,430)-(162,474) R(638,430)-(682,474); C8 centre (378,292)-(422,336);
    //   cable A envelope (150,480)-(380,516); cable B envelope (440,480)-(660,516);
    //   heart->door cable envelope (386,108)-(436,300); 1B door (366,58)-(434,96)
    QA::RGBStat glassIdle = {0,0,0,0}, glassNear = {0,0,0,0}, glassDarken = {0,0,0,0}, glassEyes = {0,0,0,0};
    QA::RGBStat eyeNear = {0,0,0,0}, eyeEyes = {0,0,0,0};
    QA::RGBStat conduitShadow = {0,0,0,0}, doorShadow = {0,0,0,0}, conduitMid = {0,0,0,0}, doorMid = {0,0,0,0};
    QA::RGBStat conduitDone = {0,0,0,0}, doorDone = {0,0,0,0};
    int brightCrack = 0, brightShadow = 0;
    QA::RGBStat pitIdle = {0,0,0,0}, floorIdle = {0,0,0,0};
    QA::RGBStat wmIdleL = {0,0,0,0}, wmIdleR = {0,0,0,0};
    QA::RGBStat c20IdleL = {0,0,0,0}, c20IdleR = {0,0,0,0}, c8Idle = {0,0,0,0};
    QA::RGBStat pipeAIdle = {0,0,0,0}, pipeBIdle = {0,0,0,0}, heartPipeIdle = {0,0,0,0}, doorIdle = {0,0,0,0};
    QA::RGBStat c20FullL = {0,0,0,0}, pipeAFull = {0,0,0,0}, c8Half = {0,0,0,0}, c20ChargedL = {0,0,0,0};
    QA::RGBStat c20RecallL = {0,0,0,0};
    QA::RGBStat pipeBSecond = {0,0,0,0}, c20RSecond = {0,0,0,0};
    QA::RGBStat c20RFull = {0,0,0,0}, c8Full = {0,0,0,0}, pipeBFull = {0,0,0,0}, heartPipeFull = {0,0,0,0}, doorFull = {0,0,0,0};
    QA::RGBStat doorLit = {0,0,0,0}, heartPipeLit = {0,0,0,0}, c8Done = {0,0,0,0};
    QA::RGBStat c8Split = {0,0,0,0}, c8Recombine = {0,0,0,0}, c8Recombined = {0,0,0,0};
    QA::RGBStat wmLNear = {0,0,0,0}, wmRNear = {0,0,0,0}, wmRInLeft = {0,0,0,0}, wmLInRight = {0,0,0,0};
    printf("\n== 1A THE THRESHOLD (giant mirror) ==\n");

    // ---- intro + wake ----
    {
        Q.reset();
        Q.step(86);                      // wake glare faded; title card + line 1 + waking Bryssa
        Q.shot("room_1A_intro", "1A THE THRESHOLD — new wake-up intro: CHAPTER 3 / THE GLASS PALACE title card over the giant-mirror hall (no wreck, no shards); Bryssa wakes at the bottom; opening dialogue");
        Q.check(Q.mod.getPhase() == Ch3GlassPalace::INTRO, "1A intro: PH_INTRO active");
        Q.check(Q.dlg.isActive(), "1A intro: wake-up dialogue active (line 1)");
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_IDLE, "1A intro: mirror still IDLE");
        Q.autoDlg();
        for (int i = 0; i < 180 && Q.mod.getPhase() != Ch3GlassPalace::EXPLORE; ++i) Q.step();
        Q.step(46);
        Q.shot("room_1A_wake", "1A wake — title card THE THRESHOLD, giant mirror glow, empty hall (no wreck); spawn (400,508)");
        Q.check(Q.mod.getPhase() == Ch3GlassPalace::EXPLORE, "1A wake: intro ends in PH_EXPLORE");
        Q.check(Q.mod.getRoomId() == ch3::R_1A, "1A wake: room 1A");
        Q.check(std::fabs(Q.mod.getPx() - 400.0) < 1.0 && std::fabs(Q.mod.getPy() - 508.0) < 2.0, "1A wake: spawn at (400,508)");
        Q.check(Q.mod.qaActiveEnemyCount() == 0, "1A: zero enemies (empty hall)");
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_IDLE && Q.mod.getMirrorCrack() == 0.0, "1A: mirror IDLE, uncracked");
        Q.check((Q.mod.getOpenLocks() & B1) == 0 && !Q.mod.isMirrorDoorLit(), "1A: pair1 sealed / N door unlit at start");
    }

    // ---- idle hall: mirror solid, side corridors open, nothing else in the room ----
    {
        Q.step(86);                      // let the room title toast fade
        Q.shot("room_1A_idle", "1A idle — empty hall, giant mirror (288x200 at 400,238) with glow, dark/sealed N door; no pots, no wreck, no enemies");
        glassIdle = Q.regionStat(272, 156, 528, 320);
        Q.checkPrompt("", "1A idle at spawn: no prompt");
        Q.check(!Q.mod.isMirrorInRange(), "1A spawn (400,508): outside mirror interact range (r96)");
        Q.check(Q.mod.getMirrorNear() < 0.25, "1A spawn: only faint reflection (near < 0.25)");
        bool intoMirror = Q.walkTo(400.0, 300.0, 260);
        Q.check(!intoMirror && Q.mod.getPy() > 330.0 && Q.mod.getPy() < 350.0, "1A: giant mirror solid — walking north into it is blocked at the frame base (y>330)");
        Q.walkTo(600.0, 508.0);
        bool side = Q.walkTo(600.0, 300.0);
        Q.check(side && std::fabs(Q.mod.getPx() - 600.0) < 2.0 && std::fabs(Q.mod.getPy() - 300.0) < 2.0, "1A: right side corridor around the mirror is walkable");
    }

    // ---- near mirror: colored reflection + SHIFT cue ----
    {
        Q.walkTo(400.0, 430.0);
        Q.step(24);
        Q.shot("room_1A_mirror_near", "1A mirror near — colored Bryssa reflection in the giant mirror + SHIFT cue; prompt [SHIFT] LOOK INTO THE MIRROR (player at 400,430)");
        glassNear = Q.regionStat(272, 156, 528, 320);
        eyeNear = Q.regionStat(380, 224, 420, 252);
        Q.checkRange(glassNear.lum, glassIdle.lum + 5.0, 999.0, "1A mirror lum: colored reflection brightens the glass vs idle");
        Q.checkRange(eyeNear.r, 0.0, eyeNear.g * 1.30, "1A near mirror: eye zone not red-dominant yet (near.r <= near.g*1.3)");
        Q.checkPrompt("[SHIFT] LOOK INTO THE MIRROR", "1A near mirror: prompt [SHIFT] LOOK INTO THE MIRROR");
        Q.check(Q.mod.isMirrorInRange(), "1A near mirror: in interact range");
        Q.check(Q.mod.getMirrorNear() > 0.7 && Q.mod.getMirrorReflect() > 0.7, "1A near mirror: reflection strength > 0.7");
        Q.check((Q.mod.getOpenLocks() & B1) == 0, "1A near mirror: pair1 still sealed");
    }

    // ---- trigger: Shift edge -> 30f auto-retreat to (400,430) ----
    int fTrigger = 0;
    {
        Q.walkTo(400.0, 470.0);
        Q.step(8);
        Q.check(Q.mod.isMirrorInRange(), "1A trigger spot (400,470): in interact range (dist 90)");
        Q.pressShift();                  // edge
        fTrigger = Q.frame;
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_APPROACH && Q.mod.getMirrorTimer() == 0, "1A Shift edge -> APPROACH (timer 0)");
        Q.check(Q.mod.isMirrorCinematic(), "1A: mirror cinematic active");
        Q.checkPrompt("", "1A trigger: prompt cleared during cinematic");
        Q.step(12);
        Q.shot("room_1A_mirror_trigger", "1A mirror trigger — APPROACH: player auto-retreats from (400,470) toward the view spot (400,430); full reflection, no prompt");
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_APPROACH, "1A trigger: APPROACH at +12f");
        Q.check(Q.mod.getPy() > 445.0 && Q.mod.getPy() < 465.0, "1A trigger: auto-retreat in progress at +12f (y between 445 and 465)");
        // movement/fire keys are ignored during the cinematic
        double yAt12 = Q.mod.getPy();
        Q.clearKeys(); Q.keys[SDL_SCANCODE_W] = 1; Q.keys[SDL_SCANCODE_SPACE] = 1;
        Q.step(6);
        Q.clearKeys();
        Q.check(Q.mod.getPy() < yAt12 && Q.mod.getPy() > 435.0, "1A trigger: holding W during APPROACH does not override the auto-retreat path");
        Q.check(Q.mod.getActivePlayerBullets() == 0, "1A trigger: SPACE during cinematic fires nothing");
        for (int i = 0; i < 40 && Q.mod.getMirrorState() != ch3::MIRROR_DARKEN; ++i) Q.step();
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_DARKEN && Q.mod.getMirrorTimer() == 0, "1A: APPROACH ends -> DARKEN at timer 0");
        Q.check(Q.frame - fTrigger == 30, "1A: APPROACH lasted exactly 30 frames");
        Q.check(std::fabs(Q.mod.getPx() - 400.0) < 0.5 && std::fabs(Q.mod.getPy() - 430.0) < 0.5, "1A: auto-retreat lands exactly on view spot (400,430)");
    }

    // ---- DARKEN: 300f (5.0s) colored -> black; half-black at ~2.5s ----
    {
        for (int i = 0; i < 200 && !(Q.mod.getMirrorState() == ch3::MIRROR_DARKEN && Q.mod.getMirrorTimer() == 150); ++i) Q.step();
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_DARKEN && Q.mod.getMirrorTimer() == 150, "1A: DARKEN timer 150 (2.5s) reached");
        Q.check(std::fabs(Q.mod.getMirrorDarken() - 0.5) < 0.02, "1A: darken = 0.50 at 2.5s (half-black reflection)");
        Q.check(Q.frame - fTrigger == 180, "1A: DARKEN 2.5s at +180f from trigger");
        Q.shot("room_1A_darken_mid", "1A darken mid (~2.5s) — reflection half faded from color to black; player pinned at (400,430); no prompt");
        glassDarken = Q.regionStat(272, 156, 528, 320);
        Q.checkRange(glassNear.lum - glassDarken.lum, 2.0, 999.0, "1A mirror lum: reflection darkens at 2.5s (near lum - darken lum > 2)");
        Q.checkRange(glassDarken.lum, glassIdle.lum, 999.0, "1A mirror lum: half-black reflection still brighter than empty idle glass");
        Q.checkPrompt("", "1A DARKEN: no prompt during cinematic");
        Q.check((Q.mod.getOpenLocks() & B1) == 0 && !Q.mod.isMirrorDoorLit(), "1A DARKEN: pair1 still sealed, door unlit");
        // frozen gameplay: W + SPACE do nothing; state keeps advancing
        double fx = Q.mod.getPx(), fy = Q.mod.getPy();
        int t0 = Q.mod.getMirrorTotalTimer();
        Q.clearKeys(); Q.keys[SDL_SCANCODE_W] = 1; Q.keys[SDL_SCANCODE_SPACE] = 1;
        Q.step(10);
        Q.clearKeys();
        Q.check(std::fabs(Q.mod.getPx() - fx) < 0.001 && std::fabs(Q.mod.getPy() - fy) < 0.001, "1A cinematic: player frozen (W ignored)");
        Q.check(Q.mod.getActivePlayerBullets() == 0, "1A cinematic: firing frozen (SPACE ignored)");
        Q.check(Q.mod.getMirrorTotalTimer() > t0, "1A cinematic: timers keep running while gameplay is frozen");
        for (int i = 0; i < 200 && Q.mod.getMirrorState() != ch3::MIRROR_EYES; ++i) Q.step();
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_EYES, "1A: DARKEN ends -> EYES");
        Q.check(Q.frame - fTrigger == 330, "1A: DARKEN lasted exactly 300 frames");
        Q.check(Q.mod.getMirrorDarken() >= 0.999, "1A: reflection fully black at EYES");
    }

    // ---- EYES: 40f, red eyes open ----
    {
        Q.step(20);
        Q.shot("room_1A_mirror_eyes", "1A mirror eyes — the shadow reflection opens red eyes; reflection fully black; player pinned at view spot");
        glassEyes = Q.regionStat(272, 156, 528, 320);
        eyeEyes = Q.regionStat(380, 224, 420, 252);
        Q.checkRange(glassEyes.r, glassEyes.g * 1.4, 999.0, "1A eyes: mirror region red-dominant (r > g*1.4)");
        Q.checkRange(eyeEyes.r, eyeEyes.g * 1.9, 999.0, "1A eyes: red eyes at the reflection's head (eye-zone r > g*1.9)");
        Q.checkRange(eyeEyes.r, eyeEyes.b * 1.5, 999.0, "1A eyes: red eyes (eye-zone r > b*1.5)");
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_EYES, "1A: EYES state at +20f");
        Q.check(Q.mod.getMirrorEyes() > 0.9, "1A: eyes fully open (>0.9)");
        Q.check(Q.mod.getMirrorCrack() == 0.0 && (Q.mod.getOpenLocks() & B1) == 0, "1A EYES: no crack yet, pair1 sealed");
        for (int i = 0; i < 60 && Q.mod.getMirrorState() != ch3::MIRROR_PUNCH; ++i) Q.step();
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_PUNCH, "1A: EYES ends -> PUNCH");
        Q.check(Q.frame - fTrigger == 370, "1A: EYES lasted exactly 40 frames");
    }

    // ---- PUNCH: 44f, impact at timer 12, radial cracks 12..36, no shatter ----
    {
        for (int i = 0; i < 20 && Q.mod.getMirrorTimer() != 12; ++i) Q.step();
        Q.check(Q.mod.getMirrorTimer() == 12, "1A: PUNCH impact at timer 12");
        Q.check(Q.ftHas("THE GLASS CRACKS"), "1A PUNCH: `THE GLASS CRACKS` float at impact");
        Q.check(Q.mod.getMirrorCrack() == 0.0, "1A PUNCH t=12: cracks not yet visible (0)");
        Q.check((Q.mod.getOpenLocks() & B1) == 0 && !Q.mod.isMirrorDoorLit(), "1A PUNCH: pair1 still sealed, door unlit");
        Q.check(Q.frame - fTrigger == 382, "1A: PUNCH event at +382f from trigger (370+12)");
        Q.step(6);
        Q.shot("room_1A_mirror_punch", "1A mirror punch — shadow fist strikes the glass at (400,250); radial cracks begin to spread; `THE GLASS CRACKS`");
        Q.check(Q.mod.getMirrorCrack() > 0.15 && Q.mod.getMirrorCrack() < 0.6, "1A PUNCH t=18: cracks partially spread (0.15..0.6)");
        for (int i = 0; i < 30 && Q.mod.getMirrorTimer() != 32; ++i) Q.step();
        Q.shot("room_1A_mirror_crack", "1A mirror crack — radial cracks opened from the impact point (400,250) across the glass; mirror NOT shattered");
        brightCrack = Q.brightPixels(272, 156, 528, 320, 140.0);
        Q.check(brightCrack > 800, "1A crack: bright radial crack pixels visible in the glass (bright-pixel count > 800)");
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_PUNCH && Q.mod.getMirrorCrack() > 0.7, "1A PUNCH t=32: cracks > 0.7");
        Q.check(Q.mod.getMirrorCrack() < 1.0, "1A PUNCH: crack still ramping (not fully settled yet)");
        for (int i = 0; i < 30 && Q.mod.getMirrorState() != ch3::MIRROR_SHADOW; ++i) Q.step();
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_SHADOW, "1A: PUNCH ends -> SHADOW");
        Q.check(Q.frame - fTrigger == 414, "1A: PUNCH lasted exactly 44 frames");
        Q.check(Q.mod.getMirrorCrack() >= 0.999, "1A: cracks fully spread when the shadow leaves");
    }

    // ---- SHADOW: 84f, shadow runs into the mirror depths; cracks stay; no shatter ----
    {
        Q.step(42);
        Q.shot("room_1A_mirror_shadow", "1A mirror shadow — the dark reflection withdraws into the mirror depths; cracks persist, glass never shatters; pair1 still sealed");
        brightShadow = Q.brightPixels(272, 156, 528, 320, 140.0);
        Q.check(brightShadow > 800, "1A shadow: radial cracks still lit (bright pixels > 800) — mirror did not shatter/clear");
        Q.check(brightCrack > brightShadow, "1A shadow: cracks slightly calmer than at impact peak (crack bright > shadow bright)");
        conduitShadow = Q.regionStat(436, 96, 612, 190);
        doorShadow = Q.regionStat(366, 58, 434, 96);
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_SHADOW, "1A: SHADOW state at +42f");
        Q.check(std::fabs(Q.mod.getMirrorShadow() - 0.5) < 0.05, "1A: shadow exit ~50% at +42f");
        Q.check(Q.mod.getMirrorCrack() >= 0.999, "1A SHADOW: cracks persist (1.0)");
        Q.check((Q.mod.getOpenLocks() & B1) == 0 && !Q.mod.isMirrorDoorLit(), "1A SHADOW: pair1 still sealed, door unlit");
        Q.checkPrompt("", "1A SHADOW: no prompt during cinematic");
        for (int i = 0; i < 60 && Q.mod.getMirrorState() != ch3::MIRROR_ENERGY; ++i) Q.step();
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_ENERGY, "1A: SHADOW ends -> ENERGY");
        Q.check(Q.frame - fTrigger == 498, "1A: SHADOW lasted exactly 84 frames");
    }

    // ---- ENERGY: 84f, green conduit fills mirror -> N door; pair1 opens only at DONE ----
    {
        Q.step(42);
        Q.shot("room_1A_conduit_mid", "1A conduit mid — green energy fills the conduit from the mirror's back toward the N door (~50%); door still dark, pair1 still sealed");
        conduitMid = Q.regionStat(436, 96, 612, 190);
        doorMid = Q.regionStat(366, 58, 434, 96);
        Q.checkRange(conduitMid.g - conduitMid.r, 10.0, 999.0, "1A conduit mid: conduit band green (g - r > 10)");
        Q.checkRange(conduitMid.lum, conduitShadow.lum + 15.0, 999.0, "1A conduit mid: cable envelope lights up vs pre-energy (lum > pre+15)");
        Q.checkRange(doorMid.g - doorMid.r, 0.0, 55.0, "1A conduit mid: N door not yet emerald (door g-r < 55; energy only reaching it)");
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_ENERGY, "1A: ENERGY state at +42f");
        Q.check(std::fabs(Q.mod.getMirrorEnergy() - 0.5) < 0.03, "1A: energy conduit ~50% at +42f");
        Q.check(Q.mod.getMirrorCrack() >= 0.999, "1A ENERGY: cracks persist (1.0)");
        Q.check((Q.mod.getOpenLocks() & B1) == 0 && !Q.mod.isMirrorDoorLit(), "1A ENERGY: pair1 STILL sealed at 50% energy (opens only on DONE)");
        Q.check(!Q.ftHas("THE WAY IS LIT"), "1A ENERGY: `THE WAY IS LIT` not shown before DONE");
        for (int i = 0; i < 60 && Q.mod.getMirrorState() != ch3::MIRROR_DONE; ++i) Q.step();
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_DONE, "1A: ENERGY ends -> DONE");
        Q.check(Q.frame - fTrigger == 582, "1A: total cinematic exactly 582 frames (30+300+40+44+84+84)");
        Q.check(Q.mod.getMirrorTotalTimer() == ch3::MIRROR_TOTAL_FRAMES, "1A: totalTimer == MIRROR_TOTAL_FRAMES (582)");
    }

    // ---- DONE: door lit/open, cracks persist, THE WAY IS LIT, prompt THE MIRROR IS CRACKED ----
    {
        Q.step(6);
        Q.shot("room_1A_mirror_done", "1A mirror done — cracked mirror (no shatter), green conduit complete, N door lit/open (pair1), `THE WAY IS LIT`, prompt THE MIRROR IS CRACKED");
        conduitDone = Q.regionStat(436, 96, 612, 190);
        doorDone = Q.regionStat(366, 58, 434, 96);
        int brightDone = Q.brightPixels(272, 156, 528, 320, 140.0);
        Q.checkRange(doorDone.lum, doorShadow.lum + 60.0, 999.0, "1A DONE: N door lights emerald vs pre-energy");
        Q.checkRange(doorDone.g - doorDone.r, 50.0, 999.0, "1A DONE: lit N door emerald (g - r > 50)");
        Q.checkRange(doorDone.g - doorDone.b, 8.0, 999.0, "1A DONE: lit N door emerald (g - b > 8)");
        Q.checkRange(doorDone.lum - doorMid.lum, 35.0, 999.0, "1A DONE: door lights only when conduit completes (done lum - mid lum > 35)");
        Q.checkRange(doorDone.g - doorDone.r, doorMid.g - doorMid.r + 30.0, 999.0, "1A DONE: door turns emerald vs conduit-mid (g-r jump > 30)");
        Q.checkRange(conduitDone.g - conduitDone.r, 10.0, 999.0, "1A DONE: conduit envelope green (g - r > 10)");
        Q.checkRange(conduitDone.lum, conduitShadow.lum + 15.0, 999.0, "1A DONE: conduit envelope lit vs pre-energy (lum > pre+15)");
        Q.check(brightDone > 800, "1A DONE: cracks persist after completion (bright pixels > 800)");
        Q.check(std::abs(brightDone - brightShadow) < 900, "1A DONE: crack pixel count matches shadow state (no shatter / no regression)");
        Q.check(Q.mod.isMirrorDone() && Q.mod.getMirrorState() == ch3::MIRROR_DONE, "1A DONE: mirror done");
        Q.check(Q.mod.isMirrorDoorLit(), "1A DONE: N door lit");
        Q.check((Q.mod.getOpenLocks() & B1) != 0, "1A DONE: pair1 opens exactly at DONE");
        Q.check(Q.mod.getMirrorCrack() >= 0.999 && Q.mod.getMirrorCrack() <= 1.0, "1A DONE: radial cracks persist (never shatter)");
        Q.check(Q.mod.getMirrorEnergy() >= 0.999, "1A DONE: conduit fully filled");
        Q.check(Q.ftHas("THE WAY IS LIT"), "1A DONE: `THE WAY IS LIT` feedback");
        Q.checkPrompt("THE MIRROR IS CRACKED", "1A DONE: prompt THE MIRROR IS CRACKED");
        Q.check(Q.mod.getRoomId() == ch3::R_1A, "1A DONE: still in 1A");
    }
    {
        // persistence: walk away (prompt clears), come back: cracks + door stay
        Q.walkTo(600.0, 430.0);
        Q.step(10);
        Q.shot("room_1A_done_far", "1A done (far) — cracked mirror and lit conduit/door persist; prompt clears outside mirror range");
        Q.checkPrompt("", "1A done far: prompt cleared outside mirror range");
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_DONE && Q.mod.getMirrorCrack() >= 0.999, "1A done far: cracks persist");
        Q.check((Q.mod.getOpenLocks() & B1) != 0 && Q.mod.isMirrorDoorLit(), "1A done far: pair1 stays open, door stays lit");
    }

    // ---- TAB is blocked during the mirror cinematic; leaving 1A cancels without opening pair1 ----
    {
        Q.fresh();
        Q.mod.qaSetMapFlags(true, true);
        Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 470.0);
        Q.step(12);
        Q.pressShift();
        Q.step(8);
        Q.check(Q.mod.isMirrorCinematic(), "1A map guard: cinematic active");
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step(); Q.clearKeys(); Q.step(2);
        Q.check(!Q.mod.isMapOpen(), "1A map guard: TAB cannot open the map overlay during the mirror cinematic");
        Q.mod.qaTeleportRoom(ch3::R_1C, -1.0, -1.0);
        Q.step(4);
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_IDLE && Q.mod.getMirrorCrack() == 0.0, "1A cancel: leaving during cinematic resets mirror to IDLE");
        Q.check((Q.mod.getOpenLocks() & B1) == 0 && !Q.mod.isMirrorDoorLit(), "1A cancel: pair1 stays sealed, door stays unlit");
    }

    // =======================================================================
    // 1B THE GLASS BRIDGE — enter from the lit 1A N door
    // =======================================================================
    printf("\n== 1B THE GLASS BRIDGE (dual crystals) ==\n");
    {
        // We are in the cancelled run's 1C state -> restart 1A and run the real cinematic (fast step-to-DONE)
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 470.0);
        Q.step(10);
        Q.pressShift();
        for (int i = 0; i < 700 && Q.mod.getMirrorState() != ch3::MIRROR_DONE; ++i) Q.step();
        Q.check(Q.mod.isMirrorDone() && (Q.mod.getOpenLocks() & B1) != 0, "1B entry setup: 1A mirror DONE (real Shift cinematic, 582f)");
        Q.walkTo(590.0, 430.0);
        Q.walkTo(590.0, 120.0);
        bool entered = Q.enterDoorNorth(400.0);
        Q.check(entered && Q.mod.getRoomId() == ch3::R_1B, "1B: real N-door entry from 1A (pair1 open) -> room 1B");
        Q.step(4);
        Q.shot("room_1B_enter", "1B enter — walked through 1A's lit N door; title card THE GLASS BRIDGE, spawn (400,508)");
        Q.check(std::fabs(Q.mod.getPx() - 400.0) < 2.0 && std::fabs(Q.mod.getPy() - 508.0) < 3.0, "1B: spawn from 1A at (400,508)");
        Q.check(Q.mod.qaActiveEnemyCount() == 0, "1B: zero enemies (all Popos removed)");
        Q.check((Q.mod.getOpenLocks() & B2) == 0, "1B: pair2 (N door) sealed on entry");
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_DONE, "1B: 1A mirror state persists (DONE)");
        Q.checkPrompt("", "1B spawn: no prompt");

        Q.step(100);                     // let the title toast fade
        Q.shot("room_1B_crystals_idle", "1B idle — restored deep violet/cyan void both sides (mist + stars + floating shards, raised rim, evenly spaced broken-glass teeth on the top/bottom pit rims, clear of the bridge opening), wall mirrors L/R, dim Crystal-20s on their sockets, curving cables, dim Crystal-8 blocking the bridge; no enemies");
        pitIdle = Q.regionStat(90, 260, 190, 360);
        floorIdle = Q.regionStat(370, 396, 430, 414);
        int starsL = Q.brightPixels(90, 260, 190, 360, 90.0);
        int starsR = Q.brightPixels(600, 260, 700, 360, 90.0);
        int teethTopL = Q.brightPixels(70, 230, 330, 250, 140.0);
        int teethTopR = Q.brightPixels(470, 230, 730, 250, 140.0);
        int teethBotL = Q.brightPixels(70, 378, 330, 398, 140.0);
        int teethBotR = Q.brightPixels(470, 378, 730, 398, 140.0);
        int gapTop = Q.brightPixels(372, 230, 428, 250, 140.0);
        int gapBot = Q.brightPixels(372, 378, 428, 398, 140.0);
        wmIdleL = Q.regionStat(140, 112, 200, 198);
        wmIdleR = Q.regionStat(600, 112, 660, 198);
        c20IdleL = Q.regionStat(118, 430, 162, 474);
        c20IdleR = Q.regionStat(638, 430, 682, 474);
        c8Idle = Q.regionStat(378, 292, 422, 336);
        pipeAIdle = Q.regionStat(150, 480, 380, 516);
        pipeBIdle = Q.regionStat(440, 480, 660, 516);
        heartPipeIdle = Q.regionStat(386, 108, 436, 300);
        doorIdle = Q.regionStat(366, 58, 434, 96);
        Q.checkRange(pitIdle.lum, 9.0, 22.0, "1B void: deep violet/cyan abyss, not black (pit lum 9..22)");
        Q.checkRange(pitIdle.b - pitIdle.r, 10.0, 999.0, "1B void: blue/violet dominant (b - r > 10)");
        Q.checkRange(pitIdle.b - pitIdle.g, 6.0, 999.0, "1B void: cool blue tint over green (b - g > 6; mist/depth)");
        Q.check(starsL >= 20 && starsR >= 20, "1B void: stars / floating shards present in the abyss (bright pixels >= 20 in each pit sample)");
        Q.checkRange(floorIdle.lum, pitIdle.lum + 15.0, 999.0, "1B: walkable bridge deck is clearly brighter than the void (deck lum > pit+15)");
        Q.check(teethTopL > 250 && teethTopR > 250, "1B rim: broken-glass teeth present along the top rims of both pits");
        Q.check(teethBotL > 120 && teethBotR > 120, "1B rim: broken-glass teeth present along the bottom rims of both pits");
        Q.check(gapTop < 15 && gapBot < 15, "1B rim: optimised teeth stay out of the bridge opening (gap bright pixels < 15)");
        Q.checkRange(wmIdleL.lum, 0.0, 32.0, "1B idle: left wall mirror dark at spawn (lum < 32)");
        Q.checkRange(wmIdleR.lum, 0.0, 32.0, "1B idle: right wall mirror dark at spawn (lum < 32)");
        Q.checkPrompt("", "1B idle: no prompt at spawn");
        Q.check(Q.mod.getCrystal20Hits(0) == 0 && Q.mod.getCrystal20Hits(1) == 0, "1B idle: both Crystal-20 at 0/20");
        Q.check(Q.mod.getCrystal20State(0) == ch3::CRYSTAL_NODE_IDLE && Q.mod.getCrystal20State(1) == ch3::CRYSTAL_NODE_IDLE, "1B idle: Crystal-20 state IDLE");
        Q.check(!Q.mod.isCrystal8Full() && Q.mod.isCrystal8Solid() && Q.mod.getCrystal8Progress() == 0.0, "1B idle: Crystal-8 dim, solid, 0/40");
        Q.check(Q.mod.getWallMirrorNear(0) < 0.05 && Q.mod.getWallMirrorNear(1) < 0.05, "1B idle: wall mirrors dark at spawn");
        Q.check(Q.mod.qaActiveEnemyCount() == 0, "1B idle: still zero enemies");
    }

    // ---- Crystal-8 blocks the bridge before full; absorbs basic shots; prompt dim ----
    {
        Q.walkTo(400.0, 430.0);
        Q.step(8);
        Q.checkPrompt("FEED BOTH CRYSTALS - THE HEART IS DIM", "1B near Crystal-8: prompt FEED BOTH CRYSTALS - THE HEART IS DIM");
        Q.face(1);
        Q.holdFire(16);
        Q.step(2);
        Q.shot("room_1B_heart_absorb", "1B heart dim — basic shots at the dim Crystal-8 are absorbed (`FEED THE OUTER CRYSTALS`), no progress; prompt FEED BOTH CRYSTALS - THE HEART IS DIM");
        Q.check(Q.ftHas("FEED THE OUTER CRYSTALS"), "1B absorb: `FEED THE OUTER CRYSTALS` hint on hitting the dim heart");
        Q.check(Q.mod.getCrystal20Hits(0) == 0 && Q.mod.getCrystal20Hits(1) == 0 && Q.mod.getCrystal8Progress() == 0.0, "1B absorb: no charge from hitting Crystal-8");
        Q.step(16);
        bool crossed = Q.walkTo(400.0, 300.0, 320);
        Q.step(6);
        Q.shot("room_1B_blocked", "1B blocked — Crystal-8 (not yet awakened) blocks the bridge; player stopped at y≈357; prompt FEED BOTH CRYSTALS - THE HEART IS DIM");
        Q.check(!crossed, "1B: Crystal-8 blocks the bridge before the heart is full");
        Q.check(Q.mod.getPy() > 345.0 && Q.mod.getPy() < 370.0, "1B: blocked just south of Crystal-8 (y≈357; solid radius 26+9)");
        Q.check(Q.mod.isCrystal8Solid(), "1B: Crystal-8 solid while dim");
        Q.checkPrompt("FEED BOTH CRYSTALS - THE HEART IS DIM", "1B blocked: dim-heart prompt");
    }

    // ---- left Crystal-20: near prompt -> real Space shots -> photons -> decay -> full ----
    {
        Q.walkPath((QA::Pt[]){ QA::Pt(400, 430), QA::Pt(300, 520), QA::Pt(140, 520) }, 3);
        Q.face(1);
        Q.step(6);
        Q.shot("room_1B_crystal20_near", "1B Crystal-20 near — left Crystal-20 dim on its socket; prompt [SPACE] SHOOT THE CRYSTAL - 0 / 20");
        Q.checkPrompt("[SPACE] SHOOT THE CRYSTAL - 0 / 20", "1B left Crystal-20: prompt 0 / 20");
        Q.check(Q.mod.getCrystal20Hits(0) == 0, "1B left Crystal-20: 0 hits before firing");
        Q.check(std::fabs(Q.mod.getPx() - 140.0) < 3.0 && Q.mod.getPy() > 505.0, "1B: shooting spot (140,520)");

        // 7 hits: photons in flight along the cable, prompt counts up
        bool ok7 = Q.shootUntilCrystal20(0, 7);
        Q.shot("room_1B_photon_mid", "1B photon mid — real shots: 7/20 on the left Crystal-20, green photons travelling along the cable toward Crystal-8; prompt counts 7 / 20");
        c20ChargedL = Q.regionStat(118, 430, 162, 474);
        Q.checkRange(c20ChargedL.lum, c20IdleL.lum + 60.0, 999.0, "1B firing: left Crystal-20 brightens while charging (lum > idle+60)");
        Q.check(ok7 && Q.mod.getCrystal20Hits(0) == 7, "1B firing: 7 hits landed (12f cooldown)");
        Q.check(Q.mod.getCrystalPhotonCount() >= 1, "1B firing: green photon(s) in flight on the pipe");
        Q.check(Q.mod.getCrystal20Charge(0) < 7.0, "1B firing: some photons still in flight (arrived < hits)");
        Q.check(Q.mod.getCrystal20State(0) == ch3::CRYSTAL_NODE_CHARGING, "1B firing: Crystal-20 state CHARGING");
        {
            char exp[64];
            snprintf(exp, sizeof(exp), "[SPACE] SHOOT THE CRYSTAL - %d / 20", Q.mod.getCrystal20Hits(0));
            Q.checkPrompt(exp, "1B firing: dynamic prompt matches current hit count");
        }

        // --- stop mid-way: 42f idle grace -> DRAIN (hits reset, photons retreat, ENERGY RECALLED) ---
        bool ok10 = Q.shootUntilCrystal20(0, 10);
        Q.check(ok10 && Q.mod.getCrystal20Hits(0) == 10, "1B decay setup: 10 hits on left Crystal-20");
        Q.clearKeys();
        Q.step(41);
        Q.check(Q.mod.getCrystal20State(0) == ch3::CRYSTAL_NODE_CHARGING && Q.mod.getCrystal20IdleTimer(0) == 41, "1B decay: still CHARGING at idle 41f (grace = 42f)");
        Q.check(Q.mod.getCrystal20Hits(0) == 10, "1B decay: hits preserved during idle grace");
        Q.step(1);
        Q.check(Q.mod.isCrystal20Draining(0) && Q.mod.getCrystal20Hits(0) == 0, "1B decay: DRAIN starts at idle 42f, hits reset to 0 immediately");
        Q.check(Q.mod.getCrystalRetreatPhotonCount() >= 1, "1B decay: retreat photons spawned (Crystal-8 -> Crystal-20)");
        Q.step(6);
        Q.shot("room_1B_energy_recall", "1B energy recalled — stopped attacking: left Crystal-20 drains fast, photons retreat from Crystal-8 to it, progress resets; prompt ENERGY RECALLED - SHOOT TO REFILL");
        c20RecallL = Q.regionStat(118, 430, 162, 474);
        Q.checkRange(c20RecallL.lum, 0.0, c20ChargedL.lum - 50.0, "1B recall: left Crystal-20 dims during DRAIN (lum < charging-50)");
        Q.checkRange(c20RecallL.lum, c20IdleL.lum, 999.0, "1B recall: crystal still slightly lit while draining (lum > idle)");
        Q.check(Q.mod.isCrystal20Draining(0), "1B decay: DRAIN state during capture");
        Q.check(Q.mod.getCrystalRetreatPhotonCount() >= 1, "1B decay: retreat photons visible mid-flight");
        Q.check(Q.mod.getCrystal20Charge(0) > 0.0 && Q.mod.getCrystal20Charge(0) < 10.0, "1B decay: charge decaying from drainFrom=10");
        Q.check(Q.ftHas("ENERGY RECALLED"), "1B decay: `ENERGY RECALLED` float");
        Q.checkPrompt("ENERGY RECALLED - SHOOT TO REFILL", "1B decay: prompt ENERGY RECALLED - SHOOT TO REFILL");
        Q.check(!Q.mod.isCrystal8Full() && Q.mod.getCrystal8Progress() < 0.25, "1B decay: heart still dim, progress falls back");
        for (int i = 0; i < 40 && Q.mod.getCrystal20State(0) != ch3::CRYSTAL_NODE_IDLE; ++i) Q.step();
        Q.step(2);
        Q.check(Q.mod.getCrystal20State(0) == ch3::CRYSTAL_NODE_IDLE && Q.mod.getCrystal20Hits(0) == 0 && Q.mod.getCrystal20Charge(0) == 0.0, "1B decay: back to IDLE 0/20 and 0 charge after 24f drain");
        Q.check(Q.mod.getCrystal8Progress() == 0.0, "1B decay: progress fully reset to 0");
        Q.checkPrompt("[SPACE] SHOOT THE CRYSTAL - 0 / 20", "1B decay done: prompt back to 0 / 20");

        // --- real 20-hit fill: full locked, 50%, pipe full ---
        bool ok20 = Q.shootUntilCrystal20(0, 20);
        Q.check(ok20 && Q.mod.getCrystal20Hits(0) == 20 && Q.mod.isCrystal20Full(0), "1B fill: 20 hits -> Crystal-20 FULL");
        Q.check(Q.mod.getCrystal20State(0) == ch3::CRYSTAL_NODE_FULL, "1B fill: state FULL at 20/20");
        Q.check(Q.mod.getCrystal20Charge(0) < 20.0, "1B fill: last photons still in flight right after hit #20");
        for (int i = 0; i < 40 && Q.mod.getCrystal20Charge(0) < 20.0; ++i) Q.step();
        Q.step(2);
        Q.check(std::fabs(Q.mod.getCrystal20Charge(0) - 20.0) < 0.001, "1B fill: all 20 photons arrived (charge 20)");
        Q.check(std::fabs(Q.mod.getCrystal8Progress() - 0.5) < 0.01, "1B fill: one Crystal-20 full = 50% heart progress");
        Q.shot("room_1B_crystal_one_full", "1B crystal one full — left Crystal-20 fully lit (20/20, locked), its cable full of green energy, Crystal-8 at 50%; prompt CRYSTAL 20 IS FULL");
        c20FullL = Q.regionStat(118, 430, 162, 474);
        pipeAFull = Q.regionStat(150, 480, 380, 516);
        c8Half = Q.regionStat(378, 292, 422, 336);
        Q.checkRange(c20FullL.lum, c20IdleL.lum + 70.0, 999.0, "1B one full: left Crystal-20 lights up strongly (lum > idle+70)");
        Q.checkRange(pipeAFull.lum, pipeAIdle.lum + 20.0, 999.0, "1B one full: cable A fills with green light (envelope lum > idle+20)");
        Q.checkRange(pipeAFull.g - pipeAFull.r, 16.0, 999.0, "1B one full: cable A green (envelope g - r > 16)");
        Q.checkRange(c8Half.lum, c8Idle.lum + 30.0, 999.0, "1B one full: Crystal-8 brightens to 50% (c8 centre lum > idle+30)");
        Q.checkPrompt("CRYSTAL 20 IS FULL", "1B one full: prompt CRYSTAL 20 IS FULL");
        Q.check(Q.ftHas("CRYSTAL 20 CHARGED"), "1B one full: `CRYSTAL 20 CHARGED` float");
        Q.check(Q.mod.getCrystal8TotalHits() == 20 && Q.mod.getCrystal8TotalCharge() == 20, "1B one full: 20/40 hits & 20/40 arrived");
        Q.check(!Q.mod.isCrystal8Full() && Q.mod.isCrystal8Solid() && (Q.mod.getOpenLocks() & B2) == 0, "1B one full: heart not full, bridge still blocked, pair2 sealed");

        // --- extra shots at the full Crystal-20 are ignored (ALREADY FULL) ---
        Q.holdFire(34);
        Q.shot("room_1B_full_locked", "1B full locked — shooting the full Crystal-20 is ignored (`ALREADY FULL`), 20-hit cap holds, prompt CRYSTAL 20 IS FULL");
        Q.check(Q.mod.getCrystal20Hits(0) == 20 && Q.mod.getCrystal20State(0) == ch3::CRYSTAL_NODE_FULL, "1B lock: full Crystal-20 stays at 20/20 (no overflow)");
        Q.check(Q.ftHas("ALREADY FULL"), "1B lock: `ALREADY FULL` feedback on hitting a full Crystal-20");
        Q.check(std::fabs(Q.mod.getCrystal8Progress() - 0.5) < 0.01, "1B lock: progress unchanged at 50%");
        Q.check(Q.mod.getCrystal20State(1) == ch3::CRYSTAL_NODE_IDLE && Q.mod.getCrystal20Hits(1) == 0, "1B lock: right Crystal-20 untouched");
    }

    // ---- right Crystal-20: real shots -> 8 hits -> 20 hits -> heart full -> conduit -> door ----
    {
        Q.face(2);
        Q.walkPath((QA::Pt[]){ QA::Pt(300, 520), QA::Pt(500, 520), QA::Pt(660, 520) }, 3);
        Q.face(1);
        Q.step(6);
        Q.checkPrompt("[SPACE] SHOOT THE CRYSTAL - 0 / 20", "1B right Crystal-20: prompt 0 / 20");
        bool ok8 = Q.shootUntilCrystal20(1, 8);
        Q.shot("room_1B_second_crystal", "1B second crystal — right Crystal-20 at 8/20 with photons along its cable; left is full/locked; Crystal-8 at ~2/3; prompt 8 / 20");
        c20RSecond = Q.regionStat(638, 430, 682, 474);
        pipeBSecond = Q.regionStat(440, 480, 660, 516);
        Q.checkRange(c20RSecond.lum, c20IdleR.lum + 60.0, 999.0, "1B second crystal: right Crystal-20 lights up while charging (lum > idle+60)");
        Q.checkRange(pipeBSecond.lum, pipeBIdle.lum + 18.0, 999.0, "1B second crystal: cable B starts filling (envelope lum > idle+18)");
        Q.checkRange(pipeBSecond.g - pipeBSecond.r, 14.0, 999.0, "1B second crystal: cable B green (envelope g - r > 14)");
        Q.check(ok8 && Q.mod.getCrystal20Hits(1) == 8, "1B second crystal: 8 hits on right Crystal-20");
        Q.check(Q.mod.getCrystalPhotonCount() >= 1, "1B second crystal: photons in flight on the right pipe");
        {
            double pr = Q.mod.getCrystal8Progress();
            Q.check(pr > 0.5 && pr < 0.8, "1B second crystal: progress between 50% and 80%");
            char exp[64];
            snprintf(exp, sizeof(exp), "[SPACE] SHOOT THE CRYSTAL - %d / 20", Q.mod.getCrystal20Hits(1));
            Q.checkPrompt(exp, "1B second crystal: dynamic prompt matches hit count");
        }

        // finish right crystal -> heart full; walk straight into the heart prompt ring while the conduit fills
        bool ok20b = Q.shootUntilCrystal20(1, 20);
        Q.check(ok20b && Q.mod.getCrystal20Hits(1) == 20 && Q.mod.isCrystal20Full(1), "1B both full: right Crystal-20 reaches 20/20");
        bool walkFed = Q.walkTo(520.0, 420.0, 400);
        Q.shot("room_1B_both_full", "1B both full — both Crystal-20s at 20/20, Crystal-8 heart awakens (40/40) and starts its slow uneven spin; heart→N-door conduit ~72% full; prompt THE HEART FEEDS THE SPAN");
        c20RFull = Q.regionStat(638, 430, 682, 474);
        c8Full = Q.regionStat(378, 292, 422, 336);
        pipeBFull = Q.regionStat(440, 480, 660, 516);
        heartPipeFull = Q.regionStat(386, 108, 436, 300);
        doorFull = Q.regionStat(366, 58, 434, 96);
        Q.checkRange(c20RFull.lum, c20IdleR.lum + 60.0, 999.0, "1B both full: right Crystal-20 stays lit (lum > idle+60)");
        Q.checkRange(c8Full.lum, c8Idle.lum + 90.0, 999.0, "1B both full: Crystal-8 heart fully awake (centre lum > idle+90)");
        Q.checkRange(pipeBFull.lum, pipeBIdle.lum + 18.0, 999.0, "1B both full: cable B green (envelope lum > idle+18)");
        Q.checkRange(pipeBFull.g - pipeBFull.r, 14.0, 999.0, "1B both full: cable B green (envelope g - r > 14)");
        Q.checkRange(heartPipeFull.lum, heartPipeIdle.lum + 25.0, 999.0, "1B both full: heart->door cable filling (envelope lum > idle+25)");
        Q.checkRange(heartPipeFull.g - heartPipeFull.r, 18.0, 999.0, "1B both full: heart->door cable green (envelope g - r > 18)");
        Q.checkRange(doorFull.lum, doorIdle.lum + 20.0, 999.0, "1B both full: conduit reaches the door area (door lum > idle+20)");
        Q.check(walkFed, "1B both full: walked to (520,420) (outside R1, inside prompt ring)");
        Q.check(Q.mod.isCrystal8Full() && Q.mod.getCrystal8TotalHits() == 40 && Q.mod.getCrystal8TotalCharge() == 40, "1B both full: 40/40 hits & arrived, heart full");
        Q.check(Q.mod.getCrystal8SpinMode() == ch3::CRYSTAL_SPIN_SLOW, "1B both full: slow spin mode outside range 1");
        Q.check(Q.mod.getCrystal8DoorEnergy() > 0.35 && Q.mod.getCrystal8DoorEnergy() < 1.0, "1B both full: heart->door conduit mid/late fill (0.35..1.0)");
        Q.check(!Q.mod.isCrystal8DoorLit() && (Q.mod.getOpenLocks() & B2) == 0, "1B both full: door still dark, pair2 still sealed while conduit fills");
        Q.check(Q.ftHas("THE HEART AWAKENS"), "1B both full: `THE HEART AWAKENS` feedback");
        Q.checkPrompt("THE HEART FEEDS THE SPAN", "1B both full: prompt THE HEART FEEDS THE SPAN");
        Q.check(Q.mod.getCrystal20State(0) == ch3::CRYSTAL_NODE_FULL && Q.mod.getCrystal20State(1) == ch3::CRYSTAL_NODE_FULL, "1B both full: both Crystal-20s FULL and locked");

        // door lit / pair2 open
        for (int i = 0; i < 90 && !Q.mod.isCrystal8DoorLit(); ++i) Q.step();
        Q.step(6);
        Q.shot("room_1B_door_lit", "1B door lit — conduit reaches the N door: pair2 opens, `THE SPAN IS LIT`, door lit emerald; prompt THE HEART IS AWAKE - THE SPAN IS LIT");
        doorLit = Q.regionStat(366, 58, 434, 96);
        heartPipeLit = Q.regionStat(386, 108, 436, 300);
        c8Done = Q.regionStat(378, 292, 422, 336);
        Q.checkRange(doorLit.lum, doorIdle.lum + 60.0, 999.0, "1B door lit: N door lights emerald vs idle (lum > idle+60)");
        Q.checkRange(doorLit.g - doorLit.r, 50.0, 999.0, "1B door lit: emerald door (g - r > 50)");
        Q.checkRange(doorLit.g - doorLit.b, 8.0, 999.0, "1B door lit: emerald door (g - b > 8)");
        Q.checkRange(doorLit.lum - doorFull.lum, 25.0, 999.0, "1B door lit: brighter than conduit-mid state (lit lum - mid lum > 25)");
        Q.checkRange(doorLit.g - doorLit.r, doorFull.g - doorFull.r + 25.0, 999.0, "1B door lit: emerald jump vs conduit-mid state (g-r +25)");
        Q.checkRange(heartPipeLit.lum, heartPipeIdle.lum + 30.0, 999.0, "1B door lit: heart->door cable fully lit (envelope lum > idle+30)");
        Q.checkRange(heartPipeLit.g - heartPipeLit.r, 20.0, 999.0, "1B door lit: heart->door cable green (envelope g - r > 20)");
        Q.checkRange(c8Done.lum, c8Idle.lum + 90.0, 999.0, "1B door lit: Crystal-8 stays fully awake (lum > idle+90)");
        Q.check(Q.mod.isCrystal8DoorLit(), "1B door: conduit full -> N door lit");
        Q.check((Q.mod.getOpenLocks() & B2) != 0, "1B door: pair2 opens only after the Crystal-8 conduit completes");
        Q.check(Q.ftHas("THE SPAN IS LIT"), "1B door: `THE SPAN IS LIT` feedback");
        Q.checkPrompt("THE HEART IS AWAKE - THE SPAN IS LIT", "1B door lit: prompt THE HEART IS AWAKE - THE SPAN IS LIT");
        Q.check(Q.mod.getCrystal8SpinMode() == ch3::CRYSTAL_SPIN_SLOW, "1B door lit: still slow spin at (520,420) (dist ~156 > R1)");
    }

    // ---- range 1: fast spin ----
    {
        Q.walkTo(400.0, 455.0);
        Q.step(10);
        Q.shot("room_1B_fast_spin", "1B fast spin — player enters range 1 (R=150): Crystal-8 spins up to fast; prompt THE HEART IS AWAKE - THE SPAN IS LIT");
        Q.check(Q.mod.getCrystal8SpinMode() == ch3::CRYSTAL_SPIN_FAST, "1B range1: fast spin inside R=150 (outside R=88)");
        Q.check(Q.mod.isCrystal8Solid(), "1B range1: Crystal-8 still solid between ranges");
        Q.checkPrompt("THE HEART IS AWAKE - THE SPAN IS LIT", "1B fast spin: prompt awake");
    }

    // ---- range 2: split into 8 pyramids, bridge passable ----
    {
        Q.walkTo(400.0, 396.0);
        Q.step(24);
        Q.shot("room_1B_core_split", "1B core split — player enters range 2 (R=88): Crystal-8 splits into 8 pyramids (22f) and opens the bridge; prompt THE HEART MAKES WAY");
        c8Split = Q.regionStat(378, 292, 422, 336);
        Q.checkRange(c8Split.lum, c8Idle.lum + 25.0, c8Full.lum - 20.0, "1B split: centre dims as 8 pyramids leave (idle+25 < centre lum < full-20)");
        Q.check(Q.mod.getCrystal8SpinMode() == ch3::CRYSTAL_SPIN_SPLIT, "1B range2: spin mode SPLIT");
        Q.check(Q.mod.isCrystal8SplitTarget() && Q.mod.getCrystal8Split() > 0.9, "1B range2: split target set & pyramids fully dispersed (>0.9)");
        Q.check(!Q.mod.isCrystal8Solid(), "1B range2: Crystal-8 passable while split");
        Q.checkPrompt("THE HEART MAKES WAY", "1B split: prompt THE HEART MAKES WAY");
        Q.check(Q.mod.qaActiveEnemyCount() == 0, "1B split: still zero enemies");

        // walk through the opened bridge to the north side
        bool crossed = Q.walkTo(400.0, 190.0, 500);
        Q.shot("room_1B_recombine", "1B recombine — player crossed the bridge through the split crystal and left range 2: the 8 pyramids gather back into Crystal-8; prompt THE HEART MAKES WAY");
        c8Recombine = Q.regionStat(378, 292, 422, 336);
        Q.checkRange(c8Recombine.lum, c8Idle.lum + 90.0, 999.0, "1B recombine: bright Crystal-8 re-forming at centre (lum > idle+90)");
        Q.check(crossed && Q.mod.getPy() < 250.0, "1B: crossed the bridge through the split Crystal-8 (py<250)");
        Q.check(!Q.mod.isCrystal8SplitTarget(), "1B recombine: leaving range 2 clears the split target");
        Q.check(Q.mod.getCrystal8Split() > 0.02 && Q.mod.getCrystal8Split() < 1.0, "1B recombine: pyramids recombining (split between 0 and 1)");
        Q.check(Q.mod.getCrystal8SpinMode() == ch3::CRYSTAL_SPIN_FAST, "1B recombine: fast spin in range 1");
        Q.checkPrompt("THE HEART MAKES WAY", "1B recombine: prompt THE HEART MAKES WAY while recombining");

        for (int i = 0; i < 40 && !(Q.mod.getCrystal8Split() <= 0.0 && Q.mod.isCrystal8Solid()); ++i) Q.step();
        Q.step(2);
        Q.shot("room_1B_recombined", "1B recombined — 8 pyramids fully reformed into Crystal-8 (solid again), fast spin in range 1; prompt THE HEART IS AWAKE - THE SPAN IS LIT");
        c8Recombined = Q.regionStat(378, 292, 422, 336);
        Q.checkRange(c8Recombined.lum, c8Idle.lum + 90.0, 999.0, "1B recombined: full Crystal-8 bright again (lum > idle+90)");
        Q.check(Q.mod.getCrystal8Split() == 0.0 && Q.mod.isCrystal8Solid(), "1B recombined: Crystal-8 solid again after recombining");
        Q.check(Q.mod.getCrystal8SpinMode() == ch3::CRYSTAL_SPIN_FAST, "1B recombined: fast spin (still in range 1)");
        Q.checkPrompt("THE HEART IS AWAKE - THE SPAN IS LIT", "1B recombined: prompt awake");
    }

    // ---- wall mirrors: reflection appears when near ----
    {
        Q.walkTo(300.0, 200.0);
        Q.walkTo(170.0, 222.0, 300);
        Q.step(100);
        Q.shot("room_1B_wall_mirror_left", "1B left wall mirror — player near (170,222): Bryssa's reflection appears in the left wall mirror (170,160); prompt none");
        wmLNear = Q.regionStat(140, 112, 200, 198);
        wmRInLeft = Q.regionStat(600, 112, 660, 198);
        Q.checkRange(wmLNear.lum, wmIdleL.lum + 15.0, 999.0, "1B wall mirror L: glass lights up with reflection (lum > idle+15)");
        Q.checkRange(wmRInLeft.lum, 0.0, wmIdleR.lum + 6.0, "1B wall mirror L: right mirror stays dark (lum <= idle+6)");
        Q.check(Q.mod.getWallMirrorNear(0) > 0.65, "1B wall mirror L: reflection strength > 0.65 when near");
        Q.check(Q.mod.getWallMirrorNear(1) < 0.1, "1B wall mirror L: right mirror stays dark");
        Q.checkPrompt("", "1B wall mirror L: no prompt");

        Q.walkTo(400.0, 222.0);
        Q.walkTo(630.0, 222.0, 400);
        Q.step(100);
        Q.shot("room_1B_wall_mirror_right", "1B right wall mirror — player near (630,222): Bryssa's reflection appears in the right wall mirror (630,160); left mirror dark");
        wmRNear = Q.regionStat(600, 112, 660, 198);
        wmLInRight = Q.regionStat(140, 112, 200, 198);
        Q.checkRange(wmRNear.lum, wmIdleR.lum + 15.0, 999.0, "1B wall mirror R: glass lights up with reflection (lum > idle+15)");
        Q.checkRange(wmLInRight.lum, 0.0, wmIdleL.lum + 6.0, "1B wall mirror R: left mirror fades back to dark (lum <= idle+6)");
        Q.check(Q.mod.getWallMirrorNear(1) > 0.65, "1B wall mirror R: reflection strength > 0.65 when near");
        Q.check(Q.mod.getWallMirrorNear(0) < 0.1, "1B wall mirror R: left mirror fades back to dark");
        Q.checkPrompt("", "1B wall mirror R: no prompt");
    }

    // ---- north end: slow spin + lit door; real entry into 1C ----
    {
        Q.walkTo(400.0, 222.0);
        Q.walkTo(400.0, 162.0, 300);
        Q.step(12);
        Q.shot("room_1B_span_lit", "1B span lit — at the north end: recombined Crystal-8 in slow uneven spin, green conduit full into the lit N door, prompt THE HEART IS AWAKE - THE SPAN IS LIT");
        Q.check(Q.mod.getCrystal8SpinMode() == ch3::CRYSTAL_SPIN_SLOW, "1B span lit: slow Bezier spin outside range 1 (dist ~158)");
        Q.check(Q.mod.isCrystal8Solid() && Q.mod.getCrystal8Split() == 0.0, "1B span lit: recombined crystal solid");
        Q.check(Q.mod.isCrystal8DoorLit() && (Q.mod.getOpenLocks() & B2) != 0, "1B span lit: door lit, pair2 open");
        Q.checkPrompt("THE HEART IS AWAKE - THE SPAN IS LIT", "1B span lit: prompt awake at north end");
        bool entered1C = Q.enterDoorNorth(400.0);
        Q.check(entered1C && Q.mod.getRoomId() == ch3::R_1C, "1B: real N-door entry (pair2 open) -> room 1C");
        Q.check(Q.mod.isRoomVisited(ch3::R_1B), "1B: room visited flag set");
    }
}

// ===========================================================================
// ROOMS
// ===========================================================================
static void tour_rooms(QA& Q) {
    printf("\n== rooms ==\n");
    // ---- 1A + 1B (redesigned): giant mirror cinematic + dual-crystal bridge ----
    tour_1A_1B(Q);
    // ---- 1C ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1C, -1, -1, 100);
        Q.shot("room_1C_orbs", "1C THE ROLLING GALLERY — iron orbs, giant orb, shard chest, E small-key door");
    }
    // ---- 1D: before, switches, skulls, cannon pickup ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1D, -1, -1, 132);
        Q.shot("room_1D_before", "1D THE HALL OF REFLECTION — 6 pots, big chest, sleeping Eyegores, W/E doors sealed");
        Q.walkPath((QA::Pt[]){ QA::Pt(400, 400), QA::Pt(260, 340), QA::Pt(240, 315) }, 3);
        Q.aimFire(170.0, 315.0, 20);
        Q.walkTo(170.0, 315.0);
        Q.walkPath((QA::Pt[]){ QA::Pt(170, 380), QA::Pt(300, 380), QA::Pt(500, 380), QA::Pt(560, 315) }, 4);
        Q.aimFire(630.0, 315.0, 20);
        Q.walkTo(630.0, 315.0);
        Q.step(8);
        Q.shot("room_1D_switches", "1D — both side pots broken & switches pressed (locks 7/8/9/10 open, all side doors lit)");
    }
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.mod.qaGiveBigKey();
        Q.mod.qaSetInvincible(1000000000);
        Q.mod.qaTeleportRoom(ch3::R_1D, 400.0, 470.0);
        Q.step(134);                  // let the room title toast fade first
        Q.walkTo(400.0, 370.0);       // entering 112px of the chest triggers the skull ambush
        Q.step(34);                   // skulls spawn with delays 12/24/36/48; flash + hint visible
        Q.shot("room_1D_skulls", "1D — Big Key near the big chest triggers the mirror skull ambush");
    }
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.mod.qaGiveBigKey();
        Q.mod.qaSetInvincible(1000000000);
        Q.mod.qaTeleportRoom(ch3::R_1D, 400.0, 352.0);
        Q.mod.qaMarkRoomCleared(ch3::R_1D);   // skulls already dealt with for this static state
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft);
        Q.step(134);                          // title toast + any event text gone
        Q.pressE();
        Q.step(2);
        Q.revealDlg();
        Q.shot("room_1D_cannon_get", "1D Big Chest — Prism Cannon pickup + Bryssa dialogue");
        Q.autoDlg(400);
        Q.step(18);
        Q.shot("room_1D_after_cannon", "1D — big chest empty, Prism Cannon in HUD");
    }
    // ---- 1E ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1E, -1, -1, 110);
        Q.shot("room_1E_stair", "1E THE PRISM STAIR — floating glass blocks, Popos/Stalfos, hub doors");
    }
    // ---- 1F ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1F, -1, -1, 110);
        Q.shot("room_1F_echo", "1F THE FIRST ECHO — altar, 5 pots (center hides switch), Bubble");
    }
    // ---- 1G ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1G, -1, -1, 110);
        Q.shot("room_1G_chart", "1G THE CHART ROOM — star-chart displays, upper chest (shard 1)");
    }
    // ---- 1H: echo tile + telepathy ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1H, -1, -1, 110);
        Q.shot("room_1H_echo_tile", "1H THE HALL OF ECHOES — 4 Stalfos, echo tile lower-right (N door sealed)");
        Q.walkPath((QA::Pt[]){ QA::Pt(400, 430), QA::Pt(520, 440), QA::Pt(620, 440) }, 3);
        Q.step(2);
        Q.revealDlg();
        Q.shot("room_1H_telepathy", "1H — stepping the echo tile plays Martha's echo (telepathy dialogue)");
    }
    // ---- 1J ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1J, -1, -1, 2);
        Q.step(62);   // all 4 Stalfos spawned (delays 10/24/38/52)
        Q.clearKeys(); Q.keys[SDL_SCANCODE_A] = 1; Q.keys[SDL_SCANCODE_SPACE] = 1;
        Q.step(10);
        Q.clearKeys();
        Q.shot("room_1J_ambush", "1J THE SILENT ROOM — ambush: doors sealed, 4 Stalfos spawned, basic bullets flying");
    }
    // ---- 1K ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1K, -1, -1, 120);
        Q.shot("room_1K_chest", "1K THE COMPASS CHAMBER — astrolabe/pillars, shard 2 chest, one-way mirror E");
    }
    // ---- 1L ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1L, -1, -1, 110);
        Q.shot("room_1L_dark", "1L THE DARK GALLERY — dark glass, east floor tile (opens 1M), Popos/Bubbles");
    }
    // ---- 1M: urns + key ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1M, -1, -1, 110);
        Q.shot("room_1M_urns", "1M THE URN GALLERY — 8 glass urns, 3 Stalfos, key jar on east top");
        Q.walkPath((QA::Pt[]){ QA::Pt(330, 300), QA::Pt(500, 300), QA::Pt(580, 285) }, 3);
        Q.aimFire(580.0, 220.0, 20);
        Q.step(4);
        Q.shot("room_1M_key", "1M — key jar broken, small key drops (A KEY!)");
    }
    // ---- 1N: guard / fight / clear / drop / Big Key ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1N, 620.0, 420.0, 70);
        Q.shot("room_1N_guard", "1N THE VAULT OF THE BIG KEY — 4 Bubbles guard the empty tile, 5 enemies approach");
        Q.clearKeys(); Q.keys[SDL_SCANCODE_A] = 1; Q.keys[SDL_SCANCODE_SPACE] = 1;
        Q.step(10);
        Q.clearKeys();
        Q.shot("room_1N_fight", "1N — mid-fight: basic pulse bullets vs Popos/Stalfos/Eyegore");
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft);
        Q.step(8);
        Q.shot("room_1N_clear", "1N — cleared: Bubbles scatter, prompt to step on the center tile");
        Q.walkTo(400.0, 430.0);
        Q.walkTo(400.0, 370.0);
        Q.step(8);
        Q.shot("room_1N_chest_drop", "1N — stepping the tile drops the Big Key chest");
        Q.step(96);   // let the drop float text fade before the pickup dialogue
        Q.pressE();
        Q.step(2);
        Q.revealDlg();
        Q.shot("room_1N_bigkey_get", "1N — Big Key claimed + dialogue");
    }
    // ---- 1O: dark / half / lit / key ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1O, -1, -1, 90);
        Q.shot("room_1O_dark", "1O THE CANDLELIT DARK — 0/4 braziers lit (dark overlay)");
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft);
        Q.step(5);
        Q.walkPath((QA::Pt[]){ QA::Pt(300, 450), QA::Pt(230, 350), QA::Pt(230, 290) }, 3);
        Q.aimFire(230.0, 200.0, 16);
        Q.walkPath((QA::Pt[]){ QA::Pt(300, 300), QA::Pt(450, 290), QA::Pt(570, 290) }, 3);
        Q.aimFire(570.0, 200.0, 16);
        Q.step(6);
        Q.shot("room_1O_half", "1O — 2/4 braziers lit (darkness begins to recede)");
        Q.walkPath((QA::Pt[]){ QA::Pt(450, 480), QA::Pt(300, 510), QA::Pt(230, 510) }, 3);
        Q.aimFire(230.0, 420.0, 16);
        Q.walkPath((QA::Pt[]){ QA::Pt(300, 510), QA::Pt(450, 510), QA::Pt(570, 510) }, 3);
        Q.aimFire(570.0, 420.0, 16);
        Q.step(6);
        Q.shot("room_1O_lit", "1O — all 4 braziers lit, darkened room fully readable, small key waiting at center");
        Q.walkPath((QA::Pt[]){ QA::Pt(500, 300), QA::Pt(340, 300), QA::Pt(340, 210), QA::Pt(400, 190) }, 4);
        Q.step(4);
        Q.shot("room_1O_key", "1O — small key picked up from the key-bearing Eyegore");
    }
    // ---- 1P: shard ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.mod.qaSetShards(0x7);   // so the 1P shard becomes 4/4 RESONANCE
        Q.mod.qaSetInvincible(1000000000);
        Q.mod.qaTeleportRoom(ch3::R_1P, -1, -1);
        Q.step(110);
        Q.shot("room_1P_shard", "1P THE TREASURY OF LIGHT — pedestal + floor shard (shard 3) + 2 Bubbles");
        Q.walkPath((QA::Pt[]){ QA::Pt(300, 300), QA::Pt(400, 326) }, 2);
        Q.step(4);
        Q.shot("room_1P_shard_get", "1P — 4th Energy Trigger Shard: RESONANCE 4/4 + HUD shards full");
    }
    // ---- 2A ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_2A, -1, -1, 110);
        Q.shot("room_2A_landing", "2A THE UPPER LANDING — 4 statues, 4 pots (SW pot hides switch), 2 Bubbles");
        Q.walkPath((QA::Pt[]){ QA::Pt(650, 360), QA::Pt(560, 400), QA::Pt(500, 470), QA::Pt(470, 510), QA::Pt(430, 500) }, 5);
        Q.aimFire(430.0, 440.0, 18);
        Q.walkTo(430.0, 440.0);
        Q.step(8);
        Q.shot("room_2A_switch", "2A — SW pot broken, switch pressed, W door (2B) open");
    }
    // ---- 2B ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_2B, -1, -1, 110);
        Q.shot("room_2B_plates", "2B THE SENTINEL FLOOR — neutral plates, 3 Eyegores stand on S/W/E tiles");
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft);
        Q.step(4);
        Q.walkPath((QA::Pt[]){ QA::Pt(650, 360), QA::Pt(560, 430), QA::Pt(480, 450), QA::Pt(400, 430) }, 4);
        Q.step(8);
        Q.shot("room_2B_solved", "2B — south plate pressed, W door (2C) open");
    }
    // ---- 2C ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_2C, -1, -1, 110);
        Q.shot("room_2C_orbs", "2C THE UPPER GALLERY — fast rolling orbs, neutral glyph plates");
        Q.walkPath((QA::Pt[]){ QA::Pt(650, 230), QA::Pt(500, 210), QA::Pt(300, 190), QA::Pt(200, 175), QA::Pt(178, 170) }, 5);
        Q.step(8);
        Q.shot("room_2C_solved", "2C — NW glyph pressed, W door (2D) open");
    }
    // ---- 2D ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_2D, -1, -1, 80);
        Q.shot("room_2D_crimson", "2D THE CRIMSON WATCH — 2 Stalfos + red Eyegore (basic-immune)");
        Q.walkPath((QA::Pt[]){ QA::Pt(650, 340), QA::Pt(580, 360), QA::Pt(500, 380), QA::Pt(400, 390) }, 4);
        Q.aimFire(400.0, 310.0, 16);
        Q.step(3);
        Q.shot("room_2D_immune", "2D — basic bullets bounce off the crimson Eyegore (IMMUNE)");
    }
    // ---- 2E ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_2E, 400.0, 430.0, 70);
        Q.shot("room_2E_swarm", "2E THE LAST MIRROR — 6 Popos + 2 red Eyegores, N door to 2F");
    }
}

// ===========================================================================
// BOSS
// ===========================================================================
static void tour_boss(QA& Q) {
    printf("\n== boss ==\n");
    // ---- intro + phase I + phase I lock + phase II + phase III + laser ----
    {
        Q.reset();
        Q.mod.qaGiveCannon();      // 2F is reached late in the real route, with the Prism Cannon
        Q.mod.qaSetInvincible(1000000000);
        Q.mod.qaTeleportRoom(ch3::R_2F);
        // state 1 queues the 4-line intro dialogue on the first update; let the
        // pop-in finish, then one ENTER edge completes line 1 (no advance) so the
        // subtitle is fully visible in its Display state.
        for (int i = 0; i < 90 && !Q.dlg.isActive(); ++i) Q.step();
        Q.step(17);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_RETURN] = 1; Q.step();
        Q.clearKeys(); Q.step(5);
        Q.check(Q.dlg.isActive(), "boss intro dialogue active at capture");
        Q.shot("boss_2F_intro", "2F THE LOOKING-GLASS — Mirror Bryssa steps out of the great mirror (intro line 1 subtitle + 4 lines queued)");
        Q.autoDlg(900);
        for (int i = 0; i < 400 && Q.mod.getBossState() != 2; ++i) Q.step();
        Q.step(10);
        Q.shot("boss_phaseI", "Mirror Bryssa — Phase I combat (120 HP, great mirror arena, Prism Cannon HUD)");
        // lock-on reticle charging on the boss (60/120 frames)
        Q.clearKeys(); Q.keys[SDL_SCANCODE_LSHIFT] = 1;
        for (int i = 0; i < 80 && Q.mod.getLockTimer() < 60; ++i) Q.step();
        Q.check(Q.mod.getLockTimer() >= 60, "boss_phaseI_lock reaches 60/120 charge (real reticle on boss)");
        Q.check(Q.mod.getLockShots() == 0, "boss_phaseI_lock has not fired yet at 60/120");
        Q.shot("boss_phaseI_lock", "Mirror Bryssa — Prism lock-on reticle charging (60/120 frames)");
        Q.clearKeys(); Q.step(4);
        // phase II: 2 clones
        Q.mod.qaSetBossHp(72);
        Q.mod.qaSetBossPhase(1);
        Q.step(2);
        for (int i = 0; i < 200 && Q.mod.getBossState() != 2; ++i) Q.step();
        Q.step(34);
        Q.shot("boss_phaseII", "Mirror Bryssa — Phase II (HP <= 80): 2 mirror clones (ECHO)");
        // phase III: 3 clones, enraged
        Q.mod.qaSetBossHp(24);
        Q.mod.qaSetBossPhase(2);
        Q.step(2);
        for (int i = 0; i < 200 && Q.mod.getBossState() != 2; ++i) Q.step();
        Q.step(28);
        Q.shot("boss_phaseIII", "Mirror Bryssa — Phase III (HP <= 40): enraged, 3 mirror clones");
        // laser warn + active
        bool sawWarn = false, sawLaser = false;
        for (int i = 0; i < 900; ++i) {
            Q.step();
            if (Q.mod.getBossLaserWarn() > 0) { sawWarn = true; break; }
        }
        if (sawWarn) Q.shot("boss_laser_warn", "Mirror Bryssa — mirror-laser telegraph (warning line)");
        for (int i = 0; i < 140; ++i) {
            Q.step();
            if (Q.mod.getBossLaserActive() > 0) { sawLaser = true; break; }
        }
        if (sawLaser) { Q.step(16); Q.shot("boss_laser", "Mirror Bryssa — mirror-laser sweeping the arena"); }
        printf("  boss laser: warn=%d active=%d\n", sawWarn ? 1 : 0, sawLaser ? 1 : 0);
    }
    // ---- stagger (non-lethal prism hit) ----
    {
        Q.reset();
        Q.mod.qaSkipToBoss();
        Q.mod.qaSetInvincible(1000000000);
        Q.step(6);
        int shots0 = Q.mod.getLockShots();
        Q.clearKeys(); Q.keys[SDL_SCANCODE_LSHIFT] = 1;
        for (int i = 0; i < 500 && Q.mod.getLockShots() == shots0; ++i) Q.step();
        Q.clearKeys();
        Q.step(5);
        Q.shot("boss_stagger", "Mirror Bryssa — stagger after a non-lethal Prism hit (-24, HP 96)");
    }
    // ---- defeat (DYING) + cutscene ----
    {
        Q.reset();
        Q.mod.qaSkipToBoss();
        Q.mod.qaSetInvincible(1000000000);
        Q.mod.qaSetBossHp(24);
        Q.step(4);
        int shots0 = Q.mod.getLockShots();
        Q.clearKeys(); Q.keys[SDL_SCANCODE_LSHIFT] = 1;
        for (int i = 0; i < 500 && Q.mod.getLockShots() == shots0; ++i) Q.step();
        Q.clearKeys();
        Q.step(12);
        Q.shot("boss_defeat", "Mirror Bryssa defeated — PH_DYING mirror shatter (120 frames)");
        for (int i = 0; i < 400 && Q.mod.getPhase() != Ch3GlassPalace::ENDING; ++i) Q.step();
        struct CT { int f; const char* name; const char* desc; };
        static const CT cuts[] = {
            { 60,  "cut_0060_beat0_dissolve", "Cutscene beat 0 — Mirror Bryssa dissolves, eye open, cracks spread" },
            { 140, "cut_0140_beat1_dissolve", "Cutscene beat 1 — shadow Bryssa dissolving into the glass" },
            { 200, "cut_0200_beat1_eye",      "Cutscene beat 1 — last expression, eye closing" },
            { 260, "cut_0260_beat1_cracks",   "Cutscene beat 1 — mirror cracks deepen, silhouette fading" },
            { 320, "cut_0320_beat2_clear",    "Cutscene beat 2 — the mirror begins to clear (mirrorClear)" },
            { 420, "cut_0420_beat2_line",     "Cutscene beat 2 — white line opens across the mirror, hand starting" },
            { 500, "cut_0500_beat3_hand",     "Cutscene beat 3 — Martha's hand reaches through the white line" },
            { 560, "cut_0560_beat3_hand",     "Cutscene beat 3 — hand reaching, line fully open" },
            { 620, "cut_0620_line5",          "Cutscene beat 3 — line 5: \"Take my hand!\"" },
            { 700, "cut_0700_beat4_reach",    "Cutscene beat 4 — Bryssa reaches back toward the hand" },
            { 760, "cut_0760_beat4_reach",    "Cutscene beat 4 — both hands almost touching" },
            { 820, "cut_0820_beat5_shatter",  "Cutscene beat 5 — the mirror closes / starts to shatter" },
            { 860, "cut_0860_beat5_white",    "Cutscene beat 5 — shatter + rising white flash" },
            { 900, "cut_0900_beat5_whiteout", "Cutscene beat 5 — full whiteout" },
            { 980, "cut_0980_beat6_white",    "Cutscene beat 6 — whiteout, shards suspended" },
            { 1040, "cut_1040_beat6_fade",    "Cutscene beat 6 — whiteout begins to fade to afterglow" },
            { 1100, "cut_1100_beat6_afterglow", "Cutscene beat 6 — afterglow under fade-to-black" },
            { 1135, "cut_1135_fade_black",    "Cutscene end — fade to black (frame 1135, FINISHED at 1140)" },
        };
        int n = (int)(sizeof(cuts) / sizeof(cuts[0]));
        for (int i = 0; i < n; ++i) {
            for (int g = 0; g < 1400 && Q.mod.getCutsceneFrame() < cuts[i].f; ++g) Q.step();
            Q.shot(cuts[i].name, cuts[i].desc);
        }
    }
}

// ===========================================================================
// LOCK-ON / PRISM BEAM
// ===========================================================================
static void tour_lock(QA& Q) {
    printf("\n== lock ==\n");
    // 2B: 3 Eyegores asleep on plates; lock the nearest (east), charge, fire, chain.
    Q.reset();
    Q.mod.qaSkipIntro();
    Q.mod.qaGiveCannon();
    Q.mod.qaSetInvincible(1000000000);
    Q.mod.qaTeleportRoom(ch3::R_2B);
    Q.step(132);
    int shots0 = Q.mod.getLockShots();
    Q.clearKeys(); Q.keys[SDL_SCANCODE_LSHIFT] = 1;
    for (int i = 0; i < 60 && !Q.mod.isLocked(); ++i) Q.step();
    Q.shot("lock_000_acquire", "Prism lock-on acquired (0/120 frames) — reticle + target HP/name");
    Q.step(30);
    Q.shot("lock_030", "Prism lock-on — 30/120 frames");
    Q.step(30);
    Q.shot("lock_060", "Prism lock-on — 60/120 frames (half charge)");
    Q.step(30);
    Q.shot("lock_090", "Prism lock-on — 90/120 frames");
    Q.step(29);
    Q.shot("lock_119", "Prism lock-on — 119/120 frames (about to fire)");
    Q.step(1);
    Q.shot("lock_fire_beam", "Prism Cannon fires — beam + impact flash (first frame)");
    Q.step(8);
    Q.shot("lock_beam_impact", "Prism Cannon beam midpoint + target destruction");
    // Keep Shift held: chain auto-lock (~22f after kill)
    bool chained = false;
    for (int i = 0; i < 80; ++i) {
        Q.step();
        if (Q.mod.isLocked()) { chained = true; break; }
    }
    if (chained) Q.shot("lock_chain_acquire", "Chain auto-lock — next target acquired while Shift stays held");
    for (int i = 0; i < 200 && Q.mod.getLockShots() < shots0 + 2; ++i) Q.step();
    Q.shot("lock_chain_beam", "Chain shot — second Prism beam fired automatically");
    Q.clearKeys(); Q.step(3);
    printf("  lock sequence: shots=%d chains=%d chained=%d\n",
           Q.mod.getLockShots() - shots0, Q.mod.getChainCount(), chained ? 1 : 0);
}

// ===========================================================================
// UI / PROMPTS / PICKUPS
// ===========================================================================
static void tour_ui(QA& Q) {
    printf("\n== ui ==\n");
    // Big Key required near 1D big chest
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1D, 400.0, 360.0, 132);
        Q.shot("ui_prompt_bigkey_required", "Prompt: BIG KEY REQUIRED - PRISM CANNON (1D big chest, no Big Key)");
    }
    // DEFEAT THE SKULLS
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.mod.qaGiveBigKey();
        Q.mod.qaSetInvincible(1000000000);
        Q.mod.qaTeleportRoom(ch3::R_1D, 400.0, 370.0);
        Q.step(16);
        Q.shot("ui_prompt_defeat_skulls", "Prompt: DEFEAT THE SKULLS - N LEFT (1D big chest during skull ambush; dynamic count)");
    }
    // [E] OPEN THE BIG CHEST
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.mod.qaGiveBigKey();
        Q.mod.qaSetInvincible(1000000000);
        Q.mod.qaTeleportRoom(ch3::R_1D, 400.0, 370.0);
        Q.step(4);
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft);
        Q.step(8);
        Q.shot("ui_prompt_open_bigchest", "Prompt: [E] OPEN THE BIG CHEST - PRISM CANNON (1D, skulls cleared)");
    }
    // [E] CLAIM THE BIG KEY
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.mod.qaSetInvincible(1000000000);
        Q.mod.qaTeleportRoom(ch3::R_1N, 400.0, 370.0);
        Q.mod.qaMarkRoomCleared(ch3::R_1N);
        Q.step(46);
        Q.shot("ui_prompt_claim_bigkey", "Prompt: [E] CLAIM THE BIG KEY (1N chest dropped)");
    }
    // Small Key required (1C E door): stand in the door zone, away from the chest.
    // Captured ~10f after arrival so exactly one "SMALL KEY REQUIRED" float is on
    // screen (the denied branch re-fires every 42f; FT lives 90f).
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1C, 734.0, 278.0, 10);
        Q.shot("ui_prompt_smallkey_required", "Prompt: LOCKED - SMALL KEY REQUIRED (1C E door -> 1L)");
    }
    // Small Key ready (1L W door): stand just outside the trigger but inside the
    // prompt zone (trigger px<=70, prompt px<=72) so the door is not consumed.
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.mod.qaGiveSmallKeys(1);
        Q.stage(ch3::R_1L, 72.0, 300.0, 132);
        Q.shot("ui_prompt_smallkey_ready", "Prompt: TOUCH TO UNLOCK - SMALL KEY (1L W door -> 1C)");
    }
    // Big Key ready (1N N door)
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.mod.qaGiveBigKey();
        Q.stage(ch3::R_1N, 400.0, 100.0, 132);
        Q.shot("ui_prompt_bigkey_ready", "Prompt: TOUCH TO UNLOCK - BIG KEY (1N N door -> 1H)");
    }
    // 1O brazier hint
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1O, -1, -1, 132);
        Q.shot("ui_prompt_braziers", "Prompt: [SPACE] LIGHT THE BRAZIERS - 0 / 4 (1O, 0/4 lit; dynamic count)");
    }
    // 1H echo tile prompt
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1H, 580.0, 430.0, 110);
        Q.shot("ui_prompt_echo_tile", "Prompt: STEP ON THE ECHO TILE (1H)");
    }
    // 1J sealed doors
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1J, 730.0, 430.0, 6);
        Q.shot("ui_prompt_1J_sealed", "Prompt: THE DOORS ARE SEALED - DEFEAT THE STALFOS + short float (1J ambush)");
    }
    // 1A mirror prompt (near the giant mirror)
    {
        Q.reset(); Q.mod.qaSkipIntro(); Q.mod.qaSetInvincible(1000000000);
        Q.stage(ch3::R_1A, 400.0, 470.0, 120);
        Q.shot("ui_prompt_1A_mirror", "Prompt: [SHIFT] LOOK INTO THE MIRROR (1A near the giant mirror; SHIFT world cue + prompt bar)");
        Q.checkPrompt("[SHIFT] LOOK INTO THE MIRROR", "UI 1A mirror prompt");
    }
    // 1A locked N door hint + WAKE THE MIRROR deny float
    {
        Q.reset(); Q.mod.qaSkipIntro(); Q.mod.qaSetInvincible(1000000000);
        Q.stage(ch3::R_1A, 400.0, 110.0, 120);
        Q.pressWUntilY(94.0);
        Q.step(2);
        Q.shot("ui_prompt_1A_door_locked", "Prompt: THE MIRROR HOLDS THE WAY (1A N door sealed) + deny float WAKE THE MIRROR");
        Q.checkPrompt("THE MIRROR HOLDS THE WAY", "UI 1A locked N door prompt");
        Q.check(Q.ftHas("WAKE THE MIRROR"), "UI 1A locked N door: WAKE THE MIRROR deny float");
        Q.check((Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) == 0 && Q.mod.getRoomId() == ch3::R_1A, "UI 1A locked N door: stays in 1A, pair1 sealed");
    }
    // 1B Crystal-20 prompt
    {
        Q.reset(); Q.mod.qaSkipIntro(); Q.mod.qaSetInvincible(1000000000);
        Q.stage(ch3::R_1B, 140.0, 520.0, 100);
        Q.face(1); Q.step(4);
        Q.shot("ui_prompt_1B_crystal", "Prompt: [SPACE] SHOOT THE CRYSTAL - 0 / 20 (1B left Crystal-20; SPACE world cue)");
        Q.checkPrompt("[SPACE] SHOOT THE CRYSTAL - 0 / 20", "UI 1B Crystal-20 prompt");
    }
    // 1B heart prompt (dim)
    {
        Q.reset(); Q.mod.qaSkipIntro(); Q.mod.qaSetInvincible(1000000000);
        Q.stage(ch3::R_1B, 400.0, 430.0, 100);
        Q.shot("ui_prompt_1B_core", "Prompt: FEED BOTH CRYSTALS - THE HEART IS DIM (1B Crystal-8 blocking the bridge)");
        Q.checkPrompt("FEED BOTH CRYSTALS - THE HEART IS DIM", "UI 1B Crystal-8 dim prompt");
    }
    // 1B locked N door hint + FEED THE CRYSTALS deny float
    {
        Q.reset(); Q.mod.qaSkipIntro(); Q.mod.qaSetInvincible(1000000000);
        Q.stage(ch3::R_1B, 400.0, 110.0, 120);
        Q.pressWUntilY(94.0);
        Q.step(2);
        Q.shot("ui_prompt_1B_door_locked", "Prompt: FEED BOTH CRYSTALS TO WAKE THE SPAN (1B N door sealed) + deny float FEED THE CRYSTALS");
        Q.checkPrompt("FEED BOTH CRYSTALS TO WAKE THE SPAN", "UI 1B locked N door prompt");
        Q.check(Q.ftHas("FEED THE CRYSTALS"), "UI 1B locked N door: FEED THE CRYSTALS deny float");
        Q.check((Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2)) == 0 && Q.mod.getRoomId() == ch3::R_1B, "UI 1B locked N door: stays in 1B, pair2 sealed");
    }
    // 2B sealed hint + trap
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.stage(ch3::R_2B, 70.0, 300.0, 132);
        Q.shot("ui_2B_sealed_hint", "Prompt: THE TRUE TILE OPENS THE WAY (2B W door, neutral plates)");
    }
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.stage(ch3::R_2B, 400.0, 220.0, 110);
        Q.walkTo(400.0, 175.0);
        Q.step(3);
        Q.shot("ui_trap_2B", "2B wrong tile — A TRAP! + dart volley (neutral plates)");
    }
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.stage(ch3::R_2C, 500.0, 220.0, 100);
        Q.walkTo(400.0, 165.0);
        Q.step(3);
        Q.shot("ui_trap_2C", "2C wrong glyph — A TRAP! + dart volley (neutral plates)");
    }
    // HUD with full inventory (QA-staged): 2 keys, Big Key, Prism Cannon, 4 shards, 4 HP
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.mod.qaGiveSmallKeys(2);
        Q.mod.qaGiveBigKey();
        Q.mod.qaGiveCannon();
        Q.mod.qaSetShards(0xF);
        Q.mod.qaSetHp(4);
        Q.stage(ch3::R_1A, -1, -1, 132);
        Q.shot("ui_hud_full", "HUD — 4/6 hearts, 4/4 shards, 2 small keys, Big Key, Prism Cannon (QA-staged inventory) in the redesigned 1A giant-mirror hall");
    }
}


// ===========================================================================
// AFFORDANCE TOUR — idle vs player-near states for every interactable/prop
// family (chests, pots, hidden switches, plates, doors, keys, shards, braziers,
// telepathy pad, key bearer, benches, crystals, displays, spectral knights) +
// HUD/lock/beam.  Prefix: aff_
// ===========================================================================
static void tour_affordance(QA& Q) {
    printf("\n== affordance tour ==\n");
    const unsigned int B1 = (1u << ch3::LB_PAIR_1);
    const unsigned int B2 = (1u << ch3::LB_PAIR_2);

    // ---------------- 1A: giant mirror (idle / solid / near / side / locked door / cracked) ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 508.0);
        Q.step(132);
        Q.shot("aff_1A_hall_idle", "1A hall idle — empty hall at spawn (400,508): giant mirror glow, sealed N door; no pots/switch/wreck; prompt none");
        Q.checkPrompt("", "1A idle prompt (controls strip)");
        Q.check(Q.mod.qaActiveEnemyCount() == 0, "1A idle: zero enemies");
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_IDLE && !Q.mod.isMirrorInRange(), "1A idle: mirror IDLE, spawn outside interact range");
        Q.check(Q.mod.getMirrorNear() < 0.25, "1A idle: only faint idle reflection at spawn (near < 0.25)");
    }
    {
        // walk into the mirror: solid; stop right at the frame base; SHIFT cue + prompt
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 508.0);
        Q.step(20);
        bool reached = Q.walkTo(400.0, 300.0, 280);
        Q.step(8);
        Q.shot("aff_1A_mirror_solid", "1A mirror solid — walking north into the giant mirror stops at the frame base (y≈341); close colored reflection + SHIFT cue + prompt");
        Q.check(!reached && Q.mod.getPy() > 332.0 && Q.mod.getPy() < 352.0, "1A mirror solid: blocked at frame base (no clipping into the mirror)");
        Q.checkPrompt("[SHIFT] LOOK INTO THE MIRROR", "1A mirror solid: SHIFT prompt in range");
        Q.check(Q.mod.isMirrorInRange() && Q.mod.getMirrorNear() > 0.8, "1A mirror solid: in range, near reflection > 0.8");
        Q.check((Q.mod.getOpenLocks() & B1) == 0, "1A mirror solid: pair1 sealed");
        Q.walkTo(400.0, 420.0);
        Q.step(24);
        Q.shot("aff_1A_mirror_near", "1A mirror near — at the view spot (400,420): colored reflection + SHIFT keycap/pill + prompt [SHIFT] LOOK INTO THE MIRROR");
        Q.checkPrompt("[SHIFT] LOOK INTO THE MIRROR", "1A mirror near: SHIFT prompt");
        Q.check(Q.mod.getMirrorNear() > 0.7, "1A mirror near: reflection near > 0.7");
    }
    {
        // side corridor around the mirror: prompt clears, reflection fades, nothing blocks the side
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 430.0);
        Q.step(20);
        bool sidePath = Q.walkPath((QA::Pt[]){ QA::Pt(400, 470), QA::Pt(600, 470), QA::Pt(600, 300) }, 3);
        Q.step(60);
        Q.shot("aff_1A_mirror_side", "1A mirror side — right-side corridor around the mirror is walkable (600,300); reflection fades, no prompt; mirror stays solid");
        Q.check(sidePath && std::fabs(Q.mod.getPx() - 600.0) < 2.0 && std::fabs(Q.mod.getPy() - 300.0) < 2.0, "1A side corridor: walkable around the mirror to (600,300)");
        Q.checkPrompt("", "1A side corridor: prompt clears");
        Q.check(Q.mod.getMirrorNear() < 0.2 && Q.mod.getMirrorState() == ch3::MIRROR_IDLE, "1A side corridor: reflection faded, mirror still IDLE");
    }
    {
        // locked N door: hint + WAKE THE MIRROR deny float
        Q.fresh();
        Q.stage(ch3::R_1A, 400.0, 110.0, 120);
        Q.pressWUntilY(94.0);
        Q.step(2);
        Q.shot("aff_1A_door_N_locked", "1A N door locked — prompt THE MIRROR HOLDS THE WAY + deny float WAKE THE MIRROR; pair1 sealed");
        Q.checkPrompt("THE MIRROR HOLDS THE WAY", "1A N locked door prompt");
        Q.check(Q.ftHas("WAKE THE MIRROR"), "1A N locked door: WAKE THE MIRROR deny float");
        Q.check((Q.mod.getOpenLocks() & B1) == 0 && Q.mod.getRoomId() == ch3::R_1A, "1A N locked door: stays in 1A, pair1 sealed");
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_IDLE && Q.mod.getMirrorCrack() == 0.0, "1A N locked door: mirror still uncracked");
    }
    {
        // after the mirror is done: prompt changes to THE MIRROR IS CRACKED, cracks + open door persist
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 430.0);
        Q.step(20);
        Q.mod.qaStageMirror(ch3::MIRROR_DONE);
        Q.step(10);
        Q.shot("aff_1A_mirror_cracked", "1A mirror cracked (done) — prompt THE MIRROR IS CRACKED at the view spot; radial cracks + green conduit + lit N door persist; Shift no longer re-triggers");
        Q.checkPrompt("THE MIRROR IS CRACKED", "1A done: prompt THE MIRROR IS CRACKED");
        Q.check(Q.mod.isMirrorDone() && Q.mod.getMirrorCrack() >= 0.999 && Q.mod.getMirrorEnergy() >= 0.999, "1A done: cracks + full conduit persist");
        Q.check((Q.mod.getOpenLocks() & B1) != 0 && Q.mod.isMirrorDoorLit(), "1A done: pair1 open, door lit");
        Q.pressShift();
        Q.step(6);
        Q.check(Q.mod.getMirrorState() == ch3::MIRROR_DONE && Q.mod.getMirrorCrack() >= 0.999, "1A done: Shift does not replay the cinematic / cracks stay");
    }

    // ---------------- 1B: restored void + teeth / Crystal-20 (near/full/drain) / Crystal-8 (dim/full/awake/split) / wall mirrors / locked doors ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 400.0, 508.0);
        Q.step(132);
        Q.shot("aff_1B_bridge_idle", "1B bridge idle — restored deep violet/cyan void (stars/mist/floating shards + raised rim + optimised broken-glass teeth on both pit rims, clear of the bridge opening), dark wall mirrors, dim Crystal-20s on sockets, dim Crystal-8 blocking the bridge, curving cables; zero enemies; prompt none");
        Q.checkPrompt("", "1B idle prompt (controls strip)");
        Q.check(Q.mod.qaActiveEnemyCount() == 0, "1B idle: zero enemies");
        Q.check(Q.mod.getCrystal20Hits(0) == 0 && Q.mod.getCrystal20Hits(1) == 0, "1B idle: both Crystal-20 at 0/20");
        Q.check(!Q.mod.isCrystal8Full() && Q.mod.isCrystal8Solid(), "1B idle: Crystal-8 dim & blocking");
        Q.check(Q.mod.getWallMirrorNear(0) < 0.05 && Q.mod.getWallMirrorNear(1) < 0.05, "1B idle: wall mirrors dark at spawn");
    }
    {
        // near left Crystal-20 -> prompt
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 140.0, 520.0);
        Q.step(100);
        Q.face(1);
        Q.step(4);
        Q.shot("aff_1B_crystal20_near", "1B Crystal-20 near — left Crystal-20 dim on its socket; prompt [SPACE] SHOOT THE CRYSTAL - 0 / 20; SPACE cue");
        Q.checkPrompt("[SPACE] SHOOT THE CRYSTAL - 0 / 20", "1B Crystal-20 near prompt");
        Q.check(Q.mod.getCrystal20Hits(0) == 0 && Q.mod.getCrystal20State(0) == ch3::CRYSTAL_NODE_IDLE, "1B Crystal-20 near: 0 hits, IDLE");
    }
    {
        // full Crystal-20 (steady staged: 20 hits / 20 arrived) -> FULL prompt, 50%
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 140.0, 520.0);
        Q.step(100);
        Q.face(1);
        Q.mod.qaSetCrystalProgress(20, 0, 20, 0);
        Q.step(8);
        Q.shot("aff_1B_crystal20_full", "1B Crystal-20 full — left Crystal-20 fully lit & locked, cable full; prompt CRYSTAL 20 IS FULL; Crystal-8 at 50%");
        Q.checkPrompt("CRYSTAL 20 IS FULL", "1B Crystal-20 full prompt");
        Q.check(Q.mod.getCrystal20Hits(0) == 20 && Q.mod.isCrystal20Full(0) && std::fabs(Q.mod.getCrystal20Charge(0) - 20.0) < 0.01, "1B Crystal-20 full: 20 hits / 20 arrived, FULL");
        Q.check(std::fabs(Q.mod.getCrystal8Progress() - 0.5) < 0.01 && !Q.mod.isCrystal8Full(), "1B Crystal-20 full: heart at 50%, not full");
    }
    {
        // draining: partial charge (9 hits / 7 arrived) -> 42f idle -> DRAIN -> ENERGY RECALLED prompt/float/retreat photons
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 140.0, 520.0);
        Q.step(100);
        Q.face(1);
        Q.mod.qaSetCrystalProgress(9, 0, 7, 0);
        Q.step(42);
        Q.check(Q.mod.isCrystal20Draining(0), "1B drain: DRAIN starts after 42f idle grace");
        Q.step(6);
        Q.shot("aff_1B_crystal20_drain", "1B Crystal-20 draining — stop-fire/decay state: Crystal-20 dims fast, photons retreat, progress resets; prompt ENERGY RECALLED - SHOOT TO REFILL + float ENERGY RECALLED");
        Q.checkPrompt("ENERGY RECALLED - SHOOT TO REFILL", "1B Crystal-20 drain prompt");
        Q.check(Q.ftHas("ENERGY RECALLED"), "1B Crystal-20 drain: ENERGY RECALLED float");
        Q.check(Q.mod.isCrystal20Draining(0) && Q.mod.getCrystal20Hits(0) == 0, "1B Crystal-20 drain: draining, hits reset to 0");
        Q.check(Q.mod.getCrystalRetreatPhotonCount() >= 1, "1B Crystal-20 drain: retreat photons in flight");
        Q.check(Q.mod.getCrystal8Progress() < 0.25, "1B Crystal-20 drain: heart progress falling back");
    }
    {
        // Crystal-8 dim: blocks bridge, prompt
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 400.0, 430.0);
        Q.step(100);
        Q.shot("aff_1B_crystal8_dim", "1B Crystal-8 dim — heart crystal dark & blocking the bridge; prompt FEED BOTH CRYSTALS - THE HEART IS DIM");
        Q.checkPrompt("FEED BOTH CRYSTALS - THE HEART IS DIM", "1B Crystal-8 dim prompt");
        Q.check(Q.mod.isCrystal8Solid() && !Q.mod.isCrystal8Full() && Q.mod.getCrystal8Progress() == 0.0, "1B Crystal-8 dim: solid, 0/40");
    }
    {
        // Crystal-8 full: heart awake, slow spin (outside R1), conduit mid-fill -> THE HEART FEEDS THE SPAN
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 520.0, 420.0);
        Q.step(100);
        Q.mod.qaSetCrystalProgress(20, 20, 20, 20);
        Q.step(10);
        Q.shot("aff_1B_crystal8_full", "1B Crystal-8 full (feeding) — heart awake, slow uneven spin outside R1, conduit filling; prompt THE HEART FEEDS THE SPAN");
        Q.check(Q.mod.isCrystal8Full() && Q.mod.getCrystal8TotalHits() == 40, "1B Crystal-8 full: 40/40 hits, heart full");
        Q.check(Q.mod.getCrystal8SpinMode() == ch3::CRYSTAL_SPIN_SLOW, "1B Crystal-8 full: slow spin outside R1 (dist ~156)");
        Q.check(!Q.mod.isCrystal8DoorLit() && (Q.mod.getOpenLocks() & B2) == 0, "1B Crystal-8 full: door still dark, pair2 sealed");
        Q.check(Q.mod.getCrystal8DoorEnergy() > 0.0 && Q.mod.getCrystal8DoorEnergy() < 0.6, "1B Crystal-8 full: conduit filling (0..0.6)");
        Q.checkPrompt("THE HEART FEEDS THE SPAN", "1B Crystal-8 full: prompt THE HEART FEEDS THE SPAN");
    }
    {
        // Crystal-8 awake: door lit, fast spin in R1 -> THE HEART IS AWAKE - THE SPAN IS LIT
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 400.0, 455.0);
        Q.step(100);
        Q.mod.qaSetCrystalProgress(20, 20, 20, 20);
        Q.step(90);
        Q.shot("aff_1B_crystal8_awake", "1B Crystal-8 awake — door lit/pair2 open; player in R1: fast spin; prompt THE HEART IS AWAKE - THE SPAN IS LIT");
        Q.check(Q.mod.isCrystal8DoorLit() && (Q.mod.getOpenLocks() & B2) != 0, "1B Crystal-8 awake: conduit done, door lit, pair2 open");
        Q.check(Q.mod.getCrystal8SpinMode() == ch3::CRYSTAL_SPIN_FAST, "1B Crystal-8 awake: fast spin inside R1 (dist ~135)");
        Q.check(Q.mod.isCrystal8Solid(), "1B Crystal-8 awake: still solid between R1 and R2");
        Q.checkPrompt("THE HEART IS AWAKE - THE SPAN IS LIT", "1B Crystal-8 awake prompt");
    }
    {
        // Crystal-8 split: R2 -> 8 pyramids, passable -> THE HEART MAKES WAY
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 400.0, 396.0);
        Q.step(100);
        Q.mod.qaSetCrystalProgress(20, 20, 20, 20);
        Q.step(90);
        Q.shot("aff_1B_crystal8_split", "1B Crystal-8 split — player in R2 (dist ~76): 8 pyramids dispersed, bridge passable; prompt THE HEART MAKES WAY");
        Q.check(Q.mod.getCrystal8SpinMode() == ch3::CRYSTAL_SPIN_SPLIT, "1B Crystal-8 split: spin mode SPLIT");
        Q.check(Q.mod.isCrystal8SplitTarget() && Q.mod.getCrystal8Split() > 0.9, "1B Crystal-8 split: splitTarget, split > 0.9");
        Q.check(!Q.mod.isCrystal8Solid(), "1B Crystal-8 split: passable");
        Q.checkPrompt("THE HEART MAKES WAY", "1B Crystal-8 split prompt");
    }
    {
        // wall mirror reflections (teleported onto the upper walkway; mirrors only reflect in 1B)
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 170.0, 222.0);
        Q.step(100);
        Q.shot("aff_1B_wall_mirror_left", "1B wall mirror L near — player at (170,222): Bryssa reflection in the left wall mirror (170,160); right mirror dark; prompt none");
        Q.check(Q.mod.getWallMirrorNear(0) > 0.65, "1B wall mirror L: reflection near > 0.65");
        Q.check(Q.mod.getWallMirrorNear(1) < 0.1, "1B wall mirror L: right mirror stays dark");
        Q.checkPrompt("", "1B wall mirror L: no prompt");
        Q.mod.qaTeleportRoom(ch3::R_1B, 630.0, 222.0);
        Q.step(100);
        Q.shot("aff_1B_wall_mirror_right", "1B wall mirror R near — player at (630,222): Bryssa reflection in the right wall mirror (630,160); left mirror dark; prompt none");
        Q.check(Q.mod.getWallMirrorNear(1) > 0.65, "1B wall mirror R: reflection near > 0.65");
        Q.check(Q.mod.getWallMirrorNear(0) < 0.1, "1B wall mirror R: left mirror fades to dark");
        Q.checkPrompt("", "1B wall mirror R: no prompt");
    }
    {
        // locked N door: hint + FEED THE CRYSTALS deny float
        Q.fresh();
        Q.stage(ch3::R_1B, 400.0, 110.0, 120);
        Q.pressWUntilY(94.0);
        Q.step(2);
        Q.shot("aff_1B_door_N_locked", "1B N door locked — prompt FEED BOTH CRYSTALS TO WAKE THE SPAN + deny float FEED THE CRYSTALS; pair2 sealed");
        Q.checkPrompt("FEED BOTH CRYSTALS TO WAKE THE SPAN", "1B N locked door prompt");
        Q.check(Q.ftHas("FEED THE CRYSTALS"), "1B N locked door: FEED THE CRYSTALS deny float");
        Q.check((Q.mod.getOpenLocks() & B2) == 0 && Q.mod.getRoomId() == ch3::R_1B, "1B N locked door: stays in 1B, pair2 sealed");
        Q.check(!Q.mod.isCrystal8Full() && Q.mod.getCrystal8DoorEnergy() == 0.0, "1B N locked door: heart dim, conduit empty");
    }
    {
        // 1B door-hint states: S door (pair1 sealed in staged state) -> THE WAY BACK IS DARK;
        // N door during the 72f conduit fill (heart full, doorLit false) -> THE SPAN IS WAKING.
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 400.0, 530.0);
        Q.step(4);
        Q.checkPrompt("THE WAY BACK IS DARK", "1B S door (pair1 sealed, staged): prompt THE WAY BACK IS DARK");
        Q.check(Q.ftHas("THE WAY BACK IS DARK"), "1B S door (pair1 sealed, staged): deny float THE WAY BACK IS DARK");
        Q.clearKeys(); Q.keys[SDL_SCANCODE_S] = 1; Q.step(); Q.clearKeys(); Q.step(2);
        Q.check(Q.mod.getRoomId() == ch3::R_1B && (Q.mod.getOpenLocks() & B1) == 0, "1B S door locked: stays in 1B, pair1 sealed");
        Q.mod.qaTeleportRoom(ch3::R_1B, 400.0, 96.0);
        Q.step(1);                       // one deny arms the 80f cooldown
        Q.mod.qaSetCrystalProgress(20, 20, 20, 20);
        Q.step(8);
        Q.check(Q.mod.isCrystal8Full() && !Q.mod.isCrystal8DoorLit(), "1B waking hint: heart full, door not lit (conduit filling)");
        Q.checkPrompt("THE SPAN IS WAKING", "1B N door during conduit fill: prompt THE SPAN IS WAKING");
        Q.check((Q.mod.getOpenLocks() & B2) == 0, "1B waking hint: pair2 still sealed during fill");
        for (int i = 0; i < 90 && !Q.mod.isCrystal8DoorLit(); ++i) Q.step();
        Q.check(Q.mod.isCrystal8DoorLit() && (Q.mod.getOpenLocks() & B2) != 0, "1B waking hint: pair2 opens when conduit completes");
        Q.checkPrompt("", "1B N door after lit: door passable, no locked prompt");
    }

    // ---------------- 1C: chest + small-key door ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1C, 560.0, 400.0);
        Q.step(100);
        Q.shot("aff_1C_chest_idle", "1C shard chest idle — closed chest, orbs rolling, E small-key door sealed");
        Q.walkPath((QA::Pt[]){ QA::Pt(620, 410), QA::Pt(690, 390) }, 2);
        Q.step(6);
        Q.shot("aff_1C_chest_near", "1C shard chest near — prompt [E] OPEN CHEST - ENERGY SHARD");
        Q.checkPrompt("[E] OPEN CHEST - ENERGY SHARD", "1C chest prompt");
        Q.pressE();
        Q.step(3);
        Q.shot("aff_1C_chest_opened", "1C shard chest opened — shard pickup floats clamped inside the screen (was clipped at E wall)");
        Q.checkPrompt("EMPTY", "1C opened chest prompt");
        Q.check(Q.mod.isRoomChestOpened(ch3::R_1C), "1C chest opens with E");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1C, 729.0, 278.0);
        Q.step(132);
        Q.check(Q.mod.getRoomId() == ch3::R_1C, "1C E door prompt zone does not trigger the door");
        Q.shot("aff_1C_door_smallkey_locked", "1C E door locked (small key) — prompt LOCKED - SMALL KEY REQUIRED");
        Q.checkPrompt("LOCKED - SMALL KEY REQUIRED", "1C small-key locked door prompt");
    }
    {
        Q.fresh();
        Q.mod.qaOpenAllLocks();
        Q.mod.qaTeleportRoom(ch3::R_1C, 729.0, 278.0);
        Q.step(132);
        Q.shot("aff_1C_door_open", "1C E door open — unlocked arch, no prompt (open state)");
        Q.checkPrompt("", "1C open door prompt cleared");
    }

    // ---------------- 1D: big chest / pots / switches / doors / skulls ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1D, 400.0, 480.0);
        Q.step(132);
        Q.shot("aff_1D_chest_idle", "1D big chest idle — closed big chest on the dais, 6 pots, side doors sealed");
        Q.checkPrompt("", "1D big chest idle prompt (controls strip)");
        Q.walkPath((QA::Pt[]){ QA::Pt(400, 400), QA::Pt(400, 360) }, 2);
        Q.step(6);
        Q.shot("aff_1D_chest_near_nokey", "1D big chest near (no Big Key) — prompt BIG KEY REQUIRED - PRISM CANNON, no ambush");
        Q.checkPrompt("BIG KEY REQUIRED - PRISM CANNON", "1D big chest without Big Key prompt");
        Q.check(!Q.mod.isRoomAmbushStarted(ch3::R_1D), "1D skull ambush does not trigger without Big Key");
    }
    {
        Q.fresh();
        Q.mod.qaGiveBigKey();
        Q.mod.qaTeleportRoom(ch3::R_1D, 400.0, 470.0);
        Q.step(134);
        Q.walkTo(400.0, 370.0);
        Q.step(26);
        Q.shot("aff_1D_chest_skulls_near", "1D big chest near (Big Key) — skull ambush active, prompt DEFEAT THE SKULLS");
        Q.checkPrompt("DEFEAT THE SKULLS - 4 LEFT", "1D skull ambush prompt (dynamic count)");
        Q.check(Q.mod.isRoomAmbushStarted(ch3::R_1D), "1D skull ambush triggered by Big Key near big chest");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1D, 400.0, 380.0);
        Q.step(132);
        Q.shot("aff_1D_pots_idle", "1D pots idle — 6 pots in two clusters; switch urns carry gold base-rune tells, non-switch urns do not");
        Q.checkPrompt("", "1D pots idle prompt (controls strip)");
        Q.walkPath((QA::Pt[]){ QA::Pt(330, 360), QA::Pt(260, 330), QA::Pt(215, 315) }, 3);
        Q.step(6);
        Q.shot("aff_1D_pots_near", "1D pots near — player beside W hidden-switch pot (urn prompt, switch still hidden)");
        Q.checkPrompt("SHOOT THE URN - A SWITCH LIES BELOW", "1D urn prompt (hidden switch)");
        Q.aimFire(170.0, 315.0, 20);
        Q.step(4);
        Q.shot("aff_1D_switch_revealed", "1D hidden switch revealed — W pot broken, switch unpressed, player near");
        Q.checkPrompt("STEP ON THE SWITCH", "1D revealed switch prompt");
        Q.check((Q.mod.getOpenLocks() & (1u << 7)) == 0, "1D W switch unpressed before stepping");
        Q.walkTo(170.0, 315.0);
        Q.step(8);
        Q.shot("aff_1D_switch_pressed", "1D W switch pressed — plate down, both W doors open");
        Q.checkPrompt("", "1D pressed prompt cleared");
        Q.check((Q.mod.getOpenLocks() & (1u << 7)) != 0, "1D W switch opens lock7");
        // walk to the opened W lower door (pair 8, y=405) for an open-door frame
        Q.walkPath((QA::Pt[]){ QA::Pt(120, 360), QA::Pt(80, 405), QA::Pt(72, 405) }, 3);
        Q.step(6);
        Q.check(Q.mod.getRoomId() == ch3::R_1D, "1D open W door prompt zone does not transition");
        Q.shot("aff_1D_door_W_open", "1D W lower door open — unlocked arch after switch press");
        Q.checkPrompt("", "1D open W door prompt cleared");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1D, 72.0, 205.0);
        Q.step(132);
        Q.shot("aff_1D_door_W_locked", "1D W upper door locked (sealed) — prompt A SWITCH LIES BEHIND THE URNS");
        Q.checkPrompt("A SWITCH LIES BEHIND THE URNS", "1D locked W door prompt");
    }

    // ---------------- 1E: crystal obstacles ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1E, 400.0, 480.0);
        Q.step(100);
        Q.shot("aff_1E_crystals_idle", "1E prism crystals idle — six floating crystal blocks (blocking vs walkable floor)");
        Q.walkTo(400.0, 410.0);
        Q.step(8);
        Q.shot("aff_1E_crystals_near", "1E prism crystals near — player 19px below lower crystal block (obstacle, no prompt)");
    }

    // ---------------- 1F: 5 pots + center switch ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1F, 400.0, 200.0);
        Q.step(132);
        Q.shot("aff_1F_pots_idle", "1F pots idle — 5 pots around the echo altar; center switch urn has the gold base-rune tell");
        Q.walkTo(400.0, 385.0);
        Q.step(8);
        Q.shot("aff_1F_pots_near", "1F pots near — player beside the center switch urn (urn prompt; gold base-rune tell)");
        Q.checkPrompt("SHOOT THE URN - A SWITCH LIES BELOW", "1F center urn prompt");
        Q.aimFire(400.0, 345.0, 18);
        Q.step(4);
        Q.shot("aff_1F_switch_revealed", "1F hidden switch revealed — center pot broken, switch unpressed");
        Q.checkPrompt("STEP ON THE SWITCH", "1F revealed switch prompt");
        Q.check((Q.mod.getOpenLocks() & (1u << 14)) == 0, "1F switch unpressed before stepping");
        Q.walkTo(400.0, 345.0);
        Q.step(8);
        Q.shot("aff_1F_switch_pressed", "1F hidden switch pressed — plate down, S door open");
        Q.checkPrompt("", "1F pressed prompt cleared");
        Q.check((Q.mod.getOpenLocks() & (1u << 14)) != 0, "1F center switch opens lock14");
    }

    // ---------------- 1G: chest + suspended displays ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1G, 350.0, 300.0);
        Q.step(100);
        Q.shot("aff_1G_chest_idle", "1G chart room idle — shard chest on the upper dais, suspended chart displays");
        Q.walkPath((QA::Pt[]){ QA::Pt(450, 240), QA::Pt(540, 215) }, 2);
        Q.step(6);
        Q.shot("aff_1G_chest_near", "1G Map chest near — prompt [E] OPEN CHEST - PALACE MAP + SHARD");
        Q.checkPrompt("[E] OPEN CHEST - PALACE MAP + SHARD", "1G Map chest prompt");
        Q.walkPath((QA::Pt[]){ QA::Pt(450, 240), QA::Pt(300, 240), QA::Pt(230, 250) }, 3);
        Q.step(8);
        Q.shot("aff_1G_displays_near", "1G suspended chart display near — overhead reliquary (walkable underneath)");
        Q.checkPrompt("", "1G displays-near prompt (controls strip)");
    }

    // ---------------- 1H: telepathy pad + one-way mirror ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1H, -1.0, -1.0);
        Q.step(132);
        Q.shot("aff_1H_pad_idle", "1H echo pad idle — telepathy tile lower-right, 4 Stalfos, N door sealed");
        Q.walkPath((QA::Pt[]){ QA::Pt(400, 430), QA::Pt(520, 440), QA::Pt(580, 430) }, 3);
        Q.step(8);
        Q.shot("aff_1H_pad_near", "1H echo pad near — prompt STEP ON THE ECHO TILE (40px, not triggered)");
        Q.checkPrompt("STEP ON THE ECHO TILE", "1H echo pad prompt");
        Q.clearKeys(); Q.keys[SDL_SCANCODE_D] = 1;
        for (int i = 0; i < 30 && !Q.dlg.isActive(); ++i) Q.step();
        Q.clearKeys();
        Q.revealDlg();
        Q.shot("aff_1H_pad_stepped", "1H echo pad stepped — pad pulse + Martha's echo dialogue");
        Q.check(Q.dlg.isActive() || Q.dlg.history.size() > 0, "1H echo pad triggers telepathy dialogue");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1H, 72.0, 300.0);
        Q.step(132);
        Q.check(Q.mod.getRoomId() == ch3::R_1H, "1H one-way mirror prompt zone does not transition");
        Q.shot("aff_1H_door_oneway_near", "1H W one-way mirror near — prompt ONE-WAY MIRROR - NO WAY BACK");
        Q.checkPrompt("ONE-WAY MIRROR - NO WAY BACK", "1H one-way mirror prompt");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1H, 200.0, 175.0);
        Q.step(120);
        Q.shot("aff_1H_pillars_near", "1H wall pillars near — NW pillar at (150,112) + banners, player beside wall");
    }

    // ---------------- 1J: ambush doors sealed ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1J, 714.0, 430.0);
        Q.step(30);
        Q.shot("aff_1J_ambush_idle", "1J ambush idle — doors sealed, Stalfos emerging, player at entry");
        Q.checkPrompt("DEFEAT THE STALFOS TO OPEN THE WAY", "1J ambush idle prompt");
        Q.check(Q.mod.isRoomAmbushStarted(ch3::R_1J), "1J ambush started on entry");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1J, 729.0, 430.0);
        Q.step(8);
        Q.check(Q.mod.getRoomId() == ch3::R_1J, "1J sealed-door prompt zone does not trigger transition");
        Q.shot("aff_1J_door_sealed_near", "1J E door sealed (ambush) — prompt THE DOORS ARE SEALED - DEFEAT THE STALFOS");
        Q.checkPrompt("THE DOORS ARE SEALED - DEFEAT THE STALFOS", "1J sealed door prompt");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1J, 733.0, 430.0);
        Q.step(4);
        Q.shot("aff_1J_door_sealed_denied", "1J E door sealed denied — short float DEFEAT THE STALFOS + prompt");
    }

    // ---------------- 1K: chest ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1K, 400.0, 300.0);
        Q.step(132);
        Q.shot("aff_1K_chest_idle", "1K shard chest idle — astrolabe + pillars, chest on upper dais, one-way mirror E");
        Q.walkTo(400.0, 212.0);
        Q.step(6);
        Q.shot("aff_1K_chest_near", "1K Compass chest near — prompt [E] OPEN CHEST - COMPASS + SHARD");
        Q.checkPrompt("[E] OPEN CHEST - COMPASS + SHARD", "1K Compass chest prompt");
    }

    // ---------------- 1L: floor tile + mirror pools ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1L, 480.0, 260.0);
        Q.step(110);
        Q.shot("aff_1L_tile_idle", "1L floor tile idle — tile by E door (opens 1M), mirror pools, Popos/Bubbles");
        Q.walkTo(590.0, 300.0);
        Q.step(8);
        Q.shot("aff_1L_tile_near", "1L floor tile near — player 28px from tile (proximity cue, not stepped)");
        Q.checkPrompt("STEP ON THE FLOOR TILE", "1L floor tile near prompt");
        Q.check((Q.mod.getOpenLocks() & (1u << 20)) == 0, "1L tile not pressed while standing near");
        Q.walkTo(618.0, 300.0);
        Q.step(8);
        Q.shot("aff_1L_tile_pressed", "1L floor tile pressed — tile lit, E door (1M) open");
        Q.checkPrompt("", "1L pressed prompt cleared");
        Q.check((Q.mod.getOpenLocks() & (1u << 20)) != 0, "1L floor tile opens lock20");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1L, 400.0, 160.0);
        Q.step(110);
        Q.walkPath((QA::Pt[]){ QA::Pt(400, 230), QA::Pt(300, 280), QA::Pt(210, 330), QA::Pt(170, 400), QA::Pt(165, 430) }, 5);
        Q.step(8);
        Q.shot("aff_1L_mirrorpool_near", "1L mirror pool — player standing in left floor mirror pool at (150,430) (walkable, flat)");
    }
    {
        Q.fresh();
        Q.mod.qaGiveSmallKeys(1);
        Q.mod.qaTeleportRoom(ch3::R_1L, 72.0, 300.0);
        Q.step(132);
        Q.check(Q.mod.getRoomId() == ch3::R_1L, "1L W small-key prompt zone does not consume the key");
        Q.shot("aff_1L_door_smallkey_ready", "1L W small-key door — prompt TOUCH TO UNLOCK - SMALL KEY (key held)");
        Q.checkPrompt("TOUCH TO UNLOCK - SMALL KEY", "1L small-key ready prompt");
    }

    // ---------------- 1M: key jar ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1M, 460.0, 250.0);
        Q.step(110);
        Q.shot("aff_1M_keyjar_idle", "1M urn gallery idle — 8 urns, key jar on east top (idle tell)");
        Q.walkTo(580.0, 258.0);
        Q.step(8);
        Q.shot("aff_1M_keyjar_near", "1M key jar near — player 38px from key urn (prompt SHOOT THE URN - A KEY LIES WITHIN)");
        Q.checkPrompt("SHOOT THE URN - A KEY LIES WITHIN", "1M key urn prompt");
        Q.aimFire(580.0, 220.0, 18);
        Q.step(4);
        Q.shot("aff_1M_keyjar_broken", "1M key jar broken — urn shatters, small key drops with A KEY! float");
        Q.checkPrompt("SMALL KEY - OPENS A SMALL-KEY DOOR", "1M dropped key prompt");
        Q.check((Q.mod.getRoomPots(ch3::R_1M) & (1u << 3)) != 0, "1M key jar breaks and drops its key");
    }

    // ---------------- 1N: guard / cleared tile / chest drop / chest / opened ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1N, 620.0, 420.0);
        Q.step(56);
        Q.walkTo(400.0, 400.0);
        Q.step(8);
        Q.shot("aff_1N_guarded_idle", "1N idle (guarded) — Bubbles over the locked tile, prompt CLEAR THE ROOM TO UNLOCK THE TILE");
        Q.checkPrompt("CLEAR THE ROOM TO UNLOCK THE TILE", "1N guarded tile prompt");
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft);
        Q.step(100);               // let "THE TILE IS OPEN - STEP ON IT" banner fade (90f) before staging
        Q.walkTo(400.0, 430.0);
        Q.walkTo(400.0, 400.0);
        Q.step(8);
        Q.shot("aff_1N_cleared_tile_near", "1N cleared tile near — Bubbles gone, banner faded, prompt STEP ON THE TILE TO DROP THE CHEST");
        Q.checkPrompt("STEP ON THE TILE TO DROP THE CHEST", "1N cleared tile prompt");
        Q.check(Q.mod.isRoomCleared(ch3::R_1N) && !Q.mod.isRoomChestDropped(ch3::R_1N), "1N cleared, chest not yet dropped");
        Q.walkTo(400.0, 370.0);
        Q.step(8);
        Q.shot("aff_1N_chest_dropping", "1N chest drop — step tile, Big Key chest falls with shake + float");
        Q.step(105);               // let the drop banner/burst fade before the settled-state shots
        Q.walkTo(400.0, 440.0);
        Q.step(8);
        Q.shot("aff_1N_chest_dropped_idle", "1N chest dropped idle — chest resting on dais, player away (no prompt yet)");
        Q.checkPrompt("", "1N chest dropped idle prompt (controls strip)");
        Q.walkTo(400.0, 360.0);
        Q.step(6);
        Q.shot("aff_1N_chest_near", "1N Big Key chest near — prompt [E] CLAIM THE BIG KEY");
        Q.checkPrompt("[E] CLAIM THE BIG KEY", "1N Big Key chest prompt");
        Q.pressE();
        Q.step(2);
        Q.revealDlg();
        Q.shot("aff_1N_bigkey_dialogue", "1N Big Key claim — dialogue over the opened chest");
        Q.autoDlg(300);
        Q.step(14);
        Q.shot("aff_1N_chest_opened", "1N Big Key chest opened — empty golden chest, Big Key in HUD");
        Q.checkPrompt("EMPTY", "1N opened chest prompt");
        Q.check(Q.mod.isRoomChestOpened(ch3::R_1N) && Q.mod.hasBigKey(), "1N Big Key chest opens with E and grants Big Key");
    }

    // ---------------- 1O: braziers unlit / near / 1lit / half / lit + key + key bearer ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1O, 400.0, 508.0);
        Q.step(90);
        double lumDark = Q.meanLum();
        Q.shot("aff_1O_brazier_idle", "1O braziers idle — 0/4 lit (dark overlay), prompt [SPACE] LIGHT THE BRAZIERS - 0 / 4");
        Q.checkPrompt("[SPACE] LIGHT THE BRAZIERS - 0 / 4", "1O dark idle prompt (0/4)");
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft);
        Q.step(4);
        Q.walkPath((QA::Pt[]){ QA::Pt(300, 450), QA::Pt(230, 350), QA::Pt(230, 250) }, 3);
        Q.step(6);
        Q.shot("aff_1O_brazier_near", "1O brazier near — player beside unlit brazier (prompt [SPACE] SHOOT THE BRAZIER, dark)");
        Q.checkPrompt("[SPACE] SHOOT THE BRAZIER", "1O brazier near prompt");
        Q.aimFire(230.0, 200.0, 16);
        Q.step(4);
        Q.shot("aff_1O_brazier_1lit", "1O brazier lit 1/4 — first brazier burning, prompt counts 1 / 4, darkness starts to lift");
        Q.checkPrompt("[SPACE] LIGHT THE BRAZIERS - 1 / 4", "1O 1/4 lit prompt");
        Q.walkPath((QA::Pt[]){ QA::Pt(300, 300), QA::Pt(450, 290), QA::Pt(570, 290) }, 3);
        Q.aimFire(570.0, 200.0, 16);
        Q.step(6);
        Q.shot("aff_1O_brazier_half", "1O braziers half — 2/4 lit, prompt counts 2 / 4, room visibly brighter");
        Q.checkPrompt("[SPACE] LIGHT THE BRAZIERS - 2 / 4", "1O 2/4 lit prompt");
        Q.walkPath((QA::Pt[]){ QA::Pt(450, 480), QA::Pt(300, 510), QA::Pt(230, 510) }, 3);
        Q.aimFire(230.0, 420.0, 16);
        Q.walkPath((QA::Pt[]){ QA::Pt(300, 510), QA::Pt(450, 510), QA::Pt(570, 510) }, 3);
        Q.aimFire(570.0, 420.0, 16);
        Q.step(6);
        double lumLit = Q.meanLum();
        Q.shot("aff_1O_brazier_lit", "1O braziers lit — 4/4 lit, full room readable, key lying at center (key bearer defeated; controls prompt)");
        Q.checkPrompt("", "1O lit prompt cleared (key bearer defeated, key not yet in pickup range)");
        printf("  1O luminance: dark=%.2f lit=%.2f\n", lumDark, lumLit);
        Q.check(lumLit > lumDark + 8.0, "1O lit room is clearly brighter than dark room (luminance)");
        Q.check((Q.mod.getRoomPots(ch3::R_1O) & 0xF) == 0xF, "1O all 4 braziers register as lit");
        Q.walkPath((QA::Pt[]){ QA::Pt(500, 300), QA::Pt(340, 300), QA::Pt(340, 210), QA::Pt(400, 200) }, 4);
        Q.step(8);
        Q.shot("aff_1O_key_near", "1O small key near — dropped key on the floor, player 30px away (proximity cue)");
        Q.checkPrompt("SMALL KEY - OPENS A SMALL-KEY DOOR", "1O key near prompt");
        Q.check(Q.mod.getSmallKeys() == 0, "1O key not auto-collected from 30px");
        Q.walkTo(400.0, 190.0);
        Q.step(6);
        Q.shot("aff_1O_key_picked", "1O small key picked — SMALL KEY float + HUD key count");
        Q.checkPrompt("", "1O key picked prompt cleared");
        Q.check(Q.mod.getSmallKeys() == 1, "1O key picked up at 20px");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1O, 400.0, 508.0);
        Q.step(30);
        Q.shot("aff_1O_keybearer_idle", "1O key bearer idle — gold key sigil on the Eyegore at center-top, dark room");
        Q.checkPrompt("[SPACE] LIGHT THE BRAZIERS - 0 / 4", "1O keybearer idle prompt");
        Q.walkPath((QA::Pt[]){ QA::Pt(340, 430), QA::Pt(340, 330), QA::Pt(340, 210), QA::Pt(400, 200) }, 4);
        Q.step(6);
        Q.shot("aff_1O_keybearer_near", "1O key bearer near — Eyegore wakes with key sigil, player close (proximity)");
        Q.checkPrompt("THE GILDED EYEGORE HOLDS A KEY", "1O keybearer near prompt");
    }

    // ---------------- 1P: floor shard ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1P, 120.0, 300.0);
        Q.step(100);
        Q.shot("aff_1P_shard_idle", "1P floor shard idle — shard floating low over pedestal, 2 Bubbles");
        Q.walkTo(350.0, 326.0);
        Q.step(8);
        Q.shot("aff_1P_shard_near", "1P floor shard near — player 50px away (prompt ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN)");
        Q.checkPrompt("ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN", "1P shard near prompt");
        Q.check(Q.mod.getShards() == 0, "1P shard not collected from 50px");
        Q.walkTo(400.0, 326.0);
        Q.step(5);
        Q.shot("aff_1P_shard_pickup", "1P floor shard pickup — collection flash + ENERGY TRIGGER SHARD float");
        Q.check(Q.mod.getShards() == 1, "1P shard collected on contact");
    }

    // ---------------- 2A: pot switch ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_2A, 600.0, 400.0);
        Q.step(100);
        Q.shot("aff_2A_pots_idle", "2A pots idle — 4 pots around SW switch corner; SW switch urn carries the gold base-rune tell");
        Q.walkPath((QA::Pt[]){ QA::Pt(560, 410), QA::Pt(500, 470), QA::Pt(470, 510), QA::Pt(430, 485) }, 4);
        Q.step(6);
        Q.shot("aff_2A_pots_near", "2A SW pot near — player beside hidden-switch pot (urn prompt, switch hidden)");
        Q.checkPrompt("SHOOT THE URN - A SWITCH LIES BELOW", "2A SW urn prompt");
        Q.aimFire(430.0, 440.0, 18);
        Q.step(4);
        Q.shot("aff_2A_switch_revealed", "2A hidden switch revealed — SW pot broken, switch unpressed");
        Q.checkPrompt("STEP ON THE SWITCH", "2A revealed switch prompt");
        Q.check((Q.mod.getOpenLocks() & (1u << 23)) == 0, "2A switch unpressed before stepping");
        Q.walkTo(430.0, 440.0);
        Q.step(8);
        Q.shot("aff_2A_switch_pressed", "2A switch pressed — plate down, W door (2B) open");
        Q.checkPrompt("", "2A pressed prompt cleared");
        Q.check((Q.mod.getOpenLocks() & (1u << 23)) != 0, "2A SW switch opens lock23");
    }

    // ---------------- 2B: neutral plates / guarded / pressed / trap ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_2B, 712.0, 300.0);
        Q.step(110);
        Q.check(Q.mod.getRoomPlates(ch3::R_2B) == 0, "2B plates neutral before any press");
        Q.shot("aff_2B_plates_idle", "2B plates idle — neutral tiles (no pre-highlight), 3 Eyegores on S/W/E");
        Q.checkPrompt("TEST THE FLOOR PLATES - ONE OPENS THE WAY", "2B idle fallback prompt");
        Q.walkPath((QA::Pt[]){ QA::Pt(650, 360), QA::Pt(560, 430), QA::Pt(480, 450), QA::Pt(400, 400) }, 4);
        Q.step(6);
        Q.shot("aff_2B_plate_guard_near", "2B correct plate near (guarded) — neutral plate + Eyegore guard, player 30px away");
        Q.checkPrompt("STEP ON A FLOOR PLATE", "2B plate near prompt");
        Q.check(Q.mod.getRoomPlates(ch3::R_2B) == 0, "2B correct plate not pressed while guarded (player nearby)");
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft);
        Q.step(6);
        Q.walkTo(400.0, 430.0);
        Q.step(8);
        Q.shot("aff_2B_plate_pressed", "2B correct plate pressed — S tile lit, W door (2C) open");
        Q.checkPrompt("", "2B solved prompt cleared");
        Q.check((Q.mod.getRoomPlates(ch3::R_2B) & 1) != 0, "2B south plate registers when stepped");
        Q.check((Q.mod.getOpenLocks() & (1u << 24)) != 0, "2B correct plate opens lock24");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_2B, 400.0, 220.0);
        Q.step(100);
        Q.walkTo(400.0, 175.0);
        Q.step(3);
        Q.shot("aff_2B_trap", "2B trap tile — north plate fires A TRAP! + darts, neutral plates elsewhere");
        Q.checkPrompt("TEST THE FLOOR PLATES - ONE OPENS THE WAY", "2B trap fallback prompt");
        Q.check((Q.mod.getRoomPlates(ch3::R_2B) & (1 << 3)) != 0, "2B north trap plate registers");
        Q.check((Q.mod.getOpenLocks() & (1u << 24)) == 0, "2B trap tile does not open lock24");
    }

    // ---------------- 2C: neutral plates / near / pressed / trap ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_2C, 712.0, 300.0);
        Q.step(110);
        Q.check(Q.mod.getRoomPlates(ch3::R_2C) == 0, "2C plates neutral before any press");
        Q.shot("aff_2C_plates_idle", "2C plates idle — neutral glyph tiles, fast orbs, no pre-highlight");
        Q.checkPrompt("TEST THE FLOOR GLYPHS - ONE OPENS THE WAY", "2C idle fallback prompt");
        Q.walkPath((QA::Pt[]){ QA::Pt(650, 230), QA::Pt(500, 210), QA::Pt(300, 190), QA::Pt(230, 180), QA::Pt(210, 172) }, 5);
        Q.step(8);
        Q.shot("aff_2C_plate_near", "2C NW glyph near — neutral tile, player 32px away (proximity cue, not pressed)");
        Q.checkPrompt("STEP ON A FLOOR GLYPH", "2C glyph near prompt");
        Q.check(Q.mod.getRoomPlates(ch3::R_2C) == 0, "2C NW plate not pressed while standing near");
        Q.walkTo(178.0, 170.0);
        Q.step(8);
        Q.shot("aff_2C_plate_pressed_live", "2C NW glyph pressed with enemies still around — W door open, fallback prompt already cleared (lock25 gated)");
        Q.check((Q.mod.getRoomPlates(ch3::R_2C) & 1) != 0, "2C NW plate registers when stepped");
        Q.check((Q.mod.getOpenLocks() & (1u << 25)) != 0, "2C NW plate opens lock25");
        Q.checkPrompt("", "2C fallback prompt cleared as soon as NW glyph opens lock25 (was a nit, fixed)");
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft);
        Q.step(8);
        Q.shot("aff_2C_plate_pressed", "2C NW glyph pressed + room cleared — tile lit, W door (2D) open, controls prompt");
        Q.checkPrompt("", "2C solved prompt cleared");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_2C, 500.0, 220.0);
        Q.step(100);
        Q.walkTo(400.0, 165.0);
        Q.step(3);
        Q.shot("aff_2C_trap", "2C trap glyph — top-center glyph fires A TRAP! + darts, neutral plates elsewhere");
        Q.checkPrompt("TEST THE FLOOR GLYPHS - ONE OPENS THE WAY", "2C trap fallback prompt");
        Q.check((Q.mod.getRoomPlates(ch3::R_2C) & (1 << 2)) != 0, "2C top trap glyph registers");
        Q.check((Q.mod.getOpenLocks() & (1u << 25)) == 0, "2C trap glyph does not open lock25");
    }

    // ---------------- 2D: raised benches + crimson Eyegore ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_2D, 712.0, 470.0);
        Q.step(40);
        Q.shot("aff_2D_benches_idle", "2D raised benches idle — two stone benches (blocking), 2 Stalfos + red Eyegore; room hint CRIMSON EYEGORES ONLY FEAR THE PRISM CANNON");
        Q.checkPrompt("CRIMSON EYEGORES ONLY FEAR THE PRISM CANNON", "2D room hint while a crimson Eyegore is alive");
        Q.walkPath((QA::Pt[]){ QA::Pt(650, 430), QA::Pt(580, 400), QA::Pt(520, 420) }, 3);
        Q.step(8);
        Q.shot("aff_2D_benches_near", "2D raised bench near — player beside bench edge (blocking prop, no prompt)");
        int redIdx = -1;
        for (int i = 0; i < Q.mod.getEnemyCount(); ++i) {
            double x, y; int t, hp;
            if (Q.mod.qaEnemyInfo(i, x, y, t, hp) && t == ch3::EN_RED_EYEGORE) redIdx = i;
        }
        Q.check(redIdx >= 0, "2D has a crimson (red) Eyegore");
        Q.walkTo(400.0, 390.0);
        Q.step(8);
        Q.shot("aff_2D_crimson_near", "2D crimson Eyegore near — red sentinel awake, player below (proximity)");
        Q.checkPrompt("CRIMSON EYEGORES ONLY FEAR THE PRISM CANNON", "2D crimson Eyegore near prompt");
        double ex, ey; int et, ehp;
        Q.mod.qaEnemyInfo(redIdx, ex, ey, et, ehp);
        int hpBefore = ehp;
        Q.aimFire(400.0, 310.0, 16);
        Q.step(3);
        Q.shot("aff_2D_crimson_immune", "2D crimson Eyegore — basic bullets deflect (IMMUNE), HP unchanged");
        Q.mod.qaEnemyInfo(redIdx, ex, ey, et, ehp);
        Q.check(ehp == hpBefore && ehp == 8, "2D crimson Eyegore HP unchanged by basic bullets (8)");
    }

    // ---------------- 2E: spectral knights + pots ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_2E, 400.0, 430.0);
        Q.step(70);
        Q.shot("aff_2E_knights_idle", "2E spectral knights idle — 4 knight statues at corners, Popos + red Eyegores, 6 pots");
        Q.checkPrompt("DEFEAT EVERY ENEMY TO OPEN THE WAY", "2E idle prompt");
        Q.walkPath((QA::Pt[]){ QA::Pt(430, 430), QA::Pt(480, 470), QA::Pt(560, 455) }, 3);
        Q.step(8);
        Q.shot("aff_2E_pots_near", "2E pots near — player beside a pot in the south row (prompt SHOOT THE URN)");
        Q.checkPrompt("SHOOT THE URN", "2E normal urn prompt");
        Q.walkPath((QA::Pt[]){ QA::Pt(480, 420), QA::Pt(400, 340), QA::Pt(300, 300), QA::Pt(180, 220) }, 4);
        Q.step(8);
        Q.shot("aff_2E_knights_near", "2E spectral knight near — knight statue at NW corner (blocking prop, no prompt)");
    }

    // ---------------- HUD / lock-on / beam (affordance framing on 2B) ----------------
    {
        Q.fresh();
        Q.mod.qaGiveCannon();
        Q.mod.qaTeleportRoom(ch3::R_2B, 712.0, 300.0);
        Q.step(110);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_LSHIFT] = 1;
        for (int i = 0; i < 90 && Q.mod.getLockTimer() < 60; ++i) Q.step();
        Q.shot("aff_lock_on_enemy", "Lock-on affordance — reticle on MIRROR EYEGORE, 60/120 charge, HUD lock status");
        for (int i = 0; i < 120 && Q.mod.getLockShots() == 0; ++i) Q.step();
        Q.shot("aff_beam_fire", "Prism beam fire — beam + impact flash + RECOVERING HUD");
        Q.step(8);
        Q.shot("aff_beam_impact", "Prism beam impact — target destruction + beam midpoint");
        Q.clearKeys(); Q.step(4);
    }

    // ---------------- Palace Map (1G) + Compass (1K): dual-reward chests, TAB overlay, wayfinder, ping ----------------
    {
        // 1G Map chest opened: PALACE MAP float + shard 1 + map dialogue line 1
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1G, 350.0, 300.0);
        Q.step(100);
        Q.walkPath((QA::Pt[]){ QA::Pt(450, 240), QA::Pt(540, 215) }, 2);
        Q.step(6);
        Q.pressE();
        Q.step(3);
        for (int i = 0; i < 60 && !Q.dlg.isActive(); ++i) Q.step();
        Q.step(17);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_RETURN] = 1; Q.step();
        Q.clearKeys(); Q.step(5);
        Q.shot("map_1G_map_chest", "1G Map chest opened — PALACE MAP + ENERGY TRIGGER SHARD floats, shard 1 + Map, Bryssa dialogue (line 1)");
        Q.check(Q.mod.hasMapItem(), "1G chest grants Palace Map");
        Q.check((Q.mod.getShardMask() & (1u << 1)) != 0, "1G chest also grants shard 1 (dual reward)");
        Q.check(Q.mod.getShards() == 1, "1G chest: shard counter 1/4");
        Q.checkPrompt("EMPTY", "1G opened chest prompt");
        Q.autoDlg(400);
    }
    {
        // 1K Compass chest opened (with Map already held -> TAB line)
        Q.fresh();
        Q.mod.qaGiveMap();
        Q.mod.qaTeleportRoom(ch3::R_1K, 400.0, 300.0);
        Q.step(132);
        Q.walkTo(400.0, 212.0);
        Q.step(6);
        Q.pressE();
        Q.step(3);
        for (int i = 0; i < 60 && !Q.dlg.isActive(); ++i) Q.step();
        Q.step(17);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_RETURN] = 1; Q.step();
        Q.clearKeys(); Q.step(5);
        Q.shot("map_1K_compass_chest", "1K Compass chest opened — COMPASS + ENERGY TRIGGER SHARD floats, shard 2 + Compass, Bryssa dialogue (line 1)");
        Q.check(Q.mod.hasCompassItem(), "1K chest grants Compass");
        Q.check((Q.mod.getShardMask() & (1u << 2)) != 0, "1K chest also grants shard 2 (dual reward)");
        Q.check(Q.mod.getShards() == 1, "1K chest: shard 2 collected (counter 1/4 here; staged run starts with Map only)");
        Q.autoDlg(500);
    }
    {
        // 1K Compass chest without Map: chart-room dialogue variant, Map still absent
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1K, 400.0, 300.0);
        Q.step(132);
        Q.walkTo(400.0, 212.0);
        Q.step(6);
        Q.pressE();
        Q.step(3);
        for (int i = 0; i < 60 && !Q.dlg.isActive(); ++i) Q.step();
        Q.step(17);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_RETURN] = 1; Q.step();
        Q.clearKeys(); Q.step(5);
        Q.shot("map_1K_compass_chest_nomap", "1K Compass chest opened without Map — COMPASS float + compass dialogue (line 1)");
        Q.check(Q.mod.hasCompassItem() && !Q.mod.hasMapItem(), "compass-only run: Compass yes, Map no");
        Q.autoDlg(500);
    }
    {
        // TAB without Map: NO MAP toast, no overlay
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1A, -1.0, -1.0);
        Q.step(110);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step();
        Q.clearKeys(); Q.step(2);
        Q.shot("map_no_map_toast", "TAB without Map — NO MAP - CHART ROOM HOLDS IT toast, no overlay");
        Q.check(!Q.mod.isMapOpen(), "TAB without Map keeps overlay closed");
        Q.check(Q.ftHas("NO MAP - CHART ROOM HOLDS IT"), "TAB without Map shows the NO MAP toast");
        Q.step(100);
    }
    {
        // Real compass ping on a real door entry: 1O E door -> 1P (floor shard marked) with Compass
        Q.fresh();
        Q.mod.qaGiveCompass();
        Q.mod.qaTeleportRoom(ch3::R_1O, 700.0, 300.0);
        Q.step(20);
        Q.check(Q.mod.getRoomId() == ch3::R_1O, "ping setup: in 1O near E door");
        Q.clearKeys(); Q.keys[SDL_SCANCODE_D] = 1;
        for (int i = 0; i < 90 && Q.mod.getRoomId() != ch3::R_1P; ++i) Q.step();
        Q.clearKeys(); Q.step(8);
        Q.shot("map_compass_ping_toast", "Compass ping on real door entry 1O→1P — toast COMPASS: A FLOOR SHARD IS HERE + HUD chips/wayfinder");
        Q.check(Q.mod.getRoomId() == ch3::R_1P, "walked 1O E door -> 1P");
        Q.check(Q.mod.getMapPingTimer() > 60, "compass ping fires on real door entry (1P)");
        Q.check(Q.mod.getMapPingRoom() == ch3::R_1P, "compass ping room = 1P");
        Q.check((Q.mod.qaMapMarkMask(ch3::R_1P) & ch3map::MK_SHARD) != 0, "1P marked MK_SHARD");
        Q.step(100);
    }


    // ---------------- Map overlay states + compass HUD / wayfinder / 2F gating ----------------
    {
        // Map only, early: real 1G Map chest after visiting 1A/1B/1C (no Compass)
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1A, -1.0, -1.0); Q.step(4);
        Q.mod.qaTeleportRoom(ch3::R_1B, -1.0, -1.0); Q.step(4);
        Q.mod.qaTeleportRoom(ch3::R_1C, -1.0, -1.0); Q.step(4);
        Q.mod.qaTeleportRoom(ch3::R_1G, 350.0, 300.0); Q.step(100);
        Q.walkPath((QA::Pt[]){ QA::Pt(450, 240), QA::Pt(540, 215) }, 2);
        Q.step(6);
        Q.pressE();
        Q.step(3);
        Q.autoDlg(500);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step();
        Q.clearKeys(); Q.step(20);
        Q.shot("map_overlay_map_only", "Map overlay — Map only (early): visited 1A/1B/1C/1G, no Compass; 1B sits between sealed pair1 (1A↔1B) and pair2 (1B↔1C); 1G current YOU, no marks/path; COMPASS WILL MARK WHAT REMAINS");
        Q.check(Q.mod.isMapOpen(), "TAB opens the map overlay (map only)");
        Q.check(Q.mod.hasMapItem() && !Q.mod.hasCompassItem(), "overlay shot: Map only, no Compass");
        Q.check(Q.mod.qaMapTargetRoom() == ch3::R_1K, "map-only state: next target is 1K (compass chest)");
        Q.check(Q.mod.qaMapMarkMask(ch3::R_1G) == 0, "opened 1G chest no longer marked");
        Q.check((Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) == 0 && (Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2)) == 0,
                "map-only: pair1 & pair2 sealed (1A mirror + 1B crystals untouched)");
        Q.check(Q.mod.isRoomVisited(ch3::R_1A) && Q.mod.isRoomVisited(ch3::R_1B), "map-only: 1A/1B visited flags set");
        Q.check(Q.mod.qaMapMarkMask(ch3::R_1A) == 0 && Q.mod.qaMapMarkMask(ch3::R_1B) == 0, "map-only: 1A/1B carry no objective marks");
        Q.check(Q.mod.qaMapPathMask() != 0 && (Q.mod.qaMapPathMask() & (1u << ch3::R_1K)) != 0, "map-only: path to 1K computed");
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step(); Q.clearKeys(); Q.step(2);
        Q.check(!Q.mod.isMapOpen(), "TAB closes the map overlay");
    }
    {
        // Map + compass, mid: real 1G Map + 1K Compass opened; visited 1A/1B/1C/1D/1E/1G/1K/1L; 1D W switch (7/8);
        // 1 small key; current 1C -> target = nearest key source 1M (route 1C->1L->1M)
        Q.fresh();
        Q.mod.qaSetInvincible(1000000000);
        Q.mod.qaTeleportRoom(ch3::R_1G, 350.0, 300.0); Q.step(100);
        Q.walkPath((QA::Pt[]){ QA::Pt(450, 240), QA::Pt(540, 215) }, 2); Q.step(6);
        Q.pressE(); Q.step(3); Q.autoDlg(500);
        Q.mod.qaTeleportRoom(ch3::R_1K, 400.0, 300.0); Q.step(132);
        Q.walkTo(400.0, 212.0); Q.step(6);
        Q.pressE(); Q.step(3); Q.autoDlg(600);
        Q.mod.qaTeleportRoom(ch3::R_1D, -1.0, -1.0); Q.step(2);
        Q.walkPath((QA::Pt[]){ QA::Pt(400, 400), QA::Pt(260, 340), QA::Pt(240, 315) }, 3);
        Q.aimFire(170.0, 315.0, 20);
        Q.walkTo(170.0, 315.0);
        Q.step(10);
        Q.mod.qaTeleportRoom(ch3::R_1A, -1.0, -1.0); Q.step(4);
        Q.mod.qaTeleportRoom(ch3::R_1B, -1.0, -1.0); Q.step(4);
        Q.mod.qaTeleportRoom(ch3::R_1E, -1.0, -1.0); Q.step(4);
        Q.mod.qaTeleportRoom(ch3::R_1L, -1.0, -1.0); Q.step(4);
        Q.mod.qaGiveSmallKeys(1);
        Q.mod.qaTeleportRoom(ch3::R_1C, -1.0, -1.0); Q.step(40);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step();
        Q.clearKeys(); Q.step(20);
        Q.shot("map_overlay_map_compass_mid", "Map overlay — Map + Compass mid (current 1C): 1G/1K opened, 1D W switch open (7/8), 1 small key; target 1M (nearest key source), route 1C→1L→1M, marks on remaining objectives");
        Q.check(Q.mod.isMapOpen(), "TAB opens the map overlay (mid)");
        Q.check((Q.mod.getOpenLocks() & (1u << 7)) != 0, "mid overlay setup: lock 7 open");
        Q.check(Q.mod.hasMapItem() && Q.mod.hasCompassItem(), "mid: Map + Compass held (real chests)");
        Q.check((Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) == 0 && (Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2)) == 0,
                "mid: pair1/pair2 still sealed (1A/1B not solved; only visited)");
        Q.check(Q.mod.isRoomVisited(ch3::R_1A) && Q.mod.isRoomVisited(ch3::R_1B), "mid: 1A/1B visited flags set");
        Q.check(Q.mod.qaMapMarkMask(ch3::R_1A) == 0 && Q.mod.qaMapMarkMask(ch3::R_1B) == 0, "mid: 1A/1B carry no marks");
        Q.check(Q.mod.getRoomId() == ch3::R_1C, "mid: current room is 1C (not standing in the 1A mirror)");
        Q.check(Q.mod.qaMapTargetRoom() == ch3::R_1M, "mid target = 1M (nearest key source from 1C)");
        Q.check(Q.mod.qaMapTargetKind() == ch3map::TK_SMALLKEY, "mid target kind = TK_SMALLKEY");
        Q.check(Q.mod.qaMapMarkMask(ch3::R_1G) == 0 && Q.mod.qaMapMarkMask(ch3::R_1K) == 0, "mid: opened 1G/1K marks cleared");
        Q.check((Q.mod.qaMapMarkMask(ch3::R_1C) & ch3map::MK_CHEST) != 0, "mid: 1C marked MK_CHEST");
        Q.check((Q.mod.qaMapMarkMask(ch3::R_1N) & ch3map::MK_BIGKEY) != 0, "mid: 1N marked MK_BIGKEY");
        Q.check((Q.mod.qaMapMarkMask(ch3::R_1D) & ch3map::MK_BIGCHEST) != 0, "mid: 1D marked MK_BIGCHEST");
        Q.check((Q.mod.qaMapMarkMask(ch3::R_1M) & ch3map::MK_SMALLKEY) != 0 && (Q.mod.qaMapMarkMask(ch3::R_1O) & ch3map::MK_SMALLKEY) != 0, "mid: 1M/1O marked MK_SMALLKEY");
        Q.check((Q.mod.qaMapMarkMask(ch3::R_1P) & ch3map::MK_SHARD) != 0, "mid: 1P marked MK_SHARD");
        Q.check((Q.mod.qaMapMarkMask(ch3::R_2F) & ch3map::MK_BOSS) != 0, "mid: 2F marked MK_BOSS");
        Q.check(Q.mod.qaMapGuideMode() == 1 && Q.mod.qaMapGuideLabel() == "1M", "mid: door wayfinder toward 1M");
        Q.check(Q.mod.qaMapGuideSide() == ch3::SIDE_E, "mid: wayfinder on 1C E door (to 1L)");
        Q.check((Q.mod.qaMapPathMask() & (1u << ch3::R_1C)) != 0 && (Q.mod.qaMapPathMask() & (1u << ch3::R_1L)) != 0 &&
                (Q.mod.qaMapPathMask() & (1u << ch3::R_1M)) != 0, "mid: path includes 1C, 1L, 1M");
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step(); Q.clearKeys(); Q.step(2);
    }
    {
        // Late / pre-boss: REAL state (1G/1K/1C/1N/1D/1M/1O/1P collected, all visited), current 2E -> target 2F
        Q.fresh();
        Q.mod.qaSetInvincible(1000000000);
        // 1G Map chest
        Q.mod.qaTeleportRoom(ch3::R_1G, 350.0, 300.0); Q.step(100);
        Q.walkPath((QA::Pt[]){ QA::Pt(450, 240), QA::Pt(540, 215) }, 2); Q.step(6);
        Q.pressE(); Q.step(3); Q.autoDlg(500);
        // 1K Compass chest
        Q.mod.qaTeleportRoom(ch3::R_1K, 400.0, 300.0); Q.step(132);
        Q.walkTo(400.0, 212.0); Q.step(6);
        Q.pressE(); Q.step(3); Q.autoDlg(600);
        // 1C shard chest
        Q.mod.qaTeleportRoom(ch3::R_1C, 560.0, 400.0); Q.step(100);
        Q.walkPath((QA::Pt[]){ QA::Pt(620, 410), QA::Pt(690, 390) }, 2); Q.step(6);
        Q.pressE(); Q.step(6);
        // 1P floor shard
        Q.mod.qaTeleportRoom(ch3::R_1P, 120.0, 300.0); Q.step(100);
        Q.walkPath((QA::Pt[]){ QA::Pt(300, 300), QA::Pt(400, 326) }, 2); Q.step(8);
        // 1M small key
        Q.mod.qaTeleportRoom(ch3::R_1M, 460.0, 250.0); Q.step(110);
        Q.walkTo(580.0, 258.0); Q.step(6);
        Q.aimFire(580.0, 220.0, 18); Q.step(4);
        Q.walkTo(580.0, 238.0); Q.step(10);
        // 1O small key (key bearer -> key)
        Q.mod.qaTeleportRoom(ch3::R_1O, 400.0, 508.0); Q.step(20);
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft); Q.step(8);
        Q.walkPath((QA::Pt[]){ QA::Pt(500, 300), QA::Pt(340, 300), QA::Pt(340, 210), QA::Pt(400, 200) }, 4);
        Q.step(6);
        Q.walkTo(400.0, 190.0); Q.step(10);
        // 1N Big Key chest (clear -> tile -> drop -> open)
        Q.mod.qaTeleportRoom(ch3::R_1N, 620.0, 420.0); Q.step(56);
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft); Q.step(100);
        Q.walkTo(400.0, 430.0); Q.walkTo(400.0, 400.0); Q.step(8);
        Q.walkTo(400.0, 370.0); Q.step(110);
        Q.walkTo(400.0, 440.0); Q.step(8);
        Q.walkTo(400.0, 360.0); Q.step(6);
        Q.pressE(); Q.step(3); Q.autoDlg(500);
        // after 1N opened + keys picked: target = 1D Prism Cannon
        Q.check(Q.mod.qaMapTargetRoom() == ch3::R_1D && Q.mod.qaMapTargetKind() == ch3map::TK_CANNON, "after 1N Big Key: target = 1D Prism Cannon");
        // 1D Prism Cannon (Big Key held; skulls -> clear -> open big chest)
        Q.mod.qaTeleportRoom(ch3::R_1D, 400.0, 470.0); Q.step(134);
        Q.walkTo(400.0, 370.0); Q.step(20);
        Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft); Q.step(12);
        Q.walkTo(400.0, 352.0); Q.step(6);
        Q.pressE(); Q.step(3); Q.autoDlg(500);
        Q.check(Q.mod.qaMapTargetRoom() == ch3::R_2F && Q.mod.qaMapTargetKind() == ch3map::TK_BOSS, "after 1D Cannon: target = 2F Mirror Bryssa");
        // visit the remaining rooms so the map is complete; open all side doors
        int rest[] = { ch3::R_1A, ch3::R_1B, ch3::R_1E, ch3::R_1F, ch3::R_1H, ch3::R_1J,
                       ch3::R_1L, ch3::R_2A, ch3::R_2B, ch3::R_2C, ch3::R_2D };
        for (size_t i = 0; i < sizeof(rest) / sizeof(rest[0]); ++i) { Q.mod.qaTeleportRoom(rest[i], -1.0, -1.0); Q.step(2); }
        Q.mod.qaOpenAllLocks();
        Q.step(4);
        Q.check(Q.mod.hasMapItem() && Q.mod.hasCompassItem(), "late setup: Map + Compass collected (real chests)");
        Q.check(Q.mod.getShards() == 4, "late setup: 4/4 shards");
        Q.check(Q.mod.hasBigKey() && Q.mod.hasPrismCannon() && Q.mod.getSmallKeys() == 2, "late setup: 2 keys + Big Key + Prism Cannon");
        Q.check(Q.mod.qaMapTargetRoom() == ch3::R_2F && Q.mod.qaMapTargetKind() == ch3map::TK_BOSS, "late: only 2F boss remains as target");
        Q.check((Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) != 0 && (Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2)) != 0,
                "late: pair1 & pair2 open (all side doors open)");
        Q.check(Q.mod.isRoomVisited(ch3::R_1A) && Q.mod.isRoomVisited(ch3::R_1B), "late: 1A/1B visited flags set");
        Q.check(Q.mod.qaMapMarkMask(ch3::R_1A) == 0 && Q.mod.qaMapMarkMask(ch3::R_1B) == 0, "late: 1A/1B carry no marks");
        // 2A: compass HUD + wayfinder at the door toward 2F (boss beyond)
        Q.mod.qaTeleportRoom(ch3::R_2A, -1.0, -1.0); Q.step(75);
        Q.shot("map_compass_hud_2A", "Compass HUD + wayfinder at the 2A door — [TAB] MAP / compass chips, target 2F, gold chevrons + 2F pill on the W door");
        Q.check(Q.mod.qaMapGuideSide() == ch3::SIDE_W, "2A: wayfinder on the W door (route to 2F via 2B..)");
        Q.check(Q.mod.qaMapTargetRoom() == ch3::R_2F, "late target = 2F (boss)");
        Q.check(Q.mod.qaMapTargetKind() == ch3map::TK_BOSS, "late target kind = TK_BOSS");
        Q.check(Q.mod.qaMapGuideMode() == 1, "2A: door wayfinder mode");
        Q.check(Q.mod.qaMapGuideLabel() == "2F", "2A: wayfinder label 2F");
        Q.check((Q.mod.qaMapPathMask() & (1u << ch3::R_2A)) != 0 && (Q.mod.qaMapPathMask() & (1u << ch3::R_2F)) != 0, "2A: path includes 2A and 2F");
        // 2E: late map overlay, target 2F
        Q.mod.qaTeleportRoom(ch3::R_2E, -1.0, -1.0); Q.step(45);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step();
        Q.clearKeys(); Q.step(20);
        Q.shot("map_overlay_map_compass_late", "Map overlay — Map + Compass late / pre-boss (current 2E): all 20 rooms visited, all locks open, 2 keys/Big Key/Cannon/4-of-4 shards; target 2F (THE LOOKING-GLASS), route 2E→2F, only MK_BOSS remains");
        Q.check(Q.mod.isMapOpen(), "TAB opens the map overlay (late)");
        Q.check((Q.mod.qaMapMarkMask(ch3::R_2F) & ch3map::MK_BOSS) != 0, "late: 2F marked MK_BOSS");
        Q.check(Q.mod.qaMapMarkMask(ch3::R_1G) == 0 && Q.mod.qaMapMarkMask(ch3::R_1K) == 0 &&
                Q.mod.qaMapMarkMask(ch3::R_1C) == 0 && Q.mod.qaMapMarkMask(ch3::R_1N) == 0 &&
                Q.mod.qaMapMarkMask(ch3::R_1D) == 0 && Q.mod.qaMapMarkMask(ch3::R_1M) == 0 &&
                Q.mod.qaMapMarkMask(ch3::R_1O) == 0 && Q.mod.qaMapMarkMask(ch3::R_1P) == 0,
                "late: no treasure marks remain (only 2F)");
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step(); Q.clearKeys(); Q.step(2);
        Q.check(!Q.mod.isMapOpen(), "TAB closes the late map overlay");
        // 2F: map overlay is disabled in the boss phase (TAB ignored; no map chips)
        Q.mod.qaTeleportRoom(ch3::R_2E, -1.0, -1.0); Q.step(10);
        Q.mod.qaSkipToBoss(); Q.step(10);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step(); Q.clearKeys(); Q.step(4);
        Q.shot("map_2F_no_overlay", "2F boss phase — TAB/M map overlay disabled; boss arena + boss HUD only (map/compass chips hidden)");
        Q.check(!Q.mod.isMapOpen(), "TAB cannot open the map in 2F boss phase");
        Q.check(Q.mod.getPhase() == Ch3GlassPalace::BOSS, "2F: in boss phase");
    }
    {
        // Frozen frame under the overlay: open map in 2B with enemies, hold D+SPACE 20f
        Q.fresh();
        Q.mod.qaSetMapFlags(true, true);
        Q.mod.qaTeleportRoom(ch3::R_2B, 712.0, 300.0);
        Q.step(60);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step(); Q.clearKeys(); Q.step(4);
        double px0 = Q.mod.getPx(), py0 = Q.mod.getPy();
        double ex0 = 0.0, ey0 = 0.0; int et0 = 0, eh0 = 0;
        Q.mod.qaEnemyInfo(0, ex0, ey0, et0, eh0);
        Q.clearKeys(); Q.keys[SDL_SCANCODE_D] = 1; Q.keys[SDL_SCANCODE_SPACE] = 1;
        Q.step(20);
        Q.clearKeys();
        Q.shot("map_overlay_frozen", "Map overlay open in 2B — gameplay frozen: player cannot move/fire, enemies and bullets hold still under the overlay");
        Q.check(Q.mod.isMapOpen(), "overlay still open after 20 frozen frames");
        Q.check(std::fabs(Q.mod.getPx() - px0) < 0.001 && std::fabs(Q.mod.getPy() - py0) < 0.001, "map open: player frozen");
        Q.check(Q.mod.getActivePlayerBullets() == 0, "map open: SPACE does not fire");
        double ex1 = 0.0, ey1 = 0.0; int et1 = 0, eh1 = 0;
        Q.mod.qaEnemyInfo(0, ex1, ey1, et1, eh1);
        Q.check(std::fabs(ex1 - ex0) < 0.001 && std::fabs(ey1 - ey0) < 0.001, "map open: enemies frozen");
        Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step(); Q.clearKeys(); Q.step(2);
        Q.check(!Q.mod.isMapOpen(), "TAB closes the frozen map overlay");
    }
    {
        // Compass wayfinder at a door (1A N door) with Compass only (Map not owned yet) -> target 1G
        Q.fresh();
        Q.mod.qaGiveCompass();
        Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 118.0);
        Q.step(135);
        Q.shot("map_compass_door_1A", "Compass wayfinder at a door (1A N door, Compass only — no Map yet) — target 1G, gold chevrons + 1G pill on the door toward the chart room; compass chip only");
        Q.check(Q.mod.qaMapTargetRoom() == ch3::R_1G, "1A: target = 1G (Map unowned)");
        Q.check(Q.mod.qaMapGuideMode() == 1 && Q.mod.qaMapGuideLabel() == "1G", "1A: door wayfinder label 1G");
        Q.check(Q.mod.qaMapGuideSide() == ch3::SIDE_N, "1A: wayfinder on the N door");
        Q.check(!Q.mod.hasMapItem() && Q.mod.hasCompassItem(), "1A: Compass only, no Map");
        Q.check(Q.mod.getRoomId() == ch3::R_1A && Q.mod.getPy() <= 140.0, "1A door shot: player staged north of the mirror, near the N door");
        Q.check(!(Q.mod.getPx() > 262.0 && Q.mod.getPx() < 538.0 && Q.mod.getPy() > 146.0 && Q.mod.getPy() < 330.0), "1A door shot: player is NOT standing inside the mirror solid");
        Q.check((Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_1)) == 0, "1A: pair1 sealed (mirror not done)");
        Q.check(Q.mod.qaMapMarkMask(ch3::R_1A) == 0 && Q.mod.qaMapMarkMask(ch3::R_1B) == 0, "1A: 1A/1B carry no marks");
        Q.check((Q.mod.qaMapPathMask() & (1u << ch3::R_1A)) != 0 && (Q.mod.qaMapPathMask() & (1u << ch3::R_1B)) != 0 &&
                (Q.mod.qaMapPathMask() & (1u << ch3::R_1C)) != 0 && (Q.mod.qaMapPathMask() & (1u << ch3::R_1G)) != 0,
                "1A: route to 1G runs through 1B & 1C (pair1/pair2 static path)");
        Q.checkPrompt("", "1A door shot: no prompt at (400,118) (outside door-trigger & mirror range)");
    }


    printf("\n  affordance checks: %d passed, %d failed\n", Q.checksPass, Q.checksFail);
}

// ===========================================================================
// PERFORMANCE BENCHMARK — deterministic software-renderer timing per heavy scene
// Run: SDL_VIDEODRIVER=dummy /tmp/ch3_qa [outdir] --bench [--tag=before|after]
// Writes <parent-of-outdir>/perf_<tag>.txt (default outdir .../v1.3.2_ch3/_bmp
// -> art/readme/v1.3.2_ch3/perf_<tag>.txt). 22 scenarios (1A/1B redesign + 15
// unchanged + map/compass); steady states via qaStageMirror / qaSetCrystalProgress.
// ===========================================================================
struct BenchRow { const char* name; double avgDraw, p95Draw, maxDraw, avgUpd, avgFrame; };

// Steady re-stage for scenarios whose depicted state is transient (called before every
// timed frame): 1A mirror eyes (EYES 24 -> stays open), 1B crystals charging (8/4 hits, 7/3 arrived).
static void benchRestage(QA& Q, int which) {
    if (which == 1) Q.mod.qaStageMirror(ch3::MIRROR_EYES, 24);
    else if (which == 3) Q.mod.qaSetCrystalProgress(8, 4, 7, 3);
}

// Steady-state staging for the perf bench (all scenarios are stable during the 160 measured
// frames; transient 1A/1B states are re-staged each frame via benchRestage above).
static void stageBench(QA& Q, int which) {
    switch (which) {
        case 0: // 1A idle hall (giant mirror glow + colored reflection; player at view spot (400,430))
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 430.0); Q.step(110); break;
        case 1: // 1A mirror eyes (black reflection + red eyes; re-staged every frame)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 430.0); Q.step(110);
            Q.mod.qaStageMirror(ch3::MIRROR_EYES, 24); break;
        case 2: // 1A mirror done (cracked glass + full green conduit + lit N door)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 430.0); Q.step(110);
            Q.mod.qaStageMirror(ch3::MIRROR_DONE); Q.step(8); break;
        case 3: // 1B crystals charging (left 8/20 7 arrived, right 4/20 3 arrived; re-staged every frame)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1B, 140.0, 520.0); Q.step(60);
            Q.mod.qaSetCrystalProgress(8, 4, 7, 3); Q.step(2); break;
        case 4: // 1B one Crystal-20 full (left FULL 20/20, 50%, pipe A full)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1B, 140.0, 520.0); Q.step(60);
            Q.mod.qaSetCrystalProgress(20, 0, 20, 0); Q.step(10); break;
        case 5: // 1B heart full + slow Bezier spin + lit span (both 20/20, conduit done, door lit)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1B, 520.0, 420.0); Q.step(60);
            Q.mod.qaSetCrystalProgress(20, 20, 20, 20); Q.step(100); break;
        case 6: // 1B core split (R2: 8 pyramids, passable, spinning fast)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1B, 400.0, 396.0); Q.step(60);
            Q.mod.qaSetCrystalProgress(20, 20, 20, 20); Q.step(100); break;
        case 7: // 1D skull ambush (4 skulls + 2 Eyegores + fx)
            Q.fresh(); Q.mod.qaGiveBigKey();
            Q.mod.qaTeleportRoom(ch3::R_1D, 400.0, 370.0); Q.step(40); break;
        case 8: // 1O lit (4 braziers + key + flames)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1O, -1.0, -1.0); Q.step(20);
            Q.mod.qaKillAllEnemies(Q.audio, Q.pm, Q.ft); Q.step(4);
            Q.walkPath((QA::Pt[]){ QA::Pt(300, 450), QA::Pt(230, 350), QA::Pt(230, 290) }, 3);
            Q.aimFire(230.0, 200.0, 16);
            Q.walkPath((QA::Pt[]){ QA::Pt(300, 300), QA::Pt(450, 290), QA::Pt(570, 290) }, 3);
            Q.aimFire(570.0, 200.0, 16);
            Q.walkPath((QA::Pt[]){ QA::Pt(450, 480), QA::Pt(300, 510), QA::Pt(230, 510) }, 3);
            Q.aimFire(230.0, 420.0, 16);
            Q.walkPath((QA::Pt[]){ QA::Pt(300, 510), QA::Pt(450, 510), QA::Pt(570, 510) }, 3);
            Q.aimFire(570.0, 420.0, 16);
            Q.step(10); break;
        case 9: // 1P shard + bubbles
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1P, -1.0, -1.0); Q.step(100); break;
        case 10: // 2B plates + Eyegores
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_2B, -1.0, -1.0); Q.step(100); break;
        case 11: // 2C orbs + neutral plates
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_2C, -1.0, -1.0); Q.step(100); break;
        case 12: // 2E swarm (6 Popos + 2 red Eyegores + 4 knights + 6 pots)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_2E, 400.0, 430.0); Q.step(70); break;
        case 13: // 1J ambush (4 Stalfos + sealed doors)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1J, -1.0, -1.0); Q.step(55); break;
        case 14: // 2F boss phase III (boss + 3 clones + bullets/laser)
            Q.reset(); Q.mod.qaSkipToBoss(); Q.mod.qaSetInvincible(1000000000);
            Q.step(6); Q.mod.qaSetBossHp(24); Q.mod.qaSetBossPhase(2); Q.step(110); break;
        case 15: // 2F cutscene frame 500 (white line + hand + post-FX)
            Q.reset(); Q.mod.qaSkipToBoss(); Q.mod.qaSetInvincible(1000000000);
            Q.mod.qaSetBossHp(24); Q.step(4);
            Q.clearKeys(); Q.keys[SDL_SCANCODE_LSHIFT] = 1;
            for (int i = 0; i < 400 && Q.mod.getLockShots() == 0; ++i) Q.step();
            Q.clearKeys();
            for (int i = 0; i < 500 && Q.mod.getPhase() != Ch3GlassPalace::ENDING; ++i) Q.step();
            for (int i = 0; i < 800 && Q.mod.getCutsceneFrame() < 500; ++i) Q.step();
            break;
        case 16: // 1N guard (9 spawns incl. 4 Bubbles + 10 props)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1N, 620.0, 420.0); Q.step(70); break;
        case 17: // 1E monoliths (6 crystals + enemies + statues)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1E, -1.0, -1.0); Q.step(70); break;
        case 18: // map overlay open (2B with map + compass; overlay + HUD + frozen world)
            Q.fresh(); Q.mod.qaSetMapFlags(true, true);
            Q.mod.qaTeleportRoom(ch3::R_2B, 712.0, 300.0); Q.step(60);
            Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step(); Q.clearKeys(); Q.step(2); break;
        case 19: // compass HUD + wayfinder in-room (2A with map + compass)
            Q.fresh(); Q.mod.qaSetMapFlags(true, true);
            Q.mod.qaTeleportRoom(ch3::R_2A, -1.0, -1.0); Q.step(70); break;
        case 20: // 1G chart room (star charts + map chest)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1G, -1.0, -1.0); Q.step(70); break;
        case 21: // 1K compass room (compass rose + compass chest)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1K, -1.0, -1.0); Q.step(70); break;
    }
}

static void tour_bench(QA& Q, const char* tag) {
    printf("\n== perf benchmark (software 800x600, SDL_RENDERER_SOFTWARE, headless) ==\n");
    Uint64 freq = SDL_GetPerformanceFrequency();
    static const char* kNames[22] = {
        "1A_idle", "1A_mirror_eyes", "1A_mirror_done",
        "1B_crystals", "1B_one_full", "1B_heart_full", "1B_split",
        "1D_skulls", "1O_lit", "1P_shard", "2B_plates", "2C_orbs",
        "2E_swarm", "1J_ambush", "2F_boss_p3", "2F_cutscene_500",
        "1N_guard", "1E_monoliths", "map_overlay_2B", "compass_hud_2A",
        "1G_chart", "1K_compass"
    };
    const int kCount = 22;
    const int warm = 40, iters = 160;
    std::vector<BenchRow> rows;
    for (int sc = 0; sc < kCount; ++sc) {
        stageBench(Q, sc);
        const bool restage = (sc == 1 || sc == 3);
        for (int i = 0; i < warm; ++i) { if (restage) benchRestage(Q, sc); Q.step(); Q.drawFull(); }
        std::vector<double> d, u;
        d.reserve(iters); u.reserve(iters);
        for (int i = 0; i < iters; ++i) {
            if (restage) benchRestage(Q, sc);
            Uint64 t0 = SDL_GetPerformanceCounter();
            Q.step();
            Uint64 t1 = SDL_GetPerformanceCounter();
            Q.drawFull();
            Uint64 t2 = SDL_GetPerformanceCounter();
            u.push_back(1000.0 * (double)(t1 - t0) / (double)freq);
            d.push_back(1000.0 * (double)(t2 - t1) / (double)freq);
        }
        double sd = 0.0, su = 0.0;
        for (int i = 0; i < iters; ++i) { sd += d[i]; su += u[i]; }
        sd /= iters; su /= iters;
        std::vector<double> ds = d;
        std::sort(ds.begin(), ds.end());
        double p95 = ds[(int)(iters * 0.95)];
        double mx = ds.back();
        rows.push_back(BenchRow{kNames[sc], sd, p95, mx, su, sd + su});
        printf("  %-16s draw avg=%6.2f p95=%6.2f max=%6.2f ms | upd avg=%5.3f | frame avg=%6.2f ms\n",
               kNames[sc], sd, p95, mx, su, sd + su);
        fflush(stdout);
    }
    // output next to the QA dir (strip trailing /_bmp)
    std::string pdir = Q.outDir;
    if (pdir.size() >= 4 && pdir.compare(pdir.size() - 4, 4, "_bmp") == 0) {
        size_t pos = pdir.find_last_of('/');
        pdir = (pos == std::string::npos) ? std::string(".") : pdir.substr(0, pos);
    }
    std::string path = pdir + "/perf_" + tag + ".txt";
    FILE* f = fopen(path.c_str(), "w");
    if (f) {
        fprintf(f, "Ch3 art perf benchmark — 800x600, SDL_RENDERER_SOFTWARE (headless), warmup=%d iters=%d\n", warm, iters);
        fprintf(f, "tag=%s  (avg/p95/max draw ms; avg update ms; avg frame = update+draw)\n", tag);
        fprintf(f, "%-16s %9s %9s %9s %9s %9s\n", "scenario", "avg_draw", "p95_draw", "max_draw", "avg_upd", "avg_frame");
        for (size_t i = 0; i < rows.size(); ++i) {
            const BenchRow& r = rows[i];
            fprintf(f, "%-16s %.2f %.2f %.2f %.3f %.2f\n", r.name, r.avgDraw, r.p95Draw, r.maxDraw, r.avgUpd, r.avgFrame);
        }
        fclose(f);
        printf("  perf report written: %s\n", path.c_str());
    } else {
        printf("  [WARN] could not write %s\n", path.c_str());
    }
}

// ===========================================================================
int main(int argc, char** argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("=== Ch3 QA screenshot tour ===\n");
    std::string outDirStr = "art/readme/v1.3.2_ch3/_bmp";
    std::string tag = "current";
    bool doTour = false, doAff = false, doBench = false, explicitMode = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--tour") { doTour = true; explicitMode = true; }
        else if (a == "--affordance") { doAff = true; explicitMode = true; }
        else if (a == "--bench") { doBench = true; explicitMode = true; }
        else if (a == "--all") { doTour = true; doAff = true; doBench = true; explicitMode = true; }
        else if (a.compare(0, 6, "--tag=") == 0) tag = a.substr(6);
        else if (!a.empty() && a[0] != '-') outDirStr = a;
    }
    const char* outDir = outDirStr.c_str();
    if (!explicitMode) { doTour = true; doAff = true; }

    if (!getenv("SDL_VIDEODRIVER")) SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { printf("SDL_Init failed: %s\n", SDL_GetError()); return 2; }

    QA Q;
    if (!Q.init()) { SDL_Quit(); return 2; }
    Q.outDir = outDir;
    mkdir(Q.outDir.c_str(), 0755);

    if (doTour || doAff) {
        if (doTour) {
            tour_rooms(Q);
            tour_boss(Q);
            tour_lock(Q);
            tour_ui(Q);
        }
        if (doAff) tour_affordance(Q);
        char mpath[600];
        snprintf(mpath, sizeof(mpath), "%s/shot_manifest.txt", Q.outDir.c_str());
        FILE* f = fopen(mpath, "w");
        if (f) {
            for (size_t i = 0; i < Q.shots.size(); ++i)
                fprintf(f, "%s\t%s\n", Q.shots[i].name.c_str(), Q.shots[i].desc.c_str());
            fclose(f);
        }
        int nTour = 0, nAff = 0;
        for (size_t i = 0; i < Q.shots.size(); ++i) {
            if (Q.shots[i].name.compare(0, 4, "aff_") == 0) nAff++; else nTour++;
        }
        printf("\n=== Ch3 QA: %d shots written to %s (tour=%d affordance=%d) ===\n",
               (int)Q.shots.size(), Q.outDir.c_str(), nTour, nAff);
        printf("Next: python3 art/readme/v1.3.2_ch3/make_contact_sheets.py --final\n");
        if (doAff) printf("Affordance checks: %d passed, %d failed\n", Q.checksPass, Q.checksFail);
    }
    if (doBench) tour_bench(Q, tag.c_str());

    bool ok = (Q.checksFail == 0);
    SDL_DestroyRenderer(Q.ren);
    SDL_DestroyWindow(Q.win);
    SDL_Quit();
    return ok ? 0 : 1;
}
