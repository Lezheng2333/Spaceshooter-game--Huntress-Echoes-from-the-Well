#pragma once

// ============================================================================
// ch3_rooms.h — Chapter 3「镜宫」21 间房：东方神殿 1:1 复刻布局
//
//   房间对照：
//     1F: 1A 入口 / 1B 玻璃桥 / 1C 滚球回廊 / 1D 镜之大殿（Bow→棱镜炮）/
//         1E 棱镜阶梯 / 1F 初响室 / 1G 星图室 / 1H 回声大厅 / 1J 寂室 /
//         1K 罗盘室 / 1L 幽暗回廊 / 1M 瓮室 / 1N 大钥匙库 / 1O 烛暗厅 / 1P 光之宝库
//     2F: 2A 上层平台 / 2B 哨卫地板 / 2C 上层滚球回廊 / 2D 绯红守望 /
//         2E 最后之镜 / 2F 镜之心（Boss：镜之布莱萨）
//
//   门对：每扇门带唯一 pairId（= 共享锁位 1..27），双向各一扇；
//   到达目标房间时按 pairId 找到对侧门并落在门内。1H↔1K 为单向镜缝（1K→1H），
//   1J 伏击时封门；2F 进入后南门封闭。
//
//   本文件是纯静态布局数据（确定性，无存档）；运行时可变状态在 Ch3RoomState。
// ============================================================================

#include "ch3_types.h"

namespace ch3 {

inline Ch3DoorDef mkDoor(int pairId, int side, double pos, int targetRoom, int lock, const char* label = nullptr) {
    Ch3DoorDef d;
    d.pairId = pairId; d.side = side; d.pos = pos; d.targetRoom = targetRoom; d.lock = lock; d.label = label;
    return d;
}

inline Ch3PotDef mkPot(double x, double y, int variant = 0, int drop = 0, int hidesSwitch = -1) {
    Ch3PotDef p; p.x = x; p.y = y; p.variant = variant; p.drop = drop; p.hidesSwitch = hidesSwitch;
    return p;
}

inline Ch3PlateDef mkPlate(double x, double y, int style, int lockId = 0, int potIndex = -1, int trap = 0, int correct = 0) {
    Ch3PlateDef p; p.x = x; p.y = y; p.style = style; p.lockId = lockId; p.potIndex = potIndex; p.trap = trap; p.correct = correct;
    return p;
}

inline Ch3BrazierDef mkBrazier(double x, double y) { Ch3BrazierDef b; b.x = x; b.y = y; return b; }

inline Ch3EnemySpawnDef mkSpawn(int type, double x, double y, int group = 0, int keyBearer = 0, int plate = -1, int delay = 0) {
    Ch3EnemySpawnDef s; s.type = type; s.x = x; s.y = y; s.group = group; s.keyBearer = keyBearer; s.plate = plate; s.delay = delay;
    return s;
}

inline Ch3PropDef mkProp(int type, double x, double y, double w = 0, double h = 0, int variant = 0) {
    Ch3PropDef p; p.type = type; p.x = x; p.y = y; p.w = w; p.h = h; p.variant = variant;
    return p;
}

inline Ch3BallTrack mkTrack(double y, double x0, double x1, double speed, int count, double radius, double phase, int giant = 0) {
    Ch3BallTrack t; t.y = y; t.x0 = x0; t.x1 = x1; t.speed = speed; t.count = count; t.radius = radius; t.phase = phase; t.giant = giant;
    return t;
}

inline Ch3ChestDef mkChest(int kind, double x, double y, int shardIndex = 0, int big = 0) {
    Ch3ChestDef c; c.present = 1; c.x = x; c.y = y; c.kind = kind; c.shardIndex = shardIndex; c.big = big; c.w = big ? 46 : 34; c.h = big ? 38 : 30;
    return c;
}

inline void addSolid(Ch3RoomDef& d, double x, double y, double w, double h) { d.solids.push_back(Ch3Rect(x, y, w, h)); }
inline void addPit(Ch3RoomDef& d, double x, double y, double w, double h) { d.pits.push_back(Ch3Rect(x, y, w, h)); }

// ----------------------------------------------------------------------------
// 21 间房的布局
// ----------------------------------------------------------------------------
inline void buildRooms(std::vector<Ch3RoomDef>& rooms) {
    rooms.clear();
    rooms.resize(ROOM_COUNT);

    // ======================= 1F · 1A THE THRESHOLD ==========================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1A; d.floorNum = 1; d.code = "1A"; d.name = "THE THRESHOLD";
        d.hint = "Wreck of the trainer. Three ways north.";
        d.startX = 400; d.startY = 508;
        // 十字形大厅：四角镜墙 + 北廊收窄；北墙左/右各留一条通向深渊的断崖门洞
        addSolid(d, 56, 84, 90, 150);
        addSolid(d, 250, 84, 46, 150);
        addSolid(d, 504, 84, 46, 150);
        addSolid(d, 654, 84, 90, 150);
        addSolid(d, 56, 390, 240, 150);
        addSolid(d, 504, 390, 240, 150);
        addSolid(d, 296, 84, 64, 120);
        addSolid(d, 440, 84, 64, 120);
        // 残骸（开场演出；偏左放置，正北通往开关罐/北门的路保持畅通）
        addSolid(d, 295, 448, 76, 34);
        d.doors.push_back(mkDoor(1, SIDE_N, 400, R_1B, DL_SEALED, "POT SWITCH"));
        // 罐子：中罐藏开关
        d.pots.push_back(mkPot(330, 330, 0, 0, -1));
        d.pots.push_back(mkPot(400, 330, 1, 0, 1));
        d.pots.push_back(mkPot(470, 330, 0, 0, -1));
        d.plates.push_back(mkPlate(400, 330, PL_UNDER_POT, LB_PAIR_1, 1, 0, 0));
        d.props.push_back(mkProp(PROP_WRECK, 333, 466, 76, 34, 0));
        d.props.push_back(mkProp(PROP_LEDGE_GAP, 198, 100, 104, 30, 0));
        d.props.push_back(mkProp(PROP_LEDGE_GAP, 602, 100, 104, 30, 0));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 150, 250, 54, 86, 0));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 650, 250, 54, 86, 0));
        d.props.push_back(mkProp(PROP_STATUE, 120, 360, 40, 56, 0));
        d.props.push_back(mkProp(PROP_STATUE, 680, 360, 40, 56, 0));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 275, 160, 70, 0));
        d.props.push_back(mkProp(PROP_ARCH, 400, 96, 96, 44, 0));
        d.props.push_back(mkProp(PROP_CHANDELIER, 400, 240, 0, 0, 0));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1A] = d;
    }

    // ======================= 1F · 1B THE GLASS BRIDGE ========================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1B; d.floorNum = 1; d.code = "1B"; d.name = "THE GLASS BRIDGE";
        d.hint = "Three Popos hold the span. One slab is darker.";
        d.startX = 400; d.startY = 508;
        // 深渊带（中间留桥 x358..442）
        addPit(d, 56, 236, 302, 158);
        addPit(d, 442, 236, 302, 158);
        d.doors.push_back(mkDoor(1, SIDE_S, 400, R_1A, DL_SEALED, "POT SWITCH"));
        d.doors.push_back(mkDoor(2, SIDE_N, 400, R_1C, DL_SEALED, "BRIDGE TILE"));
        // 桥面暗砖
        d.plates.push_back(mkPlate(400, 320, PL_BRIDGE, LB_PAIR_2, -1, 0, 1));
        d.spawns.push_back(mkSpawn(EN_POPO, 385, 276, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 416, 330, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 388, 380, 0));
        d.props.push_back(mkProp(PROP_PILLAR, 348, 236, 26, 56, 0));
        d.props.push_back(mkProp(PROP_PILLAR, 452, 236, 26, 56, 0));
        d.props.push_back(mkProp(PROP_PILLAR, 348, 394, 26, 56, 0));
        d.props.push_back(mkProp(PROP_PILLAR, 452, 394, 26, 56, 0));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 170, 160, 80, 100, 1));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 630, 160, 80, 100, 1));
        d.props.push_back(mkProp(PROP_STATUE, 140, 460, 40, 56, 0));
        d.props.push_back(mkProp(PROP_STATUE, 660, 460, 40, 56, 0));
        d.props.push_back(mkProp(PROP_CHANDELIER, 280, 160, 0, 0, 1));
        d.props.push_back(mkProp(PROP_CHANDELIER, 520, 160, 0, 0, 1));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1B] = d;
    }

    // ======================= 1F · 1C THE ROLLING GALLERY =====================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1C; d.floorNum = 1; d.code = "1C"; d.name = "THE ROLLING GALLERY";
        d.hint = "Iron orbs. A giant one fills the whole lane.";
        d.startX = 400; d.startY = 508;
        // 中央镜台 + 底部两尊守卫像
        addSolid(d, 350, 290, 100, 64);
        addSolid(d, 126, 468, 44, 44);
        addSolid(d, 630, 468, 44, 44);
        d.doors.push_back(mkDoor(2, SIDE_S, 400, R_1B, DL_SEALED, "BRIDGE TILE"));
        d.doors.push_back(mkDoor(3, SIDE_N, 400, R_1D, DL_OPEN));
        d.doors.push_back(mkDoor(4, SIDE_W, 300, R_1N, DL_OPEN));
        d.doors.push_back(mkDoor(5, SIDE_E, 300, R_1L, DL_SMALL_KEY, "SMALL KEY"));
        // 两层滚球道 + 巨型球
        d.tracks.push_back(mkTrack(238, 92, 708, 2.2, 2, 13, 0.10, 0));
        d.tracks.push_back(mkTrack(400, 92, 708, -2.5, 2, 13, 0.55, 0));
        d.tracks.push_back(mkTrack(400, 92, 708, 1.7, 1, 29, 0.35, 1));
        // 原 100 卢比宝箱 → 能量触发碎片
        d.chest = mkChest(CHEST_SHARD, 682, 354, 0, 0);
        d.props.push_back(mkProp(PROP_STATUE_EYEGORE, 148, 490, 42, 50, 0));
        d.props.push_back(mkProp(PROP_STATUE_EYEGORE, 652, 490, 42, 50, 0));
        d.props.push_back(mkProp(PROP_STAIRS, 682, 420, 86, 42, 0));
        d.props.push_back(mkProp(PROP_STAIRS, 118, 420, 86, 42, 1));
        d.props.push_back(mkProp(PROP_ALTAR, 400, 322, 84, 50, 0));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 322, 120, 70, 1));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 130, 140, 70, 76, 0));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 670, 140, 70, 76, 0));
        d.props.push_back(mkProp(PROP_ARCH, 400, 96, 96, 40, 0));
        d.chest.present = 1; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1C] = d;
    }

    // ======================= 1F · 1D THE HALL OF REFLECTION ==================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1D; d.floorNum = 1; d.code = "1D"; d.name = "THE HALL OF REFLECTION";
        d.hint = "The Grand Hall. Something waits in the big chest.";
        d.startX = 400; d.startY = 508;
        // 北廊收窄 + 四角墙垛
        addSolid(d, 300, 84, 56, 74);
        addSolid(d, 444, 84, 56, 74);
        addSolid(d, 56, 84, 180, 40);
        addSolid(d, 564, 84, 180, 40);
        // 立柱
        addSolid(d, 226, 236, 30, 30);
        addSolid(d, 544, 236, 30, 30);
        addSolid(d, 226, 430, 30, 30);
        addSolid(d, 544, 430, 30, 30);
        // 中央高台（大宝箱在台上）
        addSolid(d, 350, 270, 100, 70);
        d.doors.push_back(mkDoor(3, SIDE_S, 400, R_1C, DL_OPEN));
        d.doors.push_back(mkDoor(6, SIDE_N, 400, R_1O, DL_OPEN));
        // 侧门由大厅两侧罐子后的地板机关开启（西开 1H，东开 1E；上下两门一起解锁）
        d.doors.push_back(mkDoor(7, SIDE_W, 205, R_1H, DL_SEALED, "POT SWITCH"));
        d.doors.push_back(mkDoor(8, SIDE_W, 405, R_1H, DL_SEALED, "POT SWITCH"));
        d.doors.push_back(mkDoor(9, SIDE_E, 205, R_1E, DL_SEALED, "POT SWITCH"));
        d.doors.push_back(mkDoor(10, SIDE_E, 405, R_1E, DL_SEALED, "POT SWITCH"));
        // 两侧 6 个罐子；西侧中罐 / 东侧中罐下藏机关
        d.pots.push_back(mkPot(170, 255, 0, 0, -1));
        d.pots.push_back(mkPot(170, 315, 1, 0, 1));
        d.pots.push_back(mkPot(630, 255, 0, 0, -1));
        d.pots.push_back(mkPot(630, 315, 1, 0, 3));
        d.pots.push_back(mkPot(170, 370, 2, 1, -1));
        d.pots.push_back(mkPot(630, 370, 2, 1, -1));
        d.plates.push_back(mkPlate(170, 315, PL_UNDER_POT, LB_PAIR_7, 1, 0, 0));
        d.plates.push_back(mkPlate(630, 315, PL_UNDER_POT, LB_PAIR_9, 3, 0, 0));
        d.chest = mkChest(CHEST_CANNON, 400, 300, 0, 1);
        // 2 只沉睡镜卫 + 4 只镜骷髅（取得大钥匙后靠近大宝箱触发）
        d.spawns.push_back(mkSpawn(EN_EYEGORE, 250, 315, 0));
        d.spawns.push_back(mkSpawn(EN_EYEGORE, 550, 315, 0));
        // 镜骷髅从大宝箱四周的镜面里依次扑出（全部在台前，基础弹有清晰射界）
        d.spawns.push_back(mkSpawn(EN_SKULL, 320, 386, 2, 0, -1, 12));
        d.spawns.push_back(mkSpawn(EN_SKULL, 480, 386, 2, 0, -1, 24));
        d.spawns.push_back(mkSpawn(EN_SKULL, 340, 436, 2, 0, -1, 36));
        d.spawns.push_back(mkSpawn(EN_SKULL, 460, 436, 2, 0, -1, 48));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 380, 240, 56, 2));
        d.props.push_back(mkProp(PROP_STAIRS, 400, 350, 82, 34, 2));
        d.props.push_back(mkProp(PROP_STATUE, 130, 180, 42, 58, 0));
        d.props.push_back(mkProp(PROP_STATUE, 670, 180, 42, 58, 0));
        d.props.push_back(mkProp(PROP_STATUE, 130, 460, 42, 58, 1));
        d.props.push_back(mkProp(PROP_STATUE, 670, 460, 42, 58, 1));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 140, 110, 60, 2));
        // 只保留台前上方两盏吊灯（视觉-only 精简：下方两盏与镜卫/骷髅/祭台争焦点）
        d.props.push_back(mkProp(PROP_CHANDELIER, 260, 260, 0, 0, 0));
        d.props.push_back(mkProp(PROP_CHANDELIER, 540, 260, 0, 0, 0));
        d.chest.present = 1; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1D] = d;
    }

    // ======================= 1F · 1E THE PRISM STAIR =========================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1E; d.floorNum = 1; d.code = "1E"; d.name = "THE PRISM STAIR";
        d.hint = "Glass blocks hang in the stairwell.";
        d.startX = 400; d.startY = 410;
        // 六块悬浮棱镜方柱
        addSolid(d, 260, 235, 64, 46);
        addSolid(d, 368, 235, 64, 46);
        addSolid(d, 476, 235, 64, 46);
        addSolid(d, 260, 345, 64, 46);
        addSolid(d, 368, 345, 64, 46);
        addSolid(d, 476, 345, 64, 46);
        d.doors.push_back(mkDoor(9, SIDE_W, 205, R_1D, DL_SEALED, "POT SWITCH"));
        d.doors.push_back(mkDoor(10, SIDE_W, 405, R_1D, DL_OPEN));
        d.doors.push_back(mkDoor(11, SIDE_E, 205, R_1F, DL_OPEN));
        d.doors.push_back(mkDoor(12, SIDE_E, 405, R_1G, DL_OPEN));
        d.doors.push_back(mkDoor(13, SIDE_S, 400, R_1L, DL_OPEN));
        d.spawns.push_back(mkSpawn(EN_POPO, 170, 290, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 630, 300, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 180, 450, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 620, 450, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 400, 160, 0));
        d.props.push_back(mkProp(PROP_STAIRS, 400, 490, 130, 62, 3));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 100, 120, 56, 3));
        d.props.push_back(mkProp(PROP_STATUE, 110, 180, 40, 54, 0));
        d.props.push_back(mkProp(PROP_STATUE, 690, 180, 40, 54, 0));
        d.props.push_back(mkProp(PROP_STATUE, 110, 470, 40, 54, 1));
        d.props.push_back(mkProp(PROP_STATUE, 690, 470, 40, 54, 1));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1E] = d;
    }

    // ======================= 1F · 1F THE FIRST ECHO ==========================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1F; d.floorNum = 1; d.code = "1F"; d.name = "THE FIRST ECHO";
        d.hint = "A wisp circles the altar. One urn hides a switch.";
        d.startX = 380; d.startY = 430;
        addSolid(d, 370, 150, 60, 36);
        addSolid(d, 140, 130, 38, 38);
        addSolid(d, 622, 130, 38, 38);
        addSolid(d, 140, 450, 38, 38);
        addSolid(d, 622, 450, 38, 38);
        d.doors.push_back(mkDoor(11, SIDE_W, 205, R_1E, DL_OPEN));
        d.doors.push_back(mkDoor(14, SIDE_S, 400, R_1G, DL_SEALED, "POT SWITCH"));
        // 五罐：四角 + 中央罐藏开关（原作：5 jars, middle jar hides switch）
        d.pots.push_back(mkPot(300, 255, 0, 0, -1));
        d.pots.push_back(mkPot(500, 255, 1, 1, -1));
        d.pots.push_back(mkPot(400, 345, 2, 0, 2));
        d.pots.push_back(mkPot(300, 440, 0, 1, -1));
        d.pots.push_back(mkPot(500, 440, 1, 0, -1));
        d.plates.push_back(mkPlate(400, 345, PL_UNDER_POT, LB_PAIR_14, 2, 0, 0));
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 280, 300, 0));
        d.props.push_back(mkProp(PROP_ALTAR, 400, 170, 84, 50, 1));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 112, 110, 48, 4));
        d.props.push_back(mkProp(PROP_BANNER, 190, 190, 36, 70, 0));
        d.props.push_back(mkProp(PROP_BANNER, 610, 190, 36, 70, 0));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1F] = d;
    }

    // ======================= 1F · 1G THE CHART ROOM ==========================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1G; d.floorNum = 1; d.code = "1G"; d.name = "THE CHART ROOM";
        d.hint = "Star charts of a palace that should not exist. The map waits above.";
        d.startX = 280; d.startY = 410;
        addSolid(d, 250, 180, 32, 32);
        addSolid(d, 250, 340, 32, 32);
        addSolid(d, 270, 84, 80, 26);    // 上层平台北沿装饰墙（中央留北门通道）
        addSolid(d, 450, 84, 200, 26);
        d.doors.push_back(mkDoor(12, SIDE_W, 405, R_1E, DL_OPEN));
        d.doors.push_back(mkDoor(14, SIDE_N, 400, R_1F, DL_SEALED, "POT SWITCH"));
        // 原作地图宝箱恢复：宫殿地图 + 能量触发碎片 1（双重奖励，保留 4 碎片体系）
        d.chest = mkChest(CHEST_MAP, 560, 168, 1, 0);
        d.props.push_back(mkProp(PROP_STAIRS, 500, 246, 112, 52, 4));
        d.props.push_back(mkProp(PROP_MOSAIC, 540, 360, 240, 150, 3));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 150, 130, 68, 5));
        d.props.push_back(mkProp(PROP_DISPLAY, 170, 220, 52, 72, 0));
        d.props.push_back(mkProp(PROP_DISPLAY, 690, 260, 52, 72, 0));
        d.props.push_back(mkProp(PROP_STATUE, 400, 470, 44, 58, 2));
        d.props.push_back(mkProp(PROP_CHANDELIER, 400, 300, 0, 0, 4));
        d.chest.present = 1; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1G] = d;
    }

    // ======================= 1F · 1H THE HALL OF ECHOES ======================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1H; d.floorNum = 1; d.code = "1H"; d.name = "THE HALL OF ECHOES";
        d.hint = "Four Stalfos. A voice waits in the lower glass.";
        d.startX = 400; d.startY = 460;
        // 南廊收窄（大钥匙门）
        addSolid(d, 300, 470, 60, 70);
        addSolid(d, 440, 470, 60, 70);
        // 中央长镜台 + 两侧短柱
        addSolid(d, 330, 250, 140, 36);
        addSolid(d, 230, 350, 46, 26);
        addSolid(d, 524, 350, 46, 26);
        d.doors.push_back(mkDoor(7, SIDE_E, 205, R_1D, DL_SEALED, "POT SWITCH"));
        d.doors.push_back(mkDoor(8, SIDE_E, 405, R_1D, DL_OPEN));
        d.doors.push_back(mkDoor(15, SIDE_W, 300, R_1K, DL_ONE_WAY, "ONE-WAY MIRROR"));
        d.doors.push_back(mkDoor(16, SIDE_W, 430, R_1J, DL_OPEN));
        d.doors.push_back(mkDoor(17, SIDE_S, 400, R_1N, DL_BIG_KEY, "BIG KEY"));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 200, 185, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 600, 185, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 200, 420, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 600, 330, 0));
        d.props.push_back(mkProp(PROP_TELEPATHY, 620, 430, 36, 36, 0));
        d.props.push_back(mkProp(PROP_STAIRS, 400, 498, 108, 54, 5));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 130, 130, 64, 6));
        // 贴墙壁柱（视觉：与顶墙相接；不挡路）
        d.props.push_back(mkProp(PROP_PILLAR, 150, 112, 28, 60, 0));
        d.props.push_back(mkProp(PROP_PILLAR, 650, 112, 28, 60, 0));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 620, 440, 70, 44, 7));
        d.props.push_back(mkProp(PROP_BANNER, 290, 190, 34, 64, 1));
        d.props.push_back(mkProp(PROP_BANNER, 510, 190, 34, 64, 1));
        d.props.push_back(mkProp(PROP_CHANDELIER, 400, 320, 0, 0, 5));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 1; d.clearLock = 0;
        rooms[R_1H] = d;
    }

    // ======================= 1F · 1J THE SILENT ROOM =========================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1J; d.floorNum = 1; d.code = "1J"; d.name = "THE SILENT ROOM";
        d.hint = "The mirrors remember what you did.";
        d.startX = 714; d.startY = 430;
        addSolid(d, 300, 300, 72, 44);   // 偏西的祭台，留出东门→北门的直线通路
        addSolid(d, 140, 140, 52, 42);
        addSolid(d, 608, 140, 52, 42);
        addSolid(d, 140, 470, 52, 42);
        addSolid(d, 608, 470, 52, 42);
        d.doors.push_back(mkDoor(16, SIDE_E, 430, R_1H, DL_OPEN));
        d.doors.push_back(mkDoor(18, SIDE_N, 400, R_1K, DL_SEALED, "STALFOS SEAL"));
        // 伏击：4 Stalfos（group 1）；首入封闭，清场后北门开启
        d.spawns.push_back(mkSpawn(EN_STALFOS, 220, 220, 1, 0, -1, 10));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 580, 220, 1, 0, -1, 24));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 240, 400, 1, 0, -1, 38));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 560, 400, 1, 0, -1, 52));
        d.pots.push_back(mkPot(180, 195, 0, 1, -1));
        d.pots.push_back(mkPot(620, 195, 1, 0, -1));
        d.pots.push_back(mkPot(180, 445, 2, 0, -1));
        d.pots.push_back(mkPot(620, 445, 0, 1, -1));
        d.props.push_back(mkProp(PROP_ALTAR, 336, 322, 82, 56, 2));
        d.props.push_back(mkProp(PROP_BONES, 180, 470, 70, 44, 0));
        d.props.push_back(mkProp(PROP_BONES, 620, 470, 70, 44, 1));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 140, 120, 64, 8));
        d.props.push_back(mkProp(PROP_BONES, 620, 320, 60, 36, 2));
        d.props.push_back(mkProp(PROP_BONES, 180, 320, 60, 36, 3));
        d.props.push_back(mkProp(PROP_CHANDELIER, 400, 230, 0, 0, 7));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 18;
        rooms[R_1J] = d;
    }

    // ======================= 1F · 1K THE COMPASS CHAMBER =====================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1K; d.floorNum = 1; d.code = "1K"; d.name = "THE COMPASS CHAMBER";
        d.hint = "An astrolabe of black glass turns above the compass.";
        d.startX = 400; d.startY = 500;
        addSolid(d, 360, 140, 80, 48);
        addSolid(d, 220, 240, 34, 34);
        addSolid(d, 546, 240, 34, 34);
        addSolid(d, 220, 400, 34, 34);
        addSolid(d, 546, 400, 34, 34);
        d.doors.push_back(mkDoor(15, SIDE_E, 300, R_1H, DL_OPEN));
        d.doors.push_back(mkDoor(18, SIDE_S, 400, R_1J, DL_SEALED, "STALFOS SEAL"));
        // 原作罗盘宝箱恢复：罗盘 + 能量触发碎片 2（双重奖励，保留 4 碎片体系）
        d.chest = mkChest(CHEST_COMPASS, 400, 164, 2, 0);
        d.props.push_back(mkProp(PROP_STAIRS, 400, 490, 112, 54, 6));
        d.props.push_back(mkProp(PROP_ALTAR, 400, 120, 100, 46, 3));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 100, 130, 44, 9));
        d.props.push_back(mkProp(PROP_DISPLAY, 150, 310, 46, 64, 1));
        d.props.push_back(mkProp(PROP_DISPLAY, 650, 310, 46, 64, 1));
        d.chest.present = 1; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1K] = d;
    }

    // ======================= 1F · 1L THE DARK GALLERY ========================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1L; d.floorNum = 1; d.code = "1L"; d.name = "THE DARK GALLERY";
        d.hint = "Dark glass. Something moves behind the reflections.";
        d.startX = 400; d.startY = 160;
        addSolid(d, 240, 200, 36, 36);
        addSolid(d, 524, 200, 36, 36);
        addSolid(d, 240, 420, 36, 36);
        addSolid(d, 524, 420, 36, 36);
        addSolid(d, 370, 280, 60, 40);
        d.doors.push_back(mkDoor(5, SIDE_W, 300, R_1C, DL_SMALL_KEY, "SMALL KEY"));
        d.doors.push_back(mkDoor(20, SIDE_E, 300, R_1M, DL_SEALED, "FLOOR TILE"));
        d.doors.push_back(mkDoor(13, SIDE_N, 400, R_1E, DL_OPEN));
        // 右侧门附近的地砖：踩下开启 1M
        d.plates.push_back(mkPlate(618, 300, PL_FLOOR, LB_PAIR_20, -1, 0, 1));
        d.spawns.push_back(mkSpawn(EN_POPO, 220, 300, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 580, 430, 0));
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 300, 430, 0));
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 520, 220, 0));
        d.props.push_back(mkProp(PROP_STAIRS, 400, 120, 110, 50, 7));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 210, 120, 70, 10));
        // 可踏镜池（视觉：地面镜池；不挡路、不覆盖 618,300 地砖）
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 150, 430, 64, 100, 11));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 650, 430, 64, 100, 11));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 300, 180, 80, 4));
        d.props.push_back(mkProp(PROP_CHANDELIER, 400, 360, 0, 0, 9));
        d.chest.present = 0; d.floorShard = 0; d.dark = 1; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1L] = d;
    }

    // ======================= 1F · 1M THE URN GALLERY =========================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1M; d.floorNum = 1; d.code = "1M"; d.name = "THE URN GALLERY";
        d.hint = "Eight glass urns. One holds a key.";
        d.startX = 110; d.startY = 300;
        addSolid(d, 150, 150, 36, 36);
        addSolid(d, 614, 150, 36, 36);
        addSolid(d, 150, 450, 36, 36);
        addSolid(d, 614, 450, 36, 36);
        addSolid(d, 300, 130, 200, 36);
        d.doors.push_back(mkDoor(20, SIDE_W, 300, R_1L, DL_SEALED, "FLOOR TILE"));
        // 8 罐：东墙最上方的罐（索引 3）藏小钥匙；1/6 掉心
        d.pots.push_back(mkPot(220, 220, 0, 0, -1));
        d.pots.push_back(mkPot(330, 220, 1, 1, -1));
        d.pots.push_back(mkPot(470, 220, 2, 1, -1));
        d.pots.push_back(mkPot(580, 220, 0, 2, -1));
        d.pots.push_back(mkPot(220, 390, 1, 0, -1));
        d.pots.push_back(mkPot(330, 390, 0, 0, -1));
        d.pots.push_back(mkPot(470, 390, 2, 1, -1));
        d.pots.push_back(mkPot(580, 390, 1, 0, -1));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 260, 300, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 540, 300, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 400, 180, 0));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 105, 130, 44, 12));
        d.props.push_back(mkProp(PROP_DISPLAY, 170, 300, 48, 70, 2));
        d.props.push_back(mkProp(PROP_DISPLAY, 630, 300, 48, 70, 2));
        d.props.push_back(mkProp(PROP_CHANDELIER, 400, 300, 0, 0, 10));
        d.props.push_back(mkProp(PROP_BANNER, 400, 150, 36, 60, 2));
        d.chest.present = 0; d.floorShard = 0; d.dark = 1; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1M] = d;
    }

    // ======================= 1F · 1N THE VAULT OF THE BIG KEY ================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1N; d.floorNum = 1; d.code = "1N"; d.name = "THE VAULT OF THE BIG KEY";
        d.hint = "Bubbles guard the empty tile. Clear the rest.";
        d.startX = 560; d.startY = 300;
        addSolid(d, 300, 84, 56, 70);
        addSolid(d, 444, 84, 56, 70);
        addSolid(d, 350, 280, 100, 60);
        addSolid(d, 160, 150, 34, 34);
        addSolid(d, 606, 150, 34, 34);
        addSolid(d, 160, 430, 34, 34);
        addSolid(d, 606, 430, 34, 34);
        d.doors.push_back(mkDoor(4, SIDE_E, 300, R_1C, DL_OPEN));
        d.doors.push_back(mkDoor(17, SIDE_N, 400, R_1H, DL_BIG_KEY, "BIG KEY"));
        // 清场后大钥匙箱落在中央
        d.chest = mkChest(CHEST_BIGKEY, 400, 300, 0, 1);
        d.plates.push_back(mkPlate(400, 370, PL_MIRROR_GLYPH, 0, -1, 0, 1));   // 清场后踩下才落箱（台前地砖）
        d.spawns.push_back(mkSpawn(EN_POPO, 210, 230, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 590, 430, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 230, 420, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 570, 230, 0));
        d.spawns.push_back(mkSpawn(EN_EYEGORE, 400, 190, 0));
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 350, 250, 0));
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 450, 250, 0));
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 350, 356, 0));
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 450, 356, 0));
        d.pots.push_back(mkPot(210, 310, 0, 1, -1));
        d.pots.push_back(mkPot(590, 310, 1, 1, -1));
        d.props.push_back(mkProp(PROP_ALTAR, 400, 265, 110, 64, 4));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 360, 240, 90, 5));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 125, 130, 58, 13));
        d.props.push_back(mkProp(PROP_STATUE, 110, 190, 42, 58, 3));
        d.props.push_back(mkProp(PROP_STATUE, 690, 190, 42, 58, 3));
        d.props.push_back(mkProp(PROP_STATUE, 110, 400, 42, 58, 3));
        d.props.push_back(mkProp(PROP_STATUE, 690, 400, 42, 58, 3));
        d.props.push_back(mkProp(PROP_BANNER, 270, 150, 36, 64, 3));
        d.props.push_back(mkProp(PROP_BANNER, 530, 150, 36, 64, 3));
        d.chest.present = 1; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1N] = d;
    }

    // ======================= 1F · 1O THE CANDLELIT DARK ======================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1O; d.floorNum = 1; d.code = "1O"; d.name = "THE CANDLELIT DARK";
        d.hint = "Light the braziers. One Eyegore carries a key.";
        d.startX = 400; d.startY = 500;
        addSolid(d, 370, 230, 60, 40);  // 中央暗镜
        addSolid(d, 170, 160, 38, 38);
        addSolid(d, 592, 160, 38, 38);
        addSolid(d, 170, 446, 38, 38);
        addSolid(d, 592, 446, 38, 38);
        d.doors.push_back(mkDoor(6, SIDE_S, 400, R_1D, DL_OPEN));
        d.doors.push_back(mkDoor(21, SIDE_E, 300, R_1P, DL_OPEN));
        d.doors.push_back(mkDoor(22, SIDE_W, 300, R_2A, DL_SMALL_KEY, "SMALL KEY"));
        d.braziers.push_back(mkBrazier(230, 200));
        d.braziers.push_back(mkBrazier(570, 200));
        d.braziers.push_back(mkBrazier(230, 420));
        d.braziers.push_back(mkBrazier(570, 420));
        d.spawns.push_back(mkSpawn(EN_POPO, 190, 300, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 610, 330, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 300, 450, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 500, 450, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 300, 170, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 500, 170, 0));
        // 持钥匙的镜卫：金色独眼；另一只普通镜卫
        d.spawns.push_back(mkSpawn(EN_EYEGORE, 400, 170, 0, 1));
        d.spawns.push_back(mkSpawn(EN_EYEGORE, 590, 390, 0, 0));
        d.props.push_back(mkProp(PROP_ALTAR, 400, 250, 100, 56, 5));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 120, 140, 56, 14));
        d.props.push_back(mkProp(PROP_STATUE, 120, 250, 40, 56, 4));
        d.props.push_back(mkProp(PROP_STATUE, 680, 250, 40, 56, 4));
        d.props.push_back(mkProp(PROP_CHAIN, 160, 300, 0, 0, 0));
        d.props.push_back(mkProp(PROP_CHAIN, 640, 300, 0, 0, 0));
        d.chest.present = 0; d.floorShard = 0; d.dark = 1; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1O] = d;
    }

    // ======================= 1F · 1P THE TREASURY OF LIGHT ===================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_1P; d.floorNum = 1; d.code = "1P"; d.name = "THE TREASURY OF LIGHT";
        d.hint = "Eighteen blue motes circle one last shard.";
        d.startX = 120; d.startY = 300;
        addSolid(d, 378, 220, 44, 44);
        addSolid(d, 200, 150, 46, 34);
        addSolid(d, 554, 150, 46, 34);
        addSolid(d, 200, 446, 46, 34);
        addSolid(d, 554, 446, 46, 34);
        d.doors.push_back(mkDoor(21, SIDE_W, 300, R_1O, DL_OPEN));
        // 原 18 蓝卢比 → 1 枚能量触发碎片（基座下悬浮）
        d.floorShard = 1; d.floorShardX = 400; d.floorShardY = 326;
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 270, 300, 0));
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 560, 360, 0));
        d.props.push_back(mkProp(PROP_PEDESTAL, 400, 242, 60, 58, 0));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 120, 140, 58, 15));
        d.props.push_back(mkProp(PROP_DISPLAY, 150, 300, 46, 70, 3));
        d.props.push_back(mkProp(PROP_DISPLAY, 650, 300, 46, 70, 3));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 326, 190, 110, 6));
        d.chest.present = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_1P] = d;
    }

    // ======================= 2F · 2A THE UPPER LANDING =======================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_2A; d.floorNum = 2; d.code = "2A"; d.name = "THE UPPER LANDING";
        d.hint = "Four statues watch the landing. One urn hides a switch.";
        d.startX = 714; d.startY = 300;
        addSolid(d, 208, 176, 44, 44);
        addSolid(d, 548, 176, 44, 44);
        addSolid(d, 208, 430, 44, 44);
        addSolid(d, 548, 430, 44, 44);
        addSolid(d, 380, 270, 40, 40);
        d.doors.push_back(mkDoor(22, SIDE_E, 300, R_1O, DL_SMALL_KEY, "SMALL KEY"));
        d.doors.push_back(mkDoor(23, SIDE_W, 300, R_2B, DL_SEALED, "POT SWITCH"));
        d.pots.push_back(mkPot(430, 350, 0, 0, -1));
        d.pots.push_back(mkPot(510, 350, 1, 0, -1));
        d.pots.push_back(mkPot(430, 440, 2, 0, 2));    // 西南罐藏开关
        d.pots.push_back(mkPot(510, 440, 0, 1, -1));
        d.plates.push_back(mkPlate(430, 440, PL_UNDER_POT, LB_PAIR_23, 2, 0, 0));
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 300, 300, 0));
        d.spawns.push_back(mkSpawn(EN_BUBBLE, 600, 230, 0));
        d.props.push_back(mkProp(PROP_STATUE, 230, 198, 40, 54, 5));
        d.props.push_back(mkProp(PROP_STATUE, 570, 198, 40, 54, 5));
        d.props.push_back(mkProp(PROP_STATUE, 230, 452, 40, 54, 5));
        d.props.push_back(mkProp(PROP_STATUE, 570, 452, 40, 54, 5));
        d.props.push_back(mkProp(PROP_ALTAR, 400, 290, 72, 56, 6));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 130, 140, 58, 16));
        d.props.push_back(mkProp(PROP_STAIRS, 660, 150, 100, 48, 8));
        d.props.push_back(mkProp(PROP_CHANDELIER, 400, 220, 0, 0, 14));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_2A] = d;
    }

    // ======================= 2F · 2B THE SENTINEL FLOOR ======================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_2B; d.floorNum = 2; d.code = "2B"; d.name = "THE SENTINEL FLOOR";
        d.hint = "Four tiles. Three sentinels. One of them opens the way.";
        d.startX = 714; d.startY = 300;
        addSolid(d, 160, 140, 36, 36);
        addSolid(d, 604, 140, 36, 36);
        addSolid(d, 160, 460, 36, 36);
        addSolid(d, 604, 460, 36, 36);
        addSolid(d, 376, 290, 48, 48);
        d.doors.push_back(mkDoor(23, SIDE_E, 300, R_2A, DL_SEALED, "POT SWITCH"));
        d.doors.push_back(mkDoor(24, SIDE_W, 300, R_2C, DL_SEALED, "TRUE TILE"));
        // 地板：0 南（正确）；1 西（陷阱）；2 东（陷阱）；3 北（陷阱）
        d.plates.push_back(mkPlate(400, 430, PL_MIRROR_GLYPH, LB_PAIR_24, -1, 0, 1));
        d.plates.push_back(mkPlate(240, 300, PL_MIRROR_GLYPH, 0, -1, 1, 0));
        d.plates.push_back(mkPlate(560, 300, PL_MIRROR_GLYPH, 0, -1, 1, 0));
        d.plates.push_back(mkPlate(400, 175, PL_MIRROR_GLYPH, 0, -1, 1, 0));
        // 3 只镜卫站在 3 块地板上；北侧第 4 块是空的后方地砖
        d.spawns.push_back(mkSpawn(EN_EYEGORE, 400, 430, 0, 0, 0));
        d.spawns.push_back(mkSpawn(EN_EYEGORE, 240, 300, 0, 0, 1));
        d.spawns.push_back(mkSpawn(EN_EYEGORE, 560, 300, 0, 0, 2));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 300, 260, 140, 7));
        d.props.push_back(mkProp(PROP_STATUE, 110, 220, 40, 54, 6));
        d.props.push_back(mkProp(PROP_STATUE, 690, 220, 40, 54, 6));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 125, 140, 58, 17));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_2B] = d;
    }

    // ======================= 2F · 2C THE UPPER GALLERY =======================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_2C; d.floorNum = 2; d.code = "2C"; d.name = "THE UPPER GALLERY";
        d.hint = "The orbs roll faster up here. One glyph is true.";
        d.startX = 714; d.startY = 300;
        addSolid(d, 350, 285, 100, 60);
        addSolid(d, 120, 130, 40, 40);
        addSolid(d, 640, 130, 40, 40);
        d.doors.push_back(mkDoor(24, SIDE_E, 300, R_2B, DL_SEALED, "TRUE TILE"));
        d.doors.push_back(mkDoor(25, SIDE_W, 300, R_2D, DL_SEALED, "TRUE GLYPH"));
        d.tracks.push_back(mkTrack(250, 92, 708, 2.9, 2, 13, 0.15, 0));
        d.tracks.push_back(mkTrack(400, 92, 708, -3.1, 2, 13, 0.60, 0));
        d.tracks.push_back(mkTrack(400, 92, 708, 2.0, 1, 29, 0.20, 1));
        // 0 左上（正确，指向西出口）；1 右下（陷阱）；2 上中（陷阱）
        d.plates.push_back(mkPlate(178, 170, PL_MIRROR_GLYPH, LB_PAIR_25, -1, 0, 1));
        d.plates.push_back(mkPlate(624, 478, PL_MIRROR_GLYPH, 0, -1, 1, 0));
        d.plates.push_back(mkPlate(400, 165, PL_MIRROR_GLYPH, 0, -1, 1, 0));
        d.props.push_back(mkProp(PROP_ALTAR, 400, 315, 84, 50, 7));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 315, 130, 80, 8));
        d.props.push_back(mkProp(PROP_STAIRS, 360, 480, 110, 48, 9));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 110, 140, 52, 18));
        d.props.push_back(mkProp(PROP_STATUE, 100, 220, 40, 54, 7));
        d.props.push_back(mkProp(PROP_STATUE, 700, 220, 40, 54, 7));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 0;
        rooms[R_2C] = d;
    }

    // ======================= 2F · 2D THE CRIMSON WATCH =======================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_2D; d.floorNum = 2; d.code = "2D"; d.name = "THE CRIMSON WATCH";
        d.hint = "A crimson Eyegore. Bullets will not touch it.";
        d.startX = 714; d.startY = 300;
        addSolid(d, 300, 84, 56, 70);
        addSolid(d, 444, 84, 56, 70);
        addSolid(d, 240, 452, 82, 36);
        addSolid(d, 478, 452, 82, 36);
        d.doors.push_back(mkDoor(25, SIDE_E, 300, R_2C, DL_SEALED, "TRUE GLYPH"));
        d.doors.push_back(mkDoor(26, SIDE_N, 400, R_2E, DL_SEALED, "CLEAR THE ROOM"));
        d.pots.push_back(mkPot(170, 452, 0, 1, -1));
        d.pots.push_back(mkPot(630, 452, 1, 1, -1));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 240, 200, 0));
        d.spawns.push_back(mkSpawn(EN_STALFOS, 560, 200, 0));
        d.spawns.push_back(mkSpawn(EN_RED_EYEGORE, 400, 310, 0));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 175, 220, 84, 9));
        d.props.push_back(mkProp(PROP_STATUE_KNIGHT, 130, 220, 44, 62, 0));
        d.props.push_back(mkProp(PROP_STATUE_KNIGHT, 670, 220, 44, 62, 0));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 120, 140, 58, 19));
        d.props.push_back(mkProp(PROP_BANNER, 290, 150, 36, 64, 4));
        d.props.push_back(mkProp(PROP_BANNER, 510, 150, 36, 64, 4));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 26;
        rooms[R_2D] = d;
    }

    // ======================= 2F · 2E THE LAST MIRROR ========================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_2E; d.floorNum = 2; d.code = "2E"; d.name = "THE LAST MIRROR";
        d.hint = "Six Popos. Two crimson sentinels. The last door waits.";
        d.startX = 400; d.startY = 500;
        addSolid(d, 300, 84, 56, 70);
        addSolid(d, 444, 84, 56, 70);
        addSolid(d, 228, 190, 32, 32);
        addSolid(d, 540, 190, 32, 32);
        addSolid(d, 228, 360, 32, 32);
        addSolid(d, 540, 360, 32, 32);
        d.doors.push_back(mkDoor(26, SIDE_S, 400, R_2D, DL_SEALED, "CLEAR THE ROOM"));
        d.doors.push_back(mkDoor(27, SIDE_N, 400, R_2F, DL_SEALED, "CLEAR THE ROOM"));
        d.pots.push_back(mkPot(160, 486, 0, 1, -1));
        d.pots.push_back(mkPot(240, 486, 1, 1, -1));
        d.pots.push_back(mkPot(560, 486, 2, 1, -1));
        d.pots.push_back(mkPot(640, 486, 0, 1, -1));
        d.pots.push_back(mkPot(160, 420, 1, 1, -1));
        d.pots.push_back(mkPot(640, 420, 2, 1, -1));
        d.spawns.push_back(mkSpawn(EN_POPO, 180, 170, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 620, 170, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 180, 310, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 620, 310, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 300, 430, 0));
        d.spawns.push_back(mkSpawn(EN_POPO, 500, 430, 0));
        d.spawns.push_back(mkSpawn(EN_RED_EYEGORE, 320, 260, 0));
        d.spawns.push_back(mkSpawn(EN_RED_EYEGORE, 480, 260, 0));
        d.props.push_back(mkProp(PROP_STATUE_KNIGHT, 120, 160, 44, 62, 1));
        d.props.push_back(mkProp(PROP_STATUE_KNIGHT, 680, 160, 44, 62, 1));
        d.props.push_back(mkProp(PROP_STATUE_KNIGHT, 120, 390, 44, 62, 1));
        d.props.push_back(mkProp(PROP_STATUE_KNIGHT, 680, 390, 44, 62, 1));
        d.props.push_back(mkProp(PROP_MIRROR_PANEL, 400, 120, 150, 58, 20));
        d.props.push_back(mkProp(PROP_BANNER, 280, 155, 36, 64, 5));
        d.props.push_back(mkProp(PROP_BANNER, 520, 155, 36, 64, 5));
        d.props.push_back(mkProp(PROP_CHANDELIER, 400, 290, 0, 0, 18));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 500, 130, 60, 10));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 0; d.telepathy = 0; d.clearLock = 27;
        rooms[R_2E] = d;
    }

    // ======================= 2F · 2F THE LOOKING-GLASS ======================
    {
        Ch3RoomDef d = Ch3RoomDef();
        d.id = R_2F; d.floorNum = 2; d.code = "2F"; d.name = "THE LOOKING-GLASS";
        d.hint = "The great mirror waits at the end of the hall.";
        d.startX = 400; d.startY = 500;
        // 大镜基座 + 四角镜柱
        addSolid(d, 300, 84, 200, 62);
        addSolid(d, 150, 180, 40, 40);
        addSolid(d, 610, 180, 40, 40);
        addSolid(d, 150, 430, 40, 40);
        addSolid(d, 610, 430, 40, 40);
        d.doors.push_back(mkDoor(27, SIDE_S, 400, R_2E, DL_SEALED, "BOSS SEAL"));
        d.props.push_back(mkProp(PROP_MIRROR_MAIN, 400, 150, 240, 150, 0));
        d.props.push_back(mkProp(PROP_MOSAIC, 400, 350, 300, 190, 11));
        d.props.push_back(mkProp(PROP_STATUE_KNIGHT, 120, 160, 44, 62, 2));
        d.props.push_back(mkProp(PROP_STATUE_KNIGHT, 680, 160, 44, 62, 2));
        d.props.push_back(mkProp(PROP_STATUE_KNIGHT, 120, 410, 44, 62, 2));
        d.props.push_back(mkProp(PROP_STATUE_KNIGHT, 680, 410, 44, 62, 2));
        d.props.push_back(mkProp(PROP_CHANDELIER, 230, 300, 0, 0, 19));
        d.props.push_back(mkProp(PROP_CHANDELIER, 570, 300, 0, 0, 19));
        d.props.push_back(mkProp(PROP_CHANDELIER, 400, 250, 0, 0, 20));
        d.chest.present = 0; d.floorShard = 0; d.dark = 0; d.bossRoom = 1; d.telepathy = 0; d.clearLock = 0;
        rooms[R_2F] = d;
    }
}

inline const std::vector<Ch3RoomDef>& roomDefs() {
    static std::vector<Ch3RoomDef> rooms;
    if (rooms.empty()) buildRooms(rooms);
    return rooms;
}

inline const Ch3RoomDef& roomDef(int id) {
    const std::vector<Ch3RoomDef>& r = roomDefs();
    if (id < 0 || id >= (int)r.size()) return r[0];
    return r[id];
}

inline int findDoorIndex(int roomId, int pairId) {
    const Ch3RoomDef& rd = roomDef(roomId);
    for (size_t i = 0; i < rd.doors.size(); ++i)
        if (rd.doors[i].pairId == pairId) return (int)i;
    return -1;
}

inline const Ch3DoorDef* findDoor(int roomId, int pairId) {
    int idx = findDoorIndex(roomId, pairId);
    if (idx < 0) return nullptr;
    return &roomDef(roomId).doors[idx];
}

// 是否处于「1J 伏击封门」状态
inline bool ambushSealsDoor(int roomId, int pairId, const Ch3RoomState& rs) {
    return roomId == R_1J && pairId == LB_PAIR_16 && rs.ambushStarted && !rs.cleared;
}

// 门是否可从当前房间通过
inline bool doorPassable(int roomId, const Ch3DoorDef& door, const Ch3RoomState& rs, unsigned int openLocks) {
    if (roomId == R_2F && door.pairId == LB_PAIR_27) return false;   // Boss 房南门进入后封闭
    if (ambushSealsDoor(roomId, door.pairId, rs)) return false;
    if (door.lock == DL_OPEN) return true;
    if (door.lock == DL_ONE_WAY) return false;
    return ((openLocks >> door.pairId) & 1u) != 0u;
}

// 门在美术上的状态：0 开 / 1 小钥匙锁 / 2 大钥匙锁 / 3 机关封闭 / 4 单向镜缝 / 5 伏击/Boss 封门
inline int doorArtState(int roomId, const Ch3DoorDef& door, const Ch3RoomState& rs, unsigned int openLocks) {
    if (roomId == R_2F && door.pairId == LB_PAIR_27) return 5;
    if (ambushSealsDoor(roomId, door.pairId, rs)) return 5;
    if (openLocks & (1u << door.pairId)) return 0;
    if (door.lock == DL_OPEN) return 0;
    if (door.lock == DL_SMALL_KEY) return 1;
    if (door.lock == DL_BIG_KEY) return 2;
    if (door.lock == DL_ONE_WAY) return 4;
    return 3;
}

// 进入某房间时，从对侧门的门内位置出生（离墙 30px）
inline void doorSpawnPos(const Ch3DoorDef& door, double& px, double& py) {
    switch (door.side) {
        case SIDE_N: px = door.pos; py = PLAY_T + 32.0; break;
        case SIDE_S: px = door.pos; py = PLAY_B - 32.0; break;
        case SIDE_W: px = PLAY_L + 32.0; py = door.pos; break;
        case SIDE_E: px = PLAY_R - 32.0; py = door.pos; break;
        default: px = 400; py = 300; break;
    }
}

// 触发某扇门的通过（用于门内返回：返回 pairId + 出生位置）
inline bool doorTriggerHit(const Ch3DoorDef& door, double px, double py, double margin = 13.0) {
    const double halfW = 26.0;
    switch (door.side) {
        case SIDE_N: return py <= PLAY_T + margin && std::fabs(px - door.pos) <= halfW;
        case SIDE_S: return py >= PLAY_B - margin && std::fabs(px - door.pos) <= halfW;
        case SIDE_W: return px <= PLAY_L + margin && std::fabs(py - door.pos) <= halfW;
        case SIDE_E: return px >= PLAY_R - margin && std::fabs(py - door.pos) <= halfW;
        default: return false;
    }
}

} // namespace ch3
