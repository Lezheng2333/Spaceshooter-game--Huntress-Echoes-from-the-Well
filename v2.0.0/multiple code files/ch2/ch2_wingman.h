#pragma once

#include "../art_fx.h"
#include "../audio.h"
#include "../constants.h"
#include "../dialogue.h"
#include "../particles.h"
#include "../player.h"
#include "../ship_art.h"

// ============== Ch2Wingman ==============
// 第二章关底：布丽莎驾驶教练机（雨燕）作为暗夜精灵的僚机。
//
// 行为循环（每 5 秒 = 300 帧一轮）：
//   第   0– 60 帧：归位跟随
//   第  60–150 帧：锁定 Aggregatrix 核心（狙线收束 + 准星）
//   第 150–180 帧：发射激光，持续 0.5 秒（纯演出，Boss 不掉血）
//   第 180–300 帧：冷却，重新归位
//
// 这是 Boss 战演出的一部分：锁定/激光全部由计时器推导，不参与伤害计算。
// 所有可变状态都进存档（visit），保证暂停存档/读档后演出继续。
class Ch2Wingman {
public:
    enum State { W_INACTIVE = 0, W_ENTERING = 1, W_ACTIVE = 2 };

    static const int CYCLE_FRAMES = 300;                       // 5 秒一轮
    static const int LOCK_START   = 60;                        // 轮内开始锁定
    static const int LOCK_FRAMES  = 90;                        // 锁定 1.5 秒
    static const int FIRE_START   = LOCK_START + LOCK_FRAMES;  // 150
    static const int FIRE_FRAMES  = 30;                        // 激光 0.5 秒
    static const int ENTER_FRAMES = 110;                       // 从左侧飞入

    // ---- 会被存档的状态 ----
    int    state;
    int    timer;        // 激活后的总帧数（绘制动画相位）
    int    cycleTimer;   // 0..CYCLE_FRAMES-1
    int    enterTimer;
    double x, y;
    double targetX, targetY;   // 最近一次锁定的 Boss 核心坐标
    int    shotsFired;
    int    lockPulse;          // 锁定瞬间的准星脉冲
    bool   firstLockCue;       // 首次锁定的台词只播一次
    bool   firstShotCue;       // 首次开火的台词只播一次

    Ch2Wingman() { reset(); }

    void reset() {
        state = W_INACTIVE;
        timer = 0; cycleTimer = 0; enterTimer = 0;
        x = -80.0; y = WIN_HEIGHT / 2.0;
        targetX = 0.0; targetY = 0.0;
        shotsFired = 0; lockPulse = 0;
        firstLockCue = false; firstShotCue = false;
    }

    // 战斗开始：教练机从画面左侧飞入，落到玩家左后方。
    void start(int playerX, int playerY) {
        reset();
        state = W_ENTERING;
        x = -70.0;
        y = (double)playerY + 46.0;
        (void)playerX;
    }

    // Boss 被击破 / 演出结束：僚机不再自行活动（结尾过场接管教练机）。
    void stop() {
        state = W_INACTIVE;
    }

    bool isActive() const { return state != W_INACTIVE; }
    bool isLocking() const {
        return state == W_ACTIVE && cycleTimer >= LOCK_START && cycleTimer < FIRE_START;
    }
    bool isFiring() const {
        return state == W_ACTIVE && cycleTimer >= FIRE_START &&
               cycleTimer < FIRE_START + FIRE_FRAMES;
    }
    double getX() const { return x; }
    double getY() const { return y; }
    // 锁定收束进度 0..1（仅锁定阶段有意义）
    double lockProgress() const {
        if (!isLocking()) return isFiring() ? 1.0 : 0.0;
        return (double)(cycleTimer - LOCK_START) / (double)LOCK_FRAMES;
    }
    // 激光强度包络 0..1：起手 4 帧爬升，尾段 8 帧衰减
    double fireEnvelope() const {
        if (!isFiring()) return 0.0;
        int t = cycleTimer - FIRE_START;
        double up = t < 4 ? t / 4.0 : 1.0;
        double down = t > FIRE_FRAMES - 8 ? (FIRE_FRAMES - t) / 8.0 : 1.0;
        double e = up < down ? up : down;
        return e < 0.0 ? 0.0 : (e > 1.0 ? 1.0 : e);
    }

    // ==========================================================
    // 更新
    // ==========================================================
    void update(const Player& pl, double coreX, double coreY,
                AudioEngine& audio, ParticleManager& pm, DialogueSystem& dlg) {
        if (state == W_INACTIVE) return;
        timer++;
        targetX = coreX;
        targetY = coreY;
        if (lockPulse > 0) lockPulse--;

        if (state == W_ENTERING) {
            enterTimer++;
            double t = (double)enterTimer / (double)ENTER_FRAMES;
            if (t > 1.0) t = 1.0;
            double e = 1.0 - std::pow(1.0 - t, 3.0);
            double tx = (double)pl.getX() - 88.0;
            double ty = (double)pl.getY() - 42.0;
            x = -70.0 + (tx + 70.0) * e;
            y = (double)pl.getY() + 46.0 + (ty - ((double)pl.getY() + 46.0)) * e;
            if (timer % 2 == 0)
                pm.spawnWhiteParticle(x - 20.0, y + (double)(timer % 5 - 2),
                                      -2.6, 0.0, 16);
            if (enterTimer >= ENTER_FRAMES) {
                state = W_ACTIVE;
                timer = 0;
                cycleTimer = 0;
            }
            return;
        }

        // ---- 编队跟随：玩家左后方，带一点呼吸式浮动 ----
        double tx = (double)pl.getX() - 88.0 + std::sin(timer * 0.031) * 6.0;
        double ty = (double)pl.getY() - 42.0 + std::sin(timer * 0.047) * 4.0;
        if (isLocking()) { tx += 6.0; ty = (double)pl.getY() - 44.0; }
        if (isFiring())  { tx += 10.0; ty = (double)pl.getY() - 44.0; }
        // 低通跟随，制造"僚机在追赶长机"的迟滞感
        x += (tx - x) * 0.055;
        y += (ty - y) * 0.060;
        if (x < 8.0) x = 8.0;
        if (x > WIN_WIDTH - 30.0) x = WIN_WIDTH - 30.0;
        if (y < 10.0) y = 10.0;
        if (y > WIN_HEIGHT - 20.0) y = WIN_HEIGHT - 20.0;

        cycleTimer++;
        if (cycleTimer >= CYCLE_FRAMES) cycleTimer = 0;

        // ---- 节奏音效 ----
        if (cycleTimer == LOCK_START) {
            audio.sndWingmanLock();
            lockPulse = 18;
            if (!firstLockCue && !dlg.isActive()) {
                firstLockCue = true;
                dlg.queueDialogue("Bryssa", "Wisp has a lock. Painting the big one for you.");
                dlg.queueDialogue("Martha", "Don't get close. Just keep the beam on it.");
                dlg.start();
            }
        }
        if (cycleTimer == FIRE_START) {
            audio.sndWingmanLaser();
            shotsFired++;
            if (!firstShotCue) firstShotCue = true;
        }

        // ---- 激光命中点的星火（不造成伤害，只是演出） ----
        if (isFiring() && (cycleTimer - FIRE_START) % 3 == 0) {
            double jx = targetX + (double)((timer * 37) % 13 - 6);
            double jy = targetY + (double)((timer * 53) % 11 - 5);
            pm.spawnWhiteParticle(jx, jy, -1.4 + (timer % 3) * 0.5,
                                  -0.6 + (timer % 4) * 0.4, 12 + timer % 7);
            pm.spawnGoldParticle(targetX, targetY,
                                 (timer % 5 - 2) * 0.5, (timer % 3 - 1) * 0.6, 16);
        }

        // ---- 老教练机的尾烟（引擎不太好） ----
        if (timer % 9 == 0) {
            pm.spawnWhiteParticle(x - 22.0, y + (double)(timer % 7 - 3),
                                  -1.1, -0.2 + (timer % 5) * 0.08, 22);
        }
    }

    // ==========================================================
    // 绘制：教练机 + 锁定准星（画在玩家之前）
    // ==========================================================
    void draw(SDL_Renderer* r) const {
        if (state == W_INACTIVE) return;
        ArtFX::BlendGuard guard(r);

        // 尾烟：确定性烟雾团，不占用存档粒子
        for (int k = 0; k < 6; ++k) {
            double age = (double)((timer + k * 13) % 78);
            double kk = age / 78.0;
            double sx = x - 20.0 - age * 0.34;
            double sy = y + 2.0 + std::sin((timer + k * 17) * 0.07) * (2.0 + kk * 5.0);
            int a = (int)((1.0 - kk) * 52.0);
            if (a <= 0) continue;
            int rr2 = 2 + (int)(kk * 4.0);
            for (int yy = -rr2; yy <= rr2; ++yy) {
                int hw = (int)std::sqrt((double)(rr2 * rr2 - yy * yy));
                SDL_SetRenderDrawColor(r, 96, 104, 112, (Uint8)a);
                SDL_RenderDrawLine(r, (int)sx - hw, (int)sy + yy, (int)sx + hw, (int)sy + yy);
            }
        }

        // 引擎尾焰：教练机单发，长度随阶段变化
        {
            double flick = 1.0 + 0.22 * std::sin(timer * 0.9);
            int len = (int)(10.0 * flick);
            SDL_Point outer[4] = {{(int)x - 16, (int)y - 2},
                                  {(int)x - 16 - len, (int)y},
                                  {(int)x - 16 - len + 2, (int)y + 2},
                                  {(int)x - 16 + 1, (int)y + 2}};
            ArtFX::fillPoly(r, outer, 4, 70, 190, 245, 70);
            SDL_SetRenderDrawColor(r, 190, 244, 255, 220);
            SDL_RenderDrawLine(r, (int)x - 17, (int)y, (int)x - 17, (int)y + 1);
            SDL_SetRenderDrawColor(r, 255, 255, 255, 230);
            SDL_RenderDrawPoint(r, (int)x - 17, (int)y);
        }

        // 机身（第二章侧滚视角，机头朝右）
        int tick = timer / 3 + shotsFired * 5;
        double roll = std::sin(timer * 0.07) * 0.03;
        ShipArt::TrainerView v(r, (int)x, (int)y, true, roll, tick);
        ShipArt::paintSwift(v);

        // 受损机身：左翼补丁上偶尔闪一下橙色电火花
        if (timer % 47 < 5) {
            int sx = (int)x - 14, sy = (int)y - 10;
            ArtFX::starGlint(r, sx, sy, 2, 255, 150, 80, 210);
            ArtFX::starGlint(r, sx + 3, sy + 24, 1, 255, 196, 120, 160);
        }

        // 锁定准星：画在 Boss 核心上，从外向内收束
        if (isLocking() || isFiring()) {
            double p = isFiring() ? 1.0 : lockProgress();
            double e = 1.0 - std::pow(1.0 - p, 3.0);
            int cx = (int)targetX;
            int cy = (int)targetY;
            double rad = 34.0 - 20.0 * e;
            int alpha = (int)(120.0 + 120.0 * e);
            int cr = (int)(255.0 - 130.0 * e);
            int cg = (int)(96.0 + 140.0 * e);
            int cb = (int)(80.0 + 170.0 * e);
            // 四角括号
            for (int q = 0; q < 4; ++q) {
                double ang = q * 1.5707963 + 0.785398;
                int bx = cx + (int)(std::cos(ang) * rad);
                int by = cy + (int)(std::sin(ang) * rad);
                int dx = (int)(std::cos(ang) * 8.0);
                int dy = (int)(std::sin(ang) * 8.0);
                SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)alpha);
                SDL_RenderDrawLine(r, bx, by, bx - dx - dy / 2, by - dy + dx / 2);
                SDL_RenderDrawLine(r, bx, by, bx - dx + dy / 2, by - dy - dx / 2);
            }
            // 旋转刻度环
            for (int q = 0; q < 12; ++q) {
                double ang = q * 0.5235988 + timer * 0.045 * (1.0 + p);
                int ax = cx + (int)(std::cos(ang) * (rad + 9.0));
                int ay = cy + (int)(std::sin(ang) * (rad + 9.0));
                if (q % 3 == 0)
                    SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)alpha);
                else
                    SDL_SetRenderDrawColor(r, 110, 190, 230, (Uint8)(alpha / 2));
                SDL_RenderDrawPoint(r, ax, ay);
            }
            // 锁定脉冲 + 中心点
            if (lockPulse > 0) {
                int rr3 = (int)(36.0 + (18 - lockPulse) * 2.2);
                for (int i = 0; i < 30; ++i) {
                    double a0 = i * 0.2094;
                    double a1 = a0 + 0.1;
                    SDL_SetRenderDrawColor(r, 255, 220, 180,
                                           (Uint8)(lockPulse * 10));
                    SDL_RenderDrawLine(r, cx + (int)(std::cos(a0) * rr3),
                                       cy + (int)(std::sin(a0) * rr3),
                                       cx + (int)(std::cos(a1) * rr3),
                                       cy + (int)(std::sin(a1) * rr3));
                }
            }
            SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)alpha);
            SDL_RenderDrawPoint(r, cx, cy);
        }
    }

    // ==========================================================
    // 绘制：激光（画在 Boss/弹幕之后，保证可见）
    // ==========================================================
    void drawLaser(SDL_Renderer* r) const {
        if (!isFiring()) return;
        double e = fireEnvelope();
        if (e <= 0.001) return;
        ArtFX::BlendGuard guard(r);
        double ox = x + 20.0, oy = y;
        double dx = targetX - ox, dy = targetY - oy;
        double len = std::sqrt(dx * dx + dy * dy);
        if (len < 1.0) return;
        double ux = dx / len, uy = dy / len;

        // 生长动画：前 4 帧光束从机头延伸到目标
        double grow = (cycleTimer - FIRE_START) < 4
                          ? (cycleTimer - FIRE_START) / 4.0 : 1.0;
        double ex = ox + dx * grow, ey = oy + dy * grow;

        int aOuter = (int)(150.0 * e);
        // 外层冷青柔光
        for (int pass = 3; pass >= 0; --pass) {
            int w = 2 + pass * 3;
            int a = aOuter / (pass + 2);
            SDL_SetRenderDrawColor(r, 60, 180 + pass * 8, 235, (Uint8)a);
            for (int o = -w; o <= w; ++o) {
                SDL_RenderDrawLine(r, (int)ox, (int)(oy) + o, (int)ex, (int)(ey) + o);
            }
        }
        // 白色核心
        SDL_SetRenderDrawColor(r, 235, 252, 255, (Uint8)(230.0 * e));
        SDL_RenderDrawLine(r, (int)ox, (int)oy, (int)ex, (int)ey);
        SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)(255.0 * e));
        SDL_RenderDrawLine(r, (int)ox, (int)(oy + 1), (int)ex, (int)(ey + 1));

        // 光束上流动的能量点
        int dots = (int)(len / 26.0);
        for (int i = 0; i < dots; ++i) {
            double t = (i / (double)(dots > 0 ? dots : 1) + timer * 0.10);
            if (t > 1.0) t -= 1.0;
            int px = (int)(ox + dx * t * grow);
            int py = (int)(oy + dy * t * grow);
            SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)(200.0 * e));
            SDL_RenderDrawPoint(r, px, py);
            SDL_SetRenderDrawColor(r, 120, 225, 255, (Uint8)(110.0 * e));
            SDL_RenderDrawPoint(r, px + 1, py);
            SDL_RenderDrawPoint(r, px, py + 1);
        }

        // 命中点：十字星芒 + 冲击环
        ArtFX::starGlint(r, (int)targetX, (int)targetY, 4 + (int)(e * 4.0),
                         255, 240, 210, (int)(230.0 * e));
        if (e > 0.4) {
            int rr3 = 8 + (int)((timer * 7) % 16);
            for (int i = 0; i < 24; ++i) {
                double a0 = i * 0.261799;
                double a1 = a0 + 0.13;
                SDL_SetRenderDrawColor(r, 150, 235, 255, (Uint8)(120.0 * e));
                SDL_RenderDrawLine(r,
                    (int)targetX + (int)(std::cos(a0) * rr3),
                    (int)targetY + (int)(std::sin(a0) * rr3),
                    (int)targetX + (int)(std::cos(a1) * rr3),
                    (int)targetY + (int)(std::sin(a1) * rr3));
            }
        }
    }

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(state);
        ar.ioNum(timer);
        ar.ioNum(cycleTimer);
        ar.ioNum(enterTimer);
        ar.ioNum(x); ar.ioNum(y);
        ar.ioNum(targetX); ar.ioNum(targetY);
        ar.ioNum(shotsFired);
        ar.ioNum(lockPulse);
        ar.ioBool(firstLockCue);
        ar.ioBool(firstShotCue);
    }
};
