# Chapter 3 — Palace Map & Compass (v1.3.1 release, D35; logic unchanged in v1.3.2 — Cold Glass restyle in §12.7)

> **Status**: design + audit record for the Map/Compass round of the v1.3.0/v1.3.1 Ch3 remake (2026-12-15). **v1.3.2 (released 2026-12-26; 1A/1B redesign 2026-12-17)**: 1A/1B redesigned (great mirror / crystal puzzle) — **Map/Compass layout, priority, neutrality and 1G/1K dual reward are unchanged**; the save format moves to **v10** (appends `mirrors`/`crystals`) and pair 1/2 sealed hints changed; the final 2026-12-26 Cold Glass round re-palettes the overlay only (cold tactical glass, 3-row scale-2 legend, `[YOU]` chip in the tile header row) — see **§12** (final state §12.7). Restores ALttP Eastern Palace's **Map (1G)** and **Compass (1K)** as functional items while preserving the rebuild's 4-shard economy via **dual reward (D35)**.
> **Owner**: implementation by lead + map-compass + art-palace; logic/data/UI audited by ch3-verifier; QA coverage by qa-ch3; QA artifacts under `art/readme/v1.3.1_ch3/`.
> **Companion documents**: `docs/CH3_EASTERN_PALACE_REMAKE.md` (overall remake design + audit; §11.7 = v1.3.2), `docs/CH3_EASTERN_PALACE_REFERENCE.md` (ALttP fidelity matrix; D35/D36 in §9), `docs/CH3_ART_UPGRADE.md` (art round; chest emblems, HUD safe zones, cue language; §11 = v1.3.2 1A/1B), `docs/CH3_1A_1B_REDESIGN.md` (v1.3.2 1A/1B).
> **中文摘要**：本文档说明第三章最终版恢复的 **宫殿地图（1G）** 与 **罗盘（1K）**：双奖励（D35，道具+碎片，4 碎片体系不变）、TAB/M 地图覆盖层（21 房/门锁/已访问/当前房）、罗盘目标优先级与 HUD/世界指引/进房提示、2B/2C 中立性保证、HUD 安全区、存档 v9、测试与审计证据。

---

## 0. TL;DR

- **Requirement** (user, 2026-12-15): the original Map (1G) and Compass (1K) must be restored to their chests **and** be functional — the remake had previously turned both into plain Energy Trigger Shards.
- **Resolution (D35)**: 1G chest = **Palace Map + Shard 1** (`CHEST_MAP`), 1K chest = **Compass + Shard 2** (`CHEST_COMPASS`). Dual reward keeps the 4-shard system (Shards 0–3 at 1C/1G/1K/1P) and the energy/health reward curve unchanged, while restoring both original items. 1D Prism Cannon and 1N Big Key are untouched.
- **Map**: **TAB / M** opens a full-screen 21-room overlay (1F 1A–1P, no 1I + 2F 2A–2F) showing visited/current rooms, every door and its lock state, a legend, and — once the Compass is held — the current objective, target marker, suggested path and compass rose. `E` also closes. Exploration only; gameplay is frozen while open.
- **Compass**: objective guidance layer — top-band HUD chips, room-level in-world wayfinder, room-entry ping toast, plus the map's objective/path/target/rose layer. Priority: 1G Map → 1K Compass → key sources **only** while `smallKeys` < unopened key doors (pairs 5, 22) → 1N Big Key → 1D Prism Cannon → 1C Shard 0 → 1P Shard 3 → 2F boss (no optional remaining-key target step; 1M/1O marks stay on the map until picked).
- **Neutrality**: the compass and map **never** inspect or mark 2B/2C candidate plates (D33 preserved). Targets are rooms/doors/objective coordinates only.
- **Save**: `SAVE_FORMAT_VERSION = 9`, `SAVE_GAME_VERSION = 10301` in the **v1.3.1 release**; `hasMap`, `hasCompass`, `mapOpen` added to `Ch3GlassPalace::visit()`; v8 and older rejected. **v1.3.2: v10 / 10302** (adds `mirrors`, `crystals` after `rooms`; v9 and older rejected — §12).
- **Evidence (v1.3.1 release; v1.3.2 re-verification in §12.5 — all green on frozen tree)**: `--selftest` **71 PASS**; `tests/ch3_smoke.cpp` **3201 passed / 0 failed** (map/compass contract, dual reward, TAB/E/M, freeze, gating, save v9 round-trip); `tests/ch3_qa.cpp` **196 shots, 180/180 checks, exit 0** (`map_contact.png` + 12 `map_*` shots); independent matrix **48/48 PASS** (`/tmp/ch3_audit2/map_audit.cpp`); `make` 0 warnings; details §9.4.

---

## 1. Items & rewards

### 1.1 Acquisition table

| Item | Chest | Prompts | Grants (in order) |
|---|---|---|---|
| **Palace Map** | 1G THE CHART ROOM, `CHEST_MAP` at (560,168) | bottom `[E] OPEN CHEST - PALACE MAP + SHARD`; in-world badge `[E] OPEN - PALACE MAP`; chest draws a map-scroll emblem | 1) `collectShard(1)` → `+2 HP`, invuln 24 f, bullet clear, stun 90 f, white flash, shake, shard-pulse VFX, `sndShard`/`sndShardPulse`, float `ENERGY TRIGGER SHARD`, `RESONANCE` counter, autosave; 2) `hasMap = true`, `itemFlash = 70`, `sndItemFanfare()`, float `PALACE MAP` at chest − 64 px, 2-line dialogue, `sndBryssaTalk()`, `autoSaveRequest = true` |
| **Compass** | 1K THE COMPASS CHAMBER, `CHEST_COMPASS` at (400,164) | bottom `[E] OPEN CHEST - COMPASS + SHARD`; in-world badge `[E] OPEN - COMPASS`; chest draws a compass-rose emblem | 1) `collectShard(2)` (same shard effects); 2) `hasCompass = true`, `itemFlash = 70`, `sndItemFanfare()`, float `COMPASS`, 2-line dialogue (2nd line depends on `hasMap`), `sndBryssaTalk()`, `autoSaveRequest = true` |
| Shard 0 | 1C (682,354) | `[E] OPEN CHEST - ENERGY SHARD` | `collectShard(0)` only (unchanged) |
| Shard 3 | 1P (400,326) floor pickup | `ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN` | floor shard only (unchanged) |
| Prism Cannon | 1D Big Chest (400,300) | `BIG KEY REQUIRED - PRISM CANNON` / `DEFEAT THE SKULLS - N LEFT` / `[E] OPEN THE BIG CHEST - PRISM CANNON` | `hasCannon` (unchanged) |
| Big Key | 1N dropped chest (400,300) | `[E] CLAIM THE BIG KEY` | `bigKey` (unchanged) |

Room hints updated with the restoration: 1G → "Star charts of a palace that should not exist. **The map waits above.**"; 1K → "An astrolabe of black glass turns above the **compass**."

### 1.2 Dialogue

- **Map**: `Bryssa: "The palace map. Every hall, every lock."` / `"Press TAB to open it."`
- **Compass**: `Bryssa: "A compass. It points to what the palace still hides."` / second line:
  - with Map: `"Open the map with TAB - the needle shows the way."`
  - without Map: `"The chart room holds the map. The needle works without it."`
- The dialogue system freezes gameplay while the 2 lines play; map cannot be opened during dialogue.

### 1.3 Dual-reward rationale (D35)

The rebuild's 4-shard system (`SHARD_COUNT = 4`: 1C/1G/1K/1P → Shards 0/1/2/3) is part of the v1.3.0 "Energy Trigger Shard" design (`collectShard` = +2 HP, purge, stun, resonance 4/4). Turning the original Map/Compass chests into plain shards satisfied that system but contradicted the original dungeon's item identity. **Dual reward** resolves both: the chests grant the original item **and** their shard, so:

- the original Map/Compass are restored (fidelity + the user requirement);
- the 4-shard total, shard indices, `RESONANCE 4 / 4`, HP economy and autosave cadence are unchanged;
- 1C/1P remain shard-only; 1D/1N remain cannon/big key;
- no progression gate depends on the 4 shards (2F still opens via keys, as in the original), so giving both at once cannot break progression or key order.

Recorded as **D35** in `docs/CH3_EASTERN_PALACE_REFERENCE.md` §9.

---

## 2. Controls & state machine

### 2.1 Controls

| Input | Context | Behaviour |
|---|---|---|
| **TAB** or **M** | Exploration, map owned | Toggle map overlay open/closed (edge-triggered; `mapKeyPrev`/`mapMPrev`). While open, also closes. |
| **E** | Map open | Closes the map (edge-triggered). |
| **TAB / M** | Exploration, map **not** owned | `NO MAP - CHART ROOM HOLDS IT` float + `sndDoorDenied()`; 80-frame cooldown (`mapDeniedCooldown`). |
| **TAB / M** | Intro / Boss / DYING / ENDING / FINISHED / dialogue | Ignored. |

### 2.2 Opening / closing (verified sequence)

- **Open**: requires `phase == PH_EXPLORE`, `hasMap`, `!dialogueActive`, edge on TAB/M. Sets `mapOpen = true`, clears `mapPingTimer/mapPingRoom`, raises `basicCooldown ≥ 4` and `lockCooldown ≥ 6` (so no shot/lock fires on the closing frame), clears lock (`clearLock`), `lockHeldPrev=false`, `interactWas=E`, clears floating texts (`ft.clear()`), plays `sndMirrorRipple()`.
- **While open**: `animTimer++` and `mapPingTimer` decrement only; **all gameplay is frozen** — no movement/fire/lock, no enemy/bullet/hazard updates, no room timers, no pickups, no prompt/cue badges, no floats; E is consumed for closing (`interactWas` kept in sync so closing does not re-trigger an interaction); `lockHeldPrev` cleared.
- **Close**: `mapOpen = false`, `basicCooldown ≥ 6`, `clearLock()`, `lockCooldown ≥ 4`, `sndPlate()`. (A short guard prevents accidental fire/lock on the closing frame.)
- **Forced close**: `phase != PH_EXPLORE` closes the map on entry (e.g. stepping into 2F boss / teleport / intro); `startBoss()` / death respawn / `reset()` also clear `mapOpen`; `lastPingRoom` resets to the new room (2F / `rid`).
- **Dialogue**: opening is blocked while `dialogueActive`; a dialogue queued inside a chest open cannot be interrupted by TAB.
- **Map ownership**: `hasMap` gates opening; `hasCompass` only adds guidance layers (map objectives/path/target/rose + HUD/wayfinder/ping). A compass-only run can still navigate via HUD/wayfinder; a map-only run gets rooms/doors/locks without objectives/path.

### 2.3 Save/load semantics

- `hasMap`, `hasCompass`, `mapOpen` are saved in `visit()` (v9). Transient input edges (`mapKeyPrev`, `mapMPrev`, `mapEPrev`), `mapDeniedCooldown`, `mapPingTimer`, `mapPingRoom` are **not** saved; on load they reset, `lastPingRoom = roomId`, and `mapOpen` is forced closed if `phase != PH_EXPLORE`.
- Saving while the map is open is not possible through normal play (ESC/pause is Game-level; the map freezes gameplay but the Game pause menu still works — if a save is made while `mapOpen`, the flag is stored and the map reopens on load if still in exploration). QA covers `mapOpen` round-trip via the save hooks.

---

## 3. Map overlay

Implemented header-only in **`ch3/ch3_map.h`** (namespace `ch3map`):

| API | Role |
|---|---|
| `compute(Model&)` | Deterministic objective/target/path/marks/ping derivation from view + room states + items. Never reads plates. |
| `drawMap(r, font, m)` | Full 800×600 map overlay (own scrim; opaque enough to replace room+HUD). Called after `ch3art::drawGame` when `mapOpen`. |
| `drawHud(r, font, m)` | Compass top-band chips + in-world wayfinder + room ping toast; called after `ch3art::drawGame` in exploration only. |

**Model inputs** (filled from existing state, no extra save fields): `view` (`Ch3View`: `roomId`, `roomState`, `openLocks`, `smallKeys`, `bigKey`, `shardMask`, `hasCannon`, `hasMap`, `hasCompass`, `phase`, `boss` state), `states[]` (`Ch3RoomState` per room: visited/cleared/chestOpened/chestDropped/ambushStarted/...), `hasMap`, `hasCompass`, `bossDefeated`, `pingTimer`; `compute()` also OR-falls back to `view->hasMap/hasCompass` and `boss->defeated || phase >= PH_DYING`.

### 3.1 Layout & content

- **21 rooms**: 1F `1A`–`1P` (no `1I`) + 2F `2A`–`2F`, arranged to reflect the real door graph; 2F shown as the boss floor (2F room at top; `2E`/`2D` chain below).
- **Room states**: unknown/unvisited (dim outline, no name), visited (name + known doors), current (accent ring/highlight + player marker), cleared flag/puzzle marks where relevant.
- **Doors**: every pair drawn on the side it exists; state derived from `openLocks` / door rules: **open**, **small-key lock** (pair 5/22), **big-key lock** (pair 17 + 1D Big Chest), **sealed** (puzzle/clear/ambush gates: pairs 1/2/14/18/20/23/24/25/26/27 etc.), **one-way** (pair 15, 1H→1K), **ambush** (pair 16), **boss** (2F south pair 27).
- **Legend** + title + close hint (`TAB / M / E`).
- **Compass layer** (only when `hasCompass`): objective chip (current target room + short label), target marker on the target room/objective, suggested path through open doors, compass rose, and current-room marker.
- **Map-only**: rooms/doors/locks/current/visited + legend + close hint; no objectives/path/marks/rose.

**Verified layout & content (800×600, final):**

- **Outer frame**: cut-corner obsidian glass panel (x≈44..756, y≈28..572) over an opaque backdrop ("deep radial wash + corner accents", no HUD bleed-through); rose-gold fittings; title **THE GLASS PALACE** + **PALACE MAP** + `EASTERN PALACE` chip, compass emblem at top-left; close hint **`TAB / M / E  CLOSE`** top-right.
- **Status row** (under title): `ROOMS N/21`, `KEYS n/2`, `BIG KEY` (owned/empty), `SHARDS n/4` (filled/empty diamonds), `PRISM CANNON`, `MAP`, `COMPASS`, `CLEARED n/21`.
- **Banner**: without compass **"COMPASS WILL MARK WHAT REMAINS."**; with compass **"COMPASS TARGET <room> · <name>"** + step count (`N STEPS` / `1 STEP`).
- **1F panel** (x≈48..568, y≈130..516, header `1F LOWER PALACE  n/15 ROOMS`): 5-column grid: row1 `1K`, **`TO 2F FROM 1O`** portal plate, `1O`, `1P`, `1F`; row2 `1J`, `1H`, `1D`, `1E`, `1G`; row3 `1N`, `1C`, `1L`, `1M`; row4 `1B`, `1A` — 15 rooms + the 2F stairs/portal plate (pair 22, labelled from 1O). Unknown rooms show code + `?` + visited `_ _ _`; visited rooms show code + wrapped name; cleared rooms get a green ✓; current room gets `YOU` badge + amber frame; target room gets an amber target ring.
- **2F panel** (x≈578..752, y≈130..516, header `2F UPPER PALACE  n/6 ROOMS`): `2A`..`2F`; `2A` shows `FROM 1O`; bottom note `2A REACHED FROM 1O`; 2F shows boss mark.
- **Corridors**: one route per door pair with state-coloured line + badge: **open** (cyan), **small-key lock** (gold key), **big-key lock** (gold big key), **sealed** (blue-grey lock), **one-way** (violet arrow, pair 15), **ambush** (crimson), **boss seal** (crimson, pair 27); the `TO 2F FROM 1O` plate carries the pair-22 small-key lock.
- **Compass extra layer** (only with `hasCompass`): target ring + target banner, BFS path thread through the route rooms (`PATH …`), wayfinder card **ACTIVE** (`target room`, `NEXT …`, `PATH 2E→2F`), compass card with rose + needle + `TARGET <room>`, and target-room marks. Without compass: wayfinder card `OFFLINE` / "NO COMPASS — TREASURE MARKS OFFLINE", compass card `NO COMPASS OFFLINE`, legend target/path dimmed.
- **Legend** (bottom): `DOORS: OPEN / SMALL KEY / BIG KEY / SEALED / ONE-WAY / AMBUSH / BOSS SEAL / YOUR ROOM / CLEARED`; `MARKS: SHARD CHEST / PALACE MAP / COMPASS / BIG KEY / PRISM CANNON / SMALL KEY / FLOOR SHARD / BOSS / PATH / TARGET`; footer `CHART OF THE LOWER AND UPPER PALACES · 21 CHAMBERS`.
- **Ping/arrival**: entering any room with a remaining objective mark triggers the room ping toast (see §4).
- **2B/2C**: drawn as ordinary rooms; no plate/tile glyphs, no objective rings.

*Colours: amber/gold = objective/target; cyan/silver = structure/known/open; crimson = seal/hazard/immune; violet = one-way/echo; rose-gold = fittings.*

---

## 4. Compass HUD, wayfinder & ping

**Verified HUD & in-world guidance (final):**

- **Left chip** (`hasMap`): `[TAB] MAP` plaque at **x 62..148, y 60..82** (TAB keycap + `MAP` + map-scroll icon). Sits below the top bar (y ≤ 50) in the plain proscenium band.
- **Right chip** (`hasCompass`): compass plaque at **x 644..738, y 60..82** — rose + needle + target room code (`1G`/`1M`/`2F` …) in gold; `HERE` (gold, glow) when the current room is the target; `CLEAR` (cyan) when nothing remains. Does not touch the `PRISM CANNON` panel (y 6..48) or the centre room title.
- **In-world wayfinder**:
  - **GM_DOOR** (target in another room): gold marching chevrons pointing at the first door of the route + a `⟨target code⟩` pill, anchored at the guide point of the first door on the current room's shortest path (N door: y≈108; S: y≈516; W: x≈82; E: x≈718; nudged inward, clamped to playable region). Route uses the static room graph (permanent one-way/boss blocks excluded; key/mechanism locks stay traversable so the compass routes you *to* the door that must be opened).
  - **GM_ROOM** (objective in current room): in-room hover ring at the objective point + label pill (`PALACE MAP` 1G chest 560,168; `COMPASS` 1K chest 400,164; `BIG KEY` 1N tile 400,370 or chest 400,300; `PRISM CANNON` 1D chest; `SMALL KEY` 1M urn 580,220 / 1O bearer 400,170 or dropped key; `SHARD` 1C chest / 1P floor shard; `BOSS` 2F 400,300). Nudged away from the player so it never sits on her.
  - Hidden when: no Compass, map open, dialogue blocked/active, intro/boss/DYING/ENDING/FINISHED, death fade/room fade; the door pill/flip logic avoids the player.
- **Room ping toast**: when the player enters a room whose `markMask[roomId] != 0` (i.e., any remaining objective in that room — not only the top target), `mapPingTimer = 90`, `mapPingRoom = roomId`, `sndPlate()`, and a compact glass pill appears bottom-centre (y≈532..556, clear of the room-title toast at y≈91..153, the prompt plate y≈568+ and the controls row y≈574+): `COMPASS: THE PALACE MAP IS HERE` / `THE COMPASS IS HERE` / `THE BIG KEY IS HERE` / `THE PRISM CANNON IS HERE` / `A SHARD CHEST IS HERE` / `A SMALL KEY IS HERE` / `A FLOOR SHARD IS HERE` / `BOSS BEYOND` (2A+ while target 2F) / `THE MIRROR AWAITS` (2F) / `TREASURE IN THIS ROOM`.
- **Ping rules**: `enterRoom` (real door) resets `lastPingRoom = -1`, so the first entry pings if the room has a mark; `qaTeleportRoom` intentionally sets `lastPingRoom = rid` (staged screenshots stay quiet; QA tests ping via a real door walk or `qaResetPingRoom`/`qaSetCompassPing`).
- **Map-only vs compass-only**: map-only = overlay with rooms/doors/locks/current/visited + legend (no objectives/path/marks/rose); compass-only = HUD chips + wayfinder + ping (no overlay); both = overlay with objectives/path/target/rose + HUD/wayfinder/ping.
- **Colour semantics**: amber/gold = objective/ready; cyan/silver = structure/known; crimson = seal/hazard/immune; violet = one-way/echo; rose-gold = fittings — same contract as the art round (`CH3_ART_UPGRADE.md` §2).
- **2F / boss / cutscene**: `Ch3GlassPalace::draw` only calls `drawHud`/`drawMap` in `PH_EXPLORE`, so boss/DYING/ENDING/FINISHED show no map chips or wayfinder; TAB is ignored in those phases (`mapOpen` forced closed).

---

## 5. Objective priority (`compute()`)

Ordered from highest priority; first applicable target wins. Recomputed from current state (each frame / on state change); targets are **rooms/doors/objective coordinates**, never tiles in 2B/2C.

| # | Target | Condition | Notes |
|---|---|---|---|
| 1 | **1G — Palace Map** | `!hasMap` and 1G not opened | First objective; the chart room is reachable once 1F's centre urn opens pair 14. Even if the player sequence-breaks elsewhere, the Map stays top priority until taken. |
| 2 | **1K — Compass** | `hasMap && !hasCompass` | Second objective (the compass is on the 2F-bound route via 1H→1J→1K). |
| 3 | **Key sources** (1M key urn / 1O key Eyegore) | `smallKeys <` unopened Small-Key doors among pairs **5** (1C↔1L) and **22** (1O↔2A) | Nearest key room by BFS distance from the current room (1M / 1O with `keyPicked == false`). **Only here** are key sources targeted: leftover keys never override the main objectives (optional-key target step removed). |
| 4 | **1N — Big Key** | Map + Compass done; no small-key shortage; `!bigKey` | Target 1N (clear + tile → chest drop → Big Key). |
| 5 | **1D — Prism Cannon** | `bigKey && !hasCannon` | Big Chest requires Big Key + skull ambush; target 1D. |
| 6 | **1C — Shard 0** | optional collectible not yet taken | `shardMask` bit 0 clear; chest unopened. |
| 7 | **1P — Shard 3** | optional collectible not yet taken | `shardMask` bit 3 clear. |
| 8 | **2F — Boss** | all above done (or no other objective) | 2F Mirror Bryssa; once `bossDefeated` / `phase ≥ PH_DYING`, no target (`GM_CLEAR`). |

Special rules:

- **1N tile**: the target/marker for 1N only points at the tile when `cleared && !chestDropped`; the chest is hidden until dropped; once `chestDropped`/opened the objective advances.
- **1G/1K chests**: opened flags are `chestOpened` in `rooms[]`; taking them sets `hasMap`/`hasCompass` and increments `shardCount`/`shardMask` (dual reward). The compass second dialogue line reacts to `hasMap` at pickup time.
- **Sequence breaks**: if the player takes 1K before 1G (possible: 1G is optional), `hasCompass` alone enables the compass layer (no overlay until Map is taken); priority 1 still points at 1G while `!hasMap` (`MK_MAP` active). If a key is skipped while a key door is still closed, priority 3 keeps the nearest key source as target (`smallKeys < remainingKeyDoors`); once keys suffice, the compass moves on to 1N/1D/shards/2F. Opening a 1G/1K chest clears its mark (`chestOpened`), and ownership gating (`!hasMap` / `!hasCompass`) also clears it when the item is granted by hooks, so synthetic QA flag staging stays consistent.
- **2F** is only targeted once earlier goals are resolved; entering 2F forces `mapOpen=false` and hides HUD/wayfinder (boss/cutscene takes over).
- **2B/2C**: never appear as targets; `compute()` never inspects `plates[]` or `correct` (see §6).

*(Authoritative implementation: `ch3map::compute()` in `ch3/ch3_map.h`. Independent verification: `/tmp/ch3_audit2/map_audit.cpp` — 48/48 checks; QA tour real-state assertions in `tests/ch3_qa.cpp`; lead's `map_logic_test` 43/43. See §9.4.)*

---

## 6. 2B/2C neutrality guarantee (D33 preserved)

Non-negotiable rule (D33): the four 2B candidate plates and three 2C candidate plates must remain indistinguishable in idle state; no pre-highlight of the correct/trap tile.

Guarantees of the Map/Compass round:

1. **`compute()` never reads plates** (`correct`, `trap`, `pressed`) and never inspects 2B/2C candidate geometry.
2. **No objective room exists in 2B/2C** — the objective set is {1G, 1K, 1M/1O, 1N, 1D, 1C, 1P, 2F}; 2B/2C are never targeted, so no wayfinder/map marker/path/highlight can land on either room's candidate tiles.
3. **`guideMode = 2` wayfinder** points only at the objective coordinates listed above; **no path or marks are drawn without the Compass**; map-only mode shows rooms/doors/locks only (no tile-level data).
4. **Map doesn't reveal solutions**: room-level/sealed-door info on the map is identical to what the in-world door labels + `sealedDoorHint` already show (e.g. 2B W door "THE TRUE TILE OPENS THE WAY"); no correct/trap state is stored or rendered for 2B/2C.
5. **HUD/ping**: entering 2B/2C cannot fire an objective ping unless one of those rooms were a target (it never is); the ping toast only appears on entering the current objective room.
6. **Verification (final)**:
   - static grep of `ch3_map.h`: no `plates`, `PL_MIRROR_GLYPH`, `.correct`, `.trap` reads (only the line-32 comment);
   - independent `map_audit.cpp`: across 4 item modes (map only / compass only / both / fully progressed), 2B and 2C are never marked (`markMask == 0`) and never the target; when current room is 2B with only the boss left, guidance is **door-level** (`GM_DOOR`, label `2F`) and the path is room hops only (no in-room objective point);
   - QA map/compass checks: `2B plates neutral before any press` + `2C plates neutral before any press` still pass with Map/Compass owned; idle/guarded/near/pressed/trap captures unchanged by the overlay layer (map/compass HUD chips sit in the reserved top band and do not cover the plates);
   - art-round evidence: 2B 4 / 2C 3 idle candidate plates identical except outward arrow direction (art-palace crops + QA `aff_2B/2C_*`); guarded plate badge `TEST PLATE - GUARDED` reflects the visible Eyegore on the plate (3 guarded: correct S + traps W/E; 1 unguarded: trap N → guard status does not reveal correctness).

---

## 7. HUD, readability & safe zones

- **Reserved top band**: art-palace keeps x 58..160 / 620..742, y 60..82 plain for the compass chips; the HUD top bar ends at y = 50, so the `[TAB] MAP` plaque (62..148, 60..82) and compass plaque (644..738, 60..82) sit below the bar without touching hearts/keys/shards (left cluster ≤ x 300), the centre room title, or the `PRISM CANNON` panel (right, y 6..48). Verified in `map_compass_hud_2A` / `map_compass_door_1A` / `map_compass_ping_toast`.
- **Map overlay**: opaque full-screen backdrop + cut-corner glass panel; fully covers HUD, cues, floats, prompt bar, room title and dark-room overlays. It is drawn by `Ch3GlassPalace::draw` after `ch3art::drawGame` when `mapOpen`; opening clears floats (`ft.clear()`), and prompt/cue badges are not drawn while open. Since `Game::drawCh3GameplayFrame` draws floating texts + dialogue after the module draw, map open is only clean because floats are cleared and dialogue cannot be active while the map opens (verified: overlay frames show no HUD/float/dialogue bleed; `map_overlay_frozen` confirms gameplay frozen under the overlay).
- **Dark rooms (1L/1M/1O)**: map overlay is opaque (not darkened by the room's dark pass); HUD chips remain readable in dark rooms (drawn after the dark pass, like the existing HUD); the wayfinder is dim/cool so it does not compete with the 1O brazier/key-bearer cues.
- **2F / boss / cutscene**: map is forced closed; compass HUD/wayfinder are hidden; the boss bar + arena HUD are unchanged.
- **Dialogue / intro / death / room fade**: opening blocked in dialogue; hidden while dialogue is active/blocked; wayfinder hidden during intro/boss/cutscene/fade so it never fights the title card or fades.
- **Accessibility/readability**: aria none (game); the objective chip displays a short room + goal string (e.g. `MAP - 1G`, `COMPASS - 1K`, `BIG KEY - 1N`, `PRISM CANNON - 1D`, `SHARD - 1C`, `SHARD - 1P`, `BOSS - 2F`); map legend uses the same door-state words as door labels (`OPEN`, `SMALL KEY`, `BIG KEY`, `SEALED`, `ONE-WAY`, `AMBUSH`, `BOSS`).

*(Actual chip strings/rects and map panel layout are in `ch3/ch3_map.h`; final captures in `art/readme/v1.3.1_ch3/` → `map_contact.png` / `shots/map_*.png`.)*

---

## 8. Save v9 (v1.3.1 release) — v1.3.2 v10 in §12

- `save_system.h`: **v1.3.1 release** `SAVE_FORMAT_VERSION = 9`, `SAVE_GAME_VERSION = 10301`; **v1.3.2 = 10 / 10302** (see §12.2; `mirrors`/`crystals` appended after `rooms`).
- `Ch3GlassPalace::visit()` order begins: `px, py, facing, walkPhase, invFrames, hp, maxHp, smallKeys, bigKey, hasCannon, **hasMap, hasCompass, mapOpen**, shardMask, shardCount, openLocks, phase, ...`; v8 saves are rejected (`SAVE FORMAT v8 UNSUPPORTED`).
- Transient UI state not saved: `mapKeyPrev/mapMPrev/mapEPrev`, `mapDeniedCooldown`, `mapPingTimer`, `mapPingRoom`; on load: edges reset, `mapPingTimer=0`, `mapPingRoom=-1`, `lastPingRoom=roomId`, `if (phase != PH_EXPLORE) mapOpen=false`.
- Auto-save triggers added: 1G/1K chest opens (`autoSaveRequest = true`, after `collectShard`); existing AUTO points (key/chest/clear/ambush/boss room) unchanged.
- QA hooks: `qaGiveMap`, `qaGiveCompass`, `qaSetMapOpen(bool)`, `qaSetMapFlags(m,c)`, `qaSetCompassPing(frames)`, `qaResetPingRoom`, getters `hasMapItem()`, `hasCompassItem()`, `isMapOpen()`, `getMapPingTimer()`, `getMapPingRoom()`; `qaSkipToBoss()` sets Map+Compass so boss staging has full item state.
- `--mknodes`: **35 nodes (Ch1–Ch3)**; post-release `n35_ch3_start.sav` = Chapter III entrance at 1A (see `docs/第三章镜宫流程_大白话.txt` / `NODES_README.txt`). **v1.3.2**: node 35 verify extended to `MIRROR_IDLE` + crystals 0/0 + not full/lit; **regenerate all nodes under v10** (old v9 node saves invalid).
- `--selftest` / `tests/ch3_smoke.cpp`: round-trip of `hasMap/hasCompass/mapOpen` (and `mapOpen` re-open on load in exploration; closed outside exploration), 1G/1K dual-reward flags + shard counters, no-map toast cooldown, TAB/E/M toggles, map freeze, 2F/dialo [v1.3.1 evidence; v1.3.2 re-run on frozen tree — §12.5]gue gating, ping countdown.

---

## 9. Tests, evidence & audit results

### 9.1 Automated gates (v1.3.1 release values — historical; 2026-12-26 v1.3.2 values in §12.5/§12.7)

| Gate | Expected / final |
|---|---|
| `make -B` / `make` | 0 warnings, exit 0 |
| `-Wall -Wextra` | not strict-zero; ch3 art/cinema 0; pre-existing logic warnings recorded in `docs/CH3_ART_UPGRADE.md` §8 |
| `--selftest` | PASS (71 checks + map/compass round-trip) |
| `tests/ch3_smoke.cpp` | **3201 passed / 0 failed** (T0–T12 + map/compass contract/round-trip) |
| `tests/ch4_smoke.cpp` | PASS (0 failures) |
| `tests/ch3_qa.cpp` | **196 shots, 180/180 checks, exit 0** (`map_contact.png`, 12 map shots) |
| `--mknodes` | 35 ok, 0 failed (Ch1–Ch3; n35 = Ch3 entrance, post-release) |

### 9.2 QA coverage (qa-ch3)

- `map_1G_map_chest`, `map_1K_compass_chest`, `map_1K_compass_chest_nomap`, `map_no_map_toast`, `map_compass_ping_toast` (tour).
- `map_contact.png` sheet + `shots/map_*` for overlay states (closed/open, visited/unknown, lock states, compass objective/path/target/rose, 2F), compass HUD chips, wayfinder, ping toast, no-map toast, map+compass, map open freeze, TAB/E/M close, save v9 round-trip; `aff_*` assertions for dual reward / prompts.
- Perf scenarios `map_overlay_2B`, `compass_hud_2A`, `1G_chart`, `1K_compass`.

### 9.3 Independent verifier audit (ch3-verifier)

- Logic/lifecycle review against `ch3_glass_palace.h` / `ch3_map.h` + probe captures (states: fresh, map-only, compass-only, both, visited partial, each lock state, 1G/1K opened + shard counters, no-map toast, map open freeze, 2F gating, save/load).
- Objective-priority matrix walked through each row/edge (see §5).
- 2B/2C neutrality check (code + idle captures + compare with no-compass frame).
- HUD/map overlap and readability at 800×600; perf; save v9; determinism.
- **Results**: see §9.4 (filled at final freeze).

### 9.4 Final evidence (frozen tree)

**Final tree (2026-12-15, frozen):** `ch3_map.h` **14:34** (2628 lines, sha256 `465c642241ce4d30…`); art 14:22; cinema 14:22; rooms 14:17; logic 14:25; game 14:14; tests 14:29; smoke 14:27; QA final artifacts **14:35–14:36** (`perf_after.txt` 14:35, `perf_compare.txt` 14:36, `README.txt` 14:36).

- **Build/gates**: `make -B` **0 warnings**; `-Wall -Wextra` **10** (ch3: 3 pre-existing logic; art 0; cinema 0; ch2 5 + game 2); `--selftest` **71 PASS**; `ch3_smoke` **3201 / 0**; `ch4_smoke` PASS; `--mknodes` 34 ok at release (post-release n35 → 35 ok).
- **QA tour**: **196 shots (103 tour + 93 affordance; rooms 40 / boss 9 / cutscene 18 / lock 9 / ui 15 / affordance 93 / map 12), 180/180 checks, exit 0**; `map_contact.png` (12); `shot_manifest.txt` (196); refreshed 10 curated README images + `contact_all_rooms.png`; `before_after_rooms.png` (28 pairs) / `before_after_affordance.png` (23 pairs); `before_upgrade/` 180-shot baseline.
- **Independent logic audit**: `map_audit.cpp` **48/48 PASS** — fresh → 1G/MK_MAP; compass-only → 1G; map-only → 1K/MK_COMPASS; both+0 keys+2 key doors → key source (1M/1O); 1 key+2 doors+1M picked → 1O; 1 key+1 door open → 1N; Big Key → 1D; cannon → 1C → 1P → 2F; DYING → GM_CLEAR/no target; 1N tile(400,370)→chest(400,300); in-room 1G `PALACE MAP` (560,168), 1K `COMPASS` (400,164), 1M `SMALL KEY` (580,220), 1O (400,170); 2B/2C never marked/targeted in all modes; late 2B → target 2F, door-level guide, room-hop path; static grep: no plate/correct/trap reads.
- **QA real-state assertions** (same run): map-only next target 1K; opened 1G no longer marked; after 1N → 1D; after 1D → 2F; late (real 1G/1K/1C/1P/1M/1O/1N/1D opens) → target 2F, 4/4 shards, 2 keys+Big Key+Cannon; 2A wayfinder on W door labelled 2F; 2F boss ignores TAB; no-map toast; ping on real 1O→1P; freeze checks (player position/bullets unchanged for 20 f with D+SPACE held under overlay); `qaPrompt` assertions; 1O dark<lit luminance; neutral plates.
- **Visual review** (QA final `shots/` + `map_contact.png`; verifier `k1_*` captures): overlay states (map-only, map+compass mid/late, frozen 2B), HUD chips (`[TAB] MAP`, `1G`/`1M`/`2F`), door wayfinder (1A N → 1M; 2A W → 2F), ping toast, no-map toast, 2F no overlay, 1G/1K dual-reward open + shard counters (1/4→2/4), 1D nokey `BIG KEY REQUIRED - PRISM CANNON`, 1G/1K prompt fit, 2B guarded/2C near neutral cues — all clean; see §10 for minor notes.
- **Save v9**: `hasMap/hasCompass/mapOpen` round-trip in selftest + smoke + QA; v8 rejected; mknodes 34 unaffected.
- **Perf (QA bench default flags, final `perf_after.txt` 14:35)**: see §9.5; map overlay is a frozen-gameplay screen (measured separately): 11.07 / 11.35 PASS; cutscene 13.93 / 14.06 SLOW residual.

### 9.5 Perf notes (map/compass)

- `compass_hud_2A` ≈ 6.4–7.1 ms; `1G_chart` ≈ 6.2–6.6; `1K_compass` ≈ 6.0–6.4 — the HUD/wayfinder layer is negligible.
- `map_overlay_2B` (overlay open, gameplay frozen): final **11.07 ms avg / 11.35 p95 / 12.85 max → PASS** at the 12 ms line (`perf_after.txt` 14:35 / `perf_compare.txt` 14:36; 2B base 6.49 + overlay ≈4.6 ms; was 15.40 before the final trim of backdrop glows/opaque panel fills). The overlay is a **non-gameplay static screen** (simulation frozen; ~90 fps software). If ever needed: cache the static chart (backdrop+panel+rooms+connectors+legend) to an `SDL_Texture` and redraw only target/path/needle/timers.
- Cutscene residual: `2F_cutscene_500` ≈ **13.93 ms** avg (13.5–14.2 across runs; p95 14.06; non-action beat-3/4 hand/reach; SLOW in `perf_compare.txt`) — see `CH3_ART_UPGRADE.md` §7/§9. *(Resolved 2026-12-26: P1–P4 bring it to 10.95–11.92 ms avg (mean 11.31) / p95 11.12–12.66, PASS; `map_overlay_2B` then 10.43–11.39 avg / p95 10.60–12.05, PASS; all 22 scenarios avg 6.06–11.92 <12 ms. Main table = 3 clean `-O1` runs; paired `-O1` 14.12/17.25→10.99/11.17.)*

---

## 10. Known limits & residual notes

- Map is **exploration-only** (not available in boss/cutscene/finish); it shows rooms/doors/locks/objectives, not enemies, hearts, pot contents or tile solutions.
- Compass guidance is **room/door/objective-level**; it deliberately does not point at individual tiles/chests inside a room (except 1N's tile when it is the current objective, and the 1C/1P/1M/1O/1G/1K/1D points when the objective is already in the current room), and never at 2B/2C plates.
- **Perf**: overlay open **11.07 ms avg** (PASS at 12 ms; p95 11.35; 2B base 6.49 + overlay ≈4.6; frozen gameplay, see §9.5); cutscene frame ≈13.93 ms (13.5–14.2 across runs) is the only over-budget scenario (non-action; see art doc §7/§9); exploration/boss all <12 ms.
- **Typography / layout nits (non-blocking)**: room code `1O` can read like `10` in the 5×7 pixel font (map tile and HUD; pre-existing font ambiguity); the `TO 2F FROM 1O` portal plate sits next to 1O and can read like a room (labelled, carries the pair-22 lock badge); 2F shows "FROM 1O" both inside 2A and in the bottom note; legend `CLEARED` sits tight to the frame edge (inside it).
- The overlay is a `Ch3GlassPalace::draw` layer; Game-level pause/save menus draw above it if opened (map state is preserved via `mapOpen`).
- Map ping fires on entering any room with a remaining objective mark (not only the top target) — intentional "you are here, something remains" behaviour; the top-right chip shows the top-priority target.
- Toast text is clipped to the 30-char float buffer; the no-map toast was shortened to `NO MAP - CHART ROOM HOLDS IT` (29) for that reason.
- Target marker on an **unknown** room is possible if the player sequence-breaks (e.g. skips 1G/1K then keys point to an unvisited 1M/1O): unknown rooms still display their code, and the route/wayfinder works room-by-room; the map does not reveal room names before visiting.
- `mapOpen` is saved; loading a save made with the map open in exploration reopens it (QA-verified); outside exploration it is forced closed.
- The map overlay is drawn above the room/HUD by the Game/Ch3 draw hook; if a future Game-level overlay (pause/save) is opened on top of the map, the pause/save UI is expected to win (map state is preserved).
- No mouse/touch input; keyboard only (TAB/M/E).
- Long map/HUD descriptions are bounded to fit 800×600; no localization layer (English strings, matching the rest of Ch3).

---

## 11. Files, changelog & audit trail

| Area | Files |
|---|---|
| Map/Compass UI | `ch3/ch3_map.h` (compute/drawMap/drawHud) — **logic unchanged in v1.3.2**; Cold Glass restyle in §12.7 |
| Logic / state | `ch3/ch3_types.h` (`CHEST_MAP/CHEST_COMPASS`, `Ch3View.hasMap/hasCompass`), `ch3/ch3_glass_palace.h` (fields, TAB/M/E, visit v9, getters, QA hooks, prompts), `ch3/ch3_glass_palace_explore.inc` (1G/1K dual reward, dialogues, floats, autosave) |
| Save | `save_system.h` (v1.3.1: v9, 10301; **v1.3.2: v10, 10302**) |
| Integration | `game.h` (map/compass draw + ping wiring, selftest round-trip), `ch3/ch3_art.h` (1G/1K chest emblems, reserve band, prompts/cues) |
| Tests | `tests/ch3_smoke.cpp` (T0/T4/T12 + save round-trip), `tests/ch3_qa.cpp` (map_* shots/aff checks/bench) |
| QA artifacts | `art/readme/v1.3.1_ch3/` (`map_contact.png`, `shots/map_*`, `perf_after.txt`, `shot_manifest.txt`) — historical; **`art/readme/v1.3.2_ch3/` frozen-tree set**: 235 shots / 513 checks / 0 failed, 12 `map_*` shots, map contact sheet, `perf_after` 22 (incl. `map_overlay_2B` 11.47 PASS); `v1.3.1_ch3/` untouched |
| Docs | this file, `CH3_EASTERN_PALACE_REMAKE.md` §7.3/§11.6, `CH3_EASTERN_PALACE_REFERENCE.md` §6/D35, `CH3_ART_UPGRADE.md`, README, DEVELOPMENT_LOG, CLAUDE |

### Changelog

- 2026-12-15 (14:11, lead): Map/Compass logic landed — `CHEST_MAP`/`CHEST_COMPASS`, `hasMap/hasCompass/mapOpen`, save v9, TAB/M/E, no-map toast, prompts, dual reward, hints; `ch3_map.h` pending.
- 2026-12-15 (14:20): prompt refinements — `[E] OPEN CHEST - PALACE MAP + SHARD` / `- COMPASS + SHARD`, 1D `BIG KEY REQUIRED - PRISM CANNON`, 1D `DEFEAT THE SKULLS - N LEFT`; QA fixes stale assertions; smoke 3163/0.
- 2026-12-15 (14:23–14:25): `ch3_map.h` landed (header-only compute/drawMap/drawHud); lead wired `Ch3GlassPalace::fillMapModel` + `draw()` overlay/HUD + ping-on-entry + `qaMap*` getters; `enterRoom` resets `lastPingRoom`; `qaTeleportRoom` keeps staged shots quiet.
- 2026-12-15 (14:24–14:31): verifier found & reported mark bug (`CHEST_MAP/CHEST_COMPASS` not handled); map-compass fixed marks + ownership gating, shard mini-glyph (removed giant glow), clearer lock badges, footer/legend layout, optional-key target removed; QA adapted mid overlay to real-state (1M key-source target) and added map checks; independent `map_audit` 48/48; QA 196 shots/180 checks exit 0; final map captures + perf; `docs/CH3_MAP_COMPASS.md` finalized; README/DEVLOG/CLAUDE/REMake/Reference updated.
- 2026-12-17 (v1.3.2, save **v10**): 1A/1B redesigned (great mirror / crystal puzzle); Map/Compass layout, priority, D33 neutrality, D35 dual reward and pair 1/2 `openLocks` semantics unchanged; save v10 appends `mirrors`/`crystals` (v9 rejected → regenerate 35 nodes); TAB refused during 1A mirror cinematic; pair 1/2 sealed hints updated; art frozen 16:27; QA 235 shots / 513 checks (incl. 12 map shots); perf `map_overlay_2B` 11.47 PASS; `map_audit` 48/48; mknodes 35/35 → §12.5.

---

## 12. v1.3.2 addendum — 1A/1B redesign (Map/Compass unchanged; Cold Glass restyle)

> **Status (v1.3.2, released 2026-12-26 — snapshot at the pre-Cold-Glass robustness pass; final state in §12.7)**: 1A/1B logic is implemented and **art frozen** (`ch3_scenes_1a1b.h` 2,602 lines; 12-17 16:27 freeze sha256 `a6ec11fb…6d171`; 12-26 1A cue fix → **134,942 bytes, sha256 `79d5d465…ddd0a9`**; braided cables + restored v1.3.1 void abyss with optimized sawtooth; see `docs/CH3_1A_1B_REDESIGN.md`); **verifier audit PASS** for 1A + 1B crystals/cables/cues + restored void (`CH3_ART_UPGRADE.md` §11.6); **QA recaptured `art/readme/v1.3.2_ch3/` on the frozen tree** — 235 shots / 513 checks passed / 0 failed (incl. 12 `map_*` shots); 2026-12-26 re-run: 222/235 frames identical + 13 2F cut_* ≤1 LSB; **`map_audit` (external audit script, historical) 48/48 PASS on the frozen tree**; **new in-repo gate `tests/ch3_lock_graph.cpp` 1,295/0** (lock graph/softlock; 39,600 states / 91 goals / 0 dead ends; 9/9 mutations); smoke **6076/0**; selftest **94/0**; perf `map_overlay_2B` **10.43–11.39 PASS** (compass HUD 6.60–6.91, 1G 6.23–6.67, 1K 6.11–6.50), `2F_cutscene_500` **10.95–11.92 PASS** (`-O1` ×3 clean main table); mknodes 35/35 (no `.bak`). Map/Compass itself was **not modified**.

### 12.1 What does NOT change
- **Graph & layout**: 21 rooms, 27 pairs and the map's 1F/2F panels are unchanged; `ch3_map.h` untouched since 14:34 (v1.3.1).
- **Pair 1/2 remain `DL_SEALED` + `openLocks` bits**: pair 1 opens when the 1A great-mirror cinematic reaches `DONE` (`MIRROR_EV_DONE` → `openLocks |= 1<<1`); pair 2 opens when 1B's crystal-8 heart awakens **and** its 72f conduit finishes (`CRYSTAL_EV_DOOR_LIT` → `openLocks |= 1<<2`). Map badges therefore read `ST_SEAL` before and `ST_OPEN` after exactly as before; no map data/sealed logic changed.
- **Target priority** (`compute()`): 1G Map → 1K Compass → key sources only while `smallKeys <` unopened key doors (5, 22) → 1N Big Key → 1D Prism Cannon → 1C Shard 0 → 1P Shard 3 → 2F boss. Unchanged. From 1A the compass still points at 1G; 1B is still never marked/targeted; from 1B the route is still 1B→1C (once pair 2 is open) and late 2B still targets 2F at door level.
- **2B/2C neutrality (D33)**: unchanged — `compute()` never reads plates/`correct`/`trap`; 1A/1B introduce no plate/solution concepts the map could leak.
- **1G/1K dual reward (D35)**: unchanged (Map + Shard 1; Compass + Shard 2); shard 0/3 and 1D cannon/1N big key unchanged.
- **HUD/overlay safe zones, no-map toast, ping, freeze**: unchanged. The map overlay still covers HUD/cues/floats and freezes gameplay.
- **1B 虚空**：恢复 v1.3.1 外观（星点/雾光/漂浮碎镜片/抬升边沿/断裂玻璃锯齿，仅优化锯齿排布；桥面/水晶/编织缆线为新版）——不影响地图/罗盘（地图只画 21 房/门锁/目标）。

### 12.2 Save v10
- `save_system.h`: `SAVE_FORMAT_VERSION = 10`, `SAVE_GAME_VERSION = 10302` (display `Ver 1.3.2`).
- `Ch3GlassPalace::visit()` order: `px…openLocks → phase/timers/… → rooms → **mirrors → crystals** → enemies → pBullets → … → boss → cutscene` (mirrors/crystals appended after `rooms`, before `enemies`).
- **v9 and older saves are incompatible** (`SAVE FORMAT v9 UNSUPPORTED`); old v9 node saves too → regenerate with `--mknodes` (35 nodes). `n35_ch3_start.sav` verify now also requires mirror `MIRROR_IDLE`, crystals 0/0, not full/lit, `openLocks=0`.
- Map/Compass state remains in the same place (`hasMap/hasCompass/mapOpen` after `hasCannon`), so no map/compass migration is needed beyond the version bump.

### 12.3 1A/1B `cleared` semantics (map reads it only as a room flag)
- **1A**: `rooms[1A].cleared = true` + `extras |= 1` at `MIRROR_EV_DONE` (same moment pair 1 opens; autosave).
- **1B**: `rooms[1B].cleared = true` + `extras |= 1` at `CRYSTAL_EV_HEART_FULL` (heart awakens); `extras |= 2` at `CRYSTAL_EV_DOOR_LIT` (pair 2). `cleared` is set **before** the door is lit (during the 72f conduit), matching the design.
- Neither flag is read by `compute()` for targeting; 1A/1B remain on the normal 1F track (1A → 1B → 1C).

### 12.4 New interaction with map/mirror
- **TAB/M is refused during the 1A mirror cinematic**: `mirrorBusy = (phase==PH_EXPLORE && roomId==R_1A && mirrors.cinematicActive())`; `mapOpen` is forced closed and the toggle edge is ignored while the 582f sequence runs (`ch3_glass_palace.h`). Everything else (no-map toast, map ping, etc.) is unaffected.
- **Sealed-door hints changed for pair 1/2** (shown in prompts; the map itself only shows lock state): 1A prompt/label `THE MIRROR HOLDS THE WAY` (deny float `WAKE THE MIRROR`); 1B prompt/label `FEED BOTH CRYSTALS TO WAKE THE SPAN` → **`THE SPAN IS WAKING`** while `heart.full && !doorLit` (72f fill; logic 16:17 + art label match), deny float `FEED THE CRYSTALS`; 1B→1A (pair 1 back side) prompt/label/float `THE WAY BACK IS DARK` (S closed only in staged/teleport states — unreachable in real play); 2F hint `THE MIRROR HOLDS THE DOOR` unchanged. No old 1A pot / 1B bridge-tile hints remain. Overhead labels slide aside when the player stands on them (art 16:22).
- **1A prompt/cue radius (2026-12-26)**: prompt, world cue and trigger all unified on **r96** (`mirrorPromptVisible()`; `(400,481)` shows nothing, `(400,470)` shows cue + triggers); DONE prompt `THE MIRROR IS CRACKED` uses r96 + front zone. Hitting 1B's un-split heart shows the tri-state `FEED THE OUTER CRYSTALS` / `THE HEART FEEDS THE SPAN` / `THE HEART IS AWAKE` (`THE HEART IS SEALED` removed). Map data/targeting untouched.
- 1B autosave triggers now include crystal-20 FULL, heart full, and door lit (in addition to 1G/1K etc.); map/compass state is written with them.

### 12.5 Final verification

> **Artifact note:** the counts/names in this sub-section (`README 620 lines`, 8 contact sheets, `before_after_1a1b`, `perf_after`, `perf_v1.3.1`) are the pre-Cold-Glass frozen-tree set. Final: 235 final-art shots, **9 contact sheets**, 16 curated (15 + `before_after_art.png`), **`perf_v1.3.2_run1/2/3` + `perf_compare.txt`**, README **198 lines**; map shots re-run in the final capture; new UI/Ch4 set `art/readme/v1.3.2_ui/` — see §12.7.

**2026-12-26 robustness snapshot (pre-Cold-Glass)**
- **QA**: `tests/ch3_qa.cpp --all` **235 shots / 513 checks passed / 0 failed** (exit 0); frame-by-frame **222/235 identical** to the 2026-12-17 baseline, and 13 2F `cut_*` frames differ only by ≤1 LSB in the vignette zone (the 1A cue fix affects no captured frame); map family 12 shots unchanged — 1A/1B carry no marks, pair 1/2 stay sealed until solved; 1A path to 1G runs 1A→1B→1C→…; 1A door guide = N door, label 1G; map overlay visits 1A/1B.
- **Smoke**: `tests/ch3_smoke.cpp` **6076 passed / 0 failed, PASS** (exit 0; full route **13,553 frames** / budget 43,200; **17 AUTO**; T13 102 / T14 219; T10 +11) — T4/T12 map/compass assertions re-run under v10; `ch4_smoke` **15/0 PASS**.
- **Lock graph**: `tests/ch3_lock_graph.cpp` **1,295 checks / 0 errors** (static 734 + geometry 550 + state 11; 39,600 states / 91 goals / 0 dead ends / shortest 25; 9/9 mutations; `WARN` 2D-no-Cannon 299 reversible, non-softlock) — replaces neither the real-input smoke route nor the map/compass assertions; it is the in-repo, reproducible softlock gate (`map_audit` script is not in the repo — treat 48/48 as historical, external audit).
- **Selftest**: **94 checks / 0 failed PASS** (includes node-35 `MIRROR_IDLE` / crystals 0/0 / not-full / not-lit verify; save robustness; BGM continuity; accessibility round-trip).
- **Perf (QA, 22 scenarios, 2026-12-26 re-run)**: `map_overlay_2B` **10.43–11.39 PASS** (p95 10.60–12.05; paired `-O1` 10.74→10.64); `compass_hud_2A` 6.60–6.91; `1G_chart` 6.23–6.67; `1K_compass` 6.11–6.50; 1A 6.62–7.64; 1B 8.66–10.42; **`2F_cutscene_500` 10.95–11.92 PASS** (mean 11.31; p95 11.12–12.66; was 14.98 SLOW); all 22 scenarios avg 6.06–11.92 <12 ms (main table = 3 clean `-O1` runs, load 3.3–4.4).
- **mknodes**: **35/35 ok, 0 failed; reload 35 ok** (v10; no `.bak` left in `saves/`); `saves/` = n01–n35 + `NODES_README.txt` (pre-existing `auto.sav` / `slot1.sav` / `save_20261107_160507.sav` / `settings.dat` untouched); release save dir only `auto.sav` + `settings.dat`.
- **Build/warnings**: `make -B` exit 0, **0 warnings**; `-Wall -Wextra` **10** total (art 0, cinema 0; Ch3 logic 3, Ch2 5, `game.h` 2); `ch3_map.h` unchanged at this snapshot (2,628 lines, sha `465c6422…`; final Cold Glass: 2,633 lines, sha `86033b6c…`).
- **Walkthrough**: DOCX rebuilt 2026-12-26 and then **frozen read-only** before the Cold Glass round (chmod 444; sha256 `b4754570…ba54ec`; do not rebuild) — stats in README / `art/readme/ch3_walkthrough/README.txt`; 1A/1B figures from `v1.3.2_ch3/shots` (pre-Cold-Glass).

**2026-12-17 16:27 frozen tree (historical)**
- **QA**: `tests/ch3_qa.cpp --all --tag=after` **235 shots / 513 checks passed / 0 failed** (exit 0); `art/readme/v1.3.2_ch3/` refreshed (235 PNG, manifest 235, README 620 lines, 8 contact sheets + `contact_all_rooms` + `before_after_1a1b` 11 pairs + 16 curated, `perf_after` 22 / `perf_compare` / `perf_v1.3.1`).
- **Smoke**: **6036 passed / 0 failed** (T13 81 / T14 211; 13,553 frames / 17 AUTO); `ch4_smoke` PASS; **selftest 71/0**.
- **Perf**: `map_overlay_2B` 11.47 PASS (p95 11.78); `compass_hud_2A` 7.22; `1G_chart` 7.06; `1K_compass` 6.71; 1A 7.68–8.03; 1B 9.83–11.26; `2F_cutscene_500` 14.98 SLOW; unchanged rooms +0.14–0.65 ms vs v1.3.1.
- **Independent `map_audit`**: recompiled against the frozen tree → 48/48 PASS (external script, not in repo).
- **Walkthrough**: DOCX 51 pages / 36 numbered figures + cover strip / 8 numbered tables / 25,556 chars.

### 12.6 Factual consistency notes
- `map_audit.cpp` fixture from v1.3.1 sets `openLocks`/items directly; under v10 it must also zero `mirrors`/`crystals` (default reset is fine) — no logic change expected.
- `map_audit.cpp` is **not in the repo** (`tests/` has no `map_audit.cpp`); its 48/48 is a historical external audit. Reproducible in-repo gates: `tests/ch3_smoke.cpp` T4/T12 (map/compass assertions) + `tests/ch3_lock_graph.cpp` (lock graph / softlock; 2026-12-26) + QA `map_*` 12 shots.
- `1A cleared` now happens at mirror DONE (not a pot), and `1B cleared` at heart full (not a bridge slab); any doc/QA text still describing "1A pot" or "1B bridge tile" is historical (v1.3.1).

### 12.7 Final v1.3.2 after the Cold Glass round (released 2026-12-26)

- **Map/Compass logic, data, priority, D33 neutrality and D35 dual reward: unchanged.** The 2026-12-26 “Cold Glass, Quiet Signal” art round re-palettes the overlay only (`ch3_map.h` 2,633 lines / 124,264 bytes / sha256 `86033b6cf946…`): cold tactical glass, steel/ice room tiles and doors, amber target/current/path, crimson locks, mint cleared, violet one-way — with a **3-row scale-2 legend** and the **`[YOU]` chip moved into the room-tile header row** (fixes the P1 overlap); `1J`/`1N` room toasts are suppressed. Layout/geometry, all 21 room labels, priority, marks, 2F gating, freeze and the no-map toast are unchanged.
- **QA recaptured on final art**: `ch3_qa --all` **235 shots / 513 checks / 0 failed**; the 12 `map_*` shots re-run → `art/readme/v1.3.2_ch3/` (final-art contact sheets, `before_after_art.png`); new UI/Ch4 set → `art/readme/v1.3.2_ui/`. Map metrics before→after: warm **5.29→0.93%**, hiSat **63.62→40.21**, edge **11.66→8.99**, hiEdge **14.43→10.78**; in-room UI warm **7.24→1.34%**, edge **12.28→8.05**.
- **Final perf** (clean `-O1` ×3, 22 scenarios): all avg **4.41–9.81 ms**, all p95 **4.64–10.09 ms**; `map_overlay_2B` **8.92 / 8.91 / 9.09**; `2F_cutscene_500` 9.53 / 9.56 / 9.81; 1A 5.68–5.79; 1B heart 8.26–8.61.
- **Final gates**: `--selftest` 94/0; `ch3_smoke` 6076/0; `ch3_lock_graph` 1,295/0; `ch4_smoke` 15/0; `save_system_test` 122/0; `audio_sfx_variation` 69/0; `accessibility_test` 78/0; `--cutscene-qa` 62/62 byte-identical; `--cutscene-audio` WAV sha unchanged; `--mknodes` 35/35 + reload 35.
- **Frozen walkthrough**: `docs/第三章镜宫流程_大白话.docx` was frozen after the pre-Cold-Glass rebuild (chmod 444; sha256 `b4754570…ba54ec`) — do not rebuild; flow/content valid.

- 2026-12-26 (v1.3.2 released; “Cold Glass, Quiet Signal” art/UI round): map overlay re-paletted (cold tactical glass; 3-row scale-2 legend; `[YOU]` chip moved to the room-tile header row; 1J/1N toasts suppressed) with layout/priority/marks/neutrality/1G-1K dual reward unchanged; `ch3_map.h` 2,633 lines (sha `86033b6c…`); QA recaptured on final art **235/513/0**; map warm 5.29→0.93%, hiSat 63.62→40.21, edge 11.66→8.99; perf `map_overlay_2B` 8.92/8.91/9.09, all 22 avg 4.41–9.81 ms; final gates 94/0, 6076/0, 1,295/0, 15/0, 122/0, 69/0, 78/0.
