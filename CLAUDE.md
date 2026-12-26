# HUNTRESS: ECHOES FROM THE WELL — Claude Code 备忘录

## 项目信息

- **语言**：C++11, SDL2
- **源码**：`v2.0.0/multiple code files/`（53 个头文件 + 2 个 .inc（ch3 逻辑分片）+ 1 个 main.cpp；v1.3.0/1.3.1 起 Ch3 拆为 8 个头文件，**v1.3.2 新增 `ch3_mirror.h` / `ch3_crystal.h` / `ch3_scenes_1a1b.h`**（Ch3 共 11 个）与全项目 UI 的 **`ui_style.h`** + 2 个 .inc）\
  旧单文件存档：`v2.0.0/space_shooting ver1.2.20 single-file archive.cpp`
- **编译命令**：
  ```bash
  cd "v2.0.0/multiple code files" && make
  ```
  或手动：
  ```bash
  cd "v2.0.0/multiple code files" && clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -D_THREAD_SAFE main.cpp -o shooter -L/opt/homebrew/lib -lSDL2
  ```
- **开发用运行参数**：
  ```bash
  ./shooter              # 正常游玩
  ./shooter --test       # 主菜单显示隐藏的 TEST 入口（可直进 Ch1–Ch4、Ch3 1D 棱镜炮/2F 镜之布莱萨、第二章结尾过场）
  ./shooter --selftest   # 存档/流程自检（无窗口，0=PASS；存档写 /tmp，不动玩家存档；含过场自动播放/中段存档往返/Ch3 开场 12 页/Ch3 1A→Boss→过场→收束旁白→Ch4 等；v1.3.2 94 处 PASS：70 原 + 16 存档健壮性 + 6 BGM 连续 + 1 无障碍 + limiter）
  ./shooter --cutscene-qa [outdir] [frames]   # 第二章结尾过场审片截图（纯画面自动播放；默认 62 个新节拍；不再模拟 ENTER；关键节拍 / a:b:step / 列表）
  ./shooter --cutscene-audio /tmp/cutscene.wav # 结尾过场立体声离线 WAV（78.0s / 4680 帧：8 场景循环 BGM + 事件音效）
  ./shooter --mknodes    # 生成/刷新 35 个节点存档到 saves/（Ch1–Ch3；n35_ch3_start.sav = 第三章迷宫门口入口；v1.3.2 清理伴随文件、不留 .bak）
  # 第三章独立无头门禁（v1.3.2：T0–T14，6076/0，13,553 帧 / 17 AUTO；T13 1A 巨镜 102 / T14 1B 水晶 219；v1.3.1 为 T0–T12 / 3201）：
  clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -D_THREAD_SAFE tests/ch3_smoke.cpp -o /tmp/ch3_smoke -L/opt/homebrew/lib -lSDL2
  SDL_VIDEODRIVER=dummy /tmp/ch3_smoke   # 退出码 0 = PASS
  # 2026-12-26 新增门禁（均无窗口、exit 0 = PASS）：
  #   tests/ch3_lock_graph.cpp  1,295/0（静态 734+几何 550+状态 11；39,600 态/91 目标/0 死端/最短 25；9/9 变异；不链 SDL）
  #   tests/save_system_test.cpp 122/0；tests/audio_sfx_variation.cpp 69/0；tests/accessibility_test.cpp 78/0
  #   编译命令见 README Developer commands 与各测试文件头注释
  ```
- **SDL2 安装**：`brew install sdl2`
- **GitHub 仓库**：`Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well`
- **平台发布**：官方只发布 macOS `.app`；Windows 无官方二进制，构建指南在 `docs/BUILD_WINDOWS.md`（MSYS2 MinGW-w64 + SDL2），`art/icon/huntress/Huntress.ico` 供 Windows 构建嵌入

## 配套工具：Asset Studio 素材工坊

- **进入网址**：**http://127.0.0.1:8791/**　（忘记网址时就查这里）
- **位置**：`tools/asset_studio/`（独立于游戏源码，**主游戏零改动**）
- **启动**（自动编译 + 起服务 + 开浏览器）：
  ```bash
  tools/asset_studio/studio.sh
  ```
- **用途**：浏览 / 预览 / 创作游戏全部美术素材与 BGM / 音效（当前共 115 项，其中音频 62 项），
  补回 TEST 模式退役后失去的"素材草稿箱"；存档系统管"从任意节点测玩法"，工坊管"做素材"
- **画廊 0.2.6（2026-12-08）**：Aggregatrix 7 状态 + 全屏研究室预览、HUD 自动充能/半心描述、5 个 Aggregatrix 音效；NightElf 定稿 / 训练机·雨燕 / 训练机升级·狮鹫 / 树妖 / 德鲁伊·幽光已入册 —— 命令面板（⌘K）、收藏/最近、
  逐帧时间轴（`--frame`）、真实波形（`/api/waveform`）、钉住对比、深链分享、
  零件关系、缓存管理、快捷键；新增 `tests/ui_smoke.py` 无头浏览器 UI 冒烟（`make ui`）
- **常用命令**：
  ```bash
  cd tools/asset_studio
  ./assetstudio --verify-all          # 批量自检（所有图片素材 × 所有状态）
  ./audiopreview --verify-all         # 批量自检（5 条 BGM + 57 个 SFX = 62 项音频）
  python3 registry/scanner.py         # 未登记检查（绘制 + snd* 音频入口 vs 注册表）
  make server                         # 编译 + 起服务
  ```
- **文档**：`SPEC.md`（设计与建设过程中的发现）、`DEVELOPMENT_LOG.md`（独立开发日志，从 0.1.0 起）
- **关键前提**：本作素材是 C++ 绘制代码而非图片文件，工具直接调用游戏真实绘制代码渲染，
  以保证预览与游戏画面永不漂移

## 上下文恢复

- 每次对话开始或 compact 之后，必须阅读 `DEVELOPMENT_LOG.md` 了解最新开发进展和最近版本变更
- 阅读本文件中的"当前开发状态"了解正在进行的任务和下一步计划

## 当前开发状态

### 当前焦点

- **v1.3.2 已发布（2026-12-26；GitHub Release `v1.3.2`）** — **1A/1B 改版 + 「冷玻璃 · 静信号」全项目 UI/美术轮 + 2026-12-26 健壮性 / 无障碍 / 门禁 / 性能 / 音频轮**；存档 **v10 / 10302**（v9 及更早不兼容）。
  - **发布包**：`v2.0.0/Release Version/Huntress: Echoes from the Well ver1.3.2.app` + `Huntress: Echoes from the Well ver1.3.2.zip`（GitHub 资产名 `Huntress.Echoes.from.the.Well.ver1.3.2.zip`）；zip **25,317,683 bytes**，SHA-256 `ae07a8cba63b74f70078ed5655a5ebca7cdc7dd4d43f705b5a8e058275f4cc2c`；tag `v1.3.2` → commit `11723fc5765b23f5b0fd2a796e57aa60c668fcad`；Release URL：https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.2 ；`.app` CFBundle 1.3.2、codesign valid、SDL2 bundled、icon + voice included，打包 app `--selftest` 94/0。
  - **工作线 ① — 1A/1B 改版（2026-12-17，save v10）**：1A 空厅 + 中央巨镜（Shift 边沿 582f ≈ 9.7s 演出 → pair 1；只裂不碎）；1B 无怪、双 `水晶20`（各 20 发 Space）→ 光子 14f → `水晶8` 心脏（慢 Bezier 480f / R1=150 快转 / R2=88 分裂 8 棱锥 / 72f 门管线）→ pair 2；15 个新 SFX；`ch3_mirror.h` / `ch3_crystal.h` / `ch3_scenes_1a1b.h`。设计/数值见 `docs/CH3_1A_1B_REDESIGN.md`。
  - **工作线 ② — 2026-12-26 健壮性 / 无障碍 / 门禁 / 2F 性能 / 音频**：存档 `.bak` 回退 + 原子写 + 精确 payload；OPTIONS 5 行 `REDUCE SHAKE`·`REDUCE FLASH`；`ch3_lock_graph` 1,295/0；2F 过场 P1–P4（Ch3-only `fillPolyFast`，Ch2 62/62 逐字节）；Ch2 `warpLens` 单次震屏；Ch4 `drawScreenFx` 消费 `flashTimer`；10 个 gameplay SFX 3-take + 平滑 ducking。
  - **工作线 ③ — 2026-12-26「Cold Glass, Quiet Signal / 冷玻璃 · 静信号」全项目 UI/美术轮**：Ch3 全 21 房 + 1A/1B + 2F boss/过场 + HUD + 地图；Ch4 全套美术；全项目菜单/读档/旁白/对话/HUD（新 `ui_style.h` 231 行；`ch2_boss.h` HP 条；`game.h`、`save_menu.h`、`narration.h`、`dialogue.h`、`ui.h`）；语义色（琥珀=可互动/焦点，钢银青=结构，薄荷=能量/已解，绯红=危险，紫=镜/回声）——**设计/数值/碰撞/时序/提示文案/存档/音频触发均未变**；读档行溢出修复（最长行 x=725 / 行 748 / 面板 758）；暂停世界飘字残影修复（`suppressWorldFloats()`）；地图 3 行 scale 2 图例、`[YOU]` 徽章移到砖标题行；1J/1N toast 抑制。
  - **Cold Glass 关键文件/哈希**：`ui_style.h` 231 行（新增）；`ch3_art.h` 7,835 行 / 425,153 bytes sha256 `558bb0ce7dea5b6b…`；`ch3_paint.h` 2,484 行 sha `c3e2b79c9432…`；`ch3_scenes_1a1b.h` 2,733 行 / 145,921 bytes sha `493e0857f05e2bf1…`；`ch3_cinema.h` 6,304 行 / 367,720 bytes sha `23273ad04245…`；`ch3_map.h` 2,633 行 / 124,264 bytes sha `86033b6cf946…`；`ch4_nest.h` 3,973 行 / 209,374 bytes sha `f56210f3a653…`；`game.h` 7,330 行；`ch2_boss.h` 1,716 行；`dialogue.h` 349；`save_menu.h` 481；`narration.h` 211；`ui.h` 232 行。
  - **指标（同帧均值，前→后）**：rooms 1C–2F lum 37.75→23.81 / warm 6.64→1.30% / edge 11.15→7.19 / hiEdge 15.20→9.18；1A 34.99→23.43 / edge 10.23→6.78；1B 38.95→28.78 / edge 12.34→8.52；boss 43.28→29.00 / edge 12.89→7.76 / hiEdge 17.16→10.61；cutscene warm 10.34→0.06% / gold 1.91→0.02% / edge 5.77→3.45 / hiEdge 7.15→3.78；map warm 5.29→0.93% / hiSat 63.62→40.21 / edge 11.66→8.99；in-room UI warm 7.24→1.34% / edge 12.28→8.05。Ch2 参考：lab 16.7/3.8、gate 17.7/3.8、Aggregatrix 19.5/5.4、ending aftermath 19.7/3.2。
  - **最终验证（2026-12-26 最终代码）**：`make -B` 0 warnings；`-Wall -Wextra` 10（同基线；新/重绘 Ch3 art/1a1b/cinema/HUD/map、UI、Ch4 均 0）；`--selftest` **94/0**；`ch3_smoke` **6076/0**（13,553 帧 / 17 AUTO；T13 102 / T14 219）；`ch3_lock_graph` **1,295/0**（39,600 态 / 91 目标 / 0 死端 / 9/9 变异）；`ch4_smoke` 15/0；`save_system_test` 122/0；`audio_sfx_variation` 69/0；`accessibility_test` 78/0；`ch3_qa --all` **235 张 / 513 检查 / 0 失败**（最终美术重拍）；`--cutscene-qa` **62/62 逐字节相同**；`--cutscene-audio` 4680f / 78.0s，WAV sha256 `efd37a24…932d`；`--mknodes` 35/35 + reload 35（无 `.bak`）；性能（clean `-O1` ×3，22 场景）**全部 avg 4.41–9.81 ms、全部 p95 4.64–10.09 ms**（`2F_cutscene_500` 9.53/9.56/9.81；`map_overlay_2B` 8.92/8.91/9.09；`2F_boss_p3` 5.98/5.99/6.21；1A 5.68–6.02（idle 5.68–5.79）；1B crystals 7.76–7.77 / heart 8.26–8.61；默认 flags QA：2F 9.88、map 9.39、1A 5.88、1B heart 9.11；Ch4 自测 1.79–2.69）。
  - **证据 / 文档**：`art/readme/v1.3.2_ch3/`（235 PNG、9 联表、`before_after_art.png`、perf run1-3、README/manifest）；`art/readme/v1.3.2_ui/`（01–22 屏、`contact_ui_final.png`、Ch4 3 表 + 27 帧、ingame 8 帧）；`docs/CH3_ART_UPGRADE.md` §12、`docs/CH3_EASTERN_PALACE_REMAKE.md` §11.7–11.8、`docs/CH3_MAP_COMPASS.md` §12.7、`docs/CH3_1A_1B_REDESIGN.md` §9.1；README What's New；`DEVELOPMENT_LOG.md` 2026-12-26 补充 2；独立 art-critic 复审 PASS A–H（无 P0，唯一 P1 地图 `[YOU]` 已修）。
  - **FROZEN DOCX**：`docs/第三章镜宫流程_大白话.docx` chmod 444 / 8,525,139 bytes / sha256 `b4754570715d0477aeca48956cf5e8af611ce55576e1c839c02bbed735ba54ec` / mtime 2026-12-26 01:20:06；是 **Cold Glass 美术轮之前**的捕捉/文字（流程与内容仍有效）；**不要重建**（`build_docx.py` 默认拒绝；`HUNTRESS_WALKTHROUGH_DOCX_REBUILD=1` 仅用户明确要求时）。
  - **上一版**：[v1.3.1](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.1)（2026-12-15，save v9）；`art/readme/v1.3.1_ch3/` 为历史基线；`art/readme/ch3_walkthrough/` 为冻结 DOCX 资产（只加了冻结说明，未重生成）。

### 发布前工作树（历史，已并入 v1.3.2）

#### 2026-12-26 健壮性 / 无障碍 / 门禁 / 性能轮（Cold Glass 之前；已并入 v1.3.2）
- **2026-12-26 发布前工作树补充（`Ver 1.3.2-dev`，存档 v10；Cold Glass 美术轮之前；已并入 v1.3.2）**：在 12-17 1A/1B 改版之上完成健壮性 / 无障碍 / 门禁 / 性能一轮（详表见 `DEVELOPMENT_LOG.md` 2026-12-26 条目；最终数字与 Cold Glass 轮见上）——
  - **存档健壮性**：`.bak` 隐藏备份轮换 + 点前缀 `.tmp` + fsync + 原子 rename；主档坏/缺 → 回退 `.bak`（`BACKUP` 槽位 + `LOADED FROM BACKUP`）；payload 精确消费（截断/尾字节拒绝）；失败整份回滚；槽位明确原因（`OLD SAVE (v9)` / `NEWER SAVE (v11)` / `DAMAGED - ...`）；旧档槽位禁 `LOAD ANYWAY`；AUTO 失败 HUD 飘字 `AUTOSAVE FAILED` + 暂停页 `AUTOSAVE FAILED - WILL RETRY` + 下一边界重试；`GAME SAVED` 停 54 帧 + 暂停 toast；`settings.dat` v2（`reduce_shake`/`reduce_flash`，v1 兼容）；暂停子菜单 BGM 连续（`pausedSubmenu`）；`startJustEntered`；`--mknodes` 不留 `.bak`；**`SAVE_FORMAT_VERSION` 仍 10**；`tests/save_system_test.cpp` 122/0；selftest `[persist]` 16 项。
  - **无障碍（OPTIONS 5 行：AIM ASSIST / VOICE LANG / REDUCE SHAKE / REDUCE FLASH / SOUND）**：`REDUCE SHAKE` / `REDUCE FLASH` 默认 OFF，写 `settings.dat`、**不入存档**；只缩放视觉震屏/白闪（Ch3 1A/1B/2F、Ch4、Ch2 Boss、Ch2 结尾过场；Ch1/Ch2 Boss 整屏 `shakeTex` 位移归零）；时间轴/事件/碰撞/伤害/掉落/音频/存档全不变；`HUNTRESS_REDUCE_SHAKE` / `HUNTRESS_REDUCE_FLASH` 环境变量供探针覆盖；`tests/accessibility_test.cpp` 78/0；selftest `ui accessibility=PASS`；已知残余：`ch3_cinema.h` 冻结美术内建白闪（2F DYING 末段 p>0.82、ENDING beat5 `cutCameraAt` ~8px spike）无法从 view 缩放。
  - **门锁图门禁**：新增 `tests/ch3_lock_graph.cpp`（独立无头、不链 SDL）：**1,295/0**（静态 734 + 几何 550 + 状态 11）；39,600 态 / 91 目标 / 0 死端 / 最短 25；9/9 变异；`WARN` 2D 无炮 299（可逆、非软锁）；读 `roomDefs()` / `doorPassable()` / 镜·水晶常量，不硬编码门表；与 `ch3_smoke` 真实输入路线互补。
  - **Ch3 / Ch4 / Ch2 / 音频**：1A 提示/世界 cue/触发统一 r96（`mirrorPromptVisible()`；`(400,481)` 无提示无 cue、`(400,470)` 有；`ch3_scenes_1a1b.h` 仅 2 行 cue 修正 → 仍 2,602 行 / **134,942 字节 / sha256 `79d5d465…ddd0a9`**）；1B 打未分裂心脏三态 `FEED THE OUTER CRYSTALS` / `THE HEART FEEDS THE SPAN` / `THE HEART IS AWAKE`（删 `THE HEART IS SEALED`）；`Ch3Mirror::autoSave` 死字段删除；`interactWas` 非存档 + `suppressHeldInput()`（finishLoad/倒计时/enterRoom/1A 冻结/死亡）；Ch2 `warpLens` 震屏不再二次叠加（bg/actor 均 1×；`cameraAt()` 未改；62 帧逐字节不变）；Ch4 `drawScreenFx` 真正消费 `flashTimer`（环破 20 / 井壳 40，α=min(255,flashTimer×4)；FINISHED 仍 `drawFinalFlash`；`ch4_smoke` 15/0）；音频 10 个 gameplay SFX 确定性 3-take 变体（±0.5 半音 / ±1.5 dB；过场 SFX 全部排除 → `--cutscene-audio` WAV sha 不变 `efd37a24…932d`）+ voice ducking 平滑包络（attack 10ms / release 90% 380ms；`duckBgm` 可选未接）；`tests/audio_sfx_variation.cpp` 69/0。
  - **2F 过场性能（P1–P4，2026-12-26 终验）**：`ch3_cinema.h` 不透明填充走 `SDL_BLENDMODE_NONE` + 去两处死填充 + `vignetteBaked`；**新增 Ch3 专用 `ArtFX::fillPolyFast`（`ch3_types.h`/`ch3_cinema.h` 调用；不透明 NONE + 模拟 BLEND 跳过 1px 跨度），原 `ArtFX::fillPoly` 恢复基线（Ch1/Ch2/Ch4/UI 像素不变；Ch2 过场 62/62 帧逐字节一致）**；`ch2_ending_fx.h` 新增 `vignetteBaked`（Boss/Ch2 原 `vignette()` 不动）。Ch3 过场像素差仅暗角区 ≤1 LSB（6 帧；其余 0）；主表 = 空载 `-O1` ×3（QA 官方编译命令，load 3.3–4.4）：`2F_cutscene_500` 14.98 → **10.95–11.92 avg（mean 11.31）/ p95 11.12–12.66（PASS；3/3 avg <12；paired `-O1` 14.12/17.25→10.99/11.17）**；`2F_boss_p3` 8.53–9.29；`map_overlay_2B` 10.43–11.39 PASS；`1A` 6.62–7.64；`1B` 8.66–10.42；其他房 6.06–10.34；22/22 avg 6.06–11.92 **<12 ms**。
  - **2026-12-26 终验（Cold Glass 之前快照）**：`make -B` 0 warnings；`-Wall -Wextra` 10；`--selftest` **94/0**；`ch3_smoke` **6076/0**（13,553 帧 / 17 AUTO；T13 102 / T14 219；T10 +11）；`ch4_smoke` 15/0；`ch3_lock_graph` 1,295/0；`ch3_qa` **235/513/0** 且 **222/235 帧与 12-17 完全相同 + 13 张 2F cut_* 帧仅暗角区 ≤1 LSB（r≥0.71，P4 vignetteBaked）**；`--cutscene-qa` 62/62 帧逐字节相同（P2 收窄为 Ch3 专用 `fillPolyFast` 后恢复）；`--cutscene-audio` 4680f/78.0s sha 不变；`--mknodes` 35/35 + reload 35（无 `.bak`）；DOCX 重建（36 编号图 + 封面 / 8 编号表 / 37 嵌入图；755 段 / CJK 17,356 + 拉丁 4,380；LibreOffice 61 页，旧 12-17 版同为 61 页；Word 页/字数未复测）。

#### 2026-12-17 1A/1B 改版（发布前工作树，save v10；已并入 v1.3.2）
- **2026-12-17 工作树 `Ver 1.3.2-dev`（未发布；post-v1.3.1，存档 v10）**：**只重做 1A / 1B**（用户反馈 `docs/镜宫修改意见.txt`；权威设计/数值见 `docs/CH3_1A_1B_REDESIGN.md`）——
  - **1A THE THRESHOLD**：空厅 + 中央巨镜（`PROP_MIRROR_EVENT` 400,238，视觉 288×200；碰撞 262..538×146..330；互动点 400,380 r96；观看位 400,430；出生 400,508；旧罐/开关/残骸/断崖/侧镜/雕像/马赛克/吊灯/拱门全删）；**Shift 边沿**触发 **582f ≈ 9.7s** 演出：APPROACH 30（自动后退）→ DARKEN 300（5.0s 彩→黑）→ EYES 40（红眼）→ PUNCH 44（timer=12 命中，24f 展开**辐射裂纹，不碎裂/无破洞**）→ SHADOW 84（黑影遁入镜深处）→ ENERGY 84（镜背→北门绿色能量管线）→ DONE：`openLocks|=1<<1`（pair 1）、`rooms[1A].cleared=true`、`extras|=1`、自动存档；之后裂纹+30% 淡影保留、Shift 不重播（`THE MIRROR IS CRACKED`）；演出中移动/射击/门/E/机关/TAB 全冻结（`updateExplore` 提前返回）、`updateLock` 不执行、`v.lock.held/search` 强制 0；`Ch3Mirror`/`Ch3MirrorSystem`（`ch3_mirror.h`）可复用（1A EVent 巨镜 + 1B 两墙镜）；开场 12 页旁白**未改**（仍写 wreck；`drawIntro` 视觉改为巨镜空厅、无残骸），3 句醒来对白未改。
  - **1B THE GLASS BRIDGE**：无怪/无吊灯/无旧雕像/无地砖；**深渊恢复 v1.3.1 虚空外观**（深紫/青虚空+星点/雾光/漂浮碎镜片+抬升边沿/内壁+上下边沿断裂玻璃锯齿；仅优化锯齿排布：均匀间距、贴齐边沿、裁在坑宽内、避开桥口/矮柱/角落；桥面/水晶/编织缆线为新版）；上墙镜 (170,160)/(630,160) 靠近映出 Bryssa；两枚 **水晶20**（140/660,460；命中 R25、碰撞 R20；各 20 发 Space）→ 14f 光子 → 中央 **水晶8**（400,320；命中 R30、碰撞 R26；未觉醒挡路）；停火 42f 或换打另一枚 → 被冷落者 24f 快速暗淡/光子退回/清零（FULL 不衰减）；两枚满且光子全部抵达（charge 20+20）→ 心脏觉醒（**慢速 8 段三次 Bezier 480f/圈**；R1=150 内快转 96f/圈；R2=88 内 22f 分裂 8 个三棱锥让路；出 R2 26f 聚合并快转；出 R1 回慢转；上下对称）；觉醒后 **72f** 底座→北门管线充能 → `CRYSTAL_EV_DOOR_LIT`：`openLocks|=1<<2`（pair 2）、`extras|=2`、自动存档；**1B `cleared` 在心脏觉醒（heart full）时置位**（不是门亮）；autosave：每枚水晶20 打满、心脏觉醒、门点亮；进出 1B 清未满进度（FULL+已觉醒保留）；`Ch3CrystalPuzzle`（`ch3_crystal.h`）；15 个新 SFX。
  - 集成：`ch3_types.h`（`PROP_MIRROR_EVENT/CRYSTAL20/CRYSTAL8`、`Ch3View::mirrors/crystals`）、`ch3_rooms.h` 1A/1B 重写、`ch3_glass_palace.h`/`_explore.inc` 状态/visit/提示/动态碰撞/事件/自动存档、`game.h` `Ver 1.3.2-dev` + n35 校验、`save_system.h` **v10 / 10302**、`audio.h` 15 SFX、`ch3_art.h` 接入 `ch3_scenes_1a1b.h`（art agent 16:08–16:27 落盘并冻结，2,602 行：编织 S 形能量缆线、`CRYSTAL 20` 世界 cue 在 FULL/DRAIN 隐藏、`THE SPAN IS WAKING`、**1B 深渊恢复 v1.3.1 虚空外观+优化锯齿** 等；`ch3_art.h` 仅 +15/−3 路由）；pair 1/2 仍 `DL_SEALED`+openLocks 位，**地图/罗盘图与目标优先级不变**；v9 及更早存档/节点不兼容，`--mknodes` 重新生成 35 节点。**12-17 冻结树快照（历史；2026-12-26 终验见上）**：**art 冻结（16:27）** — `ch3_scenes_1a1b.h` 2,602 行 / 134,977 字节 / sha256 `a6ec11fb…6d171`（后于 12-26 01:00 做 2 行 1A cue 修正 → **134,942 字节 / sha256 `79d5d465…ddd0a9`**）；`ch3_art.h` +15/−3 sha `adc36053…830e`；frozen 树终验：make -B 0 warnings；`-Wall -Wextra` 10；`--selftest` 71/0（12-26：94/0）；`ch3_smoke` 6036/0（12-26：6076/0；T13 81→102 / T14 211→219；13,553 帧 / 17 AUTO 不变）；`ch4_smoke` PASS（12-26：15/0）；**verifier 审计 PASS**（1A + 1B 水晶/缆线/提示；恢复虚空复审：深渊内部均值 14.8/旧 13.3、顶/底缘各 11 枚/坑、桥口无锯齿；详见 `docs/CH3_ART_UPGRADE.md` §11.6）；QA 235 张 / 513 检查 / 0 失败（12-26 复跑：222/235 帧与 12-17 完全相同 + 13 张 2F cut_* 帧仅暗角区 ≤1 LSB）；`art/readme/v1.3.2_ch3/`（235 PNG、manifest 235、README 620 行、8 联表 + `contact_all_rooms` + `before_after_1a1b` 11 对 + 16 精选、`perf_after` 22 / `perf_compare` / `perf_v1.3.1`）；perf 12-17：1A 7.68–8.03 / 1B 9.83–11.26 / 其他房 6.69–10.57 / `map_overlay_2B` 11.47 PASS / `2F_cutscene_500` 14.98 SLOW → **12-26 主表（`-O1` ×3）：1A 6.62–7.64 / 1B 8.66–10.42 / 其他房 6.06–10.34 / `map_overlay_2B` 10.43–11.39 PASS / `2F_cutscene_500` 10.95–11.92 PASS**；`--mknodes` 35/35 + reload 35（v10；`saves/` = n01–n35 + `NODES_README.txt`，既有 `auto.sav` / `slot1.sav` / `save_20261107_160507.sav` / `settings.dat` 未动）；DOCX 12-17 版 51 页 / 36 编号图 + 封面 / 8 表 / 25,556 字（Word 统计）→ 12-26 重建（37 嵌入图 / 8 编号表 / LibreOffice 61 页，Word 页/字数未复测）。规范：`docs/CH3_1A_1B_REDESIGN.md`；流程：`docs/第三章镜宫流程_大白话.txt` + `art/readme/ch3_walkthrough/`（docx 12-26 已重建，随后冻结只读；见上）。
- **2026-12-15 v1.3.1 已发布（GitHub Release v1.3.1；含 1.3.0 Ch3 重制 + 1.3.1 美术/地图罗盘；不含 1A/1B 改版）**：**第三章《镜宫》重制为 ALttP 东方神殿（Eastern Palace）1:1**——21 间房（1F 1A–1P，无 1I；2F 2A–2F，2F=镜之布莱萨 Boss 房）、27 对门/锁位；原版结构/敌人/机关/宝箱/钥匙一一对应；**棱镜炮 Prism Cannon** 取代 Bow（按住 Shift 2D Z 锁定 → 2.0s/120 帧开炮；击杀且 Shift 仍按住 → 22 帧后自动续锁下一目标；赤镜卫/镜之布莱萨仅棱镜炮可破；普通敌人一击必杀 + 48px 溅射 2 伤）；基础攻击保留笨拙脉冲弹（12 帧冷却/±0.055 rad 抖动/无锁定）；**镜之布莱萨 Mirror Bryssa**（OoT Dark Link 式镜中倒影；120 HP / 5 发；3 阶段：镜弹扇/镜片环/镜光扫射 + 潜镜瞬移 + 镜分身 ECHO）；击破 PH_DYING 120 帧 + PH_ENDING 1140 帧（19.0s，6 条字幕）→ 收束旁白 5 页（`The signal had led Martha to her. / It was not enough.`，与 Ch4 对齐）→ MISSION COMPLETE；**Ch3 开场 12 页旁白未改**；**3渲2 美术升级**（实体按碰撞矩形挤出 3D、可走物读齐平/镜池/残影/头顶、语义色+世界内键帽提示、2B/2C 中立 D33、1O 0 灯可读；**零碰撞改动**）；**宫殿地图（1G）与罗盘（1K）恢复（D35）**：1G = 地图+碎片 1、1K = 罗盘+碎片 2（双奖励；1C 碎片 0、1P 碎片 3、1N 大钥匙、1D 棱镜炮、1M·1O 小钥匙不变）；**TAB/M** 21 房地图覆盖层（门锁/已访/当前/目标/路径/罗盘玫瑰）、罗盘目标芯片+门级指引+进房提示，目标优先级 1G→1K→钥匙源(仅 smallKeys<未开钥匙门 5/22)→1N→1D→1C→1P→2F；存档 **v9**（v8 及更早不兼容；`SAVE_GAME_VERSION 10301`）、`hasMap/hasCompass/mapOpen` 入档；5 场景 Ch3 BGM + 26 音效；`--selftest` 71 项 PASS；`tests/ch3_smoke.cpp` **PASS（3201 passed / 0 failed；全流程 1A→FINISHED 12,071 帧 / 12 次 AUTO；T0–T12）**；`tests/ch3_qa.cpp` 截图巡检 **196 张实机帧（180/180 断言，exit 0；rooms 40/boss 9/cutscene 18/lock 9/ui 15/affordance 93/map 12 + 7 张 contact sheet + `before_upgrade/` 180 旧美术基线 + before/after + perf）** 在 `art/readme/v1.3.1_ch3/`；`make` 0 warnings、`-Wall -Wextra` 10（Ch3 art 0/cinema 0/逻辑 3 既有）；性能：探索/Boss 6.3–10.8 ms（<12）、过场手部拍 13.93（非操作遗留）、地图覆盖层 11.07（冻结操作，PASS）；发布包 `Huntress: Echoes from the Well ver1.3.1.app` / `.zip`（zip 25,166,285 bytes，SHA-256 `a632849e…c47ac5`；tag `v1.3.1` → commit `886aaf7`）；规范见 `docs/CH3_EASTERN_PALACE_REFERENCE.md`、`docs/CH3_EASTERN_PALACE_REMAKE.md`、`docs/CH3_MAP_COMPASS.md`、`docs/CH3_ART_UPGRADE.md`、`docs/CH3_ART_DIRECTION_AUDIT.md`
- **v1.2.31.2（历史；Ch2 内容，并入 1.2.31，随 1.3.1 发布）**：**第二章结尾过场纯画面重制 + 第三章开场承接解释 + 过场音频 8 场景**——删除全部台词/字幕/画面文字/ENTER 手动推进，改为**纯画面自动播放 4680 帧 = 78.0s**（余波 → 假胜利 → 寂静 → 异常渐起 → 黑洞成形 → 双机外逃/熄火/拖缆/断缆/折返告别 → Bryssa 被吞（银铃+心跳）→ 坍缩内爆 → 阵列回收 → 淡出）；黑洞 far/near 两遍绘制遮挡教练机、黑洞段去整屏橙；`startCh2Epilogue()` 删除，原 5 页解释整体并入**第三章开场 12 页旁白**（`game.h::startChapterNarration` case 2；P07 = `The well closed. / When it was gone, the array / was still there. Intact.`）；`C2_ENDED` 保持黑底只叠 MISSION COMPLETE；BGM 扩为 **8 场景**（0 假胜利 / 1 寂静 / 2 异常 / 3 黑洞成形 / 4 外逃 / 5 失去 / 6 坍缩 / 7 归航；32s 无缝循环、立体声）；`--cutscene-qa` 默认 62 帧新节拍、`--cutscene-audio` 4680 帧 / 78.0s；存档仍 **v7**（`visit()` 布局不变，旧过场中段档节拍错位）；规范见 `docs/CH2_ENDING_CUTSCENE.md`；`--selftest` 69 项 PASS、`tests/cutscene_audio_preview.cpp` PASS
- **v1.2.31 / v1.2.31.1 基础（历史；Ch2 内容随 1.3.1 发布；过场交互已被 v1.2.31.2 取代；Ch3 粗略版已被 1.3.0 重制取代，Ch4 粗略版保留）**：**第二章关底僚机 + 井种结尾过场（电影化重制）+ 第三/四章粗略版**——Bryssa 驾驶教练机作僚机（每 5 秒锁定 → 0.5 秒激光、零伤害、可存档）；新增 `Ch3GlassPalace`（俯视 3×3 镜宫迷宫 + 碎片/三锁门 + Carceratrix 护罩反击 Boss）与 `Ch4Nest`（纵版三段巢穴 + 3 机制中 Boss/检查点 + Proliferatrix 1/3 逃 + 井壳黑洞 Boss + 救援 + 90 秒逃亡）；存档 v7（v1.2.31.1 起）；`--test` 可直接进入 Ch3/Ch4 与结尾过场。过场在 v1.2.31 为 4520 帧 / 28 条台词，v1.2.31.1 改为 ENTER 手动推进 + 32s 循环 BGM；这些交互已被 v1.2.31.2 纯画面重制取代（历史细节见 `DEVELOPMENT_LOG.md` 的 Ver 1.2.31 补充 / 补充 2 / 补充 3）

- **2026-12-08 v1.2.30 发布**：第二章关底 Boss 重制为 **AGGREGATRIX（聚合母体）**——六边形细胞膜大盾 + 小心脏（竖瞳/动脉）+ 2→4 枚卵形游离盾；游离盾 3 秒扫描 → 1 秒闪烁 → 1 秒激光（一阶段 A/B 错开 0.5 秒，二阶段每盾 5~7 秒随机），半血有丝分裂 2→4；主体三模式弹幕一阶段密度 -10%、二阶段减量；取消普通棱形敌人；玩家边界收缩到 x=470。中央研究室扩成**全屏球形大厅**（巨型环形观景穹顶 / 透视椭圆地板 / 中央基座与暗夜精灵原型机；左右门框与地面设备最终全部移除）。主盾增加**透视投影**（右侧近/左侧远、法线朝向玩家，绘制与命中反变换同源），击败演出重做为 240 帧分阶段（盾面细胞撕裂 → 四盾依次爆裂 → 核心塌缩白闪 → 余烬压暗）并带屏幕震动。能量条改为**纯时间充能**：白条 15s 自动满并进入 15s 三炮，绿条解锁后 5s 自动满，命中不再充能；Pulse 回血改为 **+0.5 HP**，Ch2 血量改 double、HUD 支持**半颗心**。存档格式 v4（SAVE_GAME_VERSION 10230），素材工坊 0.2.6（115 项）
- **2026-11-18 训练机定稿**：默认采用 B 方案「雨燕」（第一章透视 / 第二章侧滚共用一张平面图），D 方案「训练机升级·狮鹫」作为休眠资产 TrainerUpgrade 保留；碰撞盒改为机身中段胶囊（训练机 8/9/4、暗夜精灵 12/22/5），翼尖/长机鼻尖端不再吃弹；素材工坊 0.2.4（总数 107）
- **2026-11-18 NightElf 机体定稿**：采用评审 C 案（大后掠翼 + 翼尖双发 + 中央主发），名称仍为暗夜精灵；新增休眠资产 Dryad（树妖）与 DruidWraithlight（德鲁伊·幽光），原版 Druid 不动；素材工坊 0.2.2 时期已入册
- **当前发布版本 v1.3.2（2026-12-26，存档 v10 / 10302）：1A/1B 改版 + 「冷玻璃 · 静信号」全项目 UI/美术 + 2026-12-26 健壮性 / 无障碍 / 门禁 / 2F 性能 / 音频轮**
  - 发布包：`v2.0.0/Release Version/Huntress: Echoes from the Well ver1.3.2.app` + `Huntress: Echoes from the Well ver1.3.2.zip`（GitHub 资产 `Huntress.Echoes.from.the.Well.ver1.3.2.zip`）；zip **25,317,683 bytes**，SHA-256 `ae07a8cba63b74f70078ed5655a5ebca7cdc7dd4d43f705b5a8e058275f4cc2c`；tag `v1.3.2`（→ commit `11723fc`；Release URL 见上）；`.app` CFBundleShortVersionString / CFBundleVersion 1.3.2，codesign valid，SDL2 bundled，打包 app `--selftest` 94/0；macOS 11+ arm64。
  - 含 1.3.0 Ch3 重制 + 1.3.1 美术 / 地图罗盘 + **1A/1B 改版** + **Cold Glass 全项目 UI/美术** + 2026-12-26 健壮性/无障碍/门禁/性能/音频轮 + 1.2.31 的 Ch2 僚机/纯画面结尾过场 + Ch4 美术版（`ch4_nest.h` rough 玩法不变）。
  - 存档 `SAVE_FORMAT_VERSION=10`、`SAVE_GAME_VERSION=10302`（v9 及更早不兼容）；`--mknodes` 35 节点覆盖 Ch1–Ch3（`n35_ch3_start.sav` = 第三章 · 迷宫门口，校验 `MIRROR_IDLE`、水晶 0/0、未觉醒/门未亮）；规范见 `docs/CH3_1A_1B_REDESIGN.md`、`docs/CH3_ART_UPGRADE.md` §12、`docs/CH3_EASTERN_PALACE_REMAKE.md`、`docs/CH3_EASTERN_PALACE_REFERENCE.md`、`docs/CH3_MAP_COMPASS.md` §12.7、`docs/CH3_ART_DIRECTION_AUDIT.md`、`docs/CH2_ENDING_CUTSCENE.md`、`docs/CH3_OPENING_NARRATION_DRAFT.md`。
  - 最终验证：`make -B` 0 warnings；`-Wall -Wextra` 10；`--selftest` 94/0；`ch3_smoke` 6076/0；`ch3_lock_graph` 1,295/0；`ch4_smoke` 15/0；`save_system_test` 122/0；`audio_sfx_variation` 69/0；`accessibility_test` 78/0；`ch3_qa --all` 235/513/0（最终美术）；`--cutscene-qa` 62/62 逐字节；`--cutscene-audio` WAV sha256 `efd37a249d94b5cfb6928149acb4b8c005f29dadaa971803d2ac03654f51932d`；perf 22 项 avg 4.41–9.81 ms / p95 4.64–10.09 ms。
  - 冻结 DOCX：`docs/第三章镜宫流程_大白话.docx`（chmod 444；sha256 `b4754570715d0477aeca48956cf5e8af611ce55576e1c839c02bbed735ba54ec`）不要重建；`art/readme/v1.3.2_ch3/` 是最终美术 QA，`art/readme/v1.3.2_ui/` 是新 UI/Ch4 截图集。
- **上一发布版本 v1.3.1（2026-12-15；存档 v9；不含 1A/1B 改版与 Cold Glass）：第三章《镜宫》ALttP 东方神殿 1:1 重制 + 3渲2 美术升级 + 宫殿地图/罗盘（D35）**
  - 发布包：`v2.0.0/Release Version/Huntress: Echoes from the Well ver1.3.1.app` + `Huntress: Echoes from the Well ver1.3.1.zip`；GitHub Release `v1.3.1`（zip 25,166,285 bytes，SHA-256 `a632849e…c47ac5`；tag `v1.3.1` → commit `886aaf7`）；包含 1.3.0 的 Ch3 重制、1.3.1 的美术+地图/罗盘、1.2.31 的 Ch2 僚机/纯画面结尾过场、Ch4 粗略版
  - 核心内容见 `DEVELOPMENT_LOG.md` Ver 1.3.0 / 1.3.1 与 README What's New；存档 `SAVE_FORMAT_VERSION=9`、`SAVE_GAME_VERSION=10301`（v8 及更早不兼容）；`--mknodes` 35 节点覆盖 Ch1–Ch3（`n35_ch3_start.sav` = 第三章 · 迷宫门口默认入口）；规范见 `docs/CH3_EASTERN_PALACE_REFERENCE.md`、`docs/CH3_EASTERN_PALACE_REMAKE.md`、`docs/CH3_MAP_COMPASS.md`、`docs/CH3_ART_UPGRADE.md`、`docs/CH3_ART_DIRECTION_AUDIT.md`、`docs/CH2_ENDING_CUTSCENE.md`、`docs/CH3_OPENING_NARRATION_DRAFT.md`
- **更早发布 v1.2.30：Aggregatrix 关底 Boss 重制 + 全屏研究室 + 自动充能/半心 HUD（2026-12-08）**
  - 发布包：`v2.0.0/Release Version/Huntress: Echoes from the Well ver1.2.30.app` + `Huntress: Echoes from the Well ver1.2.30.zip`；GitHub Release `v1.2.30`（zip SHA-256 `cf085f5d…a6dbde`；2026-12-08 图标满幅重打包，仅替换附件）
  - 核心内容见 `DEVELOPMENT_LOG.md` Ver 1.2.30 / README 历史段落；存档 `SAVE_FORMAT_VERSION=4`、`SAVE_GAME_VERSION=10230`，与 v1.2.29 存档不兼容
  - 素材工坊 v0.2.6（115 项 / 音频 62 项）；自检 --verify-all 111、audiopreview 62、unittest 13、UI 冒烟 129/129
- **更早发布 v1.2.29：新版 macOS App 图标 + README 视觉化 + 发布流程图标化（2026-11-18）**
  - App 图标定稿：`art/icon/huntress/Huntress.icns`（02 Echo Array，香槟金中央色块，1024 画布 / 824 内容区 / 185.4 圆角 / 10 个尺寸 rep）；`art/icon/huntress/preview/` 含 macOS 预览、Dock、明暗/小尺寸设计板
  - 发布脚本 `.claude/skills/release.sh` 已内置：把 `Huntress.icns` 拷进 `Contents/Resources/`、写 `CFBundleIconFile`、校验 .icns 后再签名；`--package-only` 也会带上图标
  - README 全面视觉化：`art/readme/` 下的实际游戏截图（Ch1 Telamondo / Ch2 gate/sphere/upgrade/Warden / 开始页）、两张新绘构成主义海报（First Flight / Moonwell）、既有像素海报放大版、图标设计板与 Dock
  - v1.2.29 游戏内容：NightElf 换机金色演出 + 专属 BGM/音效 + 新机体说明卡、NightElf 5 HP、Warden 500 HP；训练机「雨燕」定稿与休眠狮鹫、命中胶囊碰撞盒；素材工坊 107 项
  - 发布包：`v2.0.0/Release Version/Huntress: Echoes from the Well ver1.2.29.app` + `.zip`
- **v1.2.28**：叙事/菜单视觉重制 + 门禁深空背景 + 战斗能量与 Warden 难度调整（历史发布，2026-11-10）
  - 第一章 BGM 已移植 demo 的 92 BPM CH1 / 132 BPM Boss 乐句与三层强度；打字机、基地光波、Ch2 球体/碎片/Warden/技能球细节音已重做
  - 玩法、碰撞、输入、生成、流程状态机未改；未新增存档字段，SAVE_FORMAT_VERSION 不变
  - 发布包：`v2.0.0/Release Version/Huntress: Echoes from the Well ver1.2.28.app` + `.zip`；Asset Studio v0.2.0（BGM / 音效已进入素材画廊；0.2 重制视觉 + 逐帧/波形/对比/深链等工作流）
  - v1.2.28 内容：吸收 demo stroke font 用于旁白/对白正文；游戏内角色对白去掉文本框，角色名继续用像素字体；全部菜单/章前旁白面板统一为无装饰小字的切角玻璃 HUD 风格；第二章门禁新增独立全屏深空背景，第一/二章星光密度与闪烁强度整体降噪；NightElf 直接命中 +2 能量、摧毁敌弹 +1 能量，白条上限 100；Pulse 释放回复 1 HP；技能球吸收 SHIFT 呼吸提示 + 获得技能后的暂停说明弹窗；玩家血量改为像素爱心；Warden 弹幕密度降低约 20%
- **2026-11-07 v1.2.25 音频优化**：BGM/音效继续使用纯代码实时合成；三套乐谱安全淡变、流程强度分层、对白 ducking、48 声部与柔性限幅已接入，`--selftest` 包含音频渲染压力巡检。
- **2026-11-07 v1.2.25 第二章门禁演出升级**：真空大门改为分层硬表面（装甲带/倒角八边形门洞/门柱肩部/夹具/状态灯柱），扫描与开门重做（重启灯柱、红束断续充能锁定、验证转绿、夹具解锁+门板缓动、纵深通道）；动画全部由既有存档字段推导，存档格式未变。
- **2026-11-07 v1.2.25 第二章场景转场与背景美术**：门禁→廊桥、追逐→研究室改为淡出/淡入 + 飞机从左侧飞入（复用 `ch2FadeTimer`，无存档格式变化）；廊桥加窗外行星/远景桁架/吊灯/地面光池/前景栏杆，研究室改为完整圆厅（观景窗/气闸/出口/基座全息），Warden 战留在圆厅内。
- **2026-11-08 v1.2.25 (补充) 廊桥美术细节强化**：实心行星与大气/云带/风暴、银河/星云/星团/空间站/碎石/航船；顶部桁架、灯具/应急灯/体积光；实心立柱与波纹倒影；湿地光池/光楔/舱盖/跑道灯；纯绘制，存档格式未变。
- **2026-11-08 v1.2.25 (补充) 廊桥室内门禁 + 红光锁定**：新增 Ch2AirlockScene（廊桥尽头整高双门板小型真空门禁 + 侧置扫描头/七段编号/状态灯），流程追加 C2_AIRLOCK；开场大门红光延长并加入「慢闪 → 锁定后渐常亮」；室内门禁复用同一套红光锁定，开门后飞过 x>720 进入研究室。
- **2026-11-08 v1.2.25 (补充) 球体 Boss 三连掉落 + 异化排布**：每发子弹打落 3 个菱形，maxHp=菱形总数、`hitDiamonds()` 同步扣血；碎裂后等全部落地再震动；深色本体/扭曲网格/三暗坑/约 7.5% 微颤；地面残骸升起的橙色第一波 + SHARDS INBOUND 衔接追逐。
- **2026-11-08 v1.2.25 (补充) 球体 Boss 幽灵退场 + 旧版震动回归**：HP 归零后黑球扭曲成幽灵（130 帧，拉长/尾须/苍白轮廓/余影/竖缝暗坑）向上飘走淡出；随后恢复改版前的灰白清晰菱形震动/随机飞出（无橙色光晕、拖尾、地面能量环，SHAKING 不显示血条）。
- 本轮继续完善第二章与素材工坊；第三章暂不扩展。第二章门禁改为 ESC 暂停、TAB 跳过演出。
- `--selftest` 新增第二章 25 项回归及门禁→廊桥室内门禁→研究室的顺序流程；阶段截图 `/tmp/sfss_ch2_qa/`。
- 工坊后端回归：`python3 -m unittest discover -s tools/asset_studio/tests -v`（GIF/像素比较需 Pillow）。
- **第二章已完整贯通** — 主流程：门禁GATE→廊桥CORRIDOR→球体SPHERE→追逐CHASE→(室内门禁AIRLOCK)→研究室LAB→Boss BOSS→纯画面结局过场ENDING→结算ENDED
- Ch2 组件全貌：门禁真空门/扫描演出（ch2_gate.h）、廊桥室内门禁（ch2_airlock.h）、全屏球形研究室（ch2_lab.h：巨型观景穹顶/椭圆地板/中央基座）、章节Boss Aggregatrix（ch2_boss.h：透视六边形细胞膜盾 + 2/4 游离盾 + 扫描/锁定/激光 + 二阶段分裂 + 240 帧分阶段击败演出）、球体Boss（三连掉落/HP 同步/幽灵退场/旧版震动/异化排布）、自动出敌、pulse技能、技能球、NightElf升级+白色能量条三炮模式
- Ch2 飞机切换：门禁/廊桥/球体/追逐段用 Ch2Trainer，研究室触碰暗夜精灵号后切换 NightElf
- **存档系统已上线** — 测试模式退役为隐藏入口（--test），主菜单改为 LOAD GAME；
  暂停存档/读档回到存档瞬间同一帧 + AUTO 自动存档 + 存档界面 + 自由读档文件浏览器 + 设置持久化
- **Chapter 3（v1.3.0 重制 / v1.3.1 美术+地图罗盘）** — 已由 3×3 镜宫迷宫 + Carceratrix 粗版改为 ALttP 东方神殿 1:1（21 间房 + 棱镜炮 + 镜之布莱萨），见上；**Chapter 4 仍为粗略版**

### 开发路线
```
✅ 第二章全部主线：球体Boss ✅ 自动出敌 ✅ pulse技能 ✅ NightElf升级 ✅ 门禁序列 ✅ 章节Boss（v1.2.30 重制 Aggregatrix）✅ 剧情串联
✅ 存档系统：暂停存档/读档回同一帧/AUTO 自动存档/自由读档/设置持久化（--selftest 全绿）
✅ Chapter 3（v1.3.0 重制 + v1.3.1 美术/地图罗盘，v1.3.1 已发布 2026-12-15）：ALttP 东方神殿 1:1 21 间房 + 棱镜炮 + 镜之布莱萨 + 19s 过场 + 5 页收束旁白 + 3渲2 + 地图/罗盘
✅ Chapter 3 v1.3.2（2026-12-26 已发布；存档 v10）：1A 巨镜演出 + 1B 双水晶充能/分裂让路 + 「冷玻璃 · 静信号」全项目 UI/美术（Ch3 全房/1A/1B/2F/HUD/map + Ch4 + UI） + 2026-12-26 健壮性/无障碍/门禁/2F 性能：存档 `.bak` 回退 / OPTIONS REDUCE SHAKE·FLASH / `ch3_lock_graph` 1,295/0 / 2F 过场 P1–P4 / Ch2 震屏 + Ch4 闪屏 + 音频修复；最终：selftest 94/0、smoke 6076/0、QA 235/513/0（最终美术重拍）、perf all avg 4.41–9.81 ms / p95 4.64–10.09 ms、DOCX 冻结；新增 `ui_style.h` + `ch3_mirror.h` / `ch3_crystal.h` / `ch3_scenes_1a1b.h`
✅ Chapter 4 rough：纵版巢穴 + 3 中 Boss/检查点 + Proliferatrix/井壳 + 救援/逃亡（2026-12-09）
→ Chapter 5：远航（续作入口，占位）
→ 打磨：第四章视觉与音效细化；Ch3/Ch4 开场新旁白配音（voice/ 重生成）；Ch3/Ch4 对白与过场字幕配音
```

### 已知脆弱点（修改前必须理解上下文）
- **Ch2 结尾过场（C2_ENDING / Ch2EndingCutscene，v1.2.31.2 纯画面重制）**：`C2_ENDING` 追加在 `Ch2Flow` 末尾（枚举：`C2_ENDED=6`、`C2_AIRLOCK=7`、`C2_ENDING=8`；旧档 0..7 数值不能变）；Boss 击败演出到 `deathTimer>=140`（核心塌缩白闪）时由 `game.h::updateCh2Boss` 的 `bossHandoff` 分支**提前切进过场**（不再等 `isDefeated()` 末尾压暗）；`drawGameplayFrame` 对 `C2_ENDING` 走 `drawCh2EndingFrame()` → `endingCutscene.render(renderer, font, labScene)` 后直接 `return`（不要再把玩家/Boss/HUD/粒子/字幕画进去）；
  **纯画面自动播放**：`update()` 忽略 `keys`、`timer++` 自动推进；**无台词/无字幕/无画面文字/无 `Cue`/`cueTable`/`drawSubtitle`/`drawChrome`/`drawThrustHint`/`drawNotification`/时间码/`▼ ENTER`**；`drawOverlay()` 只画黑边/黑暗幕/白闪/淡出/边缘暗角；`font` 不使用；**不要**把字幕、HUD 或 ENTER 等待加回来；时间轴 **4680 帧 = 78.0s**（`T_RELIEF 150 / T_SILENCE 450 / T_ANOMALY 690 / T_HOLE 1160 / T_ESCAPE 1620 / T_TETHER 1870 / T_SNAP 2150 / T_LOSS 2460 / T_SINK 2980 / T_COLLAPSE 3300 / T_IMPLODE 3540 / T_RETRIEVE 3840 / T_ATTACH 4020 / T_FADE 4440 / T_DONE 4680`；朝向翻转 `T_TURN_OUT 1410 / T_TURN_BACK 2180 / T_TURN_LEAVE 4100`）；改时间轴要同步 `T_*`、各 `...At()` 推导、`getMusicScene()`、`audio.h::renderCutsceneToWav()` 镜像事件表与 `tests/cutscene_audio_preview.cpp`；
  **构图与遮挡**：`HOLE_X/Y = 720/295`（= Boss 核心）、`ARR_X/Y = 600/272`（回收基座）；`drawWorldActors` 顺序固定为 `shards → anomalyAmbient → victoryFx → holeFar → array → retrievalFx → tether → trainer → holeNear → ship → foreground`；`drawHolePass(r, nearPass)` 分两遍：far（外晕/背面吸积盘/透镜弧/吸积流）在教练机之前，near（事件视界/前景盘/光子环/吞没闪光/冲击环）在教练机之后 → 教练机**真的被黑盘遮住**；**不要**打乱这个顺序（也不要把 near 提前到 trainer 之前）；黑洞段整屏调色为冷蓝紫（**去橙**），暖色只来自黑盘白环/火点/边缘光；
  **背景与坐标**：`drawLabBase()` 用 viewport 把 `Ch2LabScene::draw()` 画进世界画布中央 800×600（世界 0..800 / 0..600），外围 `drawExtendedBase/drawRoomMargins` 补齐；世界 (400,300) == 画布 (800,600)；`ArtFX::fillPoly` 面向 800×600、会裁掉 canvas y>616，过场多边形必须用 `ch2end::fillPolyA`；镜头 `cameraAt()`（zoom 1.00–1.55 + 焦点 + 手持呼吸 + 事件推镜）与 1600×1200 画布绑定，改构图同步 `cameraAt()`；**震屏合成（2026-12-26 修复）**：`warpLens` 必须传 `(lensSX + shakeX, lensSY + shakeY, warp, 0, 0)`（`composeCamera` 已施加 shake；透镜中心对齐源帧黑洞、输出位移 0，背景/角色均恰好 1×）；开场无夹边（画布坐标 + 1600×1200 overscan；全 4680 帧 clamp=0），`cameraAt()` 未改；`--cutscene-qa` 62 帧逐字节不变；
  **音频**：`audio.setCutsceneMusic(true)` / `audio.setCutsceneScene(endingCutscene.getMusicScene())` 由 `stepFrame()` 每帧驱动；`getMusicScene()` 返回 **0..7**（0 假胜利 / 1 寂静 / 2 异常 / 3 黑洞成形 / 4 外逃 / 5 失去 / 6 坍缩 / 7 归航；`0–150、450–690、2980–3180、4440–4680` 复用 1）；BGM 是 `Ch2CutsceneAudio` 的 32 秒无缝循环（独立采样时钟，ESC 暂停经 `bgmOff` 冻结）；音效全在 `update()` 的事件帧调用 `AudioEngine::snd*`（92 精确帧 / 106 调用 + 9 条周期规则），**不要**塞回 BGM 谱表；`audio.h` 输出立体声（`frames = len / (2*sizeof(float))`）；
  **交接**：`T_DONE` 后 `ch2EpilogueStarted=true; applyFinalPlayerPosition(*player); enterCh2Flow(C2_ENDED)`；**不再调用 `startCh2Epilogue()`**（已删除）；`C2_ENDED` 保持黑底只叠 MISSION COMPLETE（`updateCh2Ended` 直接 `updateMissionCompleteMenu`，无旁白阻塞）；`ch2EpilogueStarted` 沿用旧名作"过场已交接"标记（入档）；`C2_ENDED` 不写 AUTO，进入 `C2_ENDING` 会写一次 AUTO；`--selftest` / `--cutscene-qa` **自动播放、不再模拟 ENTER**；`--cutscene-qa` 默认 62 帧新节拍；`--cutscene-audio` 4680 帧 / 78.0s；
  **存档**：v1.3.1 起 `SAVE_FORMAT_VERSION = 9`（v8 = Ch3 重制布局；v9 追加 `hasMap/hasCompass/mapOpen`；Ch2 过场 `Ch2EndingCutscene::visit()` 字段顺序沿用 v7：`timer/shipStartX/shipStartY/thrust/thrustMeter/shakeTimer/shakeX/shakeY/flashAlpha/collapseEventDone/deviceRevealed/deviceAttached/bellRung/silentStarted/shards[]/animFrame/waitingForEnter/ackedCue/prevEnter`）；`waitingForEnter` 恒 false、`ackedCue` 恒 -1、`prevEnter` 恒 false（兼容占位，勿删）；v7 及更早存档不再兼容；
  **Ch3 开场（不得改动）**：`startChapterNarration()` 的 `case 2` 为 **12 页**（标题 + 7 页 Ch2 回顾/结果 + 4 页 Ch3 起点；P07 = `The well closed.\nWhen it was gone, the array\nwas still there. Intact.`），逐字见 `docs/CH3_OPENING_NARRATION_DRAFT.md` 与 `game.h::startChapterNarration`；v1.3.0/1.3.1 重制**未改**这 12 行（规范化 sha256 `d5e23242…d5d69`），改 Ch3 时不要动它；Ch3 收束旁白已改 5 页以对齐 Ch4（见下）

- **Ch2 僚机（Ch2Wingman）**：5 秒循环由 `cycleTimer` 推导（0..300，60 帧起锁定、150–180 帧激光）；只做演出，绝不能接 `takeDamage`；Boss 击破后 `wingman.stop()`，教练机由结尾过场接管；wingman/target 状态全部入档

- **存档健壮性（2026-12-26；布局仍 v10）**：所有写档走 `SaveSystem::writeBytes`——点前缀临时文件 `.<name>.tmp` + `fflush/fsync/fclose` → 旧档轮换为 `.<name>.bak`（旧档已坏且已有 `.bak` 时保留好备份）→ `rename` 原子替换 → 目录 fsync；`keepBackup=false` 只给 `--mknodes`（`removeSidecars` 清理伴随文件）；读档/摘要回退顺序 **primary → `.bak`**（`fromBackup` 标 `BACKUP` 槽位 + `LOADED FROM BACKUP`）；payload 必须精确消费（截断/尾字节/CRC/结构错均拒）；`loadFromPath` 失败整份回滚、不污染内存；`SaveMeta.fromBackup/brokenCode/brokenReason` 仅 UI、不入 `visit()`；`.bak`/`.tmp`/隐藏文件不进 `listDir`/FileBrowser；旧/新版本槽位显示明确原因且禁 `LOAD ANYWAY`；AUTO 写失败 → HUD 飘字 `AUTOSAVE FAILED` + 暂停页 `AUTOSAVE FAILED - WILL RETRY` + 下一边界重试；`GAME SAVED` 停 54 帧（`SAVE_SUCCESS_HOLD_FRAMES`）+ 暂停 toast。**新增写档路径必须复用 `writeBytes`，不得绕过 `.bak`/回滚**；`tests/save_system_test.cpp` 122/0 + selftest `[persist]` 16 项覆盖。
- **设置 / 无障碍（2026-12-26）**：`GameSettings` 文本 KV 升 **v2**（`aim_assist` / `voice_lang` / `bgm` / `sfx` / `eq_*` + `reduce_shake` / `reduce_flash`；`load()` 先重置默认再逐行解析、坏行/未知键忽略、越界 clamp、v1 缺键默认 0；`save()` 复用 `writeBytes` 且不轮换 `.bak`）；`Game::reduceShakeOn/reduceFlashOn` 为运行态（持久化在 `settings.dat`，**不入存档**）；OPTIONS 5 行 = AIM ASSIST / VOICE LANG / REDUCE SHAKE / REDUCE FLASH / SOUND；`applyAccessibility()` 下发给 `ch3Scene` / `ch4Scene` / `aggregatrixBoss`（Ch1/Ch2 Boss 整屏 `shakeTex` 位移在 `drawGameplayFrame` 归零）；Ch3 `buildView` 缩放 `shakeX/Y=0`、`whiteFlash/4`、`cutsceneView.flashWhite/4`+`shake=0`；Ch4 `shakeX/Y=0`、白闪 ×0.35（`effFlashAlpha`）；Ch2 Boss 爆闪 ×0.35；Ch2 结尾过场用 `renderShakeX/Y` / `renderFlashAlpha`（渲染期临时缩放，不改存档字段）；**只改视觉，不改时间轴/事件/RNG/碰撞/掉落/音频/存档**；`HUNTRESS_REDUCE_SHAKE` / `HUNTRESS_REDUCE_FLASH` 环境变量只供探针覆盖（不写 settings）；已知残余：`ch3_cinema.h` 冻结美术内建白闪（2F DYING 末段 p>0.82、ENDING beat5 `cutCameraAt` ~8px spike）不从 view 缩放；`tests/accessibility_test.cpp` 78/0 + selftest `ui accessibility=PASS`；默认 OFF 的 QA/bench 像素不变。
- **Ch4 白闪（2026-12-26）**：`Ch4Nest::drawScreenFx` 消费 `flashTimer`（环破 20 / 井壳 40；α=`min(255, flashTimer*4)`，与 `drawFinalFlash` 同公式；`phase != FINISHED` 才叠，FINISHED 仍只走 `drawFinalFlash`）；`ch4_smoke` 15 项（含真实 WELL 事件 + 暗帧注入亮度 + 公式）；`REDUCE FLASH` 下 `effFlashAlpha` ×0.35。
- **音频（2026-12-26）**：确定性 3-take SFX 变体白名单 10 个——`sndShoot / sndEnemyShoot / sndHit / sndBossHit / sndCrystalLocked / sndPrismImpact / sndPrismChain / sndLockBreak / sndPhotonArrive / sndCrystalHit`（±0.5 半音 / ±1.5 dB；后两者 ±0.3 半音 / ±1.0 dB 微差；不读 `noiseState`/`rand()`、不入档、不改签名）；**全部过场 SFX 排除**（`renderCutsceneToWav` 走自身镜像 → `--cutscene-audio` WAV sha 不变 `efd37a24…932d`）；voice ducking 改逐采样一阶包络（attack 10 ms / release 90% 380 ms；`duckBgm` 可选接口未接）；`tests/audio_sfx_variation.cpp` 69/0。
- **2F 过场性能（2026-12-26，P1–P4）**：`ch3_cinema.h` 的 `fillR/lineA` 在 `ca==255` 走 `SDL_BLENDMODE_NONE`；删两处死填充（`hall` 整屏底色、`glass_base_grad` beat≥2）；`vignette` 改 `Ch2EndFX::vignetteBaked`（预烘焙静态贴图，原 `vignette()` 保留给 Boss/Ch2）；**新增 Ch3 专用 `ArtFX::fillPolyFast`（不透明 NONE + 模拟 BLEND「跳过 1px 横向跨度」；`ch3_types.h` 的 `fillPoly`/`fillDiamond`/… 与 `ch3_cinema.h::polyA` 改调）；原 `ArtFX::fillPoly` 恢复基线（Ch2 `ship_art`/Ch1/Ch4/UI 像素不变；P2 最初改全局 `fillPoly` 曾致 Ch2 58/62 帧星芒/微尘差异，收窄后 62/62 逐字节相同）——改动后必须做像素差分**。Ch3 过场像素差 vs 基线 ≤1 LSB 仅暗角区（6 帧）；`2F_cutscene_500` 主表 = 空载 `-O1` ×3：10.95–11.92 avg（mean 11.31）/ p95 11.12–12.66 PASS（12-17 为 14.98 SLOW；默认 flags 基线 14.50–14.66；paired `-O1` 14.12/17.25→10.99/11.17）；只 run1 load 4.4 的 p95 12.66 略 >12；改绘制/后处理后重跑 `ch3_qa --bench`（官方 `-O1` 编译）。
- **门锁图门禁（2026-12-26）**：改 `ch3_rooms.h` 门/锁/pair、`openLocks`、1J/1D 伏击、1H↔1K 单向、1A 镜 pair1、1B 水晶 pair2 或 2F 封门后，跑 `tests/ch3_lock_graph.cpp`（静态 734 + 几何 550 + 状态 11 = 1,295；39,600 态 / 91 目标 / 0 死端 / 最短 25；9/9 变异）；它读 `roomDefs()/doorPassable()` 与镜·水晶常量，不硬编码门表；`WARN` 2D 无炮 299 是可逆非软锁；与 `ch3_smoke` 真实输入路线互补。

- **第三章（v1.3.0/1.3.1 重制 + v1.3.2 1A/1B 改版 + Cold Glass 美术，`ch3/`）**：`Ch3GlassPalace` 是 21 间房东方神殿（`ch3_types.h` / `ch3_rooms.h` 纯数据 + `ch3_glass_palace.h` + `_explore.inc` + `_boss.inc` 逻辑；**`ch3_mirror.h` 镜子系统 + `ch3_crystal.h` 1B 水晶机关**；`ch3_art.h`/`ch3_paint.h`/`ch3_scenes_1a1b.h` 探索绘制；`ch3_cinema.h` 2F Boss+过场；`ch3_audio.h` 5 场景 BGM；`ch3_map.h` 地图/罗盘）。
  **存档**：**v1.3.2 `SAVE_FORMAT_VERSION = 10`、`SAVE_GAME_VERSION = 10302`**（v1.3.1 为 9 / 10301；**v9 及更早不兼容**）；`Ch3GlassPalace::visit()` 顺序即字节顺序（玩家/道具：px,py,facing,walkPhase,invFrames,hp,maxHp,smallKeys,bigKey,hasCannon,**hasMap,hasCompass,mapOpen**,shardMask,shardCount,openLocks → phase/计时 → 锁定/光束 → **rooms → mirrors → crystals** → enemies → pBullets/eBullets/pickups/hazards/clones → boss → cutscene）；改任何字段顺序/类型必须 +1 版本。`qaInvincible` 不入档；地图瞬态（方向键边沿、`mapDeniedCooldown`、`mapPingTimer/mapPingRoom`）不入档，读档/传送时复位，`phase != PH_EXPLORE` 时强制 `mapOpen=false`；`mirrorShiftPrev`/`crystalHintCooldown` 不入档；1A/1B 镜像/水晶运行态（`mirrors`、`crystals`）入档，自动存档点：1A 巨镜完成、1B 每枚水晶20 打满/心脏觉醒/北门点亮。**旧 v9 节点存档失效** → `--mknodes` 重新生成 35 节点（n35 校验 `MIRROR_IDLE`、水晶 0/0、未觉醒/门未亮）。**1A 巨镜**：`MIRROR_*` 常量（30/300/40/44/84/84=582f；几何 400,238 / 288×200 / solid 262..538×146..330 / 交互 400,380 r96 / 观看 400,430）；`Ch3MirrorSystem` 1A event 镜 + 1B 两墙镜；Shift 边沿在 IDLE 且范围内触发；**Shift 优先级**：`updateExplore` 里 1A 的 `updateMirrorExplore` 在 `updateLock` 之前，演出/完成帧提前 return（`lockHeldPrev` 同步；`v.lock.held/search` 强制 0），不要调换顺序或让 1A 演出中触发棱镜炮；演出中 TAB/M 被拒且 `mapOpen` 强制 false（`mirrorBusy`）；DONE 后不再重播、裂纹+30% 淡影保留；**不要改成碎裂/破洞**（只有 2F 过场才碎镜）；`1A.cleared` 在 DONE 置位；旧 1A 罐/开关/残骸/断崖提示/`A LEDGE OVER THE ABYSS`/`ABYSS - NO CROSSING` 已删。**1B 双水晶**：`CRYSTAL20_X={140,660}` Y=460（hitR 25 / solidR 20 / 20 发）、`CRYSTAL8` 400,320（hitR 30 / solidR 26）、光子 14f、停火宽限 42f、回收 24f、门管线 72f、R1=150、R2=88、慢转 8×60f=480f/圈（`crystalSlowSpinStep` 三次 Bezier）、快转 96f/圈、分裂 22f、聚合 26f；`hitCrystal` 已满返回 LOCKED、换打另一枚立即回收、回收中再命中立即清零重来；FULL 永不衰减；心脏觉醒条件 = 两枚 hits==20 且 charge≥19.999（**光子到达才计入**，最后一发有 ≈14f 延迟）；`1B.cleared` 在 HEART_FULL 置位（非门亮）；`CRYSTAL_EV_DOOR_LIT` 才开 pair 2；进出 1B 调 `resetPartials()`（未满清零；FULL/已觉醒保留）；`canStand` 水晶20 常挡、水晶8 未分裂/聚合中挡（玩家恰在内部时允许朝外逃逸）；打水晶8 被吸收（**三态飘字 2026-12-26**：未觉醒 `FEED THE OUTER CRYSTALS` / 心脏满但门未亮 `THE HEART FEEDS THE SPAN` / 门亮后 `THE HEART IS AWAKE`；`THE HEART IS SEALED` 已删）；**设计提示/世界 cue（16:17–16:22 定稿、16:27 冻结；2026-12-26 1A 提示/世界 cue/触发统一 r96：`mirrorPromptVisible()`，`(400,481)` 无提示无 cue、`(400,470)` 提示+触发，DONE 也 r96+镜前）**：1A `[SHIFT] LOOK INTO THE MIRROR`（世界 cue 仅 r96 内出现，演出/DONE 后隐藏）/`THE MIRROR IS CRACKED`/封门 `THE MIRROR HOLDS THE WAY`（飘字 `WAKE THE MIRROR`）；1B 水晶20 世界 cue `[SPACE] CRYSTAL 20 - n / 20`（y≈384..408，**FULL/DRAIN 时隐藏**，由底部提示 `CRYSTAL 20 IS FULL`/`ENERGY RECALLED - SHOOT TO REFILL` + 上飘 `ENERGY RECALLED` 表达）、心脏 cue `THE HEART - n / 40` 等（y≈258）；封门提示/标签 `FEED BOTH CRYSTALS TO WAKE THE SPAN` → **`THE SPAN IS WAKING`**（`heart.full && !doorLit` 的 72f 管线期；`sealedDoorHint(1B,2)` 与美术标签一致），门亮后标签隐藏；回门 `THE WAY BACK IS DARK`（prompt/标签/浮字一致；南门关闭态仅 QA/传送可达）；门标签画在最上层、玩家站上时侧滑到 x=70+引线，1B 南门标签近出生点隐藏；**北门撞门浮字改在玩家下方**（`spawnDoorFloat`: `py<150 → py+44`，否则 `py-26`，避免上飘穿过顶部 HUD）；`THE SPAN IS LIT` 浮字移到 **y=172**、1A 三句演出飘字在 y=354；**不要**恢复 1B 怪物/吊灯/旧雕像/桥面暗砖；**锯齿边沿保留**（恢复 v1.3.1 虚空外观，仅优化上下排布，每缘每坑 11 枚、安全段 72..334 / 470..728）；**不要**让 2B/2C 式的预高亮混进 1B（水晶20/8 状态只反映充能进度）；**输入边沿（12-26）**：`interactWas` 非存档、`suppressHeldInput()` 由 finishLoad/倒计时/enterRoom/qaTeleport/1A 冻结/死亡调用，读档/恢复/进房按住 E 不误触；`Ch3Mirror::autoSave` 死字段已删；**`ch3_scenes_1a1b.h` 12-17 16:27 冻结后仅 12-26 授权做 2 行 1A cue 判定修正（→ 134,942 字节 / sha `79d5d465…ddd0a9`），其余勿动**。
  **房间图/锁**：`ch3_rooms.h` 每扇门带唯一 `pairId`=共享锁位 1..27，双向各一扇；`doorPassable()`：2F 南门永封、1J 伏击封 pair 16、`DL_OPEN` 直接过、`DL_ONE_WAY` 本侧不过、其余查 `openLocks` 位。1D 西开关同时开 7+8、东开关开 9+10，但 **1H E 405（pair 8）/ 1E W 405（pair 10）在 1H/1E 侧恒开**（保证 1H lower→1D lower 的 Telepathy 路线与序列破坏路线）；1H W 300↔1K 为单向镜缝（1K→1H）。改门/锁时同步 `LB_PAIR_*` 注释、`docs/CH3_EASTERN_PALACE_REFERENCE.md` §5 与 `tests/ch3_smoke.cpp` T0/T2/T3。
  **1D**：6 罐 + 2 个罐下开关（`PL_UNDER_POT`，potIndex 1/3 分别开 pair 7/9，运行时特判同时置 7+8 / 9+10）；带大钥匙靠近大宝箱（<112px）→ 4 只镜骷髅（group 2，延迟 12/24/36/48，南侧 (320/480,386)/(340/460,436)）→ 全灭 `cleared` 后才可开大宝箱（`chestInteractionState` 2/4/1）；大宝箱给 `hasCannon`。不要改成"清场即开箱"或移动骷髅到台座上。
  **1N**：`chestDropped` 必须由"清场后踩中央地砖 (400,370)"触发（`updatePlatesExplore` 对 1N 未清场时跳过地砖；`chestInteractionState` 要求 `cleared && chestDropped`）；美术 `ch3_art.h` 据此分三态（未清场平嵌眼纹 → 清场金锁+`[STEP] DROP THE CHEST` → 落箱后大号 3D 宝箱+`[E] CLAIM THE BIG KEY`；开箱后地砖转银）；不要提前画箱子。
  **棱镜炮**：`LOCK_FRAMES=120`（2.0s）、`LOCK_COOLDOWN=30`、`LOCK_RANGE=560`、`BOSS_PRISM_DAMAGE=24`；`firePrismAt`：普通敌人（含赤镜卫）必杀 + 48px 溅射 2 伤（会顺带清掉低血 Popo，因此 1O/2E 可能 4–8 发清场，不要断言"敌人数=发数"）；击杀且 Shift 仍按住 → `lockChainPending` + 22 帧冷却后自动续锁（`chainCount++`）；非致命命中（Boss 未死）→ `suppressLock=1`，必须松开再按；**`update()` 每帧 `!shiftNow` 时清 `suppressLock/lockChainPending`**（否则 Boss 转阶段/僵直期间不调 `updateLock` 会吞按键——B2 修复，勿回退）；`chainCount` 在 `triggerBossDefeat` 归零，Boss 断言用 `getLockShots()`；Bubble 永不可锁。
  **镜之布莱萨**：120 HP / 3 阶段（≤80、≤40）/ 5 发；state 1 登场（4 句台词 + 100 帧走出）→ 2 战斗 → 3 转阶段 84 帧 → 4 僵直 24 帧 → 5 击破；潜镜 64 帧不可锁、按玩家镜像位闪现；镜分身 1/2 阶段 2/3 只（ECHO，1 HP）；`triggerBossDefeat` → PH_DYING 120 帧 → PH_ENDING 1140 帧（6 条字幕帧段见 `cutLines()`）→ PH_FINISHED；`isFinished()` 后 Game 走 `startCh3Epilogue()` 5 页 → MISSION COMPLETE。改时间轴/字幕同步 `CUT_LINE_COUNT`/`CUT_TOTAL_FRAMES`、`buildView()` 字幕、`ch3_cinema.h` 与 `docs/CH3_EASTERN_PALACE_REMAKE.md` §6。
  **收束旁白（v1.3.0 起 5 页）**：`startCh3Epilogue()` = 镜面碎裂 / 白线伸出的手 / Martha "I've got you. Hold on." / Bryssa 伸手·镜面合拢 / `The signal had led Martha to her. / It was not enough.`——Ch3 镜内视角、Ch4 外部救援（Ch4 开场 `Bryssa did not.` 保持成立）；不要改回"pulled out / led them home"旧 4 页。
  **Game 接线**：`chapterMode()==2` → `updateCh3Gameplay`/`drawCh3GameplayFrame`；`audio.setCh3Scene(ch3Scene.getMusicScene())` + `setCh3Bgm(ch3Gameplay)`（与 Ch2/Ch1 BGM 互斥、菜单/暂停静音；`getMusicScene()` 0 探索 / 1 Boss P0-P1 / 2 Boss P2 或 DYING / 3 ENDING / 4 FINISHED）；`--test` Ch3 子菜单 `FROM START / 2F - MIRROR BRYSSA / 1D - PRISM CANNON`；`qaSkipIntro/qaSkipToBoss/qaTeleportRoom/qaDefeatEnemies/qaSet*` 为测试钩子（`qaTeleportRoom` 对 1J/1D 未清场时复位伏击）。
  **美术/过场只读**：`ch3_art.h`/`ch3_scenes_1a1b.h`/`ch3_cinema.h` 只读 `Ch3View`（`buildView()` 组装；v1.3.2 新增 `mirrors`/`crystals` 只读指针）与 `Ch3RoomDef/Ch3RoomState/Ch3BossState/Ch3CutsceneState`；1A/1B 新绘制只按 `Ch3Mirror`/`Ch3CrystalPuzzle` 字段画（`state/timer/darken/eyes/punch/crack/shadow/energy/reflect/near/done/doorLit`；`hits/charge/state`、photons、`heart.spin/spinMode/split/doorEnergy/doorLit`），不自行推进/改状态；**1B 深渊恢复 v1.3.1 虚空外观（星点/雾光/漂浮碎镜片/抬升边沿/断裂玻璃锯齿；仅优化锯齿排布），桥面/水晶/编织缆线为新版；1A 巨镜只裂不碎**；`draw()` 不修改成员；不要在 art/cinema 里改游戏状态或 `rand()` 决定形状。`ch3_art.h` 用 `ch3_paint.h` 调色板；`ch3_cinema.h` 用 `Ch2EndFX` 后处理；1D 侧门标签（POT SWITCH / BIG KEY / SMALL KEY）与 2B/2C 中性地砖（不预高亮正确砖，D33）是刻意设计；门边飘字用 `sealedDoorFloat()` 短标签 + `spawnDoorFloat()` 屏内夹紧，所有拒绝/反馈分支 `doorDeniedCooldown=80f`（与 90f 飘字寿命不叠层；`tryDoors` 仅真正 `enterRoom` 后返回 true）。
  **地图 / 罗盘（D35，v9）**：`ch3/ch3_map.h` 为 header-only 只读（`ch3map::compute` / `drawMap` / `drawHud`；14:34 sha256 `465c642241ce4d30…`，2628 行）；`Ch3GlassPalace::fillMapModel` 组装 Model（`view` + `rooms` + flags + `bossDefeated` + `mapPingTimer`）并 `compute`；`Ch3GlassPalace::draw()` 在 `PH_EXPLORE` 时：`mapOpen` → `drawMap`（不透明覆盖层，盖住 HUD/提示/飘字），否则 → `drawHud`（顶栏 `[TAB] MAP` 徽章 x62..148,60..82 与罗盘目标芯片 x644..738,60..82 + 世界门级人字纹/房内目标环 + 进房提示 y≈532..556）。**TAB/M 开关、E 也关**，仅探索且 `!dialogueActive`；开图时只走 `animTimer`/`mapPingTimer`，其余冻结；关图后 `basicCooldown≥6`、`lockCooldown≥4`；`phase != PH_EXPLORE` 强制关；无图 → 29 字符提示 `NO MAP - CHART ROOM HOLDS IT`（`FloatingText::text[32]` 最多 30，勿写长）+ 80 帧冷却。**标记/优先级**：1G=CHEST_MAP、1K=CHEST_COMPASS（按 `!hasMap`/`!hasCompass` 门控；真实开箱后 `chestOpened` 清标）；优先级 `1G→1K→钥匙源(仅 smallKeys < 未开小钥匙门 pair 5/22，取 BFS 最近 1M/1O)→1N→1D→1C→1P→2F`（无"剩余钥匙"可选目标步）；`inRoomObjective` 目标点：1G 560,168 `PALACE MAP`；1K 400,164 `COMPASS`；1D 宝箱；1N 地砖 400,370 / 落箱后 400,300；1M 580,220；1O 400,170；1C 宝箱；1P 碎片；2F 400,300。**2B/2C 中立性（D33）**：`compute()` 不读 plates/`correct`/`trap`，目标集合不含 2B/2C，无罗盘不画路径/标记，门级指引只指门；改地图/罗盘后跑 `map_audit` + QA `map_*` 断言 + `ch3_smoke` T4/T12 + 存档往返。**ping**：`enterRoom` 重置 `lastPingRoom=-1`，真实进房且房内有任一剩余标记 → `mapPingTimer=90` + `sndPlate`；`qaTeleportRoom` 保持 `lastPingRoom=rid`（摆拍安静；QA 用真实走门/`qaResetPingRoom`/`qaSetCompassPing`）。**1D 无大钥匙**提示：底 `BIG KEY REQUIRED - PRISM CANNON`、世界徽章 `BIG KEY REQUIRED`（无 E 键帽，玫瑰锁）；1G/1K 提示 `[E] OPEN CHEST - PALACE MAP + SHARD` / `COMPASS + SHARD`；1D 伏击 `DEFEAT THE SKULLS - N LEFT`；2B/2C 兜底提示在 pair 24/25 开锁后关闭。
  **美术/提示层（art round，D34）**：`ch3_art.h` 用 3渲2 语法——实体严格在碰撞矩形内挤出（`bevelBlock/castShadow/groundAO`）、小实体为哑光角锥（无框板/烛台/发光）、2D 长凳 H=24、1E 棱晶基座；非实体读齐平镜池/残影（半透明+光环+回声圈，无基座无投影）/吊链圣物匣/齐平浮雕平台/头顶层；琥珀金=可互动/就绪、青银=结构/可走、绯红=危险/陷阱/免疫、紫=镜/回声/单向。提示层：`keycap3D` + `labelPill` 最近可互动物徽章/标签（避让玩家/敌人，标题卡/对话隐藏）；隐藏开关罐金色符环、1M 钥匙罐锁孔微光、1O 持钥匙镜卫浮钥+`KEY BEARER`；2B/2C 同构中性砖（箭头朝外；2B 守卫砖 `TEST PLATE - GUARDED` 仅反映可见守卫）；`S` 门 SEALED/ONE-WAY 不出徽章（仅小/大钥匙锁出）。**不要**在实体上放琥珀/烛台/宝石/发光；不要改碰撞来迁就美术；提示文案改动同步 `sealedDoorHint`/`CH3_ART_UPGRADE.md` §2.7 与 QA `qaPrompt` 断言。
  **QA**：**v1.3.1 发布版**：`tests/ch3_smoke.cpp`（T0–T12，3201/0，12,071 帧，12 AUTO）；`tests/ch3_qa.cpp`（196 张 / 180 断言 / 7 张 contact sheet）；`art/readme/v1.3.1_ch3/`。**v1.3.2（2026-12-26 最终）**：smoke 增 **T13**（1A 巨镜：提示/倒影、Shift 状态机 30/300/40/44/84/84 → DONE 582f、自动后退+输入锁、开图冻结、开门/自动存档、幂等；12-26 +21：r96 提示/cue/触发、读档/冻结 E 边沿、DONE 提示）与 **T14**（1B 水晶：无怪、挡路/吸收、20 发上限、停火回收/重打、换目标/已满规则、50%→100%、门 2 管线、慢/快/分裂/聚合双向、墙镜、进出房部分清零+FULL 保留；12-26 +8：三态飘字）+ T10 +11（按住 E 读档/进房边沿）；**6076/0**（13,553 帧 / 17 AUTO；T13 102 / T14 219）；`tests/ch3_qa.cpp` 1A/1B 截图/断言/亮度带（**Cold Glass 美术轮前快照**；最终美术重拍 **235 张 / 513 检查 / 0 失败**，`art/readme/v1.3.2_ch3/` 9 contact sheets + `before_after_art.png` + `perf_v1.3.2_run1/2/3`，新 UI/Ch4 集 `art/readme/v1.3.2_ui/`）：**235 张 / 513 检查 passed / 0 failed**（exit 0；1A 13 + 1B 19 + 其他房 36 + boss 9 + cutscene 18 + lock 9 + ui 19 + affordance 100 + map 12），`art/readme/v1.3.2_ch3/`；**12-26 复跑（Cold Glass 前）：222/235 帧完全相同 + 13 张 2F cut_* 帧仅暗角区 ≤1 LSB**；1B 缆线亮度带按包络重锚（1A 436..612×96..190；1B A 150..380×480..516、B 440..660×480..516、heart→door 386..436×108..300）；恢复虚空断言：坑亮度 9..22（实测 14.0）、b−r>10、b−g>6、星/碎片亮像素 ≥20/坑样本（97/172 @>90）、桥面 38.7 > 坑+15、上/下锯齿亮像素 886/912 与 349/369、桥口 372..428×230..250 与 378..398 亮像素 0；门提示新增 `THE WAY BACK IS DARK`（S 门摆拍）与 `THE SPAN IS WAKING`（72f 充能期）检查（+9）；撞门浮字在玩家下方（y≈112..134）、`THE SPAN IS LIT` y≈172；selftest 94/0（12-17 为 71/0）；build 0 warnings。QA 钩子：`qaStageMirror(state,timer)`、`qaSetCrystalProgress(hitsA,hitsB,arrivedA,arrivedB)`、getters `getMirror*`/`isMirror*`/`getWallMirrorNear`/`getCrystal20*`/`getCrystal8*`/`isCrystal20Full`/`isCrystal8Full/DoorLit`/`qaInteractWas` 等；**`qaStageMirror` 直接设 `openLocks`/`cleared`，只用于截图/基准，真实流程测试用 Shift/Space 实打**。独立审计见 `docs/CH3_EASTERN_PALACE_REMAKE.md` §11（§11.7 = 1A/1B + 12-26 健壮性轮，§11.8 = Cold Glass）、`docs/CH3_ART_UPGRADE.md`（§11 + §11.7 + §12）、`docs/CH3_MAP_COMPASS.md`（§12 + §12.7）；改 Ch3 后跑 `--selftest` + `tests/ch3_smoke.cpp` + `tests/ch3_lock_graph.cpp` + `tests/ch3_qa.cpp` + 全量 build。
  **性能（v1.3.2 最终，2026-12-26 最终代码；clean `-O1` ×3，22 场景）**：**全部 avg 4.41–9.81 ms、全部 p95 4.64–10.09 ms（无一 >12）**；**`2F_cutscene_500` 9.53 / 9.56 / 9.81**（p95 9.77–10.09）；**`map_overlay_2B` 8.92 / 8.91 / 9.09**；**`2F_boss_p3` 5.98 / 5.99 / 6.21**；**1A 5.68–6.02（idle 5.68–5.79）**；**1B crystals 7.76–7.77 / one_full 7.56–7.73 / heart_full 8.61/8.58/8.26 / split 8.20–8.60**；1O_lit 8.08–8.62；2C_orbs 5.23–5.42；其余 4.41–8.60；默认 flags QA：2F 9.88、map 9.39、1A 5.88、1B heart 9.11；**Ch4 自测 1.79–2.69 ms**。Cold Glass 之前 12-26 主表（历史，见 DEVELOPMENT_LOG）：`2F_cutscene_500` 10.95–11.92 / `map_overlay_2B` 10.43–11.39 / 1A 6.62–7.64 / 1B 8.66–10.42 / 22 项 6.06–11.92。P1–P4 = `ch3_cinema.h` 不透明填充走 `SDL_BLENDMODE_NONE` + 去两处死填充 + `vignetteBaked`、**新增 Ch3 专用 `ArtFX::fillPolyFast`（`ch3_types.h`/`ch3_cinema.h` 调用；原 `ArtFX::fillPoly` 恢复基线，Ch2/Ch1/Ch4/UI 像素不变）**、`ch2_ending_fx.h` 新增 `vignetteBaked`（Boss/Ch2 原 `vignette()` 不动）；Ch3 像素差仅暗角区 ≤1 LSB（6 帧；其余 0）；时间轴/机位/字幕不变；`perf_v1.3.2_run1/2/3.txt` + `perf_compare.txt`（v1.3.2_ch3/）；改绘制/后处理后重跑 `ch3_qa --bench`（官方 `-O1` 编译）。
  **文档**：`docs/CH3_1A_1B_REDESIGN.md`（1A/1B 权威设计/数值/状态机/存档 v10/遗留；§9 = 12-26 快照，§9.1 = Cold Glass 最终美术轮）、`docs/CH3_ART_UPGRADE.md`（V-A1–V-A20、提示表、2B/2C 中立、1O 亮度、性能、遗留；**§11 = 1A/1B 改版美术契约 + §11.6 verifier 独立视觉审计 + §11.7 2026-12-26 健壮性轮 + §12 = 最终 Cold Glass 美术轮**）、`docs/CH3_MAP_COMPASS.md`（D35、优先级、覆盖层、HUD 安全区；**§12 = 1A/1B 影响 + 12-26 终验 + §12.7 Cold Glass**；`map_audit` 48/48 为历史外部审计，脚本未入库）、`docs/CH3_ART_DIRECTION_AUDIT.md`（前态+规范+§P/§Q/§R）；Reference D33–D36；REMake §7.3/§11.5–11.6/**§11.7–11.8**；`docs/第三章镜宫流程_大白话.txt` + `art/readme/ch3_walkthrough/`（**DOCX 2026-12-26 重建后冻结：chmod 444、8,525,139 bytes、sha256 `b4754570…ba54ec`、mtime 01:20:06；36 编号图 + 封面 / 8 编号表 / 37 嵌入图；LibreOffice 61 页；Cold Glass 之前捕捉/文字，流程有效；不要重建**）。

- **第四章（rough，`ch4/`）+ 章节分派**：Game 通过 `chapterMode()` 分派（0=Ch1 透视 /1=Ch2 侧滚 /2=Ch3 /3=Ch4），`updateGameplay`/`drawGameplayFrame` 顶部提前 return；模块自己处理玩法、HUD、内部检查点，不设 `gameOver`；收束统一走 `startCh3Epilogue/startCh4Epilogue` → 旁白 → `updateMissionCompleteMenu()`；Ch4 结算不再解锁 Ch5 占位；修改模块内部状态必须同步其 `visit()` 并把 `SAVE_FORMAT_VERSION` +1

- **Ch2 关底 Boss（Ch2AggregatrixBoss）**：主盾命中 = `hitsMainBody()`（**透视反变换**后的六边形盾面 + 核心圆），绘制用 `projectShield()`、命中用 `shieldLocal()`，两者必须共用同一组常数（k=0.20 / hcomp=0.82 / SHIELD_CX=590）；透视方向为 **s=1/(1-u*k)**（右侧靠核心 / 近、左侧朝玩家 / 远），反变换是 **u=q/(1+q*k)**，改符号会画反且命中错位；
  游离盾的扫描/锁定/激光计时全部在 `Escort::visit()` 里按固定顺序序列化，新增字段必须同步 `SAVE_FORMAT_VERSION`；
  一阶段 A/B 靠 `restTimer = 60 / 90` 实现 0.5 秒错开，不要改成同步；二阶段激光间隔 = `300 + hash01(...)*120` 帧（5~7 秒，从开火到开火）；
  半血 `takeDamage()` 先进 SPLIT（无敌 90 帧）再转 PHASE2；Boss 战不再召唤普通棱形敌人；
  `ch2EnergyWallX()` 只在 C2_BOSS 返回 470，改活动范围/能量墙闪光时必须同步 updateGameplay 与 drawWallFlash；
  击败演出固定 240 帧（`DEATH_FRAMES`），屏幕震动字段 `shakeTimer/shakeX/shakeY` 已入档，节点 QA 截图前必须清零避免嵌套渲染目标
- **能量条与血量（v1.2.30）**：白色能量条只随时间充能（`NightElfEnergy::CHARGE_FRAMES = 900`，第 900 帧自动触发 15s 三炮），绿色脉冲只随时间充能（`Ch2PulseSystem::CHARGE_FRAMES = 300`，解锁后 5s 满）；`playerHitCount` / 各级 `hitCount` 不再给任何能量条充能，不要重新接回 `addEnergy` / `update(hits)`；
  `Ch2PulseSystem::chargeProgress` 不参与存档，读档从 energy 继续；门禁阶段 `unlocked=false` 不会自动回充；技能球吸收要求 `energy==0`，吸收期间也不会自动充能；
  `ch2PlayerHP` 是 **double**（0.5 步进），敌方子弹/激光伤害仍是 1.0；Pulse 释放 +0.5 并 clamp 到 `ch2PlayerMaxHP()`；HUD `HUDBase::drawHPHearts` 接受 double（满心=floor、余数≥0.5 画左半边半心）；
  `SaveMeta.playerHP` 也是 double，`SAVE_FORMAT_VERSION=4`（v3 及更早存档不兼容），改 HP 签名时同步 `Ch2ShooterBase` 的 `double& hpRef` 与 Aggregatrix 的 `damagePlayer`
- **Ch2 研究室（Ch2LabScene）**：现在是全屏球形大厅（**左右气闸门框已删除、地面不放额外设备**），`PARK_X/PARK_Y = (400,300)` 是暗夜精灵停放点（也是玩家升级触发点）；
  `cx/cy/radius` 仍按旧存档布局入档（读取后由 reset 覆盖为 400/330/350）；
  改房间尺寸时同步检查进入转场（`ch2EntryX()` 给研究室返回 300）与 QA 截图 04_lab
- **球体碎裂**：数组顺序与 shatterOrder 不同，必须寻找仍在球体上的最小碎裂序号，不能用数组遍历配累加游标过滤，否则可能永久卡关。
- **Ch2 球体 Boss（Ch2SphereBoss）**：`maxHp` 现在等于菱形总数，子弹只走 `hitDiamonds(3)`（返回实际掉落数并扣同数 HP），不要回到 `takeDamage(1)+popDiamonds(1)`；SHATTERING 先播 130 帧黑球幽灵（`drawGhost`），等 `allGrounded && stateTimer>=GHOST_END` 才进 SHAKING；SHAKING 的 `drawDebris` 必须保持改版前灰白 8px 清晰菱形，不要再加橙色光晕/拖尾/地面能量环，HUD 血条在 SHAKING 隐藏；追逐第一波只在 `autoSpawnPhase==1` 用 `forceSpawnFromShards()`（橙色/地面升起），否则会丢衔接；旧档用 `normalizeHpToCells()`。
- **瞄准辅助**：吸附进度只在 updateGameplay 中推进；drawAimAssist/Side 默认只绘制，避免暂停与读档重绘改变状态。
- **门禁按键**：ESC 统一暂停/倒计时，TAB 只在门禁实际游玩时跳过；菜单返回不能改变门禁状态。
- **Ch1 子弹横飞 Bug**：`addBullet()` 中 `Ch1Bullet.sideScroll` 必须显式设 `false`，否则垃圾值会随机触发 Ch2 弹道
- **对话级联触发**：每个分数触发的 dialogue 区块内必须同步设置 `lastScore = score`，帧级 `lastScore` 更新仅在 `!dialogueSys.isActive()` 时执行
- **Ch1 移动速度缩放**：`TrainingPlane::handleInput` 中的 y 钳制顺序必须在 x 钳制之后（先夹 y 再夹 x），否则影响 `getT()` 返回的子弹方向
- **Ch2 流程状态机**：`ch2Flow`（Ch2Flow 九段枚举：`C2_GATE..C2_ENDED=6 / C2_AIRLOCK=7 / C2_ENDING=8`）在 `updateGameplay` 的 Ch2 分支 switch 分发；
  过场播完必须 `enterCh2Flow(C2_ENDED)`（`ch2EpilogueStarted` 标记），否则 MISSION COMPLETE 永不出现；Ch2 已无结局旁白（解释在 Ch3 开场）
- **Ch2 廊桥室内门禁（AIRLOCK）**：`C2_AIRLOCK` 必须保持数值 7（旧档 flow=0..6 数值不能变；`C2_ENDING` 追加在其后 = 8，不能再插到中间或改序）；
  门禁阶段/开门进度全部由既有 `ch2PhaseTimer` 推导，不新增存档字段；`updateCh2Airlock()` 在 timer==0 停背景/关能量墙，
  玩家 x>720 且 `Ch2AirlockScene::canPass` 才 `beginCh2Transition()`，换场由 `ch2ApplySceneSwitch` 的 `C2_CHASE || C2_AIRLOCK` 进研究室
- **Ch2 门禁飞机活动范围**：门关闭时 x≤560，开门（doorOpen>0.5）后放宽至 x≤700，
  玩家穿过 x=640 触发白色淡出转场进入廊桥
- **Ch2 转场计时**：`ch2FadeTimer` 现在是转场总计时（1..22 淡出 / 24 换场 / 30..96 左侧飞入），
  换场与飞机位置由 `updateCh2Transition()` 接管；不要在别处直接改它，也不要绕过 `beginCh2Transition()`
- **Ch2 研究室绘制**：`C2_LAB / C2_BOSS` 画全屏 `labScene`（不再叠廊桥）；`C2_ENDING` 走过场专用渲染；`C2_ENDED` **保持黑底**，只叠 MISSION COMPLETE 面板（避免过场黑场 → 明亮实验室闪切）；
  `labScene.update()` 在公共 Ch2 段落与 `C2_ENDING` 分支里推进；读档/截图像素对比依赖这个更新顺序
- **存档字段顺序即字节顺序**：任何新增"会被存档的可变状态"必须同时
  ①在对应类的 `visit()` 里按固定位置补上 ②改动 serializeAll 字段顺序/类型时把
  `SAVE_FORMAT_VERSION` +1。游戏版本号（SAVE_GAME_VERSION）只作显示，不作废玩家存档
- **私有成员也要能存档**：各类的 `visit()` 是成员模板（因此能访问 private/protected）；
  指针成员（Ch1Boss.cfg / Ch2SphereBoss.bg / playerRef）一律不入档，读档后由 Game 重新绑定
- **读档必须复位输入边沿**：`finishLoad()` 里把 upWas/downWas/enterWas/escWas/bkspWas/shiftWas
  与 DialogueSystem/NarrationSystem 的 enterWas 全部置真，否则读档瞬间按住的键会跳过对话或误触发菜单
- **进入存/读档界面必须走 `beginSaveLoadScreen()`**：它会清掉 atStartScreen/atChapterSelect 等
  其它界面标志；直接改 atSaveLoadScreen 会让单帧分派继续停在旧界面
- **读档后固定进暂停态**：`finishLoad()` 强制 `paused=true, countdown=-1`，
  倒计时只能由玩家在暂停菜单选 RESUME 触发（需求：读档先看到存档那一帧，手动退菜单再继续）
- **Ch2 流程段落切换统一走 `enterCh2Flow()`**：它负责在切换时标记 AUTO 自动存档；
  直接赋值 `ch2Flow = ...` 会漏掉自动存档（TEST 预设入口除外）

## 代码规范

- 多文件架构：52 个头文件（全部 `#pragma once`）+ 2 个 ch3 .inc 逻辑分片 + 1 个 `main.cpp`
- 每个文件对应一个系统/类，文件即文档
- 全部实现内联在头文件中（单翻译单元编译，无 .cpp 对应文件除了 main.cpp）
- OOP 设计：组合优于继承，静态方法替代虚函数
- 命名：Chapter 1 专用类加 `Ch1` 前缀，Chapter 2 加 `Ch2` 前缀，共享类无前缀
- **休眠代码标注**：所有未激活的类/函数用 `[DORMANT — 激活条件]` 注释标注
- **文件映射**：
  ```
  types.h = 全部 struct          constants.h = WIN_WIDTH + persp函数
  font.h   = Font                renderer.h = Renderer
  audio.h  = AudioEngine         floating_text.h = FloatingTextManager
  dialogue.h = DialogueHistory + DialogueSystem + drawTextLine
  narration.h = NarrationSystem  particles.h = ParticleManager
  aim_assist.h = AimAssist       player.h = Player + 7 架子机（4 休眠）
  ship_art.h = 舰船共用画笔 + NightElf/雨燕/狮鹫/树妖/德鲁伊·幽光绘制
  bullets.h = BulletManager      chapter_manager.h = ChapterManager
  ui.h = UIRenderer + MenuStateMachine + MenuKeys
  save_system.h = SaveArchive + SaveMeta + SaveSystem + FileBrowser + GameSettings（存档格式/IO/设置）
  save_menu.h = SaveMenu（读档列表/存档列表/文件浏览器/确认框 UI）
  ch1/ = Ch1Shockwave/Alien/Boss/Background
  ch2/ = Ch2Background + ShooterBase + Danmaku + Aliens + SphereBoss + SkillOrb + Pulse + HUD + Gate + Airlock + Lab + AggregatrixBoss + Wingman + EndingCutscene
  ch3/ = Ch3GlassPalace（东方神殿 1:1 重制 + v1.3.2 1A/1B 改版 + Cold Glass）：ch3_types/ch3_rooms（数据）+ ch3_mirror/ch3_crystal（1A 巨镜 / 1B 水晶机关）+ ch3_glass_palace.h(+_explore/_boss.inc)（逻辑）+ ch3_art/ch3_paint/ch3_scenes_1a1b（探索/过场绘制）+ ch3_cinema（2F Boss+过场）+ ch3_audio（5 场景 BGM）+ ch3_map（地图/罗盘）
  ch4/ = Ch4Nest（万殖之巢纵版射击）
  game.h = Game类（含全部状态机+update/draw+存档序列化)    main.cpp = main()
  ```
- **存档序列化约定**：每个会被存档的类都实现 `template<class Ar> void visit(Ar& ar)`，
  字段顺序即存档字节顺序；`Game::serializeAll()` 按固定顺序串起全部子系统

## 完整文件结构（**v1.3.2 最终发布版，2026-12-26**：1A/1B 改版 + Cold Glass 美术 + 12-26 健壮性轮；**行数为最终代码 `wc -l`（`ch3_cinema.h` 6,304 / `ch3_scenes_1a1b.h` 2,733 / `game.h` 7,330；`ui_style.h` 新增 231 行）**）

### 编译入口

```
main.cpp            (104 lines)  #include 所有头文件 + main()（--test / --selftest / --mknodes / --cutscene-qa / --cutscene-audio 参数解析）
```

### 根目录: 共享基础 (21 files)

| 文件 | 行数 | 内容 |
|------|------|------|
| `types.h` | 208 | 全部 18 个 struct + 2 个 enum（每个 struct 内含存档 visit()） |
| `constants.h` | 24 | WIN_WIDTH/WIN_HEIGHT/CENTER_X/HORIZON_Y + perspLeft/Right/Width |
| `font.h` | 167 | Font — 5x7 位图字体渲染 |
| `renderer.h` | 94 | Renderer — SDL 渲染器封装 |
| `audio.h` | 2730 | AudioEngine — 实时音频合成 + BGM（**立体声输出**） + 全部 snd* 函数 + 过场 8 场景循环 BGM 总线 + Ch3 5 场景 BGM 总线（`setCh3Bgm/setCh3Scene`，26 个旧 Ch3 SFX + **v1.3.2 15 个 1A/1B 新 SFX**：mirror ×6 + crystal/photon ×9）+ `renderCutsceneToWav()`；**2026-12-26：10 个 gameplay SFX 确定性 3-take 变体（过场 SFX 排除）+ voice ducking 平滑包络（attack 10ms / release 90% 380ms）+ 可选 `duckBgm`（未接）** |
| `floating_text.h` | 41 | FloatingTextManager |
| `dialogue.h` | 349 | DialogueHistory + DialogueSystem + drawTextLine；**Cold Glass：角色名语义色 + 冰白正文 + 墨底/青边标（draw-only）** |
| `narration.h` | 211 | NarrationSystem — 中心开幕旁白；**Cold Glass：墨玻璃面板 + 冷角括号 + 琥珀当前页条/钢点** |
| `particles.h` | 175 | ParticleManager — 粒子特效管理 |
| `aim_assist.h` | 43 | AimAssist — 瞄准辅助组件 |
| `player.h` | 328 | Player + TrainingPlane + Ch2Trainer + NightElf + TrainerUpgrade + Druid/Dryad/DruidWraithlight[DORMANT] |
| `ship_art.h` | 600 | ShipArt::Pen + TrainerView + paintNightElf / paintSwift / paintGryphon / paintDryad / paintDruidWraithlight |
| `bullets.h` | 203 | BulletManager — addBullet/addBulletSideScrollAt/update/draw |
| `chapter_manager.h` | 70 | ChapterManager — 章节配置/解锁/切换 |
| `ui.h` | 232 | UIRenderer + MenuStateMachine + MenuKeys（**Cold Glass 菜单/选中/面板**） |
| `ui_style.h` | 231 | **v1.3.2 新增** — “Cold Glass, Quiet Signal” 全项目 UI 样式（`uistyle`）：墨玻璃/切角面板、冷钢发丝、冰白标题、琥珀焦点、薄荷成功/能量、青信息、绯红危险、键帽/分隔线/图标 helpers；`ui.h`/`save_menu.h`/`narration.h`/`dialogue.h`/`game.h`/`ch2_hud.h`/`ch2_boss.h`/`ch4_nest.h` 共用 |
| `art_fx.h` | 253 | 共享绘制特效：fillPoly / **fillPolyFast** / glowLine / starGlint / hash01 等（**2026-12-26：新增 Ch3 专用 `fillPolyFast`（不透明 NONE + 模拟 BLEND 1px 跨度跳过；`ch3_types.h`/`ch3_cinema.h` 调用）；原 `fillPoly` 恢复基线（Ch1/Ch2/Ch4/UI 像素不变）→ 2F 过场 10.95–11.92 ms PASS**） |
| `demo_stroke_font.h` | 248 | 旁白/对白正文用的 stroke font |
| `save_system.h` | 854 | SaveArchive（读写双端序列化）+ SaveMeta + SaveSystem（路径/CRC/文件 IO）+ FileBrowser + GameSettings；**2026-12-26：`.bak` 隐藏备份 + 点前缀 tmp + fsync + 原子 rename + 主档坏回退 `.bak` + 精确 payload + 错误原因分类（`SaveErrKind`）+ `GameSettings` v2（`reduce_shake`/`reduce_flash`、v1 兼容、原子写）** |
| `save_menu.h` | 481 | SaveMenu — 读档列表/存档列表/迷你文件浏览器/确认框/提示条；**2026-12-26：`BACKUP -` 槽位标签 + 明确错误原因 + 旧档禁 `LOAD ANYWAY` + `GAME SAVED` 状态条** |
| `game.h` | 7330 | Game 类 — 全部状态机 + 全部 update/draw + 存档序列化 + 存/读档界面接线（含 C2_ENDING/C2_ENDED、过场 QA/selftest、Ch3 开场 12 页、Ch3 5 页收束旁白、Ch3 music/`--test` 接线；**v1.3.2：`Ver 1.3.2` 显示、node 35 = 迷宫门口（校验 `MIRROR_IDLE`/水晶 0/0/openLocks 0）；Cold Glass 菜单/读档/旁白/对话/HUD/暂停/结算冷化**）；**2026-12-26：存档健壮性接线（AUTO 失败提示/重试、GAME SAVED 54f、回滚、`pausedSubmenu` BGM 连续、`startJustEntered`）、OPTIONS 5 行 + 无障碍 `applyAccessibility()`、selftest 94 项** |

### ch1/ 子目录: Chapter 1 战斗系统 (4 files)

| 文件 | 行数 | 内容 |
|------|------|------|
| `ch1_shockwave.h` | 223 | Ch1ShockwaveManager + ID 碰撞机制 |
| `ch1_aliens.h` | 286 | Ch1AlienManager — 透视外星飞船管理（`spawnAlien/spawnAlienFromBoss` 显式初始化 `defeated=false` 与 `behaviorData`，防 selftest 存档字节 flake） |
| `ch1_boss.h` | 560 | Ch1Boss — TELAMONDO（二阶段+治疗波+吸收） |
| `ch1_background.h` | 364 | Ch1Background — 星空+地平线+基地 |

### ch2/ 子目录: Chapter 2 战斗系统 (16 files)

| 文件 | 行数 | 内容 |
|------|------|------|
| `ch2_background.h` | 1526 | Ch2Background — 侧滚廊桥背景（深空/行星/桁架/灯具/湿地倒影/前景栏杆） |
| `ch2_shooter_base.h` | 160 | Ch2ShooterBase + NightElfEnergy（白色能量条，15s 自动充能） |
| `ch2_hud.h` | 206 | HUDBase — drawScore/drawHPHearts（含半心）/drawEnergyBar/drawEnergyBarWhite/drawBossBar |
| `ch2_danmaku.h` | 224 | Ch2DanmakuManager — 螺旋弹幕敌人 |
| `ch2_aliens.h` | 228 | Ch2AlienManager — 普敌管理（菱形造型，四边突袭；球体碎裂后橙色/地面升起的第一波） |
| `ch2_sphere_boss.h` | 811 | Ch2SphereBoss — 菱形球体 Boss（每发掉 3 个/HP 同步/异化排布/幽灵退场/旧版震动），7 状态机 |
| `ch2_skill_orb.h` | 217 | Ch2SkillOrb — 漂浮技能球 + 18边形护罩 + 吸收 |
| `ch2_pulse.h` | 239 | Ch2PulseSystem — 绿色能量条（5s 自动充能）+ Shift 单按释放冲击波 |
| `ch2_gate.h` | 1089 | Ch2GateScene — 门禁场景（真空门造型+重启扫描演出+红光锁定/常亮+脉冲解锁+开门动画） |
| `ch2_airlock.h` | 430 | Ch2AirlockScene — 廊桥尽头室内小型真空门禁（双门板/侧置扫描头/红光锁定/验证开门） |
| `ch2_lab.h` | 463 | Ch2LabScene — 全屏球形研究室（巨型观景穹顶/透视椭圆地板/中央基座全息） |
| `ch2_ending.h` | 3667 | Ch2EndingCutscene — 第二章结尾过场（**v1.2.31.2 纯画面自动播放：4680 帧 = 78.0s；无台词/字幕/画面文字/ENTER**；12 叙事节拍；`Ch2LabScene` 底座 + 破坏层；1600×1200 画布 + 虚拟镜头 + 黑洞 far/near 分层遮挡 + 去橙调色；`getMusicScene()` 0..7；v7 兼容字段）；**2026-12-26：`warpLens` 二次震屏修复（`lensSX+shakeX, lensSY+shakeY, 0,0`）+ 无障碍渲染期有效值 `renderShakeX/Y` / `renderFlashAlpha`** |
| `ch2_ending_fx.h` | 904 | Ch2EndFX — 屏幕空间特效库（composeCamera / warpLens / bloom / chromatic / vignette / grain / letterbox / streak / glowDisc / radialBlur）；**2026-12-26 新增 `vignetteBaked`（Ch3 过场用；原 `vignette()` 保留给 Boss/Ch2）+ `warpLens` 坐标约定注释** |
| `ch2_cutscene_audio.h` | 494 | Ch2CutsceneAudio — 32 秒无缝循环 BGM（60 BPM / C# 小调 / 9 层配器 / **8 场景**交叉淡化（0 假胜利 / 1 寂静 / 2 异常 / 3 黑洞成形 / 4 外逃 / 5 失去 / 6 坍缩 / 7 归航）/ 立体声 + Schroeder 混响；音效由 AudioEngine 事件触发） |
| `ch2_boss.h` | 1716 | Ch2AggregatrixBoss — 章节Boss AGGREGATRIX（透视六边盾/2→4 游离盾/狙线激光/二阶段分裂/击败演出，6 状态机）；**2026-12-26：`setFxAccessibility`（击败爆闪 ×0.35，`fxReduceFlash` 运行态不入档）** |
| `ch2_wingman.h` | 358 | Ch2Wingman — 第二章关底僚机（Bryssa 教练机跟随/锁定/激光演出；5 秒循环；Boss 击破后 `stop()` 交给过场） |

### ch3/ 子目录: Chapter 3 "THE GLASS PALACE / 镜宫"（v1.3.0/1.3.1 东方神殿 1:1 重制）
| 文件 | 行数 | 内容 |
|------|------|------|
| `ch3/ch3_types.h` | 828 | 常量（MAX_HP 6 / LOCK_FRAMES 120 / BOSS_MAX_HP 120 / BOSS_PRISM_DAMAGE 24 / SHARD_COUNT 4）、enum（RoomId 21 房、DoorLock、LockBit 1..27、EnemyType、ChestKind、PropType、PlateStyle）、POD 结构（RoomDef/DoorDef/PotDef/PlateDef/ChestDef/Enemy/Bullet/Pickup/Hazard/Clone/BossState/CutsceneState/RoomState/View/LockView/BeamView）+ 全部 visit() + 绘制数学小工具；**2026-12-26：`fillPoly`/`fillDiamond`/… 改调 Ch3 专用 `ArtFX::fillPolyFast`（P2）** |
| `ch3/ch3_rooms.h` | 818 | 21 间房静态布局（solids/pits/doors/pots/plates/braziers/spawns/props/tracks/chest）；`mkDoor/mkPot/mkPlate/mkSpawn/mkChest/mkTrack/mkProp`；`doorPassable/doorArtState/doorSpawnPos/doorTriggerHit/ambushSealsDoor` |
| `ch3/ch3_glass_palace.h` | 1917 | `Ch3GlassPalace`：reset/update/draw/visit、getters、QA 钩子（含 `qaMap*`/`qaPrompt`/`qaInteractWas`/`qaFxView`）、锁定/光束/开炮核心、1D/1N/2B/2C/1J 交互、intro、地图 TAB/M 状态机、`fillMapModel`、`draw()` 覆盖层/HUD 合成、进房 ping；**2026-12-26：`mirrorPromptVisible()`（r96 单源）、`suppressHeldInput()`、`setFxAccessibility`（`shake=0` / `whiteFlash/4` / cutscene 副本缩放）**；`#include` 两个 .inc |
| `ch3/ch3_glass_palace_explore.inc` | 1057 | 探索逻辑：基础弹（含水晶命中）、开炮/锁定、**1A 巨镜演出/1B 墙镜+水晶机关 update/事件/提示/自动存档**、门、地砖、罐/火盆、传送地砖、宝箱、伏击、敌人 AI/子弹、滚球、拾取、死亡重生；**2026-12-26：1B 未分裂心脏三态飘字、删 `m->autoSave=0`、冻结/死亡期 `interactWas=E`** |
| `ch3/ch3_glass_palace_boss.inc` | 633 | 2F：`startBoss/respawnBoss`、镜分身、弹幕/激光、伤害/阶段/击破、PH_DYING 120f、PH_ENDING 1140f 过场驱动 |
| `ch3/ch3_mirror.h` | 396 | **v1.3.2 新增**：`Ch3Mirror` / `Ch3MirrorSystem`（`MIRROR_MODE_WALL/EVENT`；`IDLE→APPROACH→DARKEN→EYES→PUNCH→SHADOW→ENERGY→DONE`；1A 巨镜 + 1B 两墙镜；几何常数、`visit()`、`MIRROR_EV_*`；只读查询；**2026-12-26：删 `autoSave` 死字段（非存档）**） |
| `ch3/ch3_crystal.h` | 495 | **v1.3.2 新增**：`Ch3CrystalPuzzle`（水晶20×2 / 光子 / 水晶8 心脏 / 慢 Bezier·快转·分裂·聚合 / 门管线 / 碰撞与命中查询 / `resetPartials` / `visit()` / `CRYSTAL_EV_*`） |
| `ch3/ch3_scenes_1a1b.h` | 2733 | **v1.3.2 新增 + Cold Glass 重绘（最终：2,733 行 / 145,921 字节 / sha256 `493e0857f05e2bf1…`；12-17 16:27 冻结 + 12-26 01:00 1A cue 修正 2,602 行 / 134,942 字节 / `79d5d465…ddd0a9` 为历史；verifier 审计 PASS 含恢复虚空）**：1A/1B 专用绘制（巨镜/倒影/裂纹/编织 S 形能量缆线、水晶多面体/光子/分裂 70px 散射+箭头、恢复 v1.3.1 虚空（星点/雾光/漂浮碎镜片/断裂玻璃锯齿，仅优化排布）、墙镜倒影、门上标签/cue、1A 标题卡/`drawIntro1A`）；世界 cue 改 `m->inInteractRange` r96 |
| `ch3/ch3_art.h` | 7835 | 探索/开场渲染（3渲2 美术升级 + 1A/1B 接入 + **Cold Glass 全 21 房冷化重绘**；最终 sha256 `558bb0ce7dea5b6b…`）：21 间房 3D 实体/镜池/残影/圣物匣/头顶层、语义色、世界内键帽提示、1G/1K 宝箱徽记、1N 三态、2B/2C 中性砖、HUD/锁定环/蓄力/光束、暗房；**`#include "ch3_scenes_1a1b.h"`，1A/1B 路由到新场景（`drawIntro` 改为巨镜空厅）** |
| `ch3/ch3_paint.h` | 2484 | 共用调色板/画笔（fill/glow/星芒/镜面/梯度/图标；3渲2 工具：`bevelBlock/castShadow/groundAO/addShaft/floorReflect/floorRing/labelPill/keycap3D/glassBevel` 等） |
| `ch3/ch3_cinema.h` | 6304 | 2F Boss 房（3D 黑玻璃竞技场/侧壁骑士壁龛/前景视差台口）+ 镜之布莱萨/镜分身/潜镜/镜光 WARNING/ACTIVE + 120 帧击破 + 1140 帧过场 + FINISHED 余晖（`Ch2EndFX` 后处理；纯白/纯黑满屏段跳过后处理）；**2026-12-26 P1/P3/P4：不透明 `fillR/lineA` 走 `SDL_BLENDMODE_NONE`、去两处死填充、`vignetteBaked`、`polyA`→`ArtFX::fillPolyFast`** |
| `ch3/ch3_audio.h` | 1203 | `Ch3Music`：5 场景无缝循环立体声 BGM（探索/Boss/狂暴/过场/余晖）+ Ch3 音效合成 |
| `ch3/ch3_map.h` | 2633 | 地图/罗盘 UI（header-only）：`ch3map::compute`（目标优先级/标记/BFS 路径/房内目标/门级指引）、`drawMap`（21 房覆盖层）、`drawHud`（顶栏徽章+世界指引+进房提示）；只读确定性；2B/2C 不读 plates |

### ch4/ 子目录: Chapter 4 "THE NEST / 万殖之巢"（粗略版）
| 文件 | 行数 | 内容 |
|------|------|------|
| `ch4/ch4_nest.h` | 3973 | Ch4Nest — 纵版射击三段巢穴（喉咙/教堂/核心门）、Fornax/Chorus/Portcullis 机制中 Boss + 3 CHECKPOINT、Proliferatrix（1/3 血逃）、井壳黑洞 Boss（4 潮汐环→接缝→玻璃碎裂）、布丽莎救援、90 秒限时逃亡；全状态 visit 存档；**2026-12-26：`drawScreenFx` 消费 `flashTimer`（环破 20/井壳 40；FINISHED 仍 `drawFinalFlash`）+ `setFxAccessibility`（`effFlashAlpha` ×0.35 / shake 0）+ `debugFlashTimer/debugSetFlashTimer`** |

### tests/ 与 docs/（v1.3.1）
| 路径 | 内容 |
|------|------|
| `tests/ch3_smoke.cpp` | **v1.3.1 发布版**：T0–T12，3201/0，12,071 帧，12 AUTO。**v1.3.2（2026-12-26 最终）**：**T13 1A 巨镜（102 检查）** + **T14 1B 水晶（219 检查）** + T10 +11（r96 提示/cue/触发、读档/冻结 E 边沿、DONE 提示、三态飘字）：**PASS — 6076 passed / 0 failed，exit 0**；全流程 **13,553 帧**（预算 43,200）/ **17 AUTO**（629 1223 1659 1673 1745 2275 3556 4087 4871 4885 5061 5752 7707 7916 11159 11313 12292）；自然开场 71 帧；12-17 frozen 为 6036/0（T13 81 / T14 211） |
| `tests/ch3_qa.cpp` | **v1.3.1 发布版**：196 张、180/180 断言、exit 0、7 张 contact sheet。**v1.3.2（2026-12-26 最终；Cold Glass 美术后重拍）**：**235 张 / 513 检查 passed / 0 failed**（exit 0；1A 13 + 1B 19 + 其他房 36 + boss 9 + cutscene 18 + lock 9 + ui 19 + affordance 100 + map 12），`art/readme/v1.3.2_ch3/`（**最终美术重拍：235 PNG、9 contact sheets、`before_after_art.png`、`perf_v1.3.2_run1/2/3` + `perf_compare`、README（最终版）/manifest 235、`make_contact_sheets.py`；`v1.3.1_ch3/` 未动**）；**新 UI/Ch4 集 `art/readme/v1.3.2_ui/`**（01–22 屏 + contact_ui_final + Ch4 3 表/27 帧 + ingame 8 帧）；缆线带按包络重锚、恢复虚空断言（坑亮度 9..22、星/碎片亮像素、桥口 0 亮像素）、`THE WAY BACK IS DARK`/`THE SPAN IS WAKING` 检查（+9） |
| `tests/ch4_smoke.cpp` | 第四章无头冒烟（rough）；**2026-12-26：15 项 PASS**（新增 Test 5：真实 WELL 环破 20 / 井壳 40 的 `flashTimer`、`drawScreenFx` 绘制亮度、公式；`ch4_smoke` 9→15） |
| `tests/ch3_lock_graph.cpp` | **2026-12-26 新增**：门锁图/软锁门禁（独立无头、不链 SDL、不硬编码门表）：**1,295/0**（静态 734 + 几何 550 + 状态 11）；39,600 态 / 91 目标 / 0 死端 / 最短 25；9/9 变异；`WARN` 2D 无炮 299（可逆非软锁）；~0.2 s |
| `tests/save_system_test.cpp` | **2026-12-26 新增**：存档健壮性 + GameSettings v2 矩阵（`.bak` 轮换/回退、精确 payload、失败回滚、损坏原因、v1/v2 设置、坏行/CRLF/越界）：**122/0 PASS** |
| `tests/audio_sfx_variation.cpp` | **2026-12-26 新增**：10 个 gameplay SFX 的 3-take 确定性变体 + 平滑 ducking（voice + 可选事件）+ 三炮错峰：**69/0 PASS** |
| `tests/accessibility_test.cpp` | **2026-12-26 新增**：`REDUCE SHAKE/FLASH` 有效值（Ch3 有效 view、Ch4 effFlashAlpha/位移、Ch2 结尾）+ 渲染亮度 + 存档字节不变：**78/0 PASS** |
| `tests/cutscene_audio_preview.cpp` | Ch2 结尾过场音频离线预览/接缝/声场 |
| `docs/CH3_EASTERN_PALACE_REFERENCE.md` | 原版 ALttP 东方神殿逐房对照 + 来源 URL + **36 项偏差（D1–D36）** + 锁/宝箱/敌人矩阵（1G 地图+碎片1、1K 罗盘+碎片2 双奖励；1A/1B 改版 = D36） |
| `docs/CH3_EASTERN_PALACE_REMAKE.md` | Ch3 重制设计/操作（含 TAB/M 地图、1A 巨镜 Shift、1B 水晶）/棱镜炮规则/镜之布莱萨阶段/19s 过场/地图罗盘 §7.3/美术升级/审计记录 §11.5–11.6 + **§11.7 1A/1B 改版终验（art frozen、QA 513/0、perf、mknodes、DOCX；12-26 pass：r96/三态/warpLens/Ch4 flash/音频/存档/无障碍/lock_graph/2F perf）+ §11.8 Cold Glass 最终美术轮** |
| `docs/CH3_MAP_COMPASS.md` | 宫殿地图与罗盘（D35）：双奖励、状态机、21 房覆盖层、目标优先级、2B/2C 中立性、HUD 安全区、存档 v9、审计 48/48（外部脚本，未入库）；**§12 = 1A/1B 影响（不变项/存档 v10/cleared/提示）+ 2026-12-26 终验 + §12.7 Cold Glass** |
| `docs/CH3_ART_UPGRADE.md` / `docs/CH3_ART_DIRECTION_AUDIT.md` | 3渲2 美术升级后态（碰撞语法/逐房矩阵/提示表/1O 亮度/性能/遗留；**§11 = 1A/1B 改版美术/cue 契约 + §11.6 审计 + §11.7 2026-12-26 健壮性轮 + §12 = Cold Glass 最终美术轮**）与 art-audit 前态审计+规范+预览复核 |
| `docs/CH3_1A_1B_REDESIGN.md` | **v1.3.2 1A/1B 权威设计**（数值/状态机/存档 v10/已知取舍；lead，2026-12-17；**§9 = 12-26 快照；§9.1 = Cold Glass 最终美术轮**） |
| `docs/CH2_ENDING_CUTSCENE.md` / `docs/CH3_OPENING_NARRATION_DRAFT.md` | Ch2 纯画面过场（含 12-26 warpLens 修复/无障碍 §8.4）+ Ch3 开场 12 页旁白（不得改） |
| `docs/第三章镜宫流程_大白话.txt` / `.docx` | 第三章中文图文流程攻略（TXT 已按 1A/1B 改版 + 12-26 修订更新；**DOCX 2026-12-26 重建后 FROZEN 只读**：chmod 444、8,525,139 bytes、sha256 `b4754570…ba54ec`、mtime 01:20:06；36 编号图 + 封面拼图 / 8 编号表 / 37 嵌入图；LibreOffice 61 页；Capture/text 为 Cold Glass 之前，流程有效；**不要重建**；1A/1B 图取自 `v1.3.2_ch3/shots`） |
| `art/readme/ch3_walkthrough/` | **冻结 DOCX 配图资产**（只加了冻结说明，未重生成）；流程文档配图与脚本：`map_1F.png` / `map_2F.png`（**2026-12-17 已按 1A 巨镜 / 1B 双水晶更新**）、`cover_strip.png`、`make_maps.py`、`make_cover.py`、`build_docx.py`、`README.txt`（截图源已切至 `v1.3.2_ch3`；封面 `cover_strip.png` 重拍；**DOCX 已重建后 FROZEN：chmod 444、在 Cold Glass 轮前冻结（sha256 `b4754570…ba54ec`），以后禁止自动重建/覆盖；`build_docx.py` 默认拒绝写入，除非用户明确要求并设 `HUNTRESS_WALKTHROUGH_DOCX_REBUILD=1`。** |
| `art/readme/v1.3.1_ch3/` | **v1.3.1 发布版** QA 产物（历史基线）：196 `shots/` + 7 contact sheet + `before_upgrade/` 180 + before/after + perf + README/manifest/script |
| `art/readme/v1.3.2_ch3/` | **v1.3.2 最终美术 QA 产物**（Cold Glass 重拍；**235 张 / 513 检查 / 0 失败**）：`shots/` 235 PNG、`shot_manifest.txt` 235、`README.txt`、9 contact sheet（`contact_all_rooms` + 8 类）+ `before_after_art.png` + 16 精选顶层图、`perf_v1.3.2_run1/2/3.txt` + `perf_compare.txt`、`make_contact_sheets.py`；`v1.3.1_ch3/` 未动 |
| `art/readme/v1.3.2_ui/` | **v1.3.2 新增** UI/Ch4 截图集：`contact_ui_final.png`、`01_start.png` … `22_narration_ch4.png`、`ch4/`（3 表 + 27 `ch4_final` 帧）、`ingame/`（05/08/08b/08c/09/09b/09c/09d 共 8 帧）、`README.txt` |

### 休眠资产 (grep `[DORMANT]` 查找)

| 资产 | 文件 | 激活条件 |
|------|------|------|
| Druid | player.h | 休眠（Ch3 v1.3.x 重制为 Bryssa 徒步 + 棱镜炮，未使用 Druid；原版保留） |
| Dryad（树妖） | player.h | 休眠，第三章候选 |
| DruidWraithlight（德鲁伊·幽光） | player.h | 休眠，原版 Druid 迭代 |
| TrainerUpgrade（训练机升级·狮鹫） | player.h | 休眠，训练机后续升级 |
| setStartBgm() | audio.h | 开始画面专属 BGM 设计完成后 |
| TEST 测试模式（updateTestScreen/drawTestScreen + 预设状态跳转） | game.h | 命令行 `./shooter --test`（主菜单才显示 TEST 项） |

### 关键设计决策

- **Player 切换**：`resetGame()` 中根据 `isSideScrolling` 分支选择 player 指针指向的实例
- **Ch2 移动**：在 `updateGameplay` 中直接读键移动，不走 `handleInput()`
- **Ch2 射击**：`addBulletSideScrollAt(Player&)` 支持任意枪位，dx=11 恒定速度
- **Ch1 射击**：`addBullet(TrainingPlane&)` 依赖 `getT()` 做透视弹道
- **Ch1 子弹横飞 Bug 根因**：`sideScroll` 未初始化，垃圾值随机触发 Ch2 弹道 — 修复在 `addBullet()` 中显式设 `sideScroll=false`
- **碰撞 ID 机制**：Ch1Shockwave 用 `lastHitBySW == sw.id`，Ch2Pulse 用 `lastHitByPulse == w.id`，每波唯一，每敌人只受一次伤害
- **Ch2 流程状态机**：`ch2Flow`（Ch2Flow 九段枚举：GATE/CORRIDOR/SPHERE/CHASE/LAB/BOSS/ENDED/AIRLOCK/ENDING）在 `updateGameplay` 的 Ch2 分支 switch 分发，
  对话更新/脉冲释放/白色能量等共享逻辑放公共区；Boss 击败演出 `deathTimer>=140` → `enterCh2Flow(C2_ENDING)` 播纯画面过场 → 播完 `enterCh2Flow(C2_ENDED)`（黑底）→ MISSION COMPLETE；不再调用 `startCh2Epilogue()`，解释移到 Ch3 开场 12 页
- **Ch2 球体Boss 入场**：正常流程用 `startEnteringAt(scrollX)`（世界坐标=当前滚动+1200），
  测试模式用 `startEntering()`（依赖滚动从 0 开始）
- **Ch2 章节Boss**：Ch2AggregatrixBoss 独立类（ENTERING→PHASE1→SPLIT→PHASE2→DYING），
  主体三模式弹幕循环；游离盾独立状态机（E_IDLE→E_SCAN→E_BLINK→E_FIRE）；Boss 受击只做反馈，不再给任何能量条充能
- **Ch2 章节Boss 玩家边界**：Boss 战 `ch2EnergyWallX()` 把机头活动边界从 642 收缩到 470，并绘制淡红能量帘；
  不在 Boss 战以外的段落生效
- **Ch3 章节（v1.3.0/1.3.1 + v1.3.2 1A/1B 改版 + Cold Glass）关键设计**：1A/1B（`v1.3.2`）：1A 空厅+中央巨镜（`Ch3Mirror`/`Ch3MirrorSystem`，Shift 边沿 582f 演出→pair 1；演出中 `updateExplore` 提前返回、TAB 拒绝、锁搜索关闭）；1B 无怪双水晶（`Ch3CrystalPuzzle`：水晶20×2 各 20 发→光子 14f→水晶8；停火 42f/换目标 24f 回收；FULL 不衰减；觉醒→慢 Bezier/快 R1=150/分裂 R2=88/聚合；72f 门管线→pair 2）；`1A.cleared`=镜成、`1B.cleared`=心醒；v10 入档 `mirrors`/`crystals`；房间/门/锁/敌人/道具全是 `ch3_rooms.h` 纯静态数据 + `ch3_types.h` 契约，运行时可变状态全部在 `Ch3GlassPalace::visit()`（v9 含 `hasMap/hasCompass/mapOpen`）；`ch3_art.h`/`ch3_cinema.h`/`ch3_map.h` 为**只读确定性绘制**（只读 `Ch3View`/`Ch3RoomState`/`Ch3BossState`/`Ch3CutsceneState`/计时器/`hashU`，不 `rand()`、不改状态；`ch3map::compute` 为纯函数）；**碰撞↔视觉语法**：实体在碰撞矩形内挤出 3D、可走物读齐平/镜池/残影/头顶、2B/2C 中立（D34/D35）；棱镜炮 = Shift 锁定 120 帧 → 开炮（普通敌人必杀 + 48px 溅射 2 伤）→ 击杀且 Shift 仍按住则 22 帧后自动续锁（非致命须松开）；基础弹永远是 12 帧冷却、±0.055 rad 抖动的无锁定脉冲弹；镜之布莱萨 120 HP/3 阶段/5 发 + 镜分身 ECHO，击破后 120f 碎裂 + 1140f 过场（6 条字幕）→ `startCh3Epilogue()` 5 页 → 结算；QA 钩子集中在 `Ch3GlassPalace` 公有段（`qaSkipIntro/qaSkipToBoss/qaTeleportRoom/qaDefeatEnemies/qaSet*/动态 getter`），不污染正常流程；`--selftest` 用这些钩子跑 1A→Boss→过场→旁白→Ch4

- **语音系统（VOICE OVER）**：旁白页/对话行切换时播放配音；文本→文件映射由
  `voice/voice_manifest.txt`（`<lang> <crc32(英文原文)> <相对路径>`，启动时加载）提供，
  文本改动自动映射新文件，缺失文件静默降级（对话保留合成电报音）；
  旁白打字机字母弹出音效（sndTeletype）始终保留；`voiceLang` 三态
  （0=中文默认/1=English/2=OFF 只留字母音效）在 OPTIONS 菜单循环切换；
  语音生成管线 `tools/voice_pipeline.py`（collect 提取 game.h 台词+按章节归属
  +校验中英翻译 → generate 按角色音色合成并生成 manifest，
  `--chapters 1,2` 按章节过滤，edge-tts/piper/gpt-sovits 后端）
- **语音资源现状（2026-12-15 核实）**：本地 `v2.0.0/multiple code files/voice/` 只有 ch1/ch2：**182 个 WAV，34MB**（`voice/<zh|en>/ch1、ch2/`）+ `voice_manifest.txt`（182 行，**无 ch3/ch4/ch5 条目**）。**Ch3 开场 12 页**（原 Ch2 5 页解释已并入）与 Ch4/Ch5 开场新旁白**都没有 WAV**，运行期按整页 CRC32 查不到 → 静默回退（旁白保留 `sndTeletype` 合成电报音，不报错）。v1.2.31 改写的 Ch2 僚机/关底 Boss 新台词也尚未重新配音（`voice/` 为旧版本地生成资源）。
  `tools/voice_pipeline.py`：已移除 `startCh2Epilogue` 死块；Ch3 开场 12 页（及 Ch4/Ch5 开场、3 条僚机对话）的英文→中文已补进 `ZH`；`extract_lines()` 当前提取 **112 条**（45 narration + 67 dialogue，Ch1–Ch5）、ZH 覆盖 **100%**；Ch3 12 页按 `case 2` 归入 `ch3/nar_01..12.wav`；**未运行 `generate`**（未改任何 WAV/manifest）；`tools/voice_script.json` 仍是 2026-12-08 旧版，待以后 `collect`/`generate` 刷新。`voice_pipeline.py` 只提取 `game.h`，Ch3/Ch4 模块内 `queueDialogue` 不在提取范围（既有边界）。
  v1.3.x Ch3 重制后：Ch3 开场 12 页旁白仍未变、仍无 WAV；Ch3 模块内新对白（醒来 3 句 / 1D 棱镜炮 2 句 / 1N 大钥匙 / 1H 回声 3 句 / 2B 提示等）与 19s 过场 6 条字幕（`ch3_cinema.h` 字幕，不是 `narration`）都不在 `voice_pipeline.py` 提取范围（只提取 `game.h`），运行期无配音（对白/字幕照常显示，旁白电报音保留）；后续需要把 Ch3 `queueDialogue` 与 `cutLines()` 纳入提取/生成，或接受现状；
需要重新配音时：`python3 tools/voice_pipeline.py generate --chapters 3`（Ch3 开场）、`--chapters 2`（Ch2 新台词）、`--chapters 4,5`（Ch4/Ch5 开场），然后重新打包 `voice/` 与 manifest；
  发布 .app 时需一并打包 voice/ 目录；目录结构 `voice/<zh|en>/ch<N>/nar_XX.wav + dlg_<角色>_XX.wav`
- **存档系统（Ver 1.2.23）**：暂停时把整帧状态按固定顺序序列化写盘（含飞行中的子弹/敌人/粒子/
  对话打字进度/背景滚动），读档反序列化后强制 `paused=true`，因此重绘出的就是存档那一帧，
  玩家在暂停菜单选 RESUME 才走 3-2-1 倒计时继续
  - 每个状态类实现 `visit(Ar&)`（成员模板，可访问 private）；指针成员不入档，读档后重新绑定
  - 文件结构：magic "SFSSAVE0" + 格式版本 + 游戏版本 + payload 长度 + CRC32 + payload；
    payload 首部是 SaveMeta 摘要（章节/分数/血量/流程段落/时间），列表只读摘要
  - 槽位：AUTO + SLOT 1-6；另可进入游戏内文件浏览器自由读档 / 另存为任意路径
  - 自动存档点：每章开始 + Ch2 每次 `enterCh2Flow()` 段落切换（`C2_ENDED` 除外；进入 `C2_ENDING` 会写一次 AUTO）；Ch3 由模块 `consumeAutoSaveRequest()` 触发：进 2F Boss 房、Boss 击破/进过场、拾取小钥匙/大钥匙/棱镜炮/碎片、关键门解锁/清场/落箱/伏击清场等；**v1.3.2 新增：1A 巨镜完成、1B 每枚水晶20 打满 / 心脏觉醒 / 北门点亮**（Game 收到后写 AUTO）
  - 存档目录 ./saves/，不可写回退 ~/Library/Application Support/HuntressEchoesFromTheWell/saves/，
    环境变量 HUNTRESS_SAVE_DIR 可强制指定（兼容旧 SFSS_SAVE_DIR；--selftest 用它写到 /tmp）
  - 布局规则：改动 serializeAll 字段顺序/类型必须 +1 SAVE_FORMAT_VERSION（只按格式版本拒绝旧档）
  - 落盘/回退（2026-12-26）：`.bak` 备份 + 原子写 + 回退 + 回滚 + 明确原因 + AUTO 失败重试 + `GAME SAVED` 停留 + 暂停子菜单 BGM 连续（`pausedSubmenu`）+ `startJustEntered`（见上方「存档健壮性」与「设置 / 无障碍」条）；`--mknodes` 不留 `.bak`。
- **节点存档生成器（--mknodes，Ver 1.2.23 补充；v1.3.1 补充 n35）**：TEST 模式跳关功能的替代方案，
  把 35 个测试节点直接生成为存档文件（saves/nXX_*.sav），读档即等于跳到该节点；其中
  `n35_ch3_start.sav` 是**第三章 · 迷宫门口**默认入口：跳过 12 页开场旁白与 1A 醒来演出，
  保存在 1A THE THRESHOLD 起点（400,508 / PH_EXPLORE / 6 HP / 无道具 / openLocks=0 /
  未开地图；**v1.3.2 v10 还校验巨镜 IDLE、两枚水晶 0/0、心脏未觉醒/门未亮**）；读档路径 LOAD GAME → BROWSE FILE；这是**开发版默认存档**（项目根 `saves/`），发行版不预置默认存档。**v9 及更早节点存档在 v10 下失效 → 已重跑 `./shooter --mknodes`：35/35 ok、0 failed，重载 35 ok（v10）；`saves/` = n01–n35 + `NODES_README.txt`（`--mknodes` 清理伴随文件、不留 `.bak`；2026-12-26 复跑仍 35/35 + reload 35），`auto.sav`/`slot1.sav` 未动（发行包存档目录仅 `auto.sav` + `settings.dat`）**
  - 三段式维护：nodeTable()（清单）+ buildNodeState()（怎么摆）+ nodeVerify()（怎么验）；
    加节点 = 各加一条，然后重跑 ./shooter --mknodes 刷新全部存档
  - 生成时必须过三道校验：状态自校验 / 文件回读 / 读档渲染非空（防"生成成功但节点不对"）
  - 节点空跑必须走 nodeStep()（先 background/sideBg update 再 updateGameplay），
    与主循环 stepFrame() 同序；只调 updateGameplay 会让侧滚背景不滚动（球体 Boss 卡 ENTERING）
- **只移动不改逻辑**：重构全部是剪切粘贴，零行逻辑修改

## OOP 重构后检查清单

每次 OOP 重构（拆分/合并类、重命名、提取方法）完成后，必须逐项检查：
1. 编译零错误零警告
2. 运行 `./shooter` 快速启动，确认不崩溃
3. 逐项核对受影响的功能点（用 `grep -n` 查找所有调用方，确认每个调用点已更新）
4. 全局搜索旧方法名/旧类名，确保无残留引用
5. 涉及战斗/流程/存档的改动，跑 `./shooter --selftest`（存档往返 + 菜单接线 + 跨章节读档 +
   设置持久化 + 第二章纯画面过场自动播放/中段存档/交接 + Ch3 开场 12 页/1A/整机存档/Boss→过场→收束旁白→Ch4 + 8 场景音频 + Ch3 5 场景音频巡检 + 存档健壮性 16 项 + BGM 连续 6 项 + 无障碍往返，全部必须 PASS；v1.3.2 94/0）；改 `ch3/` 还要跑 `tests/ch3_smoke.cpp`（**T0–T14**，0=PASS；v1.3.2 6076/0）**+ `tests/ch3_lock_graph.cpp`（门锁图/软锁，1,295/0）+ `tests/ch3_qa.cpp`**；改存档/设置再跑 `tests/save_system_test.cpp`（122/0）；改音频再跑 `tests/audio_sfx_variation.cpp`（69/0）+ `--cutscene-audio` WAV sha 对比；改无障碍再跑 `tests/accessibility_test.cpp`（78/0）

## 开发日志格式规范

`DEVELOPMENT_LOG.md` 遵循以下格式规则：

1. **标题行**：`  Ver X.X.X | 简短中文概括`（**行首 2 空格缩进**，不超过一行）；
   标题行下面**直接跟第一个条目**，不要空行、不要 `----` 分隔线
   - 只有里程碑大版本（0.1.0 / 1.1.0 / 1.2.0 这类）才用 `Ver X | 日期` + `----` 分隔线做章节大标题
2. **条目**：全部使用 `- ` 开头，4 空格缩进。**每个条目之间必须用空行分隔**（确保 Markdown 预览模式下条目正确换行）。续行用 6+ 空格缩进紧跟父条目；子条目用 6 空格 + `- `。
3. **顺序**：新功能/优化/enhancement 在前，**BUGFIX 统一在最后**
4. **BUGFIX 格式**：`- BUGFIX: 问题描述 + 修复方法`，与其他条目同级缩进
5. 每个条目尽量控制在一行内，避免不必要的多行展开
6. 版本号不变的小补充（如仅补语音资源、仅补开发工具）用 `  Ver X.X.X (补充) | ...` 标题，与上一版本共用版本号

## 发布流程 (/release 技能)

每次发布新版本时，按以下步骤操作：

0. **App 图标**：确认 `art/icon/huntress/Huntress.icns` 为当前定稿；发布脚本会复制进 `Contents/Resources/` 并写 `CFBundleIconFile`
1. **开发日志**：在 `DEVELOPMENT_LOG.md` 末尾写入新版本条目（格式参照已有条目）
2. **源码版本号**：修改 `font.drawString(r, "Ver X.X.X", ...)` 中的版本号
3. **README 更新**：
   - 下载链接：新增最新版本，保留历史版本
   - What's New：用人话简述最近更新（下次发版直接替换内容）
   - 项目结构：更新版本号和 Release Version 目录
4. **运行发布脚本**：
   ```bash
   .claude/skills/release.sh <version> <title> <notes>
   ```
   脚本自动完成：编译 → .app 封装（含 `Huntress.icns` + `CFBundleIconFile` 校验）→ 签名 → zip → git commit/push → gh release

### 发布脚本示例
```bash
.claude/skills/release.sh 1.2.9 \
  "Ver 1.2.9: 新功能描述" \
  "## 更新内容\n- 功能A\n- 功能B"
```
