#pragma once

// ============================================================
// Aggregatrix 美术方案 3 · 「引力晶格 / GRAVITIC LATTICE」
//
// 关键词：古老、克制、星图、引力。几乎不填充，只用极细的线、
// 顶点光点与一层缓慢流动的干涉波纹来构成六边形能量盾。
// 主体是一颗很小的"星"：一个白点 + 十字星芒 + 三道细轨道；
// 游离盾是星图节点，移动时会留下星座残影；二阶段四盾组成双菱。
// 激光是几乎看不见的白线 + 引力透镜弧；锁定是金色刻度环。
//
// 本文件只服务素材工坊，主游戏零改动。
// ============================================================

#include "agg_common.h"
#include "preview_harness.h"

namespace agg_lattice {

using namespace AggArt;

// ---------------- 配色 ----------------
static const Col L_VIOLET    (146, 126, 255);
static const Col L_VIOLET_HI (206, 192, 255);
static const Col L_GOLD      (255, 210, 140);
static const Col L_GOLD_HI   (255, 240, 205);
static const Col L_WHITE     (250, 250, 255);
static const Col L_SCAN      (255, 132, 150);
static const Col L_BGGLOW    ( 86,  72, 190);

// ---------------- 构图锚点（与方案 1/2 相同，方便对比） ----------------
static const V2 MAIN_C  (434.0, 300.0);
static const V2 CORE_C  (602.0, 300.0);
static const V2 ORBIT_C (470.0, 300.0);

static V2 playerAnchor(int frame, bool frozen) {
    if (frozen) return V2(150.0, 300.0);
    return V2(126.0 + 18.0 * std::sin(frame * 0.115 + 0.5),
              300.0 + 64.0 * std::sin(frame * 0.057 + 1.2));
}

// ---------------- 背景：星图 ----------------
static void drawAmbient(SDL_Renderer* r, int frame, double glow) {
    if (glow > 0.01) {
        softGlow(r, 505.0, 300.0, 340.0, L_BGGLOW, (int)(26.0 * glow), 22);
        softGlow(r, 440.0, 300.0, 200.0, Col(120, 100, 230), (int)(14.0 * glow), 14);
    }

    // 稀疏星点 + 小十字星
    for (int i = 0; i < 46; ++i) {
        double x = hashRange(i * 13 + 1, 14, 786);
        double y = hashRange(i * 13 + 2, 14, 586);
        double tw = 0.55 + 0.45 * std::sin(frame * 0.05 + i * 1.9);
        int a = (int)(hashRange(i * 13 + 3, 16, 90) * tw);
        Col c = (i % 7 == 0) ? L_GOLD : Col(150, 150, 210);
        double rr = (i % 7 == 0) ? 1.0 : 0.6;
        disc(r, x, y, rr, c, a * 2 / 3);
        if (i % 23 == 0) {
            line(r, x - 2, y, x + 2, y, c, a / 3, 1.0);
            line(r, x, y - 2, x, y + 2, c, a / 3, 1.0);
        }
    }

    // 极淡的引力等高线（背景大弧）
    for (int k = 0; k < 3; ++k) {
        double rr = 250.0 + k * 52.0;
        arc(r, CORE_C.x, CORE_C.y, rr, rr * 0.66, -2.4 + k * 0.2, 2.4 - k * 0.15,
            Col(120, 108, 220), 12 - k * 2, 40, 1.0);
    }
}

// ---------------- 主盾：线框晶格 ----------------
static void drawMainShield(SDL_Renderer* r, int frame, double R, double tileR) {
    std::vector<Cell> cells = hexTiledCells(MAIN_C, R, false, tileR, true);

    // 先收集所有顶点，去重后画金色节点（避免重复叠亮）
    std::vector<V2> nodes;
    nodes.reserve(cells.size() * 3);
    for (size_t i = 0; i < cells.size(); ++i) {
        for (size_t k = 0; k < cells[i].pts.size(); ++k) {
            V2 p = cells[i].pts[k];
            bool dup = false;
            for (size_t q = 0; q < nodes.size(); ++q) {
                if (std::fabs(nodes[q].x - p.x) < 0.6 && std::fabs(nodes[q].y - p.y) < 0.6) {
                    dup = true;
                    break;
                }
            }
            if (!dup) nodes.push_back(p);
        }
    }

    // 晶格边：亮度随时间从核心向外扩散的干涉波
    for (size_t i = 0; i < cells.size(); ++i) {
        const Cell& cl = cells[i];
        double d = len(cl.c - CORE_C);
        double wave = 0.5 + 0.5 * std::sin(d * 0.055 - frame * 0.10);
        double lit = clamp01(1.0 - d / (R * 2.4));
        // 极少量的半透明"晶面"，让线框仍像一块盾，而不是空笼子
        fillPoly(r, cl.pts, Col(62, 52, 148), (int)(7.0 + 17.0 * wave + 8.0 * lit));
        int edgeA = (int)(48 + 62 * lit + 38 * wave);
        Col ec = mixCol(Col(112, 102, 212), L_VIOLET_HI, 0.25 + 0.55 * wave);
        polyLine(r, cl.pts, ec, edgeA, 1.0, true);
        // 每条边的中点极短高光（让线框有"刻线"感）
        if (hash01((int)i * 5 + 2) < 0.30) {
            V2 a = cl.pts[0], b = cl.pts[1];
            V2 m = lerp(a, b, 0.5);
            line(r, m.x - 1.5, m.y - 1.5, m.x + 1.5, m.y + 1.5, L_VIOLET_HI, edgeA + 30, 1.0);
        }
    }

    // 顶点星点
    for (size_t i = 0; i < nodes.size(); ++i) {
        const V2& p = nodes[i];
        double d = len(p - CORE_C);
        double wave = 0.5 + 0.5 * std::sin(d * 0.055 - frame * 0.10);
        int a = (int)(76 + 128 * wave);
        double rr = 0.7 + 0.9 * hash01((int)i * 3 + 1);
        disc(r, p.x, p.y, rr * 1.15, L_GOLD, a);
        if (hash01((int)i * 7 + 3) > 0.82) {
            line(r, p.x - 3.0, p.y, p.x + 3.0, p.y, L_GOLD_HI, a / 2, 1.0);
            line(r, p.x, p.y - 3.0, p.x, p.y + 3.0, L_GOLD_HI, a / 2, 1.0);
        }
    }

    // 盾内极淡的极光（让线框读起来像一块"能量板"而不是空笼子）
    for (int l = 10; l >= 1; --l) {
        disc(r, MAIN_C.x + 20.0, MAIN_C.y, R * 0.94 * (double)l / 10.0,
             Col(64, 54, 160), 2);
    }

    // 从核心连向主盾右上的几条能量弦（很淡，只作结构暗示）
    for (int k = 0; k < 4; ++k) {
        double a = -0.8 + k * 0.52;
        V2 b(MAIN_C.x + std::cos(a) * R * 0.92, MAIN_C.y + std::sin(a) * R * 0.92);
        std::vector<V2> path = bezier(CORE_C + V2(-6, 0),
                                      lerp(CORE_C, b, 0.5) + V2(0, 9 * std::sin(k * 2.0)),
                                      b, 14);
        polyLine(r, path, L_VIOLET, 20, 1.0, false);
    }
}

// 外框：双线 + 角部刻度 + 边缘刻度
static void drawMainFrame(SDL_Renderer* r, int frame, double R) {
    std::vector<V2> hex = hexCorners(MAIN_C.x, MAIN_C.y, R, false);

    // 外发光与双线
    polyLine(r, hex, Col(100, 90, 200), 30, 5.0, true);
    polyLine(r, hex, L_VIOLET, 120, 2.4, true);
    polyLine(r, hex, L_VIOLET_HI, 230, 1.0, true);
    std::vector<V2> inner = hexCorners(MAIN_C.x, MAIN_C.y, R - 8, false);
    polyLine(r, inner, Col(120, 110, 225), 42, 1.0, true);

    // 角部：金色"锚"符号
    for (int i = 0; i < 6; ++i) {
        V2 v = hex[i];
        V2 dir = norm(v - MAIN_C);
        V2 tan = perp(dir);
        V2 a = v + dir * 6.0 + tan * 7.0;
        V2 b = v + dir * 6.0 - tan * 7.0;
        V2 tip = v + dir * 14.0;
        line(r, a.x, a.y, tip.x, tip.y, L_GOLD, 150, 1.0);
        line(r, b.x, b.y, tip.x, tip.y, L_GOLD, 150, 1.0);
        line(r, tip.x, tip.y, tip.x + dir.x * 6.0, tip.y + dir.y * 6.0, L_GOLD_HI, 110, 1.0);
        line(r, a.x, a.y, b.x, b.y, L_GOLD, 70, 1.0);
        starGlint(r, tip.x, tip.y, 1.2 + 0.5 * std::sin(frame * 0.08 + i), L_GOLD_HI, 130);
    }

    // 边缘三分点刻度
    for (int i = 0; i < 6; ++i) {
        V2 a = hex[i], b = hex[(i + 1) % 6];
        for (int k = 1; k <= 2; ++k) {
            V2 m = lerp(a, b, k / 3.0);
            V2 n = norm(MAIN_C - m);
            line(r, m.x, m.y, m.x + n.x * 6.0, m.y + n.y * 6.0, L_GOLD, 90, 1.0);
            line(r, m.x + perp(n).x * 3.0, m.y + perp(n).y * 3.0,
                    m.x - perp(n).x * 3.0, m.y - perp(n).y * 3.0, L_GOLD, 70, 1.0);
        }
    }
}

// ---------------- 核心：一颗小星 ----------------
static void drawCore(SDL_Renderer* r, int frame, double coreR) {
    double tw = 0.5 + 0.5 * std::sin(frame * 0.14);
    double R = coreR * (0.94 + 0.10 * tw);

    // 柔光 + 星光
    softGlow(r, CORE_C.x, CORE_C.y, R * 7.0, Col(140, 120, 255), (int)(36 + 6 * tw), 20);
    softGlow(r, CORE_C.x, CORE_C.y, R * 2.4, Col(220, 210, 255), (int)(30 + 8 * tw), 14);

    // 十字/八向星芒
    double flare = R * (3.4 + 1.4 * tw);
    line(r, CORE_C.x - flare, CORE_C.y, CORE_C.x + flare, CORE_C.y, Col(200, 190, 255), 60, 1.0);
    line(r, CORE_C.x, CORE_C.y - flare, CORE_C.x, CORE_C.y + flare, Col(200, 190, 255), 60, 1.0);
    line(r, CORE_C.x - flare * 0.55, CORE_C.y, CORE_C.x + flare * 0.55, CORE_C.y, L_WHITE, 160, 1.0);
    line(r, CORE_C.x, CORE_C.y - flare * 0.55, CORE_C.x, CORE_C.y + flare * 0.55, L_WHITE, 160, 1.0);
    starGlint(r, CORE_C.x, CORE_C.y, 2.0 + tw, L_WHITE, 250);

    // 星核：几层极小的柔光点
    softGlow(r, CORE_C.x, CORE_C.y, R * 0.9, L_WHITE, 235, 10);
    disc(r, CORE_C.x, CORE_C.y, R * 0.30, L_WHITE, 255);

    // 三道细轨道（倾斜），每道一颗金色卫星
    for (int k = 0; k < 2; ++k) {
        double rot = -0.5 + k * 0.72;
        double rx = R * (2.4 + k * 0.9);
        double ry = rx * (0.28 + 0.05 * k);
        ellipseRing(r, CORE_C, rx, ry, rot, Col(150, 132, 245), 70 - k * 14, 72, 1.0);
        double a = frame * (0.05 + 0.012 * k) + k * 2.1;
        V2 p(std::cos(a) * rx, std::sin(a) * ry);
        V2 q(p.x * std::cos(rot) - p.y * std::sin(rot),
             p.x * std::sin(rot) + p.y * std::cos(rot));
        disc(r, CORE_C.x + q.x, CORE_C.y + q.y, 1.5, L_GOLD, 200);
    }

    // 核心外部的一圈六边形"笼"（点明它仍是个六边形能量体）
    std::vector<V2> cage = hexCorners(CORE_C.x, CORE_C.y, R * 1.55, false);
    polyLine(r, cage, Col(180, 170, 255), 60, 1.0, true);
    for (int k = 0; k < 6; ++k) {
        disc(r, cage[k].x, cage[k].y, 1.0, L_GOLD, 150);
    }

    // 核心 ↔ 主盾的接口
    V2 socket(MAIN_C.x + 129.0, MAIN_C.y);
    std::vector<V2> mount = hexCorners(socket.x, socket.y, 6.0, false);
    polyLine(r, mount, L_GOLD, 90, 1.0, true);
    line(r, socket.x, socket.y - 6.0, CORE_C.x - R * 1.55, CORE_C.y - 4.0,
         Col(180, 170, 255), 40, 1.0);
    line(r, socket.x, socket.y + 6.0, CORE_C.x - R * 1.55, CORE_C.y + 4.0,
         Col(180, 170, 255), 40, 1.0);
}

// ---------------- 游离盾：星图节点 ----------------
static void drawEscortBody(SDL_Renderer* r, int frame, V2 E, double er, double phase,
                           const Col& lensCol, int lensAlpha, double charge, bool firing) {
    E.y += 2.0 * std::sin(frame * 0.08 + phase);

    // 运动残影：用过去几帧的位置画更淡的六边形
    for (int g = 3; g >= 1; --g) {
        double a0 = phase + (frame - g * 2) * 0.02;
        (void)a0;
        double back = g * 3.2;
        V2 G = E + V2(back, -back * 0.35);
        std::vector<V2> ghost = hexCorners(G.x, G.y, er * (1.0 - g * 0.04), false);
        polyLine(r, ghost, Col(140, 125, 235), 26 - g * 6, 1.0, true);
    }

    softGlow(r, E.x, E.y, er * 2.2, Col(130, 115, 240), 16, 12);

    // 线框：外六边形 + 内六边形 + 中心十字
    std::vector<V2> hex = hexCorners(E.x, E.y, er, false);
    polyLine(r, hex, Col(120, 105, 225), 40, 3.0, true);
    polyLine(r, hex, L_VIOLET, 120, 1.6, true);
    polyLine(r, hex, L_VIOLET_HI, 210, 1.0, true);
    std::vector<V2> inner = hexCorners(E.x, E.y, er * 0.68, false);
    polyLine(r, inner, Col(150, 135, 245), 80, 1.0, true);

    // 六个顶点星
    for (int k = 0; k < 6; ++k) {
        V2 p = hex[k];
        disc(r, p.x, p.y, 1.4, L_GOLD, 170);
        line(r, p.x - 2.6, p.y, p.x + 2.6, p.y, L_GOLD_HI, 90, 1.0);
        line(r, p.x, p.y - 2.6, p.x, p.y + 2.6, L_GOLD_HI, 90, 1.0);
    }
    // 朝玩家的前缘加一条细线
    line(r, hex[3].x, hex[3].y, hex[4].x, hex[4].y, L_WHITE, 120, 1.0);

    // 中心镜头：小菱形 + 十字准星
    V2 lensC = E + V2(-er * 0.12, 0);
    std::vector<V2> lens;
    lens.push_back(lensC + V2(-4.4, 0));
    lens.push_back(lensC + V2(0, -4.4));
    lens.push_back(lensC + V2(4.4, 0));
    lens.push_back(lensC + V2(0, 4.4));
    softGlow(r, lensC.x, lensC.y, 11.0, lensCol, (int)(40 + 50 * charge), 10);
    fillPoly(r, lens, lensCol, lensAlpha);
    line(r, lensC.x - 7, lensC.y, lensC.x + 7, lensC.y, L_WHITE, 130, 1.0);
    line(r, lensC.x, lensC.y - 7, lensC.x, lensC.y + 7, L_WHITE, 130, 1.0);
    disc(r, lensC.x, lensC.y, 1.3, L_WHITE, 240);
    (void)firing;
}

static void drawChargeRing(SDL_Renderer* r, V2 E, double er, double charge, int frame) {
    if (charge <= 0.01) return;
    double rr = er * (1.62 - 0.5 * charge);
    Col c = mixCol(L_SCAN, L_GOLD_HI, charge);
    // 细刻度环：像天文仪的刻度
    int segs = 24;
    for (int i = 0; i < segs; ++i) {
        if (i % 2 == 0) continue;
        double a0 = 2.0 * PI * i / segs + frame * 0.03;
        double a1 = a0 + 2.0 * PI / segs * 0.7;
        arc(r, E.x, E.y, rr, rr, a0, a1, c, (int)(50 + 150 * charge), 5, 1.0);
    }
    if (charge > 0.8) {
        double flash = 0.5 + 0.5 * std::sin(frame * 1.2);
        ring(r, E.x, E.y, rr * 0.88, L_GOLD_HI, (int)(30 + 130 * flash), 40, 1.0);
        // 四个收缩的角标
        for (int k = 0; k < 4; ++k) {
            double a = k * PI / 2.0 + PI / 4.0;
            V2 p(E.x + std::cos(a) * rr * 0.72, E.y + std::sin(a) * rr * 0.72);
            line(r, p.x - 2.4, p.y - 2.4, p.x + 2.4, p.y + 2.4, L_GOLD_HI, 160, 1.0);
        }
    }
}

// ---------------- 狙线 / 激光 ----------------
static void drawSniperLine(SDL_Renderer* r, V2 from, V2 to, int alpha, int frame,
                           bool locked) {
    if (alpha <= 0) return;
    // 发丝级细线
    line(r, from.x, from.y, to.x, to.y, L_SCAN, alpha, 1.0);
    // 线上的等距刻度（测量感）
    V2 dir = norm(to - from);
    V2 n = perp(dir);
    double total = len(to - from);
    for (double s = 22.0; s < total - 10.0; s += 26.0) {
        V2 p = from + dir * s;
        line(r, p.x - n.x * 2.4, p.y - n.y * 2.4,
                p.x + n.x * 2.4, p.y + n.y * 2.4, L_SCAN, alpha / 2, 1.0);
    }
    // 目标端：金圈 + 十字
    double rr = locked ? 9.0 : 6.0;
    ring(r, to.x, to.y, rr, L_GOLD, alpha + 40, 24, 1.0);
    line(r, to.x - rr - 3, to.y, to.x - rr + 2, to.y, L_GOLD, alpha + 30, 1.0);
    line(r, to.x + rr - 2, to.y, to.x + rr + 3, to.y, L_GOLD, alpha + 30, 1.0);
    line(r, to.x, to.y - rr - 3, to.x, to.y - rr + 2, L_GOLD, alpha + 30, 1.0);
    line(r, to.x, to.y + rr - 2, to.x, to.y + rr + 3, L_GOLD, alpha + 30, 1.0);
}

static void drawLaser(SDL_Renderer* r, V2 from, V2 to, int frame, double phase) {
    V2 dir = norm(to - from);
    double jitter = std::sin(frame * 1.6 + phase * 5.0) * 0.7;
    V2 n = perp(dir);
    V2 a = from + n * jitter;
    V2 b = to + n * jitter;

    // 极细的白线 + 紫边
    line(r, a.x, a.y, b.x, b.y, Col(120, 100, 240), 26, 7.0);
    line(r, a.x, a.y, b.x, b.y, Col(170, 155, 255), 70, 2.6);
    line(r, a.x, a.y, b.x, b.y, L_WHITE, 245, 1.0);

    // 枪口：星芒 + 收缩环
    softGlow(r, from.x, from.y, 13.0, Col(190, 175, 255), 70, 10);
    starGlint(r, from.x, from.y, 2.2, L_WHITE, 220);

    // 命中点：白星 + 引力透镜弧
    starGlint(r, b.x, b.y, 4.2, L_WHITE, 240);
    softGlow(r, b.x, b.y, 16.0, Col(200, 190, 255), 60, 10);
    double t = std::fmod(frame * 1.8 + phase * 13.0, 26.0);
    for (int k = 0; k < 3; ++k) {
        double rr = 6.0 + t + k * 5.0;
        int aa = (int)((1.0 - t / 26.0) * (70 - k * 16));
        if (aa <= 0) continue;
        // 上下两段透镜弧
        arc(r, b.x, b.y, rr, rr * 0.42, -PI * 0.92, -PI * 0.08, L_GOLD, aa, 18, 1.0);
        arc(r, b.x, b.y, rr, rr * 0.42, PI * 0.08, PI * 0.92, L_GOLD, aa, 18, 1.0);
    }
    // 命中点的细十字刻度
    line(r, b.x - 14, b.y, b.x - 5, b.y, L_GOLD_HI, 120, 1.0);
    line(r, b.x + 5, b.y, b.x + 14, b.y, L_GOLD_HI, 120, 1.0);
    line(r, b.x, b.y - 14, b.x, b.y - 5, L_GOLD_HI, 120, 1.0);
    line(r, b.x, b.y + 5, b.x, b.y + 14, L_GOLD_HI, 120, 1.0);
}

// ---------------- 弹幕：星屑 ----------------
static void drawBullets(SDL_Renderer* r, int frame, double intensity) {
    if (intensity <= 0.01) return;
    int count = (int)(18.0 * clamp01(intensity) + 0.5);
    for (int i = 0; i < count; ++i) {
        double h1 = hash01(i * 43 + 1);
        double h2 = hash01(i * 43 + 2);
        double h3 = hash01(i * 43 + 3);

        double ang;
        if (i % 4 == 0)      ang = (136.0 + 86.0 * h2) * D2R;
        else if (i % 4 == 1) ang = (150.0 + 70.0 * h2) * D2R;
        else if (i % 4 == 2) ang = (116.0 + 32.0 * h2 + (h3 > 0.72 ? 100.0 : 0.0)) * D2R;
        else                 ang = (168.0 + 52.0 * h2) * D2R;

        double baseR = 210.0 + 170.0 * h1;
        double rr = baseR + (0.25 + 0.45 * h3) * frame;
        double x = MAIN_C.x + std::cos(ang) * rr;
        double y = MAIN_C.y + std::sin(ang) * rr * 0.92;
        if (x < 4 || x > 796 || y < 4 || y > 596) continue;

        double size = 2.2 + 2.2 * h2 + (h1 > 0.88 ? 2.0 : 0.0);
        int a = 160 + (int)(60 * (0.5 + 0.5 * std::sin(frame * 0.12 + i * 1.7)));
        V2 dir(std::cos(ang), std::sin(ang) * 0.92);

        // 拖尾
        line(r, x - dir.x * 22.0, y - dir.y * 22.0, x - dir.x * 3.0, y - dir.y * 3.0,
             Col(150, 135, 250), a / 3, 1.0);
        line(r, x - dir.x * 12.0, y - dir.y * 12.0, x - dir.x * 2.0, y - dir.y * 2.0,
             Col(200, 190, 255), a / 2, 1.0);
        softGlow(r, x, y, size * 3.6, Col(150, 130, 255), a / 2, 8);
        // 六边形弹体 + 星芒：和背景星点区分开
        std::vector<V2> hx = hexCorners(x, y, size * 1.55, (i % 2 == 0));
        polyLine(r, hx, Col(185, 172, 255), a / 2, 1.0, true);
        disc(r, x, y, size * 0.42, L_VIOLET, 190);
        line(r, x - size * 2.0, y, x + size * 2.0, y, L_VIOLET_HI, a, 1.0);
        line(r, x, y - size * 2.0, x, y + size * 2.0, L_VIOLET_HI, a, 1.0);
        line(r, x - size, y, x + size, y, L_WHITE, a, 1.0);
        line(r, x, y - size, x, y + size, L_WHITE, a, 1.0);
        disc(r, x, y, 0.9, L_WHITE, 245);
    }
}

// ---------------- 玩家提示 ----------------
static void drawPlayerMark(SDL_Renderer* r, V2 p, int frame, bool lockWarn) {
    Col c = lockWarn ? L_SCAN : Col(170, 155, 245);
    int a = lockWarn ? 90 + (int)(50 * (0.5 + 0.5 * std::sin(frame * 0.8))) : 55;
    reticle(r, p.x, p.y, 13.0, c, a, frame * 0.02, 0.45);
}

// ============================================================
// 主绘制
// ============================================================
static void drawLattice(DrawCtx& c) {
    SDL_Renderer* r = c.r;
    BlendScope blend(r);

    double mainR   = c.P("mainR",   150);
    double tileR   = c.P("tileR",    22);
    double coreR   = c.P("coreR",    16);
    double escortR = c.P("escortR",  44);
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
    if (scan) { charge = 0.35; lineAlpha = 42; }
    if (lock) {
        charge = 0.82 + 0.18 * (0.5 + 0.5 * std::sin(frame * 1.35));
        lineAlpha = (int)(42 + 105 * (0.5 + 0.5 * std::sin(frame * 1.9)));
    }
    if (laser) { charge = 1.0; lineAlpha = 0; }

    struct Escort { V2 pos; double phase; bool firing; };
    std::vector<Escort> escorts;
    std::vector<V2> splitAnchors;
    if (split) {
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
    drawMainFrame(r, frame, mainR);

    // 二阶段：晶格沿对角线拉开，露出内部星图
    if (ph2) {
        for (int i = 0; i < 4; ++i) {
            double a = 0.35 + i * 0.75 + frame * 0.003;
            V2 p0(MAIN_C.x + std::cos(a) * mainR * 0.15, MAIN_C.y + std::sin(a) * mainR * 0.15);
            V2 p1(MAIN_C.x + std::cos(a + 0.32) * mainR * 0.9,
                 MAIN_C.y + std::sin(a + 0.32) * mainR * 0.9);
            line(r, p0.x, p0.y, p1.x, p1.y, L_GOLD, 55 + (int)(30 * std::sin(frame * 0.1 + i)), 1.0);
            // 沿线的小刻度
            for (int k = 1; k <= 4; ++k) {
                V2 p = lerp(p0, p1, k / 5.0);
                V2 n = perp(norm(p1 - p0));
                line(r, p.x - n.x * 2.5, p.y - n.y * 2.5,
                        p.x + n.x * 2.5, p.y + n.y * 2.5, L_GOLD_HI, 80, 1.0);
            }
        }
    }

    // 核心
    drawCore(r, frame, coreR);

    // 游离盾
    for (size_t i = 0; i < escorts.size(); ++i) {
        Escort& e = escorts[i];
        Col lens = laser ? L_WHITE : (lock ? L_GOLD_HI : L_GOLD);
        int lensA = laser ? 255 : 220;
        drawEscortBody(r, frame, e.pos, er, e.phase, lens, lensA,
                       e.firing ? 0.0 : charge, e.firing);
        drawChargeRing(r, e.pos, er, e.firing ? 0.0 : charge, frame);
    }

    // 引力分裂瞬间：金色分裂轴、双重星芒、散落的星尘
    if (split) {
        for (size_t i = 0; i < splitAnchors.size(); ++i) {
            V2 A = splitAnchors[i];
            V2 radial = norm(A - ORBIT_C);
            V2 tan = perp(radial);
            // 两个新星核之间拉出的金色分裂轴
            V2 p0 = A - tan * (escortR * 0.95);
            V2 p1 = A + tan * (escortR * 0.95);
            line(r, p0.x, p0.y, p1.x, p1.y, L_GOLD, 90, 1.0);
            line(r, p0.x + radial.x * 2, p0.y + radial.y * 2,
                    p1.x + radial.x * 2, p1.y + radial.y * 2, L_GOLD_HI, 140, 1.0);
            line(r, p0.x - radial.x * 2, p0.y - radial.y * 2,
                    p1.x - radial.x * 2, p1.y - radial.y * 2, L_GOLD_HI, 140, 1.0);
            // 分裂时刻的星芒与扩散环
            double rip = std::fmod(frame * 1.6 + i * 8.0, 26.0);
            ring(r, A.x, A.y, er * 0.5 + rip, L_GOLD,
                 (int)(90 * (1.0 - rip / 26.0)), 36, 1.0);
            starGlint(r, A.x, A.y, 4.4 + std::sin(frame * 0.28), L_WHITE, 240);
            for (int k = 0; k < 9; ++k) {
                double a = hashRange(k + i * 9, 0, 2.0 * PI);
                double d = 9.0 + hashRange(k * 5 + i, 0, 30.0) + rip * 0.8;
                double x = A.x + std::cos(a) * d;
                double y = A.y + std::sin(a) * d;
                double sz = 0.8 + 1.0 * hash01(k * 7 + i);
                line(r, x - sz, y, x + sz, y, L_VIOLET_HI, 130, 1.0);
                line(r, x, y - sz, x, y + sz, L_VIOLET_HI, 130, 1.0);
                disc(r, x, y, 0.7, L_GOLD, 150);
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
            drawSniperLine(r, e.pos, tgt, lineAlpha, frame, lock);
        }
        if (e.firing) drawLaser(r, e.pos + V2(-er * 0.4, 0), targetPt, frame, e.phase);
        if (lock) {
            reticle(r, targetPt.x, targetPt.y, 18.0, L_GOLD,
                    90 + (int)(60 * std::sin(frame * 1.9)), 0.0, 0.35);
        }
    }

    drawPlayerMark(r, target, frame, lock);
    drawBullets(r, frame, bullets * (ph2 ? 0.55 : 1.0));
}

} // namespace agg_lattice

inline void draw_agg_lattice(DrawCtx& c) { agg_lattice::drawLattice(c); }

inline void register_agg_lattice() {
    reg("draft.agg_lattice", "Aggregatrix · 方案3 引力晶格", "draft", "boss")
        .describe("方案 3「引力晶格」：极简星图 / 古老守墓者。几乎不填充，只用极细线框、"
                  "金色顶点和一层从核心向外扩散的干涉波构成六边形能量盾；"
                  "主体是一颗很小的星（白点 + 十字星芒 + 三道细轨道）。"
                  "游离盾是星图节点，移动时留星座残影；二阶段四盾组成双菱。"
                  "扫描是发丝红线 + 金色刻度环，激光是白线 + 引力透镜弧。"
                  "状态按钮可看：巡航 / 扫描 / 锁定闪烁 / 激光 / 二阶段四盾 / 二阶段齐射。")
        .from("drafts/agg_lattice/draw.h（素材工坊草稿，主游戏零改动）")
        .tag("Boss").tag("第二章").tag("美术方案").tag("六边形").tag("方案3").tag("极简")
        .state_("p1",       "一阶段 · 巡航")
        .state_("scan",     "一阶段 · 扫描")
        .state_("lock",     "一阶段 · 锁定闪烁")
        .state_("laser",    "一阶段 · 激光")
        .state_("p2_split", "二阶段 · 分裂瞬间")
        .state_("p2",       "二阶段 · 四盾对角")
        .state_("p2_laser", "二阶段 · 分裂后齐射")
        .param("mainR",   "主盾半径",   110, 170, 150, 1)
        .param("tileR",   "晶格单元",    14,  32,  22, 1)
        .param("coreR",   "星核半径",    10,  28,  16, 1)
        .param("escortR", "游离盾半径",  28,  60,  44, 1)
        .param("orbitR",  "环绕轨道半径", 190, 290, 250, 1)
        .param("bullets", "显示弹幕",     0,   1,   1, 1)
        .param("glow",    "环境星雾",     0,   1,   1, 0.05)
        .framesN(24)
        .withScene("ch2.scene.lab")
        .drawFn(draw_agg_lattice);
}
