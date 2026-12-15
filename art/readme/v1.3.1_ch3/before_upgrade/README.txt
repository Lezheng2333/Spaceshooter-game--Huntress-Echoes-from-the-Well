CH3 ART OVERHAUL — PRE-UPGRADE BASELINE (BEFORE)
=================================================
Captured on: 2026-12-15 13:55 (old art: ch3_art.h 10:10 / ch3_paint.h 10:06 /
ch3_cinema.h 10:12; room data: ch3_rooms.h 13:51 — i.e. the authoritative
post-prop-move room layout: 1L mirror pools at (150/650,430), 1H wall pillars at
(150/650,112), 1B bridge posts at (348/452,236/394)).

Why this snapshot instead of /tmp/ch3_before_artup (13:49): that archive was
taken before the 13:51 room prop moves. This baseline was re-captured with
tests/ch3_qa.cpp on the current 13:51 room data + old art, so before/after pairs
compare identical geometry. (/tmp/ch3_before_artup is kept as the historical
13:49 archive; before_upgrade/curated/ holds the 11 old README images.)

Contents
--------
  shots/                         180 baseline PNGs, same names as after-upgrade
                                 shots (91 tour + 89 affordance aff_*)
  before_rooms_contact.png       40 room/puzzle shots
  before_boss_contact.png        9 boss shots
  before_cutscene_contact.png    18 cutscene frames
  before_lock_contact.png        9 lock-on/beam shots
  before_ui_contact.png          15 UI/prompt shots
  before_affordance_contact.png  89 affordance shots (idle / near / revealed /
                                 pressed / trap / door states)
  perf_before.txt                software-renderer perf baseline (see below)
  shot_manifest_before.txt       name <TAB> description for all 180 shots
  curated/                       the 11 README-referenced images as they were
                                 before the upgrade (will be refreshed at final)

Baseline perf (tests/ch3_qa.cpp --bench --tag=before; 800x600,
SDL_RENDERER_SOFTWARE, headless, clang default flags = same as Makefile
(no -O), warmup=40 + 160 measured frames per scenario; draw-only ms/frame):
  1A_intro         avg 7.57   p95 7.82
  1D_skulls        avg 6.51   p95 6.72
  1O_lit           avg 7.89   p95 8.11
  1P_shard         avg 4.38   p95 4.43
  2B_plates        avg 4.51   p95 4.59
  2C_orbs          avg 4.81   p95 4.92
  2E_swarm         avg 4.99   p95 5.12
  1J_ambush        avg 5.35   p95 5.52
  2F_boss_p3       avg 6.87   p95 7.81
  2F_cutscene_500  avg 11.11  p95 11.24
(Full numbers incl. update/frame-avg in perf_before.txt. Budget: avg_draw < 12 ms.)

Baseline gates at capture time: make exit 0; --selftest 71 PASS / 0 FAIL;
tests/ch3_smoke.cpp 2830 passed / 0 failed; tests/ch4_smoke.cpp PASS;
tests/ch3_qa.cpp 180 shots exit 0 (affordance checks 45 passed / 0 failed).

Baseline visual findings (old art; handed to art-palace/art-cinema):
  · 1O dark: unlit braziers and the gold key bearer are barely readable in the
    dark overlay; the player's own glow halo washes the target when standing
    next to a brazier / the key bearer (aff_1O_brazier_near,
    aff_1O_keybearer_idle, aff_1O_keybearer_near).
  · 1L floor tile already renders as a fully lit cyan beacon at idle — idle vs
    nearby vs pressed states are not visually differentiated
    (aff_1L_tile_idle / _near / _pressed). Left/right floor mirror pools at
    (150/650,430) read as upright glass panels rather than walkable floor
    (aff_1L_mirrorpool_near).
  · 1C shard pickup float "ENERGY TRIGGER SHARD" clips at the right edge when
    the 1C chest is opened near the E wall (player x≈690; aff_1C_chest_opened).
  · 1H wall pillars (150/650,112) and 1B bridge posts (348/452,236/394) are
    faint / barely differentiated from background trim (aff_1H_pillars_near,
    aff_1B_posts_near).
  · 2B/2C plates: neutral pre-press confirmed programmatically (roomPlates==0
    before stepping); arrow glyphs are drawn on all plates equally (no correct/
    trap pre-highlight) — keep neutral in the upgrade.

POST-BASELINE (non-art) CHANGES MADE BY LEAD AFTER 13:55 (so before/after pairs
differ in these too, not only in art):
  · Game::drawFloatingTexts() now clamps each float's x into [8, 800-8]
    (width = len*18) — fixes 1C shard float clipping at the E wall.
  · collectShard() now spawns a second line: "+2 HP - PURGE BOLTS - STUN"
    (at py-40; the first "ENERGY TRIGGER SHARD" is at py-24 — verified in QA
    that these two 21px-tall lines overlap by ~5px; reported to lead).
  · buildView() prompts enriched: [E] OPEN THE BIG CHEST - PRISM CANNON,
    [E] OPEN CHEST - ENERGY SHARD, [E] CLAIM THE BIG KEY, STEP ON THE SWITCH /
    FLOOR TILE / DARK BRIDGE SLAB / A FLOOR PLATE|GLYPH, fallbacks
    TEST THE FLOOR PLATES|GLYPHS - ONE OPENS THE WAY, 1N CLEAR THE ROOM TO
    UNLOCK THE TILE / STEP ON THE TILE TO DROP THE CHEST, urn hints
    SHOOT THE URN / - A KEY LIES WITHIN / - A SWITCH LIES BELOW, 1O
    [SPACE] LIGHT THE BRAZIERS - N / 4 + [SPACE] SHOOT THE BRAZIER,
    2D/2E DEFEAT EVERY ENEMY TO OPEN THE WAY, 2D crimson hint, 1O
    THE GILDED EYEGORE HOLDS A KEY, 1P ENERGY TRIGGER SHARD: +2 HP, PURGE, STUN.
  · Public QA hook: Ch3GlassPalace::qaPrompt() (used by 115 prompt assertions).
  · Reported nit (still open at baseline README time): 2C has no enemies, and
    rs.cleared is only set in onEnemyKilled(), so the 2C fallback prompt
    TEST THE FLOOR GLYPHS - ONE OPENS THE WAY never clears after the correct
    glyph opens the W door (same for 2B until all Eyegores are dead).

NOTE — Map/Compass feature (save v9, landed 14:11) is NOT in this baseline:
  · 1G chest is now CHEST_MAP (Palace Map + shard 1, dual reward) and 1K is
    CHEST_COMPASS (Compass + shard 2); 1C/1P stay shard-only. Prompts:
    1G `[E] OPEN CHEST - PALACE MAP`, 1K `[E] OPEN CHEST - COMPASS`.
  · New: TAB/M map overlay (freezes gameplay, E closes), compass HUD chips +
    wayfinder + ping, HUD Map/Compass chips, 2F wayfinder; save v9 adds
    hasMap/hasCompass/mapOpen.
  · Baseline 1G/1K chests are old reward-shard visuals; new art adds
    map-scroll / compass icons to those chests (see after shots
    map_1G_map_chest / map_1K_compass_chest). Shard pickup floats are now two
    lines at py-24 / py-50 (26px apart).
  · Geometry for before/after pairs is still the 13:51 room data vs final
    (room layouts unchanged since; only art/rewards/prompts changed).
