<p align="center">
  <img src="art/readme/hero.png" alt="HUNTRESS: ECHOES FROM THE WELL — constructivist key art" width="100%">
</p>

<h1 align="center">HUNTRESS: ECHOES FROM THE WELL</h1>

<p align="center">
  <b>A 2D vector space shooter about a white line that refuses to go out.</b><br>
  <sub>C++11 · SDL2 · 800×600 · procedural audio · cut-corner smoked-glass HUD</sub>
</p>

<p align="center">
  <a href="https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.30">
    <img src="https://img.shields.io/badge/Download-v1.2.30-C8322B?style=for-the-badge" alt="Download v1.2.30">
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
| **Chapters** | I — FIRST FLIGHT · II — DEEP SPACE / MOONWELL |
| **Official binary** | macOS 11.0+ (native arm64 `.app`) |
| **Windows** | **No official `.exe`** — build from source; see [docs/BUILD_WINDOWS.md](docs/BUILD_WINDOWS.md) |
| **Rendering** | SDL2 primitives, wireframe ships, CRT scanlines, cut-corner glass HUD |
| **Audio** | 100% procedural — synth BGM + synthesized SFX + bilingual voice-over |
| **Save system** | pause-save / load the exact frame / AUTO + SLOT 1–6 / free file browser |
| **Latest** | **v1.2.30** — AGGREGATRIX finale, full-screen Moonwell lab, auto-charging energy |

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

**v1.2.30** ships with a **full-bleed** version of the hand-drawn app icon introduced in v1.2.29: **02 “ECHO ARRAY”**.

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

## What's New / 最近更新 — v1.2.30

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

---

## Play / Controls

| Key / 按键 | Action / 操作 |
|---|---|
| **W A S D** | Move / 移动 |
| **Space / 空格** | Shoot / 射击 |
| **Shift** | Pulse shockwave (after absorbing a skill orb) / 脉冲冲击波 |
| **Esc** | Pause / 暂停 |
| **F2** | CRT scanline overlay on/off / CRT 扫描线开关 |

**Save system / 存档** — pause at any moment, `SAVE GAME`; next launch choose `LOAD GAME` and resume on the exact frame you saved (including bullets in flight). `AUTO` + `SLOT 1–6` + free file browser. See the in-game pause menu for the full menu map.

---

## Download / 下载

> macOS 11.0+ · native arm64 build (rebuild from source for another architecture)

### Windows / 非官方 Windows 构建

There is **no official Windows binary** — the maintainer develops on macOS. Windows players can build the game themselves, or hand this guide to a Windows AI agent:

- **Quick start**: install MSYS2 (UCRT64) + `mingw-w64-ucrt-x86_64-gcc` + `mingw-w64-ucrt-x86_64-SDL2`, then compile `main.cpp`.
- **Full step-by-step guide**: [`docs/BUILD_WINDOWS.md`](docs/BUILD_WINDOWS.md) — build, embed `Huntress.ico`, package `SDL2.dll`, portable save folder, voice assets, `--selftest`, MSVC portability notes and an AI-agent checklist.

**[Download v1.2.30](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.30) — latest**

Download the `.zip`, unzip, and run `Huntress: Echoes from the Well ver1.2.30.app`.

下载 `.zip` 后解压，直接运行 `Huntress: Echoes from the Well ver1.2.30.app`。

<details>
<summary>Previous releases</summary>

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
./shooter --test       # hidden TEST menu / 隐藏测试入口
./shooter --selftest   # save-system + flow QA, 0 = PASS / 自检
./shooter --mknodes    # regenerate 34 node saves / 节点存档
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

- `--selftest`: **PASS** — save round-trips, menu wiring, Ch2 seven-stage flow, gate/airlock, sphere drops/ghost/shatter, NightElf gold swap + skill card, Aggregatrix scan/laser/half-split/four-escort/defeat, auto-charge timing (white 900 / green 300 frames), Pulse +0.5 HP and half-heart HUD.
- `make -Wall -Wextra`: zero warnings.
- Icon pipeline: `art/icon/huntress/_pipeline/` — Edge headless render → Big Sur squircle mask → `iconutil` `.icns`; 10 representations verified.
- README art pipeline: `art/readme/` — real frames captured through the game's offscreen renderer; posters/hero drawn in HTML/SVG.
- **Save format v4** in v1.2.30 (Ch2 HP as `double`, Aggregatrix escort/shake state); v1.2.29 saves are not compatible. Node saves regenerated.

---

## Project Structure

```
├── README.md
├── DEVELOPMENT_LOG.md
├── CLAUDE.md
├── art/
│   ├── icon/huntress/          # app icon + Editable HTML + .icns + .ico + preview
│   ├── posters/                # pixel ship posters
│   └── readme/                 # README hero, chapter posters, real screenshots
├── docs/BUILD_WINDOWS.md        # unofficial Windows source-build guide
├── v1.0.0/                     # historical archive
└── v2.0.0/                     # current mainline (v1.2.30)
    ├── multiple code files/    # C++ source (34 headers + main.cpp)
    │   ├── main.cpp  game.h
    │   ├── save_system.h  save_menu.h
    │   ├── ship_art.h  player.h  audio.h
    │   ├── ch1/  ch2/
    │   └── ...
    ├── space_shooting ver1.2.20 single-file archive.cpp
    └── Release Version/
        ├── historical .app / .zip
        └── Huntress: Echoes from the Well ver1.2.30.app + .zip
```

---

## License

MIT. Code, procedural art, BGM and SFX are authored in this repository. No third-party image assets are bundled with the game; fonts used by the README art pipeline are system macOS fonts, rasterized only into preview images.
