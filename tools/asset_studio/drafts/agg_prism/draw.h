#pragma once

// ============================================================
// Aggregatrix 美术方案 1 · 「蜂巢棱镜 / PRISM HIVE」
//
// 关键词：月井技术、青白冷光、蜂巢玻璃、克制的硬表面。
// 主体是一颗很小的炽白能量核，正面是一块由平顶小六边形密铺的
// 大六边形能量盾（尖顶大六边形，左边是一条竖直的"盾墙"）。
// 两个游离小盾 = 7 格蜂巢花，二阶段沿对角分裂成四个 3~4 格小盾。
// 扫描 / 锁定 / 激光全部用冷红细线 + 青白充能环表达。
//
// 本文件只服务素材工坊，主游戏零改动。
// ============================================================

#include "agg_common.h"
#include "preview_harness.h"

namespace agg_prism {

using namespace AggArt;

// ---------------- 美术常量 ----------------
static const Col C_BGGLOW   ( 40, 150, 205);   // 环境冷光
static const Col C_FILL_DEEP(  8,  34,  58);   // 盾面单元底色（暗）
static const Col C_FILL_LIT ( 26, 104, 146);   // 盾面单元底色（靠核心一侧）
static const Col C_EDGE_DIM ( 64, 150, 196);
static const Col C_EDGE_LIT (168, 236, 255);
static const Col C_WHITE    (245, 253, 255);
static const Col C_RED      (255,  96,  92);   // 狙线
static const Col C_RED_DEEP (188,  52,  64);

// ---------------- 构图锚点 ----------------
// 主盾中心 / 核心 / 游离盾轨道中心
static const V2 MAIN_C  (434.0, 300.0);
static const V2 CORE_C  (602.0, 300.0);
static const V2 ORBIT_C (470.0, 300.0);

// 玩家位置提示（不画战机，避免和"敌方 Boss 美术"抢视觉）
static V2 playerAnchor(int frame, bool frozen, double* outJitter = nullptr) {
    if (frozen) return V2(150.0, 300.0);
    double x = 126.0 + 18.0 * std::sin(frame * 0.115 + 0.5);
    double y = 300.0 + 64.0 * std::sin(frame * 0.057 + 1.2);
    if (outJitter) *outJitter = std::sin(frame * 0.31);
    return V2(x, y);
}

// 主盾顶点（尖顶大六边形）
static std::vector<V2> mainHex(double R) {
    return hexCorners(MAIN_C.x, MAIN_C.y, R, false);
}

// ---------------- 背景 ----------------
static void drawAmbient(SDL_Renderer* r, int frame, double glow) {
    if (glow > 0.01) {
        softGlow(r, 505.0, 300.0, 340.0, C_BGGLOW, (int)(38.0 * glow), 22);
        softGlow(r, 520.0, 300.0, 190.0, Col(70, 175, 225), (int)(22.0 * glow), 16);
    }
    // 极淡的星空尘，让画面有纵深（确定性，逐帧不闪烁）
    for (int i = 0; i < 34; ++i) {
        double x = hashRange(i * 7 + 1, 20, 780);
        double y = hashRange(i * 7 + 2, 20, 580);
        double tw = 0.55 + 0.45 * std::sin(frame * 0.09 + i * 1.7);
        int a = (int)(hashRange(i * 7 + 3, 18, 62) * tw);
        Col cc = (i % 5 == 0) ? Col(170, 225, 245) : Col(90, 150, 185);
        line(r, x, y, x, y, cc, a, 1);
    }
}

// ---------------- 主盾（蜂巢密铺） ----------------
static void drawMainShield(SDL_Renderer* r, int frame, double R, double tileR) {
    std::vector<Cell> cells = hexTiledCells(MAIN_C, R, false, tileR, true);

    for (size_t i = 0; i < cells.size(); ++i) {
        const Cell& cl = cells[i];
        // 靠核心（右侧）越亮：光从核心一侧穿过盾面
        double lit = clamp01((cl.c.x - (MAIN_C.x - R)) / (2.0 * R));
        lit = std::pow(lit, 1.20);
        double h = hash01((int)i * 13 + 5);
        double shimmer = 0.5 + 0.5 * std::sin(frame * 0.075 + h * 6.283 + lit * 4.0);

        Col fill = mixCol(C_FILL_DEEP, C_FILL_LIT, 0.22 + 0.68 * lit);
        int fillA = (int)(34 + 58 * lit + 14 * shimmer * (0.4 + 0.6 * lit));
        fillPoly(r, cl.pts, fill, fillA);

        Col edge = mixCol(C_EDGE_DIM, C_EDGE_LIT, 0.28 + 0.62 * lit);
        int edgeA = (int)(100 + 70 * lit + 26 * shimmer * lit);
        polyLine(r, cl.pts, edge, edgeA, 1.0, true);

        // 极少数单元有"能量节点"和玻璃高光
        if (h < 0.13) {
            double rr = 2.0 + 1.6 * h;
            glowDisc(r, cl.c.x, cl.c.y, rr * 2.6, Col(170, 235, 255), (int)(74 + 40 * shimmer), 3);
            disc(r, cl.c.x, cl.c.y, rr * 0.8, C_WHITE, 215);
        } else if (h > 0.84) {
            V2 a = cl.c + V2(-tileR * 0.30, -tileR * 0.34);
            V2 b = cl.c + V2(tileR * 0.10, tileR * 0.22);
            line(r, a.x, a.y, b.x, b.y, C_WHITE, 30, 1);
        }
    }

    // 核心的光透过盾的右半侧（先铺一层很淡的径向光，再叠玻璃扫光）
    std::vector<V2> big = mainHex(R);
    for (int l = 8; l >= 1; --l) {
        double rr = 20.0 + 88.0 * (double)l / 8.0;
        disc(r, CORE_C.x - 6.0, CORE_C.y, rr, Col(90, 195, 240), 3);
    }

    // 缓慢横移的玻璃高光带：让大盾看起来是一块完整的"玻璃板"
    double sweep = MAIN_C.x + std::sin(frame * 0.032) * R * 0.95;
    double y0 = MAIN_C.y - R - 24.0, y1 = MAIN_C.y + R + 24.0;
    std::vector<V2> band;
    band.push_back(V2(sweep - 30.0 + 34.0, y0));
    band.push_back(V2(sweep + 14.0 + 34.0, y0));
    band.push_back(V2(sweep + 14.0 - 34.0, y1));
    band.push_back(V2(sweep - 30.0 - 34.0, y1));
    std::vector<V2> clipped = clipConvex(band, big);
    if (clipped.size() >= 3) {
        fillPoly(r, clipped, Col(190, 240, 255), 9);
        polyLine(r, clipped, Col(220, 248, 255), 26, 1.0, true);
    }
}

// 主盾外框 + 角部棱镜 + 边缘锁扣
static void drawMainFrame(SDL_Renderer* r, int frame, double R) {
    std::vector<V2> hex = mainHex(R);

    // 外发光（三层）
    polyLine(r, hex, Col(70, 175, 225), 34, 6.0, true);
    polyLine(r, hex, Col(130, 220, 250), 70, 3.0, true);
    polyLine(r, hex, C_WHITE, 205, 1.0, true);

    // 内框（悬浮在盾面之上，做出"框架 + 玻璃"的层次）
    std::vector<V2> inner = hexCorners(MAIN_C.x, MAIN_C.y, R - 10, false);
    polyLine(r, inner, Col(150, 225, 248), 62, 1.0, true);
    std::vector<V2> inner2 = hexCorners(MAIN_C.x, MAIN_C.y, R - 17, false);
    polyLine(r, inner2, Col(110, 185, 220), 24, 1.0, true);

    // 角部棱镜：向外的小三角 + 光点
    for (int i = 0; i < 6; ++i) {
        V2 v = hex[i];
        V2 dir = norm(v - MAIN_C);
        V2 tan = perp(dir);
        V2 tip = v + dir * 15.0;
        V2 l = v + tan * 6.0 + dir * 2.0;
        V2 rr = v - tan * 6.0 + dir * 2.0;
        std::vector<V2> tri;
        tri.push_back(l); tri.push_back(tip); tri.push_back(rr);
        fillPoly(r, tri, Col(120, 205, 240), 62);
        line(r, l.x, l.y, tip.x, tip.y, C_WHITE, 180, 1);
        line(r, rr.x, rr.y, tip.x, tip.y, C_WHITE, 180, 1);
        line(r, tip.x, tip.y, tip.x + dir.x * 5.0, tip.y + dir.y * 5.0, C_WHITE, 120, 1);
        starGlint(r, tip.x, tip.y, 1.0 + 0.6 * std::sin(frame * 0.1 + i), C_WHITE, 120);
    }

    // 每条边的中点锁扣
    for (int i = 0; i < 6; ++i) {
        V2 a = hex[i], b = hex[(i + 1) % 6];
        V2 m = lerp(a, b, 0.5);
        V2 n = norm(MAIN_C - m);
        line(r, m.x, m.y, m.x + n.x * 9.0, m.y + n.y * 9.0, Col(160, 230, 250), 90, 1.0);
        line(r, m.x, m.y, m.x + perp(n).x * 5.0, m.y + perp(n).y * 5.0, Col(160, 230, 250), 55, 1.0);
        line(r, m.x, m.y, m.x - perp(n).x * 5.0, m.y - perp(n).y * 5.0, Col(160, 230, 250), 55, 1.0);
    }
}

// ---------------- 核心（小型发光能量体） ----------------
static void drawCore(SDL_Renderer* r, int frame, double coreR) {
    double breath = 0.5 + 0.5 * std::sin(frame * 0.13);
    double R = coreR * (0.97 + 0.05 * breath);

    // 柔和环境光
    softGlow(r, CORE_C.x, CORE_C.y, R * 5.2, Col(70, 180, 235), (int)(34 + 8 * breath), 20);
    softGlow(r, CORE_C.x, CORE_C.y, R * 2.4, Col(130, 220, 250), (int)(26 + 8 * breath), 14);

    // 与主盾的接口：右顶点 → 核心左侧的能量桥
    V2 socket(MAIN_C.x + 129.0, MAIN_C.y);
    for (int k = -1; k <= 1; ++k) {
        V2 a = socket + V2(2.0, k * 11.0);
        V2 b(CORE_C.x - R + 1.0, CORE_C.y + k * 6.0);
        line(r, a.x, a.y, b.x, b.y, Col(160, 230, 250), k == 0 ? 120 : 70, k == 0 ? 2.0 : 1.0);
        V2 m = lerp(a, b, 0.55);
        disc(r, m.x, m.y, 1.2, C_WHITE, 130);
    }
    std::vector<V2> mount = hexCorners(socket.x, socket.y, 7.0, false);
    polyLine(r, mount, Col(200, 242, 255), 120, 1.0, true);
    for (int k = 0; k < 6; ++k) {
        V2 p = mount[k];
        line(r, p.x, p.y, p.x + 3.0 * (p.x - socket.x) / 7.0,
                p.y + 3.0 * (p.y - socket.y) / 7.0, Col(180, 235, 255), 80, 1.0);
    }

    // 三道能量羽流（从核心向外的棱镜光）
    for (int k = 0; k < 3; ++k) {
        double a = k * (2.0 * PI / 3.0) - 0.35 + 0.10 * std::sin(frame * 0.05 + k);
        double L = R * (1.9 + 0.35 * std::sin(frame * 0.08 + k * 2.0));
        V2 p0(CORE_C.x + std::cos(a) * R * 1.05, CORE_C.y + std::sin(a) * R * 1.05);
        std::vector<V2> path = bezier(p0,
            p0 + V2(std::cos(a + 0.45) * L * 0.55, std::sin(a + 0.45) * L * 0.55),
            p0 + V2(std::cos(a + 0.25) * L, std::sin(a + 0.25) * L), 12);
        polyLine(r, path, Col(150, 225, 250), 45, 1.0, false);
        polyLine(r, path, Col(225, 248, 255), 22, 1.0, false);
    }

    // 外层轨道环（两道，倾斜）
    ellipseRing(r, CORE_C, R + 22, (R + 22) * 0.32, -0.42 + frame * 0.006,
                Col(150, 225, 250), 90, 60, 1.0);
    ellipseRing(r, CORE_C, R + 34, (R + 34) * 0.28, 0.55 - frame * 0.004,
                Col(110, 195, 235), 42, 60, 1.0);

    // 球体：多层柔光叠成"发光体"，避免出现同心圆台阶
    softGlow(r, CORE_C.x, CORE_C.y, R * 1.16, Col(110, 208, 244), 205, 18);
    softGlow(r, CORE_C.x, CORE_C.y, R * 0.62, Col(232, 251, 255), 220, 12);
    disc(r, CORE_C.x, CORE_C.y, R * 0.26, Col(255, 255, 255), 252);

    // 内部棱镜晶格（旋转 30° 的双层六边形）
    std::vector<V2> lens = hexCorners(CORE_C.x, CORE_C.y, R * 0.50, false);
    polyLine(r, lens, Col(255, 255, 255), 190, 1.0, true);
    std::vector<V2> lens2 = hexCorners(CORE_C.x, CORE_C.y, R * 0.28, true);
    polyLine(r, lens2, Col(190, 240, 255), 110, 1.0, true);
    starGlint(r, CORE_C.x, CORE_C.y, 2.2 + breath * 0.8, C_WHITE, 220);

    // 两颗绕核小卫星
    for (int k = 0; k < 2; ++k) {
        double a = frame * 0.085 + k * PI;
        double rx = R + 18, ry = (R + 18) * 0.32;
        double x = CORE_C.x + std::cos(a) * rx;
        double y = CORE_C.y + std::sin(a) * ry + std::sin(a * 1.7) * 2.5;
        softGlow(r, x, y, 7.0, Col(160, 230, 255), 55, 6);
        disc(r, x, y, 1.7, C_WHITE, 230);
    }
}

// ---------------- 游离盾 ----------------
// 7 格蜂巢花（大六边形尖顶 + 平顶小六边形密铺）
static void drawEscortBody(SDL_Renderer* r, int frame, V2 E, double er, double phase,
                           const Col& lensCol, int lensAlpha, double charge) {
    // 悬浮微动
    E.y += 2.6 * std::sin(frame * 0.09 + phase);

    softGlow(r, E.x, E.y, er * 2.6, Col(90, 190, 235), 26, 14);

    std::vector<Cell> cells = hexTiledCells(E, er, false, er * 0.34, true);
    for (size_t i = 0; i < cells.size(); ++i) {
        const Cell& cl = cells[i];
        double h = hash01((int)(i * 17 + phase * 10));
        double lit = clamp01((cl.c.x - (E.x - er)) / (2.0 * er));
        Col fill = mixCol(Col(16, 52, 82), Col(40, 120, 160), 0.30 + 0.55 * lit);
        fillPoly(r, cl.pts, fill, 96);
        polyLine(r, cl.pts, mixCol(C_EDGE_DIM, C_EDGE_LIT, 0.45 + 0.5 * lit), 165, 1.0, true);
        if (h < 0.22) disc(r, cl.c.x, cl.c.y, 1.3, C_WHITE, 150);
    }

    // 外框 + 前缘加亮（朝玩家的一侧）
    std::vector<V2> hex = hexCorners(E.x, E.y, er, false);
    polyLine(r, hex, Col(110, 200, 240), 45, 4.0, true);
    polyLine(r, hex, Col(160, 228, 252), 110, 2.0, true);
    polyLine(r, hex, C_WHITE, 210, 1.0, true);
    polyLine(r, hexCorners(E.x, E.y, er * 0.72, false), Col(150, 222, 248), 55, 1.0, true);

    // 前缘两条短竖线，明确"盾面朝向玩家"
    for (int k = -1; k <= 1; k += 2) {
        double y = E.y + k * er * 0.44;
        line(r, E.x - er * 0.86, y, E.x - er * 0.60, y, C_WHITE, 120, 1.0);
    }

    // 中心镜头（扫描器 / 激光发射口）
    std::vector<V2> lens;
    lens.push_back(V2(E.x - 5.5, E.y));
    lens.push_back(V2(E.x, E.y - 5.5));
    lens.push_back(V2(E.x + 5.5, E.y));
    lens.push_back(V2(E.x, E.y + 5.5));
    glowDisc(r, E.x, E.y, 12.0, lensCol, 46 + (int)(40 * charge), 4);
    fillPoly(r, lens, lensCol, lensAlpha);
    polyLine(r, lens, C_WHITE, 200, 1.0, true);
    disc(r, E.x, E.y, 1.6 + charge * 1.8, C_WHITE, 240);

    // 环绕小碎片（三枚，缓慢公转）
    for (int k = 0; k < 3; ++k) {
        double a = frame * 0.05 + k * (2.0 * PI / 3.0) + phase;
        double rr = er * 1.22;
        double x = E.x + std::cos(a) * rr;
        double y = E.y + std::sin(a) * rr * 0.62;
        line(r, x - 2.6, y, x + 2.6, y, Col(160, 225, 250), 90, 1.0);
        line(r, x, y - 1.6, x, y + 1.6, Col(160, 225, 250), 90, 1.0);
        line(r, x, y, E.x + std::cos(a) * er, y + std::sin(a) * er * 0.62,
             Col(110, 195, 235), 22, 1.0);
    }
}

// 充能环（锁定时在游离盾外圈逐渐收紧）
static void drawChargeRing(SDL_Renderer* r, V2 E, double er, double charge, int frame) {
    if (charge <= 0.01) return;
    double rr = er * (1.55 - 0.45 * charge);
    Col c = mixCol(Col(255, 120, 110), Col(255, 235, 205), charge);
    // 6 段刻度环
    for (int i = 0; i < 6; ++i) {
        double a0 = i * PI / 3.0 + frame * 0.05;
        arc(r, E.x, E.y, rr, rr, a0, a0 + PI / 5.0, c, (int)(70 + 120 * charge), 8, 1.0);
    }
    if (charge > 0.85) {
        // 锁死前的一次亮环
        double flash = 0.5 + 0.5 * std::sin(frame * 0.9);
        ring(r, E.x, E.y, rr * 0.92, Col(255, 245, 230), (int)(40 + 120 * flash), 36, 1.0);
    }
}

// ---------------- 狙线 ----------------
// pos 从游离盾镜头指向目标点；alpha 由状态控制。
static void drawSniperLine(SDL_Renderer* r, V2 from, V2 to, int alpha, int frame,
                           double phase, bool locked) {
    if (alpha <= 0) return;
    // 主线：极细冷红
    line(r, from.x, from.y, to.x, to.y, C_RED, alpha, 1.0);
    line(r, from.x, from.y, to.x, to.y, C_RED_DEEP, alpha / 2, 2.0);

    // 沿线的能量脉冲点（让人看出"正在扫描"）
    V2 dir = norm(to - from);
    double total = len(to - from);
    for (int k = 0; k < 2; ++k) {
        double t = std::fmod(frame * 0.020 + phase + k * 0.5, 1.0);
        V2 p = from + dir * (total * t);
        disc(r, p.x, p.y, 1.3, (locked ? Col(255, 236, 220) : C_RED), alpha + 40);
    }

    // 目标端：小小的锁定标记（两条短切线组成 V）
    V2 n = perp(dir);
    double s = locked ? 7.0 : 5.0;
    line(r, to.x - n.x * s - dir.x * s, to.y - n.y * s - dir.y * s,
            to.x - n.x * s, to.y - n.y * s, C_RED, alpha + 30, 1.0);
    line(r, to.x + n.x * s - dir.x * s, to.y + n.y * s - dir.y * s,
            to.x + n.x * s, to.y + n.y * s, C_RED, alpha + 30, 1.0);
}

// ---------------- 激光 ----------------
static void drawLaser(SDL_Renderer* r, V2 from, V2 to, int frame, double phase,
                      double power) {
    V2 dir = norm(to - from);
    V2 n = perp(dir);
    double jitter = std::sin(frame * 1.7 + phase * 5.0) * 1.1;
    V2 a = from + n * jitter;
    V2 b = to + n * jitter;

    // 体积光晕（由外到内一层层收窄）
    line(r, a.x, a.y, b.x, b.y, Col(60, 175, 235), 14, 15.0);
    line(r, a.x, a.y, b.x, b.y, Col(85, 195, 242), 24, 9.0);
    line(r, a.x, a.y, b.x, b.y, Col(130, 222, 250), 52, 5.0);
    line(r, a.x, a.y, b.x, b.y, Col(205, 244, 255), 118, 2.6);
    line(r, a.x, a.y, b.x, b.y, C_WHITE, 240, 1.2);

    // 光束两侧的极细回流线，制造"能量束"的收束感
    for (int k = -1; k <= 1; k += 2) {
        V2 off = n * (4.5 * k);
        line(r, a.x + off.x, a.y + off.y, b.x + off.x, b.y + off.y,
             Col(170, 235, 255), 55, 1.0);
    }

    // 枪口闪光 + 三片张开的棱镜爪
    glowDisc(r, from.x, from.y, 18.0, Col(160, 232, 255), 95, 4);
    disc(r, from.x, from.y, 3.2, C_WHITE, 245);
    for (int k = 0; k < 3; ++k) {
        double a0 = std::atan2(dir.y, dir.x) + (k - 1) * 0.55;
        line(r, from.x, from.y,
                from.x + std::cos(a0) * 14.0, from.y + std::sin(a0) * 14.0,
                Col(200, 242, 255), 150, 1.0);
    }

    // 命中点：星芒 + 扩散环 + 溅射
    double spread = std::fmod(frame * 2.4 + phase * 17.0, 26.0);
    ring(r, b.x, b.y, 6.0 + spread, Col(200, 240, 255), (int)(100 * (1.0 - spread / 26.0)), 30, 1.0);
    ring(r, b.x, b.y, 3.0 + spread * 0.55, Col(235, 250, 255), (int)(70 * (1.0 - spread / 26.0)), 24, 1.0);
    starGlint(r, b.x, b.y, 4.0 + 2.0 * power, C_WHITE, 225);
    glowDisc(r, b.x, b.y, 26.0, Col(150, 228, 255), 50, 4);
    for (int k = 0; k < 7; ++k) {
        double a0 = k * (2.0 * PI / 7.0) + 0.4;
        double l = 9.0 + hashRange(k + frame / 3, 2, 13);
        line(r, b.x + std::cos(a0) * 4, b.y + std::sin(a0) * 4,
                b.x + std::cos(a0) * l, b.y + std::sin(a0) * l,
                Col(190, 238, 255), 160, 1.0);
    }
}

// ---------------- 弹幕 ----------------
// 主体弹幕：不规则密度 —— 三簇不同疏密的六边形能量碎片。
static void drawBullets(SDL_Renderer* r, int frame, double intensity) {
    if (intensity <= 0.01) return;
    // 弹幕不是均匀铺满：三簇角度/半径各不相同的六边形碎片 + 两发散弹。
    struct Shot { double ang, rad, size; int seed; };
    Shot shots[15] = {
        {156.0, 218.0, 4.6, 1}, {161.0, 240.0, 3.6, 2}, {150.0, 246.0, 4.0, 3},
        {166.0, 272.0, 3.2, 4}, {154.0, 292.0, 4.8, 5},
        {174.0, 262.0, 3.4, 6}, {171.0, 286.0, 5.6, 7}, {178.0, 314.0, 3.8, 8},
        {181.0, 338.0, 4.4, 9},
        {140.0, 224.0, 3.2, 10}, {137.0, 252.0, 4.2, 11}, {143.0, 282.0, 3.6, 12},
        {133.0, 306.0, 5.0, 13},
        {118.0, 252.0, 6.2, 14}, {198.0, 300.0, 6.6, 15}
    };
    int count = (int)(15.0 * clamp01(intensity) + 0.5);
    for (int i = 0; i < count; ++i) {
        double ang = shots[i].ang * D2R;
        double rr = shots[i].rad + (0.35 + 0.35 * hash01(i * 7 + 2)) * frame;
        double x = MAIN_C.x + std::cos(ang) * rr;
        double y = MAIN_C.y + std::sin(ang) * rr * 0.92;
        if (x < 4 || x > 796 || y < 4 || y > 596) continue;

        double size = shots[i].size;
        int a = 150 + (int)(70 * (0.5 + 0.5 * std::sin(frame * 0.1 + i * 1.7)));
        V2 dir(std::cos(ang), std::sin(ang) * 0.92);

        // 背离盾牌的拖尾（越大的弹拖得越长）
        double trail = 16.0 + size * 3.2;
        line(r, x - dir.x * (trail + size), y - dir.y * (trail + size),
                x - dir.x * (size + 2.0), y - dir.y * (size + 2.0),
                Col(70, 185, 238), a / 5, 1.0);
        line(r, x - dir.x * (trail * 0.55 + size), y - dir.y * (trail * 0.55 + size),
                x - dir.x * (size + 1.0), y - dir.y * (size + 1.0),
                Col(150, 225, 250), a / 3, 1.0);

        // 六边形能量碎片：暗填充 + 双层亮边 + 白核
        std::vector<V2> hx = hexCorners(x, y, size, (i % 2 == 0));
        fillPoly(r, hx, Col(48, 140, 200), 112);
        polyLine(r, hx, Col(185, 238, 255), a, 1.0, true);
        if (size > 4.2) {
            std::vector<V2> hx2 = hexCorners(x, y, size * 0.52, (i % 2 == 0));
            polyLine(r, hx2, Col(155, 222, 250), 120, 1.0, true);
        }
        disc(r, x, y, std::max(0.9, size * 0.20), C_WHITE, 235);
    }
}

// ---------------- 玩家目标提示 ----------------
static void drawPlayerMark(SDL_Renderer* r, V2 p, int frame, bool lockWarn) {
    Col c = lockWarn ? C_RED : Col(120, 215, 245);
    int a = lockWarn ? 80 + (int)(60 * (0.5 + 0.5 * std::sin(frame * 0.8))) : 60;
    reticle(r, p.x, p.y, 13.0, c, a, frame * 0.02, 0.45);
    // 玩家一侧的活动范围暗示：两道极短的箭头
    double d = 20.0 + 2.0 * std::sin(frame * 0.1);
    line(r, p.x - d, p.y - 22.0, p.x - d + 6.0, p.y - 22.0, c, a / 2, 1.0);
    line(r, p.x - d, p.y + 22.0, p.x - d + 6.0, p.y + 22.0, c, a / 2, 1.0);
}

// ============================================================
// 主绘制
// ============================================================
static void drawPrism(DrawCtx& c) {
    SDL_Renderer* r = c.r;
    BlendScope blend(r);

    double mainR   = c.P("mainR",   150);
    double tileR   = c.P("tileR",    21);
    double coreR   = c.P("coreR",    25);
    double escortR = c.P("escortR",  44);
    double orbitR  = c.P("orbitR",  250);
    double bullets = c.P("bullets",   1);
    double glow    = c.P("glow",      1);

    int frame = c.frame;
    bool split = c.S("p2_split");            // 二阶段：二变四的瞬间
    bool ph2   = c.S("p2") || c.S("p2_laser") || split;
    bool scan  = c.S("scan");
    bool lock  = c.S("lock");
    bool laser = c.S("laser") || c.S("p2_laser");

    // ---- 状态参数 ----
    double charge = 0.0;
    int lineAlpha = 0;
    if (scan)  { charge = 0.35; lineAlpha = 48; }
    if (lock)  {
        charge = 0.80 + 0.20 * (0.5 + 0.5 * std::sin(frame * 1.35));
        double blink = 0.5 + 0.5 * std::sin(frame * 1.9);
        lineAlpha = (int)(50 + 120 * blink);
    }
    if (laser) { charge = 1.0; lineAlpha = 0; }

    // ---- 游离盾位置 ----
    // 一阶段：上下对称两枚；二阶段：对角线成对四枚。
    struct Escort { V2 pos; double phase; bool firing; bool scanning; };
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
                e.pos = anchor + tan * (escortR * 0.62 * h);
                e.phase = k * 1.9 + h * 0.7;
                e.firing = false;
                e.scanning = false;
                escorts.push_back(e);
            }
        }
    } else if (!ph2) {
        double base = 55.0 + 13.0 * std::sin(frame * 0.262);
        for (int k = 0; k < 2; ++k) {
            double ang = (k == 0 ? -base : base) * D2R;
            V2 p = ORBIT_C + V2(std::cos(ang), std::sin(ang)) * orbitR;
            Escort e; e.pos = p; e.phase = k * 1.9;
            e.firing = laser; e.scanning = (scan || lock || laser);
            escorts.push_back(e);
        }
    } else {
        // 对角线两对：(-42°,+138°) 与 (+42°,+222°)，各自节奏略不同
        double pairs[2][2] = {{-42.0, 138.0}, {222.0, 42.0}};
        double rhythm[2] = {6.5 * std::sin(frame * 0.262), -6.0 * std::sin(frame * 0.205 + 1.4)};
        for (int pr = 0; pr < 2; ++pr) {
            for (int k = 0; k < 2; ++k) {
                double ang = (pairs[pr][k] + rhythm[pr]) * D2R;
                V2 p = ORBIT_C + V2(std::cos(ang), std::sin(ang)) * orbitR;
                Escort e; e.pos = p; e.phase = pr * 2.7 + k * 1.3;
                e.firing = laser && (pr == 0);
                e.scanning = (pr == 1) ? true : (lock || laser);
                escorts.push_back(e);
            }
        }
    }

    double er = (ph2 && !split) ? escortR * 0.68 : (split ? escortR * 0.66 : escortR);

    // ---- 玩家目标 ----
    V2 target = playerAnchor(frame, laser, nullptr);
    V2 lockA(150.0, 258.0), lockB(150.0, 342.0);

    // ---- 背景层 ----
    drawAmbient(r, frame, glow);

    // ---- 主盾 ----
    drawMainShield(r, frame, mainR, tileR);
    drawMainFrame(r, frame, mainR);

    // 二阶段：主盾背面开始裂开，露出更多核心光
    if (ph2) {
        for (int i = 0; i < 4; ++i) {
            double a = 0.35 + i * 0.72 + frame * 0.0025;
            V2 p0(MAIN_C.x + std::cos(a) * mainR * 0.16, MAIN_C.y + std::sin(a) * mainR * 0.16);
            V2 p1(MAIN_C.x + std::cos(a + 0.32) * mainR * 0.86, MAIN_C.y + std::sin(a + 0.32) * mainR * 0.86);
            std::vector<V2> crack = bezier(p0, lerp(p0, p1, 0.5) + V2(10, -7), p1, 10);
            int ca = 62 + (int)(28 * std::sin(frame * 0.1 + i));
            polyLine(r, crack, Col(255, 246, 228), ca, 1.0, false);
            polyLine(r, crack, Col(255, 255, 255), ca / 2, 2.0, false);
            // 裂缝末端崩出的细小碎屑
            for (int k = 0; k < 3; ++k) {
                double aa = a + 0.6 * (k - 1);
                double l = 6.0 + 5.0 * hash01(i * 11 + k);
                V2 q = p1 + V2(std::cos(aa), std::sin(aa)) * (4.0 + l);
                line(r, p1.x, p1.y, q.x, q.y, Col(220, 245, 255), 80, 1.0);
            }
        }
    }

    // ---- 核心 ----
    drawCore(r, frame, coreR);

    // ---- 游离盾 ----
    for (size_t i = 0; i < escorts.size(); ++i) {
        Escort& e = escorts[i];
        Col lens = C_WHITE;
        int lensA = 230;
        if (e.scanning && (scan || lock)) {
            lens = lock ? mixCol(C_RED, Col(255, 240, 220), 0.5 + 0.5 * std::sin(frame * 1.9))
                        : C_RED;
            lensA = lock ? 240 : 200;
        }
        if (e.firing) { lens = C_WHITE; lensA = 255; }
        drawEscortBody(r, frame, e.pos, er, e.phase, lens, lensA, charge);
        drawChargeRing(r, e.pos, er, e.firing ? 0.0 : charge, frame);
    }

    // ---- 二变四的分裂瞬间：缝、环、碎屑 ----
    if (split) {
        for (size_t i = 0; i < splitAnchors.size(); ++i) {
            V2 A = splitAnchors[i];
            V2 radial = norm(A - ORBIT_C);
            V2 tan = perp(radial);
            double half = escortR * 0.98;
            // 分裂面：沿径向的一道炽白缝，两侧是正在分开的两个小盾
            for (int k = -1; k <= 1; k += 2) {
                line(r, A.x + tan.x * 2.0 * k, A.y + tan.y * 2.0 * k,
                        A.x + tan.x * 2.0 * k + radial.x * half,
                        A.y + tan.y * 2.0 * k + radial.y * half,
                        Col(210, 245, 255), 90, 1.0);
                line(r, A.x + tan.x * 2.0 * k, A.y + tan.y * 2.0 * k,
                        A.x + tan.x * 2.0 * k - radial.x * half,
                        A.y + tan.y * 2.0 * k - radial.y * half,
                        Col(210, 245, 255), 90, 1.0);
            }
            line(r, A.x - radial.x * half, A.y - radial.y * half,
                    A.x + radial.x * half, A.y + radial.y * half, C_WHITE, 210, 2.0);
            // 分裂环 + 闪光
            double rip = std::fmod(frame * 1.6 + i * 7.0, 22.0);
            ring(r, A.x, A.y, er * 0.7 + rip, Col(190, 240, 255),
                 (int)(100 * (1.0 - rip / 22.0)), 32, 1.0);
            starGlint(r, A.x, A.y, 4.0 + 1.5 * std::sin(frame * 0.3), C_WHITE, 230);
            for (int k = 0; k < 7; ++k) {
                double a = hashRange(k + i * 7, 0, 2.0 * PI);
                double d = 12.0 + hashRange(k * 3 + i, 0, 26.0) + rip * 1.2;
                double x = A.x + std::cos(a) * d;
                double y = A.y + std::sin(a) * d;
                std::vector<V2> sh = hexCorners(x, y, 1.4 + 1.2 * hash01(k), (k % 2 == 0));
                polyLine(r, sh, Col(180, 235, 255), 130, 1.0, true);
            }
        }
    }

    // ---- 狙线 / 激光 ----
    for (size_t i = 0; i < escorts.size(); ++i) {
        Escort& e = escorts[i];
        V2 targetPt = (i == 0) ? lockA : lockB;
        if (ph2 && i >= 2) targetPt = (i == 2) ? lockB : lockA;

        if (lineAlpha > 0) {
            V2 tgt = target;
            if (lock) tgt = targetPt;   // 锁定后不再跟随
            drawSniperLine(r, e.pos, tgt, lineAlpha, frame, e.phase, lock);
        }
        if (e.firing) {
            V2 from = e.pos + V2(-er * 0.5, 0);
            drawLaser(r, from, targetPt, frame, e.phase, 1.0);
        }
        if (lock) {
            V2 tgt = targetPt;
            reticle(r, tgt.x, tgt.y, 18.0, C_RED, 110 + (int)(60 * std::sin(frame * 1.9)), 0.0, 0.35);
        }
    }

    // ---- 玩家位置提示 ----
    drawPlayerMark(r, target, frame, lock);

    // ---- 主体弹幕（二阶段数量、频率降低）----
    drawBullets(r, frame, bullets * (ph2 ? 0.55 : 1.0));
}

} // namespace agg_prism

inline void draw_agg_prism(DrawCtx& c) { agg_prism::drawPrism(c); }

inline void register_agg_prism() {
    reg("draft.agg_prism", "Aggregatrix · 方案1 蜂巢棱镜", "draft", "boss")
        .describe("方案 1「蜂巢棱镜」：青白冷光的月井技术风。小型炽白能量核悬在后方，"
                  "正面是一块平顶小六边形密铺而成的尖顶大盾（左侧竖边朝向玩家），"
                  "两个 7 格蜂巢小盾对称环绕；二阶段沿对角分裂成四枚更小的盾。"
                  "状态按钮可看：巡航 / 扫描 / 锁定闪烁 / 激光 / 二阶段四盾 / 二阶段齐射。"
                  "滑块可调主盾半径、蜂巢单元大小、核心大小、游离盾大小与轨道半径。")
        .from("drafts/agg_prism/draw.h（素材工坊草稿，主游戏零改动）")
        .tag("Boss").tag("第二章").tag("美术方案").tag("六边形").tag("方案1")
        .state_("p1",       "一阶段 · 巡航")
        .state_("scan",     "一阶段 · 扫描")
        .state_("lock",     "一阶段 · 锁定闪烁")
        .state_("laser",    "一阶段 · 激光")
        .state_("p2_split", "二阶段 · 分裂瞬间")
        .state_("p2",       "二阶段 · 四盾对角")
        .state_("p2_laser", "二阶段 · 分裂后齐射")
        .param("mainR",   "主盾半径",   110, 170, 150, 1)
        .param("tileR",   "蜂巢单元",    12,  30,  21, 1)
        .param("coreR",   "核心半径",    16,  38,  25, 1)
        .param("escortR", "游离盾半径",  28,  60,  44, 1)
        .param("orbitR",  "环绕轨道半径", 190, 290, 250, 1)
        .param("bullets", "显示弹幕",     0,   1,   1, 1)
        .param("glow",    "环境冷光",     0,   1,   1, 0.05)
        .framesN(24)
        .withScene("ch2.scene.lab")
        .drawFn(draw_agg_prism);
}
