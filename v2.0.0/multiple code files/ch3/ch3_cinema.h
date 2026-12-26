#pragma once
// ============================================================================
// ch3_cinema.h — Chapter 3 "THE GLASS PALACE / 镜宫" · 2F 电影化呈现
//
//   2F THE LOOKING-GLASS（Boss 房）：镜之布莱萨（Mirror Bryssa）战 + 战后过场。
//   本文件只读 ch3::Ch3View / Ch3BossState / Ch3CutsceneState；不改任何状态、
//   不用 rand()、不分配每帧资源；所有动画由计数器 + animTimer 确定性推导。
//
//   ── 公开 API（由 Ch3GlassPalace::draw 按 phase 调用）──────────────────────
//   void ch3cinema::drawBossScene(SDL_Renderer*, const Font&, const ch3::Ch3View&);
//        PH_BOSS / PH_DYING：2F 黑玻璃大厅 + 大镜 + 镜之布莱萨 + 镜像分身
//        + 弹幕/扫射激光 + 玩家(ch3paint::drawBryssa) + 锁定/棱镜炮
//        + Boss 血条(3 段/相位 pips/相位名) + 基础 HUD + 登场/转阶段/僵直/消散。
//   void ch3cinema::drawCutscene(SDL_Renderer*, const Font&, const ch3::Ch3View&);
//        PH_ENDING：19.0s（1140 帧）电影化过场；黑边、推拉镜、镜面清亮→白线→
//        驾驶舱/玛莎→手穿镜→布莱萨伸手→镜面合拢/碎裂→白场→余晖→黑场；
//        字幕读取 v.cutsceneSpeaker / cutsceneText / cutsceneChars。
//   void ch3cinema::drawFinished(SDL_Renderer*, const ch3::Ch3View&);
//        PH_FINISHED：黑场保持（供 Game 叠星野 + 收尾旁白）。
//
//   ── 状态映射（lead 在 ch3_glass_palace_boss.inc 驱动）──────────────────────
//   boss.state 0 休眠(镜中倒影) / 1 登场(25f×4 步：涟漪→手贴镜→半身出镜→步出+睁眼
//   +名号) / 2 战斗(attackPattern 0 镜弹扇 1 镜片环 2 激光 warn+active 3 影步；
//   untargetable>0=潜镜暗影水洼) / 3 转阶段(84f；phase 已 +1 → "II - ECHO"/"III - SHADOW")
//   / 4 僵直(24f) / 5 消散(PH_DYING 120f)。laserAngle 为屏幕 atan2 度，原点 boss.x,boss.y。
//   clones：全部可锁 ECHO；targeted 由 lock.targetKind==LT_CLONE && lock.targetIndex 判定。
//
//   ── 过场时间轴（cs->frame / cs->beat；完全由计数器驱动，无内部状态）────────
//   beat 0 [0,120)    镜之布莱萨跪地/睁眼/裂纹，玻璃化开始；字幕 0/1
//   beat 1 [120,300)  消散为银光（darkDissolve→100），镜面开始清亮；字幕 2
//   beat 2 [300,480)  镜清亮→驾驶舱/玛莎显形；白线 340..500 展开；字幕 3
//   beat 3 [480,660)  白线裂开成象牙/香槟开口；玛莎的手穿镜（480..620）；字幕 4/5
//   beat 4 [660,800)  布莱萨伸手（reach 650..800），将触未触
//   beat 5 [800,980)  镜面合拢（820..900 冷银水银封镜）、碎裂（820..980）、
//                     白场 840→900 升至 255；手/线/清亮回缩
//   beat 6 [980,1140) 白场保持至 1040 → 余晖+淡黑（1040..1120）→ 渐熄；1140 黑场
//   字幕：cutsceneSpeaker 配色（MIRROR BRYSSA 柔绯 / BRYSSA 柔青 / MARTHA 柔琥珀），
//   正文冰白，DemoStrokeFont 19px + 深墨软阴影，cutsceneChars 控制打字机（-1=全显）。
//
//   ── ART DIRECTION 2026-12-26 · "COLD GLASS, QUIET SIGNAL" ──────────────────
//   Chapter 3 与 Chapter 2 同一宇宙：黑玻璃 + 冷锡银/钢/冰青 + 深蓝紫暗部，克制发光；
//   · 2F 大厅：冷锡银镜框/拱柱/雕像（暗钢剪影 + 边光）/冷晶吊灯，去玫瑰金与暖光；
//     相位 I 冰青/银 → II 静紫/钢 → III 克制绯红/墨（敌弹/激光/告警仍清晰可读）。
//   · Boss 血条：与共享冷终端 UI 同语言（墨玻璃 + 冷钢发丝线 + 冰白标题 + 绯红 HP；
//     相位 pips 用相位色；琥珀只留给锁定/就绪，不在本面板）。
//   · 过场：冷黑玻璃厅 + 冷银月光 + 深紫墨垂幔 + 稀疏冷尘；暖象牙/香槟只用于
//     白线/开口/手/布莱萨焦点与冷银蓝-象牙余晖（不是暖金/sepia）；字幕冰白压暗带。
//   · 时间轴/机位/字幕文本与帧段/音频/存档/状态一概不改（纯视觉重调色 + 减饰降噪）。
//
//   依赖：../ch2/ch2_ending_fx.h（Ch2EndFX：bloom/chromatic/radialBlur/vignette/
//   grain/glowDisc）、ch3_paint.h（drawBryssa/drawLockOn/drawPrismBeam/drawHUD）。
// ============================================================================

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../art_fx.h"
#include "../font.h"
#include "../dialogue.h"
#include "../demo_stroke_font.h"
#include "../ch2/ch2_ending_fx.h"
#include "ch3_types.h"
#include "ch3_paint.h"

namespace ch3cinema {

// ---------------------------------------------------------------------------
// 0. 常量 / 小工具
// ---------------------------------------------------------------------------
static const int W = 800;
static const int H = 600;

static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline double clamp01(double v) { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); }
static inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
static inline int ilerp(int a, int b, double t) { return (int)std::lround(a + (b - a) * clamp01(t)); }
static inline double smooth01(double t) { t = clamp01(t); return t * t * (3.0 - 2.0 * t); }
static inline double easeOut(double t) { t = clamp01(t); double u = 1.0 - t; return 1.0 - u * u * u; }
static inline double easeIn(double t) { t = clamp01(t); return t * t * t; }
static inline double seg01(double a, double b, double x) {
    if (b <= a) return x >= a ? 1.0 : 0.0;
    return clamp01((x - a) / (b - a));
}
static inline double hash01(unsigned x) { return ch3::hash01(x); }
static inline double hash01(unsigned a, unsigned b) { return hash01(a * 73856093u ^ b * 19349663u); }

static inline void fillR(SDL_Renderer* r, int x, int y, int w, int h, int cr, int cg, int cb, int ca = 255) {
    if (!r || w <= 0 || h <= 0 || ca <= 0) return;
    SDL_BlendMode prev; SDL_GetRenderDrawBlendMode(r, &prev);
    // ca==255 时不透明覆盖：NONE 直接写像素，结果与 BLEND 完全相同但快很多（软件渲染器）。
    SDL_SetRenderDrawBlendMode(r, ca == 255 ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderFillRect(r, &rr);
    SDL_SetRenderDrawBlendMode(r, prev);
}
static inline void fillAdd(SDL_Renderer* r, int x, int y, int w, int h, int cr, int cg, int cb, int ca) {
    if (!r || w <= 0 || h <= 0 || ca <= 0) return;
    SDL_BlendMode prev; SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderFillRect(r, &rr);
    SDL_SetRenderDrawBlendMode(r, prev);
}
static inline void lineA(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                         int cr, int cg, int cb, int ca = 255) {
    if (!r || ca <= 0) return;
    SDL_BlendMode prev; SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, ca == 255 ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_RenderDrawLine(r, (int)std::lround(x0), (int)std::lround(y0),
                          (int)std::lround(x1), (int)std::lround(y1));
    SDL_SetRenderDrawBlendMode(r, prev);
}
static inline void lineAdd(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                           int cr, int cg, int cb, int ca = 255) {
    if (!r || ca <= 0) return;
    SDL_BlendMode prev; SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_RenderDrawLine(r, (int)std::lround(x0), (int)std::lround(y0),
                          (int)std::lround(x1), (int)std::lround(y1));
    SDL_SetRenderDrawBlendMode(r, prev);
}
static inline void thickA(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                          double th, int cr, int cg, int cb, int ca = 255) {
    ch3::lineThick(r, x0, y0, x1, y1, cr, cg, cb, ca, th);
}
static inline void glowR(SDL_Renderer* r, double cx, double cy, double rad,
                         int cr, int cg, int cb, int a) {
    Ch2EndFX::glowDisc(r, (int)std::lround(cx), (int)std::lround(cy), (int)std::lround(rad), cr, cg, cb, a);
}
static inline void starR(SDL_Renderer* r, int x, int y, int rad, int cr, int cg, int cb, int a) {
    ArtFX::starGlint(r, x, y, rad, cr, cg, cb, a);
}
static inline void polyA(SDL_Renderer* r, const SDL_Point* pts, int n, int cr, int cg, int cb, int ca = 255) {
    ArtFX::fillPolyFast(r, pts, n, clampi(cr, 0, 255), clampi(cg, 0, 255), clampi(cb, 0, 255), clampi(ca, 0, 255));
}
// 旋转/缩放后的多边形（点集 < 32）。
static inline void polyRot(SDL_Renderer* r, double cx, double cy, const double* lx, const double* ly, int n,
                           double rot, double sc, int cr, int cg, int cb, int ca = 255) {
    if (n < 3 || n > 30 || ca <= 0) return;
    SDL_Point p[32];
    double c = std::cos(rot), s = std::sin(rot);
    for (int i = 0; i < n; ++i) {
        double x = lx[i] * sc, y = ly[i] * sc;
        p[i].x = (int)std::lround(cx + x * c - y * s);
        p[i].y = (int)std::lround(cy + x * s + y * c);
    }
    polyA(r, p, n, cr, cg, cb, ca);
}
// 椭圆环（带旋转相位），用于法阵/涟漪。
static inline void ellipseRing(SDL_Renderer* r, double cx, double cy, double rx, double ry,
                               int cr, int cg, int cb, int ca, int segs = 40) {
    if (ca <= 0 || segs < 6) return;
    SDL_BlendMode prev; SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    int px = (int)std::lround(cx + rx), py = (int)std::lround(cy);
    for (int i = 1; i <= segs; ++i) {
        double a = 2.0 * ch3::PI * i / segs;
        int nx = (int)std::lround(cx + rx * std::cos(a));
        int ny = (int)std::lround(cy + ry * std::sin(a));
        SDL_RenderDrawLine(r, px, py, nx, ny);
        px = nx; py = ny;
    }
    SDL_SetRenderDrawBlendMode(r, prev);
}
static inline void ellipseFill(SDL_Renderer* r, double cx, double cy, double rx, double ry,
                               int cr, int cg, int cb, int ca = 255) {
    ch3::fillEllipse(r, cx, cy, rx, ry, cr, cg, cb, ca);
}
// 柔和横/纵向渐变（步进条带，仅整屏用几次）。
static inline void gradV(SDL_Renderer* r, int x, int y, int w, int h, int r0, int g0, int b0, int r1, int g1, int b1, int a = 255) {
    if (!r || w <= 0 || h <= 0) return;
    int bands = h;
    if (bands > 96) bands = 96;
    for (int i = 0; i < bands; ++i) {
        double t = (bands <= 1) ? 0.0 : (double)i / (bands - 1);
        int y0 = y + (int)((long long)i * h / bands);
        int y1 = y + (int)((long long)(i + 1) * h / bands);
        fillR(r, x, y0, w, y1 - y0, ilerp(r0, r1, t), ilerp(g0, g1, t), ilerp(b0, b1, t), a);
    }
}
static inline void gradH(SDL_Renderer* r, int x, int y, int w, int h, int r0, int g0, int b0, int r1, int g1, int b1, int a = 255) {
    if (!r || w <= 0 || h <= 0) return;
    int bands = w;
    if (bands > 96) bands = 96;
    for (int i = 0; i < bands; ++i) {
        double t = (bands <= 1) ? 0.0 : (double)i / (bands - 1);
        int x0 = x + (int)((long long)i * w / bands);
        int x1 = x + (int)((long long)(i + 1) * w / bands);
        fillR(r, x0, y, x1 - x0, h, ilerp(r0, r1, t), ilerp(g0, g1, t), ilerp(b0, b1, t), a);
    }
}

// ---------------------------------------------------------------------------
// 1. 变换画笔：局部坐标 → 屏幕坐标（支持翻转/缩放/投影用于镜像倒影）
// ---------------------------------------------------------------------------
struct Xf {
    double tx, ty, sx, sy;
    int alpha;
    Xf() : tx(0), ty(0), sx(1), sy(1), alpha(255) {}
    Xf(double tx_, double ty_, double sx_, double sy_, int alpha_ = 255)
        : tx(tx_), ty(ty_), sx(sx_), sy(sy_), alpha(alpha_) {}
};

struct Pen {
    SDL_Renderer* r;
    Xf x;
    Pen(SDL_Renderer* rr, const Xf& xx) : r(rr), x(xx) {}
    double X(double lx) const { return x.tx + lx * x.sx; }
    double Y(double ly) const { return x.ty + ly * x.sy; }
    int A(int a) const { return clampi((int)((long long)a * x.alpha / 255), 0, 255); }
    void fill(double x0, double y0, double x1, double y1, int cr, int cg, int cb, int a = 255) const {
        double sx0 = X(x0), sx1 = X(x1), sy0 = Y(y0), sy1 = Y(y1);
        if (sx1 < sx0) std::swap(sx0, sx1);
        if (sy1 < sy0) std::swap(sy0, sy1);
        fillR(r, (int)std::lround(sx0), (int)std::lround(sy0),
              (int)std::lround(sx1 - sx0), (int)std::lround(sy1 - sy0), cr, cg, cb, A(a));
    }
    void line(double x0, double y0, double x1, double y1, int cr, int cg, int cb, int a = 255, double th = 1.0) const {
        double sx0 = X(x0), sy0 = Y(y0), sx1 = X(x1), sy1 = Y(y1);
        if (th <= 1.0) lineA(r, sx0, sy0, sx1, sy1, cr, cg, cb, A(a));
        else thickA(r, sx0, sy0, sx1, sy1, th * (std::fabs(x.sx) + std::fabs(x.sy)) * 0.5, cr, cg, cb, A(a));
    }
    void glow(double x0, double y0, double rad, int cr, int cg, int cb, int a = 255) const {
        double sc = (std::fabs(x.sx) + std::fabs(x.sy)) * 0.5;
        if (sc < 0.01) return;
        glowR(r, X(x0), Y(y0), rad * sc, cr, cg, cb, A(a));
    }
    void poly(const double* lx, const double* ly, int n, int cr, int cg, int cb, int a = 255) const {
        if (n < 3 || n > 30) return;
        SDL_Point p[32];
        for (int i = 0; i < n; ++i) {
            p[i].x = (int)std::lround(X(lx[i]));
            p[i].y = (int)std::lround(Y(ly[i]));
        }
        polyA(r, p, n, cr, cg, cb, A(a));
    }
    void ellipse(double x0, double y0, double rx, double ry, int cr, int cg, int cb, int a = 255) const {
        ellipseFill(r, X(x0), Y(y0), rx * std::fabs(x.sx), ry * std::fabs(x.sy), cr, cg, cb, A(a));
    }
    void ring(double x0, double y0, double rad, int cr, int cg, int cb, int a = 255, int segs = 36) const {
        double sc = (std::fabs(x.sx) + std::fabs(x.sy)) * 0.5;
        ellipseRing(r, X(x0), Y(y0), rad * std::fabs(x.sx), rad * std::fabs(x.sy), cr, cg, cb, A(a), segs);
        (void)sc;
    }
};

// 局部坐标多边形辅助：点对数组
struct Pt { double x, y; };
static inline void penPoly(const Pen& p, const Pt* pts, int n, int cr, int cg, int cb, int a = 255) {
    if (n < 3 || n > 30) return;
    SDL_Point q[32];
    for (int i = 0; i < n; ++i) {
        q[i].x = (int)std::lround(p.X(pts[i].x));
        q[i].y = (int)std::lround(p.Y(pts[i].y));
    }
    polyA(p.r, q, n, cr, cg, cb, p.A(a));
}
static inline void penLine(const Pen& p, double x0, double y0, double x1, double y1,
                           int cr, int cg, int cb, int a = 255, double th = 1.0) {
    p.line(x0, y0, x1, y1, cr, cg, cb, a, th);
}

// ---------------------------------------------------------------------------
// 2. 调色板 — "COLD GLASS, QUIET SIGNAL"（与 ch3_paint.h 的冷玻璃体系一致）
//    结构/镜框/吊灯/雕像 = 黑玻璃 + 冷锡银/钢/冰青（不是玫瑰金）
//    相位：I 冰青/银 · II 静紫/钢 · III 克制绯红/墨（避免霓虹粉/品红泛光）
//    暖香槟只作低饱和焦点（白线 / 手 / 倒影 / 余晖），不作装饰填充。
// ---------------------------------------------------------------------------
struct Rgb { int r, g, b; };
static inline Rgb mixRgb(Rgb a, Rgb b, double t) {
    t = clamp01(t);
    return Rgb{ilerp(a.r, b.r, t), ilerp(a.g, b.g, t), ilerp(a.b, b.b, t)};
}
static inline Rgb mulRgb(Rgb c, double k) {
    return Rgb{clampi((int)(c.r * k), 0, 255), clampi((int)(c.g * k), 0, 255), clampi((int)(c.b * k), 0, 255)};
}

struct Mood {
    Rgb pri;      // 相位主色（冰青 → 静紫 → 克制绯红）
    Rgb sec;      // 副色（银 → 钢 → 墨紫）
    Rgb hi;       // 高光（冰白 → 淡紫白 → 淡绯白）
    Rgb warm;     // 淡象牙/香槟（低饱和；只作焦点暖调）
    Rgb ink;      // 深海军蓝暗部
    double energy; // 0..1 相位张力
};

static inline Mood moodFor(int phase, bool enraged, double pulse01) {
    Mood m;
    // P0 冰青/银；P1 静紫/钢；P2 克制绯红/墨（不再有霓虹粉/品红洗屏）
    const Rgb c0pri = {128, 206, 230}, c0sec = {176, 198, 220}, c0hi = {232, 244, 252}, c0warm = {232, 216, 188};
    const Rgb c1pri = {160, 148, 212}, c1sec = {140, 160, 196}, c1hi = {228, 230, 248}, c1warm = {232, 214, 198};
    const Rgb c2pri = {206, 76, 92},   c2sec = {94, 82, 136},   c2hi = {248, 214, 208}, c2warm = {230, 198, 180};
    if (phase <= 0) {
        m.pri = c0pri; m.sec = c0sec; m.hi = c0hi; m.warm = c0warm; m.energy = 0.15;
    } else if (phase == 1) {
        m.pri = c1pri; m.sec = c1sec; m.hi = c1hi; m.warm = c1warm; m.energy = 0.55;
    } else {
        m.pri = c2pri; m.sec = c2sec; m.hi = c2hi; m.warm = c2warm; m.energy = 1.0;
    }
    if (enraged) {
        m.pri = mixRgb(m.pri, Rgb{224, 72, 88}, 0.40);
        m.sec = mixRgb(m.sec, Rgb{104, 88, 150}, 0.25);
        m.energy = std::min(1.0, m.energy + 0.25);
    }
    m.ink = Rgb{5, 8, 16};
    (void)pulse01;
    return m;
}

// ===========================================================================
// 3. 大镜（2F 与过场共用）：黑玻璃拱顶镜框 + 冷锡银卷草 + 镜面
// ===========================================================================
struct MirrorFx {
    double glow;        // 0..1 镜面泛光
    double ripples;     // 0..1 涟漪
    double crack;       // 0..1 裂纹
    double bleed;       // 0..1 裂缝漏光
    double shatter;     // 0..1 碎裂
    Rgb pri, sec, hi, warm;
    int anim;
    MirrorFx() : glow(0), ripples(0), crack(0), bleed(0), shatter(0),
                 pri{128, 206, 230}, sec{176, 198, 220}, hi{232, 244, 252}, warm{232, 216, 188}, anim(0) {}
};

// 玻璃内缩矩形：左右各 9.5% 宽、上 10.5% 高、下 14% 高（留给底框与基座）。
static inline void mirrorGlassRect(double cx, double cy, double w, double h, double& gx, double& gy, double& gw, double& gh) {
    gx = cx - w * 0.5 + w * 0.095;
    gw = w * 0.81;
    gy = cy - h * 0.5 + h * 0.105;
    gh = h * 0.755;
}

// 镜框拆成两段：Back 在玻璃之前画（底座 + 外八边形暗底 + 外缘），Trim 在玻璃之后画
// （八边形边框环 + 银内线 + 拱冠 + 卷草 + 四角花饰）。这样玻璃与镜内场景永不被糊住。
static inline void mirrorOuterOct(double cx, double cy, double w, double h, SDL_Point out[8]) {
    double x0 = cx - w * 0.5, x1 = cx + w * 0.5, y0 = cy - h * 0.5, y1 = cy + h * 0.5;
    double cwx = w * 0.055, chy = h * 0.085;
    out[0].x = (int)std::lround(x0 + cwx); out[0].y = (int)std::lround(y0);
    out[1].x = (int)std::lround(x1 - cwx); out[1].y = (int)std::lround(y0);
    out[2].x = (int)std::lround(x1);       out[2].y = (int)std::lround(y0 + chy);
    out[3].x = (int)std::lround(x1);       out[3].y = (int)std::lround(y1 - chy);
    out[4].x = (int)std::lround(x1 - cwx); out[4].y = (int)std::lround(y1);
    out[5].x = (int)std::lround(x0 + cwx); out[5].y = (int)std::lround(y1);
    out[6].x = (int)std::lround(x0);       out[6].y = (int)std::lround(y1 - chy);
    out[7].x = (int)std::lround(x0);       out[7].y = (int)std::lround(y0 + chy);
}

static inline void drawMirrorFrameBack(SDL_Renderer* r, double cx, double cy, double w, double h,
                                       const MirrorFx& fx, bool basePlinth = true) {
    (void)fx;
    double x0 = cx - w * 0.5, y1 = cy + h * 0.5;
    // 底座台（镜前基座）
    if (basePlinth) {
        double pw = w * 1.14, ph = h * 0.105;
        double px0 = cx - pw * 0.5, py0 = y1 - ph * 0.30;
        SDL_Point pl[4] = {{(int)std::lround(px0), (int)std::lround(py0 + ph)},
                           {(int)std::lround(px0 + pw * 0.05), (int)std::lround(py0)},
                           {(int)std::lround(px0 + pw * 0.95), (int)std::lround(py0)},
                           {(int)std::lround(px0 + pw), (int)std::lround(py0 + ph)}};
        polyA(r, pl, 4, 12, 16, 26, 255);
        gradV(r, (int)px0, (int)py0, (int)pw, (int)ph, 40, 50, 64, 10, 13, 22, 220);
        lineA(r, px0 + 7, py0, px0 + pw - 7, py0, 158, 174, 196, 165);
        lineA(r, px0 + 7, py0 + 1, px0 + pw - 7, py0 + 1, 204, 218, 236, 84);
        lineA(r, px0 + 10, py0 + ph - 2, px0 + pw - 10, py0 + ph - 2, 66, 78, 96, 180);
        lineA(r, px0 + 4, py0 + ph - 1, px0 + pw - 4, py0 + ph - 1, 4, 6, 12, 230);
        // 基座卷草（冷银铆钉）
        for (int k = 0; k < 4; ++k) {
            ch3::fillDiamond(r, px0 + pw * (0.16 + k * 0.23), py0 + ph * 0.52, 4.0, 3.2, 148, 164, 186, 120);
        }
    }
    // 外八边形暗底（玻璃之下）+ 冷锡银外缘
    SDL_Point oct[8];
    mirrorOuterOct(cx, cy, w, h, oct);
    polyA(r, oct, 8, 18, 23, 34, 255);
    // 上亮下暗的体积感
    {
        SDL_Point top[4] = {oct[0], oct[1], oct[2], oct[7]};
        polyA(r, top, 4, 58, 72, 90, 95);
    }
    // 外缘（八边形描边：冷银发丝光，读作锡银镜框）
    for (int i = 0; i < 8; ++i) {
        const SDL_Point& a = oct[i];
        const SDL_Point& b = oct[(i + 1) % 8];
        lineA(r, a.x, a.y, b.x, b.y, 164, 180, 200, 195);
        lineA(r, a.x + 1, a.y + 1, b.x + 1, b.y + 1, 204, 218, 236, 76);
        lineA(r, a.x - 1, a.y - 1, b.x - 1, b.y - 1, 44, 56, 72, 190);
    }
    // 外缘暗影投到墙上
    fillR(r, (int)x0 - 4, (int)y1 - 2, (int)w + 8, 6, 2, 2, 6, 120);
}

static inline void drawMirrorFrameTrim(SDL_Renderer* r, double cx, double cy, double w, double h,
                                       const MirrorFx& fx) {
    double x0 = cx - w * 0.5, x1 = cx + w * 0.5, y0 = cy - h * 0.5, y1 = cy + h * 0.5;
    double gx, gy, gw, gh;
    mirrorGlassRect(cx, cy, w, h, gx, gy, gw, gh);
    SDL_Point oct[8];
    mirrorOuterOct(cx, cy, w, h, oct);
    // ---- 边框环（外八边形与玻璃矩形之间的四条带）：冷锡底 + 银棱 + 冰银内线 ----
    {
        SDL_Point top[6] = {oct[0], oct[1], oct[2], {(int)std::lround(x1), (int)std::lround(gy)},
                            {(int)std::lround(x0), (int)std::lround(gy)}, oct[7]};
        SDL_Point bot[6] = {{(int)std::lround(x0), (int)std::lround(gy + gh)}, {(int)std::lround(x1), (int)std::lround(gy + gh)},
                            oct[3], oct[4], oct[5], oct[6]};
        SDL_Point lef[4] = {{(int)std::lround(x0), (int)std::lround(gy)}, {(int)std::lround(gx), (int)std::lround(gy)},
                            {(int)std::lround(gx), (int)std::lround(gy + gh)}, {(int)std::lround(x0), (int)std::lround(gy + gh)}};
        SDL_Point rig[4] = {{(int)std::lround(gx + gw), (int)std::lround(gy)}, {(int)std::lround(x1), (int)std::lround(gy)},
                            {(int)std::lround(x1), (int)std::lround(gy + gh)}, {(int)std::lround(gx + gw), (int)std::lround(gy + gh)}};
        // 冷锡金属底（R2 压暗）
        polyA(r, top, 6, 30, 36, 48, 255);
        polyA(r, bot, 6, 20, 25, 35, 255);
        polyA(r, lef, 4, 24, 29, 40, 255);
        polyA(r, rig, 4, 24, 29, 40, 255);
        // 金属受光：上带冷银亮、下带暗（两条棱线）
        for (int k = 0; k < 2; ++k) {
            int cr = 152 - k * 26, cg = 166 - k * 24, cb = 184 - k * 22;
            int aa = 150 - k * 54;
            for (int yy = 0; yy < 2; ++yy) {
                int y = (int)(y0 + 4 + yy * 5);
                lineA(r, x0 + w * 0.08 + 2, y, x1 - w * 0.08 - 2, y, cr, cg, cb, aa);
            }
            int yb = (int)(gy + gh + 5);
            lineA(r, x0 + 4, yb, x1 - 4, yb, cr - 24, cg - 22, cb - 18, aa);
        }
        // 左/右带纵向装饰（单线）
        for (int side = 0; side < 2; ++side) {
            double ex = side == 0 ? x0 + w * 0.045 : x1 - w * 0.045;
            lineA(r, ex, gy + 6, ex, gy + gh - 6, 142, 158, 178, 105);
        }
        // 外缘高光（贴八边形内缩 2px；冷银）
        for (int k = 0; k < 2; ++k) {
            double inset = 1.0 + k * 1.8;
            SDL_Point q[8];
            double qx0 = x0 + inset, qx1 = x1 - inset, qy0 = y0 + inset, qy1 = y1 - inset;
            double cwx = w * 0.055, chy = h * 0.085;
            q[0].x = (int)std::lround(qx0 + cwx); q[0].y = (int)std::lround(qy0);
            q[1].x = (int)std::lround(qx1 - cwx); q[1].y = (int)std::lround(qy0);
            q[2].x = (int)std::lround(qx1);       q[2].y = (int)std::lround(qy0 + chy);
            q[3].x = (int)std::lround(qx1);       q[3].y = (int)std::lround(qy1 - chy);
            q[4].x = (int)std::lround(qx1 - cwx); q[4].y = (int)std::lround(qy1);
            q[5].x = (int)std::lround(qx0 + cwx); q[5].y = (int)std::lround(qy1);
            q[6].x = (int)std::lround(qx0);       q[6].y = (int)std::lround(qy1 - chy);
            q[7].x = (int)std::lround(qx0);       q[7].y = (int)std::lround(qy0 + chy);
            int cr = k == 0 ? 184 : 152, cg = k == 0 ? 198 : 166, cb = k == 0 ? 218 : 186;
            for (int i = 0; i < 8; ++i) lineA(r, q[i].x, q[i].y, q[(i + 1) % 8].x, q[(i + 1) % 8].y, cr, cg, cb, k == 0 ? 88 : 48);
        }
        // 玻璃内缘：银线（双线）+ 暗缝
        double ix0 = gx - 4, ix1 = gx + gw + 4, iy0 = gy - 4, iy1 = gy + gh + 4;
        for (int k = 0; k < 2; ++k) {
            int cr = 176 - k * 32, cg = 190 - k * 30, cb = 210 - k * 28;
            int aa = 155 - k * 55;
            lineA(r, ix0 - k, iy0 - k, ix1 + k, iy0 - k, cr, cg, cb, aa);
            lineA(r, ix1 + k, iy0 - k, ix1 + k, iy1 + k, cr, cg, cb, aa);
            lineA(r, ix1 + k, iy1 + k, ix0 - k, iy1 + k, cr, cg, cb, aa);
            lineA(r, ix0 - k, iy1 + k, ix0 - k, iy0 - k, cr, cg, cb, aa);
        }
        // 玻璃内缘暗描边（压住镜面边界） + 内侧投影
        lineA(r, gx - 1, gy - 1, gx + gw + 1, gy - 1, 4, 6, 12, 220);
        lineA(r, gx - 1, gy - 1, gx - 1, gy + gh + 1, 4, 6, 12, 220);
        lineA(r, gx + gw + 1, gy - 1, gx + gw + 1, gy + gh + 1, 4, 6, 12, 220);
        lineA(r, gx - 1, gy + gh + 1, gx + gw + 1, gy + gh + 1, 4, 6, 12, 230);
        // 边框铆钉（冷银，减量：4 → 3 对）
        int nRiv = 3;
        for (int i = 1; i <= nRiv; ++i) {
            double t = (double)i / (nRiv + 1);
            double rx = x0 + w * 0.10 + (w * 0.80) * t;
            ch3::fillDiamond(r, rx, y0 + h * 0.038, 2.0, 2.4, 170, 184, 204, 150);
            ch3::fillDiamond(r, rx, y1 - h * 0.048, 2.0, 2.4, 124, 138, 158, 140);
        }
        // 左/右带中段的竖向宝石槽（2 颗/侧；相位色宝石冷化，光晕克制）
        for (int side = 0; side < 2; ++side) {
            double ex = side == 0 ? x0 + w * 0.043 : x1 - w * 0.043;
            for (int k = 0; k < 2; ++k) {
                double yy = gy + gh * (0.26 + k * 0.48);
                ch3::fillDiamond(r, ex, yy, w * 0.011, h * 0.026, fx.pri.r, fx.pri.g, fx.pri.b, 165);
                ch3::fillDiamond(r, ex, yy, w * 0.004, h * 0.010, 222, 230, 246, 185);
                glowR(r, ex, yy, w * 0.040, fx.pri.r, fx.pri.g, fx.pri.b, 24);
            }
        }
    }
    // ---- 顶部拱冠：月牙/宝石与卷草（冷锡 + 相位晶） ----
    {
        double crownY = y0 - h * 0.045;
        double cw = w * 0.28, ch = h * 0.075;
        SDL_Point cp[6] = {
            {(int)std::lround(cx - cw), (int)std::lround(y0 + 4)},
            {(int)std::lround(cx - cw * 0.62), (int)std::lround(crownY - ch * 0.2)},
            {(int)std::lround(cx - cw * 0.2), (int)std::lround(crownY - ch * 0.85)},
            {(int)std::lround(cx), (int)std::lround(crownY - ch)},
            {(int)std::lround(cx + cw * 0.2), (int)std::lround(crownY - ch * 0.85)},
            {(int)std::lround(cx + cw * 0.62), (int)std::lround(crownY - ch * 0.2)}};
        SDL_Point crown[8] = {cp[0], cp[1], cp[2], cp[3], cp[4], cp[5],
                              {(int)std::lround(cx + cw), (int)std::lround(y0 + 4)}, {(int)std::lround(cx), (int)std::lround(y0 + 5)}};
        polyA(r, crown, 8, 28, 34, 48, 255);
        polyA(r, crown, 8, 160, 180, 208, 26);
        for (int i = 0; i < 5; ++i) {
            lineA(r, cp[i].x, cp[i].y, cp[i + 1].x, cp[i + 1].y, 162, 176, 196, 185);
            lineA(r, cp[i].x, cp[i].y + 1, cp[i + 1].x, cp[i + 1].y + 1, 204, 216, 234, 76);
            lineA(r, cp[i].x, cp[i].y - 1, cp[i + 1].x, cp[i + 1].y - 1, 46, 58, 74, 180);
        }
        // 冠顶宝石 + 两侧小晶
        ch3::fillDiamond(r, cx, crownY - ch * 0.52, w * 0.022, h * 0.042, fx.pri.r, fx.pri.g, fx.pri.b, 205);
        ch3::fillDiamond(r, cx, crownY - ch * 0.52, w * 0.011, h * 0.022, 236, 242, 252, 210);
        glowR(r, cx, crownY - ch * 0.52, w * 0.13, fx.pri.r, fx.pri.g, fx.pri.b, 30);
        for (int s = 0; s < 2; ++s) {
            double dx2 = s == 0 ? -cw * 0.52 : cw * 0.52;
            ch3::fillDiamond(r, cx + dx2, crownY - ch * 0.32, w * 0.013, h * 0.026, 156, 170, 190, 175);
            ch3::fillDiamond(r, cx + dx2, crownY - ch * 0.32, w * 0.006, h * 0.012, fx.hi.r, fx.hi.g, fx.hi.b, 185);
        }
    }
    // ---- 两侧卷草浮雕（冷银；3 → 2 枚/侧） ----
    for (int side = 0; side < 2; ++side) {
        double ex = side == 0 ? x0 + w * 0.038 : x1 - w * 0.038;
        for (int k = 0; k < 2; ++k) {
            double yy = y0 + h * (0.30 + k * 0.40);
            double rr = w * 0.017;
            ch3::ring(r, ex, yy, rr, 148, 164, 186, 125, 14);
            ch3::ring(r, ex, yy, rr * 0.5, 190, 202, 222, 76, 12);
        }
    }
    // ---- 四角花饰 ----
    for (int c = 0; c < 4; ++c) {
        double qx = (c & 1) ? x1 - w * 0.052 : x0 + w * 0.052;
        double qy = (c & 2) ? y1 - h * 0.062 : y0 + h * 0.062;
        ch3::fillDiamond(r, qx, qy, w * 0.026, h * 0.030, 152, 168, 190, 185);
        ch3::fillDiamond(r, qx, qy, w * 0.017, h * 0.020, 18, 23, 34, 240);
        ch3::fillDiamond(r, qx, qy, w * 0.009, h * 0.011, fx.pri.r, fx.pri.g, fx.pri.b, 185);
        glowR(r, qx, qy, w * 0.06, fx.pri.r, fx.pri.g, fx.pri.b, 18);
    }
}

// 镜面通用内容：黑玻璃反光 + 裂纹 + 漏光（供 2F 使用；过场用更复杂的镜内画面）。
static inline void drawMirrorGlassSurface(SDL_Renderer* r, double cx, double cy, double w, double h,
                                          const MirrorFx& fx, int anim, int seedBase = 1) {
    double gx, gy, gw, gh;
    mirrorGlassRect(cx, cy, w, h, gx, gy, gw, gh);
    // 镜面黑玻璃底 + 竖向渐变
    gradV(r, (int)gx, (int)gy, (int)gw, (int)gh, 10, 14, 26, 4, 6, 13, 255);
    // 斜向高光带（玻璃反射）
    {
        int strips = 3;
        for (int s = 0; s < strips; ++s) {
            double off = (double)s / strips - 0.5;
            SDL_Point p[4] = {
                {(int)(gx + gw * (0.08 + off * 0.5)), (int)gy},
                {(int)(gx + gw * (0.26 + off * 0.5)), (int)gy},
                {(int)(gx + gw * (0.52 + off * 0.5)), (int)(gy + gh)},
                {(int)(gx + gw * (0.34 + off * 0.5)), (int)(gy + gh)}};
            polyA(r, p, 4, 150, 184, 220, 10 + s * 4);
        }
    }
    // 镜面中央泛光（相位色；克制，深镜不抢剪影）
    {
        double g = clamp01(fx.glow);
        int ga = (int)(10 + 38 * g);
        glowR(r, cx, cy, w * 0.55, fx.pri.r, fx.pri.g, fx.pri.b, ga);
        glowR(r, cx, cy, w * 0.28, fx.hi.r, fx.hi.g, fx.hi.b, (int)(8 + 20 * g));
    }
    // 裂纹（从中心向四周分叉），crack 0..1
    if (fx.crack > 0.01) {
        double c = clamp01(fx.crack);
        int branches = 7;
        for (int b = 0; b < branches; ++b) {
            double a0 = (double)b / branches * 2.0 * ch3::PI + hash01((unsigned)(b + seedBase), 7) * 0.6;
            double len = (0.28 + 0.62 * hash01((unsigned)(b + seedBase), 11)) * c * (gw * 0.55 + gh * 0.55);
            double px = cx + (hash01((unsigned)(b + seedBase), 13) - 0.5) * gw * 0.12;
            double py = cy + (hash01((unsigned)(b + seedBase), 17) - 0.5) * gh * 0.12;
            int steps = 6;
            for (int s = 0; s < steps; ++s) {
                double t0 = (double)s / steps, t1 = (double)(s + 1) / steps;
                double aa0 = a0 + (hash01((unsigned)(b * 31 + s + seedBase), 19) - 0.5) * 0.55;
                double aa1 = a0 + (hash01((unsigned)(b * 31 + s + 1 + seedBase), 19) - 0.5) * 0.55;
                double x0 = px + std::cos(aa0) * len * t0;
                double y0 = py + std::sin(aa0) * len * t0;
                double x1 = px + std::cos(aa1) * len * t1;
                double y1 = py + std::sin(aa1) * len * t1;
                // 裁剪到玻璃区域
                x0 = ch3::clampd(x0, gx, gx + gw); y0 = ch3::clampd(y0, gy, gy + gh);
                x1 = ch3::clampd(x1, gx, gx + gw); y1 = ch3::clampd(y1, gy, gy + gh);
                if (fx.bleed > 0.02) {
                    lineA(r, x0, y0, x1, y1, fx.pri.r, fx.pri.g, fx.pri.b, (int)(120 * fx.bleed));
                    lineA(r, x0 + 1, y0, x1 + 1, y1, fx.hi.r, fx.hi.g, fx.hi.b, (int)(70 * fx.bleed));
                }
                lineA(r, x0, y0, x1, y1, 232, 240, 252, (int)(150 * c + 60 * c));
                lineA(r, x0 + 1, y0 + 1, x1 + 1, y1 + 1, 80, 90, 110, (int)(110 * c));
            }
            // 分叉细纹
            if (c > 0.4) {
                double bx = px + std::cos(a0) * len * 0.55, by = py + std::sin(a0) * len * 0.55;
                double ba = a0 + (hash01((unsigned)(b + seedBase), 23) - 0.5) * 1.8;
                double bl = len * 0.4;
                lineA(r, bx, by, ch3::clampd(bx + std::cos(ba) * bl, gx, gx + gw),
                      ch3::clampd(by + std::sin(ba) * bl, gy, gy + gh), 226, 236, 250, (int)(120 * c));
            }
        }
        // 中心打击点
        starR(r, (int)cx, (int)cy, (int)(6 + 14 * c), 240, 248, 255, (int)(200 * c));
        if (fx.bleed > 0.02) glowR(r, cx, cy, w * 0.36, fx.pri.r, fx.pri.g, fx.pri.b, (int)(120 * fx.bleed));
    }
    // 涟漪（入场 / 潜镜时；3 环）
    if (fx.ripples > 0.01) {
        int n = 3;
        for (int i = 0; i < n; ++i) {
            double ph = std::fmod(anim * 0.035 + i * 0.25, 1.0);
            double rr = gw * (0.12 + 0.42 * ph);
            int a = (int)(66 * (1.0 - ph) * fx.ripples);
            ellipseRing(r, cx, cy + gh * 0.12, rr, rr * 0.52, fx.hi.r, fx.hi.g, fx.hi.b, a, 34);
            ellipseRing(r, cx, cy + gh * 0.12, rr * 0.72, rr * 0.37, fx.pri.r, fx.pri.g, fx.pri.b, a * 3 / 4, 30);
        }
    }
    // 玻璃表面斜向反光条（随 anim 缓慢漂移）
    {
        double sweep = std::fmod(anim * 0.6, 520.0) - 120.0;
        SDL_Point p[4] = {
            {(int)(gx + sweep), (int)gy},
            {(int)(gx + sweep + 26), (int)gy},
            {(int)(gx + sweep - 40), (int)(gy + gh)},
            {(int)(gx + sweep - 66), (int)(gy + gh)}};
        polyA(r, p, 4, 210, 232, 255, 10);
    }
    // 内框暗角压边
    lineA(r, gx, gy, gx + gw, gy, 0, 0, 0, 150);
    lineA(r, gx, gy, gx, gy + gh, 0, 0, 0, 150);
    lineA(r, gx + gw, gy, gx + gw, gy + gh, 0, 0, 0, 150);
    lineA(r, gx, gy + gh, gx + gw, gy + gh, 0, 0, 0, 170);
}

// ===========================================================================
// 4. 人物：同一剪影家族的两种形态
//    · Mirror Bryssa（镜之布莱萨）：黑曜玻璃战衣 + 银裂纹 + 绯紫目镜 + 暗棱镜炮臂
//      + 长破围巾 + 悬浮碎镜 + 拖尾残影
//    · Bryssa（本体，过场用）：象牙白战衣 + 青蓝目镜 + 长围巾；同骨架、干净的青白配色
// ===========================================================================
struct FigureStyle {
    int bodyR, bodyG, bodyB;       // 躯干主色
    int bodyHiR, bodyHiG, bodyHiB; // 躯干亮面
    int bodyLoR, bodyLoG, bodyLoB; // 躯干暗面
    int trimR, trimG, trimB;       // 银/金饰边
    int scarfR, scarfG, scarfB;    // 围巾主色
    int scarfHiR, scarfHiG, scarfHiB;
    int visorR, visorG, visorB;    // 目镜/眼
    int visorHiR, visorHiG, visorHiB;
    int cannonR, cannonG, cannonB;// 炮身
    int glowR, glowG, glowB;       // 核心/能量
    int metalR, metalG, metalB;    // 头盔/靴/肩甲
    int metalHiR, metalHiG, metalHiB;
    int legR, legG, legB;
};

static inline FigureStyle shadowStyle(const Mood& m, int phase) {
    FigureStyle s;
    // 冷玻璃/黑曜剪影：近黑海军蓝 + 冷银饰边 + 相位边缘反光（P0 冰青 / P1 静紫 / P2 克制绯红）
    s.bodyR = 15; s.bodyG = 18; s.bodyB = 32;
    s.bodyHiR = 46 + (int)(m.energy * 16); s.bodyHiG = 56 + (int)(m.energy * 6); s.bodyHiB = 84 + (int)(m.energy * 10);
    s.bodyLoR = 7; s.bodyLoG = 8; s.bodyLoB = 16;
    s.trimR = 204; s.trimG = 218; s.trimB = 236;
    if (phase >= 2) { s.scarfR = 112; s.scarfG = 36; s.scarfB = 50; s.scarfHiR = 198; s.scarfHiG = 92; s.scarfHiB = 102; }
    else if (phase == 1) { s.scarfR = 90; s.scarfG = 84; s.scarfB = 132; s.scarfHiR = 166; s.scarfHiG = 158; s.scarfHiB = 212; }
    else { s.scarfR = 56; s.scarfG = 82; s.scarfB = 112; s.scarfHiR = 148; s.scarfHiG = 186; s.scarfHiB = 220; }
    s.visorR = phase >= 2 ? 246 : (phase == 1 ? 204 : 174);
    s.visorG = phase >= 2 ? 100 : (phase == 1 ? 180 : 224);
    s.visorB = phase >= 2 ? 106 : (phase == 1 ? 242 : 250);
    s.visorHiR = 255; s.visorHiG = 238; s.visorHiB = 232;
    s.cannonR = 15; s.cannonG = 17; s.cannonB = 32;
    s.glowR = phase >= 2 ? 238 : (phase == 1 ? 188 : 150);
    s.glowG = phase >= 2 ? 90 : (phase == 1 ? 172 : 224);
    s.glowB = phase >= 2 ? 100 : (phase == 1 ? 240 : 250);
    s.metalR = 44; s.metalG = 52; s.metalB = 74;
    s.metalHiR = 168; s.metalHiG = 184; s.metalHiB = 212;
    s.legR = 10; s.legG = 12; s.legB = 22;
    return s;
}
static inline FigureStyle heroStyle(const Mood& m) {
    FigureStyle s;
    // 象牙白飞行服：保留明暗层次（R2 略压亮，避免过曝/白切成一片），青蓝饰边 + 深蓝内衬
    s.bodyR = 176; s.bodyG = 190; s.bodyB = 210;
    s.bodyHiR = 204; s.bodyHiG = 218; s.bodyHiB = 236;
    s.bodyLoR = 72; s.bodyLoG = 90; s.bodyLoB = 118;
    s.trimR = 92; s.trimG = 192; s.trimB = 216;
    s.scarfR = 104; s.scarfG = 174; s.scarfB = 208;
    s.scarfHiR = 190; s.scarfHiG = 218; s.scarfHiB = 238;
    s.visorR = 88; s.visorG = 202; s.visorB = 238;
    s.visorHiR = 204; s.visorHiG = 240; s.visorHiB = 250;
    s.cannonR = 34; s.cannonG = 52; s.cannonB = 76;
    s.glowR = 112; s.glowG = 196; s.glowB = 226;
    s.metalR = 98; s.metalG = 118; s.metalB = 146;
    s.metalHiR = 188; s.metalHiG = 208; s.metalHiB = 230;
    s.legR = 24; s.legG = 31; s.legB = 48;
    (void)m;
    return s;
}

// 姿态参数（0..1）
struct Pose {
    double kneel;       // 0 站立 / 1 单膝跪地（躯干下沉）
    double bow;         // 低头幅度 0..1
    double armR;        // 右臂（炮臂）抬起角：0 垂放，1 平举/前伸
    double armL;        // 左臂抬起角
    double aimAngle;    // 炮臂瞄准角度（弧度，屏幕坐标；仅 armR>0.5 或 laser 使用）
    double lean;        // 躯干前倾（px，正=向右）
    double eye;         // 眼睛亮度 0..1
    double crack;       // 裂纹 0..1
    double dissolve;    // 消散 0..1（仅影子）
    double flash;       // 受击白闪 0..1
    double alpha;       // 整体透明度 0..1
    double wave;        // 动画相位（animTimer * k）
    double open;        // 消散时碎片化 0..1
    bool cannon;        // 是否画炮臂（影子 true；本体 false → 空手）
    double handRaise;   // 本体伸手：0..1（右手向前上方伸出）
    Pose() : kneel(0), bow(0), armR(0), armL(0), aimAngle(0), lean(0), eye(1), crack(0),
             dissolve(0), flash(0), alpha(1), wave(0), open(0), cannon(true), handRaise(0) {}
};

static inline void drawOpenHand(const Pen& p, double hx, double hy, double angle, double scale, const FigureStyle& S);

// 站立人形骨架：局部坐标原点=脚底中心，y 向上为负。总高约 92（头顶 -92，脚 0）。
// 绘制顺序：残影 → 围巾后段 → 腿 → 后臂 → 躯干 → 胸甲 → 头 → 前臂/炮 → 围巾前段 → 裂纹/高光。
static inline void drawFigure(const Pen& p, const FigureStyle& S, const Pose& ps, int phase) {
    double a = clamp01(ps.alpha);
    if (a <= 0.004) return;
    const int A = (int)(255 * a);
    (void)phase;
    double kneel = clamp01(ps.kneel);
    double sink = kneel * 22.0;            // 跪地时躯干下沉（明显低于站立的布莱萨）
    double lean = ps.lean;
    double bob = std::sin(ps.wave * 1.1) * 1.2 * (1.0 - kneel * 0.8);
    double sway = std::sin(ps.wave * 0.8) * 1.4;
    double by = sink + bob;                 // 躯干整体下移
    double bx = lean + sway * 0.4;
    double flash = clamp01(ps.flash);
    (void)flash;

    // ---- 0) 拖尾残影（向身后偏移的暗影轮廓） ----
    if (ps.cannon) {
        for (int g = 2; g >= 1; --g) {
            double off = g * 7.0;
            int ga = 34 / g;
            // 简化残影：头 + 躯干 + 围巾大形
            penPoly(p, (Pt[]){{bx - off - 9, -60 + by}, {bx - off + 9, -64 + by},
                              {bx - off + 12, -34 + by}, {bx - off - 12, -32 + by}}, 4,
                    S.bodyR + 24, S.bodyG + 12, S.bodyB + 48, ga);
            p.ellipse(bx - off, -78 + by, 9.5, 10.5, S.bodyR + 30, S.bodyG + 14, S.bodyB + 60, ga + 18);
            p.ellipse(bx - off - 16, -70 + by - g * 2.0, 14.0, 5.0, S.scarfR + 30, S.scarfG + 10, S.scarfB + 40, ga);
        }
    }

    // ---- 1) 围巾（后段，长破布向身后飘；影子为撕裂黑紫/绯红，本体为青白） ----
    {
        double k = 1.0 - kneel * 0.45;
        double baseX = bx - 8, baseY = -68 + by;
        int segs = 5;
        double prevX = baseX, prevY = baseY;
        for (int i = 1; i <= segs; ++i) {
            double t = (double)i / segs;
            double wave = std::sin(ps.wave * 1.5 - i * 0.7) * (5.0 + 6.5 * t) * k;
            double drop = (i == segs ? 1.0 : 0.0) * 12.0 * k;
            double nx = baseX - t * 50.0 * k - (kneel > 0.3 ? 4.0 * kneel * t : 0.0);
            double ny = baseY + t * 18.0 * k + wave + drop;
            double w0 = lerp(8.0, 2.6, t), w1 = lerp(5.6, 1.1, (double)(i + 1) / segs);
            // 上下面片
            double nx2 = baseX - t * 46.0 * k - 2.0;
            double ny2 = baseY + t * 18.0 * k + wave + drop;
            penPoly(p, (Pt[]){{prevX, prevY - w0}, {nx, ny - w1}, {nx2, ny2 + w1 + 1}, {prevX - 2, prevY + w0 + 1}}, 4,
                    S.scarfR, S.scarfG, S.scarfB, (int)(230 * (1.0 - t * 0.25)));
            // 高光边
            penLine(p, prevX, prevY - w0, nx, ny - w1, S.scarfHiR, S.scarfHiG, S.scarfHiB, 150, 1.2);
            prevX = nx; prevY = ny;
        }
        // 破口末端
        penPoly(p, (Pt[]){{prevX - 3, prevY - 2}, {prevX - 12, prevY + 4}, {prevX - 2, prevY + 5}, {prevX + 3, prevY + 1}}, 4,
                S.scarfR, S.scarfG, S.scarfB, 200);
    }

    // ---- 2) 腿 / 靴 ----
    {
        double hipY = -30 + by;
        if (kneel < 0.25) {
            // 站姿：两腿微分
            double legFl = std::sin(ps.wave * 0.6) * 1.5;
            // 左腿（画面左）
            penPoly(p, (Pt[]){{bx - 10, hipY}, {bx - 1, hipY}, {bx - 4 + legFl, -6}, {bx - 11 + legFl, -6}}, 4, S.legR, S.legG, S.legB, 255);
            penPoly(p, (Pt[]){{bx - 12 + legFl, -9}, {bx - 1 + legFl, -9}, {bx + 0 + legFl, 0}, {bx - 13 + legFl, 0}}, 4, S.metalR, S.metalG, S.metalB, 255);
            // 右腿
            penPoly(p, (Pt[]){{bx + 1, hipY}, {bx + 10, hipY}, {bx + 11 - legFl, -6}, {bx + 4 - legFl, -6}}, 4, S.legR, S.legG, S.legB, 255);
            penPoly(p, (Pt[]){{bx + 1 - legFl, -9}, {bx + 12 - legFl, -9}, {bx + 13 - legFl, 0}, {bx + 0 - legFl, 0}}, 4, S.metalR, S.metalG, S.metalB, 255);
            // 靴面高光
            penLine(p, bx - 12 + legFl, -1, bx - 1 + legFl, -1, S.metalHiR, S.metalHiG, S.metalHiB, 190, 1.2);
            penLine(p, bx + 1 - legFl, -1, bx + 12 - legFl, -1, S.metalHiR, S.metalHiG, S.metalHiB, 190, 1.2);
            // 膝甲
            penPoly(p, (Pt[]){{bx - 7, -19}, {bx - 2, -22}, {bx + 1, -18}, {bx - 4, -15}}, 4, S.metalR + 10, S.metalG + 10, S.metalB + 14, 235);
        } else {
            // 跪姿：左膝着地（后腿折叠），右膝立起
            double kk = kneel;
            // 折叠的左腿（向后）
            penPoly(p, (Pt[]){{bx - 14, -8}, {bx - 2, -7}, {bx + 2, -2}, {bx - 12, 0}}, 4, S.legR, S.legG, S.legB, 255);
            penPoly(p, (Pt[]){{bx - 17, -3}, {bx - 6, -4}, {bx - 4, 1}, {bx - 17, 2}}, 4, S.metalR, S.metalG, S.metalB, 255);
            // 立起的右腿（大腿向上，小腿向下）
            penPoly(p, (Pt[]){{bx + 4, hipY + 6}, {bx + 13, hipY + 4}, {bx + 16, -16}, {bx + 9, -15}}, 4, S.legR + 6, S.legG + 5, S.legB + 10, 255);
            penPoly(p, (Pt[]){{bx + 9, -17}, {bx + 16, -17}, {bx + 16, -1}, {bx + 8, -1}}, 4, S.metalR, S.metalG, S.metalB, 255);
            penLine(p, bx + 9, -16, bx + 15, -16, S.metalHiR, S.metalHiG, S.metalHiB, 170, 1.2);
            (void)kk;
        }
    }

    // ---- 3) 躯干（黑曜战衣 / 象牙战衣） ----
    double shoulderY = -68 + by, waistY = -40 + by, hipY = -30 + by;
    penPoly(p, (Pt[]){{bx - 16, shoulderY + 4}, {bx - 9, shoulderY - 4}, {bx + 9, shoulderY - 4}, {bx + 16, shoulderY + 4},
                      {bx + 12, waistY}, {bx + 13, hipY + 2}, {bx + 6, hipY + 6}, {bx - 6, hipY + 6}, {bx - 13, hipY + 2}, {bx - 12, waistY}}, 10,
            S.bodyR, S.bodyG, S.bodyB, 255);
    // 左半亮面（镜面反光）
    penPoly(p, (Pt[]){{bx - 15, shoulderY + 5}, {bx - 9, shoulderY - 3}, {bx - 2, shoulderY - 3}, {bx - 4, waistY}, {bx - 11, waistY}}, 5,
            S.bodyHiR, S.bodyHiG, S.bodyHiB, 180);
    penPoly(p, (Pt[]){{bx + 3, shoulderY - 2}, {bx + 9, shoulderY - 3}, {bx + 15, shoulderY + 5}, {bx + 11, waistY}, {bx + 6, waistY}}, 5,
            S.bodyLoR, S.bodyLoG, S.bodyLoB, 200);
    // 胸甲 / 核心镜片
    penPoly(p, (Pt[]){{bx - 8, -62 + by}, {bx + 8, -62 + by}, {bx + 6, -46 + by}, {bx, -42 + by}, {bx - 6, -46 + by}}, 5,
            S.bodyHiR / 2 + 10, S.bodyHiG / 2 + 8, S.bodyHiB / 2 + 16, 235);
    // 胸口裂纹镜核（克制的光，避免盖住躯干）
    {
        double corePulse = 0.65 + 0.35 * std::sin(ps.wave * 1.7);
        int cr = S.glowR, cg = S.glowG, cb = S.glowB;
        ch3::fillDiamond(p.r, (int)std::lround(p.X(bx)), (int)std::lround(p.Y(-54 + by)), 3.2 * std::fabs(p.x.sx), 4.6 * std::fabs(p.x.sy),
                         cr, cg, cb, p.A((int)(195 + 45 * corePulse)));
        ch3::fillDiamond(p.r, (int)std::lround(p.X(bx)), (int)std::lround(p.Y(-54 + by)), 1.5 * std::fabs(p.x.sx), 2.2 * std::fabs(p.x.sy),
                         255, 246, 240, p.A(225));
        p.glow(bx, -54 + by, 8, cr, cg, cb, (int)(54 * corePulse));
    }
    // 躯干轮廓光（左缘银蓝 + 右缘相位色），让暗底上的剪影更清晰
    penLine(p, bx - 16, shoulderY + 4, bx - 12, waistY, S.trimR, S.trimG, S.trimB, 150, 1.5);
    penLine(p, bx - 12, waistY, bx - 13, hipY + 2, S.trimR, S.trimG, S.trimB, 120, 1.3);
    penLine(p, bx + 16, shoulderY + 4, bx + 12, waistY, S.bodyHiR + 30, S.bodyHiG + 24, S.bodyHiB + 40, 140, 1.3);
    // 腰带 + 挂饰
    penLine(p, bx - 12, hipY + 1, bx + 12, hipY + 1, S.trimR, S.trimG, S.trimB, 220, 2.0);
    penLine(p, bx - 11, hipY + 4, bx + 11, hipY + 4, S.trimR / 2, S.trimG / 2, S.trimB / 2, 200, 1.4);
    ch3::fillDiamond(p.r, (int)std::lround(p.X(bx)), (int)std::lround(p.Y(hipY + 2)), 3.6 * std::fabs(p.x.sx), 4.6 * std::fabs(p.x.sy),
                     S.glowR, S.glowG, S.glowB, p.A(235));

    // ---- 4) 后臂（左臂）：垂放 / 抬起 / 跪姿撑膝 ----
    {
        double shX = bx - 15, shY = shoulderY + 8;
        double elX, elY, hdX, hdY;
        if (kneel > 0.5 && ps.armL > 0.3) {
            // 跪姿：左手撑在立起的右膝上（读得出“单膝跪地”）
            elX = bx - 19.0; elY = -35 + by;
            hdX = bx + 3.0;  hdY = -20 + by;
        } else {
            double ang = lerp(1.15, -0.55, clamp01(ps.armL)) + std::sin(ps.wave * 1.2 + 1.0) * 0.08;
            elX = shX + std::cos(ang) * 17.0 * (ps.armL < 0.5 ? -1.0 : -0.6);
            elY = shY + 17.0 * (ps.armL < 0.5 ? 1.0 : 0.2);
            hdX = elX - 3.0 - ps.armL * 8.0;
            hdY = elY + 15.0 * (1.0 - ps.armL * 0.85);
        }
        // 暗轮廓 + 袖管
        penLine(p, shX, shY, elX, elY, S.bodyR + 8, S.bodyG + 6, S.bodyB + 16, 255, 10.0);
        penLine(p, elX, elY, hdX, hdY, S.bodyR + 10, S.bodyG + 8, S.bodyB + 20, 255, 8.0);
        penLine(p, shX, shY, elX, elY, S.bodyR + 26, S.bodyG + 20, S.bodyB + 42, 255, 7.0);
        penLine(p, elX, elY, hdX, hdY, S.bodyR + 32, S.bodyG + 24, S.bodyB + 48, 255, 5.6);
        // 袖管受光边
        penLine(p, shX - 2, shY - 2, elX - 2, elY - 2, S.trimR, S.trimG, S.trimB, 120, 1.3);
        penLine(p, elX - 1.5, elY - 1.5, hdX - 1.5, hdY - 1.5, S.trimR, S.trimG, S.trimB, 100, 1.2);
        // 手/手套
        p.ellipse(hdX, hdY + 2, 4.4, 5.0, S.metalR, S.metalG, S.metalB, 255);
        p.ellipse(hdX - 1, hdY + 1, 2.6, 3.0, S.metalHiR, S.metalHiG, S.metalHiB, 200);
        // 肩甲
        penPoly(p, (Pt[]){{shX - 6, shY - 5}, {shX + 4, shY - 6}, {shX + 7, shY + 2}, {shX - 3, shY + 6}, {shX - 8, shY + 2}}, 5,
                S.metalR, S.metalG, S.metalB, 255);
        penLine(p, shX - 6, shY - 4, shX + 3, shY - 5, S.metalHiR, S.metalHiG, S.metalHiB, 180, 1.3);
    }

    // ---- 5) 头 / 头盔 / 目镜 ----
    {
        double headX = bx + 0.5 + ps.bow * 2.0, headY = -80 + by + ps.bow * 5.0;
        // 颈部
        penLine(p, bx, -70 + by, headX, headY + 8, S.bodyR + 10, S.bodyG + 8, S.bodyB + 18, 255, 6.0);
        // 后发/头盔壳
        p.ellipse(headX - 1.0, headY, 10.0, 10.8, S.metalR, S.metalG, S.metalB, 255);
        p.ellipse(headX - 2.5, headY - 2.0, 8.2, 8.8, S.metalHiR, S.metalHiG, S.metalHiB, 225);
        // 面部/面甲（暗色）
        penPoly(p, (Pt[]){{headX - 7, headY - 2}, {headX + 6, headY - 4}, {headX + 8, headY + 3}, {headX + 4, headY + 9}, {headX - 5, headY + 8}, {headX - 8, headY + 3}}, 6,
                S.bodyR + 8, S.bodyG + 6, S.bodyB + 14, 255);
        // 目镜（单眼/双点；按 bow 压低）
        double eyeY = headY + 1.0 + ps.bow * 3.0;
        double eyeA = clamp01(ps.eye);
        if (eyeA > 0.02) {
            int er = S.visorR, eg = S.visorG, eb = S.visorB;
            // 眼形（朝右的斜切）
            penPoly(p, (Pt[]){{headX - 5.5, eyeY + 0.5}, {headX - 2.0, eyeY - 2.2}, {headX + 6.0, eyeY - 3.0}, {headX + 7.0, eyeY - 0.6},
                              {headX + 2.0, eyeY + 1.8}, {headX - 3.0, eyeY + 2.0}}, 6, er, eg, eb, (int)(90 + 165 * eyeA));
            penLine(p, headX - 3.0, eyeY, headX + 5.0, eyeY - 1.4, S.visorHiR, S.visorHiG, S.visorHiB, (int)(210 * eyeA), 1.6);
            p.glow(headX + 1.0, eyeY, 13 + 5 * eyeA, er, eg, eb, (int)(104 * eyeA));
            // 眼下泪痕光
            penLine(p, headX + 2.0, eyeY + 3.0, headX + 2.0, eyeY + 8.0, er, eg, eb, (int)(110 * eyeA), 1.2);
        } else {
            // 闭眼：一条暗缝
            penLine(p, headX - 4.0, eyeY + 0.5, headX + 6.0, eyeY - 0.8, S.metalR + 20, S.metalG + 20, S.metalB + 26, 220, 1.4);
        }
        // 头盔侧翼（耳侧天线/流线）
        penPoly(p, (Pt[]){{headX - 9.5, headY - 3.0}, {headX - 12.5, headY - 8.5}, {headX - 8.5, headY - 9.5}, {headX - 6.5, headY - 4.5}}, 4,
                S.metalR, S.metalG, S.metalB, 245);
        penLine(p, headX - 11.5, headY - 8.0, headX - 8.0, headY - 8.8, S.trimR, S.trimG, S.trimB, 180, 1.2);
        // 头顶高光
        p.ellipse(headX - 3.0, headY - 5.0, 5.0, 3.0, S.bodyHiR + 30, S.bodyHiG + 30, S.bodyHiB + 30, 135);
    }

    // ---- 6) 前臂：炮臂（影子）/ 空手（本体）或前伸的手 ----
    {
        double shX = bx + 15, shY = shoulderY + 8;
        // 肩甲
        penPoly(p, (Pt[]){{shX - 4, shY - 6}, {shX + 6, shY - 5}, {shX + 8, shY + 2}, {shX + 2, shY + 7}, {shX - 6, shY + 2}}, 5,
                S.metalR, S.metalG, S.metalB, 255);
        penLine(p, shX - 4, shY - 5, shX + 5, shY - 4, S.metalHiR, S.metalHiG, S.metalHiB, 175, 1.2);

        if (ps.handRaise > 0.02) {
            // 本体伸手：右臂向前上方伸出（手在肩前上方）
            double hr = clamp01(ps.handRaise);
            double ang = lerp(0.9, -1.32, hr);   // 从下垂到前上举
            double elX = shX + std::cos(ang) * 15.0;
            double elY = shY + std::sin(ang) * 16.0;
            double ang2 = lerp(0.8, -1.12, hr);
            double hdX = elX + std::cos(ang2) * 21.0;
            double hdY = elY + std::sin(ang2) * 21.0;
            // 袖管
            penLine(p, shX + 2, shY + 2, elX, elY, S.bodyR - 12, S.bodyG - 10, S.bodyB - 4, 255, 8.0);
            penLine(p, elX, elY, hdX, hdY, S.bodyR, S.bodyG, S.bodyB, 255, 6.6);
            penLine(p, elX, elY, hdX, hdY, S.trimR, S.trimG, S.trimB, 170, 1.6);
            // 手（张开，朝上；放大到与玛莎的手相称）
            drawOpenHand(p, hdX, hdY, -1.15 + (1.0 - hr) * 0.5, 1.5, S);
            p.glow(hdX, hdY, 11, S.glowR, S.glowG, S.glowB, 46);
        } else if (ps.cannon) {
            // 暗棱镜炮臂：肩 → 肘 → 炮管，角度随 aimAngle（或默认前下）
            double aim = (ps.armR > 0.05 || ps.aimAngle != 0) ? ps.aimAngle : 0.62;
            // 上臂（前伸）
            double elX = shX + std::cos(aim - 0.25) * 16.0;
            double elY = shY + std::sin(aim - 0.25) * 15.0 + (1.0 - clamp01(ps.armR)) * 5.0;
            penLine(p, shX + 1, shY + 2, elX, elY, S.bodyR + 18, S.bodyG + 12, S.bodyB + 28, 255, 8.0);
            // 炮身：从肘沿 aim 方向
            double c0x = elX, c0y = elY;
            double c1x = c0x + std::cos(aim) * 26.0, c1y = c0y + std::sin(aim) * 26.0;
            // 炮管主体（粗）
            penLine(p, c0x, c0y, c1x, c1y, S.cannonR, S.cannonG, S.cannonB, 255, 10.0);
            penLine(p, c0x, c0y - 1.5, c1x, c1y - 1.5, S.bodyHiR + 14, S.bodyHiG + 10, S.bodyHiB + 26, 200, 2.2);
            // 双叉炮口
            double px = -std::sin(aim), py = std::cos(aim);
            penLine(p, c1x + px * 4.0, c1y + py * 4.0, c1x + std::cos(aim) * 9.0 + px * 5.0, c1y + std::sin(aim) * 9.0 + py * 5.0, S.cannonR + 8, S.cannonG + 8, S.cannonB + 14, 255, 4.4);
            penLine(p, c1x - px * 4.0, c1y - py * 4.0, c1x + std::cos(aim) * 9.0 - px * 5.0, c1y + std::sin(aim) * 9.0 - py * 5.0, S.cannonR + 8, S.cannonG + 8, S.cannonB + 14, 255, 4.4);
            // 炮口核心
            double mx = c1x + std::cos(aim) * 5.0, my = c1y + std::sin(aim) * 5.0;
            p.ellipse(mx, my, 3.2, 3.2, S.glowR, S.glowG, S.glowB, 245);
            p.ellipse(mx, my, 1.5, 1.5, 255, 248, 240, 250);
            p.glow(mx, my, 11, S.glowR, S.glowG, S.glowB, 96);
            // 炮身银箍与能量槽
            for (int k = 1; k <= 2; ++k) {
                double t = k * 0.30;
                double bx2 = c0x + std::cos(aim) * 26.0 * t, by2 = c0y + std::sin(aim) * 26.0 * t;
                penLine(p, bx2 + px * 4.6, by2 + py * 4.6, bx2 - px * 4.6, by2 - py * 4.6, S.trimR, S.trimG, S.trimB, 210, 1.8);
            }
            penLine(p, c0x + std::cos(aim) * 6.0, c0y + std::sin(aim) * 6.0,
                    c0x + std::cos(aim) * 20.0, c0y + std::sin(aim) * 20.0, S.glowR, S.glowG, S.glowB, 190, 1.6);
        } else {
            // 本体垂臂
            double ang = lerp(1.1, 0.2, clamp01(ps.armR));
            double elX = shX + std::cos(ang) * 11.0;
            double elY = shY + 16.0;
            double hdX = elX + 2.0, hdY = elY + 15.0;
            penLine(p, shX + 1, shY + 2, elX, elY, S.bodyR - 14, S.bodyG - 12, S.bodyB - 6, 255, 8.0);
            penLine(p, elX, elY, hdX, hdY, S.bodyR - 8, S.bodyG - 8, S.bodyB - 2, 255, 6.4);
            penLine(p, elX, elY, hdX, hdY, S.trimR, S.trimG, S.trimB, 140, 1.4);
            p.ellipse(hdX, hdY + 2, 4.0, 4.6, S.metalR, S.metalG, S.metalB, 255);
        }
    }

    // ---- 7) 围巾前段（绕颈并垂下一小段） ----
    {
        double nx = bx, ny = shoulderY - 3;
        penPoly(p, (Pt[]){{nx - 11, ny + 1}, {nx + 9, ny - 1}, {nx + 11, ny + 8}, {nx - 2, ny + 10}, {nx - 13, ny + 7}}, 5,
                S.scarfR, S.scarfG, S.scarfB, 245);
        penLine(p, nx - 9, ny + 2, nx + 7, ny + 0.5, S.scarfHiR, S.scarfHiG, S.scarfHiB, 190, 1.8);
        // 垂端
        double wv = std::sin(ps.wave * 1.6) * 3.0;
        penPoly(p, (Pt[]){{nx - 8, ny + 7}, {nx - 1, ny + 8}, {nx - 4 + wv, ny + 20}, {nx - 11 + wv, ny + 17}}, 4,
                S.scarfR + 8, S.scarfG + 6, S.scarfB + 10, 230);
    }

    // ---- 8) 裂纹与漏光（影子：随 HP/阶段/过场增长，银白 + 绯紫光） ----
    if (ps.crack > 0.01) {
        double c = clamp01(ps.crack);
        int n = 3 + (int)(c * 9.0);
        for (int i = 0; i < n; ++i) {
            double x0 = bx + (hash01((unsigned)(i * 29 + 5)) - 0.5) * 26.0;
            double y0 = -70 + by + hash01((unsigned)(i * 37 + 7)) * 50.0;
            double ang = hash01((unsigned)(i * 41 + 11)) * 6.2831;
            double len = (8.0 + 26.0 * hash01((unsigned)(i * 43 + 13))) * (0.45 + 0.75 * c);
            double x1 = x0 + std::cos(ang) * len, y1 = y0 + std::sin(ang) * len;
            double xm = (x0 + x1) * 0.5 + (hash01((unsigned)(i * 47 + 17)) - 0.5) * 9.0;
            double ym = (y0 + y1) * 0.5 + (hash01((unsigned)(i * 53 + 19)) - 0.5) * 9.0;
            lineA(p.r, p.X(x0), p.Y(y0), p.X(xm), p.Y(ym), 244, 248, 255, p.A((int)(170 * c)));
            lineA(p.r, p.X(xm), p.Y(ym), p.X(x1), p.Y(y1), 232, 240, 255, p.A((int)(140 * c)));
            if (c > 0.35) {
                // 裂纹漏光
                lineA(p.r, p.X(x0), p.Y(y0), p.X(xm), p.Y(ym), S.glowR, S.glowG, S.glowB, p.A((int)(150 * (c - 0.35) / 0.65)));
                lineA(p.r, p.X(xm), p.Y(ym), p.X(x1), p.Y(y1), S.glowR, S.glowG, S.glowB, p.A((int)(120 * (c - 0.35) / 0.65)));
            }
        }
    }

    // ---- 9) 消散：向上飘散的光屑（叠在人物上） ----
    if (ps.dissolve > 0.01) {
        double d = clamp01(ps.dissolve);
        int n = 7 + (int)(d * 16);
        for (int i = 0; i < n; ++i) {
            double u = hash01((unsigned)(i * 61 + 1));
            double v = hash01((unsigned)(i * 67 + 3));
            double xx = bx + (u - 0.5) * 38.0 + std::sin(ps.wave * 0.9 + i) * 5.0 * d;
            double yy = -88 + by + v * 86.0 - d * (14.0 + 30.0 * hash01((unsigned)(i * 71 + 5)));
            int al = (int)(220 * d * (0.4 + 0.6 * hash01((unsigned)(i * 73 + 7))));
            int cr = ilerp(S.glowR, 244, 0.5), cg = ilerp(S.glowG, 238, 0.5), cb = ilerp(S.glowB, 250, 0.5);
            if (i % 3 == 0) { cr = 232; cg = 238; cb = 250; }
            ch3::fillDiamond(p.r, (int)std::lround(p.X(xx)), (int)std::lround(p.Y(yy)),
                             2.2 * std::fabs(p.x.sx), 3.2 * std::fabs(p.x.sy), cr, cg, cb, p.A(al));
        }
    }

    // ---- 10) 受击白闪覆盖 ----
    if (flash > 0.02) {
        // 用亮色覆盖躯干/头部轮廓
        penPoly(p, (Pt[]){{bx - 14, -66 + by}, {bx + 14, -66 + by}, {bx + 10, -34 + by}, {bx - 10, -34 + by}}, 4, 244, 250, 255, (int)(150 * flash));
        p.ellipse(bx, -80 + by, 9.5, 10.0, 244, 250, 255, (int)(170 * flash));
    }
    (void)A;
}

// 张开的手（局部坐标：掌心原点，手指朝 angle 方向）。用于 Bryssa 伸手 / 玛莎的手。
static inline void drawOpenHand(const Pen& p, double hx, double hy, double angle, double scale, const FigureStyle& S);

// 在 drawFigure 之前需要前置声明 drawOpenHand，这里给出定义（放在下方单独实现）。
static inline void drawOpenHand(const Pen& p, double hx, double hy, double angle, double scale, const FigureStyle& S) {
    double c = std::cos(angle), s = std::sin(angle);
    double nx = -s, ny = c;   // 垂直于手指方向
    // 掌
    double palm[8][2] = {{-5, -5}, {2, -6}, {6, -3}, {6, 2}, {2, 5}, {-4, 5}, {-7, 2}, {-6, -2}};
    Pt pp[8];
    for (int i = 0; i < 8; ++i) {
        double lx = palm[i][0] * scale, ly = palm[i][1] * scale;
        pp[i].x = hx + lx * c - ly * s;
        pp[i].y = hy + lx * s + ly * c;
    }
    penPoly(p, pp, 8, S.bodyR, S.bodyG, S.bodyB, 255);
    // 四指
    for (int f = 0; f < 4; ++f) {
        double off = (-2.4 + f * 1.7) * scale;
        double len = (10.5 - std::fabs(f - 1.5) * 1.2) * scale;
        double bx2 = hx + 5.0 * scale * c + off * nx;
        double by2 = hy + 5.0 * scale * s + off * ny;
        double ex = bx2 + len * c + (f - 1.5) * 1.6 * scale * nx;
        double ey = by2 + len * s + (f - 1.5) * 1.6 * scale * ny;
        penLine(p, bx2, by2, ex, ey, S.bodyR, S.bodyG, S.bodyB, 255, 3.0 * scale);
        penLine(p, bx2, by2, ex, ey, S.trimR, S.trimG, S.trimB, 140, 1.1 * scale);
    }
    // 拇指
    {
        double bx2 = hx + 1.0 * scale * c - 5.0 * scale * nx;
        double by2 = hy + 1.0 * scale * s - 5.0 * scale * ny;
        double ex = bx2 + 5.5 * scale * c - 6.0 * scale * nx;
        double ey = by2 + 5.5 * scale * s - 6.0 * scale * ny;
        penLine(p, bx2, by2, ex, ey, S.bodyR, S.bodyG, S.bodyB, 255, 3.2 * scale);
    }
    // 掌心高光
    p.ellipse(hx + 1.0 * scale * c, hy + 1.0 * scale * s, 3.0 * scale, 3.0 * scale, S.bodyHiR, S.bodyHiG, S.bodyHiB, 200);
}

// 镜像布莱萨悬浮碎镜（环绕）：在人物背后与前侧各画一部分
static inline void drawOrbitingShards(SDL_Renderer* r, double cx, double cy, const Mood& m, int phase,
                                      double wave, double radius, int count, bool frontPass, int alphaMul = 255) {
    for (int i = 0; i < count; ++i) {
        double a = wave * 0.55 + 2.0 * ch3::PI * i / count + (i % 2) * 0.4;
        double rad = radius * (0.86 + 0.24 * hash01((unsigned)(i * 13 + 1)));
        double sx = cx + std::cos(a) * rad;
        double sy = cy - 46 + std::sin(a) * rad * 0.46 - std::cos(a * 2.0 + i) * 5.0;
        bool front = (std::sin(a) > 0.15);
        if (front != frontPass) continue;
        double sz = (7.0 + 7.0 * hash01((unsigned)(i * 17 + 5))) * (phase >= 2 ? 1.15 : 1.0);
        double rot = a * 0.8 + i * 1.1;
        // 碎镜：菱形/三角混合
        double lx[5] = {0.0, 0.72, 0.26, -0.58, -0.34};
        double ly[5] = {-1.0, -0.16, 0.92, 0.5, -0.5};
        double sc = sz * 1.15;
        int aa = (int)((front ? 235 : 190) * alphaMul / 255);
        // 黑玻璃碎镜：暗体 + 相位内芯 + 银边线（不再整片亮白填充）
        polyRot(r, sx, sy, lx, ly, 5, rot, sc, 16 + (int)(phase * 6), 20 + (int)(phase * 3), 36 + phase * 5, aa);
        polyRot(r, sx, sy, lx, ly, 5, rot, sc * 0.72, 40 + m.pri.r / 4, 42 + m.pri.g / 5, 62 + m.pri.b / 4, aa);
        double edge[2][2] = {{0.0, -1.0}, {0.26, 0.92}};
        double ex0 = sx + (edge[0][0] * sc) * std::cos(rot) - (edge[0][1] * sc) * std::sin(rot);
        double ey0 = sy + (edge[0][0] * sc) * std::sin(rot) + (edge[0][1] * sc) * std::cos(rot);
        double ex1 = sx + (edge[1][0] * sc) * std::cos(rot) - (edge[1][1] * sc) * std::sin(rot);
        double ey1 = sy + (edge[1][0] * sc) * std::sin(rot) + (edge[1][1] * sc) * std::cos(rot);
        lineA(r, ex0, ey0, ex1, ey1, 214, 226, 240, (int)(190 * alphaMul / 255));
        lineA(r, ex0 + 1, ey0, ex1 + 1, ey1, m.pri.r, m.pri.g, m.pri.b, (int)(120 * alphaMul / 255));
        if (i % 3 == 0) starR(r, (int)sx, (int)sy, 2 + phase, m.hi.r, m.hi.g, m.hi.b, (int)(105 * alphaMul / 255));
    }
}

// 镜像布莱萨倒影（地面/镜面）：把人物翻转压低、加波纹与透明度
static inline void drawFigureReflection(SDL_Renderer* r, double cx, double footY, double height,
                                        const FigureStyle& S, const Pose& ps, int phase,
                                        double alphaMul, double ripple, int anim) {
    // 倒影：以脚底为轴翻转，sy 为负；压扁 0.58；分段错切模拟水波
    Xf xf;
    xf.tx = cx;
    xf.ty = footY;
    xf.sx = 1.0;
    xf.sy = -0.58;
    xf.alpha = (int)(255 * clamp01(alphaMul) * 0.55);
    Pen p(r, xf);
    Pose rp = ps;
    rp.crack = ps.crack * 0.5;
    rp.eye = ps.eye * 0.6;
    rp.dissolve = 0;
    rp.wave = ps.wave + 1.3;
    drawFigure(p, S, rp, phase);
    // 波纹横扫（在倒影上叠几条暗/亮水纹）
    if (ripple > 0.02) {
        for (int i = 0; i < 4; ++i) {
            double yy = footY + 4 + i * (height * 0.14);
            double off = std::sin(anim * 0.09 + i * 1.3) * 6.0 * ripple;
            lineA(r, cx - 20 + off, yy, cx + 20 + off, yy, 6, 8, 16, (int)(100 * ripple));
            lineA(r, cx - 14 + off, yy + 1, cx + 22 + off, yy + 1, S.glowR, S.glowG, S.glowB, (int)(46 * ripple));
        }
    }
}

// 全身镜像布莱萨：影池 + 倒影 + 背后碎镜 + 人物 + 前侧碎镜 + 光晕
struct BossVisual {
    double x, y;            // 屏幕坐标（脚底中心）
    double scale;
    int phase;
    double wave;
    bool submerged;         // 潜镜（暗影涟漪）
    double glow;            // 0..1 存在的光晕
    Pose pose;
    double enrage;          // 0..1
    double spawn;           // 0..1 登场显现（0 未出现 / 1 完整）
    double mirrorSeam;      // 0..1 与镜面相连的光丝
    double shards;          // 0..1 环绕碎镜可见度
    double glass;           // 0..1 玻璃化/光化（消散时由黑曜 → 银白玻璃光）
    BossVisual() : x(400), y(240), scale(1.0), phase(0), wave(0), submerged(false), glow(1), enrage(0), spawn(1), mirrorSeam(0), shards(1), glass(0) {}
};

static inline void drawMirrorBryssa(SDL_Renderer* r, const BossVisual& bv, const Mood& m, bool drawReflection = true) {
    double sp = clamp01(bv.spawn);
    if (sp <= 0.01) return;
    double x = bv.x, y = bv.y, sc = bv.scale;
    FigureStyle S = shadowStyle(m, bv.phase);
    Pose ps = bv.pose;
    ps.alpha *= sp;
    double pa = clamp01(ps.alpha);
    if (pa <= 0.004) return;
    double shV = clamp01(bv.shards);
    // 玻璃化：颜色向银白/暖光偏移（消散时“化为光”）
    double gT = clamp01(bv.glass);
    if (gT > 0.01) {
        S.bodyR = ilerp(S.bodyR, 226, gT * 0.88); S.bodyG = ilerp(S.bodyG, 236, gT * 0.88); S.bodyB = ilerp(S.bodyB, 248, gT * 0.88);
        S.bodyHiR = ilerp(S.bodyHiR, 255, gT); S.bodyHiG = ilerp(S.bodyHiG, 250, gT); S.bodyHiB = ilerp(S.bodyHiB, 255, gT);
        S.bodyLoR = ilerp(S.bodyLoR, 122, gT * 0.8); S.bodyLoG = ilerp(S.bodyLoG, 138, gT * 0.8); S.bodyLoB = ilerp(S.bodyLoB, 168, gT * 0.8);
        S.trimR = ilerp(S.trimR, 255, gT); S.trimG = ilerp(S.trimG, 246, gT); S.trimB = ilerp(S.trimB, 236, gT);
        S.scarfR = ilerp(S.scarfR, 238, gT * 0.9); S.scarfG = ilerp(S.scarfG, 214, gT * 0.9); S.scarfB = ilerp(S.scarfB, 226, gT * 0.9);
        S.scarfHiR = ilerp(S.scarfHiR, 255, gT); S.scarfHiG = ilerp(S.scarfHiG, 248, gT); S.scarfHiB = ilerp(S.scarfHiB, 244, gT);
        S.visorR = ilerp(S.visorR, 255, gT); S.visorG = ilerp(S.visorG, 226, gT); S.visorB = ilerp(S.visorB, 200, gT);
        S.glowR = ilerp(S.glowR, 255, gT); S.glowG = ilerp(S.glowG, 228, gT); S.glowB = ilerp(S.glowB, 190, gT);
        S.metalR = ilerp(S.metalR, 182, gT * 0.9); S.metalG = ilerp(S.metalG, 196, gT * 0.9); S.metalB = ilerp(S.metalB, 220, gT * 0.9);
        S.metalHiR = ilerp(S.metalHiR, 255, gT); S.metalHiG = ilerp(S.metalHiG, 250, gT); S.metalHiB = ilerp(S.metalHiB, 244, gT);
        S.legR = ilerp(S.legR, 148, gT * 0.85); S.legG = ilerp(S.legG, 164, gT * 0.85); S.legB = ilerp(S.legB, 192, gT * 0.85);
    }
    double flash = clamp01(ps.flash);
    if (flash > 0.01) {
        S.bodyR = ilerp(S.bodyR, 255, flash * 0.7); S.bodyG = ilerp(S.bodyG, 240, flash * 0.7); S.bodyB = ilerp(S.bodyB, 240, flash * 0.7);
        S.bodyHiR = ilerp(S.bodyHiR, 255, flash); S.bodyHiG = ilerp(S.bodyHiG, 245, flash); S.bodyHiB = ilerp(S.bodyHiB, 245, flash);
    }

    if (bv.submerged) {
        // 潜镜：只剩地面/镜面的一滩暗影 + 涟漪 + 一只眼的微光
        double a = 0.75 * sp;
        ellipseFill(r, x, y - 2, 34 * sc, 11 * sc, 4, 3, 10, (int)(210 * a));
        ellipseFill(r, x, y - 3, 24 * sc, 7 * sc, 16, 10, 30, (int)(220 * a));
        for (int i = 0; i < 3; ++i) {
            double ph = std::fmod(bv.wave * 0.06 + i * 0.33, 1.0);
            ellipseRing(r, x, y - 3, (16 + 30 * ph) * sc, (6 + 11 * ph) * sc, m.pri.r, m.pri.g, m.pri.b, (int)(150 * (1 - ph) * a), 26);
            ellipseRing(r, x, y - 3, (10 + 22 * ph) * sc, (4 + 8 * ph) * sc, m.hi.r, m.hi.g, m.hi.b, (int)(110 * (1 - ph) * a), 24);
        }
        // 眼的微光从暗影里透出
        glowR(r, x + 8 * sc, y - 10 * sc, 22 * sc, S.visorR, S.visorG, S.visorB, (int)(86 * a));
        ch3::fillDiamond(r, x + 8 * sc, y - 10 * sc, 5 * sc, 2.6 * sc, S.visorR, S.visorG, S.visorB, (int)(220 * a));
        return;
    }

    // 右下投影（3D 体量：偏移压扁椭圆；主光左上 → 落影右下）
    ellipseFill(r, x + 13 * sc, y + 4 * sc, 36 * sc, 10.5 * sc, 2, 2, 7, (int)(96 * sp * pa));
    ellipseFill(r, x + 22 * sc, y + 6 * sc, 21 * sc, 6.2 * sc, 2, 2, 7, (int)(64 * sp * pa));
    // 接触暗影 + 相位光环
    ellipseFill(r, x, y + 2, 36 * sc, 11 * sc, 3, 2, 8, (int)(168 * sp * pa));
    ellipseFill(r, x, y + 1, 24 * sc, 7 * sc, 8, 6, 16, (int)(190 * sp * pa));
    ellipseRing(r, x, y + 2, 41 * sc, 13.5 * sc, m.pri.r, m.pri.g, m.pri.b, (int)((70 + 32 * bv.enrage) * sp * pa), 28);
    ellipseRing(r, x, y + 2, 33 * sc, 10.5 * sc, m.hi.r, m.hi.g, m.hi.b, (int)(44 * sp * pa), 22);
    // 左上冷青主光 / 右下冷银反光（把剪影从深镜与暗地板里"托"出来；不再用暖金反光）
    glowR(r, x - 26 * sc, y - 58 * sc, 30 * sc, 196, 224, 248, (int)(25 * sp * pa));
    glowR(r, x + 22 * sc, y - 28 * sc, 24 * sc, 174, 192, 218, (int)(18 * sp * pa));
    if (bv.phase >= 2) glowR(r, x + 8 * sc, y - 44 * sc, 38 * sc, 222, 84, 94, (int)(20 * sp * pa));
    glowR(r, x, y - 36 * sc, 68 * sc, m.pri.r, m.pri.g, m.pri.b, (int)((22 + 16 * bv.enrage) * sp * pa * bv.glow));
    glowR(r, x, y - 40 * sc, 40 * sc, m.hi.r, m.hi.g, m.hi.b, (int)(13 * sp * pa * bv.glow));

    // 与镜面相连的光丝（入场 / 潜镜返回）
    if (bv.mirrorSeam > 0.02) {
        for (int i = 0; i < 4; ++i) {
            double yy = y - 80 * sc + i * 16 * sc;
            int a = (int)(64 * bv.mirrorSeam);
            lineA(r, x - 20 * sc, yy, x - 20 * sc - 40 * bv.mirrorSeam, yy - 30, m.pri.r, m.pri.g, m.pri.b, a);
            lineA(r, x + 18 * sc, yy, x + 18 * sc + 36 * bv.mirrorSeam, yy - 34, m.pri.r, m.pri.g, m.pri.b, a);
        }
    }

    // 地面倒影
    if (drawReflection && sp > 0.3 && pa > 0.08) {
        drawFigureReflection(r, x, y, 90 * sc, S, ps, bv.phase, 0.62 * sp * pa * bv.glow, 0.6 + 0.4 * bv.enrage, (int)(bv.wave * 14));
    }

    int nShards = bv.phase >= 2 ? 6 : (bv.phase == 1 ? 5 : 4);
    int shardA = (int)(235 * sp * pa * shV);
    // 背后碎镜
    if (shardA > 4) drawOrbitingShards(r, x, y, m, bv.phase, bv.wave, 56 * sc, nShards, false, shardA);

    // 人物主体（pen alpha 让消散/淡出真正生效）
    {
        Xf xf;
        xf.tx = x; xf.ty = y; xf.sx = sc; xf.sy = sc; xf.alpha = (int)(255 * pa);
        Pen p(r, xf);
        drawFigure(p, S, ps, bv.phase);
    }

    // 前侧碎镜
    if (shardA > 4) drawOrbitingShards(r, x, y, m, bv.phase, bv.wave, 56 * sc, nShards, true, shardA);

    // 阶段三/狂暴：体表溢出的绯紫辉光 + 玻璃裂纹亮线 + 碎镜星屑
    if (bv.phase >= 2 || bv.enrage > 0.5) {
        double p2 = 0.65 + 0.35 * std::sin(bv.wave * 2.1);
        glowR(r, x, y - 44 * sc, 44 * sc, S.glowR, S.glowG, S.glowB, (int)(24 * p2 * sp * pa));
        // 体表裂纹（P3：更碎、更玻璃化；冷银裂线 + 克制绯红漏光）
        for (int k = 0; k < 4; ++k) {
            double u = hash01((unsigned)(k * 17 + 5));
            double v = hash01((unsigned)(k * 23 + 9));
            double bx = x + (u - 0.5) * 30 * sc, by = y - (18 + v * 48) * sc;
            double ang = hash01((unsigned)(k * 29 + 3)) * 3.0 - 1.5;
            double l1 = 8 + 7 * hash01((unsigned)(k * 31 + 7));
            double exx = bx + std::cos(ang) * l1, eyy = by + std::sin(ang) * l1;
            double mx = (bx + exx) * 0.5 + (hash01((unsigned)(k * 37 + 1)) - 0.5) * 8, my = (by + eyy) * 0.5 - 4;
            lineA(r, bx, by, mx, my, 246, 224, 222, (int)(126 * sp * pa * p2));
            lineA(r, mx, my, exx, eyy, 250, 246, 240, (int)(164 * sp * pa * p2));
            if (k == 0) glowR(r, mx, my, 8, 232, 96, 104, (int)(54 * sp * pa * p2));
        }
        // 碎镜星屑（环绕上飘；4 枚）
        for (int k = 0; k < 4; ++k) {
            double a2 = bv.wave * 0.8 + k * 1.05;
            double rr = (26 + 12 * std::sin(bv.wave * 1.3 + k)) * sc;
            double px2 = x + std::cos(a2) * rr, py2 = y - 46 * sc + std::sin(a2 * 1.4) * 26 * sc;
            starR(r, (int)px2, (int)py2, 2 + (k % 2), 244, 234, 234, (int)((88 + 58 * p2) * sp * pa));
            ch3::fillDiamond(r, px2, py2, 2.2, 3.0, 240, 216, 218, (int)(148 * sp * pa * p2));
        }
    }
}

// 小标签胶囊（3D 玻璃感；WARNING / 图案名 / STAGGERED / ECHO 标签）：暗底 + 倒角 + 相位描边 + 双像素字
static inline void drawPillLabel(SDL_Renderer* r, const Font& font, const char* text, double cx, double cy,
                                 Rgb col, int alpha, int scale = 1) {
    if (!text || !text[0] || alpha <= 0) return;
    alpha = alpha > 255 ? 255 : (alpha < 0 ? 0 : alpha);
    int n = (int)strlen(text);
    int cw = 11 * scale;
    int w = n * cw + 22;
    int h = 18 + (scale - 1) * 8;
    int x = (int)std::lround(cx - w * 0.5);
    int y = (int)std::lround(cy - h * 0.5);
    if (x < 4) x = 4;
    if (x + w > W - 4) x = W - 4 - w;
    if (y < 60) y = 60;
    if (y + h > 556) y = 556 - h;
    // 投影 + 暗玻璃底 + 倒角
    fillR(r, x + 2, y + 3, w, h, 2, 3, 8, alpha * 46 / 100);
    fillR(r, x, y, w, h, 9, 10, 20, alpha * 94 / 100);
    gradV(r, x + 1, y + 1, w - 2, h / 2, 34, 38, 58, 16, 18, 32, alpha * 72 / 100);
    fillR(r, x + 1, y + 1, w - 2, 2, 210, 226, 250, alpha * 40 / 100);
    fillR(r, x + 1, y + h - 2, w - 2, 2, 2, 3, 8, alpha * 85 / 100);
    // 描边
    lineA(r, x, y, x + w - 1, y, col.r, col.g, col.b, alpha * 88 / 100);
    lineA(r, x, y + h - 1, x + w - 1, y + h - 1, col.r, col.g, col.b, alpha * 52 / 100);
    lineA(r, x, y, x, y + h - 1, col.r, col.g, col.b, alpha * 70 / 100);
    lineA(r, x + w - 1, y, x + w - 1, y + h - 1, col.r, col.g, col.b, alpha * 70 / 100);
    // 两端小菱形
    ch3::fillDiamond(r, x + 6, y + h * 0.5, 2.8, 2.8, col.r, col.g, col.b, alpha);
    ch3::fillDiamond(r, x + w - 7, y + h * 0.5, 2.8, 2.8, col.r, col.g, col.b, alpha);
    ch3::fillDiamond(r, x + 6, y + h * 0.5, 1.2, 1.2, 255, 250, 240, alpha);
    // 字：先 1px 暗影，再主色（乘 alpha）
    int tx = x + 12, ty = y + (h - 7 * scale) / 2;
    for (int pass = 0; pass < 2; ++pass) {
        int ox = pass == 0 ? 1 : 0, oy = pass == 0 ? 1 : 0;
        int cr = pass == 0 ? 2 : col.r, cg = pass == 0 ? 2 : col.g, cb = pass == 0 ? 6 : col.b;
        int ca = pass == 0 ? alpha * 62 / 100 : alpha;
        for (int i = 0; i < n; ++i) {
            if (text[i] == ' ') continue;
            font.drawChar(r, text[i], tx + i * cw + ox, ty + oy, scale, 2);
            if (pass == 1) font.drawChar(r, text[i], tx + i * cw, ty, scale, 2);
        }
        (void)cr; (void)cg; (void)cb; (void)ca;
    }
}

// 圆弧（line/thick 折线近似；用于倒计时环）
static inline void drawArc3(SDL_Renderer* r, double cx, double cy, double rad, double a0, double a1, Rgb c, int a, double th) {
    if (a <= 0 || th <= 0) return;
    if (a1 < a0) { double t = a0; a0 = a1; a1 = t; }
    int segs = std::max(4, (int)((a1 - a0) * rad * 0.34));
    double px = cx + std::cos(a0) * rad, py = cy + std::sin(a0) * rad;
    for (int i = 1; i <= segs; ++i) {
        double ang = a0 + (a1 - a0) * i / segs;
        double nx = cx + std::cos(ang) * rad, ny = cy + std::sin(ang) * rad;
        if (th > 1.6) thickA(r, px, py, nx, ny, th, c.r, c.g, c.b, a);
        else lineA(r, px, py, nx, ny, c.r, c.g, c.b, a);
        px = nx; py = ny;
    }
}

// 迷你标签（克隆体头顶 ECHO）：紧凑 1x 像素字 + 暗底 + 青描边
static inline void drawMiniTag(SDL_Renderer* r, const Font& font, const char* text, double cx, double cy, Rgb col, int alpha) {
    if (!text || !text[0] || alpha <= 0) return;
    alpha = alpha > 255 ? 255 : (alpha < 0 ? 0 : alpha);
    int n = (int)strlen(text);
    int w = n * 7 + 16, h = 13;
    int x = (int)std::lround(cx - w * 0.5), y = (int)std::lround(cy - h * 0.5);
    if (x < 4) x = 4;
    if (x + w > W - 4) x = W - 4 - w;
    fillR(r, x + 1, y + 2, w, h, 2, 3, 8, alpha * 45 / 100);
    fillR(r, x, y, w, h, 8, 10, 20, alpha * 90 / 100);
    fillR(r, x + 1, y + 1, w - 2, 1, 200, 230, 250, alpha * 40 / 100);
    lineA(r, x, y, x + w - 1, y, col.r, col.g, col.b, alpha * 80 / 100);
    lineA(r, x, y + h - 1, x + w - 1, y + h - 1, col.r, col.g, col.b, alpha * 45 / 100);
    lineA(r, x, y, x, y + h - 1, col.r, col.g, col.b, alpha * 60 / 100);
    lineA(r, x + w - 1, y, x + w - 1, y + h - 1, col.r, col.g, col.b, alpha * 60 / 100);
    ch3::fillDiamond(r, x + 5, y + h * 0.5, 2.2, 2.2, col.r, col.g, col.b, alpha);
    for (int pass = 0; pass < 2; ++pass) {
        int ox = pass == 0 ? 1 : 0, oy = pass == 0 ? 1 : 0;
        SDL_SetRenderDrawColor(r, pass == 0 ? 2 : (Uint8)col.r, pass == 0 ? 2 : (Uint8)col.g, pass == 0 ? 6 : (Uint8)col.b,
                               (Uint8)(alpha * (pass == 0 ? 60 : 100) / 100));
        for (int i = 0; i < n; ++i) {
            if (text[i] == ' ') continue;
            font.drawChar(r, text[i], x + 10 + i * 7 + ox, y + 3 + oy, 1, 1);
        }
    }
}

// 克隆 / 残影（ECHO）：静紫幽灵复制体（VIOLET = 镜/回声）；脚底符文环 + 倍影 + 扫描线 +
// 生成/消散光柱；被锁定（focus）时转香槟琥珀 + 括号
static inline void drawEchoClone(SDL_Renderer* r, double cx, double cy, double phase, double timer, double life,
                                 double flash, double scale, int anim, const Mood& m, bool targeted, const Font& font) {
    double t = clamp01(life > 0 ? timer / life : 1.0);
    double appear = smooth01(clamp01(timer / 12.0));
    double vanish = 1.0 - smooth01(clamp01((timer - (life - 16.0)) / 16.0));
    double a = clamp01(appear * vanish);
    if (a <= 0.01) return;
    double baseA = (0.60 + 0.24 * (1.0 - t)) * a;
    if (targeted) baseA = std::min(1.0, baseA + 0.16);
    double bob = std::sin(anim * 0.08 + phase * 4.0) * 2.6;
    double x = cx, y = cy + bob;
    double flick = 0.82 + 0.18 * std::sin(anim * 0.35 + phase * 7.0);
    // 地面：静紫光池 + 符文环（生成时张开、消散时收拢）+ 旋转刻点
    double ringR = (targeted ? 27.0 : 22.0) * scale * (0.55 + 0.45 * appear) * (0.7 + 0.3 * vanish);
    ellipseFill(r, x, cy + 4, 27 * scale, 8 * scale, 64, 96, 160, (int)(40 * a * flick));
    ellipseRing(r, x, cy + 4, ringR, ringR * 0.36, targeted ? 255 : 178, targeted ? 214 : 212, targeted ? 156 : 248, (int)(180 * a), 28);
    ellipseRing(r, x, cy + 4, ringR * 0.62, ringR * 0.22, targeted ? 255 : 218, targeted ? 236 : 234, targeted ? 196 : 255, (int)(120 * a), 22);
    for (int k = 0; k < 8; ++k) {
        double ang = anim * 0.03 + k * ch3::PI / 4.0 + phase;
        double px = x + std::cos(ang) * ringR, py = cy + 4 + std::sin(ang) * ringR * 0.36;
        ch3::fillDiamond(r, px, py, 2.4, 2.4, targeted ? 255 : 196, targeted ? 224 : 226, targeted ? 168 : 254, (int)(190 * a));
    }
    // 生成/消散光柱 + 上升光屑
    {
        double colA = clamp01((1.0 - appear) + (1.0 - vanish)) * a;
        if (colA > 0.02) {
            fillAdd(r, (int)(x - 22 * scale), (int)(cy - 92 * scale), (int)(44 * scale), (int)(96 * scale), 96, 140, 214, (int)(32 * colA));
            SDL_Point col[4] = {{(int)(x - 20 * scale), (int)(cy - 92 * scale)}, {(int)(x + 20 * scale), (int)(cy - 92 * scale)},
                                {(int)(x + 28 * scale), (int)(cy + 4)}, {(int)(x - 28 * scale), (int)(cy + 4)}};
            polyA(r, col, 4, 148, 190, 236, (int)(26 * colA));
            for (int k = 0; k < 5; ++k) {
                double u = hash01((unsigned)(k * 17 + 3), (unsigned)(anim / 4));
                double yy = cy - (10 + u * 86) * scale;
                fillR(r, (int)(x + (hash01((unsigned)(k * 19 + 5)) - 0.5) * 44 * scale), (int)yy, 2, 3, 208, 236, 254, (int)(190 * colA));
            }
        }
    }
    // ECHO 调色：冷紫冰幽灵（VIOLET = 镜/回声；偏冷青冰，与冷银 Boss、冰白玩家、绯红敌弹清楚区分）
    FigureStyle S = heroStyle(m);
    S.bodyR = 94; S.bodyG = 126; S.bodyB = 180;
    S.bodyHiR = 190; S.bodyHiG = 224; S.bodyHiB = 250;
    S.bodyLoR = 40; S.bodyLoG = 56; S.bodyLoB = 92;
    S.trimR = 200; S.trimG = 230; S.trimB = 252;
    S.scarfR = 84; S.scarfG = 116; S.scarfB = 170;
    S.scarfHiR = 184; S.scarfHiG = 218; S.scarfHiB = 246;
    S.visorR = targeted ? 255 : 204; S.visorG = targeted ? 224 : 234; S.visorB = targeted ? 164 : 255;
    S.visorHiR = targeted ? 255 : 240; S.visorHiG = targeted ? 246 : 250; S.visorHiB = targeted ? 230 : 255;
    S.glowR = targeted ? 255 : 166; S.glowG = targeted ? 220 : 204; S.glowB = targeted ? 164 : 248;
    S.metalR = 58; S.metalG = 76; S.metalB = 116;
    S.metalHiR = 180; S.metalHiG = 212; S.metalHiB = 244;
    S.legR = 36; S.legG = 48; S.legB = 82;
    S.cannonR = 50; S.cannonG = 66; S.cannonB = 104;
    double fl = clamp01(flash);
    if (fl > 0.01) {
        S.bodyR = ilerp(S.bodyR, 255, fl); S.bodyG = ilerp(S.bodyG, 255, fl); S.bodyB = ilerp(S.bodyB, 255, fl);
        S.bodyHiR = 255; S.bodyHiG = 255; S.bodyHiB = 255;
        S.scarfR = ilerp(S.scarfR, 255, fl); S.scarfG = ilerp(S.scarfG, 255, fl); S.scarfB = ilerp(S.scarfB, 255, fl);
    }
    Pose ps;
    ps.wave = anim * 0.07 + phase * 3.0;
    ps.eye = 0.82 + 0.18 * std::sin(anim * 0.2 + phase * 5.0);
    ps.armR = 0.62 + 0.12 * std::sin(anim * 0.09 + phase * 2.0);
    ps.aimAngle = phase * 2.0 + 0.6 + std::sin(anim * 0.05 + phase) * 0.35;
    ps.armL = 0.15;
    ps.lean = std::sin(anim * 0.06 + phase * 2.0) * 2.0;
    ps.flash = 0.0;
    ps.alpha = 1.0;
    // 倍影（左右错位 + 相位漂移，像"回声"）：1 层淡影 + 主体（减少边缘噪声）
    double gl1 = (hash01((unsigned)(anim / 7), (unsigned)(phase * 97 + 3)) - 0.5) * 6.0;
    for (int layer = 1; layer >= 0; --layer) {
        Xf xf;
        double dxo = layer == 1 ? (-4.0 + gl1) : 0.0;
        xf.tx = x + dxo;
        xf.ty = y;
        xf.sx = scale;
        xf.sy = scale;
        xf.alpha = layer == 0 ? (int)(255 * baseA) : (int)(255 * baseA * 0.32);
        Pen p(r, xf);
        Pose pp = ps;
        if (layer != 0) { pp.eye *= 0.35; pp.wave += layer * 1.3; }
        else if (fl > 0.01) { pp.flash = fl * 0.8; }
        drawFigure(p, S, pp, 0);
    }
    // 扫描线遮罩（横条；带时间相位跳变，读作"投影/全息"）
    {
        int y0 = (int)(y - 86 * scale), y1 = (int)(y + 2);
        for (int yy = y0; yy < y1; yy += 3) {
            if (((yy / 3) + (anim / 6)) % 7 == 0) continue;
            fillR(r, (int)(x - 26 * scale), yy, (int)(52 * scale), 1, 4, 4, 12, (int)(28 * a));
        }
    }
    // 脚下静紫光 + 体周辉光
    ellipseFill(r, x, cy + 4, 18 * scale, 5 * scale, 96, 138, 210, (int)(52 * a * flick));
    glowR(r, x, y - 44 * scale, 44 * scale, 124, 172, 240, (int)(26 * a * flick));
    // 目标：更亮的体环 + 四角括号（锁环/ECHO 名牌由 ch3paint::drawLockOn 叠加）
    if (targeted) {
        double pulse = 0.5 + 0.5 * std::sin(anim * 0.25);
        glowR(r, x, cy - 42 * scale, 48 * scale, 255, 214, 152, (int)(44 + 44 * pulse));
        ellipseRing(r, x, cy + 4, 29 * scale, 10 * scale, 255, 226, 172, (int)(180 + 50 * pulse), 28);
        for (int s = 0; s < 2; ++s) {
            double sx = x + (s == 0 ? -1 : 1) * 26 * scale;
            lineA(r, sx, cy - 84 * scale, sx, cy - 68 * scale, 255, 228, 176, 225);
            lineA(r, sx, cy - 84 * scale, sx + (s == 0 ? 8 : -8), cy - 84 * scale, 255, 228, 176, 225);
        }
    } else {
        int ta = (int)(215 * a);
        if (ta > 20) drawMiniTag(r, font, "ECHO", x, cy - 95 * scale, Rgb{188, 222, 252}, ta);
    }
    // 受击闪白 + 冲击环
    if (fl > 0.01) {
        glowR(r, x, cy - 44 * scale, 50, 240, 242, 255, (int)(130 * fl));
        ellipseRing(r, x, cy - 44 * scale, 30 + 30 * (1 - fl), 16 + 16 * (1 - fl), 255, 255, 255, (int)(220 * fl), 26);
    }
    // 消散故障切片
    if (vanish < 0.7) {
        for (int k = 0; k < 7; ++k) {
            double yy = cy - 84 * scale + hash01((unsigned)(k * 11 + 3), (unsigned)(anim / 4)) * 82 * scale;
            double xx = x + (hash01((unsigned)(k * 13 + 9), (unsigned)(anim / 7)) - 0.5) * 34 * scale;
            int aa = (int)(150 * (1.0 - vanish / 0.7));
            fillR(r, (int)(xx - 10), (int)yy, 20, 2, 196, 228, 254, aa);
        }
    }
    (void)m;
}

// ===========================================================================
// 5. 2F 竞技场：3D 立体镜厅（"3渲2" 黑玻璃 + 冷锡银/钢 + 冰青/静紫/克制绯红；去玫瑰金）
//    ── 与探索房间同一套语法（art-palace 约定）────────────────────────────────
//      · 地板 x38..762, y84..540（碰撞 PLAY 56..744 / 84..540 不变）
//      · 北墙带 y54..96（檐口 54..64 / 墙面 64..94 / 落地影 94..106）
//      · 侧壁 x0..58 与 742..800；南唇 y540..564（top 540..552 / front 552..564）
//      · 实体 = 3D 挤出块：视觉轮廓留在碰撞矩形内（top face = 矩形减前脸 H，front face = 底部 H px）
//      · 主光左上冷青白 → 左上/上缘高光；右下冷银反光；投影落右下 (+dx,+dy)
//      · 实体：大镜基座 solid(300..500, 84..146) 被大镜玻璃(300..500, 68..154)覆盖；
//        镜前低台阶 160..184 为可行走 3D 台阶；四角镜柱 solid 40x40 H=22。
// ===========================================================================
static const double AR_L = 38.0, AR_R = 762.0, AR_T = 84.0, AR_B = 540.0;
static const double AR_MCX = 400.0, AR_MCY = 113.0, AR_MW = 248.0, AR_MH = 114.0;   // 镜框：276..524 x 56..170；玻璃 300..500 x 68..154
static const double AR_MIRROR_FEET = 150.0;   // 镜内倒影/出场起点脚底
static const double AR_STEP_Y0 = 160.0, AR_STEP_Y1 = 184.0;

static inline Rgb mix3(Rgb a, Rgb b, double t) { return mixRgb(a, b, t); }
static inline Rgb shade3(Rgb c, double k) { return mulRgb(c, k); }

// 右下投影（两层软阴影；影子不画进碰撞矩形，落在地板上）
static inline void castShadow3(SDL_Renderer* r, double x, double y, double w, double h,
                               double dx, double dy, int alpha) {
    if (alpha <= 0 || dx <= 0 || dy <= 0) return;
    SDL_Point a[4] = {{(int)std::lround(x + dx * 0.42), (int)std::lround(y + dy * 0.46)},
                      {(int)std::lround(x + w + dx * 0.42), (int)std::lround(y + dy * 0.46)},
                      {(int)std::lround(x + w + dx * 0.92), (int)std::lround(y + h + dy * 0.86)},
                      {(int)std::lround(x + dx * 0.92), (int)std::lround(y + h + dy * 0.86)}};
    SDL_Point b[4] = {{(int)std::lround(x + dx * 0.86), (int)std::lround(y + dy * 0.84)},
                      {(int)std::lround(x + w + dx * 0.86), (int)std::lround(y + dy * 0.84)},
                      {(int)std::lround(x + w + dx * 1.42), (int)std::lround(y + h + dy * 1.24)},
                      {(int)std::lround(x + dx * 1.42), (int)std::lround(y + h + dy * 1.24)}};
    polyA(r, a, 4, 3, 5, 12, (int)(alpha * 0.62));
    polyA(r, b, 4, 3, 5, 12, (int)(alpha * 0.42));
}

// 接地 AO（底部/右侧接触暗带；3 层软边）
static inline void groundAO3(SDL_Renderer* r, double x, double y, double w, double h, int alpha) {
    if (alpha <= 0) return;
    for (int k = 0; k < 3; ++k) {
        int a = alpha * (3 - k) / 3;
        int e = 1 + k * 2;
        fillR(r, (int)std::lround(x - e), (int)std::lround(y + h - 2), (int)std::lround(w + e * 2), 3 + k * 2, 2, 3, 9, a);
        fillR(r, (int)std::lround(x + w - 2), (int)std::lround(y - 1), 3 + k * 2, (int)std::lround(h + 2), 2, 3, 9, a * 3 / 5);
    }
}

// 3D 挤出块（严格在 footprint 内）：top face 梯形 + front face 渐变 + 倒角/高光/暗边 + 冷银压条
static inline void bevelBlock3(SDL_Renderer* r, double x, double y, double w, double h, double H,
                               Rgb topA, Rgb topB, Rgb frontA, Rgb frontB, Rgb rim, int rimA = 220,
                               bool molding = true, Rgb sideKey = Rgb{214, 240, 255}, int sideKeyA = 96) {
    if (!r || w < 4 || h < 4) return;
    if (H > h - 4) H = h - 4;
    if (H < 2) H = 2;
    double tY = y + h - H;
    double ins = std::min(4.0, w * 0.09);
    // 顶面：底→亮两层（后缘略亮）
    SDL_Point top[4] = {{(int)std::lround(x + ins), (int)std::lround(y)}, {(int)std::lround(x + w - ins), (int)std::lround(y)},
                        {(int)std::lround(x + w), (int)std::lround(tY)}, {(int)std::lround(x), (int)std::lround(tY)}};
    polyA(r, top, 4, topB.r, topB.g, topB.b, 255);
    SDL_Point top2[4] = {{(int)std::lround(x + ins + 2.5), (int)std::lround(y + 1.5)}, {(int)std::lround(x + w - ins - 2.5), (int)std::lround(y + 1.5)},
                         {(int)std::lround(x + w - 3), (int)std::lround(tY - 2)}, {(int)std::lround(x + 3), (int)std::lround(tY - 2)}};
    polyA(r, top2, 4, topA.r, topA.g, topA.b, 255);
    // 顶面斜向高光带（左上来光）
    if (w > 14) {
        SDL_Point hl[4] = {{(int)std::lround(x + ins + 3), (int)std::lround(y + 2)}, {(int)std::lround(x + ins + 3 + w * 0.26), (int)std::lround(y + 2)},
                           {(int)std::lround(x + 3 + w * 0.26), (int)std::lround(tY - 2)}, {(int)std::lround(x + 3), (int)std::lround(tY - 2)}};
        polyA(r, hl, 4, 232, 244, 255, 26);
    }
    // 前脸
    gradV(r, (int)std::lround(x), (int)std::lround(tY), (int)std::lround(w), (int)std::lround(H),
          frontA.r, frontA.g, frontA.b, frontB.r, frontB.g, frontB.b, 255);
    // 前脸左亮右暗 + 竖向微棱
    if (w > 10) {
        SDL_Point fl[4] = {{(int)std::lround(x), (int)std::lround(tY)}, {(int)std::lround(x + w * 0.18), (int)std::lround(tY)},
                           {(int)std::lround(x + w * 0.18), (int)std::lround(y + h)}, {(int)std::lround(x), (int)std::lround(y + h)}};
        polyA(r, fl, 4, 230, 242, 255, 26);
        SDL_Point fr[4] = {{(int)std::lround(x + w * 0.82), (int)std::lround(tY)}, {(int)std::lround(x + w), (int)std::lround(tY)},
                           {(int)std::lround(x + w), (int)std::lround(y + h)}, {(int)std::lround(x + w * 0.82), (int)std::lround(y + h)}};
        polyA(r, fr, 4, 186, 204, 228, 18);
        SDL_Point fb[4] = {{(int)std::lround(x), (int)std::lround(y + h - std::min(4.0, H * 0.4))}, {(int)std::lround(x + w), (int)std::lround(y + h - std::min(4.0, H * 0.4))},
                           {(int)std::lround(x + w), (int)std::lround(y + h)}, {(int)std::lround(x), (int)std::lround(y + h)}};
        polyA(r, fb, 4, 3, 5, 12, 120);
    }
    // 倒角线：顶面外缘冷高光、前脸顶缘亮线、左冷右暖、底暗
    lineA(r, x + ins, y, x + w - ins, y, sideKey.r, sideKey.g, sideKey.b, 150);
    lineA(r, x, tY, x + w, tY, 246, 252, 255, 150);
    lineA(r, x, tY, x, y + h, sideKey.r, sideKey.g, sideKey.b, sideKeyA);
    lineA(r, x + w - 1, tY, x + w - 1, y + h, 186, 204, 228, 80);
    lineA(r, x + 1, y + h - 1, x + w - 1, y + h - 1, 3, 4, 10, 225);
    // 顶面左右侧边斜倒角
    if (w > 12) {
        SDL_Point sl[4] = {{(int)std::lround(x + ins), (int)std::lround(y)}, {(int)std::lround(x + ins + 2), (int)std::lround(y)},
                           {(int)std::lround(x + 2), (int)std::lround(tY)}, {(int)std::lround(x), (int)std::lround(tY)}};
        polyA(r, sl, 4, 214, 240, 255, 40);
        SDL_Point sr[4] = {{(int)std::lround(x + w - ins - 2), (int)std::lround(y)}, {(int)std::lround(x + w - ins), (int)std::lround(y)},
                           {(int)std::lround(x + w), (int)std::lround(tY)}, {(int)std::lround(x + w - 2), (int)std::lround(tY)}};
        polyA(r, sr, 4, 190, 208, 230, 24);
    }
    // 冷银压条（前脸顶缘）
    if (molding && w > 8) {
        lineA(r, x + 1, tY + 1, x + w - 1, tY + 1, rim.r, rim.g, rim.b, rimA);
        lineA(r, x + 1, tY + 3, x + w - 1, tY + 3, rim.r * 55 / 100, rim.g * 55 / 100, rim.b * 55 / 100, rimA * 3 / 5);
        ch3::fillDiamond(r, x + w * 0.5, tY + 1, 2.4, 2.4, 224, 236, 248, rimA);
    }
    // 四角小倒角三角
    {
        SDL_Point c1[3] = {{(int)std::lround(x), (int)std::lround(tY)}, {(int)std::lround(x + 5), (int)std::lround(tY)}, {(int)std::lround(x), (int)std::lround(tY + 5)}};
        polyA(r, c1, 3, 246, 252, 255, 110);
        SDL_Point c2[3] = {{(int)std::lround(x + w), (int)std::lround(tY)}, {(int)std::lround(x + w - 5), (int)std::lround(tY)}, {(int)std::lround(x + w), (int)std::lround(tY + 5)}};
        polyA(r, c2, 3, 190, 208, 230, 70);
    }
}

// 体积光柱（低 alpha 梯形）
static inline void addShaft3(SDL_Renderer* r, double xTop, double yTop, double xBot, double yBot,
                             double wTop, double wBot, Rgb c, int alpha) {
    if (alpha <= 0) return;
    SDL_Point p[4] = {{(int)std::lround(xTop - wTop), (int)std::lround(yTop)}, {(int)std::lround(xTop + wTop), (int)std::lround(yTop)},
                      {(int)std::lround(xBot + wBot), (int)std::lround(yBot)}, {(int)std::lround(xBot - wBot), (int)std::lround(yBot)}};
    polyA(r, p, 4, c.r, c.g, c.b, alpha);
}

// 返回 2F 大镜的参数（镜框 248x114；玻璃 300..500 x 68..154 正好罩住基座 solid 300..500,84..146）
static inline void arenaMirrorRect(double& cx, double& cy, double& w, double& h) {
    cx = AR_MCX; cy = AR_MCY; w = AR_MW; h = AR_MH;
}

// 侧壁（x0..58 / 742..800）+ 3D 壁柱 + 立镜嵌板（冷锡银壁面；装饰密度 ~-35%）
static inline void drawArenaSideWalls(SDL_Renderer* r, const Mood& m, int anim, int dx, int dy) {
    for (int side = 0; side < 2; ++side) {
        int xw = side == 0 ? 0 : 742;
        // 墙面底：顶面（x 0..40）暗玻璃 + 内立面（x 40..58）冷暗渐变
        gradV(r, xw + dx, 56 + dy, 58, 506, 18, 24, 38, 6, 8, 16, 255);
        // 内立面（朝向房间；冷钢受光，不再有暖金反光）
        gradH(r, xw + 40 + dx, 56 + dy, 18, 506, side == 0 ? 34 : 8, side == 0 ? 42 : 10, side == 0 ? 58 : 18,
              side == 0 ? 12 : 34, side == 0 ? 16 : 42, side == 0 ? 24 : 58, 255);
        // 内立面竖向棱线（每 92px 凹槽）
        for (int y = 66; y < 556; y += 92) {
            fillR(r, xw + 40 + dx, y + dy, 18, 2, 4, 6, 12, 170);
            lineA(r, xw + 40 + dx, y + 2 + dy, xw + 58 + dx, y + 2 + dy, 190, 210, 232, 38);
        }
        // 外顶面嵌板纹（菱形 + 细线；每 92px 一组）
        for (int y = 84; y < 552; y += 92) {
            int xm = xw + 20 + dx;
            ch3::fillDiamond(r, xm, y + dy, 6, 10, 12, 16, 28, 255);
            ch3::fillDiamond(r, xm, y + dy, 3.4, 6, 76, 90, 112, 150);
            ch3::fillDiamond(r, xm, y + dy, 1.8, 2.8, m.pri.r, m.pri.g, m.pri.b, 120);
            lineA(r, xw + 6 + dx, y + 34 + dy, xw + 36 + dx, y + 34 + dy, 168, 186, 208, 34);
        }
        // 壁柱（每 124px 一根；顶面+前脸+柱头）
        for (int y = 76; y <= 450; y += 124) {
            double px = side == 0 ? 4 : 748;
            double py = y;
            // 柱身（内嵌于侧壁 4..42；冷石板）
            bevelBlock3(r, px + dx, py + dy + 10, 38, 78, 12,
                        Rgb{58, 68, 86}, Rgb{28, 34, 48}, Rgb{44, 52, 68}, Rgb{14, 18, 30},
                        Rgb{176, 194, 214}, 185, true);
            // 柱头（冷锡块）
            fillR(r, (int)(px + 1) + dx, (int)py + dy, 44, 11, 38, 46, 60, 255);
            lineA(r, px + 2 + dx, py + dy + 1, px + 44 + dx, py + dy + 1, 204, 218, 234, 210);
            lineA(r, px + 2 + dx, py + dy + 10, px + 44 + dx, py + dy + 10, 88, 102, 122, 220);
            ch3::fillDiamond(r, px + 21 + dx, py + dy + 5, 4.4, 3.6, m.pri.r, m.pri.g, m.pri.b, 190);
            glowR(r, px + 21 + dx, py + dy + 5, 10, m.pri.r, m.pri.g, m.pri.b, 38);
            // 柱身冷银线 + 相位晶槽
            lineA(r, px + 10 + dx, py + dy + 18, px + 10 + dx, py + dy + 80, 176, 194, 214, 115);
            lineA(r, px + 34 + dx, py + dy + 18, px + 34 + dx, py + dy + 80, 176, 194, 214, 115);
            ch3::fillDiamond(r, px + 21 + dx, py + dy + 48, 3.6, 8, m.pri.r, m.pri.g, m.pri.b, 170);
            glowR(r, px + 21 + dx, py + dy + 48, 11, m.pri.r, m.pri.g, m.pri.b, 42);
        }
        // 立镜嵌板（壁柱之间；3 块/侧；冷银框 + 镜面 + 相位反光）
        for (int k = 0; k < 3; ++k) {
            double my0 = 168 + k * 124.0;
            double mx0 = side == 0 ? 11 : 757;
            gradV(r, (int)(mx0 + dx), (int)(my0 + dy), 28, 28, 26, 34, 52, 8, 10, 22, 255);
            lineA(r, mx0 + dx, my0 + dy, mx0 + 28 + dx, my0 + dy, 186, 204, 224, 200);
            lineA(r, mx0 + dx, my0 + 28 + dy, mx0 + 28 + dx, my0 + 28 + dy, 186, 204, 224, 200);
            lineA(r, mx0 + dx, my0 + dy, mx0 + dx, my0 + 28 + dy, 186, 204, 224, 200);
            lineA(r, mx0 + 28 + dx, my0 + dy, mx0 + 28 + dx, my0 + 28 + dy, 186, 204, 224, 200);
            double pl = 0.5 + 0.5 * std::sin(anim * 0.045 + k * 1.3 + side * 2.0);
            glowR(r, mx0 + 14 + dx, my0 + 14 + dy, 18, m.pri.r, m.pri.g, m.pri.b, (int)(12 + 18 * pl));
            SDL_Point rp[4] = {{(int)(mx0 + 5 + dx), (int)(my0 + 4 + dy)}, {(int)(mx0 + 12 + dx), (int)(my0 + 4 + dy)},
                               {(int)(mx0 + 2 + dx), (int)(my0 + 24 + dy)}, {(int)(mx0 - 5 + dx), (int)(my0 + 24 + dy)}};
            polyA(r, rp, 4, 190, 212, 240, 22);
            ch3::fillDiamond(r, mx0 + 14 + dx, my0 + 14 + dy, 2.6, 4.4, m.pri.r, m.pri.g, m.pri.b, 145);
        }
        // 侧壁内缘高光 / 冷银压条 / 落地 AO
        int ex = side == 0 ? 56 : 744;
        lineA(r, ex + dx, 58 + dy, ex + dx, 558 + dy, 220, 232, 246, 105);
        lineA(r, ex + (side == 0 ? -2 : 2) + dx, 58 + dy, ex + (side == 0 ? -2 : 2) + dx, 558 + dy, 132, 150, 170, 165);
        lineA(r, ex + (side == 0 ? -4 : 4) + dx, 58 + dy, ex + (side == 0 ? -4 : 4) + dx, 558 + dy, 12, 16, 28, 230);
        // 地板侧缘 AO（贴墙暗带；5 条竖带渐隐）
        for (int k = 0; k < 5; ++k) {
            int xx = side == 0 ? 56 + k * 8 : 722 + k * 8;
            int aa = side == 0 ? 118 - k * 23 : 17 + k * 23;
            fillR(r, xx + dx, 88 + dy, 8, 452, 2, 3, 9, aa);
        }
        // 顶角（北墙与侧壁交会）暗角
        fillR(r, side == 0 ? 0 : 742, 54, 58, 14, 8, 10, 18, 255);
    }
}

// 北墙带（y54..96）+ 两侧壁龛镜 + 壁柱 + 垂幔 + 冷晶壁灯 + 落地影（冷锡银，减饰）
static inline void drawArenaNorthWall(SDL_Renderer* r, const Mood& m, int anim, int dx, int dy) {
    // 檐口顶面
    fillR(r, 0, 54 + dy, W, 10, 22, 28, 40, 255);
    lineA(r, 0, 56 + dy, W, 56 + dy, 194, 210, 226, 170);
    lineA(r, 0, 62 + dy, W, 62 + dy, 82, 96, 114, 225);
    // 墙面（y64..94）
        gradV(r, 0, 64 + dy, W, 30, 25, 32, 49, 9, 13, 25, 255);
    // 墙面竖向嵌板接缝（每 104px，减量）
    for (int x = 64; x < 760; x += 104) {
        if (x > 236 && x < 564) continue;
        lineA(r, x + dx, 66 + dy, x + dx, 92 + dy, 4, 6, 12, 200);
        lineA(r, x + 1 + dx, 66 + dy, x + 1 + dx, 92 + dy, 150, 168, 194, 34);
    }
    // 两侧壁龛立镜（x 82..236 / 564..718）
    for (int side = 0; side < 2; ++side) {
        double x0 = side == 0 ? 82 : 564, x1 = side == 0 ? 236 : 718;
        // 凹龛
        gradV(r, (int)x0 + dx, 66 + dy, (int)(x1 - x0), 26, 10, 14, 26, 28, 34, 54, 255);
        // 镜面斜反光
        SDL_Point rp[4] = {{(int)(x0 + 14 + dx), 68 + dy}, {(int)(x0 + 40 + dx), 68 + dy}, {(int)(x0 + 10 + dx), 91 + dy}, {(int)(x0 - 16 + dx), 91 + dy}};
        polyA(r, rp, 4, 180, 204, 240, 26);
        SDL_Point rp2[4] = {{(int)(x0 + 96 + dx), 68 + dy}, {(int)(x0 + 110 + dx), 68 + dy}, {(int)(x0 + 84 + dx), 91 + dy}, {(int)(x0 + 70 + dx), 91 + dy}};
        polyA(r, rp2, 4, 220, 232, 250, 14);
        // 镜中相位微光（克制；不再放暖烛倒影）
        double pl = 0.5 + 0.5 * std::sin(anim * 0.05 + side * 2.2);
        glowR(r, (x0 + x1) * 0.5 + dx, 80 + dy, 44, m.pri.r, m.pri.g, m.pri.b, (int)(9 + 10 * pl));
        for (int k = 0; k < 2; ++k) {
            double fx = x0 + 44 + k * 66, fy = 76 + (k % 2) * 7;
            double tw = 0.55 + 0.45 * std::sin(anim * 0.07 + k * 1.9 + side);
            fillR(r, (int)(fx + dx), (int)(fy + dy), 2, 2, 164, 192, 224, (int)((24 + 30 * tw) * 0.8));
        }
        // 冷银镜框
        lineA(r, x0 + dx, 66 + dy, x1 + dx, 66 + dy, 146, 162, 184, 135);
        lineA(r, x0 + dx, 92 + dy, x1 + dx, 92 + dy, 146, 162, 184, 135);
        lineA(r, x0 + dx, 66 + dy, x0 + dx, 92 + dy, 146, 162, 184, 135);
        lineA(r, x1 + dx, 66 + dy, x1 + dx, 92 + dy, 146, 162, 184, 135);
        lineA(r, x0 + 2 + dx, 68 + dy, x1 - 2 + dx, 68 + dy, 196, 210, 230, 32);
        // 竖向框桴（分三格）
        for (int k = 1; k <= 2; ++k) {
            double xx = x0 + (x1 - x0) * k / 3.0;
            lineA(r, xx + dx, 66 + dy, xx + dx, 92 + dy, 130, 146, 168, 115);
            lineA(r, xx + 1 + dx, 66 + dy, xx + 1 + dx, 92 + dy, 8, 10, 20, 200);
        }
    }
    // 中央拱形凹龛（大镜之后；冷锡衬底与冷银拱线）
    {
        fillR(r, 252 + dx, 62 + dy, 296, 34, 6, 9, 18, 255);
        for (int k = 0; k < 2; ++k) {
            int yy = 65 + k * 10 + dy;
            lineA(r, 262 + k * 6 + dx, yy, 538 - k * 6 + dx, yy, 188, 204, 222, 120 - k * 46);
        }
        // 拱侧卷草（冷银；2 枚/侧）
        for (int s = 0; s < 2; ++s) {
            double sx = s == 0 ? 266 : 534;
            for (int k = 0; k < 2; ++k) {
                ch3::ring(r, sx + dx, (72 + k * 10) + dy, 3.0 + k, 180, 198, 218, 140, 12);
            }
        }
    }
    // 壁柱（x 38..64 / 236..262 / 538..564 / 736..762；冷石挤出）
    for (int i = 0; i < 4; ++i) {
        double px = i == 0 ? 38 : (i == 1 ? 236 : (i == 2 ? 538 : 736));
        double pw = 26;
        bevelBlock3(r, px + dx, 58 + dy, pw, 40, 10,
                    Rgb{60, 70, 88}, Rgb{30, 36, 50}, Rgb{46, 54, 70}, Rgb{14, 18, 30},
                    Rgb{182, 200, 220}, 190, true);
        fillR(r, (int)(px - 2) + dx, 55 + dy, (int)pw + 4, 10, 40, 48, 62, 255);
        lineA(r, px - 1 + dx, 56 + dy, px + pw + 1 + dx, 56 + dy, 166, 182, 202, 155);
        lineA(r, px - 1 + dx, 64 + dy, px + pw + 1 + dx, 64 + dy, 68, 82, 100, 215);
        ch3::fillDiamond(r, px + pw * 0.5 + dx, 60 + dy, 3.4, 3.4, m.pri.r, m.pri.g, m.pri.b, 155);
        ch3::fillDiamond(r, px + pw * 0.5 + dx, 82 + dy, 2.6, 5.0, m.pri.r, m.pri.g, m.pri.b, 140);
        glowR(r, px + pw * 0.5 + dx, 82 + dy, 9, m.pri.r, m.pri.g, m.pri.b, 20);
    }
    // 垂幔（x=150 / 650；深紫墨 + 冷银边 + 相位晶；落在墙面带内，不垂入可行走区）
    for (int side = 0; side < 2; ++side) {
        double bx = side == 0 ? 150 : 650;
        SDL_Point bn[6] = {{(int)(bx - 13 + dx), 65 + dy}, {(int)(bx + 13 + dx), 65 + dy}, {(int)(bx + 15 + dx), 90 + dy},
                           {(int)(bx + 7 + dx), 95 + dy}, {(int)(bx + dx), 89 + dy}, {(int)(bx - 7 + dx), 95 + dy}};
        polyA(r, bn, 6, 42, 36, 68, 255);
        polyA(r, bn, 6, 0, 0, 0, 54);
        lineA(r, bx - 13 + dx, 65 + dy, bx + 13 + dx, 65 + dy, 158, 172, 194, 165);
        lineA(r, bx - 13 + dx, 65 + dy, bx - 7 + dx, 94 + dy, 136, 152, 174, 128);
        lineA(r, bx + 13 + dx, 65 + dy, bx + 7 + dx, 94 + dy, 136, 152, 174, 128);
        lineA(r, bx - 6 + dx, 70 + dy, bx - 3 + dx, 86 + dy, 118, 110, 166, 88);
        lineA(r, bx + 6 + dx, 70 + dy, bx + 3 + dx, 86 + dy, 118, 110, 166, 88);
        ch3::fillDiamond(r, bx + dx, 76 + dy, 3.2, 4.8, 150, 166, 188, 165);
        ch3::fillDiamond(r, bx + dx, 76 + dy, 1.6, 2.4, m.pri.r, m.pri.g, m.pri.b, 170);
        fillR(r, (int)(bx - 16 + dx), 62 + dy, 32, 4, 28, 34, 48, 255);
        lineA(r, bx - 16 + dx, 62 + dy, bx + 16 + dx, 62 + dy, 162, 176, 198, 160);
    }
    // 冷晶壁灯（x=100/700 × y=84；替换旧暖烛；冷晶 + 低光晕）
    for (int side = 0; side < 2; ++side) {
        double bx = side == 0 ? 100 : 700;
        double by = 82;
        fillR(r, (int)(bx - 7 + dx), (int)(by + 4 + dy), 14, 4, 28, 34, 48, 255);
        lineA(r, bx - 7 + dx, by + 4 + dy, bx + 7 + dx, by + 4 + dy, 158, 174, 196, 160);
        fillR(r, (int)(bx - 2 + dx), (int)(by - 4 + dy), 4, 8, 54, 66, 84, 255);
        double fl = 0.72 + 0.28 * std::sin(anim * 0.14 + side * 2.1);
        glowR(r, bx + dx, by - 10 + dy, 22, 146, 184, 224, (int)(22 * fl));
        ch3::fillDiamond(r, bx + dx, by - 10 + dy, 2.8, 5.8, 150, 186, 222, (int)(162 * fl));
        ch3::fillDiamond(r, bx + dx, by - 10 + dy, 1.3, 2.8, 208, 224, 242, (int)(178 * fl));
    }
    // 墙脚压条 + 落地影（渐变盖到地板 y96..110）
    lineA(r, 0, 92 + dy, W, 92 + dy, 156, 172, 194, 140);
    lineA(r, 0, 94 + dy, W, 94 + dy, 10, 13, 24, 245);
    for (int k = 0; k < 6; ++k) {
        fillR(r, 0, 94 + k + dy, W, 2, 2, 3, 9, 140 - k * 22);
    }
}

// 地板（x38..762, y84..540）：抛光黑玻璃 + 透视砖 + 中央走道 + 八角冷银/相位嵌纹 + 镜光池/倒影
static inline void drawArenaFloor(SDL_Renderer* r, const Mood& m, int anim, int dx, int dy) {
    SDL_Rect clip = {(int)AR_L + dx, (int)AR_T + dy, (int)(AR_R - AR_L), (int)(AR_B - AR_T)};
    SDL_RenderSetClipRect(r, &clip);
    // 底色：北冷海军蓝 → 南深墨；P3（m.energy→1）保持暗黑，只带极轻的绯红吸收（保证红 Boss/激光/玩家可读）
    {
        int tr = ilerp(21, 14, m.energy), tg = ilerp(27, 12, m.energy), tb = ilerp(44, 23, m.energy);
        int br = ilerp(8, 5, m.energy), bg = ilerp(11, 4, m.energy), bb = ilerp(21, 12, m.energy);
        gradV(r, (int)AR_L + dx, (int)AR_T + dy, (int)(AR_R - AR_L), (int)(AR_B - AR_T), tr, tg, tb, br, bg, bb, 255);
    }
    // 北部相位冷光染（只在北墙/镜前一带，克制；P3 不染整屏）
    {
        int a = (int)(6 + 5 * m.energy);
        fillAdd(r, (int)AR_L + dx, (int)AR_T + dy, (int)(AR_R - AR_L), 130, m.pri.r, m.pri.g, m.pri.b, a);
    }
    // 透视砖缝：放射线（VP 400,60；15 → 11 条）+ 横向带（减量、降对比）
    for (int i = 0; i <= 10; ++i) {
        double t = (double)i / 10.0;
        double xb = -220 + t * 1240.0;
        double x0 = 400 + (xb - 400) * 0.42;
        lineA(r, x0 + dx, AR_T + dy, xb + dx, AR_B + dy, 148, 164, 192, 18);
        lineA(r, x0 + 1 + dx, AR_T + dy, xb + 1 + dx, AR_B + dy, 4, 6, 13, 40);
    }
    static const int rows[5] = {84, 110, 156, 226, 330};
    for (int i = 0; i < 5; ++i) {
        double yy = rows[i] + dy;
        lineA(r, AR_L + dx, yy, AR_R + dx, yy, 150, 166, 192, i == 0 ? 72 : 16);
        lineA(r, AR_L + dx, yy + 1, AR_R + dx, yy + 1, 4, 6, 13, 52);
    }
    // 中央走道（y184..540, x330..470）：黑曜 + 冷银边 + 菱形嵌纹（减半）
    {
        int rx0 = 332 + dx, rw = 136;
        gradV(r, rx0, 184 + dy, rw, 356, 20, 28, 46, 8, 12, 24, 235);
        fillAdd(r, rx0, 184 + dy, rw, 356, m.pri.r, m.pri.g, m.pri.b, 8);
        lineA(r, rx0, 184 + dy, rx0, 540 + dy, 152, 168, 190, 100);
        lineA(r, rx0 + rw, 184 + dy, rx0 + rw, 540 + dy, 152, 168, 190, 100);
        lineA(r, rx0 + 3, 184 + dy, rx0 + 3, 540 + dy, 196, 210, 232, 32);
        lineA(r, rx0 + rw - 3, 184 + dy, rx0 + rw - 3, 540 + dy, 72, 84, 102, 105);
        for (int y = 220; y < 536; y += 72) {
            double xm = 400 + dx, yy = y + dy;
            ch3::fillDiamond(r, xm, yy, 10, 13.6, 18, 24, 40, 200);
            ch3::fillDiamond(r, xm, yy, 7.2, 9.8, m.pri.r, m.pri.g, m.pri.b, 42);
            ch3::fillDiamond(r, xm, yy, 4.0, 5.4, 152, 168, 190, 150);
            lineA(r, xm - 24, yy, xm - 14, yy, 146, 162, 184, 78);
            lineA(r, xm + 14, yy, xm + 24, yy, 146, 162, 184, 78);
        }
    }
    // 八角形反射法阵（中心 400,362；rx 276 / ry 150）：冷银外环 + 相位内环 + 放射 + 中心镜纹（减环降噪）
    {
        double cx = 400 + dx, cy = 362 + dy, rx = 276, ry = 150;
        // 八角暗底
        SDL_Point oct[8];
        for (int i = 0; i < 8; ++i) {
            double a = ch3::PI / 8.0 + i * ch3::PI / 4.0;
            oct[i].x = (int)std::lround(cx + std::cos(a) * rx);
            oct[i].y = (int)std::lround(cy + std::sin(a) * ry);
        }
        polyA(r, oct, 8, 8, 12, 26, 140);
        // 4 瓣扇形明暗（抛光玻璃分块；比旧版少一半）
        for (int i = 0; i < 8; i += 2) {
            double a0 = ch3::PI / 8.0 + i * ch3::PI / 4.0;
            double a1 = a0 + ch3::PI / 4.0;
            SDL_Point seg[3] = {{(int)std::lround(cx), (int)std::lround(cy)},
                                {(int)std::lround(cx + std::cos(a0) * rx * 0.92), (int)std::lround(cy + std::sin(a0) * ry * 0.92)},
                                {(int)std::lround(cx + std::cos(a1) * rx * 0.92), (int)std::lround(cy + std::sin(a1) * ry * 0.92)}};
            polyA(r, seg, 3, 56, 68, 98, 30);
        }
        // 外环：冷银 2 圈 + 相位 1 圈（旧版 3 外环 + 4 相位环 → 3 圈）
        ellipseRing(r, cx, cy, rx, ry, 150, 166, 188, 150, 56);
        ellipseRing(r, cx, cy, rx - 5, ry - 3, 196, 210, 232, 72, 56);
        ellipseRing(r, cx, cy, rx * 0.86, ry * 0.86, m.pri.r, m.pri.g, m.pri.b, (int)(32 + 20 * m.energy + 6 * std::sin(anim * 0.05)), 48);
        // 放射线 + 刻度（16 → 8，刻度减半）
        for (int i = 0; i < 8; ++i) {
            double a = i * ch3::PI / 4.0 + 0.10;
            double x0 = cx + std::cos(a) * rx * 0.22, y0 = cy + std::sin(a) * ry * 0.22;
            double x1 = cx + std::cos(a) * rx * 0.86, y1 = cy + std::sin(a) * ry * 0.86;
            lineA(r, x0, y0, x1, y1, m.pri.r, m.pri.g, m.pri.b, (int)(11 + 11 * m.energy));
            if (i % 2 == 0) {
                double xm = cx + std::cos(a) * rx * 0.78, ym = cy + std::sin(a) * ry * 0.78;
                ch3::fillDiamond(r, xm, ym, 3.2, 4.2, 150, 166, 188, 140);
                ch3::fillDiamond(r, xm, ym, 1.4, 1.9, m.hi.r, m.hi.g, m.hi.b, 165);
            }
        }
        // 中心镜纹徽记：菱形之眼 + 8 芒星 + 相位光（克制）
        {
            double pulse = 0.6 + 0.4 * std::sin(anim * 0.045);
            for (int i = 0; i < 8; ++i) {
                double a = (double)anim * 0.008 + i * ch3::PI / 4.0;
                double len = (i % 2 == 0) ? 68 : 40;
                lineA(r, cx, cy, cx + std::cos(a) * len, cy + std::sin(a) * len * 0.52,
                      m.hi.r, m.hi.g, m.hi.b, (int)((24 + 20 * pulse) * (0.55 + 0.45 * m.energy)));
            }
            ellipseRing(r, cx, cy, 52, 27, 152, 168, 190, 118, 36);
            ellipseRing(r, cx, cy, 42, 22, m.pri.r, m.pri.g, m.pri.b, (int)(54 + 30 * pulse), 32);
            ch3::fillDiamond(r, cx, cy, 36, 19, (int)(m.pri.r * 0.30), (int)(m.pri.g * 0.30), (int)(m.pri.b * 0.30), 180);
            ch3::fillDiamond(r, cx, cy, 25, 12.6, m.pri.r, m.pri.g, m.pri.b, (int)(56 + 34 * pulse));
            ch3::fillDiamond(r, cx, cy, 11, 5.6, m.hi.r, m.hi.g, m.hi.b, (int)(100 + 36 * pulse));
            glowR(r, cx, cy, 54, m.pri.r, m.pri.g, m.pri.b, (int)(10 + 12 * pulse + 7 * m.energy));
        }
    }
    // 地板镜面反光：斜向玻璃高光带（一条极淡）+ 镜光池 + 吊灯冷光池（减量）
    {
        SDL_Point g1[4] = {{(int)(AR_L + dx), 480 + dy}, {(int)(AR_L + dx), 420 + dy}, {(int)(AR_R + dx), 150 + dy}, {(int)(AR_R + dx), 200 + dy}};
        polyA(r, g1, 4, 186, 206, 236, 6);
        // 大镜光池（从台阶下沿向玩家扩散；相位色，克制）
        {
            SDL_Point pool[4] = {{294 + dx, 186 + dy}, {506 + dx, 186 + dy}, {646 + dx, 486 + dy}, {154 + dx, 486 + dy}};
            polyA(r, pool, 4, m.pri.r, m.pri.g, m.pri.b, (int)(7 + 8 * m.energy));
            SDL_Point pool2[4] = {{330 + dx, 186 + dy}, {470 + dx, 186 + dy}, {558 + dx, 430 + dy}, {242 + dx, 430 + dy}};
            polyA(r, pool2, 4, m.hi.r, m.hi.g, m.hi.b, 5);
            // 镜面竖向倒影（两道柔光柱；旧版 5 道）
            for (int k = 0; k < 2; ++k) {
                double x = 330 + k * 140.0 + std::sin(anim * 0.03 + k * 1.4) * 6;
                int a = (int)((9 + 6 * std::sin(anim * 0.06 + k * 1.9)) * (0.6 + 0.4 * m.energy));
                fillAdd(r, (int)(x + dx), 186 + dy, 15 + (k % 2) * 7, 300, m.pri.r, m.pri.g, m.pri.b, a);
            }
            // 镜光在走道上的波光（12 → 5）
            for (int i = 0; i < 5; ++i) {
                double yy = 216 + i * 30.0;
                double xx = 400 + std::sin(anim * 0.05 + i * 1.7) * (18 + i * 7);
                int a = (int)((8 + 6 * std::sin(anim * 0.08 + i * 2.1)) * (0.5 + 0.5 * m.energy));
                fillR(r, (int)(xx - 24 + dx), (int)(yy + dy), 48, 2, m.hi.r, m.hi.g, m.hi.b, a < 0 ? 0 : a);
            }
        }
        // 吊灯冷光池（冷晶为主；无暖芯；每侧 1 淡光斑 + 1 细环）
        for (int i = 0; i < 2; ++i) {
            double cx = (i == 0 ? 230 : 570) + dx, cy = 356 + dy;
            double pl = 0.6 + 0.4 * std::sin(anim * 0.05 + i * 1.7);
            ellipseFill(r, cx, cy, 72, 27, 124, 176, 214, (int)(5 * pl));
            ellipseRing(r, cx, cy, 56, 21, 148, 188, 222, (int)(16 * pl), 28);
        }
    }
    // 地板边缘：冷银细线 + 内暗边
    lineA(r, AR_L + dx, AR_T + dy, AR_R + dx, AR_T + dy, 156, 172, 194, 72);
    lineA(r, AR_L + dx, AR_T + dy, AR_L + dx, AR_B + dy, 144, 160, 182, 54);
    lineA(r, AR_R + dx, AR_T + dy, AR_R + dx, AR_B + dy, 144, 160, 182, 54);
    lineA(r, AR_L + dx, AR_B + dy, AR_R + dx, AR_B + dy, 160, 176, 198, 92);
    lineA(r, AR_L + dx, AR_B - 1 + dy, AR_R + dx, AR_B - 1 + dy, 5, 7, 14, 200);
    SDL_RenderSetClipRect(r, nullptr);
}

// 四角镜柱（碰撞矩形 40x40 → 3D 挤出 H=22；投影落右下；冷石板 + 相位晶顶）
static inline void drawArenaPillars(SDL_Renderer* r, const Mood& m, int anim, int dx, int dy) {
    for (int i = 0; i < 4; ++i) {
        double x = ((i & 1) ? 610 : 150), y = ((i & 2) ? 430 : 180);
        double w = 40, h = 40, H = 22;
        castShadow3(r, x + dx, y + dy, w, h, 15, 14, 128);
        groundAO3(r, x + dx, y + dy, w, h, 165);
        bevelBlock3(r, x + dx, y + dy, w, h, H,
                    Rgb{54 + (int)(m.energy * 8), 66, 88}, Rgb{26, 32, 46},
                    Rgb{40, 48, 64}, Rgb{12, 15, 26}, Rgb{182, 200, 220}, 195, true);
        double cx = x + w * 0.5 + dx;
        double pl = 0.72 + 0.28 * std::sin(anim * 0.06 + i * 1.7);
        // 顶面镜晶（相位色，克制）
        double topY = y + dy + 10;
        ch3::fillDiamond(r, cx, topY, 10.4, 7.0, 10, 14, 26, 255);
        ch3::fillDiamond(r, cx, topY, 7.4, 5.0, m.pri.r, m.pri.g, m.pri.b, 150);
        ch3::fillDiamond(r, cx, topY, 4.2, 2.8, m.hi.r, m.hi.g, m.hi.b, 190);
        ch3::fillDiamond(r, cx - 1, topY - 1, 1.6, 1.1, 232, 240, 252, 200);
        ellipseRing(r, cx, topY, 13.0, 8.4, 152, 170, 194, 120, 22);
        glowR(r, cx, topY, 18, m.pri.r, m.pri.g, m.pri.b, (int)(28 + 10 * pl));
        // 前脸：三条竖向凹槽 + 冷银腰带 + 相位晶缝
        double fy = y + h - H + dy;
        for (int k = 1; k <= 3; ++k) {
            double fx = x + k * 10 + dx;
            lineA(r, fx, fy + 4, fx, y + h - 3 + dy, 4, 6, 14, 180);
            lineA(r, fx + 1, fy + 4, fx + 1, y + h - 3 + dy, 184, 202, 224, 38);
        }
        lineA(r, x + 3 + dx, fy + 12, x + w - 3 + dx, fy + 12, m.pri.r, m.pri.g, m.pri.b, 175);
        fillR(r, (int)(cx - 2), (int)(fy + 5), 4, 12, m.hi.r, m.hi.g, m.hi.b, 170);
        glowR(r, cx, fy + 11, 9, m.pri.r, m.pri.g, m.pri.b, 30);
        // 柱脚冷银边
        lineA(r, x + 1 + dx, y + h - 3 + dy, x + w - 1 + dx, y + h - 3 + dy, 190, 208, 228, 170);
        // 相位色光池在柱脚
        glowR(r, cx, y + h + 8 + dy, 30, m.pri.r, m.pri.g, m.pri.b, 10);
        // 柱侧高光
        lineA(r, x + 1 + dx, y + h - H + dy, x + 1 + dx, y + h - 1 + dy, 190, 206, 230, 72);
    }
}

// 甲胄骑士像：3D 冷石座（H=16）+ 暗钢剪影骑士（只留冷银边缘光与相位盔缝；R2 减内部细节）
// 位置贴侧壁（cx 81 / 719；baseY 206 / 456），尽量避免占用可走地板。
static inline void drawKnightStatue(SDL_Renderer* r, double cx, double baseY, int face, const Mood& m, int anim, int idx) {
    double pw = 48, ph = 54;
    double px = cx - pw * 0.5, py = baseY - ph;
    // 投影 + AO + 3D 石座
    castShadow3(r, px, py, pw, ph, 14, 13, 125);
    groundAO3(r, px, py, pw, ph, 160);
    bevelBlock3(r, px, py, pw, ph, 16,
                Rgb{44, 52, 68}, Rgb{24, 30, 42}, Rgb{34, 40, 54}, Rgb{12, 15, 26},
                Rgb{150, 168, 190}, 155, true);
    // 石座正面铭牌 + 相位晶槽
    double fy = py + ph - 16;
    fillR(r, (int)(cx - 11), (int)(fy + 6), 22, 5, 14, 18, 28, 255);
    lineA(r, cx - 11, fy + 6, cx + 11, fy + 6, 146, 160, 182, 120);
    ch3::fillDiamond(r, cx, fy + 8.5, 3.2, 2.0, m.pri.r, m.pri.g, m.pri.b, 140);
    glowR(r, cx, fy + 9, 8, m.pri.r, m.pri.g, m.pri.b, 16);
    // 雕像脚底（石座顶面中心偏后）
    double feetY = py + 12;
    double dir = (face >= 0) ? 1.0 : -1.0;
    // 接触阴影（落在石座顶面）
    ellipseFill(r, cx + 2, feetY + 2, 17, 5, 4, 5, 12, 150);
    // 长戟（立在身后一侧；深金属 + 冷高光）
    {
        double hx = cx - dir * 17.0, topY = feetY - 78;
        thickA(r, hx, feetY + 2, hx, topY + 12, 2.6, 12, 12, 22, 255);
        thickA(r, hx, feetY + 2, hx, topY + 12, 1.4, 116, 126, 152, 210);
        thickA(r, hx + 1, feetY + 2, hx + 1, topY + 12, 0.9, 168, 182, 204, 80);
        // 戟头：菱形 + 月牙刃
        ch3::fillDiamond(r, hx, topY + 4, 5.2, 12.4, 112, 122, 148, 255);
        ch3::fillDiamond(r, hx - 1.2, topY + 3, 2.8, 7.2, 196, 208, 232, 210);
        ch3::fillDiamond(r, hx + 2, topY + 3, 1.8, 8.2, 150, 166, 192, 110);
        lineA(r, hx - 8, topY + 14, hx + 2, topY + 20, 158, 172, 194, 180);
        lineA(r, hx + 2, topY + 20, hx + 8, topY + 12, 158, 172, 194, 165);
        glowR(r, hx, topY + 3, 8, m.pri.r, m.pri.g, m.pri.b, 10);
    }
    // 双腿（3D 靴/胫甲）
    for (int k = 0; k < 2; ++k) {
        double lx = cx + (k == 0 ? -7.5 : 7.5);
        fillR(r, (int)(lx - 5), (int)(feetY - 22), 10, 20, 26, 28, 42, 255);
        fillR(r, (int)(lx - 5), (int)(feetY - 22), 4, 18, 50, 54, 74, 255);
        fillR(r, (int)(lx - 6), (int)(feetY - 7), 12, 8, 52, 56, 78, 255);
        lineA(r, lx - 6, feetY - 6, lx + 6, feetY - 6, 164, 178, 198, 130);
        lineA(r, lx - 6, feetY + 1, lx + 6, feetY + 1, 6, 7, 16, 230);
        ch3::fillDiamond(r, lx, feetY - 14, 3.6, 4.2, 144, 148, 168, 190);
    }
    // 躯干甲（胸甲 + 腰带 + 裙甲；直接坐标绘制）
    {
        SDL_Point torso[6] = {{(int)(cx - 15), (int)(feetY - 54)}, {(int)(cx + 15), (int)(feetY - 54)},
                              {(int)(cx + 17), (int)(feetY - 32)}, {(int)(cx + 11), (int)(feetY - 20)},
                              {(int)(cx - 11), (int)(feetY - 20)}, {(int)(cx - 17), (int)(feetY - 32)}};
        polyA(r, torso, 6, 38, 42, 58, 255);
        // 左受光面（冷青白）
        SDL_Point tl[4] = {{(int)(cx - 14), (int)(feetY - 53)}, {(int)(cx - 3), (int)(feetY - 53)},
                           {(int)(cx - 4), (int)(feetY - 23)}, {(int)(cx - 12), (int)(feetY - 23)}};
        polyA(r, tl, 4, 80, 92, 118, 255);
        // 右冷反光
        SDL_Point tr[4] = {{(int)(cx + 9), (int)(feetY - 53)}, {(int)(cx + 15), (int)(feetY - 53)},
                           {(int)(cx + 16), (int)(feetY - 33)}, {(int)(cx + 11), (int)(feetY - 23)}};
        polyA(r, tr, 4, 64, 78, 102, 110);
        // 胸甲中央脊 + 冷银边
        lineA(r, cx, feetY - 53, cx, feetY - 25, 188, 200, 224, 76);
        lineA(r, cx - 14, feetY - 53, cx + 14, feetY - 53, 160, 176, 198, 140);
        lineA(r, cx + 1, feetY - 53, cx + 1, feetY - 24, 8, 9, 20, 170);
        // 腰带 + 裙甲
        fillR(r, (int)(cx - 14), (int)(feetY - 25), 28, 5, 28, 34, 48, 255);
        lineA(r, cx - 14, feetY - 25, cx + 14, feetY - 25, 150, 166, 188, 130);
        lineA(r, cx - 14, feetY - 21, cx + 14, feetY - 21, 14, 12, 24, 230);
        for (int k = -1; k <= 1; ++k) {
            SDL_Point sk[4] = {{(int)(cx + k * 8 - 4), (int)(feetY - 20)}, {(int)(cx + k * 8 + 4), (int)(feetY - 20)},
                               {(int)(cx + k * 8 + 6), (int)(feetY - 10)}, {(int)(cx + k * 8 - 6), (int)(feetY - 10)}};
            polyA(r, sk, 4, 40, 44, 62, 255);
            lineA(r, cx + k * 8 - 4, feetY - 20, cx + k * 8 - 6, feetY - 10, 132, 146, 168, 95);
            lineA(r, cx + k * 8 + 4, feetY - 20, cx + k * 8 + 6, feetY - 10, 30, 28, 48, 200);
        }
        // 胸徽（相位镜晶）
        ch3::fillDiamond(r, cx, feetY - 42, 5.8, 7.2, 28, 30, 48, 255);
        ch3::fillDiamond(r, cx, feetY - 42, 4.0, 5.0, m.pri.r, m.pri.g, m.pri.b, 165);
        ch3::fillDiamond(r, cx - 1, feetY - 43, 1.8, 2.2, 226, 236, 250, 200);
        glowR(r, cx, feetY - 42, 10, m.pri.r, m.pri.g, m.pri.b, 20);
    }
    // 肩甲（宽大 3D 护肩）
    for (int k = 0; k < 2; ++k) {
        double sx = cx + (k == 0 ? -19 : 19);
        SDL_Point sh[5] = {{(int)(sx - 8), (int)(feetY - 55)}, {(int)(sx + 7), (int)(feetY - 58)}, {(int)(sx + 10), (int)(feetY - 47)},
                           {(int)(sx + 2), (int)(feetY - 39)}, {(int)(sx - 9), (int)(feetY - 44)}};
        polyA(r, sh, 5, 38, 44, 60, 255);
        SDL_Point shh[5] = {{(int)(sx - 6), (int)(feetY - 55)}, {(int)(sx + 6), (int)(feetY - 57)}, {(int)(sx + 7), (int)(feetY - 50)},
                            {(int)(sx + 1), (int)(feetY - 44)}, {(int)(sx - 7), (int)(feetY - 46)}};
        polyA(r, shh, 5, 80, 92, 118, 200);
        lineA(r, sx - 7, feetY - 54, sx + 6, feetY - 57, 160, 176, 200, 155);
        lineA(r, sx + 9, feetY - 46, sx + 2, feetY - 40, 104, 118, 142, 85);
        ch3::fillDiamond(r, sx, feetY - 49, 3.0, 3.6, 146, 162, 186, 140);
    }
    // 头盔（圆盔 + 面甲 T 缝 + 相位眼缝 + 盔缨）
    {
        double hy = feetY - 69;
        // 盔缨（右后飘）
        for (int k = 0; k < 4; ++k) {
            double t = k / 3.0;
            SDL_Point pl[4] = {{(int)(cx - 2 + t * 10), (int)(hy - 9 - t * 5)}, {(int)(cx + 6 + t * 12), (int)(hy - 12 - t * 7)},
                               {(int)(cx + 12 + t * 14), (int)(hy - 4 - t * 7)}, {(int)(cx + 4 + t * 10), (int)(hy - 2 - t * 4)}};
            polyA(r, pl, 4, 44 - k * 5, 50 + (int)(m.energy * 10), 70 - k * 3, 255);
            lineA(r, cx - 1 + t * 10, hy - 9 - t * 5, cx + 7 + t * 12, hy - 12 - t * 7, m.pri.r, m.pri.g, m.pri.b, 110);
        }
        // 盔体
        ch3::fillCircle(r, cx, hy, 12.5, 28, 34, 50, 255);
        ch3::fillCircle(r, cx - 3, hy - 2, 9.6, 58, 70, 94, 255);
        ch3::fillCircle(r, cx - 4, hy - 3, 6.6, 96, 110, 138, 220);
        // 面甲（暗色，朝房间侧）
        SDL_Point faceP[6] = {{(int)(cx + dir * -7), (int)(hy - 6)}, {(int)(cx + dir * 5), (int)(hy - 8)}, {(int)(cx + dir * 9), (int)(hy - 1)},
                              {(int)(cx + dir * 6), (int)(hy + 8)}, {(int)(cx + dir * -4), (int)(hy + 8)}, {(int)(cx + dir * -8), (int)(hy + 2)}};
        polyA(r, faceP, 6, 10, 12, 22, 255);
        // 眼缝相位光 + 十字透气缝
        double es = 0.65 + 0.35 * std::sin(anim * 0.07 + idx * 1.7);
        lineA(r, cx + dir * -4, hy - 1, cx + dir * 5, hy - 3, m.pri.r, m.pri.g, m.pri.b, (int)(185 * es));
        lineA(r, cx + dir * -4, hy, cx + dir * 5, hy - 2, 224, 232, 246, (int)(140 * es));
        glowR(r, cx + dir * 1, hy - 1, 10, m.pri.r, m.pri.g, m.pri.b, (int)(34 * es));
        lineA(r, cx + dir * 1, hy + 2, cx + dir * 1, hy + 6, 8, 8, 18, 230);
        // 盔顶高光 + 冷银箍
        lineA(r, cx - 8, hy - 9, cx + 3, hy - 12, 176, 190, 214, 130);
        lineA(r, cx - 12, hy + 3, cx + 12, hy + 3, 140, 156, 180, 120);
        ch3::fillDiamond(r, cx, hy - 9, 2.8, 3.4, 146, 162, 186, 165);
    }
    // 盾（前侧；冷银边 + 镜面 + 相位纹）
    {
        double shx = cx + dir * 20.0, shy = feetY - 36;
        SDL_Point shield[6] = {{(int)(shx - 10), (int)(shy - 16)}, {(int)(shx + 8), (int)(shy - 18)},
                               {(int)(shx + 12), (int)(shy - 2)}, {(int)(shx + 6), (int)(shy + 15)},
                               {(int)(shx - 7), (int)(shy + 16)}, {(int)(shx - 12), (int)(shy - 2)}};
        polyA(r, shield, 6, 22, 26, 42, 255);
        polyA(r, shield, 6, m.pri.r, m.pri.g, m.pri.b, 22);
        // 左半冷高光
        SDL_Point sl[4] = {{(int)(shx - 9), (int)(shy - 15)}, {(int)(shx - 1), (int)(shy - 17)}, {(int)(shx - 2), (int)(shy + 14)}, {(int)(shx - 7), (int)(shy + 14)}};
        polyA(r, sl, 4, 78, 90, 116, 105);
        // 冷银边
        lineA(r, shx - 10, shy - 16, shx + 8, shy - 18, 160, 176, 198, 165);
        lineA(r, shx - 10, shy - 16, shx - 12, shy - 2, 150, 166, 188, 150);
        lineA(r, shx - 12, shy - 2, shx - 7, shy + 16, 104, 118, 140, 150);
        lineA(r, shx + 8, shy - 18, shx + 12, shy - 2, 136, 152, 176, 130);
        lineA(r, shx + 12, shy - 2, shx + 6, shy + 15, 86, 100, 122, 150);
        lineA(r, shx - 7, shy + 16, shx + 6, shy + 15, 56, 66, 84, 170);
        // 镜面菱形 + 相位纹 + 高光
        ch3::fillDiamond(r, shx, shy - 2, 7.0, 10.2, 14, 16, 30, 220);
        ch3::fillDiamond(r, shx, shy - 2, 4.8, 7.2, m.pri.r, m.pri.g, m.pri.b, 150);
        ch3::fillDiamond(r, shx - 1.5, shy - 3.5, 2.2, 3.4, 226, 234, 250, 190);
        glowR(r, shx, shy - 2, 12, m.pri.r, m.pri.g, m.pri.b, 16);
    }
    // 雕像整体冷高光（左上缘）+ 冷反光（右下；只留轮廓边光）
    lineA(r, cx - 19, feetY - 56, cx - 17, feetY - 22, 190, 206, 230, 82);
    lineA(r, cx + 17, feetY - 54, cx + 17, feetY - 24, 116, 132, 158, 58);
    // 石座上的接地暗影
    ellipseFill(r, cx, feetY + 3, 22, 6, 3, 4, 10, 140);
    (void)m;
}

// 南唇（y540..564）+ 封闭镜封门（中心 400）：冷锡台唇 + 双门 + 克制绯红封印光
static inline void drawArenaSouthDoor(SDL_Renderer* r, const Mood& m, int anim, int dx, int dy) {
    // 封印色固定为克制绯红（"封锁/危险"语言；不随相位变冷青，避免读成可进入的传送门）
    Rgb sc = Rgb{206, 72, 88};
    Rgb sh = Rgb{244, 206, 200};
    (void)m;
    // 台唇顶面（540..552）+ 前脸（552..564）
    fillR(r, (int)AR_L + dx, 540 + dy, (int)(AR_R - AR_L), 12, 20, 26, 40, 255);
    lineA(r, AR_L + dx, 540 + dy, AR_R + dx, 540 + dy, 152, 168, 190, 145);
    lineA(r, AR_L + dx, 541 + dy, AR_R + dx, 541 + dy, 196, 210, 230, 58);
    gradV(r, (int)AR_L + dx, 552 + dy, (int)(AR_R - AR_L), 12, 18, 24, 36, 5, 8, 14, 255);
    lineA(r, AR_L + dx, 552 + dy, AR_R + dx, 552 + dy, 146, 162, 184, 112);
    for (int k = 0; k < 5; ++k) fillR(r, (int)AR_L + dx + k * 2, 552 + k + dy, (int)(AR_R - AR_L) - k * 4, 2, 2, 3, 9, 110 - k * 16);
    // 两侧小壁柱（门框；冷石板）
    for (int s = 0; s < 2; ++s) {
        double px = s == 0 ? 334 : 452;
        castShadow3(r, px + dx, 526 + dy, 14, 38, 8, 6, 90);
        bevelBlock3(r, px + dx, 526 + dy, 14, 38, 10,
                    Rgb{62, 72, 90}, Rgb{30, 36, 50}, Rgb{48, 56, 72}, Rgb{14, 18, 30},
                    Rgb{184, 202, 222}, 190, true);
        ch3::fillDiamond(r, px + 7 + dx, 542 + dy, 3.0, 5.0, sc.r, sc.g, sc.b, 145);
        glowR(r, px + 7 + dx, 542 + dy, 9, sc.r, sc.g, sc.b, 22);
    }
    // 门楣拱（3D 块；冷石）
    castShadow3(r, 342 + dx, 520 + dy, 116, 16, 9, 8, 80);
    bevelBlock3(r, 342 + dx, 520 + dy, 116, 16, 8,
                Rgb{64, 74, 92}, Rgb{32, 38, 52}, Rgb{50, 58, 74}, Rgb{14, 18, 30},
                Rgb{188, 206, 226}, 195, true);
    ch3::fillDiamond(r, 400 + dx, 528 + dy, 9, 6.4, 30, 36, 54, 255);
    ch3::fillDiamond(r, 400 + dx, 528 + dy, 5.0, 3.8, sc.r, sc.g, sc.b, 185);
    ch3::fillDiamond(r, 400 + dx, 528 + dy, 2.2, 1.7, 232, 228, 226, 195);
    glowR(r, 400 + dx, 528 + dy, 13, sc.r, sc.g, sc.b, 38);
    // 双门扇（黑玻璃 + 冷银框；中缝发光）
    for (int s = 0; s < 2; ++s) {
        double x0 = s == 0 ? 350 : 402, x1 = s == 0 ? 398 : 450;
        double y0 = 534, y1 = 560;
        gradV(r, (int)x0 + dx, (int)y0 + dy, (int)(x1 - x0), (int)(y1 - y0), 22, 30, 48, 6, 9, 18, 255);
        SDL_Point rp[4] = {{(int)(x0 + 8 + dx), (int)(y0 + 3 + dy)}, {(int)(x0 + 18 + dx), (int)(y0 + 3 + dy)},
                           {(int)(x0 + 4 + dx), (int)(y1 - 3 + dy)}, {(int)(x0 - 6 + dx), (int)(y1 - 3 + dy)}};
        polyA(r, rp, 4, 190, 210, 240, 22);
        lineA(r, x0 + dx, y0 + dy, x1 + dx, y0 + dy, 156, 172, 194, 160);
        lineA(r, x0 + dx, y1 + dy, x1 + dx, y1 + dy, 156, 172, 194, 160);
        lineA(r, x0 + dx, y0 + dy, x0 + dx, y1 + dy, 156, 172, 194, 160);
        lineA(r, x1 + dx, y0 + dy, x1 + dx, y1 + dy, 156, 172, 194, 160);
        // 门板镜晶
        ch3::fillDiamond(r, (x0 + x1) * 0.5 + dx, 543 + dy, 10, 14, 26, 32, 52, 235);
        ch3::fillDiamond(r, (x0 + x1) * 0.5 + dx, 543 + dy, 6.4, 9.0, sc.r, sc.g, sc.b, 120);
        ch3::fillDiamond(r, (x0 + x1) * 0.5 + dx - 1, 543 + dy, 2.8, 4.0, 232, 228, 226, 170);
        // 横向冷银带
        lineA(r, x0 + 4 + dx, 553 + dy, x1 - 4 + dx, 553 + dy, 182, 198, 218, 160);
        lineA(r, x0 + 4 + dx, 555 + dy, x1 - 4 + dx, 555 + dy, 72, 84, 102, 190);
    }
    // 中缝封印光 + 锁链（克制绯红）
    {
        double pl = 0.65 + 0.35 * std::sin(anim * 0.08);
        fillAdd(r, 398 + dx, 534 + dy, 4, 26, sh.r, sh.g, sh.b, (int)(64 * pl));
        lineA(r, 400 + dx, 534 + dy, 400 + dx, 560 + dy, 234, 224, 220, (int)(150 * pl));
        // 封印大菱形（跨中缝）
        ch3::fillDiamond(r, 400 + dx, 547 + dy, 14, 15, 26, 28, 44, 255);
        ch3::fillDiamond(r, 400 + dx, 547 + dy, 10.4, 11.4, sc.r, sc.g, sc.b, 195);
        ch3::fillDiamond(r, 400 + dx, 547 + dy, 6.4, 7.0, 236, 224, 218, 205);
        ch3::fillDiamond(r, 400 + dx, 547 + dy, 2.8, 3.2, sc.r, sc.g, sc.b, 230);
        glowR(r, 400 + dx, 547 + dy, 22, sc.r, sc.g, sc.b, (int)((40 + 26 * pl)));
        ellipseRing(r, 400 + dx, 547 + dy, 20, 15, sh.r, sh.g, sh.b, (int)(84 * pl), 26);
        // 左右小锁链（冷钢）
        lineA(r, 360 + dx, 538 + dy, 396 + dx, 546 + dy, 132, 148, 170, 125);
        lineA(r, 404 + dx, 546 + dy, 440 + dx, 538 + dy, 132, 148, 170, 125);
        for (int k = 0; k < 2; ++k) {
            ch3::fillDiamond(r, 368 + k * 10 + dx, 540 + k * 2.4 + dy, 2.0, 2.0, 150, 166, 188, 160);
            ch3::fillDiamond(r, 432 - k * 10 + dx, 540 + k * 2.4 + dy, 2.0, 2.0, 150, 166, 188, 160);
        }
    }
    // 台唇上的门影 + 封条微光
    glowR(r, 400 + dx, 560 + dy, 50, sc.r, sc.g, sc.b, 14);
}

// 中央垂晶（(400,250) 上方；在 Boss 身后：冷银链 + 冷银环 + 6 冰晶坠 + 低冷光，克制不压剪影）
static inline void drawArenaCenterHanging(SDL_Renderer* r, const Mood& m, int anim, int dx, int dy) {
    double cx = 400 + dx, cy = 238 + dy;
    double pl = 0.6 + 0.4 * std::sin(anim * 0.04);
    // 链（3 环）
    thickA(r, cx, 56 + dy, cx, cy - 20, 1.8, 10, 14, 24, 225);
    thickA(r, cx, 56 + dy, cx, cy - 20, 0.8, 144, 160, 182, 120);
    for (int k = 0; k < 3; ++k) {
        double yy = 72 + k * 52.0 + dy;
        ellipseRing(r, cx, yy, 4.0, 2.6, 148, 164, 186, 110, 10);
    }
    // 冷银环（俯视椭圆）
    ellipseRing(r, cx, cy - 18, 28, 8.6, 150, 166, 188, 160, 30);
    ellipseRing(r, cx, cy - 18, 20, 6.2, 190, 204, 224, 90, 26);
    ellipseFill(r, cx, cy - 18, 24, 6.6, 10, 14, 26, 185);
    // 4 颗冰晶坠（冷青白 + 相位微光；不再有暖烛）
    for (int i = 0; i < 4; ++i) {
        double a = i * 2.0 * ch3::PI / 4.0 + anim * 0.008;
        double px = cx + std::cos(a) * 27, py = cy - 18 + std::sin(a) * 8.4;
        double fl = 0.65 + 0.35 * std::sin(anim * 0.12 + i * 1.9);
        double len = 9 + 4 * std::sin(anim * 0.07 + i * 1.1);
        ch3::fillDiamond(r, px, py + len, 2.4, len * 0.82, 146, 194, 230, 165);
        ch3::fillDiamond(r, px, py + len * 0.72, 1.1, len * 0.40, 214, 228, 246, 185);
        glowR(r, px, py + len, 7, 128, 186, 230, (int)(22 * fl));
    }
    glowR(r, cx, cy - 14, 38, 128, 184, 224, (int)(11 * pl));
    // 相位冷补光（克制）
    glowR(r, cx, cy - 10, 26, m.pri.r, m.pri.g, m.pri.b, (int)(8 * pl));
}

// 吊灯（前景过顶件；位于 (230,300)/(570,300)）：冷银链 + 冰晶环 + 6 垂晶；无暖烛/金辉（不遮演员）
static inline void drawChandeliers(SDL_Renderer* r, const Mood& m, int anim, int dx, int dy, const ch3::Ch3View& v) {
    (void)v;
    for (int side = 0; side < 2; ++side) {
        double cx = (side == 0 ? 230 : 570) + dx;
        double cy = 296 + dy;
        double pl = 0.58 + 0.42 * std::sin(anim * 0.05 + side * 1.7);
        // 链条（3 环）
        thickA(r, cx, 56 + dy, cx, cy - 26, 1.9, 10, 14, 24, 225);
        thickA(r, cx, 56 + dy, cx, cy - 26, 0.9, 146, 160, 182, 120);
        for (int k = 0; k < 3; ++k) {
            double yy = 72 + k * 60.0 + dy;
            if (yy > cy - 32) break;
            ellipseRing(r, cx, yy, 4.2, 2.8, 148, 164, 186, 110, 10);
        }
        // 灯环（俯视椭圆；冷锡 + 冷银边）
        ellipseFill(r, cx, cy - 20, 30, 10, 9, 12, 22, 200);
        ellipseRing(r, cx, cy - 20, 34, 12, 152, 168, 190, 165, 34);
        ellipseRing(r, cx, cy - 20, 28, 9.4, 194, 208, 228, 100, 30);
        // 水晶垂饰（4 枚冷青白；无暖烛）
        for (int i = 0; i < 4; ++i) {
            double a = i * 2.0 * ch3::PI / 4.0 + anim * 0.006 + side * 0.4;
            double px = cx + std::cos(a) * 33, py = cy - 20 + std::sin(a) * 11.6;
            double fl = 0.65 + 0.35 * std::sin(anim * 0.13 + i * 1.9 + side);
            double len = 11 + 5 * std::sin(anim * 0.07 + i * 1.1 + side);
            ch3::fillDiamond(r, px, py + len + 3, 2.5, len * 0.86, 144, 192, 230, 168);
            ch3::fillDiamond(r, px - 0.6, py + len * 0.8 + 3, 1.2, len * 0.42, 216, 230, 248, 188);
            glowR(r, px, py + len + 3, 7, 128, 186, 232, (int)(22 * fl));
        }
        glowR(r, cx, cy - 16, 46, 128, 184, 226, (int)(12 * pl));
        glowR(r, cx, cy - 12, 26, m.pri.r, m.pri.g, m.pri.b, (int)(7 * pl));
        // 灯环高光弧（左上受光段；冷银）
        {
            int px0 = 0, py0 = 0;
            for (int k = 0; k <= 12; ++k) {
                double a = -2.85 + k * 0.17;
                int sx = (int)std::lround(cx + std::cos(a) * 32.0);
                int sy = (int)std::lround(cy - 20 + std::sin(a) * 11.5);
                if (k > 0) lineA(r, px0, py0, sx, sy, 176, 192, 216, 118);
                px0 = sx; py0 = sy;
            }
        }
        (void)v;
    }
}

// 大镜基座台阶 + 镜体投影（在镜框之后调用：压住镜框底缘，台阶可行走；投影落在前方地板）
static inline void drawArenaMirrorDais(SDL_Renderer* r, const Mood& m, int anim, int dx, int dy) {
    // 镜框/台阶投影（右下）
    castShadow3(r, 286 + dx, 160 + dy, 228, 26, 14, 14, 118);
    castShadow3(r, 304 + dx, 154 + dy, 192, 30, 8, 8, 80);
    // 台阶 1（上阶）：top face 160..166, front 166..172；宽 284..516
    {
        double x = 284 + dx, y = 160 + dy, w = 232, h = 13;
        bevelBlock3(r, x, y, w, h, 7,
                    Rgb{56 + (int)(m.energy * 8), 68, 90}, Rgb{28, 34, 48},
                    Rgb{42, 50, 66}, Rgb{14, 18, 30}, Rgb{186, 204, 224}, 195, true);
        // 台阶顶面冷银线 + 相位光槽
        lineA(r, x + 10, y + 4, x + w - 10, y + 4, 194, 210, 228, 140);
        fillR(r, (int)(x + w * 0.5 - 22), (int)(y + 3), 44, 2, m.pri.r, m.pri.g, m.pri.b, 165);
        glowR(r, x + w * 0.5, y + 5, 38, m.pri.r, m.pri.g, m.pri.b, 30);
    }
    // 台阶 2（下阶）：top 174..178, front 178..184；宽 268..532
    {
        double x = 268 + dx, y = 174 + dy, w = 264, h = 11;
        bevelBlock3(r, x, y, w, h, 6,
                    Rgb{48 + (int)(m.energy * 6), 58, 78}, Rgb{24, 30, 44},
                    Rgb{36, 44, 60}, Rgb{12, 16, 28}, Rgb{182, 200, 220}, 185, true);
        ch3::fillDiamond(r, x + w * 0.5, y + 4, 7, 2.8, m.pri.r, m.pri.g, m.pri.b, 165);
        ch3::fillDiamond(r, x + w * 0.5, y + 4, 3.4, 1.4, 240, 246, 254, 200);
        for (int k = 0; k < 4; ++k) {
            ch3::fillDiamond(r, x + 30 + k * 68, y + 4, 2.2, 2.0, 190, 206, 226, 170);
        }
        // 台阶下沿 AO
        for (int k = 0; k < 4; ++k) fillR(r, (int)(x - 2) + k * 2, (int)(y + h - 1) + k, (int)(w + 4 - k * 4), 2, 3, 4, 10, 120 - k * 24);
    }
    // 台阶两侧冷晶立灯（替换旧暖金立灯；无火焰）
    for (int s = 0; s < 2; ++s) {
        double lx = (s == 0 ? 274 : 526) + dx, ly = 176 + dy;
        fillR(r, (int)(lx - 3), (int)(ly - 8), 6, 12, 34, 42, 56, 255);
        lineA(r, lx - 3, ly - 8, lx + 3, ly - 8, 196, 212, 230, 210);
        double fl = 0.7 + 0.3 * std::sin(anim * 0.14 + s * 2.0);
        glowR(r, lx, ly - 13, 18, 168, 208, 242, (int)(48 * fl));
        ch3::fillDiamond(r, lx, ly - 14, 3.0, 6.0, 190, 224, 250, (int)(210 * fl));
        ch3::fillDiamond(r, lx, ly - 14, 1.4, 3.0, 244, 252, 255, (int)(230 * fl));
    }
}

// 大厅背景总装（北墙 → 地板 → 镜柱 → 骑士像 → 南门 → 中央垂晶 → 体积光/尘埃）
static inline void drawArenaBackdrop(SDL_Renderer* r, const ch3::Ch3View& v, const Mood& m, int anim) {
    int dx = v.shakeX, dy = v.shakeY;
    double mood = m.energy;
    // 0) 底层（深海军蓝；P3 略吸绯红但保持暗；R4 微提底光让 intro/defeat 也落在 26+）
    gradV(r, 0, 0, W, H, 10 + (int)(mood * 4), 13 + (int)(mood * 1), 23 + (int)(mood * 5), 4, 5, 11, 255);
    // 1) 侧壁 + 北墙带
    drawArenaSideWalls(r, m, anim, dx, dy);
    drawArenaNorthWall(r, m, anim, dx, dy);
    // 2) 地板
    drawArenaFloor(r, m, anim, dx, dy);
    // 3) 四角镜柱（3D 实体）
    drawArenaPillars(r, m, anim, dx, dy);
    // 4) 甲胄骑士像（贴侧壁 3D 石座；上/下各一）
    drawKnightStatue(r, 84 + dx, 208 + dy, +1, m, anim, 0);
    drawKnightStatue(r, 716 + dx, 208 + dy, -1, m, anim, 1);
    drawKnightStatue(r, 84 + dx, 458 + dy, +1, m, anim, 2);
    drawKnightStatue(r, 716 + dx, 458 + dy, -1, m, anim, 3);
    // 5) 南唇 + 封闭镜封门
    drawArenaSouthDoor(r, m, anim, dx, dy);
    // 6) 中央垂晶（Boss 身后）
    drawArenaCenterHanging(r, m, anim, dx, dy);
    // 7) 体积光柱：镜光（自镜面下沿洒向场地）+ 吊灯锥光（减量、低 alpha）
    {
        Rgb c = m.pri;
        // 镜光主柱（低 alpha，不盖演员）
        addShaft3(r, 400 + dx, 170 + dy, 400 + dx, 480 + dy, 78, 186, c, 5);
        addShaft3(r, 400 + dx, 170 + dy, 400 + dx, 470 + dy, 42, 108, m.hi, 3);
        // 吊灯锥光（冷晶）
        for (int i = 0; i < 2; ++i) {
            double bx = (i == 0 ? 230 : 570) + dx;
            addShaft3(r, bx, 300 + dy, bx, 440 + dy, 26, 70, Rgb{140, 200, 236}, 3);
        }
    }
    // 8) 北墙落地 AO（压在镜台之前，让墙根沉下去）
    for (int k = 0; k < 5; ++k) {
        fillR(r, 0, 94 + k + dy, W, 2, 2, 2, 6, 76 - k * 15);
    }
    // 9) 空气尘埃/镜屑（背景层；再减：7+4；冷色，去掉暖金）
    {
        int n = 7 + (int)(mood * 4);
        for (int i = 0; i < n; ++i) {
            double sp = 0.22 + 0.4 * hash01((unsigned)(i * 13 + 1));
            double x = AR_L + 8 + hash01((unsigned)(i * 17 + 3)) * (AR_R - AR_L - 16);
            x += std::sin(anim * 0.012 * (1 + i % 3) + i * 2.1) * 14;
            double y = 110 + std::fmod(hash01((unsigned)(i * 19 + 5)) * 410 + anim * sp * 0.3, 410.0);
            int a = (int)(14 + 24 * hash01((unsigned)(i * 23 + 7)));
            if (i % 5 == 0) starR(r, (int)(x + dx), (int)(y + dy), 2 + (i % 2), 214, 230, 250, a);
            else fillR(r, (int)(x + dx), (int)(y + dy), 2, 2, (i % 4 == 0) ? 196 : 168, (i % 4 == 0) ? 216 : 188, (i % 4 == 0) ? 240 : 214, a);
        }
    }
}

// 竞技场前景层（角色之后、HUD 之前）：过顶吊灯 + 镜屑/余烬 + 相位氛围 + 暗角/颗粒
static inline void drawArenaFx(SDL_Renderer* r, const ch3::Ch3View& v, const Mood& m, int anim) {
    int dx = v.shakeX, dy = v.shakeY;
    double mood = m.energy;
    // 1) 过顶吊灯（冷银链/冰晶环/冷光）
    drawChandeliers(r, m, anim, dx, dy, v);
    // 2) 漂浮前景尘粒/镜屑（再减：6+4；低 alpha 冷色）
    int n = 6 + (int)(mood * 4);
    for (int i = 0; i < n; ++i) {
        double sp = 0.3 + 0.55 * hash01((unsigned)(i * 13 + 1));
        double x = hash01((unsigned)(i * 17 + 3)) * W;
        x += std::sin(anim * 0.013 * (1 + i % 3) + i * 2.1) * 18;
        double y = std::fmod(hash01((unsigned)(i * 19 + 5)) * H + anim * sp * 0.32, (double)H);
        int a = (int)(16 + 24 * hash01((unsigned)(i * 23 + 7)));
        int cr = (i % 4 == 0) ? m.pri.r : 196;
        int cg = (i % 4 == 0) ? m.pri.g : 214;
        int cb = (i % 4 == 0) ? m.pri.b : 236;
        if (i % 5 == 0) starR(r, (int)(x + dx), (int)(y + dy), 2 + (i % 2), cr, cg, cb, a);
        else fillR(r, (int)(x + dx), (int)(y + dy), (i % 3 == 0) ? 2 : 1, (i % 3 == 0) ? 2 : 1, cr, cg, cb, a);
    }
    // 3) 相位余烬（P2 起；克制，仅少量）
    if (mood > 0.3) {
        int ne = (int)(4 + mood * 8);
        for (int i = 0; i < ne; ++i) {
            double x = 76 + hash01((unsigned)(i * 31 + 11)) * 648;
            double y = 520 - std::fmod(hash01((unsigned)(i * 37 + 13)) * 380 + anim * (0.9 + 0.8 * hash01((unsigned)(i * 41 + 17))), 400.0);
            int a = (int)(28 + 40 * hash01((unsigned)(i * 43 + 19)));
            fillR(r, (int)x + dx, (int)y + dy, 2, 2, m.pri.r, m.pri.g, m.pri.b, a);
            if (i % 4 == 0) glowR(r, x + dx, y + dy, 7, m.pri.r, m.pri.g, m.pri.b, a / 3);
        }
    }
    // 4) P3：镜面碎光从大镜/顶部飘落（16 → 7 枚；低 alpha）
    if (mood > 0.72) {
        for (int i = 0; i < 5; ++i) {
            double x = 250 + hash01((unsigned)(i * 47 + 21)) * 300;
            double y = 110 + std::fmod(hash01((unsigned)(i * 53 + 23)) * 400 + anim * (0.8 + 0.5 * hash01((unsigned)(i * 59 + 27))), 420.0);
            double a = 0.5 + 0.5 * std::sin(anim * 0.09 + i * 1.7);
            double rot = anim * 0.04 + i;
            double lx[4] = {0, 0.8, 0, -0.8}, ly[4] = {-1.2, 0, 1.2, 0};
            polyRot(r, x + dx, y + dy, lx, ly, 4, rot, 3.4 + (i % 3) * 1.4, 204, 214, 234, (int)(30 + 58 * a));
            if (i % 3 == 0) starR(r, (int)(x + dx), (int)(y + dy), 2 + (i % 2), 220, 228, 244, (int)(60 + 50 * a));
        }
    }
    // 5) P2：镜面双影波纹在地面/镜前（3 → 2 环；克制）
    if (mood > 0.4 && mood < 0.9) {
        for (int k = 0; k < 2; ++k) {
            double ph = std::fmod(anim * 0.02 + k * 0.5, 1.0);
            ellipseRing(r, 400 + dx, 360 + dy, 250 + ph * 22, 136 + ph * 12, m.pri.r, m.pri.g, m.pri.b, (int)(16 * (1 - ph)), 44);
        }
    }
    // 6) 舞台压边：顶部 HUD 底衬 / 底部提示底衬 / 左右暗角（保留画面可读）
    gradV(r, 0, 0, W, 56, 2, 2, 6, 2, 2, 6, 0);
    fillR(r, 0, 0, W, 3, 4, 4, 10, 170);
    gradV(r, 0, 540, W, 60, 0, 0, 0, 0, 0, 0, 0);
    fillR(r, 0, 540, W, 2, 6, 6, 12, 140);
    fillR(r, 0, 597, W, 3, 4, 4, 10, 160);
    // 暗角（预烘焙；冷墨）+ 颗粒（降强度）
    Ch2EndFX::vignetteBaked(r, 74 + (int)(mood * 26), 4, 3, 12);
    Ch2EndFX::grain(r, anim, 6 + (int)(mood * 3));
}

// ===========================================================================
// 6. Boss 房间的弹幕 / 激光 / 玩家 / 锁定 / 棱镜炮
//    可读性优先级：WARNING 琥珀虚线航道+箭头+倒计时准星 / ACTIVE 白紫棱镜光柱+地面灼痕
// ===========================================================================
// 敌弹：受控绯红/玫瑰（危险色；暗轮廓 + 清晰亮芯 + 克制 bloom）；镜片飞弹 = 暗玻璃碎镜 + 绯红内芯 + 冷银棱边
static inline void drawBossBullets(SDL_Renderer* r, const ch3::Ch3View& v, const Mood& m, int anim) {
    if (!v.eBullets) return;
    (void)m;
    // 危险色（全相位一致，避免品红/霓虹粉洗屏）
    const Rgb dCrim = {224, 84, 96};
    const Rgb dRose = {238, 118, 120};
    for (size_t i = 0; i < v.eBullets->size(); ++i) {
        const ch3::Ch3Bullet& b = (*v.eBullets)[i];
        if (!b.active) continue;
        double x = b.x + v.shakeX, y = b.y + v.shakeY;
        double sp = std::sqrt(b.vx * b.vx + b.vy * b.vy);
        double dx = sp > 0.001 ? b.vx / sp : 0.0, dy = sp > 0.001 ? b.vy / sp : 0.0;
        if (b.kind == ch3::BK_BOSS_SHARD) {
            // ---- 镜片飞弹：暗玻璃碎镜（暗体 + 冷银棱边 + 绯红内芯；清晰轮廓，少 bloom）----
            double rot = b.age * 0.16 + b.seed * 0.7;
            int baseR = dCrim.r, baseG = dCrim.g, baseB = dCrim.b;
            // 地面落影/危险光斑（3D 感；偏右下）
            ellipseFill(r, x + 4, y + 8, 8.5, 4.0, 4, 4, 10, 120);
            ellipseFill(r, x + 3, y + 7, 10.0, 4.6, baseR, baseG, baseB, 32);
            // 拖尾（2 节；暗描边 + 绯红芯）
            for (int t = 1; t <= 2; ++t) {
                double tt = t / 3.0;
                double tx = x - dx * (8 + t * 7.0), ty = y - dy * (8 + t * 7.0);
                int a = (int)(110 * (1 - tt));
                ch3::fillDiamond(r, tx, ty, 4.6 * (1 - tt * 0.55), 4.6 * (1 - tt * 0.55), 8, 6, 14, a);
                ch3::fillDiamond(r, tx, ty, 3.0 * (1 - tt * 0.55), 3.0 * (1 - tt * 0.55), baseR, baseG, baseB, (int)(a * 0.7));
            }
            double lx[5] = {0.0, 0.9, 0.25, -0.7, -0.35};
            double ly[5] = {-1.25, -0.2, 1.1, 0.55, -0.55};
            // 暗轮廓 → 暗玻璃主体 → 绯红内芯 → 亮芯 → 冷银棱边
            polyRot(r, x + 1.5, y + 2.0, lx, ly, 5, rot, 11.8, 3, 3, 8, 225);
            polyRot(r, x, y, lx, ly, 5, rot, 11.4, 16, 18, 32, 255);
            polyRot(r, x, y, lx, ly, 5, rot, 9.6, baseR, baseG, baseB, 180);
            polyRot(r, x, y, lx, ly, 5, rot, 6.4, dRose.r, dRose.g, dRose.b, 225);
            polyRot(r, x, y, lx, ly, 5, rot, 3.4, 255, 242, 230, 235);
            // 左上冷银棱边（受光）
            {
                double ex0 = x + std::cos(rot) * 0.0 - std::sin(rot) * (-1.25 * 9.0);
                double ey0 = y + std::sin(rot) * 0.0 + std::cos(rot) * (-1.25 * 9.0);
                double ex1 = x + std::cos(rot) * (0.9 * 9.0) - std::sin(rot) * (-0.2 * 9.0);
                double ey1 = y + std::sin(rot) * (0.9 * 9.0) + std::cos(rot) * (-0.2 * 9.0);
                thickA(r, ex0, ey0, ex1, ey1, 1.7, 216, 226, 244, 210);
                thickA(r, ex1, ey1, x + std::cos(rot) * (0.25 * 9.0) - std::sin(rot) * (1.1 * 9.0),
                       y + std::sin(rot) * (0.25 * 9.0) + std::cos(rot) * (1.1 * 9.0), 1.3, 164, 178, 202, 160);
            }
            // 克制光晕 + 小星芒
            glowR(r, x, y, 9, baseR, baseG, baseB, 44);
            glowR(r, x, y, 5, 255, 230, 214, 56);
            if (i % 3 == 0) starR(r, (int)x, (int)y, 3 + (int)(1.2 * std::sin(anim * 0.3 + b.seed * 9)), 250, 240, 230, 140);
        } else {
            // ---- 镜弹：受控绯红/玫瑰能量球（暗轮廓 + 清晰亮环 + 亮核 + 少量 bloom + 短拖尾）----
            double seed = b.seed;
            // 敌方弹 = 危险色：绯红主调 / 玫瑰变体（去掉品红/紫红，保持危险语义且不洗屏）
            int br = (seed > 0.74) ? dRose.r : dCrim.r;
            int bg = (seed > 0.74) ? dRose.g : dCrim.g;
            int bb = (seed > 0.74) ? dRose.b : dCrim.b;
            double pulse = 0.86 + 0.14 * std::sin(anim * 0.28 + seed * 12.0);
            ellipseFill(r, x + 3, y + 7, 9.0, 4.2, 4, 4, 10, 105);
            ellipseFill(r, x + 3, y + 7, 10.0, 4.6, br, bg, bb, 28);
            // 拖尾（3 节；外暗内亮）
            for (int t = 1; t <= 3; ++t) {
                double tt = t / 4.0;
                double tx = x - dx * (8 + t * 6.0), ty = y - dy * (8 + t * 6.0);
                double rr = 7.4 * (1 - tt * 0.72);
                ch3::fillCircle(r, tx, ty, rr + 1.6, 8, 6, 14, (int)(130 * (1 - tt)));
                ch3::fillCircle(r, tx, ty, rr, br, bg, bb, (int)(150 * (1 - tt)));
                ch3::fillCircle(r, tx, ty, rr * 0.52, 255, 232, 216, (int)(116 * (1 - tt)));
            }
            // 外暗环 → 主体 → 亮环 → 芯 → 白核（保持原半径 11，命中判定可读）
            ch3::fillCircle(r, x + 1.2, y + 1.8, 11.8, 2, 2, 6, 232);
            ch3::fillCircle(r, x, y, 11.0, 14, 12, 26, 255);
            ch3::fillCircle(r, x, y, 9.6, br, bg, bb, 255);
            ch3::fillCircle(r, x - 1.5, y - 1.8, 6.6, std::min(255, br + 16), std::min(255, bg + 30), std::min(255, bb + 28), 255);
            ch3::fillCircle(r, x, y, 4.8 * pulse, 252, 236, 220, 245);
            ch3::fillCircle(r, x, y, 2.4 * pulse, 255, 252, 246, 255);
            // 旋转镜环纹（2 段）
            {
                double a0 = anim * 0.11 + seed * 8.0;
                for (int k = 0; k < 2; ++k) {
                    double aa = a0 + k * ch3::PI;
                    lineA(r, x + std::cos(aa) * 7.2, y + std::sin(aa) * 7.2, x + std::cos(aa + 1.2) * 7.2, y + std::sin(aa + 1.2) * 7.2, 248, 232, 214, 150);
                }
            }
            glowR(r, x, y, 12, br, bg, bb, 46);
            glowR(r, x, y, 6, 255, 230, 212, 58);
            if (i % 3 == 0) starR(r, (int)x, (int)y, 3 + (int)(1.2 * pulse), 250, 240, 228, 130);
            // 小菱形切面（镜面感）
            ch3::fillDiamond(r, x - 2.0, y - 2.0, 1.6, 1.6, 248, 244, 236, 180);
        }
    }
}

static inline void drawPlayerBullets(SDL_Renderer* r, const ch3::Ch3View& v) {
    if (!v.pBullets) return;
    for (size_t i = 0; i < v.pBullets->size(); ++i) {
        const ch3::Ch3Bullet& b = (*v.pBullets)[i];
        if (!b.active) continue;
        double x = b.x + v.shakeX, y = b.y + v.shakeY;
        double sp = std::sqrt(b.vx * b.vx + b.vy * b.vy);
        double dx = sp > 0.001 ? b.vx / sp : 0.0, dy = sp > 0.001 ? b.vy / sp : 0.0;
        // 玩家脉冲弹：冰白/青（P3 绯红地板上依然醒目）；暗描边 + 亮芯 + 短拖尾（少 bloom）
        for (int t = 1; t <= 3; ++t) {
            double tt = t / 4.0;
            double tx = x - dx * (5 + t * 4.5), ty = y - dy * (5 + t * 4.5);
            ch3::fillCircle(r, tx, ty, 4.4 * (1 - tt * 0.6) + 1.2, 10, 14, 26, (int)(140 * (1 - tt)));
            ch3::fillCircle(r, tx, ty, 3.6 * (1 - tt * 0.6), 140, 232, 255, (int)(150 * (1 - tt)));
        }
        ch3::fillCircle(r, x + 1.0, y + 1.4, 6.2, 4, 6, 14, 225);
        ch3::fillCircle(r, x, y, 5.4, 120, 226, 255, 255);
        ch3::fillCircle(r, x, y, 3.8, 224, 250, 255, 255);
        ch3::fillCircle(r, x, y, 2.0, 255, 255, 255, 255);
        glowR(r, x, y, 10, 150, 236, 255, 78);
        if (i % 2 == 0) starR(r, (int)x, (int)y, 3, 236, 250, 255, 150);
    }
}

static inline void computeLaserRay(double ox, double oy, double angleDeg, double& ex, double& ey, double maxLen) {
    double a = angleDeg * ch3::PI / 180.0;
    double dx = std::cos(a), dy = std::sin(a);
    double best = maxLen;
    if (dx > 0.0001) best = std::min(best, (W - 8 - ox) / dx);
    else if (dx < -0.0001) best = std::min(best, (8 - ox) / dx);
    if (dy > 0.0001) best = std::min(best, (H - 8 - oy) / dy);
    else if (dy < -0.0001) best = std::min(best, (8 - oy) / dy);
    best = std::max(40.0, best);
    ex = ox + dx * best;
    ey = oy + dy * best;
}

// 镜光扫射：WARNING（琥珀虚线航道 + 行进箭头 + 刻度 + 落点准星倒计时 + WARNING 药丸）
//           ACTIVE（白紫棱镜光柱 + 地面灼痕/反射 + 源点/落点爆裂 + 电火花）
static inline void drawBossLaser(SDL_Renderer* r, const Font& font, const ch3::Ch3View& v, const Mood& m, int anim) {
    if (!v.boss) return;
    const ch3::Ch3BossState& bs = *v.boss;
    if (bs.laserWarn <= 0 && bs.laserActive <= 0) return;
    double ox = bs.x + v.shakeX, oy = bs.y + v.shakeY;
    double ex = 0, ey = 0;
    computeLaserRay(ox, oy, bs.laserAngle, ex, ey, 900.0);
    double len = std::sqrt((ex - ox) * (ex - ox) + (ey - oy) * (ey - oy));
    if (len < 1.0) return;
    double ux = (ex - ox) / len, uy = (ey - oy) / len, nx = -uy, ny = ux;
    // 收束到安全矩形（x52..748, y72..540）：落点准星/倒计时环/爆裂完整可见，不被屏幕边裁掉
    {
        double tx = 1e9, ty = 1e9;
        if (ux > 1e-4) tx = (748.0 - ox) / ux; else if (ux < -1e-4) tx = (52.0 - ox) / ux;
        if (uy > 1e-4) ty = (540.0 - oy) / uy; else if (uy < -1e-4) ty = (72.0 - oy) / uy;
        double tl = std::min(tx, ty);
        if (tl > 0.0 && tl < len) { len = tl; ex = ox + ux * len; ey = oy + uy * len; }
    }
    Rgb amber = Rgb{252, 190, 90}, hot = Rgb{255, 232, 170}, red = Rgb{236, 84, 96};
    Rgb violet = Rgb{164, 128, 224};
    if (bs.laserWarn > 0 && bs.laserActive <= 0) {
        // ---------------- WARNING ----------------
        double maxWarn = bs.phase == 0 ? 52.0 : (bs.phase == 1 ? 46.0 : 40.0);
        double prog = clamp01(1.0 - (double)bs.laserWarn / maxWarn);
        double blink = 0.60 + 0.40 * (((anim / 3) % 2 == 0) ? 1.0 : 0.42);
        double pulse = 0.55 + 0.45 * std::sin(anim * 0.32);
        double halfW = 17.0 + 4.0 * prog;
        // 地板暗槽 + 琥珀光带
        SDL_Point lane[4] = {{(int)std::lround(ox + nx * halfW), (int)std::lround(oy + ny * halfW)},
                             {(int)std::lround(ox - nx * halfW), (int)std::lround(oy - ny * halfW)},
                             {(int)std::lround(ex - nx * (halfW + 2)), (int)std::lround(ey - ny * (halfW + 2))},
                             {(int)std::lround(ex + nx * (halfW + 2)), (int)std::lround(ey + ny * (halfW + 2))}};
        polyA(r, lane, 4, 6, 4, 8, 165);
        SDL_Point lane2[4] = {{(int)std::lround(ox + nx * halfW * 0.84), (int)std::lround(oy + ny * halfW * 0.84)},
                              {(int)std::lround(ox - nx * halfW * 0.84), (int)std::lround(oy - ny * halfW * 0.84)},
                              {(int)std::lround(ex - nx * (halfW + 2) * 0.84), (int)std::lround(ey - ny * (halfW + 2) * 0.84)},
                              {(int)std::lround(ex + nx * (halfW + 2) * 0.84), (int)std::lround(ey + ny * (halfW + 2) * 0.84)}};
        polyA(r, lane2, 4, 238, 162, 78, (int)((26 + 24 * pulse + 20 * prog) * blink));
        // 航道地板暖光（贴在路面）
        thickA(r, ox, oy + 10, ex, ey + 10, halfW * 1.8, 238, 164, 80, (int)(34 * blink));
        // 两侧虚线警示轨（14 实 12 空）
        for (double d = 8.0; d < len - 4.0; d += 26.0) {
            double d1 = std::min(len - 2.0, d + 15.0);
            for (int s = -1; s <= 1; s += 2) {
                double offs = s * (halfW + 1.0);
                double ax = ox + ux * d + nx * offs, ay = oy + uy * d + ny * offs;
                double bx = ox + ux * d1 + nx * offs, by = oy + uy * d1 + ny * offs;
                thickA(r, ax, ay, bx, by, 5.0, 8, 5, 10, (int)(195 * blink));
                thickA(r, ax, ay, bx, by, 2.8, amber.r, amber.g, amber.b, (int)(240 * blink));
                thickA(r, ax, ay, bx, by, 1.2, 255, 250, 226, (int)(220 * blink));
            }
        }
        // 行进箭头（指向落点）
        {
            double march = std::fmod(anim * 3.4, 46.0);
            for (double d = 30.0 + march; d < len - 34.0; d += 46.0) {
                double cxp = ox + ux * d, cyp = oy + uy * d;
                double tipx = cxp + ux * 11.0, tipy = cyp + uy * 11.0;
                double l1x = cxp - ux * 5.0 + nx * 10.0, l1y = cyp - uy * 5.0 + ny * 10.0;
                double l2x = cxp - ux * 5.0 - nx * 10.0, l2y = cyp - uy * 5.0 - ny * 10.0;
                thickA(r, l1x, l1y, tipx, tipy, 5.6, 8, 5, 10, (int)(175 * blink));
                thickA(r, l2x, l2y, tipx, tipy, 5.6, 8, 5, 10, (int)(175 * blink));
                thickA(r, l1x, l1y, tipx, tipy, 2.8, hot.r, hot.g, hot.b, (int)(245 * blink));
                thickA(r, l2x, l2y, tipx, tipy, 2.8, hot.r, hot.g, hot.b, (int)(245 * blink));
            }
        }
        // 中心瞄准细线
        thickA(r, ox, oy, ex, ey, 4.2, 8, 6, 12, 190);
        thickA(r, ox, oy, ex, ey, 1.9, 255, 246, 214, (int)(238 * blink));
        // 落点前刻度量表（4 段；随倒计时逐段点亮）
        for (int k = 0; k < 4; ++k) {
            double d = len - 26.0 - k * 16.0;
            if (d < 20.0) continue;
            double tx = ox + ux * d, ty = oy + uy * d;
            double lit = (prog * 4.0 >= (4 - k) - 0.2) ? 1.0 : 0.32;
            thickA(r, tx + nx * 16, ty + ny * 16, tx - nx * 16, ty - ny * 16, 4.0, 8, 6, 10, 195);
            thickA(r, tx + nx * 14, ty + ny * 14, tx - nx * 14, ty - ny * 14, 2.2,
                   ilerp(160, 255, lit), ilerp(110, 220, lit), ilerp(70, 130, lit), (int)((165 + 90 * lit) * blink));
        }
        // 源点蓄能
        glowR(r, ox, oy, 28 + 20 * prog, 250, 168, 84, (int)((100 + 66 * prog) * blink));
        glowR(r, ox, oy, 14 + 8 * prog, 255, 238, 196, (int)((160 + 60 * prog) * blink));
        starR(r, (int)ox, (int)oy, 8 + (int)(6 * prog), 255, 240, 204, (int)(210 * blink));
        ellipseRing(r, ox, oy, 20 + 8 * prog, 20 + 8 * prog, 250, 196, 104, (int)(180 * blink), 24);
        // 落点准星 + 倒计时弧
        {
            double rr = 26.0 + 3.0 * std::sin(anim * 0.3);
            ellipseFill(r, ex, ey, 36, 36, 6, 4, 8, 150);
            ellipseRing(r, ex, ey, rr, rr, 10, 6, 10, 232, 36);
            ellipseRing(r, ex, ey, rr, rr, red.r, red.g, red.b, (int)(225 * blink), 34);
            ellipseRing(r, ex, ey, rr - 5, rr - 5, amber.r, amber.g, amber.b, (int)(205 * blink), 30);
            for (int k = 0; k < 4; ++k) {
                double a = k * ch3::PI * 0.5 + ch3::PI * 0.25;
                thickA(r, ex + std::cos(a) * (rr + 3), ey + std::sin(a) * (rr + 3),
                       ex + std::cos(a) * (rr + 13), ey + std::sin(a) * (rr + 13), 3.4, 10, 6, 10, 225);
                thickA(r, ex + std::cos(a) * (rr + 4), ey + std::sin(a) * (rr + 4),
                       ex + std::cos(a) * (rr + 12), ey + std::sin(a) * (rr + 12), 2.0, hot.r, hot.g, hot.b, (int)(238 * blink));
            }
            // 倒计时弧（12 点起顺时针填满；底槽 + 亮弧）
            drawArc3(r, ex, ey, rr + 8, -ch3::PI * 0.5, -ch3::PI * 0.5 + 2 * ch3::PI, Rgb{46, 40, 44}, 190, 5.4);
            drawArc3(r, ex, ey, rr + 8, -ch3::PI * 0.5, -ch3::PI * 0.5 + 2 * ch3::PI * prog, Rgb{250, 172, 88}, 190, 6.4);
            drawArc3(r, ex, ey, rr + 8, -ch3::PI * 0.5, -ch3::PI * 0.5 + 2 * ch3::PI * prog, Rgb{255, 240, 198}, 245, 3.0);
            // 中心菱 + 脉冲圈
            ch3::fillDiamond(r, ex, ey, 9 + 2 * pulse, 9 + 2 * pulse, 255, 234, 186, 245);
            ch3::fillDiamond(r, ex, ey, 5, 5, 236, 96, 92, 245);
            ch3::fillDiamond(r, ex, ey, 2.2, 2.2, 255, 252, 240, 250);
            starR(r, (int)ex, (int)ey, 10 + (int)(4 * pulse), 255, 230, 178, 205);
            double rp = std::fmod(anim * 2.2, 28.0);
            ellipseRing(r, ex, ey, rr + rp, rr + rp, 250, 184, 100, (int)(120 * (1 - rp / 28.0) * blink), 28);
        }
        // WARNING 药丸 + 秒数（沿射线 58% 处；夹在安全区，避开 HUD/底栏）
        {
            double px = ox + (ex - ox) * 0.58, py = oy + (ey - oy) * 0.58;
            px = ch3::clampd(px, 96.0, 704.0);
            py = ch3::clampd(py, 84.0, 510.0);
            py -= std::sin(anim * 0.25) * 2.0;
            drawPillLabel(r, font, "WARNING", px, py, Rgb{250, 190, 92}, (int)(225 + 30 * blink), 1);
            char buf[24];
            snprintf(buf, sizeof(buf), "%.1fs", bs.laserWarn / 60.0);
            int bw = (int)strlen(buf) * 6;
            int bx = (int)(px - bw * 0.5 - 5), by = (int)(py + 12);
            fillR(r, bx, by, bw + 10, 12, 8, 7, 14, 205);
            lineA(r, bx, by, bx + bw + 9, by, 250, 190, 92, 160);
            lineA(r, bx, by + 11, bx + bw + 9, by + 11, 250, 190, 92, 100);
            font.drawStringColor(r, buf, (int)(px - bw * 0.5), by + 2, 1, 252, 224, 168, (int)(238 * blink));
        }
        return;
    }
    // ---------------- ACTIVE ----------------
    {
        double pulse = 0.86 + 0.14 * std::sin(anim * 0.95);
        Rgb ringA = mixRgb(Rgb{236, 94, 102}, m.pri, 0.35);
        Rgb ringB = Rgb{170, 210, 255};
        // 1) 地板灼痕：焦黑带 + 灼热边 + 地板反射光带
        {
            SDL_Point sc[4] = {{(int)std::lround(ox + nx * 14), (int)std::lround(oy + ny * 14 + 16)},
                               {(int)std::lround(ox - nx * 14), (int)std::lround(oy - ny * 14 + 16)},
                               {(int)std::lround(ex - nx * 24), (int)std::lround(ey - ny * 24 + 12)},
                               {(int)std::lround(ex + nx * 24), (int)std::lround(ey + ny * 24 + 12)}};
            polyA(r, sc, 4, 5, 3, 8, 185);
            SDL_Point sc2[4] = {{(int)std::lround(ox + nx * 8), (int)std::lround(oy + ny * 8 + 16)},
                                {(int)std::lround(ox - nx * 8), (int)std::lround(oy - ny * 8 + 16)},
                                {(int)std::lround(ex - nx * 14), (int)std::lround(ey - ny * 14 + 12)},
                                {(int)std::lround(ex + nx * 14), (int)std::lround(ey + ny * 14 + 12)}};
            polyA(r, sc2, 4, 222, 88, 90, 44);
            thickA(r, ox + nx * 14, oy + ny * 14 + 16, ex + nx * 24, ey + ny * 24 + 12, 2.6, 236, 104, 100, 120);
            thickA(r, ox - nx * 14, oy - ny * 14 + 16, ex - nx * 24, ey - ny * 24 + 12, 2.6, 236, 104, 100, 120);
            // 地板反射（宽柔光带）
            thickA(r, ox, oy + 22, ex, ey + 22, 28.0, ringA.r, ringA.g, ringA.b, 22);
            thickA(r, ox, oy + 22, ex, ey + 22, 13.0, 246, 236, 226, 34);
        }
        // 2) 外焰 + 棱镜层
        thickA(r, ox, oy, ex, ey, 30 * pulse, violet.r, violet.g, violet.b, 34);
        thickA(r, ox, oy, ex, ey, 20 * pulse, ringA.r, ringA.g, ringA.b, 74);
        thickA(r, ox, oy, ex, ey, 12 * pulse, 252, 236, 224, 205);
        // 棱镜色散边（红/青错位）
        thickA(r, ox + nx * 8, oy + ny * 8, ex + nx * 8, ey + ny * 8, 2.6, 240, 90, 100, 170);
        thickA(r, ox - nx * 8, oy - ny * 8, ex - nx * 8, ey - ny * 8, 2.6, 120, 214, 244, 160);
        // 3) 白核 + 亮芯
        thickA(r, ox, oy, ex, ey, 7.4 * pulse, 255, 253, 248, 255);
        thickA(r, ox, oy, ex, ey, 3.6 * pulse, 255, 255, 255, 255);
        // 4) 沿光束流动的热斑/星屑（16 → 10）
        for (int i = 0; i < 10; ++i) {
            double d = std::fmod(hash01((unsigned)(i * 17 + 3)) * len + anim * (8.0 + 5.0 * hash01((unsigned)(i * 19 + 5))), len);
            double off = (hash01((unsigned)(i * 23 + 7), (unsigned)(anim / 3)) - 0.5) * 32.0;
            double fx = ox + ux * d + nx * off, fy = oy + uy * d + ny * off;
            int a = (int)(110 + 110 * hash01((unsigned)(i * 29 + 9)));
            if (i % 3 == 0) starR(r, (int)fx, (int)fy, 3 + (i % 2) * 2, 255, 250, 240, a);
            glowR(r, fx, fy, 9, ringA.r, ringA.g, ringA.b, a / 3);
        }
        // 5) 源点爆闪
        glowR(r, ox, oy, 46, 250, 232, 208, 160);
        glowR(r, ox, oy, 24, 255, 255, 255, 210);
        starR(r, (int)ox, (int)oy, 15, 255, 250, 242, 245);
        ellipseRing(r, ox, oy, 27 + 5 * std::sin(anim * 0.7), 27 + 5 * std::sin(anim * 0.7), 248, 218, 194, 160, 24);
        // 6) 落点爆裂
        glowR(r, ex, ey, 42, ringA.r, ringA.g, ringA.b, 150);
        glowR(r, ex, ey, 22, 255, 250, 244, 215);
        starR(r, (int)ex, (int)ey, 16, 255, 250, 240, 240);
        for (int k = 0; k < 3; ++k) {
            double rp = std::fmod(anim * 2.8 + k * 9.0, 34.0);
            ellipseRing(r, ex, ey, rp, rp * 0.62, 250, 234, 212, (int)(160 * (1 - rp / 34.0)), 26);
        }
        for (int i = 0; i < 8; ++i) {
            double a = hash01((unsigned)(i * 31 + 11)) * 6.2831 + anim * 0.02;
            double rr = 10 + std::fmod(anim * 3.6 + hash01((unsigned)(i * 37 + 13)) * 36.0, 36.0);
            double fx = ex + std::cos(a) * rr, fy = ey + std::sin(a) * rr * 0.72;
            fillR(r, (int)fx, (int)fy, 2, 2, 255, 238, 212, 210);
            if (i % 3 == 0) glowR(r, fx, fy, 7, 244, 150, 120, 96);
        }
        // 7) 空气电火花短线（7 → 5）
        for (int i = 0; i < 5; ++i) {
            double d = 30 + hash01((unsigned)(i * 43 + 7), (unsigned)(anim / 3)) * (len - 60);
            double off = (hash01((unsigned)(i * 47 + 9), (unsigned)(anim / 4)) - 0.5) * 42.0;
            double fx = ox + ux * d + nx * off, fy = oy + uy * d + ny * off;
            lineAdd(r, fx - 4, fy - 2, fx + 4, fy + 2, 255, 240, 214, 170);
        }
        (void)ringB;
    }
}

// 攻击预警（图案 0 镜弹扇 / 1 镜片环 / 3 影步）+ STAGGERED / MIRROR DIVE 标签
static inline void drawBossTelegraphs(SDL_Renderer* r, const Font& font, const ch3::Ch3View& v, const Mood& m, int anim) {
    (void)font;   // 文字药丸统一在 drawBossAttackLabels（弹幕之后）绘制，这里只画预警图形
    if (!v.boss || v.phase != ch3::PH_BOSS) return;
    const ch3::Ch3BossState& bs = *v.boss;
    double x = bs.x + v.shakeX, y = bs.y + v.shakeY;
    if (bs.state == 4) {
        // 僵直：下压箭头（STAGGERED 药丸在 drawBossAttackLabels）
        double p = clamp01(bs.stateTimer / 24.0);
        for (int k = 0; k < 3; ++k) {
            double yy = y - 56 - k * 7 - std::fmod(anim * 1.7 + k * 5.0, 14.0);
            ch3::fillDiamond(r, x, yy, 4.2, 5.2, 255, 230, 180, (int)(160 + 60 * p));
        }
        return;
    }
    if (bs.state == 2 && bs.untargetable > 0) return;
    if (bs.state != 2) return;
    double aim = std::atan2(v.py - bs.y, v.px - bs.x);
    if (bs.attackPattern == 0) {
        // ---- 镜弹扇：朝玩家的扇形预警（3 条瞄准线 + 末端蓄能 + 扇形底 + 炮口集束）----
        int nb = (bs.phase == 2) ? 5 : 3;
        double spread = (bs.phase == 2) ? 0.20 : 0.16;
        double half = spread * (nb - 1) * 0.5 + 0.13;
        double rad = (bs.phase == 2) ? 148.0 : 128.0;
        double pulse = 0.55 + 0.45 * std::sin(anim * 0.28);
        Rgb c = Rgb{238, 104, 114}, ch = Rgb{255, 226, 214};
        SDL_Point fan[9];
        fan[0] = {(int)std::lround(x), (int)std::lround(y - 4)};
        for (int i = 0; i <= 7; ++i) {
            double a = aim - half + (2 * half) * i / 7.0;
            fan[i + 1] = {(int)std::lround(x + std::cos(a) * rad), (int)std::lround(y - 4 + std::sin(a) * rad)};
        }
        polyA(r, fan, 9, 6, 5, 12, 165);
        polyA(r, fan, 9, c.r, c.g, c.b, (int)(24 + 20 * pulse));
        // 扇缘弧线（虚线警示弧）
        for (int s2 = -1; s2 <= 1; s2 += 2) {
            double aa = aim + s2 * half;
            int px0 = 0, py0 = 0;
            for (int k = 0; k <= 7; ++k) {
                double rr = 30 + (rad - 30) * k / 7.0;
                int sx = (int)std::lround(x + std::cos(aa) * rr), sy = (int)std::lround(y - 4 + std::sin(aa) * rr);
                if (k > 0 && (k % 2 == 0)) lineA(r, px0, py0, sx, sy, ch.r, ch.g, ch.b, (int)(120 + 80 * pulse));
                px0 = sx; py0 = sy;
            }
            lineA(r, x, y - 4, x + std::cos(aa) * rad, y - 4 + std::sin(aa) * rad, c.r, c.g, c.b, (int)(70 + 50 * pulse));
        }
        for (int i = 0; i < nb; ++i) {
            double a = aim + (i - (nb - 1) * 0.5) * spread;
            double x0 = x + std::cos(a) * 26, y0 = y - 4 + std::sin(a) * 26;
            double x1 = x + std::cos(a) * (rad + 14), y1 = y - 4 + std::sin(a) * (rad + 14);
            thickA(r, x0, y0, x1, y1, 3.8, 8, 6, 12, 175);
            thickA(r, x0, y0, x1, y1, 1.9, ch.r, ch.g, ch.b, (int)(150 + 70 * pulse));
            double nx2 = -std::sin(a), ny2 = std::cos(a);
            thickA(r, x1 - std::cos(a) * 12 + nx2 * 7, y1 - std::sin(a) * 12 + ny2 * 7, x1, y1, 2.6, 255, 238, 224, (int)(225 * pulse));
            thickA(r, x1 - std::cos(a) * 12 - nx2 * 7, y1 - std::sin(a) * 12 - ny2 * 7, x1, y1, 2.6, 255, 238, 224, (int)(225 * pulse));
            glowR(r, x1, y1, 12, c.r, c.g, c.b, (int)(76 + 46 * pulse));
            starR(r, (int)x1, (int)y1, 4, 255, 240, 230, (int)(170 + 40 * pulse));
            glowR(r, x + std::cos(a) * 30, y - 4 + std::sin(a) * 30, 10 + 5 * pulse, 250, 200, 190, (int)(100 + 46 * pulse));
            ch3::fillDiamond(r, x + std::cos(a) * 30, y - 4 + std::sin(a) * 30, 3.2, 3.2, 255, 236, 222, (int)(200 + 30 * pulse));
        }
        ellipseRing(r, x, y - 4, 34 + 4 * pulse, 34 + 4 * pulse, c.r, c.g, c.b, (int)(120 + 50 * pulse), 28);
    } else if (bs.attackPattern == 1) {
        // ---- 镜片环：环绕收拢的碎镜 + 外扩警示环 + SHARD RING 标签 ----
        double pulse = 0.5 + 0.5 * std::sin(anim * 0.22);
        Rgb c = Rgb{178, 152, 236}, ch = Rgb{234, 226, 250};
        for (int i = 0; i < 3; ++i) {
            double ph = std::fmod(anim * 0.035 + i * 0.33, 1.0);
            double rr = 40 + ph * 96;
            ellipseRing(r, x, y + 8, rr, rr * 0.56, c.r, c.g, c.b, (int)(88 * (1 - ph)), 34);
            ellipseRing(r, x, y + 8, rr * 0.9, rr * 0.5, ch.r, ch.g, ch.b, (int)(48 * (1 - ph)), 30);
        }
        ellipseRing(r, x, y + 8, 84 + 6 * pulse, 48 + 4 * pulse, c.r, c.g, c.b, (int)(120 + 60 * pulse), 36);
        ellipseRing(r, x, y + 8, 60 + 4 * pulse, 34 + 3 * pulse, ch.r, ch.g, ch.b, (int)(94 + 50 * pulse), 30);
        for (int i = 0; i < 10; ++i) {
            double a = anim * 0.075 + i * 2.0 * ch3::PI / 10.0;
            double rr = 86 - 18 * pulse + 6 * std::sin(anim * 0.12 + i * 1.3);
            double px = x + std::cos(a) * rr, py = y + 8 + std::sin(a) * rr * 0.58;
            double rot = anim * 0.08 + i * 0.7;
            double lx[5] = {0.0, 0.9, 0.25, -0.7, -0.35}, ly[5] = {-1.25, -0.2, 1.1, 0.55, -0.55};
            polyRot(r, px, py, lx, ly, 5, rot, 9.0, 14, 16, 30, 235);
            polyRot(r, px, py, lx, ly, 5, rot, 8.6, c.r, c.g, c.b, 140);
            polyRot(r, px, py, lx, ly, 5, rot, 5.8, ch.r, ch.g, ch.b, (int)(100 + 66 * pulse));
            if (i % 2 == 0) starR(r, (int)px, (int)py, 3, 244, 236, 252, (int)(130 + 50 * pulse));
            lineAdd(r, px + std::cos(a) * 16, py + std::sin(a) * 9, px, py, ch.r, ch.g, ch.b, 96);
        }
        glowR(r, x, y + 4, 36 + 12 * pulse, c.r, c.g, c.b, (int)(74 + 38 * pulse));
        starR(r, (int)x, (int)(y + 4), 8 + (int)(4 * pulse), 240, 236, 252, (int)(180 + 30 * pulse));
    } else if (bs.attackPattern == 3) {
        double p = 0.5 + 0.5 * std::sin(anim * 0.2);
        for (int i = 0; i < 2; ++i) ellipseRing(r, x - 24 - i * 12, y + 6, 26 - i * 5, 9 - i * 2, m.pri.r, m.pri.g, m.pri.b, (int)((58 - i * 16) * p), 22);
    }
}

// 潜镜（untargetable>0）：镜面水洼漩涡 + 再现符文环 + 正在成形的暗影 + 升起光柱；标出 Boss 将出现的位置
static inline void drawMirrorDiveFx(SDL_Renderer* r, const ch3::Ch3BossState& bs, const Mood& m, int anim, int shakeX, int shakeY) {
    double prog = 1.0 - clamp01(bs.untargetable / 64.0);
    double x = bs.x + shakeX, y = bs.y + 36 + shakeY;
    double pulse = 0.55 + 0.45 * std::sin(anim * 0.28);
    (void)m;
    Rgb c = Rgb{214, 80, 92};
    Rgb v = Rgb{116, 92, 180};
    Rgb hi = Rgb{248, 226, 220};
    // 1) 镜面水洼：暗池 + 镜液 + 旋转涟漪
    ellipseFill(r, x, y + 3, 60 + 8 * prog, 22 + 3 * prog, 4, 3, 10, 220);
    ellipseFill(r, x, y + 2, 48 + 8 * prog, 17 + 3 * prog, 16, 18, 34, 235);
    ellipseFill(r, x, y + 2, 32 + 6 * prog, 11 + 2 * prog, 30, 36, 62, 205);
    for (int k = 0; k < 4; ++k) {
        double ph = std::fmod(anim * 0.045 + k * 0.25, 1.0);
        double rr = 16 + ph * 54 * (0.6 + 0.4 * prog);
        ellipseRing(r, x, y + 3, rr, rr * 0.38, c.r, c.g, c.b, (int)(155 * (1 - ph)), 30);
        ellipseRing(r, x, y + 3, rr * 0.7, rr * 0.27, hi.r, hi.g, hi.b, (int)(110 * (1 - ph)), 26);
    }
    // 旋转涡臂
    for (int i = 0; i < 5; ++i) {
        double a0 = anim * 0.09 + i * 2.0 * ch3::PI / 5.0;
        double r1 = 18 + 30 * prog, r2 = 44 + 14 * prog;
        int px0 = 0, py0 = 0;
        for (int s = 0; s <= 8; ++s) {
            double t = s / 8.0;
            double a = a0 + t * 1.1;
            double rr = lerp(r1, r2, t);
            int sx = (int)std::lround(x + std::cos(a) * rr), sy = (int)std::lround(y + 3 + std::sin(a) * rr * 0.42);
            if (s > 0) {
                thickA(r, px0, py0, sx, sy, 4.6, 8, 6, 14, 185);
                thickA(r, px0, py0, sx, sy, 2.4, v.r, v.g, v.b, (int)(110 + 50 * pulse));
            }
            px0 = sx; py0 = sy;
        }
    }
    // 2) 再现符文环（进度随 untargetable 填充）
    {
        double rr = 38.0;
        ellipseRing(r, x, y + 3, rr, rr * 0.42, 8, 6, 14, 205, 32);
        ellipseRing(r, x, y + 3, rr, rr * 0.42, c.r, c.g, c.b, (int)(190 + 50 * pulse), 32);
        drawArc3(r, x, y + 3, rr + 5, -ch3::PI * 0.5, -ch3::PI * 0.5 + 2 * ch3::PI * prog, hi, 240, 3.2);
        for (int k = 0; k < 8; ++k) {
            double a = anim * 0.05 + k * ch3::PI / 4.0;
            double px = x + std::cos(a) * rr, py = y + 3 + std::sin(a) * rr * 0.42;
            ch3::fillDiamond(r, px, py, 3.4, 3.4, hi.r, hi.g, hi.b, (int)(200 + 40 * pulse));
            if (k % 3 == 0) glowR(r, px, py, 8, c.r, c.g, c.b, 68);
        }
    }
    // 3) 被吸入的暗影/余烬
    for (int i = 0; i < 9; ++i) {
        double u = hash01((unsigned)(i * 23 + 7));
        double ph = std::fmod(anim * (0.02 + 0.025 * u) + u, 1.0);
        double ang = hash01((unsigned)(i * 29 + 11)) * 6.2831;
        double r0 = 38 * (1 - ph * 0.7);
        double px = x + std::cos(ang) * r0, py = y + 3 + std::sin(ang) * r0 * 0.42 - ph * (16 + 28 * u);
        double aa = std::sin(ph * ch3::PI);
        int cr = (i % 3 == 0) ? hi.r : c.r, cg = (i % 3 == 0) ? hi.g : c.g, cb = (i % 3 == 0) ? hi.b : c.b;
        fillR(r, (int)px, (int)py, 2, 2, cr, cg, cb, (int)(215 * aa));
        if (i % 4 == 0) glowR(r, px, py, 8, cr, cg, cb, (int)(62 * aa));
    }
    // 4) 正在成形的暗影（随 prog 从水洼中升起；越接近现身越实）
    {
        FigureStyle S = shadowStyle(m, 2);
        double ga = clamp01(0.12 + 0.62 * prog) * (0.85 + 0.15 * std::sin(anim * 0.3));
        Pose ps;
        ps.wave = anim * 0.06;
        ps.eye = 0.4 + 0.6 * prog;
        ps.crack = 0.7 + 0.2 * prog;
        ps.kneel = 0.5 * (1 - prog);
        ps.armR = 0.35 + 0.25 * prog;
        ps.aimAngle = 0.8;
        ps.armL = 0.2;
        ps.alpha = ga;
        ps.dissolve = (1 - prog) * 0.8;
        Xf xf;
        xf.tx = x; xf.ty = y - (1 - prog) * 14; xf.sx = 1.06; xf.sy = 1.06; xf.alpha = 255;
        Pen pen(r, xf);
        glowR(r, x, y - 44, 46 + 8 * prog, 112, 96, 176, (int)(44 * prog + 14));
        glowR(r, x, y - 44, 30, c.r, c.g, c.b, (int)(38 * prog + 10));
        drawFigure(pen, S, ps, 2);
        if (prog > 0.25) {
            double ra = clamp01((prog - 0.25) / 0.75);
            for (int k = 0; k < 6; ++k) {
                double a0 = -2.4 + k * 0.35;
                int sx0 = (int)(x - 20 + std::cos(a0) * 5), sy0 = (int)(y - 84 + k * 11);
                lineA(r, sx0, sy0, sx0 + 3, sy0 + 8, 214, 238, 255, (int)(150 * ra));
            }
        }
    }
    // 5) 升起光柱
    if (prog > 0.35) {
        double ca = clamp01((prog - 0.35) / 0.65);
        SDL_Point col[4] = {{(int)(x - 20), (int)(y - 108)}, {(int)(x + 20), (int)(y - 108)}, {(int)(x + 34), (int)(y + 4)}, {(int)(x - 34), (int)(y + 4)}};
        polyA(r, col, 4, 136, 120, 174, (int)(22 * ca));
        fillAdd(r, (int)(x - 16), (int)(y - 104), 32, 106, 190, 164, 214, (int)(24 * ca));
    }
    // 6) 现身白闪
    if (prog > 0.78) {
        double fa = clamp01((prog - 0.78) / 0.22);
        glowR(r, x, y - 44, 38, 248, 232, 220, (int)(80 * fa));
        ellipseRing(r, x, y - 42, 26 + 26 * fa, 14 + 14 * fa, 248, 238, 226, (int)(160 * fa), 26);
    }
}

static inline void drawBossBar(SDL_Renderer* r, const Font& font, const ch3::Ch3View& v, const Mood& m, int anim) {
    if (!v.boss) return;
    const ch3::Ch3BossState& bs = *v.boss;
    int hp = ch3::clampi(bs.hp, 0, bs.maxHp > 0 ? bs.maxHp : 1);
    double frac = bs.maxHp > 0 ? (double)hp / bs.maxHp : 0.0;
    double appear = 1.0;
    // 登场：introStep 3 末尾随名号一起淡入；击破（PH_DYING）淡出
    if (bs.state == 0) appear = 0.0;
    else if (bs.state == 1) {
        if (bs.introStep >= 3) appear = smooth01(clamp01((bs.stateTimer - 78.0) / 10.0));
        else appear = 0.0;
    }
    if (v.phase == ch3::PH_DYING) appear *= clamp01(1.0 - (double)bs.stateTimer / 84.0);
    if (appear <= 0.01) return;
    double a = appear;

    // 墨玻璃底板（仅右半区；不压左簇 x<=300 与底部提示；冷钢发丝线 + 倒角；与 ui_style 终端同语言）
    {
        int px0 = 308, px1 = 790, py0 = 4, py1 = 47;
        fillR(r, px0 + 2, py0 + 3, px1 - px0, py1 - py0, 2, 3, 6, (int)(92 * a));
        gradV(r, px0, py0, px1 - px0, py1 - py0, 9, 14, 23, 4, 7, 12, (int)(236 * a));
        gradV(r, px0 + 1, py0 + 1, px1 - px0 - 2, 12, 34, 44, 58, 15, 21, 32, (int)(64 * a));
        for (int k = 0; k < 2; ++k) fillR(r, px0 + 2, py0 + 2 + k, px1 - px0 - 4, 1, 168, 186, 210, (int)((28 - k * 11) * a));
        lineA(r, px0, py0, px1 - 1, py0, 74, 92, 112, (int)(130 * a));
        lineA(r, px0, py1 - 1, px1 - 1, py1 - 1, 6, 9, 16, (int)(235 * a));
        lineA(r, px0, py0, px0, py1 - 1, 74, 92, 112, (int)(115 * a));
        lineA(r, px1 - 1, py0, px1 - 1, py1 - 1, 74, 92, 112, (int)(115 * a));
        lineA(r, px0 + 1, py1 - 2, px1 - 2, py1 - 2, 46, 58, 76, (int)(68 * a));
        fillR(r, px0 + 3, py0 + 5, 3, py1 - py0 - 10, m.pri.r, m.pri.g, m.pri.b, (int)(178 * a));
        fillR(r, px0 + 4, py0 + 7, 1, py1 - py0 - 14, 200, 214, 232, (int)(70 * a));
        ch3::fillDiamond(r, px0 + 13, (py0 + py1) * 0.5, 3.8, 5.2, m.pri.r, m.pri.g, m.pri.b, (int)(175 * a));
        ch3::fillDiamond(r, px0 + 13, (py0 + py1) * 0.5, 1.7, 2.3, 204, 218, 236, (int)(180 * a));
        SDL_Point c1[3] = {{px0, py0}, {px0 + 8, py0}, {px0, py0 + 8}};
        polyA(r, c1, 3, 128, 146, 168, (int)(62 * a));
        SDL_Point c2[3] = {{px1 - 1, py0}, {px1 - 9, py0}, {px1 - 1, py0 + 8}};
        polyA(r, c2, 3, 128, 146, 168, (int)(62 * a));
        SDL_Point c3[3] = {{px0, py1 - 1}, {px0 + 8, py1 - 1}, {px0, py1 - 9}};
        polyA(r, c3, 3, 16, 22, 34, (int)(185 * a));
        SDL_Point c4[3] = {{px1 - 1, py1 - 1}, {px1 - 9, py1 - 1}, {px1 - 1, py1 - 9}};
        polyA(r, c4, 3, 16, 22, 34, (int)(185 * a));
    }

    // 布局：右半区（左簇 x<=300 由 ch3paint::drawHUD 占据）→ x 318..784，y 5..49
    const int x0 = 318, x1 = 784, bw = x1 - x0;
    const int by = 27, bh = 12;
    const int ph = ch3::clampi(bs.phase, 0, 2);

    // ---- 名称（左上，字距 1px；像素字 scale 1 mul 2）----
    {
        const char* nm = "MIRROR BRYSSA";
        int n = (int)strlen(nm), step = 13;
        int nx = x0 + 1;
        // 相位色小光晕在名字后方（克制）
        glowR(r, x0 + n * step * 0.5, 15, 60, m.pri.r, m.pri.g, m.pri.b, (int)(10 * a));
        for (int pass = 0; pass < 3; ++pass) {
            int ox = pass == 0 ? 1 : 0, oy = pass == 0 ? 2 : 0;
            int cr = pass == 0 ? 2 : (pass == 1 ? m.pri.r : 226);
            int cg = pass == 0 ? 3 : (pass == 1 ? m.pri.g : 234);
            int cb = pass == 0 ? 8 : (pass == 1 ? m.pri.b : 244);
            int aa = pass == 0 ? (int)(185 * a) : (pass == 1 ? (int)(86 * a) : (int)(255 * a));
            SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)aa);
            for (int i = 0; i < n; ++i) {
                if (nm[i] == ' ') continue;
                font.drawChar(r, nm[i], nx + i * step + ox, 8 + oy, 1, 2);
            }
        }
    }
    // ---- 相位 pips + 相位名（右上，右对齐到 x1）----
    {
        const char* phaseNames[3] = {"I - REFLECTION", "II - ECHO", "III - SHADOW"};
        const char* pn = phaseNames[ph];
        int pw = (int)strlen(pn) * 6;
        int px = x1 - pw;
        // 三个相位菱形 pip：当前相位点亮并脉动（P0 冰青 / P1 静紫 / P2 绯红）
        const Rgb pipOn[3] = {{176, 218, 238}, {194, 184, 236}, {234, 112, 122}};
        for (int s = 0; s < 3; ++s) {
            double pxp = px - 40 + s * 12;
            bool on = (s == ph);
            bool passed = (s < ph);
            int cr = on ? pipOn[ph].r : (passed ? m.pri.r : 62);
            int cg = on ? pipOn[ph].g : (passed ? m.pri.g : 72);
            int cb = on ? pipOn[ph].b : (passed ? m.pri.b : 88);
            ch3::fillDiamond(r, pxp, 15, on ? 3.8 : 3.0, on ? 4.8 : 3.8, cr, cg, cb, (int)((on ? 225 : (passed ? 155 : 110)) * a));
            if (on) {
                double pl = 0.5 + 0.5 * std::sin(anim * 0.16);
                glowR(r, pxp, 15, 8, m.pri.r, m.pri.g, m.pri.b, (int)((28 + 16 * pl) * a));
                ch3::fillDiamond(r, pxp, 15, 1.4, 2.0, 220, 230, 246, (int)(210 * a));
            }
        }
        for (int pass = 0; pass < 2; ++pass) {
            int ox = pass == 0 ? 1 : 0, oy = pass == 0 ? 2 : 0;
            font.drawStringColor(r, pn, px + ox, 11 + oy, 1, 2, 3, 8, (int)((pass == 0 ? 150 : 255) * a));
        }
        // 当前相位名：冰白偏相位色
        font.drawStringColor(r, pn, px, 11, 1, ilerp(194, m.hi.r, 0.5), ilerp(208, m.hi.g, 0.5), ilerp(226, m.hi.b, 0.5), (int)(214 * a));
    }

    // ---- 血条槽 ----
    fillR(r, x0 - 2, by - 2, bw + 4, bh + 4, 4, 6, 12, (int)(238 * a));
    fillR(r, x0, by, bw, bh, 7, 10, 17, (int)(248 * a));
    // 玻璃反光顶线
    fillR(r, x0, by, bw, 1, 72, 90, 112, (int)(70 * a));
    // 三段（每段 40 HP）：受控绯红 HP（当前段更亮，已过段略暗；相位由 pips/名称表达）
    {
        int segW = bw / 3;
        const Rgb crimLo[3] = {{116, 30, 40}, {130, 34, 44}, {142, 38, 48}};
        const Rgb crimMid[3] = {{160, 52, 62}, {174, 60, 70}, {188, 70, 78}};
        const Rgb crimHi[3] = {{204, 86, 90}, {216, 102, 100}, {228, 118, 114}};
        for (int s = 0; s < 3; ++s) {
            int sx = x0 + s * segW + (s == 0 ? 0 : 3);
            int sw = segW - (s == 0 ? 3 : (s == 2 ? 0 : 6));
            double sf = clamp01((frac - s / 3.0) * 3.0);
            int active = (ph == s) ? 1 : 0;
            int passed = (s < ph) ? 1 : 0;
            Rgb ca = active ? crimMid[s] : (passed ? crimLo[s] : Rgb{126, 50, 58});
            Rgb cb2 = active ? crimHi[s] : (passed ? Rgb{186, 80, 84} : Rgb{172, 80, 84});
            if (sf > 0.004) {
                int fw = (int)(sw * sf);
                // 段底（暗红）
                fillR(r, sx, by + 1, sw, bh - 2, ca.r / 4, ca.g / 4, ca.b / 4, (int)(226 * a));
                if (fw > 0) {
                    gradH(r, sx, by + 1, fw, bh - 2, ca.r, ca.g, ca.b, cb2.r, cb2.g, cb2.b, (int)((active ? 252 : 214) * a));
                    fillR(r, sx, by + 1, fw, 2, 246, 190, 182, (int)((active ? 88 : 46) * a));
                    fillR(r, sx, by + bh - 3, fw, 2, 38, 12, 22, (int)(140 * a));
                    // 段内玻璃竖纹（每 14px）
                    for (int gx = sx + 8; gx < sx + fw; gx += 14) {
                        fillR(r, gx, by + 2, 1, bh - 4, 14, 8, 16, (int)(30 * a));
                    }
                    // 当前段：脉动亮边
                    if (active) {
                        double pl = 0.5 + 0.5 * std::sin(anim * 0.15);
                        fillR(r, sx + fw - 2, by + 1, 2, bh - 2, 244, 206, 196, (int)((104 + 52 * pl) * a));
                        glowR(r, sx + fw, by + bh / 2, 10, 226, 96, 92, (int)((20 + 14 * pl) * a));
                    }
                }
            } else {
                fillR(r, sx, by + 1, sw, bh - 2, 7, 9, 15, (int)(226 * a));
                // 空槽斜纹
                for (int gx = sx + 6; gx < sx + sw; gx += 12) fillR(r, gx, by + 2, 2, bh - 4, 20, 22, 32, (int)(72 * a));
            }
            (void)passed;
            // 段刻度裂口（1/3、2/3）：深色槽 + 冷银菱形（不再是金）
            if (s > 0) {
                int nx = x0 + s * segW;
                fillR(r, nx - 2, by - 3, 4, bh + 6, 5, 8, 14, (int)(248 * a));
                fillR(r, nx - 1, by - 3, 2, bh + 6, 108, 126, 148, (int)(160 * a));
                ch3::fillDiamond(r, nx + 0.0, by - 6, 3.6, 4.4, 130, 148, 172, (int)(195 * a));
                ch3::fillDiamond(r, nx + 0.0, by - 6, 1.6, 2.2, 196, 210, 230, (int)(190 * a));
            }
        }
        // 血条两端冷钢小菱形（取代暖色碎镜装饰）
        for (int k = 0; k < 2; ++k) {
            double lx[4] = {0, 0.85, 0, -0.85}, ly[4] = {-1.25, 0, 1.25, 0};
            polyRot(r, x0 - 8 - k * 5, by + 2 + k * 3, lx, ly, 4, k * 0.6, 4.2 - k, 112, 130, 154, (int)((135 - k * 40) * a));
            polyRot(r, x1 + 8 + k * 5, by + 2 + k * 3, lx, ly, 4, -k * 0.6, 4.2 - k, 112, 130, 154, (int)((135 - k * 40) * a));
        }
    }
    // 血量前端亮线
    {
        int fw = (int)(bw * frac);
        if (fw > 2) fillR(r, x0 + fw - 2, by - 2, 2, bh + 4, 246, 212, 202, (int)((112 + 26 * std::sin(anim * 0.2)) * a));
    }
    // 转阶段瞬间：血条整体闪白
    if (bs.state == 3 && bs.stateTimer < 18) {
        double fl = 1.0 - bs.stateTimer / 18.0;
        fillR(r, x0, by, bw, bh, 220, 230, 244, (int)(70 * fl * a));
    }
    // 底饰：冷钢发丝线 + 两端小菱形（补足 HUD 面板下缘）
    lineA(r, x0, 45, x1, 45, 68, 86, 106, (int)(72 * a));
    ch3::fillDiamond(r, x0, 45, 2.4, 3.0, 118, 136, 158, (int)(165 * a));
    ch3::fillDiamond(r, x1, 45, 2.4, 3.0, 118, 136, 158, (int)(165 * a));
    (void)font;
}

// 登场名号 / 转阶段闪字（屏幕中上部大字）
static inline void drawBossCinematicText(SDL_Renderer* r, const Font& font, const ch3::Ch3View& v, const Mood& m, int anim) {
    if (!v.boss) return;
    const ch3::Ch3BossState& bs = *v.boss;
    // ---- 登场名号（introStep 3：stateTimer 75..99）----
    if (bs.state == 1 && bs.introStep >= 3) {
        double tl = (double)bs.stateTimer - 75.0;   // 0..24
        double a = clamp01(tl / 4.0) * (1.0 - clamp01((tl - 18.0) / 6.0));
        if (a > 0.01) {
            const char* nm = "MIRROR BRYSSA";
            const char* sub = "REFLECTION OF THE PILOT";
            const int Y = 306;
            // 墨玻璃牌匾（压住法阵/镜阶，保证标题/副题可读；与 Boss 条/共享冷终端 UI 同语言）
            {
                double px = 400 - 268, py = 288, pw = 536, ph = 110;
                fillR(r, (int)px + 3, (int)py + 4, (int)pw, (int)ph, 2, 3, 8, (int)(112 * a));
                gradV(r, (int)px, (int)py, (int)pw, (int)ph, 12, 18, 28, 5, 8, 14, (int)(238 * a));
                gradV(r, (int)px + 2, (int)py + 2, (int)pw - 4, 16, 52, 66, 86, 20, 28, 44, (int)(90 * a));
                for (int k = 0; k < 2; ++k) fillR(r, (int)px + 2, (int)py + 2 + k, (int)pw - 4, 1, 196, 214, 236, (int)((44 - k * 16) * a));
                lineA(r, px, py, px + pw - 1, py, 100, 120, 142, (int)(205 * a));
                lineA(r, px, py + ph - 1, px + pw - 1, py + ph - 1, 6, 9, 16, (int)(238 * a));
                lineA(r, px, py, px, py + ph - 1, 100, 120, 142, (int)(165 * a));
                lineA(r, px + pw - 1, py, px + pw - 1, py + ph - 1, 100, 120, 142, (int)(165 * a));
                lineA(r, px + 1, py + ph - 2, px + pw - 2, py + ph - 2, 60, 76, 96, (int)(90 * a));
                fillR(r, (int)px + 3, (int)py + 7, 3, (int)ph - 14, m.pri.r, m.pri.g, m.pri.b, (int)(190 * a));
                fillR(r, (int)px + pw - 6, (int)py + 7, 3, (int)ph - 14, m.pri.r, m.pri.g, m.pri.b, (int)(190 * a));
                ch3::fillDiamond(r, px + 13, py + ph * 0.5, 5.0, 7.0, m.pri.r, m.pri.g, m.pri.b, (int)(205 * a));
                ch3::fillDiamond(r, px + 13, py + ph * 0.5, 2.4, 3.4, 240, 246, 254, (int)(235 * a));
                ch3::fillDiamond(r, px + pw - 14, py + ph * 0.5, 5.0, 7.0, m.pri.r, m.pri.g, m.pri.b, (int)(205 * a));
                ch3::fillDiamond(r, px + pw - 14, py + ph * 0.5, 2.4, 3.4, 240, 246, 254, (int)(235 * a));
                SDL_Point c1[3] = {{(int)px, (int)py}, {(int)px + 9, (int)py}, {(int)px, (int)py + 9}};
                polyA(r, c1, 3, 176, 194, 216, (int)(105 * a));
                SDL_Point c2[3] = {{(int)(px + pw), (int)py}, {(int)(px + pw) - 9, (int)py}, {(int)(px + pw), (int)py + 9}};
                polyA(r, c2, 3, 176, 194, 216, (int)(105 * a));
                glowR(r, 400, 344, 240, m.pri.r, m.pri.g, m.pri.b, (int)(28 * a));
            }
            // 背景暗带（让标题压住法阵与人物）
            for (int k = 0; k < 14; ++k) {
                double u = (double)k / 13.0;
                int ww = 560 - (int)(std::fabs(u - 0.5) * 340);
                int aa = (int)((34 + 66 * (1.0 - std::fabs(u - 0.5) * 2.0)) * a);
                fillR(r, 400 - ww / 2, Y - 22 + k * 7, ww, 7, 4, 3, 10, aa);
            }
            // 横向光带
            fillAdd(r, 0, Y - 24, W, 2, m.pri.r, m.pri.g, m.pri.b, (int)(56 * a));
            fillAdd(r, 0, Y + 66, W, 2, m.pri.r, m.pri.g, m.pri.b, (int)(56 * a));
            glowR(r, 400, Y + 20, 280, m.pri.r, m.pri.g, m.pri.b, (int)(34 * a));
            // 大标题：像素字 scale 2 mul 2（20x28/字符，步进 24）
            int n = (int)strlen(nm);
            int step = 24;
            int x0 = 400 - (n * step - 4) / 2;
            for (int i = 0; i < n; ++i) {
                if (nm[i] == ' ') continue;
                double delay = std::fabs(i - (n - 1) * 0.5) * 0.045;
                double ca = clamp01((tl - 1.0) / 5.0 - delay);
                if (ca <= 0.01) continue;
                int cx = x0 + i * step;
                int gl = (tl < 7.0) ? (int)(std::sin((tl * 3.1 + i * 1.7) * 1.0) * (7.0 - tl)) : 0;
                // 暗影
                SDL_SetRenderDrawColor(r, 2, 3, 8, (Uint8)(210 * ca * a));
                font.drawChar(r, nm[i], cx + 2 + gl, Y + 2, 2, 2);
                // 相位色错位边（克制）
                SDL_SetRenderDrawColor(r, (Uint8)m.pri.r, (Uint8)m.pri.g, (Uint8)m.pri.b, (Uint8)(150 * ca * a));
                font.drawChar(r, nm[i], cx - 2 + gl, Y + 1, 2, 2);
                // 主字：冰白
                SDL_SetRenderDrawColor(r, 244, 248, 254, (Uint8)(255 * ca * a));
                font.drawChar(r, nm[i], cx + gl, Y, 2, 2);
                // 顶部高光
                SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)(120 * ca * a));
                font.drawChar(r, nm[i], cx + gl, Y - 1, 2, 2);
            }
            // 副题
            int sw = (int)strlen(sub) * 6;
            int sx = 400 - sw / 2;
            font.drawStringColor(r, sub, sx + 1, Y + 62, 1, 2, 2, 6, (int)(180 * a));
            font.drawStringColor(r, sub, sx, Y + 61, 1, ilerp(224, m.hi.r, 0.5), ilerp(234, m.hi.g, 0.5), ilerp(246, m.hi.b, 0.5), (int)(234 * a));
            // 两侧菱形 + 细线
            for (int side = 0; side < 2; ++side) {
                double dx = side == 0 ? x0 - 26 : x0 + n * step - 4 + 26;
                ch3::fillDiamond(r, dx, Y + 14, 6.4, 10, m.pri.r, m.pri.g, m.pri.b, (int)(220 * a));
                ch3::fillDiamond(r, dx, Y + 14, 3.0, 4.8, 240, 246, 254, (int)(235 * a));
                lineA(r, side == 0 ? dx - 46 : dx + 8, Y + 14, side == 0 ? dx - 8 : dx + 46, Y + 14, m.hi.r, m.hi.g, m.hi.b, (int)(140 * a));
            }
        }
    }
    // ---- 转阶段闪字（state 3：84 帧；标签前 ~60 帧）----
    if (bs.state == 3) {
        double t = (double)bs.stateTimer;
        double a = clamp01(t / 7.0) * (1.0 - clamp01((t - 48.0) / 12.0));
        if (a > 0.01) {
            const char* label = bs.phase >= 2 ? "III - SHADOW" : "II - ECHO";
            const char* sub = bs.phase >= 2 ? "THE MIRROR REMEMBERS YOU" : "EVERY REFLECTION IS HERS";
            int n = (int)strlen(label);
            int step = 24;
            int total = n * step - 4;
            int x0 = 400 - total / 2;
            const int Y = 280;
            int nAnim = anim + bs.stateTimer;
            // 墨玻璃牌匾（II 静紫 / III 克制绯红；压住法阵与角色，故障条叠在其上）
            {
                Rgb ac = bs.phase >= 2 ? Rgb{220, 84, 96} : Rgb{160, 146, 226};
                double px = 400 - 280, py = 238, pw = 560, ph = 126;
                fillR(r, (int)px + 4, (int)py + 5, (int)pw, (int)ph, 2, 3, 8, (int)(125 * a));
                gradV(r, (int)px, (int)py, (int)pw, (int)ph, 12, 18, 28, 5, 8, 14, (int)(238 * a));
                gradV(r, (int)px + 2, (int)py + 2, (int)pw - 4, 18, 50, 64, 84, 20, 28, 44, (int)(88 * a));
                for (int k = 0; k < 2; ++k) fillR(r, (int)px + 2, (int)py + 2 + k, (int)pw - 4, 1, 196, 214, 236, (int)((44 - k * 16) * a));
                lineA(r, px, py, px + pw - 1, py, ac.r, ac.g, ac.b, (int)(205 * a));
                lineA(r, px, py + ph - 1, px + pw - 1, py + ph - 1, ac.r, ac.g, ac.b, (int)(150 * a));
                lineA(r, px, py, px, py + ph - 1, ac.r, ac.g, ac.b, (int)(165 * a));
                lineA(r, px + pw - 1, py, px + pw - 1, py + ph - 1, ac.r, ac.g, ac.b, (int)(165 * a));
                lineA(r, px + 2, py + 2, px + pw - 3, py + 2, 204, 218, 238, (int)(100 * a));
                fillR(r, (int)px + 14, (int)py + 4, (int)pw - 28, 3, ac.r, ac.g, ac.b, (int)(188 * a));
                fillR(r, (int)px + 14, (int)py + 4, (int)pw - 28, 1, 238, 244, 254, (int)(138 * a));
                fillR(r, (int)px + 4, (int)py + 14, 3, (int)ph - 28, ac.r, ac.g, ac.b, (int)(178 * a));
                fillR(r, (int)px + pw - 7, (int)py + 14, 3, (int)ph - 28, ac.r, ac.g, ac.b, (int)(178 * a));
                for (int sx2 = 0; sx2 < 2; ++sx2) {
                    double dx2 = sx2 == 0 ? px + 16 : px + pw - 17;
                    ch3::fillDiamond(r, dx2, py + 12, 4.2, 4.2, ac.r, ac.g, ac.b, (int)(210 * a));
                    ch3::fillDiamond(r, dx2, py + 12, 1.8, 1.8, 240, 246, 254, (int)(230 * a));
                }
                SDL_Point c1[3] = {{(int)px, (int)py}, {(int)px + 10, (int)py}, {(int)px, (int)py + 10}};
                polyA(r, c1, 3, 176, 194, 216, (int)(105 * a));
                SDL_Point c2[3] = {{(int)(px + pw), (int)py}, {(int)(px + pw) - 10, (int)py}, {(int)(px + pw), (int)py + 10}};
                polyA(r, c2, 3, 176, 194, 216, (int)(105 * a));
                SDL_Point c3[3] = {{(int)px, (int)(py + ph)}, {(int)px + 10, (int)(py + ph)}, {(int)px, (int)(py + ph) - 10}};
                polyA(r, c3, 3, 16, 22, 34, (int)(185 * a));
                SDL_Point c4[3] = {{(int)(px + pw), (int)(py + ph)}, {(int)(px + pw) - 10, (int)(py + ph)}, {(int)(px + pw), (int)(py + ph) - 10}};
                polyA(r, c4, 3, 16, 22, 34, (int)(185 * a));
                glowR(r, 400, 300, 250, ac.r, ac.g, ac.b, (int)(32 * a));
            }
            // 背景压暗带 + 横向故障条
            for (int k = 0; k < 12; ++k) {
                int ww = 540 - (int)(std::fabs(k - 5.5) * 50);
                fillR(r, 400 - ww / 2, 256 + k * 8, ww, 8, 4, 3, 10, (int)((70 + 40 * std::sin(k * 1.3 + nAnim * 0.2)) * a));
            }
            double gl = 0.5 + 0.5 * std::sin(nAnim * 0.7);
            for (int k = 0; k < 4; ++k) {
                double y = 252 + k * 28 + std::sin(nAnim * 0.11 + k) * 4;
                fillAdd(r, 0, (int)y, W, 2, m.pri.r, m.pri.g, m.pri.b, (int)((34 + 24 * gl) * a));
                if (k % 2 == 0) fillAdd(r, 0, (int)y + 3, W, 1, m.hi.r, m.hi.g, m.hi.b, (int)(20 * a));
            }
            glowR(r, 400, Y + 22, 300, m.pri.r, m.pri.g, m.pri.b, (int)(46 * a));
            // 三遍：绯红错位（左）、青/紫错位（右）、主字
            for (int i = 0; i < n; ++i) {
                if (label[i] == ' ') continue;
                int cx = x0 + i * step;
                int jx = (int)(std::sin(nAnim * 0.9 + i * 2.3) * 3.0 * (1.0 - clamp01(t / 26.0)));
                // 左错位
                SDL_SetRenderDrawColor(r, 170, 44, 58, (Uint8)(160 * a));
                font.drawChar(r, label[i], cx - 3 + jx, Y + 1, 2, 2);
                // 右错位
                SDL_SetRenderDrawColor(r, 92, 172, 212, (Uint8)(120 * a));
                font.drawChar(r, label[i], cx + 3 - jx, Y - 1, 2, 2);
                // 暗影
                SDL_SetRenderDrawColor(r, 2, 3, 8, (Uint8)(225 * a));
                font.drawChar(r, label[i], cx + 2, Y + 3, 2, 2);
                // 主字
                SDL_SetRenderDrawColor(r, 242, 246, 252, (Uint8)(255 * a));
                font.drawChar(r, label[i], cx + jx, Y, 2, 2);
                // 顶部高光
                SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)(115 * a));
                font.drawChar(r, label[i], cx + jx, Y - 1, 2, 2);
            }
            // 上下饰线
            lineA(r, x0 - 44, Y - 8, x0 + total + 44, Y - 8, m.hi.r, m.hi.g, m.hi.b, (int)(150 * a));
            lineA(r, x0 - 44, Y + 36, x0 + total + 44, Y + 36, m.hi.r, m.hi.g, m.hi.b, (int)(150 * a));
            lineA(r, x0 - 44, Y - 6, x0 + total + 44, Y - 6, m.pri.r, m.pri.g, m.pri.b, (int)(90 * a));
            lineA(r, x0 - 44, Y + 38, x0 + total + 44, Y + 38, m.pri.r, m.pri.g, m.pri.b, (int)(90 * a));
            // 副题
            int sw = (int)strlen(sub) * 6;
            int sx = 400 - sw / 2;
            font.drawStringColor(r, sub, sx + 1, Y + 51, 1, 2, 2, 6, (int)(190 * a));
            font.drawStringColor(r, sub, sx, Y + 50, 1, ilerp(224, m.hi.r, 0.5), ilerp(234, m.hi.g, 0.5), ilerp(246, m.hi.b, 0.5), (int)(236 * a));
            // 两侧菱形
            for (int s = 0; s < 2; ++s) {
                double dx2 = s == 0 ? x0 - 62 : x0 + total + 62;
                ch3::fillDiamond(r, dx2, Y + 14, 7, 11, m.pri.r, m.pri.g, m.pri.b, (int)(215 * a));
                ch3::fillDiamond(r, dx2, Y + 14, 3.4, 5.6, 240, 246, 254, (int)(235 * a));
                glowR(r, dx2, Y + 14, 18, m.pri.r, m.pri.g, m.pri.b, (int)(50 * a));
            }
        }
    }
}

// 攻击名药丸（最后绘制：压在弹幕 / 激光 / 角色之上，永不被弹幕遮住）
//   STAGGERED / MIRROR DIVE / RE-EMERGING / MIRROR FAN / SHARD RING
//   MIRROR FAN 与 SHARD RING 统一锚在 Boss 上方（y-78，夹在安全区），避开朝向玩家的扇面弹道与锁定光束。
static inline void drawBossAttackLabels(SDL_Renderer* r, const Font& font, const ch3::Ch3View& v, const Mood& m, int anim) {
    if (!v.boss || v.phase != ch3::PH_BOSS) return;
    const ch3::Ch3BossState& bs = *v.boss;
    double x = bs.x + v.shakeX, y = bs.y + v.shakeY;
    if (bs.state == 4) {
        double bob = std::sin(anim * 0.4) * 2.0;
        drawPillLabel(r, font, "STAGGERED", x, ch3::clampd(y - 76 + bob, 84.0, 490.0), Rgb{250, 214, 150}, (int)(215 + 30 * std::sin(anim * 0.5)), 1);
        return;
    }
    if (bs.state == 2 && bs.untargetable > 0) {
        double prog = 1.0 - clamp01(bs.untargetable / 64.0);
        const char* lbl = prog > 0.72 ? "RE-EMERGING" : "MIRROR DIVE";
        drawPillLabel(r, font, lbl, x, ch3::clampd(bs.y + 36 + 62, 230.0, 522.0), Rgb{186, 164, 240}, (int)(200 + 40 * std::sin(anim * 0.3)), 1);
        return;
    }
    if (bs.state != 2) return;
    if (bs.attackPattern == 0) {
        double pulse = 0.55 + 0.45 * std::sin(anim * 0.28);
        drawPillLabel(r, font, "MIRROR FAN", x, ch3::clampd(y - 78, 84.0, 480.0), Rgb{240, 122, 128}, (int)(210 + 40 * pulse), 1);
    } else if (bs.attackPattern == 1) {
        double pulse = 0.5 + 0.5 * std::sin(anim * 0.22);
        drawPillLabel(r, font, "SHARD RING", x, ch3::clampd(y - 78, 84.0, 480.0), Rgb{188, 164, 240}, (int)(210 + 40 * pulse), 1);
    }
    (void)m;
}

// ===========================================================================
// 7. 2F 的 Boss 登场 / 战斗 / 击破绘制
// ===========================================================================
static inline BossVisual buildBossVisual(const ch3::Ch3View& v, const Mood& m, int anim, double& mirrorRipples,
                                         double& introReflectAlpha, double& introFigureAlpha, bool& reflectVisible) {
    (void)m;
    BossVisual bv;
    const ch3::Ch3BossState& bs = *v.boss;
    bv.wave = anim * 0.062;
    bv.phase = ch3::clampi(bs.phase, 0, 2);
    bv.enrage = bs.enraged ? 1.0 : 0.0;
    bv.x = bs.x + v.shakeX;
    bv.y = bs.y + 36 + v.shakeY;   // boss.y 是悬浮中心；图脚底在其下方
    bv.scale = 1.06;
    bv.glow = 1.0;
    bv.pose.wave = anim * 0.062;
    bv.pose.eye = 1.0;
    bv.pose.armR = 0.5;
    bv.pose.armL = 0.18;
    bv.pose.aimAngle = 0.62;
    double hpFrac = bs.maxHp > 0 ? (double)bs.hp / bs.maxHp : 0.0;
    bv.pose.crack = clamp01((1.0 - hpFrac) * 0.9 + bs.phase * 0.18);

    mirrorRipples = 0.0;
    introReflectAlpha = 0.0;
    introFigureAlpha = 1.0;
    reflectVisible = true;
    bv.shards = 1.0;

    if (bs.state == 0) {
        // 休眠：镜中只映出布莱萨的倒影（淡）
        introReflectAlpha = 0.34 + 0.10 * std::sin(anim * 0.04);
        introFigureAlpha = 0.0;
        reflectVisible = false;
        bv.spawn = 0.0;
        bv.x = 400 + v.shakeX;
        bv.y = 150 + v.shakeY + 44;
        bv.scale = 0.78;
        bv.pose.eye = 0.0;
        bv.glow = 0.6;
        mirrorRipples = 0.18;
    } else if (bs.state == 1) {
        // 登场（stateTimer 0..99；25 帧/步）：0 倒影涟漪 → 1 手贴镜 → 2 半身出镜 → 3 完全步出+睁眼
        double glow = clamp01(bs.mirrorGlow / 255.0);
        double st = (double)bs.stateTimer;
        bv.x = bs.x + v.shakeX;
        bv.y = bs.y + 36 + v.shakeY;
        bv.scale = 1.0;
        if (bs.introStep <= 0) {
            // 含对白冻结（stateTimer==0）与第 1 步：镜中倒影 + 涟漪渐强
            double p = clamp01(st / 24.0);
            introReflectAlpha = 0.42 + 0.30 * clamp01(p * 0.6 + glow * 0.6);
            introFigureAlpha = 0.0;
            bv.spawn = 0.0;
            bv.x = 400 + v.shakeX;
            bv.y = 150 + v.shakeY;
            bv.scale = 0.66;
            bv.pose.eye = 0.0;
            mirrorRipples = 0.3 + 0.35 * p;
            bv.glow = 0.6;
            bv.shards = 0.0;
        } else if (bs.introStep == 1) {
            // 手掌/剪影贴上镜面（绘制在玻璃裁剪区内）
            double p = clamp01((st - 25.0) / 25.0);
            introReflectAlpha = 0.5 + 0.25 * p;
            introFigureAlpha = 0.0;
            bv.spawn = 0.0;
            mirrorRipples = 0.75 + 0.25 * p;
            bv.pose.eye = 0.0;
            bv.glow = 0.7;
            bv.shards = 0.0;
        } else if (bs.introStep == 2) {
            // 出镜（步 2）：脚底从镜内 150 → 镜前台阶 196（从镜中走下台阶）
            double p = clamp01((st - 50.0) / 25.0);
            double e = easeOut(p);
            introReflectAlpha = 0.26 * (1.0 - e);
            bv.y = lerp(AR_MIRROR_FEET, 196.0, e) + v.shakeY;
            bv.scale = lerp(0.74, 1.0, e);
            bv.spawn = 0.35 + 0.65 * e;
            bv.pose.eye = 0.0;
            bv.pose.kneel = 0.34 * (1.0 - e);
            bv.pose.armR = 0.32 + 0.15 * e;
            bv.pose.aimAngle = 0.8;
            bv.pose.crack = 0.05;
            bv.pose.alpha = 0.55 + 0.45 * e;
            bv.mirrorSeam = 0.9 * (1.0 - e * 0.55);
            mirrorRipples = 0.9;
            bv.glow = 0.85;
            bv.shards = 0.0;
        } else {
            // 完全步出（步 3）：脚底 196 → 战斗落位（bs.y+36），睁眼、碎镜浮现、名号亮起
            double p = clamp01((st - 75.0) / 25.0);
            double e = easeOut(p);
            introReflectAlpha = 0.0;
            bv.spawn = 1.0;
            bv.scale = 1.0 + 0.06 * e;
            bv.y = lerp(196.0, bs.y + 36.0, e) + v.shakeY;
            bv.pose.eye = clamp01((p - 0.18) / 0.30);
            bv.pose.kneel = 0.14 * (1.0 - e);
            bv.pose.armR = 0.5;
            bv.pose.crack = 0.06;
            bv.mirrorSeam = 0.3 * (1.0 - e);
            mirrorRipples = 0.8 * (1.0 - e * 0.75);
            bv.glow = 1.0 + 0.8 * std::sin(clamp01((p - 0.2) / 0.5) * ch3::PI);
            bv.shards = clamp01((p - 0.12) / 0.55);
        }
    } else if (bs.state == 2) {
        // 战斗
        double bob = std::sin(anim * 0.065) * 5.0;
        bv.y = bs.y + 36 + v.shakeY + bob;
        bv.x = bs.x + v.shakeX + std::sin(anim * 0.041) * 3.0;
        bv.pose.flash = bs.flashTimer > 0 ? clamp01(bs.flashTimer / 8.0) : 0.0;
        bv.pose.eye = 1.0;
        if (bs.untargetable > 0) {
            // 潜镜 / 影步（64 帧；boss.x,y 已移到再现点）：只画暗影水洼与涟漪
            bv.submerged = true;
            bv.y = bs.y + 36 + v.shakeY;
            mirrorRipples = 0.85;
            reflectVisible = false;
            bv.shards = 0.0;
        } else {
            // 招式姿态
            if (bs.attackPattern == 0) {
                bv.pose.armR = 0.85;
                bv.pose.aimAngle = 0.55 + std::sin(anim * 0.09) * 0.25;
            } else if (bs.attackPattern == 1) {
                bv.pose.armR = 0.55;
                bv.pose.aimAngle = 0.95 - 0.3 * std::sin(anim * 0.1);
            } else if (bs.attackPattern == 2) {
                bv.pose.armR = 0.95;
                bv.pose.aimAngle = bs.laserAngle * ch3::D2R;
                if (bs.laserWarn > 0 || bs.laserActive > 0) bv.x += std::sin(anim * 1.7) * 1.3;
            } else {
                bv.pose.armR = 0.65;
                bv.pose.aimAngle = 0.8;
                bv.pose.lean = std::sin(anim * 0.12) * 3.0;
            }
        }
    } else if (bs.state == 3) {
        // 转阶段（84 帧）：后仰/跪地蓄势，碎镜爆散，阶段色调切换
        double p = clamp01(bs.stateTimer / 84.0);
        double e = easeOut(p);
        bv.x = bs.x + v.shakeX;
        bv.y = bs.y + 36 + v.shakeY;
        bv.pose.kneel = 0.38 * std::sin(p * ch3::PI);
        bv.pose.eye = 0.55 + 0.45 * e;
        bv.pose.crack = clamp01(0.25 + 0.55 * e);
        bv.pose.flash = p < 0.16 ? (1.0 - p / 0.16) * 0.95 : 0.0;
        bv.glow = 1.0 + 0.8 * std::sin(p * ch3::PI);
        bv.pose.armR = 0.25 + 0.35 * e;
        bv.pose.aimAngle = 1.1;
        bv.pose.lean = -3.0 * std::sin(p * ch3::PI);
        mirrorRipples = 0.8 * std::sin(p * ch3::PI);
    } else if (bs.state == 4) {
        // 受击僵直（24 帧）：短促后仰/跪地
        double p = clamp01(bs.stateTimer / 24.0);
        bv.x = bs.x + v.shakeX;
        bv.y = bs.y + 36 + v.shakeY;
        bv.pose.kneel = 0.5 * std::sin(p * ch3::PI);
        bv.pose.flash = 0.85 * (1.0 - p);
        bv.pose.crack = clamp01(0.5 + 0.25 * p);
        bv.pose.eye = 0.65;
        bv.pose.armR = 0.0;
        bv.pose.armL = 0.55;
        bv.pose.lean = -2.5 * std::sin(p * ch3::PI);
        mirrorRipples = 0.55 * (1.0 - p);
        bv.shards = 0.55;
    } else {
        // state 5 = 消散（PH_DYING，120 帧）
        double p = clamp01(bs.stateTimer / 120.0);
        bv.x = bs.x + v.shakeX;
        bv.y = bs.y + 36 + v.shakeY;
        bv.pose.kneel = 0.55 + 0.45 * easeOut(p);
        bv.pose.bow = 0.6 + 0.4 * p;
        bv.pose.eye = clamp01(1.0 - p * 0.85);
        double cut = v.cutscene ? clamp01(v.cutscene->darkDissolve / 100.0) : 0.0;
        bv.pose.crack = clamp01(0.58 + 0.42 * p + cut);
        bv.pose.dissolve = cut;
        bv.pose.open = 0.5 + 0.5 * p;
        bv.pose.alpha = 1.0 - clamp01((p - 0.74) / 0.26) * 0.85;
        bv.pose.flash = p < 0.18 ? (1.0 - p / 0.18) * 0.95 : (p > 0.45 && p < 0.58 ? 0.45 : 0.0);
        bv.glow = 1.0 - 0.45 * p;
        bv.glass = clamp01(p * 0.5 + cut * 1.5);
        bv.pose.armR = 0.0;
        bv.pose.armL = 0.55;
        mirrorRipples = 0.7 * p;
        bv.shards = 0.7 * (1.0 - p * 0.75);
    }
    return bv;
}

// 镜中倒影（休眠/登场阶段）：镜面里站着的布莱萨倒影
static inline void drawMirrorReflectionFigure(SDL_Renderer* r, double cx, double cyFeet, double scale,
                                              double alpha, int phase, const Mood& m, int anim, bool pressHand) {
    if (alpha <= 0.01) return;
    FigureStyle S = shadowStyle(m, phase);
    // 倒影偏银白/冷青（正常布莱萨的镜像）
    S.bodyR = 150; S.bodyG = 176; S.bodyB = 208;
    S.bodyHiR = 226; S.bodyHiG = 240; S.bodyHiB = 255;
    S.bodyLoR = 60; S.bodyLoG = 76; S.bodyLoB = 106;
    S.scarfR = 110; S.scarfG = 170; S.scarfB = 210;
    S.visorR = 150; S.visorG = 230; S.visorB = 255;
    S.cannonR = 60; S.cannonG = 80; S.cannonB = 112;
    S.metalR = 96; S.metalG = 112; S.metalB = 144;
    S.metalHiR = 210; S.metalHiG = 228; S.metalHiB = 250;
    S.legR = 64; S.legG = 84; S.legB = 116;
    Pose ps;
    ps.wave = anim * 0.05;
    ps.alpha = clamp01(alpha);
    ps.eye = 0.65 + 0.25 * std::sin(anim * 0.06);
    ps.armR = pressHand ? 0.9 : 0.35;
    ps.armL = pressHand ? 0.6 : 0.2;
    ps.aimAngle = 0.2;
    ps.lean = std::sin(anim * 0.03) * 1.5;
    if (pressHand) ps.handRaise = 0.35;
    Xf xf(cx, cyFeet, scale, scale, 255);
    Pen p(r, xf);
    drawFigure(p, S, ps, phase);
}

static inline void drawArenaPlayer(SDL_Renderer* r, const ch3::Ch3View& v, const Mood& m, int anim) {
    // 玩家 3D 接地：右下投影 + 接触暗影 + 冷光环 + 抛光地板倒影（角色本体由 ch3paint::drawBryssa 提供）
    double px = v.px + v.shakeX, py = v.py + v.shakeY;
    double bob = std::sin(anim * 0.12) * 0.8;
    // 右下投影（主光左上 → 右下落影）
    ellipseFill(r, px + 7, py + 15, 21, 6.5, 2, 2, 7, 110);
    ellipseFill(r, px + 12, py + 17, 13, 4.2, 2, 2, 7, 72);
    // 接触暗影
    ellipseFill(r, px, py + 14 + bob, 16, 5.2, 2, 3, 8, 175);
    ellipseFill(r, px + 1, py + 14 + bob, 9, 3.0, 7, 8, 18, 160);
    // 冷光环（选中/定位感）+ 相位微光（克制）
    ellipseRing(r, px, py + 14 + bob, 21, 7.4, 190, 232, 252, 90, 22);
    ellipseRing(r, px, py + 14 + bob, 27, 9.2, m.pri.r, m.pri.g, m.pri.b, 34, 22);
    glowR(r, px, py + 13, 22, m.pri.r, m.pri.g, m.pri.b, (int)(16 + 8 * std::sin(anim * 0.1)));
    // 抛光地板倒影（竖向短倒影；冷白 + 相位色；随呼吸渐隐）
    for (int i = 0; i < 3; ++i) {
        double w = 12 - i * 2.2;
        int a = 48 - i * 12;
        fillR(r, (int)(px - w * 0.5), (int)(py + 17 + i * 4.0), (int)w, 3, 176, 228, 252, a);
    }
    fillR(r, (int)(px - 2), (int)(py + 15), 4, 15, m.hi.r, m.hi.g, m.hi.b, 32);
}

// Boss 房间背景上的冲击/回声圈（转阶段、击破）
static inline void drawBossShockFx(SDL_Renderer* r, const ch3::Ch3View& v, const Mood& m, int anim) {
    (void)anim;
    if (!v.boss) return;
    const ch3::Ch3BossState& bs = *v.boss;
    double cx = bs.x + v.shakeX, cy = bs.y + 8 + v.shakeY;
    if (bs.state == 3) {
        double p = clamp01(bs.stateTimer / 84.0);
        double e = easeOut(p);
        for (int i = 0; i < 2; ++i) {
            double rr = 30 + e * (150 + i * 60);
            int a = (int)((110 - i * 40) * (1.0 - p));
            ellipseRing(r, cx, cy + 24, rr, rr * 0.5, m.pri.r, m.pri.g, m.pri.b, a, 40);
            ellipseRing(r, cx, cy + 24, rr * 0.86, rr * 0.43, m.hi.r, m.hi.g, m.hi.b, a * 2 / 3, 36);
        }
    }
    if (bs.state == 5) {
        double p = clamp01(bs.stateTimer / 120.0);
        for (int i = 0; i < 3; ++i) {
            double ph = clamp01(p * 1.4 - i * 0.12);
            if (ph <= 0.0 || ph >= 1.0) continue;
            double rr = 24 + ph * (190 + i * 40);
            int a = (int)(98 * (1 - ph) * (1 - p * 0.5));
            ellipseRing(r, cx, cy + 24, rr, rr * 0.5, m.hi.r, m.hi.g, m.hi.b, a, 40);
        }
    }
}

// 2F 击破（PH_DYING）：大镜玻璃开始碎裂的飞片（cutscene->shatter 0→60）
static inline void drawArenaMirrorShatter(SDL_Renderer* r, double mcx, double mcy, double mw, double mh,
                                          double shT, int anim, const Mood& m) {
    double st = clamp01(shT);
    if (st <= 0.01) return;
    double gx, gy, gw, gh;
    mirrorGlassRect(mcx, mcy, mw, mh, gx, gy, gw, gh);
    double cx = gx + gw * 0.5, cy = gy + gh * 0.56;
    for (int i = 0; i < 22; ++i) {
        double u = hash01((unsigned)(i * 17 + 3));
        double v = hash01((unsigned)(i * 19 + 5));
        double ox = gx + u * gw, oy = gy + v * gh;
        double dx = ox - cx, dy = oy - cy;
        double dl = std::sqrt(dx * dx + dy * dy) + 0.001;
        double spd = 0.6 + 1.1 * hash01((unsigned)(i * 23 + 7));
        double d = easeOut(st) * (30 + 130 * spd) * (0.6 + 0.5 * dl / (gw * 0.6));
        double fx = ox + dx / dl * d + std::sin(i * 2.1 + anim * 0.06) * 8 * st;
        double fy = oy + dy / dl * d * 0.85 - st * (18 + 42 * spd) + st * st * 22;
        double sz = (5.0 + 9.0 * hash01((unsigned)(i * 29 + 9))) * (1.0 - 0.2 * st);
        double rot = st * (2.6 + 2.0 * u) * (i % 2 ? 1 : -1) + i * 0.7;
        double lx[4] = {0.0, 0.9, 0.2, -0.8};
        double ly[4] = {-1.0, -0.2, 0.95, 0.5};
        polyRot(r, fx, fy, lx, ly, 4, rot, sz, 18, 22, 38, (int)(225 * (1 - 0.2 * st)));
        int cr = (i % 3 == 0) ? 236 : m.pri.r, cg = (i % 3 == 0) ? 240 : m.pri.g, cb = (i % 3 == 0) ? 248 : m.pri.b;
        polyRot(r, fx, fy, lx, ly, 4, rot, sz * 0.84, cr, cg, cb, (int)(150 * (1 - 0.3 * st)));
        double ex0 = fx + (0.0 * std::cos(rot) - (-1.0) * std::sin(rot)) * sz;
        double ey0 = fy + (0.0 * std::sin(rot) + (-1.0) * std::cos(rot)) * sz;
        double ex1 = fx + (0.9 * std::cos(rot) - (-0.2) * std::sin(rot)) * sz;
        double ey1 = fy + (0.9 * std::sin(rot) + (-0.2) * std::cos(rot)) * sz;
        lineAdd(r, ex0, ey0, ex1, ey1, 238, 246, 255, (int)(235 * (1 - 0.2 * st)));
        if (i % 5 == 0) starR(r, (int)fx, (int)fy, 3 + (i % 2) * 2, 244, 248, 255, (int)(190 * (1 - 0.3 * st)));
    }
    // 镜面破洞阴影
    double hw = gw * 0.5 * (0.15 + 0.6 * easeOut(st)), hh = gh * 0.5 * (0.15 + 0.6 * easeOut(st));
    if (hw > 2 && hh > 2) {
        ellipseFill(r, cx, cy, hw, hh, 3, 2, 8, (int)(180 * st));
        ellipseRing(r, cx, cy, hw, hh, 212, 228, 248, (int)(160 * st), 26);
    }
}

// ===========================================================================
// 8. 公开 API：drawBossScene
// ===========================================================================
static inline void drawBossScene(SDL_Renderer* r, const Font& font, const ch3::Ch3View& v) {
    if (!r) return;
    // 关键：SDL 默认 draw blend 可能是 NONE；本文件的像素字/字形带 alpha，必须先开 BLEND。
    SDL_BlendMode prevBlendMode;
    SDL_GetRenderDrawBlendMode(r, &prevBlendMode);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const ch3::Ch3BossState* bs = v.boss;
    int anim = v.animTimer;
    int phase = bs ? ch3::clampi(bs->phase, 0, 2) : 0;
    bool enraged = bs ? (bs->enraged != 0 || bs->state == 5) : false;
    double pulse = 0.5 + 0.5 * std::sin(anim * 0.08);
    Mood m = moodFor(phase, enraged, pulse);
    // PH_DYING：整体向银白/绯红过渡
    double dying = 0.0;
    if (v.phase == ch3::PH_DYING && bs) {
        dying = clamp01(bs->stateTimer / 120.0);
        m = moodFor(2, true, pulse);
        m.pri = mixRgb(m.pri, Rgb{236, 224, 222}, dying * 0.4);
        m.hi = mixRgb(m.hi, Rgb{244, 248, 255}, dying * 0.5);
    }
    double shakeAmt = v.shakeTimer > 0 ? 1.0 : 0.0;
    (void)shakeAmt;

    // ---- 1) 大厅背景 ----
    drawArenaBackdrop(r, v, m, anim);
    // 击破（PH_DYING）：镜面银白余晖的柔和铺光（平滑渐变 → 提亮但不增边缘）
    if (dying > 0.01) {
        glowR(r, 400 + v.shakeX, 240 + v.shakeY, 230, m.hi.r, m.hi.g, m.hi.b, (int)(26 * dying));
    }

    // ---- 2) 大镜（背板 → 玻璃 → 倒影/贴镜 → 镜框雕饰） ----
    double mcx, mcy, mw, mh;
    arenaMirrorRect(mcx, mcy, mw, mh);
    MirrorFx mfx;
    mfx.pri = m.pri; mfx.sec = m.sec; mfx.hi = m.hi; mfx.warm = m.warm;
    mfx.anim = anim;
    double bossHpFrac = (bs && bs->maxHp > 0) ? (double)bs->hp / bs->maxHp : 0.0;
    double dmg = 1.0 - clamp01(bossHpFrac);
    // 大镜是"深镜/反射虚空"：战斗期只留很低的相位泛光，Boss 剪影才压得住；仅在登场/贴镜/激光/转阶段/击破时提亮
    {
        double mg = bs ? clamp01(bs->mirrorGlow / 255.0) : 0.5;
        if (bs && bs->state <= 1) mfx.glow = clamp01(0.20 + 0.86 * mg);
        else mfx.glow = clamp01(0.13 + 0.09 * phase);
    }
    mfx.crack = bs ? clamp01(phase * 0.22 + dmg * 0.40) : 0.0;
    mfx.bleed = bs ? clamp01((phase == 2 ? 0.52 : (phase == 1 ? 0.16 : 0.0)) + dmg * 0.24) : 0.0;
    if (bs && bs->state == 5) {
        if (v.cutscene) mfx.crack = std::max(mfx.crack, clamp01(v.cutscene->crack / 100.0 + 0.35));
        mfx.crack = std::max(mfx.crack, 0.5 + dying * 0.5);
        mfx.bleed = std::max(mfx.bleed, 0.6 + dying * 0.4);
        mfx.ripples = std::max(mfx.ripples, dying * 0.9);
        mfx.shatter = v.cutscene ? clamp01(v.cutscene->shatter / 100.0) : 0.0;
    }
    if (bs && bs->state == 3) {
        double p = clamp01(bs->stateTimer / 84.0);
        double sp = std::sin(p * ch3::PI);
        mfx.crack = clamp01(mfx.crack + 0.3 * sp);
        mfx.bleed = std::max(mfx.bleed, 0.75 * sp);
        mfx.ripples = std::max(mfx.ripples, 0.8 * sp);
        mfx.glow = clamp01(mfx.glow + 0.5 * sp);
    }
    if (bs && bs->state == 1) {
        mfx.ripples = std::max(mfx.ripples, 0.45 + 0.55 * clamp01(1.0 - bs->mirrorGlow / 255.0));
    }
    if (bs && bs->state == 2 && bs->attackPattern == 2 && (bs->laserWarn > 0 || bs->laserActive > 0)) {
        mfx.glow = std::min(1.0, mfx.glow + 0.42);
    }
    if (bs && bs->state == 2 && bs->untargetable > 0) {
        mfx.ripples = std::max(mfx.ripples, 0.7);
    }

    double mirrorRipples = 0, introReflectAlpha = 0, introFigureAlpha = 0;
    bool reflectVisible = true;
    BossVisual bv;
    if (bs) bv = buildBossVisual(v, m, anim, mirrorRipples, introReflectAlpha, introFigureAlpha, reflectVisible);
    mfx.ripples = std::max(mfx.ripples, mirrorRipples);

    // 镜框背板（底座 + 外墙）先画，玻璃再盖上
    drawMirrorFrameBack(r, mcx + v.shakeX, mcy + v.shakeY, mw, mh, mfx, true);
    // 镜面玻璃
    drawMirrorGlassSurface(r, mcx + v.shakeX, mcy + v.shakeY, mw, mh, mfx, anim, 3);

    // 镜中倒影 / 贴镜的手（裁剪到玻璃区域）+ 战斗期的"镜中另一侧"倒影
    {
        double gx, gy, gw, gh;
        mirrorGlassRect(mcx + v.shakeX, mcy + v.shakeY, mw, mh, gx, gy, gw, gh);
        bool needClip = (introReflectAlpha > 0.01 && bs) || (bs && bs->state >= 2);
        if (needClip) {
            SDL_Rect clip = {(int)gx, (int)gy, (int)gw, (int)gh};
            SDL_RenderSetClipRect(r, &clip);
            if (bs && bs->state == 1 && bs->introStep == 1) {
                // 手掌/剪影贴上镜面：掌心光 + 涟漪 + 掌心裂纹
                double p = clamp01((bs->stateTimer - 25.0) / 25.0);
                double hx = gx + gw * 0.5, hy = gy + gh * 0.54;
                // 涟漪从掌心扩散
                for (int k = 0; k < 3; ++k) {
                    double ph = std::fmod(anim * 0.045 + k * 0.33, 1.0);
                    double rr = 10 + 32 * ph;
                    ellipseRing(r, hx, hy, rr, rr * 0.62, m.hi.r, m.hi.g, m.hi.b, (int)(118 * (1 - ph) * p), 26);
                    ellipseRing(r, hx, hy, rr * 0.72, rr * 0.45, m.pri.r, m.pri.g, m.pri.b, (int)(82 * (1 - ph) * p), 22);
                }
                glowR(r, hx, hy, 24, m.hi.r, m.hi.g, m.hi.b, (int)(38 + 32 * p));
                // 贴在玻璃上的手掌：被背后的镜光透亮（银青/暖白剪影 + 亮边 + 指缝暗影）
                double hsc = 0.98 + 0.22 * p;
                // 掌底暗影（贴玻璃的接触阴影）
                ellipseFill(r, hx + 2, hy + 4, 16 * hsc, 18 * hsc, 8, 8, 18, (int)(120 * p));
                for (int f = 0; f < 5; ++f) {
                    double ang = -1.36 + f * 0.46;
                    double len = (f == 0 || f == 4) ? 15 : 22;
                    double bx2 = hx + std::cos(ang) * 9 * hsc, by2 = hy + std::sin(ang) * 9 * hsc;
                    double ex2 = bx2 + std::cos(ang) * len * hsc, ey2 = by2 + std::sin(ang) * len * hsc;
                    // 暗轮廓
                    thickA(r, bx2, by2, ex2, ey2, 9.0 * hsc, 12, 12, 26, (int)(225 * (0.55 + 0.45 * p)));
                    // 透亮的手指（银青 → 暖白）
                    thickA(r, bx2, by2, ex2, ey2, 6.2 * hsc, 150, 196, 224, (int)(205 * (0.55 + 0.45 * p)));
                    thickA(r, bx2 + 1.2, by2 - 1.2, ex2 + 1.2, ey2 - 1.2, 2.6 * hsc, 238, 248, 254, (int)(190 * p));
                    // 指尖高光（冷银白）
                    glowR(r, ex2, ey2, 7 * hsc, 244, 248, 255, (int)(92 * p));
                }
                // 掌心（透光 + 掌纹）
                ellipseFill(r, hx, hy + 2, 15.5 * hsc, 17.5 * hsc, 10, 10, 22, (int)(235 * (0.55 + 0.45 * p)));
                ellipseFill(r, hx, hy + 2, 13.0 * hsc, 15.0 * hsc, 156, 198, 224, (int)(210 * (0.55 + 0.45 * p)));
                ellipseFill(r, hx - 1, hy, 9.0 * hsc, 11.0 * hsc, 226, 240, 250, (int)(190 * p));
                // 掌纹
                thickA(r, hx - 6 * hsc, hy - 3 * hsc, hx + 2 * hsc, hy + 2 * hsc, 1.8, 50, 60, 96, (int)(160 * p));
                thickA(r, hx - 5 * hsc, hy + 6 * hsc, hx + 5 * hsc, hy + 4 * hsc, 1.6, 50, 60, 96, (int)(150 * p));
                ellipseRing(r, hx, hy + 2, 15.5 * hsc, 17.5 * hsc, 246, 246, 242, (int)(176 * p), 26);
                // 腕部（从镜面向下没入）
                thickA(r, hx, hy + 16 * hsc, hx, hy + 34 * hsc, 13.0 * hsc, 12, 12, 26, (int)(220 * p));
                thickA(r, hx - 1.5, hy + 16 * hsc, hx - 1.5, hy + 34 * hsc, 8.0 * hsc, 128, 168, 206, (int)(190 * p));
                // 掌心接触点的裂纹光
                for (int i = 0; i < 8; ++i) {
                    double a2 = i * 2.0 * ch3::PI / 8.0 + 0.3;
                    double l = 16 + 30 * hash01((unsigned)(i * 13 + 3));
                    lineA(r, hx + std::cos(a2) * 12 * hsc, hy + 2 + std::sin(a2) * 12 * hsc,
                          hx + std::cos(a2) * l, hy + 2 + std::sin(a2) * l * 0.74, m.hi.r, m.hi.g, m.hi.b, (int)(170 * p));
                    lineA(r, hx + std::cos(a2) * 12 * hsc + 1, hy + 2 + std::sin(a2) * 12 * hsc,
                          hx + std::cos(a2) * l + 1, hy + 2 + std::sin(a2) * l * 0.74, 255, 255, 255, (int)(120 * p));
                }
                glowR(r, hx, hy + 2, 24 + 18 * p, m.pri.r, m.pri.g, m.pri.b, (int)(100 * p));
            } else if (introReflectAlpha > 0.01) {
                // 倒影中的布莱萨（较淡、偏银青；脚底落在玻璃下缘）
                drawMirrorReflectionFigure(r, 400 + v.shakeX, AR_MIRROR_FEET + v.shakeY, 0.66, introReflectAlpha, phase, m, anim, false);
            }
            // 战斗/转阶段/击破：镜中"另一侧"的布莱萨倒影（比本体更暗、偏冷/偏玻璃；给大镜深度与剪影对照）
            if (bs && bs->state >= 2) {
                double ra = 0.0;
                double rk = 0.0, rey = 0.55, rbow = 0.0;
                if (bs->state == 2) { ra = bs->untargetable > 0 ? 0.18 : 0.38; }
                else if (bs->state == 3) { ra = 0.46; rey = 0.8; }
                else if (bs->state == 4) { ra = 0.36; rk = 0.4; rey = 0.35; }
                else { ra = 0.42 * (1.0 - dying * 0.55); rk = 0.55 + 0.35 * dying; rey = clamp01(1.0 - dying); rbow = 0.4; }
                if (ra > 0.02) {
                    FigureStyle RS = shadowStyle(m, phase);
                    RS.bodyR = ilerp(RS.bodyR, 168, 0.55); RS.bodyG = ilerp(RS.bodyG, 184, 0.55); RS.bodyB = ilerp(RS.bodyB, 218, 0.55);
                    RS.bodyHiR = ilerp(RS.bodyHiR, 220, 0.5); RS.bodyHiG = ilerp(RS.bodyHiG, 232, 0.5); RS.bodyHiB = ilerp(RS.bodyHiB, 250, 0.5);
                    RS.scarfR = ilerp(RS.scarfR, 140, 0.4); RS.scarfG = ilerp(RS.scarfG, 96, 0.4); RS.scarfB = ilerp(RS.scarfB, 150, 0.4);
                    Pose rp;
                    rp.wave = anim * 0.05;
                    rp.eye = rey;
                    rp.crack = mfx.crack * 0.85;
                    rp.kneel = rk;
                    rp.bow = rbow;
                    rp.armR = bs->state == 2 ? 0.55 : 0.15;
                    rp.aimAngle = 0.7;
                    rp.armL = 0.2;
                    rp.alpha = ra;
                    rp.dissolve = (bs->state == 5) ? clamp01(dying * 0.7) : 0.0;
                    Pen rp2(r, Xf(400 + v.shakeX, AR_MIRROR_FEET + v.shakeY, 0.68, 0.68, 255));
                    drawFigure(rp2, RS, rp, phase);
                    // 倒影上的镜面波纹
                    for (int k = 0; k < 3; ++k) {
                        double yy = gy + gh * (0.62 + k * 0.12) + std::sin(anim * 0.06 + k) * 2;
                        lineA(r, gx + 6, yy, gx + gw - 6, yy, 190, 204, 240, (int)(26 * ra / 0.42));
                    }
                }
            }
            // 倒影上的玻璃反光
            SDL_Point gp[4] = {{(int)(gx + gw * 0.10), (int)gy}, {(int)(gx + gw * 0.28), (int)gy},
                               {(int)(gx + gw * 0.50), (int)(gy + gh)}, {(int)(gx + gw * 0.32), (int)(gy + gh)}};
            polyA(r, gp, 4, 210, 230, 255, 12);
            SDL_RenderSetClipRect(r, nullptr);
        }
    }

    // 镜框雕饰（压在玻璃与倒影之上）
    drawMirrorFrameTrim(r, mcx + v.shakeX, mcy + v.shakeY, mw, mh, mfx);
    // 镜前 3D 台阶 + 镜体投影（压住镜框底缘；台阶可行走）
    drawArenaMirrorDais(r, m, anim, v.shakeX, v.shakeY);
    // 击破段：镜面玻璃开始碎裂（cutscene->shatter 0→60）
    if (bs && bs->state == 5 && v.cutscene && v.cutscene->shatter > 0) {
        drawArenaMirrorShatter(r, mcx + v.shakeX, mcy + v.shakeY, mw, mh, v.cutscene->shatter / 100.0, anim, m);
    }
    // 镜框边缘相位冷光（克制；深镜不抢剪影）
    glowR(r, mcx + v.shakeX, mcy + v.shakeY, mw * 0.62, m.pri.r, m.pri.g, m.pri.b, (int)(7 + 14 * mfx.glow));

    // 登场出镜（introStep 2/3）：镜前涟漪 + 连接镜面的光丝（人物随后按正常顺序画在镜框/台阶之上）
    if (bs && bs->state == 1 && (bs->introStep == 2 || bs->introStep == 3)) {
        double p = clamp01((bs->stateTimer - 50.0) / 25.0);
        if (bs->introStep == 3) p = 1.0;
        for (int k = 0; k < 3; ++k) {
            double ph = clamp01(p * 1.15 - k * 0.18);
            if (ph <= 0.0 || ph >= 1.0) continue;
            ellipseRing(r, 400 + v.shakeX, 158 + v.shakeY, 46 + 78 * ph, 11 + 18 * ph, m.hi.r, m.hi.g, m.hi.b, (int)(170 * (1 - ph) * (0.35 + 0.65 * p)), 30);
            ellipseRing(r, 400 + v.shakeX, 158 + v.shakeY, 32 + 54 * ph, 8 + 12 * ph, m.pri.r, m.pri.g, m.pri.b, (int)(130 * (1 - ph) * (0.35 + 0.65 * p)), 26);
        }
        glowR(r, 400 + v.shakeX, 156 + v.shakeY, 56, m.pri.r, m.pri.g, m.pri.b, (int)(34 + 26 * p));
        // 镜面→人物之间的光丝（出镜牵引）
        for (int i = 0; i < 4; ++i) {
            double yy = 150 + i * 9.0;
            lineAdd(r, 400 - 18 + v.shakeX, yy + v.shakeY, 400 - 34 + v.shakeX, yy + 4 + v.shakeY, m.hi.r, m.hi.g, m.hi.b, (int)(48 * (1 - p * 0.5)));
            lineAdd(r, 400 + 18 + v.shakeX, yy + v.shakeY, 400 + 34 + v.shakeX, yy + 4 + v.shakeY, m.hi.r, m.hi.g, m.hi.b, (int)(48 * (1 - p * 0.5)));
        }
    }

    // ---- 3) 残影 / 分身（v.clones）——按脚底 y 与 Boss 做前后遮挡排序 ----
    double bossFeetY = bs ? bv.y : 1e9;
    auto drawOneClone = [&](size_t i) {
        const ch3::Ch3Clone& c = (*v.clones)[i];
        if (!c.active) return;
        bool targeted = (v.lock.active && v.lock.targetKind == ch3::LT_CLONE &&
                         (int)i == v.lock.targetIndex);
        drawEchoClone(r, c.x + v.shakeX, c.y + 44 + v.shakeY, c.phase, c.timer, c.life, c.flashTimer > 0 ? clamp01(c.flashTimer / 8.0) : 0.0,
                      0.90, anim + (int)(c.phase * 40), m, targeted, font);
    };
    if (v.clones) {
        for (size_t i = 0; i < v.clones->size(); ++i)
            if ((*v.clones)[i].active && (*v.clones)[i].y + 44.0 < bossFeetY) drawOneClone(i);
    }

    // ---- 4) Boss 本体（战斗 / 转阶段 / 僵直 / 消散 / 登场出镜） ----
    if (bs) {
        drawBossShockFx(r, v, m, anim);
        // 地面暗影拖尾（与镜面相连的暗影；潜镜时由水洼接管）
        if (bv.spawn > 0.05 && !bv.submerged && bs->state != 1) {
            double trailA = (bs->state == 2 ? 0.5 : 0.7);
            for (int i = 1; i <= 3; ++i) {
                double ty = bv.y + 3 + i * 4.0;
                double w2 = (28 - i * 5) * bv.scale;
                ellipseFill(r, bv.x - i * 2.0, ty, w2, w2 * 0.34, 6 + bv.phase * 3, 4, 12, (int)(60 * trailA));
            }
            ellipseFill(r, bv.x, bv.y + 1, 30, 9, m.pri.r, m.pri.g, m.pri.b, (int)(30 * trailA));
        }
        if (bs->state == 2 && bs->untargetable > 0) {
            // 潜镜：水洼漩涡 + 再现符文 + 成形暗影（明确标出 Boss 将在此现身）
            drawMirrorDiveFx(r, *bs, m, anim, v.shakeX, v.shakeY);
        } else if (bv.spawn > 0.01) {
            drawMirrorBryssa(r, bv, m, reflectVisible);
        }
    }

    // ---- 4b) 位于 Boss 前方的残影（脚底 y >= Boss 脚底）----
    if (v.clones) {
        for (size_t i = 0; i < v.clones->size(); ++i)
            if ((*v.clones)[i].active && (*v.clones)[i].y + 44.0 >= bossFeetY) drawOneClone(i);
    }

    // ---- 5) 玩家 + 玩家子弹 ----
    drawArenaPlayer(r, v, m, anim);
    {
        int facing = v.facing;
        ch3paint::setBryssaCannon(v.hasCannon != 0);
        ch3paint::drawBryssa(r, v.px + v.shakeX, v.py + v.shakeY, facing, v.walkPhase, v.invFrames, 1.0, 255);
    }
    drawPlayerBullets(r, v);

    // ---- 6) 招式预警（非激光）+ 敌弹 + 激光 ----
    drawBossTelegraphs(r, font, v, m, anim);
    drawBossBullets(r, v, m, anim);
    drawBossLaser(r, font, v, m, anim);
    drawBossAttackLabels(r, font, v, m, anim);   // 名称药丸最后画：永不被弹幕/光束盖住

    // 棱镜炮命中/光束 + 锁定环：仅 PH_BOSS 绘制（PH_DYING 起不显示锁定/充能，避免残留“LOCKING”）
    if (v.phase == ch3::PH_BOSS) {
        if (v.beam.active) ch3paint::drawPrismBeam(r, v);
        if (v.lock.active || v.lock.held || v.lock.search || v.lock.chainFlash > 0) ch3paint::drawLockOn(r, v);
    }

    // ---- 7) 前景 FX（尘粒、余烬、暗角、颗粒） ----
    drawArenaFx(r, v, m, anim);

    // ---- 8) HUD：先画基础 HUD（左簇 + 底栏 + 顶面板），Boss 条覆盖右半区，再叠大字演出 ----
    ch3paint::drawHUD(r, font, v, true);
    drawBossBar(r, font, v, m, anim);
    drawBossCinematicText(r, font, v, m, anim);

    // ---- 10) 全局覆盖：受击白闪 / 淡出 / 死亡淡出 ----
    {
        int wf = ch3::clampi(v.whiteFlash, 0, 255);
        if (v.phase == ch3::PH_DYING && bs) {
            // lead 在 updateDying 里驱动 cutscene.flashWhite（f=96 脉冲 90，之后升到 140）
            if (v.cutscene) wf = std::max(wf, ch3::clampi(v.cutscene->flashWhite, 0, 255));
            double p = clamp01(bs->stateTimer / 120.0);
            if (p > 0.82) wf = std::max(wf, (int)(255 * clamp01((p - 0.82) / 0.18) * 0.9));
        }
        if (wf > 0) {
            fillR(r, 0, 0, W, H, 246, 250, 255, wf);
        }
        int fa = ch3::clampi(v.fadeAlpha, 0, 255);
        if (fa > 0) fillR(r, 0, 0, W, H, 0, 0, 0, fa);
        if (v.deadFade > 0) fillR(r, 0, 0, W, H, 0, 0, 0, ch3::clampi(v.deadFade, 0, 255));
    }
    SDL_SetRenderDrawBlendMode(r, prevBlendMode);
}

// ===========================================================================
// 9. 过场：PH_ENDING（19.0s / 1140 帧，7 节拍）
// ===========================================================================
// 节拍（由 lead 驱动，cs->beat / cs->frame 与本文件常量一致）：
//   beat 0 [0,120)   镜之布莱萨跪地、裂纹、睁眼；字幕 0/1
//   beat 1 [120,300) 她碎成暗片→银光，镜面开始清亮；字幕 2
//   beat 2 [300,480) 镜面清亮，白线展开成缝，露出驾驶舱与玛莎；字幕 3
//   beat 3 [480,660) 玛莎的手穿过镜面；字幕 4/5
//   beat 4 [660,800) 布莱萨伸手；镜面涟漪、裂纹扩张
//   beat 5 [800,980) 镜面闭合封印、碎镜爆散、白线骤亮、手/线回缩
//   beat 6 [980,1140) 白场 → 余晖 → 黑场
namespace end {
static const int BEAT_T[8] = {0, 120, 300, 480, 660, 800, 980, 1140};
}

// 过场专用：真实布莱萨（象牙白 + 青蓝目镜 + 长围巾）位于大厅中
struct CutBryssa {
    double x, y;       // 脚底中心（世界坐标）
    double scale;
    double reach;      // 0..1 伸手
    double kneel;      // 0..1 踉跄/跪
    double recoil;     // 0..1 被震退
    double alpha;
    double wave;
    double glow;       // 受白线照亮
    CutBryssa() : x(462), y(502), scale(1.0), reach(0), kneel(0), recoil(0), alpha(1), wave(0), glow(0.4) {}
};

// 玛莎的手（穿过镜面伸向布莱萨）：建立手部局部坐标，返回掌心世界坐标与指尖位置
static inline void marthasHandGeom(double reach01, double& hx, double& hy, double& angle, double& handScale) {
    // 起点在镜内白线开口处 (400, ~246)，沿前方穿出镜面伸向布莱萨：
    // 掌心 (406, 360)，指尖 ~(414, 384)，与布莱萨举起的手（~424, 372）将触未触。
    double e = easeOut(reach01);
    hx = 401.0 + 5.0 * e;
    hy = 252.0 + 98.0 * e;
    angle = 1.36 - 0.10 * e;   // 指向下方略偏右
    handScale = 1.35 + 0.22 * e;
}

// 玛莎的手（焦点暖调）：飞行服袖管（深钢 + 象牙/香槟受光 + 冷银袖口）+ 手套（掌 + 四指 + 拇指，象牙轮廓光）。
// 用世界坐标经 Pen 变换；返回掌心/指尖世界坐标供“将触未触”的火花定位。
static inline void drawMarthasHand(const Pen& p, double reach01, double alpha, double glowAmt, int anim, const Mood& m,
                                   double& palmWX, double& palmWY, double& tipWX, double& tipWY) {
    (void)m;
    double hx, hy, ang, hs;
    marthasHandGeom(reach01, hx, hy, ang, hs);
    palmWX = hx; palmWY = hy;
    double dx = std::cos(ang), dy = std::sin(ang);
    double nx = -dy, ny = dx;
    if (alpha <= 0.01) {
        double e = easeOut(reach01);
        tipWX = hx + 20.0 * hs * std::cos(ang - 0.05);
        tipWY = hy + 20.0 * hs * std::sin(ang - 0.05);
        (void)e;
        return;
    }
    double a = clamp01(alpha);
    int A = (int)(255 * a);
    double cs = std::fabs(p.x.sx);
    double wx = std::max(0.75, p.x.sx), wy = std::max(0.75, p.x.sy);
    double csAvg = (cs + std::fabs(p.x.sy)) * 0.5;

    // ---- 1) 袖管：从镜内开口 (401, 250) 沿曲线到手腕（平滑锥形 + 受光/背光 + 单道金属袖口）----
    {
        double Rx = 401.0, Ry = 250.0;
        double Wx = hx - 11.0 * hs * dx, Wy = hy - 11.0 * hs * dy;
        double Cx = 398.0, Cy = Ry + (Wy - Ry) * 0.55 - 3.0;
        const int N = 8;
        double cxs[N + 1], cys[N + 1], hws[N + 1];
        for (int i = 0; i <= N; ++i) {
            double t = (double)i / N;
            double u = 1.0 - t;
            cxs[i] = u * u * Rx + 2.0 * u * t * Cx + t * t * Wx;
            cys[i] = u * u * Ry + 2.0 * u * t * Cy + t * t * Wy;
            hws[i] = lerp(26.0, 16.5, t);
        }
        // 手臂局部侧向：用手掌法向 (nx,ny) —— 手臂大致竖直，足够贴合
        Pt outline[20], body[20], wl[20], dl[20];
        for (int i = 0; i <= N; ++i) {
            outline[i].x = cxs[i] + nx * (hws[i] + 1.6); outline[i].y = cys[i] + ny * (hws[i] + 1.6);
            body[i].x = cxs[i] + nx * hws[i] * 0.90; body[i].y = cys[i] + ny * hws[i] * 0.90;
            wl[i].x = cxs[i] + nx * hws[i] * 0.84; wl[i].y = cys[i] + ny * hws[i] * 0.84;
            dl[i].x = cxs[i] - nx * hws[i] * 0.90; dl[i].y = cys[i] - ny * hws[i] * 0.90;
        }
        for (int i = N; i >= 0; --i) {
            int k = N + 1 + (N - i);
            outline[k].x = cxs[i] - nx * (hws[i] + 1.6); outline[k].y = cys[i] - ny * (hws[i] + 1.6);
            body[k].x = cxs[i] - nx * hws[i] * 0.90; body[k].y = cys[i] - ny * hws[i] * 0.90;
            wl[k].x = cxs[i] + nx * hws[i] * 0.20; wl[k].y = cys[i] + ny * hws[i] * 0.20;
            dl[k].x = cxs[i] - nx * hws[i] * 0.26; dl[k].y = cys[i] - ny * hws[i] * 0.26;
        }
        // 暗轮廓 → 袖管主体 → 象牙受光带 → 冷背光带
        penPoly(p, outline, 2 * (N + 1), 10, 8, 18, A);
        penPoly(p, body, 2 * (N + 1), 40, 40, 54, A);
        penPoly(p, wl, 2 * (N + 1), 148, 128, 106, (int)(A * 0.92));
        penPoly(p, dl, 2 * (N + 1), 15, 17, 34, (int)(A * 0.92));
        // 棱线高光（暖缘 / 中缝 / 冷缘）
        for (int i = 1; i <= N; ++i) {
            penLine(p, cxs[i - 1] + nx * hws[i - 1] * 0.80, cys[i - 1] + ny * hws[i - 1] * 0.80,
                    cxs[i] + nx * hws[i] * 0.80, cys[i] + ny * hws[i] * 0.80, 252, 238, 210, (int)(A * 0.9), 1.7);
            penLine(p, cxs[i - 1] + nx * hws[i - 1] * 0.10, cys[i - 1] + ny * hws[i - 1] * 0.10,
                    cxs[i] + nx * hws[i] * 0.10, cys[i] + ny * hws[i] * 0.10, 236, 218, 188, (int)(A * 0.5), 1.2);
            penLine(p, cxs[i - 1] - nx * hws[i - 1] * 0.86, cys[i - 1] - ny * hws[i - 1] * 0.86,
                    cxs[i] - nx * hws[i] * 0.86, cys[i] - ny * hws[i] * 0.86, 132, 166, 222, (int)(A * 0.72), 1.3);
        }
        // 袖管缝线（一条弧线织带 + 小扣）
        for (int k = 0; k < 2; ++k) {
            int i0 = 2 + k * 3;
            double w = hws[i0] * 0.92;
            thickA(p.r, p.X(cxs[i0] + nx * w), p.Y(cys[i0] + ny * w), p.X(cxs[i0] - nx * w), p.Y(cys[i0] - ny * w), 3.0 * csAvg, 20, 16, 28, A);
            thickA(p.r, p.X(cxs[i0] + nx * w * 0.92), p.Y(cys[i0] + ny * w * 0.92), p.X(cxs[i0] - nx * w * 0.92), p.Y(cys[i0] - ny * w * 0.92), 1.5 * csAvg, 230, 214, 186, A);
            ch3::fillDiamond(p.r, (int)p.X(cxs[i0] + nx * w * 0.55), (int)p.Y(cys[i0] + ny * w * 0.55), 2.2 * cs, 2.2 * cs, 252, 242, 220, A);
        }
        // 金属袖口（宽环 + 香槟/冷银边 + 铆钉）
        {
            int iA = N - 1, iB = N;
            double wA = hws[iA] * 1.05 + 1.6, wB = hws[iB] * 1.05 + 1.6;
            Pt cuff[4] = {{cxs[iA] + nx * wA, cys[iA] + ny * wA}, {cxs[iB] + nx * wB, cys[iB] + ny * wB},
                          {cxs[iB] - nx * wB, cys[iB] - ny * wB}, {cxs[iA] - nx * wA, cys[iA] - ny * wA}};
            penPoly(p, cuff, 4, 18, 16, 28, A);
            penPoly(p, cuff, 4, 78, 72, 82, (int)(A * 0.92));
            penLine(p, cuff[0].x, cuff[0].y, cuff[1].x, cuff[1].y, 240, 224, 196, A, 2.4);
            penLine(p, cuff[3].x, cuff[3].y, cuff[2].x, cuff[2].y, 240, 224, 196, A, 2.4);
            penLine(p, cuff[0].x + nx, cuff[0].y + ny, cuff[1].x + nx, cuff[1].y + ny, 252, 244, 222, (int)(A * 0.9), 1.2);
            for (int j = -1; j <= 1; ++j) {
                double px = cxs[iA] + nx * j * 7.0, py = cys[iA] + ny * j * 7.0;
                ch3::fillDiamond(p.r, (int)p.X(px), (int)p.Y(py), 2.6 * cs, 2.6 * cs, 240, 226, 202, A);
            }
            penLine(p, cxs[iA] + nx * (wA + 1.4), cys[iA] + ny * (wA + 1.4), cxs[iA] - nx * (wA + 1.4), cys[iA] - ny * (wA + 1.4), 8, 7, 14, (int)(A * 0.85), 2.0);
        }
        // 镜面穿出处涟漪（袖根）：玻璃面上的水波圆环 + 象牙光
        for (int k = 0; k < 2; ++k) {
            double rr = 17.0 + k * 6.0 + 3.0 * std::sin(anim * 0.12 + k);
            ellipseRing(p.r, p.X(Rx), p.Y(Ry + 4), rr * cs, rr * 0.42 * std::fabs(p.x.sy), 248, 236, 214, (int)(120 * a), 22);
            ellipseRing(p.r, p.X(Rx), p.Y(Ry + 4), rr * 0.7 * cs, rr * 0.3 * std::fabs(p.x.sy), 236, 220, 196, (int)(84 * a), 20);
        }
        glowR(p.r, p.X(Rx), p.Y(Ry), 30, 246, 230, 206, (int)(74 * a));
    }

    // ---- 2) 手套：掌 + 四指 + 拇指 ----
    // 掌心局部坐标：u 沿手指方向，v 垂直于手指（v>0 朝 nx/ny 侧）
    auto toW = [&](double u, double v, double& x, double& y) {
        x = hx + (u * dx + v * nx) * hs;
        y = hy + (u * dy + v * ny) * hs;
    };
    auto finger = [&](double bu, double bv, double aRel, double len, double curl, double wBase, bool thumb) -> void {
        double bx, by;
        toW(bu, bv, bx, by);
        double fa = ang + aRel;
        double c1 = std::cos(fa), s1 = std::sin(fa);
        double l1 = len * (thumb ? 0.50 : 0.54), l2 = len * (thumb ? 0.50 : 0.46);
        double mx = bx + c1 * l1 * hs, my = by + s1 * l1 * hs;
        double fa2 = fa + curl;
        double c2 = std::cos(fa2), s2 = std::sin(fa2);
        double ex = mx + c2 * l2 * hs, ey = my + s2 * l2 * hs;
        // 轮廓
        thickA(p.r, p.X(bx), p.Y(by), p.X(mx), p.Y(my), (wBase + 2.6) * csAvg, 12, 10, 20, A);
        thickA(p.r, p.X(mx), p.Y(my), p.X(ex), p.Y(ey), (wBase + 2.2) * csAvg, 12, 10, 20, A);
        // 手套主体（深暖灰）
        thickA(p.r, p.X(bx), p.Y(by), p.X(mx), p.Y(my), wBase * csAvg, 46, 42, 52, A);
        thickA(p.r, p.X(mx), p.Y(my), p.X(ex), p.Y(ey), (wBase - 0.5) * csAvg, 52, 46, 56, A);
        // 象牙/香槟受光边（沿 +nx 侧）
        thickA(p.r, p.X(bx) + nx * wBase * 0.72 * csAvg, p.Y(by) + ny * wBase * 0.72 * csAvg,
               p.X(mx) + nx * wBase * 0.66 * csAvg, p.Y(my) + ny * wBase * 0.66 * csAvg, 2.2 * csAvg, 238, 216, 182, A);
        thickA(p.r, p.X(mx) + nx * (wBase - 0.5) * 0.62 * csAvg, p.Y(my) + ny * (wBase - 0.5) * 0.62 * csAvg,
               p.X(ex) + nx * (wBase - 0.5) * 0.5 * csAvg, p.Y(ey) + ny * (wBase - 0.5) * 0.5 * csAvg, 1.8 * csAvg, 250, 234, 206, A);
        // 冷边（-nx 侧）
        thickA(p.r, p.X(bx) - nx * wBase * 0.72 * csAvg, p.Y(by) - ny * wBase * 0.72 * csAvg,
               p.X(mx) - nx * wBase * 0.66 * csAvg, p.Y(my) - ny * wBase * 0.66 * csAvg, 1.6 * csAvg, 96, 120, 168, (int)(A * 0.8));
        // 关节护甲（香槟/冷钢）
        {
            int jx = (int)p.X(mx), jy = (int)p.Y(my);
            ch3::fillDiamond(p.r, jx, jy, 3.6 * hs * cs, 3.6 * hs * cs, 22, 19, 30, A);
            ch3::fillDiamond(p.r, jx, jy, 2.6 * hs * cs, 2.6 * hs * cs, 226, 208, 180, A);
            ch3::fillDiamond(p.r, jx - 1, jy - 1, 1.2 * hs * cs, 1.2 * hs * cs, 252, 242, 220, A);
        }
        // 指节甲（近指尖）
        {
            double kx = mx + c2 * l2 * 0.55 * hs, ky = my + s2 * l2 * 0.55 * hs;
            ch3::fillDiamond(p.r, (int)p.X(kx), (int)p.Y(ky), 2.6 * hs * cs, 2.8 * hs * cs, 28, 24, 36, A);
            ch3::fillDiamond(p.r, (int)p.X(kx), (int)p.Y(ky), 1.7 * hs * cs, 1.9 * hs * cs, 218, 202, 178, A);
        }
        // 指尖象牙光
        glowR(p.r, p.X(ex), p.Y(ey), 11, 250, 232, 202, (int)(52 + 54 * clamp01(glowAmt)));
        ch3::fillDiamond(p.r, (int)p.X(ex), (int)p.Y(ey), 2.2 * hs * cs, 2.2 * hs * cs, 252, 238, 212, (int)(A * 0.9));
    };
    // 四指（食指→小指；食指略长，小指短；轻微张开）
    finger(6.5, -7.4, -0.20, 13.5, 0.14, 5.4, false);   // 食指（靠拇指侧，指向布莱萨）
    finger(7.6, -2.4, -0.06, 15.2, 0.10, 5.6, false);   // 中指
    finger(7.4, 2.4, 0.07, 14.4, 0.08, 5.4, false);     // 无名指
    finger(6.0, 6.8, 0.22, 11.4, 0.06, 4.8, false);     // 小指
    // 拇指（从掌侧伸出；在靠镜一侧）
    finger(-1.5, -9.8, -0.98, 11.0, 0.30, 6.4, true);

    // 掌（覆盖指根，形成完整手套轮廓）
    {
        const double pw[10][2] = {
            {-9.0, -5.6}, {-4.6, -9.2}, {1.4, -10.2}, {7.0, -8.8}, {10.4, -4.4},
            {10.8, 1.6}, {8.8, 6.8}, {3.8, 9.6}, {-2.8, 9.4}, {-7.8, 6.2}};
        Pt pp[10], pp2[10], pp3[10];
        for (int i = 0; i < 10; ++i) {
            toW(pw[i][0], pw[i][1], pp[i].x, pp[i].y);
            toW(pw[i][0] * 0.86 + 0.6, pw[i][1] * 0.86 + 0.4, pp2[i].x, pp2[i].y);
            toW(pw[i][0] * 0.58 + 2.0, pw[i][1] * 0.58 + 0.6, pp3[i].x, pp3[i].y);
        }
        penPoly(p, pp, 10, 14, 12, 22, A);
        penPoly(p, pp, 10, 46, 42, 54, A);
        penPoly(p, pp2, 10, 62, 56, 64, A);
        penPoly(p, pp3, 10, 214, 188, 148, (int)(A * 0.86));
        // 掌背护甲板（香槟边 + 深底）
        Pt g1[6], g2[6];
        const double gp[6][2] = {{-5.4, -5.2}, {4.8, -6.0}, {7.6, -1.6}, {6.2, 4.0}, {-2.6, 5.6}, {-6.6, 1.2}};
        for (int i = 0; i < 6; ++i) {
            toW(gp[i][0], gp[i][1], g1[i].x, g1[i].y);
            toW(gp[i][0] * 0.72 + 0.4, gp[i][1] * 0.72 + 0.3, g2[i].x, g2[i].y);
        }
        penPoly(p, g1, 6, 30, 26, 40, A);
        penPoly(p, g1, 6, 146, 132, 118, (int)(A * 0.55));
        penPoly(p, g2, 6, 214, 190, 156, (int)(A * 0.72));
        // 掌纹 / 缝线
        {
            double ax, ay, bx, by;
            toW(-2.0, -4.0, ax, ay); toW(3.6, 2.6, bx, by);
            thickA(p.r, p.X(ax), p.Y(ay), p.X(bx), p.Y(by), 2.0 * csAvg, 28, 24, 34, A);
            toW(0.4, -7.4, ax, ay); toW(6.8, 5.8, bx, by);
            thickA(p.r, p.X(ax), p.Y(ay), p.X(bx), p.Y(by), 1.4 * csAvg, 248, 234, 208, (int)(A * 0.6));
        }
        // 掌缘暖轮廓光（靠 nx 侧）
        for (int i = 0; i < 10; ++i) {
            int j = (i + 1) % 10;
            // 仅画 nx 侧半圈
            double cxp = (pp[i].x + pp[j].x) * 0.5, cyp = (pp[i].y + pp[j].y) * 0.5;
            double relx = (cxp - hx) * nx + (cyp - hy) * ny;
            if (relx > 0.2) {
                thickA(p.r, p.X(pp[i].x), p.Y(pp[i].y), p.X(pp[j].x), p.Y(pp[j].y), 2.6 * csAvg, 250, 232, 200, (int)(A * 0.9));
            }
        }
    }

    // 手套与袖口之间的腕部高光 + 手背泛光
    {
        double wx0 = hx - 11.0 * hs * dx, wy0 = hy - 11.0 * hs * dy;
        glowR(p.r, p.X(wx0), p.Y(wy0), 21, 250, 230, 198, (int)(44 + 44 * clamp01(glowAmt)));
        glowR(p.r, p.X(hx), p.Y(hy), 26, 246, 232, 208, (int)(28 + 38 * clamp01(glowAmt)));
    }

    // 食指指尖（供触碰火花定位）
    {
        double bx, by;
        toW(6.5, -7.4, bx, by);
        double fa = ang - 0.20;
        double mx = bx + std::cos(fa) * 13.5 * 0.54 * hs;
        double my = by + std::sin(fa) * 13.5 * 0.54 * hs;
        double fa2 = fa + 0.14;
        tipWX = mx + std::cos(fa2) * 13.5 * 0.46 * hs;
        tipWY = my + std::sin(fa2) * 13.5 * 0.46 * hs;
    }
    (void)wx; (void)wy;
}

// 过场：驾驶舱另一侧（深空蓝紫 + 冷钢座舱；玛莎剪影 + 象牙冷轮廓光 + 弧形舱盖 + 座椅 + 低位仪表；镜清亮后可见）
// 构图意图：beat 2 透过镜面看到“玻璃另一边”的玛莎与她的座舱；白线裂开后成为象牙光缝（不是暖金传送门）。
static inline void drawCutsceneCockpit(const Pen& p, double gx, double gy, double gw, double gh, double seamY,
                                       double reveal, int anim) {
    if (reveal <= 0.01) return;
    int A = (int)(255 * reveal);
    double cx = gx + gw * 0.5;
    double csx = std::fabs(p.x.sx), csy = std::fabs(p.x.sy);
    double sx0 = p.X(gx), sy0 = p.Y(gy);
    double sw = gw * csx;

    // ---- 1) 座舱底色：深空蓝紫（上）→ 冷钢蓝（中下）→ 墨（底）；象牙冷光自玛莎身后透出 ----
    {
        double y1 = gy + gh * 0.36, y2 = gy + gh * 0.72;
        gradV(p.r, (int)sx0, (int)sy0, (int)sw, (int)((y1 - gy) * csy), 5, 7, 17, 10, 14, 29, A);
        gradV(p.r, (int)sx0, (int)p.Y(y1), (int)sw, (int)((y2 - y1) * csy), 12, 17, 32, 20, 28, 46, A);
        gradV(p.r, (int)sx0, (int)p.Y(y2), (int)sw, (int)((gy + gh - y2) * csy), 16, 23, 38, 6, 9, 17, A);
        // 冷银/象牙背光从下方（玛莎身后）透出（焦点暖调，克制；不再是暖金晨光）
        glowR(p.r, p.X(cx - 34), p.Y(seamY + 34), gw * 0.46, 176, 192, 222, (int)(32 * reveal));
        glowR(p.r, p.X(cx - 46), p.Y(seamY + 18), gw * 0.25, 242, 232, 212, (int)(22 * reveal));
    }
    // ---- 2) 舷窗星点（上半区） ----
    for (int i = 0; i < 12; ++i) {
        double px = gx + 10 + hash01((unsigned)(i * 17 + 5)) * (gw - 20);
        double py = gy + 8 + hash01((unsigned)(i * 23 + 9)) * gh * 0.30;
        double tw = 0.55 + 0.45 * std::sin(anim * 0.07 + i * 1.9);
        int a = (int)((58 + 110 * hash01((unsigned)(i * 29 + 11))) * reveal * tw);
        if (i % 5 == 0) starR(p.r, (int)p.X(px), (int)p.Y(py), 2, 220, 232, 250, a);
        else fillR(p.r, (int)p.X(px), (int)p.Y(py), 2, 2, 186, 204, 232, a);
    }
    // ---- 3) 弧形舱盖骨架（单弧肋/侧 + 顶梁；深色金属 + 冷银边，R2 减线） ----
    for (int side = 0; side < 2; ++side) {
        double sgn = side == 0 ? -1.0 : 1.0;
        // 单弧肋：从底角经侧上方到顶中
        for (int k = 0; k < 1; ++k) {
            double ox = sgn * (gw * (0.46 - k * 0.10));
            double oy = gy + gh * (0.04 + k * 0.10);
            double ax = cx + ox, ay = oy;
            double bx = cx + sgn * gw * (0.36 - k * 0.08), by = gy + gh * (0.56 - k * 0.06);
            double mx = cx + sgn * gw * (0.475 - k * 0.10), my = gy + gh * (0.20 + k * 0.02);
            int steps = 6;
            int ppx = (int)p.X(ax), ppy = (int)p.Y(ay);
            for (int i = 1; i <= steps; ++i) {
                double t = (double)i / steps, u = 1.0 - t;
                double xx = u * u * ax + 2 * u * t * mx + t * t * bx;
                double yy = u * u * ay + 2 * u * t * my + t * t * by;
                int qx = (int)p.X(xx), qy = (int)p.Y(yy);
                thickA(p.r, ppx, ppy, qx, qy, (9.0 - k * 2.0) * csx, 10, 9, 18, A);
                thickA(p.r, ppx, ppy, qx, qy, (5.0 - k * 1.2) * csx, 34, 44, 62, A);
                thickA(p.r, ppx, ppy + 1, qx, qy + 1, 1.6 * csx, 152, 170, 194, (int)(A * 0.48));
                ppx = qx; ppy = qy;
            }
        }
    }
    // 顶梁（连接左右弧肋）
    {
        int lx = (int)p.X(gx + gw * 0.10), rx = (int)p.X(gx + gw * 0.90), yy = (int)p.Y(gy + gh * 0.085);
        thickA(p.r, lx, yy, rx, yy, 9.0 * csx, 10, 9, 18, A);
        thickA(p.r, lx, yy, rx, yy, 5.0 * csx, 38, 46, 64, A);
        thickA(p.r, lx, yy - 2, rx, yy - 2, 1.6 * csx, 152, 170, 194, (int)(A * 0.48));
    }
    // ---- 4) 座椅：圆角头枕 + 靠背（玛莎右后方） ----
    {
        double bx = cx + 46, by = gy + gh * 0.40;
        // 靠背（倾斜圆角形）
        Pt back[7] = {{bx + 2, by + 10}, {bx + 36, by + 4}, {bx + 56, by + 34},
                      {bx + 64, by + 96}, {bx + 46, by + 122}, {bx + 22, by + 108}, {bx + 10, by + 52}};
        penPoly(p, back, 7, 16, 13, 20, A);
        penPoly(p, back, 7, 34, 42, 60, (int)(A * 0.6));
        penLine(p, back[0].x, back[0].y, back[1].x, back[1].y, 188, 204, 226, (int)(A * 0.85), 2.4);
        penLine(p, back[1].x, back[1].y, back[2].x, back[2].y, 188, 204, 226, (int)(A * 0.75), 2.0);
        penLine(p, back[2].x, back[2].y, back[3].x, back[3].y, 92, 106, 128, (int)(A * 0.65), 2.0);
        // 头枕（圆角椭圆）
        ellipseFill(p.r, p.X(bx + 22), p.Y(by - 2), 22 * csx, 30 * csy, 16, 13, 20, A);
        ellipseFill(p.r, p.X(bx + 18), p.Y(by - 4), 16 * csx, 23 * csy, 34, 42, 60, (int)(A * 0.75));
        ellipseRing(p.r, p.X(bx + 22), p.Y(by - 2), 22 * csx, 30 * csy, 188, 204, 226, (int)(A * 0.8), 24);
    }
    // ---- 5) 低位仪表台（圆角弧面，不抢“建筑”轮廓） ----
    {
        double y0 = gy + gh * 0.80;
        SDL_Point dash[8] = {{(int)p.X(gx + gw * 0.02), (int)p.Y(gy + gh)},
                             {(int)p.X(gx + gw * 0.02), (int)p.Y(y0 + 8)},
                             {(int)p.X(gx + gw * 0.16), (int)p.Y(y0 - 2)},
                             {(int)p.X(gx + gw * 0.42), (int)p.Y(y0 + 4)},
                             {(int)p.X(gx + gw * 0.70), (int)p.Y(y0 - 2)},
                             {(int)p.X(gx + gw * 0.98), (int)p.Y(y0 + 8)},
                             {(int)p.X(gx + gw * 0.98), (int)p.Y(gy + gh)},
                             {(int)p.X(gx + gw * 0.50), (int)p.Y(gy + gh + 2)}};
        polyA(p.r, dash, 8, 14, 12, 20, A);
        // 仪表台顶弧冷银边（4 段 → 2 段）
        lineA(p.r, p.X(gx + gw * 0.03), p.Y(y0 + 8), p.X(gx + gw * 0.16), p.Y(y0 - 2), 160, 176, 200, (int)(A * 0.62));
        lineA(p.r, p.X(gx + gw * 0.70), p.Y(y0 - 2), p.X(gx + gw * 0.97), p.Y(y0 + 8), 160, 176, 200, (int)(A * 0.62));
        // 仪表灯：两排小光点（8 → 6；冷青为主，少量琥珀仪表灯）+ 一个圆形雷达
        for (int i = 0; i < 6; ++i) {
            double lx = gx + gw * (0.07 + i * 0.10);
            double ly = y0 + 12 + (i % 2) * 7;
            int on = (int)(0.5 + 0.5 * std::sin(anim * 0.13 + i * 1.9));
            int r2 = (i % 3 == 0) ? 216 : (i % 3 == 1 ? 108 : 168);
            int g2 = (i % 3 == 0) ? 176 : (i % 3 == 1 ? 196 : 188);
            int b2 = (i % 3 == 0) ? 122 : (i % 3 == 1 ? 226 : 216);
            fillR(p.r, (int)p.X(lx), (int)p.Y(ly), 4, 3, r2, g2, b2, (int)(A * (0.4 + 0.6 * on)));
            glowR(p.r, p.X(lx), p.Y(ly), 6, r2, g2, b2, (int)(24 * on * reveal));
        }
        // 圆形雷达/姿态仪（左下）
        {
            double rx = gx + gw * 0.19, ry = y0 + 8;
            ellipseFill(p.r, p.X(rx), p.Y(ry), 17 * csx, 13 * csy, 8, 10, 18, A);
            ellipseRing(p.r, p.X(rx), p.Y(ry), 17 * csx, 13 * csy, 186, 202, 224, (int)(A * 0.8), 24);
            ellipseRing(p.r, p.X(rx), p.Y(ry), 10 * csx, 7.5 * csy, 120, 210, 240, (int)(A * 0.7), 20);
            lineA(p.r, p.X(rx) - 14 * csx, p.Y(ry), p.X(rx) + 14 * csx, p.Y(ry), 120, 210, 240, (int)(A * 0.55));
            glowR(p.r, p.X(rx), p.Y(ry), 16, 110, 190, 230, (int)(18 * reveal));
        }
    }

    // ---- 6) 玛莎：头盔 + 肩甲 + 伸向开口的手臂（深冷钢剪影 + 象牙轮廓光焦点） ----
    {
        double bob = std::sin(anim * 0.045) * 1.4;
        double mx = cx + 26.0, my = seamY - 12.0 + bob;
        // 冷银/象牙背光把她的剪影托出来（焦点暖调，克制）
        glowR(p.r, p.X(mx - 6), p.Y(my + 6), 46, 190, 202, 226, (int)(28 * reveal));
        glowR(p.r, p.X(mx - 12), p.Y(my + 8), 26, 244, 230, 206, (int)(20 * reveal));
        // 躯干 / 肩
        {
            Pt sh[8] = {{mx - 36, my + 70}, {mx - 34, my + 36}, {mx - 22, my + 18}, {mx + 2, my + 12},
                        {mx + 28, my + 18}, {mx + 44, my + 38}, {mx + 48, my + 72}, {mx - 32, my + 74}};
            penPoly(p, sh, 8, 18, 15, 22, A);
            // 受光侧（左边，冷钢受光）
            Pt sh2[5] = {{mx - 32, my + 38}, {mx - 21, my + 19}, {mx + 0, my + 13}, {mx + 4, my + 34}, {mx - 16, my + 48}};
            penPoly(p, sh2, 5, 50, 64, 88, (int)(A * 0.88));
            // 左肩甲（圆角护肩 + 象牙边）
            Pt sp[5] = {{mx - 37, my + 36}, {mx - 20, my + 22}, {mx - 6, my + 34}, {mx - 12, my + 50}, {mx - 30, my + 50}};
            penPoly(p, sp, 5, 28, 36, 52, A);
            penPoly(p, sp, 5, 136, 152, 180, (int)(A * 0.4));
            penLine(p, mx - 36, my + 36, mx - 20, my + 23, 246, 236, 216, (int)(A * 0.95), 2.2);
            penLine(p, mx - 20, my + 23, mx - 7, my + 34, 214, 222, 238, (int)(A * 0.88), 1.8);
            // 胸前飞行服（深色 + 象牙领口 + 胸徽）
            Pt ch[5] = {{mx - 14, my + 42}, {mx + 12, my + 38}, {mx + 16, my + 62}, {mx - 4, my + 70}, {mx - 16, my + 60}};
            penPoly(p, ch, 5, 28, 23, 26, A);
            penLine(p, mx - 14, my + 42, mx + 12, my + 38, 220, 224, 234, (int)(A * 0.85), 2.0);
            // 胸徽：小翼 + 金菱
            penLine(p, mx - 12, my + 52, mx + 10, my + 48, 240, 232, 214, (int)(A * 0.9), 2.2);
            ch3::fillDiamond(p.r, (int)p.X(mx), (int)p.Y(my + 52), 3.2 * csx, 4.2 * csy, 246, 232, 208, (int)(A * 0.95));
            glowR(p.r, p.X(mx), p.Y(my + 52), 11, 244, 224, 190, (int)(38 * reveal));
        }
        // 头盔（大圆盔 + 朝左面罩；象牙轮廓光）
        {
            double hxp = mx - 12.0, hyp = my - 10.0;
            double hr = 18.0;
            ch3::fillCircle(p.r, p.X(hxp - 2), p.Y(hyp), (hr + 2.0) * csx, 10, 9, 18, A);
            ch3::fillCircle(p.r, p.X(hxp - 3), p.Y(hyp - 1), (hr - 1.0) * csx, 20, 25, 38, A);
            // 象牙/冷银轮廓弧（左侧受光）
            for (int k = 0; k < 18; ++k) {
                double a0 = -2.55 + k * 0.15, a1 = a0 + 0.15;
                double r1 = hr - 1.0;
                lineA(p.r, p.X(hxp - 3 + std::cos(a0) * r1), p.Y(hyp - 1 + std::sin(a0) * r1),
                      p.X(hxp - 3 + std::cos(a1) * r1), p.Y(hyp - 1 + std::sin(a1) * r1), 246, 234, 214, (int)(A * 0.95));
                lineA(p.r, p.X(hxp - 3 + std::cos(a0) * (r1 + 2.2)), p.Y(hyp - 1 + std::sin(a0) * (r1 + 2.2)),
                      p.X(hxp - 3 + std::cos(a1) * (r1 + 2.2)), p.Y(hyp - 1 + std::sin(a1) * (r1 + 2.2)), 196, 208, 230, (int)(A * 0.5));
            }
            // 面罩（朝左，深蓝黑 + 反光）
            Pt vis[6] = {{hxp - 22, hyp - 7}, {hxp - 17, hyp - 15}, {hxp - 5, hyp - 15}, {hxp + 0, hyp - 6}, {hxp - 4, hyp + 6}, {hxp - 16, hyp + 7}};
            penPoly(p, vis, 6, 7, 8, 17, A);
            penPoly(p, vis, 6, 40, 52, 74, (int)(A * 0.6));
            // 面罩反光（象牙 + 冷青）
            penLine(p, hxp - 18, hyp - 9, hxp - 8, hyp - 12, 246, 234, 212, (int)(A * 0.95), 2.2);
            penLine(p, hxp - 17, hyp + 1, hxp - 7, hyp - 1, 160, 214, 248, (int)(A * 0.6), 1.6);
            penLine(p, hxp - 15, hyp + 5, hxp - 6, hyp + 4, 220, 230, 244, (int)(A * 0.65), 1.4);
            // 盔顶高光 + 耳侧天线红点
            penLine(p, hxp - 9, hyp - 16, hxp + 6, hyp - 17, 244, 240, 228, (int)(A * 0.9), 2.0);
            thickA(p.r, p.X(hxp + 11), p.Y(hyp - 13), p.X(hxp + 20), p.Y(hyp - 28), 3.0 * csx, 20, 18, 26, A);
            thickA(p.r, p.X(hxp + 11), p.Y(hyp - 13), p.X(hxp + 20), p.Y(hyp - 28), 1.4 * csx, 206, 212, 224, (int)(A * 0.85));
            ch3::fillDiamond(p.r, (int)p.X(hxp + 20), (int)p.Y(hyp - 29), 3.4 * csx, 3.4 * csy, 236, 92, 100, (int)(A * (0.55 + 0.45 * std::sin(anim * 0.22))));
            glowR(p.r, p.X(hxp + 20), p.Y(hyp - 29), 9, 236, 92, 100, (int)(74 * reveal));
            // 头盔冷银边
            ellipseRing(p.r, p.X(hxp - 2), p.Y(hyp), (hr - 0.5) * csx, (hr - 0.5) * csy, 190, 206, 228, (int)(A * 0.5), 24);
        }
        // 伸向开口的手臂（肩 → 肘 → 开口中心的小手；大手套由 drawMarthasHand 接管）
        {
            double ax0 = mx - 22, ay0 = my + 36;
            double axm = mx - 34, aym = my + 58;
            double ax1 = cx + 2, ay1 = seamY + 12;
            thickA(p.r, p.X(ax0), p.Y(ay0), p.X(axm), p.Y(aym), 17.0 * csx, 10, 9, 18, A);
            thickA(p.r, p.X(axm), p.Y(aym), p.X(ax1), p.Y(ay1), 14.0 * csx, 10, 9, 18, A);
            thickA(p.r, p.X(ax0), p.Y(ay0), p.X(axm), p.Y(aym), 13.0 * csx, 34, 28, 34, A);
            thickA(p.r, p.X(axm), p.Y(aym), p.X(ax1), p.Y(ay1), 10.0 * csx, 40, 32, 36, A);
            thickA(p.r, p.X(ax0) + 2, p.Y(ay0) - 4, p.X(axm) + 2, p.Y(aym) - 4, 3.4 * csx, 242, 232, 212, (int)(A * 0.9));
            thickA(p.r, p.X(axm) + 2, p.Y(aym) - 3, p.X(ax1) + 2, p.Y(ay1) - 3, 2.8 * csx, 214, 220, 234, (int)(A * 0.85));
            ellipseFill(p.r, p.X(ax1), p.Y(ay1), 8.5 * csx, 8.5 * csy, 32, 26, 32, A);
            ellipseRing(p.r, p.X(ax1), p.Y(ay1), 8.5 * csx, 8.5 * csy, 190, 204, 226, (int)(A * 0.75), 18);
        }
    }
}

// 过场：大镜内画面（暗镜 → 清亮磨砂 → 白线裂开 → 驾驶舱/玛莎 → 合拢/碎裂）
static inline void drawCutsceneMirrorInterior(const Pen& p, double gx, double gy, double gw, double gh,
                                              const ch3::Ch3CutsceneState& cs, int frame, int beat, const Mood& m,
                                              double openT, double closeT, int anim) {
    (void)closeT; (void)m;
    double cx = gx + gw * 0.5;
    double seamY = gy + gh * 0.565;
    double cl = clamp01(cs.mirrorClear / 100.0);
    double lo = clamp01(openT);
    double crackT = clamp01(cs.crack / 100.0);
    double csx = std::fabs(p.x.sx), csy = std::fabs(p.x.sy);
    double sx0 = p.X(gx), sy0 = p.Y(gy);
    double sw = gw * csx, sh = gh * csy;

    // ---- 1) 暗镜底：深蓝黑玻璃 + 斜向反光 + 微弱冷晶倒影 ----
    gradV(p.r, (int)sx0, (int)sy0, (int)sw, (int)sh, 10, 13, 28, 4, 6, 14, 255);
    {
        SDL_Point rp[4] = {{(int)p.X(gx + gw * 0.08), (int)p.Y(gy)}, {(int)p.X(gx + gw * 0.24), (int)p.Y(gy)},
                           {(int)p.X(gx + gw * 0.46), (int)p.Y(gy + gh)}, {(int)p.X(gx + gw * 0.30), (int)p.Y(gy + gh)}};
        polyA(p.r, rp, 4, 150, 176, 220, 12);
        SDL_Point rp2[4] = {{(int)p.X(gx + gw * 0.62), (int)p.Y(gy)}, {(int)p.X(gx + gw * 0.70), (int)p.Y(gy)},
                            {(int)p.X(gx + gw * 0.88), (int)p.Y(gy + gh)}, {(int)p.X(gx + gw * 0.80), (int)p.Y(gy + gh)}};
        polyA(p.r, rp2, 4, 170, 196, 236, 9);
        // 冷晶/镜框内拱倒影 + 地面倒影线（暗镜阶段的一点生气；无暖色）
        for (int k = 0; k < 4; ++k) {
            double fx = gx + gw * (0.22 + k * 0.14), fy = gy + gh * (0.22 + (k % 2) * 0.10);
            double tw = 0.5 + 0.5 * std::sin(anim * 0.06 + k * 1.8);
            glowR(p.r, p.X(fx), p.Y(fy), 12, 196, 214, 240, (int)((18 + 18 * tw) * (1.0 - cl)));
            fillR(p.r, (int)p.X(fx), (int)p.Y(fy), 2, 2, 214, 228, 248, (int)((48 + 56 * tw) * (1.0 - cl)));
        }
        // 倒影中的拱顶与侧柱（极淡的“厅堂倒影”）
        for (int k = 0; k < 2; ++k) {
            double yy = gy + gh * (0.10 + k * 0.09);
            lineA(p.r, p.X(gx + gw * 0.10), p.Y(yy + gh * 0.10), p.X(cx), p.Y(yy - gh * 0.02), 170, 186, 224, (int)(20 * (1.0 - cl)));
            lineA(p.r, p.X(gx + gw * 0.90), p.Y(yy + gh * 0.10), p.X(cx), p.Y(yy - gh * 0.02), 170, 186, 224, (int)(20 * (1.0 - cl)));
        }
        for (int k = 0; k < 2; ++k) {
            double xx = gx + gw * (0.14 + k * 0.72);
            lineA(p.r, p.X(xx), p.Y(gy + gh * 0.16), p.X(xx), p.Y(gy + gh * 0.88), 190, 200, 232, (int)(18 * (1.0 - cl)));
            lineA(p.r, p.X(xx) + 2, p.Y(gy + gh * 0.16), p.X(xx) + 2, p.Y(gy + gh * 0.88), 190, 206, 232, (int)(12 * (1.0 - cl)));
        }
        lineA(p.r, p.X(gx + 8), p.Y(gy + gh * 0.84), p.X(gx + gw - 8), p.Y(gy + gh * 0.84), 150, 164, 204, (int)(26 * (1.0 - cl)));
    }

    // ---- 2) 驾驶舱场景（镜清亮后显现：cl 0.45 即完全显形；磨砂雾层会盖住其外部，只在开口内清晰） ----
    double reveal = smooth01(cl * 2.2);
    if (reveal > 0.01) drawCutsceneCockpit(p, gx, gy, gw, gh, seamY, reveal, anim);
    // 边缘磨砂银晕（保持“镜面”感，不遮住中心驾驶舱）
    if (cl > 0.02) {
        int ea = (int)(70 * smooth01(cl));
        gradV(p.r, (int)sx0, (int)sy0, (int)sw, (int)(gh * 0.16 * csy), 186, 200, 222, 186, 200, 222, 0);
        fillR(p.r, (int)sx0, (int)sy0, (int)sw, (int)(gh * 0.13 * csy), 186, 200, 222, ea);
        gradV(p.r, (int)sx0, (int)sy0, (int)sw, (int)(gh * 0.16 * csy), 196, 208, 228, 36, 38, 62, ea);
        fillR(p.r, (int)sx0, (int)p.Y(gy + gh * 0.90), (int)sw, (int)(gh * 0.10 * csy), 30, 28, 46, ea);
    }

    // ---- 3) 磨砂雾层：清亮时整面镜呈银白磨砂；白线裂开处（眼形开口）露出驾驶舱 ----
    double openAmt = smooth01(seg01(0.34, 0.86, lo));
    double half = gh * 0.345 * openAmt;
    double halfLen = gw * 0.445 * smooth01(clamp01(lo / 0.34 + openAmt * 0.22));
    double fogA = 94.0 * smooth01(cl) * (1.0 - 0.76 * smooth01(cl));
    if (fogA > 1.5) {
        // 逐行（2 世界像素带）填充雾层，避开眼形开口
        double step = 2.0;
        for (double wy = gy; wy < gy + gh - 0.01; wy += step) {
            double y1 = std::min(gy + gh, wy + step);
            double dy = (wy + step * 0.5) - seamY;
            double aptHalf = 0.0;
            if (half > 0.5 && std::fabs(dy) < half) {
                double v = std::fabs(dy) / half;
                double u = std::sqrt(std::max(0.0, 1.0 - std::pow(v, 1.0 / 0.72)));
                aptHalf = halfLen * u;
            }
            double t = (wy - gy) / gh;
            int cr = ilerp(86, 34, t), cg = ilerp(102, 46, t), cb = ilerp(132, 74, t);
            int aa = (int)(fogA * (0.86 + 0.14 * std::sin(wy * 0.21 + anim * 0.02)));
            if (aa <= 0) continue;
            int py0 = (int)p.Y(wy), py1 = (int)p.Y(y1);
            int hgt = std::max(1, py1 - py0);
            if (aptHalf > 0.6) {
                int lx0 = (int)p.X(gx), lx1 = (int)p.X(cx - aptHalf);
                if (lx1 > lx0 + 1) fillR(p.r, lx0, py0, lx1 - lx0, hgt, cr, cg, cb, aa);
                int rx0 = (int)p.X(cx + aptHalf), rx1 = (int)p.X(gx + gw);
                if (rx1 > rx0 + 1) fillR(p.r, rx0, py0, rx1 - rx0, hgt, cr, cg, cb, aa);
            } else {
                fillR(p.r, (int)p.X(gx), py0, (int)sw, hgt, cr, cg, cb, aa);
            }
        }
        // 雾层上的横向磨砂纹 + 斜反光 + 星尘
        for (int k = 0; k < 8; ++k) {
            double yy = gy + gh * (0.10 + k * 0.11);
            int a = (int)(22 * clamp01(cl));
            lineA(p.r, p.X(gx + 6), p.Y(yy), p.X(gx + gw - 6), p.Y(yy), 228, 236, 250, a);
            lineA(p.r, p.X(gx + 6), p.Y(yy + 2), p.X(gx + gw - 6), p.Y(yy + 2), 60, 70, 96, (int)(a * 0.8));
        }
        {
            SDL_Point rp[4] = {{(int)p.X(gx + gw * 0.10), (int)p.Y(gy)}, {(int)p.X(gx + gw * 0.28), (int)p.Y(gy)},
                               {(int)p.X(gx + gw * 0.48), (int)p.Y(gy + gh)}, {(int)p.X(gx + gw * 0.32), (int)p.Y(gy + gh)}};
            polyA(p.r, rp, 4, 214, 228, 248, (int)(16 * clamp01(cl)));
        }
        for (int i = 0; i < 6; ++i) {
            double px = gx + hash01((unsigned)(i * 31 + 7)) * gw;
            double py = gy + hash01((unsigned)(i * 37 + 11)) * gh;
            double tw = 0.5 + 0.5 * std::sin(anim * 0.08 + i * 1.7);
            fillR(p.r, (int)p.X(px), (int)p.Y(py), 2, 2, 214, 226, 246, (int)((26 + 38 * tw) * clamp01(cl)));
        }
    }

    // ---- 4) 开口：象牙光溢出 + 上下唇边（象牙/冷银双色边）+ 两端星芒（焦点暖调） ----
    if (openAmt > 0.005 || half > 0.5) {
        // 开口边缘象牙光溢出到雾层（外加一圈冷银晕，保持冷调）
        glowR(p.r, p.X(cx), p.Y(seamY), halfLen * 1.25 + 24, 176, 200, 236, (int)(12 * openAmt));
        glowR(p.r, p.X(cx), p.Y(seamY), halfLen * 1.05 + 14, 248, 234, 206, (int)(12 * openAmt));
        for (int side = -1; side <= 1; side += 2) {
            int steps = 22;
            int px0 = 0, py0 = 0;
            for (int i = 0; i <= steps; ++i) {
                double u = (double)i / steps * 2.0 - 1.0;
                double xx = cx + u * halfLen;
                double yy = seamY + side * half * std::pow(std::max(0.0, 1.0 - u * u), 0.72);
                int sx = (int)p.X(xx), sy = (int)p.Y(yy);
                if (i > 0) {
                    // 外沿：暗槽 → 冷银外晕 → 象牙/香槟唇边 → 近白芯
                    thickA(p.r, px0, py0, sx, sy, 4.4 * csx, 12, 13, 22, (int)(120 * openAmt));
                    thickA(p.r, px0, py0, sx, sy, 2.4 * csx, 148, 172, 212, (int)(36 * openAmt));
                    thickA(p.r, px0, py0, sx, sy, 1.3 * csx, 230, 214, 184, (int)(100 * openAmt));
                    thickA(p.r, px0, py0, sx, sy, 0.7 * csx, 244, 238, 224, (int)(146 * openAmt));
                }
                px0 = sx; py0 = sy;
            }
        }
        // 开口两端（白线裂口）星芒
        for (int s = -1; s <= 1; s += 2) {
            double ex = cx + s * halfLen, ey = seamY;
            double fl = 0.75 + 0.25 * std::sin(anim * 0.5 + s);
            starR(p.r, (int)p.X(ex), (int)p.Y(ey), (int)(4 + 3 * openAmt), 240, 232, 212, (int)(122 * openAmt * fl));
            glowR(p.r, p.X(ex), p.Y(ey), 12 + 8 * openAmt, 242, 228, 202, (int)(28 * openAmt * fl));
        }
    }

    // ---- 4b) 白线出现前的“镜面裂隙闪烁”：先是一条细光在镜心明灭，再拉成白线 ----
    if (lo < 0.08 && cl > 0.45) {
        double sh = clamp01((cl - 0.45) / 0.45) * (1.0 - lo / 0.08);
        double pulse = 0.55 + 0.45 * std::sin(anim * 0.17);
        glowR(p.r, p.X(cx), p.Y(seamY), gw * 0.42 * (0.5 + 0.5 * sh), 244, 232, 208, (int)((26 + 22 * pulse) * sh));
        starR(p.r, (int)p.X(cx), (int)p.Y(seamY), 7 + (int)(5 * pulse), 250, 242, 226, (int)(180 * sh));
        for (int k = 0; k < 2; ++k) {
            double base = 0.16 + k * 0.22;
            double halfLen = gw * base * sh;
            int yy = (int)p.Y(seamY);
            fillAdd(p.r, (int)p.X(cx - halfLen), yy - 4, (int)p.X(cx + halfLen) - (int)p.X(cx - halfLen), 8, 248, 234, 208, (int)((40 + 28 * pulse) * sh));
            fillR(p.r, (int)p.X(cx - halfLen), yy - 1, (int)p.X(cx + halfLen) - (int)p.X(cx - halfLen), 2, 252, 248, 238, (int)(190 * sh));
        }
        // 沿线滑动的光点
        for (int k = 0; k < 5; ++k) {
            double u = std::fmod(anim * 0.012 + k * 0.23, 1.0);
            double xx = cx - gw * 0.3 * sh + u * gw * 0.6 * sh;
            starR(p.r, (int)p.X(xx), (int)p.Y(seamY), 3, 252, 246, 232, (int)(180 * sh * (0.5 + 0.5 * std::sin(anim * 0.2 + k))));
        }
    }
    // ---- 5) 白线本身（开口外侧的横向光缝；开口后中间让位给唇边）----
    {
        double len = gw * 0.94 * smooth01(clamp01(lo / 0.34));
        if (lo > 0.01 && len > 2.0) {
            double thick = 1.4 + 2.2 * smooth01(clamp01(lo / 0.34)) * (1.0 - 0.55 * openAmt);
            double flick = 0.88 + 0.12 * std::sin(anim * 0.55);
            double lEnd = cx - len * 0.5, rEnd = cx + len * 0.5;
            double midL = cx - std::min(halfLen, len * 0.5), midR = cx + std::min(halfLen, len * 0.5);
            double segs[2][2] = {{lEnd, midL}, {midR, rEnd}};
            for (int k = 0; k < 2; ++k) {
                double a = segs[k][0], b = segs[k][1];
                if (b - a < 1.0) continue;
                int sxA = (int)p.X(a), sxB = (int)p.X(b), yy = (int)p.Y(seamY);
                fillR(p.r, sxA, yy + 2, sxB - sxA, 3, 8, 8, 16, 150);
                fillAdd(p.r, sxA, yy - 13, sxB - sxA, 26, 248, 232, 204, (int)(16 * flick));
                fillAdd(p.r, sxA, yy - 6, sxB - sxA, 12, 176, 200, 236, (int)(26 * flick));
                fillAdd(p.r, sxA, yy - 5, sxB - sxA, 10, 252, 238, 210, (int)(58 * flick));
                fillR(p.r, sxA, yy - (int)std::max(1.5, thick * 0.5), sxB - sxA, (int)std::max(2.0, thick), 255, 253, 246, 255);
                fillAdd(p.r, sxA, yy - 1, sxB - sxA, 2, 252, 246, 230, 180);
            }
            // 两端星芒
            starR(p.r, (int)p.X(lEnd), (int)p.Y(seamY), 4 + (int)(3 * smooth01(lo)), 244, 238, 222, (int)(132 * (0.4 + 0.6 * smooth01(lo))));
            starR(p.r, (int)p.X(rEnd), (int)p.Y(seamY), 4 + (int)(3 * smooth01(lo)), 244, 238, 222, (int)(132 * (0.4 + 0.6 * smooth01(lo))));
            glowR(p.r, p.X(cx), p.Y(seamY), gw * 0.48, 244, 230, 202, (int)((12 + 20 * lo) * flick));
            // 白线 shimmer：沿线滑动的星点（拉线阶段更明显，开成门后减弱）
            double shm = (1.0 - 0.8 * openAmt) * smooth01(lo);
            for (int k = 0; k < 6; ++k) {
                double u = std::fmod(anim * 0.011 + k * 0.19, 1.0);
                double xx = lEnd + u * (rEnd - lEnd);
                if (std::fabs(xx - cx) < halfLen + 6.0) continue;
                double tw = 0.5 + 0.5 * std::sin(anim * 0.23 + k * 1.7);
                starR(p.r, (int)p.X(xx), (int)p.Y(seamY), 2 + (k % 2), 248, 242, 226, (int)(150 * shm * (0.45 + 0.55 * tw)));
                glowR(p.r, p.X(xx), p.Y(seamY), 8, 242, 230, 204, (int)(46 * shm * tw));
            }
        }
    }

    // ---- 5b) 镜面合拢（beat 5，820..900）：冷银镜面像水银一样从四周合拢，盖住象牙开口 ----
    {
        double seal = (beat == 5) ? clamp01(((double)frame - 812.0) / 80.0) : 0.0;
        if (seal > 0.01) {
            double rx = gw * 0.5 * (1.0 - 0.94 * seal);
            double ry = gh * 0.5 * (1.0 - 0.94 * seal);
            double cyS = seamY;
            double step = 2.0;
            for (double wy = gy; wy < gy + gh - 0.01; wy += step) {
                double y1 = std::min(gy + gh, wy + step);
                double dy = (wy + step * 0.5) - cyS;
                double holeHalf = 0.0;
                if (ry > 0.5 && std::fabs(dy) < ry) {
                    double v = std::fabs(dy) / ry;
                    holeHalf = rx * std::sqrt(std::max(0.0, 1.0 - v * v));
                }
                int py0 = (int)p.Y(wy), py1 = (int)p.Y(y1);
                int hgt = std::max(1, py1 - py0);
                int aa = (int)(178 * seal);
                int cr = 46, cg = 54, cb = 78;
                if (holeHalf > 0.6) {
                    int lx0 = (int)p.X(gx), lx1 = (int)p.X(cx - holeHalf);
                    if (lx1 > lx0 + 1) fillR(p.r, lx0, py0, lx1 - lx0, hgt, cr, cg, cb, aa);
                    int rx0 = (int)p.X(cx + holeHalf), rx1 = (int)p.X(gx + gw);
                    if (rx1 > rx0 + 1) fillR(p.r, rx0, py0, rx1 - rx0, hgt, cr, cg, cb, aa);
                } else {
                    fillR(p.r, (int)p.X(gx), py0, (int)sw, hgt, cr, cg, cb, aa);
                }
            }
            // 合拢边缘的银白亮环 + 外溢微光
            if (rx > 2.0 && ry > 2.0) {
                for (int k = 0; k < 3; ++k) {
                    double fx = 1.0 + k * 0.06;
                    ellipseRing(p.r, p.X(cx), p.Y(cyS), rx * fx * csx, ry * fx * csy, 212, 224, 244, (int)((176 - k * 50) * seal), 34);
                    ellipseRing(p.r, p.X(cx), p.Y(cyS), rx * fx * csx, ry * fx * csy, 132, 168, 220, (int)((116 - k * 32) * seal), 34);
                }
                glowR(p.r, p.X(cx), p.Y(cyS), rx * 1.2 + 20, 160, 190, 236, (int)(26 * seal));
            }
            // 合拢时的冷银涟漪（向外扩散）
            for (int k = 0; k < 3; ++k) {
                double ph = std::fmod(anim * 0.03 + k * 0.33, 1.0);
                double rr = gw * (0.10 + 0.42 * ph);
                ellipseRing(p.r, p.X(cx), p.Y(cyS), rr * csx, rr * 0.52 * csy, 190, 208, 242, (int)(60 * (1 - ph) * seal), 30);
            }
        }
    }

    // ---- 6) 裂纹（crack 0..100）：从白线中心向四周蔓延；暗缝 + 银白亮边 + 极淡象牙漏光 ----
    if (crackT > 0.02) {
        double clen = crackT * (0.30 + 0.70 * crackT);     // 早期短、后期长
        int nb = 4 + (int)crackT;
        for (int b = 0; b < nb; ++b) {
            double base = (b % 2 == 0) ? (b * 0.31 + 0.22) : (ch3::PI + b * 0.29 + 0.30);
            double a0 = base + (hash01((unsigned)(b * 17 + 3)) - 0.5) * 0.5;
            double len = (0.34 + 0.64 * hash01((unsigned)(b * 19 + 5))) * clen * (gw * 0.56 + gh * 0.56);
            double px = cx + (hash01((unsigned)(b * 23 + 7)) - 0.5) * gw * 0.16;
            double py = seamY + (hash01((unsigned)(b * 29 + 9)) - 0.5) * gh * 0.22;
            int steps = 4;
            for (int s = 0; s < steps; ++s) {
                double t0 = (double)s / steps, t1 = (double)(s + 1) / steps;
                double aa0 = a0 + (hash01((unsigned)(b * 31 + s + 1)) - 0.5) * 0.55;
                double aa1 = a0 + (hash01((unsigned)(b * 31 + s + 2)) - 0.5) * 0.55;
                double x0 = ch3::clampd(px + std::cos(aa0) * len * t0, gx + 1, gx + gw - 1);
                double y0 = ch3::clampd(py + std::sin(aa0) * len * t0, gy + 1, gy + gh - 1);
                double x1 = ch3::clampd(px + std::cos(aa1) * len * t1, gx + 1, gx + gw - 1);
                double y1 = ch3::clampd(py + std::sin(aa1) * len * t1, gy + 1, gy + gh - 1);
                int ca = (int)((30 + 54 * crackT) * (0.55 + 0.45 * t1));
                // 暗缝（在亮雾上也读得出）
                thickA(p.r, p.X(x0), p.Y(y0), p.X(x1), p.Y(y1), 1.3 * csx, 10, 11, 22, (int)(74 * crackT));
                // 银白裂纹
                lineA(p.r, p.X(x0) - 1, p.Y(y0) - 1, p.X(x1) - 1, p.Y(y1) - 1, 206, 218, 242, ca);
                if (crackT > 0.45) {
                    lineA(p.r, p.X(x0), p.Y(y0), p.X(x1), p.Y(y1), 240, 218, 188, (int)(36 * (crackT - 0.45) / 0.55));
                }
                // 分叉
                if (s == 1 && b < 2 && crackT > 0.35) {
                    double ba = aa1 + (hash01((unsigned)(b * 37 + s)) - 0.5) * 2.0;
                    double bl = len * 0.30;
                    double bx3 = ch3::clampd(x0 + std::cos(ba) * bl, gx + 1, gx + gw - 1);
                    double by3 = ch3::clampd(y0 + std::sin(ba) * bl, gy + 1, gy + gh - 1);
                    thickA(p.r, p.X(x0), p.Y(y0), p.X(bx3), p.Y(by3), 1.2 * csx, 12, 13, 24, (int)(64 * crackT));
                    lineA(p.r, p.X(x0), p.Y(y0), p.X(bx3), p.Y(by3), 190, 202, 230, (int)(60 * crackT));
                }
            }
        }
        glowR(p.r, p.X(cx), p.Y(seamY), gw * 0.40, 224, 206, 190, (int)(8 * crackT));
        starR(p.r, (int)p.X(cx), (int)p.Y(seamY), 4 + (int)(3 * crackT), 236, 232, 224, (int)(90 * crackT));
    }
}

// 过场：大厅场景（世界坐标，由 Pen 携带相机与震动）
// 布局：北墙 y 40..388；地面 y 392..600；大镜 (400, 234) 372x280；二人站立于 y=470。
static inline void drawCutsceneHall(const Pen& p, const ch3::Ch3CutsceneState& cs, int frame, int beat,
                                    const Mood& m, const ch3::Ch3View& v, const CutBryssa& hero,
                                    double openT, double closeT, double shatterT, double handT, double reachT) {
    int anim = v.animTimer;
    double cl = clamp01(cs.mirrorClear / 100.0);
    double ag = clamp01(cs.afterglow / 100.0);
    // ---- 1) 整屏底色（深海军蓝/黑玻璃；整体压暗，让冷厅退到手/白线之后）----
    // 下一行 gradV 是整屏不透明填充，会 100% 覆盖这里原本的 -80..880 底色 fillR（已移除）。
    gradV(p.r, 0, 0, W, H, 7, 10, 22, 2, 4, 10, 255);

    // ---- 2) 北墙（y 46..388）：冷锡银黑玻璃厅堂（R2 降明度/减饰）----
    {
        int wy0 = 46, wy1 = 388;
        gradV(p.r, 0, wy0, W, wy1 - wy0, 13, 18, 32, 5, 7, 14, 255);
        // 墙面拱形内凹（大镜所在；冷锡衬底 + 冷银拱线）
        {
            fillR(p.r, 194, 80, 412, 306, 6, 8, 18, 255);
            lineA(p.r, 196, 82, 604, 82, 78, 94, 116, 130);
            lineA(p.r, 196, 82, 196, 384, 68, 82, 104, 115);
            lineA(p.r, 604, 82, 604, 384, 68, 82, 104, 115);
            // 拱顶弧（冷银 2 道）
            for (int k = 0; k < 2; ++k) {
                double y = 85.0 + k * 7.0;
                lineA(p.r, 232 + k * 5, y, 568 - k * 5, y, 150, 168, 194, 96 - k * 38);
            }
        }
        // 左右墙板（各 3 块竖向黑玻璃嵌板 + 冷银细边 + 反光；R2 再降对比）
        for (int side = 0; side < 2; ++side) {
            for (int i = 0; i < 3; ++i) {
                double x0 = side == 0 ? 30 + i * 56.0 : 602 + i * 56.0;
                double x1 = x0 + 44;
                gradV(p.r, (int)x0, 80, (int)(x1 - x0), 292, 14, 20, 34, 6, 8, 18, 255);
                for (int k = 0; k < 2; ++k) {
                    int a = (int)(10 + 18 * clamp01(0.5 + 0.5 * std::sin(anim * 0.02 + i * 1.3 + k + side)));
                    int cr = (i + k + side) % 3 == 0 ? m.pri.r : 88;
                    int cg = (i + k + side) % 3 == 0 ? m.pri.g : 106;
                    int cb = (i + k + side) % 3 == 0 ? m.pri.b : 136;
                    fillR(p.r, (int)x0 + 5, 104 + k * 42, (int)(x1 - x0) - 10, 28, cr, cg, cb, a);
                }
                lineA(p.r, x0, 80, x0, 372, 120, 138, 162, 58);
                lineA(p.r, x1, 80, x1, 372, 120, 138, 162, 58);
                lineA(p.r, x0, 80, x1, 80, 120, 138, 162, 48);
                lineA(p.r, x0, 372, x1, 372, 120, 138, 162, 48);
                lineA(p.r, x0 + 2, 82, x0 + 2, 370, 210, 222, 240, 18);
                SDL_Point rp[4] = {{(int)(x0 + 7), 86}, {(int)(x0 + 17), 86}, {(int)(x0 + 2), 368}, {(int)(x0 - 8), 368}};
                polyA(p.r, rp, 4, 150, 176, 214, 9);
                // 嵌板中段小镜纹
                ch3::fillDiamond(p.r, (x0 + x1) * 0.5, 214, 4.6, 6.6, 16, 22, 36, 190);
                ch3::fillDiamond(p.r, (x0 + x1) * 0.5, 214, 2.4, 3.8, m.pri.r, m.pri.g, m.pri.b, 76);
            }
        }
        // 垂幔（左右各一，深紫墨 + 冷银边 + 冷镜纹；压暗降边）
        for (int side = 0; side < 2; ++side) {
            double bx = side == 0 ? 150 : 650;
            SDL_Point bn[6] = {{(int)(bx - 17), 92}, {(int)(bx + 17), 92}, {(int)(bx + 20), 188},
                               {(int)(bx + 8), 198}, {(int)(bx), 186}, {(int)(bx - 8), 198}};
            SDL_Point bn2[4] = {{(int)(bx - 20), 92}, {(int)(bx - 17), 92}, {(int)(bx - 8), 198}, {(int)(bx - 19), 190}};
            polyA(p.r, bn2, 4, 18, 18, 38, 255);
            polyA(p.r, bn, 6, 34, 32, 64, 255);
            polyA(p.r, bn, 6, 0, 0, 0, 84);
            lineA(p.r, bx - 17, 92, bx + 17, 92, 148, 164, 188, 148);
            lineA(p.r, bx - 17, 92, bx - 8, 196, 118, 134, 160, 104);
            lineA(p.r, bx + 17, 92, bx + 8, 196, 118, 134, 160, 104);
            ch3::fillDiamond(p.r, (int)bx, 122, 5.0, 7.6, 132, 148, 172, 140);
            ch3::fillDiamond(p.r, (int)bx, 122, 2.4, 3.8, m.pri.r, m.pri.g, m.pri.b, 145);
            ch3::fillDiamond(p.r, (int)bx, 122, 1.2, 1.9, 204, 214, 234, 155);
            // 挂杆（冷锡）
            fillR(p.r, (int)(bx - 24), 88, 48, 5, 26, 32, 46, 255);
            lineA(p.r, bx - 24, 88, bx + 24, 88, 152, 168, 190, 160);
            ch3::fillDiamond(p.r, (int)(bx - 25), 90, 3.0, 3.0, 154, 170, 192, 170);
            ch3::fillDiamond(p.r, (int)(bx + 25), 90, 3.0, 3.0, 154, 170, 192, 170);
        }
        // 冷晶壁灯（四支：x=112/688，y=168/300；低冷光；不再暖烛/火焰）
        for (int side = 0; side < 2; ++side) {
            for (int k = 0; k < 2; ++k) {
                double bx = side == 0 ? 112 : 688;
                double by = 168 + k * 136;
                // 灯座
                fillR(p.r, (int)(bx - 8), (int)(by + 10), 16, 4, 28, 34, 46, 255);
                lineA(p.r, bx - 8, by + 10, bx + 8, by + 10, 154, 168, 188, 160);
                fillR(p.r, (int)(bx - 3), (int)(by), 6, 10, 54, 66, 84, 255);
                // 冰晶 + 低冷光晕
                double fl = 0.72 + 0.28 * std::sin(anim * 0.14 + k * 2.1 + side);
                glowR(p.r, bx, by - 9, 16, 124, 160, 198, (int)(9 * fl));
                ch3::fillDiamond(p.r, bx, by - 10, 2.4, 5.2, 124, 156, 190, (int)(116 * fl));
                ch3::fillDiamond(p.r, bx, by - 10, 1.1, 2.4, 180, 196, 220, (int)(134 * fl));
                fillR(p.r, (int)(bx - 1), (int)(by - 3), 2, 3, 120, 180, 226, 120);
            }
        }
        // 墙顶檐口 / 墙底踢脚（冷锡）
        fillR(p.r, 0, 44, W, 8, 18, 24, 36, 255);
        lineA(p.r, 0, 44, W, 44, 150, 166, 188, 140);
        lineA(p.r, 0, 52, W, 52, 66, 78, 98, 200);
        fillR(p.r, 0, 380, W, 10, 9, 12, 22, 255);
        lineA(p.r, 0, 380, W, 380, 150, 166, 188, 160);
        lineA(p.r, 0, 382, W, 382, 206, 216, 232, 62);
        lineA(p.r, 0, 390, W, 390, 4, 6, 12, 255);

        // 侧墙 + 侧立镜（3 面/侧；冷银框；会随 shatter 碎裂）
        for (int side = 0; side < 2; ++side) {
            double xw = side == 0 ? 0 : 744;
            fillR(p.r, (int)xw, 52, 56, 338, 5, 7, 14, 255);
            gradH(p.r, (int)xw, 52, 56, 338, side == 0 ? 14 : 5, side == 0 ? 20 : 6, side == 0 ? 34 : 14,
                  side == 0 ? 5 : 14, side == 0 ? 7 : 20, side == 0 ? 14 : 34, 255);
            for (int k = 0; k < 3; ++k) {
                double my0 = 96 + k * 90.0, mx0 = side == 0 ? 9 : 761;
                fillR(p.r, (int)mx0, (int)my0, 30, 72, 6, 9, 18, 255);
                lineA(p.r, mx0, my0, mx0 + 30, my0, 126, 142, 166, 118);
                lineA(p.r, mx0, my0 + 72, mx0 + 30, my0 + 72, 126, 142, 166, 118);
                lineA(p.r, mx0, my0, mx0, my0 + 72, 126, 142, 166, 118);
                lineA(p.r, mx0 + 30, my0, mx0 + 30, my0 + 72, 126, 142, 166, 118);
                double pulse = 0.5 + 0.5 * std::sin(anim * 0.045 + k + side * 2);
                glowR(p.r, mx0 + 15, my0 + 36, 24, m.pri.r, m.pri.g, m.pri.b, (int)(9 + 13 * pulse));
                SDL_Point rp[4] = {{(int)(mx0 + 5), (int)my0 + 6}, {(int)(mx0 + 13), (int)my0 + 6}, {(int)(mx0 + 2), (int)(my0 + 66)}, {(int)(mx0 - 6), (int)(my0 + 66)}};
                polyA(p.r, rp, 4, 160, 184, 220, 18);
                // 裂纹（shatter 起）
                if (shatterT > 0.02) {
                    double c = clamp01(shatterT * 1.7 + 0.15);
                    for (int b = 0; b < 4; ++b) {
                        double a = hash01((unsigned)(k * 7 + b * 13 + side * 3)) * 6.2831;
                        double cx2 = mx0 + 15, cy2 = my0 + 36;
                        double len = (10 + 22 * c) * (0.6 + 0.6 * hash01((unsigned)(b * 11 + k)));
                        lineA(p.r, cx2, cy2, ch3::clampd(cx2 + std::cos(a) * len, mx0 + 1, mx0 + 29), ch3::clampd(cy2 + std::sin(a) * len, my0 + 1, my0 + 71), 232, 240, 252, (int)(165 * c));
                    }
                }
                // 碎裂飞散（shatter 起）
                if (shatterT > 0.05) {
                    double st = clamp01(shatterT);
                    for (int s = 0; s < 7; ++s) {
                        double a = hash01((unsigned)(s * 17 + k * 5 + side * 3)) * 6.2831;
                        double sp = 0.4 + 0.8 * hash01((unsigned)(s * 19 + k * 3 + side * 7));
                        double dist = easeOut(st) * (70 + st * 40) * sp;
                        double sx = mx0 + 15 + std::cos(a) * dist - (side == 0 ? 18 : -18) * st;
                        double sy = my0 + 36 + std::sin(a) * dist - st * 22 * sp;
                        double lx[4] = {0, 0.8, 0, -0.8}, ly[4] = {-1.2, 0, 1.2, 0};
                        double rot = st * 6.0 * (s % 2 ? 1 : -1) + s;
                        polyRot(p.r, sx, sy, lx, ly, 4, rot, (4 + (s % 3) * 2.5) * (1.0 - 0.35 * st), 204, 216, 238, (int)(215 * (1 - 0.4 * st)));
                        polyRot(p.r, sx, sy, lx, ly, 4, rot, (2.6 + (s % 3) * 1.8) * (1.0 - 0.35 * st), m.pri.r, m.pri.g, m.pri.b, (int)(190 * (1 - 0.4 * st)));
                        if (s % 3 == 0) starR(p.r, (int)sx, (int)sy, 3, 238, 244, 255, (int)(170 * (1 - 0.4 * st)));
                    }
                }
            }
            // 侧墙立柱（冷锡）
            fillR(p.r, side == 0 ? 54 : 732, 52, 14, 338, 14, 18, 30, 255);
            lineA(p.r, side == 0 ? 58 : 742, 54, side == 0 ? 58 : 742, 388, 148, 164, 186, 118);
            lineA(p.r, side == 0 ? 66 : 734, 54, side == 0 ? 66 : 734, 388, 48, 58, 76, 150);
        }
        // 大镜两侧立柱（冷锡柱头 + 镜晶）
        for (int side = 0; side < 2; ++side) {
            double cx = side == 0 ? 206 : 594;
            fillR(p.r, (int)(cx - 8), 86, 16, 298, 12, 16, 28, 255);
            gradH(p.r, (int)(cx - 8), 86, 16, 298, 32, 42, 58, 6, 8, 18, 190);
            lineA(p.r, cx - 8, 86, cx - 8, 384, 138, 154, 176, 112);
            lineA(p.r, cx + 8, 86, cx + 8, 384, 138, 154, 176, 112);
            lineA(p.r, cx, 90, cx, 380, 82, 96, 116, 80);
            fillR(p.r, (int)(cx - 13), 84, 26, 11, 18, 24, 36, 255);
            lineA(p.r, cx - 13, 84, cx + 13, 84, 156, 172, 194, 170);
            ch3::fillDiamond(p.r, cx, 204, 5.0, 7.8, m.pri.r, m.pri.g, m.pri.b, 150);
            glowR(p.r, cx, 204, 17, m.pri.r, m.pri.g, m.pri.b, 24);
            // 柱脚
            fillR(p.r, (int)(cx - 12), 374, 24, 12, 16, 22, 34, 255);
            lineA(p.r, cx - 12, 374, cx + 12, 374, 154, 170, 192, 160);
        }
    }

    // ---- 3) 地面（y 390..600）：黑玻璃透视 + 大镜冷光池 + 白线象牙反光 ----
    {
        gradV(p.r, 0, 392, W, 208, 9, 13, 26, 2, 4, 10, 255);
        // 透视砖缝（13 → 7 条；低对比）
        for (int i = 0; i <= 6; ++i) {
            double t = (double)i / 6.0;
            double xb = -200 + t * 1200.0;
            double x0 = 400 + (xb - 400) * 0.44;
            lineA(p.r, x0, 392, xb, 600, 126, 142, 170, 17);
        }
        int rows[5] = {392, 436, 492, 552, 600};
        for (int i = 1; i < 5; ++i) lineA(p.r, 0, rows[i], W, rows[i], 126, 142, 170, i == 4 ? 0 : 15);
        // 地板中轴反光带（镜面冷光；+ 白线/余晖的象牙反光，克制）
        {
            SDL_Point pool[4] = {{246, 392}, {554, 392}, {704, 600}, {96, 600}};
            polyA(p.r, pool, 4, m.pri.r, m.pri.g, m.pri.b, (int)(7 + 8 * cl + 6 * ag));
            SDL_Point pool2[4] = {{300, 392}, {500, 392}, {580, 600}, {220, 600}};
            polyA(p.r, pool2, 4, 238, 228, 206, (int)(4 + 13 * clamp01(openT) + 9 * ag));
        }
        // 白线 / 驾驶舱光在地面的倒影（象牙白；随 lineOpen / afterglow）
        {
            double wl = clamp01(openT + ag * 0.8);
            if (wl > 0.02) {
                double flick = 0.85 + 0.15 * std::sin(anim * 0.5);
                for (int k = 0; k < 3; ++k) {
                    int ww = (int)(64 - k * 12 + 8 * std::sin(anim * 0.13 + k));
                    int a = (int)((13 + k * 6) * wl * flick);
                    fillAdd(p.r, 400 - ww / 2, 398 + k * 15, ww, 16, 244, 232, 208, a);
                }
                // 地面上跳动的象牙光斑（10 → 5）
                for (int i = 0; i < 5; ++i) {
                    double yy = 406 + i * 26.0;
                    double xx = 400 + std::sin(anim * 0.08 + i * 1.7) * (14 + i * 5);
                    int a = (int)((28 + 28 * std::sin(anim * 0.11 + i * 2.1)) * wl);
                    fillR(p.r, (int)xx, (int)yy, 3 + (i % 2) * 2, 2, 248, 236, 212, clampi(a, 0, 255));
                }
            }
        }
        // 地面镜屑 / 微光（34 → 8；冷银）
        for (int i = 0; i < 8; ++i) {
            double x = 40 + hash01((unsigned)(i * 37 + 5)) * 720;
            double y = 398 + hash01((unsigned)(i * 41 + 7)) * 196;
            double tw = 0.5 + 0.5 * std::sin(anim * 0.09 + i * 1.7);
            int a = (int)(12 + 30 * tw);
            if (i % 5 == 0) starR(p.r, (int)x, (int)y, 2 + (i % 2), m.hi.r, m.hi.g, m.hi.b, a);
            else fillR(p.r, (int)x, (int)y, 2, 1, m.hi.r, m.hi.g, m.hi.b, a);
        }
        // 地面装饰符环（大镜正前方；2 环 → 1 环 + 中心菱）
        ellipseRing(p.r, 400, 478, 170, 46, m.pri.r, m.pri.g, m.pri.b, (int)(12 + 10 * cl), 40);
        ch3::fillDiamond(p.r, 400, 478, 28, 9, m.pri.r, m.pri.g, m.pri.b, (int)(10 + 12 * cl));
        ch3::fillDiamond(p.r, 400, 478, 12, 4.4, m.hi.r, m.hi.g, m.hi.b, (int)(18 + 18 * cl));
    }

    // ---- 3b) 3D 建筑附加：墙面壁柱 / 侧壁立柱 / 镜座台阶 / 地面嵌纹与倒影（冷锡银）----
    {
        // 墙面细壁柱（面板之间；顶面+前脸+柱头柱脚）
        const double ribs[4] = {80, 136, 652, 708};
        for (int k = 0; k < 4; ++k) {
            double rx = ribs[k];
            fillR(p.r, (int)rx - 3, 76, 12, 300, 4, 6, 12, 200);
            gradH(p.r, (int)rx - 4, 76, 14, 300, 32, 42, 58, 10, 14, 26, 255);
            gradH(p.r, (int)rx - 2, 76, 7, 300, 60, 74, 92, 26, 34, 50, 255);
            lineA(p.r, rx - 4, 76, rx - 4, 376, 146, 162, 184, 142);
            lineA(p.r, rx + 9, 76, rx + 9, 376, 6, 8, 15, 225);
            lineA(p.r, rx + 10, 76, rx + 10, 376, 198, 212, 234, 32);
            // 柱头 / 柱脚
            fillR(p.r, (int)rx - 8, 72, 22, 12, 26, 32, 46, 255);
            lineA(p.r, rx - 8, 72, rx + 13, 72, 158, 174, 196, 160);
            lineA(p.r, rx - 8, 83, rx + 13, 83, 64, 76, 96, 210);
            ch3::fillDiamond(p.r, rx + 3, 78, 3.4, 3.4, m.pri.r, m.pri.g, m.pri.b, 140);
            fillR(p.r, (int)rx - 8, 366, 22, 12, 22, 28, 42, 255);
            lineA(p.r, rx - 8, 366, rx + 13, 366, 152, 168, 190, 160);
            lineA(p.r, rx - 8, 377, rx + 13, 377, 6, 8, 14, 235);
            ch3::fillDiamond(p.r, rx + 3, 372, 3.0, 3.0, m.pri.r, m.pri.g, m.pri.b, 120);
        }
        // 侧壁 3D 立柱（贴内缘；顶面+前脸+柱头柱脚+落地投影）
        for (int side = 0; side < 2; ++side) {
            double cx0 = side == 0 ? 44 : 732;   // 柱身 x 44..68 / 732..756
            // 落地投影（右下）与落地 AO
            for (int k = 0; k < 5; ++k) {
                double px = side == 0 ? 68 + k * 7 : 706 - k * 7;
                int aa = (int)((90 - k * 15) * clamp01(0.5 + 0.5 * cl));
                fillR(p.r, (int)px, 392, 8, 60 + k * 6, 2, 2, 7, aa);
            }
            fillR(p.r, (int)(side == 0 ? 56 : 716), 392, 28, 150, 2, 2, 7, 70);
            // 柱身
            gradH(p.r, (int)cx0, 74, 24, 314, side == 0 ? 34 : 12, side == 0 ? 42 : 14, side == 0 ? 58 : 26,
                  side == 0 ? 13 : 32, side == 0 ? 18 : 42, side == 0 ? 32 : 58, 255);
            for (int k = 0; k < 2; ++k) {
                double fx = cx0 + 4 + k * 6;
                lineA(p.r, fx, 92, fx, 366, 6, 8, 15, 150);
                lineA(p.r, fx + 1, 92, fx + 1, 366, 168, 188, 216, 24);
            }
            // 受光内缘 + 冷银线
            lineA(p.r, cx0 + 23, 84, cx0 + 23, 376, 186, 202, 224, 92);
            lineA(p.r, cx0 + 21, 84, cx0 + 21, 376, 122, 138, 160, 120);
            // 柱头（冷锡 + 相位晶石）
            fillR(p.r, (int)cx0 - 6, 68, 36, 16, 26, 32, 46, 255);
            gradH(p.r, (int)cx0 - 6, 68, 36, 16, 48, 60, 78, 22, 28, 42, 255);
            lineA(p.r, cx0 - 6, 68, cx0 + 29, 68, 160, 176, 196, 160);
            lineA(p.r, cx0 - 6, 83, cx0 + 29, 83, 58, 70, 88, 225);
            ch3::fillDiamond(p.r, cx0 + 12, 76, 4.0, 4.4, m.pri.r, m.pri.g, m.pri.b, 160);
            ch3::fillDiamond(p.r, cx0 + 12, 76, 1.8, 2.0, 222, 232, 248, 190);
            glowR(p.r, cx0 + 12, 76, 12, m.pri.r, m.pri.g, m.pri.b, 22);
            // 柱脚
            fillR(p.r, (int)cx0 - 6, 368, 36, 16, 20, 26, 40, 255);
            lineA(p.r, cx0 - 6, 368, cx0 + 29, 368, 150, 166, 188, 158);
            lineA(p.r, cx0 - 6, 383, cx0 + 29, 383, 6, 8, 14, 240);
            ch3::fillDiamond(p.r, cx0 + 12, 375, 3.6, 3.6, m.pri.r, m.pri.g, m.pri.b, 135);
        }
        // ---- 地面：抛光黑玻璃（透视砖 + 中央走道 + 八角冷银嵌纹 + 镜光/吊灯/侧镜倒影 + 光泽带）----
        // 中央走道（从镜阶到画面下缘）
        {
            SDL_Point run[4] = {{336, 408}, {464, 408}, {492, 600}, {308, 600}};
            polyA(p.r, run, 4, 10, 14, 28, 150);
            polyA(p.r, run, 4, m.pri.r, m.pri.g, m.pri.b, (int)(4 + 6 * cl));
            lineA(p.r, 336, 408, 308, 600, 146, 162, 184, 132);
            lineA(p.r, 464, 408, 492, 600, 146, 162, 184, 132);
            lineA(p.r, 340, 408, 313, 600, 206, 216, 234, 38);
            lineA(p.r, 460, 408, 487, 600, 66, 78, 96, 115);
            for (int k = 0; k < 3; ++k) {
                double yy = 434 + k * 56.0;
                double xm = 400 + (yy - 408) * -0.01;
                ch3::fillDiamond(p.r, xm, yy, 9.4 + k * 1.3, 12.8 + k * 1.8, 14, 20, 34, 190);
                ch3::fillDiamond(p.r, xm, yy, 6.6 + k * 0.9, 9.0 + k * 1.3, m.pri.r, m.pri.g, m.pri.b, 46);
                ch3::fillDiamond(p.r, xm, yy, 3.8 + k * 0.5, 5.0 + k * 0.7, 150, 166, 188, 150);
                ch3::fillDiamond(p.r, xm, yy, 1.7 + k * 0.2, 2.2 + k * 0.3, 220, 230, 246, 175);
            }
        }
        // 八角反射法阵（中心 400,500；rx 252 / ry 70；冷银环 + 相位环，减环）
        {
            double cx = 400, cy = 500, rx = 252, ry = 70;
            ellipseRing(p.r, cx, cy, rx, ry, 132, 148, 170, 118, 52);
            ellipseRing(p.r, cx, cy, rx - 5, ry - 3, 172, 188, 212, 52, 50);
            ellipseRing(p.r, cx, cy, rx * 0.86, ry * 0.86, m.pri.r, m.pri.g, m.pri.b, (int)(30 + 13 * cl), 46);
            ellipseRing(p.r, cx, cy, rx * 0.55, ry * 0.55, m.pri.r, m.pri.g, m.pri.b, (int)(25 + 14 * cl), 40);
            for (int i = 0; i < 8; ++i) {
                double a = i * ch3::PI / 4.0 + 0.08;
                lineA(p.r, cx + std::cos(a) * rx * 0.2, cy + std::sin(a) * ry * 0.2,
                      cx + std::cos(a) * rx * 0.86, cy + std::sin(a) * ry * 0.86, m.pri.r, m.pri.g, m.pri.b, (int)(14 + 12 * cl));
                if (i % 2 == 0) {
                    double mx = cx + std::cos(a) * rx * 0.79, my = cy + std::sin(a) * ry * 0.79;
                    ch3::fillDiamond(p.r, mx, my, 3.2, 4.2, 150, 166, 188, 145);
                    ch3::fillDiamond(p.r, mx, my, 1.4, 1.9, m.hi.r, m.hi.g, m.hi.b, 170);
                }
            }
            // 中心镜纹徽记
            {
                double pl = 0.55 + 0.45 * std::sin(anim * 0.05);
                for (int i = 0; i < 8; ++i) {
                    double a = anim * 0.008 + i * ch3::PI / 4.0;
                    double len = (i % 2 == 0) ? 62 : 38;
                    lineA(p.r, cx, cy, cx + std::cos(a) * len, cy + std::sin(a) * len * 0.42,
                          m.hi.r, m.hi.g, m.hi.b, (int)((24 + 18 * pl) * (0.5 + 0.5 * cl)));
                }
                ellipseRing(p.r, cx, cy, 48, 16, 150, 166, 188, 130, 32);
                ellipseRing(p.r, cx, cy, 36, 12, m.pri.r, m.pri.g, m.pri.b, (int)(52 + 28 * pl), 30);
                ch3::fillDiamond(p.r, cx, cy, 30, 10.6, (int)(m.pri.r * 0.32), (int)(m.pri.g * 0.32), (int)(m.pri.b * 0.32), 190);
                ch3::fillDiamond(p.r, cx, cy, 20, 7.2, m.pri.r, m.pri.g, m.pri.b, (int)(58 + 34 * pl));
                ch3::fillDiamond(p.r, cx, cy, 9, 3.2, m.hi.r, m.hi.g, m.hi.b, (int)(100 + 32 * pl));
                glowR(p.r, cx, cy, 46, m.pri.r, m.pri.g, m.pri.b, (int)(10 + 10 * pl + 6 * cl));
            }
        }
        // 地面光泽带 + 镜框/吊灯/侧镜倒影
        {
            SDL_Point g1[4] = {{0, 520}, {0, 470}, {800, 420}, {800, 470}};
            polyA(p.r, g1, 4, 186, 206, 236, 5);
            SDL_Point g2[4] = {{0, 430}, {0, 410}, {800, 392}, {800, 410}};
            polyA(p.r, g2, 4, 186, 206, 236, 3);
            // 镜面竖向倒影（柔光柱；3 → 1 道，低 alpha）
            for (int k = 0; k < 1; ++k) {
                double x = 380 + k * 110.0 + std::sin(anim * 0.03 + k * 1.4) * 8;
                int aa = (int)((9 + 6 * std::sin(anim * 0.06 + k * 1.9)) * (0.55 + 0.45 * cl + 0.35 * ag));
                fillAdd(p.r, (int)x, 412, 22, 190, m.pri.r, m.pri.g, m.pri.b, aa);
            }
            // 吊灯光池（冷晶；无暖芯）
            for (int i = 0; i < 2; ++i) {
                double cx = (i == 0 ? 160 : 640), cy = 500;
                double pl = 0.6 + 0.4 * std::sin(anim * 0.05 + i * 1.7);
                glowR(p.r, cx, cy, 64, 130, 180, 220, (int)(10 * pl));
                ellipseRing(p.r, cx, cy, 56, 17, 150, 166, 188, (int)(16 * pl), 28);
            }
            // 侧镜光池（冷）
            for (int s = 0; s < 2; ++s) {
                double cx = s == 0 ? 58 : 742;
                glowR(p.r, cx, 492, 46, m.pri.r, m.pri.g, m.pri.b, (int)(10 + 8 * cl));
            }
            // 走道上的波光（6 → 2）
            for (int i = 0; i < 2; ++i) {
                double yy = 452 + i * 62.0;
                double xx = 400 + std::sin(anim * 0.05 + i * 1.7) * (14 + i * 3);
                int aa = (int)((8 + 6 * std::sin(anim * 0.08 + i * 2.1)) * (0.45 + 0.55 * cl + 0.4 * ag));
                fillR(p.r, (int)(xx - 26), (int)yy, 52, 2, m.hi.r, m.hi.g, m.hi.b, aa < 0 ? 0 : aa);
            }
        }
        // ---- 镜座 3D 台阶（镜框落于其上；右下投影 + 倒角 + 冷银压条 + 相位光槽）----
        {
            // 投影（落在地板右下方）
            SDL_Point sh[4] = {{204, 396}, {612, 396}, {648, 446}, {236, 446}};
            polyA(p.r, sh, 4, 2, 2, 7, 120);
            SDL_Point sh2[4] = {{230, 408}, {600, 408}, {626, 438}, {250, 438}};
            polyA(p.r, sh2, 4, 2, 2, 7, 72);
            // 上阶（top 372..384, front 384..392, x 202..598）
            {
                double x = 202, y = 372, w = 396, h = 20, H = 8;
                SDL_Point top[4] = {{(int)(x + 5), (int)y}, {(int)(x + w - 5), (int)y}, {(int)(x + w), (int)(y + h - H)}, {(int)x, (int)(y + h - H)}};
                polyA(p.r, top, 4, 20, 26, 40, 255);
                SDL_Point top2[4] = {{(int)(x + 9), (int)(y + 2)}, {(int)(x + w - 9), (int)(y + 2)}, {(int)(x + w - 4), (int)(y + h - H - 2)}, {(int)(x + 4), (int)(y + h - H - 2)}};
                polyA(p.r, top2, 4, 34, 44, 60, 255);
                gradV(p.r, (int)x, (int)(y + h - H), (int)w, (int)H, 34, 42, 56, 10, 14, 24, 255);
                lineA(p.r, x + 5, y, x + w - 5, y, 188, 202, 222, 105);
                lineA(p.r, x, y + h - H, x + w, y + h - H, 156, 172, 194, 165);
                lineA(p.r, x, y + h - H + 1, x + w, y + h - H + 1, 202, 214, 232, 62);
                lineA(p.r, x, y + h - H, x + w, y + h - H, 156, 172, 194, 160);
                lineA(p.r, x + 1, y + h - 1, x + w - 1, y + h - 1, 4, 6, 12, 235);
                lineA(p.r, x + 1, y + h - H, x + 1, y + h, 196, 210, 232, 76);
                lineA(p.r, x + w - 1, y + h - H, x + w - 1, y + h, 122, 138, 160, 70);
                fillR(p.r, (int)(x + w * 0.5 - 34), (int)(y + 3), 68, 2, m.pri.r, m.pri.g, m.pri.b, 130);
                glowR(p.r, x + w * 0.5, y + 5, 46, m.pri.r, m.pri.g, m.pri.b, 14);
                for (int k = 0; k < 2; ++k) ch3::fillDiamond(p.r, x + 110 + k * 176, y + 10, 2.2, 2.2, 152, 168, 190, 150);
            }
            // 下阶（top 392..400, front 400..410, x 180..620）
            {
                double x = 180, y = 392, w = 440, h = 18, H = 8;
                SDL_Point top[4] = {{(int)(x + 5), (int)y}, {(int)(x + w - 5), (int)y}, {(int)(x + w), (int)(y + h - H)}, {(int)x, (int)(y + h - H)}};
                polyA(p.r, top, 4, 16, 22, 36, 255);
                SDL_Point top2[4] = {{(int)(x + 9), (int)(y + 2)}, {(int)(x + w - 9), (int)(y + 2)}, {(int)(x + w - 4), (int)(y + h - H - 2)}, {(int)(x + 4), (int)(y + h - H - 2)}};
                polyA(p.r, top2, 4, 28, 36, 52, 255);
                gradV(p.r, (int)x, (int)(y + h - H), (int)w, (int)H, 28, 36, 50, 9, 12, 22, 255);
                lineA(p.r, x + 5, y, x + w - 5, y, 186, 200, 220, 95);
                lineA(p.r, x, y + h - H, x + w, y + h - H, 152, 168, 190, 158);
                lineA(p.r, x + 1, y + h - 1, x + w - 1, y + h - 1, 4, 6, 12, 235);
                lineA(p.r, x + 1, y + h - H, x + 1, y + h, 196, 210, 232, 68);
                lineA(p.r, x + w - 1, y + h - H, x + w - 1, y + h, 122, 138, 160, 60);
                ch3::fillDiamond(p.r, x + w * 0.5, y + 5, 7, 2.6, m.pri.r, m.pri.g, m.pri.b, 120);
                ch3::fillDiamond(p.r, x + w * 0.5, y + 5, 3.2, 1.4, 210, 222, 242, 150);
                for (int k = 0; k < 3; ++k) ch3::fillDiamond(p.r, x + 84 + k * 136, y + 7, 2.0, 2.0, 152, 168, 190, 140);
                for (int k = 0; k < 4; ++k) fillR(p.r, (int)(x - 2) + k * 2, (int)(y + h - 1) + k, (int)(w + 4 - k * 4), 2, 2, 3, 9, 115 - k * 24);
                glowR(p.r, x + w * 0.5, y + h + 8, 64, m.pri.r, m.pri.g, m.pri.b, 8);
            }
            // 台阶两侧冷晶灯座（替换旧火盆；仪式感由冷晶表达，不再有暖焰/暖光）
            for (int s2 = 0; s2 < 2; ++s2) {
                double bx = s2 == 0 ? 236 : 564, by = 380;
                fillR(p.r, (int)(bx - 5), (int)(by - 4), 10, 14, 34, 42, 58, 255);
                lineA(p.r, bx - 5, by - 4, bx + 5, by - 4, 194, 210, 230, 205);
                lineA(p.r, bx - 7, by + 9, bx + 7, by + 9, 12, 16, 26, 240);
                fillR(p.r, (int)(bx - 7), (int)(by - 8), 14, 5, 42, 52, 68, 255);
                lineA(p.r, bx - 7, by - 8, bx + 7, by - 8, 196, 212, 230, 205);
                double fl = 0.68 + 0.32 * std::sin(anim * 0.14 + s2 * 2.1);
                glowR(p.r, bx, by - 16, 26, 150, 188, 226, (int)(32 * fl));
                ch3::fillDiamond(p.r, bx, by - 19, 4.8, 10.8, 164, 198, 232, (int)(172 * fl));
                ch3::fillDiamond(p.r, bx, by - 19, 2.2, 5.4, 230, 240, 252, (int)(196 * fl));
                fillR(p.r, (int)(bx - 1), (int)(by - 12), 2, 6, 132, 192, 230, 130);
                ellipseFill(p.r, bx, by + 14, 32, 7, 140, 186, 224, (int)(8 * fl));
            }
        }
    }

    // ---- 4) 上方垂链与吊灯（世界前景，位于顶部黑边之下；冷银链 + 冰晶坠）----
    for (int side = 0; side < 2; ++side) {
        double cx = side == 0 ? 160 : 640;
        double cy = 86;
        thickA(p.r, cx, 30, cx, cy - 16, 1.6, 148, 164, 186, 108);
        ellipseRing(p.r, cx, cy - 12, 30, 9, 156, 172, 194, 150, 26);
        for (int i = 0; i < 3; ++i) {
            double a = i * 2.0 * ch3::PI / 3.0;
            double px = cx + std::cos(a) * 30, py = cy - 12 + std::sin(a) * 9;
            double fl = 0.6 + 0.4 * std::sin(anim * 0.12 + i * 2.1 + side);
            ch3::fillDiamond(p.r, px, py + 8, 1.8, 5.0, 118, 158, 194, 118);
            ch3::fillDiamond(p.r, px, py + 6, 0.9, 2.4, 180, 196, 220, (int)(130 * fl));
            glowR(p.r, px, py + 8, 6, 116, 158, 198, (int)(10 * fl));
        }
        glowR(p.r, cx, cy - 8, 32, 118, 162, 202, 8);
    }
    (void)hero; (void)reachT; (void)handT; (void)beat; (void)frame; (void)cs; (void)closeT; (void)shatterT;
}

// 过场：碎裂的镜面玻璃片（世界坐标；从大镜玻璃区域爆散）
static inline void drawCutsceneShards(const Pen& p, double gx, double gy, double gw, double gh,
                                      double shatterT, int frame, const Mood& m, int anim) {
    (void)frame;
    if (shatterT <= 0.01) return;
    double st = clamp01(shatterT);
    double cx = gx + gw * 0.5, cy = gy + gh * 0.56;
    // 大镜玻璃碎裂飞片（46 → 32；冷银玻璃 + 相位色，去暖橙）
    for (int i = 0; i < 32; ++i) {
        double u = hash01((unsigned)(i * 17 + 3));
        double v = hash01((unsigned)(i * 19 + 5));
        double ox = gx + u * gw, oy = gy + v * gh;
        double dx = ox - cx, dy = oy - cy;
        double dl = std::sqrt(dx * dx + dy * dy) + 0.001;
        double spd = 0.55 + 1.15 * hash01((unsigned)(i * 23 + 7));
        double d = easeOut(st) * (40 + 200 * spd) * (0.5 + 0.6 * dl / (gw * 0.6));
        double fx = ox + dx / dl * d + std::sin(i * 2.1 + st * 5.0) * 12 * st;
        double fy = oy + dy / dl * d * 0.8 - st * (30 + 70 * spd) + st * st * 40;
        double sz = (6.0 + 12.0 * hash01((unsigned)(i * 29 + 9))) * (1.0 - 0.25 * st);
        double rot = st * (3.0 + 2.0 * u) * (i % 2 ? 1 : -1) + i * 0.7;
        // 运动拖影（前 2 帧位置残影；深度层次：近大远小、快慢不同）
        {
            double d0 = easeOut(std::max(0.0, st - 0.035)) * (40 + 200 * spd) * (0.5 + 0.6 * dl / (gw * 0.6));
            double pfx = ox + dx / dl * d0, pfy = oy + dy / dl * d0 * 0.8 - std::max(0.0, st - 0.035) * (30 + 70 * spd);
            lineAdd(p.r, pfx, pfy, fx, fy, 214, 228, 248, (int)((100 + 60 * (i % 3)) * (1 - 0.4 * st)));
        }
        // 碎面：不规则四边形
        double lx[4] = {0.0, 0.9, 0.2, -0.8};
        double ly[4] = {-1.0, -0.2, 0.95, 0.5};
        // 暗玻璃底
        polyRot(p.r, fx, fy, lx, ly, 4, rot, sz * p.x.sx, 18, 22, 38, (int)(235 * (1 - 0.35 * st)));
        // 相位色 / 冷银
        int cr = (i % 3 == 0) ? 232 : (i % 3 == 1 ? m.pri.r : 176);
        int cg = (i % 3 == 0) ? 240 : (i % 3 == 1 ? m.pri.g : 198);
        int cb = (i % 3 == 0) ? 250 : (i % 3 == 1 ? m.pri.b : 226);
        polyRot(p.r, fx, fy, lx, ly, 4, rot, sz * 0.86 * p.x.sx, cr, cg, cb, (int)(150 * (1 - 0.4 * st)));
        // 高光边（两条）
        double ex0 = fx + (0.0 * std::cos(rot) - (-1.0) * std::sin(rot)) * sz;
        double ey0 = fy + (0.0 * std::sin(rot) + (-1.0) * std::cos(rot)) * sz;
        double ex1 = fx + (0.9 * std::cos(rot) - (-0.2) * std::sin(rot)) * sz;
        double ey1 = fy + (0.9 * std::sin(rot) + (-0.2) * std::cos(rot)) * sz;
        double ex2 = fx + (0.2 * std::cos(rot) - 0.95 * std::sin(rot)) * sz;
        double ey2 = fy + (0.2 * std::sin(rot) + 0.95 * std::cos(rot)) * sz;
        lineAdd(p.r, ex0, ey0, ex1, ey1, 244, 248, 255, (int)(230 * (1 - 0.3 * st)));
        lineAdd(p.r, ex1, ey1, ex2, ey2, 196, 212, 240, (int)(170 * (1 - 0.3 * st)));
        if (i % 5 == 0) starR(p.r, (int)fx, (int)fy, 4 + (i % 2) * 2, 240, 246, 255, (int)(180 * (1 - 0.4 * st)));
    }
    // 玻璃粉尘（40 → 18；冷银，少量象牙）
    for (int i = 0; i < 18; ++i) {
        double u = hash01((unsigned)(i * 31 + 11));
        double v = hash01((unsigned)(i * 37 + 13));
        double ox = gx + u * gw, oy = gy + v * gh;
        double dx = ox - cx, dy = oy - cy;
        double dl = std::sqrt(dx * dx + dy * dy) + 0.001;
        double d = easeOut(st) * (70 + 180 * hash01((unsigned)(i * 41 + 17)));
        double fx = ox + dx / dl * d, fy = oy + dy / dl * d * 0.9 - st * 30;
        double tw = 0.5 + 0.5 * std::sin(anim * 0.15 + i * 1.9);
        double a = (1 - st * 0.6) * (0.4 + 0.6 * tw);
        if (i % 5 == 0) fillR(p.r, (int)fx, (int)fy, 2, 2, 246, 236, 214, (int)(190 * a));
        else fillR(p.r, (int)fx, (int)fy, 2, 2, 208, 226, 250, (int)(200 * a));
    }
}

// 过场：环境光柱 / 浮尘 / 冷银-象牙余晖
static inline void drawCutsceneAtmos(const Pen& p, const ch3::Ch3CutsceneState& cs, int frame, const Mood& m, double afterglow, double closeT) {
    int anim = frame;
    (void)m;
    double cl = clamp01(cs.mirrorClear / 100.0);
    // 上方光柱（冷银蓝为主；镜面清亮/余晖时其中一束带一点象牙暖调；5 → 4，低 alpha）
    for (int i = 0; i < 4; ++i) {
        double x = 170 + i * 154.0;
        double sway = std::sin(anim * 0.014 + i * 1.3) * 12;
        SDL_Point p1[4] = {{(int)(x - 16 + sway), 36}, {(int)(x + 16 + sway), 36},
                           {(int)(x + 64 + sway), 600}, {(int)(x - 8 + sway), 600}};
        bool ivory = (i == 1 && (cl > 0.45 || afterglow > 0.1));
        int cr = ivory ? 240 : (i % 2 == 0 ? 150 : 186);
        int cg = ivory ? 230 : (i % 2 == 0 ? 182 : 208);
        int cb = ivory ? 212 : (i % 2 == 0 ? 216 : 238);
        polyA(p.r, p1, 4, cr, cg, cb, (int)(4 + 6 * cl + 5 * afterglow));
        if (i % 2 == 0) {
            SDL_Point p2[4] = {{(int)(x - 5 + sway), 36}, {(int)(x + 5 + sway), 36},
                               {(int)(x + 24 + sway), 600}, {(int)(x - 2 + sway), 600}};
            polyA(p.r, p2, 4, cr, cg, cb, (int)(5 + 7 * cl + 6 * afterglow));
        }
    }
    // 斜向天光（左上冷银 → 右下；余晖时偏银蓝，克制）
    {
        SDL_Point d1[4] = {{-20, 20}, {120, 0}, {520, 600}, {260, 600}};
        polyA(p.r, d1, 4, 196, 220, 250, (int)(6 + 4 * (1.0 - cl) + 3 * afterglow));
        SDL_Point d2[4] = {{120, 20}, {180, 0}, {620, 600}, {500, 600}};
        polyA(p.r, d2, 4, 214, 224, 240, (int)(3 + 5 * cl + 4 * afterglow));
    }
    // 镜心亮起时的光晕 / 余晖光柱（世界内，非后期 bloom；冷银外晕 + 象牙核）
    {
        double glowT = clamp01(cl * 0.7 + afterglow);
        if (glowT > 0.02) {
            glowR(p.r, 400, 240, 160, 164, 192, 232, (int)(18 * glowT));
            glowR(p.r, 400, 240, 80, 244, 236, 218, (int)(15 * glowT));
            SDL_Point up[4] = {{340, 40}, {460, 40}, {540, 600}, {260, 600}};
            polyA(p.r, up, 4, 210, 222, 240, (int)(4 + 6 * afterglow + 4 * cl));
        }
    }
    // 余晖：地板冷银光池 + 镜前光路（在角色之下；象牙而非橙金）
    if (afterglow > 0.02) {
        glowR(p.r, 400, 500, 200, 150, 180, 224, (int)(22 * afterglow));
        glowR(p.r, 400, 492, 110, 236, 228, 210, (int)(20 * afterglow));
        SDL_Point beam[4] = {{330, 400}, {470, 400}, {590, 600}, {210, 600}};
        polyA(p.r, beam, 4, 196, 208, 230, (int)(8 * afterglow));
    }
    // 浮尘/镜屑（34+26 → 12+6；缓慢上升；冷银，少量象牙）
    int n = 12 + (int)(afterglow * 6);
    for (int i = 0; i < n; ++i) {
        double sp = 0.15 + 0.35 * hash01((unsigned)(i * 13 + 1));
        double x = 40 + hash01((unsigned)(i * 17 + 3)) * 720;
        x += std::sin(anim * 0.01 * (1 + i % 3) + i * 2.1) * 16;
        double y = 600 - std::fmod(hash01((unsigned)(i * 19 + 5)) * 580 + anim * sp * 0.6, 580.0);
        double tw = 0.5 + 0.5 * std::sin(anim * 0.07 + i * 1.7);
        int a = (int)((26 + 66 * tw) * (0.5 + 0.5 * cl + 0.5 * afterglow));
        if (i % 4 == 0) starR(p.r, (int)x, (int)y, 2 + (i % 2), 224, 234, 250, a);
        else fillR(p.r, (int)x, (int)y, 2, 2, (i % 5 == 0) ? 244 : 190, (i % 5 == 0) ? 234 : 210, (i % 5 == 0) ? 212 : 242, a);
    }
    // 余晖（beat 6）：冷银蓝 + 象牙星屑自镜心向上飘散 + 光柱（不再是暖金）
    if (afterglow > 0.02) {
        for (int i = 0; i < 11; ++i) {
            double u = hash01((unsigned)(i * 23 + 7));
            double v = hash01((unsigned)(i * 29 + 11));
            double ph = std::fmod(anim * (0.004 + 0.006 * v) + u, 1.0);
            double x = 400 + (u - 0.5) * 420 * (0.4 + 0.6 * ph);
            double y = 560 - ph * 500;
            double a = std::sin(ph * ch3::PI) * afterglow;
            if (i % 3 == 0) {
                fillR(p.r, (int)x, (int)y, 2, 2, 246, 236, 214, (int)(170 * a));
                glowR(p.r, x, y, 8, 240, 228, 206, (int)(54 * a));
            } else {
                fillR(p.r, (int)x, (int)y, 2, 2, 190, 214, 244, (int)(170 * a));
            }
        }
        glowR(p.r, 400, 360, 200, 148, 178, 224, (int)(22 * afterglow));
        glowR(p.r, 400, 360, 92, 240, 230, 208, (int)(16 * afterglow));
    }
    (void)closeT;
}

// 过场：字幕（从 Ch3View 的 cutsceneSpeaker / cutsceneText / cutsceneChars 读取）
static inline void drawCutsceneSubtitle(SDL_Renderer* r, const Font& font, const ch3::Ch3View& v, double barT, int frame) {
    if (!v.cutscene || !v.cutsceneText || !v.cutsceneText[0]) return;
    const ch3::Ch3CutsceneState& cs = *v.cutscene;
    if (cs.line < 0) return;
    // 淡入淡出（按 lineAge / lineDuration）
    double a = 1.0;
    if (cs.lineAge < 10) a = clamp01(cs.lineAge / 10.0);
    if (cs.lineDuration > 0) {
        int rem = cs.lineDuration - cs.lineAge;
        if (rem < 12) a = std::min(a, clamp01(rem / 12.0));
    }
    a = clamp01(a) * clamp01(barT * 1.4);
    if (a <= 0.01) return;

    // 说话人配色（soft amber / cyan / rose；正文冰白）
    int sr, sg, sb;
    if (cs.bossLine == 1) { sr = 238; sg = 140; sb = 150; }        // MIRROR BRYSSA 柔绯
    else if (cs.bossLine == 2) { sr = 178; sg = 232; sb = 248; }   // BRYSSA 柔青
    else if (cs.bossLine == 3) { sr = 246; sg = 206; sb = 140; }   // MARTHA 柔琥珀
    else { sr = 220; sg = 228; sb = 240; }
    int A = (int)(255 * a);

    const char* speaker = v.cutsceneSpeaker ? v.cutsceneSpeaker : "";
    // 说话人：像素字 scale 1 mul 2（每字符 12px）+ 字距 2 → 14px
    int sl = (int)strlen(speaker);
    int spStep = 14;
    int spW = sl > 0 ? sl * spStep - 2 : 0;
    int spX = 400 - spW / 2;
    int spY = 524;
    if (sl > 0) {
        // 小菱形标记 + 双侧细线
        ch3::fillDiamond(r, spX - 14, spY + 6, 4, 5, sr, sg, sb, (int)(230 * a));
        ch3::fillDiamond(r, spX - 14, spY + 6, 2, 2.5, 246, 250, 255, (int)(210 * a));
        ch3::fillDiamond(r, spX + spW + 10, spY + 6, 4, 5, sr, sg, sb, (int)(230 * a));
        ch3::fillDiamond(r, spX + spW + 10, spY + 6, 2, 2.5, 246, 250, 255, (int)(210 * a));
        for (int j = 0; j < 2; ++j) {
            int ox = j == 0 ? 1 : 0, oy = j == 0 ? 2 : 0;
            SDL_SetRenderDrawColor(r, j == 0 ? 2 : (Uint8)sr, j == 0 ? 2 : (Uint8)sg, j == 0 ? 6 : (Uint8)sb,
                                   (Uint8)(j == 0 ? A * 65 / 100 : A));
            for (int i = 0; i < sl; ++i) {
                if (speaker[i] == ' ') continue;
                font.drawChar(r, speaker[i], spX + i * spStep + ox, spY + oy, 1, 2);
            }
        }
    }

    // 正文：按 \n 分行；自动换行（约 54 字符/行）；DemoStrokeFont 19px 带阴影
    // 先计算可见字符数（cutsceneChars < 0 = 全部）
    int reveal = v.cutsceneChars >= 0 ? v.cutsceneChars : 1000000;
    struct LineBuf { std::string s; int start; };
    LineBuf lines[6];
    int nLines = 0;
    {
        std::string cur;
        int curStart = 0;
        int consumed = 0;
        const char* text = v.cutsceneText;
        auto flush = [&]() {
            if (nLines < 6) { lines[nLines].s = cur; lines[nLines].start = curStart; nLines++; }
            curStart = consumed + 1;
            cur.clear();
        };
        for (const char* q = text; *q; ++q, ++consumed) {
            if (*q == '\n') { flush(); continue; }
            // 自动换行：超过 54 字符回退到最近空格
            if ((int)cur.size() >= 54 && *q == ' ') { flush(); continue; }
            cur.push_back(*q);
        }
        if (!cur.empty() || nLines == 0) {
            if (nLines < 6) { lines[nLines].s = cur; lines[nLines].start = curStart; nLines++; }
        }
    }
    const float PX = 19.0f;
    const int LH = 26;
    int totalH = nLines * LH;
    int y0 = 600 - 84 + (76 - totalH) / 2 + 2;   // 底部黑边区域内垂直居中
    int shown = 0;
    for (int li = 0; li < nLines; ++li) {
        const std::string& s = lines[li].s;
        int startIdx = lines[li].start;
        // 可见字符数
        int avail = reveal - startIdx;
        std::string vis;
        if (avail <= 0) vis = "";
        else if (avail >= (int)s.size()) vis = s;
        else vis = s.substr(0, avail);
        shown += (int)vis.size();
        // 居中（按整行宽度定位，已显示部分从左起）
        float lineW = (float)s.size() * DemoStrokeFont::advance(PX);
        int lx = 400 - (int)(lineW * 0.5f);
        if (lx < 24) lx = 24;
        int ly = y0 + li * LH;
        // 阴影（深墨，保证冰白正文在暗带上锐利）
        DemoStrokeFont::get().drawString(r, vis, lx + 2, ly + 2, PX, 2, 4, 10, (int)(A * 82 / 100), 0.0f, 2);
        DemoStrokeFont::get().drawString(r, vis, lx + 1, ly + 1, PX, 2, 4, 10, (int)(A * 90 / 100), 0.0f, 2);
        // 正文（冰白）
        DemoStrokeFont::get().drawString(r, vis, lx, ly, PX, 236, 244, 253, A, 0.0f, 2);
        // 打字机光标：正在显示时末尾小亮块
        if (reveal < 1000000 && avail > 0 && avail < (int)s.size()) {
            int cx = lx + (int)(vis.size() * DemoStrokeFont::advance(PX)) + 1;
            fillR(r, cx, ly + 4, 7, 12, 236, 244, 255, (int)(A * 0.85));
        }
    }
    (void)shown; (void)frame;
}

// 过场相机
struct CutCam { double zoom, fx, fy, ox, oy; };

static inline CutCam cutCameraAt(const ch3::Ch3CutsceneState& cs, int frame, int beat) {
    // 关键帧（frame, zoom, focusX, focusY）— 按 lead 节拍表
    struct Key { double t, z, x, y; };
    static const Key K[] = {
        {0,    1.10, 400, 286},   // 全景：大镜 + 跪地影子 + 布莱萨（crown 顶 ~52）
        {120,  1.12, 397, 284},   // 缓推（beat 1 开始消散）
        {240,  1.14, 393, 282},
        {300,  1.18, 400, 292},   // 镜面开始清亮（280..430）
        {420,  1.30, 400, 306},   // 推向镜与白线（lineOpen 340..500）
        {500,  1.35, 402, 312},   // 白线全开
        {560,  1.38, 404, 318},   // 手穿出（handReach 480..620）
        {620,  1.40, 406, 320},   // 手伸到底
        {660,  1.40, 406, 322},   // 布莱萨伸手（reach 650..800）
        {800,  1.48, 404, 332},   // 几乎相触
        {820,  1.46, 402, 330},   // 镜面合拢 / 碎裂开始（820..980）
        {860,  1.34, 400, 318},
        {900,  1.16, 400, 296},   // 白场（900..1040）
        {980,  1.08, 400, 290},
        {1040, 1.04, 400, 292},   // 余晖：拉回全景
        {1140, 1.02, 400, 294}
    };
    int n = (int)(sizeof(K) / sizeof(K[0]));
    double z = K[0].z, fx = K[0].x, fy = K[0].y;
    double t = (double)frame;
    for (int i = 0; i < n - 1; ++i) {
        if (t >= K[i].t && t <= K[i + 1].t) {
            double u = smooth01((t - K[i].t) / (K[i + 1].t - K[i].t));
            z = lerp(K[i].z, K[i + 1].z, u);
            fx = lerp(K[i].x, K[i + 1].x, u);
            fy = lerp(K[i].y, K[i + 1].y, u);
            break;
        }
        if (t > K[n - 1].t) { z = K[n - 1].z; fx = K[n - 1].x; fy = K[n - 1].y; }
    }
    // 手持呼吸
    double hand = 0.8;
    if (beat == 3 || beat == 4) hand = 1.2;
    if (beat == 5) hand = 1.8;
    if (beat == 6) hand = 0.5;
    double ox = (std::sin(frame * 0.019) * 1.4 + std::sin(frame * 0.045 + 2.0) * 0.7) * hand;
    double oy = (std::sin(frame * 0.023 + 1.0) * 1.1 + std::sin(frame * 0.055) * 0.5) * hand;
    // 震动
    double sh = cs.shake > 0 ? clamp01(cs.shake / 100.0) : 0.0;
    if (sh > 0.0) {
        ox += std::sin(frame * 1.9) * 7.0 * sh + std::sin(frame * 3.1 + 1.0) * 3.5 * sh;
        oy += std::cos(frame * 2.3) * 5.0 * sh + std::sin(frame * 4.1 + 0.5) * 2.5 * sh;
    }
    // 冲击瞬间（shatter 爆点）额外抖
    if (beat == 5) {
        double u = (frame - 800) / 180.0;
        double spike = 0.0;
        if (u > 0.24 && u < 0.42) spike = std::sin((u - 0.24) / 0.18 * ch3::PI);
        if (u > 0.62 && u < 0.80) spike = std::sin((u - 0.62) / 0.18 * ch3::PI);
        ox += std::sin(frame * 2.7) * 8.0 * spike;
        oy += std::cos(frame * 3.3) * 6.0 * spike;
    }
    CutCam c;
    c.zoom = ch3::clampd(z, 1.0, 1.6);
    c.fx = fx;
    c.fy = fy;
    c.ox = ox;
    c.oy = oy;
    return c;
}

// 过场前景（视差系数 0.55 × 相机推拉）：近景立柱/垂幔/拱梁/吊链 + 近景碎镜 + 余晖镶边
static inline void drawCutsceneForeground(SDL_Renderer* r, const ch3::Ch3CutsceneState& cs, int frame, int beat,
                                          const Mood& m, const CutCam& cam, double openT, double shT, double ag) {
    int anim = frame;
    (void)beat;
    double fgz = 1.0 + (cam.zoom - 1.0) * 0.55;
    double ftx = 400.0 - cam.fx * fgz + cam.ox * 1.6;
    double fty = 300.0 - cam.fy * fgz + cam.oy * 1.6;
    Pen fp(r, Xf(ftx, fty, fgz, fgz, 255));
    double warm = clamp01(openT * 0.7 + ag);
    double cl = clamp01(cs.mirrorClear / 100.0);
    Rgb edgeWarm = Rgb{244, 232, 210};   // 象牙（焦点/余晖）
    Rgb edgeCool = Rgb{168, 208, 244};   // 冷银蓝
    // 1) 近景立柱（左右各一；暗影 + 冷银受光内缘 + 冷钢箍 + 倒角）
    for (int side = 0; side < 2; ++side) {
        double x0 = side == 0 ? -46 : 750, x1 = side == 0 ? 58 : 854;
        // 柱身：3 条平涂竖带（暗→亮→暗，代替逐列渐变以省软件填充）
        fillR(r, (int)x0, -30, (int)(x1 - x0), 700, 8, 11, 20, 255);
        fillR(r, (int)(x0 + 14), -30, 26, 700, side == 0 ? 16 : 7, side == 0 ? 21 : 8, side == 0 ? 34 : 16, 255);
        fillR(r, (int)(x0 + 40), -30, 18, 700, side == 0 ? 6 : 16, side == 0 ? 7 : 21, side == 0 ? 14 : 34, 255);
        // 柱身竖向凹槽（2 条，短段）
        for (int k = 0; k < 2; ++k) {
            double fx = side == 0 ? 16 + k * 16.0 : 762 + k * 16.0;
            fillR(r, (int)fx, -30, 5, 700, 5, 7, 13, 180);
            fillR(r, (int)fx + 1, -30, 1, 700, 150, 168, 200, 22);
        }
        // 内缘受光（冷银蓝主光；余晖/白线时转象牙）
        double ix = side == 0 ? 54.0 : 754.0;
        Rgb e = mixRgb(edgeCool, edgeWarm, warm);
        thickA(r, ix, -30, ix, 670, 2.3, e.r, e.g, e.b, (int)(28 + 32 * warm + 10 * cl));
        thickA(r, ix + (side == 0 ? 3 : -3), -30, ix + (side == 0 ? 3 : -3), 670, 1.0, 190, 202, 222, 40);
        // 冷钢箍（三道；不再玫瑰金）
        for (int k = 0; k < 3; ++k) {
            double yy = 150 + k * 180.0;
            fillR(r, side == 0 ? 0 : 760, (int)yy, 58, 12, 18, 23, 34, 255);
            lineA(r, side == 0 ? 0 : 760, yy, side == 0 ? 58 : 808, yy, 124, 140, 162, 108);
            lineA(r, side == 0 ? 0 : 760, yy + 11, side == 0 ? 58 : 808, yy + 11, 10, 12, 20, 235);
            Rgb gc = mixRgb(m.pri, edgeWarm, warm * 0.6);
            ch3::fillDiamond(r, side == 0 ? 42 : 768, yy + 6, 3.6, 3.6, gc.r, gc.g, gc.b, 150);
        }
        // 柱头（画面顶部；冷锡）
        fillR(r, side == 0 ? -40 : 756, -20, 108, 74, 18, 22, 34, 255);
        gradV(r, side == 0 ? -40 : 756, -20, 108, 74, 32, 40, 54, 14, 18, 30, 255);
        lineA(r, side == 0 ? -40 : 756, 5, side == 0 ? 68 : 864, 5, 156, 172, 194, 145);
        lineA(r, side == 0 ? -40 : 756, 54, side == 0 ? 68 : 864, 54, 12, 15, 26, 240);
        lineA(r, side == 0 ? -40 : 756, 52, side == 0 ? 68 : 864, 52, 156, 172, 194, 62);
        ch3::fillDiamond(r, side == 0 ? 16 : 786, 30, 5.6, 7.6, m.pri.r, m.pri.g, m.pri.b, 150);
        ch3::fillDiamond(r, side == 0 ? 16 : 786, 30, 2.4, 3.4, 222, 232, 248, 180);
        // 垂幔（顶部，深紫墨 + 冷银边 + 阴影；替代暗绯红/金边）
        {
            double bx0 = side == 0 ? 26 : 774;
            SDL_Point drap[8] = {{(int)(bx0 - 22), -30}, {(int)(bx0 + 58), -30}, {(int)(bx0 + 54), 96}, {(int)(bx0 + 42), 138},
                                 {(int)(bx0 + 28), 112}, {(int)(bx0 + 16), 148}, {(int)(bx0 + 2), 116}, {(int)(bx0 - 12), 140}};
            polyA(r, drap, 8, 26, 24, 52, 255);
            polyA(r, drap, 8, 0, 0, 0, 84);
            lineA(r, bx0 + 54, 96, bx0 + 42, 138, 150, 166, 190, 140);
            lineA(r, bx0 + 28, 112, bx0 + 16, 148, 150, 166, 190, 124);
            lineA(r, bx0 - 12, 140, bx0 - 2, 112, 150, 166, 190, 110);
            lineA(r, bx0 + 4, 8, bx0 + 2, 100, 116, 108, 166, 78);
            lineA(r, bx0 + 34, 6, bx0 + 30, 104, 116, 108, 166, 70);
            ch3::fillDiamond(r, bx0 + 22, 66, 6.0, 8.6, 150, 166, 190, 160);
            ch3::fillDiamond(r, bx0 + 22, 66, 3.0, 4.4, m.pri.r, m.pri.g, m.pri.b, 165);
            ch3::fillDiamond(r, bx0 + 22, 66, 1.6, 2.4, 222, 232, 248, 175);
        }
    }
    // 2) 顶部拱梁（左右斜梁；中间留空给大镜）
    for (int side = 0; side < 2; ++side) {
        double sx = side == 0 ? -20 : 820;
        double ex = side == 0 ? 236 : 564;
        SDL_Point beam[4] = {{(int)sx, -20}, {(int)(side == 0 ? 90 : 710), -20}, {(int)ex, 76}, {(int)(side == 0 ? 170 : 630), 96}};
        polyA(r, beam, 4, 12, 16, 28, 255);
        polyA(r, beam, 4, 0, 0, 0, 54);
        lineA(r, side == 0 ? 170 : 630, 96, ex, 76, 152, 168, 190, 132);
        lineA(r, side == 0 ? 170 : 630, 99, ex, 79, 10, 13, 24, 230);
        lineA(r, side == 0 ? 90 : 710, -20, side == 0 ? 236 : 564, 76, 152, 168, 190, 88);
        // 梁上冷银饰（3 → 2）
        for (int k = 0; k < 3; ++k) {
            double u = 0.28 + k * 0.24;
            double xx = lerp(side == 0 ? 90 : 710, side == 0 ? 236 : 564, u);
            double yy = lerp(-20.0, 76.0, u) + 22;
            if (k == 1) continue;
            ch3::fillDiamond(r, xx, yy, 4.0, 5.2, 146, 162, 186, 140);
            ch3::fillDiamond(r, xx, yy, 1.8, 2.4, 214, 224, 242, 160);
        }
    }
    // 3) 顶部吊链 + 冰晶坠（近景左上/右上；冷银；余晖时微象牙）
    for (int side = 0; side < 2; ++side) {
        double cx = side == 0 ? 128 : 672;
        thickA(r, cx - (side == 0 ? 40 : -40), -20, cx, 108, 2.4, 10, 13, 22, 235);
        thickA(r, cx - (side == 0 ? 40 : -40), -20, cx, 108, 1.1, 140, 154, 176, 130);
        for (int k = 0; k < 2; ++k) {
            double t = (k + 1) / 3.0;
            double px = lerp(cx - (side == 0 ? 40 : -40), cx, t), py = lerp(-20.0, 108.0, t);
            ellipseRing(r, px, py, 5.0, 3.2, 148, 162, 184, 110, 10);
        }
        double fl = 0.6 + 0.4 * std::sin(anim * 0.08 + side * 1.8);
        ch3::fillDiamond(r, cx, 122, 5.8, 13.6, 150, 196, 230, 162);
        ch3::fillDiamond(r, cx - 1.4, 118, 2.6, 7.0, 216, 230, 248, 185);
        glowR(r, cx, 122, 22, 132, 184, 226, (int)(24 * fl));
        if (ag > 0.02) glowR(r, cx, 122, 24, 244, 232, 208, (int)(20 * ag));
    }
    // 4) 近景地板唇（下缘暗带 + 冷银线 + 虚焦反光；余晖/白线时象牙）
    {
        fillR(r, -40, 548, 880, 18, 4, 6, 12, 255);
        fillR(r, -40, 566, 880, 62, 2, 4, 8, 255);
        fillR(r, -40, 548, 880, 3, 162, 178, 202, (int)(46 + 40 * warm));
        fillR(r, -40, 551, 880, 6, 2, 2, 6, 190);
        for (int k = 0; k < 8; ++k) {
            double xx = 60 + k * 96.0 + std::sin(anim * 0.03 + k) * 10;
            fillAdd(r, (int)xx, 554, 44, 8, 240, 230, 208, (int)(4 + 9 * ag + 4 * openT));
        }
        // 两角虚焦晶簇
        for (int side = 0; side < 2; ++side) {
            double cx = side == 0 ? 30 : 770;
            for (int k = 0; k < 3; ++k) {
                double xx = cx + (side == 0 ? k * 14 : -k * 14), yy = 556 - k * 9;
                ch3::fillDiamond(r, xx, yy, 9 - k * 2, 12 - k * 2, 10, 14, 26, 225);
                ch3::fillDiamond(r, xx - 1.5, yy - 1.5, 5 - k, 7 - k * 0.6, 132, 174, 214, 68);
                ch3::fillDiamond(r, xx - 2, yy - 2, 2.2, 3.0, 198, 212, 232, 88);
                glowR(r, xx, yy, 15, 126, 184, 226, 8);
            }
        }
    }
    // 5) 近景大碎镜（碎裂段；冷银 + 少量象牙；在一切之上、带运动模糊感）
    if (shT > 0.04) {
        for (int i = 0; i < 9; ++i) {
            double u = hash01((unsigned)(i * 53 + 3));
            double v = hash01((unsigned)(i * 59 + 7));
            double sp = 0.6 + 1.1 * v;
            double x = 400 + (u - 0.5) * 860 * (0.28 + 0.72 * shT) + std::sin(i * 2.3 + anim * 0.05) * 26;
            double y = 300 + (v - 0.5) * 480 + (1 - shT) * 100 - easeOut(shT) * (70 * sp) + shT * 42 * sp;
            double a = clamp01((1 - shT * 0.6) * (0.45 + 0.55 * std::sin(anim * 0.12 + i * 1.7)));
            double rot = anim * 0.035 * (i % 2 ? 1 : -1) + i * 0.9;
            double sz = 9.0 + (i % 4) * 5.5;
            double lx[4] = {0, 0.9, 0.15, -0.85}, ly[4] = {-1.05, -0.15, 0.95, 0.5};
            // 拖影
            lineAdd(r, x - 44 * sp, y - 20 * sp, x, y, 212, 226, 246, (int)(100 * a));
            polyRot(r, x + 3, y + 4, lx, ly, 4, rot, sz, 2, 3, 8, (int)(190 * a));
            polyRot(r, x, y, lx, ly, 4, rot, sz * 0.92, 18, 22, 38, (int)(230 * a));
            polyRot(r, x, y, lx, ly, 4, rot, sz * 0.6, (i % 3 == 0) ? 236 : 190, (i % 3 == 0) ? 240 : 208, (i % 3 == 0) ? 250 : 238, (int)(145 * a));
            polyRot(r, x, y, lx, ly, 4, rot, sz * 0.36, 244, 248, 255, (int)(205 * a));
            if (i % 3 == 0) starR(r, (int)x, (int)y, 5 + (i % 2) * 2, 232, 240, 254, (int)(160 * a));
            if (i % 4 == 1) glowR(r, x, y, 15, 150, 176, 218, (int)(18 * a));
        }
    }
    // 6) 画面边缘压暗（前景框感，不遮中心）
    {
        for (int k = 0; k < 8; ++k) {
            fillR(r, k * 4, 0, 4, H, 2, 2, 6, 26 - k * 3);
            fillR(r, W - 4 - k * 4, 0, 4, H, 2, 2, 6, 26 - k * 3);
        }
    }
}

// ===========================================================================
// 10. 公开 API：drawCutscene（PH_ENDING）
// ===========================================================================
static inline void drawCutscene(SDL_Renderer* r, const Font& font, const ch3::Ch3View& v) {
    if (!r) return;
    const ch3::Ch3CutsceneState* csp = v.cutscene;
    ch3::Ch3CutsceneState dummy;
    const ch3::Ch3CutsceneState& cs = csp ? *csp : dummy;
    int frame = cs.frame;
    int beat = cs.beat;
    int anim = v.animTimer;
    int phase = 2;
    Mood m = moodFor(phase, false, 0.5);
    // 过场整体调色：影子段深紫 → 镜清亮后冷银蓝/冰 → 余晖冷银蓝/象牙（不再是暖金/绯红）
    double cl = clamp01(cs.mirrorClear / 100.0);
    double shT = clamp01(cs.shatter / 100.0);
    double ag = clamp01(cs.afterglow / 100.0);
    m.pri = mixRgb(Rgb{112, 102, 196}, Rgb{178, 208, 238}, clamp01(cl * 0.85 + ag * 0.7));
    m.sec = mixRgb(Rgb{92, 84, 148}, Rgb{150, 180, 214}, clamp01(cl * 0.6));
    m.hi = mixRgb(Rgb{226, 230, 250}, Rgb{246, 249, 255}, clamp01(cl * 0.8));
    m.warm = Rgb{240, 228, 204};   // 焦点象牙/香槟（白线 / 手 / 余晖）
    m.energy = 0.35;

    // ---- 渲染目标：场景 → 后处理 ----
    static SDL_Texture* sScene = nullptr;
    static SDL_Renderer* sR = nullptr;
    if (sR != r) { sScene = nullptr; sR = r; }
    if (!sScene) {
        sScene = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, W, H);
#if SDL_VERSION_ATLEAST(2,0,12)
        if (sScene) SDL_SetTextureScaleMode(sScene, SDL_ScaleModeLinear);
#endif
    }
    if (!sScene) return;
    SDL_Texture* outer = SDL_GetRenderTarget(r);
    SDL_BlendMode prevBlend;
    SDL_GetRenderDrawBlendMode(r, &prevBlend);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

    // ---- 时间/状态推导（完全信任 lead 驱动的 cutscene 计数器）----
    // lead 时间轴（1140 帧）：darkDissolve 0→15→100（0..300）；eyeOpen 0→100（0..70）→0（150..230）；
    // mirrorClear 0→100（280..430）→20（800..900）；lineOpen 0→100（340..500）→0（820..940）；
    // handReach 0→100（480..620）→0（820..920）；reach 0→100（650..800）→70（820..900）；
    // shatter 0→100（820..980）；flashWhite 0→255（840..900）→255（900..1040）→0（1040..1120）；
    // fadeBlack 0→255（1040..1120）；afterglow 0→100（1040..1140）。
    int bStart = end::BEAT_T[ch3::clampi(beat, 0, 6)];
    int bEnd = end::BEAT_T[ch3::clampi(beat, 0, 6) + 1];
    double bt = clamp01((double)(frame - bStart) / (double)std::max(1, bEnd - bStart));
    double openT = clamp01(cs.lineOpen / 100.0);
    double closeT = 0.0;   // 由 lineOpen / mirrorClear / shatter 计数器自然表达
    double handT = clamp01(cs.handReach / 100.0);
    double reachT = clamp01(cs.reach / 100.0);
    double dvT = clamp01(cs.darkDissolve / 100.0);
    double eyeT = clamp01(cs.eyeOpen / 100.0);
    double crackT = clamp01(cs.crack / 100.0);
    double f = (double)frame;

    // 角色位置/姿态
    CutBryssa hero;
    hero.wave = anim * 0.06;
    hero.glow = clamp01(0.3 + 0.7 * cl);
    hero.y = 470;
    if (beat <= 0) {
        hero.x = 486;
        hero.reach = 0.06;
    } else if (beat == 1) {
        hero.x = lerp(486, 474, smooth01(bt));
        hero.reach = 0.10 + 0.08 * smooth01(bt);
    } else if (beat == 2) {
        hero.x = lerp(474, 452, smooth01(bt));
        hero.reach = 0.12 + 0.14 * smooth01(bt) + 0.16 * handT;
    } else if (beat == 3) {
        hero.x = lerp(452, 434, smooth01(bt));
        hero.reach = 0.16 + 0.34 * handT;
    } else if (beat == 4) {
        hero.x = lerp(434, 386, smooth01(bt));
        hero.reach = 0.34 * handT + 0.66 * reachT;
        hero.kneel = 0.10 * reachT;
    } else if (beat == 5) {
        double e = clamp01((f - 806.0) / 96.0);
        hero.x = 386 + 56 * smooth01(e);
        hero.reach = 0.34 * handT + 0.66 * reachT;
        hero.kneel = 0.10 + 0.42 * smooth01(clamp01((f - 824.0) / 96.0));
        hero.recoil = smooth01(clamp01((f - 824.0) / 76.0));
    } else {
        hero.x = 442;
        hero.reach = 0.26;
        hero.kneel = 0.52;
        hero.alpha = clamp01(1.0 - seg01(0.15, 0.75, bt) * 0.88);
    }
    hero.reach = clamp01(hero.reach);

    // 相机
    CutCam cam = cutCameraAt(cs, frame, beat);
    double camScale = cam.zoom;
    double tx = 400.0 - cam.fx * cam.zoom + cam.ox;
    double ty = 300.0 - cam.fy * cam.zoom + cam.oy;
    Xf wxf(tx, ty, cam.zoom, cam.zoom, 255);
    Pen wp(r, wxf);

    // 闪光 / 淡出：完全由 lead 驱动（flashWhite: 840→900 升到 255，保持到 1040，1040→1120 退去；
    // fadeBlack: 1040→1120 升到 255；afterglow: 1040→1140）
    double flash = clamp01(cs.flashWhite / 255.0);
    double fade = clamp01(cs.fadeBlack / 255.0);

    // ---- 场景/后处理裁剪（纯性能；不改变任何可见结果）----
    // fullWash: 白场（flashWhite≈255）或黑场（fadeBlack≈255）100% 覆盖画面 → 世界层完全不可见，整段跳过
    // skipPost: 白场/淡黑覆盖较重时后处理（bloom/色散/模糊/暗角/颗粒）不可见 → 跳过，只把场景合成到外层
    bool fullWash = (flash >= 0.995) || (fade >= 0.995);
    // 后处理/前景只在白场或淡黑已把画面压到几乎不可见时跳过（余晖段保留暗角/颗粒/色散，保持余晖质感）
    bool skipPost = (flash > 0.86) || (fade > 0.72);
    bool cullFg = (flash > 0.86) || (fade > 0.72);

    // ---- 开始绘制场景到 sScene ----
    if (!fullWash) {
    SDL_SetRenderTarget(r, sScene);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

    // 1) 大厅环境（世界坐标，带相机）
    // 环境随白场/余晖提亮
    drawCutsceneHall(wp, cs, frame, beat, m, v, hero, openT, closeT, shT, handT, reachT);
    // 镜面清亮的冷光洒进大厅（beat 2 早段：镜面由暗转银时厅堂随之微微提亮；白线裂开后让位给开口）
    {
        double clearLift = smooth01(cl) * clamp01(1.0 - openT * 2.6);
        if (clearLift > 0.01) fillAdd(r, 0, 44, W, H - 128, 124, 150, 190, (int)(180 * clearLift));
    }

    // 2) 大镜：背板 → 玻璃+镜内画面（裁剪）→ 镜框雕饰 → 手 → 碎片
    double mcx = 400, mcy = 234, mw = 372, mh = 280;
    double gx, gy, gw, gh;
    mirrorGlassRect(mcx, mcy, mw, mh, gx, gy, gw, gh);
    MirrorFx mfx;
    mfx.pri = m.pri; mfx.sec = m.sec; mfx.hi = m.hi; mfx.warm = m.warm; mfx.anim = anim;
    mfx.glow = 0.24 + 0.44 * cl + 0.24 * ag;
    mfx.crack = crackT;
    mfx.bleed = clamp01(crackT * 0.9);
    mfx.ripples = clamp01(0.2 + 0.5 * cl + 0.5 * (beat >= 4 ? 1.0 : 0.0));
    mfx.ripples = clamp01(mfx.ripples);

    // 镜框背板（底座 + 外八边形暗底 + 外缘）
    drawMirrorFrameBack(r, wp.X(mcx), wp.Y(mcy), mw * camScale, mh * camScale, mfx, true);

    // 玻璃底（深色）+ 镜内画面
    {
        double sx0 = wp.X(gx), sy0 = wp.Y(gy), sw = gw * camScale, sh = gh * camScale;
        // beat>=2 时下面的镜中倒影分支不画，随后 drawCutsceneMirrorInterior() 第一笔就是同一矩形的
        // 不透明 gradV（14,16,34 → 4,4,12），所以这层底渐变在 beat>=2 完全被覆盖，可跳过。
        if (beat <= 1) gradV(r, (int)sx0, (int)sy0, (int)sw, (int)sh, 10, 10, 24, 4, 4, 12, 255);
        // 镜内全画面（裁剪）
        SDL_Rect clip = {(int)sx0, (int)sy0, (int)sw, (int)sh};
        SDL_RenderSetClipRect(r, &clip);
        // 镜中倒影：跪地的镜之布莱萨（随清亮/消散淡去）
        if (beat <= 1 && cl < 0.55) {
            double ra = clamp01(1.0 - cl / 0.55) * (beat == 0 ? 0.92 : 0.92 * (1.0 - clamp01(cs.darkDissolve / 100.0)));
            if (ra > 0.02) {
                BossVisual rb;
                rb.x = 336; rb.y = 300; rb.scale = 0.92; rb.phase = 2; rb.wave = anim * 0.05; rb.enrage = 1.0; rb.glow = 1.0;
                rb.spawn = ra;
                rb.shards = 0.18;
                rb.glass = 0.62;
                rb.pose.wave = anim * 0.05;
                rb.pose.kneel = 0.9;
                rb.pose.bow = 0.42;
                rb.pose.eye = clamp01(cs.eyeOpen / 100.0) * 0.75;
                rb.pose.crack = clamp01(crackT * 0.8 + 0.2);
                rb.pose.armR = 0.12; rb.pose.armL = 0.55;
                drawMirrorBryssa(r, rb, m, false);
                // 镜面横向波纹压过倒影
                for (int k = 0; k < 5; ++k) {
                    double yy = 210 + k * 26 + std::sin(anim * 0.07 + k) * 5;
                    lineA(r, gx, yy, gx + gw, yy, 170, 180, 230, (int)(34 * ra));
                }
            }
        }
        drawCutsceneMirrorInterior(wp, gx, gy, gw, gh, cs, frame, beat, m, openT, closeT, anim);
        // 镜内飘落的碎镜/光粒
        for (int i = 0; i < 10; ++i) {
            double u = hash01((unsigned)(i * 43 + 13));
            double v = std::fmod(hash01((unsigned)(i * 47 + 17)) + anim * 0.002 * (1 + i % 3), 1.0);
            double px = gx + u * gw, py = gy + v * gh;
            double tw = 0.5 + 0.5 * std::sin(anim * 0.1 + i * 1.9);
            fillR(r, (int)wp.X(px), (int)wp.Y(py), 2, 2, 255, 244, 222, (int)(60 + 90 * tw));
        }
        SDL_RenderSetClipRect(r, nullptr);
    }

    // 镜框雕饰
    drawMirrorFrameTrim(r, wp.X(mcx), wp.Y(mcy), mw * camScale, mh * camScale, mfx);

    // 镜框边缘溢出的光（镜清亮 / 白线 / 余晖）
    {
        double gl = clamp01(cl * 0.8 + openT * 0.5 + ag * 0.8);
        if (gl > 0.02) {
            glowR(r, wp.X(mcx), wp.Y(mcy), mw * camScale * 0.70, 176, 206, 240, (int)(34 * gl));
            glowR(r, wp.X(mcx), wp.Y(mcy), mw * camScale * 0.40, 246, 238, 220, (int)(22 * gl));
        }
    }

    // 3) 镜中之手（穿过白线伸向布莱萨）——世界坐标，位于镜框之上；随开口/闭合而出现/回缩
    double palmWX = 0, palmWY = 0, tipWX = 0, tipWY = 0;
    {
        double handA = clamp01(handT * 1.25) * (1.0 - closeT * 1.15);
        handA = clamp01(handA);
        // 手从镜中探出：先出现在开口内（小），再向前伸（大）
        if (handA > 0.01) {
            // 手在镜面上的“穿出”光源
            glowR(r, wp.X(401), wp.Y(250 + 98 * easeOut(clamp01(handT)) * 0.3), 54, 248, 236, 212, (int)(34 * handA));
            drawMarthasHand(wp, handT, handA, clamp01(handT), anim, m, palmWX, palmWY, tipWX, tipWY);
        }
    }

    // 4) 碎裂后的镜面破洞 + 碎镜飞片（裂纹由镜内层绘制，已在裁剪内）
    // 碎裂后：镜面破洞（暗） + 镜框仍在 + 飞片
    if (shT > 0.02) {
        double st = clamp01(shT);
        // 镜框内部玻璃破开：先画破碎的黑暗洞口（保留部分残片）
        double bw = gw * camScale, bh = gh * camScale;
        // 破洞从中心向外扩大
        double holeW = bw * (0.18 + 0.72 * easeOut(st));
        double holeH = bh * (0.14 + 0.68 * easeOut(st));
        // 黑底（洞）
        {
            double hx = wp.X(mcx), hy = wp.Y(mcy + gh * 0.06);
            SDL_Point hole[14];
            int n = 14;
            for (int i = 0; i < n; ++i) {
                double a = 2.0 * ch3::PI * i / n;
                double rr = 0.78 + 0.36 * hash01((unsigned)(i * 7 + 3));
                hole[i].x = (int)(hx + std::cos(a) * holeW * 0.5 * rr);
                hole[i].y = (int)(hy + std::sin(a) * holeH * 0.5 * rr);
            }
            polyA(r, hole, n, 2, 2, 6, (int)(255 * clamp01(st * 1.6)));
            // 洞底残留冷银/象牙光（另一侧的光透进来）
            glowR(r, hx, hy, 104 * (1 - st * 0.5), 182, 208, 242, (int)(72 * (1 - st * 0.7)));
            glowR(r, hx, hy, 54 * (1 - st * 0.5), 246, 236, 214, (int)(46 * (1 - st * 0.7)));
            // 洞缘的破玻璃锯齿
            for (int i = 0; i < n; ++i) {
                double a = 2.0 * ch3::PI * i / n;
                double rr = 0.78 + 0.36 * hash01((unsigned)(i * 7 + 3));
                double hx2 = hx + std::cos(a) * holeW * 0.5 * rr;
                double hy2 = hy + std::sin(a) * holeH * 0.5 * rr;
                double a2 = 2.0 * ch3::PI * (i + 1) / n;
                double rr2 = 0.78 + 0.36 * hash01((unsigned)((i + 1) * 7 + 3));
                double hx3 = hx + std::cos(a2) * holeW * 0.5 * rr2;
                double hy3 = hy + std::sin(a2) * holeH * 0.5 * rr2;
                lineAdd(r, hx2, hy2, hx3, hy3, 224, 236, 254, (int)(205 * clamp01(st * 1.5)));
                lineAdd(r, hx2, hy2, hx2 + std::cos(a) * 14, hy2 + std::sin(a) * 14, 200, 220, 248, (int)(140 * clamp01(st * 1.5)));
            }
        }
        // 碎镜飞片
        drawCutsceneShards(wp, gx, gy, gw, gh, st, frame, m, anim);
    }

    // 5) 环境大气（光柱/浮尘/余晖）——在角色之前还是之后？浮尘在角色之上更亮；光柱在角色之下。这里在角色之前画光柱，在角色之后画浮尘。
    // （简化：整体在角色之前画，后面再补前景余屑）
    drawCutsceneAtmos(wp, cs, frame, m, ag * 0.7, closeT);

    // 6) 镜像布莱萨（跪地 / 消散）——世界坐标；只到 beat 1 末
    if (beat <= 1) {
        double alpha = 1.0;
        double diss;
        double bow;
        if (beat == 0) {
            // 跪地、睁眼（eyeOpen 0→100 于 0..70）、裂纹渐显（crack 0→22）、刚起微尘（darkDissolve 0→15）
            diss = clamp01(dvT / 0.15) * 0.10;
            bow = 0.62 + 0.24 * (1.0 - eyeT);
            alpha = 1.0;
        } else {
            // 消散：darkDissolve 15→100（120..300）；eyeOpen 100→0（150..230）；最后 45% 淡出
            diss = dvT;
            bow = 0.66 + 0.22 * (1.0 - eyeT);
            alpha = 1.0 - clamp01((bt - 0.55) / 0.45) * 0.92;
        }
        if (alpha > 0.01) {
            BossVisual bv;
            bv.x = 336.0 + (beat == 1 ? 5.0 * bt : 0.0);
            bv.y = 472.0;
            bv.scale = 1.13;
            bv.shards = beat == 0 ? 0.34 : 0.26;
            bv.glass = beat == 0 ? clamp01(0.22 + dvT * 1.2 + crackT * 0.5) : clamp01(0.28 + dvT * 1.05);
            bv.phase = 2;
            bv.wave = anim * 0.05;
            bv.enrage = 1.0;
            bv.glow = beat == 0 ? 0.85 : (1.0 - 0.4 * clamp01(bt));
            bv.spawn = 1.0;
            bv.pose.wave = anim * 0.05;
            bv.pose.kneel = 0.9;
            bv.pose.bow = bow * 0.62;
            bv.pose.eye = clamp01(eyeT * 1.25) * (0.78 + 0.22 * std::sin(anim * 0.1));
            bv.pose.crack = clamp01(crackT * 1.5 + 0.22);
            bv.pose.dissolve = beat == 0 ? clamp01(dvT * 2.0) : diss;
            bv.pose.open = bv.pose.dissolve;
            bv.pose.alpha = alpha;
            bv.pose.armR = 0.12;
            bv.pose.armL = 0.55;   // 左手撑膝
            bv.pose.lean = std::sin(anim * 0.04) * 1.2 - (beat == 1 ? 2.0 * clamp01(bt) : 0.0);
            bv.pose.flash = 0.0;
            // 她身后/脚下的冷银 + 克制绯红气场（与布莱萨的冷青形成对比，不洗粉）
            if (eyeT > 0.02 || beat == 1) {
                double aura = clamp01(beat == 0 ? 0.6 + 0.4 * eyeT : 0.95 * (1.0 - clamp01((bt - 0.55) / 0.45)));
                // 冷银镜光从背后托出剪影 + 绯紫暗焰在脚下
                glowR(r, wp.X(336), wp.Y(398), 84 + 16 * std::sin(anim * 0.08), 160, 196, 240, (int)(34 * aura));
                glowR(r, wp.X(336), wp.Y(444), 92 + 20 * std::sin(anim * 0.08), 184, 52, 74, (int)(34 * aura));
                glowR(r, wp.X(336), wp.Y(430), 54, 104, 84, 176, (int)(36 * aura));
            }
            drawMirrorBryssa(r, bv, m, true);
            // 从她身体裂缝射出的光（转玻璃/光的预兆；随 eyeOpen / crack / darkDissolve 增长）
            {
                double li = clamp01(0.25 + 0.45 * eyeT + 0.5 * dvT);
                int rays = 6 + (int)(dvT * 5.0);
                for (int i = 0; i < rays; ++i) {
                    double a = -2.6 + i * (5.2 / rays) + std::sin(anim * 0.05 + i) * 0.12;
                    double sx = 336 + std::cos(a) * 12, sy = 432 + std::sin(a) * 16;
                    double len = (18 + 34 * hash01((unsigned)(i * 13 + 3))) * (0.5 + 0.8 * li);
                    double ex = sx + std::cos(a) * len, ey = sy + std::sin(a) * len * 0.9;
                    double tw = 0.6 + 0.4 * std::sin(anim * 0.11 + i * 1.9);
                    lineAdd(r, wp.X(sx), wp.Y(sy), wp.X(ex), wp.Y(ey), 238, 240, 252, (int)((96 + 80 * li) * tw));
                    if (i % 2 == 0) starR(r, (int)wp.X(ex), (int)wp.Y(ey), 3 + (int)(3 * li), 246, 248, 255, (int)(190 * tw));
                }
            }
            // 碎成银光（beat 1）：从她身体升起/被镜吸走的光片（暗紫 → 冷银白）
            if (diss > 0.02) {
                int ns = 12;
                for (int i = 0; i < ns; ++i) {
                    double u = hash01((unsigned)(i * 23 + 3));
                    double v = hash01((unsigned)(i * 29 + 7));
                    double ph = clamp01(diss * 1.35 - u * 0.45);
                    if (ph <= 0.0) continue;
                    double drift = (double)(i % 3 - 1) * 26.0 * ph;
                    double xx = 344 + (u - 0.5) * 46 + std::sin(anim * 0.05 + i) * 16 * ph + drift * 0.3;
                    double yy = 470 - 10 - v * 78 - ph * (40 + 50 * v);
                    double tw = 0.5 + 0.5 * std::sin(anim * 0.14 + i * 1.7);
                    double sa = clamp01(ph) * (1.0 - clamp01(diss * 0.55)) * (0.45 + 0.55 * tw);
                    double lx[4] = {0, 0.9, 0, -0.9}, ly[4] = {-1.3, 0, 1.3, 0};
                    // 由暗紫 → 冷银白（随 ph 变亮）
                    int cr = ilerp(110, 240, ph), cg = ilerp(88, 246, ph), cb = ilerp(164, 252, ph);
                    polyRot(r, wp.X(xx), wp.Y(yy), lx, ly, 4, anim * 0.06 + i, (3.0 + 5.5 * u) * camScale, cr, cg, cb, (int)(235 * sa));
                    if (i % 3 == 0) glowR(r, wp.X(xx), wp.Y(yy), 9, 222, 232, 248, (int)(38 * sa));
                }
                // 暗影余烬（未被净化的残片，迅速熄灭）
                if (beat == 1 && bt < 0.6) {
                    for (int i = 0; i < 8; ++i) {
                        double u = hash01((unsigned)(i * 41 + 9));
                        double v = hash01((unsigned)(i * 43 + 11));
                        double xx = 344 + (u - 0.5) * 52;
                        double yy = 470 - v * 76 - bt * 38;
                        double sa = (1.0 - clamp01(bt / 0.6)) * (0.4 + 0.6 * std::sin(anim * 0.16 + i));
                        fillR(r, (int)wp.X(xx), (int)wp.Y(yy), 2, 2, 40, 24, 60, (int)(170 * clamp01(sa)));
                    }
                }
            }
        }
    }

    // 7) 真实布莱萨（象牙白 + 青蓝目镜 + 长围巾）——站在大厅里，向镜中的玛莎伸手
    if (hero.alpha > 0.01) {
        // 地面倒影
        {
            FigureStyle HS = heroStyle(m);
            Pose hp;
            hp.wave = hero.wave;
            hp.armR = 0.1;
            hp.handRaise = 0.0;
            hp.kneel = hero.kneel;
            double reflA = 0.38 * hero.alpha;
            drawFigureReflection(r, wp.X(hero.x), wp.Y(hero.y + 2), 86.0 * camScale, HS, hp, 0, reflA, 0.5 + 0.5 * (beat >= 4 ? 1.0 : 0.0), anim);
        }
        // 人物
        {
            FigureStyle HS = heroStyle(m);
            Pose hp;
            hp.wave = hero.wave;
            hp.kneel = hero.kneel;
            hp.bow = clamp01(hero.kneel * 0.6);
            // 伸手：随 hero.reach（由 handReach / reach 计数器推导）
            double hr = hero.reach;
            hp.handRaise = clamp01(hr);
            // 手在张开时稍微靠近玛莎（整体前倾）
            hp.lean = hp.handRaise * 3.0 - hero.recoil * 4.0;
            hp.armL = 0.18 + 0.25 * hp.handRaise;
            hp.cannon = false;
            hp.eye = 0.9 + 0.1 * std::sin(anim * 0.07);
            hp.alpha = hero.alpha;
            hp.flash = 0.0;
            // 白线/玛莎的手照亮她
            hp.crack = 0.0;
            Xf hx(hero.x, hero.y, hero.scale, hero.scale, 255);
            Pen pp(r, Xf(tx, ty, camScale, camScale, 255));
            // 用世界→屏幕的 Pen 结合人物局部坐标：先算世界坐标，再用带相机笔绘制
            {
                // 把人物放到世界坐标：构造一个“先平移人物、再相机”的复合变换
                Xf fig;
                fig.tx = tx + hero.x * camScale;
                fig.ty = ty + hero.y * camScale;
                fig.sx = hero.scale * 0.99 * camScale;
                fig.sy = hero.scale * 0.99 * camScale;
                fig.alpha = 255;
                Pen fp(r, fig);
                drawFigure(fp, HS, hp, 0);
                // 伸出的手部光晕
                if (hp.handRaise > 0.15) {
                    double shX = 15, shY = -60;
                    double ang = lerp(0.9, -1.28, clamp01(hp.handRaise));
                    double elX = shX + std::cos(ang) * 15.0, elY = shY + std::sin(ang) * 16.0;
                    double ang2 = lerp(0.8, -1.05, clamp01(hp.handRaise));
                    double hdX = elX + std::cos(ang2) * 21.0, hdY = elY + std::sin(ang2) * 21.0;
                    glowR(r, fp.X(hdX), fp.Y(hdY), 16, 196, 240, 252, (int)(18 + 18 * hp.handRaise));
                    ellipseRing(r, fp.X(hdX), fp.Y(hdY), 12, 12, 182, 236, 250, (int)(46 * hp.handRaise), 22);
                }
            }
            (void)pp;
        }
    }

    // 8) 手与手之间的光丝 / 触碰瞬间（beat 4 末接近触碰）
    if (beat == 4 || beat == 5) {
        double near = (beat == 4) ? clamp01((bt - 0.45) / 0.55) : 1.0 - clamp01(bt * 1.4);
        if (near > 0.01) {
            // 布莱萨指尖近似位置（世界坐标）：手举起时在人物左上方
            double bhx = hero.x + 31, bhy = hero.y - 97;
            if (handT > 0.01 && (beat == 4 || beat == 5)) {
                double ddx = bhx - tipWX, ddy = bhy - tipWY;
                double dl = std::sqrt(ddx * ddx + ddy * ddy);
                double gap = clamp01((dl - 6.0) / 46.0);
                double touch = 1.0 - gap;
                if (touch > 0.02) {
                    // 指尖之间的光点/电弧（象牙焦点；4 → 3 道）
                    glowR(r, wp.X((bhx + tipWX) * 0.5), wp.Y((bhy + tipWY) * 0.5), 16 + 18 * touch, 250, 234, 204, (int)(62 * touch * near));
                    for (int k = 0; k < 3; ++k) {
                        double t = (k + 1) / 4.0;
                        double xx = tipWX + (bhx - tipWX) * t + (hash01((unsigned)(k * 17 + 3), (unsigned)(frame / 3)) - 0.5) * 8;
                        double yy = tipWY + (bhy - tipWY) * t + (hash01((unsigned)(k * 19 + 5), (unsigned)(frame / 3)) - 0.5) * 8;
                        lineAdd(r, wp.X(xx), wp.Y(yy), wp.X(xx + 2), wp.Y(yy - 2), 252, 240, 216, (int)(190 * touch * near));
                        if (k % 2 == 0) starR(r, (int)wp.X(xx), (int)wp.Y(yy), 3, 252, 244, 224, (int)(200 * touch * near));
                    }
                }
            }
        }
    }

    // 9) 前景：飘散碎镜/光屑（碎镜爆散时；34 → 20；冷银）
    if (shT > 0.05) {
        for (int i = 0; i < 20; ++i) {
            double u = hash01((unsigned)(i * 53 + 3));
            double v = hash01((unsigned)(i * 59 + 7));
            double sp = 0.5 + 1.0 * v;
            double x = 400 + (u - 0.5) * 700 * (0.3 + 0.7 * shT) + std::sin(i * 2.3 + anim * 0.05) * 20;
            double y = 300 + (v - 0.5) * 400 + (1 - shT) * 80 - easeOut(shT) * (60 * sp) + shT * 40 * sp;
            double a = (1 - shT * 0.65) * (0.4 + 0.6 * std::sin(anim * 0.12 + i * 1.7));
            double lx[4] = {0, 0.85, 0, -0.85}, ly[4] = {-1.25, 0, 1.25, 0};
            polyRot(r, x, y, lx, ly, 4, anim * 0.03 * (i % 2 ? 1 : -1) + i, 4.0 + (i % 4) * 2.5, 228, 238, 254, (int)(170 * clamp01(a)));
        }
    }

    // 9b) 前景视差框景（近景立柱/垂幔/拱梁/吊链/近景碎镜；白场/淡黑覆盖较重时裁掉）
    if (!cullFg) drawCutsceneForeground(r, cs, frame, beat, m, cam, openT, shT, ag);

    // 10) 场景整体调色：白线/镜光让画面轻微提亮（冷银，克制）
    {
        double lift = clamp01(cl * 0.4 + openT * 0.25 + ag * 0.5);
        if (lift > 0.01) {
            fillAdd(r, 0, 0, W, H, 180, 202, 240, (int)(1 + 3 * lift));
        }
    }

    // ---- 后处理：把 sScene 合成到外层并做 bloom / 色散 / 模糊 / 暗角 / 颗粒 ----
    SDL_SetRenderTarget(r, outer);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    SDL_RenderCopy(r, sScene, nullptr, nullptr);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

    if (!skipPost) {
    // bloom：克制的冷银/象牙镜光溢出（避免把驾驶舱/人物洗白；也不再是暖金泛光）
    {
        int strength = 4 + (int)(cl * 3 + openT * 2 + ag * 3);
        Ch2EndFX::bloom(r, sScene, strength, 220, 230, 246);
    }
    // 色散：白线展开 / 碎裂时
    {
        double ca = 0.0;
        if (beat == 5) ca = 1.2 + 1.8 * std::sin(bt * ch3::PI);
        if (beat == 4) ca = 0.8 * clamp01((bt - 0.6) / 0.4);
        if (beat == 6) ca = 1.0 * (1 - clamp01(bt * 1.5));
        if (ca > 0.05) Ch2EndFX::chromatic(r, sScene, ca);
    }
    // 径向模糊：碎裂爆点（shift）
    if (beat == 5) {
        double u = bt;
        if (u > 0.22 && u < 0.40) Ch2EndFX::radialBlur(r, sScene, 400, 300, 14.0 * std::sin((u - 0.22) / 0.18 * ch3::PI), 6);
        if (u > 0.58 && u < 0.76) Ch2EndFX::radialBlur(r, sScene, 400, 300, 20.0 * std::sin((u - 0.58) / 0.18 * ch3::PI), 7);
    }
    // 暗角（过场压暗）
    {
        int vig = 110;
        if (beat == 3 || beat == 4) vig = 100;
        if (beat >= 5) vig = 116;
        Ch2EndFX::vignetteBaked(r, vig, 4, 4, 12);   // 逐帧同 strength/color：预烘焙副本，省去每帧 color/alpha mod
    }
    // 胶片颗粒
    Ch2EndFX::grain(r, anim, 10 + (int)(5 * shT));
    } // !skipPost
    } else {
        // 全屏白场/黑场：世界层与后处理都不可见，直接黑底 + 覆盖层
        SDL_SetRenderTarget(r, outer);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderClear(r);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    }

    // ---- 电影黑边：开场滑入；字幕区加高 ----
    double barT = clamp01(frame / 22.0);
    {
        int topBar = (int)(44 * smooth01(barT));
        int botBar = (int)(84 * smooth01(barT));
        if (topBar > 0) {
            fillR(r, 0, 0, W, topBar, 0, 0, 0, 248);
            lineA(r, 0, topBar, W, topBar, 132, 154, 178, 46);
            lineA(r, 0, topBar + 1, W, topBar + 1, 0, 0, 0, 120);
        }
        if (botBar > 0) {
            fillR(r, 0, H - botBar, W, botBar, 0, 0, 0, 248);
            lineA(r, 0, H - botBar, W, H - botBar, 132, 154, 178, 46);
            lineA(r, 0, H - botBar - 1, W, H - botBar - 1, 0, 0, 0, 120);
            // 字幕区顶部极淡冷银晕（干净暗带，正文冰白）
            gradV(r, 0, H - botBar - 22, W, 22, 0, 0, 0, 0, 0, 0, 0);
            fillAdd(r, 0, H - botBar, W, 2, 180, 204, 236, 12);
        }
        // 顶部极细的冷银镜宫花纹线（不再暖金）
        if (topBar >= 44) {
            lineA(r, 30, 18, 150, 18, 150, 172, 196, 90);
            lineA(r, 650, 18, 770, 18, 150, 172, 196, 90);
            ch3::fillDiamond(r, 160, 18, 3, 4, 150, 172, 196, 130);
            ch3::fillDiamond(r, 640, 18, 3, 4, 150, 172, 196, 130);
        }
    }

    // ---- 字幕 ----
    drawCutsceneSubtitle(r, font, v, barT, frame);

    // ---- 收尾覆盖：白场 → 淡黑 → 冷银/象牙余晖（最后在暗场里熄灭） ----
    // 1) 白闪 / 白场（lead：840→900 升到 255；保持到 1040；1040→1120 退去）
    if (flash > 0.01) {
        fillR(r, 0, 0, W, H, 250, 251, 253, (int)(255 * flash));
        if (flash > 0.72) fillR(r, 0, 0, W, H, 255, 255, 255, (int)(255 * (flash - 0.72) / 0.28));
    }
    // 2) 淡出黑场（lead：1040→1120 升到 255）
    if (fade > 0.01) {
        fillR(r, 0, 0, W, H, 0, 0, 0, (int)(255 * clamp01(fade)));
    }
    // 3) 余晖（1040 起，画在白场/黑场之上）：冷深蓝/靛 + 暗银碎镜 + 小幅象牙余核/余烬 + 渐隐白线；1120 后在暗场中渐熄
    if (frame >= 1040 && ag > 0.005) {
        double u = clamp01((frame - 1040.0) / 100.0);          // 0→1（1040..1140）
        double env = clamp01((frame - 1040.0) / 22.0) * (1.0 - clamp01((frame - 1118.0) / 22.0));
        if (env > 0.01) {
            SDL_Rect clip = {0, 44, W, H - 44 - 84};
            SDL_RenderSetClipRect(r, &clip);
            // 冷深蓝/靛晨光（不再是暖金/sepia 泛光）
            fillAdd(r, 0, 44, W, H - 128, 100, 134, 196, (int)(15 * env));
            fillAdd(r, 0, 44, W, H - 128, 34, 44, 84, (int)(13 * env));
            // 暗银碎镜（镜宫余韵；小而暗，缓慢漂浮）
            for (int i = 0; i < 6; ++i) {
                double uu = hash01((unsigned)(i * 41 + 3));
                double vv = hash01((unsigned)(i * 43 + 7));
                double ph = std::fmod((frame - 1040) * (0.003 + 0.004 * vv) + uu, 1.0);
                double xx = 150 + uu * 500 + std::sin(anim * 0.03 + i * 1.7) * 16;
                double yy = 470 - ph * 330;
                double a2 = std::sin(ph * ch3::PI) * env * (0.5 + 0.5 * (1.0 - u * 0.4));
                double rot = frame * 0.02 * (i % 2 ? 1 : -1) + i;
                double lx[4] = {0, 0.85, 0, -0.85}, ly[4] = {-1.2, 0, 1.2, 0};
                polyRot(r, xx, yy, lx, ly, 4, rot, 4.6 + (i % 3) * 2.0, 138, 158, 192, (int)(110 * clamp01(a2)));
                polyRot(r, xx, yy, lx, ly, 4, rot, 2.6 + (i % 2) * 1.2, 176, 196, 228, (int)(118 * clamp01(a2)));
            }
            // 大镜中心 / 白线位置（按当前相机）
            CutCam c2 = cutCameraAt(cs, frame, beat);
            double ax = 400.0 + (400.0 - c2.fx) * c2.zoom;
            double ay = 300.0 + (242.6 - c2.fy) * c2.zoom;
            // 余晖：冷银外晕 + 小幅象牙余核 + 渐隐白线（焦点克制，不铺满）
            double lineA = env * (1.0 - clamp01((frame - 1080.0) / 48.0) * 0.6);
            glowR(r, ax, ay, 160 * (0.5 + 0.5 * (1.0 - u)), 136, 172, 224, (int)(42 * env));
            glowR(r, ax, ay, 74 * (0.7 + 0.3 * (1.0 - u)), 240, 230, 208, (int)(54 * env));
            glowR(r, ax, ay, 32, 250, 242, 224, (int)(50 * env));
            if (lineA > 0.02) {
                int half = (int)(150 * (0.28 + 0.72 * (1.0 - u)));
                int yy = (int)ay;
                fillAdd(r, (int)ax - half, yy - 5, half * 2, 10, 168, 188, 226, (int)(54 * lineA));
                fillAdd(r, (int)ax - half, yy - 2, half * 2, 4, 246, 236, 210, (int)(100 * lineA));
                fillR(r, (int)ax - half, yy - 1, half * 2, 2, 250, 246, 236, (int)(190 * lineA));
                starR(r, (int)ax - half, yy, 5 + (int)(4 * (1.0 - u)), 246, 242, 230, (int)(140 * lineA));
                starR(r, (int)ax + half, yy, 5 + (int)(4 * (1.0 - u)), 246, 242, 230, (int)(140 * lineA));
                starR(r, (int)ax, yy, 9 + (int)(7 * (1.0 - u)), 252, 246, 234, (int)(160 * lineA));
            }
            // 象牙余烬（少量；从地面/镜底升起）
            for (int i = 0; i < 6; ++i) {
                double uu = hash01((unsigned)(i * 23 + 7));
                double vv = hash01((unsigned)(i * 29 + 11));
                double ph = std::fmod((frame - 1040) * (0.0035 + 0.0055 * vv) + uu, 1.0);
                double xx = 400 + (uu - 0.5) * 560 * (0.4 + 0.6 * ph);
                double yy = 500 - ph * 420;
                double a2 = std::sin(ph * ch3::PI) * env * (0.45 + 0.55 * (1.0 - u * 0.5));
                fillR(r, (int)xx, (int)yy, 2, 2, 244, 232, 208, (int)(150 * clamp01(a2)));
                if (i % 2 == 0) glowR(r, xx, yy, 8, 238, 222, 194, (int)(34 * clamp01(a2)));
                if (i % 4 == 0) starR(r, (int)xx, (int)yy, 2 + (i % 2), 248, 240, 222, (int)(120 * clamp01(a2)));
            }
            // 冷银蓝余屑点缀（主导；镜宫余韵）
            for (int i = 0; i < 11; ++i) {
                double uu = hash01((unsigned)(i * 31 + 5));
                double vv = hash01((unsigned)(i * 37 + 9));
                double ph = std::fmod((frame - 1040) * (0.0045 + 0.005 * vv) + uu, 1.0);
                double xx = 400 + (uu - 0.5) * 600;
                double yy = 480 - ph * 400;
                double a2 = std::sin(ph * ch3::PI) * env * (0.4 + 0.6 * (1.0 - u * 0.5));
                fillR(r, (int)xx, (int)yy, 2, 2, 176, 200, 238, (int)(112 * clamp01(a2)));
                if (i % 4 == 0) glowR(r, xx, yy, 7, 144, 180, 230, (int)(28 * clamp01(a2)));
            }
            SDL_RenderSetClipRect(r, nullptr);
        }
    }
    // 结束帧：done 时纯黑
    if (cs.done) {
        fillR(r, 0, 0, W, H, 0, 0, 0, 255);
    }

    SDL_SetRenderDrawBlendMode(r, prevBlend);
}

// ===========================================================================
// 11. 公开 API：drawFinished（PH_FINISHED 余晖/黑场保持）
// ===========================================================================
static inline void drawFinished(SDL_Renderer* r, const ch3::Ch3View& v) {
    if (!r) return;
    SDL_BlendMode prevBlendMode;
    SDL_GetRenderDrawBlendMode(r, &prevBlendMode);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    // 保持黑场（Game 会立刻叠星野与收尾旁白）；仅在刚结束时保留一瞬冷银/象牙余晖（不再暖橙泛光）。
    fillR(r, 0, 0, W, H, 0, 0, 0, 255);
    int fade = v.cutscene ? ch3::clampi(v.cutscene->fadeBlack, 0, 255) : 255;
    if (fade < 250) {
        // 尚未完全入黑：留一点冷深蓝余晖、暗银余核与残留白线
        double u = 1.0 - fade / 255.0;
        fillAdd(r, 0, 0, W, H, 104, 144, 204, (int)(34 * u));
        glowR(r, 400, 330, 100 + 80 * u, 152, 188, 236, (int)(74 * u));
        glowR(r, 400, 330, 48 + 30 * u, 242, 234, 214, (int)(64 * u));
        fillR(r, 400 - (int)(80 * u) - 20, 329, (int)(160 * u) + 40, 2, 252, 246, 232, (int)(190 * u));
    }
    SDL_SetRenderDrawBlendMode(r, prevBlendMode);
    (void)v;
}

} // namespace ch3cinema
