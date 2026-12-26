// ============================================================================
// ch3_glass_palace_explore.inc — 探索段逻辑（被 ch3_glass_palace.h 包含在类内）
// ============================================================================

void fireBasic(AudioEngine& audio) {
    double dx = 0.0, dy = 1.0;
    if (facing == 1) { dx = 0.0; dy = -1.0; }
    else if (facing == 2) { dx = -1.0; dy = 0.0; }
    else if (facing == 3) { dx = 1.0; dy = 0.0; }
    double base = std::atan2(dy, dx);
    // 笨拙的基础弹：左右轻微交替抖动，没有锁定 / 追踪。
    double jitter = (shotCounter % 2 == 0) ? 0.055 : -0.055;
    double ang = base + jitter;
    ch3::Ch3Bullet b;
    // 枪口就在身前 8px：贴脸敌人也能命中（笨拙但可靠的基础弹）
    b.x = px + std::cos(ang) * 8.0;
    b.y = py + std::sin(ang) * 8.0;
    b.vx = std::cos(ang) * ch3::BASIC_BULLET_SPEED;
    b.vy = std::sin(ang) * ch3::BASIC_BULLET_SPEED;
    b.life = ch3::BASIC_BULLET_LIFE;
    b.dmg = ch3::BASIC_DAMAGE;
    b.kind = ch3::BK_BASIC;
    b.active = 1; b.age = 0; b.seed = shotCounter * 7 + 3;
    pBullets.push_back(b);
    if (pBullets.size() > 96) pBullets.erase(pBullets.begin(), pBullets.begin() + (pBullets.size() - 96));
    basicCooldown = ch3::BASIC_COOLDOWN;
    shotCounter++;
    audio.sndShoot();
}

void addEnemyBolt(double x, double y, double angle, double speed, int kind, int dmg = 1) {
    if (eBullets.size() >= 260) return;
    ch3::Ch3Bullet b;
    b.x = x; b.y = y;
    b.vx = std::cos(angle) * speed; b.vy = std::sin(angle) * speed;
    b.life = 240; b.dmg = dmg; b.kind = kind; b.active = 1; b.age = 0;
    b.seed = (int)(ch3::hashU((unsigned)(enemyIdCounter * 31 + (int)eBullets.size() * 17)) % 997);
    eBullets.push_back(b);
}

void scatterBubbles(ParticleManager& pm) {
    for (size_t i = 0; i < enemies.size(); ++i) {
        ch3::Ch3Enemy& e = enemies[i];
        if (e.active && e.type == ch3::EN_BUBBLE) {
            e.active = 0;
            pm.spawnWhiteParticle(e.x, e.y, 0.0, -0.8, 12);
            pm.spawnWhiteParticle(e.x + 5.0, e.y, 0.6, -0.5, 8);
        }
    }
}

void triggerAmbush1J(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    ch3::Ch3RoomState& rs = rooms[roomId];
    if (rs.ambushStarted || rs.cleared) return;
    rs.ambushStarted = true;
    rs.cleared = false;
    spawnGroup(1);
    audio.sndAmbush();
    startShake(18);
    ambushFlash = 40;
    interactFlash = 24;
    // 语义色：伏击/危险 = 克制绯红；交互/钥匙 = 琥珀；能量/开门 = 薄荷；世界信息 = 冷青。
    ft.spawn(400.0f, 250.0f, "THE DOORS SEAL", 255, 132, 142);
    pm.spawnWhiteParticle(px, py, 0.0, -0.8, 16);
}

void triggerSkulls1D(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    ch3::Ch3RoomState& rs = rooms[roomId];
    if (rs.ambushStarted || rs.cleared) return;
    rs.ambushStarted = true;
    rs.cleared = false;
    spawnGroup(2);
    audio.sndAmbush();
    audio.sndMirrorRipple();
    startShake(20);
    ambushFlash = 40;
    ft.spawn(400.0f, 230.0f, "THE MIRROR BITES BACK", 255, 132, 142);
    for (size_t i = 0; i < enemies.size(); ++i) {
        if (enemies[i].group == 2) pm.spawnWhiteParticle(enemies[i].x, enemies[i].y, 0.0, -1.0, 10);
    }
}

void scatterHearts(double x, double y, int n) {
    for (int i = 0; i < n; ++i) {
        double a = 2.0 * ch3::PI * i / std::max(1, n) + 0.5;
        addPickup(ch3::PICK_HEART, x + std::cos(a) * 20.0, y + std::sin(a) * 14.0, 1);
    }
}

void killEnemy(int idx, bool byCannon, AudioEngine& audio, ParticleManager& pm,
               FloatingTextManager& ft) {
    if (idx < 0 || idx >= (int)enemies.size()) return;
    ch3::Ch3Enemy& e = enemies[idx];
    if (!e.active) return;
    e.active = 0;
    e.hp = 0;
    audio.sndExplosionSmall();
    pm.spawnExplosion(e.x, e.y, byCannon ? 18 : 8);
    if (byCannon) startShake(10);
    ch3::Ch3RoomState& rs = rooms[roomId];
    if (e.keyBearer && !rs.keyDropped) {
        rs.keyDropped = true; rs.keyPicked = false;
        addPickup(ch3::PICK_KEY, e.x, e.y, 1);
        ft.spawn((float)e.x, (float)e.y - 18.0f, "SMALL KEY", 255, 224, 150);
    }
    onEnemyKilled(audio, pm, ft);
}

void onEnemyKilled(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    ch3::Ch3RoomState& rs = rooms[roomId];
    if (roomId == ch3::R_1D) {
        if (rs.ambushStarted && !rs.cleared) {
            bool any = false;
            for (size_t i = 0; i < enemies.size(); ++i)
                if (enemies[i].active && enemies[i].group == 2) any = true;
            if (!any) {
                rs.cleared = true;
                ambushFlash = 24;
                audio.sndMirrorRipple();
                ft.spawn(400.0f, 250.0f, "THE SKULLS FALL SILENT", 190, 235, 255);
            }
        }
        return;
    }
    if (roomId == ch3::R_1J) {
        if (rs.ambushStarted && !rs.cleared) {
            bool any = false;
            for (size_t i = 0; i < enemies.size(); ++i)
                if (enemies[i].active && enemies[i].group == 1) any = true;
            if (!any) {
                rs.cleared = true;
                openLocks |= (1u << ch3::LB_PAIR_18);
                audio.sndDoorUnlock();
                ambushFlash = 26;
                interactFlash = 26;
                ft.spawn(400.0f, 230.0f, "THE DOORS OPEN", 170, 240, 255);
                autoSaveRequest = true;
            }
        }
        return;
    }

    bool any = false;
    for (size_t i = 0; i < enemies.size(); ++i) {
        if (!enemies[i].active) continue;
        if (enemies[i].type == ch3::EN_BUBBLE) continue;
        any = true;
    }
    if (any || rs.cleared) return;
    rs.cleared = true;
    scatterBubbles(pm);
    if (roomId == ch3::R_1N) {
        audio.sndMirrorRipple();
        ft.spawn(400.0f, 250.0f, "THE TILE IS CLEAR - STEP ON IT", 255, 224, 150);
    } else if (roomId == ch3::R_2D) {
        openLocks |= (1u << ch3::LB_PAIR_26);
        audio.sndDoorUnlock();
        ambushFlash = 26;
        interactFlash = 26;
        ft.spawn(400.0f, 230.0f, "THE WAY OPENS", 170, 240, 255);
    } else if (roomId == ch3::R_2E) {
        openLocks |= (1u << ch3::LB_PAIR_27);
        audio.sndDoorUnlock();
        ambushFlash = 26;
        interactFlash = 26;
        ft.spawn(400.0f, 230.0f, "THE LAST DOOR OPENS", 170, 240, 255);
        autoSaveRequest = true;
    }
}

void updatePlatesExplore(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
    ch3::Ch3RoomState& rs = rooms[roomId];
    const int n = (int)rd.plates.size();
    for (int i = 0; i < n; ++i) {
        if (rs.plates & (1u << i)) continue;
        const ch3::Ch3PlateDef& p = rd.plates[i];
        bool revealed = true;
        if (p.style == ch3::PL_UNDER_POT) {
            if (p.potIndex < 0 || p.potIndex >= 31 || !(rs.pots & (1u << p.potIndex))) revealed = false;
        }
        if (!revealed) continue;
        if (roomId == ch3::R_1N && !rs.cleared) continue;   // 1N 清场后中央地砖才生效
        double dx = px - p.x, dy = py - p.y;
        if (dx * dx + dy * dy > 19.0 * 19.0) continue;
        // 2B/2C：被镜卫占住的地板无法踩下
        if (roomId == ch3::R_2B || roomId == ch3::R_2C) {
            bool blocked = false;
            for (size_t k = 0; k < enemies.size(); ++k) {
                const ch3::Ch3Enemy& e = enemies[k];
                if (!e.active || e.spawnDelay > 0 || e.type == ch3::EN_BUBBLE) continue;
                double ex = e.x - p.x, ey = e.y - p.y;
                if (ex * ex + ey * ey < 30.0 * 30.0) { blocked = true; break; }
            }
            if (blocked) continue;
        }
        rs.plates |= (1u << i);
        if (p.trap) {
            audio.sndDoorDenied();
            startShake(10);
            interactFlash = 24;
            ft.spawn((float)p.x, (float)p.y - 22.0f, "A TRAP!", 255, 122, 132);
            double base = std::atan2(py - p.y, px - p.x);
            for (int k = -1; k <= 1; ++k) addEnemyBolt(p.x, p.y, base + k * 0.24, 4.0, ch3::BK_DART, 1);
            continue;
        }
        bool silent = (p.style == ch3::PL_UNDER_POT);
        if (!silent) audio.sndPlate();
        startShake(4);
        if (p.lockId > 0) {
            if (roomId == ch3::R_1D && p.lockId == ch3::LB_PAIR_7) {
                openLocks |= (1u << ch3::LB_PAIR_7) | (1u << ch3::LB_PAIR_8);
            } else if (roomId == ch3::R_1D && p.lockId == ch3::LB_PAIR_9) {
                openLocks |= (1u << ch3::LB_PAIR_9) | (1u << ch3::LB_PAIR_10);
            } else {
                openLocks |= (1u << p.lockId);
            }
            audio.sndDoorUnlock();
            interactFlash = 28;
            if (roomId == ch3::R_1L) rs.tileUsed = true;
            if (roomId == ch3::R_1B) ft.spawn(400.0f, 300.0f, "THE BRIDGE ANSWERS", 170, 240, 255);
            else if (roomId == ch3::R_2B) { ft.spawn(400.0f, 250.0f, "THE FLOOR ANSWERS", 180, 250, 220); whiteFlash = 28; }
            else if (roomId == ch3::R_2C) { ft.spawn(400.0f, 255.0f, "THE WAY OPENS", 180, 250, 220); whiteFlash = 28; }
            else ft.spawn((float)p.x, (float)p.y - 22.0f, "A DOOR OPENS", 180, 250, 220);
        }
    }
}

void updateTelepathy(AudioEngine& audio, DialogueSystem& dlg) {
    const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
    if (!rd.telepathy) return;
    ch3::Ch3RoomState& rs = rooms[roomId];
    if (rs.telepathyUsed) return;
    for (size_t i = 0; i < rd.props.size(); ++i) {
        if (rd.props[i].type != ch3::PROP_TELEPATHY) continue;
        double dx = px - rd.props[i].x, dy = py - rd.props[i].y;
        if (dx * dx + dy * dy > 26.0 * 26.0) continue;
        rs.telepathyUsed = true;
        telepathyPulse = 60;
        audio.sndMoonwellTalk();
        dlg.queueDialogue("Martha (echo)", "Bryssa? ...The big chest in the hall. It needs the Big Key.");
        dlg.queueDialogue("Martha (echo)", "Then find the mirror at the top. I'll be there.");
        dlg.queueDialogue("Bryssa", "If you're real... don't let go.");
        dlg.start();
        break;
    }
}

void handleChestInteract(AudioEngine& audio, ParticleManager& pm, DialogueSystem& dlg,
                         FloatingTextManager& ft) {
    int cs = chestInteractionState();
    if (cs == 2) {
        audio.sndDoorDenied();
        interactFlash = 22;
        ft.spawn((float)px, (float)py - 24.0f, "BIG KEY REQUIRED", 255, 200, 140);
        return;
    }
    if (cs == 4) {
        audio.sndDoorDenied();
        ft.spawn((float)px, (float)py - 24.0f, "DEFEAT THE SKULLS", 255, 132, 142);
        return;
    }
    if (cs == 3) {
        ft.spawn((float)px, (float)py - 24.0f, "EMPTY", 170, 190, 210);
        return;
    }
    if (cs != 1) return;
    const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
    ch3::Ch3RoomState& rs = rooms[roomId];
    rs.chestOpened = true;
    audio.sndChest();
    if (roomId == ch3::R_1D) {
        hasCannon = true;
        itemFlash = 70;
        whiteFlash = 130;
        startShake(20);
        audio.sndCannonGet();
        ft.spawn((float)rd.chest.x, (float)rd.chest.y - 34.0f, "PRISM CANNON", 180, 245, 255);
        dlg.queueDialogue("Bryssa", "Prism Cannon. The old gun, rebuilt in glass.");
        dlg.queueDialogue("Bryssa", "Hold the lock. Let it sing.");
        dlg.start();
        audio.sndBryssaTalk();
        autoSaveRequest = true;
    } else if (roomId == ch3::R_1N) {
        bigKey = true;
        itemFlash = 70;
        keyFlash = 45;
        whiteFlash = 90;
        startShake(16);
        audio.sndBigKey();
        ft.spawn((float)rd.chest.x, (float)rd.chest.y - 34.0f, "BIG KEY", 255, 224, 150);
        dlg.queueDialogue("Bryssa", "Big Key. It's heavier than it looks.");
        dlg.start();
        audio.sndBryssaTalk();
        autoSaveRequest = true;
    } else if (roomId == ch3::R_1C) {
        collectShard(0, audio, pm, ft);
    } else if (roomId == ch3::R_1G) {
        // 原作地图宝箱：宫殿地图 + 碎片 1（保留 4 碎片体系）
        collectShard(1, audio, pm, ft);
        hasMap = true;
        itemFlash = 70;
        audio.sndItemFanfare();
        ft.spawn((float)rd.chest.x, (float)rd.chest.y - 64.0f, "PALACE MAP", 255, 224, 150);
        dlg.queueDialogue("Bryssa", "The palace map. Every hall, every lock.");
        dlg.queueDialogue("Bryssa", "Press TAB to open it.");
        dlg.start();
        audio.sndBryssaTalk();
        autoSaveRequest = true;
    } else if (roomId == ch3::R_1K) {
        // 原作罗盘宝箱：罗盘 + 碎片 2（保留 4 碎片体系）
        collectShard(2, audio, pm, ft);
        hasCompass = true;
        itemFlash = 70;
        audio.sndItemFanfare();
        ft.spawn((float)rd.chest.x, (float)rd.chest.y - 64.0f, "COMPASS", 255, 224, 150);
        dlg.queueDialogue("Bryssa", "A compass. It points to what the palace still hides.");
        if (hasMap) dlg.queueDialogue("Bryssa", "Open the map with TAB - the needle shows the way.");
        else dlg.queueDialogue("Bryssa", "The chart room holds the map. The needle works without it.");
        dlg.start();
        audio.sndBryssaTalk();
        autoSaveRequest = true;
    }
}

bool tryDoors(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
    ch3::Ch3RoomState& rs = rooms[roomId];
    for (size_t i = 0; i < rd.doors.size(); ++i) {
        const ch3::Ch3DoorDef& d = rd.doors[i];
        if (!ch3::doorTriggerHit(d, px, py, 14.0)) continue;
        if (ch3::doorPassable(roomId, d, rs, openLocks)) {
            audio.sndMirrorRipple();
            enterRoom(d.targetRoom, d.pairId);
            if (d.targetRoom == ch3::R_2F) startBoss(audio);
            return true;
        }
        if (doorDeniedCooldown > 0) return false;
        if (ch3::ambushSealsDoor(roomId, d.pairId, rs)) {
            audio.sndDoorDenied();
            spawnDoorFloat(ft, "DEFEAT THE STALFOS", 255, 132, 142);
            doorDeniedCooldown = 80;
            return false;
        }
        if (roomId == ch3::R_2F) {
            audio.sndDoorDenied();
            doorDeniedCooldown = 80;
            return false;
        }
        if (d.lock == ch3::DL_ONE_WAY) {
            audio.sndDoorDenied();
            spawnDoorFloat(ft, "ONE-WAY MIRROR", 200, 180, 255);
            doorDeniedCooldown = 80;
            return false;
        }
        if (d.lock == ch3::DL_SMALL_KEY) {
            if (smallKeys > 0) {
                smallKeys--;
                openLocks |= (1u << d.pairId);
                audio.sndDoorUnlock();
                startShake(7);
                interactFlash = 26;
                spawnDoorFloat(ft, "SMALL KEY USED", 255, 224, 150);
                autoSaveRequest = true;
                return false;
            }
            audio.sndDoorDenied();
            spawnDoorFloat(ft, "SMALL KEY REQUIRED", 255, 200, 140);
            doorDeniedCooldown = 80;
            return false;
        }
        if (d.lock == ch3::DL_BIG_KEY) {
            if (bigKey) {
                openLocks |= (1u << d.pairId);
                audio.sndDoorUnlock();
                startShake(10);
                interactFlash = 28;
                spawnDoorFloat(ft, "BIG KEY ACCEPTED", 255, 224, 150);
                autoSaveRequest = true;
                return false;
            }
            audio.sndDoorDenied();
            spawnDoorFloat(ft, "BIG KEY REQUIRED", 255, 200, 140);
            doorDeniedCooldown = 80;
            return false;
        }
        audio.sndDoorDenied();
        spawnDoorFloat(ft, sealedDoorFloat(roomId, d.pairId), 190, 220, 255);
        doorDeniedCooldown = 80;
        return false;
    }
    return false;
}

void updatePickups(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    for (size_t i = 0; i < pickups.size(); ++i) {
        ch3::Ch3Pickup& p = pickups[i];
        if (!p.active) continue;
        p.timer++;
        double dx = px - p.x, dy = py - p.y;
        if (dx * dx + dy * dy > 26.0 * 26.0) continue;
        if (p.kind == ch3::PICK_HEART) {
            if (hp >= maxHp) continue;
            hp = std::min(maxHp, hp + 1);
            p.active = 0;
            audio.sndHeart();
            ft.spawn((float)p.x, (float)p.y - 16.0f, "+1", 255, 150, 160);
        } else if (p.kind == ch3::PICK_KEY) {
            smallKeys++;
            rooms[roomId].keyPicked = true;
            keyFlash = 45;
            p.active = 0;
            audio.sndKey();
            ft.spawn((float)p.x, (float)p.y - 18.0f, "SMALL KEY", 255, 224, 150);
            autoSaveRequest = true;
        } else if (p.kind == ch3::PICK_SHARD) {
            p.active = 0;
            collectShard(3, audio, pm, ft);
        }
    }
}

void updatePlayerBullets(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft,
                         DialogueSystem& dlg) {
    (void)dlg;
    const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);
    ch3::Ch3RoomState& rs = rooms[roomId];
    for (size_t bi = 0; bi < pBullets.size(); ++bi) {
        ch3::Ch3Bullet& b = pBullets[bi];
        if (!b.active) continue;
        b.x += b.vx; b.y += b.vy; b.age++;
        b.life--;
        if (b.life <= 0 || b.x < 0 || b.x > ch3::SCREEN_W || b.y < 0 || b.y > ch3::SCREEN_H) { b.active = 0; continue; }
        if (pointBlocked(b.x, b.y)) {
            b.active = 0;
            pm.spawnWhiteParticle(b.x, b.y, b.vx * 0.12, b.vy * 0.12, 5);
            continue;
        }
        // 火盆
        for (size_t i = 0; i < rd.braziers.size(); ++i) {
            if (rs.pots & (1u << i)) continue;
            double dx = b.x - rd.braziers[i].x, dy = b.y - rd.braziers[i].y;
            if (dx * dx + dy * dy < 20.0 * 20.0) {
                lightBrazier((int)i, audio, pm, ft);
                b.active = 0;
                break;
            }
        }
        if (!b.active) continue;
        // 罐子
        for (size_t i = 0; i < rd.pots.size(); ++i) {
            if (rs.pots & (1u << i)) continue;
            double dx = b.x - rd.pots[i].x, dy = b.y - rd.pots[i].y;
            if (dx * dx + dy * dy < 17.0 * 17.0) {
                breakPot((int)i, audio, pm, ft);
                b.active = 0;
                break;
            }
        }
        if (!b.active) continue;
        // ---- 1B：水晶20（充能） / 水晶8（吸收 / 分裂期可穿过） ----
        if (roomId == ch3::R_1B) {
            int which = crystals.bulletHitCrystal20(b.x, b.y);
            if (which >= 0) {
                b.active = 0;
                int hev = crystals.hitCrystal(which);
                handleCrystalHitEvents(hev, which, audio, pm, ft);
                continue;
            }
            if (crystals.bulletHitCrystal8(b.x, b.y)) {
                b.active = 0;
                pm.spawnWhiteParticle(b.x, b.y, -b.vx * 0.18, -b.vy * 0.18, 6);
                audio.sndCrystalLocked();
                if (crystalHintCooldown <= 0) {
                    // 三态反馈：未觉醒 → 外部水晶；觉醒充能期 → 心脏正在喂门；门亮后 → 已觉醒。
                    // 觉醒后不再说 "SEALED"（与同屏 THE HEART IS AWAKE / THE SPAN IS LIT 保持自洽）。
                    const char* msg = !crystals.heart.full ? "FEED THE OUTER CRYSTALS"
                                    : (!crystals.heart.doorLit ? "THE HEART FEEDS THE SPAN"
                                                               : "THE HEART IS AWAKE");
                    ft.spawn((float)ch3::CRYSTAL8_X, (float)(ch3::CRYSTAL8_Y - 44.0),
                             msg, 200, 230, 245);
                    crystalHintCooldown = 42;
                }
                continue;
            }
        }
        // 敌人
        for (size_t i = 0; i < enemies.size(); ++i) {
            ch3::Ch3Enemy& e = enemies[i];
            if (!e.active || e.spawnDelay > 0) continue;
            double r = 18.0;
            if (e.type == ch3::EN_POPO) r = 20.0;
            else if (e.type == ch3::EN_EYEGORE || e.type == ch3::EN_RED_EYEGORE) r = 22.0;
            else if (e.type == ch3::EN_BUBBLE) r = 15.0;
            else if (e.type == ch3::EN_SKULL) r = 17.0;
            double dx = b.x - e.x, dy = b.y - e.y;
            if (dx * dx + dy * dy > (r + 4.0) * (r + 4.0)) continue;
            if (e.type == ch3::EN_BUBBLE) continue;   // 虚镜灵：子弹穿过
            b.active = 0;
            if (e.type == ch3::EN_RED_EYEGORE) {
                // 赤镜卫：基础弹免疫
                if (!e.awake) { e.awake = 1; e.state = 1; e.stateTimer = 30; }
                if (e.flashTimer <= 0) {
                    e.flashTimer = 8;
                    audio.sndShieldHit();
                    pm.spawnWhiteParticle(b.x, b.y, -b.vx * 0.2, -b.vy * 0.2, 8);
                    if (immuneHintTimer <= 0) {
                        ft.spawn((float)e.x, (float)e.y - 26.0f, "IMMUNE", 255, 132, 142);
                        immuneHintTimer = 34;
                    }
                }
                break;
            }
            e.hp -= b.dmg;
            e.flashTimer = 6;
            audio.sndHit();
            pm.spawnWhiteParticle(b.x, b.y, b.vx * 0.15, b.vy * 0.15, 7);
            if (!e.awake && (e.type == ch3::EN_EYEGORE || e.type == ch3::EN_RED_EYEGORE)) {
                e.awake = 1; e.state = 1; e.stateTimer = 30;
            }
            if (e.hp <= 0) { e.hp = 0; killEnemy((int)i, false, audio, pm, ft); }
            break;
        }
    }
}

void updateEnemyBullets(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    for (size_t i = 0; i < eBullets.size(); ++i) {
        ch3::Ch3Bullet& b = eBullets[i];
        if (!b.active) continue;
        b.x += b.vx; b.y += b.vy; b.age++;
        b.life--;
        if (b.life <= 0 || b.x < -20 || b.x > ch3::SCREEN_W + 20 || b.y < -20 || b.y > ch3::SCREEN_H + 20) { b.active = 0; continue; }
        if (pointBlocked(b.x, b.y)) { b.active = 0; pm.spawnWhiteParticle(b.x, b.y, 0, 0, 4); continue; }
        if (invFrames <= 0 && qaInvincible <= 0) {
            double dx = b.x - px, dy = b.y - py;
            if (dx * dx + dy * dy < 11.0 * 11.0) {
                b.active = 0;
                damagePlayer(audio, pm, ft);
                break;
            }
        }
    }
}

void updateEnemiesExplore(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    (void)pm;
    const int n = (int)enemies.size();
    for (int i = 0; i < n; ++i) {
        ch3::Ch3Enemy& e = enemies[i];
        if (!e.active) continue;
        if (e.spawnDelay > 0) {
            e.spawnDelay--;
            if (e.spawnDelay == 0) {
                pm.spawnWhiteParticle(e.x, e.y, 0.0, -0.8, 12);
                e.stateTimer = 14;
                audio.sndDebrisRumble();
            }
            continue;
        }
        if (e.flashTimer > 0) e.flashTimer--;
        if (e.stunTimer > 0) { e.stunTimer--; }
        e.phase += 0.06;

        double dx = px - e.x, dy = py - e.y;
        double dist = std::sqrt(dx * dx + dy * dy);

        // ---- 镜卫 / 赤镜卫：沉睡 → 苏醒 ----
        if (e.type == ch3::EN_EYEGORE || e.type == ch3::EN_RED_EYEGORE) {
            if (!e.awake) {
                double wakeR = (e.type == ch3::EN_RED_EYEGORE) ? 120.0 : 108.0;
                if (dist < wakeR) {
                    e.awake = 1; e.state = 1; e.stateTimer = 38;
                    audio.sndDebrisRumble();
                    pm.spawnWhiteParticle(e.x, e.y - 8.0, 0.0, -0.7, 8);
                } else {
                    continue;
                }
            }
            if (e.state == 1) {
                e.stateTimer--;
                if (e.stateTimer <= 0) { e.state = 0; e.stateTimer = 0; }
                continue;
            }
        }

        if (e.stunTimer > 0) {
            if (e.type == ch3::EN_BUBBLE) {
                e.x += (e.x - px) * 0.015; e.y += (e.y - py) * 0.015;
            }
            continue;
        }

        double nx = e.x, ny = e.y;
        bool flyer = (e.type == ch3::EN_BUBBLE || e.type == ch3::EN_SKULL);

        switch (e.type) {
            case ch3::EN_POPO: {
                if (e.stateTimer <= 0) {
                    e.stateTimer = 40 + (e.id * 7) % 24;
                    if (dist > 1.0) {
                        double sp = (dist < 220.0) ? 1.9 : 1.3;
                        e.vx = dx / dist * sp; e.vy = dy / dist * sp;
                    } else { e.vx = 0; e.vy = 0; }
                    e.facing = std::atan2(dy, dx);
                } else {
                    e.stateTimer--;
                    if (e.stateTimer > 24) {
                        nx = e.x + e.vx; ny = e.y + e.vy;
                        if (enemyCanStand(nx, e.y, 12.0)) e.x = nx;
                        if (enemyCanStand(e.x, ny, 12.0)) e.y = ny;
                    }
                }
                e.facing = std::atan2(dy, dx);
                break;
            }
            case ch3::EN_STALFOS: {
                double strafeSign = (e.id % 2 == 0) ? 1.0 : -1.0;
                double mvx = 0.0, mvy = 0.0;
                if (dist > 1.0) {
                    double ux = dx / dist, uy = dy / dist;
                    if (dist < 135.0) { mvx = -ux * 1.0; mvy = -uy * 1.0; }
                    else if (dist > 215.0) { mvx = ux * 0.9; mvy = uy * 0.9; }
                    mvx += -uy * strafeSign * 0.85;
                    mvy += ux * strafeSign * 0.85;
                }
                nx = e.x + mvx; ny = e.y + mvy;
                if (enemyCanStand(nx, e.y, 11.0)) e.x = nx;
                if (enemyCanStand(e.x, ny, 11.0)) e.y = ny;
                e.facing = std::atan2(dy, dx);
                if (e.fireTimer > 0) e.fireTimer--;
                if (e.fireTimer <= 0 && dist < 430.0) {
                    e.fireTimer = 108 + (e.id * 13) % 36;
                    double a = std::atan2(dy, dx);
                    addEnemyBolt(e.x, e.y, a, 3.1, ch3::BK_ENEMY_BOLT, 1);
                    audio.sndEnemyShoot();
                }
                break;
            }
            case ch3::EN_EYEGORE:
            case ch3::EN_RED_EYEGORE: {
                bool red = (e.type == ch3::EN_RED_EYEGORE);
                double sp = red ? 1.5 : 1.15;
                if (dist > 42.0) {
                    nx = e.x + dx / dist * sp;
                    ny = e.y + dy / dist * sp;
                    if (enemyCanStand(nx, e.y, 14.0)) e.x = nx;
                    if (enemyCanStand(e.x, ny, 14.0)) e.y = ny;
                }
                e.facing = std::atan2(dy, dx);
                if (red) {
                    if (e.fireTimer > 0) e.fireTimer--;
                    if (e.fireTimer <= 0 && dist < 450.0) {
                        e.fireTimer = 138 + (e.id * 11) % 40;
                        double a = std::atan2(dy, dx);
                        for (int k = -1; k <= 1; ++k) addEnemyBolt(e.x, e.y, a + k * 0.19, 3.2, ch3::BK_ENEMY_BOLT, 1);
                        audio.sndEnemyShoot();
                    }
                }
                break;
            }
            case ch3::EN_BUBBLE: {
                if (roomId == ch3::R_1N) {
                    // 守在中央地砖上空：四只绕圈
                    double base = e.homeX != 0 || e.homeY != 0 ? std::atan2(e.homeY - 300.0, e.homeX - 400.0) : 0.0;
                    double rr = 54.0 + (e.id % 3) * 10.0;
                    double a = base + animTimer * 0.018 + e.id * 0.7;
                    double tx = 400.0 + std::cos(a) * rr;
                    double ty = 300.0 + std::sin(a) * rr * 0.62;
                    e.x += (tx - e.x) * 0.06; e.y += (ty - e.y) * 0.06;
                } else {
                    double sp = 0.55;
                    if (dist > 1.0) {
                        e.x += dx / dist * sp + std::cos(e.phase + e.id) * 0.42;
                        e.y += dy / dist * sp + std::sin(e.phase * 1.3 + e.id) * 0.36;
                    }
                    e.x = ch3::clampd(e.x, ch3::PLAY_L + 14.0, ch3::PLAY_R - 14.0);
                    e.y = ch3::clampd(e.y, ch3::PLAY_T + 14.0, ch3::PLAY_B - 14.0);
                }
                e.facing = std::atan2(dy, dx);
                break;
            }
            case ch3::EN_SKULL: {
                double sp = 2.0;
                if (dist > 1.0) {
                    double a = std::atan2(dy, dx) + std::sin(e.phase * 1.7 + e.id) * 0.55;
                    e.x += std::cos(a) * sp;
                    e.y += std::sin(a) * sp;
                }
                e.x = ch3::clampd(e.x, ch3::PLAY_L + 12.0, ch3::PLAY_R - 12.0);
                e.y = ch3::clampd(e.y, ch3::PLAY_T + 12.0, ch3::PLAY_B - 12.0);
                e.facing = std::atan2(dy, dx);
                break;
            }
            default: break;
        }
        (void)flyer;
    }

    // ---- 接触伤害 ----
    if (invFrames <= 0 && qaInvincible <= 0) {
        for (size_t i = 0; i < enemies.size(); ++i) {
            const ch3::Ch3Enemy& e = enemies[i];
            if (!e.active || e.spawnDelay > 0) continue;
            if ((e.type == ch3::EN_EYEGORE || e.type == ch3::EN_RED_EYEGORE) && (!e.awake || e.state == 1)) continue;
            double r = 17.0;
            if (e.type == ch3::EN_POPO) r = 19.0;
            else if (e.type == ch3::EN_EYEGORE || e.type == ch3::EN_RED_EYEGORE) r = 21.0;
            else if (e.type == ch3::EN_BUBBLE) r = 15.0;
            else if (e.type == ch3::EN_SKULL) r = 16.0;
            double dx = e.x - px, dy = e.y - py;
            if (dx * dx + dy * dy < (r + 8.0) * (r + 8.0)) {
                damagePlayer(audio, pm, ft);
                break;
            }
        }
    }
}

void updateHazards(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    for (size_t i = 0; i < hazards.size(); ++i) {
        const ch3::Ch3Hazard& h = hazards[i];
        if (!h.active) continue;
        double dx = px - h.x, dy = py - h.y;
        double rr = h.r + 8.0;
        if (dx * dx + dy * dy < rr * rr) {
            if (invFrames <= 0 && qaInvincible <= 0) {
                damagePlayer(audio, pm, ft);
                double d = std::sqrt(dx * dx + dy * dy);
                if (d > 0.5) {
                    double push = h.kind ? 26.0 : 16.0;
                    double nx = px + dx / d * push, ny = py + dy / d * push;
                    if (canStand(nx, ny)) { px = nx; py = ny; }
                }
            }
        }
    }
}

// ============================================================================
// 探索主循环
// ============================================================================
const char* sealedDoorHint(int rid, int pairId) const {
    if (rid == ch3::R_1A && pairId == ch3::LB_PAIR_1) return "THE MIRROR HOLDS THE WAY";
    if (rid == ch3::R_1B && pairId == ch3::LB_PAIR_2) {
        if (crystals.heart.full && !crystals.heart.doorLit) return "THE SPAN IS WAKING";
        return "FEED BOTH CRYSTALS TO WAKE THE SPAN";
    }
    if (rid == ch3::R_1B && pairId == ch3::LB_PAIR_1) return "THE WAY BACK IS DARK";
    if (rid == ch3::R_1D && (pairId == ch3::LB_PAIR_7 || pairId == ch3::LB_PAIR_8 || pairId == ch3::LB_PAIR_9 || pairId == ch3::LB_PAIR_10))
        return "A SWITCH LIES BEHIND THE URNS";
    if (rid == ch3::R_1F && pairId == ch3::LB_PAIR_14) return "A SWITCH LIES BENEATH THE CENTER URN";
    if (rid == ch3::R_1L && pairId == ch3::LB_PAIR_20) return "STEP ON THE FLOOR TILE BY THIS DOOR";
    if (rid == ch3::R_1M && pairId == ch3::LB_PAIR_20) return "THE FLOOR TILE IN 1L OPENS THIS DOOR";
    if (rid == ch3::R_2A && pairId == ch3::LB_PAIR_23) return "A SWITCH LIES BENEATH THE SOUTHWEST URN";
    if (rid == ch3::R_2B && pairId == ch3::LB_PAIR_24) return "THE TRUE TILE OPENS THE WAY";
    if (rid == ch3::R_2C && pairId == ch3::LB_PAIR_25) return "THE TRUE GLYPH OPENS THE WAY";
    if ((rid == ch3::R_2D || rid == ch3::R_2E) && (pairId == ch3::LB_PAIR_26 || pairId == ch3::LB_PAIR_27))
        return "DEFEAT EVERY ENEMY";
    if (rid == ch3::R_1J && pairId == ch3::LB_PAIR_18) return "DEFEAT THE STALFOS";
    if ((rid == ch3::R_1H || rid == ch3::R_1N) && pairId == ch3::LB_PAIR_17) return "LOCKED - BIG KEY REQUIRED";
    if ((rid == ch3::R_1H || rid == ch3::R_1E) && (pairId == ch3::LB_PAIR_7 || pairId == ch3::LB_PAIR_9))
        return "OPENS FROM THE GRAND HALL";
    if (rid == ch3::R_1K && pairId == ch3::LB_PAIR_18) return "SEALED FROM THIS SIDE";
    return "SEALED";
}

// 门边飘字用短标签（长提示只放在底部提示条，避免靠墙时飘字被屏幕边缘裁切）
const char* sealedDoorFloat(int rid, int pairId) const {
    if (rid == ch3::R_2B && pairId == ch3::LB_PAIR_24) return "TRUE TILE";
    if (rid == ch3::R_2C && pairId == ch3::LB_PAIR_25) return "TRUE GLYPH";
    if ((rid == ch3::R_1H || rid == ch3::R_1E) && (pairId == ch3::LB_PAIR_7 || pairId == ch3::LB_PAIR_9))
        return "OPENS FROM 1D";
    if ((rid == ch3::R_2D || rid == ch3::R_2E) && (pairId == ch3::LB_PAIR_26 || pairId == ch3::LB_PAIR_27))
        return "CLEAR THE ROOM";
    if (rid == ch3::R_1J && pairId == ch3::LB_PAIR_18) return "DEFEAT THE STALFOS";
    if (rid == ch3::R_1A && pairId == ch3::LB_PAIR_1) return "WAKE THE MIRROR";
    if (rid == ch3::R_1B && pairId == ch3::LB_PAIR_2) return "FEED THE CRYSTALS";
    if (rid == ch3::R_1B && pairId == ch3::LB_PAIR_1) return "THE WAY BACK IS DARK";
    if (rid == ch3::R_1D || rid == ch3::R_1F ||
        rid == ch3::R_1L || rid == ch3::R_1M || rid == ch3::R_2A)
        return "A HIDDEN SWITCH";
    if (rid == ch3::R_1K && pairId == ch3::LB_PAIR_18) return "SEALED";
    return "SEALED";
}

// 门边飘字：按 18px/字符（缩放 3）计算半宽并向屏幕内夹紧，避免靠边门时被裁切
void spawnDoorFloat(FloatingTextManager& ft, const char* txt, int r, int g, int b) {
    int n = 0; while (txt[n]) n++;
    float half = (float)n * 9.0f;
    float fx = (float)px;
    if (fx - half < 10.0f) fx = 10.0f + half;
    if (fx + half > 790.0f) fx = 790.0f - half;
    // 北门附近（py 小）改在玩家下方飘，避免 90f 上升后压到顶部 HUD / 房间标题带
    float fy = (py < 150.0) ? ((float)py + 44.0f) : ((float)py - 26.0f);
    ft.spawn(fx, fy, txt, r, g, b);
}

// ============================================================================
// 1A 巨镜 / 1B 水晶机关：事件 → 音效 / 反馈 / 开门
// ============================================================================
void handleMirrorEvents(int ev, AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    if (ev & ch3::MIRROR_EV_START) {
        audio.sndMirrorActivate();
        interactFlash = 20;
        ft.spawn(400.0f, 354.0f, "THE GLASS REMEMBERS", 190, 235, 255);
    }
    if (ev & ch3::MIRROR_EV_EYES) {
        audio.sndMirrorEyes();
        startShake(6);
        // 红眼本身由美术绘制 + 专属音效；不叠飘字（避免与 PUNCH 的飘字重叠）
    }
    if (ev & ch3::MIRROR_EV_PUNCH) {
        audio.sndMirrorPunch();
        startShake(22);
        whiteFlash = 26;
        interactFlash = 30;
        ft.spawn(400.0f, 354.0f, "THE GLASS CRACKS", 255, 148, 152);
        for (int k = 0; k < 8; ++k) {
            double a = k * ch3::PI * 0.25 + 0.3;
            pm.spawnWhiteParticle((float)(ch3::MIRROR_1A_X + std::cos(a) * 16.0),
                                  (float)(ch3::MIRROR_1A_Y + 6.0 + std::sin(a) * 12.0),
                                  (float)(std::cos(a) * 0.9), (float)(std::sin(a) * 0.7), 8);
        }
    }
    if (ev & ch3::MIRROR_EV_SHADOW) {
        audio.sndMirrorShadow();
    }
    if (ev & ch3::MIRROR_EV_ENERGY) {
        audio.sndMirrorConduitStart();
        interactFlash = 20;
    }
    if (ev & ch3::MIRROR_EV_DONE) {
        openLocks |= (1u << ch3::LB_PAIR_1);
        rooms[ch3::R_1A].cleared = true;
        rooms[ch3::R_1A].extras |= 1u;
        audio.sndConduitDone();
        startShake(8);
        whiteFlash = 30;
        interactFlash = 26;
        ft.spawn(400.0f, 354.0f, "THE WAY IS LIT", 170, 245, 220);
        autoSaveRequest = true;
    }
}

// 观看位自动后退：未走完时按剩余帧数逼近，走完后钉在 view 位（读档中途也连续）
void updateMirrorWalk(const ch3::Ch3Mirror* m) {
    if (!m) return;
    if (m->state == ch3::MIRROR_APPROACH) {
        int remain = ch3::MIRROR_APPROACH_FRAMES - m->timer;
        if (remain < 1) remain = 1;
        px += (m->viewX - px) / (double)remain;
        py += (m->viewY - py) / (double)remain;
        facing = 1;
        walkPhase += 0.36;
    } else if (m->state >= ch3::MIRROR_DARKEN && m->state <= ch3::MIRROR_ENERGY) {
        px = m->viewX;
        py = m->viewY;
        facing = 1;
        walkPhase = 0.0;
    }
}

// 1A 巨镜：返回 true = 本帧演出冻结（跳过移动 / 射击 / 门 / 之交互）
bool updateMirrorExplore(bool shiftNow, AudioEngine& audio, ParticleManager& pm,
                         FloatingTextManager& ft) {
    bool shiftEdge = shiftNow && !mirrorShiftPrev;
    mirrorShiftPrev = shiftNow;
    int ev = mirrors.update(px, py, shiftEdge, true, roomId);
    handleMirrorEvents(ev, audio, pm, ft);
    const ch3::Ch3Mirror* m = mirrors.eventMirror();
    if (m && m->isCinematic()) {
        updateMirrorWalk(m);
        lockHeldPrev = shiftNow;
        return true;
    }
    if (ev & ch3::MIRROR_EV_DONE) {
        lockHeldPrev = shiftNow;
        return true;
    }
    return false;
}

// 1B 水晶：命中事件（由 updatePlayerBullets 调用）
void handleCrystalHitEvents(int ev, int which, AudioEngine& audio, ParticleManager& pm,
                            FloatingTextManager& ft) {
    const double cx = ch3::CRYSTAL20_X[which], cy = ch3::CRYSTAL20_Y;
    if (ev & ch3::CRYSTAL_EV_HIT) {
        int hits = crystals.lastHitCount;
        audio.sndCrystalHit(hits);
        if (crystals.lastHitResult == 1) {
            audio.sndCrystalFull();
            ft.spawn((float)cx, (float)(cy - 42.0), "CRYSTAL 20 CHARGED", 170, 250, 220);
            autoSaveRequest = true;
        }
        for (int k = 0; k < 4; ++k) {
            double a = k * ch3::PI * 0.5 + 0.4;
            pm.spawnWhiteParticle((float)(cx + std::cos(a) * 12.0), (float)(cy + std::sin(a) * 10.0),
                                  (float)(std::cos(a) * 0.7), (float)(std::sin(a) * 0.6 - 0.3), 7);
        }
    }
    if (ev & ch3::CRYSTAL_EV_LOCKED) {
        audio.sndCrystalLocked();
        if (crystalHintCooldown <= 0) {
            ft.spawn((float)cx, (float)(cy - 42.0), "ALREADY FULL", 200, 220, 230);
            crystalHintCooldown = 38;
        }
    }
    if (ev & ch3::CRYSTAL_EV_DRAIN_START) {
        audio.sndCrystalDrain();
        for (int i = 0; i < ch3::CRYSTAL20_COUNT; ++i) {
            if (crystals.nodes[i].state == ch3::CRYSTAL_NODE_DRAIN) {
                ft.spawn((float)ch3::CRYSTAL20_X[i], (float)(ch3::CRYSTAL20_Y - 42.0), "ENERGY RECALLED", 190, 225, 245);
                break;
            }
        }
    }
}

// 1B 水晶：每帧推进事件（光子抵达 / 回收 / 心脏觉醒 / 管线 / 旋转 / 分裂）
void handleCrystalEvents(int ev, AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    (void)pm;
    if (ev & ch3::CRYSTAL_EV_ARRIVE) audio.sndPhotonArrive(crystals.lastArriveWhich);
    if (ev & ch3::CRYSTAL_EV_DRAIN_START) {
        audio.sndCrystalDrain();
        for (int i = 0; i < ch3::CRYSTAL20_COUNT; ++i) {
            if (crystals.nodes[i].state == ch3::CRYSTAL_NODE_DRAIN) {
                ft.spawn((float)ch3::CRYSTAL20_X[i], (float)(ch3::CRYSTAL20_Y - 42.0), "ENERGY RECALLED", 190, 225, 245);
                break;
            }
        }
    }
    if (ev & ch3::CRYSTAL_EV_SPIN_UP) audio.sndCrystalSpinUp();
    if (ev & ch3::CRYSTAL_EV_SPLIT) {
        audio.sndCrystalSplit();
        startShake(7);
        interactFlash = 20;
    }
    if (ev & ch3::CRYSTAL_EV_RECOMBINE) {
        audio.sndCrystalReform();
        startShake(5);
        interactFlash = 14;
    }
    if (ev & ch3::CRYSTAL_EV_HEART_FULL) {
        rooms[ch3::R_1B].cleared = true;
        rooms[ch3::R_1B].extras |= 1u;
        audio.sndCrystalAwaken();
        whiteFlash = 70;
        startShake(18);
        interactFlash = 30;
        ft.spawn(400.0f, 228.0f, "THE HEART AWAKENS", 180, 250, 220);
        autoSaveRequest = true;
    }
    if (ev & ch3::CRYSTAL_EV_DOOR_LIT) {
        openLocks |= (1u << ch3::LB_PAIR_2);
        rooms[ch3::R_1B].extras |= 2u;
        audio.sndConduitDone();
        startShake(8);
        whiteFlash = 26;
        interactFlash = 26;
        ft.spawn(400.0f, 172.0f, "THE SPAN IS LIT", 170, 245, 220);
        autoSaveRequest = true;
    }
}

void updateCrystalsExplore(AudioEngine& audio, ParticleManager& pm, FloatingTextManager& ft) {
    int ev = crystals.update(px, py, true);
    handleCrystalEvents(ev, audio, pm, ft);
}

void updateExplore(const Uint8* keys, bool shiftNow, AudioEngine& audio, ParticleManager& pm,
                   DialogueSystem& dlg, FloatingTextManager& ft) {
    if (deadTimer > 0) {
        deadTimer--;
        interactWas = keys[SDL_SCANCODE_E] != 0;   // 死亡 / 重生期间同步 E 边沿，重生首帧不误触
        if (deadTimer <= 0) respawnAtCheckpoint(audio, pm, dlg, ft);
        return;
    }
    if (roomId == ch3::R_2F) {
        interactWas = keys[SDL_SCANCODE_E] != 0;
        startBoss(audio);
        return;
    }
    if (doorDeniedCooldown > 0) doorDeniedCooldown--;

    if (crystalHintCooldown > 0) crystalHintCooldown--;

    // ---- 1A 巨镜演出 / 1B 墙镜倒影 + 水晶机关（优先于移动与射击） ----
    if (roomId == ch3::R_1A) {
        if (updateMirrorExplore(shiftNow, audio, pm, ft)) {
            interactWas = keys[SDL_SCANCODE_E] != 0;   // 演出冻结期同步 E 边沿（解冻首帧不误触）
            return;
        }
    } else {
        mirrorShiftPrev = shiftNow;
        if (roomId == ch3::R_1B) {
            mirrors.update(px, py, false, false, roomId);
            updateCrystalsExplore(audio, pm, ft);
        }
    }

    ch3::Ch3RoomState& rs = rooms[roomId];
    const ch3::Ch3RoomDef& rd = ch3::roomDef(roomId);

    // 1J 首次进入：门封 + 伏击
    if (roomId == ch3::R_1J && !rs.cleared && !rs.ambushStarted) {
        triggerAmbush1J(audio, pm, ft);
    }
    // 1D：带大钥匙靠近大宝箱 → 镜骷髅伏击
    if (roomId == ch3::R_1D && bigKey && !rs.ambushStarted && !rs.cleared && rd.chest.present) {
        double dx = px - rd.chest.x, dy = py - rd.chest.y;
        if (dx * dx + dy * dy < 112.0 * 112.0) triggerSkulls1D(audio, pm, ft);
    }

    bool interactNow = keys[SDL_SCANCODE_E] != 0;
    bool interactEdge = interactNow && !interactWas;
    interactWas = interactNow;
    bool fire = keys[SDL_SCANCODE_SPACE] != 0;

    // 移动
    movePlayerInput(keys);

    // 机关 / 地砖 / 火盆
    updatePlatesExplore(audio, pm, ft);
    // 1N：清场后踩下台前地砖 → 大钥匙箱落下
    if (roomId == ch3::R_1N && rs.cleared && !rs.chestDropped && (rs.plates & 1u)) {
        rs.chestDropped = true;
        chestShake = 42;
        audio.sndDebrisLand();
        startShake(14);
        ambushFlash = 26;
        interactFlash = 26;
        ft.spawn(400.0f, 250.0f, "THE BIG KEY CHEST FALLS", 255, 224, 150);
        autoSaveRequest = true;
    }
    updateTelepathy(audio, dlg);

    // 滚球（位置由 roomTimer 确定性推导；先重建再碰撞）
    buildHazards();
    updateHazards(audio, pm, ft);

    // 门
    if (tryDoors(audio, pm, ft)) return;

    // 宝箱交互
    if (interactEdge) handleChestInteract(audio, pm, dlg, ft);

    // 基础攻击 / 锁定
    if (fire && basicCooldown <= 0) fireBasic(audio);
    updateLock(shiftNow, audio, pm, ft, dlg);

    // 实体
    updatePlayerBullets(audio, pm, ft, dlg);
    updateEnemiesExplore(audio, pm, ft);
    updateEnemyBullets(audio, pm, ft);
    updatePickups(audio, pm, ft);
}
