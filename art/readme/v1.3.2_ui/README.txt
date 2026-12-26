HUNTRESS v1.3.2 — UI / CHAPTER 4 / IN-GAME EVIDENCE (COLD GLASS UI/ART ROUND)
=========================================================================================================
Final release code, 2026-12-26. All images are 800×600 real in-engine renders (SDL software
renderer) except the labelled contact sheets. This is the FINAL UI/Ch4 capture set — do NOT
use old v1.3.1 (or pre-Cold-Glass v1.3.2-dev) UI screenshots such as the old green-on-black
menus: they are superseded. Chapter 3 final-art QA lives in ../v1.3.2_ch3/; the v1.3.1 set in
../v1.3.1_ch3/ is the untouched historical baseline.

---------------------------------------------------------------------------------------------------------
1. WHAT IS HERE (62 PNG + 1 log + 1 script)
---------------------------------------------------------------------------------------------------------
  contact_ui_final.png   22-screen UI contact sheet (1600×1932)
  01_start.png … 22_narration_ch4.png    the 22 final `--selftest` UI/no-window screens (800×600)
  ch4/sheet_campaign.png  Ch4 campaign art sheet (1624×986): intro → zone1/2/3 → cp1 → escape
  ch4/sheet_bosses.png    Ch4 boss art sheet (1624×986): Fornax, Chorus, Portcullis, Proliferatrix
  ch4/sheet_end.png       Ch4 well/ending art sheet (1624×986): well rings/shatter, rescue, escape, dawn
  ch4/*.png               all 27 final Ch4 capture frames (800×600; listed in §3)
  ingame/*.png            8 final in-game frames: Ch2 Aggregatrix, Ch3 explore/cutscene/complete,
                          Ch4 zone1 / boss1 / well / complete (800×600)
  before_after_ui.png     optional: 9 same-screen before→after pairs (pre-UI-round 09:44 → final)
  selftest_final.log      verbatim final `--selftest` log: 94 PASS / 0 FAIL, RESULT: PASS
  make_before_after_ui.py optional generator for before_after_ui.png (needs the /tmp baseline dirs)

The 22 UI screens (final, numbered as the selftest dump):
  01_start                 START — ice-white title, ink-glass menu, amber selection, Ver 1.3.2
  02_load_slots            LOAD GAME — two-line slot rows; long date/chapter/HP strings no longer overflow
  03_pause_menu            PAUSE (empty history)
  04_save_slots            SAVE GAME from pause
  05_file_browser          FILE BROWSER — path breathing room fixed
  06_autosave_failed       pause + AUTOSAVE FAILED - WILL RETRY (no world float ghost)
  07_game_saved            save screen + GAME SAVED toast (no world float ghost)
  08_saved_toast_pause     pause + GAME SAVED toast
  09_options               OPTIONS — AIM ASSIST / VOICE LANG / REDUCE SHAKE / REDUCE FLASH / SOUND
  10_chapter               CHAPTER SELECT — 5 rows, OPEN/LOCKED, amber selection
  11_narration             Ch3 opening narration page 4 (12 page dots, amber current)
  12_gameover              GAME OVER — controlled crimson
  13_mission_complete      MISSION COMPLETE — mint accent, ice title, amber selection
  14_sound                 SOUND — cold slider tracks; amber boost/level fill, cyan EQ cut
  15_slot_states           slot stress: BACKUP, OLD v9, NEWER v11, DAMAGED, long chapter, 5-digit score,
                           half HP, EMPTY
  16_slot_confirm          longest confirm-box text
  17_pause_history         pause + dialogue history, semantic speaker colours
  18_ch1_hud               Ch1 HUD (SCORE:75, 7/10 red segments, 50% mint energy) + left dialogue
  19_ch2_hud               Ch2 HUD (SCORE:25, 4.5 hearts incl. half heart, mint pulse, white charge)
  20_ch2_dialogue          Ch2 chase + active radio dialogue (mint-ice AI speaker, ink legibility plate)
  21_countdown             pause resume countdown — cold ring, amber remaining arc, ice digit
  22_narration_ch4         Ch4 opening narration page 2 (5 page dots, amber current)

  ingame/ (final in-game frames; 800×600):
    05_aggregatrix_final.png   Ch2 AGGREGATRIX — final Cold Glass HP bar + HUD
    08_ch3_explore.png         Ch3 exploration (final art)
    08b_ch3_cutscene.png       Ch3 2F ending cutscene (final art)
    08c_ch3_complete.png       Ch3 MISSION COMPLETE
    09_ch4_zone1.png           Ch4 ZONE 1 THE THROAT
    09b_ch4_boss1.png          Ch4 FORNAX (boss 1)
    09c_ch4_well.png           Ch4 THE WELL
    09d_ch4_complete.png       Ch4 MISSION COMPLETE

---------------------------------------------------------------------------------------------------------
2. WHAT THE COLD GLASS UI / CH4 ROUND CHANGED
---------------------------------------------------------------------------------------------------------
  "Cold Glass, Quiet Signal": one shared terminal look across the whole project — ink-glass panels,
  steel/ice hairlines, ice-white titles, amber selection/focus, mint enabled/success/energy,
  cyan info, crimson danger, violet mirror/echo. New ui_style.h (231 lines) + restyled ui.h,
  save_menu.h, narration.h, dialogue.h, ch2_hud.h, ch4 HUD, game.h menus. The old saturated-green
  flood is gone; amber is reserved for selection/interactive; load rows are two-line and fit even
  BACKUP / OLD / NEWER / DAMAGED; pause world floats are suppressed; map legend is 3 rows; the
  `[YOU]` chip moved to the tile header row. Gameplay/state/timings/text/save are unchanged.

  Ch4 (ch4_nest.h, 3 visual rounds r2 → r3 → final; 27 final frames): full art pass — backgrounds
  (throat, church, gate, well, escape, dawn), entities/obstacles, all 3 mid-bosses + Proliferatrix
  + well shell, rescue/escape/ending overlays; controlled crimson/amber/violet on ink, steel/cyan
  linework; drawScreenFx now consumes flashTimer (ring 20 / shell 40; α=min(255,timer×4)); REDUCE
  FLASH ×0.35; ch4_smoke 15/0; Ch4 self-test perf 1.79–2.69 ms (10 scenarios, incl. HUD).

  Key same-frame metrics (before → after; "before" = 12-26 pre-Cold-Glass capture):
    in-room UI (19 Ch3 ui_* frames, /tmp metrics_compare):
      lum 38.19 → 25.16 · warm 7.24 → 1.34% · gold 0.80 → 0.35% · edge 12.28 → 8.05 ·
      hiEdge 16.44 → 10.20
    9 shared UI screens 01–09 (mean, /tmp/art_metrics.py definitions):
      hiSat 76.21 → 47.97% (green flood → steel/ice; amber only on selection) · warm 0.05 → 0.51% ·
      cool 0.37 → 1.41% · edge 4.78 → 5.24 · hiEdge 6.15 → 5.84 · lum 14.26 → 14.31
    Ch4 (25 shared before/final frames, /tmp/art_metrics.py):
      lum 42.87 → 25.46 · warm 7.66 → 1.64% · gold 0.70 → 0.25% · red 5.16 → 0.80% ·
      hiSat 37.54 → 63.13% · edge 3.21 → 3.54 · hiEdge 2.47 → 3.50
    Ch2 reference: lab 16.7 / 3.8, gate 17.7 / 3.8, Aggregatrix 19.5 / 5.4, ending 19.7 / 3.2 (lum / warm%).
    before_after_ui.png shows the 9 old→new UI screens with labels (pre-UI-round 09:44 capture —
    old green menu style — vs final selftest 10:46).

---------------------------------------------------------------------------------------------------------
3. CH4 FINAL FRAMES (ch4/, 27; 800×600; 3 rounds r2/r3/final; all final art)
---------------------------------------------------------------------------------------------------------
  campaign:   intro_090 · zone1_170 · zone2_170 · zone3_170 · cp1_banner
  bosses:     boss1_sealed · boss1_exposed · boss2_sealed · boss2_exposed ·
              boss3_tele · boss3_active · boss3_exposed
  pro:        pro_partial · pro_ring · pro_escape_early · pro_escape_late
  well:       well_rings · well_ringbreak · well_seam · well_shatter_072 · well_shatter_128
  ending:     rescue_055 · rescue_066 · escape_150 · escape_320 · finished_skip · finished_flash60
  Sheets:     sheet_campaign.png · sheet_bosses.png · sheet_end.png (three 1624×986 contact sheets)

---------------------------------------------------------------------------------------------------------
4. GATES (final code, 2026-12-26)
---------------------------------------------------------------------------------------------------------
  make -B exit 0, 0 warnings; -Wall -Wextra 10 (same as baseline; 0 in new/restyled UI and Ch4)
  --selftest 94/0 PASS — selftest_final.log   ·  ch4_smoke 15/0  ·  accessibility_test 78/0
  ch3_qa --all 235 shots / 513 checks / 0 failed  ·  ch3_smoke 6076/0 (13,553 frames / 17 AUTO)
  ch3_lock_graph 1,295/0 · save_system_test 122/0 · audio_sfx_variation 69/0
  --cutscene-qa 62/62 byte-identical · --cutscene-audio 4680f / 78.0 s (sha unchanged)
  --mknodes 35/35 + reload 35 (v10) · Ch4 self-test perf 1.79–2.69 ms
  All screenshots are from the final build (after the last art/UI edit); 800×600 except the labelled sheets.

---------------------------------------------------------------------------------------------------------
5. PROVENANCE
---------------------------------------------------------------------------------------------------------
  All captures are from /tmp/huntress_2026-12-26_ui/ (2026-12-26):
    selftest_shots/ (22 PNG, 10:46) → 01..22_*.png
    contact_ui_final.png         → contact_ui_final.png
    ch4_final/*.png (27)         → ch4/*.png;  sheet_campaign/sheet_bosses/sheet_end.png → ch4/
    ingame_selftest/08*,09* (7)  → ingame/;  05_aggregatrix_final.png (top level) → ingame/
    selftest_final.log           → selftest_final.log
  before_after_ui.png: before = /tmp/sfss_shots_png/ (2026-12-26 09:44, pre-UI-round old style);
    after = /tmp/huntress_2026-12-26_ui/selftest_shots/.  Other pre-final snapshots
    (/tmp/sfss_shots_baseline 10:00, /tmp/sfss_shots 10:06, /tmp/sfss_shots_ui 10:10) were
    intermediate UI-round captures and are history only — not shipped.
  There are no old v1.3.1 UI/Ch4 frames in this directory. Ch3 final-art evidence: ../v1.3.2_ch3/.
  Old v1.3.1 UI/Ch4 shots are history and must not be reused for v1.3.2.
  Docs: README.md (What's New / QA), docs/CH3_ART_UPGRADE.md §12,
  docs/CH3_EASTERN_PALACE_REMAKE.md §11.8, DEVELOPMENT_LOG.md 2026-12-26.
