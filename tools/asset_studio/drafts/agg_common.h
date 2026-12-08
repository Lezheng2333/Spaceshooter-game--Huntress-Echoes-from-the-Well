#pragma once

// ============================================================
// Aggregatrix 美术方案 · 公用绘制辅助
//
// 三套方案共享同一套「六边形几何 + 裁剪 + 发光 + 确定性时序」，
// 但各自用自己的线条/填充语言去画，保证三案是同题不同风格，
// 而不是同风格换色。
//
// 本文件放在 drafts/ 根目录：
//   gen_drafts.py 只扫描子目录，所以它不会被误注册成草稿。
//   各草稿 draw.h 用 #include "agg_common.h"（-Idrafts 已在 Makefile 里）。
//
// 坐标约定：画布 800x600，Boss 居右，玩家在左（主盾朝左）。
// ============================================================

#include <SDL.h>
#include <cmath>
#include <vector>
#include <algorithm>
#include "art_fx.h"

namespace AggArt {

static const double PI  = 3.14159265358979323846;
static const double D2R = PI / 180.0;

// ------------------------------------------------------------
// 基础数学
// ------------------------------------------------------------
struct V2 {
    double x, y;
    V2() : x(0), y(0) {}
    V2(double xx, double yy) : x(xx), y(yy) {}
};

inline V2 operator+(const V2& a, const V2& b) { return V2(a.x + b.x, a.y + b.y); }
inline V2 operator-(const V2& a, const V2& b) { return V2(a.x - b.x, a.y - b.y); }
inline V2 operator*(const V2& a, double s)    { return V2(a.x * s, a.y * s); }
inline V2 operator/(const V2& a, double s)    { return V2(a.x / s, a.y / s); }
inline V2& operator+=(V2& a, const V2& b)     { a.x += b.x; a.y += b.y; return a; }

inline double dot(const V2& a, const V2& b)  { return a.x * b.x + a.y * b.y; }
inline double cross(const V2& a, const V2& b) { return a.x * b.y - a.y * b.x; }
inline double len(const V2& a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline V2 norm(const V2& a) {
    double l = len(a);
    return l > 1e-9 ? V2(a.x / l, a.y / l) : V2(0, 0);
}
inline V2 perp(const V2& a) { return V2(-a.y, a.x); }
inline V2 lerp(const V2& a, const V2& b, double t) { return a + (b - a) * t; }
inline double mixd(double a, double b, double t) { return a + (b - a) * t; }
inline double clampd(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline double clamp01(double v) { return clampd(v, 0.0, 1.0); }
inline int    clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline int    A(int alpha) { return clampi(alpha, 0, 255); }

// 确定性伪随机：同一个整数永远得到同一个 0..1，保证逐帧渲染稳定。
inline double hash01(int x) {
    unsigned h = (unsigned)(x * 374761393 + 668265263);
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (double)(h & 0xFFFF) / 65535.0;
}
inline double hashRange(int x, double lo, double hi) { return lo + (hi - lo) * hash01(x); }

// 正弦脉冲，返回 0..1
inline double pulse(double phase) { return 0.5 + 0.5 * std::sin(phase); }

// ------------------------------------------------------------
// 颜色
// ------------------------------------------------------------
struct Col {
    int r, g, b;
    Col() : r(255), g(255), b(255) {}
    Col(int rr, int gg, int bb) : r(rr), g(gg), b(bb) {}
};

inline Col shade(const Col& c, double k) {
    return Col(clampi((int)(c.r * k), 0, 255),
               clampi((int)(c.g * k), 0, 255),
               clampi((int)(c.b * k), 0, 255));
}
inline Col mixCol(const Col& a, const Col& b, double t) {
    t = clamp01(t);
    return Col(clampi((int)(a.r + (b.r - a.r) * t), 0, 255),
               clampi((int)(a.g + (b.g - a.g) * t), 0, 255),
               clampi((int)(a.b + (b.b - a.b) * t), 0, 255));
}

// 混合模式作用域：进入即开启 alpha 混合，离开自动还原。
struct BlendScope {
    SDL_Renderer* r;
    SDL_BlendMode prev;
    explicit BlendScope(SDL_Renderer* rr) : r(rr) {
        prev = SDL_BLENDMODE_NONE;
        if (r) {
            SDL_GetRenderDrawBlendMode(r, &prev);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        }
    }
    ~BlendScope() { if (r) SDL_SetRenderDrawBlendMode(r, prev); }
};

// ------------------------------------------------------------
// 基础绘制
// ------------------------------------------------------------
// 粗线：用填充四边形画，而不是多条偏移线。
// 偏移线在斜向时会出现像素级"串珠"摩尔纹，填充四边形是干净的一条。
inline void line(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                 const Col& c, int alpha, double width = 1.0) {
    if (!r || alpha <= 0) return;
    if (width <= 1.2) {
        SDL_SetRenderDrawColor(r, (Uint8)c.r, (Uint8)c.g, (Uint8)c.b, (Uint8)A(alpha));
        SDL_RenderDrawLine(r, (int)std::lround(x0), (int)std::lround(y0),
                              (int)std::lround(x1), (int)std::lround(y1));
        return;
    }
    V2 d = norm(V2(x1 - x0, y1 - y0));
    V2 n = perp(d) * (width * 0.5);
    std::vector<V2> q(4);
    q[0] = V2(x0, y0) + n;
    q[1] = V2(x1, y1) + n;
    q[2] = V2(x1, y1) - n;
    q[3] = V2(x0, y0) - n;
    SDL_Point sp[4];
    for (int i = 0; i < 4; ++i) {
        sp[i].x = (int)std::lround(q[i].x);
        sp[i].y = (int)std::lround(q[i].y);
    }
    ArtFX::fillPoly(r, sp, 4, c.r, c.g, c.b, A(alpha));
}

inline void polyLine(SDL_Renderer* r, const std::vector<V2>& pts,
                     const Col& c, int alpha, double width = 1.0, bool close = false) {
    if (pts.size() < 2) return;
    for (size_t i = 0; i + 1 < pts.size(); ++i)
        line(r, pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y, c, alpha, width);
    if (close)
        line(r, pts.back().x, pts.back().y, pts.front().x, pts.front().y, c, alpha, width);
}

inline void fillPoly(SDL_Renderer* r, const std::vector<V2>& pts, const Col& c, int alpha) {
    if (!r || pts.size() < 3 || alpha <= 0) return;
    std::vector<SDL_Point> sp(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) {
        sp[i].x = (int)std::lround(pts[i].x);
        sp[i].y = (int)std::lround(pts[i].y);
    }
    ArtFX::fillPoly(r, &sp[0], (int)sp.size(), c.r, c.g, c.b, A(alpha));
}

// 实心圆（逐行扫描）；半径 <= 0 画一个点。
inline void disc(SDL_Renderer* r, double cx, double cy, double radius, const Col& c, int alpha) {
    if (!r || alpha <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)c.r, (Uint8)c.g, (Uint8)c.b, (Uint8)A(alpha));
    int R = (int)radius;
    if (R < 1) { SDL_RenderDrawPoint(r, (int)std::lround(cx), (int)std::lround(cy)); return; }
    for (int y = -R; y <= R; ++y) {
        int hw = (int)std::sqrt((double)std::max(0, R * R - y * y));
        SDL_RenderDrawLine(r, (int)std::lround(cx) - hw, (int)std::lround(cy) + y,
                              (int)std::lround(cx) + hw, (int)std::lround(cy) + y);
    }
}

// 柔光圆：由外到内多层叠加，做出"灯"的感觉。
inline void glowDisc(SDL_Renderer* r, double cx, double cy, double radius,
                     const Col& c, int alpha, int layers = 5) {
    if (!r || alpha <= 0 || radius <= 0) return;
    for (int l = layers; l >= 1; --l) {
        double rr = radius * (double)l / (double)layers;
        int a = (int)(alpha / (double)l * 1.35);
        disc(r, cx, cy, rr, c, A(a));
    }
}

// 柔和径向光：很多层 + 每层极低 alpha，避免暗背景上出现"同心圆台阶"。
inline void softGlow(SDL_Renderer* r, double cx, double cy, double radius,
                     const Col& c, int totalAlpha, int layers = 18) {
    if (!r || totalAlpha <= 0 || radius <= 0) return;
    if (layers < 4) layers = 4;
    int per = (int)std::ceil((double)totalAlpha / (double)layers);
    if (per < 1) per = 1;
    for (int l = layers; l >= 1; --l) {
        double rr = radius * (double)l / (double)layers;
        disc(r, cx, cy, rr, c, A(per));
    }
}

// 椭圆上的一段弧
inline void arc(SDL_Renderer* r, double cx, double cy, double rx, double ry,
                double a0, double a1, const Col& c, int alpha, int segs = 64,
                double width = 1.0) {
    if (segs < 2) segs = 2;
    V2 prev;
    for (int i = 0; i <= segs; ++i) {
        double t = (double)i / (double)segs;
        double a = a0 + (a1 - a0) * t;
        V2 cur(cx + std::cos(a) * rx, cy + std::sin(a) * ry);
        if (i > 0) line(r, prev.x, prev.y, cur.x, cur.y, c, alpha, width);
        prev = cur;
    }
}

// 旋转椭圆环
inline void ellipseRing(SDL_Renderer* r, V2 c, double rx, double ry, double rot,
                        const Col& col, int alpha, int segs, double width) {
    V2 prev;
    for (int i = 0; i <= segs; ++i) {
        double t = 2.0 * PI * i / segs;
        V2 p(std::cos(t) * rx, std::sin(t) * ry);
        V2 q(p.x * std::cos(rot) - p.y * std::sin(rot),
             p.x * std::sin(rot) + p.y * std::cos(rot));
        if (i > 0) line(r, prev.x + c.x, prev.y + c.y, q.x + c.x, q.y + c.y, col, alpha, width);
        prev = q;
    }
}

// 虚线
inline void dashedLine(SDL_Renderer* r, V2 a, V2 b, const Col& c, int alpha,
                       double dash = 6.0, double gap = 6.0, double width = 1.0,
                       double phase = 0.0) {
    V2 d = b - a;
    double total = len(d);
    if (total < 0.5) return;
    V2 u = d / total;
    double pos = std::fmod(phase, dash + gap);
    if (pos < 0) pos += dash + gap;
    pos -= (dash + gap);
    while (pos < total) {
        double s = pos < 0 ? 0 : pos;
        double e = pos + dash;
        if (e > total) e = total;
        if (s < e) {
            V2 p0 = a + u * s;
            V2 p1 = a + u * e;
            line(r, p0.x, p0.y, p1.x, p1.y, c, alpha, width);
        }
        pos += dash + gap;
    }
}

// 虚线圆 / 椭圆
inline void dashedArc(SDL_Renderer* r, double cx, double cy, double rx, double ry,
                      double a0, double a1, const Col& c, int alpha,
                      int dashSegs = 4, double width = 1.0, double phase = 0.0) {
    double span = a1 - a0;
    double step = span / std::max(4, dashSegs * 2);
    for (int i = 0; i < dashSegs * 2; ++i) {
        double t0 = a0 + (i + phase) * step;
        double t1 = t0 + step;
        if (t1 > a1) break;
        arc(r, cx, cy, rx, ry, t0, t1, c, alpha, 6, width);
    }
}

// 二次贝塞尔采样成折线
inline std::vector<V2> bezier(const V2& p0, const V2& p1, const V2& p2, int segs = 18) {
    std::vector<V2> out;
    out.reserve(segs + 1);
    for (int i = 0; i <= segs; ++i) {
        double t = (double)i / (double)segs;
        double u = 1.0 - t;
        out.push_back(p0 * (u * u) + p1 * (2.0 * u * t) + p2 * (t * t));
    }
    return out;
}

// 沿折线找点（t=0..1），用于能量小球沿线流动。
inline V2 pointOnPolyline(const std::vector<V2>& pts, double t) {
    if (pts.empty()) return V2(0, 0);
    if (pts.size() == 1) return pts[0];
    double total = 0;
    for (size_t i = 0; i + 1 < pts.size(); ++i) total += len(pts[i + 1] - pts[i]);
    if (total < 1e-9) return pts[0];
    double want = clamp01(t) * total;
    double acc = 0;
    for (size_t i = 0; i + 1 < pts.size(); ++i) {
        double seg = len(pts[i + 1] - pts[i]);
        if (acc + seg >= want) {
            double k = (want - acc) / std::max(1e-9, seg);
            return lerp(pts[i], pts[i + 1], k);
        }
        acc += seg;
    }
    return pts.back();
}

// ------------------------------------------------------------
// 六边形几何
// ------------------------------------------------------------
// flatTop=true  -> 平顶六边形（左右各一个尖，上边是平的）
// flatTop=false -> 尖顶六边形（上下各一个尖，左边是竖直的平边）
inline std::vector<V2> hexCorners(double cx, double cy, double R, bool flatTop) {
    std::vector<V2> p;
    p.reserve(6);
    double start = flatTop ? 0.0 : 30.0;
    for (int i = 0; i < 6; ++i) {
        double a = (start + 60.0 * i) * D2R;
        p.push_back(V2(cx + R * std::cos(a), cy + R * std::sin(a)));
    }
    return p;
}

// 点是否在凸多边形内（顶点按角度递增生成 => 内部在边左侧）
inline bool inConvex(const V2& pt, const std::vector<V2>& convex) {
    int n = (int)convex.size();
    for (int i = 0; i < n; ++i) {
        V2 a = convex[i], b = convex[(i + 1) % n];
        if (cross(b - a, pt - a) < -0.0001) return false;
    }
    return true;
}

// Sutherland-Hodgman：把 poly 裁剪到凸多边形 convex 内部
inline std::vector<V2> clipConvex(const std::vector<V2>& poly, const std::vector<V2>& convex) {
    std::vector<V2> out = poly;
    int n = (int)convex.size();
    for (int i = 0; i < n && !out.empty(); ++i) {
        V2 a = convex[i], b = convex[(i + 1) % n];
        std::vector<V2> in = out;
        out.clear();
        size_t m = in.size();
        for (size_t j = 0; j < m; ++j) {
            V2 p = in[j], q = in[(j + 1) % m];
            double sp = cross(b - a, p - a);
            double sq = cross(b - a, q - a);
            bool pin = sp >= -0.0001;
            bool qin = sq >= -0.0001;
            if (pin) out.push_back(p);
            if (pin != qin) {
                double t = sp / (sp - sq);
                out.push_back(lerp(p, q, t));
            }
        }
    }
    return out;
}

// 一个被裁剪后的小六边形单元
struct Cell {
    std::vector<V2> pts;   // 裁剪后的多边形（可能 3~12 边）
    V2 c;                  // 质心
    double area;           // 近似面积（质心多边形叉积）
};

inline double polyArea(const std::vector<V2>& pts) {
    double s = 0;
    for (size_t i = 0; i < pts.size(); ++i) {
        const V2& a = pts[i];
        const V2& b = pts[(i + 1) % pts.size()];
        s += a.x * b.y - b.x * a.y;
    }
    return std::fabs(s) * 0.5;
}

inline V2 polyCentroid(const std::vector<V2>& pts) {
    V2 c(0, 0);
    if (pts.empty()) return c;
    for (size_t i = 0; i < pts.size(); ++i) c += pts[i];
    return c / (double)pts.size();
}

// 六边形网格铺满一个更大的六边形，返回所有被裁剪的单元。
// bigFlat / tileFlat 可以不同方向（大盾 30° 与单元 0°，裁剪自然）。
inline std::vector<Cell> hexTiledCells(V2 bigC, double bigR, bool bigFlat,
                                       double tileR, bool tileFlat) {
    std::vector<Cell> cells;
    if (bigR <= 1 || tileR <= 0.5) return cells;
    std::vector<V2> big = hexCorners(bigC.x, bigC.y, bigR, bigFlat);

    int N = (int)(bigR / tileR) + 3;
    double s3 = std::sqrt(3.0);
    for (int q = -N; q <= N; ++q) {
        for (int r = -N - 2; r <= N + 2; ++r) {
            V2 ctr;
            if (tileFlat) {
                // 平顶单元：x = 1.5 t q ; y = sqrt3 t (r + q/2)
                ctr = V2(bigC.x + 1.5 * tileR * q,
                         bigC.y + s3 * tileR * (r + q * 0.5));
            } else {
                // 尖顶单元：x = sqrt3 t (q + r/2) ; y = 1.5 t r
                ctr = V2(bigC.x + s3 * tileR * (q + r * 0.5),
                         bigC.y + 1.5 * tileR * r);
            }
            if (std::fabs(ctr.x - bigC.x) > bigR + 2 * tileR) continue;
            if (std::fabs(ctr.y - bigC.y) > bigR + 2 * tileR) continue;

            std::vector<V2> tile = hexCorners(ctr.x, ctr.y, tileR, tileFlat);
            std::vector<V2> clipped = clipConvex(tile, big);
            if (clipped.size() < 3) continue;
            double area = polyArea(clipped);
            if (area < 6.0) continue;

            Cell cell;
            cell.pts = clipped;
            cell.c = polyCentroid(clipped);
            cell.area = area;
            cells.push_back(cell);
        }
    }
    return cells;
}

// 点到六边形边界的近似归一化距离（0 = 中心，1 = 边界）
inline double hexDist01(const V2& p, const V2& c, double R, bool flatTop) {
    double ang = std::atan2(p.y - c.y, p.x - c.x);
    // 六边形边界半径随角度变化；用 30° 周期折返得到边界半径。
    double off = flatTop ? 0.0 : (30.0 * D2R);
    double a = ang - off;
    double m = std::fmod(std::fabs(a), 60.0 * D2R);
    double edgeR = R * std::cos(30.0 * D2R) / std::cos(m - 30.0 * D2R);
    return clamp01(len(p - c) / std::max(1.0, edgeR));
}

// ------------------------------------------------------------
// 常用特效
// ------------------------------------------------------------
// 星芒（4 方向长 + 4 方向短）
inline void starGlint(SDL_Renderer* r, double x, double y, double radius,
                      const Col& c, int alpha) {
    line(r, x - radius * 2.2, y, x + radius * 2.2, y, c, alpha / 4, 1);
    line(r, x, y - radius * 2.2, x, y + radius * 2.2, c, alpha / 4, 1);
    line(r, x - radius * 1.2, y, x + radius * 1.2, y, c, alpha / 2, 1);
    line(r, x, y - radius * 1.2, x, y + radius * 1.2, c, alpha / 2, 1);
    line(r, x - radius * 0.5, y, x + radius * 0.5, y, c, alpha, 1);
    line(r, x, y - radius * 0.5, x, y + radius * 0.5, c, alpha, 1);
}

// 细圆环（用 4 段折线，抗锯齿不追求，够用）
inline void ring(SDL_Renderer* r, double cx, double cy, double radius,
                 const Col& c, int alpha, int segs = 40, double width = 1.0) {
    arc(r, cx, cy, radius, radius, 0, PI * 2.0, c, alpha, segs, width);
}

// 准星式目标标记（玩家位置提示，不画战机）
inline void reticle(SDL_Renderer* r, double x, double y, double radius,
                    const Col& c, int alpha, double rot = 0.0, double gapRatio = 0.42) {
    double gap = radius * gapRatio;
    for (int i = 0; i < 4; ++i) {
        double a = rot + i * PI * 0.5;
        V2 u(std::cos(a), std::sin(a));
        line(r, x + u.x * gap, y + u.y * gap,
                x + u.x * radius, y + u.y * radius, c, alpha, 1);
    }
    ring(r, x, y, gap * 0.62, c, alpha / 2, 20, 1);
    line(r, x - 2, y, x + 2, y, c, alpha, 1);
    line(r, x, y - 2, x, y + 2, c, alpha, 1);
}

} // namespace AggArt
