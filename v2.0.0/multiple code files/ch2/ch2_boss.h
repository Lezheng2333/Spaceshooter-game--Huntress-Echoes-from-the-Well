#pragma once

#include "../audio.h"
#include "../constants.h"
#include "../floating_text.h"
#include "../font.h"
#include "../art_fx.h"
#include "../particles.h"
#include "../player.h"
#include "../renderer.h"
#include "../types.h"

// ==============================================================
// Ch2AggregatrixBoss — Chapter 2 final boss "AGGREGATRIX / 聚合母体"
//
// 外观（美术方案 2「消化母体」）：
//   · 主体是一颗小心脏（竖瞳 + 动脉），位于右侧；
//   · 正面（朝向玩家）是一整块由六边形细胞膜密铺成的大能量盾；
//   · 盾外游离着 2 枚卵形小盾（二阶段分裂为 4 枚）。
//
// 机制：
//   ENTERING  盾面从核心一侧逐格组装，游离盾从右侧飞入（无敌）
//   PHASE1    主体弹幕循环 + 两枚游离盾错开 0.5s 的「扫描 → 锁定 → 激光」
//   SPLIT     半血：两枚游离盾像细胞有丝分裂一样二变四（无敌，1.5 秒）
//   PHASE2    四枚游离盾按对角线成对、各自节奏；每盾激光间隔 5~7 秒随机；
//             主体弹幕数量与频率下降，用以平衡难度
//   DYING     链式爆炸 → defeated
//
// 游离盾锁定流程（每枚独立）：
//   SCAN 3s   一条浅浅的红色细线跟随玩家
//   BLINK 1s  锁死最后位置，红线闪烁并越来越快
//   FIRE 1s   朝锁定点发射激光（玩家可以提前离开那个点躲开）
//
// 本文件全部内联实现；不新增游戏内图片资源。
// ==============================================================

// ------------------------------------------------------------------
// 六边形几何 / 绘制小工具（仅本文件使用）
// ------------------------------------------------------------------
namespace ch2agg {

static const double PI = 3.14159265358979323846;
static const double D2R = PI / 180.0;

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

inline double len(const V2& a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline V2 norm(const V2& a) {
    double l = len(a);
    return l > 1e-9 ? V2(a.x / l, a.y / l) : V2(0, 0);
}
inline V2 perp(const V2& a) { return V2(-a.y, a.x); }
inline V2 lerp(const V2& a, const V2& b, double t) { return a + (b - a) * t; }
inline double clampd(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline double clamp01(double v) { return clampd(v, 0.0, 1.0); }
inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline int A(int alpha) { return clampi(alpha, 0, 255); }

inline double hash01(int x) { return ArtFX::hash01(x); }
inline int mixI(int a, int b, double t) { return a + (int)((b - a) * clamp01(t)); }

// 乘 0x010101 的整数插值（避免每处都写三个通道的 mixI）
struct RGB {
    int r, g, b;
    RGB() : r(255), g(255), b(255) {}
    RGB(int rr, int gg, int bb) : r(rr), g(gg), b(bb) {}
};
inline RGB mixc(const RGB& a, const RGB& b, double t) {
    t = clamp01(t);
    return RGB(mixI(a.r, b.r, t), mixI(a.g, b.g, t), mixI(a.b, b.b, t));
}

// 六边形顶点；flatTop=false 为尖顶（左右是竖直边），true 为平顶。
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

inline bool insideConvex(const V2& pt, const std::vector<V2>& poly) {
    int n = (int)poly.size();
    for (int i = 0; i < n; ++i) {
        const V2& a = poly[i];
        const V2& b = poly[(i + 1) % n];
        double cr = (b.x - a.x) * (pt.y - a.y) - (b.y - a.y) * (pt.x - a.x);
        if (cr < -0.0001) return false;
    }
    return true;
}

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
            double sp = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
            double sq = (b.x - a.x) * (q.y - a.y) - (b.y - a.y) * (q.x - a.x);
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

inline double polyArea(const std::vector<V2>& pts) {
    double s = 0;
    for (size_t i = 0; i < pts.size(); ++i) {
        const V2& a = pts[i];
        const V2& b = pts[(i + 1) % pts.size()];
        s += a.x * b.y - b.x * a.y;
    }
    return std::fabs(s) * 0.5;
}

// ---- 绘制（调用方负责开启 alpha 混合）----
inline void setCol(SDL_Renderer* r, const RGB& c, int alpha) {
    SDL_SetRenderDrawColor(r, (Uint8)clampi(c.r, 0, 255), (Uint8)clampi(c.g, 0, 255),
                           (Uint8)clampi(c.b, 0, 255), (Uint8)A(alpha));
}

inline void fillV2(SDL_Renderer* r, const std::vector<V2>& pts, const RGB& c, int alpha) {
    if (pts.size() < 3 || alpha <= 0) return;
    SDL_Point sp[24];
    size_t n = pts.size();
    if (n > 24) n = 24;
    for (size_t i = 0; i < n; ++i) {
        sp[i].x = (int)std::lround(pts[i].x);
        sp[i].y = (int)std::lround(pts[i].y);
    }
    ArtFX::fillPoly(r, sp, (int)n, c.r, c.g, c.b, A(alpha));
}

inline void lineA(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                  const RGB& c, int alpha, double width = 1.0) {
    if (alpha <= 0) return;
    if (width <= 1.2) {
        setCol(r, c, alpha);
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
    fillV2(r, q, c, alpha);
}

inline void polylineA(SDL_Renderer* r, const std::vector<V2>& pts,
                      const RGB& c, int alpha, double width = 1.0, bool close = false) {
    for (size_t i = 0; i + 1 < pts.size(); ++i)
        lineA(r, pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y, c, alpha, width);
    if (close && pts.size() > 2)
        lineA(r, pts.back().x, pts.back().y, pts.front().x, pts.front().y, c, alpha, width);
}

inline void discA(SDL_Renderer* r, double cx, double cy, double radius,
                  const RGB& c, int alpha) {
    if (alpha <= 0 || radius <= 0) return;
    setCol(r, c, alpha);
    int R = (int)radius;
    int cxi = (int)std::lround(cx), cyi = (int)std::lround(cy);
    for (int y = -R; y <= R; ++y) {
        int hw = (int)std::sqrt((double)std::max(0, R * R - y * y));
        SDL_RenderDrawLine(r, cxi - hw, cyi + y, cxi + hw, cyi + y);
    }
}

// 用几层同心圆环做"柔光"（比多层实心圆便宜）
inline void glowRings(SDL_Renderer* r, double cx, double cy, double radius,
                      const RGB& c, int alpha, int layers = 5) {
    for (int l = layers; l >= 1; --l) {
        double rr = radius * (double)l / (double)layers;
        int a = A((int)(alpha * (0.22 + 0.16 * (layers - l))));
        int segs = 28;
        V2 prev(cx + rr, cy);
        for (int i = 1; i <= segs; ++i) {
            double a0 = 2.0 * PI * i / segs;
            V2 cur(cx + rr * std::cos(a0), cy + rr * std::sin(a0));
            lineA(r, prev.x, prev.y, cur.x, cur.y, c, a, 1.0);
            prev = cur;
        }
    }
}

inline void ringA(SDL_Renderer* r, double cx, double cy, double rr,
                  const RGB& c, int alpha, int segs = 36, double width = 1.0) {
    V2 prev(cx + rr, cy);
    for (int i = 1; i <= segs; ++i) {
        double a0 = 2.0 * PI * i / segs;
        V2 cur(cx + rr * std::cos(a0), cy + rr * std::sin(a0));
        lineA(r, prev.x, prev.y, cur.x, cur.y, c, alpha, width);
        prev = cur;
    }
}

inline std::vector<V2> bezier3(const V2& p0, const V2& p1, const V2& p2, int segs) {
    std::vector<V2> out;
    out.reserve(segs + 1);
    for (int i = 0; i <= segs; ++i) {
        double t = (double)i / (double)segs;
        double u = 1.0 - t;
        out.push_back(V2(p0.x * u * u + p1.x * 2.0 * u * t + p2.x * t * t,
                         p0.y * u * u + p1.y * 2.0 * u * t + p2.y * t * t));
    }
    return out;
}

// 有机扰动后的六边形（每条边细分 3 段）
inline std::vector<V2> wobbleHex(double cx, double cy, double R, double amp,
                                 double phase, bool flatTop = false) {
    std::vector<V2> base = hexCorners(cx, cy, R, flatTop);
    std::vector<V2> out;
    out.reserve(18);
    for (int i = 0; i < 6; ++i) {
        V2 a = base[i], b = base[(i + 1) % 6];
        for (int k = 0; k < 3; ++k) {
            double t = (double)k / 3.0;
            V2 p = lerp(a, b, t);
            V2 n = perp(norm(b - a));
            double wig = std::sin(phase + i * 1.7 + t * 5.2) * amp;
            out.push_back(p + n * wig);
        }
    }
    return out;
}

// 一个盾面单元（预计算后每帧只画）
struct Cell {
    std::vector<V2> pts;      // 裁剪后的填充多边形
    std::vector<V2> jit;      // 带有机抖动的描边
    V2 c;                     // 质心
    double lit;               // 离核心一侧的受光 0..1
    int    kind;              // 0 普通 / 1 细胞核 / 2 湿润高光
    double nucR;              // 细胞核半径
    double hiA;               // 高光弧起始角
};

} // namespace ch2agg

// ==============================================================
// Boss
// ==============================================================
class Ch2AggregatrixBoss {
public:
    enum State { INACTIVE, ENTERING, PHASE1, SPLIT, PHASE2, DYING };
    enum EscortPhase { E_IDLE = 0, E_SCAN = 1, E_BLINK = 2, E_FIRE = 3 };

    // ---- 游离盾 ----
    struct Escort {
        double x, y;            // 当前中心
        double fireX, fireY;    // 发射原点（锁定瞬间冻结）
        double aimX, aimY;      // 锁定的玩家坐标
        double angle;           // 轨道角（度）
        double scanX, scanY;    // 扫描阶段实时跟随的玩家位置（画狙线用）
        int    phase;           // E_IDLE / E_SCAN / E_BLINK / E_FIRE
        int    timer;           // 当前阶段计时
        int    restTimer;       // 距离下一次扫描的帧数
        int    shotIndex;       // 本盾第几次射击（确定性随机种子）
        double wobble;          // 呼吸相位
        template <class Ar> void visit(Ar& ar) {
            ar.ioNum(x); ar.ioNum(y);
            ar.ioNum(fireX); ar.ioNum(fireY); ar.ioNum(aimX); ar.ioNum(aimY);
            ar.ioNum(angle); ar.ioNum(scanX); ar.ioNum(scanY);
            ar.ioNum(phase); ar.ioNum(timer); ar.ioNum(restTimer);
            ar.ioNum(shotIndex); ar.ioNum(wobble);
        }
    };

    // ---- 数值 ----
    static const int MAX_HP = 500;
    static const int SPLIT_HP = 250;

    static const int ENTER_FRAMES  = 150;
    static const int SCAN_FRAMES   = 180;   // 3 秒狙线跟随
    static const int BLINK_FRAMES  = 60;    // 1 秒闪烁加速
    static const int FIRE_FRAMES   = 60;    // 1 秒激光
    static const int SPLIT_FRAMES  = 90;
    static const int DEATH_FRAMES  = 240;   // 击败演出：4 秒（分阶段爆炸 + 核心塌缩）
    static const int PHASE1_INTERVAL = 360; // 一阶段每 6 秒一轮

    // ---- 构图 ----
    static const double SHIELD_CX, SHIELD_CY, SHIELD_R;
    static const double CORE_CX, CORE_CY, CORE_R;
    static const double ORBIT_CX, ORBIT_CY, ORBIT_R;
    static const double ESCORT_R1, ESCORT_R2;

    // ---- 战斗状态（会被存档）----
    State state;
    int   timer;
    double x, y;               // 主盾中心（保留给瞄准辅助/接口）
    int   hp, maxHp;
    int   flashTimer;          // 受击闪白
    double spinAngle;          // 整体呼吸相位
    int   pattern;             // 主体弹幕模式 0/1/2
    int   patternTimer;
    int   volleyCount;
    int   deathTimer;
    int   shakeTimer;          // 击败演出的屏幕震动
    int   shakeX, shakeY;
    bool  defeated;
    int   lastHitByPulse;
    int   swapCooldown;        // 一阶段"迅速交换位置"倒计时
    int   swapAnim;            // 交换瞬间的动画计时
    std::vector<Ch2EnemyBullet> bullets;
    std::vector<Escort> escorts;

    // ---- 无障碍（运行态，不入档）----
    bool fxReduceFlash;        // 1 = REDUCE FLASH：drawDyingEffects 整屏爆闪 alpha ×0.35

    // ---- 预计算盾面（不存档）----
    std::vector<ch2agg::Cell> shieldCells;

    Ch2AggregatrixBoss() : fxReduceFlash(false) { reset(); }

    // ==========================================================
    // 生命周期
    // ==========================================================
    void reset() {
        state = INACTIVE; timer = 0;
        x = SHIELD_CX; y = SHIELD_CY;
        hp = MAX_HP; maxHp = MAX_HP;
        flashTimer = 0; spinAngle = 0;
        pattern = 0; patternTimer = 0; volleyCount = 0;
        deathTimer = 0; defeated = false;
        shakeTimer = 0; shakeX = 0; shakeY = 0;
        lastHitByPulse = -1;
        swapCooldown = 600; swapAnim = 0;
        bullets.clear();
        escorts.clear();
        buildShieldCells();
    }

    void startEntering() {
        reset();
        state = ENTERING;
        timer = 0;
    }

    // ==========================================================
    // 查询接口
    // ==========================================================
    State  getState()   const { return state; }
    double getX()       const { return x; }
    double getY()       const { return y; }
    double getRadius()  const { return SHIELD_R; }
    int    getHp()      const { return hp; }
    int    getMaxHp()   const { return maxHp; }
    bool   isDefeated() const { return defeated; }
    int    getShakeTimer() const { return shakeTimer; }
    int    getShakeX() const { return shakeX; }
    int    getShakeY() const { return shakeY; }
    // 无障碍：REDUCE FLASH（运行态，不入档；由 Game::applyAccessibility 调用）。
    // 击败演出的整屏爆闪 alpha ×0.35；击破 shake 由 Game 在 shakeTex 整屏位移处按 reduceShake 归零。
    void   setFxAccessibility(bool reduceShake, bool reduceFlash) {
        (void)reduceShake;
        fxReduceFlash = reduceFlash;
    }
    bool   isReduceFlash() const { return fxReduceFlash; }
    void   clearBullets() { bullets.clear(); }
    bool   isFighting() const { return state == PHASE1 || state == PHASE2; }
    bool   isInvulnerable() const {
        return state == ENTERING || state == SPLIT || state == DYING || state == INACTIVE;
    }

    // 存档：顺序即字节顺序。新增/修改字段请同步提升 SAVE_FORMAT_VERSION。
    template <class Ar> void visit(Ar& ar) {
        ar.ioEnum(state); ar.ioNum(timer);
        ar.ioNum(x); ar.ioNum(y);
        ar.ioNum(hp); ar.ioNum(maxHp);
        ar.ioNum(flashTimer); ar.ioNum(spinAngle);
        ar.ioNum(pattern); ar.ioNum(patternTimer); ar.ioNum(volleyCount);
        ar.ioNum(deathTimer); ar.ioNum(shakeTimer); ar.ioNum(shakeX); ar.ioNum(shakeY);
        ar.ioBool(defeated);
        ar.ioNum(lastHitByPulse);
        ar.ioNum(swapCooldown); ar.ioNum(swapAnim);
        ar.ioVecObj(bullets);
        ar.ioVecObj(escorts);
    }

    // ==========================================================
    // 伤害 / 阶段
    // ==========================================================
    void takeDamage(int dmg, AudioEngine* audio = nullptr) {
        if (isInvulnerable()) return;
        hp -= dmg;
        flashTimer = 5;
        if (hp <= 0) {
            hp = 0;
            beginDying(audio);
            return;
        }
        if (state == PHASE1 && hp <= SPLIT_HP) beginSplit(audio);
    }

    // ---------------- 主盾透视 ----------------
    // 关卡背景是"球形研究室"，主盾不是正对镜头的平板：它绕竖直轴略偏向玩家，
    // 左侧（离玩家近）更大、右侧（离核心/后墙远）更小，水平方向被压扁。
    // 这个投影同时用于绘制与命中反变换，保证"看到哪里就能打到哪里"。
    static ch2agg::V2 projectShield(const ch2agg::V2& p) {
        double u = (p.x - SHIELD_CX) / SHIELD_R;
        double v = (p.y - SHIELD_CY) / SHIELD_R;
        // 盾面右侧（靠核心、离玩家远的那条边）更近更大，左侧（朝玩家）更远更小；
        // 这样盾面法线朝向玩家（左前方），而不是背对玩家。
        double s = 1.0 / (1.0 - u * 0.20);
        return ch2agg::V2(SHIELD_CX + u * SHIELD_R * 0.82 * s,
                          SHIELD_CY + v * SHIELD_R * s);
    }
    // 屏幕点 → 盾面局部坐标（u,v，|u|<=1 的大六边形内）
    static bool shieldLocal(const ch2agg::V2& p, double& u, double& v) {
        double q = (p.x - SHIELD_CX) / (SHIELD_R * 0.82);
        double denom = 1.0 + q * 0.20;
        if (std::fabs(denom) < 1e-4) return false;
        u = q / denom;                 // projectShield 的反函数（s = 1/(1-u*k)）
        double s = 1.0 / (1.0 - u * 0.20);
        v = (p.y - SHIELD_CY) / (SHIELD_R * s);
        return true;
    }
    static std::vector<ch2agg::V2> projectShieldPoly(const std::vector<ch2agg::V2>& pts) {
        std::vector<ch2agg::V2> out;
        out.reserve(pts.size());
        for (size_t i = 0; i < pts.size(); ++i) out.push_back(projectShield(pts[i]));
        return out;
    }
    // 游离盾自身也随透视轻微压扁（左侧略大、右侧略小）
    static ch2agg::V2 projectEscortPoint(const ch2agg::V2& p, const ch2agg::V2& E, double er) {
        double u = (p.x - E.x) / er;
        double v = (p.y - E.y) / er;
        double s = 1.0 / (1.0 - u * 0.16);
        return ch2agg::V2(E.x + u * er * 0.90 * s, E.y + v * er * s);
    }
    static std::vector<ch2agg::V2> projectEscortPoly(const std::vector<ch2agg::V2>& pts,
                                                     const ch2agg::V2& E, double er) {
        std::vector<ch2agg::V2> out;
        out.reserve(pts.size());
        for (size_t i = 0; i < pts.size(); ++i) out.push_back(projectEscortPoint(pts[i], E, er));
        return out;
    }

    // 玩家子弹/冲击波命中的主体判定（透视后的六边形盾面 + 核心圆）
    bool hitsMainBody(double bx, double by) const {
        if (!isFighting()) return false;
        ch2agg::V2 p(bx, by);
        double u = 0, v = 0;
        if (shieldLocal(p, u, v)) {
            static const std::vector<ch2agg::V2> localHex =
                ch2agg::hexCorners(0.0, 0.0, 1.0, false);
            if (ch2agg::insideConvex(ch2agg::V2(u, v), localHex)) return true;
        }
        double dx = bx - CORE_CX, dy = by - CORE_CY;
        return dx * dx + dy * dy <= CORE_R * CORE_R;
    }

    // ==========================================================
    // 更新
    // ==========================================================
    void update(Player& pl, double& hpRef, bool& goRef,
                ParticleManager& pm, AudioEngine& audio, FloatingTextManager& ftMgr) {
        if (state == INACTIVE) return;
        timer++;
        spinAngle += 0.018;
        if (flashTimer > 0) flashTimer--;
        if (swapAnim > 0) swapAnim--;

        updateBullets();

        switch (state) {
        case ENTERING:
            if (timer >= ENTER_FRAMES) beginPhase1(audio);
            break;

        case PHASE1:
        case PHASE2:
            updatePatterns(pl, audio);
            updateEscorts(pl, hpRef, goRef, pm, audio, ftMgr);
            // 二阶段不再召唤小怪；主体也不再是"接触即伤"的实心圆
            break;

        case SPLIT:
            if (timer >= SPLIT_FRAMES) beginPhase2(audio);
            break;

        case DYING:
            updateDying(pm, audio);
            break;

        default:
            break;
        }

        // 敌方弹幕 vs 玩家
        if ((state == PHASE1 || state == PHASE2) && pl.getInvFrames() <= 0) {
            for (auto& eb : bullets) {
                if (!eb.active) continue;
                if (pl.hitByCircle(eb.x, eb.y, 4.0)) {
                    eb.active = false;
                    damagePlayer(pl, hpRef, goRef, pm, audio, ftMgr);
                    break;   // 一帧最多掉 1 血
                }
            }
        }
    }

    // ==========================================================
    // 绘制
    // ==========================================================
    void draw(SDL_Renderer* r) const {
        if (state == INACTIVE) return;
        ArtFX::BlendGuard guard(r);

        double reveal = 1.0;
        if (state == ENTERING) reveal = ch2agg::clamp01((double)timer / 110.0);
        double dying = 0.0;
        if (state == DYING) dying = ch2agg::clamp01((double)deathTimer / 140.0);

        drawMainShield(r, reveal, dying);
        drawMainRim(r, reveal, dying);
        drawCore(r, reveal, dying);
        drawEscorts(r, reveal);
        if (state == SPLIT) drawSplitEffect(r);

        if (state == DYING) {
            for (int k = 0; k < 5; ++k) {
                double a = deathTimer * 0.13 + k * 1.7;
                double rr = 20.0 + k * 16.0;
                double px = CORE_CX + std::cos(a) * rr;
                double py = CORE_CY + std::sin(a) * rr * 0.8;
                ArtFX::starGlint(r, (int)px, (int)py, 1 + k % 2,
                                 255, 160, 105, (int)(180 * (1.0 - dying)));
            }
        }
    }

    // 弹幕 + 激光 + 扫描线（画在玩家之后，保证激光可见）
    void drawBullets(SDL_Renderer* r) const {
        ArtFX::BlendGuard guard(r);
        if (state == INACTIVE) return;

        // 扫描线：先画在激光下面
        if (state == PHASE1 || state == PHASE2) {
            for (size_t i = 0; i < escorts.size(); ++i)
                drawEscortSight(r, escorts[i], (int)i);
        }

        drawLaserBeams(r);

        // 主体弹幕：不规则血肉碎片
        for (const auto& b : bullets) {
            if (!b.active) continue;
            double bx = b.x, by = b.y;
            double sp = std::sqrt(b.dx * b.dx + b.dy * b.dy);
            double ux = sp > 0.01 ? b.dx / sp : -1.0;
            double uy = sp > 0.01 ? b.dy / sp : 0.0;
            double sz = (b.hp >= 4) ? 6.0 : 4.0;
            int a = 170;

            // 灼热拖尾
            double bx2 = bx - ux * (sz + 18.0), by2 = by - uy * (sz + 18.0);
            ch2agg::lineA(r, bx2, by2, bx - ux * (sz + 2.0), by - uy * (sz + 2.0),
                          ch2agg::RGB(150, 40, 30), a / 4, 1.0);
            ch2agg::lineA(r, lerp2(bx2, bx, 0.55), lerp2(by2, by, 0.55),
                          bx - ux * (sz + 1.0), by - uy * (sz + 1.0),
                          ch2agg::RGB(255, 120, 70), a / 3, 1.0);

            // 不规则血肉碎片
            std::vector<ch2agg::V2> hx = ch2agg::hexCorners(bx, by, sz, (b.hp & 1) == 0);
            int shapeSeed = b.hp * 17 + (int)(b.dx * 53.0) + (int)(b.dy * 29.0);
            for (size_t k = 0; k < hx.size(); ++k) {
                hx[k] += ch2agg::V2(ch2agg::hash01(shapeSeed + (int)k * 3) * 2.4 - 1.2,
                                    ch2agg::hash01(shapeSeed + (int)k * 5 + 7) * 2.4 - 1.2);
            }
            ch2agg::fillV2(r, hx, ch2agg::RGB(96, 20, 20), 150);
            ch2agg::polylineA(r, hx, ch2agg::RGB(226, 74, 62), a, 1.0, true);
            if (sz > 4.5) {
                std::vector<ch2agg::V2> in = ch2agg::hexCorners(bx, by, sz * 0.45, true);
                ch2agg::polylineA(r, in, ch2agg::RGB(255, 150, 90), 130, 1.0, true);
            }
            ch2agg::discA(r, bx, by, sz * 0.24, ch2agg::RGB(255, 240, 210), 220);
        }

        if (state == DYING) drawDyingEffects(r);
    }

    // ==========================================================
    // HP 条
    // ==========================================================
    void drawHPBar(SDL_Renderer* r, const Font& font) const {
        if (state == INACTIVE || state == DYING || defeated) return;
        ArtFX::BlendGuard guard(r);
        // 2026-12-26 UI 统一：与 HUDBase / Ch3 Boss 条同语言的冷终端仪表盘：
        // 墨玻璃切角底板 + 冷钢发丝线 + 绯红生命条 + 冰白名号 + 相位菱形 pip。
        // 位置/宽度/阶段名与血量数值不变，仅重绘外观。
        const int BAR_W = 292, BAR_H = 10;
        const int BAR_X = CENTER_X - BAR_W / 2, BAR_Y = 10;
        bool phase2 = (state == PHASE2 || state == SPLIT);

        ArtFX::techPanel(r, 234, 2, 332, 39, 8, 13, 22, 78, 99, 118, 242);

        // 生命条槽：深墨玻璃 + 钢线；填充 = 克制绯红（二阶段更亮，不做霓虹粉）。
        SDL_SetRenderDrawColor(r, 7, 11, 18, 235);
        SDL_Rect bg = {BAR_X - 1, BAR_Y - 1, BAR_W + 2, BAR_H + 2};
        SDL_RenderFillRect(r, &bg);
        SDL_SetRenderDrawColor(r, 86, 104, 124, 190);
        SDL_Rect border = {BAR_X - 1, BAR_Y - 1, BAR_W + 2, BAR_H + 2};
        SDL_RenderDrawRect(r, &border);

        int fillW = (int)((double)hp / (maxHp > 0 ? maxHp : 1) * BAR_W);
        if (fillW > BAR_W) fillW = BAR_W;
        if (fillW < 0) fillW = 0;
        if (fillW > 0) {
            SDL_SetRenderDrawColor(r, phase2 ? 232 : 204, phase2 ? 74 : 58, phase2 ? 90 : 78, 255);
            SDL_Rect fill = {BAR_X, BAR_Y, fillW, BAR_H};
            SDL_RenderFillRect(r, &fill);
            SDL_SetRenderDrawColor(r, phase2 ? 255 : 240, phase2 ? 152 : 142, phase2 ? 158 : 152, 190);
            SDL_Rect hi = {BAR_X, BAR_Y, fillW, 1};
            SDL_RenderFillRect(r, &hi);
            SDL_SetRenderDrawColor(r, 56, 14, 22, 140);
            for (int i = 1; i < 14; ++i)
                SDL_RenderDrawLine(r, BAR_X + BAR_W * i / 14, BAR_Y + 1,
                                   BAR_X + BAR_W * i / 14, BAR_Y + BAR_H - 1);
        }

        // 名号：冰白；二阶段用克制的绯红白并保留 "// MITOSIS" 语义。
        const char* name = phase2 ? "AGGREGATRIX // MITOSIS" : "AGGREGATRIX";
        int nameLen = (int)strlen(name);
        int namePxW = nameLen * 12;
        int nameX = CENTER_X - namePxW / 2;
        if (nameX < 240) nameX = 240;
        font.drawStringColor(r, name, nameX + 1, 25, 2, 2, 4, 8, 210);
        font.drawStringColor(r, name, nameX, 24, 2,
                             phase2 ? 255 : 232, phase2 ? 190 : 240, phase2 ? 190 : 248, 250);

        // 相位 pip：I / II（当前相位亮起，已过相位暗红）。
        for (int ph = 0; ph < 2; ++ph) {
            bool on = (ph == (phase2 ? 1 : 0));
            bool passed = (ph < (phase2 ? 1 : 0));
            int pr = on ? (phase2 ? 236 : 255) : (passed ? 150 : 56);
            int pg = on ? (phase2 ? 110 : 142) : (passed ? 62 : 68);
            int pb = on ? (phase2 ? 120 : 152) : (passed ? 74 : 84);
            int px = 256 + ph * 11;
            SDL_SetRenderDrawColor(r, (Uint8)pr, (Uint8)pg, (Uint8)pb, (Uint8)(on ? 240 : 150));
            SDL_Rect pip = {px, 14, 5, 5};
            SDL_RenderFillRect(r, &pip);
        }
        // 右端小型冷钢刻度，与左侧 pip 对称（无文字、无装饰小字）。
        for (int k = 0; k < 2; ++k) {
            SDL_SetRenderDrawColor(r, 120, 140, 160, 150);
            SDL_Rect tick = {540 + k * 7, 14, 3, 5};
            SDL_RenderFillRect(r, &tick);
        }
    }

private:
    // ----------------------------------------------------------
    // 预计算主盾单元
    // ----------------------------------------------------------
    void buildShieldCells() {
        const double TILE_R = 16.0;
        shieldCells.clear();
        std::vector<ch2agg::V2> big =
            ch2agg::hexCorners(SHIELD_CX, SHIELD_CY, SHIELD_R, false);

        int N = (int)(SHIELD_R / TILE_R) + 3;
        double s3 = std::sqrt(3.0);
        for (int q = -N; q <= N; ++q) {
            for (int r = -N - 2; r <= N + 2; ++r) {
                // 平顶小六边形网格
                ch2agg::V2 ctr(SHIELD_CX + 1.5 * TILE_R * q,
                               SHIELD_CY + s3 * TILE_R * (r + q * 0.5));
                if (std::fabs(ctr.x - SHIELD_CX) > SHIELD_R + 2.0 * TILE_R) continue;
                if (std::fabs(ctr.y - SHIELD_CY) > SHIELD_R + 2.0 * TILE_R) continue;

                std::vector<ch2agg::V2> tile =
                    ch2agg::hexCorners(ctr.x, ctr.y, TILE_R, true);
                std::vector<ch2agg::V2> clipped = ch2agg::clipConvex(tile, big);
                if (clipped.size() < 3) continue;
                if (ch2agg::polyArea(clipped) < 6.0) continue;

                ch2agg::Cell cell;
                cell.pts = clipped;
                ch2agg::V2 cc(0, 0);
                for (size_t k = 0; k < clipped.size(); ++k) cc += clipped[k];
                cc = cc / (double)clipped.size();
                cell.c = cc;

                int idx = (int)shieldCells.size();
                // 有机抖动描边（确定性，不逐帧变化）
                cell.jit = clipped;
                for (size_t k = 0; k < cell.jit.size(); ++k) {
                    double jx = (ch2agg::hash01(idx * 31 + (int)k * 7 + 1) - 0.5) * 1.4;
                    double jy = (ch2agg::hash01(idx * 37 + (int)k * 5 + 2) - 0.5) * 1.4;
                    cell.jit[k] += ch2agg::V2(jx, jy);
                }

                double lit = ch2agg::clamp01((cc.x - (SHIELD_CX - SHIELD_R)) / (2.0 * SHIELD_R));
                cell.lit = std::pow(lit, 1.2);
                double h = ch2agg::hash01(idx * 13 + 5);
                cell.kind = (h < 0.18) ? 1 : (h > 0.84 ? 2 : 0);
                cell.nucR = TILE_R * (0.16 + 0.14 * h);
                cell.hiA = h * 3.0;
                shieldCells.push_back(cell);
            }
        }
        // 从核心一侧向玩家一侧组装（入场动画会用到这个顺序）
        std::sort(shieldCells.begin(), shieldCells.end(),
                  [](const ch2agg::Cell& a, const ch2agg::Cell& b) { return a.c.x > b.c.x; });
    }

    // ----------------------------------------------------------
    // 阶段切换
    // ----------------------------------------------------------
    void beginPhase1(AudioEngine& audio) {
        state = PHASE1;
        timer = 0;
        pattern = 0; patternTimer = 0; volleyCount = 0;
        swapCooldown = 600; swapAnim = 0;
        bullets.clear();
        makeEscorts(2);
        // A / B 先后 0.5 秒（30 帧）开始扫描
        escorts[0].restTimer = 60;
        escorts[1].restTimer = 90;
        (void)audio;
    }

    void beginSplit(AudioEngine* audio) {
        state = SPLIT;
        timer = 0;
        bullets.clear();
        for (size_t i = 0; i < escorts.size(); ++i) {
            escorts[i].phase = E_IDLE;
            escorts[i].timer = 0;
        }
        if (audio) audio->sndAggregatrixSplit();
    }

    void beginPhase2(AudioEngine& audio) {
        state = PHASE2;
        timer = 0;
        escorts.clear();
        // 四个角：对角为一对（NE/SW、SE/NW）
        static const double ANG[4] = {-42.0, 42.0, 138.0, 222.0};
        for (int i = 0; i < 4; ++i) {
            Escort e;
            e.angle = ANG[i];
            e.phase = E_IDLE;
            e.timer = 0;
            e.shotIndex = i;
            e.restTimer = 30 + i * 45;   // 错开，避免四盾同步
            e.wobble = i * 1.7;
            updateEscortPos(e);
            escorts.push_back(e);
        }
        audio.sndBossEnrage();
    }

    void beginDying(AudioEngine* audio) {
        state = DYING;
        timer = 0;
        deathTimer = 0;
        shakeTimer = 84; shakeX = 0; shakeY = 0;
        bullets.clear();
        for (size_t i = 0; i < escorts.size(); ++i)
            escorts[i].phase = E_IDLE;
        if (audio) {
            audio->sndAggregatrixCollapse();
            audio->sndExplosionBig();
        }
    }

    // ----------------------------------------------------------
    // 游离盾
    // ----------------------------------------------------------
    void makeEscorts(int n) {
        escorts.clear();
        for (int i = 0; i < n; ++i) {
            Escort e;
            e.phase = E_IDLE;
            e.timer = 0;
            e.restTimer = 60;
            e.shotIndex = i;
            e.wobble = i * 1.9;
            e.scanX = 150.0; e.scanY = WIN_HEIGHT / 2.0;
            e.angle = (i == 0) ? -55.0 : 55.0;
            updateEscortPos(e);
            escorts.push_back(e);
        }
    }

    static ch2agg::V2 projectOrbitPoint(double rawX, double rawY) {
        // 游离盾的环绕平面与主盾同一朝向：水平轻微压扁 + 透视缩放。
        double u = (rawX - ORBIT_CX) / ORBIT_R;
        double v = (rawY - ORBIT_CY) / ORBIT_R;
        double s = 1.0 / (1.0 - u * 0.08);
        return ch2agg::V2(ORBIT_CX + u * ORBIT_R * 0.92 * s,
                          ORBIT_CY + v * ORBIT_R * s);
    }
    void updateEscortPos(Escort& e) const {
        double rawX = ORBIT_CX + std::cos(e.angle * ch2agg::D2R) * ORBIT_R;
        double rawY = ORBIT_CY + std::sin(e.angle * ch2agg::D2R) * ORBIT_R * 0.92;
        ch2agg::V2 pp = projectOrbitPoint(rawX, rawY);
        e.x = pp.x; e.y = pp.y;
    }

    // 游离盾的轨道运动：用"角速度积分"而不是绝对时间函数，
    // 这样扫描时可以先慢速漂移、锁定/开火时定格，开火结束后继续走也不会瞬移。
    void moveEscort(Escort& e, int i, double factor) const {
        if (state == PHASE2) {
            // 对角线成对：同对的盾朝同一方向慢慢摆，两对节奏不同
            double vel;
            if (i == 0 || i == 2) vel = 0.105 * std::sin(timer * 0.017);
            else                  vel = -0.105 * std::sin(timer * 0.023 + 1.7);
            e.angle += vel * factor;
        } else {
            // 一阶段：两枚盾镜像对称地来回摆
            double vel = 0.22 * std::sin(timer * 0.012);
            if (i == 0) e.angle += vel * factor;
            else        e.angle -= vel * factor;
        }
        updateEscortPos(e);
    }

    void updateEscorts(Player& pl, double& hpRef, bool& goRef,
                       ParticleManager& pm, AudioEngine& audio, FloatingTextManager& ftMgr) {
        bool ph2 = (state == PHASE2);
        int n = (int)escorts.size();
        (void)n;

        // 一阶段：每隔一段时间快速交换两枚游离盾的位置（相位闪现）
        if (swapAnim == 13 && !ph2 && escorts.size() == 2) {
            double a0 = escorts[0].angle;
            escorts[0].angle = escorts[1].angle;
            escorts[1].angle = a0;
            updateEscortPos(escorts[0]);
            updateEscortPos(escorts[1]);
        }
        if (swapCooldown > 0) swapCooldown--;
        if (!ph2 && swapCooldown <= 0 && swapAnim <= 0) {
            bool allIdle = true;
            for (int i = 0; i < n; ++i)
                if (escorts[i].phase != E_IDLE) allIdle = false;
            if (allIdle) {
                swapAnim = 26;
                swapCooldown = 900 + (int)(ch2agg::hash01(timer * 7 + 3) * 300);
            }
        }

        for (int i = 0; i < n; ++i) {
            Escort& e = escorts[i];
            switch (e.phase) {
            case E_IDLE:
                moveEscort(e, i, 1.0);
                if (e.restTimer > 0) {
                    e.restTimer--;
                    if (e.restTimer <= 0 && swapAnim <= 0) {
                        e.phase = E_SCAN;
                        e.timer = 0;
                        audio.sndAggregatrixScanStart();
                    }
                }
                break;
            case E_SCAN:
                e.timer++;
                moveEscort(e, i, 0.35);   // 瞄准时仍缓慢游走
                e.scanX = pl.getX();
                e.scanY = pl.getY();
                if (e.timer >= SCAN_FRAMES) {
                    e.phase = E_BLINK;
                    e.timer = 0;
                    e.fireX = e.x; e.fireY = e.y;
                    e.aimX = pl.getX(); e.aimY = pl.getY();
                    audio.sndAggregatrixLock();
                }
                break;
            case E_BLINK:
                e.timer++;
                if (e.timer >= BLINK_FRAMES) {
                    e.phase = E_FIRE;
                    e.timer = 0;
                    audio.sndAggregatrixLaser();
                }
                break;
            case E_FIRE: {
                e.timer++;
                if (pl.getInvFrames() <= 0 &&
                    laserHitsPlayer(pl, e.fireX, e.fireY, e.aimX, e.aimY)) {
                    damagePlayer(pl, hpRef, goRef, pm, audio, ftMgr);
                }
                if (e.timer >= FIRE_FRAMES) {
                    e.phase = E_IDLE;
                    e.timer = 0;
                    int interval = ph2
                        ? (300 + (int)(ch2agg::hash01(e.shotIndex * 17 + 11) * 120))
                        : PHASE1_INTERVAL;
                    int rest = interval - (SCAN_FRAMES + BLINK_FRAMES + FIRE_FRAMES);
                    if (rest < 0) rest = 0;
                    e.restTimer = rest;
                    e.shotIndex++;
                }
                break;
            }
            default: break;
            }
        }
    }

    static bool laserHitsPlayer(const Player& pl, double x0, double y0,
                                double x1, double y1) {
        double dx = x1 - x0, dy = y1 - y0;
        double total = std::sqrt(dx * dx + dy * dy);
        int steps = (int)(total / 8.0) + 1;
        if (steps > 160) steps = 160;
        for (int i = 0; i <= steps; ++i) {
            double t = (double)i / (double)steps;
            if (pl.hitByCircle(x0 + dx * t, y0 + dy * t, 5.0)) return true;
        }
        return false;
    }

    void damagePlayer(Player& pl, double& hpRef, bool& goRef,
                      ParticleManager& pm, AudioEngine& audio, FloatingTextManager& ftMgr) {
        hpRef -= 1.0;
        pl.setInvFrames(60);
        pm.spawnExplosion(pl.getX(), pl.getY(), 8);
        audio.sndPlayerHit();
        ftMgr.spawn((float)pl.getX() + 1, (float)(pl.getY() - 19), "HP -1", 0, 0, 0);
        ftMgr.spawn((float)pl.getX(), (float)(pl.getY() - 20), "HP -1", 255, 50, 50);
        if (hpRef <= 0) { goRef = true; hpRef = 0; }
    }

    // ----------------------------------------------------------
    // 主体弹幕
    // ----------------------------------------------------------
    void updateBullets() {
        for (auto& b : bullets) {
            if (!b.active) continue;
            b.x += b.dx; b.y += b.dy;
            if (b.x < -24 || b.x > WIN_WIDTH + 24 || b.y < -24 || b.y > WIN_HEIGHT + 24)
                b.active = false;
        }
        bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
            [](const Ch2EnemyBullet& b) { return !b.active; }), bullets.end());
    }

    void addBullet(double bx, double by, double angle, double speed, int bhp) {
        if ((int)bullets.size() >= 150) return;
        Ch2EnemyBullet b;
        b.x = bx; b.y = by;
        b.dx = std::cos(angle) * speed;
        b.dy = std::sin(angle) * speed;
        b.hp = bhp;
        b.active = true;
        bullets.push_back(b);
    }

    void updatePatterns(Player& pl, AudioEngine& audio) {
        bool ph2 = (state == PHASE2);
        // v1.2.30：一阶段弹幕密度下调 10%，二阶段保持原来的平衡值。
        double density = ph2 ? 0.55 : 0.90;
        int patternLen = 240;
        patternTimer++;

        if (pattern == 0) {
            int every = ph2 ? 58 : 36;
            if (patternTimer % every == 0) fireShieldSpray(density);
        } else if (pattern == 1) {
            int every = ph2 ? 68 : 44;
            if (patternTimer % every == 0) fireAimedVolley(pl, density);
        } else {
            int every = ph2 ? 36 : 24;
            if (patternTimer % every == 0) fireCellBurst(density);
        }

        if (patternTimer >= patternLen) {
            pattern = (pattern + 1) % 3;
            patternTimer = 0;
            if (pattern == 0) audio.sndWardenBurst();
            else if (pattern == 1) audio.sndWardenAim();
            else audio.sndWardenSpiral();
        }
    }

    // 盾面喷发：从盾面随机细胞位置向左喷出
    void fireShieldSpray(double density) {
        int n = (int)((6 + ch2agg::hash01(volleyCount * 7 + 1) * 3.0) * density + 0.5);
        if (n < 2) n = 2;
        int seed = volleyCount * 31 + 3;
        for (int i = 0; i < n; ++i) {
            if (ch2agg::hash01(seed + i * 13 + 1) < 0.16) continue;  // 不规则密度：偶尔缺失
            // 随机选一个盾面单元
            int ci = (int)(ch2agg::hash01(seed + i * 17) * (double)shieldCells.size());
            if (ci < 0) ci = 0;
            if (ci >= (int)shieldCells.size()) ci = (int)shieldCells.size() - 1;
            ch2agg::V2 p = shieldCells[ci].c;
            double a = 180.0 * ch2agg::D2R
                     + (ch2agg::hash01(seed + i * 5) - 0.5) * 76.0 * ch2agg::D2R;
            double sp = 1.35 + ch2agg::hash01(seed + i * 11) * 0.9;
            addBullet(p.x, p.y, a, sp, 3);
        }
        volleyCount++;
    }

    // 瞄准齐射：从核心向玩家发射、带一点散布
    void fireAimedVolley(Player& pl, double density) {
        int n = (int)((2 + ch2agg::hash01(volleyCount * 5 + 7) * 2.0) * density + 0.5);
        if (n < 1) n = 1;
        double base = std::atan2(pl.getY() - CORE_CY, pl.getX() - CORE_CX);
        int seed = volleyCount * 19 + 5;
        for (int i = 0; i < n; ++i) {
            double spread = ((double)i - (n - 1) * 0.5) * 0.13
                          + (ch2agg::hash01(seed + i * 3) - 0.5) * 0.06;
            addBullet(CORE_CX, CORE_CY, base + spread, 2.35 + 0.18 * i, 3);
        }
        if ((int)(ch2agg::hash01(seed) * 4) == 0) {
            // 偶尔混入一颗慢速重弹
            addBullet(CORE_CX, CORE_CY, base, 1.45, 4);
        }
        volleyCount++;
    }

    // 核心环形喷发：不规则角度的扇形弹幕
    void fireCellBurst(double density) {
        int n = (int)((6 + ch2agg::hash01(volleyCount * 3 + 2) * 4.0) * density + 0.5);
        if (n < 3) n = 3;
        double base = 180.0 * ch2agg::D2R
                    + std::sin(patternTimer * 0.05) * 35.0 * ch2agg::D2R;
        int seed = volleyCount * 41 + 9;
        for (int i = 0; i < n; ++i) {
            if (ch2agg::hash01(seed + i * 7) < 0.14) continue;
            double a = base + ((double)i - (n - 1) * 0.5)
                       * (10.0 + 4.0 * ch2agg::hash01(seed + i)) * ch2agg::D2R;
            double sp = 1.5 + ch2agg::hash01(seed + i * 9) * 0.8;
            addBullet(CORE_CX, CORE_CY, a, sp, 3);
        }
        volleyCount++;
    }

    void updateDying(ParticleManager& pm, AudioEngine& audio) {
        deathTimer++;

        // 屏幕震动：前 84 帧最强，核心塌缩时再补一次
        if (shakeTimer > 0) {
            shakeTimer--;
            double amp = 7.5 * ((double)shakeTimer / 84.0);
            shakeX = (int)((ch2agg::hash01(deathTimer * 7 + 1) - 0.5) * 2.0 * amp);
            shakeY = (int)((ch2agg::hash01(deathTimer * 7 + 2) - 0.5) * 2.0 * amp);
            if (shakeTimer % 14 == 0) audio.sndShake();
        }

        // 四枚游离盾依次破裂（二阶段四枚；一阶段时就是两枚）
        for (size_t i = 0; i < escorts.size(); ++i) {
            int burstAt = 24 + (int)i * 22;
            if (deathTimer == burstAt) {
                pm.spawnExplosion(escorts[i].x, escorts[i].y, 30);
                audio.sndExplosionBig();
            }
        }

        // 主盾细胞逐个炸开
        if (deathTimer < 150 && deathTimer % 9 == 0 && !shieldCells.empty()) {
            int ci = (int)(ch2agg::hash01(deathTimer * 13 + 3) *
                           (double)shieldCells.size());
            if (ci < 0) ci = 0;
            if (ci >= (int)shieldCells.size()) ci = (int)shieldCells.size() - 1;
            ch2agg::V2 p = projectShield(shieldCells[ci].c);
            pm.spawnExplosion(p.x, p.y, 7);
            if (deathTimer % 27 == 0) audio.sndExplosionSmall();
        }

        // 核心塌缩：一次大爆炸 + 冲击环；之后余烬
        if (deathTimer == 140) {
            pm.spawnExplosion(CORE_CX, CORE_CY, 70);
            audio.sndExplosionBig();
            shakeTimer = 70;
        }
        if (deathTimer == 172 || deathTimer == 198) {
            pm.spawnExplosion(CORE_CX + (rand() % 46 - 23),
                              CORE_CY + (rand() % 40 - 20), 26);
            audio.sndExplosionBig();
        }

        if (deathTimer >= DEATH_FRAMES) defeated = true;
    }

    // ----------------------------------------------------------
    // 绘制：主盾
    // ----------------------------------------------------------
    void drawMainShield(SDL_Renderer* r, double reveal, double dying) const {
        int total = (int)shieldCells.size();
        int shown = (int)(total * reveal + 0.5);
        if (state == DYING) shown = total;

        for (int i = 0; i < shown; ++i) {
            const ch2agg::Cell& cell = shieldCells[i];
            // 呼吸波：从核心一侧（右）向玩家一侧（左）缓慢流过盾面
            double wave = 0.5 + 0.5 * std::sin(timer * 0.055 + spinAngle * 0.7 - cell.c.x * 0.028 + i * 0.7);
            double breath = 0.5 + 0.5 * std::sin(timer * 0.07 + i * 1.3);
            double lit = cell.lit;
            ch2agg::RGB base = ch2agg::mixc(ch2agg::RGB(38, 10, 14),
                                            ch2agg::RGB(126, 34, 30),
                                            0.22 + 0.62 * lit);
            int fillA = (int)(72 + 50 * lit + 16 * breath + 14 * wave * lit);
            if (state == DYING) fillA = (int)(fillA * (1.0 - dying * 0.75));
            ch2agg::RGB edge = ch2agg::mixc(ch2agg::RGB(140, 36, 32),
                                            ch2agg::RGB(226, 74, 56),
                                            0.28 + 0.62 * lit);
            int edgeA = (int)(128 + 68 * lit + 20 * wave * lit);
            if (state == DYING) edgeA = (int)(edgeA * (1.0 - dying * 0.6));

            std::vector<ch2agg::V2> fillPts = projectShieldPoly(cell.pts);
            std::vector<ch2agg::V2> edgePts = projectShieldPoly(cell.jit);
            ch2agg::V2 cc = projectShield(cell.c);

            // 击败演出：每块细胞按自己的延迟开裂、旋转、向外飞散
            double deathK = 0.0;
            if (state == DYING) {
                double start = 14.0 + ch2agg::hash01(i * 13 + 2) * 88.0;
                deathK = ch2agg::clamp01(((double)deathTimer - start) / 55.0);
            }
            if (deathK > 0.001) {
                ch2agg::V2 dir = ch2agg::norm(ch2agg::V2(cc.x - CORE_CX, cc.y - CORE_CY));
                if (ch2agg::len(dir) < 0.1) dir = ch2agg::V2(0, -1);
                double dist = deathK * deathK * (30.0 + 52.0 * ch2agg::hash01(i * 7 + 5));
                ch2agg::V2 off(dir.x * dist, dir.y * dist - 22.0 * deathK * deathK);
                double rot = (ch2agg::hash01(i * 11 + 3) - 0.5) * 2.6 * deathK;
                double scl = 1.0 + 0.30 * deathK;
                double cs = std::cos(rot), sn = std::sin(rot);
                for (size_t q = 0; q < fillPts.size(); ++q) {
                    double dx = (fillPts[q].x - cc.x) * scl;
                    double dy = (fillPts[q].y - cc.y) * scl;
                    fillPts[q] = ch2agg::V2(cc.x + off.x + dx * cs - dy * sn,
                                            cc.y + off.y + dx * sn + dy * cs);
                }
                for (size_t qmax = 0, q = 0; q < edgePts.size(); ++q) {
                    double dx = (edgePts[q].x - cc.x) * scl;
                    double dy = (edgePts[q].y - cc.y) * scl;
                    edgePts[q] = ch2agg::V2(cc.x + off.x + dx * cs - dy * sn,
                                            cc.y + off.y + dx * sn + dy * cs);
                    (void)qmax;
                }
                cc = ch2agg::V2(cc.x + off.x, cc.y + off.y);
                double m = 1.0 - 0.95 * deathK;
                fillA = (int)(fillA * m);
                edgeA = (int)(edgeA * m);
                if (fillA <= 2 && edgeA <= 2) continue;
            }
            if (fillA > 0) ch2agg::fillV2(r, fillPts, base, fillA);
            ch2agg::polylineA(r, edgePts, edge, edgeA, 1.0, true);
            ch2agg::polylineA(r, edgePts, ch2agg::RGB(255, 140, 92),
                              (int)(edgeA * 0.40 * (0.4 + 0.6 * breath)), 1.0, true);

            double alive = 1.0 - deathK * 0.9;
            if (cell.kind == 1 && alive > 0.05) {
                double rr = cell.nucR * (1.0 + 0.15 * breath);
                ch2agg::glowRings(r, cc.x, cc.y, rr * 4.0,
                                  ch2agg::RGB(255, 140, 86), (int)(95 * alive), 4);
                ch2agg::discA(r, cc.x, cc.y, rr * 1.15,
                              ch2agg::RGB(255, 216, 170), (int)(210 * alive));
            } else if (cell.kind == 2 && alive > 0.05) {
                double a0 = cell.hiA + timer * 0.01;
                ch2agg::ringA(r, cc.x, cc.y, 4.6, ch2agg::RGB(255, 205, 165),
                              (int)(45 * alive), 8, 1.0);
                ch2agg::discA(r, cc.x + std::cos(a0) * 4.6,
                              cc.y + std::sin(a0) * 4.6, 0.9,
                              ch2agg::RGB(255, 228, 190), (int)(80 * alive));
            }
        }

        // 受击闪白：整块盾短促发白，让"打中了"有反馈
        if (flashTimer > 0) {
            double f = (double)flashTimer / 5.0;
            std::vector<ch2agg::V2> big =
                projectShieldPoly(ch2agg::hexCorners(SHIELD_CX, SHIELD_CY, SHIELD_R - 1.0, false));
            ch2agg::fillV2(r, big, ch2agg::RGB(255, 226, 205), (int)(42 * f));
            ch2agg::polylineA(r, projectShieldPoly(
                                  ch2agg::hexCorners(SHIELD_CX, SHIELD_CY, SHIELD_R, false)),
                              ch2agg::RGB(255, 250, 240), (int)(210 * f), 2.0, true);
        }

        // 核心的光透进盾面右侧
        if (reveal > 0.4) {
            double g = (reveal - 0.4) / 0.6;
            ch2agg::V2 bleed = projectShield(
                ch2agg::V2(SHIELD_CX + SHIELD_R * 0.42, SHIELD_CY));
            ch2agg::glowRings(r, bleed.x + 26.0, bleed.y, 94.0,
                              ch2agg::RGB(255, 110, 70), (int)(42 * g), 4);
        }
        // 入场：核心向正在成形的盾面单元发射组装光束
        if (state == ENTERING && shown > 0 && shown < total) {
            for (int k = 0; k < 3; ++k) {
                int ci = shown - 1 - k * 3;
                if (ci < 0) continue;
                const ch2agg::Cell& edgeCell = shieldCells[ci];
                ch2agg::V2 ep = projectShield(edgeCell.c);
                ch2agg::lineA(r, CORE_CX - 16.0, CORE_CY,
                              ep.x, ep.y,
                              ch2agg::RGB(255, 150, 100), 90, 1.0);
                ch2agg::discA(r, ep.x, ep.y, 2.2,
                              ch2agg::RGB(255, 230, 190), 200);
            }
        }
    }

    void drawMainRim(SDL_Renderer* r, double reveal, double dying) const {
        if (reveal < 0.5) return;
        double a = (reveal - 0.5) / 0.5;
        std::vector<ch2agg::V2> mem = projectShieldPoly(ch2agg::wobbleHex(
            SHIELD_CX, SHIELD_CY, SHIELD_R + 2.0, 2.4, timer * 0.06, false));
        int aa = (int)(a * (1.0 - dying * 0.5) * 255);
        if (state == DYING) {
            aa = (int)(aa * (1.0 - ch2agg::clamp01((double)deathTimer / 130.0)));
            if (aa <= 2) return;
        }

        ch2agg::polylineA(r, mem, ch2agg::RGB(82, 16, 20), aa * 62 / 100, 4.5, true);
        ch2agg::polylineA(r, mem, ch2agg::RGB(168, 44, 38), aa * 64 / 100, 2.2, true);
        ch2agg::polylineA(r, mem, ch2agg::RGB(240, 88, 70), aa * 92 / 100, 1.0, true);

        // 外缘绒毛
        for (int i = 0; i < 12; ++i) {
            double ang = i * ch2agg::PI / 6.0 + 0.1;
            double wig = std::sin(timer * 0.09 + i * 1.4) * 0.16;
            ch2agg::V2 baseAbs(SHIELD_CX + std::cos(ang) * (SHIELD_R + 1.0),
                               SHIELD_CY + std::sin(ang) * (SHIELD_R + 1.0));
            double L = 8.0 + 7.0 * ch2agg::hash01(i * 3 + 1);
            ch2agg::V2 tipAbs(baseAbs.x + std::cos(ang + wig) * L,
                              baseAbs.y + std::sin(ang + wig) * L);
            ch2agg::V2 midAbs((baseAbs.x + tipAbs.x) * 0.5 + std::cos(ang + 1.57) * 2.0,
                              (baseAbs.y + tipAbs.y) * 0.5 + std::sin(ang + 1.57) * 2.0);
            ch2agg::V2 base = projectShield(baseAbs);
            ch2agg::V2 mid = projectShield(midAbs);
            ch2agg::V2 tip = projectShield(tipAbs);
            ch2agg::lineA(r, base.x, base.y, mid.x, mid.y,
                          ch2agg::RGB(220, 68, 54), aa * 55 / 100, 1.0);
            ch2agg::lineA(r, mid.x, mid.y, tip.x, tip.y,
                          ch2agg::RGB(220, 68, 54), aa * 40 / 100, 1.0);
            ch2agg::discA(r, tip.x, tip.y, 0.9, ch2agg::RGB(255, 160, 100), aa * 45 / 100);
        }

        // 三道主血管：从核心一侧穿过盾面伸向玩家一侧
        for (int k = 0; k < 3; ++k) {
            double y0 = SHIELD_CY + (k - 1) * 48.0;
            ch2agg::V2 p0(SHIELD_CX + SHIELD_R * 0.92, y0);
            ch2agg::V2 p1(SHIELD_CX + SHIELD_R * 0.1, SHIELD_CY + (k - 1) * 28.0);
            ch2agg::V2 p2(SHIELD_CX - SHIELD_R * 0.85, SHIELD_CY + (k - 1) * 34.0);
            ch2agg::V2 ctl((p0.x + p2.x) * 0.5,
                           (p0.y + p2.y) * 0.5 + 18.0 * std::sin(k * 1.7 + timer * 0.02));
            std::vector<ch2agg::V2> path = projectShieldPoly(ch2agg::bezier3(p0, ctl, p2, 16));
            int pulse = (int)(42 + 26 * (0.5 + 0.5 * std::sin(timer * 0.08 + k * 1.9)));
            ch2agg::polylineA(r, path, ch2agg::RGB(150, 34, 30), pulse, 1.6);
            ch2agg::polylineA(r, path, ch2agg::RGB(255, 130, 84), pulse / 2, 1.0);
            // 血管上的脉搏点
            double t = std::fmod(timer * 0.010 + k * 0.33, 1.0);
            int seg = (int)(t * (path.size() - 1));
            if (seg >= 0 && seg < (int)path.size())
                ch2agg::discA(r, path[seg].x, path[seg].y, 1.5,
                              ch2agg::RGB(255, 230, 190), 150);
        }
    }

    // ----------------------------------------------------------
    // 绘制：核心（小心脏 + 竖瞳）
    // ----------------------------------------------------------
    void drawCore(SDL_Renderer* r, double reveal, double dying) const {
        if (reveal < 0.65) return;
        double g = (reveal - 0.65) / 0.35;
        double beat = 0.5 + 0.5 * std::sin(timer * 0.16);
        double R = CORE_R * (0.94 + 0.10 * beat) * (1.0 - dying * 0.5);
        if (state == DYING) {
            if (deathTimer >= 140) return;   // 核心塌缩后只剩余烬
            double k = ch2agg::clamp01((double)deathTimer / 140.0);
            R = CORE_R * (0.94 + 0.10 * beat) * (1.0 - k * 0.82);
            g = 1.0;
        }
        if (R < 2.0) R = 2.0;

        ch2agg::glowRings(r, CORE_CX, CORE_CY, R * 5.4,
                          ch2agg::RGB(210, 72, 44), (int)(96 * g), 5);
        ch2agg::glowRings(r, CORE_CX, CORE_CY, R * 2.4,
                          ch2agg::RGB(255, 150, 86), (int)(86 * g), 4);
        ch2agg::glowRings(r, CORE_CX, CORE_CY, R * 1.2,
                          ch2agg::RGB(255, 220, 170), (int)(60 * g), 3);

        // 动脉：连向盾面
        for (int k = 0; k < 3; ++k) {
            double yy = (k - 1) * 18.0;
            ch2agg::V2 a(CORE_CX - R * 0.6, CORE_CY + yy * 0.5);
            ch2agg::V2 b = projectShield(
                ch2agg::V2(SHIELD_CX + SHIELD_R * 0.86, SHIELD_CY + yy));
            ch2agg::V2 ctl((a.x + b.x) * 0.5 - 8.0 + k * 5.0, (a.y + b.y) * 0.5);
            std::vector<ch2agg::V2> path = ch2agg::bezier3(a, ctl, b, 10);
            ch2agg::polylineA(r, path, ch2agg::RGB(130, 30, 30), 120, 2.0);
            ch2agg::polylineA(r, path, ch2agg::RGB(220, 72, 52), 90, 1.0);
        }

        // 心脏外壳
        std::vector<ch2agg::V2> shell;
        shell.reserve(14);
        for (int i = 0; i < 14; ++i) {
            double a = 2.0 * ch2agg::PI * i / 14.0;
            double rr = R * (1.22 + 0.10 * std::sin(timer * 0.08 + i * 1.3)
                                 + 0.06 * std::sin(i * 2.2));
            shell.push_back(ch2agg::V2(CORE_CX + std::cos(a) * rr,
                                       CORE_CY + std::sin(a) * rr));
        }
        ch2agg::fillV2(r, shell, ch2agg::RGB(58, 10, 14), (int)(170 * g));
        ch2agg::polylineA(r, shell, ch2agg::RGB(126, 28, 28), (int)(200 * g), 1.0, true);

        // 血管纹
        for (int i = 0; i < 7; ++i) {
            double a = i * 2.0 * ch2agg::PI / 7.0 + 0.3;
            ch2agg::lineA(r, CORE_CX + std::cos(a) * R * 0.4,
                          CORE_CY + std::sin(a) * R * 0.4,
                          CORE_CX + std::cos(a + 0.3) * R * 1.15,
                          CORE_CY + std::sin(a + 0.3) * R * 1.15,
                          ch2agg::RGB(150, 40, 34), (int)(120 * g), 1.0);
        }

        // 竖瞳眼睛（受击时明显发白；击败时一路烧到全白）
        double flash = (flashTimer > 0) ? (double)flashTimer / 5.0 : 0.0;
        if (state == DYING)
            flash = std::max(flash, ch2agg::clamp01((double)deathTimer / 120.0) * 0.9);
        ch2agg::RGB irisCol = ch2agg::mixc(ch2agg::RGB(255, 168, 100),
                                           ch2agg::RGB(255, 250, 240), flash);
        ch2agg::discA(r, CORE_CX, CORE_CY, R * 0.62, irisCol, (int)(210 * g));
        ch2agg::discA(r, CORE_CX, CORE_CY, R * 0.44, ch2agg::RGB(255, 220, 160), (int)(235 * g));
        for (int yy = -(int)(R * 0.52); yy <= (int)(R * 0.52); ++yy) {
            double tt = (double)yy / (R * 0.52);
            int hw = (int)(R * 0.16 * (1.0 - 0.65 * tt * tt));
            ch2agg::lineA(r, CORE_CX - hw, CORE_CY + yy, CORE_CX + hw, CORE_CY + yy,
                          ch2agg::RGB(34, 4, 6), (int)(235 * g), 1.0);
        }
        ch2agg::lineA(r, CORE_CX, CORE_CY - R * 0.50, CORE_CX, CORE_CY + R * 0.50,
                      ch2agg::RGB(255, 230, 190), (int)(90 * g), 1.0);

        // 心跳涟漪
        double rip = std::fmod(timer * 0.9, 34.0);
        if (rip > 0.0) {
            ch2agg::ringA(r, CORE_CX, CORE_CY, R * 1.2 + rip,
                          ch2agg::RGB(255, 120, 80),
                          (int)(70 * (1.0 - rip / 34.0) * g), 24, 1.0);
        }

        // 8 根短触须
        for (int i = 0; i < 8; ++i) {
            double a = i * ch2agg::PI / 4.0 + 0.2;
            double wig = 0.25 * std::sin(timer * 0.1 + i * 1.7);
            ch2agg::V2 base(CORE_CX + std::cos(a) * R * 1.18,
                            CORE_CY + std::sin(a) * R * 1.18);
            ch2agg::V2 tip(base.x + std::cos(a + wig) * R * 0.42,
                           base.y + std::sin(a + wig) * R * 0.42);
            ch2agg::lineA(r, base.x, base.y, tip.x, tip.y,
                          ch2agg::RGB(160, 40, 34), (int)(110 * g), 1.0);
            ch2agg::discA(r, tip.x, tip.y, 0.8,
                          ch2agg::RGB(255, 138, 82), (int)(120 * g));
        }
    }

    // ----------------------------------------------------------
    // 绘制：游离盾
    // ----------------------------------------------------------
    double escortRadius() const {
        return (state == PHASE2) ? ESCORT_R2 : ESCORT_R1;
    }

    void drawEscorts(SDL_Renderer* r, double reveal) const {
        // 入场：两枚从右侧飞入
        if (state == ENTERING) {
            double t = ch2agg::clamp01((double)timer / (double)ENTER_FRAMES);
            double ease = t * t * (3.0 - 2.0 * t);
            for (int i = 0; i < 2; ++i) {
                double ang = (i == 0) ? -55.0 : 55.0;
                double rawX = ORBIT_CX + std::cos(ang * ch2agg::D2R) * ORBIT_R;
                double rawY = ORBIT_CY + std::sin(ang * ch2agg::D2R) * ORBIT_R * 0.92;
                ch2agg::V2 target = projectOrbitPoint(rawX, rawY);
                double sx = 860.0 + i * 40.0, sy = target.y;
                ch2agg::V2 pos(sx + (target.x - sx) * ease, sy + (target.y - sy) * ease);
                drawOneEscort(r, pos, i, E_IDLE, 0, 1.0);
            }
            return;
        }

        if (state == DYING) {
            for (size_t i = 0; i < escorts.size(); ++i) {
                int burstAt = 24 + (int)i * 22;
                if ((int)deathTimer >= burstAt) continue;   // 已炸毁
                ch2agg::V2 p(escorts[i].x, escorts[i].y);
                double pre = ch2agg::clamp01(((double)deathTimer - (burstAt - 16)) / 16.0);
                drawOneEscort(r, p, (int)i, escorts[i].phase, escorts[i].timer, 1.0);
                if (pre > 0.05) {
                    ch2agg::ringA(r, p.x, p.y, 34.0 - pre * 10.0,
                                  ch2agg::RGB(255, 220, 180), (int)(80 + 120 * pre), 28, 1.0);
                    ch2agg::discA(r, p.x, p.y, 2.0 + pre * 2.0,
                                  ch2agg::RGB(255, 240, 220), (int)(160 * pre));
                }
            }
            return;
        }

        for (size_t i = 0; i < escorts.size(); ++i) {
            const Escort& e = escorts[i];
            ch2agg::V2 p(e.x, e.y);
            double fade = 1.0;
            if (swapAnim > 0 && state == PHASE1) {
                // 迅速交换位置：相位闪现（中间短暂变淡）
                double k = 1.0 - std::fabs((double)swapAnim / 26.0 * 2.0 - 1.0);
                fade = 1.0 - 0.75 * k;
            }
            drawOneEscort(r, p, (int)i, e.phase, e.timer, fade);
        }
    }

    void drawOneEscort(SDL_Renderer* r, ch2agg::V2 E, int idx, int phase, int phaseTimer,
                       double fade) const {
        double er = escortRadius();
        double bob = 2.0 * std::sin(timer * 0.085 + idx * 1.9);
        E.y += bob;

        int fa = (int)(255 * fade);

        // 脐带尾迹
        ch2agg::V2 tail(E.x + er * 1.3, E.y + 6.0 * std::sin(timer * 0.1 + idx));
        ch2agg::lineA(r, E.x + er * 0.6, E.y, tail.x, tail.y,
                      ch2agg::RGB(150, 36, 30), fa * 28 / 255, 1.0);
        ch2agg::lineA(r, E.x + er * 0.8, E.y, tail.x, tail.y,
                      ch2agg::RGB(240, 100, 70), fa * 16 / 255, 1.0);

        // 7 格细胞膜（局部形状按透视压扁）
        static const double OFF[7][2] = {
            {0.0, 0.0},
            {1.5, 0.866}, {1.5, -0.866}, {0.0, 1.732}, {0.0, -1.732},
            {-1.5, 0.866}, {-1.5, -0.866}
        };
        double t = er * 0.34;
        for (int c = 0; c < 7; ++c) {
            double cx = E.x + OFF[c][0] * t;
            double cy = E.y + OFF[c][1] * t;
            std::vector<ch2agg::V2> cell = projectEscortPoly(
                ch2agg::hexCorners(cx, cy, t, true), E, er);
            double lit = (c == 0) ? 0.5 : 0.7;
            ch2agg::fillV2(r, cell,
                           ch2agg::mixc(ch2agg::RGB(40, 8, 12), ch2agg::RGB(104, 26, 26), lit),
                           fa * 48 / 255);
            ch2agg::polylineA(r, cell, ch2agg::RGB(150, 40, 34), fa * 45 / 255, 1.0, true);
        }

        // 膜外框 + 绒毛
        std::vector<ch2agg::V2> mem = projectEscortPoly(ch2agg::wobbleHex(
            E.x, E.y, er, 1.2, idx * 1.7 + timer * 0.07, false), E, er);
        ch2agg::polylineA(r, mem, ch2agg::RGB(70, 14, 16), fa * 55 / 255, 3.0, true);
        ch2agg::polylineA(r, mem, ch2agg::RGB(150, 38, 34), fa * 60 / 255, 1.6, true);
        ch2agg::polylineA(r, mem, ch2agg::RGB(226, 74, 62), fa * 85 / 255, 1.0, true);
        for (int i = 0; i < 6; ++i) {
            double ang = i * ch2agg::PI / 3.0 + idx * 0.8;
            double wig = 0.2 * std::sin(timer * 0.12 + i + idx);
            ch2agg::V2 bAbs(E.x + std::cos(ang) * er, E.y + std::sin(ang) * er);
            double L = 4.0 + 4.0 * ch2agg::hash01(i * 3 + idx);
            ch2agg::V2 tpAbs(bAbs.x + std::cos(ang + wig) * L,
                             bAbs.y + std::sin(ang + wig) * L);
            ch2agg::V2 b = projectEscortPoint(bAbs, E, er);
            ch2agg::V2 tp = projectEscortPoint(tpAbs, E, er);
            ch2agg::lineA(r, b.x, b.y, tp.x, tp.y,
                          ch2agg::RGB(220, 68, 54), fa * 40 / 255, 1.0);
        }

        // 中央眼睛（跟随玩家方向的竖瞳）
        double lookX = -er * 0.10;
        double lookY = 0.0;
        if (phase == E_SCAN || phase == E_BLINK || phase == E_FIRE) lookY = 0.0;
        ch2agg::V2 eye(E.x + lookX, E.y + lookY);
        double eyeR = er * 0.30;
        ch2agg::glowRings(r, eye.x, eye.y, er * 0.66, ch2agg::RGB(255, 130, 84),
                          fa * 30 / 255, 3);
        ch2agg::RGB iris = (phase == E_FIRE) ? ch2agg::RGB(255, 246, 228)
                       : (phase == E_BLINK ? ch2agg::RGB(255, 210, 160)
                                           : ch2agg::RGB(255, 150, 90));
        ch2agg::discA(r, eye.x, eye.y, eyeR, iris, fa * 230 / 255);
        ch2agg::discA(r, eye.x, eye.y, eyeR * 0.72, ch2agg::RGB(255, 220, 160), fa * 235 / 255);
        for (int yy = -(int)eyeR; yy <= (int)eyeR; ++yy) {
            double tt = (double)yy / (double)eyeR;
            int hw = (int)(eyeR * 0.20 * (1.0 - 0.6 * tt * tt) + 0.3);
            ch2agg::lineA(r, eye.x - hw, eye.y + yy, eye.x + hw, eye.y + yy,
                          ch2agg::RGB(36, 4, 6), fa * 240 / 255, 1.0);
        }

        // 充能 / 瞄准环
        if (phase == E_SCAN || phase == E_BLINK) {
            double charge = (phase == E_SCAN) ? (double)phaseTimer / SCAN_FRAMES
                                              : 1.0 + phaseTimer / (double)BLINK_FRAMES;
            charge = ch2agg::clampd(charge, 0.0, 2.0);
            double rr = er * (1.72 - 0.30 * ch2agg::clamp01(charge));
            int segs = 8;
            for (int i = 0; i < segs; ++i) {
                if (i % 2 && phase == E_SCAN) continue;
                double a0 = 2.0 * ch2agg::PI * i / segs + timer * 0.04;
                double a1 = a0 + 2.0 * ch2agg::PI / segs * 0.7;
                ch2agg::V2 p0(E.x + std::cos(a0) * rr, E.y + std::sin(a0) * rr);
                ch2agg::V2 p1(E.x + std::cos(a1) * rr, E.y + std::sin(a1) * rr);
                ch2agg::lineA(r, p0.x, p0.y, p1.x, p1.y,
                              ch2agg::RGB(255, 150, 110),
                              (int)(90 + 60 * ch2agg::clamp01(charge)), 1.0);
            }
        }
    }

    // ----------------------------------------------------------
    // 绘制：扫描线 / 锁定 / 激光
    // ----------------------------------------------------------
    void drawEscortSight(SDL_Renderer* r, const Escort& e, int idx) const {
        if (e.phase == E_SCAN) {
            // 浅浅的红色细线跟随玩家（scanX/scanY 由 update 每帧写入）
            double tx = e.scanX, ty = e.scanY;
            ch2agg::lineA(r, e.x, e.y, tx, ty,
                          ch2agg::RGB(255, 86, 78), 48, 1.0);
            ch2agg::lineA(r, e.x, e.y, tx, ty,
                          ch2agg::RGB(255, 40, 50), 24, 2.0);
            double tt = std::fmod(timer * 0.02 + idx * 0.3, 1.0);
            ch2agg::discA(r, e.x + (tx - e.x) * tt,
                          e.y + (ty - e.y) * tt, 1.3,
                          ch2agg::RGB(255, 120, 110), 120);
        } else if (e.phase == E_BLINK) {
            double k = (double)e.timer / BLINK_FRAMES;
            int period = (int)(14.0 - 10.0 * k);
            if (period < 3) period = 3;
            bool on = ((e.timer / period) % 2) == 0;
            if (!on) return;
            ch2agg::RGB c = ch2agg::mixc(ch2agg::RGB(255, 86, 78),
                                         ch2agg::RGB(255, 246, 228), k);
            ch2agg::lineA(r, e.fireX, e.fireY, e.aimX, e.aimY, c, 120 + (int)(100 * k), 1.0);
            ch2agg::lineA(r, e.fireX, e.fireY, e.aimX, e.aimY, c, 60, 3.0);
            // 锁定点四角括号收缩
            double rr = 26.0 - 14.0 * k;
            double s = rr;
            ch2agg::lineA(r, e.aimX - s, e.aimY - s, e.aimX - s + 7, e.aimY - s, c, 180, 1.0);
            ch2agg::lineA(r, e.aimX - s, e.aimY - s, e.aimX - s, e.aimY - s + 7, c, 180, 1.0);
            ch2agg::lineA(r, e.aimX + s, e.aimY - s, e.aimX + s - 7, e.aimY - s, c, 180, 1.0);
            ch2agg::lineA(r, e.aimX + s, e.aimY - s, e.aimX + s, e.aimY - s + 7, c, 180, 1.0);
            ch2agg::lineA(r, e.aimX - s, e.aimY + s, e.aimX - s + 7, e.aimY + s, c, 180, 1.0);
            ch2agg::lineA(r, e.aimX - s, e.aimY + s, e.aimX - s, e.aimY + s - 7, c, 180, 1.0);
            ch2agg::lineA(r, e.aimX + s, e.aimY + s, e.aimX + s - 7, e.aimY + s, c, 180, 1.0);
            ch2agg::lineA(r, e.aimX + s, e.aimY + s, e.aimX + s, e.aimY + s - 7, c, 180, 1.0);
        }
    }

    void drawLaserBeams(SDL_Renderer* r) const {
        if (state != PHASE1 && state != PHASE2) return;
        for (size_t i = 0; i < escorts.size(); ++i) {
            const Escort& e = escorts[i];
            if (e.phase != E_FIRE) continue;
            double flick = 0.82 + 0.18 * std::sin(timer * 1.9 + i * 2.0);
            double x0 = e.fireX, y0 = e.fireY, x1 = e.aimX, y1 = e.aimY;
            // 体积光
            ch2agg::lineA(r, x0, y0, x1, y1, ch2agg::RGB(150, 30, 24), (int)(16 * flick), 17.0);
            ch2agg::lineA(r, x0, y0, x1, y1, ch2agg::RGB(214, 58, 38), (int)(26 * flick), 10.0);
            ch2agg::lineA(r, x0, y0, x1, y1, ch2agg::RGB(255, 116, 62), (int)(58 * flick), 5.0);
            ch2agg::lineA(r, x0, y0, x1, y1, ch2agg::RGB(255, 200, 148), (int)(130 * flick), 2.4);
            ch2agg::lineA(r, x0, y0, x1, y1, ch2agg::RGB(255, 246, 228), 240, 1.1);

            // 枪口
            ch2agg::glowRings(r, x0, y0, 22.0, ch2agg::RGB(255, 130, 80), 70, 3);
            ch2agg::discA(r, x0, y0, 3.2, ch2agg::RGB(255, 246, 228), 250);

            // 命中点
            double grow = std::fmod(timer * 2.2 + i * 7.0, 24.0);
            ch2agg::glowRings(r, x1, y1, 24.0, ch2agg::RGB(255, 150, 90),
                              (int)(((1.0 - grow / 24.0)) * 120), 4);
            ArtFX::starGlint(r, (int)x1, (int)y1, 4, 255, 240, 210, 220);
            for (int k = 0; k < 8; ++k) {
                double a = k * (2.0 * ch2agg::PI / 8.0) + 0.3;
                double l = 8.0 + ch2agg::hash01(k + timer / 5) * 12.0;
                ch2agg::lineA(r, x1 + std::cos(a) * 4.0, y1 + std::sin(a) * 4.0,
                              x1 + std::cos(a) * l, y1 + std::sin(a) * l,
                              ch2agg::RGB(255, 200, 150), 170, 1.0);
            }
            ch2agg::ringA(r, x1, y1, 7.0 + grow, ch2agg::RGB(255, 160, 100),
                          (int)(80 * (1.0 - grow / 24.0)), 22, 1.0);
        }
    }

    // ----------------------------------------------------------
    // 绘制：击败演出（爆闪 / 游离盾爆裂 / 核心塌缩冲击环 / 压暗）
    // ----------------------------------------------------------
    void drawDyingEffects(SDL_Renderer* r) const {
        // 全屏爆闪
        double flash = 0.0;
        if (deathTimer >= 128 && deathTimer < 172) {
            double k = (double)(deathTimer - 128) / 44.0;
            flash = std::sin(k * ch2agg::PI);
        }
        if (flash > 0.01) {
            int fa = (int)(150 * flash);
            if (fxReduceFlash) fa = (int)(fa * 35 / 100);   // 无障碍：整屏爆闪压到 35%（保留节拍）
            SDL_SetRenderDrawColor(r, 255, 226, 200,
                                   (Uint8)ch2agg::clampi(fa, 0, 255));
            SDL_Rect fr = {0, 0, WIN_WIDTH, WIN_HEIGHT};
            SDL_RenderFillRect(r, &fr);
        }
        // 游离盾逐枚爆裂
        for (size_t i = 0; i < escorts.size(); ++i) {
            int dt = deathTimer - (24 + (int)i * 22);
            if (dt < 0 || dt > 20) continue;
            double k = dt / 20.0;
            ch2agg::ringA(r, escorts[i].x, escorts[i].y, 8.0 + dt * 2.4,
                          ch2agg::RGB(255, 220, 180), (int)(210 * (1.0 - k)), 30, 1.0);
            ArtFX::starGlint(r, (int)escorts[i].x, (int)escorts[i].y, 4,
                             255, 240, 210, (int)(230 * (1.0 - k)));
            ch2agg::discA(r, escorts[i].x, escorts[i].y, 4.0 + dt * 0.6,
                          ch2agg::RGB(255, 240, 220), (int)(120 * (1.0 - k)));
        }
        // 核心塌缩冲击环
        if (deathTimer >= 140) {
            int dt = deathTimer - 140;
            for (int k = 0; k < 3; ++k) {
                double rr = 14.0 + dt * (3.2 + k * 1.5);
                int a = (int)(150.0 * (1.0 - dt / 110.0) / (k + 1));
                if (a > 0) {
                    ch2agg::ringA(r, CORE_CX, CORE_CY, rr,
                                  ch2agg::RGB(255, 140, 100), a, 42, 1.0);
                    ch2agg::ringA(r, CORE_CX, CORE_CY, rr * 0.72,
                                  ch2agg::RGB(255, 230, 200), a / 2, 36, 1.0);
                }
            }
            ArtFX::starGlint(r, CORE_CX, CORE_CY, 6, 255, 244, 224, 220);
        }
        // 收尾压暗，衔接结局旁白
        if (deathTimer > 190) {
            int a = (deathTimer - 190) * 2;
            if (a > 72) a = 72;
            SDL_SetRenderDrawColor(r, 2, 2, 4, (Uint8)a);
            SDL_Rect fr = {0, 0, WIN_WIDTH, WIN_HEIGHT};
            SDL_RenderFillRect(r, &fr);
        }
    }

    // ----------------------------------------------------------
    // 绘制：二阶段分裂瞬间
    // ----------------------------------------------------------
    void drawSplitEffect(SDL_Renderer* r) const {
        double k = ch2agg::clamp01((double)timer / (double)SPLIT_FRAMES);
        double flash = std::sin(k * ch2agg::PI);
        ch2agg::glowRings(r, SHIELD_CX, SHIELD_CY, 190.0,
                          ch2agg::RGB(255, 120, 70), (int)(60 * flash), 5);
        for (size_t i = 0; i < escorts.size(); ++i) {
            ch2agg::V2 a = ch2agg::V2(escorts[i].x, escorts[i].y);
            // 分裂轴
            ch2agg::lineA(r, a.x - 46.0, a.y, a.x + 46.0, a.y,
                          ch2agg::RGB(255, 246, 228), (int)(200 * flash), 2.4);
            // 两枚正在成形的子盾（细胞分裂的"两个新核"）
            double sep = 12.0 + 34.0 * k;
            for (int s = -1; s <= 1; s += 2) {
                ch2agg::V2 child(a.x + s * sep, a.y + 6.0 * std::sin(k * 3.0 + i + s));
                std::vector<ch2agg::V2> childHex =
                    ch2agg::wobbleHex(child.x, child.y, ESCORT_R2 * (0.7 + 0.5 * k),
                                      1.4, i * 1.7 + timer * 0.1, false);
                ch2agg::polylineA(r, childHex, ch2agg::RGB(255, 120, 80),
                                  (int)(200 * flash), 1.4, true);
                ch2agg::lineA(r, child.x - 6, child.y, child.x + 6, child.y,
                              ch2agg::RGB(255, 230, 200), (int)(180 * flash), 1.0);
                ch2agg::lineA(r, child.x, child.y - 6, child.x, child.y + 6,
                              ch2agg::RGB(255, 230, 200), (int)(180 * flash), 1.0);
            }
            ch2agg::ringA(r, a.x, a.y, 22.0 + k * 48.0, ch2agg::RGB(255, 160, 100),
                          (int)(150 * (1.0 - k)), 26, 1.0);
            ArtFX::starGlint(r, (int)a.x, (int)a.y, 4, 255, 250, 230, (int)(220 * flash));
            for (int s2 = 0; s2 < 10; ++s2) {
                double a0 = s2 * (2.0 * ch2agg::PI / 10.0) + i;
                double d = 12.0 + 34.0 * k + ch2agg::hash01(s2 * 7 + (int)i) * 16.0;
                ch2agg::discA(r, a.x + std::cos(a0) * d, a.y + std::sin(a0) * d,
                              1.0 + ch2agg::hash01(s2 * 3 + (int)i) * 1.4,
                              ch2agg::RGB(255, 170, 110), (int)(170 * (1.0 - k)));
            }
        }
    }

    static double lerp2(double a, double b, double t) { return a + (b - a) * t; }
};

// ---- 常量定义 ----
const double Ch2AggregatrixBoss::SHIELD_CX = 590.0;
const double Ch2AggregatrixBoss::SHIELD_CY = 295.0;
const double Ch2AggregatrixBoss::SHIELD_R = 112.0;
const double Ch2AggregatrixBoss::CORE_CX = 720.0;
const double Ch2AggregatrixBoss::CORE_CY = 295.0;
const double Ch2AggregatrixBoss::CORE_R = 20.0;
const double Ch2AggregatrixBoss::ORBIT_CX = 655.0;
const double Ch2AggregatrixBoss::ORBIT_CY = 295.0;
const double Ch2AggregatrixBoss::ORBIT_R = 140.0;   // 保证 +-18° 摆动后仍在 800x600 内
const double Ch2AggregatrixBoss::ESCORT_R1 = 32.0;
const double Ch2AggregatrixBoss::ESCORT_R2 = 22.0;
