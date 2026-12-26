#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include "types.h"
#include "constants.h"
#include "font.h"
#include "renderer.h"
#include "audio.h"
#include "floating_text.h"
#include "dialogue.h"
#include "narration.h"
#include "particles.h"
#include "aim_assist.h"
#include "player.h"
#include "bullets.h"
#include "ch1/ch1_shockwave.h"
#include "ch1/ch1_aliens.h"
#include "ch1/ch1_boss.h"
#include "ch1/ch1_background.h"
#include "ch2/ch2_sphere_boss.h"
#include "ch2/ch2_background.h"
#include "ch2/ch2_shooter_base.h"
#include "ch2/ch2_hud.h"
#include "ch2/ch2_danmaku.h"
#include "ch2/ch2_aliens.h"
#include "ch2/ch2_skill_orb.h"
#include "ch2/ch2_pulse.h"
#include "ch2/ch2_gate.h"
#include "ch2/ch2_airlock.h"
#include "ch2/ch2_lab.h"
#include "ch2/ch2_boss.h"
#include "ch2/ch2_wingman.h"
#include "ch2/ch2_ending.h"
#include "ch3/ch3_glass_palace.h"
#include "ch4/ch4_nest.h"
#include "chapter_manager.h"
#include "ui.h"
#include "game.h"

// ============== MAIN ==============
int main(int argc, char** argv) {
    srand((unsigned)time(nullptr));

    // 开发用开关（不影响正常游玩）：
    //   --test      主菜单显示隐藏的 TEST 入口（[DORMANT] 测试模式）
    //   --selftest  存档/读档自检后退出（无窗口，返回 0=PASS）
    //   --mknodes   生成/刷新节点存档到 saves/（Ch1–Ch3；n35 = 第三章迷宫门口入口）
    //   --cutscene-qa [outdir] [frames]  第二章结尾过场审片截图
    //   --cutscene-audio [out.wav]       离线渲染过场完整混音（T_DONE = 4680 帧 = 78.0s）
    bool devMode = false, selfTest = false, mkNodes = false;
    bool cutsceneQa = false;
    bool cutsceneAudioDump = false;
    const char* qaOutWav = "/tmp/sfss_cutscene_audio.wav";
    const char* qaOutDir = "/tmp/sfss_cutscene_qa";
    const char* qaFrames = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--test") == 0) devMode = true;
        else if (strcmp(argv[i], "--selftest") == 0) selfTest = true;
        else if (strcmp(argv[i], "--mknodes") == 0) mkNodes = true;
        else if (strcmp(argv[i], "--cutscene-audio") == 0) {
            cutsceneAudioDump = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') qaOutWav = argv[++i];
        }
        else if (strcmp(argv[i], "--cutscene-qa") == 0) {
            cutsceneQa = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') qaOutDir = argv[++i];
            if (i + 1 < argc && argv[i + 1][0] != '-') qaFrames = argv[++i];
        }
    }
    // 自检把存档目录重定向到临时目录，避免覆盖玩家真实存档
    if (selfTest) setenv("HUNTRESS_SAVE_DIR", "/tmp/sfss_selftest", 1);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        SDL_Log("SDL_Init Error: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(GAME_TITLE,
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          WIN_WIDTH, WIN_HEIGHT,
                                          (selfTest || mkNodes || cutsceneQa || cutsceneAudioDump) ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN);
    if (!window) { SDL_Quit(); return 1; }

    Renderer renderer(window);
    AudioEngine audio;
    Game game(renderer, audio, window, devMode);

    int rc = 0;
    if (selfTest) rc = game.runSelfTest();
    else if (mkNodes) rc = game.generateNodeSaves(SaveSystem::baseDir());
    else if (cutsceneQa) rc = game.runCutsceneQa(qaOutDir, qaFrames);
    else if (cutsceneAudioDump) rc = audio.renderCutsceneToWav(qaOutWav, Ch2EndingCutscene::T_DONE) ? 0 : 1;
    else game.run();

    SDL_DestroyWindow(window);
    SDL_Quit();
    return rc;
}
