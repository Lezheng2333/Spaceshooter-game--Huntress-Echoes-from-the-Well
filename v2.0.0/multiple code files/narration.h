#pragma once

#include "art_fx.h"
#include "demo_stroke_font.h"
#include "constants.h"
#include "font.h"
#include "renderer.h"
#include "ui_style.h"

// ============== NarrationSystem (center narration only) ==============
class NarrationSystem {
    struct Line {
        std::string raw;        // original queued text (for voice clip lookup)
        std::vector<std::string> vlines;
        int numLines;
        int revealed;
        int popupTimer;
        int typeTimer;
        template <class Ar> void visit(Ar& ar) {
            ar.ioStr(raw);
            ar.ioVecStr(vlines);
            ar.ioNum(numLines); ar.ioNum(revealed); ar.ioNum(popupTimer); ar.ioNum(typeTimer);
        }
    };

    static const int POPUP_FRAMES = 18;
    static const int TYPE_SPEED = 2;

    static double marioEase(double t) {
        if (t >= 1.0) return 1.0;
        if (t <= 0.0) return 0.0;
        const double c1 = 1.70158;
        const double c3 = c1 + 1.0;
        return 1.0 + c3 * std::pow(t - 1.0, 3) + c1 * std::pow(t - 1.0, 2);
    }

    std::vector<Line> lines;
    int curLine = 0;
    bool active = false;
    int bgAlpha = 0;
    int bgTimer = 0;
    bool enterWas = false;
    int ticks = 0;

public:
    void queue(const char* text) {
        Line l;
        l.raw = text ? text : "";
        l.revealed = 0; l.popupTimer = 0; l.typeTimer = 0;
        std::string s(text);
        const int maxChars = 36;
        std::vector<std::string> segs;
        size_t pos = 0;
        while (pos < s.length()) {
            size_t nl = s.find('\n', pos);
            if (nl == std::string::npos) nl = s.length();
            segs.push_back(s.substr(pos, nl - pos));
            pos = nl + 1;
        }
        for (auto& seg : segs) {
            while ((int)seg.length() > maxChars) {
                int brk = maxChars;
                while (brk > 0 && seg[brk] != ' ') brk--;
                if (brk == 0) brk = maxChars;
                l.vlines.push_back(seg.substr(0, brk));
                seg = seg.substr(brk + 1);
            }
            if (!seg.empty()) l.vlines.push_back(seg);
        }
        l.numLines = (int)l.vlines.size();
        lines.push_back(l);
    }

    void start() {
        if (lines.empty()) return;
        curLine = 0; active = true; bgAlpha = 0; bgTimer = 0; enterWas = true;
        for (auto& l : lines) { l.revealed = 0; l.popupTimer = 0; l.typeTimer = 0; }
    }

    bool isActive() const { return active; }
    int popTicks() { int n = ticks; ticks = 0; return n; }
    // 读档后调用：避免读档瞬间跳过当前旁白页
    void suppressEnter() { enterWas = true; }

    // 存档：旁白队列 + 当前页 + 逐字进度（enterWas 保持 true 防止读档误跳过）
    template <class Ar> void visit(Ar& ar) {
        ar.ioVecObj(lines);
        ar.ioNum(curLine); ar.ioBool(active); ar.ioNum(bgAlpha); ar.ioNum(bgTimer);
        ar.ioBool(enterWas); ar.ioNum(ticks);
    }
    int getCurLine() const { return active ? curLine : -1; }
    const std::string& currentRawText() const {
        static std::string none;
        if (!active || curLine < 0 || curLine >= (int)lines.size()) return none;
        return lines[curLine].raw;
    }

    void reset() {
        lines.clear(); curLine = 0; active = false;
        bgAlpha = 0; bgTimer = 0; enterWas = false; ticks = 0;
    }

    void update(bool enterPressed) {
        if (!active || lines.empty()) {
            if (bgAlpha > 0) { bgTimer++; if (bgTimer >= 3) { bgAlpha -= 4; bgTimer = 0; } }
            return;
        }
        if (bgAlpha < 180) { bgTimer++; if (bgTimer >= 2) { bgAlpha += 4; bgTimer = 0; } }
        auto& cur = lines[curLine];
        if (cur.popupTimer < POPUP_FRAMES) { cur.popupTimer++; return; }
        int fullLen = 0;
        for (auto& vl : cur.vlines) fullLen += (int)vl.length();
        if (cur.revealed < fullLen) {
            cur.typeTimer++;
            if (cur.typeTimer >= TYPE_SPEED) { cur.typeTimer = 0; cur.revealed++; ticks++; }
            if (enterPressed && !enterWas) cur.revealed = fullLen;
            enterWas = enterPressed;
            return;
        }
        if (enterPressed && !enterWas) { curLine++; if (curLine >= (int)lines.size()) active = false; }
        enterWas = enterPressed;
    }

    void draw(SDL_Renderer* r, const Font& font) {
        (void)font;   // 旁白面板正文使用 demo stroke font；像素 font 仍由外部 UI 使用
        if (!active && bgAlpha <= 0) return;
        if (lines.empty() || curLine >= (int)lines.size()) return;
        auto& cur = lines[curLine];

        // 旁白正文使用 demo stroke font；面板/进度点用像素图形。
        // 2026-12-26 UI 统一：墨玻璃面板 + 冷钢细边；正文改为可读的冰/象牙白，
        // 当前页琥珀标记（暖色只用在"当前所在"这一焦点信息上）。
        const float BODY_PX = 25.0f;
        const int BODY_ADV = (int)(DemoStrokeFont::advance(BODY_PX) + 0.5f);
        const int BODY_LINE = 30;
        int maxLineLen = 0;
        for (auto& vl : cur.vlines)
            if ((int)vl.length() > maxLineLen) maxLineLen = (int)vl.length();

        double popScale = marioEase((double)cur.popupTimer / POPUP_FRAMES);
        int boxW = maxLineLen * BODY_ADV + 72;
        if (boxW < 300) boxW = 300;
        if (boxW > 760) boxW = 760;
        int boxH = cur.numLines * BODY_LINE + 58;
        int boxX = CENTER_X - boxW / 2, boxY = WIN_HEIGHT / 2 - boxH / 2;
        int drawW = (int)(boxW * popScale), drawH = (int)(boxH * popScale);
        int drawX = boxX + (boxW - drawW) / 2, drawY = boxY + (boxH - drawH) / 2;
        if (drawW < 10 || drawH < 10) return;

        Uint8 ba = (Uint8)bgAlpha;
        int panelA = (int)ba * 3 / 2;
        if (panelA > 255) panelA = 255;
        {
            ArtFX::BlendGuard guard(r);
            // 先铺一层更实的墨底（同切角轮廓），再叠 techPanel 的冷钢轮廓/玻璃光泽，
            // 让星场上的冰白正文有足够对比；切角保持与全项目面板一致。
            int cut = std::min(12, std::min(drawW, drawH) / 4);
            if (cut < 3) cut = 3;
            SDL_Point oct[8] = {
                {drawX + cut, drawY}, {drawX + drawW - cut, drawY},
                {drawX + drawW, drawY + cut}, {drawX + drawW, drawY + drawH - cut},
                {drawX + drawW - cut, drawY + drawH}, {drawX + cut, drawY + drawH},
                {drawX, drawY + drawH - cut}, {drawX, drawY + cut}
            };
            ArtFX::fillPoly(r, oct, 8, uistyle::INK.r, uistyle::INK.g, uistyle::INK.b,
                            170 * panelA / 255);
            uistyle::panel(r, drawX, drawY, drawW, drawH, uistyle::LINE, panelA);
            // 冷钢内角框（极淡），强调"安静读数面板"而不是发光装饰。
            if (drawW > 80 && drawH > 60) {
                ArtFX::bracket(r, drawX + 6, drawY + 6, drawW - 12, drawH - 12, 10,
                               uistyle::LINE_HI.r, uistyle::LINE_HI.g, uistyle::LINE_HI.b,
                               64 * panelA / 255);
            }
        }
        if (cur.popupTimer < POPUP_FRAMES) return;

        // 旁白正文用 demo 的居中排版与 25px stroke font；面板只保留几何细节，
        // 不再放任何标签/小字。
        int charsLeft = cur.revealed;
        for (int li = 0; li < cur.numLines && charsLeft > 0; ++li) {
            int fullLen = (int)cur.vlines[li].length();
            int show = charsLeft;
            if (show > fullLen) show = fullLen;
            int lineW = fullLen * BODY_ADV;
            int lineX = drawX + (drawW - lineW) / 2;
            // 冰/象牙白正文 + 暗影（可读性优先；不再使用荧光绿描线）。
            DemoStrokeFont::get().drawStringShadow(
                r, cur.vlines[li].substr(0, show),
                lineX, drawY + 28 + li * BODY_LINE, BODY_PX,
                236, 241, 244, 255, 1);
            charsLeft -= show;
        }
        // 页面进度点：当前页 = 琥珀短条（焦点）；其余 = 冷钢小点。
        int total = (int)lines.size();
        int dots = total > 12 ? 12 : total;
        int dotY = drawY + drawH - 16;
        int startX = drawX + drawW / 2 - (dots - 1) * 7 / 2;
        ArtFX::BlendGuard dotGuard(r);
        for (int i = 0; i < dots; ++i) {
            int real = (total > 12) ? i * total / dots : i;
            bool on = (real == curLine);
            if (on) {
                uistyle::fill(r, startX + i * 7, dotY, 9, 3, uistyle::AMBER, 248);
                uistyle::fill(r, startX + i * 7, dotY, 9, 1, uistyle::AMBER_HI, 205);
            } else {
                uistyle::fill(r, startX + i * 7, dotY, 4, 2, uistyle::LINE_HI,
                              (int)(96 * ba / 180));
            }
        }
    }
};
