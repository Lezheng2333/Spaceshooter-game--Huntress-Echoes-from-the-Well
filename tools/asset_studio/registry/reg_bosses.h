#pragma once
// ============================================================
// Boss（3 个）
//
// Boss 都是多状态机，所以预览必须能切阶段 + 推进帧数。
// 阶段靠「推进帧数」滑块扫，状态按钮用来直接跳到关键姿态。
// ============================================================

#include "reg_common.h"
#include "audio.h"
#include "font.h"
#include "particles.h"
#include "player.h"
#include "bullets.h"
#include "chapter_manager.h"
#include "ch1/ch1_aliens.h"
#include "ch1/ch1_boss.h"
#include "ch2/ch2_background.h"
#include "ch2/ch2_sphere_boss.h"
#include "ch2/ch2_boss.h"

// ============================================================
// 第一章 Boss · TELAMONDO
// ============================================================
// cfg 是未入档的指针成员，游戏里读档后由 Game 重新绑定。
// 这里同样要绑一次，否则 Boss 尺寸会退化成内置的兜底值。
struct Ch1BossHost {
    Ch1Boss boss;
    ParticleManager  pm;
    Ch1AlienManager  aliens;
    Font font;
    bool prepared;
    Ch1BossHost() : prepared(false) {}
};

static void prepareCh1Boss(Ch1BossHost* st, DrawCtx& c) {
    if (st->prepared) return;
    st->prepared = true;
    st->boss.setConfig(&previewChapterMgr().getChapterConfig(0).bossConfig);
    st->boss.reset();
    st->boss.setActive(true);
    if (c.S("phase2")) st->boss.phase2TriggeredRef() = true;
    if (c.S("heal"))   st->boss.setCh1HealWavesEnabled(true);
}

static void drawCh1Boss(DrawCtx& c) {
    Ch1BossHost* st = (Ch1BossHost*)c.priv;
    if (!st) { st = new Ch1BossHost(); c.priv = st; prepareCh1Boss(st, c); }

    int frames = (int)c.P("advance", 170);
    for (int i = 0; i < frames; ++i) {
        st->boss.updateEnterAnimation(nullptr);   // enterDuration 默认 150
        st->boss.updateMovement();
    }
    if (c.P("heal", 0) > 0.5 || c.S("heal")) {
        st->boss.setCh1HealWavesEnabled(true);
        for (int i = 0; i < (int)c.P("healAdvance", 260); ++i)
            st->boss.updateCh1HealWaves(st->pm, st->aliens, nullptr);
    }

    st->pm.draw(c.r);
    st->boss.drawCircularShockwave(c.r);
    st->boss.drawBody(c.r);
    st->boss.drawCh1HealWaves(c.r);
    if (c.P("hpbar", 1) > 0.5) st->boss.drawHPBar(c.r, st->font);
}

inline void registerCh1Boss() {
    reg("ch1.boss.telamondo", "第一章 Boss · TELAMONDO", "ch1", "boss")
        .describe("第一章章末 Boss。菱形机体，入场从屏幕上方下降（150 帧），"
                  "到位后按正弦轨迹左右巡航。血量降到一半进入二阶段。"
                  "「治疗波」是它吸收外星飞船回血的机制，会从机体发出绿色波纹。"
                  "「推进帧数」150 帧左右入场完成。")
        .from("v2.0.0/multiple code files/ch1/ch1_boss.h:350 (Ch1Boss::drawBody, "
              "Ch1Boss::drawCircularShockwave, Ch1Boss::drawCh1HealWaves, Ch1Boss::drawHPBar)")
        .tag("Boss").tag("第一章").tag("多阶段").tag("动画")
        .state_("normal", "一阶段")
        .state_("phase2", "二阶段")
        .state_("heal",   "治疗波")
        .param("advance",     "推进帧数",   0, 600, 170, 10)
        .param("heal",        "开启治疗波", 0,   1,   0, 1)
        .param("healAdvance", "治疗波帧数", 0, 600, 260, 10)
        .param("hpbar",       "显示血条",   0,   1,   1, 1)
        .drawFn(drawCh1Boss);
}

// ---------------- 第一章 Boss · 血条 -
static void drawCh1BossHpBar(DrawCtx& c) {
    Ch1Boss boss;
    Font font;
    boss.setConfig(&previewChapterMgr().getChapterConfig(0).bossConfig);
    boss.reset();
    boss.setActive(true);
    boss.hpRef() = (int)c.P("hp", 700);
    boss.drawHPBar(c.r, font);
}
inline void registerCh1BossHpBar() {
    reg("ch1.boss.hpbar", "第一章 Boss · 血条", "ch1", "boss")
        .describe("TELAMONDO 的血条（含奖励血量段的显示）。")
        .from("v2.0.0/multiple code files/ch1/ch1_boss.h:385 (Ch1Boss::drawHPBar)")
        .tag("Boss").tag("第一章").tag("HUD").tag("零件")
        .param("hp", "当前血量", 0, 1000, 700, 10)
        .drawFn(drawCh1BossHpBar);
}

// ============================================================
// 第二章 Boss · 球体（六角密铺菱形球）
// ============================================================
// 注意：Ch2SphereBoss 的 private 段从第 357 行才开始，
// bg / playerRef / state / cells 全是 private，只能通过公有 API 操作：
//   init(bg, player) 绑定指针 · startEntering()/startAtCenter() 决定入场方式
//   getState() 读状态 · update() 推进状态机
struct SphereBossHost {
    Ch2SphereBoss  boss;
    Ch2Background  bg;
    Player         pl;
    SphereBossHost() { pl.setX(100); pl.setY(300); }
};

// 推进到目标状态（用公有 getState() 判断），返回实际推进帧数
static int advanceToSphereState(Ch2SphereBoss& b, Ch2SphereBoss::State target, int limit) {
    int i = 0;
    for (; i < limit; ++i) {
        if (b.getState() == target) return i;
        b.update();
    }
    return i;
}

static void drawSphereBoss(DrawCtx& c) {
    SphereBossHost* st = (SphereBossHost*)c.priv;
    if (!st) {
        st = new SphereBossHost();
        c.priv = st;
        st->boss.init(&st->bg, &st->pl);   // 指针成员必须走 init

        if (c.S("entering")) {
            st->boss.startEntering();      // 从右侧 1200 处滚入
            // 注意：update() 只设置背景滚动速度，球体的实际位移由外部
            // syncScreenPos(scrollX) 完成（游戏主循环里做的）。
            // 预览里必须自己驱动 scroll，否则球体永远停在屏幕外。
            for (int i = 0; i < 3000 && st->boss.getCx() > 640; ++i) {
                st->bg.update();
                st->boss.syncScreenPos(st->bg.getScrollX());
                st->boss.update();
                double sp = st->boss.getBgTargetSpeed();
                if (sp >= 0) st->bg.setSpeed(sp);
            }
        } else if (c.S("shatter")) {
            st->boss.startAtCenter();
            st->boss.takeDamage(st->boss.getMaxHp());
            advanceToSphereState(st->boss, Ch2SphereBoss::SHATTERING, 2);
            st->boss.update();
        } else {
            st->boss.startAtCenter();      // FIGHT 态：直接摆在屏幕中央，单元全激活
        }
    }
    int frames = (int)c.P("advance", 0);
    int steps = c.frame == 0 ? frames : 1;
    for (int i = 0; i < steps; ++i) {
        st->bg.update();
        if (st->boss.getState() == Ch2SphereBoss::ENTERING)
            st->boss.syncScreenPos(st->bg.getScrollX());
        st->boss.update();
        double speed = st->boss.getBgTargetSpeed();
        if (speed >= 0) st->bg.setSpeed(speed);
    }

    // 注意：这里不自己画背景。背景交给"真实场景"开关统一处理，
    // 否则基础渲染里已经含走廊，场景开关叠加前后就没有差异了。
    st->boss.draw(c.r);
}

inline void registerSphereBoss() {
    reg("ch2.boss.sphere", "第二章 Boss · 球体", "ch2", "boss")
        .describe("第二章中段的球体 Boss：由六角密铺的菱形单元拼成的球体，"
                  "状态机共 9 段（入场 → 激活 → 战斗 → 碎裂 → 塌缩 → 震动 → 冲出 → 结束）。"
                  "「战斗」状态直接摆到屏幕中央且全部单元已点亮；「入场」从右侧 1200 处滚入；"
                  "「碎裂」会自动推进到炸散那一刻，再用「推进帧数」继续往下演。")
        .from("v2.0.0/multiple code files/ch2/ch2_sphere_boss.h:291 (Ch2SphereBoss::draw)")
        .tag("Boss").tag("第二章").tag("多阶段").tag("动画").tag("线稿复杂")
        .state_("fight",    "战斗（球体完整）")
        .state_("entering", "入场（随廊桥滚入）")
        .state_("shatter",  "碎裂")
        .param("advance", "推进帧数", 0, 900, 0, 10)
        .withScene("ch2.bg.corridor")
        .framesN(20)
        .drawFn(drawSphereBoss);
}

// ============================================================
// 第二章 Boss · AGGREGATRIX（聚合母体 / 消化母体方案）
// ============================================================
// 只走公有 API：startEntering / update / takeDamage / draw / drawBullets / drawHPBar。
// escorts / state 等字段是 public 的，预览可以摆出「扫描 / 锁定 / 激光」姿态。
struct AggregatrixHost {
    Ch2AggregatrixBoss boss;
    ParticleManager pm;
    AudioEngine audio;
    FloatingTextManager ft;
    Player pl;
    Font font;
    double hp; bool go;
    AggregatrixHost() : hp(99), go(false) { pl.setX(140); pl.setY(300); }
};

static int advanceToAggState(AggregatrixHost* st, Ch2AggregatrixBoss::State target, int limit) {
    int i = 0;
    for (; i < limit; ++i) {
        if (st->boss.getState() == target) return i;
        st->boss.update(st->pl, st->hp, st->go, st->pm, st->audio, st->ft);
        st->pm.update(); st->pm.removeInactive();
        if (st->hp <= 1) st->hp = 99;       // 预览里不让"玩家"被打死
    }
    return i;
}

// 预览增强：在"玩家"位置画一个小小的准星，让狙线/激光有明确落点。
static void overlayAggregatrix(DrawCtx& c) {
    SDL_SetRenderDrawColor(c.r, 150, 200, 235, 120);
    SDL_Rect rc = {132, 292, 16, 16};
    SDL_RenderDrawRect(c.r, &rc);
    SDL_RenderDrawLine(c.r, 140, 288, 140, 296);
    SDL_RenderDrawLine(c.r, 140, 304, 140, 312);
    SDL_RenderDrawLine(c.r, 128, 300, 136, 300);
    SDL_RenderDrawLine(c.r, 144, 300, 152, 300);
    SDL_RenderDrawPoint(c.r, 140, 300);
}

static void drawAggregatrix(DrawCtx& c) {
    AggregatrixHost* st = (AggregatrixHost*)c.priv;
    if (!st) {
        st = new AggregatrixHost();
        c.priv = st;
        st->boss.startEntering();
        if (!c.S("entering")) {
            advanceToAggState(st, Ch2AggregatrixBoss::PHASE1, 600);
        }
        if (c.S("split")) {
            // 走到真实的半血分裂：takeDamage → SPLIT，再推进到分裂中段
            st->boss.takeDamage(Ch2AggregatrixBoss::MAX_HP - Ch2AggregatrixBoss::SPLIT_HP + 1);
            for (int i = 0; i < 55; ++i) {
                st->boss.update(st->pl, st->hp, st->go, st->pm, st->audio, st->ft);
                st->pm.update(); st->pm.removeInactive();
            }
        }
        if (c.S("phase2") || c.S("laser")) {
            if (c.S("phase2")) {
                st->boss.takeDamage(Ch2AggregatrixBoss::MAX_HP - Ch2AggregatrixBoss::SPLIT_HP + 1);
                advanceToAggState(st, Ch2AggregatrixBoss::PHASE2, 300);
            } else {
                advanceToAggState(st, Ch2AggregatrixBoss::PHASE1, 600);
            }
        }
        if (c.S("dying")) {
            st->boss.takeDamage(Ch2AggregatrixBoss::MAX_HP + 1);
        }
        if (c.S("scan") && !st->boss.escorts.empty()) {
            for (size_t i = 0; i < st->boss.escorts.size(); ++i) {
                st->boss.escorts[i].phase = Ch2AggregatrixBoss::E_SCAN;
                st->boss.escorts[i].timer = (int)(i * 24);
                st->boss.escorts[i].scanX = st->pl.getX();
                st->boss.escorts[i].scanY = st->pl.getY();
            }
        }
        if (c.S("laser") && st->boss.escorts.size() >= 2) {
            // 一枚开火、一枚闪烁锁定，正好展示两种提示
            st->boss.escorts[0].phase = Ch2AggregatrixBoss::E_FIRE;
            st->boss.escorts[0].timer = 12;
            st->boss.escorts[0].fireX = st->boss.escorts[0].x;
            st->boss.escorts[0].fireY = st->boss.escorts[0].y;
            st->boss.escorts[0].aimX = st->pl.getX();
            st->boss.escorts[0].aimY = st->pl.getY();
            st->boss.escorts[1].phase = Ch2AggregatrixBoss::E_BLINK;
            st->boss.escorts[1].timer = 20;
            st->boss.escorts[1].fireX = st->boss.escorts[1].x;
            st->boss.escorts[1].fireY = st->boss.escorts[1].y;
            st->boss.escorts[1].aimX = st->pl.getX() + 60.0;
            st->boss.escorts[1].aimY = st->pl.getY() - 40.0;
        }
    }

    bool posed = c.S("scan") || c.S("laser") || c.S("split");
    int frames = (int)c.P("advance", 90);
    int steps = posed ? 0 : (c.frame == 0 ? frames : 1);
    for (int i = 0; i < steps; ++i) {
        st->boss.update(st->pl, st->hp, st->go, st->pm, st->audio, st->ft);
        st->pm.update(); st->pm.removeInactive();
        if (st->hp <= 1) st->hp = 99;
    }

    st->pm.draw(c.r);
    st->boss.draw(c.r);
    if (c.P("bullets", 1) > 0.5) st->boss.drawBullets(c.r);
    if (c.P("hpbar", 1) > 0.5)   st->boss.drawHPBar(c.r, st->font);
}

inline void registerAggregatrix() {
    reg("ch2.boss.aggregatrix", "第二章 Boss · AGGREGATRIX", "ch2", "boss")
        .describe("第二章章末 Boss：小型心脏（竖瞳）+ 六边形细胞膜大盾 + 2/4 枚卵形游离盾。"
                  "游离盾独立执行「3 秒扫描红线 → 1 秒闪烁加速锁定 → 1 秒熔融激光」；"
                  "半血像细胞有丝分裂一样二变四，四盾按对角线成对、各自节奏，"
                  "每盾激光间隔 5~7 秒随机；主体弹幕数量/频率在二阶段下降。"
                  "状态：入场 / 一阶段 / 扫描 / 激光 / 分裂瞬间 / 二阶段 / 濒死。")
        .from("v2.0.0/multiple code files/ch2/ch2_boss.h:1 (Ch2AggregatrixBoss::draw, "
              "Ch2AggregatrixBoss::drawBullets, Ch2AggregatrixBoss::drawHPBar)")
        .tag("Boss").tag("第二章").tag("多阶段").tag("六边形").tag("激光").tag("动画")
        .state_("entering", "入场（盾面组装）")
        .state_("phase1",   "一阶段 · 巡航")
        .state_("scan",     "一阶段 · 扫描")
        .state_("laser",    "一阶段 · 激光")
        .state_("split",    "二阶段 · 分裂瞬间")
        .state_("phase2",   "二阶段 · 四盾")
        .state_("dying",    "濒死（爆炸阶段）")
        .param("advance", "推进帧数", 0, 900, 90, 10)
        .param("bullets", "显示弹幕", 0,   1,  1, 1)
        .param("hpbar",   "显示血条", 0,   1,  1, 1)
        .withScene("ch2.scene.lab")
        .framesN(20)
        .overlayFn(overlayAggregatrix)
        .drawFn(drawAggregatrix);
}

inline void registerAllBosses() {
    registerCh1Boss();
    registerCh1BossHpBar();
    registerSphereBoss();
    registerAggregatrix();
}
