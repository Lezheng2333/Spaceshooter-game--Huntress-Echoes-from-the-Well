# 第二章结尾过场 · 剧本文本草案

> ## ⛔ SUPERSEDED — 历史剧本设计稿（v1.2.31.2 起已被取代）
>
> **本文件是 v1.2.31 / v1.2.31.1 时期的叙事与表演设计稿，现行实现已不再使用它。**
>
> - **v1.2.31.2（2026-12-15）起，第二章结尾过场改为纯画面自动播放**：全部 28 条台词 / 字幕 / 画面文字 / `Cue` / `cueTable` / ENTER 手动推进已删除；现行时间轴为 **4680 帧 = 78.0 秒**（`T_RELIEF 150 … T_DONE 4680`），不再是本文件的 4520 帧 / 75.3 秒。
> - 本文件 §2.1 的 **28 条台词不再使用**，保留仅作叙事/表演参考（人物语气、潜台词、节奏判断仍然有参考价值）。
> - 本文件 §4 的 **5 页结局旁白**已随 `startCh2Epilogue()` 一并删除；其内容（井种闭合 / 阵列完好 / 独自归航 / 银铃沉默 / 任务完成）已并入**第三章开场 12 页旁白**（`game.h::startChapterNarration()` 的 `case 2`，逐字见 `docs/CH3_OPENING_NARRATION_DRAFT.md`）。
> - 本文件 R6（VO 可行性）等结论属于当时语境：现行纯画面过场**无台词、无配音**；`voice/` 现状见 `CLAUDE.md`。
> - **现行规范请阅读 [`docs/CH2_ENDING_CUTSCENE.md`](CH2_ENDING_CUTSCENE.md)**：纯画面时间轴、分镜、黑洞分层遮挡、8 场景音频、存档兼容、QA/selftest。
>
> 下文原样保留（未重写），其中的帧号、行号、cue 表、存档与语音说明均可能已过期。

## Chapter 2 Ending Cutscene — Script & Pacing Draft (4520 frames / 75.3 s @ 60 fps)

> **Status (v1.2.31.1, 2026-12-09):** 已落地并按玩家反馈改为**每句 ENTER 手动推进**（`waitingForEnter/ackedCue`；
> 无配音）；BGM 改为 32 秒无缝循环、音效与 BGM 分离；开场改为 Boss 核心白闪直接接上"同一间实验室被炸毁"的过场。
> 下文的 `hold` 现在只表示"按 ENTER 之后的停留帧"，`at` 仍是故事时间；`3060/3580` 两处静默在手动推进下由玩家停留时长自然决定。
>
> **Status:** 已落地（2026-12-09）。§2.1 的 28 条台词、§4 的 5 页旁白已写入
> `v2.0.0/multiple code files/ch2/ch2_ending.h`（`Cue{at,who,text,rate,hold}`）与 `game.h::startCh2Epilogue()`；
> 本文件保留为叙事与节奏的设计依据。
> **Implementation state at time of writing** (read 2026-12-09 01:31 while the retime was in progress): the phase
> constants are already `240 / 900 / 2400 / 3060 / 3280 / 3580 / 3760 / 4400 / 4520`, and `Cue` is now
> `{ int at; int who; const char* text; double rate; int hold; }`; `drawSubtitle` clears a line at
> `min(typeEnd + hold, nextAt - 12)` with per-cue typing speed. Everything below is written against that mechanism,
> so each row can be pasted into the struct directly (`rate` and `hold` recommendations included).
> **Timeline:** AFTERMATH 0–240 · BIRTH 240–900 · STRUGGLE 900–2400 · SACRIFICE 2400–3280 (horizon crossing 3060) ·
> COLLAPSE 3280–3760 (implosion 3580) · RETRIEVE 3760–4400 · FADE 4400–4520.
> **Sources read:** `story/故事小说扩写/03_剧情脚本_井中之声.md` (2-13, 2-15, 2-16, 2-17, 2-18);
> `story/故事小说扩写/01_设定与人物补充.md` (voices, bell, Wisp, resonance, Ally arc); `02_剧情小说_井中之声.md` (Ch2 §7);
> `docs/CH2_ENDING_CUTSCENE.md`; `ch2/ch2_ending.h` (cueTable, drawSubtitle); `game.h` (Ch2 dialogue, epilogue, Ch3/Ch4
> narration); `voice/voice_manifest.txt` (182 lines). Line numbers drift while the cutscene is being edited — re-grep symbols.

**The pitch in one sentence:** this is not a death scene, it is a **handover** — of the mission, of the comms array,
of a small silver bell, and of the right to give Martha orders. Bryssa asks for nothing: not comfort, not permission,
not a promise. That refusal is the engine of the sequence.

---

## 0. Working assumptions

- Frame = 60 fps; subtitle lifetime is driven by the per-cue `hold` field (seconds ≈ frames / 60), clipped so that the
  next cue lands in an empty frame. Recommended values in this draft leave a 20-frame (0.33 s) air gap before each next cue.
- Typing speed is per-cue `rate` in chars/frame. The draft recommends 1.9 for Ally, 2.0–2.2 for Martha's commands, 1.4–1.6
  for Bryssa's quiet lines, 2.4 for the one scream (typing speed is performance: a panicked voice types faster).
- Line budget: ≤ 55 English characters (≈ 2.5–3.0 s to type and read), ≤ 3.8 s total including settle.
- Speaker codes preserved: 0 = MARTHA (white-green), 1 = BRYSSA (warm gold), 2 = ALLY (ice blue).
- No line may name an emotion (no "goodbye", no "I'm sorry", no "I love you"). The only raised voice is one scream.

---

## 1. Cinematic intent

The sequence is built to be **misread on purpose**. For the first 25 seconds the audience should believe it is a
tactical problem; then, quietly, that it is arithmetic; then sit in the silence after the arithmetic is done. Nobody
explains the situation to anybody — these are two professionals on a shared radio, and the horror arrives because they
keep working. The spectacle (light bending, debris spiralling, a hole that closes like an eye) carries the scale; the
dialogue only carries the cost. There is no music swell at the end and no bell on the fade: the bell's silence is what
makes the epilogue line "stayed silent all the way back" land.

| Section | Frames | Length | What it must do | What the audience should feel | Restraint rule |
|---|---|---|---|---|---|
| AFTERMATH | 0–240 | 4.0 s | Re-establish procedure over wreckage. | *The floor is still there, but it is tilting.* | Nobody says the word "danger". Machine speaks first, human answers with a routine order. |
| BIRTH | 240–900 | 11.0 s | Let comprehension arrive slower than the danger. | Intellectual dread — the specific nausea of "that's not a bomb". | Two identifications from the same voice, one dry human question. The black point and the bent light do the acting. |
| STRUGGLE | 900–2400 | 25.0 s | Two professionals working a problem with no solution; let the audience do the math before Martha does. | Tightening, plus affection — these two like each other, which is why the tactics are fast and funny. | Every line is a command, a system report, or a refusal. Nobody explains the situation to anybody. |
| SACRIFICE | 2400–3280 | 14.7 s | Make the trade in radio shorthand. | *The moment you understand she will not ask for anything.* | Bryssa's last four lines shrink in scale and volume: mission report → object → order → 11 characters. No speech over three clauses. |
| COLLAPSE | 3280–3760 | 8.0 s | Take the sound away. | Vacuum, then the small obscene relief of "we're clear". | Exactly one line in 8 seconds, at the far end. The implosion at 3580 happens with no text on screen. |
| RETRIEVE | 3760–4400 | 10.7 s | Turn the wreckage into an object, and the object into evidence. | Not relief — accounting. | The array is described in spec language. The only human judgement is one short AI inference, immediately corrected by Martha. |
| FADE | 4400–4520 | 2.0 s | Cut, do not resolve. | The silence after a door closes. | No line, no bell, no music. The epilogue owns the aftermath. |

The deliberate imbalance: 28 lines in 75 seconds, but 1226 frames (20.4 s) of the cutscene carry **no subtitle at all**,
and that silence is distributed exactly where it matters — the last line before the horizon crossing clears at 3048, so
nothing is on screen at 3060; the line after the takeover clears at 3405, so the implosion at 3580 plays on an empty
frame; and the array surfaces at 3760 with only the fading tail of the previous line, no new line until 3910. The cutscene spends its dialogue budget on the
argument and its silence on the loss.

---

## 2. Revised cue table

### 2.1 Dialogue cues (28)

`rate` is the recommended typing speed in chars/frame; `hold` is the recommended post-typing dwell in frames, clipped
by the next cue. Both are ready to paste into `Cue{ at, who, text, rate, hold }`.

| # | 帧 | 段 | Speaker | Line (EN) | 中文 | 表演 / 情绪 | 潜台词 · 战术功能 | rate · hold |
|---|---|---|---|---|---|---|---|---|
| 1 | 24 | AFTERMATH | Ally | Core collapse complete. Gravity is still rising. | 核心塌缩完成。引力仍在上升。 | Flat diagnostic. No urgency, no emphasis. It is filing a report while the room burns. | The machine is calm because only the humans understand what it just said. A status line is the most frightening possible opening. | 1.9 · 80 |
| 2 | 150 | AFTERMATH | Martha | Bryssa, form up. We're leaving. | 布丽莎，归队。我们走。 | Clipped radio order. Routine. She is not afraid yet. | She treats a disaster as a departure checklist, and the order she gives is the one Bryssa cannot obey. The audience already hears the 'we' turning into 'me'. | 2.0 · 120 |
| 3 | 330 | BIRTH | Ally | It's not a bomb. It's folding into itself. | 不是炸弹。它在向内折叠。 | Corrects itself mid-sentence. Zero emotion. | Reclassification, not escalation. The danger changes category rather than size. This is the 'oh no' beat delivered as an edit, not a scream. | 1.9 · 120 |
| 4 | 520 | BIRTH | Ally | Micro black hole. Gradient's still rising. | 微型黑洞。引力梯度仍在上升。 | Clinical, report cadence, a half-beat faster than the previous line. | 'Micro' is a comfort word; 'still rising' takes the comfort away in the same breath. Keep both words, cut everything else. | 1.9 · 120 |
| 5 | 700 | BIRTH | Martha | How micro? | 有多微型？ | Dry, flat, almost bored. A pilot asking for the number she needs. | She is not panicking, she is calculating. Two words establish her competence and her denial at once, and give the scene its only near-joke. | 1.7 · 74 |
| 6 | 800 | BIRTH | Bryssa | Martha. My engine just quit. | 玛莎。我的发动机刚熄火了。 | Quiet and level. She says the name first to make Martha listen, then the fact. | The mission just ended for her, and she reports it like a training-flight malfunction. A death sentence disguised as a maintenance note. | 1.6 · 112 |
| 7 | 950 | STRUGGLE | Ally | Your field overlaps the well. You're both falling in. | 你的引力场与井重叠。你们都在被吸进去。 | Computed and even. A small pause before 'both'. | 'Both' is the word that kills the rescue. The trap is geometric, not personal — there is nothing to blame, which is worse. | 1.9 · 120 |
| 8 | 1150 | STRUGGLE | Martha | Full thrust! Bryssa, break left! | 全推力！布丽莎，左转脱离！ | Sharp, loud, fast. Command voice, no fear in it yet. | She is still solving it. The audience can hear that she believes this is a piloting problem, and that belief is what makes the next twenty seconds unbearable. | 2.2 · 115 |
| 9 | 1300 | STRUGGLE | Bryssa | No response! Wisp says hydraulics are gone! | 没反应！Wisp 说液压系统全废了！ | Strained, breath audible, shouted into the mic. | Relayed through her ship AI: she is already a passenger in her own cockpit, and Wisp is the only other presence in there with her. | 2.0 · 120 |
| 10 | 1470 | STRUGGLE | Martha | Eject! Bryssa, eject! | 弹射！布丽莎，弹射！ | A crack in the voice. She repeats the verb as if repetition could fix it. | The last order she gives that can be obeyed, and it cannot be obeyed. The repetition is the first visible loss of control. | 2.2 · 110 |
| 11 | 1610 | STRUGGLE | Bryssa | Ejection seat's been gone since before you were born. | 弹射座椅早拆了。你那时候还没上机呢。 | Dry, almost amused, no self-pity. The mic clicks as she half-laughs. | She is telling Martha to stop asking, and giving her permission not to feel guilty. Humour as the kindest available refusal. (Localization: render as hyperbole about the airframe, not as a date — see R4.) | 1.5 · 114 |
| 12 | 1780 | STRUGGLE | Martha | I'll tow you. Cut your drive. | 我来拖你。关断你的引擎。 | Fast and technical, as if reading a checklist. No pleading. | Love expressed only as procedure. She offers the one physically possible thing left, and it is an engineering manoeuvre, not a speech. | 1.9 · 84 |
| 13 | 1900 | STRUGGLE | Bryssa | It'd take us both. You know it. | 那会把我们两个都拖下去。你知道的。 | Soft, patient, final. She is the one doing the comforting. | She refuses on physics so Martha never has to be refused on love. 'You know it' tells Martha she has already been understood. | 1.6 · 80 |
| 14 | 2020 | STRUGGLE | Bryssa | Martha. The array. It's at the center. | 玛莎。通讯阵列。在正中心。 | Steady, businesslike. She changes the subject back to the mission. | She hands Martha the only thing worth saving and a reason to leave. This is also the line that keeps the plot fact: the long-range array sits at the well's center. | 1.6 · 76 |
| 15 | 2140 | STRUGGLE | Bryssa | My drive's dead. Yours isn't. | 我的推进器死了。你的没有。 | Flat, no drama. Stated like a fact on a form. | The entire moral arithmetic in seven words, with no adjectives. She does not say 'go' yet; she lets the fact do it. | 1.6 · 81 |
| 16 | 2260 | STRUGGLE | Martha | Don't you dare-- | 你敢—— | Thin and breaking. Cut off by Bryssa. | She already knows what is coming and cannot stop it. The unfinished sentence is the closest Martha gets to saying it out loud. | 1.8 · 51 |
| 17 | 2340 | STRUGGLE | Bryssa | Come back for me and we both die. Go. | 回来救我，我们俩都得死。走。 | Quiet, even, no emphasis on 'die'; 'go' barely above a whisper. | Not nobility — she closes the argument with the last fact available. The order is also a mercy: it gives Martha a job to do instead of a choice to make. | 1.5 · 120 |
| 18 | 2520 | SACRIFICE | Bryssa | Tell the base I found it. I didn't come for nothing. | 告诉基地，我找到了。我没白来。 | Steady after-action-report voice; a small stumble on 'I didn't'. | She is writing her own epitaph in mission language. 'I didn't come for nothing' is the closest she gets to asking to be remembered. No 'I love you' anywhere in the cutscene. | 1.5 · 120 |
| 19 | 2740 | SACRIFICE | Bryssa | And the bell. Under your seat. Keep it safe. | 还有铃铛。在你座位下面。收好。 | The smallest line in the film. She almost makes it administrative. One breath. | The only personal object in the scene. She never says 'that's my mother's' — the player already knows. 'Keep it safe' is a hand on the shoulder, and an instruction that assumes Martha has a future. | 1.4 · 120 |
| 20 | 2920 | SACRIFICE | Bryssa | Fly, 21395. | 飞吧，21395。 | Gentle, unhurried, no tears. A mentor's last correction. | The callsign is the whole relationship: a friend would beg, a wingman gives an order. Do not let the voice break here — the break is Martha's job in two seconds. | 1.4 · 120 |
| 21 | 3130 | SACRIFICE | Martha | BRYSSA! | 布丽莎！ | One ragged scream, no echo, cut off by silence. | The moment the film stops being a tactical problem. The only raised voice in 4520 frames; let the silence right after it do the work. | 2.4 · 107 |
| 22 | 3260 | SACRIFICE | Ally | Bryssa Kane's last order was escape. Executing. | 布丽莎·凯恩最后的命令是撤离。执行中。 | Same flat tone as line 1. Full name, no honorific, no softening. | The machine performs the eulogy as procedure because that is the only way it can hold the loss. It answers a scream with a status update, and that is why it hurts. | 1.9 · 120 |
| 23 | 3660 | COLLAPSE | Ally | Gravity field is gone. We're clear. | 引力场消失。我们脱险了。 | Quiet, almost reluctant. There is no relief in it. | 'Clear' is a tactical fact, not comfort: the 'we' now excludes Bryssa for the first time. The word is correct and obscene at the same time. | 1.7 · 120 |
| 24 | 3910 | RETRIEVE | Ally | One contact at the center. Not moving. | 中心有一个目标。没有移动。 | Cautious. It says 'contact', not 'object'. | The reveal delivered as a sensor reading, so the audience finds it before Martha does. 'Not moving' quietly rules out the thing everyone is hoping for. | 1.8 · 108 |
| 25 | 4060 | RETRIEVE | Martha | The comms array. | 通讯阵列。 | Flat and quiet. Recognition of an object, not of a rescue. | The mission is accomplished and she cannot feel it. What she is actually looking for is not there; the array is the only thing the well left behind. | 1.7 · 70 |
| 26 | 4160 | RETRIEVE | Ally | Array's intact. She kept it safe. | 阵列完好。她保住了它。 | Reads specs, then the last four words slower — almost an inference. | Ally tries to give the death a meaning: its first human-shaped judgement, and a generous one (the array survived because it was anchored at the centre, not because she shielded it). The next line does not correct the physics — it corrects the credit. | 1.8 · 101 |
| 27 | 4300 | RETRIEVE | Martha | She found it first. | 是她先找到的。 | Quiet, level. Not bitter, not proud. A correction of the record. | She refuses the consolation and gives Bryssa the credit that matters: she found the array before any of them, and she died for a mission that was already hers. The smallest possible eulogy. | 1.6 · 58 |
| 28 | 4390 | RETRIEVE | Ally | Yes. | 是。 | One syllable, a beat late, no processing noise. | The machine agrees with a human judgement it cannot verify. Ally's first act of faith. Cut to black on it. | 1.2 · 26 |

### 2.2 Non-verbal anchors (do not add lines here)

| 帧 | 事件 | 声音 | 说明 |
|---|---|---|---|
| 240 | BIRTH begins — first black point, bent light ring | `sndGravityBirth` | The audience sees it a full second before anyone names it. |
| 3060 | Trainer crosses the event horizon | All sound cuts; `sndBell` then `sndHeartbeat` underneath | Previous subtitle cleared at 3048. No dialogue, no music. The bell is heard once, here, and never again. |
| 3280 | COLLAPSE — pull weakens, debris decelerates | `sndGravityStrain` fades out | The last thing Martha hears of Bryssa is the engine dying. |
| 3580 | Implosion — the well snaps shut, three expanding rings | `sndBlackHoleCollapse` + `sndExplosionBig` | No subtitle between 3405 and 3660 (4.2 s). The single most important silence in the cutscene. |
| 3760 | RETRIEVE — the array surfaces at the center | `sndCommsBeam`, status lights dead | Only the tail of the previous line is still on screen; no new line until 3910. Two-dish antenna, gold ID strip; it must read as salvage, not treasure. |
| 4200–4300 | Magnetic lock: array seats under the NightElf | `sndCommsBeam` loop + `sndSystemTalk` | The mission is completed by hardware, not by a decision — which is why nobody sounds happy. |
| 4400 | FADE — cut to black | Engine hum only; no music swell | No bell. The epilogue's "stayed silent" depends on this. |

### 2.3 Section rhythm

| 段 | 帧 | 秒 | 台词数 | 字符数 | 密度 (句/10s) |
|---|---|---|---|---|---|
| AFTERMATH | 0–240 | 4.0 | 2 | 79 | 5.0 |
| BIRTH | 240–900 | 11.0 | 4 | 122 | 3.6 |
| STRUGGLE | 900–2400 | 25.0 | 11 | 382 | 4.4 |
| SACRIFICE | 2400–3280 | 14.7 | 5 | 161 | 3.4 |
| COLLAPSE | 3280–3760 | 8.0 | 1 | 35 | 1.2 |
| RETRIEVE | 3760–4400 | 10.7 | 5 | 110 | 4.7 |
| FADE | 4400–4520 | 2.0 | 0 | 0 | 0.0 |
| **Total** | 0–4520 | 75.3 | **28** | **889** | 3.7 |

---

## 3. The three lines that carry the scene

**1. "Fly, 21395." — 2920, Bryssa.**
It is the hinge of the cutscene and of the game. Dramatically it converts a goodbye into an order, which is the only
form of goodbye Martha is able to obey — the remaining 27 seconds are possible because of it. Mechanically it is
load-bearing in Chapter 4: `ch4_nest.h:974` has Martha reject an impostor with *"Bryssa calls me 21395. That's not her."*
This line is the memory that test verifies. It also obeys the restraint rule perfectly: 11 characters, zero emotion
words, the whole relationship compressed into a callsign. Cut it and both the scene and the Ch4 reveal lose their anchor.

**2. "My drive's dead. Yours isn't." — 2140, Bryssa.**
This is the line the old skeleton was missing. It states the sacrifice as physics, so nobody ever has to call her brave,
and it removes the argument: once both drives are on the table there is nothing left to negotiate, so Martha's earlier
"I'll tow you" stops being hope and becomes grief in advance. Twenty-nine characters, no adjectives, no self-pity.
Without it her decision is a choice the audience can argue with; with it there is nothing to argue about.

**3. "Yes." — 4390, Ally.**
The last word in the film, and the only one that is not a report. Every earlier Ally line is a status update or a
computation; "Yes" agrees with a human judgement it cannot verify (that Bryssa found the array first, and that this
matters). It pays off the arc defined in `01_设定与人物补充.md` §5.3 — the AI that "learns to choose" — and it hands the
ending to the character least equipped to feel it, which is why the scene lands instead of closing on Martha's grief.
It also demonstrates the method: the biggest moment is four characters long and contains no information.

*Runner-up, for the record:* "Ejection seat's been gone since before you were born." — not structurally necessary, but it is
the only line that is unmistakably Bryssa (humour as refusal, permission to stop asking). Keep it unless the seat-date
canon is resolved the other way (R4).

---

## 4. Revised epilogue narration (5 pages)

Engine: `NarrationSystem` — pages advance on ENTER, 36 chars max per line, one voice clip per page keyed by CRC32 of the
full English string. Style per `01` §9.1: past tense, short sentences, no epic register. The current five pages are
`game.h:4729–4733`; the revisions fix the chronology (R3), the bell's location (R2) and the rhythm.

| 页 | English (final) | 中文 | 节奏说明 |
|---|---|---|---|
| 1 | The well closed.<br>The lab went quiet.<br>The trainer was gone. | 井种闭合。<br>实验室安静下来。<br>教练机不在了。 | Three beats, 3/4/4 words. "Gone" instead of "nothing was left": accurate for Ch3 (the trainer still exists), and it does not seal her fate. |
| 2 | Where the well had been, the array<br>was still there. Intact. | 井消失的地方，远程阵列<br>还在。完好无损。 | One long breath, then one short one. "Intact" is the mission fact and the knife: the object survived, the person did not. |
| 3 | Martha brought it home.<br>She came back alone. | 玛莎把它带回来了。<br>她一个人回来的。 | Two short sentences with identical rhythm and opposite content — the asymmetry is the whole page. |
| 4 | The silver bell under her seat<br>stayed silent all the way back. | 座位下面那枚银色小铃，<br>一路上一声没响。 | Keeps the bell image and matches the cutscene's "under your seat". The bell rang once at 3060; this page is its silence. |
| 5 | Moonwell mission: complete.<br>At a cost. | 月井任务：完成。<br>代价已付。 | The official sentence, then the human one. Do not combine them into one line. |

### Alternative final pages

- **5b.** "Moonwell mission: complete.<br>One seat stayed empty." / 月井任务：完成。<br>有一个座位空着。 — the concrete physical detail instead of a verdict (the trainer's back seat is empty).
- **5c.** "Moonwell mission: complete.<br>The cost was a wingman." / 月井任务：完成。<br>代价是一名僚机。 — coldest option; it uses the word the whole chapter uses for Bryssa, which is exactly why it hurts.

Both alternatives trade the summary for a fact. I recommend keeping 5 ("At a cost.") because it is the only version
that does not name the cost — and the cutscene has spent 75 seconds refusing to name it.

If the epilogue keeps "In her breast pocket" instead of "under her seat", add a 30-frame insert at ~4240 of Martha's
glove closing on the bell inside the seat compartment; otherwise the two documents contradict each other on screen.

---

## 5. Lore / voice inconsistencies, risks, and lines to cut

### 5.1 Inconsistencies and risks (ranked)

**R1 · Where the comms array is — two incompatible canons. (HIGH · plot)**
`03_剧情脚本_井中之声.md:1658` (scene 2-16) has Bryssa say she already carried the device into Martha's storage bay before
takeoff — *"设备在你那边的储物舱里。我上船的时候已经搬过去了。"* — and the novel repeats it (`02` Ch2 §7). That
deletes the cutscene's central fact (array at the well's centre) and empties RETRIEVE, because there would be nothing left
behind to recover. The implementation, the epilogue (`game.h:4730–4731`) and Ch3/Ch4 all follow the centre version.
*Recommendation:* keep the cutscene's version. Rewrite 2-16 / novel §7 so Bryssa's reason to stay is the arithmetic
("my drive's dead, yours isn't"), not "I already moved the gear". Never bend the cutscene back to the old script.

**R2 · The bell has three different origins. (HIGH · character)**
(a) `03:1438` — during the plane swap Martha puts the bell in her flight-suit breast pocket; (b) `03:1680` — Bryssa says
she put it under Martha's seat; (c) `01:143` — Martha finds it in the trainer's wreckage at the end of Ch2; (d) `game.h:4732`
— the epilogue says "in her breast pocket". The trainer is not recovered in Ch2, so (c) cannot be shot.
*Recommendation:* declare "under the seat" canonical (the only version with a stageable location). Delete (c), re-stage
(a) as Bryssa sliding it into the compartment during pre-flight, and use epilogue page 4 above.

**R3 · "Nothing was left of the trainer" reads as "the trainer was destroyed". (MEDIUM · replay canon)**
Ch3 opens with "Bryssa wakes in the wreck of her trainer" (`game.h:5920`) and Ch4 says "The comms array came home. Bryssa
did not." (`game.h:5926`). The line is true of the site, but on second play it reads as a narrator error and it slightly
spoils the Ch3 premise that the wreck exists. Page 1 above ("The trainer was gone.") keeps the loss and fixes the fact.

**R4 · Ejection-seat date — a localization trap. (LOW)**
`03:1636` says the seat was removed nine years ago; "since before you were born" implies 22+ years (Martha is 22, `01`
§5.1). In English it is airframe-age hyperbole; translated literally it becomes a false date. Keep the English and
localize as hyperbole — the Chinese column deliberately says "早拆了。你那时候还没上机呢。" instead of a birth-year claim.
If the team wants zero ambiguity: "They pulled the seat years ago."

**R5 · "21395" is a Chapter 4 mechanic, not just flavour. (HIGH · cross-chapter)**
`ch4_nest.h:974` — Martha rejects the false Bryssa because the real one calls her 21395. The cutscene's "Fly, 21395." is
the memory the player is supposed to hold. Do not paraphrase it, do not let a second character use the callsign, and make
sure it has an audible clip (R6): the Ch4 test only works if the line lives in the player's ear.

**R6 · The cutscene has no voice path at all. (HIGH · production)**
The cue strings live in `ch2/ch2_ending.h` and are drawn by the cutscene's own `drawSubtitle`; `playVoiceForText`
(`game.h:3890`) is only called from dialogue (`game.h:3902–3909`) and narration (`game.h:5946–5949`).
`tools/voice_pipeline.py` extracts only from `game.h` (GAME_H, lines 27–28), and its ZH table still holds the *pre-v1.2.31*
ending (pipeline lines 110–114: "Aggregatrix falls…", "Bryssa loads it into the trainer's hold"). I hashed the five current
epilogue pages against the shipped 182-line manifest: **none of them resolve**. The rewritten ending is unvoiced today, and
28 new cutscene lines would be too.
*Decision needed before VO:* (a) keep the cutscene subtitle-only (defensible — radio chatter would fight `sndGravityStrain`);
(b) add a cue→CRC lookup in the cutscene update (then the "cue already voiced" flag must be serialized across save/load);
(c) route cues through `DialogueSystem` (contradicts the deliberate decoupling documented in `docs/CH2_ENDING_CUTSCENE.md` §2).
In every case: extend the pipeline extractor to read `ch2_ending.h`, add the ZH strings from §2.1/§4 to its ZH map, and
re-run `python3 tools/voice_pipeline.py generate --chapters 2`.

**R7 · The in-flight retime still carries the pre-draft text. (MEDIUM · coordination)**
The current `cueTable` has the new constants and the new `{at, who, text, rate, hold}` struct, but still the 26 old lines —
including the 82-character "Tell the base I found the comms…" (≈ 5.5 s of reading) and the redundant "Escape vectors…" line.
`docs/CH2_ENDING_CUTSCENE.md` §1/§3 also still describe 2280 frames / 38 s. Retiming is save-safe because all cinematic state
is derived from `timer` and cue playback is stateless — *unless* R6(b) adds a voiced flag, in which case bump
`SAVE_FORMAT_VERSION`. After landing this table: regenerate the cutscene doc's timeline/cue sections.

**R8 · Typing/hold semantics changed under the draft. (LOW · tuning)**
`drawSubtitle` now uses per-cue `rate` and clears at `min(typeEnd + hold, nextAt - 12)`; the old fixed `shown * 2` and the
240-frame cap are gone. The rates below are calibrated so that each line finishes typing before the next cue and leaves a
20-frame air gap (see §6). If the team prefers one global rate, use 1.8 c/f: every line still types in ≤ 30 frames.

**R9 · Ally's canonical lie-by-omission has no seed here. (MEDIUM · optional)**
`01` §5.3: at the end of Ch2 Ally hides a residual signal because telling Martha would hurt more; Ch4 then builds on the
array catching a signal. The cutscene has no beat where this could live. Option: one line at ~3820, "No residual signal.",
after a three-frame hesitation — the audience learns in Ch4 that it was false, which is exactly the arc.
*Recommendation:* do not add it. The cutscene is stronger clean and Ch4's narration already does the reveal. Record it as a
deliberate omission so nobody "fixes" it later by accident.

**R10 · "Wisp" cold-open. (LOW)**
Line 9 is the cutscene's only Wisp mention. Players who fought Aggregatrix already met it (`game.h:4471`, "Wisp says the old
gun still works."); players entering from a save or TEST mode hear an unexplained name. No change needed — "Wisp says" still
parses as "something on her side is talking" — but do not cut it: it is the only evidence that Bryssa is not alone in that cockpit.

### 5.2 Lines to cut, split, or rewrite (and why)

| 旧句（当前 cueTable） | 处置 | 理由 |
|---|---|---|
| Core collapse complete. Residual gravity is still climbing. (59) | 压缩 → 48 | 59 字符 ≈ 3.9 s，超出预算；"residual" 是观众不需要的行话。 |
| Your gravity field overlaps the well. You are both being pulled in. (67) | 压缩 → 53 | 讲座语气；事实一句就够，第二句才是要命的。 |
| Micro black hole. The gradient is still rising. (47) | 压缩 → 42 | 换几帧空气；缩略语才是人报告时的语速。 |
| Martha -- my engine just died. | 改写 → "My engine just quit." | "died" 会提前用掉 2140 的 "My drive's dead"；"quit" 是机械故障，不是死亡。 |
| Escape vectors: yours is clear. The trainer's is not. (53) | **删** | 40 秒内第三次物理讲解；功能改由 Bryssa 的 "It'd take us both" 承担——人拒绝比机器解说更好。 |
| It's not responding! Wisp says the hydraulics are gone! (55) | 压缩 → 43 | "It's not responding" 没有人回应；保留 AI 转述，砍掉引子。 |
| Tell the base I found the comms. It was here all along. I didn't come for nothing. (82) | **压缩 → 52** | 82 字符 ≈ 5.5 s，是预算两倍；三个从句是一段演讲，不是濒死无线电；"here all along" 是此刻不需要的背景。 |
| Martha. The comms unit. The well has it. It's right at the center. (66) | 压缩 → 38 | 一口气四个句号；"the well has it" 把井拟人化（设定成立，但会缠住“谁拿着阵列”）。同时统一资产名 array。 |
| If you come back for me, we both die. Go. (41) | 改写 → 37 | "if…" 是书面语法；口语版是同样的威胁，且 "Go." 仍然收尾。 |
| Gravity field is collapsing. We're clear. (41) | **拆** → 3660 | 旧的 2280 帧里两者可以同句；新的 8 秒 COLLAPSE 里 3580 的爆炸必须没有字幕；提前说 clear 偷走了闪光。 |
| Singularity closed. ... Something's left at the center. (55) | **拆** → 3660 + 3910 | 新时间轴上两件事相隔 250 帧；"..." 的点子保留，但拆成两次独立报告更有力。 |
| The comms unit. | 改名 → "The comms array." | 与 `game.h` 旁白 "long-range comms array" 及本表统一。 |
| Long-range array. Intact. She kept it safe. (43) | 压缩 → 33 | 结尾三连句读得太赶；玛莎上一句已经说了 "The comms array."，Ally 只需回 "Array's intact."；保留后半句（唯一一次 AI 替人下判断）。 |
| Eject! Bryssa, eject! | **原样保留** | 重复就是表演。 |
| It's not a bomb. It's folding into itself. | **原样保留** | 全片唯一一次“重新分类”，没有更好的写法。 |
| Fly, 21395. / She found it first. / Yes. | **原样保留** | 见 §3。 |

**Net change:** 26 → 28 cues (two splits, one cut, three rewrites, one new line replacing the cut, one new line added).
The two genuinely new lines are "It'd take us both. You know it." (moves the refusal from the machine to the human) and
"My drive's dead. Yours isn't." (the arithmetic the skeleton never stated).

---

## 6. Subtitle reading-speed table

Two models are given per line. **@1.5** is the brief's assumption: fixed 1.5 chars/frame, subtitle visible until the
next cue (12-frame early clear for the alpha fade). **@rate** is what the code now does: per-cue typing speed plus a
`hold` dwell, cleared at `nextAt - 12`. "Clear" is the frame the subtitle leaves the screen; "air" is the empty frames
before the next cue. If the team keeps a single global rate instead of per-cue rates, read the @1.5 columns — every line
still types in at most 36 frames and every hold still fits.

| # | 帧 | Speaker | Line (EN) | 字符 | 打字帧@1.5 | 打字 s@1.5 | rate | 打字帧@rate | 建议 hold | 全显 s | 清除帧 | 空隙 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 24 | Ally | Core collapse complete. Gravity is still rising. | 48 | 32 | 0.53 | 1.9 | 26 | 80 | 1.8 | 130 | 20 |
| 2 | 150 | Martha | Bryssa, form up. We're leaving. | 31 | 21 | 0.35 | 2.0 | 16 | 120 | 2.3 | 286 | 44 |
| 3 | 330 | Ally | It's not a bomb. It's folding into itself. | 42 | 28 | 0.47 | 1.9 | 23 | 120 | 2.4 | 473 | 47 |
| 4 | 520 | Ally | Micro black hole. Gradient's still rising. | 42 | 28 | 0.47 | 1.9 | 23 | 120 | 2.4 | 663 | 37 |
| 5 | 700 | Martha | How micro? | 10 | 7 | 0.12 | 1.7 | 6 | 74 | 1.3 | 780 | 20 |
| 6 | 800 | Bryssa | Martha. My engine just quit. | 28 | 19 | 0.32 | 1.6 | 18 | 112 | 2.2 | 930 | 20 |
| 7 | 950 | Ally | Your field overlaps the well. You're both falling in. | 53 | 36 | 0.60 | 1.9 | 28 | 120 | 2.5 | 1098 | 52 |
| 8 | 1150 | Martha | Full thrust! Bryssa, break left! | 32 | 22 | 0.37 | 2.2 | 15 | 115 | 2.2 | 1280 | 20 |
| 9 | 1300 | Bryssa | No response! Wisp says hydraulics are gone! | 43 | 29 | 0.48 | 2.0 | 22 | 120 | 2.4 | 1442 | 28 |
| 10 | 1470 | Martha | Eject! Bryssa, eject! | 21 | 14 | 0.23 | 2.2 | 10 | 110 | 2.0 | 1590 | 20 |
| 11 | 1610 | Bryssa | Ejection seat's been gone since before you were born. | 53 | 36 | 0.60 | 1.5 | 36 | 114 | 2.5 | 1760 | 20 |
| 12 | 1780 | Martha | I'll tow you. Cut your drive. | 29 | 20 | 0.33 | 1.9 | 16 | 84 | 1.7 | 1880 | 20 |
| 13 | 1900 | Bryssa | It'd take us both. You know it. | 31 | 21 | 0.35 | 1.6 | 20 | 80 | 1.7 | 2000 | 20 |
| 14 | 2020 | Bryssa | Martha. The array. It's at the center. | 38 | 26 | 0.43 | 1.6 | 24 | 76 | 1.7 | 2120 | 20 |
| 15 | 2140 | Bryssa | My drive's dead. Yours isn't. | 29 | 20 | 0.33 | 1.6 | 19 | 81 | 1.7 | 2240 | 20 |
| 16 | 2260 | Martha | Don't you dare-- | 16 | 11 | 0.18 | 1.8 | 9 | 51 | 1.0 | 2320 | 20 |
| 17 | 2340 | Bryssa | Come back for me and we both die. Go. | 37 | 25 | 0.42 | 1.5 | 25 | 120 | 2.4 | 2485 | 35 |
| 18 | 2520 | Bryssa | Tell the base I found it. I didn't come for nothing. | 52 | 35 | 0.58 | 1.5 | 35 | 120 | 2.6 | 2675 | 65 |
| 19 | 2740 | Bryssa | And the bell. Under your seat. Keep it safe. | 44 | 30 | 0.50 | 1.4 | 32 | 120 | 2.5 | 2892 | 28 |
| 20 | 2920 | Bryssa | Fly, 21395. | 11 | 8 | 0.13 | 1.4 | 8 | 120 | 2.1 | 3048 | 82 |
| 21 | 3130 | Martha | BRYSSA! | 7 | 5 | 0.08 | 2.4 | 3 | 107 | 1.8 | 3240 | 20 |
| 22 | 3260 | Ally | Bryssa Kane's last order was escape. Executing. | 47 | 32 | 0.53 | 1.9 | 25 | 120 | 2.4 | 3405 | 255 |
| 23 | 3660 | Ally | Gravity field is gone. We're clear. | 35 | 24 | 0.40 | 1.7 | 21 | 120 | 2.4 | 3801 | 109 |
| 24 | 3910 | Ally | One contact at the center. Not moving. | 38 | 26 | 0.43 | 1.8 | 22 | 108 | 2.2 | 4040 | 20 |
| 25 | 4060 | Martha | The comms array. | 16 | 11 | 0.18 | 1.7 | 10 | 70 | 1.3 | 4140 | 20 |
| 26 | 4160 | Ally | Array's intact. She kept it safe. | 33 | 22 | 0.37 | 1.8 | 19 | 101 | 2.0 | 4280 | 20 |
| 27 | 4300 | Martha | She found it first. | 19 | 13 | 0.22 | 1.6 | 12 | 58 | 1.2 | 4370 | 20 |
| 28 | 4390 | Ally | Yes. | 4 | 3 | 0.05 | 1.2 | 4 | 26 | 0.5 | 4420 | 20 |

**Checks:** @1.5 the longest line (53 chars) needs 36 frames to type and still has a full hold; @rate total typing is
8.8 s across 75.3 s, subtitle on screen 54.9 s, and 20.4 s with no subtitle at all. Shortest dwell is 26 frames
(cue 28); every line clears at least 12 frames before the next cue and typically 20. The two longest silences land on
the crossing (3048–3130) and the implosion (3405–3660), which is the design, not an oversight.

---

## 7. Constraint check and hand-off

| Requirement | Result |
|---|---|
| Total within 4520 frames | Last cue at 4390, fades to 4520 at 4400 — PASS |
| Every line ≤ 55 chars | max 53 (cue 11), avg 31.8 — PASS |
| Readable in ≤ 3.8 s | longest 53 chars: 28 frames typing + ≥ 20 frames air — PASS |
| Plot facts kept | array at well centre (14, 25–28); bell under seat (19); callsign 21395 (20); ejection seat long removed (11); Wisp = her ship AI (9) — PASS |
| Emotional restraint | zero uses of goodbye/sorry/love; one exclamation (Martha, 3130); Bryssa never exceeds three clauses — PASS |
| Phase boundaries respected | 3060 crossing: 82 frames of empty screen before it; 3580 implosion: 255 frames of empty screen around it — PASS |
| Speaker codes 0/1/2 | unchanged from `drawSubtitle` |
| Save compatibility | v1.2.31.1 起过场新增 `waitingForEnter / ackedCue / animFrame / prevEnter` → `SAVE_FORMAT_VERSION = 7`；`timer`/`at` 仍是纯函数 |

### Implementation hand-off

1. The phase constants are already correct in the working tree; do not re-derive them.
2. Replace the 26 cue rows with the 28 rows of §2.1, preserving `{at, who, text, rate, hold}` and the wrap width 66.
3. Verify the two silences: no subtitle may render at 3060 or 3580. If a cue drifts, the air-gap rule (`tail ≤ nextAt - 12`)
   will hide it, so check the `at` values rather than the `hold` values.
4. Regenerate `docs/CH2_ENDING_CUTSCENE.md` §1/§3; keep this file as the narrative source of record.
5. Resolve R1, R2 and R6 before recording any audio. Everything else can ship as text first.

*End of draft.*
