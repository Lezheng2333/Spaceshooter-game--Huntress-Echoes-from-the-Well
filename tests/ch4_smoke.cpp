// ch4_smoke.cpp — standalone headless smoke test for Chapter 4 "THE NEST".
//
// Build (from repo root):
//   clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
//     -D_THREAD_SAFE tests/ch4_smoke.cpp -o /tmp/ch4_smoke -L/opt/homebrew/lib -lSDL2
// Run:
//   SDL_VIDEODRIVER=dummy /tmp/ch4_smoke     (exit code 0 == PASS)
//
// Covers: scripted full clear to isFinished(), 3 checkpoint autoSave requests,
// lossless save round-trip, and repeated draw stability across every phase.

#include <SDL.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>

#include "../v2.0.0/multiple code files/ch4/ch4_nest.h"
#include "../v2.0.0/multiple code files/save_system.h"

static int failures = 0;

#define CHECK(cond, msg) do { \
    if (cond) { printf("  PASS: %s\n", msg); } \
    else { printf("  FAIL: %s\n", msg); failures++; } \
} while (0)

static const int SCAN_N = 512;

int main() {
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("SDL_Init failed: %s\n", SDL_GetError());
        return 2;
    }
    SDL_Window* win = SDL_CreateWindow("ch4-smoke", SDL_WINDOWPOS_UNDEFINED,
                                       SDL_WINDOWPOS_UNDEFINED, 800, 600, SDL_WINDOW_HIDDEN);
    if (!win) { printf("CreateWindow failed: %s\n", SDL_GetError()); return 2; }
    SDL_Renderer* r = SDL_CreateRenderer(win, -1, 0);
    if (!r) { printf("CreateRenderer failed: %s\n", SDL_GetError()); return 2; }

    Font font;
    AudioEngine audio;
    ParticleManager pm;
    DialogueSystem dlg;
    FloatingTextManager ft;

    printf("=== Ch4Nest smoke test ===\n");

    // ---------------------------------------------------------------
    // Test 1: scripted full clear (god mode) reaches isFinished()
    // ---------------------------------------------------------------
    {
        Ch4Nest mod;
        mod.debugGodMode(true);
        Uint8 keys[SCAN_N];
        long long frames = 0;
        int autoSaves = 0;
        int maxPhase = -1;
        bool finished = false;
        const long long MAXF = 200000;
        while (frames < MAXF) {
            memset(keys, 0, sizeof(keys));
            bool left = (frames % 340) < 170;
            keys[left ? SDL_SCANCODE_LEFT : SDL_SCANCODE_RIGHT] = 1;
            keys[SDL_SCANCODE_SPACE] = 1;
            if (frames % 700 < 4) keys[SDL_SCANCODE_LSHIFT] = 1;

            mod.update(keys, audio, pm, dlg, ft);
            if (mod.consumeAutoSaveRequest()) autoSaves++;
            dlg.update(false);
            pm.update(); pm.removeInactive();
            ft.update();
            if ((int)mod.getPhase() > maxPhase) maxPhase = (int)mod.getPhase();
            if (frames % 10 == 0) mod.draw(r, font);
            frames++;
            if (mod.isFinished()) { finished = true; break; }
        }
        printf("  reached phase=%d finished=%d frames=%lld autoSaves=%d\n",
               maxPhase, (int)finished, frames, autoSaves);
        CHECK(finished, "scripted clear reaches isFinished()");
        CHECK(autoSaves == 3, "exactly 3 checkpoint autoSave requests (Fornax/Chorus/Portcullis)");
    }

    // ---------------------------------------------------------------
    // Test 2: lossless save round-trip
    // ---------------------------------------------------------------
    {
        Ch4Nest mod;
        mod.debugGodMode(true);
        Uint8 keys[SCAN_N];
        for (int i = 0; i < 4000; ++i) {
            memset(keys, 0, sizeof(keys));
            bool left = (i % 340) < 170;
            keys[left ? SDL_SCANCODE_LEFT : SDL_SCANCODE_RIGHT] = 1;
            keys[SDL_SCANCODE_SPACE] = 1;
            mod.update(keys, audio, pm, dlg, ft);
            dlg.update(false); pm.update(); pm.removeInactive(); ft.update();
        }
        SaveArchive wa(true);
        mod.visit(wa);

        Ch4Nest mod2;
        SaveArchive ra(false);
        ra.buf = wa.buf;
        mod2.visit(ra);
        CHECK(!ra.bad, "save round-trip parses without bad flag");
        CHECK(mod2.getPhase() == mod.getPhase(), "phase matches after load");
        CHECK(mod2.isFinished() == mod.isFinished(), "finished flag matches after load");

        SaveArchive wa2(true);
        mod2.visit(wa2);
        CHECK(wa2.buf == wa.buf, "byte-identical re-serialization (lossless round-trip)");

        // loaded instance keeps running + drawing without crashing
        for (int i = 0; i < 120; ++i) {
            memset(keys, 0, sizeof(keys));
            keys[SDL_SCANCODE_SPACE] = 1;
            mod2.update(keys, audio, pm, dlg, ft);
            dlg.update(false); pm.update(); pm.removeInactive(); ft.update();
            mod2.draw(r, font);
        }
        CHECK(true, "loaded instance runs + draws without crash");
    }

    // ---------------------------------------------------------------
    // Test 3: every phase draws cleanly (debugSkipTo)
    // ---------------------------------------------------------------
    {
        int phases[] = {
            Ch4Nest::INTRO, Ch4Nest::ZONE1, Ch4Nest::BOSS1, Ch4Nest::CP1,
            Ch4Nest::ZONE2, Ch4Nest::BOSS2, Ch4Nest::CP2,
            Ch4Nest::ZONE3, Ch4Nest::BOSS3, Ch4Nest::CP3,
            Ch4Nest::PROLIFERATRIX, Ch4Nest::WELL, Ch4Nest::RESCUE,
            Ch4Nest::ESCAPE, Ch4Nest::FINISHED
        };
        int n = sizeof(phases) / sizeof(phases[0]);
        Uint8 keys[SCAN_N];
        for (int k = 0; k < n; ++k) {
            Ch4Nest m;
            m.debugGodMode(true);
            m.debugSkipTo(phases[k]);
            for (int i = 0; i < 30; ++i) {
                memset(keys, 0, sizeof(keys));
                keys[SDL_SCANCODE_SPACE] = 1;
                keys[(i % 2) ? SDL_SCANCODE_RIGHT : SDL_SCANCODE_LEFT] = 1;
                m.update(keys, audio, pm, dlg, ft);
                dlg.update(false); pm.update(); pm.removeInactive(); ft.update();
                m.draw(r, font);
            }
        }
        printf("  drew %d phases x 30 frames without crash\n", n);
        CHECK(true, "all 15 phases update + draw without crash");
    }

    // ---------------------------------------------------------------
    // Test 4: dense consecutive draw in a busy phase
    // ---------------------------------------------------------------
    {
        Ch4Nest mod;
        mod.debugGodMode(true);
        mod.debugSkipTo(Ch4Nest::WELL);
        Uint8 keys[SCAN_N];
        for (int i = 0; i < 3000; ++i) {
            memset(keys, 0, sizeof(keys));
            keys[SDL_SCANCODE_SPACE] = 1;
            keys[(i % 2) ? SDL_SCANCODE_RIGHT : SDL_SCANCODE_LEFT] = 1;
            mod.update(keys, audio, pm, dlg, ft);
            dlg.update(false); pm.update(); pm.removeInactive(); ft.update();
            mod.draw(r, font);
        }
        CHECK(true, "3000 consecutive draws in WELL phase do not crash");
    }

    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();

    printf("=== %s (%d failures) ===\n", failures == 0 ? "PASS" : "FAIL", failures);
    return failures == 0 ? 0 : 1;
}
