// ============================================================================
//  tests/audio_sfx_variation.cpp
//
//  Offline DSP verification for the two audio polish items in this round:
//    A2 — deterministic SFX variation layer (multi-take synthesis):
//         whitelist = sndShoot / sndEnemyShoot / sndHit / sndBossHit /
//                     sndCrystalLocked / sndPrismImpact / sndPrismChain /
//                     sndLockBreak / sndPhotonArrive / sndCrystalHit
//         All cutscene SFX are explicitly excluded and must stay unvaried.
//         Pitch offset within ±0.5 semitone (≈±2.93 %), volume within ±1.5 dB.
//         Same-frame repeats (Ch2 triple cannon) must get distinct takes and
//         stack to a lower peak / RMS than three identical phased copies.
//    A1 — smoothed voice ducking envelope (attack ~10 ms, release 90 % ≈380 ms),
//         applied to mono BGM, cutscene stereo bus and Ch3 stereo bus, plus the
//         optional duckBgm(depth, holdMs, releaseMs) event-duck interface.
//
//  The test does NOT open a real audio device: SDL audio is never initialised,
//  so AudioEngine keeps audioDev == 0 and its callback thread never starts.
//  A friend probe (AudioSfxTestAccess) flips the engine's offline render mode,
//  calls the real snd* entry points, then drives the real audioCB() in-process.
//  This is the same synthesis code the game uses; only the device is absent.
//
//  Build / run (from repo root):
//    clang++ -std=c++11 -O2 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
//      -D_THREAD_SAFE tests/audio_sfx_variation.cpp \
//      -o /tmp/audio_sfx_variation -L/opt/homebrew/lib -lSDL2
//    /tmp/audio_sfx_variation            # exit code 0 = PASS
//
//  The --cutscene-audio WAV byte-identity gate is a CLI check (renderCutsceneToWav
//  requires a real/dummy SDL device); see tests note in the implementation report.
// ============================================================================

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../v2.0.0/multiple code files/audio.h"

// ---------------------------------------------------------------------------
// Friend probe: the only test-side access to AudioEngine internals.
// ---------------------------------------------------------------------------
struct AudioSfxTestAccess {
    typedef AudioEngine::PendingSfx Pending;
    static void enableOffline(AudioEngine& a) { a.offlineRenderMode = true; }
    static void render(AudioEngine& a, float* stereo, int frames) {
        a.audioCB((Uint8*)stereo, frames * 2 * (int)sizeof(float));
    }
    static std::vector<ActiveSound>& active(AudioEngine& a) { return a.activeSnd; }
    static std::vector<Pending>& pending(AudioEngine& a) { return a.pendingSnd; }
    static void clearSfx(AudioEngine& a) { a.activeSnd.clear(); a.pendingSnd.clear(); }
    static float duckEnv(const AudioEngine& a) { return a.duckEnv; }
    static float eventDuckEnv(const AudioEngine& a) { return a.eventDuckEnv; }
    static uint32_t sfxCounter(const AudioEngine& a) { return a.sfxVarCounter; }
    static uint32_t sfxSeq(const AudioEngine& a, int id) { return a.sfxVarSeq[id]; }
    static uint32_t noiseState(const AudioEngine& a) { return a.noiseState; }
    static void setMusicGain(AudioEngine& a, float g) { a.musicGain = g; }
    static int bgmVolume(const AudioEngine& a) { return a.bgmVolume.load(); }
    static void addZeroVoice(AudioEngine& a, int samples) {
        AudioEngine::VoiceClip v;
        v.samples.assign((size_t)samples, 0.0f);
        v.pos = 0;
        v.active = true;
        a.voiceClips.push_back(v);
    }
    static bool voiceEmpty(const AudioEngine& a) { return a.voiceClips.empty(); }
    static int svarCount() { return (int)AudioEngine::SVAR_COUNT; }
    static int svarShoot() { return (int)AudioEngine::SVAR_SHOOT; }
    static int svarEnemyShoot() { return (int)AudioEngine::SVAR_ENEMY_SHOOT; }
    static int svarHit() { return (int)AudioEngine::SVAR_HIT; }
    static int svarBossHit() { return (int)AudioEngine::SVAR_BOSS_HIT; }
    static int svarCrystalLocked() { return (int)AudioEngine::SVAR_CRYSTAL_LOCKED; }
    static int svarPrismImpact() { return (int)AudioEngine::SVAR_PRISM_IMPACT; }
    static int svarPrismChain() { return (int)AudioEngine::SVAR_PRISM_CHAIN; }
    static int svarLockBreak() { return (int)AudioEngine::SVAR_LOCK_BREAK; }
    static int svarPhotonArrive() { return (int)AudioEngine::SVAR_PHOTON_ARRIVE; }
    static int svarCrystalHit() { return (int)AudioEngine::SVAR_CRYSTAL_HIT; }
};

// ---------------------------------------------------------------------------
// Tiny test harness
// ---------------------------------------------------------------------------
static int gFailures = 0;
static int gChecks = 0;

#define CHECK(cond, msg) do { \
    gChecks++; \
    if (cond) { printf("  PASS: %s\n", msg); } \
    else { printf("  FAIL: %s\n", msg); gFailures++; } \
} while (0)

#define CHECKF(cond, ...) do { \
    gChecks++; \
    char _buf[512]; snprintf(_buf, sizeof(_buf), __VA_ARGS__); \
    if (cond) { printf("  PASS: %s\n", _buf); } \
    else { printf("  FAIL: %s\n", _buf); gFailures++; } \
} while (0)

static const int kSR = 44100;

static bool finiteAll(const std::vector<float>& v) {
    for (size_t i = 0; i < v.size(); ++i)
        if (!std::isfinite(v[i])) return false;
    return true;
}
static double rmsOf(const std::vector<float>& v, int begin = 0, int end = -1) {
    if (end < 0 || end > (int)v.size()) end = (int)v.size();
    if (begin < 0) begin = 0;
    double e = 0.0;
    for (int i = begin; i < end; ++i) e += (double)v[i] * (double)v[i];
    return end > begin ? std::sqrt(e / (double)(end - begin)) : 0.0;
}
static float peakOf(const std::vector<float>& v, int begin = 0, int end = -1) {
    if (end < 0 || end > (int)v.size()) end = (int)v.size();
    if (begin < 0) begin = 0;
    float p = 0.0f;
    for (int i = begin; i < end; ++i) p = std::max(p, fabsf(v[i]));
    return p;
}
static float maxAdjacentDelta(const std::vector<float>& v, int begin, int end) {
    if (begin < 0) begin = 0;
    if (end > (int)v.size()) end = (int)v.size();
    float m = 0.0f;
    for (int i = begin; i + 1 < end; ++i) m = std::max(m, fabsf(v[i + 1] - v[i]));
    return m;
}

// Render `total` mono samples (left channel; right equals left when no stereo bus
// is active) from the offline engine, in fixed blocks.
static void renderMono(AudioEngine& a, int total, std::vector<float>& out, int block = 1024) {
    out.clear();
    out.reserve((size_t)total);
    std::vector<float> blk((size_t)block * 2);
    int pos = 0;
    while (pos < total) {
        int n = std::min(block, total - pos);
        for (int i = 0; i < n * 2; ++i) blk[(size_t)i] = 0.0f;
        AudioSfxTestAccess::render(a, blk.data(), n);
        for (int i = 0; i < n; ++i) out.push_back(blk[(size_t)i * 2]);
        pos += n;
    }
}

static double stereoRms(const std::vector<float>& v, int beginFrame = 0, int endFrame = -1) {
    if (endFrame < 0 || endFrame * 2 > (int)v.size()) endFrame = (int)v.size() / 2;
    if (beginFrame < 0) beginFrame = 0;
    double e = 0.0;
    for (int i = beginFrame * 2; i < endFrame * 2; ++i) e += (double)v[(size_t)i] * (double)v[(size_t)i];
    int n = (endFrame - beginFrame) * 2;
    return n > 0 ? std::sqrt(e / (double)n) : 0.0;
}

// ---------------------------------------------------------------------------
// Variant parameter decoding from a rendered ActiveSound partial.
// Each whitelisted snd* applies one (pitch ratio, volume gain) to ALL partials,
// so dividing a partial's frequency / volume by its original constant recovers
// the exact variant that was chosen at call time.
// ---------------------------------------------------------------------------
struct VariantProbe {
    float pitchSemis;
    float volDb;
};
static VariantProbe readVariant(const ActiveSound& s, float baseFreq, float baseVol) {
    VariantProbe p;
    p.pitchSemis = 12.0f * std::log2(s.freq / baseFreq);
    p.volDb = 20.0f * std::log10(s.volume / baseVol);
    return p;
}
static bool inVariantBounds(const VariantProbe& p, float maxPitch, float maxVol) {
    return std::isfinite(p.pitchSemis) && std::isfinite(p.volDb) &&
           fabsf(p.pitchSemis) <= maxPitch + 2e-3f &&
           fabsf(p.volDb) <= maxVol + 2e-3f;
}
static bool sameVariant(const VariantProbe& a, const VariantProbe& b) {
    return fabsf(a.pitchSemis - b.pitchSemis) < 1e-4f && fabsf(a.volDb - b.volDb) < 1e-4f;
}

// ===========================================================================
//  PART 1 — A2: deterministic sndShoot variation (24 consecutive calls)
// ===========================================================================
static void testShootVariation24() {
    printf("\n=== A2.1 sndShoot: 24 consecutive calls stay in bounds, vary, no NaN ===\n");
    AudioEngine a;
    AudioSfxTestAccess::enableOffline(a);
    a.setSoundState(7, 7, 0, 0, 0);
    a.setBgmOff(true);
    const uint32_t noiseBefore = AudioSfxTestAccess::noiseState(a);

    std::vector<VariantProbe> hist;
    bool allInBounds = true, allFinite = true, partialsCoherent = true;
    float minPitch = 1e9f, maxPitch = -1e9f, minVol = 1e9f, maxVol = -1e9f;
    for (int i = 0; i < 24; ++i) {
        AudioSfxTestAccess::clearSfx(a);
        a.sndShoot();
        std::vector<ActiveSound>& act = AudioSfxTestAccess::active(a);
        if (act.size() != 3) { allFinite = false; continue; }
        VariantProbe p0 = readVariant(act[0], 1500.0f, 0.15f);
        VariantProbe p1 = readVariant(act[1], 3100.0f, 0.038f);
        VariantProbe p2 = readVariant(act[2], 180.0f, 0.025f);
        if (!sameVariant(p0, p1) || !sameVariant(p0, p2)) partialsCoherent = false;
        if (!inVariantBounds(p0, 0.5f, 1.5f)) allInBounds = false;
        if (!std::isfinite(p0.pitchSemis) || !std::isfinite(p0.volDb)) allFinite = false;
        minPitch = std::min(minPitch, p0.pitchSemis);
        maxPitch = std::max(maxPitch, p0.pitchSemis);
        minVol = std::min(minVol, p0.volDb);
        maxVol = std::max(maxVol, p0.volDb);
        hist.push_back(p0);
    }
    bool noConsecutiveSame = true;
    for (size_t i = 1; i < hist.size(); ++i)
        if (sameVariant(hist[i - 1], hist[i])) noConsecutiveSame = false;
    int distinct = 0;
    for (size_t i = 0; i < hist.size(); ++i) {
        bool seen = false;
        for (size_t j = 0; j < i; ++j) if (sameVariant(hist[j], hist[i])) { seen = true; break; }
        if (!seen) distinct++;
    }
    CHECK(hist.size() == 24, "24 sndShoot calls each produced 3 partials");
    CHECK(allFinite, "all 24 variant parameter sets are finite (no NaN/Inf)");
    CHECK(allInBounds, "all 24 pitch offsets within ±0.5 semitone and volume within ±1.5 dB");
    CHECK(partialsCoherent, "all 3 partials of each call share the same variant");
    CHECK(noConsecutiveSame, "no two consecutive sndShoot calls have identical parameters");
    CHECKF(distinct >= 20, "24 consecutive calls yield >= 20 distinct parameter sets (got %d)", distinct);
    CHECKF(minPitch >= -0.5001f && maxPitch <= 0.5001f,
           "pitch offset range [%.3f, %.3f] semitone (bound ±0.5)", minPitch, maxPitch);
    CHECKF(minVol >= -1.5001f && maxVol <= 1.5001f,
           "volume offset range [%.3f, %.3f] dB (bound ±1.5)", minVol, maxVol);
    CHECK(AudioSfxTestAccess::noiseState(a) == noiseBefore,
          "sndShoot variation does not read/advance noiseState");

    // Determinism: a second fresh engine replaying the same call sequence must
    // produce bit-identical variant parameters (no rand(), no wall clock).
    AudioEngine b;
    AudioSfxTestAccess::enableOffline(b);
    b.setSoundState(7, 7, 0, 0, 0);
    b.setBgmOff(true);
    bool deterministic = true;
    for (int i = 0; i < 24; ++i) {
        AudioSfxTestAccess::clearSfx(b);
        b.sndShoot();
        std::vector<ActiveSound>& act = AudioSfxTestAccess::active(b);
        if (act.size() != 3) { deterministic = false; break; }
        VariantProbe p = readVariant(act[0], 1500.0f, 0.15f);
        if (!sameVariant(p, hist[(size_t)i])) deterministic = false;
    }
    CHECK(deterministic, "fresh engine replay reproduces identical variant sequence (deterministic)");
}

// ===========================================================================
//  PART 2 — A2: same-frame triple cannon
// ===========================================================================
static void testTripleSameFrame() {
    printf("\n=== A2.2 Ch2 triple cannon: 3 same-frame sndShoot calls ===\n");
    const int TOTAL = (int)(0.12 * kSR);

    // --- coherent baseline: three identical old-parameter calls (pushed directly) ---
    AudioEngine base;
    AudioSfxTestAccess::enableOffline(base);
    base.setSoundState(7, 7, 0, 0, 0);
    base.setBgmOff(true);
    for (int k = 0; k < 3; ++k) {
        base.pushSfxNoLock(1500.0f, 760.0f, 26, 0.15f, 3, 2);
        base.pushSfxNoLock(3100.0f, 1700.0f, 11, 0.038f, 4, 2);
        base.pushSfxNoLock(180.0f, 90.0f, 18, 0.025f, 0, 1);
    }
    std::vector<float> outBase;
    renderMono(base, TOTAL, outBase, 1024);
    const float peakBase = peakOf(outBase);
    const double rmsBase = rmsOf(outBase);

    // --- staggered: three back-to-back sndShoot() calls (new multi-take layer) ---
    AudioEngine stag;
    AudioSfxTestAccess::enableOffline(stag);
    stag.setSoundState(7, 7, 0, 0, 0);
    stag.setBgmOff(true);
    stag.sndShoot();
    stag.sndShoot();
    stag.sndShoot();
    std::vector<ActiveSound>& act = AudioSfxTestAccess::active(stag);
    /// Layout: call0 partials 0..2, call1 3..5, call2 6..8.
    CHECK(act.size() == 9, "3 same-frame sndShoot calls enqueue 3x3 partials");
    VariantProbe vp[3];
    for (int c = 0; c < 3; ++c) vp[c] = readVariant(act[(size_t)c * 3], 1500.0f, 0.15f);
    bool threeDistinct = !sameVariant(vp[0], vp[1]) && !sameVariant(vp[1], vp[2]) && !sameVariant(vp[0], vp[2]);
    CHECK(threeDistinct, "same-frame triple gets 3 different pitch/volume parameter sets");
    const float spread = std::max(vp[0].pitchSemis, std::max(vp[1].pitchSemis, vp[2].pitchSemis)) -
                         std::min(vp[0].pitchSemis, std::min(vp[1].pitchSemis, vp[2].pitchSemis));
    CHECKF(spread >= 0.6f, "triple pitch spread %.2f semitones (>= 0.6; distinct takes)", spread);
    bool allInBounds = true;
    for (int c = 0; c < 3; ++c) if (!inVariantBounds(vp[c], 0.5f, 1.5f)) allInBounds = false;
    CHECK(allInBounds, "all three same-frame takes stay within ±0.5 semitone / ±1.5 dB");
    CHECKF(vp[0].pitchSemis < vp[1].pitchSemis && vp[1].pitchSemis < vp[2].pitchSemis,
           "same-frame takes ordered low/mid/high: %.2f / %.2f / %.2f semitone",
           vp[0].pitchSemis, vp[1].pitchSemis, vp[2].pitchSemis);

    std::vector<float> outStag;
    renderMono(stag, TOTAL, outStag, 1024);
    const float peakStag = peakOf(outStag);
    const double rmsStag = rmsOf(outStag);
    CHECK(finiteAll(outStag), "triple-cannon render has no NaN/Inf");
    CHECKF(peakStag < peakBase, "staggered triple peak %.4f < coherent 3x peak %.4f", peakStag, peakBase);
    CHECKF(peakStag <= peakBase * 0.85f,
           "staggered triple peak ratio %.3f <= 0.85x coherent (coherent attack transient is the limit)",
           peakBase > 0.0f ? peakStag / peakBase : 0.0f);
    CHECKF(rmsStag <= rmsBase * 0.70,
           "staggered triple RMS %.4f <= 0.70x coherent %.4f (ratio %.3f)",
           rmsStag, rmsBase, rmsBase > 0.0 ? rmsStag / rmsBase : 0.0);
    CHECKF(peakStag < 0.961f && peakBase < 0.961f,
           "limiter respected (peaks %.4f / %.4f < 0.961)", peakStag, peakBase);
}

// ===========================================================================
//  PART 3 — A2: whitelist behaviour (10 functions) + crystal step climb
// ===========================================================================
struct WhitelistCase {
    const char* name;
    void (*call)(AudioEngine&);
    float baseFreq;
    float baseVol;
    int id;
};

static void testWhitelist() {
    printf("\n=== A2.3 whitelist: 10 gameplay SFX vary; crystal step climb preserved ===\n");
    WhitelistCase cases[] = {
        {"sndShoot",          [](AudioEngine& a){ a.sndShoot(); },                    1500.0f, 0.15f,  AudioSfxTestAccess::svarShoot()},
        {"sndEnemyShoot",     [](AudioEngine& a){ a.sndEnemyShoot(); },                 620.0f, 0.075f, AudioSfxTestAccess::svarEnemyShoot()},
        {"sndHit",            [](AudioEngine& a){ a.sndHit(); },                        420.0f, 0.15f,  AudioSfxTestAccess::svarHit()},
        {"sndBossHit",        [](AudioEngine& a){ a.sndBossHit(); },                    340.0f, 0.13f,  AudioSfxTestAccess::svarBossHit()},
        {"sndCrystalLocked",  [](AudioEngine& a){ a.sndCrystalLocked(); },              180.0f, 0.070f, AudioSfxTestAccess::svarCrystalLocked()},
        {"sndPrismImpact",    [](AudioEngine& a){ a.sndPrismImpact(); },                180.0f, 0.150f, AudioSfxTestAccess::svarPrismImpact()},
        {"sndPrismChain",     [](AudioEngine& a){ a.sndPrismChain(); },                1174.66f, 0.046f, AudioSfxTestAccess::svarPrismChain()},
        {"sndLockBreak",      [](AudioEngine& a){ a.sndLockBreak(); },                  880.0f, 0.040f, AudioSfxTestAccess::svarLockBreak()},
        {"sndPhotonArrive",   [](AudioEngine& a){ a.sndPhotonArrive(0); },              880.0f, 0.038f, AudioSfxTestAccess::svarPhotonArrive()},
        {"sndCrystalHit",     [](AudioEngine& a){ a.sndCrystalHit(1); },                329.63f, 0.070f, AudioSfxTestAccess::svarCrystalHit()},
    };
    const int nCases = (int)(sizeof(cases) / sizeof(cases[0]));
    CHECK(nCases == 10 && AudioSfxTestAccess::svarCount() == 10,
          "whitelist covers exactly the 10 documented gameplay SFX ids");
    AudioEngine a;
    AudioSfxTestAccess::enableOffline(a);
    a.setSoundState(7, 7, 0, 0, 0);
    a.setBgmOff(true);

    bool allVary = true, allBounded = true, seqOk = true;
    for (int i = 0; i < nCases; ++i) {
        AudioSfxTestAccess::clearSfx(a);
        const uint32_t c0 = AudioSfxTestAccess::sfxCounter(a);
        const uint32_t s0 = AudioSfxTestAccess::sfxSeq(a, cases[i].id);
        cases[i].call(a);
        std::vector<ActiveSound>& act1 = AudioSfxTestAccess::active(a);
        if (act1.empty()) { allVary = false; continue; }
        const float f1 = act1[0].freq;
        const float v1 = act1[0].volume;
        VariantProbe p1 = readVariant(act1[0], cases[i].baseFreq, cases[i].baseVol);
        AudioSfxTestAccess::clearSfx(a);
        cases[i].call(a);
        std::vector<ActiveSound>& act2 = AudioSfxTestAccess::active(a);
        if (act2.empty()) { allVary = false; continue; }
        VariantProbe p2 = readVariant(act2[0], cases[i].baseFreq, cases[i].baseVol);
        const bool varies = (fabsf(f1 - act2[0].freq) > 1e-4f || fabsf(v1 - act2[0].volume) > 1e-5f);
        if (!varies) { printf("    [whitelist] %s did NOT vary between consecutive calls\n", cases[i].name); allVary = false; }
        // crystal hit / photon arrive use the tighter micro-variation bounds.
        const float pBound = (cases[i].id == AudioSfxTestAccess::svarCrystalHit() ||
                              cases[i].id == AudioSfxTestAccess::svarPhotonArrive()) ? 0.3f : 0.5f;
        const float vBound = (cases[i].id == AudioSfxTestAccess::svarCrystalHit() ||
                              cases[i].id == AudioSfxTestAccess::svarPhotonArrive()) ? 1.0f : 1.5f;
        if (!inVariantBounds(p1, pBound, vBound) || !inVariantBounds(p2, pBound, vBound)) {
            printf("    [whitelist] %s out of bounds: p1=%.3f/%.3fdB p2=%.3f/%.3fdB\n",
                   cases[i].name, p1.pitchSemis, p1.volDb, p2.pitchSemis, p2.volDb);
            allBounded = false;
        }
        if (AudioSfxTestAccess::sfxCounter(a) != c0 + 2u ||
            AudioSfxTestAccess::sfxSeq(a, cases[i].id) != s0 + 2u) seqOk = false;
    }
    CHECK(allVary, "all 10 whitelisted SFX vary between two consecutive calls");
    CHECK(allBounded, "all 10 whitelisted SFX stay inside their pitch/volume bounds");
    CHECK(seqOk, "each whitelisted call advances the private counter and its per-SFX take index");

    // --- crystal step climb: 20 hits keep climbing, ±0.3 semitone micro-jitter ---
    bool climbFinite = true, climbBounded = true, monotonic4 = true, climbPartialsCoherent = true;
    std::vector<float> totalSemis;
    for (int step = 1; step <= 20; ++step) {
        AudioSfxTestAccess::clearSfx(a);
        a.sndCrystalHit(step);
        std::vector<ActiveSound>& act = AudioSfxTestAccess::active(a);
        if (act.size() != 3) { climbFinite = false; continue; }
        const float baseF = 329.63f * std::pow(2.0f, 0.75f * (float)(step - 1) / 19.0f);
        VariantProbe p = readVariant(act[0], baseF, 0.070f);
        VariantProbe p1 = readVariant(act[1], baseF * 2.0f, 0.024f);
        VariantProbe p2 = readVariant(act[2], 110.0f, 0.030f);
        if (!sameVariant(p, p1) || !sameVariant(p, p2)) climbPartialsCoherent = false;
        if (!std::isfinite(p.pitchSemis) || !std::isfinite(p.volDb)) climbFinite = false;
        if (!inVariantBounds(p, 0.3f, 1.0f)) climbBounded = false;
        const float total = 12.0f * std::log2(act[0].freq / 329.63f);
        totalSemis.push_back(total);
    }
    CHECK(climbFinite && (int)totalSemis.size() == 20, "sndCrystalHit(1..20) renders all 20 steps, finite");
    CHECK(climbBounded, "sndCrystalHit micro-variation within ±0.3 semitone / ±1.0 dB of step pitch");
    CHECK(climbPartialsCoherent, "sndCrystalHit applies the same micro-variation to all 3 partials");
    if ((int)totalSemis.size() == 20) {
        for (int s = 0; s + 4 < 20; ++s)
            if (!(totalSemis[(size_t)s + 4] > totalSemis[(size_t)s])) monotonic4 = false;
        const float climb = totalSemis[19] - totalSemis[0];
        CHECK(monotonic4, "sndCrystalHit still climbs monotonically over 4-step windows (jitter < step)");
        CHECKF(fabsf(climb - 9.0f) <= 0.65f,
               "sndCrystalHit total climb %.2f semitones (nominal 9.0 over 20 steps)", climb);
    }
}

// ===========================================================================
//  PART 4 — A2: prism event scaling + photon two-pipe micro-variation
// ===========================================================================
static void testPrismAndPhoton() {
    printf("\n=== A2.4 prism event arrays + photon two-pipe micro-variation ===\n");
    AudioEngine a;
    AudioSfxTestAccess::enableOffline(a);
    a.setSoundState(7, 7, 0, 0, 0);
    a.setBgmOff(true);

    // --- sndPrismImpact: 4 immediate + 2 delayed events, all scaled coherently ---
    {
        static const float F[6] = {180.0f, 2600.0f, 900.0f, 4200.0f, 1760.0f, 2637.02f};
        static const float V[6] = {0.150f, 0.085f, 0.055f, 0.036f, 0.036f, 0.022f};
        static const float SE[6] = {56.0f, 700.0f, 2200.0f, 1800.0f, 1174.66f, 1760.0f};
        AudioSfxTestAccess::clearSfx(a);
        a.sndPrismImpact();
        std::vector<ActiveSound>& act = AudioSfxTestAccess::active(a);
        std::vector<AudioSfxTestAccess::Pending>& pend = AudioSfxTestAccess::pending(a);
        CHECK(act.size() == 4 && pend.size() == 2, "sndPrismImpact enqueues 4 immediate + 2 delayed events");
        VariantProbe p0 = readVariant(act[0], F[0], V[0]);
        const float r = std::pow(2.0f, p0.pitchSemis / 12.0f);
        const float g = std::pow(10.0f, p0.volDb / 20.0f);
        bool scaled = inVariantBounds(p0, 0.5f, 1.5f);
        for (int i = 0; i < 4 && scaled; ++i) {
            if (fabsf(act[(size_t)i].freq - F[i] * r) > 0.02f) scaled = false;
            if (fabsf(act[(size_t)i].sweepEnd - SE[i] * r) > 0.05f) scaled = false;
            if (fabsf(act[(size_t)i].volume - V[i] * g) > 1e-4f) scaled = false;
        }
        for (int i = 0; i < 2 && scaled; ++i) {
            if (fabsf(pend[(size_t)i].freq - F[4 + i] * r) > 0.02f) scaled = false;
            if (fabsf(pend[(size_t)i].sweepEnd - SE[4 + i] * r) > 0.05f) scaled = false;
            if (fabsf(pend[(size_t)i].vol - V[4 + i] * g) > 1e-4f) scaled = false;
        }
        CHECK(scaled, "sndPrismImpact scales all 6 events (freq/sweep/vol) with one take");
    }
    // --- sndPrismChain: 2 immediate + 3 delayed events ---
    {
        static const float F[5] = {1174.66f, 1760.0f, 2349.32f, 880.0f, 4200.0f};
        static const float V[5] = {0.046f, 0.050f, 0.030f, 0.028f, 0.008f};
        static const float SE[5] = {1760.0f, 2349.32f, 3520.0f, 1174.66f, 2600.0f};
        AudioSfxTestAccess::clearSfx(a);
        a.sndPrismChain();
        std::vector<ActiveSound>& act = AudioSfxTestAccess::active(a);
        std::vector<AudioSfxTestAccess::Pending>& pend = AudioSfxTestAccess::pending(a);
        CHECK(act.size() == 2 && pend.size() == 3, "sndPrismChain enqueues 2 immediate + 3 delayed events");
        VariantProbe p0 = readVariant(act[0], F[0], V[0]);
        const float r = std::pow(2.0f, p0.pitchSemis / 12.0f);
        const float g = std::pow(10.0f, p0.volDb / 20.0f);
        // playEvents processes in array order: delay-0 events 0 and 4 go straight to
        // activeSnd (in that order); events 1 (85ms), 2 (170ms), 3 (85ms) queue to pendingSnd.
        static const int actIdx[2] = {0, 4};
        static const int pendIdx[3] = {1, 2, 3};
        bool scaled = inVariantBounds(p0, 0.5f, 1.5f);
        for (int i = 0; i < 2 && scaled; ++i) {
            const int k = actIdx[i];
            if (fabsf(act[(size_t)i].freq - F[k] * r) > 0.02f) scaled = false;
            if (fabsf(act[(size_t)i].sweepEnd - SE[k] * r) > 0.05f) scaled = false;
            if (fabsf(act[(size_t)i].volume - V[k] * g) > 1e-4f) scaled = false;
        }
        for (int i = 0; i < 3 && scaled; ++i) {
            const int k = pendIdx[i];
            if (fabsf(pend[(size_t)i].freq - F[k] * r) > 0.02f) scaled = false;
            if (fabsf(pend[(size_t)i].sweepEnd - SE[k] * r) > 0.05f) scaled = false;
            if (fabsf(pend[(size_t)i].vol - V[k] * g) > 1e-4f) scaled = false;
        }
        CHECK(scaled, "sndPrismChain scales all 5 events (freq/sweep/vol) with one take");
    }
    // --- sndPhotonArrive: two fixed pipe pitches ±0.3 semitone / ±1.0 dB ---
    {
        bool ok = true;
        float minOff = 1e9f, maxOff = -1e9f;
        float prev0 = 0.0f, prev1 = 0.0f;
        bool havePrev = false;
        for (int k = 0; k < 12; ++k) {
            const int pipe = k & 1;
            AudioSfxTestAccess::clearSfx(a);
            a.sndPhotonArrive(pipe);
            std::vector<ActiveSound>& act = AudioSfxTestAccess::active(a);
            if (act.size() != 2) { ok = false; break; }
            const float base = (pipe == 1) ? 987.77f : 880.0f;
            VariantProbe p = readVariant(act[0], base, 0.038f);
            if (!inVariantBounds(p, 0.3f, 1.0f)) ok = false;
            minOff = std::min(minOff, p.pitchSemis);
            maxOff = std::max(maxOff, p.pitchSemis);
            // 2nd partial = 2x base, scaled identically
            if (fabsf(act[1].freq - 2.0f * act[0].freq) > 0.05f) ok = false;
            if (havePrev) {
                if (pipe == 0 && fabsf(p.pitchSemis - prev0) < 1e-4f) ok = false;
                if (pipe == 1 && fabsf(p.pitchSemis - prev1) < 1e-4f) ok = false;
            }
            if (pipe == 0) prev0 = p.pitchSemis; else prev1 = p.pitchSemis;
            havePrev = true;
        }
        CHECK(ok, "sndPhotonArrive keeps 880/987.77 Hz pipe pitches ±0.3 semitone, consecutive same-pipe differ");
        CHECKF(minOff >= -0.3002f && maxOff <= 0.3002f,
               "sndPhotonArrive pitch jitter range [%.3f, %.3f] semitone (bound ±0.3)", minOff, maxOff);
        // Pipe 1 must stay clearly above pipe 0 (2-semitone gap, jitter 0.6 peak-to-peak).
        AudioSfxTestAccess::clearSfx(a);
        a.sndPhotonArrive(1);
        const float f1 = AudioSfxTestAccess::active(a)[0].freq;
        AudioSfxTestAccess::clearSfx(a);
        a.sndPhotonArrive(0);
        const float f0 = AudioSfxTestAccess::active(a)[0].freq;
        CHECKF(12.0f * std::log2(f1 / f0) > 1.0f,
               "pipe 1 remains clearly above pipe 0 (gap %.2f semitones, nominal 2.0)",
               12.0f * std::log2(f1 / f0));
    }
}

// ===========================================================================
//  PART 5 — A2: explicit exclusion of ALL cutscene SFX
// ===========================================================================
struct ExcludedCase {
    const char* name;
    void (*call)(AudioEngine&);
    float expectedFirstFreq;   // <= 0 → checked dynamically (sndFireCrackle)
};

static void testCutsceneExclusions() {
    printf("\n=== A2.5 cutscene SFX exclusion (must stay byte-identical / unvaried) ===\n");
    static const ExcludedCase cases[] = {
        {"sndExplosionSmall",  [](AudioEngine& a){ a.sndExplosionSmall(); },  2400.0f},
        {"sndExplosionBig",    [](AudioEngine& a){ a.sndExplosionBig(); },    1800.0f},  // not whitelisted either
        {"sndCutsceneBlast",   [](AudioEngine& a){ a.sndCutsceneBlast(); },      58.0f},
        {"sndDebrisRumble",    [](AudioEngine& a){ a.sndDebrisRumble(); },       55.0f},
        {"sndMetalGroan",      [](AudioEngine& a){ a.sndMetalGroan(); },         46.0f},
        {"sndGlassBlowout",    [](AudioEngine& a){ a.sndGlassBlowout(); },     4200.0f},
        {"sndDebrisRain",      [](AudioEngine& a){ a.sndDebrisRain(); },        120.0f},
        {"sndDebrisLand",      [](AudioEngine& a){ a.sndDebrisLand(); },        146.83f},
        {"sndSystemTalk",      [](AudioEngine& a){ a.sndSystemTalk(); },       1000.0f},
        {"sndSignalLock",      [](AudioEngine& a){ a.sndSignalLock(); },        760.0f},
        {"sndCommsBeam",       [](AudioEngine& a){ a.sndCommsBeam(); },         520.0f},
        {"sndBell",            [](AudioEngine& a){ a.sndBell(); },             2637.0f},
        {"sndGravityBirth",    [](AudioEngine& a){ a.sndGravityBirth(); },       38.0f},
        {"sndGravityPulse",    [](AudioEngine& a){ a.sndGravityPulse(); },       46.0f},
        {"sndGravityStrain",   [](AudioEngine& a){ a.sndGravityStrain(); },      72.0f},
        {"sndGravityRiser",    [](AudioEngine& a){ a.sndGravityRiser(); },       44.0f},
        {"sndAlarmPulse",      [](AudioEngine& a){ a.sndAlarmPulse(); },        880.0f},
        {"sndHullCrack",       [](AudioEngine& a){ a.sndHullCrack(); },          80.0f},
        {"sndThrusterBurst",   [](AudioEngine& a){ a.sndThrusterBurst(); },      90.0f},
        {"sndWingmanLock",     [](AudioEngine& a){ a.sndWingmanLock(); },       720.0f},
        {"sndFireCrackle",     [](AudioEngine& a){ a.sndFireCrackle(); },        -1.0f},
        {"sndHeartbeat",       [](AudioEngine& a){ a.sndHeartbeat(); },          58.0f},
        {"sndBlackHoleCollapse", [](AudioEngine& a){ a.sndBlackHoleCollapse(); }, 1800.0f},
        {"sndImplosion",       [](AudioEngine& a){ a.sndImplosion(); },         120.0f},
        {"sndMagLock",         [](AudioEngine& a){ a.sndMagLock(); },           150.0f},
        {"sndTransitionSwell", [](AudioEngine& a){ a.sndTransitionSwell(); },   190.0f},
    };
    const int nCases = (int)(sizeof(cases) / sizeof(cases[0]));

    AudioEngine a;
    AudioSfxTestAccess::enableOffline(a);
    a.setSoundState(7, 7, 0, 0, 0);
    a.setBgmOff(true);
    const uint32_t initialNoise = AudioSfxTestAccess::noiseState(a);

    bool allUnvaried = true, allCountersStill = true, allExact = true, allNonEmpty = true;
    int idx = 0;
    for (int i = 0; i < nCases; ++i, ++idx) {
        AudioSfxTestAccess::clearSfx(a);
        const uint32_t c0 = AudioSfxTestAccess::sfxCounter(a);
        uint32_t seqBefore[16];
        for (int s = 0; s < AudioSfxTestAccess::svarCount(); ++s) seqBefore[s] = AudioSfxTestAccess::sfxSeq(a, s);
        cases[i].call(a);
        std::vector<ActiveSound> copy1 = AudioSfxTestAccess::active(a);
        std::vector<AudioSfxTestAccess::Pending> pend1 = AudioSfxTestAccess::pending(a);
        if (copy1.empty()) { allNonEmpty = false; }
        // Expected unvaried first-partial frequency; sndBell keeps exact integer/float constants.
        if (cases[i].expectedFirstFreq > 0.0f) {
            if (copy1.empty() || fabsf(copy1[0].freq - cases[i].expectedFirstFreq) > 1e-3f) {
                printf("    [excluded] %s first partial freq %.4f != baseline %.4f\n",
                       cases[i].name, copy1.empty() ? -1.0f : copy1[0].freq, cases[i].expectedFirstFreq);
                allExact = false;
            }
        } else {
            // sndFireCrackle still reads noiseState (legacy race intentionally NOT changed this round)
            const float expect = 700.0f + (float)(initialNoise % 900u);
            if (copy1.empty() || fabsf(copy1[0].freq - expect) > 1e-3f) {
                printf("    [excluded] sndFireCrackle first freq %.4f != 700+noiseMod900 %.4f\n",
                       copy1.empty() ? -1.0f : copy1[0].freq, expect);
                allExact = false;
            }
        }
        // Second call (same engine/state, no audioCB between) must be identical.
        AudioSfxTestAccess::clearSfx(a);
        cases[i].call(a);
        std::vector<ActiveSound>& copy2 = AudioSfxTestAccess::active(a);
        std::vector<AudioSfxTestAccess::Pending> pend2 = AudioSfxTestAccess::pending(a);
        const bool sameCount = copy1.size() == copy2.size() && pend1.size() == pend2.size();
        bool same = sameCount;
        if (same) {
            for (size_t k = 0; k < copy1.size(); ++k) {
                const ActiveSound& x = copy1[k];
                const ActiveSound& y = copy2[k];
                if (x.freq != y.freq || x.sweepEnd != y.sweepEnd || x.totalSamples != y.totalSamples ||
                    x.samplesLeft != y.samplesLeft || x.volume != y.volume || x.type != y.type ||
                    x.band != y.band || x.phase != y.phase || x.filterLP != y.filterLP) { same = false; break; }
            }
        }
        if (!same) {
            printf("    [excluded] %s parameters changed between two consecutive calls\n", cases[i].name);
            allUnvaried = false;
        }
        if (AudioSfxTestAccess::sfxCounter(a) != c0) {
            printf("    [excluded] %s advanced sfxVarCounter\n", cases[i].name);
            allCountersStill = false;
        }
        for (int s = 0; s < AudioSfxTestAccess::svarCount(); ++s)
            if (AudioSfxTestAccess::sfxSeq(a, s) != seqBefore[s]) {
                printf("    [excluded] %s advanced sfxVarSeq[%d]\n", cases[i].name, s);
                allCountersStill = false;
            }
    }
    CHECK(allNonEmpty, "all excluded SFX still enqueue their partials");
    CHECK(allExact, "all excluded SFX keep their exact original partial frequencies (no pitch shift)");
    CHECK(allUnvaried, "all excluded SFX produce identical parameters on repeated calls");
    CHECK(allCountersStill, "all excluded SFX leave the variation counters untouched (not whitelisted)");
    CHECKF(nCases >= 26, "exclusion list covers all 25 cutscene SFX + sndExplosionBig (%d cases)", nCases);
    (void)idx;
}

// ===========================================================================
//  PART 6 — A1: voice ducking envelope (timing, no step, audio continuity)
// ===========================================================================
static void testVoiceDuckingEnvelope() {
    printf("\n=== A1.1 voice ducking envelope: attack 10–90%%, release 90%%, no step ===\n");
    const int BLK = 16;                 // 0.36 ms resolution
    const int WARM = 2000;              // 45.4 ms warm-up (multiple of BLK)
    const int VOICE = 13248;            // 0.3004 s (multiple of BLK)
    const int TAIL = 44160;             // 1.001 s after voice ends
    const int TOTAL = WARM + VOICE + TAIL;
    const int VOICE_BLKS = VOICE / BLK;   // envAfter[] is indexed relative to voice start

    // --- baseline: same BGM sequence, no voice clip ---
    AudioEngine base;
    AudioSfxTestAccess::enableOffline(base);
    base.setSoundState(7, 7, 0, 0, 0);
    AudioSfxTestAccess::setMusicGain(base, 1.0f);
    std::vector<float> outBase;
    renderMono(base, TOTAL, outBase, BLK);
    CHECK(finiteAll(outBase), "baseline BGM render finite");
    CHECKF(AudioSfxTestAccess::duckEnv(base) == 1.0f,
           "without voice, duckEnv stays exactly 1.0 (offline/cutscene/self-test path)");

    // --- duck run: zero-valued voice clip triggers ducking without adding signal ---
    AudioEngine a;
    AudioSfxTestAccess::enableOffline(a);
    a.setSoundState(7, 7, 0, 0, 0);
    AudioSfxTestAccess::setMusicGain(a, 1.0f);
    std::vector<float> outDuck;
    std::vector<float> envAfter;        // env sampled at the end of each block (BLK frames)
    bool preEnvExactlyOne = true;
    outDuck.reserve((size_t)TOTAL);
    std::vector<float> blk((size_t)BLK * 2);
    int pos = 0;
    while (pos < WARM) {
        AudioSfxTestAccess::render(a, blk.data(), BLK);
        if (AudioSfxTestAccess::duckEnv(a) != 1.0f) preEnvExactlyOne = false;
        for (int i = 0; i < BLK; ++i) outDuck.push_back(blk[(size_t)i * 2]);
        pos += BLK;
    }
    AudioSfxTestAccess::addZeroVoice(a, VOICE);
    while (pos < TOTAL) {
        AudioSfxTestAccess::render(a, blk.data(), BLK);
        envAfter.push_back(AudioSfxTestAccess::duckEnv(a));
        for (int i = 0; i < BLK; ++i) outDuck.push_back(blk[(size_t)i * 2]);
        pos += BLK;
    }
    CHECK(preEnvExactlyOne, "before voice, duckEnv is exactly 1.0 at every block");
    CHECK(finiteAll(outDuck), "ducked BGM render finite (no NaN/Inf)");

    // --- attack: 10% -> 90% of the 1.0 -> 0.38 transition ---
    // env(k) is the value at sample WARM + (k+1)*BLK; initial value at WARM is 1.0.
    const float T10 = 1.0f - 0.62f * 0.10f;   // 0.938
    const float T90 = 1.0f - 0.62f * 0.90f;   // 0.442
    int k10 = -1, k90 = -1;
    for (int k = 0; k < VOICE_BLKS; ++k) {
        if (k10 < 0 && envAfter[(size_t)k] <= T10) k10 = k;
        if (k90 < 0 && envAfter[(size_t)k] <= T90) k90 = k;
    }
    CHECK(k10 >= 0 && k90 >= 0, "attack crosses both 10% and 90% thresholds");
    float attackMs = -1.0f;
    if (k10 >= 0 && k90 >= 0) {
        // endpoints: block end samples (k+1)*BLK after voice start
        attackMs = (float)((k90 - k10) * BLK) * 1000.0f / (float)kSR;
    }
    CHECKF(attackMs >= 15.0f && attackMs <= 40.0f,
           "voice duck attack 10–90%% = %.2f ms (target ~22 ms from τ=10 ms; accepted [15, 40])", attackMs);
    CHECKF(envAfter[0] > 0.90f && envAfter[0] < 1.0f,
           "first block after voice start eases down (env %.4f), no hard cut to 0.38", envAfter[0]);

    // --- steady duck level ---
    float minEnv = 1.0f, maxEnv = 0.0f;
    for (int k = 300; k < VOICE_BLKS - 10; ++k) {  // after 300 blocks (~109 ms) attack has settled
        minEnv = std::min(minEnv, envAfter[(size_t)k]);
        maxEnv = std::max(maxEnv, envAfter[(size_t)k]);
    }
    CHECKF(minEnv >= 0.375f && maxEnv <= 0.386f,
           "voice duck settles at ~0.38 (min %.4f, max %.4f)", minEnv, maxEnv);

    // --- release: 90% recovery ≈ 380 ms after voice end ---
    const float R90 = 0.38f + 0.62f * 0.90f;  // 0.938
    int kRel = -1;
    for (int k = VOICE_BLKS; k < (int)envAfter.size(); ++k) {
        if (envAfter[(size_t)k] >= R90) { kRel = k; break; }
    }
    CHECK(kRel >= 0, "release crosses the 90%-recovered threshold");
    float releaseMs = -1.0f;
    if (kRel >= 0) releaseMs = (float)((kRel + 1) * BLK - VOICE) * 1000.0f / (float)kSR;
    CHECKF(releaseMs >= 250.0f && releaseMs <= 600.0f,
           "voice duck release 90%% recovery = %.2f ms (target ~380 ms; accepted [250, 600])", releaseMs);
    const float envAtVoiceEnd = envAfter[(size_t)(VOICE_BLKS - 1)];
    const float envFirstAfter = envAfter[(size_t)VOICE_BLKS];
    CHECKF(envAtVoiceEnd <= 0.39f && envFirstAfter < 0.42f,
           "release starts smoothly (env %.4f -> %.4f), no jump back to 1.0", envAtVoiceEnd, envFirstAfter);
    const float finalEnv = envAfter.back();
    CHECKF(finalEnv >= 0.99f, "duck fully recovers by +1.0 s (env %.4f >= 0.99)", finalEnv);
    CHECK(AudioSfxTestAccess::voiceEmpty(a), "finished voice clip is removed from voiceClips");

    // --- no step: per-sample envelope slope bounded (first-order exponential) ---
    float maxStepPerSample = 0.0f;
    for (size_t k = 1; k < envAfter.size(); ++k)
        maxStepPerSample = std::max(maxStepPerSample, fabsf(envAfter[k] - envAfter[k - 1]) / (float)BLK);
    CHECKF(maxStepPerSample <= 0.005f,
           "max per-sample duckEnv step %.5f <= 0.005 (no step discontinuity)", maxStepPerSample);

    // --- audio continuity at onset/release: no click beyond the un-ducked BGM's own deltas ---
    const int ws = WARM, we = WARM + VOICE;
    const float baseOnset = maxAdjacentDelta(outBase, ws - 882, ws + 3528);
    const float duckOnset = maxAdjacentDelta(outDuck, ws - 882, ws + 3528);
    const float baseRelease = maxAdjacentDelta(outBase, we - 882, we + 3528);
    const float duckRelease = maxAdjacentDelta(outDuck, we - 882, we + 3528);
    CHECKF(duckOnset <= baseOnset * 1.5f + 0.001f,
           "BGM sample-to-sample delta at voice onset: ducked %.5f vs baseline %.5f (no click/step)",
           duckOnset, baseOnset);
    CHECKF(duckRelease <= baseRelease * 1.5f + 0.001f,
           "BGM sample-to-sample delta at voice end: ducked %.5f vs baseline %.5f (no click/step)",
           duckRelease, baseRelease);

    // --- the actual rendered BGM is attenuated to ~0.38 (not just the state variable) ---
    const int w0 = ws + 4410, w1 = ws + 11025; // 100–250 ms into the 300 ms voice
    const double rBase = rmsOf(outBase, w0, w1);
    const double rDuck = rmsOf(outDuck, w0, w1);
    const double ratio = rBase > 0.0 ? rDuck / rBase : 0.0;
    CHECKF(ratio >= 0.34 && ratio <= 0.42,
           "rendered BGM RMS during voice = %.3f x baseline (expected ~0.38; slider untouched)", ratio);
    CHECKF(AudioSfxTestAccess::bgmVolume(a) == 7 && a.getBgmVolume() == 7,
           "ducking does not overwrite the player's BGM volume slider (still 7)");
}

// ===========================================================================
//  PART 7 — A1: cutscene & Ch3 stereo buses share the same duck envelope
// ===========================================================================
static double measureBusDuckRatio(int which) {
    // which: 0 = Ch2 cutscene bus, 1 = Ch3 bus. Both engines run the identical
    // BGM clock/block sequence; the "duck" engine starts a zero voice clip at the
    // same sample as the baseline's extra pre-window blocks, so comparing the
    // same 100 ms window isolates the duck gain (~0.38).
    const int BLK = 735;
    const int WARM_BLKS = 90;     // 1.5 s warm-up
    const int PRE_BLKS = 3;       // 50 ms after voice start (attack settles)
    const int MEAS_BLKS = 6;      // 100 ms measurement window (voice still active)
    std::vector<float> outBase, outDuck;
    for (int run = 0; run < 2; ++run) {
        AudioEngine a;
        AudioSfxTestAccess::enableOffline(a);
        a.setSoundState(7, 7, 0, 0, 0);
        if (which == 0) {
            a.setCutsceneScene(2);
            a.setCutsceneMusic(true);
        } else {
            a.setCh3Scene(0);
            a.setCh3Bgm(true);
        }
        std::vector<float> blk((size_t)BLK * 2);
        for (int b = 0; b < WARM_BLKS; ++b) {
            AudioSfxTestAccess::render(a, blk.data(), BLK);
        }
        if (run == 1) AudioSfxTestAccess::addZeroVoice(a, 13248); // 0.30 s
        std::vector<float>& out = (run == 0) ? outBase : outDuck;
        for (int b = 0; b < PRE_BLKS + MEAS_BLKS; ++b) {
            AudioSfxTestAccess::render(a, blk.data(), BLK);
            if (b >= PRE_BLKS)
                out.insert(out.end(), blk.begin(), blk.end());
        }
    }
    const double rBase = stereoRms(outBase);
    const double rDuck = stereoRms(outDuck);
    return rBase > 0.0 ? rDuck / rBase : 0.0;
}

static void testCutsceneCh3Duck() {
    printf("\n=== A1.2 cutscene + Ch3 stereo buses are ducked by the same envelope ===\n");
    const double cutRatio = measureBusDuckRatio(0);
    CHECKF(cutRatio >= 0.32 && cutRatio <= 0.44,
           "Ch2 cutscene stereo BGM RMS during voice = %.3f x baseline (expected ~0.38)", cutRatio);
    const double ch3Ratio = measureBusDuckRatio(1);
    CHECKF(ch3Ratio >= 0.32 && ch3Ratio <= 0.44,
           "Ch3 stereo BGM RMS during voice = %.3f x baseline (expected ~0.38)", ch3Ratio);
}

// ===========================================================================
//  PART 8 — A1: optional event-duck interface duckBgm(depth, holdMs, releaseMs)
// ===========================================================================
static void testEventDuckInterface() {
    printf("\n=== A1.3 optional event duck interface duckBgm(depth, holdMs, releaseMs) ===\n");
    const int BLK = 32;
    AudioEngine a;
    AudioSfxTestAccess::enableOffline(a);
    a.setSoundState(7, 7, 0, 0, 0);
    AudioSfxTestAccess::setMusicGain(a, 1.0f);
    std::vector<float> discard;
    renderMono(a, 10 * BLK, discard, BLK);
    CHECKF(AudioSfxTestAccess::eventDuckEnv(a) == 1.0f,
           "eventDuckEnv is exactly 1.0 before any duckBgm() call");
    a.duckBgm(0.62f, 120, 300);   // hold 120 ms at -4.2 dB, 90% recovery in 300 ms
    std::vector<float> env;
    std::vector<float> out;
    std::vector<float> blk((size_t)BLK * 2);
    const int TOTAL_BLKS = (int)(0.8 * kSR / BLK);   // 0.8 s
    for (int b = 0; b < TOTAL_BLKS; ++b) {
        AudioSfxTestAccess::render(a, blk.data(), BLK);
        env.push_back(AudioSfxTestAccess::eventDuckEnv(a));
        for (int i = 0; i < BLK; ++i) out.push_back(blk[(size_t)i * 2]);
    }
    float minEnv = 1.0f;
    for (size_t i = 0; i < env.size(); ++i) minEnv = std::min(minEnv, env[i]);
    CHECKF(minEnv >= 0.60f && minEnv <= 0.645f,
           "event duck reaches depth ~0.62 (min eventDuckEnv %.4f)", minEnv);
    CHECK(finiteAll(out), "event-duck render has no NaN/Inf");
    // Hold ends at 120 ms = 5292 samples; recovery 90% threshold = 0.62 + 0.38*0.9 = 0.962.
    const int holdSamples = 120 * kSR / 1000;
    const float T90 = 0.62f + 0.38f * 0.90f;
    int kRel = -1;
    for (size_t k = 0; k < env.size(); ++k) {
        if (((int)(k + 1) * BLK > holdSamples) && env[k] >= T90) { kRel = (int)k; break; }
    }
    float recMs = -1.0f;
    if (kRel >= 0) recMs = (float)((kRel + 1) * BLK - holdSamples) * 1000.0f / (float)kSR;
    CHECKF(recMs >= 240.0f && recMs <= 420.0f,
           "event duck 90%% recovery = %.1f ms after hold end (requested 300 ms)", recMs);
    CHECKF(env.back() >= 0.99f, "event duck has recovered by +0.8 s (env %.4f)", env.back());
    CHECKF(AudioSfxTestAccess::bgmVolume(a) == 7, "event duck leaves the BGM slider untouched");

    // --- multiplicative composition with voice duck on actual audio ---
    // Baseline vs (zero voice 0.5 s + event duck 0.62 / 120 / 300): window 60–100 ms
    // is inside both holds → gain ≈ 0.38 * 0.62 = 0.236.
    AudioEngine base, both;
    AudioSfxTestAccess::enableOffline(base);
    AudioSfxTestAccess::enableOffline(both);
    base.setSoundState(7, 7, 0, 0, 0);
    both.setSoundState(7, 7, 0, 0, 0);
    AudioSfxTestAccess::setMusicGain(base, 1.0f);
    AudioSfxTestAccess::setMusicGain(both, 1.0f);
    AudioSfxTestAccess::addZeroVoice(both, 22050); // 0.5 s
    both.duckBgm(0.62f, 120, 300);
    std::vector<float> outB, outBoth;
    renderMono(base, 4410, outB, 16);      // 100 ms
    renderMono(both, 4410, outBoth, 16);   // 100 ms
    const int w0 = (int)(0.060 * kSR), w1 = (int)(0.100 * kSR);
    const double rb = rmsOf(outB, w0, w1);
    const double rd = rmsOf(outBoth, w0, w1);
    const double ratio = rb > 0.0 ? rd / rb : 0.0;
    CHECKF(ratio >= 0.19 && ratio <= 0.28,
           "voice duck × event duck compose multiplicatively on BGM (RMS ratio %.3f, expected ~0.236)",
           ratio);
    CHECKF(AudioSfxTestAccess::duckEnv(both) <= 0.385f && AudioSfxTestAccess::eventDuckEnv(both) >= 0.61f,
           "both envelopes active in window (voice %.3f, event %.3f)",
           AudioSfxTestAccess::duckEnv(both), AudioSfxTestAccess::eventDuckEnv(both));
}

// ===========================================================================
//  main
// ===========================================================================
int main() {
    printf("=== audio_sfx_variation: A2 deterministic SFX takes + A1 smoothed ducking ===\n");
    printf("(offline synthesis; no SDL audio device / callback thread is used)\n");
    testShootVariation24();
    testTripleSameFrame();
    testWhitelist();
    testPrismAndPhoton();
    testCutsceneExclusions();
    testVoiceDuckingEnvelope();
    testCutsceneCh3Duck();
    testEventDuckInterface();
    printf("\n=== summary: %d checks, %d failed ===\n", gChecks, gFailures);
    if (gFailures == 0) {
        printf("RESULT: PASS\n");
        return 0;
    }
    printf("RESULT: FAIL\n");
    return 1;
}
