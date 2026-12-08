#pragma once

#include "../constants.h"
#include "../renderer.h"
#include <algorithm>
#include <cmath>

// ============== Ch2LabScene (central research lab — full-screen spherical hall) ==============
// v1.2.30：把研究室扩展成"全屏大房间"——整个 800x600 画布都是球形大厅的内部：
//   · 上方是巨大的环形观景穹顶（原有球形风格的延续，半径 350，穹顶顶到屏幕上缘）
//   · 下方是带透视椭圆环的环形地板，房间中心放暗夜精灵原型机
//   · 左右墙边各有一道大型气闸门框（左=玩家飞入的入口；右=Aggregatrix 封死的出口）
//   · 中央基座 / 全息光柱 / 通电动画沿用旧逻辑，仍全部由已入档 timer 推导
// 进入时按 timer 做一次"通电"：墙灯逐段亮起、全息环展开，正好覆盖转场飞入。
class Ch2LabScene {
public:
    double cx, cy;          // 穹顶圆心 / 房间中心（cy 同时是地板地平线）
    double radius;          // 观景穹顶半径
    int timer;

    // NightElf 停放点：大厅正中央
    static const int PARK_X = 400;
    static const int PARK_Y = 300;

    Ch2LabScene() { reset(); }

    void reset() {
        cx = PARK_X; cy = 330.0; radius = 350.0; timer = 0;
    }
    void update() { timer++; }

    // 存档：房间几何 + 通电计时（几何随版本变化，由 reset/读档恢复）
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(cx); ar.ioNum(cy); ar.ioNum(radius); ar.ioNum(timer);
    }

    void draw(SDL_Renderer* r) const {
        SDL_BlendMode prev;
        SDL_GetRenderDrawBlendMode(r, &prev);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

        drawWallBase(r);
        drawWindowDome(r);
        drawWallStructure(r);
        drawFloor(r);
        drawPedestal(r);
        drawHolo(r);
        drawAmbience(r);

        SDL_SetRenderDrawBlendMode(r, prev);
    }

private:
    // ---------------- small helpers ----------------
    static double clamp01(double v) { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); }
    static unsigned hashU(unsigned x) {
        x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
        return x;
    }
    static double hash01(int x) { return (hashU((unsigned)x) % 4096) / 4096.0; }
    static void fill(SDL_Renderer* r, int x, int y, int w, int h,
                     int cr, int cg, int cb, int ca = 255) {
        if (w <= 0 || h <= 0) return;
        SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
        SDL_Rect rr = {x, y, w, h};
        SDL_RenderFillRect(r, &rr);
    }
    static void line(SDL_Renderer* r, int x0, int y0, int x1, int y1,
                     int cr, int cg, int cb, int ca = 255) {
        SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
        SDL_RenderDrawLine(r, x0, y0, x1, y1);
    }
    static void box(SDL_Renderer* r, int x, int y, int w, int h,
                    int cr, int cg, int cb, int ca = 255) {
        SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
        SDL_Rect rr = {x, y, w, h};
        SDL_RenderDrawRect(r, &rr);
    }
    static void arc(SDL_Renderer* r, double x, double y, double rad,
                    double a0, double a1, int cr, int cg, int cb, int ca) {
        int steps = (int)(std::fabs(a1 - a0) * rad / 3.0);
        if (steps < 3) steps = 3;
        if (steps > 160) steps = 160;
        int px = (int)(x + rad * std::cos(a0));
        int py = (int)(y + rad * std::sin(a0));
        for (int i = 1; i <= steps; ++i) {
            double a = a0 + (a1 - a0) * i / steps;
            int nx = (int)(x + rad * std::cos(a));
            int ny = (int)(y + rad * std::sin(a));
            line(r, px, py, nx, ny, cr, cg, cb, ca);
            px = nx; py = ny;
        }
    }
    static void ellipseArc(SDL_Renderer* r, double x, double y, double rx, double ry,
                           double a0, double a1, int cr, int cg, int cb, int ca) {
        int steps = (int)(std::fabs(a1 - a0) * std::max(rx, ry) / 3.0);
        if (steps < 3) steps = 3;
        if (steps > 160) steps = 160;
        int px = (int)(x + rx * std::cos(a0));
        int py = (int)(y + ry * std::sin(a0));
        for (int i = 1; i <= steps; ++i) {
            double a = a0 + (a1 - a0) * i / steps;
            int nx = (int)(x + rx * std::cos(a));
            int ny = (int)(y + ry * std::sin(a));
            line(r, px, py, nx, ny, cr, cg, cb, ca);
            px = nx; py = ny;
        }
    }
    static void ellipse(SDL_Renderer* r, double x, double y, double rx, double ry,
                        int cr, int cg, int cb, int ca) {
        const int SEG = 56;
        int px = (int)(x + rx), py = (int)y;
        for (int i = 1; i <= SEG; ++i) {
            double a = 2.0 * M_PI * i / SEG;
            int nx = (int)(x + rx * std::cos(a));
            int ny = (int)(y + ry * std::sin(a));
            line(r, px, py, nx, ny, cr, cg, cb, ca);
            px = nx; py = ny;
        }
    }
    static void fillEllipse(SDL_Renderer* r, double x, double y, double rx, double ry,
                            int cr, int cg, int cb, int ca) {
        int y0 = (int)(y - ry), y1 = (int)(y + ry);
        for (int yy = y0; yy <= y1; ++yy) {
            double dy = (yy - y) / ry;
            if (std::fabs(dy) > 1.0) continue;
            double hw = rx * std::sqrt(1.0 - dy * dy);
            fill(r, (int)(x - hw), yy, (int)(hw * 2), 1, cr, cg, cb, ca);
        }
    }
    static void fillCircle(SDL_Renderer* r, double x, double y, double rad,
                           int cr, int cg, int cb, int ca) {
        for (int yy = (int)(y - rad); yy <= (int)(y + rad); ++yy) {
            double dy = yy - y;
            double hw2 = rad * rad - dy * dy;
            if (hw2 <= 0) continue;
            double hw = std::sqrt(hw2);
            fill(r, (int)(x - hw), yy, (int)(hw * 2), 1, cr, cg, cb, ca);
        }
    }

    // ---------------- 全屏墙体底色 ----------------
    void drawWallBase(SDL_Renderer* r) const {
        // 整个画面都是球形大厅内部：上部墙面、下部地板，中间没有黑边。
        for (int y = 0; y < WIN_HEIGHT; y += 2) {
            double t = (double)y / WIN_HEIGHT;
            int rr = 8 + (int)(6.0 * (1.0 - t));
            int gg = 10 + (int)(8.0 * (1.0 - t));
            int bb = 15 + (int)(12.0 * (1.0 - t));
            fill(r, 0, y, WIN_WIDTH, 2, rr, gg, bb, 255);
        }
        // 球形大厅的远处壳体：从中心放射出去的极淡结构线，铺满角落。
        for (int i = 0; i < 26; ++i) {
            double a = 2.0 * M_PI * i / 26.0 + 0.08;
            int x0 = (int)(cx + std::cos(a) * 380.0);
            int y0 = (int)(cy + std::sin(a) * 380.0);
            int x1 = (int)(cx + std::cos(a) * 760.0);
            int y1 = (int)(cy + std::sin(a) * 760.0);
            line(r, x0, y0, x1, y1, 20, 25, 34, 42);
        }
        // 全屏的冷色暗角，让巨大球厅有包裹感。
        for (int k = 0; k < 26; ++k) {
            int a = (int)(14.0 * (1.0 - k / 26.0));
            if (a <= 0) continue;
            box(r, k * 2, k, WIN_WIDTH - k * 4, WIN_HEIGHT - k * 2, 4, 6, 10, a);
        }
    }

    // ---------------- 巨型环形观景穹顶 ----------------
    void drawWindowDome(SDL_Renderer* r) const {
        const double wx = cx, wy = cy - 10.0, wr = radius;

        // 玻璃底色：整个穹顶（下半圆会被地板盖住）
        fillCircle(r, wx, wy, wr, 4, 6, 11, 255);
        // 玻璃内侧的暗角渐变
        for (int k = 0; k < 10; ++k) {
            double rr = wr - k * 16.0;
            if (rr <= 0) break;
            arc(r, wx, wy, rr, M_PI, 2.0 * M_PI, 14, 22, 36, 16);
        }
        // 星空：只在地平线以上
        for (int i = 0; i < 190; ++i) {
            double sx = wx - wr + hash01(i * 3 + 1) * 2.0 * wr;
            double sy = wy - wr + hash01(i * 7 + 5) * 2.0 * wr;
            double dx = sx - wx, dy = sy - wy;
            if (dx * dx + dy * dy > (wr - 10) * (wr - 10)) continue;
            if (sy > cy - 8) continue;
            double tw = 0.30 + 0.70 * std::fabs(std::sin(timer * 0.015 + i * 0.9));
            int b = (int)(85 + 160 * tw);
            if (b > 255) b = 255;
            fill(r, (int)sx, (int)sy, 1, 1, b, b, b, 255);
            if (i % 29 == 0) {
                line(r, (int)sx - 3, (int)sy, (int)sx + 3, (int)sy, b, b, b, 255);
                line(r, (int)sx, (int)sy - 3, (int)sx, (int)sy + 3, b, b, b, 255);
            }
        }
        // 穹顶外的行星边缘（从左侧窗口外掠过）
        arc(r, cx - 210, cy + 300, 410, -M_PI * 0.80, -M_PI * 0.36, 78, 120, 166, 95);
        arc(r, cx - 210, cy + 302, 411, -M_PI * 0.78, -M_PI * 0.38, 132, 180, 224, 78);
        for (int k = 1; k <= 4; ++k)
            arc(r, cx - 210, cy + 300 + k * 6, 398 - k * 16,
                -M_PI * 0.76, -M_PI * 0.40, 96, 138, 180, 36);

        // 穹顶外框：三重环 + 分段状态灯
        const double frameAng0 = M_PI, frameAng1 = 2.0 * M_PI;
        arc(r, wx, wy, wr + 3, frameAng0, frameAng1, 150, 176, 205, 120);
        arc(r, wx, wy, wr - 1, frameAng0, frameAng1, 86, 102, 126, 190);
        arc(r, wx, wy, wr - 7, frameAng0, frameAng1, 40, 50, 68, 210);

        // 放射状窗棂（从内环伸到外框）
        for (int i = 0; i <= 14; ++i) {
            double a = M_PI + M_PI * i / 14.0;
            int x0 = (int)(wx + std::cos(a) * 118);
            int y0 = (int)(wy + std::sin(a) * 118);
            int x1 = (int)(wx + std::cos(a) * (wr - 9));
            int y1 = (int)(wy + std::sin(a) * (wr - 9));
            line(r, x0, y0, x1, y1, 92, 108, 134, 86);
            line(r, x0 + 1, y0 + 1, x1 + 1, y1 + 1, 52, 64, 82, 70);
            // 窗棂中段螺栓
            int mx = (int)(wx + std::cos(a) * (wr * 0.60));
            int my = (int)(wy + std::sin(a) * (wr * 0.60));
            fill(r, mx - 1, my - 1, 3, 3, 132, 150, 176, 120);
        }
        // 内环 + 中心毂
        arc(r, wx, wy, 118, frameAng0, frameAng1, 110, 128, 156, 120);
        arc(r, wx, wy, 111, frameAng0, frameAng1, 54, 66, 84, 130);
        for (int i = 0; i <= 14; ++i) {
            double a = M_PI + M_PI * i / 14.0;
            int x = (int)(wx + std::cos(a) * 118);
            int y = (int)(wy + std::sin(a) * 118);
            fill(r, x - 1, y - 1, 3, 3, 120, 224, 240, 120);
        }
        // 环形窗框状态灯：随 timer 逐段亮起
        int lit = std::min(28, timer / 3 + 1);
        for (int i = 0; i < 28; ++i) {
            if (i >= lit) continue;
            double a = M_PI + M_PI * (i + 0.5) / 28.0;
            int x = (int)(wx + std::cos(a) * (wr + 7));
            int y = (int)(wy + std::sin(a) * (wr + 7));
            if (y > cy - 4) continue;
            fill(r, x - 1, y - 1, 3, 3, 110, 225, 255, 190);
            fill(r, x - 3, y - 3, 7, 7, 90, 190, 230, 24);
        }
        // 顶部吊灯
        fill(r, (int)cx - 3, 0, 6, 20, 38, 46, 60, 255);
        fill(r, (int)cx - 16, 18, 32, 7, 40, 47, 60, 255);
        box(r, (int)cx - 16, 18, 32, 7, 130, 146, 172, 190);
        double boot = clamp01(timer / 42.0);
        fill(r, (int)cx - 9, 25, 18, 4, 170, 232, 252, (int)(180 * boot));
        fill(r, (int)cx - 4, 25, 8, 3, 255, 255, 255, (int)(230 * boot));
    }

    // ---------------- 球厅墙面结构（穹顶之外的壳体） ----------------
    void drawWallStructure(SDL_Renderer* r) const {
        double boot = clamp01(timer / 42.0);
        const double wx = cx, wy = cy - 10.0;
        // 穹顶外侧的几层壳体弧线（大部分在屏幕外，只在角落/上缘可见）
        arc(r, wx, wy, radius + 20, M_PI, 2.0 * M_PI, 84, 98, 122, 70);
        arc(r, wx, wy, radius + 54, M_PI, 2.0 * M_PI, 60, 72, 92, 54);
        arc(r, wx, wy, radius + 104, M_PI, 2.0 * M_PI, 38, 46, 60, 46);
        // 壳体放射肋
        for (int i = 0; i <= 10; ++i) {
            double a = M_PI + M_PI * i / 10.0;
            int x0 = (int)(wx + std::cos(a) * (radius + 6));
            int y0 = (int)(wy + std::sin(a) * (radius + 6));
            int x1 = (int)(wx + std::cos(a) * 700.0);
            int y1 = (int)(wy + std::sin(a) * 700.0);
            line(r, x0, y0, x1, y1, 66, 80, 102, 46);
            line(r, x0 + 1, y0 + 1, x1 + 1, y1 + 1, 34, 42, 56, 46);
        }
        // 左右两侧的墙面竖梁 / 灯带（让"全屏"仍有球形房间的边界）
        for (int side = 0; side < 2; ++side) {
            int baseX = side ? WIN_WIDTH - 34 : 20;
            for (int k = 0; k < 3; ++k) {
                int x = baseX + (side ? -k * 10 : k * 10);
                line(r, x, 0, x, WIN_HEIGHT, 24, 30, 40, 120);
                line(r, x + 1, 0, x + 1, WIN_HEIGHT, 10, 13, 18, 140);
            }
            for (int k = 0; k < 9; ++k) {
                int y = 40 + k * 64;
                if (k >= (int)(9 * boot)) continue;
                int x = baseX + (side ? -4 : 4);
                fill(r, x - 1, y - 1, 3, 3, 110, 224, 255, 150);
                fill(r, x - 3, y - 3, 7, 7, 80, 190, 230, 22);
            }
        }
        // 墙脚/墙顶的结构环，让球厅有"上下方向"
        for (int k = 0; k < 3; ++k) {
            int y = 18 + k * 9;
            line(r, 0, y, WIN_WIDTH, y, 22, 28, 38, 120 - k * 26);
        }
    }

    // ---------------- 全屏地板（透视圆环） ----------------
    void drawFloor(SDL_Renderer* r) const {
        const int horizon = (int)cy;
        // 地板底色渐变
        for (int y = horizon; y < WIN_HEIGHT; y += 2) {
            double t = (double)(y - horizon) / (WIN_HEIGHT - horizon);
            int shade = 12 + (int)(18.0 * t);
            fill(r, 0, y, WIN_WIDTH, 2, shade, shade + 3, shade + 10, 255);
        }
        // 地平线 / 墙脚
        line(r, 0, horizon, WIN_WIDTH, horizon, 120, 140, 168, 150);
        line(r, 0, horizon + 1, WIN_WIDTH, horizon + 1, 46, 54, 68, 190);
        line(r, 0, horizon - 1, WIN_WIDTH, horizon - 1, 20, 26, 36, 160);

        // 透视椭圆环（越往外越扁、越淡）
        static const double RING[7] = {70, 138, 214, 300, 400, 512, 640};
        for (int k = 0; k < 7; ++k) {
            double rx = RING[k];
            double ry = rx * 0.145;
            ellipseArc(r, cx, cy, rx, ry, 0.0, M_PI, 92, 116, 144, 120 - k * 12);
            ellipseArc(r, cx, cy, rx, ry * 1.01, 0.0, M_PI, 150, 182, 212, 44 - k * 4);
        }
        // 放射状地板缝（透视向地平线中心收束）
        for (int i = -8; i <= 8; ++i) {
            int xTop = (int)(cx + i * 26);
            int xBot = (int)(cx + i * 108);
            line(r, xTop, horizon + 4, xBot, WIN_HEIGHT, 74, 90, 114, 52);
        }
        // 中心圆台（基座下方）
        fillEllipse(r, cx, cy + 96, 210, 34, 20, 24, 33, 255);
        ellipse(r, cx, cy + 96, 210, 34, 96, 112, 136, 170);
        ellipse(r, cx, cy + 96, 168, 27, 60, 72, 92, 150);
        // 外沿灯带 / 警示刻度
        for (int i = 0; i < 36; ++i) {
            double a = M_PI * i / 36.0 + 0.02;
            double a1 = a + 0.028;
            arc(r, cx, cy, 470, a, a1, 100, 216, 244, 90);
        }
        // 窗光落在地板上的冷色反光
        for (int k = 0; k < 8; ++k)
            fill(r, (int)cx - 120 + k * 6, horizon + 14, 240 - k * 12, 6,
                 80, 140, 175, 12);
        // 从中心向外扩散的脉冲环
        int ph = timer % 110;
        double pulseRx = 40.0 + ph * 4.6;
        if (pulseRx < 620) {
            int a = (int)(80 * (1.0 - ph / 110.0));
            ellipseArc(r, cx, cy, pulseRx, pulseRx * 0.145, 0.0, M_PI, 110, 226, 255, a);
        }
        // 地面雷达扫线
        double sa = M_PI * 0.5 + std::sin(timer * 0.008) * 0.95;
        line(r, (int)cx, horizon,
             (int)(cx + std::cos(sa) * 560),
             (int)(cy + std::sin(sa) * 560 * 0.145),
             100, 200, 230, 30);
        // 地平线附近的前景压暗，强化进深
        for (int k = 0; k < 8; ++k)
            fill(r, 0, WIN_HEIGHT - 6 - k * 3, WIN_WIDTH, 2, 2, 3, 5, 16 - k);
    }

    // ---------------- 中央基座（房间正中） ----------------
    void drawPedestal(SDL_Renderer* r) const {
        double boot = clamp01(timer / 38.0);
        const int bx = (int)cx;

        // 地面基座光晕
        ellipse(r, bx, cy + 96, 150, 30, 80, 200, 225, (int)(42 * boot));
        ellipse(r, bx, cy + 96, 128, 24, 110, 230, 250, (int)(28 * boot));

        // 底座下沿
        fillEllipse(r, bx, cy + 104, 152, 28, 24, 29, 38, 255);
        ellipse(r, bx, cy + 104, 152, 28, 96, 110, 134, 190);
        // 底座圆柱
        fill(r, bx - 126, cy + 74, 252, 30, 30, 36, 47, 255);
        line(r, bx - 126, cy + 74, bx - 126, cy + 104, 116, 132, 160, 170);
        line(r, bx + 126, cy + 74, bx + 126, cy + 104, 116, 132, 160, 170);
        // 上平台
        fillEllipse(r, bx, cy + 74, 138, 26, 38, 45, 58, 255);
        ellipse(r, bx, cy + 74, 138, 26, 146, 164, 192, 210);
        ellipse(r, bx, cy + 72, 104, 19, 96, 224, 255, (int)(78 * boot));
        // 中央立柱
        fill(r, bx - 34, cy + 30, 68, 44, 33, 39, 51, 255);
        line(r, bx - 34, cy + 30, bx - 26, cy + 74, 116, 132, 160, 160);
        line(r, bx + 34, cy + 30, bx + 26, cy + 74, 116, 132, 160, 160);
        // 悬浮光环平台（飞机停在它上方）
        fillEllipse(r, bx, cy + 30, 88, 17, 42, 49, 64, 255);
        ellipse(r, bx, cy + 30, 88, 17, 170, 190, 220, 190);
        ellipse(r, bx, cy + 28, 62, 12, 120, 235, 255, (int)(88 * boot));
        // 基座侧面状态灯
        for (int k = 0; k < 8; ++k) {
            double a = M_PI * (0.12 + 0.76 * k / 7.0);
            int x = (int)(bx + std::cos(a) * 122);
            int y = (int)(cy + 74 + std::sin(a) * 19);
            bool on = timer > 8 + k * 3;
            fill(r, x - 1, y - 1, 3, 3, on ? 120 : 60, on ? 230 : 70, on ? 255 : 80,
                 on ? 190 : 120);
        }
        // 基座到地面的导管
        for (int k = -3; k <= 3; ++k) {
            int x = bx + k * 36;
            line(r, x, cy + 102, x + k * 4, cy + 146, 62, 74, 92, 90);
        }
    }

    // ---------------- 全息环 / 光柱 ----------------
    void drawHolo(SDL_Renderer* r) const {
        double holo = clamp01((timer - 20) / 34.0);
        if (holo <= 0.01) return;
        const int bx = (int)cx;
        // 从顶部吊灯到机体的光柱
        for (int k = 1; k <= 7; ++k) {
            double t = k / 8.0;
            int hw = (int)(18 + t * 58);
            int y = (int)(34 + (PARK_Y - 34) * t);
            line(r, bx - hw, y, bx + hw, y, 130, 205, 235, (int)(15 * holo));
        }
        line(r, bx - 16, 34, bx - 74, PARK_Y - 4, 120, 205, 235, (int)(38 * holo));
        line(r, bx + 16, 34, bx + 74, PARK_Y - 4, 120, 205, 235, (int)(38 * holo));
        line(r, bx, 32, bx, PARK_Y - 8, 170, 235, 255, (int)(70 * holo));

        // 环绕原型机的三层全息环
        for (int k = 0; k < 3; ++k) {
            double phase = timer * 0.018 + k * 2.1;
            double rx = 84.0 + k * 24.0;
            double ry = 17.0 + k * 5.0 + std::sin(phase) * 2.5;
            double oy = std::sin(phase * 0.8) * 6.0;
            int a = (int)((62 + k * 16) * holo);
            ellipse(r, bx, PARK_Y + 14 + oy, rx, ry, 100, 225, 255, a);
            double ga = phase * 1.6;
            int gx = (int)(bx + std::cos(ga) * rx);
            int gy = (int)(PARK_Y + 14 + oy + std::sin(ga) * ry);
            fill(r, gx - 1, gy - 1, 3, 3, 190, 250, 255, (int)(180 * holo));
        }
        // 扫描弧
        double sa = timer * 0.03;
        arc(r, bx, PARK_Y + 14, 108, sa, sa + 1.0, 120, 255, 200, (int)(64 * holo));
        // 基座到机体的连接光
        line(r, bx, cy + 18, bx, PARK_Y + 24, 140, 245, 220, (int)(88 * holo));
        fill(r, bx - 3, cy + 16, 6, 4, 190, 255, 235, (int)(150 * holo));
    }

    // ---------------- 浮动尘埃 / 扫描余波 ----------------
    void drawAmbience(SDL_Renderer* r) const {
        double holo = clamp01((timer - 16) / 36.0);
        // 光柱里的尘埃
        for (int i = 0; i < 34; ++i) {
            double t = std::fmod(timer * 0.004 + hash01(i * 11 + 3), 1.0);
            int y = (int)(40 + t * 250);
            int hw = (int)(10 + t * 66);
            int x = (int)(cx - hw + hash01(i * 17 + 9) * hw * 2);
            int a = (int)((18 + 40 * hash01(i * 23 + 5)) * holo);
            fill(r, x, y, 1, 1, 190, 235, 255, a);
        }
        // 穹顶边缘偶尔的冷光脉冲
        double pulse = std::fabs(std::sin(timer * 0.012));
        if (pulse > 0.85) {
            for (int k = 0; k < 4; ++k)
                arc(r, cx, cy - 10, radius - 16 - k * 5,
                    -M_PI * 0.86, -M_PI * 0.14, 120, 210, 240,
                    (int)((pulse - 0.85) * 200));
        }
        // 地板上的几粒飘散冷光
        for (int i = 0; i < 14; ++i) {
            double t = std::fmod(timer * 0.003 + hash01(i * 31 + 7), 1.0);
            int x = (int)(cx - 300 + hash01(i * 13 + 5) * 600);
            int y = (int)(cy + 30 + t * 200);
            fill(r, x, y, 1, 1, 120, 200, 230, (int)(22 + 26 * hash01(i * 3 + 2)));
        }
    }
};
