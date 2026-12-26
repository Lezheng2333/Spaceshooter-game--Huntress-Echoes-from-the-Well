#pragma once

// ============================================================================
// ch3_crystal.h — 1B「玻璃桥」双水晶充能 / 心脏水晶分裂让路（Ch3CrystalPuzzle）
//
//   1B 新机关（2026-12 改版，见 docs/镜宫修改意见.txt）：
//     · 左右各一枚正二十面体「水晶20」（Crystal-20），暗淡；基础弹（Space）命中
//       一次 +1 能量，每枚需 20 发充满；充满后完全发光并锁定（再打无效）。
//     · 中央桥面一枚正八面体「心脏水晶」（水晶8 / Crystal-8），初始暗淡并挡路；
//       两枚水晶20 各有能量管线汇入水晶8 底座。
//     · 每次命中水晶20 → 发射一颗光子（沿管线 14f 飞向水晶8）；抵达后水晶8
//       的充盈 +1（charge），管线按 charge 逐渐充盈绿光。
//     · 攻击中断（idle > 42f）或改打另一枚水晶20 → 被冷落的那枚快速暗淡
//       （24f），能量光子沿管线退回；该枚进度清零，必须从 0 重新打满 20 发。
//       已充满（FULL）的水晶20 不会衰减。
//     · 两枚水晶20 都打满且光子全部抵达（charge=20/20）→ 心脏水晶获得足够能量：
//       · 底座到北门的能量管线开始充能（72f），充满后点亮并解锁 1B 北门（pair 2）；
//       · 水晶8 开始缓慢旋转（8 段三次贝塞尔缓动，时快时慢）；
//       · 玩家进入范围1（R=150）→ 快速旋转；进入范围2（R=88）→ 分裂成 8 个
//         三棱锥向 8 个方向散开让路；离开范围2 → 重新聚合恢复快速旋转；
//         离开范围1 → 回到缓慢贝塞尔旋转。上下通过廊桥完全对称（按距离判定）。
//
//   职责：纯状态机 + 可存档字段 + 碰撞 / 命中查询；音效与开门由 Ch3GlassPalace 处理。
// ============================================================================

#include "ch3_types.h"

namespace ch3 {

// ---- 几何 / 数值 -------------------------------------------------------------
static const int CRYSTAL20_COUNT = 2;
static const double CRYSTAL20_X[CRYSTAL20_COUNT] = { 140.0, 660.0 };
static const double CRYSTAL20_Y = 460.0;
static const double CRYSTAL20_HIT_RADIUS = 25.0;    // 子弹命中半径（比视觉略宽，手感友好）
static const double CRYSTAL20_SOLID_RADIUS = 20.0;  // 玩家碰撞半径

static const double CRYSTAL8_X = 400.0;
static const double CRYSTAL8_Y = 320.0;
static const double CRYSTAL8_HIT_RADIUS = 30.0;
static const double CRYSTAL8_SOLID_RADIUS = 26.0;

static const int CRYSTAL20_MAX_HITS = 20;
static const int CRYSTAL_PHOTON_LIFE = 14;          // 光子从水晶20 飞到水晶8 的帧数
static const int CRYSTAL_IDLE_GRACE = 42;            // 停火多少帧后开始回收（0.7s）
static const int CRYSTAL_DRAIN_FRAMES = 24;          // 快速暗淡 / 光子退回（0.4s）
static const int CRYSTAL_DOOR_FILL_FRAMES = 72;      // 水晶8 → 北门 能量管线充能（1.2s）
static const int CRYSTAL_SPLIT_FRAMES = 22;          // 8 个三棱锥散开
static const int CRYSTAL_RECOMBINE_FRAMES = 26;      // 8 个三棱锥聚合
static const double CRYSTAL_RANGE1 = 150.0;          // 范围1：开始快速旋转
static const double CRYSTAL_RANGE2 = 88.0;           // 范围2：分裂让路
static const int CRYSTAL_MAX_PHOTONS = 20;

// 旋转：慢速 = 8 段 / 每段 60f（480f 一圈），每段三次贝塞尔时快时慢；
//       快速 = 96f 一圈（匀速）；分裂 / 聚合期间按快速旋转。
static const int CRYSTAL_SLOW_SEG_FRAMES = 60;
static const int CRYSTAL_SLOW_SEGMENTS = 8;
static const int CRYSTAL_FAST_CYCLE_FRAMES = 96;

// 水晶20 节点状态
enum CrystalNodeState {
    CRYSTAL_NODE_IDLE = 0,
    CRYSTAL_NODE_CHARGING = 1,
    CRYSTAL_NODE_FULL = 2,
    CRYSTAL_NODE_DRAIN = 3
};

// 水晶8 旋转模式（美术 / 逻辑共用）
enum CrystalSpinMode {
    CRYSTAL_SPIN_SLOW = 0,
    CRYSTAL_SPIN_FAST = 1,
    CRYSTAL_SPIN_SPLIT = 2
};

// 事件位（hitCrystal / update 返回；音效与自动存档由逻辑层处理）
enum CrystalEvent {
    CRYSTAL_EV_NONE = 0,
    CRYSTAL_EV_HIT = 1 << 0,          // 命中未满的水晶20（+1）
    CRYSTAL_EV_FULL = 1 << 1,         // 本次命中把水晶20 打满 20/20
    CRYSTAL_EV_LOCKED = 1 << 2,       // 命中已满水晶20：无效
    CRYSTAL_EV_DRAIN_START = 1 << 3,  // 某枚水晶20 开始暗淡 / 回收
    CRYSTAL_EV_DRAIN_END = 1 << 4,    // 暗淡完成（回到 0/20）
    CRYSTAL_EV_ARRIVE = 1 << 5,       // 光子抵达水晶8（charge +1）
    CRYSTAL_EV_HEART_FULL = 1 << 6,   // 两枚水晶20 充满并送达 → 水晶8 觉醒
    CRYSTAL_EV_DOOR_LIT = 1 << 7,     // 北门能量管线充满：门点亮 / 解锁
    CRYSTAL_EV_SPIN_UP = 1 << 8,      // 进入范围1：开始快速旋转
    CRYSTAL_EV_SPLIT = 1 << 9,        // 进入范围2：分裂成 8 个三棱锥
    CRYSTAL_EV_RECOMBINE = 1 << 10    // 离开范围2：重新聚合
};

// ---- 单个水晶20 的运行状态 ---------------------------------------------------
struct Ch3CrystalNode {
    int hits;          // 0..20：已命中次数（决定水晶20 亮度；打满 = FULL）
    int state;         // CrystalNodeState
    int idleTimer;     // CHARGING 时距上次命中的帧数
    int drainTimer;    // DRAIN 进度 0..CRYSTAL_DRAIN_FRAMES
    double drainFrom;  // 开始 DRAIN 时的 charge
    double charge;     // 0..20：已抵达水晶8 的能量（管线充盈 / 水晶8 进度）
    int lastHitFlash;  // 命中闪光计时（纯视觉，可存档）
    int fullFlash;     // 打满 / 锁定提示闪光（纯视觉）

    Ch3CrystalNode()
        : hits(0), state(CRYSTAL_NODE_IDLE), idleTimer(0), drainTimer(0),
          drainFrom(0), charge(0), lastHitFlash(0), fullFlash(0) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(hits); ar.ioNum(state); ar.ioNum(idleTimer); ar.ioNum(drainTimer);
        ar.ioNum(drainFrom); ar.ioNum(charge); ar.ioNum(lastHitFlash); ar.ioNum(fullFlash);
    }

    bool isFull() const { return hits >= CRYSTAL20_MAX_HITS || state == CRYSTAL_NODE_FULL; }
    double fill01() const { return clamp01(charge / (double)CRYSTAL20_MAX_HITS); }
    double hitFill01() const { return clamp01((double)hits / (double)CRYSTAL20_MAX_HITS); }
};

// ---- 能量光子（沿管线 0/1：水晶20 ↔ 水晶8） ----------------------------------
struct Ch3CrystalPhoton {
    int active;
    int pipe;     // 0 = 左水晶20 ↔ 水晶8；1 = 右水晶20 ↔ 水晶8
    int dir;      // +1 = 水晶20 → 水晶8（充能）；-1 = 水晶8 → 水晶20（回收）
    int age;      // 0..life；<0 = 尚未出发（错峰延迟）
    int life;     // 总飞行帧数

    Ch3CrystalPhoton() : active(0), pipe(0), dir(1), age(0), life(CRYSTAL_PHOTON_LIFE) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(active); ar.ioNum(pipe); ar.ioNum(dir); ar.ioNum(age); ar.ioNum(life);
    }

    double progress01() const {
        if (life <= 0) return 1.0;
        return clamp01((double)age / (double)life);
    }
};

// ---- 心脏水晶（水晶8）状态 ---------------------------------------------------
struct Ch3CrystalHeart {
    int full;            // 1 = 两枚水晶20 充满且能量全部送达
    int spinMode;        // CrystalSpinMode（0 慢 / 1 快 / 2 分裂）
    double spin;         // 累计旋转角（弧度，连续）
    int spinClock;       // 慢速贝塞尔 / 快速旋转的相位计时
    double split;        // 0..1：8 个三棱锥散开程度
    int splitTarget;     // 1 = 玩家在范围2 内（目标分裂）
    double doorEnergy;   // 0..1：水晶8 底座 → 北门 的管线充能
    int doorLit;         // 1 = 北门已点亮 / 解锁

    Ch3CrystalHeart()
        : full(0), spinMode(CRYSTAL_SPIN_SLOW), spin(0), spinClock(0),
          split(0), splitTarget(0), doorEnergy(0), doorLit(0) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(full); ar.ioNum(spinMode); ar.ioNum(spin); ar.ioNum(spinClock);
        ar.ioNum(split); ar.ioNum(splitTarget); ar.ioNum(doorEnergy); ar.ioNum(doorLit);
    }
};

// ---- 三次贝塞尔缓动（与 CSS cubic-bezier(0.72, 0, 0.28, 1) 同形） -------------
//   用于水晶8 慢速旋转：每 45° 一段，段内慢→快→慢，整圈时快时慢。
inline double crystalBezierEase(double u, double x1 = 0.72, double y1 = 0.0,
                                double x2 = 0.28, double y2 = 1.0) {
    u = clamp01(u);
    // 先由 x(t)=u 反解参数 t（二分；确定性、无迭代分歧）
    double lo = 0.0, hi = 1.0, t = u;
    for (int i = 0; i < 22; ++i) {
        t = (lo + hi) * 0.5;
        double uu = 1.0 - t;
        double x = 3.0 * uu * uu * t * x1 + 3.0 * uu * t * t * x2 + t * t * t;
        if (x < u) lo = t; else hi = t;
    }
    double uu = 1.0 - t;
    return 3.0 * uu * uu * t * y1 + 3.0 * uu * t * t * y2 + t * t * t;
}

// 单个慢速旋转帧的角度增量（每段 60f / 8 段一圈；段内 Bezier）
inline double crystalSlowSpinStep(int clock) {
    if (clock < 0) clock = 0;
    int segFrames = CRYSTAL_SLOW_SEG_FRAMES;
    int f = clock % segFrames;
    double u0 = (double)f / (double)segFrames;
    double u1 = (double)(f + 1) / (double)segFrames;
    double d = crystalBezierEase(u1) - crystalBezierEase(u0);
    return 2.0 * PI * d / (double)CRYSTAL_SLOW_SEGMENTS;
}

inline double crystalFastSpinStep() {
    return 2.0 * PI / (double)CRYSTAL_FAST_CYCLE_FRAMES;
}

// ---- 1B 双水晶谜题总状态 ------------------------------------------------------
class Ch3CrystalPuzzle {
public:
    Ch3CrystalNode nodes[CRYSTAL20_COUNT];
    Ch3CrystalPhoton photons[CRYSTAL_MAX_PHOTONS];
    Ch3CrystalHeart heart;

    // 非存档瞬时信息（命中反馈用）
    int lastHitWhich;
    int lastHitCount;
    int lastHitResult;    // 0 = 普通命中 / 1 = 打满 / 2 = 已满无效
    int lastArriveWhich;

    Ch3CrystalPuzzle() : lastHitWhich(-1), lastHitCount(0), lastHitResult(0), lastArriveWhich(-1) {
        reset();
    }

    void reset() {
        for (int i = 0; i < CRYSTAL20_COUNT; ++i) nodes[i] = Ch3CrystalNode();
        for (int i = 0; i < CRYSTAL_MAX_PHOTONS; ++i) photons[i] = Ch3CrystalPhoton();
        heart = Ch3CrystalHeart();
        lastHitWhich = -1; lastHitCount = 0; lastHitResult = 0; lastArriveWhich = -1;
    }

    template <class Ar> void visit(Ar& ar) {
        for (int i = 0; i < CRYSTAL20_COUNT; ++i) ar.ioObj(nodes[i]);
        for (int i = 0; i < CRYSTAL_MAX_PHOTONS; ++i) ar.ioObj(photons[i]);
        ar.ioObj(heart);
        lastHitWhich = -1; lastHitCount = 0; lastHitResult = 0; lastArriveWhich = -1;
    }

    // ---- 查询 ----------------------------------------------------------------
    double heartFill01() const {
        return clamp01((nodes[0].fill01() + nodes[1].fill01()) * 0.5);
    }
    int totalHits() const { return nodes[0].hits + nodes[1].hits; }
    int totalChargedHits() const {
        return (int)(nodes[0].charge + 0.5) + (int)(nodes[1].charge + 0.5);
    }

    // 心脏水晶是否挡路：未充满时永远挡；充满后只有在未分裂 / 未散开时挡
    bool crystal8Solid() const {
        if (heart.full && (heart.splitTarget || heart.split > 0.12)) return false;
        return true;
    }

    bool crystal20Blocks(double px, double py, double r) const {
        for (int i = 0; i < CRYSTAL20_COUNT; ++i) {
            double dx = px - CRYSTAL20_X[i], dy = py - CRYSTAL20_Y;
            if (dx * dx + dy * dy < (r + CRYSTAL20_SOLID_RADIUS) * (r + CRYSTAL20_SOLID_RADIUS)) return true;
        }
        return false;
    }
    bool crystal8Blocks(double px, double py, double r) const {
        if (!crystal8Solid()) return false;
        double dx = px - CRYSTAL8_X, dy = py - CRYSTAL8_Y;
        return dx * dx + dy * dy < (r + CRYSTAL8_SOLID_RADIUS) * (r + CRYSTAL8_SOLID_RADIUS);
    }
    bool crystal8Overlap(double px, double py, double r) const {
        double dx = px - CRYSTAL8_X, dy = py - CRYSTAL8_Y;
        return dx * dx + dy * dy < (r + CRYSTAL8_SOLID_RADIUS) * (r + CRYSTAL8_SOLID_RADIUS);
    }

    // 子弹命中检测（基础弹）：返回 0/1/2 = 水晶20 编号，-1 = 无
    int bulletHitCrystal20(double bx, double by) const {
        for (int i = 0; i < CRYSTAL20_COUNT; ++i) {
            double dx = bx - CRYSTAL20_X[i], dy = by - CRYSTAL20_Y;
            if (dx * dx + dy * dy <= CRYSTAL20_HIT_RADIUS * CRYSTAL20_HIT_RADIUS) return i;
        }
        return -1;
    }
    // 子弹命中水晶8：分裂 / 散开期间不挡子弹（让玩家能打到另一侧），其余情况吸收
    bool bulletHitCrystal8(double bx, double by) const {
        if (heart.full && (heart.splitTarget || heart.split > 0.12)) return false;
        double dx = bx - CRYSTAL8_X, dy = by - CRYSTAL8_Y;
        return dx * dx + dy * dy <= CRYSTAL8_HIT_RADIUS * CRYSTAL8_HIT_RADIUS;
    }

    // ---- 光子辅助 ------------------------------------------------------------
    void spawnPhoton(int pipe, int dir, int ageDelay, int life) {
        for (int i = 0; i < CRYSTAL_MAX_PHOTONS; ++i) {
            if (photons[i].active) continue;
            photons[i].active = 1; photons[i].pipe = pipe; photons[i].dir = dir;
            photons[i].age = -ageDelay; photons[i].life = life;
            return;
        }
    }
    void clearPipePhotons(int pipe, int dir = 0) {
        for (int i = 0; i < CRYSTAL_MAX_PHOTONS; ++i) {
            if (!photons[i].active) continue;
            if (photons[i].pipe == pipe && (dir == 0 || photons[i].dir == dir)) photons[i].active = 0;
        }
    }

    // ---- 开始回收 ------------------------------------------------------------
    // 返回事件位（CRYSTAL_EV_DRAIN_START）。
    int startDrain(int which, bool emitEvent = true) {
        if (which < 0 || which >= CRYSTAL20_COUNT) return 0;
        Ch3CrystalNode& n = nodes[which];
        if (n.state != CRYSTAL_NODE_CHARGING) return 0;
        n.state = CRYSTAL_NODE_DRAIN;
        n.drainTimer = 0;
        n.drainFrom = n.charge;
        n.hits = 0;
        n.idleTimer = 0;
        clearPipePhotons(which, +1);     // 取消还没抵达水晶8 的光子
        // 能量光子从水晶8 快速退回水晶20：错峰 0..14f
        int cnt = (int)std::ceil(n.drainFrom - 0.001);
        if (cnt < 1 && n.drainFrom > 0.01) cnt = 1;
        if (cnt > 8) cnt = 8;
        for (int k = 0; k < cnt; ++k) spawnPhoton(which, -1, k * 2, 10);
        return emitEvent ? CRYSTAL_EV_DRAIN_START : 0;
    }

    void finishDrainImmediate(int which) {
        Ch3CrystalNode& n = nodes[which];
        n.state = CRYSTAL_NODE_IDLE;
        n.drainTimer = 0; n.drainFrom = 0; n.charge = 0; n.hits = 0; n.idleTimer = 0;
        clearPipePhotons(which, 0);
    }

    // ---- 命中水晶20（由 updatePlayerBullets 调用） ----------------------------
    // 返回本次命中产生的事件位；lastHitWhich / lastHitCount / lastHitResult 供音效使用。
    int hitCrystal(int which) {
        if (which < 0 || which >= CRYSTAL20_COUNT) return 0;
        int ev = 0;
        // 改打另一枚：正在充能的那枚被冷落 → 立即开始回收
        int other = 1 - which;
        if (nodes[other].state == CRYSTAL_NODE_CHARGING) {
            ev |= startDrain(other, true);
        }
        Ch3CrystalNode& n = nodes[which];
        lastHitWhich = which;
        lastHitCount = n.hits;
        lastHitResult = 0;
        // 已满：锁定，再打无效
        if (n.state == CRYSTAL_NODE_FULL || n.hits >= CRYSTAL20_MAX_HITS) {
            n.fullFlash = 14;
            lastHitResult = 2;
            return ev | CRYSTAL_EV_LOCKED;
        }
        // 回收过程中再次命中：立刻清空旧进度，从这一发重新开始
        if (n.state == CRYSTAL_NODE_DRAIN) finishDrainImmediate(which);
        n.hits++;
        n.idleTimer = 0;
        n.lastHitFlash = 8;
        n.state = (n.hits >= CRYSTAL20_MAX_HITS) ? CRYSTAL_NODE_FULL : CRYSTAL_NODE_CHARGING;
        spawnPhoton(which, +1, 0, CRYSTAL_PHOTON_LIFE);
        ev |= CRYSTAL_EV_HIT;
        lastHitCount = n.hits;
        if (n.hits >= CRYSTAL20_MAX_HITS) {
            ev |= CRYSTAL_EV_FULL;
            n.fullFlash = 26;
            lastHitResult = 1;
        }
        return ev;
    }

    // 命中水晶8（未满 / 旋转中）：子弹被吸收，不充能；逻辑据此播放无效提示
    bool absorbCrystal8Bullet() {
        if (heart.full) return false;
        return true;
    }

    // ---- 每帧更新 ------------------------------------------------------------
    // enabled = 当前在 1B 房间（否则只维持原状；离房时逻辑会调用 onLeaveRoom）
    int update(double px, double py, bool enabled) {
        int ev = 0;
        if (!enabled) return 0;

        // ---- 节点计时：停火回收 / 回收推进 -----------------------------------
        for (int i = 0; i < CRYSTAL20_COUNT; ++i) {
            Ch3CrystalNode& n = nodes[i];
            if (n.lastHitFlash > 0) n.lastHitFlash--;
            if (n.fullFlash > 0) n.fullFlash--;
            if (n.state == CRYSTAL_NODE_CHARGING) {
                n.idleTimer++;
                if (n.idleTimer >= CRYSTAL_IDLE_GRACE) {
                    ev |= startDrain(i, true);
                }
            } else if (n.state == CRYSTAL_NODE_DRAIN) {
                n.drainTimer++;
                double t = clamp01((double)n.drainTimer / (double)CRYSTAL_DRAIN_FRAMES);
                double s = t * t * (3.0 - 2.0 * t);
                n.charge = n.drainFrom * (1.0 - s);
                if (n.drainTimer >= CRYSTAL_DRAIN_FRAMES) {
                    n.charge = 0; n.state = CRYSTAL_NODE_IDLE; n.drainTimer = 0; n.drainFrom = 0;
                    ev |= CRYSTAL_EV_DRAIN_END;
                }
            }
        }

        // ---- 光子推进：抵达水晶8 → charge +1 --------------------------------
        for (int i = 0; i < CRYSTAL_MAX_PHOTONS; ++i) {
            Ch3CrystalPhoton& p = photons[i];
            if (!p.active) continue;
            if (p.age < 0) { p.age++; continue; }
            p.age++;
            if (p.age < p.life) continue;
            p.active = 0;
            if (p.dir > 0) {
                Ch3CrystalNode& n = nodes[p.pipe];
                // 只有仍在充能 / 已满且未开始回收的节点接收能量
                if (n.state == CRYSTAL_NODE_CHARGING || n.state == CRYSTAL_NODE_FULL) {
                    if (n.charge < (double)CRYSTAL20_MAX_HITS) n.charge += 1.0;
                    if (n.charge > (double)CRYSTAL20_MAX_HITS) n.charge = (double)CRYSTAL20_MAX_HITS;
                    lastArriveWhich = p.pipe;
                    ev |= CRYSTAL_EV_ARRIVE;
                }
            }
        }

        // ---- 水晶8 觉醒：两枚充满 + 光子全部送达 -----------------------------
        if (!heart.full &&
            nodes[0].hits >= CRYSTAL20_MAX_HITS && nodes[1].hits >= CRYSTAL20_MAX_HITS &&
            nodes[0].charge >= (double)CRYSTAL20_MAX_HITS - 0.001 &&
            nodes[1].charge >= (double)CRYSTAL20_MAX_HITS - 0.001) {
            heart.full = 1;
            heart.spinMode = CRYSTAL_SPIN_SLOW;
            heart.spin = 0.0;
            heart.spinClock = 0;
            heart.split = 0.0;
            heart.splitTarget = 0;
            heart.doorEnergy = 0.0;
            heart.doorLit = 0;
            ev |= CRYSTAL_EV_HEART_FULL;
        }

        if (heart.full) {
            // ---- 底座 → 北门 的能量管线 --------------------------------------
            if (heart.doorEnergy < 1.0) {
                heart.doorEnergy += 1.0 / (double)CRYSTAL_DOOR_FILL_FRAMES;
                if (heart.doorEnergy >= 1.0) {
                    heart.doorEnergy = 1.0;
                    if (!heart.doorLit) { heart.doorLit = 1; ev |= CRYSTAL_EV_DOOR_LIT; }
                }
            }

            // ---- 范围1 / 范围2：快转 / 分裂让路 ------------------------------
            double dx = px - CRYSTAL8_X, dy = py - CRYSTAL8_Y;
            double d2 = dx * dx + dy * dy;
            bool inR2 = d2 < CRYSTAL_RANGE2 * CRYSTAL_RANGE2;
            bool inR1 = d2 < CRYSTAL_RANGE1 * CRYSTAL_RANGE1;
            int oldSpin = heart.spinMode;
            int newSpin = inR2 ? CRYSTAL_SPIN_SPLIT : (inR1 ? CRYSTAL_SPIN_FAST : CRYSTAL_SPIN_SLOW);

            if (inR2 && !heart.splitTarget) {
                heart.splitTarget = 1;
                ev |= CRYSTAL_EV_SPLIT;
            } else if (!inR2 && heart.splitTarget) {
                heart.splitTarget = 0;
                ev |= CRYSTAL_EV_RECOMBINE;
            }
            if (heart.splitTarget) {
                heart.split = std::min(1.0, heart.split + 1.0 / (double)CRYSTAL_SPLIT_FRAMES);
            } else {
                heart.split = std::max(0.0, heart.split - 1.0 / (double)CRYSTAL_RECOMBINE_FRAMES);
            }
            if (newSpin == CRYSTAL_SPIN_FAST && oldSpin == CRYSTAL_SPIN_SLOW) ev |= CRYSTAL_EV_SPIN_UP;
            heart.spinMode = newSpin;

            // ---- 旋转：慢速 Bezier / 快速匀速 / 分裂聚合期间快速 ----------------
            if (newSpin == CRYSTAL_SPIN_SLOW && heart.split <= 0.02) {
                heart.spin += crystalSlowSpinStep(heart.spinClock);
                heart.spinClock++;
            } else {
                heart.spin += crystalFastSpinStep();
                if (heart.spinClock < 0) heart.spinClock = 0;
            }
            if (heart.spin > 2.0 * PI * 4.0) heart.spin -= 2.0 * PI * 4.0;   // 防止长期累积过大
        }
        return ev;
    }

    // ---- 进出房间：部分充能的进度不保留（快速变暗） --------------------------
    // 进入 / 离开 1B 时调用：已打满的水晶20 与心脏水晶状态保留，半途而废的清零。
    void resetPartials() {
        for (int i = 0; i < CRYSTAL20_COUNT; ++i) {
            Ch3CrystalNode& n = nodes[i];
            if (n.state == CRYSTAL_NODE_FULL || n.hits >= CRYSTAL20_MAX_HITS) {
                // 已满：保留 hits / charge / 状态；只清视觉计时
                n.lastHitFlash = 0; n.fullFlash = 0;
                continue;
            }
            n.hits = 0; n.state = CRYSTAL_NODE_IDLE; n.idleTimer = 0;
            n.drainTimer = 0; n.drainFrom = 0; n.charge = 0;
            n.lastHitFlash = 0; n.fullFlash = 0;
            clearPipePhotons(i, 0);
        }
        // 心脏水晶：若尚未觉醒，回到初始；若已觉醒，保留 full / doorEnergy / doorLit，
        // 只把分裂 / 快转重置为待机慢转。
        if (!heart.full) {
            heart.spinMode = CRYSTAL_SPIN_SLOW;
            heart.spin = 0.0; heart.spinClock = 0;
            heart.split = 0.0; heart.splitTarget = 0;
        } else {
            heart.split = 0.0; heart.splitTarget = 0;
            heart.spinMode = CRYSTAL_SPIN_SLOW;
            heart.spinClock = 0;
        }
        lastHitWhich = -1; lastHitCount = 0; lastHitResult = 0; lastArriveWhich = -1;
    }

    void onEnterRoom() { resetPartials(); }
    void onLeaveRoom() { resetPartials(); }
};

} // namespace ch3
