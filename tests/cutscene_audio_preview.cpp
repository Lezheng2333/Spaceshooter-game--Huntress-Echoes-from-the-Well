// ============================================================================
//  tests/cutscene_audio_preview.cpp
//
//  Standalone offline renderer + analyser for the eight-scene loop-based
//  Ch2CutsceneAudio (v1.2.31.2, 4680-frame cutscene timeline = 78.0 s @ 60 FPS):
//
//    Part A — full 4680-frame timeline with the exact getMusicScene() table
//      from ch2/ch2_ending.h:
//        scene 0 VICTORY / 1 SILENCE / 2 ANOMALY / 3 BIRTH /
//        4 ESCAPE / 5 LOSS / 6 COLLAPSE / 7 RETRIEVAL
//      checks: finite, peak < 0.99, per-segment RMS (silence segments clearly
//      quieter than every music segment, yet still carrying the faint wind
//      bed), and click-free transitions including the 1 → 0 → 1 sequence
//      around T_RELIEF / T_SILENCE (max sample-to-sample delta).
//
//    Part B — every scene rendered on its own: 5 s warm-up + 32 s loop + 4 s
//      post-seam tail. Checks steady-state RMS/peak, stereo correlation
//      (width present, no anti-phase), and the 32 s loop seam:
//        · raw boundary jump is no larger than the local ±0.25 s maximum
//          (crackle pops in scenes 4–7 are random single-sample spikes, so the
//          raw jump is checked against the local peak, not just the average);
//        · the 64-sample-smoothed bed (crackle suppressed) is continuous across
//          the wrap: smoothed boundary jump <= 3x smoothed local average;
//        · seam-window RMS comparable to overall RMS (no dropout / swell at
//          the seam; a mild dip is normal — chord 7 releases while chord 0
//          slowly attacks) — also for SILENCE, whose wind bed must continue
//          smoothly.
//
//  Outputs: /tmp/cutscene_bgm/timeline_4680.wav (78.0 s) and one seamless loop
//           per scene: /tmp/cutscene_bgm/scene_<n>_<name>.wav (32.0 s each).
//
//  Build / run:
//    cd "…/Spaceshooter game--Huntress: Echoes from the Well"
//    clang++ -std=c++11 -O2 tests/cutscene_audio_preview.cpp -o /tmp/audio_preview
//    /tmp/audio_preview
//  Exit code 0 = PASS.
// ============================================================================

#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>

#include "../v2.0.0/multiple code files/ch2/ch2_cutscene_audio.h"

static const int kSR = Ch2CutsceneAudio::SR;
static const int kLoop = Ch2CutsceneAudio::LOOP_SAMPLES;   // 32 s = 1,411,200 samples
static const int kFps = 60;
static const int kFrameSamples = kSR / kFps;               // 735 samples per cutscene frame
static const int kScenes = Ch2CutsceneAudio::SCENE_COUNT;  // 8

// 与 ch2/ch2_ending.h 的 T_* 常量 / getMusicScene() 同步
// （独立测试不依赖 SDL，不能直接包含 ch2_ending.h；改时间轴时这里一起改）。
static const int T_RELIEF   = 150;    // 爆炸余波退去 → 假胜利
static const int T_SILENCE  = 450;    // 寂静开始（音乐退去）
static const int T_ANOMALY  = 690;    // 第一处异常
static const int T_HOLE     = 1160;   // 黑洞成形
static const int T_ESCAPE   = 1620;   // 两机掉头全推力外逃
static const int T_LOSS     = 2460;   // 慢镜头：教练机螺旋坠落
static const int T_SINK     = 2980;   // 教练机跨过事件视界
static const int T_COLLAPSE = 3300;   // 黑洞开始坍缩
static const int T_RETRIEVE = 3840;   // 长机折返回收通讯阵列
static const int T_FADE     = 4440;   // 淡出黑场
static const int T_DONE     = 4680;   // 交给 MISSION COMPLETE / 第三章

static int getMusicScene(int t) {
    if (t < T_RELIEF) return 1;
    if (t < T_SILENCE) return 0;
    if (t < T_ANOMALY) return 1;
    if (t < T_HOLE) return 2;
    if (t < T_ESCAPE) return 3;
    if (t < T_LOSS) return 4;
    if (t < T_SINK) return 5;
    if (t < T_SINK + 200) return 1;    // 跨视界后的黑暗：只剩心跳/银铃
    if (t < T_COLLAPSE) return 5;
    if (t < T_RETRIEVE) return 6;
    if (t < T_FADE) return 7;
    return 1;
}

static const char* sceneName(int sc) {
    static const char* N[kScenes] = {
        "victory", "silence", "anomaly", "birth", "escape", "loss", "collapse", "retrieval"
    };
    return (sc >= 0 && sc < kScenes) ? N[sc] : "?";
}

static void writeWav16Stereo(const char* path, const float* l, const float* r, int n) {
    FILE* fp = fopen(path, "wb");
    if (!fp) { printf("cannot write %s\n", path); return; }
    int dataBytes = n * 4;
    auto w32 = [&](uint32_t v) { fwrite(&v, 4, 1, fp); };
    auto w16 = [&](uint16_t v) { fwrite(&v, 2, 1, fp); };
    fwrite("RIFF", 1, 4, fp); w32(36 + dataBytes);
    fwrite("WAVEfmt ", 1, 8, fp);
    w32(16); w16(1); w16(2); w32(kSR); w32(kSR * 4); w16(4); w16(16);
    fwrite("data", 1, 4, fp); w32(dataBytes);
    for (int i = 0; i < n; ++i) {
        float a = std::max(-1.0f, std::min(1.0f, l[i]));
        float b = std::max(-1.0f, std::min(1.0f, r[i]));
        int16_t ia = (int16_t)(a * 32767.0f), ib = (int16_t)(b * 32767.0f);
        fwrite(&ia, 2, 1, fp); fwrite(&ib, 2, 1, fp);
    }
    fclose(fp);
}

// 时间轴分段（与 getMusicScene() 一致；用于分段统计/静默段检查）
struct Seg { int from, to, scene; const char* name; };
static const Seg kSegs[] = {
    {0,          T_RELIEF,        1, "aftermath"},
    {T_RELIEF,   T_SILENCE,       0, "victory"},
    {T_SILENCE,  T_ANOMALY,       1, "silence"},
    {T_ANOMALY,  T_HOLE,          2, "anomaly"},
    {T_HOLE,     T_ESCAPE,        3, "birth"},
    {T_ESCAPE,   T_LOSS,          4, "escape"},
    {T_LOSS,     T_SINK,          5, "loss"},
    {T_SINK,     T_SINK + 200,    1, "dark"},
    {T_SINK + 200, T_COLLAPSE,    5, "drift"},
    {T_COLLAPSE, T_RETRIEVE,      6, "collapse"},
    {T_RETRIEVE, T_FADE,          7, "retrieval"},
    {T_FADE,     T_DONE,          1, "fade"},
};
static const int kSegCount = (int)(sizeof(kSegs) / sizeof(kSegs[0]));

int main() {
    system("mkdir -p /tmp/cutscene_bgm");

    bool finite = true;
    float globalPeak = 0.0f;

    // =====================================================================
    //  Part A — 完整 4680 帧时间轴（78.0 s），场景表与过场 getMusicScene() 相同
    // =====================================================================
    const int timelineSamples = T_DONE * kFrameSamples;   // 3,439,800 = 78.0 s
    std::vector<float> tlL(timelineSamples), tlR(timelineSamples);
    double maxDelta = 0.0;
    {
        Ch2CutsceneAudio tl;
        tl.reset();
        std::vector<float> bl(kFrameSamples), br(kFrameSamples);
        int pos = 0;
        for (int f = 0; f < T_DONE; ++f) {
            tl.setScene(getMusicScene(f));
            tl.renderStereo(bl.data(), br.data(), kFrameSamples);
            for (int i = 0; i < kFrameSamples; ++i, ++pos) {
                float a = bl[i], b = br[i];
                if (!std::isfinite(a) || !std::isfinite(b)) finite = false;
                float pa = std::fabs(a), pb = std::fabs(b);
                if (pa > globalPeak) globalPeak = pa;
                if (pb > globalPeak) globalPeak = pb;
                tlL[pos] = a; tlR[pos] = b;
            }
        }
        // 采样级跳变上限：覆盖所有场景切换（含 150 帧 1→0 与 450 帧 0→1）
        for (int i = 1; i < timelineSamples; ++i) {
            double da = std::fabs((double)tlL[i] - (double)tlL[i - 1]);
            double db = std::fabs((double)tlR[i] - (double)tlR[i - 1]);
            if (da > maxDelta) maxDelta = da;
            if (db > maxDelta) maxDelta = db;
        }
    }
    // 分段表自洽检查：覆盖 0..T_DONE、边界与 getMusicScene() 一致
    bool segTableOk = true;
    {
        int cover = 0;
        for (int i = 0; i < kSegCount; ++i) {
            const Seg& sg = kSegs[i];
            if (sg.from != cover || sg.from >= sg.to) segTableOk = false;
            if (getMusicScene(sg.from) != sg.scene) segTableOk = false;
            if (getMusicScene(sg.to - 1) != sg.scene) segTableOk = false;
            cover = sg.to;
        }
        if (cover != T_DONE) segTableOk = false;
    }

    printf("--- Part A: 4680-frame timeline (%.1f s @ %d FPS) ---\n",
           (double)timelineSamples / kSR, kFps);
    double minMusicSegRms = 1e9, maxSilenceSegRms = 0.0, minSilenceSegRms = 1e9;
    for (int i = 0; i < kSegCount; ++i) {
        const Seg& sg = kSegs[i];
        int len = sg.to - sg.from;
        // 取段内稳态窗口：跳过开头 1.5 s 的交叉淡化（短段按比例缩短），尾部留 15 帧
        int skip = std::min(90, len / 3);
        int trim = std::min(15, len / 4);
        int a = (sg.from + skip) * kFrameSamples;
        int b = (sg.to - trim) * kFrameSamples;
        double e = 0.0;
        for (int s = a; s < b; ++s) e += (double)tlL[s] * tlL[s] + (double)tlR[s] * tlR[s];
        double rms = std::sqrt(e / (double)(2 * (b - a)));
        printf("  seg %2d %-9s frames %4d..%-4d scene %d  rms=%.5f\n",
               i, sg.name, sg.from, sg.to, sg.scene, rms);
        if (sg.scene == Ch2CutsceneAudio::SC_SILENCE) {
            if (rms > maxSilenceSegRms) maxSilenceSegRms = rms;
            if (rms < minSilenceSegRms) minSilenceSegRms = rms;
        } else {
            if (rms < minMusicSegRms) minMusicSegRms = rms;
        }
    }
    // 静默段：确实只剩极轻风声/尾音（明显低于任一音乐段），但不是全 0（风声床仍在）
    bool segLevelsOk = segTableOk &&
                       minMusicSegRms >= 0.005 &&
                       maxSilenceSegRms < 0.02 &&
                       maxSilenceSegRms < minMusicSegRms * 0.25 &&
                       minSilenceSegRms > 0.00002;
    printf("  timeline: segTable=%d musicSegMinRms=%.5f silenceSegRms=[%.5f..%.5f] maxDelta=%.5f\n",
           (int)segTableOk, minMusicSegRms, minSilenceSegRms, maxSilenceSegRms, maxDelta);
    bool transitionsOk = maxDelta < 0.12;   // 纯 BGM 无音效；有爆音/硬切会远超此值

    // =====================================================================
    //  Part B — 逐场景 32 s 循环：稳态电平、声场、循环接缝
    // =====================================================================
    printf("--- Part B: per-scene 32 s loop (5 s warm-up, seam at 32 s) ---\n");
    const int kWarm = 5 * kSR;
    const int kTail = 4 * kSR;
    const int kBuf = kLoop + kTail;
    const int kSeam = kLoop - kWarm;           // 接缝在测量缓冲中的位置（27 s 处）
    std::vector<float> bufL(kBuf), bufR(kBuf);
    double sceneRms[kScenes] = {0};
    float scenePeak[kScenes] = {0};
    double sceneCorr[kScenes] = {0};
    double seamJump[kScenes] = {0}, seamAvg[kScenes] = {0}, seamLocalMax[kScenes] = {0};
    double seamSmoothJump[kScenes] = {0}, seamSmoothAvg[kScenes] = {0}, seamRatio[kScenes] = {0};
    double globNum = 0.0, globDL = 0.0, globDR = 0.0;

    for (int sc = 0; sc < kScenes; ++sc) {
        Ch2CutsceneAudio bgm;
        bgm.reset();
        bgm.setScene(sc);
        // 5 s 预热（丢弃）：让 0.30 s 时间常数的场景淡入与 reset 起步完全稳定
        int left = kWarm;
        while (left > 0) {
            int n = std::min(1024, left);
            bgm.renderStereo(bufL.data(), bufR.data(), n);
            left -= n;
        }
        // 渲染 1 个完整循环 + 接缝后 4 s
        int p = 0, left2 = kBuf;
        while (left2 > 0) {
            int n = std::min(1024, left2);
            bgm.renderStereo(bufL.data() + p, bufR.data() + p, n);
            p += n; left2 -= n;
        }

        double e = 0.0, num = 0.0, dl = 0.0, dr = 0.0;
        for (int i = 0; i < kBuf; ++i) {
            float a = bufL[i], b = bufR[i];
            if (!std::isfinite(a) || !std::isfinite(b)) finite = false;
            float pa = std::fabs(a), pb = std::fabs(b);
            if (pa > scenePeak[sc]) scenePeak[sc] = pa;
            if (pb > scenePeak[sc]) scenePeak[sc] = pb;
            if (pa > globalPeak) globalPeak = pa;
            if (pb > globalPeak) globalPeak = pb;
            if (i < kLoop) {
                e += (double)a * a + (double)b * b;
                num += (double)a * b; dl += (double)a * a; dr += (double)b * b;
            }
        }
        sceneRms[sc] = std::sqrt(e / (double)(2 * kLoop));
        sceneCorr[sc] = num / (std::sqrt(dl * dr) + 1e-12);
        globNum += num; globDL += dl; globDR += dr;

        // 接缝 1：原始边界跳变 vs 接缝前 2048 样本平均跳变 + 局部 ±0.25 s 最大跳变。
        // 残火噼啪（4–7 场景）是随机单采样尖峰，普通采样跳变本来就可能达到 0.01+，
        // 所以只要边界跳变不超过局部最大值，就说明它不是接缝造成的爆音。
        double jump = std::max(std::fabs((double)bufL[kSeam] - (double)bufL[kSeam - 1]),
                               std::fabs((double)bufR[kSeam] - (double)bufR[kSeam - 1]));
        double avg = 0.0;
        for (int i = kSeam - 2048; i < kSeam; ++i) {
            avg += std::fabs((double)bufL[i] - (double)bufL[i - 1]);
            avg += std::fabs((double)bufR[i] - (double)bufR[i - 1]);
        }
        avg /= 4096.0;
        double localMax = 0.0;
        for (int i = kSeam - kSR / 4; i <= kSeam + kSR / 4; ++i) {
            if (i <= 0 || i >= kBuf || i == kSeam) continue;
            double d = std::max(std::fabs((double)bufL[i] - (double)bufL[i - 1]),
                                std::fabs((double)bufR[i] - (double)bufR[i - 1]));
            if (d > localMax) localMax = d;
        }
        // 接缝 2：64 采样盒式平均（≈1.45 ms）后的"床"连续性。随机噼啪被平滑压制，
        // 音乐/风声床若在循环点有相位或增益台阶，平滑后的边界跳变会明显偏高。
        const int W = 64;
        const int s0 = kSeam - 2048 - W - 2, s1 = kSeam + 2;
        std::vector<double> smL(s1 - s0 + 1), smR(s1 - s0 + 1);
        for (int i = s0; i <= s1; ++i) {
            double sl = 0.0, sr = 0.0;
            for (int k = 0; k < W; ++k) { sl += bufL[i - k]; sr += bufR[i - k]; }
            smL[i - s0] = sl / W; smR[i - s0] = sr / W;
        }
        auto smLAt = [&](int i) { return smL[i - s0]; };
        auto smRAt = [&](int i) { return smR[i - s0]; };
        double sJump = std::max(std::fabs(smLAt(kSeam) - smLAt(kSeam - 1)),
                                std::fabs(smRAt(kSeam) - smRAt(kSeam - 1)));
        double sAvg = 0.0;
        for (int i = kSeam - 2048; i < kSeam; ++i) {
            sAvg += std::fabs(smLAt(i) - smLAt(i - 1)) + std::fabs(smRAt(i) - smRAt(i - 1));
        }
        sAvg /= 4096.0;
        // 接缝 ±0.25 s 窗口 RMS vs 整体 RMS（检查接缝处没有掉音/爆音）
        int w0 = kSeam - kSR / 4, w1 = kSeam + kSR / 4;
        double ew = 0.0;
        for (int i = w0; i < w1; ++i) ew += (double)bufL[i] * bufL[i] + (double)bufR[i] * bufR[i];
        double wRms = std::sqrt(ew / (double)(2 * (w1 - w0)));
        seamJump[sc] = jump;
        seamAvg[sc] = avg;
        seamLocalMax[sc] = localMax;
        seamSmoothJump[sc] = sJump;
        seamSmoothAvg[sc] = sAvg;
        seamRatio[sc] = sceneRms[sc] > 1e-12 ? wRms / sceneRms[sc] : 0.0;

        char path[256];
        snprintf(path, sizeof(path), "/tmp/cutscene_bgm/scene_%d_%s.wav", sc, sceneName(sc));
        writeWav16Stereo(path, bufL.data(), bufR.data(), kLoop);
        printf("  scene %d %-9s rms=%.5f peak=%.3f corr=%.3f | seam raw: jump=%.6f avg=%.6f localMax=%.6f | smooth: jump=%.6f avg=%.6f | winRatio=%.2f\n",
               sc, sceneName(sc), sceneRms[sc], scenePeak[sc], sceneCorr[sc],
               jump, avg, localMax, sJump, sAvg, seamRatio[sc]);
    }

    // ---- 电平：除 SILENCE 外各场景有可听能量；SILENCE 明显更低但仍有风声 ----
    bool levelsOk = true, silenceOk = true, stereoOk = true;
    double minMusicRms = 1e9;
    for (int sc = 0; sc < kScenes; ++sc) {
        if (sc != Ch2CutsceneAudio::SC_SILENCE && sceneRms[sc] < minMusicRms)
            minMusicRms = sceneRms[sc];
    }
    for (int sc = 0; sc < kScenes; ++sc) {
        if (sc == Ch2CutsceneAudio::SC_SILENCE) {
            // 寂静：只剩 ~0.004 的风声床 → 远低于所有音乐场景，但不是死寂
            if (sceneRms[sc] <= 0.00002 || sceneRms[sc] > 0.002 ||
                sceneRms[sc] >= minMusicRms * 0.25 || scenePeak[sc] > 0.02)
                silenceOk = false;
            // 风声为两路去相关噪声：有宽度，不应反相
            if (sceneCorr[sc] < -0.25 || sceneCorr[sc] > 0.6) stereoOk = false;
        } else {
            if (sceneRms[sc] < 0.005 || scenePeak[sc] > 0.95) levelsOk = false;
            // 立体声宽度（不完全相关）+ 同相（不反相）
            if (sceneCorr[sc] < 0.15 || sceneCorr[sc] > 0.995) stereoOk = false;
        }
    }
    double globalCorr = globNum / (std::sqrt(globDL * globDR) + 1e-12);
    if (globalCorr < 0.15 || globalCorr > 0.995) stereoOk = false;

    // ---- 循环接缝：无爆音 + 接缝处电平正常（SILENCE 同样检查）----
    bool seamOk = true, seamLevelOk = true, seamSilenceOk = true;
    for (int sc = 0; sc < kScenes; ++sc) {
        // 原始边界跳变：不超过局部平均 3 倍，或不超过局部 ±0.25 s 最大跳变
        //（残火噼啪本身就是随机单采样尖峰；真正的接缝爆音会高于局部一切跳变）
        if (!(seamJump[sc] <= seamAvg[sc] * 3.0 || seamJump[sc] <= seamLocalMax[sc])) seamOk = false;
        // 64 采样平滑后的床：边界跳变 <= 局部平均 3 倍（+ 极小绝对下限）
        if (!(seamSmoothJump[sc] <= seamSmoothAvg[sc] * 3.0 + 5e-6)) seamOk = false;
        // 接缝 ±0.25 s 的 RMS 应与整体 RMS 同量级（无掉音/瞬态爆音）
        if (!(seamRatio[sc] >= 0.4 && seamRatio[sc] <= 2.5)) seamLevelOk = false;
        if (sc == Ch2CutsceneAudio::SC_SILENCE) {
            // 寂静段接缝：风声连续（窗口能量存在、比例正常）
            if (!(seamJump[sc] <= 0.0015 &&
                  seamSmoothJump[sc] <= seamSmoothAvg[sc] * 3.0 + 5e-6 &&
                  seamRatio[sc] >= 0.4 && seamRatio[sc] <= 2.5))
                seamSilenceOk = false;
        }
    }

    bool peakOk = globalPeak < 0.99f;
    bool pass = finite && peakOk && transitionsOk && segLevelsOk &&
                levelsOk && silenceOk && stereoOk && seamOk && seamLevelOk && seamSilenceOk;

    // 写时间轴 WAV（与 --cutscene-audio 的 BGM 部分对应，无一次性音效）
    writeWav16Stereo("/tmp/cutscene_bgm/timeline_4680.wav", tlL.data(), tlR.data(), timelineSamples);
    printf("[audio-preview] wrote /tmp/cutscene_bgm/timeline_4680.wav (%.1f s) + %d scene loops (%.1f s each)\n",
           (double)timelineSamples / kSR, kScenes, (double)kLoop / kSR);
    printf("[audio-preview] global: peak=%.3f corr=%.3f minMusicRms=%.5f silenceRms=%.5f\n",
           globalPeak, globalCorr, minMusicRms, sceneRms[Ch2CutsceneAudio::SC_SILENCE]);
    printf("[audio-preview] finite=%d peakOk=%d transitions=%d segLevels=%d levels=%d silence=%d stereo=%d seam=%d seamLevel=%d seamSilence=%d\n",
           (int)finite, (int)peakOk, (int)transitionsOk, (int)segLevelsOk,
           (int)levelsOk, (int)silenceOk, (int)stereoOk,
           (int)seamOk, (int)seamLevelOk, (int)seamSilenceOk);
    printf("[audio-preview] %s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
