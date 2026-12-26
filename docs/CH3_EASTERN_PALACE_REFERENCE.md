# Chapter 3「镜宫 THE GLASS PALACE」— ALttP Eastern Palace Reference & Remake Translation Matrix

> **Status**: living audit document for the Chapter 3 remake. **v1.3.0/v1.3.1** (2026-12-15) and **v1.3.2** (2026-12-26, save v10) are released; **v1.3.2** redesigns **1A and 1B only** (1A/1B redesign 2026-12-17; the final 2026-12-26 “Cold Glass, Quiet Signal” art round re-palettes art/UI only — see `docs/CH3_ART_UPGRADE.md` §12) — see the **1A/1B redesign** rows/notes below and `docs/CH3_1A_1B_REDESIGN.md` (authoritative design/values). All other rooms are unchanged from v1.3.1, and the **room graph / lock pairs / chest mapping / Map-Compass target priority are unchanged**.
> **Owner**: ch3-verifier (fidelity auditor / docs). **Source of truth for the remake contract**: `v2.0.0/multiple code files/ch3/ch3_types.h`, `ch3_rooms.h`, `ch3_glass_palace.h` (+ `_explore.inc`, `_boss.inc`), `ch3_art.h`, `ch3_cinema.h`, `ch3_audio.h`, `game.h`.
> **Scope**: this file is the *reference and mapping*: what the original SNES *The Legend of Zelda: A Link to the Past* (ALttP) Eastern Palace contains, room by room, and exactly how each element is translated into the Mirror Palace remake. Implementation audit status, test evidence and QA links live in `docs/CH3_EASTERN_PALACE_REMAKE.md`; the v1.3.2 1A/1B redesign is specified in `docs/CH3_1A_1B_REDESIGN.md`.
> **中文摘要**：本文件把《塞尔达传说：众神的三角力量》第一迷宫 **Eastern Palace（东方神殿）** 的 21 间房（1F 1A–1P、1I 在原作中不存在；2F 2A–2F）逐间对照原始资料还原，并逐项映射到本次重制「镜宫」的房间、敌人、机关、宝箱、锁钥与门对；同时列出与原作的**已知偏差**（有意翻译 / 简化 / 待复核）。所有关键结论标注来源 URL、地图证据与置信度，供审计与后续维护复核。**v1.3.2（存档 v10）只重做了 1A/1B**（1A 空厅+中央巨镜 Shift 演出；1B 无怪、双水晶20→水晶8 充能与分裂让路；见 `docs/CH3_1A_1B_REDESIGN.md`），其余 19 间房、房间图、门对、宝箱与地图/罗盘优先级均与 v1.3.1 相同。

---

## 0. TL;DR — verification verdict

- **Room graph**: the remake's 21 rooms and door pairs (**27 pairIds**, 1A–1P + 2A–2F, no 1I) match the original dungeon's topology and the intended forced progression. All 27 door pairs are symmetric (target room ↔ matching `pairId` on the other side), verified by static analysis of `ch3_rooms.h` (§5).
- **Key economy**: 2 Small Keys (1M urn, 1O key-bearing Eyegore) → 2 Small Key doors (1L↔1C, 1O↔2A); 1 Big Key (1N chest) → 2 Big Key locks (1N↔1H door, 1D Big Chest). **Both Small Keys and the Big Key are obtainable without spending any key**, so no key-order softlock exists (§8.3).
- **Chest mapping** (v1.3.1 final, D35): 1C 100 rupees → **Shard 0**; 1G Map → **Palace Map + Shard 1** (dual reward, `CHEST_MAP`); 1K Compass → **Compass + Shard 2** (dual reward, `CHEST_COMPASS`); 1P 18 blue rupees → **Shard 3**; 1J none; 1D Big Chest Bow → **Prism Cannon**; 1N Big Key; 1M jar Small Key; 1O Eyegore Small Key (§6; Map/Compass mechanics in `docs/CH3_MAP_COMPASS.md`).
- **Requirements**: the five user requirements are mapped to implementation/evidence in §4 (Status is filled in `CH3_EASTERN_PALACE_REMAKE.md`).
- **1A/1B redesign** (v1.3.2, **D36**, save **v10**, `SAVE_GAME_VERSION 10302`, display `Ver 1.3.2`): **1A** = empty hall + central great mirror (Shift cinematic: 30f retreat → 300f darken → 40f eyes → 44f punch/radial cracks (no shatter) → 84f shadow exit → 84f energy conduit → north door lit, pair 1); **1B** = no enemies; two `水晶20` icosahedra at (140,460)/(660,460) (20 Space hits each) feed a blocking `水晶8` octahedron at (400,320) via pipes; when both are full the heart crystal awakens (slow 8-seg Bezier spin → fast inside R1=150 → splits into 8 pyramids inside R2=88 to let the player pass) and lights the north door (pair 2). Both doors remain `DL_SEALED` + `openLocks` bits, so the map/Compass graph and target priority are unchanged. Full spec/values: `docs/CH3_1A_1B_REDESIGN.md`; doc notes in §3.2, §5, §7, §8 and D36. Art: 1A/1B redesign frozen 2026-12-17 16:27 → 2,602 lines / 134,942 bytes / sha256 `79d5d465…ddd0a9` (12-26 1A cue fix); the final 2026-12-26 “Cold Glass, Quiet Signal” art round → `ch3_scenes_1a1b.h` 2,733 lines / 145,921 bytes / sha256 `493e0857f05e2bf1…`, `ch3_art.h` 7,835 lines (see `CH3_ART_UPGRADE.md` §12). **Final verification (v1.3.2, 2026-12-26)**: `make -B` 0 warnings (`-Wall -Wextra` 10); `--selftest` **94/0 PASS**; `ch3_smoke` **6076/0 PASS** (13,553 frames / 17 AUTO; T13 102 / T14 219); `ch4_smoke` 15 PASS; `ch3_lock_graph` **1,295/0** (39,600 states / 91 goals / 0 dead ends; 9/9 mutations); QA **235 shots / 513 checks / 0 failed** on final art; perf all avg **4.41–9.81 ms**, p95 **4.64–10.09 ms** (`2F_cutscene_500` 9.53/9.56/9.81; `map_overlay_2B` 8.92/8.91/9.09; 1A 5.68–5.79; 1B heart 8.26–8.61); `--mknodes` 35/35 + reload 35; walkthrough DOCX frozen pre-Cold-Glass (chmod 444; sha256 `b4754570…ba54ec`; do not rebuild). Details: REMake §11.7–11.8; `CH3_ART_UPGRADE.md` §12.
- **Deviations**: 36 items are catalogued in §9 (D1–D36), each marked **FIXED** (lead patched on 2026-12-15 after audit), **DELIBERATE** (translation/simplification agreed with lead), **VERIFIED**, **OPEN** or **UNCERTAIN** (source ambiguity).

---

## 1. Sources, method, confidence

### 1.1 Sources consulted (retrieved 2026-12-15)

| # | Source | URL | Used for |
|---|---|---|---|
| S1 | StrategyWiki, *The Legend of Zelda: A Link to the Past/Eastern Palace* (current wikitext, via MediaWiki API) | `https://strategywiki.org/w/api.php?action=parse&page=The_Legend_of_Zelda:_A_Link_to_the_Past/Eastern_Palace&prop=wikitext&format=json` (also rendered: https://strategywiki.org/wiki/The_Legend_of_Zelda:_A_Link_to_the_Past/Eastern_Palace) | Room-by-room prose for 1A–1P, 2A–2F; chests; enemies; puzzle descriptions |
| S2 | StrategyWiki F1 map (official walkthrough map, room labels printed on map) | https://cdn.wikimg.net/en/strategywiki/images/8/87/LoZLttP_Eastern_Palace_F1.png | Room shapes, doors/openings, chests, pots, enemies, stairs, decoration |
| S3 | StrategyWiki F2 map | https://cdn.wikimg.net/en/strategywiki/images/9/91/LoZLttP_Eastern_Palace_F2.png | 2A–2F layout, doors, plates, pots, enemies, boss |
| S4 | StrategyWiki old revision `oldid=53491` (early complete walkthrough, richer door-lock detail) | https://strategywiki.org/w/index.php?oldid=53491 (fetched via `action=parse&oldid=53491`) | 1A 3 doors; 1D switches between pots; 1F 5 pots + middle switch; 1M dark + key in east-wall top pot; 1O NW/NE exits; 2A SW pot; 2B southern Cyclops; 2C NW switch; 2E 6 Popos + red Eyegores; 2F Armos Knights patterns |
| S5 | RPGClassics *Zelda III* walkthrough — Eastern Palace | http://shrines.rpgclassics.com/snes/zelda3/walkthrough/walk03.shtml | Cross-check: 1O "door on the left (right leads to money), go up stairs"; 2C "upper left button"; 1M "pot in east wall"; 2E/2F |
| S6 | ludo.guide — Eastern Palace | https://www.ludo.guide/guide/the-legend-of-zelda-a-link-to-the-past/eastern-palace | Cross-check: 1D east/west switches; 1G hop down; 2C; 2E pots; 1M dark/east pot; 1N tile→chest |
| S7 | IGN wiki — Light World: The East Palace | https://www.ign.com/wikis/the-legend-of-zelda-a-link-to-the-past/Light_World_-_The_East_Palace | Cross-check: 1F "five jars; middle jar has a switch" |
| S8 | ALttP Speedrunning Wiki — Eastern Palace (attempted; site returned HTTP 504 on 2026-12-15) | https://alttp-wiki.net/index.php?title=Eastern_Palace | Not usable this run (noted for completeness) |
| S9 | Wikibooks older revision of the same walkthrough | https://en.wikibooks.org/wiki/The_Legend_of_Zelda:_A_Link_to_the_Past/Eastern_Palace | Cross-check: 1A three north exits; 1D switches between pots |
| S10 | Remake contract (this repo) | `v2.0.0/multiple code files/ch3/ch3_types.h`, `ch3_rooms.h`, `ch3_glass_palace.h`, `ch3_glass_palace_explore.inc`, `ch3_glass_palace_boss.inc`, `ch3_art.h`, `ch3_cinema.h`, `ch3_audio.h` | Remake translation column |

### 1.2 Method

1. Parsed the StrategyWiki wikitext (S1) into room-by-room facts.
2. Downloaded S2/S3 maps and read them at 4×–10× zoom, cropping walls, doors, chests, pots and enemy sprites; room label bounding boxes were located programmatically (blue label pixels), then every door opening, enemy sprite and pot was matched against the walkthrough prose.
3. Cross-checked conflicting details against S4–S7/S9; where sources disagree, the map (S2/S3) is treated as primary for *what is placed where*, and the walkthrough prose is treated as primary for *mechanics/intent*.
4. Read the remake's `ch3_types.h` + `ch3_rooms.h` + explore/boss logic to produce the "Remake translation" column and the deviation list.
5. Re-verified the lead's 2026-12-15 patch wave (1D switches, 1A ledges, 1F 5 pots, 1M, 2A, 2B, 2C, 1J, 2E, 1N tile gate) directly in `ch3_rooms.h` and `ch3_glass_palace_explore.inc`.

### 1.3 Confidence legend

- **HIGH** — stated by ≥2 independent walkthroughs and consistent with the maps.
- **MEDIUM** — walkthrough prose only, or map only (e.g. objects hidden by snapshot state, or map snapshot differs from prose).
- **LOW / UNCERTAIN** — sources conflict or the map is ambiguous (explicitly flagged in §9).

Known map-snapshot caveats: the F1/F2 maps are rips from a specific game state — some enemies are not drawn (e.g. 2D's 2 Stalfos, 2E's 6 Popos, 1N's 2 Popos + 2 Stalfos), some chests/objects are shown in their post-trigger state (e.g. 1N's Big Key chest). Walkthrough prose is used for enemy counts in those rooms.

---

## 2. Original Eastern Palace — overview

*The Legend of Zelda: A Link to the Past* (SNES, 1991), Light World dungeon #1, the **Eastern Palace** (Japanese: 東の神殿 / "Eastern Shrine"; often called "East Palace" in walkthroughs). It is the game's first dungeon and the only dungeon with a 2-floor layout of this shape.

| Fact | Original value | Confidence | Source |
|---|---|---|---|
| Floors / rooms | 2 floors; 1F = 1A–1P (15 rooms; **1I is not used**), 2F = 2A–2F (6 rooms); total **21 rooms** | HIGH | S2, S3 |
| Dungeon item | **Bow** (from the Big Chest in 1D) | HIGH | S1, S4 |
| Boss | **Armos Knights** (6 knights, 2F), final one turns red and hops at Link | HIGH | S1, S4, S3 |
| Reward | Heart Container + **Pendant of Courage** → teleported outside; Sahasrahla then gives Pegasus Boots | HIGH | S1 |
| Small Keys | **2** (1M urn, 1O key-bearing Eyegore) | HIGH | S1, S4, S6 |
| Small Key doors | **2** (1L west door → 1C; 1O northwest door → stairs to 2F) | HIGH | S1, S4, S5 |
| Big Key | **1** (1N, from the chest that drops after the Bubbles scatter) | HIGH | S1, S4 |
| Big Key locks | **2** (1N north door → 1H; 1D Big Chest) | HIGH | S1, S4 |
| Other items | Map (1G), Compass (1K), 100 rupees (1C), 18 blue rupees (1P, "90 rupees" total), arrows/hearts from pots in 1D/1F/2E | HIGH | S1, S4 |
| Enemies | Popo (blue/orange "tentacle" blob), Stalfos (blue skeleton), Eyegore (green sleeping one-eyed statue), Red Eyegore (crimson; only arrows to the eye hurt it), Bubble / Anti-Fairy (drains hearts+magic; cannot be killed without Magic Powder), Armos Knights (boss), rolling iron balls + giant ball (1C, 2C), Stalfos skulls (1D ambush), decorative Armos statues (1A, 1C) | HIGH | S1, S2, S3, S4 |
| Signature mechanics | Lift/burst pots to reveal floor switches; darker bridge slab; floor trigger tiles (correct vs trap); doors that slam shut (1J, 1L, 1C/2C shutters); Big Chest + skull ambush; Bubbles scatter after room clear; darkened rooms (1L, 1M, 1O) with torches in 1O; Sahasrahla telepathy tile in 1H; pushable blocks in 1H; Big Key gate; 1K↔1H forced one-way flow | HIGH | S1, S4, S2, S3 |

### 2.1 F1 spatial layout (map-derived, S2)

```
                    [1P]
          [1K] [1H] [1O] [1D] [1E] [1F]     row: 1K/1H/1D/1E/1F; 1P above 1O
          [1J]      [1C]      [1G]          row: 1J; 1C; 1L/1M; 1G
          [1N] [1C] [1L][1M]                row: 1N; 1C; 1L/1M
               [1B]
               [1A]
```

More precisely (map-pixel coordinates, S2 768×976):
- 1P `x≈390–505, y≈5–100` (directly above 1O, offset right).
- 1O `x≈265–505, y≈128–245`; two openings on its **north wall**: left = locked door → stairs to 2F, right = door → 1P; south door → 1D.
- Row 2: 1K `x≈20–110, y≈235–345`; 1H `x≈140–245, y≈285–470`; 1D `x≈270–500, y≈260–455`; 1E `x≈515–625, y≈260–455`; 1F `x≈635–745, y≈250–345`.
- Row 3: 1J `x≈15–110, y≈380–465`; 1N `x≈145–245, y≈500–700`; 1C `x≈265–505, y≈480–735`; 1L `x≈515–610, y≈490–575`; 1M `x≈625–750, y≈490–575`; 1G `x≈655–750, y≈385–465`.
- Row 4: 1B `x≈270–500, y≈750–850`; 1A `x≈285–500, y≈880–960`.

### 2.2 F2 spatial layout (map-derived, S3)

```
[2F]
[2E]
[2D]  [2C]  [2B]  [2A]        (2D–2A in one row; 2C is east of 2D, 2B east of 2C, 2A east of 2B)
```
- 2A `x≈410–500, y≈255–345`; 2B `x≈280–390, y≈255–345` (with a west stub to 2C); 2C `x≈155–260, y≈255–345`; 2D `x≈25–110, y≈255–345`; 2E `x≈25–110, y≈140–235`; 2F `x≈25–110, y≈15–105`.

### 2.3 Intended progression (original, verified against S1/S4/S5/S6)

Notation: `A → B [condition]`.

1. **1A**: 3 north exits. NW/NE open → 1B side ledges (dead ends over the chasm). Center door closed; lift middle pot, step on button → center door opens.
2. **1B**: 3 Popos on the bridge; step on the darker bridge slab → south + north doors open → north to 1C.
3. **1C**: rolling iron balls down the hall (a giant ball every few small ones); climb the side, get the 100-rupee chest on the east side via the side stairs/pots; north door → 1D (upper ledge).
4. **1D** (first visit): arrive on the upper balcony; Big Chest visible in the hall below but unreachable/undefined. Two hidden floor switches between the pots (one west, one east): west opens the west door (→1H), east opens the east door (→1E). Take east → 1E upper.
5. **1E** (upper): 2 Popos + 3 Stalfos; two doors on the east wall: take the top one → 1F.
6. **1F**: 1 Bubble (Anti-Fairy); 5 pots; middle pot hides a switch → south door opens → 1G.
7. **1G**: Map chest on the upper ledge; drop down, climb the stairs, west door → 1E (lower); west again → 1D.
8. **1D** (second visit): hit the west switch → west door → 1H upper.
9. **1H** (upper): 4 Stalfos; only way onward is the lower door on the west → 1J.
10. **1J**: doors slam; 4 Stalfos rise from the bone piles; defeat them (pots can be thrown at them) → doors open; north door → 1K.
11. **1K**: Compass chest on the upper platform; stairs down; east door → 1H lower.
12. **1H** (lower): Sahasrahla telepathy tile; push the right block aside; east door → 1D lower.
13. **1D** (lower): 2 sleeping Eyegores; Big Chest still locked (needs Big Key); east door → 1E lower.
14. **1E** (lower): go south, up the stairs, south door → 1L.
15. **1L**: dark room; entrance door slams; 2 Popos + 2 Bubbles; west door = Small Key locked; east door = opened by the floor tile near the east door → 1M.
16. **1M**: dark room; 3 Stalfos; 8 urns; the urn at the east wall (top one) holds **Small Key #1**; return to 1L.
17. **1L**: unlock the west door with Small Key #1 → 1C upper walkway; cross west → 1N.
18. **1N**: 2 Popos, 2 Stalfos, 1 Eyegore, 4 Bubbles hovering over the center tile; kill all non-Bubble enemies → Bubbles scatter → step the tile → **Big Key** chest appears/drops; open → Big Key; unlock north door → 1H lower.
19. **1H** (lower): climb the stairs, push the right block, at the telepathy tile turn right → 1D lower.
20. **1D** (lower): approach the Big Chest with the Big Key → 4 Stalfos skulls fall from the ceiling and fly at Link; fend them off; open the Big Chest → **Bow**; north door → 1O.
21. **1O**: dark room; light the torches (Lamp) if desired; 6 Popos + 2 Eyegores (one Eyegore carries **Small Key #2**); northeast door → 1P (optional: 18 blue rupees + 2 Bubbles); unlock the northwest door with Small Key #2 → stairs to 2F 2A.
22. **2A**: 2 Bubbles, 4 statues, 4 pots; southwest pot hides a switch → west door opens → 2B.
23. **2B**: 4 trigger tiles, 3 occupied by Eyegores, 1 empty in the back; the lowest (southern) tile opens the west door → 2C.
24. **2C**: rolling balls; hit the correct trigger tile → west door opens → 2D.
25. **2D**: 2 Stalfos + 1 red Eyegore; mosaic in front of the north door; defeat all → north door opens → 2E.
26. **2E**: 6 Popos + 2 red Eyegores (+6 pots); defeat all → north door opens → 2F.
27. **2F**: **Armos Knights** boss; Heart Container + Pendant of Courage → warp outside.

Optional / sequence-independent branches: **1P** (from 1O; 18 blue rupees, 2 Bubbles); **1C's 100-rupee chest** (east side); **1G/1K** chest order is fixed by the path; **1L/1M** can be visited before or after 1K/1H depending on the route, but Small Key #1 is always obtainable without keys (see §8.3).

---

## 3. Room-by-room matrix

Legend for the remake column: `pair N` = `pairId`/lock bit N (see §5); `→` = door target; "shard N" = Energy Trigger Shard index (0..3); room names in CAPS are the remake's English Mirror Palace names.

### 3.1 Overview table (21 rooms)

| Room | Original role (map/S1–S7) | Original enemies | Original item(s) | Original puzzle / gate | Original exits | Remake name & translation | Status |
|---|---|---|---|---|---|---|---|
| **1A** | Entrance hall; 3 north exits | 2 Armos statues (decorative); 0 live enemies | — | Middle pot hides button → center door | N×3: NW/NE → 1B side ledges (dead ends); N center → 1B bridge | **THE THRESHOLD (v1.3.2 redesign, D36)**: empty hall + **central great mirror** (400,238; 288×200; solid 262..538×146..330); **Shift** at (400,380) r96 plays the ~9.7 s mirror cinematic (reflection→black 5 s → red eyes → punch + radial cracks, **no shatter** → shadow dives into the mirror → 84f green energy conduit → north door lit); pair 1; no pots/switch/wreck/ledges/decor; spawn (400,508) | DELIBERATE (user-requested redesign; original 1A pots/ledges replaced) |
| **1B** | Bridge over chasm; 3 Popos | 3 Popo | — | Darker slab on bridge → N+S doors open | S → 1A; N → 1C; bridge side ledges (from 1A) | **THE GLASS BRIDGE (v1.3.2 redesign, D36)**: no enemies/chandeliers/old statues/plate; abyss restored to the v1.3.1 void look (stars/mist/shards, raised rim, broken-glass sawtooth; placement optimized); two functional wall mirrors (170,160 / 630,160) reflect Bryssa by proximity; two **水晶20** icosahedra (140,460 / 660,460; 20 hits each, hit R25 / solid R20) → photons (14f) → **水晶8** octahedron (400,320; solid R26, blocks the bridge); both full → heart awakens (slow Bezier / fast R1=150 / splits into 8 pyramids R2=88) + 72f conduit → pair 2 | DELIBERATE (user-requested redesign; original Popos/slab replaced) |
| **1C** | Rolling-ball hall; 100-rupee side chest | Rolling iron balls + periodic giant ball; 2 Armos statues at south corners | 100 rupees chest (east side) + 2 pot rupees | Dodge balls; giant ball → hide in alcove; stairs to upper walkway | S → 1B; N → 1D; W → 1N; E → 1L (walkway doors) | **THE ROLLING GALLERY**: 2 small-orb lanes + giant orb lane; 2 Armos-statue props; chest = **Shard 0** (east; `[E] OPEN CHEST - ENERGY SHARD`); S/N/W/E doors (pair 2/3/4/5; E = Small Key pair 5) | DELIBERATE (orb lanes horizontal) |
| **1D** | Grand Hall (2 levels); Big Chest | 2 sleeping Eyegores; 4 Stalfos skull ambush at Big Chest | **Bow** in Big Chest; 8 pots (arrows/hearts) | Hidden switches between pots W/E open W/E doors; Big Chest needs Big Key; approach with Big Key → skulls | S → 1C; N → 1O; W upper → 1H; W lower → 1H; E upper → 1E; E lower → 1E | **THE HALL OF REFLECTION**: 6 pots + 2 switches (W → pairs 7+8, E → pairs 9+10); 2 Eyegores; 4 skulls triggered by Big Key + proximity; Big Chest = **Prism Cannon**, Big Key gated | FIXED (switches added); elevation abstracted (DELIBERATE) |
| **1E** | Tall stairwell room; 6 pillar blocks; upper walkway | 2 Popo + 3 Stalfos | — | Two E doors (top=1F, bottom=1G); lower level → S stairs → 1L | W upper/lower → 1D; E upper → 1F; E lower → 1G; S → 1L | **THE PRISM STAIR**: 6 prism blocks; 2 Popos + 3 Stalfos; W→1D pair 9/10, E→1F pair 11, E→1G pair 12, S→1L pair 13 | OK |
| **1F** | First Bubble room; 5 pots | 1 Bubble | — | Middle pot hides switch → S door | W → 1E; S → 1G | **THE FIRST ECHO**: 5 pots (center hides switch → pair 14); 1 Bubble; W→1E pair 11; S→1G pair 14 | FIXED |
| **1G** | Map room (upper ledge + lower floor + stairs) | — | **Map** | Drop from ledge, stairs, W door → 1E | W → 1E; N → 1F | **THE CHART ROOM**: chest = **Palace Map + Shard 1** (`CHEST_MAP`, dual reward D35; `[E] OPEN CHEST - PALACE MAP`); W→1E pair 12; N→1F pair 14 | FIXED (Map restored, D35) |
| **1H** | Two-level hall; 4 Stalfos; telepathy tile; 2 pushable blocks; stairs | 4 Stalfos | — | E upper/lower doors to 1D; W upper door ↔ 1K (forced one-way in practice); W lower → 1J; S Big Key door → 1N | E upper → 1D; E lower → 1D; W upper → 1K; W lower → 1J; S → 1N (Big Key) | **THE HALL OF ECHOES**: 4 Stalfos; telepathy prop (Martha echo); stairs; W upper→1K **one-way** pair 15; W lower→1J pair 16; E→1D pairs 7/8; S→1N pair 17 (Big Key) | DELIBERATE (one-way seam; blocks omitted) |
| **1J** | Ambush room; doors slam; 4 Stalfos rise; bone piles + pots | 4 Stalfos (delayed rise) | — | Defeat 4 Stalfos → doors open; N → 1K | E → 1H (sealed during ambush); N → 1K | **THE SILENT ROOM**: 4 Stalfos with 10/24/38/52-frame rise; 4 pots + 4 bone props; E pair 16 sealed during ambush; N pair 18 opens on clear | FIXED (pots added) |
| **1K** | Compass room; upper platform + stairs | — | **Compass** | Take chest, stairs down, E door → 1H lower | E → 1H; S → 1J | **THE COMPASS CHAMBER**: chest = **Compass + Shard 2** (`CHEST_COMPASS`, dual reward D35; `[E] OPEN CHEST - COMPASS`); E→1H pair 15 (open side of one-way); S→1J pair 18 | FIXED (Compass restored, D35) |
| **1L** | Dark room; door slams; 2 Popos + 2 Bubbles | 2 Popo + 2 Bubble | — | W door = Small Key; E door = floor tile near E door → 1M | N → 1E (entry, slams); W → 1C (Small Key); E → 1M (tile) | **THE DARK GALLERY**: dark; 2 Popos + 2 Bubbles; plate (618,300) → pair 20; W→1C pair 5 (Small Key); E→1M pair 20; N→1E pair 13 kept passable | DELIBERATE (no slam) |
| **1M** | Dark urn room; 3 Stalfos; key in east-wall top urn | 3 Stalfos | **Small Key #1** (urn) | Find key urn → return 1L → unlock W door | W → 1L | **THE URN GALLERY**: dark; 8 urns; key in urn index 3 at (580,220) east-wall top; 3 Stalfos; W→1L pair 20 | FIXED |
| **1N** | Sum-of-everything room; Bubbles guard center tile | 2 Popo, 2 Stalfos, 1 Eyegore, 4 Bubbles | **Big Key** (dropped chest) | Kill all non-Bubbles → Bubbles scatter → step tile → chest drops → Big Key; N Big Key door → 1H | E → 1C; N → 1H (Big Key) | **THE VAULT OF THE BIG KEY**: same roster; tile (400,370) after clear → chest drops at center; E→1C pair 4; N→1H pair 17 (Big Key) | FIXED (tile-gated drop) |
| **1O** | Dark torch room; key Eyegore | 6 Popo + 2 Eyegore (1 key-bearing) | **Small Key #2** (key Eyegore) | Light torches (optional); NE door → 1P; NW locked door → 2F stairs | S → 1D; NW → 2A (Small Key); NE → 1P | **THE CANDLELIT DARK**: dark; 4 braziers (shoot to light, dims room); 6 Popos + 2 Eyegores (one gilded/key); S→1D pair 6; E→1P pair 21; W→2A pair 22 (Small Key) | DELIBERATE (exits on W/E) |
| **1P** | Optional treasure room; 18 blue rupees | 2 Bubbles | 18 blue rupees (90 rupees) | — | W/SW → 1O | **THE TREASURY OF LIGHT**: 18 blue motes decor + **Shard 3** floating over pedestal; 2 Bubbles; W→1O pair 21 | DELIBERATE (rupees→shard) |
| **2A** | 2F landing room | 2 Bubbles; 4 statues (decor) | — | SW pot hides switch → W door → 2B | E/N stairs → 1O; W → 2B | **THE UPPER LANDING**: 4 statues; 4 pots (SW hides switch → pair 23); 2 Bubbles; E→1O pair 22 (Small Key); W→2B pair 23 | FIXED (SW switch) |
| **2B** | 4 trigger tiles; 3 Eyegores + 1 empty back tile | 3 Eyegores (on 3 tiles) + 2 pots | — | Lowest (south) tile opens W door → 2C | E → 2A; W → 2C | **THE SENTINEL FLOOR**: 4 glyph tiles (S correct → pair 24; W/E/N traps → darts); 3 Eyegores on S/W/E tiles; N tile empty "back" tile; E→2A pair 23; W→2C pair 24 | FIXED (3 Eyegores) |
| **2C** | Rolling-ball room with shutters | Rolling balls (both directions) | — | Correct tile opens W door → 2D | E → 2B; W → 2D | **THE UPPER GALLERY**: 2 small-orb lanes + giant; 3 glyph tiles (NW correct → pair 25; SE & N traps); E→2B pair 24; W→2D pair 25 | FIXED (NW correct); UNCERTAIN (source ambiguity) |
| **2D** | Pre-boss room; mosaic before N door | 2 Stalfos + 1 red Eyegore (+2 pots) | — | Defeat all → N door → 2E | E → 2C; N → 2E | **THE CRIMSON WATCH**: 2 Stalfos + 1 red Eyegore (cannon-only); 2 pots; mosaic before N door; E→2C pair 25; N→2E pair 26 opens on clear | OK |
| **2E** | Last room before boss | 6 Popos + 2 red Eyegores; 6 pots | — | Defeat all → N door → 2F | S → 2D; N → 2F | **THE LAST MIRROR**: 6 Popos + 2 red Eyegores; 6 pots; S→2D pair 26; N→2F pair 27 opens on clear | FIXED (6 pots) |
| **2F** | Boss room: 6 Armos Knights | 6 Armos Knights | Heart Container, Pendant of Courage (reward) | Boss patterns: circle dance → line charge → final red knight hops at player | S → 2E; warp out on reward | **THE LOOKING-GLASS**: great mirror; 4 knight statues; S door sealed on entry; **Mirror Bryssa** boss (5 Prism Cannon hits) → 1140-frame cutscene → closing narration | DELIBERATE (required boss replacement) |

### 3.2 Detailed room notes (original evidence → remake translation)

#### 1A — entrance (remake: THE THRESHOLD)
- **Original**: Entered from outside (south stairs/light). Three exits **all on the north wall**: NW and NE open doors lead to two narrow **ledges over the chasm** in 1B (dead ends); the middle door is closed. Three pots, one in each north alcove; the middle pot hides a button that opens the middle door. Two Armos statues flank the entrance area. (S1; S4: "three exits, all to the north... northwest and northeast ones lead to a big hole in the floor and the middle one is closed"; S2 map.)
- **Remake (v1.3.0/v1.3.1, historical)**: 3 pots (middle hid switch → pair 1); 2 `PROP_LEDGE_GAP` dead-end arches; trainer wreck at (400,466); 2 mirror panels, 2 statues, mosaic, arch, chandelier; spawn (400,508).
- **Remake (v1.3.2, D36 — current)**: **empty hall + central great mirror**. `PROP_MIRROR_EVENT` at **(400,238)**, visual **288×200**; solid mirror base/frame `x=262..538, y=146..330` (276×184), leaving ~200 px to walk around either side to the N door (400,84). Interact point **(400,380)**, radius **96** (front of the mirror only); view position **(400,430)**; spawn **(400,508)**. `Ch3MirrorSystem` registers it as the single `MIRROR_MODE_EVENT` mirror. **Prompt, world cue and trigger all share this single r96 radius** (`Ch3Mirror::inInteractRange` / `mirrorPromptVisible()`; 2026-12-26 — the old 96–108 cue band was removed: `(400,481)` shows nothing, `(400,470)` shows cue + triggers). **Shift edge** in range starts the 582-frame (~9.7 s) cinematic: `APPROACH` 30f (auto-retreat to view, facing mirror, input frozen) → `DARKEN` **300f / 5.0 s** (coloured reflection → black) → `EYES` 40f (red eyes) → `PUNCH` 44f (hit at timer=12; radial cracks expand over 24f; **mirror does not shatter and has no hole**) → `SHADOW` 84f (black figure dives into the mirror) → `ENERGY` 84f (braided green energy cable from the mirror back to the north door; door dark → lit). On `DONE`: `openLocks |= 1<<LB_PAIR_1` (pair 1), `rooms[1A].cleared = true`, `extras |= 1`, autosave. Afterwards the mirror keeps radial cracks + a faint 30% reflection; Shift no longer replays; near prompt (r96 + front zone) becomes `THE MIRROR IS CRACKED`. The old pots/switch/wreck/ledges/side mirrors/statues/mosaic/chandelier/arches are **all removed**; `PROP_LEDGE_GAP` stays in the enum but is unused. Opening 12-page narration is unchanged (it still says "wreck of her trainer" as text); the 3-line wake-up dialogue is unchanged; `drawIntro` visuals are reworked to the mirror-lit empty hall (no wreck). **Input edges**: `interactWas` is non-saved; `suppressHeldInput()` (finishLoad / countdown / room enter / 1A freeze / death) stops a held E from firing on the first unfrozen frame. **Map/Compass**: pair 1 is still a sealed `openLocks` bit; target priority and graph unchanged. Evidence/QA: `docs/CH3_1A_1B_REDESIGN.md` §2; QA artifacts `art/readme/v1.3.2_ch3/` (235 shots / 513 checks; 2026-12-26 re-run: 222/235 identical + 13 2F cut_* ≤1 LSB); lock-graph gate 1,295/0; final numbers in REMake §11.7.

#### 1B — chasm bridge (remake: THE GLASS BRIDGE)
- **Original**: Wide chasm with a central N–S bridge. 3 Popos occupy the bridge/north end. The floor of the bridge has one darker slab; stepping on it opens **both** the south door (behind you) and the north door. Two side platforms at the SW/SE (reached from 1A's side doors) are dead ends. Players cannot walk from the side platforms to the bridge. (S1; S4: "three blue and red enemies... the door you just came in and the door to the north are both closed, but there is a tile on the floor... Step on it and both doors open"; S2.)
- **Remake (v1.3.0/v1.3.1, historical)**: pits `(56,236,302,158)` and `(442,236,302,158)` leave a central bridge; 3 Popos; `PL_BRIDGE` at (400,320) → pair 2; 4 pillars, 2 panels, 2 statues, 2 chandeliers.
- **Remake (v1.3.2, D36 — current)**: **no enemies, no chandeliers, no old statues, no plate**. Bridge/chasm geometry is unchanged in outline (pits `(56,236,302,158)` / `(442,236,302,158)`; bridge x358..442); the **abyss is restored to the v1.3.1 void look** — deep violet/cyan void with stars, mist and floating glass shards, raised rim/inner walls, and broken-glass sawtooth teeth along the top/bottom rims; only the sawtooth placement is optimized (evenly spaced, aligned to the rim, clipped to each pit span, clear of the bridge opening, bollards and corners). The bridge/crystals/braided cables are the new design. Four low corner pillars remain as bridge scenery (non-blocking). **Wall mirrors**: two `PROP_MIRROR_PANEL` at **(170,160)** and **(630,160)** (80×100) registered as `MIRROR_MODE_WALL`; by proximity they show Bryssa's reflection (full strength r38, falloff 118). **Crystal puzzle** (`Ch3CrystalPuzzle`): two **水晶20** icosahedra at **(140,460)** and **(660,460)** — 20 Space hits each, hit radius 25, solid radius 20; a **水晶8** octahedron at **(400,320)** — hit radius 30 / solid radius 26, blocks the bridge until awakened. Each crystal-20 hit fires a photon along its pipe to crystal-8 (**14f** flight); on arrival crystal-8 charge +1 (0..40; 20 hits = 50%, 40 = 100%). **Stop firing 42f** or **switch to the other crystal-20** → the neglected one drains in **24f** (`ENERGY RECALLED`), photons retreat, progress resets to 0/20; a **FULL** crystal never decays. When both are full and every photon has arrived, crystal-8 awakens: **slow 8-segment cubic-Bezier spin** (480f/rev, uneven), **fast 96f/rev** inside **R1=150**; inside **R2=88** it splits into **8 triangular pyramids** over 22f (passable), recombines over 26f + fast spin when leaving R2, slow again after leaving R1 (symmetric N/S passage). On `DOOR_LIT` (72f after awakening): `openLocks |= 1<<LB_PAIR_2` (pair 2), `extras |= 2`; `cleared` on 1B is set at **heart full** (crystal-8 awakens). Autosaves: each crystal-20 full, heart full, door lit. Entering/leaving 1B clears partial (non-FULL) progress; FULL crystals + awakened heart persist. Prompts/floats: `[SPACE] SHOOT THE CRYSTAL - n / 20`, `CRYSTAL 20 IS FULL`, `ENERGY RECALLED - SHOOT TO REFILL`, `ALREADY FULL`, `FEED BOTH CRYSTALS - THE HEART IS DIM`, `THE HEART FEEDS THE SPAN`, `THE HEART MAKES WAY`, `THE HEART IS AWAKE - THE SPAN IS LIT`, `THE HEART AWAKENS`, `THE SPAN IS LIT`, `FEED BOTH CRYSTALS TO WAKE THE SPAN` → **`THE SPAN IS WAKING`** during the 72f conduit fill, `FEED THE CRYSTALS`; hitting the un-split heart shows the **tri-state** `FEED THE OUTER CRYSTALS` / `THE HEART FEEDS THE SPAN` / `THE HEART IS AWAKE` (2026-12-26; `THE HEART IS SEALED` removed); art world cues: `[SPACE]` + `CRYSTAL 20 - n / 20` y≈384..408 (hidden while FULL/DRAIN), heart `THE HEART - n / 40` / `THE HEART MAKES WAY` / `THE HEART IS AWAKE` / `THE HEART FEEDS THE SPAN` y≈258. **Map/Compass**: pair 2 is still a sealed `openLocks` bit; 1B is never marked/targeted; graph/priority unchanged. Evidence/QA: `docs/CH3_1A_1B_REDESIGN.md` §3; QA artifacts `art/readme/v1.3.2_ch3/` (235 shots / 513 checks; 2026-12-26 re-run: 222/235 identical + 13 2F cut_* ≤1 LSB); final numbers in REMake §11.7.

#### 1C — rolling-ball hall (remake: THE ROLLING GALLERY)
- **Original**: Tall multi-level hall. Iron balls roll down the hall; every few small balls a giant ball fills the whole lane and the player must hop into a side alcove/wall gap. Lower section has 2 Armos statues flanking the south door; the player climbs either side past the ball lanes. East side has a side area with a flight of stairs and a chest containing **100 rupees**, flanked by 2 pots. Two stairs at the top lead up to the raised north exit → 1D. The upper walkway also connects W → 1N and E → 1L (later in the dungeon, after the Small Key). (S1; S4; S2; S6.)
- **Remake**: 3 ball tracks (`y=238` 2 orbs; `y=400` 2 orbs + 1 giant); central mirror platform solid `(350,290,100,64)` acts as the safe alcove; 2 `PROP_STATUE_EYEGORE` at (148,490)/(652,490) for the Aymos-statue corners; stairs props (orphan 118/682,420 rendered as low flush relief); chest **Shard 0** (`CHEST_SHARD`, prompt `[E] OPEN CHEST - ENERGY SHARD`) at (682,354) (east side, where the 100-rupee chest was); doors S 400→1B pair 2, N 400→1D pair 3, W 300→1N pair 4, E 300→1L pair 5 (Small Key).
- **Deviation**: original ball lanes run **down the hall (north→south)** with the player racing up the sides; the remake uses **horizontal lanes** across the screen (same as 2C's original). The dodge-the-orbs / giant-orb-forces-alcove intent is preserved. Marked DELIBERATE; see §9 D8.

#### 1D — Grand Hall (remake: THE HALL OF REFLECTION)
- **Original**: Two-level hall. The upper balcony has doors on both the **east and west** walls; the switches that open them are hidden **between the pots**, one to the west and one to the east (S4: "There are doors both east and west, and the switches to open them are in between pots, one to the west, one to the east"; S1: "The access tile is behind the two pots"). Arrival from 1C puts the player on the upper ledge overlooking the hall; the Big Chest on the central raised platform is not reachable from there. The lower level has 2 sleeping Eyegores, 8 pots (4 pairs, yielding arrow bundles/hearts), the Big Chest (Bow), and four side doors: upper W/E to 1H/1E upper, lower W/E to 1H/1E lower. With the Big Key, approaching the Big Chest triggers **four Stalfos whose skulls fly at Link**; once they give up/are dealt with, the chest opens → Bow. North door → 1O; south door → 1C. (S1; S4; S2; S6.)
- **Remake**: 6 pots at (170,255)/(170,315)[switch]/(630,255)/(630,315)[switch]/(170,370)/(630,370); the two switch urns carry a subtle gold base-rune idle tell; plates at (170,315) → **pairs 7+8** (both west doors), (630,315) → **pairs 9+10** (both east doors) — handled specially in `ch3_glass_palace_explore.inc` (the single plate opens both the upper and lower door of its side, so the "upper balcony switch" unlocks the matching side pair; lead decision). Doors: S 400→1C open; N 400→1O open; W 205/405→1H pairs 7/8 sealed; E 205/405→1E pairs 9/10 sealed. 2 Eyegores at (250,315)/(550,315); 4 `EN_SKULL` group-2 spawns south of the dais at (320,386)/(480,386)/(340,436)/(460,436) with spawn delays 12/24/36/48 (so basic bullets have clear sightlines), triggered when `bigKey` and player within 112 px of the Big Chest. Big Chest at (400,300) = **Prism Cannon**, gated on Big Key; while the ambush is active the prompt is the live counter `DEFEAT THE SKULLS - N LEFT` (falls back to `DEFEAT THE SKULLS`), and once cleared it is `[E] OPEN THE BIG CHEST - PRISM CANNON`; without the Big Key `BIG KEY REQUIRED - PRISM CANNON` (badge `BIG KEY REQUIRED`, no E keycap). Central raised platform `(350,270,100,70)` + stairs/mosaic; 4 statues, mirror panel, 4 chandeliers.
- **Deviations**: (a) single-screen top-down abstraction of the two elevations — upper/lower doors are the y=205/y=405 doors; arriving from 1C at (400,508) is at the lower (south) side rather than literally on a balcony; (b) 6 pots instead of 8 (remake keeps 2 per side on the balcony plus 2 heart pots; original's 8 pots yield arrows/hearts, which do not exist in the remake); (c) switch geometry: original switches are "between the pots" on each side; remake has a 2-pot stack per side with the switch under the middle urn. All DELIBERATE / acceptable.

#### 1E — stairwell with pillars (remake: THE PRISM STAIR)
- **Original**: Tall room with an upper walkway, lower floor, six raised square pillar blocks (3×2 pattern), 2 Popos and 3 Stalfos. Two doors on the **east** wall: top → 1F, bottom → 1G. Two doors on the **west** wall: upper → 1D upper, lower → 1D lower. Bottom stairs lead up to the south door → 1L. (S1; S4; S2; S6.)
- **Remake**: 6 prism blocks (260/368/476 × 235/345); 2 Popos (170,290)/(630,300); 3 Stalfos (180,450)/(620,450)/(400,160); stairs prop (400,490); doors W 205→1D pair 9 sealed (both sides), W 405→1D pair 10 open on 1E side (1D side sealed until the east switch), E 205→1F pair 11 open, E 405→1G pair 12 open, S 400→1L pair 13 open.

#### 1F — first Bubble (remake: THE FIRST ECHO)
- **Original**: 1 Bubble (Anti-Fairy) and **5 pots** (4 corners + 1 center); the **center** pot hides the switch that opens the south door to 1G. West door → 1E. (S2 map: five urn sprites; S4: "5 pots... Lift the middle pot"; S7: "five jars. The middle jar has a switch"; modern S1 says "4 pots" — treated as an error; map+2 walkthroughs win.)
- **Remake**: 5 pots (300,255)/(500,255)/(400,345)[hides switch]/(300,440)/(500,440); plate (400,345) → pair 14; 1 Bubble (280,300); W 205→1E pair 11; S 400→1G pair 14 (centered).
- **Status**: FIXED (was 4 pots / SE switch / S door at 560).

#### 1G — Map room (remake: THE CHART ROOM)
- **Original**: Enter from 1F's south door on the upper ledge; **Map** chest on the east/right side; drop from the ledge, climb the stairs, west door → 1E lower; north door → 1F. (S1; S4; S2; S6.)
- **Remake**: chest **Palace Map + Shard 1** (`CHEST_MAP`, shardIndex 1; dual reward D35) at (560,168); chest emblem = map scroll, prompt `[E] OPEN CHEST - PALACE MAP + SHARD`; opening sets `hasMap`, grants Shard 1 (shard counters unchanged), float `PALACE MAP`, 2-line dialogue ("The palace map. Every hall, every lock." / "Press TAB to open it."), `sndItemFanfare`, auto-save. Sealed-N hint: "Star charts of a palace that should not exist. **The map waits above.**" Orphan stairs prop (500,246) rendered as low flush relief landing; mosaic; W 405→1E pair 12; N 400→1F pair 14. Map functions/controls: `docs/CH3_MAP_COMPASS.md`.
- **Map function (D35)**: the original Map item is restored with a remake-native use — **TAB / M** opens an in-game 21-room map overlay (visited/current rooms, doors and lock states, objectives/path when the Compass is held); E closes; no map → `NO MAP - THE CHART ROOM HOLDS IT`. See `docs/CH3_MAP_COMPASS.md`.

#### 1H — Hall of Echoes (remake: THE HALL OF ECHOES)
- **Original**: Two-level hall. Upper portion: 4 Stalfos; upper right door → 1D upper; upper left door → 1K. Lower portion: pushable blocks + stairs, Sahasrahla telepathy tile, right door → 1D lower; lower-left door → 1J; south Big Key door → 1N. In practice the flow is forced: on the first visit from 1D, the only onward option is the lower-left door to 1J; after the 1K Compass, the player exits 1K's east door into 1H's lower portion, then heads right to 1D lower. (S1; S4; S2; S5.)
- **Remake**: 4 Stalfos; `PROP_TELEPATHY` at (620,430) with Martha-echo dialogue; stairs prop (400,498); E 205 → 1D pair 7 sealed both sides, E 405 → 1D pair 8 **open on the 1H side** (1D side sealed until the west switch; the 1H lower → 1D lower telepathy route stays passable even in sequence-break runs); W 300 → 1K pair 15 **one-way from 1H** (1K side open); W 430 → 1J pair 16; S 400 → 1N pair 17 (Big Key); 2 pillars, mirror panels, 2 banners, 2 chandeliers.
- **Deviations**: (a) 1K→1H one-way seam (encodes the original's forced "your only option is the lower door on the left"; the original door is physically two-way, but the intended route is one-way); (b) 2 pushable blocks omitted — stairs + columns instead (lead decision); (c) telepathy tile placed at the lower-right (matches "at the telepathy tile, turn right").
- **Note on original 1H internal layout**: the map's top-center staircase icon and the two-level overlap are ambiguous; the functional reading above is consistent with all walkthroughs.

#### 1J — ambush room (remake: THE SILENT ROOM)
- **Original**: Enter from 1H's lower-left door; doors slam shut; 4 Stalfos rise from the 4 bone piles on the floor after a delay; pots in the corners can be thrown at them; defeat all → doors open; north door → 1K. (S1: "four Stalfos will rise from the remains"; S4; S2: 4 bone piles + pots at corners.) ludo.guide says "three more Blue Stalfos" — contradicted by S1/S4 and the 4 bone piles on the map; **4** is used.
- **Remake**: 4 `EN_STALFOS` group 1 with delays 10/24/38/52; 4 pots; 4 bone props; E 430→1H pair 16 (sealed while ambush active); N 400→1K pair 18 (opens when group 1 cleared); `clearLock=18`.

#### 1K — Compass room (remake: THE COMPASS CHAMBER)
- **Original**: **Compass** chest on a raised platform at the top; stairs down; exit **east** → 1H lower; south door → 1J. (S1; S4; S2.)
- **Remake**: chest **Compass + Shard 2** (`CHEST_COMPASS`, shardIndex 2; dual reward D35) at (400,164); chest emblem = compass rose, prompt `[E] OPEN CHEST - COMPASS + SHARD`; opening sets `hasCompass`, grants Shard 2, float `COMPASS`, 2-line dialogue ("A compass. It points to what the palace still hides." + map-dependent second line: with map "Open the map with TAB - the needle shows the way."; without map "The chart room holds the map. The needle works without it."), `sndItemFanfare`, auto-save. Hint: "An astrolabe of black glass turns above the **compass**." Aligned stairs prop (400,490) → S door; E 300→1H pair 15 (open); S 400→1J pair 18 (sealed).
- **Compass function (D35)**: restored as an objective guide — top-band HUD chips, in-world wayfinder (room/door-level only, never a 2B/2C plate), room ping toast and map objective/path/compass-rose layer; target priority and neutral rules in `docs/CH3_MAP_COMPASS.md`.

#### 1L — dark gallery (remake: THE DARK GALLERY)
- **Original**: Dark room; entry door slams behind you; 2 Popos + 2 Bubbles; both exits (W to 1C, E to 1M) are shutters. The east door opens via a floor tile near the east door; the west door requires **Small Key #1** (used from the 1L side after 1M). (S1; S4; S2: N entry + W/E doors; S6.)
- **Remake**: `dark=1`; 2 Popos (220,300)/(580,430); 2 Bubbles (300,430)/(520,220); plate (618,300) → pair 20 (east door 1M); W 300→1C pair 5 (Small Key); E 300→1M pair 20; N 400→1E pair 13 kept **passable** (no slam) — lead decision.
- **Note**: Bubbles in 1L are cleared by `scatterBubbles` when the last Popo dies (remake behavior, shared with 1N) — original Anti-Fairies remain; harmless deviation, see §9 D14.

#### 1M — urn gallery (remake: THE URN GALLERY)
- **Original**: Dark urn room; 3 Stalfos; 8 urns; **Small Key #1** in the urn at the east wall (top one per S4; "against the east wall" per S6). Only exit: back west to 1L. (S1; S4: "Another dark room, with Blue Stalfos and pots. The pot in the east wall, the top one holds a Small Key"; S6; S2: 8 urn sprites.)
- **Remake**: `dark=1`; 8 urns; key in urn index 3 at (580,220) (east wall, top); 3 Stalfos (260,300)/(540,300)/(400,180); W→1L pair 20.
- **Status**: FIXED (key was SW pot, non-dark).

#### 1N — Big Key vault (remake: THE VAULT OF THE BIG KEY)
- **Original**: The "sum of everything" room: 2 Popos, 2 Stalfos, 1 Eyegore, 4 Bubbles hovering over the center. Kill all non-Bubble enemies → Bubbles scatter out of the way → step on the tile/switch they guarded → the **Big Key** chest drops/appears (Big Key); north door (Big Key) → 1H. 2 pots; 2 Armos-style guardian statues at corners. (S1; S4; S2; S6.)
- **Remake**: 2 Popos, 2 Stalfos, 1 Eyegore, 4 Bubbles circling the center at radius 54–74; 2 pots; glyph tile at (400,370) "correct"; before clear the tile shows a dormant eye-socket and prompt `CLEAR THE ROOM TO UNLOCK THE TILE`; after `cleared` the tile lights up ("THE TILE IS CLEAR - STEP ON IT"; `[STEP] DROP THE CHEST` badge + prompt `STEP ON THE TILE TO DROP THE CHEST`), stepping it sets `chestDropped` → Big Key chest at (400,300) (the guarded center spot) with "THE BIG KEY CHEST FALLS"; `[E] CLAIM THE BIG KEY`; N 400→1H pair 17 (Big Key); E 300→1C pair 4.
- **Deviations**: original chest sits on the raised north dais below the Big Key door (map) while the guarded trigger tile is in the center; remake drops the chest on the guarded center tile. Also original 1N is described as 2 Popos + 2 Stalfos (not visible on the map snapshot — treated as HIGH from S1/S4). See §9.

#### 1O — candlelit dark (remake: THE CANDLELIT DARK)
- **Original**: Dark room; torches to light (Lamp); 6 Popos + 2 Eyegores (one carries **Small Key #2**). Both special exits are on the **north wall**: NE door → 1P (optional 18 blue rupees, guarded by 2 Bubbles); NW **locked** door → stairs up to 2F 2A. South door → 1D. (S1; S4: "door to the northeast with lots of rupees... exit to the northwest"; S5: "door on the left (the right leads to money), go up the stairs"; S2: two north-wall openings.)
- **Remake**: `dark=1`; 4 braziers at (230,200)/(570,200)/(230,420)/(570,420) — shoot or prism-splash to light; each lit brazier reduces darkness (86 − 18×lit, floor 14); 6 Popos; 2 Eyegores (400,170 key-bearing/gilded; 590,390 normal); S 400→1D pair 6 open; E 300→1P pair 21 open; W 300→2A pair 22 (Small Key).
- **Deviations**: exits mapped to W/E doors instead of two north-wall openings (DELIBERATE, lead decision); torches lit by bullets instead of the Lamp (DELIBERATE).

#### 1P — rupee treasury (remake: THE TREASURY OF LIGHT)
- **Original**: Optional room entered from 1O's northeast door; 18 blue rupees (90 rupees total) in a grid, 2 Bubbles patrolling; single exit back to 1O. (S1; S4; S2: 18 blue motes in a 6×3 grid; S6: "eighteen blue motes" per remake hint.)
- **Remake**: **Shard 3** floating at (400,326) over a pedestal (the 18 blue rupees → 1 shard per agreed chest mapping; 18 blue motes rendered as decor); 2 Bubbles; W 300→1O pair 21.

#### 2A — upper landing (remake: THE UPPER LANDING)
- **Original**: Arrive from 1O's stairs; 2 Bubbles, 4 decorative statues, 4 pots; the **southwest** pot hides the switch that opens the west door → 2B. (S1; S4: "the southwest pot hides a switch"; S3 map: 4 corner statues + 4 center pots + top-center stair/door.)
- **Remake**: 4 statues on 3D plinths (230/570,198/452 on solids 208/548,176/430); 4 pots at (430,350)/(510,350)/(430,440)[switch]/(510,440) — the SW switch urn has a subtle gold base-rune idle tell; plate (430,440) → pair 23; 2 Bubbles; E 300→1O pair 22 (Small Key); W 300→2B pair 23; orphan stairs prop (660,150) rendered as low flush relief (walkable decoration); sealed W door hint "A SWITCH LIES BENEATH THE SOUTHWEST URN".
- **Deviations**: arrival via E door + stairs prop instead of the top-center stairs (DELIBERATE).

#### 2B — sentinel floor (remake: THE SENTINEL FLOOR)
- **Original**: 4 door-trigger tiles; **3 Eyegores** stand on 3 of them, 1 tile in the back is empty; the **lowest/southern** tile opens the west door → 2C. (S1: "another locked door, and three Eyegores. The Eyegores are all standing on door trigger tiles, for a total of four triggers including the one in the back... If you test the lowest floor tile, the door will snap open"; S4: "The southern Cyclops hides the switch... Make him move, hit the switch, and go west"; S3 map: exactly 3 green Eyegores + 2 pots.)
- **Remake**: 4 glyph plates: S (400,430) **correct** → pair 24; W (240,300), E (560,300), N (400,175) traps (dart volley); 3 Eyegores on S/W/E plates; N plate is the empty back tile; E 300→2A pair 23; W 300→2C pair 24. `updatePlatesExplore` blocks a plate while any enemy is within 30 px (so the player must lure the Eyegore off its tile). Hints/prompts (softened 10:10, art-round 14:00): room hint "Four tiles. Three sentinels. One of them opens the way."; sealed W door prompt "THE TRUE TILE OPENS THE WAY"; near a plate (<=56 px): `STEP ON A FLOOR PLATE` + in-world `[STEP] TEST PLATE` badge — proximity only, identical on all candidates; fallback "TEST THE FLOOR PLATES - ONE OPENS THE WAY". All 4 candidate plates share the same neutral look until stepped (no pre-highlight of correct/trap; arrow glyphs point outward: N↑ S↓ W← E→; see D33). Guard Eyegores at (110,220)/(690,220) are **spectral** (non-solid); corner piers at (160/604,140/460) are matte 3D solids; the centre solid (376,290,48×48) renders as a matte pedestal with an inset diamond (no eye/socket, so candidate plates are the only arrow sockets); no on-axis chandelier/shaft over the N plate; the fallback hint "TEST THE FLOOR PLATES - ONE OPENS THE WAY" is suppressed once pair 24 is open.
- **Status**: FIXED (was 4 Eyegores).

#### 2C — upper rolling gallery (remake: THE UPPER GALLERY)
- **Original**: Rolling balls crossing the room; both doors are shutters; a floor-trigger puzzle opens the west door → 2D. Old S4: "Hit the northwest switch to open the doors, exit west"; S5: "Press the upper left button"; S3 map shows 3 floor arcs at **NE, SW, SE** (no NW arc). **UNCERTAIN**: the map's arcs do not match the two walkthroughs' "NW/upper-left". Remake follows the walkthrough prose (NW).
- **Remake**: 3 ball tracks (y=250 2 orbs, y=400 2 orbs + giant); 3 glyph plates: NW (178,170) **correct** → pair 25; SE (624,478) trap; N-center (400,165) trap; E 300→2B pair 24; W 300→2D pair 25; central altar/mosaic, stairs (orphan at 360,480 rendered as low flush relief), 2 spectral statues, mirror panel. Hints/prompts (softened 10:10, art-round 14:00): room hint "The orbs roll faster up here. One glyph is true."; sealed W door prompt "THE TRUE GLYPH OPENS THE WAY"; near a plate (<=56 px): `STEP ON A FLOOR GLYPH` + `[STEP] TEST PLATE` badge (proximity only, identical on all candidates); fallback "TEST THE FLOOR GLYPHS - ONE OPENS THE WAY"; all 3 candidate plates neutral until stepped; arrow glyphs point outward (NW←, SE↓, N↑) — directional glyphs, not a highlight (see D33); the centre solid (350,285,100×60) renders as a stepped matte altar (no large oval eye/socket); 2 corner piers at (120/640,130) matte 3D; statues at (100/700,220) **spectral**; fallback hint "TEST THE FLOOR GLYPHS - ONE OPENS THE WAY" is suppressed once pair 25 is open.
- **Status**: FIXED (correct tile moved SW→NW). See §9 D11 (UNCERTAIN).

#### 2D — crimson watch (remake: THE CRIMSON WATCH)
- **Original**: 2 Stalfos + 1 **red** Eyegore (impervious to sword/pots; only arrows to the eye hurt it, two hits); mosaic on the floor before the north door; 2 pots; defeat all → north door → 2E; east door → 2C. (S1; S4; S3 map: red Eyegore on the mosaic before the north door, 2 pots; Stalfos absent from the snapshot state.)
- **Remake**: 2 Stalfos (240,200)/(560,200); 1 red Eyegore (400,310); 2 pots (170,452)/(630,452); mosaic (400,175) before the N door; E 300→2C pair 25; N 400→2E pair 26 (opens on clear); 2 knight statues, mirror panel, 2 banners, chandelier.

#### 2E — last mirror (remake: THE LAST MIRROR)
- **Original**: 6 Popos + 2 red Eyegores (only arrows to the eye); 6 pots along the sides (S3 map; S6: "Grab the items in the pots AFTER you make the kills"); defeat all → north door → 2F. (S1; S4; S3; S6.)
- **Remake**: 6 Popos + 2 red Eyegores; 6 pots; S 400→2D pair 26; N 400→2F pair 27 (opens on clear); 4 knight statues, mirror panel, 2 banners, chandelier, mosaic.
- **Status**: FIXED (was 4 pots).

#### 2F — boss (remake: THE LOOKING-GLASS)
- **Original**: Boss room, 6 Armos Knights: they circle in formation, then line up and bounce; the last surviving knight turns red and hops at Link. Defeating them yields the Heart Container and Pendant of Courage, and warps Link out. (S1; S4; S3 map: 6 knights in 2 rows of 3.)
- **Remake (required replacement)**: The great mirror at the end of the hall; **Mirror Bryssa** (Bryssa's shadow/reflection, referencing OoT Water Temple Dark Link) steps out of the mirror; 120 HP and 5 Prism Cannon hits; phases/clones/laser (see `CH3_EASTERN_PALACE_REMAKE.md`); on defeat: PH_DYING 120 frames → cutscene PH_ENDING 1140 frames / 19.0s with 6 lines ("You're still here." / "I'm still here." / "Then go... before the mirror remembers you." / "Bryssa! Can you see me?" / "Martha." / "Take my hand!") → `isFinished()` → `game.h::startCh3Epilogue()` 5-page closing narration ("The signal had led Martha to her. / It was not enough.") → Mission Complete. South door sealed on entry. 4 knight statues, 2 chandeliers, floor mosaic.

---

## 4. User requirements ↔ reference mapping

| # | Requirement (user) | Original ALttP element | Remake implementation (contract) | Verification |
|---|---|---|---|---|
| 1 | Bow → laser cannon (**Prism Cannon**); hold Shift to lock (2D Z-target), fires after 2.0 s; if target died and Shift still held, auto-lock next target | Bow from 1D Big Chest; no lock-on in ALttP | `ch3_types.h`: `LOCK_FRAMES=120`, `LOCK_COOLDOWN=30`, `BOSS_PRISM_DAMAGE=24`. `ch3_glass_palace.h`: `updateLock`/`firePrismAt`; `Ch3LockView`/`Ch3BeamView`. Red Eyegore & Mirror Bryssa only hurt by cannon. | See REMake §audit: lock timing, 1-shot kill, chain count, release behavior, boss 5-shot |
| 2 | Base attack stays clumsy bullets, no lock-on | Sword/bow basics in ALttP | `fireBasic`: 12-frame cooldown, ±0.055 rad alternating jitter, speed 7.2, damage 1, life 74; never homes/locks. Red Eyegore immune; Bubbles pass-through. | See REMake §audit: bullets, no lock, red Eyegore "IMMUNE" |
| 3 | Final boss = Mirror Bryssa (shadow/reflection; OoT Water Temple Dark Link homage) steps out of mirror at end of room, fights, then triggers cutscene | Armos Knights boss + Pendant warp-out | Room 2F `PROP_MIRROR_MAIN`; `Ch3BossState` (120 HP, 3 phases, patterns 0–3, clones, laser, teleport); PH_DYING (120f) → PH_ENDING cutscene 1140 frames (19.0s), 6 lines; `isFinished()` → Game `startCh3Epilogue()` (5 pages) → Mission Complete | Verified in headless audit (5 hits, phases 72/24, 1260 frames, 6 lines, isFinished); closing narration updated for Ch4 continuity (D31) |
| 4 | Map structure, level design, lock-and-key, chests replicate ALttP Eastern Palace 1:1; key chests stay; money/other chests → **Energy Trigger Shards**; art = Mirror Palace **(v1.3.2: 1A/1B redesigned by user request — D36; the other 19 rooms, graph, locks and chests remain 1:1 / v1.3.1)** | 21 rooms; 2 small keys, 2 small-key doors, 1 big key, 2 big-key locks; 8 item sources | 21 rooms in `ch3_rooms.h`; 27 door pairs; chest mapping in §6; 4 shards; 4 shard effects; mirror-palace art | This reference doc + REMake audit: room graph, key economy, chests, gates, softlocks |
| 5 | Chapter 3 opening narration **must not change** | — | `game.h::startChapterNarration()` case 2, 12 `narration.queue` lines | Baseline snapshot + sha256 (`/tmp/ch3_audit/narration_case2_baseline.txt`, see REMake §audit); **also unchanged in the v1.3.2 1A/1B redesign** (still says "wreck of her trainer"; 1A scene no longer shows a wreck — D36) |

---

## 5. Lock & key matrix (remake: `pairId` = lock bit = door pair)

Convention (`ch3_types.h`, `ch3_rooms.h`): each door pair has a unique `pairId` 1..27; the same bit is the shared lock bit in `openLocks`. `doorPassable()` checks: 2F south door always blocked; 1J pair 16 blocked during ambush; `DL_OPEN` passable; `DL_ONE_WAY` blocked from its side; otherwise requires `openLocks & (1<<pairId)`.

| pair | Door pair (room A ↔ room B) | Lock on A / B | Original gate | Opened by (remake) | Consumes |
|---|---|---|---|---|---|
| 1 | 1A N ↔ 1B S | SEALED / SEALED | 1A middle pot switch | **v1.3.2**: 1A great-mirror cinematic done (Shift at 400,380) → `MIRROR_EV_DONE` → bit 1, `rooms[1A].cleared=true`, autosave (old: 1A pot #1 at 400,330) | — |
| 2 | 1B N ↔ 1C S | SEALED / SEALED | 1B darker bridge slab opens S+N | **v1.3.2**: 1B both crystal-20s full + heart crystal-8 awakened → crystal-8→north-door conduit (72f) → `CRYSTAL_EV_DOOR_LIT` → bit 2 (old: bridge tile at 400,320) | — |
| 3 | 1C N ↔ 1D S | OPEN / OPEN | always open | — | — |
| 4 | 1C W ↔ 1N E | OPEN / OPEN | always open (upper walkway) | — | — |
| 5 | 1C E ↔ 1L W | **SMALL KEY** / **SMALL KEY** | 1L west door = Small Key | `tryDoors`: touch with `smallKeys>0` → bit 5 | **1 Small Key** |
| 6 | 1D N ↔ 1O S | OPEN / OPEN | always open | — | — |
| 7 | 1D W 205 ↔ 1H E 205 | SEALED / SEALED | 1D west switch (between pots) | 1D west pot #1 (170,315) → bits 7 **and 8** | — |
| 8 | 1D W 405 ↔ 1H E 405 | SEALED / OPEN | same west switch (1D side); 1H lower→1D lower always passable | same (bits 7+8); 1H side open | — |
| 9 | 1D E 205 ↔ 1E W 205 | SEALED / SEALED | 1D east switch | 1D east pot #3 (630,315) → bits 9 **and 10** | — |
| 10 | 1D E 405 ↔ 1E W 405 | SEALED / OPEN | same east switch (1D side); 1E side always passable | same (bits 9+10); 1E side open | — |
| 11 | 1E E 205 ↔ 1F W | OPEN / OPEN | always open (1E top-right door) | — | — |
| 12 | 1E E 405 ↔ 1G W | OPEN / OPEN | always open (1E bottom-right door) | — | — |
| 13 | 1E S ↔ 1L N | OPEN / OPEN | entry to 1L (original: door slams behind you) | — | — |
| 14 | 1F S ↔ 1G N | SEALED / SEALED | 1F center pot switch | 1F pot #2 (400,345) → bit 14 | — |
| 15 | 1H W 300 ↔ 1K E 300 | **ONE-WAY** (1H) / OPEN (1K) | 1K exit → 1H; 1H "only option is lower door on the left" | 1K→1H always; 1H→1K denied ("ONE-WAY MIRROR") | — |
| 16 | 1H W 430 ↔ 1J E 430 | OPEN / OPEN (+ambush seal in 1J) | 1H lower-left → 1J; 1J doors slam | 1J ambush active blocks pair 16 in 1J | — |
| 17 | 1H S ↔ 1N N | **BIG KEY** / **BIG KEY** | 1N north Big Key door → 1H | `tryDoors`: touch with `bigKey` → bit 17 | — (Big Key kept) |
| 18 | 1J N ↔ 1K S | SEALED / SEALED | 1J ambush cleared → doors open | `onEnemyKilled` clears 1J → bit 18 | — |
| 19 | — (reserved) | — | — | unused | — |
| 20 | 1L E ↔ 1M W | SEALED / SEALED | 1L floor tile near east door | 1L plate (618,300) → bit 20 | — |
| 21 | 1O E ↔ 1P W | OPEN / OPEN | 1O NE door → 1P | — | — |
| 22 | 1O W ↔ 2A E | **SMALL KEY** / **SMALL KEY** | 1O NW locked door → 2F stairs | `tryDoors`: touch with `smallKeys>0` → bit 22 | **1 Small Key** |
| 23 | 2A W ↔ 2B E | SEALED / SEALED | 2A SW pot switch | 2A pot #2 (430,440) → bit 23 | — |
| 24 | 2B W ↔ 2C E | SEALED / SEALED | 2B lowest (southern) tile | 2B plate 0 (400,430) → bit 24 (only when no enemy within 30 px) | — |
| 25 | 2C W ↔ 2D E | SEALED / SEALED | 2C correct tile (NW per S4/S5; map ambiguous) | 2C plate 0 (178,170) → bit 25 | — |
| 26 | 2D N ↔ 2E S | SEALED / SEALED | 2D clear room | `onEnemyKilled` 2D cleared → bit 26 | — |
| 27 | 2E N ↔ 2F S | SEALED / SEALED | 2E clear room → 2F; 2F sealed after entry | `onEnemyKilled` 2E cleared → bit 27; 2F side always blocked | — |

Additional non-door gates/triggers:

| Gate/trigger | Room | Behavior | Evidence |
|---|---|---|---|
| Big Chest | 1D | requires `bigKey`; if `ambushStarted && !cleared` → `DEFEAT THE SKULLS`; no Big Key → `BIG KEY REQUIRED - PRISM CANNON` (no `[E]`/OPEN; rose lock icon; cue badge drops the E keycap); otherwise `[E] OPEN THE BIG CHEST - PRISM CANNON` (+ `[E]` badge); opening sets `hasCannon` | `chestInteractionState()` |
| Skull ambush | 1D | triggers on `bigKey && !ambushStarted && !cleared && dist(chest) < 112`; 4 `EN_SKULL` group 2; `cleared` when all group 2 gone | `updateExplore`, `triggerSkulls1D`, `onEnemyKilled` |
| 1K→1H | 1H/1K | one-way; 1H side shows "ONE-WAY MIRROR" | `doorPassable`, `doorArtState` |
| 1J ambush | 1J | on first entry: seed 4 Stalfos with delays; seals E door (pair 16) until cleared; N door pair 18 opens on clear | `triggerAmbush1J`, `ambushSealsDoor` |
| 1N Big Key | 1N | chest only interactable when `cleared && chestDropped`; `chestDropped` set by stepping plate (400,370) after clear; chest falls with shake | `chestInteractionState`, `updateExplore` |
| 2F seal | 2F | south door always blocked ("THE MIRROR HOLDS THE DOOR"); entering 2F starts boss | `doorPassable`, `updateExplore` |
| 1J/1D respawn | — | die in 1J → ambush resets; die in 1D during skulls → ambush resets | `respawnAtCheckpoint` |

---

## 6. Chest & item mapping (original → remake)

| Original item | Original location | Remake item | Remake location (ch3_rooms.h) | Notes |
|---|---|---|---|---|
| 100 rupees | 1C east-side chest | **Energy Trigger Shard 0** (`CHEST_SHARD`, shardIndex 0) | 1C (682,354) | prompt `[E] OPEN CHEST - ENERGY SHARD`; 2 pots beside chest in original; remake has shard pulse/heal/autosave |
| Map | 1G chest | **Palace Map + Shard 1** (`CHEST_MAP`, shardIndex 1; dual reward) | 1G (560,168) | **restored in v1.3.1 D35**: grants the Map item (TAB overlay) **and** Shard 1 — the 4-shard economy is unchanged; prompt `[E] OPEN CHEST - PALACE MAP + SHARD`; map scroll emblem |
| Compass | 1K chest | **Compass + Shard 2** (`CHEST_COMPASS`, shardIndex 2; dual reward) | 1K (400,164) | **restored in v1.3.1 D35**: grants the Compass item (objective HUD/wayfinder/map layer) **and** Shard 2; prompt `[E] OPEN CHEST - COMPASS + SHARD`; compass-rose emblem |
| 18 blue rupees (90 rupees) | 1P (18 pickups) | **Shard 3** (`floorShard`, PICK_SHARD) | 1P (400,326) | 18 blue motes are decorative |
| Big Key | 1N dropped chest | **Big Key** (`CHEST_BIGKEY`) | 1N (400,300), only after clear + tile | opens pair 17 + 1D Big Chest |
| Bow | 1D Big Chest | **Prism Cannon** (`CHEST_CANNON`) | 1D (400,300) | requires Big Key; skull ambush; sets `hasCannon` |
| Small Key #1 | 1M east-wall top urn | **Small Key** (pot drop=2) | 1M urn index 3 (580,220) | opens pair 5 (or pair 22 if carried) |
| Small Key #2 | 1O key-bearing Eyegore | **Small Key** (`keyBearer=1`) | 1O Eyegore (400,170) | opens pair 22 (or pair 5 if carried) |
| Arrows / hearts from pots (1D, 1F, 1J, 2E, 1C) | various | hearts (`PICK_HEART`) from selected pots; no arrows/rupees in remake | e.g. 1D pots 170,370/630,370; 1M/1N/2E pots | not part of key economy |
| Heart Container + Pendant of Courage | 2F Armos Knights | — (replaced by cutscene reward / closing narration) | — | required boss replacement |

**Shard effects** (`collectShard`): +2 HP (clamped), 24 invuln frames, clears enemy bullets, stuns non-Bubble enemies 90 frames, white flash, shake, shard-pulse VFX, autosave request; pickup float `+2 HP - PURGE BOLTS - STUN`. 4/4 shows "RESONANCE 4 / 4". Shards are **not** required to open 2F (progression is via Small Keys + Big Key, as in the original); they are an optional collectible/energy reward. **Map/Compass dual reward (D35)**: 1G/1K chests now give both the original item and its shard, so the 4-shard total (1C/1G/1K/1P → Shards 0/1/2/3) and the energy/health reward curve stay exactly as before while restoring the original items. See `docs/CH3_MAP_COMPASS.md`.

---

## 7. Enemy & mechanic translation

| Original | Remake entity | Behavior / translation | Status |
|---|---|---|---|
| Popo ("blue/orange tentacle monsters") | `EN_POPO` "MIRROR POPO" | 3 HP; hops toward player, contact damage; basic-bullet killable; cannon killable | OK |
| Stalfos (blue skeleton) | `EN_STALFOS` "MIRROR STALFOS" | 4 HP; keeps distance / strafes, fires bolts; basic-bullet killable | OK (remake adds ranged bolts) |
| Eyegore (green sleeping one-eyed statue) | `EN_EYEGORE` "MIRROR EYEGORE"; key version "GILDED EYEGORE" | 6 HP; sleeps until player within 108 px, wakes 38 frames, then chases; frontal/any bullet works; key-bearing one drops Small Key | OK |
| Red Eyegore (crimson; only arrows to the eye) | `EN_RED_EYEGORE` "CRIMSON EYEGORE" | 8 HP; basic bullets bounce ("IMMUNE"); only Prism Cannon kills (lock+fire 1-shot; splash 2 dmg also hurts it); wakes at 120 px; fires 3-bolt spread | OK (cannon-only matches "bow only" spirit) |
| Bubble / Anti-Fairy | `EN_BUBBLE` "虚镜灵 / mirror wisp" | Non-targetable, non-killable, bullets pass through, contact damage 1; in 1N circles the center tile and scatters when other enemies die; in 1L also scatters with the room clear; 1F/1P/2A roam | DELIBERATE (no Magic Powder; no heart/magic drain) |
| Stalfos skulls (1D ambush) | `EN_SKULL` group 2 | 2 HP; fly at player; spawn when approaching Big Chest with Big Key; all gone → "THE SKULLS FALL SILENT" and chest usable | OK (original: fend off until they leave; remake makes them killable) |
| Rolling iron balls + giant ball | `Ch3BallTrack` / `Ch3Hazard` | Deterministic position from roomTimer; small orbs r=13, giant r=29; contact damage + knockback; 1C/2C | DELIBERATE (orientation, §9 D8) |
| Armos statues (decor) | `PROP_STATUE_EYEGORE` in 1C; `PROP_STATUE` in 1A *(removed in v1.3.2 1A redesign — 1A is now an empty mirror hall)* | Decorative, no damage | OK (1A: DELIBERATE, D36) |
| Armos Knights (boss) | **Mirror Bryssa** (`Ch3BossState`) | Replaced; 120 HP; 5 prism hits; phases/clones/laser; cutscene | REQUIRED |
| Pot lift / throw | `breakPot`: bullet or prism splash breaks pot; drops heart/key; reveals hidden switch plate; in 1J pots exist as scenery/hearts, not throwable projectiles | — | DELIBERATE (no throw mechanic) |
| Floor switch / trigger tile | `Ch3PlateDef` (`PL_UNDER_POT`, `PL_BRIDGE`, `PL_FLOOR`, `PL_MIRROR_GLYPH`; trap plates fire darts) | 2B/2C: plate blocked while an enemy stands within 30 px; 1D special-cased to open both side doors | OK |
| Bridge darker slab | **v1.3.2**: removed from 1B; the 1B gate is the crystal puzzle (`Ch3CrystalPuzzle`) — two 水晶20 (20 Space hits each) charge 水晶8; heart awakens → splits to let the player pass → lights pair 2 (D36) | opens pair 2; 1B `cleared` = heart full | DELIBERATE (user-requested redesign) |
| 1A pot switch → north door | **v1.3.2**: replaced by the 1A great mirror (`Ch3Mirror` `MIRROR_MODE_EVENT`, Shift at 400,380 r96; 582f cinematic; no shatter — radial cracks only) → energy conduit → pair 1 (D36) | opens pair 1; 1A `cleared` = mirror done | DELIBERATE (user-requested redesign) |
| Door shutters / slam | `DL_SEALED` + `ambushSealsDoor`; 1J seals; 1L entry kept passable | 2C/2B/2D/2E clear-tile/clear-room gates | DELIBERATE (1L) |
| Dark room | `dark=1` (1L, 1M, 1O; 1O lit by braziers) | 1L 82, 1M 82 (new), 1O 86→14; brightness via `Ch3View.darkLevel` | OK |
| Torches (Lamp) | 1O braziers; shoot / prism splash to light | 4 braziers; near prompt `[SPACE] SHOOT THE BRAZIER` (+ `[SPACE]` badge); otherwise `[SPACE] LIGHT THE BRAZIERS - N / 4`; key bearer: gold key glyph + `KEY BEARER` label + `THE GILDED EYEGORE HOLDS A KEY`; at 4/4 "THE DARK RECEDES" | DELIBERATE |
| Sahasrahla telepathy tile | 1H `PROP_TELEPATHY`; stepping triggers "Martha (echo)" dialogue | 3 lines; once only (`telepathyUsed`) | OK |
| Pushable blocks (1H) | Omitted; stairs + columns instead | — | DELIBERATE |
| Big Chest | 1D `CHEST_CANNON`, `big=1`; Big Key gate + skull ambush | — | OK |
| Warp out / Pendant | Replaced by Mirror Bryssa cutscene → closing narration → Mission Complete | — | REQUIRED |

---

## 8. Progression, key economy and softlock analysis

### 8.1 Remake route (intended, mirrors original)

`1A` (**great mirror, Shift → pair 1**) → `1B` (**crystal-20 ×2 → heart crystal-8 → pair 2**) → `1C` (optional Shard 0) → `1D` (upper; east switch → pairs 9+10) → `1E` upper → `1F` (center pot → pair 14) → `1G` (**Map + Shard 1**, D35) → `1E` → `1D` (west switch → pairs 7+8) → `1H` upper → `1J` (ambush; clear → pair 18) → `1K` (**Compass + Shard 2**, D35) → `1H` lower (telepathy) → `1D` lower → `1E` lower (→ 1L) → `1L` (tile → pair 20) → `1M` (Small Key #1) → `1L` (unlock pair 5) → `1C` walkway → `1N` (clear + tile → Big Key) → `1H` lower (Big Key door pair 17) → `1D` lower (Big Key + skulls → Prism Cannon) → `1O` (key Eyegore → Small Key #2; optional `1P` Shard 3) → `2A` (unlock pair 22; SW pot → pair 23) → `2B` (lure south Eyegore, step S tile → pair 24) → `2C` (correct NW tile → pair 25) → `2D` (clear → pair 26) → `2E` (clear → pair 27) → `2F` (Mirror Bryssa → cutscene → finished).

Deviations from the original order in the remake: 1L/1M can be reached as soon as the player gets to 1E lower (i.e. after 1D lower → 1E lower, which needs the 1D east switch and getting to 1D lower). In practice the player can also visit 1L before 1K if they reach 1E lower first; the key economy is order-independent (see §8.3). The remake does not require the player to clear 1K before 1L/1M; this is harmless.

### 8.2 All 21 rooms reachable? (graph check)

- 1F entry: 1A. From 1A: 1B → 1C → 1D. 1D side doors need its own switches (reachable on the 1D map: pots at (170,255),(170,315),(630,255),(630,315),(170,370),(630,370) — all inside PLAY area and not blocked by solids; (170,315) and (630,315) reachable). 1D → 1E and 1H upper; 1E → 1F/1G/1L; 1G → 1F/1E; 1H → 1J (pair 16); 1J → 1K on clear; 1K → 1H (pair 15, one-way) → 1D lower; 1H lower → 1N (Big Key door) and 1D lower; 1N ← 1C (pair 4, open); 1N → 1H; 1O ← 1D (pair 6 open); 1O → 1P, 1O → 2A (Small Key); 2A → 2B; 2B → 2C; 2C → 2D; 2D → 2E; 2E → 2F. So all 21 rooms are reachable. ✅
- 1P is optional and reachable from 1O. ✅
- 2F only via 2E after clearing 2E. ✅

### 8.3 Key-economy proof (no key-order softlock)

Available keys **without spending any key**:
- **Small Key #1** in 1M: reachable via 1D → 1E → 1L (pair 13 open) → 1L plate (618,300) → pair 20 → 1M. No key needed. Also 1M → 1L return is always open once pair 20 set.
- **Small Key #2** on 1O key Eyegore: 1O reachable via 1D N door (pair 6 open); killing the key Eyegore (cannon or basic bullets) drops it. No key needed.
- **Big Key** in 1N: 1N reachable via 1C W door (pair 4 open); 1N's enemies can be killed (2 Popos + 2 Stalfos + 1 Eyegore all basic-killable; Bubbles don't block); stepping the tile after clear drops the chest. No key needed. (The 1N door pair 17 is only needed to leave 1N northward; 1N also has E pair 4 back to 1C.)
- Both Small Key doors (pair 5 and pair 22) accept **either** Small Key; there are exactly 2 keys and 2 doors. Therefore any order works and no key can be wasted on a non-door.
- **Big Key** is not consumed (opens pair 17 and the 1D Big Chest).
- **Prism Cannon** is required for red Eyegores (2D, 2E) and the boss (2F). Prism Cannon comes from 1D's Big Chest, which requires the Big Key (1N). 1N is reachable without the Big Key (from 1C). So cannon acquisition never depends on cannon-gated content. ✅
- One-way seam 1H→1K blocked: 1K → 1H is always legal (1K E pair 15 open). Entering 1H the first time requires 1D's west switch (pairs 7/8) → bits 7/8 set. 1K is only reachable from 1J, and 1J only from 1H; so the player always has bits 7/8 when in 1H/1K. ✅ No trap.
- **1H lower → 1D lower / 1E lower → 1D lower**: 1H E 405 (pair 8) and 1E W 405 (pair 10) are `DL_OPEN` on the 1H/1E side while 1D's side of those pairs stays sealed until the 1D west/east switch; 1D's west switch opens 7+8 and east switch opens 9+10. So returning from 1H lower to 1D lower (the telepathy route) or from 1E lower to 1D lower is always possible, and 1D's side doors still require their own switch. ✅
- 2F sealed after entry: only PH_BOSS/cutscene/finish; no way back needed. ✅
- Death respawn: resets to room entry/start, heals to full, respawns room enemies; 1J ambush resets; 1D skull ambush resets. No state is lost except in-progress room kills. ✅
- 1L entry kept passable: no softlock risk.
- 1N: if the player dies after clearing but before opening the chest, `cleared` persists; Bubbles stay gone; chestDropped/chest persists (if dropped) and can be opened. If the player leaves 1N after dropping the chest without opening it, `chestDropped` persists and the chest remains interactable. ✅ (verify in implementation; see REMake §audit)
- 1D: if the player leaves during the skull ambush, on re-entry `spawnRoomObjects` respawns the skulls (group 2) while `ambushStarted` is true; no lock-out. ✅

**Automated (2026-12-26)**: `tests/ch3_lock_graph.cpp` — **1,295 checks / 0 failed** (static 734 + geometry 550 + state 11; exit 0; 39,600 reachable states / 91 goal states / 0 dead ends / shortest goal 25; 9/9 mutation self-tests; WARN: 2D reachable without the Prism Cannon in 299 states — reversible, pair 25 already open, not a softlock). The test reads `ch3::roomDefs()` + `doorPassable()` + mirror/crystal constants (no hard-coded door table) and models the key economy, 1A/1B locks, 1H↔1K one-way seam, 1D skulls, 1J ambush and 2F seal; it complements (does not replace) the real-input `tests/ch3_smoke.cpp` route 1A→FINISHED. Static §8.2/§8.3 claims above are the spec.

### 8.4 Non-blocking issues to watch

- **Auto-chain across rooms**: `enterRoom` calls `clearLock()`, which clears `lockChainPending` and `suppressLock` — good (no stale chain carried into the next room).
- **Boss defeat link**: if the killing prism shot sets `lockChainPending` while the boss transitions to PH_DYING, verify `updateDying` does not call `updateLock` and that the pending chain doesn't fire into the cutscene (see REMake §audit).
- **Dialogue freeze**: during any dialogue, `update()` returns early after resetting `lockHeldPrev=false`; if the player is holding Shift when a dialogue ends, the lock re-acquires on the next frame (fine). If the player is mid-charge when a dialogue starts (e.g. shard pickup? no, shard pickup isn't dialogue; 1D cannon pickup is a dialogue), the charge is paused (lockTimer not advanced while dialogue active) — verify desired.

---

## 9. Known deviations, uncertainties, and source conflicts

Status values: **FIXED** = lead patched on 2026-12-15 after audit; **DELIBERATE** = agreed translation/simplification; **UNCERTAIN** = source ambiguity; **OPEN** = not yet confirmed.

| ID | Item | Original (evidence) | Remake | Status / disposition |
|---|---|---|---|---|
| D1 | 1D side switches/pots | W/E switches between pots; 8 pots (S1, S4, S2) | 6 pots, 2 hidden switches; west plate opens pairs 7+8, east plate opens 9+10 | **FIXED**; 8→6 pots + "upper+lower gated together" is DELIBERATE |
| D2 | 1A three north exits *(superseded by D36 in v1.3.2: 1A is now an empty hall + central mirror; NW/NE ledges, pots and switch are removed)* | NW/NE open → dead-end chasm ledges in 1B; center switch door (S4, S9, S2) | Only center door walkable; two `PROP_LEDGE_GAP` arches at (198,100)/(602,100) as dead-end ledges | **DELIBERATE** (scenic ledges; no extra rooms) |
| D3 | 1H↔1K door | Physically two-way in original; forced flow "only option is lower door on the left" + 1K exit east → 1H lower (S1, S4) | 1H side `DL_ONE_WAY`; 1K side open | **DELIBERATE** (encodes forced flow) |
| D4 | 1L entry shutter | Entry door slams behind you (S1) | N pair 13 kept open/passable | **DELIBERATE** (avoids accidental exits; harmless) |
| D5 | 1H pushable blocks | 2 pushable blocks + stairs in lower part; push the right block (S1, S4) | stairs prop + columns; no block pushing | **DELIBERATE** (lead decision) |
| D6 | 1O exits | Both on north wall: NW locked → 2F stairs; NE → 1P (S4, S5, S2) | W 300 → 2A (Small Key pair 22); E 300 → 1P | **DELIBERATE** (top-down E/W translation) |
| D7 | 2A arrival | Top-center stairs from 1O (S3 map) | E door pair 22 + stairs prop at (660,150) | **DELIBERATE** |
| D8 | 1C ball lanes | Balls roll down the hall N→S; player races up the sides (S1, S4) | Horizontal lanes at y=238/400; giant at y=400; central safe platform | **DELIBERATE** (intent preserved; could be revisited) |
| D9 | 1F pots | 5 pots, center pot switch (S2, S4, S7; modern S1 says 4) | 5 pots, center urn (400,345) switch, S door centered 400 | **FIXED** |
| D10 | 1M key urn / dark | East-wall top urn; dark room (S4, S6) | urn index 3 (580,220); `dark=1` | **FIXED** |
| D11 | 2A switch pot | SW pot (S4) | pot index 2 (430,440) SW | **FIXED** |
| D12 | 2B Eyegore count | 3 Eyegores on 3 of 4 trigger tiles + 1 empty back tile (S1, S4, S3) | 3 Eyegores on S/W/E plates; N plate empty | **FIXED** (was 4) |
| D13 | 2C correct tile | Walkthroughs: NW / upper-left (S4, S5); map arcs at NE/SW/SE (S3) | NW glyph plate (178,170) correct; SE + N-center traps | **FIXED** to walkthrough; **UNCERTAIN** (map conflict documented) |
| D14 | 1J pots | 4 corner pots + 4 bone piles (S2); pots throwable (S1) | 4 pots added; not throwable (bullets/cannon only) | **FIXED** (pots); throw mechanic omitted (DELIBERATE) |
| D15 | 2E pots | 6 pots (S3 map; S6) | 6 pots | **FIXED** (was 4) |
| D16 | 1M dark | "Another dark room" (S4, S6); modern S1 does not mention dark | `dark=1` | **FIXED** |
| D17 | 1N chest placement/gate | Chest on north dais; guarded center tile/switch drops it (S2, S1, S4, S6) | Chest drops on the guarded center tile (400,300); tile (400,370) after clear | **FIXED** (tile gate); single-spot placement DELIBERATE |
| D18 | 1C 100-rupee chest → Shard | 100 rupees | Shard 0 | **DELIBERATE** (agreed mapping) |
| D19 | 1G Map / 1K Compass → Shards | Map / Compass | Shards 1 / 2 | **DELIBERATE** (agreed mapping) |
| D20 | 1P 18 blue rupees → Shard | 18 blue rupees | Shard 3 + 18 decorative motes | **DELIBERATE** (agreed mapping) |
| D21 | 2F boss + reward | Armos Knights; Heart Container + Pendant; warp out | Mirror Bryssa; cutscene; closing narration; Mission Complete | **DELIBERATE** (required) |
| D22 | Bubbles | Anti-Fairies drain hearts+magic; Magic Powder turns them into fairies; 1N Bubbles scatter | Non-killable, non-targetable, contact damage; scatter on room clear (1N, also 1L); no Magic Powder | **DELIBERATE** |
| D23 | 1D two-level abstraction | Upper balcony + lower floor, physical elevations/stairs/ledges | Single-screen: upper doors at y=205, lower doors at y=405; player enters at y=508 and walks into the hall | **DELIBERATE** (top-down single-screen constraint) |
| D24 | 2B empty back tile / 4th Eyegore | 4 tiles: 3 occupied + 1 empty in back (S1); map shows 2 brown pots too | N tile empty; 2B also has no pots; 4 corner solids + 2 statues | minor visual difference; acceptable |
| D25 | 1J/1M/2D Stalfos counts | 1J 4 (S1/S4/map); 1M 3 (S1/S6); 2D 2 (S1/S6) | 4 / 3 / 2 | OK (ludo's "3 Stalfos" in 1J is an outlier; 4 used) |
| D26 | Remake room names | Original rooms have only codes 1A–1P, 2A–2F | English Mirror-Palace names (THE THRESHOLD, etc.) | **DELIBERATE** (art/story flavor) |
| D27 | Values (HP/damage/timers) | ALttP hearts/sword/arrow model | Remake: 6 HP, 1 dmg bullets, 120-frame lock, 120 HP boss, 24 dmg prism | **DELIBERATE** (action-game translation) |
| D28 | 1C/2C safe spots | 1C side alcoves/wall gaps; 2C "safe spot in the middle" | 1C central platform between tracks; 2C central pillar/altar between tracks | close translation; see D8 |
| D29 | 1A pots/hearts | 3 pots; no drops | *Historical (v1.3.0/1.3.1)*: 3 pots, switch hidden; heart drops deterministic `idx%3==0` on some pots. **v1.3.2 (D36): 1A has no pots** — see D36 | historical / superseded |
| D30 | 1B south door | Opened by the bridge tile along with the north door | *Historical (v1.3.0/1.3.1)*: pair 1 (1A switch) handles the south side; pair 2 handles the north side. **v1.3.2 (D36): no bridge tile / no Popos in 1B** — pair 1 = 1A mirror, pair 2 = 1B crystal-8 conduit; S door of 1B stays open once pair 1 is lit | equivalent / superseded |
| D31 | Ch3 closing narration vs Ch4 opening | Original: Pendant of Courage + warp out. Rough Ch3 used a 4-page closing narration ("Bryssa was pulled out of the maze. The signal had led them home.") which contradicted Ch4's "The comms array came home. / Bryssa did not." | Lead rewrote `game.h::startCh3Epilogue()` to **5 pages**: "The glass palace came apart / in a storm of mirrors." · "At the center of the white line, / a hand reached through." · "Martha's voice: / \"I've got you. Hold on.\"" · "Bryssa reached for the hand. / The mirror closed around her." · "The signal had led Martha to her. / It was not enough." | **FIXED / DELIBERATE** (2026-12-15, lead): keeps the in-module cutscene (Martha's hand + "Take my hand!") while preserving Ch4's "Bryssa did not [come home]" — Ch3 = inside view (mirror closes before she is pulled through), Ch4 = outside rescue (story 3-15/4-15). Resolves the pre-existing Ch3/Ch4 contradiction noted in `CH3_OPENING_NARRATION_DRAFT.md` §4. |
| D32 | Ch3 opening narration | — | Unchanged: `game.h::startChapterNarration()` case 2, 12 `narration.queue` lines; verified byte-identical to the pre-remake baseline (normalized sha256 `d5e23242cd14c64d1c831d4cc8f0ee57000a2c7565138fa39c1fccb27b4d5d69`) | **VERIFIED** (requirement #5) |
| D33 | 2B/2C puzzle tells | Original requires experimenting with tiles/Eyegores; no explicit highlight or hint text | 10:10: all candidate glyph plates rendered with the same neutral look (correct/trap not pre-highlighted); correct tile reveals itself only when struck; room hints softened ("One of them opens the way." / "One glyph is true."); sealed doors report "THE TRUE TILE/GLYPH OPENS THE WAY"; 2C's NW plate carries a left-arrow glyph pointing toward the west exit. **Art round**: candidate tiles share one neutral construction (silver rim / violet arrow, shared breathing phase; arrows point outward N↑ S↓ W← E→); guard Eyegores spectral; 8/0 deco watch-fans subordinate; near cue `[STEP] TEST PLATE` is proximity-only and identical on all candidates; pressing reveals correct (gold/cyan) vs trap (crimson + cracks); fallback hint suppressed once the lock opens | **DELIBERATE** (readability + closer to original trial-and-error; raised by verifier, adopted by lead) |
| D34 | Interaction affordance language & idle tells (art round) | Original has no explicit prompts; hidden switches/key urns are discovered by trial-and-error; items are self-explanatory in a manual | **v1.3.1 art round** (user feedback: players did not know what is interactive / what items do): in-world `[E]`/`[SPACE]`/`[STEP]` keycap badges + nearest-only label pills; amber/gold reserved for interactive/ready/collectible; **hidden-switch urns (1A/1D/1F/2A) carry a subtle gold base-rune idle tell**; **1M key urn carries a keyhole glint** (`SHOOT URN - KEY WITHIN` within 64 px); **1O key bearer** = floating gold key + `KEY BEARER` pill + halo/shaft; 2B/2C remain strictly neutral (D33); 1O prompt shows a live `N / 4` counter; item-purpose prompts (`[E] OPEN CHEST - ENERGY SHARD`, `... - PRISM CANNON`, `SHOOT THE URN - A SWITCH LIES BELOW`, `ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN`, etc.) | **DELIBERATE** (UX readability; eases "which urn" search while 2B/2C stay neutral; approved in art round) |
| D35 | Restore Map (1G) & Compass (1K) as functional items | Original: Map in 1G, Compass in 1K; remake (10:10 design) had turned both into plain Energy Trigger Shards to preserve a rebuild-only 4-shard system | **v1.3.1 Map/Compass round**: 1G chest = **Palace Map + Shard 1** (`CHEST_MAP`), 1K chest = **Compass + Shard 2** (`CHEST_COMPASS`) — dual reward keeps Shards 0–3 (1C/1G/1K/1P) intact; Map = TAB/M 21-room overlay (visited/current/doors/locks), Compass = objective priority HUD chips + room-level wayfinder + map path/target/rose + ping; save **v9**; prompts `[E] OPEN CHEST - PALACE MAP + SHARD` / `[E] OPEN CHEST - COMPASS + SHARD` (dual reward explicit); 1D no-Big-Key prompt `BIG KEY REQUIRED - PRISM CANNON`; mechanics in `docs/CH3_MAP_COMPASS.md` | **FIXED** (user requirement, lead decision; dual reward deliberate, not a loss of shard economy) |
| D36 | 1A / 1B redesign (v1.3.2) | Original 1A: pots + middle switch → door, wreck/ledges scenery; original 1B: 3 Popos + darker slab → N/S doors. v1.3.1 remake followed those: 1A 3 pots/switch + wreck + ledge arches; 1B 3 Popos + bridge tile. User asked (2026-12-17, `docs/镜宫修改意见.txt`) for 1A = empty hall + central great mirror with a Shift-triggered cinematic and an energy conduit to the north door; 1B = no enemies, functional wall mirrors, restored-v1.3.1 void abyss (optimized sawtooth), two 水晶20 → 水晶8 charge/split puzzle. | **v1.3.2 redesign** (authoritative spec `docs/CH3_1A_1B_REDESIGN.md`): 1A `Ch3Mirror` / `Ch3MirrorSystem` (582f: 30f approach, 300f darken, 40f eyes, 44f punch w/ radial cracks, no shatter, 84f shadow, 84f conduit; interact 400,380 r96; view 400,430; solid 262..538×146..330); 1B `Ch3CrystalPuzzle` (水晶20 at 140/660,460: 20 hits, hit R25/solid R20; 水晶8 at 400,320 **hit R30**/solid R26; photons 14f; 42f grace + 24f drain; 50%/100%; slow 8-seg Bezier / fast 96f inside R1=150 / split 8 pyramids 22f inside R2=88 / recombine 26f; 72f door conduit; 15 new SFX); save **v10** (`SAVE_GAME_VERSION 10302`); pair 1/2 remain `DL_SEALED` + `openLocks` bits (graph/target priority unchanged); opening 12-page narration unchanged (still says "wreck"; 1A `drawIntro` visuals reworked to mirror-lit empty hall). Deviations from the original: 1A original pot/switch + 3-exit/ledge layout and 1B original Popos + bridge slab are replaced (deliberate, user-requested). Other 19 rooms unchanged from v1.3.1. **Art/QA (final)**: art frozen 2026-12-17 16:27 (`ch3_scenes_1a1b.h` 2,602 lines / 134,977 bytes / sha256 `a6ec11fb…6d171`) + 2026-12-26 1A cue fix (r96; 134,942 bytes / `79d5d465…ddd0a9`); verifier audit PASS (`CH3_ART_UPGRADE.md` §11.6); `tests/ch3_smoke.cpp` T13 **102** / T14 **219** → **6076/0**, 13,553 frames / 17 AUTO; QA **235 shots / 513 checks / 0 failed** (2026-12-26 re-run: 222/235 identical + 13 2F cut_* ≤1 LSB); `ch3_lock_graph` **1,295/0**; perf 1A 6.62–7.64 ms / 1B 8.66–10.42 ms / `2F_cutscene_500` 10.95–11.92 ms PASS (`-O1` ×3); see REMake §11.7. | **DELIBERATE** (user requirement) |

### 9.1 Items still to confirm in implementation audit (tracked in REMake doc)

- 1N chest art visibility before `chestDropped` (tile-gated) — art must hide it until dropped; runtime already gates interaction.
- 1A/1B **v1.3.2 redesign — art frozen 16:27 (2,602 lines, sha256 `a6ec11fb…6d171`; braided cables + restored v1.3.1 void); verifier audit PASS; final QA 235 shots / 513 checks, perf 1A 7.68–8.03 / 1B 9.83–11.26, smoke 6036/0, selftest 71/0, mknodes 35/35, DOCX rebuilt**: 1A great-mirror visuals (mirror/reflection/cracks/braided conduit/no-wreck hall/`drawIntro`), 1B restored-v1.3.1 void abyss (stars/mist/floating shards/raised rim/optimized broken-glass sawtooth) + wall-mirror reflections + crystal-20/8 polyhedra + braided cables/photons + split pyramids, cue/prompt contrast (incl. `THE SPAN IS WAKING`, `THE WAY BACK IS DARK`, N-door floats below player, `THE SPAN IS LIT` y=172), and fresh QA captures/assertions/perf — tracked in `docs/CH3_1A_1B_REDESIGN.md`, `CH3_ART_UPGRADE.md` §11.6, and REMake §11.7.
- 1D: verify both side doors painted as "POT SWITCH" sealed until their switch; verify 1D lower doors open with the same side switch. (1B bridge slab item superseded by v1.3.2: verify never-shatter mirror + crystal-8 split/recombine both directions + partial drain + FULL persistence; see REMake §11.7.)
- 2C: verify trap darts + correct plate reachable; verify NW correct plate is not under a solid.
- 2B: verify the south plate is steppable after luring the Eyegore off; verify N plate trap is reachable.
- 1L/1M: verify dark level and key urn visible/east-wall placement.
- Boss/cutscene/closing narration continuity (new cutscene vs existing `startCh3Epilogue`).
- Opening narration case 2 byte-identical to baseline.

---

## 10. Audit trail & reproducibility

### 10.1 Baseline snapshots

| Artifact | Value | Where |
|---|---|---|
| Opening narration `case 2` (12 lines, `game.h:5950–5965` pre-remake) | sha256 `5f74003e96bb4f5af1a83703a510eb7b5bed1601f67cb0132e27795107e7ea86` | `/tmp/ch3_audit/narration_case2_baseline.txt` |
| StrategyWiki wikitext (2026-12-15) | `ep_wikitext.txt` (18,857 chars) | `/tmp/ep_wikitext.txt` (transient; regenerate via API URL in §1.1) |
| F1/F2 maps | `LoZLttP_Eastern_Palace_F1.png` 768×976; `LoZLttP_Eastern_Palace_F2.png` 512×359 | transient `/tmp/ep_f1.png`, `/tmp/ep_f2.png` |

### 10.2 Re-verify commands

```bash
# Reference data
curl -sS "https://strategywiki.org/w/api.php?action=parse&page=The_Legend_of_Zelda:_A_Link_to_the_Past/Eastern_Palace&prop=wikitext&format=json" | python3 -c 'import json,sys; print(json.load(sys.stdin)["parse"]["wikitext"]["*"])'
curl -sS -o /tmp/ep_f1.png "https://cdn.wikimg.net/en/strategywiki/images/8/87/LoZLttP_Eastern_Palace_F1.png"
curl -sS -o /tmp/ep_f2.png "https://cdn.wikimg.net/en/strategywiki/images/9/91/LoZLttP_Eastern_Palace_F2.png"
# Remake matrix checks (from repo root)
grep -n "mkDoor(" "v2.0.0/multiple code files/ch3/ch3_rooms.h"
grep -n "mkPlate(\|mkChest(\|mkSpawn(" "v2.0.0/multiple code files/ch3/ch3_rooms.h"
# Lock-graph / softlock gate (2026-12-26; from repo root; standalone, no SDL link; 0 = PASS; ~0.2 s)
clang++ -std=c++11 -O2 -I/opt/homebrew/include/SDL2 tests/ch3_lock_graph.cpp -o /tmp/ch3_lock_graph
/tmp/ch3_lock_graph        # expect: [STATIC] 734 / [GEOMETRY] 550 / [STATE] 11 checks, 39,600 states, 91 goals, 0 dead ends, 9/9 mutations, exit 0
```

### 10.3 Changelog of this reference document

- 2026-12-15 (initial): created from S1–S7/S9 + maps + remake contract; audit findings sent to lead; lead patched D1, D9, D10, D11, D12, D13, D14, D15, D16, D17; this document updated to record final design and dispositions.
- 2026-12-15 (audit round 2, 10:00): lead fixed B1 (tryDoors early-return freeze), B2 (suppressLock release during boss stagger/transition), B3 (qaInvincible countdown + qaTeleportRoom ambush reset), B4 (hidesSwitch contract comment), B5 (1N Bubble spawns), and adjusted 1H E 405 / 1E W 405 to open-on-their-side (pair 8/10) for the lower-return route. Independent re-verification on the 09:59 tree: geometry/graph 1182 checks 0 fail; gameplay harness 175 checks 0 fail; focused harness 19 checks 0 fail (incl. sealed-door no-freeze, full boss press/release 5-hit fight, 1J 4 shots/3 chains). Build still pending on ch3_art.h (art-palace WIP). Details in `CH3_EASTERN_PALACE_REMAKE.md` §11.
- 2026-12-15 (audit round 3, 10:12): full build green; `--selftest` **RESULT PASS** (includes the new Ch3 selftest block) after the lead fixed the `Ch1Alien::defeated` uninitialized-bool flake found by this audit (B11); 2B/2C hints & candidate-tile art adjusted per D33; 1D skulls now spawn south of the dais with delays 12/24/36/48; 1J altar (300,300,72,44); 1A ledge-gap art; 1N Bubble spawns outside the dais; basic muzzle 8px. Re-verified logic on the 10:04 tree: geom 1182/0, behavior 175/0, focused 19/0. QA headless suite (`tests/ch3_smoke.cpp`) is being finalized by qa-ch3; screenshots landing under `art/readme/v1.3.1_ch3/`. See REMake §11.
- 2026-12-15 (freeze + QA final, 10:14–10:21): `tests/ch3_smoke.cpp` **PASS — 2830 passed / 0 failed** (full 1A→FINISHED route 12,071 frames, 12 AUTO events); `tests/ch3_qa.cpp` screenshot tour **91 shots (40 rooms / 9 boss / 18 cutscene / 9 lock / 15 UI), exit 0** → `art/readme/v1.3.1_ch3/` (11 curated + 5 contact sheets: rooms/boss/cutscene/lock/ui + 91 `shots/` + `README.txt` + `shot_manifest.txt`/`make_contact_sheets.py`); QA final report: no game bugs, UX-only notes (door-float cooldown 42→80 f + short labels/x-clamp fixed 10:18, B14; title-toast overlap accepted); `--selftest` 71 PASS; build exit 0. Re-verified by verifier on the 10:18 tree (10:20–10:21): build exit 0, selftest 71 PASS, smoke 2830/0, qa tour 91/exit 0. All 33 deviation dispositions (D1–D33) and fixes B1–B14 recorded; `CH3_OPENING_NARRATION_DRAFT.md` §4 and `CH3_CH4_ROUGH_PLAN.md` header mark the Ch3/Ch4 continuity contradiction RESOLVED and the old rough Ch3 contract superseded. README / DEVELOPMENT_LOG / CLAUDE updated. See REMake §11.4.

- 2026-12-15 (art-upgrade round, 13:50–14:30): 3渲2 diorama art rework + collision↔visual grammar + in-world cue layer; before-state audit in `docs/CH3_ART_DIRECTION_AUDIT.md`, after-state in `docs/CH3_ART_UPGRADE.md`; 2B/2C neutrality re-verified (D33 extended), idle tells & keycap prompts recorded as D34; save still v8 at that point; visual-only prop moves in `ch3_rooms.h` (1L floor pools 150/650,430; 1H wall pilasters 150/650,112; 1B bollards 348/452,236/394; chandelier trims).
- 2026-12-15 (Map/Compass round, 14:11–14:45): user requirement to restore Map (1G) and Compass (1K) — lead logic + save **v9** (`hasMap/hasCompass/mapOpen`); double reward D35 (item + Shard 1/2; 4-shard economy preserved); `ch3/ch3_map.h` 21-room overlay + compass HUD/wayfinder/ping; prompts 1G `[E] OPEN CHEST - PALACE MAP` / 1K `- COMPASS`; 1D counter `DEFEAT THE SKULLS - N LEFT`; 2B/2C fallback hints suppressed after solve; full mechanics & verification in `docs/CH3_MAP_COMPASS.md`. D34/D35 added; D-count updated to 35.
- 2026-12-17 (1A/1B redesign, v1.3.2, save **v10**): user request (`docs/镜宫修改意见.txt`) → 1A replaced by an empty hall + central great mirror (`Ch3Mirror` / `Ch3MirrorSystem`, Shift cinematic, radial cracks only — **no shatter**, 84f conduit → pair 1) and 1B replaced by a no-enemy bridge with restored-v1.3.1 void abyss (stars/mist/floating shards, raised rim, broken-glass sawtooth with optimized placement), functional wall mirrors, two `水晶20` → `水晶8` charge/drain/split puzzle (`Ch3CrystalPuzzle` → pair 2). `ch3_rooms.h` 1A/1B layouts rewritten; `ch3_types.h` adds `PROP_MIRROR_EVENT/CRYSTAL20/CRYSTAL8` + `Ch3View::mirrors/crystals`; `ch3_glass_palace.h`/`_explore.inc` add state/visit/prompts/collision/events/autosaves; 15 new Ch3 SFX in `audio.h`; save **v10** (`SAVE_FORMAT_VERSION 10`, `SAVE_GAME_VERSION 10302`); `game.h` `Ver 1.3.2` + n35 verify; pair 1/2 keep `DL_SEALED` + `openLocks` (map graph/priority unchanged). D36 added (D1–D36); 1A/1B rows, lock table, route and mechanics updated. Art **frozen 16:27** (braided Catmull-Rom cables + restored 1B void; 2,602 lines, 134,977 bytes, sha256 `a6ec11fb…6d171`; `ch3_art.h` +15/−3; `ch3_paint.h` untouched; `ch3_glass_palace_explore.inc` 1,048); **verifier audit PASS** for 1A + 1B crystals/cables/cues + restored void (`CH3_ART_UPGRADE.md` §11.6). **Final verification on the frozen tree (2026-12-17; historical)**: build `make -B` 0 warnings (`-Wall -Wextra` 10: art 0 / cinema 0 / Ch3 logic 3 / Ch2 5 / `game.h` 2 — same as v1.3.1); `--selftest` **71 checks / 0 failed PASS**; `ch3_smoke` **6036/0 PASS** (13,553 frames / 17 AUTO; T13 81 / T14 211); `ch4_smoke` PASS; QA **235 shots / 513 checks / 0 failed** → `art/readme/v1.3.2_ch3/` (235 PNG, manifest 235, README 620 lines, 8 contact sheets + `contact_all_rooms` + `before_after_1a1b` 11 pairs + 16 curated, `perf_after` 22 / `perf_compare` / `perf_v1.3.1`); perf 1A 7.68–8.03 ms / 1B 9.83–11.26 ms / other rooms 6.69–10.57 ms / `map_overlay_2B` 11.47 PASS / `2F_cutscene_500` 14.98 SLOW (pre-existing non-action residual); `--mknodes` 35/35 ok + reload 35 ok (v10); walkthrough DOCX rebuilt (51 pages / 36 numbered figures + cover strip / 8 tables / 25,556 chars). Authoritative spec: `docs/CH3_1A_1B_REDESIGN.md`.
- 2026-12-26 (robustness pass; v1.3.2, save still **v10**; pre-Cold-Glass snapshot): (1) 1A prompt/world cue/trigger unified on **r96** (`mirrorPromptVisible()`; `ch3_scenes_1a1b.h` cue fix → 2,602 lines / 134,942 bytes / sha256 `79d5d465…ddd0a9`); 1B un-split-heart tri-state `FEED THE OUTER CRYSTALS` / `THE HEART FEEDS THE SPAN` / `THE HEART IS AWAKE` (`THE HEART IS SEALED` removed); `Ch3Mirror::autoSave` dead field removed; `interactWas` non-saved + `suppressHeldInput()` (finishLoad/countdown/enterRoom/1A freeze/death). (2) Ch2 ending `warpLens` double-shake fix (1× shake for bg + actors; `cameraAt()` unchanged — opening had no clamp; 62 cutscene frames byte-identical); Ch4 `drawScreenFx` consumes `flashTimer` (ring 20 / shell 40; `ch4_smoke` 15). (3) Audio: deterministic 3-take variants for 10 gameplay SFX (±0.5 semitone / ±1.5 dB; all cutscene SFX excluded → `--cutscene-audio` WAV sha256 unchanged `efd37a24…932d`) + smoothed voice ducking (attack 10 ms / release 90% 380 ms; `duckBgm` optional, not wired). (4) Save robustness: dot-prefix `.tmp`/`.bak`, fsync + atomic rename, corrupt-primary → `.bak` fallback with `LOADED FROM BACKUP` + `BACKUP` slot label, exact payload consumption, rollback on failure, explicit reason strings, AUTO-failure float + pause warning + retry, `GAME SAVED` 54f hold + pause toast, old/new-version slots refuse without `LOAD ANYWAY`, settings v2 (`reduce_shake`/`reduce_flash`; v1 compatible), `--mknodes` leaves no `.bak`. (5) Accessibility: OPTIONS `REDUCE SHAKE` / `REDUCE FLASH` (visual only; default OFF). (6) 2F cutscene perf P1–P4 (`2F_cutscene_500` 14.98 → 10.95–11.92 ms avg (mean 11.31), p95 11.12–12.66, PASS; 22/22 avg 6.06–11.92 <12; `map_overlay_2B` 10.43–11.39 PASS; main table = 3 clean `-O1` runs, load 3.3–4.4; paired `-O1` 14.12/17.25→10.99/11.17; default-flags baseline 14.50–14.66); P2 was narrowed to a Ch3-only `ArtFX::fillPolyFast` (original `ArtFX::fillPoly` restored to baseline) so Ch2 cutscene/Ch1/Ch4 pixels are unchanged (62/62 `--cutscene-qa` frames byte-identical). (7) New gates: `tests/ch3_lock_graph.cpp` **1,295/0** (39,600 states / 91 goals / 0 dead ends / 9 mutations), `tests/save_system_test.cpp` **122/0**, `tests/audio_sfx_variation.cpp` **69/0**, `tests/accessibility_test.cpp` + selftest round-trip. (8) Final 2026-12-26 verification: `make -B` 0 warnings (`-Wall -Wextra` 10); `--selftest` **94/0 PASS**; `ch3_smoke` **6076/0** (13,553 frames / 17 AUTO; T13 102 / T14 219); `ch4_smoke` 15; QA **235/513/0** (222/235 frames identical to 12-17 + 13 2F cut_* frames ≤1 LSB in the vignette zone); `--mknodes` 35/35 + reload 35; DOCX rebuilt. See REMake §11.7.
- 2026-12-26 (v1.3.2 released; “Cold Glass, Quiet Signal” art/UI round): art-only re-palette of all Ch3 rooms/1A/1B/2F/HUD/map, Ch4 and whole-project UI (`ui_style.h`, semantic amber/steel/mint/crimson/violet; `art/readme/v1.3.2_ui/`); design, values, collision, lock graph, prompts and save v10 unchanged. Final QA recaptured **235 shots / 513 checks / 0 failed** on final art; final asset set: 235 shots, 9 contact sheets, 16 curated (15 + `before_after_art.png`), `perf_v1.3.2_run1/2/3` + `perf_compare.txt`, README 198 lines; new UI/Ch4 set `art/readme/v1.3.2_ui/`; perf all avg 4.41–9.81 ms / p95 4.64–10.09 ms; `ch3_qa` map shots 12 re-run; see `docs/CH3_ART_UPGRADE.md` §12 and `docs/CH3_MAP_COMPASS.md` §12.7.
