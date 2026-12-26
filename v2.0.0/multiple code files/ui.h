#pragma once

#include <SDL.h>
#include <cmath>
#include "art_fx.h"
#include "types.h"
#include "ui_style.h"
// ============== UIRenderer ==============
class UIRenderer {
public:
    static void drawMenuCursor(SDL_Renderer* r, int x, int y, int size = 0) {
        int s = size > 0 ? size : 10;
        ArtFX::BlendGuard guard(r);
        // 琥珀箭头 = 当前焦点 / 可交互（冷终端里唯一的暖色信号）。
        // 主箭头（AMBER）+ 内层高光（AMBER_HI）+ 尾部短轨（AMBER_LO）。
        uistyle::set(r, uistyle::AMBER, 235);
        SDL_RenderDrawLine(r, x, y, x + s, y + s / 2);
        SDL_RenderDrawLine(r, x, y, x + s, y - s / 2);
        SDL_RenderDrawLine(r, x + s, y - s / 2, x + s, y + s / 2);
        uistyle::set(r, uistyle::AMBER_HI, 155);
        SDL_RenderDrawLine(r, x + 1, y, x + s - 1, y + s / 2 - 1);
        SDL_RenderDrawLine(r, x + 1, y, x + s - 1, y - s / 2 + 1);
        uistyle::set(r, uistyle::AMBER_LO, 170);
        SDL_RenderDrawLine(r, x + s + 4, y, x + s + 9, y);
    }

    static void drawMenuUnderline(SDL_Renderer* r, int x, int y, int w) {
        ArtFX::BlendGuard guard(r);
        // 琥珀焦点下划线：主线 + 上层高光 + 下层暗影（去荧光绿）。
        uistyle::set(r, uistyle::AMBER, 205);
        SDL_RenderDrawLine(r, x, y, x + w, y);
        uistyle::set(r, uistyle::AMBER_HI, 120);
        SDL_RenderDrawLine(r, x + 3, y - 1, x + w - 3, y - 1);
        uistyle::set(r, uistyle::AMBER_LO, 155);
        SDL_RenderDrawLine(r, x + 8, y + 1, x + w - 8, y + 1);
    }

    static void drawSlider(SDL_Renderer* r, int x, int y, int w, int val, int lo, int hi, bool sym) {
        ArtFX::BlendGuard guard(r);
        int range = hi - lo;
        if (range <= 0 || w <= 0) return;
        int fillW = (val - lo) * w / range;
        if (fillW < 0) fillW = 0;
        if (fillW > w) fillW = w;
        // 仪器槽：墨玻璃底 + 冷钢细边 + 16 格细分刻度。
        uistyle::fill(r, x, y, w, 12, uistyle::INK, 235);
        uistyle::fill(r, x + 1, y + 1, w - 2, 1, uistyle::C{22, 34, 46}, 200);
        uistyle::box(r, x, y, w, 12, uistyle::LINE, 215);
        for (int i = 1; i < 16; ++i) {
            int sx = x + w * i / 16;
            uistyle::fill(r, sx, y + 8, 1, 4, uistyle::C{72, 92, 108}, 160);
        }
        if (sym) {
            int zeroX = x + w / 2;
            if (fillW >= w / 2) {
                // 正向（提升）：琥珀 = 当前可调值。
                int fw = fillW - w / 2;
                if (fw > 0) {
                    uistyle::fill(r, zeroX, y + 2, fw, 8, uistyle::C{224, 170, 92}, 255);
                    uistyle::fill(r, zeroX, y + 2, fw, 1, uistyle::AMBER_HI, 195);
                    if (fw > 2) uistyle::fill(r, zeroX + fw - 2, y + 2, 2, 8, uistyle::AMBER_HI, 185);
                }
            } else {
                // 负向（衰减）：冷青 = 信息（不再用"危险红"暗示减益）。
                int fw = w / 2 - fillW;
                if (fw > 0) {
                    uistyle::fill(r, zeroX - fw, y + 2, fw, 8, uistyle::C{96, 180, 204}, 255);
                    uistyle::fill(r, zeroX - fw, y + 2, fw, 1, uistyle::CYAN_HI, 195);
                    if (fw > 2) uistyle::fill(r, zeroX - fw, y + 2, 2, 8, uistyle::CYAN_HI, 175);
                }
            }
            // 零位线：冰白竖线（中间压一道墨线保持细度）。
            uistyle::fill(r, zeroX, y, 2, 12, uistyle::TEXT_HI, 215);
            uistyle::fill(r, zeroX, y, 1, 12, uistyle::INK, 110);
        } else {
            int fw = fillW - 2;
            if (fw > 0) {
                uistyle::fill(r, x + 1, y + 2, fw, 8, uistyle::C{224, 170, 92}, 255);
                uistyle::fill(r, x + 1, y + 2, fw, 1, uistyle::AMBER_HI, 195);
                if (fw > 2) uistyle::fill(r, x + fw - 1, y + 2, 2, 8, uistyle::AMBER_HI, 185);
            }
        }
        // 当前值小三角（琥珀亮边）。
        int tx = x + fillW;
        uistyle::set(r, uistyle::AMBER_HI, 230);
        SDL_RenderDrawLine(r, tx, y - 3, tx - 3, y - 6);
        SDL_RenderDrawLine(r, tx, y - 3, tx + 3, y - 6);
    }

    static void drawHalfTransparentOverlay(SDL_Renderer* r, int alpha) {
        // 先整屏压暗，再叠一层稀疏扫描线。原版只画扫描线，长文本后面仍会
        // 透出高对比场景；整屏暗底可以让暂停/读档界面重新获得层次。
        // 暗底采用冷墨色（微蓝黑），与全项目墨玻璃面板一致。
        ArtFX::BlendGuard guard(r);
        uistyle::set(r, uistyle::C{2, 4, 8}, alpha * 3 / 4);
        SDL_Rect full = {0, 0, WIN_WIDTH, WIN_HEIGHT};
        SDL_RenderFillRect(r, &full);
        uistyle::set(r, uistyle::C{2, 4, 8}, alpha);
        for (int yy = 0; yy < WIN_HEIGHT; yy += 3) {
            SDL_Rect rect = {0, yy, WIN_WIDTH, 2};
            SDL_RenderFillRect(r, &rect);
        }
    }
};



// ============== MenuStateMachine ==============
class MenuStateMachine {
public:
    enum ScreenType { NONE, START, CHAPTER, TEST, OPTIONS, SOUND, PAUSE, GAMEOVER, MISSION_COMPLETE };
    enum Action { ACT_NONE, ACT_START_GAME, ACT_SELECT_CHAPTER, ACT_BACK_TO_MENU, ACT_QUIT,
                  ACT_RESUME, ACT_RESTART, ACT_TOGGLE_OPTION, ACT_OPTIONS, ACT_SOUND,
                  ACT_BACK_TO_MAIN, ACT_TEST_START, ACT_CHAPTER_START, ACT_EXIT_PAUSE_OPTIONS };

    struct StateSnapshot {
        ScreenType screen;
        int cursor;
        int extraData;
    };

private:
    ScreenType currentScreen;
    int cursor;
    bool justEntered;
    // Edge detection
    bool upWas, downWas, enterWas, escWas, leftWas, rightWas;
    // Extra
    int soundCursor;
    bool optionFromPause;

public:
    MenuStateMachine() : currentScreen(START), cursor(0), justEntered(true),
        upWas(false), downWas(false), enterWas(false), escWas(false),
        leftWas(false), rightWas(false), soundCursor(0), optionFromPause(false) {}

    void enter(ScreenType s) {
        currentScreen = s;
        cursor = 0;
        justEntered = true;
        upWas = downWas = enterWas = escWas = leftWas = rightWas = false;
    }

    void enterSound() { soundCursor = 0; justEntered = true; }

    ScreenType getScreen() const { return currentScreen; }
    int getCursor() const { return cursor; }
    int getSoundCursor() const { return soundCursor; }

    void update(const Uint8* keys) {
        bool upNow   = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
        bool downNow = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
        bool enterNow = keys[SDL_SCANCODE_RETURN];
        bool escNow   = keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_BACKSPACE];
        bool leftNow  = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
        bool rightNow = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];

        if (justEntered) {
            upWas = upNow; downWas = downNow; enterWas = enterNow;
            escWas = escNow; leftWas = leftNow; rightWas = rightNow;
            justEntered = false;
            return;
        }

        int maxItems = 5;
        switch (currentScreen) {
            case START:    maxItems = 5; break;
            case CHAPTER:  maxItems = 5; break;
            case TEST:     maxItems = 9; break;
            case OPTIONS:  maxItems = 2; break;
            case SOUND:    maxItems = 6; break;
            case PAUSE:    maxItems = 5; break;
            case GAMEOVER: maxItems = 2; break;
            default: return;
        }

        if (upNow && !upWas) {
            if (currentScreen == SOUND && soundCursor > 0) soundCursor--;
            else cursor = (cursor - 1 + maxItems) % maxItems;
        }
        if (downNow && !downWas) {
            if (currentScreen == SOUND && soundCursor < maxItems - 1) soundCursor++;
            else cursor = (cursor + 1) % maxItems;
        }
        upWas = upNow; downWas = downNow; enterWas = enterNow;
        escWas = escNow; leftWas = leftNow; rightWas = rightNow;
    }

    bool isEnterPressed() const {
        const Uint8* keys = SDL_GetKeyboardState(NULL);
        bool enterNow = keys[SDL_SCANCODE_RETURN];
        return enterNow && !enterWas;
    }

    bool isEscPressed() const {
        const Uint8* keys = SDL_GetKeyboardState(NULL);
        bool escNow = keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_BACKSPACE];
        return escNow && !escWas;
    }

    bool isLeftPressed() const {
        const Uint8* keys = SDL_GetKeyboardState(NULL);
        bool leftNow = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
        return leftNow && !leftWas;
    }

    bool isRightPressed() const {
        const Uint8* keys = SDL_GetKeyboardState(NULL);
        bool rightNow = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];
        return rightNow && !rightWas;
    }

    void setOptionFromPause(bool v) { optionFromPause = v; }
    bool getOptionFromPause() const { return optionFromPause; }
};


// ============== Game 类 ==============

struct MenuKeys {
    bool up, down, left, right, enter, esc;
    bool upWas, downWas, enterWas, escWas;
    MenuKeys(const Uint8* keys) : up(false), down(false), left(false), right(false), enter(false), esc(false),
        upWas(false), downWas(false), enterWas(false), escWas(false) {
        up = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
        down = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
        left = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
        right = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];
        enter = keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_KP_ENTER];
        esc = keys[SDL_SCANCODE_ESCAPE];
    }
};
