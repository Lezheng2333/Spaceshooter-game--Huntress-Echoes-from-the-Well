<p align="center">
  <img src="art/readme/hero.png" alt="HUNTRESS: ECHOES FROM THE WELL — constructivist key art" width="100%">
</p>

<h1 align="center">HUNTRESS: ECHOES FROM THE WELL</h1>

<p align="center">
  <b>A 2D vector space shooter about a white line that refuses to go out.</b><br>
  <sub>C++11 · SDL2 · 800×600 · procedural audio · cut-corner smoked-glass HUD</sub>
</p>

<p align="center">
  <a href="https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.2">
    <img src="https://img.shields.io/badge/Download-v1.3.2-C8322B?style=for-the-badge" alt="Download v1.3.2">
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
| **Chapter III** | 21-room **Eastern Palace** remake (ALttP 1:1) · **Prism Cannon** lock-on + auto-chain · **Mirror Bryssa** boss + 19 s cutscene · **1A great mirror** + **1B crystal bridge** redesign · **Palace Map (TAB) & Compass** · **“Cold Glass, Quiet Signal”** art & UI refresh |
| **Official binary** | macOS 11.0+ (native arm64 `.app`) · latest public release **v1.3.2** (2026-12-26) |
| **Windows** | **No official `.exe`** — build from source; see [docs/BUILD_WINDOWS.md](docs/BUILD_WINDOWS.md) |
| **Rendering** | SDL2 primitives, wireframe ships, CRT scanlines, cut-corner glass HUD |
| **Audio** | 100% procedural — synth BGM + synthesized SFX + bilingual voice-over |
| **Save system** | pause-save / load the exact frame / AUTO + SLOT 1–6 / free file browser · **v10** in v1.3.2 (`SAVE_GAME_VERSION = 10302`; hidden `.bak` backup + corrupt-save fallback) · v9 and older saves are incompatible |
| **Latest** | **v1.3.2** (public release, 2026-12-26) — **1A/1B redesign**, the **“Cold Glass, Quiet Signal”** whole-project UI / art refresh, and the 2026-12-26 robustness / accessibility / lock-graph / performance / audio pass — on top of v1.3.1's 3渲2 art upgrade + Palace Map/Compass, the 1.3.0 Eastern Palace 1:1 remake and the 1.2.31 Chapter II wingman + pure-visual ending cutscene. Previous release: [v1.3.1](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.1) |

---

## Screenshots / 游戏实际截图

> **v1.3.2 final art.** Every frame below is a real in-engine capture from the final v1.3.2 build — the “Cold Glass, Quiet Signal” art round. The full Chapter III tour is **235 frames / 513 checks / 0 failed** in [`art/readme/v1.3.2_ch3/`](art/readme/v1.3.2_ch3/); the new UI / Ch4 capture set is in [`art/readme/v1.3.2_ui/`](art/readme/v1.3.2_ui/). Shot lists, QA notes and perf: [`v1.3.2_ch3/README.txt`](art/readme/v1.3.2_ch3/README.txt) · [`shot_manifest.txt`](art/readme/v1.3.2_ch3/shot_manifest.txt) · [`v1.3.2_ui/README.txt`](art/readme/v1.3.2_ui/README.txt). The v1.3.1 set is kept as the historical baseline below.

<p align="center"><img src="art/readme/v1.3.2_ch3/contact_all_rooms.png" width="100%" alt="Chapter III v1.3.2 final art: all 21 chambers of the Eastern Palace remake"></p>
<p align="center"><sub><b>21 ROOMS — v1.3.2 final art</b> — 1F 1A–1P (no 1I) + 2F 2A–2F, the ALttP Eastern Palace rebuilt 1:1 as the Mirror Palace, in the Cold Glass palette (20 exploration rooms; 2F is the Mirror Bryssa boss hall)</sub></p>

<table>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/room_1A_mirror_near.png" width="100%" alt="1A — the empty hall and the giant central mirror"><br><sub><b>1A · THE THRESHOLD — THE GREAT MIRROR</b> · empty hall, the mirror as the one warm focus / 巨镜空厅</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/room_1A_mirror_done.png" width="100%" alt="1A — cracked mirror, emerald conduit, lit north door"><br><sub><b>1A · THE WAY IS LIT</b> · cracks only (no shatter), emerald conduit, north door pair 1 / 裂纹与原路</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/room_1B_crystal_one_full.png" width="100%" alt="1B — one Crystal-20 full, photons travelling to the heart"><br><sub><b>1B · THE GLASS BRIDGE</b> · one Crystal-20 full, photons run to Crystal-8 / 水晶桥</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/room_1B_core_split.png" width="100%" alt="1B — the heart Crystal-8 splits into eight pyramids"><br><sub><b>1B · THE HEART SPLITS</b> · Crystal-8 scatters into 8 pyramids to let you pass / 心脏分裂让路</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/room_1D_skulls.png" width="100%" alt="1D — mirror-skull ambush at the Big Chest"><br><sub><b>1D · THE HALL OF REFLECTION</b> · Big Key + skull ambush → Prism Cannon / 镜之大殿</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/room_1O_lit.png" width="100%" alt="1O — the Candlelit Dark, lit"><br><sub><b>1O · THE CANDLELIT DARK</b> · braziers lit, gilded key Eyegore / 烛暗厅</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/room_1N_drop.png" width="100%" alt="1N — the Big Key chest drops after stepping the guarded tile"><br><sub><b>1N · THE VAULT OF THE BIG KEY</b> · clear → step the tile → the chest falls / 大钥匙库</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/chain_lock.png" width="100%" alt="Prism Cannon chain lock"><br><sub><b>PRISM CANNON</b> · hold Shift 2.0 s → fire; a kill auto-locks the next target / 棱镜炮连锁锁定</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/lock_ready.png" width="100%" alt="Prism Cannon lock ready"><br><sub><b>2D TARGETING</b> · lock ring, target HP, 2.0 s charge / 锁定环与蓄力</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/boss_phase2_clones.png" width="100%" alt="Mirror Bryssa phase II — ECHO clones"><br><sub><b>MIRROR BRYSSA · II — ECHO</b> · her reflections join the fight / 镜之布莱萨</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/boss_phase3_laser.png" width="100%" alt="Mirror Bryssa phase III — mirror laser"><br><sub><b>MIRROR BRYSSA · III — SHADOW</b> · mirror-laser sweeps &amp; mirror-step / 镜光扫射</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/map_overlay_map_compass_late.png" width="100%" alt="Palace Map + Compass — 21-room overlay with target 2F"><br><sub><b>PALACE MAP + COMPASS</b> · TAB / M overlay — cold tactical glass, amber target, route &amp; locks / 宫殿地图与罗盘</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/cutscene_hand.png" width="100%" alt="Post-boss cutscene — Martha's hand reaches through the mirror"><br><sub><b>THE WHITE LINE</b> · 19 s cutscene — a hand reaches through / 镜中伸出的手</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ch3/cutscene_shatter.png" width="100%" alt="Cutscene — the mirror closes and shatters"><br><sub><b>THE MIRROR CLOSES</b> · Bryssa reaches; the mirror closes around her / 镜面合拢</sub></td>
  </tr>
</table>

<p align="center"><img src="art/readme/v1.3.2_ch3/scene_1a1b_contact.png" width="100%" alt="Chapter III 1A/1B final-art contact sheet — 1A mirror sequence and 1B crystal bridge"></p>
<p align="center"><sub><b>1A / 1B — final-art contact sheet</b> · the 582-frame mirror cinematic and the two-Crystal-20 → Crystal-8 bridge puzzle, start to finish</sub></p>

### Start page, menus & the new UI / 新 UI

<p align="center"><img src="art/readme/v1.3.2_ui/contact_ui_final.png" width="100%" alt="v1.3.2 Cold Glass UI — start, load, pause, options, narration, HUD and result screens"></p>
<p align="center"><sub><b>“COLD GLASS, QUIET SIGNAL” UI</b> — ink glass, cold steel hairlines, ice-white titles, amber focus / mint energy / cyan info / crimson danger; all screens and HUDs rebuilt on the shared <code>ui_style.h</code></sub></p>

<table>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ui/01_start.png" width="100%" alt="Huntress v1.3.2 start screen"><br><sub><b>START</b> · the new cold terminal title screen (<code>Ver 1.3.2</code>) / 开始页</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ui/22_narration_ch4.png" width="100%" alt="Chapter IV opening narration, Cold Glass styling"><br><sub><b>NARRATION</b> · Ch4 opening page, Cold Glass panel / 第四章开场旁白</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ui/15_slot_states.png" width="100%" alt="Save slots — BACKUP / old / newer / damaged states, two-line detail rows"><br><sub><b>SAVE SLOTS</b> · two-line rows; BACKUP / OLD / NEWER / DAMAGED fit inside the panel / 读档槽位</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ui/17_pause_history.png" width="100%" alt="Pause menu with dialogue history"><br><sub><b>PAUSE + HISTORY</b> · dialogue history with semantic speaker colours / 暂停与对话历史</sub></td>
  </tr>
</table>

### Chapter IV — THE NEST, final art

<table>
  <tr>
    <td width="33%"><img src="art/readme/v1.3.2_ui/ch4/sheet_campaign.png" width="100%" alt="Chapter IV campaign art sheet"><br><sub><b>CAMPAIGN</b> · throat, church, gate, well, escape / 巢穴流程</sub></td>
    <td width="33%"><img src="art/readme/v1.3.2_ui/ch4/sheet_bosses.png" width="100%" alt="Chapter IV boss art sheet"><br><sub><b>BOSSES</b> · Fornax, Chorus, Portcullis, Proliferatrix / 中 Boss</sub></td>
    <td width="33%"><img src="art/readme/v1.3.2_ui/ch4/sheet_end.png" width="100%" alt="Chapter IV ending art sheet"><br><sub><b>WELL &amp; ENDING</b> · rings, shatter, rescue, escape, dawn / 井壳与结尾</sub></td>
  </tr>
</table>

<table>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ui/ingame/08_ch3_explore.png" width="100%" alt="Chapter III exploration — final in-game frame"><br><sub><b>CH3 · EXPLORE</b> · final in-game capture / 第三章实机</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ui/ingame/08b_ch3_cutscene.png" width="100%" alt="Chapter III ending cutscene — final in-game frame"><br><sub><b>CH3 · CUTSCENE</b> · final in-game capture / 第三章过场</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ui/ingame/05_aggregatrix_final.png" width="100%" alt="Chapter II Aggregatrix boss — final in-game frame"><br><sub><b>CH2 · AGGREGATRIX</b> · cold HP bar + final HUD / 聚合母体</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ui/ingame/09_ch4_zone1.png" width="100%" alt="Chapter IV zone 1 — final in-game frame"><br><sub><b>CH4 · ZONE 1</b> · the Throat / 巢穴第一段</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ui/ingame/09b_ch4_boss1.png" width="100%" alt="Chapter IV Fornax boss — final in-game frame"><br><sub><b>CH4 · FORNAX</b> · first mid-boss / 熔炉</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ui/ingame/09c_ch4_well.png" width="100%" alt="Chapter IV well boss — final in-game frame"><br><sub><b>CH4 · THE WELL</b> · shell boss / 井壳</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="art/readme/v1.3.2_ui/ingame/09d_ch4_complete.png" width="100%" alt="Chapter IV complete screen"><br><sub><b>CH4 · COMPLETE</b> · MISSION COMPLETE / 第四章结算</sub></td>
    <td width="50%"><img src="art/readme/v1.3.2_ui/ingame/08c_ch3_complete.png" width="100%" alt="Chapter III complete screen"><br><sub><b>CH3 · COMPLETE</b> · MISSION COMPLETE / 第三章结算</sub></td>
  </tr>
</table>

<details>
<summary><b>Full capture-set index — every contact sheet, curated frame and the complete v1.3.2 shoot</b></summary>

**Chapter III final art — [`art/readme/v1.3.2_ch3/`](art/readme/v1.3.2_ch3/)** (235 PNG in [`shots/`](art/readme/v1.3.2_ch3/shots/) · 513 checks · manifest [`shot_manifest.txt`](art/readme/v1.3.2_ch3/shot_manifest.txt) · notes [`README.txt`](art/readme/v1.3.2_ch3/README.txt)):
[`contact_all_rooms.png`](art/readme/v1.3.2_ch3/contact_all_rooms.png) · [`rooms_contact.png`](art/readme/v1.3.2_ch3/rooms_contact.png) · [`scene_1a1b_contact.png`](art/readme/v1.3.2_ch3/scene_1a1b_contact.png) · [`boss_contact.png`](art/readme/v1.3.2_ch3/boss_contact.png) · [`cutscene_contact.png`](art/readme/v1.3.2_ch3/cutscene_contact.png) · [`map_contact.png`](art/readme/v1.3.2_ch3/map_contact.png) · [`ui_contact.png`](art/readme/v1.3.2_ch3/ui_contact.png) · [`affordance_contact.png`](art/readme/v1.3.2_ch3/affordance_contact.png) · [`lock_contact.png`](art/readme/v1.3.2_ch3/lock_contact.png) · [`before_after_art.png`](art/readme/v1.3.2_ch3/before_after_art.png) (pre-Cold-Glass → final, same frames) · [`cutscene_sheet.png`](art/readme/v1.3.2_ch3/cutscene_sheet.png) · [`perf_compare.txt`](art/readme/v1.3.2_ch3/perf_compare.txt) · [`perf_v1.3.2_run1.txt`](art/readme/v1.3.2_ch3/perf_v1.3.2_run1.txt) / [`run2`](art/readme/v1.3.2_ch3/perf_v1.3.2_run2.txt) / [`run3`](art/readme/v1.3.2_ch3/perf_v1.3.2_run3.txt) · [`make_contact_sheets.py`](art/readme/v1.3.2_ch3/make_contact_sheets.py)

**UI / Chapter IV — [`art/readme/v1.3.2_ui/`](art/readme/v1.3.2_ui/)**:
[`contact_ui_final.png`](art/readme/v1.3.2_ui/contact_ui_final.png) · screens [`01_start.png`](art/readme/v1.3.2_ui/01_start.png) · [`02_load_slots.png`](art/readme/v1.3.2_ui/02_load_slots.png) · [`03_pause_menu.png`](art/readme/v1.3.2_ui/03_pause_menu.png) · [`04_save_slots.png`](art/readme/v1.3.2_ui/04_save_slots.png) · [`05_file_browser.png`](art/readme/v1.3.2_ui/05_file_browser.png) · [`06_autosave_failed.png`](art/readme/v1.3.2_ui/06_autosave_failed.png) · [`07_game_saved.png`](art/readme/v1.3.2_ui/07_game_saved.png) · [`08_saved_toast_pause.png`](art/readme/v1.3.2_ui/08_saved_toast_pause.png) · [`09_options.png`](art/readme/v1.3.2_ui/09_options.png) · [`10_chapter.png`](art/readme/v1.3.2_ui/10_chapter.png) · [`11_narration.png`](art/readme/v1.3.2_ui/11_narration.png) · [`12_gameover.png`](art/readme/v1.3.2_ui/12_gameover.png) · [`13_mission_complete.png`](art/readme/v1.3.2_ui/13_mission_complete.png) · [`14_sound.png`](art/readme/v1.3.2_ui/14_sound.png) · [`15_slot_states.png`](art/readme/v1.3.2_ui/15_slot_states.png) · [`16_slot_confirm.png`](art/readme/v1.3.2_ui/16_slot_confirm.png) · [`17_pause_history.png`](art/readme/v1.3.2_ui/17_pause_history.png) · [`18_ch1_hud.png`](art/readme/v1.3.2_ui/18_ch1_hud.png) · [`19_ch2_hud.png`](art/readme/v1.3.2_ui/19_ch2_hud.png) · [`20_ch2_dialogue.png`](art/readme/v1.3.2_ui/20_ch2_dialogue.png) · [`21_countdown.png`](art/readme/v1.3.2_ui/21_countdown.png) · [`22_narration_ch4.png`](art/readme/v1.3.2_ui/22_narration_ch4.png)
· Ch4 sheets [`ch4/sheet_campaign.png`](art/readme/v1.3.2_ui/ch4/sheet_campaign.png) · [`ch4/sheet_bosses.png`](art/readme/v1.3.2_ui/ch4/sheet_bosses.png) · [`ch4/sheet_end.png`](art/readme/v1.3.2_ui/ch4/sheet_end.png) (27 `ch4_final` frames in [`ch4/`](art/readme/v1.3.2_ui/ch4/))
· in-game [`ingame/05_aggregatrix_final.png`](art/readme/v1.3.2_ui/ingame/05_aggregatrix_final.png) · [`08_ch3_explore.png`](art/readme/v1.3.2_ui/ingame/08_ch3_explore.png) · [`08b_ch3_cutscene.png`](art/readme/v1.3.2_ui/ingame/08b_ch3_cutscene.png) · [`08c_ch3_complete.png`](art/readme/v1.3.2_ui/ingame/08c_ch3_complete.png) · [`09_ch4_zone1.png`](art/readme/v1.3.2_ui/ingame/09_ch4_zone1.png) · [`09b_ch4_boss1.png`](art/readme/v1.3.2_ui/ingame/09b_ch4_boss1.png) · [`09c_ch4_well.png`](art/readme/v1.3.2_ui/ingame/09c_ch4_well.png) · [`09d_ch4_complete.png`](art/readme/v1.3.2_ui/ingame/09d_ch4_complete.png) · [`before_after_ui.png`](art/readme/v1.3.2_ui/before_after_ui.png) (9 same-screen old→new pairs) · [`README.txt`](art/readme/v1.3.2_ui/README.txt)

</details>

<p align="center"><img src="art/readme/v1.3.2_ch3/cutscene_sheet.png" width="72%" alt="Chapter III ending cutscene sheet — six beats from dissolve to afterglow"></p>
<p align="center"><sub><b>19 s ENDING CUTSCENE — final art</b> · cold black-glass hall, silver cracks, ivory hand and white line; six subtitle lines and the timeline unchanged</sub></p>

> All shots are real in-game frames captured through the game's own headless render path (`tests/ch3_qa.cpp`, `--selftest` dump, and the Ch4 capture harness), not screen recordings. The game applies a subtle CRT overlay in play. Full Chapter III QA: **235 frames / 513 checks / 0 failed**; the earlier v1.3.1 capture set (`art/readme/v1.3.1_ch3/`, 196 frames / 180 checks) is kept only as a historical baseline.

<details>
<summary><b>Historical baseline — v1.3.1 Chapter III capture set</b></summary>

[`art/readme/v1.3.1_ch3/`](art/readme/v1.3.1_ch3/) holds the v1.3.1 release captures (before the 1A/1B redesign and the Cold Glass art round): **196 real in-engine frames / 180 checks**, 7 contact sheets, `before_upgrade/` (180-shot old-art baseline) and before/after pairs. They describe the v1.3.1 state and are no longer the current look.

</details>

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

**v1.3.2** ships with the **full-bleed** version of the hand-drawn app icon introduced in v1.2.29 and finalized for v1.2.30: **02 “ECHO ARRAY”**.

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

## What's New / 最近更新 — v1.3.2 (released 2026-12-26)

> **Release status**: **v1.3.2** is the latest public release (2026-12-26). Save format **v10** (`SAVE_GAME_VERSION = 10302`); **v9 and older saves are incompatible**. Previous release: [v1.3.1](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.1) (2026-12-15, save v9).

**Ver 1.3.2 — 1A/1B Redesign + “Cold Glass, Quiet Signal” UI/Art Refresh**

### Chapter III — 1A the great mirror + 1B the crystal bridge (save v10, 2026-12-17)

- **1A · THE THRESHOLD — empty hall + giant central mirror.** Every old 1A prop (pots, hidden switch, trainer wreck, ledge-gap arches, side mirrors, statues, mosaic, chandelier) is **removed**; the player spawns at the bottom (400,508). A huge mirror occupies the centre (visual 288×200 at 400,238; solid frame 262..538 × 146..330). Walk to its front — **prompt, world cue and trigger all share the same r96 radius** (400,380; `(400,481)` shows nothing, `(400,470)` shows cue + triggers) — and press **Shift** (a press edge; no cannon needed): Bryssa auto-retreats to the viewing spot (400,430) and a **~9.7 s / 582-frame** cinematic plays — her coloured reflection darkens to a black silhouette over **5 s** → the silhouette opens **red eyes** → it **punches the glass**: a **radial crack web** spreads from the impact point while the mirror **does not shatter** (no hole) → the black figure dives into the mirror's depths → a **green braided energy cable** runs from the mirror's back to the **north door**, lighting it and unlocking pair 1 (`THE WAY IS LIT`; autosave). The mirror keeps its cracks and a faint reflection; Shift no longer replays it (`THE MIRROR IS CRACKED`, at r96 + front zone). Movement, shooting, doors, E, puzzles and TAB are frozen during the cinematic; held-E edges after load/resume/room entry are suppressed (`suppressHeldInput`) so no phantom interaction fires. The 12-page opening narration and the 3-line wake-up dialogue are **unchanged** (the narration still says “wreck of her trainer” as text; the `drawIntro` visuals now show the mirror-lit empty hall). Reusable `Ch3Mirror` / `Ch3MirrorSystem` (`ch3_mirror.h`) power both this event mirror and 1B's wall mirrors.
- **1B · THE GLASS BRIDGE — no enemies; two `水晶20` → one `水晶8`.** All Popos, chandeliers, old statues/plate are **removed**; the abyss is **restored to the v1.3.1 void look** — deep violet/cyan void with stars, mist and floating glass shards, raised rim/inner walls, and broken-glass sawtooth teeth along the top/bottom rims; only the sawtooth placement is optimized (evenly spaced, aligned to the rim, clipped to each pit span, clear of the bridge opening, bollards and corners). Two upper wall mirrors (170,160 / 630,160) are **functional**: approaching them reflects Bryssa. Two dim **Crystal-20 icosahedra** sit at (140,460) / (660,460); a blocking **Crystal-8 octahedron** sits mid-bridge at (400,320) (hit radius 30 / solid radius 26). **Space** bullets charge each Crystal-20: **20 hits each**, each hit sends a green **photon** down its pipe (14f) to Crystal-8 (+1/40; a full 20-hit crystal = 50%); crystals brighten as they charge and lock when full. **Stop firing for 42f** or switch to the other crystal → the neglected one drains in **24f** (`ENERGY RECALLED`; photons retreat; progress resets; FULL crystals never decay); world cues hide while a crystal is FULL or DRAINING. Hitting the un-split heart shows a tri-state message — `FEED THE OUTER CRYSTALS` / `THE HEART FEEDS THE SPAN` / `THE HEART IS AWAKE` (no `THE HEART IS SEALED`). With both at 20/20 and all photons arrived, Crystal-8 **awakens**: slow **uneven** 8-segment Bezier spin (480f/rev) → **fast** spin (96f/rev) when you come within **R1=150** → at **R2=88** it **splits into 8 triangular pyramids** and scatters to let you pass (recombines in 26f after you leave R2, fast spin; slow again outside R1). A **72f conduit** then lights the north door (pair 2). Autosaves at each Crystal-20 full, heart full, and door lit; leaving 1B clears partial progress (FULL / awakened persist). **`THE SPAN IS WAKING`** — during the 72f crystal-8→north-door fill the door label/prompt switches from `FEED BOTH CRYSTALS TO WAKE THE SPAN` to `THE SPAN IS WAKING`, then hides and the door lights emerald. `Ch3CrystalPuzzle` lives in `ch3_crystal.h`.
- **Doors, map, saves.** Pair 1/2 remain `DL_SEALED` + `openLocks` bits, so the Map/Compass graph and target priority are unchanged; 1A `cleared` = mirror done, 1B `cleared` = heart full. **Save v10 / `SAVE_GAME_VERSION=10302`** appends `mirrors`/`crystals` after `rooms`; **v9 and older saves are incompatible** → `--mknodes` regenerated all **35** node saves (`n35` also verifies `MIRROR_IDLE`, crystals 0/0, heart not awake / door unlit). **15 new SFX** (mirror activate/eyes/punch/shadow/conduit-start/conduit-done + crystal hit/full/locked/drain/photon-arrive/awaken/spin-up/split/reform). Design spec: [`docs/CH3_1A_1B_REDESIGN.md`](docs/CH3_1A_1B_REDESIGN.md).

### “Cold Glass, Quiet Signal” / 冷玻璃 · 静信号 — whole-project UI / art refresh (2026-12-26)

The final art round: **Chapter III** stops being a rose-gold jewel box and returns to Chapter II's cold deep-space register — **black glass + cold pewter/silver + ice cyan, with warm champagne only on the one thing that matters** — while keeping the palace's arches, mirror frames, pillars and chandeliers in cold linework. **No gameplay, collision, timeline, RNG, save layout, audio trigger, input, prompt text or subtitle changed.**

- **Semantic palette, enforced everywhere.** **AMBER/GOLD** = interactive / ready / collectible / focus (chests, keys and keyholes, levers/switches, braziers, breakable-urn tells, plates, the event mirror and crystals, pickups, world keycaps, HUD keys/shards, menu selection, map target/current/path). **FRAME/SILVER/STEEL/CYAN** = structure / walkable / non-interactive decor (frames, arches, columns, chandeliers, statues, banners, wall mirrors, altars, mosaics, floor patterns). **EMERALD/MINT** = solved / charged / awakened energy (1A/1B cables, crystals, lit doors). **CRIMSON** = danger / trap / immune / enemy fire. **VIOLET** = mirror / echo / one-way. Warm gold is no longer used on non-interactive decoration.
- **Chapter III exploration + 1A/1B + 2F boss/cutscene + HUD/map** all restyled (`ch3_art.h`, `ch3_paint.h`, `ch3_scenes_1a1b.h`, `ch3_cinema.h`, `ch3_map.h`): quieter backdrops, 30–40% fewer rings/layers, bloom ×0.62, star sparkle ×0.58, new `glowKey()`/`starKey()` for focal beats; 2F arena cut to cold pewter/ink, restrained phase moods (P0 ice-cyan, P1 violet/steel, P2 controlled crimson/ink), re-coloured bullets/telegraphs/boss bar; the 19 s cutscene re-paletted to black glass + silver cracks with warm ivory only on the hands, white line and afterglow — **timings, camera, all six subtitles and audio unchanged**. The map becomes cold tactical glass with a **3-row scale-2 legend**; the **`[YOU]` chip moves into the tile header row** (fixes the P1 overlap); 1J/1N room toasts are suppressed; interactive prompts are amber, status prompts cold.
- **Whole-project UI — new `ui_style.h` (231 lines).** Ink-glass / cut-corner panels, cold steel hairlines, ice-white titles, amber selection, mint enabled/success/energy, cyan info, crimson danger. Restyled: start screen, chapter select, load/save slots, file browser, pause + dialogue history, options, sound, narration, dialogue, countdown, game over, mission complete, Ch1/Ch2/Ch4 HUDs and the Ch2 Aggregatrix HP bar (`ui.h`, `save_menu.h`, `narration.h`, `dialogue.h`, `ch2_hud.h`, `ch2_boss.h`, `ch4_nest.h`, `game.h`).
- **Two long-standing UI bugs fixed.** **Load-row overflow**: the slot detail column is now two lines (chapter/segment + SCORE + HP; version + date/time, `fit(43)`); the longest line ends at **x=725** (row 748 / panel 758) and `BACKUP`, `OLD SAVE (v9) - INCOMPATIBLE`, `NEWER SAVE (v11) - UPDATE GAME`, `DAMAGED - CHECKSUM` all fit. **Pause ghost floats**: `suppressWorldFloats()` hides world-layer `FloatingText` behind pause/game-over/modal scrims (`AUTOSAVE FAILED` and `LEVEL UP!` ghosts are gone).
- **Chapter IV — full art pass** (`ch4_nest.h`): layered obsidian/maroon cavity, gothic church, steel blast-gate, violet-navy well, steel escape, cold dawn ending; re-drawn player/wingmen/enemies/bullets and Fornax / Chorus / Portcullis / Proliferatrix / Well / Rescue / Exit. Flash formulas, `REDUCE SHAKE/FLASH`, hitboxes, timings and RNG are unchanged; `drawRescue`/`drawFinalFlash` now blend correctly (`ArtFX::BlendGuard`) so RESCUE is translucent and FINISHED respects reduce-flash.
- **Measured before → after** (same-frame averages, `/tmp/huntress_2026-12-26_qa/metrics_compare.txt`): rooms 1C–2F **lum 37.75→23.81, warm 6.64→1.30%, edge 11.15→7.19, hiEdge 15.20→9.18**; 1A **lum 34.99→23.43, edge 10.23→6.78**; 1B **lum 38.95→28.78, edge 12.34→8.52**; boss **lum 43.28→29.00, edge 12.89→7.76, hiEdge 17.16→10.61**; cutscene **warm 10.34→0.06%, gold 1.91→0.02%, edge 5.77→3.45, hiEdge 7.15→3.78**; map **warm 5.29→0.93%, hiSat 63.62→40.21, edge 11.66→8.99**; in-room UI **warm 7.24→1.34%, edge 12.28→8.05**. Chapter II reference: lab lum 16.7 / edge 3.8, gate 17.7 / 3.8, Aggregatrix 19.5 / 5.4, ending aftermath 19.7 / 3.2.
- **Capture evidence refreshed to final art.** `ch3_qa --all` **235 shots / 513 checks / 0 failed** → [`art/readme/v1.3.2_ch3/`](art/readme/v1.3.2_ch3/) (9 contact sheets, 235 frames, `before_after_art.png`, perf runs); new UI/Ch4 set → [`art/readme/v1.3.2_ui/`](art/readme/v1.3.2_ui/) (22 screens, Ch4 sheets, in-game frames). An independent art audit (2nd pass) passed areas A–H with no P0; the single P1 (map `[YOU]` chip border) was fixed, residual P2s are documented in `DEVELOPMENT_LOG.md`.
- **Frozen walkthrough DOCX.** [`docs/第三章镜宫流程_大白话.docx`](docs/第三章镜宫流程_大白话.docx) is **frozen read-only** (`chmod 444`, sha256 `b4754570…ba54ec`) and reflects the **2026-12-26 pre-Cold-Glass** capture/text. Its flow and content remain valid for 1A/1B and save v10; the final-art QA is in [`art/readme/v1.3.2_ch3/`](art/readme/v1.3.2_ch3/). **Do not rebuild it** — `build_docx.py` refuses to overwrite by default.

### 2026-12-26 robustness, accessibility, lock-graph, performance & audio

- **Save robustness (layout still v10).** Saves are written atomically through a dot-prefixed temp file + `fsync`, the previous good save is rotated to a hidden `.bak` sidecar, and the new file is renamed into place; when the primary save is missing or corrupt, loading (and the slot list) falls back to `.bak` with a `BACKUP` slot label and a `LOADED FROM BACKUP` toast. The payload must be consumed exactly (truncated / trailing bytes are rejected), a failed load or write never leaves half-loaded state, and slot errors give explicit reasons (`OLD SAVE (v9) - INCOMPATIBLE`, `NEWER SAVE (v11) - UPDATE GAME`, `DAMAGED - CHECKSUM`, …); old-version slots refuse to load without a doomed `LOAD ANYWAY`. AUTO write failures are visible (`AUTOSAVE FAILED` HUD float + pause-page warning) and retried at the next safe boundary; saving holds `GAME SAVED` for 54 frames / shows a pause toast. `--mknodes` cleans sidecars and leaves no `.bak` in `saves/`. `settings.dat` is now v2 (`reduce_shake` / `reduce_flash`; v1 files load as OFF).
- **Accessibility / comfort — OPTIONS.** The OPTIONS page is now five rows — `AIM ASSIST` · `VOICE LANG` · **`REDUCE SHAKE`** · **`REDUCE FLASH`** · `SOUND`. Both accessibility switches default **OFF**, persist in `settings.dat`, and only scale **visual** shake amplitude / flash alpha (Ch3 1A/1B/2F, Ch4, Ch2 boss & ending cutscene; whole-screen Ch1/Ch2 boss shake zeroed). Timelines, event frames, collisions, damage, drops, audio and save data are unchanged; default-OFF QA renders are pixel-identical.
- **Lock-graph softlock gate.** New standalone headless test `tests/ch3_lock_graph.cpp` — **1,295 checks / 0 errors** (static 734 + geometry 550 + state 11), **39,600 reachable states / 91 goal states / 0 dead ends / shortest route 25**, 9/9 mutation self-checks; it reads the real `ch3_rooms.h` door/lock data + mirror/crystal constants and adds an automated proof alongside the real-input `ch3_smoke` route (WARN: 2D can be entered without the Prism Cannon in 299 states — reversible and not a softlock).
- **2F cutscene performance (P1–P4).** Opaque fills in `ch3_cinema.h` now use `SDL_BLENDMODE_NONE`; a new **Ch3-only** `ArtFX::fillPolyFast` (used by Ch3's `fillPoly`/`polyA`; opaque → `NONE` + 1-px span emulation) is used for Ch3 drawing while the **original `ArtFX::fillPoly` is restored to baseline**, so Ch1/Ch2/Ch4 pixels are unchanged (**all 62 `--cutscene-qa` frames are byte-identical**); two redundant full-frame fills were removed and the Ch3 cutscene uses a pre-baked vignette (`vignetteBaked`). Pixel diff vs before is ≤1 LSB only in the Ch3 cutscene vignette zone; timings, camera and subtitles are unchanged. **Final perf** (clean `-O1`, 3 runs, 22 scenarios): **all avg 4.41–9.81 ms, all p95 4.64–10.09 ms** (none >12 ms); `2F_cutscene_500` **9.53 / 9.56 / 9.81**; `map_overlay_2B` **8.92 / 8.91 / 9.09**; `2F_boss_p3` **5.98 / 5.99 / 6.21**; 1A **5.68–6.02** (idle 5.68–5.79); 1B crystals **7.76–7.77**, heart **8.26–8.61**. Default-flag QA: 2F cutscene 9.88, map 9.39, 1A 5.88, 1B heart 9.11; Ch4 self-test 1.79–2.69 ms.
- **Ch2 / Ch4 / audio fixes.** (a) Ch2 ending `warpLens` no longer applies screen shake twice (background and actors shake exactly 1×; lens centre follows the source-frame black hole; `cameraAt()` unchanged; 62/62 cutscene frames byte-identical); (b) Ch4 `drawScreenFx` now consumes `flashTimer` (ring break 20 / shell shatter 40, same formula as `drawFinalFlash`; `ch4_smoke` 9 → 15 checks); (c) 10 gameplay SFX get deterministic 3-take variants (±0.5 semitone / ±1.5 dB; all cutscene SFX excluded, so the `--cutscene-audio` WAV SHA-256 is unchanged `efd37a24…932d`), and voice ducking uses a smoothed envelope (attack 10 ms / 90% release 380 ms); (d) pause submenus (OPTIONS / SOUND / SAVE / LOAD) keep the BGM clock continuous (`pausedSubmenu`) and `startJustEntered` absorbs held ENTER when returning to the title; (e) 1A prompt/cue/trigger unified on r96 (`mirrorPromptVisible()`); 1B un-split-heart tri-state; `interactWas` is non-saved and `suppressHeldInput()` covers load / countdown / room entry / 1A freeze / death.
- **Final gates (final code):** `make -B` exit 0, **0 warnings**; `-Wall -Wextra` **10** (same split as baseline; 0 in new/restyled Ch3 art, 1A/1B, cinema, HUD/map, UI and Ch4); `--selftest` **94/0**; `ch3_smoke` **6076/0** (13,553 frames / 17 AUTO); `ch3_lock_graph` **1,295/0**; `ch4_smoke` **15/0**; `save_system_test` **122/0**; `audio_sfx_variation` **69/0**; `accessibility_test` **78/0**; `ch3_qa --all` **235/513/0**; `--cutscene-qa` **62/62 byte-identical**; `--cutscene-audio` 4680 frames / 78.0 s, WAV sha256 `efd37a249d94b5cfb6928149acb4b8c005f29dadaa971803d2ac03654f51932d`; `--mknodes` **35/35 + reload 35**. Details in [QA / Engineering](#qa--engineering).

### Previous release — v1.3.1 (released 2026-12-15): Chapter III “3渲2” art upgrade + Palace Map & Compass

**Ver 1.3.1 — Chapter III: “3渲2” art upgrade + Palace Map & Compass (released 2026-12-15)** — save v9, `SAVE_GAME_VERSION = 10301`; the 1A/1B redesign and Cold Glass art round are **not** part of v1.3.1.

#### Chapter III — “3渲2” diorama art upgrade

- **“3渲2” 3D-diorama art upgrade** — every solid now extrudes inside its collision footprint (top/front faces, bevels, cast shadow + AO), while non-solids read as floor mirror pools, spectral echoes, suspended reliquaries, flush relief or true overhead; amber/gold = interactive/ready, cyan/silver = structure/walkable, crimson = hazard/trap/immune, violet = echo/one-way; in-world `[E]`/`[SPACE]`/`[STEP]` keycap badges + purpose prompts; 1O 0-lit readability improved; 2F boss arena + cutscene reworked (WARNING lane vs ACTIVE beam, foreground parallax); **zero collision changes**. Before-state audit: [`docs/CH3_ART_DIRECTION_AUDIT.md`](docs/CH3_ART_DIRECTION_AUDIT.md); after-state record: [`docs/CH3_ART_UPGRADE.md`](docs/CH3_ART_UPGRADE.md).
- **Interaction cues / readability** — chests now state what they give (`ENERGY SHARD` / `PALACE MAP + SHARD` / `COMPASS + SHARD` / `PRISM CANNON` / `BIG KEY`); hidden-switch and key urns have subtle gold rune/keyhole tells; the 1O key bearer carries a floating gold key + `KEY BEARER`; 1D's locked Big Chest reads unmistakably locked (`BIG KEY REQUIRED`, rose lock; no `E` keycap) until the skulls are cleared; 2B/2C candidate plates stay strictly neutral (D33) and never get a map/compass hint; 1O stays readable with 0 braziers lit.
- **2F boss + cutscene** — the 2F arena is now a 3D black-glass hall with side-wall knight niches and foreground parallax; WARNING is an amber dashed lane + countdown, ACTIVE is a white-violet prism beam with scorch marks; attack-name pills (`MIRROR FAN`, `SHARD RING`, …) draw above bullets/beams; the 19 s cutscene is re-staged in 3D (HUD / timings / subtitles unchanged).

#### Chapter III — Palace Map (1G) & Compass (1K) restored (D35)

- **Palace Map (1G) & Compass (1K) — original items restored (D35)** — **1G = Palace Map + Shard 1**, **1K = Compass + Shard 2** (dual reward: keeps the 4-shard economy and the old 4/4 resonance intact). **TAB / M** opens a 21-room map overlay (visited/current rooms, all 27 door locks: open / small key / big key / sealed / one-way / ambush / boss; `E` closes; exploration only; gameplay is frozen while open). **Without the Map**, `TAB` shows `NO MAP - CHART ROOM HOLDS IT`. The Compass adds an objective priority (1G Map → 1K Compass → key sources only while `smallKeys <` unopened key doors → 1N Big Key → 1D Prism Cannon → 1C Shard 0 → 1P Shard 3 → 2F boss), top-band target chip, room-level in-world wayfinder, room ping toast, and the map's target/path/compass-rose layer. Save **v9** adds `hasMap/hasCompass/mapOpen`. Details: [`docs/CH3_MAP_COMPASS.md`](docs/CH3_MAP_COMPASS.md).
- **2B / 2C trial-and-error kept** — candidate floor plates look neutral until stepped; hints are soft (“One of them opens the way.” / “One glyph is true.”); sealed doors say “THE TRUE TILE/GLYPH OPENS THE WAY”; the Map/Compass never target or mark a candidate plate.

#### Compatibility & QA (v1.3.1)

- **Save format v9** (`SAVE_FORMAT_VERSION = 9`, `SAVE_GAME_VERSION = 10301`). v8 and earlier saves are **not compatible** (v8 = Ch3 remake layout; v9 adds `hasMap/hasCompass/mapOpen`); all **35** node saves cover Ch I–III — **`n35_ch3_start.sav` = Chapter III · 迷宫门口**. Load it via **LOAD GAME → BROWSE FILE…**, or copy it to `slotN.sav` to pin it in a slot.
- **`--selftest`: PASS (71 checks)**; **`tests/ch3_smoke.cpp`: PASS — 3201 passed / 0 failed** (T0–T12; full route 12,071 frames / 12 AUTO); **`tests/ch3_qa.cpp`: PASS — 196 real in-engine frames, 180/180 checks** (7 contact sheets + `before_upgrade/` 180-shot old-art baseline); artifacts in [`art/readme/v1.3.1_ch3/`](art/readme/v1.3.1_ch3/).
- **Performance** (default `-O0`): exploration/boss **6.28–10.76 ms** (all <12 ms); frozen-gameplay Map overlay **11.07 ms avg / 11.35 p95 → PASS**; the only over-budget scenario was the non-action cutscene hand/reach beat (**13.93 ms**, whole-cutscene average 11.45 ms) — fixed in v1.3.2.
- **Packaged & verified** — `Huntress: Echoes from the Well ver1.3.1.app` / `.zip` (25,166,285 bytes, SHA-256 `a632849e…c47ac5`; tag `v1.3.1` → commit `886aaf7`); as of v1.3.2 this is the **previous** release.
- **Docs** — room-by-room reference + deviations: [`docs/CH3_EASTERN_PALACE_REFERENCE.md`](docs/CH3_EASTERN_PALACE_REFERENCE.md); design, boss/cutscene spec & audit: [`docs/CH3_EASTERN_PALACE_REMAKE.md`](docs/CH3_EASTERN_PALACE_REMAKE.md); Map/Compass: [`docs/CH3_MAP_COMPASS.md`](docs/CH3_MAP_COMPASS.md); art audit: [`docs/CH3_ART_DIRECTION_AUDIT.md`](docs/CH3_ART_DIRECTION_AUDIT.md) · [`docs/CH3_ART_UPGRADE.md`](docs/CH3_ART_UPGRADE.md). **Chinese illustrated walkthrough**: [`docs/第三章镜宫流程_大白话.docx`](docs/第三章镜宫流程_大白话.docx) (frozen 2026-12-26; see the freeze note above) and its TXT source [`docs/第三章镜宫流程_大白话.txt`](docs/第三章镜宫流程_大白话.txt); map/asset scripts in `art/readme/ch3_walkthrough/`.
- Known deliberate translations: 1A's side exits are dead-end broken ledges; 1H's pushable blocks are omitted; 1L's entry stays passable; 1O's two exits map to W/E doors; 1C's rolling orbs run across two lanes + a giant; 1D's two levels are abstracted at y=205/405 with 6 pots/2 switches; 1N's Big Key chest drops on the guarded centre tile; 2B has 3 Eyegores on 4 tiles; 2C's true glyph is NW (source ambiguity noted in the reference); Bubbles scatter on room clear. Full list: reference doc §9. (1A/1B are superseded by the v1.3.2 1A/1B redesign.)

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
- **Save v7** at that time (v8 → 1.3.0, v9 → 1.3.1, v10 → 1.3.2); `C2_ENDED` stays black with MISSION COMPLETE; Chapter IV rough (`Ch4Nest`) also landed in this cycle and remains playable.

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
| **Space / 空格** | Basic fire — pulse bullets in Ch I–II, clumsy pulse pistol in Ch III (no lock-on); in **1B** it charges the Crystal-20s / 基础射击 |
| **E** | **Chapter III:** interact — open chests, claim the dropped Big Key chest; closes the map overlay / 第三章：互动·开箱；关闭地图 |
| **TAB / M** | **Chapter III:** open/close the **Palace Map** overlay (after taking the Map in 1G; `E` also closes; exploration only; refused during the 1A mirror cinematic) / 第三章：打开/关闭宫殿地图 |
| **Shift** | **Ch I / Ch II:** Pulse shockwave (after absorbing a skill orb) · **Ch III:** **Prism Cannon** — hold to lock a target, 2.0 s → fire; kill + keep holding → auto-lock the next target · **1A:** at the great mirror's front (400,380), a **press** starts the 582-frame mirror cinematic (input frozen; no cannon needed) / 第二章脉冲冲击波 · 第三章棱镜炮锁定 · 1A 巨镜互动 |
| **Esc** | Pause / 暂停 |
| **F2** | CRT scanline overlay on/off / CRT 扫描线开关 |
| **OPTIONS** (pause / main menu) | Aim assist · voice language · **`REDUCE SHAKE`** · **`REDUCE FLASH`** · sound/EQ. The two accessibility switches default **OFF** and only soften on-screen shake / white flashes (no gameplay, timing, collision, save or audio change) / 无障碍：减少震动 / 减少闪屏 |

**Chapter III at a glance / 第三章操作** — move with WASD; **Space** fires the basic pulse pistol; hold **Shift** to lock a target (the reticle shows the target, its HP and the 2.0 s charge), release to cancel; on a kill, keep holding Shift to auto-lock the next target; **E** opens chests; **TAB / M** opens the Palace Map once you take it from 1G (refused during the 1A mirror cinematic). The palace's 27 door locks are shared across rooms: 2 Small Keys, 1 Big Key, 4 Energy Trigger Shards. Chests in 1G/1K grant both the map/compass **and** Shards 1/2. **1A:** press **Shift** at the giant mirror's front to play its ~9.7 s cinematic (no shatter — cracks only; lights the north door). **1B:** there are no enemies — shoot the two **Crystal-20s** with **Space** (20 hits each; don't stop or switch mid-way or the charge drains) to wake the **Crystal-8** heart, which spins, speeds up and splits into 8 pieces when you approach, opening the north door.

**Save system / 存档** — pause at any moment, `SAVE GAME`; next launch choose `LOAD GAME` and resume on the exact frame you saved (including bullets in flight). `AUTO` + `SLOT 1–6` + free file browser. **v1.3.2 uses save format v10** (`SAVE_FORMAT_VERSION = 10`, `SAVE_GAME_VERSION = 10302`) — **v9 and older saves are not compatible** (v9 = map/compass flags; v10 appends the 1A mirror / 1B crystal state), so regenerate node saves with `--mknodes`. **Save robustness**: every write keeps the previous good save as a hidden `.bak` sidecar and swaps atomically; if the primary save is missing or corrupt, loading falls back to `.bak` (`BACKUP` slot label + `LOADED FROM BACKUP` toast), otherwise the exact reason is shown (old/new version, checksum, damaged). AUTO write failures surface on the HUD and pause page and retry at the next safe boundary. Settings are stored in `settings.dat` (v2 adds `reduce_shake` / `reduce_flash`; old v1 files still load).

---

## Download / 下载

> macOS 11.0+ · native arm64 build (rebuild from source for another architecture)

### Windows / 非官方 Windows 构建

There is **no official Windows binary** — the maintainer develops on macOS. Windows players can build the game themselves, or hand this guide to a Windows AI agent:

- **Quick start**: install MSYS2 (UCRT64) + `mingw-w64-ucrt-x86_64-gcc` + `mingw-w64-ucrt-x86_64-SDL2`, then compile `main.cpp`.
- **Full step-by-step guide**: [`docs/BUILD_WINDOWS.md`](docs/BUILD_WINDOWS.md) — build, embed `Huntress.ico`, package `SDL2.dll`, portable save folder, voice assets, `--selftest`, MSVC portability notes and an AI-agent checklist.

**[Download v1.3.2](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.2) — latest public release (2026-12-26)**

> **v1.3.2** is the 1A/1B redesign + “Cold Glass, Quiet Signal” whole-project UI/art refresh + the 2026-12-26 robustness / accessibility / lock-graph / performance / audio pass, on top of the v1.3.1 “3渲2” art upgrade and Palace Map & Compass, the v1.3.0 Eastern Palace 1:1 remake (Prism Cannon, Mirror Bryssa, 19 s cutscene), and the v1.2.31 Chapter II wingman + pure-visual ending cutscene. Save format **v10** — **v9 and older saves are not compatible**. The previous public release is [v1.3.1](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.1) (2026-12-15, save v9).

Download the `.zip`, unzip, and run `Huntress: Echoes from the Well ver1.3.2.app`.

下载 `.zip` 后解压，直接运行 `Huntress: Echoes from the Well ver1.3.2.app`。

- **GitHub Release asset**: `Huntress.Echoes.from.the.Well.ver1.3.2.zip` — **25,317,683 bytes**, macOS 11+ arm64 · SHA-256 `ae07a8cba63b74f70078ed5655a5ebca7cdc7dd4d43f705b5a8e058275f4cc2c`. (The local build artifact is `Huntress: Echoes from the Well ver1.3.2.zip` — same bytes.)
- **App bundle**: `Huntress: Echoes from the Well ver1.3.2.app` (CFBundleShortVersionString / CFBundleVersion 1.3.2; codesign valid; SDL2 bundled; icon + voice included; the packaged app passes `--selftest` 94/0).
- **Save format v10** (`SAVE_GAME_VERSION = 10302`) — v9 and older saves are incompatible; 35 node saves regenerated for v10.
- QA and performance evidence: [QA / Engineering](#qa--engineering).

<details>
<summary>Previous releases</summary>

- [v1.3.1](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.1) — 2026-12-15 · “3渲2” art upgrade + Palace Map & Compass · save v9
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
./shooter --selftest   # save-system + flow QA (+ Ch3 + accessibility): 94 checks / 0 failed, 0 = PASS / 自检
./shooter --mknodes    # regenerate 35 node saves (Ch I–III; n35 = Ch3 entrance; verifies mirror IDLE / crystals 0/0); v10, leaves no .bak / 节点存档
./shooter --cutscene-qa [outdir] [frames]     # Ch2 ending cutscene review frames (62 beats; 62/62 byte-identical)
./shooter --cutscene-audio /tmp/cutscene.wav  # Ch2 ending cutscene offline stereo mix (4680 frames / 78.0 s; WAV sha256 efd37a24…932d)

# Chapter III headless gate (T0–T14; 6076 checks, 13,553 frames / 17 AUTO; 0 = PASS):
clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -D_THREAD_SAFE tests/ch3_smoke.cpp -o /tmp/ch3_smoke -L/opt/homebrew/lib -lSDL2
SDL_VIDEODRIVER=dummy /tmp/ch3_smoke

# Lock-graph / softlock gate (standalone from repo root, no SDL link; 1,295 checks / 0 errors; 39,600 states / 91 goals / 0 dead ends; 9/9 mutations; exit 0):
clang++ -std=c++11 -O2 -I/opt/homebrew/include/SDL2 tests/ch3_lock_graph.cpp -o /tmp/ch3_lock_graph
/tmp/ch3_lock_graph

# 2026-12-26 extra gates (headless; exit 0 = PASS):
clang++ -std=c++11 tests/save_system_test.cpp -o /tmp/save_system_test && /tmp/save_system_test        # 122/0: save .bak/fallback/settings v2
clang++ -std=c++11 -O2 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -D_THREAD_SAFE \
  tests/audio_sfx_variation.cpp -o /tmp/audio_sfx_variation -L/opt/homebrew/lib -lSDL2 && /tmp/audio_sfx_variation   # 69/0: 3-take SFX + ducking
clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -D_THREAD_SAFE \
  tests/accessibility_test.cpp -o /tmp/accessibility_test -L/opt/homebrew/lib -lSDL2 && SDL_VIDEODRIVER=dummy /tmp/accessibility_test  # 78/0
clang++ -std=c++11 -O2 tests/cutscene_audio_preview.cpp -o /tmp/audio_preview && /tmp/audio_preview   # Ch2 cutscene audio preview

# Chapter III screenshot tour / QA (235 shots / 513 checks) + perf bench (--all = tour + affordance + bench).
# The perf main table is compiled with -O1 (official QA flags).
clang++ -std=c++11 -O1 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -D_THREAD_SAFE tests/ch3_qa.cpp -o /tmp/ch3_qa -L/opt/homebrew/lib -lSDL2
SDL_VIDEODRIVER=dummy /tmp/ch3_qa art/readme/v1.3.2_ch3/_bmp --all --tag=v1.3.2_run1  # BMPs + manifest + perf_v1.3.2_run1.txt
python3 art/readme/v1.3.2_ch3/make_contact_sheets.py --final   # BMP → PNG + 9 contact sheets (removes _bmp/)
# BMPs written elsewhere (e.g. /tmp/ch3_qa_out): add `--bmp /tmp/ch3_qa_out` to the script call.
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

> **v1.3.2 — final verification (2026-12-26, after the “Cold Glass, Quiet Signal” art round).** Every number below is from the final release code. Earlier 12-17 / 12-26 snapshots are history in [`DEVELOPMENT_LOG.md`](DEVELOPMENT_LOG.md) and the [docs](docs/).

- **Build**: `make -B` exit 0, **0 warnings**; `-Wall -Wextra` **10** total — the same split as the v1.3.1 baseline: Ch3 logic 3, Ch2 5, `game.h` 2; **0** in the new/restyled Ch3 art / 1A1B / cinema / HUD / map, UI and Ch4.
- **`--selftest`**: **PASS — 94 checks / 0 failed** (70 original + 16 save robustness + 6 BGM continuity + 1 accessibility + limiter). Includes the Ch2 cutscene auto-play / mid-save / handoff, Ch3 opening 12-page narration, 1A, whole-game Ch3 save round-trip, Prism Cannon → Mirror Bryssa → cutscene → 5-page closing narration → Mission Complete → Ch4, 8-scene Ch2 and 5-scene Ch3 audio renders + limiter.
- **`tests/ch3_smoke.cpp`**: **PASS — 6076 passed / 0 failed** (exit 0; full route **13,553 frames** / budget 43,200 / **17 AUTO**). v1.3.2 adds **T13** (1A mirror: prompt/reflection, Shift state machine 30/300/40/44/84/84 → DONE 582f, auto-retreat + input lock, map freeze, door + autosave, idempotence; 102 checks), **T14** (1B crystals: no enemies, blocking/absorb, 20-hit cap, drain/retry, switch/full rules, 50% → 100%, pair-2 conduit, slow/fast/split/recombine, wall mirrors, partial reset; 219 checks) and T10 +11 (held-E edges); T0–T12 cover the rest.
- **`tests/ch3_qa.cpp --all`**: **235 shots / 513 checks passed / 0 failed** (exit 0) — final-art capture set: 1A 13 + 1B 19 + other rooms 36 + boss 9 + cutscene 18 + lock 9 + ui 19 + affordance 100 + map 12 → [`art/readme/v1.3.2_ch3/`](art/readme/v1.3.2_ch3/) (235 PNG in `shots/`, 9 contact sheets, `before_after_art.png`, manifest 235, README, perf runs). New UI/Ch4 set: [`art/readme/v1.3.2_ui/`](art/readme/v1.3.2_ui/) (22 screens, `contact_ui_final.png`, 27 `ch4_final` frames + 3 sheets, 8 in-game frames, README). The v1.3.1 set is the historical baseline.
- **Other gates**: `tests/ch3_lock_graph.cpp` **1,295 / 0** (static 734 + geometry 550 + state 11; 39,600 states / 91 goals / 0 dead ends / shortest 25; 9/9 mutations); `tests/ch4_smoke.cpp` **15 / 0**; `tests/save_system_test.cpp` **122 / 0**; `tests/audio_sfx_variation.cpp` **69 / 0**; `tests/accessibility_test.cpp` **78 / 0**; `--cutscene-qa` **62/62 byte-identical**; `--cutscene-audio` **4680 frames / 78.0 s**, WAV SHA-256 `efd37a249d94b5cfb6928149acb4b8c005f29dadaa971803d2ac03654f51932d`; `tests/cutscene_audio_preview.cpp` PASS; `--mknodes` **35/35 + reload 35** (v10; no `.bak`).
- **Performance** (clean `-O1`, 3 runs, 22 scenarios): **all avg 4.41–9.81 ms**, **all p95 4.64–10.09 ms** (none over 12 ms). `2F_cutscene_500` **9.53 / 9.56 / 9.81**; `map_overlay_2B` **8.92 / 8.91 / 9.09**; `2F_boss_p3` **5.98 / 5.99 / 6.21**; 1A **5.68–6.02** (idle 5.68–5.79); 1B crystals **7.76–7.77**, heart **8.26–8.61**. Default-flag QA: 2F cutscene 9.88, map 9.39, 1A 5.88, 1B heart 9.11. Ch4 self-test 1.79–2.69 ms.
- **Audits**: independent art audit (2nd pass) **PASS areas A–H, no P0**; the single P1 (map `[YOU]` chip border) was fixed and QA/perf re-run; residual P2s documented in `DEVELOPMENT_LOG.md`. Earlier fidelity audit: geometry/graph 1,182 + behaviour 175 + focused 19 checks; Map/Compass `map_audit` 48/48 (historical external script, not in the repo); 52-probe art/collision matrix.
- **Warnings / history**: `make` (default flags, same as release.sh) = **0 warnings**; `-Wall -Wextra` = 10 (Ch3 logic 3, Ch2 5, `game.h` 2) — same count as the v1.3.1 baseline. v1.3.1 release QA: `--selftest` 71/0, `ch3_smoke` 3201/0 (T0–T12, 12,071 frames / 12 AUTO), `ch3_qa` 196 shots / 180 checks, all in [`art/readme/v1.3.1_ch3/`](art/readme/v1.3.1_ch3/).
- **Chapter III entrance save**: `saves/n35_ch3_start.sav` — generated by `./shooter --mknodes`; loading it lands at **1A THE THRESHOLD** (player at 400,508) in exploration state, 6 HP, no keys / Prism Cannon / Map / Compass / shards, `openLocks = 0`, mirror `IDLE`, crystals 0/0. This is a **development-version default save only** (in the project-root `saves/` folder); the packaged app / release zip does **not** ship a default save, and the existing `auto.sav` / `slot1.sav` in `saves/` are left untouched. `--mknodes` rebuilds `nXX_*.sav` only — it does not touch AUTO/SLOT files.
- **Release package**: `Huntress: Echoes from the Well ver1.3.2.app` / `.zip` (macOS 11+ arm64; zip **25,317,683 bytes**, SHA-256 `ae07a8cba63b74f70078ed5655a5ebca7cdc7dd4d43f705b5a8e058275f4cc2c`; GitHub Release asset `Huntress.Echoes.from.the.Well.ver1.3.2.zip`); tag **`v1.3.2`**; the packaged app passes `--selftest` 94/0. Previous: `Huntress: Echoes from the Well ver1.3.1.app` / `.zip` (25,166,285 bytes, SHA-256 `a632849e…c47ac5`; tag `v1.3.1` → commit `886aaf7`).
- **Save format**: **v10** in v1.3.2 (`SAVE_FORMAT_VERSION = 10`, `SAVE_GAME_VERSION = 10302`; v10 appends `mirrors`/`crystals` after `rooms`); **v9 and older saves are not compatible**. v1.3.1 used v9; v1.2.30 used v4. `settings.dat` is v2; the save layouts of Ch1 / Ch2 / Ch4 are unchanged.
- **Icon pipeline**: `art/icon/huntress/_pipeline/` — Edge headless render → Big Sur squircle mask → `iconutil` `.icns`; 10 representations verified.
- **README art pipeline**: `art/readme/` — real frames captured through the game's offscreen renderer; posters/hero drawn in HTML/SVG. Chapter III final art: [`art/readme/v1.3.2_ch3/`](art/readme/v1.3.2_ch3/) (235 frames, 513 checks; 9 contact sheets; `before_after_art.png`; perf); UI/Ch4: [`art/readme/v1.3.2_ui/`](art/readme/v1.3.2_ui/); v1.3.1 baseline: [`art/readme/v1.3.1_ch3/`](art/readme/v1.3.1_ch3/). Frozen walkthrough assets: [`art/readme/ch3_walkthrough/`](art/readme/ch3_walkthrough/) — no regeneration.
- **Frozen walkthrough DOCX**: [`docs/第三章镜宫流程_大白话.docx`](docs/第三章镜宫流程_大白话.docx) is **read-only** (`chmod 444`, 8,525,139 bytes, sha256 `b4754570…ba54ec`, mtime 2026-12-26 01:20:06). It was rebuilt on 2026-12-26 **before** the Cold Glass art round and reflects that pre-art-round capture/text (36 numbered figures + cover strip / 8 numbered tables / 37 embedded images; LibreOffice 61 pages). Flow and content remain valid for 1A/1B and save v10; **final-art QA is in [`art/readme/v1.3.2_ch3/`](art/readme/v1.3.2_ch3/)**. Do not rebuild or overwrite; `build_docx.py` refuses to overwrite unless `HUNTRESS_WALKTHROUGH_DOCX_REBUILD=1` is explicitly set.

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
│       ├── v1.3.1_ch3/         # Chapter III QA — previous release (historical baseline): 196 shots, 7 contact sheets, before/after, perf
│       ├── v1.3.2_ch3/         # CURRENT Chapter III final-art QA: 235 shots / 513 checks, 9 contact sheets, curated frames, before_after_art.png, 3 perf runs, manifest, README
│       ├── v1.3.2_ui/          # NEW v1.3.2 UI/Ch4 set: 01_start.png … 22_narration_ch4.png, contact_ui_final.png, ch4/ (27 frames + 3 sheets), ingame/ (8 frames)
│       └── ch3_walkthrough/    # Frozen walkthrough DOCX assets: map_1F/2F, cover_strip, make_maps.py, make_cover.py, build_docx.py (refuses overwrite), README
├── docs/
│   ├── BUILD_WINDOWS.md                 # unofficial Windows source-build guide
│   ├── CH2_ENDING_CUTSCENE.md           # Ch2 pure-visual ending cutscene spec (v1.2.31; 12-26 warpLens/accessibility notes)
│   ├── CH2_CUTSCENE_SCRIPT_DRAFT.md     # superseded story draft (historical reference)
│   ├── CH3_EASTERN_PALACE_REFERENCE.md  # ALttP Eastern Palace 1:1 reference + D1–D36 deviations (D36 = 1A/1B redesign)
│   ├── CH3_EASTERN_PALACE_REMAKE.md     # Ch3 design / Prism Cannon / Mirror Bryssa / cutscene / audit (§11.7 = 1A/1B + 12-26)
│   ├── CH3_MAP_COMPASS.md               # Palace Map/Compass: dual reward, TAB overlay, target priority, save v10 (§12)
│   ├── CH3_ART_DIRECTION_AUDIT.md       # before-state art audit + target spec + preview reviews
│   ├── CH3_ART_UPGRADE.md               # after-state: collision grammar, cues, 2B/2C neutrality, perf, gates; §11 1A/1B; Cold Glass addendum
│   ├── CH3_1A_1B_REDESIGN.md            # 1A great mirror / 1B crystal bridge: design, values, state machines, save v10, limits; §9 final verification
│   ├── 第三章镜宫流程_大白话.txt / .docx  # Chinese walkthrough — DOCX FROZEN read-only 2026-12-26 (chmod 444; sha256 b4754570…ba54ec; pre-Cold-Glass); do not rebuild
│   ├── CH3_OPENING_NARRATION_DRAFT.md   # Ch3 opening 12 pages (unchanged since v1.2.31)
│   └── CH3_CH4_ROUGH_PLAN.md            # historical Ch3/Ch4 rough contract (Ch4 still current)
├── tests/
│   ├── ch3_smoke.cpp            # Ch3 headless gate: T0–T14, 6076 checks (T13 1A mirror 102 / T14 1B crystals 219), 13,553 frames / 17 AUTO
│   ├── ch3_qa.cpp               # Ch3 screenshot tour: 235 frames / 513 checks → 9 contact sheets
│   ├── ch3_lock_graph.cpp       # Ch3 lock-graph / softlock gate: 1,295 checks; 39,600 states / 91 goals / 0 dead ends; 9/9 mutations
│   ├── ch4_smoke.cpp            # Ch4 rough smoke test: 15 checks incl. real flashTimer events
│   ├── save_system_test.cpp     # Save robustness + GameSettings v2 matrix: 122 checks
│   ├── audio_sfx_variation.cpp  # Deterministic SFX takes + smoothed ducking: 69 checks
│   ├── accessibility_test.cpp   # REDUCE SHAKE / REDUCE FLASH effective-value + render checks: 78 checks
│   ├── cutscene_audio_preview.cpp
│   └── cutscene_fx_preview.cpp
├── v1.0.0/                     # historical archive
└── v2.0.0/                     # current mainline (v1.3.2 released; previous v1.3.1, v1.2.30)
    ├── multiple code files/    # C++ source: 53 headers + 2 ch3 .inc + main.cpp
    │   ├── main.cpp  game.h  ui_style.h
    │   ├── save_system.h  save_menu.h
    │   ├── ship_art.h  player.h  audio.h
    │   ├── ch1/  ch2/
    │   ├── ch3/  # Eastern Palace 1:1 remake: ch3_types/rooms/glass_palace(+explore/boss.inc)/art/paint/cinema/audio/map + ch3_mirror.h, ch3_crystal.h, ch3_scenes_1a1b.h (11 headers)
    │   ├── ch4/  # Ch4 rough: ch4_nest.h
    │   └── ...
    ├── space_shooting ver1.2.20 single-file archive.cpp
    └── Release Version/
        ├── historical .app / .zip
        ├── Huntress: Echoes from the Well ver1.2.30.app + .zip   # historical
        ├── Huntress: Echoes from the Well ver1.3.1.app + .zip    # previous release
        └── Huntress: Echoes from the Well ver1.3.2.app + .zip    # current release (+ GitHub asset Huntress.Echoes.from.the.Well.ver1.3.2.zip)
```

---

## License

MIT. Code, procedural art, BGM and SFX are authored in this repository. No third-party image assets are bundled with the game; fonts used by the README art pipeline are system macOS fonts, rasterized only into preview images.
