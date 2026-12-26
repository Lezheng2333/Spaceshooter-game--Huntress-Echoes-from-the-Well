// accessibility_test.cpp — REDUCE SHAKE / REDUCE FLASH 无头验收（独立测试，不依赖 Game）
//
// Build (from repo root):
//   clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
//     -D_THREAD_SAFE tests/accessibility_test.cpp -o /tmp/accessibility_test \
//     -L/opt/homebrew/lib -lSDL2
// Run:
//   SDL_VIDEODRIVER=dummy /tmp/accessibility_test      (exit 0 == PASS)
//
// 覆盖：
//   A) GameSettings：默认 OFF、旧 v1 缺键默认 0、越界 clamp、save/load 往返（settings.dat 仍为 v2 文本）
//   B) Ch3：qaFxView 有效 view（默认 vs reduce 的 4 种组合）、真实 1A PUNCH（whiteFlash 26→6、shake→0）、
//      真实 1B 觉醒（70→17）、真实 2F DYING f=96（cutscene flashWhite 90→22、shake 8→0）与
//      ENDING f=900（255→63、shake 5→0）；默认 OFF 与原始值一致；渲染均亮差异 + PPM 截图；
//      切换无障碍不改变 Ch3 存档字节
//   C) Ch4：effFlashAlpha 精确值（40→14 / 20→7 / 220→77 / 240→84 / 0→0）、真 WELL 环破/井壳闪、
//      井壳碎裂 60f 整屏白渲染亮度（默认 vs reduce）、震屏位移（默认非 0 → reduce 恒 0）、
//      切换无障碍不改变 Ch4 存档字节
//   D) Ch2 结尾过场（不依赖 Game）：renderShakeX/Y / renderFlashAlpha、真实 t=T_HOLE(1160) 与
//      t=T_IMPLODE(3540) 的有效值、T_IMPLODE 渲染亮度（默认 vs reduce）、PPM 截图、渲染不改存档字节
//
// 说明：REDUCE SHAKE 不改变任何逻辑/RNG 消耗（Ch4 仍消耗同样的 rand() 序列，只把位移清 0）；
//       REDUCE FLASH 保留约 35% alpha（仍可读），不删除节拍。冻结美术 ch3_cinema.h 内建的两处
//       白闪/震动（2F DYING 末段 p>0.82 内建白闪、ENDING beat5 cutCameraAt 内部 ~8px spike）
//       无法从 view 缩放，属已知残余（见 task-11 说明）。

#include <SDL.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>

#include "../v2.0.0/multiple code files/save_system.h"
#include "../v2.0.0/multiple code files/ch3/ch3_glass_palace.h"
#include "../v2.0.0/multiple code files/ch4/ch4_nest.h"
#include "../v2.0.0/multiple code files/ch2/ch2_boss.h"
#include "../v2.0.0/multiple code files/ch2/ch2_ending.h"

static int g_pass = 0, g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { g_pass++; printf("  PASS: %s\n", msg); } \
    else { g_fail++; printf("  FAIL: %s\n", msg); } \
} while (0)

static const int W = 800, H = 600;

// ---------------------------------------------------------------------------
// render helpers
// ---------------------------------------------------------------------------
static double meanLum(SDL_Renderer* r, SDL_Texture* target, std::vector<uint32_t>* outPx = nullptr) {
    std::vector<uint32_t> px;
    if (outPx) px = *outPx;
    else px.assign((size_t)W * H, 0);
    SDL_SetRenderTarget(r, target);
    SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_ARGB8888, px.data(), W * 4);
    SDL_SetRenderTarget(r, nullptr);
    double sum = 0.0;
    for (size_t i = 0; i < px.size(); ++i) {
        uint32_t v = px[i];
        sum += (double)(((v >> 16) & 0xFF) + ((v >> 8) & 0xFF) + (v & 0xFF)) / 3.0;
    }
    return sum / (double)px.size();
}

static double renderCh3(SDL_Renderer* r, SDL_Texture* target, Ch3GlassPalace& m, const Font& font,
                        const char* ppmPath = nullptr) {
    SDL_SetRenderTarget(r, target);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    m.draw(r, font);
    std::vector<uint32_t> px((size_t)W * H, 0);
    SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_ARGB8888, px.data(), W * 4);
    SDL_SetRenderTarget(r, nullptr);
    if (ppmPath) SaveSystem::writeBytes(ppmPath, std::vector<unsigned char>(px.begin(), px.end()), false);
    return meanLum(r, target, &px);
}

static double renderCh4(SDL_Renderer* r, SDL_Texture* target, Ch4Nest& m, const Font& font,
                        const char* ppmPath = nullptr) {
    SDL_SetRenderTarget(r, target);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    m.draw(r, font);
    std::vector<uint32_t> px((size_t)W * H, 0);
    SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_ARGB8888, px.data(), W * 4);
    SDL_SetRenderTarget(r, nullptr);
    if (ppmPath) SaveSystem::writeBytes(ppmPath, std::vector<unsigned char>(px.begin(), px.end()), false);
    return meanLum(r, target, &px);
}

// 把 PPM RGB 写成原始文件（这里仅保存像素数组；PNG 由外部 Pillow 转换，路径扩展名 .raw 亦可）
static void savePPM(const std::string& path, const std::vector<uint32_t>& px) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    std::vector<unsigned char> rgb((size_t)W * H * 3);
    for (int i = 0; i < W * H; ++i) {
        uint32_t v = px[i];
        rgb[i * 3 + 0] = (unsigned char)((v >> 16) & 0xFF);
        rgb[i * 3 + 1] = (unsigned char)((v >> 8) & 0xFF);
        rgb[i * 3 + 2] = (unsigned char)(v & 0xFF);
    }
    fwrite(rgb.data(), 1, rgb.size(), f);
    fclose(f);
}

static void grabAndSavePPM(SDL_Renderer* r, SDL_Texture* target, const std::string& path) {
    std::vector<uint32_t> px((size_t)W * H, 0);
    SDL_SetRenderTarget(r, target);
    SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_ARGB8888, px.data(), W * 4);
    SDL_SetRenderTarget(r, nullptr);
    savePPM(path, px);
}

static std::vector<uint32_t> captureTarget(SDL_Renderer* r, SDL_Texture* target) {
    std::vector<uint32_t> px((size_t)W * H, 0);
    SDL_SetRenderTarget(r, target);
    SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_ARGB8888, px.data(), W * 4);
    SDL_SetRenderTarget(r, nullptr);
    return px;
}

static double lumOf(const std::vector<uint32_t>& px) {
    double sum = 0.0;
    for (size_t i = 0; i < px.size(); ++i) {
        uint32_t v = px[i];
        sum += (double)(((v >> 16) & 0xFF) + ((v >> 8) & 0xFF) + (v & 0xFF)) / 3.0;
    }
    return px.empty() ? 0.0 : sum / (double)px.size();
}

// mean absolute per-pixel RGB difference（0..255）
static double sadOf(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b, int* movedPx = nullptr) {
    double sum = 0.0;
    int moved = 0;
    for (size_t i = 0; i < a.size() && i < b.size(); ++i) {
        int dr = (int)((a[i] >> 16) & 0xFF) - (int)((b[i] >> 16) & 0xFF);
        int dg = (int)((a[i] >> 8) & 0xFF) - (int)((b[i] >> 8) & 0xFF);
        int db = (int)(a[i] & 0xFF) - (int)(b[i] & 0xFF);
        sum += (std::abs(dr) + std::abs(dg) + std::abs(db)) / 3.0;
        if (std::abs(dr) > 20 || std::abs(dg) > 20 || std::abs(db) > 20) moved++;
    }
    if (movedPx) *movedPx = moved;
    return a.empty() ? 0.0 : sum / (double)a.size();
}

// ---------------------------------------------------------------------------
// save helpers (byte-invariance)
// ---------------------------------------------------------------------------
static std::vector<unsigned char> saveCh3(Ch3GlassPalace& m) {
    SaveArchive w(true);
    m.visit(w);
    return w.buf;
}
static std::vector<unsigned char> saveCh4(Ch4Nest& m) {
    SaveArchive w(true);
    m.visit(w);
    return w.buf;
}
static std::vector<unsigned char> saveCh2(Ch2EndingCutscene& c) {
    SaveArchive w(true);
    c.visit(w);
    return w.buf;
}

// ---------------------------------------------------------------------------
// A) GameSettings
// ---------------------------------------------------------------------------
static void test_settings() {
    printf("\n== A) GameSettings: defaults / v1 missing keys / clamp / roundtrip ==\n");
    const std::string sp = SaveSystem::settingsPath();
    SaveSystem::ensureDir(SaveSystem::baseDir());
    remove(sp.c_str());

    GameSettings def;
    CHECK(def.reduceShake == 0 && def.reduceFlash == 0, "default GameSettings: reduceShake=0 reduceFlash=0");
    CHECK(!def.load(), "missing settings.dat: load() returns false, defaults kept");
    CHECK(def.reduceShake == 0 && def.reduceFlash == 0, "missing settings.dat: reduce flags stay 0");

    // old v1 file (no reduce_* keys)
    std::string v1 = "version 1\naim_assist 1\nvoice_lang 2\nbgm 6\nsfx 5\neq_low -1\neq_mid 2\neq_high 3\n";
    SaveSystem::writeBytes(sp, std::vector<unsigned char>(v1.begin(), v1.end()), false);
    GameSettings g;
    CHECK(g.load(), "v1 settings.dat loads");
    CHECK(g.loadedVersion == 1, "v1 settings.dat: loadedVersion=1");
    CHECK(g.aimAssist == 1 && g.voiceLang == 2 && g.bgm == 6 && g.sfx == 5, "v1 settings.dat: existing keys parsed");
    CHECK(g.reduceShake == 0 && g.reduceFlash == 0, "v1 settings.dat: missing reduce_* keys default to 0");

    // out-of-range clamp
    std::string bad = "version 2\nreduce_shake 9\nreduce_flash -3\n";
    SaveSystem::writeBytes(sp, std::vector<unsigned char>(bad.begin(), bad.end()), false);
    CHECK(g.load(), "clamp file loads");
    CHECK(g.reduceShake == 1 && g.reduceFlash == 0, "out-of-range clamp: reduce_shake 9 -> 1, reduce_flash -3 -> 0");
    std::string bad2 = "version 2\nreduce_shake -5\nreduce_flash 7\n";
    SaveSystem::writeBytes(sp, std::vector<unsigned char>(bad2.begin(), bad2.end()), false);
    g.load();
    CHECK(g.reduceShake == 0 && g.reduceFlash == 1, "out-of-range clamp: reduce_shake -5 -> 0, reduce_flash 7 -> 1");

    // roundtrip 1/1
    g.aimAssist = 1; g.voiceLang = 1; g.bgm = 8; g.sfx = 9;
    g.eqLow = -2; g.eqMid = 1; g.eqHigh = 4;
    g.reduceShake = 1; g.reduceFlash = 1;
    CHECK(g.save(), "save() with reduce 1/1 succeeds");
    GameSettings h;
    CHECK(h.load(), "reload after save succeeds");
    CHECK(h.reduceShake == 1 && h.reduceFlash == 1, "roundtrip: reduceShake=1 reduceFlash=1");
    CHECK(h.loadedVersion == GameSettings::SETTINGS_VERSION, "roundtrip: version 2 (SETTINGS_VERSION)");
    CHECK(h.aimAssist == 1 && h.voiceLang == 1 && h.bgm == 8 && h.sfx == 9 &&
          h.eqLow == -2 && h.eqMid == 1 && h.eqHigh == 4, "roundtrip: existing settings fields intact");
    {
        std::vector<unsigned char> raw;
        SaveSystem::readBytes(sp, raw);
        std::string txt(raw.begin(), raw.end());
        CHECK(txt.find("reduce_shake 1") != std::string::npos &&
              txt.find("reduce_flash 1") != std::string::npos,
              "settings.dat text contains reduce_shake 1 / reduce_flash 1");
    }
    // clamp on save
    GameSettings k;
    k.reduceShake = 9; k.reduceFlash = -4;
    CHECK(k.save(), "save() clamps out-of-range values");
    GameSettings k2;
    k2.load();
    CHECK(k2.reduceShake == 1 && k2.reduceFlash == 0, "saved out-of-range values clamp to 1/0 on reload");
    remove(sp.c_str());
}

// ---------------------------------------------------------------------------
// B) Ch3
// ---------------------------------------------------------------------------
static void ch3Step(Ch3GlassPalace& m, Uint8* keys, AudioEngine& audio, ParticleManager& pm,
                    DialogueSystem& dlg, FloatingTextManager& ft, int n = 1) {
    for (int i = 0; i < n; ++i) {
        m.update(keys, audio, pm, dlg, ft);
        dlg.update(false);
        ft.update();
        pm.update();
    }
}

static void test_ch3(SDL_Renderer* r, SDL_Texture* target, const Font& font, AudioEngine& audio,
                     ParticleManager& pm, DialogueSystem& dlg, FloatingTextManager& ft) {
    printf("\n== B) Ch3: effective view scaling + real 1A PUNCH / 1B awaken / 2F cutscene + save invariance ==\n");
    const std::string shotDir = "/tmp/sfss_acc_shots";
    SaveSystem::ensureDir(shotDir);

    // ---- probe matrix (deterministic) ----
    {
        Ch3GlassPalace m;
        m.qaSetFxProbe(40, 3, -2, 120, 80);
        int sx, sy, wf, cf, cs;
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(sx == 3 && sy == -2 && wf == 40 && cf == 120 && cs == 80,
              "Ch3 default OFF: qaFxView == raw probe (3,-2 / wf 40 / cut 120,80)");
        m.setFxAccessibility(true, false);
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(sx == 0 && sy == 0 && wf == 40 && cf == 120 && cs == 0,
              "Ch3 reduceShake only: v.shakeX/Y=0 & cutscene.shake=0; flashes unchanged (40/120)");
        m.setFxAccessibility(false, true);
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(sx == 3 && sy == -2 && wf == 10 && cf == 30 && cs == 80,
              "Ch3 reduceFlash only: whiteFlash 40->10 & cut flashWhite 120->30 (25%); shake intact");
        m.setFxAccessibility(true, true);
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(sx == 0 && sy == 0 && wf == 10 && cf == 30 && cs == 0,
              "Ch3 reduceShake+Flash: shake 0, whiteFlash 10, cut flashWhite 30, cut shake 0");
        // save bytes invariant across toggling
        std::vector<unsigned char> b0 = saveCh3(m);
        m.setFxAccessibility(false, false);
        std::vector<unsigned char> b1 = saveCh3(m);
        CHECK(b0 == b1, "Ch3 accessibility flags are not serialized (visit bytes identical)");
    }

    // ---- real 1A PUNCH ----
    {
        Ch3GlassPalace m;
        m.qaSkipIntro();
        m.qaTeleportRoom(ch3::R_1A, 400.0, 380.0);
        std::vector<Uint8> keys(SDL_NUM_SCANCODES, 0);
        ch3Step(m, keys.data(), audio, pm, dlg, ft, 2);
        keys[SDL_SCANCODE_LSHIFT] = 1;
        ch3Step(m, keys.data(), audio, pm, dlg, ft, 1);
        keys[SDL_SCANCODE_LSHIFT] = 0;
        bool reached = false;
        for (int i = 0; i < 900; ++i) {
            if (m.getMirrorState() == ch3::MIRROR_PUNCH && m.getMirrorTimer() == 12) { reached = true; break; }
            ch3Step(m, keys.data(), audio, pm, dlg, ft, 1);
        }
        CHECK(reached, "1A: reached MIRROR_PUNCH at timer 12 (real Shift cinematic)");
        int sx, sy, wf, cf, cs;
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(wf == 26, "1A PUNCH: default whiteFlash == 26 (set by MIRROR_EV_PUNCH)");
        double lumOff = renderCh3(r, target, m, font);
        grabAndSavePPM(r, target, shotDir + "/ch3_1A_punch_off.ppm");
        m.setFxAccessibility(true, true);
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(wf == 6 && sx == 0 && sy == 0, "1A PUNCH reduce: whiteFlash 26->6 (26/4), shakeX/Y -> 0");
        double lumOn = renderCh3(r, target, m, font);
        grabAndSavePPM(r, target, shotDir + "/ch3_1A_punch_on.ppm");
        printf("  1A PUNCH render mean lum: off=%.1f on=%.1f (delta=%.1f)\n", lumOff, lumOn, lumOff - lumOn);
        CHECK(lumOff - lumOn > 8.0, "1A PUNCH: reduce lowers rendered mean luminance (>8)");
        CHECK(lumOn > 30.0, "1A PUNCH: reduce frame stays readable (mean lum > 30)");
        m.setFxAccessibility(false, false);
    }

    // ---- real 1B heart awaken ----
    {
        Ch3GlassPalace m;
        m.qaSkipIntro();
        m.qaTeleportRoom(ch3::R_1B, 400.0, 490.0);
        m.qaSetCrystalProgress(20, 20, 20, 20);
        std::vector<Uint8> keys(SDL_NUM_SCANCODES, 0);
        bool full = false;
        for (int i = 0; i < 30; ++i) {
            ch3Step(m, keys.data(), audio, pm, dlg, ft, 1);
            if (m.isCrystal8Full()) { full = true; break; }
        }
        CHECK(full, "1B: crystals 20+20 trigger heart full (real update)");
        int sx, sy, wf, cf, cs;
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(wf == 70, "1B heart-full: default whiteFlash == 70 (set by CRYSTAL_EV_HEART_FULL)");
        double lumOff = renderCh3(r, target, m, font);
        grabAndSavePPM(r, target, shotDir + "/ch3_1B_awaken_off.ppm");
        m.setFxAccessibility(true, true);
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(wf == 17 && sx == 0 && sy == 0, "1B heart-full reduce: whiteFlash 70->17 (70/4), shake -> 0");
        double lumOn = renderCh3(r, target, m, font);
        grabAndSavePPM(r, target, shotDir + "/ch3_1B_awaken_on.ppm");
        printf("  1B awaken render mean lum: off=%.1f on=%.1f (delta=%.1f)\n", lumOff, lumOn, lumOff - lumOn);
        CHECK(lumOff - lumOn > 30.0, "1B awaken: reduce lowers rendered mean luminance (>30)");
        CHECK(lumOn > 30.0, "1B awaken: reduce frame stays readable (mean lum > 30)");
        m.setFxAccessibility(false, false);
    }

    // ---- real 2F: DYING f=96 & ENDING f=900 ----
    {
        Ch3GlassPalace m;
        m.qaSkipToBoss();
        m.qaSetInvincible(1000000000);
        m.qaSetBossHp(24);
        std::vector<Uint8> keys(SDL_NUM_SCANCODES, 0);
        ch3Step(m, keys.data(), audio, pm, dlg, ft, 4);
        int shots0 = m.getLockShots();
        keys[SDL_SCANCODE_LSHIFT] = 1;
        for (int i = 0; i < 500 && m.getLockShots() == shots0; ++i) ch3Step(m, keys.data(), audio, pm, dlg, ft, 1);
        keys[SDL_SCANCODE_LSHIFT] = 0;
        bool dying96 = false;
        for (int i = 0; i < 300; ++i) {
            if (m.getPhase() == Ch3GlassPalace::DYING && m.getCutsceneFrame() == 96) { dying96 = true; break; }
            ch3Step(m, keys.data(), audio, pm, dlg, ft, 1);
        }
        CHECK(dying96, "2F: reached PH_DYING cutscene frame 96");
        int sx, sy, wf, cf, cs;
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(cf == 90 && cs == 8, "2F DYING f=96: default cutscene flashWhite=90 / shake=8");
        m.setFxAccessibility(false, true);
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(cf == 22 && cs == 8, "2F DYING f=96 reduceFlash: flashWhite 90->22 (90/4); shake untouched (8)");
        m.setFxAccessibility(true, false);
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(cf == 90 && cs == 0, "2F DYING f=96 reduceShake: cutscene shake 8->0; flash untouched (90)");
        m.setFxAccessibility(false, false);

        bool ending = false;
        for (int i = 0; i < 400 && m.getPhase() != Ch3GlassPalace::ENDING; ++i) ch3Step(m, keys.data(), audio, pm, dlg, ft, 1);
        ending = (m.getPhase() == Ch3GlassPalace::ENDING);
        // updateEnding 先按当前 cutscene.frame 写字段再 +1：getCutsceneFrame()==901 时字段对应 f=900。
        bool at900 = false;
        for (int i = 0; i < 1100; ++i) {
            if (m.getPhase() == Ch3GlassPalace::ENDING && m.getCutsceneFrame() >= 901) { at900 = true; break; }
            ch3Step(m, keys.data(), audio, pm, dlg, ft, 1);
        }
        CHECK(ending && at900, "2F: reached PH_ENDING cutscene frame 900 (fields for f=900, white field)");
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(cf == 255 && cs == 5, "2F ENDING f=900: default cutscene flashWhite=255 / shake=5");
        double lumOff = renderCh3(r, target, m, font);
        grabAndSavePPM(r, target, shotDir + "/ch3_2F_cut900_off.ppm");
        m.setFxAccessibility(true, true);
        m.qaFxView(sx, sy, wf, cf, cs);
        CHECK(cf == 63 && cs == 0, "2F ENDING f=900 reduce: flashWhite 255->63 (255/4), shake 5->0");
        double lumOn = renderCh3(r, target, m, font);
        grabAndSavePPM(r, target, shotDir + "/ch3_2F_cut900_on.ppm");
        printf("  2F cutscene f=900 render mean lum: off=%.1f on=%.1f (delta=%.1f)\n", lumOff, lumOn, lumOff - lumOn);
        CHECK(lumOff - lumOn > 60.0, "2F ENDING: reduce lowers rendered mean luminance (>60)");
        CHECK(lumOn > 20.0 && lumOn < 200.0, "2F ENDING: reduce frame stays readable (20 < mean lum < 200)");
        m.setFxAccessibility(false, false);
    }
}

// ---------------------------------------------------------------------------
// C) Ch4
// ---------------------------------------------------------------------------
static void ch4Step(Ch4Nest& m, Uint8* keys, AudioEngine& audio, ParticleManager& pm,
                    DialogueSystem& dlg, FloatingTextManager& ft, int n = 1) {
    for (int i = 0; i < n; ++i) {
        m.update(keys, audio, pm, dlg, ft);
        dlg.update(false);
        ft.update();
        pm.update();
    }
}

static void test_ch4(SDL_Renderer* r, SDL_Texture* target, const Font& font, AudioEngine& audio,
                     ParticleManager& pm, DialogueSystem& dlg, FloatingTextManager& ft) {
    printf("\n== C) Ch4: effFlashAlpha / WELL crack full-screen flash / shake + save invariance ==\n");
    const std::string shotDir = "/tmp/sfss_acc_shots";
    std::vector<Uint8> keys(SDL_NUM_SCANCODES, 0);

    // formula table
    {
        Ch4Nest m;
        CHECK(m.debugEffFlashAlpha(40) == 40 && m.debugEffFlashAlpha(20) == 20 &&
              m.debugEffFlashAlpha(220) == 220 && m.debugEffFlashAlpha(240) == 240 &&
              m.debugEffFlashAlpha(0) == 0, "Ch4 default OFF: effFlashAlpha identity (40/20/220/240/0)");
        m.setFxAccessibility(false, true);
        CHECK(m.debugEffFlashAlpha(40) == 14 && m.debugEffFlashAlpha(20) == 7 &&
              m.debugEffFlashAlpha(220) == 77 && m.debugEffFlashAlpha(240) == 84 &&
              m.debugEffFlashAlpha(0) == 0,
              "Ch4 reduceFlash: 40->14, 20->7, 220->77, 240->84, 0->0 (35%, preserves beat & readability)");
    }

    // dark WELL frame: top-level flashTimer formula (alpha = flashTimer*4)
    {
        Ch4Nest m;
        m.debugGodMode(true);
        m.debugSkipTo(Ch4Nest::WELL);
        memset(keys.data(), 0, keys.size());
        keys[SDL_SCANCODE_SPACE] = 1;
        ch4Step(m, keys.data(), audio, pm, dlg, ft, 30);
        m.debugSetFlashTimer(0);
        double base = renderCh4(r, target, m, font);
        m.debugSetFlashTimer(40);
        double off = renderCh4(r, target, m, font);
        m.setFxAccessibility(false, true);
        double on = renderCh4(r, target, m, font);
        m.setFxAccessibility(false, false);
        double ratio = (off > base + 1.0) ? (on - base) / (off - base) : 0.0;
        printf("  Ch4 flashTimer=40: base=%.1f off=%.1f on=%.1f ratio=%.2f\n", base, off, on, ratio);
        CHECK(off - base > 80.0, "Ch4 flashTimer=40 default drawn: mean lum +>80");
        CHECK(ratio > 0.28 && ratio < 0.42, "Ch4 flashTimer=40 reduceFlash: overlay contribution ~35%");
        CHECK(on - base > 20.0, "Ch4 flashTimer=40 reduceFlash: still visible (mean lum +>20)");
    }

    // real WELL 60f whole-screen white on shell shatter (well.flashTimer=220)
    {
        Ch4Nest m;
        m.debugGodMode(true);
        m.debugSkipTo(Ch4Nest::WELL);
        int crackAt = -1;
        for (int i = 0; i < 6000; ++i) {
            memset(keys.data(), 0, keys.size());
            keys[SDL_SCANCODE_SPACE] = 1;
            ch4Step(m, keys.data(), audio, pm, dlg, ft, 1);
            if (m.getPhase() != Ch4Nest::WELL) break;
            if (m.debugFlashTimer() == 40) { crackAt = i; break; }
        }
        CHECK(crackAt >= 0, "Ch4 real play: reached WELL shell shatter (flashTimer=40)");
        if (crackAt >= 0) {
            // advance 46f past the crack so the top-level 40f flash has decayed; the 60f well white is still on
            memset(keys.data(), 0, keys.size());
            ch4Step(m, keys.data(), audio, pm, dlg, ft, 46);
            double off = renderCh4(r, target, m, font);
            grabAndSavePPM(r, target, shotDir + "/ch4_well_crack_off.ppm");
            m.setFxAccessibility(false, true);
            double on = renderCh4(r, target, m, font);
            grabAndSavePPM(r, target, shotDir + "/ch4_well_crack_on.ppm");
            m.setFxAccessibility(false, false);
            double ratio = off > 1.0 ? on / off : 1.0;
            printf("  Ch4 well-crack render mean lum: off=%.1f on=%.1f ratio=%.2f\n", off, on, ratio);
            CHECK(off > 180.0, "Ch4 well crack default: 60f whole-screen white (mean lum > 180)");
            CHECK(ratio > 0.25 && ratio < 0.50, "Ch4 well crack reduceFlash: mean lum ~35% of default");
            CHECK(on > 40.0, "Ch4 well crack reduceFlash: still readable (mean lum > 40)");
        }
    }

    // shake: default non-zero, reduce always 0 (timer/RNG stream preserved)
    {
        Ch4Nest m;
        m.debugGodMode(true);
        m.debugSkipTo(Ch4Nest::ZONE1);
        bool sawShakeOff = false;
        srand(12345);
        m.debugSetShakeTimer(20);
        for (int i = 0; i < 10; ++i) {
            memset(keys.data(), 0, keys.size());
            ch4Step(m, keys.data(), audio, pm, dlg, ft, 1);
            if (m.debugShakeX() != 0 || m.debugShakeY() != 0) sawShakeOff = true;
        }
        CHECK(sawShakeOff, "Ch4 default OFF: shake displacement is non-zero while shakeTimer>0");
        m.setFxAccessibility(true, true);
        srand(12345);
        m.debugSetShakeTimer(20);
        bool allZero = true;
        for (int i = 0; i < 10; ++i) {
            memset(keys.data(), 0, keys.size());
            ch4Step(m, keys.data(), audio, pm, dlg, ft, 1);
            if (m.debugShakeX() != 0 || m.debugShakeY() != 0) allZero = false;
        }
        CHECK(allZero, "Ch4 reduceShake: shakeX/Y stay 0 for every frame (beat/RNG stream untouched)");
        m.setFxAccessibility(false, false);
    }

    // save bytes invariant across toggling
    {
        Ch4Nest m;
        m.debugGodMode(true);
        m.debugSkipTo(Ch4Nest::WELL);
        memset(keys.data(), 0, keys.size());
        keys[SDL_SCANCODE_SPACE] = 1;
        ch4Step(m, keys.data(), audio, pm, dlg, ft, 20);
        std::vector<unsigned char> b0 = saveCh4(m);
        m.setFxAccessibility(true, true);
        std::vector<unsigned char> b1 = saveCh4(m);
        CHECK(b0 == b1, "Ch4 accessibility flags are not serialized (visit bytes identical)");
    }
}

// ---------------------------------------------------------------------------
// D) Ch2 ending helpers + real T_HOLE / T_IMPLODE
// ---------------------------------------------------------------------------
static void test_ch2(SDL_Renderer* r, SDL_Texture* target, const Font& font, AudioEngine& audio,
                     ParticleManager& pm, FloatingTextManager& ft) {
    printf("\n== D) Ch2 ending: renderShakeX/Y + renderFlashAlpha + T_HOLE/T_IMPLODE render + save invariance ==\n");
    const std::string shotDir = "/tmp/sfss_acc_shots";

    // helper table
    {
        Ch2EndingCutscene c;
        c.begin(332.0, 294.0, 420.0, 336.0);
        c.shakeX = 5; c.shakeY = -3; c.flashAlpha = 255;
        CHECK(c.renderShakeX(false) == 5 && c.renderShakeY(false) == -3 && c.renderFlashAlpha(false) == 255,
              "Ch2 default OFF: renderShake/Flash pass raw values (5,-3 / 255)");
        CHECK(c.renderShakeX(true) == 0 && c.renderShakeY(true) == 0 && c.renderFlashAlpha(true) == 89,
              "Ch2 reduce: shake -> 0, flashAlpha 255 -> 89 (35%)");
        c.flashAlpha = 90;
        CHECK(c.renderFlashAlpha(false) == 90 && c.renderFlashAlpha(true) == 31,
              "Ch2 reduce: flashAlpha 90 -> 31 (35%)");
        c.flashAlpha = 1;
        CHECK(c.renderFlashAlpha(true) == 1, "Ch2 reduce: tiny flashAlpha 1 -> 1 (keeps a readable tick, not 0)");
        c.flashAlpha = 0;
        CHECK(c.renderFlashAlpha(true) == 0, "Ch2 reduce: flashAlpha 0 -> 0");
        c.flashAlpha = 300;
        CHECK(c.renderFlashAlpha(false) == 255, "Ch2 default: flashAlpha clamps to 255");
        CHECK(c.renderFlashAlpha(true) == 105, "Ch2 reduce: flashAlpha 300 -> 105 (raw*35%, capped at 255)");
    }

    // real frames at T_HOLE (1160) and T_IMPLODE (3540)
    Ch2LabScene lab;
    lab.reset();
    Ch2EndingCutscene cut;
    cut.begin(332.0, 294.0, 420.0, 336.0);
    while (cut.getTimer() < Ch2EndingCutscene::T_HOLE) cut.update(nullptr, audio, pm, ft);
    int hx = cut.shakeX, hy = cut.shakeY, hf = cut.flashAlpha;
    printf("  Ch2 T_HOLE raw: shake=(%d,%d) flashAlpha=%d\n", hx, hy, hf);
    CHECK((hx != 0 || hy != 0) && hf > 0, "Ch2 T_HOLE: raw shake non-zero and flashAlpha > 0");
    CHECK(cut.renderShakeX(true) == 0 && cut.renderShakeY(true) == 0,
          "Ch2 T_HOLE reduceShake: effective shake = (0,0)");
    CHECK(cut.renderFlashAlpha(true) == hf * 35 / 100,
          "Ch2 T_HOLE reduceFlash: effective flashAlpha = 35% of raw");
    {
        int sx0 = cut.shakeX, sy0 = cut.shakeY, fa0 = cut.flashAlpha;
        SDL_SetRenderTarget(r, target);
        cut.render(r, font, lab);
        std::vector<uint32_t> pxOff = captureTarget(r, target);
        savePPM(shotDir + "/ch2_t1160_off.ppm", pxOff);
        double off = lumOf(pxOff);
        // shake-only reduce（白闪保持原值）：只去掉位移 → 像素变化、均亮基本不变
        cut.shakeX = cut.renderShakeX(true); cut.shakeY = cut.renderShakeY(true);
        SDL_SetRenderTarget(r, target);
        cut.render(r, font, lab);
        std::vector<uint32_t> pxShake = captureTarget(r, target);
        int moved = 0;
        double sadShake = sadOf(pxOff, pxShake, &moved);
        double shakeMean = lumOf(pxShake);
        // full reduce（shake + flash 35%）
        cut.flashAlpha = cut.renderFlashAlpha(true);
        SDL_SetRenderTarget(r, target);
        cut.render(r, font, lab);
        std::vector<uint32_t> pxOn = captureTarget(r, target);
        savePPM(shotDir + "/ch2_t1160_on.ppm", pxOn);
        double on = lumOf(pxOn);
        cut.shakeX = sx0; cut.shakeY = sy0; cut.flashAlpha = fa0;
        printf("  Ch2 T_HOLE render: off=%.1f shakeOnly=%.1f on=%.1f | shake-only sad=%.2f moved=%d\n",
               off, shakeMean, on, sadShake, moved);
        CHECK(sadShake > 0.5 && moved > 500, "Ch2 T_HOLE reduceShake: rendered frame changes (displacement removed)");
        CHECK(std::fabs(shakeMean - off) < 3.0, "Ch2 T_HOLE reduceShake: mean luminance ~unchanged (only shake removed)");
        CHECK(on < off, "Ch2 T_HOLE: reduce frame is dimmer (shake 0 + flash 35%)");
        CHECK(on > 15.0, "Ch2 T_HOLE: reduce frame stays readable (mean lum > 15)");
    }
    // continue to T_IMPLODE
    while (cut.getTimer() < Ch2EndingCutscene::T_IMPLODE) cut.update(nullptr, audio, pm, ft);
    int ix = cut.shakeX, iy = cut.shakeY, ifa = cut.flashAlpha;
    printf("  Ch2 T_IMPLODE raw: shake=(%d,%d) flashAlpha=%d\n", ix, iy, ifa);
    CHECK(ix == 5 && iy == 1 && ifa == 244, "Ch2 T_IMPLODE raw: shake=(5,1), flashAlpha=244 (255-11 decay)");
    CHECK(cut.renderShakeX(true) == 0 && cut.renderShakeY(true) == 0 && cut.renderFlashAlpha(true) == 85,
          "Ch2 T_IMPLODE reduce: shake (0,0), flashAlpha 244 -> 85 (35%)");
    {
        int sx0 = cut.shakeX, sy0 = cut.shakeY, fa0 = cut.flashAlpha;
        std::vector<unsigned char> b0 = saveCh2(cut);
        SDL_SetRenderTarget(r, target);
        cut.render(r, font, lab);
        std::vector<uint32_t> pxOff = captureTarget(r, target);
        savePPM(shotDir + "/ch2_t3540_off.ppm", pxOff);
        double off = lumOf(pxOff);
        cut.shakeX = cut.renderShakeX(true); cut.shakeY = cut.renderShakeY(true);
        cut.flashAlpha = cut.renderFlashAlpha(true);
        SDL_SetRenderTarget(r, target);
        cut.render(r, font, lab);
        std::vector<uint32_t> pxOn = captureTarget(r, target);
        savePPM(shotDir + "/ch2_t3540_on.ppm", pxOn);
        double on = lumOf(pxOn);
        cut.shakeX = sx0; cut.shakeY = sy0; cut.flashAlpha = fa0;
        std::vector<unsigned char> b1 = saveCh2(cut);
        printf("  Ch2 T_IMPLODE render mean lum: off=%.1f on=%.1f (delta=%.1f)\n", off, on, off - on);
        CHECK(off - on > 40.0, "Ch2 T_IMPLODE: reduce lowers rendered mean luminance (>40)");
        CHECK(on > 20.0 && on < 200.0, "Ch2 T_IMPLODE: reduce frame stays readable (20 < mean lum < 200)");
        CHECK(b0 == b1, "Ch2 ending render with effective values does not change save bytes");
    }
}

// ---------------------------------------------------------------------------
// E) Ch2 AggregatrixBoss 击败演出整屏爆闪（drawDyingEffects）
// ---------------------------------------------------------------------------
static void test_ch2_boss(SDL_Renderer* r, SDL_Texture* target) {
    printf("\n== E) Ch2 AggregatrixBoss: dying full-screen flash (alpha x0.35) ==\n");
    const std::string shotDir = "/tmp/sfss_acc_shots";
    Ch2AggregatrixBoss b;
    b.startEntering();
    b.escorts.clear();
    b.bullets.clear();
    b.state = Ch2AggregatrixBoss::DYING;
    b.deathTimer = 150;   // flash = sin((150-128)/44*pi) = 1.0 -> default alpha 150
    auto renderBoss = [&](const char* path) -> double {
        SDL_SetRenderTarget(r, target);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderClear(r);
        b.draw(r);
        b.drawBullets(r);   // draws drawDyingEffects when state==DYING
        std::vector<uint32_t> px = captureTarget(r, target);
        if (path) savePPM(path, px);
        return lumOf(px);
    };
    CHECK(!b.isReduceFlash(), "Ch2 boss default OFF: fxReduceFlash=false");
    double off = renderBoss((shotDir + "/ch2_boss_dying_off.ppm").c_str());
    b.setFxAccessibility(false, true);
    CHECK(b.isReduceFlash(), "Ch2 boss setFxAccessibility(false,true): fxReduceFlash=true");
    double on = renderBoss((shotDir + "/ch2_boss_dying_on.ppm").c_str());
    b.setFxAccessibility(false, false);
    printf("  Ch2 boss DYING f=150 render mean lum: off=%.1f on=%.1f (ratio=%.2f)\n",
           off, on, off > 1.0 ? on / off : 1.0);
    CHECK(off > 100.0, "Ch2 boss dying flash default: full-screen blast visible (mean lum > 100)");
    CHECK(on < off && on / off > 0.30 && on / off < 0.75,
          "Ch2 boss dying flash reduceFlash: blast alpha x0.35 -> mean lum clearly lower");
    CHECK(on > 20.0, "Ch2 boss dying flash reduceFlash: frame stays readable (mean lum > 20)");
}

// ---------------------------------------------------------------------------
int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("HUNTRESS_SAVE_DIR", "/tmp/sfss_acc_test", 1);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { printf("SDL_Init failed: %s\n", SDL_GetError()); return 2; }
    SDL_Window* win = SDL_CreateWindow("acc-test", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                       W, H, SDL_WINDOW_HIDDEN);
    if (!win) { printf("CreateWindow failed\n"); return 2; }
    SDL_Renderer* r = SDL_CreateRenderer(win, -1, 0);
    if (!r) { printf("CreateRenderer failed\n"); return 2; }
    SDL_Texture* target = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, W, H);
    if (!target) { printf("CreateTexture failed\n"); return 2; }

    printf("=== Accessibility (REDUCE SHAKE / REDUCE FLASH) test ===\n");
    Font font;
    AudioEngine audio;
    ParticleManager pm;
    DialogueSystem dlg;
    FloatingTextManager ft;

    test_settings();
    test_ch3(r, target, font, audio, pm, dlg, ft);
    test_ch4(r, target, font, audio, pm, dlg, ft);
    test_ch2(r, target, font, audio, pm, ft);
    test_ch2_boss(r, target);

    SDL_DestroyTexture(target);
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
    printf("\n=== %s (%d passed, %d failed) ===\n", g_fail == 0 ? "PASS" : "FAIL", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
