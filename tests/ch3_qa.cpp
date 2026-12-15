// ============================================================================
// tests/ch3_qa.cpp — Chapter 3《THE GLASS PALACE / 镜宫》screenshot tour harness
//
// Renders real in-engine frames (module draw + floating texts + dialogue, same
// composition as Game::drawCh3GameplayFrame) at 800x600 with the SDL software
// renderer, writes BMPs, and prints a shot manifest. Convert BMP -> PNG and
// build contact sheets with:
//   python3 art/readme/v1.3.1_ch3/make_contact_sheets.py
//
// Coverage:
//   · 21 rooms at representative gameplay/puzzle states (incl. 1D before/after
//     switches, 1D skull ambush, 1D Prism Cannon pickup, 1N guard/fight/clear/
//     drop/Big Key, 1O dark/half/lit/key, 2B/2C neutral plates & solved,
//     2D crimson Eyegore + IMMUNE)
//   · 2F Mirror Bryssa: intro, phase I/II/III, lock-on, laser warn/active,
//     stagger, defeat
//   · cutscene beats 0..6: dissolve, mirror clear, white line, hand, reach,
//     shatter, whiteout, fade
//   · Prism Cannon lock-on reticle at 0/30/60/90/119 frames, beam fire,
//     impact, chain lock, chain beam
//   · UI: prompts (big/small key, chests, braziers, echo tile, sealed doors,
//     ledge, traps), HUD, shard/key pickups, resonance 4/4
//
// Build (from repo root):
//   clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
//     -D_THREAD_SAFE tests/ch3_qa.cpp -o /tmp/ch3_qa \
//     -L/opt/homebrew/lib -lSDL2
// Run:
//   SDL_VIDEODRIVER=dummy /tmp/ch3_qa [outdir]
//   default outdir = art/readme/v1.3.1_ch3/_bmp   (BMPs; script converts)
//
// Staging uses the QA hooks (qaTeleportRoom/qaGive*/qaSet*/qaKillAllEnemies/
// qaMarkRoomCleared) and fast-forwards dialogue with ENTER edges for capture.
// No game logic is bypassed for the states being depicted: switches are shot
// and stepped, chests opened with E, plates walked onto, the boss shot with
// Shift+120f locks, and the cutscene is driven by the real defeat sequence.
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
// ROOMS
// ===========================================================================
static void tour_rooms(QA& Q) {
    printf("\n== rooms ==\n");
    // ---- 1A: intro, gameplay, switch ----
    {
        Q.reset();
        Q.step(2);                       // intro queues + starts dialogue
        Q.revealDlg();
        Q.shot("room_1A_intro", "1A THE THRESHOLD — intro wreck scene + first wake-up dialogue");
    }
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.mod.qaSetInvincible(1000000000);
        Q.step(132);
        Q.shot("room_1A_play", "1A gameplay — 3 pots, wreck, N door locked (lock 1)");
        Q.walkPath((QA::Pt[]){ QA::Pt(470, 508), QA::Pt(470, 395), QA::Pt(400, 392) }, 3);
        Q.aimFire(400.0, 330.0, 18);
        Q.step(3);
        Q.walkTo(400.0, 330.0);
        Q.step(6);
        Q.shot("room_1A_switch", "1A — center pot broken, hidden switch pressed, N door open");
    }
    // ---- 1B ----
    {
        Q.reset();
        Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1B, -1, -1, 100);
        Q.shot("room_1B_bridge", "1B THE GLASS BRIDGE — 3 Popos on the span, dark bridge slab");
    }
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
    // 1A ledge
    {
        Q.reset(); Q.mod.qaSkipIntro();
        Q.stage(ch3::R_1A, 200.0, 140.0, 132);
        Q.shot("ui_prompt_1A_ledge", "Prompt: A LEDGE OVER THE ABYSS - NO WAY ACROSS (1A side gap)");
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
        Q.shot("ui_hud_full", "HUD — 4/6 hearts, 4/4 shards, 2 small keys, Big Key, Prism Cannon (QA-staged inventory)");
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

    // ---------------- 1A: pots / hidden switch / doors / ledge ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 508.0);
        Q.step(132);
        Q.shot("aff_1A_pots_idle", "1A pots idle — player at south entrance; 3 pots, center switch urn carries the gold base-rune tell");
        Q.checkPrompt("", "1A idle prompt (controls strip)");
        Q.walkPath((QA::Pt[]){ QA::Pt(470, 508), QA::Pt(470, 390), QA::Pt(400, 372) }, 3);
        Q.step(8);
        Q.shot("aff_1A_pots_near", "1A pots near — player beside center pot (urn prompt, switch still hidden)");
        Q.checkPrompt("SHOOT THE URN - A SWITCH LIES BELOW", "1A urn prompt (hidden switch)");
        Q.check((Q.mod.getRoomPots(ch3::R_1A) & (1u << 1)) == 0, "1A center pot still intact before shooting");
        Q.aimFire(400.0, 330.0, 18);
        Q.step(4);
        Q.shot("aff_1A_switch_revealed", "1A hidden switch revealed — center pot broken, switch unpressed, player near");
        Q.checkPrompt("STEP ON THE SWITCH", "1A revealed switch prompt");
        Q.check((Q.mod.getOpenLocks() & B1) == 0, "1A lock1 still closed before stepping the switch");
        Q.walkTo(400.0, 330.0);
        Q.step(8);
        Q.shot("aff_1A_switch_pressed", "1A hidden switch pressed — plate down + N door open");
        Q.checkPrompt("", "1A pressed prompt cleared");
        Q.check((Q.mod.getOpenLocks() & B1) != 0, "1A switch press opens lock1");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1A, 400.0, 99.0);
        Q.step(132);
        Q.shot("aff_1A_door_N_locked", "1A N door locked — prompt A SWITCH LIES BENEATH THE MIDDLE URN");
        Q.checkPrompt("A SWITCH LIES BENEATH THE MIDDLE URN", "1A N locked door prompt");
    }
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1A, 200.0, 140.0);
        Q.step(132);
        Q.shot("aff_1A_ledge_near", "1A ledge gap near — abyss prompt (non-interactable obstacle)");
        Q.checkPrompt("A LEDGE OVER THE ABYSS - NO WAY ACROSS", "1A ledge prompt");
    }

    // ---------------- 1B: bridge slab ----------------
    {
        Q.fresh();
        Q.mod.qaTeleportRoom(ch3::R_1B, 400.0, 470.0);
        Q.step(100);
        Q.shot("aff_1B_bridge_idle", "1B bridge slab idle — darker slab on the glass span, Popos approaching");
        Q.checkPrompt("", "1B idle prompt (controls strip)");
        Q.walkTo(400.0, 352.0);
        Q.step(8);
        Q.shot("aff_1B_bridge_near", "1B bridge slab near — player 32px from slab (proximity cue, not stepped)");
        Q.checkPrompt("STEP ON THE DARK BRIDGE SLAB", "1B bridge slab near prompt");
        Q.check((Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2)) == 0, "1B bridge slab not pressed while standing near");
        Q.walkTo(400.0, 320.0);
        Q.step(8);
        Q.shot("aff_1B_bridge_pressed", "1B bridge slab pressed — slab answers, N door open");
        Q.checkPrompt("", "1B pressed prompt cleared");
        Q.check((Q.mod.getOpenLocks() & (1u << ch3::LB_PAIR_2)) != 0, "1B bridge slab opens lock2");
        Q.walkTo(400.0, 440.0);
        Q.step(6);
        Q.shot("aff_1B_posts_near", "1B bridge posts near — lower bridge posts at (348/452,394) rendered beside the span");
        Q.checkPrompt("", "1B posts-near prompt (controls strip)");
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
        Q.shot("map_overlay_map_only", "Map overlay — Map only (early): visited 1A/1B/1C/1G, no Compass; unknown rooms dim, 1G current YOU, lock states, no marks/path; COMPASS WILL MARK WHAT REMAINS");
        Q.check(Q.mod.isMapOpen(), "TAB opens the map overlay (map only)");
        Q.check(Q.mod.hasMapItem() && !Q.mod.hasCompassItem(), "overlay shot: Map only, no Compass");
        Q.check(Q.mod.qaMapTargetRoom() == ch3::R_1K, "map-only state: next target is 1K (compass chest)");
        Q.check(Q.mod.qaMapMarkMask(ch3::R_1G) == 0, "opened 1G chest no longer marked");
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
    }


    printf("\n  affordance checks: %d passed, %d failed\n", Q.checksPass, Q.checksFail);
}

// ===========================================================================
// PERFORMANCE BENCHMARK — deterministic software-renderer timing per heavy scene
// Run: SDL_VIDEODRIVER=dummy /tmp/ch3_qa [outdir] --bench [--tag=before|after]
// Writes <parent-of-outdir>/perf_<tag>.txt (default outdir .../v1.3.1_ch3/_bmp
// -> art/readme/v1.3.1_ch3/perf_<tag>.txt).
// ===========================================================================
struct BenchRow { const char* name; double avgDraw, p95Draw, maxDraw, avgUpd, avgFrame; };

static void stageBench(QA& Q, int which) {
    switch (which) {
        case 0: // 1A intro (title card + dialogue world animating)
            Q.reset(); Q.step(36); break;
        case 1: // 1D skull ambush (4 skulls + 2 Eyegores + fx)
            Q.fresh(); Q.mod.qaGiveBigKey();
            Q.mod.qaTeleportRoom(ch3::R_1D, 400.0, 370.0); Q.step(40); break;
        case 2: // 1O lit (4 braziers + key + flames)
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
        case 3: // 1P shard + bubbles
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1P, -1.0, -1.0); Q.step(100); break;
        case 4: // 2B plates + Eyegores
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_2B, -1.0, -1.0); Q.step(100); break;
        case 5: // 2C orbs + neutral plates
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_2C, -1.0, -1.0); Q.step(100); break;
        case 6: // 2E swarm (6 Popos + 2 red Eyegores + 4 knights + 6 pots)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_2E, 400.0, 430.0); Q.step(70); break;
        case 7: // 1J ambush (4 Stalfos + sealed doors)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1J, -1.0, -1.0); Q.step(55); break;
        case 8: // 2F boss phase III (boss + 3 clones + bullets/laser)
            Q.reset(); Q.mod.qaSkipToBoss(); Q.mod.qaSetInvincible(1000000000);
            Q.step(6); Q.mod.qaSetBossHp(24); Q.mod.qaSetBossPhase(2); Q.step(110); break;
        case 10: // 1N guard (9 spawns incl. 4 Bubbles + 10 props)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1N, 620.0, 420.0); Q.step(70); break;
        case 11: // 1E monoliths (6 crystals + enemies + statues)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1E, -1.0, -1.0); Q.step(70); break;
        case 12: // map overlay open (2B with map + compass; overlay + HUD + frozen world)
            Q.fresh(); Q.mod.qaSetMapFlags(true, true);
            Q.mod.qaTeleportRoom(ch3::R_2B, 712.0, 300.0); Q.step(60);
            Q.clearKeys(); Q.keys[SDL_SCANCODE_TAB] = 1; Q.step(); Q.clearKeys(); Q.step(2); break;
        case 13: // compass HUD + wayfinder in-room (2A with map + compass)
            Q.fresh(); Q.mod.qaSetMapFlags(true, true);
            Q.mod.qaTeleportRoom(ch3::R_2A, -1.0, -1.0); Q.step(70); break;
        case 14: // 1G chart room (star charts + map chest; new art)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1G, -1.0, -1.0); Q.step(70); break;
        case 15: // 1K compass room (compass rose + compass chest; new art)
            Q.fresh(); Q.mod.qaTeleportRoom(ch3::R_1K, -1.0, -1.0); Q.step(70); break;
        case 9: // 2F cutscene frame 500 (white line + hand + post-FX)
            Q.reset(); Q.mod.qaSkipToBoss(); Q.mod.qaSetInvincible(1000000000);
            Q.mod.qaSetBossHp(24); Q.step(4);
            Q.clearKeys(); Q.keys[SDL_SCANCODE_LSHIFT] = 1;
            for (int i = 0; i < 400 && Q.mod.getLockShots() == 0; ++i) Q.step();
            Q.clearKeys();
            for (int i = 0; i < 500 && Q.mod.getPhase() != Ch3GlassPalace::ENDING; ++i) Q.step();
            for (int i = 0; i < 800 && Q.mod.getCutsceneFrame() < 500; ++i) Q.step();
            break;
    }
}

static void tour_bench(QA& Q, const char* tag) {
    printf("\n== perf benchmark (software 800x600, SDL_RENDERER_SOFTWARE, headless) ==\n");
    Uint64 freq = SDL_GetPerformanceFrequency();
    static const char* kNames[16] = {
        "1A_intro", "1D_skulls", "1O_lit", "1P_shard", "2B_plates",
        "2C_orbs", "2E_swarm", "1J_ambush", "2F_boss_p3", "2F_cutscene_500",
        "1N_guard", "1E_monoliths", "map_overlay_2B", "compass_hud_2A",
        "1G_chart", "1K_compass"
    };
    const int warm = 40, iters = 160;
    std::vector<BenchRow> rows;
    for (int sc = 0; sc < 16; ++sc) {
        stageBench(Q, sc);
        for (int i = 0; i < warm; ++i) { Q.step(); Q.drawFull(); }
        std::vector<double> d, u;
        d.reserve(iters); u.reserve(iters);
        for (int i = 0; i < iters; ++i) {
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
    std::string outDirStr = "art/readme/v1.3.1_ch3/_bmp";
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
        printf("Next: python3 art/readme/v1.3.1_ch3/make_contact_sheets.py\n");
        if (doAff) printf("Affordance checks: %d passed, %d failed\n", Q.checksPass, Q.checksFail);
    }
    if (doBench) tour_bench(Q, tag.c_str());

    bool ok = (Q.checksFail == 0);
    SDL_DestroyRenderer(Q.ren);
    SDL_DestroyWindow(Q.win);
    SDL_Quit();
    return ok ? 0 : 1;
}
