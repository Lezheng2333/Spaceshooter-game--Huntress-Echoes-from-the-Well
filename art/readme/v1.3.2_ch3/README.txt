CHAPTER 3 — THE GLASS PALACE / 镜宫 · v1.3.2 FINAL QA CAPTURE SET (COLD GLASS ART ROUND)
=========================================================================================================
Huntress: Echoes from the Well — Ver 1.3.2, captured 2026-12-26 from the FINAL release code
(after the "Cold Glass, Quiet Signal" UI/art round).

  · 235 real in-engine frames (800×600, SDL software renderer) — shots/*.png
  · 513 / 513 checks passed, 0 failed (tests/ch3_qa.cpp --all, exit 0)
  · 1A 13 + 1B 19 + other rooms 36 + boss 9 + cutscene 18 + lock 9 + ui 19 + affordance 100 + map 12
  · 9 contact sheets, 16 curated top-level images, 235-entry shot manifest, perf (3 clean -O1 runs)

This directory is the CURRENT final-art capture set for v1.3.2. Everything here was recaptured
after the Cold Glass art round; the 12-17 / 12-26-01:30 pre-art screenshots are history only
(see before_after_art.png for a same-frame before → after comparison). The old v1.3.1 set in
../v1.3.1_ch3/ is kept untouched as the historical baseline.

---------------------------------------------------------------------------------------------------------
1. WHAT WAS CAPTURED (final code, 2026-12-26)
---------------------------------------------------------------------------------------------------------
The tour is driven by tests/ch3_qa.cpp through the real state machine. 1A/1B use REAL input:
the Shift edge triggers the 582-frame mirror cinematic, and every Crystal-20 hit is a real
Space shot (12f cooldown, 20 hits each). QA hooks only stage positions/inventory
(qaTeleportRoom / qaGive* / qaSet* / qaKillAllEnemies / qaMarkRoomCleared / qaStageMirror /
qaSetCrystalProgress); switches are shot and stepped, chests opened with E, plates walked on,
locks charged 120f with Shift, the boss/cutscene driven through the real defeat sequence.

  · 1A THE THRESHOLD (v1.3.2 redesign) — empty hall + central giant mirror (288×200 at 400,238;
    solid 262..538×146..330; interact 400,380 r96; view 400,430; spawn 400,508). Shift → 582f
    (≈9.7 s): APPROACH 30 → DARKEN 300 → EYES 40 → PUNCH 44 (radial cracks only; NO shatter) →
    SHADOW 84 → ENERGY 84 → DONE (pair 1 opens, door lit, autosave; cracks + 30% reflection persist;
    Shift never replays). 13 shots: intro, wake, idle, near, trigger, darken, eyes, punch, crack,
    shadow, conduit, done, done-far.
  · 1B THE GLASS BRIDGE (v1.3.2 redesign) — no enemies; two Crystal-20 (20 hits each; 140/660,460)
    → photons → Crystal-8 heart (400,320): slow 480f Bezier spin, R1=150 fast, R2=88 splits into
    8 pyramids, 72f conduit → pair 2 + north door. Stop-fire 42f / switching target drains
    (24f, ENERGY RECALLED). Wall mirrors (170,160)/(630,160), restored v1.3.1 deep-violet void
    with optimised broken-glass teeth. 19 shots.
  · 20 other rooms (1C–2E): 36 shots at representative gameplay/puzzle states (1D before/after
    switches + skull ambush + Prism Cannon, 1N guard/fight/clear/drop/Big Key, 1O dark/half/lit/key,
    2B/2C neutral plates & solved, 2D crimson Eyegore + IMMUNE, …).
  · 2F MIRROR BRYSSA: 9 boss shots (intro, phase I/II/III, lock-on, laser warn/active, stagger,
    defeat) + 18 cutscene shots (beats 0–6 incl. white line, hand, reach, shatter, whiteout,
    afterglow, fade); 9 lock-on shots (reticle 0/30/60/90/119f, fire, impact, chain lock, chain
    beam); 19 in-room UI shots; 100 affordance shots; 12 map/compass shots.

---------------------------------------------------------------------------------------------------------
2. THE COLD GLASS ART ROUND — "Cold Glass, Quiet Signal"
---------------------------------------------------------------------------------------------------------
Ch3 all rooms + 1A/1B + 2F boss/cutscene + HUD/map; Ch4 full art pass; whole-project UI/menu/
load/narration/dialogue/HUD; Ch2 Aggregatrix HP bar; new ui_style.h. Direction: Chapter 2's
deep-space calm + ornate cold palace. Ink glass, steel/silver/ice structure; warm amber/gold
ONLY on interactables / ready / collectibles; mint/emerald for solved energy; crimson danger;
violet mirror/echo. Rose-gold floods, gold candles/glitter and floor-wide stardust removed;
calm negative space added; load-row overflow fixed; map legend 3 rows; `[YOU]` chip in the
tile header row; interactive prompts amber vs cold status.

Same-frame average metrics, pre-art baseline → final (from /tmp/huntress_2026-12-26_qa/
metrics_compare.txt; "before" = 12-17/12-26 01:30 pre-Cold-Glass capture, "after" = this set):

  area          lum              warm %           edge             hiEdge
  other rooms   37.75 → 23.81    6.64 → 1.30%     11.15 → 7.19     15.20 → 9.18
  1A            34.99 → 23.43    6.55 → 0.66%     10.23 → 6.78     13.18 → 8.11
  1B            38.95 → 28.78    6.02 → 0.31%     12.34 → 8.52     16.34 → 10.49
  boss          43.28 → 29.00    7.69 → 2.34%     12.89 → 7.76     17.16 → 10.61
  cutscene      91.85 → 69.61   10.34 → 0.06%      5.77 → 3.45      7.15 → 3.78
  map           34.14 → 23.66    5.29 → 0.93%     11.66 → 8.99     (hiSat 63.62 → 40.21)
  in-room UI    38.19 → 25.16    7.24 → 1.34%     12.28 → 8.05     16.44 → 10.20
  affordance    38.51 → 25.16    6.52 → 1.17%     11.45 → 7.41     15.41 → 9.34

  cutscene gold 1.91 → 0.02%; boss hiEdge 17.16 → 10.61. Ch2 reference: lab 16.7 / 3.8,
  gate 17.7 / 3.8, Aggregatrix 19.5 / 5.4, ending aftermath 19.7 / 3.2 (lum / warm%).
  See before_after_art.png for 12 same-frame before → after pairs (1A ×2, 1B ×2, 1D, 1O,
  2B, 2C, 2E, boss, cutscene, map) with the metric summary printed on the sheet.

---------------------------------------------------------------------------------------------------------
3. PERF — 2F CUTSCENE, MAP, 1A/1B (final, clean -O1 × 3 runs)
---------------------------------------------------------------------------------------------------------
ms/frame, 800×600 SDL_RENDERER_SOFTWARE headless, warmup=40 iters=160; budget avg_draw < 12.0.
Main table = 3 clean `-O1` runs on a lightly loaded machine (load 3.3–4.4):
perf_v1.3.2_run1.txt / perf_v1.3.2_run2.txt / perf_v1.3.2_run3.txt.

  all 22 scenarios: avg 4.41–9.81 ms; p95 4.64–10.09 ms — NONE > 12
  2F_cutscene_500   9.53 / 9.56 / 9.81 ms (p95 9.77–10.09)      was 14.98 SLOW on 12-17;
                                                               pre-art 10.95–11.92 (P1–P4)
  map_overlay_2B    8.92 / 8.91 / 9.09 ms (p95 9.07–9.23)       pre-art 10.43–11.39; v1.3.1 11.07
  2F_boss_p3        5.98 / 5.99 / 6.21 ms                       pre-art 8.53–9.29; v1.3.1 9.77
  1A                5.68–6.02 ms (idle 5.68–5.79)               pre-art 6.62–7.64
  1B                7.56–8.61 ms (crystals 7.76–7.77 / heart 8.26–8.61)
  default-flag QA run (single; not the main table): 2F 9.88, map 9.39, 1A 5.88, 1B heart 9.11.
  perf_compare.txt = full per-scenario table (v1.3.1 baseline | pre-art | final 3-run ranges).
  perf_pre_art_2026-12-26.txt = historical pre-Cold-Glass representative run (perf_after) — history.
  perf_v1.3.2_default_flags.txt = default-flag run.
  Perf pass P1–P4 (included): opaque fills → SDL_BLENDMODE_NONE; Ch3-only ArtFX::fillPolyFast
  (original fillPoly restored → Ch2/Ch1/Ch4 pixels unchanged; Ch2 ending 62/62 byte-identical);
  dead-fill removal; vignetteBaked. 2F timeline/camera/subtitles unchanged.

---------------------------------------------------------------------------------------------------------
4. HOW TO REGENERATE (from repo root)
---------------------------------------------------------------------------------------------------------
  # 1) build the QA harness — add -O1 for the official bench main table
  clang++ -std=c++11 -O1 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -D_THREAD_SAFE tests/ch3_qa.cpp -o /tmp/ch3_qa -L/opt/homebrew/lib -lSDL2
  # 2) capture: BMPs + shot_manifest.txt into _bmp/, perf_v1.3.2_run1.txt beside it
  SDL_VIDEODRIVER=dummy /tmp/ch3_qa art/readme/v1.3.2_ch3/_bmp --all --tag=v1.3.2_run1
  # 3) convert BMP → PNG in shots/, carry shot_manifest.txt, rebuild all 9 contact sheets, remove _bmp/
  python3 art/readme/v1.3.2_ch3/make_contact_sheets.py --final
  # 4) x3 for the main table (run2, run3); rebuild perf_compare.txt by hand if numbers change
  #    (or: --tag=v1.3.2_run2, --tag=v1.3.2_run3)
  # rebuild sheets only from the existing shots/*.png (fast, no QA run):
  python3 art/readme/v1.3.2_ch3/make_contact_sheets.py
  # BMPs written elsewhere: ... make_contact_sheets.py --bmp /tmp/ch3_qa_out --final
  # modes: default = tour+affordance; --tour; --affordance; --bench [--tag=...]; --all = +bench

  The benchmark is timing-sensitive; use 3 runs and compare same-session pairs (docs/README).
  The script no longer regenerates curated images, before_after_art.png or perf tables (they are
  checked-in release assets). make_before_after_art.py documents before_after_art.png; it needs
  the pre-art baseline BMP dir (not kept in the repo — historical pre-art only).
  QA harness comments may still mention the old `_bmp` default and `--final`; both still work.

---------------------------------------------------------------------------------------------------------
5. INVENTORY
---------------------------------------------------------------------------------------------------------
Contact sheets (9; regenerate with make_contact_sheets.py):
  contact_all_rooms.png   21 rooms, 1 frame each (3×480×360): 1A near, 1B split, 1C..2E, 2F intro
  rooms_contact.png       36 other-room shots (4×400×300)
  scene_1a1b_contact.png  32 1A+1B shots (3×480×360)
  boss_contact.png        9 boss shots (3×400×300)
  cutscene_contact.png    18 cutscene shots (3×400×300)
  lock_contact.png        9 lock-on shots (3×400×300)
  ui_contact.png          19 in-room UI shots (4×400×300)
  affordance_contact.png  100 affordance shots (4×400×300)
  map_contact.png         12 map/compass shots (3×480×360)

Curated top-level images (16) — 15 picked from shots/ + before_after_art.png:
  room_1A_mirror_near.png          ← shots/room_1A_mirror_near.png      (mirror reflection + SHIFT cue)
  room_1A_mirror_done.png          ← shots/room_1A_mirror_done.png      (cracked mirror + emerald conduit + lit N door)
  room_1B_crystal_one_full.png     ← shots/room_1B_crystal_one_full.png (one Crystal-20 20/20 = 50%)
  room_1B_core_split.png           ← shots/room_1B_core_split.png       (8 pyramids, bridge passable)
  room_1D_skulls.png               ← shots/room_1D_skulls.png           (Mirror Eyegore ambush)
  room_1O_lit.png                  ← shots/room_1O_lit.png              (4/4 braziers, 1O lit)
  room_1N_drop.png                 ← shots/room_1N_chest_drop.png       (Big Key chest drops)
  map_overlay_map_compass_late.png ← shots/map_overlay_map_compass_late.png (Map + Compass, pre-boss)
  cutscene_hand.png                ← shots/cut_0760_beat4_reach.png     (the white line; hands meet)
  cutscene_shatter.png             ← shots/cut_0820_beat5_shatter.png   (beat 5 shatter)
  cutscene_sheet.png               = cutscene_contact.png               (same bytes)
  boss_phase2_clones.png           ← shots/boss_phaseII.png            (phase II, ECHO clones)
  boss_phase3_laser.png            ← shots/boss_laser.png               (phase III mirror laser)
  chain_lock.png                   ← shots/lock_chain_acquire.png       (auto chain lock)
  lock_ready.png                   ← shots/lock_119.png                 (119/120: HUD LOCKING 0.0s, bar full)
  before_after_art.png             12 before→after pairs (pre-Cold-Glass baseline vs this set) + metrics

  The old top-level names room_1O.png, room_1A_mirror_eyes.png, room_1B_crystals_idle.png,
  before_after_1a1b.png, perf_after.txt and perf_v1.3.1.txt were removed on 2026-12-26;
  use the final-art names above. (room_1O_lit.png replaces room_1O.png; before_after_art.png
  replaces before_after_1a1b.png.)

Text / metadata:
  README.txt (this file) · shot_manifest.txt (5 header lines + 235 entries: name TAB description)
  shot_manifest.txt descriptions are functional (from tests/ch3_qa.cpp), updated for the 1A/1B
  redesign; colour words follow the Cold Glass semantic palette.
  perf_compare.txt · perf_v1.3.2_run1.txt · perf_v1.3.2_run2.txt · perf_v1.3.2_run3.txt
  perf_pre_art_2026-12-26.txt (history) · perf_v1.3.2_default_flags.txt (single default-flag run)
  make_contact_sheets.py · make_before_after_art.py · shots/ (235 PNG)

---------------------------------------------------------------------------------------------------------
6. FINAL GATES (final code, 2026-12-26)
---------------------------------------------------------------------------------------------------------
  make -B exit 0, 0 warnings; -Wall -Wextra 10 (same split as baseline; 0 in new/restyled files)
  --selftest 94/0 · ch3_smoke 6076/0 (13,553 frames / 17 AUTO; T13 102 / T14 219)
  ch3_lock_graph 1,295/0 (9/9 mutations; 39,600 states / 91 goals) · ch4_smoke 15/0
  save_system_test 122/0 · audio_sfx_variation 69/0 · accessibility_test 78/0
  ch3_qa --all 235 shots / 513 checks / 0 failed (exit 0) — THIS directory
  --cutscene-qa 62/62 frames byte-identical · --cutscene-audio 4680f / 78.0s (sha unchanged)
  --mknodes 35/35 + reload 35 (v10) · independent art audit 2nd pass: PASS A–H, no P0
  Save format v10 (SAVE_GAME_VERSION=10302); v9 and older incompatible.

---------------------------------------------------------------------------------------------------------
7. PROVENANCE / FROZEN WALKTHROUGH DOCX / HISTORY
---------------------------------------------------------------------------------------------------------
  · Sources: final v1.3.2 code; captured 2026-12-26 into /tmp/huntress_2026-12-26_qa/
    (final_png/ 235 PNG + 9 contact sheets, qa.log 235 shots / 513 checks, perf_after.txt,
    perf_run2.txt, perf_run3.txt, metrics_compare.txt). QA log: 513 passed / 0 failed.
  · DOCX IS FROZEN: docs/第三章镜宫流程_大白话.docx (chmod 444; 8,525,139 bytes; mtime
    2026-12-26 01:20:06; sha256 b4754570715d0477aeca48956cf5e8af611ce55576e1c839c02bbed735ba54ec)
    was rebuilt BEFORE the Cold Glass art round and must NOT be rebuilt or edited. Its embedded
    screenshots and text reflect that 2026-12-26 pre-Cold-Glass capture; the flow and text are
    still valid for 1A/1B and save v10. Final-art captures are HERE (and ../v1.3.2_ui/).
    art/readme/ch3_walkthrough/ is kept frozen alongside the DOCX (no regeneration).
  · Historical baseline: art/readme/v1.3.1_ch3/ (v1.3.1 release: 196 shots / 180 checks,
    before the 1A/1B redesign and the Cold Glass round) — do not edit.
  · 12-17 and 12-26-01:30 pre-Cold-Glass captures: superseded. The "222/235 identical + 13
    cut_* ≤1 LSB" QA re-run result from 12-26 01:30 is history and does NOT describe this set
    (all 235 frames here were recaptured after the art round).
  · UI / Ch4 evidence: ../v1.3.2_ui/ (22 UI screens, Ch4 sheets + 27 frames, in-game frames).
  · Docs: docs/CH3_1A_1B_REDESIGN.md (1A/1B spec), docs/CH3_ART_UPGRADE.md §11-§12 (1A/1B art
    contract; §12 = final Cold Glass round), docs/CH3_EASTERN_PALACE_REMAKE.md §11.8,
    docs/CH3_MAP_COMPASS.md §12.7, docs/CH3_ART_DIRECTION_AUDIT.md,
    docs/CH3_EASTERN_PALACE_REFERENCE.md, README.md.
  · no .DS_Store, no _bmp/ directory; only this directory + ../v1.3.2_ui/ + the ch3_walkthrough
    README note were changed by release-assets on 2026-12-26.
