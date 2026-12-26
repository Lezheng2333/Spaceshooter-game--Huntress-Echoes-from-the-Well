#pragma once

// ============================================================================
// ch3_mirror.h — Chapter 3「镜宫」共享镜子系统（Ch3Mirror / Ch3MirrorSystem）
//
//   本章会反复使用「镜子」这一母题：
//     · MIRROR_MODE_WALL  : 墙镜 / 立镜 — 玩家靠近时镜面浮现 Bryssa 的倒影
//                           （1B 上方左右两面上墙镜；其它房间可继续注册）
//     · MIRROR_MODE_EVENT : 剧情镜 — 1A 中央巨镜：靠近按 Shift 触发演出
//                           （倒影彩色→黑影 5s → 红眼 → 猛击/辐射裂纹 →
//                            黑影遁入镜深处 → 能量管线点亮北门）
//
//   职责划分：
//     · Ch3Mirror        单个镜子的几何、状态机、计时、可存档字段、只读查询
//     · Ch3MirrorSystem  本章全部镜子的集合 + 统一 update / visit
//     · 逻辑层（Ch3GlassPalace）负责：玩家自动后退、音效、开门、自动存档
//     · 美术层（ch3_scenes_1a1b.h）只读 Scene::mirrors 绘制镜面 / 倒影 / 裂纹
//
//   纯状态机，不直接播放音频、不直接改 openLocks；确定性、可存档。
// ============================================================================

#include "ch3_types.h"

namespace ch3 {

// ---- 镜子模式 / 状态 / 事件 -------------------------------------------------
enum MirrorMode {
    MIRROR_MODE_WALL = 0,    // 只做靠近倒影
    MIRROR_MODE_EVENT = 1    // 1A 巨镜剧情镜
};

enum MirrorState {
    MIRROR_IDLE = 0,
    MIRROR_APPROACH = 1,     // 自动退到观看距离（30f）
    MIRROR_DARKEN = 2,       // 倒影彩色 → 黑色（300f = 5.0s）
    MIRROR_EYES = 3,         // 黑影睁眼（40f）
    MIRROR_PUNCH = 4,        // 猛击玻璃 / 辐射裂纹（44f）
    MIRROR_SHADOW = 5,       // 黑影遁入镜深处（84f）
    MIRROR_ENERGY = 6,       // 能量管线从镜子充到北门（84f）
    MIRROR_DONE = 7          // 完成；裂纹与点亮后的门保留
};

enum MirrorEvent {
    MIRROR_EV_NONE = 0,
    MIRROR_EV_START = 1 << 0,    // 按下 Shift / 演出开始
    MIRROR_EV_EYES = 1 << 1,     // 红眼睁开
    MIRROR_EV_PUNCH = 1 << 2,    // 黑影猛击 / 玻璃开裂
    MIRROR_EV_SHADOW = 1 << 3,   // 黑影开始遁入镜深处
    MIRROR_EV_ENERGY = 1 << 4,   // 能量开始沿管线冲向北门
    MIRROR_EV_DONE = 1 << 5      // 能量抵达北门：门被点亮 / 解锁
};

// ---- 时间轴（60fps 帧数） ---------------------------------------------------
static const int MIRROR_APPROACH_FRAMES = 30;
static const int MIRROR_DARKEN_FRAMES = 300;   // 5.0 秒：彩色倒影 → 黑影
static const int MIRROR_EYES_FRAMES = 40;
static const int MIRROR_PUNCH_FRAMES = 44;
static const int MIRROR_SHADOW_FRAMES = 84;
static const int MIRROR_ENERGY_FRAMES = 84;
static const int MIRROR_TOTAL_FRAMES = MIRROR_APPROACH_FRAMES + MIRROR_DARKEN_FRAMES +
                                        MIRROR_EYES_FRAMES + MIRROR_PUNCH_FRAMES +
                                        MIRROR_SHADOW_FRAMES + MIRROR_ENERGY_FRAMES;

// ---- 1A 巨镜几何常数（逻辑 / 美术 / 碰撞共用） -------------------------------
static const double MIRROR_1A_X = 400.0;
static const double MIRROR_1A_Y = 238.0;
static const double MIRROR_1A_W = 288.0;
static const double MIRROR_1A_H = 200.0;
static const double MIRROR_1A_INTERACT_Y = 380.0;
static const double MIRROR_1A_INTERACT_RADIUS = 96.0;
static const double MIRROR_1A_VIEW_Y = 430.0;    // 演出观看位：正对巨镜

// 1A 巨镜需要挡住的碰撞矩形（镜框底座；四边留出绕行空间）
static const double MIRROR_1A_SOLID_X = 262.0;
static const double MIRROR_1A_SOLID_Y = 146.0;
static const double MIRROR_1A_SOLID_W = 276.0;
static const double MIRROR_1A_SOLID_H = 184.0;

// 1B 上方两面墙镜（与 ch3_rooms.h 的 PROP_MIRROR_PANEL 对齐）
static const double MIRROR_1B_LEFT_X = 170.0;
static const double MIRROR_1B_LEFT_Y = 160.0;
static const double MIRROR_1B_LEFT_W = 80.0;
static const double MIRROR_1B_LEFT_H = 100.0;
static const double MIRROR_1B_RIGHT_X = 630.0;
static const double MIRROR_1B_RIGHT_Y = 160.0;
static const double MIRROR_1B_RIGHT_W = 80.0;
static const double MIRROR_1B_RIGHT_H = 100.0;

// 靠近倒影 / 互动的距离参数
static const double MIRROR_REFLECT_FALLOFF = 118.0;   // 墙镜：距离衰减（px）
static const double MIRROR_REFLECT_RADIUS = 38.0;     // 墙镜：满强度半径
static const double MIRROR_EVENT_REFLECT_RADIUS = 30.0;
static const double MIRROR_EVENT_REFLECT_FALLOFF = 112.0;

// 单个镜子：几何固定 + 运行时可存档状态
class Ch3Mirror {
public:
    // ---- 固定配置（不存档；由 Ch3MirrorSystem::reset 配置） ----
    int id;
    int mode;
    int room;             // 所属房间（R_1A / R_1B）
    double x, y, w, h;    // 镜面中心与尺寸
    double viewX, viewY;  // EVENT 模式：自动后退观看位
    double interactRadius;

    // ---- 运行时可存档状态 ----
    int state;
    int timer;            // 当前状态内部计时（帧）
    int totalTimer;       // 演出总计时（帧）
    double near;          // 0..1 靠近度（墙镜倒影强度 / 巨镜待机倒影）
    double reflect;       // 0..1 当前倒影强度（向美术提供的合成值）
    double darken;        // 0..1 倒影彩色→黑色进度
    double eyes;          // 0..1 红眼睁开程度
    double punch;         // 0..1 猛击动作进度
    double shadow;        // 0..1 黑影遁入镜深处的进度
    double crack;         // 0..1 辐射裂纹展开进度
    double energy;        // 0..1 能量管线填充进度（镜子 → 北门）
    int done;             // 1 = 演出完成
    int doorLit;          // 1 = 门已被能量点亮

    // 非存档瞬时事件
    int events;

    Ch3Mirror()
        : id(0), mode(MIRROR_MODE_WALL), room(R_1A), x(0), y(0), w(0), h(0),
          viewX(0), viewY(0), interactRadius(0), state(MIRROR_IDLE), timer(0), totalTimer(0),
          near(0), reflect(0), darken(0), eyes(0), punch(0), shadow(0), crack(0), energy(0),
          done(0), doorLit(0), events(0) {}

    void configure(int cid, int cmode, int croom, double cx, double cy, double cw, double ch,
                   double cviewX, double cviewY, double cradius) {
        id = cid; mode = cmode; room = croom;
        x = cx; y = cy; w = cw; h = ch;
        viewX = cviewX; viewY = cviewY; interactRadius = cradius;
        resetRuntime();
    }

    void resetRuntime() {
        state = MIRROR_IDLE; timer = 0; totalTimer = 0;
        near = 0; reflect = 0; darken = 0; eyes = 0; punch = 0; shadow = 0; crack = 0;
        energy = 0; done = 0; doorLit = 0; events = 0;
    }

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(state); ar.ioNum(timer); ar.ioNum(totalTimer);
        ar.ioNum(near); ar.ioNum(reflect); ar.ioNum(darken); ar.ioNum(eyes);
        ar.ioNum(punch); ar.ioNum(shadow); ar.ioNum(crack); ar.ioNum(energy);
        ar.ioNum(done); ar.ioNum(doorLit);
        events = 0;
    }

    // ---- 几何 / 查询 ---------------------------------------------------------
    double bottom() const { return y + h * 0.5; }
    double top() const { return y - h * 0.5; }
    double left() const { return x - w * 0.5; }
    double right() const { return x + w * 0.5; }
    double interactX() const { return x; }
    double interactY() const { return mode == MIRROR_MODE_EVENT ? (bottom() + 42.0) : y; }

    bool isCinematic() const { return state >= MIRROR_APPROACH && state <= MIRROR_ENERGY; }
    bool isIdle() const { return state == MIRROR_IDLE; }
    bool isDone() const { return state == MIRROR_DONE || done != 0; }

    // 玩家是否处在可互动范围（EVENT 模式：镜子正前方）
    bool inInteractRange(double px, double py) const {
        if (mode != MIRROR_MODE_EVENT || state != MIRROR_IDLE) return false;
        double dx = px - interactX(), dy = py - interactY();
        return dx * dx + dy * dy <= interactRadius * interactRadius;
    }

    // 观看位距离（供自动后退）
    double viewDistance(double px, double py) const {
        double dx = px - viewX, dy = py - viewY;
        return std::sqrt(dx * dx + dy * dy);
    }

    // EVENT 模式：面向镜子的前置矩形范围（用于提示；py 必须在镜面南侧）
    bool inFrontZone(double px, double py) const {
        if (mode != MIRROR_MODE_EVENT) return false;
        if (py < bottom() - 16.0) return false;
        return px >= left() - 28.0 && px <= right() + 28.0 &&
               py <= viewY + 96.0;
    }

    // ---- 每帧更新 ------------------------------------------------------------
    // 返回值：本帧事件位（MIRROR_EV_*）；accumulate 到 events 便于统一消费。
    int update(double px, double py, bool shiftEdge, bool allowEvent, int curRoom) {
        events = 0;
        if (curRoom != room) {
            // 不在所属房间：倒影熄灭；EVENT 演出若在进行中仍继续推进（由逻辑冻结玩家）
            if (mode == MIRROR_MODE_WALL) { near = 0; reflect = 0; }
            if (!(mode == MIRROR_MODE_EVENT && isCinematic())) return 0;
        }

        if (mode == MIRROR_MODE_WALL) {
            double dx = px - x, dy = py - y;
            double dist = std::sqrt(dx * dx + dy * dy);
            double target = 1.0 - (dist - MIRROR_REFLECT_RADIUS) / MIRROR_REFLECT_FALLOFF;
            if (target < 0.0) target = 0.0;
            if (target > 1.0) target = 1.0;
            // 平滑靠近 / 离开
            near += (target - near) * 0.18;
            if (near < 0.002) near = 0.0;
            reflect = near;
            return 0;
        }

        // ---- EVENT 巨镜：待机倒影强度 -----------------------------------------
        if (state == MIRROR_IDLE || state == MIRROR_DONE) {
            double dx = px - interactX(), dy = py - interactY();
            double dist = std::sqrt(dx * dx + dy * dy);
            double target = 0.0;
            if (curRoom == room && inFrontZone(px, py)) {
                target = 1.0 - (dist - MIRROR_EVENT_REFLECT_RADIUS) / MIRROR_EVENT_REFLECT_FALLOFF;
                target = clamp01(target);
            }
            near += (target - near) * 0.20;
            if (near < 0.002) near = 0.0;
            // 完成后只留很淡的残影（裂纹玻璃）
            reflect = (state == MIRROR_DONE) ? near * 0.30 : near;
        }

        if (state == MIRROR_IDLE) {
            if (allowEvent && shiftEdge && curRoom == room && inInteractRange(px, py)) {
                state = MIRROR_APPROACH;
                timer = 0; totalTimer = 0;
                near = 1.0; reflect = 1.0;
                events |= MIRROR_EV_START;
            }
            return events;
        }

        if (state == MIRROR_APPROACH) {
            totalTimer++;
            timer++;
            near = 1.0; reflect = 1.0;
            if (timer >= MIRROR_APPROACH_FRAMES) {
                state = MIRROR_DARKEN; timer = 0;
            }
            return events;
        }
        if (state == MIRROR_DARKEN) {
            totalTimer++;
            timer++;
            darken = clamp01((double)timer / (double)MIRROR_DARKEN_FRAMES);
            reflect = 1.0;
            if (timer >= MIRROR_DARKEN_FRAMES) {
                darken = 1.0; state = MIRROR_EYES; timer = 0;
                events |= MIRROR_EV_EYES;
            }
            return events;
        }
        if (state == MIRROR_EYES) {
            totalTimer++;
            timer++;
            eyes = clamp01((double)timer / 12.0);
            if (timer >= MIRROR_EYES_FRAMES) {
                eyes = 1.0; state = MIRROR_PUNCH; timer = 0;
            }
            return events;
        }
        if (state == MIRROR_PUNCH) {
            totalTimer++;
            timer++;
            punch = clamp01((double)timer / (double)MIRROR_PUNCH_FRAMES);
            // 前半段蓄力，12f 命中；命中后裂纹在 24f 内放射展开
            if (timer <= 12) crack = 0.0;
            else crack = clamp01((double)(timer - 12) / 24.0);
            if (timer == 12) events |= MIRROR_EV_PUNCH;   // 命中瞬间：音效 / 震屏 / 裂纹同步
            if (timer >= MIRROR_PUNCH_FRAMES) {
                punch = 1.0; crack = 1.0; state = MIRROR_SHADOW; timer = 0;
                events |= MIRROR_EV_SHADOW;
            }
            return events;
        }
        if (state == MIRROR_SHADOW) {
            totalTimer++;
            timer++;
            shadow = clamp01((double)timer / (double)MIRROR_SHADOW_FRAMES);
            crack = 1.0;
            if (timer >= MIRROR_SHADOW_FRAMES) {
                shadow = 1.0; state = MIRROR_ENERGY; timer = 0;
                events |= MIRROR_EV_ENERGY;
            }
            return events;
        }
        if (state == MIRROR_ENERGY) {
            totalTimer++;
            timer++;
            energy = clamp01((double)timer / (double)MIRROR_ENERGY_FRAMES);
            crack = 1.0; shadow = 1.0;
            if (timer >= MIRROR_ENERGY_FRAMES) {
                energy = 1.0; state = MIRROR_DONE; timer = 0; totalTimer = MIRROR_TOTAL_FRAMES;
                done = 1; doorLit = 1;
                events |= MIRROR_EV_DONE;
            }
            return events;
        }
        // MIRROR_DONE
        crack = 1.0; shadow = 1.0; energy = 1.0; darken = 1.0; eyes = 1.0; punch = 1.0;
        return events;
    }

    // 观看位自动后退用的进度（0..1）；只对 EVENT 演出有效
    double approachProgress() const {
        if (mode != MIRROR_MODE_EVENT) return 0.0;
        if (state == MIRROR_APPROACH) return clamp01((double)timer / (double)MIRROR_APPROACH_FRAMES);
        if (state >= MIRROR_DARKEN) return 1.0;
        return 0.0;
    }
};

// 本章镜子集合：1A 巨镜 + 1B 左右墙镜（可继续注册新墙镜）。
class Ch3MirrorSystem {
public:
    static const int MAX_MIRRORS = 6;
    Ch3Mirror mirrors[MAX_MIRRORS];
    int count;

    Ch3MirrorSystem() : count(0) { reset(); }

    void reset() {
        count = 0;
        // 1A 中央巨镜（EVENT）
        if (count < MAX_MIRRORS) {
            mirrors[count].configure(count, MIRROR_MODE_EVENT, R_1A,
                                     MIRROR_1A_X, MIRROR_1A_Y, MIRROR_1A_W, MIRROR_1A_H,
                                     MIRROR_1A_X, MIRROR_1A_VIEW_Y, MIRROR_1A_INTERACT_RADIUS);
            count++;
        }
        // 1B 上方左右两面墙镜（WALL；玩家靠近浮现倒影）
        if (count < MAX_MIRRORS) {
            mirrors[count].configure(count, MIRROR_MODE_WALL, R_1B,
                                     MIRROR_1B_LEFT_X, MIRROR_1B_LEFT_Y, MIRROR_1B_LEFT_W, MIRROR_1B_LEFT_H,
                                     0, 0, 0);
            count++;
        }
        if (count < MAX_MIRRORS) {
            mirrors[count].configure(count, MIRROR_MODE_WALL, R_1B,
                                     MIRROR_1B_RIGHT_X, MIRROR_1B_RIGHT_Y, MIRROR_1B_RIGHT_W, MIRROR_1B_RIGHT_H,
                                     0, 0, 0);
            count++;
        }
    }

    template <class Ar> void visit(Ar& ar) {
        for (int i = 0; i < count; ++i) ar.ioObj(mirrors[i]);
    }

    Ch3Mirror* eventMirror() {
        for (int i = 0; i < count; ++i) if (mirrors[i].mode == MIRROR_MODE_EVENT) return &mirrors[i];
        return nullptr;
    }
    const Ch3Mirror* eventMirror() const {
        for (int i = 0; i < count; ++i) if (mirrors[i].mode == MIRROR_MODE_EVENT) return &mirrors[i];
        return nullptr;
    }

    // 返回本帧所有镜子的合并事件位（MIRROR_EV_*）
    int update(double px, double py, bool shiftEdge, bool allowEvent, int curRoom) {
        int ev = 0;
        for (int i = 0; i < count; ++i)
            ev |= mirrors[i].update(px, py, shiftEdge, allowEvent, curRoom);
        return ev;
    }

    bool cinematicActive() const {
        const Ch3Mirror* m = eventMirror();
        return m && m->isCinematic();
    }
    bool eventDone() const {
        const Ch3Mirror* m = eventMirror();
        return m && m->isDone();
    }
    double eventEnergy() const {
        const Ch3Mirror* m = eventMirror();
        return m ? m->energy : 0.0;
    }
    // 玩家是否站在 EVENT 巨镜正前方可互动范围（用于提示）
    bool eventInRange(double px, double py) const {
        const Ch3Mirror* m = eventMirror();
        return m && m->inInteractRange(px, py);
    }
    // 调试 / QA：中断演出并回到待机（只在显式 QA 传送时使用）
    void cancelCinematic() {
        Ch3Mirror* m = eventMirror();
        if (!m) return;
        if (m->isCinematic()) {
            m->state = MIRROR_IDLE; m->timer = 0; m->totalTimer = 0;
            m->darken = 0; m->eyes = 0; m->punch = 0; m->shadow = 0; m->crack = 0; m->energy = 0;
            m->done = 0; m->doorLit = 0; m->near = 0; m->reflect = 0;
        }
    }
};

} // namespace ch3
