// ============================================================================
// tests/cutscene_fx_preview.cpp — Ch2EndFX 屏幕空间特效的独立视觉验收程序
//
// 用途：在隐藏的 800x600 窗口里合成一张「深空 + 白蓝核心 + 青色飞船 + 碎片」
//       的测试场景，然后逐项调用 ch2/ch2_ending_fx.h 的 API，把 10 张预览
//       帧导出到 /tmp/cutscene_fx_qa/*.bmp（随后可用 sips 转 PNG 人工目检）。
//
// 编译（仓库根目录）：
//   clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
//     tests/cutscene_fx_preview.cpp -o /tmp/fx_preview -L/opt/homebrew/lib -lSDL2
// 运行：
//   /tmp/fx_preview
//   # 生成 /tmp/cutscene_fx_qa/01..10_*.bmp，并打印像素级自检 + 帧耗时
//
// 自检项：
//   A. composeCamera(zoom=1, focus=center, ox=oy=0) 与 blit 逐像素一致（1:1）
//   B. warpLens(strength=0) 与 blit 逐像素一致（全帧拷贝契约）
//   C. 各 API 调用后渲染目标 / draw blend / clip / scale 原样归还
// ============================================================================

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <vector>

#include "../v2.0.0/multiple code files/ch2/ch2_ending_fx.h"

using namespace Ch2EndFX;

static const int W = 800;
static const int H = 600;
static const int WW = 1100;   // 世界纹理比屏幕大，摄像机才能平移/推近
static const int WH = 800;
static const char* OUT_DIR = "/tmp/cutscene_fx_qa";

static int g_checks = 0;
static int g_fails = 0;

static void report(const char* tag, bool ok, const char* detail) {
    ++g_checks;
    if (!ok) ++g_fails;
    printf("  [%s] %-58s %s\n", ok ? "PASS" : "FAIL", tag, detail ? detail : "");
}

// ---------------------------------------------------------------------------
// 测试场景用的小工具（只服务本程序，不属于被验收的库）
// ---------------------------------------------------------------------------
static uint32_t g_rng = 0x12345678u;
static uint32_t rnd() { g_rng = g_rng * 1664525u + 1013904223u; return g_rng; }
static int rndI(int lo, int hi) { return lo + (int)(rnd() % (uint32_t)(hi - lo + 1)); }
static double rnd01() { return (double)(rnd() & 0x00FFFFFFu) / 16777216.0; }

static void fillRect(SDL_Renderer* r, int x, int y, int w, int h,
                     int cr, int cg, int cb, int ca,
                     SDL_BlendMode m = SDL_BLENDMODE_BLEND) {
    SDL_SetRenderDrawBlendMode(r, m);
    SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
    SDL_Rect q = {x, y, w, h};
    SDL_RenderFillRect(r, &q);
}

static void line(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                 int cr, int cg, int cb, int ca,
                 SDL_BlendMode m = SDL_BLENDMODE_BLEND) {
    SDL_SetRenderDrawBlendMode(r, m);
    SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
    SDL_RenderDrawLine(r, (int)std::lround(x0), (int)std::lround(y0),
                          (int)std::lround(x1), (int)std::lround(y1));
}

// 实心圆（扫描线；测试程序专用）
static void disc(SDL_Renderer* r, int cx, int cy, int rad,
                 int cr, int cg, int cb, int ca,
                 SDL_BlendMode m = SDL_BLENDMODE_BLEND) {
    if (rad <= 0) return;
    SDL_SetRenderDrawBlendMode(r, m);
    SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
    for (int y = -rad; y <= rad; ++y) {
        int half = (int)std::lround(std::sqrt((double)(rad * rad - y * y)));
        SDL_RenderDrawLine(r, cx - half, cy + y, cx + half, cy + y);
    }
}

// 圆环（只画环带；测试程序专用）
static void ring(SDL_Renderer* r, int cx, int cy, double rad, double thick,
                 int cr, int cg, int cb, int ca) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
    const int steps = 720;
    for (int i = 0; i < steps; ++i) {
        double a0 = 6.283185307179586 * i / steps;
        double a1 = 6.283185307179586 * (i + 1) / steps;
        SDL_RenderDrawLine(r, (int)std::lround(cx + std::cos(a0) * rad),
                              (int)std::lround(cy + std::sin(a0) * rad),
                              (int)std::lround(cx + std::cos(a1) * rad),
                              (int)std::lround(cy + std::sin(a1) * rad));
        if (thick > 1.2) {
            SDL_RenderDrawLine(r, (int)std::lround(cx + std::cos(a0) * (rad + thick)),
                                  (int)std::lround(cy + std::sin(a0) * (rad + thick)),
                                  (int)std::lround(cx + std::cos(a1) * (rad + thick)),
                                  (int)std::lround(cy + std::sin(a1) * (rad + thick)));
        }
    }
}

// 扫描线多边形填充（凸/简单多边形；测试程序专用）
static void polyFill(SDL_Renderer* r, const SDL_Point* pts, int n,
                     int cr, int cg, int cb, int ca,
                     SDL_BlendMode m = SDL_BLENDMODE_BLEND) {
    if (n < 3) return;
    int minY = pts[0].y, maxY = pts[0].y;
    for (int i = 1; i < n; ++i) {
        minY = std::min(minY, pts[i].y);
        maxY = std::max(maxY, pts[i].y);
    }
    SDL_SetRenderDrawBlendMode(r, m);
    SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ca);
    std::vector<double> xs;
    xs.reserve(16);
    for (int y = minY; y <= maxY; ++y) {
        xs.clear();
        for (int i = 0; i < n; ++i) {
            const SDL_Point& a = pts[i];
            const SDL_Point& b = pts[(i + 1) % n];
            if ((a.y <= y && b.y > y) || (b.y <= y && a.y > y)) {
                xs.push_back((double)a.x + (double)(y - a.y) * (double)(b.x - a.x) / (double)(b.y - a.y));
            }
        }
        std::sort(xs.begin(), xs.end());
        for (size_t k = 0; k + 1 < xs.size(); k += 2) {
            SDL_RenderDrawLine(r, (int)std::lround(xs[k]), y, (int)std::lround(xs[k + 1]), y);
        }
    }
}

// 旋转矩形舱板：暗色填充 + 亮边（测试场景的"几何参照物"）
static void plate(SDL_Renderer* r, int cx, int cy, double ang, int w, int h,
                  int cr, int cg, int cb, int ca) {
    const double ca_ = std::cos(ang), sa_ = std::sin(ang);
    const double lx[4] = {-w * 0.5, w * 0.5, w * 0.5, -w * 0.5};
    const double ly[4] = {-h * 0.5, -h * 0.5, h * 0.5, h * 0.5};
    SDL_Point p[4];
    for (int i = 0; i < 4; ++i) {
        p[i].x = cx + (int)std::lround(lx[i] * ca_ - ly[i] * sa_);
        p[i].y = cy + (int)std::lround(lx[i] * sa_ + ly[i] * ca_);
    }
    polyFill(r, p, 4, cr, cg, cb, ca, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < 4; ++i) {
        int j = (i + 1) % 4;
        line(r, (double)p[i].x, (double)p[i].y, (double)p[j].x, (double)p[j].y,
             std::min(255, cr + 55), std::min(255, cg + 60), std::min(255, cb + 70), 150);
    }
}

// ---------------------------------------------------------------------------
// 合成测试世界（1100x800）
// ---------------------------------------------------------------------------
static void buildWorldScene(SDL_Renderer* r, SDL_Texture* world) {
    SDL_SetRenderTarget(r, world);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 3, 4, 10, 255);
    SDL_RenderClear(r);

    // 1) 银河带：斜穿世界的宽而淡的低频亮度带（给 bloom 提供可溢出的低频）
    for (int i = 0; i < 140; ++i) {
        double t = rnd01();
        double x = t * 1200.0 - 50.0;
        double y = 760.0 - t * 620.0 + (rnd01() - 0.5) * 190.0;
        int cr = 55 + (int)(rnd01() * 60);
        int cg = 65 + (int)(rnd01() * 70);
        int cb = 120 + (int)(rnd01() * 100);
        line(r, x - 130, y - 26, x + 130, y + 26,
             cr, cg, cb, 4 + (int)(rnd01() * 10), SDL_BLENDMODE_ADD);
    }

    // 2) 星云：大面积低 alpha 加性辉光（低频色块，让后处理有东西可"晕"）
    glowDisc(r, 320, 650, 380, 26, 34, 92, 22);
    glowDisc(r, 930, 140, 320, 72, 34, 100, 15);
    glowDisc(r, 120, 150, 240, 14, 62, 84, 14);
    glowDisc(r, 760, 760, 280, 62, 26, 44, 11);
    glowDisc(r, 300, 430, 270, 18, 74, 88, 15);      // 左侧青色星云（04 帧）
    glowDisc(r, 520, 170, 210, 90, 48, 120, 12);
    glowDisc(r, 1000, 660, 250, 30, 40, 120, 13);
    glowDisc(r, 160, 640, 200, 40, 20, 70, 10);

    // 3) 星星：世界范围 ~420 颗（800x600 画面里约 220 颗），冷暖色偏 + 亮星十字芒
    for (int i = 0; i < 420; ++i) {
        int x = rndI(0, WW - 1), y = rndI(0, WH - 1);
        double b = rnd01();
        int alpha = 26 + (int)(b * b * 205);
        int tint = (int)(rnd01() * 5);
        int cr = 210, cg = 216, cb = 255;
        if (tint == 1) { cr = 170; cg = 205; cb = 255; }   // 蓝白
        else if (tint == 2) { cr = 255; cg = 214; cb = 175; } // 暖白
        else if (tint == 3) { cr = 150; cg = 235; cb = 245; } // 青
        else if (tint == 4) { cr = 255; cg = 180; cb = 190; } // 粉
        if (alpha > 175) {
            line(r, x - 6, y, x + 6, y, cr, cg, cb, alpha / 2, SDL_BLENDMODE_ADD);
            line(r, x, y - 5, x, y + 5, cr, cg, cb, alpha / 3, SDL_BLENDMODE_ADD);
            disc(r, x, y, 2, cr, cg, cb, alpha, SDL_BLENDMODE_ADD);
        } else {
            fillRect(r, x, y, 1 + (b > 0.87 ? 1 : 0), 1,
                     cr, cg, cb, alpha, SDL_BLENDMODE_ADD);
        }
    }
    // 3b) 几处小星团，避免星空太"均匀"
    for (int c = 0; c < 5; ++c) {
        int cx = rndI(90, WW - 90), cy = rndI(90, WH - 90);
        for (int i = 0; i < 22; ++i) {
            double a = rnd01() * 6.283185307179586;
            double rr = rnd01() * 48.0;
            int x = (int)(cx + std::cos(a) * rr), y = (int)(cy + std::sin(a) * rr * 0.7);
            fillRect(r, x, y, 1, 1, 215, 225, 255,
                     30 + (int)(rnd01() * 90), SDL_BLENDMODE_ADD);
        }
    }

    // 4) 尘埃 / 速度线：斜向长线，颜色从冷蓝到青紫，给透镜错切提供可读的直线
    for (int i = 0; i < 70; ++i) {
        double x0 = rnd01() * WW, y0 = rnd01() * WH;
        double ang = rnd01() * 6.283185307179586;
        double len = 60.0 + rnd01() * 340.0;
        int kind = (int)(rnd01() * 3);
        int cr = kind == 0 ? 45 : (kind == 1 ? 55 : 100);
        int cg = kind == 0 ? 70 : (kind == 1 ? 150 : 80);
        int cb = kind == 0 ? 120 : (kind == 1 ? 170 : 170);
        line(r, x0, y0, x0 + std::cos(ang) * len, y0 + std::sin(ang) * len,
             cr, cg, cb, 10 + (int)(rnd01() * 34), SDL_BLENDMODE_ADD);
    }

    // 5) 远处行星：橙色大气边缘 + 深蓝暗盘（01/02 帧右下角的地平线）
    glowDisc(r, 900, 600, 180, 255, 116, 44, 46);
    disc(r, 900, 600, 150, 13, 17, 33, 255, SDL_BLENDMODE_NONE);
    disc(r, 900, 600, 150, 13, 17, 33, 255, SDL_BLENDMODE_BLEND);
    ring(r, 900, 600, 152, 2.0, 220, 120, 60, 65);
    ring(r, 900, 600, 157, 1.0, 180, 90, 50, 40);
    disc(r, 1110, 210, 26, 26, 30, 46, 255, SDL_BLENDMODE_NONE);   // 小卫星
    ring(r, 1110, 210, 27, 1.0, 120, 140, 200, 45);

    // 6) 白蓝核心 + 橙色光晕（世界坐标 620,280 —— 03 号预览要把它推到画面正中）
    glowDisc(r, 620, 280, 172, 255, 108, 32, 60);    // 外层橙晕
    glowDisc(r, 620, 280, 106, 255, 146, 58, 92);    // 中层橙金
    glowDisc(r, 620, 280, 58, 190, 214, 255, 150);   // 内层白蓝
    glowDisc(r, 620, 280, 30, 232, 244, 255, 210);   // 核心白
    disc(r, 620, 280, 6, 255, 255, 255, 255, SDL_BLENDMODE_ADD);
    disc(r, 620, 280, 3, 255, 255, 255, 255, SDL_BLENDMODE_ADD);
    ring(r, 620, 280, 38, 1.0, 180, 220, 255, 60);   // 内层蓝白环
    ring(r, 620, 280, 78, 2.0, 255, 150, 70, 92);    // 吸积环
    ring(r, 620, 280, 99, 1.0, 255, 120, 50, 45);
    // 十字星芒
    line(r, 620 - 150, 280, 620 + 150, 280, 130, 180, 255, 34, SDL_BLENDMODE_ADD);
    line(r, 620, 280 - 96, 620, 280 + 96, 130, 180, 255, 22, SDL_BLENDMODE_ADD);
    // 附近几颗加性小光点（碎石 / 余烬）
    for (int i = 0; i < 18; ++i) {
        double ang = rnd01() * 6.283185307179586;
        double rad = 95.0 + rnd01() * 190.0;
        glowDisc(r, (int)(620 + std::cos(ang) * rad), (int)(280 + std::sin(ang) * rad * 0.7),
                 2 + (int)(rnd01() * 5), 255, 150 + (int)(rnd01() * 80), 90,
                 20 + (int)(rnd01() * 50));
    }

    // 7) 青色飞船（世界坐标约 450,520）：船身 / 机翼 / 座舱 / 引擎光
    glowDisc(r, 446, 520, 42, 70, 210, 255, 46);
    SDL_Point hull[5];
    hull[0].x = 492; hull[0].y = 520;   // 机头
    hull[1].x = 468; hull[1].y = 508;
    hull[2].x = 438; hull[2].y = 520;   // 尾部凹口
    hull[3].x = 468; hull[3].y = 532;
    hull[4].x = 480; hull[4].y = 520;
    polyFill(r, hull, 5, 78, 216, 236, 235);
    line(r, 492, 520, 468, 508, 170, 255, 255, 235);
    line(r, 492, 520, 468, 532, 170, 255, 255, 235);
    line(r, 438, 520, 468, 508, 120, 220, 240, 200);
    line(r, 438, 520, 468, 532, 120, 220, 240, 200);
    // 上/下机翼
    SDL_Point wingUp[3];
    wingUp[0].x = 466; wingUp[1].x = 436; wingUp[2].x = 470;
    wingUp[0].y = 510; wingUp[1].y = 496; wingUp[2].y = 506;
    polyFill(r, wingUp, 3, 58, 178, 205, 225);
    SDL_Point wingDn[3];
    wingDn[0].x = 466; wingDn[1].x = 436; wingDn[2].x = 470;
    wingDn[0].y = 530; wingDn[1].y = 544; wingDn[2].y = 534;
    polyFill(r, wingDn, 3, 58, 178, 205, 225);
    // 座舱
    SDL_Point cockpit[3];
    cockpit[0].x = 482; cockpit[1].x = 466; cockpit[2].x = 464;
    cockpit[0].y = 520; cockpit[1].y = 516; cockpit[2].y = 524;
    polyFill(r, cockpit, 3, 190, 250, 255, 170);
    // 引擎尾焰（向左后方拖出的加性光带，暗示运动方向）
    line(r, 438, 520, 400, 512, 90, 210, 255, 40, SDL_BLENDMODE_ADD);
    line(r, 438, 520, 398, 528, 90, 210, 255, 26, SDL_BLENDMODE_ADD);

    // 8) 空间站残骸：暗色长舱 + 两侧太阳能板 + 窗灯（04 帧左侧的视觉锚点）
    {
        SDL_Point hullPts[4];
        hullPts[0].x = 150; hullPts[0].y = 318;
        hullPts[1].x = 286; hullPts[1].y = 304;
        hullPts[2].x = 302; hullPts[2].y = 330;
        hullPts[3].x = 166; hullPts[3].y = 346;
        polyFill(r, hullPts, 4, 24, 30, 46, 255, SDL_BLENDMODE_NONE);
        for (int i = 0; i < 4; ++i) {
            int j = (i + 1) % 4;
            line(r, hullPts[i].x, hullPts[i].y, hullPts[j].x, hullPts[j].y,
                 70, 90, 120, 150);
        }
        plate(r, 112, 330, -0.10, 92, 30, 24, 32, 50, 240);    // 左太阳板
        plate(r, 336, 318, -0.08, 76, 26, 24, 32, 50, 240);    // 右太阳板
        for (int i = 0; i < 9; ++i) {
            fillRect(r, 168 + i * 13, 322 + i, 4, 2, 255, 200, 120, 170, SDL_BLENDMODE_ADD);
        }
        line(r, 210, 318, 206, 286, 90, 110, 140, 120);        // 天线
        fillRect(r, 205, 284, 3, 3, 255, 120, 90, 200, SDL_BLENDMODE_ADD);
    }

    // 9) 舱板 / 碎片 / 残骸（暗色矩形 + 亮边，给后处理提供高频细节）
    plate(r, 170, 140, 0.32, 118, 56, 30, 38, 54, 245);
    plate(r, 250, 470, -0.18, 84, 38, 26, 33, 47, 240);
    plate(r, 336, 686, -0.22, 88, 40, 26, 33, 47, 240);
    plate(r, 760, 650, 0.48, 146, 66, 32, 40, 58, 245);
    plate(r, 770, 180, 0.14, 70, 30, 28, 36, 52, 235);
    plate(r, 1010, 330, 0.10, 104, 50, 28, 36, 52, 235);
    // 舱板窗灯
    for (int i = 0; i < 8; ++i) {
        fillRect(r, 130 + i * 9, 132, 3, 2, 255, 205, 120, 170, SDL_BLENDMODE_ADD);
    }
    // 小矩形碎片（成簇分布，避免均匀噪声感）
    for (int c = 0; c < 5; ++c) {
        int cx = rndI(60, WW - 60), cy = rndI(60, WH - 60);
        for (int i = 0; i < 9; ++i) {
            int x = cx + rndI(-46, 46), y = cy + rndI(-32, 32);
            int sz = 2 + (int)(rnd01() * 6);
            fillRect(r, x, y, sz, sz, 40 + (int)(rnd01() * 45),
                     48 + (int)(rnd01() * 55), 62 + (int)(rnd01() * 65),
                     190 + (int)(rnd01() * 65), SDL_BLENDMODE_BLEND);
        }
    }

    SDL_SetRenderTarget(r, nullptr);
}

// ---------------------------------------------------------------------------
// 渲染目标 / 回读 / 保存
// ---------------------------------------------------------------------------
static SDL_Texture* makeTarget(SDL_Renderer* r, int w, int h) {
    SDL_Texture* t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888,
                                       SDL_TEXTUREACCESS_TARGET, w, h);
    if (!t) {
        fprintf(stderr, "SDL_CreateTexture(target %dx%d) failed: %s\n", w, h, SDL_GetError());
        return nullptr;
    }
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
    return t;
}

static bool readTarget(SDL_Renderer* r, SDL_Texture* t, std::vector<Uint8>& buf) {
    buf.assign((size_t)W * H * 4, 0);
    if (SDL_SetRenderTarget(r, t) != 0) return false;
    return SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_ARGB8888,
                                buf.data(), W * 4) == 0;
}

// 两帧逐像素比较（只比 RGB，比 alpha 无意义）；返回最大差值。
static int compareTargets(SDL_Renderer* r, SDL_Texture* a, SDL_Texture* b) {
    std::vector<Uint8> pa, pb;
    if (!readTarget(r, a, pa) || !readTarget(r, b, pb)) return -1;
    int maxD = 0;
    for (size_t i = 0; i < pa.size(); i += 4) {
        for (int k = 0; k < 3; ++k) {
            int d = std::abs((int)pa[i + k] - (int)pb[i + k]);
            if (d > maxD) maxD = d;
        }
    }
    SDL_SetRenderTarget(r, nullptr);
    return maxD;
}

static void saveShot(int idx, const char* name, SDL_Surface* out) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%02d_%s.bmp", OUT_DIR, idx, name);
    if (!SDL_SaveBMP(out, path)) {
        printf("  saved %s\n", path);
    } else {
        printf("  SAVE FAILED %s : %s\n", path, SDL_GetError());
        ++g_fails;
    }
}

// 把"当前 shot target"回读进 surface 并保存 BMP。
static void flushShot(SDL_Renderer* r, SDL_Texture* shot, int idx, const char* name,
                      SDL_Surface* raw, SDL_Surface* out) {
    (void)raw;
    SDL_SetRenderTarget(r, shot);
    if (SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_ARGB8888,
                             raw->pixels, raw->pitch) != 0) {
        printf("  READBACK FAILED %s : %s\n", name, SDL_GetError());
        ++g_fails;
        SDL_SetRenderTarget(r, nullptr);
        return;
    }
    SDL_ConvertPixels(W, H,
                      SDL_PIXELFORMAT_ARGB8888, raw->pixels, raw->pitch,
                      SDL_PIXELFORMAT_RGB24, out->pixels, out->pitch);
    SDL_SetRenderTarget(r, nullptr);
    saveShot(idx, name, out);
}

// ---------------------------------------------------------------------------
// 状态归还自检：给渲染器设一堆"脏"状态 → 调用 fn → 检查全部还原
// ---------------------------------------------------------------------------
template <class F>
static bool stateRoundTrip(SDL_Renderer* r, const char* tag, F fn) {
    // 先记下"干净"的现场，最后再还原
    SDL_Texture* cleanTarget = SDL_GetRenderTarget(r);
    SDL_BlendMode cleanBlend = SDL_BLENDMODE_BLEND;
    SDL_GetRenderDrawBlendMode(r, &cleanBlend);
    SDL_Rect cleanClip;
    SDL_RenderGetClipRect(r, &cleanClip);
    bool cleanClipOn = (SDL_RenderIsClipEnabled(r) == SDL_TRUE);
    float cleanSx = 1.0f, cleanSy = 1.0f;
    SDL_RenderGetScale(r, &cleanSx, &cleanSy);

    // 故意弄脏：ADD 混合 + 裁剪 + 非 1 缩放；然后记下"调用时应看到的现场"。
    // 契约是"还原成调用时收到的状态"，所以 fn 返回后应仍是这份脏状态。
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    SDL_Rect dirtyClip = {37, 53, 311, 217};
    SDL_RenderSetClipRect(r, &dirtyClip);
    SDL_RenderSetScale(r, 0.87f, 1.13f);

    SDL_Texture* tgt0 = SDL_GetRenderTarget(r);
    SDL_BlendMode blend0 = SDL_BLENDMODE_ADD;
    SDL_GetRenderDrawBlendMode(r, &blend0);
    SDL_Rect clip0 = dirtyClip;
    bool clipOn0 = true;
    float sx0 = 0.87f, sy0 = 1.13f;

    fn();

    SDL_BlendMode blend1 = SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(r, &blend1);
    SDL_Rect clip1;
    SDL_RenderGetClipRect(r, &clip1);
    bool clipOn1 = (SDL_RenderIsClipEnabled(r) == SDL_TRUE);
    float sx1 = 1.0f, sy1 = 1.0f;
    SDL_RenderGetScale(r, &sx1, &sy1);
    SDL_Texture* tgt1 = SDL_GetRenderTarget(r);

    bool ok = (tgt0 == tgt1) && (blend0 == blend1) && (clipOn0 == clipOn1) &&
              (clip0.x == clip1.x && clip0.y == clip1.y &&
               clip0.w == clip1.w && clip0.h == clip1.h) &&
              (std::fabs(sx1 - sx0) < 1e-4f) && (std::fabs(sy1 - sy0) < 1e-4f);
    report(tag, ok, ok ? "" : "renderer state leaked");

    // 还原成进入本函数前的干净状态，继续后面的绘制
    SDL_RenderSetClipRect(r, cleanClipOn ? &cleanClip : nullptr);
    SDL_RenderSetScale(r, cleanSx, cleanSy);
    SDL_SetRenderDrawBlendMode(r, cleanBlend);
    SDL_SetRenderTarget(r, cleanTarget);
    return ok;
}

// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    printf("=== Ch2EndFX cutscene FX preview ===\n");

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 2;
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

    mkdir(OUT_DIR, 0755);

    SDL_Window* win = SDL_CreateWindow("Cutscene FX Preview (hidden)",
                                       SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                       W, H, SDL_WINDOW_HIDDEN);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return 2;
    }
    // 先尝试硬件加速，失败则退回软件渲染
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    const char* mode = "accelerated";
    if (!ren) {
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        mode = "software";
    }
    if (!ren) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        return 2;
    }
    SDL_RendererInfo info;
    printf("video driver: %s | renderer: %s (%s)\n",
           SDL_GetCurrentVideoDriver(), mode,
           SDL_GetRendererInfo(ren, &info) == 0 ? info.name : "?");

    // ---- 纹理：世界 / 8080 场景 / 镜头帧 / 抖动中间帧 / 输出帧 / 比对帧 ----
    SDL_Texture* world = makeTarget(ren, WW, WH);
    SDL_Texture* scene = makeTarget(ren, W, H);
    SDL_Texture* frame = makeTarget(ren, W, H);
    SDL_Texture* frameWarp = makeTarget(ren, W, H);
    SDL_Texture* shot = makeTarget(ren, W, H);
    SDL_Texture* aux = makeTarget(ren, W, H);
    if (!world || !scene || !frame || !frameWarp || !shot || !aux) return 2;

    // ---- 合成测试场景 ----
    buildWorldScene(ren, world);
    // 场景纹理 = 世界在 (0,0) 起的 800x600 1:1 裁剪（核心正好落在 620,280）
    SDL_SetRenderTarget(ren, scene);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    composeCamera(ren, world, WW, WH, 1.0, 400.0, 300.0, 0, 0);
    SDL_SetRenderTarget(ren, nullptr);

    // 镜头帧：推近到 1.35 倍、核心居中 —— 后处理特效都基于这一帧
    SDL_SetRenderTarget(ren, frame);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    composeCamera(ren, world, WW, WH, 1.35, 620.0, 280.0, 0, 0);
    SDL_SetRenderTarget(ren, nullptr);

    // ---- 回读 / BMP 表面 ----
    SDL_Surface* raw = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Surface* out = SDL_CreateRGBSurfaceWithFormat(0, W, H, 24, SDL_PIXELFORMAT_RGB24);
    if (!raw || !out) {
        fprintf(stderr, "surface create failed: %s\n", SDL_GetError());
        return 2;
    }

    // =====================================================================
    // 自检 A：composeCamera zoom=1 与 blit 逐像素一致（严格 1:1）
    // =====================================================================
    printf("\n-- pixel-contract self checks --\n");
    SDL_SetRenderTarget(ren, shot);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    blit(ren, scene);
    SDL_SetRenderTarget(ren, aux);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    composeCamera(ren, scene, W, H, 1.0, 400.0, 300.0, 0, 0);
    {
        int d = compareTargets(ren, shot, aux);
        char detail[96];
        snprintf(detail, sizeof(detail), "max channel diff = %d", d);
        report("composeCamera(zoom=1, center) == 1:1 blit", d == 0, detail);
    }

    // 自检 B：warpLens(strength=0) 与 blit 逐像素一致
    SDL_SetRenderTarget(ren, shot);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    blit(ren, frame);
    SDL_SetRenderTarget(ren, aux);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    warpLens(ren, frame, 400.0, 300.0, 0.0, 0, 0);
    {
        int d = compareTargets(ren, shot, aux);
        char detail[96];
        snprintf(detail, sizeof(detail), "max channel diff = %d", d);
        report("warpLens(strength=0) == full-frame copy", d == 0, detail);
    }

    // 自检 C：状态归还（每一类 API 各测一次）
    SDL_SetRenderTarget(ren, aux);
    stateRoundTrip(ren, "composeCamera restores renderer state", [&] {
        composeCamera(ren, world, WW, WH, 1.35, 620.0, 280.0, 4, -3);
    });
    stateRoundTrip(ren, "blit restores renderer state", [&] { blit(ren, frame, 2, 2); });
    stateRoundTrip(ren, "warpLens restores renderer state", [&] {
        warpLens(ren, frame, 400.0, 300.0, 0.7, 3, -2);
    });
    stateRoundTrip(ren, "bloom restores renderer state", [&] {
        bloom(ren, frame, 45, 180, 200, 255);
    });
    stateRoundTrip(ren, "chromatic restores renderer state", [&] {
        chromatic(ren, frame, 2.0);
    });
    stateRoundTrip(ren, "radialBlur restores renderer state", [&] {
        radialBlur(ren, frame, 400.0, 300.0, 40.0, 7);
    });
    stateRoundTrip(ren, "vignette restores renderer state", [&] {
        vignette(ren, 120, 6, 0, 24);
    });
    stateRoundTrip(ren, "grain restores renderer state", [&] { grain(ren, 42, 40); });
    stateRoundTrip(ren, "letterbox restores renderer state", [&] { letterbox(ren, 46, 235); });
    stateRoundTrip(ren, "streak restores renderer state", [&] {
        streak(ren, 400, 300, 600.0, 5.0, 120, 170, 255, 110);
    });
    stateRoundTrip(ren, "glowDisc restores renderer state", [&] {
        glowDisc(ren, 400, 300, 120, 255, 140, 60, 80);
    });
    SDL_SetRenderTarget(ren, nullptr);

    // =====================================================================
    // 自检 D：摄像机边界夹紧（焦点贴角时改为平移，绝不采样到纹理外）
    // =====================================================================
    SDL_SetRenderTarget(ren, shot);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    blit(ren, scene);
    {
        bool ok = true;
        const double focus[3][2] = {{0.0, 0.0}, {(double)W, (double)H}, {-500.0, -500.0}};
        for (int k = 0; k < 3; ++k) {
            SDL_SetRenderTarget(ren, aux);
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
            SDL_RenderClear(ren);
            composeCamera(ren, scene, W, H, 1.0, focus[k][0], focus[k][1], 0, 0);
            int d = compareTargets(ren, shot, aux);
            if (d != 0) ok = false;
        }
        report("composeCamera clamps crop at texture border", ok, "3 corner/out-of-range foci");
    }

    // =====================================================================
    // 自检 E：grain 确定性（同帧重绘一致；换帧号才变）
    // =====================================================================
    SDL_SetRenderTarget(ren, shot);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    grain(ren, 42, 40);
    SDL_SetRenderTarget(ren, aux);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    grain(ren, 42, 40);
    {
        int same = compareTargets(ren, shot, aux);
        report("grain is deterministic for a given frame", same == 0, "");
    }
    SDL_SetRenderTarget(ren, aux);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    grain(ren, 43, 40);
    {
        int diff = compareTargets(ren, shot, aux);
        report("grain varies with frame number", diff > 0, "");
    }

    // =====================================================================
    // 自检 F：0 强度 / 0 偏移必须是无操作（不画底帧）
    // =====================================================================
    {
        bool ok = true;
        SDL_SetRenderTarget(ren, aux);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        chromatic(ren, frame, 0.0);
        vignette(ren, 0, 255, 0, 0);
        bloom(ren, frame, 0, 255, 255, 255);
        letterbox(ren, 0, 255);
        radialBlur(ren, frame, 400.0, 300.0, 0.0, 7);
        std::vector<Uint8> px;
        if (!readTarget(ren, aux, px)) ok = false;
        for (size_t i = 0; i < px.size(); i += 4) {
            if (px[i] || px[i + 1] || px[i + 2]) { ok = false; break; }
        }
        report("zero-strength calls are no-ops", ok, "chromatic/vignette/bloom/letterbox/radialBlur");
    }

    // =====================================================================
    // 自检 G：invalidate() 后缓存能按原样重建（bloom 输出逐像素一致）
    // =====================================================================
    SDL_SetRenderTarget(ren, shot);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    blit(ren, frame);
    bloom(ren, frame, 45, 180, 200, 255);
    std::vector<Uint8> before;
    readTarget(ren, shot, before);
    invalidate();                       // 释放全部缓存纹理，强制重建
    SDL_SetRenderTarget(ren, aux);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    blit(ren, frame);
    bloom(ren, frame, 45, 180, 200, 255);
    {
        int d = compareTargets(ren, shot, aux);
        report("invalidate() then rebuild is pixel-identical", d == 0, "bloom path");
    }
    SDL_SetRenderTarget(ren, nullptr);

    // =====================================================================
    // 10 张预览帧
    // =====================================================================
    printf("\n-- rendering previews into %s --\n", OUT_DIR);
    auto beginShot = [&]() {
        SDL_SetRenderTarget(ren, shot);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
    };

    // (01) 纯场景
    beginShot();
    blit(ren, scene);
    flushShot(ren, shot, 1, "plain_scene", raw, out);

    // (02) composeCamera zoom 1.0（应与 01 完全一致）
    beginShot();
    composeCamera(ren, scene, W, H, 1.0, 400.0, 300.0, 0, 0);
    flushShot(ren, shot, 2, "camera_zoom1", raw, out);

    // (03) composeCamera zoom 1.35，焦点 = 核心 (620,280)（世界纹理足够大 → 核心居中）
    beginShot();
    composeCamera(ren, world, WW, WH, 1.35, 620.0, 280.0, 0, 0);
    flushShot(ren, shot, 3, "camera_zoom135_core", raw, out);

    // (04) composeCamera zoom 1.6，偏中心焦点（看飞船与行星边缘）
    beginShot();
    composeCamera(ren, world, WW, WH, 1.6, 300.0, 430.0, 0, 0);
    flushShot(ren, shot, 4, "camera_zoom160_offcenter", raw, out);

    // (05) 引力透镜 0.8（带轻微震动）
    beginShot();
    warpLens(ren, frame, 400.0, 300.0, 0.8, 8, -4);
    flushShot(ren, shot, 5, "warplens_080", raw, out);

    // (06) bloom 45
    beginShot();
    blit(ren, frame);
    bloom(ren, frame, 45, 180, 200, 255);
    flushShot(ren, shot, 6, "bloom_045", raw, out);

    // (07) warp + bloom + chromatic
    SDL_SetRenderTarget(ren, frameWarp);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    warpLens(ren, frame, 400.0, 300.0, 0.45, 3, -2);
    beginShot();
    blit(ren, frameWarp);
    bloom(ren, frameWarp, 38, 160, 200, 255);
    chromatic(ren, frameWarp, 2.0);
    flushShot(ren, shot, 7, "warp_bloom_chromatic", raw, out);

    // (08) vignette + letterbox + grain
    beginShot();
    blit(ren, frame);
    vignette(ren, 120, 6, 0, 24);
    letterbox(ren, 46, 235);
    grain(ren, 42, 34);
    flushShot(ren, shot, 8, "vignette_letterbox_grain", raw, out);

    // (09) radialBlur（先画底帧）
    beginShot();
    blit(ren, frame);
    radialBlur(ren, frame, 400.0, 300.0, 46.0, 7);
    flushShot(ren, shot, 9, "radialblur", raw, out);

    // (10) streak + glowDisc
    beginShot();
    blit(ren, frame);
    streak(ren, 400, 300, 620.0, 5.0, 120, 170, 255, 110);
    glowDisc(ren, 400, 300, 120, 255, 140, 60, 70);
    glowDisc(ren, 400, 300, 40, 200, 230, 255, 110);
    flushShot(ren, shot, 10, "streak_glowdisc", raw, out);

    // =====================================================================
    // 帧耗时参考（镜头帧 → warp + bloom + chromatic + vignette + grain）
    // =====================================================================
    printf("\n-- frame cost (warp+bloom+chromatic+vignette+grain) --\n");
    {
        const int ITER = 60;
        Uint32 t0 = SDL_GetTicks();
        for (int i = 0; i < ITER; ++i) {
            SDL_SetRenderTarget(ren, shot);
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
            SDL_RenderClear(ren);
            warpLens(ren, frame, 400.0, 300.0, 0.6, 0, 0);
            bloom(ren, shot, 40, 180, 200, 255);
            chromatic(ren, shot, 1.5);
            vignette(ren, 100, 6, 0, 24);
            grain(ren, i, 34);
            SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, raw->pixels, raw->pitch);
        }
        Uint32 t1 = SDL_GetTicks();
        double ms = (double)(t1 - t0) / (double)ITER;
        printf("  avg %.2f ms/frame (includes readback; 60 fps budget = 16.7 ms)\n", ms);
        SDL_SetRenderTarget(ren, nullptr);
    }

    // =====================================================================
    // 清理
    // =====================================================================
    SDL_FreeSurface(raw);
    SDL_FreeSurface(out);
    SDL_SetRenderTarget(ren, nullptr);
    invalidate();                     // 先释放缓存纹理（渲染器仍有效）
    SDL_DestroyTexture(world);
    SDL_DestroyTexture(scene);
    SDL_DestroyTexture(frame);
    SDL_DestroyTexture(frameWarp);
    SDL_DestroyTexture(shot);
    SDL_DestroyTexture(aux);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();

    printf("\n=== done: %d checks, %d failed ===\n", g_checks, g_fails);
    return g_fails == 0 ? 0 : 1;
}
