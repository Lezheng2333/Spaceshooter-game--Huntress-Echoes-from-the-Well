# 第二章结尾过场：胜利的寂静 · 井种 · 失去 · 归航（v1.2.31.2 纯画面重制）

> 实现文件：`v2.0.0/multiple code files/ch2/ch2_ending.h`（class `Ch2EndingCutscene`，3648 行）
> 后处理库：`v2.0.0/multiple code files/ch2/ch2_ending_fx.h`（namespace `Ch2EndFX`，850 行；v1.2.31.1 → v1.2.31.2 **API 未变**）
> 配乐引擎：`v2.0.0/multiple code files/ch2/ch2_cutscene_audio.h`（class `Ch2CutsceneAudio`，494 行，**8 场景**无缝循环）
> 接入：`game.h` 的 `C2_ENDING` / `C2_ENDED` 流程段、`drawCh2EndingFrame()`、`updateCh2Boss` 的 `bossHandoff` 分支；
> `audio.h` 的 `MUSIC_CUTSCENE` 模式（`setCutsceneMusic` / `setCutsceneScene(0..7)`）+ 立体声输出总线
> 僚机：`v2.0.0/multiple code files/ch2/ch2_wingman.h`（class `Ch2Wingman`；Boss 击破后 `wingman.stop()`，教练机交给过场）
> 存档：`SAVE_FORMAT_VERSION = 7`、`SAVE_GAME_VERSION = 10231`（**版本号与字段布局均未变**；旧 v7 过场中段存档可读但节拍错位，见 §7）
> 历史剧本：`docs/CH2_CUTSCENE_SCRIPT_DRAFT.md`（已标 **SUPERSEDED**；28 条台词/4520 帧不再使用）
> 后续旁白：`docs/CH3_OPENING_NARRATION_DRAFT.md`（Ch3 开场 12 页已采纳；原 Ch2 5 页结局旁白已并入）

---

## 0. 一句话流程与设计约束

Aggregatrix 核心塌缩白闪 → **同一间球形实验室**（Boss 战场地）余波退去 →
**假胜利**：阵列举起绿灯、两机闪灯/摇翼、晨光提亮，像任务已经完成 →
**寂静**：音乐退去，只剩两机悬停 →
**异常渐起**：绿灯闪烁、尘埃碎片浮起、灯光失稳、地板/穹顶开裂，针尖黑洞出现 →
**黑洞成形**：破口、残火、红警、吸积盘/光子环，两机掉头 →
**外逃与救援失败**：全推力向左；教练机 1700 引擎熄火；长机 1870 放出拖缆短暂拉回；2150 缆断；长机折返、两机相抵；教练机 2332–2388 闪灯告别；2382 最后一次喷焰把长机推开 →
**失去**：慢镜头螺旋坠落；2980 跨视界（银铃 + 心跳 + 白闪）；黑幕后只剩洞环与座舱银光 →
**坍缩**：3300 起收缩，3540 内爆消失（白闪 + 三重冲击环），阵列完好留在原地 →
**归航**：长机折返、磁锁接合阵列（4020）、带阵列飞出废墟（4100 掉头）→ **淡出黑场**（4440–4680）→
`C2_ENDED`（黑底）→ MISSION COMPLETE → **Ch3 开场 12 页旁白**交代结果。

**v1.2.31.2 硬约束（与 v1.2.31.1 的根本差异）**：

| 约束 | 现行实现 |
|---|---|
| **纯画面** | 无台词、无字幕、无 `Cue`/`cueTable`/`drawSubtitle`、**无任何画面文字**（无标题栏/时间码/`▼ ENTER`/`THRUST` 提示/HUD） |
| **自动播放** | `update()` **忽略全部输入**（`(void)keys`）；时间轴只由 `timer++` 推进；不等待任何按键 |
| **总长** | **4680 帧 = 78.0 秒 @ 60 FPS**（`T_DONE = 4680`）；无暂停等待，每次播放总长固定 |
| **不占用对话/旁白/粒子系统** | 不调用 `DialogueSystem` / `NarrationSystem` / `FloatingTextManager`；`drawCh2EndingFrame()` 跳过 Boss/玩家/HUD/粒子/字幕；`drawOverlay()` 只画黑边、黑暗幕、白闪、淡出 |
| **确定性** | 绘制只读状态；随机量来自 `ArtFX::hash01`（`ch2end::rnd`），不用 `rand()`；读档/截图可复现 |
| **可存档** | 全部可变状态在 `visit()` 中按固定顺序序列化；字段顺序与 v7 完全一致 |
| **纯代码** | 全部程序绘制 + 实时合成，无图片/音频文件；`font` 参数保留但 `(void)font` 不使用 |

---

## 1. 文件与接入

### 1.1 文件表（v1.2.31.2 快照；行数为当时值）

> 行数为 **v1.2.31.2** 发布时快照（历史）。2026-12-26 v1.3.2 行数：`ch2_ending.h` 3,653、`ch2_ending_fx.h` 904、`audio.h` 2,730、`game.h` 6,901、`save_system.h` 854（`main.cpp` 104、`ch2_cutscene_audio.h` 494、`tests/cutscene_audio_preview.cpp` 381 未变）；过场行为事实（4680f/78.0s/62 帧/8 场景/92 帧 106 调用/9 条周期规则）全部不变，仅 `warpLens` 震屏合成在 2026-12-26 修复（见 §1.3、§8.4）。

| 文件 | 行数 | 角色 |
|---|---|---|
| `ch2/ch2_ending.h` | 3648 | `Ch2EndingCutscene`：新时间轴/物理量、自动 `update()`、镜头、世界背景+破坏层、黑洞 far/near、碎片/浮尘、教练机/长机/阵列/拖缆、后处理、外框、`visit()` |
| `ch2/ch2_ending_fx.h` | 850 | `Ch2EndFX` 屏幕空间特效（`composeCamera / warpLens / bloom / chromatic / radialBlur / vignette / grain / letterbox / streak / glowDisc`）；v1.2.31.2 **未改 API** |
| `ch2/ch2_cutscene_audio.h` | 494 | `Ch2CutsceneAudio`：32 秒无缝循环 BGM、9 层配器、**8 场景**（0..7）交叉淡化、立体声 + Schroeder 混响 |
| `audio.h` | 1777 | 立体声输出；`MUSIC_CUTSCENE`；`setCutsceneMusic/setCutsceneScene(0..7)`；全部 `snd*`（含 `sndCutscene*` 等）；`renderCutsceneToWav()`；自检 `mode=cutscene`（8 场景） |
| `game.h` | 6018 | `C2_ENDING`/`C2_ENDED` 接线、`bossHandoff`、`drawCh2EndingFrame`、`C2_ENDED` 黑底、`--cutscene-qa`、`--selftest`、`startChapterNarration` case 2（12 页） |
| `main.cpp` | 104 | `--cutscene-qa` / `--cutscene-audio` 参数；`--cutscene-audio` 传 `Ch2EndingCutscene::T_DONE`（4680） |
| `save_system.h` | 552 | `SAVE_FORMAT_VERSION = 7`（v7 注释已改为"结尾过场兼容槽位（自动播放后保留）/动画帧等状态"） |
| `tests/cutscene_audio_preview.cpp` | 381 | 独立离线音频预览/分析（Part A 4680 帧时间轴 + Part B 逐场景 32s 循环/接缝/声场）；不依赖 SDL |
| `tools/voice_pipeline.py` | 473 | 已移除 `startCh2Epilogue` 死块；Ch3 开场 12 页英文→中文已进 `ZH`（归入 chapter 3）；未重生成 WAV |

### 1.2 进入 / 演出 / 交接链路

1. **Boss 击败**：`updateCh2Boss` 里 `bossHandoff = (state == DYING && deathTimer >= 140)`（核心塌缩白闪那一瞬；Boss 死亡演出共 240 帧，不再等末尾压暗）。
2. `!ch2EndingStarted && (isDefeated() || bossHandoff)` →
   `ch2EndingStarted = true; aggregatrixBoss.defeated = true; dialogueSys.reset(); audio.stopVoice(); audio.setUpgradeMusic(false);`
   取 `wingman.getX()/getY()` → `wingman.stop()` → `endingCutscene.begin(trainerX, trainerY, player->getX(), player->getY())`
   → `enterCh2Flow(C2_ENDING)`（清空敌机/弹幕、`sideBg->setSpeed(0)`）。
   - `begin()`：`reset()` 后记录两机起点（长机夹到 x 120–560 / y 150–470，教练机 x 60–650 / y 90–500），
     生成 12 块 Boss 残骸 `spawnWreckage()` + 32 颗高速爆心碎屑 `spawnBlastDebris()`，`flashAlpha = 255`、`shakeTimer = 40`。
   - TEST Option 6 / `qaStartCh2Ending()`：`begin(332.0, 294.0, 420.0, 336.0)`。
3. **每帧**：`updateGameplay` 的 `C2_ENDING` 内联分支（`game.h:3488`）：
   `labScene.update(); endingCutscene.update(keys, audio, particleMgr, floatingTextMgr);`
   `if (isFinished() && !ch2EpilogueStarted) { ch2EpilogueStarted = true; applyFinalPlayerPosition(*player); enterCh2Flow(C2_ENDED); }`
   → 然后 `updateDialogueCommon()/floatingTextMgr/particleMgr` 收尾并 `return`（不跑 Ch2 战斗逻辑）。
4. **结束交接**：`T_DONE = 4680` → `C2_ENDED`；`updateCh2Ended()` 直接 `updateMissionCompleteMenu()`（**无旁白阻塞**，不再调用 `startCh2Epilogue()`，该函数已删除）。
5. **画面**：
   - `C2_ENDING`：`drawGameplayFrame()` 顶部走 `drawCh2EndingFrame()` → `endingCutscene.render(renderer, font, labScene)` 后直接 `return`。
   - `C2_ENDED`：`drawGameplayFrame()` 只负责**黑底**（`setColor(0,0,0); clear(); return;`），不再画实验室；随后 `stepFrame()` 在 `missionComplete` 时叠 `drawMissionComplete()`。**避免过场黑场 → 明亮实验室的一帧闪切**。
6. **进入 Ch3**：结算菜单选 NEXT CHAPTER → `startChapterNarration()` 的 `case 2`（12 页；见 `docs/CH3_OPENING_NARRATION_DRAFT.md`）。
7. **`ch2EpilogueStarted`**：沿用旧名，语义变为"过场已交接到 C2_ENDED"的一次性标记（入档，保持 v7 兼容）；`ch2EndingStarted` 仍是"已进入过场"标记。
8. **自动存档**：`enterCh2Flow()` 对 `C2_ENDED` 不写 AUTO；进入 `C2_ENDING` 会写一次 AUTO（过场起点）。过场中仍可 ESC 暂停/存读档（`--selftest` 覆盖过场中段整机存档往返）。

### 1.3 每帧渲染管线（`render()`）

1. **世界背景画布 1600×1200**：`drawWorldBg` = `drawExtendedBase`（边距配色延续）→ `drawLabBase`（把 Boss 战的 `Ch2LabScene::draw()` 用 viewport 画进中央 800×600，再叠电影化压暗/暗角/烟尘）→ `drawRoomMargins` → `drawOpeningBlast`（0–165 帧）→ `drawDamageLayers`（穹顶裂纹/破口/地板裂纹/残火/红灯/冷光柱/烟尘/前景结构）。
2. **角色世界画布（透明底）**：`drawWorldActors`（顺序见 §5）。
3. **同一机位裁切**：`Ch2EndFX::composeCamera` 分别裁背景与角色两张画布（`cam.zoom`、`cam.fx+OX`、`cam.fy+OY`、`shakeX/Y`）。
4. **引力透镜只作用于背景层**：`warpLens` 以**源帧里的黑洞屏幕位置** `(lensSX, lensSY)` 为透镜中心。`composeCamera` 已经把 `(shakeX, shakeY)` 应用到两张画布上，因此 `warpLens` 必须传 `(lensSX + shakeX, lensSY + shakeY, warp, 0, 0)`——把震屏平移进透镜中心、**输出位移传 0,0**，否则背景层会被震屏二次叠加（2026-12-26 修复；`cameraAt()` 未改）。
   角色层在透镜之后以**预乘 alpha** 方式合成（飞船/黑洞前盘保持清晰，不被透镜扭曲）。

> **2026-12-26 震屏合成修复（实测）**：修复前 `warpLens` 传 `(lensSX, lensSY)` 且输出再 `+shake`，背景/地板/穹顶位移约为角色层的 2×（如 t=1160 `bg (13,-2)` vs 角色 `(6,-1)`）；修复后背景与角色都恰好 1× `(shakeX, shakeY)`，透镜中心 == 源帧黑洞屏幕位置（t=1160 `(624.1,288.9)`）。另：**开场不存在机位夹边**——`composeCamera` 聚焦用画布坐标 + 1600×1200 overscan（外圈 400/300 px），探针全 4680 帧 `clampX=clampY=0`；审计「开场夹掉正向震屏」为误判，`cameraAt()` 未改。`--cutscene-qa` 默认 62 帧与修复前**逐字节 62/62 相同**。
5. **后处理 + 外框**：`drawPostFx`（辉光/色差/调色/暗角/变形宽银幕光斑/径向模糊/颗粒/快门呼吸）→ `drawOverlay`（黑边/黑暗幕/白闪/淡出）。

> 世界坐标 `(x, y)` → 画布 `(x+OX, y+OY)`（`OX=400, OY=300`）；世界 (400,300) == 画布 (800,600) == 屏幕中心。
> **注意**：`ArtFX::fillPoly` 面向 800×600 屏幕坐标，会把 canvas y>616 顶点裁掉；过场世界画布上的多边形必须用 `ch2end::fillPolyA`。

### 1.4 画布内关键坐标

| 元素 | 世界坐标 | 画布坐标 | 说明 |
|---|---|---|---|
| 黑洞 / 井种 `HOLE_X/Y` | **(720, 295)** | (1120, 595) | 与 `Ch2AggregatrixBoss` 核心爆炸中心对齐 |
| 通讯阵列 `ARR_X/Y` | **(600, 272)** | (1000, 572) | 右侧回收基座上方；黑洞在它右后方 |
| 穹顶破口 | (640, 150) | (1040, 450) | 自 `T_HOLE-40` 起 170 帧撕开（`breachOpenAt`） |
| 残火（3 处） | (655, 438) / (246, 438) / (438, 472) | — | `T_HOLE+50` 起点燃，内爆后回落到 0.38 |
| 应急红灯（3 盏） | (96, 128) / (400, 150) / (704, 172) | — | 余波段 + 异常段渐起 + 黑洞段常亮；内爆后淡出 |
| 初始站位（TEST/QA） | 长机 (420, 336) / 教练机 (332, 294) | — | 正常流程由 Boss 战实际位置接续 |

---

## 2. 时间轴与关键帧

### 2.1 时间轴常量（`Ch2EndingCutscene` 公开 `static const int`）

| 常量 | 帧 | 秒 | 含义 |
|---|---|---|---|
| `T_RELIEF` | 150 | 2.50 | 余波退去 → 假胜利 / 阵列亮绿 |
| `T_SILENCE` | 450 | 7.50 | 寂静开始（BGM 退去） |
| `T_ANOMALY` | 690 | 11.50 | 第一处异常（绿灯闪烁 / 尘埃浮起） |
| `T_HOLE` | 1160 | 19.33 | 黑洞成形（白闪 + 引力诞生） |
| `T_ESCAPE` | 1620 | 27.00 | 两机掉头全推力外逃 |
| `T_TETHER` | 1870 | 31.17 | 暗夜精灵放出拖拽能量缆 |
| `T_SNAP` | 2150 | 35.83 | 能量缆断裂、教练机被拖回 |
| `T_LOSS` | 2460 | 41.00 | 慢镜头：教练机螺旋坠落 |
| `T_SINK` | 2980 | 49.67 | 教练机跨过事件视界（银铃 / 心跳 / 白闪） |
| `T_COLLAPSE` | 3300 | 55.00 | 黑洞开始坍缩 |
| `T_IMPLODE` | 3540 | 59.00 | 黑洞内爆消失（白闪 / 三重冲击环） |
| `T_RETRIEVE` | 3840 | 64.00 | 长机折返回收通讯阵列 |
| `T_ATTACH` | 4020 | 67.00 | 阵列磁锁接合到机腹 |
| `T_FADE` | 4440 | 74.00 | 淡出黑场 |
| `T_DONE` | 4680 | 78.00 | 交给 C2_ENDED / MISSION COMPLETE / 第三章 |
| `T_TURN_OUT` | 1410 | 23.50 | 两机由朝右看阵列 → 掉头朝左（翻面在 +12 帧 = 1422） |
| `T_TURN_BACK` | 2180 | 36.33 | 长机由朝左逃 → 折返朝右（翻面在 +18 帧 = 2198） |
| `T_TURN_LEAVE` | 4100 | 68.33 | 长机由朝右回收 → 掉头朝左离开（翻面在 +18 帧 = 4118） |

> `T_TURN_*` 只影响朝向/压坡度演出，不入档。

### 2.2 内部关键节拍（除 `T_*` 外由代码内常数驱动）

| 帧 | 秒 | 事件 |
|---|---|---|
| 2 | 0.03 | 开场冲击音效/震动（接 Boss 死亡白闪） |
| 34–114 | 0.57–1.90 | 阵列浮现（`arrayAlphaAt`） |
| 95–135 | 1.58–2.25 | 阵列绿灯亮起（`good` 0→1） |
| 222–318 | 3.70–5.30 | 长机座舱银铃银光；**242 = 银铃第一次轻响**（`T_RELIEF+92`） |
| 255–430 / 270–435 | 4.25–7.25 | 两机闪灯示意（长机 255–430 / 教练机 270–435） |
| 290–440 | 4.83–7.33 | 教练机摇翼两下；320–436 长机回正摇翼回应 |
| 345–425 | 5.75–7.08 | 镜头推近到 1.36–1.42（两机/阵列特写） |
| 186 | 3.10 | 开场碎片清场（画面变干净） |
| 488 / 555 / 618 | 8.13 / 9.25 / 10.30 | 寂静段 3 个极轻音效 |
| 940 | 15.67 | 针尖黑洞出现（`T_ANOMALY+250`，黑核 + 白金光环） |
| 1070 | 17.83 | 穹顶裂纹起（`T_HOLE-90`；地板裂纹 780 起） |
| 1120 | 18.67 | 破口开始撕开（`T_HOLE-40`） |
| 1210–1410 | 20.17–23.50 | 三处残火点燃 |
| 1422 | 23.70 | 两机掉头翻面（`T_TURN_OUT+12`） |
| 1700–1732 | 28.33–28.87 | 教练机引擎熄火（咳嗽两下 + 黑烟 + 电火花） |
| 1870 | 31.17 | 拖拽能量缆发射 |
| 2030–2150 | 33.83–35.83 | 缆索绷紧（`tetherStrainAt` 0→1） |
| 2150 | 35.83 | 缆断（白闪 120 / 震动 32；教练机打转） |
| 2198 | 36.63 | 长机折返翻面（`T_TURN_BACK+18`）；2250 起向教练机推回 |
| 2280–2392 | 38.00–39.87 | 2280 起回正；2296–2392 面向长机慢慢摇翼两下（告别） |
| 2332–2388 | 38.87–39.80 | 教练机翼灯告别闪灯（最后亮两下） |
| 2382 | 39.70 | 最后一次喷焰把长机推开（白闪 36 / 震动 14；**不是爆炸**） |
| 2560–2980 | 42.67–49.67 | 教练机被引力拉长（`trainerStretchAt`）；2870 起缩小沉入黑盘 |
| 2946–3004 | 49.10–50.07 | 最后一缕光在环缘熄灭（`T_SINK-34..+24`） |
| 2980 | 49.67 | 跨视界：`bellRung=true`、`flashAlpha=165`、震动 26、银铃 + 心跳 |
| 2988–3156 | 49.80–52.60 | 黑幕（`alpha 178`，先涨 27 帧 → 保持 → 收）；其上重绘洞环 + 长机座舱银光 |
| 3020 / 3090 | 50.33 / 51.50 | 第二、三声心跳 |
| 3430–3540 | 57.17–59.00 | 坍缩；3430 重力升调，3528 起（内爆前 12 帧）收缩高亮环 |
| 3540 | 59.00 | 内爆：`collapseEventDone=true`、`deviceRevealed=true`、白闪 255、震动 44 |
| 3540–3690 | 59.00–61.50 | 三重冲击环（150 帧）+ 30 条白色射线（26 帧）+ 碎片雨 |
| 3580 | 59.67 | 阵列开始回位（3540+40 → 3840 平滑回到 `ARR_X/Y`） |
| 3950–4020 | 65.83–67.00 | 阵列沿弧线飞向机腹（`dockX = shipX, dockY = shipY+44`，弧高 26） |
| 4020 | 67.00 | 磁锁接合：`deviceAttached=true`、震动 8、绿识别环/接合冲击波 |
| 3980 | 66.33 | 阵列绿灯恢复（`T_RETRIEVE+140`） |
| 4118 | 68.63 | 长机掉头朝左（`T_TURN_LEAVE+18`）并带阵列离场 |
| 4440 | 74.00 | 淡出起点：清零震动、`sndTransitionSwell` |
| 4680 | 78.00 | `T_DONE`：`isFinished()` → `C2_ENDED` |

### 2.3 主时间轴（12 叙事节拍）

| 帧（秒） | Phase（枚举值） | BGM 场景 | 画面 / 表演 | 叙事功能 |
|---|---|---|---|---|
| **0–150**（0.00–2.50） | `CS_AFTERMATH`（1） | 1 寂静 | 继承 Boss 白闪（`flashAlpha=255` 起，每帧 -8）；开场冲击环/26 条放射射线/Aggregatrix 六边形残膜/38 颗炽热碎屑（`drawOpeningBlast` 0–165）；3 盏应急红灯渐起；镜头 1.00x/(400,300) → 1.05x/(425,303)；黑边 24 帧滑入；两机从 Boss 战位置滑入站位；阵列在 34 帧后浮现 | **余波**：交代"刚刚打完一场恶仗"，破坏是当着玩家面发生的 |
| **150–450**（2.50–7.50） | `CS_VICTORY`（2） | 0 假胜利 | **假黎明**：暖白晨光 + 地板暖反光（105–210 渐入）；阵列绿灯亮起 + 两圈绿色扫描环（95–330）+ 常驻绿色脉动/地面反光池；两机闪灯示意；教练机摇翼两下、长机回应摇翼；银铃第一次轻响（242）+ 座舱银光；镜头 345–425 推到 1.36–1.42 看两机/阵列，之后拉回 1.20；碎片在 70–186 淡出清场，画面最干净最亮 | **假胜利**：任务完成、准备返航——全片最亮、最安宁的一刻 |
| **450–690**（7.50–11.50） | `CS_SILENCE`（3） | 1 寂静 | 音乐退去；两机悬停（长机约 (288,336)、教练机约 (436,272)）；绿灯放轻（脉动 ×0.62）、晨光降至 ×0.8；镜头 1.20 → 1.14/(486,303)；几乎静止，只剩尘埃/呼吸 | **寂静**：把"完成"按住一拍，为"不对劲"留空 |
| **690–1160**（11.50–19.33） | `CS_ANOMALY`（4） | 2 异常 | 绿灯闪烁并衰减（`good` 1→0.1×闪）；阵列冒火花（745 起）；22 片浮空残片离地 → 被拉向井心；上升尘埃/引力涟漪（770 起）；灯光失稳；地板裂纹（780 起 320 帧）；穹顶裂纹（1070 起）；**针尖黑洞**（940 起：黑色暗核 + 白金光环 + 弯折的蓝/暖光弧）；透镜 warp 0→0.24；警报灯渐起；镜头 1.14→1.18/(485,303→515,302)；碎片持续剥落（每 22 帧） | **异常阶梯**：从"灯闪/尘浮"一路升到"光弯/裂/针尖" |
| **1160–1620**（19.33–27.00） | `CS_BIRTH`（5） | 3 黑洞成形 | `T_HOLE` 白闪 90 + 震动 26 + 第一下环闪；R 2.2→6.6（+140 帧快速）→13.0；事件视界/暗影盘/背面吸积盘/光子环/多普勒亮弧/绕行热结/透镜弧；穹顶破口撕开（1120 起 170 帧）；三处残火点燃（1210–1410）；红灯常亮、冷光柱/冷烟/暖烟/火星/掉落碎屑；warp 0.42→0.54；**两机掉头**（`T_TURN_OUT` 1410 起，+12 帧翻面压坡度）；镜头 1.22→1.24→1.16/(545→535→510) | **黑洞成形**：井种真的出现，实验室被撕开；两机意识到必须跑 |
| **1620–1870**（27.00–31.17） | `CS_ESCAPE`（6） | 4 外逃 | 全推力向左（thrust→1.0，尾焰/速度线/震动）；长机 240→205→172，教练机 425→398→372 被拖慢；**1700 教练机引擎熄火**（咳嗽两下到 1732 + 黑烟 + 橙白爆闪 + 电火花，推力降到 6%）；镜头 1.16→1.12→1.22/(490→460→450) | **外逃**：刚掉头，教练机就废了 |
| **1870–2150**（31.17–35.83） | `CS_ESCAPE`（6） | 4 外逃 | 长机放出**拖拽能量缆**（青白三线条 + 流动能量脉冲 + 两端锚点）；长机 220→195→185，教练机 398→382→372→392（被短暂拉回）；2030 起缆索绷紧（抖动/断点闪烁/中点热星）；镜头 1.22→1.24/(450→440) | **拖缆**：抓住了、绷住了、短暂拉回一点 |
| **2150–2460**（35.83–41.00） | `CS_ESCAPE`（6） | 4 外逃 | **2150 缆断**（白闪 120、震动 32、断口白热火花 + 冲击环、断缆甩飞）；教练机被甩得打转、随后被拖向视界（420→452→485→500→505→512）；长机被甩到 172 后**折返**（2198 翻面，185→235→285→315→340）；**2296–2392 教练机回正并摇翼两下**；**2332–2388 教练机翼灯告别闪灯**；**2382 最后一次喷焰把长机推开**（长机 340→312→302→315；白闪 36、震动 14；无爆炸）；镜头 1.18→1.22→1.24→1.26/(430→490→530→550) | **断缆与告别**：救援失败；她把他推开，被拖回视界 |
| **2460–2980**（41.00–49.67） | `CS_LOSS`（7） | 5 失去 | **慢镜头螺旋坠落**：教练机从 (512,340) 绕黑洞 2.76+7.4u 弧度、半径 `184.9*(1-u)^1.35+10` 收向视界；机身被拉长（`stretch`，2560 起）+ 白热描边/多层残影/吸积细线；座舱灯闪烁；长机在 (315,336)→(336,333) 看着；镜头 1.26→1.34/(550→560,299)；黑洞 R 22→28；warp 0.66→0.76；碎片时间流速 0.42；2870 起教练机缩小沉入黑盘 | **失去（慢镜头）**：把"她逃不掉"演成无法挽回的物理过程 |
| **2980–3300**（49.67–55.00） | `CS_LOSS`（7） | 1 寂静（2980–3180）→ 5 失去（3180–3300） | **跨视界**：2980 银铃 + 心跳 + 白闪 165 + 震动 26；教练机在 2970–2982 淡出并被 near 黑盘遮挡；最后一缕光在环缘熄灭（2946–3004）；白色掠光环（2982–3006）；**黑幕 2988–3156（alpha 178）**，其上重绘洞环与长机座舱银铃银光；心跳 3020/3090；黑幕后长机独自漂在暗处、冷蓝调、边缘暗角；镜头 1.34→1.30/(560→565,299→300) | **被吞与黑暗**：银铃只在这一刻响；黑幕 = 呼吸暂停 |
| **3300–3840**（55.00–64.00） | `CS_COLLAPSE`（8） | 6 坍缩 | 黑洞悬停颤抖（R 30→27，重力 0.86+0.14×abs(sin)），失控亮弧；**3540 内爆**：最后 12 帧收缩环 → 白闪 255、震动 44、径向模糊 26、变形光斑 1.0、三重冲击环 150 帧、30 条白色射线 26 帧、碎片反冲；内爆后冷蓝余晖/暗角/调色转冷；碎片雨/落物；阵列 3580 起回到 (600,272)；残火回落到 0.38；镜头 1.18→1.10(+0.06 推镜)→1.12→1.20/(535→495→500→520) | **坍缩**：把井种关掉；阵列完好留在原地 |
| **3840–4440**（64.00–74.00） | `CS_RETRIEVE`（9） | 7 归航 | 长机折返（300→370→440→545,315）；阵列 3950 起飞、沿弧线飞向机腹；**4020 磁锁接合**（绿色磁锁光束 + 接合冲击环 + 绿识别环 + 机腹绿灯）；阵列绿灯恢复（3980）；4020–4100 停靠接合；4100 掉头朝左（4118 翻面）；4140→4380 带阵列向左飞出（545→490→420→280→110→-40）；镜头 1.20→1.18→1.12→1.08/(520→550→560→540→490→460)；暖白调 + 暖色浮尘 | **归航**：独自把任务目标带回家 |
| **4440–4680**（74.00–78.00） | `CS_FADE`（10） | 1 寂静 | 淡出黑场（240 帧 smooth）；长机带阵列继续左飞出画（-40→-180）；暖色浮尘渐隐；4440 清零震动、`sndTransitionSwell`；黑边仍在；4680 → `CS_DONE` → `C2_ENDED` 黑底 + MISSION COMPLETE | **收束**：把解释留给 Ch3 开场 12 页旁白 |

> `phaseFor(t)`：`<0 CS_OFF`；`0–150 AFTERMATH`；`150–450 VICTORY`；`450–690 SILENCE`；`690–1160 ANOMALY`；`1160–1620 BIRTH`；`1620–2460 ESCAPE`；`2460–3300 LOSS`；`3300–3840 COLLAPSE`；`3840–4440 RETRIEVE`；`4440–4680 FADE`；`>=4680 DONE`。
> 旧 `CS_BIRTH / CS_STRUGGLE / CS_SACRIFICE` 语义已变：新枚举为 `CS_OFF / CS_AFTERMATH / CS_VICTORY / CS_SILENCE / CS_ANOMALY / CS_BIRTH / CS_ESCAPE / CS_LOSS / CS_COLLAPSE / CS_RETRIEVE / CS_FADE / CS_DONE`（0..11）。

---

## 3. 分镜与镜头（`cameraAt()`）

虚拟镜头由三条关键帧轨道（`Z` 缩放 / `FX` 焦点 x / `FY` 焦点 y，默认 smoothstep）叠加：

- **事件推镜**：`T_HOLE` +0.03（140 帧衰减）、`T_SNAP` +0.025（40 帧）、`T_SINK` +0.035（80 帧）、`T_IMPLODE` +0.06（70 帧）。
- **手持呼吸**：由 `animFrame` 驱动的 `sin` 叠加（幅度基线 0.9；异常 1.1；黑洞→失去 1.5；失去 1.0；坍缩 1.3；归航 0.8）。
- 钳制：`zoom ∈ [1.0, 1.55]`、`fx ∈ [-240, 1040]`、`fy ∈ [-160, 780]`。

### 3.1 镜头曲线关键帧

| 段落 | 帧 | 缩放 Zoom | 焦点 (FX, FY) | 运镜意图 |
|---|---|---|---|---|
| 余波 | 0 → 150 → 300 | 1.00 → 1.05 → 1.12 | (400,300) → (425,303) → (452,303) | 与 Boss 战同机位起手，白闪后几乎无剪接感；缓慢推近 |
| 假胜利 | 345 → 385 → 425 → 470 → 530 | **1.36 → 1.42 → 1.40 → 1.20 → 1.14** | (438,311) → (432,315) → (434,315) → (472,305) → (486,303) | 推到两机/阵列特写（摇翼、闪灯、绿灯）；随后拉回中景、给"寂静"留空间 |
| 寂静 | 530 → 690 | 1.14 → 1.14 | (486,303) → (485,303) | 几乎静止 |
| 异常 | 690 → 900 → 1160 | 1.14 → 1.18 → 1.22 | (485,303) → (515,302) → (545,302) | 缓慢推向爆心（针尖黑洞） |
| 黑洞成形 | 1160 → 1340 → 1500 → 1620 | 1.22 → 1.24 → 1.20 → 1.16 | (545,302) → (535,301) → (510,303) → (490,305) | 先靠近看黑洞成形，再在掉头前退开 |
| 外逃 | 1620 → 1800 → 1870 → 2040 → 2150 | 1.16 → 1.12 → 1.22 → 1.22 → 1.24 | (490,305) → (460,306) → (450,315) → (450,315) → (440,315) | 拉宽看两机向左逃；推近拖缆/绷紧 |
| 断缆/折返 | 2150 → 2170 → 2250 → 2340 → 2380 → 2460 | 1.24 → 1.18 → 1.18 → 1.22 → 1.24 → 1.26 | (440,315) → (430,312) → (490,304) → (520,304) → (530,302) → (550,302) | 断缆后拉回中景，随长机折返向右摇，推向两机相抵 |
| 慢镜头 | 2460 → 2700 → 2980 | 1.26 → 1.30 → 1.34 | (550,302) → (565,301) → (560,299) | 随螺旋坠落缓缓推近视界 |
| 跨视界/黑暗 | 2980 → 3120 → 3300 | 1.34 → 1.30 → 1.18 | (560,299) → (565,300) → (535,304) | 跨视界后缓退；坍缩段拉宽 |
| 坍缩/内爆 | 3300 → 3540 → 3700 → 3840 | 1.18 → 1.10 → 1.12 → 1.20 | (535,304) → (495,308) → (500,307) → (520,305) | 内爆时拉宽 + 短促推镜，余波后推回 |
| 归航 | 3840 → 3960 → 4020 → 4120 → 4300 → 4440 → 4680 | 1.20 → 1.20 → 1.20 → 1.18 → 1.12 → 1.08 → 1.06 | (520,305) → (550,306) → (560,310) → (540,308) → (490,306) → (460,305) → (450,305) | 跟着阵列飞向机腹（推近看磁锁），随后随长机左移摇镜、缓慢拉远收束 |

### 3.2 逐拍镜头意图与"观众读到什么"

| 节拍 | 镜头 | 画面落点 | 观众应读出 |
|---|---|---|---|
| ① 余波 | 同机位缓推 + 白闪 | 冲击环、六边形残膜、碎屑、红灯 | 刚刚打赢了；房间被这场爆炸弄坏了 |
| ② 假胜利 | 推到 1.36–1.42 特写再拉回 | 绿灯 + 扫描环 + 晨光；两机闪灯、摇翼；座舱银光 | "我们赢了，可以回家了" |
| ③ 寂静 | 几乎不动 | 两机悬停；灯不再闪扫；只有尘埃 | 太安静了——安静得不对 |
| ④ 异常 | 缓推向爆心 | 绿灯闪、灰尘离地、灯光失稳、地板/穹顶裂纹、针尖黑洞 | 不是故障：空间本身在坏；中心有东西 |
| ⑤ 黑洞 | 推进 + 事件推镜 0.03 | 事件视界/吸积盘/光子环/多普勒弧；破口/残火/红警 | 井种成形；必须跑 |
| ⑥ 外逃/熄火 | 拉宽看两机向左 | 全推力尾焰；教练机熄火、黑烟、咳嗽爆闪 | 跑不掉了——她的引擎死了 |
| ⑦ 拖缆/断缆 | 推近拖缆、断后拉回 | 青白能量缆、绷紧抖动、断口白热火花 | 长机想救她；缆断了 |
| ⑧ 折返/告别 | 随长机右摇、推到两机相对 | 长机折返；两机机头相对；教练机摇翼 + 翼灯闪两下；喷焰推开 | 她主动把长机推开——不是爆炸，是被吞 |
| ⑨ 慢镜头 | 缓缓推近视界 | 螺旋、拉长残影、吸积细线、座舱灯灭；机体缩小沉入黑盘 | 逃不出去；她正在被吸进去 |
| ⑩ 跨视界 | 缓退 + 黑幕 | 白闪 165；黑幕后：洞环 + 座舱银光；长机独自漂在暗处 | 银铃响了；她没了；只剩长机 |
| ⑪ 坍缩 | 拉宽 + 内爆推镜 | 黑洞收缩 → 白闪 → 三重冲击环/射线；阵列完好留在原地 | 井种消失；任务目标还在 |
| ⑫ 归航/淡出 | 跟拍磁锁、随长机左移 | 阵列飞向机腹、磁锁绿灯、带阵列离场 | 她独自把阵列带回去了 |

---

## 4. 纯画面叙事与可读性设计

### 4.1 无文字约束

- `Ch2EndingCutscene` **没有** `Cue`、`cueTable`、`drawSubtitle`、`drawChrome`、`drawThrustHint`、`drawNotification`；
  `update()` 不读 `keys`；`drawOverlay()` 只画：48px 电影黑边（24 帧滑入）、跨视界黑暗幕、全屏白闪、收束淡出、失去后的边缘暗角。
- 无 `T+mm:ss:ff` 时间码、无 `▼ ENTER`、无段落标题、无 HUD；`font` 参数未使用。
- `game.h` 的 `drawCh2EndingFrame()` 只调用 `endingCutscene.render(renderer.get(), font, labScene)`，不叠实验室、粒子、对话、浮动文字或 HUD。
- 过场结束后也不再有 Ch2 结局旁白；解释整体移到 Ch3 开场 12 页（`game.h:5950–5965`）。

### 4.2 可读性：不靠字，靠"回环 + 对比"

| 叙事命题 | 画面符号 | 声音符号 | 回环 / 对比 |
|---|---|---|---|
| **赢了** | 阵列绿灯恒亮 + 两圈绿色扫描环 + 地面绿反光；暖白晨光/地板暖反光；两机闪灯；教练机摇翼两下、长机回应；长机座舱绿点 | 假胜利场景（C# 大调色彩、轻铃/琶音/旋律）；`sndBell` 第一次轻响（242）；`sndCommsBeam`/`sndSignalLock` | 全片最亮、最干净的一刻（碎片已清场、灯光最稳） |
| **不对劲** | 绿灯变闪并衰减 → 变红/灭；阵列冒火花；灰尘与碎片**反重力浮起**；灯光失稳；地板/穹顶裂纹；光被弯折（warpLens）；针尖黑洞 | 音乐退成低频/稀疏/不协和（异常场景）；金属呻吟、引力脉冲、警报、玻璃裂纹 | 与假胜利逐项反义：稳→闪、亮→暗、干净→碎裂、光直→光弯 |
| **黑洞出现** | 针尖黑核 + 白金光环 → 暗影盘/事件视界/吸积盘/光子环/多普勒亮弧；穹顶破口露出星空；残火；红灯常亮 | 重力诞生（下潜低频 + 高频镲片）；警报/金属/玻璃/碎片 | 暖色不再靠整屏染橙，而是"黑暗中的白环 + 火点"（§5、§6） |
| **跑** | 两机掉头（压坡度翻面）+ 全推力尾焰/速度线；镜头拉宽 | 外逃场景（脉冲/弦乐/琶音/旋律全开）+ 推进器爆发 | 从"悬停"到"全推力"的速度突变 |
| **拖缆断** | 青白能量缆"射出 → 绷紧 → 白热断裂"；3 段式节奏 | `sndWingmanLock`/`sndCommsBeam`（放出）→ 引力拉紧 → `sndExplosionSmall`+断缆金属 | 与假胜利的"绿灯/摇翼"再次同构：先是希望（抓住了），再是失去（断了） |
| **Bryssa 被吞** | 教练机回正摇翼 + 翼灯闪两下（告别）；2382 喷焰把长机推开（**不是爆炸**——只有小闪光与反推）；螺旋坠落、机体拉长；跨视界白闪；黑幕后只剩下洞环与座舱银光；机体在吞没前缩小沉入黑盘 | `sndSignalLock`（翼灯）；`sndThrusterBurst`+`sndHullCrack`（2382）；`sndBell` 第二次 + 三声 `sndHeartbeat`（2980/3020/3090） | 与假胜利闪灯对照：第一次"没事/搞定"，第二次"走吧"；银铃第一次响是"陪伴"，第二次响是"失去" |
| **独自带回阵列** | 黑洞内爆消失；阵列完好留在原地；长机折返、磁锁绿光接合、机腹绿灯；带阵列向左飞出淡出 | `sndTransitionSwell` + 归航场景（大调回归、弦乐/琶音/铃）；磁锁/信号锁定 | 与假胜利的"绿灯"呼应：上一次是误以为完成，这一次是真的带走了 |

### 4.3 异常阶梯（5 级递进，逐级加码）

1. **视觉可疑**：阵列绿灯 flicker + 衰减（`good` 1→0.1×sin）；阵列冒火花（`T_ANOMALY+55`）。
2. **重力异常**：浮空残片离地（`T_ANOMALY+24` 起，22 片）→ 被吸向井心（`T_ANOMALY+130` 起）；上升尘埃（`T_ANOMALY` 起）；引力涟漪（`T_ANOMALY+80` 起）。
3. **结构受损**：灯光失稳（`lightFlickerAt`，690 起）；地板裂纹（780 起，320 帧）；穹顶裂纹（1070 起）；碎片从四壁剥落（异常段每 22 帧，黑洞后加快到 13 / 11 帧）。
4. **空间弯曲**：针尖黑洞 940 起（黑核 + 白金光环 + 弯折光弧）；`warpLens` 0→0.24；色差出现。
5. **灾变成形**：破口撕开（1120 起 170 帧）；残火点燃（1210–1410）；红灯常亮；引力拉满（0.2→0.9+）。

### 4.4 "去橙"与黑洞的"黑"

- **整屏调色不再染橙**：`drawPostFx` 在 `T_HOLE..T_LOSS` 用固定冷蓝紫 `(34,34,54)`、alpha 10（代码注释："黑洞段不再整屏染橙：让黑盘/白环/火点自己提供暖色"）；失去段 `(28,28,60)`、坍缩段 `(22,26,60)`；只有异常段在 690–1160 从冷蓝过渡到暗暖 `(58,26,30)`（"光开始变坏"），以及归航段 `(38,44,46)` 回暖白。
- **黑洞主体是"黑"**：`drawHolePass` 先立黑色暗核/事件视界（纯黑盘 + 暗影盘），再画白/暖色光子环与多普勒亮弧；针尖段特意先画黑色暗核再画被弯折的亮环（避免读成"橙色光球"）。
- **暖色来自局部**：残火 3 处、应急红灯、破口边缘灼热金属、黑洞外围克制的暖辉光（低 alpha）、多普勒亮弧、变形宽银幕光斑；不是整屏滤镜。
- **辉光分阶段换色**：异常 `(255,176,116)` → 黑洞/外逃 `(255,198,164)` → 失去/坍缩 `(148,174,255)/(130,164,255)` 冷蓝 → 内爆后 `(255,196,146)` → 归航 `(255,200,170)`。

### 4.5 关键表演细节（实现位置）

| 细节 | 帧 | 实现 |
|---|---|---|
| 假胜利晨光/提亮 | 105–210 渐入；`T_SILENCE` 后 ×0.8 | `drawVictoryFx`：暖白 `softDisc` + 地板暖反光；`labDarkAt` 在 150–450 低至 10（最亮） |
| 绿色扫描环 | 95–330（`T_RELIEF-55` 起 235 帧） | `drawVictoryFx`：两圈自阵列向外扩散的椭圆弧 |
| 绿灯 | `good`：95–135 亮起；135–690=1.0；690–1160 衰减闪烁；1160–3540≈0.08–0.18；3540–3980≈0.16–0.30；3980+=1.0 | `drawArray`：光晕 + 三颗状态灯 + 顶端信标 + 地面光池 |
| 两机闪灯 | 长机 255–430；教练机 270–435 | `drawShip` / `drawTrainer`：翼尖 `starGlint` + 座舱柔光（绿/暖白） |
| 摇翼 | 教练机 290–440（两下）；长机 320–436（回应） | `trainerRollAt` / `shipRollAt`（`0.34*sin(2π*2u)*sin(πu)` 与 `0.16*sin(...)`） |
| 银铃植入 | 242 轻响；222–318 座舱银光 | `update` 的 `sndBell`；`drawShip` 的 `T_RELIEF+72..+168` 银光 + 光环 |
| 教练机熄火 | 1700–1732 | `drawTrainer`：功率 0.92→0.06（咳嗽两下 0.72）、橙白爆闪 + 电火花、黑烟 0.95、推力骤降 |
| 拖缆 | 1870–2150 | `drawTether`：三线缆 + 能量脉冲 + 端点星芒；`tetherStrainAt` 2030→2150 绷紧；断口火花在 `drawForeground`（2150–2190） |
| 折返与靠近 | 2198 翻面；2250 起向教练机推回；2300 前后两机机头相对（长机约 (285,330)、教练机约 (495,348)） | `shipAxisX/Y`、`trainerXAt/YAt`、`shipFacingAt`、`shipBankAt` |
| 回正/告别摇翼 | 2280–2292 回正；2296–2392 摇翼两下 | `trainerRollAt`：`-0.19-1.35*sin(uπ)`（打转）→ `0.30*sin((t-2296)*0.24)*sin(πu)`（告别） |
| 告别闪灯 | 2332–2388（`dt%16<8` 亮/暗，最后两下）；2342 音效 | `drawTrainer` 翼尖/座舱暖白闪 + `sndSignalLock` |
| 最后一次喷焰 | 2382–2414 前景特效；白闪 36、震动 14 | `drawForeground`：(505,344) 暖白爆闪 + 冲击环 + 射线（无爆炸音）；长机被推回 340→312 |
| 被吞末段 | 2870–2980 缩小；2970–2982 淡出；near 黑盘遮挡 | `drawTrainer`：`swallow = smooth01(seg01(T_SINK-110, T_SINK))`，尺度 ×(1-0.62×swallow)；`drawHolePass(near)` 在其后 |
| 跨视界白闪/黑幕 | 2980 白闪 165；2988–3156 黑幕 alpha 178 | `update` 的 `flashAlpha`；`drawOverlay` 的 `T_SINK+8..+176` 黑幕（内绘洞环 + 长机座舱银光；`ringA` 与 `starGlint`） |
| 内爆 | 3540：白闪 255、震动 44、三重冲击环 + 射线 + 径向模糊 + 光斑 | `drawHolePass(near)`（冲击环/收缩环）、`drawForeground`（射线）、`drawPostFx`（blur/streak）、`update`（`flashAlpha`/`shakeTimer`） |
| 磁锁接合 | 3950 起飞 → 4020 接合；绿识别环/接合冲击波/机腹绿灯 | `arrayPosAt`、`drawRetrievalFx`、`drawArray`（attached/green）、`drawShip`（机腹绿灯） |
| 淡出与离场 | 4118 掉头；4440–4680 淡出；长机 x 至 -180 | `shipFacingAt`/`shipAxisX`、`drawOverlay` 淡出 |

---

## 5. 黑洞分层遮挡（far / near 两遍）

### 5.1 世界层合成顺序（`drawWorldActors`）

```cpp
drawShards(r);           // 碎片 / 残骸
drawAnomalyAmbient(r);   // 引力涟漪 / 浮空残片 / 上升尘埃
drawVictoryFx(r);        // 假黎明 / 绿色扫描环 / 绿反光
drawHolePass(r, false);  // FAR：外晕 / 背面吸积盘 / 透镜弧 / 吸积流
drawArray(r);            // 通讯阵列（含绿灯 / 磁锁后跟随）
drawRetrievalFx(r);      // 磁锁光束 / 接合冲击
drawTether(r);           // 拖拽能量缆
drawTrainer(r);          // 教练机（Bryssa）
drawHolePass(r, true);   // NEAR：事件视界 / 前景盘 / 光子环 / 吞没闪光 / 冲击环
drawShip(r);             // 暗夜精灵（Martha）
drawForeground(r);       // 断缆火花 / 最后一次喷焰 / 内爆射线 / 近景浮尘 / 余晖
```

**为什么必须保持这个顺序**：教练机在 `near` 之前绘制，near 的黑色事件视界（`R*1.07` 纯黑、`R*1.26` 暗影、`R*1.52` 淡影）与前景盘/光子环会**盖住**正在被吞入的教练机 → 她是"沉进黑盘里"，而不是"叠在黑洞上淡出"。若把 `drawHolePass(r, true)` 移到 `drawTrainer` 之前，吞没感立即消失；若把 `drawShip` 移到 `drawHolePass(r, true)` 之前，长机也会被前景盘盖住（长机不该被洞遮）。

### 5.2 far / near 各画什么

| 遍 | 内容 | 作用 |
|---|---|---|
| **far**（教练机之前） | 外围引力辉光（先压暗空间，再叠克制的暖/白辉光）；针尖阶段（R<4.6）的黑色暗核 + 白金光环 + 弯折蓝/暖光弧；**背面吸积盘**（上半圆 `π..2π`）；背面螺旋吸积流；爱因斯坦环/被弯折亮弧（上半）；慢镜头段向视界汇聚的细吸积线 | 让黑洞"在教练机身后"有体积与引力场；背景层还经过 `warpLens` |
| **near**（教练机之后） | 内爆后扩张冲击环（3540–3690）；内爆前 12 帧收缩高亮环；针尖暗核（保险）；**事件视界黑盘**（R×1.52 淡影 / 1.26 暗影 / 1.07 纯黑）；**前景盘**（下半圆 `0..π`）；前景螺旋吸积流；光子环（R×1.27 白环 + R×1.47 暖环 + 多普勒增亮弧 + 绕行热结）；**最后一缕光**（2946–3004 在环缘挣扎熄灭）；跨视界白热闪光环（2980–3070）；坍缩失控亮弧；黑洞成形第一下闪光 | 让黑洞"挡在教练机前面"，把被吞入的瞬间做成真实遮挡；光子环/亮弧压在机体上 |

> 角色层在透镜**之后**合成（见 §1.3），所以 far 在角色层之前并不被透镜扭曲；透镜只扭曲背景层。这是"黑洞有透镜弯折、飞船仍然清晰"的原因。
> 教练机在 `2970–2982` 淡出并由 near 黑盘承接；`T_SINK+2` 起不再绘制教练机。

---

## 6. 音频

### 6.1 BGM：8 场景循环（`Ch2CutsceneAudio`，`getMusicScene()`）

| 场景 | 名称 | 帧区间（`getMusicScene()`） | 时长 | 音乐性格 / 配器 |
|---|---|---|---|---|
| 0 | `VICTORY` 假胜利 | 150–450 | 5.00s | 温暖释然、C# 大调色彩（`MAJOR` 高）+ 轻铃/琶音/旋律；不给凯旋重拍，BASS/PULSE 压低，保留一点不安 |
| 1 | `SILENCE` 寂静 / 余波 / 黑暗 | 0–150、450–690、2980–3180、4440–4680 | 2.50 + 4.00 + 3.33 + 4.00s | 所有音乐层为 0，只剩极轻风声床（场景增益 0.004）；无火焰底噪 |
| 2 | `ANOMALY` 异常渐起 | 690–1160 | 7.83s | 稀疏、低频、不安；无旋律/铃；低频簇渐入 |
| 3 | `BIRTH` 黑洞成形 | 1160–1620 | 7.67s | 体量增大、紧张；脉冲/弦乐/低频簇一起堆叠 |
| 4 | `ESCAPE` 外逃 / 拖缆 / 缆断 | 1620–2460 | 14.00s | 旧「拉扯」激动层（PULSE/STRINGS/ARP/MELODY 全开） |
| 5 | `LOSS` 失去 / 慢镜头 / 独自漂移 | 2460–2980、3180–3300 | 8.67 + 2.00s | 旧「牺牲」挽歌层（STRINGS/MELODY/BELL 主导） |
| 6 | `COLLAPSE` 坍缩 / 内爆 | 3300–3840 | 9.00s | 旧「坍缩」层（PAD 压低、CLUSTER 拉满） |
| 7 | `RETRIEVAL` 归航 / 回收阵列 | 3840–4440 | 10.00s | 旧「回收」层（MAJOR 回归，弦乐 + 琶音 + 铃） |

**层强度表**（9 层：PAD / BASS / PULSE / STRINGS / ARP / MELODY / BELL / CLUSTER / MAJOR）：

| 场景 | PAD | BASS | PULSE | STRINGS | ARP | MELODY | BELL | CLUSTER | MAJOR |
|---|---|---|---|---|---|---|---|---|---|
| 0 VICTORY | .90 | .60 | .06 | .30 | .35 | .30 | .35 | 0 | .80 |
| 1 SILENCE | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 2 ANOMALY | .90 | .85 | .25 | .08 | .10 | 0 | 0 | .40 | 0 |
| 3 BIRTH | .95 | .92 | .60 | .40 | .35 | .15 | .10 | .55 | 0 |
| 4 ESCAPE | .90 | .90 | .80 | .70 | .50 | .55 | .18 | 0 | 0 |
| 5 LOSS | .85 | .75 | .35 | .95 | .30 | .85 | .60 | .08 | 0 |
| 6 COLLAPSE | .55 | .70 | .22 | .25 | 0 | 0 | .12 | .95 | 0 |
| 7 RETRIEVAL | .85 | .75 | .18 | .55 | .55 | .45 | .40 | 0 | .70 |

**结构与契约**：

- **32 秒无缝循环**：60 BPM，8 小节 × 4 秒 = 32s（`LOOP_SAMPLES = 1,411,200`）；C# 小调，第 8 小节 G# 属和弦 → 第 1 小节 C#m，循环点即自然终止式。
- **9 层配器**：PAD / BASS / PULSE / STRINGS / ARP / MELODY / BELL / CLUSTER / MAJOR；加法合成为主，慢起音 pad + 双失谐 + 合唱 + 拨弦/非谐钟；Schroeder 混响（4 comb + 2 allpass，左右不同延迟）。
- **立体声**：`audio.h` 输出 2 声道；左右不同失谐/混响延迟（`tests` 实测相关 0.90–0.97，既非双单声道也不反相）。
- **场景交叉淡化**：一阶平滑，时间常数 **0.30s**（约 0.9–1.0 秒完成 95% 过渡；旧 v1.2.31.1 为 ~1.2s，会让 450–690 寂静与 2980–3180 黑暗段残留前段音乐）。
- **起播**：`reset()` 后从场景 1（寂静）起播；150 帧处自然淡入假胜利。`setCutsceneMusic(true)` 由关变开（进入 `C2_ENDING`）时 `cutAudio.reset()`。
- **环境床**：风声床按场景 0.004–0.030；残火噼啪只出现在场景 4/5/6/7（0/1/2/3 不铺；黑洞成形段的稀疏火焰由 `sndFireCrackle` 事件承担）。
- **独立时钟**：BGM 由音频线程自己的采样时钟推进，不依赖过场 `timer`；ESC 暂停/存读档界面通过 `bgmOff` 冻结；BGM 与事件音效是两条独立总线。
- **接线（`game.h` `stepFrame()` 音频状态块）**：`ch2EndingScene = isSideScrolling && ch2Flow == C2_ENDING && 不在菜单/暂停/结算` → `audio.setCutsceneMusic(true)` + `audio.setCutsceneScene(endingCutscene.getMusicScene())`；离开时恢复 Ch2 BGM/静音。

### 6.2 音效（全部由 `update()` 的事件帧触发，共 92 个精确帧 / 106 次调用 + 9 条周期规则）

- 触发方式：`Ch2EndingCutscene::update()` 在 `t == X` 时调用 `AudioEngine::snd*`；**不写入 BGM 谱表**；时间轴暂停/读档时不会触发。
- 主要 `snd*`：`sndCutsceneBlast / sndDebrisRumble / sndMetalGroan / sndGlassBlowout / sndDebrisRain / sndDebrisLand / sndSystemTalk / sndSignalLock / sndCommsBeam / sndBell / sndGravityPulse / sndAlarmPulse / sndGravityRiser / sndHullCrack / sndGravityBirth / sndThrusterBurst / sndWingmanLock / sndExplosionSmall / sndFireCrackle / sndHeartbeat / sndBlackHoleCollapse / sndImplosion / sndMagLock / sndTransitionSwell`。
- 关键点：银铃 **242**（假胜利植入）与 **2980**（被吞）；心跳 **2980 / 3020 / 3090**；2382 是 `sndThrusterBurst + sndHullCrack`（不是爆炸）；内爆 3540 是 `sndBlackHoleCollapse + sndImplosion`；`sndTransitionSwell` 在 4440。

**逐段事件表**（帧 → 音效；部分行括注白闪/震动/存档标记）：

| 段 | 帧 → 音效 |
|---|---|
| 余波 0–150 | 2 `sndCutsceneBlast + sndDebrisRumble`（震动 24）；16 `sndMetalGroan`；26 `sndGlassBlowout`；70 `sndDebrisRain + sndMetalGroan`；96 `sndDebrisLand`；108 `sndSystemTalk`；118 `sndDebrisLand`；144 `sndSignalLock` |
| 假胜利 150–450 | 198 `sndCommsBeam`；242 `sndBell`（银铃第一次轻响）；300 `sndSystemTalk` |
| 寂静 450–690 | 488 `sndDebrisLand`；555 `sndSystemTalk`；618 `sndCommsBeam` |
| 异常 690–1160 | 690 `sndSystemTalk`；732 `sndMetalGroan`；776 `sndGravityPulse`；820 `sndAlarmPulse`；860 `sndDebrisLand`；898 `sndGravityRiser`；970 `sndSystemTalk`；1016 `sndGravityPulse`；1054 `sndMetalGroan`；1094 `sndHullCrack`；1130 `sndGravityPulse` |
| 黑洞成形 1160–1620 | 1160 `sndGravityBirth`（白闪 90、震动 26）；1188 `sndGlassBlowout`；1222 `sndMetalGroan + sndDebrisRain`；1260 `sndHullCrack + sndAlarmPulse`；1310 `sndGravityPulse`；1350 `sndDebrisRain`；1390 `sndHullCrack`；1430 `sndAlarmPulse`；1470 `sndGravityPulse`；1510 `sndMetalGroan`；1550 `sndDebrisRain`；1580 `sndGravityPulse`；1586 `sndThrusterBurst` |
| 外逃 1620–1870 | 1620 `sndThrusterBurst`（震动 16）；1672 `sndAlarmPulse`；1700 `sndHullCrack`（震动 12，熄火）；1702 `sndGravityStrain`；1706 `sndThrusterBurst`（熄火前咳嗽）；1732 `sndHullCrack`；1762 `sndGravityPulse`；1792 `sndThrusterBurst`；1842 `sndGravityStrain`；1860 `sndWingmanLock` |
| 拖缆 1870–2150 | 1870 `sndCommsBeam`；1880 `sndSignalLock`；1922 `sndGravityStrain`；1972 `sndThrusterBurst`；2022 `sndGravityStrain`；2046 `sndHullCrack + sndFireCrackle`；2076 `sndGravityStrain`；2116 `sndHullCrack` |
| 断缆/折返 2150–2460 | 2150 `sndHullCrack + sndExplosionSmall + sndMetalGroan`（白闪 120、震动 32）；2162 `sndGravityStrain`；2194 `sndThrusterBurst`；2250 `sndThrusterBurst`；2292 `sndGravityStrain`；2342 `sndSignalLock`（告别闪灯）；2382 `sndThrusterBurst + sndHullCrack`（白闪 36、震动 14）；2424 `sndGravityStrain` |
| 慢镜头 2460–2980 | 2460 `sndGravityPulse`（震动 8）；2580 `sndGravityStrain`；2700 `sndGravityPulse + sndMetalGroan`；2840 `sndGravityStrain`；2920 `sndHullCrack` |
| 跨视界/黑暗 2980–3300 | 2980 `sndGravityPulse + sndBell + sndHeartbeat`（白闪 165、震动 26、`bellRung=true`）；3020 `sndHeartbeat`；3090 `sndHeartbeat` |
| 坍缩 3300–3840 | 3300 `sndGravityPulse + sndDebrisRumble`；3400 `sndGravityStrain`；3430 `sndGravityRiser`；3460 `sndGravityStrain`；3540 `sndBlackHoleCollapse + sndImplosion`（白闪 255、震动 44、`collapseEventDone`/`deviceRevealed`）；3548 `sndDebrisRain`；3580 `sndDebrisRain`（震动 16）；3630 `sndMetalGroan`；3690 `sndDebrisLand`；3750 `sndDebrisLand` |
| 归航 3840–4440 | 3840 `sndSystemTalk`；3900 `sndCommsBeam`；3952 `sndMagLock`；4020 `sndCommsBeam + sndMagLock`（震动 8、`deviceAttached`）；4070 `sndSignalLock`；4118 `sndThrusterBurst`；4120 `sndSystemTalk`；4180 `sndSystemTalk`；4220 `sndThrusterBurst` |
| 淡出 4440–4680 | 4440 `sndTransitionSwell`（清零震动） |

**9 条周期环境规则**（`update()` 末尾，条件为 `t` 的取模）：

| 音效 | 条件 | 实际触发帧 |
|---|---|---|
| `sndFireCrackle` | `1220 < t < 3540 && t%53==0` | 1272, 1325, … 3498（43 次） |
| `sndFireCrackle` | `3690 < t < 4440 && t%127==0` | 3810, 3937, 4064, 4191, 4318（5 次） |
| `sndDebrisLand` | `40 < t < 180 && t%43==0` | 43, 86, 129, 172 |
| `sndDebrisLand` | `1230 < t < 1620 && t%61==0` | 1281, 1342, 1403, 1464, 1525, 1586 |
| `sndAlarmPulse` | `1160 < t < 3540 && t%180==0` | 1260, 1440, … 3420（13 次；与 1260 精确事件重合） |
| `sndGravityPulse` + 震动（`6+10×gravityAt()`） | `1160 < t < 3540 && t%150==0` | 1200, 1350, … 3450（16 次；与 2700、3300 的精确事件重合） |
| `sndThrusterBurst` | `1620 <= t < 2150 && t%70==0` | 1680, 1750, 1820, 1890, 1960, 2030, 2100 |
| `sndThrusterBurst` | `2180 <= t < 2420 && t%66==0` | 2244, 2310, 2376 |
| `sndThrusterBurst` | `4110 <= t < 4440 && t%110==0` | 4180, 4290, 4400 |

> 改时间轴/事件时必须同步：① `ch2_ending.h::update()`；② `audio.h::renderCutsceneToWav()` 的镜像事件表（`audio-designer` 已做自动逐条比对，92 精确帧/106 调用 + 9 周期规则 MATCH）；③ `tests/cutscene_audio_preview.cpp` 里的 `T_*` / `getMusicScene()` 副本（独立测试不 include `ch2_ending.h`）；④ `ch2_cutscene_audio.h` 的场景表。

### 6.3 离线 WAV 与验证

```bash
cd "v2.0.0/multiple code files"
./shooter --cutscene-audio /tmp/cutscene.wav     # 4680 帧 = 78.00s 立体声 WAV（循环 BGM + 事件音效）
```

实测（`/tmp/sfcut_docs.wav` / `/tmp/sfcut_docs2.wav`，2026-12-15，当前构建；与 audio-designer 的 `/tmp/sfcut_v2.wav` 数值一致）：

- 时长 **78.00s**、44.1kHz、立体声 16-bit、13,759,244 字节；**peak 0.546**（-5.26 dBFS，出现在 T_IMPLODE 59.0s 段）、**RMS 0.0491**（-26.18 dBFS）；`|v|>=0.9` 样本 0、削顶 0；左右 RMS 0.0489 / 0.0492、立体声相关 0.950。
- 静默帧（`framePeak<0.002`）共 **421 帧 = 7.02s**：8.58–9.25 / 9.27–10.30 / 10.57–11.50（寂静段，含 488/555/618 三个轻音效）、51.28–51.50 / 51.70–52.12 / 52.15–52.50（黑暗段心跳/银铃之间）、75.30–78.00（淡出尾）。
- 分段 RMS（含事件音效）：aftermath 0.061、victory 0.037、silence 0.011、anomaly 0.049、birth 0.066、escape 0.046、loss 0.044、dark 0.024、drift 0.029、collapse 0.076、retrieval 0.041、fade 0.012。
- `audio.h` 自检 `mode=cutscene`：逐 8 场景预热 78 块（≈1.81s）再测 42 块（≈0.98s）；场景 0/2..7 要求 `rms>=0.005 && peak<=0.961`，场景 1 要求 `rms>0 && <=0.002`、`< 音乐最小 rms 的 25%`、`peak<=0.02`。实测 `scene 0..7 rms = 0.0314 / 0.0001 / 0.0467 / 0.0619 / 0.0379 / 0.0274 / 0.0435 / 0.0325`，`musicRmsMin=0.0274 musicPeakMax=0.1955 silenceRms=0.0001 silencePeak=0.0005`。

**独立分析工具**：`tests/cutscene_audio_preview.cpp`（不依赖 SDL；纯 BGM，不含事件音效）

```bash
clang++ -std=c++11 -O2 tests/cutscene_audio_preview.cpp -o /tmp/audio_preview && /tmp/audio_preview
```

- Part A：完整 4680 帧（78.0s）按 `getMusicScene()` 8 场景渲染 → `/tmp/cutscene_bgm/timeline_4680.wav`；校验有限值、峰值、分段电平（寂静段明显低于音乐段但仍有风声床）、场景切换最大采样跳变。
- Part B：每场景 5s 预热 + 32s 循环 + 4s 接缝后尾段 → `/tmp/cutscene_bgm/scene_<n>_<name>.wav`；校验稳态 RMS/峰值、立体声相关、32s 循环接缝（原始跳变不超过局部 ±0.25s 最大值；64 采样平滑床连续；接缝窗口 RMS 与整体同量级；SILENCE 风声连续）。
- 实测 PASS：全局峰值 **0.292**、全局相关 **0.928**；音乐场景稳态 RMS 0.0441–0.0665、SILENCE 0.00014（corr≈0.00，去相关风声、不反相）；时间轴音乐段 RMS 0.0386–0.0759、寂静段 0.00013–0.00047；最大采样跳变 **0.0201**（1→0→1 与全部场景切换无爆音）；32s 接缝平滑床跳变/局部平均 0.48–1.63；接缝 ±0.25s RMS/整体 0.52–0.63（音乐，循环点换气略低）、SILENCE 1.09；SILENCE 接缝跳变 2.8e-5。

> 音频文件均为纯代码实时合成（`ch2_cutscene_audio.h` / `audio.h`），**无音频文件资源**；本过场无台词，因此**无配音**。

---

## 7. 存档兼容（v7）

- **版本号不变**：`SAVE_FORMAT_VERSION = 7`、`SAVE_GAME_VERSION = 10231`；`save_system.h` 注释更新为"v7: 结尾过场兼容槽位（自动播放后保留）/动画帧等状态"。
- **`visit()` 字节布局与 v1.2.31.1 完全一致**（顺序即字节顺序）：
  1. `timer`、`shipStartX`、`shipStartY`
  2. `thrust`、`thrustMeter`
  3. `shakeTimer`、`shakeX`、`shakeY`
  4. `flashAlpha`
  5. `collapseEventDone`、`deviceRevealed`、`deviceAttached`、`bellRung`、`silentStarted`
  6. `shards[]`（`x,y,vx,vy,rot,rotV,size,kind,active`）
  7. `animFrame`、`waitingForEnter`、`ackedCue`、`prevEnter`（v7 兼容字段）
- **v7 兼容字段语义已变**：
  - `waitingForEnter` 恒为 `false`、`ackedCue` 恒为 `-1`、`prevEnter` 恒为 `false`；`isWaitingForEnter()` 恒 `false`、`getAckedCue()` 恒 `-1`；
  - `animFrame` 仍每帧 `++`（与 `timer` 同步），用于手持呼吸/颗粒/火焰/尘埃等；
  - 保留这些字段只为不改动 `visit()` 字节布局（不升 v8）。
- **读档行为**：过场中仍可 ESC 暂停并存/读档；读档后从 `timer` 续演（`--selftest` 验证"过场中段整机存档往返"）。
- **旧 v7 过场中段存档（v1.2.31.1 留下的）**：**能读**（布局一致）但**节拍错位**—`timer` 数值直接按新时间轴解释：
  - 旧 `T_BIRTH=240` 现在落在新假胜利段（新 `T_HOLE=1160`）；旧 `T_STRUGGLE/SACRIFICE/COLLAPSE` 等时刻全部不同；旧档 `timer` 范围是 0..4520，而新 `T_DONE=4680`，所以旧档读进来后大多落在新时间轴中段（例如旧 `T_SINK 3060` → 新 3060 为跨视界后的黑暗/漂移段；旧 `T_IMPLODE 3580` → 新 3580 为内爆后 40 帧）。
  - 旧档的 `waitingForEnter=true` 会在下一帧被清为 false；旧的 `ackedCue`/台词进度不再有意义；旧 `shards` 可继续演；旧 `flashAlpha`/`shakeTimer` 会在数帧内衰减。
  - **建议**：旧过场中段存档（v1.2.31.1 在过场中保存的 AUTO/手动档）不建议读取；过场起点存档（`timer≈0`）与章前存档不受影响。若要避免误解，可在测试时用 `--mknodes` 的 n34 节点重走。
- **C2_ENDING 的 AUTO 存档**：进入过场时写 AUTO（`timer` 很小）；`C2_ENDED` 不写 AUTO（避免结算态覆盖）。
- **自动存档点**：每章开始 + Ch2 每次 `enterCh2Flow()` 段落切换（`C2_ENDED` 除外）。

---

## 8. QA 与 selftest

### 8.1 `--cutscene-qa`（审片截图）

```bash
./shooter --cutscene-qa [outdir] [frames]
#   frames 省略 → 62 个默认关键节拍；也支持 "a:b:step" 连续取帧，或逗号列表
#   默认 outdir = /tmp/sfss_cutscene_qa；文件名 cut_%04d_p<phase>.bmp
```

- **v1.2.31.2 变化**：默认帧改为 **62 个新节拍**（覆盖 0..4660）；**不再模拟 ENTER**（过场自动播放）；截图前清零 `shakeTimer/shakeX/shakeY`；每帧打印 `frame / phase / warp / holeR / shards`。
- 默认帧表（62 帧）：
  `0, 40, 80, 150, 240, 320, 420, 500, 600, 690, 760, 850, 930, 1020, 1100, 1160, 1240, 1320, 1400, 1480, 1560, 1620, 1700, 1780, 1870, 1900, 1960, 2040, 2100, 2152, 2200, 2260, 2330, 2350, 2384, 2440, 2460, 2560, 2700, 2850, 2970, 2984, 3040, 3120, 3240, 3300, 3420, 3520, 3542, 3580, 3640, 3760, 3840, 3920, 3990, 4024, 4100, 4200, 4320, 4440, 4560, 4660`
- 实测（当前源码重建后复跑）：`wrote 62 frames to /tmp/docs_cutscene_qa2 (PASS)`，exit 0；覆盖 Phase 1..10（余波/假胜利/寂静/异常/黑洞/外逃/失去/坍缩/归航/淡出）。

### 8.2 `--selftest`（当前构建：`RESULT: PASS`，exit 0；69 处 PASS / 0 FAIL，含音频 `limiter=PASS`）

过场相关断言（`game.h` 的 `runSelfTest`）：

| 断言 | 覆盖内容 |
|---|---|
| Aggregatrix death enters ending cutscene | Boss `deathTimer>=140` 直接切 `C2_ENDING`；`ch2EndingStarted`；`wingman` 停止 |
| ending cutscene auto-plays without dialogue or ENTER | 90 帧内不按键 `timer` 持续前进（`>= t0+88`），`isWaitingForEnter()` 恒 false |
| ending cutscene state round-trips through save | 过场中段 `serializeAll()` → 反序列化 → `timer` 回读一致；再跑 24 帧后读档不崩 |
| trainer crosses the horizon (silver bell rung) | `T_SINK+40` 时 `bellRung == true` |
| well implodes; comms array revealed intact | `T_IMPLODE+40` 时 `collapseEventDone && deviceRevealed` |
| comms array locks onto NightElf | `T_ATTACH+80` 时 `deviceAttached` |
| cutscene auto-plays through to C2_ENDED (no Ch2 epilogue narration) | 自动播完后 `ch2Flow == C2_ENDED`、`!inNarration`、Boss defeated |
| cutscene hands off directly to mission complete | 60 帧内 `missionComplete == true` 且 `!inNarration`（无 Ch2 结局旁白） |
| chapter 3 opening recaps chapter 2 ending and starts at the wreck | Ch3 开场 12 页含 `Aggregatrix` / `black hole` / `Bryssa wakes` |
| 对比抓帧 | `06c_ending_open` … `06m_ending_retrieve`、`07_ended`（`/tmp/sfss_ch2_qa/`） |
| 音频自检 `mode=cutscene` | 8 场景逐场景 RMS/峰值（见 §6.3） |

> **2026-12-26 v1.3.2 说明**：本节为 v1.2.31.2 快照（69 处 PASS）。v1.3.2 `--selftest` 现为 **94 处 PASS / 0 失败**（含存档健壮性、BGM 连续性、无障碍设置往返等；终验数字见 README / CLAUDE / DEVELOPMENT_LOG）；`--cutscene-qa` 62 帧 PASS 且与 v1.2.31.2 逐字节相同（P2 性能补丁曾改全局 `ArtFX::fillPoly` 导致 58 帧星芒/微尘差异；已收窄为 Ch3 专用 `ArtFX::fillPolyFast`、原 `fillPoly` 恢复基线，62/62 逐字节恢复）；`--cutscene-audio` 4680 帧 / 78.0s，WAV SHA-256 仍为 `efd37a24…932d`（音频变体白名单**排除全部过场 SFX**；voice ducking 改为平滑包络：attack 10 ms / release 90% 380 ms，过场 BGM 时钟与事件表未变）。

### 8.4 无障碍与 2026-12-26 回归（继承自 README / CLAUDE）

- **`REDUCE SHAKE` / `REDUCE FLASH`（OPTIONS，默认 OFF）**：只缩放 Ch2 过场绘制的震屏位移与白闪 alpha（在 `Game::drawCh2EndingFrame` 外层临时缩放，不改 `Ch2EndingCutscene` 存档字段）；**78.0s 时间轴、事件帧（92 帧/106 调用/9 规则）、碰撞、音频、存档字段全部不变**；默认 OFF 时与 v1.2.31.2 像素/时间轴一致。
- **震屏修复回归**：`warpLens` 二次叠加已修（见 §1.3）；`cameraAt()` / 时间轴 / 镜头关键帧未改；`--cutscene-qa` 62/62 帧与基线逐字节相同（P2 收窄为 Ch3 专用 `fillPolyFast` 后；`ArtFX::fillPoly` 保持基线）；`tests/cutscene_audio_preview.cpp` PASS；`--cutscene-audio` WAV SHA-256 不变。

> 其它：`--test` Option 6 直接进过场（`begin(332,294,420,336)`，纯画面自动播放）；`--mknodes` 的 `n34_ch2_boss_dying.sav` 描述为"链式爆炸演出 → 纯画面结尾过场 → MISSION COMPLETE"。

### 8.3 README 用图（`art/readme/v1.2.31/`）与重截方法

**图片与视频状态**：本目录的 11 张过场节拍图 + `ch2_ending_storyboard.png` 已于 **2026-12-15 按新过场重新截取**（原 v1.2.31.1 的 ENTER/4520 帧版本 `ch2_ending_{aftermath,birth,struggle,collapse,retrieve}.png` 已被替换；旧 `ch2_ending_enter_wait.png`、`ch2_ending_transition.png` 已删除）。另附 **`ch2_ending_preview.mp4`**（78.0s / 800×600 / 30fps / H.264 + AAC；由 `--cutscene-qa 0:4678:2` 全序列 + `--cutscene-audio` 混音合成，可直接审片看完整演出与 8 场景配乐/音效；18MB，仅供开发审阅，未入库到发布包）。若后续再改过场时间轴/构图，需按下方方法重截并替换。**`README.md` 尚未同步这些新图与 What's New**。

当前文件（12 张，2026-12-15 重截）：

| 文件 | 对应 QA 帧（建议） | 内容 |
|---|---|---|
| `ch2_ending_aftermath.png` | 余波段（0–80，如 40 / 80） | Boss 白闪余波、冲击环/残片/红灯 |
| `ch2_ending_victory.png` | 420 | 假胜利：绿灯/晨光/双机摇翼 |
| `ch2_ending_silence.png` | 600 | 寂静：两机悬停 |
| `ch2_ending_anomaly.png` | 1020 | 异常：绿灯闪烁、尘埃浮起、针尖黑洞/透镜 |
| `ch2_ending_birth.png` | 1320 | 黑洞成形：破口/残火/吸积盘 |
| `ch2_ending_struggle.png` | 1900 | 拖缆外逃（`T_TETHER+30`） |
| `ch2_ending_snap.png` | 2152 | 缆断（`T_SNAP+2`） |
| `ch2_ending_sacrifice.png` | 2940 | 慢镜头坠落（`T_LOSS+480`） |
| `ch2_ending_collapse.png` | 3542 | 内爆（`T_IMPLODE+2`） |
| `ch2_ending_retrieve.png` | 4030 | 磁锁接合（`T_ATTACH+10`） |
| `ch2_ending_fade.png` | 4560 | 淡出 |
| `ch2_ending_storyboard.png` | — | 分镜拼图（由上述节拍合成） |

重截方法：

```bash
cd "v2.0.0/multiple code files"
./shooter --cutscene-qa /tmp/sfss_cutscene_qa
# 选取 /tmp/sfss_cutscene_qa/cut_0420_p2.bmp 等 → 转 PNG 覆盖 art/readme/v1.2.31/ 对应文件
# 分镜拼图按上一轮流程重新合成 ch2_ending_storyboard.png
```

> `ch2_ending_aftermath.png` 的精确帧未在代码中固定（余波段 0–80 均可）；若需与旧图构图对应，建议用 40 或 80。**README.md 本次未更新**（仍是 v1.2.30 发布内容）；发布时需同步 README 的 What's New / 截图引用。

---

## 9. 与 Ch3 开场 / Ch4 的叙事交接与已知风险

- **Ch2 结尾没有旁白**：`C2_ENDING` 播完 → `C2_ENDED`（黑底）→ MISSION COMPLETE → 玩家选 NEXT CHAPTER → **Ch3 开场 12 页**（`game.h:5950–5965`，`docs/CH3_OPENING_NARRATION_DRAFT.md`）：
  - P02–P08 回顾"胜利错觉 → 寂静 → 异常 → 黑洞 → 双机外逃（拖缆断/折返）→ Bryssa 被吞 → 井闭合/阵列完好 → 独自归航/银铃沉默/任务完成"；
  - P09–P12 落到 Ch3 起点：`Unknown time. Unknown place.` → Bryssa 在教练机残骸醒来 → 能量被碎片抽走 → 找碎片/找出口。
- **`startCh2Epilogue()` 已删除**；`ch2EpilogueStarted` 保留为"过场已交接"标记（存档兼容）；过场结束不再写 Ch2 结局旁白。
- **与 Ch4 的既有矛盾（未动）**：Ch3 结尾 `Bryssa was pulled out of the maze. / The signal had led them home.` 与 Ch4 开场 `The comms array came home. / Bryssa did not.` 读起来冲突；Ch3 开头的措辞（`She came back alone.`、`swallowed her`、`wakes in the wreck`）**不新增矛盾**，但无法根治。最小副作用建议（改 Ch3 结尾一行，未实施）见 `docs/CH3_OPENING_NARRATION_DRAFT.md` §4.3。
- **`21395` 伏笔变弱（已知代价）**：旧过场台词 `Fly, 21395.` 删除后，Ch4 `Bryssa calls me 21395. That's not her.`（`ch4_nest.h:974`）失去最直接的情感铺垫。`21395` 仍在 Ch1/Ch2 开场（`game.h:5929/5942/5945`）、Ch2 门禁（`game.h:4142`）出现，玩家仍能理解"21395 = Martha 的飞行代码"；只是"这是 Bryssa 最后一句话"的分量变弱。不建议为补这点把台词塞回纯画面过场或 Ch3 开场。
- **`Wisp`**：旧过场台词删除后，Wisp 仍由 Ch2 Boss 战前僚机对话（`game.h:4531`）与 Ch3 INTRO（`ch3_glass_palace.h:516`）承接。
- **银铃**：过场保留两次响（242 假胜利轻响 + 2980 被吞）；Ch3 开场 P08 用旧原句收"一路没响"。
- **Ch4 开场与 Ch3 开场**：Ch3 开场不提前提 `three days` / `signal` / `Nest` / `three fighters`；这些留给 Ch4。

---

## 10. 已知取舍与后续可打磨

- **纯画面没有台词**：承担了"读不出任务名/银铃来历/21395 含义"的代价；用回环符号（绿灯、闪灯、摇翼、银铃、拖缆）与 Ch3 开场文字补足。若未来要加回文字，建议用**可跳过/关闭**的极简字幕或仅保留 Ch3 开场，不要恢复 28 条 cue 与 ENTER 打断自动播放。
- **固定 78.0 秒**：虽可 ESC 暂停，但无法逐句停顿等读字；首刷玩家可能错过"假胜利→异常"的细节（如绿灯闪烁、银铃银光）。可考虑后续在 OPTIONS 提供"过场慢速/字幕"开关（当前无）。
- **BGM 32 秒循环**：长段落（外逃 14s、归航 10s）会听到约半循环；当前场景层变化 + 音效掩盖了重复感；若需更强变化可做 64s 双循环变体。
- **黑洞几何化**：吸积盘/光子环以椭圆弧近似；近景下仍能看出 2D 椭圆风格；如需更电影化可加体积尘/噪声扰动。
- **音效质感**：全程序合成，偏复古合成器；若允许音频文件可替换录音素材。
- **2026-12-26 状态**：`warpLens` 二次震屏已修（背景/角色均 1×；`cameraAt()` 未改）；过场 SFX 全部排除在确定性变体白名单外（WAV 逐字节不变）；`REDUCE SHAKE`/`REDUCE FLASH` 只缩放视觉（默认 OFF 时 62/62 帧 QA 与旧版逐字节一致）；P2 性能补丁最终只新增 Ch3 专用 `ArtFX::fillPolyFast`，原 `ArtFX::fillPoly` 不变（此前全局改动曾使 58 帧 Ch2 星芒/微尘像素变化，已回退收窄）。其余取舍（无台词、固定 78.0s、32s 循环、中段存档节拍）不变。
- **过场中段存档节拍错位**：v7 布局兼容的代价；若未来再大改时间轴，建议在 `visit()` 增加 `cutsceneTimelineVersion` 字段并把 `SAVE_FORMAT_VERSION` 升到 8 以拒绝旧过场档（只改 `SAVE_GAME_VERSION` 不会作废旧档）。
- **README / voice**：`README.md` 未同步新过场；`voice/` 仅有 ch1/ch2 的 182 个 WAV；Ch3 开场 12 页暂无 WAV，运行回退合成电报音（详见 `docs/CH3_OPENING_NARRATION_DRAFT.md` §4.4 与 `CLAUDE.md`）。
