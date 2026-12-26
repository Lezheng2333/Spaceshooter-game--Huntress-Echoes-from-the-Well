#pragma once

#include "../art_fx.h"
#include "../font.h"
#include "../renderer.h"
#include "../ui_style.h"

// ============== HUDBase (shared HUD drawing) ==============
// 2026-12-26 UI unification ("HUNTRESS terminal, cold with warm focus"):
//   · ink-glass telemetry slates + cold steel hairlines
//   · ice-white numbers / steel labels
//   · heart red = HP, mint = energy / ready
//   · amber is reserved for interactive prompts elsewhere (never on passive HUD)
// Text coordinates keep the legacy rightEdge alignment so nothing shifts.
class HUDBase {
public:
    // 统一的状态区底板（墨玻璃 + 冷钢细边）。文字坐标仍沿用旧版 rightEdge 对齐。
    static void drawStatusPanel(SDL_Renderer* r, int rightEdge, int y, int h) {
        int x = rightEdge - 162;
        int w = 162;
        uistyle::panel(r, x, y, w, h, uistyle::LINE, 245);
        // 左侧竖排信号灯：顶灯薄荷（在线/能量活），下两灯冷钢（通道待命）。
        for (int i = 0; i < 3; ++i) {
            int gy = y + 8 + i * 7;
            if (i == 0) {
                uistyle::fill(r, x + 5, gy, 2, 3, uistyle::MINT, 220);
            } else {
                uistyle::fill(r, x + 5, gy, 2, 3, uistyle::LINE, 160);
            }
        }
    }

    // rightEdge = rightmost pixel of the HUD column (all elements aligned)
    static void drawScore(SDL_Renderer* r, const Font& font, int score, int rightEdge, int y) {
        char buf[32];
        snprintf(buf, sizeof(buf), "SCORE:%-4d", score);
        font.drawStringColor(r, buf, rightEdge - 120, y, 2,
                             uistyle::TEXT_HI.r, uistyle::TEXT_HI.g, uistyle::TEXT_HI.b, 255);
        // 10 chars * 12px = 120px；左侧青色信息刻度（冷色 = 信息，不再用霓虹绿）。
        uistyle::fill(r, rightEdge - 126, y + 2, 2, 11, uistyle::CYAN, 205);
        uistyle::fill(r, rightEdge - 126, y + 2, 2, 4, uistyle::CYAN_HI, 185);
    }

    // forceHearts=true：第二章玩家血条始终使用像素爱心（NightElf 为 5 颗）。
    // forceHearts=false：沿用第一章基地完整度的分段条（生命语义同样改用冷红）。
    static void drawHPHearts(SDL_Renderer* r, const Font& font, double hp, int maxHp, int rightEdge, int y,
                             bool forceHearts = false) {
        (void)font;
        if (maxHp > 3 && !forceHearts) {
            // 第一章基地完整度：墨槽 + 绯红分段（与爱心共享"生命 = 红"语义）。
            const int segW = 9, segH = 5, gap = 4;
            int segFull = (int)std::floor(hp + 1e-6);
            for (int i = 0; i < maxHp; ++i) {
                int hx = rightEdge - 10 - i * (segW + gap);
                bool on = (i < segFull);
                uistyle::fill(r, hx - segW - 1, y - 1, segW + 2, segH + 2, uistyle::INK, 190);
                if (on) {
                    uistyle::fill(r, hx - segW, y, segW, segH, uistyle::C{206, 44, 60}, 255);
                    uistyle::fill(r, hx - segW, y, segW, 1, uistyle::C{255, 150, 158}, 185);
                    uistyle::fill(r, hx - segW, y + segH - 1, segW, 1, uistyle::C{122, 20, 32}, 200);
                } else {
                    uistyle::fill(r, hx - segW, y, segW, segH, uistyle::C{44, 26, 32}, 235);
                    uistyle::box(r, hx - segW, y, segW, segH, uistyle::C{88, 48, 56}, 185);
                }
            }
        } else {
            // 第二章玩家生命：早期版本一眼可认的像素爱心，带暗红描边、
            // 亮红填充与左上高光；3/5 颗心均严格右对齐在原 HUD 槽位。
            static const char* HEART[7] = {
                "0220220",
                "2442342",
                "2333332",
                "2333332",
                "0233320",
                "0023200",
                "0002000"
            };
            const int CELL = 2;
            const int HEART_W = 7 * CELL;
            const int GAP = 3;
            // v1.2.30: 脉冲回血改为 +0.5 HP，显示为"半颗心"。
            // 满心 = 整数部分；小数部分 >=0.5 的下一颗心只点亮左半边。
            int fullHearts = (int)std::floor(hp + 1e-6);
            if (fullHearts > maxHp) fullHearts = maxHp;
            bool hasHalf = (hp - (double)fullHearts) >= 0.5 - 1e-6;
            for (int i = 0; i < maxHp; ++i) {
                int hx = rightEdge - HEART_W - i * (HEART_W + GAP);
                int hy = y;
                bool full = (i < fullHearts);
                bool half = (!full && i == fullHearts && hasHalf);
                for (int row = 0; row < 7; ++row) {
                    for (int col = 0; col < 7; ++col) {
                        char q = HEART[row][col];
                        if (q == '0') continue;
                        // 半心只点亮左半边像素，右半边保持空槽暗色轮廓。
                        bool lit = full || (half && col < 4);
                        int cr, cg, cb;
                        if (!lit) {
                            // 空槽 / 半心的右半边：保留完整心形轮廓，但内部压暗。
                            if (q == '2') { cr = 68; cg = 27; cb = 34; }
                            else          { cr = 35; cg = 16; cb = 22; }
                        } else if (q == '2') {
                            cr = 122; cg = 16; cb = 34;
                        } else if (q == '4') {
                            cr = 255; cg = 146; cb = 158;
                        } else {
                            cr = 224; cg = 38; cb = 62;
                        }
                        SDL_SetRenderDrawColor(r, (Uint8)cr, (Uint8)cg, (Uint8)cb, 255);
                        SDL_Rect px = {hx + col * CELL, hy + row * CELL, CELL, CELL};
                        SDL_RenderFillRect(r, &px);
                    }
                }
            }
        }
    }

    // 能量条：墨槽 + 冷钢细边 + 薄荷充能（沿用 Ch2 绿色能量语言，去霓虹）。
    static void drawEnergyBar(SDL_Renderer* r, int rightEdge, int y, int w, int h, float fill, bool breathing = false) {
        int x = rightEdge - w;
        if (w <= 0 || h <= 0) return;
        // 槽体：外墨边 + 内墨底 + 冷钢细线。
        uistyle::fill(r, x - 2, y - 2, w + 4, h + 4, uistyle::INK, 235);
        uistyle::fill(r, x - 1, y - 1, w + 2, h + 2, uistyle::C{11, 22, 28}, 240);
        uistyle::box(r, x - 2, y - 2, w + 4, h + 4, uistyle::LINE, 195);

        int fw = (int)(fill * w); if (fw > w) fw = w; if (fw < 0) fw = 0;
        if (fw > 0) {
            // 三档浓度：低=深薄荷 / 中=薄荷 / 高或呼吸=亮薄荷。呼吸不使用 wall-clock，
            // 满能量保持稳定高亮，避免读档帧像素漂移。
            int br, bg, bb;
            if (breathing || fill > 0.9f) { br = 104; bg = 222; bb = 170; }
            else if (fill > 0.3f)         { br = 60;  bg = 176; bb = 136; }
            else                          { br = 38;  bg = 124; bb = 96;  }
            uistyle::fill(r, x, y, fw, h, uistyle::C{br, bg, bb}, 255);
            // 顶部亮边 + 底部压暗，形成 6px 薄条内的层次。
            uistyle::fill(r, x, y, fw, 1, uistyle::MINT_HI, breathing ? 205 : 160);
            if (h >= 4) uistyle::fill(r, x, y + h - 1, fw, 1, uistyle::C{20, 70, 56}, 200);
            uistyle::fill(r, x + fw - 3, y - 1, 3, h + 2, uistyle::MINT_HI, breathing ? 225 : 140);
        }
        // 10 格刻度：槽内钢刻线，填充区压暗成墨线。与旧版 10*14 宽的能量条完全兼容。
        for (int i = 1; i < 10; ++i) {
            int sx = x + (int)((double)i * w / 10.0);
            uistyle::fill(r, sx, y, 1, h, uistyle::C{58, 78, 92}, 165);
            if (sx < x + fw) uistyle::fill(r, sx, y, 1, h, uistyle::C{6, 16, 20}, 185);
        }
    }

    // NightElf white energy bar (drawn under the green pulse bar)
    // mode: 0 = charging (ice), 1 = decaying (steel), 2 = triple fire (cyan-ice)
    static void drawEnergyBarWhite(SDL_Renderer* r, int rightEdge, int y, int w, int h, float fill, int mode) {
        int x = rightEdge - w;
        if (w <= 0 || h <= 0) return;
        uistyle::fill(r, x - 1, y - 1, w + 2, h + 2, uistyle::C{8, 13, 20}, 235);
        int fw = (int)(fill * w); if (fw > w) fw = w; if (fw < 0) fw = 0;
        if (fw > 0) {
            int R, G, B;
            if (mode == 2)      { R = 196; G = 236; B = 255; }
            else if (mode == 0) { R = 196; G = 210; B = 226; }
            else                { R = 102; G = 116; B = 134; }
            uistyle::fill(r, x, y, fw, h, uistyle::C{R, G, B}, 255);
            uistyle::fill(r, x, y, fw, 1, uistyle::C{255, 255, 255}, mode == 2 ? 170 : 120);
            if (mode == 2 && h >= 4) uistyle::fill(r, x, y + h - 1, fw, 1, uistyle::CYAN, 190);
        }
        for (int i = 1; i < 10; ++i) {
            int sx = x + (int)((double)i * w / 10.0);
            uistyle::fill(r, sx, y, 1, h, uistyle::C{60, 80, 98}, 165);
        }
    }

    // Generic boss HP bar (name rendered left of the bar, scale 2).  Crimson = danger.
    static void drawBossBar(SDL_Renderer* r, const Font& font, const char* name,
                            int hp, int maxHp, int x, int y, int w, int h) {
        if (w <= 0 || h <= 0) return;
        // 墨玻璃血槽 + 绯红细边。
        uistyle::fill(r, x - 2, y - 2, w + 4, h + 4, uistyle::INK, 235);
        uistyle::fill(r, x - 1, y - 1, w + 2, h + 2, uistyle::C{20, 12, 16}, 235);
        uistyle::box(r, x - 2, y - 2, w + 4, h + 4, uistyle::C{138, 52, 62}, 220);
        int fw = (int)((double)hp / (maxHp > 0 ? maxHp : 1) * w);
        if (fw > w) fw = w; if (fw < 0) fw = 0;
        if (fw > 0) {
            uistyle::fill(r, x, y, fw, h, uistyle::C{190, 42, 56}, 255);
            uistyle::fill(r, x, y, fw, 1, uistyle::DANGER_HI, 190);
            if (h >= 4) uistyle::fill(r, x, y + h - 1, fw, 1, uistyle::C{108, 18, 28}, 200);
            uistyle::fill(r, x + fw - 2, y, 2, h, uistyle::C{255, 186, 170}, 155);
        }
        // 10% 刻度：空槽处为冷钢暗刻，填充区压成深红墨线。
        for (int i = 1; i < 10; ++i) {
            int sx = x + w * i / 10;
            uistyle::fill(r, sx, y, 1, h, uistyle::C{74, 44, 50}, 150);
            if (sx < x + fw) uistyle::fill(r, sx, y, 1, h, uistyle::C{64, 12, 20}, 180);
        }
        if (name && name[0]) {
            int nameLen = (int)strlen(name);
            int nameX = x - nameLen * 12 - 8;
            if (nameX < 4) nameX = 4;
            char nameBuf[64];
            snprintf(nameBuf, sizeof(nameBuf), "%s", name);
            // 薄暗影让名字在明亮弹幕上也保持可读。
            font.drawStringColor(r, nameBuf, nameX + 1, y + 2, 2, 6, 8, 12, 190);
            font.drawStringColor(r, nameBuf, nameX, y + 1, 2,
                                 uistyle::TEXT_HI.r, uistyle::TEXT_HI.g, uistyle::TEXT_HI.b, 255);
            uistyle::fill(r, nameX, y + h + 1, nameLen * 12 - 4, 1, uistyle::C{214, 66, 76}, 170);
        }
    }
};
