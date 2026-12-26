#pragma once

#include <atomic>

#include "player.h"
#include "types.h"
#include "ch2/ch2_cutscene_audio.h"
#include "ch3/ch3_audio.h"


// ============== AudioEngine 类 ==============
class AudioEngine {
    // 仅 tests/audio_sfx_variation.cpp 的离线探针（不依赖真实音频设备）需要访问内部状态；
    // 游戏逻辑不接触它，正常构建行为不受影响。
    friend struct AudioSfxTestAccess;

    // 注意：MUSIC_CH1..MUSIC_BOSS 的枚举值被 runSynthesisSelfTest 的 mode 巡检依赖，
    // 新风格一律追加在末尾（MUSIC_CH3）。
    enum MusicMode { MUSIC_SILENT, MUSIC_CH1, MUSIC_CH2, MUSIC_BOSS, MUSIC_TITLE, MUSIC_UPGRADE, MUSIC_CUTSCENE, MUSIC_CH3 };

    SDL_AudioDeviceID audioDev;
    std::atomic<int> bgmVolume, sfxVolume, eqLow, eqMid, eqHigh;
    std::atomic<bool> bossMusicOn, ch2Bgm, bgmOff, startBgm, upgradeMusicOn;
    std::atomic<int> musicIntensity;
    // 第二章结尾过场：8 场景循环配乐（独立采样时钟）+ 环境床；一次性音效由过场帧触发
    Ch2CutsceneAudio cutAudio;
    std::atomic<bool> cutsceneMusicOn;
    std::atomic<int> cutsceneScene;
    // 第三章镜宫：5 场景无缝循环配乐（独立采样时钟，复用 cutL/cutR 立体声总线）
    Ch3Music ch3Audio;
    std::atomic<bool> ch3Bgm;
    std::atomic<int> ch3Scene;
    std::vector<float> monoMix;     // 内部单声道混音总线（其余系统都是 mono）
    std::vector<float> cutL, cutR;  // 过场 BGM 的立体声总线
    std::vector<ActiveSound> activeSnd;
    // 延迟音效队列（fanfare / 序列音）：playEvents 在主线程入队，audioCB 到点转入 activeSnd。
    struct PendingSfx {
        int delaySamples;
        float freq, sweepEnd;
        int durMs;
        float vol;
        int type, band;
    };
    std::vector<PendingSfx> pendingSnd;

    // Demo-style step sequencer voices.  Music is generated inside the audio
    // callback, so these are not game state and are intentionally not saved.
    struct MusicVoice {
        bool active = false;
        int wave;          // 0 sine, 1 triangle, 2 square, 3 saw, 4 filtered noise
        float phase, f0, f1;
        float t, dur, attack, decay, release, gain;
        float lpf, lpCoeff;
    };
    static const int MUSIC_VOICES = 24;
    MusicVoice musicVoices[MUSIC_VOICES];
    int lastSeqStep;
    int teletypeIndex;
    int sphereTickIndex;
    int shardIndex;
    int ch3PrismTickIndex;   // 2 秒棱镜充能的上升 tick 阶梯
    int ch3DarkTalkIndex;    // 暗布丽莎语音 blip 的音高轮换

    // ==================== 确定性 SFX 参数变体（A2） ====================
    // 纯合成器"多 take" = 确定性参数变体：主线程私有计数器 + 确定性 hash；
    // 不读 noiseState、不用 rand()、不入档、不改任何公开 snd* 签名。
    // 白名单（只作用于 gameplay 快速重复音）：
    //   sndShoot / sndEnemyShoot / sndHit / sndBossHit / sndCrystalLocked /
    //   sndPrismImpact / sndPrismChain / sndLockBreak / sndPhotonArrive /
    //   sndCrystalHit（后两者保留既有音高语义，只叠 ±0.3 半音微差）
    // 明确排除全部过场用到的 snd*：sndExplosionSmall / sndCutsceneBlast /
    //   sndDebrisRumble / sndMetalGroan / sndGlassBlowout / sndDebrisRain /
    //   sndDebrisLand / sndSystemTalk / sndSignalLock / sndCommsBeam / sndBell /
    //   sndGravityBirth / sndGravityPulse / sndGravityStrain / sndGravityRiser /
    //   sndAlarmPulse / sndHullCrack / sndThrusterBurst / sndWingmanLock /
    //   sndFireCrackle / sndHeartbeat / sndBlackHoleCollapse / sndImplosion /
    //   sndMagLock / sndTransitionSwell
    // → renderCutsceneToWav() 走自己的参数镜像 + pushSfxNoLock，不经过本机制，
    //   --cutscene-audio WAV 保持逐字节一致。
    // 变体幅度：音高 ±0.5 半音（≈±2.93%）、音量 ±1.5 dB。
    // 3 个 take 轮转（take0/1/2）：基准音高 −0.5 / 0 / +0.5 半音，基准音量 −1.5 / 0 / −0.5 dB，
    // 再叠 ≤0.1 半音 / ≤0.3 dB 的确定性 hash 微扰（始终不越过 ±0.5 半音 / ±1.5 dB）。
    // take 序号按每类 SFX 的调用顺序轮转：连续 3 次调用必落在 3 个不同 take 上
    // （如 Ch2 三炮同帧 3 次 → 低/中/高三档，避免同参数同相叠峰）；连续两次参数必不相同。
    // sndPhotonArrive / sndCrystalHit 只做 ±0.3 半音、±1.0 dB 微差（保留既有音高语义）。
    enum SfxVarId {
        SVAR_SHOOT = 0,
        SVAR_ENEMY_SHOOT,
        SVAR_HIT,
        SVAR_BOSS_HIT,
        SVAR_CRYSTAL_LOCKED,
        SVAR_PRISM_IMPACT,
        SVAR_PRISM_CHAIN,
        SVAR_LOCK_BREAK,
        SVAR_PHOTON_ARRIVE,
        SVAR_CRYSTAL_HIT,
        SVAR_COUNT
    };
    static const int SFX_VAR_TAKES = 3;
    uint32_t sfxVarCounter = 0;                      // 全局调用序号（hash 种子；仅主线程递增）
    uint32_t sfxVarSeq[SVAR_COUNT] = {};             // 每类 SFX 的 take 轮转序号
    float sfxVarLastPitch[SVAR_COUNT] = {};          // 上次音高偏移（半音）；连续去重
    float sfxVarLastVol[SVAR_COUNT] = {};            // 上次音量偏移（dB）；连续去重

    // ==================== 对白 ducking 平滑（A1 voice 部分） ====================
    // 旧实现：audioCB 每块用 voiceClips.empty() 直接选 0.38 / 1.0（硬切、块量化）。
    // 新实现：逐采样一阶包络 duckEnv（attack 时间常数 10 ms；release 90% 恢复 ≈380 ms），
    // 与可选事件 duck（duckBgm 接口，默认不动）相乘后统一作用于 mono / cutscene / Ch3 BGM；
    // 只乘 BGM 总线，不碰玩家音量滑块、SFX 与 voice 本身。
    float duckEnv = 1.0f;                            // voice duck 包络（1.0 ↔ 0.38）
    float eventDuckEnv = 1.0f;                       // 事件 duck 包络（默认 1.0）
    float eventDuckDepth = 1.0f;                     // 事件 duck 目标（0..1，如 0.62 = −4.2 dB）
    int eventDuckHoldSamples = 0;                    // 事件 duck 剩余保持采样
    float eventDuckReleaseAlpha = 0.0f;              // 事件 duck release 系数（由 releaseMs 决定）
    std::vector<float> bgmDuckFrames;                // 每帧 BGM duck 系数（3 条 BGM 总线共用）

    // 供离线测试（tests/audio_sfx_variation.cpp）绕过音频设备直接驱动合成器；
    // 正常游戏恒为 false，playSound/playEvents 行为不变。
    bool offlineRenderMode = false;

    // Voice channel (narration / dialogue WAV clips, normalized mono 44.1k)
    struct VoiceClip {
        std::vector<float> samples;
        Uint32 pos;
        bool active;
    };
    std::vector<VoiceClip> voiceClips;
    float voiceGain;

    // BGM state
    int currentMusicMode;
    float musicGain;
    float bgmPhase, bgmPulsePhase, bgmHarmonyPhase, bgmDrumPhase;
    float bgmPadPhase0, bgmPadPhase1, bgmPadPhase2;
    float bgmArpPhase, bgmSubPhase, bgmBellPhase;
    int bgmStepCounter, bgmNoteIndex;
    float bgmNoteFreq;
    int bgmNoteLen;
    uint32_t noiseState;

    // Ch2 BGM bass melody state
    int ch2BassIdx, ch2BassLen;
    float ch2BassFreq, ch2BassPhase;

    static const float BGM_MELODY[32];
    static const int BGM_NOTE_DUR[32];
    static const float BOSS_MELODY[16];
    static const int BOSS_DUR[16];
    static const float CH2_MELODY[126];
    static const int CH2_MEL_DUR[126];
    static const float CH2_BASS[64];
    static const int CH2_BASS_DUR[64];

    static void sdlAudioCB(void* userdata, Uint8* stream, int len) {
        ((AudioEngine*)userdata)->audioCB(stream, len);
    }

    static float advancePhase(float& phase, float freq) {
        phase += freq / 44100.0f;
        if (phase >= 1.0f) phase -= 1.0f;
        return sinf(phase * 2.0f * (float)M_PI);
    }

    static float midiHz(int note) {
        return 440.0f * std::pow(2.0f, (note - 69) / 12.0f);
    }

    // 轻量多波形振荡器：0=正弦 1=三角 2=锯齿 3=窄脉冲。
    static float advanceWave(float& phase, float freq, int wave) {
        phase += freq / 44100.0f;
        if (phase >= 1.0f) phase -= 1.0f;
        switch (wave) {
            case 1: return 1.0f - 4.0f * std::fabs(phase - 0.5f);
            case 2: return 2.0f * phase - 1.0f;
            case 3: return phase < 0.20f ? 1.0f : -1.0f;
            default: return sinf(phase * 2.0f * (float)M_PI);
        }
    }

    float noiseSample() {
        noiseState ^= noiseState << 13;
        noiseState ^= noiseState >> 17;
        noiseState ^= noiseState << 5;
        return ((noiseState & 0xFFFFu) / 32767.5f) - 1.0f;
    }

    void triggerMusicVoice(int wave, float f0, float f1, float dur,
                           float attack, float decay, float release, float gain,
                           float delay = 0.0f, float lp = 0.5f) {
        int idx = -1;
        for (int i = 0; i < MUSIC_VOICES; ++i)
            if (!musicVoices[i].active) { idx = i; break; }
        if (idx < 0) {
            // 优先换掉最轻、剩余时间最短的音符，保住 bass / pad。
            float best = 1e30f;
            for (int i = 0; i < MUSIC_VOICES; ++i) {
                const MusicVoice& v = musicVoices[i];
                float rem = v.t - v.dur;
                if (rem < 0.0f) rem = 0.0f;
                float score = v.gain + rem * 0.03f;
                if (score < best) { best = score; idx = i; }
            }
        }
        if (idx < 0) return;
        MusicVoice& v = musicVoices[idx];
        v.active = true;
        v.wave = wave;
        v.phase = 0.0f;
        v.f0 = f0; v.f1 = f1;
        v.dur = dur;
        v.attack = attack < 0.001f ? 0.001f : attack;
        v.decay = decay < 0.002f ? 0.002f : decay;
        v.release = release < 0.002f ? 0.002f : release;
        v.gain = gain;
        v.t = -delay;
        v.lpf = 0.0f;
        v.lpCoeff = lp;
        if (v.lpCoeff < 0.01f) v.lpCoeff = 0.01f;
        if (v.lpCoeff > 0.95f) v.lpCoeff = 0.95f;
    }

    float renderMusicVoices() {
        float mix = 0.0f;
        for (int i = 0; i < MUSIC_VOICES; ++i) {
            MusicVoice& v = musicVoices[i];
            if (!v.active) continue;
            v.t += 1.0f / 44100.0f;
            if (v.t < 0.0f) continue;
            float env;
            if (v.t < v.attack) env = v.t / v.attack;
            else env = std::exp(-(v.t - v.attack) / v.decay);
            if (v.t > v.dur) {
                env *= std::exp(-(v.t - v.dur) / v.release);
                if (v.t > v.dur + v.release * 7.0f) { v.active = false; continue; }
            }
            if (env < 0.0004f && v.t > v.attack) { v.active = false; continue; }

            float u = v.t / (v.dur > 0.001f ? v.dur : 0.001f);
            if (u < 0.0f) u = 0.0f;
            if (u > 1.0f) u = 1.0f;
            float freq = v.f0 + (v.f1 - v.f0) * u;
            float smp = 0.0f;
            if (v.wave == 4) {
                noiseState ^= noiseState << 13;
                noiseState ^= noiseState >> 17;
                noiseState ^= noiseState << 5;
                float n = (float)(noiseState & 0xFFFFu) / 32768.0f - 1.0f;
                v.lpf += (n - v.lpf) * v.lpCoeff;
                smp = v.lpf;
            } else {
                v.phase += freq / 44100.0f;
                if (v.phase >= 1.0f) v.phase -= std::floor(v.phase);
                float p = v.phase;
                switch (v.wave) {
                    case 0: smp = std::sin(p * 2.0f * (float)M_PI); break;
                    case 1: smp = 1.0f - 4.0f * std::fabs(p - 0.5f); break;
                    case 2: smp = p < 0.5f ? 1.0f : -1.0f; break;
                    default: smp = 2.0f * p - 1.0f; break;
                }
            }
            mix += smp * env * v.gain;
        }
        return mix;
    }

    // Ported from the First Flight demo sequencer: 92 BPM CH1 and 132 BPM boss.
    void scheduleDemoStep(int seqStep, bool boss, int layer) {
        int step = seqStep & 63;
        int bar = step / 16;
        int local = step % 16;

        if (!boss) {
            static const int BASS[4] = {38, 34, 41, 45};
            static const int ARP[4][4] = {{62, 65, 69, 74}, {58, 62, 65, 70},
                                          {65, 69, 72, 77}, {57, 60, 64, 69}};
            static const int ARPPAT[16] = {0, 1, 2, 3, 1, 2, 3, 2,
                                           0, 2, 1, 3, 2, 1, 0, 1};
            static const int MEL[4] = {0, 0, 81, 77};
            if (local == 0) {
                for (int i = 0; i < 3; ++i) {
                    float f = midiHz(ARP[bar][i]);
                    triggerMusicVoice(0, f, f, 3.2f, 0.75f, 3.5f, 0.4f, 0.014f);
                }
            }
            if (local % 4 == 0)
                triggerMusicVoice(0, midiHz(BASS[bar]), midiHz(BASS[bar]),
                                  0.40f, 0.006f, 0.18f, 0.12f, 0.105f);
            if (local == 6 || local == 14)
                triggerMusicVoice(0, midiHz(BASS[bar] + 7), midiHz(BASS[bar] + 7),
                                  0.25f, 0.006f, 0.12f, 0.10f, 0.045f);
            {
                int note = ARP[bar][ARPPAT[local]];
                triggerMusicVoice(1, midiHz(note), midiHz(note),
                                  0.24f, 0.004f, 0.10f, 0.08f, 0.030f);
                if (local == 8)
                    triggerMusicVoice(1, midiHz(note + 12), midiHz(note + 12),
                                      0.30f, 0.004f, 0.12f, 0.10f, 0.013f);
            }
            if (local == 8 && MEL[bar] > 0) {
                triggerMusicVoice(1, midiHz(MEL[bar]), midiHz(MEL[bar]),
                                  0.55f, 0.01f, 0.25f, 0.25f, 0.028f);
                triggerMusicVoice(1, midiHz(MEL[bar]), midiHz(MEL[bar]),
                                  0.55f, 0.01f, 0.25f, 0.25f, 0.012f, 0.38f);
            }
            if (layer >= 1) {
                if (local == 0 || local == 8)
                    triggerMusicVoice(0, 105.0f, 44.0f, 0.13f, 0.002f, 0.05f, 0.08f, 0.075f);
                if (local % 8 == 4)
                    triggerMusicVoice(1, midiHz(ARP[bar][2] + 12), midiHz(ARP[bar][2] + 12),
                                      0.12f, 0.004f, 0.05f, 0.06f, 0.010f);
            }
            if (layer >= 2) {
                if (local % 2 == 1)
                    triggerMusicVoice(4, 6000.0f, 6000.0f, 0.025f,
                                      0.001f, 0.010f, 0.01f, 0.010f, 0.0f, 0.80f);
                if (local == 4 || local == 12)
                    triggerMusicVoice(1, midiHz(ARP[bar][3] + 12), midiHz(ARP[bar][3] + 12),
                                      0.10f, 0.004f, 0.04f, 0.05f, 0.008f);
            }
        } else {
            static const int OST[16] = {38, 38, 39, 38, 41, 39, 38, 36,
                                        38, 38, 39, 38, 41, 43, 44, 41};
            static const int STAB[4][3] = {{50, 53, 57}, {46, 50, 53},
                                           {44, 47, 50}, {50, 53, 58}};
            static const int HIGH[8] = {74, 73, 74, 77, 76, 74, 70, 69};
            triggerMusicVoice(3, midiHz(OST[local]), midiHz(OST[local]),
                              0.115f, 0.002f, 0.05f, 0.05f, 0.055f);
            if (local == 0) {
                triggerMusicVoice(0, midiHz(50), midiHz(50), 3.4f, 0.5f, 3.5f, 0.4f, 0.020f);
                triggerMusicVoice(0, midiHz(53), midiHz(53), 3.4f, 0.5f, 3.5f, 0.4f, 0.014f);
                triggerMusicVoice(0, midiHz(57), midiHz(57), 3.4f, 0.5f, 3.5f, 0.4f, 0.011f);
            }
            if (local == 2 || local == 10 || (layer >= 2 && (local == 6 || local == 14))) {
                for (int i = 0; i < 3; ++i)
                    triggerMusicVoice(3, midiHz(STAB[bar][i]), midiHz(STAB[bar][i]),
                                      0.13f, 0.003f, 0.05f, 0.06f, 0.017f);
            }
            if (local % 2 == 0)
                triggerMusicVoice(1, midiHz(HIGH[(step / 2) % 8]), midiHz(HIGH[(step / 2) % 8]),
                                  0.14f, 0.004f, 0.06f, 0.06f, 0.020f);
            if (local == 0 || local == 4 || local == 8 || local == 12 ||
                (layer >= 2 && (local == 6 || local == 14)))
                triggerMusicVoice(0, 120.0f, 44.0f, 0.14f, 0.002f, 0.055f, 0.08f, 0.085f);
            if (local == 4 || local == 12)
                triggerMusicVoice(4, 2400.0f, 1200.0f, 0.10f,
                                  0.002f, 0.04f, 0.05f, 0.025f, 0.0f, 0.50f);
            if (layer >= 2 && local % 4 == 2) {
                triggerMusicVoice(1, midiHz(69), midiHz(69), 0.075f,
                                  0.003f, 0.03f, 0.05f, 0.008f);
                triggerMusicVoice(4, 5000.0f, 5000.0f, 0.02f,
                                  0.001f, 0.008f, 0.01f, 0.007f, 0.0f, 0.85f);
            }
        }
    }

    float renderDemoMusic(bool boss, int intensity) {
        double bpm = boss ? 132.0 : 92.0;
        double samplesPerStep = 44100.0 * 60.0 / (bpm * 4.0);
        int seqStep = (int)(bgmStepCounter / samplesPerStep);
        if (seqStep != lastSeqStep) {
            lastSeqStep = seqStep;
            scheduleDemoStep(seqStep, boss, intensity);
        }
        float mix = renderMusicVoices();
        bgmStepCounter++;
        // demo 的原始 voice gain 以 64 声部混音器为基准；这里补偿到当前主总线，
        // 让玩家打开游戏时能明确听到 demo 的旋律层次，同时留足 SFX 动态余量。
        return mix * 1.8f;
    }

    void resetMusicState(int mode) {
        currentMusicMode = mode;
        bgmPhase = bgmPulsePhase = bgmHarmonyPhase = bgmDrumPhase = 0.0f;
        bgmPadPhase0 = bgmPadPhase1 = bgmPadPhase2 = 0.0f;
        bgmArpPhase = bgmSubPhase = bgmBellPhase = 0.0f;
        bgmStepCounter = 0;
        bgmNoteIndex = -1;
        bgmNoteFreq = 0.0f;
        bgmNoteLen = 0;
        ch2BassIdx = -1;
        ch2BassLen = 0;
        ch2BassFreq = 0.0f;
        ch2BassPhase = 0.0f;
        for (int i = 0; i < MUSIC_VOICES; ++i) musicVoices[i].active = false;
        lastSeqStep = -1;
    }

    // NightElf 升级主题：C# 大调，16 个 0.30s 步进 ≈ 4.8s。
    // 低音推进 + 三角波和声 + 高音琶音 + 终段五音上行，做成“获得新装备”的短促 fanfare。
    void scheduleUpgradeStep(int step) {
        if (step < 0 || step >= 16) return;
        static const int MEL[16] = {
            73, 77, 80, 85, 83, 80, 77, 80,
            85, 87, 85, 80, 77, 75, 77, 80
        };
        static const int CHORD[4][3] = {
            {49, 53, 56}, {45, 49, 52}, {42, 46, 49}, {44, 48, 51}
        };
        int note = MEL[step];
        triggerMusicVoice(0, midiHz(note), midiHz(note), 0.34f,
                          0.004f, 0.19f, 0.17f, 0.034f);
        triggerMusicVoice(1, midiHz(note - 12), midiHz(note - 12), 0.28f,
                          0.003f, 0.16f, 0.15f, 0.020f);
        if (step % 2 == 0) {
            int arp = CHORD[(step / 4) % 4][(step / 2) % 3] + 24;
            triggerMusicVoice(2, midiHz(arp), midiHz(arp), 0.10f,
                              0.002f, 0.05f, 0.06f, 0.012f);
        }
        if (step == 0 || step == 4 || step == 8 || step == 12) {
            const int* chord = CHORD[(step / 4) % 4];
            for (int i = 0; i < 3; ++i) {
                triggerMusicVoice(1, midiHz(chord[i]), midiHz(chord[i]), 1.10f,
                                  0.020f, 0.55f, 0.50f, 0.024f);
                triggerMusicVoice(0, midiHz(chord[i] + 12), midiHz(chord[i] + 12), 0.90f,
                                  0.030f, 0.60f, 0.45f, 0.010f);
            }
            triggerMusicVoice(0, midiHz(chord[0] - 12), midiHz(chord[0] - 12), 0.55f,
                              0.002f, 0.30f, 0.25f, 0.045f);
        }
        if (step == 0 || step == 8 || step == 12) {
            triggerMusicVoice(4, 2200.0f, 440.0f, 0.28f,
                              0.001f, 0.10f, 0.18f, 0.035f, 0.0f, 0.55f);
            triggerMusicVoice(0, 96.0f, 54.0f, 0.38f,
                              0.002f, 0.16f, 0.30f, 0.065f);
        }
        if (step == 12) {
            static const int FINAL[5] = {85, 89, 92, 97, 101};
            for (int i = 0; i < 5; ++i)
                triggerMusicVoice(1, midiHz(FINAL[i]), midiHz(FINAL[i]), 1.50f,
                                  0.010f, 0.90f, 0.75f, 0.018f, i * 0.06f);
        }
    }

    float renderUpgradeMusic() {
        const int stepSamples = 13230;   // ≈0.30s per step @44.1kHz
        int seqStep = bgmStepCounter / stepSamples;
        if (seqStep != lastSeqStep) {
            lastSeqStep = seqStep;
            scheduleUpgradeStep(seqStep);
        }
        float mix = renderMusicVoices();
        bgmStepCounter++;
        if (seqStep > 16) return 0.0f;
        return mix * 1.55f;
    }

    float renderMusicSample(int mode, int intensity) {
        if (mode == MUSIC_UPGRADE) return renderUpgradeMusic();

        // ---------------- Title: slow, spacious moonwell terminal ----------------
        if (mode == MUSIC_TITLE) {
            static const float ROOT[4]  = {110.00f, 98.00f, 130.81f, 87.31f};
            static const float THIRD[4] = {130.81f, 116.54f, 164.81f, 110.00f};
            static const float FIFTH[4] = {164.81f, 146.83f, 196.00f, 130.81f};
            static const float BELL[8]  = {440.00f, 523.25f, 659.25f, 392.00f,
                                           493.88f, 587.33f, 698.46f, 440.00f};
            int chordIdx = (bgmStepCounter / (44100 * 4)) % 4;
            int local = bgmStepCounter % (44100 * 4);
            float ct = (float)local / (44100.0f * 4.0f);
            float fade = ct < 0.10f ? ct / 0.10f : (ct > 0.86f ? (1.0f - ct) / 0.14f : 1.0f);
            float drift = 0.82f + 0.18f * sinf(bgmStepCounter * 0.00033f);
            float pad = advanceWave(bgmPadPhase0, ROOT[chordIdx], 0) * 0.020f;
            pad += advanceWave(bgmPadPhase1, THIRD[chordIdx], 1) * 0.010f;
            pad += advanceWave(bgmPadPhase2, FIFTH[chordIdx], 0) * 0.008f;
            int subBeat = bgmStepCounter % 88200;
            float subEnv = subBeat < 14000 ? std::pow(1.0f - subBeat / 14000.0f, 2.0f) : 0.0f;
            float sub = advancePhase(bgmSubPhase, ROOT[chordIdx] * 0.5f) * subEnv * 0.014f;
            int bellIdx = (bgmStepCounter / 44100) % 8;
            int bellLocal = bgmStepCounter % 44100;
            float bellEnv = bellLocal < 26000 ? std::pow(1.0f - bellLocal / 26000.0f, 2.6f) : 0.0f;
            float bell = advancePhase(bgmBellPhase, BELL[bellIdx]) * bellEnv * 0.018f;
            bgmStepCounter++;
            return (pad + sub + bell) * fade * drift;
        }

        // ---------------- Chapter 2: ambient arpeggio / deep-space pad ----------------
        if (mode == MUSIC_CH2) {
            const int tick = 700;
            if (bgmNoteLen <= 0) {
                bgmNoteIndex = (bgmNoteIndex + 1) % 126;
                bgmNoteLen = CH2_MEL_DUR[bgmNoteIndex] * tick;
                bgmNoteFreq = CH2_MELODY[bgmNoteIndex];
            }
            bgmNoteLen--;
            float total = (float)(CH2_MEL_DUR[bgmNoteIndex] * tick);
            float t = (float)bgmNoteLen / total;
            float env = t < 0.10f ? t / 0.10f : (t > 0.82f ? (1.0f - t) / 0.18f : 0.82f);
            float melody = advancePhase(bgmPhase, bgmNoteFreq) * env * 0.038f;

            if (ch2BassLen <= 0) {
                ch2BassIdx = (ch2BassIdx + 1) % 64;
                ch2BassLen = CH2_BASS_DUR[ch2BassIdx] * tick;
                ch2BassFreq = CH2_BASS[ch2BassIdx];
            }
            ch2BassLen--;
            float bassTotal = (float)(CH2_BASS_DUR[ch2BassIdx] * tick);
            float bassT = (float)ch2BassLen / bassTotal;
            float bassEnv = bassT < 0.08f ? bassT / 0.08f
                : (bassT > 0.78f ? 0.35f + 0.65f * (1.0f - bassT) / 0.22f : 0.82f);
            float bass = advanceWave(ch2BassPhase, ch2BassFreq, 1) * bassEnv * 0.046f;

            // 固定音高的冷色 pad，随低音呼吸；不改变 32 秒旋律本身。
            static const float PAD[4] = {277.18f, 311.13f, 349.23f, 415.30f};
            float padEnv = 0.70f + 0.30f * sinf(bgmStepCounter * 0.000095f);
            float pad = advancePhase(bgmPadPhase0, PAD[0]) * 0.0060f;
            pad += advancePhase(bgmPadPhase1, PAD[2]) * 0.0045f;
            pad += advanceWave(bgmPadPhase2, 69.0f, 2) * 0.0038f;
            pad *= padEnv;

            float shimmer = 0.0f, drive = 0.0f, tickNoise = 0.0f;
            if (intensity > 0 && bgmNoteFreq > 0.0f) {
                shimmer = advanceWave(bgmHarmonyPhase, bgmNoteFreq * 2.0f, 1) * env * 0.010f * intensity;
                int arpBeat = bgmStepCounter % 7350;
                float arpEnv = arpBeat < 2000 ? std::pow(1.0f - arpBeat / 2000.0f, 2.0f) : 0.0f;
                static const float ARP[4] = {554.37f, 698.46f, 830.61f, 622.25f};
                shimmer += advancePhase(bgmArpPhase, ARP[(bgmStepCounter / 7350) % 4]) * arpEnv * 0.009f;
            }
            if (intensity > 1) {
                int beat = bgmStepCounter % 22050;
                float beatEnv = beat < 2600 ? 1.0f - beat / 2600.0f : 0.0f;
                drive = advancePhase(bgmDrumPhase, 48.0f + 48.0f * beatEnv) * beatEnv * 0.027f;
                int tickBeat = bgmStepCounter % 5512;
                if (tickBeat < 700) tickNoise = noiseSample() * (1.0f - tickBeat / 700.0f) * 0.0055f;
            }
            bgmStepCounter++;
            return melody + bass + pad + shimmer + drive + tickNoise;
        }

        // ---------------- Chapter 1 / Boss: First Flight demo sequencer ----------------
        // 1:1 移植 demo 的 92 BPM CH1 / 132 BPM Boss 乐句，不改旋律与和声进行。
        return renderDemoMusic(mode == MUSIC_BOSS, intensity);
    }

    // ---- 确定性 SFX 变体：hash / take 计算（仅主线程；不触碰 noiseState / rand）----
    static uint32_t sfxMix32(uint32_t x) {
        x ^= x >> 16; x *= 0x7feb352dU;
        x ^= x >> 15; x *= 0x846ca68bU;
        x ^= x >> 16;
        return x;
    }
    struct SfxVariant {
        float pitchSemis;   // 音高偏移（半音），|·| ≤ 0.5
        float volDb;        // 音量偏移（dB），|·| ≤ 1.5
    };
    SfxVariant nextSfxVariant(int id) {
        const uint32_t n = sfxVarCounter++;
        uint32_t h = sfxMix32(n * 0x9E3779B9u ^ ((uint32_t)id + 1u) * 0x85EBCA6Bu);
        h = sfxMix32(h + 0x7F4A7C15u);
        const float u1 = (float)(h & 0xFFFFu) / 65535.0f;
        const float u2 = (float)((h >> 16) & 0xFFFFu) / 65535.0f;
        float pitch = 0.0f, vol = 0.0f;
        if (id == SVAR_PHOTON_ARRIVE || id == SVAR_CRYSTAL_HIT) {
            // 音高语义已由调用参数承载（photon 左右管线 2 音高；crystal step 20 级爬升），
            // 这里只叠 ±0.3 半音 / ±1.0 dB 微差，保持 20 级爬升与双管音高清晰可辨。
            pitch = (u1 * 2.0f - 1.0f) * 0.30f;
            vol = (u2 * 2.0f - 1.0f) * 1.00f;
        } else {
            const int slot = (int)(sfxVarSeq[id] % (uint32_t)SFX_VAR_TAKES);
            if (slot == 0) {            // 音高 [-0.5, -0.4] 半音；音量 [-1.5, -1.2] dB
                pitch = -0.5f + 0.10f * u1;
                vol = -1.5f + 0.30f * u2;
            } else if (slot == 2) {     // 音高 [+0.4, +0.5] 半音；音量 [-0.8, -0.2] dB
                pitch = 0.5f - 0.10f * u1;
                vol = -0.5f + 0.30f * (u2 * 2.0f - 1.0f);
            } else {                    // 音高 [-0.1, +0.1] 半音；音量 [-0.3, +0.3] dB
                pitch = 0.20f * (u1 - 0.5f);
                vol = 0.60f * (u2 - 0.5f);
            }
        }
        // 连续两次参数不得全同：轮转本身已保证不同；这里兜底 photon/crystal 的 hash 撞车。
        if (pitch == sfxVarLastPitch[id] && vol == sfxVarLastVol[id]) {
            const bool microOnly = (id == SVAR_PHOTON_ARRIVE || id == SVAR_CRYSTAL_HIT);
            const float pLim = microOnly ? 0.30f : 0.50f;
            const float vLim = microOnly ? 1.00f : 1.50f;
            pitch += (pitch >= 0.0f) ? -0.137f : 0.137f;
            vol += (vol > 0.0f) ? -0.37f : 0.37f;
            if (pitch > pLim) pitch = pLim;
            if (pitch < -pLim) pitch = -pLim;
            if (vol > vLim) vol = vLim;
            if (vol < -vLim) vol = -vLim;
        }
        sfxVarLastPitch[id] = pitch;
        sfxVarLastVol[id] = vol;
        sfxVarSeq[id]++;
        SfxVariant v;
        v.pitchSemis = pitch;
        v.volDb = vol;
        return v;
    }
    static float sfxPitchRatio(const SfxVariant& v) {
        return std::pow(2.0f, v.pitchSemis / 12.0f);
    }
    static float sfxVolGain(const SfxVariant& v) {
        return std::pow(10.0f, v.volDb / 20.0f);
    }

    // ---- ducking 包络系数（一阶平滑）----
    // attack：时间常数 10 ms → 10–90% 约 22 ms（audit A1 要求 [15, 40] ms）。
    static float duckAttackAlpha() {
        return 1.0f - std::exp(-1.0f / (44100.0f * 0.010f));
    }
    // release：参数为"90% 恢复所需时间"（秒）；τ = sec / ln(10)。
    // voice：sec = 0.380 s → 90% 恢复 380 ms（audit A1 要求 [250, 600] ms），99% 约 760 ms。
    static float duckReleaseAlphaFor90(float releaseSec) {
        if (releaseSec < 0.01f) releaseSec = 0.01f;
        return 1.0f - std::exp(-std::log(10.0f) / (44100.0f * releaseSec));
    }

    void audioCB(Uint8* stream, int len) {
        // 输出为立体声；内部仍以单声道总线混合其余所有系统，最后再与过场 BGM 的 L/R 合并。
        int frames = len / (2 * (int)sizeof(float));
        if (frames <= 0) return;
        if (frames > (int)monoMix.size()) frames = (int)monoMix.size();
        float* buf = monoMix.data();
        std::memset(buf, 0, (size_t)frames * sizeof(float));
        for (int i = 0; i < frames; ++i) { cutL[i] = 0.0f; cutR[i] = 0.0f; }

        // ---- 延迟音效（fanfare / 序列音）：到点后转入 activeSnd ----
        // 回调内只做交换/出队，不分配也不加锁（延迟队列上限 64）。
        for (size_t pi = 0; pi < pendingSnd.size(); ) {
            pendingSnd[pi].delaySamples -= frames;
            if (pendingSnd[pi].delaySamples <= 0) {
                const PendingSfx& p = pendingSnd[pi];
                pushSfxNoLock(p.freq, p.sweepEnd, p.durMs, p.vol, p.type, p.band);
                pendingSnd[pi] = pendingSnd.back();
                pendingSnd.pop_back();
            } else {
                ++pi;
            }
        }

        int desiredMode = cutsceneMusicOn.load() ? MUSIC_CUTSCENE
                        : (upgradeMusicOn.load() ? MUSIC_UPGRADE
                        : (bossMusicOn.load() ? MUSIC_BOSS
                        : (ch2Bgm.load() ? MUSIC_CH2
                        : (ch3Bgm.load() ? MUSIC_CH3
                        : (startBgm.load() ? MUSIC_TITLE : MUSIC_CH1)))));
        int intensity = musicIntensity.load();
        int bgmVol = bgmVolume.load();
        // A1：voice duck 由整块硬切（0.38/1.0）改为逐采样一阶平滑包络；目标值只在
        // "本块内仍有 voice 采样未播完" 时取 0.38，voice 结束当块即开始 release。
        // 可选事件 duck（duckBgm）独立成第二条包络，二者相乘后统一作用于 3 条 BGM 总线。
        int voiceRemain = 0;
        for (const auto& v : voiceClips) {
            if (!v.active) continue;
            const int rem = (int)v.samples.size() - (int)v.pos;
            if (rem > voiceRemain) voiceRemain = rem;
        }
        if (voiceRemain > frames) voiceRemain = frames;
        const float duckAttack = duckAttackAlpha();
        const float duckRelease = duckReleaseAlphaFor90(0.380f);
        if (bgmDuckFrames.size() < (size_t)frames) bgmDuckFrames.resize((size_t)frames, 1.0f);
        float bgmScale = bgmVol * bgmVol / 60.0f;
        const float fadeStep = 1.0f / 8820.0f; // 200 ms fade, avoids pause/phase hard cuts
        for (int i = 0; i < frames; ++i) {
            if (desiredMode != currentMusicMode) {
                musicGain -= fadeStep;
                if (musicGain <= 0.0f) {
                    musicGain = 0.0f;
                    resetMusicState(desiredMode); // also prevents cross-score index overrun
                }
            } else if (bgmOff.load()) {
                if (musicGain > 0.0f) musicGain -= fadeStep;
                if (musicGain < 0.0f) musicGain = 0.0f;
            } else if (musicGain < 1.0f) {
                musicGain += fadeStep;
                if (musicGain > 1.0f) musicGain = 1.0f;
            }
            // 一阶平滑：voice duck（1.0 ↔ 0.38）+ 可选事件 duck（1.0 ↔ depth）
            const float voiceTarget = (i < voiceRemain) ? 0.38f : 1.0f;
            duckEnv += (voiceTarget - duckEnv) *
                       ((voiceTarget < duckEnv) ? duckAttack : duckRelease);
            float eventTarget = 1.0f;
            if (eventDuckHoldSamples > 0) { eventTarget = eventDuckDepth; eventDuckHoldSamples--; }
            eventDuckEnv += (eventTarget - eventDuckEnv) *
                            ((eventTarget < eventDuckEnv) ? duckAttack : eventDuckReleaseAlpha);
            const float duck = duckEnv * eventDuckEnv;
            bgmDuckFrames[i] = duck;
            if (currentMusicMode != MUSIC_SILENT && currentMusicMode != MUSIC_CUTSCENE &&
                currentMusicMode != MUSIC_CH3 &&
                musicGain > 0.0f)
                buf[i] = renderMusicSample(currentMusicMode, intensity) * bgmScale * musicGain * duck;
        }

        // ---- 第二章结尾过场：可循环 BGM（独立时钟；ESC 暂停时冻结，自动播放时持续循环）----
        if (currentMusicMode == MUSIC_CUTSCENE && !bgmOff.load() && musicGain > 0.0f) {
            cutAudio.setScene(cutsceneScene.load());
            cutAudio.renderStereo(cutL.data(), cutR.data(), frames);
            float g = bgmScale * musicGain;
            for (int i = 0; i < frames; ++i) { cutL[i] *= g * bgmDuckFrames[i]; cutR[i] *= g * bgmDuckFrames[i]; }
        }

        // ---- 第三章镜宫：5 场景无缝循环 BGM（独立时钟；立体声总线复用 cutL/cutR）----
        if (currentMusicMode == MUSIC_CH3 && !bgmOff.load() && musicGain > 0.0f) {
            ch3Audio.setScene(ch3Scene.load());
            ch3Audio.renderStereo(cutL.data(), cutR.data(), frames);
            float g = bgmScale * musicGain;
            for (int i = 0; i < frames; ++i) { cutL[i] *= g * bgmDuckFrames[i]; cutR[i] *= g * bgmDuckFrames[i]; }
        }

        float eqGain[3];
        eqGain[0] = std::pow(10.0f, eqLow.load()  / 20.0f);
        eqGain[1] = std::pow(10.0f, eqMid.load()  / 20.0f);
        eqGain[2] = std::pow(10.0f, eqHigh.load() / 20.0f);
        float sfxScale = sfxVolume.load() * sfxVolume.load() / 70.0f;

        for (auto& s : activeSnd) {
            if (s.samplesLeft <= 0) continue;
            int process = frames < s.samplesLeft ? frames : s.samplesLeft;
            for (int i = 0; i < process; ++i) {
                float t = 1.0f - (float)s.samplesLeft / s.totalSamples;
                float env = (t < 0.012f) ? (t / 0.012f) : std::pow(1.0f - t, 1.45f);
                if (env < 0.0f) env = 0.0f;

                float freq = s.freq;
                bool sweep = s.sweepEnd > 1.0f && std::fabs(s.sweepEnd - s.freq) > 0.5f;
                if (sweep) freq = s.freq + (s.sweepEnd - s.freq) * t;
                if (freq < 20.0f) freq = 20.0f;
                if (freq > 12000.0f) freq = 12000.0f;

                s.phase += freq / 44100.0f;
                if (s.phase > 2.0f) s.phase -= 2.0f;
                float ph = s.phase * 2.0f * (float)M_PI;
                float smp = 0.0f;
                switch (s.type) {
                    case 1:
                        smp = (sinf(ph) > 0.0f ? 1.0f : -1.0f) * 0.48f;
                        break;
                    case 2:
                        smp = noiseSample();
                        break;
                    case 4: {
                        float p = s.phase;
                        smp = 4.0f * std::fabs(p - 0.5f) - 1.0f;
                        break;
                    }
                    case 5:
                        smp = (2.0f * s.phase - 1.0f) * 0.72f;
                        break;
                    case 6:
                        s.filterLP += 0.09f * (noiseSample() - s.filterLP);
                        smp = s.filterLP * 2.2f;
                        break;
                    case 7: {
                        float p = s.phase;
                        smp = (p < 0.22f ? 1.0f : -1.0f) * 0.42f;
                        break;
                    }
                    default:
                        smp = sinf(ph);
                        break;
                }
                buf[i] += smp * env * s.volume * sfxScale * eqGain[s.band];
                s.samplesLeft--;
            }
        }
        // Voice clips (narration / dialogue): mono 44.1k float，居中
        for (auto& v : voiceClips) {
            if (!v.active) continue;
            for (int i = 0; i < frames && v.pos < (Uint32)v.samples.size(); ++i, ++v.pos) {
                buf[i] += v.samples[v.pos] * voiceGain;
            }
        }
        voiceClips.erase(std::remove_if(voiceClips.begin(), voiceClips.end(),
            [](const VoiceClip& v){ return v.pos >= v.samples.size(); }), voiceClips.end());
        // Smooth master limiter
        for (int i = 0; i < frames; ++i)
            buf[i] = 0.96f * tanhf(buf[i] / 0.96f);
        activeSnd.erase(std::remove_if(activeSnd.begin(), activeSnd.end(),
            [](const ActiveSound& s){ return s.samplesLeft <= 0; }), activeSnd.end());

        // ---- 立体声输出：中置单声道 + 过场 BGM 的 L/R ----
        float* out = (float*)stream;
        for (int i = 0; i < frames; ++i) {
            float l = buf[i] + cutL[i];
            float r = buf[i] + cutR[i];
            out[i * 2]     = 0.96f * tanhf(l / 0.96f);
            out[i * 2 + 1] = 0.96f * tanhf(r / 0.96f);
        }
    }


public:
    AudioEngine() : audioDev(0), bgmVolume(7), sfxVolume(7),
                    eqLow(0), eqMid(0), eqHigh(0), bossMusicOn(false),
                    ch2Bgm(false), bgmOff(false), startBgm(false), upgradeMusicOn(false), musicIntensity(0),
                    cutsceneMusicOn(false), cutsceneScene(0),
                    ch3Bgm(false), ch3Scene(0),
                    lastSeqStep(-1), teletypeIndex(0), sphereTickIndex(0), shardIndex(0),
                    ch3PrismTickIndex(0), ch3DarkTalkIndex(0),
                    voiceGain(0.9f), currentMusicMode(MUSIC_CH1), musicGain(0.0f),
                    bgmPhase(0), bgmPulsePhase(0), bgmHarmonyPhase(0), bgmDrumPhase(0),
                    bgmPadPhase0(0), bgmPadPhase1(0), bgmPadPhase2(0),
                    bgmArpPhase(0), bgmSubPhase(0), bgmBellPhase(0),
                    bgmStepCounter(0), bgmNoteIndex(-1), bgmNoteFreq(0), bgmNoteLen(0),
                    noiseState(0x9E3779B9u), ch2BassIdx(-1), ch2BassLen(0),
                    ch2BassFreq(0), ch2BassPhase(0) {
        activeSnd.reserve(48);
        pendingSnd.reserve(64);
        monoMix.resize(4096);
        cutL.resize(4096);
        cutR.resize(4096);
        bgmDuckFrames.resize(4096, 1.0f);
        eventDuckReleaseAlpha = duckReleaseAlphaFor90(0.380f);
        SDL_AudioSpec want;
        SDL_memset(&want, 0, sizeof(want));
        want.freq = 44100;
        want.format = AUDIO_F32;
        want.channels = 2;          // v1.2.31.1：立体声输出（过场 BGM 有真实声场，其余音频居中）
        want.samples = 1024;
        want.callback = sdlAudioCB;
        want.userdata = this;
        audioDev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
        if (audioDev) SDL_PauseAudioDevice(audioDev, 0);
    }

    ~AudioEngine() { if (audioDev) SDL_CloseAudioDevice(audioDev); }

    // ==================== Voice clips (narration / dialogue) ====================
    // CRC-32 (IEEE, same as Python zlib.crc32) of a text line → clip filename.
    // The voice pipeline (tools/voice_pipeline.py) writes voice/<lang>/<hash>.wav
    // using the same hash, so game text and audio stay in sync automatically.
    static uint32_t voiceCrc32(const char* s) {
        uint32_t crc = 0xFFFFFFFFu;
        for (; *s; ++s) {
            crc ^= (unsigned char)*s;
            for (int k = 0; k < 8; ++k)
                crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
        return crc ^ 0xFFFFFFFFu;
    }

    // Loads a PCM WAV (8/16-bit int or 32-bit float, mono/stereo, any rate),
    // normalizes to mono 44.1kHz float and plays it. Returns false when the
    // file is missing (game silently falls back to text / synthetic blips).
    bool playVoice(const char* path) {
        std::vector<float> samples;
        if (!loadWavToMonoFloat(path, samples) || samples.empty()) return false;
        VoiceClip v;
        v.samples.swap(samples);
        v.pos = 0;
        v.active = true;
        if (audioDev) SDL_LockAudioDevice(audioDev);
        voiceClips.push_back(v);
        if (audioDev) SDL_UnlockAudioDevice(audioDev);
        return true;
    }

    void stopVoice() {
        if (audioDev) SDL_LockAudioDevice(audioDev);
        voiceClips.clear();
        if (audioDev) SDL_UnlockAudioDevice(audioDev);
    }
    bool voicePlaying() const {
        if (audioDev) SDL_LockAudioDevice(audioDev);
        bool playing = false;
        for (const auto& v : voiceClips)
            if (v.pos < v.samples.size()) { playing = true; break; }
        if (audioDev) SDL_UnlockAudioDevice(audioDev);
        return playing;
    }

private:
    static bool loadWavToMonoFloat(const char* path, std::vector<float>& out) {
        SDL_AudioSpec spec;
        Uint8* wav = nullptr;
        Uint32 wavLen = 0;
        if (!SDL_LoadWAV(path, &spec, &wav, &wavLen)) return false;
        int srcRate = spec.freq > 0 ? spec.freq : 44100;
        int ch = spec.channels > 0 ? spec.channels : 1;
        Uint16 fmt = spec.format;

        // Decode interleaved samples to float
        std::vector<float> inter;
        inter.reserve(wavLen / 2 + 1);
        int bits = SDL_AUDIO_BITSIZE(fmt);
        bool isFloat = SDL_AUDIO_ISFLOAT(fmt) != 0;
        bool isBig = SDL_AUDIO_ISBIGENDIAN(fmt) != 0;
        if (bits == 16) {
            for (Uint32 i = 0; i + 1 < wavLen; i += 2) {
                short s;
                if (isBig) s = (short)((wav[i] << 8) | wav[i + 1]);
                else       s = (short)((wav[i + 1] << 8) | wav[i]);
                inter.push_back((float)s / 32768.0f);
            }
        } else if (bits == 8) {
            for (Uint32 i = 0; i < wavLen; ++i)
                inter.push_back(((float)wav[i] - 128.0f) / 128.0f);
        } else if (bits == 32 && isFloat) {
            for (Uint32 i = 0; i + 3 < wavLen; i += 4) {
                Uint32 u;
                if (isBig) u = ((Uint32)wav[i] << 24) | ((Uint32)wav[i+1] << 16)
                             | ((Uint32)wav[i+2] << 8) | (Uint32)wav[i+3];
                else       u = ((Uint32)wav[i+3] << 24) | ((Uint32)wav[i+2] << 16)
                             | ((Uint32)wav[i+1] << 8) | (Uint32)wav[i];
                float f;
                memcpy(&f, &u, 4);
                inter.push_back(f);
            }
        }
        SDL_FreeWAV(wav);
        if (inter.empty()) return false;

        // Downmix to mono
        std::vector<float> mono;
        if (ch > 1) {
            mono.resize(inter.size() / ch);
            for (size_t i = 0; i < mono.size(); ++i) {
                float s = 0.0f;
                for (int c = 0; c < ch; ++c) s += inter[i * ch + c];
                mono[i] = s / (float)ch;
            }
        } else {
            mono.swap(inter);
        }

        // Linear resample to 44.1kHz
        const int OUT_RATE = 44100;
        if (srcRate == OUT_RATE) { out.swap(mono); return true; }
        size_t outLen = (size_t)((double)mono.size() * OUT_RATE / (double)srcRate);
        out.resize(outLen);
        for (size_t i = 0; i < outLen; ++i) {
            double t = (double)i * (double)srcRate / (double)OUT_RATE;
            size_t i0 = (size_t)t, i1 = i0 + 1;
            double f = t - (double)i0;
            float a = mono[i0];
            float b = (i1 < mono.size()) ? mono[i1] : a;
            out[i] = a + (b - a) * (float)f;
        }
        return true;
    }

public:
    // ---- 开发用：把第二章结尾过场的实际混音（音乐+环境+音效）离线渲染成 WAV ----
    // 时间轴与 ch2/ch2_ending.h 同步：T_DONE = 4680 帧（78.0 秒，60 FPS）；
    // 场景表与 Ch2EndingCutscene::getMusicScene() 一致（8 场景），
    // 事件音效表与 update() 的事件块逐条一致（含末尾的周期环境音）。
    // 用于审听 / 频谱复核；不影响任何游戏状态，结束后恢复原音频设置。
    bool renderCutsceneToWav(const char* path, int frames) {
        if (!audioDev) return false;
        // 与 ch2/ch2_ending.h 的 T_* 常量同步（audio.h 先于 ch2_ending.h 被包含，
        // 不能直接引用 Ch2EndingCutscene；改时间轴时两处一起改）。
        const int T_RELIEF = 150, T_SILENCE = 450, T_ANOMALY = 690, T_HOLE = 1160,
                  T_ESCAPE = 1620, T_TETHER = 1870, T_SNAP = 2150, T_LOSS = 2460,
                  T_SINK = 2980, T_COLLAPSE = 3300, T_IMPLODE = 3540,
                  T_RETRIEVE = 3840, T_ATTACH = 4020, T_TURN_LEAVE = 4100, T_FADE = 4440;
        SDL_PauseAudioDevice(audioDev, 1);
        SDL_LockAudioDevice(audioDev);
        bool ob = bossMusicOn.load(), oc = ch2Bgm.load(), oof = bgmOff.load();
        bool os = startBgm.load(), ou = upgradeMusicOn.load();
        bool o3 = ch3Bgm.load();
        int o3s = ch3Scene.load();
        int oi = musicIntensity.load(), osc = cutsceneScene.load();
        std::vector<ActiveSound> sndBackup = activeSnd;
        std::vector<PendingSfx> pendingBackup = pendingSnd;
        // 离线过场渲染没有 voice / 事件 duck：把包络钉在 1.0，保证 WAV 与基线逐字节一致。
        const float oldDuckEnv = duckEnv, oldEventDuckEnv = eventDuckEnv;
        const float oldEventDuckDepth = eventDuckDepth, oldEventDuckRel = eventDuckReleaseAlpha;
        const int oldEventDuckHold = eventDuckHoldSamples;
        duckEnv = 1.0f; eventDuckEnv = 1.0f; eventDuckDepth = 1.0f;
        eventDuckHoldSamples = 0; eventDuckReleaseAlpha = 0.0f;
        activeSnd.clear();
        pendingSnd.clear();
        bossMusicOn = false; ch2Bgm = false; startBgm = false; upgradeMusicOn = false; ch3Bgm = false;
        bgmOff = false; musicIntensity = 0;
        resetMusicState(MUSIC_CH1); musicGain = 0.0f;
        setCutsceneMusic(true);
        cutsceneScene = Ch2CutsceneAudio::SC_SILENCE;
        std::vector<float> stereo;
        stereo.reserve((size_t)frames * 735 * 2);
        std::vector<float> block(735 * 2);
        float peak = 0.0f;
        double sumSq = 0.0;
        long long hotSamples = 0;      // |v| >= 0.9 的样本数（贴近限幅器 → 近似削顶）
        int silentFrames = 0;

        // ---- 事件音效：逐条镜像 AudioEngine::snd* 的参数（直接入队，不再加锁）----
        // 若改了上面的 snd* 定义或 ch2_ending.h 的事件表，这里同步更新。
        uint32_t crackleSeed = 0x1F123BB5u;
        auto sfxCutsceneBlast = [&]() {          // sndCutsceneBlast
            pushSfxNoLock(58.0f, 18.0f, 1600, 0.26f, 0, 0);
            pushSfxNoLock(240.0f, 40.0f, 1200, 0.12f, 2, 0);
            pushSfxNoLock(900.0f, 120.0f, 700, 0.070f, 6, 1);
            pushSfxNoLock(3200.0f, 500.0f, 420, 0.028f, 6, 2);
            pushSfxNoLock(70.0f, 30.0f, 900, 0.140f, 3, 0);
        };
        auto sfxMetalGroan = [&]() {             // sndMetalGroan
            pushSfxNoLock(46.0f, 38.0f, 900, 0.070f, 3, 0);
            pushSfxNoLock(180.0f, 120.0f, 650, 0.028f, 6, 0);
            pushSfxNoLock(560.0f, 340.0f, 420, 0.010f, 0, 1);
        };
        auto sfxGlassBlowout = [&]() {           // sndGlassBlowout
            pushSfxNoLock(4200.0f, 900.0f, 520, 0.060f, 6, 2);
            pushSfxNoLock(1800.0f, 2400.0f, 360, 0.030f, 4, 2);
            for (int i = 0; i < 4; ++i)
                pushSfxNoLock(2400.0f + i * 430.0f, 1600.0f + i * 220.0f, 90, 0.014f, 0, 2);
        };
        auto sfxDebrisRain = [&]() {             // sndDebrisRain
            pushSfxNoLock(120.0f, 60.0f, 260, 0.070f, 6, 0);
            pushSfxNoLock(320.0f, 140.0f, 160, 0.024f, 3, 1);
            pushSfxNoLock(900.0f, 300.0f, 90, 0.012f, 6, 2);
        };
        auto sfxDebrisLand = [&]() {             // sndDebrisLand
            pushSfxNoLock(146.83f, 110.0f, 32, 0.055f, 4, 1);
            pushSfxNoLock(1100.0f, 420.0f, 10, 0.012f, 6, 2);
        };
        auto sfxDebrisRumble = [&]() {           // sndDebrisRumble
            pushSfxNoLock(55.0f, 35.0f, 150, 0.100f, 0, 0);
            pushSfxNoLock(120.0f, 70.0f, 130, 0.035f, 6, 1);
        };
        auto sfxAlarmPulse = [&]() {             // sndAlarmPulse
            pushSfxNoLock(880.0f, 440.0f, 120, 0.013f, 1, 1);
            pushSfxNoLock(440.0f, 220.0f, 90, 0.008f, 0, 1);
        };
        auto sfxSystemTalk = [&]() {             // sndSystemTalk
            pushSfxNoLock(1000.0f, 0.0f, 10, 0.05f, 0, 2);
        };
        auto sfxSignalLock = [&]() {             // sndSignalLock
            pushSfxNoLock(760.0f, 1140.0f, 160, 0.030f, 4, 2);
            pushSfxNoLock(1140.0f, 1520.0f, 240, 0.020f, 0, 2);
        };
        auto sfxCommsBeam = [&]() {              // sndCommsBeam
            pushSfxNoLock(520.0f, 780.0f, 260, 0.034f, 4, 2);
            pushSfxNoLock(1040.0f, 1560.0f, 200, 0.014f, 0, 2);
            pushSfxNoLock(130.0f, 98.0f, 300, 0.026f, 0, 0);
        };
        auto sfxGravityBirth = [&]() {           // sndGravityBirth
            pushSfxNoLock(38.0f, 24.0f, 1800, 0.22f, 3, 0);
            pushSfxNoLock(96.0f, 50.0f, 1500, 0.080f, 0, 0);
            pushSfxNoLock(2600.0f, 1400.0f, 900, 0.018f, 6, 2);
        };
        auto sfxGravityPulse = [&]() {           // sndGravityPulse
            pushSfxNoLock(46.0f, 30.0f, 430, 0.100f, 0, 0);
            pushSfxNoLock(210.0f, 118.0f, 300, 0.022f, 3, 1);
            pushSfxNoLock(880.0f, 420.0f, 180, 0.010f, 6, 2);
        };
        auto sfxGravityStrain = [&]() {          // sndGravityStrain
            pushSfxNoLock(72.0f, 126.0f, 260, 0.048f, 3, 0);
            pushSfxNoLock(320.0f, 190.0f, 180, 0.018f, 6, 2);
        };
        auto sfxGravityRiser = [&]() {           // sndGravityRiser
            pushSfxNoLock(44.0f, 180.0f, 2200, 0.120f, 3, 0);
            pushSfxNoLock(220.0f, 880.0f, 2000, 0.040f, 0, 1);
            pushSfxNoLock(1400.0f, 2600.0f, 1600, 0.012f, 6, 2);
        };
        auto sfxHullCrack = [&]() {              // sndHullCrack
            pushSfxNoLock(80.0f, 40.0f, 220, 0.090f, 6, 0);
            pushSfxNoLock(1900.0f, 600.0f, 110, 0.022f, 6, 2);
            pushSfxNoLock(240.0f, 90.0f, 180, 0.030f, 3, 1);
        };
        auto sfxThrusterBurst = [&]() {          // sndThrusterBurst
            pushSfxNoLock(90.0f, 140.0f, 180, 0.040f, 6, 0);
            pushSfxNoLock(300.0f, 180.0f, 120, 0.016f, 3, 1);
        };
        auto sfxWingmanLock = [&]() {            // sndWingmanLock
            pushSfxNoLock(720.0f, 1720.0f, 220, 0.034f, 4, 2);
            pushSfxNoLock(1440.0f, 2200.0f, 120, 0.012f, 0, 2);
        };
        auto sfxFireCrackle = [&]() {            // sndFireCrackle
            // 游戏内用 noiseState 抖动音高；离线用确定性 LCG 近似（听感等价即可）
            crackleSeed = crackleSeed * 1664525u + 1013904223u;
            pushSfxNoLock(700.0f + (float)(crackleSeed % 900u), 300.0f, 40, 0.016f, 6, 2);
            pushSfxNoLock(120.0f, 80.0f, 70, 0.010f, 6, 1);
        };
        auto sfxExplosionSmall = [&]() {         // sndExplosionSmall
            pushSfxNoLock(2400.0f, 380.0f, 30, 0.10f, 6, 2);
            pushSfxNoLock(780.0f, 180.0f, 24, 0.11f, 2, 2);
            pushSfxNoLock(160.0f, 70.0f, 38, 0.075f, 0, 1);
        };
        auto sfxBell = [&]() {                   // sndBell
            pushSfxNoLock(2637.0f, 2637.0f, 1500, 0.018f, 0, 2);
            pushSfxNoLock(3951.0f, 3951.0f, 900, 0.007f, 0, 2);
            pushSfxNoLock(1318.5f, 1318.5f, 700, 0.011f, 0, 2);
        };
        auto sfxHeartbeat = [&]() {              // sndHeartbeat
            pushSfxNoLock(58.0f, 42.0f, 180, 0.170f, 1, 0);
            pushSfxNoLock(52.0f, 37.0f, 230, 0.110f, 1, 0);
        };
        auto sfxBlackHoleCollapse = [&]() {      // sndBlackHoleCollapse
            pushSfxNoLock(1800.0f, 40.0f, 900, 0.240f, 3, 0);
            pushSfxNoLock(300.0f, 58.0f, 700, 0.100f, 5, 0);
            pushSfxNoLock(5200.0f, 800.0f, 500, 0.020f, 6, 2);
            pushSfxNoLock(44.0f, 22.0f, 620, 0.150f, 2, 0);
        };
        auto sfxImplosion = [&]() {              // sndImplosion
            pushSfxNoLock(120.0f, 20.0f, 1900, 0.280f, 3, 0);
            pushSfxNoLock(46.0f, 16.0f, 1500, 0.200f, 0, 0);
            pushSfxNoLock(2600.0f, 300.0f, 900, 0.030f, 6, 2);
            pushSfxNoLock(180.0f, 60.0f, 1100, 0.080f, 2, 0);
        };
        auto sfxMagLock = [&]() {                // sndMagLock
            pushSfxNoLock(150.0f, 90.0f, 220, 0.060f, 5, 0);
            pushSfxNoLock(880.0f, 660.0f, 280, 0.020f, 4, 2);
            pushSfxNoLock(60.0f, 60.0f, 420, 0.030f, 0, 0);
        };
        auto sfxTransitionSwell = [&]() {        // sndTransitionSwell
            pushSfxNoLock(190.0f, 760.0f, 500, 0.040f, 3, 1);
            pushSfxNoLock(85.0f, 48.0f, 600, 0.055f, 0, 0);
            pushSfxNoLock(380.0f, 1100.0f, 380, 0.018f, 6, 2);
        };

        for (int f = 0; f < frames; ++f) {
            // 与 Ch2EndingCutscene::getMusicScene() 完全一致的 8 场景表
            int scene;
            if (f < T_RELIEF) scene = 1;                    // 爆炸余波：静，音效主导
            else if (f < T_SILENCE) scene = 0;              // 假胜利
            else if (f < T_ANOMALY) scene = 1;              // 寂静
            else if (f < T_HOLE) scene = 2;                 // 异常渐起
            else if (f < T_ESCAPE) scene = 3;               // 黑洞成形
            else if (f < T_LOSS) scene = 4;                 // 外逃 / 拖缆 / 缆断
            else if (f < T_SINK) scene = 5;                 // 失去 / 慢镜头
            else if (f < T_SINK + 200) scene = 1;           // 跨视界后的黑暗：只剩心跳/银铃
            else if (f < T_COLLAPSE) scene = 5;             // 独自漂移
            else if (f < T_RETRIEVE) scene = 6;             // 坍缩 / 内爆
            else if (f < T_FADE) scene = 7;                 // 归航 / 回收阵列
            else scene = 1;                                 // 淡出
            cutsceneScene = scene;

            // ---- 一次性事件音效：逐条镜像 ch2_ending.h::update() 的事件块 ----
            // 开场：与 Boss 死亡演出最后一帧的白闪/冲击环衔接
            if (f == 2) { sfxCutsceneBlast(); sfxDebrisRumble(); }
            if (f == 16) sfxMetalGroan();
            if (f == 26) sfxGlassBlowout();
            if (f == 70) { sfxDebrisRain(); sfxMetalGroan(); }
            if (f == 96) sfxDebrisLand();
            if (f == 118) sfxDebrisLand();

            // 假胜利：阵列上线 / 绿色确认 / 扫掠 / 银铃第一次轻响
            if (f == T_RELIEF - 42) sfxSystemTalk();
            if (f == T_RELIEF - 6) sfxSignalLock();
            if (f == T_RELIEF + 48) sfxCommsBeam();
            if (f == T_RELIEF + 92) sfxBell();
            if (f == T_RELIEF + 150) sfxSystemTalk();

            // 寂静：只留极轻的落物/系统声（避免误以为音频卡死）
            if (f == T_SILENCE + 38) sfxDebrisLand();
            if (f == T_SILENCE + 105) sfxSystemTalk();
            if (f == T_SILENCE + 168) sfxCommsBeam();

            // 异常渐起：绿灯闪烁 → 金属呻吟 → 引力脉冲 → 警报 → 起升
            if (f == T_ANOMALY) sfxSystemTalk();
            if (f == T_ANOMALY + 42) sfxMetalGroan();
            if (f == T_ANOMALY + 86) sfxGravityPulse();
            if (f == T_ANOMALY + 130) sfxAlarmPulse();
            if (f == T_ANOMALY + 170) sfxDebrisLand();
            if (f == T_ANOMALY + 208) sfxGravityRiser();
            if (f == T_ANOMALY + 280) sfxSystemTalk();
            if (f == T_ANOMALY + 326) sfxGravityPulse();
            if (f == T_ANOMALY + 364) sfxMetalGroan();
            if (f == T_ANOMALY + 404) sfxHullCrack();
            if (f == T_ANOMALY + 440) sfxGravityPulse();

            // 黑洞成形：穹顶破口 / 残火 / 警报 / 引力脉冲
            if (f == T_HOLE) sfxGravityBirth();
            if (f == T_HOLE + 28) sfxGlassBlowout();
            if (f == T_HOLE + 62) { sfxMetalGroan(); sfxDebrisRain(); }
            if (f == T_HOLE + 100) { sfxHullCrack(); sfxAlarmPulse(); }
            if (f == T_HOLE + 150) sfxGravityPulse();
            if (f == T_HOLE + 190) sfxDebrisRain();
            if (f == T_HOLE + 230) sfxHullCrack();
            if (f == T_HOLE + 270) sfxAlarmPulse();
            if (f == T_HOLE + 310) sfxGravityPulse();
            if (f == T_HOLE + 350) sfxMetalGroan();
            if (f == T_HOLE + 390) sfxDebrisRain();
            if (f == T_HOLE + 420) sfxGravityPulse();
            if (f == T_ESCAPE - 34) sfxThrusterBurst();

            // 外逃：全推力 / 引擎故障 / 能量缆发射→绷紧→断裂 / 折返
            if (f == T_ESCAPE) sfxThrusterBurst();
            if (f == T_ESCAPE + 52) sfxAlarmPulse();
            if (f == T_ESCAPE + 82) sfxGravityStrain();
            if (f == T_ESCAPE + 112) sfxHullCrack();
            if (f == T_ESCAPE + 142) sfxGravityPulse();
            if (f == T_ESCAPE + 172) sfxThrusterBurst();
            if (f == 1700) sfxHullCrack();                  // 教练机引擎彻底熄火
            if (f == 1706) sfxThrusterBurst();              // 熄火前最后两下咳嗽
            if (f == T_TETHER - 28) sfxGravityStrain();
            if (f == T_TETHER - 10) sfxWingmanLock();
            if (f == T_TETHER) sfxCommsBeam();
            if (f == T_TETHER + 10) sfxSignalLock();
            if (f == T_TETHER + 52) sfxGravityStrain();
            if (f == T_TETHER + 102) sfxThrusterBurst();
            if (f == T_TETHER + 152) sfxGravityStrain();
            if (f == T_TETHER + 176) { sfxHullCrack(); sfxFireCrackle(); }
            if (f == T_TETHER + 206) sfxGravityStrain();
            if (f == T_TETHER + 246) sfxHullCrack();
            if (f == T_SNAP) { sfxHullCrack(); sfxExplosionSmall(); sfxMetalGroan(); }
            if (f == T_SNAP + 12) sfxGravityStrain();
            if (f == T_SNAP + 44) sfxThrusterBurst();
            if (f == 2250) sfxThrusterBurst();
            if (f == 2292) sfxGravityStrain();
            if (f == 2342) sfxSignalLock();                 // 教练机翼灯最后闪两下
            if (f == 2382) { sfxThrusterBurst(); sfxHullCrack(); }  // 最后一次喷焰（不是爆炸）
            if (f == 2424) sfxGravityStrain();

            // 失去：慢镜头 → 跨视界（银铃 / 心跳）→ 黑暗
            if (f == T_LOSS) sfxGravityPulse();
            if (f == T_LOSS + 120) sfxGravityStrain();
            if (f == T_LOSS + 240) { sfxGravityPulse(); sfxMetalGroan(); }
            if (f == T_LOSS + 380) sfxGravityStrain();
            if (f == T_LOSS + 460) sfxHullCrack();
            if (f == T_SINK) { sfxGravityPulse(); sfxBell(); sfxHeartbeat(); }
            if (f == T_SINK + 40) sfxHeartbeat();
            if (f == T_SINK + 110) sfxHeartbeat();

            // 坍缩：黑洞收缩 → 内爆（白闪 + 冲击环）→ 碎片雨
            if (f == T_COLLAPSE) { sfxGravityPulse(); sfxDebrisRumble(); }
            if (f == T_COLLAPSE + 100) sfxGravityStrain();
            if (f == T_COLLAPSE + 160) sfxGravityStrain();
            if (f == T_IMPLODE - 110) sfxGravityRiser();
            if (f == T_IMPLODE) { sfxBlackHoleCollapse(); sfxImplosion(); }
            if (f == T_IMPLODE + 8) sfxDebrisRain();
            if (f == T_IMPLODE + 40) sfxDebrisRain();
            if (f == T_IMPLODE + 90) sfxMetalGroan();
            if (f == T_IMPLODE + 150) sfxDebrisLand();
            if (f == T_IMPLODE + 210) sfxDebrisLand();

            // 归航：回收阵列 → 磁锁接合 → 独自离开
            if (f == T_RETRIEVE) sfxSystemTalk();
            if (f == T_RETRIEVE + 60) sfxCommsBeam();
            if (f == T_RETRIEVE + 112) sfxMagLock();
            if (f == T_ATTACH) { sfxCommsBeam(); sfxMagLock(); }
            if (f == T_ATTACH + 50) sfxSignalLock();
            if (f == T_ATTACH + 100) sfxSystemTalk();
            if (f == T_ATTACH + 160) sfxSystemTalk();
            if (f == T_TURN_LEAVE + 18) sfxThrusterBurst();
            if (f == T_TURN_LEAVE + 120) sfxThrusterBurst();
            if (f == T_FADE) sfxTransitionSwell();

            // ---- 连续环境音（镜像 update() 末尾的周期触发条件）----
            if (f > T_HOLE + 80 && f < T_IMPLODE && (f % 53) == 0) sfxFireCrackle();
            if (f > T_IMPLODE + 150 && f < T_FADE && (f % 127) == 0) sfxFireCrackle();
            if (f > 40 && f < T_RELIEF + 30 && (f % 43) == 0) sfxDebrisLand();
            if (f > T_HOLE + 70 && f < T_ESCAPE && (f % 61) == 0) sfxDebrisLand();
            if (f > T_HOLE && f < T_IMPLODE && (f % 180) == 0) sfxAlarmPulse();
            if (f > T_HOLE && f < T_IMPLODE && (f % 150) == 0) sfxGravityPulse();
            if (f >= T_ESCAPE && f < T_SNAP && (f % 70) == 0) sfxThrusterBurst();
            if (f >= T_SNAP + 30 && f < 2420 && (f % 66) == 0) sfxThrusterBurst();
            if (f >= T_ATTACH + 90 && f < T_FADE && (f % 110) == 0) sfxThrusterBurst();

            for (int i = 0; i < 735 * 2; ++i) block[i] = 0.0f;
            audioCB((Uint8*)block.data(), 735 * 2 * (int)sizeof(float));
            float framePeak = 0.0f;
            for (int i = 0; i < 735 * 2; ++i) {
                float v = block[i];
                if (!std::isfinite(v)) v = 0.0f;
                float av = fabsf(v);
                if (av > framePeak) framePeak = av;
                if (av > peak) peak = av;
                if (av >= 0.9f) hotSamples++;
                sumSq += (double)v * (double)v;
                stereo.push_back(v);
            }
            if (framePeak < 0.002f) silentFrames++;
        }
        setCutsceneMusic(false);
        resetMusicState(MUSIC_CH1); musicGain = 0.0f;
        activeSnd = sndBackup;
        pendingSnd = pendingBackup;
        duckEnv = oldDuckEnv; eventDuckEnv = oldEventDuckEnv;
        eventDuckDepth = oldEventDuckDepth; eventDuckReleaseAlpha = oldEventDuckRel;
        eventDuckHoldSamples = oldEventDuckHold;
        bossMusicOn = ob; ch2Bgm = oc; bgmOff = oof; startBgm = os; upgradeMusicOn = ou;
        ch3Bgm = o3; ch3Scene = o3s;
        musicIntensity = oi; cutsceneScene = osc;
        SDL_UnlockAudioDevice(audioDev);
        SDL_PauseAudioDevice(audioDev, 0);

        FILE* fp = fopen(path, "wb");
        if (!fp) return false;
        int dataBytes = (int)stereo.size() * 2;
        auto w32 = [&](Uint32 v) { fwrite(&v, 4, 1, fp); };
        auto w16 = [&](Uint16 v) { fwrite(&v, 2, 1, fp); };
        fwrite("RIFF", 1, 4, fp);
        w32((Uint32)(36 + dataBytes));
        fwrite("WAVEfmt ", 1, 8, fp);
        w32(16); w16(1); w16(2); w32(44100); w32(44100 * 4); w16(4); w16(16);
        fwrite("data", 1, 4, fp);
        w32((Uint32)dataBytes);
        for (size_t i = 0; i < stereo.size(); ++i) {
            float v = stereo[i];
            if (v > 1.0f) v = 1.0f;
            if (v < -1.0f) v = -1.0f;
            Sint16 iv = (Sint16)(v * 32767.0f);
            fwrite(&iv, 2, 1, fp);
        }
        fclose(fp);
        double rms = stereo.empty() ? 0.0 : std::sqrt(sumSq / (double)stereo.size());
        printf("[cutscene-bgm] %s frames=%d sec=%.2f peak=%.3f rms=%.4f silentFrames=%d hotSamples(|v|>=0.9)=%lld (8-scene stereo BGM + event SFX)\n",
               path, frames, frames / 60.0, peak, rms, silentFrames, hotSamples);
        return true;
    }

    // 第二章结尾过场 BGM：开关随流程段 C2_ENDING；可循环播放，不依赖过场时间轴。
    void setCutsceneMusic(bool on) {
        bool was = cutsceneMusicOn.load();
        if (on && !was) cutAudio.reset();
        cutsceneMusicOn = on;
    }
    // 场景 0 假胜利 / 1 寂静 / 2 异常 / 3 黑洞成形 / 4 外逃 / 5 失去 / 6 坍缩 / 7 归航
    //（内部约 1 秒平滑交叉淡化；索引与 Ch2EndingCutscene::getMusicScene() 一致）
    void setCutsceneScene(int scene) { cutsceneScene = scene; }

    // ---- 第三章镜宫 BGM ----
    // 场景：0 EXPLORE / 1 BOSS / 2 BOSS_APEX / 3 CUTSCENE / 4 AFTERGLOW（Ch3Music::Scene）。
    // 开关上升沿重置 Ch3Music 时钟并从静音淡入；场景切换由 Ch3Music 内部 0.30 s 交叉淡化。
    // 优先级：cutscene > upgrade > boss > ch2 > ch3 > start > ch1（见 audioCB）。
    void setCh3Bgm(bool on) {
        bool was = ch3Bgm.load();
        if (on && !was) {
            // 上升沿在设备锁内重置 Ch3Music，避免与仍在淡出的旧回调并发访问声部池
            //（SDL 音频锁可重入；也兼容 runSynthesisSelfTest / renderCutsceneToWav 已持锁的路径）。
            if (audioDev) SDL_LockAudioDevice(audioDev);
            ch3Audio.reset();
            ch3Audio.setScene(ch3Scene.load());   // 即使先 setCh3Scene 再 setCh3Bgm(true) 也生效
            if (audioDev) SDL_UnlockAudioDevice(audioDev);
        }
        ch3Bgm = on;
    }
    // 场景 0 EXPLORE / 1 BOSS / 2 BOSS_APEX / 3 CUTSCENE / 4 AFTERGLOW；越界夹紧。
    // 只写原子量：audioCB 每块渲染前把它同步给 Ch3Music（与 Ch2 cutsceneScene 同模式，避免数据竞争）。
    void setCh3Scene(int scene) {
        if (scene < 0) scene = 0;
        if (scene >= Ch3Music::SCENE_COUNT) scene = Ch3Music::SCENE_COUNT - 1;
        ch3Scene = scene;
    }

    void setBossMusic(bool on) { bossMusicOn = on; }
    void setCh2Bgm(bool on) { ch2Bgm = on; }
    void setBgmOff(bool off) { bgmOff = off; }
    void setMusicIntensity(int level) {
        if (level < 0) level = 0;
        if (level > 2) level = 2;
        musicIntensity = level;
    }
    void setStartBgm(bool on) { startBgm = on; }
    void setUpgradeMusic(bool on) { upgradeMusicOn = on; }

    // ---- 可选事件 duck 接口（A1，供后续接入；当前不接 Ch2 过场 / 1A）----
    // 在 holdMs 内把 BGM 压到 depth（0..1 线性系数，如 0.62 ≈ −4.2 dB），随后按 releaseMs
    // （= 90% 恢复时间）平滑回到 1.0；attack 固定 10 ms。与 voice duck 相乘，只作用于
    // mono / cutscene / Ch3 三条 BGM 总线，不碰 SFX、voice 或玩家音量滑块；不存档。
    // 未调用时 eventDuckEnv 恒为 1.0，对 --cutscene-audio / --selftest 零影响。
    void duckBgm(float depth, int holdMs, int releaseMs) {
        if (depth < 0.0f) depth = 0.0f;
        if (depth > 1.0f) depth = 1.0f;
        if (holdMs < 0) holdMs = 0;
        if (releaseMs < 10) releaseMs = 10;
        if (audioDev) SDL_LockAudioDevice(audioDev);
        eventDuckDepth = depth;
        eventDuckHoldSamples = holdMs * 44100 / 1000;
        eventDuckReleaseAlpha = duckReleaseAlphaFor90((float)releaseMs / 1000.0f);
        if (audioDev) SDL_UnlockAudioDevice(audioDev);
    }

    // 只入队、不加锁：供已持有音频设备锁的离线渲染路径调用。
    void pushSfxNoLock(float freq, float sweepEnd, int durMs, float vol, int type, int band) {
        ActiveSound s;
        s.freq = freq; s.sweepEnd = sweepEnd;
        s.totalSamples = durMs * 44100 / 1000;
        s.samplesLeft = s.totalSamples;
        s.volume = vol; s.type = type; s.phase = 0.0f;
        s.filterLP = 0.0f;
        s.band = band;
        if (activeSnd.size() < 48) {
            activeSnd.push_back(s);
        } else {
            size_t quietest = 0;
            for (size_t i = 1; i < activeSnd.size(); ++i)
                if (activeSnd[i].volume < activeSnd[quietest].volume) quietest = i;
            if (s.volume > activeSnd[quietest].volume) activeSnd[quietest] = s;
        }
    }
    void playSound(float freq, float sweepEnd, int durMs, float vol, int type, int band) {
        if (!audioDev && !offlineRenderMode) return;
        if (audioDev) SDL_LockAudioDevice(audioDev);
        pushSfxNoLock(freq, sweepEnd, durMs, vol, type, band);
        if (audioDev) SDL_UnlockAudioDevice(audioDev);
    }

    // 序列音效事件：delayMs = 0 立即入队；> 0 进入延迟队列（供 fanfare / 上行双 ping 等
    // 需要时间先后关系的音效使用）。所有事件在一次加锁内提交，回调内不阻塞。
    struct SfxEvent {
        int delayMs;
        float freq, sweepEnd;
        int durMs;
        float vol;
        int type, band;
    };
    void queuePendingNoLock(const SfxEvent& e) {
        if (pendingSnd.size() >= 64) return;
        PendingSfx p;
        p.delaySamples = e.delayMs * 44100 / 1000;
        p.freq = e.freq; p.sweepEnd = e.sweepEnd; p.durMs = e.durMs;
        p.vol = e.vol; p.type = e.type; p.band = e.band;
        pendingSnd.push_back(p);
    }
    void playEvents(const SfxEvent* ev, int n) {
        if (!audioDev && !offlineRenderMode) return;
        if (audioDev) SDL_LockAudioDevice(audioDev);
        for (int i = 0; i < n; ++i) {
            if (ev[i].delayMs <= 0)
                pushSfxNoLock(ev[i].freq, ev[i].sweepEnd, ev[i].durMs, ev[i].vol, ev[i].type, ev[i].band);
            else
                queuePendingNoLock(ev[i]);
        }
        if (audioDev) SDL_UnlockAudioDevice(audioDev);
    }

    // 预定义 SFX
    void sndMenuMove() {
        playSound(1500, 1360, 16, 0.034f, 4, 2);
    }
    void sndMenuConfirm() {
        playSound(880, 1480, 34, 0.060f, 4, 1);
        playSound(2500, 3200, 18, 0.018f, 0, 2);
    }
    void sndMenuBack() {
        playSound(1260, 760, 28, 0.042f, 4, 1);
    }
    void sndMenuDenied() {
        playSound(220, 180, 42, 0.055f, 5, 1);
    }
    // 以下 10 个 gameplay 快速重复音走确定性变体白名单（见 nextSfxVariant）。
    void sndShoot()     {
        SfxVariant v = nextSfxVariant(SVAR_SHOOT);
        const float r = sfxPitchRatio(v), g = sfxVolGain(v);
        playSound(1500 * r, 760 * r, 26, 0.15f * g, 3, 2);
        playSound(3100 * r, 1700 * r, 11, 0.038f * g, 4, 2);
        playSound(180 * r, 90 * r, 18, 0.025f * g, 0, 1);
    }
    void sndEnemyShoot(){
        SfxVariant v = nextSfxVariant(SVAR_ENEMY_SHOOT);
        const float r = sfxPitchRatio(v), g = sfxVolGain(v);
        playSound(620 * r, 280 * r, 38, 0.075f * g, 3, 1);
        playSound(230 * r, 160 * r, 26, 0.028f * g, 5, 1);
    }
    void sndHit()       {
        SfxVariant v = nextSfxVariant(SVAR_HIT);
        const float r = sfxPitchRatio(v), g = sfxVolGain(v);
        playSound(420 * r, 260 * r, 30, 0.15f * g, 1, 1);
        playSound(2400 * r, 900 * r, 13, 0.045f * g, 2, 2);
    }
    void sndExplosionSmall() {
        playSound(2400, 380, 30, 0.10f, 6, 2);
        playSound(780, 180, 24, 0.11f, 2, 2);
        playSound(160, 70, 38, 0.075f, 0, 1);
    }
    void sndExplosionBig()   {
        playSound(1800, 120, 52, 0.10f, 6, 2);
        playSound(520, 90, 46, 0.10f, 2, 2);
        playSound(145, 36, 62, 0.14f, 0, 0);
        playSound(1800, 400, 20, 0.055f, 3, 2);
    }
    void sndShockwave() {
        // D 小调的低频能量脉冲：根音 + 五度 + 八度，外加很轻的空气噪声。
        // 不使用刺耳高频扫频，让基地光波听起来更宽、更深、更有重量。
        playSound(73.42f, 36.71f, 430, 0.26f, 0, 0);
        playSound(110.00f, 55.00f, 360, 0.13f, 0, 1);
        playSound(146.83f, 73.42f, 300, 0.080f, 4, 1);
        playSound(220.00f, 110.00f, 280, 0.040f, 4, 2);
        playSound(1200.0f, 450.0f, 24, 0.018f, 2, 2);
    }
    void sndShockwaveHit()   {
        playSound(146.83f, 110.0f, 45, 0.10f, 4, 1);
        playSound(880.0f, 1200.0f, 16, 0.018f, 4, 2);
    }
    void sndBossHeal()  {
        playSound(260, 720, 150, 0.17f, 3, 1);
        playSound(520, 1040, 120, 0.055f, 4, 2);
    }
    void sndBossAbsorb() {
        playSound(210, 54, 220, 0.21f, 3, 0);
        playSound(700, 130, 170, 0.040f, 6, 1);
    }
    void sndBossEntrance() {
        playSound(64, 24, 760, 0.34f, 3, 0);
        playSound(170, 55, 580, 0.20f, 5, 0);
        playSound(420, 120, 430, 0.11f, 6, 0);
        playSound(220, 90, 300, 0.13f, 1, 1);
        playSound(44, 0, 150, 0.24f, 2, 0);
    }
    void sndBaseDamage() { playSound(45, 0, 150, 0.28f, 2, 0); }
    void sndBossHit() {
        SfxVariant v = nextSfxVariant(SVAR_BOSS_HIT);
        const float r = sfxPitchRatio(v), g = sfxVolGain(v);
        playSound(340 * r, 230 * r, 28, 0.13f * g, 1, 2);
        playSound(2900 * r, 900 * r, 14, 0.045f * g, 2, 2);
        playSound(82 * r, 0.0f, 38, 0.24f * g, 0, 0);
    }
    void sndShake()   {
        playSound(46.0f, 32.0f, 105, 0.11f, 0, 0);
        playSound(135.0f, 70.0f, 85, 0.040f, 6, 1);
    }
    void sndCrystalCrush() {
        // 玻璃碎裂的柔和版：暖三角波主体 + 少量空气噪声 + 高频晶闪，
        // 去掉旧版刺耳的 2.2 kHz 方波扫频。
        playSound(1760.0f, 1180.0f, 18, 0.046f, 4, 2);
        playSound(520.0f, 220.0f, 22, 0.030f, 6, 2);
        playSound(3200.0f, 1800.0f, 9, 0.010f, 0, 2);
    }
    void sndVillainTalk() {
        playSound(3500, 2400, 16, 0.09f, 3, 2);  // high sweep: radar chirp
        playSound(500, 0, 12, 0.05f, 0, 1);       // low sine body: radio depth
    }
    void sndTeletype()  {
        // 机械键盘式软"嗒"：三角波木质感 + 很轻的低频体 + 4ms 噪声齿。
        // 四个音高轮换，避免连续台词变成同一条高频蜂鸣。
        // D 小调内的四个软木鱼音高，与第一章 demo BGM 的调性一致。
        static const float TICK[4] = {293.66f, 349.23f, 440.00f, 349.23f};
        int k = teletypeIndex++ & 3;
        playSound(TICK[k], TICK[k] * 0.90f, 12, 0.028f, 4, 2);
        playSound(146.83f, 130.81f, 9, 0.010f, 0, 1);
        playSound(3100.0f, 0.0f, 4, 0.006f, 6, 2);
    }
    void sndTripleOn()  { playSound(2600, 0, 22, 0.16f, 0, 2);    // crisp metallic ping
                          playSound(3200, 0, 14, 0.10f, 0, 2); }  // harmonic overtone
    void sndTripleCountdown() { playSound(1600, 0, 8, 0.08f, 0, 2); } // short beep
    void sndAllyTalk()  { playSound(3200, 2200, 14, 0.07f, 0, 2); }  // AI copilot: high sine blip
    void sndTowerTalk() { playSound(800, 400, 16, 0.08f, 3, 1); }   // tower AI: mid sweep
    void sndBryssaTalk(){ playSound(1500, 600, 12, 0.07f, 1, 2); }  // human comms: mid-high square
    void sndSystemTalk(){ playSound(1000, 0, 10, 0.05f, 0, 2); }    // system msg: pure sine ping
    void sndMarthaTalk(){ playSound(950, 500, 12, 0.06f, 1, 1); }   // pilot Martha: mid-low square
    void sndMoonwellTalk(){ playSound(1400, 500, 18, 0.07f, 0, 2); } // Moonwell AI: descending sine
    void sndPlayerHit() { // heavy damage impact
        playSound(90, 42, 70, 0.24f, 3, 0);
        playSound(1500, 220, 30, 0.085f, 6, 2);
        playSound(210, 110, 46, 0.11f, 1, 1);
        playSound(42, 0, 85, 0.18f, 2, 0);
    }

    // ==================== Chapter 2 detail cues ====================
    void sndSphereAppear() {
        playSound(58.0f, 42.0f, 900, 0.22f, 0, 0);
        playSound(116.0f, 87.0f, 760, 0.090f, 4, 1);
        playSound(232.0f, 174.0f, 620, 0.025f, 6, 2);
        playSound(464.0f, 348.0f, 500, 0.012f, 0, 2);
    }
    void sndSphereActivateTick() {
        static const float TONE[6] = {587.33f, 698.46f, 880.00f,
                                      698.46f, 587.33f, 440.00f};
        int k = sphereTickIndex++ % 6;
        playSound(TONE[k], TONE[k] * 0.94f, 24, 0.018f, 4, 2);
        playSound(1800.0f, 2400.0f, 8, 0.006f, 6, 2);
    }
    void sndSphereLockOn() {
        playSound(146.83f, 110.00f, 220, 0.070f, 4, 1);
        playSound(220.00f, 146.83f, 250, 0.050f, 0, 1);
        playSound(293.66f, 220.00f, 280, 0.040f, 0, 2);
        playSound(440.00f, 293.66f, 300, 0.020f, 1, 2);
    }
    void sndSphereCrystalHit() {
        playSound(1320.0f, 780.0f, 20, 0.030f, 4, 2);
        playSound(260.0f, 180.0f, 26, 0.025f, 0, 1);
        playSound(2600.0f, 1100.0f, 8, 0.008f, 6, 2);
    }
    void sndGhostDrift() {
        playSound(392.0f, 110.0f, 1350, 0.110f, 3, 1);
        playSound(196.0f, 55.0f, 1500, 0.095f, 0, 0);
        playSound(700.0f, 180.0f, 1100, 0.024f, 6, 2);
        playSound(1568.0f, 784.0f, 800, 0.008f, 0, 2);
    }
    void sndGhostVanish() {
        playSound(220.0f, 880.0f, 720, 0.055f, 3, 2);
        playSound(440.0f, 1760.0f, 620, 0.018f, 4, 2);
        playSound(55.0f, 33.0f, 500, 0.075f, 0, 0);
    }
    void sndDebrisLand() {
        playSound(146.83f, 110.0f, 32, 0.055f, 4, 1);
        playSound(1100.0f, 420.0f, 10, 0.012f, 6, 2);
    }
    void sndDebrisRumble() {
        playSound(55.0f, 35.0f, 150, 0.100f, 0, 0);
        playSound(120.0f, 70.0f, 130, 0.035f, 6, 1);
    }
    void sndShardLaunch() {
        static const float P[4] = {1760.0f, 2080.0f, 1480.0f, 2340.0f};
        int k = shardIndex++ & 3;
        playSound(220.0f, 880.0f, 34, 0.032f, 3, 2);
        playSound(P[k], P[k] * 0.55f, 18, 0.012f, 4, 2);
    }
    void sndShardSwarm() {
        playSound(80.0f, 220.0f, 600, 0.12f, 3, 1);
        playSound(300.0f, 1200.0f, 500, 0.038f, 6, 2);
        playSound(110.0f, 70.0f, 700, 0.045f, 0, 0);
    }
    void sndBossEnrage() {
        playSound(60.0f, 42.0f, 700, 0.22f, 0, 0);
        playSound(150.0f, 260.0f, 400, 0.055f, 5, 1);
        playSound(600.0f, 1200.0f, 300, 0.022f, 4, 2);
    }
    void sndShieldHit() {
        playSound(1400.0f, 900.0f, 18, 0.025f, 4, 2);
        playSound(250.0f, 180.0f, 30, 0.040f, 0, 1);
        playSound(2800.0f, 2200.0f, 7, 0.008f, 6, 2);
    }
    void sndAbsorbCharge() {
        static const float TONE[4] = {440.0f, 554.37f, 659.25f, 880.0f};
        int k = sphereTickIndex++ & 3;
        playSound(TONE[k], TONE[k] * 1.12f, 26, 0.020f, 0, 2);
        playSound(50.0f, 38.0f, 35, 0.020f, 0, 0);
    }
    void sndAlienWarp() {
        playSound(260.0f, 900.0f, 24, 0.022f, 3, 2);
        playSound(80.0f, 120.0f, 30, 0.014f, 0, 1);
    }
    void sndAlienEscape() {
        playSound(700.0f, 180.0f, 46, 0.032f, 3, 1);
    }
    void sndWardenBurst() {
        playSound(92.0f, 48.0f, 190, 0.095f, 0, 0);
        playSound(440.0f, 900.0f, 200, 0.025f, 4, 2);
    }
    void sndWardenAim() {
        playSound(880.0f, 1180.0f, 85, 0.036f, 4, 2);
        playSound(440.0f, 660.0f, 105, 0.025f, 0, 1);
    }
    void sndWardenSpiral() {
        playSound(220.0f, 660.0f, 260, 0.030f, 3, 2);
        playSound(660.0f, 330.0f, 210, 0.014f, 6, 2);
    }
    // Aggregatrix（第二章关底）：狙线充能 / 锁定 / 熔融激光 / 半血分裂
    void sndAggregatrixScanStart() {
        playSound(260.0f, 820.0f, 160, 0.040f, 3, 1);
        playSound(1320.0f, 1720.0f, 90, 0.010f, 4, 2);
    }
    void sndAggregatrixLock() {
        playSound(860.0f, 1480.0f, 46, 0.050f, 4, 2);
        playSound(1720.0f, 2400.0f, 24, 0.018f, 6, 2);
        playSound(120.0f, 90.0f, 70, 0.030f, 0, 1);
    }
    void sndAggregatrixLaser() {
        playSound(150.0f, 58.0f, 620, 0.150f, 3, 0);
        playSound(980.0f, 240.0f, 380, 0.045f, 4, 1);
        playSound(2600.0f, 700.0f, 300, 0.030f, 6, 2);
        playSound(52.0f, 30.0f, 520, 0.100f, 0, 0);
    }
    void sndAggregatrixSplit() {
        playSound(84.0f, 220.0f, 700, 0.160f, 3, 0);
        playSound(232.0f, 96.0f, 520, 0.090f, 5, 1);
        playSound(1840.0f, 620.0f, 380, 0.030f, 4, 2);
        playSound(120.0f, 60.0f, 600, 0.080f, 2, 0);
    }

    // 关底 Boss 击败演出：低频塌缩 + 长尾噪声
    void sndAggregatrixCollapse() {
        playSound(72.0f, 26.0f, 1500, 0.26f, 3, 0);
        playSound(180.0f, 52.0f, 1250, 0.13f, 5, 0);
        playSound(2400.0f, 300.0f, 900, 0.030f, 6, 2);
        playSound(44.0f, 0.0f, 900, 0.22f, 2, 0);
    }

    void sndTransitionSwell() {
        playSound(190.0f, 760.0f, 500, 0.040f, 3, 1);
        playSound(85.0f, 48.0f, 600, 0.055f, 0, 0);
        playSound(380.0f, 1100.0f, 380, 0.018f, 6, 2);
    }

    // NightElf 升级演出：充能、爆闪、完成三组专用反馈音。
    void sndUpgradeStart() {
        playSound(110.0f, 440.0f, 420, 0.075f, 3, 1);
        playSound(220.0f, 880.0f, 360, 0.035f, 4, 2);
        playSound(55.0f, 36.0f, 520, 0.060f, 0, 0);
    }
    void sndUpgradeCharge() {
        static const float TONE[4] = {523.25f, 659.25f, 783.99f, 1046.50f};
        int k = sphereTickIndex++ & 3;
        playSound(TONE[k], TONE[k] * 1.08f, 120, 0.028f, 4, 2);
        playSound(TONE[k] * 0.5f, TONE[k] * 0.54f, 150, 0.018f, 0, 1);
    }
    void sndUpgradeBurst() {
        playSound(62.0f, 28.0f, 620, 0.24f, 0, 0);
        playSound(1800.0f, 240.0f, 380, 0.075f, 6, 2);
        playSound(523.25f, 1046.50f, 300, 0.045f, 4, 2);
        playSound(1046.50f, 2093.00f, 240, 0.020f, 0, 2);
    }
    void sndUpgradeComplete() {
        static const float CHIME[4] = {523.25f, 659.25f, 783.99f, 1046.50f};
        for (int i = 0; i < 4; ++i)
            playSound(CHIME[i], CHIME[i] * 1.01f, 420 - i * 35, 0.034f - i * 0.004f, 4, 2);
        playSound(130.81f, 65.41f, 420, 0.035f, 0, 0);
    }

    // ---- 第二章结尾 · 僚机 / 井种 / 失去（v1.2.31）----
    // 僚机锁定：高频收束音 + 短促锁定确认
    void sndWingmanLock() {
        playSound(720.0f, 1720.0f, 220, 0.034f, 4, 2);
        playSound(1440.0f, 2200.0f, 120, 0.012f, 0, 2);
    }
    // 僚机激光：中频脉冲 + 低频托底 + 细碎电流
    void sndWingmanLaser() {
        playSound(1380.0f, 320.0f, 380, 0.052f, 4, 2);
        playSound(180.0f, 90.0f, 320, 0.045f, 3, 0);
        playSound(2800.0f, 900.0f, 240, 0.020f, 6, 2);
    }
    // 井种诞生：极低频下潜 + 长尾噪声，像整间实验室在往下沉
    void sndGravityBirth() {
        playSound(38.0f, 24.0f, 1800, 0.22f, 3, 0);
        playSound(96.0f, 50.0f, 1500, 0.080f, 0, 0);
        playSound(2600.0f, 1400.0f, 900, 0.018f, 6, 2);
    }
    // 引力脉冲：每次吸力增强的闷响
    void sndGravityPulse() {
        playSound(46.0f, 30.0f, 430, 0.100f, 0, 0);
        playSound(210.0f, 118.0f, 300, 0.022f, 3, 1);
        playSound(880.0f, 420.0f, 180, 0.010f, 6, 2);
    }
    // 全推力拉扯：发动机过载的金属呻吟
    void sndGravityStrain() {
        playSound(72.0f, 126.0f, 260, 0.048f, 3, 0);
        playSound(320.0f, 190.0f, 180, 0.018f, 6, 2);
    }
    // 心跳：两下低频，慢而稳
    void sndHeartbeat() {
        playSound(58.0f, 42.0f, 180, 0.170f, 1, 0);
        playSound(52.0f, 37.0f, 230, 0.110f, 1, 0);
    }
    // 银铃：母亲留下的那枚铃铛（纯正弦高音 + 两次泛音）
    void sndBell() {
        playSound(2637.0f, 2637.0f, 1500, 0.018f, 0, 2);
        playSound(3951.0f, 3951.0f, 900, 0.007f, 0, 2);
        playSound(1318.5f, 1318.5f, 700, 0.011f, 0, 2);
    }
    // 黑洞坍缩：高频瞬间抽干 + 低频闷爆
    void sndBlackHoleCollapse() {
        playSound(1800.0f, 40.0f, 900, 0.240f, 3, 0);
        playSound(300.0f, 58.0f, 700, 0.100f, 5, 0);
        playSound(5200.0f, 800.0f, 500, 0.020f, 6, 2);
        playSound(44.0f, 22.0f, 620, 0.150f, 2, 0);
    }
    // 回收通讯设备：磁锁接合 + 系统确认
    void sndCommsBeam() {
        playSound(520.0f, 780.0f, 260, 0.034f, 4, 2);
        playSound(1040.0f, 1560.0f, 200, 0.014f, 0, 2);
        playSound(130.0f, 98.0f, 300, 0.026f, 0, 0);
    }
    // 实验室应急红灯脉冲
    void sndAlarmPulse() {
        playSound(880.0f, 440.0f, 120, 0.013f, 1, 1);
        playSound(440.0f, 220.0f, 90, 0.008f, 0, 1);
    }

    // ---- 第二章结尾过场：与画面事件同步的一次性音效（v1.2.31.1）----
    // 大爆炸：低频下潜 + 噪声冲击 + 金属撕裂 + 碎片雨（与实验室爆开同时）
    void sndCutsceneBlast() {
        playSound(58.0f, 18.0f, 1600, 0.26f, 0, 0);
        playSound(240.0f, 40.0f, 1200, 0.12f, 2, 0);
        playSound(900.0f, 120.0f, 700, 0.070f, 6, 1);
        playSound(3200.0f, 500.0f, 420, 0.028f, 6, 2);
        playSound(70.0f, 30.0f, 900, 0.140f, 3, 0);
    }
    // 金属结构呻吟：受热/受力的长共鸣
    void sndMetalGroan() {
        playSound(46.0f, 38.0f, 900, 0.070f, 3, 0);
        playSound(180.0f, 120.0f, 650, 0.028f, 6, 0);
        playSound(560.0f, 340.0f, 420, 0.010f, 0, 1);
    }
    // 穹顶玻璃爆开：高频碎裂 + 大量细片下落
    void sndGlassBlowout() {
        playSound(4200.0f, 900.0f, 520, 0.060f, 6, 2);
        playSound(1800.0f, 2400.0f, 360, 0.030f, 4, 2);
        for (int i = 0; i < 4; ++i) {
            playSound(2400.0f + i * 430.0f, 1600.0f + i * 220.0f, 90, 0.014f, 0, 2);
        }
    }
    // 碎片雨：连续的落石/金属撞击
    void sndDebrisRain() {
        playSound(120.0f, 60.0f, 260, 0.070f, 6, 0);
        playSound(320.0f, 140.0f, 160, 0.024f, 3, 1);
        playSound(900.0f, 300.0f, 90, 0.012f, 6, 2);
    }
    // 引力上扬：进入井种/慢镜头前的 2 秒上升音
    void sndGravityRiser() {
        playSound(44.0f, 180.0f, 2200, 0.120f, 3, 0);
        playSound(220.0f, 880.0f, 2000, 0.040f, 0, 1);
        playSound(1400.0f, 2600.0f, 1600, 0.012f, 6, 2);
    }
    // 结构断裂：短促的金属爆裂声
    void sndHullCrack() {
        playSound(80.0f, 40.0f, 220, 0.090f, 6, 0);
        playSound(1900.0f, 600.0f, 110, 0.022f, 6, 2);
        playSound(240.0f, 90.0f, 180, 0.030f, 3, 1);
    }
    // 内爆：史诗级低频抽吸 + 噪声喷发 + 高频余辉
    void sndImplosion() {
        playSound(120.0f, 20.0f, 1900, 0.280f, 3, 0);
        playSound(46.0f, 16.0f, 1500, 0.200f, 0, 0);
        playSound(2600.0f, 300.0f, 900, 0.030f, 6, 2);
        playSound(180.0f, 60.0f, 1100, 0.080f, 2, 0);
    }
    // 磁锁：金属吸附贴合 + 电磁嗡鸣
    void sndMagLock() {
        playSound(150.0f, 90.0f, 220, 0.060f, 5, 0);
        playSound(880.0f, 660.0f, 280, 0.020f, 4, 2);
        playSound(60.0f, 60.0f, 420, 0.030f, 0, 0);
    }
    // 通讯阵列上线：上行双音确认
    void sndSignalLock() {
        playSound(760.0f, 1140.0f, 160, 0.030f, 4, 2);
        playSound(1140.0f, 1520.0f, 240, 0.020f, 0, 2);
    }
    // 火焰噼啪：短促的随机噪声点
    void sndFireCrackle() {
        playSound(700.0f + (noiseState % 900), 300.0f, 40, 0.016f, 6, 2);
        playSound(120.0f, 80.0f, 70, 0.010f, 6, 1);
    }
    // 推进器过载：短促的喷流爆发
    void sndThrusterBurst() {
        playSound(90.0f, 140.0f, 180, 0.040f, 6, 0);
        playSound(300.0f, 180.0f, 120, 0.016f, 3, 1);
    }

    // ==================== 第三章 · 镜宫（The Glass Palace）SFX ====================
    // 统一音色身份：D 调玻璃/棱镜。锁定/充能/开火语汇用 D6–A6–D7 空五度与玻璃泛音；
    // 钥匙/宝箱/棱镜炮用 D 大调小 fanfare（与过场/余晖的苦甜大调呼应）；镜像/暗布丽莎
    // 用低、空、微失真的方波+锯齿。所有音效短促、峰值克制，可叠加在 5 场景 BGM 之上。

    // 棱镜锁定：玻璃 ping（D6–A6–D7 空五度 + 高频泛音）；重置充能 tick 阶梯。
    void sndPrismLock() {
        ch3PrismTickIndex = 0;
        static const SfxEvent E[] = {
            {0,  1174.66f, 1318.51f, 150, 0.050f, 4, 2},  // D6 三角
            {0,  1760.00f, 1760.00f, 200, 0.036f, 0, 2},  // A6 正弦
            {0,  2349.32f, 2637.02f, 240, 0.020f, 0, 2},  // D7→E7 泛音
            {0,   587.33f,  880.00f, 120, 0.026f, 4, 1},  // D5 体
            {25, 3520.00f, 3520.00f,  90, 0.010f, 0, 2},  // 玻璃闪
        };
        playEvents(E, 5);
    }

    // 充能 tick：2 秒锁定期间周期调用（每 0.4 s 一次 = 4 次）；D 小调五声阶梯逐级上行
    // （D5–F5–G5–A5–C6–D6–F6–A6；8 级后保持最高）、音量微增。
    void sndPrismTick() {
        static const float TONE[8] = {
            587.33f, 698.46f, 783.99f, 880.00f, 1046.50f, 1174.66f, 1396.91f, 1760.00f
        };
        const int k = ch3PrismTickIndex < 7 ? ch3PrismTickIndex : 7;
        if (ch3PrismTickIndex < 8) ch3PrismTickIndex++;
        const float amp = 0.018f + 0.0026f * k;
        playSound(TONE[k], TONE[k] * 1.02f, 26, amp, 4, 2);
        playSound(TONE[k] * 2.0f, TONE[k] * 2.0f, 11, amp * 0.32f, 0, 2);
        playSound(587.33f, 587.33f, 14, 0.008f, 0, 1);   // 低频锚点
    }

    // 棱镜炮：巨大的棱镜能量炮（低频炮膛 + 上行 zing + 光束 + 玻璃碎片 + 后置回响）。
    void sndPrismFire() {
        ch3PrismTickIndex = 0;
        static const SfxEvent E[] = {
            {0,    62.00f,   28.00f, 460, 0.230f, 0, 0},   // 低频炮膛
            {0,   180.00f,   55.00f, 330, 0.090f, 5, 0},   // 中低推力
            {0,   160.00f,   52.00f, 380, 0.085f, 2, 0},   // 底噪
            {0,  1400.00f, 3400.00f, 260, 0.060f, 4, 2},   // 棱镜上行 zing
            {0,  2600.00f,  520.00f, 420, 0.100f, 6, 2},   // 光束噪声
            {0,   440.00f,  880.00f, 180, 0.048f, 4, 1},   // 能量体
            {0,  5200.00f, 1800.00f, 220, 0.030f, 2, 2},   // 玻璃碎片
            {0,  2349.32f, 3520.00f, 240, 0.028f, 0, 2},   // D7 泛音
            {70, 1174.66f, 1760.00f, 320, 0.030f, 0, 2},   // 后置回响 ping
        };
        playEvents(E, 9);
    }

    // 自动锁转移（击杀后锁定下一个目标）：上行双 ping（D6→A6→D7）；重置 tick 阶梯。
    void sndPrismChain() {
        ch3PrismTickIndex = 0;
        SfxVariant v = nextSfxVariant(SVAR_PRISM_CHAIN);
        const float r = sfxPitchRatio(v), g = sfxVolGain(v);
        static const SfxEvent E[] = {
            {0,   1174.66f, 1760.00f, 110, 0.046f, 4, 2},
            {85,  1760.00f, 2349.32f, 140, 0.050f, 4, 2},
            {170, 2349.32f, 3520.00f, 220, 0.030f, 0, 2},
            {85,   880.00f, 1174.66f, 120, 0.028f, 0, 1},
            {0,   4200.00f, 2600.00f,  40, 0.008f, 2, 2},
        };
        SfxEvent adj[5];
        for (int i = 0; i < 5; ++i) {
            adj[i] = E[i];
            adj[i].freq = E[i].freq * r;
            adj[i].sweepEnd = E[i].sweepEnd * r;
            adj[i].vol = E[i].vol * g;
        }
        playEvents(adj, 5);
    }

    // 充能炮命中爆发：冲击 + 玻璃碎裂环 + 高频余辉。
    void sndPrismImpact() {
        SfxVariant v = nextSfxVariant(SVAR_PRISM_IMPACT);
        const float r = sfxPitchRatio(v), g = sfxVolGain(v);
        static const SfxEvent E[] = {
            {0,    180.00f,   56.00f, 210, 0.150f, 0, 0},
            {0,   2600.00f,  700.00f, 190, 0.085f, 6, 2},
            {0,    900.00f, 2200.00f, 130, 0.055f, 4, 2},
            {0,   4200.00f, 1800.00f, 130, 0.036f, 2, 2},
            {55,  1760.00f, 1174.66f, 200, 0.036f, 0, 2},
            {110, 2637.02f, 1760.00f, 230, 0.022f, 0, 2},
        };
        SfxEvent adj[6];
        for (int i = 0; i < 6; ++i) {
            adj[i] = E[i];
            adj[i].freq = E[i].freq * r;
            adj[i].sweepEnd = E[i].sweepEnd * r;
            adj[i].vol = E[i].vol * g;
        }
        playEvents(adj, 6);
    }

    // 锁定取消/丢失：柔和下行 blip。
    void sndLockBreak() {
        ch3PrismTickIndex = 0;
        SfxVariant v = nextSfxVariant(SVAR_LOCK_BREAK);
        const float r = sfxPitchRatio(v), g = sfxVolGain(v);
        playSound(880.00f * r, 440.00f * r, 140, 0.040f * g, 4, 2);
        playSound(587.33f * r, 293.66f * r, 170, 0.036f * g, 0, 1);
        playSound(1760.00f * r, 880.00f * r, 100, 0.018f * g, 0, 2);
    }

    // 小钥匙：两音上行玻璃铃（D6→A6→D7）+ 金属钥匙轻响。
    void sndKey() {
        static const SfxEvent E[] = {
            {0,   1174.66f, 1174.66f, 100, 0.044f, 4, 2},  // D6
            {0,    440.00f,  440.00f,  80, 0.028f, 0, 1},  // A4 体
            {70,  1760.00f, 1760.00f, 140, 0.048f, 4, 2},  // A6
            {140, 2349.32f, 2349.32f, 190, 0.026f, 0, 2},  // D7
            {0,   3600.00f, 2400.00f,  60, 0.012f, 6, 2},  // 钥匙金属
        };
        playEvents(E, 5);
    }

    // 大钥匙：更重更长的 D 大调上行 fanfare（A4–D5–F#5–A5–D6）+ 低音落地。
    void sndBigKey() {
        static const SfxEvent E[] = {
            {0,    73.42f,  36.71f, 460, 0.130f, 0, 0},    // D2 落地
            {0,   293.66f, 146.83f, 300, 0.060f, 4, 1},    // D4 体
            {0,   440.00f, 440.00f, 230, 0.052f, 4, 2},    // A4
            {110, 587.33f, 587.33f, 250, 0.056f, 4, 2},    // D5
            {220, 739.99f, 739.99f, 270, 0.056f, 4, 2},    // F#5
            {330, 880.00f, 880.00f, 290, 0.056f, 4, 2},    // A5
            {440, 1174.66f, 1174.66f, 460, 0.062f, 4, 2},  // D6
            {440, 1760.00f, 1760.00f, 520, 0.024f, 0, 2},  // A6
            {520, 2349.32f, 2349.32f, 460, 0.016f, 0, 2},  // D7
            {0,   2000.00f,  600.00f, 160, 0.018f, 6, 2},  // 锁扣/金属
        };
        playEvents(E, 10);
    }

    // 宝箱开启：盖启机械 + 气流 + 轻铃。
    void sndChest() {
        static const SfxEvent E[] = {
            {0,    150.00f,   82.00f, 100, 0.070f, 4, 1},   // 盖启机械
            {0,    900.00f,  280.00f, 170, 0.048f, 6, 1},   // 摩擦/气流
            {50,  1174.66f, 1174.66f, 150, 0.034f, 0, 2},   // D6
            {110, 1760.00f, 1760.00f, 220, 0.032f, 0, 2},   // A6
            {170, 2349.32f, 2349.32f, 280, 0.018f, 0, 2},   // D7
            {0,    500.00f,  760.00f, 110, 0.022f, 4, 1},   // 木响
        };
        playEvents(E, 6);
    }

    // 棱镜炮获得：约 1.0 s 的 D 大调 fanfare（D–F#–A–D–F#–D + 高频玻璃泛音）。
    // 与 sndBigKey 区分：更快、更亮、结尾更高更长的玻璃余辉。
    void sndCannonGet() {
        static const SfxEvent E[] = {
            {0,     73.42f,  36.71f, 380, 0.090f, 0, 0},   // D2 底
            {0,    146.83f,  73.42f, 340, 0.050f, 4, 1},   // D3
            {0,    293.66f, 293.66f, 240, 0.040f, 4, 2},   // D4
            {0,    587.33f, 587.33f, 220, 0.058f, 4, 2},   // D5
            {105,  739.99f, 739.99f, 230, 0.058f, 4, 2},   // F#5
            {210,  880.00f, 880.00f, 240, 0.060f, 4, 2},   // A5
            {315, 1174.66f, 1174.66f, 320, 0.062f, 4, 2},  // D6
            {420, 1479.98f, 1479.98f, 360, 0.040f, 0, 2},  // F#6
            {525, 2349.32f, 2349.32f, 480, 0.030f, 0, 2},  // D7
            {525, 1760.00f, 1760.00f, 480, 0.022f, 0, 2},  // A6
            {315,  293.66f,  587.33f, 260, 0.040f, 4, 1},  // D4 上行体
            {420, 5200.00f, 2200.00f, 500, 0.018f, 6, 2},  // 玻璃余辉
            {0,   2000.00f,  800.00f, 200, 0.020f, 6, 2},  // 取出机械感
        };
        playEvents(E, 13);
    }

    // 通用物品小 fanfare（可选；比 sndCannonGet 短：D–A–D 三音 + 铃）。
    void sndItemFanfare() {
        static const SfxEvent E[] = {
            {0,   587.33f, 587.33f, 180, 0.050f, 4, 2},
            {90,  880.00f, 880.00f, 180, 0.050f, 4, 2},
            {180, 1174.66f, 1174.66f, 320, 0.052f, 4, 2},
            {260, 1760.00f, 1760.00f, 340, 0.022f, 0, 2},
            {180, 293.66f, 440.00f, 220, 0.030f, 0, 1},
        };
        playEvents(E, 5);
    }

    // 钥匙/大钥匙开门：机械解锁 + 上行玻璃确认。
    void sndDoorUnlock() {
        static const SfxEvent E[] = {
            {0,    250.00f,   90.00f, 140, 0.080f, 6, 0},   // 门闩落地
            {0,    120.00f,   60.00f, 190, 0.090f, 0, 0},   // 低闷
            {0,    440.00f,  660.00f, 170, 0.034f, 4, 1},   // 齿轮上行
            {90,   660.00f,  990.00f, 170, 0.028f, 4, 2},
            {160, 1174.66f, 1760.00f, 240, 0.032f, 0, 2},   // 解锁确认
            {160, 2349.32f, 2349.32f, 220, 0.014f, 0, 2},   // 玻璃亮音
            {0,    600.00f, 1200.00f, 130, 0.016f, 6, 1},   // 气压/滑动
        };
        playEvents(E, 7);
    }

    // 门锁拒绝/封印：两下闷响 + 下行短音，不刺耳。
    void sndDoorDenied() {
        static const SfxEvent E[] = {
            {0,   92.00f,   58.00f, 110, 0.120f, 0, 0},
            {0,  140.00f,  100.00f,  90, 0.040f, 5, 1},
            {95,  78.00f,   50.00f, 130, 0.105f, 0, 0},
            {95, 110.00f,   80.00f,  80, 0.030f, 4, 1},
            {95, 220.00f, 146.83f, 150, 0.032f, 4, 1},   // 下行提示
        };
        playEvents(E, 5);
    }

    // 玻璃瓮/陶罐破碎：清脆碎裂 + 碎片落地。
    void sndPot() {
        static const SfxEvent E[] = {
            {0,   3200.00f, 1400.00f, 150, 0.070f, 6, 2},
            {0,   1800.00f,  900.00f,  70, 0.042f, 4, 2},
            {0,    200.00f,   90.00f,  70, 0.045f, 0, 1},
            {40,  2400.00f, 3600.00f,  80, 0.024f, 2, 2},
            {70,  1400.00f, 1100.00f,  90, 0.020f, 0, 2},
            {120, 1900.00f, 1500.00f,  90, 0.016f, 0, 2},
            {170, 2600.00f, 2000.00f,  80, 0.012f, 0, 2},
            {200, 1000.00f,  700.00f,  60, 0.010f, 4, 2},
        };
        playEvents(E, 8);
    }

    // 能量触发碎片拾取：明亮上行玻璃 shimmer（比其它拾取更高、更空灵）。
    void sndShard() {
        static const SfxEvent E[] = {
            {0,    587.33f,  587.33f, 150, 0.030f, 4, 1},
            {0,   1174.66f, 1174.66f, 220, 0.046f, 0, 2},
            {65,  1760.00f, 1760.00f, 220, 0.042f, 0, 2},
            {130, 2349.32f, 2349.32f, 260, 0.036f, 0, 2},
            {195, 2637.02f, 3520.00f, 340, 0.026f, 0, 2},
            {0,   4200.00f, 3000.00f, 260, 0.012f, 6, 2},  // 玻璃微光
            {130, 1174.66f, 1760.00f, 300, 0.020f, 4, 2},  // 柔和上行托底
        };
        playEvents(E, 7);
    }

    // 能量脉冲冲击波（碎片拾取全屏冲击 / 脉冲释放的大号变体）。
    void sndShardPulse() {
        static const SfxEvent E[] = {
            {0,     73.42f,  34.00f, 520, 0.210f, 0, 0},
            {0,    150.00f,  60.00f, 380, 0.075f, 5, 0},
            {0,    400.00f, 1600.00f, 280, 0.048f, 4, 1},
            {0,   1600.00f, 3200.00f, 300, 0.034f, 0, 2},
            {0,   3800.00f, 1400.00f, 420, 0.046f, 6, 2},
            {0,   1174.66f, 1760.00f, 240, 0.044f, 4, 2},
            {90,  2349.32f, 3520.00f, 380, 0.026f, 0, 2},
            {180, 1760.00f, 2637.02f, 320, 0.016f, 0, 2},
        };
        playEvents(E, 8);
    }

    // 大镜面碎裂（Boss 死亡/过场）：低频冲击 + 玻璃碎片级联 + 长余辉（约 1.2 s）。
    void sndMirrorShatter() {
        static const SfxEvent E[] = {
            {0,     90.00f,   30.00f, 900, 0.200f, 0, 0},  // 下潜冲击
            {0,    180.00f,   80.00f, 520, 0.070f, 5, 0},  // 结构断裂
            {0,   2400.00f,  600.00f, 720, 0.100f, 6, 2},  // 玻璃爆裂
            {0,   5200.00f, 1800.00f, 520, 0.060f, 2, 2},  // 高频碎片
            {0,   2637.02f, 1318.51f, 620, 0.026f, 0, 2},  // 玻璃余辉
            {70,  3200.00f, 2200.00f, 150, 0.032f, 0, 2},
            {140, 4200.00f, 3000.00f, 140, 0.028f, 0, 2},
            {210, 2800.00f, 2000.00f, 180, 0.026f, 4, 2},
            {290, 5200.00f, 3800.00f, 200, 0.022f, 0, 2},
            {380, 3600.00f, 2600.00f, 260, 0.020f, 0, 2},
            {480, 4400.00f, 3200.00f, 240, 0.016f, 0, 2},
            {120,  190.00f,  120.00f, 320, 0.045f, 4, 1},  // 大块落地
            {260,  140.00f,   80.00f, 240, 0.036f, 4, 1},
        };
        playEvents(E, 13);
    }

    // 镜面涟漪 / 暗布丽莎浮现：空灵上行玻璃 swell + 低频暗涌（约 0.8 s）。
    void sndMirrorRipple() {
        static const SfxEvent E[] = {
            {0,    55.00f,   70.00f, 650, 0.065f, 0, 0},   // 低频暗涌
            {0,   300.00f,  700.00f, 520, 0.040f, 0, 1},
            {0,   220.00f,  440.00f, 470, 0.034f, 4, 1},
            {0,   880.00f,  660.00f, 430, 0.030f, 0, 2},
            {0,  1760.00f, 1320.00f, 620, 0.018f, 0, 2},
            {120,  600.00f, 2400.00f, 520, 0.024f, 6, 2},
            {240, 2349.32f, 1760.00f, 620, 0.014f, 0, 2},
        };
        playEvents(E, 7);
    }

    // ========================================================================
    // 第三章 1A 巨镜 / 1B 水晶机关（2026-12 改版）
    //   镜：激活 → 红眼 → 猛击/裂纹 → 黑影遁入 → 能量管线 → 门点亮
    //   水晶：命中（音高随 20 发爬升）→ 打满 → 已满无效 → 能量消散回收
    //         光子抵达 → 心脏觉醒 → 加速旋转 → 分裂 / 聚合 → 北门点亮
    // ========================================================================
    void sndMirrorActivate() {
        static const SfxEvent E[] = {
            {0,    55.00f,   62.00f, 700, 0.080f, 0, 0},   // 深镜暗涌
            {0,   220.00f,  330.00f, 500, 0.032f, 4, 1},
            {40,  440.00f,  660.00f, 380, 0.026f, 0, 2},
            {120, 660.00f,  990.00f, 420, 0.020f, 0, 2},
            {220, 880.00f, 1320.00f, 500, 0.016f, 0, 2},
        };
        playEvents(E, 5);
    }

    // 红眼睁开：低频下坠 + 金属/玻璃锐响（与普通镜面涟漪明显区分）。
    void sndMirrorEyes() {
        static const SfxEvent E[] = {
            {0,    92.00f,   46.00f, 420, 0.160f, 0, 0},
            {0,   146.83f,  110.00f, 300, 0.080f, 5, 1},
            {0,  1760.00f, 2349.32f, 220, 0.052f, 1, 2},
            {60, 1174.66f,  880.00f, 280, 0.036f, 0, 2},
            {120, 587.33f,  440.00f, 320, 0.028f, 4, 1},
        };
        playEvents(E, 5);
    }

    // 黑影猛击：闷响冲击 + 玻璃开裂（比 sndMirrorShatter 短、不表现整面碎开）。
    void sndMirrorPunch() {
        static const SfxEvent E[] = {
            {0,     70.00f,   28.00f, 520, 0.230f, 0, 0},
            {0,    160.00f,   60.00f, 300, 0.110f, 5, 0},
            {8,   1400.00f,  500.00f, 420, 0.090f, 2, 2},
            {8,   2400.00f,  900.00f, 300, 0.060f, 6, 2},
            {30,   900.00f,  600.00f, 160, 0.040f, 4, 2},
            {55,  3200.00f, 2400.00f, 220, 0.028f, 0, 2},
            {80,  1800.00f, 1400.00f, 240, 0.020f, 0, 2},
            {120, 1200.00f,  900.00f, 300, 0.020f, 4, 2},
        };
        playEvents(E, 8);
    }

    // 黑影往镜子深处跑去（渐远、被玻璃吞没）。
    void sndMirrorShadow() {
        static const SfxEvent E[] = {
            {0,    700.00f,  180.00f, 420, 0.050f, 6, 1},
            {0,    320.00f,   90.00f, 500, 0.060f, 5, 0},
            {80,   500.00f,  160.00f, 360, 0.030f, 6, 2},
            {200,  220.00f,   80.00f, 420, 0.035f, 0, 0},
        };
        playEvents(E, 4);
    }

    // 能量管线开始充能（镜子 → 北门）。
    void sndMirrorConduitStart() {
        static const SfxEvent E[] = {
            {0,   110.00f,  220.00f, 400, 0.105f, 0, 0},
            {0,   220.00f,  440.00f, 360, 0.060f, 4, 1},
            {0,   440.00f,  660.00f, 320, 0.030f, 4, 2},
            {80,  880.00f, 1320.00f, 280, 0.022f, 0, 2},
        };
        playEvents(E, 4);
    }

    // 能量抵达北门：门被点亮。
    void sndConduitDone() {
        static const SfxEvent E[] = {
            {0,    220.00f,  440.00f, 240, 0.100f, 4, 1},
            {0,    440.00f,  880.00f, 220, 0.070f, 4, 2},
            {70,   880.00f, 1320.00f, 260, 0.055f, 0, 2},
            {140, 1320.00f, 1760.00f, 320, 0.040f, 0, 2},
            {0,    120.00f,  180.00f, 300, 0.080f, 0, 0},
        };
        playEvents(E, 5);
    }

    // 命中未满的水晶20：step=1..20，音高逐发爬升，越打越亮（20 发后转 sndCrystalFull）。
    void sndCrystalHit(int step) {
        if (step < 1) step = 1;
        if (step > 20) step = 20;
        SfxVariant v = nextSfxVariant(SVAR_CRYSTAL_HIT);
        const float r = sfxPitchRatio(v), g = sfxVolGain(v);
        float f = 329.63f * std::pow(2.0f, 0.75f * (float)(step - 1) / 19.0f) * r;
        playSound(f, f * 1.03f, 26, 0.070f * g, 4, 2);
        playSound(f * 2.0f, f * 1.70f, 16, 0.024f * g, 0, 2);
        playSound(110.0f * r, 90.0f * r, 18, 0.030f * g, 0, 1);
    }

    // 水晶20 打满 20/20：上行三连音 + 玻璃余辉。
    void sndCrystalFull() {
        static const SfxEvent E[] = {
            {0,    587.33f,  587.33f, 160, 0.060f, 4, 2},
            {60,   739.99f,  739.99f, 160, 0.060f, 4, 2},
            {120,  880.00f,  880.00f, 240, 0.070f, 4, 2},
            {180, 1174.66f, 1760.00f, 320, 0.050f, 0, 2},
            {0,    220.00f,  330.00f, 260, 0.060f, 0, 1},
        };
        playEvents(E, 5);
    }

    // 攻击已打满的水晶20：无效 / 锁定（闷、短、不爬升）。
    void sndCrystalLocked() {
        SfxVariant v = nextSfxVariant(SVAR_CRYSTAL_LOCKED);
        const float r = sfxPitchRatio(v), g = sfxVolGain(v);
        playSound(180.0f * r, 130.0f * r, 70, 0.070f * g, 5, 1);
        playSound(420.0f * r, 320.0f * r, 45, 0.035f * g, 2, 1);
        playSound(140.0f * r, 110.0f * r, 60, 0.035f * g, 0, 1);
    }

    // 停火 / 改打另一枚 → 能量消散、光子退回（快速下行）。
    void sndCrystalDrain() {
        static const SfxEvent E[] = {
            {0,    880.00f,  220.00f, 340, 0.055f, 0, 2},
            {0,    660.00f,  160.00f, 380, 0.040f, 6, 2},
            {60,   587.33f,  146.83f, 320, 0.036f, 4, 1},
            {120,  220.00f,   90.00f, 300, 0.035f, 0, 0},
        };
        playEvents(E, 4);
    }

    // 一颗光子抵达水晶8（轻、亮；左右管线略分音高）。
    void sndPhotonArrive(int pipe) {
        SfxVariant v = nextSfxVariant(SVAR_PHOTON_ARRIVE);
        const float r = sfxPitchRatio(v), g = sfxVolGain(v);
        float f = ((pipe == 1) ? 987.77f : 880.00f) * r;
        playSound(f, f * 1.02f, 22, 0.038f * g, 0, 2);
        playSound(f * 2.0f, f * 2.0f, 12, 0.014f * g, 0, 2);
    }

    // 两枚水晶20 充满、水晶8 觉醒（大和弦 + 低频展开）。
    void sndCrystalAwaken() {
        static const SfxEvent E[] = {
            {0,     73.42f,  110.00f, 600, 0.160f, 0, 0},
            {0,    146.83f,  220.00f, 450, 0.070f, 0, 1},
            {0,    293.66f,  440.00f, 420, 0.050f, 4, 1},
            {60,   587.33f,  880.00f, 420, 0.055f, 0, 2},
            {140,  880.00f, 1174.66f, 500, 0.045f, 0, 2},
            {240, 1174.66f, 1760.00f, 600, 0.036f, 0, 2},
            {0,   1800.00f,  900.00f, 400, 0.035f, 6, 2},
        };
        playEvents(E, 7);
    }

    // 进入范围1：水晶8 加速旋转。
    void sndCrystalSpinUp() {
        static const SfxEvent E[] = {
            {0,   300.00f,  900.00f, 260, 0.060f, 6, 1},
            {0,   220.00f,  440.00f, 300, 0.060f, 0, 1},
            {80,  660.00f, 1320.00f, 200, 0.030f, 4, 2},
        };
        playEvents(E, 3);
    }

    // 进入范围2：分裂成 8 个三棱锥。
    void sndCrystalSplit() {
        static const SfxEvent E[] = {
            {0,   1174.66f, 2349.32f, 260, 0.060f, 0, 2},
            {0,    180.00f,  420.00f, 280, 0.070f, 4, 1},
            {40,  1760.00f, 2637.02f, 220, 0.035f, 0, 2},
            {90,  2349.32f, 3520.00f, 240, 0.024f, 0, 2},
        };
        playEvents(E, 4);
    }

    // 离开范围2：8 个三棱锥重新聚合。
    void sndCrystalReform() {
        static const SfxEvent E[] = {
            {0,   2637.02f, 1174.66f, 260, 0.036f, 0, 2},
            {50,  1760.00f,  880.00f, 240, 0.036f, 0, 2},
            {120,  293.66f,  587.33f, 280, 0.055f, 4, 1},
            {160,  587.33f,  587.33f, 240, 0.030f, 0, 2},
        };
        playEvents(E, 4);
    }

    // 暗布丽莎语音 blip：低、空、微失真（方波 + 锯齿 + 低八度正弦），与 sndBryssaTalk 明显区分。
    void sndDarkBryssaTalk() {
        static const float BASE[4] = {146.83f, 138.59f, 155.56f, 130.81f};  // D3 / C#3 / Eb3 / C3
        const float b = BASE[ch3DarkTalkIndex++ & 3];
        playSound(b * 1.31f, b * 0.92f, 26, 0.042f, 1, 1);   // 空腔方波
        playSound(b,         b * 0.72f, 36, 0.050f, 5, 0);   // 失真锯齿主体
        playSound(b * 2.0f,  b * 1.52f, 20, 0.020f, 4, 1);   // 喉音三角
        playSound(b * 0.5f,  b * 0.42f, 30, 0.030f, 0, 0);   // 低八度体
        playSound(520.00f,   300.00f,   16, 0.010f, 6, 2);   // 镜面噪声齿
    }

    // Boss 激光预警：约 0.8 s 上行充能 + 三下高频警示脉冲。
    void sndBossLaserCharge() {
        static const SfxEvent E[] = {
            {0,     60.00f,  150.00f, 720, 0.085f, 0, 0},
            {0,    180.00f, 1400.00f, 740, 0.060f, 5, 1},
            {0,    240.00f, 1800.00f, 740, 0.044f, 4, 2},
            {0,    400.00f, 3200.00f, 800, 0.020f, 6, 2},
            {0,   1320.00f, 1320.00f,  80, 0.028f, 0, 2},
            {200, 1320.00f, 1320.00f,  80, 0.032f, 0, 2},
            {400, 1760.00f, 1760.00f, 100, 0.036f, 0, 2},
        };
        playEvents(E, 7);
    }

    // Boss 镜面激光扫射：持续能量束（低频托底 + 锯齿/玻璃中频 + 高频扫动）。
    void sndBossLaser() {
        static const SfxEvent E[] = {
            {0,   140.00f,   68.00f, 700, 0.140f, 5, 0},
            {0,   180.00f,   90.00f, 640, 0.090f, 0, 0},
            {0,   900.00f,  300.00f, 540, 0.062f, 5, 1},
            {0,  2800.00f,  800.00f, 500, 0.045f, 6, 2},
            {0,  1760.00f,  880.00f, 420, 0.030f, 4, 2},
            {0,  3500.00f, 1200.00f, 520, 0.022f, 0, 2},
        };
        playEvents(E, 6);
    }

    // Boss 传送/阶段切换：快速上扫玻璃 whoosh + 移相泛音。
    void sndBossTeleport() {
        static const SfxEvent E[] = {
            {0,     70.00f,   40.00f, 260, 0.070f, 0, 0},
            {0,    600.00f, 5000.00f, 260, 0.048f, 2, 2},
            {0,    300.00f, 2400.00f, 270, 0.044f, 4, 2},
            {0,    150.00f,  600.00f, 290, 0.058f, 0, 1},
            {0,   3000.00f, 6000.00f, 200, 0.020f, 0, 2},
            {110, 2637.02f, 3520.00f, 300, 0.020f, 0, 2},
        };
        playEvents(E, 6);
    }

    // 红心拾取：温暖三音上行（F#5–A5–D6）+ 轻低音体。
    void sndHeart() {
        static const SfxEvent E[] = {
            {0,   739.99f,  739.99f, 120, 0.044f, 4, 2},
            {85,  880.00f,  880.00f, 120, 0.046f, 4, 2},
            {170, 1174.66f, 1174.66f, 200, 0.050f, 4, 2},
            {250, 1760.00f, 1760.00f, 220, 0.022f, 0, 2},
            {0,   293.66f,  293.66f, 110, 0.028f, 0, 1},
        };
        playEvents(E, 5);
    }

    // 地板机关压下：机械钝响 + 短促确认。
    void sndPlate() {
        static const SfxEvent E[] = {
            {0,   180.00f,   90.00f,  95, 0.090f, 0, 0},
            {0,   900.00f,  400.00f,  45, 0.030f, 4, 1},
            {0,   250.00f,  120.00f,  75, 0.032f, 6, 1},
            {70,  660.00f,  880.00f, 100, 0.020f, 0, 2},
            {110, 880.00f, 1100.00f, 110, 0.016f, 0, 2},
        };
        playEvents(E, 5);
    }

    // 火盆点燃：气流爆燃 + 低频热浪 + 火舌噼啪（约 0.45 s）。
    void sndTorch() {
        static const SfxEvent E[] = {
            {0,    300.00f, 2400.00f, 340, 0.070f, 2, 2},
            {0,     90.00f,  160.00f, 280, 0.062f, 0, 0},
            {0,    300.00f,  700.00f, 190, 0.026f, 4, 1},
            {80,   600.00f,  200.00f,  45, 0.026f, 6, 1},
            {140, 1400.00f,  400.00f, 220, 0.032f, 6, 2},
            {210,  700.00f,  300.00f,  55, 0.020f, 6, 2},
        };
        playEvents(E, 6);
    }

    // 1J 伏击：双门砸落 + 地面震动 + Stalfos 从镜面升起（骨响上行）。
    void sndAmbush() {
        static const SfxEvent E[] = {
            {0,     70.00f,   35.00f, 280, 0.160f, 0, 0},  // 第一下门砸落
            {0,    200.00f,   60.00f, 230, 0.070f, 6, 0},
            {0,    110.00f,   70.00f, 160, 0.050f, 1, 0},
            {120,   64.00f,   32.00f, 300, 0.150f, 0, 0},  // 第二下
            {120,  160.00f,   50.00f, 250, 0.065f, 6, 0},
            {210,   40.00f,   90.00f, 320, 0.070f, 0, 1},  // 地面低鸣/升起
            {270,  300.00f,  900.00f, 270, 0.036f, 4, 2},
            {330, 1400.00f, 2200.00f, 180, 0.018f, 0, 2},  // 骨/玻璃喀哒
            {410, 1100.00f, 1600.00f, 160, 0.014f, 0, 2},
            {490,  700.00f, 1200.00f, 150, 0.012f, 0, 2},
            {560, 1760.00f, 1174.66f, 200, 0.014f, 4, 2},
        };
        playEvents(E, 11);
    }

    // 纯代码离线渲染巡检：覆盖三套乐谱切换与 48 声部压力混音。
    bool runSynthesisSelfTest() {
        if (!audioDev) {
            printf("[audio] synthesis test: SKIP (no SDL audio device)\n");
            return true;
        }
        SDL_PauseAudioDevice(audioDev, 1);
        SDL_LockAudioDevice(audioDev);
        bool oldBoss = bossMusicOn.load(), oldCh2 = ch2Bgm.load(), oldOff = bgmOff.load();
        bool oldStart = startBgm.load(), oldUpgrade = upgradeMusicOn.load();
        bool oldCh3 = ch3Bgm.load();
        int oldCh3Scene = ch3Scene.load();
        int oldIntensity = musicIntensity.load();
        int oldBgmVol = bgmVolume.load(), oldSfxVol = sfxVolume.load();
        int oldLow = eqLow.load(), oldMid = eqMid.load(), oldHigh = eqHigh.load();
        voiceClips.clear();
        activeSnd.clear();
        std::vector<PendingSfx> pendingBackup = pendingSnd;
        pendingSnd.clear();
        // 自检无 voice / 无事件 duck：包络归一为 1.0，保证各模式 RMS/峰值与改造前一致。
        const float oldDuckEnv = duckEnv, oldEventDuckEnv = eventDuckEnv;
        const float oldEventDuckDepth = eventDuckDepth, oldEventDuckRel = eventDuckReleaseAlpha;
        const int oldEventDuckHold = eventDuckHoldSamples;
        duckEnv = 1.0f; eventDuckEnv = 1.0f; eventDuckDepth = 1.0f;
        eventDuckHoldSamples = 0; eventDuckReleaseAlpha = 0.0f;
        ch3Bgm = false;
        ch3Scene = 0;
        bgmOff = false;
        startBgm = false;   // 巡检必须精确测量三套战斗乐谱，而不是标题主题
        upgradeMusicOn = false;
        musicIntensity = 2;
        bgmVolume = 7; sfxVolume = 7;
        eqLow = 0; eqMid = 0; eqHigh = 0;

        bool ok = true;
        float modeRms[3] = {0.0f, 0.0f, 0.0f};
        // 立体声设备：block 2048 floats = 1024 帧（与改造前每次回调的采样数一致）
        std::vector<float> block(2048);
        for (int mode = MUSIC_CH1; mode <= MUSIC_BOSS; ++mode) {
            bossMusicOn = (mode == MUSIC_BOSS);
            ch2Bgm = (mode == MUSIC_CH2);
            double energy = 0.0;
            float peak = 0.0f;
            int measured = 0;
            for (int b = 0; b < 24; ++b) {
                audioCB((Uint8*)block.data(), (int)(block.size() * sizeof(float)));
                if (b >= 20) for (float sample : block) {
                    if (!std::isfinite(sample)) ok = false;
                    float a = fabsf(sample);
                    if (a > peak) peak = a;
                    energy += sample * sample;
                    measured++;
                }
            }
            modeRms[mode - 1] = measured ? sqrtf((float)(energy / measured)) : 0.0f;
            if (modeRms[mode - 1] < 0.005f || peak > 0.961f) ok = false;
            printf("[audio] mode=%s rms=%.4f peak=%.4f\n",
                   mode == MUSIC_CH1 ? "ch1" : (mode == MUSIC_CH2 ? "ch2" : "boss"),
                   modeRms[mode - 1], peak);
        }

        // 标题主题单独巡检：游戏从菜单启动时走这条路径，不能被三套战斗乐谱
        // 的回归检查遗漏。
        {
            bossMusicOn = false; ch2Bgm = false; startBgm = true;
            double energy = 0.0;
            float peak = 0.0f;
            int measured = 0;
            for (int b = 0; b < 28; ++b) {
                audioCB((Uint8*)block.data(), (int)(block.size() * sizeof(float)));
                if (b >= 22) for (float sample : block) {
                    if (!std::isfinite(sample)) ok = false;
                    float a = fabsf(sample);
                    if (a > peak) peak = a;
                    energy += sample * sample;
                    measured++;
                }
            }
            float titleRms = measured ? sqrtf((float)(energy / measured)) : 0.0f;
            if (titleRms < 0.005f || peak > 0.961f) ok = false;
            printf("[audio] mode=title rms=%.4f peak=%.4f\n", titleRms, peak);
            startBgm = false;
        }

        // NightElf 升级主题单独巡检：短 fanfare 也必须保持可测能量且不削顶。
        {
            bossMusicOn = false; ch2Bgm = false; startBgm = false;
            upgradeMusicOn = true;
            double energy = 0.0;
            float peak = 0.0f;
            int measured = 0;
            for (int b = 0; b < 28; ++b) {
                audioCB((Uint8*)block.data(), (int)(block.size() * sizeof(float)));
                if (b >= 22) for (float sample : block) {
                    if (!std::isfinite(sample)) ok = false;
                    float a = fabsf(sample);
                    if (a > peak) peak = a;
                    energy += sample * sample;
                    measured++;
                }
            }
            float upgradeRms = measured ? sqrtf((float)(energy / measured)) : 0.0f;
            if (upgradeRms < 0.005f || peak > 0.961f) ok = false;
            printf("[audio] mode=upgrade rms=%.4f peak=%.4f\n", upgradeRms, peak);
            upgradeMusicOn = false;
        }

        // 第二章结尾过场：8 场景循环 BGM 总线巡检（新时间轴 T_DONE = 4680 帧 = 78.0 秒）。
        // 场景表见 ch2/ch2_ending.h::getMusicScene()：0 假胜利 / 1 寂静 / 2 异常 /
        // 3 黑洞成形 / 4 外逃 / 5 失去 / 6 坍缩 / 7 归航。注意 0–150 帧（开场余波）
        // 与 450–690 帧是 scene 1 寂静——旧版固定测 scene 0 的开头会测到静默而误报；
        // 这里逐场景预热后测量：除 scene 1 外都要有可听能量且不削顶，scene 1 必须
        // 明显更安静（只剩 ~0.004 的极轻风声床，不能是死寂）。
        {
            bossMusicOn = false; ch2Bgm = false; startBgm = false; upgradeMusicOn = false;
            const int oldCutScene = cutsceneScene.load();
            setCutsceneMusic(true);
            float minMusicRms = 1e9f, maxMusicPeak = 0.0f;
            float silenceRms = 0.0f, silencePeak = 0.0f;
            for (int sc = 0; sc < Ch2CutsceneAudio::SCENE_COUNT; ++sc) {
                cutsceneScene = sc;
                double energy = 0.0;
                float peak = 0.0f;
                int measured = 0;
                // 预热 78 块 ≈ 1.81 秒（场景交叉淡化时间常数 0.30s，约 6τ 已稳定），
                // 再测 42 块 ≈ 0.98 秒。
                for (int b = 0; b < 120; ++b) {
                    audioCB((Uint8*)block.data(), (int)(block.size() * sizeof(float)));
                    if (b >= 78) for (float sample : block) {
                        if (!std::isfinite(sample)) ok = false;
                        float a = fabsf(sample);
                        if (a > peak) peak = a;
                        energy += sample * sample;
                        measured++;
                    }
                }
                float rms = measured ? sqrtf((float)(energy / measured)) : 0.0f;
                const bool isSilence = (sc == Ch2CutsceneAudio::SC_SILENCE);
                if (isSilence) {
                    silenceRms = rms; silencePeak = peak;
                } else {
                    if (rms < 0.005f || peak > 0.961f) ok = false;
                    if (rms < minMusicRms) minMusicRms = rms;
                    if (peak > maxMusicPeak) maxMusicPeak = peak;
                }
                printf("[audio] mode=cutscene scene=%d rms=%.4f peak=%.4f%s\n",
                       sc, rms, peak, isSilence ? " (silence)" : "");
            }
            // scene 1（寂静）：风声床存在但远低于所有音乐场景，且不削顶
            if (silenceRms <= 0.0f || silenceRms > 0.002f ||
                silenceRms >= minMusicRms * 0.25f || silencePeak > 0.02f) ok = false;
            printf("[audio] mode=cutscene musicRmsMin=%.4f musicPeakMax=%.4f silenceRms=%.4f silencePeak=%.4f\n",
                   minMusicRms, maxMusicPeak, silenceRms, silencePeak);
            setCutsceneMusic(false);
            cutsceneScene = oldCutScene;
            resetMusicState(MUSIC_CH1);
            musicGain = 0.0f;
        }

        // 第三章镜宫：5 场景循环 BGM 总线巡检（32 s 无缝循环；独立采样时钟 + 立体声总线）。
        // 逐场景预热后测量：5 场都要有可听能量且不削顶；BOSS_APEX 必须明显比 BOSS 更响更亮；
        // 除 BOSS/APEX（共享主题核心）外任意两场的 (RMS, 过零率) 至少一项明显不同。
        {
            bossMusicOn = false; ch2Bgm = false; startBgm = false; upgradeMusicOn = false;
            const int oldSc = ch3Scene.load();
            static const char* kNm[Ch3Music::SCENE_COUNT] = {"explore", "boss", "boss_apex", "cutscene", "afterglow"};
            float ch3Rms[Ch3Music::SCENE_COUNT] = {0}, ch3Peak[Ch3Music::SCENE_COUNT] = {0};
            float ch3Zcr[Ch3Music::SCENE_COUNT] = {0}, ch3Diff[Ch3Music::SCENE_COUNT] = {0};
            for (int sc = 0; sc < Ch3Music::SCENE_COUNT; ++sc) {
                // 每个场景独立 reset 后从 0 起播：测量窗口固定落在 1.8–2.8 s，结果稳定可复现
                setCh3Bgm(false);
                setCh3Scene(sc);
                setCh3Bgm(true);
                double energy = 0.0, diffEnergy = 0.0;
                float peak = 0.0f, prevMono = 0.0f;
                long long zc = 0;
                int measured = 0;
                bool havePrev = false;
                // 预热 78 块 ≈ 1.81 s（0.30 s 场景交叉淡化 ≈ 6τ），再测 42 块 ≈ 0.98 s。
                for (int b = 0; b < 120; ++b) {
                    audioCB((Uint8*)block.data(), (int)(block.size() * sizeof(float)));
                    if (b < 78) continue;
                    for (int i = 0; i < 1024; ++i) {
                        const float l = block[i * 2], r = block[i * 2 + 1];
                        if (!std::isfinite(l) || !std::isfinite(r)) ok = false;
                        const float a = std::max(fabsf(l), fabsf(r));
                        if (a > peak) peak = a;
                        energy += (double)l * l + (double)r * r;
                        const float mono = 0.5f * (l + r);
                        if (havePrev) {
                            if ((mono >= 0.0f) != (prevMono >= 0.0f)) zc++;
                            const float d = mono - prevMono;
                            diffEnergy += (double)d * d;
                        }
                        prevMono = mono; havePrev = true;
                        measured++;
                    }
                }
                ch3Rms[sc] = measured ? (float)std::sqrt(energy / (2.0 * measured)) : 0.0f;
                ch3Peak[sc] = peak;
                ch3Zcr[sc] = measured ? (float)zc / (float)measured : 0.0f;
                ch3Diff[sc] = measured ? (float)std::sqrt(diffEnergy / measured) : 0.0f;
                if (ch3Rms[sc] < 0.005f || ch3Peak[sc] > 0.961f) ok = false;
                printf("[audio] mode=ch3 scene=%d %-9s rms=%.4f peak=%.4f zcr=%.4f diffRms=%.4f\n",
                       sc, kNm[sc], ch3Rms[sc], ch3Peak[sc], ch3Zcr[sc], ch3Diff[sc]);
            }
            if (!(ch3Rms[Ch3Music::SC_BOSS_APEX] > ch3Rms[Ch3Music::SC_BOSS] * 1.15f &&
                  ch3Diff[Ch3Music::SC_BOSS_APEX] > ch3Diff[Ch3Music::SC_BOSS] * 1.10f)) {
                printf("[audio] mode=ch3 apex intensity check FAIL (rms %.4f vs %.4f, diff %.4f vs %.4f)\n",
                       ch3Rms[Ch3Music::SC_BOSS_APEX], ch3Rms[Ch3Music::SC_BOSS],
                       ch3Diff[Ch3Music::SC_BOSS_APEX], ch3Diff[Ch3Music::SC_BOSS]);
                ok = false;
            }
            for (int a = 0; a < Ch3Music::SCENE_COUNT; ++a)
                for (int b = a + 1; b < Ch3Music::SCENE_COUNT; ++b) {
                    if (a == Ch3Music::SC_BOSS && b == Ch3Music::SC_BOSS_APEX) continue;
                    if (fabsf(ch3Rms[a] - ch3Rms[b]) < 0.002f && fabsf(ch3Zcr[a] - ch3Zcr[b]) < 0.002f) {
                        printf("[audio] mode=ch3 scenes %d/%d too similar\n", a, b);
                        ok = false;
                    }
                }
            printf("[audio] mode=ch3 rms: explore=%.4f boss=%.4f apex=%.4f cutscene=%.4f afterglow=%.4f\n",
                   ch3Rms[0], ch3Rms[1], ch3Rms[2], ch3Rms[3], ch3Rms[4]);
            setCh3Bgm(false);
            ch3Scene = oldSc;
            ch3Audio.reset();
            resetMusicState(MUSIC_CH1);
            musicGain = 0.0f;
        }

        for (int i = 0; i < 48; ++i) {
            ActiveSound s;
            s.freq = 70.0f + i * 31.0f; s.sweepEnd = s.freq * 0.55f;
            s.totalSamples = s.samplesLeft = 8820;
            s.volume = 0.12f + (i % 4) * 0.03f;
            s.type = i % 4; s.band = i % 3; s.phase = 0.0f; s.filterLP = 0.0f;
            activeSnd.push_back(s);
        }
        float stressPeak = 0.0f;
        for (int b = 0; b < 4; ++b) {
            audioCB((Uint8*)block.data(), (int)(block.size() * sizeof(float)));
            for (float sample : block) {
                if (!std::isfinite(sample)) ok = false;
                stressPeak = std::max(stressPeak, fabsf(sample));
            }
        }
        if (stressPeak > 0.961f || stressPeak < 0.05f) ok = false;
        printf("[audio] 48-voice stress peak=%.4f limiter=%s\n", stressPeak, ok ? "PASS" : "FAIL");

        activeSnd.clear();
        pendingSnd = pendingBackup;
        duckEnv = oldDuckEnv; eventDuckEnv = oldEventDuckEnv;
        eventDuckDepth = oldEventDuckDepth; eventDuckReleaseAlpha = oldEventDuckRel;
        eventDuckHoldSamples = oldEventDuckHold;
        bossMusicOn = oldBoss; ch2Bgm = oldCh2; bgmOff = oldOff; startBgm = oldStart;
        upgradeMusicOn = oldUpgrade;
        ch3Bgm = oldCh3; ch3Scene = oldCh3Scene;
        musicIntensity = oldIntensity;
        bgmVolume = oldBgmVol; sfxVolume = oldSfxVol;
        eqLow = oldLow; eqMid = oldMid; eqHigh = oldHigh;
        resetMusicState(MUSIC_CH1);
        musicGain = 0.0f;
        SDL_UnlockAudioDevice(audioDev);
        SDL_PauseAudioDevice(audioDev, 0);
        return ok;
    }

    int getBgmVolume() const { return bgmVolume.load(); }
    int getSfxVolume() const { return sfxVolume.load(); }
    int getEqLow() const { return eqLow.load(); }
    int getEqMid() const { return eqMid.load(); }
    int getEqHigh() const { return eqHigh.load(); }

    static int clampSetting(int value, int low, int high) {
        return value < low ? low : (value > high ? high : value);
    }
    void adjBgmVolume(int d) { bgmVolume = clampSetting(bgmVolume.load() + d, 1, 10); }
    void adjSfxVolume(int d) { sfxVolume = clampSetting(sfxVolume.load() + d, 1, 10); }
    void adjEqLow(int d) { eqLow = clampSetting(eqLow.load() + d, -5, 5); }
    void adjEqMid(int d) { eqMid = clampSetting(eqMid.load() + d, -5, 5); }
    void adjEqHigh(int d) { eqHigh = clampSetting(eqHigh.load() + d, -5, 5); }

    // 设置持久化恢复用（范围与 adj* 相同，越界自动夹紧）
    void setSoundState(int bgm, int sfx, int low, int mid, int high) {
        bgmVolume = clampSetting(bgm, 1, 10);
        sfxVolume = clampSetting(sfx, 1, 10);
        eqLow = clampSetting(low, -5, 5);
        eqMid = clampSetting(mid, -5, 5);
        eqHigh = clampSetting(high, -5, 5);
    }
};

const float AudioEngine::BGM_MELODY[32] = {
    110,130,146,174,196,174,146,130,  110,130,146,174,196,220,196,174,
    130,146,174,196,220,196,174,146,  110,130,146,174,196,174,146,130
};
const int AudioEngine::BGM_NOTE_DUR[32] = {
    12,12,12,12, 8, 8,12,12,  12,12,12,12, 8, 4,12,12,
    12,12,12,12, 8, 8,12,12,  12,12,12,12, 8, 4,16,16
};
const float AudioEngine::BOSS_MELODY[16] = {
    196,220,261,294,330,294,261,220,  261,294,330,392,330,294,261,220
};
const int AudioEngine::BOSS_DUR[16] = {
    6,6,4,4,6,6,4,4,  6,4,4,6,8,6,4,8
};

// Chapter 2 BGM: 32s ambient pad loop — C# major, ~60 BPM
// 126 melody notes (16th notes) + 64 bass notes (8th notes)
const float AudioEngine::CH2_MELODY[126] = {
       0,    0,  415,  415,  277,  415,  277,    0,
       0,    0,    0,    0,  466,  466,  466,    0,
     466,  466,  349,  349,  349,  349,  349,  349,
     349,  349,  466,  466,  311,  311,  466,  466,
    1047,  349,  349,  349,  156,  156,  156,  156,
     349,  262,  175,  349,  175,  349,  175,  175,
       0,    0,    0,    0,  932,  932,  932,    0,
     932,  932,  932, 1047, 1047, 1047,  349,  349,
     349,  349,  349, 1047, 1047,  349,  175,  175,
     175,  175,  932,  932,  932,    0,    0,    0,
       0,    0,    0, 1047, 1047, 1047,  932,  932,
     932,  932,  415,  415,  415,  415,  415,  415,
     415,  415,  175,  175,  175,  175, 1047, 1047,
    1047,  175,  208,  208,  208,  208,  117,  117,
     117,  117,  415,  415,  175,  175,    0,    0,
       0,    0,    0,  415,  415,  277,
};
const int AudioEngine::CH2_MEL_DUR[126] = {
    16,16,16,16,16,16,16,16, 16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16, 16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16, 16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16, 16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16, 16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16, 16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16, 16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16, 16,16,16,16,16,16,
};
const float AudioEngine::CH2_BASS[64] = {
     69,  69,  69,  69,  69,  69,  58,  58,
     58,  58,  65,  65,  65,  65,  69,  69,
     69,  69,  78,  78,  78,  78,  87,  87,
     87,  87,  73,  69,  69,  69,  69,  69,
     87,  87,  87,  87,  87,  87,  69,  69,
     69,  69,  69,  69,  87,  87,  69,  69,
     69,  69,  87,  87,  87,  87, 104,  58,
     58,  58,  69,  69,  69,  69,  69,  69,
};
const int AudioEngine::CH2_BASS_DUR[64] = {
    32,32,32,32,32,32,32,32, 32,32,32,32,32,32,32,32,
    32,32,32,32,32,32,32,32, 32,32,32,32,32,32,32,32,
    32,32,32,32,32,32,32,32, 32,32,32,32,32,32,32,32,
    32,32,32,32,32,32,32,32, 32,32,32,32,32,32,32,32,
};
