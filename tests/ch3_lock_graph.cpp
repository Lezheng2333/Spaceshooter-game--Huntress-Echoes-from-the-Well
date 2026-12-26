// ============================================================================
// tests/ch3_lock_graph.cpp — Chapter 3 lock-graph gate (static + geometry +
// state-space search + mutation self-checks)
//
// Standalone, headless, no SDL window and no SDL link: it only reads
//   · ch3::roomDefs()          (ch3/ch3_rooms.h)   — doors, locks, rooms
//   · ch3::doorPassable()      (ch3/ch3_rooms.h)   — real passability semantics
//   · ch3/ch3_mirror.h / ch3/ch3_crystal.h constants — 1A mirror / 1B crystals
// and never hardcodes the door table: every pair/target/side/lock/opener is read
// from the room data. Expected values below are *contract assertions* (e.g.
// "small-key doors are exactly pair 5 + pair 22"), not a second door table.
//
// What it checks
//   STATIC   — 27 lock bits (pair 19 reserved): 26 pairs / 52 doors, mutual
//              targets, opposite sides, equal pos; small-key doors = pair5
//              (1C/1L) + pair22 (1O/2A); big-key = pair17 (1H/1N); one-way =
//              1H pair15 (1K side OPEN); 2F S pair27 always sealed; clearLock
//              1J=18 / 2D=26 / 2E=27; 1H pair8 / 1E pair10 single-side OPEN,
//              1D side SEALED; 1A/1B pair1/2 SEALED; switch/tile sources
//              (7+8, 9+10, 14, 20, 23, 24, 25) + 1M/1O key sources; every
//              SEALED/KEY pair has an opener; doorPassable() semantics.
//   GEOMETRY — 2px grid BFS (player r=9, PLAY=56..744 x 84..540, solids+pits,
//              1B dynamic crystals): start -> every door trigger band; every
//              door spawn -> every door + start; plates (r19), chests (r78),
//              floor shard / telepathy / key pickups (r26); 1A mirror interact
//              r96 + N door around the mirror; 1B blocked
//              (crystal8 r26) cannot cross to the north half, open state
//              connects both ways, R2 reachable from both sides, both crystal20
//              have clear direct basic shots; key/switch pots are shootable.
//   STATE    — exhaustive reachability over
//              (room, keys, bigKey, hasCannon, openLocks, got1M, got1O,
//               cleared1D, cleared1N, dropped1N, opened1D, opened1N, cleared1J)
//              using the real doorPassable() plus room events derived from the
//              room data (1A mirror->pair1, 1B crystals->pair2, 1D pots/plates,
//              1D skulls+big chest->Cannon, 1F->14, 1L->20, 1M key, 1N clear->
//              tile->Big Key, 1O key, 1J clear->18, 2A->23, 2B->24, 2C->25,
//              2D/2E clear->26/27; Red Eyegore is basic-immune so 2D/2E clears
//              require the Prism Cannon; small keys are consumed, Big Key is
//              not). Asserts: 21 rooms reachable; 2F goal states > 0 and all
//              hold the Cannon; 0 dead-end states; no key-waste trap; WARN only
//              for 2D reachable without the Cannon (reversible).
//   MUTATIONS— in-memory copy mutations; default run self-checks every mutation
//              and PASSes only if the checker catches/corrects as expected.
//              `--mutate NAME` runs one mutation and exits 0 iff its expected
//              signature is observed (use `--list-mutations` for names).
//
// Build (from repo root; tested with Xcode clang on macOS, no -lSDL2 needed):
//   clang++ -std=c++11 -O2 -I/opt/homebrew/include/SDL2 \
//     tests/ch3_lock_graph.cpp -o /tmp/ch3_lock_graph
//   (SDL2 headers are needed only because ch3_types.h / art_fx.h include
//    <SDL.h> for types; this test calls no SDL function and links no SDL lib.
//    On Linux use e.g. `-I/usr/include/SDL2` or `$(pkg-config --cflags sdl2)`.)
// Run:
//   /tmp/ch3_lock_graph                 # baseline + all mutation self-checks
//   /tmp/ch3_lock_graph --mutate third-key
//   /tmp/ch3_lock_graph --list-mutations
//   CH3_LOCK_MUTATE=flip-side /tmp/ch3_lock_graph
// Exit codes: 0 = PASS (baseline gates + mutation expectations); 1 = gate or
//             mutation self-check failed; 2 = usage error.
//
// Model fidelity reference (audited prototype, read-only): 39,600 states /
// 91 goal states / 0 dead ends / shortest 25 actions / 2D-no-Cannon 299 states.
// The test prints a REF note if these baseline counts drift.
//
// Note on mutation expectations — two audit TODO expectations were wrong; the
// C++ model (and the Python prototype itself) refutes them:
//   · `drop-1m-key → still PASS`: with one remaining key source, spending the
//     only key on the optional pair 5 (1C/1L) strands pair 22 and creates 3,240
//     key-waste dead-end states. The test asserts the correct catch:
//     dead_ends>0. The `single-key-open` control (one key source + pair5 OPEN)
//     shows the search layer passes once the optional key door stops being a
//     key sink (goals=56, dead_ends=0).
//   · `red key bearer → goal unreachable`: reaching 2F does not depend on the
//     1O key (the 1M key opens pair22) and the Prism Cannon is obtained without
//     keys (1C→1N Big Key, 1C→1D chest), so the goal stays reachable (91 goals,
//     0 dead ends); only the static key-bearer contract rejects the change.
// Total: 9 mutation self-checks = 6 failure-catching mutants (third-key,
// no-key-source, flip-side, flip-target, drop-1m-key, no-cannon-source) + 3
// positive/partial controls: single-key-open (state PASS), red-key-bearer
// (static reject, state PASS), valid-shift (all layers PASS).
// ============================================================================

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <set>
#include <algorithm>
#include <chrono>

// Chapter 3 headers. ch3_types.h includes <SDL.h> (types only) and
// ../constants.h + ../art_fx.h; nothing here links SDL.
#include "../v2.0.0/multiple code files/ch3/ch3_rooms.h"
#include "../v2.0.0/multiple code files/ch3/ch3_mirror.h"
#include "../v2.0.0/multiple code files/ch3/ch3_crystal.h"

namespace {

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------
static std::string fmtStr(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return std::string(buf);
}

struct Report {
    int checks;
    std::vector<std::string> errors;
    Report() : checks(0) {}
    bool check(bool cond, const std::string& msg) {
        ++checks;
        if (!cond) errors.push_back(msg);
        return cond;
    }
    bool ok() const { return errors.empty(); }
};

struct Model {
    std::vector<ch3::Ch3RoomDef> rooms;
    Model() : rooms(ch3::roomDefs()) {}
};

static const char* kRoomCodes[21] = {
    "1A","1B","1C","1D","1E","1F","1G","1H","1J","1K","1L","1M","1N","1O","1P",
    "2A","2B","2C","2D","2E","2F"
};

static const ch3::Ch3RoomDef* roomById(const Model& m, int id) {
    for (size_t i = 0; i < m.rooms.size(); ++i)
        if (m.rooms[i].id == id) return &m.rooms[i];
    return nullptr;
}
static const ch3::Ch3RoomDef* roomByCode(const Model& m, const char* code) {
    if (!code) return nullptr;
    for (size_t i = 0; i < m.rooms.size(); ++i)
        if (m.rooms[i].code && std::strcmp(m.rooms[i].code, code) == 0) return &m.rooms[i];
    return nullptr;
}
static std::string codeOfRoomId(const Model& m, int id) {
    const ch3::Ch3RoomDef* r = roomById(m, id);
    return r && r->code ? std::string(r->code) : fmtStr("#%d", id);
}
static const ch3::Ch3DoorDef* findDoorByPair(const ch3::Ch3RoomDef& rd, int pair) {
    for (size_t i = 0; i < rd.doors.size(); ++i)
        if (rd.doors[i].pairId == pair) return &rd.doors[i];
    return nullptr;
}
static int oppositeSide(int s) {
    switch (s) {
        case ch3::SIDE_N: return ch3::SIDE_S;
        case ch3::SIDE_S: return ch3::SIDE_N;
        case ch3::SIDE_W: return ch3::SIDE_E;
        case ch3::SIDE_E: return ch3::SIDE_W;
        default: return -1;
    }
}
static const char* sideName(int s) {
    switch (s) {
        case ch3::SIDE_N: return "N";
        case ch3::SIDE_S: return "S";
        case ch3::SIDE_W: return "W";
        case ch3::SIDE_E: return "E";
        default: return "?";
    }
}
static const char* lockName(int l) {
    switch (l) {
        case ch3::DL_OPEN: return "OPEN";
        case ch3::DL_SMALL_KEY: return "SMALL_KEY";
        case ch3::DL_BIG_KEY: return "BIG_KEY";
        case ch3::DL_SEALED: return "SEALED";
        case ch3::DL_ONE_WAY: return "ONE_WAY";
        default: return "?";
    }
}
static unsigned int allLockBits() {
    unsigned int v = 0;
    for (int p = 1; p <= 27; ++p) v |= (1u << p);
    return v;
}
static bool isLockedDoor(const ch3::Ch3DoorDef& d) {
    return d.lock == ch3::DL_SEALED || d.lock == ch3::DL_SMALL_KEY || d.lock == ch3::DL_BIG_KEY;
}
static int countNonBubbleEnemies(const ch3::Ch3RoomDef& rd) {
    int n = 0;
    for (size_t i = 0; i < rd.spawns.size(); ++i)
        if (rd.spawns[i].type != ch3::EN_BUBBLE) ++n;
    return n;
}
static bool hasRedEyegore(const ch3::Ch3RoomDef& rd) {
    for (size_t i = 0; i < rd.spawns.size(); ++i)
        if (rd.spawns[i].type == ch3::EN_RED_EYEGORE) return true;
    return false;
}
static bool hasBasicKillableEnemy(const ch3::Ch3RoomDef& rd) {
    for (size_t i = 0; i < rd.spawns.size(); ++i) {
        int t = rd.spawns[i].type;
        if (t != ch3::EN_BUBBLE && t != ch3::EN_RED_EYEGORE) return true;
    }
    return false;
}
static bool hasPropType(const ch3::Ch3RoomDef& rd, int type) {
    for (size_t i = 0; i < rd.props.size(); ++i)
        if (rd.props[i].type == type) return true;
    return false;
}
static int countPropType(const ch3::Ch3RoomDef& rd, int type) {
    int n = 0;
    for (size_t i = 0; i < rd.props.size(); ++i)
        if (rd.props[i].type == type) ++n;
    return n;
}
static bool hasPropAt(const ch3::Ch3RoomDef& rd, int type, double x, double y) {
    for (size_t i = 0; i < rd.props.size(); ++i)
        if (rd.props[i].type == type && std::fabs(rd.props[i].x - x) < 0.51 && std::fabs(rd.props[i].y - y) < 0.51)
            return true;
    return false;
}
static bool hasPropExact(const ch3::Ch3RoomDef& rd, int type, double x, double y, double w, double h) {
    for (size_t i = 0; i < rd.props.size(); ++i) {
        const ch3::Ch3PropDef& p = rd.props[i];
        if (p.type == type && std::fabs(p.x - x) < 0.51 && std::fabs(p.y - y) < 0.51 &&
            std::fabs(p.w - w) < 0.51 && std::fabs(p.h - h) < 0.51) return true;
    }
    return false;
}
static bool hasSolidExact(const ch3::Ch3RoomDef& rd, double x, double y, double w, double h) {
    for (size_t i = 0; i < rd.solids.size(); ++i) {
        const ch3::Ch3Rect& r = rd.solids[i];
        if (std::fabs(r.x - x) < 0.51 && std::fabs(r.y - y) < 0.51 &&
            std::fabs(r.w - w) < 0.51 && std::fabs(r.h - h) < 0.51) return true;
    }
    return false;
}
static const ch3::Ch3PlateDef* findPlateByLock(const ch3::Ch3RoomDef& rd, int lockId, int& outIndex) {
    outIndex = -1;
    for (size_t i = 0; i < rd.plates.size(); ++i) {
        if (rd.plates[i].lockId == lockId && !rd.plates[i].trap) {
            outIndex = (int)i;
            return &rd.plates[i];
        }
    }
    return nullptr;
}

// Format a set of (roomId, pair) as "1C/5, 1L/5, ...".
static std::string fmtDoorSet(const Model& m, const std::set<std::pair<int,int> >& s) {
    std::string out;
    for (std::set<std::pair<int,int> >::const_iterator it = s.begin(); it != s.end(); ++it) {
        if (!out.empty()) out += ", ";
        out += codeOfRoomId(m, it->first) + "/" + fmtStr("%d", it->second);
    }
    if (out.empty()) out = "(empty)";
    return out;
}

// ===========================================================================
// 1. STATIC CONTRACT CHECKS
// ===========================================================================
struct StaticReport {
    Report rep;
    std::vector<std::string> notes;
    // Summary counters (for concise output).
    int usedPairs, totalDoors, lockedPairs, coveredLockedPairs, oneWayPairs;
    StaticReport() : usedPairs(0), totalDoors(0), lockedPairs(0), coveredLockedPairs(0), oneWayPairs(0) {}
};

static void expectDoorLock(const Model& m, Report& R, int roomId, int pairId, int expectedLock, const char* label) {
    const ch3::Ch3RoomDef* rd = roomById(m, roomId);
    if (!rd) {
        R.check(false, fmtStr("%s: room %s missing", label, codeOfRoomId(m, roomId).c_str()));
        return;
    }
    const ch3::Ch3DoorDef* d = findDoorByPair(*rd, pairId);
    if (!d) {
        R.check(false, fmtStr("%s: %s pair %d missing", label, rd->code, pairId));
        return;
    }
    R.check(d->lock == expectedLock, fmtStr("%s: %s pair %d lock=%s, expected %s",
            label, rd->code, pairId, lockName(d->lock), lockName(expectedLock)));
}

static StaticReport runStaticChecks(const Model& m) {
    StaticReport out;
    Report& R = out.rep;

    // ---- 1.1 room table sanity (lookup precondition) ----------------------
    R.check((int)m.rooms.size() == 21, fmtStr("rooms: expected 21, got %d", (int)m.rooms.size()));
    std::map<std::string, int> codeCount;
    for (size_t i = 0; i < m.rooms.size(); ++i) {
        R.check(m.rooms[i].id == (int)i,
                fmtStr("rooms[%d]: id=%d (roomDefs() must be indexed by RoomId)", (int)i, m.rooms[i].id));
        if (m.rooms[i].code) codeCount[m.rooms[i].code]++;
        else R.check(false, fmtStr("rooms[%d]: null code", (int)i));
    }
    for (int i = 0; i < 21; ++i) {
        int c = codeCount.count(kRoomCodes[i]) ? codeCount[kRoomCodes[i]] : 0;
        R.check(c == 1, fmtStr("rooms: code %s appears %d times (expected 1)", kRoomCodes[i], c));
    }
    R.check((int)codeCount.size() == 21, fmtStr("rooms: unique codes=%d (expected 21)", (int)codeCount.size()));

    // ---- 1.2 pair structure: 26 pairs / 52 doors; pair 19 reserved --------
    struct DoorLoc { int roomIdx; int doorIdx; };
    std::map<int, std::vector<DoorLoc> > byPair;
    int totalDoors = 0;
    for (int ri = 0; ri < (int)m.rooms.size(); ++ri) {
        const ch3::Ch3RoomDef& rd = m.rooms[ri];
        for (int di = 0; di < (int)rd.doors.size(); ++di) {
            const ch3::Ch3DoorDef& d = rd.doors[di];
            ++totalDoors;
            byPair[d.pairId].push_back(DoorLoc{ri, di});
            R.check(d.pairId >= 1 && d.pairId <= 27,
                    fmtStr("room %s door[%d]: pairId %d outside 1..27", rd.code ? rd.code : "?", di, d.pairId));
            R.check(d.pairId != ch3::LB_PAIR_19,
                    fmtStr("room %s door[%d]: pair 19 is reserved but used", rd.code ? rd.code : "?", di));
            R.check(d.side >= 0 && d.side <= 3,
                    fmtStr("room %s door[%d]: side %d invalid", rd.code ? rd.code : "?", di, d.side));
            R.check(d.lock >= 0 && d.lock <= 4,
                    fmtStr("room %s door[%d]: lock %d invalid", rd.code ? rd.code : "?", di, d.lock));
            R.check(roomById(m, d.targetRoom) != nullptr,
                    fmtStr("room %s door[%d]: targetRoom %d missing", rd.code ? rd.code : "?", di, d.targetRoom));
            R.check(d.targetRoom != rd.id,
                    fmtStr("pair %d: %s door targets its own room", d.pairId, rd.code ? rd.code : "?"));
        }
    }
    out.totalDoors = totalDoors;
    R.check(totalDoors == 52, fmtStr("doors: expected 52, got %d", totalDoors));
    R.check((int)byPair.size() == 26, fmtStr("pairs: expected 26 used (1..27 minus 19), got %d", (int)byPair.size()));
    for (int p = 1; p <= 27; ++p) {
        if (p == ch3::LB_PAIR_19) {
            R.check(byPair.find(p) == byPair.end(), "pair 19 is reserved and must not appear on any door");
        } else {
            R.check(byPair.find(p) != byPair.end(), fmtStr("pair %d: missing from roomDefs()", p));
        }
    }
    out.usedPairs = (int)byPair.size();

    for (std::map<int, std::vector<DoorLoc> >::const_iterator it = byPair.begin(); it != byPair.end(); ++it) {
        const int p = it->first;
        const std::vector<DoorLoc>& v = it->second;
        if (p < 1 || p > 27 || p == ch3::LB_PAIR_19) continue;
        R.check((int)v.size() == 2, fmtStr("pair %d: expected 2 doors, got %d", p, (int)v.size()));
        if (v.size() != 2) continue;
        const ch3::Ch3RoomDef& ra = m.rooms[v[0].roomIdx];
        const ch3::Ch3RoomDef& rb = m.rooms[v[1].roomIdx];
        const ch3::Ch3DoorDef& da = ra.doors[v[0].doorIdx];
        const ch3::Ch3DoorDef& db = rb.doors[v[1].doorIdx];
        R.check(da.targetRoom == rb.id,
                fmtStr("pair %d: target mismatch: %s -> %s, expected %s",
                       p, ra.code, codeOfRoomId(m, da.targetRoom).c_str(), rb.code));
        R.check(db.targetRoom == ra.id,
                fmtStr("pair %d: target mismatch: %s -> %s, expected %s",
                       p, rb.code, codeOfRoomId(m, db.targetRoom).c_str(), ra.code));
        R.check(da.side >= 0 && da.side <= 3 && db.side >= 0 && db.side <= 3 && oppositeSide(da.side) == db.side,
                fmtStr("pair %d: sides not opposite: %s(%s) vs %s(%s)",
                       p, ra.code, sideName(da.side), rb.code, sideName(db.side)));
        R.check(std::fabs(da.pos - db.pos) < 1e-6,
                fmtStr("pair %d: pos mismatch: %s %.3f vs %s %.3f", p, ra.code, da.pos, rb.code, db.pos));
    }

    // ---- 1.3 small-key / big-key / one-way doors --------------------------
    std::set<std::pair<int,int> > smallActual, bigActual;
    std::vector<DoorLoc> oneWay;
    for (int ri = 0; ri < (int)m.rooms.size(); ++ri) {
        const ch3::Ch3RoomDef& rd = m.rooms[ri];
        for (int di = 0; di < (int)rd.doors.size(); ++di) {
            const ch3::Ch3DoorDef& d = rd.doors[di];
            if (d.lock == ch3::DL_SMALL_KEY) smallActual.insert(std::make_pair(rd.id, d.pairId));
            if (d.lock == ch3::DL_BIG_KEY) bigActual.insert(std::make_pair(rd.id, d.pairId));
            if (d.lock == ch3::DL_ONE_WAY) oneWay.push_back(DoorLoc{ri, di});
        }
    }
    std::set<std::pair<int,int> > smallExpected;
    smallExpected.insert(std::make_pair((int)ch3::R_1C, (int)ch3::LB_PAIR_5));
    smallExpected.insert(std::make_pair((int)ch3::R_1L, (int)ch3::LB_PAIR_5));
    smallExpected.insert(std::make_pair((int)ch3::R_1O, (int)ch3::LB_PAIR_22));
    smallExpected.insert(std::make_pair((int)ch3::R_2A, (int)ch3::LB_PAIR_22));
    R.check(smallActual == smallExpected,
            fmtStr("small-key doors must be exactly pair5 (1C/1L) + pair22 (1O/2A); actual={%s}",
                   fmtDoorSet(m, smallActual).c_str()));

    std::set<std::pair<int,int> > bigExpected;
    bigExpected.insert(std::make_pair((int)ch3::R_1H, (int)ch3::LB_PAIR_17));
    bigExpected.insert(std::make_pair((int)ch3::R_1N, (int)ch3::LB_PAIR_17));
    R.check(bigActual == bigExpected,
            fmtStr("big-key doors must be exactly pair17 (1H/1N); actual={%s}",
                   fmtDoorSet(m, bigActual).c_str()));

    out.oneWayPairs = 0;
    R.check(oneWay.size() == 1, fmtStr("one-way: expected exactly 1 DL_ONE_WAY door, got %d", (int)oneWay.size()));
    if (!oneWay.empty()) {
        const ch3::Ch3RoomDef& rd = m.rooms[oneWay[0].roomIdx];
        const ch3::Ch3DoorDef& d = rd.doors[oneWay[0].doorIdx];
        R.check(rd.id == ch3::R_1H && d.pairId == ch3::LB_PAIR_15,
                fmtStr("one-way: expected 1H pair15, got %s pair %d", rd.code, d.pairId));
        out.oneWayPairs = 1;
    }
    expectDoorLock(m, R, ch3::R_1K, ch3::LB_PAIR_15, ch3::DL_OPEN, "one-way counterpart 1K pair15 OPEN");
    expectDoorLock(m, R, ch3::R_1H, ch3::LB_PAIR_15, ch3::DL_ONE_WAY, "one-way 1H pair15 ONE_WAY");

    // ---- 1.4 2F south door pair 27 always sealed --------------------------
    {
        const ch3::Ch3RoomDef* r2f = roomById(m, ch3::R_2F);
        R.check(r2f != nullptr, "2F room missing");
        if (r2f) {
            const ch3::Ch3DoorDef* sd = nullptr;
            for (size_t i = 0; i < r2f->doors.size(); ++i)
                if (r2f->doors[i].side == ch3::SIDE_S) sd = &r2f->doors[i];
            R.check(sd != nullptr, "2F: missing SIDE_S door");
            if (sd) {
                R.check(sd->pairId == ch3::LB_PAIR_27,
                        fmtStr("2F S door must be pair27 (got %d)", sd->pairId));
                ch3::Ch3RoomState rs;
                unsigned int all = allLockBits();
                R.check(!ch3::doorPassable(ch3::R_2F, *sd, rs, all),
                        "doorPassable: 2F S door pair27 must stay sealed with all locks open");
                R.check(!ch3::doorPassable(ch3::R_2F, *sd, rs, 0u),
                        "doorPassable: 2F S door pair27 must be sealed with no locks open");
            }
        }
    }

    // ---- 1.5 clearLock: 1J=18, 2D=26, 2E=27, all others 0 -----------------
    {
        struct ClearExp { int room; int lock; const char* code; };
        const ClearExp exp[3] = {
            { (int)ch3::R_1J, (int)ch3::LB_PAIR_18, "1J" },
            { (int)ch3::R_2D, (int)ch3::LB_PAIR_26, "2D" },
            { (int)ch3::R_2E, (int)ch3::LB_PAIR_27, "2E" }
        };
        for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
            const ch3::Ch3RoomDef& rd = m.rooms[ri];
            int expected = 0;
            for (int i = 0; i < 3; ++i) if (rd.id == exp[i].room) expected = exp[i].lock;
            R.check(rd.clearLock == expected,
                    fmtStr("clearLock: %s expected %d, got %d", rd.code, expected, rd.clearLock));
        }
        for (int i = 0; i < 3; ++i) {
            const ch3::Ch3RoomDef* rd = roomById(m, exp[i].room);
            if (!rd) { R.check(false, fmtStr("clearLock: %s room missing", exp[i].code)); continue; }
            const ch3::Ch3DoorDef* d = findDoorByPair(*rd, exp[i].lock);
            R.check(d != nullptr && d->lock == ch3::DL_SEALED,
                    fmtStr("clearLock: %s clearLock %d must name a DL_SEALED door in the same room", rd->code, exp[i].lock));
            R.check(countNonBubbleEnemies(*rd) > 0,
                    fmtStr("clearLock: %s has clearLock=%d but no enemies to clear", rd->code, exp[i].lock));
        }
    }

    // ---- 1.6 single-side open doors (1H pair8 / 1E pair10) -----------------
    expectDoorLock(m, R, ch3::R_1H, ch3::LB_PAIR_8, ch3::DL_OPEN, "1H pair8 single-side OPEN");
    expectDoorLock(m, R, ch3::R_1D, ch3::LB_PAIR_8, ch3::DL_SEALED, "1D pair8 SEALED");
    expectDoorLock(m, R, ch3::R_1E, ch3::LB_PAIR_10, ch3::DL_OPEN, "1E pair10 single-side OPEN");
    expectDoorLock(m, R, ch3::R_1D, ch3::LB_PAIR_10, ch3::DL_SEALED, "1D pair10 SEALED");

    // ---- 1.7 1A/1B pair1/pair2 both SEALED ---------------------------------
    expectDoorLock(m, R, ch3::R_1A, ch3::LB_PAIR_1, ch3::DL_SEALED, "1A pair1 SEALED");
    expectDoorLock(m, R, ch3::R_1B, ch3::LB_PAIR_1, ch3::DL_SEALED, "1B pair1 SEALED");
    expectDoorLock(m, R, ch3::R_1B, ch3::LB_PAIR_2, ch3::DL_SEALED, "1B pair2 SEALED");
    expectDoorLock(m, R, ch3::R_1C, ch3::LB_PAIR_2, ch3::DL_SEALED, "1C pair2 SEALED");

    // ---- 1.8 1J pair16 ambush seal target + 1K one-way ---------------------
    expectDoorLock(m, R, ch3::R_1J, ch3::LB_PAIR_16, ch3::DL_OPEN, "1J ambush-sealed pair16 OPEN (E to 1H)");
    expectDoorLock(m, R, ch3::R_1H, ch3::LB_PAIR_16, ch3::DL_OPEN, "1H pair16 OPEN (W to 1J)");

    // ---- 1.9 1A mirror / 1B crystal constants ↔ roomDefs -------------------
    {
        const ch3::Ch3RoomDef* r1a = roomById(m, ch3::R_1A);
        if (r1a) {
            R.check(hasPropExact(*r1a, ch3::PROP_MIRROR_EVENT, ch3::MIRROR_1A_X, ch3::MIRROR_1A_Y,
                                 ch3::MIRROR_1A_W, ch3::MIRROR_1A_H),
                    "1A: PROP_MIRROR_EVENT missing/misaligned with MIRROR_1A_* constants");
            R.check(hasSolidExact(*r1a, ch3::MIRROR_1A_SOLID_X, ch3::MIRROR_1A_SOLID_Y,
                                  ch3::MIRROR_1A_SOLID_W, ch3::MIRROR_1A_SOLID_H),
                    "1A: mirror solid missing/misaligned with MIRROR_1A_SOLID_* constants");
            R.check(std::fabs(ch3::MIRROR_1A_INTERACT_Y - (ch3::MIRROR_1A_Y + ch3::MIRROR_1A_H * 0.5 + 42.0)) < 1e-6,
                    "1A: MIRROR_1A_INTERACT_Y must equal mirror bottom + 42");
        }
        const ch3::Ch3RoomDef* r1b = roomById(m, ch3::R_1B);
        if (r1b) {
            R.check(countPropType(*r1b, ch3::PROP_CRYSTAL20) == 2,
                    fmtStr("1B: expected 2 PROP_CRYSTAL20, got %d", countPropType(*r1b, ch3::PROP_CRYSTAL20)));
            R.check(countPropType(*r1b, ch3::PROP_CRYSTAL8) == 1,
                    fmtStr("1B: expected 1 PROP_CRYSTAL8, got %d", countPropType(*r1b, ch3::PROP_CRYSTAL8)));
            for (int i = 0; i < ch3::CRYSTAL20_COUNT; ++i) {
                R.check(hasPropAt(*r1b, ch3::PROP_CRYSTAL20, ch3::CRYSTAL20_X[i], ch3::CRYSTAL20_Y),
                        fmtStr("1B: PROP_CRYSTAL20[%d] missing/misaligned with CRYSTAL20_* constants", i));
            }
            R.check(hasPropAt(*r1b, ch3::PROP_CRYSTAL8, ch3::CRYSTAL8_X, ch3::CRYSTAL8_Y),
                    "1B: PROP_CRYSTAL8 missing/misaligned with CRYSTAL8_* constants");
            R.check(hasPropExact(*r1b, ch3::PROP_MIRROR_PANEL, ch3::MIRROR_1B_LEFT_X, ch3::MIRROR_1B_LEFT_Y,
                                 ch3::MIRROR_1B_LEFT_W, ch3::MIRROR_1B_LEFT_H),
                    "1B: left wall mirror missing/misaligned with MIRROR_1B_LEFT_* constants");
            R.check(hasPropExact(*r1b, ch3::PROP_MIRROR_PANEL, ch3::MIRROR_1B_RIGHT_X, ch3::MIRROR_1B_RIGHT_Y,
                                 ch3::MIRROR_1B_RIGHT_W, ch3::MIRROR_1B_RIGHT_H),
                    "1B: right wall mirror missing/misaligned with MIRROR_1B_RIGHT_* constants");
        }
        // Ch3MirrorSystem registration must agree with the room data / constants.
        ch3::Ch3MirrorSystem ms;
        const ch3::Ch3Mirror* em = ms.eventMirror();
        R.check(em != nullptr, "mirror system: 1A event mirror not registered");
        if (em) {
            R.check(em->mode == ch3::MIRROR_MODE_EVENT && em->room == ch3::R_1A,
                    "mirror system: event mirror must be MIRROR_MODE_EVENT in 1A");
            R.check(std::fabs(em->x - ch3::MIRROR_1A_X) < 0.51 && std::fabs(em->y - ch3::MIRROR_1A_Y) < 0.51 &&
                    std::fabs(em->w - ch3::MIRROR_1A_W) < 0.51 && std::fabs(em->h - ch3::MIRROR_1A_H) < 0.51,
                    "mirror system: event mirror geometry must match MIRROR_1A_* constants");
            R.check(std::fabs(em->interactX() - ch3::MIRROR_1A_X) < 0.51 &&
                    std::fabs(em->interactY() - ch3::MIRROR_1A_INTERACT_Y) < 0.51 &&
                    std::fabs(em->interactRadius - ch3::MIRROR_1A_INTERACT_RADIUS) < 0.51,
                    "mirror system: event mirror interact point/radius must match MIRROR_1A_INTERACT_*");
            R.check(em->inInteractRange(ch3::MIRROR_1A_X, ch3::MIRROR_1A_INTERACT_Y) &&
                    !em->inInteractRange(ch3::MIRROR_1A_X, ch3::MIRROR_1A_INTERACT_Y + ch3::MIRROR_1A_INTERACT_RADIUS + 1.0),
                    "mirror system: event mirror interact range differs from MIRROR_1A_INTERACT_RADIUS");
        }
        int wall1B = 0;
        bool wallLeft = false, wallRight = false;
        for (int i = 0; i < ms.count; ++i) {
            const ch3::Ch3Mirror& wm = ms.mirrors[i];
            if (wm.mode != ch3::MIRROR_MODE_WALL || wm.room != ch3::R_1B) continue;
            ++wall1B;
            if (std::fabs(wm.x - ch3::MIRROR_1B_LEFT_X) < 0.51 && std::fabs(wm.y - ch3::MIRROR_1B_LEFT_Y) < 0.51) wallLeft = true;
            if (std::fabs(wm.x - ch3::MIRROR_1B_RIGHT_X) < 0.51 && std::fabs(wm.y - ch3::MIRROR_1B_RIGHT_Y) < 0.51) wallRight = true;
        }
        R.check(wall1B == 2 && wallLeft && wallRight,
                "mirror system: 1B must register 2 wall mirrors at MIRROR_1B_LEFT/RIGHT_* positions");
    }

    // ---- 1.10 plate / switch sources (7+8, 9+10, 14, 20, 23, 24, 25) ------
    std::map<int, std::vector<int> > plateLockRooms; // lockId -> rooms (non-trap plates only)
    for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
        const ch3::Ch3RoomDef& rd = m.rooms[ri];
        for (size_t pi = 0; pi < rd.plates.size(); ++pi) {
            const ch3::Ch3PlateDef& p = rd.plates[pi];
            if (p.trap && p.lockId != 0) {
                R.check(false, fmtStr("plates: %s plate[%d] trap must not open lock %d", rd.code, (int)pi, p.lockId));
            }
            if (p.lockId > 0 && !p.trap) plateLockRooms[p.lockId].push_back(rd.id);
            // PL_UNDER_POT + lockId: link to a pot that hides a switch.
            if (p.style == ch3::PL_UNDER_POT && p.lockId > 0) {
                R.check(p.potIndex >= 0 && p.potIndex < (int)rd.pots.size(),
                        fmtStr("plates: %s plate[%d] potIndex %d out of range", rd.code, (int)pi, p.potIndex));
                if (p.potIndex >= 0 && p.potIndex < (int)rd.pots.size()) {
                    R.check(rd.pots[p.potIndex].hidesSwitch >= 0,
                            fmtStr("plates: %s pot[%d] must hide a switch for plate lock %d", rd.code, p.potIndex, p.lockId));
                }
            }
        }
    }
    {
        std::set<int> actualLocks;
        for (std::map<int, std::vector<int> >::const_iterator it = plateLockRooms.begin(); it != plateLockRooms.end(); ++it)
            actualLocks.insert(it->first);
        std::set<int> expectedLocks;
        expectedLocks.insert((int)ch3::LB_PAIR_7);
        expectedLocks.insert((int)ch3::LB_PAIR_9);
        expectedLocks.insert((int)ch3::LB_PAIR_14);
        expectedLocks.insert((int)ch3::LB_PAIR_20);
        expectedLocks.insert((int)ch3::LB_PAIR_23);
        expectedLocks.insert((int)ch3::LB_PAIR_24);
        expectedLocks.insert((int)ch3::LB_PAIR_25);
        bool same = (actualLocks == expectedLocks);
        std::string act;
        for (std::set<int>::const_iterator it = actualLocks.begin(); it != actualLocks.end(); ++it) {
            if (!act.empty()) act += ",";
            act += fmtStr("%d", *it);
        }
        R.check(same, fmtStr("plates: switch/tile lockIds must be exactly {7,9,14,20,23,24,25}; actual={%s}", act.c_str()));
    }
    {
        // Provenance: which room hosts which switch/tile.
        struct SrcExp { int room; int lock; const char* code; };
        const SrcExp srcExp[7] = {
            { (int)ch3::R_1D, (int)ch3::LB_PAIR_7, "1D" },
            { (int)ch3::R_1D, (int)ch3::LB_PAIR_9, "1D" },
            { (int)ch3::R_1F, (int)ch3::LB_PAIR_14, "1F" },
            { (int)ch3::R_1L, (int)ch3::LB_PAIR_20, "1L" },
            { (int)ch3::R_2A, (int)ch3::LB_PAIR_23, "2A" },
            { (int)ch3::R_2B, (int)ch3::LB_PAIR_24, "2B" },
            { (int)ch3::R_2C, (int)ch3::LB_PAIR_25, "2C" }
        };
        for (int i = 0; i < 7; ++i) {
            std::vector<int>& rooms = plateLockRooms[srcExp[i].lock];
            R.check(rooms.size() == 1 && rooms[0] == srcExp[i].room,
                    fmtStr("plates: lock %d expected once in %s", srcExp[i].lock, srcExp[i].code));
        }
        // 1D two switches + pot index links.
        const ch3::Ch3RoomDef* r1d = roomById(m, ch3::R_1D);
        if (r1d) {
            int i7 = -1, i9 = -1;
            const ch3::Ch3PlateDef* p7 = findPlateByLock(*r1d, ch3::LB_PAIR_7, i7);
            const ch3::Ch3PlateDef* p9 = findPlateByLock(*r1d, ch3::LB_PAIR_9, i9);
            R.check(p7 != nullptr && p7->style == ch3::PL_UNDER_POT && p7->potIndex == 1,
                    fmtStr("plates: 1D W switch must be PL_UNDER_POT under pot[1] (got idx %d)", p7 ? p7->potIndex : -99));
            R.check(p9 != nullptr && p9->style == ch3::PL_UNDER_POT && p9->potIndex == 3,
                    fmtStr("plates: 1D E switch must be PL_UNDER_POT under pot[3] (got idx %d)", p9 ? p9->potIndex : -99));
            if (p7 && p7->potIndex >= 0 && p7->potIndex < (int)r1d->pots.size())
                R.check(r1d->pots[p7->potIndex].hidesSwitch == p7->potIndex, "plates: 1D pot[1] hidesSwitch must be 1");
            if (p9 && p9->potIndex >= 0 && p9->potIndex < (int)r1d->pots.size())
                R.check(r1d->pots[p9->potIndex].hidesSwitch == p9->potIndex, "plates: 1D pot[3] hidesSwitch must be 3");
            R.check(plateLockRooms[ch3::LB_PAIR_7].size() == 1 && plateLockRooms[ch3::LB_PAIR_9].size() == 1,
                    "plates: 1D must host exactly the 7 and 9 switch plates");
        }
        const ch3::Ch3RoomDef* r1f = roomById(m, ch3::R_1F);
        if (r1f) {
            int idx = -1;
            const ch3::Ch3PlateDef* p = findPlateByLock(*r1f, ch3::LB_PAIR_14, idx);
            R.check(p != nullptr && p->style == ch3::PL_UNDER_POT && p->potIndex == 2,
                    fmtStr("plates: 1F switch must be PL_UNDER_POT under pot[2] (got idx %d)", p ? p->potIndex : -99));
            if (p && p->potIndex >= 0 && p->potIndex < (int)r1f->pots.size())
                R.check(r1f->pots[p->potIndex].hidesSwitch == p->potIndex, "plates: 1F pot[2] hidesSwitch must be 2");
        }
        const ch3::Ch3RoomDef* r2a = roomById(m, ch3::R_2A);
        if (r2a) {
            int idx = -1;
            const ch3::Ch3PlateDef* p = findPlateByLock(*r2a, ch3::LB_PAIR_23, idx);
            R.check(p != nullptr && p->style == ch3::PL_UNDER_POT && p->potIndex == 2,
                    fmtStr("plates: 2A switch must be PL_UNDER_POT under pot[2] (got idx %d)", p ? p->potIndex : -99));
            if (p && p->potIndex >= 0 && p->potIndex < (int)r2a->pots.size())
                R.check(r2a->pots[p->potIndex].hidesSwitch == p->potIndex, "plates: 2A pot[2] hidesSwitch must be 2");
        }
        const ch3::Ch3RoomDef* r1l = roomById(m, ch3::R_1L);
        if (r1l) {
            int idx = -1;
            const ch3::Ch3PlateDef* p = findPlateByLock(*r1l, ch3::LB_PAIR_20, idx);
            R.check(p != nullptr && p->style == ch3::PL_FLOOR && p->potIndex == -1 && p->correct == 1,
                    "plates: 1L pair20 source must be a PL_FLOOR correct tile");
        }
        const ch3::Ch3RoomDef* r2b = roomById(m, ch3::R_2B);
        if (r2b) {
            int idx = -1;
            const ch3::Ch3PlateDef* p = findPlateByLock(*r2b, ch3::LB_PAIR_24, idx);
            R.check(p != nullptr && p->correct == 1 && p->trap == 0,
                    "plates: 2B pair24 source must be the correct (non-trap) tile");
            for (size_t i = 0; i < r2b->plates.size(); ++i)
                if ((int)i != idx)
                    R.check(r2b->plates[i].trap == 1 && r2b->plates[i].lockId == 0,
                            fmtStr("plates: 2B plate[%d] must be an inert trap", (int)i));
        }
        const ch3::Ch3RoomDef* r2c = roomById(m, ch3::R_2C);
        if (r2c) {
            int idx = -1;
            const ch3::Ch3PlateDef* p = findPlateByLock(*r2c, ch3::LB_PAIR_25, idx);
            R.check(p != nullptr && p->correct == 1 && p->trap == 0,
                    "plates: 2C pair25 source must be the correct (non-trap) tile");
            for (size_t i = 0; i < r2c->plates.size(); ++i)
                if ((int)i != idx)
                    R.check(r2c->plates[i].trap == 1 && r2c->plates[i].lockId == 0,
                            fmtStr("plates: 2C plate[%d] must be an inert trap", (int)i));
        }
        const ch3::Ch3RoomDef* r1n = roomById(m, ch3::R_1N);
        if (r1n) {
            // updateExplore() drops the chest on (rs.plates & 1u) -> plate[0].
            bool dropTile = (!r1n->plates.empty() && r1n->plates[0].correct == 1 &&
                             !r1n->plates[0].trap && r1n->plates[0].lockId == 0);
            R.check(dropTile, "plates: 1N plate[0] must be the correct non-trap drop tile (updateExplore checks rs.plates & 1u)");
        }
    }

    // ---- 1.11 two small-key sources: 1M pot[3] + 1O key-bearing Eyegore ---
    int keyPotCount = 0, keyPotRoom = -1, keyPotIndex = -1;
    int keyBearerCount = 0, keyBearerRoom = -1;
    bool keyBearerIsEyegore = false;
    for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
        const ch3::Ch3RoomDef& rd = m.rooms[ri];
        for (size_t pi = 0; pi < rd.pots.size(); ++pi) {
            if (rd.pots[pi].drop == 2) { ++keyPotCount; keyPotRoom = rd.id; keyPotIndex = (int)pi; }
        }
        for (size_t si = 0; si < rd.spawns.size(); ++si) {
            if (rd.spawns[si].keyBearer) {
                ++keyBearerCount; keyBearerRoom = rd.id;
                keyBearerIsEyegore = (rd.spawns[si].type == ch3::EN_EYEGORE);
            }
        }
    }
    R.check(keyPotCount == 1 && keyPotRoom == ch3::R_1M && keyPotIndex == 3,
            fmtStr("key sources: expected exactly 1 key pot at 1M pot[3]; got count=%d room=%s index=%d",
                   keyPotCount, codeOfRoomId(m, keyPotRoom).c_str(), keyPotIndex));
    R.check(keyBearerCount == 1 && keyBearerRoom == ch3::R_1O,
            fmtStr("key sources: expected exactly 1 key bearer in 1O; got count=%d room=%s",
                   keyBearerCount, codeOfRoomId(m, keyBearerRoom).c_str()));
    R.check(keyBearerCount != 1 || keyBearerIsEyegore, "key sources: 1O key bearer must be a basic-killable EN_EYEGORE (not Red Eyegore)");
    {
        int smallKeyPairCount = 0;
        std::set<int> smallKeyPairs;
        for (std::map<int, std::vector<DoorLoc> >::const_iterator it = byPair.begin(); it != byPair.end(); ++it) {
            for (size_t k = 0; k < it->second.size(); ++k) {
                const ch3::Ch3RoomDef& rd = m.rooms[it->second[k].roomIdx];
                const ch3::Ch3DoorDef& d = rd.doors[it->second[k].doorIdx];
                if (d.lock == ch3::DL_SMALL_KEY) smallKeyPairs.insert(d.pairId);
            }
        }
        smallKeyPairCount = (int)smallKeyPairs.size();
        int sources = keyPotCount + keyBearerCount;
        R.check(smallKeyPairCount == 2, fmtStr("key economy: expected 2 small-key door pairs, got %d", smallKeyPairCount));
        R.check(sources == 2, fmtStr("key economy: expected 2 small-key sources, got %d", sources));
        R.check(sources >= smallKeyPairCount,
                fmtStr("key economy: %d key sources < %d small-key door pairs", sources, smallKeyPairCount));
    }

    // ---- 1.12 chest sources (Cannon / Big Key) ----------------------------
    {
        const ch3::Ch3RoomDef* r1d = roomById(m, ch3::R_1D);
        const ch3::Ch3RoomDef* r1n = roomById(m, ch3::R_1N);
        R.check(r1d && r1d->chest.present && r1d->chest.kind == ch3::CHEST_CANNON,
                "chests: 1D big chest must be present and CHEST_CANNON (Prism Cannon source)");
        R.check(r1n && r1n->chest.present && r1n->chest.kind == ch3::CHEST_BIGKEY,
                "chests: 1N chest must be present and CHEST_BIGKEY (Big Key source)");
        if (r1d) {
            bool hasSkullGroup = false;
            for (size_t i = 0; i < r1d->spawns.size(); ++i)
                if (r1d->spawns[i].group == 2) hasSkullGroup = true;
            R.check(hasSkullGroup, "chests: 1D must have group-2 skull spawns for the big-chest ambush");
        }
    }

    // ---- 1.13 opener coverage: every SEALED/KEY pair has an opener --------
    std::map<int, std::vector<std::string> > openers; // pair -> source descriptions
    {
        // 1A mirror -> its sealed door pair
        const ch3::Ch3RoomDef* r1a = roomById(m, ch3::R_1A);
        if (r1a) {
            int sealed = 0, pair = -1;
            for (size_t i = 0; i < r1a->doors.size(); ++i)
                if (r1a->doors[i].lock == ch3::DL_SEALED) { ++sealed; pair = r1a->doors[i].pairId; }
            R.check(hasPropType(*r1a, ch3::PROP_MIRROR_EVENT), "openers: 1A must contain PROP_MIRROR_EVENT");
            R.check(sealed == 1, fmtStr("openers: 1A must have exactly 1 sealed door (mirror target), got %d", sealed));
            if (hasPropType(*r1a, ch3::PROP_MIRROR_EVENT) && sealed == 1 && pair > 0)
                openers[pair].push_back("1A:mirror");
        }
        // 1B crystals -> its N sealed door pair
        const ch3::Ch3RoomDef* r1b = roomById(m, ch3::R_1B);
        if (r1b) {
            bool puzzle = countPropType(*r1b, ch3::PROP_CRYSTAL20) == 2 && countPropType(*r1b, ch3::PROP_CRYSTAL8) == 1;
            int sealedN = 0, pair = -1;
            for (size_t i = 0; i < r1b->doors.size(); ++i)
                if (r1b->doors[i].side == ch3::SIDE_N && r1b->doors[i].lock == ch3::DL_SEALED) {
                    ++sealedN; pair = r1b->doors[i].pairId;
                }
            R.check(puzzle, "openers: 1B must have 2 crystal20 + 1 crystal8 props");
            R.check(sealedN == 1, fmtStr("openers: 1B must have exactly 1 sealed N door (crystal target), got %d", sealedN));
            if (puzzle && sealedN == 1 && pair > 0) openers[pair].push_back("1B:crystals");
        }
        // Plates -> openers (1D special: lock7 opens 7+8, lock9 opens 9+10)
        for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
            const ch3::Ch3RoomDef& rd = m.rooms[ri];
            for (size_t pi = 0; pi < rd.plates.size(); ++pi) {
                const ch3::Ch3PlateDef& p = rd.plates[pi];
                if (p.lockId <= 0 || p.trap) continue;
                if (rd.id == ch3::R_1D && p.lockId == ch3::LB_PAIR_7) {
                    std::string label = fmtStr("1D:plate[%d](7+8)", (int)pi);
                    openers[ch3::LB_PAIR_7].push_back(label);
                    openers[ch3::LB_PAIR_8].push_back(label);
                } else if (rd.id == ch3::R_1D && p.lockId == ch3::LB_PAIR_9) {
                    std::string label = fmtStr("1D:plate[%d](9+10)", (int)pi);
                    openers[ch3::LB_PAIR_9].push_back(label);
                    openers[ch3::LB_PAIR_10].push_back(label);
                } else {
                    openers[p.lockId].push_back(fmtStr("%s:plate[%d](%d)", rd.code, (int)pi, p.lockId));
                }
            }
        }
        // Small keys -> cover small-key door pairs if enough key sources exist.
        std::set<int> smallKeyPairs;
        for (std::map<int, std::vector<DoorLoc> >::const_iterator it = byPair.begin(); it != byPair.end(); ++it) {
            for (size_t k = 0; k < it->second.size(); ++k) {
                const ch3::Ch3RoomDef& rd = m.rooms[it->second[k].roomIdx];
                if (rd.doors[it->second[k].doorIdx].lock == ch3::DL_SMALL_KEY) smallKeyPairs.insert(it->first);
            }
        }
        int sources = keyPotCount + keyBearerCount;
        if (!smallKeyPairs.empty() && sources >= (int)smallKeyPairs.size()) {
            for (std::set<int>::const_iterator it = smallKeyPairs.begin(); it != smallKeyPairs.end(); ++it) {
                if (keyPotCount > 0) openers[*it].push_back("1M:keypot");
                if (keyBearerCount > 0) openers[*it].push_back("1O:keybearer");
            }
        } else if (!smallKeyPairs.empty() && sources < (int)smallKeyPairs.size()) {
            R.check(false, fmtStr("key economy: %d key sources cannot cover %d small-key door pairs", sources, (int)smallKeyPairs.size()));
        }
        // Big Key source -> big-key door pairs.
        int bigKeySources = 0;
        std::string bigKeyRoomCode;
        for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
            const ch3::Ch3RoomDef& rd = m.rooms[ri];
            if (rd.chest.present && rd.chest.kind == ch3::CHEST_BIGKEY) { ++bigKeySources; bigKeyRoomCode = rd.code; }
        }
        std::set<int> bigKeyPairs;
        for (std::map<int, std::vector<DoorLoc> >::const_iterator it = byPair.begin(); it != byPair.end(); ++it) {
            for (size_t k = 0; k < it->second.size(); ++k) {
                const ch3::Ch3RoomDef& rd = m.rooms[it->second[k].roomIdx];
                if (rd.doors[it->second[k].doorIdx].lock == ch3::DL_BIG_KEY) bigKeyPairs.insert(it->first);
            }
        }
        if (bigKeySources >= (int)bigKeyPairs.size()) {
            for (std::set<int>::const_iterator it = bigKeyPairs.begin(); it != bigKeyPairs.end(); ++it)
                openers[*it].push_back((bigKeyRoomCode.empty() ? std::string("1N") : bigKeyRoomCode) + ":bigkey");
        }
        // Clear locks -> openers, gated by Cannon when Red Eyegores are present.
        int cannonSources = 0;
        for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
            const ch3::Ch3RoomDef& rd = m.rooms[ri];
            if (rd.chest.present && rd.chest.kind == ch3::CHEST_CANNON) ++cannonSources;
        }
        for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
            const ch3::Ch3RoomDef& rd = m.rooms[ri];
            if (rd.clearLock == 0) continue;
            bool reqCannon = hasRedEyegore(rd);
            if (countNonBubbleEnemies(rd) == 0) {
                R.check(false, fmtStr("openers: %s clearLock=%d but no non-bubble enemies to clear", rd.code, rd.clearLock));
                continue;
            }
            if (reqCannon && cannonSources == 0) {
                R.check(false, fmtStr("openers: %s clearLock=%d requires Prism Cannon (Red Eyegore) but no CHEST_CANNON source exists",
                                      rd.code, rd.clearLock));
                continue;
            }
            openers[rd.clearLock].push_back(fmtStr("%s:clear(%d)", rd.code, rd.clearLock));
        }

        // General coverage: every sealed/key pair must be covered; no opener on an unlocked pair.
        out.lockedPairs = 0;
        out.coveredLockedPairs = 0;
        for (std::map<int, std::vector<DoorLoc> >::const_iterator it = byPair.begin(); it != byPair.end(); ++it) {
            const int p = it->first;
            bool locked = false;
            for (size_t k = 0; k < it->second.size(); ++k) {
                const ch3::Ch3RoomDef& rd = m.rooms[it->second[k].roomIdx];
                if (isLockedDoor(rd.doors[it->second[k].doorIdx])) locked = true;
            }
            std::map<int, std::vector<std::string> >::const_iterator oi = openers.find(p);
            bool hasOpener = (oi != openers.end() && !oi->second.empty());
            if (locked) {
                ++out.lockedPairs;
                if (hasOpener) ++out.coveredLockedPairs;
                else {
                    std::string rooms;
                    for (size_t k = 0; k < it->second.size(); ++k) {
                        if (!rooms.empty()) rooms += "/";
                        rooms += m.rooms[it->second[k].roomIdx].code;
                    }
                    R.check(false, fmtStr("opener coverage: pair %d (%s) has sealed/key doors but no opener", p, rooms.c_str()));
                }
            } else if (hasOpener) {
                R.check(false, fmtStr("opener coverage: pair %d has an opener but no sealed/key door", p));
            }
        }

        // Provenance checks (the documented source map).
        struct Prov { int pair; const char* tokens[3]; };
        const Prov prov[] = {
            { (int)ch3::LB_PAIR_1,  { "1A:mirror", 0, 0 } },
            { (int)ch3::LB_PAIR_2,  { "1B:crystals", 0, 0 } },
            { (int)ch3::LB_PAIR_5,  { "1M:keypot", "1O:keybearer", 0 } },
            { (int)ch3::LB_PAIR_7,  { "1D:plate", "(7+8)", 0 } },
            { (int)ch3::LB_PAIR_8,  { "1D:plate", "(7+8)", 0 } },
            { (int)ch3::LB_PAIR_9,  { "1D:plate", "(9+10)", 0 } },
            { (int)ch3::LB_PAIR_10, { "1D:plate", "(9+10)", 0 } },
            { (int)ch3::LB_PAIR_14, { "1F:plate", 0, 0 } },
            { (int)ch3::LB_PAIR_17, { "1N:bigkey", 0, 0 } },
            { (int)ch3::LB_PAIR_18, { "1J:clear", 0, 0 } },
            { (int)ch3::LB_PAIR_20, { "1L:plate", 0, 0 } },
            { (int)ch3::LB_PAIR_22, { "1M:keypot", "1O:keybearer", 0 } },
            { (int)ch3::LB_PAIR_23, { "2A:plate", 0, 0 } },
            { (int)ch3::LB_PAIR_24, { "2B:plate", 0, 0 } },
            { (int)ch3::LB_PAIR_25, { "2C:plate", 0, 0 } },
            { (int)ch3::LB_PAIR_26, { "2D:clear", 0, 0 } },
            { (int)ch3::LB_PAIR_27, { "2E:clear", 0, 0 } }
        };
        const int numProv = (int)(sizeof(prov) / sizeof(prov[0]));
        for (int i = 0; i < numProv; ++i) {
            std::map<int, std::vector<std::string> >::const_iterator oi = openers.find(prov[i].pair);
            bool all = (oi != openers.end() && !oi->second.empty());
            for (int t = 0; t < 3 && prov[i].tokens[t]; ++t) {
                bool found = false;
                if (oi != openers.end()) {
                    for (size_t k = 0; k < oi->second.size(); ++k)
                        if (oi->second[k].find(prov[i].tokens[t]) != std::string::npos) { found = true; break; }
                }
                if (!found) {
                    all = false;
                    R.check(false, fmtStr("opener coverage: pair %d expected source containing '%s'",
                                          prov[i].pair, prov[i].tokens[t]));
                }
            }
            if (all) R.check(true, "");
        }
        R.check(out.lockedPairs == out.coveredLockedPairs,
                fmtStr("opener coverage: %d/%d locked pairs covered", out.coveredLockedPairs, out.lockedPairs));

        // Notes for output.
        out.notes.push_back(fmtStr("pairs: %d used + pair19 reserved; %d doors; mutual target / opposite side / equal pos",
                                   out.usedPairs, out.totalDoors));
        out.notes.push_back(fmtStr("openers: %d/%d locked pairs covered (mirror 1, crystals 1, keys 2, plates 9, big key 1, clear 3); 1 one-way pair exempt (pair15)",
                                   out.coveredLockedPairs, out.lockedPairs));
        out.notes.push_back("sources: 1D plates 7+8 & 9+10; 1F->14; 1L->20; 2A->23; 2B->24; 2C->25; key pot 1M[3]; key bearer 1O Eyegore");
    }

    // ---- 1.14 doorPassable() semantics (what the state model relies on) ----
    {
        unsigned int all = allLockBits();
        ch3::Ch3RoomState rsDefault;
        for (int ri = 0; ri < (int)m.rooms.size(); ++ri) {
            const ch3::Ch3RoomDef& rd = m.rooms[ri];
            for (int di = 0; di < (int)rd.doors.size(); ++di) {
                const ch3::Ch3DoorDef& d = rd.doors[di];
                bool pass0 = ch3::doorPassable(rd.id, d, rsDefault, 0u);
                bool passAll = ch3::doorPassable(rd.id, d, rsDefault, all);
                if (rd.id == ch3::R_2F && d.pairId == ch3::LB_PAIR_27) {
                    R.check(!pass0 && !passAll, fmtStr("doorPassable: 2F pair27 must be blocked (got pass0=%d passAll=%d)", pass0, passAll));
                } else if (d.lock == ch3::DL_ONE_WAY) {
                    R.check(!pass0 && !passAll, fmtStr("doorPassable: %s pair %d ONE_WAY must not pass from this side", rd.code, d.pairId));
                } else if (d.lock == ch3::DL_OPEN) {
                    R.check(pass0 && passAll, fmtStr("doorPassable: %s pair %d OPEN must always pass (got pass0=%d passAll=%d)", rd.code, d.pairId, pass0, passAll));
                } else {
                    R.check(!pass0, fmtStr("doorPassable: %s pair %d %s must not pass with openLocks=0", rd.code, d.pairId, lockName(d.lock)));
                    R.check(passAll, fmtStr("doorPassable: %s pair %d %s must pass when its lock bit is set", rd.code, d.pairId, lockName(d.lock)));
                }
            }
        }
        const ch3::Ch3RoomDef* r1j = roomById(m, ch3::R_1J);
        if (r1j) {
            const ch3::Ch3DoorDef* d16 = findDoorByPair(*r1j, ch3::LB_PAIR_16);
            const ch3::Ch3DoorDef* d18 = findDoorByPair(*r1j, ch3::LB_PAIR_18);
            R.check(d16 != nullptr, "doorPassable: 1J pair16 door missing");
            R.check(d18 != nullptr, "doorPassable: 1J pair18 door missing");
            if (d16) {
                ch3::Ch3RoomState rs; rs.ambushStarted = true; rs.cleared = false;
                R.check(!ch3::doorPassable(ch3::R_1J, *d16, rs, all),
                        "doorPassable: 1J pair16 must stay sealed during ambush even with all locks open");
                rs.cleared = true;
                R.check(ch3::doorPassable(ch3::R_1J, *d16, rs, 0u),
                        "doorPassable: 1J pair16 must pass once ambush is cleared");
            }
            if (d18) {
                ch3::Ch3RoomState rs; rs.ambushStarted = true; rs.cleared = false;
                R.check(!ch3::doorPassable(ch3::R_1J, *d18, rs, 0u),
                        "doorPassable: 1J pair18 must be sealed before ambush clear");
                R.check(ch3::doorPassable(ch3::R_1J, *d18, rs, (1u << ch3::LB_PAIR_18)),
                        "doorPassable: 1J pair18 must open when lock bit 18 is set");
            }
        }
        // Keys never open a door inside doorPassable(): it only checks lock bits;
        // tryDoors() consumes keys/sets bits first. The state model mirrors that.
        const ch3::Ch3RoomDef* r1c = roomById(m, ch3::R_1C);
        if (r1c) {
            const ch3::Ch3DoorDef* d5 = findDoorByPair(*r1c, ch3::LB_PAIR_5);
            R.check(d5 && d5->lock == ch3::DL_SMALL_KEY && !ch3::doorPassable(ch3::R_1C, *d5, rsDefault, 0u),
                    "doorPassable: small-key pair5 needs its lock bit (keys are consumed by tryDoors)");
        }
    }

    return out;
}


// ===========================================================================
// 2. GEOMETRY REACHABILITY (2px grid BFS)
// ===========================================================================
// Grid: x = PLAY_L + 2*i (56..744 -> 345 cols), y = PLAY_T + 2*j (84..540 -> 229
// rows). Same standability predicate as Ch3GlassPalace::canStand(): PLAY box,
// player radius 9 vs solids+pits, 1B crystal20 (r20) always and crystal8 (r26)
// unless the puzzle is awakened + split (Ch3CrystalPuzzle semantics).
static const int kGridStep = 2;

struct Grid {
    int nx, ny;
    std::vector<unsigned char> ok;   // grid cell standable
    std::vector<int> mark;           // BFS stamp per cell
    int stamp;
    std::vector<int> q;              // BFS queue / reachable cells
    Grid() : nx(0), ny(0), stamp(0) {}
};

static bool standableAt(const ch3::Ch3RoomDef& rd, double x, double y,
                        const ch3::Ch3CrystalPuzzle* crystals, bool crystalsActive) {
    if (x < ch3::PLAY_L || x > ch3::PLAY_R || y < ch3::PLAY_T || y > ch3::PLAY_B) return false;
    for (size_t i = 0; i < rd.solids.size(); ++i)
        if (ch3::circleHitsRect(x, y, ch3::PLAYER_RADIUS, rd.solids[i])) return false;
    for (size_t i = 0; i < rd.pits.size(); ++i)
        if (ch3::circleHitsRect(x, y, ch3::PLAYER_RADIUS, rd.pits[i])) return false;
    if (crystalsActive && rd.id == ch3::R_1B && crystals) {
        if (crystals->crystal20Blocks(x, y, ch3::PLAYER_RADIUS)) return false;
        if (crystals->crystal8Blocks(x, y, ch3::PLAYER_RADIUS)) return false;
    }
    return true;
}

static void buildGrid(Grid& g, const ch3::Ch3RoomDef& rd,
                      const ch3::Ch3CrystalPuzzle* crystals, bool crystalsActive) {
    g.nx = (ch3::PLAY_R - ch3::PLAY_L) / kGridStep + 1;
    g.ny = (ch3::PLAY_B - ch3::PLAY_T) / kGridStep + 1;
    g.ok.assign((size_t)g.nx * (size_t)g.ny, 0);
    g.mark.assign((size_t)g.nx * (size_t)g.ny, 0);
    g.stamp = 0;
    g.q.clear();
    for (int iy = 0; iy < g.ny; ++iy) {
        double y = ch3::PLAY_T + iy * kGridStep;
        for (int ix = 0; ix < g.nx; ++ix) {
            double x = ch3::PLAY_L + ix * kGridStep;
            g.ok[(size_t)iy * g.nx + ix] = standableAt(rd, x, y, crystals, crystalsActive) ? 1 : 0;
        }
    }
}

static int gridIxForX(double x) {
    return (int)std::floor((x - ch3::PLAY_L) / (double)kGridStep + 0.5);
}
static int gridIyForY(double y) {
    return (int)std::floor((y - ch3::PLAY_T) / (double)kGridStep + 0.5);
}
static double gridX(int ix) { return ch3::PLAY_L + ix * kGridStep; }
static double gridY(int iy) { return ch3::PLAY_T + iy * kGridStep; }

// Snap a world position to the nearest standable grid cell (search radius 6
// cells = 12px; all real starts/door spawns snap within 2px). The caller first
// verifies the exact world position is standable.
static bool snapToGrid(const Grid& g, double wx, double wy, int& outIx, int& outIy) {
    int cx = gridIxForX(wx), cy = gridIyForY(wy);
    bool found = false;
    double best = 1e30;
    const int rad = 6;
    for (int dy = -rad; dy <= rad; ++dy) {
        int iy = cy + dy;
        if (iy < 0 || iy >= g.ny) continue;
        for (int dx = -rad; dx <= rad; ++dx) {
            int ix = cx + dx;
            if (ix < 0 || ix >= g.nx) continue;
            if (!g.ok[(size_t)iy * g.nx + ix]) continue;
            double x = gridX(ix), y = gridY(iy);
            double d2 = (x - wx) * (x - wx) + (y - wy) * (y - wy);
            if (d2 < best) { best = d2; found = true; outIx = ix; outIy = iy; }
        }
    }
    return found;
}

// 4-neighbour BFS from a grid cell; returns reachable count and fills g.q.
static int gridBfs(Grid& g, int sx, int sy) {
    if (sx < 0 || sx >= g.nx || sy < 0 || sy >= g.ny) return 0;
    if (g.stamp == 0x7fffffff) {
        std::fill(g.mark.begin(), g.mark.end(), 0);
        g.stamp = 0;
    }
    ++g.stamp;
    g.q.clear();
    int s = sy * g.nx + sx;
    if (!g.ok[s]) return 0;
    g.mark[s] = g.stamp;
    g.q.push_back(s);
    for (size_t h = 0; h < g.q.size(); ++h) {
        int c = g.q[h];
        int ix = c % g.nx, iy = c / g.nx;
        int nb;
        if (ix > 0) { nb = c - 1; if (g.ok[nb] && g.mark[nb] != g.stamp) { g.mark[nb] = g.stamp; g.q.push_back(nb); } }
        if (ix + 1 < g.nx) { nb = c + 1; if (g.ok[nb] && g.mark[nb] != g.stamp) { g.mark[nb] = g.stamp; g.q.push_back(nb); } }
        if (iy > 0) { nb = c - g.nx; if (g.ok[nb] && g.mark[nb] != g.stamp) { g.mark[nb] = g.stamp; g.q.push_back(nb); } }
        if (iy + 1 < g.ny) { nb = c + g.nx; if (g.ok[nb] && g.mark[nb] != g.stamp) { g.mark[nb] = g.stamp; g.q.push_back(nb); } }
    }
    return (int)g.q.size();
}

static void copyReachMask(const Grid& g, std::vector<unsigned char>& mask) {
    mask.assign((size_t)g.nx * (size_t)g.ny, 0);
    for (size_t i = 0; i < g.q.size(); ++i) mask[g.q[i]] = 1;
}
static void addReachToMask(const Grid& g, std::vector<unsigned char>& mask) {
    for (size_t i = 0; i < g.q.size(); ++i) mask[g.q[i]] = 1;
}

// Does the current BFS reach a point that triggers `d` (same band as tryDoors:
// ch3::doorTriggerHit(d, x, y, 14.0))? Scans only the small trigger band.
static bool reachableHitsDoor(const Grid& g, const ch3::Ch3DoorDef& d) {
    double xlo, xhi, ylo, yhi;
    const double halfW = 26.0, margin = 14.0;
    if (d.side == ch3::SIDE_N) {
        xlo = d.pos - halfW; xhi = d.pos + halfW; ylo = ch3::PLAY_T; yhi = ch3::PLAY_T + margin;
    } else if (d.side == ch3::SIDE_S) {
        xlo = d.pos - halfW; xhi = d.pos + halfW; ylo = ch3::PLAY_B - margin; yhi = ch3::PLAY_B;
    } else if (d.side == ch3::SIDE_W) {
        xlo = ch3::PLAY_L; xhi = ch3::PLAY_L + margin; ylo = d.pos - halfW; yhi = d.pos + halfW;
    } else {
        xlo = ch3::PLAY_R - margin; xhi = ch3::PLAY_R; ylo = d.pos - halfW; yhi = d.pos + halfW;
    }
    int ix0 = std::max(0, (int)std::floor((xlo - ch3::PLAY_L) / kGridStep));
    int ix1 = std::min(g.nx - 1, (int)std::ceil((xhi - ch3::PLAY_L) / kGridStep));
    int iy0 = std::max(0, (int)std::floor((ylo - ch3::PLAY_T) / kGridStep));
    int iy1 = std::min(g.ny - 1, (int)std::ceil((yhi - ch3::PLAY_T) / kGridStep));
    for (int iy = iy0; iy <= iy1; ++iy) {
        double y = gridY(iy);
        for (int ix = ix0; ix <= ix1; ++ix) {
            int idx = iy * g.nx + ix;
            if (g.mark[idx] != g.stamp) continue;
            double x = gridX(ix);
            if (ch3::doorTriggerHit(d, x, y, margin)) return true;
        }
    }
    return false;
}

static bool maskNear(const Grid& g, const std::vector<unsigned char>& mask,
                     double tx, double ty, double radius) {
    double r2 = radius * radius;
    int ix0 = std::max(0, gridIxForX(tx - radius));
    int ix1 = std::min(g.nx - 1, gridIxForX(tx + radius));
    int iy0 = std::max(0, gridIyForY(ty - radius));
    int iy1 = std::min(g.ny - 1, gridIyForY(ty + radius));
    for (int iy = iy0; iy <= iy1; ++iy) {
        double y = gridY(iy);
        for (int ix = ix0; ix <= ix1; ++ix) {
            if (!mask[(size_t)iy * g.nx + ix]) continue;
            double x = gridX(ix);
            double d2 = (x - tx) * (x - tx) + (y - ty) * (y - ty);
            if (d2 <= r2) return true;
        }
    }
    return false;
}

// ---- basic-shot simulation (for crystal20 / key & switch pots) -------------
// Mirrors fireBasic() + updatePlayerBullets() until hit/blocked: cardinal facing,
// muzzle +8px, speed BASIC_BULLET_SPEED, life BASIC_BULLET_LIFE, alternating
// jitter +-0.055 rad. Both jitter signs must hit the intended target.
static const double kShotJitter = 0.055;   // fireBasic(): (shotCounter%2==0) ? +0.055 : -0.055
static const double kShotMuzzle = 8.0;
enum ShotTargetKind { SHOT_POT = 0, SHOT_CRYSTAL20 = 1 };

static bool pointBlockedForBullet(const ch3::Ch3RoomDef& rd, double x, double y) {
    if (x < ch3::PLAY_L - 4.0 || x > ch3::PLAY_R + 4.0 || y < ch3::PLAY_T - 4.0 || y > ch3::PLAY_B + 4.0) return true;
    for (size_t i = 0; i < rd.solids.size(); ++i) if (rd.solids[i].contains(x, y)) return true;
    for (size_t i = 0; i < rd.pits.size(); ++i) if (rd.pits[i].contains(x, y)) return true;
    return false;
}

static bool simulateBasicShot(const ch3::Ch3RoomDef& rd, const ch3::Ch3CrystalPuzzle* crystals,
                              double px, double py, int facing, double jitter,
                              int targetKind, int targetIndex) {
    double dx = 0.0, dy = 0.0;
    if (facing == 0) dy = 1.0;
    else if (facing == 1) dy = -1.0;
    else if (facing == 2) dx = -1.0;
    else dx = 1.0;
    double base = std::atan2(dy, dx);
    double ang = base + jitter;
    double bx = px + std::cos(ang) * kShotMuzzle;
    double by = py + std::sin(ang) * kShotMuzzle;
    double vx = std::cos(ang) * ch3::BASIC_BULLET_SPEED;
    double vy = std::sin(ang) * ch3::BASIC_BULLET_SPEED;
    int life = ch3::BASIC_BULLET_LIFE;
    for (int step = 0; step < ch3::BASIC_BULLET_LIFE; ++step) {
        bx += vx; by += vy;
        --life;
        if (life <= 0 || bx < 0.0 || bx > ch3::SCREEN_W || by < 0.0 || by > ch3::SCREEN_H) break;
        if (pointBlockedForBullet(rd, bx, by)) break;
        bool consumed = false;
        for (size_t i = 0; i < rd.braziers.size(); ++i) {
            double ex = bx - rd.braziers[i].x, ey = by - rd.braziers[i].y;
            if (ex * ex + ey * ey < 20.0 * 20.0) { consumed = true; break; }
        }
        if (consumed) break;
        for (size_t i = 0; i < rd.pots.size(); ++i) {
            double ex = bx - rd.pots[i].x, ey = by - rd.pots[i].y;
            if (ex * ex + ey * ey < 17.0 * 17.0) {
                if (targetKind == SHOT_POT && (int)i == targetIndex) return true;
                consumed = true; break;
            }
        }
        if (consumed) break;
        if (rd.id == ch3::R_1B && crystals) {
            int which = crystals->bulletHitCrystal20(bx, by);
            if (which >= 0) {
                if (targetKind == SHOT_CRYSTAL20 && which == targetIndex) return true;
                break;
            }
            if (crystals->bulletHitCrystal8(bx, by)) break;
        }
    }
    return false;
}

// Search reachable cells within maxDist of (tx,ty) for a shooting spot/facing
// from which both jitter signs hit the target.
static bool findShootPoint(const Grid& g, const std::vector<unsigned char>& reachMask,
                           const ch3::Ch3RoomDef& rd, const ch3::Ch3CrystalPuzzle* crystals,
                           int targetKind, int targetIndex, double tx, double ty, double maxDist) {
    double max2 = maxDist * maxDist;
    int ix0 = std::max(0, gridIxForX(tx - maxDist));
    int ix1 = std::min(g.nx - 1, gridIxForX(tx + maxDist));
    int iy0 = std::max(0, gridIyForY(ty - maxDist));
    int iy1 = std::min(g.ny - 1, gridIyForY(ty + maxDist));
    for (int iy = iy0; iy <= iy1; ++iy) {
        double y = gridY(iy);
        for (int ix = ix0; ix <= ix1; ++ix) {
            if (!reachMask[(size_t)iy * g.nx + ix]) continue;
            double x = gridX(ix);
            double ddx = tx - x, ddy = ty - y;
            if (ddx * ddx + ddy * ddy > max2) continue;
            for (int f = 0; f < 4; ++f) {
                double fdx = (f == 3) ? 1.0 : ((f == 2) ? -1.0 : 0.0);
                double fdy = (f == 0) ? 1.0 : ((f == 1) ? -1.0 : 0.0);
                if (ddx * fdx + ddy * fdy <= 0.0) continue;   // target must be in front
                if (simulateBasicShot(rd, crystals, x, y, f, +kShotJitter, targetKind, targetIndex) &&
                    simulateBasicShot(rd, crystals, x, y, f, -kShotJitter, targetKind, targetIndex))
                    return true;
            }
        }
    }
    return false;
}

struct GeometryReport {
    Report rep;
    std::vector<std::string> notes;
    int bfsRuns;
    int cells;
    GeometryReport() : bfsRuns(0), cells(0) {}
};

static GeometryReport runGeometryChecks(const Model& m) {
    GeometryReport out;
    Report& R = out.rep;

    // 1B dynamic crystal states (from ch3_crystal.h: crystal20 r20 always,
    // crystal8 r26 solid until heart.full + split).
    ch3::Ch3CrystalPuzzle pzBlocked;                 // heart.full=0 -> crystal8 solid
    ch3::Ch3CrystalPuzzle pzOpen = pzBlocked;
    pzOpen.heart.full = 1;
    pzOpen.heart.splitTarget = 1;
    pzOpen.heart.split = 1.0;                        // crystal8Solid() == false
    R.check(pzBlocked.crystal20Blocks(ch3::CRYSTAL20_X[0], ch3::CRYSTAL20_Y, ch3::PLAYER_RADIUS),
            "1B: crystal20[0] must block the player");
    R.check(pzBlocked.crystal20Blocks(ch3::CRYSTAL20_X[1], ch3::CRYSTAL20_Y, ch3::PLAYER_RADIUS),
            "1B: crystal20[1] must block the player");
    R.check(pzBlocked.crystal8Blocks(ch3::CRYSTAL8_X, ch3::CRYSTAL8_Y, ch3::PLAYER_RADIUS),
            "1B: blocked crystal8 must block the player");
    R.check(!pzOpen.crystal8Blocks(ch3::CRYSTAL8_X, ch3::CRYSTAL8_Y, ch3::PLAYER_RADIUS),
            "1B: open/split crystal8 must not block the player");

    int shootablePots = 0, c20Shots = 0;

    for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
        const ch3::Ch3RoomDef& rd = m.rooms[ri];
        const bool is1B = (rd.id == ch3::R_1B);

        Grid gBase;
        buildGrid(gBase, rd, nullptr, false);
        Grid gBlocked, gOpen;
        Grid* gGen = &gBase;
        const ch3::Ch3CrystalPuzzle* genPz = nullptr;
        bool genActive = false;
        if (is1B) {
            buildGrid(gBlocked, rd, &pzBlocked, true);
            buildGrid(gOpen, rd, &pzOpen, true);
            gGen = &gOpen;               // generic connectivity is checked in the solved state
            genPz = &pzOpen;
            genActive = true;
        }
        out.cells += gGen->nx * gGen->ny;

        // ---- start standable + BFS ----------------------------------------
        bool startExact = standableAt(rd, rd.startX, rd.startY, genPz, genActive);
        R.check(startExact, fmtStr("geometry: %s start (%.0f,%.0f) is not standable", rd.code, rd.startX, rd.startY));
        int startIx = -1, startIy = -1;
        bool startSnap = startExact && snapToGrid(*gGen, rd.startX, rd.startY, startIx, startIy);
        R.check(startSnap, fmtStr("geometry: %s start has no standable grid cell", rd.code));
        std::vector<unsigned char> startMask;
        bool startReach = false;
        if (startSnap) {
            int n = gridBfs(*gGen, startIx, startIy);
            ++out.bfsRuns;
            startReach = (n > 0);
            R.check(startReach, fmtStr("geometry: %s start BFS reached 0 cells", rd.code));
            copyReachMask(*gGen, startMask);
            for (size_t di = 0; di < rd.doors.size(); ++di) {
                R.check(reachableHitsDoor(*gGen, rd.doors[di]),
                        fmtStr("geometry: %s start cannot reach door trigger pair %d side %s",
                               rd.code, rd.doors[di].pairId, sideName(rd.doors[di].side)));
            }
        }

        // ---- every door spawn -> all doors + start; accumulate allSeen -----
        std::vector<unsigned char> allSeen((size_t)gGen->nx * (size_t)gGen->ny, 0);
        if (startSnap) addReachToMask(*gGen, allSeen);
        for (size_t di = 0; di < rd.doors.size(); ++di) {
            const ch3::Ch3DoorDef& d = rd.doors[di];
            double sx, sy;
            ch3::doorSpawnPos(d, sx, sy);
            bool spExact = standableAt(rd, sx, sy, genPz, genActive);
            R.check(spExact, fmtStr("geometry: %s spawn pair %d side %s (%.0f,%.0f) is not standable",
                                    rd.code, d.pairId, sideName(d.side), sx, sy));
            if (!spExact) continue;
            int gx = -1, gy = -1;
            bool spSnap = snapToGrid(*gGen, sx, sy, gx, gy);
            R.check(spSnap, fmtStr("geometry: %s spawn pair %d side %s has no standable grid cell",
                                   rd.code, d.pairId, sideName(d.side)));
            if (!spSnap) continue;
            int n = gridBfs(*gGen, gx, gy);
            ++out.bfsRuns;
            R.check(n > 0, fmtStr("geometry: %s BFS from spawn pair %d side %s reached 0 cells",
                                  rd.code, d.pairId, sideName(d.side)));
            addReachToMask(*gGen, allSeen);
            for (size_t d2 = 0; d2 < rd.doors.size(); ++d2) {
                R.check(reachableHitsDoor(*gGen, rd.doors[d2]),
                        fmtStr("geometry: %s from spawn pair %d side %s cannot reach door pair %d side %s",
                               rd.code, d.pairId, sideName(d.side),
                               rd.doors[d2].pairId, sideName(rd.doors[d2].side)));
            }
            if (startSnap) {
                bool canReachStart = (gGen->mark[startIy * gGen->nx + startIx] == gGen->stamp);
                R.check(canReachStart, fmtStr("geometry: %s from spawn pair %d side %s cannot reach start",
                                              rd.code, d.pairId, sideName(d.side)));
            }
        }

        // ---- interactables reachable from start or any door spawn ---------
        auto near = [&](double tx, double ty, double radius, const std::string& what) {
            R.check(maskNear(*gGen, allSeen, tx, ty, radius), fmtStr("geometry: %s %s at (%.0f,%.0f) unreachable within r%.0f",
                    rd.code, what.c_str(), tx, ty, radius));
        };
        for (size_t pi = 0; pi < rd.plates.size(); ++pi)
            near(rd.plates[pi].x, rd.plates[pi].y, 19.0, fmtStr("plate[%d]", (int)pi));
        if (rd.chest.present) near(rd.chest.x, rd.chest.y, 78.0, "chest");
        if (rd.floorShard) near(rd.floorShardX, rd.floorShardY, 26.0, "floor shard");
        if (rd.telepathy) {
            for (size_t i = 0; i < rd.props.size(); ++i)
                if (rd.props[i].type == ch3::PROP_TELEPATHY)
                    near(rd.props[i].x, rd.props[i].y, 26.0, "telepathy prop");
        }
        for (size_t pi = 0; pi < rd.pots.size(); ++pi) {
            if (rd.pots[pi].drop == 2) near(rd.pots[pi].x, rd.pots[pi].y, 26.0, fmtStr("key pot[%d] pickup", (int)pi));
        }
        for (size_t si = 0; si < rd.spawns.size(); ++si) {
            if (rd.spawns[si].keyBearer)
                near(rd.spawns[si].x, rd.spawns[si].y, 26.0, fmtStr("key-bearer spawn[%d] pickup", (int)si));
        }
        // Key/switch pots must be shootable from reachable ground (basic shot).
        for (size_t pi = 0; pi < rd.pots.size(); ++pi) {
            const ch3::Ch3PotDef& p = rd.pots[pi];
            if (!(p.drop == 2 || p.hidesSwitch >= 0)) continue;
            bool ok = findShootPoint(*gGen, allSeen, rd, is1B ? genPz : nullptr,
                                     SHOT_POT, (int)pi, p.x, p.y, 140.0);
            R.check(ok, fmtStr("geometry: %s pot[%d] (key/switch at %.0f,%.0f) has no clear basic shot from reachable ground",
                               rd.code, (int)pi, p.x, p.y));
            if (ok) ++shootablePots;
        }

        // ---- 1A specific: mirror interact r96 reachable, N door around mirror
        if (rd.id == ch3::R_1A && startSnap) {
            bool r96 = maskNear(*gGen, startMask, ch3::MIRROR_1A_X, ch3::MIRROR_1A_INTERACT_Y,
                                ch3::MIRROR_1A_INTERACT_RADIUS);
            R.check(r96, "1A: mirror interact point (400,380) r96 not reachable from start");
            const ch3::Ch3DoorDef* nd = nullptr;
            for (size_t di = 0; di < rd.doors.size(); ++di)
                if (rd.doors[di].side == ch3::SIDE_N) nd = &rd.doors[di];
            R.check(nd != nullptr, "1A: N door missing");
            if (nd) {
                // Re-run start BFS so gGen->stamp is the start reachable set.
                gridBfs(*gGen, startIx, startIy);
                ++out.bfsRuns;
                R.check(reachableHitsDoor(*gGen, *nd), "1A: N door not reachable from start around the mirror");
            }
            out.notes.push_back("1A: mirror interact r96 reachable; N door reachable from start around the mirror");
        }

        // ---- 1B specific: crystal8 gate (blocked vs open), R2, C20 shots ----
        if (is1B) {
            const ch3::Ch3DoorDef* sDoor = nullptr;
            const ch3::Ch3DoorDef* nDoor = nullptr;
            for (size_t di = 0; di < rd.doors.size(); ++di) {
                if (rd.doors[di].side == ch3::SIDE_S) sDoor = &rd.doors[di];
                if (rd.doors[di].side == ch3::SIDE_N) nDoor = &rd.doors[di];
            }
            R.check(sDoor != nullptr, "1B: S door missing");
            R.check(nDoor != nullptr, "1B: N door missing");

            // --- blocked state (crystal8 solid) ---
            if (sDoor) {
                double sx, sy;
                ch3::doorSpawnPos(*sDoor, sx, sy);
                bool spOk = standableAt(rd, sx, sy, &pzBlocked, true);
                R.check(spOk, fmtStr("1B blocked: S spawn (%.0f,%.0f) not standable", sx, sy));
                int gx = -1, gy = -1;
                if (spOk && snapToGrid(gBlocked, sx, sy, gx, gy)) {
                    int n = gridBfs(gBlocked, gx, gy);
                    ++out.bfsRuns;
                    R.check(n > 0, "1B blocked: S-spawn BFS reached 0 cells");
                    std::vector<unsigned char> mask;
                    copyReachMask(gBlocked, mask);
                    bool canS = reachableHitsDoor(gBlocked, *sDoor);
                    bool canN = nDoor ? reachableHitsDoor(gBlocked, *nDoor) : false;
                    R.check(canS, "1B blocked: S spawn cannot reach S door");
                    R.check(!canN, "1B blocked: S spawn must NOT reach N door while crystal8 blocks the bridge");
                    bool northHalf = false;
                    for (int iy = 0; iy < gBlocked.ny; ++iy)
                        for (int ix = 0; ix < gBlocked.nx; ++ix)
                            if (mask[(size_t)iy * gBlocked.nx + ix] && gridY(iy) < ch3::CRYSTAL8_Y - 20.0) northHalf = true;
                    R.check(!northHalf, "1B blocked: S spawn must not reach the north half (y < CRYSTAL8_Y-20)");
                    R.check(maskNear(gBlocked, mask, ch3::CRYSTAL8_X, ch3::CRYSTAL8_Y, ch3::CRYSTAL_RANGE2),
                            "1B blocked: S spawn cannot approach R2 (crystal8 RANGE2) to trigger split");
                    for (int ci = 0; ci < ch3::CRYSTAL20_COUNT; ++ci) {
                        double cx = ch3::CRYSTAL20_X[ci], cy = ch3::CRYSTAL20_Y;
                        double nearR = ch3::CRYSTAL20_SOLID_RADIUS + ch3::PLAYER_RADIUS + 4.0;
                        R.check(maskNear(gBlocked, mask, cx, cy, nearR),
                                fmtStr("1B blocked: S spawn cannot stand near crystal20[%d]", ci));
                        bool shot = findShootPoint(gBlocked, mask, rd, &pzBlocked,
                                                   SHOT_CRYSTAL20, ci, cx, cy, 140.0);
                        R.check(shot, fmtStr("1B blocked: crystal20[%d] has no clear direct basic shot from the south side", ci));
                        if (shot) ++c20Shots;
                    }
                    out.notes.push_back(fmtStr("1B blocked: S->Sdoor=%s S->Ndoor=%s S->northHalf=%s S->R2=%s",
                                               canS ? "yes" : "no", canN ? "yes" : "no",
                                               northHalf ? "yes" : "no",
                                               maskNear(gBlocked, mask, ch3::CRYSTAL8_X, ch3::CRYSTAL8_Y, ch3::CRYSTAL_RANGE2) ? "yes" : "no"));
                } else if (spOk) {
                    R.check(false, "1B blocked: S spawn has no standable grid cell");
                }
            }
            if (nDoor) {
                double nx, ny;
                ch3::doorSpawnPos(*nDoor, nx, ny);
                bool spOk = standableAt(rd, nx, ny, &pzBlocked, true);
                R.check(spOk, fmtStr("1B blocked: N spawn (%.0f,%.0f) not standable", nx, ny));
                int gx = -1, gy = -1;
                if (spOk && snapToGrid(gBlocked, nx, ny, gx, gy)) {
                    int n = gridBfs(gBlocked, gx, gy);
                    ++out.bfsRuns;
                    R.check(n > 0, "1B blocked: N-spawn BFS reached 0 cells");
                    std::vector<unsigned char> mask;
                    copyReachMask(gBlocked, mask);
                    bool canN = reachableHitsDoor(gBlocked, *nDoor);
                    bool canS = sDoor ? reachableHitsDoor(gBlocked, *sDoor) : false;
                    R.check(canN, "1B blocked: N spawn cannot reach N door");
                    R.check(!canS, "1B blocked: N spawn must not reach S door while crystal8 blocks the bridge");
                    R.check(maskNear(gBlocked, mask, ch3::CRYSTAL8_X, ch3::CRYSTAL8_Y, ch3::CRYSTAL_RANGE2),
                            "1B blocked: N spawn cannot approach R2 to trigger split");
                } else if (spOk) {
                    R.check(false, "1B blocked: N spawn has no standable grid cell");
                }
            }
            // --- open state (crystal8 split): both sides interconnect ------
            if (sDoor) {
                double sx, sy;
                ch3::doorSpawnPos(*sDoor, sx, sy);
                int gx = -1, gy = -1;
                if (snapToGrid(gOpen, sx, sy, gx, gy)) {
                    int n = gridBfs(gOpen, gx, gy);
                    ++out.bfsRuns;
                    R.check(n > 0, "1B open: S-spawn BFS reached 0 cells");
                    R.check(reachableHitsDoor(gOpen, *sDoor), "1B open: S spawn cannot reach S door");
                    if (nDoor) R.check(reachableHitsDoor(gOpen, *nDoor), "1B open: S spawn cannot reach N door");
                    std::vector<unsigned char> mask;
                    copyReachMask(gOpen, mask);
                    R.check(maskNear(gOpen, mask, ch3::CRYSTAL8_X, ch3::CRYSTAL8_Y, ch3::CRYSTAL_RANGE2),
                            "1B open: S spawn cannot approach R2");
                }
            }
            if (nDoor) {
                double nx, ny;
                ch3::doorSpawnPos(*nDoor, nx, ny);
                int gx = -1, gy = -1;
                if (snapToGrid(gOpen, nx, ny, gx, gy)) {
                    int n = gridBfs(gOpen, gx, gy);
                    ++out.bfsRuns;
                    R.check(n > 0, "1B open: N-spawn BFS reached 0 cells");
                    R.check(reachableHitsDoor(gOpen, *nDoor), "1B open: N spawn cannot reach N door");
                    if (sDoor) R.check(reachableHitsDoor(gOpen, *sDoor), "1B open: N spawn cannot reach S door");
                    if (startSnap) {
                        R.check(gOpen.mark[startIy * gOpen.nx + startIx] == gOpen.stamp,
                                "1B open: N spawn cannot reach start");
                    }
                    out.notes.push_back("1B open: S<->N doors both reachable; R2 approachable both sides");
                }
            }
            out.notes.push_back(fmtStr("1B: crystal20 direct shots %d/%d", c20Shots, ch3::CRYSTAL20_COUNT));
        }
    }

    out.notes.push_back(fmtStr("interactables: all plates / chests / shards / pickups reachable; key+switch pots shootable (%d)", shootablePots));
    out.notes.push_back(fmtStr("grid: %dpx; %dx%d; BFS runs=%d", kGridStep,
                               (ch3::PLAY_R - ch3::PLAY_L) / kGridStep + 1,
                               (ch3::PLAY_B - ch3::PLAY_T) / kGridStep + 1,
                               out.bfsRuns));
    return out;
}

// ===========================================================================
// 3. STATE-SPACE SEARCH (lock graph / softlock / key-economy gate)
// ===========================================================================
// State = (room, smallKeys, bigKey, hasCannon, openLocks, got1M, got1O,
//          cleared1D, cleared1N, dropped1N, opened1D, opened1N, cleared1J).
// Transitions are generated from roomDefs() + ModelInfo; door passability uses
// the real ch3::doorPassable() / ambushSealsDoor() semantics, while small-key
// consumption / Big-Key non-consumption mirror tryDoors(). Room events are
// derived from the data (pots, plates, spawns, chests, clearLock, 1A mirror /
// 1B crystal props), not hardcoded door tables.
struct State {
    int room;
    unsigned char keys, big, cannon;
    uint32_t locks;
    unsigned char got1M, got1O, cleared1D, cleared1N, dropped1N, opened1D, opened1N, cleared1J;
    State()
        : room(0), keys(0), big(0), cannon(0), locks(0),
          got1M(0), got1O(0), cleared1D(0), cleared1N(0), dropped1N(0),
          opened1D(0), opened1N(0), cleared1J(0) {}
};

static uint64_t packState(const State& s) {
    uint64_t k = (uint64_t)(s.room & 31);
    k |= (uint64_t)(s.keys & 3) << 5;
    k |= (uint64_t)(s.big & 1) << 7;
    k |= (uint64_t)(s.cannon & 1) << 8;
    k |= (uint64_t)(s.locks & 0x0fffffffu) << 9;
    k |= (uint64_t)(s.got1M & 1) << 37;
    k |= (uint64_t)(s.got1O & 1) << 38;
    k |= (uint64_t)(s.cleared1D & 1) << 39;
    k |= (uint64_t)(s.cleared1N & 1) << 40;
    k |= (uint64_t)(s.dropped1N & 1) << 41;
    k |= (uint64_t)(s.opened1D & 1) << 42;
    k |= (uint64_t)(s.opened1N & 1) << 43;
    k |= (uint64_t)(s.cleared1J & 1) << 44;
    return k;
}

struct PlateAction {
    int roomId;
    int plateIndex;
    int openPairs[2];
    int openCount;
    bool requiresCannon;
};
struct ClearAction {
    int roomId;
    int clearLock;
    bool requiresCannon;
    bool hasEnemies;
    bool is1J;
};
struct ModelInfo {
    int room1A, room1B, room1D, room1F, room1J, room1L, room1M, room1N, room1O;
    int room2A, room2B, room2C, room2D, room2E, room2F;
    bool mirrorEvent1A; int mirrorPair1A;
    bool crystalEvent1B; int crystalPair1B;
    bool hasKeyPot1M;
    bool hasKeyBearer1O; bool keyBearerRedOnly;
    bool skulls1D; bool chestCannon1D; bool d1BasicKillable;
    bool dropTile1N; bool chestBigKey1N; bool n1HasEnemies; bool n1BasicKillable;
    int keySources; int bigKeySources; int cannonSources;
    int smallKeyDoorPairs;
    std::vector<PlateAction> plates;
    std::vector<ClearAction> clears;
    ModelInfo()
        : room1A(-1), room1B(-1), room1D(-1), room1F(-1), room1J(-1), room1L(-1), room1M(-1), room1N(-1), room1O(-1),
          room2A(-1), room2B(-1), room2C(-1), room2D(-1), room2E(-1), room2F(-1),
          mirrorEvent1A(false), mirrorPair1A(-1), crystalEvent1B(false), crystalPair1B(-1),
          hasKeyPot1M(false), hasKeyBearer1O(false), keyBearerRedOnly(false),
          skulls1D(false), chestCannon1D(false), d1BasicKillable(false),
          dropTile1N(false), chestBigKey1N(false), n1HasEnemies(false), n1BasicKillable(false),
          keySources(0), bigKeySources(0), cannonSources(0), smallKeyDoorPairs(0) {}
};

static int roomIdByCode(const Model& m, const char* code) {
    const ch3::Ch3RoomDef* r = roomByCode(m, code);
    return r ? r->id : -1;
}

static ModelInfo buildModelInfo(const Model& m) {
    ModelInfo info;
    info.room1A = roomIdByCode(m, "1A");
    info.room1B = roomIdByCode(m, "1B");
    info.room1D = roomIdByCode(m, "1D");
    info.room1F = roomIdByCode(m, "1F");
    info.room1J = roomIdByCode(m, "1J");
    info.room1L = roomIdByCode(m, "1L");
    info.room1M = roomIdByCode(m, "1M");
    info.room1N = roomIdByCode(m, "1N");
    info.room1O = roomIdByCode(m, "1O");
    info.room2A = roomIdByCode(m, "2A");
    info.room2B = roomIdByCode(m, "2B");
    info.room2C = roomIdByCode(m, "2C");
    info.room2D = roomIdByCode(m, "2D");
    info.room2E = roomIdByCode(m, "2E");
    info.room2F = roomIdByCode(m, "2F");

    // 1A mirror -> its sealed door pair
    if (const ch3::Ch3RoomDef* r = roomById(m, info.room1A)) {
        info.mirrorEvent1A = hasPropType(*r, ch3::PROP_MIRROR_EVENT);
        int cnt = 0, pair = -1;
        for (size_t i = 0; i < r->doors.size(); ++i)
            if (r->doors[i].lock == ch3::DL_SEALED) { ++cnt; pair = r->doors[i].pairId; }
        info.mirrorPair1A = (cnt == 1) ? pair : -1;
    }
    // 1B crystals -> its sealed N door pair
    if (const ch3::Ch3RoomDef* r = roomById(m, info.room1B)) {
        info.crystalEvent1B = countPropType(*r, ch3::PROP_CRYSTAL20) == 2 && countPropType(*r, ch3::PROP_CRYSTAL8) == 1;
        int cnt = 0, pair = -1;
        for (size_t i = 0; i < r->doors.size(); ++i)
            if (r->doors[i].side == ch3::SIDE_N && r->doors[i].lock == ch3::DL_SEALED) { ++cnt; pair = r->doors[i].pairId; }
        info.crystalPair1B = (cnt == 1) ? pair : -1;
    }
    // 1M key pot + 1O key bearer
    if (const ch3::Ch3RoomDef* r = roomById(m, info.room1M)) {
        for (size_t i = 0; i < r->pots.size(); ++i)
            if (r->pots[i].drop == 2) info.hasKeyPot1M = true;
    }
    if (const ch3::Ch3RoomDef* r = roomById(m, info.room1O)) {
        int cnt = 0, red = 0;
        for (size_t i = 0; i < r->spawns.size(); ++i) {
            if (!r->spawns[i].keyBearer) continue;
            ++cnt;
            if (r->spawns[i].type == ch3::EN_RED_EYEGORE) ++red;
        }
        info.hasKeyBearer1O = (cnt > 0);
        info.keyBearerRedOnly = (cnt > 0 && red == cnt);
    }
    // 1D / 1N chests + ambush / drop tile
    if (const ch3::Ch3RoomDef* r = roomById(m, info.room1D)) {
        info.chestCannon1D = (r->chest.present != 0 && r->chest.kind == ch3::CHEST_CANNON);
        for (size_t i = 0; i < r->spawns.size(); ++i)
            if (r->spawns[i].group == 2) info.skulls1D = true;
        info.d1BasicKillable = hasBasicKillableEnemy(*r);
    }
    if (const ch3::Ch3RoomDef* r = roomById(m, info.room1N)) {
        info.chestBigKey1N = (r->chest.present != 0 && r->chest.kind == ch3::CHEST_BIGKEY);
        // updateExplore() checks (rs.plates & 1u): plate[0] must be the drop tile.
        info.dropTile1N = (!r->plates.empty() && r->plates[0].correct == 1 && !r->plates[0].trap && r->plates[0].lockId == 0);
        info.n1HasEnemies = (countNonBubbleEnemies(*r) > 0);
        info.n1BasicKillable = hasBasicKillableEnemy(*r);
    }
    // Chest-derived sources
    for (size_t i = 0; i < m.rooms.size(); ++i) {
        const ch3::Ch3RoomDef& r = m.rooms[i];
        if (r.chest.present && r.chest.kind == ch3::CHEST_CANNON) ++info.cannonSources;
        if (r.chest.present && r.chest.kind == ch3::CHEST_BIGKEY) ++info.bigKeySources;
    }
    info.keySources = (info.hasKeyPot1M ? 1 : 0) + (info.hasKeyBearer1O ? 1 : 0);

    // Plate actions (plates with lockId>0, non-trap)
    for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
        const ch3::Ch3RoomDef& rd = m.rooms[ri];
        for (size_t pi = 0; pi < rd.plates.size(); ++pi) {
            const ch3::Ch3PlateDef& p = rd.plates[pi];
            if (p.lockId <= 0 || p.trap) continue;
            PlateAction pa;
            pa.roomId = rd.id;
            pa.plateIndex = (int)pi;
            pa.openCount = 0;
            if (rd.id == ch3::R_1D && p.lockId == ch3::LB_PAIR_7) {
                pa.openPairs[0] = ch3::LB_PAIR_7; pa.openPairs[1] = ch3::LB_PAIR_8; pa.openCount = 2;
            } else if (rd.id == ch3::R_1D && p.lockId == ch3::LB_PAIR_9) {
                pa.openPairs[0] = ch3::LB_PAIR_9; pa.openPairs[1] = ch3::LB_PAIR_10; pa.openCount = 2;
            } else {
                pa.openPairs[0] = p.lockId; pa.openCount = 1;
            }
            // 2B/2C plates are blocked by enemies within 30px; a Red Eyegore guard
            // needs the Prism Cannon (basic bullets are immune). Regular Eyegores
            // are basic-killable / can be lured off, so no Cannon is required.
            pa.requiresCannon = false;
            if (rd.id == ch3::R_2B || rd.id == ch3::R_2C) {
                for (size_t si = 0; si < rd.spawns.size(); ++si) {
                    const ch3::Ch3EnemySpawnDef& e = rd.spawns[si];
                    if (e.type != ch3::EN_RED_EYEGORE) continue;
                    double dx = e.x - p.x, dy = e.y - p.y;
                    if (dx * dx + dy * dy < 30.0 * 30.0) pa.requiresCannon = true;
                }
            }
            info.plates.push_back(pa);
        }
    }
    // Clear-lock rooms (1J, 2D, 2E): data-derived enemies + Red-Eyegore gate.
    for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
        const ch3::Ch3RoomDef& rd = m.rooms[ri];
        if (rd.clearLock == 0) continue;
        ClearAction ca;
        ca.roomId = rd.id;
        ca.clearLock = rd.clearLock;
        ca.hasEnemies = (countNonBubbleEnemies(rd) > 0);
        ca.requiresCannon = hasRedEyegore(rd);
        ca.is1J = (rd.id == ch3::R_1J);
        info.clears.push_back(ca);
    }
    // Small-key door pair count (for reporting).
    {
        std::set<int> pairs;
        for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
            const ch3::Ch3RoomDef& rd = m.rooms[ri];
            for (size_t di = 0; di < rd.doors.size(); ++di)
                if (rd.doors[di].lock == ch3::DL_SMALL_KEY) pairs.insert(rd.doors[di].pairId);
        }
        info.smallKeyDoorPairs = (int)pairs.size();
    }
    return info;
}

static void genTransitions(const Model& m, const ModelInfo& info, const State& s, std::vector<State>& out) {
    out.clear();
    if (s.room < 0 || s.room >= (int)m.rooms.size()) return;
    const ch3::Ch3RoomDef& rd = m.rooms[s.room];

    // ---- room events -----------------------------------------------------
    if (s.room == info.room1A && info.mirrorEvent1A && info.mirrorPair1A > 0) {
        uint32_t bit = (1u << info.mirrorPair1A);
        if (!(s.locks & bit)) { State t = s; t.locks |= bit; out.push_back(t); }
    }
    if (s.room == info.room1B && info.crystalEvent1B && info.crystalPair1B > 0) {
        uint32_t bit = (1u << info.crystalPair1B);
        if (!(s.locks & bit)) { State t = s; t.locks |= bit; out.push_back(t); }
    }
    for (size_t i = 0; i < info.plates.size(); ++i) {
        const PlateAction& pa = info.plates[i];
        if (pa.roomId != s.room) continue;
        if (pa.requiresCannon && !s.cannon) continue;
        uint32_t need = 0;
        for (int k = 0; k < pa.openCount; ++k) need |= (1u << pa.openPairs[k]);
        if ((s.locks & need) == need) continue;
        State t = s; t.locks |= need; out.push_back(t);
    }
    if (s.room == info.room1D) {
        if (s.big && !s.cleared1D && (info.d1BasicKillable || s.cannon)) {
            State t = s; t.cleared1D = 1; out.push_back(t);
        }
        if (s.big && s.cleared1D && !s.opened1D && info.chestCannon1D) {
            State t = s; t.opened1D = 1; t.cannon = 1; out.push_back(t);
        }
    }
    if (s.room == info.room1M && info.hasKeyPot1M && !s.got1M) {
        State t = s; t.got1M = 1; t.keys = (unsigned char)(t.keys + 1); out.push_back(t);
    }
    if (s.room == info.room1N) {
        if (!s.cleared1N && info.n1HasEnemies && (info.n1BasicKillable || s.cannon)) {
            State t = s; t.cleared1N = 1; out.push_back(t);
        }
        if (s.cleared1N && !s.dropped1N && info.dropTile1N) {
            State t = s; t.dropped1N = 1; out.push_back(t);
        }
        if (s.cleared1N && s.dropped1N && !s.opened1N && info.chestBigKey1N) {
            State t = s; t.opened1N = 1; t.big = 1; out.push_back(t);
        }
    }
    if (s.room == info.room1O && info.hasKeyBearer1O && !s.got1O && (!info.keyBearerRedOnly || s.cannon)) {
        State t = s; t.got1O = 1; t.keys = (unsigned char)(t.keys + 1); out.push_back(t);
    }
    for (size_t i = 0; i < info.clears.size(); ++i) {
        const ClearAction& ca = info.clears[i];
        if (ca.roomId != s.room) continue;
        if (!ca.hasEnemies) continue;
        if (ca.requiresCannon && !s.cannon) continue;
        if (ca.is1J) {
            if (!s.cleared1J) {
                State t = s; t.cleared1J = 1;
                if (ca.clearLock > 0) t.locks |= (1u << ca.clearLock);
                out.push_back(t);
            }
        } else if (ca.clearLock > 0) {
            uint32_t bit = (1u << ca.clearLock);
            if (!(s.locks & bit)) { State t = s; t.locks |= bit; out.push_back(t); }
        }
    }

    // ---- door moves (real doorPassable() + tryDoors() unlock semantics) ----
    ch3::Ch3RoomState rs;
    rs.ambushStarted = (s.room == info.room1J);
    rs.cleared = (s.cleared1J != 0);
    for (size_t di = 0; di < rd.doors.size(); ++di) {
        const ch3::Ch3DoorDef& d = rd.doors[di];
        if (d.targetRoom < 0 || d.targetRoom >= (int)m.rooms.size()) continue;
        bool pass = ch3::doorPassable(s.room, d, rs, s.locks);
        State t = s;
        t.room = d.targetRoom;
        if (pass) { out.push_back(t); continue; }
        // Not passable: tryDoors() can only unlock a key door; hard seals stay sealed.
        if (s.room == info.room2F && d.pairId == ch3::LB_PAIR_27) continue;
        if (ch3::ambushSealsDoor(s.room, d.pairId, rs)) continue;
        if (d.lock == ch3::DL_ONE_WAY) continue;
        if (d.lock == ch3::DL_SMALL_KEY && !(s.locks & (1u << d.pairId)) && s.keys > 0) {
            t.keys = (unsigned char)(s.keys - 1);
            t.locks = s.locks | (1u << d.pairId);
            out.push_back(t);
        } else if (d.lock == ch3::DL_BIG_KEY && !(s.locks & (1u << d.pairId)) && s.big) {
            t.locks = s.locks | (1u << d.pairId);
            out.push_back(t);
        }
    }
}

struct StateStats {
    int states, goals, goalCannon, deadEnds;
    int keyWasteStates, bothSourcesStranded;
    int roomsReachable, maxKeys, shortestGoal;
    int totalKeySources, smallKeyDoorPairs;
    bool allGoalsCannon;
    int noCannon2A, noCannon2D, noCannon2E, noCannon2F;
    int mirrorPair, crystalPair;
    std::vector<int> roomVisited;
    std::vector<int> deadByRoom;
    StateStats()
        : states(0), goals(0), goalCannon(0), deadEnds(0), keyWasteStates(0), bothSourcesStranded(0),
          roomsReachable(0), maxKeys(0), shortestGoal(-1), totalKeySources(0), smallKeyDoorPairs(0),
          allGoalsCannon(false), noCannon2A(0), noCannon2D(0), noCannon2E(0), noCannon2F(0),
          mirrorPair(-1), crystalPair(-1) {}
};

struct StateReport {
    Report rep;
    StateStats st;
    std::vector<std::string> warnings;
    std::vector<std::string> notes;
    bool ran;
    StateReport() : ran(false) {}
};

static StateReport runStateSearch(const Model& m) {
    StateReport out;
    out.ran = true;
    Report& R = out.rep;
    ModelInfo info = buildModelInfo(m);
    out.st.mirrorPair = info.mirrorPair1A;
    out.st.crystalPair = info.crystalPair1B;
    out.st.totalKeySources = info.keySources;
    out.st.smallKeyDoorPairs = info.smallKeyDoorPairs;

    // ---- BFS over reachable states ----------------------------------------
    std::unordered_map<uint64_t, int> index;
    index.reserve(65536);
    std::vector<State> states;
    std::vector<std::vector<int> > adj;
    std::vector<int> depth;
    State init;
    init.room = (info.room1A >= 0) ? info.room1A : 0;
    states.push_back(init);
    adj.push_back(std::vector<int>());
    depth.push_back(0);
    index.insert(std::make_pair(packState(init), 0));
    std::vector<State> succ;
    succ.reserve(32);
    for (size_t head = 0; head < states.size(); ++head) {
        genTransitions(m, info, states[head], succ);
        for (size_t k = 0; k < succ.size(); ++k) {
            uint64_t key = packState(succ[k]);
            std::unordered_map<uint64_t, int>::iterator it = index.find(key);
            int idx;
            if (it == index.end()) {
                idx = (int)states.size();
                index.insert(std::make_pair(key, idx));
                states.push_back(succ[k]);
                adj.push_back(std::vector<int>());
                depth.push_back(depth[head] + 1);
            } else {
                idx = it->second;
            }
            adj[head].push_back(idx);
        }
    }
    const int n = (int)states.size();
    out.st.states = n;

    // ---- goals / co-reachability / dead ends ------------------------------
    std::vector<int> revIndexCount(n, 0);
    for (int a = 0; a < n; ++a)
        for (size_t k = 0; k < adj[a].size(); ++k) revIndexCount[adj[a][k]]++;
    std::vector<std::vector<int> > rev(n);
    for (int i = 0; i < n; ++i) rev[i].reserve(revIndexCount[i]);
    for (int a = 0; a < n; ++a)
        for (size_t k = 0; k < adj[a].size(); ++k) rev[adj[a][k]].push_back(a);

    std::vector<int> goals;
    for (int i = 0; i < n; ++i)
        if (states[i].room == info.room2F) goals.push_back(i);
    out.st.goals = (int)goals.size();
    std::vector<unsigned char> coreach(n, 0);
    std::vector<int> rq;
    rq.reserve(goals.size() + 16);
    for (size_t i = 0; i < goals.size(); ++i) { coreach[goals[i]] = 1; rq.push_back(goals[i]); }
    for (size_t h = 0; h < rq.size(); ++h) {
        int c = rq[h];
        for (size_t k = 0; k < rev[c].size(); ++k) {
            int p = rev[c][k];
            if (!coreach[p]) { coreach[p] = 1; rq.push_back(p); }
        }
    }

    // ---- stats ------------------------------------------------------------
    out.st.roomVisited.assign(m.rooms.size(), 0);
    out.st.deadByRoom.assign(m.rooms.size(), 0);
    int pair22 = ch3::LB_PAIR_22;
    int shortest = -1;
    for (int i = 0; i < n; ++i) {
        const State& s = states[i];
        if (s.room >= 0 && s.room < (int)m.rooms.size()) out.st.roomVisited[s.room] = 1;
        if ((int)s.keys > out.st.maxKeys) out.st.maxKeys = s.keys;
        bool pair22Open = ((s.locks >> pair22) & 1u) != 0u;
        int remainingSources = 0;
        if (info.hasKeyPot1M && !s.got1M) remainingSources++;
        if (info.hasKeyBearer1O && !s.got1O) remainingSources++;
        if (s.keys == 0 && !pair22Open && remainingSources == 0) out.st.keyWasteStates++;
        if (s.keys == 0 && !pair22Open && s.got1M && s.got1O) out.st.bothSourcesStranded++;
        if (s.room == info.room2A && !s.cannon) out.st.noCannon2A++;
        if (s.room == info.room2D && !s.cannon) out.st.noCannon2D++;
        if (s.room == info.room2E && !s.cannon) out.st.noCannon2E++;
        if (s.room == info.room2F) {
            if (s.cannon) out.st.goalCannon++;
            else out.st.noCannon2F++;
            if (shortest < 0 || depth[i] < shortest) shortest = depth[i];
        }
        if (!coreach[i]) {
            out.st.deadEnds++;
            if (s.room >= 0 && s.room < (int)m.rooms.size()) out.st.deadByRoom[s.room]++;
        }
    }
    out.st.shortestGoal = shortest;
    out.st.roomsReachable = 0;
    for (size_t i = 0; i < out.st.roomVisited.size(); ++i)
        if (out.st.roomVisited[i]) out.st.roomsReachable++;
    out.st.allGoalsCannon = (out.st.goals > 0 && out.st.goalCannon == out.st.goals);

    // ---- invariants -------------------------------------------------------
    R.check(n > 0, "state search: 0 reachable states");
    if (out.st.roomsReachable != (int)m.rooms.size()) {
        std::string miss;
        for (size_t i = 0; i < m.rooms.size(); ++i)
            if (!out.st.roomVisited[i]) {
                if (!miss.empty()) miss += ",";
                miss += m.rooms[i].code;
            }
        R.check(false, fmtStr("state search: only %d/%d rooms reachable (missing: %s)",
                              out.st.roomsReachable, (int)m.rooms.size(), miss.c_str()));
    } else {
        R.check(true, "");
    }
    R.check(out.st.goals > 0, "state search: 0 goal states (2F unreachable)");
    R.check(out.st.allGoalsCannon,
            fmtStr("state search: only %d/%d goal states hold the Prism Cannon", out.st.goalCannon, out.st.goals));
    R.check(out.st.noCannon2F == 0,
            fmtStr("state search: %d states in 2F without Prism Cannon", out.st.noCannon2F));
    R.check(out.st.noCannon2E == 0,
            fmtStr("state search: %d states in 2E without Prism Cannon (Red Eyegore gate must hold)", out.st.noCannon2E));
    R.check(out.st.deadEnds == 0,
            fmtStr("state search: %d dead-end states (cannot reach 2F)", out.st.deadEnds));
    R.check(out.st.keyWasteStates == 0,
            fmtStr("state search: %d key-waste trap states (keys=0, pair22 closed, no key source left)", out.st.keyWasteStates));
    R.check(out.st.bothSourcesStranded == 0,
            fmtStr("state search: %d states with both key sources taken, 0 keys and pair22 still closed", out.st.bothSourcesStranded));
    R.check(out.st.maxKeys == info.keySources,
            fmtStr("state search: max small keys held=%d vs key sources=%d", out.st.maxKeys, info.keySources));
    R.check(info.keySources == info.smallKeyDoorPairs,
            fmtStr("state search: key sources=%d vs small-key door pairs=%d", info.keySources, info.smallKeyDoorPairs));

    // ---- advisory (WARN, not failure) -------------------------------------
    if (out.st.noCannon2D > 0) {
        out.warnings.push_back(fmtStr("2D reachable without Prism Cannon: %d states (reversible; pair25 already open; not a softlock)",
                                      out.st.noCannon2D));
    }

    // ---- concise notes ----------------------------------------------------
    out.notes.push_back(fmtStr("states=%d goals=%d all_goals_cannon=%s shortest=%d dead_ends=%d",
                               out.st.states, out.st.goals, out.st.allGoalsCannon ? "yes" : "no",
                               out.st.shortestGoal, out.st.deadEnds));
    out.notes.push_back(fmtStr("rooms=%d/%d max_keys=%d key_waste=%d both_sources_stranded=%d",
                               out.st.roomsReachable, (int)m.rooms.size(), out.st.maxKeys,
                               out.st.keyWasteStates, out.st.bothSourcesStranded));
    out.notes.push_back(fmtStr("no-cannon reachable: 2A=%d 2D=%d 2E=%d 2F=%d",
                               out.st.noCannon2A, out.st.noCannon2D, out.st.noCannon2E, out.st.noCannon2F));
    return out;
}

} // namespace

// ===========================================================================
// 4. MUTATION SELF-CHECKS (prove the gate is not a no-op)
// ===========================================================================
enum MutationId {
    MUT_THIRD_KEY = 0,
    MUT_NO_KEY_SOURCE,
    MUT_FLIP_SIDE,
    MUT_FLIP_TARGET,
    MUT_DROP_1M_KEY,
    MUT_SINGLE_KEY_OPEN,
    MUT_NO_CANNON_SOURCE,
    MUT_RED_KEY_BEARER,
    MUT_VALID_SHIFT,
    MUT_COUNT
};

struct MutationSpec {
    MutationId id;
    const char* name;
    const char* desc;
    const char* expectedShort;
    const char* expectedLong;
    bool runStatic, runGeo, runState;
};

static const MutationSpec kMutations[MUT_COUNT] = {
    { MUT_THIRD_KEY, "third-key",
      "make pair13 (1E S <-> 1L N) a third small-key door",
      "dead_ends>0",
      "static contract rejects (small-key set + key economy); search finds dead_ends>0 and key_waste>0",
      true, false, true },
    { MUT_NO_KEY_SOURCE, "no-key-source",
      "remove both small-key sources (1M key pot + 1O key bearer)",
      "goals==0 (2A unreachable)",
      "static rejects (key sources/coverage); search finds goals==0, 2A unreachable and dead_ends>0",
      true, false, true },
    { MUT_FLIP_SIDE, "flip-side",
      "write 1B pair2 side as W pos 320 (inside the pit) instead of N pos 400",
      "static+geo error",
      "static rejects (pair2 sides/pos); geometry rejects (1B door trigger/spawn unreachable, no N door)",
      true, true, false },
    { MUT_FLIP_TARGET, "flip-target",
      "write 1H pair7 target as 1J instead of 1D",
      "static error (target)",
      "static rejects (pair7 target mismatch)",
      true, false, false },
    { MUT_DROP_1M_KEY, "drop-1m-key",
      "remove the 1M key pot (only the 1O key source remains)",
      "dead_ends>0 (key-waste trap)",
      "static rejects (only 1 key source); search still reaches 2F (35 goals) BUT finds dead_ends>0 / key_waste>0: spending the only key on the optional pair5 strands pair22. The audit TODO 'drop-1m-key -> still PASS' expectation was wrong.",
      true, false, true },
    { MUT_SINGLE_KEY_OPEN, "single-key-open",
      "remove the 1M key pot AND make pair5 OPEN (valid single-key design control)",
      "state PASS (dead_ends==0)",
      "search PASS: goals>0, dead_ends==0, 21 rooms, all goals hold Cannon; static contract intentionally altered (pair5/key source count)",
      false, false, true },
    { MUT_NO_CANNON_SOURCE, "no-cannon-source",
      "turn the 1D big chest into a shard chest (no Prism Cannon source)",
      "goals==0 (2E gated)",
      "static rejects (no CHEST_CANNON / pair26+27 uncovered); search finds goals==0: 2D is reachable without the Cannon but 2E/2F are not",
      true, false, true },
    { MUT_RED_KEY_BEARER, "red-key-bearer",
      "make the 1O key bearer a Red Eyegore (its key then requires the Prism Cannon)",
      "static error; goal stays reachable",
      "static rejects (key bearer must be basic-killable EN_EYEGORE); search still reaches 2F with 0 dead ends because the 1M key opens pair22 and the Cannon is obtainable without keys. The audit TODO 'red key bearer -> goal unreachable' expectation was wrong.",
      true, false, true },
    { MUT_VALID_SHIFT, "valid-shift",
      "shift pair3 doors from pos 400 to pos 380 on both sides (benign valid change)",
      "all layers PASS",
      "all layers PASS: static contract intact, geometry reachable, search 0 dead ends and goals>0",
      true, true, true }
};

static ch3::Ch3RoomDef* roomByCodeMut(Model& m, const char* code) {
    if (!code) return nullptr;
    for (size_t i = 0; i < m.rooms.size(); ++i)
        if (m.rooms[i].code && std::strcmp(m.rooms[i].code, code) == 0) return &m.rooms[i];
    return nullptr;
}

static void applyMutation(MutationId id, Model& m) {
    switch (id) {
        case MUT_THIRD_KEY:
            for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
                ch3::Ch3RoomDef& rd = m.rooms[ri];
                for (size_t di = 0; di < rd.doors.size(); ++di)
                    if (rd.doors[di].pairId == ch3::LB_PAIR_13) rd.doors[di].lock = ch3::DL_SMALL_KEY;
            }
            break;
        case MUT_NO_KEY_SOURCE:
            if (ch3::Ch3RoomDef* r = roomByCodeMut(m, "1M"))
                for (size_t i = 0; i < r->pots.size(); ++i) if (r->pots[i].drop == 2) r->pots[i].drop = 0;
            if (ch3::Ch3RoomDef* r = roomByCodeMut(m, "1O"))
                for (size_t i = 0; i < r->spawns.size(); ++i) if (r->spawns[i].keyBearer) r->spawns[i].keyBearer = 0;
            break;
        case MUT_FLIP_SIDE:
            if (ch3::Ch3RoomDef* r = roomByCodeMut(m, "1B")) {
                for (size_t i = 0; i < r->doors.size(); ++i) {
                    if (r->doors[i].pairId == ch3::LB_PAIR_2) {
                        r->doors[i].side = ch3::SIDE_W;
                        r->doors[i].pos = 320.0;
                    }
                }
            }
            break;
        case MUT_FLIP_TARGET:
            if (ch3::Ch3RoomDef* r = roomByCodeMut(m, "1H")) {
                for (size_t i = 0; i < r->doors.size(); ++i)
                    if (r->doors[i].pairId == ch3::LB_PAIR_7) r->doors[i].targetRoom = ch3::R_1J;
            }
            break;
        case MUT_DROP_1M_KEY:
            if (ch3::Ch3RoomDef* r = roomByCodeMut(m, "1M"))
                for (size_t i = 0; i < r->pots.size(); ++i) if (r->pots[i].drop == 2) r->pots[i].drop = 0;
            break;
        case MUT_SINGLE_KEY_OPEN:
            if (ch3::Ch3RoomDef* r = roomByCodeMut(m, "1M"))
                for (size_t i = 0; i < r->pots.size(); ++i) if (r->pots[i].drop == 2) r->pots[i].drop = 0;
            for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
                ch3::Ch3RoomDef& rd = m.rooms[ri];
                for (size_t di = 0; di < rd.doors.size(); ++di)
                    if (rd.doors[di].pairId == ch3::LB_PAIR_5) rd.doors[di].lock = ch3::DL_OPEN;
            }
            break;
        case MUT_NO_CANNON_SOURCE:
            if (ch3::Ch3RoomDef* r = roomByCodeMut(m, "1D")) r->chest.kind = ch3::CHEST_SHARD;
            break;
        case MUT_RED_KEY_BEARER:
            if (ch3::Ch3RoomDef* r = roomByCodeMut(m, "1O"))
                for (size_t i = 0; i < r->spawns.size(); ++i)
                    if (r->spawns[i].keyBearer) r->spawns[i].type = ch3::EN_RED_EYEGORE;
            break;
        case MUT_VALID_SHIFT:
            for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
                ch3::Ch3RoomDef& rd = m.rooms[ri];
                for (size_t di = 0; di < rd.doors.size(); ++di)
                    if (rd.doors[di].pairId == ch3::LB_PAIR_3) rd.doors[di].pos = 380.0;
            }
            break;
        default: break;
    }
}

struct LayerResults {
    StaticReport stat;
    GeometryReport geo;
    StateReport state;
    LayerResults() : staticRan(false), geoRan(false), stateRan(false) {}
    bool staticRan, geoRan, stateRan;
};

static LayerResults runLayers(const Model& m, const MutationSpec& spec) {
    LayerResults r;
    if (spec.runStatic) { r.stat = runStaticChecks(m); r.staticRan = true; }
    if (spec.runGeo) { r.geo = runGeometryChecks(m); r.geoRan = true; }
    if (spec.runState) { r.state = runStateSearch(m); r.stateRan = true; }
    return r;
}

static bool errContains(const std::vector<std::string>& errs, const char* sub) {
    for (size_t i = 0; i < errs.size(); ++i)
        if (errs[i].find(sub) != std::string::npos) return true;
    return false;
}
static bool roomVisitedByCode(const Model& m, const StateStats& st, const char* code) {
    const ch3::Ch3RoomDef* r = roomByCode(m, code);
    if (!r || r->id < 0 || r->id >= (int)st.roomVisited.size()) return false;
    return st.roomVisited[r->id] != 0;
}

struct MutationOutcome {
    bool ok;
    std::string expected;
    std::string observed;
    MutationOutcome() : ok(false) {}
};

static std::string fmtObserved(const MutationSpec& spec, const LayerResults& r) {
    std::string s;
    if (spec.runStatic) s += fmtStr("static_err=%d ", (int)r.stat.rep.errors.size());
    if (spec.runGeo) s += fmtStr("geo_err=%d ", (int)r.geo.rep.errors.size());
    if (spec.runState) {
        s += fmtStr("states=%d goals=%d dead=%d key_waste=%d ",
                    r.state.st.states, r.state.st.goals, r.state.st.deadEnds, r.state.st.keyWasteStates);
    }
    if (!s.empty()) s.erase(s.size() - 1);
    return s;
}

static MutationOutcome evaluateMutation(const MutationSpec& spec, const Model& mutated, const LayerResults& r) {
    MutationOutcome o;
    o.expected = spec.expectedLong;
    o.observed = fmtObserved(spec, r);
    switch (spec.id) {
        case MUT_THIRD_KEY: {
            bool statOk = r.staticRan && !r.stat.rep.errors.empty() && errContains(r.stat.rep.errors, "small-key doors");
            bool stateOk = r.stateRan && r.state.st.deadEnds > 0 && r.state.st.keyWasteStates > 0 && r.state.st.goals > 0;
            o.ok = statOk && stateOk;
            break;
        }
        case MUT_NO_KEY_SOURCE: {
            bool statOk = r.staticRan && !r.stat.rep.errors.empty() && errContains(r.stat.rep.errors, "key sources");
            bool stateOk = r.stateRan && r.state.st.goals == 0 && r.state.st.deadEnds > 0 &&
                           !roomVisitedByCode(mutated, r.state.st, "2A");
            o.ok = statOk && stateOk;
            break;
        }
        case MUT_FLIP_SIDE: {
            bool statOk = r.staticRan && !r.stat.rep.errors.empty() && errContains(r.stat.rep.errors, "pair 2");
            bool geoOk = r.geoRan && !r.geo.rep.errors.empty() && errContains(r.geo.rep.errors, "1B");
            o.ok = statOk && geoOk;
            break;
        }
        case MUT_FLIP_TARGET: {
            o.ok = r.staticRan && errContains(r.stat.rep.errors, "target mismatch") && errContains(r.stat.rep.errors, "pair 7");
            break;
        }
        case MUT_DROP_1M_KEY: {
            // Corrected expectation: goal is still reachable, but the optional
            // pair5 key sink turns the single remaining key into a key-waste trap.
            bool statOk = r.staticRan && !r.stat.rep.errors.empty() && errContains(r.stat.rep.errors, "key sources");
            bool stateOk = r.stateRan && r.state.st.goals > 0 && r.state.st.deadEnds > 0 &&
                           r.state.st.keyWasteStates > 0 && r.state.st.roomsReachable == (int)mutated.rooms.size();
            o.ok = statOk && stateOk;
            break;
        }
        case MUT_SINGLE_KEY_OPEN: {
            o.ok = r.stateRan && r.state.st.goals > 0 && r.state.st.deadEnds == 0 &&
                   r.state.st.keyWasteStates == 0 &&
                   r.state.st.roomsReachable == (int)mutated.rooms.size() && r.state.st.allGoalsCannon;
            break;
        }
        case MUT_NO_CANNON_SOURCE: {
            bool statOk = r.staticRan && !r.stat.rep.errors.empty() &&
                          (errContains(r.stat.rep.errors, "CHEST_CANNON") || errContains(r.stat.rep.errors, "Prism Cannon"));
            bool stateOk = r.stateRan && r.state.st.goals == 0 &&
                           !roomVisitedByCode(mutated, r.state.st, "2E") &&
                           roomVisitedByCode(mutated, r.state.st, "2D") && r.state.st.noCannon2D > 0;
            o.ok = statOk && stateOk;
            break;
        }
        case MUT_RED_KEY_BEARER: {
            bool statOk = r.staticRan && !r.stat.rep.errors.empty() && errContains(r.stat.rep.errors, "key bearer");
            bool stateOk = r.stateRan && r.state.st.goals > 0 && r.state.st.deadEnds == 0 &&
                           r.state.st.roomsReachable == (int)mutated.rooms.size() && r.state.st.allGoalsCannon;
            o.ok = statOk && stateOk;
            break;
        }
        case MUT_VALID_SHIFT: {
            o.ok = r.staticRan && r.stat.rep.ok() && r.geoRan && r.geo.rep.ok() && r.stateRan &&
                   r.state.st.deadEnds == 0 && r.state.st.goals > 0 &&
                   r.state.st.roomsReachable == (int)mutated.rooms.size() && r.state.st.allGoalsCannon;
            break;
        }
        default: break;
    }
    return o;
}

// ---- output helpers -------------------------------------------------------
static void printHeader(const Model& m) {
    int doors = 0;
    std::set<int> pairs;
    for (size_t ri = 0; ri < m.rooms.size(); ++ri) {
        doors += (int)m.rooms[ri].doors.size();
        for (size_t di = 0; di < m.rooms[ri].doors.size(); ++di) pairs.insert(m.rooms[ri].doors[di].pairId);
    }
    printf("=== HUNTRESS Ch3 LOCK GRAPH GATE (standalone; no SDL window/link) ===\n");
    printf("model: ch3::roomDefs() copy | %d rooms, %d doors, %d pairs (pair 19 reserved)\n",
           (int)m.rooms.size(), doors, (int)pairs.size());
}

static void printStaticSection(const StaticReport& r, bool notes) {
    printf("[STATIC]   %s  checks=%d errors=%d\n", r.rep.ok() ? "PASS" : "FAIL", r.rep.checks, (int)r.rep.errors.size());
    for (size_t i = 0; i < r.rep.errors.size(); ++i) printf("  - %s\n", r.rep.errors[i].c_str());
    if (notes) for (size_t i = 0; i < r.notes.size(); ++i) printf("  * %s\n", r.notes[i].c_str());
}

static void printGeometrySection(const GeometryReport& r, bool notes) {
    printf("[GEOMETRY] %s  checks=%d errors=%d\n", r.rep.ok() ? "PASS" : "FAIL", r.rep.checks, (int)r.rep.errors.size());
    for (size_t i = 0; i < r.rep.errors.size(); ++i) printf("  - %s\n", r.rep.errors[i].c_str());
    if (notes) for (size_t i = 0; i < r.notes.size(); ++i) printf("  * %s\n", r.notes[i].c_str());
}

static void printStateSection(const StateReport& r, bool notes) {
    printf("[STATE]    %s  checks=%d errors=%d warnings=%d\n", r.rep.ok() ? "PASS" : "FAIL",
           r.rep.checks, (int)r.rep.errors.size(), (int)r.warnings.size());
    for (size_t i = 0; i < r.rep.errors.size(); ++i) printf("  - %s\n", r.rep.errors[i].c_str());
    if (notes) for (size_t i = 0; i < r.notes.size(); ++i) printf("  * %s\n", r.notes[i].c_str());
    for (size_t i = 0; i < r.warnings.size(); ++i) printf("  WARN: %s\n", r.warnings[i].c_str());
}

static const MutationSpec* findMutation(const char* name) {
    for (int i = 0; i < MUT_COUNT; ++i)
        if (std::strcmp(kMutations[i].name, name) == 0) return &kMutations[i];
    return nullptr;
}

static void printUsage(const char* argv0) {
    printf("usage: %s [--mutate NAME|all] [--list-mutations] [--help]\n", argv0);
    printf("  (default)          baseline gate + all mutation self-checks; exit 0 iff all PASS\n");
    printf("  --mutate NAME      run one mutation; exit 0 iff its expected signature is observed\n");
    printf("  --list-mutations   list mutation names, descriptions and expectations\n");
    printf("  env CH3_LOCK_MUTATE=NAME works like --mutate NAME\n");
    printf("exit codes: 0 = expected PASS; 1 = gate/mutation self-check failed; 2 = usage error\n");
}

static void listMutations() {
    printf("mutation self-checks (default runs all %d):\n", (int)MUT_COUNT);
    for (int i = 0; i < MUT_COUNT; ++i) {
        const MutationSpec& s = kMutations[i];
        printf("  %-18s %s\n", s.name, s.desc);
        printf("  %-18s layers: %s%s%s | expected: %s\n", "",
               s.runStatic ? "static " : "", s.runGeo ? "geo " : "", s.runState ? "state" : "",
               s.expectedLong);
    }
}

static bool baselinePasses(const StaticReport& sr, const GeometryReport& gr, const StateReport& tr) {
    return sr.rep.ok() && gr.rep.ok() && tr.rep.ok();
}

static int runBaselineAndMutations() {
    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    Model base;
    printHeader(base);
    StaticReport sr = runStaticChecks(base);
    GeometryReport gr = runGeometryChecks(base);
    StateReport tr = runStateSearch(base);
    printStaticSection(sr, true);
    printGeometrySection(gr, true);
    printStateSection(tr, true);
    bool baseOk = baselinePasses(sr, gr, tr);

    // Reference counts from the read-only audit prototype (not a hard gate; drift is reported).
    {
        const StateStats& s = tr.st;
        bool match = (s.states == 39600 && s.goals == 91 && s.deadEnds == 0 &&
                      s.shortestGoal == 25 && s.noCannon2D == 299 &&
                      s.noCannon2A == 1196 && s.noCannon2E == 0 && s.noCannon2F == 0 &&
                      s.roomsReachable == 21 && s.maxKeys == 2 && s.keyWasteStates == 0);
        if (match) {
            printf("[REF]      baseline matches audited prototype: 39600 states / 91 goals / 0 dead ends / shortest 25 / 2D-no-Cannon 299\n");
        } else {
            printf("[REF]      note: baseline differs from audited prototype (audit: 39600/91/0/25/2D=299/2A=1196; actual: %d/%d/%d/%d/2D=%d/2A=%d)\n",
                   s.states, s.goals, s.deadEnds, s.shortestGoal, s.noCannon2D, s.noCannon2A);
        }
    }

    // ---- mutation self-checks ----
    printf("[MUTATIONS]\n");
    int mutPass = 0;
    for (int i = 0; i < MUT_COUNT; ++i) {
        const MutationSpec& spec = kMutations[i];
        Model mm;
        applyMutation(spec.id, mm);
        LayerResults lr = runLayers(mm, spec);
        MutationOutcome o = evaluateMutation(spec, mm, lr);
        if (o.ok) ++mutPass;
        printf("  [%s] %-18s %s  => %s\n", o.ok ? "PASS" : "FAIL", spec.name, o.observed.c_str(), spec.expectedShort);
        if (!o.ok) {
            printf("         expected: %s\n", o.expected.c_str());
            if (lr.staticRan) for (size_t k = 0; k < lr.stat.rep.errors.size() && k < 3; ++k)
                printf("         static: %s\n", lr.stat.rep.errors[k].c_str());
            if (lr.geoRan) for (size_t k = 0; k < lr.geo.rep.errors.size() && k < 3; ++k)
                printf("         geo: %s\n", lr.geo.rep.errors[k].c_str());
            if (lr.stateRan) for (size_t k = 0; k < lr.state.rep.errors.size() && k < 3; ++k)
                printf("         state: %s\n", lr.state.rep.errors[k].c_str());
        }
    }
    printf("[MUTATIONS] %d/%d PASS\n", mutPass, (int)MUT_COUNT);
    printf("note: audit TODO expectations refined — drop-1m-key is a real key-waste trap (dead_ends>0), not PASS;\n"
           "      red key bearer keeps 2F reachable (0 dead ends); single-key-open is the valid single-key control.\n");

    bool pass = baseOk && (mutPass == MUT_COUNT);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    printf("RESULT: %s  elapsed=%.0f ms\n", pass ? "PASS (exit 0)" : "FAIL (exit 1)", ms);
    return pass ? 0 : 1;
}

static int runSingleMutation(const char* name) {
    const MutationSpec* spec = findMutation(name);
    if (!spec) {
        fprintf(stderr, "unknown mutation: %s\n", name);
        listMutations();
        return 2;
    }
    Model mm;
    applyMutation(spec->id, mm);
    printf("MUTATION MODE: %s — %s\n", spec->name, spec->desc);
    printf("model: mutated in-memory copy of ch3::roomDefs(); layers: %s%s%s\n",
           spec->runStatic ? "static " : "", spec->runGeo ? "geo " : "", spec->runState ? "state" : "");
    LayerResults lr = runLayers(mm, *spec);
    if (lr.staticRan) printStaticSection(lr.stat, false);
    if (lr.geoRan) printGeometrySection(lr.geo, true);
    if (lr.stateRan) printStateSection(lr.state, true);
    MutationOutcome o = evaluateMutation(*spec, mm, lr);
    printf("MUTATION EXPECTATION: %s\n", o.ok ? "PASS (expected signature observed)" : "FAIL (unexpected result)");
    printf("  expected: %s\n", o.expected.c_str());
    printf("  observed: %s\n", o.observed.c_str());
    return o.ok ? 0 : 1;
}


int main(int argc, char** argv) {
    const char* mutateName = nullptr;
    bool listOnly = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
            printUsage(argv[0]);
            return 0;
        } else if (std::strcmp(argv[i], "--list-mutations") == 0 || std::strcmp(argv[i], "--list") == 0) {
            listOnly = true;
        } else if (std::strcmp(argv[i], "--mutate") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "--mutate requires a name (or 'all')\n");
                printUsage(argv[0]);
                return 2;
            }
            mutateName = argv[++i];
        } else if (std::strncmp(argv[i], "--mutate=", 9) == 0) {
            mutateName = argv[i] + 9;
        } else {
            fprintf(stderr, "unknown argument: %s\n", argv[i]);
            printUsage(argv[0]);
            return 2;
        }
    }
    if (!mutateName) {
        const char* env = std::getenv("CH3_LOCK_MUTATE");
        if (env && *env) mutateName = env;
    }
    if (listOnly) { listMutations(); return 0; }
    if (mutateName && std::strcmp(mutateName, "all") != 0) return runSingleMutation(mutateName);
    return runBaselineAndMutations();
}
