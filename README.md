<p align="center">
  <img src="art/readme/hero.png" alt="HUNTRESS: ECHOES FROM THE WELL — constructivist key art" width="100%">
</p>

<h1 align="center">HUNTRESS: ECHOES FROM THE WELL</h1>

<p align="center">
  <b>A 2D vector space shooter about a white line that refuses to go out.</b><br>
  <sub>C++11 · SDL2 · 800×600 · procedural audio · cut-corner smoked-glass HUD</sub>
</p>

<p align="center">
  <a href="https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.1">
    <img src="https://img.shields.io/badge/Download-v1.3.1-C8322B?style=for-the-badge" alt="Download v1.3.1">
  </a>
  <img src="https://img.shields.io/badge/macOS-11%2B-121110?style=for-the-badge" alt="macOS 11+">
  <img src="https://img.shields.io/badge/C%2B%2B11-SDL2-3AD274?style=for-the-badge" alt="C++11 / SDL2">
  <img src="https://img.shields.io/badge/License-MIT-E0C9A0?style=for-the-badge" alt="MIT">
</p>

---

## At a Glance

| | |
|---|---|
| **Genre** | 2D / 2.5D vector space shooter |
| **Chapters** | I — FIRST FLIGHT · II — DEEP SPACE / MOONWELL · III — THE GLASS PALACE · IV — THE NEST |
| **Chapter III** | 21-room **Eastern Palace** remake (ALttP 1:1) · **Prism Cannon** lock-on + auto-chain · **Mirror Bryssa** boss + 19 s cutscene · **3渲2 art upgrade** (collision grammar + in-world cues) · **Palace Map (TAB) & Compass** |
| **Official binary** | macOS 11.0+ (native arm64 `.app`) · latest public release **v1.3.1** |
| **Windows** | **No official `.exe`** — build from source; see [docs/BUILD_WINDOWS.md](docs/BUILD_WINDOWS.md) |
| **Rendering** | SDL2 primitives, wireframe ships, CRT scanlines, cut-corner glass HUD |
| **Audio** | 100% procedural — synth BGM + synthesized SFX + bilingual voice-over |
| **Save system** | pause-save / load the exact frame / AUTO + SLOT 1–6 / free file browser · **v9** in v1.3.1 |
| **Latest** | **v1.3.1** — Chapter III: **3渲2 art upgrade** + **Palace Map & Compass**, on top of the 1.3.0 Eastern Palace 1:1 remake (Prism Cannon, Mirror Bryssa) and the 1.2.31 Chapter II wingman + pure-visual ending cutscene; previous public release: v1.2.30 |

---

## Screenshots / 游戏实际截图

<table>
  <tr>
    <td width="50%"><img src="art/readme/shots/shot_start.png" width="100%" alt="Huntress start screen"><br><sub><b>Start screen</b> · cut-corner smoked-glass HUD / 开始页</sub></td>
    <td width="50%"><img src="art/readme/shots/shot_ch1_telamondo.png" width="100%" alt="Chapter 1 Telamondo boss"><br><sub><b>Chapter I / TELAMONDO</b> · the green life base under siege / 第一章 Boss</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/shots/shot_gate_scan.png" width="100%" alt="Moonwell vacuum gate scan"><br><sub><b>Moonwell gate</b> · red scan sequence / 月井真空门扫描</sub></td>
    <td width="50%"><img src="art/readme/shots/shot_sphere.png" width="100%" alt="Proliferatrix sphere boss"><br><sub><b>PROLIFERATRIX</b> · the diamond sphere / 万殖之母球体</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/shots/shot_lab.png" width="100%" alt="Full-screen Moonwell lab"><br><sub><b>MOONWELL LAB</b> · full-screen spherical hall / 全屏球形研究室</sub></td>
    <td width="50%"><img src="art/readme/shots/shot_aggregatrix.png" width="100%" alt="Aggregatrix final boss"><br><sub><b>AGGREGATRIX</b> · cellular shield &amp; heart core / 聚合母体</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/shots/shot_upgrade_flash.png" width="100%" alt="NightElf acquisition gold flash"><br><sub><b>NIGHTELF ACQUIRED</b> · gold-flash handover / 换机金色爆闪</sub></td>
    <td width="50%"><img src="art/readme/shots/shot_half_heart.png" width="100%" alt="Half-heart HUD after Pulse heal"><br><sub><b>PULSE HEAL</b> · +0.5 HP, half heart / 回血 0.5 HP 半颗心</sub></td>
  </tr>
</table>

> All shots are real in-game frames, captured through the game's own `--selftest` render path (headless, no screen recording). The half-heart card is a real crop of that HUD.

### Chapter III — The Glass Palace / 第三章 · 镜宫 *(v1.3.0 / v1.3.1)*

<p align="center"><img src="art/readme/v1.3.1_ch3/contact_all_rooms.png" width="100%" alt="Chapter III: all 21 chambers of the Eastern Palace remake (20 exploration rooms + 2F boss)"></p>
<p align="center"><sub><b>21 ROOMS</b> — 1F 1A–1P (no 1I) + 2F 2A–2F, rebuilt 1:1 from ALttP's Eastern Palace as the Mirror Palace (all 20 exploration rooms shown; 2F is the Mirror Bryssa boss hall)</sub></p>

<table>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.1_ch3/room_1D_skulls.png" width="100%" alt="1D Grand Hall — mirror-skull ambush at the Big Chest"><br><sub><b>1D · THE HALL OF REFLECTION</b> · Big Key + skull ambush → Prism Cannon / 镜之大殿</sub></td>
    <td width="50%"><img src="art/readme/v1.3.1_ch3/room_1O.png" width="100%" alt="1O Candlelit Dark — gilded key Eyegore"><br><sub><b>1O · THE CANDLELIT DARK</b> · light the braziers, hunt the gilded key Eyegore / 烛暗厅</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.1_ch3/room_1N_drop.png" width="100%" alt="1N Vault of the Big Key — chest drops after stepping the guarded tile"><br><sub><b>1N · THE VAULT OF THE BIG KEY</b> · clear, step the tile, the chest falls / 大钥匙库</sub></td>
    <td width="50%"><img src="art/readme/v1.3.1_ch3/chain_lock.png" width="100%" alt="Prism Cannon chain lock"><br><sub><b>PRISM CANNON</b> · hold Shift 2.0 s → fire; a kill auto-locks the next target / 棱镜炮连锁锁定</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.1_ch3/lock_ready.png" width="100%" alt="Prism Cannon lock ready"><br><sub><b>2D TARGETING</b> · lock ring, target HP, 2.0 s charge / 锁定环与蓄力</sub></td>
    <td width="50%"><img src="art/readme/v1.3.1_ch3/boss_phase2_clones.png" width="100%" alt="Mirror Bryssa phase II — ECHO clones"><br><sub><b>MIRROR BRYSSA · II — ECHO</b> · her reflections join the fight / 镜之布莱萨</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.1_ch3/boss_phase3_laser.png" width="100%" alt="Mirror Bryssa phase III — mirror laser"><br><sub><b>MIRROR BRYSSA · III — SHADOW</b> · mirror-laser sweeps &amp; mirror-step / 镜光扫射</sub></td>
</tr>
<tr>
    <td width="50%"><img src="art/readme/v1.3.1_ch3/shots/map_overlay_map_compass_late.png" width="100%" alt="Palace Map + Compass — 21-room overlay with target 2F"><br><sub><b>PALACE MAP + COMPASS</b> · TAB / M overlay — rooms, door locks, target &amp; route (1G Map + 1K Compass, dual reward) / 宫殿地图与罗盘</sub></td>
    <td width="50%"><img src="art/readme/v1.3.1_ch3/shots/map_compass_hud_2A.png" width="100%" alt="Compass HUD chip + in-world wayfinder at a door"><br><sub><b>COMPASS WAYFINDER</b> · top-band target chip + door chevrons &amp; room code / 罗盘指引</sub></td>
</tr>
<tr>
    <td width="50%"><img src="art/readme/v1.3.1_ch3/cutscene_hand.png" width="100%" alt="Post-boss cutscene — Martha's hand reaches through the mirror"><br><sub><b>THE WHITE LINE</b> · 19 s cutscene — a hand reaches through / 镜中伸出的手</sub></td>
  </tr>
</table>

<p align="center"><img src="art/readme/v1.3.1_ch3/cutscene_shatter.png" width="72%" alt="Cutscene — the mirror closes and shatters"></p>
<p align="center"><sub><b>THE MIRROR CLOSES</b> — Bryssa reaches; the mirror closes around her ("The signal had led Martha to her. It was not enough.")</sub></p>

> Chapter III shots are captured from the v1.3.1 final tree (exploration renders + cinema frames, 3渲2 art upgrade + Palace Map/Compass); the game applies a subtle CRT overlay in play. Full cutscene frames: [`cutscene_sheet.png`](art/readme/v1.3.1_ch3/cutscene_sheet.png). The full QA tour ([`tests/ch3_qa.cpp`](tests/ch3_qa.cpp), **196 real in-engine frames**: 40 room/puzzle, 9 boss, 18 cutscene, 9 lock, 15 UI, 93 affordance, 12 map/compass; **180/180 checks**) is collected in the contact sheets [`rooms_contact.png`](art/readme/v1.3.1_ch3/rooms_contact.png) · [`boss_contact.png`](art/readme/v1.3.1_ch3/boss_contact.png) · [`cutscene_contact.png`](art/readme/v1.3.1_ch3/cutscene_contact.png) · [`lock_contact.png`](art/readme/v1.3.1_ch3/lock_contact.png) · [`ui_contact.png`](art/readme/v1.3.1_ch3/ui_contact.png) · [`affordance_contact.png`](art/readme/v1.3.1_ch3/affordance_contact.png) · [`map_contact.png`](art/readme/v1.3.1_ch3/map_contact.png); before/after pairs [`before_after_rooms.png`](art/readme/v1.3.1_ch3/before_after_rooms.png) (28) / [`before_after_affordance.png`](art/readme/v1.3.1_ch3/before_after_affordance.png) (23); all 196 frames are in [`shots/`](art/readme/v1.3.1_ch3/shots/), the old-art baseline in [`before_upgrade/`](art/readme/v1.3.1_ch3/before_upgrade/), with the shot list, QA notes, perf and regeneration steps in [`README.txt`](art/readme/v1.3.1_ch3/README.txt) and [`shot_manifest.txt`](art/readme/v1.3.1_ch3/shot_manifest.txt).

---

## Posters & Key Art / 海报与主视觉

### Constructivist chapter posters — drawn from scratch in HTML/SVG

<table>
  <tr>
    <td width="50%"><img src="art/readme/poster_first_flight.png" width="100%" alt="First Flight constructivist poster"><br><sub><b>I — FIRST FLIGHT</b><br>green life base · perspective grid · white line</sub></td>
    <td width="50%"><img src="art/readme/poster_moonwell.png" width="100%" alt="Moonwell constructivist poster"><br><sub><b>II — MOONWELL</b><br>echo array · red scan · champagne-gold mark</sub></td>
  </tr>
</table>

### Pixel-art ship posters

<table>
  <tr>
    <td width="50%"><img src="art/readme/poster_swift_512.png" width="100%" alt="Swift trainer pixel poster"><br><sub><b>SWIFT / TR-01</b> · trainer · single engine · V-tail</sub></td>
    <td width="50%"><img src="art/readme/poster_nightelf_512.png" width="100%" alt="NightElf pixel poster"><br><sub><b>NIGHTELF / NE-02</b> · trimotor · gold canards · cyan canopy</sub></td>
  </tr>
</table>

---

## The App Icon / macOS 图标

**v1.3.1** ships with the **full-bleed** version of the hand-drawn app icon introduced in v1.2.29 and finalized for v1.2.30: **02 “ECHO ARRAY”**.

- One solid champagne-gold mark; no cockpit, no interior lines.
- Two strings only: **HUNTRESS** / **ECHOES FROM THE WELL**.
- **Opaque 1024×1024 app-icon source** — the `.icns` is built from an opaque square so macOS 26/27 applies its native rounded app-icon container; the artwork fills the whole icon instead of being inset into the system's gray legacy tray (the gray ring seen in earlier downloads).
- 10 `.icns` representations · matching `.ico` for Windows builds.
- The outline also reads as a three-toed beast track — a quiet echo of **Huntress**.

<table>
  <tr>
    <td width="62%"><img src="art/readme/icon_presentation.png" width="100%" alt="Huntress app icon — full-bleed"></td>
    <td width="38%"><img src="art/readme/icon_dock.png" width="100%" alt="App icon in macOS Dock"></td>
  </tr>
</table>

- Icon files: [`Huntress.icns`](art/icon/huntress/Huntress.icns) for macOS (full-bleed) · [`Huntress.ico`](art/icon/huntress/Huntress.ico) for Windows builds
- Editable source: [`art/icon/huntress/huntress_icon.html`](art/icon/huntress/huntress_icon.html)
- Preview set: [`art/icon/huntress/preview/`](art/icon/huntress/preview/)

---

## What's New / 最近更新 — v1.3.1

**Ver 1.3.1 — Chapter III: “3渲2” art upgrade + Palace Map & Compass (released 2026-12-15)**

### Chapter III — “3渲2” diorama art upgrade

- **“3渲2” 3D-diorama art upgrade** — every solid now extrudes inside its collision footprint (top/front faces, bevels, cast shadow + AO), while non-solids read as floor mirror pools, spectral echoes, suspended reliquaries, flush relief or true overhead; amber/gold = interactive/ready, cyan/silver = structure/walkable, crimson = hazard/trap/immune, violet = echo/one-way; in-world `[E]`/`[SPACE]`/`[STEP]` keycap badges + purpose prompts; 1O 0-lit readability improved; 2F boss arena + cutscene reworked (WARNING lane vs ACTIVE beam, foreground parallax); **zero collision changes**. Before-state audit: [`docs/CH3_ART_DIRECTION_AUDIT.md`](docs/CH3_ART_DIRECTION_AUDIT.md); after-state record: [`docs/CH3_ART_UPGRADE.md`](docs/CH3_ART_UPGRADE.md).
- **Interaction cues / readability** — chests now state what they give (`ENERGY SHARD` / `PALACE MAP + SHARD` / `COMPASS + SHARD` / `PRISM CANNON` / `BIG KEY`); hidden-switch and key urns have subtle gold rune/keyhole tells; the 1O key bearer carries a floating gold key + `KEY BEARER`; 1D's locked Big Chest reads unmistakably locked (`BIG KEY REQUIRED`, rose lock; no `E` keycap) until the skulls are cleared; 2B/2C candidate plates stay strictly neutral (D33) and never get a map/compass hint; 1O stays readable with 0 braziers lit.
- **2F boss + cutscene** — the 2F arena is now a 3D black-glass hall with side-wall knight niches and foreground parallax; WARNING is an amber dashed lane + countdown, ACTIVE is a white-violet prism beam with scorch marks; attack-name pills (`MIRROR FAN`, `SHARD RING`, …) draw above bullets/beams; the 19 s cutscene is re-staged in 3D (HUD / timings / subtitles unchanged).

### Chapter III — Palace Map (1G) & Compass (1K) restored (D35)

- **Palace Map (1G) & Compass (1K) — original items restored (D35)** — **1G = Palace Map + Shard 1**, **1K = Compass + Shard 2** (dual reward: keeps the 4-shard economy and the old 4/4 resonance intact). **TAB / M** opens a 21-room map overlay (visited/current rooms, all 27 door locks: open / small key / big key / sealed / one-way / ambush / boss; `E` closes; exploration only; gameplay is frozen while open). **Without the Map**, `TAB` shows `NO MAP - CHART ROOM HOLDS IT`. The Compass adds an objective priority (1G Map → 1K Compass → key sources only while `smallKeys <` unopened key doors → 1N Big Key → 1D Prism Cannon → 1C Shard 0 → 1P Shard 3 → 2F boss), top-band target chip, room-level in-world wayfinder, room ping toast, and the map's target/path/compass-rose layer. Save **v9** adds `hasMap/hasCompass/mapOpen`. Details: [`docs/CH3_MAP_COMPASS.md`](docs/CH3_MAP_COMPASS.md).
- **2B / 2C trial-and-error kept** — candidate floor plates look neutral until stepped; hints are soft (“One of them opens the way.” / “One glyph is true.”); sealed doors say “THE TRUE TILE/GLYPH OPENS THE WAY”; the Map/Compass never target or mark a candidate plate.

### Compatibility & QA

- **Save format v9** (`SAVE_FORMAT_VERSION = 9`, `SAVE_GAME_VERSION = 10301`). v8 and earlier saves are **not compatible** (v8 = Ch3 remake layout; v9 adds `hasMap/hasCompass/mapOpen`); all 34 node saves remain Ch1/Ch2.
- **`--selftest`: PASS (71 checks)** — includes Chapter III opening narration, 1A, whole-game save round-trip, Prism Cannon boss kill → cutscene → closing narration → Mission Complete → Chapter IV, plus 5-scene Ch3 audio.
- **`tests/ch3_smoke.cpp`: PASS — 3201 passed / 0 failed** — headless gate T0–T12 (room contract, intro, every puzzle/lock/key/chest, death/respawn, Prism Cannon timing & auto-chain, red-Eyegore immunity, Mirror Bryssa 5-hit fight, ECHO clone chain, save round-trips, Map/Compass dual reward + TAB/E/M + freeze + target priority + save v9, and a full 1A→FINISHED route in **12,071 frames** with 12 AUTO events).
- **`tests/ch3_qa.cpp`: PASS — 196 real in-engine frames, 180/180 checks, exit 0** — 40 rooms, 9 boss, 18 cutscene, 9 lock, 15 UI, 93 affordance, 12 map/compass; 7 contact sheets + `before_upgrade/` 180-shot old-art baseline + before/after pairs. Artifacts: [`art/readme/v1.3.1_ch3/`](art/readme/v1.3.1_ch3/); QA notes, perf and regenerate steps in [`README.txt`](art/readme/v1.3.1_ch3/README.txt).
- **Performance** (default `-O0`, 800×600 software renderer): exploration/boss **6.28–10.76 ms** (all <12 ms); frozen-gameplay Map overlay **11.07 ms avg / 11.35 p95 → PASS**; the only over-budget scenario is the non-action cutscene hand/reach beat (**13.93 ms**, whole-cutscene average 11.45 ms) — documented residual.
- **Packaged & verified** — `Huntress: Echoes from the Well ver1.3.1.app` / `.zip` (macOS 11+ arm64); the packaged app passes `--selftest`; see [Download](#download--下载).
- **Docs** — room-by-room reference + deviations: [`docs/CH3_EASTERN_PALACE_REFERENCE.md`](docs/CH3_EASTERN_PALACE_REFERENCE.md); design, boss/cutscene spec & audit: [`docs/CH3_EASTERN_PALACE_REMAKE.md`](docs/CH3_EASTERN_PALACE_REMAKE.md); Map/Compass: [`docs/CH3_MAP_COMPASS.md`](docs/CH3_MAP_COMPASS.md); art audit: [`docs/CH3_ART_DIRECTION_AUDIT.md`](docs/CH3_ART_DIRECTION_AUDIT.md) · [`docs/CH3_ART_UPGRADE.md`](docs/CH3_ART_UPGRADE.md).
- Known deliberate translations: 1A's side exits are dead-end broken ledges; 1H's pushable blocks are omitted; 1L's entry stays passable; 1O's two exits map to W/E doors; 1C's rolling orbs run across two lanes + a giant; 1D's two levels are abstracted at y=205/405 with 6 pots/2 switches; 1N's Big Key chest drops on the guarded centre tile; 2B has 3 Eyegores on 4 tiles; 2C's true glyph is NW (source ambiguity noted in the reference); Bubbles scatter on room clear. Full list: reference doc §9.

### Ver 1.3.0 — Chapter III: THE GLASS PALACE rebuilt as ALttP's Eastern Palace *(included in v1.3.1)*

- **21-room Eastern Palace, rebuilt 1:1** — 1F 1A–1P (the original has no 1I) + 2F 2A–2F (2F = boss). Room shapes, enemy rosters, pot/bridge/tile/switches, dark rooms, braziers, the Sahasrahla-style echo tile, the 1J ambush, the 1D skull ambush, the 1N Bubbles, and the lock-and-key economy all follow *A Link to the Past*'s first dungeon; art direction is a black-glass Mirror Palace (silver, cyan, violet, rose-gold, reflections).
- **Lock-and-key structure kept** — 2 Small Keys (1M east-wall urn · 1O gilded Eyegore) → 2 Small-Key doors (1C↔1L · 1O↔2A); 1 Big Key (1N) → 1N↔1H door + 1D Big Chest; 1H↔1K is a one-way mirror seam; 1J seals its doors until the Stalfos ambush is cleared; 2F seals behind you.
- **Chests → Energy Trigger Shards** — 1C 100 rupees → Shard 0; 1G Map → Shard 1; 1K Compass → Shard 2; 1P 18 blue rupees → Shard 3 (**v1.3.1 restores 1G/1K as Map/Compass + Shard dual rewards**). Shards heal +2 HP, clear bullets, stun enemies, pulse, and autosave; key chests stay keys. The 1D Big Chest keeps its Big Key + skull-ambush gate and holds the **Prism Cannon**.
- **Prism Cannon (replaces the Bow)** — hold **Shift** to lock a target in a 2D Z-target style; after **2.0 s** it fires. A normal enemy (including the crimson Eyegore) dies in one hit, with a 48 px / 2-damage prism splash. **If the target died and Shift is still held, it automatically locks the next target** (22-frame chain cooldown, CHAIN LOCK HUD). A non-lethal boss hit requires releasing Shift; releasing mid-charge cancels. Red Eyegores ignore basic bullets (“IMMUNE”) and only the Prism Cannon can break them; Bubbles can never be locked.
- **Base attack stays clumsy** — Space pulse bullets: 12-frame cooldown, ±0.055 rad alternating jitter, 1 damage, no lock-on, no homing. Break pots / light braziers / hit normal enemies.
- **New final boss — MIRROR BRYSSA** (Bryssa's reflection, an OoT Water Temple Dark Link homage) steps out of the great mirror at the end of 2F. 120 HP / 5 Prism Cannon hits; three phases (≤80, ≤40 HP) cycling a mirror fan, mirror-shard rings and a sweeping mirror laser; mirror-step teleports (untargetable 64 frames); ECHO mirror clones in phases 2/3 (lockable, shatterable); 24-frame stagger and 84-frame phase transitions.
- **19.0 s post-boss cutscene** — 120-frame mirror shatter → 1140-frame cutscene: the reflection dissolves, the mirror clears, a white line opens, Martha's hand reaches through, Bryssa reaches back, the mirror closes and shatters, whiteout, afterglow, black. 6 subtitle lines; then the 5-page closing narration and MISSION COMPLETE.
- **Narration** — Chapter III's **opening 12-page narration is untouched byte-for-byte** (it landed with the Chapter II cutscene rework in v1.2.31); the **closing narration is 5 pages** so Ch4's “The comms array came home. / Bryssa did not.” still holds (Ch3 = inside view / mirror closes; Ch4 = outside rescue).
- **Audio** — `Ch3Music` with 5 seamless stereo scenes (explore / boss / boss apex / cutscene / afterglow) + 26 Ch3 SFX.

<details>
<summary><b>Previous — v1.2.31: Chapter II wingman + pure-visual ending cutscene (included in v1.3.1)</b></summary>

**Ver 1.2.31 — Chapter II: wingman + ending cutscene (released as part of v1.3.1)**

- **Ch2Wingman** — Bryssa flies the Swift trainer on your left-rear; every 5 s it locks the Aggregatrix core for 1.5 s, fires a 0.5 s laser, then cools down. Pure show — zero damage; state saves/loads.
- **Ch2EndingCutscene (pure-visual, 4680 frames = 78.0 s)** — 8-scene seamless stereo BGM + event SFX, 1600×1200 world canvas + virtual camera, gravity-lens post-FX, black-hole far/near layering so the trainer really passes behind the horizon; no dialogue, subtitles, on-screen text or ENTER prompts. `--cutscene-qa` / `--cutscene-audio` tooling.
- **Chapter III opening narration** — the old 5-page Ch2 epilogue became the **12-page opening of Chapter III** (title + 7 pages of Ch2 aftermath + 4 pages of Ch3 setup), unchanged since.
- **Save v7** at that time (v8 → 1.3.0, v9 → 1.3.1); `C2_ENDED` stays black with MISSION COMPLETE; Chapter IV rough (`Ch4Nest`) also landed in this cycle and remains playable.

</details>

<details>
<summary><b>Previous — v1.2.30: AGGREGATRIX / 聚合母体</b></summary>

**Ver 1.2.30 — AGGREGATRIX / 聚合母体**

### Chapter II finale rebuilt

- **New final boss — AGGREGATRIX** — a small vertical-slit heart core behind a massive hexagonal cellular shield, escorted by 2 floating egg-shields in phase 1 and 4 after mitosis at half HP.
- **Shield escorts snipe the player** — 3 s red scan line → 1 s accelerating blink → 1 s molten laser to the last locked point. Phase 1 staggers the two escorts by 0.5 s; phase 2 gives each shield its own 5–7 s laser rhythm.
- **Full-screen Moonwell lab** — the entire 800×600 canvas is now the interior of a spherical hall: giant annular observation dome, perspective floor rings, central pedestal, and the NightElf prototype parked in the middle. Side airlock doors and floor equipment were intentionally left out for a clean arena.
- **Perspective-correct shield** — the main shield is yawed toward the player (right edge nearer/larger, left edge farther/smaller); the hex tiling deforms with the same projection, and hit detection uses its exact inverse.
- **Staged 240-frame defeat** — shield cells tear loose and spin away, the four escorts burst one by one, the core implodes in a full-screen flash and triple shockwave, then embers darken into the epilogue. Includes screen shake and a new collapse SFX.
- **No more minion spawning during the boss fight**; player movement is clamped to nose x=470 with a faint energy curtain.
- **Phase-1 bullet density −10%**; phase-2 body fire reduced for balance.

### Combat & HUD rules

- **Energy bars now auto-charge over time** — the white NightElf bar fills in **15 s**, automatically entering a 15 s triple-fire window; the green Pulse bar fills in **5 s** once unlocked. Hitting or destroying enemies **no longer grants energy**.
- **Pulse heals +0.5 HP** — shown as a **half heart**; Chapter II HP is now a `double`, so 3.5 / 4.5 hearts display correctly. Enemy bullets and lasers still deal 1.0 HP.
- **UI text updated** — NightElf skill card, Pulse tutorial and HUD descriptions now explain auto-charging; the TEST menu boss entry is AGGREGATRIX BOSS.
- **QA / rendering fixes** — Chapter I boss shake no longer leaks into Chapter II rendering; lab QA screenshots no longer fall back to the game-over background.

### Compatibility

- **Save format v4** (`SAVE_FORMAT_VERSION = 4`, `SAVE_GAME_VERSION = 10230`). v1.2.29 and earlier saves are **not compatible**; all 34 node saves were regenerated.
- **Asset Studio 0.2.6** — 115 registered assets (62 audio), Aggregatrix 7-state preview with the full-screen lab scene, new `agg_scan / agg_lock / agg_laser / agg_split / agg_collapse` audio entries, auto-charge HUD descriptions and a half-heart preview slider.

</details>

---

## Play / Controls

| Key / 按键 | Action / 操作 |
|---|---|
| **W A S D** (or arrows) | Move / 移动 |
| **Space / 空格** | Basic fire — pulse bullets in Ch I–II, clumsy pulse pistol in Ch III (no lock-on) / 基础射击 |
| **E** | **Chapter III:** interact — open chests, claim the dropped Big Key chest; closes the map overlay / 第三章：互动·开箱；关闭地图 |
| **TAB / M** | **Chapter III:** open/close the **Palace Map** overlay (after taking the Map in 1G; `E` also closes; exploration only, gameplay frozen while open) / 第三章：打开/关闭宫殿地图 |
| **Shift** | **Ch I / Ch II:** Pulse shockwave (after absorbing a skill orb) · **Ch III:** **Prism Cannon** — hold to lock a target, 2.0 s → fire; kill + keep holding → auto-lock the next target / 第二章脉冲冲击波 · 第三章棱镜炮锁定 |
| **Esc** | Pause / 暂停 |
| **F2** | CRT scanline overlay on/off / CRT 扫描线开关 |

**Chapter III at a glance / 第三章操作** — move with WASD; **Space** fires the basic pulse pistol; hold **Shift** to lock a target (the reticle shows the target, its HP and the 2.0 s charge), release to cancel; on a kill, keep holding Shift to auto-lock the next target; **E** opens chests; **TAB / M** opens the Palace Map once you take it from 1G (the Compass in 1K adds the objective chip, door wayfinder, room ping and map target/path); walk into doors (locked doors show what they need); **Esc** pauses. The palace's 27 door locks are shared across rooms: 2 Small Keys, 1 Big Key, 4 Energy Trigger Shards. Chests in 1G/1K grant both the map/compass **and** Shards 1/2.

**Save system / 存档** — pause at any moment, `SAVE GAME`; next launch choose `LOAD GAME` and resume on the exact frame you saved (including bullets in flight). `AUTO` + `SLOT 1–6` + free file browser. See the in-game pause menu for the full menu map. **v1.3.1 uses save format v9** — v8 and older saves are not compatible.

---

## Download / 下载

> macOS 11.0+ · native arm64 build (rebuild from source for another architecture)

### Windows / 非官方 Windows 构建

There is **no official Windows binary** — the maintainer develops on macOS. Windows players can build the game themselves, or hand this guide to a Windows AI agent:

- **Quick start**: install MSYS2 (UCRT64) + `mingw-w64-ucrt-x86_64-gcc` + `mingw-w64-ucrt-x86_64-SDL2`, then compile `main.cpp`.
- **Full step-by-step guide**: [`docs/BUILD_WINDOWS.md`](docs/BUILD_WINDOWS.md) — build, embed `Huntress.ico`, package `SDL2.dll`, portable save folder, voice assets, `--selftest`, MSVC portability notes and an AI-agent checklist.

**[Download v1.3.1](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.1) — latest public release**

> **v1.3.1** is the Chapter III release: the 1.3.0 Eastern Palace 1:1 remake (Prism Cannon, Mirror Bryssa, 19 s cutscene), the **v1.3.1 “3渲2” art upgrade** and **Palace Map & Compass** (1G Map + Shard 1 / 1K Compass + Shard 2), plus the v1.2.31 Chapter II wingman and pure-visual ending cutscene. Save format **v9** — v8 and older saves are not compatible. The previous public release is [v1.2.30](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.30).

Download the `.zip`, unzip, and run `Huntress: Echoes from the Well ver1.3.1.app`.

下载 `.zip` 后解压，直接运行 `Huntress: Echoes from the Well ver1.3.1.app`。

- Release package: `Huntress.Echoes.from.the.Well.ver1.3.1.zip` — **25,166,285 bytes**, macOS 11+ arm64 · SHA-256 `a632849ed7fdf8dab8e4d1ffbeb87b96f8160fc86aec0316dd5af3881dc47ac5`. Recorded in [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md) and the GitHub Release notes.

<details>
<summary>Previous releases</summary>

- [v1.2.30](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.30)
- [v1.2.29](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.29)
- [v1.2.28](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.28)
- [v1.2.27](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.27)
- [v1.2.26](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.26)
- [v1.2.25](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.25)
- [v1.2.24](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.24)
- [v1.2.23](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.23)
- [v1.2.21](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.21)
- [v1.2.20](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.20)

</details>

---

## Build from Source / 从源码编译

macOS prerequisites: Xcode Command Line Tools, SDL2, Python 3.

```bash
xcode-select --install
brew install sdl2

cd "v2.0.0/multiple code files" && make
```

Manual compile:

```bash
cd "v2.0.0/multiple code files" && clang++ -std=c++11 \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -D_THREAD_SAFE main.cpp -o shooter -L/opt/homebrew/lib -lSDL2
```

### Windows (unofficial, source build)

There is no prebuilt `.exe`. Use **MSYS2 UCRT64** and follow [`docs/BUILD_WINDOWS.md`](docs/BUILD_WINDOWS.md). Quick compile:

```bash
cd "v2.0.0/multiple code files"
g++ -std=c++11 -O2 -Wall -Wextra main.cpp -o Huntress.exe \
  -I/ucrt64/include/SDL2 -L/ucrt64/lib \
  -lmingw32 -lSDL2main -lSDL2 -mwindows
```

Package `Huntress.exe` + `SDL2.dll` + `voice/` (optional) + `Huntress.ico`; full packaging, AI-agent checklist and MSVC porting notes are in the guide.

### Developer commands (macOS)

```bash
./shooter              # normal play / 正常游玩
./shooter --test       # hidden TEST menu (Ch I–IV, Ch3 1D Prism Cannon / 2F Mirror Bryssa) / 隐藏测试入口
./shooter --selftest   # save-system + flow QA (+ Ch3), 0 = PASS / 自检
./shooter --mknodes    # regenerate 34 node saves (Ch I–II) / 节点存档
./shooter --cutscene-qa [outdir] [frames]     # Ch2 ending cutscene review frames
./shooter --cutscene-audio /tmp/cutscene.wav  # Ch2 ending cutscene offline stereo mix

# Chapter III headless gate (T0–T12, 3201 checks; 0 = PASS):
clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -D_THREAD_SAFE tests/ch3_smoke.cpp -o /tmp/ch3_smoke -L/opt/homebrew/lib -lSDL2
SDL_VIDEODRIVER=dummy /tmp/ch3_smoke
```

---

## Asset Studio / 素材工坊 v0.2.6

The game's art is code, not image files. Asset Studio calls the real drawing functions so previews never drift from the game.

<img src="tools/asset_studio/docs/screenshots/gallery-main.png" width="100%" alt="Asset Studio gallery">

```bash
bash tools/asset_studio/studio.sh          # compile + serve + open browser
# http://127.0.0.1:8791/
```

```bash
cd tools/asset_studio
./assetstudio --verify-all                 # all art assets × states
./audiopreview --verify-all                # BGM + SFX export check
python3 registry/scanner.py                # registry completeness
make server                                # server only
```

Features: command palette (⌘K), favorites/recent, frame timeline, real waveform, pinned compare, deep links, part relationships, cache manager, keyboard shortcuts, headless UI smoke tests. **v0.2.6** adds the Aggregatrix 7-state preview, the full-screen Moonwell lab scene, and the auto-charge / half-heart HUD descriptions (115 assets, 62 audio).

---

## QA / Engineering

- `--selftest`: **PASS — 71 checks** (v1.3.1) — save round-trips, menu wiring, Ch2 cutscene auto-play / mid-save / handoff, Ch2 gate/airlock/sphere/ghost/Aggregatrix/auto-charge/half-heart, **Ch3 opening 12-page narration, 1A explore, whole-game Ch3 save round-trip, Prism Cannon → Mirror Bryssa → cutscene frame 620 → 5-page closing narration → Mission Complete → Ch4**, plus 8-scene Ch2 and 5-scene Ch3 audio renders + limiter.
- `tests/ch3_smoke.cpp`: **PASS — 3201 passed / 0 failed** (exit 0) — headless gate T0–T12 for the Chapter III remake; full critical path 1A→FINISHED in **12,071 frames** (budget 43,200) with **12 AUTO events**. Covers room contract, intro, every switch/tile/lock/key/chest, 1D skull ambush & Big Chest, 1N tile-gated chest, 2B lure-and-step, red-Eyegore immunity, Prism Cannon lock/chain/release, Mirror Bryssa phases/4 clones/5-hit kill, **Map/Compass dual reward, TAB/E/M, no-map toast, map-open freeze, 2F/dialogue gating, target priority, save v9 round-trips**, death/respawn.
- `tests/ch3_qa.cpp`: **196 in-engine frames, exit 0** — screenshot tour covering 40 room/puzzle states (all 21 rooms), 9 boss frames (Mirror Bryssa intro / three phases / laser / stagger / defeat), 18 cutscene frames (beats 0–6), 9 lock frames (0/30/60/90/119 + beam / impact / chain), 15 UI/prompt/trap frames, **93 affordance states** (idle / near / revealed / pressed / trap / door states / 1O dark→lit / 2B-2C neutral plates) and **12 map/compass frames** (map only / map+compass mid & late / frozen / HUD / wayfinder / ping / no-map toast / 2F no overlay); **180/180 checks**. Contact sheets: [`rooms`](art/readme/v1.3.1_ch3/rooms_contact.png) · [`boss`](art/readme/v1.3.1_ch3/boss_contact.png) · [`cutscene`](art/readme/v1.3.1_ch3/cutscene_contact.png) · [`lock`](art/readme/v1.3.1_ch3/lock_contact.png) · [`ui`](art/readme/v1.3.1_ch3/ui_contact.png) · [`affordance`](art/readme/v1.3.1_ch3/affordance_contact.png) · [`map`](art/readme/v1.3.1_ch3/map_contact.png); 196 PNGs in [`shots/`](art/readme/v1.3.1_ch3/shots/); manifest [`shot_manifest.txt`](art/readme/v1.3.1_ch3/shot_manifest.txt); full shot list + QA notes + regenerate steps in [`README.txt`](art/readme/v1.3.1_ch3/README.txt); before/after pairs + old-art baseline in [`before_upgrade/`](art/readme/v1.3.1_ch3/before_upgrade/).
- Independent audits: geometry/graph 1,182 + behaviour 175 + focused 19 checks (fidelity); **Map/Compass `map_audit` 48/48** (priority matrix, marks, path, in-room targets, 2B/2C neutrality); **52-probe art/collision matrix** + `before_upgrade/` 180-shot baseline; findings B1–B12 + V-A1–V-A20 documented in [`docs/CH3_EASTERN_PALACE_REMAKE.md`](docs/CH3_EASTERN_PALACE_REMAKE.md) §11, [`docs/CH3_ART_UPGRADE.md`](docs/CH3_ART_UPGRADE.md) §4.4.
- Ch I / Ch II / Ch IV regressions: all Ch2/Ch4 selftest checks pass; `--cutscene-qa` / `--cutscene-audio` / `tests/cutscene_audio_preview.cpp` unchanged; 34 node saves unchanged.
- Warnings: `make` (**default flags, same as release.sh**) = **0 warnings**; `-Wall -Wextra` = **10 warnings** total — **Ch3 art 0, Ch3 cinema 0**; 3 pre-existing Ch3 logic (`explore.inc:170/325`, `boss.inc:34`), 5 Ch2, 2 `game.h` (baseline old tree: 11).
- Icon pipeline: `art/icon/huntress/_pipeline/` — Edge headless render → Big Sur squircle mask → `iconutil` `.icns`; 10 representations verified.
- README art pipeline: `art/readme/` — real frames captured through the game's offscreen renderer; posters/hero drawn in HTML/SVG. Chapter III frames live in [`art/readme/v1.3.1_ch3/`](art/readme/v1.3.1_ch3/) (10 curated README shots + `contact_all_rooms.png` + 7 contact sheets + 196 full-size frames in `shots/` + `before_upgrade/` 180-shot old-art baseline + `before_after_*.png` + `perf_*.txt` + `README.txt` + `shot_manifest.txt`).
- **Release package**: `Huntress: Echoes from the Well ver1.3.1.app` / `.zip` (macOS 11+ arm64; 25,166,285 bytes, SHA-256 `a632849e…c47ac5`); the packaged app passes `--selftest`; tag `v1.3.1` (commit `886aaf7`) + zip asset uploaded to GitHub Releases and read back.
- **Save format v9** in v1.3.1 (v8 = Ch3 remake layout; v9 adds `hasMap/hasCompass/mapOpen`; Ch2 cutscene layout unchanged); **v8 and earlier saves are not compatible**. v1.2.30 used v4.

---

## Project Structure

```
├── README.md
├── DEVELOPMENT_LOG.md
├── CLAUDE.md
├── art/
│   ├── icon/huntress/          # app icon source + .icns + .ico + previews
│   ├── posters/                # pixel ship posters
│   └── readme/                 # README hero, posters, real shots
│       ├── v1.2.31/            # Chapter II ending-cutscene stills + storyboard
│       └── v1.3.1_ch3/         # Chapter III QA: 196 shots, 7 contact sheets, before/after, perf, README
├── docs/
│   ├── BUILD_WINDOWS.md                 # unofficial Windows source-build guide
│   ├── CH2_ENDING_CUTSCENE.md           # Ch2 pure-visual ending cutscene spec (v1.2.31)
│   ├── CH2_CUTSCENE_SCRIPT_DRAFT.md     # superseded story draft (historical reference)
│   ├── CH3_EASTERN_PALACE_REFERENCE.md  # ALttP Eastern Palace 1:1 reference + D1–D35 deviations
│   ├── CH3_EASTERN_PALACE_REMAKE.md     # Ch3 design / Prism Cannon / Mirror Bryssa / cutscene / audit
│   ├── CH3_MAP_COMPASS.md               # Palace Map/Compass: dual reward, TAB overlay, target priority, save v9
│   ├── CH3_ART_DIRECTION_AUDIT.md       # before-state art audit + 3渲2 target spec + preview reviews
│   ├── CH3_ART_UPGRADE.md               # after-state: collision grammar, cues, 2B/2C neutrality, perf, gates
│   ├── CH3_OPENING_NARRATION_DRAFT.md   # Ch3 opening 12 pages (unchanged in v1.3.0 / v1.3.1)
│   └── CH3_CH4_ROUGH_PLAN.md            # historical Ch3/Ch4 rough contract (Ch4 still current)
├── tests/
│   ├── ch3_smoke.cpp            # Ch3 headless gate T0–T12 (3201 checks, PASS)
│   ├── ch3_qa.cpp               # Ch3 screenshot tour (196 frames, 180 checks → 7 contact sheets)
│   ├── ch4_smoke.cpp            # Ch4 rough smoke test
│   ├── cutscene_audio_preview.cpp
│   └── cutscene_fx_preview.cpp
├── v1.0.0/                     # historical archive
└── v2.0.0/                     # current mainline (v1.3.1 released; previous public v1.2.30)
    ├── multiple code files/    # C++ source (49 headers + 2 ch3 .inc + main.cpp)
    │   ├── main.cpp  game.h
    │   ├── save_system.h  save_menu.h
    │   ├── ship_art.h  player.h  audio.h
    │   ├── ch1/  ch2/
    │   ├── ch3/  # Eastern Palace 1:1 remake: ch3_types/rooms/glass_palace(+explore/boss.inc)/art/paint/cinema/audio/map
    │   ├── ch4/  # Ch4 rough: ch4_nest.h
    │   └── ...
    ├── space_shooting ver1.2.20 single-file archive.cpp
    └── Release Version/
        ├── historical .app / .zip
        ├── Huntress: Echoes from the Well ver1.2.30.app + .zip   # previous public release
        └── Huntress: Echoes from the Well ver1.3.1.app + .zip    # current release
```

---

## License

MIT. Code, procedural art, BGM and SFX are authored in this repository. No third-party image assets are bundled with the game; fonts used by the README art pipeline are system macOS fonts, rasterized only into preview images.
