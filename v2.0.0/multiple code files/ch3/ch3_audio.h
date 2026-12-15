#pragma once
// ============================================================================
// HUNTRESS: Echoes from the Well — Chapter 3 "THE GLASS PALACE / 镜宫" BGM
//
//   Ch3Music — 32 秒无缝循环、立体声、5 场景程序化配乐合成器
//
//   设计目标
//     · 第三章是一比一重制的 ALttP 东方神殿（21 间镜宫房间 + 镜像布丽莎决斗 +
//       胜利后镜面碎裂/白线/玛莎的手 + 星星下的收束旁白）。整套配乐保持同一个
//       "镜宫"声音身份：D 调中心、玻璃钟琴/钢片琴、温暖低弦与远处合唱、
//       每个主题音都带镜像回声（左右交替的延迟重影，像镜面反射）。
//     · 纯代码实时合成，不依赖任何音频文件；全部状态在类内，不分配、不阻塞；
//       32 秒无缝循环由"绝对采样时钟 mod LOOP_SAMPLES"驱动，声部不会在循环点
//       被切断，混响/延迟尾音也跨循环延续；噪声床与鼓组噪声的种子由循环内步进
//       决定，因此稳态下两个连续 32 s 循环逐样本一致（真正无缝、无循环点突变）。
//     · 场景切换用 0.30 s 时间常数的一阶平滑（约 0.9–1.0 s 完成 95% 过渡），
//       旧场景声部随场景增益淡出、新场景声部淡入，不会硬切。
//
//   场景 / 节拍 / 调性 / 曲式（索引与 AudioEngine::setCh3Scene 一一对应）
//     0 EXPLORE    "Mirror Palace"      75 BPM  D Dorian/Aeolian  4/4  10 小节 = 32.0 s
//                 曲式 A(4) + A'(4) + B(2)；Dm(add9)–B♭maj7–Fmaj7–Cadd9–Dm(add9)–
//                 B♭maj7–Gm7–Am7–B♭maj7–Cadd9。玻璃钟琴主 motif（A–D'–E'–F'…），
//                 钢片琴镜像回声（+0.6 s / +1.2 s）、柔和琶音、暖低弦 pad、远处
//                 合唱与高频玻璃微光、很轻的心跳式脉冲；留足 SFX/对白余量。
//     1 BOSS       "Mirror Bryssa"      135 BPM D Aeolian/Phrygian 4/4 18 小节 = 32.0 s
//                 曲式 A(8) + B(8) + Turnaround(2)；Dm–Dm–B♭–C–Dm–Dm–Gm–A |
//                 B♭–B♭–C–C–Dm–Dm–E♭–A | Dm–Dm。镜宫 motif 的暗色变奏 + 脉冲贝斯
//                 固定音型、玻璃钟琴 8 分 ostinato、低合唱/暗弦、紧致鼓组；
//                 E♭(bII)–A–Dm 推高张力，末尾贝斯 D–C–B♭–A 下行接回循环。
//     2 BOSS_APEX  "Phase 3 Enrage"     135 BPM D Aeolian/Phrygian 4/4 18 小节 = 32.0 s
//                 与 BOSS 同一和声/主题/节奏骨架（同主题核心），叠加：主旋律高八度
//                 钟琴、16 分钢片琴琶音、16 分踩镲/额外底鼓/军鼓滚奏、高八度颤音
//                 弦乐、更密的 tom fill、第 16–17 小节上行钟琴线。
//     3 CUTSCENE   "White Line"         60 BPM  D minor → D major 4/4 8 小节 = 32.0 s
//                 曲式：A 小调段 4 小节 Dm(add9)–B♭maj7–Fmaj7–Cadd9（0–16 s），
//                 第 16 s 大调抵达 D(add9)，B 段 D(add9)–Bm7–Gmaj7–D(add9) 延伸
//                 苦甜大调（16–32 s）。EXPLORE 主题放慢、由柔音钢琴/钢片琴奏出
//                 （A–D'–E'–F'…），叠加渐强弦乐、远处合唱；第 5 小节把主题的 F
//                 变成 F♯（A–D'–E'–F♯'）完成大调变形。第三章过场 1140 帧 = 19 s
//                 （2026-12 版），大调抵达落在 16 s 的终裂/白线拍点，19 s 切入
//                 AFTERGLOW 时正好延续 D(add9)；32 s 循环供审片/循环播放使用。
//     4 AFTERGLOW  "Stars, After"       60 BPM  D major/B minor 4/4 8 小节 = 32.0 s
//                 曲式：Dadd9–Bm7–Gmaj7–A7sus4–Bm7–Gmaj7–A7sus4–Dadd9。
//                 极轻声暖 pad、稀疏钢琴主题（EXPLORE 动机的大调变体）、远处合唱、
//                 极轻拨弦琶音与玻璃泛音；A7sus4→A 解决回 Dadd9。
//
//   合成结构
//     · 80 个声部池：9 种音色（sine / tri / BL-saw / 玻璃钟 / 钢片琴 / 合唱 /
//       底鼓 / 军鼓 / 踩镲）；支持指数衰减或"攻–持–释"包络、合唱 FM、颤音幅度
//       LFO、一极低通、音高下坠（底鼓/tom）。
//     · 4 梳状 + 2 全通 Schroeder 立体声混响（左右不同延迟长度）；钟琴/钢琴/
//       弦乐/合唱送入混响，贝斯与鼓保持干声。
//     · 各场景一层很轻的空气/玻璃微光噪声床（去相关 L/R，随场景平滑过渡）。
//     · 输出端软限幅（0.9·tanh(1.15x)）；AudioEngine 还会乘 bgmScale/voiceDuck
//       再过主限幅，因此可安全叠加 SFX 与对白。
//
//   契约
//     void reset();                                  // 清空时钟/声部/混响；从静音起播
//     void setScene(int scene);                      // 0..4，越界夹紧
//     void renderStereo(float* outL, float* outR, int n);  // 覆盖写入 n 帧立体声
//     采样率固定 44.1 kHz；每次可任意分块渲染（内部按 256 帧更新交叉淡化）。
// ============================================================================

#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>

class Ch3Music {
public:
    static const int SR = 44100;
    static const int LOOP_SEC = 32;                 // 所有场景都是 32.0 s 循环
    static const int LOOP_SAMPLES = SR * LOOP_SEC;  // 1,411,200
    static const int SCENE_COUNT = 5;

    // 场景索引（与 AudioEngine::setCh3Scene / Game 驱动一致）
    enum Scene {
        SC_EXPLORE = 0,      // 镜宫探索（21 间房）
        SC_BOSS = 1,         // 镜像布丽莎决斗（一/二阶段）
        SC_BOSS_APEX = 2,    // 三阶段暴走（同主题核心，更高更密）
        SC_CUTSCENE = 3,     // 胜利后：镜面碎裂 → 白线 → 玛莎的手
        SC_AFTERGLOW = 4     // 星星下的收束旁白
    };

    Ch3Music() { reset(); }

    void reset() {
        samples = 0;
        for (int s = 0; s < SCENE_COUNT; ++s) { lastStep[s] = -1; sceneGain[s] = 0.0f; }
        targetScene = SC_EXPLORE;
        activeScene = SC_EXPLORE;
        for (int i = 0; i < MAX_VOICES; ++i) voices[i].active = false;
        currentStep = 0;
        stepSerial = 0;
        airLP_L = airLP_R = 0.0f;
        bedLevel = 0.0f;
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

    // 立体声主渲染：覆盖写入 L/R（各 n 帧）。场景交叉淡化按 256 帧小块推进，
    // 因此调用方分块大小不会影响淡化时间常数（0.30 s）。
    void renderStereo(float* outL, float* outR, int n) {
        if (!outL || !outR || n <= 0) return;
        if (targetScene != activeScene) activeScene = targetScene;
        int written = 0;
        while (written < n) {
            int chunk = n - written;
            if (chunk > 256) chunk = 256;

            // ---- 场景增益一阶平滑（时间常数 0.30 s）----
            const float k = 1.0f - std::exp(-(float)chunk / (float)SR / 0.30f);
            for (int sc = 0; sc < SCENE_COUNT; ++sc) {
                float tgt = (sc == activeScene) ? 1.0f : 0.0f;
                sceneGain[sc] += (tgt - sceneGain[sc]) * k;
                if (sceneGain[sc] < 0.00005f) sceneGain[sc] = 0.0f;
            }
            bedLevel += (bedTargetFor(activeScene) - bedLevel) * k;

            const int stepLen = stepLenFor(activeScene);

            for (int i = 0; i < chunk; ++i) {
                const long long s = samples;
                const int loopPos = (int)(s % LOOP_SAMPLES);
                const int step = loopPos / stepLen;
                if (step != lastStep[activeScene]) {
                    lastStep[activeScene] = step;
                    scheduleStep(activeScene, step);
                }

                float dryL = 0.0f, dryR = 0.0f, wetSend = 0.0f;

                // ---- 声部池 ----
                for (int v = 0; v < MAX_VOICES; ++v) {
                    Voice& vo = voices[v];
                    if (!vo.active) continue;
                    if (vo.t >= vo.dur) { vo.active = false; continue; }
                    const float env = voiceEnv(vo);
                    if (vo.decayTau > 0.0f && vo.t > vo.attack + 0.05f && env < 0.00030f) {
                        vo.active = false;
                        continue;
                    }
                    float f = vo.freq;
                    if (vo.freqEnd > 1.0f)
                        f = vo.freqEnd + (vo.freq - vo.freqEnd) * std::exp(-vo.t / vo.dropTau);
                    if (vo.chorRate > 0.0f)
                        f *= 1.0f + vo.chorDepth * std::sin((vo.t * vo.chorRate + vo.chorPhase) * 6.2831853f);

                    const float p = vo.phase - std::floor(vo.phase);
                    float smp = 0.0f;
                    switch (vo.type) {
                        case 0: // sine
                            smp = std::sin(p * 6.2831853f);
                            break;
                        case 1: // triangle
                            smp = 1.0f - 4.0f * std::fabs(p - 0.5f);
                            break;
                        case 2: { // band-limited saw（3 次谐波，低通后作暖弦/贝斯）
                            const float a = p * 6.2831853f;
                            smp = (std::sin(a) + 0.5f * std::sin(a * 2.0f) + 0.333f * std::sin(a * 3.0f)) * 0.68f;
                            break;
                        }
                        case 3: { // 玻璃钟/音乐盒：基频 + 非谐泛音（用连续相位避免翻转爆音）
                            const float a = vo.phase * 6.2831853f;
                            smp = (std::sin(a) + 0.42f * std::sin(a * 2.76f)
                                   + 0.22f * std::sin(a * 5.40f) + 0.09f * std::sin(a * 8.93f)) * 0.62f;
                            break;
                        }
                        case 4: { // 钢片琴/柔音钢琴：基频 + 2/3 次谐波
                            const float a = p * 6.2831853f;
                            smp = (std::sin(a) + 0.36f * std::sin(a * 2.0f) + 0.16f * std::sin(a * 3.0f)) * 0.72f;
                            break;
                        }
                        case 5: { // 合唱/人声垫：基频 + 2/3 次谐波
                            const float a = p * 6.2831853f;
                            smp = (std::sin(a) + 0.40f * std::sin(a * 2.0f) + 0.15f * std::sin(a * 3.0f)) * 0.72f;
                            break;
                        }
                        case 6: // 底鼓/tom：带音高下坠的正弦
                            smp = std::sin(vo.phase * 6.2831853f);
                            break;
                        case 7: { // 军鼓：高通噪声 + 短促鼓腔
                            uint32_t ns = vo.noiseState;
                            ns ^= ns << 13; ns ^= ns >> 17; ns ^= ns << 5;
                            vo.noiseState = ns;
                            const float n = ((ns & 0xFFFFu) / 32767.5f) - 1.0f;
                            vo.noiseLP += 0.24f * (n - vo.noiseLP);
                            smp = (n - vo.noiseLP) * 0.80f + std::sin(p * 6.2831853f) * 0.42f;
                            break;
                        }
                        case 8: { // 踩镲/沙锤：高通噪声
                            uint32_t ns = vo.noiseState;
                            ns ^= ns << 13; ns ^= ns >> 17; ns ^= ns << 5;
                            vo.noiseState = ns;
                            const float n = ((ns & 0xFFFFu) / 32767.5f) - 1.0f;
                            vo.noiseLP += 0.35f * (n - vo.noiseLP);
                            smp = (n - vo.noiseLP) * 0.85f;
                            break;
                        }
                        default:
                            smp = std::sin(p * 6.2831853f);
                            break;
                    }
                    if (vo.lpCoeff < 0.995f) {
                        vo.lpState += vo.lpCoeff * (smp - vo.lpState);
                        smp = vo.lpState;
                    }
                    float e = env;
                    if (vo.tremRate > 0.0f)
                        e *= 1.0f - vo.tremDepth * (0.5f + 0.5f * std::sin((vo.t * vo.tremRate + vo.tremPhase) * 6.2831853f));
                    const float sig = smp * e * vo.amp * sceneGain[vo.scene] * sceneMaster(vo.scene);
                    dryL += sig * vo.panL;
                    dryR += sig * vo.panR;
                    if (vo.reverb) wetSend += sig;

                    vo.phase += f / (float)SR;
                    vo.t += 1.0f / (float)SR;
                }

                // ---- 空气/玻璃微光噪声床（去相关 L/R，极轻）----
                if (bedLevel > 0.00015f) {
                    const float nl = loopNoise(loopPos, 0x1F123BB5u);
                    const float nr = loopNoise(loopPos, 0x7F4A7C15u);
                    airLP_L += 0.030f * (nl - airLP_L);
                    airLP_R += 0.030f * (nr - airLP_R);
                    // LFO 同样以循环内位置为自变量，保证噪声床逐循环严格复现
                    const float lfoL = 0.70f + 0.30f * std::sin((float)loopPos * 0.00017f);
                    const float lfoR = 0.70f + 0.30f * std::sin((float)loopPos * 0.00013f + 1.7f);
                    const float g = bedLevel * sceneMaster(activeScene);
                    dryL += (nl - airLP_L) * lfoL * g;
                    dryR += (nr - airLP_R) * lfoR * g;
                }

                // ---- Schroeder 立体声混响（左右不同延迟长度 → 空间宽度）----
                float revL = 0.0f, revR = 0.0f;
                {
                    static const int DL[4] = {1617, 1723, 1569, 1491};
                    static const int DR[4] = {1681, 1783, 1631, 1553};
                    static const int AP[2] = {241, 587};
                    const float in = wetSend * 0.55f;
                    float accL = 0.0f, accR = 0.0f;
                    for (int c = 0; c < 4; ++c) {
                        {
                            const int idx = combIdxL[c];
                            const float y = combL[c][idx];
                            combFiltL[c] = y * 0.70f + combFiltL[c] * 0.30f;
                            combL[c][idx] = in + combFiltL[c] * 0.78f;
                            combIdxL[c] = (idx + 1) % DL[c];
                            accL += y;
                        }
                        {
                            const int idx = combIdxR[c];
                            const float y = combR[c][idx];
                            combFiltR[c] = y * 0.70f + combFiltR[c] * 0.30f;
                            combR[c][idx] = in + combFiltR[c] * 0.78f;
                            combIdxR[c] = (idx + 1) % DR[c];
                            accR += y;
                        }
                    }
                    accL *= 0.25f; accR *= 0.25f;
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

                // ---- 输出软限幅（AudioEngine 还会乘 bgmScale / voiceDuck 并过主限幅）----
                const float l = 0.9f * std::tanh((dryL + revL) * 1.15f);
                const float r = 0.9f * std::tanh((dryR + revR) * 1.15f);
                outL[written + i] = l;
                outR[written + i] = r;
                samples++;
            }
            written += chunk;
        }
    }

private:
    // ---- 声部 ----
    struct Voice {
        bool active;
        uint8_t type;
        uint8_t scene;
        bool reverb;
        float freq, freqEnd, dropTau;
        float t, dur, attack, decayTau, release;
        float amp;
        float panL, panR;
        float phase;
        float chorDepth, chorRate, chorPhase;
        float tremDepth, tremRate, tremPhase;
        float lpCoeff, lpState;
        float noiseLP;
        uint32_t noiseState;
    };
    static const int MAX_VOICES = 80;
    Voice voices[MAX_VOICES];

    // ---- 时钟 / 场景交叉淡化 ----
    long long samples;
    int lastStep[SCENE_COUNT];
    int targetScene;
    int activeScene;
    float sceneGain[SCENE_COUNT];
    float bedLevel;

    // ---- 连续噪声床与混响状态 ----
    int currentStep;      // 当前调度步（决定噪声种子 → 循环可复现）
    int stepSerial;       // 同一步内触发计数
    float airLP_L, airLP_R;
    float combL[4][1800];
    float combR[4][1800];
    int   combIdxL[4], combIdxR[4];
    float combFiltL[4], combFiltR[4];
    float apL[2][640], apR[2][640];
    int   apIdxL[2], apIdxR[2];

    // ---- 旋律事件（镜像回声查表用；step 以 16 分音符计）----
    struct MelNote {
        short step;
        short note;
        short durSteps;
        short vel;   // 0..100，对应主旋律力度
    };
    static int findOnset(const MelNote* m, int count, int step) {
        for (int i = 0; i < count; ++i)
            if (m[i].step == step) return i;
        return -1;
    }

    // 节拍网格（全部 32.0 s = 1,411,200 采样，16 分音符步进）
    static int stepLenFor(int scene) {
        switch (scene) {
            case SC_EXPLORE: return 8820;                          // 0.20 s @ 75 BPM
            case SC_BOSS: case SC_BOSS_APEX: return 4900;          // 1/9 s @ 135 BPM
            case SC_CUTSCENE: case SC_AFTERGLOW: return 11025;     // 0.25 s @ 60 BPM
            default: return 8820;
        }
    }
    static int stepCountFor(int scene) {
        switch (scene) {
            case SC_EXPLORE: return 160;                           // 10 小节 × 16
            case SC_BOSS: case SC_BOSS_APEX: return 288;           // 18 小节 × 16
            case SC_CUTSCENE: case SC_AFTERGLOW: return 128;       // 8 小节 × 16
            default: return 160;
        }
    }
    static float bedTargetFor(int scene) {
        switch (scene) {
            case SC_EXPLORE: return 0.010f;
            case SC_BOSS: return 0.005f;
            case SC_BOSS_APEX: return 0.006f;
            case SC_CUTSCENE: return 0.012f;
            case SC_AFTERGLOW: return 0.009f;
            default: return 0.008f;
        }
    }
    // 场景主电平微调（不改交叉淡化语义；每声部按所属场景乘）
    static float sceneMaster(int scene) {
        switch (scene) {
            case SC_EXPLORE: return 1.00f;
            case SC_BOSS: return 1.22f;
            case SC_BOSS_APEX: return 1.45f;
            case SC_CUTSCENE: return 1.00f;
            case SC_AFTERGLOW: return 0.95f;
            default: return 1.00f;
        }
    }

    static float mtof(int note) {
        return 440.0f * std::pow(2.0f, (float)(note - 69) / 12.0f);
    }
    // 循环周期噪声：输入只由循环内采样位置决定，故整段噪声床严格 32 s 周期。
    static float loopNoise(int loopPos, uint32_t seed) {
        uint32_t x = (uint32_t)loopPos * 0x9E3779B9u + seed;
        x ^= x >> 13; x *= 0x5BD1E995u; x ^= x >> 15; x *= 0x27D4EB2Fu; x ^= x >> 16;
        return ((x & 0xFFFFu) / 32767.5f) - 1.0f;
    }
    static float voiceEnv(const Voice& v) {
        if (v.t >= v.dur) return 0.0f;
        float env;
        if (v.t < v.attack) env = v.t / v.attack;
        else if (v.decayTau > 0.0f) env = std::exp(-(v.t - v.attack) / v.decayTau);
        else env = 1.0f;
        if (v.release > 0.0f) {
            const float rs = v.dur - v.release;
            if (v.t > rs) {
                float x = (v.dur - v.t) / v.release;
                if (x < 0.0f) x = 0.0f; else if (x > 1.0f) x = 1.0f;
                env *= x * x * (3.0f - 2.0f * x);
            }
        }
        return env;
    }

    // 通用触发：type 0 sine / 1 tri / 2 BL-saw / 3 玻璃钟 / 4 钢片琴 / 5 合唱 /
    // 6 底鼓-tom / 7 军鼓 / 8 踩镲；freqEnd > 0 时从 freq 向 freqEnd 做指数下坠。
    void trigger(int type, int scene, float freq, float dur, float attack, float decayTau,
                 float release, float amp, float pan, bool reverb,
                 float chorDepth = 0.0f, float chorRate = 0.0f, float chorPhase = 0.0f,
                 float tremDepth = 0.0f, float tremRate = 0.0f, float tremPhase = 0.0f,
                 float lpCoeff = 1.0f, float freqEnd = 0.0f, float dropTau = 0.04f) {
        const uint32_t serial = (uint32_t)stepSerial++;
        int idx = -1;
        for (int i = 0; i < MAX_VOICES; ++i)
            if (!voices[i].active) { idx = i; break; }
        if (idx < 0) {
            // 抢占最轻、剩余最短的声部，保住贝斯/长 pad
            float best = 1e30f; int bi = 0;
            for (int i = 0; i < MAX_VOICES; ++i) {
                const Voice& v = voices[i];
                float rem = v.dur - v.t;
                if (rem < 0.0f) rem = 0.0f;
                float score = v.amp * (0.25f + rem * 0.08f);
                if (score < best) { best = score; bi = i; }
            }
            idx = bi;
        }
        Voice& v = voices[idx];
        v.active = true;
        v.type = (uint8_t)type;
        v.scene = (uint8_t)scene;
        v.reverb = reverb;
        v.freq = freq;
        v.freqEnd = freqEnd;
        v.dropTau = dropTau > 0.001f ? dropTau : 0.001f;
        v.t = 0.0f;
        v.dur = dur > 0.02f ? dur : 0.02f;
        v.attack = attack > 0.0005f ? attack : 0.0005f;
        v.decayTau = decayTau;
        v.release = release;
        v.amp = amp;
        const float p = pan < -1.0f ? -1.0f : (pan > 1.0f ? 1.0f : pan);
        v.panL = std::sqrt(0.5f * (1.0f - p));
        v.panR = std::sqrt(0.5f * (1.0f + p));
        v.phase = 0.0f;
        v.chorDepth = chorDepth; v.chorRate = chorRate; v.chorPhase = chorPhase;
        v.tremDepth = tremDepth; v.tremRate = tremRate; v.tremPhase = tremPhase;
        v.lpCoeff = lpCoeff;
        v.lpState = 0.0f;
        v.noiseLP = 0.0f;
        // 噪声种子只看 (场景, 步, 同步序号, 声部序号)：同一循环位置噪声完全复现。
        uint32_t ns = ((uint32_t)(scene + 1) * 0x9E3779B9u)
                    ^ ((uint32_t)(currentStep + 1) * 0x85EBCA6Bu)
                    ^ ((serial + 1u) * 0xC2B2AE35u)
                    ^ ((uint32_t)(type + 1) * 0x27D4EB2Fu)
                    ^ (uint32_t)(idx + 1) * 0x165667B1u;
        v.noiseState = ns ? ns : 0x1234567u;
    }

    // 底鼓 / tom 快捷触发
    void kick(int sc, float f0, float f1, float amp, float decayTau, float dur, float dropTau = 0.03f) {
        trigger(6, sc, f0, dur, 0.001f, decayTau, 0.05f, amp, 0.0f, false,
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, f1, dropTau);
    }
    // 军鼓：bodyHz 鼓腔、amp 音量；ghost 用短衰减
    void snare(int sc, float bodyHz, float amp, float decayTau, float pan, float dur) {
        trigger(7, sc, bodyHz, dur, 0.001f, decayTau, 0.04f, amp, pan, false,
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    }
    // 踩镲：decayTau 越短越闭；amp 很小
    void hat(int sc, float amp, float decayTau, float dur, float pan) {
        trigger(8, sc, 8000.0f, dur, 0.001f, decayTau, 0.02f, amp, pan, false,
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    }

    void scheduleStep(int scene, int step) {
        currentStep = step;
        stepSerial = 0;
        switch (scene) {
            case SC_EXPLORE: scheduleExplore(step); break;
            case SC_BOSS: scheduleBoss(step, false); break;
            case SC_BOSS_APEX: scheduleBoss(step, true); break;
            case SC_CUTSCENE: scheduleCutscene(step); break;
            case SC_AFTERGLOW: scheduleAfterglow(step); break;
            default: break;
        }
    }

    // ========================================================================
    //  Scene 0 — EXPLORE "Mirror Palace"  (75 BPM, D Dorian/Aeolian, 10 bars)
    // ========================================================================
    static const MelNote* exploreMelody(int& count) {
        static const MelNote M[] = {
            // bar 0 (Dm add9): A4–D5–E5–F5
            {0, 69, 8, 92}, {8, 74, 4, 86}, {12, 76, 2, 80}, {14, 77, 2, 84},
            // bar 1 (Bbmaj7)
            {16, 74, 4, 86}, {20, 77, 4, 88}, {24, 81, 4, 92}, {28, 77, 4, 84},
            // bar 2 (Fmaj7)
            {32, 72, 4, 82}, {36, 76, 4, 84}, {40, 81, 6, 92}, {46, 76, 2, 80},
            // bar 3 (Cadd9)
            {48, 76, 4, 84}, {52, 74, 4, 82}, {56, 72, 4, 80}, {60, 67, 4, 78},
            // bar 4 (Dm add9)
            {64, 69, 4, 88}, {68, 74, 4, 88}, {72, 77, 4, 90}, {76, 76, 2, 82}, {78, 74, 2, 82},
            // bar 5 (Bbmaj7)
            {80, 77, 4, 88}, {84, 74, 4, 84}, {88, 72, 2, 78}, {90, 74, 2, 80}, {92, 69, 4, 80},
            // bar 6 (Gm7): E natural = Dorian colour
            {96, 70, 4, 84}, {100, 74, 4, 86}, {104, 77, 4, 88}, {108, 76, 2, 82}, {110, 74, 2, 82},
            // bar 7 (Am7)
            {112, 72, 4, 84}, {116, 76, 4, 86}, {120, 79, 4, 90}, {124, 76, 4, 84},
            // bar 8 (Bbmaj7) — lift
            {128, 77, 6, 92}, {134, 74, 2, 82}, {136, 77, 2, 86}, {138, 81, 6, 96},
            // bar 9 (Cadd9) — turn back to Dm
            {144, 79, 4, 90}, {148, 76, 4, 86}, {152, 74, 4, 84}, {156, 72, 4, 82}
        };
        count = (int)(sizeof(M) / sizeof(M[0]));
        return M;
    }

    void scheduleExplore(int s) {
        struct ExChord { int bass; int pad[4]; int arp[4]; };
        static const ExChord CH[10] = {
            {38, {50, 57, 65, 64}, {74, 77, 81, 76}},  // 0 Dm(add9)
            {34, {46, 53, 62, 69}, {74, 77, 81, 70}},  // 1 Bbmaj7
            {41, {41, 48, 57, 64}, {72, 77, 81, 76}},  // 2 Fmaj7
            {36, {48, 55, 64, 62}, {72, 76, 79, 74}},  // 3 Cadd9
            {38, {50, 57, 65, 64}, {74, 77, 81, 76}},  // 4 Dm(add9)
            {34, {46, 53, 62, 69}, {74, 77, 81, 70}},  // 5 Bbmaj7
            {43, {43, 50, 58, 65}, {70, 74, 79, 77}},  // 6 Gm7
            {45, {45, 52, 55, 60}, {69, 72, 76, 79}},  // 7 Am7
            {34, {46, 53, 62, 69}, {74, 77, 81, 70}},  // 8 Bbmaj7
            {36, {48, 55, 64, 62}, {72, 76, 79, 74}}   // 9 Cadd9
        };
        int mc; const MelNote* mel = exploreMelody(mc);
        const int bar = s / 16;
        const int local = s % 16;
        const ExChord& ch = CH[bar];
        const int SC = SC_EXPLORE;

        if (local == 0) {
            // 暖低弦/合成 pad（4 个和弦音 + 2 个失谐搭档）
            for (int i = 0; i < 4; ++i) {
                const float amp = (i == 0) ? 0.034f : (i == 1 ? 0.027f : (i == 2 ? 0.020f : 0.017f));
                const float pan = (i == 0) ? -0.15f : (i == 1 ? 0.25f : (i == 2 ? -0.35f : 0.40f));
                trigger(i < 2 ? 0 : 1, SC, mtof(ch.pad[i]), 4.2f, 0.90f, 0.0f, 1.70f,
                        amp, pan, true, 0.0012f, 0.17f, 0.6f * i, 0.0f, 0.0f, 0.0f, 0.55f);
            }
            trigger(0, SC, mtof(ch.pad[0]) * 1.0015f, 4.2f, 1.05f, 0.0f, 1.80f,
                    0.020f, 0.12f, true, 0.0011f, 0.15f, 1.1f, 0.0f, 0.0f, 0.0f, 0.55f);
            trigger(1, SC, mtof(ch.pad[2]) * 0.9985f, 4.0f, 1.20f, 0.0f, 1.80f,
                    0.014f, -0.28f, true, 0.0014f, 0.19f, 2.3f, 0.0f, 0.0f, 0.0f, 0.45f);
            // 暖 saw 弦乐
            trigger(2, SC, mtof(ch.pad[1]), 4.0f, 1.25f, 0.0f, 1.80f,
                    0.012f, -0.45f, true, 0.0045f, 0.27f, 0.8f, 0.0f, 0.0f, 0.0f, 0.10f);
            trigger(2, SC, mtof(ch.pad[2]), 4.0f, 1.35f, 0.0f, 1.80f,
                    0.011f, 0.45f, true, 0.0045f, 0.23f, 2.0f, 0.0f, 0.0f, 0.0f, 0.10f);
            // 低音（比初稿略收，给钟琴/琶音留出玻璃质感）
            trigger(0, SC, mtof(ch.bass), 3.6f, 0.10f, 0.0f, 1.00f,
                    0.056f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f);
            trigger(1, SC, mtof(ch.bass + 12), 3.3f, 0.20f, 0.0f, 0.90f,
                    0.017f, 0.08f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.40f);
            // 远处合唱（玻璃大厅的“人声微光”）
            trigger(5, SC, mtof(ch.pad[1] + 12), 4.5f, 1.70f, 0.0f, 2.10f,
                    0.012f, -0.55f, true, 0.0040f, 0.21f, 0.3f, 0.15f, 0.13f, 1.2f, 0.40f);
            trigger(5, SC, mtof(ch.pad[2] + 12), 4.5f, 1.80f, 0.0f, 2.10f,
                    0.012f, 0.55f, true, 0.0040f, 0.19f, 1.9f, 0.15f, 0.11f, 2.4f, 0.40f);
            if (bar == 4 || bar == 8 || bar == 9)
                trigger(5, SC, mtof(ch.pad[3] + 12), 4.2f, 1.90f, 0.0f, 2.00f,
                        0.008f, 0.0f, true, 0.0035f, 0.17f, 0.9f, 0.12f, 0.12f, 0.5f, 0.40f);
        }

        // 柔和琶音（8 分音符，钢片琴）
        if ((local & 1) == 0) {
            static const int PAT[8] = {0, 1, 2, 1, 3, 1, 2, 1};
            const int k = local / 2;
            const int note = ch.arp[PAT[k]];
            const float amp = (k == 0) ? 0.029f : (k == 4 ? 0.024f : 0.020f);
            trigger(4, SC, mtof(note), 1.0f, 0.004f, 0.24f, 0.12f,
                    amp, (k & 1) ? 0.36f : -0.36f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.75f);
        }

        // 玻璃钟琴主 motif
        const int mi = findOnset(mel, mc, s);
        if (mi >= 0) {
            const MelNote& m = mel[mi];
            const float v = m.vel / 100.0f;
            const float pan = (m.note >= 79) ? 0.22f : -0.14f;
            trigger(3, SC, mtof(m.note), 2.5f, 0.004f, 0.42f, 0.18f,
                    0.058f * v, pan, true, 0.0013f, 0.23f, 0.4f, 0.0f, 0.0f, 0.0f, 0.85f);
            trigger(4, SC, mtof(m.note), 2.8f, 0.006f, 0.55f, 0.20f,
                    0.026f * v, pan * 0.5f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.70f);
        }
        // 镜像回声（向循环内回看；+0.6 s / +1.2 s，左右互换）
        {
            static const int ED[2] = {3, 6};
            static const float EW[2] = {0.46f, 0.20f};
            for (int e = 0; e < 2; ++e) {
                const int pi = findOnset(mel, mc, (s - ED[e] + 160) % 160);
                if (pi < 0) continue;
                const MelNote& m = mel[pi];
                const float v = m.vel / 100.0f;
                const float pan = (m.note >= 79) ? -0.52f : 0.42f;
                if (e == 0)
                    trigger(4, SC, mtof(m.note), 2.2f, 0.006f, 0.55f, 0.20f,
                            0.058f * v * EW[e], pan, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.65f);
                else
                    trigger(3, SC, mtof(m.note), 2.8f, 0.006f, 0.60f, 0.20f,
                            0.058f * v * EW[e], pan * 0.8f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.75f);
            }
        }

        // 高频玻璃微光
        if (local == 11 || (local == 5 && (bar & 1))) {
            const int note = (local == 11) ? (ch.pad[2] + 24) : (ch.pad[3] + 24);
            trigger(3, SC, mtof(note), 3.6f, 0.008f, 0.90f, 0.50f,
                    0.013f, (local == 11) ? 0.62f : -0.62f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.90f);
        }

        // 很轻的脉冲（心跳式低频 + 反拍沙锤）
        if (local == 0 || local == 8) {
            kick(SC, mtof(ch.bass + 12), mtof(ch.bass),
                 local == 0 ? 0.029f : 0.021f, 0.15f, 0.80f, 0.05f);
        }
        if (local == 4 || local == 12) {
            hat(SC, 0.0055f, 0.028f, 0.12f, (local == 4) ? -0.32f : 0.32f);
        }
        if (local == 8) {
            trigger(0, SC, mtof(ch.bass), 1.9f, 0.06f, 0.0f, 0.70f,
                    0.032f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f);
        }
    }

    // ========================================================================
    //  Scene 1 / 2 — BOSS "Mirror Bryssa" + BOSS_APEX "Phase 3 Enrage"
    //  135 BPM, D Aeolian/Phrygian, 18 bars (A 8 + B 8 + turnaround 2)
    // ========================================================================
    static const MelNote* bossMelody(int& count) {
        static const MelNote M[] = {
            // A (bars 0–7): 镜宫 motif 的暗色变奏
            {0, 69, 6, 88}, {6, 74, 4, 86}, {10, 76, 2, 82}, {12, 77, 4, 88},
            {16, 76, 4, 86}, {20, 74, 4, 84}, {24, 72, 4, 84}, {28, 74, 4, 86},
            {32, 74, 4, 86}, {36, 77, 4, 88}, {40, 81, 4, 92}, {44, 77, 4, 86},
            {48, 76, 4, 86}, {52, 74, 4, 84}, {56, 72, 4, 82}, {60, 67, 4, 80},
            {64, 69, 4, 88}, {68, 74, 4, 88}, {72, 77, 4, 90}, {76, 76, 2, 84}, {78, 74, 2, 84},
            {80, 77, 4, 88}, {84, 74, 4, 86}, {88, 72, 4, 84}, {92, 74, 4, 86},
            {96, 70, 4, 86}, {100, 74, 4, 88}, {104, 77, 4, 90}, {108, 76, 4, 86},
            {112, 76, 4, 88}, {116, 73, 4, 86}, {120, 76, 4, 88}, {124, 81, 4, 92},
            // B (bars 8–15): 推高 / E♭(bII)–A–Dm
            {128, 74, 4, 90}, {132, 77, 4, 90}, {136, 81, 4, 94}, {140, 79, 4, 90},
            {144, 77, 6, 92}, {150, 74, 2, 86}, {152, 77, 4, 90}, {156, 81, 4, 94},
            {160, 79, 4, 92}, {164, 76, 4, 88}, {168, 79, 4, 92}, {172, 81, 4, 94},
            {176, 79, 6, 92}, {182, 76, 2, 86}, {184, 74, 4, 88}, {188, 76, 4, 90},
            {192, 81, 4, 94}, {196, 77, 4, 90}, {200, 74, 4, 88}, {204, 76, 4, 90},
            {208, 77, 4, 90}, {212, 76, 4, 88}, {216, 74, 4, 86}, {220, 72, 2, 84}, {222, 74, 2, 86},
            {224, 82, 4, 96}, {228, 79, 4, 92}, {232, 75, 4, 88}, {236, 79, 4, 92},
            {240, 81, 4, 94}, {244, 79, 4, 90}, {248, 76, 4, 88}, {252, 73, 4, 88},
            // Turnaround (bars 16–17): rising tension into the loop
            {256, 74, 4, 90}, {260, 76, 4, 88}, {264, 77, 4, 92}, {268, 79, 4, 92},
            {272, 81, 4, 94}, {276, 79, 4, 90}, {280, 77, 4, 88}, {284, 76, 4, 88}
        };
        count = (int)(sizeof(M) / sizeof(M[0]));
        return M;
    }

    void bossBass(int sc, int note, float amp) {
        // 低频锯齿 + 三角 + 正弦主体：脉冲、紧实、有重量
        trigger(2, sc, mtof(note), 0.34f, 0.004f, 0.11f, 0.07f,
                amp, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f);
        trigger(1, sc, mtof(note), 0.28f, 0.004f, 0.09f, 0.06f,
                amp * 0.34f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.40f);
        if (amp > 0.068f)
            trigger(0, sc, mtof(note), 0.45f, 0.004f, 0.15f, 0.12f,
                    amp * 0.78f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f);
    }

    void scheduleBoss(int s, bool apex) {
        struct BsChord { int root; int pad[3]; int ost[8]; };
        static const BsChord CH[18] = {
            {38, {50, 57, 65}, {74, 81, 86, 81, 77, 81, 76, 81}},  // 0  Dm
            {38, {50, 57, 65}, {74, 81, 86, 81, 77, 81, 76, 81}},  // 1  Dm
            {34, {46, 53, 62}, {70, 77, 82, 77, 74, 77, 72, 77}},  // 2  Bb
            {36, {48, 55, 64}, {72, 79, 84, 79, 76, 79, 74, 79}},  // 3  C
            {38, {50, 57, 65}, {74, 81, 86, 81, 77, 81, 76, 81}},  // 4  Dm
            {38, {50, 57, 65}, {74, 81, 86, 81, 77, 81, 84, 86}},  // 5  Dm (var)
            {31, {43, 50, 58}, {67, 74, 79, 74, 70, 74, 69, 74}},  // 6  Gm
            {33, {45, 52, 61}, {69, 76, 81, 76, 73, 76, 71, 76}},  // 7  A (V)
            {34, {46, 53, 62}, {70, 77, 82, 77, 74, 77, 72, 77}},  // 8  Bb (B section)
            {34, {46, 53, 62}, {70, 77, 82, 77, 74, 77, 72, 77}},  // 9  Bb
            {36, {48, 55, 64}, {72, 79, 84, 79, 76, 79, 74, 79}},  // 10 C
            {36, {48, 55, 64}, {72, 79, 84, 79, 76, 79, 74, 79}},  // 11 C
            {38, {50, 57, 65}, {74, 81, 86, 81, 77, 81, 76, 81}},  // 12 Dm
            {38, {50, 57, 65}, {74, 81, 86, 81, 77, 81, 84, 86}},  // 13 Dm (var)
            {39, {51, 58, 67}, {75, 82, 87, 82, 79, 82, 77, 82}},  // 14 Eb (bII)
            {33, {45, 52, 61}, {69, 76, 81, 76, 73, 76, 71, 76}},  // 15 A
            {38, {50, 57, 65}, {74, 81, 86, 81, 77, 81, 76, 81}},  // 16 Dm (turnaround)
            {38, {50, 57, 65}, {74, 81, 86, 81, 77, 81, 76, 81}}   // 17 Dm (walk-down bass)
        };
        int mc; const MelNote* mel = bossMelody(mc);
        const int SC = apex ? SC_BOSS_APEX : SC_BOSS;
        const int bar = s / 16;
        const int local = s % 16;
        const BsChord& ch = CH[bar];
        const float lvl = apex ? 1.0f : 0.93f;

        // ---------------- bar-start pads / choir / tension ----------------
        if (local == 0) {
            // 低合唱 3 声部
            const float cAmp = (apex ? 0.034f : 0.030f) * lvl;
            for (int i = 0; i < 3; ++i) {
                trigger(5, SC, mtof(ch.pad[i]), 2.05f, 0.22f, 0.0f, 0.35f,
                        cAmp * (i == 0 ? 1.0f : (i == 1 ? 0.90f : 0.82f)),
                        -0.4f + 0.4f * i, true, 0.0035f, 0.31f, 0.5f + i,
                        0.12f, 0.19f, i * 1.3f, 0.45f);
            }
            // 暗色锯弦
            for (int i = 0; i < 2; ++i) {
                trigger(2, SC, mtof(ch.pad[i]), 2.0f, 0.15f, 0.0f, 0.40f,
                        0.020f * lvl, i ? 0.42f : -0.42f, true, 0.0040f, 0.27f, i * 1.5f,
                        0.0f, 0.0f, 0.0f, 0.12f);
            }
            // 低音持续体
            trigger(0, SC, mtof(ch.root), 1.9f, 0.04f, 0.0f, 0.35f,
                    0.050f * lvl, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.60f);
            // B 段（以及 APEX 全程）颤音高弦：上升张力
            if ((bar >= 8 && bar <= 15) || apex) {
                trigger(2, SC, mtof(ch.pad[2] + 12), 1.9f, 0.25f, 0.0f, 0.35f,
                        (apex ? 0.016f : 0.013f) * lvl, -0.50f, true, 0.0040f, 0.33f, 0.7f,
                        0.55f, 8.5f, 1.1f, 0.22f);
                if (apex)
                    trigger(1, SC, mtof(ch.pad[1] + 12), 1.9f, 0.25f, 0.0f, 0.35f,
                            0.012f, 0.50f, true, 0.0040f, 0.29f, 2.2f, 0.45f, 7.8f, 0.4f, 0.35f);
            }
            // 段落起点的玻璃撞击 / 低频重音
            if (bar == 0 || bar == 8 || bar == 16) {
                hat(SC, 0.055f, 0.17f, 0.55f, 0.0f);
                kick(SC, 120.0f, 46.0f, 0.11f, 0.16f, 0.70f, 0.05f);
                trigger(3, SC, mtof(bar == 0 ? 86 : 81), 1.8f, 0.003f, 0.42f, 0.25f,
                        0.026f, 0.25f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.90f);
            }
        }

        // ---------------- bass ostinato ----------------
        if (bar == 17) {
            // 末小节下行：D–C–B♭–A 接回循环
            struct WStep { int step; int off; float amp; };
            static const WStep W[10] = {
                {0, 0, 0.090f}, {2, 0, 0.066f}, {3, 0, 0.036f}, {4, 12, 0.078f},
                {6, -2, 0.070f}, {8, -2, 0.082f}, {10, -5, 0.064f}, {11, -5, 0.036f},
                {12, -5, 0.074f}, {14, -7, 0.074f}
            };
            for (int k = 0; k < 10; ++k)
                if (W[k].step == local) bossBass(SC, ch.root + W[k].off, W[k].amp * lvl * (apex ? 1.08f : 1.0f));
        } else {
            static const int B_STEP[10] = {0, 2, 3, 4, 6, 8, 10, 11, 12, 14};
            static const int B_OFF[10]  = {0, 0, 0, 12, 0, 0, 0, 0, 12, 7};
            static const float B_AMP[10] = {0.090f, 0.066f, 0.036f, 0.078f, 0.062f,
                                            0.086f, 0.066f, 0.036f, 0.076f, 0.072f};
            for (int k = 0; k < 10; ++k)
                if (B_STEP[k] == local) bossBass(SC, ch.root + B_OFF[k], B_AMP[k] * lvl * (apex ? 1.08f : 1.0f));
        }
        if (apex && (local == 1 || local == 5 || local == 9 || local == 13)) {
            bossBass(SC, ch.root, 0.034f);
        }

        // ---------------- glass-bell ostinato (8ths) ----------------
        if ((local & 1) == 0) {
            const int k = local / 2;
            const int note = ch.ost[k];
            float amp = (k == 0) ? 0.044f : (k == 4 ? 0.040f : 0.032f);
            if (apex) amp *= 1.14f;
            const float pan = (k & 1) ? 0.38f : -0.38f;
            trigger(3, SC, mtof(note), 0.62f, 0.003f, 0.075f, 0.06f,
                    amp, pan, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.88f);
            if (apex && (k == 0 || k == 2 || k == 4 || k == 6))
                trigger(3, SC, mtof(note + 12), 0.55f, 0.003f, 0.065f, 0.05f,
                        amp * 0.60f, -pan, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.92f);
        }
        // 16 分钢片琴琶音：B 段叠在反拍；APEX 全程 + 高八度反拍
        if (apex) {
            const int note = ch.ost[local % 8];
            trigger(4, SC, mtof(note), 0.42f, 0.003f, 0.085f, 0.05f,
                    0.013f, (local & 1) ? 0.42f : -0.42f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.80f);
            if (local & 1)
                trigger(3, SC, mtof(note + 12), 0.40f, 0.003f, 0.075f, 0.05f,
                        0.008f, (local & 1) ? -0.5f : 0.5f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.92f);
        } else if (bar >= 8 && bar <= 15 && (local & 1)) {
            const int note = ch.ost[(local / 2) % 8];
            trigger(4, SC, mtof(note), 0.42f, 0.003f, 0.085f, 0.05f,
                    0.012f, 0.40f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.80f);
        }

        // ---------------- lead melody + mirror echoes ----------------
        const int mi = findOnset(mel, mc, s);
        if (mi >= 0) {
            const MelNote& m = mel[mi];
            const float v = m.vel / 100.0f;
            trigger(3, SC, mtof(m.note), 1.5f, 0.003f, 0.28f, 0.12f,
                    0.054f * v * lvl, -0.14f, true, 0.0012f, 0.25f, 0.3f, 0.0f, 0.0f, 0.0f, 0.88f);
            trigger(4, SC, mtof(m.note), 1.3f, 0.004f, 0.34f, 0.12f,
                    0.022f * v * lvl, 0.14f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.80f);
            if (apex)
                trigger(3, SC, mtof(m.note + 12), 1.2f, 0.003f, 0.22f, 0.10f,
                        0.026f * v * lvl, 0.30f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.92f);
        }
        {
            const int pi = findOnset(mel, mc, (s - 2 + 288) % 288);
            if (pi >= 0) {
                const MelNote& m = mel[pi];
                const float v = m.vel / 100.0f;
                trigger(4, SC, mtof(m.note), 1.2f, 0.004f, 0.34f, 0.12f,
                        0.054f * v * 0.40f * lvl, 0.46f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.72f);
            }
            if (apex) {
                const int p2 = findOnset(mel, mc, (s - 4 + 288) % 288);
                if (p2 >= 0) {
                    const MelNote& m = mel[p2];
                    const float v = m.vel / 100.0f;
                    trigger(3, SC, mtof(m.note), 1.6f, 0.004f, 0.38f, 0.15f,
                            0.050f * v * 0.18f, -0.50f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.85f);
                }
            }
        }

        // ---------------- drums ----------------
        {
            // kick: 1 & 3 重拍 + 2 的"and" + 4 的"and"；APEX 加 16 分推进
            float kAmp = 0.0f;
            if (local == 0 || local == 8) kAmp = 0.170f;
            else if (local == 6 || local == 14) kAmp = 0.105f;
            else if (apex && (local == 3 || local == 11)) kAmp = 0.080f;
            if (kAmp > 0.0f) kick(SC, 155.0f, 47.0f, kAmp * (apex ? 1.06f : 1.0f), 0.105f, 0.42f, 0.030f);

            // snare: 2 & 4 主拍；ghost 在 7/15（B 段/APEX 加 10；APEX 加 13）
            if (local == 4 || local == 12)
                snare(SC, 190.0f, (apex ? 0.105f : 0.095f), 0.085f, 0.06f, 0.34f);
            if (local == 7 || local == 15 || ((bar >= 8 || apex) && local == 10))
                snare(SC, 176.0f, 0.034f, 0.050f, 0.10f, 0.22f);
            if (apex && local == 13)
                snare(SC, 190.0f, 0.042f, 0.055f, -0.08f, 0.22f);

            // hats: 8 分；B 段/APEX 加 16 分
            if ((local & 1) == 0) {
                const bool off = (local % 4) == 2;
                const float hAmp = off ? (apex ? 0.028f : 0.024f) : (apex ? 0.018f : 0.015f);
                hat(SC, hAmp, off ? 0.030f : 0.020f, 0.11f, off ? 0.30f : -0.24f);
            } else if (apex || (bar >= 8 && bar <= 15)) {
                hat(SC, apex ? 0.012f : 0.009f, 0.016f, 0.08f, 0.20f);
            }

            // tom fills：A/B 段末与 turnaround；APEX 更密
            const bool fillBar = (bar == 7 || bar == 15 || bar == 17) || (apex && (bar == 3 || bar == 11));
            if (fillBar && local >= 12) {
                static const float TF[4] = {200.0f, 170.0f, 140.0f, 110.0f};
                static const float TA[4] = {0.062f, 0.056f, 0.068f, 0.084f};
                static const float TP[4] = {-0.35f, -0.12f, 0.12f, 0.35f};
                const int k = local - 12;
                kick(SC, TF[k], TF[k] * 0.62f, TA[k] * (apex ? 1.07f : 1.0f), 0.130f, 0.55f, 0.040f);
                (void)TP;
            }
        }

        // ---------------- turnaround rising bells (bars 16–17) ----------------
        if (bar == 17) {
            if (apex) {
                static const int RISE[8] = {81, 83, 84, 86, 88, 89, 91, 93}; // A B C D E F G A
                if (local < 8)
                    trigger(3, SC, mtof(RISE[local]), 0.70f, 0.003f, 0.10f, 0.08f,
                            0.019f, (local & 1) ? 0.38f : -0.38f, true,
                            0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.90f);
            } else if (local == 0 || local == 2 || local == 4 || local == 6) {
                static const int RISE[4] = {81, 84, 86, 88};
                trigger(3, SC, mtof(RISE[local / 2]), 0.70f, 0.003f, 0.11f, 0.08f,
                        0.015f, (local & 2) ? 0.35f : -0.35f, true,
                        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.90f);
            }
        }
    }

    // ========================================================================
    //  Scene 3 — CUTSCENE "White Line"  (60 BPM, D minor → D major, 8 bars)
    // ========================================================================
    static const MelNote* cutsceneMelody(int& count) {
        static const MelNote M[] = {
            // bar 0 (Dm add9): the EXPLORE motif returns, slow
            {0, 69, 8, 86}, {8, 74, 4, 88}, {12, 76, 2, 82}, {14, 77, 2, 86},
            // bar 1 (Bbmaj7)
            {16, 77, 4, 88}, {20, 74, 4, 84}, {24, 72, 4, 82}, {28, 74, 4, 84},
            // bar 2 (Fmaj7)
            {32, 69, 4, 84}, {36, 72, 4, 86}, {40, 76, 4, 88}, {44, 72, 4, 82},
            // bar 3 (Cadd9)
            {48, 76, 4, 86}, {52, 74, 4, 84}, {56, 72, 4, 82}, {60, 67, 4, 80},
            // bar 4 (D add9, 16 s): 大调抵达——EXPLORE motif 的 F→F# 变形 (A–D'–E'–F#')
            // 16.0 s A4 → 17.0 D5 → 17.5 E5 → 18.0 F#5：在 19 s 过场结束前完整奏出大调变形
            {64, 69, 4, 88}, {68, 74, 2, 90}, {70, 76, 2, 88}, {72, 78, 6, 94},
            // bar 5 (Bm7): 高音区苦甜延伸
            {80, 81, 4, 94}, {84, 78, 4, 90}, {88, 74, 4, 88}, {92, 78, 4, 90},
            // bar 6 (Gmaj7): 回落
            {96, 79, 6, 92}, {102, 78, 2, 88}, {104, 74, 4, 88}, {108, 71, 4, 86},
            // bar 7 (D add9): 大调琶音归家 D–F#–A–D
            {112, 74, 4, 88}, {116, 78, 4, 92}, {120, 81, 4, 94}, {124, 86, 4, 94}
        };
        count = (int)(sizeof(M) / sizeof(M[0]));
        return M;
    }

    void scheduleCutscene(int s) {
        struct CsChord { int bass; int pad[4]; int arp[4]; };
        static const CsChord CH[8] = {
            {38, {50, 57, 65, 64}, {62, 65, 69, 74}},  // 0 Dm(add9)
            {34, {46, 53, 62, 69}, {62, 65, 70, 74}},  // 1 Bbmaj7
            {41, {53, 57, 60, 64}, {60, 65, 69, 72}},  // 2 Fmaj7
            {36, {48, 55, 64, 62}, {60, 64, 67, 72}},  // 3 Cadd9
            {38, {50, 57, 66, 64}, {62, 66, 69, 74}},  // 4 D(add9): D3 A3 F#4 E4 — major arrival
            {35, {47, 54, 62, 69}, {62, 66, 69, 71}},  // 5 Bm7: B2 F#3 D4 A4
            {43, {43, 50, 59, 66}, {62, 67, 71, 74}},  // 6 Gmaj7: G2 D3 B3 F#4
            {38, {50, 57, 66, 64}, {62, 66, 69, 74}}   // 7 D(add9) home
        };
        int mc; const MelNote* mel = cutsceneMelody(mc);
        const int bar = s / 16;
        const int local = s % 16;
        const CsChord& ch = CH[bar];
        const int SC = SC_CUTSCENE;
        static const float SWELL[8] = {0.55f, 0.68f, 0.80f, 0.92f, 1.18f, 1.15f, 1.12f, 1.25f};
        const float sw = SWELL[bar];

        if (local == 0) {
            // 末小节把 pad/弦乐/合唱延长过循环点：大调解决音不提前收干，回环更连贯
            const bool lastBar = (bar == 7);
            const float padDur = lastBar ? 5.60f : 4.40f;
            const float padRel = lastBar ? 2.20f : 1.80f;
            const float strDur = lastBar ? 5.60f : 4.30f;
            const float strRel = lastBar ? 2.20f : 1.90f;
            const float chDur  = lastBar ? 5.80f : 4.80f;
            const float chRel  = lastBar ? 2.40f : 2.20f;
            // 暖 pad
            for (int i = 0; i < 4; ++i) {
                const float amp = (i == 0) ? 0.032f : (i == 1 ? 0.026f : (i == 2 ? 0.020f : 0.017f));
                const float pan = (i == 0) ? -0.16f : (i == 1 ? 0.24f : (i == 2 ? -0.34f : 0.38f));
                trigger(i < 2 ? 0 : 1, SC, mtof(ch.pad[i]), padDur, 0.95f, 0.0f, padRel,
                        amp, pan, true, 0.0013f, 0.16f, 0.5f * i, 0.0f, 0.0f, 0.0f, 0.55f);
            }
            // 低音
            trigger(0, SC, mtof(ch.bass), 4.2f, 0.16f, 0.0f, 1.40f,
                    0.064f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f);
            trigger(1, SC, mtof(ch.bass + 12), 4.0f, 0.30f, 0.0f, 1.30f,
                    0.018f, 0.06f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f);
            // 渐强弦乐（每个和弦音：锯弦 + 失谐正弦）
            for (int i = 0; i < 4; ++i) {
                const float base = (i == 0) ? 0.018f : (i == 1 ? 0.016f : (i == 2 ? 0.014f : 0.012f));
                const float atk = (bar == 7) ? 1.30f : 0.95f;
                const float pan = (i & 1) ? 0.46f : -0.46f;
                trigger(2, SC, mtof(ch.pad[i]), strDur, atk, 0.0f, strRel,
                        base * sw, pan, true, 0.0048f, 0.28f, 0.7f * i, 0.0f, 0.0f, 0.0f, 0.11f);
                trigger(0, SC, mtof(ch.pad[i]) * ((i & 1) ? 1.001f : 0.999f), strDur, atk * 1.1f, 0.0f, strRel,
                        base * sw * 0.55f, pan * 0.55f, true, 0.0015f, 0.19f, 1.2f + i, 0.0f, 0.0f, 0.0f, 0.25f);
            }
            if (bar >= 4) {
                trigger(2, SC, mtof(ch.pad[0] + 12), strDur, 1.10f, 0.0f, strRel,
                        0.009f * sw, 0.35f, true, 0.0045f, 0.30f, 1.5f, 0.0f, 0.0f, 0.0f, 0.14f);
                trigger(2, SC, mtof(ch.pad[2] + 12), strDur, 1.10f, 0.0f, strRel,
                        0.008f * sw, -0.35f, true, 0.0045f, 0.26f, 0.9f, 0.0f, 0.0f, 0.0f, 0.14f);
            }
            if (bar == 4) {
                // 16 s 大调抵达：D5 / A5 弦乐加厚，加九音 E4 已在 pad 中
                trigger(2, SC, mtof(74), strDur, 1.15f, 0.0f, strRel, 0.012f, -0.28f, true, 0.0045f, 0.26f, 1.2f, 0.0f, 0.0f, 0.0f, 0.13f);
                trigger(2, SC, mtof(81), strDur, 1.25f, 0.0f, strRel, 0.010f, 0.32f, true, 0.0045f, 0.28f, 2.2f, 0.0f, 0.0f, 0.0f, 0.13f);
            }
            if (bar == 7) {
                // 归家大调：D5 / F#5 / A5 叠加，加九音 E4 已在 pad 中
                trigger(2, SC, mtof(78), strDur, 1.40f, 0.0f, strRel, 0.011f, 0.30f, true, 0.0045f, 0.28f, 2.0f, 0.0f, 0.0f, 0.0f, 0.13f);
                trigger(2, SC, mtof(74), strDur, 1.40f, 0.0f, strRel, 0.011f, -0.30f, true, 0.0045f, 0.24f, 1.0f, 0.0f, 0.0f, 0.0f, 0.13f);
                trigger(2, SC, mtof(81), strDur - 0.1f, 1.50f, 0.0f, strRel, 0.010f, 0.12f, true, 0.0050f, 0.31f, 0.4f, 0.15f, 0.22f, 1.0f, 0.14f);
            }
            // 远处合唱（逐渐加入）
            if (bar >= 1) {
                const float cAmp = 0.011f * (0.55f + 0.08f * bar);
                trigger(5, SC, mtof(ch.pad[2] + 12), chDur, 1.70f, 0.0f, chRel,
                        cAmp, -0.50f, true, 0.0040f, 0.21f, 0.3f, 0.14f, 0.12f, 1.0f, 0.42f);
                trigger(5, SC, mtof(ch.pad[3] + 12), chDur, 1.80f, 0.0f, chRel,
                        cAmp * 0.90f, 0.50f, true, 0.0040f, 0.19f, 1.8f, 0.14f, 0.11f, 2.1f, 0.42f);
                if (bar >= 5)
                    trigger(5, SC, mtof(ch.pad[1] + 12), chDur, 1.70f, 0.0f, chRel,
                            cAmp * 0.85f, 0.0f, true, 0.0038f, 0.18f, 0.9f, 0.12f, 0.10f, 0.6f, 0.42f);
            }
            // 高音弦乐线
            static const int HIGH[8] = {0, 0, 0, 0, 78, 81, 79, 81};   // 16 s 起：F#5/A5/G5/A5
            if (HIGH[bar] > 0) {
                const float a = (bar == 7) ? 0.016f : ((bar == 4) ? 0.015f : 0.012f);
                const float hDur = (bar == 7) ? 5.40f : 4.20f;
                const float hRel = (bar == 7) ? 2.30f : 2.00f;
                trigger(2, SC, mtof(HIGH[bar]), hDur, 1.35f, 0.0f, hRel,
                        a, 0.10f, true, 0.0055f, 0.33f, 0.6f, 0.20f, 0.24f, 2.0f, 0.20f);
                if (bar == 7)
                    trigger(2, SC, mtof(86), hDur, 1.50f, 0.0f, hRel,
                            0.010f, 0.24f, true, 0.0055f, 0.30f, 1.4f, 0.20f, 0.21f, 0.3f, 0.20f);
            }
            // 轻 timpani 式低频：16 s 大调抵达与末小节归家加重，回环起拍略收
            if (bar == 0 || bar == 4 || bar == 7) {
                kick(SC, 88.0f, 46.0f, (bar == 7) ? 0.085f : (bar == 4 ? 0.078f : 0.042f), 0.55f, 2.20f, 0.10f);
            }
        }

        // 流动钢琴琶音（8 分；第 6–7 小节加 16 分填充）
        if ((local & 1) == 0 || (bar >= 6 && (local & 1) == 1)) {
            static const int PAT[8] = {0, 1, 2, 3, 2, 1, 2, 3};
            const int k = local / 2;
            int note = ch.arp[PAT[k]];
            if ((local & 1) == 1) note = ch.arp[PAT[(k + 5) & 7]] + 12;
            const float amp = ((local & 1) == 0) ? (k == 0 ? 0.020f : 0.015f) : 0.009f;
            trigger(4, SC, mtof(note), 1.4f, 0.005f, 0.38f, 0.15f,
                    amp, (k & 1) ? 0.34f : -0.34f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.72f);
        }

        // 钢琴/钢片琴主旋律 + 镜像回声（+1.0 s / +2.0 s）
        const int mi = findOnset(mel, mc, s);
        if (mi >= 0) {
            const MelNote& m = mel[mi];
            const float v = m.vel / 100.0f;
            const float pan = (m.note >= 78) ? 0.16f : -0.10f;
            trigger(4, SC, mtof(m.note), 3.2f, 0.006f, 1.05f, 0.35f,
                    0.064f * v, pan, true, 0.0008f, 0.15f, 0.3f, 0.0f, 0.0f, 0.0f, 0.80f);
            trigger(0, SC, mtof(m.note), 3.0f, 0.010f, 1.30f, 0.40f,
                    0.028f * v, pan * 0.4f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f);
        }
        {
            const int p1 = findOnset(mel, mc, (s - 4 + 128) % 128);
            if (p1 >= 0) {
                const MelNote& m = mel[p1];
                const float v = m.vel / 100.0f;
                trigger(4, SC, mtof(m.note), 2.8f, 0.008f, 1.00f, 0.40f,
                        0.064f * v * 0.44f, (m.note >= 78) ? -0.47f : 0.42f, true,
                        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.62f);
            }
            const int p2 = findOnset(mel, mc, (s - 8 + 128) % 128);
            if (p2 >= 0) {
                const MelNote& m = mel[p2];
                const float v = m.vel / 100.0f;
                trigger(3, SC, mtof(m.note), 3.6f, 0.010f, 1.25f, 0.60f,
                        0.058f * v * 0.20f, (m.note >= 78) ? 0.55f : -0.55f, true,
                        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.85f);
            }
        }

        // 玻璃微光：普通小节在 7/15；末小节在 0/4/8/12（D6–F#6–A6–D6）
        if (bar == 7) {
            if (local == 0 || local == 4 || local == 8 || local == 12) {
                static const int F[4] = {86, 90, 93, 86};
                trigger(3, SC, mtof(F[local / 4]), 4.2f, 0.012f, 1.35f, 0.70f,
                        0.018f, (local & 4) ? 0.58f : -0.58f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.92f);
            }
        } else if (local == 7 || local == 15) {
            const int note = (local == 7) ? (ch.pad[2] + 24) : (ch.pad[3] + 24);
            trigger(3, SC, mtof(note), 4.2f, 0.012f, 1.35f, 0.70f,
                    0.010f, (local & 1) ? 0.60f : -0.60f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.92f);
        }
    }

    // ========================================================================
    //  Scene 4 — AFTERGLOW "Stars, After"  (60 BPM, D major/B minor, 8 bars)
    // ========================================================================
    static const MelNote* afterglowMelody(int& count) {
        static const MelNote M[] = {
            // bar 0 (Dadd9): A4–F#5–E5
            {0, 69, 8, 86}, {8, 78, 4, 88}, {12, 76, 4, 86},
            // bar 1 (Bm7)
            {16, 74, 4, 86}, {20, 78, 4, 88}, {24, 81, 6, 90}, {30, 78, 2, 84},
            // bar 2 (Gmaj7)
            {32, 71, 4, 84}, {36, 74, 4, 86}, {40, 79, 4, 88}, {44, 78, 4, 86},
            // bar 3 (A7sus4)
            {48, 76, 6, 86}, {54, 74, 2, 82}, {56, 73, 4, 84}, {60, 76, 4, 86},
            // bar 4 (Bm7)
            {64, 74, 4, 84}, {68, 78, 6, 88}, {74, 76, 2, 82}, {76, 74, 4, 84},
            // bar 5 (Gmaj7)
            {80, 71, 4, 82}, {84, 74, 4, 84}, {88, 79, 4, 86}, {92, 81, 4, 88},
            // bar 6 (A7sus4 → A)
            {96, 69, 4, 82}, {100, 73, 4, 84}, {104, 76, 4, 86}, {108, 74, 4, 84},
            // bar 7 (Dadd9): resolve home
            {112, 74, 4, 86}, {116, 78, 4, 88}, {120, 76, 6, 86}, {126, 81, 2, 84}
        };
        count = (int)(sizeof(M) / sizeof(M[0]));
        return M;
    }

    void scheduleAfterglow(int s) {
        struct AgChord { int bass; int pad[4]; int arp[4]; int high; };
        static const AgChord CH[8] = {
            {38, {50, 57, 66, 64}, {62, 66, 69, 74}, 74},  // 0 Dadd9
            {35, {47, 54, 62, 69}, {62, 66, 69, 71}, 74},  // 1 Bm7
            {43, {43, 50, 59, 66}, {62, 67, 71, 74}, 71},  // 2 Gmaj7
            {45, {45, 52, 55, 62}, {64, 67, 69, 74}, 73},  // 3 A7sus4
            {35, {47, 54, 62, 69}, {62, 66, 69, 71}, 74},  // 4 Bm7
            {43, {43, 50, 59, 66}, {62, 67, 71, 74}, 71},  // 5 Gmaj7
            {45, {45, 52, 55, 62}, {64, 67, 69, 74}, 73},  // 6 A7sus4 → A
            {38, {50, 57, 66, 64}, {62, 66, 69, 74}, 74}   // 7 Dadd9
        };
        int mc; const MelNote* mel = afterglowMelody(mc);
        const int bar = s / 16;
        const int local = s % 16;
        const AgChord& ch = CH[bar];
        const int SC = SC_AFTERGLOW;

        if (local == 0) {
            const float padDur = (bar == 7) ? 5.40f : 4.40f;
            const float padRel = (bar == 7) ? 2.10f : 1.90f;
            const float strDur = (bar == 7) ? 5.20f : 4.30f;
            const float strRel = (bar == 7) ? 2.20f : 2.00f;
            const float chDur  = (bar == 7) ? 5.80f : 4.80f;
            const float chRel  = (bar == 7) ? 2.40f : 2.30f;
            // 暖 pad
            for (int i = 0; i < 4; ++i) {
                const float amp = (i == 0) ? 0.030f : (i == 1 ? 0.024f : (i == 2 ? 0.018f : 0.015f));
                const float pan = (i == 0) ? -0.16f : (i == 1 ? 0.24f : (i == 2 ? -0.34f : 0.38f));
                trigger(i < 2 ? 0 : 1, SC, mtof(ch.pad[i]), padDur, 1.10f, 0.0f, padRel,
                        amp, pan, true, 0.0014f, 0.15f, 0.5f * i, 0.0f, 0.0f, 0.0f, 0.55f);
            }
            // 暖弦：高音弦 + 中音弦
            trigger(2, SC, mtof(ch.high), strDur, 1.55f, 0.0f, strRel,
                    0.011f, 0.30f, true, 0.0050f, 0.24f, 0.7f, 0.0f, 0.0f, 0.0f, 0.18f);
            trigger(2, SC, mtof(ch.pad[2]), strDur, 1.45f, 0.0f, strRel,
                    0.010f, -0.35f, true, 0.0045f, 0.22f, 1.6f, 0.0f, 0.0f, 0.0f, 0.13f);
            // 低音
            trigger(0, SC, mtof(ch.bass), 4.0f, 0.18f, 0.0f, 1.30f,
                    0.056f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f);
            trigger(1, SC, mtof(ch.bass + 12), 3.8f, 0.32f, 0.0f, 1.20f,
                    0.015f, 0.07f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f);
            // 远处暖合唱
            trigger(5, SC, mtof(ch.pad[2] + 12), chDur, 2.00f, 0.0f, chRel,
                    0.009f, -0.50f, true, 0.0040f, 0.20f, 0.4f, 0.12f, 0.11f, 0.8f, 0.42f);
            trigger(5, SC, mtof(ch.pad[3] + 12), chDur, 2.10f, 0.0f, chRel,
                    0.008f, 0.50f, true, 0.0040f, 0.18f, 1.7f, 0.12f, 0.10f, 2.2f, 0.42f);
            // 极轻的暖低频（0 / 4 小节）
            if (bar == 0 || bar == 4)
                kick(SC, 82.0f, 44.0f, 0.032f, 0.50f, 2.00f, 0.10f);
            // A7sus4 → A：第 6 小节后半加 C#4，柔和解决到 D
            if (bar == 6)
                trigger(1, SC, mtof(61), 2.4f, 0.60f, 0.0f, 1.20f,
                        0.012f, 0.15f, true, 0.0012f, 0.16f, 0.5f, 0.0f, 0.0f, 0.0f, 0.50f);
        }
        if (local == 8) {
            trigger(0, SC, mtof(ch.bass), 2.0f, 0.08f, 0.0f, 0.80f,
                    0.030f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f);
        }

        // 极轻拨弦/钢片琴琶音（8 分）
        if ((local & 1) == 0) {
            static const int PAT[8] = {0, 1, 2, 3, 2, 1, 2, 3};
            const int k = local / 2;
            const int note = ch.arp[PAT[k]];
            const float amp = (k == 0) ? 0.013f : 0.010f;
            trigger(4, SC, mtof(note), 1.6f, 0.005f, 0.55f, 0.20f,
                    amp, (k & 1) ? 0.34f : -0.34f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.75f);
        }

        // 稀疏钢琴主旋律 + 镜像回声（+1.5 s / +3.0 s）
        const int mi = findOnset(mel, mc, s);
        if (mi >= 0) {
            const MelNote& m = mel[mi];
            const float v = m.vel / 100.0f;
            trigger(4, SC, mtof(m.note), 3.0f, 0.007f, 1.15f, 0.40f,
                    0.054f * v, 0.06f, true, 0.0008f, 0.14f, 0.2f, 0.0f, 0.0f, 0.0f, 0.80f);
            trigger(0, SC, mtof(m.note), 2.8f, 0.012f, 1.35f, 0.45f,
                    0.022f * v, -0.05f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f);
        }
        {
            const int p1 = findOnset(mel, mc, (s - 6 + 128) % 128);
            if (p1 >= 0) {
                const MelNote& m = mel[p1];
                const float v = m.vel / 100.0f;
                trigger(4, SC, mtof(m.note), 2.6f, 0.008f, 1.05f, 0.40f,
                        0.048f * v * 0.32f, 0.46f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.65f);
            }
            const int p2 = findOnset(mel, mc, (s - 12 + 128) % 128);
            if (p2 >= 0) {
                const MelNote& m = mel[p2];
                const float v = m.vel / 100.0f;
                trigger(3, SC, mtof(m.note), 3.6f, 0.012f, 1.25f, 0.60f,
                        0.048f * v * 0.14f, -0.55f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.85f);
            }
        }

        // 稀疏玻璃泛音
        if ((bar == 0 && local == 11) || (bar == 2 && local == 6) || (bar == 4 && local == 10)
            || (bar == 6 && local == 14) || (bar == 7 && local == 4)) {
            const int note = (bar == 4) ? 90 : (bar == 6 ? 93 : 86);
            trigger(3, SC, mtof(note), 4.2f, 0.014f, 1.30f, 0.70f,
                    0.010f, (local & 1) ? 0.58f : -0.58f, true, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.92f);
        }
    }
};
