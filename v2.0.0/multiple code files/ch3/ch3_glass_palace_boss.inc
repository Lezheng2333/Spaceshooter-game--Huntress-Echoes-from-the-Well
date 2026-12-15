// ============================================================================
// ch3_glass_palace_boss.inc — 2F 镜之布莱萨 Boss 战 + 击破过场
//   （被 ch3_glass_palace.h 包含在类内）
// ============================================================================

// ----------------------------------------------------------------------------
// 入场 / 重开
// ----------------------------------------------------------------------------
void startBoss(AudioEngine& audio) {
    roomId = ch3::R_2F;
    rooms[ch3::R_2F].visited = true;
    phase = ch3::PH_BOSS; phaseTimer = 0; roomTimer = 0;
    mapOpen = false; mapPingTimer = 0; mapPingRoom = -1; lastPingRoom = ch3::R_2F;
    if (roomFade < 18) roomFade = 18;
    roomNameTimer = 0;
    px = 400; py = 505; facing = 1; walkPhase = 0;
    invFrames = 40; hp = maxHp; deadTimer = 0; deadFade = 0;
    clearLock(); lockHeldPrev = false; beamTimer = 0; chainFlash = 0; suppressLock = 0; lockCooldown = 0;
    enemies.clear(); pBullets.clear(); eBullets.clear(); pickups.clear(); hazards.clear(); clones.clear();
    boss = ch3::Ch3BossState();
    boss.hp = ch3::BOSS_MAX_HP; boss.maxHp = ch3::BOSS_MAX_HP;
    boss.state = 1; boss.stateTimer = 0; boss.introStep = 0; boss.phase = 0;
    boss.x = 400; boss.y = 150; boss.untargetable = 1; boss.mirrorGlow = 0;
    boss.teleportTimer = 480;
    cutscene.reset();
    bossIntroQueued = false;
    clonesTimer = 0; bossLaserTick = 0;
    entryDoorPair = ch3::LB_PAIR_27;
    autoSaveRequest = true;
    audio.sndBossEntrance();
    audio.sndMirrorRipple();
}

void respawnBoss(AudioEngine& audio) {
    deadTimer = 0; hp = maxHp; invFrames = 150;
    clearLock(); lockHeldPrev = false; beamTimer = 0; chainFlash = 0; suppressLock = 0; lockCooldown = 0;
    eBullets.clear(); pBullets.clear(); clones.clear();
    boss = ch3::Ch3BossState();
    boss.hp = ch3::BOSS_MAX_HP; boss.maxHp = ch3::BOSS_MAX_HP;
    boss.state = 1; boss.stateTimer = 0; boss.introStep = 0; boss.phase = 0;
    boss.x = 400; boss.y = 150; boss.untargetable = 1; boss.mirrorGlow = 0;
    boss.teleportTimer = 480;
    bossIntroQueued = false; clonesTimer = 0;
    cutscene.reset();
    px = 400; py = 505; facing = 1;
    phase = ch3::PH_BOSS; phaseTimer = 0; roomTimer = 0;
    roomFade = 22;
}

// ----------------------------------------------------------------------------
// 镜分身
// ----------------------------------------------------------------------------
void spawnClones(int count) {
    clones.clear();
    for (int i = 0; i < count; ++i) {
        ch3::Ch3Clone c;
        double a = 2.0 * ch3::PI * i / std::max(1, count) + 0.5;
        c.x = boss.x + std::cos(a) * 72.0;
        c.y = boss.y + std::sin(a) * 46.0;
        c.x = ch3::clampd(c.x, 150.0, 650.0);
        c.y = ch3::clampd(c.y, 170.0, 320.0);
        c.timer = 0; c.life = 460; c.flashTimer = 0; c.active = 1;
        c.id = i + 1; c.phase = i * 1.7 + 0.4;
        clones.push_back(c);
    }
    clonesTimer = 420;
}

void updateClones() {
    int alive = 0;
    for (size_t i = 0; i < clones.size(); ++i) {
        ch3::Ch3Clone& c = clones[i];
        if (!c.active) continue;
        c.timer++; c.life--;
        if (c.life <= 0) { c.active = 0; continue; }
        double a = c.phase + animTimer * 0.022;
        double tx = boss.x + std::cos(a) * 74.0;
        double ty = boss.y + std::sin(a) * 44.0;
        tx = ch3::clampd(tx, 140.0, 660.0);
        ty = ch3::clampd(ty, 168.0, 330.0);
        c.x += (tx - c.x) * 0.085;
        c.y += (ty - c.y) * 0.085;
        alive++;
    }
    if (boss.state == 2 && boss.phase >= 1) {
        if (clonesTimer > 0) clonesTimer--;
        if (alive == 0 && clonesTimer <= 0) spawnClones(boss.phase == 1 ? 2 : 3);
    }
}

// ----------------------------------------------------------------------------
// Boss 弹幕 / 激光
// ----------------------------------------------------------------------------
void bossFireFan(AudioEngine& audio, int count, double spread, double speed) {
    double ang = std::atan2(py - boss.y, px - boss.x);
    for (int k = -(count / 2); k <= count / 2; ++k)
        addEnemyBolt(boss.x, boss.y, ang + k * spread, speed, ch3::BK_BOSS_BOLT, 1);
    audio.sndEnemyShoot();
}

void bossFireRing(AudioEngine& audio, int count, double speed, double offset) {
    for (int i = 0; i < count; ++i)
        addEnemyBolt(boss.x, boss.y, offset + 2.0 * ch3::PI * i / count, speed, ch3::BK_BOSS_BOLT, 1);
    audio.sndEnemyShoot();
}

void updateBossLaser(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    if (boss.laserWarn > 0) {
        boss.laserWarn--;
        if (boss.laserWarn == 0) {
            boss.laserActive = (boss.phase == 0) ? 76 : (boss.phase == 1 ? 84 : 92);
            audio.sndBossLaser();
            startShake(8);
        }
        return;
    }
    if (boss.laserActive > 0) {
        boss.laserActive--;
        boss.laserAngle += boss.laserSweep;
        double rad = boss.laserAngle * ch3::D2R;
        double ex = boss.x + std::cos(rad) * 580.0;
        double ey = boss.y + std::sin(rad) * 580.0;
        if (invFrames <= 0 && qaInvincible <= 0) {
            if (ch3::segDist2(px, py, boss.x, boss.y, ex, ey) < 15.0 * 15.0) {
                damagePlayer(audio, pm, ft);
            }
        }
        if (boss.laserActive == 0) {
            boss.attackTimer = 0;
            boss.attackPattern = 0;
        }
    }
}

void updateBossAttacks(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    if (boss.laserWarn > 0 || boss.laserActive > 0) {
        updateBossLaser(audio, pm, ft);
        return;
    }
    const int interval = (boss.phase == 0) ? 104 : (boss.phase == 1 ? 88 : 70);
    if (boss.attackTimer == 0) {
        static const int SEQ0[4] = {0, 1, 0, 2};
        static const int SEQ1[5] = {0, 1, 2, 0, 1};
        static const int SEQ2[6] = {1, 0, 2, 1, 0, 2};
        int idx = 0, len = 4;
        if (boss.phase == 0) { len = 4; idx = boss.attackStep % len; boss.attackPattern = SEQ0[idx]; }
        else if (boss.phase == 1) { len = 5; idx = boss.attackStep % len; boss.attackPattern = SEQ1[idx]; }
        else { len = 6; idx = boss.attackStep % len; boss.attackPattern = SEQ2[idx]; }
        boss.attackStep++;
        if (boss.attackPattern == 2) {
            double aim = std::atan2(py - boss.y, px - boss.x) * 180.0 / ch3::PI;
            boss.laserWarn = (boss.phase == 0) ? 52 : (boss.phase == 1 ? 46 : 40);
            boss.laserActive = 0;
            if (boss.attackStep % 2 == 0) {
                boss.laserAngle = aim + 34.0;
                boss.laserSweep = -(boss.phase == 0 ? 0.95 : (boss.phase == 1 ? 1.10 : 1.30));
            } else {
                boss.laserAngle = aim - 34.0;
                boss.laserSweep = (boss.phase == 0 ? 0.95 : (boss.phase == 1 ? 1.10 : 1.30));
            }
            audio.sndBossLaserCharge();
            return;
        }
    }
    boss.attackTimer++;
    if (boss.attackPattern == 0) {
        if (boss.attackTimer == 18 || boss.attackTimer == 44 || (boss.phase == 2 && boss.attackTimer == 68)) {
            int n = (boss.phase == 0) ? 3 : (boss.phase == 1 ? 3 : 5);
            double spread = (boss.phase == 2) ? 0.20 : 0.16;
            double sp = (boss.phase == 2) ? 3.5 : 3.1;
            bossFireFan(audio, n, spread, sp);
        }
    } else if (boss.attackPattern == 1) {
        if (boss.attackTimer == 14 || boss.attackTimer == 48) {
            int n = (boss.phase == 0) ? 10 : (boss.phase == 1 ? 12 : 14);
            double sp = (boss.phase == 0) ? 2.3 : (boss.phase == 1 ? 2.5 : 2.7);
            double off = boss.spin * 1.4 + (boss.attackTimer == 48 ? 0.28 : 0.0);
            bossFireRing(audio, n, sp, off);
        }
    }
    if (boss.attackTimer >= interval) {
        boss.attackTimer = 0;
        boss.attackPattern = 0;
    }
}

// ----------------------------------------------------------------------------
// 伤害 / 阶段 / 击破
// ----------------------------------------------------------------------------
void damageBoss(int dmg, AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft,
                DialogueSystem& dlg, bool& targetDied) {
    (void)dlg;
    if (phase != ch3::PH_BOSS || boss.defeated) { targetDied = (boss.defeated != 0); return; }
    boss.hp -= dmg;
    if (boss.hp < 0) boss.hp = 0;
    boss.flashTimer = 12;
    boss.hitsTaken++;
    audio.sndBossHit();
    pm.spawnExplosion(boss.x, boss.y, 18);
    startShake(14);
    char buf[24];
    snprintf(buf, sizeof(buf), "-%d", dmg);
    ft.spawn((float)boss.x, (float)boss.y - 32.0f, buf, 255, 160, 170);

    if (boss.hp <= 0) {
        targetDied = true;
        triggerBossDefeat(audio, pm, ft);
        return;
    }
    int newPhase = 0;
    if (boss.hp <= ch3::BOSS_MAX_HP / 3) newPhase = 2;
    else if (boss.hp <= ch3::BOSS_MAX_HP * 2 / 3) newPhase = 1;
    if (newPhase > boss.phase) {
        boss.phase = newPhase;
        boss.state = 3; boss.stateTimer = 0; boss.untargetable = 1; boss.invuln = 999;
        boss.attackTimer = 0; boss.attackStep = 0; boss.attackPattern = 0;
        boss.laserWarn = 0; boss.laserActive = 0; boss.staggerTimer = 0;
        boss.teleportTimer = (boss.phase == 2) ? 300 : 360;
        eBullets.clear();
        clones.clear();
        clonesTimer = 0;
        audio.sndBossEnrage();
        audio.sndBossTeleport();
        startShake(22);
        whiteFlash = std::max(whiteFlash, 95);
        pm.spawnExplosion(boss.x, boss.y, 26);
        for (int i = 0; i < 10; ++i) {
            double a = 2.0 * ch3::PI * i / 10.0;
            pm.spawnWhiteParticle(boss.x + std::cos(a) * 34.0, boss.y + std::sin(a) * 34.0,
                                  std::cos(a) * 1.6, std::sin(a) * 1.6, 16);
        }
    } else {
        boss.state = 4; boss.stateTimer = 0; boss.staggerTimer = 24;
        boss.untargetable = 1; boss.invuln = 18;
        boss.laserWarn = 0; boss.laserActive = 0;
        for (int i = 0; i < 8; ++i) {
            double a = 2.0 * ch3::PI * i / 8.0 + 0.3;
            pm.spawnWhiteParticle(boss.x + std::cos(a) * 22.0, boss.y + std::sin(a) * 22.0,
                                  std::cos(a) * 1.2, std::sin(a) * 1.2, 14);
        }
    }
}

void triggerBossDefeat(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    if (boss.defeated) return;
    boss.hp = 0;
    boss.defeated = 1;
    boss.state = 5; boss.stateTimer = 0;
    boss.untargetable = 1; boss.invuln = 999;
    boss.laserWarn = 0; boss.laserActive = 0;
    phase = ch3::PH_DYING; phaseTimer = 0;
    cutscene.reset();
    cutscene.frame = 0; cutscene.beat = 0; cutscene.line = -1;
    clearLock(); beamTimer = 0; chainFlash = 0; chainCount = 0;
    pBullets.clear(); eBullets.clear(); clones.clear(); pickups.clear(); hazards.clear();
    invFrames = 999;
    hp = maxHp;
    autoSaveRequest = true;
    audio.sndMirrorShatter();
    audio.sndBossEnrage();
    startShake(30);
    whiteFlash = std::max(whiteFlash, 110);
    pm.spawnExplosion(boss.x, boss.y, 34);
    for (int i = 0; i < 18; ++i) {
        double a = 2.0 * ch3::PI * i / 18.0 + 0.2;
        double rr = 24.0 + (i % 4) * 14.0;
        pm.spawnWhiteParticle(boss.x + std::cos(a) * rr, boss.y + std::sin(a) * rr,
                              std::cos(a) * 2.2, std::sin(a) * 2.2, 22);
    }
    ft.spawn(400.0f, 280.0f, "MIRROR BRYSSA FALLS", 230, 240, 255);
}

// ----------------------------------------------------------------------------
// Boss 房内的玩家子弹 / 接触
// ----------------------------------------------------------------------------
void updateBossPlayerBullets(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    for (size_t i = 0; i < pBullets.size(); ++i) {
        ch3::Ch3Bullet& b = pBullets[i];
        if (!b.active) continue;
        b.x += b.vx; b.y += b.vy; b.age++; b.life--;
        if (b.life <= 0 || b.x < 0 || b.x > ch3::SCREEN_W || b.y < 0 || b.y > ch3::SCREEN_H) { b.active = 0; continue; }
        if (pointBlocked(b.x, b.y)) { b.active = 0; pm.spawnWhiteParticle(b.x, b.y, b.vx * 0.12, b.vy * 0.12, 5); continue; }
        if (boss.state == 2 && boss.untargetable <= 0) {
            double dx = b.x - boss.x, dy = b.y - boss.y;
            if (dx * dx + dy * dy < 31.0 * 31.0) {
                b.active = 0;
                pm.spawnWhiteParticle(b.x, b.y, -b.vx * 0.3, -b.vy * 0.3, 8);
                if (immuneHintTimer <= 0) {
                    audio.sndShieldHit();
                    ft.spawn((float)boss.x, (float)boss.y - 34.0f, "REFLECTED", 255, 200, 210);
                    immuneHintTimer = 40;
                }
            }
        }
    }
}

// ----------------------------------------------------------------------------
// Boss 主循环
// ----------------------------------------------------------------------------
void updateBoss(const Uint8* keys, bool shiftNow, AudioEngine& audio, ParticleManager& pm,
                DialogueSystem& dlg, FloatingTextManager& ft) {
    if (deadTimer > 0) {
        deadTimer--;
        if (deadTimer <= 0) respawnBoss(audio);
        return;
    }

    // ---- 登场 ----
    if (boss.state == 1) {
        if (!bossIntroQueued) {
            bossIntroQueued = true;
            boss.stateTimer = 0;
            dlg.queueDialogue("Mirror Bryssa", "You came all this way... for a reflection?");
            dlg.queueDialogue("Bryssa", "You're not me.");
            dlg.queueDialogue("Mirror Bryssa", "I'm what stayed behind. The part that kept the shards.");
            dlg.queueDialogue("Bryssa", "Then I'll take them back.");
            dlg.start();
            audio.sndDarkBryssaTalk();
            return;
        }
        boss.stateTimer++;
        boss.mirrorGlow = ch3::clampi(boss.stateTimer * 4, 0, 255);
        boss.x = 400;
        if (boss.stateTimer < 25) { boss.introStep = 0; boss.y = 150; }
        else if (boss.stateTimer < 50) { boss.introStep = 1; boss.y = 150; }
        else if (boss.stateTimer < 75) {
            boss.introStep = 2;
            boss.y = ch3::lerp(150.0, 196.0, (boss.stateTimer - 50) / 25.0);
        } else {
            boss.introStep = 3;
            boss.y = ch3::lerp(196.0, 220.0, ch3::clamp01((boss.stateTimer - 75) / 25.0));
        }
        if (boss.stateTimer >= 100) {
            boss.state = 2; boss.untargetable = 0; boss.invuln = 0;
            boss.x = 400; boss.y = 220; boss.mirrorGlow = 255;
            boss.attackTimer = 0; boss.attackStep = 0; boss.attackPattern = 0;
            boss.teleportTimer = 480;
            boss.timer = 0;
            clonesTimer = 0;
            audio.sndMirrorRipple();
            startShake(8);
        }
        lockHeldPrev = shiftNow;
        return;
    }

    // ---- 阶段转场 ----
    if (boss.state == 3) {
        boss.stateTimer++;
        boss.untargetable = 1;
        movePlayerInput(keys);
        updateEnemyBullets(audio, pm, ft);
        if (boss.stateTimer >= 84) {
            boss.state = 2; boss.untargetable = 0; boss.invuln = 0;
            boss.attackTimer = 0; boss.attackStep = 0; boss.attackPattern = 0;
            boss.teleportTimer = (boss.phase == 2) ? 300 : 360;
            clonesTimer = 0;
            if (boss.phase >= 1) spawnClones(boss.phase == 1 ? 2 : 3);
            audio.sndMirrorRipple();
            startShake(10);
        }
        lockHeldPrev = shiftNow;
        return;
    }

    // ---- 受击僵直 ----
    if (boss.state == 4) {
        boss.stateTimer++;
        if (boss.staggerTimer > 0) boss.staggerTimer--;
        movePlayerInput(keys);
        updateEnemyBullets(audio, pm, ft);
        updateBossPlayerBullets(audio, pm, ft);
        if (boss.stateTimer >= 24) {
            boss.state = 2; boss.untargetable = 0; boss.invuln = 0; boss.staggerTimer = 0;
            boss.attackTimer = 0;
            if (boss.teleportTimer < 150) boss.teleportTimer = 150;
            audio.sndMirrorRipple();
        }
        lockHeldPrev = shiftNow;
        return;
    }

    if (boss.state != 2) { lockHeldPrev = shiftNow; return; }

    // ---- 战斗 ----
    boss.timer++;
    boss.spin += 0.035;
    if (boss.flashTimer > 0) boss.flashTimer--;
    if (boss.invuln > 0) boss.invuln--;

    bool fire = keys[SDL_SCANCODE_SPACE] != 0;
    movePlayerInput(keys);
    px = ch3::clampd(px, 92.0, 708.0);
    py = ch3::clampd(py, 172.0, 528.0);

    if (fire && basicCooldown <= 0) fireBasic(audio);

    updateClones();

    // 潜镜 / 瞬移
    if (boss.untargetable > 0) {
        boss.untargetable--;
        boss.laserWarn = 0; boss.laserActive = 0;
        boss.attackTimer = 0;
        if (boss.untargetable == 0) {
            boss.x = ch3::clampd(800.0 - px + ((boss.attackStep % 2) ? 36.0 : -36.0), 185.0, 615.0);
            boss.y = ch3::clampd(218.0 + (py - 500.0) * 0.24, 176.0, 296.0);
            audio.sndMirrorRipple();
            for (int i = 0; i < 8; ++i) {
                double a = 2.0 * ch3::PI * i / 8.0;
                pm.spawnWhiteParticle(boss.x + std::cos(a) * 18.0, boss.y + std::sin(a) * 18.0,
                                      std::cos(a) * 1.2, std::sin(a) * 1.2, 12);
            }
            startShake(6);
        }
    } else {
        if (boss.teleportTimer > 0) boss.teleportTimer--;
        if (boss.teleportTimer <= 0) {
            boss.untargetable = 64;
            boss.teleportTimer = (boss.phase == 0) ? 500 : (boss.phase == 1 ? 390 : 310);
            boss.laserWarn = 0; boss.laserActive = 0;
            boss.attackTimer = 0; boss.attackPattern = 0;
            boss.x = ch3::clampd(800.0 - px + ((boss.attackStep % 2) ? 46.0 : -46.0), 185.0, 615.0);
            boss.y = ch3::clampd(205.0 + (py - 500.0) * 0.22, 178.0, 280.0);
            audio.sndBossTeleport();
            for (int i = 0; i < 12; ++i) {
                double a = 2.0 * ch3::PI * i / 12.0;
                pm.spawnWhiteParticle(boss.x + std::cos(a) * 26.0, boss.y + std::sin(a) * 26.0,
                                      std::cos(a) * 1.4, std::sin(a) * 1.4, 14);
            }
        } else {
            // 镜像走位：她始终在玩家对面的镜像位置附近（黑暗林克式镜像）
            double tx = ch3::clampd(800.0 - px, 185.0, 615.0);
            double ty = ch3::clampd(220.0 + (py - 500.0) * 0.25, 176.0, 292.0);
            double dx = tx - boss.x, dy = ty - boss.y;
            double d = std::sqrt(dx * dx + dy * dy);
            double sp = (boss.phase == 0) ? 1.25 : (boss.phase == 1 ? 1.65 : 2.05);
            if (d > 1.0) {
                double step = std::min(sp, d);
                boss.x += dx / d * step;
                boss.y += dy / d * step;
            }
            boss.x += std::sin(boss.spin * 0.7) * 0.45;
            boss.y += std::cos(boss.spin * 0.9) * 0.30;
            boss.x = ch3::clampd(boss.x, 180.0, 620.0);
            boss.y = ch3::clampd(boss.y, 174.0, 300.0);
            updateBossAttacks(audio, pm, ft);
        }
    }

    updateBossPlayerBullets(audio, pm, ft);
    updateEnemyBullets(audio, pm, ft);

    updateLock(shiftNow, audio, pm, ft, dlg);
    if (phase != ch3::PH_BOSS) return;   // 开炮击破 → 进入 DYING

    // 接触伤害
    if (boss.state == 2 && boss.untargetable <= 0 && invFrames <= 0 && qaInvincible <= 0) {
        double dx = boss.x - px, dy = boss.y - py;
        if (dx * dx + dy * dy < 30.0 * 30.0) damagePlayer(audio, pm, ft);
    }
}

// ----------------------------------------------------------------------------
// 击破：2F 镜面碎裂（120 帧）→ 过场
// ----------------------------------------------------------------------------
void updateDying(AudioEngine& audio, ParticleManager& pm, DialogueSystem& dlg, FloatingTextManager& ft) {
    (void)dlg; (void)ft;
    phaseTimer++;
    boss.stateTimer++;
    boss.timer++;
    int f = phaseTimer;
    cutscene.frame = f;
    cutscene.beat = 0;
    cutscene.line = -1;
    cutscene.lineAge = 0;
    cutscene.mirrorClear = 0;
    cutscene.darkDissolve = ch3::clampi(f / 8, 0, 12);
    cutscene.crack = ch3::clampi(f * 100 / 140, 0, 22);
    cutscene.shatter = ch3::clampi(f * 100 / 160, 0, 60);
    cutscene.eyeOpen = ch3::clampi(100 - f, 0, 100);
    cutscene.flashWhite = (f == 96) ? 90 : ((f > 96) ? ch3::clampi((f - 96) * 14, 0, 140) : 0);
    cutscene.shake = (f < 90) ? 6 : ch3::clampi(9 - (f - 90) / 4, 0, 9);
    cutscene.fadeBlack = 0;
    cutscene.afterglow = 0;
    cutscene.handReach = 0; cutscene.lineOpen = 0; cutscene.reach = 0;
    cutscene.bossLine = 0;
    cutscene.done = 0;

    if (f == 1) audio.sndMirrorShatter();
    if (f == 46) audio.sndDarkBryssaTalk();
    if (f % 6 == 0 && f < 110) {
        int k = f / 6;
        double a = (double)(ch3::hashU((unsigned)(k * 37 + 9)) % 628) * 0.01;
        double rr = 20.0 + (double)(ch3::hashU((unsigned)(k * 53 + 2)) % 70);
        pm.spawnWhiteParticle(boss.x + std::cos(a) * rr, boss.y + std::sin(a) * rr * 0.7,
                              std::cos(a) * 1.5, std::sin(a) * 1.5 - 0.4, 20);
    }
    if (f >= 120) {
        phase = ch3::PH_ENDING;
        cutscene.reset();
        cutscene.frame = 0;
        cutscene.beat = 0;
        cutscene.line = -1;
        cutscene.done = 0;
        boss.state = 5;
        audio.sndMirrorRipple();
    }
}

// ----------------------------------------------------------------------------
// 过场：镜之布莱萨消散 → 镜面清明 → 白线 / 玛莎的手 → 镜面合拢 / 碎裂
// ----------------------------------------------------------------------------
void updateEnding(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    (void)ft;
    int f = cutscene.frame;
    if (f > CUT_TOTAL_FRAMES) f = CUT_TOTAL_FRAMES;

    // ---- 一次性音效事件 ----
    if (f == 0) audio.sndMirrorRipple();
    if (f == 10) audio.sndDarkBryssaTalk();
    if (f == 120) audio.sndMirrorShatter();
    if (f == 300) audio.sndMirrorRipple();
    if (f == 386) audio.sndMarthaTalk();
    if (f == 534) audio.sndBryssaTalk();
    if (f == 616) audio.sndMarthaTalk();
    if (f == 820) { audio.sndMirrorShatter(); audio.sndBossLaser(); }
    if (f == 980) audio.sndMirrorShatter();

    // ---- 节拍 ----
    int beat = 0;
    if (f >= 120) beat = 1;
    if (f >= 300) beat = 2;
    if (f >= 480) beat = 3;
    if (f >= 660) beat = 4;
    if (f >= 800) beat = 5;
    if (f >= 980) beat = 6;
    cutscene.beat = beat;

    // ---- 连续量 ----
    if (f < 120) cutscene.crack = ch3::clampi(f * 22 / 120, 0, 22);
    else if (f < 300) cutscene.crack = ch3::clampi(22 + (f - 120) * 28 / 180, 0, 50);
    else if (f < 480) cutscene.crack = ch3::clampi(50 + (f - 300) * 20 / 180, 0, 70);
    else if (f < 660) cutscene.crack = ch3::clampi(70 + (f - 480) * 30 / 180, 0, 100);
    else cutscene.crack = 100;

    if (f < 120) cutscene.darkDissolve = ch3::clampi(f * 15 / 120, 0, 15);
    else if (f < 300) cutscene.darkDissolve = ch3::clampi(15 + (f - 120) * 85 / 180, 0, 100);
    else cutscene.darkDissolve = 100;

    if (f < 70) cutscene.eyeOpen = ch3::clampi(f * 100 / 70, 0, 100);
    else if (f < 150) cutscene.eyeOpen = 100;
    else if (f < 230) cutscene.eyeOpen = ch3::clampi(100 - (f - 150) * 100 / 80, 0, 100);
    else cutscene.eyeOpen = 0;

    if (f < 280) cutscene.mirrorClear = 0;
    else if (f < 430) cutscene.mirrorClear = ch3::clampi((f - 280) * 100 / 150, 0, 100);
    else if (f < 800) cutscene.mirrorClear = 100;
    else if (f < 900) cutscene.mirrorClear = ch3::clampi(100 - (f - 800) * 80 / 100, 0, 100);
    else cutscene.mirrorClear = 20;

    if (f < 340) cutscene.lineOpen = 0;
    else if (f < 500) cutscene.lineOpen = ch3::clampi((f - 340) * 100 / 160, 0, 100);
    else if (f < 820) cutscene.lineOpen = 100;
    else if (f < 940) cutscene.lineOpen = ch3::clampi(100 - (f - 820) * 100 / 120, 0, 100);
    else cutscene.lineOpen = 0;

    if (f < 480) cutscene.handReach = 0;
    else if (f < 620) cutscene.handReach = ch3::clampi((f - 480) * 100 / 140, 0, 100);
    else if (f < 820) cutscene.handReach = 100;
    else if (f < 920) cutscene.handReach = ch3::clampi(100 - (f - 820) * 100 / 100, 0, 100);
    else cutscene.handReach = 0;

    if (f < 650) cutscene.reach = 0;
    else if (f < 800) cutscene.reach = ch3::clampi((f - 650) * 100 / 150, 0, 100);
    else if (f < 820) cutscene.reach = 100;
    else if (f < 900) cutscene.reach = ch3::clampi(100 - (f - 820) * 30 / 80, 0, 100);
    else cutscene.reach = 70;

    if (f < 820) cutscene.shatter = 0;
    else if (f < 980) cutscene.shatter = ch3::clampi((f - 820) * 100 / 160, 0, 100);
    else cutscene.shatter = 100;

    int fw = 0;
    if (f >= 840 && f < 900) fw = (f - 840) * 255 / 60;
    else if (f >= 900 && f < 1040) fw = 255;
    else if (f >= 1040 && f < 1120) fw = 255 * (1120 - f) / 80;
    cutscene.flashWhite = ch3::clampi(fw, 0, 255);

    int fb = 0;
    if (f >= 1040 && f < 1120) fb = (f - 1040) * 255 / 80;
    else if (f >= 1120) fb = 255;
    cutscene.fadeBlack = ch3::clampi(fb, 0, 255);

    cutscene.afterglow = (f >= 1040) ? ch3::clampi((f - 1040) * 100 / 100, 0, 100) : 0;
    cutscene.shake = (f >= 840 && f < 930) ? 5 : ((f >= 300 && f < 330) ? 3 : 0);

    // ---- 字幕 ----
    cutscene.line = -1; cutscene.lineAge = 0; cutscene.bossLine = 0;
    const CutLine* lines = cutLines();
    for (int i = 0; i < CUT_LINE_COUNT; ++i) {
        if (f >= lines[i].start && f < lines[i].end) {
            cutscene.line = i;
            cutscene.lineAge = f - lines[i].start;
            cutscene.bossLine = lines[i].speaker;
            cutscene.lineTimer = cutscene.lineAge;
            cutscene.lineDuration = lines[i].end - lines[i].start;
            break;
        }
    }

    // ---- 粒子 ----
    if ((f % 5) == 0 && f < 1040) {
        int k = f / 5;
        double a = (double)(ch3::hashU((unsigned)(k * 29 + 7)) % 628) * 0.01;
        double rr = 40.0 + (double)(ch3::hashU((unsigned)(k * 43 + 3)) % 130);
        double px0 = 400.0 + std::cos(a) * rr;
        double py0 = 210.0 + std::sin(a) * rr * 0.55;
        pm.spawnWhiteParticle(px0, py0, std::cos(a) * 0.8, std::sin(a) * 0.8 - 0.5, 16);
    }

    cutscene.frame = f + 1;
    if (cutscene.frame >= CUT_TOTAL_FRAMES) {
        cutscene.frame = CUT_TOTAL_FRAMES;
        cutscene.beat = 6;
        cutscene.done = 1;
        cutscene.line = -1;
        cutscene.bossLine = 0;
        cutscene.fadeBlack = 255;
        phase = ch3::PH_FINISHED;
    }
}
