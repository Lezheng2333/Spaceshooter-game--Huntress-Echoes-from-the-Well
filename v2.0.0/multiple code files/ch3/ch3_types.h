#pragma once

// ============================================================================
// ch3_types.h — Chapter 3 "THE GLASS PALACE / 镜宫" 共享数据契约
//
//   Eastern Palace 1:1 remake（21 间房：1F 1A–1P，2F 2A–2F）。
//   本文件只包含：
//     · 画布 / 玩法常量（HUD、场地区域、锁定时长、Boss 数值）
//     · 房间、门、机关、敌人、子弹、Boss、过场、渲染视图等 POD 数据结构
//     · 无状态绘制 / 数学小工具（供 ch3_art.h / ch3_cinema.h / 主逻辑共用）
//
//   存档约定：所有可变状态都在 Ch3GlassPalace::visit() 中按固定顺序序列化；
//   本文件中的 struct 若参与存档，各自提供 visit()。
// ============================================================================

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../constants.h"
#include "../art_fx.h"

namespace ch3 {

// ---- 画布 / 布局 -----------------------------------------------------------
static const int SCREEN_W = 800;
static const int SCREEN_H = 600;

// 外层镜墙（装饰带）与可走区域（玩家中心活动范围）
static const int WALL_L = 36, WALL_R = 764, WALL_T = 62, WALL_B = 560;
static const int PLAY_L = 56, PLAY_R = 744, PLAY_T = 84, PLAY_B = 540;

// HUD 带
static const int HUD_H = 56;
static const int HINT_Y = 564;

// ---- 玩法数值 ---------------------------------------------------------------
static const int MAX_HP = 6;              // 6 颗心
static const int START_HP = 6;
static const int INVULN_FRAMES = 72;
static const int WALK_DELAY = 0;
static const double PLAYER_RADIUS = 9.0;
static const double WALK_SPEED = 2.7;
static const int BASIC_COOLDOWN = 12;     // 脉冲手枪（笨拙基础攻击）
static const int BASIC_DAMAGE = 1;
static const double BASIC_BULLET_SPEED = 7.2;
static const int BASIC_BULLET_LIFE = 74;

static const int LOCK_FRAMES = 120;       // 锁定 2.0 秒后开炮
static const int LOCK_COOLDOWN = 30;      // 开炮后的短暂充能冷却（0.5s）
static const int LOCK_RANGE = 560;        // 屏幕内基本都能锁到；保留上限
static const int BOSS_MAX_HP = 120;
static const int BOSS_PRISM_DAMAGE = 24;  // 5 发击破
static const int SHARD_COUNT = 4;         // 能量触发碎片 4 枚（替代 4 处钱/道具宝箱）
static const int SMALL_KEY_TOTAL = 2;

// 锁定状态（渲染 / 逻辑共用）
enum LockTargetKind {
    LT_NONE = 0,
    LT_ENEMY = 1,
    LT_BOSS = 2,
    LT_CLONE = 3
};

// 阶段：保持与旧版数值兼容（INTRO=0..FINISHED=5）
enum Phase {
    PH_INTRO = 0,
    PH_EXPLORE = 1,
    PH_BOSS = 2,
    PH_DYING = 3,      // 镜之布莱萨击破 → 过场起始段（仍在 2F 场景）
    PH_ENDING = 4,     // 镜面碎裂 / 白线 / 玛莎的手（完整过场）
    PH_FINISHED = 5
};

// 房间（21 间；1F 无 1I，与原作一致）
enum RoomId {
    R_1A = 0, R_1B, R_1C, R_1D, R_1E, R_1F, R_1G, R_1H,
    R_1J, R_1K, R_1L, R_1M, R_1N, R_1O, R_1P,
    R_2A, R_2B, R_2C, R_2D, R_2E, R_2F,
    ROOM_COUNT = 21
};

enum Side { SIDE_N = 0, SIDE_S = 1, SIDE_W = 2, SIDE_E = 3 };

// 门锁类型
enum DoorLock {
    DL_OPEN = 0,       // 常开
    DL_SMALL_KEY = 1,  // 小钥匙（消耗一把）
    DL_BIG_KEY = 2,    // 大钥匙（不消耗）
    DL_SEALED = 3,     // 机关门：由 sharedLock 位控制
    DL_ONE_WAY = 4     // 单向镜缝：从此侧不可通过（另一侧为常开）
};

// 全塔共享锁位（openLocks 位图；位 1..27 对应 pairId）
// 说明：pairId 同时用作共享锁位；同一对门共用同一个 pairId。
// 只有机关门/锁门需要检查；常开门与单向门另判。
enum LockBit {
    LB_PAIR_1  = 1,   // 1A N <-> 1B S : 1A 中央巨镜演出完成 → 能量管线点亮北门
    LB_PAIR_2  = 2,   // 1B N <-> 1C S : 1B 双水晶20 充满 → 水晶8 能量管线点亮北门
    LB_PAIR_3  = 3,   // 1C N <-> 1D S : 常开（保留位）
    LB_PAIR_4  = 4,   // 1C W <-> 1N E : 常开（保留位）
    LB_PAIR_5  = 5,   // 1C E <-> 1L W : 小钥匙门 1
    LB_PAIR_6  = 6,   // 1D N <-> 1O S : 常开（保留位）
    LB_PAIR_7  = 7,   // 1D W 上 <-> 1H E 上 : 常开（保留位）
    LB_PAIR_8  = 8,   // 1D W 下 <-> 1H E 下 : 常开（保留位）
    LB_PAIR_9  = 9,   // 1D E 上 <-> 1E W 上 : 常开（保留位）
    LB_PAIR_10 = 10,  // 1D E 下 <-> 1E W 下 : 常开（保留位）
    LB_PAIR_11 = 11,  // 1E E 上 <-> 1F W : 常开（保留位）
    LB_PAIR_12 = 12,  // 1E E 下 <-> 1G W : 常开（保留位）
    LB_PAIR_13 = 13,  // 1E S <-> 1L N : 常开（保留位）
    LB_PAIR_14 = 14,  // 1F S <-> 1G N : 1F 罐下按钮
    LB_PAIR_15 = 15,  // 1H W 上 <-> 1K E : 1K→1H 单向镜缝（1H 侧 DL_ONE_WAY）
    LB_PAIR_16 = 16,  // 1H W 下 <-> 1J E : 常开；1J 伏击时封门
    LB_PAIR_17 = 17,  // 1H S <-> 1N N : 大钥匙门
    LB_PAIR_18 = 18,  // 1J N <-> 1K S : 1J 伏击清场后开启
    LB_PAIR_19 = 19,  // 保留
    LB_PAIR_20 = 20,  // 1L E <-> 1M W : 1L 右侧地砖
    LB_PAIR_21 = 21,  // 1O E <-> 1P W : 常开（保留位）
    LB_PAIR_22 = 22,  // 1O W <-> 2A E : 小钥匙门 2
    LB_PAIR_23 = 23,  // 2A W <-> 2B E : 2A 罐下按钮
    LB_PAIR_24 = 24,  // 2B W <-> 2C E : 2B 南侧正确地板
    LB_PAIR_25 = 25,  // 2C W <-> 2D E : 2C 正确地板
    LB_PAIR_26 = 26,  // 2D N <-> 2E S : 2D 清场
    LB_PAIR_27 = 27   // 2E N <-> 2F S : 2E 清场 → Boss 房（进入后封闭）
};

// 敌人类型（EC_ = enemy class）
enum EnemyType {
    EN_POPO = 0,        // 镜面波波：弹跳追踪，接触伤害
    EN_STALFOS = 1,     // 镜骨兵：保持距离/侧移，掷骨弹
    EN_EYEGORE = 2,     // 镜卫：沉睡石像，靠近苏醒，追击；可被基础弹击杀
    EN_RED_EYEGORE = 3, // 赤镜卫：基础弹免疫，仅棱镜炮可击破
    EN_BUBBLE = 4,      // 虚镜灵：不可锁定、不可击杀，飘浮骚扰；清场后散去
    EN_SKULL = 5,       // 镜骷髅（1D 大宝箱事件）：飞扑，可击杀
    EN_COUNT = 6
};

// 拾取物
enum PickupKind {
    PICK_HEART = 0,   // 小回复心（+1 HP）
    PICK_KEY = 1,     // 小钥匙
    PICK_SHARD = 2,   // 能量触发碎片（1P 基座）
    PICK_COUNT = 3
};

// 子弹种类（kind）
enum BulletKind {
    BK_BASIC = 0,      // 玩家基础脉冲弹（伤害 1；不锁定）
    BK_ENEMY_BOLT = 1, // 普通敌人弹
    BK_BOSS_BOLT = 2,  // 镜之布莱萨：镜弹
    BK_BOSS_SHARD = 3, // Boss 镜片飞弹
    BK_DART = 4,       // 机关飞镖（2B/2C 错误地板）
    BK_COUNT = 5
};

// 道具 / 装饰类型（供 ch3_rooms.h 布局与美术读取）
enum PropType {
    PROP_NONE = 0,
    PROP_STATUE = 1,         // 镜面守卫像（装饰）
    PROP_STATUE_EYEGORE = 2, // 1C/1D 的沉睡镜卫像（装饰）
    PROP_STAIRS = 3,         // 阶梯 / 台阶
    PROP_RUG = 4,            // 长毯 / 镜面走道
    PROP_MIRROR_PANEL = 5,   // 墙镜 / 立镜
    PROP_MOSAIC = 6,         // 地面马赛克 / 徽记
    PROP_PILLAR = 7,         // 立柱 / 镜柱
    PROP_TELEPATHY = 8,      // 1H 低层「镜中回声」地砖
    PROP_WRECK = 9,          // 1A 教练机残骸
    PROP_ARCH = 10,          // 拱门 / 门楣
    PROP_ALTAR = 11,         // 祭台 / 基座
    PROP_DISPLAY = 12,       // 展柜 / 玻璃座
    PROP_BONES = 13,         // 1J 残骨 / 遗物
    PROP_BANNER = 14,        // 垂幔
    PROP_CHANDELIER = 15,    // 吊灯（顶饰）
    PROP_CRACK = 16,         // 镜面裂纹装饰
    PROP_MIRROR_MAIN = 17,   // 2F 尽头的大镜（cinema 使用）
    PROP_STATUE_KNIGHT = 18, // 2E/2F 甲胄像
    PROP_PEDESTAL = 19,      // 碎片基座
    PROP_CHAIN = 20,         // 垂链 / 吊索
    PROP_LEDGE_GAP = 21,     // 旧 1A 两侧断崖门洞（现 1A 改版后不再使用；保留枚举兼容）
    PROP_MIRROR_EVENT = 22,  // 1A 中央剧情巨镜（Ch3MirrorSystem MIRROR_MODE_EVENT）
    PROP_CRYSTAL20 = 23,     // 1B 能量水晶20（正二十面体；左右各一）
    PROP_CRYSTAL8 = 24       // 1B 心脏水晶8（正八面体；桥面中央）
};

// 机关地板类型
enum PlateStyle {
    PL_FLOOR = 0,      // 普通可见地砖
    PL_UNDER_POT = 1,  // 藏在罐子下的按钮
    PL_BRIDGE = 2,     // 1B 桥面暗砖
    PL_MIRROR_GLYPH = 3 // 2B/2C 镜纹地板
};

// 宝箱种类
enum ChestKind {
    CHEST_NONE = 0,
    CHEST_SHARD = 1,   // 能量触发碎片（shardIndex 0..3）
    CHEST_BIGKEY = 2,  // 大钥匙（1N）
    CHEST_CANNON = 3,  // 棱镜炮（1D 大宝箱）
    CHEST_MAP = 4,     // 宫殿地图 + 碎片 1（1G；恢复原作地图宝箱）
    CHEST_COMPASS = 5  // 罗盘 + 碎片 2（1K；恢复原作罗盘宝箱）
};

// 消耗 / 机关事件（1A/1F/2A 的罐下按钮在 PlateDef 中）
struct Ch3Rect {
    double x, y, w, h;
    Ch3Rect() : x(0), y(0), w(0), h(0) {}
    Ch3Rect(double xx, double yy, double ww, double hh) : x(xx), y(yy), w(ww), h(hh) {}
    bool contains(double px, double py, double pad = 0.0) const {
        return px >= x - pad && px <= x + w + pad && py >= y - pad && py <= y + h + pad;
    }
    double cx() const { return x + w * 0.5; }
    double cy() const { return y + h * 0.5; }
};

struct Ch3DoorDef {
    int pairId;       // 1..27；同时是共享锁位
    int side;         // Side
    double pos;       // N/S: x 中心；W/E: y 中心
    int targetRoom;   // 通往的房间
    int lock;         // DoorLock
    const char* label; // 可选的提示名（如 "BIG KEY"）
};

struct Ch3PotDef {
    double x, y;
    int variant;      // 视觉变体
    int drop;         // 0 无 / 1 心 / 2 小钥匙
    int hidesSwitch;  // >=0：罐下藏有机关（值仅作标记；实际关联见 PlateDef.potIndex），否则 -1
};

struct Ch3PlateDef {
    double x, y;
    int style;        // PlateStyle
    int lockId;       // 踩下后开启的 pairId（0 = 无 / 陷阱）
    int potIndex;     // PL_UNDER_POT 时被哪个罐子盖住（-1 否则）
    int trap;         // 1 = 错误地板（触发机关）
    int correct;      // 1 = 2B/2C 的正确地板（美术高亮）
};

struct Ch3BrazierDef {
    double x, y;
};

struct Ch3ChestDef {
    int present;
    double x, y;
    int kind;         // ChestKind
    int shardIndex;   // 0..3
    int big;          // 1 = 大宝箱（1D）
    double w, h;
};

struct Ch3EnemySpawnDef {
    int type;         // EnemyType
    double x, y;
    int group;        // 0 普通 / 1 1J 伏击 / 2 1D 大宝箱骷髅
    int keyBearer;    // 1 = 掉落小钥匙（1O）
    int plate;        // 2B：站在哪块地板（-1 无）
    int delay;        // 出生延迟帧（0 立即）
};

struct Ch3PropDef {
    int type;         // PropType
    double x, y;      // 中心
    double w, h;      // 尺寸（0 = 由美术按类型决定）
    int variant;
};

struct Ch3BallTrack {
    double y;         // 轨道 y
    double x0, x1;    // 两端 x
    double speed;     // px/frame（正向右，负向左）
    int count;        // 同轨球数
    double radius;    // 球半径
    double phase;     // 初始相位（0..1）
    int giant;        // 1 = 巨型球（占满通道）
};

struct Ch3RoomDef {
    int id;
    int floorNum;     // 1 / 2
    const char* code; // "1A" .. "2F"
    const char* name; // 英文房名
    const char* hint; // 房间副题（可选）
    double startX, startY; // 无门进入 / QA 站位
    std::vector<Ch3Rect> solids;   // 碰撞障碍（墙块、基座、立柱等）
    std::vector<Ch3Rect> pits;     // 深渊 / 不可通行沟壑（同时视为碰撞）
    std::vector<Ch3DoorDef> doors;
    std::vector<Ch3PotDef> pots;
    std::vector<Ch3PlateDef> plates;
    std::vector<Ch3BrazierDef> braziers;
    std::vector<Ch3EnemySpawnDef> spawns;
    std::vector<Ch3PropDef> props;
    std::vector<Ch3BallTrack> tracks;
    Ch3ChestDef chest;
    int floorShard;    // 1 = 房间里有裸置的碎片拾取物（1P）
    double floorShardX, floorShardY;
    int dark;          // 1 = 暗房（1L/1O 等）
    int bossRoom;      // 1 = 2F
    int telepathy;     // 1 = 1H 有镜中回声地砖
    int clearLock;     // 清场后开启的 lockId（0 无）
};

// ---- 运行时实体（可存档） ---------------------------------------------------
struct Ch3Enemy {
    int type;
    double x, y, vx, vy;
    double homeX, homeY;
    int hp, maxHp;
    int flashTimer;
    int stateTimer;    // 苏醒 / 出生 / 受击等计时
    int fireTimer;
    int stunTimer;
    double phase;      // 漂浮相位
    double facing;     // 朝向（弧度）
    int active;        // bool as int for simple serialization
    int awake;
    int keyBearer;
    int plate;         // 站立地板索引（-1 无）
    int group;         // 0/1/2
    int state;         // 敌人内部状态（0 正常 / 1 苏醒 / 2 死亡消散 等）
    int targetable;    // 可被锁定
    int spawnDelay;
    int id;

    Ch3Enemy()
        : type(EN_POPO), x(0), y(0), vx(0), vy(0), homeX(0), homeY(0), hp(1), maxHp(1),
          flashTimer(0), stateTimer(0), fireTimer(0), stunTimer(0), phase(0), facing(0),
          active(0), awake(0), keyBearer(0), plate(-1), group(0), state(0), targetable(1),
          spawnDelay(0), id(0) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(type); ar.ioNum(x); ar.ioNum(y); ar.ioNum(vx); ar.ioNum(vy);
        ar.ioNum(homeX); ar.ioNum(homeY);
        ar.ioNum(hp); ar.ioNum(maxHp);
        ar.ioNum(flashTimer); ar.ioNum(stateTimer); ar.ioNum(fireTimer); ar.ioNum(stunTimer);
        ar.ioNum(phase); ar.ioNum(facing);
        ar.ioNum(active); ar.ioNum(awake); ar.ioNum(keyBearer);
        ar.ioNum(plate); ar.ioNum(group); ar.ioNum(state); ar.ioNum(targetable);
        ar.ioNum(spawnDelay); ar.ioNum(id);
    }
};

struct Ch3Bullet {
    double x, y, vx, vy;
    int life;
    int dmg;
    int kind;      // BulletKind
    int active;
    int age;
    int seed;      // 视觉相位 / 轨迹用

    Ch3Bullet() : x(0), y(0), vx(0), vy(0), life(0), dmg(1), kind(BK_BASIC), active(0), age(0), seed(0) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(x); ar.ioNum(y); ar.ioNum(vx); ar.ioNum(vy);
        ar.ioNum(life); ar.ioNum(dmg); ar.ioNum(kind); ar.ioNum(active);
        ar.ioNum(age); ar.ioNum(seed);
    }
};

struct Ch3Pickup {
    double x, y;
    int kind;      // PickupKind
    int timer;
    int active;
    int value;
    int bobSeed;

    Ch3Pickup() : x(0), y(0), kind(PICK_HEART), timer(0), active(0), value(1), bobSeed(0) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(x); ar.ioNum(y); ar.ioNum(kind); ar.ioNum(timer);
        ar.ioNum(active); ar.ioNum(value); ar.ioNum(bobSeed);
    }
};

// 滚动球（由房间+roomTimer 确定性生成；存档保存当前帧列表以保像素/碰撞一致）
struct Ch3Hazard {
    double x, y, r;
    double angle;
    int kind;      // 0 普通球 / 1 巨型球
    int active;

    Ch3Hazard() : x(0), y(0), r(13), angle(0), kind(0), active(0) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(x); ar.ioNum(y); ar.ioNum(r); ar.ioNum(angle);
        ar.ioNum(kind); ar.ioNum(active);
    }
};

struct Ch3Clone {
    double x, y;
    int timer;
    int life;
    int flashTimer;
    int active;
    int id;
    double phase;

    Ch3Clone() : x(0), y(0), timer(0), life(0), flashTimer(0), active(0), id(0), phase(0) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(x); ar.ioNum(y); ar.ioNum(timer); ar.ioNum(life);
        ar.ioNum(flashTimer); ar.ioNum(active); ar.ioNum(id); ar.ioNum(phase);
    }
};

// Boss 状态（2F 镜之布莱萨）
struct Ch3BossState {
    int hp, maxHp;
    int phase;          // 0/1/2
    double x, y;
    int state;          // 0 休眠 / 1 登场 / 2 战斗 / 3 转阶段 / 4 击破僵直 / 5 消散
    int timer;          // 战斗总计时
    int stateTimer;     // 当前状态计时
    int attackTimer;
    int attackPattern;  // 0 镜弹扇 / 1 镜片环 / 2 镜光扫射 / 3 影步突袭
    int attackStep;
    int flashTimer;
    int untargetable;   // >0 时不可锁定/不可命中（镜面潜行）
    int invuln;         // 受击后的短暂无敌
    int teleportTimer;  // 倒计时到下一次潜镜
    int laserWarn;      // >0 预警剩余帧
    int laserActive;    // >0 激光扫射剩余帧
    double laserAngle;
    double laserSweep;  // 扫射角速度（度/帧）
    double spin;
    int staggerTimer;
    int defeated;
    int enraged;
    int introStep;
    int mirrorGlow;     // 0..255
    int chainHint;      // 视觉：最近是否被锁定
    int hitsTaken;

    Ch3BossState()
        : hp(BOSS_MAX_HP), maxHp(BOSS_MAX_HP), phase(0), x(400), y(205),
          state(0), timer(0), stateTimer(0), attackTimer(0), attackPattern(0), attackStep(0),
          flashTimer(0), untargetable(0), invuln(0), teleportTimer(360), laserWarn(0),
          laserActive(0), laserAngle(90), laserSweep(0), spin(0), staggerTimer(0),
          defeated(0), enraged(0), introStep(0), mirrorGlow(0), chainHint(0), hitsTaken(0) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(hp); ar.ioNum(maxHp); ar.ioNum(phase);
        ar.ioNum(x); ar.ioNum(y);
        ar.ioNum(state); ar.ioNum(timer); ar.ioNum(stateTimer);
        ar.ioNum(attackTimer); ar.ioNum(attackPattern); ar.ioNum(attackStep);
        ar.ioNum(flashTimer); ar.ioNum(untargetable); ar.ioNum(invuln);
        ar.ioNum(teleportTimer); ar.ioNum(laserWarn); ar.ioNum(laserActive);
        ar.ioNum(laserAngle); ar.ioNum(laserSweep); ar.ioNum(spin);
        ar.ioNum(staggerTimer); ar.ioNum(defeated); ar.ioNum(enraged);
        ar.ioNum(introStep); ar.ioNum(mirrorGlow); ar.ioNum(chainHint); ar.ioNum(hitsTaken);
    }
};

// 结局过场状态（由主逻辑按帧驱动；cinema 只读渲染）
struct Ch3CutsceneState {
    int frame;          // 过场已播放帧
    int beat;           // 当前节拍（0..）
    int line;           // 当前字幕索引（-1 无）
    int lineAge;        // 当前字幕已显示帧数
    int shake;
    int flashWhite;
    int fadeBlack;      // 0..255
    int mirrorClear;    // 0..100：镜面由暗转明
    int darkDissolve;   // 0..100：镜之布莱萨消散
    int crack;          // 0..100：镜面裂纹
    int shatter;        // 0..100：镜子碎裂
    int handReach;      // 0..100：玛莎的手伸出
    int lineOpen;       // 0..100：白线展开
    int reach;          // 0..100：布莱萨伸手
    int eyeOpen;        // 0..100：镜之布莱萨睁眼/最后表情
    int afterglow;      // 0..100：余晖
    int bossLine;       // 当前说话角色（0 none / 1 Mirror Bryssa / 2 Bryssa / 3 Martha）
    int lineTimer;
    int lineDuration;   // 当前字幕停留帧数
    int done;           // 1 = 过场结束

    Ch3CutsceneState() { reset(); }

    void reset() {
        frame = 0; beat = 0; line = -1; lineAge = 0; shake = 0; flashWhite = 0; fadeBlack = 0;
        mirrorClear = 0; darkDissolve = 0; crack = 0; shatter = 0; handReach = 0;
        lineOpen = 0; reach = 0; eyeOpen = 0; afterglow = 0; bossLine = 0;
        lineTimer = 0; lineDuration = 0; done = 0;
    }

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(frame); ar.ioNum(beat); ar.ioNum(line); ar.ioNum(lineAge);
        ar.ioNum(shake); ar.ioNum(flashWhite); ar.ioNum(fadeBlack);
        ar.ioNum(mirrorClear); ar.ioNum(darkDissolve); ar.ioNum(crack);
        ar.ioNum(shatter); ar.ioNum(handReach); ar.ioNum(lineOpen);
        ar.ioNum(reach); ar.ioNum(eyeOpen); ar.ioNum(afterglow);
        ar.ioNum(bossLine); ar.ioNum(lineTimer); ar.ioNum(lineDuration); ar.ioNum(done);
    }
};

// ---- 房间运行时状态（逐房间存档） ------------------------------------------
struct Ch3RoomState {
    bool visited;
    bool cleared;        // 房间清场（1H? 1D skulls, 1J ambush, 1N, 2D, 2E）
    bool ambushStarted;  // 1J / 1D 事件已触发
    bool chestDropped;   // 1N 清场后踩中央地砖 → 大宝箱落下
    bool chestOpened;    // 主宝箱已开
    bool keyDropped;     // 钥匙已落地（1M / 1O）
    bool keyPicked;      // 钥匙已拾取
    bool telepathyUsed;  // 1H 镜中回声已触发
    bool tileUsed;       // 1L 地砖已踩
    unsigned int pots;   // 罐子已破 / 火盆已点 / 其它位标记
    unsigned int plates; // 地板已踩位标记
    unsigned int extras; // 其它一次性事件

    Ch3RoomState()
        : visited(false), cleared(false), ambushStarted(false), chestDropped(false), chestOpened(false),
          keyDropped(false), keyPicked(false), telepathyUsed(false), tileUsed(false),
          pots(0), plates(0), extras(0) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioBool(visited); ar.ioBool(cleared); ar.ioBool(ambushStarted); ar.ioBool(chestDropped);
        ar.ioBool(chestOpened); ar.ioBool(keyDropped); ar.ioBool(keyPicked);
        ar.ioBool(telepathyUsed); ar.ioBool(tileUsed);
        ar.ioNum(pots); ar.ioNum(plates); ar.ioNum(extras);
    }
};

class Ch3MirrorSystem;
class Ch3CrystalPuzzle;

// ---- 渲染视图（主逻辑每帧组装；art / cinema 只读） --------------------------
struct Ch3LockView {
    int active;          // 已锁定目标
    int held;            // Shift 按住
    int timer;           // 0..LOCK_FRAMES
    int cooldown;
    int targetKind;      // LockTargetKind
    int targetIndex;
    double x, y;         // 目标中心
    double tx, ty;       // 目标当前瞄准点（可取目标中心）
    int hasCannon;
    int chain;           // 1 = 本次是击杀后的自动续锁
    int chainFlash;      // >0 续锁提示闪烁
    int search;          // 按住 Shift 但无目标（扫描中）
    int suppressed;      // 目标存活后需松开重按
    int targetHp, targetMaxHp;
    const char* targetName;
    int targetIsEcho;    // 目标是镜分身（ECHO）

    Ch3LockView()
        : active(0), held(0), timer(0), cooldown(0), targetKind(LT_NONE), targetIndex(-1),
          x(0), y(0), tx(0), ty(0), hasCannon(0), chain(0), chainFlash(0), search(0),
          suppressed(0), targetHp(0), targetMaxHp(0), targetName(""), targetIsEcho(0) {}
};

struct Ch3BeamView {
    int active;          // >0 光束绘制中
    int timer;           // 剩余帧
    int age;             // 已播放帧
    double x0, y0, x1, y1;
    int kind;            // 0 = 棱镜炮锁定光束（主炮），1 = 命中爆闪
    int targetKind;
    int targetIndex;
    int chain;           // 续锁炮
    int power;           // 0..100

    Ch3BeamView() : active(0), timer(0), age(0), x0(0), y0(0), x1(0), y1(0), kind(0), targetKind(LT_NONE), targetIndex(-1), chain(0), power(100) {}
};

struct Ch3View {
    // 时间 / 流程
    int phase;
    int animTimer;
    int roomTimer;
    int roomId;
    int roomFade;
    int roomNameTimer;
    int introTimer;
    int whiteFlash;
    int shakeTimer, shakeX, shakeY;
    int fadeAlpha;       // 0..255 额外黑场（死亡 / 转场）

    // 玩家
    double px, py;
    int facing;
    double walkPhase;
    int invFrames;
    int hp;
    int maxHp;
    int hasCannon;
    int smallKeys;
    int bigKey;
    int hasMap;          // 1 = 取得宫殿地图（1G 宝箱；TAB 打开地图）
    int hasCompass;      // 1 = 取得罗盘（1K 宝箱；目标指引/寻宝提示）
    int shardCount;
    unsigned int shardMask;

    // 世界
    unsigned int openLocks;
    const Ch3RoomDef* room;
    const Ch3RoomState* roomState;
    const std::vector<Ch3Enemy>* enemies;
    const std::vector<Ch3Bullet>* pBullets;
    const std::vector<Ch3Bullet>* eBullets;
    const std::vector<Ch3Pickup>* pickups;
    const std::vector<Ch3Hazard>* hazards;
    const std::vector<Ch3Clone>* clones;
    const Ch3BossState* boss;
    const Ch3CutsceneState* cutscene;
    const Ch3MirrorSystem* mirrors;      // 1A 巨镜 + 1B 墙镜（只读；可空）
    const Ch3CrystalPuzzle* crystals;    // 1B 双水晶 / 心脏水晶（只读；可空）
    Ch3LockView lock;
    Ch3BeamView beam;

    // 交互 / 提示
    int nearChest;       // 0 无 / 1 可交互 / 2 需要大钥匙 / 3 已开
    int chestShake;      // 大宝箱/大钥匙箱落下震动
    int interactFlash;
    const char* prompt;  // 底部提示，可空
    int promptTimer;
    int dialogueBlocked; // 1 = 对话中（模块冻结玩法，HUD 可显示）
    int deadFade;        // 死亡淡出
    int keyFlash;        // 拾取钥匙/大钥匙闪光
    int itemFlash;       // 取得重要道具闪光
    int ambushFlash;     // 1J / 1D 事件闪光
    int darkLevel;       // 0..100 当前房间黑暗强度（由主逻辑算好）
    int litCount;        // 1O 已点燃火盆数
    int telepathyPulse;  // 1H 回声地砖脉冲
    // 过场字幕（由主逻辑按 cutscene.line 查表填入；art-cinema 直接绘制）
    const char* cutsceneSpeaker;
    const char* cutsceneText;
    int cutsceneChars;   // 当前应显示的字符数（-1 = 全部；打字机用）

    Ch3View()
        : phase(PH_EXPLORE), animTimer(0), roomTimer(0), roomId(R_1A), roomFade(0),
          roomNameTimer(0), introTimer(0), whiteFlash(0), shakeTimer(0), shakeX(0), shakeY(0),
          fadeAlpha(0), px(400), py(500), facing(0), walkPhase(0), invFrames(0), hp(MAX_HP),
          maxHp(MAX_HP), hasCannon(0), smallKeys(0), bigKey(0), hasMap(0), hasCompass(0),
          shardCount(0), shardMask(0),
          openLocks(0), room(nullptr), roomState(nullptr), enemies(nullptr), pBullets(nullptr),
          eBullets(nullptr), pickups(nullptr), hazards(nullptr), clones(nullptr), boss(nullptr),
          cutscene(nullptr), mirrors(nullptr), crystals(nullptr), nearChest(0), chestShake(0), interactFlash(0), prompt(nullptr),
          promptTimer(0), dialogueBlocked(0), deadFade(0), keyFlash(0), itemFlash(0),
          ambushFlash(0), darkLevel(0), litCount(0), telepathyPulse(0),
          cutsceneSpeaker(nullptr), cutsceneText(nullptr), cutsceneChars(-1) {}
};

// ---- 数学 / 绘制小工具（无状态、确定性） -----------------------------------
static const double PI = 3.14159265358979323846;
static const double D2R = PI / 180.0;

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline double clampd(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline double clamp01(double v) { return clampd(v, 0.0, 1.0); }
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
inline double easeOutCubic(double t) { t = clamp01(t); double u = 1.0 - t; return 1.0 - u * u * u; }
inline double easeInOut(double t) { t = clamp01(t); return t * t * (3.0 - 2.0 * t); }
inline double smoothPulse(double t) { t = clamp01(t); return std::sin(t * PI); }
inline unsigned int hashU(unsigned int x) { return ArtFX::hashU(x); }
inline double hash01(unsigned int x) { return (double)(ArtFX::hashU(x) & 0xFFFFu) / 65535.0; }

inline void fill(SDL_Renderer* r, int x, int y, int w, int h, int cr, int cg, int cb, int ca = 255) {
    if (!r || w <= 0 || h <= 0 || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderFillRect(r, &rr);
}

inline void line(SDL_Renderer* r, int x0, int y0, int x1, int y1, int cr, int cg, int cb, int ca = 255) {
    if (!r || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_RenderDrawLine(r, x0, y0, x1, y1);
}

inline void box(SDL_Renderer* r, int x, int y, int w, int h, int cr, int cg, int cb, int ca = 255) {
    if (!r || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_Rect rr = {x, y, w, h};
    SDL_RenderDrawRect(r, &rr);
}

inline void fillCircle(SDL_Renderer* r, double cx, double cy, double rad, int cr, int cg, int cb, int ca = 255) {
    if (!r || rad <= 0.5 || ca <= 0) return;
    int R = (int)rad;
    int cxi = (int)cx, cyi = (int)cy;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    for (int y = -R; y <= R; ++y) {
        int hw = (int)std::sqrt((double)std::max(0, R * R - y * y));
        SDL_RenderDrawLine(r, cxi - hw, cyi + y, cxi + hw, cyi + y);
    }
}

inline void ring(SDL_Renderer* r, double cx, double cy, double rad, int cr, int cg, int cb, int ca = 255, int segs = 36) {
    if (!r || rad <= 0.5 || ca <= 0) return;
    if (segs < 8) segs = 8;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    int px = (int)(cx + rad), py = (int)cy;
    for (int i = 1; i <= segs; ++i) {
        double a = 2.0 * PI * i / segs;
        int nx = (int)(cx + rad * std::cos(a));
        int ny = (int)(cy + rad * std::sin(a));
        SDL_RenderDrawLine(r, px, py, nx, ny);
        px = nx; py = ny;
    }
}

inline void ringSegment(SDL_Renderer* r, double cx, double cy, double rad,
                        double a0, double a1, int cr, int cg, int cb, int ca = 255, int segs = 24) {
    if (!r || rad <= 0.5 || ca <= 0 || segs < 2) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    int px = (int)(cx + rad * std::cos(a0)), py = (int)(cy + rad * std::sin(a0));
    for (int i = 1; i <= segs; ++i) {
        double a = a0 + (a1 - a0) * i / segs;
        int nx = (int)(cx + rad * std::cos(a)), ny = (int)(cy + rad * std::sin(a));
        SDL_RenderDrawLine(r, px, py, nx, ny);
        px = nx; py = ny;
    }
}

inline void lineThick(SDL_Renderer* r, double x0, double y0, double x1, double y1,
                      int cr, int cg, int cb, int ca = 255, double thick = 1.0) {
    if (thick <= 1.0) { line(r, (int)x0, (int)y0, (int)x1, (int)y1, cr, cg, cb, ca); return; }
    double dx = x1 - x0, dy = y1 - y0;
    double len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001) return;
    double nx = -dy / len, ny = dx / len;
    double half = thick * 0.5;
    SDL_Point p[4];
    p[0].x = (int)(x0 + nx * half); p[0].y = (int)(y0 + ny * half);
    p[1].x = (int)(x1 + nx * half); p[1].y = (int)(y1 + ny * half);
    p[2].x = (int)(x1 - nx * half); p[2].y = (int)(y1 - ny * half);
    p[3].x = (int)(x0 - nx * half); p[3].y = (int)(y0 - ny * half);
    ArtFX::fillPolyFast(r, p, 4, clampi(cr, 0, 255), clampi(cg, 0, 255), clampi(cb, 0, 255), clampi(ca, 0, 255));
}

inline void fillPoly(SDL_Renderer* r, const SDL_Point* pts, int n, int cr, int cg, int cb, int ca = 255) {
    if (!r || !pts || n < 3 || ca <= 0) return;
    ArtFX::fillPolyFast(r, pts, n, clampi(cr, 0, 255), clampi(cg, 0, 255), clampi(cb, 0, 255), clampi(ca, 0, 255));
}

inline void polyOutline(SDL_Renderer* r, const SDL_Point* pts, int n, int cr, int cg, int cb, int ca = 255) {
    if (!r || !pts || n < 2 || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    for (int i = 0; i < n; ++i) {
        const SDL_Point& a = pts[i];
        const SDL_Point& b = pts[(i + 1) % n];
        SDL_RenderDrawLine(r, a.x, a.y, b.x, b.y);
    }
}

inline void fillDiamond(SDL_Renderer* r, double cx, double cy, double hw, double hh, int cr, int cg, int cb, int ca = 255) {
    if (!r || ca <= 0) return;
    SDL_Point p[4];
    p[0].x = (int)(cx);        p[0].y = (int)(cy - hh);
    p[1].x = (int)(cx + hw);   p[1].y = (int)(cy);
    p[2].x = (int)(cx);        p[2].y = (int)(cy + hh);
    p[3].x = (int)(cx - hw);   p[3].y = (int)(cy);
    ArtFX::fillPolyFast(r, p, 4, clampi(cr, 0, 255), clampi(cg, 0, 255), clampi(cb, 0, 255), clampi(ca, 0, 255));
}

inline void diamondOutline(SDL_Renderer* r, double cx, double cy, double hw, double hh, int cr, int cg, int cb, int ca = 255) {
    if (!r || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    SDL_RenderDrawLine(r, (int)cx, (int)(cy - hh), (int)(cx + hw), (int)cy);
    SDL_RenderDrawLine(r, (int)(cx + hw), (int)cy, (int)cx, (int)(cy + hh));
    SDL_RenderDrawLine(r, (int)cx, (int)(cy + hh), (int)(cx - hw), (int)cy);
    SDL_RenderDrawLine(r, (int)(cx - hw), (int)cy, (int)cx, (int)(cy - hh));
}

inline void fillEllipse(SDL_Renderer* r, double cx, double cy, double rx, double ry, int cr, int cg, int cb, int ca = 255) {
    if (!r || rx <= 0.5 || ry <= 0.5 || ca <= 0) return;
    SDL_SetRenderDrawColor(r, (Uint8)clampi(cr, 0, 255), (Uint8)clampi(cg, 0, 255),
                           (Uint8)clampi(cb, 0, 255), (Uint8)clampi(ca, 0, 255));
    int R = (int)ry;
    int cxi = (int)cx, cyi = (int)cy;
    for (int y = -R; y <= R; ++y) {
        double tt = (double)y / (double)R;
        int hw = (int)(rx * std::sqrt(std::max(0.0, 1.0 - tt * tt)));
        SDL_RenderDrawLine(r, cxi - hw, cyi + y, cxi + hw, cyi + y);
    }
}

inline void fillArc(SDL_Renderer* r, double cx, double cy, double rad, double a0, double a1, int cr, int cg, int cb, int ca = 255) {
    if (!r || rad <= 0.5 || ca <= 0) return;
    int steps = std::max(4, (int)(std::fabs(a1 - a0) * rad / 3.0));
    if (steps > 96) steps = 96;
    SDL_Point p[98];
    p[0].x = (int)cx; p[0].y = (int)cy;
    for (int i = 0; i <= steps; ++i) {
        double a = a0 + (a1 - a0) * i / steps;
        p[i + 1].x = (int)(cx + rad * std::cos(a));
        p[i + 1].y = (int)(cy + rad * std::sin(a));
    }
    ArtFX::fillPolyFast(r, p, steps + 2, clampi(cr, 0, 255), clampi(cg, 0, 255), clampi(cb, 0, 255), clampi(ca, 0, 255));
}

// 点到线段距离平方（Boss 激光命中）
inline double segDist2(double px, double py, double ax, double ay, double bx, double by) {
    double abx = bx - ax, aby = by - ay;
    double apx = px - ax, apy = py - ay;
    double len2 = abx * abx + aby * aby;
    double t = (len2 > 1e-9) ? clamp01((apx * abx + apy * aby) / len2) : 0.0;
    double cx = ax + abx * t, cy = ay + aby * t;
    double dx = px - cx, dy = py - cy;
    return dx * dx + dy * dy;
}

// 圆与矩形碰撞（按圆半径扩张矩形）
inline bool circleHitsRect(double cx, double cy, double rad, const Ch3Rect& rc) {
    double nx = clampd(cx, rc.x, rc.x + rc.w);
    double ny = clampd(cy, rc.y, rc.y + rc.h);
    double dx = cx - nx, dy = cy - ny;
    return dx * dx + dy * dy < rad * rad;
}

} // namespace ch3
