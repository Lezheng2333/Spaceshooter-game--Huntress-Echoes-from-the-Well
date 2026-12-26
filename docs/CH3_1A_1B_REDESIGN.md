# 第三章 1A / 1B 改版设计（v1.3.2，2026-12）

> 需求来源：`docs/镜宫修改意见.txt`。本文记录实现口径、数值、状态机、存档与验证方式，供后续改 1A/1B 或把「镜子」复用到其它房间时对照。
> 代码位置：`v2.0.0/multiple code files/ch3/`。存档格式 **v10**（`SAVE_GAME_VERSION=10302`，显示 `Ver 1.3.2`；v9 及更早存档不兼容）。
>
> **v1.3.2 状态**：本设计随 **v1.3.2（2026-12-26 发布）** 交付。2026-12-26 的「冷玻璃 · 静信号」最终美术轮重绘了 1A/1B 与全项目美术/UI（语义色、`ui_style.h`、`art/readme/v1.3.2_ui/` 等）；**设计/数值/状态机/存档（v10）均未变**。见 §9.1 与 `docs/CH3_ART_UPGRADE.md` §12。

---

## 1. 总览

| 房间 | 旧版（v1.3.1） | 新版（本改版） |
|---|---|---|
| **1A THE THRESHOLD** | 3 罐 + 中罐下开关 → 开北门；教练机残骸；两侧断崖门洞、侧镜、雕像、马赛克、吊灯、拱门；3 只 Popo 之外的空厅 | **空厅 + 中央巨镜**（Shift 互动 9.7s 演出：倒影彩→黑 5s → 红眼 → 黑影猛击/辐射裂纹 → 黑影遁入镜深处 → 能量管线点亮北门）；残骸/罐子/开关/旧装饰全删；玩家出生在最下方 |
| **1B THE GLASS BRIDGE** | 3 只 Popo；桥面暗砖开关；吊灯；雕像；潮汐锯齿深渊 | **无怪 / 无吊灯**；上方左右墙镜可映出靠近的 Bryssa；**深渊保留旧版外观**（星点 / 雾光 / 悬浮玻璃碎片 / 抬升边沿 / 上下断裂玻璃锯齿），只优化锯齿排布；下方左右雕像 → 暗淡的**水晶20（正二十面体）**；中央暗砖 → 挡路的**水晶8（正八面体）**；Space 充能水晶20 → 光子沿管线充水晶8 → 两枚打满后水晶8 觉醒（慢速 Bezier / 范围1 快转 / 范围2 分裂让路）→ 底座能量管线点亮北门 |

两扇门仍是 `DL_SEALED` + `openLocks` 位：**pair 1 = 1A 巨镜完成**，**pair 2 = 1B 水晶8 充能 + 北门管线完成**。地图/罗盘无需改图与目标优先级（仍从 1A 指 1G，pair 1/2 在未解锁时显示 `ST_SEAL`，解锁后 `ST_OPEN`）。

---

## 2. 可复用镜子类：`ch3::Ch3Mirror` / `Ch3MirrorSystem`（`ch3_mirror.h`）

需求要求「给镜子写一个类，这个章节会用到很多镜子的效果」。实现为一个**纯逻辑状态机类**（不碰音频/不直接改门锁；美术只读其字段，逻辑负责音效、自动存档、开门）：

- `Ch3Mirror`：单个镜子几何 + 运行时状态 + 状态机 + `visit()` 可存档字段。
  - 模式：`MIRROR_MODE_WALL`（墙镜：靠近只出倒影，1B 左右两面） / `MIRROR_MODE_EVENT`（剧情镜：1A 中央巨镜，Shift 互动 + 完整演出）。
  - 状态：`IDLE → APPROACH → DARKEN → EYES → PUNCH → SHADOW → ENERGY → DONE`。
  - 可存档字段：`state, timer, totalTimer, near, reflect, darken, eyes, punch, shadow, crack, energy, done, doorLit`。
  - 事件位：`MIRROR_EV_START / EYES / PUNCH / SHADOW / ENERGY / DONE`，由逻辑层消费。
  - 几何配置在 `Ch3MirrorSystem::reset()` 注册：1A 巨镜 + 1B 左右墙镜；该集合 `visit()` 序列化；后续房间可继续 `configure()` 新墙镜/剧情镜。
- `Ch3MirrorSystem::update(px, py, shiftEdge, allowEvent, curRoom)` 返回合并事件；`cinematicActive()`、`eventDone()`、`eventInRange()`、`cancelCinematic()`（仅 QA）等查询。

### 2.1 1A 巨镜几何（逻辑 / 美术 / 碰撞共用常数）

| 项 | 值 |
|---|---|
| 镜面中心 / 尺寸 | `(400, 238)` / `288 × 200`（上沿 y=138，下沿 y=338） |
| 碰撞矩形（镜座/镜框） | `x=262..538, y=146..330`（左右各留 ~200px 绕行；北门在 (400,84)） |
| 互动点 / 半径 | `(400, 380)` / 96（镜子正前方；从背面/侧面不会触发） |
| 观看位（自动后退） | `(400, 430)` |
| 出生点 | `(400, 508)`（最下方） |

### 2.2 1A 巨镜演出时间轴（60fps；总 582f ≈ 9.7s）

| 状态 | 帧数 | 画面/逻辑 | 音效 / 反馈 |
|---|---|---|---|
| `APPROACH` | 30 | 玩家自动退到观看位 `(400,430)`，面朝镜子；输入冻结；倒影保持彩色 | `MIRROR_EV_START`：`sndMirrorActivate()`，`THE GLASS REMEMBERS` |
| `DARKEN` | **300（5.0s）** | 镜中 Bryssa 倒影从彩色逐渐变为纯黑；`darken 0→1`（线性） | 起始无额外音；`sndMirrorActivate` 尾音延续 |
| `EYES` | 40 | 黑影睁眼：`eyes 0→1`（前 12f），红色眼睛 + 红光 | `MIRROR_EV_EYES`：`sndMirrorEyes()`，轻震屏，`SOMETHING LOOKS BACK` |
| `PUNCH` | 44 | 黑影蓄力（0–11f）→ **命中帧 timer=12** → 辐射裂纹在 24f 内展开；镜头轻震/白闪；镜子**不碎裂、不出现破洞** | timer=12 触发 `MIRROR_EV_PUNCH`：`sndMirrorPunch()`，震屏，`THE GLASS CRACKS`，撞击粒子 |
| `SHADOW` | 84 | 黑影往镜面深处跑去、缩小/淡出（`shadow 0→1`）；裂纹保留 | `MIRROR_EV_SHADOW`：`sndMirrorShadow()` |
| `ENERGY` | 84 | 镜背→北门能量管线从镜子侧开始充盈绿光（`energy 0→1`）；门由暗变亮 | `MIRROR_EV_ENERGY`：`sndMirrorConduitStart()` |
| `DONE` | — | 管线充满、门点亮：`openLocks |= 1<<1`；`rooms[1A].cleared=true`；`extras|=1`；裂纹与亮门保留；倒影只留很淡残影 | `MIRROR_EV_DONE`：`sndConduitDone()`，震屏/白闪，`THE WAY IS LIT`，**自动存档** |

- Shift 互动：仅在 `state==IDLE` 且玩家在互动半径内、按下的**边沿**触发（`mirrorShiftPrev` 不入档，读档复位）。
- **提示 / 世界 cue / 触发统一 r96（2026-12-26）**：`Ch3GlassPalace::mirrorPromptVisible()` 是唯一提示判定（IDLE 直接 `Ch3Mirror::inInteractRange`；DONE 用同圆心 r96 + 镜前区），`ch3_scenes_1a1b.h` 的 1A 世界 cue 改调 `m->inInteractRange(px, py)`（旧 `dist ≤108`/`R+12` 环带删除）——`(400,481)`（d≈101）无提示、无 cue、Shift 不启动；`(400,470)`（d≈90）提示 + cue + 触发；`(400,430)` DONE 后 `THE MIRROR IS CRACKED`。
- **输入边沿（2026-12-26）**：`interactWas` 为非存档运行态；新增公有 `suppressHeldInput()`（置 `interactWas=true; mirrorShiftPrev=true`），由 `Game::finishLoad` / 倒计时结束 / `enterRoom` / `qaTeleportRoom` 调用；1A 冻结期与死亡/重生同步 `interactWas = E`。效果：读档/暂停恢复/进房/过门时按住 E 不会在解冻首帧误触发开箱/开镜/互动。`Ch3Mirror::autoSave` 死字段（非存档）已删除。
- 演出期间：`updateExplore` 提前返回——移动/射击/门/E/机关/消耗品全部冻结；`TAB/M` 地图被拒绝；`updateLock` 不执行（Shift 不会触发棱镜炮搜索/锁定）；`buildView` 不显示锁定视图。
- 完成后：Shift 不再重播；靠近镜子提示 `THE MIRROR IS CRACKED`；玩家绕过镜子左右两侧去北门。
- 倒影在 `IDLE` 时随玩家在正面靠近而浮现（`near/reflect`）；`DONE` 后只留 30% 淡影（玻璃已裂、影子已离开）。

---

## 3. 1B 双水晶谜题：`ch3::Ch3CrystalPuzzle`（`ch3_crystal.h`）

### 3.1 几何 / 数值

| 项 | 值 |
|---|---|
| 水晶20 位置 | 左 `(140,460)`，右 `(660,460)`（原两尊雕像位） |
| 水晶20 命中半径 / 碰撞半径 | 25 / 20 |
| 水晶20 所需命中 | **20 发**（与正二十面体 20 个三角面一一对应） |
| 水晶8 位置 / 命中半径 / 碰撞半径 | `(400,320)`（桥面中央）/ 30（子弹命中，未分裂时吸收）/ 26（动态挡路） |
| 范围1 / 范围2 半径 | **150 / 88**（以水晶8 为圆心；上下通过完全对称） |
| 光子飞行 | 14f（水晶20 → 水晶8）；回收光子 10f、错峰 0..14f |
| 停火宽限 | 42f（0.7s）无命中 → 开始回收 |
| 回收/暗淡 | 24f（0.4s）；`hits` 立即清零，`charge` 按 smoothstep 降为 0 |
| 水晶8 → 北门 管线 | 72f（1.2s）；充满后才 `openLocks |= 1<<2` |
| 分裂 / 聚合 | 22f / 26f；`split>0.12` 期间水晶8 不挡玩家/子弹 |
| 旋转 | 慢：8 段 × 60f = 480f/圈，每段 cubic-bezier(0.72,0,0.28,1) 时快时慢；快：96f/圈；分裂/聚合按快转 |
| 出生点 | 从 1A 进 1B：`(400,508)`；从 1C 回 1B：`(400,116)` |

### 3.2 水晶20 状态机

`IDLE → CHARGING → FULL`；`CHARGING → DRAIN → IDLE`；`FULL` 永不衰减。

- **命中**（仅基础弹 Space；`updatePlayerBullets` 在 `pointBlocked`/敌人之前检测）：未满时 `hits++`、`idleTimer=0`、发射 1 颗光子（14f 后抵达水晶8 使 `charge +1`）；第 20 发进入 `FULL`（同时 `sndCrystalFull()`）。
- **已满再打**：`CRYSTAL_EV_LOCKED`，只响 `sndCrystalLocked()` 与 `ALREADY FULL` 飘字，不增加任何进度。
- **停火回收**：`CHARGING` 且 `idleTimer ≥ 42f` → `DRAIN`：`hits=0`、取消未抵达光子、生成错峰回收光子（从水晶8 退回水晶20）、`charge` 24f 内降到 0；结束回 `IDLE`。
- **改打另一枚**：命中另一枚的瞬间，若这一枚正 `CHARGING` → 立即进入该枚的 `DRAIN`；已 `FULL` 的那枚不受影响。
- **回收中再命中该枚**：立即结束回收（旧进度作废），从这一发重新开始计数（`hits=1`）。
- 管线 A/B 的绿色充盈 = `charge / 20`；打满后约 14f（最后一颗光子抵达）达到 100%。

### 3.3 水晶8 状态机

- 充盈度 `getCrystal8Progress() = (chargeA + chargeB) / 40`（**按抵达能量**；打满 20 发后最后一颗光子约 14f 抵达，故约 0.23s 后到 50%/100%）。水晶20 亮度按 `hits/20` 即时变化；水晶8 亮度按 `charge` 渐进。
- **觉醒**：`hitsA>=20 && hitsB>=20 && chargeA>=19.999 && chargeB>=19.999`（`charge` 逐 1.0 累加、上限 20，等价于 20/20；`ch3_crystal.h` 常量 `(double)MAX - 0.001`）→ `heart.full=1`：
  - `rooms[1B].cleared=true`，`extras|=1`；自动存档；`sndCrystalAwaken()`；
  - 开始 72f 的「底座 → 北门」能量管线；完成后 `doorLit=1`、`openLocks |= 1<<2`、`extras|=2`、`sndConduitDone()`、自动存档；
  - 开始旋转（先慢速 Bezier）。
- **距离驱动**（每帧按玩家到 `(400,320)` 的距离）：
  - `d > 150`：慢速 Bezier 旋转（`spinMode=0`）；
  - `88 < d ≤ 150`：快速旋转（`spinMode=1`；从慢转快触发 `CRYSTAL_EV_SPIN_UP`）；
  - `d ≤ 88`：`splitTarget=1`，8 个三棱锥 22f 内散开（`split→1`，`spinMode=2`），**玩家/子弹可通过**；
  - 离开 `d≤88`：`splitTarget=0`，26f 内聚合（`split→0`），期间保持快转；若仍在范围1 内则持续快转，否则转慢；聚合完成后水晶8 重新挡路。
- 判定只看距离，所以**从南往北**与**从北往南**过桥触发完全相同。
- **打未分裂的心脏**：吸收但不计进度，飘字按三态（2026-12-26）：未觉醒 → `FEED THE OUTER CRYSTALS`；心脏已满、72f 门管线期 → `THE HEART FEEDS THE SPAN`；门亮后 → `THE HEART IS AWAKE`。旧的 `THE HEART IS SEALED` 已删除（仍保留 `sndCrystalLocked()` 无效音）。
- 碰撞：水晶8 在未觉醒或已聚合（`split≤0.12` 且不在 `splitTarget`）时挡玩家（半径 26+9）和子弹；分裂/聚合期间不挡。水晶20 始终挡玩家（半径 20+9），但子弹可命中（先于 `pointBlocked` 判定）。若聚合瞬间玩家恰好在水晶8 内，允许朝外逃逸（防卡死）。
- 出/进 1B：半途充能（`CHARGING/DRAIN`）清零；`FULL` 水晶20、`heart.full/doorEnergy/doorLit/spin` 保留；回房时水晶8 回到未分裂、慢转待机。

---

## 4. 音效（`audio.h` 新增，逻辑层触发）

| 事件 | API | 说明 |
|---|---|---|
| 巨镜开始 | `sndMirrorActivate()` | 深镜暗涌 + 上行玻璃微光 |
| 红眼睁开 | `sndMirrorEyes()` | 低频下坠 + 金属/玻璃锐响（需求指定「配合音效」） |
| 猛击/裂纹 | `sndMirrorPunch()` | 闷响冲击 + 玻璃开裂（短，不表现整面碎开） |
| 黑影遁入 | `sndMirrorShadow()` | 渐远 whoosh + 玻璃吞没 |
| 能量管线启动 | `sndMirrorConduitStart()` | 上行电磁/能量嗡鸣 |
| 门点亮（1A/1B） | `sndConduitDone()` | 能量抵达 + 门锁确认 |
| 水晶20 命中 | `sndCrystalHit(step)` | step 1..20，音高逐发爬升 |
| 水晶20 打满 | `sndCrystalFull()` | 上行三连音 + 玻璃余辉 |
| 已满无效 | `sndCrystalLocked()` | 低沉短促「无效」音（需求指定） |
| 回收/消散 | `sndCrystalDrain()` | 下行能量消散 + 光子回收（需求指定） |
| 光子抵达 | `sndPhotonArrive(pipe)` | 轻亮短音（左右略分音高） |
| 水晶8 觉醒 | `sndCrystalAwaken()` | 大和弦 + 低频展开 |
| 范围1 加速 | `sndCrystalSpinUp()` | 涡轮上行 |
| 分裂 / 聚合 | `sndCrystalSplit()` / `sndCrystalReform()` | 晶面分离 / 磁吸聚合 |
| 门被能量点亮 | `sndConduitDone()` + `sndDoorUnlock` 语义 | 见上 |

没有改 BGM 场景（1A/1B 仍用探索 BGM 0）；没有在 1A 演出中插入对话（避免冻结演出）；2F 结尾过场与 12 页开场旁白未改。

---

## 5. 存档 / 自动存档 / 读档

- **格式 v10**：`Ch3GlassPalace::visit()` 在 `rooms` 之后追加 `mirrors`（`Ch3MirrorSystem`）与 `crystals`（`Ch3CrystalPuzzle`）；`SAVE_FORMAT_VERSION 9→10`、`SAVE_GAME_VERSION 10301→10302`。所有旧节点存档与旧 dev 存档不兼容，需 `./shooter --mknodes` 重生成（`saves/auto.sav`/`slot1.sav` 不覆盖）。
- 可存档字段：镜子 `state/timer/totalTimer/near/reflect/darken/eyes/punch/shadow/crack/energy/done/doorLit`；水晶 `nodes[2]{hits,state,idleTimer,drainTimer,drainFrom,charge,lastHitFlash,fullFlash}`、`photons[20]{active,pipe,dir,age,life}`、`heart{full,spinMode,spin,spinClock,split,splitTarget,doorEnergy,doorLit}`。
- 读档复位瞬时输入：`mirrorShiftPrev=false`、提示冷却归零、锁/地图边沿复位；镜子演出/水晶衰减/光子/旋转/分裂均从存档字段继续，不依赖 `roomTimer`。
- **自动存档点（新增）**：1A 巨镜 `DONE`；1B 每枚水晶20 打满（第 20 发）；水晶8 觉醒（两枚打满且光子全部抵达）；1B 北门点亮。共 5 个新 AUTO（连同旧路线，全流程 AUTO 数见 smoke 输出）。
- 读档时 `openLocks` 与 `heart.doorLit`/`mirror.doorLit` 由同一份存档保存，保持一致。
- **落盘健壮性（2026-12-26，不改 v10 布局）**：所有存档（含 1A/1B 的 AUTO）经 `SaveSystem::writeBytes` 原子写——点前缀 `.<name>.tmp` + `fsync` → 旧档轮换为 `.<name>.bak` → `rename` → fsync 目录；主档损坏/缺失时读档/摘要自动回退 `.bak`（槽位标 `BACKUP`，读档提示 `LOADED FROM BACKUP`），主/备都坏则明确报错且内存状态不变；`.bak` 为隐藏伴随文件，不进槽位/文件浏览器；`--mknodes` 不留下 `.bak`。`SAVE_FORMAT_VERSION` 仍 **10**。

---

## 6. 界面 / 提示 / 音画语法

- **1A**：靠近巨镜正面（**r96**，提示/世界 cue/触发同一半径）→ `[SHIFT] LOOK INTO THE MIRROR`；`(400,481)` 等 r96 外位置无提示无 cue；演出中无提示、无 Shift 锁定；完成后 r96 内 → `THE MIRROR IS CRACKED`；未完成时北门 → `THE MIRROR HOLDS THE WAY`，撞门飘字 `WAKE THE MIRROR`；完成后北门打开，`THE WAY IS LIT`。
- **1B**：近水晶20 → `[SPACE] SHOOT THE CRYSTAL - n / 20`；已满 → `CRYSTAL 20 IS FULL`；回收中 → `ENERGY RECALLED - SHOOT TO REFILL`；近水晶8 → `FEED BOTH CRYSTALS - THE HEART IS DIM` / `THE HEART FEEDS THE SPAN` / `THE HEART MAKES WAY` / `THE HEART IS AWAKE - THE SPAN IS LIT`；**打未分裂心脏** → 三态 `FEED THE OUTER CRYSTALS` / `THE HEART FEEDS THE SPAN` / `THE HEART IS AWAKE`（无 `THE HEART IS SEALED`）；北门未解锁 → `FEED BOTH CRYSTALS TO WAKE THE SPAN`；心脏已觉醒、72f 门管线充能期间 → `THE SPAN IS WAKING`；撞门飘字 `FEED THE CRYSTALS`（北门附近飘字改在玩家下方 `py+44`，避免 90f 上升压到顶部 HUD；`THE SPAN IS LIT` 在 y=172）；1B 南门在 pair 1 关闭的布景态 → prompt/标签/浮字统一 `THE WAY BACK IS DARK`（真实流程不可达，仅 QA/传送）。
- **输入边沿**：读完档/暂停恢复/进房后按住 E 不会立刻开箱或触发互动（`suppressHeldInput()`；`interactWas` 非存档）；1A 演出中按住 E、解冻后不会产生幻影按键。
- **无障碍（2026-12-26）**：`REDUCE SHAKE` / `REDUCE FLASH`（OPTIONS，默认 OFF）只缩放 1A PUNCH/EYES 的震屏与白闪、1B 觉醒白闪的视觉幅度/alpha；**582f / 72f / 14f 等时长与事件帧、碰撞、掉落、自动存档、过场时间轴全部不变**；默认 OFF 时 QA 222/235 帧与 12-17 基线完全相同，13 张 2F cut_* 帧仅暗角区 ≤1 LSB（P4 vignetteBaked）。
- 颜色：绿/翠（`EMERALD`+高亮）只用于「能量/可充能/已觉醒」；琥珀金仍为互动；青银结构；绯红危险/红眼；紫为镜/回声。1B 深渊恢复旧版虚空外观（深紫/青雾光、星点、悬浮玻璃碎片、抬升边沿、断裂玻璃锯齿），仅优化上下边沿锯齿位置（等距、贴边、避让桥口/矮柱/角框）。
- 能量管线：全部为**自然弯曲的电缆/线缆**（Catmull-Rom 平滑曲线 + 编织/垂坠走线；1A 镜背→北门、1B 水晶20 A/B→水晶8 底座、水晶8→北门），光子/能量前沿沿同一曲线运动；不是笔直硬管。

---

## 7. 文件清单

| 文件 | 内容 |
|---|---|
| `ch3/ch3_mirror.h` | 新增（396 行）：`Ch3Mirror` / `Ch3MirrorSystem`（1A/1B 镜子状态机、序列化、几何常数；`autoSave` 死字段已删） |
| `ch3/ch3_crystal.h` | 新增（495 行）：`Ch3CrystalPuzzle`（水晶20 / 光子 / 水晶8 / Bezier 旋转 / 分裂聚合 / 管线） |
| `ch3/ch3_scenes_1a1b.h` | 新增（2,602 行；16:27 冻结 + 2026-12-26 01:00 cue 修正 → **134,942 字节，sha256 `79d5d465…ddd0a9`**；12-17 冻结值 134,977 / `a6ec11fb…6d171`）：1A/1B 专用绘制（镜、倒影、裂纹、Catmull-Rom 自然弯曲电缆、水晶多面体、旧版虚空+优化锯齿、墙镜倒影、提示 cue、1A 开场） |
| `ch3/ch3_art.h` | 接入 1A/1B 新场景；1A 开场改为巨镜空厅（去残骸）；跳过 1A/1B 旧 cue/主题 |
| `ch3/ch3_types.h` | 前向声明 + `Ch3View::mirrors/crystals`；新 `PROP_MIRROR_EVENT/CRYSTAL20/CRYSTAL8`；pair 1/2 注释 |
| `ch3/ch3_rooms.h` | 1A/1B 新布局（1A 只留镜座/巨镜/北门；1B 留桥/坑/墙镜/矮柱/水晶20/水晶8） |
| `ch3/ch3_glass_palace.h` / `_explore.inc` | 状态成员、reset/visit、buildView 提示（`mirrorPromptVisible` r96）、`suppressHeldInput`、canStand 动态碰撞、enterRoom/qaTeleport、updateExplore、子弹命中、三态飘字、音效/自动存档/开门（1,870 + 1,056 行） |
| `audio.h` | 15 个新 Ch3 SFX（见 §4） |
| `save_system.h` | v10 / 10302 |
| `game.h` | 版本文字 `Ver 1.3.2`；node 35 校验新默认状态 |
| `tests/ch3_smoke.cpp` | 1A/1B 新测试 + 旧测试迁移（Popo 战斗测试移到 1L/1E 等）：**T13 1A（102 检查）/ T14 1B（219 检查）；总 6076 通过 / 0 失败；全流程 13,553 帧 / 17 AUTO**（12-26 新增提示半径/边沿/三态文案断言 +40；12-17 为 6036 / T13 81 / T14 211） |
| `tests/ch3_lock_graph.cpp` | **新增（2026-12-26）**：独立无头门锁图/软锁门禁 `1,295` 检查（静态 734 + 几何 550 + 状态 11）；39,600 态 / 91 目标 / 0 死端 / 最短 25；9/9 变异自检；`WARN` 2D 无炮 299（可逆、非软锁）；exit 0 |
| `tests/ch3_qa.cpp` + `art/readme/v1.3.2_ch3/` | 新 1A/1B QA：**235 张 / 513 检查 / 0 失败**（1A 13 + 1B 19 + 其他 36/boss 9/cutscene 18/lock 9/ui 19/affordance 100/map 12）；2026-12-26 复跑：222/235 帧与 12-17 完全相同，13 张 2F cut_* 帧仅暗角区 ≤1 LSB；22 项 perf（12-26 重测）；旧 `v1.3.1_ch3/` 保留为历史基线 |

---

## 8. 已知边界 / 取舍

1. **开场 12 页旁白未改**（`game.h::startChapterNarration case 2`，文档写明不得改；含 `Bryssa wakes in the wreck of her trainer`）。1A 场景与开场 `drawIntro` 已删除残骸，旁白「wreck」保留为文字追溯；若未来要改旁白，需同步 `CH3_OPENING_NARRATION_DRAFT.md`、selftest、语音清单与哈希。
2. **水晶8 进度按「光子抵达」计**：打满 20 发后还要等最后一颗光子 14f（≈0.23s）才到 50%；同样第二枚打满后 ~14f 才 100% 并触发觉醒。这样才符合「能量像光子一样在管线中移动 / 每接收一颗能量，水晶8 逐渐变亮」。
3. **停火宽限 42f**：连续射击间隔 12f，错过 3 发左右才判定停火；改打另一枚则立即回收（不等宽限）。
4. **水晶20 完全防衰减**：`FULL` 后无论玩家做什么都不掉进度；只有未满（`CHARGING/DRAIN`）会被回收。
5. **1B 虚空恢复旧版外观**：按用户后续反馈，1B 两侧重新使用 v1.3.1 的深紫/青虚空（星点、雾光、漂浮碎镜片、抬升边沿/内壁、断裂玻璃锯齿），只优化锯齿排布：顶/底每坑 11 枚，安全段 72..334 / 470..728，间距约 22–24px，桥口 336..468 与矮柱 348/452、角框 56/744 处无锯齿；不再使用 16:16–16:23 的黑+羽化中间方案。桥面/墙镜/水晶/缆线仍为新版。
6. **能量管线视觉**：全部能量管线（1A 镜背→北门、1B 水晶20 A/B→水晶8 底座、水晶8→北门）为自然弯曲的电缆（Catmull-Rom 平滑 + 编织/垂坠/夹具），光子与能量前沿沿同一曲线运动；不再使用直线硬管。
7. **1A 完成后倒影不恢复彩色**：镜面留辐射裂纹 + 30% 淡影；若后续剧情需要镜中倒影回来，可在 `MIRROR_DONE` 分支调 `reflect` 或加新状态。
8. **演出中点 TAB 无效**（避免地图冻结停表）；ESC 暂停/读档仍可存档，中途读档会从当前状态继续。
9. **QA/性能**：1A 旧版已是 10.76ms（预算 12ms）；新镜面/水晶按基础图元绘制，未用全屏模糊/逐像素；性能以实测 `tests/ch3_qa --bench` 为准。

---

## 9. 最终验证快照（2026-12-26 健壮性轮终验 — Cold Glass 美术轮之前；2026-12-17 16:27 冻结树为历史）

> 下表为 Cold Glass 美术轮之前的 2026-12-26 健壮性轮快照；最终美术轮之后的数据见 §9.1（设计与数值未变）。

| 项 | 结果 |
|---|---|
| `make -B` | exit 0，**0 warnings**；`-Wall -Wextra` 10（与 12-17 同拆分） |
| `./shooter --selftest` | **PASS 94 项 / 0 失败**（70 原 + 16 存档健壮性 + 6 BGM 连续性 + limiter + 1 无障碍往返；12-17 为 71） |
| `tests/ch3_smoke.cpp` | **6076 通过 / 0 失败**，exit 0；全流程 13,553 帧（预算 43,200）/ **17 AUTO**；T13 1A 102 检查、T14 1B 219 检查、T10 +11（12-17：6036 / 81 / 211） |
| `tests/ch3_lock_graph.cpp` | **1,295 检查 / 0 错误**，exit 0（静态 734 + 几何 550 + 状态 11）；39,600 态 / 91 目标 / 0 死端 / 最短 25；9/9 变异；WARN 2D 无炮 299（非软锁）；~0.2 s |
| `tests/ch4_smoke.cpp` | **PASS**（15 项，含 flashTimer 环破 20/井壳 40 真实事件与绘制验证；12-17 为 9） |
| `tests/save_system_test.cpp` / `tests/audio_sfx_variation.cpp` | **122/0 PASS** / **69/0 PASS** |
| `tests/ch3_qa.cpp --all` | **235 张 / 513 检查 / 0 失败**，exit 0；2026-12-26 复跑：222/235 帧与 12-17 完全相同，13 张 2F cut_* 帧仅暗角区 ≤1 LSB；contact sheets 8 + all-rooms + before/after（11 对）；`art/readme/v1.3.2_ch3/` |
| 性能（2026-12-26 主表：空载 `-O1` ×3，QA 官方编译命令，SDL 软件 800×600，22 项，load 3.3–4.4） | **1A 6.62–7.64 ms**；**1B 8.66–10.42 ms**；其他房 6.06–10.34；`map_overlay_2B` 10.43–11.39 PASS；**`2F_cutscene_500` 10.95–11.92 ms（mean 11.31；p95 11.12–12.66；3/3 avg <12 PASS；12-17 为 14.98 SLOW）**；22/22 avg 6.06–11.92 <12 ms；同机配对 `-O1` 14.12/17.25→10.99/11.17；默认 flags 基线 14.50–14.66；默认 `-O0` 终验受并发负载 2F 11.59–12.53 不列主表 |
| `./shooter --mknodes` | **35/35 ok**（v10；reload 35 ok；n35 100%）；不覆盖 `auto.sav`/`slot1.sav`；不留下 `.bak` |
| Word 流程文档 | 重建完成（2026-12-26）：页/图/表/字见 README / `art/readme/ch3_walkthrough/README.txt`；图源 `v1.3.2_ch3/shots` |
| 美术 | `ch3/ch3_scenes_1a1b.h` 2,602 行，**134,942 字节，sha256 `79d5d465…ddd0a9`**（12-17 16:27 冻结 + 12-26 01:00 1A cue r96 修正）；`ch3_art.h` 7,864 行 sha `adc36053…830e` 未变；`ch3_paint.h` 未动；12-17 verifier 独立视觉审计 **PASS**（2026-12-26 仅 2 行 cue 判定改动，QA 222/235 帧完全相同 + 13 张 2F cut_* 帧仅暗角区 ≤1 LSB） |
| 历史（12-17 16:27 冻结树） | smoke 6036/0（T13 81 / T14 211）、selftest 71/0、QA 235/513、perf 1A 7.68–8.03 / 1B 9.83–11.26 / `2F_cutscene_500` 14.98 SLOW、DOCX 51 页 / 36 图 / 8 表 / 25,556 字 |

### 9.1 最终美术轮「冷玻璃 · 静信号」（2026-12-26，v1.3.2 发布）

- **只改美术/UI，设计与数值不变**：1A 巨镜 582f 状态机、1B 双水晶 20 发 / 光子 14f / 停火 42f / 回收 24f / 慢转·快转·分裂聚合 / 72f 管线、碰撞、存档 v10、提示文案与时间轴全部未动。1A/1B 新绘制在 `ch3_scenes_1a1b.h`（2,733 行 / 145,921 字节 / sha256 `493e0857f05e2bf1…`）；共用调色在 `ch3_paint.h`（2,484 行），探索绘制在 `ch3_art.h`（7,835 行）。语义色：琥珀 = 可互动/焦点，钢银青 = 结构，薄荷 = 能量/已解，绯红 = 危险，紫 = 镜/回声；1A 巨镜仍是唯一暖焦点，1B 虚空仍为深靛紫（冷化）。
- **验证**：`ch3_qa --all` 在最终美术上重拍 **235 张 / 513 检查 / 0 失败** → `art/readme/v1.3.2_ch3/`（1A 13 + 1B 19 帧已换新美术）；新 UI/Ch4 截图集 → `art/readme/v1.3.2_ui/`；独立美术复审 PASS（A–H，无 P0）；性能 22 项 avg **4.41–9.81 ms** / p95 **4.64–10.09 ms**（`2F_cutscene_500` 9.53/9.56/9.81；1A 5.68–5.79；1B heart 8.26–8.61）；门禁 94/0、6076/0、1,295/0、15/0、122/0、69/0、78/0。
- **详见**：`docs/CH3_ART_UPGRADE.md` §12；README What's New；`DEVELOPMENT_LOG.md` 2026-12-26 补充 2。
