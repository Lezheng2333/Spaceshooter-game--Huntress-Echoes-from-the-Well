#pragma once

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "../art_fx.h"
#include "../audio.h"
#include "../constants.h"
#include "../font.h"
#include "../particles.h"
#include "../player.h"
#include "../ship_art.h"
#include "ch2_lab.h"
#include "ch2_ending_fx.h"

// ==============================================================
// Ch2EndingCutscene — 第二章结尾过场：胜利的寂静 · 井种 · 失去 · 归航
//
// v1.2.31.2 纯画面重制（无台词 / 无字幕 / 无画面文字 / 自动播放）
//
// 触发：Aggregatrix 核心塌缩白闪（deathTimer>=140）时由 Game 切入 C2_ENDING。
// 叙事只靠画面与声音：
//   0) 假胜利：Boss 被击破 → 实验室平静下来，通讯阵列完好、亮起绿色确认灯，
//      两机编队闪灯示意、教练机摇翼；他们以为任务已经完成。
//   1) 寂静：音乐退去，只剩舱内低鸣与尘埃；两机悬停，准备返航。
//   2) 异常：阵列绿灯闪烁、灯光失稳、尘埃与碎片反重力浮起、地板裂纹蔓延、
//      空间开始被引力透镜扭曲——一个黑色奇点慢慢成形。
//   3) 黑洞：井种在 Boss 核心位置撕裂穹顶、点燃残火；引力骤增。
//   4) 外逃：两机掉头全推力向左；教练机引擎熄火，暗夜精灵放出拖拽能量缆，
//      短暂把教练机往回拉；缆索在过载中断裂，教练机被拖回视界。
//   5) 失去：慢镜头螺旋坠落 → 跨过视界（白闪 / 银铃 / 心跳）→ 长机独自漂在暗处。
//   6) 坍缩与归航：黑洞内爆消失；通讯阵列仍完好留在原地；暗夜精灵独自回收阵列，
//      拖着它飞出废墟，淡出黑场 → Game 的 MISSION COMPLETE → 第三章开场的解释旁白。
//
// 时间轴（60 FPS，4680 帧 = 78.0 秒，自动播放）：
//   AFTERMATH    0– 150   爆炸余波、白闪退去、实验室显露
//   VICTORY    150– 450   阵列亮绿、双机编队摇翼、任务完成的错觉
//   SILENCE    450– 690   寂静（BGM 停）
//   ANOMALY    690–1160   绿灯闪烁 / 尘埃浮起 / 灯光失稳 / 针尖奇点 / 透镜扭曲
//   BIRTH     1160–1620   黑洞成形、穹顶破口、残火、两机掉头
//   ESCAPE    1620–2460   全推力外逃 → 能量缆拖拽 → 缆断 → 长机折返
//   LOSS      2460–3300   慢镜头螺旋 → 跨视界（2980）→ 黑暗与心跳 → 独自漂移
//   COLLAPSE  3300–3840   黑洞坍缩内爆（3540）→ 余波落定、阵列完好
//   RETRIEVE  3840–4440   长机回收阵列（接合 4020）→ 独自飞出废墟
//   FADE      4440–4680   淡出黑场
//
// 设计约束：纯程序绘制（无图片/音频文件）；全部可变状态可存档（visit 字段顺序
// 与 v7 完全一致 → 旧 v7 存档仍可读取）；绘制只读状态、确定性（随机量来自 hash，
// 不用 rand）；不占用 DialogueSystem / 字幕 / 画面文字。
// ==============================================================

namespace ch2end {

static const double PI = 3.14159265358979323846;
static const double TWO_PI = 6.28318530717958647692;

static inline double clamp01(double v) { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); }
static inline double smooth01(double t) {
    t = clamp01(t);
    return t * t * (3.0 - 2.0 * t);
}
static inline double smoother01(double t) {
    t = clamp01(t);
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}
static inline double easeInQuad(double t) { t = clamp01(t); return t * t; }
static inline double easeOutQuad(double t) { t = clamp01(t); return 1.0 - (1.0 - t) * (1.0 - t); }
static inline double lerp(double a, double b, double u) { return a + (b - a) * u; }
static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline double dclamp(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }
// 确定性哈希（与 rand() 无关：截图/读档可复现）
static inline double rnd(int i) { return ArtFX::hash01(i); }
static inline double rnd2(int a, int b) { return ArtFX::hash01(a * 131 + b * 977); }

// 关键帧轨道：默认 smoothstep，便于编排镜头与飞船走位。
struct Key { double t; double v; };
static inline double track(int t, const Key* k, int n, int ease = 0) {
    if (n <= 0) return 0.0;
    if (t <= k[0].t) return k[0].v;
    for (int i = 0; i + 1 < n; ++i) {
        if (t <= k[i + 1].t) {
            double u = (t - k[i].t) / (k[i + 1].t - k[i].t);
            if (ease == 0) u = smooth01(u);
            else if (ease == 2) u = 1.0 - (1.0 - u) * (1.0 - u);
            else if (ease == 3) u = smoother01(u);
            else if (ease == 4) u = u * u;
            return k[i].v + (k[i + 1].v - k[i].v) * u;
        }
    }
    return k[n - 1].v;
}
// 平滑脉冲包络：中心 center ± halfW，峰值 amp。
static inline double bump(int t, double center, double halfW, double amp) {
    double u = ((double)t - center) / halfW;
    if (u <= -1.0 || u >= 1.0) return 0.0;
    double w = 1.0 - u * u;
    return amp * w * w;
}

static inline void lineA(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                         int cr, int cg, int cb, int ca) {
    if (!r || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_RenderDrawLine(r, (int)x0, (int)y0, (int)x1, (int)y1);
}

// 画布尺寸（1600x1200）下的实心多边形。ArtFX::fillPoly 面向 800x600 屏幕坐标，
// 会把 y>616 的顶点裁掉；过场世界画布的碎片/破口/前景剪影必须用这一版。
static inline void fillPolyA(SDL_Renderer* r, const SDL_Point* pts, int n,
                             int cr, int cg, int cb, int ca = 255) {
    if (!r || n < 3 || ca <= 0) return;
    int minY = pts[0].y, maxY = pts[0].y;
    for (int i = 1; i < n; ++i) {
        if (pts[i].y < minY) minY = pts[i].y;
        if (pts[i].y > maxY) maxY = pts[i].y;
    }
    if (minY < -16) minY = -16;
    if (maxY > 1216) maxY = 1216;   // 世界画布高 1200
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    double xs[64];
    for (int y = minY; y <= maxY; ++y) {
        int count = 0;
        for (int i = 0; i < n; ++i) {
            const SDL_Point& a = pts[i];
            const SDL_Point& b = pts[(i + 1) % n];
            if ((a.y <= y && b.y > y) || (b.y <= y && a.y > y)) {
                if (count < 64)
                    xs[count++] = (double)a.x + (double)(y - a.y) * (b.x - a.x) / (double)(b.y - a.y);
            }
        }
        if (count < 2) continue;
        std::sort(xs, xs + count);
        for (int i = 0; i + 1 < count; i += 2) {
            int x0 = (int)std::ceil(xs[i]);
            int x1 = (int)std::floor(xs[i + 1]);
            if (x1 >= x0) SDL_RenderDrawLine(r, x0, y, x1, y);
        }
    }
    SDL_SetRenderDrawBlendMode(r, prev);
}

// 实心圆（扫描线），带 alpha。
static inline void discA(SDL_Renderer* r, int cx, int cy, int rad,
                         int cr, int cg, int cb, int ca) {
    if (!r || rad <= 0 || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    for (int y = -rad; y <= rad; ++y) {
        int hw = (int)std::sqrt((double)(rad * rad - y * y));
        SDL_RenderDrawLine(r, cx - hw, cy + y, cx + hw, cy + y);
    }
}

static inline void ringA(SDL_Renderer* r, int cx, int cy, int rad,
                         int cr, int cg, int cb, int ca) {
    if (!r || rad <= 0 || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    int x = rad, y = 0, err = 1 - rad;
    while (x >= y) {
        SDL_RenderDrawPoint(r, cx + x, cy + y); SDL_RenderDrawPoint(r, cx - x, cy + y);
        SDL_RenderDrawPoint(r, cx + x, cy - y); SDL_RenderDrawPoint(r, cx - x, cy - y);
        SDL_RenderDrawPoint(r, cx + y, cy + x); SDL_RenderDrawPoint(r, cx - y, cy + x);
        SDL_RenderDrawPoint(r, cx + y, cy - x); SDL_RenderDrawPoint(r, cx - y, cy - x);
        ++y;
        if (err < 0) err += 2 * y + 1;
        else { --x; err += 2 * (y - x) + 1; }
    }
}

// 带旋转的椭圆弧（引力透镜 / 吸积盘 / 冲击环）。
static inline void ellipseArc(SDL_Renderer* r, double cx, double cy,
                              double rx, double ry, double rot,
                              double a0, double a1, int segs,
                              int cr, int cg, int cb, int ca, int width = 1) {
    if (!r || segs < 2 || ca <= 0) return;
    double cs = std::cos(rot), sn = std::sin(rot);
    double px = 0.0, py = 0.0;
    for (int i = 0; i <= segs; ++i) {
        double a = a0 + (a1 - a0) * i / (double)segs;
        double ex = std::cos(a) * rx, ey = std::sin(a) * ry;
        double x = cx + ex * cs - ey * sn;
        double y = cy + ex * sn + ey * cs;
        if (i > 0) {
            for (int w = -width / 2; w <= width / 2; ++w)
                lineA(r, px, py + w, x, y + w, cr, cg, cb, ca);
        }
        px = x; py = y;
    }
}

static inline void fillR(SDL_Renderer* r, int x, int y, int w, int h,
                         int cr, int cg, int cb, int ca = 255) {
    if (!r || w <= 0 || h <= 0 || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderFillRect(r, &rr);
}

// 空心矩形（带 alpha），用于暗角/边框。
static inline void boxStroke(SDL_Renderer* r, int x, int y, int w, int h,
                             int cr, int cg, int cb, int ca) {
    if (!r || w <= 0 || h <= 0 || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderDrawRect(r, &rr);
}

// 加色光斑（用于火焰/引擎/恒星辉光，需要调用方已开 ADD 混合或由本函数临时开启）。
static inline void addDisc(SDL_Renderer* r, int cx, int cy, int rad,
                           int cr, int cg, int cb, int ca) {
    if (!r || rad <= 0 || ca <= 0) return;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    discA(r, cx, cy, rad, cr, cg, cb, ca);
    SDL_SetRenderDrawBlendMode(r, prev);
}

// 柔光斑：由外向内多层 alpha，过渡自然，不依赖加色混合。
static inline void softDisc(SDL_Renderer* r, int cx, int cy, int rad,
                            int cr, int cg, int cb, int maxA, int steps = 14) {
    if (!r || rad <= 0 || maxA <= 0) return;
    for (int i = steps; i >= 1; --i) {
        double f = (double)i / (double)steps;             // 1 外 → 0 内
        int rr = (int)(rad * f);
        int aa = (int)(maxA * (1.0 - f) * (1.0 - f) * (3.0 - 2.0 * (1.0 - f)));
        discA(r, cx, cy, rr, cr, cg, cb, aa);
    }
}

// 柔和椭圆光斑：逐行 1px 绘制，横向按椭圆宽度、纵向按二次曲线衰减。
static inline void softEllipse(SDL_Renderer* r, int cx, int cy, double rx, double ry,
                               int cr, int cg, int cb, int maxA) {
    if (!r || rx <= 0.5 || ry <= 0.5 || maxA <= 0) return;
    int y0 = (int)std::ceil(cy - ry), y1 = (int)std::floor(cy + ry);
    for (int y = y0; y <= y1; ++y) {
        double dy = (double)y - (double)cy;
        double u = dy / ry;
        if (u < -1.0 || u > 1.0) continue;
        double prof = 1.0 - u * u;
        int aa = (int)(maxA * prof * prof);
        if (aa <= 0) continue;
        double hw = rx * std::sqrt(prof);
        if (hw < 0.5) continue;
        ch2end::fillR(r, (int)((double)cx - hw), y, (int)(hw * 2.0), 1, cr, cg, cb, aa);
    }
}

// 加色柔和线：外层宽而淡、核心窄而亮。用于能量缆 / 激光 / 高速拖尾。
static inline void glowLineA(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                             int cr, int cg, int cb, int ca, int width = 2) {
    if (!r || ca <= 0) return;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    for (int p = 2; p >= 0; --p) {
        int a = ca / (p == 2 ? 7 : (p == 1 ? 3 : 1));
        int off = p * width;
        lineA(r, x0, y0 + off, x1, y1 + off, cr, cg, cb, a);
        lineA(r, x0, y0 - off, x1, y1 - off, cr, cg, cb, a);
    }
    SDL_SetRenderDrawBlendMode(r, prev);
}

// 二次贝塞尔曲线采样：能量缆 / 吸积流 / 软弧。
static inline void quadPoint(double x0, double y0, double cx, double cy,
                             double x1, double y1, double u, double& ox, double& oy) {
    double v = 1.0 - u;
    ox = v * v * x0 + 2.0 * v * u * cx + u * u * x1;
    oy = v * v * y0 + 2.0 * v * u * cy + u * u * y1;
}

// 细长噪点/火花：确定性、无状态。
static inline void spark(SDL_Renderer* r, double x, double y, double dx, double dy,
                         int cr, int cg, int cb, int ca) {
    lineA(r, x, y, x + dx, y + dy, cr, cg, cb, ca);
}

} // namespace ch2end

class Ch2EndingCutscene {
public:
    enum Phase {
        CS_OFF = 0,
        CS_AFTERMATH = 1,
        CS_VICTORY = 2,
        CS_SILENCE = 3,
        CS_ANOMALY = 4,
        CS_BIRTH = 5,
        CS_ESCAPE = 6,
        CS_LOSS = 7,
        CS_COLLAPSE = 8,
        CS_RETRIEVE = 9,
        CS_FADE = 10,
        CS_DONE = 11
    };

    // ---- 时间轴（帧，60 FPS，总长 4680 帧 = 78.0 秒；自动播放）----
    static const int T_RELIEF   = 150;    // 爆炸余波退去 → 假胜利 / 阵列亮绿
    static const int T_SILENCE  = 450;    // 寂静开始（音乐退去）
    static const int T_ANOMALY  = 690;    // 第一处异常（绿灯闪烁 / 尘埃浮起）
    static const int T_HOLE     = 1160;   // 黑洞成形
    static const int T_ESCAPE   = 1620;   // 两机掉头全推力外逃
    static const int T_TETHER   = 1870;   // 暗夜精灵放出拖拽能量缆
    static const int T_SNAP     = 2150;   // 能量缆断裂、教练机被拖回
    static const int T_LOSS     = 2460;   // 慢镜头：教练机螺旋坠落
    static const int T_SINK     = 2980;   // 教练机跨过事件视界
    static const int T_COLLAPSE = 3300;   // 黑洞开始坍缩
    static const int T_IMPLODE  = 3540;   // 黑洞内爆消失
    static const int T_RETRIEVE = 3840;   // 长机折返回收通讯阵列
    static const int T_ATTACH   = 4020;   // 阵列磁锁接合到机腹
    static const int T_FADE     = 4440;   // 淡出黑场
    static const int T_DONE     = 4680;   // 交给 MISSION COMPLETE / 第三章

    // ---- 朝向翻转时刻（只影响演出，不入档）----
    static const int T_TURN_OUT   = 1410;  // 两机由朝右看阵列 → 掉头朝左
    static const int T_TURN_BACK  = 2180;  // 长机由朝左逃 → 折返朝右
    static const int T_TURN_LEAVE = 4100;  // 长机由朝右回收 → 掉头朝左离开

    // ---- 构图：与 Ch2AggregatrixBoss::CORE_CX / CORE_CY 对齐（Boss 爆炸中心）----
    static const int HOLE_X = 720;
    static const int HOLE_Y = 295;
    // 通讯阵列（任务目标）在实验室右侧的回收基座上方；黑洞在它右后方。
    static const int ARR_X = 600;
    static const int ARR_Y = 272;

    // ---- 世界画布：世界坐标 (-400..1200, -300..900) 映射到 1600x1200 ----
    static const int OX = 400;             // world → canvas X 偏移
    static const int OY = 300;             // world → canvas Y 偏移
    static const int CW = 1600;
    static const int CH = 1200;

    static inline int CX(double wx) { return (int)std::lround(wx + (double)OX); }
    static inline int CY(double wy) { return (int)std::lround(wy + (double)OY); }

    // ---- 非存档：当前渲染使用的实验室底座（由 Game 每帧传入）----
    const Ch2LabScene* labView;

    // ---- 会被存档的状态 ----
    // 注意：字段顺序即存档字节顺序，必须与 v7 保持一致（见 visit()）。
    int    timer;              // 故事时间（总帧数）
    double shipStartX, shipStartY;
    double shipX, shipY;       // 当前位（兼容旧字段；轨迹全部由 timer 推导）
    double thrust;             // 平滑后的推力强度（仅用于火焰/速度线演出）
    double trainerX, trainerY; // 教练机初始位
    int    shakeTimer;
    int    shakeX, shakeY;
    int    flashAlpha;         // 全屏白闪
    bool   collapseEventDone;  // 坍缩事件已经演出
    bool   deviceRevealed;
    bool   deviceAttached;
    bool   bellRung;
    bool   silentStarted;
    double thrustMeter;        // 兼容旧字段（不再显示 HUD）

    // ---- v7 兼容字段：过场改为自动播放后不再使用；保留以维持存档字节布局 ----
    int    animFrame;          // 实时动画帧（与 timer 同步递增，用于手持/颗粒）
    bool   waitingForEnter;    // 恒为 false（旧 ENTER 手动推进已移除）
    int    ackedCue;           // 恒为 -1
    bool   prevEnter;          // 恒为 false

    struct Shard {
        double x, y, vx, vy;
        double rot, rotV;
        double size;
        int kind;      // 0=玻璃 1=金属 2=线缆 3=发光尘埃
        bool active;
        template <class Ar> void visit(Ar& ar) {
            ar.ioNum(x); ar.ioNum(y); ar.ioNum(vx); ar.ioNum(vy);
            ar.ioNum(rot); ar.ioNum(rotV); ar.ioNum(size);
            ar.ioNum(kind); ar.ioBool(active);
        }
    };
    std::vector<Shard> shards;

    Ch2EndingCutscene() : labView(nullptr) { reset(); }

    void reset() {
        labView = nullptr;
        timer = 0;
        shipStartX = 420.0; shipStartY = 336.0;
        shipX = 420.0; shipY = 336.0;
        thrust = 0.0; thrustMeter = 0.0;
        trainerX = 390.0; trainerY = 300.0;
        shakeTimer = 0; shakeX = 0; shakeY = 0;
        flashAlpha = 0;
        collapseEventDone = false;
        deviceRevealed = false;
        deviceAttached = false;
        bellRung = false;
        silentStarted = false;
        animFrame = 0;
        waitingForEnter = false;
        ackedCue = -1;
        prevEnter = false;
        shards.clear();
    }

    // Boss 被击破：从教练机 / 玩家当前位置接管镜头（白闪衔接）。
    void begin(double trainerStartX, double trainerStartY,
               double playerStartX, double playerStartY) {
        reset();
        shipStartX = playerStartX;
        shipStartY = playerStartY;
        shipX = playerStartX;
        shipY = playerStartY;
        trainerX = trainerStartX;
        trainerY = trainerStartY;
        // 起始位置夹在画面内，避免玩家在 Boss 战边缘时镜头出界
        if (shipStartX < 120.0) shipStartX = 120.0;
        if (shipStartX > 560.0) shipStartX = 560.0;
        if (shipStartY < 150.0) shipStartY = 150.0;
        if (shipStartY > 470.0) shipStartY = 470.0;
        shipX = shipStartX; shipY = shipStartY;
        if (trainerX < 60.0) trainerX = 60.0;
        if (trainerX > 650.0) trainerX = 650.0;
        if (trainerY < 90.0) trainerY = 90.0;
        if (trainerY > 500.0) trainerY = 500.0;
        spawnWreckage();
        spawnBlastDebris();
        // Boss 核心塌缩的白闪延续到过场第一秒：让死亡演出与过场之间没有黑场断点
        flashAlpha = 255;
        shakeTimer = 40;
    }

    // 关底 Boss 被击破后留在场上的大块残骸：让开场读得出"刚刚打完一场恶仗"。
    void spawnWreckage() {
        for (int i = 0; i < 12; ++i) {
            Shard w;
            double k = ch2end::rnd(i * 211 + 5);
            w.x = 430.0 + ch2end::rnd(i * 223 + 7) * 400.0;
            w.y = 130.0 + ch2end::rnd(i * 227 + 9) * 270.0;
            w.vx = (ch2end::rnd(i * 229 + 11) - 0.5) * 0.35;
            w.vy = (ch2end::rnd(i * 233 + 13) - 0.5) * 0.25;
            w.rot = ch2end::rnd(i * 239 + 15) * ch2end::TWO_PI;
            w.rotV = (ch2end::rnd(i * 241 + 17) - 0.5) * 0.006;
            w.size = 10.0 + ch2end::rnd(i * 251 + 19) * 24.0;
            w.kind = (k < 0.55) ? 1 : ((k < 0.8) ? 0 : 2);
            w.active = true;
            shards.push_back(w);
        }
    }

    // Boss 核心爆炸抛出的高速碎屑：与死亡演出最后一帧的冲击环衔接
    void spawnBlastDebris() {
        for (int i = 0; i < 32; ++i) {
            Shard w;
            double ang = ch2end::rnd(i * 17 + 3) * ch2end::TWO_PI;
            double spd = 2.2 + ch2end::rnd(i * 23 + 5) * 5.4;
            w.x = (double)HOLE_X + std::cos(ang) * (6.0 + ch2end::rnd(i * 29 + 7) * 24.0);
            w.y = (double)HOLE_Y + std::sin(ang) * (6.0 + ch2end::rnd(i * 31 + 9) * 18.0);
            w.vx = std::cos(ang) * spd;
            w.vy = std::sin(ang) * spd * 0.8;
            w.rot = ch2end::rnd(i * 37 + 11) * ch2end::TWO_PI;
            w.rotV = (ch2end::rnd(i * 41 + 13) - 0.5) * 0.05;
            w.size = 2.0 + ch2end::rnd(i * 43 + 15) * 7.0;
            w.kind = (i % 5 == 0) ? 1 : ((i % 7 == 0) ? 2 : 0);
            w.active = true;
            shards.push_back(w);
        }
    }

    bool isFinished() const { return timer >= T_DONE; }
    bool isWaitingForEnter() const { return false; }   // 兼容旧接口：自动播放
    int  getAckedCue() const { return -1; }
    int  getPhase() const { return phaseFor(timer); }
    int  getTimer() const { return timer; }

    // ---- 无障碍（非存档）：渲染期有效值；reduce 只缩放/清零，绝不修改存档字段 ----
    // Game::drawCh2EndingFrame 渲染前临时把 shakeX/Y 与 flashAlpha 换成这里的有效值，渲染后恢复；
    // 因此存档字节、时间轴、事件、音频均不受 REDUCE SHAKE / FLASH 影响。
    static const int ACC_FLASH_PCT = 35;     // REDUCE FLASH 保留 35% 白闪强度（仍可读）
    int renderShakeX(bool reduceShake) const { return reduceShake ? 0 : shakeX; }
    int renderShakeY(bool reduceShake) const { return reduceShake ? 0 : shakeY; }
    int renderFlashAlpha(bool reduceFlash) const {
        if (flashAlpha <= 0) return 0;
        if (!reduceFlash) return flashAlpha > 255 ? 255 : flashAlpha;
        int v = (int)(flashAlpha * ACC_FLASH_PCT / 100);
        if (v < 1) v = 1;
        return v > 255 ? 255 : v;
    }

    // BGM 场景（Ch2CutsceneAudio）：0 假胜利 / 1 寂静 / 2 异常 / 3 黑洞诞生 /
    // 4 外逃 / 5 失去 / 6 坍缩 / 7 归航。
    int getMusicScene() const {
        int t = timer;
        if (t < T_RELIEF) return 1;
        if (t < T_SILENCE) return 0;
        if (t < T_ANOMALY) return 1;
        if (t < T_HOLE) return 2;
        if (t < T_ESCAPE) return 3;
        if (t < T_LOSS) return 4;
        if (t < T_SINK) return 5;
        if (t < T_SINK + 200) return 1;    // 跨视界后的黑暗：只剩心跳与银铃
        if (t < T_COLLAPSE) return 5;
        if (t < T_RETRIEVE) return 6;
        if (t < T_FADE) return 7;
        return 1;
    }

    static int phaseFor(int t) {
        if (t < 0) return CS_OFF;
        if (t < T_RELIEF) return CS_AFTERMATH;
        if (t < T_SILENCE) return CS_VICTORY;
        if (t < T_ANOMALY) return CS_SILENCE;
        if (t < T_HOLE) return CS_ANOMALY;
        if (t < T_ESCAPE) return CS_BIRTH;
        if (t < T_LOSS) return CS_ESCAPE;
        if (t < T_COLLAPSE) return CS_LOSS;
        if (t < T_RETRIEVE) return CS_COLLAPSE;
        if (t < T_FADE) return CS_RETRIEVE;
        if (t < T_DONE) return CS_FADE;
        return CS_DONE;
    }

    // ==========================================================
    // 物理量（全部由 timer 推导，读档后无缝续演）
    // ==========================================================
    double seg01(int a, int b) const {
        if (timer <= a) return 0.0;
        if (timer >= b) return 1.0;
        return (double)(timer - a) / (double)(b - a);
    }
    double segS(int a, int b) const { return ch2end::smooth01(seg01(a, b)); }

    // 引力强度 0..1：异常段缓慢爬升，黑洞成形后拉满。
    double gravityAt() const {
        int t = timer;
        if (t < T_ANOMALY) return 0.0;
        if (t < T_HOLE) return 0.20 * ch2end::smoother01(seg01(T_ANOMALY, T_HOLE));
        if (t < T_ESCAPE) return 0.20 + 0.70 * ch2end::smooth01(seg01(T_HOLE, T_ESCAPE));
        if (t < T_LOSS) return 0.90 + 0.10 * seg01(T_ESCAPE, T_LOSS);
        if (t < T_COLLAPSE) return 1.0;
        if (t < T_IMPLODE) return 0.86 + 0.14 * std::fabs(std::sin(t * 0.21));
        return 0.0;
    }

    // 事件视界半径（世界像素）。异常段是"针尖"，T_HOLE 起迅速成形，之后缓慢长大。
    double holeRadiusAt() const {
        int t = timer;
        const int pin = T_ANOMALY + 250;
        if (t < pin) return 0.0;
        if (t < T_HOLE) {
            double u = (t - pin) / (double)(T_HOLE - pin);
            return 0.55 + 1.55 * ch2end::smoother01(u) + 0.10 * std::sin(t * 0.6);
        }
        if (t < T_HOLE + 140) {
            double u = (t - T_HOLE) / 140.0;
            return 2.2 + 4.4 * (1.0 - std::pow(1.0 - u, 3.0));
        }
        if (t < T_ESCAPE) {
            double u = (t - (T_HOLE + 140)) / (double)(T_ESCAPE - (T_HOLE + 140));
            return 6.6 + 6.4 * u;
        }
        if (t < T_LOSS) {
            double u = (t - T_ESCAPE) / (double)(T_LOSS - T_ESCAPE);
            return 13.0 + 9.0 * ch2end::smooth01(u) + 0.45 * std::sin(t * 0.07);
        }
        if (t < T_SINK) {
            double u = (t - T_LOSS) / (double)(T_SINK - T_LOSS);
            return 22.0 + 6.0 * ch2end::smooth01(u) + 0.55 * std::sin(t * 0.11);
        }
        if (t < T_COLLAPSE) {
            double u = (t - T_SINK) / (double)(T_COLLAPSE - T_SINK);
            return 28.0 + 2.0 * ch2end::smooth01(u);
        }
        if (t < T_IMPLODE - 12) {
            double u = (t - T_COLLAPSE) / (double)(T_IMPLODE - 12 - T_COLLAPSE);
            return 30.0 - 3.0 * ch2end::smooth01(u) + 1.0 * std::sin(t * 0.42) * (0.25 + u);
        }
        if (t < T_IMPLODE) {
            double u = (t - (T_IMPLODE - 12)) / 12.0;
            double k = 1.0 - u;
            return 27.0 * k * k + 0.1 * std::sin(t * 2.0);
        }
        return 0.0;
    }

    // 引力透镜（后处理）强度 0..1
    double warpAmount() const {
        int t = timer;
        if (t < T_ANOMALY || t >= T_IMPLODE + 90) return 0.0;
        double base = 0.0;
        if (t < T_HOLE) base = 0.24 * ch2end::smoother01(seg01(T_ANOMALY, T_HOLE));
        else if (t < T_ESCAPE) base = 0.42 + 0.12 * seg01(T_HOLE, T_ESCAPE);
        else if (t < T_LOSS) base = 0.54 + 0.10 * seg01(T_ESCAPE, T_LOSS) + 0.05 * std::sin(t * 0.13);
        else if (t < T_SINK) base = 0.66 + 0.10 * seg01(T_LOSS, T_SINK);
        else if (t < T_COLLAPSE) base = 0.55;
        else if (t < T_IMPLODE) base = 0.42 + 0.08 * std::sin(t * 0.3);
        else base = 0.45 * (1.0 - ch2end::clamp01((t - T_IMPLODE) / 80.0));
        double hot = 0.0;
        if (t >= T_HOLE - 20 && t < T_HOLE + 140)
            hot = std::max(hot, 0.42 * (1.0 - ch2end::clamp01((t - (T_HOLE - 20)) / 160.0)));
        if (t >= T_SINK - 30 && t < T_SINK + 120)
            hot = std::max(hot, 0.46 * (1.0 - ch2end::clamp01((t - (T_SINK - 30)) / 150.0)));
        if (t >= T_IMPLODE - 14 && t < T_IMPLODE + 90)
            hot = std::max(hot, 0.55 * (1.0 - ch2end::clamp01((t - (T_IMPLODE - 14)) / 104.0)));
        return ch2end::clamp01(base + hot);
    }

    // 爆炸/警报/火焰/破口的时间包络
    double alarmAt() const {
        int t = timer;
        if (t < T_RELIEF) return 0.55 * ch2end::smooth01(t / 40.0) * (1.0 - ch2end::smooth01(seg01(T_RELIEF - 70, T_RELIEF)));
        if (t < T_ANOMALY) return 0.0;
        if (t < T_HOLE) return 0.10 + 0.45 * ch2end::smooth01(seg01(T_ANOMALY, T_HOLE));
        if (t < T_IMPLODE) return 0.86 + 0.14 * std::sin(t * 0.3);
        if (t < T_IMPLODE + 180) return 0.86 * (1.0 - ch2end::clamp01((t - T_IMPLODE) / 180.0));
        return 0.0;
    }
    double fireAt() const {
        int t = timer;
        if (t < T_HOLE + 50) return 0.0;
        if (t < T_HOLE + 250) return ch2end::smooth01((t - (T_HOLE + 50)) / 200.0);
        if (t < T_IMPLODE) return 1.0;
        if (t < T_IMPLODE + 140) return 1.0 - 0.62 * ch2end::smooth01((t - T_IMPLODE) / 140.0);
        return 0.38;
    }
    double breachOpenAt() const {
        if (timer < T_HOLE - 40) return 0.0;
        return ch2end::smooth01((timer - (T_HOLE - 40)) / 170.0);
    }
    double crackGrowAt() const {
        if (timer < T_ANOMALY + 90) return 0.0;
        return ch2end::clamp01((timer - (T_ANOMALY + 90)) / 320.0);
    }
    // 实验室灯光闪烁（0..1，异常段逐渐增强）
    double lightFlickerAt() const {
        int t = timer;
        if (t < T_ANOMALY || t >= T_IMPLODE) return 0.0;
        double f = 0.5 + 0.5 * std::sin(t * 0.83) * std::sin(t * 0.31 + 0.8);
        if (t < T_HOLE) return ch2end::smooth01(seg01(T_ANOMALY, T_HOLE)) * f * 0.8;
        return 0.35 + 0.65 * f;
    }

    // ==========================================================
    // 角色走位（世界坐标；全部由 timer 推导）
    // ==========================================================
    // 暗夜精灵（Martha）
    double shipAxisX() const {
        int t = timer;
        const ch2end::Key K[] = {
            {0, shipStartX}, {40, shipStartX - 26.0}, {T_RELIEF, 296.0}, {300, 290.0},
            {T_SILENCE, 288.0}, {T_ANOMALY, 288.0}, {820, 288.0}, {960, 290.0},
            {1100, 296.0}, {1250, 304.0}, {1380, 300.0}, {1460, 288.0}, {1540, 262.0},
            {T_ESCAPE, 240.0}, {1700, 220.0}, {1780, 205.0}, {1840, 212.0}, {T_TETHER, 220.0},
            {1950, 205.0}, {2040, 195.0}, {2100, 190.0}, {T_SNAP, 185.0}, {2170, 172.0},
            {2200, 185.0}, {2250, 235.0}, {2300, 285.0}, {2340, 315.0}, {2380, 340.0},
            {2400, 312.0}, {2440, 302.0}, {T_LOSS, 315.0}, {2600, 330.0}, {2800, 336.0},
            {T_SINK, 336.0}, {3120, 331.0}, {T_COLLAPSE, 316.0}, {3420, 296.0},
            {T_IMPLODE, 280.0}, {3600, 246.0}, {3700, 262.0}, {T_RETRIEVE, 300.0},
            {3900, 370.0}, {3960, 440.0}, {T_ATTACH, 545.0}, {4100, 545.0}, {4140, 490.0},
            {4200, 420.0}, {4300, 280.0}, {4380, 110.0}, {T_FADE, -40.0}, {T_DONE, -180.0}
        };
        return ch2end::track(t, K, (int)(sizeof(K) / sizeof(K[0])));
    }
    double shipAxisY() const {
        int t = timer;
        const ch2end::Key K[] = {
            {0, shipStartY}, {40, shipStartY + 10.0}, {T_RELIEF, 342.0}, {300, 338.0},
            {T_SILENCE, 336.0}, {T_ANOMALY, 336.0}, {900, 336.0}, {T_HOLE, 336.0},
            {1380, 335.0}, {T_ESCAPE, 334.0}, {1780, 334.0}, {T_TETHER, 335.0},
            {2040, 337.0}, {T_SNAP, 339.0}, {2170, 337.0}, {2250, 330.0}, {2340, 322.0},
            {2380, 320.0}, {2400, 330.0}, {2440, 335.0}, {T_LOSS, 336.0}, {2600, 333.0},
            {T_SINK, 333.0}, {3120, 334.0}, {T_COLLAPSE, 334.0}, {3420, 336.0},
            {T_IMPLODE, 338.0}, {3600, 340.0}, {3700, 337.0}, {T_RETRIEVE, 334.0},
            {3960, 323.0}, {T_ATTACH, 315.0}, {4100, 315.0}, {4140, 314.0},
            {T_FADE, 306.0}, {T_DONE, 304.0}
        };
        double y = ch2end::track(t, K, (int)(sizeof(K) / sizeof(K[0])));
        double bob = std::sin(t * 0.045) * 1.8;
        if (t >= T_ANOMALY && t < T_HOLE) bob += std::sin(t * 0.13) * 0.9;
        if (t >= T_ESCAPE && t < T_SINK) bob += std::sin(t * 0.23) * 1.5;
        return y + bob;
    }
    int shipFacingAt() const {
        if (timer < T_TURN_OUT + 12) return +1;
        if (timer < T_TURN_BACK + 18) return -1;
        if (timer < T_TURN_LEAVE + 18) return +1;
        return -1;
    }
    // 掉头时的压坡度（叠加在机身旋转上）
    double shipBankAt() const {
        int t = timer;
        double b = 0.0;
        b += ch2end::bump(t, T_TURN_OUT + 12, 26.0, -0.55);
        b += ch2end::bump(t, T_TURN_BACK + 18, 26.0, 0.55);
        b += ch2end::bump(t, T_TURN_LEAVE + 18, 26.0, -0.55);
        return b;
    }
    double shipRollAt() const {
        int t = timer;
        double r = std::sin(t * 0.04) * 0.025;
        // 假胜利：长机慢摇翼回应教练机（"收到，任务完成"）
        if (t > 320 && t < 436) {
            double u = (t - 320) / 116.0;
            r += 0.16 * std::sin((t - 320) * 0.16) * std::sin(u * ch2end::PI);
        }
        if (t >= T_HOLE && t < T_ESCAPE) r += -0.04;
        if (t >= T_ESCAPE && t < T_SNAP) r += -0.07 + std::sin(t * 0.19) * 0.03;
        if (t >= T_SNAP && t < 2260) r += 0.06 * std::sin((t - T_SNAP) * 0.11);
        if (t >= 2380 && t < T_LOSS) r += 0.08 * std::sin((t - 2380) * 0.13);
        r += shipBankAt();
        return r;
    }
    // 推力视觉强度：0 怠速、1 全推力
    double shipThrustAt() const {
        int t = timer;
        if (t < T_ANOMALY) return 0.12;
        if (t < T_HOLE) return 0.14 + 0.36 * ch2end::smooth01(seg01(T_ANOMALY, T_HOLE));
        if (t < T_ESCAPE) return 0.52 + 0.48 * ch2end::smooth01(seg01(T_HOLE, T_ESCAPE));
        if (t < T_SNAP) return 1.0;
        if (t < 2250) return 0.80;
        if (t < 2380) return 0.95;
        if (t < T_SINK) return 0.42;
        if (t < T_IMPLODE) return 0.68;
        if (t < T_RETRIEVE) return 0.25;
        if (t < T_FADE) return 0.40;
        return 0.24;
    }

    // 教练机（Bryssa）
    double trainerXAt() const {
        int t = timer;
        if (t < T_LOSS) {
            const ch2end::Key K[] = {
                {0, trainerX}, {40, trainerX - 24.0}, {T_RELIEF, 440.0}, {300, 440.0},
                {T_SILENCE, 436.0}, {T_ANOMALY, 432.0}, {900, 430.0}, {1040, 430.0},
                {T_HOLE, 430.0}, {1280, 435.0}, {1380, 440.0}, {1460, 440.0}, {1540, 435.0},
                {T_ESCAPE, 425.0}, {1700, 418.0}, {1780, 405.0}, {1840, 400.0},
                {T_TETHER, 398.0}, {1950, 382.0}, {2040, 372.0}, {2100, 392.0},
                {T_SNAP, 420.0}, {2170, 452.0}, {2250, 485.0}, {2300, 495.0},
                {2340, 500.0}, {2380, 505.0}, {2420, 508.0}, {T_LOSS, 512.0}
            };
            double x = ch2end::track(t, K, (int)(sizeof(K) / sizeof(K[0])));
            double wob = std::sin(t * 0.05) * 1.6;
            if (t >= T_TETHER && t < T_SNAP) wob += std::sin(t * 0.6) * 2.2 * tetherStrainAt();
            if (t >= T_SNAP && t < T_LOSS) wob += std::sin(t * 0.41) * 5.0;
            return x + wob;
        }
        if (t >= T_SINK) return (double)HOLE_X;
        // 慢镜头螺旋坠落：从 (520,340) 绕向事件视界
        double u = ch2end::clamp01((t - T_LOSS) / (double)(T_SINK - T_LOSS));
        double rr = 184.9 * std::pow(1.0 - u, 1.35) + 10.0;
        double ang = 2.760 + 7.4 * u;
        return (double)HOLE_X + std::cos(ang) * rr * 1.15 + std::sin(t * 0.21) * 1.4;
    }
    double trainerYAt() const {
        int t = timer;
        if (t < T_LOSS) {
            const ch2end::Key K[] = {
                {0, trainerY}, {40, trainerY + 8.0}, {T_RELIEF, 276.0}, {300, 270.0},
                {T_SILENCE, 272.0}, {T_ANOMALY, 274.0}, {900, 280.0}, {1040, 286.0},
                {T_HOLE, 288.0}, {1280, 296.0}, {1380, 306.0}, {1460, 316.0}, {1540, 324.0},
                {T_ESCAPE, 330.0}, {1700, 336.0}, {1780, 342.0}, {1840, 342.0},
                {T_TETHER, 344.0}, {1950, 341.0}, {2040, 342.0}, {2100, 345.0},
                {T_SNAP, 348.0}, {2170, 350.0}, {2250, 348.0}, {2340, 346.0},
                {2380, 344.0}, {2420, 342.0}, {T_LOSS, 340.0}
            };
            double y = ch2end::track(t, K, (int)(sizeof(K) / sizeof(K[0])));
            double wob = std::cos(t * 0.047 + 0.6) * 1.5;
            if (t >= T_TETHER && t < T_SNAP) wob += std::cos(t * 0.55) * 1.8 * tetherStrainAt();
            if (t >= T_SNAP && t < T_LOSS) wob += std::cos(t * 0.37) * 4.0;
            return y + wob;
        }
        if (t >= T_SINK) return (double)HOLE_Y;
        double u = ch2end::clamp01((t - T_LOSS) / (double)(T_SINK - T_LOSS));
        double rr = 184.9 * std::pow(1.0 - u, 1.35) + 10.0;
        double ang = 2.760 + 7.4 * u;
        return (double)HOLE_Y + std::sin(ang) * rr * 0.62 + std::cos(t * 0.17) * 1.2;
    }
    int trainerFacingAt() const { return (timer < T_TURN_OUT + 12) ? +1 : -1; }
    double trainerRollAt() const {
        int t = timer;
        double roll = 0.0;
        if (t < T_TURN_OUT) {
            roll = std::sin(t * 0.04) * 0.05;
            // 假胜利：摇翼两下（wing-wag），对长机说"搞定，回家"
            if (t > 290 && t < 440) {
                double u = (t - 290) / 150.0;
                roll += 0.34 * std::sin(u * ch2end::TWO_PI * 2.0) * std::sin(u * ch2end::PI);
            }
            // 异常段：引擎抖动带来的轻微横滚
            if (t > 1000 && t < T_HOLE) {
                double k = (t - 1000) / (double)(T_HOLE - 1000);
                roll += std::sin(t * 0.9) * 0.035 * k;
            }
        } else if (t < T_SNAP) {
            double u = (t - T_TURN_OUT) / (double)(T_SNAP - T_TURN_OUT);
            roll = -0.05 + std::sin(t * 0.14) * 0.05 - 0.14 * u;
        } else if (t < 2280) {
            // 断缆后被甩得打转，随后在折返靠近时把机身摆正、重新面对长机
            double u = (t - T_SNAP) / (2280.0 - T_SNAP);
            roll = -0.19 - 1.35 * std::sin(u * ch2end::PI) + std::sin(t * 0.31) * 0.12;
        } else if (t < 2392) {
            // 最后一次靠近：面对长机慢慢摇翼两下（告别）
            double u = ch2end::clamp01((t - 2296) / 96.0);
            roll = 0.30 * std::sin((t - 2296) * 0.24) * std::sin(u * ch2end::PI)
                 + std::sin(t * 0.20) * 0.04;
        } else {
            double u = ch2end::clamp01((t - 2392) / (double)(T_LOSS - 2392));
            roll = -0.35 * u - 1.8 * u * u + std::sin(t * 0.37) * 0.14;
        }
        if (t >= T_LOSS) {
            double u = ch2end::clamp01((t - T_LOSS) / (double)(T_SINK - T_LOSS));
            roll = -2.15 - 5.8 * u + std::sin(t * 0.37) * 0.2;
        }
        return roll;
    }
    double trainerStretchAt() const {
        int t = timer;
        if (t < T_LOSS + 100 || t >= T_SINK) return 0.0;
        double u = (t - (T_LOSS + 100)) / (double)(T_SINK - (T_LOSS + 100));
        return std::pow(ch2end::clamp01(u), 2.2);
    }
    double trainerAlphaAt() const {
        int t = timer;
        if (t < T_SINK - 10) return 1.0;
        if (t >= T_SINK + 2) return 0.0;
        return 1.0 - ch2end::smooth01((t - (T_SINK - 10)) / 12.0);
    }

    // 拖拽能量缆：T_TETHER 发射，T_SNAP 断裂。
    bool tetherOnAt() const { return timer >= T_TETHER && timer < T_SNAP; }
    double tetherStrainAt() const {
        int t = timer;
        if (t < 2030) return 0.0;
        if (t < T_SNAP) return ch2end::smooth01((t - 2030) / (double)(T_SNAP - 2030));
        return 1.0;
    }

    // 通讯阵列：静止在右侧基座 → 被引力扯动 → 内爆后归位 → 飞向机腹接合。
    void arrayPosAt(double& x, double& y) const {
        int t = timer;
        x = (double)ARR_X;
        y = (double)ARR_Y;
        double pull = (t >= T_HOLE) ? 1.0 : ch2end::smooth01(seg01(T_ANOMALY, T_HOLE));
        double dx = (double)HOLE_X - ARR_X, dy = (double)HOLE_Y - ARR_Y;
        double len = std::sqrt(dx * dx + dy * dy) + 0.001;
        x += dx / len * (11.0 * pull + 2.0 * std::sin(t * 0.11) * pull);
        y += dy / len * (11.0 * pull + 2.0 * std::cos(t * 0.09) * pull);
        if (t >= T_SINK && t < T_COLLAPSE) {
            x += std::sin(t * 0.4) * 2.0;
            y += std::cos(t * 0.33) * 1.5;
        }
        if (t >= T_IMPLODE && t < T_RETRIEVE) {
            double u = ch2end::smooth01(seg01(T_IMPLODE + 40, T_RETRIEVE));
            x = ch2end::lerp(x, (double)ARR_X, u);
            y = ch2end::lerp(y, (double)ARR_Y, u);
        }
        if (t >= T_RETRIEVE && t < T_RETRIEVE + 110) {
            x = ARR_X + std::sin(t * 0.05) * 1.5;
            y = ARR_Y + std::sin(t * 0.07) * 1.2;
        }
        if (t >= T_RETRIEVE + 110 && t < T_ATTACH) {
            double u = ch2end::smooth01(seg01(T_RETRIEVE + 110, T_ATTACH));
            double sx = shipAxisX(), sy = shipAxisY();
            double dockX = sx, dockY = sy + 44.0;
            x = ch2end::lerp((double)ARR_X, dockX, u);
            y = ch2end::lerp((double)ARR_Y, dockY, u) - std::sin(u * ch2end::PI) * 26.0;
        } else if (t >= T_ATTACH) {
            x = shipAxisX();
            y = shipAxisY() + 44.0;
        }
    }
    double arrayTiltAt() const {
        int t = timer;
        double p = (t >= T_HOLE) ? 1.0 : ch2end::smooth01(seg01(T_ANOMALY, T_HOLE));
        double tilt = 0.12 * p + 0.025 * std::sin(t * 0.09) * p;
        if (t >= T_SNAP && t < T_SNAP + 60) tilt += 0.10 * std::sin((t - T_SNAP) * 0.35);
        if (t >= T_ATTACH) tilt = 0.02 * std::sin(t * 0.08);
        return tilt;
    }
    double arrayAlphaAt() const {
        if (timer < 34) return 0.0;
        return ch2end::smooth01((timer - 34) / 80.0);
    }

    // 实验室整体压暗（胜利段保持明亮，异常段灯光失稳，黑洞段转暗）
    double labDarkAt() const {
        int t = timer;
        double dark;
        if (t < 60) dark = 140.0 * (1.0 - t / 60.0) + 14.0;
        else if (t < T_RELIEF) dark = ch2end::lerp(34.0, 6.0, ch2end::smooth01((t - 60) / 90.0));
        else if (t < T_SILENCE) dark = 6.0;
        else if (t < T_ANOMALY) dark = 8.0 + 8.0 * segS(T_SILENCE, T_ANOMALY);
        else if (t < T_HOLE) dark = 16.0 + 54.0 * ch2end::smoother01(seg01(T_ANOMALY, T_HOLE));
        else if (t < T_ESCAPE) dark = 70.0 + 22.0 * segS(T_HOLE, T_ESCAPE);
        else if (t < T_SINK) dark = 92.0 + 8.0 * segS(T_ESCAPE, T_SINK);
        else if (t < T_COLLAPSE) dark = 102.0;
        else if (t < T_IMPLODE) dark = 98.0;
        else if (t < T_RETRIEVE) dark = 100.0 - 16.0 * segS(T_IMPLODE, T_RETRIEVE);
        else if (t < T_FADE) dark = 84.0 - 6.0 * segS(T_RETRIEVE, T_FADE);
        else dark = 80.0;
        dark += 10.0 * lightFlickerAt() * std::sin(t * 0.47);
        return ch2end::dclamp(dark, 0.0, 180.0);
    }

    // ==========================================================
    // 更新（自动播放；时间轴只由 timer 推进，不等待任何输入）
    // ==========================================================
    void update(const Uint8* keys, AudioEngine& audio, ParticleManager& pm,
                FloatingTextManager& ft) {
        (void)keys; (void)pm; (void)ft;
        if (timer >= T_DONE) return;
        animFrame++;
        timer++;

        // v7 兼容字段：自动播放后这些输入状态不再使用
        waitingForEnter = false;
        ackedCue = -1;
        prevEnter = false;

        // 推力（只用于尾焰与速度线；不按任何键也自动全推力外逃）
        double target = shipThrustAt();
        thrust += (target - thrust) * 0.08;
        if (thrust < 0.02) thrust = 0.0;
        thrustMeter = thrust;

        int t = timer;

        // ---- 事件：白闪 / 震动 / 存档标记 + 与动画事件同步的音效 ----
        // 开场：与 Boss 死亡演出最后一帧的白闪/冲击环衔接
        if (t == 2) { shakeTimer = 24; audio.sndCutsceneBlast(); audio.sndDebrisRumble(); }
        if (t == 16) audio.sndMetalGroan();
        if (t == 26) audio.sndGlassBlowout();
        if (t == 70) { audio.sndDebrisRain(); audio.sndMetalGroan(); }
        if (t == 96) audio.sndDebrisLand();
        if (t == 118) audio.sndDebrisLand();

        // 假胜利：阵列上线 / 绿色确认 / 扫掠
        if (t == T_RELIEF - 42) audio.sndSystemTalk();
        if (t == T_RELIEF - 6) audio.sndSignalLock();
        if (t == T_RELIEF + 48) audio.sndCommsBeam();
        if (t == T_RELIEF + 92) audio.sndBell();      // 银铃第一次轻响（植入；返航时沉默）
        if (t == T_RELIEF + 150) audio.sndSystemTalk();

        // 寂静开始（BGM 场景切到静默；只留极轻的舱内/落物声，避免误以为音频卡死）
        if (t == T_SILENCE) silentStarted = true;
        if (t == T_SILENCE + 38) audio.sndDebrisLand();
        if (t == T_SILENCE + 105) audio.sndSystemTalk();
        if (t == T_SILENCE + 168) audio.sndCommsBeam();

        // 异常渐起：绿灯闪烁 → 金属呻吟 → 引力脉冲 → 警报 → 起升
        if (t == T_ANOMALY) audio.sndSystemTalk();
        if (t == T_ANOMALY + 42) audio.sndMetalGroan();
        if (t == T_ANOMALY + 86) audio.sndGravityPulse();
        if (t == T_ANOMALY + 130) audio.sndAlarmPulse();
        if (t == T_ANOMALY + 170) audio.sndDebrisLand();
        if (t == T_ANOMALY + 208) audio.sndGravityRiser();
        if (t == T_ANOMALY + 280) audio.sndSystemTalk();
        if (t == T_ANOMALY + 326) audio.sndGravityPulse();
        if (t == T_ANOMALY + 364) audio.sndMetalGroan();
        if (t == T_ANOMALY + 404) audio.sndHullCrack();
        if (t == T_ANOMALY + 440) audio.sndGravityPulse();

        // 黑洞成形：穹顶破口 / 残火 / 警报 / 引力脉冲
        if (t == T_HOLE) { flashAlpha = 90; shakeTimer = 26; audio.sndGravityBirth(); }
        if (t == T_HOLE + 28) audio.sndGlassBlowout();
        if (t == T_HOLE + 62) { audio.sndMetalGroan(); audio.sndDebrisRain(); }
        if (t == T_HOLE + 100) { audio.sndHullCrack(); audio.sndAlarmPulse(); }
        if (t == T_HOLE + 150) audio.sndGravityPulse();
        if (t == T_HOLE + 190) audio.sndDebrisRain();
        if (t == T_HOLE + 230) audio.sndHullCrack();
        if (t == T_HOLE + 270) audio.sndAlarmPulse();
        if (t == T_HOLE + 310) audio.sndGravityPulse();
        if (t == T_HOLE + 350) audio.sndMetalGroan();
        if (t == T_HOLE + 390) audio.sndDebrisRain();
        if (t == T_HOLE + 420) audio.sndGravityPulse();
        if (t == T_ESCAPE - 34) audio.sndThrusterBurst();

        // 外逃：全推力 / 引擎故障 / 能量缆发射→绷紧→断裂 / 折返
        if (t == T_ESCAPE) { shakeTimer = 16; audio.sndThrusterBurst(); }
        if (t == T_ESCAPE + 52) audio.sndAlarmPulse();
        if (t == T_ESCAPE + 82) audio.sndGravityStrain();
        if (t == T_ESCAPE + 112) audio.sndHullCrack();
        if (t == T_ESCAPE + 142) audio.sndGravityPulse();
        if (t == T_ESCAPE + 172) audio.sndThrusterBurst();
        if (t == 1700) { shakeTimer = 12; audio.sndHullCrack(); }   // 教练机引擎彻底熄火
        if (t == 1706) audio.sndThrusterBurst();                    // 熄火前最后两下咳嗽
        if (t == T_TETHER - 28) audio.sndGravityStrain();
        if (t == T_TETHER - 10) audio.sndWingmanLock();
        if (t == T_TETHER) audio.sndCommsBeam();
        if (t == T_TETHER + 10) audio.sndSignalLock();
        if (t == T_TETHER + 52) audio.sndGravityStrain();
        if (t == T_TETHER + 102) audio.sndThrusterBurst();
        if (t == T_TETHER + 152) audio.sndGravityStrain();
        if (t == T_TETHER + 176) { audio.sndHullCrack(); audio.sndFireCrackle(); }
        if (t == T_TETHER + 206) audio.sndGravityStrain();
        if (t == T_TETHER + 246) audio.sndHullCrack();
        if (t == T_SNAP) {
            flashAlpha = 120;
            shakeTimer = 32;
            audio.sndHullCrack();
            audio.sndExplosionSmall();
            audio.sndMetalGroan();
        }
        if (t == T_SNAP + 12) audio.sndGravityStrain();
        if (t == T_SNAP + 44) audio.sndThrusterBurst();
        if (t == 2250) audio.sndThrusterBurst();
        if (t == 2292) audio.sndGravityStrain();
        if (t == 2342) audio.sndSignalLock();       // 教练机翼灯最后闪两下
        if (t == 2382) {
            // 最后一次喷焰把长机推开（不是爆炸——她只是被视界吞没）
            flashAlpha = 36;
            shakeTimer = 14;
            audio.sndThrusterBurst();
            audio.sndHullCrack();
        }
        if (t == 2424) audio.sndGravityStrain();

        // 失去：慢镜头 → 跨视界（银铃 / 心跳）→ 黑暗
        if (t == T_LOSS) { shakeTimer = 8; audio.sndGravityPulse(); }
        if (t == T_LOSS + 120) audio.sndGravityStrain();
        if (t == T_LOSS + 240) { audio.sndGravityPulse(); audio.sndMetalGroan(); }
        if (t == T_LOSS + 380) audio.sndGravityStrain();
        if (t == T_LOSS + 460) audio.sndHullCrack();
        if (t == T_SINK) {
            bellRung = true;
            flashAlpha = 165;
            shakeTimer = 26;
            audio.sndGravityPulse();
            audio.sndBell();
            audio.sndHeartbeat();
        }
        if (t == T_SINK + 26) shakeTimer = 12;
        if (t == T_SINK + 40) audio.sndHeartbeat();
        if (t == T_SINK + 110) audio.sndHeartbeat();

        // 坍缩：黑洞收缩 → 内爆（白闪 + 冲击环）→ 碎片雨
        if (t == T_COLLAPSE) { audio.sndGravityPulse(); audio.sndDebrisRumble(); }
        if (t == T_COLLAPSE + 100) audio.sndGravityStrain();
        if (t == T_COLLAPSE + 160) audio.sndGravityStrain();
        if (t == T_IMPLODE - 110) audio.sndGravityRiser();
        if (t == T_IMPLODE) {
            collapseEventDone = true;
            deviceRevealed = true;
            flashAlpha = 255;
            shakeTimer = 44;
            audio.sndBlackHoleCollapse();
            audio.sndImplosion();
        }
        if (t == T_IMPLODE + 8) audio.sndDebrisRain();
        if (t == T_IMPLODE + 40) { shakeTimer = 16; audio.sndDebrisRain(); }
        if (t == T_IMPLODE + 90) audio.sndMetalGroan();
        if (t == T_IMPLODE + 150) audio.sndDebrisLand();
        if (t == T_IMPLODE + 210) audio.sndDebrisLand();

        // 归航：回收阵列 → 磁锁接合 → 独自离开
        if (t == T_RETRIEVE) audio.sndSystemTalk();
        if (t == T_RETRIEVE + 60) audio.sndCommsBeam();
        if (t == T_RETRIEVE + 112) audio.sndMagLock();
        if (t == T_ATTACH) {
            deviceAttached = true;
            shakeTimer = 8;
            audio.sndCommsBeam();
            audio.sndMagLock();
        }
        if (t == T_ATTACH + 50) audio.sndSignalLock();
        if (t == T_ATTACH + 100) audio.sndSystemTalk();
        if (t == T_ATTACH + 160) audio.sndSystemTalk();
        if (t == T_TURN_LEAVE + 18) audio.sndThrusterBurst();
        if (t == T_TURN_LEAVE + 120) audio.sndThrusterBurst();
        if (t == T_FADE) { shakeTimer = 0; audio.sndTransitionSwell(); }

        // ---- 连续环境音（由画面状态驱动）----
        if (t > T_HOLE + 80 && t < T_IMPLODE && (t % 53) == 0) audio.sndFireCrackle();
        if (t > T_IMPLODE + 150 && t < T_FADE && (t % 127) == 0) audio.sndFireCrackle();
        if (t > 40 && t < T_RELIEF + 30 && (t % 43) == 0) audio.sndDebrisLand();
        if (t > T_HOLE + 70 && t < T_ESCAPE && (t % 61) == 0) audio.sndDebrisLand();
        if (t > T_HOLE && t < T_IMPLODE && (t % 180) == 0) audio.sndAlarmPulse();
        if (t > T_HOLE && t < T_IMPLODE && (t % 150) == 0) {
            int pulse = 6 + (int)(10.0 * gravityAt());
            if (pulse > shakeTimer) shakeTimer = pulse;
            audio.sndGravityPulse();
        }
        if (t >= T_ESCAPE && t < T_SNAP && (t % 70) == 0) audio.sndThrusterBurst();
        if (t >= T_SNAP + 30 && t < 2420 && (t % 66) == 0) audio.sndThrusterBurst();
        if (t >= T_ATTACH + 90 && t < T_FADE && (t % 110) == 0) audio.sndThrusterBurst();

        // ---- 震动衰减 + 引力抖动（确定性）----
        if (shakeTimer > 0) shakeTimer--;
        double g = gravityAt();
        double amb = 0.0;
        if (t >= T_ANOMALY && t < T_HOLE)
            amb = 1.5 * ch2end::smooth01(seg01(T_ANOMALY, T_HOLE));
        else if (t >= T_HOLE && t < T_IMPLODE)
            amb = 2.6 + 2.2 * g;
        else if (t >= T_LOSS && t < T_SINK)
            amb = 1.4;
        else if (t >= T_SINK && t < T_COLLAPSE)
            amb = 0.9;
        double amp = amb;
        if (shakeTimer > 0) amp += 1.5 + 6.5 * (shakeTimer / 44.0) + 2.0 * g;
        if (amp > 0.01) {
            shakeX = (int)(std::sin(t * 1.93) * amp);
            shakeY = (int)(std::sin(t * 2.71 + 1.3) * amp * 0.72);
        } else { shakeX = 0; shakeY = 0; }

        if (flashAlpha > 0) {
            int decay = 8;
            if (t >= T_IMPLODE && t < T_IMPLODE + 6) decay = 11;
            if (t >= T_SINK && t < T_SINK + 6) decay = 10;
            flashAlpha -= decay;
            if (flashAlpha < 0) flashAlpha = 0;
        }

        // ---- 碎片：开场炸飞 → 假胜利段落定淡出（画面恢复整洁）→
        //      异常后四壁重新剥落、被吸向黑洞 ----
        if (t == T_RELIEF + 36) {
            for (size_t i = 0; i < shards.size(); ++i) shards[i].active = false;
            shards.clear();
        }
        if (t >= T_ANOMALY && t < T_IMPLODE) {
            int interval = 0;
            if (t < T_HOLE) interval = 22;
            else if (t < T_ESCAPE) interval = 13;
            else if (t < T_COLLAPSE) interval = 11;
            else interval = 26;
            if (interval > 0 && (t % interval) == 0) spawnShard(t);
            if (t >= T_HOLE && t < T_LOSS && (t % (interval * 2)) == 0) spawnShard(t + 77);
        }
        updateShards();

        // 收束：淡出段标记
        if (t >= T_FADE) silentStarted = true;
    }

    // 恢复玩家最终位置（交给 MISSION COMPLETE / 第三章前调用）
    void applyFinalPlayerPosition(Player& p) const {
        p.setX(400);
        p.setY(330);
    }

    // ==========================================================
    // 存档：字段顺序与 v7 完全一致（旧存档可继续读取）
    // ==========================================================
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(timer);
        ar.ioNum(shipStartX); ar.ioNum(shipStartY);
        ar.ioNum(thrust); ar.ioNum(thrustMeter);
        ar.ioNum(shakeTimer); ar.ioNum(shakeX); ar.ioNum(shakeY);
        ar.ioNum(flashAlpha);
        ar.ioBool(collapseEventDone);
        ar.ioBool(deviceRevealed);
        ar.ioBool(deviceAttached);
        ar.ioBool(bellRung);
        ar.ioBool(silentStarted);
        ar.ioVecObj(shards);
        ar.ioNum(animFrame);
        ar.ioBool(waitingForEnter);
        ar.ioNum(ackedCue);
        ar.ioBool(prevEnter);
    }

    // ==========================================================
    // 整帧渲染管线（世界画布 → 虚拟镜头 → 引力透镜 → 后处理 → 外框）
    // ==========================================================
    void render(SDL_Renderer* r, const Font& font, const Ch2LabScene& lab) {
        labView = &lab;
        if (timer >= T_DONE) return;
        if (!r) return;

        static SDL_Texture* sWorldBg = nullptr;
        static SDL_Texture* sWorldFx = nullptr;
        static SDL_Texture* sPicBg = nullptr;
        static SDL_Texture* sPicFx = nullptr;
        static SDL_Texture* sComposite = nullptr;
        static SDL_Renderer* sR = nullptr;
        if (sR != r) {
            sWorldBg = sWorldFx = sPicBg = sPicFx = sComposite = nullptr;
            sR = r;
        }
        if (!sWorldBg) {
            sWorldBg = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888,
                                         SDL_TEXTUREACCESS_TARGET, CW, CH);
            sWorldFx = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888,
                                         SDL_TEXTUREACCESS_TARGET, CW, CH);
            sPicBg = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888,
                                       SDL_TEXTUREACCESS_TARGET, WIN_WIDTH, WIN_HEIGHT);
            sPicFx = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888,
                                       SDL_TEXTUREACCESS_TARGET, WIN_WIDTH, WIN_HEIGHT);
            sComposite = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888,
                                           SDL_TEXTUREACCESS_TARGET, WIN_WIDTH, WIN_HEIGHT);
#if SDL_VERSION_ATLEAST(2,0,12)
            if (sWorldBg) SDL_SetTextureScaleMode(sWorldBg, SDL_ScaleModeLinear);
            if (sWorldFx) SDL_SetTextureScaleMode(sWorldFx, SDL_ScaleModeLinear);
            if (sPicBg) SDL_SetTextureScaleMode(sPicBg, SDL_ScaleModeLinear);
            if (sPicFx) SDL_SetTextureScaleMode(sPicFx, SDL_ScaleModeLinear);
            if (sComposite) SDL_SetTextureScaleMode(sComposite, SDL_ScaleModeLinear);
#endif
        }
        if (!sWorldBg || !sWorldFx || !sPicBg || !sPicFx || !sComposite) return;

        SDL_Texture* outer = SDL_GetRenderTarget(r);
        SDL_BlendMode prevBlend;
        SDL_GetRenderDrawBlendMode(r, &prevBlend);
        Cam cam = cameraAt();

        // ---- 1) 背景世界画布 ----
        SDL_SetRenderTarget(r, sWorldBg);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderClear(r);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        drawWorldBg(r);
        // ---- 2) 角色世界画布（透明底）----
        SDL_SetRenderTarget(r, sWorldFx);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 0);
        SDL_RenderClear(r);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        drawWorldActors(r);

        // ---- 3) 同一机位裁切两张画布 ----
        SDL_SetRenderTarget(r, sPicBg);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderClear(r);
        Ch2EndFX::composeCamera(r, sWorldBg, CW, CH, cam.zoom,
                                cam.fx + OX, cam.fy + OY, shakeX, shakeY);
        SDL_SetRenderTarget(r, sPicFx);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 0);
        SDL_RenderClear(r);
        Ch2EndFX::composeCamera(r, sWorldFx, CW, CH, cam.zoom,
                                cam.fx + OX, cam.fy + OY, shakeX, shakeY);

        // ---- 4) 背景 → 引力透镜；角色层在透镜之后清晰合成 ----
        // 坐标约定：composeCamera 已把 (cam.fx+OX, cam.fy+OY) 放到屏幕 (400+shakeX, 300+shakeY)，
        // 因此 sPicBg 里黑洞位于 (lensSX + shakeX, lensSY + shakeY)；而 warpLens 的 (cx,cy) 是
        // 源帧坐标、末尾的 shake 参数又是"输出整帧偏移"。若再把 shake 传给 warpLens，背景会被震
        // 第二次（2×）、角色仍是 1×，且透镜中心相对黑洞错位 1×shake。所以这里把透镜中心对齐
        // 到源帧里的黑洞、输出不再叠加 shake：背景与角色都只震 1×，透镜中心 = 黑洞屏幕位置。
        SDL_SetRenderTarget(r, sComposite);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderClear(r);
        double warp = warpAmount();
        double lensSX = 400.0 + ((double)HOLE_X - cam.fx) * cam.zoom;
        double lensSY = 300.0 + ((double)HOLE_Y - cam.fy) * cam.zoom;
        if (warp > 0.02) {
            Ch2EndFX::warpLens(r, sPicBg, lensSX + shakeX, lensSY + shakeY, warp, 0, 0);
        } else {
            SDL_RenderCopy(r, sPicBg, NULL, NULL);
        }
        // 角色层以"预乘 alpha"方式合成（渲染目标内累积的正是预乘颜色）
        {
            SDL_BlendMode premul = SDL_BLENDMODE_BLEND;
#if SDL_VERSION_ATLEAST(2,0,6)
            premul = SDL_ComposeCustomBlendMode(
                SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                SDL_BLENDOPERATION_ADD);
#endif
            SDL_SetTextureBlendMode(sPicFx, premul);
            SDL_SetTextureColorMod(sPicFx, 255, 255, 255);
            SDL_SetTextureAlphaMod(sPicFx, 255);
            SDL_RenderCopy(r, sPicFx, NULL, NULL);
            SDL_SetTextureBlendMode(sPicFx, SDL_BLENDMODE_BLEND);
        }

        // ---- 5) 合成帧 → 外层目标，做后处理 ----
        SDL_SetRenderTarget(r, outer);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderClear(r);
        SDL_RenderCopy(r, sComposite, NULL, NULL);
        drawPostFx(r, sComposite);
        drawOverlay(r, font);

        SDL_SetRenderDrawBlendMode(r, prevBlend);
    }

private:
    // ==========================================================
    // 碎片：生成 / 运动
    // ==========================================================
    void spawnShard(int seed) {
        if (shards.size() > 96) return;
        Shard s;
        // 从四壁剥落：x/y 由 hash 决定，避免 rand() 破坏读档可复现性
        int edge = (int)(ch2end::rnd(seed * 7 + 1) * 4.0) & 3;
        if (edge == 0) { s.x = ch2end::rnd(seed * 3 + 2) * WIN_WIDTH; s.y = -12.0; }
        else if (edge == 1) { s.x = ch2end::rnd(seed * 5 + 3) * WIN_WIDTH; s.y = WIN_HEIGHT + 12.0; }
        else if (edge == 2) { s.x = -12.0; s.y = ch2end::rnd(seed * 11 + 4) * WIN_HEIGHT; }
        else { s.x = WIN_WIDTH + 12.0; s.y = ch2end::rnd(seed * 13 + 5) * WIN_HEIGHT; }
        // 余震阶段先向内飘，引力阶段被加速拉向黑洞
        s.vx = (ch2end::rnd(seed * 17 + 6) - 0.5) * 0.55;
        s.vy = (ch2end::rnd(seed * 19 + 7) - 0.5) * 0.55;
        s.rot = ch2end::rnd(seed * 23 + 8) * ch2end::TWO_PI;
        s.rotV = (ch2end::rnd(seed * 29 + 9) - 0.5) * 0.014;
        s.size = 1.6 + ch2end::rnd(seed * 31 + 10) * 3.4;
        double k = ch2end::rnd(seed * 37 + 11);
        s.kind = (k < 0.16) ? 2 : ((k < 0.42) ? 1 : 0);
        s.active = true;
        shards.push_back(s);
    }

    void updateShards() {
        int t = timer;
        double g = gravityAt();
        // 慢镜头：坠落段碎片时间流速降低；内爆后反冲加速
        double timeScale = 1.0;
        if (t >= T_ESCAPE && t < T_LOSS) timeScale = 1.12;
        if (t >= T_LOSS && t < T_COLLAPSE) timeScale = 0.42;
        if (t >= T_IMPLODE) timeScale = 1.45;
        double cx = (double)HOLE_X, cy = (double)HOLE_Y;
        double R = holeRadiusAt();
        for (size_t i = 0; i < shards.size(); ++i) {
            Shard& s = shards[i];
            if (!s.active) continue;
            double dx = cx - s.x, dy = cy - s.y;
            double d = std::sqrt(dx * dx + dy * dy) + 0.001;
            double pull = g * 2050.0 / (d + 58.0);
            s.vx += (dx / d) * pull * 0.016 * timeScale;
            s.vy += (dy / d) * pull * 0.016 * timeScale;
            // 切向分量 → 螺旋坠落
            s.vx += (-dy / d) * pull * 0.008 * timeScale;
            s.vy += (dx / d) * pull * 0.008 * timeScale;
            // 低引力 / 胜利段：阻尼让碎片慢慢停下来漂浮
            if (g < 0.08) {
                s.vx *= 0.970;
                s.vy *= 0.970;
            }
            // 坍缩瞬间（T_IMPLODE）碎片的反冲
            if (t >= T_IMPLODE && t < T_IMPLODE + 40) {
                double k = (T_IMPLODE + 40 - t) / 40.0;
                s.vx -= dx / d * 5.5 * k;
                s.vy -= dy / d * 5.5 * k;
            }
            s.x += s.vx * timeScale;
            s.y += s.vy * timeScale;
            s.rot += s.rotV * (0.6 + g) * timeScale;
            if (d < R + 2.0 || s.x < -100 || s.x > WIN_WIDTH + 100 ||
                s.y < -100 || s.y > WIN_HEIGHT + 100) {
                s.active = false;
            }
        }
        // 限制存档体积：失活碎片定期清掉
        if (shards.size() > 48) {
            shards.erase(std::remove_if(shards.begin(), shards.end(),
                [](const Shard& s) { return !s.active; }), shards.end());
        }
    }

    // ==========================================================
    // 虚拟镜头：分段推拉摇移 + 手持呼吸感 + 事件冲击
    // ==========================================================
    struct Cam { double zoom; double fx, fy; };

    Cam cameraAt() const {
        int t = timer;
        const ch2end::Key Z[] = {
            {0, 1.00}, {T_RELIEF, 1.05}, {300, 1.12}, {345, 1.36}, {385, 1.42},
            {425, 1.40}, {470, 1.20}, {530, 1.14}, {T_ANOMALY, 1.14},
            {900, 1.18}, {T_HOLE, 1.22}, {1340, 1.24}, {1500, 1.20}, {T_ESCAPE, 1.16},
            {1800, 1.12}, {T_TETHER, 1.22}, {2040, 1.22}, {T_SNAP, 1.24},
            {2170, 1.18}, {2250, 1.18},
            {2340, 1.22}, {2380, 1.24}, {T_LOSS, 1.26}, {2700, 1.30}, {T_SINK, 1.34},
            {3120, 1.30}, {T_COLLAPSE, 1.18}, {T_IMPLODE, 1.10}, {3700, 1.12},
            {T_RETRIEVE, 1.20}, {3960, 1.20}, {T_ATTACH, 1.20}, {4120, 1.18},
            {4300, 1.12}, {T_FADE, 1.08}, {T_DONE, 1.06}
        };
        const ch2end::Key FX[] = {
            {0, 400.0}, {T_RELIEF, 425.0}, {300, 452.0}, {345, 438.0}, {385, 432.0},
            {425, 434.0}, {470, 472.0}, {530, 486.0}, {T_ANOMALY, 485.0},
            {900, 515.0}, {T_HOLE, 545.0}, {1340, 535.0},
            {1500, 510.0}, {T_ESCAPE, 490.0}, {1800, 460.0}, {T_TETHER, 450.0},
            {2040, 450.0}, {T_SNAP, 440.0}, {2170, 430.0}, {2250, 490.0},
            {2340, 520.0}, {2380, 530.0}, {T_LOSS, 550.0}, {2700, 565.0},
            {T_SINK, 560.0}, {3120, 565.0}, {T_COLLAPSE, 535.0}, {T_IMPLODE, 495.0},
            {3700, 500.0}, {T_RETRIEVE, 520.0}, {3960, 550.0}, {T_ATTACH, 560.0},
            {4120, 540.0}, {4300, 490.0}, {T_FADE, 460.0}, {T_DONE, 450.0}
        };
        const ch2end::Key FY[] = {
            {0, 300.0}, {T_RELIEF, 303.0}, {300, 303.0}, {345, 311.0}, {385, 315.0},
            {425, 315.0}, {470, 305.0}, {530, 303.0}, {T_ANOMALY, 303.0},
            {900, 302.0}, {T_HOLE, 302.0}, {1340, 301.0}, {1500, 303.0},
            {T_ESCAPE, 305.0}, {1800, 306.0}, {T_TETHER, 315.0}, {2040, 315.0},
            {T_SNAP, 315.0}, {2170, 312.0}, {2250, 304.0}, {2340, 304.0},
            {2380, 302.0}, {T_LOSS, 302.0},
            {2700, 301.0}, {T_SINK, 299.0}, {3120, 300.0}, {T_COLLAPSE, 304.0},
            {T_IMPLODE, 308.0}, {3700, 307.0}, {T_RETRIEVE, 305.0}, {3960, 306.0},
            {T_ATTACH, 310.0}, {4120, 308.0}, {4300, 306.0}, {T_FADE, 305.0}, {T_DONE, 305.0}
        };
        double z = ch2end::track(t, Z, (int)(sizeof(Z) / sizeof(Z[0])));
        double fx = ch2end::track(t, FX, (int)(sizeof(FX) / sizeof(FX[0])));
        double fy = ch2end::track(t, FY, (int)(sizeof(FY) / sizeof(FY[0])));

        // 黑洞诞生 / 跨视界 / 内爆的呼吸式推镜
        if (t >= T_HOLE && t < T_HOLE + 140)
            z += 0.03 * (1.0 - ch2end::clamp01((t - T_HOLE) / 140.0));
        if (t >= T_SNAP && t < T_SNAP + 40)
            z += 0.025 * (1.0 - ch2end::clamp01((t - T_SNAP) / 40.0));
        if (t >= T_SINK && t < T_SINK + 80)
            z += 0.035 * (1.0 - ch2end::clamp01((t - T_SINK) / 80.0));
        if (t >= T_IMPLODE && t < T_IMPLODE + 70)
            z += 0.06 * (1.0 - ch2end::clamp01((t - T_IMPLODE) / 70.0));

        // 手持呼吸感（动画帧驱动；自动播放中与 timer 同步）
        int at = animFrame;
        double hand = 0.9;
        if (t >= T_ANOMALY && t < T_HOLE) hand = 1.1;
        if (t >= T_HOLE && t < T_LOSS) hand = 1.5;
        if (t >= T_LOSS && t < T_COLLAPSE) hand = 1.0;
        if (t >= T_COLLAPSE && t < T_RETRIEVE) hand = 1.3;
        if (t >= T_RETRIEVE) hand = 0.8;
        double ox = (std::sin(at * 0.017) * 1.5 + std::sin(at * 0.047 + 2.0) * 0.8) * hand;
        double oy = (std::sin(at * 0.021 + 1.0) * 1.2 + std::sin(at * 0.061) * 0.6) * hand;

        Cam c;
        c.zoom = ch2end::dclamp(z, 1.0, 1.55);
        c.fx = ch2end::dclamp(fx + ox / c.zoom, -240.0, 1040.0);
        c.fy = ch2end::dclamp(fy + oy / c.zoom, -160.0, 780.0);
        return c;
    }

    // ==========================================================
    // 世界层：角色合成顺序
    // ==========================================================
    void drawWorldActors(SDL_Renderer* r) const {
        drawShards(r);
        drawAnomalyAmbient(r);
        drawVictoryFx(r);
        drawHolePass(r, false);      // 外晕 / 背面吸积盘 / 透镜弧
        drawArray(r);
        drawRetrievalFx(r);
        drawTether(r);
        drawTrainer(r);
        drawHolePass(r, true);       // 事件视界 / 前景盘 / 光子环（遮挡被吞入的教练机）
        drawShip(r);
        drawForeground(r);
    }

    // ==========================================================
    // 世界层 · 背景：直接复用 Boss 战的 Ch2LabScene 作为底座
    // （保证从 Boss 爆炸过渡到过场时是同一个房间），再叠加破坏层。
    // ==========================================================
    void drawWorldBg(SDL_Renderer* r) const {
        drawExtendedBase(r);
        drawLabBase(r);
        drawRoomMargins(r);
        drawOpeningBlast(r);
        drawDamageLayers(r);
    }

    // 与 Ch2LabScene::drawWallBase / drawFloor 相同的配色公式，铺满 1600x1200 画布，
    // 让实验室 800x600 区域之外的镜头边距也保持同一个房间的色调。
    void drawExtendedBase(SDL_Renderer* r) const {
        const double cy = labView ? labView->cy : 330.0;
        for (int y = 0; y < CH; ++y) {
            double wy = (double)(y - OY);
            int rr, gg, bb;
            if (wy < cy) {
                double u = ch2end::clamp01(wy / 600.0);
                rr = (int)(8.0 + 6.0 * (1.0 - u));
                gg = (int)(10.0 + 8.0 * (1.0 - u));
                bb = (int)(15.0 + 12.0 * (1.0 - u));
            } else {
                double u = ch2end::clamp01((wy - cy) / (600.0 - cy));
                int shade = (int)(12.0 + 18.0 * u);
                rr = shade; gg = shade + 3; bb = shade + 10;
            }
            ch2end::fillR(r, 0, y, CW, 1, rr, gg, bb, 255);
        }
    }

    void drawLabBase(SDL_Renderer* r) const {
        if (!labView) return;
        SDL_Rect vp = {OX, OY, 800, 600};
        SDL_RenderSetViewport(r, &vp);
        labView->draw(r);
        SDL_RenderSetViewport(r, nullptr);

        int t = timer;
        // 电影化压暗：胜利段尽量保留实验室原有的冷蓝灯光，异常后才逐渐失稳、转暗。
        double dark = labDarkAt();
        ch2end::fillR(r, 0, 0, CW, CH, 0, 0, 0, ch2end::clampi((int)dark, 0, 255));
        // 顶部冷雾 / 底部暖灰，压低实验室线框的"图纸感"
        for (int i = 0; i < 10; ++i) {
            double u = i / 10.0;
            ch2end::fillR(r, 0, (int)(u * CH * 0.55), CW, 8, 18, 26, 42,
                          (int)(8 * (1.0 - u)));
            ch2end::fillR(r, 0, (int)(CH - u * CH * 0.35) - 8, CW, 8, 44, 34, 26,
                          (int)(10 * (1.0 - u)));
        }
        // 四周暗角（比后处理更重，让注意力落在爆心与飞船）
        double vig = 0.55 + 0.45 * ch2end::smooth01(seg01(T_ANOMALY, T_HOLE));
        for (int k = 0; k < 30; ++k) {
            int a = (int)(5.0 * (1.0 - k / 30.0) * vig);
            if (a <= 0) continue;
            ch2end::boxStroke(r, k * 2, k, CW - k * 4, CH - k * 2, 0, 0, 0, a);
        }
        // 爆炸后的烟尘薄雾（胜利段逐渐散去，不遮住阵列与双机）
        double haze = 1.0 - ch2end::smooth01(seg01(60, T_RELIEF + 80));
        haze = std::max(haze, 0.35 * ch2end::smooth01(seg01(T_HOLE, T_HOLE + 200)));
        for (int i = 0; i < 12; ++i) {
            double x = ch2end::rnd(i * 401 + 3) * CW;
            double y = ch2end::rnd(i * 409 + 5) * CH;
            ch2end::softDisc(r, (int)x, (int)y, 120 + (int)(ch2end::rnd(i * 419 + 7) * 160),
                             34, 40, 52, (int)(3 + 5 * haze), 7);
        }
        (void)t;
    }

    // 实验室 800x600 之外的边距：延续球厅的壳体弧线与墙脚灯带，
    // 避免镜头推近/横移时露出"空画布"。
    void drawRoomMargins(SDL_Renderer* r) const {
        const double domeX = (double)CX(400.0);
        const double domeY = (double)CY(330.0);
        for (int k = 0; k < 6; ++k) {
            int rad = 380 + k * 74;
            int aa = 26 - k * 3;
            for (int i = 0; i < 60; ++i) {
                double a0 = ch2end::PI + ch2end::PI * i / 60.0;
                double a1 = ch2end::PI + ch2end::PI * (i + 1) / 60.0;
                ch2end::lineA(r, domeX + std::cos(a0) * rad, domeY + std::sin(a0) * rad,
                              domeX + std::cos(a1) * rad, domeY + std::sin(a1) * rad,
                              26, 34, 48, aa);
            }
        }
        // 侧墙结构柱（只在实验室画面之外可见）
        for (int side = 0; side < 2; ++side) {
            double bx = side ? (double)CX(1010.0) : (double)CX(-210.0);
            for (int k = 0; k < 2; ++k) {
                double x = bx + (side ? -k * 26.0 : k * 26.0);
                ch2end::fillR(r, (int)x, 0, 20, CH, 9, 11, 16, 235);
                ch2end::lineA(r, x + (side ? 2 : 16), 0, x + (side ? 2 : 16), CH,
                              84, 112, 148, 38);
            }
        }
        // 地板的透视延伸（与 lab 同色系）
        for (int i = -8; i <= 8; ++i) {
            int xTop = (int)CX(400.0) + i * 20;
            int xBot = (int)CX(400.0) + i * 150;
            ch2end::lineA(r, xTop, (double)CY(330.0) + 2, xBot, CH, 46, 56, 70, 30);
        }
    }

    // 井种诞生前的爆炸冲击：与 Boss 死亡演出的白闪/冲击环无缝衔接
    void drawOpeningBlast(SDL_Renderer* r) const {
        int t = timer;
        if (t > 165) return;
        double hx = (double)CX(HOLE_X), hy = (double)CY(HOLE_Y);
        double u = ch2end::clamp01((double)t / 160.0);
        // 核心余晖
        ch2end::softDisc(r, (int)hx, (int)hy, (int)(130 * (1.0 - u) + 22),
                         255, 230, 204, (int)(135 * (1.0 - u)), 14);
        // 三重冲击环
        for (int k = 0; k < 3; ++k) {
            double rr = 18.0 + t * (7.2 - k * 0.6);
            int aa = (int)((1.0 - u) * (225 - k * 55));
            if (aa <= 0) continue;
            ch2end::ringA(r, (int)hx, (int)hy, (int)rr, 255, 236, 212, aa);
            ch2end::ringA(r, (int)hx, (int)hy, (int)(rr * 1.03) + 2, 255, 182, 126, aa / 2);
        }
        // 放射状射线（爆炸的第一瞬）
        for (int i = 0; i < 26; ++i) {
            double ang = ch2end::rnd(i * 17 + 3) * ch2end::TWO_PI;
            double len = (40.0 + 185.0 * ch2end::rnd(i * 23 + 5)) * (0.4 + u);
            double a0 = 0.5 + u * 4.0;
            int aa = (int)((1.0 - u) * 135);
            ch2end::lineA(r, hx + std::cos(ang) * a0, hy + std::sin(ang) * a0,
                          hx + std::cos(ang) * len, hy + std::sin(ang) * len,
                          255, 218 - i % 3 * 30, 154, aa);
        }
        // Aggregatrix 的六边形细胞膜残片：交代"实验室是被这艘 Boss 的核心塌缩撕开的"
        for (int k = 0; k < 7; ++k) {
            double ang = ch2end::rnd(k * 61 + 3) * ch2end::TWO_PI;
            double spd = 1.4 + ch2end::rnd(k * 67 + 5) * 2.4;
            double d = 20.0 + spd * t;
            double hxx = hx + std::cos(ang) * d;
            double hyy = hy + std::sin(ang) * d * 0.85;
            double rr = 24.0 + ch2end::rnd(k * 71 + 7) * 30.0;
            double rot = ang + t * 0.01 * (k % 2 ? 1 : -1);
            SDL_Point hexP[6];
            for (int q = 0; q < 6; ++q) {
                double a = rot + q * ch2end::PI / 3.0;
                hexP[q] = {(int)(hxx + std::cos(a) * rr * (1.0 + 0.12 * std::sin(q * 2.1 + k))),
                           (int)(hyy + std::sin(a) * rr * 0.9)};
            }
            int aa = (int)((1.0 - u) * 155);
            ch2end::fillPolyA(r, hexP, 6, 42, 14, 16, aa);
            for (int q = 0; q < 6; ++q) {
                ch2end::lineA(r, hexP[q].x, hexP[q].y, hexP[(q + 1) % 6].x, hexP[(q + 1) % 6].y,
                              255, 128, 86, aa);
            }
        }
        // 向外飞散的炽热碎屑
        for (int i = 0; i < 38; ++i) {
            double ang = ch2end::rnd(i * 31 + 7) * ch2end::TWO_PI;
            double spd = 1.5 + ch2end::rnd(i * 41 + 9) * 5.5;
            double d = spd * t * (1.0 - u * 0.4);
            double x = hx + std::cos(ang) * d;
            double y = hy + std::sin(ang) * d * 0.8 + 0.02 * t * t * 0.15;
            int aa = (int)((1.0 - u) * 225);
            ch2end::fillR(r, (int)x, (int)y, 2, 2, 255, 198 - i % 4 * 20, 120, aa);
        }
        // 冲击波掠过实验室的冷色反光（让"整个房间"都感到那一下）
        if (t < 90) {
            double k = 1.0 - t / 90.0;
            ch2end::softDisc(r, (int)CX(400.0), (int)CY(300.0), (int)(120 + (90 - t) * 5.0),
                             130, 180, 235, (int)(16 * k), 10);
        }
    }

    // 破坏层：穹顶破口 / 裂纹 / 火 / 红灯 / 烟 / 尘 / 地板废墟
    void drawDamageLayers(SDL_Renderer* r) const {
        int t = timer;
        const double bx = (double)CX(640.0);
        const double by = (double)CY(150.0);
        // 穹顶裂纹：先于破口绘制，让裂口内部的玻璃被后面的破口填黑盖住。
        {
            int startT = T_HOLE - 90;
            int growth = ch2end::clampi((t - startT) / 2, 0, 250);
            double crackFade = 1.0 - 0.5 * ch2end::smooth01((double)(t - (T_HOLE + 200)) / 600.0);
            if (growth > 0 && t < T_IMPLODE + 160) {
                for (int k = 0; k < 12; ++k) {
                    double ang = ch2end::PI * (0.04 + 0.92 * ch2end::rnd(k * 31 + 5))
                               + 0.04 * std::sin(animFrame * 0.01 + k * 2.0);
                    double px = bx, py = by;
                    int segs = 10;
                    for (int s = 1; s <= segs; ++s) {
                        double len = growth * (0.5 + 0.55 * ch2end::rnd(k * 37 + s * 19)) / segs;
                        ang += (ch2end::rnd(k * 41 + s * 23) - 0.5) * 0.34;
                        double nx = px + std::cos(ang) * len;
                        double ny = py + std::sin(ang) * len * 0.95;
                        ch2end::lineA(r, px, py, nx, ny, 255, 128, 82,
                                      (int)(30 * crackFade));
                        ch2end::lineA(r, px, py, nx, ny, 236, 226, 212,
                                      (int)(46 * crackFade));
                        px = nx; py = ny;
                    }
                }
            }
        }

        // 破口（爆炸点斜上方，向穹顶外侧撕开）：黑洞成形时才真正裂开
        double open = breachOpenAt();
        if (open > 0.01) {
            const int N = 16;
            SDL_Point hole[16];
            double rad = 30.0 + 82.0 * open;
            for (int i = 0; i < N; ++i) {
                double a = ch2end::TWO_PI * i / N;
                double jitter = 0.84 + 0.28 * ch2end::rnd(i * 41 + 3)
                              + 0.035 * std::sin(animFrame * 0.02 + i);
                hole[i] = {(int)(bx + std::cos(a) * rad * 1.32 * jitter),
                           (int)(by + std::sin(a) * rad * 0.96 * jitter)};
            }
            ch2end::fillPolyA(r, hole, N, 1, 2, 5, 255);
            // 破口外：星云 + 远处星光
            ch2end::softDisc(r, (int)(bx - rad * 0.2), (int)(by + rad * 0.1),
                             (int)(rad * 1.1), 44, 72, 138, 26, 9);
            ch2end::softDisc(r, (int)(bx + rad * 0.4), (int)(by - rad * 0.3),
                             (int)(rad * 0.6), 120, 96, 160, 14, 7);
            for (int i = 0; i < 54; ++i) {
                double sx = bx - rad * 1.4 + ch2end::rnd(i * 7 + 21) * rad * 2.8;
                double sy = by - rad * 1.0 + ch2end::rnd(i * 11 + 23) * rad * 1.7;
                double dx = (sx - bx) / 1.32, dy = (sy - by) / 0.96;
                if (dx * dx + dy * dy > rad * rad * 0.94) continue;
                int b = (int)(120 + 130 * ch2end::rnd(i * 13 + 25));
                ch2end::fillR(r, (int)sx, (int)sy, 1, 1, b, b, 255, 210);
            }
            // 破口边缘：灼热金属 + 冷光
            for (int i = 0; i < N; ++i) {
                int j = (i + 1) % N;
                ch2end::lineA(r, hole[i].x, hole[i].y, hole[j].x, hole[j].y, 255, 150, 80, 150);
                ch2end::lineA(r, hole[i].x, hole[i].y + 2, hole[j].x, hole[j].y + 2,
                              255, 214, 150, 60);
                ch2end::lineA(r, hole[i].x, hole[i].y - 1, hole[j].x, hole[j].y - 1,
                              96, 140, 200, 70);
            }
            // 破口内侧的冷光溢出：让"外面是太空"这件事读得出来
            for (int i = 0; i < N; ++i) {
                int j2 = (i + 1) % N;
                ch2end::lineA(r, hole[i].x, hole[i].y + 3, hole[j2].x, hole[j2].y + 3,
                              120, 170, 235, 26);
            }
            ch2end::softDisc(r, (int)bx, (int)(by + rad * 0.2), (int)(rad * 0.8),
                             60, 110, 190, 14, 8);
            // 悬垂的碎玻璃条
            for (int k = 0; k < 6; ++k) {
                double gx = bx - 108.0 + k * 40.0;
                double gy = by + 30.0;
                double sway = std::sin(animFrame * 0.012 + k * 1.9) * 4.0;
                SDL_Point shard[4] = {{(int)gx, (int)gy},
                                      {(int)(gx + 14.0), (int)(gy + 10.0)},
                                      {(int)(gx + 11.0 + sway), (int)(gy + 58.0 + k * 6.0)},
                                      {(int)(gx - 2.0 + sway), (int)(gy + 44.0 + k * 4.0)}};
                ch2end::fillPolyA(r, shard, 4, 36, 52, 78, 150);
                ch2end::lineA(r, shard[0].x, shard[0].y, shard[1].x, shard[1].y,
                              170, 210, 240, 90);
            }
        }

        // 爆心的持续余烬 / 引力辉光（黑洞出生前）
        if (t > T_ANOMALY + 100 && t < T_HOLE + 160) {
            double k = ch2end::smooth01(seg01(T_ANOMALY + 100, T_HOLE - 60))
                     * (1.0 - ch2end::smooth01(seg01(T_HOLE + 60, T_HOLE + 160)));
            ch2end::softDisc(r, (int)CX((double)HOLE_X), (int)CY((double)HOLE_Y),
                             (int)(36 + 22 * k), 255, 168, 96, (int)(17 * k), 10);
        }

        drawFloorDamage(r);
        drawFires(r);
        drawAlarmLights(r);
        drawLightShafts(r);
        drawSmokeAndDust(r);
        drawForegroundStructures(r);
    }

    // ---------- 地板破坏 / 残骸 / 反光 ----------
    void drawFloorDamage(SDL_Renderer* r) const {
        int t = timer;
        // 地板上从爆心向外扩散的裂纹：异常段开始，黑洞成形时加速
        double k = crackGrowAt();
        if (k > 0.01) {
            for (int i = 0; i < 10; ++i) {
                double ang = 0.15 + i * 0.31 + ch2end::rnd(i * 53 + 3) * 0.2;
                double len = (70.0 + 330.0 * ch2end::rnd(i * 59 + 5)) * k;
                double px = (double)CX((double)HOLE_X), py = (double)CY((double)HOLE_Y);
                for (int s = 1; s <= 6; ++s) {
                    double nx = px + std::cos(ang) * len / 6.0;
                    double ny = py + std::sin(ang) * len / 6.0 * 0.42;
                    ch2end::lineA(r, px, py, nx, ny, 40, 30, 26, (int)(120 * k));
                    ch2end::lineA(r, px, py + 1, nx, ny + 1, 255, 150, 90, (int)(34 * k));
                    ch2end::lineA(r, px, py - 1, nx, ny - 1, 120, 180, 235, (int)(20 * k));
                    px = nx; py = ny;
                }
            }
        }
        // 地板反光（火光 / 红灯光池）
        struct Pool { double wx; double power; int cr, cg, cb; };
        const Pool pools[3] = {{655.0, 0.85, 255, 150, 70},
                               {250.0, 0.7, 255, 130, 60},
                               {430.0, 0.4, 255, 120, 60}};
        double fireOn = fireAt();
        for (int i = 0; i < 3; ++i) {
            ch2end::softEllipse(r, (int)CX(pools[i].wx), (int)CY(330.0) + 84,
                                34.0, 106.0, pools[i].cr, pools[i].cg, pools[i].cb,
                                (int)(12.0 * pools[i].power * fireOn));
        }
        // 爆心正下方的暖色倒影
        double gk = gravityAt();
        ch2end::softEllipse(r, (int)CX((double)HOLE_X), (int)CY(330.0) + 72, 42.0, 116.0,
                            255, 170, 100, (int)(15.0 * gk));
        // 地板碎块：前 8 块是 Boss 战落定的残骸（假胜利段就静静躺在地上）；
        // 其余 10 块在黑洞成形后继续从穹顶/墙面掉落。
        for (int i = 0; i < 18; ++i) {
            double alphaK = (i < 8) ? ch2end::smooth01(seg01(70, T_RELIEF + 30))
                                    : ch2end::smooth01(seg01(T_HOLE - 20, T_HOLE + 120));
            if (alphaK <= 0.01) continue;
            double x = CX(400.0) - 340.0 + ch2end::rnd(i * 83 + 11) * 760.0;
            double y = CY(330.0) + 24.0 + ch2end::rnd(i * 89 + 13) * 240.0;
            double sz = 5.0 + ch2end::rnd(i * 97 + 15) * 16.0;
            SDL_Point q[5] = {{(int)(x - sz), (int)y},
                              {(int)(x + sz * 0.6), (int)(y - sz * 0.4)},
                              {(int)(x + sz), (int)(y + sz * 0.2)},
                              {(int)(x - sz * 0.2), (int)(y + sz * 0.55)},
                              {(int)(x - sz), (int)y}};
            ch2end::fillPolyA(r, q, 4, (int)(10 * alphaK + 6), (int)(12 * alphaK + 8),
                              (int)(16 * alphaK + 10), 240);
            ch2end::lineA(r, x - sz, y, x + sz, y - sz * 0.2, 120, 96, 70,
                          (int)(52 * alphaK));
        }
        // 异常段：地板缝里透出的冷/暖光
        if (t >= T_ANOMALY + 100 && t < T_IMPLODE + 100) {
            double e = ch2end::smooth01(seg01(T_ANOMALY + 100, T_HOLE)) * (1.0 - ch2end::smooth01(seg01(T_IMPLODE, T_IMPLODE + 100)));
            ch2end::softEllipse(r, (int)CX((double)HOLE_X), (int)CY(330.0) + 70,
                                90.0 * (0.4 + e), 20.0 * (0.4 + e), 255, 190, 120,
                                (int)(24 * e));
        }
    }

    // ---------- 残火 ----------
    void drawFires(SDL_Renderer* r) const {
        int t = timer;
        double fireOn = fireAt();
        if (fireOn <= 0.01) return;
        struct Fire { double wx, wy, sc, ph; };
        const Fire fires[3] = {{655.0, 438.0, 0.86, 0.0}, {246.0, 438.0, 0.72, 2.1},
                               {438.0, 472.0, 0.52, 4.0}};
        for (int fi = 0; fi < 3; ++fi) {
            double fx = (double)CX(fires[fi].wx);
            double fy = (double)CY(fires[fi].wy);
            double sc = fires[fi].sc * fireOn;
            double breathe = 0.72 + 0.28 * std::sin(animFrame * 0.07 + fires[fi].ph);
            ch2end::softDisc(r, (int)fx, (int)fy, (int)(110 * sc), 255, 116, 44,
                             (int)(20 * breathe), 14);
            SDL_BlendMode prev;
            SDL_GetRenderDrawBlendMode(r, &prev);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
            for (int k = 0; k < 7; ++k) {
                double h = (56.0 + 30.0 * std::sin(animFrame * 0.13 + k * 1.7 + fi)) * sc;
                double w = (13.0 + 6.0 * ch2end::rnd(k * 17 + fi * 3)) * sc;
                double sway = std::sin(animFrame * 0.09 + k * 2.3) * 9.0 * sc;
                double cx0 = fx - 18.0 * sc + k * 7.0 * sc + sway * 0.4;
                SDL_Point flame[5] = {{(int)(cx0 - w), (int)fy},
                                      {(int)(cx0 - w * 0.7 + sway * 0.5), (int)(fy - h * 0.55)},
                                      {(int)(cx0 + sway), (int)(fy - h)},
                                      {(int)(cx0 + w * 0.55 + sway * 0.3), (int)(fy - h * 0.45)},
                                      {(int)(cx0 + w), (int)fy}};
                ch2end::fillPolyA(r, flame, 5, 255, 108 + k * 12, 28, (int)(54 - k * 5));
            }
            ch2end::softDisc(r, (int)fx, (int)(fy - 10 * sc), (int)(30 * sc),
                             255, 188, 110, (int)(56 * breathe), 10);
            SDL_SetRenderDrawBlendMode(r, prev);
        }
        (void)t;
    }

    // ---------- 红色应急灯 ----------
    void drawAlarmLights(SDL_Renderer* r) const {
        int t = timer;
        double active = alarmAt();
        if (active <= 0.01) return;
        if (t > T_IMPLODE + 200) return;
        double fade = 1.0;
        if (t > T_IMPLODE - 60)
            fade = 1.0 - ch2end::clamp01((double)(t - (T_IMPLODE - 60)) / 260.0) * 0.85;
        for (int k = 0; k < 3; ++k) {
            double lx = (double)CX(96.0 + k * 304.0);
            double ly = (double)CY(128.0 + k * 22.0);
            double pulse = std::pow(0.5 + 0.5 * std::sin(animFrame * 0.105 + k * 0.9), 3.0);
            double aa = pulse * fade * active;
            ch2end::fillR(r, (int)lx - 22, (int)ly - 7, 44, 13, 28, 24, 24, 255);
            ch2end::fillR(r, (int)lx - 16, (int)ly + 6, 32, 3, 156, 42, 34,
                          (int)(140 * aa));
            ch2end::softDisc(r, (int)lx, (int)ly + 8, 44, 255, 58, 40,
                             (int)(110 * aa), 10);
            SDL_BlendMode prev;
            SDL_GetRenderDrawBlendMode(r, &prev);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
            for (int s = 0; s < 3; ++s) {
                SDL_Point cone[4] = {{(int)lx - 13, (int)ly + 8},
                                     {(int)lx + 13, (int)ly + 8},
                                     {(int)(lx + 105 + s * 44), (int)CY(330.0) + 40},
                                     {(int)(lx - 105 - s * 44), (int)CY(330.0) + 40}};
                ch2end::fillPolyA(r, cone, 4, 120, 16, 12, (int)((3 + s * 3) * active * fade));
            }
            SDL_SetRenderDrawBlendMode(r, prev);
            // 旋转扫光
            if (k < 2) {
                double ang = std::sin(animFrame * 0.011 + k * 2.2) * 0.5 + (k ? 2.7 : 0.3);
                double len = 820.0;
                double ex = lx + std::cos(ang) * len;
                double ey = ly + std::sin(ang) * len * 0.5 + 380.0;
                SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
                for (int s = 0; s < 2; ++s) {
                    double sw = 18.0 + s * 24.0;
                    SDL_Point beamP[4] = {{(int)(lx - sw * 0.4), (int)ly},
                                          {(int)(lx + sw * 0.4), (int)ly},
                                          {(int)(ex + sw), (int)ey},
                                          {(int)(ex - sw), (int)ey}};
                    ch2end::fillPolyA(r, beamP, 4, 120, 18, 12, (int)((4 + s * 3) * active * fade));
                }
                SDL_SetRenderDrawBlendMode(r, prev);
            }
        }
    }

    // ---------- 破口漏下的光柱 ----------
    void drawLightShafts(SDL_Renderer* r) const {
        int t = timer;
        double open = breachOpenAt();
        if (open <= 0.02) return;
        double dim = 1.0 - 0.55 * ch2end::smooth01(seg01(T_IMPLODE, T_IMPLODE + 300));
        const double x0 = (double)CX(640.0);
        const double y0 = (double)CY(150.0);
        SDL_BlendMode prev;
        SDL_GetRenderDrawBlendMode(r, &prev);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
        double amp = 0.6 + 0.4 * std::sin(animFrame * 0.013);
        for (int k = 0; k < 4; ++k) {
            double spread = 150.0 + k * 58.0;
            int aa = (int)((10 + k * 3) * amp * open * dim);
            SDL_Point beam[4] = {{(int)x0 - 26, (int)y0},
                                 {(int)x0 + 40, (int)y0 + 8},
                                 {(int)(x0 - spread * 0.5 - 120), (int)CY(330.0) + 60},
                                 {(int)(x0 - spread - 260), (int)CY(330.0) + 40}};
            ch2end::fillPolyA(r, beam, 4, 44, 76, 120, aa);
        }
        SDL_SetRenderDrawBlendMode(r, prev);
        // 光柱里的尘埃
        for (int i = 0; i < 46; ++i) {
            double u = std::fmod(ch2end::rnd(i * 101 + 3) + animFrame * 0.0012, 1.0);
            double x = x0 - 40.0 + (ch2end::rnd(i * 103 + 5) - 0.5) * 360.0 - u * 120.0;
            double y = y0 + u * 380.0;
            int aa = (int)(26 * (1.0 - u) * (0.5 + 0.5 * std::sin(animFrame * 0.05 + i)) * open * dim);
            ch2end::fillR(r, (int)x, (int)y, 1, 1, 160, 200, 240, aa);
        }
        (void)t;
    }

    // ---------- 烟雾 / 火星 / 尘埃 / 掉落碎屑 ----------
    void drawSmokeAndDust(SDL_Renderer* r) const {
        int t = timer;
        double open = breachOpenAt();
        double fireOn = fireAt();
        double g = gravityAt();
        // 冷烟从破口上方渗出
        if (open > 0.02) {
            for (int i = 0; i < 16; ++i) {
                double drift = std::fmod(animFrame * (0.05 + ch2end::rnd(i * 107 + 7) * 0.08)
                                         + ch2end::rnd(i * 109 + 9) * 900.0, 1100.0) - 120.0;
                double y = (double)CY(120.0) + ch2end::rnd(i * 127 + 13) * 160.0;
                int rad = 40 + (int)(ch2end::rnd(i * 131 + 15) * 80.0);
                int aa = (int)((4 + 7 * ch2end::rnd(i * 137 + 17)) * open);
                ch2end::softDisc(r, (int)((double)CX(640.0) - 120.0 + drift * 0.5), (int)y,
                                 rad, 30, 38, 52, aa, 8);
            }
        }
        // 暖烟从火场升起
        if (fireOn > 0.02) {
            for (int i = 0; i < 14; ++i) {
                double u = std::fmod(animFrame * (0.03 + ch2end::rnd(i * 107 + 7) * 0.05)
                                     + ch2end::rnd(i * 109 + 9) * 300.0, 300.0) / 300.0;
                double fx = (double)CX(655.0 - ch2end::rnd(i * 139 + 11) * 430.0);
                double fy = (double)CY(400.0) - u * 260.0;
                ch2end::softDisc(r, (int)(fx + u * 40.0), (int)fy,
                                 (int)(14 + u * 40), 52, 40, 32,
                                 (int)((1.0 - u) * 30 * fireOn), 8);
            }
        }
        // 火星 / 余烬
        if (fireOn > 0.02) {
            for (int i = 0; i < 54; ++i) {
                double cycle = 230.0 + ch2end::rnd(i * 137 + 17) * 200.0;
                double u = std::fmod(animFrame * (0.4 + ch2end::rnd(i * 139 + 19) * 0.6)
                                     + ch2end::rnd(i * 149 + 21) * cycle, cycle) / cycle;
                bool second = (i % 3 == 0);
                double bx = (double)CX(second ? 250.0 : 655.0);
                double by = (double)CY(438.0);
                double x = bx + (ch2end::rnd(i * 151 + 23) - 0.5) * 160.0
                           + std::sin(animFrame * 0.03 + i) * 14.0 * u;
                double y = by - u * (220.0 + ch2end::rnd(i * 157 + 25) * 140.0);
                int aa = (int)((1.0 - u) * (55 + 80 * ch2end::rnd(i * 163 + 27)) * fireOn);
                SDL_BlendMode prev;
                SDL_GetRenderDrawBlendMode(r, &prev);
                SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
                ch2end::fillR(r, (int)x, (int)y, 1, 2, 255,
                              120 + (int)(70 * ch2end::rnd(i * 167 + 29)), 40, aa);
                SDL_SetRenderDrawBlendMode(r, prev);
            }
        }
        // 破口持续掉落的碎屑/火花
        if (t > T_HOLE - 20 && t < T_IMPLODE + 40) {
            double k = 1.0 - ch2end::clamp01((t - T_IMPLODE) / 40.0);
            for (int i = 0; i < 22; ++i) {
                double cycle = 90.0 + ch2end::rnd(i * 191 + 37) * 130.0;
                double u = std::fmod(animFrame * (0.8 + ch2end::rnd(i * 193 + 39) * 0.8)
                                     + ch2end::rnd(i * 197 + 41) * cycle, cycle) / cycle;
                double x = (double)CX(640.0) + (ch2end::rnd(i * 199 + 43) - 0.5) * 200.0 - u * 60.0;
                double y = (double)CY(150.0) + u * (240.0 + ch2end::rnd(i * 211 + 45) * 160.0);
                int aa = (int)((1.0 - u) * 130 * k);
                ch2end::lineA(r, x, y, x + 1.0 + u * 4.0, y + 6.0 + u * 16.0,
                              255, 190, 120, aa);
            }
        }
        // 通用尘埃（被井种吸引）
        if (g > 0.05) {
            double hx = (double)CX((double)HOLE_X), hy = (double)CY((double)HOLE_Y);
            for (int i = 0; i < 60; ++i) {
                double ang = ch2end::rnd(i * 173 + 31) * ch2end::TWO_PI;
                double rr = 140.0 + ch2end::rnd(i * 179 + 33) * 620.0
                          - g * 50.0 * std::sin(animFrame * 0.02 + i);
                double x = hx + std::cos(ang) * rr * 1.1;
                double y = hy + std::sin(ang) * rr * 0.62;
                if (x < 0 || x > CW || y < 0 || y > CH) continue;
                int aa = (int)(14 + 30 * ch2end::rnd(i * 181 + 35));
                ch2end::fillR(r, (int)x, (int)y, 1, 1, 200, 206, 220, aa);
            }
        }
    }

    // ---------- 前景结构（断裂护栏 / 吊板 / 电缆）----------
    void drawForegroundStructures(SDL_Renderer* r) const {
        int t = timer;
        // 左上悬垂的断裂吊板（原实验室灯架）：黑洞撕开后才出现
        double broke = ch2end::smooth01(seg01(T_HOLE, T_HOLE + 80));
        if (broke > 0.02) {
            for (int k = 0; k < 3; ++k) {
                double bx = (double)CX(60.0 + k * 170.0);
                double by = (double)CY(20.0 + k * 26.0);
                double sway = std::sin(animFrame * 0.011 + k * 1.3) * 6.0;
                ch2end::fillR(r, (int)bx - 2, 0, 5, (int)by, 14, 18, 26, (int)(240 * broke));
                SDL_Point plate[4] = {{(int)(bx - 24 + sway), (int)by},
                                      {(int)(bx + 20 + sway), (int)(by + 6)},
                                      {(int)(bx + 8 + sway), (int)(by + 16)},
                                      {(int)(bx - 28 + sway), (int)(by + 11)}};
                ch2end::fillPolyA(r, plate, 4, 24, 30, 42, (int)(240 * broke));
                ch2end::lineA(r, bx - 24 + sway, by, bx + 20 + sway, by + 6, 118, 148, 178,
                              (int)(42 * broke));
            }
        }
        // 画面底部：断裂的观测台/护栏剪影
        {
            const int CY0 = CY(468.0), CY1 = CY(560.0), CY2 = CY(600.0);
            SDL_Point consoleP[6] = {{-120, CY1 + 20}, {190, CY0 + 40}, {260, CY1 + 60},
                                     {200, CY2}, {-120, CY2}, {-160, CY1 + 50}};
            ch2end::fillPolyA(r, consoleP, 5, 7, 9, 12, 255);
            ch2end::lineA(r, -120, 1010, 190, 1000, 118, 138, 158, 58);
            ch2end::lineA(r, 190, 1000, 260, 1090, 80, 96, 116, 44);
            double blink = 0.5 + 0.5 * std::sin(animFrame * 0.17);
            ch2end::fillR(r, 70, 988, 6, 3, 255, 60, 44, (int)(90 + 110 * blink));
            ch2end::softDisc(r, 72, 989, 14, 255, 60, 44, (int)(46 * blink), 8);
            SDL_Point railP[8] = {{980, 1000}, {1040, 990}, {1600, 1020},
                                  {1600, CH}, {1120, CH}, {1010, 1070},
                                  {950, 1050}, {980, 1000}};
            ch2end::fillPolyA(r, railP, 7, 7, 8, 11, 255);
            ch2end::lineA(r, 980, 1000, 1040, 990, 96, 112, 136, 38);
            for (int i = 0; i < 5; ++i) {
                double x = 1060.0 + i * 90.0;
                ch2end::lineA(r, x, 1002, x + 26, CH, 20, 24, 32, 230);
            }
        }
        // 天花板垂下的电缆（黑洞撕开后才垂落）
        if (broke > 0.02) {
            for (int k = 0; k < 7; ++k) {
                double bx = (double)CX(40.0 + k * 120.0 + ch2end::rnd(k * 53 + 7) * 40.0);
                double len = 70.0 + ch2end::rnd(k * 59 + 9) * 180.0;
                double sway = std::sin(animFrame * 0.011 + k * 1.3) * 8.0;
                double px = bx, py = (double)CY(0.0);
                for (int s = 1; s <= 6; ++s) {
                    double u = s / 6.0;
                    double nx = bx + sway * u + (ch2end::rnd(k * 61 + s * 13) - 0.5) * 9.0;
                    double ny = (double)CY(0.0) + len * u;
                    ch2end::lineA(r, px, py, nx, ny, 16, 20, 30, (int)(235 * broke));
                    ch2end::lineA(r, px + 1, py, nx + 1, ny, 66, 80, 104, (int)(36 * broke));
                    px = nx; py = ny;
                }
            }
        }
        // 爆炸瞬间的顶部粉尘
        if (t < 220) {
            double k = 1.0 - (double)t / 220.0;
            for (int i = 0; i < 40; ++i) {
                double x = ch2end::rnd(i * 71 + 9) * CW;
                double y = ch2end::rnd(i * 73 + 11) * (double)CY(300.0) + (1.0 - k) * 60.0;
                int aa = (int)(26 * k);
                ch2end::fillR(r, (int)x, (int)y, 2, 1, 150, 150, 150, aa);
            }
        }
    }

    // ==========================================================
    // 世界层：黑洞（事件视界 / 吸积盘 / 光子环 / 透镜弧 / 吸积流）
    // ==========================================================
    // 黑洞分两层绘制：far（外晕/背面吸积盘/透镜弧/吸积流）在教练机之前，
    // near（事件视界/前景盘/光子环/吞没闪光）在教练机之后 —— 让"被黑洞吞进去"
    // 真正被黑盘遮挡，而不是教练机叠在洞上淡出。
    void drawHolePass(SDL_Renderer* r, bool nearPass) const {
        int t = timer;
        double R = holeRadiusAt();
        double g = gravityAt();
        double hx = (double)CX((double)HOLE_X), hy = (double)CY((double)HOLE_Y);

        // ---- 内爆后的扩张冲击环（井种消失后的余波）----
        if (nearPass && t >= T_IMPLODE && t < T_IMPLODE + 150) {
            double u = (t - T_IMPLODE) / 150.0;
            for (int k = 0; k < 3; ++k) {
                double rr = (double)(u * (540.0 + k * 100.0));
                int aa = (int)((1.0 - u) * (225 - k * 52) * (1.0 - k * 0.16));
                ch2end::ellipseArc(r, hx, hy, rr * 1.15, rr * 0.82, 0.0, 0.0, ch2end::TWO_PI, 96,
                                   255, 244 - k * 30, 220 - k * 60, aa, 2);
            }
            ch2end::softDisc(r, (int)hx, (int)hy, (int)(66 * (1.0 - u)), 255, 230, 190,
                             (int)(185 * (1.0 - u)), 12);
        }
        // ---- 内爆前 12 帧：收缩的高亮环 / 闪白 ----
        if (nearPass && t >= T_IMPLODE - 12 && t < T_IMPLODE) {
            double u = (t - (T_IMPLODE - 12)) / 12.0;
            double rr = R * 1.5 + 8.0 * u;
            ch2end::ellipseArc(r, hx, hy, rr * 1.1, rr * 0.9, 0.0, 0.0, ch2end::TWO_PI, 64,
                               255, 250, 232, (int)(120 + 130 * u), 2);
            ch2end::softDisc(r, (int)hx, (int)hy, (int)(R * 2.0 + 10), 255, 240, 214,
                             (int)(60 + 120 * u), 10);
        }
        if (R <= 0.01) return;

        const double TILT = -0.10;
        double glowK = ch2end::clamp01(R / 26.0);
        if (!nearPass) {
        // ================= FAR：外晕 / 背面盘 / 透镜弧 / 吸积流 =================
        // ---- A) 外围引力辉光（克制，保持"黑"的主体）----
        // 先压暗周围空间，制造"光被吃掉"的暗影盘
        ch2end::softDisc(r, (int)hx, (int)hy, (int)(R * 3.2 + 26),
                         6, 8, 14, (int)(30 + 42 * g), 14);
        ch2end::softDisc(r, (int)hx, (int)hy, (int)(R * 2.8 + 26),
                         255, 192, 144, (int)(8 + 13 * g), 16);
        ch2end::softDisc(r, (int)hx, (int)hy, (int)(R * 1.9 + 16),
                         255, 224, 190, (int)(8 + 12 * g), 12);

        // ---- B) 针尖阶段：透镜环 / 被弯折的光弧 ----
        if (R < 4.6) {
            double k = R / 4.6;
            double rr = 10.0 + 15.0 * k;
            // 黑色针尖：先把"黑"立住，再画被弯折的亮环（避免看起来像橙色光球）
            double darkR = 2.0 + R * 2.0 + 1.6;
            ch2end::discA(r, (int)hx, (int)hy, (int)(darkR + 2.0), 0, 0, 0, 145);
            ch2end::discA(r, (int)hx, (int)hy, (int)darkR, 0, 0, 0, 255);
            ch2end::ellipseArc(r, hx, hy, rr, rr * 0.90, 0.0, 0.0, ch2end::TWO_PI, 48,
                               255, 244, 220, (int)(110 + 95 * k), 1);
            ch2end::ellipseArc(r, hx, hy, rr * 1.36, rr * 1.22, 0.0, 0.0, ch2end::TWO_PI, 56,
                               154, 200, 255, (int)(52 + 64 * k), 1);
            for (int q = 0; q < 4; ++q) {
                double a0 = q * (ch2end::PI * 0.5) + 0.4 + t * 0.03;
                ch2end::ellipseArc(r, hx, hy, rr * 1.18, rr * 1.06, 0.0, a0, a0 + 0.7, 10,
                                   255, 246, 224, (int)(80 + 90 * k), 1);
            }
            ch2end::softDisc(r, (int)hx, (int)hy, (int)(rr * 0.72), 255, 236, 206,
                             (int)(24 + 18 * k), 8);
        }

        // ---- C) 吸积盘：后半 ----
        // 背面盘面（上半：π..2π）
        for (int k = 0; k < 4; ++k) {
            double rf = 1.46 + k * 0.38;
            int aa = (int)((26 + 58 * (1.0 - k * 0.2)) * g * (0.55 + 0.45 * glowK));
            ch2end::ellipseArc(r, hx, hy, R * rf, R * rf * 0.34, TILT,
                               ch2end::PI, ch2end::TWO_PI, 56,
                               255, 198 - k * 24, 144 - k * 26, aa, 2 + (3 - k) / 2);
        }
        // 背面螺旋吸积流
        for (int k = 0; k < 7; ++k) {
            double base = k * ch2end::TWO_PI / 7.0 + t * 0.012;
            double px = 0.0, py = 0.0;
            const int N = 16;
            for (int q = 0; q <= N; ++q) {
                double f = (double)q / N;
                double rr = (R * 5.0 + 28.0) * (1.0 - f) + R * 1.32 * f;
                double ang = base + 2.0 * f + t * 0.018;
                double x = hx + std::cos(ang) * rr * 1.18;
                double y = hy + std::sin(ang) * rr * 0.62;
                if (q > 0 && std::sin(ang) < 0.0) {
                    int aa = (int)(g * (8 + 85 * f * f));
                    ch2end::lineA(r, px, py, x, y, 246, 226, 198, aa);
                }
                px = x; py = y;
            }
        }
        // 爱因斯坦环/被弯折的亮弧（上方）
        for (int k = 0; k < 2; ++k) {
            double rr = R * (2.2 + k * 0.6) + 6.0;
            int aa = (int)((50 - k * 16) * g * (0.4 + 0.6 * glowK));
            ch2end::ellipseArc(r, hx, hy, rr, rr * 0.84, TILT, -2.55, -0.60, 22,
                               190, 222, 255, aa, 1);
            ch2end::ellipseArc(r, hx, hy, rr * 0.94, rr * 0.80, TILT, 0.60, 2.55, 22,
                               255, 230, 196, aa, 1);
        }
        // 慢镜头坠落段：向视界汇聚的细吸积线
        if (t >= T_LOSS && t < T_SINK) {
            double u = (t - T_LOSS) / (double)(T_SINK - T_LOSS);
            for (int i = 0; i < 18; ++i) {
                double ang = ch2end::rnd(i * 331 + 71) * ch2end::TWO_PI;
                double travel = std::fmod(ch2end::rnd(i * 337 + 73) * 300.0
                                          + t * (3.0 + 9.0 * u), 300.0);
                double rr = 40.0 + 300.0 - travel;
                if (rr < R * 1.5) continue;
                double x0 = hx + std::cos(ang) * rr * 1.15;
                double y0 = hy + std::sin(ang) * rr * 0.66;
                double x1 = hx + std::cos(ang) * (rr - 18.0 - 24.0 * u) * 1.15;
                double y1 = hy + std::sin(ang) * (rr - 18.0 - 24.0 * u) * 0.66;
                int aa = (int)((1.0 - (rr - 40.0) / 300.0) * 86 * u);
                ch2end::lineA(r, x0, y0, x1, y1, 255, 220, 178, aa);
            }
        }
        return;
        }

        // ================= NEAR：事件视界 / 前景盘 / 光子环 / 吞没闪光 =================
        // 针尖暗核（让"黑"在亮环前就先立住）
        if (R < 4.6) {
            double darkR = 2.0 + R * 2.0 + 1.6;
            ch2end::discA(r, (int)hx, (int)hy, (int)(darkR + 2.0), 0, 0, 0, 145);
            ch2end::discA(r, (int)hx, (int)hy, (int)darkR, 0, 0, 0, 255);
        }
        // 暗影 + 事件视界（略放大黑盘，保证吞没时能挡住教练机）
        ch2end::discA(r, (int)hx, (int)hy, (int)(R * 1.52) + 2, 0, 0, 0, (int)(82 * g));
        ch2end::discA(r, (int)hx, (int)hy, (int)(R * 1.26) + 1, 0, 0, 0, 205);
        ch2end::discA(r, (int)hx, (int)hy, (int)(R * 1.07), 0, 0, 0, 255);
        // 前景盘面（下半：0..π），从视界前方穿过
        for (int k = 0; k < 4; ++k) {
            double rf = 1.38 + k * 0.36;
            int aa = (int)((40 + 84 * (1.0 - k * 0.2)) * g * (0.42 + 0.58 * glowK));
            ch2end::ellipseArc(r, hx, hy, R * rf, R * rf * 0.34, TILT,
                               0.0, ch2end::PI, 56,
                               255, 216 - k * 28, 164 - k * 32, aa, 2 + (3 - k) / 2);
        }
        // 前景螺旋流（下半，少量，强化"物质正被卷进去"）
        for (int k = 0; k < 4; ++k) {
            double base = k * ch2end::TWO_PI / 4.0 + 0.6 + t * 0.016;
            double px = 0.0, py = 0.0;
            const int N = 14;
            for (int q = 0; q <= N; ++q) {
                double f = (double)q / N;
                double rr = (R * 4.2 + 24.0) * (1.0 - f) + R * 1.36 * f;
                double ang = base + 2.1 * f + t * 0.018;
                double x = hx + std::cos(ang) * rr * 1.18;
                double y = hy + std::sin(ang) * rr * 0.62;
                if (q > 0 && std::sin(ang) >= 0.0) {
                    int aa = (int)(g * (26 + 90 * f * f));
                    ch2end::lineA(r, px, py, x, y, 255, 236, 208, aa);
                }
                px = x; py = y;
            }
        }
        // 光子环：一圈细亮环 + 一圈暖色外环
        if (R > 1.2) {
            ch2end::ellipseArc(r, hx, hy, R * 1.27, R * 1.22, TILT,
                               0.0, ch2end::TWO_PI, 84, 255, 248, 232,
                               (int)(185 * g), 1);
            ch2end::ellipseArc(r, hx, hy, R * 1.47, R * 1.38, TILT,
                               0.0, ch2end::TWO_PI, 84, 255, 208, 166,
                               (int)(72 * g), 1);
            // 一侧更亮的"多普勒增亮"弧
            double a0 = t * 0.11;
            ch2end::ellipseArc(r, hx, hy, R * 1.29, R * 1.24, TILT, a0, a0 + 1.15, 20,
                               255, 255, 246, (int)(225 * g), 1);
            ch2end::ellipseArc(r, hx, hy, R * 1.49, R * 1.40, TILT, a0 + 3.1, a0 + 4.1, 16,
                               255, 198, 148, (int)(105 * g), 1);
        }
        // 绕行热结
        for (int hk = 0; hk < 3; ++hk) {
            double ha = t * 0.045 + hk * 2.1;
            double hr = R * (1.62 + 0.26 * hk);
            double yy = std::sin(ha) * hr * 0.34;
            double xx = std::cos(ha) * hr;
            int aa = (int)(145 * g);
            ArtFX::starGlint(r, (int)(hx + xx), (int)(hy + yy), 2, 255, 234, 196, aa);
            ch2end::discA(r, (int)(hx + xx), (int)(hy + yy), 2, 255, 250, 232, aa);
        }
        // 最后一缕光：教练机被视界吞没前，在环缘挣扎一下然后熄灭
        if (t >= T_SINK - 34 && t < T_SINK + 24) {
            double u = ch2end::clamp01((t - (T_SINK - 34)) / 58.0);
            double a = std::sin(u * ch2end::PI);
            double lx = hx + R * 1.22;
            double ly = hy + std::sin(t * 0.35) * 4.0;
            ch2end::lineA(r, lx + 16.0 * (1.0 - u), ly, lx, ly, 255, 238, 210,
                          (int)(200 * a));
            ArtFX::starGlint(r, (int)lx, (int)ly, 2 + (int)(3 * a), 255, 240, 214,
                             (int)(235 * a));
            ch2end::softDisc(r, (int)lx, (int)ly, 10, 255, 230, 190, (int)(90 * a), 8);
        }
        // 跨过视界时的白热闪光环
        if (t >= T_SINK && t < T_SINK + 90) {
            double u = (t - T_SINK) / 90.0;
            int rr = (int)(R * 1.2 + u * 150.0);
            int aa = (int)((1.0 - u) * 240.0);
            ch2end::ringA(r, (int)hx, (int)hy, rr, 255, 250, 236, aa);
            ch2end::ringA(r, (int)hx, (int)hy, rr + 2, 255, 206, 156, aa / 2);
            ch2end::ringA(r, (int)hx, (int)hy, rr + 4, 150, 200, 255, aa / 3);
        }
        // 坍缩前的失控亮弧
        if (t >= T_COLLAPSE && t < T_IMPLODE) {
            double u = (t - T_COLLAPSE) / (double)(T_IMPLODE - T_COLLAPSE);
            int flashes = (u > 0.55) ? 3 : 1;
            for (int k = 0; k < flashes; ++k) {
                double a0 = ch2end::rnd(t * 7 + k * 31) * ch2end::TWO_PI;
                double span = 0.4 + ch2end::rnd(t * 11 + k * 37) * 0.9;
                ch2end::ellipseArc(r, hx, hy, R * 1.34, R * 1.24, TILT,
                                   a0, a0 + span, 14, 255, 230, 190,
                                   (int)(120 + 100 * u), 2);
            }
        }
        // 黑洞成形的第一下闪光
        if (t >= T_HOLE && t < T_HOLE + 80) {
            double u = (t - T_HOLE) / 80.0;
            int rr = (int)(2.0 + u * 70.0);
            ch2end::ringA(r, (int)hx, (int)hy, rr, 255, 240, 210, (int)((1.0 - u) * 190));
            ch2end::ringA(r, (int)hx, (int)hy, (int)(rr * 0.72), 150, 200, 255,
                          (int)((1.0 - u) * 110));
        }
    }

    // ==========================================================
    // 世界层：实验室碎片
    // ==========================================================
    void drawShards(SDL_Renderer* r) const {
        int t = timer;
        // 开场炸飞的碎片在假胜利段淡出：让"任务完成、实验室恢复安静"的画面干净下来。
        double fade = 1.0;
        if (t >= T_RELIEF - 80 && t < T_RELIEF + 37)
            fade = 1.0 - ch2end::smooth01((t - (T_RELIEF - 80)) / 116.0);
        if (fade <= 0.01) return;
        int fa = (int)(255 * fade);
        for (size_t i = 0; i < shards.size(); ++i) {
            const Shard& s = shards[i];
            if (!s.active) continue;
            double x = s.x + OX, y = s.y + OY;
            double cs = std::cos(s.rot), sn = std::sin(s.rot);
            double w = s.size, h = s.size * 0.55;
            SDL_Point p[4];
            p[0] = {(int)(x + (-w * cs - h * sn)), (int)(y + (-w * sn + h * cs))};
            p[1] = {(int)(x + ( w * cs - h * sn)), (int)(y + ( w * sn + h * cs))};
            p[2] = {(int)(x + ( w * cs + h * sn)), (int)(y + ( w * sn - h * cs))};
            p[3] = {(int)(x + (-w * cs + h * sn)), (int)(y + (-w * sn - h * cs))};
            if (s.size > 8.0) {
                double jag = 0.35 + 0.35 * ch2end::rnd((int)(s.rot * 97.0) + 7);
                p[2].x = (int)(x + (w * cs + h * sn) * jag);
                p[2].y = (int)(y + (w * sn - h * cs) * jag);
            }
            bool big = (s.size > 8.0);
            if (big) {
                if (s.kind == 0)      ch2end::fillPolyA(r, p, 4, 34, 48, 62, (int)(245 * fade));
                else if (s.kind == 1) ch2end::fillPolyA(r, p, 4, 24, 22, 21, (int)(248 * fade));
                else                  ch2end::fillPolyA(r, p, 4, 30, 28, 26, (int)(245 * fade));
                SDL_Point q[4] = {p[1], p[2],
                                  {(p[2].x + p[3].x) / 2, (p[2].y + p[3].y) / 2},
                                  {(p[1].x + p[0].x) / 2, (p[1].y + p[0].y) / 2}};
                ch2end::fillPolyA(r, q, 4, 16, 18, 22, (int)(160 * fade));
            } else if (s.kind == 0) ch2end::fillPolyA(r, p, 4, 62, 82, 100, (int)(225 * fade));
            else if (s.kind == 1) ch2end::fillPolyA(r, p, 4, 46, 43, 40, (int)(238 * fade));
            else                  ch2end::fillPolyA(r, p, 4, 60, 56, 52, (int)(225 * fade));
            // 残骸边缘被实验室余火/黑洞照亮的细边
            ch2end::lineA(r, p[0].x, p[0].y, p[1].x, p[1].y, 255, 150, 86,
                          (int)((big ? 34 : (s.kind == 1 ? 60 : 40)) * fade));
            if (s.kind == 0 && s.size > 2.2) {
                ch2end::lineA(r, x - w * cs, y - w * sn, x + w * cs, y + w * sn,
                              240, 252, 255, (int)(120 * fade));
            }
            double tdx = -s.vx * 3.0, tdy = -s.vy * 3.0;
            double tl = std::sqrt(tdx * tdx + tdy * tdy);
            if (tl > 26.0) { tdx = tdx / tl * 26.0; tdy = tdy / tl * 26.0; }
            ch2end::lineA(r, x, y, x + tdx, y + tdy, 210, 226, 240, (int)(70 * fade));
        }
        (void)fa;
    }

    // ==========================================================
    // 世界层：异常段的浮空残片 / 引力涟漪 / 上升尘埃
    // ==========================================================
    void drawAnomalyAmbient(SDL_Renderer* r) const {
        int t = timer;
        if (t < T_ANOMALY || t >= T_IMPLODE + 20) return;
        double hx = (double)CX((double)HOLE_X), hy = (double)CY((double)HOLE_Y);

        // ---- 引力涟漪：从爆心一圈圈推开的淡蓝/暖色弧 ----
        double rip = ch2end::smooth01(seg01(T_ANOMALY + 80, T_ANOMALY + 230));
        if (rip > 0.01) {
            double dim = 1.0;
            if (t >= T_HOLE) dim = 0.65;
            for (int k = 0; k < 2; ++k) {
                double ph = std::fmod((double)(t - (T_ANOMALY + 80)) + k * 70.0, 140.0) / 140.0;
                double rx = 20.0 + ph * 350.0;
                int aa = (int)((1.0 - ph) * 38.0 * rip * dim);
                ch2end::ellipseArc(r, hx, hy, rx, rx * 0.56, 0.0, 0.0, ch2end::TWO_PI, 60,
                                   150, 200, 255, aa, 1);
                if (aa > 4)
                    ch2end::ellipseArc(r, hx, hy, rx * 0.97, rx * 0.54, 0.0, 0.0,
                                       ch2end::TWO_PI, 60, 255, 220, 180, aa / 3, 1);
            }
        }

        // ---- 浮空残片：先是几片小碎片离地，随后全部被吸向黑洞 ----
        double absorb = ch2end::smooth01(seg01(T_ANOMALY + 130, T_LOSS));
        double R = holeRadiusAt();
        for (int i = 0; i < 22; ++i) {
            int startT = T_ANOMALY + 24 + i * 13;
            if (t < startT) continue;
            double u = ch2end::clamp01((t - startT) / 150.0);
            double bx = 120.0 + ch2end::rnd(i * 13 + 1) * 620.0;
            double by = 302.0 + ch2end::rnd(i * 17 + 3) * 180.0;
            double hgt = 12.0 + ch2end::rnd(i * 19 + 5) * 62.0;
            double lx = bx + std::sin(t * 0.04 + i * 1.7) * 6.0 * u;
            double ly = by - hgt * ch2end::smooth01(u) - std::sin(t * 0.03 + i) * 3.0 * u;
            double ang = ch2end::rnd(i * 23 + 7) * ch2end::TWO_PI
                       + t * (0.012 + 0.008 * ch2end::rnd(i * 29 + 9));
            double rr = 78.0 + ch2end::rnd(i * 31 + 11) * 100.0;
            double tx = (double)HOLE_X + std::cos(ang) * rr * 1.15;
            double ty = (double)HOLE_Y + std::sin(ang) * rr * 0.62;
            double x = ch2end::lerp(lx, tx, absorb * 0.92);
            double y = ch2end::lerp(ly, ty, absorb * 0.92);
            double dcx = x - HOLE_X, dcy = y - HOLE_Y;
            double dd = std::sqrt(dcx * dcx + dcy * dcy);
            if (dd < R * 1.9 + 8.0) continue;
            double al = ch2end::smooth01(u * 2.2)
                      * (1.0 - ch2end::smooth01(seg01(T_IMPLODE - 50, T_IMPLODE + 10)));
            if (al <= 0.02) continue;
            double rot = ch2end::rnd(i * 37 + 13) * ch2end::TWO_PI
                       + t * (0.018 + 0.03 * ch2end::rnd(i * 41 + 15));
            double sz = 2.6 + ch2end::rnd(i * 43 + 17) * 5.4;
            double cs = std::cos(rot), sn = std::sin(rot);
            double w = sz, h = sz * 0.52;
            int cx = (int)CX(x), cy = (int)CY(y);
            SDL_Point p[4] = {
                {(int)(cx + (-w * cs - h * sn)), (int)(cy + (-w * sn + h * cs))},
                {(int)(cx + ( w * cs - h * sn)), (int)(cy + ( w * sn + h * cs))},
                {(int)(cx + ( w * cs + h * sn)), (int)(cy + ( w * sn - h * cs))},
                {(int)(cx + (-w * cs + h * sn)), (int)(cy + (-w * sn - h * cs))}
            };
            int kind = i % 4;
            int aa = (int)(225 * al);
            if (kind == 0)      ch2end::fillPolyA(r, p, 4, 46, 62, 78, aa);
            else if (kind == 1) ch2end::fillPolyA(r, p, 4, 28, 27, 26, aa);
            else if (kind == 2) ch2end::fillPolyA(r, p, 4, 38, 36, 34, aa);
            else                ch2end::fillPolyA(r, p, 4, 22, 30, 40, aa);
            ch2end::lineA(r, p[0].x, p[0].y, p[1].x, p[1].y, 255, 168, 104,
                          (int)std::min(180.0, 70.0 * al + 40.0 * absorb));
            if (kind == 0) {
                ch2end::lineA(r, cx - w * cs, cy - w * sn, cx + w * cs, cy + w * sn,
                              240, 252, 255, (int)(130 * al));
            }
        }

        // ---- 上升尘埃：异常段先慢慢浮起，黑洞成形后向井心汇流 ----
        for (int i = 0; i < 46; ++i) {
            double bx = 130.0 + ch2end::rnd(i * 61 + 7) * 590.0;
            double by = 330.0 + ch2end::rnd(i * 67 + 9) * 160.0;
            double speed = 0.4 + ch2end::rnd(i * 71 + 11) * 0.9;
            double u = std::fmod(ch2end::rnd(i * 73 + 13) + t * 0.004 * speed, 1.0);
            double lift = (t < T_HOLE ? 46.0 : 92.0 + 40.0 * ch2end::rnd(i * 79 + 15));
            double x = bx + std::sin(t * 0.03 + i * 1.3) * 6.0;
            double y = by - u * lift;
            double pull = ch2end::smooth01(seg01(T_HOLE, T_ESCAPE)) * 0.55;
            double ha = ch2end::rnd(i * 83 + 17) * ch2end::TWO_PI;
            x = ch2end::lerp(x, (double)HOLE_X + std::cos(ha) * 70.0, pull);
            y = ch2end::lerp(y, (double)HOLE_Y + std::sin(ha) * 40.0, pull);
            double env = ch2end::smooth01(seg01(T_ANOMALY, T_ANOMALY + 200));
            int aa = (int)((0.35 + 0.5 * ch2end::rnd(i * 89 + 19)) * 95.0 * env * (1.0 - u * 0.45));
            if (aa > 0) ch2end::fillR(r, (int)CX(x), (int)CY(y), 1, 1, 208, 220, 236, aa);
        }
    }

    // ==========================================================
    // 世界层：假胜利的绿色确认 / 扫掠（全在 T_ANOMALY 之前）
    // ==========================================================
    void drawVictoryFx(SDL_Renderer* r) const {
        int t = timer;
        if (t < T_RELIEF - 55 || t >= T_ANOMALY) return;
        double ax = (double)CX((double)ARR_X);
        double ay = (double)CY((double)ARR_Y) + 14.0;
        // "假黎明"：穹顶左上方漏下一层暖白晨光 + 地板暖反光，
        // 让胜利段成为全片最亮、最干净的一刻（与后面的失稳/黑洞形成落差）。
        double dawn = ch2end::smooth01(seg01(T_RELIEF - 45, T_RELIEF + 60));
        if (t >= T_SILENCE) dawn *= 0.8;
        ch2end::softDisc(r, (int)CX(262.0), (int)CY(34.0), 290, 255, 226, 188,
                         (int)(27 * dawn), 12);
        ch2end::softEllipse(r, (int)CX(382.0), (int)CY(330.0) + 36, 236.0, 42.0,
                            255, 222, 186, (int)(15 * dawn));
        // 从阵列向外扩散的两圈绿色扫描环：任务确认
        if (t < T_RELIEF + 180) {
            double u = ch2end::clamp01((t - (T_RELIEF - 55)) / 235.0);
            for (int k = 0; k < 2; ++k) {
                double ph = ch2end::clamp01(u - k * 0.16);
                if (ph <= 0.01 || ph >= 0.99) continue;
                double rx = 24.0 + ph * 450.0;
                int aa = (int)((1.0 - ph) * 96.0 * (1.0 - k * 0.35));
                ch2end::ellipseArc(r, ax, ay, rx, rx * 0.42, 0.0, 0.0, ch2end::TWO_PI, 58,
                                   110, 255, 190, aa, 1);
                ch2end::ellipseArc(r, ax, ay, rx * 0.955, rx * 0.40, 0.0, 0.0,
                                   ch2end::TWO_PI, 48, 190, 255, 224, aa / 2, 1);
            }
        }
        // 绿色脉动：代表"阵列在线、任务确认"；进入寂静后放轻
        double pul = (t < T_SILENCE) ? 1.0 : 0.62;
        double ph = std::fmod((double)(t - (T_RELIEF - 40) + 4000), 88.0) / 88.0;
        double rx = 28.0 + ph * 150.0;
        int aa = (int)((1.0 - ph) * 40.0 * pul);
        ch2end::ellipseArc(r, ax, ay, rx, rx * 0.44, 0.0, 0.0, ch2end::TWO_PI, 48,
                           110, 255, 190, aa, 1);
        // 地板上的绿色反光池
        ch2end::softEllipse(r, (int)CX((double)ARR_X), (int)CY(330.0) + 44,
                            86.0, 22.0, 100, 255, 190, (int)(26.0 * pul));
    }

    // ==========================================================
    // 世界层：大功率通讯阵列（任务目标）
    // 静止在右侧回收基座上方 → 被引力扯动 → 内爆后归位 → 飞向机腹接合
    // ==========================================================
    void drawArray(SDL_Renderer* r) const {
        int t = timer;
        double alpha = arrayAlphaAt();
        if (alpha <= 0.01) return;
        double ax, ay;
        arrayPosAt(ax, ay);
        double ang = arrayTiltAt();
        double cx = ax + OX, cy = ay + OY;
        bool attached = (t >= T_ATTACH);
        bool inFlight = (t >= T_RETRIEVE + 110);

        // 绿灯状态：1 = 任务确认（假胜利）/ 接合后；0 = 失稳 / 熄灭
        double good = 0.0;
        if (t >= T_RELIEF - 55 && t < T_RELIEF - 15)
            good = ch2end::smooth01((t - (T_RELIEF - 55)) / 40.0);
        else if (t >= T_RELIEF - 15 && t < T_ANOMALY) good = 1.0;
        else if (t >= T_ANOMALY && t < T_HOLE) {
            double u = seg01(T_ANOMALY, T_HOLE);
            good = ch2end::clamp01(1.0 - 0.9 * u) * (0.45 + 0.55 * (0.5 + 0.5 * std::sin(t * 0.71)));
        } else if (t >= T_HOLE && t < T_IMPLODE) {
            good = 0.08 + 0.10 * (0.5 + 0.5 * std::sin(t * 0.93));
        } else if (t >= T_IMPLODE && t < T_RETRIEVE + 140) {
            good = 0.16 + 0.14 * (0.5 + 0.5 * std::sin(t * 0.5));
        } else if (t >= T_RETRIEVE + 140) {
            good = 1.0;
        }
        good = ch2end::clamp01(good);

        // ---- 回收基座的约束光柱 / 地面光池（静止时）----
        if (!attached && !inFlight) {
            double rest = 1.0;
            if (t >= T_ANOMALY && t < T_HOLE)
                rest = 1.0 - 0.5 * segS(T_ANOMALY, T_HOLE) * (0.4 + 0.6 * lightFlickerAt());
            else if (t >= T_HOLE && t < T_IMPLODE) rest = 0.18;
            else if (t >= T_IMPLODE) rest = 0.3 + 0.7 * ch2end::smooth01(seg01(T_IMPLODE, T_IMPLODE + 260));
            rest = ch2end::clamp01(rest);
            int cr = (good > 0.5) ? 110 : 96;
            int cg = (good > 0.5) ? 255 : 196;
            int cb = (good > 0.5) ? 190 : 255;
            SDL_BlendMode prev;
            SDL_GetRenderDrawBlendMode(r, &prev);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
            for (int w = 0; w < 3; ++w) {
                double half = 18.0 + w * 13.0;
                SDL_Point shaft[4] = {{(int)(CX((double)ARR_X) - half), 0},
                                      {(int)(CX((double)ARR_X) + half + 4), 0},
                                      {(int)(cx + half * 2.1), (int)cy + 20},
                                      {(int)(cx - half * 2.1), (int)cy + 20}};
                ch2end::fillPolyA(r, shaft, 4, cr, cg, cb, (int)((7 + w * 4) * rest));
            }
            SDL_SetRenderDrawBlendMode(r, prev);
            ch2end::softEllipse(r, (int)CX((double)ARR_X), (int)CY(330.0) + 46,
                                64.0, 16.0, cr, cg, cb, (int)(26.0 * rest));
        }

        // ---- 绿色确认光晕（假胜利 / 接合后）----
        if (good > 0.05) {
            ch2end::softDisc(r, (int)cx, (int)cy, 72, 100, 255, 190, (int)(34 * good), 12);
            ch2end::ellipseArc(r, cx, cy, 36.0 + 4.0 * std::sin(t * 0.09), 17.0, 0.0,
                               0.0, ch2end::TWO_PI, 36, 120, 255, 200,
                               (int)(86 * good), 1);
        }

        // ---- 阵列本体：深灰机身 + 白色顶板 + 金色识别条 + 双碟天线 ----
        const double DS = 1.36;
        double cs = std::cos(ang), sn = std::sin(ang);
        auto rot = [&](double lx, double ly) -> SDL_Point {
            lx *= DS; ly *= DS;
            return SDL_Point{(int)(cx + lx * cs - ly * sn),
                             (int)(cy + lx * sn + ly * cs)};
        };
        int A = ch2end::clampi((int)(255 * alpha), 0, 255);
        // 异常 / 黑洞段阵列熄灭变暗，归航接合前后恢复亮度（避免它抢走失去段的注意力）。
        double tone = 0.62 + 0.38 * good;
        auto C = [tone](int v) { return (int)(v * tone); };
        // 底部柔和阴影（在空间里漂浮）
        ch2end::softDisc(r, (int)cx, (int)(cy + 16), 30, 60, 76, 96, (int)(40 * alpha), 8);
        SDL_Point body[6] = {rot(-30, -15), rot(20, -15), rot(30, -3),
                             rot(20, 14), rot(-30, 14), rot(-37, -2)};
        ch2end::fillPolyA(r, body, 6, C(40), C(46), C(54), A);
        SDL_Point top[4] = {rot(-25, -13), rot(16, -13), rot(19, -6), rot(-27, -6)};
        ch2end::fillPolyA(r, top, 4, C(152), C(168), C(180), A);
        SDL_Point gold[4] = {rot(-27, 3), rot(20, 3), rot(20, 6), rot(-27, 6)};
        ch2end::fillPolyA(r, gold, 4, C(208), C(170), C(94), A);
        // 散热鳍片
        SDL_Point fin1[4] = {rot(-34, 14), rot(-19, 14), rot(-21, 22), rot(-36, 22)};
        ch2end::fillPolyA(r, fin1, 4, C(64), C(70), C(80), A);
        SDL_Point fin2[4] = {rot(9, 14), rot(24, 14), rot(26, 22), rot(11, 22)};
        ch2end::fillPolyA(r, fin2, 4, C(64), C(70), C(80), A);
        // 天线杆 + 双碟
        double mx0 = cx + (-10.0 * DS) * cs - 0.0 * sn;
        double my0 = cy + (-10.0 * DS) * sn + 0.0 * cs;
        double mx1 = cx + (-8.0 * DS) * cs - (26.0 * DS) * sn;
        double my1 = cy + (-8.0 * DS) * sn + (26.0 * DS) * cs;
        ch2end::lineA(r, mx0, my0, mx1, my1, C(150), C(170), C(188), A);
        for (int d = 0; d < 2; ++d) {
            double offX = (d == 0 ? -17.0 : 12.0) * DS;
            double offY = (-28.0) * DS;
            double axx = cx + offX * cs - offY * sn;
            double ayy = cy + offX * sn + offY * cs;
            int rr = (d == 0 ? 11 : 8);
            ch2end::ringA(r, (int)axx, (int)ayy, rr, C(224), C(236), C(244), A);
            ch2end::ringA(r, (int)axx, (int)ayy, rr - 2, C(150), C(164), C(178), A / 2);
            ch2end::lineA(r, axx - rr, ayy, axx + rr, ayy, C(150), C(200), C(230), A / 2);
            ch2end::lineA(r, axx, ayy - rr, axx, ayy + rr, C(150), C(200), C(230), A / 2);
        }
        // 状态灯：三颗；绿色=任务确认 / 接合后；异常/黑洞段转红闪烁
        bool anomalous = (t >= T_ANOMALY && t < T_IMPLODE);
        bool green = (good > 0.55);
        int lr = green ? 96 : (anomalous ? 255 : 110);
        int lg = green ? 255 : (anomalous ? 132 : 214);
        int lb = green ? 168 : 255;
        for (int l = 0; l < 3; ++l) {
            bool on = attached || green || (((t / 13 + l) % 3) != 0);
            if (anomalous && ((t / 7 + l) % 3) == 0) on = false;
            if (!attached && !green && t >= T_IMPLODE && !anomalous)
                on = ((t / 15 + l) % 3) != 0;
            double lx = cx + (-24.0 + l * 7.0) * DS * cs - 9.0 * DS * sn;
            double ly = cy + (-24.0 + l * 7.0) * DS * sn + 9.0 * DS * cs;
            ch2end::fillR(r, (int)lx - 1, (int)ly - 1, 3, 3, lr, lg, lb, on ? A : A / 3);
            if (on) ch2end::softDisc(r, (int)lx, (int)ly, 5, lr, lg, lb,
                                     (int)(85 * alpha), 6);
        }
        // 顶端信标：绿灯稳态；否则红/白脉冲
        {
            double bp = 0.5 + 0.5 * std::sin(t * 0.09);
            double bx0 = cx - 2.0 * DS * cs - (-30.0 * DS) * sn;
            double by0 = cy - 2.0 * DS * sn + (-30.0 * DS) * cs;
            int br = green ? 110 : 255;
            int bg = green ? 255 : 236;
            int bb = green ? 190 : 210;
            int ba = green ? (int)(170 + 80 * (0.5 + 0.5 * std::sin(t * 0.05)))
                           : (int)(120 + 120 * bp);
            ch2end::fillR(r, (int)bx0 - 1, (int)by0 - 1, 3, 3, br, bg, bb, ba);
            ch2end::softDisc(r, (int)bx0, (int)by0, 10, br, bg, bb,
                             (int)((green ? 70 : (60 + 60 * bp))), 8);
        }
        // 接合后的绿色识别环 + 冲击波
        if (attached) {
            double k = ch2end::clamp01((t - T_ATTACH) / 40.0);
            ch2end::ellipseArc(r, cx, cy, 30.0 + 4.0 * k, 12.0 + 2.0 * k, 0.0,
                               0.0, ch2end::TWO_PI, 26, 120, 255, 186, (int)(120 * k));
        }
        if (t >= T_ATTACH && t < T_ATTACH + 56) {
            double k = (t - T_ATTACH) / 56.0;
            ch2end::ringA(r, (int)cx, (int)cy, (int)(18.0 + 96.0 * k),
                          120, 255, 190, (int)((1.0 - k) * 175));
        }
        // 异常/黑洞段：阵列被引力扯得冒火花；内爆后余烟
        if (t >= T_ANOMALY + 55 && t < T_IMPLODE + 30) {
            double inten = ch2end::smooth01(seg01(T_ANOMALY + 55, T_HOLE))
                         * (1.0 - ch2end::smooth01(seg01(T_IMPLODE - 8, T_IMPLODE + 30)));
            for (int i = 0; i < 7; ++i) {
                double ang2 = ch2end::rnd(i * 47 + 3) * ch2end::TWO_PI + t * 0.17;
                double d = 26.0 + ch2end::rnd(i * 53 + 5) * 34.0;
                double x = cx + std::cos(ang2) * d;
                double y = cy + std::sin(ang2) * d * 0.6;
                double l = 3.0 + 7.0 * ch2end::rnd(i * 59 + 7);
                if (((t / 5 + i) % 4) == 0) {
                    ch2end::lineA(r, x, y, x + std::cos(ang2 + 1.1) * l,
                                  y + std::sin(ang2 + 1.1) * l, 255, 214, 150,
                                  (int)(170 * inten));
                    ArtFX::starGlint(r, (int)x, (int)y, 2, 255, 232, 190,
                                     (int)(170 * inten));
                }
            }
        }
        if (t >= T_IMPLODE + 20 && t < T_RETRIEVE + 200) {
            double smoke = 1.0 - ch2end::smooth01(seg01(T_RETRIEVE + 80, T_RETRIEVE + 200));
            for (int i = 0; i < 5; ++i) {
                double u = std::fmod(t * 0.006 + i * 0.23, 1.0);
                double x = cx - 16.0 + i * 9.0 + u * 12.0;
                double y = cy - 18.0 - u * 44.0;
                ch2end::softDisc(r, (int)x, (int)y, (int)(8 + u * 16), 48, 50, 56,
                                 (int)(32 * (1.0 - u) * smoke), 7);
            }
        }
    }

    // ==========================================================
    // 世界层：回收磁锁光束 / 接合冲击
    // ==========================================================
    void drawRetrievalFx(SDL_Renderer* r) const {
        int t = timer;
        if (t < T_RETRIEVE + 45 || t > T_ATTACH + 90) return;
        double sx = (double)CX(shipAxisX());
        double sy = (double)CY(shipAxisY() + 18.0);
        double ax, ay;
        arrayPosAt(ax, ay);
        double axc = (double)CX(ax), ayc = (double)CY(ay);
        double k = ch2end::smooth01(seg01(T_RETRIEVE + 50, T_RETRIEVE + 130));
        double out = 1.0 - ch2end::smooth01(seg01(T_ATTACH, T_ATTACH + 70));
        if (t < T_ATTACH + 70) {
            SDL_BlendMode prev;
            SDL_GetRenderDrawBlendMode(r, &prev);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
            for (int b = 0; b < 3; ++b) {
                double off = (b - 1) * 12.0;
                double cxp = (sx + axc) * 0.5 + off;
                double cyp = (sy + ayc) * 0.5 - 26.0 + off * 0.4;
                double px = 0.0, py = 0.0;
                for (int q = 0; q <= 16; ++q) {
                    double u = q / 16.0;
                    double x, y;
                    ch2end::quadPoint(sx, sy, cxp, cyp, axc, ayc, u, x, y);
                    if (q > 0) {
                        int aa = (int)((70 + 90 * std::sin(u * ch2end::PI * 3.0 + t * 0.35 + b))
                                       * k * out);
                        ch2end::lineA(r, px, py, x, y, 110, 255, 196, aa);
                        ch2end::lineA(r, px, py + 1, x, y + 1, 210, 255, 236, aa / 2);
                    }
                    px = x; py = y;
                }
            }
            SDL_SetRenderDrawBlendMode(r, prev);
            ch2end::ellipseArc(r, axc, ayc, 42.0 + 5.0 * std::sin(t * 0.12), 22.0, 0.0,
                               0.0, ch2end::TWO_PI, 36, 130, 255, 200,
                               (int)(120 * k * out), 1);
            for (int i = 0; i < 6; ++i) {
                double u = std::fmod(t * 0.045 + i * 0.17, 1.0);
                double x, y;
                ch2end::quadPoint(sx, sy, (sx + axc) * 0.5, (sy + ayc) * 0.5 - 26.0,
                                  axc, ayc, u, x, y);
                ch2end::addDisc(r, (int)x, (int)y, 3, 160, 255, 220,
                                (int)(150 * k * out));
            }
        }
        if (t >= T_ATTACH && t < T_ATTACH + 70) {
            double u = (t - T_ATTACH) / 70.0;
            ch2end::ellipseArc(r, sx, sy + 26.0, 26.0 + 86.0 * u, 10.0 + 32.0 * u, 0.0,
                               0.0, ch2end::TWO_PI, 44, 130, 255, 200,
                               (int)((1.0 - u) * 165), 2);
            ch2end::ringA(r, (int)sx, (int)(sy + 26.0), (int)(18.0 + 72.0 * u),
                          130, 255, 200, (int)((1.0 - u) * 140));
        }
    }

    // ==========================================================
    // 世界层：拖拽能量缆（T_TETHER → T_SNAP）
    // ==========================================================
    void drawTether(SDL_Renderer* r) const {
        int t = timer;
        if (t < T_TETHER || t >= T_SNAP) return;
        double sx = (double)CX(shipAxisX() + 34.0);
        double sy = (double)CY(shipAxisY() + 2.0);
        double tx = (double)CX(trainerXAt() - 60.0);
        double ty = (double)CY(trainerYAt() + 1.0);
        double strain = tetherStrainAt();
        double ramp = ch2end::smooth01((t - T_TETHER) / 10.0);
        bool firing = (t < T_TETHER + 10);
        double jx = 0.0, jy = 0.0;
        if (strain > 0.05) {
            jx = std::sin(t * 2.1) * 1.8 * strain;
            jy = std::cos(t * 1.7) * 1.2 * strain;
        }
        double cxp = (sx + tx) * 0.5 + jx;
        double cyp = (sy + ty) * 0.5 + 7.0 + 5.0 * (1.0 - strain) + std::sin(t * 0.5) * 2.0;
        for (int pass = 0; pass < 3; ++pass) {
            int cr = (pass == 2) ? 255 : 120;
            int cg = (pass == 2) ? 255 : 244;
            int cb = (pass == 2) ? 238 : 204;
            int aBase = (pass == 2) ? 225 : ((pass == 1) ? 125 : 62);
            int width = (pass == 0) ? 3 : ((pass == 1) ? 2 : 1);
            double px = 0.0, py = 0.0;
            const int N = 22;
            for (int q = 1; q <= N; ++q) {
                double u = q / (double)N;
                double x, y;
                ch2end::quadPoint(sx, sy, cxp, cyp, tx, ty, u, x, y);
                int flick = 205 + (int)(50.0 * std::sin(t * 0.9 + u * 18.0));
                int aa = (int)(aBase * ramp * (flick / 255.0));
                if (strain > 0.2 && ((int)(u * 12.0) + t / 3) % 4 == 0)
                    aa = aa * 55 / 100;
                if (firing) aa = (int)(aa * (0.65 + 0.35 * std::sin(t * 1.7 + u * 12.0)));
                if (aa <= 0) { px = x; py = y; continue; }
                if (pass == 0) ch2end::glowLineA(r, px, py, x, y, cr, cg, cb, aa, width);
                else if (pass == 1) {
                    ch2end::glowLineA(r, px, py, x, y, cr, cg, cb, aa, width);
                } else {
                    ch2end::lineA(r, px, py, x, y, cr, cg, cb, aa);
                }
                px = x; py = y;
            }
        }
        // 两端锚点
        ArtFX::starGlint(r, (int)sx, (int)sy, 2, 150, 255, 226, (int)(160 * ramp));
        ArtFX::starGlint(r, (int)tx, (int)ty, 2, 150, 255, 226, (int)(160 * ramp));
        if (strain > 0.35) {
            double hot = (strain - 0.35) / 0.65;
            ArtFX::starGlint(r, (int)((sx + tx) * 0.5), (int)((sy + ty) * 0.5),
                             2, 255, 190, 120, (int)(150 * hot * (0.5 + 0.5 * std::sin(t * 0.8))));
        }
        // 沿缆流动的能量脉冲
        for (int k = 0; k < 3; ++k) {
            double u = std::fmod(t * 0.04 + k * 0.33, 1.0);
            double x, y;
            ch2end::quadPoint(sx, sy, cxp, cyp, tx, ty, u, x, y);
            ch2end::addDisc(r, (int)x, (int)y, 4, 170, 255, 220, (int)(150 * ramp));
        }
    }

    // ==========================================================
    // 世界层：教练机（Bryssa）——从"任务完成"到引擎熄火、被拖拽、被吞入
    // ==========================================================
    void drawTrainer(SDL_Renderer* r) const {
        int t = timer;
        if (t >= T_SINK + 2) return;
        double alpha = trainerAlphaAt();
        if (alpha <= 0.01) return;

        static SDL_Texture* sTex = nullptr;
        static SDL_Renderer* sTR = nullptr;
        if (sTR != r) { sTex = nullptr; sTR = r; }
        if (!sTex) {
            sTex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888,
                                     SDL_TEXTUREACCESS_TARGET, 300, 300);
            if (sTex) {
                SDL_Texture* outer = SDL_GetRenderTarget(r);
                SDL_SetRenderTarget(r, sTex);
                SDL_SetRenderDrawColor(r, 0, 0, 0, 0);
                SDL_RenderClear(r);
                SDL_RenderSetScale(r, 3.0f, 3.0f);
                SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
                {
                    ShipArt::TrainerView v(r, 50, 50, true, 0.0, 0);
                    ShipArt::paintSwift(v);
                }
                SDL_RenderSetScale(r, 1.0f, 1.0f);
                SDL_SetRenderTarget(r, outer);
                SDL_SetTextureBlendMode(sTex, SDL_BLENDMODE_BLEND);
#if SDL_VERSION_ATLEAST(2,0,12)
                SDL_SetTextureScaleMode(sTex, SDL_ScaleModeLinear);
#endif
            }
        }
        if (!sTex) return;

        double wx = trainerXAt(), wy = trainerYAt();
        double tx = (double)CX(wx), ty = (double)CY(wy);
        int facing = trainerFacingAt();
        double roll = trainerRollAt();
        double stretch = trainerStretchAt();
        // 被视界吞没的最后一段：机体随距离缩小并沉入黑盘（配合 near 黑洞遮挡）
        double swallow = ch2end::smooth01(seg01(T_SINK - 110, T_SINK));
        double s = (1.24 + 0.20 * stretch) * (1.0 - 0.62 * swallow);
        int dw = (int)(300 * s), dh = (int)(300 * s);
        SDL_RendererFlip flip = (facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        double rearX = tx - facing * 36.0 * s;
        double rearY = ty + 1.0;
        double dxh = (double)CX((double)HOLE_X) - tx;
        double dyh = (double)CY((double)HOLE_Y) - ty;
        double dl = std::sqrt(dxh * dxh + dyh * dyh) + 0.001;
        dxh /= dl; dyh /= dl;
        double g = gravityAt();
        double flick = lightFlickerAt();

        // ---- 引擎状态 ----
        double fail = ch2end::smooth01(seg01(1000, T_HOLE));
        bool onFire = (t >= 2040);
        double power = 0.22;
        if (t >= T_HOLE) power = 0.92;
        if (t >= 1700) {
            // 引擎熄火：尾焰咳嗽两下后彻底熄灭，只剩黑烟与电火花
            double u = ch2end::smooth01(seg01(1700, 1732));
            power = ch2end::lerp(0.92, 0.06, u);
            if (t < 1726 && ((t / 3) % 2) == 0) power = 0.72;   // 咳嗽两下
        }
        if (t >= 2040) power = 0.30;
        if (t >= T_SNAP) power = 0.12;
        if (t >= T_LOSS) power = 0.06;
        if (t < T_HOLE && t > 1000 && ((t / 3) % 7) == 0) power *= 0.25;
        if (onFire && ((t / 2) % 5) == 0) power *= 0.5;
        // 胜利段：怠速蓝色尾焰；异常段随灯光闪烁
        double trailDir = (facing < 0) ? 1.0 : -1.0;   // 烟/尾迹方向（机尾朝后）

        // ---- 1) 尾焰 / 引擎起火（机身后方）----
        {
            SDL_BlendMode prev;
            SDL_GetRenderDrawBlendMode(r, &prev);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
            double flen = (10.0 + 30.0 * power) * s * (0.85 + 0.15 * std::sin(t * 0.8));
            if (t < T_HOLE) flen *= 0.85;
            if (t >= 1732 && t < 2040) flen *= 0.28;   // 熄火后只剩余烬
            if (!onFire) {
                ch2end::softDisc(r, (int)rearX, (int)rearY, (int)(10 + flen * 0.30),
                                 90, 200, 255, (int)((55 + 80 * power) * alpha), 10);
                for (int k = 0; k < 3; ++k) {
                    double dir = trailDir;
                    SDL_Point p[4] = {{(int)(rearX - dir * 4), (int)(rearY - (4 + k * 2))},
                                      {(int)(rearX + dir * flen * (0.55 + k * 0.24)), (int)rearY},
                                      {(int)(rearX - dir * 4), (int)(rearY + 4 + k * 2)},
                                      {(int)(rearX - dir * 7), (int)rearY}};
                    ch2end::fillPolyA(r, p, 4, 74 + k * 40, 196 + k * 20, 255,
                                      (int)((62 - k * 12) * alpha));
                }
                ch2end::lineA(r, rearX, rearY, rearX + trailDir * flen * 0.7, rearY,
                              255, 255, 255, (int)(210 * alpha));
            } else {
                // 引擎起火：橙红火舌 + 强辉光
                double fire = (0.8 + 0.2 * std::sin(t * 0.6)) * alpha;
                ch2end::softDisc(r, (int)rearX, (int)rearY, (int)(24 + 10 * std::sin(t * 0.9)),
                                 255, 130, 48, (int)(150 * fire), 12);
                for (int k = 0; k < 5; ++k) {
                    double h = (18.0 + 10.0 * std::sin(t * 0.5 + k * 1.3)) * s;
                    double w = (5.0 + 2.0 * ch2end::rnd(k * 17 + 3)) * s;
                    double dir = trailDir;
                    SDL_Point p[5] = {{(int)(rearX - dir * 4), (int)(rearY - w)},
                                      {(int)(rearX + dir * h * 0.55), (int)(rearY - w * 0.5)},
                                      {(int)(rearX + dir * h), (int)(rearY + std::sin(t * 0.9 + k) * 3)},
                                      {(int)(rearX + dir * h * 0.5), (int)(rearY + w * 0.6)},
                                      {(int)(rearX - dir * 4), (int)(rearY + w)}};
                    ch2end::fillPolyA(r, p, 5, 255, 120 + k * 18, 40,
                                      (int)((72 - k * 8) * alpha));
                }
                ch2end::softDisc(r, (int)rearX, (int)rearY, 10, 255, 236, 190,
                                 (int)(190 * fire), 8);
            }
            SDL_SetRenderDrawBlendMode(r, prev);
        }

        // ---- 2) 黑烟（引擎故障 / 起火 / 坠落）----
        {
            double smokeK = 0.0;
            if (t > 1000) smokeK = ch2end::smooth01(seg01(1000, T_HOLE)) * 0.55;
            if (t >= 1696) smokeK = std::max(smokeK, 0.95);
            if (onFire) smokeK = 1.0;
            if (t >= T_LOSS) smokeK = 0.75;
            if (smokeK > 0.01) {
                for (int k = 0; k < 7; ++k) {
                    double age = std::fmod((double)t + k * 13.0, 74.0);
                    double kk = age / 74.0;
                    double trail = (t >= 1696) ? 0.58 : 0.42;
                    double px = rearX + trailDir * age * trail;
                    double py = ty + 2.0 + std::sin((t + k * 13.0) * 0.06) * (2.0 + kk * 7.0);
                    int aa = (int)((1.0 - kk) * ((onFire || t >= 1696) ? 118.0 : 72.0) * smokeK * alpha);
                    if (aa <= 0) continue;
                    int rr = 3 + (int)(kk * ((t >= 1696) ? 9.0 : 7.0));
                    ch2end::discA(r, (int)px, (int)py, rr, onFire ? 42 : 34,
                                  onFire ? 32 : 31, onFire ? 28 : 30, aa);
                    ch2end::discA(r, (int)px, (int)py, rr * 2 / 3, 16, 16, 16, aa);
                }
            }
        }

        // ---- 2b) 熄火瞬间：引擎咳嗽两下（橙白小爆闪 + 电火花）----
        if (t >= 1700 && t < 1732 && ((t / 3) % 2) == 0) {
            double k = 1.0 - (t - 1700) / 32.0;
            ch2end::softDisc(r, (int)rearX, (int)rearY, (int)(24 + 14 * k),
                             255, 176, 100, (int)(185 * k * alpha), 10);
            ArtFX::starGlint(r, (int)rearX, (int)rearY, 3, 255, 232, 188,
                             (int)(245 * k * alpha));
            ch2end::ringA(r, (int)rearX, (int)rearY, (int)(8 + 30 * (1.0 - k)),
                          255, 200, 140, (int)(150 * k * alpha));
            for (int i = 0; i < 8; ++i) {
                double ang = ch2end::rnd(i * 43 + 7) * ch2end::TWO_PI;
                double d0 = 6.0 + (1.0 - k) * 10.0;
                double d1 = d0 + 12.0 + 18.0 * ch2end::rnd(i * 47 + 9);
                ch2end::lineA(r, rearX + std::cos(ang) * d0, rearY + std::sin(ang) * d0,
                              rearX + std::cos(ang) * d1, rearY + std::sin(ang) * d1,
                              255, 200 + i % 3 * 18, 130, (int)(225 * k * alpha));
            }
        }

        // ---- 3) 坠落残影（被引力拉长）----
        SDL_BlendMode prevB;
        SDL_GetRenderDrawBlendMode(r, &prevB);
        if (stretch > 0.02) {
            int copies = 1 + (int)(stretch * 5.0);
            if (copies > 6) copies = 6;
            for (int c = copies - 1; c >= 1; --c) {
                double off = (double)c * (2.0 + stretch * 5.2);
                SDL_Rect d = {(int)(tx - dxh * off - dw / 2), (int)(ty - dyh * off - dh / 2), dw, dh};
                SDL_SetTextureBlendMode(sTex, SDL_BLENDMODE_ADD);
                SDL_SetTextureColorMod(sTex, 255, (Uint8)ch2end::clampi(224 - c * 28, 0, 255),
                                       (Uint8)ch2end::clampi(184 - c * 28, 0, 255));
                SDL_SetTextureAlphaMod(sTex, (Uint8)ch2end::clampi((int)(alpha * 76.0 / c), 0, 255));
                SDL_RenderCopyEx(r, sTex, nullptr, &d, roll * 57.2957795, nullptr, flip);
            }
        }

        // ---- 4) 机身：外发光 + 暖/冷边缘光 + 主体 ----
        SDL_Rect dst = {(int)(tx - dw / 2), (int)(ty - dh / 2), dw, dh};
        {
            // 外发光
            SDL_SetTextureBlendMode(sTex, SDL_BLENDMODE_ADD);
            SDL_SetTextureColorMod(sTex, 34, 74, 104);
            SDL_SetTextureAlphaMod(sTex, (Uint8)ch2end::clampi((int)(58 * alpha), 0, 255));
            SDL_Rect gd = {(int)(tx - dw * 0.53), (int)(ty - dh * 0.53),
                           (int)(dw * 1.06), (int)(dh * 1.06)};
            SDL_RenderCopyEx(r, sTex, nullptr, &gd, roll * 57.2957795, nullptr, flip);
            // 暖色边缘光：来自黑洞方向
            int warmA = (int)((22.0 + 66.0 * g) * alpha);
            SDL_SetTextureColorMod(sTex, (Uint8)ch2end::clampi((int)(150 + 80 * g), 0, 255),
                                   (Uint8)ch2end::clampi((int)(86 + 40 * g), 0, 255), 48);
            SDL_SetTextureAlphaMod(sTex, (Uint8)ch2end::clampi(warmA, 0, 255));
            SDL_Rect wd = {dst.x + (int)(dxh * 3.0 - dxh * stretch * 3.0),
                           dst.y + (int)(dyh * 3.0 - dyh * stretch * 3.0), dst.w, dst.h};
            SDL_RenderCopyEx(r, sTex, nullptr, &wd, roll * 57.2957795, nullptr, flip);
            // 冷色边缘光：实验室冷光 / 逃逸尾流
            SDL_SetTextureColorMod(sTex, 48, 108, 150);
            SDL_SetTextureAlphaMod(sTex, (Uint8)ch2end::clampi((int)(46 * alpha), 0, 255));
            SDL_Rect cd = {dst.x - (int)(dxh * 2.0), dst.y - (int)(dyh * 2.0), dst.w, dst.h};
            SDL_RenderCopyEx(r, sTex, nullptr, &cd, roll * 57.2957795, nullptr, flip);
        }
        // 主体（异常段灯光失稳时略微变暗；坠落段偏暖白）
        {
            int base = 255;
            if (t >= T_ANOMALY && t < T_HOLE) base = 255 - (int)(55.0 * flick);
            int cr = base, cg = base, cb = base;
            if (stretch > 0.08) { cr = 240; cg = 226; cb = 208; }
            if (onFire) { cr = 255; cg = 236; cb = 218; }
            SDL_SetTextureBlendMode(sTex, SDL_BLENDMODE_BLEND);
            SDL_SetTextureColorMod(sTex, (Uint8)cr, (Uint8)cg, (Uint8)cb);
            SDL_SetTextureAlphaMod(sTex, (Uint8)ch2end::clampi((int)(255 * alpha), 0, 255));
            SDL_RenderCopyEx(r, sTex, nullptr, &dst, roll * 57.2957795, nullptr, flip);
            SDL_SetTextureColorMod(sTex, 255, 255, 255);
            SDL_SetTextureAlphaMod(sTex, 255);
            SDL_SetTextureBlendMode(sTex, SDL_BLENDMODE_BLEND);
        }
        SDL_SetRenderDrawBlendMode(r, prevB);

        // ---- 5) 机翼/机鼻灯、座舱灯、告别闪灯 ----
        double tipX = tx - facing * 21.0 * s;
        double tipY1 = ty - 39.0 * s;
        double tipY2 = ty + 39.0 * s;
        // 航行灯：一红一绿，缓慢闪烁
        {
            double nb = 0.45 + 0.55 * std::fabs(std::sin(t * 0.07));
            if (t >= T_ANOMALY && t < T_HOLE) nb *= (0.4 + 0.6 * (1.0 - flick));
            if (alpha > 0.05) {
                ch2end::discA(r, (int)tipX, (int)tipY1, 2, 255, 90, 74, (int)(190 * nb * alpha));
                ch2end::softDisc(r, (int)tipX, (int)tipY1, 6, 255, 90, 74,
                                 (int)(60 * nb * alpha), 6);
                ch2end::discA(r, (int)tipX, (int)tipY2, 2, 96, 255, 170, (int)(190 * nb * alpha));
                ch2end::softDisc(r, (int)tipX, (int)tipY2, 6, 96, 255, 170,
                                 (int)(60 * nb * alpha), 6);
            }
        }
        // 假胜利：双机闪灯示意（与长机同步的绿色/暖白信号）
        if (t > 270 && t < 435) {
            double u = (t - 270) / 165.0;
            double sig = (0.5 + 0.5 * std::sin((t - 270) * 0.18)) * std::sin(ch2end::clamp01(u) * ch2end::PI);
            if (sig > 0.02) {
                ArtFX::starGlint(r, (int)tipX, (int)tipY1, 2, 160, 255, 214, (int)(205 * sig));
                ArtFX::starGlint(r, (int)tipX, (int)tipY2, 2, 160, 255, 214, (int)(205 * sig));
                ch2end::softDisc(r, (int)(tx + facing * 14), (int)(ty - 2), 9,
                                 150, 255, 210, (int)(70 * sig), 8);
            }
        }
        // 座舱灯：正常时暖光；慢镜头坠落末段闪烁并熄灭
        {
            double cock = 1.0;
            if (t >= T_ANOMALY && t < T_HOLE) cock = 0.55 + 0.45 * (1.0 - flick);
            if (t >= T_LOSS + 300) {
                double u = seg01(T_LOSS + 300, T_SINK - 40);
                cock = (0.45 + 0.55 * std::fabs(std::sin(t * 1.35))) * (1.0 - 0.85 * u);
            }
            if (t >= T_SINK - 40) cock *= 0.2;
            double ccx = tx + facing * 16.0, ccy = ty - 2.0;
            ch2end::softDisc(r, (int)ccx, (int)ccy, 8, 255, 208, 140,
                             (int)((78 + 54 * power) * cock * alpha), 8);
            if (cock > 0.15)
                ch2end::fillR(r, (int)ccx - 1, (int)ccy - 1, 2, 2, 255, 232, 190,
                              (int)(200 * cock * alpha));
        }
        // 告别闪灯：教练机在失控中最后闪两下（T_SNAP 之后、被吞之前）
        if (t >= 2332 && t < 2388) {
            int dt = t - 2332;
            double sig = (((dt % 16) < 8) || dt > 46) ? 1.0 : 0.12;
            double fade = 1.0 - ch2end::smooth01(seg01(2382, 2388));
            sig *= fade * alpha;
            if (sig > 0.02) {
                ArtFX::starGlint(r, (int)tipX, (int)tipY1, 2, 255, 226, 168, (int)(220 * sig));
                ArtFX::starGlint(r, (int)tipX, (int)tipY2, 2, 255, 226, 168, (int)(220 * sig));
                ch2end::softDisc(r, (int)(tx + facing * 14), (int)(ty - 2), 12,
                                 255, 226, 170, (int)(95 * sig), 8);
            }
        }
        // 坠落末段：白热描边 + 朝视界拉长的残影
        if (stretch > 0.05) {
            ch2end::ellipseArc(r, tx, ty, 22.0 + stretch * 26.0, 10.0 + stretch * 10.0,
                               roll, 0.0, ch2end::TWO_PI, 26,
                               255, 244, 226, (int)(200 * alpha), 2);
            ch2end::lineA(r, tx, ty, tx + dxh * dl * 0.55, ty + dyh * dl * 0.55,
                          255, 244, 226, (int)(130 * stretch * alpha));
        }
        // 故障/受击火花
        if (t > T_HOLE && t < T_SINK - 30) {
            if ((t % 23) < 4) {
                ArtFX::starGlint(r, (int)tx - 6, (int)ty - 8, 2, 255, 150, 70,
                                 (int)(200 * alpha));
                ArtFX::starGlint(r, (int)tx + 4, (int)ty + 9, 1, 255, 205, 130,
                                 (int)(160 * alpha));
            }
        }
        // 被引力拉扯的细吸积线（从机身指向视界）
        if (t >= T_SNAP && t < T_SINK) {
            int lines = 3;
            for (int k = 0; k < lines; ++k) {
                double f0 = 0.25 + k * 0.2;
                double sx0 = tx + (dxh * dl) * f0;
                double sy0 = ty + (dyh * dl) * f0;
                ch2end::lineA(r, sx0, sy0, sx0 - dxh * 24.0, sy0 - dyh * 24.0,
                              255, 232, 196, (int)(60 * alpha));
            }
        }
    }

    // ==========================================================
    // 世界层：暗夜精灵（Martha）——假胜利 → 掉头 → 拖拽 → 折返 → 独自归航
    // ==========================================================
    void drawShip(SDL_Renderer* r) const {
        int t = timer;

        static SDL_Texture* sTex = nullptr;
        static SDL_Renderer* sTR = nullptr;
        if (sTR != r) { sTex = nullptr; sTR = r; }
        if (!sTex) {
            sTex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888,
                                     SDL_TEXTUREACCESS_TARGET, 320, 240);
            if (sTex) {
                SDL_Texture* outer = SDL_GetRenderTarget(r);
                SDL_SetRenderTarget(r, sTex);
                SDL_SetRenderDrawColor(r, 0, 0, 0, 0);
                SDL_RenderClear(r);
                SDL_RenderSetScale(r, 2.0f, 2.0f);
                SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
                ShipArt::paintNightElf(r, 80, 60, 0);
                SDL_RenderSetScale(r, 1.0f, 1.0f);
                SDL_SetRenderTarget(r, outer);
                SDL_SetTextureBlendMode(sTex, SDL_BLENDMODE_BLEND);
#if SDL_VERSION_ATLEAST(2,0,12)
                SDL_SetTextureScaleMode(sTex, SDL_ScaleModeLinear);
#endif
            }
        }
        if (!sTex) return;

        double sx = (double)CX(shipAxisX()), sy = (double)CY(shipAxisY());
        int facing = shipFacingAt();
        double roll = shipRollAt();
        double thr = shipThrustAt();
        double g = gravityAt();
        double flick = lightFlickerAt();
        const double s = 1.06;
        int dw = (int)(320 * s), dh = (int)(240 * s);
        SDL_RendererFlip flip = (facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        double trailDir = (double)(-facing);          // 尾迹在运动反方向
        double rearX = sx - facing * 32.0, rearY = sy + 1.0;
        double dxh = (double)CX((double)HOLE_X) - sx;
        double dyh = (double)CY((double)HOLE_Y) - sy;
        double dl = std::sqrt(dxh * dxh + dyh * dyh) + 0.001;
        dxh /= dl; dyh /= dl;
        double tipX = sx - facing * 23.3;
        double tipY1 = sy - 23.3;
        double tipY2 = sy + 23.3;

        // ---- 1) 尾焰（引擎在机尾）----
        {
            double plume = (12.0 + 44.0 * thr) * (0.85 + 0.15 * std::sin(t * 0.8));
            if (t >= T_SNAP && t < T_SNAP + 34) plume *= 1.35;
            if (t >= T_SINK && t < T_SINK + 240) plume *= 0.65;
            double dir = trailDir;
            SDL_BlendMode prev;
            SDL_GetRenderDrawBlendMode(r, &prev);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
            ch2end::softDisc(r, (int)rearX, (int)rearY, (int)(16 + plume * 0.34),
                             84, 204, 255, (int)(68 + 92 * thr), 12);
            for (int k = 0; k < 3; ++k) {
                SDL_Point p[4] = {{(int)(rearX - dir * 5), (int)(rearY - (4 + k * 2))},
                                  {(int)(rearX + dir * plume * (0.55 + k * 0.25)), (int)rearY},
                                  {(int)(rearX - dir * 5), (int)(rearY + 4 + k * 2)},
                                  {(int)(rearX - dir * 8), (int)rearY}};
                ch2end::fillPolyA(r, p, 4, 74 + k * 40, 198 + k * 18, 255,
                                  60 - k * 12);
            }
            ch2end::lineA(r, rearX - dir * 2, rearY, rearX + dir * plume * 0.8, rearY,
                          255, 255, 255, (int)(140 + 90 * thr));
            // 翼尖发动机辉光
            ch2end::softDisc(r, (int)tipX, (int)tipY1, 8, 90, 212, 255,
                             (int)(48 + 62 * thr), 8);
            ch2end::softDisc(r, (int)tipX, (int)tipY2, 8, 90, 212, 255,
                             (int)(48 + 62 * thr), 8);
            for (int i = 0; i < 8; ++i) {
                double u = std::fmod(t * 0.05 + i * 0.17, 1.0);
                double px = rearX + dir * u * plume * 1.8;
                double py = rearY + std::sin(t * 0.4 + i * 2.0) * (2.5 + u * 4.0);
                ch2end::lineA(r, px, py, px + dir * 6, py, 150, 235, 255,
                              (int)(180 * (1.0 - u)));
            }
            SDL_SetRenderDrawBlendMode(r, prev);
        }

        // ---- 2) 机身：外发光 + 暖/冷边缘光 + 主体 ----
        SDL_Rect dst = {(int)(sx - dw / 2), (int)(sy - dh / 2), dw, dh};
        SDL_BlendMode prevB;
        SDL_GetRenderDrawBlendMode(r, &prevB);
        {
            SDL_SetTextureBlendMode(sTex, SDL_BLENDMODE_ADD);
            SDL_SetTextureColorMod(sTex, 26, 62, 90);
            SDL_SetTextureAlphaMod(sTex, (Uint8)ch2end::clampi((int)(50 + 22 * g), 0, 255));
            SDL_Rect gd = {(int)(sx - dw * 0.53), (int)(sy - dh * 0.53),
                           (int)(dw * 1.06), (int)(dh * 1.06)};
            SDL_RenderCopyEx(r, sTex, nullptr, &gd, roll * 57.2957795, nullptr, flip);
            // 暖色边缘光：来自黑洞/余火方向
            int warmA = (int)((24.0 + 66.0 * g) * (0.55 + 0.45 * thr));
            SDL_SetTextureColorMod(sTex, (Uint8)ch2end::clampi((int)(130 + 90 * g), 0, 255),
                                   (Uint8)ch2end::clampi((int)(74 + 42 * g), 0, 255), 48);
            SDL_SetTextureAlphaMod(sTex, (Uint8)ch2end::clampi(warmA, 0, 255));
            SDL_Rect wd = {dst.x + (int)(dxh * 3.0), dst.y + (int)(dyh * 3.0), dst.w, dst.h};
            SDL_RenderCopyEx(r, sTex, nullptr, &wd, roll * 57.2957795, nullptr, flip);
            // 冷色边缘光
            SDL_SetTextureColorMod(sTex, 48, 108, 150);
            SDL_SetTextureAlphaMod(sTex, 44);
            SDL_Rect cd = {dst.x - (int)(dxh * 2.0), dst.y - (int)(dyh * 2.0), dst.w, dst.h};
            SDL_RenderCopyEx(r, sTex, nullptr, &cd, roll * 57.2957795, nullptr, flip);
        }
        {
            int base = 255;
            if (t >= T_ANOMALY && t < T_HOLE) base = 255 - (int)(48.0 * flick);
            if (t >= T_IMPLODE + 20 && t < T_IMPLODE + 240) base = 235;
            SDL_SetTextureBlendMode(sTex, SDL_BLENDMODE_BLEND);
            SDL_SetTextureColorMod(sTex, (Uint8)base, (Uint8)base, (Uint8)base);
            SDL_SetTextureAlphaMod(sTex, 255);
            SDL_RenderCopyEx(r, sTex, nullptr, &dst, roll * 57.2957795, nullptr, flip);
            SDL_SetTextureColorMod(sTex, 255, 255, 255);
            SDL_SetTextureAlphaMod(sTex, 255);
            SDL_SetTextureBlendMode(sTex, SDL_BLENDMODE_BLEND);
        }
        SDL_SetRenderDrawBlendMode(r, prevB);

        // ---- 3) 全推力速度线 / 外壳能量环 ----
        if (thr > 0.45) {
            double k = ch2end::clamp01((thr - 0.35) / 0.65);
            for (int i = 0; i < 13; ++i) {
                double yy = sy - 27.0 + i * 4.5 + std::sin(t * 0.5 + i) * 2.0;
                double len = 26.0 + 92.0 * k * ch2end::rnd(i * 7 + 1);
                int aa = (int)(k * (30 + 62 * ch2end::rnd(i * 11 + 5)));
                double x0 = sx + trailDir * 26.0;
                ch2end::lineA(r, x0, yy, x0 + trailDir * len, yy, 170, 226, 255, aa);
                ch2end::lineA(r, x0, yy + 1, x0 + trailDir * len * 0.7, yy + 1,
                              100, 160, 220, aa / 2);
            }
        }
        if (thr > 0.55) {
            double k = (thr - 0.55) / 0.45;
            ch2end::ellipseArc(r, sx, sy, 44.0, 16.0, roll, 0.0, ch2end::TWO_PI, 30,
                               150, 230, 255, (int)(68 * k));
        }

        // ---- 4) 航行灯 / 任务确认绿光 / 假胜利闪灯 ----
        {
            double nb = 0.45 + 0.55 * std::fabs(std::sin(t * 0.07));
            if (t >= T_ANOMALY && t < T_HOLE) nb *= (0.4 + 0.6 * (1.0 - flick));
            ch2end::discA(r, (int)tipX, (int)tipY1, 2, 255, 90, 74, (int)(180 * nb));
            ch2end::softDisc(r, (int)tipX, (int)tipY1, 6, 255, 90, 74,
                             (int)(58 * nb), 6);
            ch2end::discA(r, (int)tipX, (int)tipY2, 2, 96, 255, 170, (int)(180 * nb));
            ch2end::softDisc(r, (int)tipX, (int)tipY2, 6, 96, 255, 170,
                             (int)(58 * nb), 6);
        }
        // 假胜利：绿色"任务确认"灯（驾驶舱附近的小绿点）
        if (t >= T_RELIEF && t < T_ANOMALY) {
            double ok = 0.55 + 0.45 * std::sin(t * 0.09);
            if (t >= T_SILENCE) ok *= 0.7;
            double bx = sx + facing * 12.0, by = sy - 3.0;
            ch2end::softDisc(r, (int)bx, (int)by, 9, 110, 255, 190,
                             (int)(64 * ok), 8);
            ch2end::fillR(r, (int)bx - 1, (int)by - 1, 3, 3, 130, 255, 200,
                          (int)(205 * ok));
        }
        // 假胜利：双机闪灯示意（与教练机摇翼同步）
        if (t > 255 && t < 430) {
            double u = (t - 255) / 175.0;
            double sig = (0.5 + 0.5 * std::sin((t - 255) * 0.17))
                       * std::sin(ch2end::clamp01(u) * ch2end::PI);
            if (sig > 0.02) {
                ArtFX::starGlint(r, (int)tipX, (int)tipY1, 2, 160, 255, 214, (int)(210 * sig));
                ArtFX::starGlint(r, (int)tipX, (int)tipY2, 2, 160, 255, 214, (int)(210 * sig));
                ch2end::softDisc(r, (int)(sx + facing * 12), (int)(sy - 3), 10,
                                 140, 255, 206, (int)(74 * sig), 8);
            }
        }
        // 座舱暖光
        {
            double cock = 1.0;
            if (t >= T_ANOMALY && t < T_HOLE) cock = 0.55 + 0.45 * (1.0 - flick);
            if (t >= T_LOSS && t < T_IMPLODE) cock = 0.55 + 0.25 * std::sin(t * 0.6);
            if (t >= T_SINK && t < T_SINK + 160) cock = 0.4;
            if (t >= T_IMPLODE && t < T_RETRIEVE) cock = 0.45 + 0.2 * std::sin(t * 0.4);
            if (t >= T_RETRIEVE) cock = 0.8 + 0.2 * std::sin(t * 0.08);
            double ccx = sx + facing * 17.0, ccy = sy - 2.0;
            ch2end::softDisc(r, (int)ccx, (int)ccy, 8, 255, 214, 156,
                             (int)(70 * cock), 8);
            ch2end::fillR(r, (int)ccx - 1, (int)ccy - 1, 2, 2, 255, 236, 200,
                          (int)(190 * cock));
        }
        // 假胜利：座舱里的银铃被轻轻碰到，闪一下银光（为"失去"那一响做铺垫）
        if (t >= T_RELIEF + 72 && t < T_RELIEF + 168) {
            double u = ch2end::clamp01((t - (T_RELIEF + 72)) / 96.0);
            double gl = std::pow(std::sin(u * ch2end::PI), 2.0);
            double bx = sx + facing * 16.0, by = sy - 3.0;
            ArtFX::starGlint(r, (int)bx, (int)by, 2 + (int)(2 * gl), 236, 244, 255,
                             (int)(165 * gl));
            ch2end::ellipseArc(r, bx, by, 4.0 + 16.0 * u, 4.0 + 16.0 * u, 0.0,
                               0.0, ch2end::TWO_PI, 22, 226, 238, 255,
                               (int)(76 * (1.0 - u)));
        }
        // 失去瞬间：座舱里银铃闪一下银光
        if (t >= T_SINK - 16 && t < T_SINK + 260) {
            double u = ch2end::clamp01((t - (T_SINK - 16)) / 276.0);
            double glint = std::pow(std::sin(u * ch2end::PI), 2.0);
            double bx = sx + facing * 16.0, by = sy - 3.0;
            ArtFX::starGlint(r, (int)bx, (int)by, 2 + (int)(3 * glint), 232, 242, 255,
                             (int)(210 * glint));
            ch2end::ellipseArc(r, bx, by, 6.0 + 28.0 * u, 6.0 + 28.0 * u, 0.0,
                               0.0, ch2end::TWO_PI, 28, 222, 234, 255,
                               (int)(110 * (1.0 - u)));
        }
        // 回收/接合后：机腹绿色确认灯
        if (t >= T_ATTACH) {
            double k = ch2end::smooth01(seg01(T_ATTACH, T_ATTACH + 40));
            double pulse = 0.65 + 0.35 * std::sin(t * 0.08);
            ch2end::softDisc(r, (int)sx, (int)(sy + 30), 12, 110, 255, 190,
                             (int)(70 * k * pulse), 8);
            ch2end::fillR(r, (int)sx - 1, (int)(sy + 29), 3, 3, 130, 255, 200,
                          (int)(210 * k * pulse));
        }
        // 擦碰/受击火花
        if (t >= T_SNAP && t < 2420 && (t % 19) < 4) {
            ArtFX::starGlint(r, (int)sx - 8, (int)sy - 6, 2, 255, 186, 110, 190);
            ArtFX::starGlint(r, (int)sx + 5, (int)sy + 8, 1, 255, 220, 160, 150);
        }
        // 拖拽/受击后的淡淡黑烟（不影响主体可读性）
        if (t >= T_SNAP && t < T_FADE) {
            double smokeK = 0.55 * (1.0 - 0.5 * ch2end::smooth01(seg01(T_IMPLODE, T_RETRIEVE)));
            for (int k = 0; k < 4; ++k) {
                double age = std::fmod((double)t + k * 17.0, 66.0);
                double kk = age / 66.0;
                double px = rearX + trailDir * age * 0.36;
                double py = sy + 3.0 + std::sin((t + k * 17.0) * 0.07) * (2.0 + kk * 5.0);
                int aa = (int)((1.0 - kk) * 62.0 * smokeK);
                if (aa <= 0) continue;
                ch2end::discA(r, (int)px, (int)py, 3 + (int)(kk * 5.0), 40, 42, 48, aa);
            }
        }
    }

    // ==========================================================
    // 世界层：前景（缆索崩断 / 教练机爆燃 / 内爆射线 / 浮尘）
    // ==========================================================
    void drawForeground(SDL_Renderer* r) const {
        int t = timer;
        SDL_BlendMode prev;
        SDL_GetRenderDrawBlendMode(r, &prev);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);

        // ---- 缆索崩断：断口处的白热火花 + 冲击环 ----
        if (t >= T_SNAP && t < T_SNAP + 40) {
            double u = (t - T_SNAP) / 40.0;
            double bx = (double)CX(290.0), by = (double)CY(345.0);
            ch2end::softDisc(r, (int)bx, (int)by, (int)(26 + 40 * (1.0 - u)),
                             255, 244, 226, (int)((1.0 - u) * 220), 12);
            ArtFX::starGlint(r, (int)bx, (int)by, 4 + (int)(4 * (1.0 - u)),
                             255, 248, 232, (int)((1.0 - u) * 255));
            ch2end::ringA(r, (int)bx, (int)by, (int)(10 + 100 * u), 150, 240, 255,
                          (int)((1.0 - u) * 190));
            ch2end::ringA(r, (int)bx, (int)by, (int)(10 + 64 * u), 255, 232, 196,
                          (int)((1.0 - u) * 150));
            for (int i = 0; i < 16; ++i) {
                double ang = ch2end::rnd(i * 29 + 3) * ch2end::TWO_PI;
                double d0 = 8.0 + u * 26.0;
                double d1 = d0 + 16.0 + 26.0 * ch2end::rnd(i * 31 + 5) * (1.0 - u * 0.4);
                ch2end::lineA(r, bx + std::cos(ang) * d0, by + std::sin(ang) * d0,
                              bx + std::cos(ang) * d1, by + std::sin(ang) * d1,
                              255, 226 - i % 3 * 30, 180, (int)((1.0 - u) * 210));
            }
        }

        // ---- 教练机最后一次喷焰：把长机推开（2382 帧；不是爆炸——她只是被吞没）----
        if (t >= 2382 && t < 2414) {
            double u = (t - 2382) / 32.0;
            double bx = (double)CX(505.0), by = (double)CY(344.0);
            ch2end::softDisc(r, (int)bx, (int)by, (int)(24 + 26 * (1.0 - u)),
                             255, 196, 140, (int)((1.0 - u) * 160), 12);
            ArtFX::starGlint(r, (int)bx, (int)by, 2 + (int)(2 * (1.0 - u)),
                             255, 236, 204, (int)((1.0 - u) * 185));
            ch2end::ringA(r, (int)bx, (int)by, (int)(12 + 58 * u), 255, 196, 140,
                          (int)((1.0 - u) * 115));
            for (int i = 0; i < 9; ++i) {
                double ang = ch2end::rnd(i * 37 + 11) * ch2end::TWO_PI;
                double d0 = 10.0 + u * 20.0;
                double d1 = d0 + 14.0 + 18.0 * ch2end::rnd(i * 41 + 13) * (1.0 - u * 0.4);
                ch2end::lineA(r, bx + std::cos(ang) * d0, by + std::sin(ang) * d0,
                              bx + std::cos(ang) * d1, by + std::sin(ang) * d1,
                              255, 206, 150, (int)((1.0 - u) * 165));
            }
        }

        // ---- 内爆瞬间：从爆心射出的白色射线 ----
        if (t >= T_IMPLODE && t < T_IMPLODE + 26) {
            double u = (t - T_IMPLODE) / 26.0;
            double hx = (double)CX((double)HOLE_X), hy = (double)CY((double)HOLE_Y);
            for (int i = 0; i < 30; ++i) {
                double ang = ch2end::rnd(i * 19 + 7) * ch2end::TWO_PI;
                double d0 = 30.0 + u * 180.0;
                double d1 = d0 + 60.0 + 160.0 * ch2end::rnd(i * 23 + 9);
                ch2end::lineA(r, hx + std::cos(ang) * d0, hy + std::sin(ang) * d0 * 0.8,
                              hx + std::cos(ang) * d1, hy + std::sin(ang) * d1 * 0.8,
                              255, 244 - i % 3 * 22, 220, (int)((1.0 - u) * 220));
            }
        }

        // ---- 跨视界：一圈白色掠光扫过画面边缘 ----
        if (t >= T_SINK + 2 && t < T_SINK + 26) {
            double u = (t - T_SINK - 2) / 24.0;
            int aa = (int)((1.0 - u) * 155);
            ch2end::ellipseArc(r, (double)CX((double)HOLE_X), (double)CY((double)HOLE_Y),
                               460.0 * u + 60.0, 300.0 * u + 40.0, 0.0,
                               0.0, ch2end::TWO_PI, 60, 255, 250, 240, aa, 1);
        }
        SDL_SetRenderDrawBlendMode(r, prev);

        // ---- 近景大颗浮尘（散景）：制造镜头景深 ----
        double dustK = 1.0;
        if (t >= T_SINK + 10 && t < T_SINK + 230) dustK = 0.35;
        if (t >= T_FADE) dustK = 0.5;
        for (int i = 0; i < 12; ++i) {
            double speed = 0.06 + ch2end::rnd(i * 271 + 12) * 0.12;
            double x = std::fmod(ch2end::rnd(i * 277 + 14) * 1900.0 + t * speed, 1900.0) - 150.0;
            double y = 120.0 + ch2end::rnd(i * 281 + 16) * 900.0;
            int rad = 4 + (int)(ch2end::rnd(i * 283 + 18) * 9.0);
            int aa = (int)((8 + 10 * ch2end::rnd(i * 293 + 20)) * dustK);
            ch2end::softDisc(r, (int)x, (int)y, rad, 190, 200, 214, aa, 7);
        }

        // ---- 内爆之后：画面边缘的冷蓝余晖（失去之后的心境）----
        if (t >= T_IMPLODE + 30 && t < T_FADE) {
            double u = ch2end::clamp01((double)(t - T_IMPLODE - 30) / 260.0);
            int aa = (int)((1.0 - u) * 42.0);
            for (int y = 0; y < CH; y += 3) {
                ch2end::lineA(r, 0, y, 90, y, 140, 180, 226, aa);
                ch2end::lineA(r, CW - 90, y, CW, y, 140, 180, 226, aa);
            }
        }
        // ---- 归航段：从阵列/残骸升起的暖色浮尘 ----
        if (t >= T_RETRIEVE && t < T_FADE) {
            double k = 1.0 - ch2end::clamp01((double)(t - T_RETRIEVE) / (T_FADE - T_RETRIEVE));
            double hx = (double)CX((double)HOLE_X), hy = (double)CY((double)HOLE_Y);
            for (int i = 0; i < 26; ++i) {
                double u = std::fmod(t * 0.0025 + ch2end::rnd(i * 83 + 19), 1.0);
                double px = hx - 220.0 + ch2end::rnd(i * 89 + 21) * 440.0;
                double py = hy + 130.0 - u * 320.0;
                int aa = (int)(30 * k * (1.0 - u));
                ch2end::fillR(r, (int)px, (int)py, 1, 1, 255, 222, 184, aa);
            }
        }
    }

    // ==========================================================
    // 画面后处理：辉光 / 色差 / 调色 / 暗角 / 颗粒
    // ==========================================================
    void drawPostFx(SDL_Renderer* r, SDL_Texture* pic) const {
        int t = timer;
        double g = gravityAt();
        double darkAfter = ch2end::clamp01((double)(t - T_IMPLODE) / 240.0);

        // ---- 1) 柔和辉光 ----
        if (t >= T_ANOMALY + 140) {
            int strength = 10;
            int cr = 255, cg = 176, cb = 116;
            if (t < T_HOLE) {
                strength = (int)(8 + 9 * seg01(T_ANOMALY + 140, T_HOLE));
                cr = 255; cg = 176; cb = 116;
            } else if (t < T_LOSS) {
                strength = 11; cr = 255; cg = 198; cb = 164;
            } else if (t < T_COLLAPSE) {
                strength = 13; cr = 148; cg = 174; cb = 255;
            } else if (t < T_IMPLODE) {
                strength = 13; cr = 130; cg = 164; cb = 255;
            } else if (t < T_RETRIEVE) {
                strength = (int)(13 * (1.0 - darkAfter * 0.5));
                cr = 255; cg = 196; cb = 146;
            } else {
                strength = 9; cr = 255; cg = 200; cb = 170;
            }
            if (strength > 0) Ch2EndFX::bloom(r, pic, strength, cr, cg, cb);
        }

        // ---- 2) 色差：引力最强时的边缘色散 ----
        double ca = warpAmount();
        if (ca > 0.06) Ch2EndFX::chromatic(r, pic, 0.8 + 2.0 * ca);

        // ---- 3) 调色：冷蓝实验室 → 平静青蓝 → 失稳灰蓝 → 火红 → 冷蓝失去 → 暖白归航 ----
        {
            int cr = 0, cg = 0, cb = 0, aa = 0;
            if (t < T_RELIEF) {
                double u = ch2end::smooth01((double)t / 150.0);
                cr = (int)ch2end::lerp(86.0, 22.0, u);
                cg = (int)ch2end::lerp(46.0, 46.0, u);
                cb = (int)ch2end::lerp(24.0, 66.0, u);
                aa = (int)ch2end::lerp(18.0, 9.0, u);
            } else if (t < T_SILENCE) {
                cr = 20; cg = 48; cb = 68; aa = 8;
            } else if (t < T_ANOMALY) {
                cr = 14; cg = 36; cb = 58; aa = 11;
            } else if (t < T_HOLE) {
                double u = segS(T_ANOMALY, T_HOLE);
                cr = (int)ch2end::lerp(30.0, 58.0, u);
                cg = (int)ch2end::lerp(32.0, 26.0, u);
                cb = (int)ch2end::lerp(46.0, 30.0, u);
                aa = (int)ch2end::lerp(10.0, 14.0, u);
            } else if (t < T_LOSS) {
                // 黑洞段不再整屏染橙：让黑盘/白环/火点自己提供暖色
                cr = 34; cg = 34; cb = 54; aa = 10;
            } else if (t < T_COLLAPSE) {
                cr = 28; cg = 28; cb = 60; aa = 15;
            } else if (t < T_IMPLODE) {
                cr = 22; cg = 26; cb = 60; aa = 16;
            } else if (t < T_RETRIEVE) {
                cr = 22; cg = 38; cb = 68; aa = 14;
            } else if (t < T_FADE) {
                cr = 38; cg = 44; cb = 46; aa = 8;
            } else {
                cr = 20; cg = 26; cb = 36; aa = 8;
            }
            if (aa > 0) {
                SDL_BlendMode prev;
                SDL_GetRenderDrawBlendMode(r, &prev);
                SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
                ch2end::fillR(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, cr, cg, cb, aa);
                SDL_SetRenderDrawBlendMode(r, prev);
            }
            // "假黎明"整体提亮：胜利/寂静段是全片最亮、最干净的时刻
            if (t >= T_RELIEF - 40 && t < T_ANOMALY) {
                double lift = (t < T_SILENCE) ? 1.0 : 0.55;
                SDL_BlendMode prev;
                SDL_GetRenderDrawBlendMode(r, &prev);
                SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
                ch2end::fillR(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, 34, 54, 58,
                              (int)(16 * lift));
                SDL_SetRenderDrawBlendMode(r, prev);
            }
        }

        // ---- 4) 暗角 ----
        {
            int vig = 60;
            if (t < T_RELIEF) vig = 62;
            else if (t < T_ANOMALY) vig = 60;
            else if (t < T_HOLE) vig = 94;
            else if (t < T_LOSS) vig = 108;
            else if (t < T_SINK) vig = 120;
            else if (t < T_COLLAPSE) vig = 130;
            else if (t < T_IMPLODE) vig = 122;
            else if (t < T_RETRIEVE) vig = 118;
            else if (t < T_FADE) vig = 104;
            else vig = 124;
            Ch2EndFX::vignette(r, vig, 4, 6, 14);
        }

        // ---- 4a) 变形宽银幕镜头光斑：黑洞诞生 / 跨视界 / 内爆 ----
        {
            Cam cam = cameraAt();
            double fx = 400.0 + ((double)HOLE_X - cam.fx) * cam.zoom;
            double fy = 300.0 + ((double)HOLE_Y - cam.fy) * cam.zoom;
            double flare = 0.0;
            if (t >= T_HOLE - 8 && t < T_HOLE + 220)
                flare = 0.58 * std::sin(ch2end::clamp01((t - (T_HOLE - 8)) / 228.0) * ch2end::PI);
            if (t >= T_SINK - 20 && t < T_SINK + 70)
                flare = std::max(flare, 0.9 * (1.0 - ch2end::clamp01((t - (T_SINK - 20)) / 90.0)));
            if (t >= T_IMPLODE - 8 && t < T_IMPLODE + 80)
                flare = std::max(flare, 1.0 * (1.0 - ch2end::clamp01((t - (T_IMPLODE - 8)) / 88.0)));
            if (flare > 0.03) {
                Ch2EndFX::streak(r, (int)fx, (int)fy, 200.0 + 260.0 * flare, 1.0,
                                 255, 224, 186, (int)(64 * flare));
                Ch2EndFX::streak(r, (int)fx, (int)fy, 120.0 + 170.0 * flare, 0.8,
                                 150, 205, 255, (int)(34 * flare));
            }
        }

        // ---- 4b) 冲击时刻的径向模糊（黑洞成形 / 跨视界 / 内爆）----
        {
            Cam cam = cameraAt();
            double hx = 400.0 + ((double)HOLE_X - cam.fx) * cam.zoom;
            double hy = 300.0 + ((double)HOLE_Y - cam.fy) * cam.zoom;
            if (t >= T_HOLE && t < T_HOLE + 30)
                Ch2EndFX::radialBlur(r, pic, hx, hy, 10.0, 5);
            if (t >= T_SINK - 6 && t < T_SINK + 34)
                Ch2EndFX::radialBlur(r, pic, hx, hy, 20.0, 6);
            if (t >= T_IMPLODE - 4 && t < T_IMPLODE + 26)
                Ch2EndFX::radialBlur(r, pic, hx, hy, 26.0, 7);
        }

        // ---- 5) 胶片颗粒 + 快门曝光呼吸 ----
        int gs = 16;
        if (t >= T_ANOMALY) gs = 19;
        if (t >= T_HOLE) gs = 22 + (int)(8 * g);
        if (t >= T_RETRIEVE) gs = 16;
        Ch2EndFX::grain(r, animFrame, gs);
        {
            int flick = (int)(2.0 + 2.0 * std::sin(animFrame * 0.7) + 1.2 * std::sin(animFrame * 2.3));
            if (flick > 0) {
                SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)flick);
                SDL_Rect f = {0, 0, WIN_WIDTH, WIN_HEIGHT};
                SDL_RenderFillRect(r, &f);
            }
        }
    }

    // ==========================================================
    // 外框层：电影黑边 / 失去的黑暗（含银铃） / 白闪 / 淡出
    // —— 过场没有任何字幕、提示或画面文字，全部信息由画面与声音承担。
    // ==========================================================
    void drawOverlay(SDL_Renderer* r, const Font& font) const {
        (void)font;
        int t = timer;
        SDL_BlendMode prev;
        SDL_GetRenderDrawBlendMode(r, &prev);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

        // ---- 1) 电影黑边（开场 24 帧滑入）----
        const int BAR = 48;
        double barIn = ch2end::smooth01((double)t / 24.0);
        int bar = (int)(BAR * barIn);
        if (bar > 0) {
            ch2end::fillR(r, 0, 0, WIN_WIDTH, bar, 0, 0, 0, 240);
            ch2end::fillR(r, 0, WIN_HEIGHT - bar, WIN_WIDTH, bar, 0, 0, 0, 240);
            ch2end::lineA(r, 0, bar, WIN_WIDTH, bar, 96, 138, 168, 46);
            ch2end::lineA(r, 0, WIN_HEIGHT - bar, WIN_WIDTH, WIN_HEIGHT - bar,
                          96, 138, 168, 46);
        }

        // ---- 2) 失去的瞬间：白闪之后跌入黑暗，只剩心跳、银铃与一点冷光 ----
        if (t >= T_SINK + 8 && t < T_SINK + 176) {
            double u = (t - T_SINK - 8) / 168.0;
            double a;
            if (u < 0.16) a = 178.0 * (u / 0.16);
            else if (u < 0.52) a = 178.0;
            else a = 178.0 * (1.0 - (u - 0.52) / 0.48);
            if (a > 0) ch2end::fillR(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, 0, 0, 0, (int)a);
            // 黑暗里的余烬：黑洞的细环 + 座舱里的银铃银光（都在黑幕之上重绘）
            Cam cam = cameraAt();
            double hxs = 400.0 + ((double)HOLE_X - cam.fx) * cam.zoom;
            double hys = 300.0 + ((double)HOLE_Y - cam.fy) * cam.zoom;
            double env = ch2end::clamp01(std::sin(ch2end::clamp01(u) * ch2end::PI));
            double ringA = env * (0.55 + 0.45 * std::sin(t * 0.12));
            if (t >= T_SINK + 24 && ringA > 0.02) {
                ch2end::ellipseArc(r, hxs, hys, 30.0 + 6.0 * std::sin(t * 0.1), 20.0,
                                   0.0, 0.0, ch2end::TWO_PI, 44, 255, 214, 172,
                                   (int)(130 * ringA), 1);
                ch2end::softDisc(r, (int)hxs, (int)hys, 24, 255, 168, 100,
                                 (int)(26 * ringA), 8);
            }
            double sxs = 400.0 + (shipAxisX() - cam.fx) * cam.zoom;
            double sys = 300.0 + (shipAxisY() - cam.fy) * cam.zoom;
            double bg = std::pow(std::sin(ch2end::clamp01((u - 0.16) / 0.66) * ch2end::PI), 2.0);
            if (bg > 0.01) {
                ArtFX::starGlint(r, (int)(sxs + 16.0), (int)(sys - 4.0),
                                 2 + (int)(3 * bg), 234, 242, 255, (int)(220 * bg));
                ch2end::ellipseArc(r, sxs + 16.0, sys - 4.0, 6.0 + 28.0 * bg,
                                   6.0 + 28.0 * bg, 0.0, 0.0, ch2end::TWO_PI, 28,
                                   222, 234, 255, (int)(110 * bg), 1);
            }
        }
        // 失去之后，画面边缘仍有一点缺氧般的暗角
        if (t >= T_SINK + 140 && t < T_COLLAPSE + 120) {
            double u = ch2end::clamp01((double)(t - T_SINK - 140) / 400.0);
            int a = (int)(64 * (1.0 - u));
            for (int k = 0; k < 20; ++k) {
                int aa = a * (20 - k) / 20;
                ch2end::fillR(r, k * 2, k, WIN_WIDTH - k * 4, 2, 0, 0, 0, aa / 4);
                ch2end::fillR(r, k * 2, WIN_HEIGHT - 2 - k, WIN_WIDTH - k * 4, 2, 0, 0, 0, aa / 4);
            }
        }

        // ---- 3) 全屏白闪 ----
        if (flashAlpha > 0) {
            ch2end::fillR(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, 255, 250, 242,
                          ch2end::clampi(flashAlpha, 0, 255));
        }

        // ---- 4) 收束淡出 ----
        if (t >= T_FADE) {
            double u = ch2end::smooth01((double)(t - T_FADE) / (double)(T_DONE - T_FADE));
            ch2end::fillR(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, 0, 0, 0, (int)(255 * u));
        }
        SDL_SetRenderDrawBlendMode(r, prev);
    }
};
