#pragma once

// ============================================================================
// Ch3GlassPalace — Chapter 3 "THE GLASS PALACE / 镜宫"
//
//   1:1 remake of Zelda: A Link to the Past's first dungeon, the Eastern Palace,
//   reimagined as the Mirror Palace (21 rooms: 1F 1A–1P, 2F 2A–2F).
//
//   Rules of this remake:
//     · WASD move · Space = clumsy basic pulse bullets (no lock-on)
//     · E = open chests / interact
//     · Prism Cannon (from the 1D Big Chest, replacing the Bow):
//         hold Shift → 2D Z-target lock on nearest valid target
//         hold 2.0s (120 frames) → fire; if the target dies while Shift is
//         still held, automatically lock the next target (chain).
//         Red Eyegores / Mirror Bryssa can only be hurt by the Prism Cannon.
//     · 2 Small Keys (1M urn, 1O key Eyegore) → 2 Small Key doors
//       (1C↔1L, 1O↔2A). Big Key (1N chest) → 1N↔1H door + 1D Big Chest.
//     · Money / Map / Compass chests (1C, 1G, 1K) and 1P's 18 blue rupees are
//       replaced with 4 Energy Trigger Shards; each shard restores HP and
//       triggers a prism pulse.
//     · 2F boss: Mirror Bryssa steps out of the great mirror; after the duel
//       a full cutscene plays (isFinished() → Game closing narration).
//
//   All mutable state is serialized through visit() in a fixed order.
//   Rendering is read-only and deterministic (ch3_art.h / ch3_cinema.h).
// ============================================================================

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../constants.h"
#include "../font.h"
#include "../renderer.h"
#include "../particles.h"
#include "../audio.h"
#include "../dialogue.h"
#include "../floating_text.h"
#include "../art_fx.h"
#include "ch3_types.h"
#include "ch3_rooms.h"
#include "ch3_mirror.h"
#include "ch3_crystal.h"
#include "ch3_art.h"
#include "ch3_cinema.h"
#include "ch3_map.h"

class Ch3GlassPalace {
public:
    enum Phase { INTRO = ch3::PH_INTRO, EXPLORE = ch3::PH_EXPLORE, BOSS = ch3::PH_BOSS,
                 DYING = ch3::PH_DYING, ENDING = ch3::PH_ENDING, FINISHED = ch3::PH_FINISHED };
    static const int MAX_HP = ch3::MAX_HP;
    static const int BOSS_MAX_HP = ch3::BOSS_MAX_HP;

private:
    // ---- 玩家 / 背包 ----
    double px, py;
    int facing;              // 0 down 1 up 2 left 3 right
    double walkPhase;
    int invFrames;
    int hp, maxHp;
    int smallKeys;
    bool bigKey;
    bool hasCannon;
    bool hasMap;        // 宫殿地图（1G 宝箱；TAB 打开地图）
    bool hasCompass;    // 罗盘（1K 宝箱；目标指引/寻宝提示）
    bool mapOpen;       // 地图界面打开（冻结玩法；仅探索阶段）
    bool mapKeyPrev, mapMPrev, mapEPrev;
    int mapPingTimer;   // 罗盘进入目标房间提示
    int mapPingRoom;
    int lastPingRoom;
    int mapDeniedCooldown;
    unsigned int shardMask;
    int shardCount;
    unsigned int openLocks;

    // ---- 流程 ----
    int phase, phaseTimer, animTimer, introTimer;
    int roomId, roomTimer, roomFade, roomNameTimer;
    int whiteFlash, shakeTimer, shakeX, shakeY;
    int deadTimer, deadFade;
    bool introStarted, introDialogueDone;
    bool autoSaveRequest;
    int entryDoorPair;
    bool dialogueBlocked;

    // ---- 基础手枪 ----
    int basicCooldown;
    int shotCounter;

    // ---- 棱镜炮 / 锁定 ----
    bool lockHeldPrev;
    int lockTargetKind, lockTargetIndex;
    int lockTimer, lockCooldown;
    bool lockChainPending;
    int chainFlash, suppressLock;
    int chainCount, lockShots, lockLastTargetId;
    int lockSearchDelay;
    double lockX, lockY;
    int lockTargetHp, lockTargetMaxHp;
    int lockChargeSoundTimer;

    // ---- 棱镜光束 VFX ----
    int beamTimer, beamAge;
    double beamX0, beamY0, beamX1, beamY1;
    int beamTargetKind, beamTargetIndex, beamChain, beamPower;

    // ---- 交互 / 特效计时器 ----
    int interactFlash, keyFlash, itemFlash, ambushFlash, telepathyPulse;
    int chestShake, immuneHintTimer, shardPulseTimer;
    int doorDeniedCooldown;
    double shardPulseX, shardPulseY;
    bool interactWas;

    // ---- 1A 巨镜 / 1B 双水晶机关（2026-12 改版；可存档） ----
    ch3::Ch3MirrorSystem mirrors;
    ch3::Ch3CrystalPuzzle crystals;
    bool mirrorShiftPrev;        // Shift 边沿（镜前互动；不入档）
    int crystalHintCooldown;     // 水晶提示飘字节流（不入档）

    // ---- 无障碍（运行态，不入档）：减少震动 / 减少闪屏 ----
    // buildView 只缩放"有效 view"（v.shakeX/Y=0、v.whiteFlash/4、cutsceneView.flashWhite/4、
    // cutsceneView.shake=0），不改 gameplay 状态、时间轴与存档字节；默认 OFF 与原行为逐字节一致。
    bool reduceShakeFlag;
    bool reduceFlashFlag;
    mutable ch3::Ch3CutsceneState cutsceneView;   // buildView 的有效副本（reduce 时缩放）

    // ---- 实体 ----
    std::vector<ch3::Ch3RoomState> rooms;
    std::vector<ch3::Ch3Enemy> enemies;
    std::vector<ch3::Ch3Bullet> pBullets;
    std::vector<ch3::Ch3Bullet> eBullets;
    std::vector<ch3::Ch3Pickup> pickups;
    std::vector<ch3::Ch3Hazard> hazards;
    std::vector<ch3::Ch3Clone> clones;
    int enemyIdCounter;

    // ---- Boss / 过场 ----
    ch3::Ch3BossState boss;
    ch3::Ch3CutsceneState cutscene;
    bool bossIntroQueued;
    int clonesTimer;
    int bossLaserTick;

    // ---- QA（不入档）----
    int qaInvincible;

    // ---- 锁定目标描述 ----
    struct TargetInfo {
        int kind;
        int index;
        double x, y;
        int hp, maxHp;
        bool isEcho;
        const char* name;
        bool valid;
    };

    // 过场字幕表（PH_ENDING）
    struct CutLine {
        int start;
        int end;
        int speaker;    // 1 Mirror Bryssa / 2 Bryssa / 3 Martha
        const char* text;
    };
    static const int CUT_LINE_COUNT = 6;
    static const int CUT_TOTAL_FRAMES = 1140;

public:
    Ch3GlassPalace() : reduceShakeFlag(false), reduceFlashFlag(false) { reset(); }

    // ========================================================================
    // 生命周期
    // ========================================================================
    void reset() {
        px = 400; py = 508; facing = 1; walkPhase = 0;
        invFrames = 0; hp = ch3::MAX_HP; maxHp = ch3::MAX_HP;
        smallKeys = 0; bigKey = false; hasCannon = false;
        hasMap = false; hasCompass = false; mapOpen = false;
        mapKeyPrev = false; mapMPrev = false; mapEPrev = false;
        mapPingTimer = 0; mapPingRoom = -1; lastPingRoom = -1; mapDeniedCooldown = 0;
        shardMask = 0; shardCount = 0; openLocks = 0;

        phase = ch3::PH_INTRO; phaseTimer = 0; animTimer = 0; introTimer = 0;
        roomId = ch3::R_1A; roomTimer = 0; roomFade = 0; roomNameTimer = 0;
        whiteFlash = 0; shakeTimer = 0; shakeX = 0; shakeY = 0;
        deadTimer = 0; deadFade = 0;
        introStarted = false; introDialogueDone = false;
        autoSaveRequest = false; entryDoorPair = -1; dialogueBlocked = false;

        basicCooldown = 0; shotCounter = 0;

        lockHeldPrev = false;
        lockTargetKind = ch3::LT_NONE; lockTargetIndex = -1;
        lockTimer = 0; lockCooldown = 0; lockChainPending = false;
        chainFlash = 0; suppressLock = 0;
        chainCount = 0; lockShots = 0; lockLastTargetId = 0;
        lockSearchDelay = 0; lockX = 0; lockY = 0;
        lockTargetHp = 0; lockTargetMaxHp = 0; lockChargeSoundTimer = 0;

        beamTimer = 0; beamAge = 0; beamX0 = beamY0 = beamX1 = beamY1 = 0;
        beamTargetKind = ch3::LT_NONE; beamTargetIndex = -1; beamChain = 0; beamPower = 100;

        interactFlash = 0; keyFlash = 0; itemFlash = 0; ambushFlash = 0; telepathyPulse = 0;
        chestShake = 0; immuneHintTimer = 0; shardPulseTimer = 0;
        doorDeniedCooldown = 0;
        shardPulseX = shardPulseY = 0;
        interactWas = false;

        mirrors.reset();
        crystals.reset();
        mirrorShiftPrev = false;
        crystalHintCooldown = 0;

        rooms.assign(ch3::ROOM_COUNT, ch3::Ch3RoomState());
        enemies.clear(); pBullets.clear(); eBullets.clear(); pickups.clear(); hazards.clear(); clones.clear();
        enemyIdCounter = 0;

        boss = ch3::Ch3BossState();
        cutscene.reset();
        bossIntroQueued = false; clonesTimer = 0; bossLaserTick = 0;

        qaInvincible = 0;

        const ch3::Ch3RoomDef& rd = ch3::roomDef(ch3::R_1A);
        px = rd.startX; py = rd.startY;
        rooms[ch3::R_1A].visited = true;
    }

    // ========================================================================
    // 存档（顺序即字节顺序）
    // ========================================================================
    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(px); ar.ioNum(py); ar.ioNum(facing); ar.ioNum(walkPhase);
        ar.ioNum(invFrames); ar.ioNum(hp); ar.ioNum(maxHp);
        ar.ioNum(smallKeys); ar.ioBool(bigKey); ar.ioBool(hasCannon);
        ar.ioBool(hasMap); ar.ioBool(hasCompass); ar.ioBool(mapOpen);
        ar.ioNum(shardMask); ar.ioNum(shardCount); ar.ioNum(openLocks);

        ar.ioNum(phase); ar.ioNum(phaseTimer); ar.ioNum(animTimer); ar.ioNum(introTimer);
        ar.ioNum(roomId); ar.ioNum(roomTimer); ar.ioNum(roomFade); ar.ioNum(roomNameTimer);
        ar.ioNum(whiteFlash); ar.ioNum(shakeTimer); ar.ioNum(shakeX); ar.ioNum(shakeY);
        ar.ioNum(deadTimer); ar.ioNum(deadFade);
        ar.ioBool(introStarted); ar.ioBool(introDialogueDone);
        ar.ioBool(autoSaveRequest); ar.ioNum(entryDoorPair); ar.ioBool(dialogueBlocked);

        ar.ioNum(basicCooldown); ar.ioNum(shotCounter);

        ar.ioBool(lockHeldPrev); ar.ioNum(lockTargetKind); ar.ioNum(lockTargetIndex);
        ar.ioNum(lockTimer); ar.ioNum(lockCooldown); ar.ioBool(lockChainPending);
        ar.ioNum(chainFlash); ar.ioNum(suppressLock);
        ar.ioNum(chainCount); ar.ioNum(lockShots); ar.ioNum(lockLastTargetId);
        ar.ioNum(lockSearchDelay); ar.ioNum(lockX); ar.ioNum(lockY);
        ar.ioNum(lockTargetHp); ar.ioNum(lockTargetMaxHp); ar.ioNum(lockChargeSoundTimer);

        ar.ioNum(beamTimer); ar.ioNum(beamAge);
        ar.ioNum(beamX0); ar.ioNum(beamY0); ar.ioNum(beamX1); ar.ioNum(beamY1);
        ar.ioNum(beamTargetKind); ar.ioNum(beamTargetIndex); ar.ioNum(beamChain); ar.ioNum(beamPower);

        ar.ioNum(interactFlash); ar.ioNum(keyFlash); ar.ioNum(itemFlash);
        ar.ioNum(ambushFlash); ar.ioNum(telepathyPulse);
        ar.ioNum(chestShake); ar.ioNum(immuneHintTimer);
        ar.ioNum(doorDeniedCooldown);
        ar.ioNum(shardPulseTimer); ar.ioNum(shardPulseX); ar.ioNum(shardPulseY);
        ar.ioBool(interactWas);

        ar.ioVecObj(rooms);
        ar.ioObj(mirrors);
        ar.ioObj(crystals);
        ar.ioVecObj(enemies);
        ar.ioVecObj(pBullets);
        ar.ioVecObj(eBullets);
        ar.ioVecObj(pickups);
        ar.ioVecObj(hazards);
        ar.ioVecObj(clones);
        ar.ioNum(enemyIdCounter);

        ar.ioObj(boss);
        ar.ioObj(cutscene);
        ar.ioBool(bossIntroQueued);
        ar.ioNum(clonesTimer);
        ar.ioNum(bossLaserTick);

        // 瞬时 UI 状态不入档：读档/存档后重置按键边沿与提示计时
        mirrorShiftPrev = false;
        crystalHintCooldown = 0;
        mapKeyPrev = false; mapMPrev = false; mapEPrev = false;
        mapPingTimer = 0; mapPingRoom = -1;
        mapDeniedCooldown = 0;
        lastPingRoom = roomId;
        if (phase != ch3::PH_EXPLORE) mapOpen = false;
    }

    // ========================================================================
    // 查询接口
    // ========================================================================
    bool isFinished() const { return phase == ch3::PH_FINISHED; }
    bool consumeAutoSaveRequest() { bool r = autoSaveRequest; autoSaveRequest = false; return r; }
    int getPhase() const { return phase; }
    int getRoomId() const { return roomId; }
    const char* getRoomCode() const { return ch3::roomDef(roomId).code; }
    const char* getRoomName() const { return ch3::roomDef(roomId).name; }
    double getPx() const { return px; }
    double getPy() const { return py; }
    int getFacing() const { return facing; }
    int getActivePlayerBullets() const { int n = 0; for (size_t i = 0; i < pBullets.size(); ++i) if (pBullets[i].active) n++; return n; }
    int getActiveEnemyBullets() const { int n = 0; for (size_t i = 0; i < eBullets.size(); ++i) if (eBullets[i].active) n++; return n; }
    int getFragments() const { return shardCount; }
    int getShards() const { return shardCount; }
    unsigned int getShardMask() const { return shardMask; }
    double getHp() const { return hp; }
    int getHpInt() const { return hp; }
    int getBossHp() const { return boss.hp; }
    int getBossMaxHp() const { return boss.maxHp; }
    int getSmallKeys() const { return smallKeys; }
    bool hasBigKey() const { return bigKey; }
    bool hasPrismCannon() const { return hasCannon; }
    bool hasMapItem() const { return hasMap; }
    bool hasCompassItem() const { return hasCompass; }
    bool isMapOpen() const { return mapOpen; }
    int getMapPingTimer() const { return mapPingTimer; }
    int getMapPingRoom() const { return mapPingRoom; }
    unsigned int getOpenLocks() const { return openLocks; }
    int getLockTimer() const { return lockTimer; }
    int getLockCooldown() const { return lockCooldown; }
    bool isLocked() const { return lockTargetKind != ch3::LT_NONE; }
    int getLockTargetKind() const { return lockTargetKind; }
    int getLockTargetIndex() const { return lockTargetIndex; }
    int getChainCount() const { return chainCount; }
    int getLockShots() const { return lockShots; }
    int getCutsceneFrame() const { return cutscene.frame; }
    int getCutsceneBeat() const { return cutscene.beat; }
    int getCutsceneLine() const { return cutscene.line; }
    bool isBossDefeated() const { return boss.defeated != 0; }
    int getBossState() const { return boss.state; }
    int getBossPhase() const { return boss.phase; }
    int getRoomStateCount() const { return (int)rooms.size(); }
    bool isRoomCleared(int rid) const { return rid >= 0 && rid < (int)rooms.size() && rooms[rid].cleared; }
    bool isRoomVisited(int rid) const { return rid >= 0 && rid < (int)rooms.size() && rooms[rid].visited; }
    int getEnemyCount() const { return (int)enemies.size(); }
    int getActiveEnemyCount() const { int n = 0; for (size_t i = 0; i < enemies.size(); ++i) if (enemies[i].active) n++; return n; }
    int getEnemyTypeAt(int i) const { return (i >= 0 && i < (int)enemies.size()) ? enemies[i].type : -1; }
    int getEnemyHpAt(int i) const { return (i >= 0 && i < (int)enemies.size()) ? enemies[i].hp : -1; }
    double getEnemyXAt(int i) const { return (i >= 0 && i < (int)enemies.size()) ? enemies[i].x : 0.0; }
    double getEnemyYAt(int i) const { return (i >= 0 && i < (int)enemies.size()) ? enemies[i].y : 0.0; }
    int getPickupCount() const { return (int)pickups.size(); }
    int getCloneCount() const { return (int)clones.size(); }
    bool isRoomChestOpened(int rid) const { return rid >= 0 && rid < (int)rooms.size() && rooms[rid].chestOpened; }
    bool isRoomChestDropped(int rid) const { return rid >= 0 && rid < (int)rooms.size() && rooms[rid].chestDropped; }
    bool isRoomAmbushStarted(int rid) const { return rid >= 0 && rid < (int)rooms.size() && rooms[rid].ambushStarted; }
    int getRoomPlates(int rid) const { return (rid >= 0 && rid < (int)rooms.size()) ? (int)rooms[rid].plates : 0; }
    int getRoomPots(int rid) const { return (rid >= 0 && rid < (int)rooms.size()) ? (int)rooms[rid].pots : 0; }

    // ---- 1A 巨镜 / 1B 水晶机关查询（测试 / QA / 文档用） ---------------------
    const ch3::Ch3MirrorSystem& getMirrors() const { return mirrors; }
    const ch3::Ch3CrystalPuzzle& getCrystals() const { return crystals; }
    int getMirrorState() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->state : -1; }
    int getMirrorTimer() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->timer : 0; }
    int getMirrorTotalTimer() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->totalTimer : 0; }
    double getMirrorDarken() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->darken : 0.0; }
    double getMirrorEyes() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->eyes : 0.0; }
    double getMirrorPunch() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->punch : 0.0; }
    double getMirrorCrack() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->crack : 0.0; }
    double getMirrorShadow() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->shadow : 0.0; }
    double getMirrorEnergy() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->energy : 0.0; }
    double getMirrorReflect() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->reflect : 0.0; }
    double getMirrorNear() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m ? m->near : 0.0; }
    bool isMirrorDone() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m && m->isDone(); }
    bool isMirrorCinematic() const { return mirrors.cinematicActive(); }
    bool isMirrorInRange() const { return mirrors.eventInRange(px, py); }
    bool isMirrorDoorLit() const { const ch3::Ch3Mirror* m = mirrors.eventMirror(); return m && m->doorLit != 0; }
    // 墙镜倒影强度（0 = 左 1 = 右）
    double getWallMirrorNear(int idx) const {
        int n = 0;
        for (int i = 0; i < mirrors.count; ++i) {
            if (mirrors.mirrors[i].mode != ch3::MIRROR_MODE_WALL) continue;
            if (n == idx) return mirrors.mirrors[i].near;
            n++;
        }
        return 0.0;
    }
    int getCrystal20Hits(int idx) const { return (idx >= 0 && idx < ch3::CRYSTAL20_COUNT) ? crystals.nodes[idx].hits : 0; }
    bool isCrystal20Full(int idx) const { return idx >= 0 && idx < ch3::CRYSTAL20_COUNT && crystals.nodes[idx].isFull(); }
    int getCrystal20State(int idx) const { return (idx >= 0 && idx < ch3::CRYSTAL20_COUNT) ? crystals.nodes[idx].state : 0; }
    double getCrystal20Charge(int idx) const { return (idx >= 0 && idx < ch3::CRYSTAL20_COUNT) ? crystals.nodes[idx].charge : 0.0; }
    int getCrystal20IdleTimer(int idx) const { return (idx >= 0 && idx < ch3::CRYSTAL20_COUNT) ? crystals.nodes[idx].idleTimer : 0; }
    bool isCrystal20Draining(int idx) const { return idx >= 0 && idx < ch3::CRYSTAL20_COUNT && crystals.nodes[idx].state == ch3::CRYSTAL_NODE_DRAIN; }
    double getCrystal8Progress() const { return crystals.heartFill01(); }        // 0..1（charge 到达量 / 40）
    int getCrystal8TotalHits() const { return crystals.totalHits(); }           // 0..40（命中数）
    int getCrystal8TotalCharge() const { return crystals.totalChargedHits(); }  // 0..40（已到达）
    bool isCrystal8Full() const { return crystals.heart.full != 0; }
    bool isCrystal8DoorLit() const { return crystals.heart.doorLit != 0; }
    double getCrystal8DoorEnergy() const { return crystals.heart.doorEnergy; }
    double getCrystal8Spin() const { return crystals.heart.spin; }
    int getCrystal8SpinMode() const { return crystals.heart.spinMode; }
    double getCrystal8Split() const { return crystals.heart.split; }
    bool isCrystal8SplitTarget() const { return crystals.heart.splitTarget != 0; }
    bool isCrystal8Solid() const { return crystals.crystal8Solid(); }
    int getCrystalPhotonCount() const {
        int n = 0;
        for (int i = 0; i < ch3::CRYSTAL_MAX_PHOTONS; ++i) if (crystals.photons[i].active) n++;
        return n;
    }
    int getCrystalRetreatPhotonCount() const {
        int n = 0;
        for (int i = 0; i < ch3::CRYSTAL_MAX_PHOTONS; ++i)
            if (crystals.photons[i].active && crystals.photons[i].dir < 0) n++;
        return n;
    }
    int getBeamTimer() const { return beamTimer; }
    double getBossX() const { return boss.x; }
    double getBossY() const { return boss.y; }
    int getBossUntargetable() const { return boss.untargetable; }
    int getBossLaserWarn() const { return boss.laserWarn; }
    int getBossLaserActive() const { return boss.laserActive; }

    // QA 别名（供 tests/ch3_smoke.cpp 等直接使用）
    int qaActiveEnemyCount() const {
        int n = 0;
        for (size_t i = 0; i < enemies.size(); ++i)
            if (enemies[i].active && enemies[i].type != ch3::EN_BUBBLE) n++;
        return n;
    }
    bool qaEnemyInfo(int i, double& x, double& y, int& type, int& hp) const {
        if (i < 0 || i >= (int)enemies.size() || !enemies[i].active) return false;
        x = enemies[i].x; y = enemies[i].y; type = enemies[i].type; hp = enemies[i].hp;
        return true;
    }
    void qaKillAllEnemies(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        qaDefeatEnemies(audio, pm, ft);
    }
    int getMusicScene() const {
        if (phase == ch3::PH_FINISHED) return 4;
        if (phase == ch3::PH_ENDING) return 3;
        if (phase == ch3::PH_DYING) return 2;
        if (phase == ch3::PH_BOSS) return boss.phase >= 2 ? 2 : 1;
        return 0;
    }

    // 抑制"按住未松"的输入边沿：读档 / 暂停恢复 / 干净进房后的首帧，E 与 Shift
    // 都不算新按下。只改非存档运行态（interactWas / mirrorShiftPrev），不写档、不改字节。
    void suppressHeldInput() {
        interactWas = true;
        mirrorShiftPrev = true;
    }

    // 无障碍：REDUCE SHAKE / REDUCE FLASH（运行态，不入档；由 Game::applyAccessibility 调用）。
    // 只影响绘制用的有效 view：震动→0；白闪（探索/HUD、1A/1B、2F DYING/ENDING cutscene）→ /4。
    void setFxAccessibility(bool reduceShake, bool reduceFlash) {
        reduceShakeFlag = reduceShake;
        reduceFlashFlag = reduceFlash;
    }
    bool isReduceShake() const { return reduceShakeFlag; }
    bool isReduceFlash() const { return reduceFlashFlag; }

    // ========================================================================
    // QA / 自检钩子（只影响调试与自动化测试，不改变正常流程）
    // ========================================================================
    void qaSetInvincible(int frames) { qaInvincible = frames; }
    void qaGiveCannon() { hasCannon = true; }
    void qaGiveBigKey() { bigKey = true; }
    void qaGiveMap() { hasMap = true; }
    void qaGiveCompass() { hasCompass = true; }
    void qaSetMapOpen(bool v) { mapOpen = v && phase == ch3::PH_EXPLORE && hasMap; }
    void qaSetMapFlags(bool m, bool c) { hasMap = m; hasCompass = c; }
    void qaSetCompassPing(int frames) { mapPingTimer = frames; mapPingRoom = roomId; }
    void qaResetPingRoom() { lastPingRoom = -1; }
    void qaGiveSmallKeys(int n) { smallKeys = n; }
    void qaSetShards(int mask) {
        shardMask = (unsigned int)mask & 0xFu;
        shardCount = 0; for (int i = 0; i < 4; ++i) if (shardMask & (1u << i)) shardCount++;
    }
    void qaOpenAllLocks() { for (int i = 1; i <= 27; ++i) openLocks |= (1u << i); }
    void qaSetBossHp(int h) { boss.hp = ch3::clampi(h, 0, boss.maxHp); }
    void qaSetBossPhase(int p) { boss.phase = ch3::clampi(p, 0, 2); }
    void qaSetHp(int h) { hp = ch3::clampi(h, 0, maxHp); }
    // QA 布置：直接设置两枚水晶20 的命中 / 到达进度（仅用于截图与基准测试；
    // 真实流程测试请用 Space 射击）。两枚都 20 时由正常 update 触发心脏觉醒。
    void qaSetCrystalProgress(int hitsA, int hitsB, int arrivedA = -1, int arrivedB = -1) {
        hitsA = ch3::clampi(hitsA, 0, ch3::CRYSTAL20_MAX_HITS);
        hitsB = ch3::clampi(hitsB, 0, ch3::CRYSTAL20_MAX_HITS);
        int chA = (arrivedA < 0) ? hitsA : ch3::clampi(arrivedA, 0, ch3::CRYSTAL20_MAX_HITS);
        int chB = (arrivedB < 0) ? hitsB : ch3::clampi(arrivedB, 0, ch3::CRYSTAL20_MAX_HITS);
        crystals.reset();
        int hs[2] = {hitsA, hitsB}; int cs[2] = {chA, chB};
        for (int i = 0; i < 2; ++i) {
            ch3::Ch3CrystalNode& n = crystals.nodes[i];
            n.hits = hs[i]; n.charge = (double)cs[i];
            n.state = (n.hits >= ch3::CRYSTAL20_MAX_HITS) ? ch3::CRYSTAL_NODE_FULL
                     : (n.hits > 0 ? ch3::CRYSTAL_NODE_CHARGING : ch3::CRYSTAL_NODE_IDLE);
            n.idleTimer = 0;
        }
        // 重新在所属房间的干净状态下开始（不在这里直接置 heart.full；让 update 正常触发）
    }
    // QA 布置：把 1A 巨镜直接推进到某个演出状态（仅用于截图 / 性能基准的稳态布置）。
    // state 取 ch3::MirrorState；timer 为状态内帧数。演出逻辑仍由正常 update 推进。
    void qaStageMirror(int state, int timer = 0) {
        ch3::Ch3Mirror* m = mirrors.eventMirror();
        if (!m) return;
        m->resetRuntime();
        if (state <= ch3::MIRROR_IDLE) return;
        m->state = ch3::clampi(state, ch3::MIRROR_APPROACH, ch3::MIRROR_DONE);
        m->timer = ch3::clampi(timer, 0, 400);
        m->near = 1.0; m->reflect = 1.0;
        if (m->state >= ch3::MIRROR_DARKEN) m->darken = ch3::clamp01(m->timer / (double)ch3::MIRROR_DARKEN_FRAMES);
        if (m->state > ch3::MIRROR_DARKEN) m->darken = 1.0;
        if (m->state == ch3::MIRROR_EYES) m->eyes = ch3::clamp01(m->timer / 12.0);
        if (m->state > ch3::MIRROR_EYES) m->eyes = 1.0;
        if (m->state == ch3::MIRROR_PUNCH) {
            m->punch = ch3::clamp01(m->timer / (double)ch3::MIRROR_PUNCH_FRAMES);
            m->crack = (m->timer <= 12) ? 0.0 : ch3::clamp01((m->timer - 12) / 24.0);
        }
        if (m->state > ch3::MIRROR_PUNCH) { m->punch = 1.0; m->crack = 1.0; }
        if (m->state == ch3::MIRROR_SHADOW) m->shadow = ch3::clamp01(m->timer / (double)ch3::MIRROR_SHADOW_FRAMES);
        if (m->state > ch3::MIRROR_SHADOW) m->shadow = 1.0;
        if (m->state == ch3::MIRROR_ENERGY) m->energy = ch3::clamp01(m->timer / (double)ch3::MIRROR_ENERGY_FRAMES);
        if (m->state >= ch3::MIRROR_DONE) {
            m->done = 1; m->doorLit = 1; m->energy = 1.0; m->crack = 1.0; m->shadow = 1.0;
            m->darken = 1.0; m->eyes = 1.0; m->punch = 1.0;
            m->timer = 0; m->totalTimer = ch3::MIRROR_TOTAL_FRAMES;
            openLocks |= (1u << ch3::LB_PAIR_1);
            rooms[ch3::R_1A].cleared = true;
            rooms[ch3::R_1A].extras |= 1u;
        } else {
            // 演出中：近似总计时
            int sum = 0;
            for (int st = ch3::MIRROR_APPROACH; st < m->state; ++st) {
                switch (st) {
                    case ch3::MIRROR_APPROACH: sum += ch3::MIRROR_APPROACH_FRAMES; break;
                    case ch3::MIRROR_DARKEN: sum += ch3::MIRROR_DARKEN_FRAMES; break;
                    case ch3::MIRROR_EYES: sum += ch3::MIRROR_EYES_FRAMES; break;
                    case ch3::MIRROR_PUNCH: sum += ch3::MIRROR_PUNCH_FRAMES; break;
                    case ch3::MIRROR_SHADOW: sum += ch3::MIRROR_SHADOW_FRAMES; break;
                    case ch3::MIRROR_ENERGY: sum += ch3::MIRROR_ENERGY_FRAMES; break;
                    default: break;
                }
            }
            m->totalTimer = sum + m->timer;
        }
    }

    // 用真实的击杀 / 清场逻辑放倒当前房间所有可击杀敌人（含钥匙怪、清场门、落箱），
    // 供 QA 绕过战斗操作直接验证锁钥 / 清场 / 宝箱流程（Bubbles 不受影响）。
    void qaDefeatEnemies(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        for (int i = 0; i < (int)enemies.size(); ++i) {
            if (!enemies[i].active) continue;
            if (enemies[i].type == ch3::EN_BUBBLE) continue;
            enemies[i].hp = 0;
            killEnemy(i, false, audio, pm, ft);
        }
    }

    // 跳过开场醒来演出，直接进入 1A 探索（自检 / 截图用；不改变任何永久状态）。
    void qaSkipIntro() {
        introStarted = true; introDialogueDone = true;
        phase = ch3::PH_EXPLORE; phaseTimer = 0;
        enterRoom(ch3::R_1A, -1);
        roomFade = 0; roomNameTimer = 110;
        basicCooldown = 0;
    }

    // 直接进入 2F Boss 战（正式战斗状态；无登场对话，方便自动化/跳关）。
    void qaSkipToBoss() {
        hasCannon = true; bigKey = true; smallKeys = 2;
        hasMap = true; hasCompass = true; mapOpen = false;
        mapPingTimer = 0; mapPingRoom = -1; lastPingRoom = ch3::R_2F;
        shardMask = 0xFu; shardCount = 4;
        hp = maxHp; invFrames = 0; deadTimer = 0; deadFade = 0;
        roomId = ch3::R_2F; rooms[ch3::R_2F].visited = true;
        phase = ch3::PH_BOSS; phaseTimer = 0; roomTimer = 0; roomFade = 0; roomNameTimer = 0;
        enemies.clear(); pBullets.clear(); eBullets.clear(); pickups.clear(); hazards.clear(); clones.clear();
        clearLock();
        beamTimer = 0;
        px = 400; py = 505; facing = 1;
        boss = ch3::Ch3BossState();
        boss.hp = ch3::BOSS_MAX_HP; boss.maxHp = ch3::BOSS_MAX_HP;
        boss.state = 2; boss.phase = 0; boss.x = 400; boss.y = 225;
        boss.untargetable = 0; boss.invuln = 0; boss.teleportTimer = 720;
        boss.attackTimer = 0; boss.attackPattern = 0; boss.attackStep = 0;
        bossIntroQueued = true; clonesTimer = 0;
        cutscene.reset();
        autoSaveRequest = false;
    }

    // 传送至任意房间（测试 / 截图用）。entry 指定从哪扇门进入（-1 = 房间默认站位）。
    void qaTeleportRoom(int rid, double x = -1, double y = -1, int entryPair = -1) {
        if (rid < 0 || rid >= ch3::ROOM_COUNT) return;
        int prevRoom = roomId;
        if (prevRoom == ch3::R_1B && rid != ch3::R_1B) crystals.onLeaveRoom();
        if (prevRoom == ch3::R_1A && rid != ch3::R_1A && mirrors.cinematicActive()) mirrors.cancelCinematic();
        mirrorShiftPrev = false;
        interactWas = true;   // 干净进房：按住 E 不算按下（与 enterRoom 一致）
        crystalHintCooldown = 0;
        phase = ch3::PH_EXPLORE; phaseTimer = 0; roomId = rid;
        if (rid == ch3::R_1B && prevRoom != ch3::R_1B) crystals.onEnterRoom();
        rooms[rid].visited = true;
        // QA 传送按"干净进入"处理：未清场的伏击房重置伏击状态（正常游玩只能清场后离开）
        if (rid == ch3::R_1J && !rooms[rid].cleared) {
            rooms[rid].ambushStarted = false;
            openLocks &= ~(1u << ch3::LB_PAIR_18);
        }
        if (rid == ch3::R_1D && !rooms[rid].cleared) rooms[rid].ambushStarted = false;
        if (entryPair >= 0) {
            const ch3::Ch3DoorDef* d = ch3::findDoor(rid, entryPair);
            if (d) ch3::doorSpawnPos(*d, px, py);
        } else if (x >= 0 && y >= 0) { px = x; py = y; }
        else { px = ch3::roomDef(rid).startX; py = ch3::roomDef(rid).startY; }
        entryDoorPair = entryPair;
        mapOpen = false; mapPingTimer = 0; mapPingRoom = -1; lastPingRoom = rid;
        roomTimer = 0; roomFade = 0; roomNameTimer = 90;
        deadTimer = 0; deadFade = 0; invFrames = 0; hp = maxHp;
        clearLock(); lockCooldown = 0; lockHeldPrev = false; beamTimer = 0; chainFlash = 0;
        spawnRoomObjects();
        buildHazards();
        facing = 0;
    }

    // 快速把房间标记为已清场（截图 / 测试房间布置用）。
    void qaMarkRoomCleared(int rid) {
        if (rid < 0 || rid >= ch3::ROOM_COUNT) return;
        rooms[rid].cleared = true;
        if (rid == ch3::R_1D) rooms[rid].ambushStarted = true;
        if (rid == ch3::R_1N) { rooms[rid].chestDropped = true; rooms[rid].ambushStarted = true; }
    }

    // ---- 地图 / 罗盘模型（只读；由 draw / update 组装） ----------------------
    void fillMapModel(ch3map::Model& m, const ch3::Ch3View& v) const {
        m = ch3map::Model();
        m.view = &v;
        m.states = rooms.empty() ? nullptr : &rooms[0];
        m.hasMap = hasMap ? 1 : 0;
        m.hasCompass = hasCompass ? 1 : 0;
        m.bossDefeated = (boss.defeated != 0 || phase == ch3::PH_DYING ||
                          phase == ch3::PH_ENDING || phase == ch3::PH_FINISHED) ? 1 : 0;
        m.pingTimer = mapPingTimer;
        ch3map::compute(m);
    }

    // QA：地图/罗盘计算结果的只读查询
    void qaBuildMapModel(ch3map::Model& m) const {
        ch3::Ch3View v; char b[128]; b[0] = 0;
        buildView(v, b, (int)sizeof(b));
        fillMapModel(m, v);
    }
    int qaMapTargetRoom() const { ch3map::Model m; qaBuildMapModel(m); return m.targetRoom; }
    int qaMapTargetKind() const { ch3map::Model m; qaBuildMapModel(m); return m.targetKind; }
    unsigned int qaMapPathMask() const { ch3map::Model m; qaBuildMapModel(m); return m.pathMask; }
    int qaMapMarkMask(int rid) const {
        if (rid < 0 || rid >= ch3::ROOM_COUNT) return 0;
        ch3map::Model m; qaBuildMapModel(m); return m.markMask[rid];
    }
    int qaMapGuideMode() const { ch3map::Model m; qaBuildMapModel(m); return m.guideMode; }
    int qaMapGuideSide() const { ch3map::Model m; qaBuildMapModel(m); return m.guideSide; }
    std::string qaMapGuideLabel() const { ch3map::Model m; qaBuildMapModel(m); return std::string(m.guideLabel ? m.guideLabel : ""); }
    double qaMapGuideX() const { ch3map::Model m; qaBuildMapModel(m); return m.guideX; }
    double qaMapGuideY() const { ch3map::Model m; qaBuildMapModel(m); return m.guideY; }

    // 读取当前帧的底部上下文提示（QA 断言提示文案用；只读，不推进任何状态）。
    std::string qaPrompt() const {
        ch3::Ch3View v;
        char b[160];
        b[0] = 0;
        buildView(v, b, (int)sizeof(b));
        return std::string(b);
    }
    bool qaInteractWas() const { return interactWas; }

    // QA：读取当前 buildView 组装后的有效特效值（默认 vs reduce 对照；只读、不推进状态）。
    void qaFxView(int& outShakeX, int& outShakeY, int& outWhiteFlash,
                  int& outCutFlashWhite, int& outCutShake) const {
        ch3::Ch3View v;
        char b[8];
        b[0] = 0;
        buildView(v, b, (int)sizeof(b));
        outShakeX = v.shakeX;
        outShakeY = v.shakeY;
        outWhiteFlash = v.whiteFlash;
        outCutFlashWhite = v.cutscene ? v.cutscene->flashWhite : 0;
        outCutShake = v.cutscene ? v.cutscene->shake : 0;
    }
    // QA：注入特效探针值（仅用于无障碍缩放断言；不改 gameplay 状态机与时间轴）。
    void qaSetFxProbe(int whiteFlashV, int shakeXv, int shakeYv, int cutFlashWhiteV, int cutShakeV) {
        whiteFlash = whiteFlashV;
        shakeX = shakeXv;
        shakeY = shakeYv;
        cutscene.flashWhite = cutFlashWhiteV;
        cutscene.shake = cutShakeV;
    }

    // ========================================================================
    // 主更新
    // ========================================================================
    void update(const Uint8* keys, AudioEngine& audio, ParticleManager& pm,
                DialogueSystem& dlg, FloatingTextManager& ft) {
        if (phase == ch3::PH_FINISHED) return;

        bool dialogueActive = dlg.isActive();
        dialogueBlocked = dialogueActive;

        // ---- 地图界面输入（TAB / M 开关；E 也可关闭；仅探索阶段） ----
        bool tabNow = keys[SDL_SCANCODE_TAB] != 0;
        bool mNow = keys[SDL_SCANCODE_M] != 0;
        bool eNow = keys[SDL_SCANCODE_E] != 0;
        bool mapToggleEdge = (tabNow && !mapKeyPrev) || (mNow && !mapMPrev);
        bool mapCloseEdge = mapToggleEdge || (eNow && !mapEPrev);
        mapKeyPrev = tabNow; mapMPrev = mNow; mapEPrev = eNow;
        if (phase != ch3::PH_EXPLORE && mapOpen) mapOpen = false;
        // 1A 巨镜演出期间冻结地图开关（避免 TAB 打断 / 暂停演出）
        bool mirrorBusy = (phase == ch3::PH_EXPLORE && roomId == ch3::R_1A && mirrors.cinematicActive());
        if (mirrorBusy && mapOpen) mapOpen = false;
        if (mapOpen) {
            animTimer++;
            if (mapPingTimer > 0) mapPingTimer--;
            lockHeldPrev = false;
            interactWas = eNow;
            mirrorShiftPrev = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
            if (mapCloseEdge) {
                mapOpen = false;
                basicCooldown = std::max(basicCooldown, 6);
                clearLock();
                lockCooldown = std::max(lockCooldown, 4);
                audio.sndPlate();
            }
            return;
        }
        if (mapToggleEdge && phase == ch3::PH_EXPLORE && !dialogueActive && !mirrorBusy) {
            if (hasMap) {
                mapOpen = true;
                mapPingTimer = 0; mapPingRoom = -1;
                basicCooldown = std::max(basicCooldown, 4);
                clearLock(); lockCooldown = std::max(lockCooldown, 6);
                lockHeldPrev = false; interactWas = eNow;
                ft.clear();
                audio.sndMirrorRipple();
                return;
            } else if (mapDeniedCooldown <= 0) {
                mapDeniedCooldown = 80;
                audio.sndDoorDenied();
                ft.spawn((float)px, (float)py - 34.0f, "NO MAP - CHART ROOM HOLDS IT", 255, 220, 150);
            }
        }

        // ---- 全局计时器 ----
        animTimer++;
        if (phase == ch3::PH_INTRO) introTimer++;
        if (invFrames > 0) invFrames--;
        if (qaInvincible > 0) qaInvincible--;
        if (basicCooldown > 0) basicCooldown--;
        if (roomFade > 0) roomFade--;
        if (roomNameTimer > 0) roomNameTimer--;
        if (whiteFlash > 0) whiteFlash = std::max(0, whiteFlash - 14);
        if (shakeTimer > 0) {
            shakeTimer--;
            if (shakeTimer <= 0) { shakeX = 0; shakeY = 0; }
            else { shakeX = (rand() % 9) - 4; shakeY = (rand() % 9) - 4; }
        }
        if (chestShake > 0) chestShake--;
        if (keyFlash > 0) keyFlash--;
        if (itemFlash > 0) itemFlash--;
        if (interactFlash > 0) interactFlash--;
        if (ambushFlash > 0) ambushFlash--;
        if (telepathyPulse > 0) telepathyPulse--;
        if (immuneHintTimer > 0) immuneHintTimer--;
        if (shardPulseTimer > 0) shardPulseTimer--;
        if (deadFade > 0) deadFade = std::max(0, deadFade - 8);
        if (beamTimer > 0) { beamTimer--; beamAge++; }
        if (chainFlash > 0) chainFlash--;
        if (lockCooldown > 0) lockCooldown--;
        if (lockChargeSoundTimer > 0) lockChargeSoundTimer--;
        if (mapDeniedCooldown > 0) mapDeniedCooldown--;
        if (mapPingTimer > 0) mapPingTimer--;

        // 对话 / 过场期间：冻结玩法（动画计时器仍走），并取消按键边沿。
        if (dialogueActive) {
            lockHeldPrev = false;
            interactWas = keys[SDL_SCANCODE_E] != 0;
            mirrorShiftPrev = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
            return;
        }
        // 罗盘：进入仍有未完成目标的房间时，响一声并在 HUD 给出 "COMPASS: ..." 提示
        if (phase == ch3::PH_EXPLORE && hasCompass && roomId != lastPingRoom) {
            lastPingRoom = roomId;
            ch3::Ch3View pv; char pbuf[128]; pbuf[0] = 0;
            buildView(pv, pbuf, (int)sizeof(pbuf));
            ch3map::Model pm; fillMapModel(pm, pv);
            if (pm.markMask[roomId] != 0) {
                mapPingTimer = 90; mapPingRoom = roomId;
                audio.sndPlate();
            }
        }
        if (phase != ch3::PH_BOSS && phase != ch3::PH_DYING && phase != ch3::PH_ENDING) {
            if (deadTimer == 0) roomTimer++;
        } else if (phase == ch3::PH_BOSS && deadTimer == 0) {
            roomTimer++;
        }

        bool shiftNow = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
        // 松开 Shift 即视为释放锁定状态：清除"目标存活后的重锁抑制"与待续锁标记
        // （Boss 僵直 / 转场 / 对话期间 updateLock 不会运行，必须在此统一处理）。
        if (!shiftNow) {
            suppressLock = 0;
            lockChainPending = false;
        }

        switch (phase) {
            case ch3::PH_INTRO:  updateIntro(audio, dlg); break;
            case ch3::PH_EXPLORE: updateExplore(keys, shiftNow, audio, pm, dlg, ft); break;
            case ch3::PH_BOSS:   updateBoss(keys, shiftNow, audio, pm, dlg, ft); break;
            case ch3::PH_DYING:  updateDying(audio, pm, dlg, ft); break;
            case ch3::PH_ENDING: updateEnding(audio, pm, ft); break;
            default: break;
        }
    }

    // ========================================================================
    // 绘制（只读；可重复调用）
    // ========================================================================
    void draw(SDL_Renderer* r, const Font& font) const {
        if (!r) return;
        ch3::Ch3View v;
        char promptBuf[128];
        promptBuf[0] = '\0';
        buildView(v, promptBuf, sizeof(promptBuf));
        if (phase == ch3::PH_FINISHED) {
            ch3cinema::drawFinished(r, v);
        } else if (phase == ch3::PH_BOSS || phase == ch3::PH_DYING) {
            ch3cinema::drawBossScene(r, font, v);
        } else if (phase == ch3::PH_ENDING) {
            ch3cinema::drawCutscene(r, font, v);
        } else {
            ch3art::drawGame(r, font, v);
            if (phase == ch3::PH_EXPLORE) {
                ch3map::Model mm;
                fillMapModel(mm, v);
                if (mapOpen) {
                    ch3map::drawMap(r, font, mm);
                } else {
                    ch3map::drawHud(r, font, mm);
                }
            }
        }
    }

private:
    // ========================================================================
    // 小工具
    // ========================================================================
    static int countBits(unsigned int x) { int n = 0; while (x) { n += (x & 1u); x >>= 1; } return n; }

    // 1A 巨镜提示判定（单一事实源）：IDLE 直接复用触发判定 Ch3Mirror::inInteractRange，
    // 与 update 里启动演出的半径完全一致（不再有 96..108px "看得到提示但按 Shift 无效"环带）；
    // DONE 用同一圆心 / 半径，并限定在镜前合理范围（THE MIRROR IS CRACKED 只近镜显示）。
    bool mirrorPromptVisible(const ch3::Ch3Mirror* m) const {
        if (!m || m->mode != ch3::MIRROR_MODE_EVENT || roomId != m->room) return false;
        if (m->isIdle()) return m->inInteractRange(px, py);
        if (m->isDone()) {
            double dx = px - m->interactX(), dy = py - m->interactY();
            return m->inFrontZone(px, py) &&
                   dx * dx + dy * dy <= m->interactRadius * m->interactRadius;
        }
        return false;
    }

    void startShake(int frames) {
        shakeTimer = frames;
        shakeX = (rand() % 9) - 4;
        shakeY = (rand() % 9) - 4;
    }

    bool isBossTargetable() const {
        return phase == ch3::PH_BOSS && boss.state == 2 && boss.untargetable <= 0 && boss.hp > 0;
    }

    void clearLock() {
        lockTargetKind = ch3::LT_NONE; lockTargetIndex = -1;
        lockTimer = 0; lockChainPending = false; suppressLock = 0;
        lockSearchDelay = 0;
    }

    void cancelLock(AudioEngine& audio, bool playSound) {
        if (lockTargetKind != ch3::LT_NONE && lockTimer > 0 && playSound) audio.sndLockBreak();
        clearLock();
        lockCooldown = std::max(lockCooldown, 6);
    }

    // ========================================================================
    // 视图组装
    // ========================================================================
    void buildView(ch3::Ch3View& v, char* promptBuf, int promptCap) const {
        v.phase = phase; v.animTimer = animTimer; v.roomTimer = roomTimer;
        v.roomId = roomId; v.roomFade = roomFade; v.roomNameTimer = roomNameTimer;
        // 无障碍：减少闪屏 → 白闪 /4；减少震动 → 位移 0（探索/HUD/Boss 的 v.shakeX/Y 由美术 viewport 消费）。
        v.introTimer = introTimer;
        v.whiteFlash = reduceFlashFlag ? (whiteFlash / 4) : whiteFlash;
        v.shakeTimer = shakeTimer;
        v.shakeX = reduceShakeFlag ? 0 : shakeX;
        v.shakeY = reduceShakeFlag ? 0 : shakeY;
        v.fadeAlpha = 0;
        v.px = px; v.py = py; v.facing = facing; v.walkPhase = walkPhase;
        v.invFrames = invFrames; v.hp = hp; v.maxHp = maxHp;
        v.hasCannon = hasCannon ? 1 : 0; v.smallKeys = smallKeys; v.bigKey = bigKey ? 1 : 0;
        v.hasMap = hasMap ? 1 : 0; v.hasCompass = hasCompass ? 1 : 0;
        v.shardMask = shardMask; v.shardCount = shardCount;
        v.openLocks = openLocks;
        v.room = &ch3::roomDef(roomId);
        v.roomState = &rooms[roomId];
        v.enemies = &enemies; v.pBullets = &pBullets; v.eBullets = &eBullets;
        v.pickups = &pickups; v.hazards = &hazards; v.clones = &clones;
        v.boss = &boss;
        // 无障碍：2F DYING/ENDING 的 cutscene 走有效副本（reduce 时 flashWhite/4、shake=0）；默认 OFF 与原件一致。
        cutsceneView = cutscene;
        if (reduceFlashFlag) cutsceneView.flashWhite = cutsceneView.flashWhite / 4;
        if (reduceShakeFlag) cutsceneView.shake = 0;
        v.cutscene = &cutsceneView;
        v.mirrors = &mirrors; v.crystals = &crystals;
        v.chestShake = chestShake; v.keyFlash = keyFlash; v.itemFlash = itemFlash;
        v.interactFlash = interactFlash; v.ambushFlash = ambushFlash;
        v.telepathyPulse = telepathyPulse; v.dialogueBlocked = dialogueBlocked ? 1 : 0;
        v.deadFade = deadFade; v.promptTimer = 0; v.prompt = nullptr;

        // 黑暗强度
        if (roomId == ch3::R_1L) {
            v.darkLevel = 82;
        } else if (roomId == ch3::R_1M) {
            v.darkLevel = 58;
        } else if (roomId == ch3::R_1O) {
            int lit = 0;
            for (size_t i = 0; i < ch3::roomDef(roomId).braziers.size() && i < 31; ++i)
                if (rooms[roomId].pots & (1u << i)) lit++;
            v.litCount = lit;
            v.darkLevel = ch3::clampi(86 - lit * 18, 14, 100);
        } else {
            v.darkLevel = 0;
        }
        if (roomId == ch3::R_1O) {
            int lit = 0;
            for (size_t i = 0; i < ch3::roomDef(roomId).braziers.size() && i < 31; ++i)
                if (rooms[roomId].pots & (1u << i)) lit++;
            v.litCount = lit;
        }

        // 宝箱交互状态
        int cs = chestInteractionState();
        v.nearChest = cs;
        if (phase == ch3::PH_EXPLORE && cs > 0) {
            if (cs == 2) snprintf(promptBuf, promptCap, "BIG KEY REQUIRED - PRISM CANNON");
            else if (cs == 4) {
                int left = 0;
                for (size_t ei = 0; ei < enemies.size(); ++ei)
                    if (enemies[ei].active && enemies[ei].type == ch3::EN_SKULL) left++;
                if (left > 0) snprintf(promptBuf, promptCap, "DEFEAT THE SKULLS - %d LEFT", left);
                else snprintf(promptBuf, promptCap, "DEFEAT THE SKULLS");
            }
            else if (cs == 1) {
                if (roomId == ch3::R_1D) snprintf(promptBuf, promptCap, "[E] OPEN THE BIG CHEST - PRISM CANNON");
                else if (roomId == ch3::R_1N) snprintf(promptBuf, promptCap, "[E] CLAIM THE BIG KEY");
                else if (roomId == ch3::R_1G) snprintf(promptBuf, promptCap, "[E] OPEN CHEST - PALACE MAP + SHARD");
                else if (roomId == ch3::R_1K) snprintf(promptBuf, promptCap, "[E] OPEN CHEST - COMPASS + SHARD");
                else snprintf(promptBuf, promptCap, "[E] OPEN CHEST - ENERGY SHARD");
            } else if (cs == 3) snprintf(promptBuf, promptCap, "EMPTY");
            v.prompt = promptBuf;
        }

        // ---- 1A 巨镜 / 1B 水晶机关专属提示（优先于通用提示） ----
        if (phase == ch3::PH_EXPLORE && !v.prompt && roomId == ch3::R_1A) {
            const ch3::Ch3Mirror* m = mirrors.eventMirror();
            if (mirrorPromptVisible(m)) {
                if (m->isDone()) snprintf(promptBuf, promptCap, "THE MIRROR IS CRACKED");
                else snprintf(promptBuf, promptCap, "[SHIFT] LOOK INTO THE MIRROR");
                v.prompt = promptBuf;
            }
        }
        if (phase == ch3::PH_EXPLORE && !v.prompt && roomId == ch3::R_1B) {
            // 近处水晶20：显示充能进度 / 已满 / 回收中
            for (int i = 0; i < ch3::CRYSTAL20_COUNT; ++i) {
                double dx = px - ch3::CRYSTAL20_X[i], dy = py - ch3::CRYSTAL20_Y;
                if (dx * dx + dy * dy > 118.0 * 118.0) continue;
                const ch3::Ch3CrystalNode& n = crystals.nodes[i];
                if (n.isFull()) snprintf(promptBuf, promptCap, "CRYSTAL 20 IS FULL");
                else if (n.state == ch3::CRYSTAL_NODE_DRAIN) snprintf(promptBuf, promptCap, "ENERGY RECALLED - SHOOT TO REFILL");
                else snprintf(promptBuf, promptCap, "[SPACE] SHOOT THE CRYSTAL - %d / 20", n.hits);
                v.prompt = promptBuf;
                break;
            }
            if (!v.prompt) {
                double dx = px - ch3::CRYSTAL8_X, dy = py - ch3::CRYSTAL8_Y;
                double d2 = dx * dx + dy * dy;
                if (d2 <= 168.0 * 168.0) {
                    if (crystals.heart.full) {
                        if (crystals.heart.splitTarget || crystals.heart.split > 0.05) snprintf(promptBuf, promptCap, "THE HEART MAKES WAY");
                        else if (crystals.heart.doorLit) snprintf(promptBuf, promptCap, "THE HEART IS AWAKE - THE SPAN IS LIT");
                        else snprintf(promptBuf, promptCap, "THE HEART FEEDS THE SPAN");
                    } else {
                        snprintf(promptBuf, promptCap, "FEED BOTH CRYSTALS - THE HEART IS DIM");
                    }
                    v.prompt = promptBuf;
                }
            }
        }

        // 门的上下文提示
        if (phase == ch3::PH_EXPLORE && !v.prompt) {
            const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
            const ch3::Ch3RoomState& rs = rooms[roomId];
            for (size_t i = 0; i < rd.doors.size(); ++i) {
                const ch3::Ch3DoorDef& d = rd.doors[i];
                if (!ch3::doorTriggerHit(d, px, py, 16.0)) continue;
                if (ch3::doorPassable(roomId, d, rs, openLocks)) continue;
                if (ch3::ambushSealsDoor(roomId, d.pairId, rs)) snprintf(promptBuf, promptCap, "THE DOORS ARE SEALED - DEFEAT THE STALFOS");
                else if (roomId == ch3::R_2F) snprintf(promptBuf, promptCap, "THE MIRROR HOLDS THE DOOR");
                else if (d.lock == ch3::DL_SMALL_KEY) snprintf(promptBuf, promptCap, smallKeys > 0 ? "TOUCH TO UNLOCK - SMALL KEY" : "LOCKED - SMALL KEY REQUIRED");
                else if (d.lock == ch3::DL_BIG_KEY) snprintf(promptBuf, promptCap, bigKey ? "TOUCH TO UNLOCK - BIG KEY" : "LOCKED - BIG KEY REQUIRED");
                else if (d.lock == ch3::DL_ONE_WAY) snprintf(promptBuf, promptCap, "ONE-WAY MIRROR - NO WAY BACK");
                else snprintf(promptBuf, promptCap, "%s", sealedDoorHint(roomId, d.pairId));
                v.prompt = promptBuf;
                break;
            }
        }
        if (phase == ch3::PH_EXPLORE && !v.prompt) {
            const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
            if (rd.telepathy && !rooms[roomId].telepathyUsed) {
                for (size_t i = 0; i < rd.props.size(); ++i) {
                    if (rd.props[i].type != ch3::PROP_TELEPATHY) continue;
                    double dx = px - rd.props[i].x, dy = py - rd.props[i].y;
                    if (dx * dx + dy * dy < 56.0 * 56.0) { snprintf(promptBuf, promptCap, "STEP ON THE ECHO TILE"); v.prompt = promptBuf; }
                    break;
                }
            }
        }
        // 交互物上下文提示：让玩家知道"什么能互动、怎么互动、物品做什么"。
        // 优先级：伏击/红镜卫/1O 关键信息 > 近处可踩/可拾取/可射物 > 兜底提示。
        if (phase == ch3::PH_EXPLORE && !v.prompt) {
            const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
            const ch3::Ch3RoomState& rs = rooms[roomId];
            // helper: nearest active key-bearer / red Eyegore / pickup
            double kd2 = 1e18, kx = 0, ky = 0;
            double rd2 = 1e18;
            double shardD2 = 1e18, keyD2 = 1e18;
            for (size_t i = 0; i < enemies.size(); ++i) {
                const ch3::Ch3Enemy& e = enemies[i];
                if (!e.active || e.type == ch3::EN_BUBBLE) continue;
                double dx = px - e.x, dy = py - e.y, d2 = dx * dx + dy * dy;
                if (e.keyBearer && d2 < kd2) { kd2 = d2; kx = e.x; ky = e.y; }
                if (e.type == ch3::EN_RED_EYEGORE && d2 < rd2) rd2 = d2;
            }
            for (size_t i = 0; i < pickups.size(); ++i) {
                const ch3::Ch3Pickup& p = pickups[i];
                if (!p.active) continue;
                double dx = px - p.x, dy = py - p.y, d2 = dx * dx + dy * dy;
                if (p.kind == ch3::PICK_SHARD && d2 < shardD2) shardD2 = d2;
                if (p.kind == ch3::PICK_KEY && d2 < keyD2) keyD2 = d2;
            }
            (void)kx; (void)ky;

            if (roomId == ch3::R_1J && rs.ambushStarted && !rs.cleared) {
                snprintf(promptBuf, promptCap, "DEFEAT THE STALFOS TO OPEN THE WAY");
                v.prompt = promptBuf;
            } else if (roomId == ch3::R_2D && !rs.cleared) {
                if (rd2 < 1e17) snprintf(promptBuf, promptCap, "CRIMSON EYEGORES ONLY FEAR THE PRISM CANNON");
                else snprintf(promptBuf, promptCap, "DEFEAT EVERY ENEMY TO OPEN THE WAY");
                v.prompt = promptBuf;
            } else if (roomId == ch3::R_1O) {
                // 近处火盆/持钥匙金镜卫优先；否则按暗度/钥匙状态给目标提示
                double bd2 = 1e18; int bi = -1;
                for (size_t i = 0; i < rd.braziers.size() && i < 31; ++i) {
                    if (rs.pots & (1u << i)) continue;
                    double dx = px - rd.braziers[i].x, dy = py - rd.braziers[i].y, d2 = dx * dx + dy * dy;
                    if (d2 < bd2) { bd2 = d2; bi = (int)i; }
                }
                if (kd2 < 92.0 * 92.0) snprintf(promptBuf, promptCap, "THE GILDED EYEGORE HOLDS A KEY");
                else if (bi >= 0 && bd2 < 64.0 * 64.0) snprintf(promptBuf, promptCap, "[SPACE] SHOOT THE BRAZIER");
                else if (v.litCount < 4) snprintf(promptBuf, promptCap, "[SPACE] LIGHT THE BRAZIERS - %d / 4", v.litCount);
                else if (kd2 < 1e17) snprintf(promptBuf, promptCap, "THE GILDED EYEGORE HOLDS A KEY");
                if (promptBuf[0]) v.prompt = promptBuf;
            }

            // (a) 近处可踩物：暴露的隐藏开关 / 地砖 / 桥板 / 2B-2C 镜纹地板 / 1N 地砖
            if (!v.prompt) {
                for (size_t i = 0; i < rd.plates.size() && !v.prompt; ++i) {
                    const ch3::Ch3PlateDef& p = rd.plates[i];
                    double dx = px - p.x, dy = py - p.y, d2 = dx * dx + dy * dy;
                    if (p.style == ch3::PL_UNDER_POT) {
                        if (p.potIndex < 0 || !(rs.pots & (1u << p.potIndex))) continue;
                        if (rs.plates & (1u << i)) continue;
                        if (d2 < 48.0 * 48.0) {
                            snprintf(promptBuf, promptCap, "STEP ON THE SWITCH");
                            v.prompt = promptBuf;
                        }
                    } else if (p.style == ch3::PL_FLOOR) {
                        if (rs.plates & (1u << i)) continue;
                        if (d2 < 58.0 * 58.0) {
                            snprintf(promptBuf, promptCap, "STEP ON THE FLOOR TILE");
                            v.prompt = promptBuf;
                        }
                    } else if (p.style == ch3::PL_BRIDGE) {
                        if (rs.plates & (1u << i)) continue;
                        if (d2 < 54.0 * 54.0) {
                            snprintf(promptBuf, promptCap, "STEP ON THE DARK BRIDGE SLAB");
                            v.prompt = promptBuf;
                        }
                    } else if (p.style == ch3::PL_MIRROR_GLYPH && roomId != ch3::R_1N) {
                        if (rs.plates & (1u << i)) continue;
                        if (d2 < 56.0 * 56.0) {
                            snprintf(promptBuf, promptCap, roomId == ch3::R_2B ? "STEP ON A FLOOR PLATE" : "STEP ON A FLOOR GLYPH");
                            v.prompt = promptBuf;
                        }
                    }
                }
            }
            if (!v.prompt && roomId == ch3::R_1N) {
                double dx = px - 400.0, dy = py - 370.0, d2 = dx * dx + dy * dy;
                if (d2 < 56.0 * 56.0) {
                    if (rs.cleared && !rs.chestDropped) snprintf(promptBuf, promptCap, "STEP ON THE TILE TO DROP THE CHEST");
                    else if (!rs.cleared) snprintf(promptBuf, promptCap, "CLEAR THE ROOM TO UNLOCK THE TILE");
                    if (promptBuf[0]) v.prompt = promptBuf;
                }
            }

            // (b) 近处拾取物：碎片 / 小钥匙 / 大钥匙（宝箱旁已由 E 提示覆盖）
            if (!v.prompt && shardD2 < 84.0 * 84.0) {
                snprintf(promptBuf, promptCap, "ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN");
                v.prompt = promptBuf;
            }
            if (!v.prompt && keyD2 < 52.0 * 52.0) {
                snprintf(promptBuf, promptCap, "SMALL KEY - OPENS A SMALL-KEY DOOR");
                v.prompt = promptBuf;
            }

            // (c) 近处罐子：手持钥匙罐 / 藏开关罐 / 普通罐
            if (!v.prompt) {
                double best = 1e18; int bi = -1;
                for (size_t i = 0; i < rd.pots.size() && i < 31; ++i) {
                    if (rs.pots & (1u << i)) continue;
                    double dx = px - rd.pots[i].x, dy = py - rd.pots[i].y, d2 = dx * dx + dy * dy;
                    if (d2 < best) { best = d2; bi = (int)i; }
                }
                if (bi >= 0 && best < 46.0 * 46.0) {
                    const ch3::Ch3PotDef& p = rd.pots[bi];
                    if (p.drop == 2) snprintf(promptBuf, promptCap, "SHOOT THE URN - A KEY LIES WITHIN");
                    else if (p.hidesSwitch >= 0) snprintf(promptBuf, promptCap, "SHOOT THE URN - A SWITCH LIES BELOW");
                    else snprintf(promptBuf, promptCap, "SHOOT THE URN");
                    v.prompt = promptBuf;
                }
            }

            // (d) 近处未点火盆（1O 已处理，其他房间兜底）
            if (!v.prompt && roomId != ch3::R_1O) {
                for (size_t i = 0; i < rd.braziers.size() && i < 31; ++i) {
                    if (rs.pots & (1u << i)) continue;
                    double dx = px - rd.braziers[i].x, dy = py - rd.braziers[i].y;
                    if (dx * dx + dy * dy < 64.0 * 64.0) { snprintf(promptBuf, promptCap, "[SPACE] SHOOT THE BRAZIER"); v.prompt = promptBuf; break; }
                }
            }

            // (e) 近处持钥匙金镜卫 / 赤镜卫 / 2E 清场目标
            if (!v.prompt && kd2 < 92.0 * 92.0) {
                snprintf(promptBuf, promptCap, "THE GILDED EYEGORE HOLDS A KEY");
                v.prompt = promptBuf;
            }
            if (!v.prompt && rd2 < 110.0 * 110.0) {
                snprintf(promptBuf, promptCap, "CRIMSON EYEGORES ONLY FEAR THE PRISM CANNON");
                v.prompt = promptBuf;
            }
            if (!v.prompt && roomId == ch3::R_2E && !rs.cleared) {
                snprintf(promptBuf, promptCap, "DEFEAT EVERY ENEMY TO OPEN THE WAY");
                v.prompt = promptBuf;
            }
            // 仅兜底：无近处提示时给"四块地砖"的轻提示（不揭示正确砖）；正确砖已踩开锁后不再提示
            if (!v.prompt && roomId == ch3::R_2B && !rs.cleared &&
                !(openLocks & (1u << ch3::LB_PAIR_24))) {
                snprintf(promptBuf, promptCap, "TEST THE FLOOR PLATES - ONE OPENS THE WAY");
                v.prompt = promptBuf;
            }
            if (!v.prompt && roomId == ch3::R_2C && !rs.cleared &&
                !(openLocks & (1u << ch3::LB_PAIR_25))) {
                snprintf(promptBuf, promptCap, "TEST THE FLOOR GLYPHS - ONE OPENS THE WAY");
                v.prompt = promptBuf;
            }
        }

        // 锁定视图
        bool mirrorSeq = (phase == ch3::PH_EXPLORE && roomId == ch3::R_1A && mirrors.cinematicActive());
        v.lock.held = (lockHeldPrev && !mirrorSeq) ? 1 : 0;
        v.lock.hasCannon = hasCannon ? 1 : 0;
        v.lock.timer = lockTimer; v.lock.cooldown = lockCooldown;
        v.lock.targetKind = lockTargetKind; v.lock.targetIndex = lockTargetIndex;
        v.lock.chain = (chainFlash > 0 && lockTargetKind != ch3::LT_NONE) ? 1 : 0;
        v.lock.chainFlash = chainFlash;
        v.lock.search = (!mirrorSeq && lockHeldPrev && hasCannon && lockTargetKind == ch3::LT_NONE && !suppressLock && lockCooldown <= 0) ? 1 : 0;
        v.lock.suppressed = suppressLock ? 1 : 0;
        v.lock.active = lockTargetKind != ch3::LT_NONE ? 1 : 0;
        v.lock.x = lockX; v.lock.y = lockY;
        TargetInfo ti;
        if (resolveLockTarget(lockTargetKind, lockTargetIndex, ti) && ti.valid) {
            v.lock.x = ti.x; v.lock.y = ti.y;
            v.lock.targetHp = ti.hp; v.lock.targetMaxHp = ti.maxHp;
            v.lock.targetName = ti.name;
            v.lock.targetIsEcho = ti.isEcho ? 1 : 0;
        } else {
            v.lock.targetName = "";
        }

        // 光束视图
        v.beam.active = beamTimer > 0 ? 1 : 0;
        v.beam.timer = beamTimer; v.beam.age = beamAge;
        v.beam.x0 = beamX0; v.beam.y0 = beamY0; v.beam.x1 = beamX1; v.beam.y1 = beamY1;
        v.beam.kind = 0; v.beam.targetKind = beamTargetKind; v.beam.targetIndex = beamTargetIndex;
        v.beam.chain = beamChain; v.beam.power = beamPower;

        // 过场字幕
        v.cutsceneSpeaker = nullptr; v.cutsceneText = nullptr; v.cutsceneChars = -1;
        if (phase == ch3::PH_ENDING) {
            const CutLine* lines = cutLines();
            for (int i = 0; i < CUT_LINE_COUNT; ++i) {
                if (cutscene.line == i && cutscene.frame >= lines[i].start && cutscene.frame < lines[i].end) {
                    const char* txt = lines[i].text;
                    int len = (int)strlen(txt);
                    int chars = cutscene.lineAge * 2 + 1;
                    if (chars > len) chars = len;
                    v.cutsceneSpeaker = lines[i].speaker == 1 ? "MIRROR BRYSSA" : (lines[i].speaker == 2 ? "BRYSSA" : "MARTHA");
                    v.cutsceneText = txt;
                    v.cutsceneChars = chars;
                    break;
                }
            }
        }
    }

    // 宝箱可交互状态：0 无 / 1 可开 / 2 需要大钥匙 / 3 已开 / 4 先打骷髅
    int chestInteractionState() const {
        if (phase != ch3::PH_EXPLORE) return 0;
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        if (!rd.chest.present) return 0;
        double dx = px - rd.chest.x, dy = py - rd.chest.y;
        double d2 = dx * dx + dy * dy;
        bool inRange = d2 <= 78.0 * 78.0;
        if (roomId == ch3::R_1D) {
            if (rooms[roomId].chestOpened) return inRange ? 3 : 0;
            if (!inRange) return 0;
            if (!bigKey) return 2;
            if (rooms[roomId].ambushStarted && !rooms[roomId].cleared) return 4;
            return 1;
        }
        if (roomId == ch3::R_1N) {
            if (!rooms[roomId].cleared || !rooms[roomId].chestDropped) return 0;
            if (rooms[roomId].chestOpened) return inRange ? 3 : 0;
            return inRange ? 1 : 0;
        }
        if (roomId == ch3::R_1C || roomId == ch3::R_1G || roomId == ch3::R_1K) {
            if (rooms[roomId].chestOpened) return inRange ? 3 : 0;
            return inRange ? 1 : 0;
        }
        return 0;
    }

    // ========================================================================
    // 碰撞 / 移动
    // ========================================================================
    bool canStand(double x, double y) const {
        if (x < ch3::PLAY_L || x > ch3::PLAY_R || y < ch3::PLAY_T || y > ch3::PLAY_B) return false;
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        for (size_t i = 0; i < rd.solids.size(); ++i)
            if (ch3::circleHitsRect(x, y, ch3::PLAYER_RADIUS, rd.solids[i])) return false;
        for (size_t i = 0; i < rd.pits.size(); ++i)
            if (ch3::circleHitsRect(x, y, ch3::PLAYER_RADIUS, rd.pits[i])) return false;
        // 1B 水晶机关：两枚水晶20 常驻挡路；水晶8 未分裂 / 聚合完成时挡路。
        // 若玩家在聚合瞬间恰好站在水晶8 内，允许朝外逃逸（避免卡死）。
        if (roomId == ch3::R_1B) {
            if (crystals.crystal20Blocks(x, y, ch3::PLAYER_RADIUS)) return false;
            if (crystals.crystal8Blocks(x, y, ch3::PLAYER_RADIUS)) {
                if (crystals.crystal8Overlap(px, py, ch3::PLAYER_RADIUS)) {
                    double dNew2 = (x - ch3::CRYSTAL8_X) * (x - ch3::CRYSTAL8_X) + (y - ch3::CRYSTAL8_Y) * (y - ch3::CRYSTAL8_Y);
                    double dOld2 = (px - ch3::CRYSTAL8_X) * (px - ch3::CRYSTAL8_X) + (py - ch3::CRYSTAL8_Y) * (py - ch3::CRYSTAL8_Y);
                    if (dNew2 <= dOld2 + 1e-6) return false;
                } else {
                    return false;
                }
            }
        }
        return true;
    }

    bool enemyCanStand(double x, double y, double r) const {
        if (x < ch3::PLAY_L + 8 || x > ch3::PLAY_R - 8 || y < ch3::PLAY_T + 8 || y > ch3::PLAY_B - 8) return false;
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        for (size_t i = 0; i < rd.solids.size(); ++i)
            if (ch3::circleHitsRect(x, y, r, rd.solids[i])) return false;
        for (size_t i = 0; i < rd.pits.size(); ++i)
            if (ch3::circleHitsRect(x, y, r, rd.pits[i])) return false;
        return true;
    }

    bool pointBlocked(double x, double y) const {
        if (x < ch3::PLAY_L - 4 || x > ch3::PLAY_R + 4 || y < ch3::PLAY_T - 4 || y > ch3::PLAY_B + 4) return true;
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        for (size_t i = 0; i < rd.solids.size(); ++i) if (rd.solids[i].contains(x, y)) return true;
        for (size_t i = 0; i < rd.pits.size(); ++i) if (rd.pits[i].contains(x, y)) return true;
        return false;
    }

    void movePlayer(double dx, double dy) {
        if (dx != 0.0 && canStand(px + dx, py)) px += dx;
        if (dy != 0.0 && canStand(px, py + dy)) py += dy;
    }

    void movePlayerInput(const Uint8* keys) {
        bool up = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
        bool down = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
        bool left = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
        bool right = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];
        double mx = 0.0, my = 0.0;
        if (up) my -= 1.0; if (down) my += 1.0;
        if (left) mx -= 1.0; if (right) mx += 1.0;
        if (mx == 0.0 && my == 0.0) return;
        double l = std::sqrt(mx * mx + my * my);
        mx /= l; my /= l;
        movePlayer(mx * ch3::WALK_SPEED, my * ch3::WALK_SPEED);
        if (std::fabs(mx) > std::fabs(my)) facing = (mx > 0 ? 3 : 2);
        else facing = (my > 0 ? 0 : 1);
        walkPhase += 0.36;
    }

    // ========================================================================
    // 房间进入 / 对象生成
    // ========================================================================
    void enterRoom(int targetRoom, int entryPair) {
        // 1B 水晶机关：离房清零半途充能；旧 1A 演出被异常中断时复位（正常流程不会发生）
        if (roomId == ch3::R_1B && targetRoom != ch3::R_1B) crystals.onLeaveRoom();
        if (roomId == ch3::R_1A && targetRoom != ch3::R_1A && mirrors.cinematicActive()) mirrors.cancelCinematic();
        roomId = targetRoom;
        if (targetRoom == ch3::R_1B) crystals.onEnterRoom();
        mirrorShiftPrev = false;
        interactWas = true;   // 进房后按住 E 不算按下（防进房首帧误触宝箱 / 交互）
        crystalHintCooldown = 0;
        mapOpen = false;
        lastPingRoom = -1;   // 真实过门后由 update 的罗盘检查触发一次进入提示
        roomTimer = 0; roomFade = 18; roomNameTimer = 100;
        entryDoorPair = entryPair;
        clearLock(); lockCooldown = 0; lockHeldPrev = false; beamTimer = 0; chainFlash = 0;
        enemies.clear(); pBullets.clear(); eBullets.clear(); pickups.clear(); hazards.clear(); clones.clear();
        basicCooldown = 0;
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        rooms[roomId].visited = true;
        if (entryPair >= 0) {
            const ch3::Ch3DoorDef* d = ch3::findDoor(roomId, entryPair);
            if (d) {
                ch3::doorSpawnPos(*d, px, py);
                switch (d->side) {
                    case ch3::SIDE_N: facing = 0; break;
                    case ch3::SIDE_S: facing = 1; break;
                    case ch3::SIDE_W: facing = 3; break;
                    case ch3::SIDE_E: facing = 2; break;
                    default: facing = 0; break;
                }
            } else { px = rd.startX; py = rd.startY; }
        } else { px = rd.startX; py = rd.startY; }
        spawnRoomObjects();
        buildHazards();
    }

    int enemyMaxHp(int type) const {
        switch (type) {
            case ch3::EN_POPO: return 3;
            case ch3::EN_STALFOS: return 4;
            case ch3::EN_EYEGORE: return 6;
            case ch3::EN_RED_EYEGORE: return 8;
            case ch3::EN_BUBBLE: return 999;
            case ch3::EN_SKULL: return 2;
            default: return 3;
        }
    }

    ch3::Ch3Enemy makeEnemy(const ch3::Ch3EnemySpawnDef& s) {
        ch3::Ch3Enemy e;
        e.type = s.type; e.x = s.x; e.y = s.y; e.homeX = s.x; e.homeY = s.y;
        e.hp = enemyMaxHp(s.type); e.maxHp = e.hp;
        e.keyBearer = s.keyBearer; e.plate = s.plate; e.group = s.group;
        e.spawnDelay = s.delay;
        e.targetable = (s.type == ch3::EN_BUBBLE) ? 0 : 1;
        e.awake = (s.type == ch3::EN_EYEGORE || s.type == ch3::EN_RED_EYEGORE) ? 0 : 1;
        e.state = 0; e.stateTimer = 0; e.facing = 0; e.phase = 0.0;
        e.fireTimer = 60 + (int)(ch3::hashU((unsigned)(enemyIdCounter * 37 + 11)) % 70);
        e.id = ++enemyIdCounter;
        e.active = 1;
        if (s.type == ch3::EN_BUBBLE) { e.hp = 999; e.targetable = 0; e.awake = 1; }
        if (s.type == ch3::EN_RED_EYEGORE) { e.hp = 8; e.maxHp = 8; }
        return e;
    }

    void spawnGroup(int group) {
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        for (size_t i = 0; i < rd.spawns.size(); ++i) {
            if (rd.spawns[i].group != group) continue;
            ch3::Ch3Enemy e = makeEnemy(rd.spawns[i]);
            enemies.push_back(e);
        }
    }

    void addPickup(int kind, double x, double y, int value) {
        ch3::Ch3Pickup p;
        p.x = x; p.y = y; p.kind = kind; p.value = value; p.timer = 0;
        p.active = 1; p.bobSeed = (int)(ch3::hashU((unsigned)(pickups.size() * 13 + 5)) % 628);
        pickups.push_back(p);
    }

    void spawnRoomObjects() {
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        ch3::Ch3RoomState& rs = rooms[roomId];
        enemies.clear(); pBullets.clear(); eBullets.clear(); pickups.clear(); clones.clear();

        // ---- 敌人 ----
        if (!rs.cleared) {
            if (roomId == ch3::R_1D) {
                for (size_t i = 0; i < rd.spawns.size(); ++i)
                    if (rd.spawns[i].group == 0) enemies.push_back(makeEnemy(rd.spawns[i]));
                if (rs.ambushStarted) spawnGroup(2);
            } else if (roomId == ch3::R_1J) {
                // 伏击组由 triggerAmbush1J() 生成
            } else {
                for (size_t i = 0; i < rd.spawns.size(); ++i) {
                    if (rd.spawns[i].group != 0) continue;
                    if (rd.spawns[i].keyBearer && rs.keyDropped) continue;
                    enemies.push_back(makeEnemy(rd.spawns[i]));
                }
            }
        }

        // ---- 1P 基座碎片 ----
        if (rd.floorShard && !(shardMask & (1u << 3))) {
            addPickup(ch3::PICK_SHARD, rd.floorShardX, rd.floorShardY, 3);
        }

        // ---- 已掉落的钥匙拾取物 ----
        if (rs.keyDropped && !rs.keyPicked) {
            double kx = 0, ky = 0;
            bool found = false;
            if (roomId == ch3::R_1M) {
                for (size_t i = 0; i < rd.pots.size(); ++i) {
                    if (rd.pots[i].drop == 2) { kx = rd.pots[i].x; ky = rd.pots[i].y; found = true; break; }
                }
            } else if (roomId == ch3::R_1O) {
                for (size_t i = 0; i < rd.spawns.size(); ++i) {
                    if (rd.spawns[i].keyBearer) { kx = rd.spawns[i].x; ky = rd.spawns[i].y; found = true; break; }
                }
            }
            if (found) addPickup(ch3::PICK_KEY, kx, ky, 1);
        }
    }

    void buildHazards() {
        hazards.clear();
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        for (size_t t = 0; t < rd.tracks.size(); ++t) {
            const ch3::Ch3BallTrack& tr = rd.tracks[t];
            double xa = std::min(tr.x0, tr.x1), xb = std::max(tr.x0, tr.x1);
            double span = xb - xa;
            if (span < 20.0) continue;
            int cnt = std::max(1, tr.count);
            for (int k = 0; k < cnt; ++k) {
                double travel = std::fmod(roomTimer * std::fabs(tr.speed) + (tr.phase + (double)k / (double)cnt) * span, span);
                if (travel < 0) travel += span;
                double x = (tr.speed >= 0.0) ? (xa + travel) : (xb - travel);
                ch3::Ch3Hazard h;
                h.x = x; h.y = tr.y; h.r = tr.radius; h.kind = tr.giant ? 1 : 0;
                h.angle = std::fmod(roomTimer * 0.07 * (tr.speed >= 0.0 ? 1.0 : -1.0) + k * 1.3, 6.2831853);
                h.active = 1;
                hazards.push_back(h);
            }
        }
    }

    // ========================================================================
    // 过场字幕表 / 过场状态驱动（定义在 Boss 段）
    // ========================================================================
    static const CutLine* cutLines() {
        static const CutLine t[CUT_LINE_COUNT] = {
            {  18, 116, 1, "You're still here." },
            { 126, 226, 2, "I'm still here." },
            { 238, 372, 1, "Then go... before the mirror remembers you." },
            { 386, 520, 3, "Bryssa! Can you see me?" },
            { 534, 602, 2, "Martha." },
            { 616, 752, 3, "Take my hand!" }
        };
        return t;
    }

    // ========================================================================
    // 交互：罐子 / 火盆 / 宝箱 / 碎片 / 伤害 / 死亡
    // ========================================================================
    void breakPot(int idx, AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        ch3::Ch3RoomState& rs = rooms[roomId];
        if (idx < 0 || idx >= (int)rd.pots.size()) return;
        if (rs.pots & (1u << idx)) return;
        rs.pots |= (1u << idx);
        const ch3::Ch3PotDef& p = rd.pots[idx];
        audio.sndPot();
        pm.spawnWhiteParticle(p.x, p.y, 0, -0.6, 16);
        pm.spawnWhiteParticle(p.x - 6, p.y, -0.8, -0.3, 6);
        pm.spawnWhiteParticle(p.x + 6, p.y, 0.8, -0.5, 6);
        if (p.drop == 1) {
            addPickup(ch3::PICK_HEART, p.x, p.y, 1);
        } else if (p.drop == 2) {
            rs.keyDropped = true; rs.keyPicked = false;
            addPickup(ch3::PICK_KEY, p.x, p.y, 1);
            ft.spawn((float)p.x, (float)p.y - 18.0f, "A KEY!", 255, 224, 150);
        }
        if (p.hidesSwitch >= 0) {
            ft.spawn((float)p.x, (float)p.y - 18.0f, "A SWITCH", 255, 224, 150);
            audio.sndPlate();
        }
        if (p.drop == 0 && p.hidesSwitch < 0 && (idx % 3) == 0) {
            // 部分罐子掉一颗心，保证续航（确定性）
            addPickup(ch3::PICK_HEART, p.x, p.y, 1);
        }
    }

    void lightBrazier(int idx, AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        ch3::Ch3RoomState& rs = rooms[roomId];
        if (idx < 0 || idx >= (int)rd.braziers.size()) return;
        if (rs.pots & (1u << idx)) return;
        rs.pots |= (1u << idx);
        audio.sndTorch();
        pm.spawnWhiteParticle(rd.braziers[idx].x, rd.braziers[idx].y, 0, -1.0, 18);
        startShake(4);
        int lit = 0;
        for (size_t i = 0; i < rd.braziers.size() && i < 31; ++i) if (rs.pots & (1u << i)) lit++;
        ft.spawn((float)rd.braziers[idx].x, (float)rd.braziers[idx].y - 22.0f, "LIT", 255, 220, 150);
        if (lit >= (int)rd.braziers.size()) ft.spawn(400.0f, 220.0f, "THE DARK RECEDES", 180, 240, 255);
    }

    void collectShard(int idx, AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        if (idx < 0 || idx >= 4) return;
        if (shardMask & (1u << idx)) return;
        shardMask |= (1u << idx);
        shardCount = countBits(shardMask);
        hp = std::min(maxHp, hp + 2);
        invFrames = std::max(invFrames, 24);
        audio.sndShard();
        audio.sndShardPulse();
        whiteFlash = 90;
        startShake(18);
        shardPulseTimer = 46; shardPulseX = px; shardPulseY = py;
        for (size_t i = 0; i < eBullets.size(); ++i) eBullets[i].active = 0;
        for (size_t i = 0; i < enemies.size(); ++i) {
            ch3::Ch3Enemy& e = enemies[i];
            if (!e.active) continue;
            if (e.type == ch3::EN_BUBBLE) { e.stunTimer = 120; e.vx = (e.x - px) * 0.02; e.vy = (e.y - py) * 0.02; }
            else { e.stunTimer = 90; }
        }
        pm.spawnGreenParticle(px, py, 0, 0, 36);
        ft.spawn((float)px, (float)py - 24.0f, "ENERGY TRIGGER SHARD", 255, 224, 150);
        ft.spawn((float)px, (float)py - 50.0f, "+2 HP - PURGE BOLTS - STUN", 180, 250, 220);
        if (shardCount >= 4) ft.spawn(400.0f, 250.0f, "RESONANCE 4 / 4", 255, 230, 160);
        autoSaveRequest = true;
    }

    void spawnHeartBurst(double x, double y, int n, FloatingTextManager& ft) {
        (void)ft;
        for (int i = 0; i < n; ++i) {
            double a = 2.0 * ch3::PI * i / std::max(1, n) + 0.4;
            addPickup(ch3::PICK_HEART, x + std::cos(a) * 18.0, y + std::sin(a) * 12.0, 1);
        }
    }

    void damagePlayer(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
        if (qaInvincible > 0 || invFrames > 0) return;
        if (phase == ch3::PH_DYING || phase == ch3::PH_ENDING || phase == ch3::PH_FINISHED) return;
        hp -= 1;
        invFrames = ch3::INVULN_FRAMES;
        audio.sndPlayerHit();
        pm.spawnRedParticle(px, py, 0, -1.0, 22);
        startShake(12);
        if (hp <= 0) {
            hp = 0;
            deadTimer = 55; deadFade = 255;
            clearLock(); beamTimer = 0; chainFlash = 0;
            eBullets.clear(); pBullets.clear();
            audio.sndMirrorShatter();
            if (phase == ch3::PH_BOSS) ft.spawn((float)px, (float)py - 26.0f, "THE MIRROR TAKES YOU", 255, 126, 140);
            else ft.spawn((float)px, (float)py - 26.0f, "FALLEN", 255, 132, 142);
        }
    }

    void respawnAtCheckpoint(AudioEngine& audio, ParticleManager& pm, DialogueSystem& dlg, FloatingTextManager& ft) {
        (void)audio; (void)pm; (void)dlg; (void)ft;
        deadTimer = 0;
        hp = maxHp;
        invFrames = 150;
        clearLock(); lockCooldown = 0; lockHeldPrev = false; beamTimer = 0; chainFlash = 0;
        eBullets.clear(); pBullets.clear(); pickups.clear(); clones.clear();
        ch3::Ch3RoomState& rs = rooms[roomId];
        if (!rs.cleared) {
            if (roomId == ch3::R_1J) {
                rs.ambushStarted = false;
                openLocks &= ~(1u << ch3::LB_PAIR_18);
            } else if (roomId == ch3::R_1D) {
                rs.ambushStarted = false;
            }
        }
        roomTimer = 0;
        spawnRoomObjects();
        buildHazards();
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        if (entryDoorPair >= 0) {
            const ch3::Ch3DoorDef* d = ch3::findDoor(roomId, entryDoorPair);
            if (d) ch3::doorSpawnPos(*d, px, py);
            else { px = rd.startX; py = rd.startY; }
        } else {
            px = rd.startX; py = rd.startY;
        }
        facing = 0;
        roomFade = 26;
    }

    // ========================================================================
    // 锁定：目标解析 / 搜索 / 开炮
    // ========================================================================
    bool resolveEnemyTarget(int idx, TargetInfo& out) const {
        if (idx < 0 || idx >= (int)enemies.size()) { out.valid = false; return false; }
        const ch3::Ch3Enemy& e = enemies[idx];
        if (!e.active || e.hp <= 0 || !e.targetable || e.type == ch3::EN_BUBBLE || e.spawnDelay > 0) { out.valid = false; return false; }
        double dx = e.x - px, dy = e.y - py;
        if (dx * dx + dy * dy > (double)ch3::LOCK_RANGE * ch3::LOCK_RANGE) { out.valid = false; return false; }
        out.kind = ch3::LT_ENEMY; out.index = idx; out.x = e.x; out.y = e.y;
        out.hp = e.hp; out.maxHp = e.maxHp; out.isEcho = false; out.valid = true;
        switch (e.type) {
            case ch3::EN_POPO: out.name = "MIRROR POPO"; break;
            case ch3::EN_STALFOS: out.name = "MIRROR STALFOS"; break;
            case ch3::EN_EYEGORE: out.name = e.keyBearer ? "GILDED EYEGORE" : "MIRROR EYEGORE"; break;
            case ch3::EN_RED_EYEGORE: out.name = "CRIMSON EYEGORE"; break;
            case ch3::EN_SKULL: out.name = "MIRROR SKULL"; break;
            default: out.name = "ECHO"; break;
        }
        return true;
    }

    bool resolveCloneTarget(int idx, TargetInfo& out) const {
        if (idx < 0 || idx >= (int)clones.size()) { out.valid = false; return false; }
        const ch3::Ch3Clone& c = clones[idx];
        if (!c.active || c.timer <= 0) { out.valid = false; return false; }
        double dx = c.x - px, dy = c.y - py;
        if (dx * dx + dy * dy > (double)ch3::LOCK_RANGE * ch3::LOCK_RANGE) { out.valid = false; return false; }
        out.kind = ch3::LT_CLONE; out.index = idx; out.x = c.x; out.y = c.y;
        out.hp = 1; out.maxHp = 1; out.isEcho = true; out.name = "ECHO"; out.valid = true;
        return true;
    }

    bool resolveLockTarget(int kind, int index, TargetInfo& out) const {
        out.valid = false; out.kind = kind; out.index = index;
        if (kind == ch3::LT_ENEMY) return resolveEnemyTarget(index, out);
        if (kind == ch3::LT_BOSS) {
            if (!isBossTargetable()) return false;
            out.x = boss.x; out.y = boss.y; out.hp = boss.hp; out.maxHp = boss.maxHp;
            out.isEcho = false; out.name = "MIRROR BRYSSA"; out.valid = true;
            return true;
        }
        if (kind == ch3::LT_CLONE) return resolveCloneTarget(index, out);
        return false;
    }

    bool findExploreLockTarget(TargetInfo& out) const {
        // 最近的有效敌人；平手时偏好面朝方向的敌人。
        double bestScore = 1e30; int bestIdx = -1;
        double fdx = 0, fdy = 0;
        if (facing == 0) fdy = 1; else if (facing == 1) fdy = -1; else if (facing == 2) fdx = -1; else fdx = 1;
        for (size_t i = 0; i < enemies.size(); ++i) {
            TargetInfo t;
            if (!resolveEnemyTarget((int)i, t)) continue;
            double dx = t.x - px, dy = t.y - py;
            double dist = std::sqrt(dx * dx + dy * dy);
            double score = dist;
            if (dist > 1.0) {
                double dot = (dx * fdx + dy * fdy) / dist;
                score -= dot * 36.0;
            }
            if (score < bestScore) { bestScore = score; bestIdx = (int)i; }
        }
        if (bestIdx < 0) return false;
        return resolveEnemyTarget(bestIdx, out);
    }

    bool findBossLockTarget(TargetInfo& out) const {
        // 真身可锁时优先真身；潜镜时锁最近的镜分身。
        if (isBossTargetable()) {
            out.kind = ch3::LT_BOSS; out.index = 0; out.x = boss.x; out.y = boss.y;
            out.hp = boss.hp; out.maxHp = boss.maxHp; out.isEcho = false;
            out.name = "MIRROR BRYSSA"; out.valid = true;
            return true;
        }
        double best = 1e30; int bi = -1;
        for (size_t i = 0; i < clones.size(); ++i) {
            TargetInfo t;
            if (!resolveCloneTarget((int)i, t)) continue;
            double dx = t.x - px, dy = t.y - py;
            double d = dx * dx + dy * dy;
            if (d < best) { best = d; bi = (int)i; }
        }
        if (bi < 0) return false;
        return resolveCloneTarget(bi, out);
    }

    bool findLockTarget(TargetInfo& out) const {
        if (phase == ch3::PH_BOSS) return findBossLockTarget(out);
        return findExploreLockTarget(out);
    }

    void startLockOn(const TargetInfo& t, bool wasChain, AudioEngine& audio) {
        lockTargetKind = t.kind; lockTargetIndex = t.index;
        lockTimer = 0; lockX = t.x; lockY = t.y;
        lockTargetHp = t.hp; lockTargetMaxHp = t.maxHp;
        lockChargeSoundTimer = 0;
        lockChainPending = false;
        suppressLock = 0;
        if (wasChain) {
            chainCount++;
            chainFlash = 20;
            audio.sndPrismChain();
        }
        audio.sndPrismLock();
    }

    // 开炮：命中/击杀/AoE/连锁判定（explore 与 boss 共用）
    void firePrismAt(const TargetInfo& t, bool shiftNow, AudioEngine& audio,
                     ParticleManager& pm, FloatingTextManager& ft, DialogueSystem& dlg) {
        lockShots++;
        double ang = std::atan2(t.y - py, t.x - px);
        beamX0 = px + std::cos(ang) * 16.0; beamY0 = py + std::sin(ang) * 16.0;
        beamX1 = t.x; beamY1 = t.y;
        beamTimer = 22; beamAge = 0;
        beamTargetKind = t.kind; beamTargetIndex = t.index;
        beamChain = lockChainPending ? 1 : 0;
        beamPower = 100;
        lockTargetKind = ch3::LT_NONE; lockTargetIndex = -1; lockTimer = 0;
        lockCooldown = ch3::LOCK_COOLDOWN;
        audio.sndPrismFire();
        startShake(16);
        // 开炮瞬间只做克制的边缘闪光（原 55 → 全屏白 121α 会盖住光束/命中/场景；3渲2 画面需保持可读）
        whiteFlash = std::max(whiteFlash, 18);

        bool targetDied = false;
        if (t.kind == ch3::LT_ENEMY) {
            int idx = t.index;
            if (idx >= 0 && idx < (int)enemies.size() && enemies[idx].active) {
                // 目标必杀（含赤镜卫）
                enemies[idx].hp = 0;
                targetDied = true;
                killEnemy(idx, true, audio, pm, ft);
            }
            // 溅射：命中点 48px 内的其他可标记敌人受 2 点伤害
            for (size_t i = 0; i < enemies.size(); ++i) {
                if ((int)i == idx) continue;
                ch3::Ch3Enemy& e = enemies[i];
                if (!e.active || e.type == ch3::EN_BUBBLE || e.spawnDelay > 0) continue;
                double dx = e.x - t.x, dy = e.y - t.y;
                if (dx * dx + dy * dy < 48.0 * 48.0) {
                    e.hp -= 2;
                    e.flashTimer = 6;
                    if (e.type == ch3::EN_EYEGORE || e.type == ch3::EN_RED_EYEGORE) {
                        if (!e.awake) { e.awake = 1; e.state = 1; e.stateTimer = 30; }
                    }
                    if (e.hp <= 0) { e.hp = 0; killEnemy((int)i, true, audio, pm, ft); }
                }
            }
        } else if (t.kind == ch3::LT_CLONE) {
            int idx = t.index;
            if (idx >= 0 && idx < (int)clones.size() && clones[idx].active) {
                clones[idx].active = 0;
                pm.spawnWhiteParticle(clones[idx].x, clones[idx].y, 0, -0.5, 22);
                audio.sndMirrorShatter();
                ft.spawn((float)clones[idx].x, (float)clones[idx].y - 16.0f, "ECHO SHATTERED", 200, 220, 255);
                targetDied = true;
            }
        } else if (t.kind == ch3::LT_BOSS) {
            targetDied = (boss.hp <= 0);
            damageBoss(ch3::BOSS_PRISM_DAMAGE, audio, pm, ft, dlg, targetDied);
            targetDied = (boss.defeated != 0);
        }

        // 冲击点周围：打碎罐子 / 点亮火盆 / 清理弹幕
        const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
        ch3::Ch3RoomState& rs = rooms[roomId];
        if (roomId != ch3::R_2F) {
            for (size_t i = 0; i < rd.pots.size(); ++i) {
                if (rs.pots & (1u << i)) continue;
                double dx = rd.pots[i].x - t.x, dy = rd.pots[i].y - t.y;
                if (dx * dx + dy * dy < 42.0 * 42.0) breakPot((int)i, audio, pm, ft);
            }
            for (size_t i = 0; i < rd.braziers.size(); ++i) {
                if (rs.pots & (1u << i)) continue;
                double dx = rd.braziers[i].x - t.x, dy = rd.braziers[i].y - t.y;
                if (dx * dx + dy * dy < 52.0 * 52.0) lightBrazier((int)i, audio, pm, ft);
            }
        }
        for (size_t i = 0; i < eBullets.size(); ++i) {
            double dx = eBullets[i].x - t.x, dy = eBullets[i].y - t.y;
            if (dx * dx + dy * dy < 64.0 * 64.0) eBullets[i].active = 0;
        }
        audio.sndPrismImpact();

        // 连锁：目标死亡且 Shift 仍按住 → 自动锁下一个；目标存活 → 需松开重按
        if (targetDied && shiftNow && phase != ch3::PH_DYING && phase != ch3::PH_ENDING) {
            lockChainPending = true;
            suppressLock = 0;
            // 给一点快速再锁定冷却，避免同帧立刻锁到新目标
            lockCooldown = std::min(lockCooldown, 22);
        } else {
            lockChainPending = false;
            suppressLock = targetDied ? 0 : 1;
        }
    }

    // 锁定状态机（explore / boss 通用）
    void updateLock(bool shiftNow, AudioEngine& audio, ParticleManager& pm,
                    FloatingTextManager& ft, DialogueSystem& dlg) {
        bool shiftEdge = shiftNow && !lockHeldPrev;
        (void)shiftEdge;

        if (!hasCannon) {
            if (shiftNow && !lockHeldPrev) {
                audio.sndDoorDenied();
                ft.spawn((float)px, (float)py - 28.0f, "PRISM CANNON REQUIRED", 255, 200, 140);
            }
            clearLock();
            lockHeldPrev = shiftNow;
            return;
        }

        // 1) 已有锁定目标：校验 / 蓄力 / 开炮
        if (lockTargetKind != ch3::LT_NONE) {
            TargetInfo t;
            if (!resolveLockTarget(lockTargetKind, lockTargetIndex, t)) {
                // 目标消失（死亡 / 潜镜 / 消失）
                bool wasBoss = (lockTargetKind == ch3::LT_BOSS);
                clearLock();
                lockTimer = 0;
                if (shiftNow && !suppressLock) {
                    lockChainPending = true;
                    lockCooldown = std::min(lockCooldown, wasBoss ? 0 : 6);
                }
            } else {
                lockX = t.x; lockY = t.y; lockTargetHp = t.hp; lockTargetMaxHp = t.maxHp;
                if (!shiftNow) {
                    cancelLock(audio, true);
                } else {
                    lockTimer++;
                    if (lockTimer < ch3::LOCK_FRAMES && lockTimer % 24 == 0) audio.sndPrismTick();
                    if (lockTimer >= ch3::LOCK_FRAMES) {
                        bool chainNow = lockChainPending;
                        firePrismAt(t, shiftNow, audio, pm, ft, dlg);
                        if (chainNow) chainFlash = 14;
                    }
                }
            }
        }

        // 2) 无目标：按下 / 搜索 / 连锁自动锁定
        if (lockTargetKind == ch3::LT_NONE && lockCooldown <= 0) {
            if (!shiftNow) {
                lockChainPending = false;
                suppressLock = 0;
                lockSearchDelay = 0;
            } else if (!suppressLock) {
                TargetInfo t;
                bool canSearch = lockChainPending || lockHeldPrev || shiftNow;
                if (canSearch && findLockTarget(t)) {
                    bool wasChain = lockChainPending;
                    lockChainPending = false;
                    startLockOn(t, wasChain, audio);
                } else {
                    // 按住 Shift 搜索：若没有目标，保持 held，等待新目标出现
                    lockSearchDelay = 1;
                }
            }
        }
        lockHeldPrev = shiftNow;
    }

    // ========================================================================
    // 探索：更新
    // ========================================================================
    void updateIntro(AudioEngine& audio, DialogueSystem& dlg) {
        phaseTimer++;
        if (!introStarted) {
            introStarted = true;
            dlg.queueDialogue("Bryssa", "Bryssa Kane. Flight code... Huntress-4.");
            dlg.queueDialogue("Bryssa", "Wisp? ...Wisp!");
            dlg.queueDialogue("Bryssa", "Dead air. Figures. Black glass... a palace with no doors. Get up.");
            dlg.start();
            audio.sndBryssaTalk();
            return;
        }
        if (!introDialogueDone) {
            introDialogueDone = true;
            phaseTimer = 0;
        }
        if (phaseTimer > 46) {
            enterRoom(ch3::R_1A, -1);
            phase = ch3::PH_EXPLORE;
            phaseTimer = 0;
            roomNameTimer = 120;
            roomFade = 26;
            basicCooldown = 0;
        }
    }

    // 其余成员方法定义（探索 / Boss / 过场）——仍在本类作用域内。
#include "ch3_glass_palace_explore.inc"
#include "ch3_glass_palace_boss.inc"
};
