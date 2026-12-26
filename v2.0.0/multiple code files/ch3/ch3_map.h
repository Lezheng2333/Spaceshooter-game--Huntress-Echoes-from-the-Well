#pragma once
#ifndef CH3_MAP_H
#define CH3_MAP_H

// ============================================================================
// ch3_map.h — Chapter 3 "THE GLASS PALACE" · Palace Map + Compass UI
//
//   Header-only, read-only, deterministic rendering + objective solver:
//     · ch3map::compute(Model&)        fills marks/target/path/guidance
//     · ch3map::drawMap(r, font, m)    full 800x600 TAB map overlay (own scrim)
//     · ch3map::drawHud(r, font, m)    top-band [TAB] MAP + compass chips,
//                                      in-world golden wayfinder, ping toast
//
//   WIRING (lead):
//     1. build Ch3MapModel from Ch3View + Ch3RoomState[ROOM_COUNT] every frame:
//          model.view = &view; model.states = <rooms array ptr>;
//          model.hasMap = hasMap; model.hasCompass = hasCompass;
//          model.bossDefeated = boss.defeated != 0;
//          model.pingTimer = mapPingTimer;
//        ch3map::compute(model);
//     2. after ch3art::drawGame(r, font, view):
//          if (mapOpen) ch3map::drawMap(r, font, model);   // opaque scrim, draws on top
//          else         ch3map::drawHud(r, font, model);   // exploration HUD widgets only
//     3. drawHud self-gates to view->phase == PH_EXPLORE && !dialogueBlocked.
//
//   MAP ART: cut-corner obsidian glass, rose-gold fittings, cyan keylight,
//   amber = objective / target, crimson = seal/hazard, violet = one-way echo.
//   COMPASS: objective marks + target banner + BFS route + compass rose needle
//   + in-world wayfinder (door chevrons / in-room hover ring) + room ping toast.
//   WITHOUT COMPASS: layout / visited / current / doors / legend only; the
//   compass layer (marks, path, target, needle, wayfinder) is off.
//   2B/2C neutrality: compute() never reads plates; no objective lives in
//   2B/2C; wayfinder only ever points at rooms/doors or the listed objectives.
// ============================================================================

#include <SDL.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>

#include "../font.h"
#include "../renderer.h"
#include "ch3_types.h"
#include "ch3_rooms.h"
#include "ch3_paint.h"

namespace ch3map {

using namespace ch3paint;

// ---- objective mark bits (Model.markMask[room]) -----------------------------
enum MarkBit {
    MK_CHEST    = 1 << 0,   // 1C shard chest
    MK_MAP      = 1 << 1,   // 1G map chest (Palace Map + shard 1)
    MK_COMPASS  = 1 << 2,   // 1K compass chest (Compass + shard 2)
    MK_BIGKEY   = 1 << 3,   // 1N big-key chest
    MK_BIGCHEST = 1 << 4,   // 1D prism-cannon big chest
    MK_SMALLKEY = 1 << 5,   // 1M key urn / 1O key bearer
    MK_SHARD    = 1 << 6,   // 1P floor shard (shard index 3)
    MK_BOSS     = 1 << 7    // 2F Mirror Bryssa
};

// targetKind values (Model.targetKind)
enum TargetKind {
    TK_NONE = 0,
    TK_MAP,
    TK_COMPASS,
    TK_SMALLKEY,
    TK_BIGKEY,
    TK_CANNON,
    TK_CHEST,
    TK_SHARD,
    TK_BOSS
};

// guideMode values (Model.guideMode)
enum GuideMode {
    GM_NONE  = 0,   // no compass / not computed
    GM_DOOR  = 1,   // guide to the first door on the route
    GM_ROOM  = 2,   // objective is in the current room
    GM_CLEAR = 3    // nothing remains
};

// ---- Model (exact contract) -------------------------------------------------
struct Model {
    const ch3::Ch3View* view = nullptr;          // roomId, player, pickups, openLocks, keys, flags, animTimer, phase, dialogueBlocked
    const ch3::Ch3RoomState* states = nullptr;   // array [ch3::ROOM_COUNT]
    int hasMap = 0;
    int hasCompass = 0;
    int bossDefeated = 0;
    int pingTimer = 0;                           // frames remaining for compass room ping toast

    // computed by compute():
    int markMask[ch3::ROOM_COUNT];               // active objective marks per room (bits)
    int targetRoom = -1;
    int targetKind = 0;
    unsigned int pathMask = 0;                   // rooms on shortest path current -> target (includes endpoints)
    int guideMode = 0;                           // 0 none, 1 door in current room, 2 object in current room, 3 all clear
    int guideSide = 0;                           // ch3::SIDE_* for mode 1
    double guideX = 0, guideY = 0;               // inside-playfield guide point
    const char* guideLabel = "";                 // "1D" (door mode) or "PALACE MAP" / "COMPASS" / ... (room mode)
    int targetMark = 0;                          // primary mark bit of target

    Model() {
        for (int i = 0; i < ch3::ROOM_COUNT; ++i) markMask[i] = 0;
    }
};

// ============================================================================
//  LAYOUT — static floor-plan boxes for the 21 rooms (800x600 overlay)
//    1F panel  : x 48..568, y 130..516   (tiles 92x60; cols 56/159/262/365/468,
//                                         rows 160/230/300/370/440)
//    2F panel  : x 578..752, y 130..516  (tiles 148x48; x 590, rows 158..448)
// ============================================================================
struct Box { int x, y, w, h; };

static inline Box roomBox(int rid) {
    switch (rid) {
        case ch3::R_1K: return Box{56, 160, 92, 60};
        case ch3::R_1J: return Box{56, 230, 92, 60};
        case ch3::R_1H: return Box{159, 230, 92, 60};
        case ch3::R_1N: return Box{159, 300, 92, 60};
        case ch3::R_1O: return Box{262, 160, 92, 60};
        case ch3::R_1D: return Box{262, 230, 92, 60};
        case ch3::R_1C: return Box{262, 300, 92, 60};
        case ch3::R_1B: return Box{262, 370, 92, 60};
        case ch3::R_1A: return Box{262, 440, 92, 60};
        case ch3::R_1P: return Box{365, 160, 92, 60};
        case ch3::R_1E: return Box{365, 230, 92, 60};
        case ch3::R_1L: return Box{365, 300, 92, 60};
        case ch3::R_1M: return Box{468, 300, 92, 60};
        case ch3::R_1F: return Box{468, 160, 92, 60};
        case ch3::R_1G: return Box{468, 230, 92, 60};
        case ch3::R_2A: return Box{590, 158, 148, 48};
        case ch3::R_2B: return Box{590, 216, 148, 48};
        case ch3::R_2C: return Box{590, 274, 148, 48};
        case ch3::R_2D: return Box{590, 332, 148, 48};
        case ch3::R_2E: return Box{590, 390, 148, 48};
        case ch3::R_2F: return Box{590, 448, 148, 48};
        default: return Box{56, 160, 92, 60};
    }
}

// 1F stairs/portal plate to 2F (pair 22: 1O W <-> 2A E).
static const int kStairsX = 166, kStairsY = 165, kStairsW = 78, kStairsH = 50;

// Corridor routes, one per door pair (pair 19 is reserved/unused). Each route
// runs from -> to in map pixels (endpoints sit on the room/plate edges), with
// the lock/one-way badge anchor (bx, by) in the corridor gap.
struct RouteDef {
    int pairId, from, to, n, bx, by;
    int px[4], py[4];
};

static const RouteDef kRoutes[] = {
    // ---- 1F ----
    { 1,  ch3::R_1A, ch3::R_1B, 2, 308, 435, {308, 308, 0, 0},   {440, 430, 0, 0}},
    { 2,  ch3::R_1B, ch3::R_1C, 2, 308, 365, {308, 308, 0, 0},   {370, 360, 0, 0}},
    { 3,  ch3::R_1C, ch3::R_1D, 2, 308, 295, {308, 308, 0, 0},   {300, 290, 0, 0}},
    { 4,  ch3::R_1N, ch3::R_1C, 2, 256, 330, {251, 262, 0, 0},   {330, 330, 0, 0}},
    { 5,  ch3::R_1C, ch3::R_1L, 2, 360, 330, {354, 365, 0, 0},   {330, 330, 0, 0}},
    { 6,  ch3::R_1D, ch3::R_1O, 2, 308, 225, {308, 308, 0, 0},   {230, 220, 0, 0}},
    { 7,  ch3::R_1D, ch3::R_1H, 2, 256, 249, {262, 251, 0, 0},   {249, 249, 0, 0}},
    { 8,  ch3::R_1D, ch3::R_1H, 2, 256, 271, {262, 251, 0, 0},   {271, 271, 0, 0}},
    { 9,  ch3::R_1D, ch3::R_1E, 2, 360, 249, {354, 365, 0, 0},   {249, 249, 0, 0}},
    {10,  ch3::R_1D, ch3::R_1E, 2, 360, 271, {354, 365, 0, 0},   {271, 271, 0, 0}},
    {11,  ch3::R_1E, ch3::R_1F, 4, 462, 205, {457, 462, 462, 468}, {249, 249, 190, 190}},
    {12,  ch3::R_1E, ch3::R_1G, 2, 462, 271, {457, 468, 0, 0},   {271, 271, 0, 0}},
    {13,  ch3::R_1E, ch3::R_1L, 2, 411, 295, {411, 411, 0, 0},   {290, 300, 0, 0}},
    {14,  ch3::R_1F, ch3::R_1G, 2, 514, 225, {514, 514, 0, 0},   {220, 230, 0, 0}},
    {15,  ch3::R_1K, ch3::R_1H, 4, 153, 216, {148, 153, 153, 159}, {190, 190, 249, 249}},
    {16,  ch3::R_1H, ch3::R_1J, 2, 153, 271, {159, 148, 0, 0},   {271, 271, 0, 0}},
    {17,  ch3::R_1H, ch3::R_1N, 2, 205, 295, {205, 205, 0, 0},   {290, 300, 0, 0}},
    {18,  ch3::R_1J, ch3::R_1K, 2, 102, 225, {102, 102, 0, 0},   {230, 220, 0, 0}},
    {20,  ch3::R_1L, ch3::R_1M, 2, 462, 330, {457, 468, 0, 0},   {330, 330, 0, 0}},
    {21,  ch3::R_1O, ch3::R_1P, 2, 360, 190, {354, 365, 0, 0},   {190, 190, 0, 0}},
    {22,  ch3::R_1O, ch3::R_2A, 2, 253, 190, {262, 244, 0, 0},   {190, 190, 0, 0}},
    // ---- 2F ----
    {23,  ch3::R_2A, ch3::R_2B, 2, 664, 211, {664, 664, 0, 0},   {206, 216, 0, 0}},
    {24,  ch3::R_2B, ch3::R_2C, 2, 664, 269, {664, 664, 0, 0},   {264, 274, 0, 0}},
    {25,  ch3::R_2C, ch3::R_2D, 2, 664, 327, {664, 664, 0, 0},   {322, 332, 0, 0}},
    {26,  ch3::R_2D, ch3::R_2E, 2, 664, 385, {664, 664, 0, 0},   {380, 390, 0, 0}},
    {27,  ch3::R_2E, ch3::R_2F, 2, 664, 443, {664, 664, 0, 0},   {438, 448, 0, 0}}
};
static const int kRouteCount = (int)(sizeof(kRoutes) / sizeof(kRoutes[0]));

static inline const RouteDef* findRouteByPair(int pairId) {
    for (int i = 0; i < kRouteCount; ++i)
        if (kRoutes[i].pairId == pairId) return &kRoutes[i];
    return nullptr;
}
static inline const RouteDef* findRouteBetween(int a, int b, bool& rev) {
    for (int i = 0; i < kRouteCount; ++i) {
        if (kRoutes[i].from == a && kRoutes[i].to == b) { rev = false; return &kRoutes[i]; }
        if (kRoutes[i].from == b && kRoutes[i].to == a) { rev = true; return &kRoutes[i]; }
    }
    return nullptr;
}

// Pair state styling for the map legend / corridor renderer.
enum EStyle {
    ST_OPEN = 0,
    ST_SMALL = 1,   // small-key lock (rose-gold keyhole)
    ST_BIG = 2,     // big-key lock (amber key)
    ST_SEAL = 3,    // puzzle-sealed (silver padlock, dashed)
    ST_ONEWAY = 4,  // one-way mirror (violet + arrow)
    ST_AMBUSH = 5,  // 1J ambush seal (crimson eye)
    ST_BOSS = 6,    // 2E->2F boss seal (crimson mirror)
    ST_BOSS_OPEN = 7
};

// ============================================================================
//  COMPUTE — marks / target priority / BFS route / guidance
// ============================================================================
static inline const ch3::Ch3RoomState* safeStates(const Model& m) {
    if (m.states) return m.states;
    static ch3::Ch3RoomState fallback[ch3::ROOM_COUNT];
    return fallback;
}

static inline int primaryMark(int mm) {
    if (mm & MK_MAP) return MK_MAP;
    if (mm & MK_COMPASS) return MK_COMPASS;
    if (mm & MK_SMALLKEY) return MK_SMALLKEY;
    if (mm & MK_BIGKEY) return MK_BIGKEY;
    if (mm & MK_BIGCHEST) return MK_BIGCHEST;
    if (mm & MK_CHEST) return MK_CHEST;
    if (mm & MK_SHARD) return MK_SHARD;
    if (mm & MK_BOSS) return MK_BOSS;
    return 0;
}

static inline int targetKindForRoom(int rid) {
    switch (rid) {
        case ch3::R_1G: return TK_MAP;
        case ch3::R_1K: return TK_COMPASS;
        case ch3::R_1N: return TK_BIGKEY;
        case ch3::R_1D: return TK_CANNON;
        case ch3::R_1C: return TK_CHEST;
        case ch3::R_1P: return TK_SHARD;
        case ch3::R_2F: return TK_BOSS;
        case ch3::R_1M:
        case ch3::R_1O: return TK_SMALLKEY;
        default: return TK_NONE;
    }
}

static inline int targetMarkForKind(int kind) {
    switch (kind) {
        case TK_MAP: return MK_MAP;
        case TK_COMPASS: return MK_COMPASS;
        case TK_SMALLKEY: return MK_SMALLKEY;
        case TK_BIGKEY: return MK_BIGKEY;
        case TK_CANNON: return MK_BIGCHEST;
        case TK_CHEST: return MK_CHEST;
        case TK_SHARD: return MK_SHARD;
        case TK_BOSS: return MK_BOSS;
        default: return 0;
    }
}

// Short objective name for the wayfinder card / map labels (independent of
// guideLabel, which is a room code in door-guidance mode).
static inline const char* objectiveShortName(int kind) {
    switch (kind) {
        case TK_MAP: return "PALACE MAP";
        case TK_COMPASS: return "COMPASS";
        case TK_SMALLKEY: return "SMALL KEY";
        case TK_BIGKEY: return "BIG KEY";
        case TK_CANNON: return "PRISM CANNON";
        case TK_CHEST: return "SHARD";
        case TK_SHARD: return "SHARD";
        case TK_BOSS: return "BOSS";
        default: return "";
    }
}

// Static room graph. Permanent directional blocks are excluded so the route
// never asks the player to walk through a one-way mirror backwards or out of
// the sealed boss room; key/mechanism locks stay traversable (the compass
// routes you TO the door that must be opened).
static inline void buildRoomGraph(bool adj[ch3::ROOM_COUNT][ch3::ROOM_COUNT],
                                  bool radj[ch3::ROOM_COUNT][ch3::ROOM_COUNT]) {
    for (int a = 0; a < ch3::ROOM_COUNT; ++a)
        for (int b = 0; b < ch3::ROOM_COUNT; ++b) { adj[a][b] = false; radj[a][b] = false; }
    for (int r = 0; r < ch3::ROOM_COUNT; ++r) {
        const ch3::Ch3RoomDef& rd = ch3::roomDef(r);
        for (size_t i = 0; i < rd.doors.size(); ++i) {
            const ch3::Ch3DoorDef& d = rd.doors[i];
            if (d.targetRoom < 0 || d.targetRoom >= ch3::ROOM_COUNT) continue;
            if (d.lock == ch3::DL_ONE_WAY) continue;                                  // mirror seam: one way only
            if (r == ch3::R_2F && d.pairId == ch3::LB_PAIR_27) continue;              // boss room south door never reopens
            adj[r][d.targetRoom] = true;
            radj[d.targetRoom][r] = true;
        }
    }
}

static inline void bfsForward(int src, const bool adj[ch3::ROOM_COUNT][ch3::ROOM_COUNT],
                              int dist[ch3::ROOM_COUNT]) {
    for (int i = 0; i < ch3::ROOM_COUNT; ++i) dist[i] = -1;
    int q[ch3::ROOM_COUNT]; int qh = 0, qt = 0;
    dist[src] = 0; q[qt++] = src;
    while (qh < qt) {
        int u = q[qh++];
        for (int v = 0; v < ch3::ROOM_COUNT; ++v) {
            if (adj[u][v] && dist[v] < 0) { dist[v] = dist[u] + 1; q[qt++] = v; }
        }
    }
}

static inline void bfsToward(int target, const bool radj[ch3::ROOM_COUNT][ch3::ROOM_COUNT],
                             int dist[ch3::ROOM_COUNT], int nextTo[ch3::ROOM_COUNT]) {
    for (int i = 0; i < ch3::ROOM_COUNT; ++i) { dist[i] = -1; nextTo[i] = -1; }
    int q[ch3::ROOM_COUNT]; int qh = 0, qt = 0;
    dist[target] = 0; q[qt++] = target;
    while (qh < qt) {
        int u = q[qh++];
        for (int v = 0; v < ch3::ROOM_COUNT; ++v) {
            if (radj[u][v] && dist[v] < 0) { dist[v] = dist[u] + 1; nextTo[v] = u; q[qt++] = v; }
        }
    }
}

static inline bool findActivePickup(const ch3::Ch3View& v, int kind, double& x, double& y) {
    if (!v.pickups) return false;
    const std::vector<ch3::Ch3Pickup>& pk = *v.pickups;
    for (size_t i = 0; i < pk.size(); ++i) {
        if (pk[i].active && pk[i].kind == kind) { x = pk[i].x; y = pk[i].y; return true; }
    }
    return false;
}

// In-room objective point + short label (guideMode 2).
static inline void inRoomObjective(const Model& m, int tgt, double& x, double& y, const char*& label) {
    const ch3::Ch3View& v = *m.view;
    const ch3::Ch3RoomState* st = safeStates(m);
    x = 400.0; y = 300.0; label = "TARGET";
    switch (tgt) {
        case ch3::R_1G: {
            const ch3::Ch3ChestDef& c = ch3::roomDef(ch3::R_1G).chest;
            x = c.x; y = c.y; label = "PALACE MAP";
            break;
        }
        case ch3::R_1K: {
            const ch3::Ch3ChestDef& c = ch3::roomDef(ch3::R_1K).chest;
            x = c.x; y = c.y; label = "COMPASS";
            break;
        }
        case ch3::R_1D: {
            const ch3::Ch3ChestDef& c = ch3::roomDef(ch3::R_1D).chest;
            x = c.x; y = c.y; label = "PRISM CANNON";
            break;
        }
        case ch3::R_1N: {
            const ch3::Ch3RoomDef& rd = ch3::roomDef(ch3::R_1N);
            if (st[ch3::R_1N].chestDropped && rd.chest.present) { x = rd.chest.x; y = rd.chest.y; }
            else { x = 400.0; y = 370.0; }
            label = "BIG KEY";
            break;
        }
        case ch3::R_1C: {
            const ch3::Ch3ChestDef& c = ch3::roomDef(ch3::R_1C).chest;
            x = c.x; y = c.y; label = "SHARD";
            break;
        }
        case ch3::R_1M: {
            const ch3::Ch3RoomDef& rd = ch3::roomDef(ch3::R_1M);
            x = 580.0; y = 220.0;
            for (size_t i = 0; i < rd.pots.size(); ++i)
                if (rd.pots[i].drop == 2) { x = rd.pots[i].x; y = rd.pots[i].y; break; }
            double px, py;
            if (st[ch3::R_1M].keyDropped && !st[ch3::R_1M].keyPicked && findActivePickup(v, ch3::PICK_KEY, px, py)) { x = px; y = py; }
            label = "SMALL KEY";
            break;
        }
        case ch3::R_1O: {
            const ch3::Ch3RoomDef& rd = ch3::roomDef(ch3::R_1O);
            x = 400.0; y = 170.0;
            for (size_t i = 0; i < rd.spawns.size(); ++i)
                if (rd.spawns[i].keyBearer) { x = rd.spawns[i].x; y = rd.spawns[i].y; break; }
            double px, py;
            if (st[ch3::R_1O].keyDropped && !st[ch3::R_1O].keyPicked && findActivePickup(v, ch3::PICK_KEY, px, py)) { x = px; y = py; }
            label = "SMALL KEY";
            break;
        }
        case ch3::R_1P: {
            const ch3::Ch3RoomDef& rd = ch3::roomDef(ch3::R_1P);
            x = rd.floorShard ? rd.floorShardX : 400.0;
            y = rd.floorShard ? rd.floorShardY : 326.0;
            double px, py;
            if (findActivePickup(v, ch3::PICK_SHARD, px, py)) { x = px; y = py; }
            label = "SHARD";
            break;
        }
        case ch3::R_2F: { x = 400.0; y = 300.0; label = "BOSS"; break; }
        default: break;
    }
}

// Fill marks / target / path / guidance from view + room states.
void compute(Model& m) {
    // reset computed fields
    for (int r = 0; r < ch3::ROOM_COUNT; ++r) m.markMask[r] = 0;
    m.targetRoom = -1; m.targetKind = TK_NONE; m.targetMark = 0;
    m.pathMask = 0u;
    m.guideMode = GM_NONE; m.guideSide = ch3::SIDE_N;
    m.guideX = 0.0; m.guideY = 0.0; m.guideLabel = "";

    if (!m.view) { m.guideMode = GM_CLEAR; m.guideLabel = "CLEAR"; return; }
    const ch3::Ch3View& v = *m.view;
    const ch3::Ch3RoomState* st = safeStates(m);
    const unsigned int locks = v.openLocks;

    // OR-fallback so logic can set either Model or Ch3View flags.
    if (v.hasMap) m.hasMap = 1;
    if (v.hasCompass) m.hasCompass = 1;
    const bool bossDown = m.bossDefeated || (v.phase >= ch3::PH_DYING) || (v.boss && v.boss->defeated != 0);
    const int room = (v.roomId >= 0 && v.roomId < ch3::ROOM_COUNT) ? v.roomId : 0;

    // ---- 1) marks: unopened chests (data-driven by chest kind/shard index) ----
    for (int r = 0; r < ch3::ROOM_COUNT; ++r) {
        const ch3::Ch3RoomDef& rd = ch3::roomDef(r);
        if (!rd.chest.present || st[r].chestOpened) continue;
        int bit = 0;
        if (rd.chest.kind == ch3::CHEST_BIGKEY) bit = MK_BIGKEY;
        else if (rd.chest.kind == ch3::CHEST_CANNON) bit = MK_BIGCHEST;
        else if (rd.chest.kind == ch3::CHEST_MAP) {
            // 1G dual reward (Palace Map + shard 1): only an objective while the
            // map is not yet owned (keeps QA flag-staging + unopened chests sane).
            if (!m.hasMap) bit = MK_MAP;
        } else if (rd.chest.kind == ch3::CHEST_COMPASS) {
            // 1K dual reward (Compass + shard 2); only while the compass is unowned.
            if (!m.hasCompass) bit = MK_COMPASS;
        } else if (rd.chest.kind == ch3::CHEST_SHARD) {
            // legacy/robust fallback: shard 0 = 1C chest, 1 = 1G map, 2 = 1K compass
            if (rd.chest.shardIndex == 1) { if (!m.hasMap) bit = MK_MAP; }
            else if (rd.chest.shardIndex == 2) { if (!m.hasCompass) bit = MK_COMPASS; }
            else bit = MK_CHEST;
        }
        m.markMask[r] |= bit;
    }
    // small-key sources (1M urn / 1O key bearer) while the key is not picked up
    if (!st[ch3::R_1M].keyPicked) m.markMask[ch3::R_1M] |= MK_SMALLKEY;
    if (!st[ch3::R_1O].keyPicked) m.markMask[ch3::R_1O] |= MK_SMALLKEY;
    // 1P floor shard (shard index 3)
    if (ch3::roomDef(ch3::R_1P).floorShard && !((v.shardMask >> 3) & 1u)) m.markMask[ch3::R_1P] |= MK_SHARD;
    // 2F Mirror Bryssa
    if (!bossDown) m.markMask[ch3::R_2F] |= MK_BOSS;

    // ---- 2) target priority ----
    bool adj[ch3::ROOM_COUNT][ch3::ROOM_COUNT];
    bool radj[ch3::ROOM_COUNT][ch3::ROOM_COUNT];
    buildRoomGraph(adj, radj);
    int distFrom[ch3::ROOM_COUNT];
    bfsForward(room, adj, distFrom);

    auto nearestKeyRoom = [&]() -> int {
        int best = -1, bestD = 1 << 20;
        const int cands[2] = { ch3::R_1M, ch3::R_1O };
        for (int i = 0; i < 2; ++i) {
            int r = cands[i];
            if (!(m.markMask[r] & MK_SMALLKEY)) continue;
            int d = distFrom[r];
            if (d < 0) d = 1 << 18;
            if (d < bestD) { bestD = d; best = r; }
        }
        return best;
    };

    int remainingKeyDoors = 0;
    if (!((locks >> ch3::LB_PAIR_5) & 1u)) remainingKeyDoors++;
    if (!((locks >> ch3::LB_PAIR_22) & 1u)) remainingKeyDoors++;

    int tgt = -1;
    // Target priority (compass):
    //   (1) 1G while the Palace Map is unowned (MK_MAP active)
    //   (2) 1K while the Compass is unowned (MK_COMPASS active)
    //   (3) small-key sources while smallKeys < unopened key doors (pairs 5, 22)
    //   (4) 1N Big Key  (5) 1D Prism Cannon
    //   (6) 1C shard chest  (7) 1P floor shard  (8) 2F boss  -> none
    // (Key sources are targeted ONLY in step 3; leftover keys never override
    //  main objectives.)
    if (tgt < 0 && (m.markMask[ch3::R_1G] & MK_MAP)) tgt = ch3::R_1G;
    if (tgt < 0 && (m.markMask[ch3::R_1K] & MK_COMPASS)) tgt = ch3::R_1K;
    if (tgt < 0 && v.smallKeys < remainingKeyDoors) {
        int k = nearestKeyRoom();
        if (k >= 0) tgt = k;
    }
    // (4) 1N Big Key / (5) 1D Prism Cannon
    if (tgt < 0 && (m.markMask[ch3::R_1N] & MK_BIGKEY)) tgt = ch3::R_1N;
    if (tgt < 0 && (m.markMask[ch3::R_1D] & MK_BIGCHEST)) tgt = ch3::R_1D;
    // (6) 1C shard chest / (7) 1P floor shard / (8) 2F boss
    if (tgt < 0 && (m.markMask[ch3::R_1C] & MK_CHEST)) tgt = ch3::R_1C;
    if (tgt < 0 && (m.markMask[ch3::R_1P] & MK_SHARD)) tgt = ch3::R_1P;
    if (tgt < 0 && (m.markMask[ch3::R_2F] & MK_BOSS)) tgt = ch3::R_2F;

    if (tgt < 0) {
        m.guideMode = GM_CLEAR;
        m.guideLabel = "CLEAR";
        return;
    }
    m.targetRoom = tgt;
    m.targetKind = targetKindForRoom(tgt);
    m.targetMark = primaryMark(m.markMask[tgt]);
    if (m.targetMark == 0) m.targetMark = targetMarkForKind(m.targetKind);

    // ---- 3) route + guidance ----
    if (tgt == room) {
        m.guideMode = GM_ROOM;
        m.pathMask = (1u << tgt);
        inRoomObjective(m, tgt, m.guideX, m.guideY, m.guideLabel);
        return;
    }

    int distTo[ch3::ROOM_COUNT];
    int nextTo[ch3::ROOM_COUNT];
    bfsToward(tgt, radj, distTo, nextTo);

    const ch3::Ch3RoomDef& rdCur = ch3::roomDef(room);
    const ch3::Ch3DoorDef* firstDoor = nullptr;
    int firstRoom = -1;
    // Candidate doors = first hops of a shortest static path (prefer a door that
    // is currently passable; if several, keep room-def order).
    for (int pass = 0; pass < 2 && !firstDoor; ++pass) {
        for (size_t i = 0; i < rdCur.doors.size(); ++i) {
            const ch3::Ch3DoorDef& d = rdCur.doors[i];
            if (d.targetRoom < 0 || d.targetRoom >= ch3::ROOM_COUNT) continue;
            if (distTo[d.targetRoom] < 0 || distTo[room] < 0) continue;
            if (distTo[d.targetRoom] + 1 != distTo[room]) continue;
            bool passable = ch3::doorPassable(room, d, st[room], locks);
            if (pass == 0 && !passable) continue;
            firstDoor = &d;
            firstRoom = d.targetRoom;
            break;
        }
    }
    // Fallback: any door leading closer to the target (should not trigger on the
    // static graph, but keeps guidance sane on unexpected data).
    if (!firstDoor) {
        for (size_t i = 0; i < rdCur.doors.size() && !firstDoor; ++i) {
            const ch3::Ch3DoorDef& d = rdCur.doors[i];
            if (d.targetRoom < 0 || d.targetRoom >= ch3::ROOM_COUNT) continue;
            if (distTo[d.targetRoom] >= 0 && (distTo[room] < 0 || distTo[d.targetRoom] < distTo[room])) {
                firstDoor = &d; firstRoom = d.targetRoom;
            }
        }
    }
    if (!firstDoor) {
        // Target is not statically reachable from here; still mark it.
        m.guideMode = GM_DOOR;
        m.guideSide = ch3::SIDE_N;
        m.guideX = 400.0; m.guideY = 108.0;
        m.guideLabel = ch3::roomDef(tgt).code;
        m.pathMask = (1u << room) | (1u << tgt);
        return;
    }

    // pathMask: current + chosen first hop + BFS-next hops to target
    m.pathMask = (1u << room) | (1u << firstRoom);
    {
        int cur = firstRoom;
        int guard = 0;
        while (cur != tgt && guard++ < ch3::ROOM_COUNT) {
            int nx = nextTo[cur];
            if (nx < 0 || nx == cur) break;
            m.pathMask |= (1u << nx);
            cur = nx;
        }
    }
    m.pathMask |= (1u << tgt);

    m.guideMode = GM_DOOR;
    m.guideSide = firstDoor->side;
    m.guideLabel = ch3::roomDef(tgt).code;
    const double pos = firstDoor->pos;
    switch (firstDoor->side) {
        case ch3::SIDE_N: m.guideX = pos; m.guideY = 108.0; break;
        case ch3::SIDE_S: m.guideX = pos; m.guideY = 516.0; break;
        case ch3::SIDE_W: m.guideX = 82.0; m.guideY = pos; break;
        case ch3::SIDE_E: m.guideX = 718.0; m.guideY = pos; break;
        default: m.guideX = 400.0; m.guideY = 108.0; break;
    }
}

// ============================================================================
//  DRAW HELPERS — cold tactical glass (2026-12-26 "COLD GLASS, QUIET SIGNAL")
//    structural tiles / walls / passable doors = steel + cyan (cold)
//    locked / sealed / ambush / boss            = crimson (amber glyph = key)
//    cleared / awake                            = mint
//    one-way mirror / echo link                 = violet
//    target / current room / route / compass    = amber (the only warm focus)
//  ROSE* in the shared palette now aliases cold pewter, so the map states above
//  always use explicit CRIMSON / AMBER / VIOLET / EMERALD tokens.
// ============================================================================
// Dark fills are near-neutral ink with a slight blue cast (so the large calm
// fields stay quiet and only the steel/cyan/amber linework carries colour).
static const Col C_BACK    = {4, 5, 7};
static const Col C_TILE_HI = {26, 32, 39};
static const Col C_TILE_LO = {12, 15, 19};
static const Col C_UNV_HI  = {16, 20, 25};
static const Col C_UNV_LO  = {8, 10, 12};
static const Col C_TEXT_D  = {108, 128, 146};
static const Col C_STEEL_HI = {144, 166, 184};
static const Col C_OPEN    = {86, 178, 194};    // passable door (cool cyan-teal)
static const Col C_MINT    = {96, 216, 166};    // cleared / awake

static inline int currentRoomOf(const Model& m) {
    if (!m.view) return -1;
    int r = m.view->roomId;
    return (r >= 0 && r < ch3::ROOM_COUNT) ? r : -1;
}

static inline double mapAnim(const Model& m) {
    return m.view ? (double)m.view->animTimer : 0.0;
}

static inline void cutPts(int x, int y, int w, int h, int c, SDL_Point* p) {
    p[0].x = x + c;     p[0].y = y;
    p[1].x = x + w - c; p[1].y = y;
    p[2].x = x + w;     p[2].y = y + c;
    p[3].x = x + w;     p[3].y = y + h - c;
    p[4].x = x + w - c; p[4].y = y + h;
    p[5].x = x + c;     p[5].y = y + h;
    p[6].x = x;         p[6].y = y + h - c;
    p[7].x = x;         p[7].y = y + c;
}

static inline void cutFillGrad(SDL_Renderer* r, int x, int y, int w, int h, int c,
                               const Col& top, const Col& bot, int a) {
    if (!r || w < 2 || h < 2 || a <= 0) return;
    if (c * 2 > w - 2) c = (w - 2) / 2;
    if (c * 2 > h - 2) c = (h - 2) / 2;
    if (c < 0) c = 0;
    for (int yy = 0; yy < h; ++yy) {
        int inset = 0;
        if (yy < c) inset = c - yy;
        if (yy >= h - c) inset = yy - (h - c) + 1;
        double t = (h > 1) ? (double)yy / (double)(h - 1) : 0.0;
        fillR(r, x + inset, y + yy, w - inset * 2, 1, mixCol(top, bot, t), a);
    }
}

static inline void cutOutline(SDL_Renderer* r, int x, int y, int w, int h, int c,
                              const Col& col, int a, double thick = 1.0) {
    if (!r || w < 2 || h < 2 || a <= 0) return;
    if (c * 2 > w - 2) c = (w - 2) / 2;
    if (c * 2 > h - 2) c = (h - 2) / 2;
    if (c < 0) c = 0;
    SDL_Point p[8];
    cutPts(x, y, w, h, c, p);
    for (int i = 0; i < 8; ++i) {
        int j = (i + 1) % 8;
        if (thick <= 1.0) lineC(r, p[i].x, p[i].y, p[j].x, p[j].y, col, a);
        else thickC(r, p[i].x, p[i].y, p[j].x, p[j].y, thick, col, a);
    }
}

// Opaque gradient fill under BLENDMODE_NONE: an alpha=255 fill produces the
// exact same pixels as under BLEND, but SDL's software renderer takes its fast
// opaque path (the map overlay is one-shot while gameplay is frozen).
static inline void cutFillGradOpaque(SDL_Renderer* r, int x, int y, int w, int h, int cut,
                                     const Col& top, const Col& bot) {
    if (!r || w < 2 || h < 2) return;
    SDL_BlendMode prev;
    SDL_GetRenderDrawBlendMode(r, &prev);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    cutFillGrad(r, x, y, w, h, cut, top, bot, 255);
    SDL_SetRenderDrawBlendMode(r, prev);
}

// Fast opaque cut-corner glass panel (replaces big glassBevel passes in the
// map overlay: one opaque gradient + line rims + rose-gold corner fittings;
// visually equivalent to glassBevel on the dark scrim, far cheaper to blend).
static inline void mapPanel(SDL_Renderer* r, int x, int y, int w, int h, int cut,
                            const Col& top, const Col& bot, const Col& rim, int rimA, bool fittings) {
    if (!r || w < 8 || h < 8) return;
    if (cut * 2 > w - 4) cut = (w - 4) / 2;
    if (cut * 2 > h - 4) cut = (h - 4) / 2;
    if (cut < 2) cut = 2;
    // drop shadow (2 cheap rects)
    fillR(r, x + 2, y + 3, w, h, Col{1, 2, 3}, 170);
    fillR(r, x + 1, y + 1, w + 1, h + 1, Col{1, 2, 3}, 100);
    // opaque smoked-glass body gradient (cut corners)
    cutFillGradOpaque(r, x, y, w, h, cut, top, bot);
    // top glass sheen
    for (int i = 0; i < 6 && i < h; ++i) {
        int inset = (i < cut) ? (cut - i) : 0;
        fillR(r, x + inset + 2, y + i, w - inset * 2 - 4, 1, KEYLIGHT, 18 - i * 3);
    }
    // rims / bevels
    cutOutline(r, x, y, w, h, cut, SHADOW_C, 200, 1.0);
    cutOutline(r, x + 1, y + 1, w - 2, h - 2, cut, rim, rimA, 1.0);
    cutOutline(r, x + 4, y + 4, w - 8, h - 8, cut > 3 ? cut - 2 : 2, rim, (int)(rimA * 0.13), 1.0);
    fillR(r, x + cut + 1, y + h - 3, w - cut * 2 - 2, 2, SHADOW_C, 110);
    if (fittings) {
        int L = cut + 5;
        int maxL = (h - 4) / 2;
        if (L > maxL) L = maxL;
        if (L < 3) L = 3;
        int a = (int)(rimA * 0.72);
        lineC(r, x + 1, y + cut + 1, x + 1, y + cut + L, rim, a);
        lineC(r, x + cut + 1, y + 1, x + cut + L, y + 1, rim, a);
        lineC(r, x + w - 2, y + cut + 1, x + w - 2, y + cut + L, rim, a);
        lineC(r, x + w - cut - 1, y + 1, x + w - cut - L, y + 1, rim, a);
        lineC(r, x + 1, y + h - cut - 1, x + 1, y + h - cut - L, rim, a);
        lineC(r, x + cut + 1, y + h - 2, x + cut + L, y + h - 2, rim, a);
        lineC(r, x + w - 2, y + h - cut - 1, x + w - 2, y + h - cut - L, rim, a);
        lineC(r, x + w - cut - 1, y + h - 2, x + w - cut - L, y + h - 2, rim, a);
    }
}

// Full-name wrap for 1F tiles (<= 13 chars per line -> <= 77 px at scale 1).
// Returns 1 or 2 lines; never abbreviates (all 21 room names fit on 1-2 lines).
static inline int wrapRoomName(const char* name, char out[2][32]) {
    out[0][0] = 0; out[1][0] = 0;
    if (!name || !*name) return 0;
    int n = (int)strlen(name);
    if (n > 30) n = 30;
    if (textW(name, 1) <= 78) { memcpy(out[0], name, (size_t)n); out[0][n] = 0; return 1; }
    int bestPos = -1, bestScore = 1 << 20;
    for (int i = 1; i < n; ++i) {
        if (name[i] != ' ') continue;
        int a = i, b = n - i - 1;
        if (a > 13 || b > 13 || b <= 0) continue;
        int score = (a > b) ? a : b;
        if (score < bestScore) { bestScore = score; bestPos = i; }
    }
    int cut = (bestPos > 0) ? bestPos : (n > 13 ? 13 : n / 2);
    int l1 = cut;
    if (l1 > 30) l1 = 30;
    memcpy(out[0], name, (size_t)l1); out[0][l1] = 0;
    int start = cut;
    if (bestPos > 0) start = bestPos + 1;
    int l2 = n - start;
    if (l2 < 0) l2 = 0;
    if (l2 > 30) l2 = 30;
    memcpy(out[1], name + start, (size_t)l2); out[1][l2] = 0;
    return out[1][0] ? 2 : 1;
}

static inline void drawCheck(SDL_Renderer* r, int x, int y, int a) {
    if (a <= 0) return;
    thickC(r, x + 0.5, y + 4.5, x + 3.6, y + 8.0, 3.6, Col{4, 8, 14}, (int)(a * 0.8));
    thickC(r, x + 3.6, y + 8.0, x + 9.4, y + 1.0, 3.6, Col{4, 8, 14}, (int)(a * 0.8));
    thickC(r, x + 0.5, y + 4.5, x + 3.6, y + 8.0, 2.0, C_MINT, a);
    thickC(r, x + 3.6, y + 8.0, x + 9.4, y + 1.0, 2.0, mixCol(C_MINT, WHITE, 0.35), a);
}

static inline void drawArrowHead(SDL_Renderer* r, double x, double y, double dx, double dy,
                                 double size, const Col& col, int a) {
    double len = std::sqrt(dx * dx + dy * dy);
    if (len < 1e-6 || a <= 0) return;
    dx /= len; dy /= len;
    double nx = -dy, ny = dx;
    SDL_Point p[3];
    p[0].x = (int)std::lround(x); p[0].y = (int)std::lround(y);
    p[1].x = (int)std::lround(x - dx * size + nx * size * 0.62);
    p[1].y = (int)std::lround(y - dy * size + ny * size * 0.62);
    p[2].x = (int)std::lround(x - dx * size - nx * size * 0.62);
    p[2].y = (int)std::lround(y - dy * size - ny * size * 0.62);
    // dark casing
    for (int k = 0; k < 3; ++k) {
        SDL_Point q[3];
        for (int i = 0; i < 3; ++i) {
            q[i].x = p[i].x + (k == 0 ? 1 : 0);
            q[i].y = p[i].y + (k == 0 ? 1 : 0);
        }
        (void)q;
    }
    polyC(r, p, 3, col, a);
    // center highlight
    SDL_Point h[3];
    h[0].x = (int)std::lround(x - dx * size * 0.15); h[0].y = (int)std::lround(y - dy * size * 0.15);
    h[1].x = (int)std::lround(x - dx * size * 0.72 + nx * size * 0.24);
    h[1].y = (int)std::lround(y - dy * size * 0.72 + ny * size * 0.24);
    h[2].x = (int)std::lround(x - dx * size * 0.72 - nx * size * 0.24);
    h[2].y = (int)std::lround(y - dy * size * 0.72 - ny * size * 0.24);
    polyC(r, h, 3, mixCol(col, WHITE, 0.55), (int)(a * 0.85));
}

static inline void polyPoint(const double* xs, const double* ys, int n, double s, double& x, double& y) {
    if (n <= 0) { x = 0; y = 0; return; }
    double acc = 0;
    for (int i = 0; i + 1 < n; ++i) {
        double dx = xs[i + 1] - xs[i], dy = ys[i + 1] - ys[i];
        double len = std::sqrt(dx * dx + dy * dy);
        if (acc + len >= s || i + 2 == n) {
            double t = (len > 1e-6) ? (s - acc) / len : 0.0;
            if (t < 0) t = 0;
            if (t > 1) t = 1;
            x = xs[i] + dx * t; y = ys[i] + dy * t;
            return;
        }
        acc += len;
    }
    x = xs[n - 1]; y = ys[n - 1];
}

static inline double polyLen(const double* xs, const double* ys, int n) {
    double acc = 0;
    for (int i = 0; i + 1 < n; ++i) {
        double dx = xs[i + 1] - xs[i], dy = ys[i + 1] - ys[i];
        acc += std::sqrt(dx * dx + dy * dy);
    }
    return acc;
}

static inline void strokePoly(SDL_Renderer* r, const double* xs, const double* ys, int n,
                              double thick, const Col& c, int a) {
    for (int i = 0; i + 1 < n; ++i) thickC(r, xs[i], ys[i], xs[i + 1], ys[i + 1], thick, c, a);
}

static inline void strokePolyDashed(SDL_Renderer* r, const double* xs, const double* ys, int n,
                                    double dash, double gap, double phase, double thick,
                                    const Col& c, int a) {
    if (n < 2 || a <= 0) return;
    double total = polyLen(xs, ys, n);
    if (total <= 0.5) return;
    double period = dash + gap;
    if (period < 1.0) period = 1.0;
    double off = std::fmod(phase, period);
    if (off < 0) off += period;
    for (double s = -off; s < total; s += period) {
        double s0 = s < 0 ? 0 : s;
        double s1 = s + dash;
        if (s1 > total) s1 = total;
        if (s1 - s0 < 0.6) continue;
        double ax, ay, bx, by;
        polyPoint(xs, ys, n, s0, ax, ay);
        polyPoint(xs, ys, n, s1, bx, by);
        thickC(r, ax, ay, bx, by, thick, c, a);
    }
}

// ---- 16x16 objective icons (all centered on integer cx, cy) -----------------
static inline void iconChest(SDL_Renderer* r, int cx, int cy, int a, bool prismTop) {
    if (a <= 0) return;
    int oy = prismTop ? 1 : 0;
    int y = cy + oy;
    // restrained amber glow
    glow(r, cx, cy, 11.0, GOLD, (int)(a * 0.20));
    // lid
    fillR(r, cx - 6, y - 6, 12, 5, Col{206, 132, 64}, a);
    fillR(r, cx - 5, y - 7, 10, 2, Col{255, 214, 146}, a);
    fillR(r, cx - 6, y - 2, 12, 1, Col{96, 48, 28}, a);
    // body
    fillR(r, cx - 6, y - 1, 12, 7, Col{122, 68, 38}, a);
    fillR(r, cx - 6, y - 1, 12, 2, Col{190, 120, 62}, a);
    fillR(r, cx - 6, y + 5, 12, 1, Col{58, 28, 18}, a);
    fillR(r, cx - 7, y - 1, 1, 7, Col{70, 36, 22}, a);
    fillR(r, cx + 6, y - 1, 1, 7, Col{70, 36, 22}, a);
    // gold straps
    fillR(r, cx - 5, y - 6, 2, 12, Col{232, 178, 96}, a);
    fillR(r, cx + 3, y - 6, 2, 12, Col{232, 178, 96}, a);
    fillR(r, cx - 5, y - 6, 1, 12, Col{255, 236, 184}, (int)(a * 0.85));
    fillR(r, cx - 5, y - 6, 2, 2, Col{255, 236, 184}, (int)(a * 0.8));
    // lock plate
    fillR(r, cx - 2, y - 1, 4, 4, Col{255, 226, 150}, a);
    fillR(r, cx - 1, y, 2, 2, Col{94, 50, 28}, a);
    if (prismTop) {
        // prism crystal mounted on the lid
        glow(r, cx, cy - 6, 9.0, CYAN, (int)(a * 0.42));
        SDL_Point p[4] = {{cx, cy - 9}, {cx + 3, cy - 6}, {cx, cy - 2}, {cx - 3, cy - 6}};
        polyC(r, p, 4, mixCol(CYAN, VIOLET, 0.42), a);
        triC(r, cx, cy - 9, cx + 3, cy - 6, cx, cy - 2, mixCol(CYAN, ROSE, 0.5), (int)(a * 0.9));
        diamond(r, cx, cy - 6, 1.1, 1.8, CYAN_HI, a);
        star(r, cx + 4.5, cy - 8.5, 2.2, CYAN_HI, (int)(a * 0.85));
    }
}

static inline void iconMapScroll(SDL_Renderer* r, int cx, int cy, int a) {
    if (a <= 0) return;
    glow(r, cx, cy, 11.0, GOLD, (int)(a * 0.20));
    // rollers
    fillR(r, cx - 8, cy - 6, 2, 13, GOLD, a);
    fillR(r, cx - 8, cy - 6, 1, 13, GOLD_HI, a);
    fillR(r, cx + 6, cy - 6, 2, 13, GOLD_LO, a);
    fillR(r, cx + 6, cy - 6, 1, 13, GOLD, a);
    diamond(r, cx - 7, cy - 7, 2.4, 2.4, GOLD_HI, a);
    diamond(r, cx - 7, cy + 7, 2.4, 2.4, GOLD_HI, a);
    diamond(r, cx + 7, cy - 7, 2.2, 2.2, GOLD, a);
    diamond(r, cx + 7, cy + 7, 2.2, 2.2, GOLD, a);
    // chart panel
    fillR(r, cx - 6, cy - 5, 12, 11, Col{20, 38, 56}, a);
    fillR(r, cx - 6, cy - 5, 12, 1, KEYLIGHT, (int)(a * 0.5));
    boxR(r, cx - 6, cy - 5, 12, 11, STEEL, (int)(a * 0.85));
    // constellation lines + stars
    lineC(r, cx - 4, cy - 2, cx + 1, cy - 4, CYAN, (int)(a * 0.9));
    lineC(r, cx - 4, cy - 2, cx - 1, cy + 2, CYAN, (int)(a * 0.75));
    lineC(r, cx - 1, cy + 2, cx + 4, cy + 1, CYAN, (int)(a * 0.7));
    fillR(r, cx - 5, cy - 3, 2, 2, CYAN_HI, a);
    fillR(r, cx, cy - 5, 2, 2, CYAN_HI, a);
    fillR(r, cx - 2, cy + 1, 2, 2, CYAN_HI, a);
    fillR(r, cx + 3, cy, 2, 2, CYAN_HI, a);
    // rose-gold marker star
    diamond(r, cx + 3, cy - 3, 2.2, 2.2, GOLD_HI, a);
    fillR(r, cx + 2, cy - 4, 2, 2, WHITE, (int)(a * 0.9));
}

static inline void iconCompassMark(SDL_Renderer* r, int cx, int cy, int a) {
    if (a <= 0) return;
    glow(r, cx, cy, 11.0, GOLD, (int)(a * 0.22));
    ringC(r, cx, cy, 6.6, GOLD_LO, a, 22);
    ringC(r, cx, cy, 6.4, GOLD, a, 22);
    ringC(r, cx, cy, 5.3, GOLD_HI, (int)(a * 0.55), 20);
    disc(r, cx, cy, 5.0, Col{10, 20, 32}, a);
    // diagonal short rays
    for (int i = 0; i < 4; ++i) {
        double ang = ch3::PI * 0.25 + i * ch3::PI * 0.5;
        diamond(r, cx + std::cos(ang) * 3.5, cy + std::sin(ang) * 3.5, 1.3, 1.3, STEEL, (int)(a * 0.85));
    }
    // cardinal star
    diamond(r, cx, cy - 1.3, 1.8, 4.4, GOLD_HI, a);
    diamond(r, cx, cy + 1.3, 1.8, 4.4, SILVER, a);
    diamond(r, cx - 1.2, cy, 4.2, 1.6, SILVER_HI, (int)(a * 0.85));
    diamond(r, cx + 1.2, cy, 4.2, 1.6, GOLD, (int)(a * 0.85));
    disc(r, cx, cy, 1.7, GOLD_HI, a);
    disc(r, cx, cy, 0.8, WHITE, a);
}

static inline void iconGoldKey(SDL_Renderer* r, int cx, int cy, int a) {
    if (a <= 0) return;
    glow(r, cx, cy, 11.0, GOLD, (int)(a * 0.24));
    ringC(r, cx, cy - 4.0, 3.5, GOLD_LO, a, 18);
    ringC(r, cx, cy - 4.0, 2.5, GOLD_HI, a, 18);
    disc(r, cx, cy - 4.0, 1.2, AMBER_HI, a);
    thickC(r, cx, cy - 0.6, cx, cy + 6.4, 2.6, GOLD_LO, a);
    thickC(r, cx, cy - 0.6, cx, cy + 6.2, 1.4, GOLD_HI, a);
    fillR(r, cx + 1, cy + 2, 3, 2, GOLD, a);
    fillR(r, cx + 1, cy + 4, 3, 2, GOLD, a);
    fillR(r, cx + 1, cy + 2, 3, 1, GOLD_HI, a);
    star(r, cx - 3.2, cy - 8.0, 2.2, GOLD_HI, (int)(a * 0.8));
}

static inline void iconBossMirror(SDL_Renderer* r, int cx, int cy, int a) {
    if (a <= 0) return;
    glow(r, cx, cy, 12.0, CRIMSON, (int)(a * 0.30));
    diamond(r, cx, cy, 6.6, 6.9, Col{70, 86, 104}, a);
    diamond(r, cx, cy, 5.4, 5.8, SILVER, a);
    diamond(r, cx, cy, 4.4, 4.9, Col{30, 12, 22}, a);
    diamond(r, cx, cy, 3.4, 3.9, Col{100, 24, 40}, a);
    // crimson slit eye
    diamond(r, cx, cy, 1.6, 3.3, CRIMSON_HI, a);
    fillR(r, cx, cy - 2, 1, 4, WHITE, (int)(a * 0.85));
    glow(r, cx, cy, 7.0, CRIMSON, (int)(a * 0.34));
    // cold steel clasp (no gold on the boss mirror)
    diamond(r, cx, cy - 7.4, 1.6, 1.6, SILVER_HI, a);
    // handle / base
    fillR(r, cx - 1, cy + 6, 2, 2, STEEL, a);
    fillR(r, cx - 1, cy + 6, 1, 2, SILVER_HI, a);
}

static inline void iconPrismMini(SDL_Renderer* r, int cx, int cy, int a) {
    if (a <= 0) return;
    glow(r, cx, cy, 9.0, CYAN, (int)(a * 0.24));
    SDL_Point p[4] = {{cx, cy - 6}, {cx + 4, cy - 1}, {cx, cy + 6}, {cx - 4, cy - 1}};
    polyC(r, p, 4, mixCol(CYAN, VIOLET, 0.45), a);
    triC(r, cx, cy - 6, cx + 4, cy - 1, cx, cy + 6, mixCol(CYAN, SILVER_HI, 0.5), (int)(a * 0.9));
    diamond(r, cx, cy - 1, 1.4, 2.6, CYAN_HI, a);
    lineC(r, cx, cy - 5, cx, cy + 5, WHITE, (int)(a * 0.7));
    star(r, cx + 4, cy - 5, 2.4, CYAN_HI, (int)(a * 0.85));
}

// Mini ornate Big Key (16 px chip size; no oversized art glow).
static inline void iconBigKeyMark(SDL_Renderer* r, int cx, int cy, int a, double pulse) {
    if (a <= 0) return;
    glow(r, cx, cy, 8.5, GOLD, (int)(a * (0.16 + 0.08 * pulse)));
    // crown spikes
    for (int i = -1; i <= 1; ++i) {
        double ang = -ch3::PI * 0.5 + i * 0.62;
        thickC(r, cx + std::cos(ang) * 3.4, cy - 2.6 + std::sin(ang) * 3.4,
               cx + std::cos(ang) * 5.2, cy - 2.6 + std::sin(ang) * 5.2, 1.4, GOLD_HI, a);
    }
    // bow ring + cyan mirror-eye gem
    ringC(r, cx, cy - 2.6, 3.6, GOLD_LO, a, 18);
    ringC(r, cx, cy - 2.6, 2.7, GOLD_HI, a, 18);
    disc(r, cx, cy - 2.6, 1.9, Col{12, 24, 36}, a);
    diamond(r, cx, cy - 2.6, 1.5, 2.0, CYAN_HI, a);
    // shaft + crossguard + teeth
    thickC(r, cx, cy + 0.6, cx, cy + 6.4, 2.6, GOLD_LO, a);
    thickC(r, cx, cy + 0.6, cx, cy + 6.2, 1.4, GOLD_HI, a);
    diamond(r, cx, cy + 0.8, 3.4, 1.6, GOLD, a);
    fillR(r, cx + 1, cy + 2.6, 3, 2, GOLD, a);
    fillR(r, cx + 1, cy + 4.8, 2, 2, GOLD, a);
    fillR(r, cx + 1, cy + 2.6, 3, 1, GOLD_HI, a);
    star(r, cx + 4.2, cy - 7.2, 2.0, GOLD_HI, (int)(a * (0.55 + 0.35 * pulse)));
}

// Mini prism shard (16 px map/legend/wayfinder size; glow capped to ~8 px).
static inline void iconShardMark(SDL_Renderer* r, int cx, int cy, int a, double pulse) {
    if (a <= 0) return;
    glow(r, cx, cy, 8.0, CYAN, (int)(a * (0.20 + 0.10 * pulse)));
    // left / right facets (violet-cyan vs ice, restrained like the world shard)
    SDL_Point p0 = {cx, cy - 6};
    SDL_Point p1 = {cx + 3, cy - 1};
    SDL_Point p2 = {cx, cy + 6};
    SDL_Point p3 = {cx - 3, cy - 1};
    SDL_Point lf[3] = {p0, p3, p2};
    SDL_Point rf[3] = {p0, p1, p2};
    polyC(r, lf, 3, mixCol(CYAN, VIOLET, 0.45), (int)(a * 0.95));
    polyC(r, rf, 3, mixCol(CYAN, SILVER_HI, 0.52), (int)(a * 0.95));
    diamond(r, cx, cy - 0.6, 1.2, 3.4, CYAN_HI, (int)(a * 0.9));
    lineC(r, cx, cy - 5, cx, cy + 5, WHITE, (int)(a * 0.75));
    // prismatic glints
    diamond(r, cx - 1.8, cy - 2.4, 1.0, 1.4, VIOLET_HI, (int)(a * 0.85));
    diamond(r, cx + 1.9, cy + 1.4, 0.9, 1.3, GOLD_HI, (int)(a * 0.85));
    star(r, cx + 4.0, cy - 4.6, 1.9, CYAN_HI, (int)(a * (0.6 + 0.35 * pulse)));
    star(r, cx - 3.8, cy + 3.8, 1.4, VIOLET_HI, (int)(a * 0.55));
}

static inline void markChipBG(SDL_Renderer* r, int cx, int cy, const Col& rim, int a) {
    cutFillGrad(r, cx - 8, cy - 8, 16, 16, 3, Col{15, 24, 36}, Col{5, 8, 15}, a);
    cutOutline(r, cx - 8, cy - 8, 16, 16, 3, rim, (int)(a * 0.85), 1.2);
    fillR(r, cx - 5, cy - 7, 10, 1, KEYLIGHT, (int)(a * 0.35));
}

static inline void drawMarkIcon(SDL_Renderer* r, int mark, int cx, int cy, int a, double phase) {
    if (a <= 0 || mark == 0) return;
    double pu = 0.5 + 0.5 * std::sin(phase * 4.0);
    switch (mark) {
        case MK_CHEST:
            markChipBG(r, cx, cy, AMBER, a); iconChest(r, cx, cy, a, false); break;
        case MK_MAP:
            markChipBG(r, cx, cy, GOLD, a); iconMapScroll(r, cx, cy, a); break;
        case MK_COMPASS:
            markChipBG(r, cx, cy, GOLD, a); iconCompassMark(r, cx, cy, a); break;
        case MK_BIGKEY:
            markChipBG(r, cx, cy, GOLD, a); iconBigKeyMark(r, cx, cy, a, pu);
            break;
        case MK_BIGCHEST:
            markChipBG(r, cx, cy, AMBER_HI, a); iconChest(r, cx, cy, a, true); break;
        case MK_SMALLKEY:
            markChipBG(r, cx, cy, GOLD, a); iconGoldKey(r, cx, cy, a); break;
        case MK_SHARD:
            markChipBG(r, cx, cy, mixCol(CYAN_HI, GOLD_HI, 0.35), a);
            iconShardMark(r, cx, cy, a, pu);
            break;
        case MK_BOSS:
            markChipBG(r, cx, cy, CRIMSON_HI, a); iconBossMirror(r, cx, cy, a); break;
        default: break;
    }
}

// Compass rose (header emblem / card / rose gauge / HUD chip / ping toast / banner).
static inline void drawRose(SDL_Renderer* r, const Font* f, double cx, double cy, double rad,
                            double needleAng, bool hasNeedle, int alpha, const Col& ringCol,
                            double anim, bool labels) {
    if (!r || alpha <= 0 || rad < 4.0) return;
    double p = 0.5 + 0.5 * std::sin(anim * 0.12);
    // Only the live (amber) compass earns a halo; offline/idle roses stay cold.
    if (hasNeedle) glow(r, cx, cy, rad * 1.7, ringCol, (int)(alpha * 0.15));
    if (rad >= 10.0) disc(r, cx, cy, rad * 0.93, Col{7, 11, 19}, (int)(alpha * 0.94));
    ringC(r, cx, cy, rad, ringCol, (int)(alpha * 0.92), 48);
    if (rad >= 10.0) {
        ringC(r, cx, cy, rad * 0.83, mixCol(ringCol, STEEL, 0.55), (int)(alpha * 0.55), 40);
        int ticks = (rad >= 22.0) ? 36 : 24;
        int major = ticks / 4;
        for (int i = 0; i < ticks; ++i) {
            double a = 2.0 * ch3::PI * i / ticks - ch3::PI * 0.5;
            bool big = (i % major == 0);
            double r0 = rad * (big ? 0.74 : 0.86);
            double r1 = rad * 0.98;
            Col tc = big ? mixCol(ringCol, SILVER_HI, 0.45) : mixCol(ringCol, STEEL, 0.45);
            lineC(r, cx + std::cos(a) * r0, cy + std::sin(a) * r0,
                  cx + std::cos(a) * r1, cy + std::sin(a) * r1,
                  tc, (int)(alpha * (big ? 0.9 : 0.42)));
        }
    }
    // 8-point star: cardinal rays (warm only when a live target exists) +
    // diagonal rays (always cold steel/ice).
    double s = rad * 0.66;
    Col rayMain = hasNeedle ? GOLD : mixCol(SILVER, SILVER_HI, 0.45);
    Col rayAlt  = hasNeedle ? mixCol(ringCol, SILVER_HI, 0.5) : STEEL;
    for (int i = 0; i < 4; ++i) {
        double a = i * ch3::PI * 0.5 - ch3::PI * 0.5;
        double aL = a - ch3::PI * 0.5, aR = a + ch3::PI * 0.5;
        double tip = s * ((i % 2 == 0) ? 1.0 : 0.84);
        Col c0 = (i % 2 == 0) ? rayMain : rayAlt;
        triC(r, cx, cy, cx + std::cos(aL) * s * 0.22, cy + std::sin(aL) * s * 0.22,
             cx + std::cos(a) * tip, cy + std::sin(a) * tip, c0, (int)(alpha * 0.88));
        triC(r, cx, cy, cx + std::cos(aR) * s * 0.22, cy + std::sin(aR) * s * 0.22,
             cx + std::cos(a) * tip, cy + std::sin(a) * tip, shadeCol(c0, 0.6), (int)(alpha * 0.88));
    }
    for (int i = 0; i < 4; ++i) {
        double a = i * ch3::PI * 0.5 - ch3::PI * 0.25;
        double aL = a - ch3::PI * 0.5, aR = a + ch3::PI * 0.5;
        double tip = s * 0.56;
        Col d0 = (i % 2 == 0) ? mixCol(STEEL, SILVER_HI, 0.35) : STEEL;
        triC(r, cx, cy, cx + std::cos(aL) * s * 0.18, cy + std::sin(aL) * s * 0.18,
             cx + std::cos(a) * tip, cy + std::sin(a) * tip, d0, (int)(alpha * 0.82));
        triC(r, cx, cy, cx + std::cos(aR) * s * 0.18, cy + std::sin(aR) * s * 0.18,
             cx + std::cos(a) * tip, cy + std::sin(a) * tip, shadeCol(d0, 0.62), (int)(alpha * 0.82));
    }
    disc(r, cx, cy, rad * 0.14, hasNeedle ? GOLD_HI : SILVER_HI, alpha);
    disc(r, cx, cy, rad * 0.07, WHITE, alpha);
    if (hasNeedle) {
        double ca = std::cos(needleAng), sa = std::sin(needleAng);
        double nx = -sa, ny = ca;
        double lenT = rad * 0.88, lenB = rad * 0.56;
        double wN = std::max(1.7, rad * 0.13);
        // tail
        triC(r, cx + nx * wN, cy + ny * wN, cx - nx * wN, cy - ny * wN,
             cx - ca * lenB, cy - sa * lenB, mixCol(STEEL, CYAN, 0.35), (int)(alpha * 0.92));
        // head
        triC(r, cx + nx * wN, cy + ny * wN, cx - nx * wN, cy - ny * wN,
             cx + ca * lenT, cy + sa * lenT, GOLD_HI, alpha);
        triC(r, cx + nx * wN * 0.45, cy + ny * wN * 0.45, cx - nx * wN * 0.45, cy - ny * wN * 0.45,
             cx + ca * lenT * 0.86, cy + sa * lenT * 0.86, WHITE, (int)(alpha * 0.8));
        glow(r, cx + ca * lenT * 0.78, cy + sa * lenT * 0.78, rad * 0.36, GOLD_HI,
              (int)(alpha * (0.26 + 0.22 * p)));
        disc(r, cx, cy, std::max(1.6, rad * 0.11), GOLD_HI, alpha);
        disc(r, cx, cy, std::max(0.7, rad * 0.05), WHITE, alpha);
    }
    if (labels && f && rad >= 24.0) {
        double lr = rad + 9.0;
        textC(r, *f, "N", (int)std::lround(cx), (int)std::lround(cy - lr - 4), 1, hasNeedle ? GOLD_HI : SILVER_HI, alpha, true);
        textC(r, *f, "S", (int)std::lround(cx), (int)std::lround(cy + lr - 3), 1, C_STEEL_HI, (int)(alpha * 0.9), true);
        textC(r, *f, "W", (int)std::lround(cx - lr - 3), (int)std::lround(cy - 4), 1, C_STEEL_HI, (int)(alpha * 0.9), true);
        textC(r, *f, "E", (int)std::lround(cx + lr + 3), (int)std::lround(cy - 4), 1, C_STEEL_HI, (int)(alpha * 0.9), true);
    }
}

static inline double needleAngle(const Model& m) {
    if (!m.view || !m.hasCompass || m.targetRoom < 0) return -ch3::PI * 0.5;
    int cur = currentRoomOf(m);
    if (cur < 0 || cur == m.targetRoom) return -ch3::PI * 0.5;
    Box a = roomBox(cur), b = roomBox(m.targetRoom);
    double dx = (b.x + b.w * 0.5) - (a.x + a.w * 0.5);
    double dy = (b.y + b.h * 0.5) - (a.y + a.h * 0.5);
    if (std::fabs(dx) < 0.001 && std::fabs(dy) < 0.001) return -ch3::PI * 0.5;
    return std::atan2(dy, dx);
}

// ---- corridor badges / legend samples ---------------------------------------
static inline void badgeDisc(SDL_Renderer* r, double cx, double cy, double rad, const Col& rim, int a) {
    disc(r, cx, cy, rad + 1.1, Col{3, 6, 11}, (int)(a * 0.92));
    disc(r, cx, cy, rad, Col{10, 16, 26}, a);
    ringC(r, cx, cy, rad, rim, (int)(a * 0.95), 24);
}

static inline void drawPairBadge(SDL_Renderer* r, int style, double cx, double cy, int a, double anim) {
    if (a <= 0) return;
    double p = 0.5 + 0.5 * std::sin(anim * 0.14);
    switch (style) {
        case ST_SMALL: {
            // crimson lock ring + amber keyhole glyph (small-key door)
            badgeDisc(r, cx, cy, 6.4, CRIMSON_HI, a);
            ringC(r, cx, cy - 1.6, 2.6, GOLD_LO, a, 16);
            ringC(r, cx, cy - 1.6, 2.0, GOLD_HI, a, 16);
            disc(r, cx, cy - 1.6, 1.05, Col{10, 16, 26}, a);
            thickC(r, cx, cy + 0.5, cx, cy + 3.8, 2.6, GOLD_HI, a);
            fillR(r, (int)std::lround(cx - 1.6), (int)std::lround(cy + 3.2), 4, 1, GOLD_HI, a);
            break;
        }
        case ST_BIG: {
            // crimson lock ring + amber key glyph (big-key door)
            glow(r, cx, cy, 9.0, GOLD, (int)(a * (0.16 + 0.10 * p)));
            badgeDisc(r, cx, cy, 6.6, CRIMSON_HI, a);
            ringC(r, cx, cy - 2.6, 2.7, GOLD_LO, a, 16);
            ringC(r, cx, cy - 2.6, 2.0, GOLD_HI, a, 16);
            disc(r, cx, cy - 2.6, 1.0, AMBER_HI, a);
            thickC(r, cx, cy + 0.2, cx, cy + 4.6, 2.2, GOLD_HI, a);
            fillR(r, (int)std::lround(cx + 0.8), (int)std::lround(cy + 1.6), 2, 2, GOLD_HI, a);
            fillR(r, (int)std::lround(cx + 0.8), (int)std::lround(cy + 3.4), 2, 2, GOLD_HI, a);
            break;
        }
        case ST_SEAL: {
            // crimson sealed ring + cold steel padlock (no key glyph)
            badgeDisc(r, cx, cy, 6.4, CRIMSON, a);
            arcC(r, cx, cy - 1.0, 2.9, ch3::PI, 2.0 * ch3::PI, SILVER_HI, a, 14, 2.2);
            fillR(r, (int)std::lround(cx - 2.9), (int)std::lround(cy - 1.2), 2, 2, SILVER_HI, a);
            fillR(r, (int)std::lround(cx + 0.9), (int)std::lround(cy - 1.2), 2, 2, SILVER_HI, a);
            fillR(r, (int)std::lround(cx - 3.8), (int)std::lround(cy - 0.4), 8, 5, SILVER, a);
            fillR(r, (int)std::lround(cx - 3.8), (int)std::lround(cy - 0.4), 8, 1, SILVER_HI, a);
            fillR(r, (int)std::lround(cx - 3.8), (int)std::lround(cy + 4), 8, 1, Col{70, 86, 104}, a);
            disc(r, cx, cy + 1.6, 1.25, Col{10, 16, 26}, a);
            fillR(r, (int)std::lround(cx - 0.6), (int)std::lround(cy + 2.0), 2, 2, Col{10, 16, 26}, a);
            break;
        }
        case ST_AMBUSH: {
            glow(r, cx, cy, 10.0, CRIMSON, (int)(a * (0.3 + 0.2 * p)));
            badgeDisc(r, cx, cy, 6.0, CRIMSON_HI, a);
            // crimson eye
            SDL_Point p1[3] = {{(int)std::lround(cx - 4), (int)std::lround(cy)}, {(int)std::lround(cx), (int)std::lround(cy - 3)}, {(int)std::lround(cx + 4), (int)std::lround(cy)}};
            SDL_Point p2[3] = {{(int)std::lround(cx - 4), (int)std::lround(cy)}, {(int)std::lround(cx), (int)std::lround(cy + 3)}, {(int)std::lround(cx + 4), (int)std::lround(cy)}};
            polyC(r, p1, 3, CRIMSON_HI, a);
            polyC(r, p2, 3, CRIMSON, a);
            diamond(r, cx, cy, 1.3, 2.4, Col{30, 8, 14}, a);
            fillR(r, (int)std::lround(cx), (int)std::lround(cy - 1), 1, 2, WHITE, (int)(a * 0.9));
            break;
        }
        case ST_BOSS:
        case ST_BOSS_OPEN: {
            glow(r, cx, cy, 11.0, CRIMSON, (int)(a * (0.34 + 0.22 * p)));
            badgeDisc(r, cx, cy, 6.2, CRIMSON_HI, a);
            // tiny cold-steel mirror + crimson slit
            diamond(r, cx, cy, 3.8, 4.4, SILVER, a);
            diamond(r, cx, cy, 2.7, 3.2, Col{34, 12, 24}, a);
            diamond(r, cx, cy, 1.1, 2.4, CRIMSON_HI, a);
            fillR(r, (int)std::lround(cx), (int)std::lround(cy - 1), 1, 2, WHITE, (int)(a * 0.9));
            break;
        }
        default: break;
    }
}

// Draw one corridor line (already ordered from -> to) in a given style.
static inline void drawCorridorStyle(SDL_Renderer* r, const double* xs, const double* ys, int n,
                                     int style, int arrowMode, double anim) {
    if (n < 2) return;
    double p = 0.5 + 0.5 * std::sin(anim * 0.16);
    // dark casing for readability on the chart
    strokePoly(r, xs, ys, n, 4.2, Col{3, 4, 6}, 190);
    switch (style) {
        case ST_OPEN: {
            // passable = cold cyan/steel
            strokePoly(r, xs, ys, n, 2.0, mixCol(CYAN_LO, C_OPEN, 0.58), 220);
            strokePoly(r, xs, ys, n, 0.8, CYAN_HI, 105);
            for (int e = 0; e < 2; ++e) {
                double ex = (e == 0) ? xs[0] : xs[n - 1];
                double ey = (e == 0) ? ys[0] : ys[n - 1];
                disc(r, ex, ey, 2.2, mixCol(C_OPEN, CYAN_HI, 0.55), 220);
                disc(r, ex, ey, 0.9, WHITE, 200);
            }
            break;
        }
        case ST_SMALL: {
            // key-locked = crimson dashed (badge glyph carries the key)
            strokePolyDashed(r, xs, ys, n, 4.0, 2.8, 0.0, 2.0, CRIMSON_LO, 235);
            strokePolyDashed(r, xs, ys, n, 4.0, 2.8, 0.0, 0.9, mixCol(CRIMSON, CRIMSON_HI, 0.5), 160);
            break;
        }
        case ST_BIG: {
            strokePolyDashed(r, xs, ys, n, 5.0, 2.4, 0.0, 2.2, CRIMSON_LO, 235);
            strokePolyDashed(r, xs, ys, n, 5.0, 2.4, 0.0, 0.95, mixCol(CRIMSON_HI, GOLD_HI, 0.35), 170);
            break;
        }
        case ST_SEAL: {
            strokePolyDashed(r, xs, ys, n, 3.0, 3.4, 0.0, 1.8, mixCol(CRIMSON_LO, Col{62, 74, 90}, 0.42), 220);
            strokePolyDashed(r, xs, ys, n, 3.0, 3.4, 0.0, 0.75, CRIMSON, 72);
            break;
        }
        case ST_ONEWAY: {
            strokePolyDashed(r, xs, ys, n, 5.0, 2.2, 0.0, 2.0, VIOLET_LO, 235);
            strokePolyDashed(r, xs, ys, n, 5.0, 2.2, 0.0, 0.95, VIOLET_HI, 170);
            // arrow toward the blocked end
            double ex, ey, dx, dy;
            if (arrowMode == 2) {
                ex = xs[0]; ey = ys[0]; dx = xs[0] - xs[1]; dy = ys[0] - ys[1];
            } else {
                ex = xs[n - 1]; ey = ys[n - 1]; dx = xs[n - 1] - xs[n - 2]; dy = ys[n - 1] - ys[n - 2];
            }
            double len = std::sqrt(dx * dx + dy * dy);
            if (len > 1e-6) {
                dx /= len; dy /= len;
                // keep the whole arrowhead inside the corridor gap (tip ~1.5px before the tile edge)
                drawArrowHead(r, ex - dx * 1.5, ey - dy * 1.5, dx, dy, 8.0, VIOLET_HI, 250);
            }
            break;
        }
        case ST_AMBUSH: {
            strokePolyDashed(r, xs, ys, n, 3.4, 3.0, 0.0, 2.0, CRIMSON_LO, 235);
            strokePolyDashed(r, xs, ys, n, 3.4, 3.0, 0.0, 0.9, CRIMSON_HI, 150);
            break;
        }
        case ST_BOSS:
        case ST_BOSS_OPEN: {
            if (style == ST_BOSS_OPEN) {
                strokePoly(r, xs, ys, n, 2.4, CRIMSON, 235);
                strokePoly(r, xs, ys, n, 0.9, CRIMSON_HI, 165);
            } else {
                strokePolyDashed(r, xs, ys, n, 3.6, 2.8, 0.0, 2.2, CRIMSON_LO, 235);
                strokePolyDashed(r, xs, ys, n, 3.6, 2.8, 0.0, 0.9, CRIMSON_HI, 155);
            }
            double ex = xs[n - 1], ey = ys[n - 1];
            double dx = xs[n - 1] - xs[n - 2], dy = ys[n - 1] - ys[n - 2];
            double len = std::sqrt(dx * dx + dy * dy);
            if (len > 1e-6) {
                dx /= len; dy /= len;
                drawArrowHead(r, ex + dx * 0.5, ey + dy * 0.5, dx, dy, 7.2, CRIMSON_HI, 225);
            }
            (void)p;
            break;
        }
        default: break;
    }
}

// Legend sample for a door state (draws a 16 px sample line + optional badge/arrow).
static inline void drawLegendDoorSample(SDL_Renderer* r, int style, int x, int yc, int a, double anim) {
    double xs[2] = {(double)x, (double)x + 16.0};
    double ys[2] = {(double)yc, (double)yc};
    int arrowMode = (style == ST_ONEWAY) ? 1 : 0;
    if (style == ST_SMALL || style == ST_BIG || style == ST_SEAL || style == ST_AMBUSH || style == ST_BOSS) {
        // line + badge in the middle
        strokePolyDashed(r, xs, ys, 2, 4.0, 2.4, 0.0, 2.2,
                         (style == ST_SEAL) ? mixCol(CRIMSON_LO, Col{62, 74, 90}, 0.42) : CRIMSON_LO, (int)(a * 0.95));
        drawPairBadge(r, style, x + 8.0, yc, a, anim);
    } else {
        drawCorridorStyle(r, xs, ys, 2, style, arrowMode, anim);
    }
}

// ============================================================================
//  MAP OVERLAY PIECES
// ============================================================================
static inline void drawMapBackdrop(SDL_Renderer* r, double anim) {
    // Opaque deep-space scrim (no HUD/world bleed-through). Deliberately avoids
    // giant additive glow ellipses: the panel covers most of the backdrop, so
    // cheap gradient bands + a small star field give the same look at a tiny
    // fraction of the software-renderer cost. (One-shot overlay: keep < ~5 ms.)
    {
        SDL_BlendMode prev;
        SDL_GetRenderDrawBlendMode(r, &prev);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
        fillR(r, 0, 0, 800, 600, C_BACK, 255);
        vgrad(r, 0, 0, 800, 90, Col{8, 10, 13}, 255, C_BACK, 255);
        vgrad(r, 0, 510, 800, 90, C_BACK, 255, Col{2, 3, 4}, 255);
        SDL_SetRenderDrawBlendMode(r, prev);
    }
    hgrad(r, 0, 0, 40, 600, Col{2, 3, 5}, 215, Col{2, 3, 5}, 0);
    hgrad(r, 760, 0, 40, 600, Col{2, 3, 5}, 0, Col{2, 3, 5}, 215);
    // star chart field (deterministic; 18 quiet stars, mostly ice-cyan)
    for (int i = 0; i < 18; ++i) {
        double x = phash01((unsigned)(i * 37 + 11)) * 800.0;
        double y = phash01((unsigned)(i * 91 + 5)) * 600.0;
        double b = phash01((unsigned)(i * 53 + 7));
        int a = 14 + (int)(b * 60);
        int sz = (b > 0.86) ? 2 : 1;
        fillR(r, (int)x, (int)y, sz, sz, (i % 8 == 0) ? GOLD_HI : CYAN_HI, a);
    }
    // faint cold armillary arcs behind the panel (visible in the margins)
    double p = 0.5 + 0.5 * std::sin(anim * 0.03);
    ellRingC(r, 400, 300, 374, 374, STEEL, 20, 1.4, 48);
    ellRingC(r, 400, 300, 354, 354, CYAN_LO, 16, 1.2, 48);
    for (int i = 0; i < 16; ++i) {
        double a = 2.0 * ch3::PI * i / 16.0 + anim * 0.002;
        lineC(r, 400 + std::cos(a) * 362, 300 + std::sin(a) * 362,
              400 + std::cos(a) * 374, 300 + std::sin(a) * 374, STEEL, 20);
    }
    // two quiet cyan margin glints (no gold / rose sparkle)
    star(r, 18, 18, 3.0, CYAN_HI, (int)(48 + 30 * p));
    star(r, 786, 580, 3.2, CYAN_HI, (int)(42 + 26 * p));
}

static inline void drawOuterPanel(SDL_Renderer* r, double anim) {
    // Opaque cut-corner glass panel: one gradient pass + rim lines + fittings
    // (replaces glassBevel + inner field = ~2x cheaper, same silhouette/finish).
    // Cold steel/cyan frame only: no rose-gold fittings, jewels or rivets.
    mapPanel(r, 30, 26, 740, 548, 16, Col{13, 17, 22}, Col{5, 6, 8}, mixCol(STEEL, CYAN_LO, 0.35), 225, true);
    // sparse cold star-chart dust inside the panel
    for (int i = 0; i < 14; ++i) {
        double x = 44.0 + phash01((unsigned)(i * 71 + 3)) * 712.0;
        double y = 40.0 + phash01((unsigned)(i * 43 + 9)) * 520.0;
        int a = 10 + (int)(phash01((unsigned)(i * 17 + 1)) * 26);
        fillR(r, (int)x, (int)y, 1, 1, (i % 5 == 0) ? SILVER_HI : CYAN_HI, a);
    }
    // subtle top sheen band
    for (int i = 0; i < 6; ++i) {
        int inset = 16 - (i < 16 ? 16 - i : 0);
        fillR(r, 46 + inset, 36 + i, 708 - inset * 2, 1, KEYLIGHT, (int)(11 * (1.0 - i / 6.0)));
    }
    // quiet cold centre marks + side ticks (replaces rose-gold jewels/rivets)
    double p = 0.5 + 0.5 * std::sin(anim * 0.08);
    diamond(r, 400, 29, 4.6, 2.8, Col{20, 28, 36}, 230);
    diamond(r, 400, 29, 2.0, 1.3, CYAN_HI, (int)(118 + 28 * p));
    diamond(r, 400, 570, 4.2, 2.4, Col{18, 25, 32}, 225);
    diamond(r, 400, 570, 1.8, 1.1, CYAN, 110);
    for (int s = 0; s < 2; ++s) {
        double x = s ? 766.0 : 34.0;
        diamond(r, x, 300, 3.0, 4.8, Col{22, 30, 38}, 215);
        diamond(r, x, 300, 1.4, 2.4, CYAN_HI, 130);
        diamond(r, x, 171, 2.2, 2.4, STEEL, 135);
        diamond(r, x, 429, 2.2, 2.4, STEEL, 135);
    }
}

static inline void drawMapHeader(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    const ch3::Ch3View* v = m.view;
    const ch3::Ch3RoomState* st = safeStates(m);
    (void)st;
    int keys = v ? v->smallKeys : 0;
    int bigKey = v ? v->bigKey : 0;
    int shards = 0;
    unsigned int sm = v ? (v->shardMask & 0xFu) : 0u;
    for (int i = 0; i < 4; ++i) if ((sm >> i) & 1u) shards++;
    int hasCannon = v ? v->hasCannon : 0;
    double p = 0.5 + 0.5 * std::sin(anim * 0.12);

    // ---- emblem with target needle ----
    bool needle = m.hasCompass && m.targetRoom >= 0;
    ringC(r, 76, 67, 27.0, STEEL, 110, 44);
    ringC(r, 76, 67, 25.0, CYAN_LO, 88, 44);
    for (int i = 0; i < 12; ++i) {
        double a = 2.0 * ch3::PI * i / 12.0 + anim * 0.004;
        diamond(r, 76 + std::cos(a) * 27.0, 67 + std::sin(a) * 27.0, 1.6, 1.6, (i % 3 == 0) ? CYAN_HI : STEEL, 145);
    }
    drawRose(r, &f, 76, 67, 22.0, needleAngle(m), needle, 255, needle ? GOLD : STEEL,
             anim, false);
    if (needle && m.targetRoom == currentRoomOf(m)) {
        ringC(r, 76, 67, 24.5 + 2.0 * p, GOLD_HI, (int)(72 + 72 * p), 36);
    }

    // ---- title ---- (no large additive glow: shadow + bright serif pixels carry it)
    text(r, f, "THE GLASS", 112, 39, 3, SILVER_HI, 255, true);
    text(r, f, "PALACE", 289, 39, 3, CYAN_HI, 255, true);
    // subtitle
    text(r, f, "PALACE MAP", 113, 65, 2, CYAN, 255, true);
    {
        int px = 239, py = 66, pw = 96, ph = 16;
        cutFillGrad(r, px, py, pw, ph, 4, Col{13, 18, 25}, Col{6, 8, 11}, 240);
        cutOutline(r, px, py, pw, ph, 4, STEEL, 170, 1.0);
        fillR(r, px + 5, py + 1, pw - 10, 1, KEYLIGHT, 42);
        textC(r, f, "EASTERN PALACE", px + pw / 2, py + 5, 1, C_STEEL_HI, 240, true);
    }
    // underline flourish
    fillR(r, 113, 86, 284, 1, STEEL, 105);
    fillR(r, 113, 87, 284, 1, KEYLIGHT, 22);
    diamond(r, 113, 86, 2.4, 2.4, CYAN_HI, 150);
    diamond(r, 397, 86, 2.4, 2.4, CYAN_HI, 150);
    diamond(r, 255, 86, 1.6, 1.6, STEEL, 135);

    // ---- close hint (TAB / M / E) ----
    {
        int kx = 626;
        kx += drawKeycap(r, f, kx, 42, "TAB", 255) + 4;
        text(r, f, "/", kx, 47, 1, SILVER_LO, 220, true); kx += 10;
        kx += drawKeycap(r, f, kx, 42, "M", 255) + 4;
        text(r, f, "/", kx, 47, 1, SILVER_LO, 220, true); kx += 10;
        kx += drawKeycap(r, f, kx, 42, "E", 255) + 7;
        text(r, f, "CLOSE", kx, 46, 2, SILVER, 255, true);
    }

    // ---- progress strip (recessed cold glass, two clean rows at scale 2) ----
    // ROOMS / CLEARED counts live in the 1F / 2F panel headers, so every count
    // in the header is readable at scale 2.
    cutFillGrad(r, 404, 62, 352, 36, 6, Col{6, 8, 11}, Col{3, 4, 6}, 205);
    cutOutline(r, 404, 62, 352, 36, 6, STEEL, 90, 1.0);
    fillR(r, 410, 63, 340, 1, KEYLIGHT, 18);
    char buf[32];
    // row 1 (text y=65, icon centre y=72): small keys / big key / shards
    {
        const int yT = 65, yC = 72;
        int x = 412;
        // small keys: key icon + n / 2
        drawSmallKeyIcon(r, x + 6.0, yC + 0.5, 0.72, keys > 0, 255, 0.0);
        snprintf(buf, sizeof(buf), "%d/%d", keys, ch3::SMALL_KEY_TOTAL);
        text(r, f, buf, x + 16, yT, 2, keys > 0 ? GOLD_HI : SILVER_LO, 255, true);
        x += 16 + textW(buf, 2) + 12;
        // big key: icon + label
        drawBigKeyIcon(r, x + 8.0, yC + 1.6, 0.58, bigKey != 0, 255, 0.0);
        text(r, f, "BIG KEY", x + 18, yT, 2, bigKey ? mixCol(GOLD_HI, SILVER_HI, 0.3) : C_STEEL_HI, 255, true);
        x += 18 + textW("BIG KEY", 2) + 12;
        // shards: 4 pips + label + count
        for (int i = 0; i < 4; ++i) {
            bool have = ((sm >> i) & 1u) != 0u;
            double cx = (double)(x + 5 + i * 9);
            Col acc = shardAccent(i);
            diamond(r, cx, yC, 4.0, 4.4, Col{16, 22, 30}, 255);
            diamondO(r, cx, yC, 4.0, 4.4, have ? acc : Col{62, 78, 94}, 230);
            diamond(r, cx, yC, 2.0, 2.3, have ? mixCol(acc, WHITE, 0.4) : Col{24, 34, 44}, 255);
        }
        text(r, f, "SHARDS", x + 40, yT, 2, C_STEEL_HI, 245, true);
        snprintf(buf, sizeof(buf), "%d/4", shards);
        text(r, f, buf, x + 40 + textW("SHARDS", 2) + 7, yT, 2, shards > 0 ? CYAN : SILVER_LO, 255, true);
    }
    // row 2 (text y=82, icon centre y=89): prism cannon / map / compass
    {
        const int yT = 82, yC = 89;
        int x = 412;
        iconPrismMini(r, x + 7, yC, hasCannon ? 255 : 120);
        text(r, f, "PRISM CANNON", x + 18, yT, 2, hasCannon ? mixCol(SILVER, C_STEEL_HI, 0.35) : SILVER_LO, 255, true);
        x += 18 + textW("PRISM CANNON", 2) + 12;
        iconMapScroll(r, x + 8, yC, m.hasMap ? 255 : 110);
        text(r, f, "MAP", x + 18, yT, 2, m.hasMap ? mixCol(SILVER, C_STEEL_HI, 0.35) : SILVER_LO, 255, true);
        x += 18 + textW("MAP", 2) + 12;
        iconCompassMark(r, x + 8, yC, m.hasCompass ? 255 : 110);
        text(r, f, "COMPASS", x + 18, yT, 2, m.hasCompass ? mixCol(SILVER, C_STEEL_HI, 0.35) : SILVER_LO, 255, true);
    }
}

static inline void drawMapBanner(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    const ch3::Ch3View* v = m.view;
    const int cur = currentRoomOf(m);
    double p = 0.5 + 0.5 * std::sin(anim * 0.16);
    bool hasTgt = m.hasCompass && m.targetRoom >= 0;
    Col rim = m.hasCompass ? (hasTgt ? GOLD : C_OPEN) : STEEL;
    mapPanel(r, 48, 100, 704, 24, 7, Col{12, 16, 22}, Col{5, 6, 9}, rim, 225, false);

    if (m.hasCompass) {
        bool atHere = hasTgt && m.targetRoom == cur;
        drawRose(r, &f, 67, 112, 8.6, needleAngle(m), hasTgt, 255, hasTgt ? GOLD_HI : C_OPEN, anim, false);
        if (hasTgt) {
            text(r, f, "COMPASS", 82, 109, 1, C_STEEL_HI, 255, true);
            text(r, f, "TARGET", 130, 109, 1, mixCol(GOLD, SILVER_HI, 0.2), 240, true);
            diamond(r, 174, 112, 3.0, 3.4, GOLD_HI, 235);
            const ch3::Ch3RoomDef& rd = ch3::roomDef(m.targetRoom);
            const char* code = rd.code ? rd.code : "??";
            const char* name = rd.name ? rd.name : "";
            text(r, f, code, 183, 105, 2, GOLD_HI, 255, true);
            diamond(r, 212, 112, 3.0, 3.4, GOLD_HI, 235);
            text(r, f, name, 221, 105, 2, SILVER_HI, 255, true);
            if (atHere) {
                textR(r, f, "HERE - IN THIS ROOM", 738, 109, 1, GOLD_HI, 255, true);
            } else {
                int rooms = 0;
                for (int i = 0; i < ch3::ROOM_COUNT; ++i) if ((m.pathMask >> i) & 1u) rooms++;
                int steps = rooms > 0 ? rooms - 1 : 0;
                char sb[24];
                snprintf(sb, sizeof(sb), "%d STEP%s", steps, steps == 1 ? "" : "S");
                textR(r, f, sb, 738, 109, 1, C_STEEL_HI, 255, true);
                // small route pips
                for (int i = 0; i < steps && i < 8; ++i) {
                    int px = 618 + i * 6;
                    diamond(r, px, 112, 1.8, 1.8, GOLD_HI, (int)(105 + 70 * p));
                }
            }
        } else {
            text(r, f, "COMPASS", 82, 109, 1, C_STEEL_HI, 255, true);
            text(r, f, "ALL CLEAR", 183, 105, 2, C_MINT, 255, true);
            textR(r, f, "NOTHING REMAINS", 738, 109, 1, mixCol(C_MINT, SILVER_HI, 0.45), 240, true);
            diamond(r, 352, 112, 3.0, 3.4, C_MINT, 200);
        }
    } else {
        drawRose(r, &f, 67, 112, 8.6, -ch3::PI * 0.5, false, 150, SILVER_LO, anim, false);
        int tw = textW("COMPASS WILL MARK WHAT REMAINS", 2);
        int x0 = 400 - (16 + 12 + tw) / 2;
        drawRose(r, &f, x0 + 8, 112, 8.0, -ch3::PI * 0.5, false, 190, SILVER_LO, anim, false);
        text(r, f, "COMPASS WILL MARK WHAT REMAINS", x0 + 28, 105, 2, mixCol(SILVER, CYAN, 0.42), 232, true);
        diamond(r, 600, 112, 2.2, 2.2, STEEL, 135);
        diamond(r, 612, 112, 2.2, 2.2, STEEL, 135);
    }
    (void)v;
}

static inline void drawChartPanels(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    const ch3::Ch3RoomState* st = safeStates(m);
    // ---- 1F panel ----
    mapPanel(r, 48, 130, 520, 386, 10, Col{12, 16, 21}, Col{5, 7, 9}, mixCol(STEEL, CYAN_LO, 0.35), 215, true);
    // cold dot lattice + faint astrolabe behind the tiles
    for (int y = 164; y <= 492; y += 26)
        for (int x = 68; x <= 552; x += 26)
            fillR(r, x, y, 1, 1, CYAN, 12);
    ellRingC(r, 308, 300, 122, 122, STEEL, 16, 1.2, 48);
    ellRingC(r, 308, 300, 160, 160, CYAN_LO, 12, 1.0, 48);
    for (int i = 0; i < 16; ++i) {
        double a = 2.0 * ch3::PI * i / 16.0 + anim * 0.0018;
        lineC(r, 308 + std::cos(a) * 123, 300 + std::sin(a) * 123,
              308 + std::cos(a) * 131, 300 + std::sin(a) * 131, STEEL, 18);
    }
    // title strip
    {
        int vis = 0, cleared = 0;
        for (int i = 0; i < 15; ++i) { if (st[i].visited) vis++; if (st[i].cleared) cleared++; }
        text(r, f, "1F", 60, 134, 2, SILVER, 255, true);
        text(r, f, "LOWER PALACE", 90, 140, 1, mixCol(STEEL, CYAN, 0.42), 235, true);
        // readable scale-2 counts: CLEARED 0/21 + 8/15 ROOMS (right-aligned)
        text(r, f, "CLEARED", 282, 134, 2, C_STEEL_HI, 235, true);
        char b[24];
        snprintf(b, sizeof(b), "%d/%d", cleared, ch3::ROOM_COUNT);
        text(r, f, b, 282 + textW("CLEARED", 2) + 7, 134, 2,
             cleared > 0 ? mixCol(C_MINT, C_STEEL_HI, 0.35) : SILVER_LO, 255, true);
        snprintf(b, sizeof(b), "%d/15", vis);
        textR(r, f, "ROOMS", 556, 134, 2, C_STEEL_HI, 235, true);
        textR(r, f, b, 556 - textW("ROOMS", 2) - 7, 134, 2, SILVER, 255, true);
        fillR(r, 58, 152, 500, 1, STEEL, 95);
        fillR(r, 58, 153, 500, 1, KEYLIGHT, 20);
        diamond(r, 308, 152, 2.4, 2.0, CYAN_HI, 140);
    }
    // entrance label under 1A
    {
        int tw = textW("ENTRANCE", 1);
        textC(r, f, "ENTRANCE", 308, 505, 1, mixCol(STEEL, CYAN, 0.4), 205, true);
        diamond(r, 308 - tw / 2 - 8, 508, 2.0, 2.0, CYAN, 135);
        diamond(r, 308 + tw / 2 + 8, 508, 2.0, 2.0, CYAN, 135);
        // tiny gate glyph
        fillR(r, 308 - tw / 2 - 20, 505, 2, 7, STEEL, 150);
        fillR(r, 308 - tw / 2 - 15, 505, 2, 7, STEEL, 150);
        fillR(r, 308 - tw / 2 - 20, 504, 7, 2, SILVER, 160);
    }

    // ---- 2F panel ----
    mapPanel(r, 578, 130, 174, 386, 10, Col{12, 16, 21}, Col{5, 7, 9}, mixCol(STEEL, CYAN_LO, 0.35), 215, true);
    for (int y = 162; y <= 492; y += 26)
        for (int x = 598; x <= 736; x += 26)
            fillR(r, x, y, 1, 1, CYAN, 12);
    ellRingC(r, 664, 330, 60, 210, STEEL, 15, 1.2, 40);
    ellRingC(r, 664, 330, 80, 250, CYAN_LO, 11, 1.0, 40);
    {
        int vis = 0;
        for (int i = 15; i < ch3::ROOM_COUNT; ++i) if (st[i].visited) vis++;
        text(r, f, "2F", 590, 134, 2, SILVER, 255, true);
        text(r, f, "UPPER PALACE", 620, 140, 1, mixCol(STEEL, CYAN, 0.42), 235, true);
        char b[16];
        snprintf(b, sizeof(b), "%d/6", vis);
        textR(r, f, b, 738, 134, 2, SILVER, 255, true);
        fillR(r, 588, 152, 154, 1, STEEL, 95);
        fillR(r, 588, 153, 154, 1, KEYLIGHT, 20);
        diamond(r, 664, 152, 2.4, 2.0, CYAN_HI, 140);
    }
    // 2F bottom caption (stairs link)
    {
        // tiny stair glyph
        for (int i = 0; i < 3; ++i) {
            fillR(r, 606 + i * 4, 507 - i * 3, 5, 3, SILVER, 175);
            fillR(r, 606 + i * 4, 507 - i * 3, 5, 1, SILVER_HI, 190);
        }
        text(r, f, "2A REACHED FROM 1O", 627, 502, 1, mixCol(VIOLET_HI, STEEL, 0.45), 195, true);
    }
}

// ---- top band: stairs plate + connectors + path threads ---------------------
static inline void drawStairsPlate(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    const ch3::Ch3View* v = m.view;
    unsigned int locks = v ? v->openLocks : 0u;
    bool open = ((locks >> ch3::LB_PAIR_22) & 1u) != 0u;
    bool onPath = m.hasCompass && m.targetRoom >= 0 && ((m.pathMask >> ch3::R_1O) & 1u);
    double p = 0.5 + 0.5 * std::sin(anim * 0.16);
    int x = kStairsX, y = kStairsY, w = kStairsW, h = kStairsH;
    // shadow + body
    fillR(r, x + 2, y + 3, w, h, Col{2, 3, 5}, 130);
    if (onPath) glow(r, x + w / 2, y + h / 2, 42, GOLD, (int)(22 + 14 * p), 0.7);
    cutFillGrad(r, x, y, w, h, 6, open ? Col{18, 23, 29} : Col{16, 16, 24},
                open ? Col{9, 11, 14} : Col{8, 8, 12}, 248);
    cutOutline(r, x, y, w, h, 6, onPath ? GOLD : (open ? mixCol(STEEL, CYAN, 0.35) : VIOLET),
               onPath ? 205 : (open ? 170 : 140), 1.3);
    cutOutline(r, x + 3, y + 3, w - 6, h - 6, 4, onPath ? GOLD_HI : (open ? CYAN_HI : VIOLET_HI), 38, 1.0);
    if (onPath) cutOutline(r, x - 2, y - 2, w + 4, h + 4, 7, GOLD_HI, (int)(112 + 64 * p), 1.7);
    // title
    textC(r, f, "TO 2F", x + w / 2, y + 8, 2, onPath ? GOLD_HI : (open ? SILVER_HI : VIOLET_HI), 255, true);
    // stair glyph + from label
    for (int i = 0; i < 4; ++i) {
        int sx = x + 9 + i * 5;
        int sy = y + 30 - i * 3;
        fillR(r, sx, sy, 6, 3, Col{28, 34, 42}, 255);
        fillR(r, sx, sy, 6, 1, SILVER, 185);
        fillR(r, sx, sy + 2, 6, 1, SHADOW_C, 190);
    }
    text(r, f, "FROM 1O", x + 33, y + 28, 1, mixCol(STEEL, VIOLET_HI, 0.4), 225, true);
    // small up-chevron beside the title (points "up" to 2F); animated bob
    if (onPath || open) {
        double bob = p * 1.6;
        int ax = x + w - 11, ay = y + 11 - (int)bob;
        thickC(r, ax - 3.5, ay + 3.0, ax, ay - 1.0, 2.2, SHADOW_C, 200);
        thickC(r, ax + 3.5, ay + 3.0, ax, ay - 1.0, 2.2, SHADOW_C, 200);
        Col ac = onPath ? GOLD_HI : CYAN_HI;
        thickC(r, ax - 3.5, ay + 3.0, ax, ay - 1.0, 1.2, ac, (int)(145 + 65 * p));
        thickC(r, ax + 3.5, ay + 3.0, ax, ay - 1.0, 1.2, ac, (int)(145 + 65 * p));
    }
}

static inline void drawConnectors(SDL_Renderer* r, const Model& m, double anim) {
    const ch3::Ch3View* v = m.view;
    const ch3::Ch3RoomState* st = safeStates(m);
    const unsigned int locks = v ? v->openLocks : 0u;
    struct PairRec { int pairId; int roomA, roomB; };
    PairRec recs[32];
    int nrec = 0;
    for (int room = 0; room < ch3::ROOM_COUNT; ++room) {
        const ch3::Ch3RoomDef& rd = ch3::roomDef(room);
        for (size_t i = 0; i < rd.doors.size(); ++i) {
            const ch3::Ch3DoorDef& d = rd.doors[i];
            if (d.pairId <= 0) continue;
            bool seen = false;
            for (int k = 0; k < nrec; ++k) if (recs[k].pairId == d.pairId) { seen = true; break; }
            if (seen) continue;
            if (nrec < 32) { recs[nrec].pairId = d.pairId; recs[nrec].roomA = room; recs[nrec].roomB = d.targetRoom; nrec++; }
        }
    }
    for (int k = 0; k < nrec; ++k) {
        const RouteDef* rt = findRouteByPair(recs[k].pairId);
        if (!rt) continue;
        const ch3::Ch3DoorDef* dFrom = ch3::findDoor(rt->from, rt->pairId);
        const ch3::Ch3DoorDef* dTo = ch3::findDoor(rt->to, rt->pairId);
        bool pFrom = dFrom && ch3::doorPassable(rt->from, *dFrom, st[rt->from], locks);
        bool pTo = dTo && ch3::doorPassable(rt->to, *dTo, st[rt->to], locks);
        int style = ST_SEAL;
        int arrowMode = 0;
        if (rt->pairId == ch3::LB_PAIR_27) {
            arrowMode = 1;
            style = (pFrom && !pTo) ? ST_BOSS_OPEN : ST_BOSS;
        } else if (rt->pairId == ch3::LB_PAIR_16 &&
                   ch3::ambushSealsDoor(ch3::R_1J, ch3::LB_PAIR_16, st[ch3::R_1J])) {
            style = ST_AMBUSH;
        } else if (pFrom && pTo) {
            style = ST_OPEN;
        } else if (pFrom != pTo) {
            style = ST_ONEWAY;
            arrowMode = pFrom ? 1 : 2;
        } else if (rt->pairId == ch3::LB_PAIR_5 || rt->pairId == ch3::LB_PAIR_22) {
            style = ST_SMALL;
        } else if (rt->pairId == ch3::LB_PAIR_17) {
            style = ST_BIG;
        } else {
            style = ST_SEAL;
        }
        double xs[4], ys[4];
        for (int i = 0; i < rt->n; ++i) { xs[i] = rt->px[i]; ys[i] = rt->py[i]; }
        drawCorridorStyle(r, xs, ys, rt->n, style, arrowMode, anim);
        if (style == ST_SMALL || style == ST_BIG || style == ST_SEAL || style == ST_AMBUSH || style == ST_BOSS) {
            drawPairBadge(r, style, rt->bx, rt->by, 255, anim);
        }
    }
    // The 1O -> 2A stairs link is represented by the stairs plate; no extra badge.
    (void)recs;
}

static inline void drawPathThreads(SDL_Renderer* r, const Model& m, double anim) {
    if (!m.hasCompass || m.targetRoom < 0 || m.view == nullptr) return;
    const int cur = currentRoomOf(m);
    if (cur < 0) return;
    // Build ordered path room list from target back to current via pathMask &
    // adjacency: simply walk current -> target using BFS next hops found again.
    bool adj[ch3::ROOM_COUNT][ch3::ROOM_COUNT];
    bool radj[ch3::ROOM_COUNT][ch3::ROOM_COUNT];
    buildRoomGraph(adj, radj);
    int distTo[ch3::ROOM_COUNT], nextTo[ch3::ROOM_COUNT];
    bfsToward(m.targetRoom, radj, distTo, nextTo);
    // Prefer the passable first door exactly like compute(); then follow nextTo.
    const ch3::Ch3RoomState* st = safeStates(m);
    const unsigned int locks = m.view->openLocks;
    int order[ch3::ROOM_COUNT];
    int n = 0;
    order[n++] = cur;
    if (cur == m.targetRoom) return;
    {
        const ch3::Ch3RoomDef& rdCur = ch3::roomDef(cur);
        int firstRoom = -1;
        for (int pass = 0; pass < 2 && firstRoom < 0; ++pass) {
            for (size_t i = 0; i < rdCur.doors.size(); ++i) {
                const ch3::Ch3DoorDef& d = rdCur.doors[i];
                if (d.targetRoom < 0 || d.targetRoom >= ch3::ROOM_COUNT) continue;
                if (distTo[d.targetRoom] < 0 || distTo[cur] < 0) continue;
                if (distTo[d.targetRoom] + 1 != distTo[cur]) continue;
                if (pass == 0 && !ch3::doorPassable(cur, d, st[cur], locks)) continue;
                firstRoom = d.targetRoom;
                break;
            }
        }
        if (firstRoom < 0) return;
        order[n++] = firstRoom;
        int c = firstRoom, guard = 0;
        while (c != m.targetRoom && guard++ < ch3::ROOM_COUNT) {
            int nx = nextTo[c];
            if (nx < 0 || nx == c) break;
            order[n++] = nx;
            c = nx;
        }
        if (order[n - 1] != m.targetRoom) order[n++] = m.targetRoom;
    }
    // corridor thread per hop
    for (int i = 0; i + 1 < n; ++i) {
        int a = order[i], b = order[i + 1];
        bool rev = false;
        const RouteDef* rt = findRouteBetween(a, b, rev);
        if (!rt) continue;
        double xs[4], ys[4];
        int rn = rt->n;
        for (int k = 0; k < rn; ++k) {
            int j = rev ? (rn - 1 - k) : k;
            xs[k] = rt->px[j]; ys[k] = rt->py[j];
        }
        if (a == ch3::R_1O && b == ch3::R_2A) {
            // stops at the stairs plate; 2A+ in the 2F panel is highlighted
        }
        // dark casing + dashed amber thread + travelling comet (no big glow underlay)
        strokePoly(r, xs, ys, rn, 4.6, Col{3, 4, 6}, 165);
        strokePolyDashed(r, xs, ys, rn, 3.6, 4.6, anim * 0.42, 2.2, GOLD, 210);
        strokePolyDashed(r, xs, ys, rn, 3.6, 4.6, anim * 0.42, 0.9, AMBER_HI, 180);
        double total = polyLen(xs, ys, rn);
        if (total > 6.0) {
            double s = std::fmod(anim * 1.9, total);
            double sx, sy;
            polyPoint(xs, ys, rn, s, sx, sy);
            glow(r, sx, sy, 8.5, GOLD_HI, 82);
            star(r, sx, sy, 2.8, GOLD_HI, 210);
        }
        // direction arrow at the end of each hop (small)
        if (rn >= 2) {
            double dx = xs[rn - 1] - xs[rn - 2], dy = ys[rn - 1] - ys[rn - 2];
            double len = std::sqrt(dx * dx + dy * dy);
            if (len > 1e-6) {
                dx /= len; dy /= len;
                drawArrowHead(r, xs[rn - 1] - dx * 2.0, ys[rn - 1] - dy * 2.0, dx, dy, 6.4, GOLD_HI, 215);
            }
        }
    }
}

// ---- room tiles -------------------------------------------------------------
static inline void drawYouPill(SDL_Renderer* r, const Font& f, int x, int y, double anim) {
    double p = 0.5 + 0.5 * std::sin(anim * 0.2);
    glow(r, x + 18, y + 6.5, 22.0, GOLD, (int)(34 + 26 * p), 0.7);
    cutFillGrad(r, x, y, 36, 13, 3, Col{42, 33, 18}, Col{16, 12, 8}, 250);
    cutOutline(r, x, y, 36, 13, 3, GOLD_HI, 225, 1.2);
    fillR(r, x + 4, y + 1, 28, 1, GOLD_HI, 110);
    disc(r, x + 8.0, y + 6.5, 2.2 + 0.7 * p, GOLD_HI, 245);
    disc(r, x + 8.0, y + 6.5, 1.0, WHITE, 250);
    text(r, f, "YOU", x + 14, y + 3, 1, GOLD_HI, 255, true);
}

static inline void drawTargetMark(SDL_Renderer* r, int cx, int cy, double anim, int a) {
    if (a <= 0) return;
    double p = 0.5 + 0.5 * std::sin(anim * 0.17);
    glow(r, cx, cy, 12.0, AMBER, (int)(a * (0.36 + 0.24 * p)));
    ringC(r, cx, cy, 5.0 + 0.9 * p, AMBER_HI, (int)(a * 0.95), 18);
    ringC(r, cx, cy, 2.1, GOLD_HI, a, 12);
    for (int i = 0; i < 4; ++i) {
        double ang = i * ch3::PI * 0.5 + ch3::PI * 0.25 * ((anim * 0.02) > 0.0 ? 0.0 : 0.0);
        (void)ang;
    }
    // crosshair ticks
    thickC(r, cx - 8.0, cy, cx - 6.0, cy, 1.8, GOLD_HI, (int)(a * 0.9));
    thickC(r, cx + 6.0, cy, cx + 8.0, cy, 1.8, GOLD_HI, (int)(a * 0.9));
    thickC(r, cx, cy - 8.0, cx, cy - 6.0, 1.8, GOLD_HI, (int)(a * 0.9));
    thickC(r, cx, cy + 6.0, cx, cy + 8.0, 1.8, GOLD_HI, (int)(a * 0.9));
    disc(r, cx, cy, 1.4, WHITE, a);
}

static inline void drawPathPip(SDL_Renderer* r, int cx, int cy, double anim) {
    double p = 0.5 + 0.5 * std::sin(anim * 0.2);
    glow(r, cx, cy, 8.5, GOLD, (int)(44 + 32 * p));
    diamond(r, cx, cy, 3.8 + 0.4 * p, 4.4 + 0.4 * p, GOLD_HI, 240);
    diamond(r, cx, cy, 1.7, 2.0, WHITE, 235);
}

static inline void drawRoomTile(SDL_Renderer* r, const Font& f, const Model& m, int rid, double anim) {
    const ch3::Ch3RoomState* st = safeStates(m);
    Box b = roomBox(rid);
    const int x = b.x, y = b.y, w = b.w, h = b.h;
    const bool is2F = (rid >= ch3::R_2A);
    const int cur = currentRoomOf(m);
    const bool visited = st[rid].visited;
    const bool cleared = st[rid].cleared;
    const bool isCur = (rid == cur);
    const bool isTgt = m.hasCompass && (rid == m.targetRoom);
    const bool onPath = m.hasCompass && ((m.pathMask >> rid) & 1u) != 0u;
    const bool onPathOnly = onPath && !isCur && !isTgt;
    const double p = 0.5 + 0.5 * std::sin(anim * 0.18 + rid * 0.7);
    const ch3::Ch3RoomDef& rd = ch3::roomDef(rid);
    const int cut = is2F ? 5 : 6;

    // drop shadow
    fillR(r, x + 2, y + 3, w, h, Col{2, 3, 5}, 115);
    // under-glows only for the amber focus (current / target), clamped to the
    // tile footprint so neighbours' labels and side cards stay readable.
    {
        const double gr = is2F ? 32.0 : 44.0;      // x-radius <= tile half-width
        const double gsq = is2F ? 0.78 : 0.70;     // y-radius <= tile half-height
        if (isCur) glow(r, x + w * 0.5, y + h * 0.5, gr, GOLD, (int)(26 + 14 * p), gsq);
        else if (isTgt) glow(r, x + w * 0.5, y + h * 0.5, gr, AMBER, (int)(22 + 14 * p), gsq);
        // path rooms rely on their amber inner rim + pip (no glow pass)
    }

    // body gradient: cold navy glass for structure; current/target lift slightly
    // and let the amber rim carry "focus".
    Col top, bot;
    if (isCur) { top = Col{31, 37, 45}; bot = Col{13, 16, 20}; }
    else if (isTgt) { top = Col{27, 33, 40}; bot = Col{11, 14, 18}; }
    else if (visited) { top = C_TILE_HI; bot = C_TILE_LO; }
    else { top = C_UNV_HI; bot = C_UNV_LO; }
    cutFillGradOpaque(r, x, y, w, h, cut, top, bot);

    // inner glass sheen + bevels
    {
        int n = is2F ? 5 : 6;
        for (int i = 0; i < n; ++i)
            fillR(r, x + cut + 2, y + i, w - cut * 2 - 4, 1, KEYLIGHT, (visited || isCur) ? (15 - i * 2) : (8 - i * 2));
        fillR(r, x + cut - 1, y + 1, 1, h - cut * 2, KEYLIGHT, visited ? 40 : 22);
        fillR(r, x + w - cut, y + 1, 1, h - cut * 2, RIMWARM, visited ? 30 : 15);
        fillR(r, x + cut + 1, y + h - 1, w - cut * 2 - 2, 1, SHADOW_C, 160);
    }

    // rims / highlights — semantic colour:
    //   current = amber | target = amber | cleared = mint-steel
    //   visited = steel-cyan | unknown = dim steel
    if (isCur) {
        cutOutline(r, x, y, w, h, cut, GOLD_HI, (int)(190 + 40 * p), 1.7);
        // amber corner brackets (4 corners)
        int L = 8;
        thickC(r, x - 2, y - 2 + L, x - 2, y - 2, 1.8, GOLD_HI, 225);
        thickC(r, x - 2, y - 2, x - 2 + L, y - 2, 1.8, GOLD_HI, 225);
        thickC(r, x + w + 2, y - 2 + L, x + w + 2, y - 2, 1.8, GOLD_HI, 225);
        thickC(r, x + w + 2, y - 2, x + w + 2 - L, y - 2, 1.8, GOLD_HI, 225);
        thickC(r, x - 2, y + h + 2 - L, x - 2, y + h + 2, 1.8, GOLD_HI, 225);
        thickC(r, x - 2, y + h + 2, x - 2 + L, y + h + 2, 1.8, GOLD_HI, 225);
        thickC(r, x + w + 2, y + h + 2 - L, x + w + 2, y + h + 2, 1.8, GOLD_HI, 225);
        thickC(r, x + w + 2, y + h + 2, x + w + 2 - L, y + h + 2, 1.8, GOLD_HI, 225);
    } else if (isTgt) {
        cutOutline(r, x, y, w, h, cut, AMBER_HI, (int)(180 + 42 * p), 1.6);
    } else if (visited) {
        // cleared rooms carry a faint mint-steel rim; visited rooms steel-cyan.
        Col rim = cleared ? mixCol(STEEL, C_MINT, 0.42) : mixCol(STEEL, CYAN, 0.22);
        cutOutline(r, x, y, w, h, cut, rim, cleared ? 135 : 118, 1.0);
    } else {
        cutOutline(r, x, y, w, h, cut, STEEL, 72, 1.0);
        // single hairline is enough for unknown rooms (keeps the per-frame cost down)
    }
    if (onPathOnly) {
        cutOutline(r, x + 2, y + 2, w - 4, h - 4, cut - 1, GOLD, (int)(92 + 56 * p), 1.2);
    }

    // ---- content ----
    if (is2F) {
        // code
        const char* code = rd.code ? rd.code : "??";
        text(r, f, code, x + 7, y + 4, 2, isCur ? GOLD_HI : (isTgt ? AMBER_HI : (visited ? CYAN : C_TEXT_D)),
             visited || isTgt || isCur ? 255 : 170, true);
        // name / ?
        if (visited) {
            if (rd.name) text(r, f, rd.name, x + 7, y + 24, 1, (isCur || isTgt) ? SILVER_HI : mixCol(SILVER, C_STEEL_HI, 0.35), 238, false);
        } else {
            text(r, f, "? ? ?", x + 7, y + 24, 1, C_TEXT_D, 150, false);
        }
        // icons (compass only)
        if (m.hasCompass) {
            int mm = m.markMask[rid];
            int pm = primaryMark(mm);
            if (pm) {
                int cx1 = x + w - 15, cy1 = y + 11;
                drawMarkIcon(r, pm, cx1, cy1, 255, anim * 0.02);
                if (pm == MK_MAP || pm == MK_COMPASS || pm == MK_BIGKEY)
                    drawMarkIcon(r, MK_CHEST, cx1 - 17, cy1, 255, anim * 0.02);
            }
        }
        // bottom row
        int by = y + 34;
        if (isCur) {
            // Current-room pill sits in the header row, right of the room code,
            // so it never covers the tile border / corner bracket.
            drawYouPill(r, f, x + 38, y + 5, anim);
        }
        if (cleared) {
            drawCheck(r, x + 8, by + 2, 230);
            text(r, f, "CLEARED", x + 20, by + 3, 1, mixCol(C_MINT, SILVER, 0.35), 215, true);
        } else if (rid == ch3::R_2A) {
            for (int i = 0; i < 3; ++i) {
                fillR(r, x + 8 + i * 3, by + 7 - i * 3, 4, 3, SILVER, 200);
                fillR(r, x + 8 + i * 3, by + 7 - i * 3, 4, 1, SILVER_HI, 220);
            }
            text(r, f, "FROM 1O", x + 21, by + 3, 1, mixCol(VIOLET_HI, STEEL, 0.45), 210, true);
        } else if (rid == ch3::R_2F && m.hasCompass) {
            diamond(r, x + 11, by + 6, 2.8, 3.2, CRIMSON_HI, 235);
            diamond(r, x + 11, by + 6, 1.2, 1.4, WHITE, 230);
            text(r, f, "BOSS", x + 18, by + 3, 1, mixCol(CRIMSON_HI, SILVER, 0.2), 230, true);
        }
        // markers sit fully inside the tile (clear of the border / caption below)
        if (isTgt) drawTargetMark(r, x + w - 13, by + 2, anim, 255);
        else if (onPathOnly) drawPathPip(r, x + w - 13, by + 3, anim);
        return;
    }

    // ---- 1F tile content ----
    const char* code = rd.code ? rd.code : "??";
    text(r, f, code, x + 7, y + 5, 2, isCur ? GOLD_HI : (isTgt ? AMBER_HI : (visited ? CYAN : C_TEXT_D)),
         visited || isTgt || isCur ? 255 : 170, true);
    if (visited && rd.name) {
        char lines[2][32];
        int nl = wrapRoomName(rd.name, lines);
        if (nl >= 2) {
            int w0 = textW(lines[0], 1), w1 = textW(lines[1], 1);
            Col nc = (isCur || isTgt) ? SILVER_HI : mixCol(SILVER, C_STEEL_HI, 0.35);
            text(r, f, lines[0], x + (w - w0) / 2, y + 23, 1, nc, 244, false);
            text(r, f, lines[1], x + (w - w1) / 2, y + 32, 1, nc, 244, false);
        } else if (nl == 1) {
            int w0 = textW(lines[0], 1);
            text(r, f, lines[0], x + (w - w0) / 2, y + 28, 1, (isCur || isTgt) ? SILVER_HI : mixCol(SILVER, C_STEEL_HI, 0.35), 244, false);
        }
    } else if (!visited) {
        textC(r, f, "?", x + w / 2, y + 26, 2, C_TEXT_D, 150, false);
        // subtle dotted "unknown" hint
        fillR(r, x + 20, y + 41, 4, 1, STEEL, 70);
        fillR(r, x + 28, y + 41, 4, 1, STEEL, 70);
        fillR(r, x + 36, y + 41, 4, 1, STEEL, 70);
    }
    // objective marks (compass only)
    if (m.hasCompass) {
        int mm = m.markMask[rid];
        int pm = primaryMark(mm);
        if (pm) {
            int cx1 = x + w - 15, cy1 = y + 12;
            drawMarkIcon(r, pm, cx1, cy1, 255, anim * 0.02);
            if (pm == MK_MAP || pm == MK_COMPASS || pm == MK_BIGKEY)
                drawMarkIcon(r, MK_CHEST, cx1 - 17, cy1, 255, anim * 0.02);
        }
    }
    // bottom row
    {
        int by = y + 43;
        if (isCur) {
            // Header-row pill (clear of the bottom border and the cleared check).
            drawYouPill(r, f, x + 38, y + 5, anim);
        }
        if (cleared) {
            drawCheck(r, x + 8, by + 5, 230);
        }
        // markers sit fully inside the tile (clear of the border)
        if (isTgt) drawTargetMark(r, x + w - 13, by + 5, anim, 255);
        else if (onPathOnly) drawPathPip(r, x + w - 13, by + 6, anim);
    }
}

static inline void drawAllTiles(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    for (int rid = 0; rid < ch3::ROOM_COUNT; ++rid) drawRoomTile(r, f, m, rid, anim);
}

// target pulsing ring (drawn after tiles)
static inline void drawTargetRing(SDL_Renderer* r, const Model& m, double anim) {
    if (!m.hasCompass || m.targetRoom < 0 || m.targetRoom >= ch3::ROOM_COUNT) return;
    Box b = roomBox(m.targetRoom);
    double p = 0.5 + 0.5 * std::sin(anim * 0.17);
    int x = b.x, y = b.y, w = b.w, h = b.h;
    // Pulsing corner brackets only (kept short at the four corners so corridor
    // arrows / badges at tile edge midpoints stay crisp). The tile's own amber
    // rim + clamped glow carry the target highlight.
    int o = 3 + (int)(1.4 * p);
    int L = 10;
    double a = 190 + 60 * p;
    int bx0 = x - o, by0 = y - o, bx1 = x + w + o, by1 = y + h + o;
    auto corner = [&](int cx, int cy, int sx, int sy, double th, const Col& col, int al) {
        thickC(r, cx, cy + sy * L, cx, cy, th, col, al);
        thickC(r, cx, cy, cx + sx * L, cy, th, col, al);
    };
    // dark casing
    corner(bx0, by0, 1, 1, 4.0, Col{4, 8, 14}, 165);
    corner(bx1, by0, -1, 1, 4.0, Col{4, 8, 14}, 165);
    corner(bx0, by1, 1, -1, 4.0, Col{4, 8, 14}, 165);
    corner(bx1, by1, -1, -1, 4.0, Col{4, 8, 14}, 165);
    // main gold brackets
    corner(bx0, by0, 1, 1, 2.2, GOLD_HI, (int)a);
    corner(bx1, by0, -1, 1, 2.2, GOLD_HI, (int)a);
    corner(bx0, by1, 1, -1, 2.2, GOLD_HI, (int)a);
    corner(bx1, by1, -1, -1, 2.2, GOLD_HI, (int)a);
    // outer echo brackets (pulse wider)
    int o2 = o + 3;
    int ex0 = x - o2, ey0 = y - o2, ex1 = x + w + o2, ey1 = y + h + o2;
    int L2 = 6;
    auto corner2 = [&](int cx, int cy, int sx, int sy) {
        thickC(r, cx, cy + sy * L2, cx, cy, 1.2, AMBER, (int)(48 + 56 * p));
        thickC(r, cx, cy, cx + sx * L2, cy, 1.2, AMBER, (int)(48 + 56 * p));
    };
    corner2(ex0, ey0, 1, 1);
    corner2(ex1, ey0, -1, 1);
    corner2(ex0, ey1, 1, -1);
    corner2(ex1, ey1, -1, -1);
}

// ---- wayfinder card + compass rose card (1F bottom corners) ------------------
static inline const char* doorWord(int side) {
    switch (side) {
        case ch3::SIDE_N: return "NORTH DOOR";
        case ch3::SIDE_S: return "SOUTH DOOR";
        case ch3::SIDE_W: return "WEST DOOR";
        case ch3::SIDE_E: return "EAST DOOR";
        default: return "DOOR";
    }
}

static inline void drawWayfinderCard(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    const ch3::Ch3View* v = m.view;
    const int cur = currentRoomOf(m);
    const int x = 56, y = 374, w = 195, h = 126;
    double p = 0.5 + 0.5 * std::sin(anim * 0.14);
    mapPanel(r, x, y, w, h, 9, Col{12, 16, 21}, Col{5, 7, 9}, STEEL, 210, false);
    bool active = m.hasCompass && m.targetRoom >= 0;
    bool clear = m.hasCompass && m.targetRoom < 0;
    // header
    iconCompassMark(r, x + 16, y + 15, m.hasCompass ? 255 : 120);
    text(r, f, "WAYFINDER", x + 29, y + 11, 1, SILVER, 255, true);
    if (clear) textR(r, f, "CLEAR", x + w - 11, y + 11, 1, C_MINT, 255, true);
    else if (active) textR(r, f, "ACTIVE", x + w - 11, y + 11, 1, GOLD_HI, 240, true);
    else textR(r, f, "OFFLINE", x + w - 11, y + 11, 1, C_TEXT_D, 230, true);
    fillR(r, x + 10, y + 23, w - 20, 1, STEEL, 120);
    fillR(r, x + 10, y + 24, w - 20, 1, KEYLIGHT, 24);
    diamond(r, x + 10, y + 23, 2.2, 2.2, STEEL, 180);
    diamond(r, x + w - 10, y + 23, 2.2, 2.2, STEEL, 180);

    if (!m.hasCompass) {
        drawRose(r, &f, x + w * 0.5, y + 54, 23.0, -ch3::PI * 0.5, false, 160, SILVER_LO, anim, false);
        textC(r, f, "NO COMPASS", x + w / 2, y + 88, 2, mixCol(SILVER, CYAN, 0.35), 225, true);
        textC(r, f, "TREASURE MARKS OFFLINE", x + w / 2, y + 106, 1, C_TEXT_D, 210, true);
        return;
    }
    if (clear) {
        drawRose(r, &f, x + w * 0.5, y + 58, 22.0, -ch3::PI * 0.5, false, 235, C_OPEN, anim, false);
        ringC(r, x + w * 0.5, y + 58, 27.0 + 2.5 * p, C_MINT, (int)(76 + 76 * p), 32);
        textC(r, f, "ALL CLEAR", x + w / 2, y + 88, 2, C_MINT, 255, true);
        textC(r, f, "NOTHING REMAINS", x + w / 2, y + 106, 1, mixCol(C_MINT, SILVER_HI, 0.45), 225, true);
        return;
    }
    // active target
    const ch3::Ch3RoomDef& rd = ch3::roomDef(m.targetRoom);
    int steps = 0;
    for (int i = 0; i < ch3::ROOM_COUNT; ++i) if ((m.pathMask >> i) & 1u) steps++;
    steps = steps > 0 ? steps - 1 : 0;
    const bool here = (m.targetRoom == cur);
    text(r, f, "TARGET", x + 11, y + 29, 1, C_STEEL_HI, 235, true);
    {
        char sb[20];
        if (here) snprintf(sb, sizeof(sb), "HERE");
        else snprintf(sb, sizeof(sb), "%d STEP%s", steps, steps == 1 ? "" : "S");
        textR(r, f, sb, x + w - 11, y + 29, 1, GOLD_HI, 245, true);
    }
    // target code + objective short label
    text(r, f, rd.code ? rd.code : "??", x + 11, y + 37, 3, GOLD_HI, 255, true);
    {
        const char* obj = objectiveShortName(m.targetKind);
        if (!obj || !obj[0]) obj = (m.guideLabel && m.guideLabel[0]) ? m.guideLabel : "TARGET";
        text(r, f, obj, x + 50, y + 40, 1, mixCol(GOLD_HI, SILVER_HI, 0.35), 250, true);
    }
    if (rd.name) text(r, f, rd.name, x + 11, y + 58, 1, SILVER, 235, true);
    fillR(r, x + 10, y + 69, w - 20, 1, STEEL, 105);
    // NEXT step
    {
        text(r, f, "NEXT", x + 11, y + 75, 1, C_STEEL_HI, 235, true);
        const char* nxt = "THIS ROOM";
        if (m.guideMode == GM_DOOR) nxt = doorWord(m.guideSide);
        else if (m.guideMode == GM_CLEAR) nxt = "ALL CLEAR";
        int tw = textW(nxt, 2);
        // arrow chevron
        double ax = x + 47, ay = y + 82;
        double bp = (0.5 + 0.5 * std::sin(anim * 0.2)) * 2.0;
        (void)bp;
        if (m.guideMode == GM_DOOR) {
            int s = m.guideSide;
            double dx = 0, dy = 0;
            if (s == ch3::SIDE_N) dy = -1; else if (s == ch3::SIDE_S) dy = 1; else if (s == ch3::SIDE_W) dx = -1; else dx = 1;
            // draw small chevron in direction
            double nx = -dy, ny = dx;
            thickC(r, ax - dx * 3.0 + nx * 4.0, ay - dy * 3.0 + ny * 4.0, ax + dx * 2.5, ay + dy * 2.5, 2.0, SHADOW_C, 220);
            thickC(r, ax - dx * 3.0 - nx * 4.0, ay - dy * 3.0 - ny * 4.0, ax + dx * 2.5, ay + dy * 2.5, 2.0, SHADOW_C, 220);
            thickC(r, ax - dx * 3.0 + nx * 4.0, ay - dy * 3.0 + ny * 4.0, ax + dx * 2.5, ay + dy * 2.5, 1.2, GOLD_HI, 240);
            thickC(r, ax - dx * 3.0 - nx * 4.0, ay - dy * 3.0 - ny * 4.0, ax + dx * 2.5, ay + dy * 2.5, 1.2, GOLD_HI, 240);
        } else {
            diamond(r, ax, ay, 3.6, 3.6, GOLD_HI, 240);
            diamond(r, ax, ay, 1.6, 1.6, WHITE, 245);
        }
        text(r, f, nxt, x + 57, y + 74, 2, GOLD_HI, 255, true);
        (void)tw;
    }
    // PATH chain (wrapped)
    {
        text(r, f, "PATH", x + 11, y + 95, 1, C_STEEL_HI, 235, true);
        // reconstruct ordered list from current to target (same method as thread)
        int order[ch3::ROOM_COUNT];
        int n = 0;
        bool adj[ch3::ROOM_COUNT][ch3::ROOM_COUNT];
        bool radj[ch3::ROOM_COUNT][ch3::ROOM_COUNT];
        buildRoomGraph(adj, radj);
        int distTo[ch3::ROOM_COUNT], nextTo[ch3::ROOM_COUNT];
        bfsToward(m.targetRoom, radj, distTo, nextTo);
        if (cur >= 0) {
            order[n++] = cur;
            if (cur != m.targetRoom) {
                const ch3::Ch3RoomState* st = safeStates(m);
                const unsigned int locks = v ? v->openLocks : 0u;
                const ch3::Ch3RoomDef& rdCur = ch3::roomDef(cur);
                int firstRoom = -1;
                for (int pass = 0; pass < 2 && firstRoom < 0; ++pass) {
                    for (size_t i = 0; i < rdCur.doors.size(); ++i) {
                        const ch3::Ch3DoorDef& d = rdCur.doors[i];
                        if (d.targetRoom < 0 || d.targetRoom >= ch3::ROOM_COUNT) continue;
                        if (distTo[d.targetRoom] < 0 || distTo[cur] < 0) continue;
                        if (distTo[d.targetRoom] + 1 != distTo[cur]) continue;
                        if (pass == 0 && !ch3::doorPassable(cur, d, st[cur], locks)) continue;
                        firstRoom = d.targetRoom;
                        break;
                    }
                }
                if (firstRoom >= 0) {
                    order[n++] = firstRoom;
                    int c = firstRoom, guard = 0;
                    while (c != m.targetRoom && guard++ < ch3::ROOM_COUNT) {
                        int nx = nextTo[c];
                        if (nx < 0 || nx == c) break;
                        order[n++] = nx;
                        c = nx;
                    }
                    if (order[n - 1] != m.targetRoom) order[n++] = m.targetRoom;
                } else {
                    order[n++] = m.targetRoom;
                }
            }
        }
        int px = x + 39, py = y + 95;
        for (int i = 0; i < n; ++i) {
            const char* code = ch3::roomDef(order[i]).code;
            int cw = textW(code, 1);
            if (px + cw > x + w - 9 && px > x + 39) { px = x + 39; py += 11; }
            Col c = (order[i] == m.targetRoom) ? GOLD_HI : (order[i] == cur ? CYAN : C_STEEL_HI);
            text(r, f, code, px, py, 1, c, 235, true);
            px += cw + 3;
            if (i + 1 < n) {
                // tiny arrow
                if (px + 8 > x + w - 9) { px = x + 39; py += 11; }
                thickC(r, px, py + 2, px + 4, py + 4, 1.4, GOLD, 220);
                thickC(r, px, py + 6, px + 4, py + 4, 1.4, GOLD, 220);
                px += 8;
            }
        }
    }
}

static inline void drawCompassCard(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    const int cur = currentRoomOf(m);
    const int x = 370, y = 374, w = 184, h = 126;
    double p = 0.5 + 0.5 * std::sin(anim * 0.16);
    mapPanel(r, x, y, w, h, 9, Col{12, 16, 21}, Col{5, 7, 9}, STEEL, 210, false);
    const double cx = x + w * 0.5, cy = y + 46.0;
    bool hasTgt = m.hasCompass && m.targetRoom >= 0;
    bool here = hasTgt && m.targetRoom == cur;
    // subtle ring behind the rose
    ringC(r, cx, cy, 36.0, STEEL, 72, 44);
    for (int i = 0; i < 8; ++i) {
        double a = i * ch3::PI * 0.25;
        diamond(r, cx + std::cos(a) * 36.0, cy + std::sin(a) * 36.0, 1.6, 1.6, STEEL, 110);
    }
    drawRose(r, &f, cx, cy, 28.0, needleAngle(m), hasTgt && !here, m.hasCompass ? 255 : 140,
             m.hasCompass ? GOLD : SILVER_LO, anim, true);
    if (here) {
        ringC(r, cx, cy, 32.0 + 2.0 * p, GOLD_HI, (int)(100 + 84 * p), 36);
        glow(r, cx, cy, 26.0, GOLD, (int)(24 + 18 * p));
    }
    if (!m.hasCompass) {
        textC(r, f, "NO COMPASS", (int)cx, y + 94, 1, C_TEXT_D, 220, true);
        textC(r, f, "OFFLINE", (int)cx, y + 106, 1, C_TEXT_D, 190, true);
        return;
    }
    if (!hasTgt) {
        textC(r, f, "COMPASS", (int)cx, y + 91, 1, C_TEXT_D, 220, true);
        textC(r, f, "CLEAR", (int)cx, y + 102, 2, C_MINT, 255, true);
        return;
    }
    if (here) {
        textC(r, f, "YOU ARE HERE", (int)cx, y + 91, 1, GOLD_HI, 240, true);
        textC(r, f, "HERE", (int)cx, y + 102, 2, GOLD_HI, 255, true);
    } else {
        textC(r, f, "TARGET", (int)cx, y + 91, 1, C_STEEL_HI, 235, true);
        const char* code = ch3::roomDef(m.targetRoom).code;
        textC(r, f, code ? code : "??", (int)cx, y + 102, 2, GOLD_HI, 255, true);
        diamond(r, (int)cx - 22, y + 109, 2.6, 2.6, GOLD_HI, (int)(170 + 70 * p));
        diamond(r, (int)cx + 22, y + 109, 2.6, 2.6, GOLD_HI, (int)(170 + 70 * p));
    }
}

// ---- footer legend ----------------------------------------------------------
// Redesigned 2026-12-26 for legibility: three compact rows at scale 2 of
// icon+label pairs (doors / marks / room + route).  Same colour semantics:
// cyan open, crimson locked/sealed/boss (amber key glyphs), violet one-way,
// amber marks/path/target, mint cleared.  Fits x 48..752, y 518..566; the old
// decorative caption is dropped (no micro-text).
static inline void drawMapFooter(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    (void)m;
    const int x0 = 48;
    const int yR[3] = {520, 536, 552};         // text top rows (14 px at scale 2)
    const int yc[3] = {527, 543, 559};         // sample centres
    const Col LBL = mixCol(SILVER, C_STEEL_HI, 0.45);   // cool silver, quiet on dark ink
    // hairline above footer + quiet cold centre tick
    fillR(r, x0, 517, 704, 1, STEEL, 95);
    fillR(r, x0, 518, 704, 1, KEYLIGHT, 18);
    diamond(r, 400, 517, 2.6, 2.0, CYAN_HI, 130);

    // ---- row 1: DOORS (icon + scale-2 label) ----
    {
        const int yT = yR[0], yC = yc[0];
        int x = x0;
        struct Item { int style; const char* label; };
        static const Item IT[7] = {
            {ST_OPEN, "OPEN"}, {ST_SMALL, "SMALL KEY"}, {ST_BIG, "BIG KEY"}, {ST_SEAL, "SEALED"},
            {ST_ONEWAY, "ONE-WAY"}, {ST_AMBUSH, "AMBUSH"}, {ST_BOSS, "BOSS"}
        };
        for (int i = 0; i < 7; ++i) {
            drawLegendDoorSample(r, IT[i].style, x, yC, 245, anim);
            text(r, f, IT[i].label, x + 18, yT, 2, LBL, 250, true);
            x += 18 + textW(IT[i].label, 2) + 10;
        }
    }
    // ---- row 2: MARKS (chip + scale-2 label) ----
    {
        const int yT = yR[1], yC = yc[1];
        int x = x0;
        struct MItem { int mark; const char* label; };
        static const MItem MI[7] = {
            {MK_CHEST, "CHEST"}, {MK_MAP, "MAP"}, {MK_COMPASS, "COMPASS"},
            {MK_BIGKEY, "BIG KEY"}, {MK_SMALLKEY, "SMALL KEY"}, {MK_SHARD, "SHARD"}, {MK_BOSS, "BOSS"}
        };
        for (int i = 0; i < 7; ++i) {
            drawMarkIcon(r, MI[i].mark, x + 8, yC, 255, anim * 0.02);
            text(r, f, MI[i].label, x + 18, yT, 2, LBL, 250, true);
            x += 18 + textW(MI[i].label, 2) + 16;
        }
    }
    // ---- row 3: YOUR ROOM / CLEARED + PATH / TARGET ----
    {
        const int yT = yR[2], yC = yc[2];
        int x = x0;
        // YOU pill sample (matches the in-tile amber current-room marker)
        cutFillGrad(r, x, yC - 6, 36, 13, 3, Col{42, 33, 18}, Col{16, 12, 8}, 250);
        cutOutline(r, x, yC - 6, 36, 13, 3, GOLD_HI, 220, 1.2);
        disc(r, x + 8, yC, 2.2, GOLD_HI, 240);
        text(r, f, "YOU", x + 14, yC - 4, 1, GOLD_HI, 255, false);
        text(r, f, "YOUR ROOM", x + 42, yT, 2, LBL, 250, true);
        x += 42 + textW("YOUR ROOM", 2) + 16;
        // CLEARED mint check sample
        drawCheck(r, x, yC - 4, 240);
        text(r, f, "CLEARED", x + 14, yT, 2, LBL, 250, true);
        x += 14 + textW("CLEARED", 2) + 22;
        // amber dashed path sample
        {
            double xs[2] = {(double)x, (double)(x + 16)};
            double ys[2] = {(double)yC, (double)yC};
            strokePoly(r, xs, ys, 2, 4.2, Col{3, 4, 6}, 170);
            strokePolyDashed(r, xs, ys, 2, 3.4, 3.6, anim * 0.4, 2.0, GOLD_HI, 240);
            text(r, f, "PATH", x + 20, yT, 2, GOLD_HI, 245, true);
            x += 20 + textW("PATH", 2) + 16;
        }
        // amber target ring sample
        {
            double p = 0.5 + 0.5 * std::sin(anim * 0.17);
            ringC(r, x + 7.0, yC, 5.0 + 0.8 * p, AMBER_HI, 245, 16);
            ringC(r, x + 7.0, yC, 2.2, GOLD_HI, 245, 12);
            disc(r, x + 7.0, yC, 1.0, WHITE, 245);
            text(r, f, "TARGET", x + 17, yT, 2, GOLD_HI, 245, true);
        }
    }
}

static inline void drawMapTopSheen(SDL_Renderer* r, double anim) {
    double p = 0.5 + 0.5 * std::sin(anim * 0.05);
    // soft diagonal glass glare across the upper-left of the panel
    for (int i = 0; i < 5; ++i) {
        int a = (int)((6 - i * 0.5) * (0.7 + 0.3 * p));
        if (a <= 0) continue;
        fillR(r, 46 + i * 2, 44 + i, 240 - i * 12, 1, KEYLIGHT, a);
    }
}

// ============================================================================
//  PUBLIC: drawMap — full 800x600 TAB overlay
// ============================================================================
void drawMap(SDL_Renderer* r, const Font& font, const Model& m) {
    if (!r) return;
    ch3paint::PaintGuard pg(r);
    const double anim = mapAnim(m);
    drawMapBackdrop(r, anim);
    drawOuterPanel(r, anim);
    drawMapHeader(r, font, m, anim);
    drawMapBanner(r, font, m, anim);
    drawChartPanels(r, font, m, anim);
    drawConnectors(r, m, anim);
    drawStairsPlate(r, font, m, anim);
    drawPathThreads(r, m, anim);
    drawAllTiles(r, font, m, anim);
    drawTargetRing(r, m, anim);
    drawWayfinderCard(r, font, m, anim);
    drawCompassCard(r, font, m, anim);
    drawMapFooter(r, font, m, anim);
    drawMapTopSheen(r, anim);
}

// ============================================================================
//  HUD — top-band chips, in-world wayfinder, compass ping toast
// ============================================================================
// Lightweight cut-corner ink-glass chip for top-band badges (blends over the
// playfield; replaces the heavy glassBevel with its rivets/rose-gold fittings).
static inline void hudChip(SDL_Renderer* r, int x, int y, int w, int h, const Col& rim, int rimA) {
    if (!r || w < 8 || h < 8) return;
    cutFillGrad(r, x, y, w, h, 5, Col{16, 21, 28}, Col{6, 8, 11}, 236);
    cutOutline(r, x, y, w, h, 5, rim, rimA, 1.1);
    fillR(r, x + 6, y + 1, w - 12, 1, KEYLIGHT, 34);
}

static inline void drawHudChipPlaques(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    const int cur = currentRoomOf(m);
    bool hasTgt = m.hasCompass && m.targetRoom >= 0;
    bool here = hasTgt && m.targetRoom == cur;
    double p = 0.5 + 0.5 * std::sin(anim * 0.16);

    // ---- left: [TAB] MAP plaque (top band x 62..148, y 60..82) ----
    if (m.hasMap) {
        hudChip(r, 62, 60, 86, 22, STEEL, 215);
        drawKeycap(r, f, 69, 62, "TAB", 255);
        text(r, f, "MAP", 102, 67, 1, SILVER_HI, 255, true);
        iconMapScroll(r, 135, 71, 255);
    }
    // ---- right: compass plaque (top band x 644..738, y 60..82) ----
    if (m.hasCompass) {
        Col rim = hasTgt ? GOLD : (here ? GOLD_HI : STEEL);
        if (here) glow(r, 690, 72, 36.0, GOLD, (int)(26 + 18 * p), 0.5);
        hudChip(r, 644, 60, 94, 22, rim, hasTgt ? 225 : 190);
        drawRose(r, &f, 661, 71, 8.6, needleAngle(m), hasTgt && !here, 255,
                 (hasTgt || here) ? GOLD_HI : C_OPEN, anim, false);
        if (here) {
            text(r, f, "HERE", 677, 64, 2, GOLD_HI, 255, true);
        } else if (hasTgt) {
            const char* code = ch3::roomDef(m.targetRoom).code;
            text(r, f, code ? code : "??", 677, 64, 2, GOLD_HI, 255, true);
        } else {
            text(r, f, "CLEAR", 677, 64, 2, C_MINT, 255, true);
        }
    }
}

// In-world golden pointer at the guiding door (guideMode 1): chevrons + code pill.
static inline void drawWayfinderDoor(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    const int side = m.guideSide;
    double dx = 0.0, dy = 0.0;
    switch (side) {
        case ch3::SIDE_N: dy = -1.0; break;
        case ch3::SIDE_S: dy = 1.0; break;
        case ch3::SIDE_W: dx = -1.0; break;
        case ch3::SIDE_E: dx = 1.0; break;
        default: dy = -1.0; break;
    }
    const double p = 0.5 + 0.5 * std::sin(anim * 0.2);
    const double gx = m.guideX, gy = m.guideY;
    double cx = gx - dx * 10.0, cy = gy - dy * 10.0;
    cx += dx * (p * 3.0);
    cy += dy * (p * 3.0);
    // chevrons stacked along the direction (tips point at the door)
    for (int k = 0; k < 3; ++k) {
        double o = (k - 1) * 7.5;
        double ex = cx + dx * o, ey = cy + dy * o;
        double nx = -dy, ny = dx;
        // V: tip = center + dir*4.5; arms = center - dir*2.5 +/- perp*6
        double tx = ex + dx * 4.5, ty = ey + dy * 4.5;
        double ax = ex - dx * 2.5 + nx * 6.5, ay = ey - dy * 2.5 + ny * 6.5;
        double bx = ex - dx * 2.5 - nx * 6.5, by = ey - dy * 2.5 - ny * 6.5;
        int ak = (int)(150 + 105 * (0.5 + 0.5 * std::sin(anim * 0.24 - k * 0.9)));
        // dark backing
        thickC(r, tx, ty, ax, ay, 5.0, Col{4, 8, 14}, (int)(ak * 0.82));
        thickC(r, tx, ty, bx, by, 5.0, Col{4, 8, 14}, (int)(ak * 0.82));
        // golden chevron
        thickC(r, tx, ty, ax, ay, 2.5, GOLD_HI, ak);
        thickC(r, tx, ty, bx, by, 2.5, GOLD_HI, ak);
        thickC(r, tx, ty, ax, ay, 1.0, WHITE, (int)(ak * 0.66));
        thickC(r, tx, ty, bx, by, 1.0, WHITE, (int)(ak * 0.66));
    }
    // code pill (target icon + room code), placed 24px inward from the chevrons
    const int codeW = textW(m.guideLabel ? m.guideLabel : "??", 2);
    const int pw = 16 + 5 + codeW + 18, ph = 22;
    double px = 0, py = 0;
    if (side == ch3::SIDE_N) { px = gx - pw * 0.5; py = cy + 18.0; }
    else if (side == ch3::SIDE_S) { px = gx - pw * 0.5; py = cy - 18.0 - ph; }
    else if (side == ch3::SIDE_W) { px = cx + 20.0; py = gy - ph * 0.5; }
    else { px = cx - 20.0 - pw; py = gy - ph * 0.5; }
    if (px < 58.0) px = 58.0;
    if (px + pw > 742.0) px = 742.0 - pw;
    if (py < 88.0) py = 88.0;
    if (py + ph > 540.0) py = 540.0 - ph;
    int ix = (int)std::lround(px), iy = (int)std::lround(py);
    glow(r, px + pw * 0.5, py + ph * 0.5, (double)pw * 0.6, GOLD, (int)(28 + 18 * p), 0.62);
    fillR(r, ix + 2, iy + 3, pw, ph, SHADOW_C, 150);
    cutFillGrad(r, ix, iy, pw, ph, 6, Col{38, 30, 18}, Col{13, 10, 7}, 248);
    cutOutline(r, ix, iy, pw, ph, 6, GOLD_HI, 230, 1.4);
    fillR(r, ix + 7, iy + 1, pw - 14, 1, GOLD_HI, 130);
    fillR(r, ix + 8, iy + 2, pw - 16, 1, GOLD, 60);
    // target icon
    {
        int mk = m.targetMark ? m.targetMark : targetMarkForKind(m.targetKind);
        int icx = ix + 15, icy = iy + 11;
        // plain icon without chip for compactness
        switch (mk) {
            case MK_CHEST: iconChest(r, icx, icy, 255, false); break;
            case MK_MAP: iconMapScroll(r, icx, icy, 255); break;
            case MK_COMPASS: iconCompassMark(r, icx, icy, 255); break;
            case MK_BIGKEY: iconBigKeyMark(r, icx, icy, 255, p); break;
            case MK_BIGCHEST: iconChest(r, icx, icy, 255, true); break;
            case MK_SMALLKEY: iconGoldKey(r, icx, icy, 255); break;
            case MK_SHARD: iconShardMark(r, icx, icy, 255, p); break;
            case MK_BOSS: iconBossMirror(r, icx, icy, 255); break;
            default: diamond(r, icx, icy, 4.0, 4.4, GOLD_HI, 240); break;
        }
    }
    text(r, f, m.guideLabel ? m.guideLabel : "??", ix + 27, iy + 4, 2, GOLD_HI, 255, true);
}

// In-world golden hover ring above the in-room objective (guideMode 2).
static inline void drawWayfinderRoom(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    const ch3::Ch3View* v = m.view;
    const int rid = currentRoomOf(m);
    const double p = 0.5 + 0.5 * std::sin(anim * 0.18);
    double gx = m.guideX, gy = m.guideY;
    // hover mode: 0 = above objective (pointer down), 1 = below (pointer up), 2 = right of objective (pointer left)
    int mode = 0;
    double hx = gx, hy = gy - 40.0;
    if (rid == ch3::R_1K) { mode = 1; hx = gx; hy = gy + 46.0; }
    else if (rid == ch3::R_1D) { mode = 0; hx = gx; hy = gy - 42.0; }
    else if (rid == ch3::R_1N) {
        bool dropped = m.states && m.states[ch3::R_1N].chestDropped;
        mode = 0; hx = gx; hy = gy - (dropped ? 42.0 : 40.0);
    } else if (rid == ch3::R_1O) {
        bool dropped = m.states && m.states[ch3::R_1O].keyDropped && !m.states[ch3::R_1O].keyPicked;
        if (!dropped) { mode = 2; hx = gx + 46.0; hy = gy - 2.0; }
        else { mode = 0; hx = gx; hy = gy - 40.0; }
    } else if (rid == ch3::R_1P) {
        // the pedestal + reliquary sit directly above the floor shard; hover below it
        mode = 1; hx = gx; hy = gy + 44.0;
    }
    hy += std::sin(anim * 0.09) * 2.2;
    if (hx < 84.0) hx = 84.0;
    if (hx > 716.0) hx = 716.0;
    if (hy < 126.0) hy = 126.0;
    if (hy > 496.0) hy = 496.0;
    // do not obscure the player: nudge away if the ring lands on her
    if (v) {
        double ddx = hx - v->px, ddy = hy - v->py;
        if (ddx * ddx + ddy * ddy < 34.0 * 34.0) {
            if (mode == 0) hy -= 28.0;
            else if (mode == 1) hy += 26.0;
            else hx += 28.0;
            if (hy < 126.0) hy = 126.0;
            if (hx > 716.0) hx = 716.0;
        }
    }
    // soft glow + ring
    glow(r, hx, hy, 32.0, GOLD, (int)(34 + 24 * p), 0.9);
    ringC(r, hx, hy, 14.0 + 1.4 * p, GOLD, (int)(140 + 65 * p), 26);
    ringC(r, hx, hy, 12.4, GOLD_HI, 225, 26);
    // rotating arc segment
    double arcA0 = anim * 0.09;
    arcC(r, hx, hy, 16.6, arcA0, arcA0 + ch3::PI * 0.8, CYAN_HI, 175, 14, 1.7);
    // cardinal ticks
    for (int i = 0; i < 4; ++i) {
        double a = i * ch3::PI * 0.5 + ch3::PI * 0.25;
        thickC(r, hx + std::cos(a) * 17.5, hy + std::sin(a) * 17.5,
               hx + std::cos(a) * 21.0, hy + std::sin(a) * 21.0, 1.8, GOLD_HI, 230);
    }
    // center diamond + pointer toward objective
    diamond(r, hx, hy, 4.6, 5.2, GOLD_HI, 250);
    diamond(r, hx, hy, 2.0, 2.4, WHITE, 250);
    if (mode == 0) {
        triC(r, hx - 5.5, hy + 14.0, hx + 5.5, hy + 14.0, hx, hy + 21.0 + p, GOLD_HI, 245);
        triC(r, hx - 2.4, hy + 14.0, hx + 2.4, hy + 14.0, hx, hy + 18.0 + p, WHITE, 230);
    } else if (mode == 1) {
        triC(r, hx - 5.5, hy - 14.0, hx + 5.5, hy - 14.0, hx, hy - 21.0 - p, GOLD_HI, 245);
        triC(r, hx - 2.4, hy - 14.0, hx + 2.4, hy - 14.0, hx, hy - 18.0 - p, WHITE, 230);
    } else {
        triC(r, hx - 14.0, hy - 5.5, hx - 14.0, hy + 5.5, hx - 21.0 - p, hy, GOLD_HI, 245);
        triC(r, hx - 14.0, hy - 2.4, hx - 14.0, hy + 2.4, hx - 18.0 - p, hy, WHITE, 230);
    }
    // label pill
    const char* lbl = (m.guideLabel && m.guideLabel[0]) ? m.guideLabel : "TARGET";
    int tw = textW(lbl, 2);
    int pw = tw + 28, ph = 22;
    int px = 0, py = 0;
    if (mode == 0) { px = (int)std::lround(hx - pw * 0.5); py = (int)std::lround(hy - 38.0); }
    else if (mode == 1) { px = (int)std::lround(hx - pw * 0.5); py = (int)std::lround(hy + 26.0); }
    else { px = (int)std::lround(hx + 26.0); py = (int)std::lround(hy - ph * 0.5); }
    if (px < 58) px = 58;
    if (px + pw > 742) px = 742 - pw;
    if (py < 88) py = 88;
    if (py + ph > 532) py = 532 - ph;
    glow(r, px + pw * 0.5, py + ph * 0.5, (double)pw * 0.58, GOLD, (int)(28 + 18 * p), 0.6);
    fillR(r, px + 2, py + 3, pw, ph, SHADOW_C, 150);
    cutFillGrad(r, px, py, pw, ph, 6, Col{38, 30, 18}, Col{13, 10, 7}, 248);
    cutOutline(r, px, py, pw, ph, 6, GOLD_HI, (int)(210 + 35 * p), 1.4);
    fillR(r, px + 7, py + 1, pw - 14, 1, GOLD_HI, 130);
    diamond(r, px + 8, py + ph * 0.5, 2.8, 3.2, GOLD_HI, 240);
    diamond(r, px + pw - 8, py + ph * 0.5, 2.8, 3.2, GOLD_HI, 240);
    textC(r, f, lbl, px + pw / 2, py + 4, 2, GOLD_HI, 255, true);
}

static inline const char* pingMessage(const Model& m) {
    const ch3::Ch3View* v = m.view;
    const int rid = currentRoomOf(m);
    const int mm = (rid >= 0) ? m.markMask[rid] : 0;
    if (mm & MK_MAP) return "COMPASS: THE PALACE MAP IS HERE";
    if (mm & MK_COMPASS) return "COMPASS: THE COMPASS IS HERE";
    if (mm & MK_BIGKEY) return "COMPASS: THE BIG KEY IS HERE";
    if (mm & MK_BIGCHEST) return "COMPASS: THE PRISM CANNON IS HERE";
    if (mm & MK_CHEST) return "COMPASS: A SHARD CHEST IS HERE";
    if (mm & MK_SMALLKEY) return "COMPASS: A SMALL KEY IS HERE";
    if (mm & MK_SHARD) return "COMPASS: A FLOOR SHARD IS HERE";
    if (m.targetRoom == ch3::R_2F && rid >= ch3::R_2A) return "COMPASS: BOSS BEYOND";
    if (rid == ch3::R_2F || (mm & MK_BOSS)) return "COMPASS: THE MIRROR AWAITS";
    (void)v;
    return "COMPASS: TREASURE IN THIS ROOM";
}

// Ping toast: compact glass pill at bottom-centre (y 532..556), clear of the
// room-name toast (y 91..153) that fires on the same room entry, the prompt
// plate (y 568+), controls row (y 574+) and all chests/urns/key bearers.
static inline void drawPingToast(SDL_Renderer* r, const Font& f, const Model& m, double anim) {
    if (m.pingTimer <= 0 || !m.hasCompass) return;
    double t = (double)m.pingTimer / 16.0;
    if (t > 1.0) t = 1.0;
    if (t < 0.0) t = 0.0;
    int a = (int)(255.0 * t);
    if (a <= 6) return;
    const char* msg = pingMessage(m);
    int tw = textW(msg, 2);
    int pw = 16 + 10 + tw + 26;
    int x = 400 - pw / 2;
    int y = (int)std::lround(532.0 + (1.0 - t) * 5.0);
    double p = 0.5 + 0.5 * std::sin(anim * 0.2);
    glow(r, 400, y + 12, (double)pw * 0.6, GOLD, (int)(a * (0.14 + 0.05 * p)), 0.42);
    fillR(r, x + 2, y + 4, pw, 24, SHADOW_C, (int)(a * 0.62));
    cutFillGrad(r, x, y, pw, 24, 7, Col{16, 25, 38}, Col{5, 9, 15}, (int)(a * 0.97));
    fillR(r, x + 9, y + 1, pw - 18, 1, AMBER_HI, (int)(a * 0.62));
    fillR(r, x + 10, y + 2, pw - 20, 1, GOLD, (int)(a * 0.30));
    cutOutline(r, x, y, pw, 24, 7, GOLD, (int)(a * 0.92), 1.5);
    cutOutline(r, x + 3, y + 3, pw - 6, 18, 5, STEEL, (int)(a * 0.32), 1.0);
    drawRose(r, &f, x + 20, y + 12, 8.6, needleAngle(m), m.targetRoom >= 0 && m.targetRoom != currentRoomOf(m),
             a, GOLD_HI, anim, false);
    text(r, f, msg, x + 34, y + 5, 2, mixCol(GOLD_HI, SILVER_HI, 0.28), a, true);
}

// ============================================================================
//  PUBLIC: drawHud — call after ch3art::drawGame in exploration (not mapOpen)
// ============================================================================
void drawHud(SDL_Renderer* r, const Font& font, const Model& m) {
    if (!r || !m.view) return;
    const ch3::Ch3View& v = *m.view;
    if (v.phase != ch3::PH_EXPLORE) return;   // intro / boss / cutscene / ending
    if (v.dialogueBlocked) return;            // dialogue freezes gameplay; keep the frame clean
    if (v.deadFade > 0) return;               // death fade
    ch3paint::PaintGuard pg(r);
    const double anim = (double)v.animTimer;
    drawHudChipPlaques(r, font, m, anim);
    // in-world wayfinder: hide while the room-name toast card is up (y 91..153)
    if (m.hasCompass && (m.guideMode == GM_DOOR || m.guideMode == GM_ROOM) && v.roomNameTimer <= 36) {
        if (m.guideMode == GM_DOOR) drawWayfinderDoor(r, font, m, anim);
        else drawWayfinderRoom(r, font, m, anim);
    }
    drawPingToast(r, font, m, anim);
}

} // namespace ch3map

#endif // CH3_MAP_H
