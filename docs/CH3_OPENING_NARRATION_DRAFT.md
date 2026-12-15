# 第三章开场旁白（已采纳）：从第二章结尾（纯画面）到第三章起点

> **v1.3.0/1.3.1 更新（2026-12-15，Ch3 重制后）**：本文件 §1 的**开场 12 页旁白仍然逐字有效、未被修改**（Ch3 Eastern Palace 重制后复核：规范化 sha256 `d5e23242cd14c64d1c831d4cc8f0ee57000a2c7565138fa39c1fccb27b4d5d69`）。§4 记录的 **Ch3 结尾 vs Ch4 开场既有矛盾现已解决**：Ch3 重制把 `game.h::startCh3Epilogue()` 改写为 5 页（镜面碎裂 / 白线伸出的手 / Martha "I've got you. Hold on." / Bryssa 伸手·镜面合拢 / `The signal had led Martha to her. / It was not enough.`）——Ch3 只给"镜内视角"（手/声相接、镜面合拢），Ch4 开场 "The comms array came home. / Bryssa did not." 仍然成立（外部救援在 Ch4），旧 4 页收束旁白（"Bryssa was pulled out of the maze... led them home"）成为历史文本；§4.3 的最低副作用建议已被这次 5 页改写取代。详见 `docs/CH3_EASTERN_PALACE_REFERENCE.md` §9 D31 与 `docs/CH3_EASTERN_PALACE_REMAKE.md` §2.3。
>
> **状态**：**已采纳并落地（v1.2.31.2，2026-12-15）**。最终 12 页已写入 `v2.0.0/multiple code files/game.h::startChapterNarration()` 的 `case 2`（当前 `game.h:5950–5965`），与下文 §1 **逐字一致**。
> **原 Ch2 5 页结局旁白**（`startCh2Epilogue()`）已删除，内容并入本章开头；**Ch3 旧 5 页开场**已被下面 12 页替换。
> **P07 最终改动（lead）**：原草案第 2 行 `Where it had been, the array` → 最终 `When it was gone, the array`（`game.h:5959`）；`The well closed.` 与 `was still there. Intact.` 不变。语义从"在井原来的位置"改为"井消失之后"，与纯画面过场"黑洞内爆消失、阵列仍留在原地"更贴合。
> **写范围**：本文件（草案 + 采纳记录）与 `tools/voice_pipeline.py` 的 ZH 映射/提取修复；源码由 lead 整合。连续性风险与最小副作用建议**仅记录、未实施**（§4.3）。
> **对齐依据**：lead 2026-12-15 对齐消息（银铃保留为纯画面/声音；新过场结尾为黑洞坍缩→阵列回收→独自飞出→淡出→MISSION COMPLETE；Ch3 开场明确写结果但避免照抄 Ch4 句式；标题页最前；11–13 页、8–11 页更好；画面节拍 ①–⑧）。
> **已读来源**：`game.h`（`startChapterNarration` case 0/1/2/3、`startCh3Epilogue`、`startCh4Epilogue`、`updateCh2Boss`）、`narration.h`（36 字符/行自动折行）、`ch2/ch2_ending.h`（v1.2.31.2 纯画面时间轴/事件）、`ch3/ch3_glass_palace.h`（INTRO/ENDING）、`ch4/ch4_nest.h`（开场/救援）、`story/故事小说扩写/03_剧情脚本_井中之声.md`（2-16–2-20、3-01、4-01–4-07、4-15–4-16）、`story/故事小说扩写/01_设定与人物补充.md`、`docs/CH2_CUTSCENE_SCRIPT_DRAFT.md`（已标 SUPERSEDED）、`docs/CH2_ENDING_CUTSCENE.md`、`docs/CH3_CH4_ROUGH_PLAN.md`、`tools/voice_pipeline.py`、`voice/voice_manifest.txt`（182 条，仅 ch1/ch2）。

---

## 0. 结论摘要

- **最终采用 12 页**：标题页（1）→ Ch2 结尾回顾 + 结果（7 页：P2–P8）→ Ch3 起点（4 页：P9–P12）。共 **39 行、1030 字符**（不含换行；含 `\n` 为 1057）；**每行 ≤ 36 字符**；按 `narration.h::queue()` 的 36 字符折行算法模拟，**0 处自动折行**（手动 `\n` 与渲染结果完全一致）。
- **旧 Ch2 5 页结局旁白全部"搬"进 Ch3 开场**：第 2–5 页原句保留（位置重排/合并）；第 1 页拆开重排（`The lab went quiet.` 前移到胜利错觉、`The well closed.` 后置到坍缩、`The trainer was gone.` 改写成"引擎熄火→被吞→残骸中醒来"三拍），并补上旧旁白没有的新画面节拍：**胜利错觉 → 寂静 → 异常渐起 → 黑洞 → 双机外逃（拖缆断裂/折返伸手）→ Bryssa 被吞 → 银铃一路没响 → 阵列与结果**。
- **旧 Ch3 5 页起点全部保留**：标题、`Unknown time. Unknown place.`、醒来/黑玻璃/无门宫殿、能量被碎片抽走、找碎片找出口；仅把原第 3 页第一行（41 字符，会被自动折成 `...of her` / `trainer.`）手动重排成 3 行（≤36）。
- **Ch3 结局 vs Ch4 开场的矛盾是既有问题**，只改 Ch3 开头无法根治；本方案通过措辞保证**不新增矛盾**：写 `She came back alone.`（不照抄 Ch4 的 `came home / did not`）、写 `swallowed her` + `wakes in the wreck of her trainer`（活着、在井/宫殿里，不说死）、不提 `three days` / `signal` / `Nest`，并保留 `Unknown time. Unknown place.` 支持"井内/内外并行"读法。最小副作用的一行微调建议**未实施**（详见 §4.3）。
- **语音现状（2026-12-15）**：仓库本地 `v2.0.0/multiple code files/voice/` 已有 ch1/ch2 的 182 个 WAV（34MB），**没有 ch3/ 目录**；本 12 页尚无 WAV，运行时 `voice_manifest.txt` 查不到 CRC32 → 静默回退（旁白保留 `sndTeletype` 合成电报音，不报错）。`tools/voice_pipeline.py` 已补 12 页的 `ZH` 映射并移除已删除的 `startCh2Epilogue` 死块；提取时它们随 `case 2` 归入 chapter 3（`ch3/nar_01..12.wav`）。**未运行 `generate`**（不重生成 WAV）。

---

## 1. 最终采用：`game.h` 当前 `case 2`（与实现逐字一致）

`v2.0.0/multiple code files/game.h:5950–5965`：

```cpp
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
```

### 1.1 校验（逐页）

| 页 | 行数 | 最长行 | 字符数（不含换行） | 自动折行 | 备注 |
|---|---|---|---|---|---|
| P01 `CHAPTER 3 -- THE GLASS PALACE` | 1 | 29 | 29 | 无 | 原有 1 行标题页，保留 |
| P02 胜利错觉 | 5 | 32 | 121 | 无 | 节拍 ① |
| P03 寂静 + 异常 | 5 | 32 | 134 | 无 | 节拍 ②③ |
| P04 黑洞 | 3 | 34 | 97 | 无 | 节拍 ④ |
| P05 外逃 + 引擎熄火 | 3 | 36 | 99 | 无 | 节拍 ⑤⑥（`Martha gave the engines full thrust.` 恰好 36 字符，不触发折行） |
| P06 拖缆→断→折返→闪灯→被吞 | 6 | 34 | 156 | 无 | 节拍 ⑥⑦ |
| P07 坍缩 + 阵列（最终版） | 3 | 27 | 67 | 无 | 节拍 ⑧；第 2 行为 lead 最终改写的 `When it was gone, the array` |
| P08 返航 + 银铃 + 结论 | 6 | 31 | 141 | 无 | 结果 + 银铃收束 |
| P09 `Unknown time. Unknown place.` | 1 | 28 | 28 | 无 | 原有 1 行页，保留 |
| P10 醒来 / 黑玻璃 / 无门宫殿 | 3 | 36 | 76 | 无 | 旧页重排（原 41 字符会被自动折行） |
| P11 能量被碎片抽走 | 2 | 28 | 48 | 无 | 原样保留 |
| P12 `Find the shards. Find the way out.` | 1 | 34 | 34 | 无 | 原有 1 行页，保留 |
| **合计** | **39** | **36** | **1030** | **0** | 12 页；每页 1–6 行（3 个 1 行页均为原有 1 行页/标题页） |

> 校验方式：按 `narration.h` 的 `queue()` 规则（`maxChars = 36`，仅 `> 36` 才在空格处断行）跑一遍模拟，12 页手动分行与自动折行输出逐行一致。`Martha gave the engines full thrust.`（36）与 `Black glass. A palace with no doors.`（36）都恰好 36 字符，因规则是 `> 36` 才折行，故不会自动折行。新句未使用双引号，无需 `\"` 转义；仅 P05 含撇号 `Bryssa's`，C++ 字符串内安全。字符数不含手动换行（含 `\n` 共 1057）。

---

## 2. 每页中文含义与作用

| 页 | 英文 | 中文 | 作用 / 写法理由 |
|---|---|---|---|
| P01 | `CHAPTER 3 -- THE GLASS PALACE` | 第三章——玻璃宫 | 标题页保留在最前（沿用 Ch3/Ch4 现有结构；Ch3 模块 INTRO 也会画标题 `ch3_glass_palace.h:1880`）。`voice_pipeline.py` 的 `ZH` 已补"第三章——玻璃宫"。 |
| P02 | `Aggregatrix fell.`<br>`The lab went quiet.`<br>`The comms array stood untouched.`<br>`Its lights were green.`<br>`Two ships blinked their lights.` | 聚合母体倒下了。<br>实验室安静下来。<br>通讯阵列完好无损。<br>指示灯是绿的。<br>两架飞机闪了闪灯。 | **胜利错觉（节拍①）**。全用看得见的事实写"以为任务完成"：Boss 倒下、安静、阵列绿灯、两机闪灯示意；不写"他们以为"——把判断留给 P03 第一行 `looked done` 点破。`Aggregatrix` 是 Boss 血条上显示的名字（`ch2/ch2_boss.h` 的 `AGGREGATRIX`），玩家认识。`The lab went quiet.` 沿用旧 Ch2 旁白第 1 页原句，前移到"胜后寂静"。 |
| P03 | `The mission looked done.`<br>`For a moment, nothing moved.`<br>`Then the green lights flickered.`<br>`Dust lifted off the floor.`<br>`The light began to bend.` | 任务看上去已经完成。<br>有那么一会儿，什么动静都没有。<br>然后绿色指示灯开始闪烁。<br>灰尘从地面浮起。<br>光线开始弯折。 | **误判 + 寂静 + 异常初起（节拍②③）**。`looked done` 是假胜利的关键词；`nothing moved` 是"寂静了一会儿"；随后三拍全部落在可见物上：绿灯闪（接 P02 的绿灯）、灰尘浮起、引力透镜弯光。异常是"慢慢出现"的，动词用 `flickered / lifted / began to bend`。 |
| P04 | `The dead core folded in on itself.`<br>`A black hole opened at its center.`<br>`Small. Then it began to pull.` | 死去的核心向内折叠。<br>一个黑洞在它中心张开。<br>很小。然后它开始拉扯。 | **黑洞（节拍④）**。`folded in on itself` 是旧过场台词 `It's folding into itself.` 的幽灵；`Small.` 接住旧台词 `How micro?` 的寒意；`Then it began to pull.` 完成从"异常"到"黑洞"的升级。三行里两次短句，节奏收紧。 |
| P05 | `Two ships turned for the exit.`<br>`Martha gave the engines full thrust.`<br>`Bryssa's engine coughed and died.` | 两架飞机掉头冲向出口。<br>玛莎把引擎推到全推力。<br>布丽莎的引擎咳了两声，熄火了。 | **外逃 + 引擎熄火（节拍⑤⑥前段）**。`Two ships` 回扣 P02 `Two ships blinked their lights.`；`engines`（复数，NightElf 的发动机）与 `engine`（单数，旧教练机）形成对照；`coughed and died` 取自剧本 2-16"发动机咳嗽、熄火"。 |
| P06 | `Martha threw her a tow line.`<br>`It caught. It held.`<br>`Then it snapped.`<br>`Martha reached back for her.`<br>`The trainer blinked its lights.`<br>`Then the black hole swallowed her.` | 玛莎朝她抛出一根拖缆。<br>钩住了。绷住了。<br>然后缆绳断了。<br>玛莎回身伸手去够她。<br>教练机闪了闪灯。<br>然后黑洞把她吞了进去。 | **拖拽失败 + 折返 + 被吞（节拍⑥后段⑦）**。六行连续动作，尽量不写情绪词：`It caught. It held. / Then it snapped.` 用短句写"短暂拉回一点又断"；`reached back for her` 兼有"向回伸手"和"再次伸手"双重含义；`The trainer blinked its lights.` 回扣 P02 的闪灯——第一次是"没事"，第二次是"走吧"；`swallowed her` 取"吞没/吸入"而非"死亡"，与第三章"在残骸中醒来"及设定"井不是门，井是胃"一致。 |
| P07 | `The well closed.`<br>`When it was gone, the array`<br>`was still there. Intact.` | 井闭合了。<br>当它消失之后，阵列<br>还在那里。完好无损。 | **坍缩 + 阵列留存（节拍⑧）**。`The well closed.` 与 `was still there. Intact.` 是旧 Ch2 旁白第 1、2 页原句；中间过渡行原草案为 `Where it had been, the array`，**lead 最终改为 `When it was gone, the array`**（少 1 字符，更强调"井消失之后"的时间顺序，呼应画面上黑洞内爆后阵列才重新浮现）；`Intact.` 是旧 5 页里最重的一刀，保留独立短句；`well` 与 `Moonwell`、Ch4 台词 `It's turning the well into a weapon!`（`ch4_nest.h:1195`）同词（歧义备选见 §5.3）。 |
| P08 | `Martha brought it home.`<br>`She came back alone.`<br>`The silver bell under her seat`<br>`stayed silent all the way back.`<br>`Moonwell mission: complete.`<br>`At a cost.` | 玛莎把它带回了家。<br>她一个人回来的。<br>座位下面那枚银色小铃，<br>一路上一声没响。<br>月井任务：完成。<br>代价已付。 | **返航 + 银铃 + 结论（结果）**。旧 Ch2 旁白第 3、4、5 页原句合并成一页：`brought it home / came back alone` 交代"阵列带回、Martha 独自回来、Bryssa 没出来"；`The silver bell under her seat / stayed silent all the way back.` 是 recap 的收束拍——过场里银铃只在被吞瞬间响一次（T_SINK 2980 帧），返航不再响；`Moonwell mission: complete. / At a cost.` 作为回顾的幕落句。**与 Ch4 开场同义不同句式**（Ch4 是 `The comms array came home. / Bryssa did not.`），不逐字照抄。 |
| P09 | `Unknown time. Unknown place.` | 未知的时间。未知的地点。 | 原有 Ch3 第 2 页原样保留。从"外部结果"硬切到 Bryssa 的未知视角；也支持"井内时间与外界不同"的读法（故事设定：Ch3 井内约 40 日 / Ch4 第 6–10 日）。 |
| P10 | `Bryssa wakes in the wreck`<br>`of her trainer.`<br>`Black glass. A palace with no doors.` | 布丽莎在教练机残骸中醒来。<br>黑玻璃。一座没有门的宫殿。 | 原有 Ch3 第 3 页内容保留、手动重排（旧首行 41 字符会被自动折成 `Bryssa wakes in the wreck of her` / `trainer.`，现改为 3 行自然断句）。`wreck of her trainer` 直接回扣 P06 被吞的教练机：她活着，在井/宫殿里。 |
| P11 | `Her energy is being drained,`<br>`one shard at a time.` | 她的能量正在被抽走，<br>一次一枚碎片。 | 原有 Ch3 第 4 页原样保留；"碎片"是本章玩法目标，为 P12 铺路。 |
| P12 | `Find the shards. Find the way out.` | 找到碎片。找到出口。 | 原有 Ch3 第 5 页原样保留；祈使句收束，与 Ch4 `Find her. Bring her home.` 同构，也呼应 P05 `turned for the exit`。 |

---

## 3. 与 Ch2 结尾画面对应关系

### 3.1 逐拍对应（lead 对齐的节拍 ①–⑧ + 银铃）

> 现行过场为纯画面自动播放（4680 帧 = 78.0s）；时间点见 `docs/CH2_ENDING_CUTSCENE.md`。下表"画面/声音"列与现行实现对齐（`T_RELIEF 150 / T_SILENCE 450 / T_ANOMALY 690 / T_HOLE 1160 / T_ESCAPE 1620 / T_TETHER 1870 / T_SNAP 2150 / T_LOSS 2460 / T_SINK 2980 / T_COLLAPSE 3300 / T_IMPLODE 3540 / T_RETRIEVE 3840 / T_ATTACH 4020 / T_FADE 4440 / T_DONE 4680`）。

| Ch2 新过场节拍 | 画面 / 声音（现行实现） | 对应旁白页 | 说明 |
|---|---|---|---|
| ① 胜利错觉 | Boss 被击破 → 余波退去，实验室安静、阵列完好亮绿灯、两机编队闪灯示意、教练机摇翼，都以为任务完成 | **P02** 全页 + **P03** 首行 `The mission looked done.` | 阵列绿灯、闪灯、安静三件事都写进了 P02；`looked done` 放在下一句点破"以为"。 |
| ② 寂静片刻 | 两机悬停/安静，BGM 退去，没有动作 | **P03** `For a moment, nothing moved.` | 刻意放在误判之后、异常之前；旁白停顿由玩家 ENTER 节奏放大。 |
| ③ 异常渐起 | 绿灯闪烁、碎片/灰尘浮起、灯光失稳、引力透镜扭曲 | **P03** 后三行：`Then the green lights flickered.` / `Dust lifted off the floor.` / `The light began to bend.` | 三拍全部对应可见现象；`green lights` 回扣 P02 的绿灯。 |
| ④ 黑洞出现 | 核心处出现黑洞、吸积盘/光子环/透镜弧、开始拉扯 | **P04** 全页 | `The dead core folded in on itself.` → `A black hole opened at its center.` → `Small. Then it began to pull.` |
| ⑤ 两机掉头全推力外逃 | 两机掉头、NightElf 全推力 | **P05** `Two ships turned for the exit.` / `Martha gave the engines full thrust.` | 与 ⑥ 的引擎熄火同页，形成"刚逃就断"。 |
| ⑥ 引擎熄火 + 放缆拖拽 + 崩断 + 教练机被拖回 | 教练机引擎熄火（1700）；长机放缆拖拽（T_TETHER 1870）、短暂拉回一点；缆索崩断（T_SNAP 2150）、教练机被拖回 | **P05** `Bryssa's engine coughed and died.` + **P06** `Martha threw her a tow line.` / `It caught. It held.` / `Then it snapped.` | 拖拽的"短暂拉回"由 `It caught. It held.` 暗示；`Then it snapped.` 断缆后直接接折返。 |
| ⑦ 折返伸手 + 闪灯示意 + 被吸入视界 | 长机折返伸手去够（T_TURN_BACK 2180 起）；教练机闪灯示意（2332–2388 告别闪灯）；随后被吸入视界（T_SINK 2980） | **P06** `Martha reached back for her.` / `The trainer blinked its lights.` / `Then the black hole swallowed her.` | `blinked its lights` 与 P02 的 `Two ships blinked their lights.` 形成"两次闪灯"的回环；`swallowed her` 对应"被吸进去"。 |
| ⑧ 坍缩 + 回收阵列 + 独自飞出废墟 | 黑洞坍缩（T_COLLAPSE 3300）→ 内爆消失（T_IMPLODE 3540）；阵列仍完好留在原地；NightElf 独自磁锁回收（T_RETRIEVE 3840 / T_ATTACH 4020）、独自飞出废墟（T_TURN_LEAVE 4100）、淡出（T_FADE 4440） | **P07** 全页 + **P08** 前两行 | 回收动作（磁锁/飞向机腹/飞出废墟）交给画面；旁白只写"井闭合、阵列还在、完好"的结果，以及 `Martha brought it home. / She came back alone.` 的后续（过场不画返航/降落，由旁白补完）。 |
| 银铃 | 假胜利时银铃第一次轻响并闪一下银光（T_RELIEF+92 = 242 帧）；被吞瞬间（T_SINK 2980）再响一次 + 座舱银光；返航不再响 | **P08** `The silver bell under her seat / stayed silent all the way back.` | 旁白不重复"响一次"（画面/声音已经演过），只收"返航一路没响"的余味；`rang once` 可选插入见 §5.3。 |
| 结果 | 阵列带回；Martha 独自回来；Bryssa 没出来 | **P07 + P08 + P09** | `Intact.` → `brought it home` → `came back alone` → `Moonwell mission: complete. / At a cost.` |
| Ch3 起点 | 标题；Bryssa 在残骸中醒来；黑玻璃、无门宫殿；能量被碎片抽走；找碎片、找出口 | **P01 + P09–P12** | 原有 5 页全部保留（P10 重排）。 |

**旁白刻意不逐拍复述的画面**：磁锁接合、阵列飞向机腹、NightElf 飞出废墟、断缆后教练机被慢慢拖回的具体位移、银铃闪光/铃响本身、红灯/火焰/破口等环境细节。这些让纯画面过场自己讲；Ch3 开场只负责"发生了什么 + 结果是什么"，避免把纯画面叙事又讲成流水账。

### 3.2 旧 Ch2 5 页结局旁白的去向（原 `startCh2Epilogue()`，已删除）

| 旧 Ch2 收束旁白（原句） | 新位置 | 处理 |
|---|---|---|
| `The well closed.` | **P07** 第 1 行 | 原句；移到"黑洞吞人之后、坍缩时"。 |
| `The lab went quiet.` | **P02** 第 2 行 | 原句；前移到"胜后寂静"。 |
| `The trainer was gone.` | **P05** `Bryssa's engine coughed and died.` + **P06** `Then the black hole swallowed her.` + **P10** `wreck of her trainer` | 拆成"熄火→被吞→残骸中醒来"三拍：新过场已经演出吞入，再说 `gone` 会重复且读作"被毁"（旧草案 R3 也指出 `gone` 会与 Ch3 残骸打架）。 |
| `Where the well had been, the array`<br>`was still there. Intact.` | **P07** 第 2–3 行 | `was still there. Intact.` 原句保留；过渡行由 lead 改为 `When it was gone, the array`（原草案 `Where it had been, the array`）。 |
| `Martha brought it home.`<br>`She came back alone.` | **P08** 第 1–2 行 | 原句；作为结果由 Ch3 开头补完（过场只到飞出废墟）。 |
| `The silver bell under her seat`<br>`stayed silent all the way back.` | **P08** 第 3–4 行 | 原句；作为回顾的收束拍。 |
| `Moonwell mission: complete.`<br>`At a cost.` | **P08** 第 5–6 行 | 原句；若想单独成页见 §5.1（13 页版）。 |

### 3.3 旧 Ch3 5 页开场的去向（旧 `game.h:5950–5956`）

| 旧 Ch3 开场（原句） | 新位置 | 处理 |
|---|---|---|
| `CHAPTER 3 -- THE GLASS PALACE` | **P01** | 原样保留，仍在最前。 |
| `Unknown time. Unknown place.` | **P09** | 原样保留。 |
| `Bryssa wakes in the wreck of her trainer.`<br>`Black glass. A palace with no doors.` | **P10** | 内容保留；手动拆成 `Bryssa wakes in the wreck` / `of her trainer.` / `Black glass. A palace with no doors.`（原首行 41 字符会被自动折成 `...of her` / `trainer.`）。 |
| `Her energy is being drained,`<br>`one shard at a time.` | **P11** | 原样保留。 |
| `Find the shards. Find the way out.` | **P12** | 原样保留。 |

> 结论：旧 Ch2 5 页的每一句都有明确去向；旧 Ch3 5 页每一句都保留；没有丢句。

---

## 4. 连续性风险与建议（Ch3 结局 / Ch4 开场）

> **v1.3.0/1.3.1 结论：已解决（RESOLVED）**。以下 §4.1–§4.3 为 v1.2.31.2 写作时的历史分析，保留作决策记录。Ch3 Eastern Palace 重制后，`game.h::startCh3Epilogue()` 已改为 **5 页**：`The glass palace came apart / in a storm of mirrors.` → `At the center of the white line, / a hand reached through.` → `Martha's voice: "I've got you. Hold on."` → `Bryssa reached for the hand. / The mirror closed around her.` → `The signal had led Martha to her. / It was not enough.`。Ch3 的 19s 过场只呈现"镜中伸出的手 + 声音 + 镜面合拢"（镜内视角），不再写"被拉出迷宫/回家"；Ch4 开场 `The comms array came home. / Bryssa did not.` 与 4-15 外部救援仍然衔接（与 `story/剧情脚本` 的并行说明一致：Ch3 停在手/声音、Ch4 完成外部一击）。§4.3 的"最小副作用一行微调"**未采用、已被 5 页改写取代**；旧 4 页文本仅存档于 `DEVELOPMENT_LOG.md` 历史条目。

### 4.1 既有矛盾：Ch3 结尾说"救出并回家"，Ch4 开场说"没回来、要去找"

**三方原文（当前代码，未改）**

- **Ch3 结局对话**（`ch3/ch3_glass_palace.h:1159–1161`）：
  Martha `"Bryssa! Can you see me?"` → Bryssa `"Martha."` → Martha `"Bryssa! Take my hand!"`
- **Ch3 收束旁白**（`game.h:4764–4767`，`startCh3Epilogue`）：
  `The glass palace came apart in a storm of mirrors.`
  `At the center of the white line, a hand reached through.`
  `Martha's voice: "I've got you. Hold on."`
  `Bryssa was pulled out of the maze.` / `The signal had led them home.`
- **Ch4 开场旁白**（`game.h:5966–5972`，`case 3`）：
  `The comms array came home.` / `Bryssa did not.`
  `Three days later, it caught a signal: shockwaves, carrying a trainer's frequency.`
  `A hollow planet. A fortress. The Nest.`
  `Three fighters. One way in.` / `Find her. Bring her home.`
- **Ch4 正文**：`ch4/ch4_nest.h:1272–1294` 才把 Bryssa 救出（Bryssa `"...you came."` / Martha `"I'm not leaving her."`）；Ch4 收束旁白（`game.h:4777–4781`）才是 `The Nest burned behind them.` / `Bryssa was alive. Barely.`

**矛盾点**

1. Ch3 结尾的 `Bryssa was pulled out of the maze.` + `The signal had led them home.` 读作：**已经把她救出并带回家了**。
2. Ch4 开场 `The comms array came home. / Bryssa did not.` + `Three days later...` + `Find her. Bring her home.` 读作：**她没回来，还得进巢去找她**（并真的在 Ch4 才救出）。
3. **时间线**：Ch3 开场是 `Unknown time. Unknown place.`（设定上井内约 40 日），Ch4 是 `Three days later`（外部第 3 天发现信号、第 6–10 日到巢）；故事脚本 `03_剧情脚本_井中之声.md:63` 明确设计：Ch3 3-15/3-16 与 Ch4 4-15 是**同一时刻的内外视角**，且"不要在 Ch3 提前给出完整重逢，否则 Ch4 的高潮会泄气"。

**判断**：这是 rough build 的既有接缝，**只改 Ch3 开头无法根治**。若按故事脚本的"内外并行/闪前"读法（Ch3 结尾的救援＝Ch4 的救援；`led them home` 是最终结果），勉强自洽；但玩家按 Ch3→Ch4 顺序连续游玩时，会明显感到"刚救出来，怎么 Ch4 又说没回来"。**Ch3 结尾与 Ch4 开场的正文本次未改动**（lead 任务边界：只改 Ch3 开头）。

### 4.2 本方案如何"不新增矛盾"

| 设计选择 | 本方案写法 | 避免的问题 |
|---|---|---|
| 不说死 Bryssa 的结局 | P06 `swallowed her`（不是 `killed her` / `lost her forever`）；P10 `wakes in the wreck of her trainer` | 与 Ch3 结局"救出她"、Ch4 结尾"Bryssa was alive. Barely."、Ch3 玩法（她活着爬出残骸）保持兼容。 |
| 不照抄 Ch4 开场句式 | P08 `Martha brought it home. / She came back alone.`（Ch4 是 `The comms array came home. / Bryssa did not.`） | 满足 lead "换一种说法、避免逐字照抄"；把 `came home / did not` 的定调句留给 Ch4 开场，形成回环而非抢话。 |
| 不把 "home" 说成 Bryssa 的归宿 | P08 的 `home` 只修饰 `it`（阵列）；`She came back alone.` 只陈述 Martha 的返航 | 不给 Ch3 结尾 `The signal had led them home.` 再叠一层"Bryssa 已回家"的断言，减少与 Ch4 `Bryssa did not.` 的正面冲突。 |
| 不提前说 Ch4 的信息 | 全文无 `three days` / `signal` / `Nest` / `three fighters`；P12 只写 Ch3 目标 | 不抢 Ch4 开场的揭示与"碎片冲击波＝信号"的因果（Ch3 玩法里拾取碎片放冲击波）；也不与"三天后"冲突。 |
| 保留 `Unknown time. Unknown place.` | P09 原样保留 | 把 Ch3 明确标成"井内/未知时间"，让 P08 的"带回/独自回来"读作**外部最后已知事实**，而不是"Ch3 结束之后"的断言；给"Ch3 与 Ch4 内外并行"留解释空间，也与 Ch2→Ch4 的"三天后"不硬碰。 |
| 保留银铃线索 | P08 原句 `The silver bell under her seat / stayed silent all the way back.` | 纯画面过场里银铃只剩画面/声音（假胜利一响、被吞一响）；ch3 开头用旧旁白原句收"一路没响"，让银铃线索在文字上仍有落点。 |

### 4.3 最小副作用建议（后续可选；**当前均未改动**）

1. **若后续允许改 Ch3 结尾一行（最优）**：`game.h:4767` 的
   `narration.queue("Bryssa was pulled out of the maze.\nThe signal had led them home.");`
   改为
   `narration.queue("Bryssa was pulled out of the maze.\nThe signal had led Martha to her.");`（33 字符/行，满足 36 限制）
   或 `The signal had found her.`（25 字符）。
   - 效果：保留 `pulled out of the maze`（可读作"被拉出镜宫迷宫"，即 Ch3 结尾的救援＝Ch4 的救援），只去掉 `home` 的"已回家"断言。Ch4 的 `The comms array came home. / Bryssa did not.` 就回到"Ch2 结束时她还没回家；三天后出发去找；Ch4 结尾才真正带回家"的读法，与故事脚本 3-15/4-15"内外并行"一致。
   - 不建议改 Ch4 开场：`The comms array came home. / Bryssa did not.` 是 Ch4 的定调句，也与本方案 P08 形成跨章回环；改它伤节奏，且无法消除 `pulled out ... home` 的已完成感。
2. **若完全不允许动 Ch3 结尾**：保持现状，把这条记为 rough-build 已知接缝，留待后续打磨 Ch3/Ch4 时处理。**不要**为了圆它而在 Ch3 开头写"她再也没回来 / 这是永别 / Martha 后来回去找她"：
   - "再也没回来/永别"会与 Ch3 结局及 Ch4 救援直接冲突；
   - "Martha 回去找她"不成立（Ch3 里 Martha 没进镜宫；进巢的是 Ch4 的三人编队）。
3. **本方案已规避的写法**：不在 Ch3 开头出现 `The comms array came home. / Bryssa did not.`（避免与 Ch4 开场重复并提前说死）、不出现 `The signal...`（留给 Ch4）、不出现 `She died`。

### 4.4 其他小风险 / 备注

| 项 | 说明 | 建议 |
|---|---|---|
| `The well closed.` 的铺垫 | 纯画面过场删掉全部台词后，`the well` 在本章第一次出现是 P07（P04/P06 用 `black hole`）。玩家可由 `Moonwell`（P08）+ `When it was gone`（P07）推知 well＝黑洞；Ch4 台词也用 `the well`（`ch4_nest.h:1195`）。 | 保留原句；若试玩反馈不直观，§5.3 有一行替换（`The black hole closed.` / `Then it closed.`）。 |
| 银铃位置 | P08 用旧原句 `under her seat`；过场里银铃是 Martha 座舱的银光 + 一声很轻的铃响（假胜利时第一次轻响，被吞瞬间再响）。旧台词 `And the bell. Under your seat. Keep it safe.` 删除后，`under her seat` 由 P08 自己交代，语义自足。 | 若将来画面把银铃改到别处（如胸前/仪表旁），同步改 P08 的 `under her seat`。 |
| 教练机在引擎熄火后闪灯 | P05 `engine ... died` → P06 `The trainer blinked its lights.`；画面里是 2332–2388 的告别闪灯（约 0.9 秒，最后两下）。可理解为应急灯/电池灯闪一下，与 Ch3 INTRO 的 `Wisp? ...Wisp!` 无回应（`ch3_glass_palace.h:516`）不冲突。 | 若过场画面改成彻底断电不闪灯，把该行改为 `The trainer blinked once.`（25 字符）。 |
| `Wisp` / `21395` | 旧过场台词删除后：Wisp 仍由 Ch2 Boss 战前台词（`game.h:4531`，v1.2.31 新增的僚机对话"Wisp says the old gun still works."）与 Ch3 INTRO（`ch3:516`）承接；21395 仍由 Ch1/Ch2 开场（`game.h:5929/5942/5945`）、Ch2 门禁（`game.h:4142`）与 Ch4:974 承接。 | 逻辑不断；但 `Fly, 21395.` 给 Ch4 `Bryssa calls me 21395. That's not her.` 的情感铺垫会变弱——这是"删全部台词"的整体代价，不是 Ch3 开头能补的；不建议硬把 21395 塞进 Ch3 开头。 |
| Ch3 结尾的"手"与 Ch4 的"三机救援" | Ch3 结尾是"白线里伸出的手"（`ch3:1159–1161` / `game.h:4764–4767`）；Ch4 是"三机打井壳＋磁锁拖教练机"（`ch4_nest.h`）。按故事脚本是同一时刻内外视角。 | 不在 Ch3 开头提前描述救援方式；保持"未知时间/地点"的悬念。 |
| 语音/管线（2026-12-15 核实） | 本地 `v2.0.0/multiple code files/voice/` 有 ch1/ch2 共 182 个 WAV（34MB，`voice/zh/` 与 `voice/en/` 的 `ch1`、`ch2` 子目录）与 `voice_manifest.txt`（182 行，**无 ch3/ch4/ch5 条目**）；**新 Ch3 12 页没有 WAV**，运行期按整页 CRC32 查不到 → 静默回退（旁白保留 `sndTeletype` 合成电报音，不报错、不影响流程）。`tools/voice_pipeline.py`：已删除 `startCh2Epilogue` 死块；12 页的英文→中文已进 `ZH`；`extract_lines()` 按 `case 2` 归入 chapter 3（`ch3/nar_01..12.wav`）；当前实测提取 112 条（45 narration + 67 dialogue），ZH 覆盖 100%。**未运行 `generate`，未改动任何 WAV/manifest**；`tools/voice_script.json` 仍是 2026-12-08 的旧版（待以后 `collect`/`generate` 刷新）。 | 若以后配语音：先 `python3 tools/voice_pipeline.py generate --chapters 3`（需要 edge-tts + ffmpeg 或本地模型），再重新打包 `voice/`；不配语音则无需操作。`voice_pipeline.py` 只提取 `game.h`（Ch3/Ch4 模块内 `queueDialogue` 不在提取范围），属既有边界。 |
| 标题重复 | P01 播完后，Ch3 模块 INTRO 还会在画面上画 `THE GLASS PALACE`（`ch3:1880`）。 | 既有行为，不变；lead 已知悉。 |
| `At a cost.` 的落点 | 12 页版里它跟在 `Moonwell mission: complete.` 之后、同页收尾；若想让它单独停一拍，用 §5.1 的 13 页版。 | 二选一，见 §5。 |

---

## 5. 可选变体与一行替换（**均未采用**，保留作后续调整参考）

### 5.1 13 页版（把结论单独成页；仍在 lead 的 11–13 页范围内）

把 P08 拆成两页，其余不变（总页数 13）：

```cpp
                narration.queue("Martha brought it home.\nShe came back alone.\nThe silver bell under her seat\nstayed silent all the way back.");
                narration.queue("Moonwell mission: complete.\nAt a cost.");
```

（替换最终版里的 P08 单条；两行分别为 27 / 10 字符，满足 36 限制。若希望 `At a cost.` 落得更重，用此版。）

### 5.2 14 页版（加强"寂静"停顿）

在 13 页版基础上，再把 P03 拆成两页（总 14 页）：

```cpp
                narration.queue("For a moment, nothing moved.");
                narration.queue("Then the green lights flickered.\nDust lifted off the floor.\nThe light began to bend.");
```

（玩家会在一页只有一行 `For a moment, nothing moved.` 上停留——用旁白的空白本身演"寂静了一会儿"。代价是超过 lead 的 11–13 页区间；仅在试玩觉得寂静不够时用。）

### 5.3 一行替换（按需；不影响其它页）

| 原句（最终版） | 备选 | 字符数 | 何时用 |
|---|---|---|---|
| `The well closed.` | `The black hole closed.` / `Then it closed.` | 22 / 15 | 试玩觉得删掉台词后 `well` 没铺垫、不够直观时；`Then it closed.` 最省、且承接 P06 的 `black hole`。 |
| `When it was gone, the array` | `Where it had been, the array`（原草案） / `Where the well had been, the array` | 28 / 28 | 想强调"位置"而非"时间"时；当前最终版用 `When it was gone`（27 字符）。 |
| `The comms array stood untouched.` | `The comms array was intact.` | 27 | 觉得 `untouched` 太强（像"没人碰过"）、或想与 P07 的 `Intact.` 用同词形成回环时（注意两页会重复 `intact`）。 |
| `Then the black hole swallowed her.` | `Then the black hole took her.` / `Then the black hole pulled her in.` | 29 / 34 | 想更克制（`took her`）或更贴"吸进去"（`pulled her in`）时。默认 `swallowed her` 最贴合"井是胃/吞没"设定。 |
| `Two ships blinked their lights.` | `Two ships flashed their lights.` | 31 | 觉得 `blinked their lights` 口语感重时。 |
| `Martha gave the engines full thrust.` | `Martha hit full thrust.` / `Martha gave full thrust.` | 23 / 24 | 想更短、更急时；默认版用 `engines` 复数与下句 `engine` 单数对照。 |
| （可选插入）P07 最前加 `The silver bell rang once.` | — | 26 | 若想让旁白也点出"响一次"；默认**不推荐**：过场银光+铃响已演过，旁白只留"一路没响"更克制，也符合 lead"银铃别占太多页"。加后 P07 变 4 行。 |

### 5.4 11 页紧凑版（符合 lead"8–11 页更好"；把 P09 并入 P10）

把最终版的 P09 + P10 合并为一页，其余 11 条不变（总页数 11）：

```cpp
                narration.queue("Unknown time. Unknown place.\nBryssa wakes in the wreck\nof her trainer.\nBlack glass. A palace with no doors.");
```

（4 行，最长 36 字符，安全。代价：`Unknown time. Unknown place.` 不再单独占一页，转场少一拍停顿；优点：总 11 页、更紧凑。lead 最终采用 12 页版，保留 P09 独立成页。）

---

## 6. 核对清单（采纳时逐项确认）

- [x] 标题页在最前：`CHAPTER 3 -- THE GLASS PALACE`（P01）；Ch3 模块 INTRO 标题不受影响。
- [x] 顺序：Ch2 结果回顾（P02–P08）→ `Unknown time. Unknown place.`（P09）→ 醒来/黑玻璃/无门宫殿（P10）→ 能量被抽（P11）→ 找碎片找出口（P12）。
- [x] 覆盖新 Ch2 结尾节拍：胜利错觉、寂静、异常、黑洞、双机外逃、Bryssa 被吞、Martha 独自/阵列结果。
- [x] 旧 Ch2 5 页结局旁白全部迁移（去向见 §3.2）；旧 Ch3 5 页起点全部保留（去向见 §3.3）。
- [x] 每行 ≤36 字符、手动 `\n` 分行、模拟折行 0 处自动折行；每页 1–6 行（3 个 1 行页为原有 1 行页/标题页）。
- [x] 不照抄 Ch4 开场 `The comms array came home. / Bryssa did not.`；不提前提 `three days` / `signal` / `Nest`。
- [x] Ch3 结局 ↔ Ch4 开场的既有矛盾已单列（§4.1），最小副作用建议（§4.3）标注为后续可选、**本次未改**。
- [x] 银铃：过场保留"响两次"（假胜利轻响 + 被吞一响，纯画面/声音）；旁白只写"一路没响"（P08）。
- [x] 最终 12 页已写入 `game.h::startChapterNarration()` case 2（`game.h:5950–5965`），P07 第 2 行为 `When it was gone, the array`。
- [x] `tools/voice_pipeline.py`：`ZH` 已补 12 页；`startCh2Epilogue` 死块已删；提取归入 chapter 3；未运行 `generate`（未改 WAV/manifest）。
- [x] `docs/CH2_ENDING_CUTSCENE.md` 已按纯画面自动播放重写；`docs/CH2_CUTSCENE_SCRIPT_DRAFT.md` 已标 SUPERSEDED。

---

*已采纳。本文件现作为 Ch3 开场旁白的定稿与连续性风险记录；`case 2` 文本以 `game.h:5950–5965` 为准。*
