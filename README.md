<p align="center">
  <img src="art/readme/hero.png" alt="HUNTRESS: ECHOES FROM THE WELL" width="100%">
</p>

<h1 align="center">HUNTRESS: ECHOES FROM THE WELL</h1>

<p align="center">
  <b>A 2D vector space shooter about a white line that refuses to go out.</b><br>
  <sub>C++11 · SDL2 · 800×600 · procedural art &amp; audio · 4 chapters</sub>
</p>

<p align="center">
  <a href="https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.2">
    <img src="https://img.shields.io/badge/Download-v1.3.2-C8322B?style=for-the-badge" alt="Download v1.3.2">
  </a>
  <img src="https://img.shields.io/badge/macOS-11%2B-121110?style=for-the-badge" alt="macOS 11+">
  <img src="https://img.shields.io/badge/C%2B%2B11-SDL2-3AD274?style=for-the-badge" alt="C++11 / SDL2">
  <img src="https://img.shields.io/badge/License-MIT-E0C9A0?style=for-the-badge" alt="MIT">
</p>

A 2D / 2.5D vector space shooter: **I — FIRST FLIGHT**, **II — DEEP SPACE / MOONWELL**, **III — THE GLASS PALACE**, **IV — THE NEST**. Every frame, ship, boss, soundtrack, sound effect and voice line is drawn or synthesised in code.

**Latest release: v1.3.2 (2026-12-26)** — Chapter III’s **1A great mirror / 1B crystal bridge** redesign, the **“Cold Glass, Quiet Signal”** whole-project UI / art refresh, and the 2026-12-26 robustness / accessibility / performance pass. Save **v10** (v9 and older saves are incompatible).

## Download

**[Download v1.3.2](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.2)** · macOS 11+ (arm64)

- GitHub Release asset: `Huntress.Echoes.from.the.Well.ver1.3.2.zip` — **25,317,683 bytes**
- SHA-256: `ae07a8cba63b74f70078ed5655a5ebca7cdc7dd4d43f705b5a8e058275f4cc2c`
- Release tag `v1.3.2` → commit `11723fc` (2026-12-26)
- Unzip and run `Huntress: Echoes from the Well ver1.3.2.app`. The app bundles SDL2, the icon and voice files; `--selftest` passes 94/0.

No official Windows binary — build from source with the [Windows guide](docs/BUILD_WINDOWS.md). Previous release: [v1.3.1](https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.1) (2026-12-15, save v9).

## What’s new in v1.3.2

- **1A · The Threshold** — an empty hall and a giant central mirror. Press **Shift** in front of it for a 582-frame (~9.7 s) cinematic: the reflection darkens, red eyes open, a punch spreads a crack web (**no shatter**), and an emerald conduit lights the north door.
- **1B · The Glass Bridge** — no enemies: shoot two **Crystal-20s** with Space (20 hits each) to wake the **Crystal-8** heart. It spins, speeds up inside R1, splits into 8 pyramids inside R2 to let you pass, and opens the north door. Stop firing and the charge drains.
- **“Cold Glass, Quiet Signal” UI / art refresh** — Chapter III’s 21 rooms, 1A/1B, 2F boss + cutscene, HUD and map are rebuilt in black glass, cold steel and ice-cyan, with warm amber reserved for interactive things. A full Chapter IV art pass, plus a unified cold terminal UI across menus, save/load, options, narration, dialogue and Ch1/Ch2/Ch4 HUDs (new `ui_style.h`). Before → after: rooms lum 37.8→23.8, warm 6.6→1.3%, edge 11.2→7.2; cutscene warm 10.3→0.06%.
- **UI fixes** — two-line load slots end at x=725 (no more overflow); pause-screen ghost floats removed; map legend rebuilt at scale 2 with the `[YOU]` chip inside the tile header; interactive prompts are amber while status prompts stay cold.
- **Robustness / accessibility / performance** — atomic saves with hidden `.bak` fallback; `REDUCE SHAKE` / `REDUCE FLASH` in OPTIONS; new 1,295-check lock-graph gate; `2F_cutscene_500` 10.95–11.92 → 9.53–9.81 ms (all 22 scenarios avg 4.41–9.81 ms, p95 4.64–10.09); Ch2 ending cutscene 62/62 frames byte-identical.
- **Verification** — `--selftest` 94/0 · `ch3_smoke` 6076/0 · `ch3_lock_graph` 1,295/0 · `ch4_smoke` 15/0 · `save_system_test` 122/0 · `audio_sfx_variation` 69/0 · `accessibility_test` 78/0 · `ch3_qa --all` 235 shots / 513 checks / 0 failed · `--mknodes` 35/35. Full detail: [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md).

## Posters & Key Art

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

## The App Icon / macOS 图标

**02 “ECHO ARRAY”** — one solid champagne-gold mark, **HUNTRESS / ECHOES FROM THE WELL**; opaque 1024×1024 source, 10 `.icns` representations + matching `.ico`. The outline also reads as a three-toed beast track.

<table>
  <tr>
    <td width="62%"><img src="art/readme/icon_presentation.png" width="100%" alt="Huntress app icon — full-bleed"></td>
    <td width="38%"><img src="art/readme/icon_dock.png" width="100%" alt="App icon in macOS Dock"></td>
  </tr>
</table>

- Icon files: [`Huntress.icns`](art/icon/huntress/Huntress.icns) · [`Huntress.ico`](art/icon/huntress/Huntress.ico) · source [`huntress_icon.html`](art/icon/huntress/huntress_icon.html) · [preview set](art/icon/huntress/preview/)

More in-game captures: [Chapter III v1.3.2 gallery](art/readme/v1.3.2_ch3/) · [UI &amp; Ch4 gallery](art/readme/v1.3.2_ui/) · [v1.3.1 historical](art/readme/v1.3.1_ch3/).

## Play

| Input | Action |
|---|---|
| **W A S D** / arrows | Move |
| **Space** | Basic fire; in 1B, charge the Crystal-20s |
| **E** | Interact / open chests; close the map |
| **TAB / M** | Palace Map (after taking it in 1G; exploration only) |
| **Shift** | Ch II Pulse · Ch III Prism Cannon lock (2.0 s → fire; chain on kills) · 1A mirror cinematic |
| **Esc** | Pause (OPTIONS includes `REDUCE SHAKE` / `REDUCE FLASH`) |
| **F2** | CRT scanline overlay on/off |

Save at any pause: `AUTO` + `SLOT 1–6` + a file browser; load resumes on the exact frame. Save format **v10** (`SAVE_FORMAT_VERSION=10`, `SAVE_GAME_VERSION=10302`). Saves keep a hidden `.bak` and fall back to it on corruption.

## Build & dev

```bash
brew install sdl2
cd "v2.0.0/multiple code files" && make -B
./shooter --selftest          # 94 PASS / 0 FAIL
```

Headless gates and screenshot QA live under [`tests/`](tests/) — e.g. `ch3_smoke` (6076/0), `ch3_lock_graph` (1,295/0), `ch3_qa --all` (235 shots / 513 checks). Commands and architecture notes are in [`CLAUDE.md`](CLAUDE.md); change history and full QA logs are in [`DEVELOPMENT_LOG.md`](DEVELOPMENT_LOG.md).

## Docs

- [CH3 1A/1B redesign](docs/CH3_1A_1B_REDESIGN.md) · [Ch3 art direction & Cold Glass](docs/CH3_ART_UPGRADE.md) · [Ch3 remake / boss / cutscene](docs/CH3_EASTERN_PALACE_REMAKE.md) · [Palace Map & Compass](docs/CH3_MAP_COMPASS.md)
- [Ch2 ending cutscene](docs/CH2_ENDING_CUTSCENE.md) · [Windows build guide](docs/BUILD_WINDOWS.md)
- **Walkthrough (Chinese):** [第三章镜宫流程_大白话.docx](docs/第三章镜宫流程_大白话.docx) — **frozen read-only** (`chmod 444`, sha256 `b4754570…ba54ec`); it reflects the pre-Cold-Glass capture, so its flow/text is valid but screenshots predate the final v1.3.2 art — see `art/readme/v1.3.2_ch3/` for the shipped look. Do not rebuild it.
- Source layout: `v2.0.0/multiple code files/` (53 headers + 2 `.inc` + `main.cpp`) · `tests/` (gates + QA) · `art/readme/` (captures) · `docs/` (design & audit) · `tools/asset_studio/` (procedural asset browser).

## License

MIT. All code, procedural art, BGM and SFX are authored in this repository. No third-party image assets are bundled with the game; fonts used by the README art pipeline are system macOS fonts, rasterised only into preview images.
