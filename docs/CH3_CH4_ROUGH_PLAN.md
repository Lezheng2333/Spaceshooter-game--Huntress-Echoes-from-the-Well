# 第三、四章「粗略版本」实现合同（Ch3 / Ch4 rough build contract）

> **2026-12-15 v1.3.0/1.3.1 更新（Ch3 部分已被重制取代）**：本合同的 **Chapter 3 部分已由 v1.3.0「Eastern Palace 1:1 重制」取代**（21 间房 / 棱镜炮 / 镜之布莱萨 / 19s 过场 / 5 页收束旁白）；旧的 3×3 镜宫、三锁门、Carceratrix、宫殿瓦解、`ch3/ch3_glass_palace.h` 旧 1952 行 API 均为历史，不再作为实现依据。当前 Ch3 合同见 `docs/CH3_EASTERN_PALACE_REFERENCE.md` 与 `docs/CH3_EASTERN_PALACE_REMAKE.md`；当前源码在 `ch3/`（`ch3_types.h`、`ch3_rooms.h`、`ch3_glass_palace.h(+_explore/_boss.inc)`、`ch3_art.h`、`ch3_paint.h`、`ch3_cinema.h`、`ch3_audio.h`、`ch3_map.h`）。**Chapter 4 部分仍然有效**（`ch4/ch4_nest.h` rough 版、`startCh4Epilogue()`、Ch4→Ch5 占位规则不变；Ch4 的实现/接线仍按本合同 §2–§8）；本合同 §6 关于"Ch3/Ch4 开场与归航过场由 Game 旁白负责"对 Ch4 仍成立，对 Ch3 已由 `startChapterNarration()` case 2（12 页，未改）+ 5 页 `startCh3Epilogue()` 承担。以下原文保留作历史合同与 Ch4 合同。
>
> **2026-12-15 衔接说明（v1.2.31.2）**：第二章结尾过场已改为**纯画面自动播放**（4680 帧 = 78.0s，无台词/字幕/画面文字；见 `docs/CH2_ENDING_CUTSCENE.md`）。原 Ch2 5 页结局旁白（`startCh2Epilogue()`）已删除，整体并入**第三章开场 12 页旁白**（`game.h::startChapterNarration()` 的 `case 2`，见 `docs/CH3_OPENING_NARRATION_DRAFT.md`）。本合同的 Ch3 剧情前提（§5：Bryssa 在镜宫/教练机残骸中醒来、收碎片、三锁门、Carceratrix、宫殿瓦解）与"开场/归航过场由 Game 旁白负责"（§6）**仍然成立、无需改动**；以下原文保留作历史合同。
>
> 本文件是给实现者的工程合同。目标：在不改动现有 `game.h` / `main.cpp` / `Makefile` /
> `ch1/` `ch2/` 任何文件的前提下，新增两个**自包含**章节模块头文件；由主整合者
> （root）负责接入 Game 状态机、章节选择、旁白、存档与 QA。
>
> 玩家可见文本一律用**英文**（游戏现有台词/旁白全部是英文），文本风格参考现有
> `dialogueSys.queueDialogue("Bryssa", "...")` / `narration.queue("...")`。
> 剧情依据：`story/故事小说扩写/03_剧情脚本_井中之声.md`（第三章 1954–2800 行附近；
> 第四章 2805–4024 行附近），英文台词建议见附录 A（4333–4398 行）。

---

## 0. 目标与非目标

**目标（粗略但完整可通关）**
- 每个章节从开场演出到结尾演出完整可玩，5–10 分钟流程。
- 有独特玩法、有敌人、有 Boss、有台词、有失败/重来机制、有 HUD。
- 所有可变状态都能存档往返（暂停存档 → 读档回到同一帧）。
- 纯代码绘制（无外部图片/音频资源），60 FPS 固定步长，800×600 画布。

**非目标（不要做）**
- 不做像素级美术打磨、不做配乐新曲、不做语音、不做完全版关卡量。
- 不新增图片文件、不新增音频文件、不改 `AudioEngine`。
- 不引入 Game 依赖、不改动任何既有文件；只新建自己的模块头文件（和临时测试文件）。

---

## 1. 允许新建/修改的文件

只允许新建：

| 文件 | 说明 |
|---|---|
| `v2.0.0/multiple code files/ch3/ch3_glass_palace.h` | 第三章模块（class `Ch3GlassPalace`） |
| `v2.0.0/multiple code files/ch4/ch4_nest.h` | 第四章模块（class `Ch4Nest`） |
| `tests/ch3_smoke.cpp` / `tests/ch4_smoke.cpp` | 你自己的独立冒烟测试（仓库根目录 tests/，可保留） |

**禁止修改**：`game.h`、`main.cpp`、`Makefile`、`chapter_manager.h`、`types.h`、
`save_system.h`、`player.h`、`ship_art.h`、`audio.h`、`ch1/**`、`ch2/**`、
`story/**`、`docs/**` 以及仓库中任何既有文件。

头文件 include 约定（参考 `ch2/ch2_boss.h` 顶部）：模块位于子目录，用相对路径：
```cpp
#pragma once
#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "../constants.h"   // WIN_WIDTH / WIN_HEIGHT / CENTER_X
#include "../types.h"
#include "../font.h"
#include "../renderer.h"
#include "../particles.h"
#include "../audio.h"
#include "../dialogue.h"
#include "../floating_text.h"
#include "../art_fx.h"
#include "../ch2/ch2_hud.h"  // 可选：复用 HUDBase 的画法
#include "../ship_art.h"     // 仅 Ch4 需要（也可自己画）
```
全部实现内联在头文件中；类名固定。

---

## 2. 类接口（必须逐字实现，供 Game 整合）

```cpp
class Ch3GlassPalace {
public:
    Ch3GlassPalace();
    void reset();                                  // 从章节开头重新开始（Game 调）
    void update(const Uint8* keys, AudioEngine& audio, ParticleManager& pm,
                DialogueSystem& dlg, FloatingTextManager& ft);
    void draw(SDL_Renderer* r, const Font& font) const;   // 只读状态，可重复调用
    template <class Ar> void visit(Ar& ar);        // 全部可变状态（暂停存档用）
    bool isFinished() const;                       // 结尾演出播完 → Game 播放收束旁白
    bool consumeAutoSaveRequest();                 // 需要写 AUTO 存档时返回 true 并清零
    int  getPhase() const;                         // 调试/自检用
};
```
`Ch4Nest` 同上（类名 `Ch4Nest`）。

约定：
- `update` 只负责模块内部逻辑；**不要**调用 `dlg.update()`、`pm.update()`、
  `ft.update()`（Game 每帧统一推进），也不要自己处理 ESC 暂停（Game 负责）。
- `draw` 不得修改成员状态（暂停时 Game 会反复重绘同一帧）；所有动画由 `update`
  里递增的计时器驱动，绘制只用确定性函数（不要用 `rand()` 决定绘制形状）。
- `update` 里可以用 `rand()` 生成粒子/弹道；允许与现有游戏一致的非确定性。
- 文本：调用 `dlg.queueDialogue("Bryssa", "...")` 后再 `dlg.start()`；用 `dlg.isActive()`
  避免在对话未结束时插新台词。角色名沿用游戏：`"Martha"`、`"Bryssa"`、
  `"Ally (ai copilot)"`、`"Vera"`、`"Nora"`、`"Oren"`。
- 音效：只调 `AudioEngine` 已有 `snd*` 方法（列表见 §7）。
- 画面崩溃兜底：任何状态都必须能推进（计时器/保底条件），不能出现无法通关的软锁。
- 玩家死亡：模块内部处理（复活到自己最近的检查点/房间入口，弹一句台词），
  **不要**设置 Game 的 gameOver。
- 章节结束：`isFinished()` 变为 true 后，模块仍应可绘制最后一帧（Game 可能再画几帧）。

---

## 3. 存档契约（重要）

- 所有可变状态（计时器、阶段、位置、HP、收集品、开关、敌人/子弹数组、
  一次性台词标记、检查点、RNG 种子等）都必须是成员变量，并在 `visit` 中按固定顺序
  序列化。读档后必须能继续玩。
- 序列化 API（见 `save_system.h` 的 `SaveArchive`）：
  `ar.ioNum(int/double/float...)`、`ar.ioBool(bool)`、`ar.ioEnum(enum)`、
  `ar.ioVecNum(std::vector<POD>)`、`ar.ioVecObj(std::vector<T>)`（T 需实现 `visit`）。
  `std::string` 尽量不用作状态；必须用时用 `ar.ioStr`。
- 枚举用 `ar.ioEnum`；结构体（敌人/子弹）用自己的 `template<class Ar> void visit(Ar&)`。
- 不要序列化指针、SDL 资源、`std::vector` 的容量/capacity。
- 数组场景建议有确定性的 `reset()` 全量初始化，保证读档后绘制一致。
- 不要新增静态可变全局变量（QA 会检查读档帧像素一致）。

---

## 4. 游戏环境事实（写代码前必须知道）

- 固定 60 FPS；每帧调用一次 `update(keys, ...)`，然后 `draw(renderer, font)`。
- `keys` 是 `SDL_GetKeyboardState(NULL)` 的 `const Uint8*`，用 `SDL_SCANCODE_*` 下标。
- 画布 800×600，左上角原点；文字用 `font.drawString(r,"TEXT",x,y,scale)` 或
  `drawStringColor(r,text,x,y,scale,R,G,B,A)`；像素字体大写字母较窄，小写可用。
- 绘制工具：`ArtFX::BlendGuard`（RAII 开 alpha）、`ArtFX::fillPoly`（≤32 点扫描线填充）、
  `ArtFX::glowLine`、`ArtFX::starGlint`、`ArtFX::techPanel`、`ArtFX::bracket`、
  `ArtFX::hash01(int)` 确定性哈希；`HUDBase::techPanel/drawScore/drawHPHearts/
  drawEnergyBar/drawBossBar` 可直接复用（注意 `drawHPHearts` 签名是 double hp）。
- 不要在模块里创建窗口/纹理；只画到传入的 `SDL_Renderer*`。
- 中文注释可以；界面文字必须英文。

---

## 5. 第三章《镜宫 THE GLASS PALACE》粗略版规格

剧情：布丽莎（Bryssa）在镜宫迷宫中醒来（教练机坠毁），徒步探索、轻战斗、轻解谜，
收集能量碎片（每拾取一枚恢复能量并释放全屏冲击波——第四章玛莎收到的信号），
最终在心之穹顶与 **Carceratrix** 战斗，胜利后宫殿瓦解，白光中玛莎出现。

**视角**：垂直俯视（top-down），一屏一房间（参考初代塞尔达），房间之间通过门切换，
无卷屏。整个章节 6–10 个房间即可（例如 4 列×3 行网格中挑选固定布局）。

**必须实现的流程/状态机（建议）**
1. `INTRO`（约 3 秒）：黑玻璃墙前教练机残骸，Bryssa 从座舱爬出；2–4 句台词
   （可用 3-01 台词）。结束后进入 `EXPLORE`。
2. `EXPLORE`：WASD 八方向步行（速度约 2.2 px/帧），房间边界墙碰撞；门在房间
   上下左右边缘，走入门口切到相邻房间（有短暂淡入）。房间内可放 0–2 个能量小怪。
3. 玩家武器：脉冲手枪（Space 连发，伤害低，短冷却 ~12 帧），可眩晕小怪。
   玩家 HP 用 3 颗心（或 6 格能量）；受击掉 1，无敌帧 60；归零 → 回到本房间入口复活，
   台词提示，敌人重置。
4. 收集 **3 枚能量碎片**（青色，漂浮旋转；分放在 3 个不同房间，其中一间有简单机关）。
   每拾取一枚：+1 HP（上限 3）、全屏青色冲击波（清屏/眩晕范围内敌人）、
   镜头震动、台词、播放 `sndShockwave`。碎片收集数显示在 HUD。
5. **解谜**：集齐 3 枚碎片后，中央房间的「三锁门」三枚锁依次点亮，门开 →
   进入最终房间 `BOSS`。（可加一个重力井房间：一块区域持续把玩家往中心拉，
   作为轻解谜/危险房；不做也行，但建议有一个环境机制。）
6. `BOSS`：Carceratrix——镜宫守卫，白/青玻璃核心 + 环绕碎片 + 环形护罩。
   - 玩家有 **防御反击**：按住 Shift 展开脉冲护罩（吸收/抵消子弹，缓慢消耗能量）；
     护罩吸收 ≥N 发子弹或按住 ≥X 帧后充满，「松开 Shift」释放反击冲击（对 Boss 大伤害）。
   - Boss 三招循环（简单即可）：环形扩散弹、瞄准三连点射、旋转激光扫过；
     血条 100–150。不要做成纯站桩。
   - Boss 死亡演出：玻璃裂纹扩散、碎片爆散、白线从核心裂开、全屏白闪。
7. `ENDING`（约 4–6 秒）：宫殿瓦解（墙体倾斜、玻璃雨、白色光缝），
   玛莎的声音从白线另一侧传来（2–3 句台词），白光吞没画面后 `isFinished()=true`。

**美术建议（全部程序绘制）**
- 镜宫房间：近黑玻璃墙（深蓝黑底 + 反光斜线 + 网格地板 + 冷青色边缘光），
  每间房布局不同（柱子/断墙/平台），但碰撞只需矩形墙。
- Bryssa 俯视小人：约 18×18 px 的像素小宇航员（头盔白点、肩甲、背包、手持脉冲枪），
  朝移动方向轻微转向即可，不用复杂动画；走路时小步摆动。
- 小怪：能量构装体（青色菱形/八边形，追踪或漂浮射击）。
- 碎片：青色发光多边形 + 旋转外环 + 拾取闪光。
- Boss：白玻璃核心（多层多边形）+ 4–8 片环绕碎镜 + 冲击环。
- HUD：左下或左上画 3 心 + 碎片 0/3 + 提示；房间切换时画 1 秒房间名（可选）。
- 屏幕震动：模块内部维护 `shakeX/shakeY`，在 `draw` 内作用于所有绘制坐标
  （建议 draw 开头算偏移，所有坐标 + 偏移；或用 `SDL_RenderSetViewport` 不推荐）。

---

## 6. 第四章《万殖之巢 THE NEST》粗略版规格

剧情：玛莎带通讯设备回基地 → 三天后收到冲击波信号（含教练机频段）→
女猎小队三人（薇拉 Vera / 诺拉 Nora / 玛莎 Martha）突入万殖之巢。
纵版射击（从下往上），沿途 3 个中 Boss（各带检查点），然后万殖之母 Proliferatrix
（打到 1/3 血逃走），最后是核心井室的黑洞巨壳 Boss；击碎后救出布丽莎，
巢穴开始爆炸，90 秒限时逃亡，冲出后回基地。（开场/归航过场由 Game 旁白负责，
模块只做从「进入堡垒」到「逃出堡垒」的玩法段。）

**视角**：纵版射击（参考雷霆战机）：玩家在画面下方，敌人从上方压下来，
背景是堡垒内部通道/熔炉/教堂/核心井室，持续向上滚动。

**必须实现的流程/状态机（建议）**
1. `INTRO`（约 3 秒）：三机编队飞入，Vera/Nora/玛莎无线电台词；进入第一波。
2. `ZONE1`（喉咙）：杂兵波次（能量体菱形/环状敌人），弹幕简单；持续约 20–30 秒；
   Boss **Fornax 熔炉**（旋转火柱 + 瞄准弹 + 核心弱点），击破 → `CHECKPOINT 1`。
3. `ZONE2`（教堂）：音波敌人，Boss **Chorus 唱诗班**（扩张音波环带缺口、
   管风琴激光线），击破 → `CHECKPOINT 2`。
4. `ZONE3`（核心门）：重装敌人，Boss **Portcullis 闸门**（三道锁链/网格激光，
   需要打掉 3 个锁芯），击破 → `CHECKPOINT 3`。
5. `PROLIFERATRIX`：万殖之母本体（大型多环弹幕 Boss）。
   - HP 打到 1/3 时强制转阶段：她撕开空间逃走、台词，玩家无法击杀 → 进 `WELL`。
6. `WELL`（井壳 Boss）：房间中央小型黑洞 + 4 个能量环（潮汐环）围绕。
   - 打掉 4 个环（每环独立 HP/弱点）→ 接缝打开 → 攻击井壳核心 → 核心裂开。
   - 不是纯数值墙：环被击破时会有布丽莎抵抗的白色闪光/台词（可只用 1–2 句）。
   - 核心碎裂演出：黑洞像玻璃球一样裂纹扩散、爆碎；白光中布丽莎的教练机出现。
7. `RESCUE`（约 5 秒过场）：布丽莎奄奄一息（台词 2–4 句），
   巢穴警报、红光照亮，倒计时开始。
8. `ESCAPE`（90 秒限时）：画面快速向上滚动，走廊坍塌：掉落碎块/激光/闭合门障碍；
   玩家躲障碍向上飞，顶部有出口；倒计时 HUD。撞障碍 -1 HP；HP 归零 → 回到
   ESCAPE 起点（保持计时器重来或从检查点 3 重开，二选一，别软锁）。
   逃出（计时结束或到达出口）→ `isFinished()=true`。
9. 检查点：每击破一个中 Boss 显示 "CHECKPOINT REACHED" 并调用
   `autoSaveRequest = true`（Game 会写入 AUTO 存档槽）。玩家 HP 在检查点回满。

**玩法数值（可调）**
- 玩家：WASD 移动（速度 5 px/帧），Space 射击（侧滚/纵版恒速弹），
  HP 5 点（5 颗心），受击无敌 90 帧；不用现有 `Ch2PulseSystem` 也能玩，
  但可以给一个简化版脉冲（Shift 清弹，15 秒充能）增强手感——自行决定。
- 自机子弹：单发/双发，伤害 1，射速 ~8 帧；敌弹速度 2–4 px/帧。
- 自机绘制：**不要**直接用 `ShipArt::paintNightElf`（那是侧视，机头朝右）。
  在本模块内自己画一个「俯视机头朝上」的暗夜精灵剪影：中央白机身 + 大后掠翼 +
  翼尖双发蓝光 + 金色线条，约 30×36 px，机头朝上；引擎尾焰随移动/射击闪烁。
- 三机编队/僚机：可用两架小飞机（薇拉长戟、诺拉风筝）在两侧自动跟随、偶尔开火，
  纯演出即可（不用做 AI 队友伤害计算）。
- 背景（程序绘制）：喉咙=暗红肉壁/能量管道；熔炉=橙色炉膛+火焰粒子；
  教堂=拱形白色/青色玻璃与音波环；核心井室=球形空间+黑洞。用视差层实现向上滚动。

**HUD**：右上 HP（5 心）、左下或顶部 BOSS 血条、检查点提示、逃脱倒计时。
可以复用 `HUDBase`（`drawHPHearts` / `drawBossBar`）。

---

## 7. 可用音效（AudioEngine 现有方法，直接调用）

`sndHit sndExplosionSmall sndExplosionBig sndShoot sndEnemyShoot sndPlayerHit
sndShockwave sndShockwaveHit sndBossHit sndBossEntrance sndBossEnrage
sndVillainTalk sndAllyTalk sndMarthaTalk sndBryssaTalk sndSystemTalk sndTowerTalk
sndMoonwellTalk sndTeletype sndTripleOn sndTripleCountdown sndCrystalCrush
sndShieldHit sndAbsorbCharge sndAlienWarp sndAlienEscape sndWardenBurst
sndWardenAim sndWardenSpiral sndAggregatrixScanStart sndAggregatrixLock
sndAggregatrixLaser sndAggregatrixSplit sndAggregatrixCollapse sndTransitionSwell
sndUpgradeStart sndUpgradeCharge sndUpgradeBurst sndUpgradeComplete
sndSphereAppear sndSphereActivateTick sndSphereLockOn sndSphereCrystalHit
sndGhostDrift sndGhostVanish sndDebrisLand sndDebrisRumble sndShardLaunch
sndShardSwarm sndBaseDamage sndShake sndMenuMove sndMenuConfirm sndMenuDenied`

---

## 8. 独立测试要求（必须做）

在仓库根目录 `tests/` 下写一个独立冒烟测试（例：`tests/ch3_smoke.cpp`），包含：

1. `SDL_Init(SDL_INIT_VIDEO)` + `SDL_CreateWindow(..., SDL_WINDOW_HIDDEN)` +
   `SDL_CreateRenderer(...)` + `Font font;`；`SDL_VIDEODRIVER=dummy` 可无头跑。
2. 实例化模块，模拟 N 帧（例如 60×60×20 = 72000 帧）：
   - 用脚本化按键（自动移动/射击/Shift）驱动 `update`；
   - 每帧 `draw`（或每 10 帧一次）确保不崩溃、无空指针；
   - 断言能在有限帧内到达 `isFinished()`（必要时给模块加一个 QA 用 `skipToBoss()`
     或 `debugFinish()` 公共方法，但正常流程也要能通关一次）。
3. 存档往返：`SaveArchive wa(true); mod.visit(wa);` → 新实例 `SaveArchive ra(false);
   ra.buf = wa.buf; mod2.visit(ra); mod2 = ...` 后对比关键字段（阶段、HP、房间、帧数），
   并各跑几帧确认不崩。
4. 打印 `PASS/FAIL` 与关键指标（到达阶段、帧数、剩余 HP），失败返回非 0。

编译/运行命令（在仓库根目录）：
```bash
clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -D_THREAD_SAFE tests/ch3_smoke.cpp -o /tmp/ch3_smoke -L/opt/homebrew/lib -lSDL2
SDL_VIDEODRIVER=dummy /tmp/ch3_smoke   # 退出码 0 = PASS
```
要求最终 `clang++ -fsyntax-only` 和上述运行都通过。

---

## 9. 交付报告格式（完成后发给主整合者）

- 新建文件绝对路径 + 行数。
- 类接口最终签名（若与合同有偏差必须说明原因）。
- 状态机阶段列表与关键常量。
- 原生测试命令与输出（PASS 证据）。
- 已知限制/未实现内容（哪些是"粗略"占位）。
- 接入时 Game 需要调用的方法与注意事项（例如 reset 时机、autoSave 请求）。
