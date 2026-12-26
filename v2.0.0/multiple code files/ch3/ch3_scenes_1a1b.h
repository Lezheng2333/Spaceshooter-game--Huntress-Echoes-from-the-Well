#pragma once

// ============================================================================
// ch3_scenes_1a1b.h — 2026-12 改版：1A「THE THRESHOLD」巨镜 / 1B「THE GLASS BRIDGE」双水晶
//   2026-12-26 art restyle ("COLD GLASS, QUIET SIGNAL"):
//     1A = empty black-glass hall; cold pewter/silver mirror frame + deep glass
//          bevel, ornate through layered bevels/crest geometry (no rose-gold);
//          amber/ivory only on the interactive crest gem while prompt/in-range;
//          deep navy floor with sparse cold rings; pale mint conduit; red eyes
//          and ice-white radial cracks stay the focal beats.
//     1B = calm indigo/violet void + sparse stars/shards; ice/silver broken-glass
//          rims; dark glass deck + cold steel/ice rails (no rose-gold nosing);
//          dark steel conduits with a thin mint energy line (no thick neon);
//          cold glass crystals -> mint as they charge; cold pewter wall mirrors.
//
//   Included by ch3_art.h inside `namespace ch3art` AFTER the shared helpers
//   (Scene / floor / proscenium / doors / actors / title card) and BEFORE
//   drawIntro / drawInteractionCues / drawWorld / drawGame.
//
//   1A: mostly empty grand hall; giant event mirror (Ch3Mirror EVENT) at
//       (400,238,288,200): colored Bryssa reflection → black shadow → red eyes
//       → lunge/punch → persistent radial cracks → shadow recedes → green
//       energy conduit from mirror back to the north door → door lit green.
//   1B: no enemies/chandeliers; black feathered chasms; glass bridge; wall
//       mirrors at 170/630,160 showing Bryssa when near; two icosahedral
//       Crystal-20s at 140/660,460 feeding an octahedral heart Crystal-8 at
//       400,320; green pipes + photons; heart spins (slow Bezier / fast /
//       splits into 8 triangular pyramids to let the player pass).
//
//   Read-only & deterministic: no rand(), no state mutation; reads Ch3View
//   (`mirrors`, `crystals`) only.
// ============================================================================

// ---- local palette (pale mint energy + obsidian glass + cold steel/ice) -----
static const Col S1_EMR      = Col{96, 224, 180};    // pale mint/emerald (not neon)
static const Col S1_EMR_HI   = Col{204, 255, 238};
static const Col S1_EMR_LO   = Col{42, 142, 114};
static const Col S1_EMR_DEEP = Col{10, 50, 44};
static const Col S1_GLASS_0  = Col{18, 34, 52};
static const Col S1_GLASS_1  = Col{5, 10, 18};
static const Col S1_BLACK    = Col{1, 2, 4};
static const Col S1_OBS      = Col{14, 20, 32};
static const Col S1_OBS_HI   = Col{54, 72, 94};
// cold structure palette: steel / pewter / ice (frames, rails, rims, sockets)
static const Col S1_STEEL_0  = Col{22, 32, 46};
static const Col S1_STEEL_1  = Col{46, 60, 78};
static const Col S1_STEEL_2  = Col{76, 94, 114};
static const Col S1_STEEL_HI = Col{158, 180, 200};
static const Col S1_PEWTER_0 = Col{62, 78, 96};
static const Col S1_PEWTER_1 = Col{118, 136, 156};
static const Col S1_PEWTER_2 = Col{166, 184, 202};
static const Col S1_PEWTER_HI= Col{218, 233, 245};
static const Col S1_ICE      = Col{196, 218, 234};
static const Col S1_ICE_HI   = Col{234, 245, 252};
static const Col S1_INDIGO_0 = Col{8, 9, 28};
static const Col S1_INDIGO_1 = Col{20, 18, 52};

// ---- small local helpers ----------------------------------------------------
static inline double s1_cl01(double v) { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); }
static inline double s1_lerp(double a, double b, double t) { return a + (b - a) * t; }

struct S1PathPt { double x, y; };

// ---- smooth cable paths (Catmull-Rom, sampled) ------------------------------
// Every conduit in 1A/1B is a naturally curving cable/wire: hand-tuned control
// points → Catmull-Rom → sampled polyline with per-sample "up" normals. Energy
// fill, packets, the advancing front and photons all follow the SAME curve.
static const int S1_CABLE_MAX = 64;
struct S1Cable {
    S1PathPt p[S1_CABLE_MAX];
    double nx[S1_CABLE_MAX], ny[S1_CABLE_MAX];   // unit normal, always pointing up (ny <= 0)
    double cum[S1_CABLE_MAX];                    // cumulative arc length
    int n;
    double len;
};

static inline void s1BuildCable(const S1PathPt* cp, int nc, S1Cable& c) {
    c.n = 0; c.len = 0.0;
    if (nc < 2) return;
    const int steps = 2;
    int n = (nc - 1) * steps + 1;
    if (n > S1_CABLE_MAX) n = S1_CABLE_MAX;
    int k = 0;
    for (int i = 0; i < nc - 1 && k < n; ++i) {
        const S1PathPt& p0 = cp[i > 0 ? i - 1 : 0];
        const S1PathPt& p1 = cp[i];
        const S1PathPt& p2 = cp[i + 1];
        const S1PathPt& p3 = cp[i + 2 < nc ? i + 2 : nc - 1];
        int last = (i == nc - 2) ? steps : steps - 1;
        for (int st = 0; st <= last && k < n; ++st) {
            double t = (double)st / (double)steps, t2 = t * t, t3 = t2 * t;
            double x = 0.5 * ((2.0 * p1.x) + (-p0.x + p2.x) * t
                              + (2.0 * p0.x - 5.0 * p1.x + 4.0 * p2.x - p3.x) * t2
                              + (-p0.x + 3.0 * p1.x - 3.0 * p2.x + p3.x) * t3);
            double y = 0.5 * ((2.0 * p1.y) + (-p0.y + p2.y) * t
                              + (2.0 * p0.y - 5.0 * p1.y + 4.0 * p2.y - p3.y) * t2
                              + (-p0.y + 3.0 * p1.y - 3.0 * p2.y + p3.y) * t3);
            c.p[k].x = x; c.p[k].y = y; ++k;
        }
    }
    c.n = k;
    if (c.n < 2) return;
    for (int i = 0; i < c.n; ++i) {
        int ia = i > 0 ? i - 1 : 0, ib = i + 1 < c.n ? i + 1 : c.n - 1;
        double tx = c.p[ib].x - c.p[ia].x, ty = c.p[ib].y - c.p[ia].y;
        double l = std::sqrt(tx * tx + ty * ty);
        if (l < 0.0001) { tx = 1.0; ty = 0.0; l = 1.0; }
        double nx = -ty / l, ny = tx / l;
        if (ny > 0.0) { nx = -nx; ny = -ny; }
        c.nx[i] = nx; c.ny[i] = ny;
        if (i == 0) c.cum[0] = 0.0;
        else {
            double dx = c.p[i].x - c.p[i - 1].x, dy = c.p[i].y - c.p[i - 1].y;
            c.cum[i] = c.cum[i - 1] + std::sqrt(dx * dx + dy * dy);
        }
    }
    c.len = c.cum[c.n - 1];
}

// point + upward normal at arc fraction f (0..1)
static inline void s1CableAt(const S1Cable& c, double f, double& x, double& y, double& nx, double& ny) {
    if (c.n < 2 || c.len < 0.001) { x = 0.0; y = 0.0; nx = 0.0; ny = -1.0; return; }
    f = s1_cl01(f);
    double want = f * c.len;
    int i = 0;
    while (i < c.n - 2 && c.cum[i + 1] < want) ++i;
    double seg = c.cum[i + 1] - c.cum[i];
    double t = seg > 0.0001 ? (want - c.cum[i]) / seg : 0.0;
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    x = c.p[i].x + (c.p[i + 1].x - c.p[i].x) * t;
    y = c.p[i].y + (c.p[i + 1].y - c.p[i].y) * t;
    nx = c.nx[i] + (c.nx[i + 1] - c.nx[i]) * t;
    ny = c.ny[i] + (c.ny[i + 1] - c.ny[i]) * t;
    double l = std::sqrt(nx * nx + ny * ny);
    if (l < 0.0001) { nx = 0.0; ny = -1.0; } else { nx /= l; ny /= l; }
}

// ---- hand-tuned cable routes -------------------------------------------------
// 1A: mirror back (right edge, tucked under the frame) → swinging slack loop →
//     along the upper floor → north door terminal (424,96).
static inline const S1Cable& s1Cable1ADoor() {
    static S1Cable c;
    static bool init = false;
    if (!init) {
        init = true;
        static const S1PathPt cp[] = {
            {532, 162}, {558, 180}, {592, 182}, {608, 156}, {602, 124},
            {576, 108}, {542, 116}, {508, 126}, {478, 120}, {452, 106}, {424, 96}
        };
        s1BuildCable(cp, (int)(sizeof(cp) / sizeof(cp[0])), c);
    }
    return c;
}
// 1B pipe A: left Crystal-20 socket → wavy run along the south platform → up
// tucked along the bridge's left rail → Crystal-8 base (400,338).
static inline const S1Cable& s1Cable1BA() {
    static S1Cable c;
    static bool init = false;
    if (!init) {
        init = true;
        static const S1PathPt cp[] = {
            {140, 478}, {150, 500}, {188, 512}, {228, 504}, {260, 486}, {294, 488},
            {324, 504}, {352, 512}, {369, 496}, {372, 462}, {368, 424}, {369, 390}, {382, 360}, {400, 338}
        };
        s1BuildCable(cp, (int)(sizeof(cp) / sizeof(cp[0])), c);
    }
    return c;
}
// 1B pipe B: right Crystal-20 socket → wavy run (different phase from A) → up
// tucked along the bridge's right rail → Crystal-8 base (402,340).
static inline const S1Cable& s1Cable1BB() {
    static S1Cable c;
    static bool init = false;
    if (!init) {
        init = true;
        static const S1PathPt cp[] = {
            {660, 478}, {650, 500}, {614, 512}, {574, 504}, {542, 486}, {508, 488},
            {478, 504}, {452, 512}, {438, 498}, {434, 468}, {434, 430}, {431, 394}, {419, 362}, {402, 340}
        };
        s1BuildCable(cp, (int)(sizeof(cp) / sizeof(cp[0])), c);
    }
    return c;
}
// 1B heart base → north door: S-curving cable climbing the bridge (out from under
// the Crystal-8 base) → gentle sway across the upper floor → door terminal (400,96).
static inline const S1Cable& s1Cable1BDoor() {
    static S1Cable c;
    static bool init = false;
    if (!init) {
        init = true;
        static const S1PathPt cp[] = {
            {400, 330}, {406, 298}, {422, 270}, {428, 240}, {418, 210},
            {398, 180}, {392, 150}, {398, 126}, {402, 110}, {400, 96}
        };
        s1BuildCable(cp, (int)(sizeof(cp) / sizeof(cp[0])), c);
    }
    return c;
}

// ---- energy conduit renderer (cold steel sheath + thin mint energy line) -----
// A slim dark-steel conduit lying on the floor: soft contact shadow, slate casing
// with a cylindrical highlight, dark inner channel with a dormant mint thread,
// then a single pale-mint energy line + restrained halo that fills along the
// curve (brightening as the conduit charges), a few slow packets, a focused
// moving front head and small cold steel collars (no rose-gold, no thick neon).
static inline void drawCable(const Scene& s, const S1Cable& c, double fill01,
                             double flowPhase, int glowK = 100) {
    SDL_Renderer* r = s.r;
    fill01 = s1_cl01(fill01);
    if (c.n < 2 || c.len < 2.0) return;

    // per-segment helper: stroke an offset strip along the sampled cable
    // (offset along the "up" normal + optional fixed xy offset)
    auto strip = [&](double f0, double f1, double half, double nOff, double ox, double oy,
                     const Col& col, int alpha) {
        if (alpha <= 0 || half <= 0.05) return;
        f0 = s1_cl01(f0); f1 = s1_cl01(f1);
        if (f1 <= f0 + 0.0004) return;
        double m0 = f0 * (c.n - 1), m1 = f1 * (c.n - 1);
        int i0 = (int)std::floor(m0), i1 = (int)std::ceil(m1);
        if (i0 < 0) i0 = 0;
        if (i1 > c.n - 1) i1 = c.n - 1;
        if (i1 <= i0) return;
        // wide casing/shadow strips can skip every other sample (the 14px cable
        // hides the chord error); thin fill/highlight strips use every sample.
        int stride = (half >= 1.5) ? 2 : 1;
        double px = 0.0, py = 0.0;
        bool havePrev = false;
        int lastK = i0;
        for (int k = i0; k <= i1; k += stride) {
            double f = (double)k / (double)(c.n - 1);
            double x, y, nx, ny;
            s1CableAt(c, f, x, y, nx, ny);
            double qx = x + nx * nOff + ox, qy = y + ny * nOff + oy;
            if (havePrev) thickC(r, px, py, qx, qy, half * 2.0, col, alpha);
            px = qx; py = qy; havePrev = true; lastK = k;
        }
        if (lastK != i1 && havePrev) {
            double f = (double)i1 / (double)(c.n - 1);
            double x, y, nx, ny;
            s1CableAt(c, f, x, y, nx, ny);
            thickC(r, px, py, x + nx * nOff + ox, y + ny * nOff + oy, half * 2.0, col, alpha);
        }
    };
    // ---- soft floor shadow (conduit sits ON the floor, not floating) ----
    strip(0.0, 1.0, 7.0, 0.0, 2.6, 4.8, Col{2, 3, 6}, 88);

    // ---- slim steel/slate casing (dark, quiet; reads as a conduit, not a tentacle) ----
    strip(0.0, 1.0, 5.4, 0.0, 0.0, 0.0, Col{4, 6, 10}, 255);        // dark rim
    strip(0.0, 1.0, 4.5, 0.0, 0.0, 0.0, Col{20, 28, 40}, 255);       // slate body
    strip(0.0, 1.0, 3.3, 0.0, 0.0, 0.0, Col{36, 48, 62}, 255);       // lit centre
    strip(0.0, 1.0, 1.0, 3.2, 0.0, 0.0, Col{104, 126, 148}, 140);    // cylindrical highlight
    strip(0.0, 1.0, 1.6, -2.8, 0.0, 0.0, Col{5, 7, 11}, 140);        // under-shadow

    // ---- braided insulation ticks (sparse, subtle) ----
    {
        int ticks = (int)(c.len / 19.0);
        if (ticks < 3) ticks = 3;
        if (ticks > 20) ticks = 20;
        for (int k = 0; k < ticks; ++k) {
            double f = ((double)k + 0.5) / (double)ticks;
            double x, y, nx, ny;
            s1CableAt(c, f, x, y, nx, ny);
            double tx = ny, ty = -nx;
            lineC(r, x + nx * 3.2 - tx * 1.5, y + ny * 3.2 - ty * 1.5,
                  x - nx * 3.2 + tx * 1.5, y - ny * 3.2 + ty * 1.5, Col{88, 108, 128}, 40);
        }
    }

    // ---- inner energy channel ----
    strip(0.0, 1.0, 2.6, 0.0, 0.0, 0.0, Col{6, 9, 14}, 238);
    if (fill01 <= 0.004) {
        // dormant: dim mint thread + one slow glint so the conduit reads as alive
        strip(0.0, 1.0, 0.7, 0.0, 0.0, 0.0, S1_EMR_LO, 170);
        double f = std::fmod(flowPhase * 0.004, 1.0);
        double x, y, nx, ny;
        s1CableAt(c, f, x, y, nx, ny);
        glow(r, x, y, 7, S1_EMR_LO, 44, 0.8);
        fillR(r, (int)x - 1, (int)y - 1, 2, 2, S1_EMR_LO, 160);
    }

    // ---- pale mint energy line + restrained halo from the start to the front ----
    if (fill01 > 0.004) {
        // soft halo spilling onto casing/floor: keeps the filled span clearly lit
        // without turning the conduit into a thick neon tube
        strip(0.0, fill01, 14.0, 0.0, 0.0, 0.0, S1_EMR, 36);
        strip(0.0, fill01, 10.0, 0.0, 0.0, 0.0, S1_EMR, 56);
        strip(0.0, fill01, 4.2, 0.0, 0.0, 0.0, S1_EMR_LO, 170);
        strip(0.0, fill01, 2.8, 0.0, 0.0, 0.0, S1_EMR, 255);
        strip(0.0, fill01, 1.4, 0.0, 0.0, 0.0, S1_EMR_HI, 250);
        strip(0.0, fill01, 0.45, 0.0, 0.0, 0.0, Col{244, 255, 250}, 230);
    }

    // ---- racing packets inside the filled span (few, small) ----
    if (fill01 > 0.02) {
        int packs = 3;
        for (int k = 0; k < packs; ++k) {
            double f = std::fmod(flowPhase * 0.014 + k * (1.0 / packs), 1.0) * fill01;
            double x, y, nx, ny;
            s1CableAt(c, f, x, y, nx, ny);
            double tf = s1_cl01(f - 0.016);
            double tx, ty, tnx, tny;
            s1CableAt(c, tf, tx, ty, tnx, tny);
            glow(r, tx, ty, 6, S1_EMR, 76, 0.8);
            fillR(r, (int)tx - 1, (int)ty - 1, 2, 2, S1_EMR_HI, 150);
            glow(r, x, y, 11, S1_EMR, 118, 0.82);
            glow(r, x, y, 5, S1_EMR_HI, 160, 0.82);
            star(r, x, y, 4.2, S1_EMR_HI, 205);
            disc(r, x, y, 1.8, WHITE, 240);
        }
        // ---- moving front head ----
        double hx, hy, hnx, hny;
        s1CableAt(c, fill01, hx, hy, hnx, hny);
        double hp = 0.5 + 0.5 * std::sin(flowPhase * 0.18);
        glow(r, hx, hy, 23 + 6 * hp, S1_EMR, (int)((116 + 44 * hp) * glowK / 100.0), 0.86);
        glow(r, hx, hy, 12, S1_EMR_HI, 205, 0.86);
        glow(r, hx, hy, 6, WHITE, 205, 0.86);
        ellRingC(r, hx, hy, 12 + 5 * hp, 9 + 4 * hp, S1_EMR_HI, (int)(180 + 40 * hp), 2.0, 24);
        star(r, hx, hy, 7.6 + 2.6 * hp, WHITE, 220);
        disc(r, hx, hy, 2.4, S1_EMR_HI, 255);
        disc(r, hx, hy, 1.1, WHITE, 255);
        // trailing sparks behind the front (on the filled side)
        for (int k = 0; k < 2; ++k) {
            double ft = s1_cl01(fill01 - (k + 1) * 0.024);
            double sx2, sy2, snx, sny;
            s1CableAt(c, ft, sx2, sy2, snx, sny);
            star(r, sx2 + std::sin(flowPhase * 0.2 + k * 1.7) * 1.6, sy2 - 2 - k, 3.2 - k * 0.6, S1_EMR_HI, 170 - k * 40);
        }
        glow(r, hx, hy + 3, 18, S1_EMR, (int)((44 + 14 * hp) * glowK / 100.0), 0.42);
    }

    // ---- cold steel collars at intervals (drawn over the conduit; no rose/gold) ----
    {
        double step = 84.0;
        int cnt = (int)(c.len / step);
        if (cnt < 1) cnt = 1;
        for (int k = 0; k <= cnt; ++k) {
            double f = ((double)k + 0.35) / ((double)cnt + 0.7);
            double x, y, nx, ny;
            s1CableAt(c, f, x, y, nx, ny);
            double ax = x - nx * 7.2, ay = y - ny * 7.2;
            double bx = x + nx * 7.2, by = y + ny * 7.2;
            // collar: dark base → steel band → highlight + cold rivet
            thickC(r, ax + 1.4, ay + 2.2, bx + 1.4, by + 2.2, 4.4, Col{2, 3, 6}, 120);
            thickC(r, ax, ay, bx, by, 4.0, Col{16, 22, 32}, 252);
            thickC(r, ax, ay, bx, by, 2.8, Col{62, 78, 96}, 240);
            thickC(r, ax, ay, bx, by, 1.2, Col{148, 168, 188}, 195);
            fillR(r, (int)std::lround(x + nx * 5.4) - 1, (int)std::lround(y + ny * 5.4) - 1, 2, 2,
                  Col{176, 196, 214}, 205);
        }
    }
}

// power packets for the door cable (rising toward the door while it fills)
static inline void drawCablePackets(const Scene& s, const S1Cable& c, double fill01,
                                   double flowPhase, const Col& col, int count = 3) {
    SDL_Renderer* r = s.r;
    fill01 = s1_cl01(fill01);
    if (fill01 <= 0.01 || c.n < 2) return;
    for (int k = 0; k < count; ++k) {
        double f = std::fmod(flowPhase * 0.016 + k * (1.0 / (double)count), 1.0) * fill01;
        double x, y, nx, ny;
        s1CableAt(c, f, x, y, nx, ny);
        glow(r, x, y, 9, col, 92, 0.8);
        star(r, x, y, 3.2, mixCol(col, WHITE, 0.55), 200);
        disc(r, x, y, 1.4, WHITE, 235);
    }
}

// ============================================================================
//  CRYSTAL 3D — icosahedron (20 faces) & octahedron (8 faces → 8 pyramids)
// ============================================================================
struct S1Ico { double v[12][3]; int f[20][3]; int nf; };
static inline const S1Ico& s1IcoData() {
    static S1Ico d;
    static bool init = false;
    if (!init) {
        init = true;
        const double phi = 1.6180339887498949;
        const double raw[12][3] = {
            {0, 1, phi}, {0, -1, phi}, {0, 1, -phi}, {0, -1, -phi},
            {1, phi, 0}, {-1, phi, 0}, {1, -phi, 0}, {-1, -phi, 0},
            {phi, 0, 1}, {-phi, 0, 1}, {phi, 0, -1}, {-phi, 0, -1}
        };
        for (int i = 0; i < 12; ++i) {
            double l = std::sqrt(raw[i][0] * raw[i][0] + raw[i][1] * raw[i][1] + raw[i][2] * raw[i][2]);
            if (l < 0.0001) l = 1.0;
            d.v[i][0] = raw[i][0] / l; d.v[i][1] = raw[i][1] / l; d.v[i][2] = raw[i][2] / l;
        }
        d.nf = 0;
        for (int i = 0; i < 12; ++i) {
            for (int j = i + 1; j < 12; ++j) {
                double dx = d.v[i][0] - d.v[j][0], dy = d.v[i][1] - d.v[j][1], dz = d.v[i][2] - d.v[j][2];
                if (dx * dx + dy * dy + dz * dz > 1.6) continue;
                for (int k = j + 1; k < 12; ++k) {
                    double ax = d.v[i][0] - d.v[k][0], ay = d.v[i][1] - d.v[k][1], az = d.v[i][2] - d.v[k][2];
                    if (ax * ax + ay * ay + az * az > 1.6) continue;
                    double bx = d.v[j][0] - d.v[k][0], by = d.v[j][1] - d.v[k][1], bz = d.v[j][2] - d.v[k][2];
                    if (bx * bx + by * by + bz * bz > 1.6) continue;
                    if (d.nf < 20) { d.f[d.nf][0] = i; d.f[d.nf][1] = j; d.f[d.nf][2] = k; d.nf++; }
                }
            }
        }
    }
    return d;
}

// rotate about Y (ay) then X (ax); z+ = toward viewer
static inline void s1Rot3(double x, double y, double z, double ay, double ax, double& ox, double& oy, double& oz) {
    double cy = std::cos(ay), sy = std::sin(ay);
    double x1 = x * cy + z * sy;
    double z1 = -x * sy + z * cy;
    double cx = std::cos(ax), sx = std::sin(ax);
    double y2 = y * cx - z1 * sx;
    double z2 = y * sx + z1 * cx;
    ox = x1; oy = y2; oz = z2;
}

struct S1Tri { double x[3], y[3], z; double nx, ny, nz; int piece; };

static inline void s1PushTri(S1Tri* arr, int& n, int cap, double x0, double y0, double z0,
                             double x1, double y1, double z1, double x2, double y2, double z2, int piece) {
    if (n >= cap) return;
    S1Tri& t = arr[n++];
    t.x[0] = x0; t.y[0] = y0; t.x[1] = x1; t.y[1] = y1; t.x[2] = x2; t.y[2] = y2;
    t.z = (z0 + z1 + z2) / 3.0;
    double ux = x1 - x0, uy = y1 - y0, uz = z1 - z0;
    double vx = x2 - x0, vy = y2 - y0, vz = z2 - z0;
    double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    double l = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (l < 0.0001) l = 1.0;
    t.nx = nx / l; t.ny = ny / l; t.nz = nz / l;
    t.piece = piece;
}

static inline int s1TriCmp(const void* a, const void* b) {
    const S1Tri* ta = (const S1Tri*)a;
    const S1Tri* tb = (const S1Tri*)b;
    if (ta->z < tb->z) return -1;
    if (ta->z > tb->z) return 1;
    return 0;
}


static inline void s1SortTris(S1Tri* a, int n) {
    for (int i = 1; i < n; ++i) {
        S1Tri key = a[i];
        int j = i - 1;
        while (j >= 0 && a[j].z > key.z) { a[j + 1] = a[j]; --j; }
        a[j + 1] = key;
    }
}

// light direction (upper-left, slightly from the viewer)
static const double S1_LX = -0.44, S1_LY = -0.58, S1_LZ = 0.68;

// Generic faceted solid: draws the icosahedron at (cx,cy) with radius R.
//  energy 0..1 : obsidian/dim → fluorescent emerald; flash 0..1 : hit flash.
static inline void drawIcoCrystal(SDL_Renderer* r, double cx, double cy, double R, double spinA,
                                  double energy, double flash) {
    const S1Ico& ico = s1IcoData();
    const double tilt = -0.34;
    double proj[12][3]; // sx, sy, sz
    for (int i = 0; i < 12; ++i) {
        double ox, oy, oz;
        s1Rot3(ico.v[i][0], ico.v[i][1], ico.v[i][2], spinA, tilt, ox, oy, oz);
        proj[i][0] = cx + ox * R * 1.04;
        proj[i][1] = cy + oy * R * 0.98;
        proj[i][2] = oz;
    }
    S1Tri tris[24];
    int nt = 0;
    for (int k = 0; k < ico.nf; ++k) {
        int a = ico.f[k][0], b = ico.f[k][1], c = ico.f[k][2];
        double ax = proj[a][0], ay = proj[a][1], az = proj[a][2];
        double bx = proj[b][0], by = proj[b][1], bz = proj[b][2];
        double cxp = proj[c][0], cyp = proj[c][1], czp = proj[c][2];
        // face normal in rotated 3D space (use local verts; cheap via unprojected centroid)
        double mx = (ico.v[a][0] + ico.v[b][0] + ico.v[c][0]) / 3.0;
        double my = (ico.v[a][1] + ico.v[b][1] + ico.v[c][1]) / 3.0;
        double mz = (ico.v[a][2] + ico.v[b][2] + ico.v[c][2]) / 3.0;
        double rnx, rny, rnz;
        s1Rot3(mx, my, mz, spinA, tilt, rnx, rny, rnz);
        double nl = std::sqrt(rnx * rnx + rny * rny + rnz * rnz);
        if (nl < 0.0001) nl = 1.0;
        rnx /= nl; rny /= nl; rnz /= nl;
        // orient outward
        double dotc = rnx * mx + rny * my + rnz * mz;
        if (dotc < 0) { rnx = -rnx; rny = -rny; rnz = -rnz; }
        s1PushTri(tris, nt, 24, ax, ay, az, bx, by, bz, cxp, cyp, czp, k);
        // store the true rotated normal in extra fields via re-computation below (cheap)
        tris[nt - 1].nx = rnx; tris[nt - 1].ny = rny; tris[nt - 1].nz = rnz;
    }
    s1SortTris(tris, nt);
    // body colours: cold ice-glass (idle) → pale mint (charged)
    Col dimLo = Col{20, 32, 48}, dimHi = Col{80, 104, 126};
    Col litLo = Col{20, 108, 86},  litHi = Col{186, 255, 236};
    for (int k = 0; k < nt; ++k) {
        const S1Tri& t = tris[k];
        double ndl = t.nx * S1_LX + t.ny * S1_LY + t.nz * S1_LZ;
        double sh = 0.16 + 0.84 * (ndl > 0 ? ndl : 0.0);
        if (t.nz < -0.15) sh *= 0.62;
        double e = s1_cl01(energy);
        Col lo = mixCol(dimLo, litLo, e * 0.9);
        Col hi = mixCol(dimHi, litHi, e * 0.92);
        Col c = mixCol(lo, hi, sh);
        if (flash > 0.01) c = mixCol(c, WHITE, flash * 0.72);
        SDL_Point p[3] = {{(int)std::lround(t.x[0]), (int)std::lround(t.y[0])},
                          {(int)std::lround(t.x[1]), (int)std::lround(t.y[1])},
                          {(int)std::lround(t.x[2]), (int)std::lround(t.y[2])}};
        polyC(r, p, 3, c, 242);
        // facet edge light (front faces get brighter edges with energy)
        int ea = (int)((26 + 150 * e) * (t.nz > 0 ? 1.0 : 0.32));
        if (flash > 0.01) ea = (int)(ea + 120 * flash);
        if (ea > 2) {
            Col ec = mixCol(Col{142, 168, 190}, S1_EMR_HI, e * 0.85);
            if (flash > 0.01) ec = mixCol(ec, WHITE, flash * 0.6);
            lineC(r, t.x[0], t.y[0], t.x[1], t.y[1], ec, ea);
            lineC(r, t.x[1], t.y[1], t.x[2], t.y[2], ec, ea);
            lineC(r, t.x[2], t.y[2], t.x[0], t.y[0], ec, ea);
        }
        // specular hotspot on the brightest faces (only once charged; restrained)
        if (t.nz > 0.3 && sh > 0.74 && e > 0.45) {
            double sxp = (t.x[0] + t.x[1] + t.x[2]) / 3.0, syp = (t.y[0] + t.y[1] + t.y[2]) / 3.0;
            star(r, sxp, syp, 2.6 + 2.8 * e + 2.6 * e * flash, (e > 0.88) ? WHITE : S1_EMR_HI,
                 (int)((60 + 110 * e) * (0.55 + 0.45 * flash)));
        }
    }
}

// ---- Crystal-20 (icosahedron) at CRYSTAL20_X[idx], CRYSTAL20_Y -----------------
static inline void drawCrystal20(const Scene& s, int idx, const ch3::Ch3CrystalNode& n) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const double cx = ch3::CRYSTAL20_X[idx];
    const double cy = ch3::CRYSTAL20_Y;
    double hits = (double)n.hits;
    double e = ch3::clamp01(hits / (double)ch3::CRYSTAL20_MAX_HITS);
    bool full = n.isFull();
    bool drain = (n.state == ch3::CRYSTAL_NODE_DRAIN);
    double drawE = drain ? ch3::clamp01(n.charge / (double)ch3::CRYSTAL20_MAX_HITS) : e;
    if (full) drawE = 1.0;
    double flash = n.lastHitFlash > 0 ? ch3::clamp01((double)n.lastHitFlash / 8.0) : 0.0;
    double fullFlash = n.fullFlash > 0 ? ch3::clamp01((double)n.fullFlash / 26.0) : 0.0;
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.09 + idx * 1.7);
    double bob = std::sin(anim * 0.045 + idx * 1.9) * 2.2;
    double ccx = cx, ccy = cy - 12.0 + bob;
    double R = 22.0;

    // ---- floor: shadow, restrained light pool, flush emitter socket (cold steel) ----
    ellipseC(r, cx + 7, cy + 15, 26, 9.0, SHADOW_C, 100);
    ellipseC(r, cx + 4, cy + 13, 18, 6.0, INK, 90);
    glow(r, cx, cy + 8, 50 + 12 * drawE, S1_EMR, (int)(12 + 40 * drawE + 24 * flash + 22 * fullFlash), 0.72);
    if (full) glowKey(r, cx, ccy, 40 + 8 * pulse, S1_EMR, (int)(42 + 18 * pulse), 0.9);
    // socket ring (flush on floor, cold steel bevel; turns mint with charge)
    {
        ellipseC(r, cx, cy + 12, 28, 11.5, Col{8, 12, 20}, 250);
        ellRingC(r, cx, cy + 12, 29.5, 12.6, S1_STEEL_2, 235, 2.6, 32);
        ellRingC(r, cx, cy + 12, 27.5, 11.4, S1_STEEL_HI, 190, 1.6, 32);
        ellRingC(r, cx, cy + 12, 24.0, 9.8, mixCol(Col{64, 84, 100}, S1_EMR, drawE), (int)(150 + 95 * drawE), 1.8, 30);
        ellRingC(r, cx, cy + 12, 17.0, 6.8, mixCol(Col{44, 60, 76}, S1_EMR_HI, drawE), (int)(110 + 110 * drawE), 1.4, 26);
        // three emitter prongs pointing inward on the socket (steel prongs, mint tips)
        for (int k = 0; k < 3; ++k) {
            double a = k * (2.0 * ch3::PI / 3.0) + 0.52 + idx * 0.4;
            double px0 = cx + std::cos(a) * 25.0, py0 = cy + 12 + std::sin(a) * 10.0;
            double px1 = cx + std::cos(a) * 14.0, py1 = cy + 12 + std::sin(a) * 5.6;
            thickC(r, px0, py0, px1, py1, 3.2, S1_STEEL_1, 245);
            thickC(r, px0, py0 - 1, px1, py1 - 1, 1.2, S1_STEEL_HI, 185);
            diamond(r, px0, py0, 3.0, 3.0, S1_STEEL_2, 240);
            diamond(r, px0, py0, 1.4, 1.4, drawE > 0.15 ? S1_EMR_HI : S1_STEEL_HI, (int)(120 + 110 * drawE));
        }
        // energy shimmer rising from the socket to the crystal
        for (int k = 0; k < 2; ++k) {
            double ph = std::fmod(anim * 0.014 + k * 0.5 + idx * 0.17, 1.0);
            double yy = cy + 8 - ph * 22;
            int aa = (int)((1 - ph) * (16 + 96 * drawE));
            if (aa > 2) {
                glow(r, cx + std::sin(k * 2.1 + anim * 0.04) * 8, yy, 6, S1_EMR_HI, aa, 0.9);
                fillR(r, (int)(cx + std::sin(k * 2.1 + anim * 0.04) * 8), (int)yy, 2, 2, S1_EMR_HI, aa);
            }
        }
    }

    // ---- 20-segment charge ring around the crystal (always visible progress tell) ----
    {
        double filled = full ? 20.0 : (drain ? ch3::clamp01(n.charge / 1.0) : ch3::clamp01(hits));
        double rr = 31.0 + 2.0 * fullFlash + (full ? 1.5 * pulse : 0.0);
        ringC(r, ccx, ccy, rr + 2.0, Col{8, 14, 20}, 190, 36);
        for (int k = 0; k < 20; ++k) {
            double a0 = -ch3::PI * 0.5 + k * (2.0 * ch3::PI / 20.0) + 0.035;
            double a1 = a0 + (2.0 * ch3::PI / 20.0) - 0.07;
            bool on = (k < (int)filled + 0.001);
            if (on) {
                Col c = full ? S1_EMR_HI : mixCol(S1_EMR_LO, S1_EMR, 0.4 + 0.6 * drawE);
                if (drain) c = mixCol(S1_EMR, Col{150, 190, 210}, 0.5);
                arcC(r, ccx, ccy, rr, a0, a1, c, full ? 255 : 235, 7, full ? 3.2 : 2.6);
                if (full || k >= (int)filled - 1) {
                    double am = (a0 + a1) * 0.5;
                    glow(r, ccx + std::cos(am) * rr, ccy + std::sin(am) * rr, 7, c, full ? 150 : 90);
                }
            } else {
                arcC(r, ccx, ccy, rr, a0, a1, Col{46, 60, 76}, 210, 7, 2.2);
            }
        }
        if (full) {
            double rot = anim * 0.085;
            arcC(r, ccx, ccy, rr + 5.0 + 1.5 * pulse, rot, rot + 1.3, WHITE, (int)(150 + 80 * pulse), 9, 1.8);
            // sparse outer halo ticks on FULL (4 instead of 20)
            for (int k = 0; k < 4; ++k) {
                double a = k * (2.0 * ch3::PI / 4.0) + anim * 0.03;
                star(r, ccx + std::cos(a) * (rr + 5.0), ccy + std::sin(a) * (rr + 5.0), 2.6 + 1.4 * pulse, S1_EMR_HI, (int)(80 + 70 * pulse));
            }
        }
    }

    // ---- icosahedron body (spins slowly; wobble shiver while draining) ----
    {
        double spinA = anim * 0.018 + idx * 1.3 + (drain ? std::sin(anim * 0.7) * 0.12 : 0.0);
        // inner core glow (behind body)
        int ga = (int)(18 + 90 * drawE + 70 * flash + 60 * fullFlash);
        if (ga > 3) {
            glow(r, ccx, ccy, R * (1.55 + 0.35 * drawE), S1_EMR, ga, 0.92);
            glow(r, ccx, ccy, R * (0.75 + 0.2 * drawE), S1_EMR_HI, (int)(ga * 0.7), 0.92);
        }
        drawIcoCrystal(r, ccx, ccy, R, spinA, drawE, ch3::clamp01(flash + fullFlash * 0.8));
        // core spark
        double tw = 0.5 + 0.5 * std::sin(anim * 0.1 + idx * 2.1);
        if (drawE > 0.2) {
            star(r, ccx - R * 0.28, ccy - R * 0.32, 3.0 + 4.0 * drawE + 2.5 * tw, drawE > 0.85 ? WHITE : S1_EMR_HI, (int)((60 + 160 * drawE) * (0.6 + 0.4 * tw)));
        }
    }

    // ---- burst feedback: hit ripple / FULL shock / DRAIN collapse ----
    if (flash > 0.01) {
        ellRingC(r, ccx, ccy, R + 6 + (1 - flash) * 16, R + 6 + (1 - flash) * 16, S1_EMR_HI, (int)(210 * flash), 2.4, 30);
        star(r, ccx, ccy, 12 + 14 * flash, WHITE, (int)(220 * flash));
    }
    if (fullFlash > 0.01) {
        double k = 1.0 - fullFlash;
        ellRingC(r, ccx, ccy, 34 + k * 40, 34 + k * 40, S1_EMR_HI, (int)(230 * fullFlash), 2.8, 34);
        ellRingC(r, ccx, ccy, 26 + k * 28, 26 + k * 28, WHITE, (int)(190 * fullFlash), 2.0, 30);
        for (int k2 = 0; k2 < 6; ++k2) {
            double a = k2 * ch3::PI / 3.0 + 0.3;
            star(r, ccx + std::cos(a) * (36 + k * 34), ccy + std::sin(a) * (36 + k * 34), 4.2 * (1 - k * 0.4), S1_EMR_HI, (int)(210 * fullFlash));
        }
    }
    if (drain) {
        double k = ch3::clamp01((double)n.drainTimer / (double)ch3::CRYSTAL_DRAIN_FRAMES);
        for (int j = 0; j < 2; ++j) {
            double rr = 28 + j * 12 + k * 18;
            ellRingC(r, ccx, ccy, rr, rr, Col{150, 190, 210}, (int)(120 * k * (1 - k * 0.5)), 1.4, 26);
        }
        // falling energy specs back to the pipe
        for (int j = 0; j < 3; ++j) {
            double ph = std::fmod(anim * 0.03 + j * 0.33, 1.0);
            fillR(r, (int)(cx + (j - 1.0) * 7), (int)(cy + 12 + ph * 10), 2, 2, S1_EMR_HI, (int)((1 - ph) * 170));
        }
    }
}

// ---- Crystal-8 heart (octahedron; splits into 8 pyramids) ----------------------
static inline void drawCrystalHeart(const Scene& s, const ch3::Ch3CrystalPuzzle& pz) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const ch3::Ch3CrystalHeart& h = pz.heart;
    const double bx = ch3::CRYSTAL8_X, by = ch3::CRYSTAL8_Y;   // (400,320)
    double e = s1_cl01(pz.heartFill01());
    bool full = h.full != 0;
    double drawE = full ? 1.0 : e;
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.08);
    double split = s1_cl01(h.split);
    double doorE = s1_cl01(h.doorEnergy);
    double spinA = h.spin;
    double px = s.v->px, py = s.v->py;
    double d2 = (px - bx) * (px - bx) + (py - by) * (py - by);
    bool inR1 = d2 < ch3::CRYSTAL_RANGE1 * ch3::CRYSTAL_RANGE1;
    bool inR2 = d2 < ch3::CRYSTAL_RANGE2 * ch3::CRYSTAL_RANGE2;

    // ---- range field rings (true circles; visible when charged / near) ----
    {
        bool showR = full || d2 < 190.0 * 190.0;
        if (showR) {
            double a1 = full ? (inR1 ? 68.0 : 32.0) + 16.0 * pulse : 20.0 + (inR1 ? 24.0 : 0.0);
            double a2 = full ? (inR2 ? 78.0 : 32.0) + 20.0 * pulse : 14.0 + (inR2 ? 26.0 : 0.0);
            Col rc1 = (full && inR1) ? S1_EMR_HI : S1_EMR;
            Col rc2 = (full && inR2) ? S1_EMR_HI : S1_EMR_LO;
            for (int k = 0; k < 10; ++k) {
                double a0 = k * (2.0 * ch3::PI / 10.0) + anim * 0.006;
                arcC(r, bx, by, ch3::CRYSTAL_RANGE1, a0, a0 + 0.38, rc1, (int)(a1 + 14), 7, 1.0);
                arcC(r, bx, by, ch3::CRYSTAL_RANGE1, a0 + 0.06, a0 + 0.32, rc1, (int)((a1 + 14) * 0.50), 5, 1.0);
            }
            for (int k = 0; k < 6; ++k) {
                double a0 = k * (2.0 * ch3::PI / 6.0) - anim * 0.008;
                arcC(r, bx, by, ch3::CRYSTAL_RANGE2, a0, a0 + 0.60, rc2, (int)(a2 + 14), 5, 1.0);
                arcC(r, bx, by, ch3::CRYSTAL_RANGE2, a0 + 0.09, a0 + 0.51, rc2, (int)((a2 + 14) * 0.50), 4, 1.0);
            }
            for (int k = 0; k < 2; ++k) {
                double a = k * ch3::PI;
                diamond(r, bx + std::cos(a) * ch3::CRYSTAL_RANGE1, by + std::sin(a) * ch3::CRYSTAL_RANGE1, 3.4, 3.4, rc1, (int)(a1 * 1.25));
            }
            for (int k = 0; k < 4; ++k) {
                double a = k * ch3::PI * 0.5 + ch3::PI * 0.25;
                diamond(r, bx + std::cos(a) * ch3::CRYSTAL_RANGE2, by + std::sin(a) * ch3::CRYSTAL_RANGE2, 3.0, 3.0, rc2, (int)(a2 * 1.25));
            }
            if (inR2 && full) {
                // "the heart makes way": an open corridor glow along the bridge axis
                for (int k = -2; k <= 2; ++k) {
                    double yy = by + k * 26.0;
                    if (yy > 236 && yy < 394) chevron(r, bx, yy, 9.0, -ch3::PI * 0.5, S1_EMR_HI, (int)(90 + 60 * pulse), 2.0);
                }
            }
        }
    }

    // ---- bridge socket / base (flush emitter + 20-tick heart charge ring) ----
    double baseY = by + 16.0;
    {
        ellipseC(r, bx, baseY, 38, 15.0, Col{8, 12, 18}, 240);
        ellRingC(r, bx, baseY, 40, 16.0, S1_STEEL_2, 240, 2.8, 36);
        ellRingC(r, bx, baseY, 37.5, 14.6, S1_STEEL_HI, 195, 1.6, 36);
        ellRingC(r, bx, baseY, 31.0, 12.0, mixCol(Col{64, 92, 104}, S1_EMR, drawE), (int)(150 + 95 * drawE), 2.0, 34);
        glow(r, bx, baseY, 44 + 14 * drawE, S1_EMR, (int)(16 + 38 * drawE + 36 * split), 0.62);
        glow(r, bx, baseY, 22, S1_EMR_HI, (int)(10 + 46 * drawE), 0.62);
        // 20-segment heart progress ring (2 charge per segment)
        for (int k = 0; k < 20; ++k) {
            double a0 = -ch3::PI * 0.5 + k * (2.0 * ch3::PI / 20.0) + 0.035;
            double a1 = a0 + (2.0 * ch3::PI / 20.0) - 0.07;
            bool on = ((double)k < e * 20.0 - 0.001);
            if (on) {
                Col c = full ? S1_EMR_HI : mixCol(S1_EMR_LO, S1_EMR, 0.5 + 0.5 * a1);
                arcC(r, bx, baseY, 34.0, a0, a1, c, 235, 8, 2.8);
                if (full || k >= (int)(e * 20.0) - 1) {
                    double am = (a0 + a1) * 0.5;
                    glow(r, bx + std::cos(am) * 34.0, baseY + std::sin(am) * 12.0, 7, c, full ? 130 : 82);
                }
            } else {
                arcC(r, bx, baseY, 34.0, a0, a1, Col{46, 60, 76}, 200, 8, 2.2);
            }
        }
        // central emitter prong (under the crystal) — cold steel, mint when charged
        ellipseC(r, bx, baseY - 3, 15, 6.0, Col{20, 30, 40}, 250);
        ellRingC(r, bx, baseY - 3, 15, 6.0, mixCol(S1_STEEL_2, S1_EMR, 0.5 * drawE), 235, 1.6, 24);
        diamond(r, bx, baseY - 3, 5.6, 4.0, mixCol(S1_STEEL_1, S1_EMR_HI, drawE), (int)(160 + 80 * drawE));
        // open-corridor glow when split
        if (split > 0.01) {
            ellRingC(r, bx, baseY, 38 + 34 * split, 15 + 13 * split, S1_EMR_HI, (int)(150 * (1 - split * 0.5)), 2.4, 34);
            for (int k = 0; k < 8; ++k) {
                double a = k * ch3::PI * 0.25 + 0.39;
                double rr = 44 + 26 * split;
                star(r, bx + std::cos(a) * rr, by + std::sin(a) * rr * 0.85, 3.8 + 1.8 * pulse, S1_EMR_HI, (int)(104 + 80 * pulse));
            }
        }
    }

    // ---- crystal body: octahedron (assembled) or 8 triangular pyramids (split) ----
    {
        static const double OV[6][3] = {
            {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}
        };
        static const int OF[8][3] = {
            {0, 2, 4}, {2, 1, 4}, {1, 3, 4}, {3, 0, 4},
            {2, 0, 5}, {1, 2, 5}, {3, 1, 5}, {0, 3, 5}
        };
        double R = 27.0;
        double ccy = by - 8.0 + std::sin(anim * 0.05) * 2.0;
        double tilt = -0.32;
        // scatter directions: 8 octants around the centre (screen space)
        static const double SDX[8] = {0.9239, 0.3827, -0.3827, -0.9239, -0.9239, -0.3827, 0.3827, 0.9239};
        static const double SDY[8] = {0.3827, 0.9239, 0.9239, 0.3827, -0.3827, -0.9239, -0.9239, -0.3827};
        double scatterD = 70.0 * split;
        double psc = 1.0 - 0.20 * split;      // pieces shrink a little as they clear the path
        // open corridor hint along the bridge axis while the pieces separate
        if (split > 0.02) {
            fillR(r, 393, 238, 14, 158, S1_EMR_HI, (int)(28 * split));
            fillR(r, 399, 238, 2, 158, WHITE, (int)(64 * split));
            glow(r, 400, 320, 42 + 20 * split, S1_EMR, (int)(38 * split), 0.85);
        }
        // rotate vertices
        double p3[6][3];
        for (int i = 0; i < 6; ++i) {
            double ox, oy, oz;
            s1Rot3(OV[i][0], OV[i][1], OV[i][2], spinA, tilt, ox, oy, oz);
            p3[i][0] = ox; p3[i][1] = oy; p3[i][2] = oz;
        }
        // Each octahedron face becomes a triangular pyramid (base = face verts, apex = centre);
        // when split>0 the 8 pyramids scatter along 8 directions, opening the bridge.
        S1Tri tris[40];
        int nt = 0;
        for (int k = 0; k < 8; ++k) {
            int a = OF[k][0], b = OF[k][1], c = OF[k][2];
            double vx[3] = { p3[a][0], p3[b][0], p3[c][0] };
            double vy[3] = { p3[a][1], p3[b][1], p3[c][1] };
            double vz[3] = { p3[a][2], p3[b][2], p3[c][2] };
            double sx = SDX[k] * scatterD, sy = SDY[k] * scatterD * 0.90;
            double zoff = (SDY[k] < 0.0 ? 0.26 : -0.26) * split;
            double R2 = R * psc;
            double c3c[3] = { (vx[0] + vx[1] + vx[2]) / 6.0, (vy[0] + vy[1] + vy[2]) / 6.0, (vz[0] + vz[1] + vz[2]) / 6.0 };
            for (int side = 0; side < 4; ++side) {
                double a3[3], b3[3], c3[3];
                if (side < 3) {
                    int i0 = side, i1 = (side + 1) % 3;
                    a3[0] = vx[i0]; a3[1] = vy[i0]; a3[2] = vz[i0];
                    b3[0] = vx[i1]; b3[1] = vy[i1]; b3[2] = vz[i1];
                    c3[0] = 0.0; c3[1] = 0.0; c3[2] = 0.0;
                } else {
                    a3[0] = vx[0]; a3[1] = vy[0]; a3[2] = vz[0];
                    b3[0] = vx[1]; b3[1] = vy[1]; b3[2] = vz[1];
                    c3[0] = vx[2]; c3[1] = vy[2]; c3[2] = vz[2];
                }
                double ux = b3[0] - a3[0], uy = b3[1] - a3[1], uz = b3[2] - a3[2];
                double wx = c3[0] - a3[0], wy = c3[1] - a3[1], wz = c3[2] - a3[2];
                double nx = uy * wz - uz * wy, ny = uz * wx - ux * wz, nz = ux * wy - uy * wx;
                double nl = std::sqrt(nx * nx + ny * ny + nz * nz);
                if (nl < 0.0001) nl = 1.0;
                nx /= nl; ny /= nl; nz /= nl;
                double tcx = (a3[0] + b3[0] + c3[0]) / 3.0, tcy = (a3[1] + b3[1] + c3[1]) / 3.0, tcz = (a3[2] + b3[2] + c3[2]) / 3.0;
                double ox = tcx - c3c[0], oy = tcy - c3c[1], oz = tcz - c3c[2];
                if (nx * ox + ny * oy + nz * oz < 0.0) { nx = -nx; ny = -ny; nz = -nz; }
                s1PushTri(tris, nt, 40,
                          bx + a3[0] * R2 + sx, ccy + a3[1] * R2 + sy, a3[2] + zoff,
                          bx + b3[0] * R2 + sx, ccy + b3[1] * R2 + sy, b3[2] + zoff,
                          bx + c3[0] * R2 + sx, ccy + c3[1] * R2 + sy, c3[2] + zoff, k);
                S1Tri& t = tris[nt - 1];
                t.nx = nx; t.ny = ny; t.nz = nz;
                t.piece = k * 2 + (side == 3 ? 1 : 0);   // low bit: 1 = base face, 0 = pyramid side
            }
        }
        s1SortTris(tris, nt);
        Col dimLo = Col{20, 32, 50}, dimHi = Col{82, 106, 130};
        Col litLo = Col{18, 110, 88}, litHi = Col{190, 255, 236};
        double flashGlow = full ? (0.65 + 0.35 * pulse) : 0.0;
        for (int k = 0; k < nt; ++k) {
            const S1Tri& t = tris[k];
            // approximate normal from screen-space centroid (for shading stability)
            double ndl = t.nx * S1_LX + t.ny * S1_LY + t.nz * S1_LZ;
            double sh = 0.16 + 0.84 * (ndl > 0 ? ndl : 0.0);
            if (t.nz < -0.05) sh *= 0.58;
            double ee = drawE;
            if (split > 0.15) ee = s1_lerp(drawE, 1.0, s1_cl01((split - 0.15) / 0.5));
            Col lo = mixCol(dimLo, litLo, ee * 0.92);
            Col hi = mixCol(dimHi, litHi, ee * 0.94);
            Col c = mixCol(lo, hi, s1_cl01(sh));
            if (split > 0.15) {
                bool isBase = (t.piece & 1) != 0;
                if (isBase) c = mixCol(c, S1_EMR_HI, (0.10 + 0.20 * split) * s1_cl01(0.4 + sh));
                else c = mixCol(c, Col{6, 14, 18}, 0.18 + 0.12 * split);   // darker pyramid sides → 3D read
            }
            SDL_Point p[3] = {{(int)std::lround(t.x[0]), (int)std::lround(t.y[0])},
                              {(int)std::lround(t.x[1]), (int)std::lround(t.y[1])},
                              {(int)std::lround(t.x[2]), (int)std::lround(t.y[2])}};
            polyC(r, p, 3, c, 242);
            int ea = (int)((28 + 150 * ee) * (0.45 + 0.55 * sh) + 60 * split);
            if (ea > 2) {
                Col ec = mixCol(Col{136, 162, 184}, S1_EMR_HI, ee * 0.85);
                if (split > 0.3) ec = mixCol(ec, WHITE, 0.25 * split);
                lineC(r, t.x[0], t.y[0], t.x[1], t.y[1], ec, ea);
                lineC(r, t.x[1], t.y[1], t.x[2], t.y[2], ec, ea);
                lineC(r, t.x[2], t.y[2], t.x[0], t.y[0], ec, ea);
            }
        }
        // glow behind the assembled crystal (focal-strength once fully awake)
        if (split < 0.7) {
            double gk = (1.0 - split * 0.8);
            if (full) {
                glowKey(r, bx, ccy, (R * 1.7 + 14 * drawE) * (1 - split * 0.35), S1_EMR, (int)((34 + 52 * flashGlow) * gk), 0.92);
                glowKey(r, bx, ccy, R * 1.05, S1_EMR_HI, (int)((22 + 42 * flashGlow) * gk), 0.92);
            } else {
                glow(r, bx, ccy, (R * 1.7 + 14 * drawE) * (1 - split * 0.35), S1_EMR, (int)((12 + 66 * drawE) * gk), 0.92);
                glow(r, bx, ccy, R * 1.05, S1_EMR_HI, (int)((8 + 44 * drawE) * gk), 0.92);
            }
        }
        // bright centre sparkle / awake core
        if (full && split < 0.5) {
            double tw = 0.5 + 0.5 * std::sin(anim * 0.11);
            starKey(r, bx, ccy, 8.5 + 4.5 * tw, WHITE, (int)((130 + 80 * tw) * (1 - split * 1.6)));
            for (int k = 0; k < 4; ++k) {
                double a = anim * 0.05 + k * (ch3::PI * 0.5);
                star(r, bx + std::cos(a) * 24, ccy + std::sin(a) * 18, 2.6 + 1.3 * tw, S1_EMR_HI, (int)((56 + 56 * tw) * (1 - split * 1.5)));
            }
        }
        // split: each pyramid gets a glint as it separates; glowing passage arrows at both bridge ends
        if (split > 0.05) {
            for (int k = 0; k < 8; ++k) {
                double px2 = bx + SDX[k] * scatterD * 1.04, py2 = ccy + SDY[k] * scatterD * 0.92;
                star(r, px2, py2, 3.8 + 2.0 * pulse, S1_EMR_HI, (int)(135 * split));
                glow(r, px2, py2, 10, S1_EMR, (int)(52 * split), 0.85);
            }
            for (int k = 0; k < 2; ++k) {
                chevron(r, 400.0, 248.0 + k * 8.0, 10.0, -ch3::PI * 0.5, S1_EMR_HI, (int)(190 * split), 2.2);
                chevron(r, 400.0, 386.0 - k * 8.0, 10.0, -ch3::PI * 0.5, S1_EMR_HI, (int)(190 * split), 2.2);
            }
        }
    }

    // ---- door-energy hint: a rising green shimmer from the base toward the N door ----
    if (full && doorE > 0.01) {
        double yy = baseY - 6 - doorE * 182.0;
        if (yy > 100.0) {
            glow(r, bx, yy, 16, S1_EMR, (int)(50 + 40 * pulse), 0.7);
            star(r, bx, yy, 5.0 + 2.0 * pulse, S1_EMR_HI, 220);
        }
    }
}

// ============================================================================
//  1A — THE THRESHOLD : giant event mirror + shadow + cracks + conduit
// ============================================================================

// black echo of Bryssa (mirror shadow): near-black silhouette with violet/rose rim
static inline void s1MirrorShadow(SDL_Renderer* r, double cx, double cy, double s, int alpha,
                                  bool eyesOn, double eyeA, double eyeGlow) {
    if (alpha <= 2 || s <= 0.05) return;
    const Col body = Col{4, 5, 11};
    const Col body2 = Col{11, 10, 22};
    const Col rimV = Col{92, 72, 148};
    const Col rimR = Col{150, 46, 62};
    int Aa = alpha;
    // feet smear on the glass floor
    ellipseC(r, cx, cy + 15.6 * s, 13.4 * s, 4.8 * s, INK, (int)(Aa * 0.62));
    // scarf tails behind shoulders
    tri(r, cx - 7.0 * s, cy - 6.6 * s, cx - 15.4 * s, cy - 3.0 * s, cx - 10.2 * s, cy + 1.6 * s, body, (int)(Aa * 0.95));
    tri(r, cx + 7.0 * s, cy - 6.6 * s, cx + 15.2 * s, cy - 3.4 * s, cx + 10.2 * s, cy + 1.2 * s, body, (int)(Aa * 0.95));
    thickC(r, cx - 8.0 * s, cy - 5.6 * s, cx - 14.0 * s, cy - 2.8 * s, 1.2 * s, rimV, (int)(Aa * 0.60));
    thickC(r, cx + 8.0 * s, cy - 5.6 * s, cx + 13.8 * s, cy - 3.2 * s, 1.2 * s, rimR, (int)(Aa * 0.52));
    // legs + boots
    fillRf(r, cx - 6.0 * s, cy + 6.0 * s, 4.6 * s, 8.6 * s, body, (int)(Aa * 0.98));
    fillRf(r, cx + 1.4 * s, cy + 6.0 * s, 4.6 * s, 8.6 * s, body, (int)(Aa * 0.98));
    fillRf(r, cx - 6.6 * s, cy + 13.0 * s, 5.6 * s, 2.8 * s, body2, (int)(Aa * 0.98));
    fillRf(r, cx + 1.0 * s, cy + 13.0 * s, 5.6 * s, 2.8 * s, body2, (int)(Aa * 0.98));
    fillRf(r, cx - 6.2 * s, cy + 13.0 * s, 4.6 * s, 0.8 * s, rimV, (int)(Aa * 0.34));
    fillRf(r, cx + 1.4 * s, cy + 13.0 * s, 4.6 * s, 0.8 * s, rimR, (int)(Aa * 0.34));
    // torso
    {
        SDL_Point p[6] = {
            {(int)std::lround(cx - 7.6 * s), (int)std::lround(cy - 5.0 * s)},
            {(int)std::lround(cx + 7.6 * s), (int)std::lround(cy - 5.0 * s)},
            {(int)std::lround(cx + 8.4 * s), (int)std::lround(cy + 5.6 * s)},
            {(int)std::lround(cx + 5.8 * s), (int)std::lround(cy + 7.8 * s)},
            {(int)std::lround(cx - 5.8 * s), (int)std::lround(cy + 7.8 * s)},
            {(int)std::lround(cx - 8.4 * s), (int)std::lround(cy + 5.6 * s)}
        };
        polyC(r, p, 6, body, (int)(Aa * 0.99));
    }
    // arms
    thickC(r, cx - 8.2 * s, cy - 3.4 * s, cx - 10.6 * s, cy + 4.2 * s, 4.2 * s, body, (int)(Aa * 0.98));
    thickC(r, cx + 8.2 * s, cy - 3.4 * s, cx + 10.2 * s, cy + 3.6 * s, 4.2 * s, body, (int)(Aa * 0.98));
    // rim lights (violet from left, rose from right) + faint inner body sheen
    thickC(r, cx - 7.4 * s, cy - 4.6 * s, cx - 8.2 * s, cy + 4.4 * s, 1.3 * s, rimV, (int)(Aa * 0.58));
    thickC(r, cx - 7.2 * s, cy - 5.2 * s, cx - 4.0 * s, cy - 6.5 * s, 1.2 * s, rimV, (int)(Aa * 0.54));
    thickC(r, cx + 7.8 * s, cy - 4.6 * s, cx + 8.6 * s, cy + 4.0 * s, 1.3 * s, rimR, (int)(Aa * 0.50));
    thickC(r, cx - 3.6 * s, cy - 2.4 * s, cx - 2.6 * s, cy + 4.2 * s, 1.0 * s, Col{34, 28, 54}, (int)(Aa * 0.55));
    // head + hair / scarf + visor band
    disc(r, cx, cy - 10.4 * s, 6.1 * s, body, Aa);
    tri(r, cx - 5.4 * s, cy - 12.6 * s, cx - 12.2 * s, cy - 8.4 * s, cx - 8.4 * s, cy - 5.6 * s, body, (int)(Aa * 0.96));
    tri(r, cx + 5.4 * s, cy - 12.6 * s, cx + 12.2 * s, cy - 8.8 * s, cx + 8.4 * s, cy - 6.0 * s, body, (int)(Aa * 0.96));
    fillRf(r, cx - 5.8 * s, cy - 13.4 * s, 11.6 * s, 3.0 * s, body2, (int)(Aa * 0.98));
    fillRf(r, cx - 4.6 * s, cy - 11.6 * s, 9.2 * s, 1.6 * s, Col{26, 20, 40}, (int)(Aa * 0.72));
    ellArc(r, cx, cy - 10.4 * s, 6.4 * s, 6.4 * s, ch3::PI * 0.95, ch3::PI * 1.78, rimV, (int)(Aa * 0.58), 1.3 * s, 10);
    ellArc(r, cx, cy - 10.4 * s, 6.4 * s, 6.4 * s, -0.34, 0.72, rimR, (int)(Aa * 0.48), 1.3 * s, 8);
    // ---- red eyes (large, slanted, menacing; reflection stays all-black) ----
    if (eyesOn && eyeA > 0.01) {
        double ex0 = cx - 4.5 * s, ex1 = cx + 4.5 * s;
        double ey = cy - 10.5 * s;
        int ea = (int)(Aa * s1_cl01(eyeA));
        // dark hollows so the eyes read as sockets in the black face
        ellipseC(r, ex0, ey, 4.8 * s, (1.6 + 2.3 * eyeA) * s, Col{14, 2, 6}, (int)(ea * 0.92));
        ellipseC(r, ex1, ey, 4.8 * s, (1.6 + 2.3 * eyeA) * s, Col{14, 2, 6}, (int)(ea * 0.92));
        // focal beat: crimson eye glow at full strength (the eyes are the focal point)
        glowKey(r, ex0, ey, (10.0 + 5.0 * eyeGlow) * s, CRIMSON, (int)(ea * (0.72 + 0.28 * eyeGlow)), 0.82);
        glowKey(r, ex1, ey, (10.0 + 5.0 * eyeGlow) * s, CRIMSON, (int)(ea * (0.72 + 0.28 * eyeGlow)), 0.82);
        for (int k = 0; k < 2; ++k) {
            double ex = k ? ex1 : ex0;
            double dir = k ? 1.0 : -1.0;
            // slanted almond: outer corner raised, inner corner lowered (angry squint)
            SDL_Point p[4] = {
                {(int)std::lround(ex - dir * 3.3 * s), (int)std::lround(ey + 1.4 * s)},
                {(int)std::lround(ex - dir * 0.7 * s), (int)std::lround(ey - (1.6 + 1.9 * eyeA) * s)},
                {(int)std::lround(ex + dir * 3.8 * s), (int)std::lround(ey - (0.5 + 0.5 * eyeA) * s)},
                {(int)std::lround(ex + dir * 1.5 * s), (int)std::lround(ey + (1.7 + 1.6 * eyeA) * s)}
            };
            polyC(r, p, 4, Col{255, 92, 100}, ea);
            ellipseC(r, ex, ey - 0.2 * s, (2.7 + 0.4 * eyeA) * s, (0.8 + 1.4 * eyeA) * s, Col{255, 156, 146}, ea);
            ellipseC(r, ex, ey - 0.2 * s, (1.5 + 0.3 * eyeA) * s, (0.5 + 0.85 * eyeA) * s, Col{255, 236, 230}, ea);
            fillRf(r, ex - 0.45 * s, ey - (0.55 + 1.55 * eyeA) * s, 0.9 * s, (1.0 + 3.0 * eyeA) * s, Col{48, 2, 8}, (int)(ea * 0.9));
            // angry brow slash (black face ridge with a red edge)
            thickC(r, ex - dir * 4.9 * s, ey - (3.1 + 0.9 * eyeA) * s, ex + dir * 2.5 * s, ey - (1.7 + 0.6 * eyeA) * s, 2.0 * s, Col{44, 10, 16}, (int)(ea * 0.85));
            thickC(r, ex - dir * 4.5 * s, ey - (3.6 + 0.9 * eyeA) * s, ex + dir * 2.3 * s, ey - (2.3 + 0.6 * eyeA) * s, 1.0 * s, CRIMSON, (int)(ea * 0.92));
        }
        // wide crimson bloom + saturated eye-band + lens streak + short red rays:
        // unmistakable at 800x600 and red-dominant across the whole eye zone
        glowKey(r, cx, ey, 44 * s, CRIMSON, (int)(ea * 0.42), 0.16);
        glowKey(r, cx, ey + 1.5 * s, 18 * s, CRIMSON_HI, (int)(ea * 0.34), 0.55);
        ellipseC(r, cx, ey + 0.6 * s, 30 * s, 6.4 * s, Col{170, 28, 42}, (int)(ea * 0.50));
        quadC(r, cx - 32 * s, ey - 1.1 * s, cx + 32 * s, ey - 1.1 * s, cx + 32 * s, ey + 1.1 * s, cx - 32 * s, ey + 1.1 * s, Col{236, 74, 86}, (int)(ea * 0.62));
        quadC(r, cx - 24 * s, ey - 0.45 * s, cx + 24 * s, ey - 0.45 * s, cx + 24 * s, ey + 0.45 * s, cx - 24 * s, ey + 0.45 * s, Col{255, 214, 204}, (int)(ea * 0.70));
        for (int k = 0; k < 4; ++k) {
            double a = (k - 1.5) * 0.23;
            thickC(r, cx + std::cos(a) * 10 * s, ey + std::sin(a) * 10 * s, cx + std::cos(a) * (18 + 5 * eyeGlow) * s, ey + std::sin(a) * (18 + 5 * eyeGlow) * s, 1.2 * s, CRIMSON, (int)(ea * 0.44));
        }
        // thin red heat runs below the eyes
        for (int k = 0; k < 2; ++k) {
            double exx = k ? ex1 : ex0;
            thickC(r, exx, ey + 3.4 * s, exx + (k ? 1.7 : -1.7) * s, ey + (6.6 + 6.5 * eyeA) * s, 1.1 * s, CRIMSON, (int)(Aa * 0.80 * eyeA));
        }
    }
}

// Persistent radial glass cracks from the punch impact (never shatters, no hole).
static inline void drawMirrorCracks(SDL_Renderer* r, double ix, double iy, double crack, int anim) {
    if (crack <= 0.001) return;
    double c = s1_cl01(crack);
    const double gx0 = 275.0, gx1 = 525.0, gy0 = 159.0, gy1 = 317.0;
    // ---- impact core: dark dent + white burst + splinters ----
    {
        double k = s1_cl01(c * 1.6);
        glow(r, ix, iy, 44 * k, Col{210, 236, 255}, (int)(70 * k), 0.86);
        for (int k2 = 0; k2 < 10; ++k2) {
            double a = k2 * ch3::PI * 0.2 + 0.31 + (phash01((unsigned)(k2 * 23 + 5)) - 0.5) * 0.24;
            double l = (9.0 + 12.0 * phash01((unsigned)(k2 * 41 + 9))) * k;
            thickC(r, ix, iy, ix + std::cos(a) * l, iy + std::sin(a) * l, 2.2, INK, 175);
            thickC(r, ix + std::cos(a) * l * 0.25, iy + std::sin(a) * l * 0.25, ix + std::cos(a) * l, iy + std::sin(a) * l, 1.2, Col{236, 246, 255}, 235);
        }
        // impact crater (slightly irregular dark pit)
        SDL_Point cr[9];
        for (int k2 = 0; k2 < 9; ++k2) {
            double a = k2 * (2.0 * ch3::PI / 9.0) + 0.2;
            double rr = (4.0 + 3.4 * phash01((unsigned)(k2 * 19 + 3))) * k;
            cr[k2].x = (int)std::lround(ix + std::cos(a) * rr);
            cr[k2].y = (int)std::lround(iy + std::sin(a) * rr * 0.9);
        }
        polyC(r, cr, 9, Col{8, 12, 20}, (int)(210 * k));
        star(r, ix, iy, 12.0 + 10.0 * k, WHITE, (int)(240 * k));
        star(r, ix, iy, 5.0 + 4.0 * k, Col{210, 238, 255}, 230);
        // small glass chips (stay on the glass; no hole)
        for (int k2 = 0; k2 < 7; ++k2) {
            double a = k2 * 0.9 + 0.4 + anim * 0.0;
            double rr = (11.0 + 9.0 * phash01((unsigned)(k2 * 29 + 7))) * k;
            double x = ix + std::cos(a) * rr, y = iy + std::sin(a) * rr * 0.82;
            double sz = 1.6 + 1.8 * phash01((unsigned)(k2 * 13 + 2));
            SDL_Point p[3] = { {(int)lround(x - sz), (int)lround(y + sz * 0.6)}, {(int)lround(x + sz * 0.9), (int)lround(y)}, {(int)lround(x - sz * 0.2), (int)lround(y - sz)} };
            polyC(r, p, 3, Col{34, 48, 66}, 230);
            lineC(r, p[0].x, p[0].y, p[1].x, p[1].y, Col{230, 244, 255}, 200);
        }
    }
    // ---- 13 main radial cracks (jagged; each grows with a slight stagger) ----
    for (int k = 0; k < 13; ++k) {
        double ang = -ch3::PI + k * (2.0 * ch3::PI / 13.0) + (phash01((unsigned)(k * 17 + 5)) - 0.5) * 0.34;
        double targetLen = 48.0 + 58.0 * phash01((unsigned)(k * 31 + 7));
        double local = s1_cl01((c * 1.22 - (k % 5) * 0.035) / 0.86);
        if (local <= 0.001) continue;
        double len = targetLen * local;
        int segs = 7;
        double x = ix, y = iy;
        double px = x, py = y;
        double seedA = ang;
        for (int j = 0; j < segs; ++j) {
            double t0 = (double)j / segs, t1 = (double)(j + 1) / segs;
            double aa = ang + (phash01((unsigned)(k * 131 + j * 17)) - 0.5) * 0.62;
            double nx = x + std::cos(aa) * (len / segs) * (0.7 + 0.6 * phash01((unsigned)(k * 71 + j * 29)));
            double ny = y + std::sin(aa) * (len / segs) * (0.7 + 0.6 * phash01((unsigned)(k * 71 + j * 29)));
            // keep inside the glass
            if (nx < gx0 || nx > gx1 || ny < gy0 || ny > gy1) {
                nx = nx < gx0 ? gx0 : (nx > gx1 ? gx1 : nx);
                ny = ny < gy0 ? gy0 : (ny > gy1 ? gy1 : ny);
                thickC(r, px + 1.2, py + 1.2, nx + 1.2, ny + 1.2, 2.6, INK, 150);
                thickC(r, px, py, nx, ny, 1.8, Col{214, 236, 250}, 225);
                lineC(r, px, py, nx, ny, WHITE, 175);
                px = nx; py = ny; break;
            }
            // dark underlay + bright fracture + white core
            thickC(r, px + 1.2, py + 1.2, nx + 1.2, ny + 1.2, 2.6 - 1.0 * t1, INK, 155);
            thickC(r, px, py, nx, ny, 1.9 - 0.7 * t1, Col{206, 230, 248}, 220 - (int)(40 * t1));
            lineC(r, px, py, nx, ny, WHITE, 170 - (int)(30 * t1));
            // secondary branch
            if (j == 2 + (k % 2) && phash01((unsigned)(k * 13 + 5)) > 0.46) {
                double ba = aa + (phash01((unsigned)(k + 51)) > 0.5 ? 0.95 : -0.95);
                double bl = len * 0.34 * local;
                double bx = nx + std::cos(ba) * bl, by = ny + std::sin(ba) * bl;
                if (bx > gx0 && bx < gx1 && by > gy0 && by < gy1) {
                    thickC(r, nx + 1, ny + 1, bx + 1, by + 1, 1.8, INK, 130);
                    thickC(r, nx, ny, bx, by, 1.3, Col{214, 236, 250}, 205);
                    lineC(r, nx, ny, bx, by, WHITE, 150);
                }
            }
            px = nx; py = ny;
            x = nx; y = ny;
            (void)t0;
        }
        // persistent glints near some crack tips (sparse, deterministic, cold)
        if (local > 0.85 && (k % 4 == 0)) {
            double tw = 0.5 + 0.5 * std::sin(anim * 0.045 + k * 1.7);
            star(r, px, py, 2.8 + 2.0 * tw, Col{222, 240, 255}, (int)(96 + 86 * tw));
            glow(r, px, py, 8, CYAN, (int)(30 + 28 * tw));
        } else if (local > 0.85 && (k % 4 == 2)) {
            double tw = 0.5 + 0.5 * std::sin(anim * 0.04 + k * 2.3);
            star(r, px, py, 2.2 + 1.6 * tw, Col{226, 240, 255}, (int)(72 + 60 * tw));
        }
        (void)seedA;
    }
    // ---- concentric fracture arcs around the impact (two quiet rings) ----
    for (int ring = 0; ring < 2; ++ring) {
        double rr = 17.0 + ring * 13.0;
        double growth = s1_cl01((c * 1.35 - ring * 0.14) / 0.7);
        if (growth <= 0.01) continue;
        int arcs = 4 + ring;
        for (int j = 0; j < arcs; ++j) {
            double a0 = -ch3::PI + j * (2.0 * ch3::PI / arcs) + 0.28 + ring * 0.2;
            double a1 = a0 + (0.42 + 0.22 * phash01((unsigned)(ring * 31 + j * 7))) * growth;
            double rx = rr, ry = rr * 0.9;
            // clipped arc via segments
            double prevx = ix + std::cos(a0) * rx, prevy = iy + std::sin(a0) * ry;
            for (int ss = 1; ss <= 6; ++ss) {
                double a = a0 + (a1 - a0) * ss / 6.0;
                double nx = ix + std::cos(a) * rx, ny = iy + std::sin(a) * ry;
                if (nx > gx0 && nx < gx1 && ny > gy0 && ny < gy1 && prevx > gx0 && prevx < gx1 && prevy > gy0 && prevy < gy1) {
                    thickC(r, prevx + 1, prevy + 1, nx + 1, ny + 1, 2.0, INK, 120);
                    thickC(r, prevx, prevy, nx, ny, 1.3, Col{210, 234, 250}, 195);
                    lineC(r, prevx, prevy, nx, ny, WHITE, 130);
                }
                prevx = nx; prevy = ny;
            }
        }
    }
}

// Giant event mirror in 1A: plinth + frame + dark glass + reflection/shadow/eyes/
// punch/cracks + sconces + floor pools. Drawn y-sorted with the player by drawWorld1A.
static inline void drawMirror1A(const Scene& s, const ch3::Ch3Mirror* m) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const ch3::Ch3View& v = *s.v;
    double px = v.px, py = v.py;
    int state = m ? m->state : ch3::MIRROR_IDLE;
    bool done = m && m->isDone();
    double darken = m ? s1_cl01(m->darken) : 0.0;
    double eyes = m ? s1_cl01(m->eyes) : 0.0;
    double punch = m ? s1_cl01(m->punch) : 0.0;
    double shadow = m ? s1_cl01(m->shadow) : 0.0;
    double crack = m ? s1_cl01(m->crack) : 0.0;
    double reflect = m ? s1_cl01(m->reflect) : 0.0;
    double nearK = m ? s1_cl01(m->near) : 0.0;
    bool inApproach = (state == ch3::MIRROR_APPROACH);
    bool inDarken = (state == ch3::MIRROR_DARKEN);
    bool inEyes = (state == ch3::MIRROR_EYES);
    bool inPunch = (state == ch3::MIRROR_PUNCH);
    bool inShadow = (state == ch3::MIRROR_SHADOW);
    bool inEnergy = (state == ch3::MIRROR_ENERGY);
    const double p_hit = 12.0 / (double)ch3::MIRROR_PUNCH_FRAMES;
    const double ix = 400.0, iy = 250.0;   // impact point on the glass
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.07);
    double redK = (inEyes ? eyes : 0.0) + (inPunch ? 1.0 : 0.0) + (inShadow ? (1.0 - shadow) : 0.0) * 0.5;
    if (inDarken) redK = 0.0;
    redK = s1_cl01(redK);

    // ---- floor: shadow, restrained cold light pool, crimson spill on red beats ----
    {
        // cast shadow to lower-right
        castShadow(r, 262, 146, 276, 184, 22, 24, 118);
        ellipseC(r, 400, 346, 158, 18, SHADOW_C, 112);
        ellipseC(r, 400, 352, 120, 12, INK, 96);
        // cool mirror glow on the floor in front (restrained, no warm bounce; focal pool)
        double coolA = 40 + 24 * reflect + 10 * pulse;
        glow(r, 400, 352, 152, Col{70, 150, 180}, (int)coolA, 0.34);
        floorReflect(r, 400, 356, 96, 19, CYAN, (int)(24 + 18 * reflect), 26);
        floorReflect(r, 400, 352, 58, 13, S1_ICE, (int)(16 + 12 * reflect), 20);
        if (redK > 0.01) {
            glow(r, 400, 352, 140, CRIMSON, (int)(74 * redK), 0.34);
            floorReflect(r, 400, 356, 88, 18, CRIMSON_HI, (int)(64 * redK), 26);
            ellipseC(r, 400, 356, 74, 14, Col{120, 16, 26}, (int)(44 * redK));
        }
        // AO at the plinth foot
        groundAO(r, 244, 342, 312, 14, 120);
    }

    // ---- plinth: two stepped 3D tiers in cold granite/steel ----
    {
        bevelBlock(r, 244, 324, 312, 26, 11, Col{44, 56, 74}, Col{24, 34, 50}, Col{34, 44, 60}, Col{10, 16, 26}, S1_STEEL_2, 180, 5);
        bevelBlock(r, 254, 314, 292, 24, 10, Col{52, 66, 86}, Col{28, 38, 54}, Col{40, 52, 70}, Col{14, 20, 32}, S1_STEEL_HI, 170, 5);
        // front inlay on the lower tier: 5 sparse cold marks (no alternating gold)
        for (int k = 0; k < 5; ++k) {
            double x = 300 + k * 50;
            diamond(r, x, 339, 3.0, 2.4, (k == 2) ? S1_ICE : S1_STEEL_HI, 150);
            if (k == 2) fillR(r, (int)x - 1, 338, 2, 2, mixCol(S1_ICE_HI, WHITE, 0.3), 150 + (int)(40 * pulse));
        }
        fillR(r, 264, 334, 272, 1, S1_STEEL_2, 210);
        fillR(r, 264, 340, 272, 1, Col{8, 12, 20}, 230);
        // front face cold steel nosing
        fillR(r, 246, 347, 308, 1, S1_STEEL_HI, 160);
        fillR(r, 246, 348, 308, 2, S1_STEEL_1, 240);
        fillR(r, 246, 350, 308, 1, Col{8, 11, 18}, 225);
    }

    // ---- frame: cold pewter/silver over obsidian, layered bevels; glass 272..528 x 156..320 ----
    {
        int fx0 = 256, fx1 = 544, fy0 = 138, fy1 = 338;
        int gx0 = 272, gx1 = 528, gy0 = 156, gy1 = 320;
        bool nearCue = m && m->inInteractRange(px, py);
        // outer dark bevel body
        fillR(r, fx0 - 3, fy0 - 3, fx1 - fx0 + 6, fy1 - fy0 + 6, Col{4, 6, 11}, 180);
        fillR(r, fx0, fy0, fx1 - fx0, fy1 - fy0, Col{13, 18, 28}, 255);
        // outer moldings: cold pewter, top-lit (layered highlight / face / shadow)
        vgrad(r, fx0, fy0, fx1 - fx0, 8, Col{150, 170, 190}, 255, Col{78, 94, 112}, 255);
        fillR(r, fx0, fy0, fx1 - fx0, 1, S1_PEWTER_HI, 225);
        fillR(r, fx0, fy0 + 1, fx1 - fx0, 1, S1_PEWTER_2, 160);
        fillR(r, fx0, fy0 + 6, fx1 - fx0, 1, S1_STEEL_1, 225);
        fillR(r, fx0, fy0 + 7, fx1 - fx0, 1, Col{8, 12, 20}, 240);
        hgrad(r, fx0, fy0, 8, fy1 - fy0, Col{136, 156, 176}, 255, Col{76, 92, 110}, 255);
        fillR(r, fx0, fy0, 1, fy1 - fy0, S1_PEWTER_HI, 205);
        fillR(r, fx0 + 6, fy0, 1, fy1 - fy0, S1_STEEL_1, 225);
        fillR(r, fx0 + 7, fy0, 1, fy1 - fy0, Col{8, 12, 20}, 235);
        hgrad(r, fx1 - 8, fy0, 8, fy1 - fy0, Col{80, 96, 114}, 255, Col{42, 54, 70}, 255);
        fillR(r, fx1 - 1, fy0, 1, fy1 - fy0, S1_STEEL_HI, 140);
        vgrad(r, fx0, fy1 - 10, fx1 - fx0, 10, Col{78, 94, 112}, 255, Col{34, 44, 58}, 255);
        fillR(r, fx0, fy1 - 10, fx1 - fx0, 1, S1_STEEL_1, 220);
        fillR(r, fx0, fy1 - 1, fx1 - fx0, 1, S1_STEEL_HI, 175);
        // recessed channel between outer molding and glass frame: deep shadow line + lip
        fillR(r, fx0 + 8, fy0 + 8, fx1 - fx0 - 16, 2, Col{7, 10, 17}, 235);
        fillR(r, fx0 + 8, fy0 + 10, fx1 - fx0 - 16, 1, S1_STEEL_2, 150);
        // inner fillet around the glass: stepped cold pewter (second bevel layer)
        int bx0 = gx0 - 6, bx1 = gx1 + 6, by0 = gy0 - 6, by1 = gy1 + 6;
        vgrad(r, bx0, by0, bx1 - bx0, 5, Col{190, 208, 226}, 255, Col{98, 116, 136}, 255);
        fillR(r, bx0, by0, bx1 - bx0, 1, S1_PEWTER_HI, 225);
        fillR(r, bx0, by0 + 4, bx1 - bx0, 1, S1_STEEL_1, 230);
        vgrad(r, bx0, by1 - 5, bx1 - bx0, 5, Col{94, 112, 130}, 255, Col{160, 178, 196}, 255);
        fillR(r, bx0, by1 - 1, bx1 - bx0, 1, S1_STEEL_HI, 180);
        hgrad(r, bx0, by0, 5, by1 - by0, Col{178, 196, 214}, 255, Col{90, 106, 126}, 255);
        fillR(r, bx0 + 4, by0, 1, by1 - by0, S1_STEEL_1, 230);
        hgrad(r, bx1 - 5, by0, 5, by1 - by0, Col{96, 112, 130}, 255, Col{54, 68, 84}, 255);
        fillR(r, bx1 - 1, by0, 1, by1 - by0, S1_STEEL_2, 200);
        // deep glass bevel: recessed dark slot around the glass + specular lip
        fillR(r, gx0 - 2, gy0 - 2, gx1 - gx0 + 4, 2, Col{3, 5, 9}, 240);
        fillR(r, gx0 - 2, gy0 - 2, 2, gy1 - gy0 + 4, Col{3, 5, 9}, 230);
        fillR(r, gx0 - 2, gy1, gx1 - gx0 + 4, 2, Col{26, 36, 52}, 225);
        fillR(r, gx1, gy0 - 2, 2, gy1 - gy0 + 4, Col{26, 36, 52}, 210);
        fillR(r, gx0 - 1, gy0 - 1, gx1 - gx0 + 2, 1, Col{176, 200, 220}, 130);
        // corner bosses: layered cold diamonds on stepped plates (no gold rosettes)
        for (int c = 0; c < 4; ++c) {
            double cxx = (c & 1) ? fx1 - 17 : fx0 + 17;
            double cyy = (c & 2) ? fy1 - 17 : fy0 + 17;
            fillR(r, (int)cxx - 10, (int)cyy - 10, 20, 20, Col{20, 28, 42}, 255);
            fillR(r, (int)cxx - 10, (int)cyy - 10, 20, 1, S1_STEEL_HI, 150);
            fillR(r, (int)cxx - 10, (int)cyy + 9, 20, 1, Col{6, 9, 15}, 220);
            disc(r, cxx, cyy, 8.6, Col{30, 40, 56}, 255);
            ellRingC(r, cxx, cyy, 8.6, 8.6, S1_STEEL_2, 235, 1.8, 20);
            ellRingC(r, cxx, cyy, 6.0, 6.0, S1_STEEL_HI, 165, 1.2, 18);
            diamond(r, cxx, cyy, 5.2, 5.2, S1_STEEL_1, 250);
            diamond(r, cxx, cyy, 3.4, 3.4, S1_PEWTER_2, 235);
            diamond(r, cxx, cyy, 1.5, 1.5, S1_ICE_HI, 230);
        }
        // top crest: stepped tiara + layered cold bevels; gem carries the interaction signal
        {
            int ccx = 400;
            SDL_Point crest[10] = {
                {ccx - 40, fy0}, {ccx - 40, fy0 - 9}, {ccx - 23, fy0 - 9}, {ccx - 17, fy0 - 19},
                {ccx - 6, fy0 - 19}, {ccx, fy0 - 29}, {ccx + 6, fy0 - 19}, {ccx + 17, fy0 - 19},
                {ccx + 23, fy0 - 9}, {ccx + 40, fy0 - 9}
            };
            SDL_Point crest2[10] = {
                {ccx + 40, fy0}, {ccx + 40, fy0 - 9}, {ccx + 23, fy0 - 9}, {ccx + 17, fy0 - 19},
                {ccx + 6, fy0 - 19}, {ccx, fy0 - 29}, {ccx - 6, fy0 - 19}, {ccx - 17, fy0 - 19},
                {ccx - 23, fy0 - 9}, {ccx - 40, fy0 - 9}
            };
            polyC(r, crest, 10, Col{38, 50, 68}, 255);
            polyC(r, crest2, 10, Col{17, 23, 36}, 255);
            // crest bevel edges: left/top lit, right shadowed (cold)
            thickC(r, ccx - 40, fy0 - 9, ccx - 23, fy0 - 9, 2.2, S1_STEEL_2, 235);
            thickC(r, ccx - 23, fy0 - 9, ccx - 17, fy0 - 19, 2.2, S1_STEEL_HI, 215);
            thickC(r, ccx - 17, fy0 - 19, ccx - 6, fy0 - 19, 2.2, S1_PEWTER_2, 225);
            thickC(r, ccx - 6, fy0 - 19, ccx, fy0 - 29, 2.4, S1_PEWTER_HI, 235);
            thickC(r, ccx, fy0 - 29, ccx + 6, fy0 - 19, 2.4, S1_STEEL_HI, 205);
            thickC(r, ccx + 6, fy0 - 19, ccx + 17, fy0 - 19, 2.2, S1_STEEL_2, 220);
            thickC(r, ccx + 17, fy0 - 19, ccx + 23, fy0 - 9, 2.2, S1_STEEL_2, 210);
            thickC(r, ccx + 23, fy0 - 9, ccx + 40, fy0 - 9, 2.2, S1_STEEL_1, 225);
            // inner inlay ridge
            thickC(r, ccx - 26, fy0 - 5, ccx - 12, fy0 - 5, 1.4, S1_STEEL_2, 180);
            thickC(r, ccx + 12, fy0 - 5, ccx + 26, fy0 - 5, 1.4, S1_STEEL_1, 180);
            // interactive crest gem: ivory/amber ONLY while the prompt is available;
            // cold ice when idle, crimson during EYES/PUNCH, mint once the mirror is solved
            bool gemAmber = nearCue && !(inEyes || inPunch) && !done;
            Col gemC = (inEyes || inPunch) ? CRIMSON : (done ? S1_EMR : (gemAmber ? AMBER : CYAN));
            Col gemHi = (inEyes || inPunch) ? CRIMSON_HI : (done ? S1_EMR_HI : (gemAmber ? AMBER_HI : CYAN_HI));
            double gemA = (inEyes || inPunch) ? (0.72 + 0.28 * pulse)
                        : (gemAmber ? (0.70 + 0.30 * pulse)
                        : (done ? (0.42 + 0.20 * pulse) : (0.34 + 0.20 * pulse)));
            if (gemAmber) glowKey(r, ccx, fy0 - 20, 20, AMBER, (int)(44 + 32 * gemA));
            else glow(r, ccx, fy0 - 20, 20, gemC, (int)(40 + 44 * gemA));
            diamond(r, ccx, fy0 - 20, 7.8, 10.0, Col{20, 28, 42}, 255);
            ellRingC(r, ccx, fy0 - 20, 8.4, 10.6, S1_STEEL_2, 225, 1.4, 18);
            diamond(r, ccx, fy0 - 20, 6.0, 8.2, gemC, 240);
            diamond(r, ccx, fy0 - 20, 3.3, 5.0, gemHi, 240);
            diamond(r, ccx, fy0 - 21, 1.3, 2.3, WHITE, 235);
            // small cold finials (ice, not gold)
            for (int sd = 0; sd < 2; ++sd) {
                double fx = sd ? fx1 - 8 : fx0 + 8;
                diamond(r, fx, fy0 - 6, 4.6, 7.6, Col{24, 32, 46}, 255);
                ellRingC(r, fx, fy0 - 6, 4.8, 7.8, S1_STEEL_2, 225, 1.5, 16);
                diamond(r, fx, fy0 - 6, 2.0, 3.4, S1_PEWTER_2, 220);
            }
            // crest glow spilling up the wall: crimson during red beats, cool otherwise
            glow(r, ccx, fy0 - 16, 60, (inEyes || inPunch) ? CRIMSON : (done ? S1_EMR : S1_STEEL_HI),
                 (inEyes || inPunch) ? (int)(30 + 20 * pulse) : (int)(14 + 10 * gemA), 0.6);
        }
        // crystal sconces on the side pilasters: cold brackets + cyan/ice crystals
        // (crimson during EYES/PUNCH; no amber: they are not interactables)
        for (int sd = 0; sd < 2; ++sd) {
            double sx = sd ? 550.0 : 250.0, sy = 232.0;
            double tw = 0.5 + 0.5 * std::sin(anim * 0.06 + sd * 1.8);
            bool hot = (inEyes || inPunch);
            Col scC = hot ? CRIMSON : ((done && sd == 0) ? S1_EMR : CYAN);
            Col scH = hot ? CRIMSON_HI : ((done && sd == 0) ? S1_EMR_HI : CYAN_HI);
            // bracket (cold steel)
            fillR(r, (int)sx - 7, (int)sy + 6, 14, 4, Col{28, 38, 54}, 255);
            fillR(r, (int)sx - 7, (int)sy + 6, 14, 1, S1_STEEL_HI, 185);
            tri(r, sx - 6, sy + 6, sx + 6, sy + 6, sx, sy + 12, S1_STEEL_1, 240);
            // stem + crystal
            fillR(r, (int)sx - 2, (int)sy - 3, 4, 9, Col{30, 42, 56}, 255);
            diamond(r, sx, sy - 8, 5.0, 7.6, scC, (int)(180 + 55 * tw));
            diamond(r, sx, sy - 9, 2.6, 4.2, scH, 240);
            diamond(r, sx, sy - 10, 1.1, 1.9, S1_ICE_HI, 235);
            glow(r, sx, sy - 8, 20, scC, hot ? (int)(48 + 30 * tw) : (int)(34 + 24 * tw));
            floorReflect(r, sx, 348, 14, 5, scC, 24, 12);
        }
    }

    // ---- glass interior: x 272..528, y 156..320 (deep black-glass) ----
    const int gx0 = 272, gx1 = 528, gy0 = 156, gy1 = 320;
    {
        // base deep navy glass
        vgrad(r, gx0, gy0, gx1 - gx0, gy1 - gy0, Col{16, 29, 45}, 255, Col{4, 8, 16}, 255);
        // reflected hall hints (faint cold streaks + one quiet ice arch)
        for (int k = 0; k < 5; ++k) {
            int xx = gx0 + 22 + k * 48;
            vgrad(r, xx, gy0 + 6, 8, 92, Col{84, 120, 146}, 20, Col{20, 34, 50}, 0);
            fillR(r, xx + 2, gy0 + 10, 2, 70, Col{150, 190, 210}, 13);
        }
        ellArc(r, 400, gy1 - 6, 92, 96, ch3::PI * 1.08, ch3::PI * 1.92, S1_STEEL_2, 30, 2.0, 24);
        ellArc(r, 400, gy1 - 6, 72, 76, ch3::PI * 1.12, ch3::PI * 1.88, CYAN, 20, 1.6, 24);
        // soft interior vignette
        for (int i = 0; i < 12; ++i) {
            int a = (int)((1.0 - i / 12.0) * 88);
            fillR(r, gx0, gy0 + i, gx1 - gx0, 1, INK, a);
            fillR(r, gx0, gy1 - 1 - i, gx1 - gx0, 1, INK, (int)(a * 0.7));
            fillR(r, gx0 + i, gy0, 1, gy1 - gy0, INK, (int)(a * 0.8));
            fillR(r, gx1 - 1 - i, gy0, 1, gy1 - gy0, INK, (int)(a * 0.8));
        }
        // glass brightens/tints by state
        if (reflect > 0.01) {
            fillR(r, gx0, gy0, gx1 - gx0, gy1 - gy0, Col{42, 90, 108}, (int)(24 * reflect));
        }
        if (darken > 0.01) {
            fillR(r, gx0, gy0, gx1 - gx0, gy1 - gy0, Col{9, 5, 16}, (int)(86 * darken));
            for (int i = 0; i < 10; ++i) {
                int a = (int)((1.0 - i / 10.0) * 88 * darken);
                fillR(r, gx0, gy0 + i, gx1 - gx0, 1, Col{22, 8, 28}, a);
            }
        }
        // restrained crimson glass wash during EYES / PUNCH: dark blood-glass, with
        // the red concentrated around the shadow/eyes so the glass still reads black
        if (redK > 0.01) {
            fillR(r, gx0, gy0, gx1 - gx0, gy1 - gy0, Col{88, 11, 20}, (int)(48 * redK));
            for (int i = 0; i < 14; ++i) {
                int a = (int)((1.0 - i / 14.0) * 44 * redK);
                fillR(r, gx0, gy0 + i, gx1 - gx0, 1, Col{116, 16, 24}, a);
            }
        }
    }

    // reflection placement (mirror the player's x; keep inside the glass)
    double rxp = 400.0 - (px - 400.0) * 0.40;
    if (rxp < 322.0) rxp = 322.0;
    if (rxp > 478.0) rxp = 478.0;
    double ryp = 254.0 + (py - 380.0) * 0.15;
    if (ryp < 236.0) ryp = 236.0;
    if (ryp > 280.0) ryp = 280.0;
    int reflFacing = (v.facing == 2) ? 3 : ((v.facing == 3) ? 2 : v.facing);
    const double reflScale = 1.62;

    // ---- colored reflection (idle near / APPROACH; faint after DONE) ----
    {
        double colA = done ? (reflect * 0.58) : (reflect * (1.0 - darken));
        if (colA > 0.01) {
            int al = (int)(255 * s1_cl01(colA));
            double wph = inApproach ? v.walkPhase : 0.0;
            // light behind the reflection (focal beat: full-strength cold backlight)
            glowKey(r, rxp, ryp - 2, 74, Col{96, 170, 190}, (int)(86 * colA), 0.95);
            glowKey(r, rxp, ryp - 8, 40, Col{154, 180, 208}, (int)(36 * colA), 0.95);
            ch3paint::drawBryssaImpl(r, rxp, ryp, reflFacing, wph, 0, reflScale, al, v.hasCannon != 0);
            // cool glass tint over the figure + ripple rings when near
            fillR(r, gx0, gy0, gx1 - gx0, gy1 - gy0, Col{70, 150, 170}, (int)(17 * colA));
            if (!done && nearK > 0.02) {
                for (int k = 0; k < 2; ++k) {
                    double ph = std::fmod(anim * 0.02 + k * 0.5, 1.0);
                    ellRingC(r, rxp, ryp + 6, 26 + ph * 34, 22 + ph * 28, CYAN_HI, (int)((1 - ph) * 68 * nearK), 1.4, 30);
                }
                double tw = 0.5 + 0.5 * std::sin(anim * 0.08);
                star(r, rxp + 18, ryp - 24, 3.6 + 2.2 * tw, S1_ICE_HI, (int)((84 + 74 * tw) * nearK));
            }
        }
    }

    // ---- black shadow / red eyes / lunge / punch / recede ----
    double shadowX = rxp, shadowY = ryp, shadowS = reflScale, shadowA = 0.0;
    bool shadowVisible = false;
    if (!done && darken > 0.01) {
        double a = reflect * darken;
        if (inPunch) {
            double lunge = (punch < p_hit) ? (punch / p_hit) : (1.0 - 0.22 * ((punch - p_hit) / (1.0 - p_hit)));
            lunge = s1_cl01(lunge);
            double e = lunge * lunge * (3.0 - 2.0 * lunge);
            shadowX = rxp + (400.0 - rxp) * e * 0.85;
            shadowY = ryp + (278.0 - ryp) * e * 0.92;
            shadowS = reflScale + 1.25 * e;
            shadowA = a;
            shadowVisible = true;
        } else if (inShadow) {
            double rec = s1_cl01(shadow);
            shadowX = 400.0 + (rxp - 400.0) * (1.0 - rec) * 0.4;
            shadowY = 262.0 - 46.0 * rec;
            shadowS = (reflScale + 0.95) * (1.0 - 0.62 * rec);
            shadowA = a * (1.0 - rec * rec);
            shadowVisible = (shadowA > 0.02);
        } else if (inEyes) {
            shadowX = rxp + (400.0 - rxp) * 0.55 * eyes;
            shadowY = ryp + 8.0 * eyes;
            shadowS = reflScale + 0.44 * eyes;
            shadowA = a;
            shadowVisible = true;
        } else if (inEnergy) {
            shadowVisible = false;
        } else {
            shadowX = rxp; shadowY = ryp; shadowS = reflScale;
            shadowA = a;
            shadowVisible = true;
        }
    }
    if (shadowVisible && shadowA > 0.01) {
        int sa = (int)(255 * s1_cl01(shadowA));
        // dark aura / tendrils behind the shadow
        glow(r, shadowX, shadowY - 4, 76, Col{8, 6, 16}, (int)(130 * shadowA), 0.95);
        if (inEyes || inPunch) {
            // focal beat: crimson aura around the shadow inside the glass
            glowKey(r, shadowX, shadowY - 6, 74, CRIMSON, (int)(26 + 10 * pulse), 0.78);
            glowKey(r, shadowX, shadowY - 10, 38, CRIMSON_HI, (int)(22 + 10 * pulse), 0.70);
        }
        if (inDarken || inEyes) {
            for (int k = 0; k < 4; ++k) {
                double a = k * ch3::PI * 0.5 + anim * 0.012;
                double x0 = shadowX + std::cos(a) * 13 * shadowS;
                double y0 = shadowY + std::sin(a) * 11 * shadowS;
                double x1 = shadowX + std::cos(a + 0.5) * 25 * shadowS;
                double y1 = shadowY + std::sin(a + 0.5) * 22 * shadowS;
                thickC(r, x0, y0, x1, y1, 2.2, Col{6, 5, 12}, (int)(150 * shadowA));
            }
        }
        // recede: vertical dark streaks pulling back into the glass depth
        if (inShadow) {
            double rec = s1_cl01(shadow);
            for (int k = 0; k < 9; ++k) {
                double x = shadowX + (k - 4) * 7.0;
                double top = shadowY - 20 - 26 * rec;
                thickC(r, x, top, x + (k - 4) * 1.2, shadowY + 24, 2.6, Col{3, 3, 8}, (int)((150 - std::abs(k - 4) * 22) * (1 - rec * 0.5)));
            }
        }
        double eyeA = 0.0, eyeGlow = 0.0;
        bool eyesOn = false;
        if (inEyes) { eyesOn = true; eyeA = eyes; eyeGlow = 0.6 + 0.4 * pulse; }
        else if (inPunch) { eyesOn = true; eyeA = 1.0; eyeGlow = 0.7 + 0.3 * pulse; }
        else if (inShadow) { eyesOn = true; eyeA = (1.0 - s1_cl01(shadow)); eyeGlow = 0.5; }
        s1MirrorShadow(r, shadowX, shadowY, shadowS, sa, eyesOn, eyeA, eyeGlow);
        // lunge arm + big black claw fist slamming the impact point (PUNCH)
        if (inPunch) {
            double lunge = (punch < p_hit) ? (punch / p_hit) : 1.0;
            lunge = s1_cl01(lunge);
            double e = lunge * lunge * (3.0 - 2.0 * lunge);
            double shX = shadowX + 9.0 * shadowS, shY = shadowY - 2.0 * shadowS;
            double reach = s1_cl01(0.18 + 0.82 * e);
            double fx = shX + (ix - shX) * reach, fy = shY + (iy - shY) * reach;
            if (lunge > 0.04) {
                // speed lines trailing behind the arm
                for (int k = 0; k < 5; ++k) {
                    double off = (k - 2.0) * 3.4;
                    thickC(r, shX - 12 + off * 0.4, shY + 9 + off, fx - (fx - shX) * 0.34, fy - (fy - shY) * 0.34 + off, 2.0, Col{8, 6, 14}, (int)(130 * lunge));
                }
                // arm: elbow bulge + heavy forearm
                double exm = shX + (fx - shX) * 0.5 + 7.0, eym = shY + (fy - shY) * 0.5 + 4.0;
                thickC(r, shX, shY, exm, eym, 10.0 * lunge + 4.0, Col{4, 5, 11}, 255);
                thickC(r, exm, eym, fx, fy, 9.0 * lunge + 3.0, Col{4, 5, 11}, 255);
                thickC(r, shX - 2.0, shY - 3.2, exm - 2.0, eym - 3.2, 1.8, Col{98, 78, 152}, (int)(155 * lunge));
                thickC(r, exm - 2.0, eym - 3.2, fx - 2.0, fy - 3.2, 1.8, Col{98, 78, 152}, (int)(155 * lunge));
                thickC(r, shX + 1.0, shY + 4.2, fx + 1.0, fy + 4.6, 1.6, Col{150, 48, 64}, (int)(130 * lunge));
                if (lunge > 0.82) {
                    double kk = s1_cl01((lunge - 0.82) / 0.18);
                    glow(r, ix, iy, 52 * kk, Col{255, 232, 232}, (int)(84 * kk));
                    // big clawed black fist at the impact point
                    disc(r, ix, iy, 10.0 + 5.0 * kk, Col{3, 3, 8}, 255);
                    for (int f = 0; f < 4; ++f) {
                        double a = -1.05 + f * 0.56;
                        double bx2 = ix + std::cos(a) * 11.0, by2 = iy + std::sin(a) * 9.0;
                        thickC(r, ix, iy, bx2, by2, 5.0 * kk + 1.0, Col{4, 4, 10}, 255);
                        ellRingC(r, bx2, by2, 4.2, 3.8, Col{4, 4, 10}, 255, 2.2, 12);
                        ellRingC(r, bx2, by2, 4.7, 4.3, Col{104, 80, 156}, (int)(170 * kk), 1.0, 12);
                    }
                    ellRingC(r, ix, iy, 11.5, 11.0, Col{116, 88, 168}, (int)(175 * kk), 2.0, 20);
                    star(r, ix, iy - 2, 10.0 + 8.0 * kk, Col{255, 244, 240}, (int)(195 * kk));
                }
            }
        }
    }

    // ---- EYES: brief crimson snap-open flash as the eyes widen ----
    if (inEyes && eyes > 0.12) {
        double snap = s1_cl01(1.0 - (eyes - 0.12) / 0.72);
        if (snap > 0.01) {
            double eyc = shadowY - 10.5 * shadowS;
            glowKey(r, shadowX, eyc, 48 + 22 * snap, CRIMSON_HI, (int)(130 * snap), 0.9);
            glowKey(r, shadowX, eyc, 24 + 12 * snap, WHITE, (int)(150 * snap), 0.9);
            starKey(r, shadowX, eyc, 16 + 20 * snap, Col{255, 242, 236}, (int)(235 * snap));
            ellRingC(r, shadowX, eyc, 26 + 48 * (1 - snap), 17 + 34 * (1 - snap), CRIMSON_HI, (int)(215 * snap), 2.8, 36);
            ellRingC(r, shadowX, eyc, 12 + 26 * (1 - snap), 8 + 20 * (1 - snap), WHITE, (int)(175 * snap), 1.8, 28);
            quadC(r, shadowX - 68, eyc - 1.3, shadowX + 68, eyc - 1.3, shadowX + 68, eyc + 1.3, shadowX - 68, eyc + 1.3, CRIMSON_HI, (int)(175 * snap));
        }
    }

    // ---- cracks (persist once punched) + impact flash ----
    if (crack > 0.001) {
        drawMirrorCracks(r, ix, iy, crack, anim);
        // white/red impact flash on the hit beat
        if (inPunch && punch >= p_hit) {
            double k = s1_cl01(1.0 - (punch - p_hit) / 0.30);
            if (k > 0.01) {
                glow(r, ix, iy, 70 * k, WHITE, (int)(180 * k), 0.9);
                ellRingC(r, ix, iy, 18 + 46 * (1 - k), 16 + 40 * (1 - k), Col{255, 236, 236}, (int)(230 * k), 3.0, 34);
                ellRingC(r, ix, iy, 10 + 28 * (1 - k), 9 + 24 * (1 - k), CRIMSON_HI, (int)(190 * k), 2.2, 28);
                for (int j = 0; j < 8; ++j) {
                    double a = j * ch3::PI * 0.25 + 0.25;
                    star(r, ix + std::cos(a) * (22 + 34 * (1 - k)), iy + std::sin(a) * (20 + 30 * (1 - k)), 6.0 * k, Col{255, 240, 240}, (int)(220 * k));
                }
            }
        }
    }

    // ---- glass sheen over contents + deep edge bevel + rim light ----
    {
        // two diagonal cold sheen bands (no warm band)
        quad(r, gx0 + 18, gy0, gx0 + 64, gy0, gx0 + 26, gy1, gx0 - 22, gy1, S1_ICE_HI, 13);
        quad(r, gx0 + 86, gy0, gx0 + 102, gy0, gx0 + 62, gy1, gx0 + 46, gy1, CYAN_HI, 10);
        // deep glass bevel: thicker dark top/left, thicker ice bottom/right
        for (int i = 0; i < 7; ++i) {
            fillR(r, gx0, gy0 + i, gx1 - gx0, 1, INK, (int)((1.0 - i / 7.0) * 132));
            fillR(r, gx0 + i, gy0, 1, gy1 - gy0, INK, (int)((1.0 - i / 7.0) * 110));
            fillR(r, gx0, gy1 - 1 - i, gx1 - gx0, 1, Col{160, 206, 224}, (int)((1.0 - i / 7.0) * 52));
            fillR(r, gx1 - 1 - i, gy0, 1, gy1 - gy0, Col{166, 190, 210}, (int)((1.0 - i / 7.0) * 44));
        }
        fillR(r, gx0, gy0, gx1 - gx0, 1, S1_ICE_HI, 150);
        fillR(r, gx0, gy0, 1, gy1 - gy0, S1_ICE, 112);
        fillR(r, gx0, gy1 - 1, gx1 - gx0, 1, S1_ICE_HI, 120);
    }
    // moving sheen when idle & near
    if (!done && !inPunch && !inShadow && !inEnergy && (nearK > 0.02 || inApproach || inDarken || inEyes)) {
        double sp = std::fmod(anim * 0.006, 1.0);
        double sx = gx0 + sp * (gx1 - gx0 + 80) - 40;
        quad(r, sx, gy0, sx + 26, gy0, sx - 14, gy1, sx - 40, gy1, S1_ICE_HI, (int)(14 + 10 * nearK));
    }
}

// Door helper for 1A/1B: uses the shared arch (drawDoor) then adds the room's dark
// pre-state with its own label, emerald energise front and emerald-lit open state.
static inline void drawDoor1A1B(const Scene& s, const ch3::Ch3DoorDef& d, const char* label, bool lit, double energyK) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    DoorGeom g = doorGeom(d);
    drawDoor(s, d, false);
    int ox0 = (int)g.ox0, oy0 = (int)g.oy0, ox1 = (int)g.ox1, oy1 = (int)g.oy1;
    int ow = ox1 - ox0, oh = oy1 - oy0;
    double lx = g.cx, ly = g.cy;
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.1);
    bool north = (g.side == ch3::SIDE_N);
    double iny = north ? 1.0 : -1.0;
    double lty = north ? 99.0 : (g.side == ch3::SIDE_S ? 514.0 : g.cy + 20.0);
    // 1B's S door is the open way back to 1A: an open/passable door reads cool cyan/ice,
    // not the emerald "awake energy" payoff reserved for the N span door.
    bool backOpen = (s.roomId == ch3::R_1B && g.side == ch3::SIDE_S);
    if (lit && backOpen) {
        // cool open passage (passable, not the solved-energy payoff)
        fillR(r, ox0, oy0, ow, oh, Col{10, 40, 56}, 200 + (int)(20 * pulse));
        for (int yy = 0; yy < oh; ++yy) {
            double t = 1.0 - std::fabs((yy / (double)std::max(1, oh - 1)) - 0.55) / 0.55;
            int a = (int)(120 * s1_cl01(t) + 20);
            fillR(r, ox0 + 2, oy0 + yy, std::max(1, ow - 4), 1, CYAN, a);
        }
        glow(r, lx, ly, 40, CYAN, (int)(70 + 20 * pulse), 0.85);
        glow(r, lx, ly, 22, S1_ICE_HI, (int)(52 + 18 * pulse), 0.85);
        for (int k = 0; k < 2; ++k) {
            int xx = ox0 + 11 + k * (ow - 22);
            fillR(r, xx, oy0 + 2, 2, std::max(1, oh - 4), S1_ICE_HI, (int)(58 + 32 * pulse));
        }
        fillR(r, ox0 - 1, oy0 - 1, ow + 2, 1, S1_ICE_HI, 200);
        fillR(r, ox0 - 1, oy0 + oh, ow + 2, 1, CYAN_LO, 220);
        fillR(r, ox0 - 1, oy0 - 1, 1, oh + 2, CYAN, 170);
        fillR(r, ox0 + ow, oy0 - 1, 1, oh + 2, CYAN, 170);
        // cool keystone
        double kx = lx, ky = 558.0;
        glow(r, kx, ky, 16, CYAN, (int)(84 + 30 * pulse));
        diamond(r, kx, ky, 5.2, 5.2, CYAN, 240);
        diamond(r, kx, ky, 2.4, 2.8, S1_ICE_HI, 235);
        star(r, kx, ky, 5.6 + 2.0 * pulse, CYAN_HI, 190);
        // cool light spill onto the floor (upward from the S door)
        for (int k = 0; k < 2; ++k) {
            double ww = ow * 0.85 - k * 12;
            int aa = (int)((40 - k * 12) * (0.7 + 0.3 * pulse));
            if (aa > 0) quadC(r, lx - ww * 0.5, ly + iny * 16, lx + ww * 0.5, ly + iny * 16,
                              lx + ww * 0.34, ly + iny * (42 + k * 8), lx - ww * 0.34, ly + iny * (42 + k * 8), CYAN, aa);
        }
        floorReflect(r, lx, ly + iny * 26, 26, 8, CYAN, 44, 16);
        for (int k = 0; k < 3; ++k) {
            double ph = std::fmod(anim * 0.016 + k * 0.33, 1.0);
            fillR(r, (int)(lx + (k - 1) * 12), (int)(ly + iny * (8 + ph * 26)), 2, 2, S1_ICE_HI, (int)((1 - ph) * 140));
        }
    } else if (lit) {
        // emerald-washed open arch: pale mint light spilling through the doorway
        fillR(r, ox0, oy0, ow, oh, Col{12, 94, 72}, 185 + (int)(24 * pulse));
        for (int yy = 0; yy < oh; ++yy) {
            double t = 1.0 - std::fabs((yy / (double)std::max(1, oh - 1)) - 0.55) / 0.55;
            int a = (int)((north ? 150 : 120) * s1_cl01(t) + 22);
            fillR(r, ox0 + 2, oy0 + yy, std::max(1, ow - 4), 1, S1_EMR, a);
        }
        glowKey(r, lx, ly, 50, S1_EMR, (int)(118 + 26 * pulse), 0.85);
        glowKey(r, lx, ly, 26, S1_EMR_HI, (int)(94 + 26 * pulse), 0.85);
        for (int k = 0; k < 2; ++k) {
            int xx = ox0 + 11 + k * (ow - 22);
            fillR(r, xx, oy0 + 2, 2, std::max(1, oh - 4), S1_EMR_HI, (int)(74 + 40 * pulse));
        }
        fillR(r, ox0 - 1, oy0 - 1, ow + 2, 1, S1_EMR_HI, 215);
        fillR(r, ox0 - 1, oy0 + oh, ow + 2, 1, S1_EMR_LO, 225);
        fillR(r, ox0 - 1, oy0 - 1, 1, oh + 2, S1_EMR, 195);
        fillR(r, ox0 + ow, oy0 - 1, 1, oh + 2, S1_EMR, 195);
        // emerald keystone
        double kx = north ? lx : (g.side == ch3::SIDE_S ? lx : (g.side == ch3::SIDE_W ? g.ex1 - 4 : g.ex0 + 4));
        double ky = north ? 60.0 : (g.side == ch3::SIDE_S ? 558.0 : ly);
        glowKey(r, kx, ky, 20, S1_EMR, (int)(120 + 40 * pulse));
        diamond(r, kx, ky, 5.8, 5.8, S1_EMR, 250);
        diamond(r, kx, ky, 2.8, 3.2, S1_ICE_HI, 245);
        starKey(r, kx, ky, 7.0 + 2.5 * pulse, S1_EMR_HI, 235);
        // emerald light spill onto the floor
        for (int k = 0; k < 3; ++k) {
            double ww = ow * 0.9 - k * 10;
            int aa = (int)((56 - k * 14) * (0.7 + 0.3 * pulse));
            if (aa > 0) quadC(r, lx - ww * 0.5, ly + iny * 16, lx + ww * 0.5, ly + iny * 16,
                              lx + ww * 0.34, ly + iny * (50 + k * 8), lx - ww * 0.34, ly + iny * (50 + k * 8), S1_EMR, aa);
        }
        floorReflect(r, lx, ly + iny * 28, 30, 9, S1_EMR, 66, 20);
        // rising emerald motes
        for (int k = 0; k < 4; ++k) {
            double ph = std::fmod(anim * 0.016 + k * 0.25, 1.0);
            double x = lx + std::sin(k * 2.1 + anim * 0.05) * 16;
            double y = ly + iny * (10 + ph * 42);
            glow(r, x, y, 6, S1_EMR_HI, (int)((1 - ph) * 110));
            fillR(r, (int)x, (int)y, 2, 2, S1_EMR_HI, (int)((1 - ph) * 190));
        }
    } else {
        // dark / sealed door: deep indigo shutter with a slim cold steel seam
        fillR(r, ox0, oy0, ow, oh, Col{2, 4, 8}, 128);
        fillR(r, lx, oy0 + 4, 1, oh - 8, S1_STEEL_1, 150);
        diamond(r, lx, ly, 4.0, 5.0, Col{20, 28, 42}, 235);
        diamond(r, lx, ly, 2.4, 3.2, S1_STEEL_2, 220);
        if (energyK > 0.01) {
            double kk = s1_cl01(energyK);
            // energy arriving: mint seeps across the dark shutter from its coupling
            glow(r, lx, ly, 32 + 20 * kk, S1_EMR, (int)(26 + 106 * kk), 0.9);
            glow(r, lx, ly, 18 + 10 * kk, S1_EMR_HI, (int)(10 + 72 * kk), 0.9);
            for (int j = 0; j < 3; ++j) {
                double a2 = j * (2.0 * ch3::PI / 3.0) + 0.52;
                star(r, lx + std::cos(a2) * (13 + 9 * kk), ly + std::sin(a2) * (10 + 7 * kk), 3.8 + 2.2 * kk, S1_EMR_HI, (int)(170 * kk));
            }
            for (int j = 0; j < 4; ++j) {
                double a = j * ch3::PI * 0.5 + 0.4;
                double rr = 10 + 10 * kk;
                thickC(r, lx + std::cos(a) * rr * 0.7, ly + std::sin(a) * rr * 0.55,
                       lx + std::cos(a) * rr * 1.55, ly + std::sin(a) * rr * 1.15, 1.8, S1_EMR_HI, (int)(176 * kk));
            }
            fillR(r, ox0 - 1, oy0 + oh, ow + 2, 1, S1_EMR_HI, (int)(200 * kk));
            fillR(r, ox0 - 1, oy0 - 1, ow + 2, 1, S1_EMR, (int)(130 * kk));
            for (int k = 0; k < 4; ++k) {
                double ph = std::fmod(anim * 0.02 + k * 0.25, 1.0);
                fillR(r, (int)(lx + (k - 1.5) * 9), (int)(ly + iny * (16 - ph * 26)), 2, 2, S1_EMR_HI, (int)((1 - ph) * 190 * kk));
            }
        } else {
            glow(r, lx, ly, 16, CYAN, 22);
        }
        // cover just the generic "SEALED" plate from drawDoor (compact patch; the
        // room-specific label is drawn later in the overhead pass, possibly shifted
        // to the side or hidden when the player stands on it).
        if (label && label[0]) {
            int bx = (int)lx - 30;
            int by = (int)lty - 6;
            fillR(r, bx, by, 60, 18, Col{5, 9, 15}, 244);
            fillR(r, bx, by, 60, 1, mixCol(S1_STEEL_HI, S1_EMR, 0.32), 150);
            fillR(r, bx, by + 17, 60, 1, mixCol(S1_STEEL_HI, S1_EMR, 0.18), 100);
            fillR(r, bx, by, 2, 18, S1_STEEL_2, 170);
            fillR(r, bx + 58, by, 2, 18, S1_STEEL_2, 170);
        }
    }
}

// Room-specific door label pill (drawn in the overhead pass so it reads above the
// player / conduit / energy front; 1A/1B pre-lit doors only).
static inline void drawDoorLabelPill1A1B(SDL_Renderer* r, const Font& f, double lx, double lty,
                                         const char* label, const Col& col, int alpha,
                                         double px, double py) {
    if (!label || !label[0] || alpha <= 2) return;
    int tw = textW(label, 1);
    int bx = (int)lx - tw / 2 - 8;
    int by = (int)lty - 5;
    // when the player stands on the label spot, slide the plate to the side and
    // draw a leader line back to the door so the player stays visible
    bool shifted = false;
    if (std::fabs(px - lx) < 96.0 && std::fabs(py - lty) < 36.0) {
        bx = 70;
        shifted = true;
    }
    if (bx < 4) bx = 4;
    if (bx + tw + 16 > 796) bx = 796 - tw - 16;
    if (shifted) {
        double x0 = bx + tw + 16, y0 = by + 8.0;
        double x1 = lx - 42.0, y1 = lty + 2.0;
        thickC(r, x0, y0, x1, y1, 1.4, col, (int)(alpha * 0.72));
        diamond(r, x0, y0, 3.0, 3.0, col, (int)(alpha * 0.9));
        diamond(r, x1, y1, 3.6, 3.6, col, (int)(alpha * 0.95));
        diamond(r, x1, y1, 1.7, 1.7, WHITE, (int)(alpha * 0.9));
    }
    fillR(r, bx, by, tw + 16, 16, Col{5, 9, 16}, alpha);
    fillR(r, bx + 1, by + 1, tw + 14, 1, Col{40, 54, 72}, (int)(alpha * 0.65));
    fillR(r, bx, by, tw + 16, 1, col, (int)(alpha * 0.84));
    fillR(r, bx, by + 15, tw + 16, 1, col, (int)(alpha * 0.44));
    fillR(r, bx, by, 2, 16, col, (int)(alpha * 0.58));
    fillR(r, bx + tw + 14, by, 2, 16, col, (int)(alpha * 0.58));
    diamond(r, bx + 1, by + 8, 2.4, 2.8, col, (int)(alpha * 0.9));
    text(r, f, label, bx + 8, by + 5, 1, col, alpha, true);
}

static inline void drawDoorLabels1A1B(const Scene& s) {
    SDL_Renderer* r = s.r;
    const Font& f = *s.font;
    const ch3::Ch3View& v = *s.v;
    double px = v.px, py = v.py;
    double pulse = 0.5 + 0.5 * std::sin(s.anim * 0.1);
    if (s.roomId == ch3::R_1A) {
        const ch3::Ch3Mirror* m = v.mirrors ? v.mirrors->eventMirror() : nullptr;
        bool done = m && m->isDone();
        for (size_t i = 0; i < s.rd().doors.size(); ++i) {
            const ch3::Ch3DoorDef& d = s.rd().doors[i];
            if (d.side != ch3::SIDE_N || done || s.lockOn(d.pairId)) continue;
            // sealed puzzle label: cold steel/cyan (emerald stays reserved for awake energy)
            Col c = mixCol(SILVER_HI, CYAN_HI, 0.36 + 0.18 * pulse);
            drawDoorLabelPill1A1B(r, f, d.pos, 99.0, "THE MIRROR HOLDS THE WAY", c, 244, px, py);
        }
        return;
    }
    if (s.roomId == ch3::R_1B) {
        const ch3::Ch3CrystalPuzzle* cp = v.crystals;
        for (size_t i = 0; i < s.rd().doors.size(); ++i) {
            const ch3::Ch3DoorDef& d = s.rd().doors[i];
            if (d.side == ch3::SIDE_N) {
                if (cp && cp->heart.doorLit) continue;
                bool full = cp && cp->heart.full;
                double kk = cp ? s1_cl01(cp->heart.doorEnergy) : 0.0;
                Col c = mixCol(SILVER_HI, CYAN_HI, 0.38 + 0.18 * pulse);
                if (full) c = mixCol(c, S1_EMR_HI, 0.55 + 0.35 * kk);
                drawDoorLabelPill1A1B(r, f, d.pos, 99.0, full ? "THE SPAN IS WAKING" : "FEED BOTH CRYSTALS TO WAKE THE SPAN", c, 244, px, py);
            } else if (d.side == ch3::SIDE_S) {
                if (s.lockOn(d.pairId)) continue;
                // "THE WAY BACK IS DARK" only when the player is actually down at the S door:
                // hidden at spawn and across the room, and hidden while standing on it (bottom prompt takes over)
                bool atS = (py >= 500.0 && std::fabs(px - d.pos) <= 86.0);
                bool nearS = (py >= 448.0 && std::fabs(px - d.pos) <= 120.0);
                if (atS || !nearS) continue;
                Col c = mixCol(SILVER_HI, CYAN_HI, 0.30 + 0.20 * pulse);
                drawDoorLabelPill1A1B(r, f, d.pos, 514.0, "THE WAY BACK IS DARK", c, 240, px, py);
            }
        }
    }
}

// 1A floor theme: quiet deep-navy hall — sparse cold dais rings, slim aisle, no medallions/gold.
static inline void drawTheme1A(const Scene& s, const ch3::Ch3Mirror* m) {
    SDL_Renderer* r = s.r;
    bool done = m && m->isDone();
    // soft outer darkening to focus the centre (deep navy hall)
    for (int i = 0; i < 22; ++i) {
        int a = (int)((1.0 - i / 22.0) * 58);
        fillR(r, 56, 84 + i, 688, 1, INK, a);
        fillR(r, 56, 540 - 1 - i, 688, 1, INK, a);
        fillR(r, 56 + i, 84, 1, 456, INK, a);
        fillR(r, 744 - 1 - i, 84, 1, 456, INK, a);
    }
    // soft cool light pool floating on the floor around the dais: the mirror is the
    // focal point, and it keeps the deep-navy hall from going dead
    glow(r, 400, 350, 300, Col{58, 104, 138}, 90, 0.66);
    glow(r, 400, 350, 170, Col{78, 126, 158}, 44, 0.66);
    // grand elliptical dais inlay around the mirror: three sparse cold rings (pewter + cyan hairline)
    ellRingC(r, 400, 352, 286, 96, S1_STEEL_2, 96, 1.8, 64);
    ellRingC(r, 400, 352, 246, 84, S1_STEEL_HI, 78, 1.4, 58);
    ellRingC(r, 400, 352, 204, 69, CYAN, 52, 1.2, 54);
    // eight short radial ticks between the outer rings (south half only; tiny ice marks)
    for (int k = 0; k < 8; ++k) {
        double a = k * (2.0 * ch3::PI / 8.0) + 0.3927;
        double x0 = 400 + std::cos(a) * 252.0, y0 = 352 + std::sin(a) * 88.0;
        double x1 = 400 + std::cos(a) * 284.0, y1 = 352 + std::sin(a) * 96.0;
        if (y0 > 372.0) {
            thickC(r, x0, y0, x1, y1, 1.2, S1_STEEL_2, 84);
            diamond(r, (x0 + x1) * 0.5, (y0 + y1) * 0.5, 2.6, 1.8, S1_ICE, 112);
        }
    }
    // aisle runner from the south door up to the plinth: quiet dark strip, thin cold edges
    {
        int x0 = 370, x1 = 430;
        vgrad(r, x0, 356, x1 - x0, 184, Col{17, 27, 42}, 188, Col{8, 14, 26}, 158);
        fillR(r, x0, 356, 1, 184, S1_STEEL_2, 150);
        fillR(r, x1 - 1, 356, 1, 184, S1_STEEL_2, 150);
        fillR(r, x0 + 2, 356, 1, 184, S1_STEEL_HI, 44);
        fillR(r, x1 - 3, 356, 1, 184, S1_STEEL_HI, 40);
        for (int k = 0; k < 4; ++k) {
            int yy = 388 + k * 42;
            diamond(r, 400, yy, 4.0, 5.2, S1_STEEL_1, 185);
            diamond(r, 400, yy, 2.0, 2.8, (k == 0) ? S1_ICE : CYAN, 150);
        }
    }
    // understated side inlays: one cold ellipse + ice tick each (replaces the old medallions)
    for (int sd = 0; sd < 2; ++sd) {
        double cxx = sd ? 636.0 : 164.0, cyy = 438.0;
        ellRingC(r, cxx, cyy, 46, 16, S1_STEEL_2, 62, 1.3, 36);
        ellRingC(r, cxx, cyy, 28, 10, CYAN, 46, 1.1, 28);
        diamond(r, cxx, cyy, 3.6, 2.2, S1_ICE, 100);
    }
    // emerald conduit underglow once the mirror is done (energy side tint)
    if (done) {
        glow(r, 596, 142, 62, S1_EMR, 24, 0.7);
        floorReflect(r, 470, 116, 24, 8, S1_EMR, 26, 14);
        floorReflect(r, 560, 170, 18, 7, S1_EMR, 18, 12);
    }
}

// 1A overhead: cool shaft onto the mirror, dust motes, crimson/green accents.
static inline void drawOverhead1A(const Scene& s, const ch3::Ch3Mirror* m) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    drawDoorLabels1A1B(s);
    int state = m ? m->state : ch3::MIRROR_IDLE;
    bool done = m && m->isDone();
    double eyes = m ? s1_cl01(m->eyes) : 0.0;
    bool red = (state == ch3::MIRROR_EYES || state == ch3::MIRROR_PUNCH);
    // soft light shaft falling onto the mirror from above
    Col sc = red ? Col{220, 80, 90} : Col{96, 176, 200};
    addShaft(r, 400, 330, 236, 400, 86, 140, sc, red ? 14 : 15, 1.35);
    if (done) addShaft(r, 420, 120, 80, 420, 86, 48, S1_EMR, 12, 1.4);
    // dust motes drifting in the shaft (sparse)
    for (int k = 0; k < 10; ++k) {
        double ph = std::fmod(anim * 0.004 + k * 0.1, 1.0);
        double x = 292 + phash01((unsigned)(k * 37 + 3)) * 216 + std::sin(anim * 0.014 + k * 1.7) * 14;
        double y = 150 + ph * 176 + std::cos(anim * 0.011 + k * 2.3) * 8;
        double a = std::sin(ph * ch3::PI);
        if (a < 0.05) continue;
        Col c = red ? Col{255, 170, 170} : ((k % 4 == 0) ? S1_ICE_HI : CYAN_HI);
        glow(r, x, y, 5, c, (int)(a * (red ? 56 : 38)));
        fillR(r, (int)x, (int)y, 2, 2, c, (int)(a * (red ? 160 : 118)));
    }
    if (red) {
        // crimson haze around the mirror during EYES / PUNCH (kept near the glass, not the whole hall)
        glowKey(r, 400, 240, 132, CRIMSON, (int)(26 + 12 * (0.5 + 0.5 * std::sin(anim * 0.14))), 0.78);
        glowKey(r, 400, 240, 74, CRIMSON_HI, (int)(16 + 8 * std::sin(anim * 0.16)), 0.78);
        // red light catching the frame crest + sconces
        glow(r, 400, 126, 44, CRIMSON, (int)(34 + 16 * eyes), 0.7);
    }
    // after DONE: faint emerald glints drifting from the conduit to the door
    if (done) {
        for (int k = 0; k < 6; ++k) {
            double ph = std::fmod(anim * 0.012 + k * 0.1667, 1.0);
            double x = 598 + std::sin(k * 1.9 + anim * 0.03) * 9;
            double y = 176 - ph * 58;
            glow(r, x, y, 7, S1_EMR, (int)((1 - ph) * 66));
            fillR(r, (int)x, (int)y, 2, 2, S1_EMR_HI, (int)((1 - ph) * 170));
        }
    }
}

// ============================================================================
//  1B — THE GLASS BRIDGE : black feathered chasms, bridge, wall mirrors,
//       crystal-20s, heart crystal-8, pipes/photons, doors
// ============================================================================

static inline double s1WallMirrorNear(const Scene& s, double mx) {
    const ch3::Ch3MirrorSystem* ms = s.v->mirrors;
    if (!ms) return 0.0;
    for (int i = 0; i < ms->count; ++i) {
        const ch3::Ch3Mirror& m = ms->mirrors[i];
        if (m.mode == ch3::MIRROR_MODE_WALL && m.room == ch3::R_1B && std::fabs(m.x - mx) < 2.0) return s1_cl01(m.near);
    }
    return 0.0;
}

// 1B floor theme: quiet cold inlays — sparse aisle chevrons, alcove rings, no medallions.
static inline void drawTheme1B(const Scene& s) {
    SDL_Renderer* r = s.r;
    // upper floor: subtle aisle from the north door to the bridge head
    vgrad(r, 384, 96, 32, 140, Col{16, 26, 42}, 160, Col{10, 18, 30}, 100);
    fillR(r, 384, 96, 1, 140, S1_STEEL_2, 120);
    fillR(r, 415, 96, 1, 140, S1_STEEL_2, 120);
    fillR(r, 386, 96, 1, 140, S1_STEEL_HI, 36);
    for (int k = 0; k < 3; ++k) {
        int yy = 122 + k * 36;
        chevron(r, 400, yy, 8.0, ch3::PI * 0.5, (k & 1) ? CYAN_LO : S1_STEEL_HI, 108, 1.8);
    }
    // mirror alcove floor plates under the two wall mirrors: two quiet cold rings
    for (int sd = 0; sd < 2; ++sd) {
        double cxx = sd ? 630.0 : 170.0;
        ellRingC(r, cxx, 222, 52, 16, S1_STEEL_2, 74, 1.4, 36);
        ellRingC(r, cxx, 222, 34, 10, CYAN, 50, 1.1, 28);
        diamond(r, cxx, 222, 4.6, 2.6, S1_ICE, 100);
        // thin tether line from the mirror base toward the upper aisle
        thickC(r, cxx + (sd ? -1 : 1) * 48, 218, cxx + (sd ? -1 : 1) * 148, 222, 1.2, S1_STEEL_2, 64);
    }
    // lower floor: guide chevrons from the south door toward the bridge head (sparse, cold)
    for (int k = 0; k < 3; ++k) {
        int yy = 514 - k * 24;
        chevron(r, 400, yy, 9.0, -ch3::PI * 0.5, (k & 1) ? CYAN_LO : S1_STEEL_HI, 108, 1.8);
    }
    // outer floor darkening so the bridge/crystals pop
    for (int i = 0; i < 18; ++i) {
        int a = (int)((1.0 - i / 18.0) * 44);
        fillR(r, 56, 84 + i, 688, 1, INK, a);
        fillR(r, 56, 540 - 1 - i, 688, 1, INK, a);
        fillR(r, 56 + i, 84, 1, 456, INK, a);
        fillR(r, 744 - 1 - i, 84, 1, 456, INK, a);
    }
    // calm cool ambient wash on the upper / lower platforms (keeps the dark hall from going dead)
    glow(r, 400, 152, 262, Col{48, 84, 128}, 70, 0.58);
    glow(r, 400, 486, 262, Col{48, 84, 128}, 70, 0.58);
}

static inline bool leftPitDummy(int x) { return x < 400; }
// 1B abyss — restored v1.3.1 look (deep violet/cyan void gradient + mist glows,
// abyss stars, floating glass shards, 3D inner abyss walls / raised rim blocks /
// bright cyan rim, broken-glass teeth). The ONLY change from the old drawPits
// look: tooth placement is optimised — evenly spaced along each pit's exact top
// (y=236) and bottom (y=394) rim lines, clipped to the pit spans, kept clear of
// the bridge opening / bollards (x348/452) and the corner frames (x56/744).
static inline void drawAbyss1B(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    for (size_t i = 0; i < s.rd().pits.size(); ++i) {
        const ch3::Ch3Rect& p = s.rd().pits[i];
        const int x = (int)p.x, y = (int)p.y, w = (int)p.w, h = (int)p.h;
        const int yTop = y, yBot = y + h;
        const int x0 = x, x1 = x + w;
        // ---- deep indigo/violet void (calm: low base + broad soft nebula light) ----
        vgrad(r, x, y, w, h, Col{11, 12, 35}, 255, Col{5, 5, 18}, 255);
        glow(r, x + w * 0.50, y + h * 0.58, h * 0.92, Col{62, 46, 126}, 88, 0.80);
        glow(r, x + w * 0.24, y + h * 0.72, h * 0.58, Col{28, 52, 112}, 76, 0.68);
        glow(r, x + w * 0.78, y + h * 0.40, h * 0.52, Col{32, 58, 112}, 62, 0.68);
        glow(r, x + w * 0.5, y + h * 0.88, h * 0.36, Col{26, 64, 104}, 48, 0.50);
        // ---- calm drifting mist: three broad slow wisps ----
        for (int k = 0; k < 3; ++k) {
            double t = anim * 0.009 + k * 2.1 + (double)i * 1.7;
            double yy = y + h * (0.32 + 0.18 * k) + std::sin(t) * 5.0;
            double xx = x + w * (0.34 + 0.17 * k) + std::sin(t * 0.7 + k) * 26.0;
            glow(r, xx, yy, 88, (k & 1) ? Col{88, 72, 170} : Col{48, 92, 156}, (int)(32 + 8 * std::sin(t * 1.3)), 0.30);
        }
        // ---- inner abyss walls (top/left faces visible from our camera) + bright cyan rim ----
        {
            int wallH = 14, wallL = 10;
            for (int k = 0; k < wallH; ++k) {
                int a = (int)(255 * (1.0 - k / (double)wallH));
                fillR(r, x, y + k, w, 1, Col{10, 18, 30}, a);
            }
            for (int k = 0; k < wallL; ++k) {
                int a = (int)(220 * (1.0 - k / (double)wallL));
                fillR(r, x + k, y, 1, h, Col{8, 15, 26}, a);
            }
            fillR(r, x, y, w, 1, CYAN, 90);
            fillR(r, x, y, 1, h, CYAN, 60);
        }
        // ---- sparse stars (20 per pit; mixed ice/violet pinpoints) ----
        for (int k = 0; k < 20; ++k) {
            double gx = x + 12 + phash01((unsigned)(k * 37 + i * 91 + 7)) * (w - 24);
            double gy = y + 10 + phash01((unsigned)(k * 53 + i * 47 + 3)) * (h - 20);
            double tw = 0.5 + 0.5 * std::sin(anim * 0.03 + k * 1.7);
            if (tw > 0.34) fillR(r, (int)gx, (int)gy, 2, 2, (k & 3) == 0 ? VIOLET_HI : S1_ICE, (int)(72 + 116 * tw));
            if (k % 7 == 3 && tw > 0.55) star(r, gx, gy, 3.4 + 1.8 * tw, S1_ICE_HI, (int)(96 + 90 * tw));
        }
        // ---- floating glass shards in the chasm (cold ice/cyan; sparse glints) ----
        for (int k = 0; k < 5; ++k) {
            double gx = x + 20 + phash01((unsigned)(k * 71 + i * 13 + 5)) * (w - 40);
            double gy = y + 26 + phash01((unsigned)(k * 29 + i * 83 + 9)) * (h - 52) + std::sin(anim * 0.02 + k * 1.9) * 5;
            double sz = 3.2 + 3.2 * phash01((unsigned)(k * 11 + 3));
            double gl = 0.5 + 0.5 * std::sin(anim * 0.025 + k * 2.3 + (double)i);
            diamond(r, gx, gy, sz, sz * 1.7, (k & 1) ? S1_ICE : CYAN, (int)(66 + 86 * gl));
            lineC(r, gx - sz * 0.7, gy - sz * 0.9, gx + sz * 0.7, gy + sz * 0.9, S1_ICE_HI, (int)(82 + 88 * gl));
            if (k == 0 && gl > 0.68) star(r, gx, gy, sz * 1.4, S1_ICE_HI, (int)(96 * gl));
        }
        // ---- 3D broken rim: beveled lip all around (cool ice/steel key light) ----
        for (int k = 0; k < 5; ++k) {
            fillR(r, x, y + k, w, 1, INK, (int)(150 * (1.0 - k / 5.0)));
            fillR(r, x + k, y, 1, h, INK, (int)(110 * (1.0 - k / 5.0)));
            fillR(r, x + w - 1 - k, y, 1, h, INK, (int)(95 * (1.0 - k / 5.0)));
            fillR(r, x, y + h - 1 - k, w, 1, INK, (int)(95 * (1.0 - k / 5.0)));
        }
        // raised rim blocks (cold steel/ice; bridge deck/skirts + bollards cover the junction)
        fillR(r, x - 1, y - 3, w + 2, 4, Col{24, 36, 54}, 255);
        fillR(r, x - 1, y - 3, w + 2, 1, S1_STEEL_HI, 190);
        fillR(r, x - 1, y - 2, w + 2, 1, S1_STEEL_1, 160);
        fillR(r, x - 1, y + 1, w + 2, 1, SHADOW_C, 235);
        fillR(r, x - 4, y - 3, 5, h + 4, Col{18, 28, 44}, 255);
        fillR(r, x - 4, y - 3, 1, h + 4, S1_STEEL_HI, 160);
        fillR(r, x - 1, y - 1, 2, h + 2, S1_STEEL_2, 180);
        fillR(r, x + w - 2, y - 1, 3, h + 3, Col{8, 14, 26}, 235);
        fillR(r, x + w - 1, y - 1, 1, h + 3, S1_STEEL_2, 190);
        fillR(r, x - 3, y + h - 2, w + 6, 3, Col{12, 20, 34}, 245);
        fillR(r, x - 3, y + h + 1, w + 6, 2, SHADOW_C, 220);
        // reflected rim glints from the chamber (sparse, cold)
        for (int k = 0; k < 6; ++k) fillR(r, x + 14 + k * 4, y + 6, 2, 2, CYAN_HI, 22);

        // ---- broken-glass teeth: optimised, even placement, exact rim alignment ----
        // Safe spans: stay 16px off the corner frame, and stop before the bridge
        // skew/bollard zone (bollards at x348/452; bridge skirts x344..358 / 442..456).
        int tlo, thi;
        if (leftPitDummy(x)) { tlo = x0 + 16; thi = 334; }      // left pit: 72..334
        else { tlo = 470; thi = x1 - 16; }                       // right pit: 470..728
        const int nTeeth = 11;
        const double span = (double)(thi - tlo);
        for (int k = 0; k < nTeeth; ++k) {
            // evenly spaced centres (shared by the top and bottom rims → tidy columns)
            double tx = (double)tlo + span * ((double)k + 0.5) / (double)nTeeth;
            // deterministic varied sizes: big/small rhythm with jitter
            double h1 = phash01((unsigned)(k * 31 + 5 + (int)i * 17));
            double h2 = phash01((unsigned)(k * 13 + 3 + (int)i * 7));
            double ts = 3.0 + 2.6 * h1 + (((k % 3) == 0) ? 1.8 : 0.0);
            double tipJ = (h2 - 0.5) * 0.7 * ts;
            // clamp so the tooth never leaves its pit span
            if (tx - ts < tlo) tx = tlo + ts;
            if (tx + ts > thi) tx = thi - ts;
            // ---------- top rim: tooth points DOWN into the void ----------
            {
                double tipY = (double)yTop + 4.6 + ts * 1.12;
                double tipX = tx + tipJ;
                // dark socket/shadow so the glass reads in front of the void
                tri(r, tx - ts - 1.0, yTop, tx + ts + 1.0, yTop, tipX, tipY + 2.0, Col{5, 8, 16}, 215);
                // main glass shard (two facets: cool lit left, shadowed right)
                tri(r, tx - ts, yTop, tx + ts, yTop, tipX, tipY, Col{186, 208, 224}, 232);
                tri(r, tx - ts, yTop, tx, yTop, tipX, tipY, Col{216, 238, 250}, 210);
                tri(r, tx, yTop, tx + ts, yTop, tipX, tipY, Col{116, 144, 170}, 218);
                // crisp broken-glass edges + rim glint
                lineC(r, tx - ts, yTop, tipX, tipY, WHITE, 205);
                lineC(r, tx + ts, yTop, tipX, tipY, Col{230, 244, 255}, 130);
                lineC(r, tx - ts, yTop, tx + ts, yTop, Col{244, 252, 255}, 225);
                if (k == 3 && i == 0) {
                    double tw = 0.5 + 0.5 * std::sin(anim * 0.06 + k * 1.7);
                    star(r, tx - ts * 0.35, yTop + 2.0, 2.8 + 1.6 * tw, WHITE, (int)(100 + 80 * tw));
                }
            }
            // ---------- bottom rim: tooth points UP into the void (ice/silver, dimmer than top) ----------
            {
                double bts = ts * 0.86;
                double tipY = (double)yBot - 4.2 - bts * 0.95;
                double tipX = tx - tipJ * 0.8;
                // dark socket/shadow
                tri(r, tx - bts - 1.0, yBot, tx + bts + 1.0, yBot, tipX, tipY - 1.6, Col{5, 8, 16}, 200);
                // cold-lit broken glass (ice/silver, cooler + dimmer than the top rim)
                tri(r, tx - bts, yBot, tx + bts, yBot, tipX, tipY, Col{116, 138, 160}, 232);
                tri(r, tx - bts, yBot, tx, yBot, tipX, tipY, Col{180, 204, 224}, 210);
                tri(r, tx, yBot, tx + bts, yBot, tipX, tipY, Col{68, 88, 110}, 205);
                lineC(r, tx - bts, yBot, tipX, tipY, S1_ICE_HI, 190);
                lineC(r, tx - bts, yBot, tx + bts, yBot, S1_ICE_HI, 185);
                if (k == 4 && i == 1) {
                    double tw = 0.5 + 0.5 * std::sin(anim * 0.05 + k * 2.1);
                    star(r, tx + bts * 0.3, yBot - 2.0, 2.4 + 1.4 * tw, S1_ICE_HI, (int)(90 + 60 * tw));
                }
            }
        }
    }
}

// 1B bridge: dark glass deck with cold steel/ice rails, steel skirts + thresholds
// (no rose-gold nosing, fewer rivets; clean, quiet read).
static inline void drawBridge1B(const Scene& s) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    // soft shadow cast by the bridge onto the chasm lips
    for (int i = 0; i < 12; ++i) {
        int a = (int)((1.0 - i / 12.0) * 130);
        fillR(r, 332 - i * 2, 228, 2, 172, S1_BLACK, a);
        fillR(r, 456 + i * 2, 228, 2, 172, S1_BLACK, a);
    }
    // side skirts (visible thickness of the bridge dropping into the abyss): cold steel
    vgrad(r, 344, 230, 14, 172, Col{34, 46, 62}, 255, Col{6, 9, 15}, 255);
    vgrad(r, 442, 230, 14, 172, Col{40, 52, 68}, 255, Col{8, 11, 18}, 255);
    fillR(r, 344, 230, 14, 2, S1_STEEL_HI, 185);
    fillR(r, 344, 230, 2, 172, S1_ICE, 118);
    fillR(r, 456, 230, 2, 172, S1_STEEL_HI, 96);
    for (int y = 254; y < 396; y += 34) {
        fillR(r, 344, y, 14, 1, Col{8, 12, 20}, 190);
        fillR(r, 442, y, 14, 1, Col{8, 12, 20}, 190);
        fillR(r, 344, y + 1, 14, 1, S1_STEEL_HI, 34);
        fillR(r, 442, y + 1, 14, 1, S1_STEEL_HI, 34);
    }
    // deck top: dark navy glass (ends at y=395; the end faces follow over the deck ends)
    vgrad(r, 358, 230, 84, 166, Col{28, 42, 60}, 255, Col{12, 20, 34}, 255);
    // cold glass sheen bands across the deck (two, no rose)
    quad(r, 364, 234, 396, 234, 384, 395, 362, 395, S1_ICE_HI, 15);
    quad(r, 408, 236, 428, 236, 420, 388, 404, 388, CYAN_HI, 10);
    // sparse seams (every 34px) + small cold inlay ticks on the centreline
    for (int y = 250; y < 392; y += 34) {
        fillR(r, 360, y, 80, 1, Col{8, 13, 22}, 220);
        fillR(r, 360, y + 1, 80, 1, S1_STEEL_HI, 28);
        diamond(r, 400, y + 8, 2.8, 1.8, S1_STEEL_2, 150);
    }
    // low side rails: cold steel body + ice top keyline + inner shadow; sparse posts
    for (int side = 0; side < 2; ++side) {
        int rx0 = side ? 434 : 358;
        // inner rail shadow onto deck
        fillR(r, side ? 428 : 366, 232, 6, 166, INK, 84);
        vgrad(r, rx0, 230, 8, 170, Col{64, 82, 102}, 255, Col{30, 42, 58}, 255);
        fillR(r, rx0, 230, 8, 1, S1_ICE_HI, 205);
        fillR(r, rx0 + (side ? 7 : 0), 230, 1, 170, side ? S1_STEEL_HI : S1_ICE, 135);
        fillR(r, rx0 + (side ? 0 : 7), 230, 1, 170, Col{6, 10, 16}, 220);
        for (int y = 246; y < 398; y += 58) {
            fillR(r, rx0, y, 8, 5, S1_STEEL_2, 245);
            fillR(r, rx0, y, 8, 1, S1_ICE_HI, 195);
            fillR(r, rx0, y + 4, 8, 1, Col{10, 14, 20}, 200);
            fillR(r, rx0 + 3, y + 2, 2, 2, S1_STEEL_HI, 190);
        }
    }
    // end faces (bridge thickness at the upper/lower thresholds), drawn over the deck ends:
    // bright steel lower face so the walkable deck reads clearly above the pit (+15 QA band)
    vgrad(r, 350, 226, 100, 8, Col{52, 68, 88}, 255, Col{12, 18, 28}, 255);
    vgrad(r, 350, 396, 100, 8, Col{66, 84, 106}, 255, Col{22, 30, 44}, 255);
    fillR(r, 350, 226, 100, 1, S1_ICE_HI, 190);       // y=226 (above the gap sample)
    fillR(r, 350, 227, 100, 1, S1_STEEL_HI, 150);
    fillR(r, 350, 403, 100, 1, S1_STEEL_2, 205);
    // threshold nosings at both ends: cold steel + ice edge (kept out of the gap samples)
    fillR(r, 356, 228, 88, 1, S1_STEEL_1, 245);
    fillR(r, 356, 228, 88, 1, S1_ICE_HI, 170);
    fillR(r, 356, 229, 88, 1, S1_STEEL_1, 245);
    fillR(r, 356, 399, 88, 1, S1_STEEL_1, 245);
    fillR(r, 356, 399, 88, 1, S1_ICE, 205);
    fillR(r, 356, 400, 88, 1, S1_STEEL_2, 220);
    fillR(r, 356, 401, 88, 1, Col{8, 12, 18}, 200);
    // soft moving sheen sweep
    double sp = std::fmod(anim * 0.004, 1.0);
    int sy = 236 + (int)(sp * 150);
    quad(r, 360, sy, 440, sy, 438, sy + 16, 362, sy + 16, S1_ICE_HI, 8);
}

// 1B wall mirror (tall standing mirror against the upper wall; shows Bryssa when near).
static inline void drawWallMirror1B(const Scene& s, double mx) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    const ch3::Ch3View& v = *s.v;
    double nx = s1WallMirrorNear(s, mx);
    double px = v.px, py = v.py;
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.07 + mx * 0.01);

    // ---- floor shadow + AO ----
    castShadow(r, mx - 44, 92, 88, 126, 13, 15, 100);
    groundAO(r, mx - 46, 212, 92, 16, 120);
    ellipseC(r, mx + 3, 226, 48, 9, SHADOW_C, 110);

    // ---- base plinth (3D, cold steel) ----
    bevelBlock(r, mx - 42, 210, 84, 18, 9, Col{44, 56, 74}, Col{24, 34, 50}, Col{34, 44, 60}, Col{10, 16, 26}, S1_STEEL_2, 190, 4);
    fillR(r, (int)mx - 38, 226, 76, 2, S1_STEEL_1, 235);
    fillR(r, (int)mx - 38, 227, 76, 1, Col{8, 12, 20}, 220);
    for (int k = 0; k < 3; ++k) {
        diamond(r, mx - 18 + k * 18, 219, 2.8, 2.4, (k == 1) ? S1_ICE : S1_STEEL_HI, 150);
    }

    // ---- frame (outer x mx-46..mx+46, y 88..218; glass mx-34..mx+34, y 100..204) ----
    int fx0 = (int)mx - 46, fx1 = (int)mx + 46, fy0 = 88, fy1 = 218;
    int gx0 = (int)mx - 34, gx1 = (int)mx + 34, gy0 = 100, gy1 = 204;
    // wall mounting brackets (cold steel)
    for (int sd = 0; sd < 2; ++sd) {
        double bx = sd ? mx + 34 : mx - 34;
        fillR(r, (int)bx - 6, 84, 12, 10, Col{30, 40, 54}, 250);
        fillR(r, (int)bx - 6, 84, 12, 1, S1_STEEL_HI, 180);
        diamond(r, bx, 88, 3.6, 4.2, S1_STEEL_2, 220);
    }
    // outer dark bevel body
    fillR(r, fx0, fy0, fx1 - fx0, fy1 - fy0, Col{13, 18, 28}, 255);
    fillR(r, fx0 - 2, fy0 - 2, fx1 - fx0 + 4, fy1 - fy0 + 4, Col{6, 9, 15}, 150);
    // cold pewter outer moldings (layered bevel: highlight / face / shadow)
    vgrad(r, fx0, fy0, fx1 - fx0, 8, Col{142, 162, 182}, 255, Col{74, 90, 108}, 255);
    fillR(r, fx0, fy0, fx1 - fx0, 1, S1_PEWTER_HI, 210);
    fillR(r, fx0, fy0 + 1, fx1 - fx0, 1, S1_PEWTER_2, 150);
    fillR(r, fx0, fy0 + 6, fx1 - fx0, 1, S1_STEEL_1, 220);
    fillR(r, fx0, fy0 + 7, fx1 - fx0, 1, Col{10, 15, 24}, 235);
    hgrad(r, fx0, fy0, 8, fy1 - fy0, Col{128, 148, 168}, 255, Col{72, 88, 106}, 255);
    fillR(r, fx0, fy0, 1, fy1 - fy0, S1_PEWTER_HI, 195);
    fillR(r, fx0 + 6, fy0, 1, fy1 - fy0, S1_STEEL_1, 220);
    fillR(r, fx0 + 7, fy0, 1, fy1 - fy0, Col{10, 15, 24}, 230);
    hgrad(r, fx1 - 8, fy0, 8, fy1 - fy0, Col{78, 94, 112}, 255, Col{42, 54, 70}, 255);
    fillR(r, fx1 - 1, fy0, 1, fy1 - fy0, S1_STEEL_HI, 130);
    vgrad(r, fx0, fy1 - 10, fx1 - fx0, 10, Col{76, 92, 110}, 255, Col{34, 44, 58}, 255);
    fillR(r, fx0, fy1 - 1, fx1 - fx0, 1, S1_STEEL_HI, 165);
    // inner fillet (deep glass bevel): cold pewter frame step
    int bx0 = gx0 - 6, bx1 = gx1 + 6, by0 = gy0 - 6, by1 = gy1 + 6;
    vgrad(r, bx0, by0, bx1 - bx0, 5, Col{180, 198, 216}, 255, Col{94, 112, 132}, 255);
    fillR(r, bx0, by0, bx1 - bx0, 1, S1_PEWTER_HI, 215);
    vgrad(r, bx0, by1 - 5, bx1 - bx0, 5, Col{90, 106, 124}, 255, Col{150, 168, 186}, 255);
    hgrad(r, bx0, by0, 5, by1 - by0, Col{168, 186, 204}, 255, Col{86, 102, 122}, 255);
    hgrad(r, bx1 - 5, by0, 5, by1 - by0, Col{94, 110, 128}, 255, Col{54, 68, 84}, 255);
    // recessed slot between fillet and glass (deep bevel read)
    fillR(r, gx0 - 2, gy0 - 2, gx1 - gx0 + 4, 2, Col{3, 5, 9}, 235);
    fillR(r, gx0 - 2, gy0 - 2, 2, gy1 - gy0 + 4, Col{3, 5, 9}, 225);
    fillR(r, gx0 - 2, gy1, gx1 - gx0 + 4, 2, Col{22, 30, 44}, 220);
    fillR(r, gx1, gy0 - 2, 2, gy1 - gy0 + 4, Col{22, 30, 44}, 200);
    // top crest (cold steel; cyan/ice gem — no amber: wall mirrors are not interactables)
    {
        int ccx = (int)mx;
        SDL_Point crest[8] = { {ccx - 30, fy0}, {ccx - 30, fy0 - 7}, {ccx - 16, fy0 - 7}, {ccx - 8, fy0 - 16},
                               {ccx + 8, fy0 - 16}, {ccx + 16, fy0 - 7}, {ccx + 30, fy0 - 7}, {ccx + 30, fy0} };
        SDL_Point crest2[8] = { {ccx + 30, fy0}, {ccx + 30, fy0 - 7}, {ccx + 16, fy0 - 7}, {ccx + 8, fy0 - 16},
                                {ccx - 8, fy0 - 16}, {ccx - 16, fy0 - 7}, {ccx - 30, fy0 - 7}, {ccx - 30, fy0} };
        polyC(r, crest, 8, Col{34, 44, 60}, 255);
        polyC(r, crest2, 8, Col{16, 22, 34}, 255);
        thickC(r, ccx - 30, fy0 - 7, ccx - 16, fy0 - 7, 2.0, S1_STEEL_2, 230);
        thickC(r, ccx - 16, fy0 - 7, ccx - 8, fy0 - 16, 2.0, S1_STEEL_HI, 200);
        thickC(r, ccx - 8, fy0 - 16, ccx + 8, fy0 - 16, 2.0, S1_PEWTER_HI, 210);
        thickC(r, ccx + 8, fy0 - 16, ccx + 16, fy0 - 7, 2.0, S1_STEEL_HI, 195);
        thickC(r, ccx + 16, fy0 - 7, ccx + 30, fy0 - 7, 2.0, S1_STEEL_2, 220);
        glow(r, ccx, fy0 - 10, 18, CYAN, (int)(40 + 34 * nx + 16 * pulse));
        diamond(r, ccx, fy0 - 9, 5.6, 7.2, Col{22, 32, 46}, 255);
        diamond(r, ccx, fy0 - 9, 4.2, 5.6, mixCol(CYAN, CYAN_HI, 0.4 + 0.4 * nx), 240);
        diamond(r, ccx, fy0 - 10, 2.0, 3.0, S1_ICE_HI, 235);
    }
    // small cold corner bosses on the frame (no gold, no amber)
    for (int c = 0; c < 4; ++c) {
        double cxx = (c & 1) ? fx1 - 18 : fx0 + 18;
        double cyy = (c & 2) ? fy1 - 18 : fy0 + 18;
        disc(r, cxx, cyy, 7.6, Col{24, 32, 46}, 255);
        ellRingC(r, cxx, cyy, 7.6, 7.6, S1_STEEL_2, 230, 1.8, 18);
        ellRingC(r, cxx, cyy, 5.2, 5.2, S1_STEEL_HI, 150, 1.2, 16);
        diamond(r, cxx, cyy, 3.8, 3.8, S1_STEEL_1, 250);
        diamond(r, cxx, cyy, 2.2, 2.2, S1_PEWTER_2, 230);
        diamond(r, cxx, cyy, 1.0, 1.0, S1_ICE_HI, 220);
    }

    // ---- glass ----
    vgrad(r, gx0, gy0, gx1 - gx0, gy1 - gy0, Col{15, 28, 44}, 255, Col{4, 9, 18}, 255);
    // reflected room hints inside the glass: cold arch + faint cool streaks
    for (int k = 0; k < 3; ++k) {
        int xx = gx0 + 10 + k * 18;
        vgrad(r, xx, gy0 + 6, 7, 66, Col{84, 120, 146}, 24, Col{20, 34, 50}, 0);
    }
    ellArc(r, mx, gy1 - 8, 24, 34, ch3::PI * 1.08, ch3::PI * 1.92, S1_STEEL_2, 36, 1.8, 16);
    ellArc(r, mx, gy1 - 8, 16, 24, ch3::PI * 1.12, ch3::PI * 1.88, CYAN, 28, 1.4, 16);
    // near: reflection + ripples + cool glow (focal beat when the player stands by)
    if (nx > 0.01) {
        double rx = mx - (px - mx) * 0.10;
        if (rx < mx - 18) rx = mx - 18;
        if (rx > mx + 18) rx = mx + 18;
        double ry = 158 + (py - 180) * 0.07;
        if (ry < 148) ry = 148;
        if (ry > 172) ry = 172;
        glowKey(r, rx, ry - 2, 40, Col{96, 170, 190}, (int)(70 * nx), 0.95);
        glowKey(r, rx, ry - 8, 22, Col{150, 176, 204}, (int)(28 * nx), 0.95);
        ch3paint::drawBryssaImpl(r, rx, ry, 0, 0.0, 0, 0.92, (int)(238 * nx), false);
        fillR(r, gx0, gy0, gx1 - gx0, gy1 - gy0, Col{70, 150, 170}, (int)(20 * nx));
        for (int k = 0; k < 2; ++k) {
            double ph = std::fmod(anim * 0.025 + k * 0.45, 1.0);
            ellRingC(r, rx, ry + 4, 14 + ph * 18, 12 + ph * 15, CYAN_HI, (int)((1 - ph) * 88 * nx), 1.2, 20);
        }
        double tw = 0.5 + 0.5 * std::sin(anim * 0.09);
        star(r, mx + 18, gy0 + 18, 3.0 + 2.0 * tw, S1_ICE_HI, (int)((88 + 76 * tw) * nx));
    }
    // glass sheen + inner bevel
    quad(r, gx0 + 8, gy0, gx0 + 24, gy0, gx0 + 6, gy1, gx0 - 8, gy1, S1_ICE_HI, 14);
    quad(r, gx0 + 38, gy0, gx0 + 48, gy0, gx0 + 34, gy1, gx0 + 26, gy1, CYAN_HI, 9);
    for (int i = 0; i < 5; ++i) {
        fillR(r, gx0, gy0 + i, gx1 - gx0, 1, INK, (int)((1.0 - i / 5.0) * 120));
        fillR(r, gx0 + i, gy0, 1, gy1 - gy0, INK, (int)((1.0 - i / 5.0) * 100));
        fillR(r, gx0, gy1 - 1 - i, gx1 - gx0, 1, Col{160, 206, 224}, (int)((1.0 - i / 5.0) * 44));
        fillR(r, gx1 - 1 - i, gy0, 1, gy1 - gy0, Col{170, 190, 210}, (int)((1.0 - i / 5.0) * 38));
    }
    fillR(r, gx0, gy0, gx1 - gx0, 1, S1_ICE_HI, 140);
    fillR(r, gx0, gy0, 1, gy1 - gy0, S1_ICE, 105);
    // subtle moving sweep on the glass
    {
        double sp = std::fmod(anim * 0.006 + mx * 0.001, 1.0);
        double sy = gy0 + sp * (gy1 - gy0);
        quad(r, gx0 + 2, sy, gx1 - 2, sy - 8, gx1 - 2, sy - 2, gx0 + 2, sy + 6, S1_ICE_HI, 10);
    }
}

// 1B overhead: mint light shafts from the live door / awake heart, sparse drifting motes.
static inline void drawOverhead1B(const Scene& s, const ch3::Ch3CrystalPuzzle& cp) {
    SDL_Renderer* r = s.r;
    const int anim = s.anim;
    drawDoorLabels1A1B(s);
    bool northLit = cp.heart.doorLit != 0;
    bool full = cp.heart.full != 0;
    if (northLit) {
        addShaft(r, 400, 250, 96, 400, 88, 54, S1_EMR, 16, 1.5);
        addShaft(r, 400, 392, 60, 400, 90, 34, S1_EMR_HI, 6, 1.6);
    } else if (cp.heart.doorEnergy > 0.05) {
        addShaft(r, 400, 200, 70, 400, 90, 40, S1_EMR, (int)(8 + 8 * cp.heart.doorEnergy), 1.5);
    }
    // sparse motes drifting up from the crystals / along the bridge (cold while dormant)
    for (int k = 0; k < 8; ++k) {
        double ph = std::fmod(anim * 0.006 + k * 0.125, 1.0);
        double x = 136 + phash01((unsigned)(k * 37 + 3)) * 530 + std::sin(anim * 0.014 + k * 1.9) * 12;
        double y = 300 + std::cos(anim * 0.011 + k * 2.1) * 70 - ph * 120;
        double a = std::sin(ph * ch3::PI);
        if (a < 0.05) continue;
        Col c = (full || northLit) ? S1_EMR_HI : ((k % 3 == 0) ? S1_ICE_HI : CYAN_HI);
        glow(r, x, y, 5, c, (int)(a * 38));
        fillR(r, (int)x, (int)y, 2, 2, c, (int)(a * 124));
    }
    if (full) {
        // soft emerald ambient bloom on the bridge around the heart
        glow(r, 400, 320, 180, S1_EMR, (int)(20 + 8 * (0.5 + 0.5 * std::sin(anim * 0.08))), 0.52);
    }
}

// ---- photons along the two crystal-20 → crystal-8 pipes ----
static inline void drawCrystalPhotons(const Scene& s, const ch3::Ch3CrystalPuzzle& cp) {
    SDL_Renderer* r = s.r;
    const S1Cable& PA = s1Cable1BA();
    const S1Cable& PB = s1Cable1BB();
    for (int i = 0; i < ch3::CRYSTAL_MAX_PHOTONS; ++i) {
        const ch3::Ch3CrystalPhoton& ph = cp.photons[i];
        if (!ph.active || ph.age < 0) continue;
        double p = s1_cl01(ph.progress01());
        const S1Cable& cable = (ph.pipe == 0) ? PA : PB;
        double f = (ph.dir >= 0) ? p : (1.0 - p);
        double x, y, ux, uy;
        s1CableAt(cable, f, x, y, ux, uy);
        Col c = (ph.dir >= 0) ? S1_EMR_HI : mixCol(S1_EMR_HI, CYAN_HI, 0.55);
        // trail along the curve
        for (int k = 1; k <= 2; ++k) {
            double ft = f - ph.dir * 0.038 * k;
            ft = s1_cl01(ft);
            double tx, ty, tux, tuy;
            s1CableAt(cable, ft, tx, ty, tux, tuy);
            int ta = (int)((1.0 - k / 3.0) * 140);
            glow(r, tx, ty, 5 - k, c, ta * 2 / 3, 0.85);
            fillR(r, (int)tx - 1, (int)ty - 1, 2 + (k == 1 ? 1 : 0), 2, c, ta);
        }
        // head
        double tw = 0.5 + 0.5 * std::sin(cp.heart.spinClock * 0.4 + i);
        glow(r, x, y, 10 + 2.5 * tw, c, 150, 0.85);
        glow(r, x, y, 5, WHITE, 175, 0.85);
        star(r, x, y, 4.4 + 1.6 * tw, WHITE, 235);
        disc(r, x, y, 2.0, c, 255);
        disc(r, x, y, 0.9, WHITE, 255);
    }
}

// ============================================================================
//  WORLD ASSEMBLY 1A / 1B
// ============================================================================
static inline void drawWorld1A(Scene& s) {
    SDL_Renderer* r = s.r;
    const ch3::Ch3View& v = *s.v;
    const ch3::Ch3Mirror* m = (v.mirrors) ? v.mirrors->eventMirror() : nullptr;
    bool intro = (v.phase == ch3::PH_INTRO);
    int state = m ? m->state : ch3::MIRROR_IDLE;
    bool done = m && m->isDone();
    double energy = m ? (done ? 1.0 : (state == ch3::MIRROR_ENERGY ? s1_cl01(m->energy) : 0.0)) : 0.0;

    drawFloorBase(s);
    drawTheme1A(s, m);
    drawOuterFrame(s);

    // ---- north door + conduit from the mirror's back to the door ----
    const ch3::Ch3DoorDef* nd = nullptr;
    for (size_t i = 0; i < s.rd().doors.size(); ++i) {
        if (s.rd().doors[i].side == ch3::SIDE_N) { nd = &s.rd().doors[i]; break; }
    }
    bool doorLit = false;
    if (nd) {
        doorLit = done || s.lockOn(nd->pairId);
        drawDoor1A1B(s, *nd, "THE MIRROR HOLDS THE WAY", doorLit, energy);
    }
    {
        drawCable(s, s1Cable1ADoor(), energy, s.anim + 10, 100);
        // terminal coupling plate just under the door lip (cold steel housing, mint indicator)
        double pulse = 0.5 + 0.5 * std::sin(s.anim * 0.1);
        fillR(r, 414, 90, 20, 12, Col{12, 20, 32}, 250);
        fillR(r, 414, 90, 20, 1, S1_STEEL_HI, 210);
        fillR(r, 414, 101, 20, 1, S1_STEEL_1, 235);
        fillR(r, 414, 90, 1, 12, S1_STEEL_HI, 160);
        fillR(r, 433, 90, 1, 12, S1_STEEL_1, 205);
        diamond(r, 424, 96, 4.4, 4.4, mixCol(S1_STEEL_1, S1_EMR_HI, energy), 245);
        glow(r, 424, 96, 11, S1_EMR, (int)(14 + 104 * energy + 24 * pulse * energy));
        if (energy > 0.02) star(r, 424, 96, 3.6 + 1.8 * pulse, S1_EMR_HI, (int)(110 + 90 * energy));
    }

    // ---- giant mirror, y-sorted with the player at the plinth front (~y344) ----
    if (intro) {
        drawMirror1A(s, m);
        drawPickups(s);
        drawBullets(s);
    } else {
        bool playerInFront = (v.py >= 344.0);
        if (playerInFront) {
            drawMirror1A(s, m);
            drawPlayer(s);
        } else {
            drawPlayer(s);
            drawMirror1A(s, m);
        }
        drawBullets(s);
        drawPickups(s);
    }
    drawOverhead1A(s, m);
}

static inline void drawWorld1B(Scene& s) {
    SDL_Renderer* r = s.r;
    const ch3::Ch3View& v = *s.v;
    const ch3::Ch3CrystalPuzzle* cp = v.crystals;
    ch3::Ch3CrystalPuzzle fallback;
    if (!cp) cp = &fallback;
    bool intro = (v.phase == ch3::PH_INTRO);

    drawFloorBase(s);
    drawTheme1B(s);
    drawAbyss1B(s);
    drawBridge1B(s);
    drawOuterFrame(s);

    // ---- wall mirrors (functional; show Bryssa's reflection when near) ----
    drawWallMirror1B(s, ch3::MIRROR_1B_LEFT_X);
    drawWallMirror1B(s, ch3::MIRROR_1B_RIGHT_X);

    // ---- doors: S = back toward 1A (lit once the mirror is done), N = span door ----
    const ch3::Ch3DoorDef* sdoor = nullptr;
    const ch3::Ch3DoorDef* ndoor = nullptr;
    for (size_t i = 0; i < s.rd().doors.size(); ++i) {
        const ch3::Ch3DoorDef& d = s.rd().doors[i];
        if (d.side == ch3::SIDE_S) sdoor = &d;
        else if (d.side == ch3::SIDE_N) ndoor = &d;
    }
    bool backLit = false;
    if (sdoor) {
        backLit = s.lockOn(sdoor->pairId);
        drawDoor1A1B(s, *sdoor, "THE WAY BACK IS DARK", backLit, 0.0);
    }
    bool northLit = cp->heart.doorLit != 0;
    if (ndoor) drawDoor1A1B(s, *ndoor, "FEED BOTH CRYSTALS TO WAKE THE SPAN", northLit, s1_cl01(cp->heart.doorEnergy));

    // ---- energy pipes: crystal-20 A/B → heart base; heart base → N door ----
    {
        double chA = s1_cl01((double)cp->nodes[0].charge / (double)ch3::CRYSTAL20_MAX_HITS);
        double chB = s1_cl01((double)cp->nodes[1].charge / (double)ch3::CRYSTAL20_MAX_HITS);
        double dE = s1_cl01(cp->heart.doorEnergy);
        drawCable(s, s1Cable1BA(), chA, s.anim + 3, 100);
        drawCable(s, s1Cable1BB(), chB, s.anim + 40, 100);
        drawCable(s, s1Cable1BDoor(), dE, s.anim + 70, 110);
        drawCablePackets(s, s1Cable1BDoor(), dE, s.anim, S1_EMR, 3);
        // terminal coupling under the north door
        double pulse = 0.5 + 0.5 * std::sin(s.anim * 0.1);
        fillR(r, 390, 92, 20, 12, Col{12, 20, 32}, 250);
        fillR(r, 390, 92, 20, 1, S1_STEEL_HI, 210);
        fillR(r, 390, 103, 20, 1, S1_STEEL_1, 235);
        fillR(r, 390, 92, 1, 12, S1_STEEL_HI, 160);
        fillR(r, 409, 92, 1, 12, S1_STEEL_1, 205);
        diamond(r, 400, 98, 4.4, 4.4, mixCol(S1_STEEL_1, S1_EMR_HI, dE), 245);
        glow(r, 400, 98, 11, S1_EMR, (int)(14 + 104 * dE + 24 * pulse * dE));
        if (dE > 0.02) star(r, 400, 98, 3.6 + 1.8 * pulse, S1_EMR_HI, (int)(110 + 90 * dE));
    }

    // ---- crystals: two Crystal-20s + central Crystal-8 heart ----
    for (int i = 0; i < ch3::CRYSTAL20_COUNT; ++i) drawCrystal20(s, i, cp->nodes[i]);
    drawCrystalHeart(s, *cp);
    drawCrystalPhotons(s, *cp);

    // ---- player above floor + crystals; bullets/pickups above player ----
    if (!intro) drawPlayer(s);
    drawBullets(s);
    drawPickups(s);
    drawOverhead1B(s, *cp);
}

// ============================================================================
//  CUES 1A / 1B (replace the generic nearest-interactable cues)
// ============================================================================
static inline void drawCues1A1B(const Scene& s) {
    SDL_Renderer* r = s.r;
    const Font& f = *s.font;
    const ch3::Ch3View& v = *s.v;
    const int anim = s.anim;
    if (v.phase != ch3::PH_EXPLORE) return;
    if (v.dialogueBlocked || v.interactFlash > 6 || v.roomNameTimer > 40) return;
    double px = v.px, py = v.py;
    double bob = std::sin(anim * 0.09) * 2.2;

    if (s.roomId == ch3::R_1A) {
        const ch3::Ch3Mirror* m = v.mirrors ? v.mirrors->eventMirror() : nullptr;
        if (!m) return;
        if (m->isDone() || m->isCinematic()) return;
        // 世界 cue 与触发 / 底部提示共用同一判定（Ch3Mirror::inInteractRange，r96 单一事实源）
        if (!m->inInteractRange(px, py)) return;
        Col acc = mixCol(AMBER_HI, CYAN_HI, 0.32);
        double tx = 400.0, ty = 388.0;
        floorRing(r, tx, ty, 38.0, 13.0, acc, 230, 0.5, anim);
        glow(r, tx, ty, 52, acc, 42, 0.35);
        const char* lbl = "LOOK INTO THE MIRROR";
        int kcW = textW("SHIFT", 2) + 22;
        int lblW = textW(lbl, 1) + 14;
        int gap = 8;
        int totalW = kcW + gap + lblW;
        double cyy = 352.0 + bob;
        bool below = false;
        if (std::fabs(px - tx) < 44 && std::fabs(cyy - py) < 28) { cyy = 444.0 + bob; below = true; }
        if (cyy < 172) { cyy = 444.0 + bob; below = true; }
        if (cyy > 486) cyy = 486;
        double x0 = tx - totalW * 0.5;
        if (x0 < 66) x0 = 66;
        if (x0 + totalW > 734) x0 = 734 - totalW;
        keycap3D(r, f, x0 + kcW * 0.5, cyy, "SHIFT", acc, 255, 0.0);
        labelPill(r, f, lbl, (int)(x0 + kcW + gap + lblW * 0.5), (int)(cyy - 10), acc, 250, 1);
        if (below) {
            for (int k = 0; k < 2; ++k) chevron(r, tx, 408 + k * 7 + bob, 7.0, ch3::PI * 0.5, acc, 170 - k * 60, 1.8);
        } else {
            for (int k = 0; k < 2; ++k) chevron(r, tx, 368 - k * 7 + bob, 7.0, -ch3::PI * 0.5, acc, 170 - k * 60, 1.8);
        }
        return;
    }

    // ---- 1B ----
    const ch3::Ch3CrystalPuzzle* cp = v.crystals;
    if (!cp) return;

    // crystal-20 cue: nearest within 118px (same priority as the bottom prompt)
    int c20 = -1;
    double best = 118.0 * 118.0;
    for (int i = 0; i < ch3::CRYSTAL20_COUNT; ++i) {
        double dx = px - ch3::CRYSTAL20_X[i], dy = py - ch3::CRYSTAL20_Y;
        double d2 = dx * dx + dy * dy;
        if (d2 <= best) { best = d2; c20 = i; }
    }
    if (c20 >= 0) {
        const ch3::Ch3CrystalNode& n = cp->nodes[c20];
        double cx = ch3::CRYSTAL20_X[c20], cy = ch3::CRYSTAL20_Y;
        char lbl[48];
        Col acc = mixCol(S1_EMR, AMBER_HI, 0.38);
        // FULL / DRAIN: the bottom prompt, the logic floats (which drift upward
        // through the badge band: spawn y≈418, rise 0.7/f) and the crystal's own
        // glow/dim state already carry the message — hide the world cue so the
        // rising floats never cross the SPACE keycap + pill.
        if (n.isFull() || n.state == ch3::CRYSTAL_NODE_DRAIN) return;
        snprintf(lbl, sizeof lbl, "CRYSTAL 20 - %d / 20", ch3::clampi(n.hits, 0, 20));
        floorRing(r, cx, cy + 10, 30.0, 12.5, acc, 230, 0.5, anim);
        glow(r, cx, cy + 10, 44, acc, 42, 0.4);
        int kcW = textW("SPACE", 2) + 22;
        int lblW = textW(lbl, 1) + 14;
        int gap = 8;
        int totalW = kcW + gap + lblW;
        // Keep the crystal-20 badge ABOVE the logic float band (floats spawn at
        // (cx, cy-42) = y≈418..439 and span ±~170px): badge band y≈384..408.
        // Same height for both crystals, so the right badge clears pipe B / photons.
        double cyy = cy - 64.0 + bob;
        bool below = false;
        if (std::fabs(px - cx) < 46 && std::fabs(cyy - py) < 28) { cyy = cy + 50.0 + bob; below = true; }
        if (cyy < 172) { cyy = cy + 50.0 + bob; below = true; }
        if (cyy > 486) cyy = 486;
        double x0 = cx - totalW * 0.5;
        // if the player is right under the badge, keep the badge above but nudge it sideways
        if (std::fabs(px - cx) < 44 && std::fabs(py - cyy) < 30) {
            x0 = (cx < 400) ? (cx + 36.0) : (cx - 36.0 - totalW);
        }
        if (x0 < 66) x0 = 66;
        if (x0 + totalW > 734) x0 = 734 - totalW;
        keycap3D(r, f, x0 + kcW * 0.5, cyy, "SPACE", acc, 255, 0.0);
        labelPill(r, f, lbl, (int)(x0 + kcW + gap + lblW * 0.5), (int)(cyy - 10), acc, 250, 1);
        if (below) for (int k = 0; k < 2; ++k) chevron(r, cx, cy + 24 + k * 7 + bob, 7.0, ch3::PI * 0.5, acc, 170 - k * 60, 1.8);
        else for (int k = 0; k < 2; ++k) chevron(r, cx, cy - 44 - k * 7 + bob, 7.0, -ch3::PI * 0.5, acc, 170 - k * 60, 1.8);
        return;
    }

    // crystal-8 heart cue: within 168px
    {
        double dx = px - ch3::CRYSTAL8_X, dy = py - ch3::CRYSTAL8_Y;
        if (dx * dx + dy * dy > 168.0 * 168.0) return;
        const ch3::Ch3CrystalHeart& h = cp->heart;
        char lbl[48];
        Col acc = mixCol(S1_EMR_LO, SILVER, 0.42);
        if (h.full) {
            if (h.splitTarget || h.split > 0.05) { snprintf(lbl, sizeof lbl, "THE HEART MAKES WAY"); acc = S1_EMR_HI; }
            else if (h.doorLit) { snprintf(lbl, sizeof lbl, "THE HEART IS AWAKE"); acc = S1_EMR_HI; }
            else { snprintf(lbl, sizeof lbl, "THE HEART FEEDS THE SPAN"); acc = S1_EMR_HI; }
        } else {
            int arrived = (int)std::lround(cp->heartFill01() * 40.0);
            snprintf(lbl, sizeof lbl, "THE HEART - %d / 40", ch3::clampi(arrived, 0, 40));
        }
        floorRing(r, 400.0, 338.0, 38.0, 14.0, acc, 210, 0.5, anim);
        glow(r, 400.0, 338.0, 52, acc, 38, 0.38);
        int lblW = textW(lbl, 1) + 14;
        double cyy = 268.0 + bob;
        if (std::fabs(px - 400.0) < 48 && std::fabs(cyy - py) < 30) cyy = 236.0 + bob;
        if (cyy < 172) cyy = 236.0 + bob;
        if (cyy > 486) cyy = 486;
        double x0 = 400.0 - lblW * 0.5;
        if (x0 < 66) x0 = 66;
        if (x0 + lblW > 734) x0 = 734 - lblW;
        labelPill(r, f, lbl, (int)(x0 + lblW * 0.5), (int)(cyy - 10), acc, 250, 1);
        for (int k = 0; k < 2; ++k) chevron(r, 400.0, 284 - k * 7 + bob, 7.0, -ch3::PI * 0.5, acc, 170 - k * 60, 1.8);
    }
}

// ============================================================================
//  OVERLAYS 1A / 1B — subtle cinematic letterbox during the 1A mirror sequence
// ============================================================================
static inline void drawOverlays1A1B(const Scene& s) {
    SDL_Renderer* r = s.r;
    const ch3::Ch3View& v = *s.v;
    if (s.roomId == ch3::R_1A) {
        const ch3::Ch3Mirror* m = v.mirrors ? v.mirrors->eventMirror() : nullptr;
        if (m && m->isCinematic()) {
            // soft letterbox bars (top bar sits just under the HUD strip; bottom over the lip)
            for (int i = 0; i < 16; ++i) {
                int a = (int)((1.0 - (double)i / 16.0) * 138);
                fillR(r, 0, 52 + i, 800, 1, INK, a);
                fillR(r, 0, 528 - 1 - i + 14, 800, 1, INK, a);
            }
            fillR(r, 0, 52, 800, 2, Col{64, 80, 98}, 72);
            fillR(r, 0, 542, 800, 2, Col{64, 80, 98}, 72);
        }
    }
}

// ============================================================================
//  INTRO 1A — new hall: no wreck / no shards; the hall is lit from the mirror,
//  Bryssa wakes at the bottom, title card + HUD on the old timeline.
// ============================================================================
static inline void drawIntro1A(const Scene& s0) {
    Scene s = s0;
    SDL_Renderer* r = s.r;
    const Font& font = *s.font;
    const ch3::Ch3View& v = *s.v;
    int t = v.introTimer;
    const int anim = s.anim;

    drawBackdrop(s);
    drawWorld1A(s);

    // ---- dim the hall, then light it from the giant mirror (cold teal/ice moonlight) ----
    fillR(r, 0, 84, 800, 456, Col{3, 6, 12}, 104);
    {
        double breathe = 0.5 + 0.5 * std::sin(anim * 0.032);
        glowKey(r, 400, 238, 270, Col{46, 128, 148}, (int)(28 + 10 * breathe), 0.82);
        glow(r, 400, 250, 160, S1_ICE, (int)(14 + 6 * breathe), 0.82);
        glowKey(r, 400, 238, 96, Col{150, 228, 240}, (int)(20 + 9 * breathe), 0.82);
        addShaft(r, 400, 336, 246, 400, 88, 146, Col{92, 180, 204}, 16, 1.32);
        addShaft(r, 400, 336, 122, 400, 88, 72, S1_ICE, 6, 1.35);
        floorReflect(r, 400, 366, 120, 25, CYAN, 44, 32);
        floorReflect(r, 400, 358, 76, 17, S1_ICE, 26, 24);
        // the door + conduit catch the first light
        floorReflect(r, 424, 104, 24, 8, S1_EMR_LO, 20, 12);
        // sparse dust motes drifting in the mirror light
        for (int k = 0; k < 12; ++k) {
            double ph = std::fmod(anim * 0.0045 + k * 0.0833, 1.0);
            double x = 286 + phash01((unsigned)(k * 37 + 3)) * 228 + std::sin(anim * 0.014 + k * 1.7) * 16;
            double y = 148 + ph * 230 + std::cos(anim * 0.011 + k * 2.3) * 10;
            double a = std::sin(ph * ch3::PI);
            if (a < 0.05) continue;
            Col c = (k % 4 == 0) ? S1_ICE_HI : CYAN_HI;
            glow(r, x, y, 6, c, (int)(a * 42));
            fillR(r, (int)x, (int)y, 2, 2, c, (int)(a * 130));
        }
        // slow light pulse washing across the frame
        {
            double ph = std::fmod(anim * 0.004, 1.0);
            ellRingC(r, 400, 238, 70 + ph * 150, 56 + ph * 120, CYAN_HI, (int)((1 - ph) * 22), 1.4, 40);
        }
    }

    // ---- Bryssa waking at the bottom (old timing: wake 38..130) ----
    {
        double wake = ch3::clamp01((t - 38) / 92.0);
        double sink = (1.0 - ch3::easeOutCubic(wake)) * 9.0;
        int al = (int)(255 * ch3::clamp01((t - 8) / 36.0));
        if (al > 0) {
            int blink = (t < 128 && ((t / 7) % 4 == 0)) ? 6 : 0;
            double bobK = std::sin(anim * 0.045) * 0.7;
            // rim light from the mirror on the floor around her
            glow(r, v.px, v.py + 10, 34, CYAN, (int)(30 + 20 * wake), 0.5);
            ellipseC(r, v.px, v.py + 15.5, 12.5, 4.6, INK, 130);
            ellipseC(r, v.px, v.py + 15, 8, 2.4, CYAN, 34);
            ch3paint::drawBryssaImpl(r, v.px, v.py + sink + bobK, v.facing, 0.0, blink, 1.0, al, false);
            // waking motes
            for (int k = 0; k < 5; ++k) {
                double ph = std::fmod(anim * 0.014 + k * 0.2, 1.0);
                double x = v.px + std::sin(k * 1.9 + anim * 0.03) * 18;
                double y = v.py + 12 - ph * 42;
                double a = (1 - ph) * (0.5 + 0.5 * wake);
                glow(r, x, y, 6, CYAN, (int)(a * 84));
                fillR(r, (int)x, (int)y, 2, 2, CYAN_HI, (int)(a * 200));
            }
            if (wake < 0.72) glow(r, v.px, v.py + 4, 30, CYAN, (int)(70 * (1 - wake)));
            if (wake > 0.85) {
                double tw = 0.5 + 0.5 * std::sin(anim * 0.1);
                starKey(r, v.px - 2, v.py - 12, 4.5 + 2.0 * tw, CYAN_HI, (int)(110 + 80 * tw));
            }
        }
    }

    // ---- cinematic vignette ----
    for (int i = 0; i < 60; ++i) {
        int a = (int)((1.0 - i / 60.0) * 155);
        fillR(r, 0, 56 + i, 800, 1, INK, a);
        fillR(r, 0, 600 - 1 - i, 800, 1, INK, a);
        fillR(r, i, 56, 1, 544, INK, a);
        fillR(r, 799 - i, 56, 1, 544, INK, a);
    }
    // cold corner accents
    glow(r, 30, 80, 160, CYAN, 20);
    glow(r, 770, 80, 160, VIOLET_HI, 14);

    // ---- title card + HUD ----
    drawTitleCard(r, font, t, anim);
    if (t >= 222) ch3paint::drawHUD(r, font, v, false);

    // ---- opening fade from black + crash white flash (kept from the old intro) ----
    if (t < 38) {
        int a = ch3::clampi((int)(255.0 * (1.0 - (double)t / 38.0)), 0, 255);
        fillR(r, 0, 0, 800, 600, INK, a);
    }
    if (t >= 8 && t < 46) {
        double k = std::sin((double)(t - 8) / 38.0 * ch3::PI);
        fillR(r, 0, 0, 800, 600, Col{226, 240, 252}, (int)(140 * k));
    }
}
