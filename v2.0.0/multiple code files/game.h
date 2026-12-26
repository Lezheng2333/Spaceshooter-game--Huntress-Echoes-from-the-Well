#pragma once

#include "font.h"
#include "renderer.h"
#include "audio.h"

class FloatingTextManager;
class ParticleManager;
class TrainingPlane;
class Ch2Trainer;
class NightElf;
class BulletManager;
class Ch1ShockwaveManager;
class Ch1AlienManager;
class Ch1Boss;
class ChapterManager;
class Ch1Background;
class Ch2SphereBoss;
class Ch2Background;
class Ch2DanmakuManager;
class Ch2AlienManager;
class UIRenderer;
class MenuStateMachine;

#include "audio.h"
#include "bullets.h"
#include "constants.h"
#include "dialogue.h"
#include "floating_text.h"
#include "font.h"
#include "particles.h"
#include "player.h"
#include "renderer.h"
#include "types.h"
#include "ch1/ch1_aliens.h"
#include "ch2/ch2_hud.h"
#include "save_menu.h"
#include "save_system.h"
#include "ui_style.h"
#include <cstring>
#include <cstdlib>
#include <map>

// ============== Game 类 ==============

enum GamePhase { PHASE_PLAY, PHASE_BOSS_INTRO, PHASE_BOSS_FIGHT, PHASE_BOSS_PHASE2, PHASE_BOSS_DEFEAT };

// Chapter 2 scripted flow state machine (normal play):
// GATE → CORRIDOR → SPHERE → CHASE → LAB → BOSS → ENDED
// C2_ENDING 追加在末尾：旧存档的 ch2Flow 数值 (0..7) 保持不变。
enum Ch2Flow { C2_GATE, C2_CORRIDOR, C2_SPHERE, C2_CHASE, C2_LAB, C2_BOSS, C2_ENDED, C2_AIRLOCK, C2_ENDING };

class Game {
    Renderer& renderer;
    AudioEngine& audio;
    Font font;

    TrainingPlane trainingPlane;
    Ch2Trainer ch2Trainer;
    NightElf nightElf;
    Player* player;
    BulletManager bulletMgr;
    Ch1AlienManager alienMgr;
    ParticleManager particleMgr;
    Ch1ShockwaveManager shockwaveMgr;
    Ch1Boss boss;
    FloatingTextManager floatingTextMgr;
    NarrationSystem narration;
    DialogueSystem dialogueSys;
    ChapterManager chapterMgr;

    SDL_Texture* shakeTex;

    // Core state
    GamePhase phase;
    int score;
    int baseHP;
    int difficultyTimer;
    bool paused;
    bool gameOver;
    bool aimAssistOn;
    bool reduceShakeOn, reduceFlashOn;   // 无障碍（运行态；持久化在 settings.dat，不入存档 payload）
    bool inNarration;
    bool ch1DialogueDone;
    bool bossPhase2DialogueTriggered;
    bool triggeredScores[256];
    int baseFireTimer;
    int lastScore;
    bool pauseHistoryFocused;
    bool enemiesEnabled;

    // Screens
    bool atStartScreen, atTestSelect, atChapterSelect, atOptionScreen, atSoundMenu;
    bool optionFromPause;
    bool optionJustEntered;
    bool startJustEntered;   // 进入主菜单的第一帧吸收按住的键（从暂停/结算返回时不会误触 PLAY）

    // Menu state
    int startMenuSelection, testScoreSelection, chapterSelection, menuSelection;
    int pauseMenuSelection, optionCursor;
    int testChapterSelection;
    bool testAtChapterSelect;

    // Countdown
    int countdown, countdownFrame;

    // Sound menu cursor
    int soundCursor;

    // Ch1Boss defeat sequence
    int bossDefeatTimer, defeatAlienTimer, defeatReturnTimer, defeatFWTimer;
    int defeatMCDelay, defeatFadeTimer;
    bool missionCompleteShown, missionComplete;
    int mcMenuSelection;
    bool mcUpWas, mcDownWas, mcEnterWas;   // 结算菜单边沿（第三/四章与 Ch2 共用）

    // Chapter unlock tracking
    bool isNormalPlay;

    // Ch2 energy barrier (right wall only)
    int wallFlashTimer;
    int wallContactY;      // Y position where plane touched the barrier
    int wallAnimFrame;     // animates lightning/sparks while touching

    // Ch2 enemy systems
    static const int CH2_TRAINER_MAX_HP = 3;
    static const int NIGHTELF_MAX_HP = 5;
    static const int NIGHTELF_UPGRADE_SWAP_FRAME = 180;
    static const int NIGHTELF_UPGRADE_SEQUENCE_END = 300;
    double ch2PlayerHP; bool ch2GameOver;
    Ch2AlienManager ch2AlienMgr;
    Ch2DanmakuManager dmMgr;
    int dmFireCooldown;    // player fire cooldown in side-scroll mode
    Ch2SphereBoss sphereBoss;
    bool sphereBossActive;
    NightElfEnergy nightElfEnergy;
    int playerHitCount;
    int tripleBeepCounter;
    Ch2PulseSystem pulseSystem;
    Ch2SkillOrb skillOrb;
    bool pulseOrbDropped; // first danmaku has dropped the orb
    bool shiftWas;        // Shift key edge detection
    bool shiftJustPressed; // true for one frame when Shift first pressed
    bool pulseTutorialActive;   // transient modal; never serialized
    bool pulseTutorialEnterWas; // transient enter edge for the modal
    bool nightElfInfoPopupActive;   // NightElf 升级后的技能介绍弹窗（纯运行时）
    bool nightElfInfoPopupEnterWas; // 弹窗确认键边沿，避免按住 Enter 自动关闭

    // Ch2 scripted flow state machine
    int ch2Flow;
    int ch2PhaseTimer;    // generic per-flow timer
    int ch2FadeTimer;     // white scene-transition fade (0=off, 1..29 active)
    bool ch2GateInitDone;
    bool ch2LabInitDone;
    Ch2GateScene gateScene;
    Ch2LabScene labScene;
    Ch2AggregatrixBoss aggregatrixBoss;
    Ch2Wingman wingman;               // 布丽莎驾驶教练机作为僚机（Boss 战演出）
    Ch2EndingCutscene endingCutscene; // 第二章结尾过场：假胜利/异常/黑洞/外逃/失去/归航（纯画面）
    bool ch2EndingStarted;
    // Chapter 3 / 4 rough playable modules（自包含；Game 只负责调度/存档/旁白）
    Ch3GlassPalace ch3Scene;
    Ch4Nest ch4Scene;
    bool ch3EpilogueStarted;
    bool ch4EpilogueStarted;
    int labUpgradeState;  // 0=approach, 1=upgrading animation, 2=done
    int labUpgradeTimer;
    bool ch2EpilogueStarted;          // 过场已交接的一次性标记（沿用旧名，存档 v7 兼容；Ch2 已无独立旁白）
    // Ch2 scripted dialogue one-shot flags
    bool dGateQueued, dMoonwellQueued, dCorridorQueued, dSphereIntroQueued, dSphereActQueued;
    bool dChaseQueued, dOrbQueued, dPulseQueued, dLabQueued, dUpgradeQueued;
    bool dBossWarnQueued, dBossEnrageQueued;

    // Voice-over (narration / dialogue dubbing)
    int voiceLang;            // 0=中文 (default), 1=English, 2=OFF (letter pops only)
    std::map<uint32_t, std::string> voicePaths[2];  // [0]=zh [1]=en: hash → rel path (voice_manifest.txt)
    int lastNarrationPage;    // current narration page already voiced
    uint32_t lastDialogueHash;// hash of the dialogue line already voiced
    bool currentLineVoiced;   // current dialogue line has a real voice clip

    // Timing
    Uint32 lastTime;

    // ==== 存档系统（Save / Load）====
    SaveMenu saveMenu;
    SaveMeta slotMeta[SaveSystem::SLOT_COUNT];
    GameSettings settings;
    bool atSaveLoadScreen;     // 存档/读档/文件浏览器界面
    bool saveMenuFromPause;    // true=从暂停菜单进入（返回时回到暂停菜单）
    bool pendingAutoSave;      // 章节开始 / Ch2 流程段落切换时写 AUTO 槽
    // ---- 存档反馈 / 自动存档重试 / 读档回滚（全部运行态，不入档）----
    static const int SAVE_SUCCESS_HOLD_FRAMES = 54;   // 保存成功后 GAME SAVED 状态条停留帧数（0.9s）
    int saveSuccessHold;       // >0：保存成功后留在保存界面的剩余帧数（结束时自动返回）
    bool autoSaveFailed;       // AUTO 写盘失败：HUD 飘字 + 暂停页告警；pendingAutoSave 保留待重试
    int autoSaveRetryCooldown; // AUTO 失败后的重试间隔（帧）
    int autoSaveFailFlash;     // 失败飘字再次提示的倒计时
    std::string autoSavePathOverride;  // [仅 --selftest] 覆盖 AUTO 写入路径，用于验证失败分支
    double lastSaveMs, autoSaveMs;     // 最近一次手动 / AUTO 写盘耗时（诊断，不入档）
    // ---- BGM 上下文连续性观测（A3；运行态不入档）----
    // 记录 game.h 发给 audio.h 的 BGM 开关"上升沿"次数：这些上升沿正是
    // setCh3Bgm/setCutsceneMusic 的 reset 与 Ch2 模式切换的 resetMusicState 触发点。
    // 暂停子菜单往返（OPTIONS/SOUND/SAVE/LOAD 返回）不应让它们增加。
    int bgmRiseCh2, bgmRiseCh3, bgmRiseCutscene;
    bool bgmPrevCh2, bgmPrevCh3, bgmPrevCutscene;
    bool bgmLastCh2, bgmLastCh3, bgmLastCutscene, bgmLastStart, bgmLastMuted, bgmLastPausedSubmenu;
    uint32_t playFrames;       // 本局帧数（存档信息用）
    bool bkspWas;              // 文件浏览器返回上级目录的边沿检测
    bool devMode;              // --test：显示隐藏的 TEST 入口（[DORMANT — 仅开发构建]）
    int pendingSaveAction;     // 确认框待执行动作：0=无 1=存槽位 2=读槽位 3=另存路径 4=读文件
    int pendingSlot;
    std::string pendingPath;

    // Edge detection helpers for menus
    bool upWas, downWas, enterWas, escWas, leftWas, rightWas;
    bool pUpWas, pDownWas, pEnterWas, pLeftWas, pRightWas;   // 暂停菜单（改成员变量：读档后需要复位）
    bool f2Was;                // F2: CRT 后处理开关（纯视觉，不入档）
    int autoSpawnPhase;    // 0=idle,1=spawnW1(3),2=fightW1,3=spawnW2(5),4=fightW2,5=wave3,6=danmaku+done
    int autoSpawnQueued;   // aliens left to spawn in current spawning phase
    int autoSpawnTimer;    // countdown frames to next spawn (0.2s=12)
    int autoSpawnWave3Reinf;  // wave3 reinforcement rounds done (0-4)
    int autoSpawnScoreBase;   // score when auto-spawn activated (for kill counting across all waves)
    int autoSpawnAliveLast;   // alive+queued snapshot for delta escape detection
    int autoSpawnKillsLast;   // kills snapshot for delta
    int lastShockwaveLevel;

    // Ch1Background (per chapter, persistent)
    Ch1Background* background;
    Ch2Background* sideBg;

public:
    Game(Renderer& r, AudioEngine& a, SDL_Window*, bool dev = false)
        : renderer(r), audio(a),
          player(&trainingPlane), shakeTex(nullptr),
          phase(PHASE_PLAY), score(0), baseHP(10), difficultyTimer(0),
          paused(false), gameOver(false), aimAssistOn(false), reduceShakeOn(false), reduceFlashOn(false), inNarration(false), ch1DialogueDone(false), bossPhase2DialogueTriggered(false), baseFireTimer(0), lastScore(-1), pauseHistoryFocused(false), enemiesEnabled(false),
          atStartScreen(true), atTestSelect(false), atChapterSelect(false),
          atOptionScreen(false), atSoundMenu(false), optionFromPause(false), optionJustEntered(true),
          startJustEntered(true),
          startMenuSelection(0), testScoreSelection(0), chapterSelection(0), menuSelection(0),
          pauseMenuSelection(0), optionCursor(0), testChapterSelection(0), testAtChapterSelect(true),
          countdown(-1), countdownFrame(0), soundCursor(0),
          bossDefeatTimer(0), defeatAlienTimer(0), defeatReturnTimer(0), defeatFWTimer(0),
          defeatMCDelay(0), defeatFadeTimer(0),
          missionCompleteShown(false), missionComplete(false), mcMenuSelection(0),
          mcUpWas(false), mcDownWas(false), mcEnterWas(false),
          isNormalPlay(false),
          wallFlashTimer(0), wallContactY(0), wallAnimFrame(0),
          ch2PlayerHP(3.0), ch2GameOver(false),
          ch2AlienMgr(ch2PlayerHP, ch2GameOver), dmMgr(ch2PlayerHP, ch2GameOver),
          dmFireCooldown(0), sphereBossActive(false), playerHitCount(0), tripleBeepCounter(0),
          pulseOrbDropped(false), shiftWas(true), shiftJustPressed(false),
          pulseTutorialActive(false), pulseTutorialEnterWas(false),
          nightElfInfoPopupActive(false), nightElfInfoPopupEnterWas(false),
          ch2Flow(C2_GATE), ch2PhaseTimer(0), ch2FadeTimer(0),
          ch2GateInitDone(false), ch2LabInitDone(false),
          labUpgradeState(0), labUpgradeTimer(0), ch2EpilogueStarted(false), ch2EndingStarted(false),
          ch3EpilogueStarted(false), ch4EpilogueStarted(false),
          dGateQueued(false), dMoonwellQueued(false), dCorridorQueued(false),
          dSphereIntroQueued(false), dSphereActQueued(false),
          dChaseQueued(false), dOrbQueued(false), dPulseQueued(false),
          dLabQueued(false), dUpgradeQueued(false),
          dBossWarnQueued(false), dBossEnrageQueued(false),
          voiceLang(0), lastNarrationPage(-1), lastDialogueHash(0), currentLineVoiced(false),
          lastTime(0),
          atSaveLoadScreen(false), saveMenuFromPause(false), pendingAutoSave(false),
          saveSuccessHold(0), autoSaveFailed(false), autoSaveRetryCooldown(0), autoSaveFailFlash(0),
          lastSaveMs(0.0), autoSaveMs(0.0),
          bgmRiseCh2(0), bgmRiseCh3(0), bgmRiseCutscene(0),
          bgmPrevCh2(false), bgmPrevCh3(false), bgmPrevCutscene(false),
          bgmLastCh2(false), bgmLastCh3(false), bgmLastCutscene(false),
          bgmLastStart(false), bgmLastMuted(false), bgmLastPausedSubmenu(false),
          playFrames(0), bkspWas(false), devMode(dev), pendingSaveAction(0), pendingSlot(0),
          upWas(false), downWas(false), enterWas(false), escWas(false),
          leftWas(false), rightWas(false),
          pUpWas(false), pDownWas(false), pEnterWas(false), pLeftWas(false), pRightWas(false),
          f2Was(false),
          autoSpawnPhase(0), autoSpawnQueued(0), autoSpawnTimer(0),
          autoSpawnWave3Reinf(0), autoSpawnScoreBase(0),
          autoSpawnAliveLast(0), autoSpawnKillsLast(0),
          lastShockwaveLevel(0),
          background(nullptr), sideBg(nullptr) {
        boss.setConfig(&chapterMgr.getConfig().bossConfig);
        background = new Ch1Background(chapterMgr.getConfig());
        sideBg = new Ch2Background();
        loadVoiceManifest();
        loadSettings();
        // QA / verifier 像素探针：环境变量临时覆盖无障碍开关（不写 settings.dat；不设时按设置文件）。
        if (const char* e = getenv("HUNTRESS_REDUCE_SHAKE")) reduceShakeOn = (atoi(e) != 0);
        if (const char* e = getenv("HUNTRESS_REDUCE_FLASH")) reduceFlashOn = (atoi(e) != 0);
        applyAccessibility();
        buildStartMenu();
    }

    // 启动时恢复 OPTIONS 设置（瞄准辅助 / 语音语言 / 音量与 EQ / 无障碍 REDUCE SHAKE·FLASH）
    void loadSettings() {
        settings.load();
        aimAssistOn = (settings.aimAssist != 0);
        voiceLang = settings.voiceLang;
        reduceShakeOn = (settings.reduceShake != 0);
        reduceFlashOn = (settings.reduceFlash != 0);
        audio.setSoundState(settings.bgm, settings.sfx, settings.eqLow, settings.eqMid, settings.eqHigh);
        applyAccessibility();
    }

    // 设置变更后写回磁盘（原子写）；失败时在 OPTIONS/SOUND/暂停页显示 SETTINGS SAVE FAILED
    bool storeSettings() {
        settings.aimAssist = aimAssistOn ? 1 : 0;
        settings.voiceLang = voiceLang;
        settings.reduceShake = reduceShakeOn ? 1 : 0;
        settings.reduceFlash = reduceFlashOn ? 1 : 0;
        settings.bgm = audio.getBgmVolume();
        settings.sfx = audio.getSfxVolume();
        settings.eqLow = audio.getEqLow();
        settings.eqMid = audio.getEqMid();
        settings.eqHigh = audio.getEqHigh();
        bool ok = settings.save();
        if (!ok) {
            fprintf(stderr, "[settings] failed to write %s\n", SaveSystem::settingsPath().c_str());
            saveMenu.setStatus("SETTINGS SAVE FAILED", SaveMenu::ST_ERROR);
        }
        return ok;
    }

    // 无障碍：把 REDUCE SHAKE / REDUCE FLASH 应用到各章节模块（纯运行态，不改存档/时间轴/事件/音频）。
    //   · Ch3：buildView 有效 view 缩放（v.shakeX/Y=0、whiteFlash/4、cutscene 副本 flashWhite/4 + shake=0）
    //   · Ch4：震屏位移归零、白闪 alpha×0.35（环破/井壳/救援/结算/顶层 flashTimer）
    //   · Ch2 Boss：击败演出整屏爆闪 alpha×0.35；Ch1/Ch2 Boss 整屏震动位移在 drawGameplayFrame 归零
    //   · Ch2 结尾过场：drawCh2EndingFrame 渲染期临时用有效值（shake 0 / flashAlpha×0.35），不改存档字段
    void applyAccessibility() {
        ch3Scene.setFxAccessibility(reduceShakeOn, reduceFlashOn);
        ch4Scene.setFxAccessibility(reduceShakeOn, reduceFlashOn);
        aggregatrixBoss.setFxAccessibility(reduceShakeOn, reduceFlashOn);
    }

    // voice/voice_manifest.txt: "<lang> <crc32> <relpath>" per line
    void loadVoiceManifest() {
        FILE* f = fopen("voice/voice_manifest.txt", "rb");
        if (!f) return;
        char lang[16], hash[16], path[256];
        while (fscanf(f, "%15s %15s %255s", lang, hash, path) == 3) {
            uint32_t h = (uint32_t)strtoul(hash, nullptr, 16);
            int li = (strcmp(lang, "zh") == 0) ? 0 : 1;
            voicePaths[li][h] = path;
        }
        fclose(f);
    }

    ~Game() { delete background; delete sideBg; }

    void resetGame() {
        score = 0;
        gameOver = false;
        atStartScreen = true;
        startJustEntered = true;   // 回主菜单时吸收当前按住的 ENTER，避免立刻误触发菜单项
        atTestSelect = false;
        atChapterSelect = false;
        atOptionScreen = false;
        atSoundMenu = false;
        menuSelection = 0;
        startMenuSelection = 0;
        testScoreSelection = 0;
        testChapterSelection = 0;
        testAtChapterSelect = true;
        chapterSelection = 0;
        pauseMenuSelection = 0;
        difficultyTimer = 0;
        lastShockwaveLevel = 0;
        baseHP = 10;
        if (chapterMgr.getConfig().isSideScrolling) {
            ch2Trainer.reset(); player = &ch2Trainer;
        } else {
            trainingPlane.reset(); player = &trainingPlane;
        }
        nightElf.reset();
        bulletMgr.reset();
        alienMgr.reset();
        particleMgr.all().clear();
        shockwaveMgr.reset();
        boss.reset();
        boss.setConfig(&chapterMgr.getConfig().bossConfig);
        floatingTextMgr.clear();
                narration.reset(); dialogueSys.reset(); inNarration = false; ch1DialogueDone = false; bossPhase2DialogueTriggered = false;
        memset(triggeredScores, 0, sizeof(triggeredScores)); baseFireTimer = 0; lastScore = -1; enemiesEnabled = false;
        phase = PHASE_PLAY;
        paused = false;
        missionComplete = false; missionCompleteShown = false; mcMenuSelection = 0;
        wallFlashTimer = 0; wallContactY = 0; wallAnimFrame = 0;
        ch2PlayerHP = CH2_TRAINER_MAX_HP; ch2GameOver = false;
        ch2AlienMgr.reset(); dmMgr.reset(); dmFireCooldown = 0;
        sphereBoss.reset(); sphereBossActive = false;
        nightElfEnergy.reset(); playerHitCount = 0; tripleBeepCounter = 0;
        pulseSystem.reset(); skillOrb.reset(); pulseOrbDropped = false; shiftWas = true;
        pulseTutorialActive = false; pulseTutorialEnterWas = false;
        nightElfInfoPopupActive = false; nightElfInfoPopupEnterWas = false;
        audio.setUpgradeMusic(false);
        ch2Flow = C2_GATE; ch2PhaseTimer = 0; ch2FadeTimer = 0;
        ch2GateInitDone = false; ch2LabInitDone = false;
        gateScene.reset(); labScene.reset(); aggregatrixBoss.reset();
        wingman.reset(); endingCutscene.reset(); ch2EndingStarted = false;
        ch3Scene.reset(); ch4Scene.reset();
        ch3EpilogueStarted = false; ch4EpilogueStarted = false;
        mcUpWas = mcDownWas = mcEnterWas = false;
        labUpgradeState = 0; labUpgradeTimer = 0; ch2EpilogueStarted = false;
        dGateQueued = false; dMoonwellQueued = false; dCorridorQueued = false;
        dSphereIntroQueued = false; dSphereActQueued = false;
        dChaseQueued = false; dOrbQueued = false; dPulseQueued = false;
        dLabQueued = false; dUpgradeQueued = false;
        dBossWarnQueued = false; dBossEnrageQueued = false;
        lastNarrationPage = -1; lastDialogueHash = 0; currentLineVoiced = false;
        autoSpawnPhase = 0; autoSpawnQueued = 0; autoSpawnTimer = 0;
        autoSpawnWave3Reinf = 0; autoSpawnScoreBase = 0;
        autoSpawnAliveLast = 0; autoSpawnKillsLast = 0;
        bossDefeatTimer = 0; defeatAlienTimer = 0; defeatReturnTimer = 0;
        defeatFWTimer = 0; defeatMCDelay = 0; defeatFadeTimer = 0;
        countdown = -1; countdownFrame = 0;
        soundCursor = 0;
        playFrames = 0;
        pendingAutoSave = false;
        atSaveLoadScreen = false;
        saveMenuFromPause = false;
        // 存档反馈 / 自动存档重试 / 读档回滚的运行态复位（不入档）
        saveSuccessHold = 0;
        autoSaveFailed = false;
        autoSaveRetryCooldown = 0;
        autoSaveFailFlash = 0;
        autoSavePathOverride.clear();
        lastSaveMs = 0.0; autoSaveMs = 0.0;
        pendingSaveAction = 0;
        saveMenu.clearStatus();
        saveMenu.confirmActive = false;
        bgmRiseCh2 = bgmRiseCh3 = bgmRiseCutscene = 0;
        if (background) { delete background; background = new Ch1Background(chapterMgr.getConfig()); }
        if (sideBg) sideBg->reset();
        applyAccessibility();   // 重开后保持当前无障碍开关（各模块 reset 不会清掉运行态标志）
    }

    void run() {
        lastTime = SDL_GetTicks();
        bool running = true;
        SDL_Event e;
        while (running) {
            bool escPressed = false;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_QUIT) running = false;
                if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) escPressed = true;
            }
            stepFrame(SDL_GetKeyboardState(NULL), escPressed, running);
            renderer.present();

            Uint32 now = SDL_GetTicks();
            Uint32 elapsed = now - lastTime;
            if (elapsed < 16) SDL_Delay(16 - elapsed);
            lastTime = SDL_GetTicks();
        }
        storeSettings();   // 退出前保存 OPTIONS 设置
    }

    // 单帧逻辑（run() 的主循环体；抽出来便于 --selftest 用合成按键驱动真实流程）
    void stepFrame(const Uint8* keys, bool escPressed, bool& running) {
        // 块作用域只是为了保留原 run() 循环体的缩进，不改任何逻辑
        {
            // 状态提示条全局计时：保存成功后自动退回暂停/主菜单时，toast 仍能继续显示（U1）
            saveMenu.tickStatus();
            // F2 只切换 CRT 观感，不进入存档，也不影响任何 update 路径。
            bool f2Now = keys[SDL_SCANCODE_F2] != 0;
            if (f2Now && !f2Was) renderer.toggleCRT();
            f2Was = f2Now;

            bool aggregatrixFight = chapterMgr.getConfig().isSideScrolling &&
                (aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE1 ||
                 aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE2 ||
                 aggregatrixBoss.getState() == Ch2AggregatrixBoss::SPLIT);
            bool ch1BossFight = !chapterMgr.getConfig().isSideScrolling &&
                (phase == PHASE_BOSS_INTRO || phase == PHASE_BOSS_FIGHT ||
                 phase == PHASE_BOSS_PHASE2 || phase == PHASE_BOSS_DEFEAT);
            audio.setBossMusic(ch1BossFight || aggregatrixFight);
            // 标题/章节/主菜单选项使用专门的慢速主题；暂停、读档、结算仍静音。
            // 从暂停进入 OPTIONS/SOUND 时不重新起标题曲，避免暂停被错误地"解冻"。
            // 暂停子菜单（暂停 → SAVE GAME / LOAD GAME / OPTIONS / SOUND）仍处于同一
            // 游戏音频上下文：只让既有 bgmOff 负责静音，不切走 BGM 模式。否则返回时
            // setCh3Bgm/setCutsceneMusic 的上升沿会 reset 采样时钟、BGM 从头重播（A3）。
            // 注意 optionFromPause 返回暂停后仍为 true，只在 atOptionScreen/atSoundMenu
            // 为真时参与判断；从主菜单进 OPTIONS 时 updateStartScreen 会置 false。
            bool pausedSubmenu = ((atOptionScreen || atSoundMenu) && optionFromPause) ||
                                 (atSaveLoadScreen && saveMenuFromPause);
            bool uiBgmBlock = (atOptionScreen || atSoundMenu || atSaveLoadScreen) && !pausedSubmenu;
            bool startTheme = atStartScreen || atChapterSelect ||
                ((atOptionScreen || atSoundMenu) && !optionFromPause);
            bool anyPopup = pulseTutorialActive || nightElfInfoPopupActive;
            bool bgmMuted = atTestSelect || atSaveLoadScreen || paused || gameOver || missionComplete ||
                anyPopup ||
                ((atOptionScreen || atSoundMenu) && optionFromPause);
            audio.setStartBgm(startTheme);
            audio.setBgmOff(bgmMuted);
            bool ch2EndingScene = chapterMgr.getConfig().isSideScrolling &&
                ch2Flow == C2_ENDING && !atStartScreen && !atChapterSelect && !atTestSelect &&
                !uiBgmBlock && !gameOver;
            audio.setCutsceneMusic(ch2EndingScene);
            if (ch2EndingScene) audio.setCutsceneScene(endingCutscene.getMusicScene());
            bool ch2GameplayMusic = chapterMgr.getConfig().isSideScrolling && !ch2EndingScene &&
                !atStartScreen && !atChapterSelect && !atTestSelect && !uiBgmBlock && !gameOver;
            audio.setCh2Bgm(ch2GameplayMusic);
            // 第三章镜宫：专属 5 场景 BGM（探索 / Boss / 狂暴 / 过场 / 余晖）；与 Ch2 的 BGM 开关互斥。
            bool ch3Gameplay = chapterMode() == 2 && !atStartScreen && !atChapterSelect && !atTestSelect &&
                !uiBgmBlock && !gameOver;
            audio.setCh3Scene(ch3Scene.getMusicScene());
            audio.setCh3Bgm(ch3Gameplay);
            // A3 观测：上升沿计数 = audio.h 重置 BGM 时钟的触发点；暂停子菜单往返不应增加。
            if (ch2GameplayMusic && !bgmPrevCh2) bgmRiseCh2++;
            if (ch3Gameplay && !bgmPrevCh3) bgmRiseCh3++;
            if (ch2EndingScene && !bgmPrevCutscene) bgmRiseCutscene++;
            bgmPrevCh2 = ch2GameplayMusic; bgmPrevCh3 = ch3Gameplay; bgmPrevCutscene = ch2EndingScene;
            bgmLastCh2 = ch2GameplayMusic; bgmLastCh3 = ch3Gameplay;
            bgmLastCutscene = ch2EndingScene; bgmLastStart = startTheme;
            bgmLastMuted = bgmMuted; bgmLastPausedSubmenu = pausedSubmenu;
            int musicIntensity = 0;
            if (chapterMgr.getConfig().isSideScrolling) {
                if (ch2Flow == C2_CORRIDOR || ch2Flow == C2_SPHERE || ch2Flow == C2_BOSS)
                    musicIntensity = 1;
                if (ch2Flow == C2_CHASE || ch2Flow == C2_AIRLOCK || aggregatrixFight)
                    musicIntensity = 2;
                if (aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE2) musicIntensity = 2;
            } else if (phase == PHASE_BOSS_INTRO || phase == PHASE_BOSS_FIGHT) {
                musicIntensity = 1;                 // demo boss layer 1
            } else if (phase == PHASE_BOSS_PHASE2 || phase == PHASE_BOSS_DEFEAT) {
                musicIntensity = 2;                 // demo boss layer 2
            } else if (phase == PHASE_PLAY && score >= 30) {
                musicIntensity = score >= 120 ? 2 : 1;
            }
            audio.setMusicIntensity(musicIntensity);
            // ======== Esc key global ========
            if (escPressed && inNarration) {
                // ESC skips entire opening narration
                narration.reset(); inNarration = false;
                audio.stopVoice();
            } else if (escPressed && !anyPopup && !inNarration && !gameOver && !atStartScreen && !atTestSelect && !atChapterSelect
                && !atOptionScreen && !atSoundMenu && !atSaveLoadScreen && !missionComplete) {
                if (paused && countdown == -1) {
                    countdown = 3; countdownFrame = 0;
                } else {
                    paused = !paused;
                    pauseMenuSelection = 0;
                    if (paused) {
                        pauseHistoryFocused = false; dialogueSys.history.resetView();
                        audio.stopVoice();
                    }
                }
            }

            // 菜单、暂停和倒计时冻结世界；旁白由 updateNarration 单独推进背景。
            bool gameplayScreen = !atStartScreen && !atTestSelect && !atChapterSelect &&
                !atOptionScreen && !atSoundMenu && !atSaveLoadScreen && !gameOver && !inNarration;
            if (!paused && !anyPopup && !atSaveLoadScreen && !atOptionScreen && !atSoundMenu && !gameOver && !inNarration) {
                if (background) background->update();
                if (gameplayScreen && sideBg) sideBg->update();
            }
            // TAB 跳过门禁，ESC 始终保留暂停/恢复功能（包括门禁存档）。
            if (gameplayScreen && !paused && !anyPopup && chapterMgr.getConfig().isSideScrolling &&
                ch2Flow == C2_GATE && !gateScene.isOpen() && keys[SDL_SCANCODE_TAB]) {
                dialogueSys.reset(); audio.stopVoice();
                gateScene.skipToOpen();
                ch2GateInitDone = true;
                pulseSystem.energy = 0;
                dGateQueued = true; dMoonwellQueued = true;
            }

            // ======== Narrations ========
            if (inNarration) {
                updateNarration(keys);
                drawNarrationFrame();
            } else if (atStartScreen) {
                updateStartScreen(keys, running);
                drawStartScreen();
            } else if (atChapterSelect) {
                updateChapterScreen(keys);
                drawChapterScreen();
            } else if (atTestSelect) {
                updateTestScreen(keys);
                drawTestScreen();
            } else if (atOptionScreen && !atSoundMenu) {
                updateOptionScreen(keys);
                drawOptionScreen();
            } else if (atSoundMenu) {
                updateSoundMenu(keys);
                drawSoundMenu();
            } else if (atSaveLoadScreen) {
                updateSaveLoadScreen(keys);
                drawSaveLoadScreen();
            } else if (gameOver) {
                updateGameOverScreen(keys, running);
                drawGameplayFrame();
                drawGameOverScreen();
            } else if (paused) {
                updatePaused(keys, running);
                drawGameplayFrame();
                if (countdown >= 0) drawCountdown();
                else if (paused) drawPauseMenu();
            } else if (pulseTutorialActive || nightElfInfoPopupActive) {
                // 技能 / 新机体说明弹窗：背景游戏完全冻结，只处理弹窗关闭输入。
                if (nightElfInfoPopupActive) updateNightElfInfoPopup(keys, escPressed);
                else updatePulseTutorial(keys, escPressed);
                drawGameplayFrame();
                if (pulseTutorialActive) drawPulseTutorial();
                else if (nightElfInfoPopupActive) drawNightElfInfoPopup();
            } else {
                // ======== GAMEPLAY ========
                playFrames++;
                updateGameplay(keys);
                // 章节起点 / Ch2 流程段落切换 → 写入 AUTO 槽（旁白阻塞结束后才落盘）
                // 写失败不静默：HUD 飘字 + 暂停页告警，保留 pendingAutoSave 在下一个安全
                // 边界（冷却结束后的 gameplay 帧）自动重试；成功后清除失败状态（S1）。
                if (pendingAutoSave && !inNarration && !gameOver && !missionComplete) {
                    if (autoSaveFailFlash > 0) autoSaveFailFlash--;
                    if (autoSaveRetryCooldown > 0) {
                        autoSaveRetryCooldown--;
                    } else {
                        std::string autoErr;
                        double ms = 0.0;
                        const std::string autoPath = autoSavePathOverride.empty()
                            ? SaveSystem::slotPath(0) : autoSavePathOverride;
                        autoSaveMs = 0.0;
                        if (saveToPath(autoPath, autoErr, true, &ms)) {
                            autoSaveMs = ms;
                            pendingAutoSave = false;
                            autoSaveFailed = false;
                            autoSaveFailFlash = 0;
                            autoSaveRetryCooldown = 0;
                        } else {
                            autoSaveMs = ms;
                            if (!autoSaveFailed || autoSaveFailFlash <= 0) {
                                floatingTextMgr.spawn((float)CENTER_X, 132.0f, "AUTOSAVE FAILED",
                                                      255, 112, 86);
                                autoSaveFailFlash = 84;
                            }
                            autoSaveFailed = true;
                            autoSaveRetryCooldown = 30;   // ≈0.5s 后在下一次 gameplay 帧重试
                        }
                    }
                }
                drawGameplayFrame();
                if (missionComplete) drawMissionComplete();
                if (paused && countdown >= 0) drawCountdown();
                else if (paused) drawPauseMenu();
            }
            // 统一 CRT/暗角后处理。所有界面都走同一出口，避免截图与实际画面不一致。
            renderer.composite();
        }
    }

    // ======== 开发自检（--selftest）========
    // 验证「暂停存档 → 继续玩一段（状态大幅改变）→ 读档」能回到与存档瞬间一致的状态与画面。
    // 每个场景检查：状态字节完全一致 / 画面像素一致（容差统计）/ 期间画面确实变化过 /
    //               文件元数据可读 / 读档后进入"暂停+菜单"状态。
    // 返回 0=PASS，1=FAIL；会在存档目录写 selftest_tmp.sav 并在结束时删除。
    bool renderToPixels(std::vector<uint32_t>& out) {
        SDL_Texture* tex = SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_ARGB8888,
                                             SDL_TEXTUREACCESS_TARGET, WIN_WIDTH, WIN_HEIGHT);
        if (!tex) return false;
        SDL_SetRenderTarget(renderer.get(), tex);
        drawGameplayFrame();
        renderer.composite();
        out.assign((size_t)WIN_WIDTH * WIN_HEIGHT, 0);
        bool ok = SDL_RenderReadPixels(renderer.get(), NULL, SDL_PIXELFORMAT_ARGB8888,
                                      out.data(), WIN_WIDTH * 4) == 0;
        SDL_SetRenderTarget(renderer.get(), NULL);
        SDL_DestroyTexture(tex);
        return ok;
    }

    static uint32_t crcOfPixels(const std::vector<uint32_t>& px) {
        return saveCrc32((const unsigned char*)px.data(), px.size() * sizeof(uint32_t));
    }

    // 把某个界面画到离屏目标并导出 BMP（仅 --selftest 用于人工核对排版）
    bool captureBmp(const char* path) {
        std::vector<uint32_t> px((size_t)WIN_WIDTH * WIN_HEIGHT, 0);
        renderer.composite();
        if (SDL_RenderReadPixels(renderer.get(), NULL, SDL_PIXELFORMAT_ARGB8888,
                                 px.data(), WIN_WIDTH * 4) != 0) return false;
        SDL_Surface* surf = SDL_CreateRGBSurfaceFrom(px.data(), WIN_WIDTH, WIN_HEIGHT, 32, WIN_WIDTH * 4,
                                                     0x00FF0000u, 0x0000FF00u, 0x000000FFu, 0xFF000000u);
        if (!surf) return false;
        bool ok = (SDL_SaveBMP(surf, path) == 0);
        SDL_FreeSurface(surf);
        return ok;
    }
    bool shotBegin() {
        SDL_Texture* tex = SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_ARGB8888,
                                             SDL_TEXTUREACCESS_TARGET, WIN_WIDTH, WIN_HEIGHT);
        if (!tex) return false;
        SDL_SetRenderTarget(renderer.get(), tex);
        SDL_DestroyTexture(tex);   // 目标保持有效直到 resetTarget
        return true;
    }
    void shotEnd() { SDL_SetRenderTarget(renderer.get(), NULL); }

    // ======== 开发用：第二章结尾过场审片（--cutscene-qa）========
    // 直接跳到 C2_ENDING，按给定帧号逐帧渲染 BMP，便于比对构图/分镜/演出。
    // v1.2.31.2 起过场为纯画面自动播放（无台词/无文字），无需模拟 ENTER。
    // 用法：./shooter --cutscene-qa [outdir] [frames]
    //   frames 缺省 = 关键节拍；也可 "a:b:step" 连续取帧，或逗号分隔列表。
    void qaStartCh2Ending() {
        chapterMgr.selectChapter(1);
        resetGame();
        atStartScreen = false; atTestSelect = false; atChapterSelect = false;
        isNormalPlay = false; inNarration = false;
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        bulletMgr.updateParams(0);
        shockwaveMgr.updateParams(0);
        ch2Flow = C2_ENDING;
        ch2EndingStarted = true;
        ch2EpilogueStarted = false;
        wingman.reset();
        player = &nightElf;
        nightElf.reset();
        nightElf.setX(300); nightElf.setY(336);
        labScene.reset();
        autoSpawnPhase = 6;
        if (sideBg) sideBg->setSpeed(0);
        dialogueSys.reset();
        audio.stopVoice();
        endingCutscene.begin(332.0, 294.0, 420.0, 336.0);
        paused = false; countdown = -1; gameOver = false; missionComplete = false;
    }

    int runCutsceneQa(const char* outDir, const char* framesSpec) {
        SaveSystem::ensureDir(outDir);
        qaStartCh2Ending();
        std::vector<Uint8> keys(SDL_NUM_SCANCODES, 0);
        std::vector<int> targets;
        if (!framesSpec || !framesSpec[0]) {
            // 覆盖新时间轴的关键节拍：余波 → 假胜利 → 寂静 → 异常 → 黑洞 →
            // 外逃/拖缆/缆断 → 慢镜头/跨视界 → 坍缩 → 回收/接合 → 淡出。
            static const int DEF[] = {
                0, 40, 80, 150, 240, 320, 420, 500, 600, 690, 760, 850, 930, 1020,
                1100, 1160, 1240, 1320, 1400, 1480, 1560, 1620, 1700, 1780, 1870,
                1900, 1960, 2040, 2100, 2152, 2200, 2260, 2330, 2350, 2384, 2440,
                2460, 2560, 2700, 2850, 2970, 2984, 3040, 3120, 3240, 3300, 3420,
                3520, 3542, 3580, 3640, 3760, 3840, 3920, 3990, 4024, 4100, 4200,
                4320, 4440, 4560, 4660
            };
            targets.assign(DEF, DEF + sizeof(DEF) / sizeof(DEF[0]));
        } else if (strchr(framesSpec, ':')) {
            int a = 0, b = 0, st = 1;
            if (sscanf(framesSpec, "%d:%d:%d", &a, &b, &st) >= 2 && st > 0) {
                if (b < a) b = a;
                for (int f = a; f <= b; f += st) targets.push_back(f);
            }
        } else {
            const char* p = framesSpec;
            char* end = nullptr;
            while (*p) {
                long v = strtol(p, &end, 10);
                if (end == p) break;
                targets.push_back((int)v);
                p = end;
                if (*p == ',') ++p;
            }
        }
        std::sort(targets.begin(), targets.end());
        int failures = 0;
        char path[512];
        for (size_t i = 0; i < targets.size(); ++i) {
            int target = targets[i];
            if (target < 0) target = 0;
            if (target > Ch2EndingCutscene::T_DONE - 1) target = Ch2EndingCutscene::T_DONE - 1;
            int guard = 0;
            while (endingCutscene.getTimer() < target && guard++ < 40000) {
                endingCutscene.shakeTimer = 0;   // 截图先看清原构图，不带震动
                endingCutscene.shakeX = 0; endingCutscene.shakeY = 0;
                nodeStep(keys.data());
            }
            // 截图前关掉环境震动，便于逐帧比对构图（不影响后续时间轴）。
            endingCutscene.shakeTimer = 0;
            endingCutscene.shakeX = 0; endingCutscene.shakeY = 0;
            int t = endingCutscene.getTimer();
            if (t < target) { printf("[cutscene-qa] stuck at %d (want %d)\n", t, target); failures++; }
            if (!shotBegin()) { failures++; continue; }
            drawGameplayFrame();
            snprintf(path, sizeof(path), "%s/cut_%04d_p%d.bmp", outDir, t, endingCutscene.getPhase());
            if (!captureBmp(path)) failures++;
            shotEnd();
            printf("[cutscene-qa] frame=%d phase=%d warp=%.2f holeR=%.1f shards=%d\n",
                   t, endingCutscene.getPhase(), endingCutscene.warpAmount(),
                   endingCutscene.holeRadiusAt(), (int)endingCutscene.shards.size());
        }
        printf("[cutscene-qa] wrote %d frames to %s (%s)\n", (int)targets.size(), outDir,
               failures == 0 ? "PASS" : "FAIL");
        return failures == 0 ? 0 : 1;
    }

    // 界面截图组合（pause/存档界面需要游戏画面垫底）
    void shotStartScreen()   { drawStartScreen(); }
    void shotLoadScreen()    { drawSaveLoadScreen(); }
    void shotPauseMenu()     { drawGameplayFrame(); drawPauseMenu(); }
    void shotSaveFromPause() { drawGameplayFrame(); drawSaveLoadScreen(); }
    void shotBrowser()       { drawGameplayFrame(); drawSaveLoadScreen(); }
    void shotOptionScreen()  { drawOptionScreen(); }

    void dumpScreens(const std::string& dir) {
        SaveSystem::ensureDir(dir);
        struct Shot { const char* file; void (Game::*fn)(); };
        const Shot shots[6] = {
            {"01_start.bmp",       &Game::shotStartScreen},
            {"02_load_slots.bmp",  &Game::shotLoadScreen},
            {"03_pause_menu.bmp",  &Game::shotPauseMenu},
            {"04_save_slots.bmp",  &Game::shotSaveFromPause},
            {"05_file_browser.bmp",&Game::shotBrowser},
            {"09_options.bmp",     &Game::shotOptionScreen}
        };
        // 主菜单
        resetGame(); atStartScreen = true; buildStartMenu();
        // 读档列表（主菜单路径）
        shotBegin(); refreshSlotMeta(); saveMenuFromPause = false; saveMenu.openLoad(); (this->*shots[0].fn)();
        captureBmp((dir + "/" + shots[0].file).c_str()); shotEnd();

        shotBegin(); refreshSlotMeta(); saveMenuFromPause = false;
        saveMenu.openLoad(); saveMenu.cursor = 1;
        (this->*shots[1].fn)();
        captureBmp((dir + "/" + shots[1].file).c_str()); shotEnd();

        // 暂停菜单 + 存档列表（第二章战斗中垫底）
        chapterMgr.selectChapter(1);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        ch2Flow = C2_CHASE; dChaseQueued = true; score = 25;
        player = &nightElf; nightElf.reset();
        nightElf.setX(160); nightElf.setY(300);
        pulseSystem.unlocked = true; pulseSystem.energy = 18;
        dmMgr.spawnEnemy(); skillOrb.spawn(520.0, 220.0);
        std::vector<Uint8> noKeys(SDL_NUM_SCANCODES, 0);
        for (int i = 0; i < 150; ++i) updateGameplay(noKeys.data());
        shotBegin(); paused = true; pauseMenuSelection = 1;
        saveMenuFromPause = true; (this->*shots[2].fn)();
        captureBmp((dir + "/" + shots[2].file).c_str()); shotEnd();

        shotBegin(); refreshSlotMeta(); saveMenuFromPause = true;
        saveMenu.openSave(); saveMenu.cursor = 2;
        (this->*shots[3].fn)(); captureBmp((dir + "/" + shots[3].file).c_str()); shotEnd();

        shotBegin(); saveMenuFromPause = true;
        saveMenu.openBrowser(false); saveMenu.cursor = 2;
        (this->*shots[4].fn)(); captureBmp((dir + "/" + shots[4].file).c_str()); shotEnd();

        // OPTIONS 5 行布局（AIM ASSIST / VOICE LANG / REDUCE SHAKE / REDUCE FLASH / SOUND）
        shotBegin(); atStartScreen = false; atOptionScreen = true; atSoundMenu = false;
        optionFromPause = false; optionCursor = 2;
        (this->*shots[5].fn)(); captureBmp((dir + "/" + shots[5].file).c_str()); shotEnd();
        atOptionScreen = false; optionCursor = 0;

        // ---- 额外 UI 诊断截图（10..17；不改变上面 01..05/09 的文件名与内容）----
        // 10) CHAPTER SELECT：展示章节副标题 + OPEN/LOCKED 状态（新档仅第 1 章 OPEN）。
        {
            atStartScreen = false; atOptionScreen = false; atSoundMenu = false;
            atChapterSelect = true; chapterSelection = 0;
            shotBegin(); drawChapterScreen();
            captureBmp((dir + "/10_chapter.bmp").c_str()); shotEnd();
            atChapterSelect = false; chapterSelection = 0;
        }
        // 11) NARRATION：第三章开场旁白第 4 页（12 页进度点，当前页琥珀标记）。
        {
            chapterMgr.selectChapter(2);
            narration.reset(); lastNarrationPage = -1;
            startChapterNarration();
            std::vector<Uint8> nk(SDL_NUM_SCANCODES, 0);
            int guardN = 0;
            while (narration.getCurLine() < 3 && guardN++ < 6000) {
                nk[SDL_SCANCODE_RETURN] = (guardN % 6 == 0) ? 1 : 0;
                updateNarration(nk.data());
            }
            nk[SDL_SCANCODE_RETURN] = 0;
            for (int i = 0; i < 260; ++i) updateNarration(nk.data());
            shotBegin(); drawNarrationFrame();
            captureBmp((dir + "/11_narration.bmp").c_str()); shotEnd();
            narration.reset(); inNarration = false; lastNarrationPage = -1; audio.stopVoice();
            chapterMgr.selectChapter(0);
        }
        // 12) GAME OVER
        {
            chapterMgr.selectChapter(0);
            resetGame(); atStartScreen = false;
            score = 120; gameOver = true; menuSelection = 0;
            shotBegin(); drawGameplayFrame(); drawGameOverScreen();
            captureBmp((dir + "/12_gameover.bmp").c_str()); shotEnd();
            gameOver = false; resetGame();
        }
        // 13) MISSION COMPLETE（第二章结算：NEXT CHAPTER / BACK TO MAIN MENU）
        {
            chapterMgr.selectChapter(1);
            resetGame(); atStartScreen = false;
            score = 180; missionComplete = true; mcMenuSelection = 0; defeatFadeTimer = 80;
            shotBegin();
            renderer.setColor(0, 0, 0); renderer.clear();
            drawMissionComplete();
            captureBmp((dir + "/13_mission_complete.bmp").c_str()); shotEnd();
            missionComplete = false; defeatFadeTimer = 0; mcMenuSelection = 0;
        }
        // 14) SOUND
        {
            atStartScreen = false; atOptionScreen = true; atSoundMenu = true; soundCursor = 2;
            shotBegin(); drawSoundMenu();
            captureBmp((dir + "/14_sound.bmp").c_str()); shotEnd();
            atSoundMenu = false; atOptionScreen = false; soundCursor = 0;
        }
        // 15/16) 槽位状态压力样本（BACKUP / 旧档 / 新档 / 损坏 / 长章节名 / 5 位分数 /
        //        半心 HP / 空槽）+ 最长确认框文案：用于验证两行详情列不溢出面板。
        {
            SaveMeta savedMeta[SaveSystem::SLOT_COUNT];
            for (int i = 0; i < SaveSystem::SLOT_COUNT; ++i) savedMeta[i] = slotMeta[i];
            uint32_t nowTs = (uint32_t)time(nullptr);
            auto mkValid = [&](SaveMeta& m, int chapIdx, int flow, int sc, double hp, const char* title) {
                m = SaveMeta();
                m.valid = true;
                m.chapterIdx = chapIdx;
                m.setTitle(title);
                m.flow = flow;
                m.score = sc;
                m.playerHP = hp;
                m.gameVer = SAVE_GAME_VERSION;
                m.savedAt = nowTs;
            };
            mkValid(slotMeta[0], 0, -1, 77, 3.0, "FIRST FLIGHT");
            mkValid(slotMeta[1], 1, 1, 12345, 3.5, "DEEP SPACE");   // 最长组合：DEEP SPACE / CORRIDOR
            slotMeta[1].fromBackup = true;
            mkValid(slotMeta[2], 2, -1, 9999, 6.0, "THE GLASS PALACE");
            slotMeta[3] = SaveMeta(); slotMeta[3].broken = true;
            slotMeta[3].brokenCode = SaveSystem::SE_OLD_FORMAT;
            snprintf(slotMeta[3].brokenReason, sizeof(slotMeta[3].brokenReason), "%s",
                     "OLD SAVE (v9) - INCOMPATIBLE");
            slotMeta[4] = SaveMeta(); slotMeta[4].broken = true;
            slotMeta[4].brokenCode = SaveSystem::SE_NEW_FORMAT;
            snprintf(slotMeta[4].brokenReason, sizeof(slotMeta[4].brokenReason), "%s",
                     "NEWER SAVE (v11) - UPDATE GAME");
            slotMeta[5] = SaveMeta(); slotMeta[5].broken = true;
            slotMeta[5].brokenCode = SaveSystem::SE_CRC;
            snprintf(slotMeta[5].brokenReason, sizeof(slotMeta[5].brokenReason), "%s",
                     "DAMAGED - CHECKSUM");
            slotMeta[6] = SaveMeta();
            shotBegin(); saveMenuFromPause = false; saveMenu.openLoad(); saveMenu.cursor = 1;
            saveMenu.drawSlots(renderer.get(), font, slotMeta, false);
            captureBmp((dir + "/15_slot_states.bmp").c_str()); shotEnd();
            shotBegin();
            saveMenu.askConfirm("LOAD SLOT 1? CURRENT PROGRESS WILL BE LOST");
            saveMenu.drawSlots(renderer.get(), font, slotMeta, false);
            captureBmp((dir + "/16_slot_confirm.bmp").c_str()); shotEnd();
            saveMenu.confirmActive = false;
            for (int i = 0; i < SaveSystem::SLOT_COUNT; ++i) slotMeta[i] = savedMeta[i];
            saveMenu.openLoad();
        }
        // 17) 暂停菜单 + 可读历史（历史栏聚焦、3 条真实第二章台词）。
        {
            chapterMgr.selectChapter(1);
            resetGame(); atStartScreen = false; isNormalPlay = true;
            alienMgr.applyChapterConfig(chapterMgr.getConfig());
            ch2Flow = C2_CHASE; dChaseQueued = true; score = 42;
            player = &nightElf; nightElf.reset();
            nightElf.setX(160); nightElf.setY(300);
            pulseSystem.unlocked = true; pulseSystem.energy = 18;
            dmMgr.spawnEnemy(); skillOrb.spawn(520.0, 220.0);
            std::vector<Uint8> noKeys2(SDL_NUM_SCANCODES, 0);
            for (int i = 0; i < 150; ++i) updateGameplay(noKeys2.data());
            dialogueSys.history.clear();
            dialogueSys.history.add("Bryssa", {"Look! The center of", "the lab..."}, 2);
            dialogueSys.history.add("Martha", {"A fighter. A real", "one."}, 2);
            dialogueSys.history.add("Ally (ai copilot)",
                                    {"Prototype identified:", "NightElf. Touch it to", "transfer control."}, 3);
            dialogueSys.history.resetView();
            paused = true; pauseMenuSelection = 1; pauseHistoryFocused = true;
            shotBegin(); drawGameplayFrame(); drawPauseMenu();
            captureBmp((dir + "/17_pause_history.bmp").c_str()); shotEnd();
            pauseHistoryFocused = false; paused = false;
            dialogueSys.history.clear(); dialogueSys.history.resetView();
        }
        // 18) CH1 HUD：第一章普玩 30 帧（SCORE:75 / 基地 7/10 分段生命 / 50% 薄荷能量条）。
        {
            chapterMgr.selectChapter(0);
            resetGame(); atStartScreen = false; isNormalPlay = true;
            alienMgr.applyChapterConfig(chapterMgr.getConfig());
            bulletMgr.updateParams(2); shockwaveMgr.updateParams(2);
            score = 75; baseHP = 7; enemiesEnabled = true;
            alienMgr.spawnAlien(score);
            alienMgr.spawnAlien(score);
            std::vector<Uint8> noKeys3(SDL_NUM_SCANCODES, 0);
            for (int i = 0; i < 30; ++i) updateGameplay(noKeys3.data());
            shotBegin(); drawGameplayFrame();
            captureBmp((dir + "/18_ch1_hud.bmp").c_str()); shotEnd();
            resetGame();
        }
        // 19) CH2 HUD：C2_CHASE 普玩（SCORE / 4.5 半颗心 / 薄荷脉冲条 / 白充能条 / 敌机与弹幕）。
        {
            chapterMgr.selectChapter(1);
            resetGame(); atStartScreen = false; isNormalPlay = true;
            alienMgr.applyChapterConfig(chapterMgr.getConfig());
            bulletMgr.updateParams(0); shockwaveMgr.updateParams(0);
            ch2Flow = C2_CHASE; score = 25;
            autoSpawnPhase = 1; autoSpawnQueued = 3; autoSpawnTimer = 0;
            player = &nightElf; nightElf.reset();
            nightElf.setX(160); nightElf.setY(330);
            pulseSystem.unlocked = true; pulseSystem.energy = 18;
            dmMgr.spawnEnemy(); skillOrb.spawn(520.0, 220.0);
            std::vector<Uint8> noKeys4(SDL_NUM_SCANCODES, 0);
            for (int i = 0; i < 120; ++i) updateGameplay(noKeys4.data());
            ch2PlayerHP = 4.5; pulseSystem.energy = 18;
            shotBegin(); drawGameplayFrame();
            captureBmp((dir + "/19_ch2_hud.bmp").c_str()); shotEnd();
            resetGame();
        }
        // 20) CH2 左栏对白：C2_CHASE + 一条正在显示的无线电对白（AI 薄荷冰角色名 + 冰白正文 + 墨色底板）。
        {
            chapterMgr.selectChapter(1);
            resetGame(); atStartScreen = false; isNormalPlay = true;
            alienMgr.applyChapterConfig(chapterMgr.getConfig());
            bulletMgr.updateParams(0); shockwaveMgr.updateParams(0);
            ch2Flow = C2_CHASE; score = 25;
            player = &nightElf; nightElf.reset();
            nightElf.setX(160); nightElf.setY(330);
            pulseSystem.unlocked = true; pulseSystem.energy = 18;
            dmMgr.spawnEnemy(); skillOrb.spawn(520.0, 220.0);
            dialogueSys.reset();
            dialogueSys.queueDialogue("Ally (ai copilot)",
                "That one dropped something! Break the shell, grab the core!");
            dialogueSys.queueDialogue("Bryssa", "Look! The center of the lab...");
            dialogueSys.start();
            std::vector<Uint8> noKeys5(SDL_NUM_SCANCODES, 0);
            for (int i = 0; i < 160; ++i) updateGameplay(noKeys5.data());
            ch2PlayerHP = 4.5; pulseSystem.energy = 18;
            shotBegin(); drawGameplayFrame();
            captureBmp((dir + "/20_ch2_dialogue.bmp").c_str()); shotEnd();
            dialogueSys.reset(); audio.stopVoice();
            resetGame();
        }
        // 21) COUNTDOWN：暂停恢复的 3-2-1 倒计时（冷钢轨道 + 琥珀剩余弧 + 冰白数字 + 冷色残影）。
        {
            chapterMgr.selectChapter(1);
            resetGame(); atStartScreen = false; isNormalPlay = true;
            alienMgr.applyChapterConfig(chapterMgr.getConfig());
            bulletMgr.updateParams(0); shockwaveMgr.updateParams(0);
            ch2Flow = C2_CHASE; score = 25;
            player = &nightElf; nightElf.reset();
            nightElf.setX(160); nightElf.setY(300);
            pulseSystem.unlocked = true; pulseSystem.energy = 18;
            dmMgr.spawnEnemy(); skillOrb.spawn(520.0, 220.0);
            std::vector<Uint8> noKeys6(SDL_NUM_SCANCODES, 0);
            for (int i = 0; i < 120; ++i) updateGameplay(noKeys6.data());
            paused = true; countdown = 2; countdownFrame = 24;
            shotBegin(); drawGameplayFrame(); drawCountdown();
            captureBmp((dir + "/21_countdown.bmp").c_str()); shotEnd();
            paused = false; countdown = -1; countdownFrame = 0;
            resetGame();
        }
        // 22) NARRATION：第四章开场第 2 页（5 页进度点；标题页之外的代表性正文页）。
        {
            chapterMgr.selectChapter(3);
            narration.reset(); lastNarrationPage = -1;
            startChapterNarration();
            std::vector<Uint8> nk2(SDL_NUM_SCANCODES, 0);
            int guardN2 = 0;
            while (narration.getCurLine() < 1 && guardN2++ < 3000) {
                nk2[SDL_SCANCODE_RETURN] = (guardN2 % 6 == 0) ? 1 : 0;
                updateNarration(nk2.data());
            }
            nk2[SDL_SCANCODE_RETURN] = 0;
            for (int i = 0; i < 200; ++i) updateNarration(nk2.data());
            shotBegin(); drawNarrationFrame();
            captureBmp((dir + "/22_narration_ch4.bmp").c_str()); shotEnd();
            narration.reset(); inNarration = false; lastNarrationPage = -1; audio.stopVoice();
            chapterMgr.selectChapter(0);
        }
        // 恢复中性 UI 状态（调用方随后 resetGame()）。
        atStartScreen = false; atChapterSelect = false; atTestSelect = false;
        atOptionScreen = false; atSoundMenu = false; atSaveLoadScreen = false;
        optionFromPause = false; optionCursor = 0; soundCursor = 0;
        gameOver = false; missionComplete = false; inNarration = false;
        pauseHistoryFocused = false; paused = false;
        chapterMgr.selectChapter(0);
        printf("[selftest] screenshots -> %s/0{1..5,9}_*.bmp\n", dir.c_str());
        printf("[selftest] extra UI screens -> %s/1{0..9}_*.bmp, 20_ch2_dialogue.bmp, 2{1,2}_*.bmp\n", dir.c_str());
    }

    // 单个场景的存档往返验证
    int selfTestRoundTrip(const char* label, const std::vector<Uint8>& keys) {
        int failures = 0;
        std::vector<uint32_t> pxA;
        if (!renderToPixels(pxA)) { printf("[selftest] %-10s cannot read rendered pixels\n", label); return 1; }
        uint32_t hA = crcOfPixels(pxA);

        // 存档（序列化 + 打包 + 真实写盘 + 元数据读取）
        SaveArchive w(true);
        serializeAll(w);
        if (w.bad) { printf("[selftest] %-10s serialize error\n", label); return 1; }
        std::vector<unsigned char> payload = w.buf;
        std::vector<unsigned char> file = SaveSystem::pack(payload);
        std::string tmpPath = SaveSystem::baseDir() + "/selftest_tmp.sav";
        bool wrote = SaveSystem::writeBytes(tmpPath, file);
        SaveMeta meta; std::string merr;
        bool metaOk = wrote && SaveSystem::readMeta(tmpPath, meta, merr);
        if (!metaOk) { printf("[selftest] %-10s save-file/meta FAIL (%s)\n", label, merr.c_str()); failures++; }

        // 继续玩 180 帧，状态应显著变化
        for (int i = 0; i < 180; ++i) updateGameplay(keys.data());
        std::vector<uint32_t> pxMid;
        renderToPixels(pxMid);
        bool mutated = (crcOfPixels(pxMid) != hA);

        // 读档（真实读盘 + 校验 + 反序列化）
        std::vector<unsigned char> file2;
        SaveArchive r(false);
        std::string err;
        bool ok = SaveSystem::readBytes(tmpPath, file2) && SaveSystem::unpack(file2, r, err);
        if (!ok) { printf("[selftest] %-10s load FAIL (%s)\n", label, err.c_str()); remove(tmpPath.c_str()); return 1; }
        serializeAll(r);
        if (r.bad) { printf("[selftest] %-10s deserialize corrupt\n", label); remove(tmpPath.c_str()); return 1; }

        // 状态字节比对（SaveMeta.savedAt 是写档时的墙上时间，比较时跳过）
        SaveArchive w2(true);
        serializeAll(w2);
        std::vector<unsigned char> cmpA = payload, cmpB = w2.buf;
        for (size_t i = 8; i < 12 && i < cmpA.size() && i < cmpB.size(); ++i) { cmpA[i] = 0; cmpB[i] = 0; }
        bool sameBytes = (cmpA == cmpB);

        // 画面比对（技能球/能量条的呼吸光效用实时时钟，允许极小容差）
        std::vector<uint32_t> pxB;
        renderToPixels(pxB);
        int maxDiff = 0, over8 = 0;
        for (size_t i = 0; i < pxA.size() && i < pxB.size(); ++i) {
            for (int sh = 0; sh < 32; sh += 8) {
                int d = (int)((pxA[i] >> sh) & 0xFF) - (int)((pxB[i] >> sh) & 0xFF);
                if (d < 0) d = -d;
                if (d > maxDiff) maxDiff = d;
                if (d > 8) over8++;
            }
        }
        int totalCh = (int)pxA.size() * 4;
        double badPct = totalCh ? 100.0 * over8 / totalCh : 0.0;
        bool frameSame = (maxDiff <= 96 && badPct <= 1.0);

        printf("[selftest] %-10s bytes=%-3s frame=%-3s maxdiff=%d bad=%.3f%% mutated=%-3s meta=%-2s payload=%u\n",
               label, sameBytes ? "OK" : "BAD", frameSame ? "OK" : "BAD", maxDiff, badPct,
               mutated ? "yes" : "NO", metaOk ? "OK" : "BAD", (unsigned)payload.size());
        if (!sameBytes) {
            int shown = 0;
            for (size_t i = 0; i < cmpA.size() && i < cmpB.size() && shown < 6; ++i)
                if (cmpA[i] != cmpB[i]) { printf("[selftest]   diff@%zu: %02X vs %02X\n", i, cmpA[i], cmpB[i]); shown++; }
            failures++;
        }
        if (!frameSame)   failures++;
        if (!mutated)     failures++;

        // 读档收尾：应定格在"暂停 + 暂停菜单"，倒计时留给玩家 RESUME 触发
        finishLoad();
        if (!paused || countdown != -1 || !atStartScreen == false) failures++;
        remove(tmpPath.c_str());
        return failures;
    }

    int runSelfTest() {
        printf("[selftest] save/load round-trip verification\n");
        printf("[selftest] save dir: %s\n", SaveSystem::baseDir().c_str());
        cleanSelfTestDir(SaveSystem::baseDir());
        std::vector<Uint8> keys(SDL_NUM_SCANCODES, 0);
        int failures = 0;
        if (!audio.runSynthesisSelfTest()) failures++;

        // ---- 场景 1：第二章追逐战（普敌 + 弹幕 + 技能球 + 粒子 + 脉冲波）----
        chapterMgr.selectChapter(1);
        resetGame();
        atStartScreen = false; isNormalPlay = true;
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        bulletMgr.updateParams(1); shockwaveMgr.updateParams(1);
        ch2Flow = C2_CHASE; dChaseQueued = true;
        autoSpawnPhase = 2; autoSpawnQueued = 2; autoSpawnTimer = 0;
        score = 25;
        player = &nightElf; nightElf.reset();
        nightElf.setX(120); nightElf.setY(300);
        pulseSystem.unlocked = true; pulseSystem.energy = 15;
        dmMgr.spawnEnemy();
        skillOrb.spawn(520.0, 220.0);
        particleMgr.spawnExplosion(300, 300, 24);
        floatingTextMgr.spawn(300.0f, 280.0f, "SELFTEST");
        for (int i = 0; i < 240; ++i) {
            updateGameplay(keys.data());
            if (i == 60) pulseSystem.release((float)nightElf.getX(), (float)nightElf.getY(), particleMgr, audio);
            if (i == 120) { nightElf.setX(220); nightElf.setY(250); }
        }
        printf("[selftest] scene ch2-chase: aliens=%d danmaku=%d ebullets=%d pbullets=%d particles=%d\n",
               ch2AlienMgr.countLiving(), (int)dmMgr.getEnemies().size(),
               (int)ch2AlienMgr.getBullets().size() + (int)dmMgr.getBullets().size(),
               (int)bulletMgr.all().size(), (int)particleMgr.all().size());
        failures += selfTestRoundTrip("ch2-chase", keys);

        // ---- 场景 2：第二章门禁序列（对话打字中 + 门禁脉冲/扫描）----
        chapterMgr.selectChapter(1);
        resetGame();
        atStartScreen = false; isNormalPlay = true;
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        player = &ch2Trainer; ch2Trainer.reset();
        for (int i = 0; i < 90; ++i) updateGameplay(keys.data());
        printf("[selftest] scene ch2-gate: flow=%d stage=%d dialogueActive=%d\n",
               ch2Flow, (int)gateScene.getStage(), dialogueSys.isActive() ? 1 : 0);
        failures += selfTestRoundTrip("ch2-gate", keys);

        // ---- 场景 3：第二章章节 Boss（Aggregatrix 盾面/游离盾/激光 + 二阶段分裂）----
        chapterMgr.selectChapter(1);
        resetGame();
        atStartScreen = false; isNormalPlay = true;
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        ch2Flow = C2_BOSS;
        dLabQueued = true; dUpgradeQueued = true; dBossWarnQueued = true;
        player = &nightElf; nightElf.reset();
        nightElf.setX(150); nightElf.setY(300);
        pulseSystem.unlocked = true; pulseSystem.energy = 20;
        autoSpawnPhase = 6;
        aggregatrixBoss.startEntering();
        for (int i = 0; i < 420; ++i) {
            updateGameplay(keys.data());
            if (i % 60 == 0) { ch2PlayerHP = 3; ch2GameOver = false; gameOver = false; }
        }
        printf("[selftest] scene ch2-aggregatrix: bossState=%d hp=%d bossBullets=%d escorts=%d aliens=%d\n",
               (int)aggregatrixBoss.getState(), aggregatrixBoss.getHp(), (int)aggregatrixBoss.bullets.size(),
               (int)aggregatrixBoss.escorts.size(), ch2AlienMgr.countLiving());

        // 激光命中 / 打空：强制一枚游离盾朝固定点开火，玩家站在线上应掉血，站开不应掉血
        if (!aggregatrixBoss.escorts.empty()) {
            aggregatrixBoss.clearBullets();
            ch2PlayerHP = 5; ch2GameOver = false; gameOver = false;
            nightElf.setInvFrames(0); nightElf.setX(300); nightElf.setY(300);
            Ch2AggregatrixBoss::Escort& le = aggregatrixBoss.escorts[0];
            le.phase = Ch2AggregatrixBoss::E_FIRE; le.timer = 0;
            le.fireX = 600; le.fireY = 300; le.aimX = 300; le.aimY = 300;
            updateGameplay(keys.data());
            bool laserHit = (ch2PlayerHP == 4);
            ch2PlayerHP = 5; ch2GameOver = false; gameOver = false;
            nightElf.setInvFrames(0); nightElf.setX(300); nightElf.setY(120);
            le.phase = Ch2AggregatrixBoss::E_FIRE; le.timer = 0;
            updateGameplay(keys.data());
            bool laserMiss = (ch2PlayerHP == 5);
            printf("[selftest] aggregatrix laser: hit=%d miss=%d\n",
                   laserHit ? 1 : 0, laserMiss ? 1 : 0);
            if (!laserHit || !laserMiss) failures++;
        }
        failures += selfTestRoundTrip("ch2-aggregatrix", keys);

        // ---- 场景 4：第一章 Boss 战（透视背景 + 冲击波 + Telamondo）----
        chapterMgr.selectChapter(0);
        resetGame();
        atStartScreen = false; isNormalPlay = true;
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        bulletMgr.updateParams(6); shockwaveMgr.updateParams(6);
        score = 200; enemiesEnabled = true;
        boss.setY(90); boss.hpRef() = 500; boss.setMaxHp(1000); boss.bonusHpRef() = 0;
        boss.setActive(true); boss.enteringRef() = false;
        boss.phase2TriggeredRef() = true; boss.flashTimerRef() = 0;
        phase = PHASE_BOSS_FIGHT;
        boss.setCh1HealWavesEnabled(true);
        shockwaveMgr.setPending(true);
        player = &trainingPlane; trainingPlane.reset();
        alienMgr.spawnAlien(score); alienMgr.spawnAlien(score);
        for (int i = 0; i < 240; ++i) {
            updateGameplay(keys.data());
            boss.shakeTimerRef() = 0;    // 屏幕抖动会临时切换渲染目标，自检期间关掉
        }
        printf("[selftest] scene ch1-boss: bossHp=%d aliens=%d shockwaves=%d particles=%d\n",
               boss.getHp(), alienMgr.countAlive(), (int)shockwaveMgr.all().size(),
               (int)particleMgr.all().size());
        // README 用的第一章实际战斗截图（仅自检路径，不影响正常游玩）。
        SaveSystem::ensureDir("/tmp/sfss_readme_shots");
        shotBegin(); drawGameplayFrame();
        captureBmp("/tmp/sfss_readme_shots/ch1_boss.bmp");
        shotEnd();
        failures += selfTestRoundTrip("ch1-boss", keys);

        // ---- 场景 5：菜单接线（合成按键驱动真实 stepFrame）----
        failures += uiSelfTest();
        failures += persistSelfTest();
        failures += bgmSelfTest();
        failures += ch2QaSelfTest();

        printf("[selftest] RESULT: %s\n", failures == 0 ? "PASS" : "FAIL");
        return failures == 0 ? 0 : 1;
    }

    // --selftest 专用：清空自检存档目录（main.cpp 把 --selftest 重定向到 /tmp/sfss_selftest）。
    // 保证每次运行从干净状态开始：否则上次遗留的 slot1.sav / .bak 会让
    // "空槽直接保存 / 覆盖确认 / .bak 回退" 的断言随历史变化。
    static void cleanSelfTestDir(const std::string& dir) {
        if (dir.find("sfss_selftest") == std::string::npos) return;   // 只清理明确的临时自检目录
        SaveSystem::ensureDir(dir);
        DIR* d = opendir(dir.c_str());
        if (!d) return;
        struct dirent* e;
        while ((e = readdir(d)) != NULL) {
            std::string n = e->d_name;
            if (n == "." || n == "..") continue;
            std::string full = dir + "/" + n;
            struct stat st;
            if (stat(full.c_str(), &st) == 0 && S_ISREG(st.st_mode)) remove(full.c_str());
        }
        closedir(d);
    }

    // 第二章回归：真实单帧菜单输入 + 顺序推进七段流程（战斗注入命中，保持玩家存活）。
    int ch2QaSelfTest() {
        int failures = 0;
        auto check = [&failures](bool ok, const char* label) {
            printf("[ch2-qa] %s: %s\n", label, ok ? "PASS" : "FAIL");
            if (!ok) failures++;
        };
        std::vector<Uint8> k(SDL_NUM_SCANCODES, 0);
        SaveSystem::ensureDir("/tmp/sfss_ch2_qa");
        auto snap = [this](const char* name) {
            if (!shotBegin()) return;
            drawGameplayFrame();
            if (missionComplete) drawMissionComplete();
            captureBmp((std::string("/tmp/sfss_ch2_qa/") + name + ".bmp").c_str());
            shotEnd();
        };
        bool running = true;
        nodeResetCh2();
        stepFrame(k.data(), false, running);
        snap("01_gate");
        stepFrame(k.data(), true, running);
        check(paused && !gateScene.isOpen(), "gate ESC pauses without skipping");
        SaveArchive before; sideBg->visit(before);
        for (int i = 0; i < 20; ++i) stepFrame(k.data(), false, running);
        SaveArchive after; sideBg->visit(after);
        check(before.buf == after.buf, "pause freezes corridor background");
        stepFrame(k.data(), true, running);
        check(paused && countdown == 3 && !gateScene.isOpen(), "gate ESC resumes via countdown");
        for (int i = 0; i < 185; ++i) stepFrame(k.data(), false, running);
        check(!paused && !gateScene.isOpen(), "countdown returns to gate");
        openLoadScreen(true);
        k[SDL_SCANCODE_ESCAPE] = 1;
        stepFrame(k.data(), true, running);
        k[SDL_SCANCODE_ESCAPE] = 0;
        check(!gateScene.isOpen(), "load menu ESC does not skip gate");
        nodeResetCh2();
        k[SDL_SCANCODE_TAB] = 1;
        stepFrame(k.data(), false, running);
        k[SDL_SCANCODE_TAB] = 0;
        check(gateScene.isOpen() && pulseSystem.energy == 0, "TAB skips gate and consumes pulse energy");

        // 待刷增援的空场不能被误判为追逐战结束。
        nodeCh2ChaseBase(25);
        autoSpawnPhase = 6; autoSpawnQueued = 10; autoSpawnTimer = 1000;
        ch2PhaseTimer = 119;
        updateGameplay(k.data());
        check(ch2Flow == C2_CHASE, "queued reinforcements block lab transition");
        player->setX(WIN_WIDTH + 100);
        updateGameplay(k.data());
        check(player->getX() + player->getNoseOffset() < WIN_WIDTH, "side-scroll stays on screen");
        nightElf.setTripleFire(true); nightElf.setInvFrames(60);
        resetGame();
        check(!nightElf.isTripleFire() && nightElf.getInvFrames() == 0, "restart clears NightElf state");

        // 碰撞盒回归：机身中段命中，翼尖/长机鼻尖端不命中。
        {
            Ch2Trainer t; t.reset(); t.setX(100); t.setY(300);
            check(t.hitByCircle(100, 300, 0), "trainer hitbox body center");
            check(t.hitByCircle(108, 300, 0), "trainer hitbox body forward");
            check(!t.hitByCircle(100, 312, 0), "trainer hitbox ignores wingtip");
            check(!t.hitByCircle(116, 300, 0), "trainer hitbox ignores nose tip");
        }
        {
            NightElf n; n.reset(); n.setX(100); n.setY(300);
            check(n.hitByCircle(120, 300, 0), "NightElf hitbox body");
            check(!n.hitByCircle(134, 300, 0), "NightElf hitbox ignores nose tip");
            check(!n.hitByCircle(100, 314, 0), "NightElf hitbox ignores wingtip");
        }

        // 完整顺序流程：门禁演出不跳过；模拟命中经过游戏现有碰撞逻辑。
        // 沿途存下四张门禁阶段截图，便于人工核对开门/扫描动画（/tmp/sfss_ch2_qa/）。
        nodeResetCh2();
        bool gatePulse = nodeRunUntil(k, 8000, [this]{ return gateScene.getStage() == Ch2GateScene::PULSING
                                                            && !gateScene.groups.empty(); });
        snap("01b_gate_pulse");
        bool gateScan = nodeRunUntil(k, 4000, [this]{ return gateScene.getStage() == Ch2GateScene::SCANNING
                                                            && gateScene.beamTimer >= 150; });
        snap("01c_gate_scan");
        bool gateOpening = nodeRunUntil(k, 4000, [this]{ return gateScene.getStage() == Ch2GateScene::OPENING
                                                            && gateScene.doorOpen >= 0.35; });
        snap("01d_gate_open");
        bool gateReady = nodeRunUntil(k, 20000, [this]{ return gateScene.isFullyOpen() && !dialogueSys.isActive(); });
        snap("01e_gate_full");
        check(gatePulse, "gate pulse sequence reached");
        check(gateScan, "gate scan beam locked");
        check(gateOpening, "gate panels opening");
        check(gateReady, "natural gate dialogue/pulse/scan/open sequence");
        player->setX(660);
        // 淡出中段：验证白场是渐变而不是硬闪
        nodeRunUntil(k, 100, [this]{ return ch2FadeTimer >= 12; });
        snap("01f_gate_fade");
        bool corridor = nodeRunUntil(k, 100, [this]{ return ch2Flow == C2_CORRIDOR; });
        check(corridor && pendingAutoSave, "gate to corridor with autosave marker");
        // 转场中段：飞机从左侧飞入廊桥
        nodeRunUntil(k, 200, [this]{ return ch2FadeTimer >= 55; });
        snap("01g_gate_flyin");
        nodeRunUntil(k, 200, [this]{ return ch2FadeTimer == 0; });
        bool sphere = nodeRunUntil(k, 12000, [this]{ return ch2Flow == C2_SPHERE && sphereBoss.getState() == Ch2SphereBoss::FIGHT; });
        check(sphere, "corridor to sphere fight");
        snap("02_sphere");
        {
            int hp0 = sphereBoss.getHp(), on0 = sphereBoss.countOnSphere();
            int dropped = sphereBoss.hitDiamonds(3);
            check(dropped == 3 && sphereBoss.getHp() == hp0 - dropped
                  && sphereBoss.countOnSphere() == on0 - dropped,
                  "sphere drops 3 diamonds per hit with HP sync");
            snap("02a_sphere_3drop");
        }
        sphereBoss.takeDamage(sphereBoss.getMaxHp());
        bool ghost = nodeRunUntil(k, 1200,
            [this]{ return sphereBoss.getState() == Ch2SphereBoss::SHATTERING
                           && sphereBoss.getStateTimer() >= 55; });
        check(ghost, "sphere black body ghost phase");
        snap("02b_sphere_ghost");
        bool grounded = nodeRunUntil(k, 3000,
            [this]{ return sphereBoss.getState() == Ch2SphereBoss::SHAKING; });
        check(grounded, "sphere debris all grounded before shaking");
        snap("02c_sphere_shake");
        bool chase = nodeRunUntil(k, 6000, [this]{ return ch2Flow == C2_CHASE; });
        check(chase, "sphere shatter to chase");
        snap("03_chase");
        // 第一波从地面升起：确认玩家能看到"刚才散落的菱形"回来
        nodeRunUntil(k, 100, [this]{
            for (const auto& a : ch2AlienMgr.getAliens())
                if (a.active && a.entering && a.enterFrame > 12) return true;
            return false;
        });
        snap("03b_shards_return");
        auto hitAt = [this](double x, double y) {
            Ch1Bullet b = {};
            b.x = x; b.y = y; b.startX = x; b.startY = y;
            b.active = true; b.canDamage = true; b.sideScroll = true;
            bulletMgr.all().push_back(b);
        };
        bool lab = false;
        bool sawPulseTutorial = false;
        bool sawAbsorbHintShot = false;
        for (int i = 0; i < 18000 && ch2Flow == C2_CHASE; ++i) {
            if (skillOrb.state == Ch2SkillOrb::ABSORBING && !sawAbsorbHintShot) {
                sawAbsorbHintShot = true;
                if (shotBegin()) {
                    drawGameplayFrame();
                    captureBmp("/tmp/sfss_ch2_qa/03b2_orb_absorb_hint.bmp");
                    shotEnd();
                }
            }
            if (pulseTutorialActive) {
                if (!sawPulseTutorial && shotBegin()) {
                    drawGameplayFrame();
                    drawPulseTutorial();
                    captureBmp("/tmp/sfss_ch2_qa/03c_pulse_tutorial.bmp");
                    shotEnd();
                }
                sawPulseTutorial = true;
                // The modal ignores keys already held when it appears; simulate a
                // release + fresh confirm so the rest of the flow QA can continue.
                for (int g = 0; g < 4 && pulseTutorialActive; ++g) {
                    std::vector<Uint8> tk = k;
                    tk[SDL_SCANCODE_RETURN] = (g % 2 == 0) ? 1 : 0;
                    nodeStep(tk.data());
                }
                continue;
            }

            nodeHealCh2();
            for (const auto& a : ch2AlienMgr.getAliens())
                if (a.active && !a.entering) hitAt(a.x, a.y);
            for (const auto& e : dmMgr.getEnemies())
                if (e.active && !e.entering && !e.defeated) hitAt(e.x, e.y);
            if (skillOrb.state == Ch2SkillOrb::FLOATING) hitAt(skillOrb.x, skillOrb.y);
            if (skillOrb.isCore()) {
                player->setX((int)skillOrb.x); player->setY((int)skillOrb.y);
                k[SDL_SCANCODE_LSHIFT] = 1;
            } else k[SDL_SCANCODE_LSHIFT] = 0;
            nodeStep(k.data());
        }
        k[SDL_SCANCODE_LSHIFT] = 0;
        if (ch2Flow == C2_AIRLOCK) {
            // 截一张红光锁定舱门的画面
            nodeRunUntil(k, 400, [this]{ return ch2PhaseTimer >= Ch2AirlockScene::LOCK_AT + 30; });
            snap("03b_airlock");
            bool airlockReady = nodeRunUntil(k, 500,
                [this]{ return Ch2AirlockScene::canPass(ch2PhaseTimer); });
            check(airlockReady, "corridor airlock scan and open");
            snap("03c_airlock_open");
            player->setX(725); player->setY(WIN_HEIGHT / 2);
            snap("03d_airlock_pass");
            nodeRunUntil(k, 400, [this]{ return ch2Flow == C2_LAB; });
        }
        lab = ch2Flow == C2_LAB;
        check(lab && pulseSystem.unlocked && score >= 30, "waves/orb/absorption/reinforcements to lab");
        check(sawPulseTutorial, "pulse tutorial shown after orb absorption");
        if (lab) {
            nodeHealCh2();   // 清除此前战斗残留的 gameOver，否则截图会走 gameOver 背景分支
            // 转场中段：飞机从左侧飞入研究室（灯柱正在逐段通电）
            nodeRunUntil(k, 300, [this]{ return ch2FadeTimer >= 55; });
            snap("04b_lab_flyin");
            // 等淡入 + 左侧飞入结束，截到真正的研究室画面
            nodeRunUntil(k, 300, [this]{ return ch2FadeTimer == 0; });
            nodeStep(k.data());
            snap("04_lab");
            nodeHealCh2();
            player->setX(Ch2LabScene::PARK_X); player->setY(Ch2LabScene::PARK_Y);
            bool sawUpgradeFlash = false;
            bool sawNightElfPopup = false;
            bool bossReady = false;
            for (int i = 0; i < 12000 && ch2Flow == C2_LAB; ++i) {
                nodeHealCh2();   // QA 用：清除此前追逐段残留弹幕造成的 game-over
                if (nightElfInfoPopupActive) {
                    if (!sawNightElfPopup) {
                        sawNightElfPopup = true;
                        if (shotBegin()) {
                            drawGameplayFrame();
                            drawNightElfInfoPopup();
                            captureBmp("/tmp/sfss_ch2_qa/04d_nightelf_skillcard.bmp");
                            shotEnd();
                        }
                        check(ch2PlayerHP == NIGHTELF_MAX_HP, "NightElf initial HP is 5");
                    }
                    // 弹窗需要“松开再按”的新鲜确认；这里直接驱动弹窗输入逻辑。
                    std::vector<Uint8> tk = k;
                    for (int g = 0; g < 5 && nightElfInfoPopupActive; ++g) {
                        tk[SDL_SCANCODE_RETURN] = (g % 2 == 0) ? 1 : 0;
                        updateNightElfInfoPopup(tk.data(), false);
                    }
                    k[SDL_SCANCODE_RETURN] = 0;
                    continue;
                }
                nodeStep(k.data());
                if (!sawUpgradeFlash && labUpgradeState == 1
                    && labUpgradeTimer >= NIGHTELF_UPGRADE_SWAP_FRAME) {
                    sawUpgradeFlash = true;
                    snap("04c_upgrade_flash");
                    check(player == &nightElf && ch2PlayerHP == NIGHTELF_MAX_HP,
                          "gold flash swaps trainer to NightElf at 5 HP");
                }
                if (ch2Flow == C2_BOSS) { bossReady = true; break; }
            }
            check(sawUpgradeFlash, "NightElf upgrade gold-flash sequence played");
            check(sawNightElfPopup, "NightElf skill card shown after upgrade music/fx");
            check(bossReady && player == &nightElf, "lab upgrades to NightElf and starts Aggregatrix");
            check(aggregatrixBoss.getMaxHp() == 500, "Aggregatrix max HP is 500");
            nodeRunUntil(k, 1000, [this]{ return aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE1; });
            check(aggregatrixBoss.escorts.size() == 2 &&
                  std::abs((int)aggregatrixBoss.escorts[0].restTimer -
                           (int)aggregatrixBoss.escorts[1].restTimer) == 30,
                  "phase1 escorts stagger scan start by 0.5s");
            ch2PlayerHP = 4.5;   // QA：满 5 心时故意留半颗心，核对 HUD 半心绘制
            snap("05_aggregatrix");
            // 等一枚游离盾进入扫描/锁定/激光，给 QA 留一张"狙线"截图
            nodeRunUntil(k, 700, [this]{
                for (size_t i = 0; i < aggregatrixBoss.escorts.size(); ++i) {
                    int ph = aggregatrixBoss.escorts[i].phase;
                    if (ph == Ch2AggregatrixBoss::E_BLINK || ph == Ch2AggregatrixBoss::E_FIRE) return true;
                }
                return false;
            });
            ch2PlayerHP = NIGHTELF_MAX_HP; ch2GameOver = false; gameOver = false;
            snap("05b_aggregatrix_aim");
            aggregatrixBoss.takeDamage(Ch2AggregatrixBoss::SPLIT_HP);
            check(aggregatrixBoss.getState() == Ch2AggregatrixBoss::SPLIT, "Aggregatrix split threshold");
            nodeRun(k, 34);
            snap("05b2_aggregatrix_split");
            nodeRunUntil(k, 300, [this]{ return aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE2; });
            check(aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE2 &&
                  aggregatrixBoss.escorts.size() == 4, "Aggregatrix splits into four escorts");
            snap("05c_aggregatrix_phase2");
            // v1.2.30：Pulse 释放回 0.5 HP（HUD 显示半颗心）
            ch2PlayerHP = 4.0; ch2GameOver = false; gameOver = false;
            player->setInvFrames(120);
            pulseSystem.unlocked = true;
            pulseSystem.energy = Ch2PulseSystem::MAX_ENERGY;
            shiftWas = false; shiftJustPressed = false;
            k[SDL_SCANCODE_LSHIFT] = 1;
            nodeStep(k.data());
            k[SDL_SCANCODE_LSHIFT] = 0;
            player->setInvFrames(0);
            check(std::fabs(ch2PlayerHP - 4.5) < 1e-6, "pulse release heals 0.5 HP");
            pulseSystem.waves.clear();

            // ---- 僚机（v1.2.31）：每 5 秒锁定一次 → 0.5 秒激光，不伤 Boss ----
            check(wingman.isActive(), "Bryssa wingman joins Aggregatrix fight");
            {
                player->setInvFrames(100000);   // QA：避免僚机测试期间被弹幕打死
                int guard = 0;
                while (!wingman.isFiring() && guard++ < 900) nodeStep(k.data());
                check(wingman.isFiring(), "wingman reaches laser phase");
                int hpBefore = aggregatrixBoss.getHp();
                int fireFrames = 0;
                for (int i = 0; i < 40; ++i) {
                    nodeStep(k.data());
                    if (wingman.isFiring()) fireFrames++;
                }
                check(aggregatrixBoss.getHp() == hpBefore, "wingman laser deals no damage");
                check(fireFrames >= 24 && fireFrames <= 31, "wingman laser lasts about 0.5s");
                // 以“连续两次开火”的间隔验证 5 秒循环（周期内先锁定后开火）
                int s0 = wingman.shotsFired;
                guard = 0;
                while (wingman.shotsFired == s0 && guard++ < 400) nodeStep(k.data());
                int s1 = wingman.shotsFired;
                int tShot1 = wingman.timer;
                guard = 0;
                while (wingman.shotsFired == s1 && guard++ < 400) nodeStep(k.data());
                int cadence = wingman.timer - tShot1;
                check(wingman.shotsFired == s1 + 1 && cadence >= 296 && cadence <= 304,
                      "wingman locks and fires every 5 seconds");
                // 等下一轮激光生长完再截图（玩家固定到画面中部，构图更清楚）
                {
                    guard = 0;
                    while (!wingman.isFiring() && guard++ < 420) nodeStep(k.data());
                    for (int i = 0; i < 12 && wingman.isFiring(); ++i) nodeStep(k.data());
                    player->setX(400); player->setY(330);
                    nodeStep(k.data());
                    snap("05d_wingman_laser");
                }
                player->setInvFrames(0);
            }

            aggregatrixBoss.takeDamage(Ch2AggregatrixBoss::MAX_HP);
            nodeHealCh2();
            aggregatrixBoss.shakeTimer = 0; aggregatrixBoss.shakeX = 0; aggregatrixBoss.shakeY = 0;
            snap("06_aggregatrix_dying");
            nodeRun(k, 62);
            aggregatrixBoss.shakeTimer = 0; aggregatrixBoss.shakeX = 0; aggregatrixBoss.shakeY = 0;
            snap("06b_aggregatrix_death_mid");

            // ---- 第二章结尾过场（v1.2.31.2）：Boss 核心白闪直接接上过场开场 ----
            bool cutscene = nodeRunUntil(k, 400, [this]{ return ch2Flow == C2_ENDING; });
            aggregatrixBoss.shakeTimer = 0; aggregatrixBoss.shakeX = 0; aggregatrixBoss.shakeY = 0;
            snap("06c_ending_open");
            check(cutscene && ch2EndingStarted && !wingman.isActive(),
                  "Aggregatrix death enters ending cutscene");
            if (cutscene) {
                // 纯画面自动播放：无台词、无字幕、无画面文字，不按任何键也持续推进。
                auto cutRun = [&](int frames) { for (int i = 0; i < frames; ++i) nodeStep(k.data()); };
                auto cutRunUntil = [&](int maxFrames, int targetTimer) {
                    for (int i = 0; i < maxFrames; ++i) {
                        nodeStep(k.data());
                        if (endingCutscene.getTimer() >= targetTimer) return true;
                    }
                    return false;
                };
                int t0 = endingCutscene.getTimer();
                cutRun(90);
                check(endingCutscene.getTimer() >= t0 + 88 && !endingCutscene.isWaitingForEnter(),
                      "ending cutscene auto-plays without dialogue or ENTER");
                {
                    SaveArchive w(true); serializeAll(w);
                    int cutT = endingCutscene.getTimer();
                    cutRun(24);
                    SaveArchive rd(false); rd.buf = w.buf;
                    serializeAll(rd);
                    check(!rd.bad && endingCutscene.getTimer() == cutT,
                          "ending cutscene state round-trips through save");
                }
                auto waitCut = [&](int t) {
                    return cutRunUntil(Ch2EndingCutscene::T_DONE + 200, t);
                };
                waitCut(Ch2EndingCutscene::T_RELIEF + 80);
                snap("06d_ending_victory");
                waitCut(Ch2EndingCutscene::T_SILENCE + 120);
                snap("06e_ending_silence");
                waitCut(Ch2EndingCutscene::T_HOLE - 110);
                snap("06f_ending_anomaly");
                waitCut(Ch2EndingCutscene::T_HOLE + 90);
                snap("06g_ending_birth");
                waitCut(Ch2EndingCutscene::T_TETHER + 70);
                snap("06h_ending_tether");
                waitCut(Ch2EndingCutscene::T_SNAP + 8);
                snap("06i_ending_snap");
                waitCut(Ch2EndingCutscene::T_LOSS + 220);
                snap("06j_ending_loss");
                waitCut(Ch2EndingCutscene::T_SINK + 40);
                check(endingCutscene.bellRung, "trainer crosses the horizon (silver bell rung)");
                snap("06k_ending_sink");
                waitCut(Ch2EndingCutscene::T_IMPLODE + 40);
                check(endingCutscene.collapseEventDone && endingCutscene.deviceRevealed,
                      "well implodes; comms array revealed intact");
                snap("06l_ending_collapse");
                waitCut(Ch2EndingCutscene::T_ATTACH + 80);
                check(endingCutscene.deviceAttached, "comms array locks onto NightElf");
                snap("06m_ending_retrieve");
                bool handsOff = false;
                for (int i = 0; i < 8000 && !handsOff; ++i) {
                    nodeStep(k.data());
                    handsOff = (ch2Flow == C2_ENDED);
                }
                check(handsOff && !inNarration && aggregatrixBoss.isDefeated(),
                      "cutscene auto-plays through to C2_ENDED (no Ch2 epilogue narration)");
            }
            // 过场结束 → C2_ENDED（保持黑场）→ MISSION COMPLETE；原 Ch2 结局旁白
            // 已整体并入第三章开场，这里不应再进入旁白。
            for (int i = 0; i < 60 && !missionComplete; ++i) nodeStep(k.data());
            check(missionComplete && !inNarration,
                  "cutscene hands off directly to mission complete");
            nodeRun(k, 80);
            snap("07_ended");
        }

        // ======== 第三、四章（rough 章节）整合自检 ========
        // 只验证 Game 接线（章节切换 / 模块 update+draw / 整机存档 / 收束旁白 / 结算），
        // 模块内部玩法细节由各自的 tests/ch3_smoke.cpp、tests/ch4_smoke.cpp 覆盖。
        {
            chapterMgr.unlockChapter(2);
            chapterMgr.unlockChapter(3);
            auto skipNarration = [&]() {
                for (int i = 0; i < 6000 && inNarration; ++i) {
                    k[SDL_SCANCODE_RETURN] = (i % 2 == 0);
                    updateNarration(k.data());
                }
                k[SDL_SCANCODE_RETURN] = 0;
            };
            auto startChapter = [&](int idx) {
                chapterMgr.selectChapter(idx);
                resetGame();
                atStartScreen = false; atChapterSelect = false; isNormalPlay = false;
                alienMgr.applyChapterConfig(chapterMgr.getConfig());
                bulletMgr.updateParams(0);
                shockwaveMgr.updateParams(0);
                startChapterNarration();
                skipNarration();
            };
            auto snapCap = [this](const char* name) {
                if (!shotBegin()) return;
                drawGameplayFrame();
                if (missionComplete) drawMissionComplete();
                captureBmp((std::string("/tmp/sfss_ch2_qa/") + name + ".bmp").c_str());
                shotEnd();
            };

            // ---- 第三章：镜宫（俯视迷宫）----
            // 先验证第三章开场旁白承接了第二章结尾解释（胜利错觉 → 异常 → 黑洞 →
            // Bryssa 被吞 → 独自归航），再进入俯视模块。
            {
                chapterMgr.selectChapter(2);
                resetGame();
                atStartScreen = false; atChapterSelect = false; isNormalPlay = false;
                alienMgr.applyChapterConfig(chapterMgr.getConfig());
                bulletMgr.updateParams(0);
                shockwaveMgr.updateParams(0);
                startChapterNarration();
                std::string ch3Nar;
                for (int i = 0; i < 3000 && inNarration; ++i) {
                    std::string cur = narration.currentRawText();
                    if (!cur.empty() && ch3Nar.find(cur) == std::string::npos)
                        ch3Nar += cur + "\n";
                    k[SDL_SCANCODE_RETURN] = (i % 2 == 0);
                    updateNarration(k.data());
                }
                k[SDL_SCANCODE_RETURN] = 0;
                check(!inNarration &&
                      ch3Nar.find("Aggregatrix") != std::string::npos &&
                      ch3Nar.find("black hole") != std::string::npos &&
                      ch3Nar.find("Bryssa wakes") != std::string::npos,
                      "chapter 3 opening recaps chapter 2 ending and starts at the wreck");
            }
            check(chapterMode() == 2 && ch3Scene.getPhase() == Ch3GlassPalace::INTRO,
                  "chapter 3 starts the top-down module");
            // 跳过开场醒来演出，进入 1A 探索（第三章内部玩法细节由 tests/ch3_smoke 覆盖）
            ch3Scene.qaSkipIntro();
            dialogueSys.reset();
            for (int i = 0; i < 100; ++i) {
                k[SDL_SCANCODE_D] = (i < 30);
                k[SDL_SCANCODE_SPACE] = 1;
                updateGameplay(k.data());
            }
            k[SDL_SCANCODE_D] = 0;
            k[SDL_SCANCODE_SPACE] = 0;
            check(ch3Scene.getRoomId() == 0 && ch3Scene.getPhase() == Ch3GlassPalace::EXPLORE,
                  "chapter 3 enters room 1A (Eastern Palace entrance)");
            snapCap("08_ch3_explore");
            {
                // 整机存档往返（含新章节模块状态）
                ch3Scene.qaGiveCannon();
                ch3Scene.qaGiveBigKey();
                ch3Scene.qaGiveSmallKeys(1);
                ch3Scene.qaGiveMap();
                ch3Scene.qaGiveCompass();
                ch3Scene.qaSetShards(0x5);
                SaveArchive w(true); serializeAll(w);
                int ph = ch3Scene.getPhase();
                int px = (int)ch3Scene.getPx();
                int frag = ch3Scene.getFragments();
                bool hadCannon = ch3Scene.hasPrismCannon();
                bool hadMap = ch3Scene.hasMapItem();
                bool hadCompass = ch3Scene.hasCompassItem();
                unsigned int shards = ch3Scene.getShardMask();
                for (int i = 0; i < 50; ++i) { k[SDL_SCANCODE_A] = 1; updateGameplay(k.data()); }
                k[SDL_SCANCODE_A] = 0;
                SaveArchive rd(false); rd.buf = w.buf;
                serializeAll(rd);
                check(!rd.bad && ch3Scene.getPhase() == ph &&
                      (int)ch3Scene.getPx() == px && ch3Scene.getFragments() == frag &&
                      ch3Scene.hasPrismCannon() == hadCannon && ch3Scene.getShardMask() == shards &&
                      ch3Scene.hasMapItem() == hadMap && ch3Scene.hasCompassItem() == hadCompass,
                      "chapter 3 state round-trips in Game::serializeAll");
            }
            ch3Scene.qaSkipToBoss();
            ch3Scene.qaSetBossHp(24);   // 一发棱镜炮击破（验证锁定→2 秒→开炮→击破→过场）
            bool ch3Done = false;
            bool cutsceneShot = false;
            for (int i = 0; i < 20000 && !ch3EpilogueStarted; ++i) {
                ch3Scene.qaSetInvincible(1000);
                k[SDL_SCANCODE_SPACE] = 1;
                k[SDL_SCANCODE_LSHIFT] = 1;
                if (ch3Scene.isFinished()) ch3Done = true;
                if (!cutsceneShot && ch3Scene.getPhase() == Ch3GlassPalace::ENDING &&
                    ch3Scene.getCutsceneFrame() == 620) {
                    snapCap("08b_ch3_cutscene");
                    cutsceneShot = true;
                }
                updateGameplay(k.data());
            }
            k[SDL_SCANCODE_SPACE] = 0; k[SDL_SCANCODE_LSHIFT] = 0;
            check(ch3Done || ch3EpilogueStarted, "chapter 3 boss can be defeated in-game");
            check(cutsceneShot, "chapter 3 boss defeat triggers the mirror cutscene");
            check(inNarration, "chapter 3 rolls its closing narration");
            skipNarration();
            for (int i = 0; i < 60; ++i) updateGameplay(k.data());
            check(missionComplete, "chapter 3 reaches mission complete");
            snapCap("08c_ch3_complete");
            // 结算菜单：NEXT CHAPTER → 第四章开头旁白
            {
                mcMenuSelection = 0;
                k[SDL_SCANCODE_RETURN] = 1;
                updateGameplay(k.data());
                k[SDL_SCANCODE_RETURN] = 0;
                updateGameplay(k.data());
                check(chapterMgr.getCurrentIndex() == 3 && inNarration,
                      "mission complete NEXT advances from chapter 3 to chapter 4");
                skipNarration();
                k[SDL_SCANCODE_RETURN] = 0;
                for (int i = 0; i < 20; ++i) updateGameplay(k.data());
            }

            // ---- 第四章：万殖之巢（纵版射击）----
            check(chapterMode() == 3 && ch4Scene.getPhase() == Ch4Nest::INTRO,
                  "chapter 4 starts the vertical module");
            for (int i = 0; i < 140; ++i) {
                k[SDL_SCANCODE_SPACE] = 1;
                updateGameplay(k.data());
            }
            k[SDL_SCANCODE_SPACE] = 0;
            snapCap("09_ch4_zone1");
            ch4Scene.debugGodMode(true);
            ch4Scene.debugSkipTo(Ch4Nest::BOSS1);
            for (int i = 0; i < 240; ++i) { k[SDL_SCANCODE_SPACE] = 1; updateGameplay(k.data()); }
            k[SDL_SCANCODE_SPACE] = 0;
            snapCap("09b_ch4_boss1");
            ch4Scene.debugSkipTo(Ch4Nest::WELL);
            for (int i = 0; i < 360; ++i) { k[SDL_SCANCODE_SPACE] = 1; updateGameplay(k.data()); }
            k[SDL_SCANCODE_SPACE] = 0;
            snapCap("09c_ch4_well");
            ch4Scene.debugSkipTo(Ch4Nest::ESCAPE);
            bool ch4Done = false;
            for (int i = 0; i < 14000 && !ch4EpilogueStarted; ++i) {
                ch4Scene.debugGodMode(true);
                k[SDL_SCANCODE_SPACE] = 1;
                if ((i / 70) % 2) { k[SDL_SCANCODE_LEFT] = 1; k[SDL_SCANCODE_RIGHT] = 0; }
                else { k[SDL_SCANCODE_LEFT] = 0; k[SDL_SCANCODE_RIGHT] = 1; }
                if (ch4Scene.isFinished()) ch4Done = true;
                updateGameplay(k.data());
            }
            k[SDL_SCANCODE_SPACE] = 0; k[SDL_SCANCODE_LEFT] = 0; k[SDL_SCANCODE_RIGHT] = 0;
            check(ch4Done || ch4EpilogueStarted, "chapter 4 escape sequence can be cleared in-game");
            check(inNarration, "chapter 4 rolls its closing narration");
            skipNarration();
            for (int i = 0; i < 60; ++i) updateGameplay(k.data());
            check(missionComplete, "chapter 4 reaches mission complete");
            snapCap("09d_ch4_complete");
            {
                mcMenuSelection = 0;
                k[SDL_SCANCODE_RETURN] = 1;
                updateGameplay(k.data());
                k[SDL_SCANCODE_RETURN] = 0;
                updateGameplay(k.data());
                check(atStartScreen, "chapter 4 RETURN TO MAIN MENU goes back to title");
            }

            // 回到干净的主菜单状态，避免影响后续自检
            resetGame();
            atStartScreen = true; atChapterSelect = false;
            inNarration = false; missionComplete = false;
            chapterMgr.selectChapter(0);
        }

        // 能量条自动充能时序（v1.2.30）：白色 15s、绿色 5s，命中不再充能
        {
            NightElfEnergy pe;
            pe.reset();
            int wf = 0;
            while (!pe.isTripleActive() && wf < 1200) { pe.update(); ++wf; }
            check(wf == 900 && pe.isTripleActive(), "white energy auto-charges in 15s");
            pe.onHit();
            check(pe.isTripleActive(), "white energy hits no longer charge");

            Ch2PulseSystem gp;
            gp.reset();
            gp.unlocked = true;
            gp.energy = 0;
            int pf = 0;
            while (!gp.isFull() && pf < 600) { gp.update(); ++pf; }
            check(pf == 300 && gp.isFull(), "pulse auto-charges in 5s");
        }
        return failures;
    }

    // 菜单流程自检：主菜单→LOAD GAME→AUTO 槽→确认→读档；暂停菜单→RESUME→倒计时；
    // ESC 暂停→SAVE GAME→写槽位。用合成按键状态驱动 stepFrame（与 run() 完全同一条代码路径）。
    int uiSelfTest() {
        printf("[selftest] ui flow (synthetic keys)\n");
        int failures = 0;
        std::vector<Uint8> none(SDL_NUM_SCANCODES, 0);
        std::vector<Uint8> down(SDL_NUM_SCANCODES, 0);  down[SDL_SCANCODE_S] = 1;
        std::vector<Uint8> enter(SDL_NUM_SCANCODES, 0); enter[SDL_SCANCODE_RETURN] = 1;
        std::vector<Uint8> esck(SDL_NUM_SCANCODES, 0);  esck[SDL_SCANCODE_ESCAPE] = 1;
        bool running = true;
        auto step = [&](const std::vector<Uint8>& k, int n, bool escEvent = false) {
            for (int i = 0; i < n; ++i) stepFrame(k.data(), escEvent, running);
        };

        // 0) 先造一个已知存档（AUTO 槽），并记下分数
        resetGame();
        atStartScreen = false; isNormalPlay = true;
        score = 77; ch2PlayerHP = 3;
        std::string werr;
        bool wroteAuto = saveToPath(SaveSystem::slotPath(0), werr);
        int savedScore = score;

        // 1) 主菜单：按 S 走到 LOAD GAME 并进入
        resetGame();
        atStartScreen = true;
        startMenuSelection = 0;
        step(none, 2);
        int loadIdx = -1;
        for (int i = 0; i < startItemCount; ++i) if (startItemId[i] == SI_LOAD) loadIdx = i;
        for (int i = 0; i < loadIdx; ++i) { step(down, 2); step(none, 1); }
        step(enter, 2); step(none, 1);
        bool inLoadScreen = atSaveLoadScreen && saveMenu.screen == SaveMenu::SCR_LOAD && !saveMenuFromPause;
        printf("[selftest] ui write-auto=%s  main menu -> LOAD GAME: %s\n",
               wroteAuto ? "ok" : "FAIL", inLoadScreen ? "ok" : "FAIL");
        if (!wroteAuto || !inLoadScreen) failures++;

        // 2) 选 AUTO 槽 → 确认框 → ENTER 确认 → 读档
        step(enter, 2); step(none, 1);
        bool confirmShown = saveMenu.confirmActive;
        step(enter, 2); step(none, 1);
        bool loaded = (!atSaveLoadScreen && paused && countdown == -1 && saveMenuFromPause);
        printf("[selftest] ui confirm-box=%s  loaded(paused)=%s  score=%d (expect %d)\n",
               confirmShown ? "ok" : "FAIL", loaded ? "ok" : "FAIL", score, savedScore);
        if (!confirmShown || !loaded || score != savedScore) failures++;

        // 3) 暂停菜单 RESUME → 3-2-1 倒计时 → 恢复游戏
        pauseMenuSelection = 0;
        step(enter, 2); step(none, 1);
        bool counting = (paused && countdown == 3);
        step(none, 150);
        bool resumed = (!paused && countdown == -1);
        printf("[selftest] ui countdown-start=%s  resumed=%s\n",
               counting ? "ok" : "FAIL", resumed ? "ok" : "FAIL");
        if (!counting || !resumed) failures++;

        // 4) 游玩中 ESC 暂停 → SAVE GAME → 写入 SLOT 1
        //    U1：保存成功后 GAME SAVED 状态条在保存界面停留 SAVE_SUCCESS_HOLD_FRAMES 帧
        //    （0.9s），再自动返回暂停页；返回后 toast 继续保留约 1.6s。
        //    原断言意图不变（ESC 暂停 / 保存界面 / SLOT 1 写入 score=42），新增停留与返回断言。
        resetGame();
        atStartScreen = false; isNormalPlay = true;
        score = 42;
        step(none, 2);
        step(none, 1, true);          // ESC 事件 → 暂停
        step(none, 2);
        bool pausedByEsc = paused;
        pauseMenuSelection = 1;       // SAVE GAME
        step(enter, 2); step(none, 1);
        bool inSaveScreen = atSaveLoadScreen && saveMenu.screen == SaveMenu::SCR_SAVE && saveMenuFromPause;
        step(enter, 2); step(none, 1);  // 选 SLOT 1（空 → 直接保存）
        SaveMeta m1; std::string merr;
        bool slotOk = SaveSystem::readMeta(SaveSystem::slotPath(1), m1, merr) && m1.score == 42;
        // U1 断言：保存成功时仍在保存界面显示 GAME SAVED，且停留计时已启动
        bool savedVisible = atSaveLoadScreen && saveMenu.statusText == "GAME SAVED" &&
                            saveMenu.statusTimer > 0 && saveSuccessHold > 0 &&
                            saveMenu.statusKind == SaveMenu::ST_SUCCESS;
        SaveSystem::ensureDir("/tmp/sfss_shots");
        shotBegin(); drawSaveLoadScreen();
        captureBmp("/tmp/sfss_shots/07_game_saved.bmp");
        shotEnd();
        // 停留结束后自动返回暂停页，且 toast 仍可见（暂停页 drawStatusOverlay）
        step(none, SAVE_SUCCESS_HOLD_FRAMES + 8);
        bool savedReturned = !atSaveLoadScreen && paused && countdown == -1 && saveMenuFromPause;
        bool savedToast = savedReturned && saveMenu.statusText == "GAME SAVED" && saveMenu.statusTimer > 0;
        shotBegin(); drawGameplayFrame(); drawPauseMenu();
        captureBmp("/tmp/sfss_shots/08_saved_toast_pause.bmp");
        shotEnd();
        // 4b) 覆盖已有槽位：确认框 → ENTER → 同样显示 GAME SAVED 后自动返回 → RESUME 仍可用
        pauseMenuSelection = 1;
        step(enter, 2); step(none, 1);
        bool overwriteScreen = atSaveLoadScreen && saveMenu.screen == SaveMenu::SCR_SAVE;
        step(enter, 2); step(none, 1);          // 选 SLOT 1（已有 → 弹覆盖确认）
        bool overwriteConfirm = saveMenu.confirmActive;
        step(enter, 2); step(none, 1);          // 确认覆盖 → 保存成功停留
        bool overwriteVisible = atSaveLoadScreen && saveMenu.statusText == "GAME SAVED" &&
                                saveSuccessHold > 0;
        step(none, SAVE_SUCCESS_HOLD_FRAMES + 8);
        bool overwriteReturned = !atSaveLoadScreen && paused && countdown == -1;
        pauseMenuSelection = 0;                 // RESUME → 倒计时
        step(enter, 2); step(none, 1);
        bool savedResume = (countdown == 3);
        step(none, 150);
        bool savedPlaying = !paused && countdown == -1;
        printf("[selftest] ui esc-pause=%s  save-screen=%s  slot1-score=%d  saved-visible=%s  auto-return=%s  toast=%s\n",
               pausedByEsc ? "ok" : "FAIL", inSaveScreen ? "ok" : "FAIL", slotOk ? m1.score : -1,
               savedVisible ? "ok" : "FAIL", savedReturned ? "ok" : "FAIL", savedToast ? "ok" : "FAIL");
        printf("[selftest] ui overwrite-confirm=%s  overwrite-saved=%s  overwrite-return=%s  resume=%s/%s\n",
               overwriteConfirm ? "ok" : "FAIL", overwriteVisible ? "ok" : "FAIL",
               overwriteReturned ? "ok" : "FAIL", savedResume ? "ok" : "FAIL", savedPlaying ? "ok" : "FAIL");
        if (!pausedByEsc || !inSaveScreen || !slotOk) failures++;
        if (!savedVisible || !savedReturned || !savedToast) failures++;
        if (!overwriteScreen || !overwriteConfirm || !overwriteVisible ||
            !overwriteReturned || !savedResume || !savedPlaying) failures++;

        // 5) 文件浏览器：进入 → ESC 返回读档列表
        resetGame();
        atStartScreen = true;
        step(none, 2);
        openLoadScreen(false);
        step(none, 2);
        saveMenu.cursor = SaveSystem::SLOT_COUNT;    // BROWSE FILE...
        step(enter, 2); step(none, 1);
        bool inBrowser = (saveMenu.screen == SaveMenu::SCR_BROWSER) && !saveMenu.browser.rows.empty();
        step(esck, 2); step(none, 1);   // ESC 键 → 返回槽位列表（浏览器读的是按键状态，非事件）
        step(none, 2);
        bool backToList = (saveMenu.screen == SaveMenu::SCR_LOAD);
        printf("[selftest] ui browser-open=%s rows=%d  esc-back=%s\n",
               inBrowser ? "ok" : "FAIL", (int)saveMenu.browser.rows.size(), backToList ? "ok" : "FAIL");
        if (!inBrowser || !backToList) failures++;

        // 6) OPTIONS 设置持久化往返（写入 settings.dat 再读回；含 v2 无障碍字段 reduce_shake/reduce_flash）
        aimAssistOn = true; voiceLang = 2;
        audio.setSoundState(3, 9, -2, 4, 1);
        reduceShakeOn = true; reduceFlashOn = true;
        storeSettings();
        aimAssistOn = false; voiceLang = 0;
        audio.setSoundState(7, 7, 0, 0, 0);
        reduceShakeOn = false; reduceFlashOn = false;
        loadSettings();
        bool settingsOk = aimAssistOn && voiceLang == 2 && audio.getBgmVolume() == 3 &&
                          audio.getSfxVolume() == 9 && audio.getEqLow() == -2 &&
                          audio.getEqMid() == 4 && audio.getEqHigh() == 1 &&
                          settings.reduceShake == 1 && settings.reduceFlash == 1 &&
                          reduceShakeOn && reduceFlashOn &&
                          ch3Scene.isReduceShake() && ch3Scene.isReduceFlash() &&
                          ch4Scene.isReduceShake() && ch4Scene.isReduceFlash() &&
                          aggregatrixBoss.isReduceFlash() &&
                          settings.loadedVersion == GameSettings::SETTINGS_VERSION;
        printf("[selftest] ui settings-persist=%s (aim=%d voice=%d bgm=%d sfx=%d eq=%d/%d/%d reduce=%d/%d v%d)\n",
               settingsOk ? "ok" : "FAIL", aimAssistOn ? 1 : 0, voiceLang, audio.getBgmVolume(),
               audio.getSfxVolume(), audio.getEqLow(), audio.getEqMid(), audio.getEqHigh(),
               settings.reduceShake, settings.reduceFlash, settings.loadedVersion);
        if (!settingsOk) failures++;
        // 还原默认无障碍值并写回，避免影响后续自检场景
        reduceShakeOn = false; reduceFlashOn = false;
        storeSettings();
        applyAccessibility();

        // 6b) ACCESSIBILITY（REDUCE SHAKE / REDUCE FLASH）：OPTIONS 5 行 UI 切换、持久化、默认 OFF、
        //     应用到 Ch3/Ch4/Ch2 Boss、越界 clamp、旧 v1 缺键默认 0（新增 1 项检查）。
        bool accOk = false;
        {
            reduceShakeOn = false; reduceFlashOn = false;
            storeSettings(); loadSettings();
            bool defaultOff = !reduceShakeOn && !reduceFlashOn &&
                              settings.reduceShake == 0 && settings.reduceFlash == 0;
            // 真实 UI 路径：暂停 → OPTIONS → 下移两行到 REDUCE SHAKE / REDUCE FLASH → ENTER 切 ON
            resetGame(); atStartScreen = false; isNormalPlay = true;
            step(none, 3);
            step(none, 1, true);                 // ESC → 暂停
            bool pausedOk = paused;
            pauseMenuSelection = 4;              // OPTIONS
            optionCursor = 0;
            step(enter, 2); step(none, 3);
            bool optEntered = atOptionScreen && optionFromPause && optionCursor == 0;
            step(down, 2); step(none, 2);        // → VOICE LANG
            step(down, 2); step(none, 2);        // → REDUCE SHAKE
            step(enter, 2); step(none, 2);       // toggle ON
            bool shakeUiOn = reduceShakeOn && settings.reduceShake == 1 &&
                             ch3Scene.isReduceShake() && ch4Scene.isReduceShake();
            step(down, 2); step(none, 2);        // → REDUCE FLASH
            step(enter, 2); step(none, 2);       // toggle ON
            bool flashUiOn = reduceFlashOn && settings.reduceFlash == 1 &&
                             ch3Scene.isReduceFlash() && ch4Scene.isReduceFlash() &&
                             aggregatrixBoss.isReduceFlash();
            step(esck, 2); step(none, 2);        // OPTIONS → 暂停
            bool backPaused = paused && !atOptionScreen;
            // 内存清零后从磁盘重载：ON 持久化并重新应用到各模块
            reduceShakeOn = false; reduceFlashOn = false;
            loadSettings();
            bool persisted = reduceShakeOn && reduceFlashOn &&
                             settings.reduceShake == 1 && settings.reduceFlash == 1 &&
                             ch3Scene.isReduceShake() && ch3Scene.isReduceFlash() &&
                             ch4Scene.isReduceShake() && ch4Scene.isReduceFlash() &&
                             aggregatrixBoss.isReduceFlash();
            // 越界 clamp：原始 settings.dat 写 9 / -3 → load → 1 / 0
            std::string rawBad = "version 2\nreduce_shake 9\nreduce_flash -3\n";
            bool rawWrote = SaveSystem::writeBytes(SaveSystem::settingsPath(),
                                                   std::vector<unsigned char>(rawBad.begin(), rawBad.end()),
                                                   false, &werr);
            settings.load();
            bool clampOk = rawWrote && settings.reduceShake == 1 && settings.reduceFlash == 0;
            // 旧 v1 文件（无 reduce_* 键）→ 缺键默认 0
            std::string rawV1 = "version 1\naim_assist 1\nvoice_lang 0\nbgm 7\nsfx 7\n"
                                "eq_low 0\neq_mid 0\neq_high 0\n";
            bool v1Wrote = SaveSystem::writeBytes(SaveSystem::settingsPath(),
                                                  std::vector<unsigned char>(rawV1.begin(), rawV1.end()),
                                                  false, &werr);
            settings.load();
            bool v1Ok = v1Wrote && settings.loadedVersion == 1 &&
                        settings.reduceShake == 0 && settings.reduceFlash == 0 && settings.aimAssist == 1;
            // 还原默认 OFF 并写回/应用，避免影响后续自检场景
            reduceShakeOn = false; reduceFlashOn = false;
            aimAssistOn = false; voiceLang = 0;
            storeSettings(); loadSettings();
            paused = false; atOptionScreen = false; optionFromPause = false;
            bool restored = !reduceShakeOn && !reduceFlashOn &&
                            !ch3Scene.isReduceShake() && !ch3Scene.isReduceFlash() &&
                            !ch4Scene.isReduceShake() && !ch4Scene.isReduceFlash();
            accOk = defaultOff && pausedOk && optEntered && shakeUiOn && flashUiOn && backPaused &&
                    persisted && clampOk && v1Ok && restored;
            printf("[selftest] ui accessibility=%s (defaultOff=%d enter=%d shakeUI=%d flashUI=%d "
                   "persist=%d clamp=%d v1=%d restored=%d)\n",
                   accOk ? "PASS" : "FAIL", (int)defaultOff, (int)optEntered, (int)shakeUiOn,
                   (int)flashUiOn, (int)persisted, (int)clampOk, (int)v1Ok, (int)restored);
        }
        if (!accOk) failures++;

        // 7) 跨章节读档：第一章游玩中读取第二章存档（章节/背景/机体必须一起切换）
        chapterMgr.selectChapter(0);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        for (int i = 0; i < 30; ++i) stepFrame(none.data(), false, running);
        chapterMgr.selectChapter(1);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        player = &nightElf; nightElf.reset();
        ch2Flow = C2_CHASE; dChaseQueued = true;
        autoSpawnPhase = 1; autoSpawnQueued = 3; score = 33;
        for (int i = 0; i < 90; ++i) updateGameplay(none.data());
        saveToPath(SaveSystem::slotPath(2), werr);
        chapterMgr.selectChapter(0);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        for (int i = 0; i < 30; ++i) stepFrame(none.data(), false, running);
        bool crossOk = loadFromPath(SaveSystem::slotPath(2), werr) &&
                       chapterMgr.getCurrentIndex() == 1 &&
                       chapterMgr.getConfig().isSideScrolling &&
                       player == (Player*)&nightElf && score == 33 && paused;
        paused = false;                      // 退出暂停，跑一段确认第二章分支不会崩
        for (int i = 0; i < 90; ++i) stepFrame(none.data(), false, running);
        std::vector<uint32_t> pxCross;
        bool crossRender = renderToPixels(pxCross);
        printf("[selftest] ui cross-chapter-load=%s render=%s chapter=%d side=%d\n",
               crossOk ? "ok" : "FAIL", crossRender ? "ok" : "FAIL",
               chapterMgr.getCurrentIndex(), chapterMgr.getConfig().isSideScrolling ? 1 : 0);
        if (!crossOk || !crossRender) failures++;

        // 8) 隐藏 TEST 入口（--test）只改变主菜单项，不影响 LOAD GAME
        bool savedDev = devMode;
        devMode = false; buildStartMenu();
        int normalCount = startItemCount;
        bool normalHasTest = false;
        for (int i = 0; i < startItemCount; ++i) if (startItemId[i] == SI_TEST) normalHasTest = true;
        devMode = true; buildStartMenu();
        bool devHasTest = false;
        for (int i = 0; i < startItemCount; ++i) if (startItemId[i] == SI_TEST) devHasTest = true;
        devMode = savedDev; buildStartMenu();
        bool menuOk = (normalCount == 5 && !normalHasTest && devHasTest);
        printf("[selftest] ui menu-items normal=%d(hidden-test=%s) dev-test=%s\n",
               normalCount, normalHasTest ? "shown" : "hidden", devHasTest ? "shown" : "MISSING");
        if (!menuOk) failures++;

        // 9) 列表最后一项 BACK → 回到主菜单
        resetGame();
        atStartScreen = true;
        step(none, 2);
        openLoadScreen(false);
        step(none, 2);
        saveMenu.cursor = saveMenu.loadRowCount() - 1;
        step(enter, 2); step(none, 1);
        bool backToMenu = (!atSaveLoadScreen && atStartScreen);
        printf("[selftest] ui list-back-to-menu=%s\n", backToMenu ? "ok" : "FAIL");
        if (!backToMenu) failures++;

        // 10) 旧 TEST 模式的对话历史预填充（抽成公共函数后仍可用）
        chapterMgr.selectChapter(0);
        resetGame();
        prepopulateCh1History(180);
        // 注：PH(scr) 的判定是 score > scr（与游戏内的触发条件一致），180 分不会触发 PH(180)
        bool histOk = (dialogueSys.history.size() > 0) && triggeredScores[160] &&
                      triggeredScores[0] && !triggeredScores[195];
        printf("[selftest] ui ch1-history-prefill=%s entries=%d\n",
               histOk ? "ok" : "FAIL", dialogueSys.history.size());
        if (!histOk) failures++;

        // 11) 端到端：用文件浏览器选中一个节点存档并读档（玩家读节点存档的实际路径）
        resetGame();
        atStartScreen = false; isNormalPlay = true;
        score = 66; ch2PlayerHP = 3;
        std::string nodePath = SaveSystem::baseDir() + "/n99_uitest.sav";
        std::string nerr;
        bool nodeWrote = saveToPath(nodePath, nerr);
        score = 5;                               // 改脏，读档后应回到 66
        resetGame();
        atStartScreen = true;
        step(none, 2);
        openLoadScreen(false);
        step(none, 2);
        saveMenu.cursor = SaveSystem::SLOT_COUNT;         // BROWSE FILE...
        step(enter, 2); step(none, 1);
        int rowIdx = -1;
        for (int i = 0; i < (int)saveMenu.browser.rows.size(); ++i)
            if (saveMenu.browser.rows[i].label == "n99_uitest.sav") rowIdx = i;
        bool rowFound = (rowIdx >= 0);
        if (rowFound) {
            saveMenu.browser.cursor = rowIdx;
            saveMenu.browser.clampScroll();
        }
        step(enter, 2); step(none, 1);            // 选中文件 → 确认框
        bool fileConfirm = saveMenu.confirmActive;
        step(enter, 2); step(none, 1);            // ENTER = 读档
        bool fileLoaded = (!atSaveLoadScreen && paused && score == 66);
        printf("[selftest] ui browse-load-node: wrote=%s row=%s confirm=%s loaded=%s score=%d\n",
               nodeWrote ? "ok" : "FAIL", rowFound ? "ok" : "FAIL",
               fileConfirm ? "ok" : "FAIL", fileLoaded ? "ok" : "FAIL", score);
        if (!nodeWrote || !rowFound || !fileConfirm || !fileLoaded) failures++;
        remove(nodePath.c_str());

        // 12) 导出各界面截图，便于人工核对排版（无头渲染，不影响游戏）
        dumpScreens("/tmp/sfss_shots");

        resetGame();
        return failures;
    }

    // ======== 存档完整性自检（S1/S2，Game 层）========
    // 覆盖：.bak 回退（主档损坏/缺失）、主档+备份都坏不污染、CRC 合法但 payload 截短/尾部多余
    // 不污染（含章节/机体指针回滚）、新版本 v11/旧版本 v9 拒绝、AUTO 写失败可见 + 重试。
    // 纯 SaveSystem 层负向矩阵在 tests/save_system_test.cpp。
    static bool serializedStateEqualMasked(std::vector<unsigned char> a, std::vector<unsigned char> b) {
        if (a.size() != b.size()) return false;
        // SaveMeta.savedAt 是写档时的墙上时间（payload 偏移 8..12），比较时跳过
        for (size_t i = 8; i < 12 && i < a.size(); ++i) { a[i] = 0; b[i] = 0; }
        return a == b;
    }
    static bool writeRawForTest(const std::string& path, const std::vector<unsigned char>& bytes) {
        return SaveSystem::writeBytes(path, bytes, /*keepBackup=*/false);
    }
    static void patchU32(std::vector<unsigned char>& file, size_t off, uint32_t v) {
        if (off + 4 <= file.size()) memcpy(file.data() + off, &v, 4);
    }

    int persistSelfTest() {
        printf("[selftest] persistence integrity (backup fallback / corrupt rollback / autosave fail / settings)\n");
        int failures = 0;
        auto check = [&failures](bool ok, const char* label, const std::string& detail = std::string()) {
            printf("[persist] %-56s %s%s%s\n", label, ok ? "PASS" : "FAIL",
                   detail.empty() ? "" : "  ", detail.c_str());
            if (!ok) failures++;
        };
        std::vector<Uint8> none(SDL_NUM_SCANCODES, 0);
        std::vector<Uint8> enter(SDL_NUM_SCANCODES, 0); enter[SDL_SCANCODE_RETURN] = 1;
        bool running = true;
        std::string err;
        const std::string dir = SaveSystem::baseDir();

        // ================= A) 主档损坏/缺失 → .bak 回退 =================
        chapterMgr.selectChapter(1);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        player = &nightElf; nightElf.reset();
        ch2Flow = C2_CHASE; dChaseQueued = true;
        score = 55; ch2PlayerHP = 3;
        const std::string bp = dir + "/n98_backup.sav";
        SaveSystem::removeSidecars(bp);
        remove(bp.c_str());
        bool w1 = saveToPath(bp, err);
        score = 77; ch2PlayerHP = 4;
        bool w2 = saveToPath(bp, err);                 // 轮换：.bak = score 55，主档 = 77
        const std::string bakP = SaveSystem::backupPath(bp);
        bool bakExists = SaveSystem::fileExists(bakP);
        SaveMeta bm; std::string berr;
        bool bakMetaOk = SaveSystem::readMeta(bakP, bm, berr) && bm.score == 55;
        // 破坏主档（payload 翻 1 字节 → CRC 错）；直接覆盖主档，保留 .bak
        std::vector<unsigned char> raw;
        bool rawRead = SaveSystem::readBytes(bp, raw);
        if (raw.size() > 10) raw[raw.size() - 5] ^= 0x5A;
        bool rawWritten = rawRead && writeRawForTest(bp, raw);
        // 槽位摘要回退：主档坏、.bak 好 → 返回备份摘要并标记 fromBackup
        SaveMeta mm; std::string merr;
        bool metaFromBak = SaveSystem::readMeta(bp, mm, merr) && mm.fromBackup && mm.score == 55;
        // 读档回退：先改脏当前状态，再从该路径读档 → 走 .bak，score 回到 55 并进入暂停
        score = 7; ch2PlayerHP = 1;
        bool fromBackup = false; std::string lerr;
        bool loadFromBak = loadFromPath(bp, lerr, &fromBackup);
        check(w1 && w2 && bakExists && bakMetaOk, "save rotates previous good file to hidden .bak",
              std::string("bak=") + (bakExists ? "yes" : "NO") + " bakScore=" + SaveSystem::toStr(bm.score));
        check(rawWritten && metaFromBak, "readMeta/slot meta falls back to .bak when primary corrupt",
              std::string("fromBackup=") + (mm.fromBackup ? "1" : "0"));
        check(loadFromBak && fromBackup && score == 55 && paused,
              "loadFromPath falls back to .bak and reports loadedFromBackup",
              std::string("fromBackup=") + (fromBackup ? "1" : "0") + " score=" + SaveSystem::toStr(score));

        // 主档缺失、仅剩 .bak：仍可恢复
        remove(bp.c_str());
        score = 9;
        bool fromBackup2 = false;
        bool loadMissing = loadFromPath(bp, lerr, &fromBackup2);
        check(loadMissing && fromBackup2 && score == 55, "primary missing + .bak present -> recovers backup",
              "score=" + SaveSystem::toStr(score));

        // 主档与 .bak 都坏：失败且内存状态逐字节回到读档前
        paused = false;
        score = 61; ch2PlayerHP = 3;
        SaveSystem::removeSidecars(bp); remove(bp.c_str());
        bool w3 = saveToPath(bp, err); score = 62; bool w4 = saveToPath(bp, err);
        {
            std::vector<unsigned char> r1, r2;
            if (SaveSystem::readBytes(bp, r1) && r1.size() > 10) { r1[r1.size() - 5] ^= 0xFF; writeRawForTest(bp, r1); }
            if (SaveSystem::readBytes(bakP, r2) && r2.size() > 10) { r2[r2.size() - 5] ^= 0xFF; writeRawForTest(bakP, r2); }
        }
        score = 61; ch2PlayerHP = 3;
        std::vector<unsigned char> snapA;
        bool snapAOk = captureStateSnapshot(snapA);
        bool fb3 = false;
        bool bothBad = loadFromPath(bp, lerr, &fb3);
        std::vector<unsigned char> snapB;
        bool snapBOk = captureStateSnapshot(snapB);
        bool untouched = snapAOk && snapBOk && serializedStateEqualMasked(snapA, snapB);
        check(w3 && w4 && !bothBad && !fb3 && untouched && !paused && chapterMgr.getCurrentIndex() == 1,
              "primary + .bak both corrupt -> load fails, memory state untouched",
              "err=" + lerr);
        SaveSystem::removeSidecars(bp); remove(bp.c_str());

        // A2) UI 路径：主档坏 + .bak 好 → 槽位标 BACKUP、确认框说明读备份、成功后暂停页提示 LOADED FROM BACKUP
        const std::string s4 = SaveSystem::slotPath(4);
        SaveSystem::removeSidecars(s4); remove(s4.c_str());
        chapterMgr.selectChapter(1);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        player = &nightElf; nightElf.reset(); ch2Flow = C2_CHASE; dChaseQueued = true; score = 55;
        saveToPath(s4, err); score = 77; saveToPath(s4, err);      // 轮换：.bak = 55，主档 = 77
        {
            std::vector<unsigned char> f;
            if (SaveSystem::readBytes(s4, f) && f.size() > 10) { f[f.size() - 5] ^= 0x5A; writeRawForTest(s4, f); }
        }
        refreshSlotMeta();
        std::string s4Info;
        saveMenu.fillSlotInfo(slotMeta[4], s4Info);
        bool s4Meta = slotMeta[4].valid && slotMeta[4].fromBackup &&
                      s4Info.find("BACKUP - ") == 0;
        paused = true;
        openLoadScreen(true);
        stepFrame(none.data(), false, running);        // 释放进入边沿
        saveMenu.cursor = 4;                           // SLOT 4
        stepFrame(enter.data(), false, running);       // 选中 → 确认框
        bool s4Confirm = saveMenu.confirmActive &&
                         saveMenu.confirmText.find("LOAD BACKUP SLOT 4") != std::string::npos;
        stepFrame(none.data(), false, running);
        stepFrame(enter.data(), false, running);       // 确认 → 回退 .bak 读档
        stepFrame(none.data(), false, running);
        bool s4Loaded = !atSaveLoadScreen && paused && score == 55 &&
                        saveMenu.statusText == "LOADED FROM BACKUP" &&
                        saveMenu.statusKind == SaveMenu::ST_NOTICE && saveMenu.statusTimer > 0;
        check(s4Meta && s4Confirm && s4Loaded,
              "UI backup fallback: BACKUP slot label + confirm + LOADED FROM BACKUP toast",
              "status=" + saveMenu.statusText);
        SaveSystem::removeSidecars(s4); remove(s4.c_str());
        paused = false;

        // ================= B) CRC 合法但结构错 / 尾部多余 / 版本不符：拒绝且不污染 =================
        // 先造一份合法的第二章存档（让失败读档"先切章再失败"，验证回滚真的撤销了切章/换机）
        chapterMgr.selectChapter(1);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        player = &nightElf; nightElf.reset();
        ch2Flow = C2_CHASE; dChaseQueued = true; score = 77;
        const std::string sp = dir + "/n97_struct.sav";
        SaveSystem::removeSidecars(sp); remove(sp.c_str());
        bool structSaved = saveToPath(sp, err);
        std::vector<unsigned char> good;
        bool goodRead = SaveSystem::readBytes(sp, good);
        std::vector<unsigned char> payload;
        if (goodRead && good.size() > sizeof(SaveHeader))
            payload.assign(good.begin() + sizeof(SaveHeader), good.end());
        // 当前状态切到第一章并改脏：任何失败后的内存都必须回到这个状态
        chapterMgr.selectChapter(0);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        score = 12; baseHP = 7;
        bool setupOk = structSaved && goodRead && !payload.empty();

        auto tryReject = [&](const std::vector<unsigned char>& crafted, const char* label,
                             const char* wantSubstr) {
            writeRawForTest(sp, crafted);
            score = 99; baseHP = 3;              // 故意改脏；失败回滚后应保留这两个值
            // 归一化（防回归）：visit 读路径应是纯函数、不改序列化字节；这里先显式把一次性的
            // "按住输入"边沿位归一化（interactWas→true），这样即使未来有人在读路径引入副作用，
            // 回滚后的字节对比仍保持严格。
            ch3Scene.suppressHeldInput();
            std::vector<unsigned char> before;
            bool beforeOk = captureStateSnapshot(before);
            std::string e;
            bool rejected = !loadFromPath(sp, e);
            std::vector<unsigned char> after;
            bool afterOk = captureStateSnapshot(after);
            bool restored = beforeOk && afterOk && serializedStateEqualMasked(before, after);
            bool stateOk = chapterMgr.getCurrentIndex() == 0 && !chapterMgr.getConfig().isSideScrolling &&
                           score == 99 && baseHP == 3 && player == (Player*)&trainingPlane &&
                           !paused && !atSaveLoadScreen;
            bool msgOk = e.find(wantSubstr) != std::string::npos;
            if (!restored && beforeOk && afterOk && before.size() == after.size()) {
                int shown = 0;
                for (size_t di = 0; di < before.size(); ++di) {
                    if (di >= 8 && di < 12) continue;
                    if (before[di] != after[di]) {
                        printf("[persist]   first state diff @%zu (before=%02X after=%02X)\n",
                               di, before[di], after[di]);
                        if (++shown >= 4) break;
                    }
                }
            }
            check(setupOk && rejected && stateOk && restored && msgOk, label, "err=" + e);
        };

        if (setupOk) {
            // B1) payload 截短一半（CRC 合法）：meta 可读 → 已切章/换机/写入部分字段 → 必须整份回滚
            std::vector<unsigned char> mid(payload.begin(), payload.begin() + payload.size() / 2);
            tryReject(SaveSystem::pack(mid),
                      "CRC-valid truncated payload -> rejected, chapter/state rolled back",
                      "SAVE DATA CORRUPTED");
            // B2) payload 尾部多 1 字节（CRC 合法）：serializeAll 读完仍有剩余 → 拒绝并回滚
            std::vector<unsigned char> tail = payload; tail.push_back(0xAA);
            tryReject(SaveSystem::pack(tail),
                      "CRC-valid payload + 1 trailing byte -> rejected, state rolled back",
                      "TRAILING PAYLOAD");
            // B3) 文件尾部多 1 字节（header 未改）：unpack 直接拒绝
            std::vector<unsigned char> fileTail = good; fileTail.push_back(0xAA);
            tryReject(fileTail, "file with 1 trailing byte -> rejected (trailing data)", "TRAILING DATA");
            // B4) 更新版本 v11（header fmtVer=11）：拒绝，不去读 payload
            std::vector<unsigned char> newer = good;
            patchU32(newer, 8, SAVE_FORMAT_VERSION + 1);   // SaveHeader::fmtVer 偏移 = 8
            tryReject(newer, "newer save (fmtVer 11) -> rejected, state untouched", "NEWER SAVE (v11)");
            // B5) 旧版本 v9：明确拒绝（锁定"不做旧档迁移"策略）
            std::vector<unsigned char> older = good;
            patchU32(older, 8, SAVE_FORMAT_VERSION - 1);
            tryReject(older, "old save (fmtVer 9) -> rejected, state untouched", "OLD SAVE (v9)");
        }
        SaveSystem::removeSidecars(sp); remove(sp.c_str());

        // ================= C) AUTO 写失败可见 + 下一安全边界重试 =================
        chapterMgr.selectChapter(0);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        stepFrame(none.data(), false, running);            // 稳定进入 gameplay
        const std::string blockDir = dir + "/autosave_blocked";
        SaveSystem::ensureDir(blockDir);
        remove(SaveSystem::slotPath(0).c_str());
        SaveSystem::removeSidecars(SaveSystem::slotPath(0));
        autoSavePathOverride = blockDir;                   // 目标是目录 → 写入必败
        autoSaveFailed = false; autoSaveRetryCooldown = 0; autoSaveFailFlash = 0;
        floatingTextMgr.clear();
        pendingAutoSave = true;
        stepFrame(none.data(), false, running);            // AUTO 尝试写入 → 失败
        bool failVisible = autoSaveFailed && pendingAutoSave && autoSaveRetryCooldown > 0;
        bool floatShown = false;
        for (size_t i = 0; i < floatingTextMgr.all().size(); ++i)
            if (std::string(floatingTextMgr.all()[i].text) == "AUTOSAVE FAILED") floatShown = true;
        // 暂停页告警：autoSaveFailed 保持 → drawPauseMenu 绘制 AUTOSAVE FAILED - WILL RETRY（并截图）
        paused = true;
        bool pauseShot = false;
        if (shotBegin()) {
            drawGameplayFrame(); drawPauseMenu();
            SaveSystem::ensureDir("/tmp/sfss_shots");
            pauseShot = captureBmp("/tmp/sfss_shots/06_autosave_failed.bmp");
            shotEnd();
        }
        paused = false;
        // 解除阻塞：冷却结束后在下一次 gameplay 帧自动重试成功
        autoSavePathOverride.clear();
        for (int i = 0; i < 40; ++i) stepFrame(none.data(), false, running);
        SaveMeta am; std::string aerr;
        bool autoWritten = SaveSystem::readMeta(SaveSystem::slotPath(0), am, aerr);
        bool recovered = !pendingAutoSave && !autoSaveFailed && autoWritten;
        check(failVisible && floatShown, "AUTO write failure visible: HUD float + pending retry kept",
              std::string("autoSaveFailed=") + (failVisible ? "1" : "0"));
        check(pauseShot, "AUTO failure warning rendered on pause page (06_autosave_failed.bmp)");
        check(recovered, "AUTO retries at next safe gameplay boundary and succeeds",
              "autoSaveMs=" + SaveSystem::toStr(autoSaveMs) + "ms");

        // ================= D) 旧档槽位明确原因 / 禁止必败 LOAD ANYWAY；手动保存失败留屏 =================
        // D1) 旧版本 v9 存档放进 SLOT 6：槽位显示 OLD SAVE (v9) - INCOMPATIBLE；选中后直接拒绝并说明原因
        chapterMgr.selectChapter(0);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        const std::string s6 = SaveSystem::slotPath(6);
        SaveSystem::removeSidecars(s6); remove(s6.c_str());
        bool s6Wrote = saveToPath(s6, err);
        {
            std::vector<unsigned char> f;
            if (SaveSystem::readBytes(s6, f) && f.size() >= 12) {
                uint32_t v9 = 9;
                memcpy(f.data() + 8, &v9, 4);          // SaveHeader::fmtVer = 9
                writeRawForTest(s6, f);
            }
        }
        refreshSlotMeta();
        bool s6Broken = !slotMeta[6].valid && slotMeta[6].broken &&
                        slotMeta[6].brokenCode == SaveSystem::SE_OLD_FORMAT &&
                        slotMeta[6].brokenText() == "OLD SAVE (v9) - INCOMPATIBLE";
        std::string s6Info;
        saveMenu.fillSlotInfo(slotMeta[6], s6Info);
        bool s6InfoOk = s6Info.find("OLD SAVE (v9)") != std::string::npos;
        paused = true;
        openLoadScreen(true);
        stepFrame(none.data(), false, running);        // 释放进入时的边沿
        saveMenu.cursor = 6;                           // SLOT 6（旧档）
        stepFrame(enter.data(), false, running);       // ENTER → ACT_PICK_LOAD
        stepFrame(none.data(), false, running);
        bool oldRefused = atSaveLoadScreen && !saveMenu.confirmActive &&
                          saveMenu.statusKind == SaveMenu::ST_ERROR &&
                          saveMenu.statusText == "CANNOT LOAD: OLD SAVE (v9) - INCOMPATIBLE";
        closeSaveLoadScreen();
        paused = false;
        check(s6Wrote && s6Broken && s6InfoOk && oldRefused,
              "old-version slot: clear reason shown, load refused without doomed LOAD ANYWAY",
              "status=" + saveMenu.statusText);
        SaveSystem::removeSidecars(s6); remove(s6.c_str());

        // D2) 手动保存写失败：留在保存界面显示 SAVE FAILED，不进入 GAME SAVED 停留
        paused = true;
        openSaveScreen(true);
        saveMenuFromPause = true;
        doSaveTo(blockDir);                            // 目标是目录 → 写失败
        bool saveFailStays = atSaveLoadScreen && saveSuccessHold == 0 &&
                             saveMenu.statusKind == SaveMenu::ST_ERROR &&
                             saveMenu.statusText == "SAVE FAILED: TARGET IS NOT A FILE";
        closeSaveLoadScreen();
        paused = false;
        check(saveFailStays, "manual save failure stays on screen with SAVE FAILED reason",
              "status=" + saveMenu.statusText);
        rmdir(blockDir.c_str());
        resetGame();
        return failures;
    }

    // ======== A3：暂停 → OPTIONS / SOUND / SAVE / LOAD 往返的 BGM 上下文连续性自检 ========
    // 不改 audio.h：game.h 记录发给 audio.h 的 BGM 开关"上升沿"次数（bgmRise*）与最近一次
    // 发送的标志（bgmLast*）。上升沿 = audio.h 里 ch3Audio.reset()/cutAudio.reset()/
    // resetMusicState(MUSIC_CH2) 的触发点：
    //   - 暂停子菜单（OPTIONS/SOUND/SAVE/LOAD 返回暂停）往返：不应增加（BGM 时钟连续）；
    //   - 读档（finishLoad）/ 回主菜单 / 主菜单 OPTIONS / 主菜单 LOAD：按原行为切换与静音。
    int bgmSelfTest() {
        printf("[selftest] bgm continuity across pause submenus (A3)\n");
        int failures = 0;
        auto check = [&failures](bool ok, const char* label) {
            printf("[bgm] %-64s %s\n", label, ok ? "PASS" : "FAIL");
            if (!ok) failures++;
        };
        std::vector<Uint8> none(SDL_NUM_SCANCODES, 0);
        std::vector<Uint8> enter(SDL_NUM_SCANCODES, 0); enter[SDL_SCANCODE_RETURN] = 1;
        std::vector<Uint8> esc(SDL_NUM_SCANCODES, 0); esc[SDL_SCANCODE_ESCAPE] = 1;
        std::vector<Uint8> down(SDL_NUM_SCANCODES, 0); down[SDL_SCANCODE_S] = 1;
        bool running = true;
        auto step = [&](const std::vector<Uint8>& k, int n, bool escEvent = false) {
            for (int i = 0; i < n; ++i) stepFrame(k.data(), escEvent, running);
        };
        auto resumeFromPause = [&]() {
            pauseMenuSelection = 0;
            step(enter, 2); step(none, 2);
            bool counting = (countdown == 3);
            step(none, 160);
            return counting && !paused && countdown == -1;
        };

        // 起始：标题屏，建立干净 BGM 上下文（prev 标志全 false）
        chapterMgr.selectChapter(0);
        resetGame(); atStartScreen = true;
        step(none, 3);
        bool titleClean = !bgmPrevCh2 && !bgmPrevCh3 && !bgmPrevCutscene && bgmRiseCh2 == 0 &&
                          bgmRiseCh3 == 0 && bgmRiseCutscene == 0;

        // ---------- (1) Ch3 探索：暂停 → OPTIONS → SOUND → 返回 → RESUME ----------
        nodeResetCh3();
        step(none, 4);
        bool ch3On = bgmLastCh3 && !bgmLastMuted && bgmRiseCh3 == 1;
        step(none, 1, true);                         // ESC → 暂停
        bool ch3Paused = paused;
        pauseMenuSelection = 4;                      // OPTIONS
        step(enter, 2); step(none, 2);
        bool optNoReset = atOptionScreen && optionFromPause && bgmLastCh3 && bgmLastMuted &&
                          bgmRiseCh3 == 1;
        step(down, 2); step(none, 2);
        step(down, 2); step(none, 2);
        step(down, 2); step(none, 2);
        step(down, 2); step(none, 2);                // cursor → SOUND（OPTIONS 5 行：0 AIM / 1 VOICE / 2 SHAKE / 3 FLASH / 4 SOUND）
        step(enter, 2); step(none, 2);
        bool sndNoReset = atSoundMenu && bgmLastCh3 && bgmLastMuted && bgmRiseCh3 == 1;
        step(esc, 2); step(none, 2);                 // SOUND → OPTIONS
        step(esc, 2); step(none, 2);                 // OPTIONS → 暂停
        bool backNoReset = paused && !atOptionScreen && !atSoundMenu && bgmLastCh3 &&
                           bgmLastMuted && bgmRiseCh3 == 1;
        bool ch3Resumed = resumeFromPause();
        bool ch3Cont = ch3Resumed && bgmLastCh3 && !bgmLastMuted && bgmRiseCh3 == 1;
        check(titleClean && ch3On && ch3Paused && optNoReset && sndNoReset && backNoReset && ch3Cont,
              "Ch3 explore: pause -> OPTIONS/SOUND -> RESUME keeps BGM clock (no reset)");

        // Ch3 暂停 → SAVE GAME（写 SLOT 5）→ GAME SAVED 自动返回 → RESUME；BGM 不重置
        step(none, 1, true);                         // ESC → 暂停
        pauseMenuSelection = 1;                      // SAVE GAME
        step(enter, 2); step(none, 2);
        bool ch3SaveScreen = atSaveLoadScreen && saveMenuFromPause && bgmLastCh3 &&
                             bgmLastMuted && bgmRiseCh3 == 1;
        saveMenu.cursor = 4;                         // SLOT 5（空槽）
        step(enter, 2); step(none, 2);               // 保存 → GAME SAVED 停留
        bool ch3Saved = atSaveLoadScreen && saveSuccessHold > 0 && saveMenu.statusText == "GAME SAVED";
        step(none, SAVE_SUCCESS_HOLD_FRAMES + 8);    // 自动返回暂停页
        bool ch3Back = paused && !atSaveLoadScreen && saveMenu.statusTimer > 0 &&
                       bgmLastCh3 && bgmRiseCh3 == 1;
        bool ch3Resumed2 = resumeFromPause();
        bool ch3Cont2 = ch3Resumed2 && bgmLastCh3 && bgmRiseCh3 == 1;
        check(ch3SaveScreen && ch3Saved && ch3Back && ch3Cont2,
              "Ch3 explore: pause -> SAVE GAME -> GAME SAVED auto-return -> RESUME keeps BGM clock");

        // ---------- (2) Ch2 追逐战：暂停 → OPTIONS / SAVE → RESUME；LOAD 到 Ch3 存档重置 ----------
        chapterMgr.selectChapter(1);
        resetGame(); atStartScreen = false; isNormalPlay = true;
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        bulletMgr.updateParams(1); shockwaveMgr.updateParams(1);
        ch2Flow = C2_CHASE; dChaseQueued = true;
        player = &nightElf; nightElf.reset();
        step(none, 4);
        bool ch2On = bgmLastCh2 && !bgmLastCh3 && !bgmLastCutscene && !bgmLastMuted && bgmRiseCh2 == 1;
        step(none, 1, true);                         // ESC → 暂停
        bool ch2Paused = paused;
        pauseMenuSelection = 4;                      // OPTIONS
        step(enter, 2); step(none, 2);
        bool ch2Opt = atOptionScreen && optionFromPause && bgmLastCh2 && bgmLastMuted && bgmRiseCh2 == 1;
        step(esc, 2); step(none, 2);                 // OPTIONS → 暂停
        bool ch2Back = paused && bgmLastCh2 && bgmLastMuted && bgmRiseCh2 == 1;
        bool ch2Resumed = resumeFromPause();
        bool ch2Cont = ch2Resumed && bgmLastCh2 && !bgmLastMuted && bgmRiseCh2 == 1;
        // 暂停 → SAVE GAME → BACK → RESUME：不重置
        step(none, 1, true);
        pauseMenuSelection = 1; step(enter, 2); step(none, 2);
        bool ch2SaveScreen = atSaveLoadScreen && saveMenuFromPause && bgmLastCh2 && bgmLastMuted &&
                             bgmRiseCh2 == 1;
        step(esc, 2); step(none, 2);                 // ESC 返回暂停
        bool ch2SaveBack = paused && !atSaveLoadScreen && bgmLastCh2 && bgmRiseCh2 == 1;
        bool ch2Resumed2 = resumeFromPause();
        bool ch2Cont2 = ch2Resumed2 && bgmLastCh2 && bgmRiseCh2 == 1;
        check(ch2On && ch2Paused && ch2Opt && ch2Back && ch2Cont && ch2SaveScreen &&
              ch2SaveBack && ch2Cont2,
              "Ch2 chase: pause -> OPTIONS / SAVE -> BACK -> RESUME keeps BGM clock (no reset)");

        // 暂停 → LOAD SLOT 5（Ch3 存档）→ 读档进入另一章：finishLoad 视为新会话 → Ch3 BGM 重置
        step(none, 1, true);                         // ESC → 暂停
        pauseMenuSelection = 2;                      // LOAD GAME
        step(enter, 2); step(none, 2);               // 进入 LOAD 列表
        saveMenu.cursor = 5;                         // SLOT 5（上面存的 Ch3 存档）
        step(enter, 2); step(none, 2);               // 选中 → 确认框
        bool loadConfirm = saveMenu.confirmActive;
        step(enter, 2); step(none, 3);               // 确认读档 → finishLoad（暂停 + 新会话）
        bool loadedCh3 = chapterMgr.getCurrentIndex() == 2 && paused && bgmLastCh3 &&
                         !bgmLastCh2 && !bgmLastCutscene && bgmRiseCh3 == 1;
        check(loadConfirm && loadedCh3,
              "loading a Ch3 save from Ch2 pause resets BGM context (finishLoad = new session)");

        // ---------- (3) Ch2 结尾过场：暂停 → SAVE → BACK → RESUME；过场 BGM 上下文不丢 ----------
        qaStartCh2Ending();                          // 第二章结尾过场开场（C2_ENDING）
        step(none, 4);
        bool cutOn = bgmLastCutscene && !bgmLastCh2 && !bgmLastCh3 && !bgmLastMuted &&
                     bgmRiseCutscene == 1;
        step(none, 1, true);                         // ESC → 暂停
        bool cutPaused = paused;
        pauseMenuSelection = 1;                      // SAVE GAME
        step(enter, 2); step(none, 2);
        bool cutSaveScreen = atSaveLoadScreen && saveMenuFromPause && bgmLastCutscene &&
                             bgmLastMuted && bgmRiseCutscene == 1;
        step(esc, 2); step(none, 2);                 // BACK → 暂停
        bool cutBack = paused && !atSaveLoadScreen && bgmLastCutscene && bgmLastMuted &&
                       bgmRiseCutscene == 1;
        bool cutResumed = resumeFromPause();
        bool cutCont = cutResumed && ch2Flow == C2_ENDING && bgmLastCutscene && !bgmLastMuted &&
                       bgmRiseCutscene == 1;
        check(cutOn && cutPaused && cutSaveScreen && cutBack && cutCont,
              "Ch2 ending: pause -> SAVE -> BACK -> RESUME keeps cutscene BGM clock (no reset)");

        // ---------- (4) 返回主菜单 / 主菜单 OPTIONS / 主菜单 LOAD：切换与静音正常 ----------
        step(none, 1, true);                         // ESC → 暂停
        pauseMenuSelection = 5;                      // BACK TO MAIN MENU
        step(enter, 2); step(none, 2);
        bool backToTitle = atStartScreen && !paused && !bgmLastCh2 && !bgmLastCh3 &&
                           !bgmLastCutscene && bgmLastStart && !bgmLastMuted;
        // 主菜单 → OPTIONS：标题曲继续（startTheme），游戏 BGM 不残留
        int optIdx = -1;
        for (int i = 0; i < startItemCount; ++i) if (startItemId[i] == SI_OPTIONS) optIdx = i;
        if (optIdx >= 0) startMenuSelection = optIdx;
        step(enter, 2); step(none, 2);
        bool menuOpt = atOptionScreen && !optionFromPause && bgmLastStart &&
                       !bgmLastCh2 && !bgmLastCh3 && !bgmLastCutscene && !bgmLastMuted;
        step(esc, 2); step(none, 2);                 // 回主菜单
        bool menuBack = atStartScreen && bgmLastStart && !bgmLastCutscene && !bgmLastCh2 &&
                        !bgmLastCh3 && !bgmLastMuted;
        // 主菜单 → LOAD 屏：标题曲/游戏 BGM 静音（与原行为一致）
        openLoadScreen(false);
        step(none, 2);
        bool menuLoad = atSaveLoadScreen && !saveMenuFromPause && bgmLastMuted &&
                        !bgmLastStart && !bgmLastCh2 && !bgmLastCh3 && !bgmLastCutscene;
        step(esc, 2); step(none, 2);                 // ESC 返回主菜单
        bool loadBack = atStartScreen && !atSaveLoadScreen;
        check(backToTitle && menuOpt && menuBack && menuLoad && loadBack,
              "back-to-title / main-menu OPTIONS / main-menu LOAD keep title & mute behavior");

        resetGame();
        atStartScreen = true;
        return failures;
    }


    // ======== 节点存档生成器（--mknodes）========
    // 目的：替代过时的 TEST 模式。每个节点先把游戏摆到该处状态（必要时空跑若干帧让其
    // 自然推进），再调用与手动存档完全相同的 saveToPath() 落盘 —— 生成的文件在
    // LOAD GAME → BROWSE FILE 里读取即可，等价于原来的跳关，但状态是完整合法的。
    // 维护方式：游戏加了新内容，只要往 nodeTable() 加一条 + 在 buildNodeState() 加一个
    // case，重跑 ./shooter --mknodes 就能刷新全部节点存档。
    struct NodeDef {
        const char* file;
        const char* title;
        const char* desc;
    };

    // UTF-8 显示宽度（中文/全角按 2 列算）——`%-26s` 按字节填充会让中文列错位
    static int dispWidth(const char* s) {
        int w = 0;
        for (const unsigned char* p = (const unsigned char*)s; *p; ++p) {
            if ((*p & 0xC0) == 0x80) continue;    // UTF-8 续字节
            w += (*p < 0x80) ? 1 : 2;
        }
        return w;
    }
    static std::string padTo(const std::string& s, int width) {
        int w = dispWidth(s.c_str());
        if (w >= width) return s;
        return s + std::string((size_t)(width - w), ' ');
    }

    static const int NODE_COUNT = 35;
    static const NodeDef* nodeTable() {
        static const NodeDef t[NODE_COUNT] = {
            // ---- 第一章：透视空战 ----
            {"n01_ch1_start.sav",        "第一章 · 开场",            "分数 0，开场对话中；对话结束敌人出现"},
            {"n02_ch1_score30.sav",      "第一章 · 分数 30",         "冲击波 Lv1（基地炮解锁）"},
            {"n03_ch1_score60.sav",      "第一章 · 分数 60",         "冲击波 Lv2"},
            {"n04_ch1_score90.sav",      "第一章 · 分数 90",         "冲击波 Lv3"},
            {"n05_ch1_score120.sav",     "第一章 · 分数 120",        "冲击波 Lv4 + 首都舰预警对话"},
            {"n06_ch1_score150.sav",     "第一章 · 分数 150",        "冲击波 Lv5"},
            {"n07_ch1_score180.sav",     "第一章 · 分数 180",        "冲击波 Lv6 满级 + 拦截警告"},
            {"n08_ch1_boss_intro.sav",   "第一章 · Boss 登场",       "分数 200：TELAMONDO 登场动画"},
            {"n09_ch1_boss_fight.sav",   "第一章 · Boss 一阶段",     "满血战斗 + 治疗波 + 小怪"},
            {"n10_ch1_boss_absorb.sav",  "第一章 · Boss 吸收阶段",   "二阶段：吸收小怪回血（蓝色吸收光束）"},
            {"n11_ch1_boss_phase2.sav",  "第一章 · Boss 二阶段",     "半血狂暴，纯战斗"},
            {"n12_ch1_boss_1hp.sav",     "第一章 · Boss 剩 1 血",    "快速验证击破演出"},
            {"n13_ch1_boss_defeat.sav",  "第一章 · Boss 击破",       "链式爆炸演出 → MISSION COMPLETE"},
            // ---- 第二章：侧滚廊桥 ----
            {"n14_ch2_start.sav",        "第二章 · 开场",            "门禁前，与 Bryssa 的开场对话中"},
            {"n15_ch2_gate_pulsing.sav", "第二章 · 门禁脉冲",        "Ally 脉冲解锁中，绿色能量条消耗"},
            {"n16_ch2_gate_scan.sav",    "第二章 · 门禁扫描",        "红色扫描光束锁定 + Moonwell AI 对话"},
            {"n17_ch2_gate_open.sav",    "第二章 · 门禁开启",        "大门已开，可向右飞入"},
            {"n18_ch2_corridor.sav",     "第二章 · 廊桥飞行",        "球体出现前的安静飞行段"},
            {"n19_ch2_sphere_enter.sav", "第二章 · 球体入场",        "球体 Boss 随滚动靠近中"},
            {"n20_ch2_sphere_fight.sav", "第二章 · 球体战斗",        "激活完成，橙色格子可输出"},
            {"n21_ch2_sphere_shatter.sav","第二章 · 球体碎裂",       "格子炸开 + 碎片物理演出"},
            {"n22_ch2_chase_wave1.sav",  "第二章 · 追逐战 第1波",    "自动出敌系统：3 只普敌"},
            {"n23_ch2_chase_wave3.sav",  "第二章 · 追逐战 第3波",    "5 只 + 逃跑补位增援，最激烈的一段"},
            {"n24_ch2_danmaku.sav",      "第二章 · 弹幕敌人",        "螺旋弹幕敌人出场"},
            {"n25_ch2_orb_shield.sav",   "第二章 · 技能球护罩",      "18 边形护罩阶段（打 18 下破罩）"},
            {"n26_ch2_orb_absorb.sav",   "第二章 · 技能球吸收",      "按住 Shift 吸收核心充能中"},
            {"n27_ch2_pulse_full.sav",   "第二章 · 脉冲满能量",      "绿色能量满，Shift 可放冲击波"},
            {"n28_ch2_nightelf_triple.sav","第二章 · 暗夜精灵三连发","白色能量满 → 三炮齐射模式"},
            {"n29_ch2_lab.sav",          "第二章 · 中央研究室",      "圆形研究室，暗夜精灵号停在基座"},
            {"n30_ch2_lab_upgrade.sav",  "第二章 · 研究室升级",      "升级动画中（白色粒子汇聚）"},
            {"n31_ch2_boss_intro.sav",   "第二章 · Aggregatrix 登场", "章节 Boss AGGREGATRIX 从核心侧组装六边形盾与游离盾"},
            {"n32_ch2_boss_fight.sav",   "第二章 · Aggregatrix 战斗", "满血：主体弹幕 + 游离盾错开 0.5s 的扫描/锁定/激光"},
            {"n33_ch2_boss_split.sav",   "第二章 · Aggregatrix 分裂", "半血：二变四有丝分裂，四盾各自 5~7 秒激光"},
            {"n34_ch2_boss_dying.sav",   "第二章 · Aggregatrix 击破", "链式爆炸演出 → 纯画面结尾过场 → MISSION COMPLETE"},
            // ---- 第三章：镜宫（迷宫门口默认入口存档） ----
            {"n35_ch3_start.sav",        "第三章 · 迷宫门口",         "1A THE THRESHOLD 入口：开场旁白与醒来演出后，站在 1A 起点可直接探索（全初始状态）"}
        };
        return t;
    }

    // 第一章节点：按分数预填充"分数触发"的对话历史（旧 TEST 模式做法，测试菜单与节点生成器共用）
    void prepopulateCh1History(int score) {
        if (chapterMgr.getConfig().chapterNumber != 1 || score <= 0) return;
        #define PH(scr, spk, ...) \
            if (score > scr) { \
                triggeredScores[scr] = true; \
                dialogueSys.history.add(spk, __VA_ARGS__); \
            }
        PH(0, "Ally (ai copilot)", {"Martha, you're the only one in the air.", "Hold on as long as you can. The base shockwave cannon is charging."}, 2);
        PH(3, "Ally (ai copilot)", {"These enemies are made of energy.", "Destroy them. We can collect the energy."}, 2);
        PH(15, "", {"Tower communication restored."}, 1);
        PH(20, "Tower (ai)", {"Shockwave cannon ready."}, 1);
        if (score > 20) dialogueSys.history.add("Bryssa from Tower", {"A little more energy!"}, 1);
        PH(30, "Tower (ai)", {"Defense system charged.", "More enemies incoming. Keep gathering energy."}, 2);
        PH(40, "Ally (ai copilot)", {"Stay strong, Martha!"}, 1);
        if (score > 40) {
            dialogueSys.history.add("Bryssa from Tower", {"The trainer shares energy with the base.", "You and the base will upgrade together."}, 2);
        }
        PH(50, "Tower (ai)", {"Keep gathering energy."}, 1);
        PH(55, "Ally (ai copilot)", {"System checking.", "Done."}, 2);
        PH(61, "Tower (ai)", {"Base upgraded again."}, 1);
        if (score > 61) dialogueSys.history.add("Bryssa from Tower", {"Radar shows even more enemies! Watch out!"}, 1);
        PH(70, "Ally (ai copilot)", {"System checking result:", "Aiming assist system on this plane.", "You shall find it somewhere."}, 3);
        PH(80, "Ally (ai copilot)", {"I've lost contact with the tower!", "But you and the base can upgrade again soon."}, 2);
        PH(105, "", {"Tower communication restored."}, 1);
        if (score > 105) {
            dialogueSys.history.add("Tower (ai)", {"Massive energy signature detected.", "Analyzing source..."}, 2);
        }
        PH(120, "Bryssa from Tower", {"It's a capital ship.", "Telamondo-class. Martha, this is what the defense system was built for."}, 2);
        PH(160, "Tower (ai)", {"Enemy capital ship approaching.", "Entering weapons range in 40 seconds."}, 2);
        PH(180, "Bryssa from Tower", {"Shockwave Defense System is fully charged", "Martha, just keep them off us!"}, 2);
        PH(195, "Ally (ai copilot)", {"Here it comes...!"}, 1);
        #undef PH
    }

    // ---- 节点构建小工具 ----
    // 单帧推进：必须与主循环同序（背景先更新再 updateGameplay），否则侧滚背景不会滚动，
    // 球体 Boss 会永远卡在 ENTERING（背景停住 = 世界坐标不推进）。
    void nodeStep(const Uint8* keys) {
        if (background) background->update();
        if (sideBg) sideBg->update();
        updateGameplay(keys);
    }
    void nodeRun(const std::vector<Uint8>& keys, int frames) {
        for (int i = 0; i < frames; ++i) nodeStep(keys.data());
    }
    template <class Pred>
    bool nodeRunUntil(const std::vector<Uint8>& keys, int maxFrames, Pred done) {
        for (int i = 0; i < maxFrames; ++i) {
            nodeStep(keys.data());
            if (done()) return true;
        }
        return false;
    }
    void nodeResetCh1(int score) {
        chapterMgr.selectChapter(0);
        resetGame();
        atStartScreen = false; isNormalPlay = true;
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        bulletMgr.updateParams(score / 30);
        shockwaveMgr.updateParams(score / 30);
        this->score = score;
        phase = PHASE_PLAY;
        if (score == 0) lastScore = -1;                     // 让分数 0 的开场对话照常触发
        else { lastScore = score; enemiesEnabled = true; shockwaveMgr.setPending(true); }
        prepopulateCh1History(score);
    }
    void nodeResetCh2() {
        chapterMgr.selectChapter(1);
        resetGame();
        atStartScreen = false; isNormalPlay = true;
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        bulletMgr.updateParams(1);
        shockwaveMgr.updateParams(1);
        player = &ch2Trainer;
        ch2Trainer.reset();
    }
    // 第三章公共底座：跳过 12 页开场旁白与 1A 醒来演出，落在 1A 入口探索状态（全初始）。
    void nodeResetCh3() {
        chapterMgr.selectChapter(2);
        resetGame();
        atStartScreen = false; atChapterSelect = false; atTestSelect = false;
        isNormalPlay = true;
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        bulletMgr.updateParams(0);
        shockwaveMgr.updateParams(0);
        startChapterNarration();
        std::vector<Uint8> enter(SDL_NUM_SCANCODES, 0);
        for (int n = 0; n < 6000 && inNarration; ++n) {
            enter[SDL_SCANCODE_RETURN] = (n % 2 == 0) ? 1 : 0;
            updateNarration(enter.data());
        }
        enter[SDL_SCANCODE_RETURN] = 0;
        inNarration = false;
        dialogueSys.reset();
        ch3Scene.qaSkipIntro();          // PH_EXPLORE / 1A 起点 / 满血 / 无道具 / openLocks=0
    }
    // 旧 TEST 模式的手工外星飞船布场（入场动画/无敌标记与正常出怪一致）
    void nodeSpawnCh1Aliens(int n) {
        for (int i = 0; i < n; ++i) {
            Ch1Alien a;
            a.targetT = 0.15 + (rand() % 700) / 1000.0;
            a.t = a.targetT; a.y = 120.0 + (rand() % 180);
            a.entering = false; a.enterFromTop = false; a.enterFromBoss = false;
            a.invincibleFrames = -1; a.lastHitBySW = -1; a.lastHealHit = -1;
            a.absorbFrame = 0; a.absorbDuration = 0;
            a.absorbStartX = 0; a.absorbStartY = 0; a.beingAbsorbed = false;
            a.alienType = 0;
            a.hp = 3 + rand() % 3; a.maxHp = a.hp;
            a.active = true;
            alienMgr.pushAlien(a);
        }
    }
    void nodeHealCh2() { ch2PlayerHP = ch2PlayerMaxHP(); ch2GameOver = false; gameOver = false; }

    // ---- 摆出第 i 个节点的状态 ----
    void buildNodeState(int i) {
        std::vector<Uint8> k(SDL_NUM_SCANCODES, 0);       // 空按键（玩家静止）
        std::vector<Uint8> fire(SDL_NUM_SCANCODES, 0);    // 按住射击
        fire[SDL_SCANCODE_SPACE] = 1;
        std::vector<Uint8> shift(SDL_NUM_SCANCODES, 0);   // 按住 Shift（技能球吸收）
        shift[SDL_SCANCODE_LSHIFT] = 1;

        switch (i) {
            // ---------- 第一章 ----------
            case 0:   // 开场（分数 0，开场对话中）
                nodeResetCh1(0);
                nodeRun(k, 70);
                break;
            case 1: case 2: case 3: case 4: case 5: case 6: {   // 分数 30/60/90/120/150/180
                static const int sc[6] = {30, 60, 90, 120, 150, 180};
                nodeResetCh1(sc[i - 1]);
                nodeRun(fire, 120);       // 打一会儿：画面里有子弹/敌机/冲击波
                break;
            }
            case 7:   // Boss 登场动画
                nodeResetCh1(200);
                boss.trigger();
                phase = PHASE_BOSS_INTRO;
                alienMgr.setAllInvincible();
                nodeSpawnCh1Aliens(5);
                nodeRun(k, 55);           // 停在下降途中
                break;
            case 8:   // Boss 一阶段（满血 + 治疗波）
                nodeResetCh1(200);
                boss.setY(90); boss.hpRef() = 1000; boss.setMaxHp(1000); boss.bonusHpRef() = 0;
                boss.setActive(true); boss.enteringRef() = false;
                boss.phase2TriggeredRef() = false; boss.flashTimerRef() = 0;
                phase = PHASE_BOSS_FIGHT;
                boss.setCh1HealWavesEnabled(true);
                shockwaveMgr.setPending(true);
                nodeSpawnCh1Aliens(3);
                nodeRun(fire, 150);
                break;
            case 9:   // 二阶段 · 吸收小怪回血（旧 "BOSS PH.2" 的原型，带怪）
                nodeResetCh1(200);
                boss.setY(90); boss.hpRef() = 520; boss.setMaxHp(1000); boss.bonusHpRef() = 0;
                boss.setActive(true); boss.enteringRef() = false;
                boss.phase2TriggeredRef() = true; boss.flashTimerRef() = 0;
                phase = PHASE_BOSS_PHASE2;
                boss.setCh1HealWavesEnabled(false);
                nodeSpawnCh1Aliens(5);
                nodeRun(k, 110);          // 吸收状态机跑起来（蓝色吸收光束）
                break;
            case 10:  // 二阶段 · 吸收结束后的半血持续战斗
                // 注：正常流程里 PHASE_BOSS_PHASE2 是"吸收小怪"阶段，吸收结束会回到
                // PHASE_BOSS_FIGHT（phase2Triggered 保持 true）——这里就是那个状态
                nodeResetCh1(200);
                boss.setY(90); boss.hpRef() = 500; boss.setMaxHp(1000); boss.bonusHpRef() = 0;
                boss.setActive(true); boss.enteringRef() = false;
                boss.phase2TriggeredRef() = true; boss.flashTimerRef() = 0;
                phase = PHASE_BOSS_FIGHT;
                boss.setCh1HealWavesEnabled(true);
                shockwaveMgr.setPending(true);
                nodeSpawnCh1Aliens(2);
                nodeRun(fire, 90);
                break;
            case 11:  // Boss 剩 1 HP（验证击破流程）
                nodeResetCh1(200);
                boss.setY(90); boss.hpRef() = 1; boss.setMaxHp(1000); boss.bonusHpRef() = 0;
                boss.setActive(true); boss.enteringRef() = false;
                boss.phase2TriggeredRef() = true; boss.flashTimerRef() = 0;
                phase = PHASE_BOSS_FIGHT;
                boss.setCh1HealWavesEnabled(true);
                shockwaveMgr.setPending(true);
                nodeRun(k, 40);
                break;
            case 12:  // 击破演出
                nodeResetCh1(200);
                boss.setY(90); boss.hpRef() = 0; boss.bonusHpRef() = 0;
                boss.setActive(true); boss.enteringRef() = false;
                phase = PHASE_BOSS_DEFEAT;
                bossDefeatTimer = 0;
                nodeSpawnCh1Aliens(3);
                nodeRun(k, 70);           // 链式爆炸中
                break;

            // ---------- 第二章 ----------
            case 13:  // 开场：门禁前对话
                nodeResetCh2();
                nodeRun(k, 40);
                break;
            case 14:  // 门禁 · Ally 脉冲解锁
                nodeResetCh2();
                dialogueSys.reset();
                dGateQueued = true;
                nodeRunUntil(k, 900, [this]{ return gateScene.getStage() == Ch2GateScene::PULSING
                                                  && !gateScene.groups.empty(); });
                nodeRun(k, 10);
                break;
            case 15:  // 门禁 · 扫描锁定（Moonwell AI 对话）
                nodeResetCh2();
                dialogueSys.reset();
                dGateQueued = true;
                nodeRunUntil(k, 1600, [this]{ return gateScene.getStage() == Ch2GateScene::SCANNING; });
                nodeRun(k, 40);
                break;
            case 16:  // 门禁 · 大门开启
                nodeResetCh2();
                dialogueSys.reset();
                dGateQueued = true; dMoonwellQueued = true;
                gateScene.skipToOpen();
                player->setX(520); player->setY(WIN_HEIGHT / 2);
                nodeRun(k, 45);
                break;
            case 17:  // 廊桥飞行（球体出现前）
                nodeResetCh2();
                dialogueSys.reset();
                dGateQueued = true; dMoonwellQueued = true;
                gateScene.skipToOpen();
                player->setX(660); player->setY(WIN_HEIGHT / 2);   // 飞过 x=640 → 白淡入转场
                nodeRunUntil(k, 600, [this]{ return ch2Flow == C2_CORRIDOR; });
                dialogueSys.reset();
                nodeRun(k, 80);
                break;
            case 18:  // 球体 Boss · 滚动入场
                nodeCh2PreSphere(k);
                nodeRunUntil(fire, 900, [this]{ return sphereBossActive
                                                  && sphereBoss.getState() == Ch2SphereBoss::ENTERING; });
                nodeRun(k, 70);
                break;
            case 19:  // 球体 Boss · 激活完成可输出
                nodeCh2PreSphere(k);
                nodeCh2SphereToFight(k);
                nodeRun(fire, 80);
                break;
            case 20:  // 球体 Boss · 碎裂崩塌
                nodeCh2PreSphere(k);
                nodeCh2SphereToFight(k);
                for (int n = 0; n < 40 && sphereBoss.getState() == Ch2SphereBoss::FIGHT; ++n) {
                    sphereBoss.takeDamage(30);
                    nodeRun(k, 6);
                }
                nodeRunUntil(k, 600, [this]{ return sphereBoss.getState() == Ch2SphereBoss::SHATTERING; });
                nodeRun(k, 60);
                break;
            case 21:  // 追逐战 · 第 1 波
                nodeCh2ChaseBase(score);
                autoSpawnPhase = 1; autoSpawnQueued = 3; autoSpawnTimer = 0;
                autoSpawnScoreBase = score; autoSpawnAliveLast = 0; autoSpawnKillsLast = 0;
                nodeRun(fire, 110);
                break;
            case 22:  // 追逐战 · 第 3 波 + 增援
                nodeCh2ChaseBase(score);
                autoSpawnPhase = 5; autoSpawnQueued = 5; autoSpawnTimer = 0;
                autoSpawnScoreBase = score; autoSpawnAliveLast = 0; autoSpawnKillsLast = 0;
                nodeRun(fire, 240);
                break;
            case 23:  // 弹幕敌人（螺旋弹幕）
                nodeCh2ChaseBase(score);
                dmMgr.spawnEnemy();
                nodeRun(fire, 120);
                break;
            case 24:  // 技能球 · 护罩阶段
                nodeCh2ChaseBase(score);
                skillOrb.spawn(540.0, 220.0);
                pulseOrbDropped = true;
                nodeRun(fire, 70);
                break;
            case 25:  // 技能球 · 吸收充能中
                nodeCh2ChaseBase(score);
                skillOrb.spawn(540.0, 220.0);
                pulseOrbDropped = true;
                for (int n = 0; n < 18; ++n) skillOrb.registerHit(particleMgr, audio);   // 直接打掉护罩
                pulseSystem.energy = 0;            // 吸收前提：绿条必须是空的
                pulseSystem.draining = false;
                player->setX((int)skillOrb.x - 70); player->setY((int)skillOrb.y);
                nodeRun(shift, 70);
                nodeHealCh2();
                break;
            case 26:  // 脉冲能量满
                nodeCh2ChaseBase(score);
                pulseSystem.unlocked = true;
                pulseSystem.energy = Ch2PulseSystem::MAX_ENERGY;
                ch2AlienMgr.forceSpawn(); ch2AlienMgr.forceSpawn(); ch2AlienMgr.forceSpawn();
                dmMgr.spawnEnemy();
                nodeRun(k, 55);
                nodeHealCh2();
                break;
            case 27:  // 暗夜精灵号 · 白色能量满（三连发）
                nodeCh2ChaseBase(score);
                player = &nightElf;
                nightElf.reset();
                nightElf.setX(140); nightElf.setY(300);
                ch2PlayerHP = NIGHTELF_MAX_HP;
                pulseSystem.unlocked = true;
                pulseSystem.energy = 12;
                nightElfEnergy.reset();
                nightElfEnergy.setEnergy(NightElfEnergy::MAX_ENERGY);
                nightElfEnergy.checkTripleTrigger();
                ch2AlienMgr.forceSpawn(); ch2AlienMgr.forceSpawn(); ch2AlienMgr.forceSpawn();
                nodeRun(fire, 70);
                nodeHealCh2();
                break;
            case 28:  // 中央研究室（抵达）
                nodeCh2LabBase();
                nodeRun(k, 45);
                break;
            case 29:  // 研究室 · 升级动画中
                nodeCh2LabBase();
                player->setX(Ch2LabScene::PARK_X); player->setY(Ch2LabScene::PARK_Y);
                nodeRunUntil(k, 300, [this]{ return labUpgradeState == 1; });
                nodeRun(k, 25);
                break;
            case 30:  // Aggregatrix 登场
                nodeCh2BossBase(false);
                nodeRun(k, 55);
                break;
            case 31:  // Aggregatrix 战斗
                nodeCh2BossBase(false);
                nodeCh2BossToFight(k);
                nodeRun(fire, 110);
                nodeHealCh2();
                break;
            case 32:  // Aggregatrix 分裂（半血 → 二变四）
                nodeCh2BossBase(false);
                nodeCh2BossToFight(k);
                aggregatrixBoss.hp = Ch2AggregatrixBoss::SPLIT_HP + 5;
                aggregatrixBoss.takeDamage(10);                     // → SPLIT
                nodeRunUntil(k, 300, [this]{ return aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE2; });
                nodeRun(fire, 90);
                nodeHealCh2();
                break;
            case 33:  // Aggregatrix 击破演出
                nodeCh2BossBase(false);
                nodeCh2BossToFight(k);
                aggregatrixBoss.hp = 5;
                aggregatrixBoss.takeDamage(10);                     // → DYING（未到过场交接）
                nodeRun(k, 40);
                nodeHealCh2();
                break;

            // ---------- 第三章 ----------
            case 34:  // 第三章 · 迷宫门口（1A 入口，开场后可直接探索）
                nodeResetCh3();
                nodeRun(k, 30);           // 让 1A 房间淡入/标题卡/初始对象稳定
                break;
        }
    }

    // 第二章公共底座：门禁前 → 廊桥 → 球体出现（供球体/追逐/技能球节点复用）
    void nodeCh2PreSphere(const std::vector<Uint8>& keys) {
        nodeResetCh2();
        dialogueSys.reset();
        dGateQueued = true; dMoonwellQueued = true;
        gateScene.skipToOpen();
        player->setX(660); player->setY(WIN_HEIGHT / 2);   // 飞过 x=640 → 白淡入转场
        nodeRunUntil(keys, 600, [this]{ return ch2Flow == C2_CORRIDOR; });
        dialogueSys.reset();
        dChaseQueued = true;
    }
    void nodeCh2SphereToFight(const std::vector<Uint8>& keys) {
        nodeRunUntil(keys, 2400, [this]{ return sphereBossActive
                                            && sphereBoss.getState() == Ch2SphereBoss::FIGHT; });
    }
    // 第二章追逐战底座：跳过门禁与球体，直接进入追逐段
    void nodeCh2ChaseBase(int sc) {
        nodeResetCh2();
        dialogueSys.reset();
        dGateQueued = true; dMoonwellQueued = true; dSphereIntroQueued = true;
        dSphereActQueued = true; dChaseQueued = true;
        gateScene.skipToOpen();
        sphereBossActive = false;
        sphereBoss.reset();
        ch2Flow = C2_CHASE;
        autoSpawnPhase = 0; autoSpawnQueued = 0; autoSpawnTimer = 0;
        score = sc;
        player = &nightElf;
        nightElf.reset();
        nightElf.setX(140); nightElf.setY(300);
        ch2PlayerHP = NIGHTELF_MAX_HP;
        pulseSystem.unlocked = true;
        pulseSystem.energy = 8;
        autoSpawnScoreBase = score; autoSpawnAliveLast = 0; autoSpawnKillsLast = 0;
    }
    void nodeCh2LabBase() {
        nodeResetCh2();
        dialogueSys.reset();
        dGateQueued = true; dMoonwellQueued = true; dSphereIntroQueued = true;
        dSphereActQueued = true; dChaseQueued = true; dLabQueued = false;
        gateScene.skipToOpen();
        sphereBossActive = false;
        sphereBoss.reset();
        ch2Flow = C2_LAB;
        ch2LabInitDone = false;
        autoSpawnPhase = 0;
        score = 25;
        player = &ch2Trainer;
        ch2Trainer.reset();
        player->setX(300); player->setY(Ch2LabScene::PARK_Y);
        pulseSystem.unlocked = true;
        pulseSystem.energy = Ch2PulseSystem::MAX_ENERGY;
    }
    void nodeCh2BossBase(bool keepDialogue) {
        nodeResetCh2();
        if (!keepDialogue) dialogueSys.reset();
        dGateQueued = true; dMoonwellQueued = true; dSphereIntroQueued = true;
        dSphereActQueued = true; dChaseQueued = true; dLabQueued = true;
        dUpgradeQueued = true; dBossWarnQueued = true;
        gateScene.skipToOpen();
        sphereBossActive = false;
        sphereBoss.reset();
        ch2Flow = C2_BOSS;
        score = 25;
        player = &nightElf;
        nightElf.reset();
        nightElf.setX(150); nightElf.setY(300);
        ch2PlayerHP = NIGHTELF_MAX_HP;
        pulseSystem.unlocked = true;
        pulseSystem.energy = Ch2PulseSystem::MAX_ENERGY;
        autoSpawnPhase = 6;                 // 右侧能量墙重新开启
        aggregatrixBoss.startEntering();
    }
    void nodeCh2BossToFight(const std::vector<Uint8>& keys) {
        nodeRunUntil(keys, 1200, [this]{ return aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE1; });
    }

    // ---- 节点状态自校验：确认 buildNodeState() 真的把游戏摆到了该节点 ----
    // 返回 nullptr 表示通过，否则返回失败原因（写进日志，避免"生成成功但节点内容不对"）
    const char* nodeVerify(int i, char* buf, size_t n) {
        switch (i) {
            case 0:  return (score == 0 && dialogueSys.isActive()) ? nullptr : "expect ch1 opening dialogue";
            case 1:  return (score == 30)  ? nullptr : "expect score 30";
            case 2:  return (score == 60)  ? nullptr : "expect score 60";
            case 3:  return (score == 90)  ? nullptr : "expect score 90";
            case 4:  return (score == 120) ? nullptr : "expect score 120";
            case 5:  return (score == 150) ? nullptr : "expect score 150";
            case 6:  return (score == 180) ? nullptr : "expect score 180";
            case 7:  if (phase == PHASE_BOSS_INTRO) return nullptr;
                     snprintf(buf, n, "expect INTRO (phase=%d)", (int)phase); return buf;
            case 8:  if (phase == PHASE_BOSS_FIGHT) return nullptr;
                     snprintf(buf, n, "expect FIGHT (phase=%d hp=%d)", (int)phase, boss.getHp()); return buf;
            case 9:  if (phase == PHASE_BOSS_PHASE2) return nullptr;
                     snprintf(buf, n, "expect PHASE2 absorb (phase=%d hp=%d)", (int)phase, boss.getHp()); return buf;
            case 10: if (phase == PHASE_BOSS_FIGHT && boss.isPhase2Triggered()) return nullptr;
                     snprintf(buf, n, "expect phase2 fight (phase=%d p2=%d hp=%d)", (int)phase,
                              boss.isPhase2Triggered() ? 1 : 0, boss.getHp()); return buf;
            case 11: if (phase == PHASE_BOSS_FIGHT && boss.getHp() <= 1) return nullptr;
                     snprintf(buf, n, "expect boss hp1 (phase=%d hp=%d)", (int)phase, boss.getHp()); return buf;
            case 12: if (phase == PHASE_BOSS_DEFEAT) return nullptr;
                     snprintf(buf, n, "expect DEFEAT (phase=%d)", (int)phase); return buf;
            case 13: return (ch2Flow == C2_GATE && dialogueSys.isActive()) ? nullptr : "expect gate dialogue";
            case 14: if (gateScene.getStage() == Ch2GateScene::PULSING) return nullptr;
                     snprintf(buf, n, "expect PULSING (stage=%d groups=%d)", (int)gateScene.getStage(), (int)gateScene.groups.size()); return buf;
            case 15: if (gateScene.getStage() == Ch2GateScene::SCANNING) return nullptr;
                     snprintf(buf, n, "expect SCANNING (stage=%d)", (int)gateScene.getStage()); return buf;
            case 16: if (gateScene.isOpen()) return nullptr;
                     snprintf(buf, n, "expect OPEN (stage=%d door=%.2f)", (int)gateScene.getStage(), gateScene.doorOpen); return buf;
            case 17: if (ch2Flow == C2_CORRIDOR && !sphereBossActive) return nullptr;
                     snprintf(buf, n, "expect CORRIDOR (flow=%d sphereActive=%d)", ch2Flow, sphereBossActive ? 1 : 0); return buf;
            case 18: if (sphereBossActive && sphereBoss.getState() == Ch2SphereBoss::ENTERING) return nullptr;
                     snprintf(buf, n, "expect sphere ENTERING (active=%d state=%d flow=%d)", sphereBossActive ? 1 : 0, (int)sphereBoss.getState(), ch2Flow); return buf;
            case 19: if (sphereBoss.getState() == Ch2SphereBoss::FIGHT) return nullptr;
                     snprintf(buf, n, "expect sphere FIGHT (state=%d flow=%d)", (int)sphereBoss.getState(), ch2Flow); return buf;
            case 20: if (sphereBoss.getState() >= Ch2SphereBoss::SHATTERING &&
                         sphereBoss.getState() <= Ch2SphereBoss::SHAKING) return nullptr;
                     snprintf(buf, n, "expect sphere SHATTER (state=%d)", (int)sphereBoss.getState()); return buf;
            case 21: if (ch2Flow == C2_CHASE && ch2AlienMgr.countLiving() > 0) return nullptr;
                     snprintf(buf, n, "expect wave1 aliens (flow=%d alive=%d)", ch2Flow, ch2AlienMgr.countLiving()); return buf;
            case 22: if (ch2Flow == C2_CHASE && ch2AlienMgr.countLiving() >= 3) return nullptr;
                     snprintf(buf, n, "expect wave3 aliens (flow=%d alive=%d)", ch2Flow, ch2AlienMgr.countLiving()); return buf;
            case 23: if (!dmMgr.getEnemies().empty()) return nullptr;
                     snprintf(buf, n, "expect danmaku enemy (n=%d)", (int)dmMgr.getEnemies().size()); return buf;
            case 24: if (skillOrb.state == Ch2SkillOrb::FLOATING) return nullptr;
                     snprintf(buf, n, "expect orb FLOATING (state=%d shield=%d)", (int)skillOrb.state, skillOrb.shieldHp); return buf;
            case 25: if (skillOrb.state == Ch2SkillOrb::ABSORBING && pulseSystem.energy > 0) return nullptr;
                     snprintf(buf, n, "expect orb ABSORBING (state=%d timer=%d energy=%d)", (int)skillOrb.state, skillOrb.absorbTimer, pulseSystem.energy); return buf;
            case 26: if (pulseSystem.isFull()) return nullptr;
                     snprintf(buf, n, "expect pulse FULL (energy=%d unlocked=%d)", pulseSystem.energy, pulseSystem.unlocked ? 1 : 0); return buf;
            case 27: if (player == (Player*)&nightElf && nightElfEnergy.isTripleActive()) return nullptr;
                     snprintf(buf, n, "expect nightelf TRIPLE (nightelf=%d triple=%d)", player == (Player*)&nightElf ? 1 : 0, nightElfEnergy.isTripleActive() ? 1 : 0); return buf;
            case 28: if (ch2Flow == C2_LAB && labUpgradeState == 0) return nullptr;
                     snprintf(buf, n, "expect LAB arrival (flow=%d upgrade=%d)", ch2Flow, labUpgradeState); return buf;
            case 29: if (ch2Flow == C2_LAB && labUpgradeState == 1) return nullptr;
                     snprintf(buf, n, "expect LAB upgrade anim (flow=%d upgrade=%d t=%d)", ch2Flow, labUpgradeState, labUpgradeTimer); return buf;
            case 30: if (aggregatrixBoss.getState() == Ch2AggregatrixBoss::ENTERING) return nullptr;
                     snprintf(buf, n, "expect aggregatrix ENTERING (state=%d)", (int)aggregatrixBoss.getState()); return buf;
            case 31: if (aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE1) return nullptr;
                     snprintf(buf, n, "expect aggregatrix PHASE1 (state=%d hp=%d)", (int)aggregatrixBoss.getState(), aggregatrixBoss.getHp()); return buf;
            case 32: if (aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE2 &&
                         (int)aggregatrixBoss.escorts.size() == 4) return nullptr;
                     snprintf(buf, n, "expect aggregatrix PHASE2 (state=%d hp=%d escorts=%d)",
                              (int)aggregatrixBoss.getState(), aggregatrixBoss.getHp(),
                              (int)aggregatrixBoss.escorts.size()); return buf;
            case 33: if (aggregatrixBoss.getState() == Ch2AggregatrixBoss::DYING && !aggregatrixBoss.isDefeated()) return nullptr;
                     snprintf(buf, n, "expect aggregatrix DYING (state=%d defeated=%d)", (int)aggregatrixBoss.getState(), aggregatrixBoss.isDefeated() ? 1 : 0); return buf;
            case 34:
                if (chapterMode() == 2 && ch3Scene.getPhase() == Ch3GlassPalace::EXPLORE &&
                    ch3Scene.getRoomId() == ch3::R_1A && ch3Scene.isRoomVisited(ch3::R_1A) &&
                    ch3Scene.getPx() >= 399.0 && ch3Scene.getPx() <= 401.0 &&
                    ch3Scene.getPy() >= 507.0 && ch3Scene.getPy() <= 509.0 &&
                    !ch3Scene.hasPrismCannon() && !ch3Scene.hasBigKey() &&
                    !ch3Scene.hasMapItem() && !ch3Scene.hasCompassItem() &&
                    ch3Scene.getSmallKeys() == 0 && ch3Scene.getFragments() == 0 &&
                    ch3Scene.getOpenLocks() == 0u && ch3Scene.getHpInt() == ch3::START_HP &&
                    !ch3Scene.isMapOpen() &&
                    ch3Scene.getMirrorState() == ch3::MIRROR_IDLE &&
                    ch3Scene.getCrystal20Hits(0) == 0 && ch3Scene.getCrystal20Hits(1) == 0 &&
                    !ch3Scene.isCrystal8Full() && !ch3Scene.isCrystal8DoorLit())
                    return nullptr;
                snprintf(buf, n, "expect CH3 1A entrance (mode=%d phase=%d room=%d pos=%.0f,%.0f keys=%d hp=%d locks=%u)",
                         chapterMode(), ch3Scene.getPhase(), ch3Scene.getRoomId(),
                         ch3Scene.getPx(), ch3Scene.getPy(),
                         ch3Scene.getSmallKeys(), ch3Scene.getHpInt(), ch3Scene.getOpenLocks());
                return buf;
        }
        return "unknown node";
    }

    // ---- 生成全部节点存档 ----
    int generateNodeSaves(const std::string& dir) {
        SaveSystem::ensureDir(dir);
        const NodeDef* table = nodeTable();
        std::string readme;
        readme += std::string(GAME_TITLE) + " — 节点存档说明\n";
        readme += "=====================================\n\n";
        readme += "范围：第一章 / 第二章 / 第三章（n35_ch3_start.sav = 第三章 · 迷宫门口，\n";
        readme += "      读档后直接站在 1A THE THRESHOLD 入口，全初始状态，可立即开始探索）。\n\n";
        readme += "这些存档由 ./shooter --mknodes 自动生成，等价于以前的 TEST 模式跳关，\n";
        readme += "但状态是完整合法的（含飞行中的子弹/敌人/对话进度）。\n\n";
        readme += "读取方式：主菜单 → LOAD GAME → BROWSE FILE... → 选 saves/ 里的对应文件 →\n";
        readme += "确认读档 → 画面停在存档瞬间 → 选 RESUME → 3-2-1 倒计时后继续。\n\n";
        readme += "游戏更新后想刷新全部节点：在源码目录执行 ./shooter --mknodes\n\n";
        readme += "小技巧：把某个 nXX_*.sav 复制/改名为 slot1.sav ~ slot6.sav，它就会直接出现在\n";
        readme += "        LOAD GAME 的槽位列表里（不用每次翻文件夹）。AUTO 槽请留给自动存档。\n\n";
        readme += "注意：读档会覆盖当前进度，读之前游戏会二次确认。\n\n";
        readme += "----------------------------------------------------------------\n";
        int okCount = 0, failCount = 0;
        for (int i = 0; i < NODE_COUNT; ++i) {
            buildNodeState(i);
            // 1) 状态自校验：确认摆到了目标节点
            char vbuf[160] = {0};
            const char* vfail = nodeVerify(i, vbuf, sizeof(vbuf));
            // 2) 落盘
            std::string path = dir + "/" + table[i].file;
            std::string err;
            // 节点存档不轮换 .bak（keepBackup=false），并清掉可能遗留的 .bak/.tmp，
            // 保证 saves/ 保持 = n01–n35 + NODES_README（不碰 auto/slot/save_* 等其它存档）。
            SaveSystem::removeSidecars(path);
            bool ok = saveToPath(path, err, /*keepBackup=*/false);
            // 3) 回读摘要：确认文件可读且章节/分数与预期一致
            SaveMeta chk; std::string merr;
            bool metaOk = ok && SaveSystem::readMeta(path, chk, merr);
            if (ok && metaOk && !vfail) okCount++; else failCount++;
            std::string flags = std::string(vfail ? "STATE-BAD " : "state-ok ") +
                                (ok ? (metaOk ? "file-ok" : "META-BAD") : "WRITE-FAIL");
            printf("[nodes] %2d/%-2d %s%s%s\n", i + 1, NODE_COUNT,
                   padTo(table[i].file, 30).c_str(), padTo(table[i].title, 24).c_str(),
                   (flags + (vfail ? ("  <- " + std::string(vfail)) : "")).c_str());
            if (!ok && !err.empty()) printf("[nodes]        write error: %s\n", err.c_str());
            readme += padTo(table[i].file, 30) + padTo(table[i].title, 24) + table[i].desc + "\n";
        }
        // ---- 回读验证：逐个真正读档 + 渲染一帧 + 复检状态（确保文件拿来就能用）----
        int loadOk = 0, loadFail = 0;
        printf("[nodes] reload check:\n");
        for (int i = 0; i < NODE_COUNT; ++i) {
            std::string path = dir + "/" + table[i].file;
            std::string lerr;
            bool loaded = loadFromPath(path, lerr);
            char lbuf[160] = {0};
            const char* lvfail = loaded ? nodeVerify(i, lbuf, sizeof(lbuf)) : "load failed";
            std::vector<uint32_t> px;
            bool rendered = loaded && renderToPixels(px);
            // 画面非空校验：读档后那一帧必须真的有内容（防止"能读但黑屏"）
            int ink = 0;
            for (size_t k = 0; k < px.size(); ++k) if ((px[k] & 0x00FFFFFFu) != 0) ink++;
            double inkPct = px.empty() ? 0.0 : 100.0 * ink / (double)px.size();
            bool hasInk = (inkPct > 0.05);
            if (!hasInk) lvfail = "frame is blank";
            if (loaded && rendered && hasInk && !lvfail) loadOk++;
            else {
                loadFail++;
                printf("[nodes]   RELOAD-BAD %-28s %s%s%s\n", table[i].file,
                       loaded ? "" : ("load: " + lerr).c_str(),
                       lvfail ? lvfail : "", rendered ? "" : " render failed");
            }
            printf("[nodes]   reload %2d %s ink=%.1f%%\n", i + 1, padTo(table[i].file, 30).c_str(), inkPct);
        }
        printf("[nodes] reload: %d ok, %d bad\n", loadOk, loadFail);
        failCount += loadFail;

        readme += "----------------------------------------------------------------\n";
        char tail[256];
        snprintf(tail, sizeof(tail), "\n生成结果：成功 %d 个，失败 %d 个（含回读验证）。\n", okCount, failCount);
        readme += tail;
        FILE* f = fopen((dir + "/NODES_README.txt").c_str(), "wb");
        if (f) { fwrite(readme.c_str(), 1, readme.size(), f); fclose(f); }
        printf("[nodes] %d ok, %d failed -> %s\n", okCount, failCount, dir.c_str());
        printf("[nodes] 说明文件: %s/NODES_README.txt\n", dir.c_str());
        return failCount == 0 ? 0 : 1;
    }


private:
    // ======== START SCREEN ========
    // 菜单项：正常构建 = PLAY / CHAPTER / LOAD GAME / OPTIONS / EXIT
    //           --test 开发构建额外保留 TEST（[DORMANT — 激活条件：命令行参数 --test]）
    enum StartItem { SI_PLAY, SI_CHAPTER, SI_TEST, SI_LOAD, SI_OPTIONS, SI_EXIT, SI_COUNT_MAX };
    int startItemCount;
    int startItemId[6];

    void buildStartMenu() {
        int n = 0;
        startItemId[n++] = SI_PLAY;
        startItemId[n++] = SI_CHAPTER;
        if (devMode) startItemId[n++] = SI_TEST;      // [DORMANT — 仅 --test 构建可见]
        startItemId[n++] = SI_LOAD;
        startItemId[n++] = SI_OPTIONS;
        startItemId[n++] = SI_EXIT;
        startItemCount = n;
    }
    static const char* startItemLabel(int id) {
        switch (id) {
            case SI_PLAY:    return "PLAY";
            case SI_CHAPTER: return "CHAPTER";
            case SI_TEST:    return "TEST";
            case SI_LOAD:    return "LOAD GAME";
            case SI_OPTIONS: return "OPTIONS";
            default:         return "EXIT";
        }
    }

    void updateStartScreen(const Uint8* keys, bool& running) {
        if (startItemCount == 0) buildStartMenu();
        bool upNow = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
        bool downNow = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
        bool enterNow = keys[SDL_SCANCODE_RETURN];

        if (startJustEntered) {
            upWas = upNow; downWas = downNow; enterWas = enterNow;
            startJustEntered = false;
        }
        if (upNow && !upWas && startMenuSelection > 0) { startMenuSelection--; audio.sndMenuMove(); }
        if (downNow && !downWas && startMenuSelection < startItemCount - 1) { startMenuSelection++; audio.sndMenuMove(); }
        if (enterNow && !enterWas) {
            audio.sndMenuConfirm();
            int act = startItemId[startMenuSelection];
            if (act == SI_PLAY) {
                resetGame(); atStartScreen = false;
                isNormalPlay = true;
                alienMgr.applyChapterConfig(chapterMgr.getConfig());
                bulletMgr.updateParams(0);
                shockwaveMgr.updateParams(0);
                startChapterNarration();
                pendingAutoSave = true;      // 章节起点写入 AUTO 槽
                startJustEntered = true;
            } else if (act == SI_CHAPTER) {
                atStartScreen = false; atChapterSelect = true;
                chapterSelection = 0; startJustEntered = true;
            } else if (act == SI_TEST) {
                atStartScreen = false; atTestSelect = true;
                testScoreSelection = 0; testChapterSelection = 0;
                testAtChapterSelect = true; startJustEntered = true;
            } else if (act == SI_LOAD) {
                refreshSlotMeta();
                atStartScreen = false; atSaveLoadScreen = true;
                saveMenuFromPause = false; saveMenu.openLoad();
                upWas = downWas = enterWas = escWas = true;
                startJustEntered = true;
            } else if (act == SI_OPTIONS) {
                atStartScreen = false; atOptionScreen = true;
                optionFromPause = false; optionCursor = 0;
                optionJustEntered = true; startJustEntered = true;
            } else running = false;
        }
        upWas = upNow; downWas = downNow; enterWas = enterNow;
    }

    void drawStartScreen() {
        SDL_Renderer* r = renderer.get();
        renderer.setColor(0, 0, 0); renderer.clear();
        if (background) background->drawStarsFullscreen(r);

        ArtFX::BlendGuard guard(r);
        // 底部轻压暗：让操作提示/版本号在星场上稳定可读，同时保留上方深空与行星。
        uistyle::gradientV(r, 0, 430, WIN_WIDTH, 170, uistyle::INK, uistyle::C{2, 3, 6}, 0, 150);
        // 顶部/底部仪器框：给极简标题画面一个"驾驶舱终端"的舞台（冷钢，去绿）。
        uistyle::frame(r, 30, 24, WIN_WIDTH - 60, WIN_HEIGHT - 48, 26, 100);

        // 标题：HUNTRESS 作为唯一主标题，放大到 scale 7（冰白 + 墨影）；副标题
        // 用冷钢蓝作次级信息居中排列，避免新旧两行标题势均力敌。
        int titleW = (int)strlen(GAME_TITLE_MAIN) * 6 * 7;
        int titleX = CENTER_X - titleW / 2;
        font.drawStringColor(r, GAME_TITLE_MAIN, titleX + 4, 62, 7, 4, 8, 14, 225);
        font.drawStringColor(r, GAME_TITLE_MAIN, titleX, 58, 7,
                             uistyle::TEXT_HI.r, uistyle::TEXT_HI.g, uistyle::TEXT_HI.b, 255);

        int subW = (int)strlen(GAME_TITLE_SUBTITLE) * 6 * 3;
        int subX = CENTER_X - subW / 2;
        font.drawStringColor(r, GAME_TITLE_SUBTITLE, subX + 2, 121, 3, 4, 8, 14, 205);
        font.drawStringColor(r, GAME_TITLE_SUBTITLE, subX, 118, 3, 158, 196, 214, 248);

        // 主标题两侧短刻线（冷钢），强化 HUNTRESS 的视觉层级。
        uistyle::fill(r, titleX - 36, 83, 24, 1, uistyle::LINE_HI, 155);
        uistyle::fill(r, titleX + titleW + 12, 83, 24, 1, uistyle::LINE_HI, 155);

        // 分隔线：冷钢细线 + 中央琥珀焦点刻度（ui_style 统一语法）。
        uistyle::rule(r, CENTER_X, 166, 204, uistyle::LINE, 175, true);

        // 右侧缓慢旋转的战术准星（冷钢/冰青低对比），增加菜单层的纵深与生命感。
        {
            int cx = 688, cy = 366;
            int tick = (int)(SDL_GetTicks() / 40);
            for (int ring = 0; ring < 2; ++ring) {
                int rr = 42 + ring * 13;
                int alpha = ring == 0 ? 56 : 34;
                int px = cx + rr, py = cy;
                for (int i = 1; i <= 48; ++i) {
                    double a = 2.0 * M_PI * i / 48.0 + tick * 0.004 * (ring ? -1 : 1);
                    int nx = cx + (int)(rr * std::cos(a));
                    int ny = cy + (int)(rr * std::sin(a));
                    if (i % 6) {
                        uistyle::set(r, ring == 0 ? uistyle::LINE_HI : uistyle::CYAN, alpha);
                        SDL_RenderDrawLine(r, px, py, nx, ny);
                    }
                    px = nx; py = ny;
                }
            }
            uistyle::set(r, uistyle::CYAN, 84);
            SDL_RenderDrawLine(r, cx - 68, cy, cx - 18, cy);
            SDL_RenderDrawLine(r, cx + 18, cy, cx + 68, cy);
            SDL_RenderDrawLine(r, cx, cy - 68, cx, cy - 18);
            SDL_RenderDrawLine(r, cx, cy + 18, cx, cy + 68);
            ArtFX::starGlint(r, cx, cy, 2, 150, 214, 236, 110);
        }

        if (startItemCount == 0) buildStartMenu();
        const int MENU_Y0 = 200, GAP = 45;
        int maxW = 0;
        for (int i = 0; i < startItemCount; ++i) {
            int w = (int)strlen(startItemLabel(startItemId[i])) * 6 * 4;
            if (w > maxW) maxW = w;
        }
        // 一整块墨玻璃菜单底板（冷钢细线）：选中项由 uistyle::selection 浮起（琥珀焦点）。
        int menuPanelW = maxW + 112;
        int menuPanelH = (startItemCount - 1) * GAP + 62;
        uistyle::panel(r, CENTER_X - menuPanelW / 2, MENU_Y0 - 16,
                       menuPanelW, menuPanelH, uistyle::LINE, 238);
        for (int i = 0; i < startItemCount; ++i) {
            const char* label = startItemLabel(startItemId[i]);
            int itemW = (int)strlen(label) * 6 * 4;
            int itemX = CENTER_X - itemW / 2;
            int itemY = MENU_Y0 + i * GAP;
            bool sel = (i == startMenuSelection);
            if (sel) {
                uistyle::selection(r, CENTER_X - maxW / 2 - 30, itemY - 8, maxW + 60, 42);
                font.drawStringColor(r, label, itemX, itemY, 4,
                                     uistyle::AMBER_HI.r, uistyle::AMBER_HI.g,
                                     uistyle::AMBER_HI.b, 255);
            } else {
                font.drawStringColor(r, label, itemX, itemY, 4, 172, 192, 208, 235);
            }
            if (sel) {
                UIRenderer::drawMenuCursor(r, itemX - 42, itemY + 14, 12);
                UIRenderer::drawMenuUnderline(r, itemX, itemY + 33, itemW);
            }
        }

        // 底部主导航提示 + 版本/在线状态灯（冷钢 + 薄荷点）。保留功能提示，不加装饰小字。
        const char* help = "W/S SELECT   ENTER CONFIRM   F2 CRT";
        uistyle::hint(r, font, help, 500);
        uistyle::dot(r, 47, 560, uistyle::MINT, 205);
        font.drawStringColor(r, "Ver 1.3.2", 58, 553, 2,
                             uistyle::FAINT.r, uistyle::FAINT.g, uistyle::FAINT.b, 225);
    }

    // ======== CHAPTER SCREEN ========
    void updateChapterScreen(const Uint8* keys) {
        static bool cJustEntered = true;
        MenuKeys mk(keys);
        if (cJustEntered) { upWas=mk.up; downWas=mk.down; enterWas=mk.enter; escWas=mk.esc; cJustEntered=false; }
        if (mk.up && !upWas)    { int cs = chapterSelection; while (cs > 0) { cs--; if (chapterMgr.isUnlocked(cs)) { chapterSelection = cs; audio.sndMenuMove(); break; } } }
        if (mk.down && !downWas) { int cs = chapterSelection; while (cs < 4) { cs++; if (chapterMgr.isUnlocked(cs)) { chapterSelection = cs; audio.sndMenuMove(); break; } } }
        if (mk.enter && !enterWas) {
            audio.sndMenuConfirm();
            if (chapterMgr.isUnlocked(chapterSelection)) {
                chapterMgr.selectChapter(chapterSelection);
                resetGame(); atStartScreen = false; atChapterSelect = false;
                isNormalPlay = true;
                alienMgr.applyChapterConfig(chapterMgr.getConfig());
                bulletMgr.updateParams(0);
                shockwaveMgr.updateParams(0);
                startChapterNarration();
                pendingAutoSave = true;      // 章节起点写入 AUTO 槽
            }
        }
        if (mk.esc && !escWas) { audio.sndMenuBack(); atChapterSelect = false; atStartScreen = true; cJustEntered = true; }
        upWas=mk.up; downWas=mk.down; enterWas=mk.enter; escWas=mk.esc;
    }

    void drawChapterScreen() {
        SDL_Renderer* r = renderer.get();
        renderer.setColor(0, 0, 0); renderer.clear();
        if (background) background->drawStarsFullscreen(r);
        ArtFX::BlendGuard guard(r);
        uistyle::scrim(r, 66);
        uistyle::frame(r, 30, 24, WIN_WIDTH - 60, WIN_HEIGHT - 48, 24, 100);
        uistyle::title(r, font, "SELECT CHAPTER", 50, 4);
        uistyle::rule(r, CENTER_X, 96, 190, uistyle::LINE, 170, true);

        // 章节条目：左 = CHAPTER n（冰白/琥珀焦点），中 = 章节副标题（钢灰），
        // 右 = 状态（薄荷 OPEN / 钢灰 LOCKED + 锁形图标）。5 章与输入逻辑不变。
        const char* chLabels[5] = {"CHAPTER 1", "CHAPTER 2", "CHAPTER 3", "CHAPTER 4", "CHAPTER 5"};
        const int Y0 = 160, GAP = 58;
        uistyle::panel(r, 92, 130, WIN_WIDTH - 184, 318, uistyle::LINE, 238);
        uistyle::frame(r, 87, 125, WIN_WIDTH - 174, 328, 16, 72);
        for (int i = 0; i < 5; ++i) {
            bool locked = !chapterMgr.isUnlocked(i);
            bool sel = (i == chapterSelection);
            int itemY = Y0 + i * GAP;
            int rowTop = itemY - 8;
            if (sel) {
                uistyle::selection(r, 106, rowTop, WIN_WIDTH - 212, 42);
            } else if (i < 4) {
                uistyle::fill(r, 138, rowTop + 43, WIN_WIDTH - 276, 1, uistyle::LINE, 42);
            }
            // 左列：章节序号
            const uistyle::C* lc = &uistyle::TEXT;
            int la = 240;
            if (locked && !sel) { lc = &uistyle::DIM; la = 200; }
            if (sel) { lc = &uistyle::AMBER_HI; la = 255; }
            font.drawStringColor(r, chLabels[i], 138, itemY, 3, lc->r, lc->g, lc->b, la);
            // 中列：章节副标题（钢灰；选中时提亮到冰白）
            const char* sub = chapterMgr.getChapterConfig(i).title;
            const uistyle::C* sc = locked ? &uistyle::FAINT : &uistyle::DIM;
            int sa = locked ? 225 : 242;
            if (sel) { sc = &uistyle::TEXT; sa = 242; }
            font.drawStringColor(r, sub, 324, itemY + 6, 2, sc->r, sc->g, sc->b, sa);
            // 右列：状态（锁 = 钢灰；可进入 = 薄荷点 + OPEN）
            if (locked) {
                int lx = 596, ly = itemY + 5;
                uistyle::set(r, uistyle::LINE_HI, 195);
                SDL_Rect body = {lx, ly + 6, 11, 9};
                SDL_RenderDrawRect(r, &body);
                SDL_RenderDrawLine(r, lx + 3, ly + 6, lx + 3, ly + 2);
                SDL_RenderDrawLine(r, lx + 8, ly + 6, lx + 8, ly + 2);
                SDL_RenderDrawLine(r, lx + 3, ly + 2, lx + 8, ly + 2);
                uistyle::fill(r, lx + 5, ly + 9, 2, 4, uistyle::LINE_HI, 200);
                font.drawStringColor(r, "LOCKED", 614, itemY + 6, 2,
                                     uistyle::FAINT.r, uistyle::FAINT.g, uistyle::FAINT.b, 235);
            } else {
                uistyle::dot(r, 629, itemY + 13, uistyle::MINT, 235);
                font.drawStringColor(r, "OPEN", 641, itemY + 6, 2,
                                     uistyle::MINT.r, uistyle::MINT.g, uistyle::MINT.b, 242);
            }
            if (sel) {
                UIRenderer::drawMenuCursor(r, 118, itemY + 11, 10);
                int lw = (int)strlen(chLabels[i]) * 6 * 3;
                UIRenderer::drawMenuUnderline(r, 138, itemY + 26, lw);
            }
        }
        uistyle::hint(r, font, "W/S:SELECT   ENTER:START   ESC:BACK", 548);
    }

    // ======== TEST SCREEN ========
    // [DORMANT — 激活条件：命令行参数 --test（由 main.cpp 解析后传入 devMode）]
    // 原开发用测试模式：直接跳转到预设状态（章节/分数/Boss 阶段/Ch2 流程段落）。
    // 正常构建不显示入口，主菜单该项位置由 LOAD GAME 取代；逻辑保持可用，便于开发时跳关复现。
    void updateTestScreen(const Uint8* keys) {
        static bool tJustEntered = true;
        MenuKeys mk(keys);
        if (tJustEntered) { upWas=mk.up; downWas=mk.down; enterWas=mk.enter; escWas=mk.esc; tJustEntered=false; return; }
        if (testAtChapterSelect) {
            // Level 1: Chapter selection
            if (mk.esc && !escWas) { atTestSelect = false; atStartScreen = true; tJustEntered = true; }
            if (mk.up && !upWas && testChapterSelection > 0)       testChapterSelection--;
            if (mk.down && !downWas && testChapterSelection < 4)   testChapterSelection++;
            if (mk.enter && !enterWas) {
                if (testChapterSelection <= 3) {
                    chapterMgr.selectChapter(testChapterSelection);
                    testAtChapterSelect = false; testScoreSelection = 0; tJustEntered = true;
                }
            }
        } else {
            // Level 2: sub-menu for selected chapter
            int tch = chapterMgr.getCurrentIndex();
            if (tch == 2 || tch == 3) {
                // 第三/四章：起点 / 直接 Boss（/ 直接逃亡；第三章另有 1D 棱镜炮入口）
                int maxSel = (tch == 3 || tch == 2) ? 2 : 1;
                if (mk.esc && !escWas) { testAtChapterSelect = true; tJustEntered = true; }
                if (mk.up && !upWas && testScoreSelection > 0) testScoreSelection--;
                if (mk.down && !downWas && testScoreSelection < maxSel) testScoreSelection++;
                if (mk.enter && !enterWas) {
                    int sel = testScoreSelection;
                    resetGame();
                    atStartScreen = false; atTestSelect = false; isNormalPlay = false;
                    alienMgr.applyChapterConfig(chapterMgr.getConfig());
                    bulletMgr.updateParams(0);
                    shockwaveMgr.updateParams(0);
                    inNarration = false;
                    if (tch == 2) {
                        if (sel == 1) ch3Scene.qaSkipToBoss();
                        else if (sel == 2) {
                            ch3Scene.qaSkipIntro();
                            ch3Scene.qaTeleportRoom(ch3::R_1D, 400.0, 405.0);
                            ch3Scene.qaGiveBigKey();
                            ch3Scene.qaGiveSmallKeys(1);
                            ch3Scene.qaSetHp(6);
                        }
                    } else {
                        if (sel == 1) ch4Scene.debugGodMode(true), ch4Scene.debugSkipTo(Ch4Nest::BOSS1);
                        else if (sel == 2) ch4Scene.debugGodMode(true), ch4Scene.debugSkipTo(Ch4Nest::ESCAPE);
                    }
                    tJustEntered = true;
                }
                upWas = mk.up; downWas = mk.down; enterWas = mk.enter; escWas = mk.esc;
                return;
            }
            bool isCh2 = chapterMgr.getConfig().isSideScrolling;
            int maxSel = isCh2 ? 6 : 9;
            if (mk.esc && !escWas) { testAtChapterSelect = true; tJustEntered = true; }
            if (mk.up && !upWas && testScoreSelection > 0)     testScoreSelection--;
            if (mk.down && !downWas && testScoreSelection < maxSel) testScoreSelection++;
        if (mk.enter && !enterWas) {
            int savedSel = testScoreSelection;
            if (isCh2) {
                // Chapter 2 sub-menu: six entry points
                resetGame(); atStartScreen = false; atTestSelect = false;
                isNormalPlay = false;
                alienMgr.applyChapterConfig(chapterMgr.getConfig());
                bulletMgr.updateParams(0);
                shockwaveMgr.updateParams(0);
                dmFireCooldown = 0;
                if (savedSel == 0) {
                    // Option 0: Full sphere boss entry (entrance animation → fight → debris → combat)
                    ch2Flow = C2_SPHERE;
                    dSphereIntroQueued = true; dSphereActQueued = true; dChaseQueued = true;
                    sphereBoss.init(sideBg, player);
                    sphereBossActive = true;
                    sphereBoss.startEntering();
                } else if (savedSel == 1) {
                    // Option 1: Skip to combat (boss done, auto-spawn wave 1)
                    ch2Flow = C2_CHASE;
                    dChaseQueued = true;
                    autoSpawnPhase = 1; autoSpawnQueued = 3; autoSpawnTimer = 0;
                } else if (savedSel == 2) {
                    // Option 2: Score 25 + first danmaku spawn (for pulse orb testing)
                    ch2Flow = C2_CHASE;
                    dChaseQueued = true;
                    score = 25; autoSpawnPhase = 6; autoSpawnScoreBase = 0;
                    dmMgr.spawnEnemy();
                } else if (savedSel == 3) {
                    // Option 3: Gate sequence (opening scene: dialogue → pulses → scan → door)
                    // resetGame() already set ch2Flow = C2_GATE — nothing more needed
                } else if (savedSel == 4) {
                    // Option 4: NightElf lab (touch the prototype to upgrade)
                    ch2Flow = C2_LAB;
                    dLabQueued = true; dUpgradeQueued = true;
                    sideBg->setSpeed(0);
                    pulseSystem.unlocked = true;
                    pulseSystem.energy = Ch2PulseSystem::MAX_ENERGY;
                } else if (savedSel == 5) {
                    // Option 5: Aggregatrix boss fight (NightElf + pulse ready)
                    ch2Flow = C2_BOSS;
                    dLabQueued = true; dUpgradeQueued = true; dBossWarnQueued = true;
                    player = &nightElf;
                    nightElf.reset();
                    nightElf.setX(100); nightElf.setY(WIN_HEIGHT / 2);
                    pulseSystem.unlocked = true;
                    pulseSystem.energy = Ch2PulseSystem::MAX_ENERGY;
                    autoSpawnPhase = 6;   // energy wall active
                    aggregatrixBoss.startEntering();
                } else {
                    // Option 6: 第二章结尾过场（纯画面自动播放）直接播放
                    ch2Flow = C2_ENDING;
                    ch2EndingStarted = true;
                    ch2EpilogueStarted = false;
                    wingman.reset();
                    player = &nightElf;
                    nightElf.reset();
                    nightElf.setX(300); nightElf.setY(336);
                    labScene.reset();
                    autoSpawnPhase = 6;
                    if (sideBg) sideBg->setSpeed(0);
                    dialogueSys.reset(); audio.stopVoice();
                    endingCutscene.begin(332.0, 294.0, 420.0, 336.0);
                }
                tJustEntered = true; return;
            }
            // Chapter 1 sub-menu: score/target selection
            resetGame();
            atTestSelect = false; tJustEntered = true;
            atStartScreen = false;
            isNormalPlay = false;
            alienMgr.applyChapterConfig(chapterMgr.getConfig());
            bulletMgr.updateParams(0);
            shockwaveMgr.updateParams(0);
            const int testScores[7] = {0, 30, 60, 90, 120, 150, 180};
            if (savedSel < 7) {
                score = testScores[savedSel];
                shockwaveMgr.setPending(true);
                bulletMgr.updateParams(score / 30);
                shockwaveMgr.updateParams(score / 30);
                // Score 0: use opening delay like normal play
                if (score == 0) { lastScore = -1; }
                else { lastScore = score; enemiesEnabled = true; }
            } else if (savedSel == 7) {
                // 200 BOSS: 直接进入Boss登场动画
                score = 200; enemiesEnabled = true;
                bulletMgr.updateParams(score / 30);
                shockwaveMgr.updateParams(score / 30);
                boss.trigger();
                phase = PHASE_BOSS_INTRO;
                alienMgr.setAllInvincible();
                for (int i = 0; i < 5; ++i) {
                    Ch1Alien a;
                    a.targetT = 0.15 + (rand() % 700) / 1000.0;
                    a.t = a.targetT; a.y = 120.0 + (rand() % 180);
                    a.entering = false; a.enterFromTop = false; a.enterFromBoss = false;
                    a.invincibleFrames = -1; a.lastHitBySW = -1; a.lastHealHit = -1;
                    a.absorbFrame = 0; a.absorbDuration = 0;
                    a.absorbStartX = 0; a.absorbStartY = 0; a.beingAbsorbed = false;
                    a.alienType = 0;
                    a.hp = 3 + rand() % 3; a.maxHp = a.hp;
                    a.active = true;
                    alienMgr.pushAlien(a);
                }
            } else if (savedSel == 8) {
                // BOSS PH.2: 直接进入Boss二阶段
                score = 200; enemiesEnabled = true;
                bulletMgr.updateParams(score / 30);
                shockwaveMgr.updateParams(score / 30);
                boss.setY(90);
                boss.hpRef() = 500; boss.setMaxHp(1000); boss.bonusHpRef() = 0;
                boss.setActive(true);
                boss.enteringRef() = false;
                boss.shakeTimerRef() = 0;
                boss.phase2TriggeredRef() = true;
                boss.flashTimerRef() = 0;
                phase = PHASE_BOSS_PHASE2;
                boss.setCh1HealWavesEnabled(false);
                for (int i = 0; i < 5; ++i) {
                    Ch1Alien a;
                    a.targetT = 0.15 + (rand() % 700) / 1000.0;
                    a.t = a.targetT; a.y = 120.0 + (rand() % 180);
                    a.entering = false; a.enterFromTop = false; a.enterFromBoss = false;
                    a.invincibleFrames = -1; a.lastHitBySW = -1; a.lastHealHit = -1;
                    a.absorbFrame = 0; a.absorbDuration = 0;
                    a.absorbStartX = 0; a.absorbStartY = 0; a.beingAbsorbed = false;
                    a.alienType = 0;
                    a.hp = 3 + rand() % 3; a.maxHp = a.hp;
                    a.active = true;
                    alienMgr.pushAlien(a);
                }
            } else {
                // BOSS 1HP: 快速检验战败流程
                score = 200; enemiesEnabled = true;
                bulletMgr.updateParams(score / 30);
                shockwaveMgr.updateParams(score / 30);
                boss.setY(90);
                boss.hpRef() = 1; boss.setMaxHp(1000); boss.bonusHpRef() = 0;
                boss.setActive(true);
                boss.enteringRef() = false;
                boss.shakeTimerRef() = 0;
                boss.phase2TriggeredRef() = true;
                boss.flashTimerRef() = 0;
                phase = PHASE_BOSS_FIGHT;
                boss.setCh1HealWavesEnabled(true);
                shockwaveMgr.setPending(true);
            }
            prepopulateCh1History(score);   // 按分数预填充对话历史（与节点生成器共用）
            lastScore = score;
        }
    }
        upWas=mk.up; downWas=mk.down; enterWas=mk.enter; escWas=mk.esc;
    }

    void drawTestScreen() {
        SDL_Renderer* r = renderer.get();
        renderer.setColor(0, 0, 0); renderer.clear();
        if (background) background->drawStarsFullscreen(r);

        if (testAtChapterSelect) {
            // Level 1: Chapter selection
            font.drawString(r, "TEST - SELECT CHAPTER", CENTER_X - 234, 60, 4);
            SDL_SetRenderDrawColor(r, 100, 100, 100, 255);
            SDL_RenderDrawLine(r, CENTER_X - 180, 100, CENTER_X + 180, 100);
            const char* chLabels[5] = {"CHAPTER 1", "CHAPTER 2", "CHAPTER 3", "CHAPTER 4", "CHAPTER 5"};
            const int Y0 = 150, GAP = 55;
            for (int i = 0; i < 5; ++i) {
                int itemW = (int)strlen(chLabels[i]) * 6 * 3;
                int itemX = CENTER_X - itemW / 2;
                int itemY = Y0 + i * GAP;
                bool locked = (i > 3); // TEST：第一~四章可直接进入
                SDL_SetRenderDrawColor(r, locked ? 80 : 255, locked ? 80 : 255, locked ? 80 : 255, 255);
                font.drawString(r, chLabels[i], itemX, itemY, 3);
                if (i == testChapterSelection) {
                    UIRenderer::drawMenuCursor(r, itemX - 24, itemY + 10, 10);
                    UIRenderer::drawMenuUnderline(r, itemX, itemY + 24, itemW);
                }
                if (locked) font.drawString(r, "(LOCKED)", itemX + itemW + 10, itemY, 2);
            }
            font.drawString(r, "W/S:select  ENTER:enter  ESC:back", CENTER_X - 216, 490, 2);
        } else {
            // Level 2: Sub-menu for selected chapter
            int tch = chapterMgr.getCurrentIndex();
            if (tch == 2 || tch == 3) {
                font.drawString(r, tch == 2 ? "TEST - CHAPTER 3" : "TEST - CHAPTER 4",
                                CENTER_X - 192, 50, 4);
                SDL_SetRenderDrawColor(r, 100, 100, 100, 255);
                SDL_RenderDrawLine(r, CENTER_X - 180, 90, CENTER_X + 180, 90);
                const char* labels3[3] = {"FROM START", "2F - MIRROR BRYSSA", "1D - PRISM CANNON"};
                const char* labels4[3] = {"FROM START", "BOSS 1 (FORNAX)", "ESCAPE"};
                int cnt = 3;
                const int MENU_Y0 = 180, GAP = 60;
                for (int i = 0; i < cnt; ++i) {
                    const char* lab = (tch == 2) ? labels3[i] : labels4[i];
                    int itemW = (int)strlen(lab) * 6 * 3;
                    int itemX = CENTER_X - itemW / 2;
                    int itemY = MENU_Y0 + i * GAP;
                    font.drawString(r, lab, itemX, itemY, 3);
                    if (i == testScoreSelection) {
                        UIRenderer::drawMenuCursor(r, itemX - 24, itemY + 10, 10);
                        UIRenderer::drawMenuUnderline(r, itemX, itemY + 24, itemW);
                    }
                }
                font.drawString(r, "W/S:select  ENTER:start  ESC:back", CENTER_X - 210, 490, 2);
                return;
            }
            bool isCh2 = chapterMgr.getConfig().isSideScrolling;
            if (isCh2) {
                font.drawString(r, "TEST - CHAPTER 2", CENTER_X - 192, 50, 4);
                SDL_SetRenderDrawColor(r, 100, 100, 100, 255);
                SDL_RenderDrawLine(r, CENTER_X - 180, 90, CENTER_X + 180, 90);
                const char* labels[7] = {"SPHERE BOSS FULL", "COMBAT ONLY", "PULSE ORB TEST",
                                         "GATE SEQUENCE", "NIGHTELF LAB", "AGGREGATRIX BOSS",
                                         "ENDING CUTSCENE"};
                const int MENU_Y0 = 132, GAP = 44;
                for (int i = 0; i < 7; ++i) {
                    int itemW = (int)strlen(labels[i]) * 6 * 3;
                    int itemX = CENTER_X - itemW / 2;
                    int itemY = MENU_Y0 + i * GAP;
                    font.drawString(r, labels[i], itemX, itemY, 3);
                    if (i == testScoreSelection) {
                        UIRenderer::drawMenuCursor(r, itemX - 24, itemY + 10, 10);
                        UIRenderer::drawMenuUnderline(r, itemX, itemY + 24, itemW);
                    }
                }
                font.drawString(r, "W/S:select  ENTER:start  ESC:back", CENTER_X - 210, 490, 2);
            } else {
                font.drawString(r, "TEST - CHAPTER 1", CENTER_X - 192, 50, 4);
                SDL_SetRenderDrawColor(r, 100, 100, 100, 255);
                SDL_RenderDrawLine(r, CENTER_X - 180, 90, CENTER_X + 180, 90);
                const char* testLabels[10] = {"0", "30", "60", "90", "120", "150", "180", "200 BOSS", "BOSS PH.2", "BOSS 1HP"};
                const int MENU_Y0 = 130, GAP = 48;
                for (int i = 0; i < 10; ++i) {
                    int itemW = (int)strlen(testLabels[i]) * 6 * 3;
                    int itemX = CENTER_X - itemW / 2;
                    int itemY = MENU_Y0 + i * GAP;
                    font.drawString(r, testLabels[i], itemX, itemY, 3);
                    if (i == testScoreSelection) {
                        UIRenderer::drawMenuCursor(r, itemX - 24, itemY + 10, 10);
                        UIRenderer::drawMenuUnderline(r, itemX, itemY + 24, itemW);
                    }
                }
                font.drawString(r, "W/S:select  ENTER:start  ESC:back", CENTER_X - 210, 490, 2);
            }
        }
    }

    // ======== SAVE / LOAD ========
    // 存档原理：暂停时把"当前这一帧的全部游戏状态"按固定顺序序列化写入文件；
    // 读档时反序列化回同一批成员，然后强制进入 paused 状态——
    // 于是重绘出来的就是存档瞬间那一帧，玩家按 RESUME → 3-2-1 倒计时 → 从原状态继续。
    // 所有可变量都在 serializeAll() 里列出；字段顺序即字节顺序。
    // 章节玩法模式：0=第一章透视 1=第二章侧滚 2=第三章俯视迷宫 3=第四章纵版射击
    int chapterMode() const {
        int c = chapterMgr.getCurrentIndex();
        if (c == 1) return 1;
        if (c == 2) return 2;
        if (c == 3) return 3;
        return 0;
    }

    int playerPlaneIndex() const {
        if (player == (Player*)&nightElf) return 1;
        if (player == (Player*)&ch2Trainer) return 0;
        return 2;   // TrainingPlane（第一章）
    }

    // 第二章受伤/回血上限随机体变化：教练机 3 HP，NightElf 5 HP。
    int ch2PlayerMaxHP() const {
        return player == (Player*)&nightElf ? NIGHTELF_MAX_HP : CH2_TRAINER_MAX_HP;
    }

    SaveMeta buildMeta() const {
        SaveMeta m;
        m.savedAt = (uint32_t)time(nullptr);
        m.playFrames = playFrames;
        m.chapterIdx = chapterMgr.getCurrentIndex();
        m.setTitle(chapterMgr.getConfig().title);
        m.score = score;
        m.baseHP = baseHP;
        m.playerHP = ch2PlayerHP;
        m.flow = chapterMgr.getConfig().isSideScrolling ? ch2Flow : -1;
        m.plane = playerPlaneIndex();
        m.valid = true;
        return m;
    }

    // 读档：先按存档切章节（决定 isSideScrolling / 背景与难度配置），再恢复其余状态
    void applyMetaToChapter(const SaveMeta& meta) {
        int idx = meta.chapterIdx;
        if (idx < 0) idx = 0;
        if (idx > 4) idx = 4;
        chapterMgr.selectChapter(idx);
        boss.setConfig(&chapterMgr.getConfig().bossConfig);
        alienMgr.applyChapterConfig(chapterMgr.getConfig());
        if (background) { delete background; background = new Ch1Background(chapterMgr.getConfig()); }
    }

    // ---- 全量状态序列化（写=输出缓冲，读=还原成员）----
    template <class Ar> void serializeAll(Ar& ar) {
        SaveMeta meta;
        if (ar.writing) meta = buildMeta();
        ar.ioObj(meta);
        if (ar.bad) return;
        if (!ar.writing) applyMetaToChapter(meta);

        // ---- 玩家机体（visit 是模板无法虚分派，按机体编号显式分发）----
        if (ar.writing) {
            if (meta.plane == 1)      ar.ioObj(nightElf);
            else if (meta.plane == 0) ar.ioObj(ch2Trainer);
            else                      ar.ioObj(trainingPlane);
        } else {
            if (meta.plane == 1)      { ar.ioObj(nightElf);      player = &nightElf; }
            else if (meta.plane == 0) { ar.ioObj(ch2Trainer);    player = &ch2Trainer; }
            else                      { ar.ioObj(trainingPlane); player = &trainingPlane; }
        }

        // ---- 全局标量 ----
        ar.ioNum(score); ar.ioNum(baseHP); ar.ioNum(difficultyTimer);
        ar.ioEnum(phase);
        ar.ioBool(gameOver); ar.ioBool(aimAssistOn);
        ar.ioBool(ch1DialogueDone); ar.ioBool(bossPhase2DialogueTriggered);
        ar.ioBytes(triggeredScores, sizeof(triggeredScores));
        ar.ioNum(baseFireTimer); ar.ioNum(lastScore); ar.ioBool(pauseHistoryFocused);
        ar.ioBool(enemiesEnabled); ar.ioBool(isNormalPlay);
        ar.ioNum(wallFlashTimer); ar.ioNum(wallContactY); ar.ioNum(wallAnimFrame);
        ar.ioNum(menuSelection); ar.ioNum(mcMenuSelection);
        // Ch2
        ar.ioNum(ch2PlayerHP); ar.ioBool(ch2GameOver); ar.ioNum(dmFireCooldown);
        ar.ioBool(sphereBossActive); ar.ioNum(playerHitCount); ar.ioNum(tripleBeepCounter);
        ar.ioBool(pulseOrbDropped); ar.ioBool(shiftWas);
        ar.ioNum(ch2Flow); ar.ioNum(ch2PhaseTimer); ar.ioNum(ch2FadeTimer);
        ar.ioBool(ch2GateInitDone); ar.ioBool(ch2LabInitDone);
        ar.ioNum(labUpgradeState); ar.ioNum(labUpgradeTimer); ar.ioBool(ch2EpilogueStarted);
        ar.ioBool(dGateQueued); ar.ioBool(dMoonwellQueued); ar.ioBool(dCorridorQueued);
        ar.ioBool(dSphereIntroQueued); ar.ioBool(dSphereActQueued);
        ar.ioBool(dChaseQueued); ar.ioBool(dOrbQueued); ar.ioBool(dPulseQueued);
        ar.ioBool(dLabQueued); ar.ioBool(dUpgradeQueued);
        ar.ioBool(dBossWarnQueued); ar.ioBool(dBossEnrageQueued);
        // 自动出敌调度
        ar.ioNum(autoSpawnPhase); ar.ioNum(autoSpawnQueued); ar.ioNum(autoSpawnTimer);
        ar.ioNum(autoSpawnWave3Reinf); ar.ioNum(autoSpawnScoreBase);
        ar.ioNum(autoSpawnAliveLast); ar.ioNum(autoSpawnKillsLast);
        ar.ioNum(lastShockwaveLevel);
        // Ch1 Boss 击破演出
        ar.ioNum(bossDefeatTimer); ar.ioNum(defeatAlienTimer); ar.ioNum(defeatReturnTimer);
        ar.ioNum(defeatFWTimer); ar.ioNum(defeatMCDelay); ar.ioNum(defeatFadeTimer);
        ar.ioBool(missionCompleteShown); ar.ioBool(missionComplete);
        // 语音/旁白
        ar.ioNum(voiceLang); ar.ioNum(lastNarrationPage); ar.ioNum(lastDialogueHash);
        ar.ioBool(currentLineVoiced); ar.ioBool(inNarration);
        ar.ioNum(playFrames);

        // ---- 子系统 ----
        ar.ioObj(bulletMgr);
        ar.ioObj(alienMgr);
        ar.ioObj(particleMgr);
        ar.ioObj(shockwaveMgr);
        ar.ioObj(boss);
        ar.ioObj(floatingTextMgr);
        ar.ioObj(narration);
        ar.ioObj(dialogueSys);
        ar.ioObj(ch2AlienMgr);
        ar.ioObj(dmMgr);
        ar.ioObj(sphereBoss);
        ar.ioObj(nightElfEnergy);
        ar.ioObj(pulseSystem);
        ar.ioObj(skillOrb);
        ar.ioObj(gateScene);
        ar.ioObj(labScene);
        ar.ioObj(aggregatrixBoss);
        ar.ioObj(wingman);
        ar.ioObj(endingCutscene);
        ar.ioBool(ch2EndingStarted);
        ar.ioObj(ch3Scene);
        ar.ioObj(ch4Scene);
        ar.ioBool(ch3EpilogueStarted);
        ar.ioBool(ch4EpilogueStarted);
        ar.ioObj(*background);
        ar.ioObj(*sideBg);
    }

    void refreshSlotMeta() {
        for (int i = 0; i < SaveSystem::SLOT_COUNT; ++i) {
            std::string path = SaveSystem::slotPath(i);
            SaveMeta m;
            std::string err;
            if (SaveSystem::readMeta(path, m, err)) {
                // 主档有效，或主档损坏/缺失但 .bak 有效（m.fromBackup=true → 槽位显示 BACKUP）
                slotMeta[i] = m;
            } else if (SaveSystem::hasSaveOrBackup(path)) {
                // 文件（或备份）在但读不出：m 已带明确原因（OLD SAVE / NEWER SAVE / DAMAGED - ...）
                slotMeta[i] = m;
            } else {
                slotMeta[i] = SaveMeta();
            }
        }
    }

    // 落盘：原子写 + 旧档轮换 .bak（keepBackup=false 用于 --mknodes，不留下节点 .bak）
    bool saveToPath(const std::string& path, std::string& err, bool keepBackup = true, double* msOut = nullptr) {
        if (inNarration) { err = "CANNOT SAVE DURING NARRATION"; return false; }
        SaveArchive ar(true);
        serializeAll(ar);
        if (ar.bad) { err = "SERIALIZE FAILED"; return false; }
        std::vector<unsigned char> file = SaveSystem::pack(ar.buf);
        std::string werr;
        double ms = 0.0;
        if (!SaveSystem::writeBytes(path, file, keepBackup, &werr, &ms)) {
            err = werr.empty() ? std::string("WRITE FAILED") : werr;
            if (msOut) *msOut = ms;
            return false;
        }
        if (msOut) *msOut = ms;
        return true;
    }

    // ---- 读档失败回滚（S1：CRC 合法但 payload 结构不符/截短/多余时绝不留下半加载状态）----
    // 读档前把当前完整状态序列化留作快照；serializeAll 读失败时用同一套 visit 整份写回。
    // 不改 v10 字段顺序/长度，也不要求旧档迁移。
    bool captureStateSnapshot(std::vector<unsigned char>& out) {
        SaveArchive w(true);
        serializeAll(w);
        if (w.bad) return false;
        out.swap(w.buf);
        return true;
    }
    bool restoreStateSnapshot(const std::vector<unsigned char>& in) {
        if (in.empty()) return false;
        SaveArchive r(false);
        r.buf = in;
        serializeAll(r);
        if (r.bad || r.rp != r.buf.size()) return false;
        // 与 finishLoad 相同的读档后指针重绑
        if (sphereBossActive) {
            sphereBoss.init(sideBg, player);
            sphereBoss.normalizeHpToCells();
        }
        return true;
    }

    // 单次尝试（不尝试 .bak）。失败时保证内存状态回到尝试前（或兜底回主菜单）。
    bool loadFromPathOnce(const std::string& path, std::string& err) {
        std::vector<unsigned char> file;
        if (!SaveSystem::readBytes(path, file)) { err = "CANNOT READ FILE"; return false; }
        SaveArchive ar(false);
        // 版本 / 长度 / CRC 校验全部通过后才动游戏状态
        if (!SaveSystem::unpack(file, ar, err)) return false;
        // 结构预检（快照）：payload 可能在 CRC 合法的情况下截短/错位/尾部多余；
        // 不能先改成员再检查 —— 失败时通过读档前快照整份回滚。
        std::vector<unsigned char> rollback;
        if (!captureStateSnapshot(rollback)) { err = "CANNOT SNAPSHOT CURRENT STATE"; return false; }
        serializeAll(ar);
        bool badStruct = ar.bad;
        bool extraData = (!badStruct && ar.rp != ar.buf.size());
        if (badStruct || extraData) {
            err = badStruct ? "SAVE DATA CORRUPTED" : "SAVE DATA CORRUPTED (TRAILING PAYLOAD)";
            if (!restoreStateSnapshot(rollback)) {
                // 极端兜底：回滚也失败 → 回主菜单，绝不带着半状态游玩
                resetGame();
                atStartScreen = true;
                paused = false;
                err += " - RETURNED TO MAIN MENU";
            }
            return false;
        }
        finishLoad();
        return true;
    }

    // 读档入口：主文件失败时自动回退 .bak；loadedFromBackup 回写是否来自备份。
    // 成功时 finishLoad() 已切到暂停画面；失败时状态保持读档前（或安全回主菜单）。
    bool loadFromPath(const std::string& path, std::string& err, bool* loadedFromBackup = nullptr) {
        if (loadedFromBackup) *loadedFromBackup = false;
        std::string perr;
        if (loadFromPathOnce(path, perr)) { err.clear(); return true; }
        const std::string bak = SaveSystem::backupPath(path);
        if (SaveSystem::fileExists(bak)) {
            std::string berr;
            if (loadFromPathOnce(bak, berr)) {
                if (loadedFromBackup) *loadedFromBackup = true;
                err = "LOADED FROM BACKUP";
                return true;
            }
            if (perr == "CANNOT READ FILE") err = berr;
            else err = perr + " (BACKUP FAILED)";
            return false;
        }
        err = perr;
        return false;
    }

    // 读档收尾：定格在"暂停 + 暂停菜单"，玩家 RESUME 后走 3-2-1 倒计时
    void finishLoad() {
        paused = true;
        countdown = -1; countdownFrame = 0;
        pauseMenuSelection = 0;
        pauseHistoryFocused = false;
        dialogueSys.history.resetView();
        atStartScreen = false; atChapterSelect = false; atTestSelect = false;
        atOptionScreen = false; atSoundMenu = false; atSaveLoadScreen = false;
        saveMenuFromPause = true;
        gameOver = false;
        pendingAutoSave = false;
        autoSaveFailed = false;
        autoSaveRetryCooldown = 0;
        autoSaveFailFlash = 0;
        saveSuccessHold = 0;
        saveMenu.clearStatus();
        // 读档瞬间按住的键不允许触发菜单/对话跳过
        upWas = downWas = enterWas = escWas = leftWas = rightWas = true;
        pUpWas = pDownWas = pEnterWas = pLeftWas = pRightWas = true;
        mcUpWas = mcDownWas = mcEnterWas = true;
        bkspWas = true;
        shiftWas = true; shiftJustPressed = false;
        pulseTutorialActive = false; pulseTutorialEnterWas = false;
        nightElfInfoPopupActive = false; nightElfInfoPopupEnterWas = false;
        audio.setUpgradeMusic(false);
        dialogueSys.suppressEnter();
        narration.suppressEnter();
        if (sphereBossActive) {
            sphereBoss.init(sideBg, player);   // 重新绑定读档后的机体指针
            sphereBoss.normalizeHpToCells();   // 旧档 maxHp=500 → 剩余菱形数
        }
        // Ch3：读档后按住的 E/Shift 不算新按下（必须由调用方显式抑制；visit 读路径保持纯函数，
        // 不改写已序列化的 interactWas 字节，保证读档字节往返无损）。
        ch3Scene.suppressHeldInput();
        audio.stopVoice();
        // A3：读档视为新会话 —— 强制下一次 stepFrame 重新建立 BGM 上下文，让 audio.h
        // 的上升沿 reset 生效（不把读档前的播放相位带进读档后的场景/过场时间轴；
        // 仅"暂停子菜单往返"保持连续）。
        audio.setCh3Bgm(false);
        audio.setCutsceneMusic(false);
        audio.setCh2Bgm(false);
        bgmPrevCh2 = bgmPrevCh3 = bgmPrevCutscene = false;
    }

    // ---- 存/读档界面 ----
    // 统一入口：必须清掉其它界面标志，否则单帧分派会继续走旧界面（例如还停在主菜单）
    void beginSaveLoadScreen(bool fromPause) {
        atStartScreen = false; atChapterSelect = false; atTestSelect = false;
        atOptionScreen = false; atSoundMenu = false;
        atSaveLoadScreen = true;
        saveMenuFromPause = fromPause;
        upWas = downWas = enterWas = escWas = true;
        bkspWas = true;
    }
    void openSaveScreen(bool fromPause) {
        refreshSlotMeta();
        beginSaveLoadScreen(fromPause);
        saveMenu.openSave();
    }
    void openLoadScreen(bool fromPause) {
        refreshSlotMeta();
        beginSaveLoadScreen(fromPause);
        saveMenu.openLoad();
    }

    // 从存/读档界面返回暂停页（fromPause）或主菜单；清掉保存停留计时并复位边沿，
    // 防止停留期间按住的 ENTER 在返回瞬间直接触发暂停菜单某项。
    void closeSaveLoadScreen() {
        saveSuccessHold = 0;
        atSaveLoadScreen = false;
        if (saveMenuFromPause) { paused = true; countdown = -1; }
        else { atStartScreen = true; startJustEntered = true; }
        upWas = downWas = enterWas = escWas = bkspWas = true;
        pUpWas = pDownWas = pEnterWas = pLeftWas = pRightWas = true;
    }

    void doSaveTo(const std::string& path) {
        std::string err;
        double ms = 0.0;
        if (saveToPath(path, err, true, &ms)) {
            lastSaveMs = ms;
            refreshSlotMeta();
            // U1：保存成功不再立刻关屏（否则 GAME SAVED 被吞掉）。状态条在保存界面停留
            // SAVE_SUCCESS_HOLD_FRAMES 后自动返回；退回暂停页后剩余 statusTimer 继续显示 toast。
            saveMenu.setStatus("GAME SAVED", SaveMenu::ST_SUCCESS);
            saveSuccessHold = SAVE_SUCCESS_HOLD_FRAMES;
            printf("[save] %s ok (%.2f ms)\n", path.c_str(), ms);
        } else {
            lastSaveMs = ms;
            saveMenu.setStatus("SAVE FAILED: " + err, SaveMenu::ST_ERROR);
            saveSuccessHold = 0;    // 失败：留在当前界面显示错误
            printf("[save] %s FAILED: %s\n", path.c_str(), err.c_str());
        }
    }

    void doLoadFrom(const std::string& path) {
        std::string err;
        bool fromBackup = false;
        if (loadFromPath(path, err, &fromBackup)) {
            // finishLoad() 已切到暂停画面；来自 .bak 时在暂停页保留提示
            if (fromBackup) {
                saveMenu.setStatus("LOADED FROM BACKUP", SaveMenu::ST_NOTICE);
                printf("[load] %s: main file damaged/missing - loaded backup copy\n", path.c_str());
            }
            return;
        }
        saveMenu.setStatus("LOAD FAILED: " + err, SaveMenu::ST_ERROR);
        printf("[load] %s FAILED: %s\n", path.c_str(), err.c_str());
    }

    void updateSaveLoadScreen(const Uint8* keys) {
        // 保存成功后的确认停留（U1）：GAME SAVED 状态条显示约 0.9s 后自动返回。
        // 期间忽略输入；失败不进入此分支（留在界面显示 SAVE FAILED）。
        if (saveSuccessHold > 0) {
            --saveSuccessHold;
            upWas = downWas = enterWas = escWas = bkspWas = true;
            if (saveSuccessHold > 0) return;
            closeSaveLoadScreen();
            return;
        }
        bool upNow = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
        bool downNow = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
        bool enterNow = keys[SDL_SCANCODE_RETURN];
        bool escNow = keys[SDL_SCANCODE_ESCAPE];
        bool bkspNow = keys[SDL_SCANCODE_BACKSPACE];

        bool upP = upNow && !upWas, downP = downNow && !downWas;
        bool enterP = enterNow && !enterWas, escP = escNow && !escWas;
        bool bkspP = bkspNow && !bkspWas;
        upWas = upNow; downWas = downNow; enterWas = enterNow;
        escWas = escNow; bkspWas = bkspNow;

        int act = saveMenu.update(upP, downP, enterP, escP, bkspP);

        switch (act) {
            case SaveMenu::ACT_PICK_LOAD: {
                int slot = saveMenu.pickedSlot;
                const SaveMeta& sm = slotMeta[slot];
                if (!sm.valid && !sm.broken) { saveMenu.setStatus("SLOT IS EMPTY", SaveMenu::ST_ERROR); break; }
                if (!sm.valid) {
                    // 必败读档不再弹 "LOAD ANYWAY"：明确告知原因（旧档 / 新档 / 损坏）
                    saveMenu.setStatus("CANNOT LOAD: " + sm.brokenText(), SaveMenu::ST_ERROR);
                    break;
                }
                pendingSaveAction = 2; pendingSlot = slot;
                if (sm.fromBackup) {
                    saveMenu.askConfirm(std::string("MAIN SAVE DAMAGED. LOAD BACKUP ") +
                                        SaveSystem::slotLabel(slot) + "?");
                } else {
                    saveMenu.askConfirm(std::string("LOAD ") + SaveSystem::slotLabel(slot) +
                                        "? CURRENT PROGRESS WILL BE LOST");
                }
                break;
            }
            case SaveMenu::ACT_PICK_SAVE: {
                int slot = saveMenu.pickedSlot;
                if (slotMeta[slot].valid) {
                    pendingSaveAction = 1; pendingSlot = slot;
                    saveMenu.askConfirm(std::string("OVERWRITE ") + SaveSystem::slotLabel(slot) + "?");
                } else if (slotMeta[slot].broken) {
                    // 旧版本/损坏槽位也可覆盖写入，但必须先确认（不静默覆盖）
                    pendingSaveAction = 1; pendingSlot = slot;
                    saveMenu.askConfirm(std::string("OVERWRITE ") + SaveSystem::slotLabel(slot) +
                                        "? (INCOMPATIBLE SAVE)");
                } else {
                    doSaveTo(SaveSystem::slotPath(slot));
                }
                break;
            }
            case SaveMenu::ACT_BROWSE_LOAD: saveMenu.openBrowser(false); break;
            case SaveMenu::ACT_BROWSE_SAVE: saveMenu.openBrowser(true); break;
            case SaveMenu::ACT_LOAD_FILE: {
                if (!SaveSystem::fileExists(saveMenu.pickedPath)) {
                    saveMenu.setStatus("FILE NOT FOUND", SaveMenu::ST_ERROR); break;
                }
                // 先探测摘要：读不出的文件直接给出原因，不让玩家确认一个必败的读档
                SaveMeta fm; std::string ferr;
                if (!SaveSystem::readMeta(saveMenu.pickedPath, fm, ferr)) {
                    saveMenu.setStatus("CANNOT LOAD: " +
                                       (fm.broken ? fm.brokenText() : std::string("UNREADABLE")),
                                       SaveMenu::ST_ERROR);
                    break;
                }
                pendingSaveAction = 4; pendingPath = saveMenu.pickedPath;
                saveMenu.askConfirm(fm.fromBackup
                                    ? "MAIN FILE DAMAGED. LOAD BACKUP COPY?"
                                    : "LOAD THIS FILE? CURRENT PROGRESS WILL BE LOST");
                break;
            }
            case SaveMenu::ACT_SAVE_FILE:
                if (SaveSystem::fileExists(saveMenu.pickedPath)) {
                    pendingSaveAction = 3; pendingPath = saveMenu.pickedPath;
                    saveMenu.askConfirm("OVERWRITE EXISTING FILE?");
                } else {
                    doSaveTo(saveMenu.pickedPath);
                }
                break;
            case SaveMenu::ACT_CONFIRM:
                if (pendingSaveAction == 1)      doSaveTo(SaveSystem::slotPath(pendingSlot));
                else if (pendingSaveAction == 2) doLoadFrom(SaveSystem::slotPath(pendingSlot));
                else if (pendingSaveAction == 3) doSaveTo(pendingPath);
                else if (pendingSaveAction == 4) doLoadFrom(pendingPath);
                pendingSaveAction = 0;
                break;
            case SaveMenu::ACT_CANCEL:
                pendingSaveAction = 0;
                break;
            case SaveMenu::ACT_BACK:
                if (saveMenu.screen == SaveMenu::SCR_BROWSER) {
                    if (saveMenu.browser.saveMode) saveMenu.openSave();
                    else saveMenu.openLoad();
                } else {
                    closeSaveLoadScreen();
                }
                break;
            default: break;
        }
    }

    void drawSaveLoadScreen() {
        if (saveMenuFromPause) drawGameplayFrame();    // 暂停中的原画面作为背景
        if (saveMenu.screen == SaveMenu::SCR_BROWSER) saveMenu.drawBrowser(renderer.get(), font);
        else saveMenu.drawSlots(renderer.get(), font, slotMeta, saveMenuFromPause);
    }

    // ======== OPTIONS SCREEN ========
    void updateOptionScreen(const Uint8* keys) {
        static bool oJustEntered = true;
        MenuKeys mk(keys);
        if (oJustEntered) { upWas=mk.up; downWas=mk.down; enterWas=mk.enter; escWas=mk.esc; oJustEntered=false; }
        if (mk.up && !upWas && optionCursor > 0)    { optionCursor--; audio.sndMenuMove(); }
        if (mk.down && !downWas && optionCursor < 4) { optionCursor++; audio.sndMenuMove(); }
        if (mk.enter && !enterWas) {
            audio.sndMenuConfirm();
            if (optionCursor == 0) { aimAssistOn = !aimAssistOn; storeSettings(); }
            else if (optionCursor == 1) { voiceLang = (voiceLang + 1) % 3; storeSettings(); }   // 0=中文 1=English 2=OFF
            else if (optionCursor == 2) { reduceShakeOn = !reduceShakeOn; storeSettings(); applyAccessibility(); }
            else if (optionCursor == 3) { reduceFlashOn = !reduceFlashOn; storeSettings(); applyAccessibility(); }
            else if (optionCursor == 4) { atSoundMenu = true; oJustEntered = true; }
        }
        if (mk.esc && !escWas) {
            audio.sndMenuBack();
            optionCursor = 0; atOptionScreen = false; oJustEntered = true;
            if (optionFromPause) paused = true;
            else atStartScreen = true;
        }
        upWas=mk.up; downWas=mk.down; enterWas=mk.enter; escWas=mk.esc;
    }

    void drawOptionScreen() {
        SDL_Renderer* r = renderer.get();
        renderer.setColor(0, 0, 0); renderer.clear();
        if (background) background->drawStarsFullscreen(r);
        ArtFX::BlendGuard guard(r);
        uistyle::scrim(r, 66);
        uistyle::frame(r, 30, 24, WIN_WIDTH - 60, WIN_HEIGHT - 48, 24, 100);
        uistyle::title(r, font, "OPTIONS", 42, 4);
        uistyle::rule(r, CENTER_X, 86, 190, uistyle::LINE, 170, true);

        // 5 行：AIM ASSIST / VOICE LANG / REDUCE SHAKE / REDUCE FLASH / SOUND（无障碍两项直接放 OPTIONS）
        const char* labels[5] = {"AIM ASSIST", "VOICE LANG", "REDUCE SHAKE", "REDUCE FLASH", "SOUND"};
        const int Y0 = 128, GAP = 63;
        uistyle::panel(r, CENTER_X - 300, 104, 600, 334, uistyle::LINE, 238);
        uistyle::frame(r, CENTER_X - 305, 99, 610, 344, 16, 72);
        for (int i = 0; i < 5; ++i) {
            int ly = Y0 + i * GAP;
            int lx = CENTER_X - 230;
            bool sel = (i == optionCursor);
            if (sel) {
                uistyle::selection(r, CENTER_X - 284, ly - 11, 568, 46);
                font.drawStringColor(r, labels[i], lx, ly, 3,
                                     uistyle::AMBER_HI.r, uistyle::AMBER_HI.g,
                                     uistyle::AMBER_HI.b, 255);
            } else {
                font.drawStringColor(r, labels[i], lx, ly, 3, 176, 196, 210, 238);
            }
            if (i == 0 || i == 2 || i == 3) {
                bool on = (i == 0) ? aimAssistOn : (i == 2 ? reduceShakeOn : reduceFlashOn);
                int tx = CENTER_X + 120;
                // ON = 薄荷（启用/成功）；OFF = 冷钢灰。
                uistyle::togglePill(r, font, tx, ly - 3, 70, 28, on, on ? "ON" : "OFF");
            } else if (i == 1) {
                const char* vlLabels[3] = {"ZH", "EN", "OFF"};
                int tx = CENTER_X + 120;
                // 语言 = 信息值：冷青胶囊；OFF 时退回钢灰。
                bool vlOn = (voiceLang != 2);
                ArtFX::techPanel(r, tx, ly - 3, 70, 28, 8, 14, 18,
                                 vlOn ? uistyle::CYAN.r : uistyle::LINE.r,
                                 vlOn ? uistyle::CYAN.g : uistyle::LINE.g,
                                 vlOn ? uistyle::CYAN.b : uistyle::LINE.b, 255);
                if (vlOn) uistyle::fill(r, tx + 4, ly + 1, 2, 20, uistyle::CYAN_HI, 190);
                const char* vl = vlLabels[voiceLang];
                int vw = (int)strlen(vl) * 12;
                font.drawStringColor(r, vl, tx + (70 - vw) / 2, ly + 4, 2,
                                     vlOn ? uistyle::CYAN_HI.r : uistyle::DIM.r,
                                     vlOn ? uistyle::CYAN_HI.g : uistyle::DIM.g,
                                     vlOn ? uistyle::CYAN_HI.b : uistyle::DIM.b, 245);
            } else {
                // SOUND 子菜单入口：琥珀箭头 = 可进入的交互项。
                font.drawStringColor(r, ">", CENTER_X + 130, ly, 3,
                                     uistyle::AMBER.r, uistyle::AMBER.g, uistyle::AMBER.b,
                                     sel ? 255 : 195);
            }
            if (sel) {
                int itemW = (int)strlen(labels[i]) * 6 * 3;
                UIRenderer::drawMenuCursor(r, lx - 22, ly + 11, 10);
                UIRenderer::drawMenuUnderline(r, lx, ly + 25, itemW);
            }
        }
        uistyle::hint(r, font, "W/S:SELECT   ENTER:CONFIRM   ESC:BACK", 548);
        saveMenu.drawStatusOverlay(r, font);   // SETTINGS SAVE FAILED 等提示（全局计时）
    }

    // ======== SOUND MENU ========
    void updateSoundMenu(const Uint8* keys) {
        static bool sJustEntered = true;
        MenuKeys mk(keys);
        bool leftNow = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
        bool rightNow = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];
        if (sJustEntered) {
            upWas=mk.up; downWas=mk.down; escWas=mk.esc; enterWas=mk.enter;
            leftWas=leftNow; rightWas=rightNow; sJustEntered=false;
        }
        if (mk.up && !upWas && soundCursor > 0)    { soundCursor--; audio.sndMenuMove(); }
        if (mk.down && !downWas && soundCursor < 5) { soundCursor++; audio.sndMenuMove(); }
        if (mk.esc && !escWas)  { audio.sndMenuBack(); atSoundMenu = false; sJustEntered = true; }
        if (mk.enter && !enterWas && soundCursor == 5) { audio.sndMenuBack(); atSoundMenu = false; sJustEntered = true; }

        bool changed = false;
        if (leftNow && !leftWas) {
            if (soundCursor == 0) { audio.adjBgmVolume(-1); changed = true; }
            if (soundCursor == 1) { audio.adjSfxVolume(-1); changed = true; }
            if (soundCursor == 2) { audio.adjEqLow(-1); changed = true; }
            if (soundCursor == 3) { audio.adjEqMid(-1); changed = true; }
            if (soundCursor == 4) { audio.adjEqHigh(-1); changed = true; }
        }
        if (rightNow && !rightWas) {
            if (soundCursor == 0) { audio.adjBgmVolume(1); changed = true; }
            if (soundCursor == 1) { audio.adjSfxVolume(1); changed = true; }
            if (soundCursor == 2) { audio.adjEqLow(1); changed = true; }
            if (soundCursor == 3) { audio.adjEqMid(1); changed = true; }
            if (soundCursor == 4) { audio.adjEqHigh(1); changed = true; }
        }
        if (changed) { audio.sndMenuMove(); storeSettings(); }   // 音量/EQ 改动立即持久化
        upWas=mk.up; downWas=mk.down; escWas=mk.esc; enterWas=mk.enter;
        leftWas=leftNow; rightWas=rightNow;
    }

    void drawSoundMenu() {
        SDL_Renderer* r = renderer.get();
        renderer.setColor(0, 0, 0); renderer.clear();
        if (background) background->drawStarsFullscreen(r);
        ArtFX::BlendGuard guard(r);
        uistyle::scrim(r, 66);
        uistyle::frame(r, 30, 24, WIN_WIDTH - 60, WIN_HEIGHT - 48, 24, 100);
        uistyle::title(r, font, "SOUND", 42, 4);
        uistyle::rule(r, CENTER_X, 86, 190, uistyle::LINE, 170, true);

        const char* labels[6] = {"BGM VOL", "SFX VOL", "EQ LOW", "EQ MID", "EQ HIGH", "BACK"};
        const int Y0 = 124, GAP = 54;
        uistyle::panel(r, CENTER_X - 306, 100, 612, 342, uistyle::LINE, 238);
        uistyle::frame(r, CENTER_X - 311, 95, 622, 352, 16, 72);
        for (int i = 0; i < 6; ++i) {
            int ly = Y0 + i * GAP;
            int lx = CENTER_X - 225;
            bool sel = (i == soundCursor);
            if (sel) {
                uistyle::selection(r, CENTER_X - 288, ly - 10, 576, 42);
                font.drawStringColor(r, labels[i], lx, ly, 3,
                                     uistyle::AMBER_HI.r, uistyle::AMBER_HI.g,
                                     uistyle::AMBER_HI.b, 255);
            } else {
                font.drawStringColor(r, labels[i], lx, ly, 3, 176, 196, 210, 238);
            }
            int sx = CENTER_X + 50, sw = 160;
            char vbuf[8] = {0};
            if (i < 5) {
                switch (i) {
                    case 0: snprintf(vbuf, sizeof(vbuf), "%d", audio.getBgmVolume());
                            UIRenderer::drawSlider(r, sx, ly+6, sw, audio.getBgmVolume(), 1, 10, false); break;
                    case 1: snprintf(vbuf, sizeof(vbuf), "%d", audio.getSfxVolume());
                            UIRenderer::drawSlider(r, sx, ly+6, sw, audio.getSfxVolume(), 1, 10, false); break;
                    case 2: snprintf(vbuf, sizeof(vbuf), "%+d", audio.getEqLow());
                            UIRenderer::drawSlider(r, sx, ly+6, sw, audio.getEqLow(), -5, 5, true); break;
                    case 3: snprintf(vbuf, sizeof(vbuf), "%+d", audio.getEqMid());
                            UIRenderer::drawSlider(r, sx, ly+6, sw, audio.getEqMid(), -5, 5, true); break;
                    case 4: snprintf(vbuf, sizeof(vbuf), "%+d", audio.getEqHigh());
                            UIRenderer::drawSlider(r, sx, ly+6, sw, audio.getEqHigh(), -5, 5, true); break;
                }
                font.drawStringColor(r, vbuf, sx + sw + 14, ly, 2,
                                     sel ? uistyle::TEXT_HI.r : uistyle::DIM.r,
                                     sel ? uistyle::TEXT_HI.g : uistyle::DIM.g,
                                     sel ? uistyle::TEXT_HI.b : uistyle::DIM.b, sel ? 250 : 225);
            } else {
                // BACK：可交互箭头（琥珀）。
                font.drawStringColor(r, ">", sx, ly, 3,
                                     sel ? uistyle::AMBER_HI.r : uistyle::AMBER.r,
                                     sel ? uistyle::AMBER_HI.g : uistyle::AMBER.g,
                                     sel ? uistyle::AMBER_HI.b : uistyle::AMBER.b,
                                     sel ? 255 : 195);
            }
            if (sel) {
                int itemW = (int)strlen(labels[i]) * 6 * 3;
                UIRenderer::drawMenuCursor(r, lx - 22, ly + 11, 10);
                UIRenderer::drawMenuUnderline(r, lx, ly + 25, itemW);
            }
        }
        uistyle::hint(r, font, "W/S:SELECT   A/D:ADJUST   ENTER/ESC:BACK", 548);
        saveMenu.drawStatusOverlay(r, font);   // SETTINGS SAVE FAILED 等提示（全局计时）
    }

    // ======== GAMEPLAY UPDATE ========
    void updateGameplay(const Uint8* keys) {
        int cm = chapterMode();
        if (cm == 2) { updateCh3Gameplay(keys); return; }
        if (cm == 3) { updateCh4Gameplay(keys); return; }
        bool isSide = chapterMgr.getConfig().isSideScrolling;
        if (isSide) {
            // ======== Chapter 2 side-scrolling update ========
            // 转场期间冻结玩家输入与位置：飞机位置由 updateCh2Transition() 接管
            if (ch2FadeTimer <= 0 && ch2Flow != C2_ENDING) {
                bool moveLeft  = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
                bool moveRight = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];
                bool moveUp    = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
                bool moveDown  = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
                int px = player->getX(), py = player->getY();
                if (moveLeft)  px -= 6;
                if (moveRight) px += 6;
                if (moveUp)    py -= 6;
                if (moveDown)  py += 6;
                if (px < 10) px = 10;
                if (py < 10) py = 10;
                if (py > WIN_HEIGHT - 16) py = WIN_HEIGHT - 16;
                if (py < 16) py = 16;
                if (px > WIN_WIDTH - player->getNoseOffset() - 4)
                    px = WIN_WIDTH - player->getNoseOffset() - 4;
                // Gate scene: the closed door blocks the plane; once it opens,
                // the plane may fly right into the doorway
                if (ch2Flow == C2_GATE) {
                    double maxGateX = (gateScene.isOpen() || gateScene.doorOpen > 0.5) ? 700.0 : 560.0;
                    if (px > maxGateX) px = maxGateX;
                }
                // 室内门禁：门未开时停在舱壁前，开门后才允许穿过去
                if (ch2Flow == C2_AIRLOCK) {
                    double maxAirX = Ch2AirlockScene::canPass(ch2PhaseTimer) ? 730.0 : 630.0;
                    if (px > maxAirX) px = maxAirX;
                }

                int noseX = px + player->getNoseOffset();
                // Energy wall only during combat (after auto-spawn begins)。
                // Boss 战的大六边形盾占住右侧，活动边界收缩到 x=470（机头），
                // 玩家不能钻进盾面里；其余段落仍是原来的 642。
                int wallX = ch2EnergyWallX();
                if (autoSpawnPhase > 0 && noseX > wallX) {
                    px = wallX - player->getNoseOffset();
                    wallFlashTimer = 28; wallContactY = py; wallAnimFrame++;
                } else if (wallFlashTimer > 0) { wallFlashTimer--; wallAnimFrame++; }

                player->setX(px); player->setY(py);
            }

            bool shoot = (ch2FadeTimer <= 0) && keys[SDL_SCANCODE_SPACE];

            // Shooting (disabled during the gate scene)
            if (dmFireCooldown > 0) dmFireCooldown--;
            if (ch2Flow != C2_GATE && ch2Flow != C2_AIRLOCK && ch2Flow != C2_ENDED &&
                ch2Flow != C2_ENDING && shoot && dmFireCooldown <= 0) {
                int nGuns = player->getGunCount();
                for (int g = 0; g < nGuns; ++g) {
                    int ox, oy;
                    player->getGunOffset(g, ox, oy);
                    bulletMgr.addBulletSideScrollAt(*player, ox, oy, &audio);
                }
                dmFireCooldown = 7;
            }
            bulletMgr.update(alienMgr.all());
            bulletMgr.removeInactive();

            // ==== C2_ENDING：结尾过场完全接管镜头与输入 ====
            // v1.2.31.2：过场改为纯画面自动播放（无台词/无字幕/无画面文字），
            // 走完时间轴后直接交给 C2_ENDED → MISSION COMPLETE；对第二章结尾的
            // 解释说明移到第三章开头旁白（startChapterNarration case 2）。
            if (ch2Flow == C2_ENDING) {
                labScene.update();
                endingCutscene.update(keys, audio, particleMgr, floatingTextMgr);
                if (endingCutscene.isFinished() && !ch2EpilogueStarted) {
                    ch2EpilogueStarted = true;
                    endingCutscene.applyFinalPlayerPosition(*player);
                    enterCh2Flow(C2_ENDED);
                }
                updateDialogueCommon();
                floatingTextMgr.update();
                particleMgr.update();
                particleMgr.removeInactive();
                return;
            }

            // ==== Ch2 scripted flow state machine ====
            switch (ch2Flow) {
                case C2_GATE:     updateCh2Gate(); break;
                case C2_CORRIDOR: updateCh2Corridor(); break;
                case C2_SPHERE:   updateCh2Sphere(); break;
                case C2_CHASE:    updateCh2Chase(keys); break;
                case C2_LAB:      updateCh2Lab(); break;
                case C2_BOSS:     updateCh2Boss(); break;
                case C2_AIRLOCK:  updateCh2Airlock(); break;
                case C2_ENDED:    updateCh2Ended(keys); break;
            }

            // ==== Scene transition: fade out → switch → fade in + left fly-in ====
            if (ch2FadeTimer > 0) updateCh2Transition();

            // 研究室的灯/全息动画在 C2_LAB / C2_BOSS / C2_ENDED 持续播放
            if (ch2Flow == C2_LAB || ch2Flow == C2_BOSS || ch2Flow == C2_ENDED)
                labScene.update();

            // ==== Enemies + invincibility (combat flows only) ====
            if (ch2Flow == C2_CHASE || ch2Flow == C2_BOSS) {
                player->updateInvFrames();
                ch2AlienMgr.update(bulletMgr, particleMgr, audio, score, *player, floatingTextMgr, playerHitCount);
                dmMgr.update(bulletMgr, particleMgr, audio, score, *player, floatingTextMgr, playerHitCount);
                if (ch2GameOver) gameOver = true;
            } else {
                player->updateInvFrames();
            }

            // ==== NightElf white energy (post-upgrade) ====
            if (player == &nightElf) {
                nightElf.setTripleFire(nightElfEnergy.isTripleActive());
                nightElfEnergy.update();
                if (nightElfEnergy.justEnteredTriple()) {
                    audio.sndTripleOn();
                    floatingTextMgr.spawn((float)player->getX(), (float)(player->getY() - 26),
                                          "TRIPLE FIRE!", 255, 255, 255);
                    floatingTextMgr.spawn((float)player->getX() + 1, (float)(player->getY() - 27),
                                          "TRIPLE FIRE!", 0, 0, 0);
                }
                if (nightElfEnergy.isTripleActive()) {
                    int tt = nightElfEnergy.getTripleTimer();
                    if (tt > 0 && tt <= NightElfEnergy::COUNTDOWN_START && tt % 30 == 0)
                        audio.sndTripleCountdown();
                }
            }

            // ==== Shift input + pulse release (any flow, unlocked only) ====
            bool shiftNow = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
            shiftJustPressed = (shiftNow && !shiftWas);
            shiftWas = shiftNow;
            if (pulseSystem.unlocked && pulseSystem.isFull() && shiftJustPressed) {
                pulseSystem.release((float)player->getX(), (float)player->getY(), particleMgr, audio);
                // v1.2.30: Pulse release repairs 0.5 HP (displayed as a half heart),
                // capped at the current frame's maximum.
                if (ch2PlayerHP < ch2PlayerMaxHP()) {
                    ch2PlayerHP += 0.5;
                    if (ch2PlayerHP > ch2PlayerMaxHP()) ch2PlayerHP = ch2PlayerMaxHP();
                }
            }

            // ==== Pulse energy auto-charge + pulse update + collisions ====
            playerHitCount = 0;   // 命中计数仅保留给旧接口，不再给任何能量条充能
            pulseSystem.update();
            pulseSystem.collideWithBullets(
                const_cast<std::vector<Ch2EnemyBullet>&>(ch2AlienMgr.getBullets()), particleMgr);
            pulseSystem.collideWithBullets(
                const_cast<std::vector<Ch2EnemyBullet>&>(dmMgr.getBullets()), particleMgr);
            pulseSystem.collideWithAliens(ch2AlienMgr, particleMgr, audio, score, playerHitCount);
            pulseSystem.collideWithDanmaku(dmMgr, particleMgr, audio, score, playerHitCount);

            // ==== Dialogue (shared update + character sounds) ====
            updateDialogueCommon();

            floatingTextMgr.update();
            particleMgr.update();
            particleMgr.removeInactive();
            if (aimAssistOn) drawAimAssistSide(true);
            return;
        }

        if (phase != PHASE_BOSS_DEFEAT) {
            // Ch1Boss trigger
            if (score >= chapterMgr.getConfig().bossTriggerScore && phase == PHASE_PLAY) {
                boss.trigger();
                phase = PHASE_BOSS_INTRO;
                alienMgr.setAllInvincible();
            }

            // Difficulty growth
            if (phase == PHASE_PLAY) {
                difficultyTimer++;
                alienMgr.updateMovementParams(difficultyTimer);
            }

            // TrainingPlane input
            player->handleInput(keys);

            // Shooting
            if (keys[SDL_SCANCODE_SPACE] && bulletMgr.canFire()) {
                bulletMgr.addBullet((TrainingPlane&)*player, &audio);
                bulletMgr.setCooldown();
            }
            bulletMgr.decrementCooldown();

            // Enable enemies after score-0 dialogue finishes (Ch1 only; Ch2+ immediately)
            if (!enemiesEnabled && (chapterMgr.getConfig().chapterNumber != 1 || (triggeredScores[0] && !dialogueSys.isActive())))
                enemiesEnabled = true;

            // Spawn
            if (!enemiesEnabled) {
                if (phase == PHASE_PLAY) alienMgr.spawnTimerRef()--;
            } else if (phase == PHASE_BOSS_FIGHT && boss.isActive()) {
                if (alienMgr.spawnTimerRef() <= 0) {
                    alienMgr.spawnAlienFromBoss(boss.getX(), boss.getY(), score);
                    alienMgr.spawnTimerRef() = alienMgr.currentSpawnInterval(score, difficultyTimer) + (rand() % 20);
                }
                alienMgr.spawnTimerRef()--;
            } else if (phase == PHASE_PLAY) {
                if (alienMgr.spawnTimerRef() <= 0) {
                    alienMgr.spawnAlien(score);
                    alienMgr.spawnTimerRef() = alienMgr.currentSpawnInterval(score, difficultyTimer) + (rand() % 30);
                }
                alienMgr.spawnTimerRef()--;
            }

            // Ch1Shockwave
            if (score >= 30 && (phase == PHASE_PLAY || phase == PHASE_BOSS_FIGHT)) {
                shockwaveMgr.attemptAutoRelease(score, *player, floatingTextMgr, &audio, &particleMgr);
            }

            // Updates
            bulletMgr.update(alienMgr.all());
            if (phase != PHASE_BOSS_INTRO && phase != PHASE_BOSS_PHASE2) {
                alienMgr.update(false, 0, gameOver, baseHP, particleMgr, &audio);
                if (gameOver) menuSelection = 0;
            }
            // Base fire effects (burning wreckage on the ground)
            baseFireTimer++;
            if (baseFireTimer % 4 == 0) {
                // Fire particles at 2-3 random spots on the base
                for (int fi = 0; fi < 3; ++fi) {
                    int fx = 100 + rand() % 600;
                    int fy = WIN_HEIGHT - 25 - rand() % 45;
                    particleMgr.spawnExplosion(fx, fy, 2 + rand() % 3);
                }
            }
            if (baseFireTimer % 30 == 0) {
                // Larger burst at a random base position
                int bx = 120 + rand() % 560;
                int by = WIN_HEIGHT - 20 - rand() % 35;
                particleMgr.spawnExplosion(bx, by, 8 + rand() % 10);
            }
            // Smoke: white particles rising from base
            if (baseFireTimer % 6 == 0) {
                for (int si = 0; si < 2; ++si) {
                    int sx = 80 + rand() % 640;
                    int sy = WIN_HEIGHT - 15 - rand() % 40;
                    double svx = (rand() % 30 - 15) / 20.0;
                    double svy = -(0.6 + (rand() % 40) / 100.0);
                    particleMgr.spawnWhiteParticle(sx, sy, svx, svy, 30 + rand() % 20);
                }
            }
            particleMgr.update();
            shockwaveMgr.update();
            floatingTextMgr.update();
            if (chapterMgr.getConfig().chapterNumber == 1) {
            if (!triggeredScores[0] && lastScore < 0 && score >= 0 && !dialogueSys.isActive()) {
                triggeredScores[0] = true;
                dialogueSys.queueDialogue("Ally (ai copilot)", "Martha, you're the only one in the air.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Hold on as long as you can. The base shockwave cannon is charging.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[3] && lastScore < 3 && score >= 3 && !dialogueSys.isActive()) {
                triggeredScores[3] = true;
                dialogueSys.queueDialogue("Ally (ai copilot)", "These enemies are made of energy.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Destroy them. We can collect the energy.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[15] && lastScore < 15 && score >= 15 && !dialogueSys.isActive()) {
                triggeredScores[15] = true;
                dialogueSys.queueDialogue("", "Tower communication restored.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[20] && lastScore < 20 && score >= 20 && !dialogueSys.isActive()) {
                triggeredScores[20] = true;
                dialogueSys.queueDialogue("Tower (ai)", "Shockwave cannon ready.");
                dialogueSys.queueDialogue("Bryssa from Tower", "A little more energy!");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[30] && lastScore < 30 && score >= 30 && !dialogueSys.isActive()) {
                triggeredScores[30] = true;
                dialogueSys.queueDialogue("Tower (ai)", "Defense system charged.");
                dialogueSys.queueDialogue("Tower (ai)", "More enemies incoming. Keep gathering energy.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[40] && lastScore < 40 && score >= 40 && !dialogueSys.isActive()) {
                triggeredScores[40] = true;
                dialogueSys.queueDialogue("Bryssa from Tower", "The trainer shares energy with the base.");
                dialogueSys.queueDialogue("Bryssa from Tower", "You and the base will upgrade together.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[50] && lastScore < 50 && score >= 50 && !dialogueSys.isActive()) {
                triggeredScores[50] = true;
                dialogueSys.queueDialogue("Tower (ai)", "Keep gathering energy.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[55] && lastScore < 55 && score >= 55 && !dialogueSys.isActive()) {
                triggeredScores[55] = true;
                dialogueSys.queueDialogue("Ally (ai copilot)", "System checking.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Done.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[61] && lastScore < 61 && score >= 61 && !dialogueSys.isActive()) {
                triggeredScores[61] = true;
                dialogueSys.queueDialogue("Tower (ai)", "Base upgraded again.");
                dialogueSys.queueDialogue("Bryssa from Tower", "Radar shows even more enemies! Watch out!");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[70] && lastScore < 70 && score >= 70 && !dialogueSys.isActive()) {
                triggeredScores[70] = true;
                dialogueSys.queueDialogue("Ally (ai copilot)", "System checking result:");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Aim assist system on this plane.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "You shall find it somewhere.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[80] && lastScore < 80 && score >= 80 && !dialogueSys.isActive()) {
                triggeredScores[80] = true;
                dialogueSys.queueDialogue("Ally (ai copilot)", "I've lost contact with the tower!");
                dialogueSys.queueDialogue("Ally (ai copilot)", "But you and the base can upgrade again soon.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[105] && lastScore < 105 && score >= 105 && !dialogueSys.isActive()) {
                triggeredScores[105] = true;
                dialogueSys.queueDialogue("", "Tower communication restored.");
                dialogueSys.queueDialogue("Tower (ai)", "Massive energy signature detected.");
                dialogueSys.queueDialogue("Tower (ai)", "Analyzing source...");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[120] && lastScore < 120 && score >= 120 && !dialogueSys.isActive()) {
                triggeredScores[120] = true;
                dialogueSys.queueDialogue("Bryssa from Tower", "It's a capital ship.");
                dialogueSys.queueDialogue("Bryssa from Tower", "Telamondo-class. Martha, this is what the defense system was built for.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[160] && lastScore < 160 && score >= 160 && !dialogueSys.isActive()) {
                triggeredScores[160] = true;
                dialogueSys.queueDialogue("Tower (ai)", "Enemy capital ship approaching.");
                dialogueSys.queueDialogue("Tower (ai)", "Entering weapons range in 40 seconds.");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[180] && lastScore < 180 && score >= 180 && !dialogueSys.isActive()) {
                triggeredScores[180] = true;
                dialogueSys.queueDialogue("Bryssa from Tower", "Shockwave Defense System is fully charged");
                dialogueSys.queueDialogue("Bryssa from Tower", "Martha, just keep them off us!");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[195] && lastScore < 195 && score >= 195 && !dialogueSys.isActive()) {
                triggeredScores[195] = true;
                dialogueSys.queueDialogue("Ally (ai copilot)", "Here it comes...!");
                dialogueSys.start(); lastScore = score;
            }
            if (!triggeredScores[210] && lastScore < 210 && score >= 210 && !dialogueSys.isActive()) {
                triggeredScores[210] = true;
                dialogueSys.queueDialogue("Bryssa from Tower", "Base defense systems are strengthening.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Firepower systems being enhanced.");
                dialogueSys.start(); lastScore = score;
            }
            if (bossPhase2DialogueTriggered && !dialogueSys.isActive()) {
                bossPhase2DialogueTriggered = false;
                dialogueSys.queueDialogue("Ally (ai copilot)", "Telamondo can absorb energy!");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Our firepower can match it!");
                dialogueSys.start(); lastScore = score;
            }
            } // chapter 1 dialogue triggers
            if (!dialogueSys.isActive()) lastScore = score;
            updateDialogueCommon();

            // Ch1Boss movement
            if (phase == PHASE_BOSS_FIGHT || phase == PHASE_BOSS_PHASE2) {
                boss.updateMovement();
            }
            if (phase == PHASE_BOSS_FIGHT && boss.isActive() && boss.isCh1HealWavesEnabled()) {
                boss.updateCh1HealWaves(particleMgr, alienMgr, &audio);
            }

            // Phase2 trigger
            int totalHP = boss.getHp() + boss.getBonusHp();
            if (phase == PHASE_BOSS_FIGHT && !boss.isPhase2Triggered() && boss.isActive() &&
                totalHP <= (boss.getMaxHp() + boss.getBonusHp()) / 2) {
                boss.triggerPhase2();
                phase = PHASE_BOSS_PHASE2;
                alienMgr.setAllInvincible();
                bossPhase2DialogueTriggered = true;
            }

            // ======== PHASE_BOSS_INTRO ========
            if (phase == PHASE_BOSS_INTRO) {
                boss.updateEnterAnimation(&audio);
                boss.updateShake(&audio);
                alienMgr.update(true, 0.2, gameOver, baseHP, particleMgr, &audio);
                alienMgr.setAllInvincible(); // keep all aliens blue after entry completes
                // Absorb logic
                if (!boss.isEntering() && boss.getShakeTimer() == 0 && boss.absorbTimerRef() >= 0) {
                    if (boss.updateAbsorbStateMachine(alienMgr, bulletMgr, particleMgr, &audio)) {
                        alienMgr.setAllVulnerable();
                    }
                    boss.updateAbsorbAnimations(alienMgr, particleMgr);
                }
                if (boss.postAbsorbTimerRef() > 0) {
                    boss.updatePostAbsorbShake(&audio);
                    if (boss.postAbsorbTimerRef() == 0) phase = PHASE_BOSS_FIGHT;
                }
            }

            // ======== PHASE_BOSS_PHASE2 ========
            if (phase == PHASE_BOSS_PHASE2) {
                boss.updateShake(&audio);
                alienMgr.update(true, 0.2, gameOver, baseHP, particleMgr, &audio);
                alienMgr.setAllInvincible(); // keep all aliens blue after entry completes
                if (boss.getShakeTimer() == 0 && boss.absorbTimerRef() >= 0) {
                    if (boss.updateAbsorbStateMachine(alienMgr, bulletMgr, particleMgr, &audio)) {
                        alienMgr.setAllVulnerable();
                        boss.setCh1HealWavesEnabled(true);
                    }
                    boss.updateAbsorbAnimations(alienMgr, particleMgr);
                }
                if (boss.postAbsorbTimerRef() > 0) {
                    boss.updatePostAbsorbShake(&audio);
                    if (boss.postAbsorbTimerRef() == 0) phase = PHASE_BOSS_FIGHT;
                }
            }

            // ======== COLLISION DETECTION ========
            // Ch1Bullet vs Ch1Alien
            for (auto& b : bulletMgr.all()) {
                if (!b.active || !b.canDamage) continue;
                for (auto& a : alienMgr.all()) {
                    if (!a.active) continue;
                    double ax = perspLeft(a.y) + a.t * perspWidth(a.y);
                    double dx = b.x - ax, dy = b.y - a.y;
                    double depthBelow = (a.y - HORIZON_Y) / (WIN_HEIGHT - HORIZON_Y);
                    double alienScale = (depthBelow < 0) ? 0.08 : 0.08 + 0.92 * depthBelow;
                    if (alienScale < 0.08) alienScale = 0.08;
                    if (alienScale > 1.0)  alienScale = 1.0;
                    double hitRadius = 28.0 * alienScale + 10.0;
                    // far (scale≈0.08) → hitR≈12, near (scale≈1.0) → hitR≈38
                    if (dx*dx + dy*dy < hitRadius * hitRadius) {
                        b.active = false; b.canDamage = false;
                        if (a.invincibleFrames != 0) {
                            particleMgr.spawnExplosion(b.x, b.y, 3);
                            break;
                        }
                        a.hp--;
                        audio.sndHit();
                        if (a.hp <= 0) {
                            a.active = false;
                            particleMgr.spawnExplosion(ax, a.y, 22);
                            audio.sndExplosionBig();
                            score++;
                            bulletMgr.updateParams(score / 30);
                            shockwaveMgr.updateParams(score / 30);
                        } else {
                            particleMgr.spawnExplosion(b.x, b.y, 4);
                        }
                        break;
                    }
                }
            }
            bulletMgr.removeInactive();

            // Ch1Shockwave vs Ch1Alien
            for (auto& a : alienMgr.all()) {
                if (!a.active || a.invincibleFrames != 0) continue;
                int scoreBefore = score;
                shockwaveMgr.collideWithAlien(a, particleMgr, &audio, score);
                if (score != scoreBefore) {
                    bulletMgr.updateParams(score / 30);
                    shockwaveMgr.updateParams(score / 30);
                }
            }

            // Blue beam hit detection
            for (auto& b : bulletMgr.all()) {
                if (!b.active || !b.blueBeam) continue;
                if (b.beamTargetIndex < 0 || b.beamTargetIndex >= (int)alienMgr.all().size()) continue;
                Ch1Alien& a = alienMgr.all()[b.beamTargetIndex];
                if (!a.active || a.beingAbsorbed) { b.active = false; continue; }
                double ax = perspLeft(a.y) + a.t * perspWidth(a.y);
                double dx = b.x - ax, dy = b.y - a.y;
                if (dx*dx + dy*dy < 28.0 * 28.0) {
                    b.active = false;
                    for (int i = 0; i < 12; ++i) {
                        particleMgr.spawnWhiteParticle(ax + (rand()%14-7), a.y + (rand()%14-7),
                            (rand()%30-15)/6.0, (rand()%30-15)/6.0, 15 + rand()%10);
                    }
                    a.beingAbsorbed = true;
                    audio.sndBossAbsorb();
                    a.absorbFrame = 0;
                    a.absorbDuration = 70;
                    a.absorbStartX = ax;
                    a.absorbStartY = a.y;
                    boss.absorbStateRef() = Ch1Boss::SPIRALING;
                }
            }

            // Ch1Bullet vs Ch1Boss
            if (boss.isActive() && phase != PHASE_BOSS_INTRO && phase != PHASE_BOSS_PHASE2 && phase != PHASE_BOSS_DEFEAT) {
                for (auto& b : bulletMgr.all()) {
                    if (!b.active || !b.canDamage) continue;
                    double dx = b.x - boss.getX(), dy = b.y - boss.getY();
                    if (dx*dx + dy*dy < 55.0 * 55.0) {
                        b.active = false; b.canDamage = false;
                        boss.flashTimerRef() = 5;
                        audio.sndBossHit();
                        particleMgr.spawnExplosion(b.x, b.y, 4);
                        boss.takeDamage(1);
                        if (boss.getHp() <= 0) {
                            phase = PHASE_BOSS_DEFEAT;
                            bossDefeatTimer = 0;
                        }
                    }
                }
                // Ch1Shockwave vs Ch1Boss
                shockwaveMgr.collideWithBoss(boss.getX(), boss.getY(), boss.lastHitBySWRef(),
                    boss.bonusHpRef(), boss.hpRef(), boss.flashTimerRef(), particleMgr, &audio);
                if (boss.getHp() <= 0) {
                    phase = PHASE_BOSS_DEFEAT;
                    bossDefeatTimer = 0;
                }
            }

            // Cleanup
            bulletMgr.removeInactive();
            alienMgr.removeInactive();
            particleMgr.removeInactive();
            shockwaveMgr.removeInactive();
        } else {
            // ======== PHASE_BOSS_DEFEAT ========
            updateBossDefeat(keys);
        }
        if (aimAssistOn) drawAimAssist(true);
    }

    // ======== DIALOGUE COMMON (both chapters) ========
    // Plays the dubbed voice clip for a text line (manifest lookup by CRC32).
    // Returns true when a clip was found & started (missing/off → false).
    bool playVoiceForText(const std::string& text) {
        if (voiceLang >= 2) return false;   // OFF: keep letter pops, no voice
        if (text.empty()) return false;
        uint32_t h = AudioEngine::voiceCrc32(text.c_str());
        std::map<uint32_t, std::string>::const_iterator it = voicePaths[voiceLang].find(h);
        if (it == voicePaths[voiceLang].end()) return false;
        audio.stopVoice();   // cut the previous line's clip (fast page-flipping)
        return audio.playVoice(it->second.c_str());
    }

    void updateDialogueCommon() {
        dialogueSys.update(false);  // no ENTER skip for in-game dialogue

        // Voice hook: play the dubbed clip when the current line changes
        if (dialogueSys.isActive()) {
            const std::string& txt = dialogueSys.currentText();
            uint32_t h = AudioEngine::voiceCrc32(txt.c_str());
            if (h != lastDialogueHash) {
                lastDialogueHash = h;
                currentLineVoiced = playVoiceForText(txt);
            }
        } else {
            lastDialogueHash = 0;
            currentLineVoiced = false;
        }

        int ticks = dialogueSys.popTicks();
        const std::string& spk = dialogueSys.currentSpeaker();
        while (ticks-- > 0) {
            if (currentLineVoiced) continue;   // real voice clip → skip synthetic blips
            if (spk.find("Ally") != std::string::npos) audio.sndAllyTalk();
            else if (spk.find("Bryssa") != std::string::npos) audio.sndBryssaTalk();
            else if (spk.find("Tower") != std::string::npos) audio.sndTowerTalk();
            else if (spk.find("Martha") != std::string::npos) audio.sndMarthaTalk();
            else if (spk.find("Moonwell") != std::string::npos) audio.sndMoonwellTalk();
            else if (spk.empty()) audio.sndSystemTalk();
            else audio.sndTeletype();
        }
    }

    // ======== CH2 FLOW: GATE (opening scene at Moonwell's vacuum door) ========
    // 流程段落统一入口：切换段落时顺带标记自动存档（结局段不覆盖 AUTO 槽）
    void enterCh2Flow(int f) {
        if (ch2Flow == f) return;
        ch2Flow = f;
        if (f != C2_ENDED) pendingAutoSave = true;
    }

    // ======== CH2 场景切换：淡出 → 换场 → 淡入 + 飞机从左侧飞入 ========
    // 复用已入档的 ch2FadeTimer，不新增存档字段：
    //   1..22 淡出；24 换场；25..46 淡入；30..96 飞机从左侧飞入
    // 淡出色：门禁/廊桥用白（门外是强光），追逐/研究室用黑（进入室内）。
    enum {
        CH2_FADE_OUT_END = 22,
        CH2_SWITCH_AT    = 24,
        CH2_FADE_IN_END  = 46,
        CH2_FLY_START    = 30,
        CH2_FLY_END      = 96
    };

    bool ch2TransitionActive() const { return ch2FadeTimer > 0; }
    bool ch2FadeIsWhite() const { return ch2Flow == C2_GATE || ch2Flow == C2_CORRIDOR; }

    int ch2TransitionAlpha() const {
        int t = ch2FadeTimer;
        if (t <= 0) return 0;
        if (t <= CH2_FADE_OUT_END) return 255 * t / CH2_FADE_OUT_END;
        if (t <= CH2_SWITCH_AT) return 255;
        if (t <= CH2_FADE_IN_END)
            return 255 * (CH2_FADE_IN_END - t) / (CH2_FADE_IN_END - CH2_SWITCH_AT);
        return 0;
    }

    int ch2EntryX() const {
        // 廊桥从左侧飞入到偏左位置；研究室停在暗夜精灵战机前方
        if (ch2Flow == C2_LAB || ch2Flow == C2_BOSS || ch2Flow == C2_ENDED) return 300;
        return 170;
    }

    void beginCh2Transition() {
        if (ch2FadeTimer <= 0) {
            ch2FadeTimer = 1;
            audio.sndTransitionSwell();
        }
    }

    // 在最暗的一帧完成换场：重置新场景、把飞机放到左侧画面外
    void ch2ApplySceneSwitch() {
        if (ch2Flow == C2_GATE) {
            sideBg->reset();
            player->setX(-40); player->setY(WIN_HEIGHT / 2);
            enterCh2Flow(C2_CORRIDOR);
            ch2PhaseTimer = 0;
            if (!dCorridorQueued) {
                dCorridorQueued = true;
                dialogueSys.queueDialogue("Martha", "We're in. The whole facility is silent.");
                dialogueSys.queueDialogue("Bryssa", "It feels like no one has been here for years.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Main power is online. No life signs detected.");
                dialogueSys.queueDialogue("Martha", "Stay sharp. We came here for the comms equipment.");
                dialogueSys.start();
            }
        } else if (ch2Flow == C2_CHASE || ch2Flow == C2_AIRLOCK) {
            ch2AlienMgr.clearBullets();
            dmMgr.clearBullets();
            player->setX(-40); player->setY(WIN_HEIGHT / 2);
            enterCh2Flow(C2_LAB);
            ch2PhaseTimer = 0;
            ch2LabInitDone = false;
            floatingTextMgr.spawn((float)CENTER_X + 1, 160.0f, "CENTRAL LAB", 0, 0, 0);
            floatingTextMgr.spawn((float)CENTER_X, 159.0f, "CENTRAL LAB", 255, 255, 255);
        }
    }

    // 每帧推进转场：换场在最暗帧执行，之后飞机从左侧缓动飞入
    void updateCh2Transition() {
        ch2FadeTimer++;
        if (ch2FadeTimer == CH2_SWITCH_AT) ch2ApplySceneSwitch();

        // 门禁段：淡出时让飞机继续驶进门内（输入已冻结，由转场接管）
        if (ch2Flow == C2_GATE && ch2FadeTimer < CH2_SWITCH_AT && player) {
            int nx = player->getX() + 6;
            if (nx > 770) nx = 770;
            player->setX(nx);
            player->setY(WIN_HEIGHT / 2);
        }

        // 换场后：从画面左侧外缓动飞入，末段减速
        if (ch2FadeTimer >= CH2_FLY_START && ch2FadeTimer <= CH2_FLY_END) {
            double t = (ch2FadeTimer - CH2_FLY_START) /
                       double(CH2_FLY_END - CH2_FLY_START);
            double e = 1.0 - std::pow(1.0 - t, 3.0);
            double x0 = -40.0, x1 = (double)ch2EntryX();
            player->setX((int)(x0 + (x1 - x0) * e));
            player->setY(WIN_HEIGHT / 2);
        }
        if (ch2FadeTimer >= CH2_FLY_END) {
            ch2FadeTimer = 0;
            player->setX(ch2EntryX());
            player->setY(WIN_HEIGHT / 2);
        }
    }

    // 转场遮罩：白色/黑色淡入淡出（显式开 BLEND，alpha 才生效）
    void drawCh2TransitionOverlay() {
        int fa = ch2TransitionAlpha();
        if (fa <= 0) return;
        SDL_Renderer* r = renderer.get();
        SDL_BlendMode prev;
        SDL_GetRenderDrawBlendMode(r, &prev);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        if (ch2FadeIsWhite()) SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)fa);
        else SDL_SetRenderDrawColor(r, 0, 0, 0, (Uint8)fa);
        SDL_Rect fr = {0, 0, WIN_WIDTH, WIN_HEIGHT};
        SDL_RenderFillRect(r, &fr);
        SDL_SetRenderDrawBlendMode(r, prev);
    }

    void updateCh2Gate() {
        if (!ch2GateInitDone) {
            ch2GateInitDone = true;
            pulseSystem.energy = Ch2PulseSystem::MAX_ENERGY;   // HUD energy bar starts full
            if (!dGateQueued) {
                dGateQueued = true;
                dialogueSys.queueDialogue("Bryssa", "Are we there? ... Why did we stop?");
                dialogueSys.queueDialogue("Martha", "'Moonwell' ... no response at all.");
                dialogueSys.queueDialogue("Bryssa", "So we can't get in?");
                dialogueSys.queueDialogue("Martha", "Hold on. I'll have Ally try to link into their system.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "... ?");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Accessing Moonwell system.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Connecting. Please wait.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "All their devices are offline. But the facility still has power.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "... Preparing to emit a strong pulse signal. Forcefully waking up nearby hardware.");
                dialogueSys.start();
            }
        }

        // Dialogue finished → Ally starts the pulse sequence
        if (gateScene.getStage() == Ch2GateScene::DIALOGUE && !dialogueSys.isActive()) {
            gateScene.startPulsing();
        }

        // Pulse groups: each drains 1/5 of the full energy bar
        int emitted = gateScene.update(player->getX(), player->getY(), audio);
        if (emitted > 0) {
            pulseSystem.energy -= Ch2PulseSystem::MAX_ENERGY / 5;
            if (pulseSystem.energy < 0) pulseSystem.energy = 0;
        }

        // Scan starts → Moonwell AI speaks
        if (gateScene.getStage() == Ch2GateScene::SCANNING && !dMoonwellQueued && !dialogueSys.isActive()) {
            dMoonwellQueued = true;
            dialogueSys.queueDialogue("Moonwell (ai)", "Scanning code. Verifying ID.");
            dialogueSys.queueDialogue("Moonwell (ai)", "Flight code verified, 21395. Cargo confirmed. No obvious threats. You may proceed.");
            dialogueSys.queueDialogue("Moonwell (ai)", "Welcome, Martha. Ally.");
            dialogueSys.start();
        }

        // Door fully open → fly right through the doorway → start scene transition
        if (gateScene.isOpen() && player->getX() > 640 && ch2FadeTimer <= 0) {
            beginCh2Transition();
        }
    }

    // ======== CH2 FLOW: CORRIDOR (silent flight, then the sphere appears) ========
    void updateCh2Corridor() {
        // Wait for the corridor dialogue to end, then a short beat
        if (!dialogueSys.isActive()) {
            ch2PhaseTimer++;
        }
        if (ch2PhaseTimer >= 150 && !sphereBossActive) {
            sphereBoss.init(sideBg, player);
            sphereBossActive = true;
            sphereBoss.startEnteringAt(sideBg->getScrollX());  // appears ahead of current scroll
            audio.sndSphereAppear();
            enterCh2Flow(C2_SPHERE);
            ch2PhaseTimer = 0;
        }
    }

    // ======== CH2 FLOW: SPHERE (blue sphere boss: enter → activate → fight → shatter) ========
    void updateCh2Sphere() {
        if (sphereBossActive) {
            if (sphereBoss.getState() == Ch2SphereBoss::ENTERING)
                sphereBoss.syncScreenPos(sideBg->getScrollX());
            // First sighting dialogue
            if (!dSphereIntroQueued && sphereBoss.getState() == Ch2SphereBoss::ENTERING
                && !dialogueSys.isActive()) {
                dSphereIntroQueued = true;
                dialogueSys.queueDialogue("Bryssa", "Martha... what is THAT?");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Massive object ahead! Slowing down!");
                dialogueSys.queueDialogue("Martha", "Brace yourselves.");
                dialogueSys.start();
            }
            sphereBoss.update(&audio);
            double ts = sphereBoss.getBgTargetSpeed();
            if (ts >= 0 && sideBg) sideBg->setSpeed(ts);
        }
        // Activation dialogue (may arrive while intro dialogue still plays)
        if (sphereBossActive && !dSphereActQueued
            && (sphereBoss.getState() == Ch2SphereBoss::ACTIVATING || sphereBoss.getState() == Ch2SphereBoss::FIGHT)
            && !dialogueSys.isActive()) {
            dSphereActQueued = true;
            dialogueSys.queueDialogue("Ally (ai copilot)", "Its surface is shifting. Blue to orange!");
            dialogueSys.queueDialogue("Martha", "Orange means vulnerable. Open fire!");
            dialogueSys.start();
        }
        // Bullets vs sphere (only in FIGHT)
        if (sphereBossActive && sphereBoss.getState() == Ch2SphereBoss::FIGHT) {
            for (auto& b : bulletMgr.all()) {
                if (!b.active || !b.canDamage) continue;
                double dx = b.x - sphereBoss.getCx();
                double dy = b.y - sphereBoss.getCy();
                if (dx*dx + dy*dy < sphereBoss.getRadius() * sphereBoss.getRadius()) {
                    b.active = false;
                    int dropped = sphereBoss.hitDiamonds(3);
                    if (dropped > 0) {
                        particleMgr.spawnExplosion(b.x, b.y, 2 + dropped);
                        audio.sndSphereCrystalHit();
                    }
                }
            }
        }
        // Shatter sequence finished → chase begins (auto-spawn wave 1)
        if (sphereBossActive && sphereBoss.getState() == Ch2SphereBoss::DONE) {
            audio.sndShardSwarm();
            if (autoSpawnPhase == 0) {
                autoSpawnPhase = 1; autoSpawnQueued = 3; autoSpawnTimer = 0;
                autoSpawnScoreBase = score;  // record baseline for kill counting
                autoSpawnAliveLast = 0; autoSpawnKillsLast = 0;
            }
            enterCh2Flow(C2_CHASE);
            floatingTextMgr.spawn((float)CENTER_X + 1, 154.0f, "SHARDS INBOUND", 0, 0, 0);
            floatingTextMgr.spawn((float)CENTER_X, 153.0f, "SHARDS INBOUND", 255, 100, 70);
            if (!dChaseQueued) {
                dChaseQueued = true;
                dialogueSys.queueDialogue("Ally (ai copilot)", "The shards — they're coming back around! Incoming!");
                dialogueSys.start();
            }
        }
    }

    // ======== CH2 FLOW: CHASE (auto-spawn waves → danmaku → pulse orb → lab) ========
    void updateCh2Chase(const Uint8* keys) {
        // ==== Auto-spawn wave system ====
        // Spawn pump: processes any queued aliens (initial waves + escape replacements + reinforcements)
        if (autoSpawnQueued > 0) {
            if (autoSpawnTimer > 0) autoSpawnTimer--;
            if (autoSpawnTimer <= 0) {
                if (autoSpawnPhase == 1) {
                    ch2AlienMgr.forceSpawnFromShards();
                    audio.sndShardLaunch();
                } else {
                    ch2AlienMgr.forceSpawn();
                    audio.sndAlienWarp();
                }
                autoSpawnQueued--;
                autoSpawnTimer = 12; // 0.2s = 12 frames
            }
            // Auto-transition for waves 1,2 when initial batch fully spawned
            if (autoSpawnQueued <= 0 && (autoSpawnPhase == 1 || autoSpawnPhase == 3))
                autoSpawnPhase++;
        }
        // Unified escape detection (fight phases 2,4,5): alive delta not from kills = escaped
        if (autoSpawnPhase == 2 || autoSpawnPhase == 4 || autoSpawnPhase == 5) {
            if (autoSpawnQueued <= 0) {
                int alive = ch2AlienMgr.countLiving();
                int kills = score - autoSpawnScoreBase;
                int aliveLost = autoSpawnAliveLast - alive;
                int killsGained = kills - autoSpawnKillsLast;
                int escaped = aliveLost - killsGained;
                if (escaped > 0) { autoSpawnQueued += escaped; autoSpawnTimer = 12; }
                autoSpawnAliveLast = alive + autoSpawnQueued;
                autoSpawnKillsLast = kills;
            }
        }
        // Wave1→Wave2 transition: field empty + score ≥ 3
        if (autoSpawnPhase == 2 && autoSpawnQueued <= 0) {
            if (ch2AlienMgr.countLiving() == 0 && (score - autoSpawnScoreBase) >= 3) {
                autoSpawnPhase = 3; autoSpawnQueued = 5; autoSpawnTimer = 12;
            }
        }
        // Wave2→Wave3 transition: field empty + score ≥ 8
        if (autoSpawnPhase == 4 && autoSpawnQueued <= 0) {
            if (ch2AlienMgr.countLiving() == 0 && (score - autoSpawnScoreBase) >= 8) {
                autoSpawnPhase = 5; autoSpawnQueued = 5; autoSpawnTimer = 12;
                autoSpawnWave3Reinf = 0;
            }
        }
        // Wave 3: reinforcement + danmaku gate (phase 5)
        if (autoSpawnPhase == 5 && autoSpawnQueued <= 0) {
            int alive = ch2AlienMgr.countLiving();
            int kills = score - autoSpawnScoreBase - 8;  // kills within wave3 only
            // Reinforcement: every 3 wave3 kills, spawn 3 more (up to 4 rounds)
            while (autoSpawnWave3Reinf < 4 && kills >= 3 * (autoSpawnWave3Reinf + 1)) {
                autoSpawnQueued += 3; autoSpawnWave3Reinf++;
            }
            // Danmaku gate: 4 reinf rounds done + field clear + no pending spawns
            if (autoSpawnWave3Reinf >= 4 && alive == 0 && autoSpawnQueued <= 0) {
                dmMgr.spawnEnemy();
                audio.sndAlienWarp();
                autoSpawnPhase = 6;
            }
        }

        // ==== Shift input (orb absorption uses it; release handled in common) ====
        bool shiftNow = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];

        // Skill orb: spawn on first danmaku defeat (after defeat animation ends)
        if (!pulseOrbDropped && !pulseSystem.unlocked) {
            for (const auto& de : dmMgr.getEnemies()) {
                if (de.defeated && de.defeatTimer == 1) { // last frame of defeat animation
                    skillOrb.spawn(de.x, de.y);
                    pulseOrbDropped = true;
                    audio.sndTripleOn();
                    break;
                }
            }
        }
        // Orb drop dialogue
        if (pulseOrbDropped && !dOrbQueued && !dialogueSys.isActive()) {
            dOrbQueued = true;
            dialogueSys.queueDialogue("Ally (ai copilot)", "That one dropped something! Break the shell, grab the core!");
            dialogueSys.start();
        }

        // Skill orb: update + bullet collision (shield break after 18 hits)
        if (skillOrb.isActive()) {
            skillOrb.update();
            if (skillOrb.state == Ch2SkillOrb::FLOATING) {
                for (auto& b : bulletMgr.all()) {
                    if (!b.active || !b.canDamage) continue;
                    double dx = b.x - skillOrb.x, dy = b.y - skillOrb.y;
                    double hitR = skillOrb.radius + 5.0;
                    if (dx*dx + dy*dy < hitR*hitR) {
                        b.active = false; b.canDamage = false;
                        skillOrb.registerHit(particleMgr, audio);
                        break; // one hit per frame
                    }
                }
            }
            // Orb absorption: hold Shift near core for 5 sec → fill energy bar
            // Release Shift during absorption → energy rapidly drains to 0 before retry
            if (skillOrb.isCore() && !skillOrb.pulseUnlocked()) {
                double dx = skillOrb.x - player->getX();
                double dy = skillOrb.y - player->getY();
                bool nearPlayer = (dx*dx + dy*dy < 200.0*200.0);
                // Drain energy to 0 if player released Shift or moved away
                if (skillOrb.state == Ch2SkillOrb::ABSORBING && (!shiftNow || !nearPlayer) && !pulseSystem.isDraining()) {
                    skillOrb.stopAbsorb();
                    pulseSystem.startDrain();
                }
                // Start absorption: must be CORE, holding Shift, near player, energy at 0
                if (skillOrb.state == Ch2SkillOrb::CORE && shiftNow && nearPlayer && pulseSystem.canAbsorb()) {
                    skillOrb.startAbsorb();
                    audio.sndAbsorbCharge();
                }
                // Continuing absorption: each frame tick timer + fill energy
                if (skillOrb.state == Ch2SkillOrb::ABSORBING && shiftNow && nearPlayer) {
                    skillOrb.tickAbsorb();
                    if (skillOrb.absorbTimer % 10 == 0) pulseSystem.addAbsorbEnergy();
                    if (skillOrb.absorbTimer % 30 == 0) audio.sndAbsorbCharge();
                    for (int i = 0; i < 5; ++i) {
                        double sx = skillOrb.x + (rand()%14-7);
                        double sy = skillOrb.y + (rand()%14-7);
                        double vx = (player->getX() - sx) * 0.05 + (rand()%40-20)/15.0;
                        double vy = (player->getY() - sy) * 0.05 + (rand()%40-20)/15.0;
                        particleMgr.spawnWhiteParticle(sx, sy, vx, vy, 18 + rand() % 25);
                    }
                    if (skillOrb.pulseUnlocked()) {
                        pulseSystem.unlocked = true;
                        pulseSystem.energy = Ch2PulseSystem::MAX_ENERGY; // snap to full
                        autoSpawnQueued += 10;
                        audio.sndTripleOn();
                    }
                }
                // Energy drain: -3 per frame until 0
                if (pulseSystem.isDraining()) {
                    pulseSystem.drainTick();
                }
            }
        }

        // Pulse unlock tutorial: wait until any current comms line finishes, then
        // freeze the chase and show the skill card. dPulseQueued is already saved,
        // so this tutorial is naturally shown once per campaign save.
        if (pulseSystem.unlocked && !dPulseQueued && !dialogueSys.isActive()) {
            dPulseQueued = true;
            pulseTutorialActive = true;
            pulseTutorialEnterWas = true;   // require a fresh ENTER/ESC press after popup opens
            audio.stopVoice();
        }

        // ==== Transition to the central lab ====
        // Pulse unlocked + waves done + field clear → fly into the research center
        bool danmakuGone = true;
        for (const auto& de : dmMgr.getEnemies())
            if (de.active || de.defeated) { danmakuGone = false; break; }
        if (pulseSystem.unlocked && autoSpawnPhase == 6
            && autoSpawnQueued == 0 && ch2AlienMgr.countLiving() == 0 && danmakuGone
            && !dialogueSys.isActive()) {
            ch2PhaseTimer++;
            if (ch2PhaseTimer >= 120 && ch2FadeTimer <= 0) {
                ch2PhaseTimer = 0;
                enterCh2Flow(C2_AIRLOCK);   // 廊桥尽头的室内门禁
            }
        } else {
            ch2PhaseTimer = 0;
        }
    }

    // ======== CH2 FLOW: AIRLOCK (indoor security door at the corridor's end) ========
    // 扫描 → 锁定 → 开门；开门后玩家自己飞过舱门，再进入研究室转场。
    // 计时/进度全部由已入档的 ch2PhaseTimer 推导，不新增存档字段。
    void updateCh2Airlock() {
        if (ch2PhaseTimer == 0) {
            sideBg->setSpeed(0);       // 廊桥停在舱壁前
            autoSpawnPhase = 0;        // 关掉隐形能量墙，允许飞向舱门
            ch2AlienMgr.clearBullets();
            dmMgr.clearBullets();
        }
        int prev = ch2PhaseTimer;
        ch2PhaseTimer++;
        if (prev < Ch2AirlockScene::BOOT_END && ch2PhaseTimer >= Ch2AirlockScene::BOOT_END)
            audio.sndTripleCountdown();
        if (prev < Ch2AirlockScene::LOCK_AT && ch2PhaseTimer >= Ch2AirlockScene::LOCK_AT)
            audio.sndTripleOn();
        if (prev < Ch2AirlockScene::VERIFY_AT && ch2PhaseTimer >= Ch2AirlockScene::VERIFY_AT)
            audio.sndTripleOn();
        if (prev < Ch2AirlockScene::OPEN_START && ch2PhaseTimer >= Ch2AirlockScene::OPEN_START)
            audio.sndShockwave();

        if (Ch2AirlockScene::canPass(ch2PhaseTimer) &&
            player->getX() > 720 && ch2FadeTimer <= 0) {
            beginCh2Transition();
        }
    }

    // ======== CH2 FLOW: LAB (NightElf prototype → plane upgrade) ========
    void updateCh2Lab() {
        if (!ch2LabInitDone) {
            ch2LabInitDone = true;
            labUpgradeState = 0; labUpgradeTimer = 0;
            autoSpawnPhase = 0;              // energy wall off inside the lab
            if (sideBg) sideBg->setSpeed(0); // corridor comes to a stop
            labScene.reset();
            if (!dLabQueued) {
                dLabQueued = true;
                dialogueSys.queueDialogue("Bryssa", "Look! The center of the lab...");
                dialogueSys.queueDialogue("Martha", "A fighter. A real one.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Prototype identified: NightElf. Touch it to transfer control.");
                dialogueSys.start();
            }
        }

        // Park the NightElf prototype on its pedestal (until the player takes it)
        if (labUpgradeState == 0) {
            nightElf.setX(Ch2LabScene::PARK_X);
            nightElf.setY(Ch2LabScene::PARK_Y);
        }

        if (labUpgradeState == 0) {
            // Player flies to touch the prototype
            double dx = player->getX() - Ch2LabScene::PARK_X;
            double dy = player->getY() - Ch2LabScene::PARK_Y;
            if (dx*dx + dy*dy < 80.0 * 80.0) {
                labUpgradeState = 1;
                labUpgradeTimer = 0;
                dialogueSys.reset();
                audio.stopVoice();
                audio.setUpgradeMusic(true);
                audio.sndTransitionSwell();
                audio.sndUpgradeStart();
            }
        } else if (labUpgradeState == 1) {
            // 升级演出：金色粒子向基座汇聚 → 强闪光换机 → 金色能量环收束。
            // 计时全部由已存档的 labUpgradeTimer 推导；音乐在整段演出期间持续。
            labUpgradeTimer++;
            audio.setUpgradeMusic(true);
            int t = labUpgradeTimer;
            if (t < NIGHTELF_UPGRADE_SWAP_FRAME) {
                if (t % 24 == 0) audio.sndUpgradeCharge();
                if (t % 3 == 0) {
                    for (int i = 0; i < 2; ++i) {
                        double angle = t * 0.31 + i * M_PI;
                        double dist = 140.0 - (t % 90) * 0.55 + i * 24.0;
                        double sx = Ch2LabScene::PARK_X + std::cos(angle) * dist;
                        double sy = Ch2LabScene::PARK_Y + std::sin(angle) * dist * 0.62;
                        particleMgr.spawnGoldParticle(sx, sy,
                            (Ch2LabScene::PARK_X - sx) * 0.055,
                            (Ch2LabScene::PARK_Y - sy) * 0.055,
                            18 + rand() % 14);
                        if (i == 0)
                            particleMgr.spawnWhiteParticle(sx + 3, sy - 2,
                                (Ch2LabScene::PARK_X - sx) * 0.050,
                                (Ch2LabScene::PARK_Y - sy) * 0.050,
                                12 + rand() % 10);
                    }
                }
            }
            if (t == NIGHTELF_UPGRADE_SWAP_FRAME) {
                // 全屏金光最亮的一帧完成换机，避免旧机体直接消失的突兀感。
                int tx = player->getX(), ty = player->getY();
                player = &nightElf;
                nightElf.setX(tx); nightElf.setY(ty);
                nightElf.setTripleFire(false);
                nightElfEnergy.reset();
                tripleBeepCounter = 0;
                ch2PlayerHP = NIGHTELF_MAX_HP;   // NightElf 初始血量：5
                audio.sndUpgradeBurst();
                floatingTextMgr.spawn((float)tx + 1, (float)(ty - 25), "NIGHTELF ONLINE", 0, 0, 0);
                floatingTextMgr.spawn((float)tx, (float)(ty - 26), "NIGHTELF ONLINE", 255, 226, 120);
                for (int i = 0; i < 48; ++i) {
                    double angle = i * 2.0 * M_PI / 48.0 + 0.17;
                    double speed = 2.2 + (i % 7) * 0.55;
                    particleMgr.spawnGoldParticle(
                        tx + std::cos(angle) * 12.0,
                        ty + std::sin(angle) * 8.0,
                        std::cos(angle) * speed,
                        std::sin(angle) * speed,
                        28 + i % 24);
                }
                if (!dUpgradeQueued) dUpgradeQueued = true;
            }
            if (t >= NIGHTELF_UPGRADE_SEQUENCE_END) {
                // 音乐与爆闪结束后再弹出“新机体说明卡”，让收获感有明确落点。
                labUpgradeState = 2;
                labUpgradeTimer = 0;
                audio.setUpgradeMusic(false);
                audio.sndUpgradeComplete();
                nightElfInfoPopupActive = true;
                nightElfInfoPopupEnterWas = true;
                dialogueSys.reset();
                audio.stopVoice();
            }
        } else {
            // Upgrade done → Aggregatrix blocks the exit
            labUpgradeTimer++;
            if (!dBossWarnQueued && !dialogueSys.isActive()) {
                dBossWarnQueued = true;
                dialogueSys.queueDialogue("Bryssa", "I'm taking the trainer. I'll fly your wing.");
                dialogueSys.queueDialogue("Martha", "Stay wide. Paint the target, don't try to kill it.");
                dialogueSys.queueDialogue("Bryssa", "Wisp says the old gun still works. That's enough.");
                dialogueSys.queueDialogue("Ally (ai copilot)", "Massive energy signature! It's blocking the exit!");
                dialogueSys.queueDialogue("Martha", "Then we go through it.");
                dialogueSys.start();
                audio.sndBossEntrance();
                wingman.start(player->getX(), player->getY());
                aggregatrixBoss.startEntering();
                autoSpawnPhase = 6;   // energy wall back on
                ch2AlienMgr.clearAll();   // 关底 Boss 战不再刷新普通棱形敌人
                dmMgr.clearAll();
                enterCh2Flow(C2_BOSS);
            }
        }
    }

    // 右侧能量墙位置：C2_BOSS 收缩到 470，给 Boss 大盾留出战斗空间；其它段落 642。
    int ch2EnergyWallX() const { return (ch2Flow == C2_BOSS) ? 470 : 642; }

    // ======== CH2 FLOW: BOSS (AGGREGATRIX fight) ========
    void updateCh2Boss() {
        aggregatrixBoss.update(*player, ch2PlayerHP, ch2GameOver, particleMgr, audio, floatingTextMgr);
        // 僚机：每 5 秒锁定一次核心并发射 0.5 秒激光（纯演出，不造成伤害）
        if (wingman.isActive())
            wingman.update(*player, Ch2AggregatrixBoss::CORE_CX, Ch2AggregatrixBoss::CORE_CY,
                           audio, particleMgr, dialogueSys);
        if (ch2GameOver) gameOver = true;

        Ch2AggregatrixBoss::State bs = aggregatrixBoss.getState();

        // Player bullets vs boss bullets
        for (auto& b : bulletMgr.all()) {
            if (!b.active || !b.canDamage) continue;
            for (auto& eb : aggregatrixBoss.bullets) {
                if (!eb.active) continue;
                if (std::abs(b.x - eb.x) < 10 && std::abs(b.y - eb.y) < 10) {
                    b.active = false; b.canDamage = false; eb.hp--;
                    if (eb.hp <= 0) {
                        eb.active = false;
                        particleMgr.spawnExplosion(eb.x, eb.y, 4);
                        audio.sndCrystalCrush();
                        playerHitCount += 1;   // destroying an enemy bullet grants 1 energy
                    }
                    break;
                }
            }
        }

        // Player bullets vs boss body（大六边形盾面 + 核心）
        if (bs == Ch2AggregatrixBoss::PHASE1 || bs == Ch2AggregatrixBoss::PHASE2) {
            for (auto& b : bulletMgr.all()) {
                if (!b.active || !b.canDamage) continue;
                if (!aggregatrixBoss.hitsMainBody(b.x, b.y)) continue;
                b.active = false; b.canDamage = false;
                aggregatrixBoss.takeDamage(1, &audio);
                playerHitCount += 2;
                audio.sndBossHit();
                particleMgr.spawnExplosion(b.x, b.y, 4);
            }
        }

        // Pulse vs boss bullets + boss body
        pulseSystem.collideWithBullets(aggregatrixBoss.bullets, particleMgr);
        for (auto& w : pulseSystem.waves) {
            if (!w.active) continue;
            if (aggregatrixBoss.lastHitByPulse == w.id) continue;
            if (bs != Ch2AggregatrixBoss::PHASE1 && bs != Ch2AggregatrixBoss::PHASE2) continue;
            double dx = aggregatrixBoss.getX() - w.x, dy = aggregatrixBoss.getY() - w.y;
            if (dx*dx + dy*dy < (w.radius + aggregatrixBoss.getRadius()) * (w.radius + aggregatrixBoss.getRadius())) {
                aggregatrixBoss.lastHitByPulse = w.id;
                aggregatrixBoss.takeDamage(1, &audio);
                playerHitCount += 2;
                particleMgr.spawnExplosion(aggregatrixBoss.getX(), aggregatrixBoss.getY(), 4);
                audio.sndShockwaveHit();
            }
        }

        // 半血分裂台词
        if ((bs == Ch2AggregatrixBoss::SPLIT || bs == Ch2AggregatrixBoss::PHASE2) &&
            !dBossEnrageQueued && !dialogueSys.isActive()) {
            dBossEnrageQueued = true;
            dialogueSys.queueDialogue("Ally (ai copilot)", "It's splitting apart! Four signatures!");
            dialogueSys.queueDialogue("Martha", "Then I only have to dodge four of them.");
            dialogueSys.start();
        }

        // Boss core implosion flash → 立即进入章节结尾过场（保留完整白闪衔接，
        // 不再等死亡演出末尾的压暗，避免"亮 → 黑 → 另一间房"的硬切）。
        bool bossHandoff = (aggregatrixBoss.getState() == Ch2AggregatrixBoss::DYING &&
                            aggregatrixBoss.deathTimer >= 140);
        if (!ch2EndingStarted && (aggregatrixBoss.isDefeated() || bossHandoff)) {
            ch2EndingStarted = true;
            aggregatrixBoss.defeated = true;   // 剩余死亡演出交给过场开场
            dialogueSys.reset();
            audio.stopVoice();
            audio.setUpgradeMusic(false);
            double trainerX = wingman.getX(), trainerY = wingman.getY();
            wingman.stop();
            endingCutscene.begin(trainerX, trainerY, player->getX(), player->getY());
            enterCh2Flow(C2_ENDING);
            ch2AlienMgr.clearAll();
            dmMgr.clearAll();
            aggregatrixBoss.clearBullets();
            if (sideBg) sideBg->setSpeed(0);
        }
    }

    // ======== CH2 FLOW: ENDING (cinematic cutscene) ========
    void updateCh2Ending() {
        // 这里留一个独立入口给 TEST/QA 直接推进过场；正常流程用 updateGameplay
        // 里的内联分支，不会调用本函数。过场结束后直接进入结算。
        if (endingCutscene.isFinished() && !ch2EpilogueStarted) {
            ch2EpilogueStarted = true;
            endingCutscene.applyFinalPlayerPosition(*player);
            enterCh2Flow(C2_ENDED);
        }
    }

    // ======== MISSION COMPLETE MENU（Ch2/Ch3/Ch4 共用的结算菜单）========
    // 第一章（Ch1）沿用旧 defeat 演出，不走这里。
    void updateMissionCompleteMenu(const Uint8* keys) {
        if (!missionComplete) {
            missionComplete = true;
            defeatFadeTimer = 0;
            mcMenuSelection = 0;
            mcUpWas = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
            mcDownWas = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
            mcEnterWas = keys[SDL_SCANCODE_RETURN];
            if (isNormalPlay) {
                int cur = chapterMgr.getCurrentIndex();
                // Ch5 仍是占位章节：第四章通关后不自动解锁它（留给后续开发）。
                if (cur < 3 && !chapterMgr.isUnlocked(cur + 1))
                    chapterMgr.unlockChapter(cur + 1);
            }
        }
        defeatFadeTimer++;

        // Mission complete menu: NEXT CHAPTER / BACK TO MAIN MENU
        // 边沿检测用成员变量：读档/旁白结束瞬间按住的键不会误触发确认。
        bool upNow = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
        bool downNow = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
        bool enterNow = keys[SDL_SCANCODE_RETURN];
        if (upNow && !mcUpWas && mcMenuSelection > 0) mcMenuSelection--;
        if (downNow && !mcDownWas && mcMenuSelection < 1) mcMenuSelection++;
        if (enterNow && !mcEnterWas) {
            if (mcMenuSelection == 0) {
                int cur = chapterMgr.getCurrentIndex();
                if (cur < 3) {
                    chapterMgr.selectChapter(cur + 1);
                    resetGame();
                    atStartScreen = false;
                    isNormalPlay = true;
                    alienMgr.applyChapterConfig(chapterMgr.getConfig());
                    bulletMgr.updateParams(0);
                    shockwaveMgr.updateParams(0);
                    startChapterNarration();
                    pendingAutoSave = true;      // 新章节起点写入 AUTO 槽
                } else {
                    resetGame(); atStartScreen = true;
                }
            } else {
                resetGame(); atStartScreen = true;
            }
        }
        mcUpWas = upNow; mcDownWas = downNow; mcEnterWas = enterNow;
    }

    // ======== CH2 FLOW: ENDED（纯画面过场结束 → MISSION COMPLETE 菜单）========
    void updateCh2Ended(const Uint8* keys) {
        if (inNarration) return;   // 通用防护：Ch2 已无独立旁白；保留以防外部状态
        updateMissionCompleteMenu(keys);
    }

    // ======== CHAPTER 3 / 4：模块驱动章节（Game 只做调度/存档/旁白）========
    void updateCh3Gameplay(const Uint8* keys) {
        if (ch3EpilogueStarted) {
            // 收束旁白已播完：进入结算菜单（第三、四章共用）
            updateMissionCompleteMenu(keys);
            updateDialogueCommon();
            return;
        }
        ch3Scene.update(keys, audio, particleMgr, dialogueSys, floatingTextMgr);
        updateDialogueCommon();
        floatingTextMgr.update();
        particleMgr.update();
        particleMgr.removeInactive();
        if (ch3Scene.consumeAutoSaveRequest()) pendingAutoSave = true;
        if (ch3Scene.isFinished()) {
            ch3EpilogueStarted = true;
            startCh3Epilogue();
        }
    }

    void updateCh4Gameplay(const Uint8* keys) {
        if (ch4EpilogueStarted) {
            updateMissionCompleteMenu(keys);
            updateDialogueCommon();
            return;
        }
        ch4Scene.update(keys, audio, particleMgr, dialogueSys, floatingTextMgr);
        updateDialogueCommon();
        floatingTextMgr.update();
        particleMgr.update();
        particleMgr.removeInactive();
        if (ch4Scene.consumeAutoSaveRequest()) pendingAutoSave = true;
        if (ch4Scene.isFinished()) {
            ch4EpilogueStarted = true;
            startCh4Epilogue();
        }
    }

    void drawCh3GameplayFrame() {
        SDL_Renderer* r = renderer.get();
        renderer.setColor(0, 0, 0);
        renderer.clear();
        ch3Scene.draw(r, font);
        if (!suppressWorldFloats()) drawFloatingTexts();
        dialogueSys.draw(r, font);
    }

    void drawCh4GameplayFrame() {
        SDL_Renderer* r = renderer.get();
        renderer.setColor(0, 0, 0);
        renderer.clear();
        ch4Scene.draw(r, font);
        if (!suppressWorldFloats()) drawFloatingTexts();
        dialogueSys.draw(r, font);
    }

    // 第三章收束旁白（镜之布莱萨消散 → 镜面碎裂 → 白线里的 Martha）
    // 注意：与 Ch4 开场「The comms array came home. / Bryssa did not.」对齐 ——
    // 镜中的手确实伸到了她面前，但镜面在最后一刻合拢；她没有被带回家。
    void startCh3Epilogue() {
        dialogueSys.reset(); audio.stopVoice();
        narration.reset();
        lastNarrationPage = -1;
        narration.queue("The glass palace came apart\nin a storm of mirrors.");
        narration.queue("At the center of the white line,\na hand reached through.");
        narration.queue("Martha's voice:\n\"I've got you. Hold on.\"");
        narration.queue("Bryssa reached for the hand.\nThe mirror closed around her.");
        narration.queue("The signal had led Martha to her.\nIt was not enough.");
        narration.start();
        inNarration = true;
    }

    // 第四章收束旁白（巢穴崩塌 → 带着布丽莎返航）
    void startCh4Epilogue() {
        dialogueSys.reset(); audio.stopVoice();
        narration.reset();
        lastNarrationPage = -1;
        narration.queue("The Nest burned behind them.");
        narration.queue("Bryssa was alive. Barely.");
        narration.queue("The long-range array had done its job.");
        narration.queue("But the Proliferatrix was still out there,\nand her swarm kept growing.");
        narration.queue("Huntress would fly again.");
        narration.start();
        inNarration = true;
    }

    // ======== CH2 EPILOGUE ========
    // v1.2.31.2 起，第二章结尾不再有独立旁白：过场纯画面结束 → MISSION COMPLETE；
    // 原 5 页解释（井种闭合 / 阵列完好 / 独自归航 / 银铃沉默 / 任务完成）已并入
    // startChapterNarration() 的 case 2（第三章开场旁白），与第三章起点连成一段。
    // 注：成员 ch2EpilogueStarted 保留原名作为"过场已交接"的一次性标记（存档兼容）。

    void updateBossDefeat(const Uint8* keys) {
        bossDefeatTimer++;
        particleMgr.update();
        floatingTextMgr.update();

        if (bossDefeatTimer < 300) {
            if (bossDefeatTimer % 6 == 0)
                particleMgr.spawnExplosion(boss.getX() + (rand()%90-45), boss.getY() + (rand()%55-27), 10);
            if (bossDefeatTimer % 20 == 0)
                particleMgr.spawnExplosion(boss.getX() + (rand()%120-60), boss.getY() + (rand()%70-35), 20);
        }
        if (bossDefeatTimer == 300) {
            particleMgr.spawnExplosion(boss.getX(), boss.getY(), 120);
            audio.sndExplosionBig();
            boss.setActive(false);
            defeatAlienTimer = 0;
        }

        if (bossDefeatTimer > 300) {
            defeatAlienTimer++;
            if (defeatAlienTimer >= 60) {
                defeatAlienTimer = 0;
                for (auto& a : alienMgr.all()) {
                    if (a.active) {
                        double ax = perspLeft(a.y) + a.t * perspWidth(a.y);
                        particleMgr.spawnExplosion(ax, a.y, 22);
                        audio.sndExplosionBig();
                        a.active = false;
                        break;
                    }
                }
            }
        }

        bool anyAlien = false;
        for (const auto& a : alienMgr.all()) if (a.active) anyAlien = true;
        if (!anyAlien && bossDefeatTimer > 300 && !missionCompleteShown) {
            defeatMCDelay++;
            if (defeatMCDelay >= 60) {
                missionCompleteShown = true;
                floatingTextMgr.spawn((float)player->getX(), (float)(player->getY() - 30),
                                      "MISSION COMPLETE!", 255, 255, 50);
            }
        }

        if (missionCompleteShown) {
            defeatReturnTimer++;
            if (defeatReturnTimer >= 120 && defeatReturnTimer < 200) {
                double t = (defeatReturnTimer - 120) / 80.0;
                double eased = t * t * (3.0 - 2.0 * t);
                int px = player->getX() + (int)((CENTER_X - player->getX()) * eased * 0.25);
                player->setX(px);
                if (std::abs(player->getX() - CENTER_X) < 2) player->setX(CENTER_X);
            }
            if (defeatReturnTimer == 200) {
                player->setRollTarget(0); player->setRollAngle(0);
            }
            if (defeatReturnTimer >= 200) {
                player->setY(player->getY() - 7);
            }
            if (player->getY() < -50) {
                defeatFWTimer++;
                if (defeatFWTimer % 8 == 0) {
                    particleMgr.spawnFireworks(CENTER_X, WIN_HEIGHT);
                }
                if (defeatFWTimer >= 120) {
                    missionComplete = true;
                    defeatFadeTimer++;
                    if (isNormalPlay && defeatFWTimer == 120) {
                        int cur = chapterMgr.getCurrentIndex();
                        if (cur < 4 && !chapterMgr.isUnlocked(cur + 1))
                            chapterMgr.unlockChapter(cur + 1);
                    }
                }
            }
        }

        if (missionComplete) {
            bool upNow = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
            bool downNow = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
            bool enterNow = keys[SDL_SCANCODE_RETURN];
            static bool upWasM = false, downWasM = false, enterWasM = false;
            if (upNow && !upWasM && mcMenuSelection > 0) mcMenuSelection--;
            if (downNow && !downWasM && mcMenuSelection < 1) mcMenuSelection++;
            if (enterNow && !enterWasM) {
                if (mcMenuSelection == 0) {
                    int cur = chapterMgr.getCurrentIndex();
                    if (cur < 4) {
                        chapterMgr.selectChapter(cur + 1);
                        resetGame();
                        atStartScreen = false;
                        isNormalPlay = true;
                        alienMgr.applyChapterConfig(chapterMgr.getConfig());
                        bulletMgr.updateParams(0);
                        shockwaveMgr.updateParams(0);
                        startChapterNarration();
                        pendingAutoSave = true;      // 新章节起点写入 AUTO 槽
                    } else {
                        resetGame(); atStartScreen = true;
                    }
                } else {
                    resetGame(); atStartScreen = true;
                }
            }
            upWasM = upNow; downWasM = downNow; enterWasM = enterNow;
        }

        particleMgr.removeInactive();
        shockwaveMgr.removeInactive();
    }

    // ======== PULSE TUTORIAL / ORB HINT ========
    void updatePulseTutorial(const Uint8* keys, bool escPressed) {
        bool confirmNow = keys[SDL_SCANCODE_RETURN] || escPressed;
        if (confirmNow && !pulseTutorialEnterWas) {
            pulseTutorialActive = false;
            audio.sndMenuConfirm();
        }
        pulseTutorialEnterWas = confirmNow;
    }

    void updateNightElfInfoPopup(const Uint8* keys, bool escPressed) {
        bool confirmNow = keys[SDL_SCANCODE_RETURN] || escPressed;
        if (confirmNow && !nightElfInfoPopupEnterWas) {
            nightElfInfoPopupActive = false;
            audio.sndMenuConfirm();
        }
        nightElfInfoPopupEnterWas = confirmNow;
    }

    // NightElf 换机的单次金色爆闪：光柱、放射光、轨道火花、爆闪与中央标题。
    // 全部由已存档的 labUpgradeTimer 推导，不新增存档字段，读档后演出相位一致。
    void drawNightElfUpgradeFx() {
        if (labUpgradeState != 1) return;
        SDL_Renderer* r = renderer.get();
        ArtFX::BlendGuard guard(r);
        const int cx = Ch2LabScene::PARK_X;
        const int cy = Ch2LabScene::PARK_Y;
        const int t = labUpgradeTimer;
        const int SWAP = NIGHTELF_UPGRADE_SWAP_FRAME;
        const int END = NIGHTELF_UPGRADE_SEQUENCE_END;
        double charge = ArtFX::clamp01((double)t / (double)SWAP);
        double settle = (t <= SWAP) ? 0.0 : ArtFX::clamp01((double)(t - SWAP) / (double)(END - SWAP));

        auto fillRect = [r](int x, int y, int w, int h, int cr, int cg, int cb, int a) {
            if (a <= 0 || w <= 0 || h <= 0) return;
            SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, (Uint8)ArtFX::clampI(a, 0, 255));
            SDL_Rect rr = {x, y, w, h};
            SDL_RenderFillRect(r, &rr);
        };
        auto ring = [r](int ccx, int ccy, double radius, double squash, int alpha) {
            if (radius < 2.0 || alpha <= 0) return;
            int prevX = ccx + (int)radius;
            int prevY = ccy;
            for (int i = 1; i <= 32; ++i) {
                double a = 2.0 * M_PI * i / 32.0;
                int nx = ccx + (int)(std::cos(a) * radius);
                int ny = ccy + (int)(std::sin(a) * radius * squash);
                SDL_SetRenderDrawColor(r, 255, 220, 116, (Uint8)ArtFX::clampI(alpha, 0, 255));
                SDL_RenderDrawLine(r, prevX, prevY, nx, ny);
                prevX = nx; prevY = ny;
            }
        };

        // 1) 贯穿画面的金色能量柱：换机前收束增亮，换机后缓慢退去。
        int beamW = (t < SWAP) ? 10 + (int)(56.0 * charge) : 62 + (int)(10.0 * std::sin(t * 0.12));
        int beamA = (t < SWAP) ? 24 + (int)(76.0 * charge) : (int)(112.0 * (1.0 - settle * 0.72));
        for (int layer = 0; layer < 4; ++layer) {
            int w = beamW + layer * 22;
            fillRect(cx - w / 2, 0, w, WIN_HEIGHT,
                     255, 210 - layer * 18, 72 + layer * 6, beamA / (layer + 1));
        }

        // 2) 旋转放射金光：让“获得新装备”的登场更有主角感。
        double rayLen = (t < SWAP) ? 42.0 + 190.0 * charge : 92.0 + 92.0 * (1.0 - settle);
        int rayA = (t < SWAP) ? 46 + (int)(124.0 * charge) : (int)(188.0 * (1.0 - settle));
        for (int i = 0; i < 16; ++i) {
            double a = i * 2.0 * M_PI / 16.0 + t * 0.018 * ((i & 1) ? -1.0 : 1.0);
            double inner = 20.0 + (i % 3) * 5.0;
            double outer = rayLen * (0.72 + ArtFX::hash01(i * 31 + 7) * 0.42);
            int x0 = cx + (int)(std::cos(a) * inner);
            int y0 = cy + (int)(std::sin(a) * inner * 0.8);
            int x1 = cx + (int)(std::cos(a) * outer);
            int y1 = cy + (int)(std::sin(a) * outer * 0.8);
            ArtFX::glowLine(r, x0, y0, x1, y1, 255, 218, 104, rayA, 2);
        }

        // 3) 轨道金色火花：换机前向中心收缩，换机后从爆心向外飞散。
        for (int i = 0; i < 52; ++i) {
            double a = i * 2.0 * M_PI / 52.0 + t * 0.035;
            double orbitR;
            if (t < SWAP) orbitR = (112.0 + (i % 9) * 12.0) * (1.0 - 0.58 * charge);
            else orbitR = 46.0 + (i % 11) * 9.0 + (t - SWAP) * (1.25 + (i % 5) * 0.12);
            int sx = cx + (int)(std::cos(a) * orbitR);
            int sy = cy + (int)(std::sin(a) * orbitR * 0.68);
            int twinkle = 120 + (int)(110.0 * ArtFX::hash01(i * 97 + t / 3));
            int sz = (i % 7 == 0) ? 3 : 2;
            fillRect(sx - sz / 2, sy - sz / 2, sz, sz,
                     (i % 4 == 0) ? 255 : 255, (i % 4 == 0) ? 246 : 216,
                     (i % 4 == 0) ? 206 : 96, twinkle);
            if (i % 13 == 0)
                ArtFX::starGlint(r, sx, sy, 2, 255, 234, 168, twinkle);
        }

        // 4) 换机后的金色冲击环。
        if (t >= SWAP) {
            for (int k = 0; k < 4; ++k) {
                double radius = (double)(t - SWAP) * (4.2 + k * 0.9) + k * 20.0;
                int a = (int)((1.0 - settle) * (150 - k * 24));
                ring(cx, cy, radius, 0.64, a);
            }
        }

        // 5) 中央白色星芒：爆闪瞬间最亮，之后随收束淡出。
        int coreGlow = (t < SWAP) ? 5 + (int)(18.0 * charge) : 30 - (int)(20.0 * settle);
        ArtFX::starGlint(r, cx, cy, coreGlow, 255, 238, 180, (t < SWAP) ? 180 : 230);
        ArtFX::starGlint(r, cx, cy, coreGlow / 2 + 2, 255, 255, 255, 240);

        // 6) 换机完成标题：爆闪后浮出，和下一帧的信息弹窗形成连续叙事。
        if (t > SWAP + 7) {
            int textA = ArtFX::clampI((t - SWAP - 7) * 14, 0, 255);
            const char* title = "NIGHTELF ACQUIRED";
            int tw = (int)strlen(title) * 6 * 3;
            font.drawStringColor(r, title, CENTER_X - tw / 2 + 1, 95, 3, 15, 10, 2, textA / 3);
            font.drawStringColor(r, title, CENTER_X - tw / 2, 94, 3, 255, 230, 148, textA);
            const char* sub = "ARMOR +2   //   TRIPLE FIRE ONLINE";
            int sw = (int)strlen(sub) * 6 * 2;
            font.drawStringColor(r, sub, CENTER_X - sw / 2, 136, 2, 214, 246, 255, textA);
        }

        // 7) 全屏金色/白色爆闪：在换机帧达到峰值，遮住机体切换的硬切。
        double flash = 0.0;
        if (t >= SWAP - 18 && t <= SWAP + 26) {
            flash = (t <= SWAP) ? (double)(t - (SWAP - 18)) / 18.0
                                : 1.0 - (double)(t - SWAP) / 26.0;
        }
        if (t >= 104 && t <= 132) {
            double pre = std::sin((t - 104) * M_PI / 28.0);
            if (pre * 0.24 > flash) flash = pre * 0.24;
        }
        flash = ArtFX::clamp01(flash);
        if (flash > 0.0) {
            fillRect(0, 0, WIN_WIDTH, WIN_HEIGHT, 255, 211, 92, (int)(flash * 172.0));
            fillRect(0, 0, WIN_WIDTH, WIN_HEIGHT, 255, 250, 226, (int)(flash * flash * 128.0));
            int bandH = 4 + (int)(16.0 * flash);
            fillRect(0, cy - bandH / 2, WIN_WIDTH, bandH, 255, 255, 244, (int)(flash * 245.0));
        }
    }

    void drawNightElfInfoPopup() {
        SDL_Renderer* r = renderer.get();
        ArtFX::BlendGuard guard(r);
        UIRenderer::drawHalfTransparentOverlay(r, 198);

        const int px = 84, py = 112, pw = 632, ph = 374;
        // 新机体获得卡 = 奖励/焦点时刻：墨玻璃 + 琥珀细边；标题冰白、数值冰白、
        // 升级后的装甲值用琥珀强调（"已获得/可交互"的唯一暖色信号）。
        uistyle::panel(r, px, py, pw, ph, uistyle::AMBER, 248);
        ArtFX::bracket(r, px - 8, py - 8, pw + 16, ph + 16, 20,
                       uistyle::AMBER.r, uistyle::AMBER.g, uistyle::AMBER.b, 155);

        auto centerText = [&](const char* text, int y, int scale, int cr, int cg, int cb) {
            int w = (int)strlen(text) * 6 * scale;
            font.drawStringColor(r, text, CENTER_X - w / 2, y, scale, cr, cg, cb, 255);
        };
        auto row = [&](const char* label, const char* value, int y) {
            font.drawStringColor(r, label, px + 58, y, 2,
                                 uistyle::DIM.r, uistyle::DIM.g, uistyle::DIM.b, 245);
            font.drawStringColor(r, value, px + 270, y, 2,
                                 uistyle::TEXT_HI.r, uistyle::TEXT_HI.g, uistyle::TEXT_HI.b, 250);
        };

        uistyle::title(r, font, "NIGHTELF ACQUIRED", 138, 3);
        centerText("NEXT-GENERATION PROTOTYPE INTERCEPTOR", 178, 2,
                   uistyle::CYAN.r, uistyle::CYAN.g, uistyle::CYAN.b);
        uistyle::rule(r, CENTER_X, 210, 270, uistyle::LINE, 165, true);

        // ARMOR：升级后的 "5 HP" 用琥珀标出（新获得/提升），旧值保持钢灰。
        {
            font.drawStringColor(r, "ARMOR", px + 58, 230, 2,
                                 uistyle::DIM.r, uistyle::DIM.g, uistyle::DIM.b, 245);
            font.drawStringColor(r, "5 HP", px + 270, 230, 2,
                                 uistyle::AMBER_HI.r, uistyle::AMBER_HI.g, uistyle::AMBER_HI.b, 255);
            font.drawStringColor(r, "  //  trainer: 3", px + 270 + 4 * 12, 230, 2,
                                 uistyle::DIM.r, uistyle::DIM.g, uistyle::DIM.b, 240);
        }
        row("WHITE ENERGY", "Auto-charge: 15s to full", 266);
        row("TRIPLE FIRE", "15s charge -> 15s triple", 302);
        row("PULSE SKILL", "Retained from the sphere core", 338);

        centerText("Built for Aggregatrix. Time to finish this.", 374, 2,
                   uistyle::TEXT.r, uistyle::TEXT.g, uistyle::TEXT.b);
        uistyle::line(r, px + 58, 410, px + pw - 58, 410, uistyle::LINE, 110);
        centerText("ENTER / ESC: CONTINUE", 436, 2,
                   uistyle::AMBER.r, uistyle::AMBER.g, uistyle::AMBER.b);
    }

    void drawPulseTutorial() {
        SDL_Renderer* r = renderer.get();
        ArtFX::BlendGuard guard(r);
        UIRenderer::drawHalfTransparentOverlay(r, 188);

        const int px = 108, py = 142, pw = 584, ph = 306;
        // 技能获得卡：与 NightElf 卡同一"奖励/焦点"语法（墨玻璃 + 琥珀细边）。
        uistyle::panel(r, px, py, pw, ph, uistyle::AMBER, 248);
        ArtFX::bracket(r, px - 8, py - 8, pw + 16, ph + 16, 18,
                       uistyle::AMBER.r, uistyle::AMBER.g, uistyle::AMBER.b, 150);

        auto centerText = [&](const char* text, int y, int scale, int cr, int cg, int cb) {
            int w = (int)strlen(text) * 6 * scale;
            font.drawStringColor(r, text, CENTER_X - w / 2, y, scale, cr, cg, cb, 255);
        };

        uistyle::title(r, font, "PULSE SKILL ACQUIRED", 166, 3);
        uistyle::rule(r, CENTER_X, 203, 250, uistyle::LINE, 165, true);

        centerText("Shift: release when bar is full", 226, 2,
                   uistyle::TEXT.r, uistyle::TEXT.g, uistyle::TEXT.b);
        centerText("Clears enemy bullets in a radius", 252, 2,
                   uistyle::TEXT.r, uistyle::TEXT.g, uistyle::TEXT.b);
        centerText("Auto-charge: full every 5 seconds", 278, 2,
                   uistyle::TEXT.r, uistyle::TEXT.g, uistyle::TEXT.b);
        // “1 HP” is the healing payoff: keep the sentence normal but flag HP in red.
        const char* hpPrefix = "Each release restores ";
        const char* hpValue = "0.5 HP";
        int hpPrefixW = (int)strlen(hpPrefix) * 6 * 2;
        int hpValueW = (int)strlen(hpValue) * 6 * 2;
        int hpX = CENTER_X - (hpPrefixW + hpValueW) / 2;
        font.drawStringColor(r, hpPrefix, hpX, 308, 2,
                             uistyle::TEXT.r, uistyle::TEXT.g, uistyle::TEXT.b, 255);
        font.drawStringColor(r, hpValue, hpX + hpPrefixW, 308, 2, 255, 122, 132, 255);
        centerText("Damage: 1 per target", 334, 2,
                   uistyle::DIM.r, uistyle::DIM.g, uistyle::DIM.b);

        centerText("Enter / Esc: continue", 402, 2,
                   uistyle::AMBER.r, uistyle::AMBER.g, uistyle::AMBER.b);
    }

    // 技能球核心可吸收时，在画面正中间下方显示呼吸提示。
    // 相位取自已存档的 playFrames / absorbTimer，读档帧对比仍然确定。
    void drawOrbAbsorbHint() {
        if (!skillOrb.isCore() || skillOrb.pulseUnlocked()) return;
        double dx = skillOrb.x - player->getX();
        double dy = skillOrb.y - player->getY();
        if (dx*dx + dy*dy > 220.0*220.0) return;

        SDL_Renderer* r = renderer.get();
        ArtFX::BlendGuard guard(r);
        const char* text = "press SHIFT to absorb";
        int tw = (int)strlen(text) * 6 * 2;
        int tx = CENTER_X - tw / 2;
        int ty = WIN_HEIGHT / 2 + 110;
        int phase = (skillOrb.state == Ch2SkillOrb::ABSORBING)
                    ? skillOrb.absorbTimer : playFrames;
        float breath = 0.5f + 0.5f * std::sin((float)phase * 0.14f);
        int a = 108 + (int)(137.0f * breath);
        // 可交互按键提示 = 琥珀（暖色只留给"需要玩家操作"的提示），暗影保持可读。
        font.drawStringColor(r, text, tx + 1, ty + 2, 2, 4, 6, 10, (Uint8)(a * 70 / 100));
        font.drawStringColor(r, text, tx, ty, 2,
                             uistyle::AMBER.r + (int)(9.0f * breath),
                             uistyle::AMBER.g + (int)(40.0f * breath),
                             uistyle::AMBER.b + (int)(76.0f * breath), (Uint8)a);
    }

    // ======== DRAW GAMEPLAY ========
    // ======== C2_ENDING 专用整帧绘制 ========
    // 过场自己负责画面（假胜利 / 异常 / 黑洞 / 双机外逃 / 失去 / 坍缩 / 归航），
    // 并自带引力透镜式后处理；无台词、无字幕、无画面文字。
    void drawCh2EndingFrame() {
        // 过场自己拥有世界画布 / 虚拟镜头 / 后处理 / 外框；
        // 不再叠加 labScene、粒子、DialogueSystem 或浮动文字。
        // 无障碍：不改存档字段——渲染期间临时换成有效值（reduceShake → shake 0；
        // reduceFlash → flashAlpha×0.35），渲染后原样恢复，存档字节 / 时间轴 / 音频不受影响。
        int savedShakeX = endingCutscene.shakeX, savedShakeY = endingCutscene.shakeY;
        int savedFlashAlpha = endingCutscene.flashAlpha;
        endingCutscene.shakeX = endingCutscene.renderShakeX(reduceShakeOn);
        endingCutscene.shakeY = endingCutscene.renderShakeY(reduceShakeOn);
        endingCutscene.flashAlpha = endingCutscene.renderFlashAlpha(reduceFlashOn);
        endingCutscene.render(renderer.get(), font, labScene);
        endingCutscene.shakeX = savedShakeX;
        endingCutscene.shakeY = savedShakeY;
        endingCutscene.flashAlpha = savedFlashAlpha;
    }

    void drawGameplayFrame() {
        int cm = chapterMode();
        if (cm == 2) { drawCh3GameplayFrame(); return; }
        if (cm == 3) { drawCh4GameplayFrame(); return; }
        bool isSide = chapterMgr.getConfig().isSideScrolling;
        // 章节结尾过场：整帧走专用绘制，跳过 Boss/HUD/普通过场元素。
        if (isSide && ch2Flow == C2_ENDING) {
            drawCh2EndingFrame();
            return;
        }
        // C2_ENDED：过场已淡出黑场，背景保持黑色，只叠 MISSION COMPLETE 面板
        // （避免过场黑场 → 明亮实验室的一帧闪切）。
        if (isSide && ch2Flow == C2_ENDED) {
            renderer.setColor(0, 0, 0);
            renderer.clear();
            return;
        }
        // 屏幕震动：第一章用 Ch1Boss 的震动；第二章关底 Boss 的击败演出也有自己的震动。
        bool ch1Shake = !isSide && (boss.getShakeTimer() > 0);
        bool ch2Shake = isSide && (aggregatrixBoss.getShakeTimer() > 0);
        bool useShake = ch1Shake || ch2Shake;
        if (useShake) {
            shakeTex = SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_RGBA8888,
                                          SDL_TEXTUREACCESS_TARGET, WIN_WIDTH, WIN_HEIGHT);
            SDL_SetRenderTarget(renderer.get(), shakeTex);
        }
        renderer.setColor(0, 0, 0);
        renderer.clear();

        if (!gameOver) {
            if (isSide && sideBg) {
                if (ch2Flow == C2_GATE) {
                    // Gate scene: dedicated full-screen deep space + vacuum door.
                    // 不再复用第一章只覆盖上半屏的星空。
                    sideBg->drawGateBackdrop(renderer.get());
                    gateScene.drawDoor(renderer.get());
                } else if (ch2Flow == C2_LAB || ch2Flow == C2_BOSS || ch2Flow == C2_ENDED || ch2Flow == C2_ENDING) {
                    // 研究室的圆厅一直保留到 Aggregatrix 战与击破演出
                    labScene.draw(renderer.get());
                } else {
                    sideBg->draw(renderer.get());
                    if (ch2Flow == C2_AIRLOCK)
                        Ch2AirlockScene::draw(renderer.get(), ch2PhaseTimer);
                }
            } else if (background) {
                background->drawBackground(renderer.get());
                background->drawBase(renderer.get());
            }

            if (!isSide) {
                for (const auto& sw : shockwaveMgr.all()) if (sw.active) shockwaveMgr.draw(renderer.get());
            }
            particleMgr.draw(renderer.get());
            if (!isSide) {
                dialogueSys.draw(renderer.get(), font);
                alienMgr.draw(renderer.get());
                bulletMgr.draw(renderer.get());
            }
            if (isSide) {
                if (sphereBossActive) sphereBoss.draw(renderer.get());
                if (ch2Flow == C2_BOSS || (ch2Flow == C2_ENDED && !aggregatrixBoss.isDefeated()))
                    aggregatrixBoss.draw(renderer.get());
                // 僚机画在玩家之前（她是长机的掩护），激光在弹幕之后单独画
                if (ch2Flow == C2_BOSS && wingman.isActive())
                    wingman.draw(renderer.get());
                bulletMgr.draw(renderer.get());
                player->draw(renderer.get());
                if (ch2Flow == C2_GATE) {
                    gateScene.drawScanBeam(renderer.get(), player->getX(), player->getY());
                    gateScene.drawRings(renderer.get(), player->getX(), player->getY());
                }
                if (ch2Flow == C2_AIRLOCK) {
                    Ch2AirlockScene::drawScan(renderer.get(), ch2PhaseTimer,
                                              player->getX(), player->getY());
                }
                if (ch2Flow == C2_GATE) {
                    font.drawString(renderer.get(), "TAB:skip gate  ESC:pause", 16, WIN_HEIGHT - 22, 2);
                }
                drawWallFlash();
                ch2AlienMgr.drawEnemy(renderer.get());
                ch2AlienMgr.drawBullets(renderer.get());
                dmMgr.drawEnemy(renderer.get());
                dmMgr.drawBullets(renderer.get());
                if (ch2Flow == C2_BOSS) {
                    aggregatrixBoss.drawBullets(renderer.get());
                    if (wingman.isActive()) wingman.drawLaser(renderer.get());
                    drawBossArenaWall();
                }
                // Parked NightElf prototype on its pedestal (before the upgrade)
                if (ch2Flow == C2_LAB && labUpgradeState == 0) nightElf.draw(renderer.get());
                // Pulse waves on top of enemies
                pulseSystem.draw(renderer.get());
                skillOrb.draw(renderer.get());
                // Ch2 HUD: all aligned to rightEdge = WIN_WIDTH - 10
                HUDBase::drawStatusPanel(renderer.get(), WIN_WIDTH - 10, 4, 60);
                HUDBase::drawScore(renderer.get(), font, score, WIN_WIDTH - 10, 10);
                HUDBase::drawHPHearts(renderer.get(), font, ch2PlayerHP, ch2PlayerMaxHP(),
                                      WIN_WIDTH - 10, 28, true);
                float eFill = pulseSystem.getFill();
                HUDBase::drawEnergyBar(renderer.get(), WIN_WIDTH - 10, 46, 10*14, 6,
                    eFill, pulseSystem.isFull());
                // NightElf white energy bar (under the green bar, post-upgrade)
                if (player == &nightElf) {
                    int wMode = nightElfEnergy.isTripleActive() ? 2
                              : (nightElfEnergy.isCharging() ? 0 : 1);
                    HUDBase::drawEnergyBarWhite(renderer.get(), WIN_WIDTH - 10, 54, 10*14, 6,
                        nightElfEnergy.getFill(), wMode);
                }
                // Sphere boss HP bar (above the sphere, FIGHT only)
                if (ch2Flow == C2_SPHERE && sphereBossActive
                    && (sphereBoss.getState() == Ch2SphereBoss::FIGHT
                        || sphereBoss.getState() == Ch2SphereBoss::SHATTERING)) {
                    HUDBase::drawBossBar(renderer.get(), font, "???",
                        sphereBoss.getHp(), sphereBoss.getMaxHp(),
                        (int)sphereBoss.getCx() - 100,
                        (int)(sphereBoss.getCy() - sphereBoss.getRadius() - 30), 200, 10);
                }
                // Aggregatrix boss HP bar
                if (ch2Flow == C2_BOSS) aggregatrixBoss.drawHPBar(renderer.get(), font);
                drawOrbAbsorbHint();
                if (aimAssistOn) drawAimAssistSide();
                dialogueSys.draw(renderer.get(), font);
                // Scene-transition fade (white for gate/corridor, black for lab)
                drawCh2TransitionOverlay();
            } else player->draw(renderer.get());

            // Floating texts（暂停 / 弹窗 / 结算时不再叠在世界层：避免提示残影透出 UI 面板）
            if (!suppressWorldFloats()) drawFloatingTexts();

            // NightElf 换机金光 / 能量环 / 中央爆闪（覆盖 HUD，突出升级瞬间）
            if (!gameOver && isSide && ch2Flow == C2_LAB && labUpgradeState == 1)
                drawNightElfUpgradeFx();

            // Aim assist
            if (!isSide && aimAssistOn) drawAimAssist();

            if (!isSide && boss.isActive()) {
                if (phase == PHASE_BOSS_PHASE2) boss.drawCircularShockwave(renderer.get());
                boss.drawCh1HealWaves(renderer.get());
                boss.drawBody(renderer.get());
                boss.drawHPBar(renderer.get(), font);
            }

            if (!isSide) drawScoreHUD();
        } else {
            if (isSide && sideBg) {
                sideBg->draw(renderer.get());
            } else if (background) {
                background->drawBackground(renderer.get());
                background->drawBase(renderer.get());
            }
            particleMgr.draw(renderer.get());
        }

        if (useShake) {
            SDL_SetRenderTarget(renderer.get(), NULL);
            int shX = ch2Shake ? aggregatrixBoss.getShakeX() : boss.getShakeX();
            int shY = ch2Shake ? aggregatrixBoss.getShakeY() : boss.getShakeY();
            // 无障碍：REDUCE SHAKE → 整屏震动位移归零（shakeTex 仍完整渲染，只是不偏移，避免边缘露出）
            if (reduceShakeOn) { shX = 0; shY = 0; }
            SDL_Rect dst = {shX, shY, WIN_WIDTH, WIN_HEIGHT};
            SDL_RenderCopy(renderer.get(), shakeTex, NULL, &dst);
            SDL_DestroyTexture(shakeTex);
        }
    }

    void drawScoreHUD() {
        SDL_Renderer* r = renderer.get();
        HUDBase::drawStatusPanel(r, WIN_WIDTH - 10, 4, 54);
        HUDBase::drawScore(r, font, score, WIN_WIDTH - 10, 10);
        HUDBase::drawHPHearts(r, font, baseHP, 10, WIN_WIDTH - 10, 28);
        int lev = score / 30;
        float eFill = (lev >= 6) ? 1.0f : (float)(score % 30) / 30.0f;
        HUDBase::drawEnergyBar(r, WIN_WIDTH - 10, 46, 10*14, 6, eFill);
    }

    // 世界层飘字在暂停 / 模态弹窗 / 结算时隐藏：它们此刻冻结不动，继续绘制只会
    // 透过 UI 面板与半透明遮罩形成残影（如 AUTOSAVE FAILED / LEVEL UP! 浮在暂停页上）。
    bool suppressWorldFloats() const {
        return paused || gameOver || pulseTutorialActive || nightElfInfoPopupActive;
    }

    void drawFloatingTexts() {
        for (const auto& ft : floatingTextMgr.all()) {
            float t = (float)ft.life / ft.totalLife;
            if (t < 0.05f) continue;
            int rv = (int)(ft.r * t), gv = (int)(ft.g * t), bv = (int)(ft.b * t);
            SDL_SetRenderDrawColor(renderer.get(), rv, gv, bv, 255);
            int tw = (int)strlen(ft.text) * 6 * 3;
            int cx = (int)(ft.x - tw / 2);
            // 屏幕内夹紧：宝箱/碎片在房间边缘拾取时，飘字不再被右/左边界裁掉
            if (cx < 8) cx = 8;
            if (cx + tw > WIN_WIDTH - 8) cx = WIN_WIDTH - 8 - tw;
            for (const char* p = ft.text; *p; ++p) {
                if (*p != ' ') font.drawChar(renderer.get(), *p, cx, (int)ft.y, 3);
                cx += 6 * 3;
            }
        }
    }


    // C2_BOSS：右侧收缩后的活动边界画成一道很淡的纵向能量帘，
    // 让玩家知道大盾之前不能越界（碰上去仍由 wallFlash 提示）。
    void drawBossArenaWall() {
        SDL_Renderer* r = renderer.get();
        ArtFX::BlendGuard guard(r);
        int wx = ch2EnergyWallX();
        for (int y = 0; y < WIN_HEIGHT; y += 2) {
            double ty = 1.0 - std::fabs((y - WIN_HEIGHT * 0.5) / (WIN_HEIGHT * 0.5));
            double breath = 0.72 + 0.28 * std::sin(playFrames * 0.05 + y * 0.035);
            int a = (int)((18 + 38 * ty) * breath);
            SDL_SetRenderDrawColor(r, 255, 116, 66, (Uint8)a);
            SDL_RenderDrawLine(r, wx, y, wx, y + 1);
            if (y % 36 == 0) {
                // 小六边形刻度
                int rr = 4;
                for (int i = 0; i < 6; ++i) {
                    double a0 = i * 3.14159265 / 3.0 + 0.52;
                    double a1 = a0 + 3.14159265 / 3.0;
                    SDL_RenderDrawLine(r, wx + (int)(rr * std::cos(a0)), y + (int)(rr * std::sin(a0)),
                                          wx + (int)(rr * std::cos(a1)), y + (int)(rr * std::sin(a1)));
                }
            }
        }
        // 向 Boss 一侧的极淡能量场
        for (int g = 1; g <= 13; ++g) {
            SDL_SetRenderDrawColor(r, 255, 100, 60, (Uint8)(14 - g));
            SDL_RenderDrawLine(r, wx + g, 0, wx + g, WIN_HEIGHT);
        }
    }

    void drawWallFlash() {
        if (wallFlashTimer <= 0) return;
        SDL_Renderer* r = renderer.get();
        float t = (float)wallFlashTimer / 30.0f;
        int alpha = (int)(255.0f * t);
        int bx = ch2EnergyWallX(), cy = wallContactY;  // 当前段落的能量墙 x

        // === Barrier core: white-hot line at contact, fading vertically ===
        int coreH = 70;
        for (int dy = -coreH; dy <= coreH; ++dy) {
            int yy = cy + dy;
            if (yy < 0 || yy >= WIN_HEIGHT) continue;
            float dr = (float)std::abs(dy) / coreH;
            int la = (int)(alpha * (1.0f - dr * 0.82f));
            if (la < 8) continue;
            SDL_SetRenderDrawColor(r, 220, 240, 255, (Uint8)la);
            SDL_RenderDrawLine(r, bx, yy, bx, yy);
        }

        // === Inner glow: cyan-blue layers extending right (energy discharge) ===
        for (int g = 1; g <= 5; ++g) {
            int gx = bx + g;  // rightward
            float gt = (float)g / 5.0f;
            int ga = (int)(alpha * (1.0f - gt * 0.65f));
            if (ga < 14) continue;
            int gh = (int)(coreH * (1.0f - gt * 0.45f)) + 25;
            for (int dy = -gh; dy <= gh; ++dy) {
                int yy = cy + dy;
                if (yy < 0 || yy >= WIN_HEIGHT) continue;
                float dr = (float)std::abs(dy) / gh;
                int la = (int)(ga * (1.0f - dr * 0.78f));
                if (la < 6) continue;
                int rr = (int)(60 * (1.0f - gt));
                int gg = (int)(190 - gt * 85);
                int bb = (int)(215 + gt * 40);
                SDL_SetRenderDrawColor(r, (Uint8)rr, (Uint8)gg, (Uint8)bb, (Uint8)la);
                SDL_RenderDrawPoint(r, gx, yy);
            }
        }

        // === Lightning branches: jagged lines discharging rightward ===
        if (t > 0.20f) {
            int nBranches = 5;
            for (int b = 0; b < nBranches; ++b) {
                int seed = b * 41 + wallAnimFrame * 17;
                int lx = bx, ly = cy;
                int segs = 3 + (seed % 3);
                for (int s = 0; s < segs; ++s) {
                    int nx = lx + (5 + (seed + s * 7) % 16);  // rightward
                    int ny = ly + ((seed * 3 + s * 13) % 23 - 11);
                    if (nx > WIN_WIDTH + 30 || ny < 5 || ny >= WIN_HEIGHT - 5) break;
                    int sa = (int)(alpha * (1.0f - (float)s / segs) * 0.75f);
                    if (sa < 12) break;
                    SDL_SetRenderDrawColor(r, 180, 210, 255, (Uint8)sa);
                    SDL_RenderDrawLine(r, lx, ly, nx, ny);
                    SDL_SetRenderDrawColor(r, 255, 255, 240, (Uint8)(sa / 2));
                    SDL_RenderDrawLine(r, lx + 1, ly, nx + 1, ny);
                    lx = nx; ly = ny;
                }
            }
        }

        // === Energy sparks: bright dots discharging rightward ===
        if (t > 0.12f) {
            int nSparks = 22;
            for (int s = 0; s < nSparks; ++s) {
                int seed = s * 59 + wallAnimFrame * 37;
                int sx = bx + (3 + (seed % 32));  // rightward
                int sy = cy + ((seed * 7 + 19) % 130 - 65);
                if (sx > WIN_WIDTH + 20 || sy < 5 || sy >= WIN_HEIGHT - 5) continue;
                int sa = (int)(alpha * (0.55f + 0.45f * ((float)((seed + s * 11) % 100) / 100.0f)));
                if (sa < 22) continue;
                SDL_SetRenderDrawColor(r, 255, 255, 240, (Uint8)sa);
                SDL_RenderDrawPoint(r, sx, sy);
                if ((seed % 5) == 0) {
                    SDL_RenderDrawPoint(r, sx + 1, sy);
                    SDL_RenderDrawPoint(r, sx, sy - 1);
                }
            }
        }
    }

    void drawAimAssistSide(bool updateOnly = false) {
        SDL_Renderer* r = renderer.get();
        int px = player->getX(), py = player->getY();
        // Default: 200px ahead along the horizontal shooting ray
        double defaultDist = 200.0;
        double aimX = px + defaultDist, aimY = py;
        double bestT = 999.0;
        double snapX = aimX, snapY = aimY;
        // Ray: horizontal from player (dx=1, dy=0). Check targets along this ray.
        // No range limit (Ch2 bullets deal damage at any range).

        // Check Ch2 regular aliens (vulnerable state)
        for (const auto& ca : ch2AlienMgr.getAliens()) {
            if (ca.active && !ca.entering && ca.invincibleFrames <= 0) {
                double t = ca.x - px;
                if (t > 0) {
                    double lateral = std::fabs(ca.y - py);
                    if (lateral < 18.0 && t < bestT) { bestT = t; snapX = ca.x; snapY = ca.y; }
                }
            }
        }

        // Check Ch2 crystal bullets (from regular aliens)
        auto& cbullets = ch2AlienMgr.getBullets();
        for (const auto& cb : cbullets) {
            if (!cb.active) continue;
            double t = cb.x - px;
            if (t > 0) {
                double lateral = std::fabs(cb.y - py);
                if (lateral < 16.0 && t < bestT) { bestT = t; snapX = cb.x; snapY = cb.y; }
            }
        }

        // Check danmaku enemies (vulnerability window)
        for (const auto& de : dmMgr.getEnemies()) {
            if (de.active && !de.entering && de.invincibleFrames <= 0 && de.vulnTimer > 0) {
                double t = de.x - px;
                if (t > 0) {
                    double lateral = std::fabs(de.y - py);
                    if (lateral < 24.0 && t < bestT) { bestT = t; snapX = de.x; snapY = de.y; }
                }
            }
        }

        // Check danmaku enemy bullets
        auto& dbullets = dmMgr.getBullets();
        for (const auto& db : dbullets) {
            if (!db.active) continue;
            double t = db.x - px;
            if (t > 0) {
                double lateral = std::fabs(db.y - py);
                if (lateral < 16.0 && t < bestT) { bestT = t; snapX = db.x; snapY = db.y; }
            }
        }

        // Check the Aggregatrix shield/core (chapter boss fight)
        if (ch2Flow == C2_BOSS &&
            (aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE1 || aggregatrixBoss.getState() == Ch2AggregatrixBoss::PHASE2)) {
            double t = aggregatrixBoss.getX() - px;
            if (t > 0) {
                double lateral = std::fabs(aggregatrixBoss.getY() - py);
                if (lateral < aggregatrixBoss.getRadius() && t < bestT) {
                    bestT = t; snapX = aggregatrixBoss.getX(); snapY = aggregatrixBoss.getY();
                }
            }
        }

        if (updateOnly) { player->aimAssist.update(bestT < 999.0); return; }
        double drawX = (bestT < 999.0) ? snapX : aimX;
        double drawY = (bestT < 999.0) ? snapY : aimY;
        player->aimAssist.draw(r, drawX, drawY, 3, 2);
    }

    void drawAimAssist(bool updateOnly = false) {
        SDL_Renderer* r = renderer.get();
        double tPlane = (player->getX() - perspLeft(player->getY())) / perspWidth(player->getY());
        if (tPlane < 0.0) tPlane = 0.0; if (tPlane > 1.0) tPlane = 1.0;
        double range = BulletManager::getBulletRange();
        double ty = player->getY() - range;
        double tx = perspLeft(ty) + tPlane * perspWidth(ty);
        double dx = tx - player->getX(), dy = ty - player->getY();
        double fullDist = std::sqrt(dx*dx + dy*dy);
        if (fullDist < 1.0) return;
        double defaultDist = fullDist * 0.40;

        double ex = player->getX() + dx / fullDist * defaultDist;
        double ey = player->getY() + dy / fullDist * defaultDist;

        // Snap to nearest enemy
        double bestT = 999.0;
        double snapX = ex, snapY = ey;
        if (std::fabs(dy) > 0.001) {
            for (const auto& a : alienMgr.all()) {
                if (!a.active || a.entering || a.invincibleFrames != 0) continue;
                double ax = perspLeft(a.y) + a.t * perspWidth(a.y);
                double t = (a.y - player->getY()) / dy;
                if (t < 0.0 || t > 0.80) continue;
                double hitX = player->getX() + dx * t;
                double dist = std::fabs(hitX - ax);
                double depthBelow = (a.y - HORIZON_Y) / (WIN_HEIGHT - HORIZON_Y);
                double alienScale = (depthBelow < 0) ? 0.08 : 0.08 + 0.92 * depthBelow;
                if (alienScale < 0.08) alienScale = 0.08;
                double snapR = 28.0 * alienScale + 10.0;  // identical to bullet hitRadius
                if (dist < snapR && t < bestT) { bestT = t; snapX = ax; snapY = a.y; }
            }
            if (boss.isActive() && phase != PHASE_BOSS_INTRO && phase != PHASE_BOSS_PHASE2) {
                double bt = (boss.getY() - player->getY()) / dy;
                if (bt > 0.0 && bt < 0.80) {
                    double hitX = player->getX() + dx * bt;
                    if (std::fabs(hitX - boss.getX()) < 55.0 && bt < bestT) {  // same as bullet hit radius
                        bestT = bt; snapX = boss.getX(); snapY = boss.getY();
                    }
                }
            }
        }

        if (updateOnly) { player->aimAssist.update(bestT < 999.0); return; }
        double drawX = (bestT < 999.0) ? snapX : ex;
        double drawY = (bestT < 999.0) ? snapY : ey;
        player->aimAssist.draw(r, drawX, drawY, 5, 3);
    }

    // ======== PAUSED ========
    void updatePaused(const Uint8* keys, bool& running) {
        if (countdown >= 0) {
            if (countdownFrame == 0) {
                particleMgr.spawnDigitShatter(font, '0' + countdown, 18, CENTER_X, WIN_HEIGHT/2);
            }
            countdownFrame++;
            particleMgr.update();
            particleMgr.removeInactive();
            if (countdownFrame >= 45) {
                countdownFrame = 0;
                countdown--;
                if (countdown <= 0) {
                    paused = false; countdown = -1;
                    ch3Scene.suppressHeldInput();   // 暂停恢复首帧：按住的 E/Shift 不算新按下
                    if (score >= 30) shockwaveMgr.setPending(true);
                }
            }
        } else {
            bool upNow = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
            bool downNow = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
            bool leftNow = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
            bool rightNow = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];
            bool enterNow = keys[SDL_SCANCODE_RETURN];

            // Left/Right: switch focus between menu and history
            if (leftNow && !pLeftWas)  pauseHistoryFocused = false;
            if (rightNow && !pRightWas) pauseHistoryFocused = true;

            if (!pauseHistoryFocused) {
                // Menu focused
                if (upNow && !pUpWas && pauseMenuSelection > 0)     { pauseMenuSelection--; audio.sndMenuMove(); }
                if (downNow && !pDownWas && pauseMenuSelection < 6) { pauseMenuSelection++; audio.sndMenuMove(); }
                if (enterNow && !pEnterWas) {
                    audio.sndMenuConfirm();
                    if (pauseMenuSelection == 0)      { countdown = 3; countdownFrame = 0; }
                    else if (pauseMenuSelection == 1) { openSaveScreen(true); }
                    else if (pauseMenuSelection == 2) { openLoadScreen(true); }
                    else if (pauseMenuSelection == 3) { resetGame(); paused = false; pendingAutoSave = true; }
                    else if (pauseMenuSelection == 4) { paused = false; atOptionScreen = true; optionFromPause = true; }
                    else if (pauseMenuSelection == 5) { resetGame(); atStartScreen = true; paused = false; }
                    else                              running = false;
                }
            } else {
                // History focused: focus moves, then scrolls at boundaries
                if (upNow && !pUpWas) dialogueSys.history.moveUp();
                if (downNow && !pDownWas) dialogueSys.history.moveDown();
            }
            pUpWas = upNow; pDownWas = downNow; pEnterWas = enterNow;
            pLeftWas = leftNow; pRightWas = rightNow;
        }
    }

    void drawPauseMenu() {
        SDL_Renderer* r = renderer.get();
        UIRenderer::drawHalfTransparentOverlay(r, 180);
        ArtFX::BlendGuard guard(r);
        // 再压一层冷墨：让世界层（HUD/子弹/光效）退成安静的背景，墨玻璃面板成为唯一焦点。
        uistyle::fill(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, uistyle::C{2, 4, 8}, 120);

        // 左右两块独立墨玻璃仪器面板：菜单和通讯记录互不干扰，同时压住背景高频线条。
        bool menuFocus = !pauseHistoryFocused;
        uistyle::panel(r, 26, 82, 368, 384, uistyle::LINE, 238);
        uistyle::panel(r, 406, 82, 368, 384, uistyle::LINE, 238);
        uistyle::frame(r, 21, 77, 378, 394, 12, 82);
        uistyle::frame(r, 401, 77, 378, 394, 12, 82);

        // === Left half: menu ===
        uistyle::dot(r, 40, 110, menuFocus ? uistyle::AMBER : uistyle::LINE_HI,
                     menuFocus ? 240 : 170);
        font.drawStringColor(r, "PAUSED", 48, 100, 3,
                             uistyle::TEXT_HI.r, uistyle::TEXT_HI.g, uistyle::TEXT_HI.b, 255);
        uistyle::line(r, 48, 134, 372, 134, uistyle::LINE, 118);
        if (menuFocus) uistyle::fill(r, 48, 133, 10, 3, uistyle::AMBER, 215);
        const char* items[7] = {"RESUME", "SAVE GAME", "LOAD GAME", "RESTART",
                                "OPTIONS", "BACK TO MAIN MENU", "EXIT"};
        const int MENU_Y0 = 150, GAP = 38;
        for (int i = 0; i < 7; ++i) {
            int itemW = (int)strlen(items[i]) * 6 * 3;
            int itemX = 68;
            int itemY = MENU_Y0 + i * GAP;
            bool sel = menuFocus && i == pauseMenuSelection;
            if (sel) {
                uistyle::selection(r, 44, itemY - 6, 336, 34);
                font.drawStringColor(r, items[i], itemX, itemY, 3,
                                     uistyle::AMBER_HI.r, uistyle::AMBER_HI.g,
                                     uistyle::AMBER_HI.b, 255);
            } else if (menuFocus) {
                font.drawStringColor(r, items[i], itemX, itemY, 3, 176, 196, 210, 238);
            } else {
                // 历史聚焦时菜单仍可读但退为钢灰。
                font.drawStringColor(r, items[i], itemX, itemY, 3, 146, 164, 180, 228);
            }
            if (sel) {
                UIRenderer::drawMenuCursor(r, 54, itemY + 10, 8);
                UIRenderer::drawMenuUnderline(r, itemX, itemY + 24, itemW);
            }
        }
        font.drawStringColor(r, "A/D:SWITCH  W/S:MENU  ENTER:CONFIRM", 42, 480, 2,
                             uistyle::DIM.r, uistyle::DIM.g, uistyle::DIM.b, 235);

        // === Right half: dialogue history ===
        const int RX = 420;
        uistyle::dot(r, 412, 110, pauseHistoryFocused ? uistyle::AMBER : uistyle::CYAN,
                     pauseHistoryFocused ? 240 : 195);
        font.drawStringColor(r, "HISTORY DIALOGUE", RX, 100, 3,
                             uistyle::TEXT_HI.r, uistyle::TEXT_HI.g, uistyle::TEXT_HI.b, 255);
        uistyle::line(r, RX, 136, 756, 136, uistyle::LINE, 118);
        if (pauseHistoryFocused) uistyle::fill(r, RX, 135, 10, 3, uistyle::AMBER, 215);

        auto& hist = dialogueSys.history;
        int total = (int)hist.size();
        if (total == 0) {
            font.drawStringColor(r, "NO TRANSMISSIONS", RX + 8, 184, 2,
                                 uistyle::DIM.r, uistyle::DIM.g, uistyle::DIM.b, 225);
        } else {
            const int CH_W = 12, CH_H = 14;
            const int RY_TOP = 152;
            const int LINE_GAP = 14;
            const int BOTTOM_LIMIT = 456;   // 面板内沿（82+384-10），防止长历史溢出面板
            // 正文 = 冰/象牙白（可读优先）；角色名按 speaker 语义着色（见 dialogue_style）。
            const int TR = 228, TG = 240, TB = 248;

            int bottomIdx = total - 1 - dialogueSys.history.scroll;
            if (bottomIdx < 0) { bottomIdx = 0; dialogueSys.history.scroll = total - 1; }
            int maxSlot = (total >= 3) ? 2 : total - 1;
            int fSlot = dialogueSys.history.focusSlot;
            if (fSlot > maxSlot) fSlot = maxSlot;

            const int HIST_WRAP = 27;
            int curY = RY_TOP;
            for (int s = 0; s <= maxSlot; ++s) {
                int idx = bottomIdx - (maxSlot - s);
                if (idx < 0 || idx >= total) continue;
                auto& hl = hist[idx];

                int dist = (s > fSlot) ? s - fSlot : fSlot - s;
                // 可读性：聚焦时 100/82/68，未聚焦时 68（不再压到 30 几乎不可见）。
                int pct = 68;
                if (pauseHistoryFocused) pct = (dist == 0) ? 100 : (dist == 1 ? 82 : 68);
                int aBody = pct * 255 / 100;
                int aSpk  = (pct == 100 ? 100 : (pct >= 82 ? 92 : 80)) * 255 / 100;

                std::vector<std::string> wlines;
                for (auto& line : hl.lines) {
                    std::string wr = line;
                    while ((int)wr.length() > HIST_WRAP) {
                        int brk = HIST_WRAP;
                        while (brk > 0 && wr[brk] != ' ') brk--;
                        if (brk == 0) brk = HIST_WRAP;
                        wlines.push_back(wr.substr(0, brk));
                        wr = wr.substr(brk + 1);
                    }
                    if (!wr.empty()) wlines.push_back(wr);
                }
                int wNum = (int)wlines.size();
                int itemH = wNum * CH_H + (wNum - 1) * 4;
                if (!hl.speaker.empty()) itemH += CH_H + 2;
                int itemY = curY;
                if (curY + itemH > BOTTOM_LIMIT) break;   // 极端长历史不越出面板

                // 聚焦条目：琥珀焦点框（与菜单选中同一语法）。
                if (pauseHistoryFocused && s == fSlot) {
                    uistyle::selection(r, RX - 10, curY - 6, 342, itemH + 12);
                }

                if (!hl.speaker.empty()) {
                    int sr = 168, sg = 234, sb = 214;
                    dialogue_style::speakerRGB(hl.speaker, sr, sg, sb);
                    SDL_SetRenderDrawColor(r, (Uint8)sr, (Uint8)sg, (Uint8)sb, (Uint8)aSpk);
                    int tx = RX, ty = itemY;
                    for (char c : hl.speaker) {
                        if (c == ' ') { tx += CH_W; continue; }
                        font.drawChar(r, c, tx, ty, 1, 2);
                        tx += CH_W;
                    }
                    itemY += CH_H + 2;
                }
                SDL_SetRenderDrawColor(r, (Uint8)TR, (Uint8)TG, (Uint8)TB, (Uint8)aBody);
                for (int li = 0; li < wNum; ++li) {
                    auto& line = wlines[li];
                    int tx = RX;
                    int ty = itemY + li * (CH_H + 4);
                    for (char c : line) {
                        if (c == ' ') { tx += CH_W; continue; }
                        font.drawChar(r, c, tx, ty, 1, 2);
                        tx += CH_W;
                    }
                }
                curY += itemH + LINE_GAP;
            }
        }

        // 自动存档失败告警：AUTO 写盘失败不静默（游玩中另有 HUD 红字飘字 AUTOSAVE FAILED）。
        // 失败后保留 pendingAutoSave，RESUME 后在下一次 gameplay 帧自动重试。
        if (autoSaveFailed) {
            const char* warn = "AUTOSAVE FAILED - WILL RETRY";
            int ww = (int)strlen(warn) * 12;
            int wx = CENTER_X - ww / 2;
            font.drawStringColor(r, warn, wx + 1, 506, 2, 4, 6, 10, 225);
            font.drawStringColor(r, warn, wx, 505, 2,
                                 uistyle::DANGER_HI.r, uistyle::DANGER_HI.g,
                                 uistyle::DANGER_HI.b, 250);
            uistyle::dot(r, wx - 12, 512, uistyle::DANGER_HI, 245);
        }
        // 保存成功 toast（从保存界面自动返回后继续显示）/ LOADED FROM BACKUP 等（U1）
        saveMenu.drawStatusOverlay(r, font);
    }

    void drawCountdown() {
        SDL_Renderer* r = renderer.get();
        UIRenderer::drawHalfTransparentOverlay(r, 160);
        double progress = countdownFrame / 45.0;
        if (progress > 1.0) progress = 1.0;
        double eased = 1.0 - std::pow(1.0 - progress, 2.5);
        char digit = '0' + countdown;

        // 准星式倒计时环：冷钢轨道 + 琥珀剩余弧（暖色 = 正在进行的焦点动作），
        // 冰白数字 + 冷色残影；节奏/帧数（45f/数字）与几何完全沿用旧版。
        int rr = 92 + (int)(eased * 18.0);
        ArtFX::BlendGuard guard(r);
        // 外环：完整冷钢轨道（静态）。
        {
            int radius = rr + 9;
            SDL_Point prev = {CENTER_X + radius, WIN_HEIGHT / 2};
            for (int i = 1; i <= 48; ++i) {
                double a = 2.0 * M_PI * i / 48.0;
                SDL_Point next = {CENTER_X + (int)(radius * std::cos(a)),
                                  WIN_HEIGHT / 2 + (int)(radius * std::sin(a))};
                uistyle::line(r, prev.x, prev.y, next.x, next.y, uistyle::LINE, 110);
                prev = next;
            }
        }
        // 内环：冷钢底轨 + 随进度收束的琥珀弧。
        {
            SDL_Point prev = {CENTER_X + rr, WIN_HEIGHT / 2};
            for (int i = 1; i <= 48; ++i) {
                double a = 2.0 * M_PI * i / 48.0;
                SDL_Point next = {CENTER_X + (int)(rr * std::cos(a)),
                                  WIN_HEIGHT / 2 + (int)(rr * std::sin(a))};
                bool on = (i <= (int)(48 * (1.0 - progress)));
                if (on) {
                    uistyle::line(r, prev.x, prev.y, next.x, next.y, uistyle::AMBER, 225);
                } else {
                    uistyle::line(r, prev.x, prev.y, next.x, next.y, uistyle::LINE, 72);
                }
                prev = next;
            }
        }
        // 四向刻度：冰白。
        for (int k = 0; k < 4; ++k) {
            double a = k * M_PI / 2.0;
            int x0 = CENTER_X + (int)((rr + 7) * std::cos(a));
            int y0 = WIN_HEIGHT / 2 + (int)((rr + 7) * std::sin(a));
            int x1 = CENTER_X + (int)((rr + 17) * std::cos(a));
            int y1 = WIN_HEIGHT / 2 + (int)((rr + 17) * std::sin(a));
            uistyle::line(r, x0, y0, x1, y1, uistyle::LINE_HI, 180);
        }

        int mainScale = 3 + (int)(eased * 13);
        for (int i = 2; i >= 0; --i) {
            double t = (double)(i + 1) / 3.0;
            int gs = mainScale + (int)(t * eased * 25.0);
            int alpha = (int)(122.0 * (1.0 - t) * (1.0 - eased * 0.4));
            if (alpha < 8) continue;
            int gw = 5 * gs, gh = 7 * gs;
            int gx = CENTER_X - gw / 2, gy = WIN_HEIGHT / 2 - gh / 2;
            // 冷色残影（冰青，低对比），不再泛绿。
            uistyle::set(r, uistyle::C{alpha / 3, alpha * 2 / 3, alpha}, 255);
            font.drawChar(r, digit, gx, gy, gs);
        }
        int dw = 5 * mainScale, dh = 7 * mainScale;
        int dx = CENTER_X - dw / 2, dy = WIN_HEIGHT / 2 - dh / 2;
        // RESUMING：钢冰字 + 墨影，压在残影上仍清晰可读。
        uistyle::centered(r, font, "RESUMING", WIN_HEIGHT / 2 + 83, 2, uistyle::C{4, 7, 12}, 210);
        uistyle::centered(r, font, "RESUMING", WIN_HEIGHT / 2 + 82, 2, uistyle::C{198, 216, 230}, 245);
        // 数字：先墨影再冰白（保证在亮/暗背景上都清晰）。
        uistyle::set(r, uistyle::C{4, 8, 14}, 210);
        font.drawChar(r, digit, dx + 3, dy + 4, mainScale);
        uistyle::set(r, uistyle::TEXT_HI, 255);
        font.drawChar(r, digit, dx, dy, mainScale);
    }

    // ======== GAME OVER ========
    void updateGameOverScreen(const Uint8* keys, bool&) {
        static bool upWas2 = false, downWas2 = false, enterWas2 = false;
        bool upNow2 = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
        bool downNow2 = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
        bool enterNow2 = keys[SDL_SCANCODE_RETURN];
        if (upNow2 && !upWas2 && menuSelection > 0)   { menuSelection--; audio.sndMenuMove(); }
        if (downNow2 && !downWas2 && menuSelection < 1) { menuSelection++; audio.sndMenuMove(); }
        if (enterNow2 && !enterWas2) {
            audio.sndMenuConfirm();
            if (menuSelection == 0) {
                // PLAY AGAIN: restart current chapter
                bool wasNormal = isNormalPlay;
                resetGame();
                atStartScreen = false; atChapterSelect = false;
                isNormalPlay = wasNormal;
                alienMgr.applyChapterConfig(chapterMgr.getConfig());
                bulletMgr.updateParams(0);
                shockwaveMgr.updateParams(0);
            } else {
                // BACK TO MAIN MENU
                resetGame(); atStartScreen = true;
            }
        }
        upWas2 = upNow2; downWas2 = downNow2; enterWas2 = enterNow2;
        particleMgr.update();
        particleMgr.removeInactive();
    }

    void drawGameOverScreen() {
        SDL_Renderer* r = renderer.get();
        UIRenderer::drawHalfTransparentOverlay(r, 200);
        ArtFX::BlendGuard guard(r);
        // 墨玻璃面板 + 绯红细边（失败 = danger；暖色只留给下方选中项）。
        uistyle::panel(r, 142, 116, 516, 300, uistyle::C{150, 56, 64}, 240);
        ArtFX::bracket(r, 134, 108, 532, 316, 16,
                       uistyle::DANGER.r, uistyle::DANGER.g, uistyle::DANGER.b, 155);
        uistyle::title(r, font, "GAME OVER", 140, 4, uistyle::DANGER_HI);
        uistyle::line(r, CENTER_X - 160, 186, CENTER_X + 160, 186, uistyle::C{168, 62, 68}, 175);
        uistyle::fill(r, CENTER_X - 4, 184, 8, 4, uistyle::DANGER_HI, 210);
        char buf[32];
        snprintf(buf, sizeof(buf), "SCORE:%-4d", score);
        int scoreW = (int)strlen(buf) * 6 * 3;
        font.drawStringColor(r, buf, CENTER_X - scoreW/2 + 2, 219, 3, 4, 8, 14, 190);
        font.drawStringColor(r, buf, CENTER_X - scoreW/2, 216, 3,
                             uistyle::TEXT_HI.r, uistyle::TEXT_HI.g, uistyle::TEXT_HI.b, 255);
        const char* items[2] = {"PLAY AGAIN", "BACK TO MAIN MENU"};
        const int MENU_Y0 = 312;
        for (int i = 0; i < 2; ++i) {
            int itemW = (int)strlen(items[i]) * 6 * 3;
            int itemX = CENTER_X - itemW / 2;
            int itemY = MENU_Y0 + i * 60;
            bool sel = i == menuSelection;
            if (sel) {
                uistyle::selection(r, itemX - 34, itemY - 7, itemW + 68, 36);
                font.drawStringColor(r, items[i], itemX, itemY, 3,
                                     uistyle::AMBER_HI.r, uistyle::AMBER_HI.g,
                                     uistyle::AMBER_HI.b, 255);
                UIRenderer::drawMenuCursor(r, itemX - 20, itemY + 11, 8);
                UIRenderer::drawMenuUnderline(r, itemX, itemY + 24, itemW);
            } else {
                font.drawStringColor(r, items[i], itemX, itemY, 3, 176, 196, 210, 235);
            }
        }
        uistyle::hint(r, font, "W/S:SELECT   ENTER:CONFIRM", 474);
    }

    // ======== MISSION COMPLETE ========
    void updateMissionComplete(const Uint8* keys) {
        bool enterNow = keys[SDL_SCANCODE_RETURN];
        static bool entWas = false;
        if (enterNow && !entWas) { audio.sndMenuConfirm(); resetGame(); atStartScreen = true; }
        entWas = enterNow;
    }

    void drawMissionComplete() {
        SDL_Renderer* r = renderer.get();
        int fadeAlpha = defeatFadeTimer * 3;
        if (fadeAlpha > 220) fadeAlpha = 220;
        {
            ArtFX::BlendGuard guard(r);
            uistyle::fill(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, uistyle::C{2, 4, 8}, fadeAlpha);
        }
        if (fadeAlpha > 160) {
            ArtFX::BlendGuard guard(r);
            // 墨玻璃面板 + 薄荷（完成/成功）细边；标题冰白、选择项琥珀。
            uistyle::panel(r, 146, 118, 508, 314, uistyle::MINT, 240);
            ArtFX::bracket(r, 138, 110, 524, 330, 18,
                           uistyle::MINT.r, uistyle::MINT.g, uistyle::MINT.b, 135);
            uistyle::title(r, font, "MISSION COMPLETE", 148, 3);
            uistyle::rule(r, CENTER_X, 192, 160, uistyle::MINT, 170, true);
            char scoreBuf[48];
            snprintf(scoreBuf, sizeof(scoreBuf), "SCORE %-4d", score);
            int sw = (int)strlen(scoreBuf) * 6 * 2;
            font.drawStringColor(r, scoreBuf, CENTER_X - sw / 2, 238, 2,
                                 uistyle::TEXT_HI.r, uistyle::TEXT_HI.g, uistyle::TEXT_HI.b, 250);
            const int MENU_Y = 300, MENU_GAP = 44;
            // 第四章是当前可玩章节的终点：不再显示 NEXT CHAPTER（Ch5 仍是占位）。
            bool atLastChapter = chapterMgr.getCurrentIndex() >= 3;
            const char* items[2] = { atLastChapter ? "RETURN TO MAIN MENU" : "NEXT CHAPTER",
                                     atLastChapter ? "EXIT" : "BACK TO MAIN MENU" };
            for (int i = 0; i < 2; ++i) {
                int iy = MENU_Y + i * MENU_GAP;
                bool sel = i == mcMenuSelection;
                int itemW = (int)strlen(items[i]) * 6 * 2;
                int ix = CENTER_X - itemW / 2;
                if (sel) {
                    uistyle::selection(r, ix - 28, iy - 7, itemW + 56, 34);
                    font.drawStringColor(r, items[i], ix, iy, 2,
                                         uistyle::AMBER_HI.r, uistyle::AMBER_HI.g,
                                         uistyle::AMBER_HI.b, 255);
                    UIRenderer::drawMenuCursor(r, ix - 20, iy + 9, 8);
                    UIRenderer::drawMenuUnderline(r, ix, iy + 20, itemW);
                } else {
                    font.drawStringColor(r, items[i], ix, iy, 2, 176, 196, 210, 235);
                }
            }
            uistyle::hint(r, font, "W/S:SELECT   ENTER:CONFIRM", 402, uistyle::DIM, 225, false);
        }
    }

    // ======== NARRATION ========
    void startChapterNarration() {
        narration.reset();
        lastNarrationPage = -1;   // first page will trigger its voice clip
        int ch = chapterMgr.getCurrentIndex();
        switch (ch) {
            case 0:
                narration.queue("Stellar Calendar 24th.\nIn the deep space.\nThe \"Life\" base.");
                narration.queue("Martha aces her final test.\nShe's now a member of \"Huntress\".");
                narration.queue("When she is just off the plane.\nHeading for the rest area.\nAnnouncement sounds.");
                narration.queue("Tower: \"Hostile objects approaching!\nAll fighters scramble!\"");
                narration.queue("\"Repeat: Scramble! Scramble!\"");
                narration.queue("At the same moment,\na series of massive explosions behind her.\nShe turns --");
                narration.queue("All fighters become wreckage...");
                narration.queue("Martha runs back to the hangar.\nOnly one old trainer left.");
                narration.queue("Into the cockpit. Engines up.\nShe reports:\n\"I'm taking off. Flight code:21395\"");
                narration.queue("No response from the tower.\nOnly a sharp, harsh noise.");
                narration.queue("Martha heads into space.\nAgain and alone.");
                break;
            case 1:
                narration.queue("A hard-won victory. But the cost is plain.\nThe \"Life\" base lies scarred and broken.\nRepairs will take weeks.");
                narration.queue("The shockwave defense system,\npushed far beyond its limits,\nneeds a full overhaul\nbefore it can fire again.");
                narration.queue("The base's long-range comms array\nis destroyed.\nMartha must fly to the\n\"Moonwell\" R&D center,\nwith Bryssa in her backseat,\nto bring home new equipment.");
                narration.queue("Ally enters its standby mode.\nBryssa, exhausted, drifts off.\nThe old trainer's engine hums\na tired, weary vibration.");
                narration.queue("Space is terribly quiet...");
                narration.queue("......");
                narration.queue("............");
                narration.queue("After an eternity in the void,\nthe R&D center finally\ndrifts into Martha's comms range.");
                narration.queue("Martha opens the channel.\n\"Moonwell, Moonwell, this is Martha\nfrom \'Life\' base. Flight code 21395.\"");
                narration.queue("\"......\"");
                narration.queue("Silence.");
                narration.queue("\"Moonwell, Moonwell, 21395.\nRequesting landing clearance.\"");
                narration.queue("\"......\"");
                narration.queue("Nothing but still silence.");
                narration.queue("Martha has already flown to the center's gate.\nA massive vacuum door blocks her way.");
                break;
            case 2:
                narration.queue("CHAPTER 3 -- THE GLASS PALACE");
                // v1.2.31.2：第二章结尾过场改为纯画面叙事，解释说明整体移到本章开头。
                // 文风模仿前两章开场：先讲上一章发生了什么、结果如何，再落到本章起点。
                narration.queue("Aggregatrix fell.\nThe lab went quiet.\nThe comms array stood untouched.\nIts lights were green.\nTwo ships blinked their lights.");
                narration.queue("The mission looked done.\nFor a moment, nothing moved.\nThen the green lights flickered.\nDust lifted off the floor.\nThe light began to bend.");
                narration.queue("The dead core folded in on itself.\nA black hole opened at its center.\nSmall. Then it began to pull.");
                narration.queue("Two ships turned for the exit.\nMartha gave the engines full thrust.\nBryssa's engine coughed and died.");
                narration.queue("Martha threw her a tow line.\nIt caught. It held.\nThen it snapped.\nMartha reached back for her.\nThe trainer blinked its lights.\nThen the black hole swallowed her.");
                narration.queue("The well closed.\nWhen it was gone, the array\nwas still there. Intact.");
                narration.queue("Martha brought it home.\nShe came back alone.\nThe silver bell under her seat\nstayed silent all the way back.\nMoonwell mission: complete.\nAt a cost.");
                narration.queue("Unknown time. Unknown place.");
                narration.queue("Bryssa wakes in the wreck\nof her trainer.\nBlack glass. A palace with no doors.");
                narration.queue("Her energy is being drained,\none shard at a time.");
                narration.queue("Find the shards. Find the way out.");
                break;
            case 3:
                narration.queue("CHAPTER 4 -- THE NEST");
                narration.queue("The comms array came home.\nBryssa did not.");
                narration.queue("Three days later, it caught a signal:\nshockwaves, carrying a trainer's frequency.");
                narration.queue("A hollow planet. A fortress.\nThe Nest.");
                narration.queue("Three fighters. One way in.\nFind her. Bring her home.");
                break;
            case 4:
                narration.queue("CHAPTER 5 -- TO BE CONTINUED");
                narration.queue("The swarm is still out there.");
                narration.queue("Huntress will fly again.");
                break;
        }
        narration.start();
        inNarration = true;
    }

    void updateNarration(const Uint8* keys) {
        bool enterNow = keys[SDL_SCANCODE_RETURN];
        narration.update(enterNow);
        int cticks = narration.popTicks();
        while (cticks-- > 0) audio.sndTeletype();
        // Voice hook: play the dubbed clip when the page changes
        int page = narration.getCurLine();
        if (page >= 0 && page != lastNarrationPage) {
            lastNarrationPage = page;
            const std::string& raw = narration.currentRawText();
            if (!raw.empty()) playVoiceForText(raw);
        }
        if (!narration.isActive()) {
            if (lastNarrationPage >= 0) { lastNarrationPage = -1; audio.stopVoice(); }
            inNarration = false;
        }
        if (background) background->update();
        if (sideBg) sideBg->update();
    }

    void drawNarrationFrame() {
        SDL_Renderer* r = renderer.get();
        renderer.setColor(0, 0, 0);
        renderer.clear();
        if (background) background->drawStarsFullscreen(r);
        // 轻压暗星场：让墨玻璃旁白面板与冰白正文成为视觉焦点（Ch2 式宁静深空）。
        uistyle::scrim(r, 64);
        narration.draw(r, font);
        uistyle::hint(r, font, "ENTER : CONTINUE", WIN_HEIGHT - 42);
    }

};
