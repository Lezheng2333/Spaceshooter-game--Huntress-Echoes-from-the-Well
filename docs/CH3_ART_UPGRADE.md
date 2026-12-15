# Chapter 3 Art Upgrade — "3渲2" Diorama Rework, Collision Grammar & Affordance Cues (v1.3.1)

> **Status**: after-state record of the v1.3.1 Ch3 art-upgrade round (2026-12-15). The **before-state audit + target spec** is `docs/CH3_ART_DIRECTION_AUDIT.md` (art-audit; §A–§D spec + preview reviews §P/§Q). This file records **what was implemented and independently verified**: the 3渲2 rendering grammar, collision↔visual correspondence per room, the interaction-cue layer, 2B/2C neutrality, 1O 0-lit readability, before/after artifacts, performance, regression gates and residual notes.
> **Owners**: art by art-palace (`ch3/ch3_art.h`, `ch3/ch3_paint.h`) + art-cinema (`ch3/ch3_cinema.h`); HUD/prompt layers by lead; Map/Compass overlay by map-compass (`ch3/ch3_map.h`); audit direction by art-audit; QA by qa-ch3; independent audit + this doc by ch3-verifier.
> **Companion documents**: `CH3_EASTERN_PALACE_REMAKE.md` (remake design/audit), `CH3_EASTERN_PALACE_REFERENCE.md` (ALttP fidelity, D33–D35), `CH3_MAP_COMPASS.md` (Map/Compass, save v9), `CH3_ART_DIRECTION_AUDIT.md` (before-state + spec + preview addenda).
> **中文摘要**：本轮针对用户反馈（"画面没有体积/纵深"、"不知道哪些东西能互动/道具干嘛用"、"看起来挡路其实能走过去"）做的「3渲2」立体场景重制：实体块按碰撞矩形挤出为 3D 体（顶面+正面+倒角+投影+AO）、可通行物改为齐平浮雕/镜面池/残影/真正的头顶悬挂；建立颜色语义（琥珀金=可互动/就绪/可拾取，青银=结构/可走，绯红=危险/陷阱/免疫，紫=镜/回声/单向）与 **世界内键帽徽章 + 标签提示**；保持 2B/2C 中立（D33）；1O 0 灯可读性提升；2F Boss/过场重制；全部改动零碰撞逻辑变更；附前后对比、性能、门禁与遗留项。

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

| Room | S — solid read | N — non-solid / hazard read | I — interactables & cues | V |
|---|---|---|---|---|
| **1A** THE THRESHOLD | Bottom corner mirror-wall masses 56/504,390 + top wall blocks + wreck barricade 295,448; N-door jambs | Floor mirror pools 150/650,250; spectral statues 120/680,360; ledge gaps 198/602,100 = crimson broken lips + `ABYSS - NO CROSSING`; overhead chandelier 400,240 | 5 pots (2 with hints? center? 1A: 3 pots SW? — pots at 330/400/470,330; center pot hides switch: gold rune tell); `SHOOT THE URN - A SWITCH LIES BELOW`; N door sealed hint "A SWITCH LIES BENEATH THE MIDDLE URN"; controls row | PASS |
| **1B** THE GLASS BRIDGE | — (bridge/chasm); bollards 348/452,236/394 anchored | Pits x56–358 / x442–744: 3D chasm (rim teeth, void, mist, floating shards); bridge slab 400,320 sunken; spectral statues 140/660,460; wall mirrors 170/630,160; overhead 280/520,160 | `STEP ON THE DARK BRIDGE SLAB` + `[STEP] DARK BRIDGE SLAB` badge; N door opens on tile; S door `SEALED`; 3 Popos | PASS |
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
| 1B bridge slab | darker sunken slab | `[STEP] DARK BRIDGE SLAB` | press → `THE BRIDGE ANSWERS`; N door opens | `STEP ON THE DARK BRIDGE SLAB` |
| 1L floor tile | dim socket; near ring | `[STEP] FLOOR TILE` | pressed: pillar + floor link to E door + `THE DOOR OPENS`/`A DOOR OPENS` | `STEP ON THE FLOOR TILE` |
| 1N tile | flat dark eye-socket (dormant) | after clear: `[STEP] DROP THE CHEST` | `THE TILE IS CLEAR - STEP ON IT`; chest falls | `CLEAR THE ROOM TO UNLOCK THE TILE` → `STEP ON THE TILE TO DROP THE CHEST` |
| 1H telepathy pad | flush mirror pool + rings | `[STEP] ECHO TILE` | echo pulse + 3-line dialogue (once) | `STEP ON THE ECHO TILE` |
| 2B/2C plates | identical neutral square + arrow; no highlight | `[STEP] TEST PLATE` (proximity only, all candidates); 2B guarded: `TEST PLATE - GUARDED` (side-placed, identical for all guarded candidates) | correct: gold/cyan + `THE FLOOR ANSWERS` + door; trap: crimson cracks + darts + `A TRAP!` | `STEP ON A FLOOR PLATE` / `STEP ON A FLOOR GLYPH`; fallback `TEST THE FLOOR PLATES|GLYPHS - ONE OPENS THE WAY` (off after solve) |
| Locked doors | door art state (lock emblem/colour) | lock badge only for small/big-key locks (`SMALL KEY LOCK`/`BIG KEY LOCK`; near = `- TOUCH TO UNLOCK`); SEALED/ONE-WAY cues suppressed (label + prompt remain); E/G etc. | denied floats `SMALL KEY REQUIRED`, `BIG KEY REQUIRED`, `ONE-WAY MIRROR`, `DEFEAT THE STALFOS`, `SEALED`, `sealedDoorHint` | `TOUCH TO UNLOCK - SMALL KEY` / `LOCKED - SMALL KEY REQUIRED` / `... BIG KEY ...` / `ONE-WAY MIRROR - NO WAY BACK` / `THE MIRROR HOLDS THE DOOR` / `THE DOORS ARE SEALED - DEFEAT THE STALFOS` / hint |
| 1P shard | shard + 18 motes + pedestal | `ENERGY TRIGGER SHARD` label (d<74) | shard effects + `RESONANCE` | `ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN` |
| 1M key urn | keyhole glint + gold ring | `[SPACE] SHOOT URN - KEY WITHIN` | key drop + `A KEY!`; `SMALL KEY` pickup | `SHOOT THE URN - A KEY LIES WITHIN` |
| 1A ledge | crimson broken lips | label `ABYSS - NO CROSSING` (d<96 & py<178) | — | `A LEDGE OVER THE ABYSS - NO WAY ACROSS` |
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

## 8. Regression gates & determinism (final tree)

| Check | Result |
|---|---|
| `make -B` / `make` (default flags) | **0 warnings**, exit 0 |
| `-Wall -Wextra` | **10 warnings total** (baseline old tree: 11; not strict-zero per lead): **ch3 art 0, ch3 cinema 0**; ch3 logic 3 pre-existing (`explore.inc:170/325` unused `pm`, `boss.inc:34` unused `audio`); ch2 5; game.h 2. |
| `--selftest` | **PASS**, 71 checks (incl. Ch3 opening 12 pages, 1A, save round-trip, Map/Compass flags round-trip, boss→cutscene→closing→Ch4, Ch2 audio, Ch3 5-scene audio) |
| `tests/ch3_smoke.cpp` | **3201 passed / 0 failed** (T0–T12; includes map/compass contract, dual-reward 1G/1K, no-map toast, TAB/E/M, map freeze, 2F/dialogue gating, save/load flags, 1O light, target priority; full route still 12,071 frames / 12 AUTO) |
| `tests/ch4_smoke.cpp` | **PASS (0 failures)** |
| `tests/ch3_qa.cpp` | **196 shots** (103 tour + 93 affordance; incl. 12 map/compass), **180/180** checks, exit 0 (final tree; see §9.4/§9.5) |
| Save | **v8 → v9** (v9 adds `hasMap/hasCompass/mapOpen`, `SAVE_FORMAT_VERSION 9`, `SAVE_GAME_VERSION 10301`); v8 and older rejected; selftest/smoke round-trip; `--mknodes` 34 ok (Ch1/Ch2) |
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
6. **1A wreck**: raised barricade + scorched hull; the solid footprint (295,448 76×34) is slightly narrower than the visual hull overhang; reads blocking (shadow/plinth) — acceptable.
7. **1D dais stairs** (400,350) are treated as flush relief merged with the dais front (not counted as an exit); reads as dais apron.
8. **Color/contrast**: floors darkened ~12% for depth; 2B/1H/1P ambient glare reduced so cues dominate; 1O stays genuinely dark at 0 lit (by design; readable per §5.4).
9. **P2 polish**: 1M chandelier dim, 1N tile silver after open, 1P plain caps, 1A darker hull, separated `SHIFT`/`ESC` — patched in the final art pass. Non-blocking notes: `1O` reads like `10` in the pixel font; `TO 2F FROM 1O` plate; 2F duplicate "FROM 1O"; legend `CLEARED` tight to frame.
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

*End of art-upgrade after-state record. Before-state audit + spec: `docs/CH3_ART_DIRECTION_AUDIT.md`; Map/Compass: `docs/CH3_MAP_COMPASS.md`.*
