# Chapter 3「镜宫 THE GLASS PALACE」— Remake Design, Requirements & Audit

> **Status**: v1.3.0/v1.3.1 development + release (2026-12-15). Living design + verification document for the Chapter 3 remake: a 21-room top-down recreation of *The Legend of Zelda: A Link to the Past*'s first dungeon, **Eastern Palace**, reimagined as the Mirror Palace, with the Bow replaced by the **Prism Cannon** and the Armos Knights replaced by **Mirror Bryssa**.
> **Companion documents**: `docs/CH3_EASTERN_PALACE_REFERENCE.md` (room-by-room original ALttP evidence + translation matrix, deviations), `docs/CH3_MAP_COMPASS.md` (Map/Compass items, overlay, target priority, save v9), `docs/CH3_ART_UPGRADE.md` (3渲2 art upgrade: collision grammar, cues, perf, before/after; before-state audit in `docs/CH3_ART_DIRECTION_AUDIT.md`), `docs/CH3_OPENING_NARRATION_DRAFT.md` (v1.2.31.2 opening narration — unchanged), `docs/CH3_CH4_ROUGH_PLAN.md` (historical rough contract), `docs/CH2_ENDING_CUTSCENE.md`.
> **Owner**: ch3-verifier (fidelity audit/docs); implementation by lead + art-palace + art-cinema + audio-ch3 + qa-ch3.
> **中文摘要**：本文档是第三章重制的**设计说明 + 需求核对 + 审计记录**：操作方式（WASD / Space 基础弹 / E 交互 / Shift 棱镜炮锁定 / **TAB·M 地图**）、棱镜炮 2 秒锁定与击杀自动续锁规则、镜之布莱萨 Boss 阶段与 19 秒过场、21 间房地图、**宫殿地图（1G）与罗盘（1K）** 的恢复与双奖励（D35）、**3渲2 美术升级与碰撞↔视觉语法/交互提示层**（D34）、与 `game.h` 的接线（**存档 v9**、5 场景 BGM、开场/收尾旁白）、交付物与 QA 结果，以及独立审计发现（已修复/待修复）。逐房原版对照见 `CH3_EASTERN_PALACE_REFERENCE.md`；地图/罗盘详见 `CH3_MAP_COMPASS.md`；美术升级详见 `CH3_ART_UPGRADE.md`。

---

## 1. Overview

### 1.1 Goal

Remake Chapter 3 from the v1.2.31 "rough" 3×3 mirror-maze + Carceratrix version into a **1:1 recreation of ALttP's Eastern Palace** as the entire chapter:

- 21 rooms: 1F 1A–1P (15 rooms; **1I does not exist in the original and is not used**) + 2F 2A–2F (2F = boss room).
- Original map structure, enemy roster, lock-and-key structure (2 Small Keys, 2 Small-Key doors, 1 Big Key, 2 Big-Key locks), secret-switch/pot/tile puzzles, Stalfos ambush, skull ambush, dark rooms, telepathy tile, and chests are mirrored room by room (details and deviations in the reference doc).
- Key item changed from the Bow to the **Prism Cannon** (laser cannon): hold **Shift** to lock a target in a 2D Z-targeting style; after **2.0 s** it fires; after firing, if the target died and Shift is still held, it **auto-locks the next target**.
- Base attack stays "clumsy" pulse bullets with no lock-on (matching the rough Ch3 feel).
- The final boss is a **Mirror Bryssa** (Bryssa's shadow/reflection — an OoT Water Temple Dark Link homage) who steps out of the great mirror at the end of 2F, fights the player, and triggers a cutscene.
- Money / rupee chests become **Energy Trigger Shards** fitting the story; key chests stay keys; the 1D Big Chest becomes the Prism Cannon. **Map (1G) and Compass (1K) are restored as functional items via dual reward (D35)**: each chest gives the original item **plus** its shard (Shard 1 / Shard 2), so the 4-shard economy stays intact while the original items return; see `docs/CH3_MAP_COMPASS.md`.
- **Art upgrade round** (user feedback: weak volume/depth, unclear interactables, misleading obstacles): 3渲2 3D-diorama rendering, collision↔visual grammar (solids extrude; walkables read flush/pool/spectral/overhead), semantic colour language, and in-world keycap/label cues; see `docs/CH3_ART_UPGRADE.md`.
- The **Chapter 3 opening narration is not modified** (12 pages in `game.h::startChapterNarration()` case 2).
- Visual identity: **Mirror Palace** — black glass, silver, cyan/violet/rose-gold, reflections, chandeliers, great mirrors.

### 1.2 Non-goals / out of scope

- Not a general ALttP engine: no sword/shield/item inventory, no rupees, no Magic Powder/Lamp item (torches are shot), no 2D Z-target strafing camera. **Exception (v1.3.1 final, D35): the original Map and Compass are restored** — a 21-room map overlay (TAB/M) and an objective compass (HUD chips + wayfinder + map path/target), implemented as remake-native QoL rather than ALttP's exact menu screens (`docs/CH3_MAP_COMPASS.md`).
- Original room codes have no names; the English room names are remake inventions for flavor/HUD.
- Ch3 opening narration and the Ch2 ending cutscene are not edited by this remake.
- No external images/audio files; all rendering and audio are procedural.

---

## 2. Story & continuity

### 2.1 Flow

```
Title / Chapter select
  → Chapter 3 opening narration (12 pages, UNCHANGED; game.h::startChapterNarration case 2)
  → 1A intro: Bryssa wakes in the wreck of her trainer (3 dialogue lines)
  → 21-room exploration: collect 2 Small Keys, Big Key, Prism Cannon, **Palace Map (1G)**, **Compass (1K)**, 4 Energy Trigger Shards (Map/Compass chests also grant Shards 1/2)
  → 2F: Mirror Bryssa steps out of the great mirror (4 intro lines) → boss fight
  → PH_DYING 120 frames: mirror cracks / shatters → PH_ENDING 1140 frames (19.0 s, 6 lines)
  → isFinished() → game.h::startCh3Epilogue() closing narration (5 pages) → Mission Complete
  → NEXT CHAPTER → Chapter 4 opening narration ("The comms array came home. / Bryssa did not.")
```

### 2.2 Opening narration (requirement #5 — unchanged)

- `game.h::startChapterNarration()` case 2 has 12 pages (title + 11): the Ch2 ending recap (7 pages) + the Ch3 start (4 pages: `Unknown time. Unknown place.` / `Bryssa wakes in the wreck of her trainer. Black glass. A palace with no doors.` / `Her energy is being drained, one shard at a time.` / `Find the shards. Find the way out.`).
- **Verification**: the 12 `narration.queue(...)` lines were snapshotted before the remake; after integration they are byte-identical. Normalized sha256: `d5e23242cd14c64d1c831d4cc8f0ee57000a2c7565138fa39c1fccb27b4d5d69`. See §11.1.
- The old rough-Ch3 intro ("wake in the wreck" monologue) still exists as the in-module 1A intro, but the *narration* text is unchanged.

### 2.3 Cutscene & closing narration continuity (Ch3 → Ch4)

The in-module cutscene shows: Mirror Bryssa dissolves → the mirror clears → a white line opens → **Martha's hand reaches through** → Bryssa reaches back → the mirror closes/shatters → whiteout → afterglow. Lines (6): Mirror Bryssa/Bryssa/Martha.

The old rough-Ch3 closing narration said "Bryssa was pulled out of the maze. The signal had led them home." — which contradicted Ch4's opening "The comms array came home. / Bryssa did not." The lead rewrote `game.h::startCh3Epilogue()` to **5 pages** (2026-12-15):

1. `The glass palace came apart\nin a storm of mirrors.`
2. `At the center of the white line,\na hand reached through.`
3. `Martha's voice:\n"I've got you. Hold on."`
4. `Bryssa reached for the hand.\nThe mirror closed around her.`
5. `The signal had led Martha to her.\nIt was not enough.`

Rationale: Ch3 is the **inside view** (Martha sees/reaches her, but the mirror closes before she is pulled through); Ch4 is the **outside rescue** ("The comms array came home. Bryssa did not." → three days later a shockwave signal → the Nest). This resolves the pre-existing Ch3/Ch4 contradiction (previously documented in `CH3_OPENING_NARRATION_DRAFT.md` §4). Recorded as D31 in the reference doc.

> Note: the old rough `startCh3Epilogue()` had 4 pages; only the closing narration changed, not the opening. `startCh4Epilogue()` is unchanged.

---

## 3. Controls & core rules

| Input | Action |
|---|---|
| **WASD** (or arrow keys) | 8-direction walk (speed 2.7 px/frame), 4-way facing for shooting; character faces movement direction; walking animation phase |
| **Space** | Basic pulse bullet ("clumsy"): 12-frame cooldown, ±0.055 rad alternating jitter, speed 7.2, damage 1, life 74 frames, **no homing / no lock-on**. Breaks pots, lights braziers, hits enemies; Bubbles let it pass; red Eyegores are immune ("IMMUNE") |
| **E** | Interact: open chests (normal, Map chest, Compass chest, Big Key chest, 1N Big Key chest), claim the 1N chest after it drops; contextual bottom prompt **and** in-world `[E]` keycap badge when in range (`[E] OPEN CHEST - ENERGY SHARD`, `[E] OPEN CHEST - PALACE MAP + SHARD`, `[E] OPEN CHEST - COMPASS + SHARD`, `[E] OPEN THE BIG CHEST - PRISM CANNON`, `[E] CLAIM THE BIG KEY`); locked/one-way/ambush doors show in-world state labels + prompts. Also **closes the map** while open |
| **TAB** (or **M**) | Toggle the **Palace Map** overlay (only after taking the Map from 1G; only in exploration, not during dialogue/boss/cutscene/finish). While open: gameplay is frozen, cues/prompt hidden, `E`/`TAB`/`M` closes. Without the map: `NO MAP - THE CHART ROOM HOLDS IT` toast (80 f cooldown; final string may be shortened to fit `FloatingText::text`). The **Compass** (1K) adds objectives/path/target/compass-rose on the map plus HUD target chips, room-level wayfinder and room ping toast. Details: `docs/CH3_MAP_COMPASS.md` |
| **Shift** (L/R) | Prism Cannon: hold to lock the nearest valid target; 2.0 s charge → fire; auto-chain next target if the target died and Shift is still held (see §4). Before the cannon is obtained, Shift shows "PRISM CANNON REQUIRED" |
| **Esc** | Pause / save / load (handled by `game.h`, not the module) |
| **Enter** | Advance dialogue / narration (handled by Game's dialogue/narration systems) |

Rules:

- HP: 6 hearts (`MAX_HP = 6`), 1 damage per hit, 72 invulnerability frames (`INVULN_FRAMES`). 0 HP → fade, "FALLEN" / "THE MIRROR TAKES YOU", 55-frame hold, respawn at the room entry/start with full HP and room enemies reset (1J/1D ambush resets). Boss death respawns the boss at full HP with the intro dialogue again.
- Rooms are single-screen 800×600 with a 56 px HUD band; play area `x 56..744, y 84..540`. Doors open when the player walks into the door zone (`doorTriggerHit`); transitions have an 18-frame fade-in + room-name banner. Entering a room from a door spawns the player 32 px inside the matching door pair.
- Doors: normal (open), pot/bridge/tile/clear-triggered (sealed until shared lock bit set), Small Key (consumes one key), Big Key (not consumed), one-way (1H→1K), ambush-sealed (1J pair 16), boss-sealed (2F south). See §6.
- Death/respawn never sets Game's `gameOver`; the module owns failure/retry.
- Dialogue freezes gameplay (including lock charging and enemy AI); timers still run.
- Map overlay freezes gameplay completely (enemies, bullets, cooldowns, lock/beam state; only `animTimer`/`mapPingTimer` advance); opening clears floats and lock, closing applies small `basicCooldown`/`lockCooldown` guards; entering a non-explore phase closes the map. The 2B/2C neutral-tile rule (D33) is unaffected: Compass/Map never target or mark a candidate plate.
- Floating texts are clamped inside the 800 px screen (`Game::drawFloatingTexts`), fixing right-edge clipping (e.g. 1C chest far right).

---

## 4. Prism Cannon (key item) — specification & implementation

### 4.1 Acquisition

Room **1D** (Grand Hall), Big Chest at (400,300) on the central raised platform:
- Requires the **Big Key** (from 1N); without it, E shows "BIG KEY REQUIRED".
- Approaching the chest **with the Big Key** (within 112 px) triggers the 4 **Mirror Skull** ambush (`EN_SKULL`, group 2, spawns south of the dais at (320,386),(480,386),(340,436),(460,436) with delays 12/24/36/48); the chest is blocked (`BIG KEY REQUIRED - PRISM CANNON` / `DEFEAT THE SKULLS - N LEFT` + `[E]` badge) until all 4 skulls are gone ("THE SKULLS FALL SILENT"), then `[E] OPEN THE BIG CHEST - PRISM CANNON`.
- Opening the chest sets `hasCannon = true`, plays the cannon pickup VFX/SFX ("PRISM CANNON"), and queues 2 dialogue lines ("Prism Cannon. The old gun, rebuilt in glass." / "Hold the lock. Let it sing."). Autosave requested.

### 4.2 Lock-on + 2-second charge + fire

Constants (`ch3_types.h`): `LOCK_FRAMES = 120` (2.0 s), `LOCK_COOLDOWN = 30` (0.5 s), `LOCK_RANGE = 560`, `BOSS_PRISM_DAMAGE = 24`.

State (`Ch3GlassPalace`): `lockHeldPrev`, `lockTargetKind` (`LT_ENEMY` / `LT_BOSS` / `LT_CLONE`), `lockTargetIndex`, `lockTimer`, `lockCooldown`, `lockChainPending`, `chainFlash`, `suppressLock`, `chainCount`, `lockShots`, `lockTargetHp/MaxHp`, `lockX/Y`; VFX: `beamTimer/beamAge/beamX0..Y1/beamTargetKind/beamChain/beamPower`. Views: `Ch3LockView`, `Ch3BeamView` (art/cinema read-only).

Algorithm (`updateLock`, `ch3_glass_palace.h`):

1. No cannon → Shift press shows "PRISM CANNON REQUIRED"; no lock.
2. A target is locked → re-validate every frame (`resolveLockTarget`); update `lockX/Y` & target HP; if Shift released → `cancelLock` (sound `sndLockBreak` if charged, `lockCooldown = max(lockCooldown, 6)`); else `lockTimer++`, tick sound every 24 frames, and at `lockTimer >= 120` → `firePrismAt`.
3. No target & `lockCooldown <= 0`: if Shift released → clears `lockChainPending`, `suppressLock`, search delay. If Shift held and not `suppressLock` → find target and `startLockOn` (chain flag if `lockChainPending`).
4. `lockHeldPrev = shiftNow`.

Target selection:
- **Explore**: nearest valid active enemy within 560 px; score = distance − 36 × facing-dot (tie-break toward facing). Excluded: dead, inactive, `spawnDelay > 0`, `targetable == 0`, Bubbles.
- **Boss**: if `boss.state == 2 && boss.untargetable <= 0 && boss.hp > 0` → the boss; otherwise the nearest mirror clone (`LT_CLONE`, "ECHO", 1 HP).
- Bubbles (`EN_BUBBLE`) are never targetable (targetable = 0) and cannot be killed; they are skipped by lock search and auto-chain.

Firing (`firePrismAt`):
- Beam VFX from player (+16 px toward target) to target, `beamTimer = 22`, `beamPower = 100`, `sndPrismFire`, shake 16, white flash 55.
- **LT_ENEMY**: target is killed outright (`hp = 0`, `killEnemy(..., byCannon=true)`), **including red Eyegores**. Splash: other targetable enemies within **48 px** of the impact take **2 damage** (may wake Eyegores; may finish low-HP enemies). This is why rooms with clustered Popos clear in fewer shots than the enemy count.
- **LT_CLONE**: clone shatters (1 HP), "ECHO SHATTERED".
- **LT_BOSS**: `BOSS_PRISM_DAMAGE = 24` (see §5). 5 hits to kill from 120 HP.
- Also: nearby pots within 42 px are broken, braziers within 52 px are lit, enemy bullets within 64 px are cleared (`sndPrismImpact`).
- `lockTargetKind = NONE`, `lockTimer = 0`, `lockCooldown = 30` (0.5 s).

### 4.3 Auto-chain rule (requirement #1)

- If the shot's target **died** and Shift is **still held** at the firing frame: `lockChainPending = true`, `suppressLock = 0`, `lockCooldown = min(lockCooldown, 22)` (earlier than the normal 30 so re-lock starts after ~21–22 frames).
- When the cooldown expires, if Shift is still held and no lock: `findLockTarget` → `startLockOn(wasChain=true)` → `chainCount++`, `chainFlash = 20`, `sndPrismChain`; the new target then charges for another 120 frames.
- If the shot's target **survived** (boss non-lethal hit): `suppressLock = 1` (must release Shift and press again to lock); this prevents holding Shift from auto-refiring on the same boss.
- If Shift is released at any point before firing, `cancelLock` cancels the charge with no shot.
- If a locked target disappears before firing (killed by splash/basic bullets, boss teleports/becomes untargetable): the lock clears and, if Shift is held and not suppressed, `lockChainPending = true`; the next available target is auto-locked as a **chain** (for the boss: a clone, or the boss once it reappears; cooldown 0 for boss / 6 for enemies).
- `chainCount` counts every automatic re-lock (kill-chain **and** target-loss re-acquisition), so its value is "total auto-locks this run"; `lockShots` counts prism shots. Leaves rooms reset lock state (`enterRoom` → `clearLock`).
- The cannon **kills any normal enemy in one hit**, so "target died" is the common case; the chain requirement is verified in 1J (4 Stalfos → 4 shots, 3 chains), 1N (5 non-Bubble targets, 4 Bubbles skipped), 1O, 2B (3 Eyegores), 2D (2 Stalfos + red Eyegore), 2E (6 Popos + 2 red Eyegores).

**Measured timings** (headless audit, 60 FPS): lock acquired on press frame 0; fires at +120 frames; after a kill with Shift held, next lock starts at **+21 frames** and the chain shot fires 120 frames later (**+141** from the first shot). Releasing Shift mid-charge cancels (no shot). Basic bullets never lock or fire the cannon.

### 4.4 Known edge issues (audit §11)

- **B2 (medium, UX)**: `suppressLock` is cleared only inside `updateLock` (when targetless and cooldown done), but `updateLock` is not called during Mirror Bryssa's 84-frame phase transition or 24-frame stagger. If the player releases Shift during that window and re-presses before combat resumes, the release is not registered and the held press is suppressed; they must release + press again. Suggested fix: clear `suppressLock` (and `lockChainPending`) on `!shiftNow` once per frame in `update()` right after `shiftNow` is computed. See §11.3.
- Chain semantics while released during the 22-frame chain cooldown: the same fix makes "chain only when Shift is actually still held" strict.

---

## 5. Final boss — Mirror Bryssa (2F THE LOOKING-GLASS)

### 5.1 Presentation

- Room 2F: a single-screen mirror hall with the **great mirror** (`PROP_MIRROR_MAIN` at (400,150), 240×150) at the end of the room, four knight statues in the corners, two chandeliers, a floor mosaic. South door pair 27 is sealed on entry (`doorPassable` always false in 2F; prompt "THE MIRROR HOLDS THE DOOR"). Entering 2F via pair 27 calls `startBoss()`.
- **Mirror Bryssa** is Bryssa's shadow/reflection: dark glass duplicate with a mirror aura, referencing OoT Water Temple Dark Link (mirror positioning, shadow clones, a mirror-laser sweep). In the fight she mostly **mirrors the player's position** (`boss.x ≈ 800 − px`, `boss.y ≈ 220 + (py−500)·0.25`) and fights with her own copy of the Prism Cannon's opposite: mirror bolts, mirror-shard rings and a sweeping mirror laser.
- HUD: boss bar `MIRROR BRYSSA` with 120 HP; lock reticle shows target name/HP; "ECHO" for clones.

### 5.2 State machine (`Ch3BossState`)

| State | Meaning | Behavior |
|---|---|---|
| 0 | Dormant | (unused in normal flow) |
| 1 | Intro / steps out of the mirror | 4 dialogue lines: Mirror Bryssa "You came all this way... for a reflection?" / Bryssa "You're not me." / Mirror Bryssa "I'm what stayed behind. The part that kept the shards." / Bryssa "Then I'll take them back." Then 100 frames: `mirrorGlow` ramps 0→255; `introStep` 0→1→2→3; boss moves from the mirror centre (400,150) to (400,220). `untargetable = 1`. |
| 2 | Combat | Movement (mirror positioning), attacks, teleports, clones, lock target active (after intro) |
| 3 | Phase transition (84 frames) | `untargetable = 1`, `invuln = 999`; player can still move and dodge bullets; at the end spawns 2 clones (phase 1) or 3 clones (phase 2) |
| 4 | Hit stagger (24 frames) | triggered by any non-lethal Prism Cannon hit; `untargetable = 1`, `invuln = 18`; player moves/dodges; no attacks |
| 5 | Defeated / dissolving | after `triggerBossDefeat`; PH_DYING runs the mirror-shatter sequence |

### 5.3 Stats & phases

- HP 120. Cannon hit = 24 → **5 hits**.
- Phase thresholds: **phase 1 at ≤ 80 HP** (2 hits: 120→96→72) and **phase 2 at ≤ 40 HP** (4 hits: 48→24); 5th hit kills. (Thresholds are `BOSS_MAX_HP*2/3 = 80`, `BOSS_MAX_HP/3 = 40`; the observed 96/72/48/24/0 sequence matches.)
- `attackStep` cycles per phase: P0 `{fan, ring, fan, laser}`, P1 `{fan, ring, laser, fan, ring}`, P2 `{ring, fan, laser, ring, fan, laser}`.
- Pattern timings: attack interval 104 / 88 / 70 frames.
  - **0 — mirror fan**: aimed fan volleys at 18/44 (+68 in P2); 3 bolts (P0/P1) or 5 bolts (P2), spread 0.16/0.20 rad, speed 3.1/3.5.
  - **1 — mirror-shard ring**: rings of 10 / 12 / 14 bolts at 14 and 48; speed 2.3/2.5/2.7; second ring offset by +0.28 rad; rotates with `boss.spin`.
  - **2 — mirror laser**: aim ±34°; warning 52/46/40 frames (`sndBossLaserCharge`), then active 76/84/92 frames (`sndBossLaser`), sweeping 0.95/1.10/1.30 °/frame; hit if player within 15 px of the ray; damage 1 with normal i-frames.
- **Teleport / mirror-step (潜镜)**: every 480 / 360 / 300 frames; boss becomes `untargetable` for 64 frames, repositions to the mirror side opposite the player, then reappears at `x = clamp(800−px ± 36..46, 185..615)`, `y = clamp(205..218 + (py−500)·0.22..0.24, 176..296)`.
- **Mirror clones**: spawned at phase start and respawned while `state == 2 && phase >= 1` if none alive and `clonesTimer <= 0` (2 clones in P1, 3 in P2; lifetime 460 frames; orbit around the boss; 1 HP; killable by cannon; lockable when the boss is untargetable/absent). Clones are "ECHO" targets (`LT_CLONE`).
- Contact damage: within 30 px of the boss when targetable.
- Player bounds in the boss arena are clamped to `x 92..708, y 172..528` (keeps the player out of the mirror wall).

### 5.4 Boss defeat

- A lethal Prism Cannon hit sets `boss.hp = 0`, `boss.defeated = 1`, `boss.state = 5`, `phase = PH_DYING`, clears bullets/clones/pickups/locks, heals player, `invFrames = 999`, autosave. Message "MIRROR BRYSSA FALLS"; `sndMirrorShatter` + `sndBossEnrage`; shake 30; white flash 110.
- **PH_DYING** (`updateDying`, 120 frames): mirror cracks (crack 0→22), shatter 0→60, darkDissolve 0→12, eye opens→closes, white flash at f=96, shake decays; `sndMirrorShatter` at f=1, `sndDarkBryssaTalk` at f=46. At f=120 → `phase = PH_ENDING`, cutscene state reset to frame 0.
- **PH_ENDING** (`updateEnding`, 1140 frames = 19.0 s): see §6.

---

## 6. The post-boss cutscene (PH_ENDING, 1140 frames / 19.0 s)

Deterministic, auto-playing, no player input. `Ch3CutsceneState` fields drive art/cinema: `frame, beat, line, lineAge, mirrorClear, darkDissolve, crack, shatter, handReach, lineOpen, reach, eyeOpen, afterglow, flashWhite, fadeBlack, shake, done`.

### 6.1 Beats

| Frames | Beat | Visual (cinema) | Audio cues |
|---|---|---|---|
| 0–120 | 0 — the reflection remains / cracks | Mirror cracks; dark Bryssa eye opens then fades; darkDissolve 0→15; flash at 840 only later | `sndMirrorRipple` @0, `sndDarkBryssaTalk` @10, `sndMirrorShatter` @120 |
| 120–300 | 1 — darkness dissolves | darkDissolve 15→100, crack 22→50, mirror still dark | — |
| 300–480 | 2 — the mirror clears | mirrorClear 0→100 (f 280–430); white line starts opening at f 340; `sndMirrorRipple` @300 | |
| 480–660 | 3 — the white line / Martha's hand | lineOpen 100; handReach 0→100 (f 480–620); **Martha: "Bryssa! Can you see me?"** @386–520; **Bryssa: "Martha."** @534–602 | `sndMarthaTalk` @386, `sndBryssaTalk` @534 |
| 660–800 | 4 — Bryssa reaches | reach 0→100 (f 650–800); **Martha: "Take my hand!"** @616–752 | `sndMarthaTalk` @616 |
| 800–980 | 5 — the mirror closes / shatters | mirrorClear 100→~20; lineOpen closes (f 820–940); handReach fades (f 820–920); shatter 0→100 (f 820–980); white flash ramps 840–900; `sndMirrorShatter` + `sndBossLaser` @820 | |
| 980–1040 | 6 — whiteout | shatter 100; flashWhite 255; afterglow starts at 1040 | `sndMirrorShatter` @980 |
| 1040–1120 | 6 — afterglow → fade to black | flashWhite 255→0; fadeBlack 0→255; afterglow 0→100 | |
| 1120–1140 | 6 — hold black | fadeBlack 255; frame reaches 1140 → `done = 1`, `phase = PH_FINISHED` | — |

### 6.2 Dialogue lines (subtitles; `cutLines()` in `ch3_glass_palace.h`)

| # | Frames | Speaker | Text |
|---|---|---|---|
| 0 | 18–116 | MIRROR BRYSSA | "You're still here." |
| 1 | 126–226 | BRYSSA | "I'm still here." |
| 2 | 238–372 | MIRROR BRYSSA | "Then go... before the mirror remembers you." |
| 3 | 386–520 | MARTHA | "Bryssa! Can you see me?" |
| 4 | 534–602 | BRYSSA | "Martha." |
| 5 | 616–752 | MARTHA | "Take my hand!" |

Typewriter: `cutsceneChars = lineAge*2 + 1` (clamped to length). Speaker name supplied via `Ch3View.cutsceneSpeaker`; text via `cutsceneText`; cinema renders the subtitle plate.

### 6.3 Handoff

- At frame ≥ 1140: `cutscene.frame = 1140`, `beat = 6`, `done = 1`, `fadeBlack = 255`, `phase = PH_FINISHED`.
- `isFinished()` returns true; `draw()` calls `ch3cinema::drawFinished(r, v)` (afterglow → black hold) so Game can overlay/narrate.
- `game.h::updateCh3Gameplay()`: when `isFinished()` → `ch3EpilogueStarted = true; startCh3Epilogue();` (5-page closing narration, see §2.3) → when narration ends → Mission Complete menu (`updateMissionCompleteMenu`) → NEXT CHAPTER → Ch4 opening narration.
- Music: `getMusicScene()` → 0 explore, 1 boss phase 0/1, 2 boss phase 2 / PH_DYING, 3 PH_ENDING, 4 PH_FINISHED; Game pushes `audio.setCh3Scene(...)` every frame while chapterMode == 2, and `audio.setCh3Bgm(ch3Gameplay)`.

---

## 7. Room map & contents (remake)

Full original-vs-remake matrix with evidence is in `CH3_EASTERN_PALACE_REFERENCE.md`. Remake summary:

```
                          [2F]  boss: Mirror Bryssa
                          [2E]  6 Popo + 2 Red Eyegore (6 pots) → 2F on clear
                          [2D]  2 Stalfos + 1 Red Eyegore → 2E on clear ── [2C] balls + NW tile ── [2B] 3 Eyegores/tiles ── [2A] SW pot
                                                                                                                              │ (Small Key door)
[1P] 18 motes + Shard 3                                                                                                       │
  │ E                                                                                                                           │
[1O] dark, 6 Popo + 2 Eyegore (key) ── W (Small Key) ─────────────────────────────────────────────────────────────────────────┘
  │ S
[1D] Grand Hall: 6 pots, 2 switches, 2 Eyegores, 4 skulls, Big Chest=Prism Cannon ◄── N ── [1O]   (1D S ↔ [1C], 1D W ↔ [1H], 1D E ↔ [1E])
  │ N/S? (N→[1O], S→[1C], W→[1H] upper/lower, E→[1E] upper/lower)
[1C] Rolling Gallery: orbs + giant; chest=Shard 0 ── W ── [1N] Vault: 2 Popo+2 Stalfos+1 Eyegore+4 Bubbles, Big Key chest (tile-gated)
  │ S                                                    │ N (Big Key)
[1B] Glass Bridge: 3 Popo, bridge tile ── N ── [1C]   [1H] Hall of Echoes: 4 Stalfos, telepathy, one-way→[1K] ── W ── [1J] Silent Room (ambush) ── N ── [1K] Compass Room (chest=Shard 2)
  │ S                                                    │ E upper/lower → [1D]
[1A] Threshold: 3 pots (middle switch), wreck, 2 dead-end ledge arches
```

Room names / roles (remake):

| Code | Name | Key content | Enemies | Item | Doors (targets) |
|---|---|---|---|---|---|
| 1A | THE THRESHOLD | 3 pots, middle hides switch → pair 1; wreck; 2 ledge-gap arches | — | — | N 400 → 1B (pair 1) |
| 1B | THE GLASS BRIDGE | chasm pits; 3 Popos; bridge tile → pair 2 | 3 Popo | — | S ↔ 1A pair 1; N → 1C pair 2 |
| 1C | THE ROLLING GALLERY | 2 orb lanes + giant orb; 2 Armos-statue props; orphan stairs 118/682,420 = flush relief | — | **Shard 0** (682,354; `[E] OPEN CHEST - ENERGY SHARD`) | S 1B p2; N 1D p3; W 1N p4; E 1L p5 (Small Key) |
| 1D | THE HALL OF REFLECTION | 6 pots, 2 switches (W→pairs 7+8, E→pairs 9+10; switch urns carry gold base-rune tells); Skull ambush on Big Key + proximity; prompt counter `DEFEAT THE SKULLS - N LEFT` | 2 Eyegore + 4 Skull (group 2) | **Prism Cannon** (Big Chest, Big Key; `[E] OPEN THE BIG CHEST - PRISM CANNON`) | S 1C p3; N 1O p6; W 205/405 → 1H p7/p8; E 205/405 → 1E p9/p10 |
| 1E | THE PRISM STAIR | 6 prism blocks; 2 Popo + 3 Stalfos | 2 Popo, 3 Stalfos | — | W 1D p9/p10; E 1F p11; E 1G p12; S 1L p13 |
| 1F | THE FIRST ECHO | 5 pots, center urn (400,345) hides switch → pair 14 | 1 Bubble | — | W 1E p11; S 1G p14 |
| 1G | THE CHART ROOM | upper ledge + orphan stairs (500,246) = flush relief; hint "…The map waits above." | — | **Palace Map + Shard 1** (560,168, `CHEST_MAP` dual reward D35) | W 1E p12; N 1F p14 |
| 1H | THE HALL OF ECHOES | telepathy tile (Martha echo); 4 Stalfos; one-way W upper → 1K | 4 Stalfos | — | E 1D p7/p8; W 300 → 1K p15 (one-way); W 430 → 1J p16; S 1N p17 (Big Key) |
| 1J | THE SILENT ROOM | 4 corner pots + bones; ambush seals E door, 4 Stalfos rise (delays 10/24/38/52); clear → pair 18 | 4 Stalfos (group 1) | — | E 1H p16 (sealed during ambush); N 1K p18 |
| 1K | THE COMPASS CHAMBER | upper platform + aligned stairs; hint "…turns above the compass." | — | **Compass + Shard 2** (400,164, `CHEST_COMPASS` dual reward D35) | E 1H p15; S 1J p18 |
| 1L | THE DARK GALLERY | dark; tile (618,300) → pair 20; entry from 1E kept passable | 2 Popo, 2 Bubble | — | W 1C p5 (Small Key); E 1M p20; N 1E p13 |
| 1M | THE URN GALLERY | dark; 8 urns; key in east-wall top urn (580,220); 3 Stalfos | 3 Stalfos | **Small Key #1** | W 1L p20 |
| 1N | THE VAULT OF THE BIG KEY | Bubbles orbit centre; clear → tile (400,370) → chest drops | 2 Popo, 2 Stalfos, 1 Eyegore, 4 Bubble | **Big Key** | E 1C p4; N 1H p17 (Big Key) |
| 1O | THE CANDLELIT DARK | dark; 4 braziers (shoot to light); 6 Popo + 2 Eyegore (one key) | 6 Popo, 2 Eyegore | **Small Key #2** | S 1D p6; E 1P p21; W 2A p22 (Small Key) |
| 1P | THE TREASURY OF LIGHT | pedestal + 18 blue motes decor | 2 Bubble | **Shard 3** (400,326) | W 1O p21 |
| 2A | THE UPPER LANDING | 4 statues on 3D plinths; 4 pots, SW pot (430,440) hides switch → pair 23 (gold rune tell); orphan stairs (660,150) = flush relief | 2 Bubble | — | E 1O p22 (Small Key); W 2B p23 |
| 2B | THE SENTINEL FLOOR | 4 neutral glyph tiles (S correct → p24; W/E/N traps → darts); 3 Eyegores on S/W/E; N tile empty; plate blocked while enemy within 30 px; hint "Four tiles. Three sentinels. One of them opens the way."; sealed W prompt "THE TRUE TILE OPENS THE WAY"; near-plate cue `STEP ON A FLOOR PLATE` + `[STEP] TEST PLATE` badge (proximity only, identical on all candidates); fallback "TEST THE FLOOR PLATES - ONE OPENS THE WAY" | 3 Eyegore | — | E 2A p23; W 2C p24 |
| 2C | THE UPPER GALLERY | 2 orb lanes + giant; 3 neutral glyph tiles (NW correct → p25; SE & N traps); NW has a left-arrow glyph; hints softened ("One glyph is true." / "THE TRUE GLYPH OPENS THE WAY"); near-plate cue `STEP ON A FLOOR GLYPH` + `[STEP] TEST PLATE` (proximity only); fallback "TEST THE FLOOR GLYPHS - ONE OPENS THE WAY" | — | — | E 2B p24; W 2D p25 |
| 2D | THE CRIMSON WATCH | mosaic before N door; 2 pots; 2 raised 3D sentinel benches (240/478,452 82×36, solid); spectral knights | 2 Stalfos, 1 Red Eyegore | — | E 2C p25; N 2E p26 (on clear) |
| 2E | THE LAST MIRROR | 6 pots; 4 corner piers 32×32 (matte 3D); spectral knights at 120/680,160/390 | 6 Popo, 2 Red Eyegore | — | S 2D p26; N 2F p27 (on clear) |
| 2F | THE LOOKING-GLASS | great mirror + 4 knight statues (side-wall plinths) + 4 crystal pillars; boss arena; south door sealed on entry | Mirror Bryssa | — | S 2E p27 (always sealed) |

**Shard mapping**: 1C 100 rupees → Shard 0; **1G Map → Palace Map + Shard 1**; **1K Compass → Compass + Shard 2**; 1P 18 blue rupees → Shard 3 (dual-reward D35; `CHEST_MAP` / `CHEST_COMPASS`). **Map/Compass**: see §7.3 and `docs/CH3_MAP_COMPASS.md`. **Keys**: 1M urn + 1O key Eyegore = Small Keys (doors pair 5 and pair 22); 1N = Big Key (door pair 17 + 1D Big Chest). **Enemies**: Popo, Stalfos, Eyegore, Red Eyegore (cannon-only), Bubble (non-targetable/non-killable), Skull (1D ambush), Mirror Bryssa.

### 7.1 Lock bits (`openLocks`)

1 1A↔1B (1A pot); 2 1B↔1C (bridge tile); 3 1C↔1D open; 4 1C↔1N open; 5 1C↔1L Small Key; 6 1D↔1O open; 7+8 1D↔1H (1D west switch opens both 1D-side doors; 1H E 205 is sealed both sides, 1H E 405 is open on the 1H side so 1H lower→1D lower is always possible); 9+10 1D↔1E (1D east switch opens both 1D-side doors; 1E W 205 sealed both sides, 1E W 405 open on the 1E side); 11 1E↔1F open; 12 1E↔1G open; 13 1E↔1L open; 14 1F↔1G (1F center pot); 15 1H↔1K one-way (1K→1H); 16 1H↔1J (ambush seal in 1J); 17 1H↔1N Big Key; 18 1J↔1K (1J clear); 19 unused; 20 1L↔1M (1L tile); 21 1O↔1P open; 22 1O↔2A Small Key; 23 2A↔2B (2A SW pot); 24 2B↔2C (2B south tile); 25 2C↔2D (2C NW tile); 26 2D↔2E (2D clear); 27 2E↔2F (2E clear; 2F sealed).

### 7.2 Shard effects

`collectShard`: +2 HP (clamped), 24 invuln frames, clears enemy bullets, stuns non-Bubble enemies 90 frames (Bubbles pushed away), white flash 90, shake 18, shard-pulse VFX (`shardPulseTimer` 46, origin player), `sndShard` + `sndShardPulse`, floating text "ENERGY TRIGGER SHARD", "RESONANCE 4 / 4" at 4/4, autosave. Shards are **optional** for progression (as in the original: the 100-rupee/Map/Compass/rupee rooms are not required to finish, though a player will naturally pass 1C/1G/1K).

### 7.3 Map & Compass (D35, v1.3.1)

The original **Map (1G)** and **Compass (1K)** are restored as functional items. To keep the rebuild's 4-shard economy intact, both chests are **dual reward** (D35): 1G gives **Palace Map + Shard 1** (`CHEST_MAP`), 1K gives **Compass + Shard 2** (`CHEST_COMPASS`). Shards 0/3 (1C/1P), 1D's Prism Cannon and 1N's Big Key are unchanged.

| Item | Chest | Grants | Use |
|---|---|---|---|
| **Palace Map** | 1G (560,168), prompt `[E] OPEN CHEST - PALACE MAP` | `hasMap` + Shard 1; float `PALACE MAP`; 2-line dialogue; `sndItemFanfare`; auto-save | **TAB / M** toggles a full-screen 21-room map overlay (1F 1A–1P + 2F 2A–2F): visited/current rooms, doors and lock states (open / small key / big key / sealed / one-way / ambush / boss), legend; `E` closes; only in `PH_EXPLORE`; gameplay frozen while open; without the map `NO MAP - THE CHART ROOM HOLDS IT` toast |
| **Compass** | 1K (400,164), prompt `[E] OPEN CHEST - COMPASS` | `hasCompass` + Shard 2; float `COMPASS`; 2-line dialogue (second line varies by `hasMap`); `sndItemFanfare`; auto-save | Objective guidance: HUD target chips, room-level in-world wayfinder, room ping toast, and (on the map) objective chip, target marker, suggested path and compass rose |

**Target priority** (`compute()`, highest first): 1G Map → 1K Compass → key sources while `smallKeys <` unopened key doors (pairs 5, 22) → 1N Big Key → 1D Prism Cannon → remaining keys → 1C Shard 0 → 1P Shard 3 → 2F boss. The compass only ever points at **rooms/doors/objective coordinates** — it never inspects or marks 2B/2C candidate plates, so the neutral-tile rule (D33) is preserved. Save **v9** adds `hasMap`/`hasCompass`/`mapOpen` to `Ch3GlassPalace::visit()` (v8 and older rejected). Full mechanics, layout, HUD safe-zones, priority matrix, neutrality argument, save details and tests: **`docs/CH3_MAP_COMPASS.md`**.

---

## 8. Art, audio, HUD

- **Art** (`ch3_art.h` + `ch3_paint.h`, cinema in `ch3_cinema.h`): **v1.3.1 art-upgrade round — "3渲2" 3D-diorama grammar** (full after-state evidence in `docs/CH3_ART_UPGRADE.md`): solids extrude inside their collision footprint (top+front faces, bevels, cast shadow + AO; matte, silver trim, no gem glow); walkable props read flush relief / floor mirror pools / spectral echoes / true overhead; amber-gold = interactive/ready/collectible, cyan-silver = structure/walkable, crimson = hazard/trap/immune, violet = echo/mirror; in-world keycap badges (E / SPACE / STEP) + labels, nearest-only; full detail in `docs/CH3_ART_UPGRADE.md` (before-state audit: `docs/CH3_ART_DIRECTION_AUDIT.md`). Base style: black glass / silver / cyan / violet / rose-gold Mirror Palace; per-room sets: mirrors/panels, chandeliers, mosaics, statues (incl. Armos/Eyegore statuary and knight statues), arches, wrecks, pedestals, chains, urns (variants), chests (normal / big / Big Key), shards, braziers, torches, ball lanes (small + giant orbs), spikes/plate glyphs, 1A ledge gaps, 1A trainer wreck, 2F great mirror. Player: top-down Bryssa with pulse pistol → Prism Cannon after pickup; lock reticle (target brackets, 2 s charge ring, target name/HP/ECHO), prism beam, impact flash, HUD (6 hearts, key count, Big Key icon, shard 0–4, room name banner, hint line, prompts, boss bar, dark-room vignette + lit-brazier glow, telepathy pulse, transition fades, white flashes, shake).
- **Cinema** (`ch3_cinema.h`): 2F arena + great mirror, Mirror Bryssa (dark-glass twin, mirror cloak/reflection, eye, laser), clones/afterimages, 120-frame dying sequence, 1140-frame cutscene (letterbox, camera push/pull, mirror clear, white line, Martha's hand, Bryssa's reach, mirror close/shatter, whiteout, afterglow, subtitles, post-FX from `ch2_ending_fx.h`), FINISHED hold. **Art round r2**: 3D hall/arena with foreground parallax proscenium; knight statues moved to side-wall plinths; clone chips / MIRROR DIVE / fan/ring telegraphs; WARNING = amber dashed lane + dark trench + marching chevrons + endpoint reticle + countdown + `WARNING` pill; ACTIVE = white-violet core + floor scorch + reflection + impact burst; enemy bolts rose/crimson/violet (player shots cool white-cyan); 3D glass boss bar/phase plaque.
- **Audio** (`ch3_audio.h` + `audio.h`): `Ch3Music` stereo loop with 5 scenes (0 EXPLORE, 1 BOSS, 2 BOSS_APEX, 3 CUTSCENE, 4 AFTERGLOW); `AudioEngine::setCh3Bgm/setCh3Scene`; SFX: prism lock/tick/fire/chain/impact/lock-break, pot, plate, torch, chest, big key, small key, heart, shard, shard pulse, ambush, mirror ripple/shatter, cannon get, **item fanfare (Map/Compass)**, boss entrance/hit/enrage/teleport/laser charge/laser, dark Bryssa talk, etc. Map toggle uses `sndMirrorRipple`, close `sndPlate`, no-map `sndDoorDenied`.
- **Dark rooms**: 1L, 1M, 1O. 1O darkness = 86 − 18 × lit braziers (floor 14); braziers can be shot with basic bullets or prism splash; prompts: near brazier `[SPACE] SHOOT THE BRAZIER` (+ `[SPACE]` badge on the brazier), otherwise `[SPACE] LIGHT THE BRAZIERS - N / 4`; key bearer shows a gold key glyph + `KEY BEARER` label + `THE GILDED EYEGORE HOLDS A KEY` when near/after 4 lit; at 4/4 "THE DARK RECEDES". 0-lit readability: player lamp, gold braziers, pale Popo masks, spectral statues, matte piers.
- **1H telepathy tile**: Martha echo dialogue (3 lines), once per run.
- **Map/Compass HUD & overlay** (`ch3/ch3_map.h`, `ch3map::compute/drawMap/drawHud`; wired by Game/ch3): 21-room map overlay when `mapOpen`; Compass top-band chips, in-world room-level wayfinder and room ping toast in exploration only; drawn above the room/HUD layer; hidden during intro/boss/cutscene/finish/map/dialogue. Details + safe zones in `docs/CH3_MAP_COMPASS.md`.
- **Prompt list (final wording)**: chests `[E] OPEN CHEST - ENERGY SHARD` / `[E] OPEN CHEST - PALACE MAP + SHARD` / `[E] OPEN CHEST - COMPASS + SHARD` / `[E] OPEN THE BIG CHEST - PRISM CANNON` / `BIG KEY REQUIRED - PRISM CANNON` / `[E] CLAIM THE BIG KEY` / `DEFEAT THE SKULLS - N LEFT` / `EMPTY`; 1O `[SPACE] SHOOT THE BRAZIER` / `[SPACE] LIGHT THE BRAZIERS - N / 4` / `THE GILDED EYEGORE HOLDS A KEY`; urns `SHOOT THE URN` / `- A SWITCH LIES BELOW` / `- A KEY LIES WITHIN`; tiles `STEP ON A FLOOR PLATE` / `STEP ON A FLOOR GLYPH` / `STEP ON THE FLOOR TILE` / `STEP ON THE TILE TO DROP THE CHEST` / `CLEAR THE ROOM TO UNLOCK THE TILE` / `STEP ON THE DARK BRIDGE SLAB` / `STEP ON THE ECHO TILE`; 2B/2C fallback `TEST THE FLOOR PLATES|GLYPHS - ONE OPENS THE WAY` (suppressed once pair 24/25 open); 2D `CRIMSON EYEGORES ONLY FEAR THE PRISM CANNON`; 2E `DEFEAT EVERY ENEMY TO OPEN THE WAY`; 1J `DEFEAT THE STALFOS TO OPEN THE WAY`; 1A `A LEDGE OVER THE ABYSS - NO WAY ACROSS`; doors `TOUCH TO UNLOCK - SMALL KEY` / `LOCKED - SMALL KEY REQUIRED` / `... BIG KEY ...` / `ONE-WAY MIRROR - NO WAY BACK` / `THE MIRROR HOLDS THE DOOR` / `THE DOORS ARE SEALED - DEFEAT THE STALFOS` / `sealedDoorHint`; 1N `STEP ON THE TILE TO DROP THE CHEST`; `ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN`.
- **Event floating texts** (ch3 logic; `FloatingText::text[32]` = max 30 chars + NUL, so long strings must be shortened or widened): "THE BRIDGE ANSWERS", "THE FLOOR ANSWERS", "THE WAY OPENS", "A DOOR OPENS", "THE LAST DOOR OPENS", "THE DOORS OPEN", "THE DOORS SEAL", "THE SKULLS FALL SILENT", "THE BIG KEY CHEST FALLS", "THE TILE IS CLEAR - STEP ON IT", "THE DARK RECEDES", "THE MIRROR BITES BACK", "THE MIRROR TAKES YOU", "MIRROR BRYSSA FALLS", "ECHO SHATTERED", "IMMUNE", "REFLECTED", "FALLEN", "A KEY!", "A SWITCH", "A TRAP!", "LIT", "RESONANCE 4 / 4", "+2 HP - PURGE BOLTS - STUN", "PRISM CANNON REQUIRED", "THE DOORS ARE SEALED - DEFEAT THE STALFOS", "THE MIRROR HOLDS THE DOOR", door badges ("SMALL KEY REQUIRED", "SMALL KEY USED", "BIG KEY REQUIRED", "BIG KEY ACCEPTED", "ONE-WAY MIRROR", "DEFEAT THE STALFOS", "A HIDDEN SWITCH", "TRUE TILE", "TRUE GLYPH", "OPENS FROM 1D", "CLEAR THE ROOM", "SEALED"), "PALACE MAP", "COMPASS", "NO MAP - THE CHART ROOM HOLDS IT" (to be shortened to fit the 30-char float buffer; see CH3_MAP_COMPASS.md). `Game::drawFloatingTexts` clamps x into screen (1C right-edge fix).

---

## 9. Technical integration

### 9.1 Files

| File | Role |
|---|---|
| `ch3/ch3_types.h` | Constants, enums, POD structs + `visit()`, `Ch3View`, draw helpers |
| `ch3/ch3_rooms.h` | Pure static layout: 21 rooms, doors, pots, plates, braziers, spawns, props, tracks, chests; door/lock helpers |
| `ch3/ch3_glass_palace.h` | `Ch3GlassPalace` class: state, reset/update/draw/visit, getters, QA hooks, lock/beam/interaction core, intro |
| `ch3/ch3_glass_palace_explore.inc` | Explore logic: basic fire, lock target search/fire, doors, plates, pots, braziers, telepathy, chests, skull/1J ambush, collisions, death/respawn, pickups, enemy AI/bullets, hazards |
| `ch3/ch3_glass_palace_boss.inc` | Boss: start/respawn, clones, attacks, laser, damage/phases/defeat, dying, ending cutscene driver |
| `ch3/ch3_art.h`, `ch3_paint.h` | Explore/intro rendering, HUD, lock/beam, props, player |
| `ch3/ch3_cinema.h` | Boss arena/boss/clones/laser + cutscene + finished |
| `ch3/ch3_map.h` | **Map & Compass (v1.3.1, D35)**: `ch3map::compute(Model&)` objective/target/path/marks; `drawMap(r,font,m)` full-screen 21-room overlay; `drawHud(r,font,m)` compass top-band chips + in-world wayfinder + room ping toast (header-only, read-only) |
| `ch3/ch3_audio.h` | Ch3 BGM (5 scenes) + SFX generators |
| `game.h` | Integration: `ch3Scene`, `updateCh3Gameplay`/`drawCh3GameplayFrame`, music, closing narration `startCh3Epilogue`, selftest, TEST entry, save serialization |
| `save_system.h` | `SAVE_FORMAT_VERSION = 9`, `SAVE_GAME_VERSION = 10301` (v8 and older incompatible; v8 = Ch3 remake layout, v9 adds `hasMap/hasCompass/mapOpen`) |
| `audio.h` | Ch3 music bus, scene, snapshot/restore, new SFX methods |
| `tests/ch3_smoke.cpp`, `tests/ch3_qa.cpp` | Automated tests (qa-ch3; counts at final freeze in §11.6) |
| `art/readme/v1.3.1_ch3/` | QA screenshots / contact sheets |
| `docs/CH3_EASTERN_PALACE_REFERENCE.md`, `docs/CH3_MAP_COMPASS.md`, `docs/CH3_ART_UPGRADE.md`, `docs/CH3_ART_DIRECTION_AUDIT.md`, this file | Fidelity reference + Map/Compass + art upgrade after-state + before-state audit + design/audit |

### 9.2 Class contract (as used by Game/tests)

- Lifecycle: `Ch3GlassPalace()`, `reset()`, `update(keys, audio, pm, dlg, ft)`, `draw(r, font) const`, `visit(Ar&)`, `isFinished()`, `consumeAutoSaveRequest()`, `getPhase()`, `getMusicScene()`.
- Phase enum: `INTRO=0, EXPLORE=1, BOSS=2, DYING=3, ENDING=4, FINISHED=5`.
- Getters: room id/code/name, px/py, fragments/shards/shardMask, hp, boss hp/max/state/phase/x/y/untargetable/laser, small keys, big key, prism cannon, **hasMap/hasCompass/isMapOpen/mapPingTimer/mapPingRoom**, openLocks, lock timer/cooldown/isLocked/targetKind/targetIndex, chainCount, lockShots, cutscene frame/beat/line, room state queries (cleared/visited/chestOpened/chestDropped/ambushStarted/plates/pots), enemy/pickup/clone counts & per-enemy info, and `qaPrompt()` (read-only current bottom prompt for QA assertions).
- QA hooks: `qaSetInvincible`, `qaGiveCannon`, `qaGiveBigKey`, `qaGiveSmallKeys`, `qaSetShards`, `qaOpenAllLocks`, `qaSetBossHp/Phase`, `qaSetHp`, `qaSkipToBoss`, `qaSkipIntro`, `qaTeleportRoom(rid,x,y,entryPair)`, `qaMarkRoomCleared`, `qaDefeatEnemies`/`qaKillAllEnemies`, **`qaGiveMap`, `qaGiveCompass`, `qaSetMapOpen`, `qaSetMapFlags`, `qaSetCompassPing`, `qaResetPingRoom`** (+ `qaSkipToBoss` grants Map/Compass so boss staging has full item state).
- Save: `visit()` serializes every mutable field in fixed order (player/items incl. `hasMap/hasCompass/mapOpen`, phase/timers, lock/beam state, rooms, enemies, bullets, pickups, hazards, clones, boss, cutscene). QA-only fields (`qaInvincible`) and transient UI edges (`mapKeyPrev/mapMPrev/mapEPrev/mapPingTimer/...`) are not saved; after load/teleport the edges reset and `mapOpen` is forced closed outside `PH_EXPLORE`. Save format: **8** for the remake layout; **9** (final) adds the Map/Compass fields.

### 9.3 Game integration

- `chapterMode() == 2` dispatches `updateCh3Gameplay` / `drawCh3GameplayFrame`.
- `updateCh3Gameplay`: module update → dialogue/floating/particle update → `consumeAutoSaveRequest()` → `pendingAutoSave`; when `isFinished()` → `ch3EpilogueStarted = true; startCh3Epilogue()`. After epilogue, `updateMissionCompleteMenu`; NEXT CHAPTER → Ch4 (after `startChapterNarration`).
- Music: `audio.setCh3Scene(ch3Scene.getMusicScene())`, `audio.setCh3Bgm(ch3Gameplay)` (mutually exclusive with Ch2 BGM; muted on menus/pause).
- Intro: `reset()` starts in `PH_INTRO`; the test/selftest paths call `qaSkipIntro()`; normal entry from Chapter 3 narration starts in INTRO with the 3-line wake-up dialogue and 1A title card.
- `--test` entry: Ch3 option jumps to 1D with Big Key + 1 Small Key (or boss skip) — see `game.h` test menu.
- `--selftest` chapter-3 block: 12-page opening narration check; INTRO; 1A explore; whole-game save roundtrip of ch3 state; `qaSkipToBoss` + 1-shot kill with Shift+Space → cutscene snapshot at frame 620 → closing narration → Mission Complete → NEXT → Ch4 narration.
- `--mknodes`: any Ch3 nodes (if added) must use the new QA hooks; old rough nodes were removed/replaced; currently still **34 Ch1/Ch2 nodes**.
- Map/Compass: TAB/M handled inside `Ch3GlassPalace::update()` (only `PH_EXPLORE`, `!dialogueActive`); `Ch3View.hasMap/hasCompass`; Game draws `ch3map::drawHud` after the exploration frame and `ch3map::drawMap` when `isMapOpen()` (overlay covers the room/HUD); `Ch3RoomState` array + `openLocks/bigKey/smallKeys/bossDefeated/pingTimer` feed `ch3map::Model`. `--selftest` and `ch3_smoke` include save/load of `hasMap/hasCompass/mapOpen`; QA tour uses the map/compass hooks and new `map_*` shots.

### 9.4 Determinism

- `draw()` is read-only; uses deterministic hashes (`hashU`/`hash01`) and timers; `camera`/seeded visuals rely on `animTimer`/`roomTimer`/`frame`.
- Hazard positions are derived from `roomTimer` (`buildHazards`), rebuilt each frame in explore; in boss, no hazards.
- `rand()` is used only for particles/shake offsets in `update` (same as the rest of the game).
- `Chaos`: wave/attack patterns use fixed sequences + timers; `attackStep` deterministic.
- Map/Compass: `ch3map::compute()` is a pure function of view/room states/openLocks/items; `drawMap`/`drawHud` are read-only and deterministic (no `rand()`, no model mutation except derived fields recomputed in `compute`); no plates/`correct` flags are read by the target logic.

---

## 10. Deliverables & QA plan

| Deliverable | Owner | Status |
|---|---|---|
| Core module (`ch3_types.h`, `ch3_rooms.h`, `ch3_glass_palace.h`, `_explore.inc`, `_boss.inc`) | lead | **done** (B1–B12 fixes in) |
| Art (`ch3_art.h`, `ch3_paint.h`) | art-palace | **done — v1.3.1 art-upgrade round** (3渲2 diorama, collision grammar, cues, HUD; see `CH3_ART_UPGRADE.md`) |
| Cinema (`ch3_cinema.h`) | art-cinema | **done — art round r2** (3D arena, telegraphs, 1140f cutscene; see `CH3_ART_UPGRADE.md`) |
| Audio (`ch3_audio.h`, `audio.h` hooks) | audio-ch3 | **done** (5 scenes, 26 SFX; selftest audio PASS) |
| Map/Compass (`ch3/ch3_map.h` + logic/hooks) | map-compass + lead | **done** (v9, dual reward, TAB/M overlay, compass HUD/wayfinder/ping; audit in §11.6) |
| Game integration (`game.h`, `save_system.h`, `main.cpp`, `Makefile`, `chapter_manager.h`) | lead | **done** (save v9, 10301, music, selftest, --test submenu, 5-page closing narration, Map/Compass wiring) |
| Tests (`tests/ch3_smoke.cpp`, `tests/ch3_qa.cpp`) | qa-ch3 | **smoke PASS — 3201 / 0** (T0–T12; 12,071-frame route + map/compass contract/roundtrip + target priority); **qa tour — 196 shots, 180/180 checks, exit 0** incl. `map_contact.png` (12 map shots) |
| QA screenshots (`art/readme/v1.3.1_ch3/`) | qa-ch3 + art-palace + art-cinema + map-compass | **landed** — 196 `shots/` + 7 contact sheets (rooms 40 / boss 9 / cutscene 18 / lock 9 / ui 15 / affordance 93 / map 12) + `contact_all_rooms.png` + refreshed 10 curated + `before_after_rooms`(28)/`before_after_affordance`(23) + `before_upgrade/` (180 baseline) + `perf_before/after/compare` + manifest/README/script |
| Docs (`CH3_EASTERN_PALACE_REFERENCE.md`, `CH3_EASTERN_PALACE_REMAKE.md`, `CH3_MAP_COMPASS.md`, `CH3_ART_UPGRADE.md`, README, DEVELOPMENT_LOG, CLAUDE.md) | ch3-verifier | **done** (10:14 base; updated in art-upgrade + Map/Compass rounds) |
| Build clean, `--selftest` PASS, headless QA | lead + qa-ch3 + verifier | **GREEN — FINAL** (make 0 warnings; selftest 71 PASS; smoke **3201/0**; QA **196 shots / 180 checks** exit 0; independent audits 1182+175+19 fidelity + map_audit 48/48 + 52-probe art matrix; perf: exploration/boss 6.28–10.76 ms, cutscene 13.93 residual, map overlay 11.07 PASS) |

### 10.1 QA checklist

1. **Progression**: 1A → 2F end-to-end; all 21 rooms visited; keys/Big Key/Cannon/shards; all puzzles; no softlock; death/respawn.
2. **Locks**: every pair opens exactly as in §7.1; keys consumed once; Big Key not consumed; one-way 1H→1K; 1J ambush seal; 2F sealed; 1N chest tile gate.
3. **Prism Cannon**: no lock before pickup; Shift lock 2.0 s; release cancels; kill → auto-lock next (1J/1N/2E); non-lethal boss hit requires release; red Eyegore immune to basic; Bullets never lock; Bubbles excluded.
4. **Boss**: intro lines + mirror emergence; 3 phases; clones; laser; teleport; 5 hits; respawn on death; cutscene 1260 frames; 6 lines; isFinished.
5. **Narration**: opening case-2 unchanged (hash); closing 5 pages; Ch4 opening follows.
6. **Save**: mid-explore, mid-boss, mid-cutscene, whole-game roundtrip; v7 rejected; version display 1.3.1.
7. **Visual/audio**: 21-room screenshots + boss phases + cutscene beats + contact sheet; music scene transitions; no crashes; 60 FPS.
8. **Regression**: Ch1/Ch2/Ch4 unaffected; selftest all PASS; cutscene QA/audio unaffected.

---

## 11. Audit results (ch3-verifier, independent)

### 11.1 Method

Because the repo's art/cinema were still landing, the module was compiled against a `/tmp` shim (copied `ch3_types.h`, `ch3_rooms.h`, `ch3_glass_palace.h`, `_explore.inc`, `_boss.inc`, `ch3_audio.h`, `ch3_paint.h`; stub `ch3_art.h`/`ch3_cinema.h`) with the real `save_system.h`, `audio.h`, `dialogue.h`, etc., and driven headlessly (SDL dummy video/audio) through a scripted harness (`/tmp/ch3_audit/audit.cpp`, `audit2.cpp`, `geom.cpp`). All findings below were reproduced on the 2026-12-15 09:56–09:59 snapshots of the sources; after the lead's 09:59 fix wave the harnesses were re-run on the 09:59/10:04 trees (all green, see §11.3). As of **10:14 (freeze inputs)** the full `main.cpp` build is green, `--selftest` is **RESULT: PASS** (71 checks), `tests/ch3_smoke.cpp` is **GREEN — 2830 passed / 0 failed** (full 1A→FINISHED route in 12,071 frames, 12 AUTO events), and `art/readme/v1.3.1_ch3/` holds 11 curated screenshots + 5 contact sheets + 91 `shots/` from `tests/ch3_qa.cpp` (**91 in-engine shots, exit 0**); QA's final report confirms no game bugs (see §11.4).

### 11.2 Verified (headless evidence)

- **Data/geometry audit** (`geom.cpp`): 1182 checks, 0 fails — 21 rooms/codes/floors; 27 door pairs all symmetric with correct locks; every door trigger point standable; pots/plates standable (except intentional behind-pot); pot↔plate↔lock consistency; chest positions interactable; chest mapping; key holders; enemy roster per room matches the reference matrix (Popo/Stalfos/Eyegore/Red/Bubble/Skull counts); 2B = 3 Eyegores on 3 plates; 2C correct = NW; 1M key = east wall; 1F = 5 pots; 1D = 6 pots + 2 switches; 1J = 4 pots; 2E = 6 pots; dark rooms 1L/1M/1O; 1A has 2 ledge-gap props; all 21 rooms connected.
- **Progression/mechanics** (`audit.cpp`, 175 checks, 0 fails on the 09:59 fixed tree): full route; every gate/unlock/clear/chest/key/pickup; 1D skull ambush & Big Chest; 1N tile-gated drop & Bubbles scatter; 1J ambush & seal (including B1: holding Shift at the sealed E door still fires — 1 shot there + 3 after walking off = 4 shots / 3 chains); 2B blocked tile + lure-and-step (Eyegore at 93 px when stepping → opens pair 24); 2D red Eyegore; 2C NW; 2E; 2F sealed; 1H one-way; 1L; 1M; 1O key; 1P shard; 1A side gaps non-walkable; death/respawn; save round-trips (explore, boss, cutscene); boss & cutscene.
- **Lock/beam** (`audit2.cpp`, 19 checks, 0 fails): lock at +0, fire at +120; auto re-lock +21, chain shot +141; cancel on release; 1J: 4 shots/3 chains; basic bullets never lock/fire; red Eyegore HP 8 unchanged after 18 basic shots; 2B lure; 1O brazier shoot sets lit bit; 1A arches non-walkable.
- **Boss/cutscene**: 120→96/72/48/24/0 (5 hits); phase 1 at 72, phase 2 at 24; non-lethal hit suppresses auto-relock while held; after the B2 fix the full press/release fight fires 5 hits in consecutive cycles (9:59 harness; lead's own run: hits at frames 120/290/630/800/1140); DYING 120 + ENDING 1140 = 1260 frames; all 6 cutscene lines seen; FINISHED & isFinished; music scene 4 at finish; clone counts/phases. `chainCount` is reset to 0 by `triggerBossDefeat`, so use `getLockShots()` for boss assertions.
- **Opening narration**: 12 queue lines identical to pre-remake baseline; normalized sha256 `d5e23242cd14c64d1c831d4cc8f0ee57000a2c7565138fa39c1fccb27b4d5d69`.
- **Closing narration**: 5 pages present in `game.h::startCh3Epilogue()`; Ch4 opening unchanged; continuity resolved (D31).
- **Whole-game integration** (10:10–10:12 build, `--selftest`): **RESULT PASS** (exit 0) — Ch3 opening 12-page recap, INTRO, 1A explore, whole-game Ch3 save round-trip, boss defeat → mirror cutscene (snapshot at frame 620), closing narration, Mission Complete, NEXT CHAPTER → Ch4 narration; `chapter 3 state round-trips in Game::serializeAll: PASS`. `ch1-boss bytes=OK` after the Ch1Alien init fix (B11).
- **QA headless suite** (`tests/ch3_smoke.cpp`, T0–T11: room contract, intro, puzzles/locks, chests/shards, 1D Big Chest, damage/respawn, Prism Cannon, Mirror Bryssa, clone chain, save round-trips, full route 1A→FINISHED): **GREEN — 2830 passed / 0 failed, exit 0** (verified by verifier at 10:14; `Ch3 smoke: 2830 passed, 0 failed`, `PASS`; full critical path 1A→FINISHED in **12,071 frames** (budget 43,200), **12 autosave events** at frames 553/1834/2365/3208/3219/3377/4244/6225/6434/9677/9831/10810). Earlier 10:06/10:10 runs (2805/15, 2809/12) were QA bot/setup assumptions only (2B bot distance/back-off, T5 side Eyegores, T10 walkPath corner pillar, T11 1O splash shot count); qa-ch3 fixed them with door-zone avoidance, `getFacing` aiming and sidestep detours — **no game bugs** were found in that set (my independent 175+19 behaviour harness covers the same mechanics green).
- **Visual review** (10:05–10:10 art): 20 exploration rooms + intro + lock/beam/chain + 1N pre/drop + 1D skulls + 1O dark/lit + 2B/2C neutral tiles; boss sheets (intro/emerge/reveal/P1/P2 clones ECHO/P3 SHADOW/laser/beam); cutscene sheets (beats 0–6, all 6 lines, hand/reach/close-shatter/whiteout/afterglow/fade). 2B/2C candidate plates now neutral before stepping and hints softened (D33); 1N chest gated (violet eye glyph pre-clear → gold keyhole after clear → chest after tile). Final curated set (11 files, verified present): `art/readme/v1.3.1_ch3/{contact_all_rooms, room_1D_skulls, room_1N_drop, room_1O, chain_lock, lock_ready, boss_phase2_clones, boss_phase3_laser, cutscene_hand, cutscene_shatter, cutscene_sheet}.png` — referenced from README.

### 11.3 Findings & status

| ID | Severity | Finding | Evidence | Status |
|---|---|---|---|---|
| B1 | **Medium** | Standing in the trigger zone of any non-passable door froze the rest of `updateExplore` (`tryDoors` returned `true` for denied/cooldown branches and `if (tryDoors(...)) return;` skipped chest/attack/lock/bullets/enemies/pickups/hazards). Repro: enter 1J, walk to the sealed E door, hold Shift 120 f → 0 lock shots; Stalfos spawn delays never counted down; after walking off: 4 shots / 3 chains. | `ch3_glass_palace_explore.inc` `tryDoors` + `updateExplore`; harness | **FIXED** (lead 09:59; `tryDoors` returns true only after `enterRoom`, denied/cooldown/unlock-feedback return false, 2F `startBoss` kept). Re-verified: holding Shift 150 f at the sealed 1J E door fires 1 shot; rest of combat continues. |
| B2 | **Medium** | `suppressLock` release was missed during boss state 3 (84 f transition) / state 4 (24 f stagger) because `updateLock` isn't called there; a release during those windows wasn't registered and a re-press held into combat was dropped. Chain pending also wasn't cleared on release during the 22 f chain cooldown. | `ch3_glass_palace.h` update/updateLock; `boss.inc` state 3/4; reproduced twice in boss loop | **FIXED** (lead 09:59: `if (!shiftNow) { suppressLock = 0; lockChainPending = false; }` in `update()`). Re-verified: 5 hits in consecutive cycles (96/72/48/24/0), no "no shot" stalls; lead's press/release run: hits at frames 120/290/630/800/1140. |
| B3 | Low (QA) | `qaInvincible` was never decremented (`qaSetInvincible(frames)` permanent until `reset()`); `qaTeleportRoom` cleared enemies without resetting `ambushStarted`/`cleared`. | `ch3_glass_palace.h` QA hooks; harness 1J | **FIXED** (lead 09:59: `qaInvincible` decrements each update; `qaTeleportRoom` resets ambush state for 1J/1D when not cleared). |
| B4 | Low (data) | `Ch3PotDef.hidesSwitch` was documented as plate index but holds a pot-index marker (1A pot1=1/plate0; 1D pot1=1/plate0, pot3=3/plate1; 1F pot2=2/plate0; 2A pot2=2/plate0). Runtime only checks `>=0`; `PlateDef.potIndex` is the link. | `ch3_types.h:226`, `ch3_rooms.h` | **FIXED** (lead 09:59: contract comment now says marker; `potIndex` links). |
| B5 | Low (cosmetic) | 1N Bubbles spawned inside the central platform solid. | geom check; `ch3_rooms.h` 1N | **FIXED** (lead 09:59: moved to (350/450, 250/356), outside the dais). |
| B6 | Info | `chainCount` counts all auto re-acquisitions (incl. boss teleport/target-loss), not only kill chains; and it is reset to 0 by `triggerBossDefeat`. | audit2/boss logs | Documented; QA should assert chains on kill rooms (1J/1N/1O/2E) and use `getLockShots()` for the boss. |
| B7 | Info | 1D has 6 pots vs original 8; 1D side switches open upper+lower doors together; 1H push blocks omitted; 1L entry kept passable; 1O exits W/E; 2A arrival via E; 1C orbs horizontal; 1N chest drops on the guarded centre tile; 2B 4th Eyegore removed. | reference §9 D1–D30 | **DELIBERATE** (lead decisions, documented). |
| B8 | Info | Bubbles scatter on room clear in 1L as well as 1N (shared `onEnemyKilled` path); original Anti-Fairies persist in 1L. | `_explore.inc` onEnemyKilled/scatterBubbles | Minor; optional room guard. |
| B9 | Info | 1N `chestDropped` cannot be pre-triggered before clear: `updatePlatesExplore` skips 1N plates until `rs.cleared`; drop then fires when standing on the tile. | `_explore.inc` | Verified OK. |
| B10 | Info | 1H E 405 (pair 8) and 1E W 405 (pair 10) are `DL_OPEN` on the 1H/1E side while 1D's side stays sealed until its side switch (1D west opens 7+8, east opens 9+10); 1H E 205 / 1E W 205 are sealed both sides. Keeps 1H lower→1D lower (telepathy route) and 1E lower→1D lower passable in sequence-break runs. | `ch3_rooms.h`; geom pair checks; audit door tests | **FIXED/VERIFIED** (lead 09:59; harness: 1D W upper→1H p7 blocked until west switch; 1D W lower→1H p8 blocked until west switch; 1H→1J etc. all reachable). |
| B11 | **Medium (selftest)** | `--selftest` failed at `ch1-boss bytes=BAD` (one raw byte per alien at stride 126: 0x2B/0x87/0xA8 vs 0x01): `Ch1Alien::defeated` (and `behaviorData`) uninitialized in `Ch1AlienManager::spawnAlien`/`spawnAlienFromBoss` (`Ch1Alien a;` without init; Ch2Alien sets `defeated=false`). Stack garbage in the bool byte is written raw by `ioBool` at -O1, normalized to 0x01 on load → re-save differs; flaky (depends on stack garbage), currently reproducible. Pre-existing Ch1 latent bug, not Ch3. | `ch1/ch1_aliens.h:47,84`; hexdump + micro-test in audit | **FIXED** (lead 10:09: `a.defeated=false;` + zero `behaviorData[4]` in both spawn functions). Verified: clean rebuild + `--selftest` **RESULT PASS**, `ch1-boss bytes=OK` (10:10; lead ran twice). |
| B12 | Info (UX) | 2B/2C solutions were telegraphed by highlighted correct tiles + explicit hints; verifier suggested softening for fidelity. | tour/tour2 screenshots vs `ch3_rooms.h` | **ADOPTED** (lead 10:10): hints → "Four tiles. Three sentinels. One of them opens the way." / "The orbs roll faster up here. One glyph is true."; sealed-door prompts → "THE TRUE TILE/GLYPH OPENS THE WAY"; art-palace made candidate plates neutral (no pre-highlight); NW 2C glyph keeps a west-pointing arrow. Recorded as D33. |
| B13 | Info (QA test) | Initial `tests/ch3_smoke.cpp` runs (2805/15 at 10:06, 2809/12 at 10:10) failed only on QA bot/setup assumptions: 2B south-Eyegore kill (bot back-off stop distance), 1D/1N sleepers, T10 1D corner-pillar pathing, T11 expecting shots==enemies despite prism splash. No game bugs; verifier reproduced game-side behaviour by hand (basics kill Eyegores; 2B lure-and-step; 1J 4/3 chain). | QA logs + verifier `/tmp/ch3_audit` harnesses + messages | **FIXED** (qa-ch3, 10:11–10:13: door-zone avoidance, `getFacing`, sidestep detour; T10/T11 expectations). Final: **2830 passed / 0 failed**, full route 12,071 frames, 12 AUTO events. |
| B14 | Info (QA visual) | QA's 91-shot tour noted two cosmetic items: (a) door-denied floats used `doorDeniedCooldown = 42` vs 90 f `FloatingText` life → a second copy when camping in a door zone; (b) long side-door floats could clip at screen edges. | `art/readme/v1.3.1_ch3/README.txt`; `tryDoors`; QA tour shots | **FIXED** (lead 10:18, `ch3_glass_palace_explore.inc` 810 lines): all denied/feedback branches now `doorDeniedCooldown = 80`; `sealedDoorFloat()` short labels + `spawnDoorFloat()` x-clamp (long text stays in the bottom prompt bar). Residual cosmetic: ≤10 f float overlap only if camping >80 f; room-title toast (~90 f) can overlap event floats at teleport/entry (`ui_prompt_defeat_skulls`, `ui_prompt_open_bigchest`, `room_1D_skulls`) — accepted; clean frames at ~130 f. Verifier re-ran on the post-fix tree: build exit 0, selftest 71 PASS, smoke 2830/0, qa tour 91/exit 0. QA artifact `README.txt` was updated at 10:18 to record the 42→80 f fix under "FIXED AFTER INITIAL QA PASS" (no stale 42 f claim remains). |

### 11.4 Final freeze status (10:14–10:21) & residual notes

**Green:**
- Clean build (`clang++ -std=c++11 -O1 main.cpp`) — exit 0 (verifier, 10:13); lead reports zero warnings with `make`.
- `--selftest` — **RESULT: PASS**, exit 0, **71 checks** (70 `: PASS` + limiter PASS); includes Ch3 opening 12-page narration, INTRO, 1A, whole-game Ch3 save round-trip, boss defeat → mirror cutscene (snapshot at frame 620) → 5-page closing narration → Mission Complete → Ch4; `ch1-boss bytes=OK`; Ch3 5-scene audio rms `0.0329/0.0545/0.0750/0.0412/0.0324` + limiter PASS.
- `tests/ch3_smoke.cpp` — **PASS, 2830 passed / 0 failed**; T0–T11; full 1A→FINISHED route in 12,071 frames; 12 autosave events.
- Independent audit harnesses — geometry/graph 1,182 / 0; behaviour 175 / 0; focused 19 / 0.
- QA screenshots — 11 curated files + 5 contact sheets (`rooms`/`boss`/`cutscene`/`lock`/`ui`) + 91 `shots/` + `README.txt` (full shot list + QA findings + regen steps) + `shot_manifest.txt` + `make_contact_sheets.py` in `art/readme/v1.3.1_ch3/`; all README-referenced paths verified.
- **QA final report** (`art/readme/v1.3.1_ch3/README.txt`, delivered 10:18): `tests/ch3_smoke.cpp` **2830 passed / 0 failed**; `tests/ch3_qa.cpp` **91 shots (40 rooms / 9 boss / 18 cutscene / 9 lock / 15 UI), exit 0**; `--selftest` **71 PASS / 0 FAIL**; **no game bugs**, visual findings UX-only (sealed-door float clipping + cooldown → fixed 10:18, B14; room-title toast vs event floats → accepted). 2B/2C neutral plates, 1O dark→half→lit, cutscene beats 0–6, lock 0–119/beam/chain, HUD legibility all confirmed across the 91 captures.
- **Post-QA re-verify** (verifier, 10:20–10:21, after the 10:18 `explore.inc` fix + 10:17 `ch3_qa.cpp`): fresh build exit 0; `--selftest` 71 PASS; `tests/ch3_smoke.cpp` 2830 / 0 / exit 0; `tests/ch3_qa.cpp` 91 shots / exit 0. Scripts/artifacts unchanged in repo (verifier ran qa tour to /tmp).
- Opening narration baseline unchanged (12 lines, sha256 `d5e23242…d5d69`); closing narration 5 pages; Ch4 opening intact.
- Docs: `docs/CH3_EASTERN_PALACE_REFERENCE.md`, `docs/CH3_EASTERN_PALACE_REMAKE.md`, `README.md` (What's New v1.3.1 + Ch3 screenshots + controls + QA + structure), `DEVELOPMENT_LOG.md` (Ver 1.3.0 / 1.3.1 entries), `CLAUDE.md` (focus/fragile points/file map), `docs/CH3_OPENING_NARRATION_DRAFT.md` (v1.3.x resolution note), `docs/CH3_CH4_ROUGH_PLAN.md` (Ch3 superseded note).

**Residual notes (non-blocking, documented; QA's only open items were UX-only):**
- Door floats: all denied/feedback branches use `doorDeniedCooldown = 80`; camping in a door zone >80 f can still overlap the next float with the previous one for ≤10 f (cosmetic). `sealedDoorFloat()` short labels + `spawnDoorFloat()` x-clamp keep side-door prompts on-screen.
- Room-title toast (~90 f) can overlap event floats right at a teleport/entry moment (`ui_prompt_defeat_skulls`, `ui_prompt_open_bigchest`, `room_1D_skulls`); in-game accurate, clean frames at ~130 f. Related: the title card covers the top ~150 px for ~1.7 s and 1O's two lower Popos can reach the player while it is up (cosmetic).
- 1O's gilded key Eyegore is subtle in the dark until braziers are lit (art improved in final 1O shot; acceptable).
- Audio is verified by offline RMS/limiter checks and scene wiring, not by a human listening pass in this environment (the QA tour is headless and does not capture audio); a manual listen of the 5 Ch3 scenes and the 26 SFX is recommended.
- QA tour is module-level (800×600 module draw + floats + dialogue); Game-level opening narration (12 pages, untouched), closing narration (5 pages) and Mission Complete are verified by `--selftest` rather than screenshots. Boss phases II/III/laser staging uses `qaSetBossHp/qaSetBossPhase` after the real intro; lock/charge/fire, stagger, defeat, DYING and the 1140-frame cutscene run through the real state machine. Screenshots of dynamic moments are reproducible only with the same build.
- `voice/` was not regenerated: Ch3 opening 12 pages, Ch3 module dialogue and the 6 cutscene subtitle lines remain unvoiced (silent fallback; Ch3 subtitles are cinema subtitles, not narration).
- QA's `README.txt` was updated at 10:18 (42→80 f recorded under "FIXED AFTER INITIAL QA PASS"); all QA notes reflect the final tree.
- Ch3 is unreleased: README download remains v1.2.30; `--mknodes` still 34 Ch1/Ch2 nodes; `SAVE_FORMAT_VERSION=9` rejects v8 and older saves (v8 = Ch3 remake layout; v9 adds Map/Compass fields).

### 11.5 Art-upgrade round (13:50–14:35) — final verification

- **Scope**: 3渲2 diorama rework of all 21 rooms + 2F arena/cutscene; zero collision changes (verifier diffed `ch3_rooms.h`: only chandelier props + 1G/1K chest kinds + hints; visual-only prop moves at 13:51); `Ch3View` extended only with `hasMap/hasCompass` (v9). Full after-state record in `docs/CH3_ART_UPGRADE.md`; before-state audit + spec in `docs/CH3_ART_DIRECTION_AUDIT.md` (§A–§D, preview reviews §P/§Q/§R).
- **Independent verification**: 52-probe harness (`/tmp/ch3_audit2/art_probe`; `probe_before` old art vs `probe_f1` final art; 4 room sheets) — every solid reads raised/blocking 3D, every non-solid reads flush/pool/spectral/overhead; orphan stairs flush; 1A wreck barricade; 2B/2C centre pylon/altar + neutral plates + guard-chip identical; 1F chandelier gone; 1N decluttered; 1O 0-lit readable (contrast +8%, bright-pixel share +21% at same mean); 1L pools/tile; 2D benches; 1A/1L floor pools; 1H pad/pilasters; 1B posts. QA tour (final 196 shots) + `before_upgrade/` (180 old-art baseline) + `before_after_rooms.png` (28 pairs) / `before_after_affordance.png` (23 pairs); art-audit §Q/§R PASS.
- **Findings/dispositions** V-A1…V-A20 in `CH3_ART_UPGRADE.md` §4.4 (all resolved or accepted minor).
- **Perf** (QA bench default flags, final `perf_after.txt` 14:35): 11 exploration/boss scenarios avg **6.28–10.76 ms** — **all <12 ms** (1A 10.76, 1O 10.07, 2F boss 9.77, 1D 9.01); **`2F_cutscene_500` 13.93 avg / 14.06 p95 → SLOW, documented non-action residual** (beats 3–4 hand/reach; runs 13.46–14.24; full-1140f avg 11.45 ms; art-cinema bench); `map_overlay_2B` **11.07 / 11.35 → PASS** (2B base 6.49 + overlay ≈4.6; frozen gameplay). `perf_compare.txt` 14:36: only cutscene SLOW.
- **Warnings**: `make` 0 warnings; `-Wall -Wextra` **10** total (ch3 art 0, cinema 0; ch3 logic 3 pre-existing; ch2 5; game.h 2; baseline old tree 11).
- **Residual notes**: cutscene frame-500 ≈14 ms; map overlay ≈12.0 ms (frozen); 2F corner plinth ~16 px strip; 1N cleared-tile banner/pill transient; `1O`/`10` font ambiguity; `TO 2F FROM 1O` plate; duplicate "FROM 1O"; legend tight; hidden-switch/key-urn idle tells (D34) deliberate; 1A wreck overhang; audio/voice not listened/regenerated.

### 11.6 Map/Compass round (14:11–14:36) — final verification

- **Scope**: D35 dual reward (1G Map+Shard 1, 1K Compass+Shard 2; 4-shard economy preserved), save **v9** (`hasMap/hasCompass/mapOpen` + `SAVE_FORMAT_VERSION 9`), TAB/M/E map overlay, no-map toast (29 chars), prompts (`[E] OPEN CHEST - PALACE MAP + SHARD` / `COMPASS + SHARD`, `BIG KEY REQUIRED - PRISM CANNON`), 1D counter `DEFEAT THE SKULLS - N LEFT`, 2B/2C fallback suppression after solve; `ch3/ch3_map.h` (compute/drawMap/drawHud); `Ch3GlassPalace::fillMapModel` + `Ch3GlassPalace::draw` overlay/HUD + ping-on-entry; `enterRoom` ping semantics. Details: `docs/CH3_MAP_COMPASS.md`.
- **Logic audit** (independent `map_audit.cpp`): **48/48 PASS** — priority 1G→1K→key sources only while `smallKeys <` unopened key doors (5,22)→1N→1D→1C→1P→2F; marks/kinds (CHEST_MAP/CHEST_COMPASS + ownership gating); nearest key room; 1N tile→chest; in-room labels/points (1G 560,168 `PALACE MAP`; 1K 400,164 `COMPASS`; 1M 580,220; 1O 400,170); DYING→GM_CLEAR; 2B/2C never marked/targeted; late 2B→2F door-level only; static grep: no plate/correct/trap reads. QA real-state assertions cover 1G→1K→…→2F, 1N→1D→2F, ping on real 1O→1P, TAB/E/M, freeze, 2F gating, mapOpen save round-trip.
- **QA**: 196 shots (103 tour + 93 affordance; +12 map/compass), **180/180 checks**, exit 0; `map_contact.png`; `aff_*` idle/near/pressed/trap unchanged with map/compass owned; 1O dark<lit luminance assertion.
- **Visual**: overlay clean (opaque; no HUD/float/dialogue bleed), 21-room 1F+2F layout, visited/unknown/cleared/current/target, door/lock badges (open/small/big/sealed/one-way/ambush/boss), map-only banner, compass target banner/path/wayfinder card/rose/needle, HUD chips `[TAB] MAP` + target code in reserved band, door wayfinder at real doors, in-room objective ring, ping toast bottom-centre, no-map toast, 2F boss disables overlay/chips; minor notes (1O/10 font, TO 2F plate, duplicate FROM 1O, legend tight) non-blocking.
- **Perf**: `map_overlay_2B` **11.07 avg / 11.35 p95 / 12.85 max** (PASS, frozen gameplay; 2B base 6.49 + overlay ≈4.6; was 15.40 before final trim); `compass_hud_2A` 7.08; `1G_chart` 6.70; `1K_compass` 6.55.
- **Gates**: `make` 0 warnings; `-Wall -Wextra` 10; `--selftest` 71 PASS; `ch3_smoke` **3201 / 0**; `ch4_smoke` PASS; `--mknodes` 34 ok; save v9 round-trips.

---

## 12. Changelog

- 2026-12-15 (initial): created. Reference doc created and updated with lead decisions (D1–D32). Headless audit #1/#2 run; findings B1–B6 reported to lead. Closing narration 5-page continuity recorded.
- 2026-12-15 (audit round 2, 10:00): lead fixed B1–B5 + pair 8/10 openness. Re-verified on the 09:59 tree: geom 1182/0, audit 175/0, audit2 19/0. Full build still pending on ch3_art.h; QA tests/screenshots pending. Add B10 (pair 8/10).
- 2026-12-15 (audit round 3, 10:12): full build green; `--selftest` PASS after B11 (Ch1Alien init) fix; 2B/2C hints softened + neutral candidate tiles (D33/B12); art/cinema final; visual review done; QA suite mid-fix (all failures QA bot/setup); screenshots pending under `art/readme/v1.3.1_ch3/`. Docs: reference + REMake updated; README/log/CLAUDE drafts prepared.
- 2026-12-15 (freeze, 10:14–10:15): `tests/ch3_smoke.cpp` GREEN (2830/0, 12,071-frame route, 12 AUTO events); `tests/ch3_qa.cpp` tour 91 shots exit 0 → 5 contact sheets + 91 `shots/` + manifest + 11 curated shots in `art/readme/v1.3.1_ch3/`; selftest 71 PASS re-verified; README (What's New v1.3.1 + Ch3 screenshots + controls + QA + structure), DEVELOPMENT_LOG (Ver 1.3.0 / 1.3.1), CLAUDE (focus/fragile/file map), plus resolution notes in `CH3_OPENING_NARRATION_DRAFT.md` and `CH3_CH4_ROUGH_PLAN.md` applied.
- 2026-12-15 (post-QA UX + QA final report, 10:18–10:19): `sealedDoorFloat()` short labels + `spawnDoorFloat()` x-clamp so side-door prompts never clip; `doorDeniedCooldown` unified to 80 f on every denied/feedback branch (was 42 f on ambush/one-way/small-key/big-key) so a held prompt cannot double-stack with its 90 f FloatingText lifetime (B14). Rebuilt, `--selftest` PASS, `tests/ch3_smoke.cpp` 2830/0, `tests/ch3_qa.cpp` 91 shots exit 0. **QA final report received (`README.txt`): no game bugs; all open items UX-only; 91-shot tour + 5 contact sheets + `shots/` + `README.txt` landed.**
- 2026-12-15 (final re-verify, 10:20–10:21): verifier rebuilt on the 10:18 `explore.inc` + 10:17 `ch3_qa.cpp`: build exit 0, `--selftest` 71 PASS, smoke 2830/0, qa tour 91/exit 0. README/DEVLOG/CLAUDE/REMake/Reference synced to 5 contact sheets + `shots/` + `README.txt`. Only cosmetic notes remain (≤10 f door-float overlap if camping >80 f; title toast vs event floats at entry). Final tree frozen.
- 2026-12-15 (art-upgrade round, 13:50–14:35): user feedback on weak volume/depth + unclear interactables + misleading obstacles → 3渲2 diorama art rework (`ch3_art.h`/`ch3_paint.h`/`ch3_cinema.h`), collision↔visual grammar, semantic colour + in-world keycap/label cues, 2B/2C neutrality preserved, 1O 0-lit readability; before-state audit `docs/CH3_ART_DIRECTION_AUDIT.md`; after-state `docs/CH3_ART_UPGRADE.md`; visual-only prop moves in `ch3_rooms.h` (1L floor pools, 1H wall pilasters, 1B bollards, chandelier trims); D34 added; prompt wording round by lead (`[SPACE] LIGHT THE BRAZIERS - N / 4`, `[E] OPEN CHEST - ENERGY SHARD`, 1N/1B/DEFEAT... texts, `Game::drawFloatingTexts` x-clamp, `collectShard` float, prism `whiteFlash` 55→18). See `CH3_ART_UPGRADE.md` §8–§9 for the measured gates/perf/residuals.
- 2026-12-15 (Map/Compass round, 14:11–14:50): user requirement → restore Map (1G) + Compass (1K); lead logic/save **v9**; dual reward D35; `ch3_map.h`; prompts `[E] OPEN CHEST - PALACE MAP`/`- COMPASS`; 1D counter `DEFEAT THE SKULLS - N LEFT`; 2B/2C fallback hints suppressed after solve; QA adds map/compass coverage; this doc + Reference + README/DEVLOG/CLAUDE + `docs/CH3_MAP_COMPASS.md`; audit results in §11.6.
- 2026-12-15 (final verifier freeze, 14:36): **FROZEN** (`ch3_map.h` 14:34 sha256 `465c642241ce4d30…`; QA artifacts 14:35–14:36). `make -B` 0 warnings; `-Wall -Wextra` 10 (ch3 art 0, cinema 0; ch3 logic 3 pre-existing; ch2 5; game 2); `--selftest` **71 PASS**; `ch3_smoke` **3201/0**; `ch4_smoke` PASS; `--mknodes` **34 ok**; QA tour **196 shots (rooms 40/boss 9/cutscene 18/lock 9/ui 15/affordance 93/map 12), 180/180 checks, exit 0**; save **v9** (`SAVE_FORMAT_VERSION 9`, `10301`); perf: exploration/boss 6.28–10.76 ms (<12), **cutscene_500 13.93 SLOW (non-action residual)**, map_overlay 11.07 PASS; independent `map_audit` 48/48 + 52 room probes + `before_upgrade/` 180-shot baseline. Docs: `CH3_ART_UPGRADE.md`, `CH3_MAP_COMPASS.md`, Reference (D34/D35), REMake, README, DEVELOPMENT_LOG, CLAUDE all synced. Residuals as listed in §11.5/§11.6 and `CH3_ART_UPGRADE.md` §9.
- 2026-12-15 (v1.3.1 release, 16:51–17:02): development log reorganized (Ch2 → 1.2.31; Ch3 remake → 1.3.0; art + Map/Compass → 1.3.1), source bumped to `Ver 1.3.1` / `SAVE_GAME_VERSION 10301`, README/CLAUDE/docs synced, QA artifacts moved to `art/readme/v1.3.1_ch3/`; **v1.3.1 released on GitHub** — tag `v1.3.1` → commit `886aaf7`, asset `Huntress.Echoes.from.the.Well.ver1.3.1.zip` (25,166,285 bytes, SHA-256 `a632849ed7fdf8dab8e4d1ffbeb87b96f8160fc86aec0316dd5af3881dc47ac5`); packaged `.app` and unpacked zip pass `--selftest`; lead re-ran `make -B` (0 warnings), `--selftest` (71 PASS), `ch3_smoke` (3201/0), `ch4_smoke` PASS, `ch3_qa` (196 shots / 180 checks / exit 0), `--mknodes` 34 ok.
