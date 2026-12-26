#pragma once

#include "art_fx.h"
#include "demo_stroke_font.h"
#include "ui_style.h"

// 对白角色名语义色（2026-12-26 UI 统一，仅影响绘制）：
//   MARTHA / VERA / NORA（人类飞行员）= 琥珀
//   BRYSSA                          = 冷青
//   MIRROR BRYSSA / 敌对 Boss       = 克制的绯红/玫瑰（不是霓虹粉）
//   Ally / Tower / Moonwell 等 AI 与电台 = 薄荷冰
// 正文统一为冰/象牙白（见 DialogueSystem::draw），不再使用绿色描线。
namespace dialogue_style {
static inline bool hasWord(const std::string& upper, const char* word) {
    return upper.find(word) != std::string::npos;
}
static inline void speakerRGB(const std::string& speaker, int& r, int& g, int& b) {
    std::string u;
    u.reserve(speaker.size());
    for (size_t i = 0; i < speaker.size(); ++i) {
        char c = speaker[i];
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        u.push_back(c);
    }
    if (hasWord(u, "MIRROR") || hasWord(u, "CHORUS") || hasWord(u, "PORTCULLIS") ||
        hasWord(u, "PROLIFERATRIX") || hasWord(u, "FORNAX") || hasWord(u, "CARCERATRIX")) {
        r = 230; g = 112; b = 122;   // 克制绯红/玫瑰：镜像/敌对
        return;
    }
    if (hasWord(u, "BRYSSA")) { r = 150; g = 222; b = 238; return; }   // 冷青
    if (hasWord(u, "MARTHA") || hasWord(u, "VERA") || hasWord(u, "NORA")) {
        r = 246; g = 198; b = 124;   // 琥珀：人类飞行员
        return;
    }
    r = 168; g = 234; b = 214;       // 薄荷冰：AI / 电台 / 其他
}
} // namespace dialogue_style

// Forward declaration
class Font;
static void drawTextLine(SDL_Renderer* r, const Font& font, const std::string& text, int tx, int ty, int scale, int mul, int charW);


// ============== DialogueHistory ==============
class DialogueHistory {
public:
    struct Entry {
        std::string speaker;
        std::vector<std::string> lines;
        int numLines;
        template <class Ar> void visit(Ar& ar) {
            ar.ioStr(speaker);
            ar.ioVecStr(lines);
            ar.ioNum(numLines);
        }
    };

    void add(const std::string& speaker, const std::vector<std::string>& lines, int numLines) {
        entries.push_back({speaker, lines, numLines});
    }
    const Entry& get(int i) const { return entries[i]; }
    const Entry& operator[](int i) const { return entries[i]; }
    int size() const { return (int)entries.size(); }
    void clear() { entries.clear(); scroll = 0; focusSlot = 2; }

    // 存档：历史记录 + 暂停菜单里的滚动/焦点位置
    template <class Ar> void visit(Ar& ar) {
        ar.ioVecObj(entries);
        ar.ioNum(scroll); ar.ioNum(focusSlot);
    }

    int scroll = 0;
    int focusSlot = 2;  // 0=top, 1=mid, 2=bottom

    void resetView() {
        scroll = 0;
        int total = size();
        focusSlot = (total >= 3) ? 2 : (total > 0 ? total - 1 : 2);
    }

    void moveUp() {
        int total = size();
        if (total == 0) return;
        int maxSlot = (total >= 3) ? 2 : total - 1;
        if (focusSlot > maxSlot) focusSlot = maxSlot;
        int bottomIdx = total - 1 - scroll;
        bool canScrollOlder = (bottomIdx > maxSlot);
        if (focusSlot > 0) focusSlot--;
        else if (canScrollOlder) scroll++;
    }
    void moveDown() {
        int total = size();
        if (total == 0) return;
        int maxSlot = (total >= 3) ? 2 : total - 1;
        if (focusSlot > maxSlot) focusSlot = maxSlot;
        if (focusSlot < maxSlot) focusSlot++;
        else if (scroll > 0) scroll--;
    }

private:
    std::vector<Entry> entries;
};


// ============== DialogueSystem ==============
class DialogueSystem {
    struct Line {
        std::string text;
        std::string speaker;
        bool sameSpeaker;
        bool historyRecorded;
        std::vector<std::string> vlines;
        int numLines;
        int state;       // 0=idle, 1=popin, 2=typewriter, 3=display, 4=fadeout
        int timer;
        int revealed;
        int typeTimer;
        float y;
        float fadeStartY;
        // 存档：对话进度（含打字机已显示字数/弹出动画计时/淡出位置）
        template <class Ar> void visit(Ar& ar) {
            ar.ioStr(text); ar.ioStr(speaker);
            ar.ioBool(sameSpeaker); ar.ioBool(historyRecorded);
            ar.ioVecStr(vlines); ar.ioNum(numLines);
            ar.ioNum(state); ar.ioNum(timer); ar.ioNum(revealed); ar.ioNum(typeTimer);
            ar.ioNum(y); ar.ioNum(fadeStartY);
        }
    };

    static const int POPUP_FRAMES = 15;
    static const int FADE_FRAMES = 40;
    static const int WRAP_CHARS = 20;
    static const int TYPE_SPEED = 2;

    static double marioEase(double t) {
        if (t >= 1.0) return 1.0;
        if (t <= 0.0) return 0.0;
        const double c1 = 1.70158;
        const double c3 = c1 + 1.0;
        return 1.0 + c3 * std::pow(t - 1.0, 3) + c1 * std::pow(t - 1.0, 2);
    }

    std::vector<Line> queue;
    int idx = 0;
    bool active = false;
    bool enterWas = false;
    int ticks = 0;

public:
    DialogueHistory history;

    // 存档：当前队列 + 进度 + 边沿检测标记（enterWas 保持 true，读档后不会误跳过第一行）
    template <class Ar> void visit(Ar& ar) {
        ar.ioVecObj(queue);
        ar.ioNum(idx); ar.ioBool(active); ar.ioBool(enterWas); ar.ioNum(ticks);
        ar.ioObj(history);
    }

    void queueDialogue(const char* speaker, const char* text) {
        Line l;
        l.text = text;
        l.speaker = speaker ? speaker : "";
        l.sameSpeaker = false;
        l.historyRecorded = false;
        l.state = 0; l.timer = 0; l.revealed = 0; l.typeTimer = 0;
        l.y = 200.0f; l.fadeStartY = 0;
        std::string s(text);
        while ((int)s.length() > WRAP_CHARS) {
            int brk = WRAP_CHARS;
            while (brk > 0 && s[brk] != ' ') brk--;
            if (brk == 0) brk = WRAP_CHARS;
            l.vlines.push_back(s.substr(0, brk));
            s = s.substr(brk + 1);
        }
        if (!s.empty()) l.vlines.push_back(s);
        l.numLines = (int)l.vlines.size();
        queue.push_back(l);
    }

    void start() {
        if (idx > 0) { queue.erase(queue.begin(), queue.begin() + idx); idx = 0; }
        if (queue.empty()) return;
        for (int i = 0; i < (int)queue.size(); ++i)
            queue[i].sameSpeaker = (i + 1 < (int)queue.size() && queue[i].speaker == queue[i+1].speaker);
        queue[idx].state = 1; queue[idx].timer = 0;
        queue[idx].revealed = 0; queue[idx].typeTimer = 0;
        queue[idx].y = 200.0f;
        active = true;
    }

    bool isActive() const { return active; }
    int popTicks() { int n = ticks; ticks = 0; return n; }
    // 读档后调用：把 ENTER 边沿状态置为"已按下"，避免读档瞬间跳过当前行
    void suppressEnter() { enterWas = true; }
    const std::string& currentSpeaker() const {
        static std::string none;
        if (!active || idx >= (int)queue.size()) return none;
        return queue[idx].speaker;
    }
    const std::string& currentText() const {
        static std::string none;
        if (!active || idx >= (int)queue.size()) return none;
        return queue[idx].text;
    }

    void reset() {
        queue.clear(); idx = 0; active = false; enterWas = false; ticks = 0;
        history.clear();
    }

    void update(bool enterPressed) {
        if (!active || idx >= (int)queue.size()) { active = false; return; }
        auto& l = queue[idx];
        bool skip = enterPressed && !enterWas;
        int totalChars = 0;
        for (auto& vl : l.vlines) totalChars += (int)vl.length();

        switch (l.state) {
            case 1: // Pop-in
                l.timer++;
                if (skip || l.timer >= POPUP_FRAMES) {
                    l.state = 2; l.timer = 0;
                    if (!l.historyRecorded) {
                        l.historyRecorded = true;
                        history.add(l.speaker, l.vlines, l.numLines);
                    }
                }
                break;
            case 2: // Typewriter
                if (l.revealed < totalChars) {
                    if (skip) l.revealed = totalChars;
                    else { l.typeTimer++; if (l.typeTimer >= TYPE_SPEED) { l.typeTimer = 0; l.revealed++; ticks++; } }
                } else { l.state = 3; l.timer = 0; }
                break;
            case 3: // Display
                l.timer++;
                if (skip || l.timer >= 120) { l.state = 4; l.timer = 0; l.fadeStartY = l.y; }
                break;
            case 4: { // Fade out
                l.timer++;
                double t = (double)l.timer / FADE_FRAMES;
                l.y = l.fadeStartY - (float)(50.0 * (1.0 - std::pow(1.0 - t, 3.0)));
                if (skip || l.timer >= FADE_FRAMES) {
                    idx++;
                    if (idx >= (int)queue.size()) { active = false; enterWas = enterPressed; return; }
                    auto& next = queue[idx];
                    next.state = 1; next.timer = 0; next.revealed = 0; next.typeTimer = 0;
                    next.y = 200.0f;
                }
                break;
            }
        }
        enterWas = enterPressed;
    }

    void draw(SDL_Renderer* r, const Font& font) {
        if (!active || idx >= (int)queue.size()) return;
        auto& l = queue[idx];
        if (l.vlines.empty()) return;

        const int CH_W = 12, CH_H = 14;
        const int BODY_PX = 17;
        const int BODY_LINE = 23;
        double bright = 1.0;
        int floatOff = 0;
        if (l.state == 4) {
            double t = (double)l.timer / FADE_FRAMES;
            bright = 1.0 - t; if (bright < 0.0) bright = 0.0;
            floatOff = (int)(50.0 * (1.0 - std::pow(1.0 - t, 3.0)));
        }
        int drawY = (int)l.y - floatOff;
        if (l.state == 1) return;

        // 2026-12-26 UI 统一（仅绘制层）：左栏无线电对白 = 冷青像素角色名 +
        // 冰/象牙白 stroke 正文 + 左实右淡的墨色可读性底板；位置/换行/打字机/
        // 淡出位移全部沿用原逻辑，不再使用绿色描线。
        ArtFX::BlendGuard guard(r);
        int textX = 18;
        int textY = drawY;
        int a = (int)(255.0 * bright);
        int bodyTop = drawY + (!l.speaker.empty() ? (CH_H + 5) : 0);
        int maxLineLen = 0;
        for (auto& vl : l.vlines)
            if ((int)vl.length() > maxLineLen) maxLineLen = (int)vl.length();

        // 可读性底板：墨色横向渐变（左实右淡），只垫在文字块后面，不改变任何坐标。
        if (a > 0 && maxLineLen > 0) {
            int blockX = 6;
            int blockY = drawY - 5;
            int blockBottom = bodyTop + l.numLines * BODY_LINE + 2;
            int blockW = 26 + maxLineLen * 12;
            if (blockW > 340) blockW = 340;
            int blockH = blockBottom - blockY;
            if (blockH > 0) {
                int fullA = 150 * a / 255;
                int solidW = blockW * 3 / 4;
                if (solidW < 0) solidW = 0;
                if (solidW > blockW) solidW = blockW;
                if (fullA > 0) {
                    uistyle::fill(r, blockX, blockY, solidW, blockH, uistyle::INK, fullA);
                    int fadeW = blockW - solidW;
                    for (int s = 0; s < fadeW; ++s) {
                        int fa = fullA * (fadeW - s) / (fadeW > 0 ? fadeW : 1);
                        uistyle::fill(r, blockX + solidW + s, blockY, 1, blockH, uistyle::INK, fa);
                    }
                    // 左缘冷青细标（无线电频道感，极克制）。
                    uistyle::fill(r, blockX, blockY, 2, blockH, uistyle::CYAN, 110 * a / 255);
                }
            }
        }

        if (!l.speaker.empty()) {
            // 角色名：语义色像素标签（暗影 + 亮字），见 dialogue_style::speakerRGB。
            int sr, sg, sb;
            dialogue_style::speakerRGB(l.speaker, sr, sg, sb);
            SDL_SetRenderDrawColor(r, 2, 4, 8, (Uint8)(a * 70 / 100));
            drawTextLine(r, font, l.speaker, textX + 1, textY + 1, 1, 2, CH_W);
            SDL_SetRenderDrawColor(r, (Uint8)sr, (Uint8)sg, (Uint8)sb, (Uint8)a);
            drawTextLine(r, font, l.speaker, textX, textY, 1, 2, CH_W);
            textY += CH_H + 5;
        }

        // 正文：冰/象牙白（可读性优先），保留 demo stroke font 与逐字显示。
        const int TR = 232, TG = 240, TB = 244;
        int charsLeft = l.revealed;
        for (int li = 0; li < l.numLines && charsLeft > 0; ++li) {
            int show = charsLeft;
            if (show > (int)l.vlines[li].length()) show = (int)l.vlines[li].length();
            DemoStrokeFont::get().drawStringShadow(
                r, l.vlines[li].substr(0, show),
                textX, textY + li * BODY_LINE, (float)BODY_PX,
                TR, TG, TB, a, 1);
            charsLeft -= show;
        }
    }
};

// Night Elf dark green color scheme
// Center narration: chapter intro/outro, blocking (gameplay paused)
// Left dialogue: in-game teammate hints, non-blocking (future use)
// Shared text drawing helper
static void drawTextLine(SDL_Renderer* r, const Font& font, const std::string& text,
                         int tx, int ty, int scale, int mul, int charW) {
    for (char c : text) {
        if (c == ' ') { tx += charW; continue; }
        font.drawChar(r, c, tx, ty, scale, mul);
        tx += charW;
    }
}
