#pragma once

// ============================================================
// Aggregatrix 美术方案 2 · 「消化母体 / DIGESTIVE MATRIX」
//
// 关键词：器官、聚合与回收、赤红体温、细胞膜六边形。
// 主盾不再是玻璃，而是一大块"细胞膜"：每个六边形是一个会呼吸的细胞，
// 细胞之间是发光的血管；外缘长出会摆动的绒毛。
// 主体是一颗小心脏，带竖瞳眼睛与动脉；二阶段游离盾像细胞分裂成四枚。
// 扫描线是神经探针（微波纹的红线），激光是熔融的血浆束。
//
// 本文件只服务素材工坊，主游戏零改动。
// ============================================================

#include "agg_common.h"
#include "preview_harness.h"

namespace agg_viscera {

using namespace AggArt;

// ---------------- 配色 ----------------
static const Col V_DARK      ( 26,   6,  10);
static const Col V_MEMBRANE  ( 96,  20,  26);
static const Col V_FLESH     (150,  38,  40);
static const Col V_RIM       (226,  74,  62);
static const Col V_HOT       (255, 138,  82);
static const Col V_HOT2      (255, 206, 150);
static const Col V_WHITE     (255, 244, 226);
static const Col V_SCAN      (255,  86,  78);

// ---------------- 构图锚点（与方案 1 相同，方便对比） ----------------
static const V2 MAIN_C  (434.0, 300.0);
static const V2 CORE_C  (602.0, 300.0);
static const V2 ORBIT_C (470.0, 300.0);

// ---------------- 有机形变 ----------------
// 把六边形每条边细分并做正弦扰动，得到"膜"而不是硬边。
static std::vector<V2> wobbleHex(double cx, double cy, double R, bool flatTop,
                                 double amp, double phase, int perEdge = 3) {
    std::vector<V2> base = hexCorners(cx, cy, R, flatTop);
    std::vector<V2> out;
    for (int i = 0; i < 6; ++i) {
        V2 a = base[i], b = base[(i + 1) % 6];
        for (int k = 0; k < perEdge; ++k) {
            double t = (double)k / (double)perEdge;
            V2 p = lerp(a, b, t);
            V2 n = perp(norm(b - a));
            double wig = std::sin(phase + i * 1.7 + t * 5.5) * amp;
            out.push_back(p + n * wig);
        }
    }
    return out;
}

static std::vector<V2> jitterPoly(const std::vector<V2>& pts, int seed, double amp) {
    std::vector<V2> out;
    out.reserve(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) {
        out.push_back(pts[i] + V2(hashRange(seed * 31 + (int)i * 3 + 1, -amp, amp),
                                  hashRange(seed * 31 + (int)i * 3 + 2, -amp, amp)));
    }
    return out;
}

// 二次贝塞尔加"有机鼓包"，用来画血管/触须。
static std::vector<V2> tendril(const V2& a, const V2& b, double bulge, double phase, int segs = 14) {
    V2 mid = lerp(a, b, 0.5);
    V2 n = perp(norm(b - a));
    V2 ctl = mid + n * bulge + (b - a) * 0.02;
    std::vector<V2> linePath = bezier(a, ctl, b, segs);
    (void)phase;
    return linePath;
}

// ---------------- 玩家目标 ----------------
static V2 playerAnchor(int frame, bool frozen) {
    if (frozen) return V2(150.0, 300.0);
    return V2(126.0 + 18.0 * std::sin(frame * 0.115 + 0.5),
              300.0 + 64.0 * std::sin(frame * 0.057 + 1.2));
}

// ---------------- 背景 ----------------
static void drawAmbient(SDL_Renderer* r, int frame, double glow) {
    if (glow > 0.01) {
        softGlow(r, 500.0, 300.0, 330.0, Col(110, 26, 30), (int)(34.0 * glow), 22);
        softGlow(r, 430.0, 300.0, 200.0, Col(150, 46, 34), (int)(14.0 * glow), 14);
    }
    // 漂浮孢子
    for (int i = 0; i < 42; ++i) {
        double bx = hashRange(i * 11 + 1, 16, 784);
        double by = hashRange(i * 11 + 2, 16, 584);
        double x = bx + std::sin(frame * 0.018 + i) * 8.0;
        double y = by + std::cos(frame * 0.014 + i * 1.7) * 6.0 - frame * 0.06 * (0.3 + hash01(i) * 0.7);
        y = std::fmod(y + 600.0, 600.0) - 0.0;
        double rr = 0.6 + hash01(i * 11 + 3) * 1.6;
        int a = (int)(hashRange(i * 11 + 4, 20, 78) * (0.6 + 0.4 * std::sin(frame * 0.06 + i * 2.0)));
        Col c = (i % 4 == 0) ? Col(255, 150, 100) : Col(150, 50, 44);
        disc(r, x, y, rr, c, a);
    }
}

// ---------------- 主盾：细胞膜六边形 ----------------
static void drawMainShield(SDL_Renderer* r, int frame, double R, double tileR) {
    std::vector<Cell> cells = hexTiledCells(MAIN_C, R, false, tileR, true);

    for (size_t i = 0; i < cells.size(); ++i) {
        const Cell& cl = cells[i];
        double lit = clamp01((cl.c.x - (MAIN_C.x - R)) / (2.0 * R));   // 靠核心一侧更热
        double h = hash01((int)i * 19 + 3);
        double breath = 0.5 + 0.5 * std::sin(frame * 0.07 + h * 6.283);

        Col fill = mixCol(V_DARK, Col(86, 20, 22), 0.25 + 0.55 * lit);
        fillPoly(r, cl.pts, fill, (int)(58 + 46 * lit + 12 * breath));

        // 细胞边缘：偏暖的膜色，粗一点，带随机抖动
        std::vector<V2> edge = jitterPoly(cl.pts, (int)(i * 7 + 3), 0.55);
        Col ec = mixCol(V_MEMBRANE, V_FLESH, 0.35 + 0.55 * lit);
        polyLine(r, edge, ec, (int)(120 + 70 * lit), 1.0, true);
        polyLine(r, edge, mixCol(ec, V_HOT, 0.55), (int)(46 + 44 * lit * breath), 1.0, true);

        // 少数细胞里有"细胞核"或湿反光
        if (h < 0.17) {
            double rr = tileR * (0.16 + 0.10 * h);
            softGlow(r, cl.c.x, cl.c.y, rr * 4.0, Col(255, 130, 80), (int)(80 + 40 * breath), 8);
            disc(r, cl.c.x, cl.c.y, rr, V_HOT2, 200);
            std::vector<V2> nuc = hexCorners(cl.c.x, cl.c.y, rr * 2.2, true);
            polyLine(r, nuc, V_HOT, 90, 1.0, true);
        } else if (h > 0.82) {
            // 湿润高光：一小段弧
            double a0 = frame * 0.01 + h * 3.0;
            arc(r, cl.c.x, cl.c.y, tileR * 0.34, tileR * 0.34,
                a0, a0 + 1.5, Col(255, 210, 170), 55, 8, 1.0);
        }
    }

    // 细胞之间的血管：挑选部分单元，沿其边界画一条更亮的血线
    for (size_t i = 0; i < cells.size(); i += 2) {
        const Cell& cl = cells[i];
        if (cl.pts.size() < 4) continue;
        double h = hash01((int)i * 7 + 11);
        if (h > 0.42) continue;
        size_t e = (size_t)(h * 10.0) % cl.pts.size();
        V2 a = cl.pts[e], b = cl.pts[(e + 1) % cl.pts.size()];
        std::vector<V2> v = tendril(a, b, 1.8 * (h - 0.2), h * 5.0, 6);
        polyLine(r, v, V_RIM, 95, 1.0, false);
        // 血管上的脉搏点
        double t = std::fmod(frame * 0.012 + h, 1.0);
        V2 p = pointOnPolyline(v, t);
        disc(r, p.x, p.y, 1.1, V_HOT2, 150);
    }

    // 分叉血管网络：从核心一侧伸进盾面，再分叉到左上/左下边缘
    {
        V2 root(MAIN_C.x + R * 0.80, MAIN_C.y);
        for (int b = 0; b < 3; ++b) {
            double a = -1.15 + b * 1.15;
            V2 mid(MAIN_C.x + std::cos(a) * R * 0.52, MAIN_C.y + std::sin(a) * R * 0.48);
            std::vector<V2> trunk = tendril(root, mid, 14.0 * std::sin(b * 2.1), b, 14);
            int pulse = (int)(48 + 26 * (0.5 + 0.5 * std::sin(frame * 0.08 + b * 2.0)));
            polyLine(r, trunk, Col(150, 34, 30), pulse + 20, 2.0, false);
            polyLine(r, trunk, V_HOT, pulse / 2, 1.0, false);
            // 每条主干再分两根细支
            for (int k = -1; k <= 1; k += 2) {
                V2 tip(MAIN_C.x + std::cos(a + k * 0.55) * R * (0.80 + 0.10 * hash01(b * 5 + k)),
                       MAIN_C.y + std::sin(a + k * 0.55) * R * 0.78);
                std::vector<V2> br = tendril(mid, tip, 10.0 * k, b + k, 10);
                polyLine(r, br, Col(160, 40, 34), pulse, 1.0, false);
                disc(r, tip.x, tip.y, 1.4, V_HOT2, 110);
            }
            V2 dot = pointOnPolyline(trunk, std::fmod(frame * 0.012 + b * 0.33, 1.0));
            disc(r, dot.x, dot.y, 1.4, V_WHITE, 160);
        }
    }

    // 从核心一侧伸进盾面的粗血管（呼吸时会亮一下）
    for (int k = 0; k < 5; ++k) {
        double yy = MAIN_C.y + (k - 2) * 52.0;
        V2 a(MAIN_C.x + R * 0.92, yy);
        V2 b(MAIN_C.x - R * 0.10, MAIN_C.y + (k - 2) * 30.0);
        std::vector<V2> path = tendril(a, b, 22.0 * std::sin(k * 1.3), k * 1.1, 18);
        int pulse = (int)(40 + 26 * (0.5 + 0.5 * std::sin(frame * 0.09 + k * 1.9)));
        polyLine(r, path, Col(180, 45, 38), pulse, 1.6, false);
        polyLine(r, path, V_HOT, pulse / 2, 1.0, false);
        V2 dot = pointOnPolyline(path, std::fmod(frame * 0.014 + k * 0.2, 1.0));
        disc(r, dot.x, dot.y, 1.2, V_WHITE, 140);
    }
}

// 外缘：有机膜 + 12 根摆动的绒毛
static void drawMainRim(SDL_Renderer* r, int frame, double R) {
    std::vector<V2> membrane = wobbleHex(MAIN_C.x, MAIN_C.y, R + 2.0, false,
                                         2.6, frame * 0.06, 3);
    polyLine(r, membrane, Col(70, 16, 18), 120, 5.0, true);
    polyLine(r, membrane, V_MEMBRANE, 120, 2.4, true);
    polyLine(r, membrane, V_RIM, 190, 1.2, true);
    polyLine(r, wobbleHex(MAIN_C.x, MAIN_C.y, R - 9.0, false, 1.6, -frame * 0.05 + 1.0, 3),
             Col(120, 28, 28), 55, 1.0, true);

    // 12 根绒毛（沿膜外侧）
    for (int i = 0; i < 12; ++i) {
        double a = i * PI / 6.0 + 0.1;
        V2 base(MAIN_C.x + std::cos(a) * (R + 1.0),
                MAIN_C.y + std::sin(a) * (R + 1.0));
        V2 dir(std::cos(a), std::sin(a));
        double wig = std::sin(frame * 0.09 + i * 1.4) * 0.16;
        V2 tip = base + V2(std::cos(a + wig), std::sin(a + wig)) * (11.0 + 8.0 * hash01(i));
        std::vector<V2> hair = tendril(base, tip, 2.2 * std::sin(frame * 0.07 + i), i, 6);
        polyLine(r, hair, V_RIM, 150, 1.0, false);
        disc(r, tip.x, tip.y, 0.9, V_HOT2, 120);
    }
}

// ---------------- 核心：小心脏 + 竖瞳 ----------------
static void drawCore(SDL_Renderer* r, int frame, double coreR) {
    double beat = 0.5 + 0.5 * std::sin(frame * 0.16);
    double pul = std::pow(beat, 2.2);
    double R = coreR * (0.94 + 0.10 * pul);

    softGlow(r, CORE_C.x, CORE_C.y, R * 4.6, Col(190, 62, 40), (int)(40 + 12 * pul), 20);
    softGlow(r, CORE_C.x, CORE_C.y, R * 2.0, Col(255, 140, 80), (int)(30 + 14 * pul), 14);

    // 动脉：从心脏连向主盾（3 根）
    for (int k = 0; k < 3; ++k) {
        double yy = (k - 1) * 30.0;
        V2 a(CORE_C.x - R * 0.6, CORE_C.y + yy * 0.5);
        V2 b(MAIN_C.x + 122.0, MAIN_C.y + yy);
        std::vector<V2> path = tendril(a, b, -14.0 + k * 8.0, k, 14);
        polyLine(r, path, Col(130, 30, 30), 120, 2.4, false);
        polyLine(r, path, Col(220, 72, 52), 90, 1.2, false);
        V2 dot = pointOnPolyline(path, std::fmod(frame * 0.016 + k * 0.30, 1.0));
        disc(r, dot.x, dot.y, 1.5, V_HOT2, 170);
    }

    // 心脏外壳：不规则的多边形，呼吸时变形
    std::vector<V2> shell;
    for (int i = 0; i < 14; ++i) {
        double a = 2.0 * PI * i / 14.0;
        double rr = R * (1.22 + 0.10 * std::sin(frame * 0.08 + i * 1.3) + 0.06 * std::sin(i * 2.2));
        shell.push_back(V2(CORE_C.x + std::cos(a) * rr, CORE_C.y + std::sin(a) * rr));
    }
    fillPoly(r, shell, Col(58, 10, 14), 170);
    polyLine(r, shell, Col(126, 28, 28), 200, 1.0, true);

    // 血管纹路
    for (int i = 0; i < 7; ++i) {
        double a = i * 2.0 * PI / 7.0 + 0.3;
        V2 p0(CORE_C.x + std::cos(a) * R * 0.4, CORE_C.y + std::sin(a) * R * 0.4);
        V2 p1(CORE_C.x + std::cos(a + 0.3) * R * 1.15, CORE_C.y + std::sin(a + 0.3) * R * 1.15);
        line(r, p0.x, p0.y, p1.x, p1.y, Col(150, 40, 34), 120, 1.0);
    }

    // 竖瞳眼睛：亮橙虹膜 + 深色竖缝
    softGlow(r, CORE_C.x, CORE_C.y, R * 0.95, Col(255, 150, 90), (int)(60 + 20 * pul), 12);
    disc(r, CORE_C.x, CORE_C.y, R * 0.62, Col(255, 168, 100), 210);
    disc(r, CORE_C.x, CORE_C.y, R * 0.44, Col(255, 220, 160), 235);
    // 竖缝
    for (int yy = -(int)(R * 0.52); yy <= (int)(R * 0.52); ++yy) {
        double t = (double)yy / (R * 0.52);
        int hw = (int)(R * 0.16 * (1.0 - 0.65 * t * t));
        line(r, CORE_C.x - hw, CORE_C.y + yy, CORE_C.x + hw, CORE_C.y + yy,
             Col(34, 4, 6), 235, 1.0);
    }
    line(r, CORE_C.x, CORE_C.y - R * 0.50, CORE_C.x, CORE_C.y + R * 0.50,
         Col(255, 230, 190), 90, 1.0);

    // 心跳时向外的一圈血光涟漪
    double ripple = std::fmod(frame * 0.9, 34.0);
    ring(r, CORE_C.x, CORE_C.y, R * 1.2 + ripple,
         Col(255, 120, 80), (int)(70 * (1.0 - ripple / 34.0)), 32, 1.0);

    // 8 根短触须，缓慢摆动
    for (int i = 0; i < 8; ++i) {
        double a = i * PI / 4.0 + 0.2;
        V2 base(CORE_C.x + std::cos(a) * R * 1.18, CORE_C.y + std::sin(a) * R * 1.18);
        double wig = 0.25 * std::sin(frame * 0.1 + i * 1.7);
        V2 tip = base + V2(std::cos(a + wig), std::sin(a + wig)) * (R * 0.42);
        std::vector<V2> path = tendril(base, tip, 3.0 * std::sin(frame * 0.08 + i), i, 8);
        polyLine(r, path, Col(160, 40, 34), 110, 1.0, false);
        disc(r, tip.x, tip.y, 0.8, V_HOT, 120);
    }
}

// ---------------- 游离盾：卵 / 孢子 ----------------
static void drawEscortBody(SDL_Renderer* r, int frame, V2 E, double er, double phase,
                           double charge, bool firing) {
    E.y += 2.4 * std::sin(frame * 0.085 + phase);
    softGlow(r, E.x, E.y, er * 2.8, Col(180, 55, 40), 26, 14);

    // 后方的脐带尾迹
    V2 tail = E + V2(er * 1.25, 8.0 * std::sin(frame * 0.1 + phase));
    std::vector<V2> cord = tendril(E + V2(er * 0.6, 0), tail, -6.0, phase, 10);
    polyLine(r, cord, Col(150, 36, 30), 70, 1.0, false);
    polyLine(r, cord, Col(240, 100, 70), 40, 1.0, false);

    // 有机卵形盾：六边形被膜与细胞填充
    std::vector<Cell> cells = hexTiledCells(E, er, false, er * 0.36, true);
    for (size_t i = 0; i < cells.size(); ++i) {
        const Cell& cl = cells[i];
        double lit = clamp01((cl.c.x - (E.x - er)) / (2.0 * er));
        fillPoly(r, jitterPoly(cl.pts, (int)(i * 5 + 2), 0.4),
                 mixCol(Col(38, 8, 12), Col(104, 26, 26), 0.3 + 0.6 * lit), 130);
        polyLine(r, cl.pts, Col(150, 40, 34), 120, 1.0, true);
    }

    // 膜外框 + 绒毛
    std::vector<V2> membrane = wobbleHex(E.x, E.y, er, false, 1.4, phase + frame * 0.07, 2);
    polyLine(r, membrane, Col(70, 14, 16), 140, 4.0, true);
    polyLine(r, membrane, V_MEMBRANE, 150, 2.0, true);
    polyLine(r, membrane, V_RIM, 220, 1.0, true);
    for (int i = 0; i < 7; ++i) {
        double a = i * PI * 2.0 / 7.0 + phase;
        V2 b(E.x + std::cos(a) * er, E.y + std::sin(a) * er);
        double wig = 0.2 * std::sin(frame * 0.12 + i + phase);
        V2 tip = b + V2(std::cos(a + wig), std::sin(a + wig)) * (4.0 + 3.0 * hash01(i));
        std::vector<V2> hair = tendril(b, tip, 1.4 * std::sin(frame * 0.1 + i), i, 5);
        polyLine(r, hair, V_RIM, 100, 1.0, false);
    }

    // 中央眼睛（跟着玩家方向看）
    double look = -0.15 + 0.12 * std::sin(frame * 0.06 + phase);
    V2 eye = E + V2(std::cos(look) * er * 0.14, std::sin(look) * er * 0.14);
    int eyeR = (int)(er * 0.30);
    Col iris = firing ? V_WHITE : (charge > 0.4 ? mixCol(V_HOT, Col(255, 220, 190), charge) : V_HOT);
    softGlow(r, eye.x, eye.y, er * 0.62, Col(255, 130, 84), (int)(46 + 60 * charge), 10);
    disc(r, eye.x, eye.y, eyeR, iris, 235);
    disc(r, eye.x, eye.y, eyeR * 0.72, V_HOT2, 240);
    // 竖瞳
    for (int yy = -eyeR; yy <= eyeR; ++yy) {
        double t = (double)yy / (double)eyeR;
        int hw = (int)(eyeR * 0.20 * (1.0 - 0.6 * t * t) + 0.3);
        line(r, eye.x - hw, eye.y + yy, eye.x + hw, eye.y + yy, Col(36, 4, 6), 240, 1.0);
    }
    starGlint(r, eye.x, eye.y, 1.0, V_WHITE, 160);
}

static void drawChargeRing(SDL_Renderer* r, V2 E, double er, double charge, int frame) {
    if (charge <= 0.01) return;
    double rr = er * (1.7 - 0.55 * charge);
    Col c = mixCol(Col(230, 70, 52), V_WHITE, charge);
    for (int i = 0; i < 8; ++i) {
        double a0 = i * PI / 4.0 + frame * 0.06;
        arc(r, E.x, E.y, rr, rr, a0, a0 + PI / 7.0, c, (int)(60 + 140 * charge), 7, 1.0);
    }
    if (charge > 0.85) {
        double flash = 0.5 + 0.5 * std::sin(frame * 1.1);
        ring(r, E.x, E.y, rr * 0.9, V_WHITE, (int)(40 + 140 * flash), 32, 1.0);
    }
}

// ---------------- 狙线（神经探针） ----------------
static void drawSniperLine(SDL_Renderer* r, V2 from, V2 to, int alpha, int frame,
                           double phase, bool locked) {
    if (alpha <= 0) return;
    V2 dir = norm(to - from);
    V2 n = perp(dir);
    double total = len(to - from);
    // 有点神经质抖动的细红线
    V2 prev = from;
    for (int i = 1; i <= 22; ++i) {
        double t = (double)i / 22.0;
        V2 p = lerp(from, to, t);
        double wig = std::sin(t * 13.0 + frame * 0.35 + phase * 3.0) * (1.6 + 1.4 * t);
        p = p + n * wig;
        line(r, prev.x, prev.y, p.x, p.y, V_SCAN, alpha, 1.0);
        prev = p;
    }
    // 探针脉冲点
    for (int k = 0; k < 2; ++k) {
        double t = std::fmod(frame * 0.018 + phase + k * 0.5, 1.0);
        V2 p = from + dir * (total * t);
        disc(r, p.x, p.y, 1.2, locked ? V_HOT2 : V_SCAN, alpha + 50);
    }
    // 目标端：一圈细小的"牙"
    for (int k = 0; k < 8; ++k) {
        double a = k * PI / 4.0 + frame * 0.02;
        double r0 = locked ? 8.0 : 6.0;
        line(r, to.x + std::cos(a) * r0, to.y + std::sin(a) * r0,
                to.x + std::cos(a) * (r0 + 4.0), to.y + std::sin(a) * (r0 + 4.0),
                V_SCAN, alpha + 30, 1.0);
    }
}

// ---------------- 激光：熔融血浆束 ----------------
static void drawLaser(SDL_Renderer* r, V2 from, V2 to, int frame, double phase) {
    V2 dir = norm(to - from);
    V2 n = perp(dir);
    double jitter = std::sin(frame * 1.9 + phase * 6.0) * 1.6;
    V2 a = from + n * jitter;
    V2 b = to + n * jitter;

    line(r, a.x, a.y, b.x, b.y, Col(150, 30, 24), 16, 17.0);
    line(r, a.x, a.y, b.x, b.y, Col(214, 58, 38), 26, 10.0);
    line(r, a.x, a.y, b.x, b.y, Col(255, 116, 62), 58, 5.0);
    line(r, a.x, a.y, b.x, b.y, Col(255, 200, 148), 130, 2.4);
    line(r, a.x, a.y, b.x, b.y, V_WHITE, 240, 1.1);

    // 沿光束的熔渣飞溅
    for (int k = 0; k < 6; ++k) {
        double t = hashRange(k * 13 + frame / 4, 0.05, 0.95);
        V2 p = lerp(a, b, t);
        double off = hashRange(k * 7 + 3, -9.0, 9.0);
        double ss = hashRange(k * 5 + 1, 0.6, 1.8);
        disc(r, p.x + n.x * off, p.y + n.y * off, ss, V_HOT, 90);
    }

    // 枪口：张开的肉质花瓣
    softGlow(r, from.x, from.y, 22.0, Col(255, 130, 80), 90, 10);
    disc(r, from.x, from.y, 3.4, V_WHITE, 250);
    for (int k = 0; k < 5; ++k) {
        double a0 = std::atan2(dir.y, dir.x) + (k - 2) * 0.42;
        V2 tip = from + V2(std::cos(a0), std::sin(a0)) * (13.0 + 4.0 * hash01(k));
        std::vector<V2> petal = tendril(from, tip, 2.5 * (k - 2), k, 6);
        polyLine(r, petal, V_RIM, 150, 1.0, false);
    }

    // 命中点：熔融爆开
    double grow = std::fmod(frame * 2.2 + phase * 19.0, 24.0);
    softGlow(r, b.x, b.y, 26.0, Col(255, 150, 90), (int)(70 * (1.0 - grow / 24.0)), 10);
    starGlint(r, b.x, b.y, 4.6, V_WHITE, 220);
    for (int k = 0; k < 9; ++k) {
        double a0 = k * (2.0 * PI / 9.0) + 0.3;
        double l = 8.0 + hashRange(k + frame / 5, 2, 14);
        V2 p0 = b + V2(std::cos(a0), std::sin(a0)) * 4.0;
        V2 p1 = b + V2(std::cos(a0), std::sin(a0)) * l;
        line(r, p0.x, p0.y, p1.x, p1.y, V_HOT2, 170, 1.0);
        disc(r, p1.x, p1.y, 1.2, V_HOT, 150);
    }
    ring(r, b.x, b.y, 7.0 + grow, Col(255, 160, 100), (int)(80 * (1.0 - grow / 24.0)), 26, 1.0);
}

// ---------------- 弹幕：不规则血肉碎片 ----------------
static void drawBullets(SDL_Renderer* r, int frame, double intensity) {
    if (intensity <= 0.01) return;
    int count = (int)(17.0 * clamp01(intensity) + 0.5);
    for (int i = 0; i < count; ++i) {
        double h1 = hash01(i * 41 + 1);
        double h2 = hash01(i * 41 + 2);
        double h3 = hash01(i * 41 + 3);

        double ang;
        if (i % 5 == 0)      ang = (140.0 + 80.0 * h2) * D2R;
        else if (i % 5 == 1) ang = (150.0 + 70.0 * h2) * D2R;
        else if (i % 5 == 2) ang = (122.0 + 34.0 * h2 + (h3 > 0.7 ? 96.0 : 0.0)) * D2R;
        else if (i % 5 == 3) ang = (166.0 + 58.0 * h2) * D2R;
        else                 ang = (136.0 + 40.0 * h2) * D2R;

        double baseR = 205.0 + 170.0 * h1;
        double rr = baseR + (0.26 + 0.5 * h3) * frame;
        double x = MAIN_C.x + std::cos(ang) * rr;
        double y = MAIN_C.y + std::sin(ang) * rr * 0.92;
        if (x < 4 || x > 796 || y < 4 || y > 596) continue;

        double size = 2.6 + 3.0 * h2 + (h1 > 0.86 ? 2.6 : 0.0);
        int a = 145 + (int)(70 * (0.5 + 0.5 * std::sin(frame * 0.11 + i * 1.9)));
        V2 dir(std::cos(ang), std::sin(ang) * 0.92);

        // 灼热拖尾
        line(r, x - dir.x * (size + 20.0), y - dir.y * (size + 20.0),
                x - dir.x * (size + 3.0), y - dir.y * (size + 3.0),
                Col(150, 40, 30), a / 4, 1.0);
        line(r, x - dir.x * (size + 10.0), y - dir.y * (size + 10.0),
                x - dir.x * (size + 1.0), y - dir.y * (size + 1.0),
                Col(255, 120, 70), a / 3, 1.0);

        // 不规则血肉碎片（六边形顶点抖动）
        std::vector<V2> hx = hexCorners(x, y, size, (i % 2 == 0));
        hx = jitterPoly(hx, i * 3 + 7, size * 0.22);
        fillPoly(r, hx, Col(96, 20, 20), 150);
        polyLine(r, hx, mixCol(V_RIM, V_HOT, 0.35), a, 1.0, true);
        if (size > 4.4) {
            std::vector<V2> inner = hexCorners(x, y, size * 0.45, true);
            polyLine(r, inner, V_HOT, 130, 1.0, true);
        }
        disc(r, x, y, std::max(0.9, size * 0.24), V_HOT2, 220);
    }
}

// ---------------- 玩家提示 ----------------
static void drawPlayerMark(SDL_Renderer* r, V2 p, int frame, bool lockWarn) {
    Col c = lockWarn ? V_SCAN : Col(210, 120, 96);
    int a = lockWarn ? 90 + (int)(50 * (0.5 + 0.5 * std::sin(frame * 0.9))) : 55;
    reticle(r, p.x, p.y, 13.0, c, a, frame * 0.02, 0.45);
}

// ============================================================
// 主绘制
// ============================================================
static void drawViscera(DrawCtx& c) {
    SDL_Renderer* r = c.r;
    BlendScope blend(r);

    double mainR   = c.P("mainR",   150);
    double tileR   = c.P("tileR",    21);
    double coreR   = c.P("coreR",    26);
    double escortR = c.P("escortR",  45);
    double orbitR  = c.P("orbitR",  250);
    double bullets = c.P("bullets",   1);
    double glow    = c.P("glow",      1);

    int frame = c.frame;
    bool split = c.S("p2_split");
    bool ph2   = c.S("p2") || c.S("p2_laser") || split;
    bool scan  = c.S("scan");
    bool lock  = c.S("lock");
    bool laser = c.S("laser") || c.S("p2_laser");

    double charge = 0.0;
    int lineAlpha = 0;
    if (scan) { charge = 0.35; lineAlpha = 46; }
    if (lock) {
        charge = 0.82 + 0.18 * (0.5 + 0.5 * std::sin(frame * 1.35));
        lineAlpha = (int)(46 + 110 * (0.5 + 0.5 * std::sin(frame * 1.9)));
    }
    if (laser) { charge = 1.0; lineAlpha = 0; }

    struct Escort { V2 pos; double phase; bool firing; bool scanning; };
    std::vector<Escort> escorts;
    std::vector<V2> splitAnchors;
    if (split) {
        // 有丝分裂：两个卵各自沿切线方向裂成两半，中间还连着膜桥
        double base = 55.0 + 6.0 * std::sin(frame * 0.262);
        for (int k = 0; k < 2; ++k) {
            double ang = (k == 0 ? -base : base) * D2R;
            V2 anchor = ORBIT_C + V2(std::cos(ang), std::sin(ang)) * orbitR;
            V2 tan = perp(norm(anchor - ORBIT_C));
            splitAnchors.push_back(anchor);
            for (int h = -1; h <= 1; h += 2) {
                Escort e;
                e.pos = anchor + tan * (escortR * 0.60 * h);
                e.phase = k * 1.9 + h * 0.8;
                e.firing = false;
                e.scanning = false;
                escorts.push_back(e);
            }
        }
    } else if (!ph2) {
        double base = 55.0 + 13.0 * std::sin(frame * 0.262);
        for (int k = 0; k < 2; ++k) {
            double ang = (k == 0 ? -base : base) * D2R;
            Escort e;
            e.pos = ORBIT_C + V2(std::cos(ang), std::sin(ang)) * orbitR;
            e.phase = k * 1.9;
            e.firing = laser;
            e.scanning = (scan || lock || laser);
            escorts.push_back(e);
        }
    } else {
        double pairs[2][2] = {{-42.0, 138.0}, {222.0, 42.0}};
        double rhythm[2] = {6.5 * std::sin(frame * 0.262), -6.0 * std::sin(frame * 0.205 + 1.4)};
        for (int pr = 0; pr < 2; ++pr) {
            for (int k = 0; k < 2; ++k) {
                double ang = (pairs[pr][k] + rhythm[pr]) * D2R;
                Escort e;
                e.pos = ORBIT_C + V2(std::cos(ang), std::sin(ang)) * orbitR;
                e.phase = pr * 2.7 + k * 1.3;
                e.firing = laser && (pr == 0);
                e.scanning = true;
                escorts.push_back(e);
            }
        }
    }

    double er = (ph2 && !split) ? escortR * 0.68 : (split ? escortR * 0.66 : escortR);
    V2 target = playerAnchor(frame, laser);
    V2 lockA(150.0, 256.0), lockB(150.0, 344.0);

    // 背景
    drawAmbient(r, frame, glow);

    // 主盾
    drawMainShield(r, frame, mainR, tileR);
    drawMainRim(r, frame, mainR);

    // 二阶段：膜裂开，露出更多核心血光
    if (ph2) {
        for (int i = 0; i < 4; ++i) {
            double a = 0.35 + i * 0.75 + frame * 0.003;
            V2 p0(MAIN_C.x + std::cos(a) * mainR * 0.14, MAIN_C.y + std::sin(a) * mainR * 0.14);
            V2 p1(MAIN_C.x + std::cos(a + 0.35) * mainR * 0.88,
                 MAIN_C.y + std::sin(a + 0.35) * mainR * 0.88);
            std::vector<V2> crack = tendril(p0, p1, 8.0 * std::sin(i * 2.0), i, 12);
            int ca = 80 + (int)(40 * std::sin(frame * 0.1 + i));
            polyLine(r, crack, Col(60, 8, 10), 200, 5.0, false);
            polyLine(r, crack, Col(255, 120, 70), ca, 1.6, false);
            polyLine(r, crack, Col(255, 220, 170), ca / 2, 1.0, false);
        }
    }

    // 核心
    drawCore(r, frame, coreR);

    // 游离盾
    for (size_t i = 0; i < escorts.size(); ++i) {
        drawEscortBody(r, frame, escorts[i].pos, er, escorts[i].phase,
                       escorts[i].firing ? 0.0 : charge, escorts[i].firing);
        drawChargeRing(r, escorts[i].pos, er, escorts[i].firing ? 0.0 : charge, frame);
    }

    // 有丝分裂瞬间：膜桥、缢裂沟、飞散的细胞碎屑
    if (split) {
        for (size_t i = 0; i < splitAnchors.size(); ++i) {
            V2 A = splitAnchors[i];
            V2 radial = norm(A - ORBIT_C);
            V2 tan = perp(radial);
            // 两个半卵之间的膜桥（略微鼓起的曲线）
            std::vector<V2> bridge;
            for (int k = -6; k <= 6; ++k) {
                double t = (double)k / 6.0;
                bridge.push_back(A + tan * (t * escortR * 1.25) +
                                 radial * (4.0 * (1.0 - t * t)));
            }
            polyLine(r, bridge, Col(90, 16, 18), 200, 3.0, false);
            polyLine(r, bridge, V_FLESH, 150, 1.5, false);
            polyLine(r, bridge, Col(255, 200, 150), 80, 1.0, false);
            // 缢裂沟：亮橙色的细缝
            line(r, A.x - radial.x * escortR * 0.95, A.y - radial.y * escortR * 0.95,
                    A.x + radial.x * escortR * 0.95, A.y + radial.y * escortR * 0.95,
                    V_HOT2, 200, 1.0);
            // 分裂闪光与飞散液滴
            double rip = std::fmod(frame * 1.5 + i * 9.0, 24.0);
            ring(r, A.x, A.y, er * 0.6 + rip, Col(255, 140, 90),
                 (int)(100 * (1.0 - rip / 24.0)), 30, 1.0);
            starGlint(r, A.x, A.y, 3.6 + std::sin(frame * 0.25), V_WHITE, 210);
            for (int k = 0; k < 8; ++k) {
                double a = hashRange(k + i * 5, 0, 2.0 * PI);
                double d = 10.0 + hashRange(k * 7 + i, 0, 24.0) + rip;
                disc(r, A.x + std::cos(a) * d, A.y + std::sin(a) * d,
                     0.8 + 1.2 * hash01(k * 3 + i), V_HOT, 150);
            }
        }
    }

    // 狙线 / 激光
    for (size_t i = 0; i < escorts.size(); ++i) {
        Escort& e = escorts[i];
        V2 targetPt = (i == 0) ? lockA : lockB;
        if (ph2 && i >= 2) targetPt = (i == 2) ? lockB : lockA;

        if (lineAlpha > 0) {
            V2 tgt = lock ? targetPt : target;
            drawSniperLine(r, e.pos, tgt, lineAlpha, frame, e.phase, lock);
        }
        if (e.firing) {
            drawLaser(r, e.pos + V2(-er * 0.35, 0), targetPt, frame, e.phase);
        }
        if (lock) {
            reticle(r, targetPt.x, targetPt.y, 18.0, V_SCAN,
                    100 + (int)(60 * std::sin(frame * 1.9)), 0.0, 0.35);
        }
    }

    drawPlayerMark(r, target, frame, lock);
    drawBullets(r, frame, bullets * (ph2 ? 0.55 : 1.0));
}

} // namespace agg_viscera

inline void draw_agg_viscera(DrawCtx& c) { agg_viscera::drawViscera(c); }

inline void register_agg_viscera() {
    reg("draft.agg_viscera", "Aggregatrix · 方案2 消化母体", "draft", "boss")
        .describe("方案 2「消化母体」：赤红器官 / 生物机械。主盾是一整块会呼吸的细胞膜，"
                  "每个六边形是一个细胞，细胞间有发光血管，外缘长出摆动的绒毛；"
                  "主体是一颗小心脏（竖瞳 + 动脉），两个游离盾是带眼睛的卵，二阶段像细胞分裂成四枚。"
                  "扫描线是神经探针，激光是熔融血浆束。"
                  "状态按钮可看：巡航 / 扫描 / 锁定闪烁 / 激光 / 二阶段四盾 / 二阶段齐射。")
        .from("drafts/agg_viscera/draw.h（素材工坊草稿，主游戏零改动）")
        .tag("Boss").tag("第二章").tag("美术方案").tag("六边形").tag("方案2").tag("生物机械")
        .state_("p1",       "一阶段 · 巡航")
        .state_("scan",     "一阶段 · 扫描")
        .state_("lock",     "一阶段 · 锁定闪烁")
        .state_("laser",    "一阶段 · 激光")
        .state_("p2_split", "二阶段 · 分裂瞬间")
        .state_("p2",       "二阶段 · 四盾对角")
        .state_("p2_laser", "二阶段 · 分裂后齐射")
        .param("mainR",   "主盾半径",   110, 170, 150, 1)
        .param("tileR",   "细胞大小",    18,  30,  21, 1)
        .param("coreR",   "心脏半径",    18,  38,  26, 1)
        .param("escortR", "游离盾半径",  30,  62,  45, 1)
        .param("orbitR",  "环绕轨道半径", 190, 290, 250, 1)
        .param("bullets", "显示弹幕",     0,   1,   1, 1)
        .param("glow",    "环境血光",     0,   1,   1, 0.05)
        .framesN(24)
        .withScene("ch2.scene.lab")
        .drawFn(draw_agg_viscera);
}
