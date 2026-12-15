#pragma once
// ============================================================================
// HUNTRESS: Echoes from the Well — Chapter 2 ending cutscene BGM
//
//   Ch2CutsceneAudio — 可无缝循环的过场 BGM 合成器（v1.2.31.2 八场景版）
//
//   设计目标：
//     · 过场为纯画面自动播放（4680 帧 = 78.0 秒）；BGM 仍是不依赖过场时间轴的
//       32 秒无缝循环，暂停/回看/重播都不会断；
//     · 音效与 BGM 彻底分离：本类只负责音乐（+ 一层很轻的环境噪声床），
//       所有撞击/铃声/心跳等一次性音效由 AudioEngine 的 snd* 在画面事件帧触发；
//     · 听感优化：32 秒无缝循环、立体声（左右不同失谐/混响）、
//       加法合成为主的柔和音色、慢起音 pad、和弦保持音、Schroeder 混响。
//
//   结构：60 BPM，8 小节 × 4 秒 = 32 秒循环；C# 小调 → 属和弦回到主和弦，
//   循环点即为一次自然终止式。9 个音乐层按场景淡入淡出：
//     PAD / BASS / PULSE / STRINGS / ARP / MELODY / BELL / CLUSTER / MAJOR
//
//   8 个场景（索引与 Ch2EndingCutscene::getMusicScene() 一一对应）：
//     0 VICTORY    假胜利：温暖释然、C# 大调色彩（MAJOR 高）、轻铃/琶音/旋律；
//                  不给凯旋式重拍，BASS/PULSE 压低，保留一点不安
//     1 SILENCE    寂静/余波/黑暗：所有音乐层为 0，只剩 ~0.004 的风声床，无火焰
//     2 ANOMALY    异常渐起：稀疏、低频、不安；无旋律/铃，低频簇（CLUSTER）渐入
//     3 BIRTH      黑洞成形：体量增大、紧张；脉冲/弦乐/低频簇一起堆叠
//     4 ESCAPE     外逃/拖缆/缆断：旧「拉扯」激动层（PULSE/STRINGS/ARP/MELODY 全开）
//     5 LOSS       失去/慢镜头：旧「牺牲」挽歌层（STRINGS/MELODY/BELL 主导）
//     6 COLLAPSE   坍缩/内爆：旧「坍缩」层（PAD 压低、CLUSTER 拉满）
//     7 RETRIEVAL  归航/回收阵列：旧「回收」层（MAJOR 回归，弦乐+琶音+铃）
//
//   场景交叉淡化：一阶平滑，时间常数 0.30 s ≈ 0.9–1.0 秒完成 95% 过渡。
//   （新时间轴最短场景仅 2 秒，旧 1.2 s 时间常数会让 450–690 的寂静段与
//   2980–3180 的黑暗段残留前一段音乐；reset 后各层从 0 起播，开场自然静默。）
//   环境床（风声 / 残火噼啪）同样按场景表平滑过渡：风声在寂静场景压到 0.004；
//   火焰噼啪只出现在有火的 4 外逃 / 5 失去 / 6 坍缩 / 7 归航，
//   0 假胜利 / 1 寂静 / 2 异常 / 3 黑洞成形不铺火焰底噪（该段的火舌由
//   AudioEngine::sndFireCrackle 事件音效负责）。
//
//   契约：
//     void reset();                       // 清空时钟/声部/混响（回到 scene 1 静默起播）
//     void setScene(int scene);           // 0..7，外部按 Ch2EndingCutscene::getMusicScene() 设置
//     void renderStereo(float* L, float* R, int n);  // 覆盖写入，双声道
// ============================================================================

#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>

class Ch2CutsceneAudio {
public:
    static const int SR = 44100;
    static const int LOOP_SEC = 32;              // 32 秒循环
    static const int LOOP_SAMPLES = SR * LOOP_SEC;
    static const int STEP_SAMPLES = SR / 2;      // 八分音符 0.5s
    static const int STEPS = LOOP_SEC * 2;       // 64 步
    static const int SCENE_COUNT = 8;

    // 场景索引（与 Ch2EndingCutscene::getMusicScene() 一致）
    enum Scene {
        SC_VICTORY = 0,     // 假胜利 / 任务完成错觉
        SC_SILENCE = 1,     // 寂静 / 爆炸余波 / 跨视界后的黑暗 / 淡出
        SC_ANOMALY = 2,     // 异常渐起
        SC_BIRTH = 3,       // 黑洞成形
        SC_ESCAPE = 4,      // 外逃 / 拖缆 / 缆断
        SC_LOSS = 5,        // 失去 / 慢镜头 / 独自漂移
        SC_COLLAPSE = 6,    // 坍缩 / 内爆
        SC_RETRIEVAL = 7    // 归航 / 回收阵列
    };

    Ch2CutsceneAudio() { reset(); }

    void reset() {
        samples = 0;
        lastStep = -1;
        // 过场从爆炸余波（寂静）开始：各层从 0 起播；外部首帧即 setScene()
        targetScene = SC_SILENCE;
        currentScene = SC_SILENCE;
        for (int i = 0; i < L_COUNT; ++i) { layerGain[i] = 0.0f; layerTarget[i] = 0.0f; }
        windLevel = 0.0f;
        crackleLevel = 0.0f;
        for (int i = 0; i < MAX_VOICES; ++i) voices[i].active = false;
        noiseStateL = 0x2545F491u;
        noiseStateR = 0x9E3779B9u;
        windLP_L = windLP_R = 0.0f;
        std::memset(combL, 0, sizeof(combL));
        std::memset(combR, 0, sizeof(combR));
        std::memset(combIdxL, 0, sizeof(combIdxL));
        std::memset(combIdxR, 0, sizeof(combIdxR));
        std::memset(combFiltL, 0, sizeof(combFiltL));
        std::memset(combFiltR, 0, sizeof(combFiltR));
        std::memset(apL, 0, sizeof(apL));
        std::memset(apR, 0, sizeof(apR));
        std::memset(apIdxL, 0, sizeof(apIdxL));
        std::memset(apIdxR, 0, sizeof(apIdxR));
    }

    void setScene(int scene) {
        if (scene < 0) scene = 0;
        if (scene >= SCENE_COUNT) scene = SCENE_COUNT - 1;
        targetScene = scene;
    }

    // 立体声主渲染：覆盖写入 L/R（各 n 个样本），BGM 时钟独立于过场时间轴，
    // 因此自动播放、暂停/回看或循环重播时都能自然循环。
    void renderStereo(float* outL, float* outR, int n) {
        if (!outL || !outR || n <= 0) return;
        if (n > 4096) n = 4096;

        // ---- 场景层增益平滑（时间常数 0.30 s ≈ 0.9–1.0 秒完成过渡）----
        if (targetScene != currentScene) currentScene = targetScene;
        {
            const float k = 1.0f - std::exp(-(float)n / (float)SR / 0.30f);
            for (int l = 0; l < L_COUNT; ++l) {
                layerTarget[l] = layerTargetFor(currentScene, l);
                layerGain[l] += (layerTarget[l] - layerGain[l]) * k;
            }
            windLevel += (windGainFor(currentScene) - windLevel) * k;
            crackleLevel += (crackleGainFor(currentScene) - crackleLevel) * k;
        }

        for (int i = 0; i < n; ++i) {
            long long s = samples;              // 当前绝对采样位置（不要叠加 i：samples 在循环末自增）
            int step = (int)(s / STEP_SAMPLES);
            if (step != lastStep) {
                lastStep = step;
                int loopStep = step % STEPS;
                scheduleStep(loopStep);
            }
            float dryL = 0.0f, dryR = 0.0f, wetSend = 0.0f;
            // ---- 声部 ----
            for (int v = 0; v < MAX_VOICES; ++v) {
                Voice& vo = voices[v];
                if (!vo.active) continue;
                if (vo.t >= vo.dur) { vo.active = false; continue; }
                float env = voiceEnvelope(vo);
                // 慢速揉弦/合唱
                float f = vo.freq;
                if (vo.chorDepth > 0.0f) {
                    float lfo = std::sin((float)(vo.t * vo.chorRate + vo.chorPhase) * 6.2831853f);
                    f *= 1.0f + vo.chorDepth * lfo;
                }
                float smp = 0.0f;
                switch (vo.type) {
                    case 0: smp = std::sin(phaseOf(vo) * 6.2831853f); break;
                    case 1: { float p = phaseOf(vo); smp = 1.0f - 4.0f * std::fabs(p - 0.5f); break; }
                    case 2: { // band-limited saw (4 harmonics)
                        float p = phaseOf(vo);
                        smp = 0.0f;
                        for (int h = 1; h <= 4; ++h) smp += std::sin(p * 6.2831853f * h) / (float)h;
                        smp *= 0.62f;
                        break;
                    }
                    case 3: { // 钟 / 音乐盒：基频 + 非谐泛音
                        float p = phaseOf(vo);
                        smp = std::sin(p * 6.2831853f)
                            + 0.42f * std::sin(p * 6.2831853f * 2.76f)
                            + 0.20f * std::sin(p * 6.2831853f * 5.40f);
                        smp *= 0.7f;
                        break;
                    }
                    case 4: { // 拨弦：基频 + 2 次谐波，快衰减
                        float p = phaseOf(vo);
                        smp = std::sin(p * 6.2831853f) + 0.35f * std::sin(p * 6.2831853f * 2.0f);
                        break;
                    }
                    default: smp = std::sin(phaseOf(vo) * 6.2831853f); break;
                }
                // 一极低通：让合成音更柔
                vo.lpState += vo.lpCoeff * (smp - vo.lpState);
                float sig = vo.lpState * env * vo.amp * layerGain[vo.layer];
                float panL = std::sqrt(0.5f * (1.0f - vo.pan));
                float panR = std::sqrt(0.5f * (1.0f + vo.pan));
                dryL += sig * panL;
                dryR += sig * panR;
                if (vo.reverb) wetSend += sig;
                // 用带合唱调制的频率推进相位（不能直接用 vo.freq，否则 chorus 无效）
                vo.phase += f / (float)SR;
                if (vo.phase >= 1.0f) vo.phase -= std::floor(vo.phase);
                vo.t += 1.0f / (float)SR;
            }

            // ---- 连续层：低频簇 / 风声床 / 残火 ----
            {
                float clusterGain = layerGain[L_CLUSTER] * 0.16f;
                if (clusterGain > 0.001f) {
                    float tt = (float)s / (float)SR;
                    float a = std::sin(6.2831853f * 69.30f * tt + 0.7f * std::sin(6.2831853f * 0.07f * tt));
                    float b = std::sin(6.2831853f * 73.42f * tt);
                    float c = std::sin(6.2831853f * 34.65f * tt);
                    float cluster = (a * 0.45f + b * 0.35f + c * 0.5f);
                    float trem = 0.6f + 0.4f * std::sin(6.2831853f * 0.09f * tt);
                    cluster *= clusterGain * trem;
                    dryL += cluster;
                    dryR += cluster * 0.92f;
                    wetSend += cluster * 0.6f;
                }
                // 风声：两路去相关噪声，极低音量，作为循环音乐床（SILENCE ≈ 0.004）
                float windGain = windLevel;
                // 低频火焰噼啪（环境床，不参与事件音效）：由场景表控制，只在有火的
                // 4 外逃 / 5 失去 / 6 坍缩 / 7 归航出现；胜利/寂静/异常/黑洞成形不铺
                float crackleGain = crackleLevel * (0.72f + 0.28f * std::sin((float)s / (float)SR * 0.11f));
                float nl = nextNoise(noiseStateL), nr = nextNoise(noiseStateR);
                windLP_L += 0.010f * (nl - windLP_L);
                windLP_R += 0.009f * (nr - windLP_R);
                float windL = windLP_L * (0.8f + 0.2f * std::sin((float)s / (float)SR * 0.23f));
                float windR = windLP_R * (0.8f - 0.2f * std::sin((float)s / (float)SR * 0.19f));
                dryL += windL * windGain;
                dryR += windR * windGain;
                if (crackleGain > 0.0f) {
                    float cn = nextNoise(noiseStateL);
                    if (cn > 0.82f) dryL += crackleGain * (cn > 0.94f ? 1.9f : 1.0f);
                    cn = nextNoise(noiseStateR);
                    if (cn > 0.85f) dryR += crackleGain * (cn > 0.95f ? 1.9f : 1.0f);
                }
            }

            // ---- Schroeder 混响（左右不同延迟长度 → 空间宽度）----
            float revL = 0.0f, revR = 0.0f;
            {
                static const int DL[4] = {1557, 1617, 1491, 1422};
                static const int DR[4] = {1611, 1657, 1523, 1459};
                float in = wetSend * 0.55f;
                float accL = 0.0f, accR = 0.0f;
                for (int c = 0; c < 4; ++c) {
                    {
                        int idx = combIdxL[c];
                        float y = combL[c][idx];
                        combFiltL[c] = y * 0.70f + combFiltL[c] * 0.30f;
                        combL[c][idx] = in + combFiltL[c] * 0.78f;
                        combIdxL[c] = (idx + 1) % DL[c];
                        accL += y;
                    }
                    {
                        int idx = combIdxR[c];
                        float y = combR[c][idx];
                        combFiltR[c] = y * 0.70f + combFiltR[c] * 0.30f;
                        combR[c][idx] = in + combFiltR[c] * 0.78f;
                        combIdxR[c] = (idx + 1) % DR[c];
                        accR += y;
                    }
                }
                accL *= 0.25f; accR *= 0.25f;
                // 两级全通
                static const int AP[2] = {225, 556};
                for (int a = 0; a < 2; ++a) {
                    float bufL = apL[a][apIdxL[a]];
                    float outL = -accL + bufL;
                    apL[a][apIdxL[a]] = accL + bufL * 0.5f;
                    apIdxL[a] = (apIdxL[a] + 1) % AP[a];
                    accL = outL;
                    float bufR = apR[a][apIdxR[a]];
                    float outR = -accR + bufR;
                    apR[a][apIdxR[a]] = accR + bufR * 0.5f;
                    apIdxR[a] = (apIdxR[a] + 1) % AP[a];
                    accR = outR;
                }
                revL = accL * 0.30f;
                revR = accR * 0.30f;
            }

            float l = dryL + revL;
            float r = dryR + revR;
            // 主输出软限幅（保留细节；AudioEngine 还会再过一次 tanh 限幅）
            l = 0.9f * std::tanh(l * 1.15f);
            r = 0.9f * std::tanh(r * 1.15f);
            outL[i] = l;
            outR[i] = r;
            samples++;
        }
    }

private:
    // ---- 层 ----
    enum Layer { L_PAD = 0, L_BASS, L_PULSE, L_STRINGS, L_ARP, L_MELODY, L_BELL,
                 L_CLUSTER, L_MAJOR, L_COUNT };
    static const int MAX_VOICES = 72;

    struct Voice {
        bool active;
        int type;          // 0 sine 1 tri 2 saw(BL) 3 bell 4 pluck
        int layer;
        float freq;
        float t;           // 已播放秒数
        float dur;
        float attack;
        float release;
        float amp;
        float pan;         // -1..1
        float phase;       // 0..1
        float chorDepth;
        float chorRate;
        float chorPhase;
        float lpCoeff;
        float lpState;
        bool  reverb;
    };
    Voice voices[MAX_VOICES];

    // ---- 时钟 ----
    long long samples;
    int lastStep;
    int targetScene;
    int currentScene;
    float layerGain[L_COUNT];
    float layerTarget[L_COUNT];

    // ---- 连续层与混响状态 ----
    uint32_t noiseStateL, noiseStateR;
    float windLP_L, windLP_R;
    float windLevel, crackleLevel;   // 平滑后的环境床增益（按场景表过渡）
    float combL[4][1660];
    float combR[4][1660];
    int   combIdxL[4], combIdxR[4];
    float combFiltL[4], combFiltR[4];
    float apL[2][600], apR[2][600];
    int   apIdxL[2], apIdxR[2];
    static float layerTargetFor(int scene, int layer) {
        // 场景：0 假胜利 / 1 寂静 / 2 异常 / 3 黑洞成形 / 4 外逃 / 5 失去 / 6 坍缩 / 7 归航
        static const float G[SCENE_COUNT][L_COUNT] = {
            // PAD  BASS PULSE STRINGS ARP  MELODY BELL CLUSTER MAJOR
            {0.90f, 0.60f, 0.06f, 0.30f, 0.35f, 0.30f, 0.35f, 0.00f, 0.80f},  // 0 假胜利 VICTORY
            {0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f},  // 1 寂静 SILENCE
            {0.90f, 0.85f, 0.25f, 0.08f, 0.10f, 0.00f, 0.00f, 0.40f, 0.00f},  // 2 异常 ANOMALY
            {0.95f, 0.92f, 0.60f, 0.40f, 0.35f, 0.15f, 0.10f, 0.55f, 0.00f},  // 3 黑洞成形 BIRTH
            {0.90f, 0.90f, 0.80f, 0.70f, 0.50f, 0.55f, 0.18f, 0.00f, 0.00f},  // 4 外逃 ESCAPE
            {0.85f, 0.75f, 0.35f, 0.95f, 0.30f, 0.85f, 0.60f, 0.08f, 0.00f},  // 5 失去 LOSS
            {0.55f, 0.70f, 0.22f, 0.25f, 0.00f, 0.00f, 0.12f, 0.95f, 0.00f},  // 6 坍缩 COLLAPSE
            {0.85f, 0.75f, 0.18f, 0.55f, 0.55f, 0.45f, 0.40f, 0.00f, 0.70f}   // 7 归航 RETRIEVAL
        };
        return G[scene][layer];
    }
    // 环境床：风声（循环音乐床）与残火噼啪，同样由场景表控制。
    static float windGainFor(int scene) {
        static const float W[SCENE_COUNT] = {
            0.013f,   // 0 假胜利：平静的空气感
            0.004f,   // 1 寂静：压到极低（只剩风声床）
            0.016f,   // 2 异常：空间开始不安
            0.024f,   // 3 黑洞成形：张力上升
            0.030f,   // 4 外逃：最强气流
            0.026f,   // 5 失去：慢镜头风声
            0.020f,   // 6 坍缩：低频吸收后的空洞感
            0.012f    // 7 归航：回到平静
        };
        return W[scene];
    }
    static float crackleGainFor(int scene) {
        // 有火的场景：4 外逃 / 5 失去 / 6 坍缩 / 7 归航（残火）。
        // 0 假胜利 / 1 寂静 / 2 异常 / 3 黑洞成形为 0（不铺火焰底噪）。
        static const float C[SCENE_COUNT] = {
            0.000f, 0.000f, 0.000f, 0.000f,
            0.008f, 0.007f, 0.010f, 0.004f
        };
        return C[scene];
    }

    static float midiHz(int note) {
        return 440.0f * std::pow(2.0f, (note - 69) / 12.0f);
    }
    static float phaseOf(const Voice& v) { return v.phase; }
    static void advancePhase(Voice& v) {
        v.phase += v.freq / (float)SR;
        if (v.phase >= 1.0f) v.phase -= std::floor(v.phase);
        v.t += 1.0f / (float)SR;
    }
    static float voiceEnvelope(const Voice& v) {
        float env = 1.0f;
        if (v.attack > 0.0f && v.t < v.attack) env = v.t / v.attack;
        float relStart = v.dur - v.release;
        if (relStart < v.attack) relStart = v.attack;
        if (v.t > relStart) {
            float k = (v.dur - v.t) / (v.release > 0.01f ? v.release : 0.01f);
            if (k < 0.0f) k = 0.0f;
            env *= k;
        }
        if (v.t >= v.dur) env = 0.0f;
        return env;
    }
    static float nextNoise(uint32_t& state) {
        state ^= state << 13; state ^= state >> 17; state ^= state << 5;
        return ((state & 0xFFFFu) / 32767.5f) - 1.0f;
    }

    // ---- 和弦表：C# 小调，第 8 小节 G#m 属和弦 → 第 1 小节 C#m 主和弦（循环终止式）----
    struct Chord { int bass; int pad[4]; };
    static const Chord& chordAt(int chordIndex) {
        static const Chord CH[8] = {
            {37, {49, 51, 52, 56}},   // C#m(add9) : C#2 | C#3 D#3 E3 G#3
            {42, {45, 49, 54, 57}},   // F#m        : F#2 | A2 C#3 F#3 A3
            {45, {52, 57, 61, 64}},   // A          : A2  | E3 A3 C#4 E4
            {44, {47, 51, 56, 59}},   // G#m        : G#2 | B2 D#3 G#3 B3
            {42, {45, 49, 54, 57}},   // F#m
            {44, {47, 51, 56, 59}},   // G#m
            {45, {45, 52, 56, 61}},   // Amaj7      : A2 | A2 E3 G#3 C#4
            {44, {48, 51, 56, 63}}    // G# 属和弦  : G#2 | C3 D#3 G#3 D#4 → 回到 C#m
        };
        return CH[chordIndex % 8];
    }

    void triggerVoice(int type, int layer, float freq, float dur, float attack,
                      float release, float amp, float pan, bool reverb,
                      float chorDepth = 0.0f, float chorRate = 0.0f,
                      float chorPhase = 0.0f, float lpCoeff = 0.35f) {
        int idx = -1;
        for (int i = 0; i < MAX_VOICES; ++i) {
            if (!voices[i].active) { idx = i; break; }
        }
        if (idx < 0) {
            // 抢占最安静/剩余最短的声部
            float best = 1e30f; int bi = 0;
            for (int i = 0; i < MAX_VOICES; ++i) {
                const Voice& v = voices[i];
                float rem = v.dur - v.t;
                if (rem < 0.0f) rem = 0.0f;
                float score = v.amp * (0.3f + rem * 0.05f);
                if (score < best) { best = score; bi = i; }
            }
            idx = bi;
        }
        Voice& v = voices[idx];
        v.active = true;
        v.type = type; v.layer = layer;
        v.freq = freq;
        v.t = 0.0f; v.dur = dur; v.attack = attack; v.release = release;
        v.amp = amp; v.pan = pan; v.phase = 0.0f;
        v.chorDepth = chorDepth; v.chorRate = chorRate; v.chorPhase = chorPhase;
        v.lpCoeff = lpCoeff; v.lpState = 0.0f;
        v.reverb = reverb;
    }

    // 每一步（0.5s）调用一次：按循环位置触发音符
    void scheduleStep(int s) {
        int chordIndex = s / 8;      // 8 步 = 4 秒换和弦
        const Chord& ch = chordAt(chordIndex);
        int within = s % 8;
        if (within == 0) {
            // ---- PAD：4 个和弦音 × 双失谐 → 温暖铺底 ----
            for (int i = 0; i < 4; ++i) {
                float f = midiHz(ch.pad[i]);
                triggerVoice(0, L_PAD, f * 0.9994f, 4.8f, 1.30f, 1.10f, 0.030f,
                             -0.35f, true, 0.0016f, 0.23f, (float)i * 1.7f, 0.22f);
                triggerVoice(1, L_PAD, f * 1.0011f, 4.8f, 1.45f, 1.10f, 0.018f,
                             0.35f, true, 0.0012f, 0.19f, 1.3f + (float)i * 0.9f, 0.20f);
            }
            // ---- BASS：持续低音 ----
            triggerVoice(0, L_BASS, midiHz(ch.bass), 4.6f, 0.55f, 0.9f, 0.085f,
                         0.0f, true, 0.0f, 0.0f, 0.0f, 0.16f);
            triggerVoice(1, L_BASS, midiHz(ch.bass + 12) * 0.5f, 4.6f, 0.8f, 0.9f, 0.022f,
                         0.0f, false, 0.0f, 0.0f, 0.0f, 0.25f);
            // ---- STRINGS：中音区弦乐（慢起音，带揉弦）----
            for (int i = 1; i < 4; ++i) {
                triggerVoice(2, L_STRINGS, midiHz(ch.pad[i]), 4.4f, 0.75f, 1.2f, 0.020f,
                             (i % 2 ? 0.45f : -0.45f), true, 0.0045f, 0.31f,
                             (float)i * 2.1f, 0.12f);
            }
            // ---- MAJOR（假胜利 0 / 归航 7 有效）：只在 C#m / Amaj7 上加入 F（E#）——
            // 在 C#m 上变成 C# 大调、在 A 上变成 Fmaj7/A；避开 F#m/G#m 以免小二度打架。
            if (chordIndex == 0 || chordIndex == 2 || chordIndex == 6) {
                triggerVoice(0, L_MAJOR, midiHz(53), 4.6f, 1.2f, 1.5f, 0.024f,
                             -0.2f, true, 0.0015f, 0.17f, 0.4f, 0.18f);   // F3
                triggerVoice(0, L_MAJOR, midiHz(65), 4.6f, 1.6f, 1.5f, 0.013f,
                             0.0f, true, 0.0f, 0.0f, 0.0f, 0.20f);        // F4
            }
        }
        // ---- PULSE：每拍（1 秒）的低频脉冲 ----
        if (within % 2 == 0) {
            triggerVoice(0, L_PULSE, midiHz(ch.bass - 12), 0.55f, 0.006f, 0.45f, 0.075f,
                         0.0f, false, 0.0f, 0.0f, 0.0f, 0.20f);
            triggerVoice(1, L_PULSE, midiHz(ch.bass - 12) * 2.0f, 0.30f, 0.004f, 0.28f,
                         0.012f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.30f);
        }
        // ---- ARP：八分音符琶音（每步一个，音高来自和弦）----
        {
            int arpNote = ch.pad[(s * 3 + (s / 8)) % 4] + 24;
            triggerVoice(4, L_ARP, midiHz(arpNote), 0.42f, 0.004f, 0.40f, 0.020f,
                         (s % 2) ? 0.55f : -0.55f, true, 0.0f, 0.0f, 0.0f, 0.30f);
        }
        // ---- MELODY：每两小节一次长音动机（跟随和弦，安全不跑调）----
        if (within == 4 && (chordIndex % 2) == 0) {
            int m = ch.pad[2] + 24;
            triggerVoice(3, L_MELODY, midiHz(m), 2.4f, 0.05f, 2.0f, 0.020f,
                         -0.1f, true, 0.0f, 0.0f, 0.0f, 0.25f);
            triggerVoice(0, L_MELODY, midiHz(m - 12), 2.0f, 0.30f, 1.6f, 0.012f,
                         0.1f, true, 0.0f, 0.0f, 0.0f, 0.20f);
        }
        // ---- BELL：稀疏高音铃（正拍与反拍交错）----
        if (s % 16 == 6 || s % 16 == 14) {
            int b = ch.pad[(s / 2) % 4] + 36;
            triggerVoice(3, L_BELL, midiHz(b), 2.8f, 0.004f, 2.6f, 0.016f,
                         (s % 32 == 6) ? 0.3f : -0.3f, true, 0.0f, 0.0f, 0.0f, 0.40f);
        }
        // ---- 低频簇（坍缩场）由连续层生成，无需调度 ----
        (void)chordIndex;
    }
};
