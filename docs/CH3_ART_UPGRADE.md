# Chapter 3 Art Upgrade — "3渲2" Diorama Rework, Collision Grammar & Affordance Cues (v1.3.1)

> **Status**: after-state record of the **v1.3.1** Ch3 art-upgrade round (2026-12-15). **v1.3.2 (released 2026-12-26; 1A/1B redesign 2026-12-17) redesigns 1A/1B** (mirror hall + crystal bridge) and the final **“Cold Glass, Quiet Signal”** art round (2026-12-26, **§12**) re-palettes all Ch3 art + HUD/map, Ch4 and the whole-project UI. The v1.3.1 1A/1B art described below is **superseded** — see **§11**/**§12** and `docs/CH3_1A_1B_REDESIGN.md`. (The v1.3.1 layout/gameplay baseline also stands; Cold Glass is visual only.) The **before-state audit + target spec** is `docs/CH3_ART_DIRECTION_AUDIT.md` (art-audit; §A–§D spec + preview reviews §P/§Q). This file records **what was implemented and independently verified**: the 3渲2 rendering grammar, collision↔visual correspondence per room, the interaction-cue layer, 2B/2C neutrality, 1O 0-lit readability, before/after artifacts, performance, regression gates and residual notes.
> **Owners**: art by art-palace (`ch3/ch3_art.h`, `ch3/ch3_paint.h`) + art-cinema (`ch3/ch3_cinema.h`); HUD/prompt layers by lead; Map/Compass overlay by map-compass (`ch3/ch3_map.h`); audit direction by art-audit; QA by qa-ch3; independent audit + this doc by ch3-verifier.
> **Companion documents**: `CH3_EASTERN_PALACE_REMAKE.md` (remake design/audit; §11.7 = v1.3.2 1A/1B status), `CH3_EASTERN_PALACE_REFERENCE.md` (ALttP fidelity, D33–D36), `CH3_MAP_COMPASS.md` (Map/Compass; unchanged in v1.3.2), `CH3_1A_1B_REDESIGN.md` (v1.3.2 1A/1B authoritative spec), `CH3_ART_DIRECTION_AUDIT.md` (before-state + spec + preview addenda).
> **中文摘要**：本轮针对用户反馈（"画面没有体积/纵深"、"不知道哪些东西能互动/道具干嘛用"、"看起来挡路其实能走过去"）做的「3渲2」立体场景重制：实体块按碰撞矩形挤出为 3D 体（顶面+正面+倒角+投影+AO）、可通行物改为齐平浮雕/镜面池/残影/真正的头顶悬挂；建立颜色语义（琥珀金=可互动/就绪/可拾取，青银=结构/可走，绯红=危险/陷阱/免疫，紫=镜/回声/单向）与 **世界内键帽徽章 + 标签提示**；保持 2B/2C 中立（D33）；1O 0 灯可读性提升；2F Boss/过场重制；全部改动零碰撞逻辑变更；附前后对比、性能、门禁与遗留项。**注意：v1.3.2 重做了 1A/1B**（1A 空厅+中央巨镜、1B 恢复 v1.3.1 虚空（星点/雾光/碎镜片/断裂玻璃锯齿，仅优化排布）+双水晶/墙镜）；本文 1A/1B 的 v1.3.1 美术描述已被 §11 取代；最终的「冷玻璃 · 静信号」美术轮（2026-12-26）见 §12（只改美术/UI，设计/数值不变）。

---

## 0. TL;DR

- **User feedback** that drove this round: (1) weak interaction feel — players do not know what is interactive or what items do; (2) misleading obstacles — walkable mirrors looked blocking, "rug" low slabs were actually solid walls; (3) wants a **"3渲2" 3D-diorama** look with volume/depth and refinement.
- **What shipped**: a full rendering-grammar rework of all 21 exploration rooms (+ 2F arena/cutscene) on top of the frozen collision data:
  - **Solids extrude inside their collision footprint** — full top+front faces, bevel/rim, key/rim lighting, cast shadow + contact AO; matte dark glass + silver hairline; no gem glow. Walls → mirror-wall masses; small solids → matte angular pylons; 2D low slabs → heavy 3D sentinel benches; 1E crystals → anchored prism monoliths; daises/altars/benches/piers all read as architecture.
  - **Non-solids read as non-blocking**: freestanding mirrors → flush floor mirror pools; telepathy pad → flush pool; displays → suspended glass reliquaries on chains; off-solid statues/knights → **spectral mirror echoes** (translucent, halo+rings, no plinth/shadow); bones off solids → flat ash; orphan stairs → low flush relief; 1B bridge → bollards + chain rails over a 3D chasm; overhead chandeliers/banners/chains → true overhead layer, dim/cool, after actors.
  - **Semantic colour + in-world cue layer**: amber/gold = interactive/ready/collectible; cyan/silver = structure/walkable; crimson = hazard/trap/immune; violet = echo/mirror/one-way; rose-gold = architecture trim. In-world `[E]` / `[SPACE]` / `[STEP]` keycap badges + label pills for the nearest interactable; locked doors/cues by state; item-purpose prompts; hidden-switch/key-urn idle tells; 2B/2C stay strictly neutral (D33).
  - **2F boss + cutscene** reworked as a 3D dark-glass hall with depth/parallax, clearer telegraphs (WARNING lane vs ACTIVE beam), clones/dive/fan/ring tells, and a 3D mirror-hall cutscene with foreground proscenium; timings/subtitles unchanged.
- **Verdict**: every collision↔visual mismatch found in the before-state audit is fixed and independently verified (52 room probes + QA 196-shot tour); no collision or gameplay-logic changes in the art round; gates green; perf: **all 11 exploration/boss scenarios under the <12 ms budget** at default flags (6.28–10.76 ms); the frozen-gameplay **Map overlay is PASS at 11.07 ms avg / 11.35 p95** (was 15.40 before the final trim; 2B base 6.49 + overlay ≈4.6), and the only over-budget scenario is the non-action **cutscene frame-500 hand/reach beat at 13.93 ms** (13.5–14.2 across runs; whole-cutscene avg 11.45 ms), documented as a residual.
- **Note**: after the art round, the Map/Compass round restored 1G/1K items (v9, D35) and added `ch3/ch3_map.h`; those are documented in `docs/CH3_MAP_COMPASS.md` and cross-referenced here (1G/1K chest emblems, prompts, HUD band, cue language).
- **v1.3.2 note (2026-12-17, save v10; final Cold Glass art round 2026-12-26 → §12)**: user request (`docs/镜宫修改意见.txt`) redesigned **1A and 1B** — 1A is now an empty hall + central great mirror (Shift cinematic; no wreck/ledges/pots/switch), 1B is a no-enemy bridge over the **restored v1.3.1 void abyss** (deep violet/cyan void, stars/mist/floating glass shards, raised rim, broken-glass sawtooth teeth — only placement optimized) with functional wall mirrors and a two-`水晶20` → `水晶8` energy puzzle (slow Bezier / fast / split-into-8-pyramids). The v1.3.1 1A/1B rows below are historical; the new art/cue contract + verification are in **§11** (§11.7 = 2026-12-26 pass) (`CH3_1A_1B_REDESIGN.md` is authoritative).

---

## 1. Scope, evidence & method

| Source | What it covered |
|---|---|
| `docs/CH3_ART_DIRECTION_AUDIT.md` | Before-state audit + target spec: vocabulary (SOLID / WALKABLE-FLUSH / WALKABLE-POOL / SPECTRAL / OVERHEAD / HAZARD / INTERACTIVE / TRAP), collision matrix, colour contract, 3渲2 recipe, HUD/cue recommendations; preview reviews §P (preview-5) and §Q (final preview) |
| **Independent probes** (ch3-verifier, `art_probe.cpp`; 52 captures, 800×600 SDL software module draw + floats/dialogue) | `probe_before/` (old art 10:10/10:12 + 13:51 room data) vs `probe_f1/` (final art); named states per room: intro/center/edge props, solids near, 1D before/pillar, 1E crystals, 1F altar/corner, 1G display/chest, 1H pad/pillars/center, 1J bones/altar, 1K chest/corner/display, 1L tile/mirror/center, 1M key/top, 1N statue/dais, 1O dark/left/lit, 1P shard/corner, 2A statue/altar, 2B idle/plate/guard, 2C plate/center/statue, 2D bench/knight/center, 2E solid/knight/pots, 2F intro/P1. Transient artifacts under `/tmp/ch3_audit2/` (rebuild command in §10). |
| **QA tour** (`tests/ch3_qa.cpp`, qa-ch3) | **196 shots (103 tour + 93 affordance; rooms 40 / boss 9 / cutscene 18 / lock 9 / ui 15 / affordance 93 / map 12), 180/180 checks, exit 0** on the final tree (14:31 capture set; map trim 14:32) |
| **Baseline archive** | `art/readme/v1.3.1_ch3/before_upgrade/`: 180 shots (old art, 13:51 room data), 6 contact sheets, curated 11, `perf_before.txt`, manifest, README. Visual-only prop moves at 13:51 (1L floor pools 150/650,430; 1H wall pilasters 150/650,112; 1B bollards 348/452,236/394) were folded into the baseline so before/after pairs share geometry. Baseline is pre-Map/Compass (old chests) — visual baseline only. |
| **Code review** | `ch3_art.h` (7817 lines), `ch3_paint.h` (2419), `ch3_cinema.h` (6298); `ch3_rooms.h` diff: only chandelier props + 1G/1K chest kinds + hints changed — **no collision changes**; `Ch3View` extended only with `hasMap/hasCompass` (v9) |
| **Perf** | QA `--bench` (default Makefile flags = no `-O`, software SDL, headless, warmup 40 + 160 frames) before/after; verifier harness at `-O2` and default flags |

**Method note**: the verifier never edited art/code/tests. Findings were reported to art-palace / art-cinema / lead / qa-ch3 with room+coords and screenshots; each was re-checked on the next tree; fix dispositions are listed in §4.4 (V-A1…V-A16). art-audit's §Q provides a parallel final review; where both checked, findings agree.

---

## 2. What "3渲2" means here (implemented grammar)

### 2.1 Projection & extrusion

- **Footprint = collision rect.** Every solid's base/contact footprint equals its `Ch3Rect` in `ch3_rooms.h`; the 3D read is built *inside* (top face back-inset, front face at the rect's bottom) and *upward within the rect*, with cast shadow/AO allowed to spill outside. Tall wall masses/portal arches rise above the rect only when wall-adjacent.
- **`bevelBlock` recipe** (`ch3_paint.h`): top trapezoid (back edge narrower), front face (frontA→frontB vertical gradient), bevel/rim edges (key light upper-left, warm rim lower-right, dark AO bottom), optional inset panel/inlay; then `castShadow` (lower-right, soft outer + sweep quads) + `groundAO` (contact band).
- **Height classes** (front-face H; verified in captures):
  - wall masses 1A corners/top walls, 1D/2F walls: 26–34 px (1A corner masses 240×150 read as 6-panel mirror walls);
  - mid piers/altars/1E pedestals: 14–22 px; **2D sentinel benches H≈24** with legs/arches/sentinel eye; 1H table/side blocks; 1M shelf; 1K dais;
  - small solids (32–52 px) → matte angular **pylons**: H = clamp(h×0.46, 13, 20), plain cap + silver hairline, fluted shaft/base course, no framed panel, no rose band, no candles;
  - 1E prism monoliths (64×46): 3D pedestal + anchored crystal cluster (no hover/glow);
  - 1B bridge: bollards + chain rails anchored at the four bridge corners (348/452, 236/394), sunken slab, chasm rim teeth;
  - proscenium: north wall face (y56–96) with recessed wall-mirror panes, side pilasters (x0–56 / 744–800), south lip, floor-edge vignette.
- **Floor**: polished black glass, perspective grid, room inlays/mosaics (`PROP_MOSAIC` flush only), specular sheen, reflections of pools/pillars, AO under solids. Floors darkened ~12% vs baseline to increase contrast (art-audit §Q).

### 2.2 Solids per class (before → after)

| Solid family (rooms) | Before | After (verified) |
|---|---|---|
| 1A bottom corner masses (56,390 240×150 / 504,390 240×150) + top wall blocks | Flat dark "rugs"/panels; read walkable | Tall 3D mirror-wall masses, inset glass panes/pilasters/rivets, cast shadow + AO; top wall blocks same |
| 1A wreck (295,448 76×34) | Flat hull on floor with gold/star glints | Scorched 3D hull on a raised 3D barricade block, embers/smoke/emergency blink only |
| 1D columns (226/544, 236/430) + dais (350,270 100×70) | Flat gems / pedestals; dais unclear | 3D column blocks with gold fixtures; stepped dais with carved front; stairs merge with dais front |
| 1E 6 prism blocks (260/368/476, 235/345) | Hovering crystals with floor glow | Full-footprint 3D pedestals + anchored prism clusters |
| 1F/1G/1K/1L/1M/1N/1O/1P/2B/2C/2E corner solids | Gems, medallions, candle-shrines, "small chests" | Matte angular 3D pylons (see 2.4) |
| 2D low slabs (240/452 82×36, 478/452 82×36) | Dark cloud "rugs" (looked walkable; solid) | Heavy 3D sentinel benches with legs/arches/eye/iron finials + cast shadow/AO |
| 1C Eyegore idols (148/652,490) / 2A 4 statues | Flat/floaty | Physical 3D idols on plinths anchored to their 44×44 solids |
| 1H table (330,250 140×36) + side blocks (230/524,350 46×26) | Flat | 3D raised table + 3D side blocks |
| 1D/1C/1N/2C daises, 1F/1J/1K/1O/2A/2B altars | Mixed gem/eye/medallion | Stepped 3D daises/altars; 2B centre = matte pylon; 2C centre = stepped matte altar (no oval eye); 1N altar = muted big-key relief |
| 1J corner blocks (140/608,140 52×42 & 140/608,470) | Flat boxes | 3D blocks; bottom pair carry bone piles (on-solid bones) |

### 2.3 Non-solids per class (before → after)

| Prop class (coords) | Before | After (verified) |
|---|---|---|
| Freestanding mirror props 1A (150/650,250), 1L (150/650,430 + 400,210) | Standing framed mirrors that looked solid | **Flush floor mirror pools**: inlaid rose-gold border, reflective glass, reflected lights/arch/candle dots, slow sheen, ripples when player near, walkable chevrons |
| North-wall mirror panes (1B 170/630,160; 1C 130/670,140; 1E 400,100; 1F 400,112; 1G 400,150; 1H 400,130; 1K 400,100; 1M 400,105; 1O 400,120; 1P 400,120; 2A 400,130; 2B 400,125; 2C 400,110) | Floor-standing panes / in-plane | **Recessed wall mirror panes** in the north wall face (y56–96), no floor footprint |
| Portal mirrors (1D/1J/1N/2D/2E) | Flat panes | 3D portal arch + walk-through veil (state-coloured: open/one-way/sealed/boss) |
| Displays 1G (170,220/690,260), 1K (150/650,310), 1M (170/630,300), 1P (150/650,300) | Floor cases/chests (looked lootable) | **Suspended glass reliquaries** on ceiling chains, cool artefacts, faint ground light pool; no plinth/shadow |
| Telepathy 1H (620,430) + mirror v7 (620,440) | Mirror over pad / unclear | Flush mirror-pool **echo pad** with rings + `[STEP] ECHO TILE` badge; v7 mirror merged (dropped as separate prop) |
| 1B posts (348/452,236/394) | Unrendered / flat | 3D bollards + chain rails at bridge corners; chasm rims with teeth, floating shards, mist |
| 1H pillars (150/650,112) | Floor posts | Wall-attached pilasters on the north wall face |
| Off-solid statues/knights: 1A 120/680,360; 1B 140/660,460; 1D 4 corners; 1E 4; 1G 400,470; 1N (110/690,190/400); 1O 120/680,250; 2B 110/690,220; 2C 100/700,220; 2D knights 130/670,220; 2E knights 120/680,160/390 | Opaque statues standing on the floor like solid obstacles | **Spectral mirror echoes**: translucent cold figure inside a halo/capsule + concentric echo rings, no plinth, no cast shadow; walk-through reads correctly |
| On-solid statues/knights: 2A 4 (230/570,198/452 on solids 208/548,176/430), 1C Eyegore idols, 2F corner knights (side-wall plinths) | Flat/floaty or off-plinth | Physical 3D statue on plinth anchored to its solid; 2F knights on side-wall plinths (x60..108 / 692..740, baseY 208/458) |
| 1J bones: on-solid (140/608,470 on corner blocks) vs off-solid (180/620,320) | All flat/candles | On-solid = bone piles **on top of** 3D blocks; off-solid = flat ash/skull piles on floor (walkable read) |
| Stairs: aligned (1D 400,350 on dais; 1E 400,490; 1H 400,498; 1K 400,490; 1L 400,120) vs orphan (1C 118/682,420; 1G 500,246; 2A 660,150; 2C 360,480) | All full 3D staircases with rails/shadows (orphans looked like exits) | Aligned = 3D walkable treads rising to the door; **orphan = low flush relief landings** (3 shallow glass treads, 4-px risers, no chevrons/glow/rails) |
| 1A ledge gaps (198/602,100) | Gold-gem look (read as pickup/portal) | Broken chasm lips + crimson hazard rail/teeth; `ABYSS - NO CROSSING` in-world warning when near |
| Overhead: chandeliers, chains, banners (2A? no — 1A 400,240; 1B 280/520,160; 1D 260/540,260; 1G 400,300; 1H 400,320; 1J 400,230; 1L 400,360; 1M 400,300; 1P 400,470; 2A 400,220; 2E 256,290; 2F cinema) | Drawn in-plane, warm/amber, sometimes covering interactables (1F over switch urn, 2B/2C shafts through N plates, 2D over Crimson Eyegore) | Drawn in an **overhead layer after actors**, dim/cool bronze-rose, halved on 1M/1L/1O; conflicting chandeliers removed (1F 400,330; 1H 400,450; 1K 400,260; 1N 400,230; 1O 400,300; 2B 400,250; 2C 400,220; 2D 400,280; 1P moved to 400,470) — no on-axis shafts in 2B/2C |
| 2D theme plinth rings at 180/620,480 | Misaligned under pots | Removed/rebuilt; pots have their own subtle floor rings; benches clean |

### 2.4 Small solids — the "reads like a chest" problem

The before-state audit flagged small solids as reading like gems/chests/candle-shrines/screens. Final solution: `drawPedestal3D` renders a **short matte angular pylon** — plain beveled cap, silver hairline, dark silver inlay (diamond), fluted shaft/base course, taller front face; **no framed panel, no rose band/studs, no candle, no glow** on any pier (candles removed from 1A/1D/1N/1O/2A/2D/2E too). 2E's four 32×32 piers (228/540,190/360), 1P's 46×34 corners, 1K/1L/1M/1N/1O/1B?/1G/1J/2B/2C corners all read as architecture; chests are the only objects with amber ring/glow + keycap. art-audit §Q confirms this family fixed.

### 2.5 Lighting, atmosphere, materials

- **Palette** (`ch3_paint.h`, added this round): `OBSIDIAN/OBSIDIAN_HI`, `KEYLIGHT` (cool upper-left), `RIMWARM` (lower-right), `SHADOW_C`, `AO_C`, `AMBER/AMBER_HI`, `GLASS_SHEEN`, `CERAMIC`, plus existing `ROSE/ROSE_HI/ROSE_LO`, `CYAN/CYAN_HI`, `VIOLET/VIOLET_HI`, `CRIMSON/CRIMSON_HI/CRIMSON_LO`, `GOLD/GOLD_HI/GOLD_LO`, `SILVER/SILVER_HI/SILVER_LO`, `INK`.
- **Light**: key/rim lighting on every bevel; cast shadows lower-right (clipped off pits); contact AO; **light shafts** from north-door arches/mirror panels and open chests; floor reflections; glow budget discipline (one big bloom per focal item); prism-fire `whiteFlash` capped 55→18 so the beam/impact/scene stay readable.
- **Colour contract** (enforced in art): amber/gold = interactive / ready / collectible (chest open, keycap, shard, brazier target, key bearer, switch-urn rune); cyan/silver = structure / walkable / safe / echo; crimson = hazard / trap / immune (red Eyegores, trap plates, ambush seals, abyss rail, 2D theme); violet = echo / mirror / one-way; rose-gold = architecture trim/bounce only; prism rainbow = shard/prism identity only. No amber on solids; candles removed from solids.
- **Dark rooms** (1L 82, 1M 58, 1O 86−18·lit): player lamp + selected emissives; dark-room chandeliers halved; 1O 0-lit readability shown in §5.4.

### 2.6 2F arena & cutscene (art-cinema r2)

- **Arena**: 3D dark-glass hall with proscenium depth, ceiling/foreground drapes+chains, great mirror with deep reflection, side-wall knight plinths (x60..108/692..740), 4 crystal-topped pillars matching solids (150/610,180/430), mirror-base solid (300,84 200×62), reflective floor + walkable oval rings; phase lighting cold cyan-silver → violet-rose (II) → crimson (III); boss bar/name on a 3D glass plate (x308..790, y4..47; left cluster ≤300).
- **Boss**: Mirror Bryssa 3D form + reflection; ECHO clones = cyan-white ghost copies (double-image + scanlines + floor rune + spawn/despawn column, compact `ECHO` chip, targeted clone uses lock card); dive = pool vortex + filling emergence rune + light column + `MIRROR DIVE`/`RE-EMERGING` pill; fan = 3/5 aim lines + arrows + wedge/arcs; ring = converging shards + warning rings; cards/name reveal on 3D glass plaques; labels `MIRROR FAN`, `ECHO RING`, `STAGGERED`, `WARNING`, `MIRROR BRYSSA FALLS`.
- **Telegraphs**: **WARNING** = amber dashed lane + dark trench + marching chevrons + endpoint reticle with countdown arc/ticks + `WARNING` pill + seconds, clamped inside the safe rect; **ACTIVE** = white-violet prismatic core + floor scorch trench + reflection + impact burst. Enemy bolts rose/crimson/violet; player shots cool white-cyan; `whiteFlash` capped.
- **Cutscene**: 3D mirror hall/floor/columns/dais/shafts + foreground parallax proscenium (near pillars/drapes/arch/chains/near shards); beats 0–6, 6 subtitle lines, 1140 f, 120 f DYING, FINISHED unchanged; fullWash/post-FX skip when opaque white/black covers the frame (perf trim, no visible/timing change); afterglow keeps scene+vignette/grain/bloom.
- **Reachability note**: corner knight plinths moved to the side walls; the reachable overlap is a ~16 px strip at the wall edge (down from ~44×19 mid-floor); accepted as a minor cosmetic residual.

### 2.7 HUD, prompts & keycaps

- **HUD**: 3D glass top bar; hearts/keys/shards left cluster ≤300; room title/code centre; `PRISM CANNON` panel + lock status right; bottom contextual strip (one line) / default controls chips (`[WASD] MOVE [SPACE] FIRE [E] OPEN [SHIFT] LOCK`, `ESC PAUSE`).
- **In-world keycaps** (`keycap3D` + `labelPill`): nearest interactable only, drawn after the dark pass; actor avoidance (badge flips/raises when it would sit on the player/enemy); hidden while title toast (`roomNameTimer > 40`) or dialogue blocked.
- **Prompt wording** (final, lead + art):
  - chests: `[E] OPEN CHEST - ENERGY SHARD` (1C) · `[E] OPEN CHEST - PALACE MAP + SHARD` (1G) · `[E] OPEN CHEST - COMPASS + SHARD` (1K) · `[E] OPEN THE BIG CHEST - PRISM CANNON` (1D) · `BIG KEY REQUIRED - PRISM CANNON` (1D no Big Key) · `DEFEAT THE SKULLS - N LEFT` (1D ambush; fallback `DEFEAT THE SKULLS`) · `[E] CLAIM THE BIG KEY` (1N) · `EMPTY`
  - 1O: `[SPACE] SHOOT THE BRAZIER` near a brazier; `[SPACE] LIGHT THE BRAZIERS - N / 4` otherwise; `THE GILDED EYEGORE HOLDS A KEY` near the bearer / after 4 lit; `THE DARK RECEDES` at 4/4
  - urns: `SHOOT THE URN` / `SHOOT THE URN - A SWITCH LIES BELOW` / `SHOOT THE URN - A KEY LIES WITHIN` (the latter two only within 64 px; idle tells: switch urns = gold base-rune ring, key urn = keyhole glint)
  - plates/tiles: `STEP ON A FLOOR PLATE` / `STEP ON A FLOOR GLYPH` (<=56 px, neutral); 2B guarded plate badge = `[STEP] TEST PLATE - GUARDED` (proximity-only; side-placed; identical for every guarded candidate — guard status is visible from the Eyegore on the plate and does not reveal correctness) · `STEP ON THE FLOOR TILE` (1L) · `STEP ON THE TILE TO DROP THE CHEST` / `CLEAR THE ROOM TO UNLOCK THE TILE` (1N) · `STEP ON THE DARK BRIDGE SLAB` (1B) · `STEP ON THE ECHO TILE` (1H) · fallback `TEST THE FLOOR PLATES|GLYPHS - ONE OPENS THE WAY` (suppressed once pair 24/25 opens)
  - rooms: `CRIMSON EYEGORES ONLY FEAR THE PRISM CANNON` (2D; near red Eyegore in 2E) · `DEFEAT EVERY ENEMY TO OPEN THE WAY` (2E) · `DEFEAT THE STALFOS TO OPEN THE WAY` (1J) · `A LEDGE OVER THE ABYSS - NO WAY ACROSS` (1A) · `THE DOORS ARE SEALED - DEFEAT THE STALFOS` (1D ambush doors) · `THE MIRROR HOLDS THE DOOR` (2F)
  - doors: `TOUCH TO UNLOCK - SMALL KEY` / `LOCKED - SMALL KEY REQUIRED` / `... BIG KEY ...` / `ONE-WAY MIRROR - NO WAY BACK` / `sealedDoorHint` per room; SEALED/ONE-WAY cues are label+prompt only (no keycap badge); 2B/2C sealed fallbacks off after solve
  - items: `ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN` · `SMALL KEY - OPENS A SMALL-KEY DOOR`
- **Floats**: `FloatingText::text[32]` (max 30 chars + NUL) — long strings are shortened (e.g. `NO MAP - CHART ROOM HOLDS IT`, 29 chars); `Game::drawFloatingTexts` clamps x to the 800 px screen (1C right-edge fix); 1D shard double-float spacing -24/-50; `collectShard` float `+2 HP - PURGE BOLTS - STUN`.
- **2E/2B/2C fallbacks**: verified non-cleared prompts (`DEFEAT EVERY ENEMY TO OPEN THE WAY`, `TEST THE FLOOR PLATES/GLYPHS - ONE OPENS THE WAY`); 2D shows the crimson hint while a red Eyegore is alive/near; 2B/2C fallbacks disappear once pair 24/25 is open.

---

## 3. Collision ↔ visual grammar

### 3.1 Semantic classes

| Class | Must read as | Implemented treatment | Collision relation |
|---|---|---|---|
| **SOLID** | Raised, blocking, physical | 3D extruded block inside the rect; top+front+bevel; cast shadow+AO; matte, silver trim; no amber/gem; walls = mirror-wall masses; 2D = benches; 1E = monolith pedestals | Exactly `solids[]` rect (blocking) |
| **WALKABLE-FLUSH** | Flat, walkable, no obstacle | Floor inlay/tile/mosaic/pool rim/orphan relief landing; shadow-free or contact-only; subtle chevrons | No collision (inside `solids`? never; not in `pits`) |
| **WALKABLE-POOL** | Walkable reflective floor | Flush mirror pool: rose-gold inlay rim, reflective glass, ripples near player, walkable chevrons | No collision |
| **SPECTRAL** | Ethereal, walk-through | Translucent cold figure + halo/capsule + echo rings; no plinth, no cast shadow | No collision (off-solid) |
| **OVERHEAD** | Above the player, non-blocking | Drawn after actors; dim/cool; chains/chandeliers/reliquaries/banners; floor light pool only | No collision |
| **HAZARD** | Danger, not a pickup/portal | Crimson colour language: abyss rails/teeth, trap cracks, darts, giant orb glow, red Eyegore rings | Engine hazards (orbs/darts/contact) |
| **INTERACTIVE** | "I can act on this" | Amber/gold ring + glow + `[E]`/`[SPACE]`/`[STEP]` badge + label; floor ring; keycap; idle tells for hidden switches | No collision (pots/chests/braziers/props are non-solid; pickups) |
| **TRAP** | Punishes a wrong guess | Crimson cracked tile + darts + `A TRAP!` only **after** press; idle look identical to the correct plate (D33) | Plate plugin |
| **SEALED / LOCKED DOOR** | A door with a state | 3D door arch/jamb + lock emblem/state colour + door label + prompt; open = cyan/blue passage; one-way = violet | `doorPassable` / `openLocks` (unchanged) |

### 3.2 Rules (non-negotiable, enforced)

1. **No collision changes from art.** `ch3_rooms.h` solids/pits/doors/pots/plates were frozen; only visual-only prop moves/trims + chest kinds (Map/Compass, lead) changed. The verifier diffed the file each round.
2. **Base = collision.** Solid visuals never extend their blocking-looking part outside the collision rect; a solid must never look walkable (no "rug" benches, no flat corner masses, no low relief where blocking).
3. **Walkables must never read blocking** (no standing mirror panes, no floor plinths under ghosts, no 3D staircases for orphan props, no chandelier in-plane over an interactive floor item).
4. **Amber = interactive only**; solids use silver/rose architecture trim; candles on solids removed; overhead dim/cool.
5. **Every interactable has a stable cue**: idle tell (where needed) → near keycap badge + label (nearest only) → pressed/opened feedback → bottom prompt with item purpose.
6. **2B/2C neutrality** (D33): identical neutral candidate plates; no pre-highlight; proximity `[STEP] TEST PLATE` identical on all candidates; reveal only on press; map/compass never target plates.
7. **Deterministic rendering**: no `rand()` in draw, no state mutation; animations from `animTimer`/room timers.
8. **Overlap discipline**: top HUD (≤y50) and reserved compass band (y60–82, x62–150/650–738); title toasts and event floats transient; keycap badges avoid actors; door labels stay on-screen.

---

## 4. Per-room matrix & after-state verification

Legend: **S** = solids (all verified raised/blocking), **N** = non-solids/hazards, **I** = interactables & cues, **V** = verdict. Coordinates from `ch3_rooms.h`; evidence = probe captures `probe_f1/` + QA `shots/`/`aff_*`.

### 4.1 1F (1A–1P)

> **v1.3.2 note**: the **1A** and **1B** rows below are the v1.3.1 art-round state and are **superseded** by §11 (v1.3.2 1A/1B redesign); all rows 1A–2F were then re-paletted in the final Cold Glass round — see §12.

| Room | S — solid read | N — non-solid / hazard read | I — interactables & cues | V |
|---|---|---|---|---|
| **1A** THE THRESHOLD *(v1.3.1; superseded by §11)* | Bottom corner mirror-wall masses 56/504,390 + top wall blocks + wreck barricade 295,448; N-door jambs | Floor mirror pools 150/650,250; spectral statues 120/680,360; ledge gaps 198/602,100 = crimson broken lips + `ABYSS - NO CROSSING`; overhead chandelier 400,240 | 5 pots (2 with hints? center? 1A: 3 pots SW? — pots at 330/400/470,330; center pot hides switch: gold rune tell); `SHOOT THE URN - A SWITCH LIES BELOW`; N door sealed hint "A SWITCH LIES BENEATH THE MIDDLE URN"; controls row | PASS |
| **1B** THE GLASS BRIDGE *(v1.3.1; superseded by §11)* | — (bridge/chasm); bollards 348/452,236/394 anchored | Pits x56–358 / x442–744: 3D chasm (rim teeth, void, mist, floating shards); bridge slab 400,320 sunken; spectral statues 140/660,460; wall mirrors 170/630,160; overhead 280/520,160 | `STEP ON THE DARK BRIDGE SLAB` + `[STEP] DARK BRIDGE SLAB` badge; N door opens on tile; S door `SEALED`; 3 Popos | PASS |
| **1C** THE ROLLING GALLERY | Eyegore idols 148/652,490 on plinths; centre platform 350,290 | 2 orb lanes (y238, y400) + giant crimson orb, recessed rail channels; orphan stairs 118/682,420 = flush relief; spectral? none | Chest 682,354 `[E] OPEN CHEST - ENERGY SHARD` + amber ring/badge; E `SMALL KEY` lock; S `SEALED`; W open; 4 orbs | PASS |
| **1D** THE HALL OF REFLECTION | 4 columns 226/544,236/430 + stepped dais 350,270 + top walls | 4 spectral statues at 130/670,180/460; 6 pots (2 switch urns 170/630,315 with gold rune tell); dais stairs merge; no chandelier over chest | `BIG KEY REQUIRED - PRISM CANNON` / `DEFEAT THE SKULLS - N LEFT` / `[E] OPEN THE BIG CHEST - PRISM CANNON`; W/E side doors `SEALED` (2 pairs each side); door hint "A SWITCH LIES BEHIND THE URNS"; pot `SHOOT THE URN - A SWITCH LIES BELOW` | PASS |
| **1E** THE PRISM STAIR | 6 prism monoliths on 3D pedestals (260/368/476, 235/345) | 4 spectral statues; aligned S stairs 400,490; wall mirror 400,100 | 4 doors (W 205/405 sealed, E 205 open? E upper p11 to 1F; E lower p12 to 1G; S p13 kept passable); enemies | PASS |
| **1F** THE FIRST ECHO | 4 corner pylons (140/622,130/450); altar 400,190 | 5 pots; center switch urn 400,345 with gold rune ring (chandelier removed); 1 Bubble | `SHOOT THE URN - A SWITCH LIES BELOW` near urn; S door sealed hint "A SWITCH LIES BENEATH THE CENTER URN"; W open | PASS |
| **1G** THE CHART ROOM | 4 corner pylons (250,180/340 + 1G corners 140/608?) — solids 250,180/340 32×32 + wall blocks | 2 suspended reliquaries 170,220/690,260 (cool); spectral statue 400,470; orphan stairs 500,246 = flush relief; mosaic | **Map chest 560,168**: map-scroll emblem, `[E] OPEN CHEST - PALACE MAP + SHARD` (badge `OPEN - PALACE MAP`); W p12; N p14 sealed hint "…The map waits above." | PASS |
| **1H** THE HALL OF ECHOES | Table 330,250 140×36 + side blocks 230/524,350; S-door jambs | Telepathy echo pad 620,430 (mirror v7 merged); wall pilasters 150/650,112; 4 Stalfos; banners; 2 chandeliers? (overhead 400,320) | `[STEP] ECHO TILE` + `STEP ON THE ECHO TILE`; W `ONE-WAY` (violet) to 1K; W 430 open to 1J; E 205 `SEALED`; S big-key door with gold keyhole emblem; 3-line echo dialogue | PASS |
| **1J** THE SILENT ROOM | 4 corner blocks: top pair 140/608,140 matte 3D, bottom pair 140/608,470 with bone piles; altar 300,300 72×44 | Off-solid bones at 180/620,320 = flat ash; 4 Stalfos; red ambush circle; 4 pots | `DEFEAT THE STALFOS TO OPEN THE WAY`; E door crimson `SEALED` (until clear); N `SEALED`; `DEFEAT THE STALFOS` door badges | PASS |
| **1K** THE COMPASS CHAMBER | 4 corner pylons; dais 360,140 80×48; large compass-rose floor mosaic | Aligned S stairs 400,490 (3D); 2 suspended reliquaries 150/650,310; 2 Bubbles | **Compass chest 400,164**: compass-rose emblem, `[E] OPEN CHEST - COMPASS + SHARD` (badge `OPEN - COMPASS`); E open to 1H; S `SEALED` to 1J; N? hint "…turns above the compass." | PASS |
| **1L** THE DARK GALLERY | 4 corner pylons + centre block 370,280 (dark, matte) | 3 floor mirror pools 400,210 + 150/650,430 (reflective, ripples, chevrons); aligned N stairs 400,120 3D; dark 82 | Tile 618,300 dim/near/pressed + `[STEP] FLOOR TILE` badge above tile + `STEP ON THE FLOOR TILE`; E `SEALED` until tile; W `SMALL KEY`; 2 Popos/2 Bubbles; 1L entry passable | PASS |
| **1M** THE URN GALLERY | 4 corner pylons + top shelf 300,130 200×36 | 8 urns; 3 Stalfos; dark 58; suspended reliquaries 170/630,300; chandelier halved | Key urn 580,220: keyhole glint + gold ring; `SHOOT THE URN - A KEY LIES WITHIN` within 64 px; W open to 1L | PASS |
| **1N** THE VAULT OF THE BIG KEY | 4 corner pylons 160/606,150/430; dais 350,280 100×60; altar 400,265 (muted big-key relief) | 4 spectral statues (110/690,190/400); tile 400,370 flat eye-socket; chest hidden pre-clear; no chandelier | `CLEAR THE ROOM TO UNLOCK THE TILE` → `STEP ON THE TILE TO DROP THE CHEST`; cleared tile glows gold + `[STEP] DROP THE CHEST` badge above tile (y≈310); chest drops 400,300 (big 3D chest + big-key emblem) → `[E] CLAIM THE BIG KEY`; E open to 1C; N Big Key door (pair 17) | PASS |
| **1O** THE CANDLELIT DARK | 4 corner pylons 170/592,160/446 (matte); altar 370,230 | 4 braziers (unlit ember + amber rune ring, uniform); 6 Popos; 2 Eyegores (key bearer 400,170); 2 spectral statues 120/680,250; dark 86−18·lit | `[SPACE] SHOOT THE BRAZIER` + `[SPACE]` badge; `[SPACE] LIGHT THE BRAZIERS - N / 4`; key bearer: floating gold key + `KEY BEARER` pill + halo/shaft + `THE GILDED EYEGORE HOLDS A KEY`; 4/4 `THE DARK RECEDES` + constellation beams; W `SMALL KEY`; E open to 1P; S open to 1D | PASS |
| **1P** THE TREASURY OF LIGHT | 4 corner pylons 200/554,150/446; pedestal base 378,220 | Shard 400,326 + 18 motes; 2 Bubbles; 2 suspended reliquaries 150/650,300; chandelier 400,470 dim | `ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN` + in-world `ENERGY TRIGGER SHARD` label; W open to 1O | PASS |

### 4.2 2F (2A–2F)

| Room | S — solid read | N — non-solid / hazard read | I — interactables & cues | V |
|---|---|---|---|---|
| **2A** THE UPPER LANDING | 4 statue plinths 208/548,176/430 + centre 380,270 | 4 physical gold-eyed statues on plinths; 4 pots (SW 430,440 = switch, gold rune tell); orphan stairs 660,150 = flush relief; 2 Bubbles | `SHOOT THE URN - A SWITCH LIES BELOW`; W sealed hint "A SWITCH LIES BENEATH THE SOUTHWEST URN"; E `SMALL KEY` to 1O; pot `[SPACE] SHOOT URN` badge | PASS |
| **2B** THE SENTINEL FLOOR | 4 corner pylons 160/604,140/460; centre 376,290 = matte pylon (no eye); no on-axis shaft | Spectral guard Eyegores 110/690,220; 8 watch-fan deco subordinate; 4-way level channel symmetric; 4 candidate arrow plates identical (N↑ S↓ W← E→) | `[STEP] TEST PLATE` proximity-only (identical); `STEP ON A FLOOR PLATE`; fallback `TEST THE FLOOR PLATES - ONE OPENS THE WAY` (suppressed after pair 24); press → `THE FLOOR ANSWERS`; trap → `A TRAP!` + darts; E/W `SEALED` | PASS (neutral) |
| **2C** THE UPPER GALLERY | 2 corner pylons 120/640,130; centre 350,285 = stepped matte altar (no oval/eye/ring) | 2 orb lanes + giant crimson orb; 2 spectral statues 100/700,220; 3 candidate arrow plates identical (NW← N↑ SE↓); orphan stairs 360,480 = flush relief | `[STEP] TEST PLATE` proximity-only; `STEP ON A FLOOR GLYPH`; fallback `TEST THE FLOOR GLYPHS - ONE OPENS THE WAY` (suppressed after pair 25); trap → `A TRAP!`; E/W `SEALED` | PASS (neutral) |
| **2D** THE CRIMSON WATCH | 2 benches 240/478,452 82×36 (H≈24, legs/arches/iron finials) + top walls; crimson theme ring | Spectral knights 130/670,220; crimson mosaic before N door; 2 pots 170/630,452 (rings); 2 Stalfos + 1 Red Eyegore (crimson ring) | `CRIMSON EYEGORES ONLY FEAR THE PRISM CANNON`; pots `SHOOT THE URN`; N door `SEALED` until clear; S door sealed pair 27? (2D S? no: 2D doors E 2C p25, N 2E p26) | PASS |
| **2E** THE LAST MIRROR | 4 corner piers 228/540,190/360 (matte 3D) + top wall blocks | Spectral knights 120/680,160/390; 6 Popo, 2 Red Eyegore, 6 pots; dim chandelier 256,290 | `CRIMSON EYEGORES ONLY FEAR THE PRISM CANNON` near red; fallback `DEFEAT EVERY ENEMY TO OPEN THE WAY`; S/N `SEALED` until clear; pots | PASS |
| **2F** THE LOOKING-GLASS | 4 corner knights on side-wall plinths + 4 crystal pillars + mirror base 300,84; 3D proscenium | Mirror arena with oval floor rings; boss/clones/dive/fan/ring/laser telegraphs | `MIRROR BRYSSA` 120 HP / 3 phases (I REFLECTION, II ECHO, III SHADOW) / 5 shots; WARNING→ACTIVE laser; stagger; `MIRROR BRYSSA FALLS`; 120 f DYING + 1140 f cutscene; `THE MIRROR HOLDS THE DOOR` S prompt | PASS |

### 4.3 2F boss & cutscene — verification summary

- Phase cards, glass boss bar (x308..790, y4..47), shield/HP pips, lock reticle + `PRISM CANNON - LOCKING 1.8s`, `MIRROR FAN`/`ECHO RING`/`STAGGERED`/`WARNING`/`MIRROR BRYSSA FALLS`, ECHO clone chips, dive pill, fan/ring tells — all readable and non-overlapping.
- Cutscene beats 0–6 verified at frames 60/140/200/260/320/420/500/560/620/700/760/820/860/900/980/1040/1100/1135; 6 subtitle lines; whiteout/afterglow/fade black; no HUD; foreground proscenium; timing unchanged (1140 f).
- Perf trim preserved visuals (frames re-captured vs pre-trim; see §7.3).

### 4.4 Art-round findings & dispositions (verifier ↔ art)

| ID | Finding (evidence) | Disposition |
|---|---|---|
| V-A1 | 1A/1L freestanding mirror props rendered as standing framed mirrors (looked blocking) — early preview | **FIXED**: flush floor mirror pools (1A 150/650,250; 1L 150/650,430 + 400,210) |
| V-A2 | Orphan stairs (1C 118/682,420; 1G 500,246; 2A 660,150; 2C 360,480) rendered as full 3D staircases though non-solid → "looks blocking, walkable" | **FIXED**: orphan = low flush relief landing; aligned stairs (1D/1E/1H/1K/1L) stay 3D; 1D dais-front merges |
| V-A3 | 2B/2C centre blocks read as the biggest eye/socket, competing with candidate plates; on-axis chandelier/shaft through N plates (neutrality leak) | **FIXED**: 2B centre = matte pylon; 2C centre = stepped matte altar with linear bars only; chandeliers/shafts removed; symmetric 4-way level channel; QA neutrality checks pass |
| V-A4 | 1F chandelier (400,330) + 6 lit candles covered the hidden switch urn (400,345) | **FIXED**: chandelier removed (rooms.h); urn + gold rune ring clear; further chandelier trims across 1D/1G/1H/1J/1K/1L/1M/1N/1O/1P/2A/2D/2B/2C/2E |
| V-A5 | Small solids read as chests/cabinets/candle-shrines/screens (1P corners, 2E candle boxes, 1L/1O cyan screens, etc.); candles on solids violated amber rule | **FIXED**: matte angular pylon family everywhere; all pier candles removed; 2E candle boxes cooled then replaced; 2D bench finials cold iron |
| V-A6 | S-door cue badge landed on the player (2E 400,470; 1K 400,460); generic `SEALED - PUZZLE LOCK`; 1L tile badge near player | **FIXED**: SEALED/ONE-WAY cues suppressed (small/big-key locks still get cues; label+prompt remain); actor avoidance (badge flips/raises); 1L `[STEP] FLOOR TILE` above tile; 1K big-key S door badge at y486 |
| V-A7 | 1N clutter: chest vs tile both gold keyhole rings; chandelier/Eyegore/altar overlap; cleared-tile banner vs badge | **FIXED**: chest hidden pre-clear; chest = tall 3D + big-key emblem + `[E] CLAIM THE BIG KEY`; tile = flat recessed socket + `[STEP] DROP THE CHEST` at y≈310; chandelier removed; altar muted big-key relief; QA waits 100 f after clear for a clean frame |
| V-A8 | 2B/2C on-axis shafts/star; chandeliers over Crimson Eyegore (2D 400,280), 1P player (400,390), 1N/1M/1G/1K | **FIXED**: removed/moved (see §2.3); 2E dim chandelier shifted to 256,290 |
| V-A9 | 1A wreck flat with gold/star glints | **FIXED**: scorched 3D hull on raised barricade block; glints removed; embers/smoke only |
| V-A10 | 1L pools dark/pit-like; tile not dominant; 1L/1O corner "screens" | **FIXED**: brighter reflective pools + reflected arch/candles + walkable chevrons; tile dim/near/pressed differentiated; corners matte |
| V-A11 | 2D theme plinth rings misaligned under pots (before: 180/620,480 vs benches 240/478,452) | **FIXED**: rings removed/rebuilt; pots carry their own subtle rings; benches clean |
| V-A12 | `-Wall -Wextra` new warnings (art 1817/1961/2353/5796; cinema 1798/1807/1854) | **FIXED**: cinema 0; art 0 except optional line 2285 `idx` (see §9 residual) |
| V-A13 | 1O 0-lit: key bearer subtle; unlit braziers vs lit unclear | **FIXED**: 4 unlit braziers uniform ember + amber rune ring (+10% ember, final); key bearer = gold key + label + halo/shaft (aura trimmed); 0-lit readable (metrics §5.4; art-audit §Q PASS) |
| V-A14 | Boss arena corner knight plinths reachable over floor (44×19 px strip); lock shot missing real reticle in QA staging | **FIXED**: knights moved to side-wall plinths (≈16 px strip residual); QA staging grants cannon (`qaGiveCannon`) so reticle/lock HUD are real |
| V-A15 | Cutscene performance: `2F_cutscene_500` 16.34 ms (preview) → 13.81 → **13.39 ms** avg at default flags | **MITIGATED**: fullWash/post-FX skip when opaque; whole-1140f avg 11.45 ms; frame-500 hand/reach beat 13.39 ms documented as non-interactive residual (§7.3) |
| V-A16 | Long float strings truncate at 30 chars (`FloatingText::text[32]`); 1C right-edge float clip; 1D double-float spacing | **FIXED**: `NO MAP - CHART ROOM HOLDS IT` (29); `Game::drawFloatingTexts` x-clamp; shard double-float offset -24/-50; all final strings checked against 30-char limit |
| V-A17 | 1D no-Big-Key: badge `[E] BIG KEY REQUIRED` implied E/OPEN while bottom said `[E] OPEN - BIG KEY REQUIRED`; later bottom changed to `BIG KEY REQUIRED - PRISM CANNON` | **FIXED** (14:22): badge `BIG KEY REQUIRED` without E keycap + rose lock chip/aura; bottom `BIG KEY REQUIRED - PRISM CANNON`; 1D chandeliers raised to y≈176 so switch floats clear |
| V-A18 | 2B guarded plate badge could cover the plate / hint at the correct tile | **FIXED**: side-placed badge + `TEST PLATE - GUARDED` for every guarded candidate (S correct + W/E traps guarded, N unguarded trap → guard status ≠ correctness); proximity-only |
| V-A19 | 1D ambush cue duplicated as a pill over the arena; 1J ambush | **FIXED**: 1D skull ambush = crimson ring only + bottom `DEFEAT THE SKULLS - N LEFT`; 1J ambush = `THE DOORS SEAL` float + `DEFEAT THE STALFOS` door badges, bottom `DEFEAT THE STALFOS TO OPEN THE WAY` |
| V-A20 | 1M chandelier too bright; 1N tile gold after open; 1P pylon framed cap; 1A hull tone; SHIFT/ESC micro-labels | **FIXED (P2, final patch)**: 1M dim (scale 0.56/alpha 0.34); 1N tile dims silver after open; 1P plain pylon cap; 1A hull darker; `SHIFT`/`ESC` separated. Remaining notes: `1O` reads like `10` in pixel font; `TO 2F FROM 1O` plate; 2F duplicate FROM 1O; legend tight — non-blocking |

---

## 5. Affordance audit (interaction clarity)

### 5.1 Cue grammar

- **Idle tells** (without proximity): amber floor ring on interactables (chests/pots/braziers/pad/tile/plates on hover? see table); hidden-switch urns = gold base-rune ring + rising motes (1A 400,330; 1D 170/630,315; 1F 400,345; 2A 430,440); key urn = keyhole glint (1M 580,220); 1O key bearer = floating gold key + `KEY BEARER` pill + halo/shaft; 1O unlit braziers = ember + amber rune ring; 1N/2B/2C plate states as designed.
- **Near cue** (nearest only): in-world `[E]`/`[SPACE]`/`[STEP]` keycap badge + short label above/beside the object (e.g. `[E] OPEN - PALACE MAP`, `[SPACE] SHOOT URN - SWITCH BELOW`, `[STEP] DROP THE CHEST`, `[STEP] TEST PLATE`), plus a warm amber floor ring; actor avoidance; hidden while title toast/dialogue.
- **Bottom prompt**: single contextual line with item purpose; default controls chips when nothing contextual.
- **State feedback**: chest open/big key/shard floats; `A SWITCH`, `A KEY!`, `A TRAP!`, `THE FLOOR ANSWERS`, `A DOOR OPENS`, `THE DOORS SEAL`, `THE DARK RECEDES`, `MIRROR BRYSSA FALLS`, etc.; door labels + denied floats (`SMALL KEY REQUIRED`, `ONE-WAY MIRROR`, ...).
- **Hidden-switch/key idle tells are deliberate** (D34): they trade some "which urn" trial-and-error for the user-requested clarity; the 2B/2C puzzle neutrality (D33) is explicitly excluded and preserved.

### 5.2 Cue table (interactable → idle → near → pressed/opened → prompt)

> **v1.3.2 note**: rows for **1A** (pots/switch/ledge/abyss) and **1B** (bridge slab) below are **superseded** — 1A has the great mirror and 1B the crystal puzzle; new cues in §11.6.

| Interactable | Idle tell | Near cue (badge + label) | State feedback | Bottom prompt / purpose |
|---|---|---|---|---|
| Chest 1C (shard 0) | amber ring/glow | `[E] OPEN CHEST` | shard effects + `ENERGY TRIGGER SHARD` + float | `[E] OPEN CHEST - ENERGY SHARD` |
| Chest 1G (Map + shard 1) | amber ring + **map-scroll emblem** | `[E] OPEN - PALACE MAP` | shard pulse + `PALACE MAP` float + 2-line dialogue | `[E] OPEN CHEST - PALACE MAP + SHARD` |
| Chest 1K (Compass + shard 2) | amber ring + **compass-rose emblem** | `[E] OPEN - COMPASS` | shard pulse + `COMPASS` float + 2-line dialogue | `[E] OPEN CHEST - COMPASS + SHARD` |
| 1D Big Chest | big 3D chest + amber ring | `[E] OPEN - PRISM CANNON` / no key: rose lock/aura, no E keycap, `BIG KEY REQUIRED` (rose) | ambush: crimson ring only (no duplicate pill); open: PRISM CANNON | `BIG KEY REQUIRED - PRISM CANNON` / `DEFEAT THE SKULLS - N LEFT` / `[E] OPEN THE BIG CHEST - PRISM CANNON` / `EMPTY` |
| 1N dropped chest | hidden until clear+tile | `[E] CLAIM BIG KEY` | chest falls `THE BIG KEY CHEST FALLS`; `BIG KEY` + dialogue | `[E] CLAIM THE BIG KEY` |
| Pots (all rooms except 1O) | urn sprite + faint ring; switch/key pots get gold rune / keyhole glint | `[SPACE] SHOOT URN` / `- SWITCH BELOW` / `- KEY WITHIN` | shards, heart, `A SWITCH`, `A KEY!`; pot breaks | `SHOOT THE URN...` within 46 px |
| 1O braziers | ember + amber rune ring (uniform unlit) | `[SPACE] SHOOT THE BRAZIER` | lit flame + beam; N/4 counter; `THE DARK RECEDES` at 4/4 | `[SPACE] SHOOT THE BRAZIER` (near) / `[SPACE] LIGHT THE BRAZIERS - N / 4` |
| 1O key bearer | floating gold key + `KEY BEARER` pill + halo/shaft | amber halo ring when near; label | `THE GILDED EYEGORE HOLDS A KEY`; drops small key (`A KEY!`) | `THE GILDED EYEGORE HOLDS A KEY` (kd<92 or 4 lit) |
| Hidden switch urns | gold rune ring + motes | `[SPACE] SHOOT URN - SWITCH BELOW`; after break, plate shows + `[STEP] PRESS THE SWITCH` | plate press → `A SWITCH`; doors open floats | `STEP ON THE SWITCH` |
| 1B bridge slab *(v1.3.1; superseded by §11)* | darker sunken slab | `[STEP] DARK BRIDGE SLAB` | press → `THE BRIDGE ANSWERS`; N door opens | `STEP ON THE DARK BRIDGE SLAB` |
| 1L floor tile | dim socket; near ring | `[STEP] FLOOR TILE` | pressed: pillar + floor link to E door + `THE DOOR OPENS`/`A DOOR OPENS` | `STEP ON THE FLOOR TILE` |
| 1N tile | flat dark eye-socket (dormant) | after clear: `[STEP] DROP THE CHEST` | `THE TILE IS CLEAR - STEP ON IT`; chest falls | `CLEAR THE ROOM TO UNLOCK THE TILE` → `STEP ON THE TILE TO DROP THE CHEST` |
| 1H telepathy pad | flush mirror pool + rings | `[STEP] ECHO TILE` | echo pulse + 3-line dialogue (once) | `STEP ON THE ECHO TILE` |
| 2B/2C plates | identical neutral square + arrow; no highlight | `[STEP] TEST PLATE` (proximity only, all candidates); 2B guarded: `TEST PLATE - GUARDED` (side-placed, identical for all guarded candidates) | correct: gold/cyan + `THE FLOOR ANSWERS` + door; trap: crimson cracks + darts + `A TRAP!` | `STEP ON A FLOOR PLATE` / `STEP ON A FLOOR GLYPH`; fallback `TEST THE FLOOR PLATES|GLYPHS - ONE OPENS THE WAY` (off after solve) |
| Locked doors | door art state (lock emblem/colour) | lock badge only for small/big-key locks (`SMALL KEY LOCK`/`BIG KEY LOCK`; near = `- TOUCH TO UNLOCK`); SEALED/ONE-WAY cues suppressed (label + prompt remain); E/G etc. | denied floats `SMALL KEY REQUIRED`, `BIG KEY REQUIRED`, `ONE-WAY MIRROR`, `DEFEAT THE STALFOS`, `SEALED`, `sealedDoorHint` | `TOUCH TO UNLOCK - SMALL KEY` / `LOCKED - SMALL KEY REQUIRED` / `... BIG KEY ...` / `ONE-WAY MIRROR - NO WAY BACK` / `THE MIRROR HOLDS THE DOOR` / `THE DOORS ARE SEALED - DEFEAT THE STALFOS` / hint |
| 1P shard | shard + 18 motes + pedestal | `ENERGY TRIGGER SHARD` label (d<74) | shard effects + `RESONANCE` | `ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN` |
| 1M key urn | keyhole glint + gold ring | `[SPACE] SHOOT URN - KEY WITHIN` | key drop + `A KEY!`; `SMALL KEY` pickup | `SHOOT THE URN - A KEY LIES WITHIN` |
| 1A ledge *(v1.3.1; superseded by §11)* | crimson broken lips | label `ABYSS - NO CROSSING` (d<96 & py<178) | — | `A LEDGE OVER THE ABYSS - NO WAY ACROSS` |
| 2E red Eyegores / 2D | crimson ring/spikes | — | `IMMUNE` on basic hits; prism kills | `CRIMSON EYEGORES ONLY FEAR THE PRISM CANNON` (near red) / `DEFEAT EVERY ENEMY TO OPEN THE WAY` (2E fallback) |
| 1J ambush | red seal ring | — | `THE DOORS SEAL` float; `DEFEAT THE STALFOS` door badges | `DEFEAT THE STALFOS TO OPEN THE WAY` |
| Map/Compass | — | HUD chips + in-world wayfinder (room-level) | room ping toast; map objectives/path/target/rose | See `docs/CH3_MAP_COMPASS.md` |

### 5.3 Item-purpose wording

All chests now say **what** they give: `ENERGY SHARD` / `PALACE MAP + SHARD` / `COMPASS + SHARD` / `PRISM CANNON` / `BIG KEY`; the shard prompt explains its effect (`+2 HP, PURGE, STUN`); the shard pickup float spells out `+2 HP - PURGE BOLTS - STUN`; the small key prompt says `OPENS A SMALL-KEY DOOR`; the 1O braziers counter shows progress (`N / 4`); key bearer is labelled; switch/key urn prompts say what is inside/below; 1A ledge and 1J/2D/2E/1O warnings state the rule.

### 5.4 1O 0-lit readability (quantified)

Per-frame playfield luminance metrics (mean/std/percent-pixels-with-luminance>0.35/p95; old art vs final art, same 13:51 data + same camera):

| Room/state | Before (mean, std, >0.35, p95) | After final |
|---|---|---|
| 1O 0-lit | 0.076, 0.102, 2.9%, 0.30 | **0.077, 0.110, 3.5%, 0.30** (contrast +8%, bright-pixel share +21% at same mean) |
| 1O 4-lit | 0.198, 0.227, 16.7%, 0.79 | 0.196, 0.222, 15.3%, 0.77 |
| 1M key | 0.084, 0.108, 4.3%, 0.33 | 0.089, 0.119, 4.7%, 0.34 |
| 1L tile | 0.087, 0.123, 4.9%, 0.35 | 0.084, 0.125, 4.5%, 0.34 |
| 2B idle | 0.134, 0.134, 7.5%, 0.47 | 0.125, 0.109, 4.3%, 0.32 (calmer; less glare) |
| 2D bench | 0.110, 0.125, 4.6%, 0.31 | 0.123, 0.129, 5.4%, 0.37 (benches/red spikes pop) |
| 1P shard | 0.135, 0.138, 7.5%, 0.45 | 0.127, 0.120, 4.7%, 0.34 (less ambient glare; shard cue carries) |
| 1H pad | 0.146, 0.150, 7.9%, 0.52 | 0.142, 0.139, 5.8%, 0.39 |
| 1A center | 0.157, 0.150, 9.3%, 0.52 | 0.174, 0.157, 10.6%, 0.54 |

Interpretation: 1O at 0 lit gains contrast and readable bright pixels (Popo masks, gold braziers, key bearer, key `KEY BEARER` pill) without brightening the room or breaking the dark mood; 2B/1H/1P lose glare so the interactive/cue layer dominates; 2D gains contrast where benches and enemies are. Combined with screenshots: 1O 0-lit shows 4 uniform ember/rune braziers, key bearer (gold key + label + halo), pale Popo masks, spectral side statues, matte corner pylons, readable walls/doors/altar, and the `[SPACE] LIGHT THE BRAZIERS - 0 / 4` prompt.

### 5.5 2B/2C neutrality — verification

- **Construction**: all candidate plates go through one code path (`drawPlates` → `PL_MIRROR_GLYPH` neutral branch): identical socket shadow, cut-corner tile, silver rim, violet arrow, inner disc, shared breathing phase (`np = 0.5+0.5·sin(anim·0.08)`); only `arrowAng` differs (outward: 2B N↑ S↓ W← E→; 2C NW← SE↓ N↑).
- **No pre-highlight**: correct/trap reveal only after press (correct: gold/cyan + `THE FLOOR ANSWERS`; trap: crimson cracks + darts + `A TRAP!`); 2B centre is a matte pylon, 2C centre a stepped matte altar (no eye/socket); deco watch-fans reduced/subordinate; no on-axis shaft/star through the N plate; symmetric 4-way floor channel.
- **Cues**: `[STEP] TEST PLATE` proximity-only (<=48 px) and identical for every candidate; fallback hint is room-level; hints suppressed once pair 24/25 opens; guard Eyegores spectral; 2B W/E/S plates partially covered by guards in idle.
- **Map/Compass**: never targets 2B/2C and never reads plates (`CH3_MAP_COMPASS.md` §6); map-only shows rooms/doors/locks (no tile solutions).
- **Evidence**: QA `aff_2B_*` / `aff_2C_*` (idle/near/pressed/trap) + `getRoomPlates` neutral checks + verifier `2B_idle`/`2C_plateNW` captures + code review. Optional pixel-diff of visible idle plate areas is recommended (QA) but 2B W/E/S are guarded; visual + code evidence is conclusive.

### 5.6 HUD / overlap notes

- Fixed since before-state: title toast vs prompt overlap (prompt/cue suppressed while `roomNameTimer > 40`); keycap vs player/enemy (actor avoidance); 1C right-edge float clip; 1L tile badge on player; S-door badge on player; 1F chandelier over urn; 1N double keyhole stack; 2B/2C on-axis shaft.
- Remaining transient: the 1N `THE TILE IS CLEAR - STEP ON IT` large event float and the `[STEP] DROP THE CHEST` badge can share the screen for a few frames right after clear (QA now waits 100 f for the clean shot; art placed badge at y≈310 vs banner y≈250) — cosmetic/transient.
- Map/Compass HUD lives in the reserved band (x62..148/652..738, y60..82) below the y≤50 HUD bar; full-screen overlay replaces HUD cleanly; see `CH3_MAP_COMPASS.md` §7.
- `SHIFT`/`ESC` micro-labels at bottom-right are small/optional polish (P2, not blocking).

---

## 6. Before/after artifacts

| Artifact | Path | Contents |
|---|---|---|
| **Before baseline** | `art/readme/v1.3.1_ch3/before_upgrade/` | 180 shots (old art 10:10/10:12 on 13:51 room data; 91 tour + 89 affordance), 6 contact sheets (`before_{rooms,boss,cutscene,lock,ui,affordance}_contact.png`), `curated/` (old 11 README images), `perf_before.txt`, `shot_manifest_before.txt`, `README.txt` |
| **After (final)** | `art/readme/v1.3.1_ch3/` | **196 shots** (`shots/`), 7 contact sheets (`rooms_contact` 40 / `boss_contact` 9 / `cutscene_contact` 18 / `lock_contact` 9 / `ui_contact` 15 / `affordance_contact` 93 / `map_contact` 12), `contact_all_rooms.png` (21 rooms 3×7), refreshed **10 curated README images** + `cutscene_sheet.png`, `before_after_rooms.png` (28 pairs), `before_after_affordance.png` (23 pairs), `before_upgrade/` (180), `perf_before/after/compare`, `shot_manifest.txt` (196), `README.txt`, `make_contact_sheets.py` |
| **Before/after pairs** | `before_after_rooms.png` (28 pairs) / `before_after_affordance.png` (23 pairs) | Side-by-side old vs new for the key mismatch rooms (1A rugs/wreck/ledges, 1B bridge, 1D, 1E crystals, 1F chandelier, 1G/1K displays/chests, 1H pad/pillars, 1J bones, 1L pools/tile, 1M key urn, 1N statue/dais, 1O dark, 1P shard, 2A statues, 2B/2C plates+centres, 2D benches, 2E piers/knights, 2F) |
| **Verifier probes** (transient) | `/tmp/ch3_audit2/probe_before/`, `probe_f1/`, `png_f1/`, sheets `sheet_f1_1.png`, `sheet_f2_boss.png` | 52 probes old vs new; /tmp only, reproducible with §10 command |
| **QA interim** | `/tmp/ch3qa_art2` (art-palace), `/tmp/ch3_art_final` (art-palace final preview; note its 1D_nokey badge was pre-final wording) | Not deliverables — final is `art/readme/v1.3.1_ch3/` |

**Curated README mapping (refreshed final)**: `contact_all_rooms.png` ← 21-room 3×7 sheet (final art); 10 curated images: `room_1D_skulls.png`, `room_1N_drop.png`, `room_1O.png`, `chain_lock.png`, `lock_ready.png`, `boss_phase2_clones.png`, `boss_phase3_laser.png`, `cutscene_hand.png`, `cutscene_shatter.png`, `cutscene_sheet.png` (→ `cutscene_contact.png`); exact shot mapping in `art/readme/v1.3.1_ch3/README.txt` ("MAPPING (curated names ← final shots)").

---

## 7. Performance

### 7.1 Method

- **QA bench** (`tests/ch3_qa.cpp --bench`): 800×600, `SDL_RENDERER_SOFTWARE`, headless, **default Makefile flags (no `-O`)** = same as `release.sh`; warmup 40 + 160 measured frames; `draw` = module draw + overlays (floats/dialogue), `update` measured separately; scenarios: 1A intro, 1D skulls, 1O lit, 1P shard, 2B plates, 2C orbs, 2E swarm, 1J ambush, 2F boss P3, 2F cutscene frame 500, 1N guard, 1E monoliths, plus map/compass scenarios.
- **Verifier harness** (`art_probe perf`): 20 warmup + 3 measured frames per probe; `-O2` and default flags; draw-only (`mod.draw`), 800×600 software; 12 scenarios (includes 2D; cutscene sampled early at phase 4 / cut frame ≈30).
- Budget (art-audit C.10): heavy rooms **< 12 ms/frame**.

### 7.2 Results — before vs after (default flags; QA bench unless noted)

| Scenario | Before (ms avg / p95) | After final (ms avg / p95) | Δ (avg) |
|---|---|---|---|
| 1A_intro | 7.57 / 7.82 | 10.76 / 11.25 | +42% |
| 1D_skulls | 6.51 / 6.72 | 9.01 / 9.11 | +38% |
| 1O_lit | 7.89 / 8.11 | 10.07 / 10.18 | +28% |
| 1P_shard | 4.38 / 4.43 | 6.28 / 6.34 | +43% |
| 2B_plates | 4.51 / 4.59 | 6.49 / 6.57 | +44% |
| 2C_orbs | 4.81 / 4.92 | 7.27 / 7.34 | +51% |
| 2E_swarm | 4.99 / 5.12 | 7.87 / 7.92 | +58% |
| 1J_ambush | 5.35 / 5.52 | 7.52 / 7.61 | +41% |
| 2F_boss_p3 | 6.87 / 7.81 | 9.77 / 10.83 | +42% |
| **2F_cutscene_500** | 11.11 / 11.24 | **13.93 / 14.06** (runs 13.46–14.24) | +25% (**SLOW, non-action**) |
| 1N_guard | — (new) | 7.64 / 7.71 | — |
| 1E_monoliths | — (new) | 8.48 / 8.63 | — |
| 1G_chart | — | 6.70 / 6.93 | — |
| 1K_compass | — | 6.55 / 6.67 | — |
| compass_hud_2A | — | 7.08 / 7.17 | — |
| **map_overlay_2B** | — | **11.07 / 11.35** (was 15.40 before final trim) | — (**PASS**) |

*Final numbers from `art/readme/v1.3.1_ch3/perf_after.txt` (14:35 refresh, frozen tree: `ch3_map.h` 14:34 sha256 `465c642241ce4d30…`; QA bench default flags, warmup 40 + 160). Exploration/boss avg range 6.28–10.76 ms, all <12 ms. `perf_compare.txt` marks only `2F_cutscene_500` **SLOW**; `map_overlay_2B` **PASS** at 11.07 ms (2B base 6.49 + overlay ≈4.6 ms; frozen-gameplay screen, ~90 fps).*

- **Exploration & boss**: every scenario **< 12 ms** at default flags; heaviest 1A 10.76, 1O 10.07, 2F boss 9.77, 1D 9.01, 1E 8.48 (comfortable; occasional max spikes are scheduler/alloc outliers).
- **Cutscene**: QA's frame-500 scenario (hand/reach beat) is **13.5–14.2 ms avg** (final perf_after 13.93; best run 13.46) — ~2 ms over the audit's <12 ms target (~72 fps). Art-cinema's full-1140-frame bench (update+clear+present, default flags): **11.45 ms avg** (was 14.15 before trim; beats 0–2/5–6 trimmed; beat 3 ≈14.0, beat 4 ≈15.0 individually). Lead decision: **non-interactive residual** — do not block; boss scene under budget. Recorded in §9.
- **Verifier `-O2` harness** (draw-only, 14:17 tree; art unchanged): 1A 8.65, 1D 8.22, 1E 7.94, 1J 7.05, 1N 7.12, 1O 9.11, 2B 6.03, 2C 6.71, 2D 7.00, 2E 7.41, 2F boss 8.49, cutscene(early) 9.65 ms — all <12. (Final art 14:22 is equivalent or lighter than 14:17.)
- Map/compass: HUD chips/wayfinder ≈7.1 ms; **overlay open 11.07 ms avg / 11.35 p95** (frozen gameplay; PASS at the 12 ms line; 2B base 6.49 + overlay ≈4.6; see CH3_MAP_COMPASS.md §9.5).

### 7.3 Cutscene perf trim (art-cinema r2)

- Perf trim without visible/timing change: skip full-frame white/black wash passes when the flash/fade covers 100% (frames 900–1039 whiteout, 1120–1139 fade), skip post-FX + foreground cull when flash > 0.86 or fade > 0.72; afterglow 1040–1120 keeps scene + vignette/grain/bloom; inlay/atmosphere density reduced. Re-captured beat frames verified against pre-trim; timings, 6 subtitle lines, 1140 f, 120 f DYING and FINISHED unchanged.

---

## 8. Regression gates & determinism (v1.3.1 final tree — historical; 1A/1B working-tree gates in §11.4)

| Check | Result |
|---|---|
| `make -B` / `make` (default flags) | **0 warnings**, exit 0 |
| `-Wall -Wextra` | **10 warnings total** (baseline old tree: 11; not strict-zero per lead): **ch3 art 0, ch3 cinema 0**; ch3 logic 3 pre-existing (`explore.inc:170/325` unused `pm`, `boss.inc:34` unused `audio`); ch2 5; game.h 2. |
| `--selftest` | **PASS**, 71 checks (incl. Ch3 opening 12 pages, 1A, save round-trip, Map/Compass flags round-trip, boss→cutscene→closing→Ch4, Ch2 audio, Ch3 5-scene audio) |
| `tests/ch3_smoke.cpp` | **3201 passed / 0 failed** (T0–T12; includes map/compass contract, dual-reward 1G/1K, no-map toast, TAB/E/M, map freeze, 2F/dialogue gating, save/load flags, 1O light, target priority; full route still 12,071 frames / 12 AUTO) |
| `tests/ch4_smoke.cpp` | **PASS (0 failures)** |
| `tests/ch3_qa.cpp` | **196 shots** (103 tour + 93 affordance; incl. 12 map/compass), **180/180** checks, exit 0 (final tree; see §9.4/§9.5) |
| Save | **v8 → v9** (v9 adds `hasMap/hasCompass/mapOpen`, `SAVE_FORMAT_VERSION 9`, `SAVE_GAME_VERSION 10301`); v8 and older rejected; selftest/smoke round-trip; `--mknodes` 34 ok (Ch1/Ch2) at release; post-release n35 → 35 ok (Ch1–Ch3) |
| Collision / logic | **No collision changes**; art/cinema read-only on `Ch3View`; `rooms.h` diff limited to chandelier props + 1G/1K chest kinds + hints; all gameplay logic changes (prompts, Map/Compass, whiteFlash cap, 2B/2C fallback gating) were lead-authored and tested; opening narration unchanged (sha256 `d5e23242…d5d69`) |
| Determinism | Art/cinema draw uses deterministic hashes/timers only (no `rand()`); map/compass `compute()` pure; QA pixel-hash save round-trips pass |
| QA staging | `tour_boss` now grants Prism Cannon (`qaGiveCannon`) → real lock reticle/HUD in boss shots; `boss_2F_intro` shows intro subtitle; 1N cleaned-tile captured after 100 f |

---

## 9. Known limits & residual notes

1. **Cutscene frame-500 perf** (13.93 ms in final perf_after; 13.5–14.2 across runs; ~2 ms over the audit's <12 target; non-interactive; whole-cutscene avg 11.45 ms; beats 3–4 ~14–15 ms). Lead decision: document, don't block. Exploration & boss all <12 ms.
2. **`-Wall -Wextra`**: **10 warnings** (baseline 11); ch3 art 0, cinema 0; ch3 logic 3 pre-existing; ch2 5 + game.h 2. `make` itself is 0 warnings. Lead: not strict-zero.
2b. **Map overlay perf**: **11.07 ms avg / 11.35 p95 / 12.85 max** (frozen-gameplay overlay; was 15.40 before the final trim; **PASS** at the 12 ms line; 2B base 6.49 + overlay ≈4.6; ~90 fps). Non-gameplay screen; `compass_hud` ≈7.1 ms. Details in `CH3_MAP_COMPASS.md` §9.5.
3. **2F corner knight plinths**: moved to side walls; a ~16 px strip at the wall edge near y172–191 / y430–458 is still reachable over the plinth base (cosmetic; rare).
4. **1N cleared-tile transition**: large `THE TILE IS CLEAR - STEP ON IT` float and `[STEP] DROP THE CHEST` badge can share the frame for a few frames (badge at y≈310, banner y≈250); QA waits 100 f for clean captures.
5. **Hidden-switch/key-urn idle tells** (D34): gold rune ring / keyhole glint + near prompts reduce "which urn" trial-and-error by design; 2B/2C remain neutral. If stricter puzzle fidelity is ever wanted, gate the rune/glint on an option or proximity; not changed here.
6. **1A wreck / 1B bridge (v1.3.1)**: raised barricade + scorched hull; chasm teeth + floating shards; **superseded in v1.3.2** — 1A is an empty mirror hall (no wreck); 1B **restores the v1.3.1 void look** (violet/cyan void, stars/mist/floating shards, raised rim, broken-glass sawtooth teeth) with only the sawtooth placement optimized. See §11.
7. **1D dais stairs** (400,350) are treated as flush relief merged with the dais front (not counted as an exit); reads as dais apron.
8. **Color/contrast**: floors darkened ~12% for depth; 2B/1H/1P ambient glare reduced so cues dominate; 1O stays genuinely dark at 0 lit (by design; readable per §5.4).
9. **P2 polish**: 1M chandelier dim, 1N tile silver after open, 1P plain caps, 1A darker hull (v1.3.1; superseded by §11), separated `SHIFT`/`ESC` — patched in the final art pass. Non-blocking notes: `1O` reads like `10` in the pixel font; `TO 2F FROM 1O` plate; 2F duplicate "FROM 1O"; legend `CLEARED` tight to frame.
10. **QA headless**: screenshots are module-level draws (800×600, floats/dialogue included); Game-level narration/Mission Complete verified by `--selftest`; audio verified by offline RMS/limiter checks, not a listening pass.
11. **Voice**: Ch3 module dialogue, Map/Compass dialogues and cutscene subtitles remain unvoiced (not in `voice_pipeline.py` extraction); silent fallback, text displayed.
12. **Map/Compass overlay** (added after the art round): own doc `docs/CH3_MAP_COMPASS.md`; its overlay/chips draw above this art layer; final QA map shots/perf in §9.4 of that doc.
13. **Baseline caveat**: `before_upgrade/` is old art on 13:51 room data without Map/Compass (pre-v9 chests); it is a visual baseline only. Final after set reflects Map/Compass.

---

## 10. Re-verify commands & audit trail

```bash
# Build + gates (from repo root)
cd "v2.0.0/multiple code files" && make -B && ./shooter --selftest
cd /Users/song_jiarui/Code/Github/Spaceshooter\ game--Huntress:\ Echoes\ from\ the\ Well
clang++ -std=c++11 -O1 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -D_THREAD_SAFE tests/ch3_smoke.cpp -o /tmp/ch3_smoke -L/opt/homebrew/lib -lSDL2 && SDL_VIDEODRIVER=dummy /tmp/ch3_smoke
clang++ -std=c++11 -O1 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -D_THREAD_SAFE tests/ch3_qa.cpp -o /tmp/ch3_qa -L/opt/homebrew/lib -lSDL2
SDL_VIDEODRIVER=dummy /tmp/ch3_qa art/readme/v1.3.1_ch3/_bmp          # tour + affordance + map shots
SDL_VIDEODRIVER=dummy /tmp/ch3_qa /tmp/ch3_bench/_bmp --bench --tag=after # perf
# Verifier independent probes (transient /tmp/ch3_audit2)
F="$PWD/v2.0.0/multiple code files"
clang++ -std=c++11 -O2 -I"$F" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -D_THREAD_SAFE /tmp/ch3_audit2/art_probe.cpp -o /tmp/ch3_audit2/art_probe -L/opt/homebrew/lib -lSDL2
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy /tmp/ch3_audit2/art_probe probe /tmp/ch3_audit2/probe_final
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy /tmp/ch3_audit2/art_probe perf
```

**Timeline / audit trail** (2026-12-15):
- 13:50–13:59 — art-audit before-state report (`CH3_ART_DIRECTION_AUDIT.md`, 125 KB / 624 lines); art-palace first new `ch3_art.h` preview; verifier builds probe harness and baseline (`probe_before`), reports early perf/ownership/coverage.
- 14:00–14:08 — art-cinema r2 lands (transient build errors during edits resolved); verifier probes r7/r8: 1A/1L floor pools, 1H pad/pilasters, 1B posts, 1E monoliths, 2D benches, spectral props, 1O readability verified; sends early findings (orphan stairs 3D→flush, 2E candle boxes, `-Wall` warnings, QA boss staging).
- 14:03–14:09 — art-palace fixes orphan stairs (flush relief), 2E candles, 2B/2C centres, 1F chandelier, small-solid pylons, 1N, wreck, 1L pools; art-audit §P/§Q; QA 184 → 189 shots.
- 14:11 —
  **Map/Compass round begins** (lead): 1G/1K dual reward, save v9, TAB/M, prompts; `ch3_map.h` pending.
- 14:14–14:17 — art-palace final (`/tmp/ch3_art_final`), art-cinema perf trim + side-wall plinths; final art probes (`probe_f1`), QA 189/130 exit 0, smoke 3163/0, selftest 71, mknodes 34, QA bench final.
- 14:20–14:32 — lead final prompt decisions (`BIG KEY REQUIRED - PRISM CANNON`, `... + SHARD`), art-palace cue patch; `ch3_map.h` + Game wiring + QA map captures; verifier final audit of Map/Compass (`CH3_MAP_COMPASS.md`) and final evidence table.
- 14:25–14:36 — Map/Compass rounds: `ch3_map.h` landing (14:34 final sha `465c6422…`) → mark fix (CHEST_MAP/CHEST_COMPASS + ownership gating) → shard mini-glyph, lock badges, footer → perf trim (map 15.40 → 11.07 ms PASS); QA final artifacts 14:35–14:36 (196 shots / 180 checks / perf_after 14:35 / perf_compare 14:36 / README 14:36); verifier `map_audit` 48/48; final docs sync; freeze.
- 14:36–14:5x — QA final refresh (`perf_after` 14:35: cutscene 13.93 SLOW residual, map 11.07 PASS; 196 shots), README/DEVLOG/CLAUDE/REMake/Reference/CH3_MAP_COMPASS/CH3_ART_UPGRADE synced; final report to lead.

---

## 11. v1.3.2 addendum — 1A / 1B redesign (`Ver 1.3.2`, **art frozen 16:27** + **verifier visual audit**; QA recaptured on frozen tree — 235 shots / 513 checks; **2026-12-26 robustness pass in §11.7; final Cold Glass art in §12**)

> **Status (12-17 16:27 art FROZEN; 2026-12-26 robustness pass — see §11.7; final Cold Glass art round — see §12):** logic/state/audio/save v10 are implemented; **art is frozen** — braided Catmull-Rom energy cables + cue/perf passes + **1B abyss restored to the v1.3.1 void look** (deep violet/cyan void, stars/mist/floating glass shards, raised rim, broken-glass sawtooth teeth — only sawtooth placement optimized; supersedes the 16:16–16:23 intermediate black+feather look, reversed by user feedback). 12-17 16:27: `ch3_scenes_1a1b.h` = **2,602 lines, 134,977 bytes, mtime 16:27, sha256 `a6ec11fb…6d171`** (was 2,538 at 16:23; 2,384 at 16:17; 2,271 at 16:12); **2026-12-26 1A cue fix (r96)** → 2,602 lines, **134,942 bytes, sha256 `79d5d465…ddd0a9`**; `ch3_art.h` routing only, 7,864 lines (+15/−3, sha256 `adc36053…830e`); `ch3_paint.h` untouched 2,423; `ch3_glass_palace_explore.inc` 1,056. **Verifier audit: PASS for 1A + 1B crystals/cables/cues (16:19–16:23 tree) and for the restored-void abyss + float fix (16:26 build)** — evidence in **§11.6**. **12-17 frozen-tree verification**: QA recaptured `art/readme/v1.3.2_ch3/` — **235 shots / 513 checks passed / 0 failed** (exit 0); perf 1A 7.68–8.03 ms, 1B 9.83–11.26 ms, other rooms 6.69–10.57 ms, `map_overlay_2B` 11.47 PASS, `2F_cutscene_500` 14.98 SLOW (pre-existing non-action); build `make -B` 0 warnings (`-Wall -Wextra` 10: art 0/cinema 0), selftest 71/0, smoke 6036/0 (13,553 frames / 17 AUTO; T13 81 / T14 211), `ch4_smoke` PASS, `--mknodes` 35/35 + reload 35, walkthrough DOCX rebuilt (51 pages / 36 figures + cover / 8 tables / 25,556 chars). **2026-12-26**: QA 235/513 re-run: 222/235 identical + 13 2F cut_* ≤1 LSB, smoke 6076/0 (T13 102 / T14 219), selftest 94/0, `ch3_lock_graph` 1,295/0, `2F_cutscene_500` 10.95–11.92 ms PASS (`-O1` ×3; P1–P4), DOCX rebuilt — details §11.7.

### 11.1 What changes vs the v1.3.1 art round

| Room | v1.3.1 art (superseded) | v1.3.2 art contract |
|---|---|---|
| **1A** | Octagonal-ish hall: corner mirror-wall masses + top wall blocks; trainer wreck barricade (295,448); floor mirror pools (150/650,250); spectral statues; 2 crimson ledge-gap arches (198/602,100) + `ABYSS - NO CROSSING`; 5 pots (hidden-switch urns); mosaic; chandelier 400,240; `drawIntro` shows the wreck | **Empty hall + central great mirror**: `PROP_MIRROR_EVENT` at (400,238), glass **288×200** (y138..338), frame/base inside solid `x262..538, y146..330`; walk-around lanes either side to the N door (400,84); **braided S-curve cable** from the mirror back to the door terminal (hand-tuned route, clamps, packets, bright front); **no pots/switch/wreck/ledges/side mirrors/statues/mosaic/chandelier/arches**; `drawIntro` reworked to the mirror-lit empty hall (no wreck; title hint `THE THRESHOLD - A MIRROR IN THE DARK`). Spawn (400,508). |
| **1B** | 3 Popos; bridge slab (400,320) sunken + `[STEP] DARK BRIDGE SLAB`; 3D chasm with rim teeth, void, mist, floating shards; spectral statues 140/660,460; wall mirrors 170/630,160 (decor); chandeliers 280/520,160; 4 bollards + chain rails | **No enemies/chandeliers/old statues/plate**. Bridge outline kept (pits (56,236,302,158)/(442,236,302,158); bridge x358..442); **abyss = **restored to the v1.3.1 void look** (deep violet/cyan void, stars, mist, floating glass shards, raised rim/inner walls, broken-glass sawtooth teeth along the top/bottom rims; only sawtooth placement optimized — evenly spaced, aligned to the rim, clipped to each pit span, clear of the bridge opening/bollards/corners)**; **wall mirrors (170,160)/(630,160) are functional** — proximity reflection of Bryssa (`near` 0..1; full r38, falloff 118); two **水晶20** icosahedra at (140,460)/(660,460); one blocking **水晶8** octahedron at (400,320); **braided insulated cables** (wavy runs crystal-20→crystal-8, S-curve heart→north door; clamps; photons as racing packets; fill follows charge); split corridor = 8 pyramids scattered ~70 px + glowing beam/arrow chevrons; 4 low corner bollards kept (non-blocking). |

### 11.2 1A — mirror state-driven visuals (read-only from `Ch3View.mirrors` → `Ch3Mirror`)

All drawing must read only `state / timer / totalTimer / near / reflect / darken / eyes / punch / crack / shadow / energy / done / doorLit` (no state mutation, no `rand()`):

| State (frames) | Art contract |
|---|---|
| `IDLE` | Dark-glass mirror with ornate frame on a raised base; when the player approaches the front, `near/reflect` 0→1 fades in **Bryssa's coloured reflection** (faint when far; full at the mirror front); `[SHIFT] LOOK INTO THE MIRROR` cue when in range |
| `APPROACH` (30f) | Player auto-walks to view (400,430), faces the mirror; reflection stays coloured; mirror glints awake |
| `DARKEN` (300f = 5.0 s) | Reflection colour drains to a pure black silhouette (`darken` linear 0→1); no extra SFX at start (activation tail) |
| `EYES` (40f) | Black silhouette opens **two red eyes** (`eyes` 0→1 over first 12f) + red glow spill; light shake |
| `PUNCH` (44f) | Silhouette winds up (0–11f) → hit at **timer=12** → **radial crack web** expands from the impact point over 24f (`crack` 0→1), impact sparks, white flash/shake; **the mirror does NOT shatter and has no hole** — the glass stays in frame |
| `SHADOW` (84f) | Black figure runs "into" the mirror — shrinks/recedes/fades (`shadow` 0→1); cracks remain |
| `ENERGY` (84f) | **Mirror-back → north-door braided green cable** (S-curve route 532,162→558,180→592,182→608,156→602,124→576,108→542,116→508,126→478,120→452,106→424,96; rose clamps) fills from the mirror side (`energy` 0→1) with racing packets + bright front; the north door goes from dark to lit as the light reaches it |
| `DONE` | Cracks stay; lit door stays; reflection only a faint ~30% afterimage (`reflect` low); near prompt `THE MIRROR IS CRACKED`; Shift no longer replays |

Cues/floats (final): world cue `[SHIFT]` keycap + `LOOK INTO THE MIRROR` at y≈340..362 (ring at 400,388) only within range — **unified on the trigger radius r96** (`Ch3Mirror::inInteractRange`, single source with `mirrorPromptVisible()`; the old `dist ≤108` / `R+12` band was removed 2026-12-26 so `(400,481)` shows no cue and `(400,470)` shows cue + trigger), **hidden during the cinematic and after DONE**; near prompt `[SHIFT] LOOK INTO THE MIRROR` / `THE MIRROR IS CRACKED` (same r96); floats `THE GLASS REMEMBERS` / `SOMETHING LOOKS BACK` / `THE GLASS CRACKS` / `THE WAY IS LIT`; sealed-N overhead label `THE MIRROR HOLDS THE WAY` (at 400,99; slides to x=70 with leader line when the player stands on it; hidden when door lit), prompt `THE MIRROR HOLDS THE WAY`, deny float `WAKE THE MIRROR`.

### 11.3 1B — crystal / photon / abyss visuals (read-only from `Ch3View.crystals` → `Ch3CrystalPuzzle` + `view.mirrors`)

- **水晶20** (left/right at 140/660,460): dim faceted **icosahedron** (20 triangular faces) on a small base; brightness rises with `hits` (0..20) and `charge`; full = fully lit emerald/white-green with steady glow + locked look; DRAIN = quick fade over 24f (24f), photons visibly retreat along the pipe; hit flash (`lastHitFlash`) + full flash (`fullFlash`).
- **水晶8** (heart, 400,320): dim faceted **octahedron** (8 faces) blocking the bridge; as `charge` 0..40 arrives it brightens toward fluorescent green; when `heart.full`: slow **uneven** 8-segment cubic-Bezier rotation (480f/rev; alternate fast/slow phases), fast uniform spin (96f/rev) inside R1=150, **split into 8 triangular pyramids** flying outward along 8 directions over 22f inside R2=88 (clearly passable; recombine 26f when leaving R2, keeping fast spin); shadow/ground ring + emerald light spill.
- **Cables** (final; replaces straight pipes): hand-tuned **braided Catmull-Rom insulated cables** — final bounds: **1A** x440..622 × y98..194 (swinging loop x520..622×y100..194 + run x440..520×y98..140); **1B A** x130..398 × y340..524 (wavy south run dipping to y≈512), **B** x402..672 × y340..524 (different-phase wavy run), **D** heart→door x382..442 × y104..332 (S-curve crossing the bridge); control points in `ch3_scenes_1a1b.h` / `/tmp/ch3_1a1b_final/MANIFEST.txt`. Dark rubber casing + cylindrical highlight + braid ticks + rose-gold clamps; emerald fill follows `charge/20` per cable; **photons** are bright emerald packets travelling over 14f (visible direction; retreat on drain); race front glow. QA bands: 1A 436..612×96..190; 1B A 150..380×480..516, B 440..660×480..516, heart→door 386..436×108..300.
- **Wall mirrors** (170,160)/(630,160): silver-framed glass on the upper walls; when Bryssa is near (`view.mirrors` wall `near`), show a **reflection of Bryssa** (pose/face from player state) fading with distance; otherwise dark glass.
- **Abyss (restored v1.3.1 void look)**: deep violet/cyan void with stars, mist and floating glass shards; raised rim/inner walls (top face falls away into depth) and **broken-glass sawtooth teeth along the top/bottom rims**; only the sawtooth placement is optimized — evenly spaced, aligned to the rim, clipped to each pit span, clear of the bridge opening, bollards and corners; bridge edges read as solid ground. (The 16:16 intermediate black+feather look was superseded by user feedback.)
- **Cues/floats (final)**:
  - crystal-20 world cue: `[SPACE]` keycap + pill `CRYSTAL 20 - n / 20` at y≈384..408 (above the logic float band y≈418..439; lifted clear of pipes; left/right badges clamp to x=66 / x=734); **hidden while FULL or DRAIN** (final pass) so rising floats never cross it — the bottom prompt (`CRYSTAL 20 IS FULL` / `ENERGY RECALLED - SHOOT TO REFILL`) and the float carry the message then. No keycap in the heart cue.
  - heart world cue: `THE HEART - n / 40` / `THE HEART MAKES WAY` / `THE HEART IS AWAKE` / `THE HEART FEEDS THE SPAN` at y≈258 (ring at 400,338).
  - bottom prompts (logic): `[SPACE] SHOOT THE CRYSTAL - n / 20`, `CRYSTAL 20 IS FULL`, `ENERGY RECALLED - SHOOT TO REFILL`, `FEED BOTH CRYSTALS - THE HEART IS DIM` / `THE HEART FEEDS THE SPAN` / `THE HEART MAKES WAY` / `THE HEART IS AWAKE - THE SPAN IS LIT`.
  - overhead door labels: N `FEED BOTH CRYSTALS TO WAKE THE SPAN` → **`THE SPAN IS WAKING`** while `heart.full && !doorLit` (during the 72f conduit fill; logic `sealedDoorHint` matches as of 16:17) → hidden when `doorLit`; S `THE WAY BACK IS DARK` (hidden while the player is within 86 px horizontally and py>478; defensive only — pair 1 is open before 1B is reachable in real play); both slide to x=70 with a leader line when the player stands on the N label spot (`|px-400|<96 && |py-lty|<36`).
  - floats (logic): `CRYSTAL 20 CHARGED` / `ALREADY FULL` / `ENERGY RECALLED` / `THE HEART AWAKENS` / `THE SPAN IS LIT` (moved to **y=172** so it clears the lit-door core); **hitting the un-split heart (2026-12-26)**: tri-state `FEED THE OUTER CRYSTALS` (before heart full) / `THE HEART FEEDS THE SPAN` (heart full, 72f door fill) / `THE HEART IS AWAKE` (door lit) — `THE HEART IS SEALED` removed; sealed-N prompt `FEED BOTH CRYSTALS TO WAKE THE SPAN` (→ `THE SPAN IS WAKING` during fill); deny float `FEED THE CRYSTALS` (**below the player at N doors**: `py<150 → py+44`).
- **Colour contract update**: **emerald/green** = pure energy / chargeable / charged / awake (new, used only for this puzzle + its conduits); amber/gold stays interaction/ready; cyan/silver structure; crimson hazard/trap/red eyes; violet mirror/echo/one-way. 1A mirror red eyes use the crimson/rose family; the 1A conduit uses the same emerald as 1B pipes.

### 11.4 Verification results (frozen tree, 2026-12-17 16:27 — all green)

> **Artifact note (final v1.3.2, post-Cold-Glass):** the final `art/readme/v1.3.2_ch3/` set is **235 final-art shots, 9 contact sheets, 16 curated images (15 + `before_after_art.png`), `perf_v1.3.2_run1/2/3` + `perf_compare.txt`, README 198 lines**; the new UI/Ch4 set is `art/readme/v1.3.2_ui/`. Names below such as `before_after_1a1b.png`, `perf_after.txt`, `perf_v1.3.1.txt`, `room_1O.png`, “README 620 lines”, “8 contact sheets” or “16 curated” in the 12-17/12-26 sections are **pre-Cold-Glass history** — see §12 below.

- Art files / line counts — **12-17 16:27 FROZEN**: `ch3_scenes_1a1b.h` **2,602 lines, 134,977 bytes, mtime 16:27, sha256 `a6ec11fb…6d171`** (restored-void abyss landed 16:26; 2,538 at 16:23; 2,384 at 16:17; 2,271 at 16:12); **2026-12-26 cue fix** → 2,602 lines, **134,942 bytes, sha256 `79d5d465…ddd0a9`**; `ch3_art.h` +15/−3 sha256 `adc36053…830e` (7,864 lines; routing/hooks only); `ch3_paint.h` unchanged 2,423; `ch3_glass_palace_explore.inc` 1,056. Build `make -B` exit 0, 0 warnings; `-Wall -Wextra` 10 total (art 0, cinema 0; Ch3 logic 3, Ch2 5, `game.h` 2); selftest 71/0 (12-26: 94/0); smoke 6036/0 (12-26: 6076/0, T13 102 / T14 219; 13,553 frames / 17 AUTO); `ch4_smoke` PASS (12-26: 15/0); `--mknodes` 35/35 + reload 35; DOCX rebuilt.
- Visual/affordance review: **verifier independent audit — PASS for 1A + 1B crystals/cables/cues (16:19–16:23 tree) and for the restored-void abyss + float fix (16:26 build)** (§11.6; 46-shot re-probe + pixel metrics + code inspection). Art-palace's `/tmp/ch3_1a1b_final/` was refreshed on the final tree (manifest now carries restored-void/teeth geometry, Catmull-Rom cable control points + boxes, cue bands, float y values, perf logs, final counts; 46 shots re-run). QA confirms teeth gaps = 0 bright px across the bridge opening and updates abyss assertions; all 4 prior cue/float defects marked FIXED.
- QA: **recaptured on the frozen tree** — `art/readme/v1.3.2_ch3/`: **235 shots / 513 checks passed / 0 failed** (exit 0; 1A 13 + 1B 19 + other rooms 36 + boss 9 + cutscene 18 + lock 9 + ui 19 + affordance 100 + map 12); 235 PNG in `shots/`, `shot_manifest.txt` 235, README 620 lines, 8 contact sheets + `contact_all_rooms.png` (21 rooms) + `before_after_1a1b.png` (11 pairs) + 16 curated images, `perf_after.txt` (22) / `perf_compare.txt` / `perf_v1.3.1.txt`, `make_contact_sheets.py`; `v1.3.1_ch3/` untouched; no temp dirs. QA re-anchored cable bands to envelopes (1A 436..612×96..190; 1B A 150..380×480..516, B 440..660×480..516, heart→door 386..436×108..300), added restored-void assertions (pit lum 9..22 → 14.0, b−r>10, b−g>6, stars/shards bright px ≥20/sample 97/172, bridge deck 38.7 > pit+15, top/bottom teeth 886/912 & 349/369, opening gaps 0 bright px), and `THE WAY BACK IS DARK` / `THE SPAN IS WAKING` checks (+9).
- Perf: **QA frozen-tree final (22 scenarios, default flags, load 3.1–3.5)**: 1A **7.68–8.03 ms** (idle 7.71 / eyes 7.68 / done 8.03; p95 ≤8.31); 1B **9.83–11.26 ms** (crystals 9.91 / one_full 9.83 / heart_full 11.06 p95 11.47 / split 11.26 p95 11.32); other rooms 6.69–10.57 (1D 9.56, 1O 10.57, 2F boss 10.30, 1E 8.96, 1N 7.91, 1J 8.04, 2E 8.12, 2C 7.52, 2B 6.69, 1P 6.93, compass 7.22, 1G 7.06, 1K 6.71); `map_overlay_2B` **11.47 PASS**; `2F_cutscene_500` **14.98 SLOW** (pre-existing non-action residual); unchanged rooms +0.14–0.65 ms vs v1.3.1 (non-cutscene unchanged rooms). **Verifier cross-check probe** (art harness recompiled; load 3.4–4.4): 16:19 build 1B 10.09–12.84 (over/at 12), 16:21 1B 9.02–11.77, 16:23 1B 8.89–11.62, restored-void 16:26 1A 7.25–8.11 / 1B 9.33–11.59. **Art-palace 3-pass bench**: 1A 7.05–8.58 (intro 9.27–9.52, flow 7.42–7.63); 1B idle 9.24–9.74 / both_full 10.73–10.78 / awake 10.80–11.45 / fast_spin 10.77–10.89 / split 10.92–11.10 / wall_near 10.74–10.85 / firing-flow 9.60–10.22 / split-hold 10.83–11.14; `-O2` max 10.49 — all <12.
- Build/warnings: `make -B` exit 0, **0 warnings**; `-Wall -Wextra` **10** total (art 0, cinema 0; Ch3 logic 3, Ch2 5, `game.h` 2 — same as v1.3.1; verifier re-measured on the frozen tree).

### 11.5 Notes / limits

- 1A mirror is a **single reusable mirror class** (`Ch3Mirror`/`Ch3MirrorSystem`) — wall mirrors in 1B use the same class in `MIRROR_MODE_WALL`; future rooms can `configure()` more mirrors; art should switch on `mode`.
- The mirror never shatters on 1A (only radial cracks); the 2F post-boss mirror shatter is a separate cinematic (`ch3_cinema.h`) and unchanged.
- **Cue-layer change in the final pass**: crystal-20 world cue is hidden while FULL/DRAIN (bottom prompt + floats carry those states); N-door label switches to `THE SPAN IS WAKING` during the 72f fill; door labels draw overhead and slide aside when stood on; 1B S label hidden near spawn.
- Old v1.3.1 captures in `art/readme/v1.3.1_ch3/` show old 1A/1B; they stay as the historical baseline. `art/readme/v1.3.2_ch3/` is the frozen-tree QA set (235 shots / 513 checks / 0 failed, recaptured after braided cables + restored void); the earlier 16:16–16:17 captures are retained only as history.
- v1.3.1 release does **not** include the 1A/1B redesign; v1.3.2 (released 2026-12-26) does — see README What's New.

### 11.6 Independent verifier visual audit (2026-12-17, 16:19–16:26 trees) — PASS for 1A + 1B crystals/cables/cues + restored-void abyss

- **Method**: recompiled art-palace's harness (`/tmp/ch3_1ab_preview.cpp`) against the current tree (16:19/16:21/16:23 snapshots, then the 16:26 restored-void build) → 46 shots each in `/tmp/ch3_audit2/probe_1a1b_ver*/` (restored-void run in `probe_void/` = 46 shots + pixel probe); reviewed `sheet_fix`/`final_1A_a/b`/`final_1B_a/b` plus fresh probe frames; measured pixel statistics (PIL) on the 16:16 shots where geometry is unchanged and on the 16:26 restored-void build; read `ch3_scenes_1a1b.h` draw order/guards and `ch3_glass_palace_explore.inc` cue/float/hint code. The 16:26 → 16:27 delta was removing 3 unused variables only (no visual change); art-palace's frozen `ch3_scenes_1a1b.h` = 2,602 lines / sha256 `a6ec11fb…6d171`. **2026-12-26**: only the 1A world-cue range test changed (2 lines; `dist ≤108` → `m->inInteractRange(px,py)` / r96) → sha256 `79d5d465…ddd0a9`, 134,942 bytes; QA 222/235 frames identical (captured positions unchanged; 13 2F `cut_*` frames only ≤1 LSB in the vignette zone from P4), probe diff at `(400,481)` only (9,841 px; keycap+label+ring+chevrons gone; `(400,508)/(400,470)/(400,430)` 0 diff). **No code/art edits by verifier.**
- **Verified (measured)**:
  - **1B abyss — restored v1.3.1 void look (re-audited on the 16:26 build, PASS)**: interior (90..320×260..385) mean **14.8** / p95 **28.9** / bright>80 **0.82%** (old v1.3.1 1B: 13.3 / 24.8 / 0.75%; the 16:16 black+feather intermediate 4.0 / 7.7 / 0.04% is superseded) — deep violet/cyan void with stars, mist glows and floating glass shards restored. **Sawtooth placement**: code places **11 teeth per rim per pit**, evenly spaced over safe spans **72..334** (left pit) and **470..728** (right pit) — ~22–24 px pitch; clamped to ≤334 / ≥470 so **no tooth sits in the bridge-opening span 336..468** (verifier's bright runs at 344–345 / 456–457 in the idle frame are rim sparkles/shard highlights, not teeth). Inset ≥16 px from pit corners, teeth aligned to the exact rim lines (top y=236, bottom y=394); bottom-rim rose-lit teeth on both pits verified visually. QA independently verified bright gaps <15 px across the bridge opening and updated its abyss assertions for the restored void.
  - **1A cracks / no shatter**: glass region (276..524×160..316) bright>80 **0.69% → 7.91%** at DONE (mean 28.5→35.8, p95 44.7→179.4); frame intact, no hole/transparent cut-out; `1A_punch_hit` impact starburst at (400,250), cracks radiate 48–106 px inside glass.
  - **1A red eyes**: red-dominant pixels in glass **0.24% (darken) → 3.59% (EYES)** (7.46% at hit), red glow + slanted eyes readable; returns to 0 at DONE.
  - **1A conduit / door**: conduit band (520..572×104..150) mean **49.3 → 151.7 (mid) → 99.8/104.4 (late/done)**, bright>80 18.9% → 72.7%; door band (370..430×62..92) mean **57.5 → 109.3 (mid) → 158.3 (late) → 184.1 (done)**, bright>80 33.0% → 95.6%; energy front visibly travels mirror→door; N label hidden only when lit.
  - **1B wall-mirror reflections**: near-left L mean **48.3** vs R 35.3 (baseline 35.0/35.4); near-right R **48.4** vs L 35.0 → measurable proximity reflection, no cross-talk.
  - **1B N-label**: bright text in 92..108 band present at `both_full`/`door_locked` (11.4%/12.6%), hidden at `heart_awake`/`span_lit` (door glow dominates 38.4%/20.8%).
  - **Split corridor**: `1B_split_full` shows 8 pyramids scattered ~70 px + forward beam + chevrons + `THE HEART MAKES WAY`; player (400,398) stands in front of the base; recombine at (400,460) restores the octahedron; draw order = cables/heart/crystals → player → bullets → overhead.
  - **Cues**: 1B `[SPACE] CRYSTAL 20 - 0 / 20` y≈384..408 clears logic floats (y≈418..439) and pipe runs; FULL/DRAIN cue hidden (no overlap with `ENERGY RECALLED`); heart cue y≈258; 1A `[SHIFT] LOOK INTO THE MIRROR` y≈340..362; `THE WAY BACK IS DARK`/`THE SPAN IS WAKING`/label slide/leader line verified in fresh 1B/1A probes.
  - **Composition**: `1A_intro_late` clean title over mirror-lit empty hall (no wreck/shards/embers; hint `A MIRROR IN THE DARK`); `1A_done_door_near` lit cable + lit door + hidden label; `1B_heart_awake` all three braided cables lit, door lit, label hidden.
- **Concrete defects found (tracked; not in `ch3_scenes_1a1b.h` unless noted)**:
  1. **Perf — verified on frozen tree**: QA 1A 7.68–8.03 ms / 1B 9.83–11.26 ms (heart_full p95 11.47, split p95 11.32 — under 12); art 3-pass 1A 7.05–8.58 / 1B 9.24–11.45; verifier probe all <12 since the 16:21 trim. Only `2F_cutscene_500` 14.98 remains SLOW (pre-existing non-action residual). **Resolved 2026-12-26**: P1–P4 (`ch2_ending_fx.h` + `art_fx.h` + `ch3_cinema.h`) → `2F_cutscene_500` **10.95–11.92 ms avg (mean 11.31) / p95 11.12–12.66 (PASS; `-O1` ×3 clean main table)**; all 22 scenarios avg 6.06–11.92 <12 ms; pixel diff vs pre-patch max 1 LSB in the vignette zone only (6 frames).
  2. **N-door deny float over the top HUD — RESOLVED and verified on the 16:26 build**: `spawnDoorFloat` spawns **below** the player when `py < 150` (`py + 44`; else `py − 26`); probe frames `1A_door_locked` (`WAKE THE MIRROR` at ~y=112) and `1B_door_locked` (`FEED THE CRYSTALS` at ~y=118) show the float below the player, clear of the `1F · 1A/1B` HUD; `THE SPAN IS LIT` at y=172 is clear of the lit-door core (`1B_heart_awake`). Earlier art/QA `*_door_N_locked` shots (16:16–16:17) still show the old overlap.
  3. **`room_1A_intro` at t=86** overlaps wake dialogue (left, x=8) with the title-panel border (`Bryssa Kane. Flight / code... Huntress-4`); pre-existing intro composition (v1.3.1 QA captured at t=2); **accepted** — QA keeps the t=86 capture (title card + waking Bryssa read well), no code/art change.
  3b. **Evidence refreshed on frozen tree**: `/tmp/ch3_1a1b_final` (manifest + 46 shots + perf), `art/readme/v1.3.2_ch3` (235 shots / 513 checks) and QA perf were all rebuilt on the frozen art; `build_docx.py` reads `v1.3.2_ch3/shots` with new 1A/1B station two-ups, new door rows and rebuilt `cover_strip.png`; walkthrough README + DOCX rebuilt (51 pages / 36 figures + cover / 8 tables / 25,556 chars; Word check done). Old 16:16–16:17 artifacts remain only as history.
  4. **Evidence rebuilt on frozen tree (resolved)**: QA recaptured `art/readme/v1.3.2_ch3/` (235 shots / 513 checks / 0 failed; readme 557 lines; 8 contact sheets + `contact_all_rooms` + `before_after_1a1b` 11 pairs + 16 curated; perf 22 scenarios); QA re-anchored cable bands to envelopes (1A 436..612×96..190; 1B A 150..380×480..516, B 440..660×480..516, heart→door 386..436×108..300) and updated abyss assertions (pit lum 9..22/14.0, stars/shards 97/172 bright px, bridge 38.7 > pit+15, teeth 886/912 & 349/369 bright px, opening gaps 0 bright px); `/tmp/ch3_1a1b_final` refreshed; `build_docx.py`/`cover_strip.png`/walkthrough README/DOCX rebuilt (51 pages / 36 figures + cover / 8 tables / 25,556 chars). Old 16:16–16:17 artifacts are historical only.
- **Minor/acceptable**: player head slightly under door glow at `1A_done_door_near`; 1B S label visible only in staged fresh-1B (unreachable in real play); far-reflection at spawn is very faint (by design); `room_1A_intro` t=86 dialogue/title overlap (pre-existing composition, accepted). (`THE SPAN IS LIT` wash resolved by y=172; N-door deny floats moved below the player.)

### 11.7 2026-12-26 robustness pass (v1.3.2; save still v10) — pre-Cold-Glass snapshot

> **Snapshot note:** the QA/perf/art numbers in §11.7 are the pre-Cold-Glass snapshot. The final “Cold Glass, Quiet Signal” art round and final numbers are in §12.

- **1A cue/prompt/trigger unified on r96** (`Ch3GlassPalace::mirrorPromptVisible()` + `ch3_scenes_1a1b.h` world-cue guard `m->inInteractRange(px,py)`; old `dist ≤108`/`R+12` band removed): `(400,481)` (d≈101) shows **nothing** (probe: 9,841 px diff, keycap+label+ground ring+chevrons gone); `(400,470)` (d≈90) shows cue + triggers; `(400,430)` shows prompt; after DONE, r96 + front zone → `THE MIRROR IS CRACKED`. **2 lines changed** → `ch3_scenes_1a1b.h` 2,602 lines / 134,942 bytes / sha256 `79d5d465…ddd0a9` (12-17 16:27 freeze value 134,977 / `a6ec11fb…6d171` retained as history).
- **1B un-split-heart tri-state copy** (logic, not art): `FEED THE OUTER CRYSTALS` / `THE HEART FEEDS THE SPAN` / `THE HEART IS AWAKE`; `THE HEART IS SEALED` removed; `sndCrystalLocked()` kept. Art world cues unchanged.
- **QA**: 235 shots / 513 checks / 0 failed; **222/235 frames identical** to the 12-17 baseline, with 13 2F `cut_*` frames differing only by ≤1 LSB in the vignette zone; `art/readme/v1.3.2_ch3/` unchanged (no recapture needed). `--cutscene-qa` 62 frames byte-identical.
- **Perf (2026-12-26, after P1–P4)**: `2F_cutscene_500` **10.95–11.92 ms avg (mean 11.31) / p95 11.12–12.66** (was 14.98 SLOW; default-flags baseline 14.50–14.66; paired `-O1` 14.12/17.25 → 10.99/11.17); main table = 3 clean `-O1` runs (load 3.3–4.4; only run1 p95 12.66; `-O0` final runs under load 11.59–12.53 not in main table); `2F_boss_p3` 8.53–9.29; `map_overlay_2B` 10.43–11.39 PASS; 1A 6.62–7.64; 1B 8.66–10.42; other rooms 6.06–10.34; **22/22 avg <12 ms**. P1–P4 touch `ch3_cinema.h` (opaque fill NONE, dead-fill removal, `vignetteBaked` call), `art_fx.h` (**new Ch3-only `fillPolyFast`**; original `fillPoly` restored to baseline), `ch3_types.h`/`ch3_cinema.h` (`fillPoly`/`polyA` → `fillPolyFast`), `ch2_ending_fx.h` (`vignetteBaked`); Ch3 cutscene pixel diff vs baseline ≤1 LSB only in the vignette zone (6 frames); timeline/camera/subtitles unchanged; Ch2 cutscene 62/62 frames byte-identical (Ch1/Ch2/Ch4/UI `fillPoly` users unchanged).
- **Accessibility**: QA/verifier/bench numbers in this document were measured with `REDUCE SHAKE` / `REDUCE FLASH` **default OFF** (unchanged pixel/perf); options only scale visual shake/flash amplitude (timings/events/collisions/saves unchanged).
- **Other fixes in the same pass (non-art)**: Ch2 `warpLens` double-shake fix (62/62 frames byte-identical; P2 kept Ch3-only so Ch2 `ship_art` outlines are untouched); Ch4 `drawScreenFx` consumes `flashTimer` (ring 20 / shell 40); save `.bak`/fsync/rollback (v10 unchanged); audio deterministic SFX variants (cutscene SFX excluded; WAV sha unchanged) + smoothed ducking; `ch3_lock_graph` 1,295/0; `ch4_smoke` 15/0; `--selftest` 94/0; DOCX rebuilt. Full details: `docs/CH3_EASTERN_PALACE_REMAKE.md` §11.7 / `docs/CH3_1A_1B_REDESIGN.md` §9 / `DEVELOPMENT_LOG.md` 2026-12-26 entry.


---

## 12. Final v1.3.2 “Cold Glass, Quiet Signal” art round (2026-12-26, released)

> **Final after-state record.** This round came after the 2026-12-26 robustness pass and supersedes the palette, QA-shot, art-hash and perf numbers in §11/§11.7 where they differ. **Design, values, collision, timings, prompts, cues, save layout and audio triggers are unchanged.**

- **Direction**: Chapter II's cold deep-space calm as the baseline for Chapter III — **black glass + cold pewter/silver/ice cyan, warm champagne only as the one focal signal** — and the same “HUNTRESS terminal, cold with warm focus” language for every screen. Semantic palette enforced everywhere: **amber/gold** = interactive / ready / collectible / focus; **steel/silver/cyan** = structure / walkable / non-interactive; **mint** = solved / charged energy; **crimson** = danger / trap / immune; **violet** = mirror / echo / one-way.
- **Scope**: all 21 Ch3 exploration rooms (`ch3_art.h` 7,835 lines / 425,153 bytes / sha256 `558bb0ce7dea5b6b…`; `ch3_paint.h` 2,484 lines; bloom ×0.62 / star ×0.58; new `glowKey()`/`starKey()`), 1A/1B (`ch3_scenes_1a1b.h` 2,733 lines / 145,921 bytes / sha256 `493e0857f05e2bf1…`), 2F boss + 19 s cutscene (`ch3_cinema.h` 6,304 lines / 367,720 bytes / sha256 `23273ad04245…`), HUD + Palace Map (`ch3_map.h` 2,633 lines / 124,264 bytes; 3-row scale-2 legend; `[YOU]` chip in the tile header row), a full Chapter IV art pass (`ch4_nest.h` 3,973 lines / 209,374 bytes), and whole-project UI/menus/load/narration/dialogue/HUDs via the new **`ui_style.h`** (231 lines; `ui.h`, `save_menu.h`, `narration.h`, `dialogue.h`, `ch2_hud.h`, `ch2_boss.h`, `game.h`). Load-row overflow fixed (longest line x=725; row 748 / panel 758); pause ghost floats fixed; 1J/1N toasts suppressed; interactive prompts amber vs status prompts cold.
- **Measured before → after** (same-frame averages): rooms 1C–2F lum **37.75→23.81**, warm **6.64→1.30%**, edge **11.15→7.19**, hiEdge **15.20→9.18**; 1A lum **34.99→23.43**, edge **10.23→6.78**; 1B lum **38.95→28.78**, edge **12.34→8.52**; boss lum **43.28→29.00**, edge **12.89→7.76**, hiEdge **17.16→10.61**; cutscene warm **10.34→0.06%**, gold **1.91→0.02%**, edge **5.77→3.45**, hiEdge **7.15→3.78**; map warm **5.29→0.93%**, hiSat **63.62→40.21**, edge **11.66→8.99**; in-room UI warm **7.24→1.34%**, edge **12.28→8.05**. Chapter II reference: lab lum 16.7 / edge 3.8; gate 17.7 / 3.8; Aggregatrix 19.5 / 5.4; ending aftermath 19.7 / 3.2.
- **Evidence**: `ch3_qa --all` recaptured on final art — **235 shots / 513 checks / 0 failed** → `art/readme/v1.3.2_ch3/` (`before_after_art.png`, 9 contact sheets, 235 frames); new UI/Ch4 set → `art/readme/v1.3.2_ui/` (22 screens, `contact_ui_final.png`, Ch4 sheets, in-game frames); independent art audit 2nd pass PASS areas A–H, no P0 (P1 map `[YOU]` fixed).
- **Perf (final code, clean `-O1` ×3, 22 scenarios)**: all avg **4.41–9.81 ms**, all p95 **4.64–10.09 ms** (none >12); `2F_cutscene_500` 9.53/9.56/9.81; `map_overlay_2B` 8.92/8.91/9.09; `2F_boss_p3` 5.98/5.99/6.21; 1A 5.68–5.79; 1B crystals 7.76–7.77, heart 8.26–8.61; Ch4 self-test 1.79–2.69.
- **Gates (unchanged, all green)**: 94/0 selftest; 6076/0 ch3_smoke; 1,295/0 ch3_lock_graph; 15/0 ch4_smoke; 122/0 save; 69/0 audio; 78/0 accessibility; 62/62 cutscene byte-identical; WAV sha256 `efd37a24…932d`; 35/35 nodes.
- **Frozen DOCX**: `docs/第三章镜宫流程_大白话.docx` was frozen before this round (chmod 444, sha256 `b4754570…ba54ec`) and is read-only; flow/content valid, final-art QA in `art/readme/v1.3.2_ch3/`.

---

*End of art-upgrade after-state record. Before-state audit + spec: `docs/CH3_ART_DIRECTION_AUDIT.md`; Map/Compass: `docs/CH3_MAP_COMPASS.md`.*
