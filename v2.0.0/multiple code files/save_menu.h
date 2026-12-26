#pragma once

// ============== SaveMenu — 读档/存档/文件浏览器界面 ==============
// 纯 UI + 输入层：不含任何游戏状态读写。Game 负责拿到 Action 后执行真正的存/读档。
//   SCR_LOAD    读档槽位列表（AUTO + SLOT 1..6 + BROWSE FILE）
//   SCR_SAVE    存档槽位列表（SLOT 1..6 + SAVE AS）
//   SCR_BROWSER 游戏内迷你文件浏览器（自由读档 / 另存为任意路径）
// 确认框与状态提示（GAME SAVED / 读取失败原因）也在这里绘制。

#include <string>
#include <vector>
#include <cstring>

#include "art_fx.h"
#include "constants.h"
#include "font.h"
#include "renderer.h"
#include "save_system.h"
#include "ui.h"
#include "ui_style.h"

class SaveMenu {
public:
    enum Screen { SCR_LOAD, SCR_SAVE, SCR_BROWSER };
    // 状态条语义（颜色区分）：成功=绿 / 失败=红 / 提示（读档回退备份等）=琥珀
    enum StatusKind { ST_INFO = 0, ST_SUCCESS = 1, ST_ERROR = 2, ST_NOTICE = 3 };
    enum Action {
        ACT_NONE,
        ACT_PICK_LOAD,        // 选了槽位要读档（pickedSlot）
        ACT_PICK_SAVE,        // 选了槽位要存档（pickedSlot）
        ACT_BROWSE_LOAD,      // 打开文件浏览器（读档）
        ACT_BROWSE_SAVE,      // 打开文件浏览器（另存为）
        ACT_LOAD_FILE,        // 浏览器里选中文件 → 读档（pickedPath）
        ACT_SAVE_FILE,        // 浏览器里选中/新建文件 → 存档（pickedPath）
        ACT_CONFIRM,          // 确认框按了 ENTER
        ACT_CANCEL,           // 确认框按了 ESC
        ACT_BACK              // 返回上一层界面
    };

    Screen screen;
    int cursor;
    int scroll;
    bool confirmActive;
    std::string confirmText;
    std::string statusText;
    int statusTimer;
    int statusKind;
    int pickedSlot;
    std::string pickedPath;
    FileBrowser browser;

    SaveMenu() : screen(SCR_LOAD), cursor(0), scroll(0), confirmActive(false),
                 statusTimer(0), statusKind(ST_INFO), pickedSlot(-1) {}

    // ---- 打开界面 ----
    void openLoad() {
        screen = SCR_LOAD;
        cursor = 0; scroll = 0;
        confirmActive = false;
    }
    void openSave() {
        screen = SCR_SAVE;
        cursor = 0; scroll = 0;
        confirmActive = false;
    }
    void openBrowser(bool saveAs) {
        screen = SCR_BROWSER;
        browser.newName = SaveSystem::autoFileName();
        browser.open(SaveSystem::baseDir(), saveAs);
    }

    void setStatus(const std::string& msg, int kind = ST_INFO, int frames = 150) {
        statusText = msg; statusKind = kind; statusTimer = frames;
    }
    void clearStatus() { statusText.clear(); statusTimer = 0; statusKind = ST_INFO; }
    void tickStatus() { if (statusTimer > 0) statusTimer--; }

    void askConfirm(const std::string& text) { confirmActive = true; confirmText = text; }

    // ---- 槽位列表行数（由界面决定，绘制与输入共用） ----
    int loadRowCount() const { return SaveSystem::SLOT_COUNT + 2; }   // AUTO+6 槽 + BROWSE + BACK
    int saveRowCount() const { return 6 + 2; }                        // 6 槽 + SAVE AS + BACK

    static std::string fit(const std::string& s, int maxChars) {
        if ((int)s.size() <= maxChars) return s;
        if (maxChars <= 3) return s.substr(0, maxChars);
        return s.substr(0, maxChars - 2) + "..";
    }

    // ---- 每帧输入处理 ----
    // keys: SDL 键盘状态；edge 结构由 Game 维护（避免连按）
    Action update(bool upPressed, bool downPressed, bool enterPressed, bool escPressed, bool bkspPressed) {
        if (confirmActive) {
            if (enterPressed) { confirmActive = false; return ACT_CONFIRM; }
            if (escPressed)   { confirmActive = false; return ACT_CANCEL; }
            return ACT_NONE;
        }
        if (screen == SCR_BROWSER) return updateBrowser(upPressed, downPressed, enterPressed, escPressed, bkspPressed);

        int rows = (screen == SCR_LOAD) ? loadRowCount() : saveRowCount();
        if (downPressed) { cursor++; if (cursor >= rows) cursor = rows - 1; }
        if (upPressed)   { cursor--; if (cursor < 0) cursor = 0; }
        if (escPressed)  return ACT_BACK;
        if (!enterPressed) return ACT_NONE;

        if (screen == SCR_LOAD) {
            if (cursor < SaveSystem::SLOT_COUNT) { pickedSlot = cursor; return ACT_PICK_LOAD; }
            if (cursor == SaveSystem::SLOT_COUNT) return ACT_BROWSE_LOAD;
            return ACT_BACK;
        }
        // SCR_SAVE
        if (cursor < 6) { pickedSlot = cursor + 1; return ACT_PICK_SAVE; }
        if (cursor == 6) return ACT_BROWSE_SAVE;
        return ACT_BACK;
    }

    Action updateBrowser(bool upPressed, bool downPressed, bool enterPressed, bool escPressed, bool bkspPressed) {
        if (downPressed) browser.move(1);
        if (upPressed)   browser.move(-1);
        if (bkspPressed) { browser.goUp(); return ACT_NONE; }
        if (escPressed)  { return ACT_BACK; }
        if (!enterPressed) return ACT_NONE;
        const FileBrowser::Row* row = browser.current();
        if (!row) return ACT_NONE;
        if (row->isNew) { pickedPath = row->path; return ACT_SAVE_FILE; }
        if (row->isDir) { browser.enterDir(row->path); return ACT_NONE; }
        pickedPath = row->path;
        return browser.saveMode ? ACT_SAVE_FILE : ACT_LOAD_FILE;
    }

    // ---- 绘制 ----
    // 槽位行类型（仅用于配色；不改变 fillSlotInfo 的旧字符串契约）。
    enum SlotKind { SK_EMPTY = 0, SK_OK, SK_BACKUP, SK_OLDVER, SK_BAD };

    // 两行详情列（溢出修复）：line1 = 章节/段落 + SCORE + HP；line2 = 版本 + 日期时间
    // （BACKUP 作为行尾琥珀标记单独绘制）。每行按 43 字符上限 fit，稳定落在面板内。
    void fillSlotLines(const SaveMeta& m, std::string& line1, std::string& line2, int& kind) {
        line1.clear(); line2.clear();
        kind = SK_EMPTY;
        if (!m.valid) {
            if (m.broken) {
                line1 = m.brokenText();
                bool ver = (m.brokenCode == SaveSystem::SE_OLD_FORMAT ||
                            m.brokenCode == SaveSystem::SE_NEW_FORMAT);
                kind = ver ? SK_OLDVER : SK_BAD;
            } else {
                line1 = emptyText();
                kind = SK_EMPTY;
            }
            return;
        }
        std::string chap = m.chapterTitle[0] ? std::string(m.chapterTitle) : std::string("?");
        std::string seg = segmentName(m.flow);
        line1 = chap;
        if (!seg.empty()) line1 += " / " + seg;
        line1 += "  SCORE " + SaveSystem::toStr(m.score);
        if (m.playerHP > 0) line1 += "  HP " + SaveSystem::toStr(m.playerHP);
        line2 = "v" + m.versionText() + "   " + m.timeText();
        kind = m.fromBackup ? SK_BACKUP : SK_OK;
    }

    void drawSlots(SDL_Renderer* r, const Font& font, const SaveMeta* metas, bool fromPause) {
        if (fromPause) UIRenderer::drawHalfTransparentOverlay(r, 210);   // 暂停画面作为背景
        else rendererBg(r);
        {
            ArtFX::BlendGuard guard(r);
            uistyle::frame(r, 26, 22, WIN_WIDTH - 52, WIN_HEIGHT - 44, 24, 105);
        }
        bool load = (screen == SCR_LOAD);
        {
            const char* title = load ? "LOAD GAME" : "SAVE GAME";
            uistyle::title(r, font, title, 44, 4);
        }
        {
            ArtFX::BlendGuard guard(r);
            uistyle::rule(r, CENTER_X, 88, 200, uistyle::LINE, 150, true);
        }

        // 行布局：label 左列（x=80, scale 3）、两行详情列（x=224, scale 2）；
        // 最宽行 = "DEEP SPACE / CORRIDOR  SCORE 12345  HP 3.5" = 42 字符 = 504px，
        // 224 + 504 = 728 < 面板内沿 755；BACKUP / 旧档 / 损坏原因同样落在 43 字符上限内。
        const int Y0 = 118, GAP = 43, ROW_H = 38;
        const int ROW_X = 52, ROW_W = 696;
        const int DETAIL_X = 224;
        const int DETAIL_MAX = 43;
        int rows = load ? loadRowCount() : saveRowCount();
        {
            ArtFX::BlendGuard guard(r);
            uistyle::panel(r, 42, 102, 716, 400, uistyle::LINE, 238);
            uistyle::frame(r, 37, 97, 726, 410, 16, 78);
        }
        for (int i = 0; i < rows; ++i) {
            int labelY = Y0 + i * GAP;
            int rowTop = labelY - 7;
            int rowMidY = rowTop + 19;
            std::string label;
            std::string line1, line2;
            int kind = SK_EMPTY;
            bool isSlot = false;
            const SaveMeta* meta = nullptr;
            if (load && i < SaveSystem::SLOT_COUNT) {
                label = SaveSystem::slotLabel(i);
                meta = &metas[i];
                isSlot = true;
            } else if (!load && i < 6) {
                label = SaveSystem::slotLabel(i + 1);
                meta = &metas[i + 1];
                isSlot = true;
            } else if (load && i == SaveSystem::SLOT_COUNT) {
                label = "BROWSE FILE...";
            } else if (!load && i == 6) {
                label = "SAVE AS...";
            } else {
                label = "BACK";
            }
            if (isSlot) fillSlotLines(*meta, line1, line2, kind);

            bool sel = (i == cursor);
            {
                ArtFX::BlendGuard guard(r);
                if (sel) {
                    uistyle::selection(r, ROW_X, rowTop, ROW_W, ROW_H);
                } else {
                    // 冷钢细分隔线（最后一行不画）。
                    if (i + 1 < rows) uistyle::fill(r, 64, rowTop + ROW_H + 1, 676, 1, uistyle::LINE, 46);
                }
            }

            // 左列标签：选中 = 琥珀；空/损坏/不可读 = 钢灰；有效档 = 冰白。
            const uistyle::C* lc = &uistyle::TEXT;
            int la = 232;
            if (sel) { lc = &uistyle::AMBER_HI; la = 255; }
            else if (isSlot && (kind == SK_EMPTY || kind == SK_BAD || kind == SK_OLDVER)) { lc = &uistyle::DIM; la = 205; }
            font.drawStringColor(r, label.c_str(), 80, labelY, 3, lc->r, lc->g, lc->b, la);

            if (isSlot) {
                // 详情第一行：chapter/segment · SCORE · HP（或 EMPTY / 损坏原因）。
                const uistyle::C* c1 = &uistyle::TEXT;
                int a1 = 228;
                if (kind == SK_EMPTY)       { c1 = &uistyle::FAINT; a1 = 215; }
                else if (kind == SK_BAD)    { c1 = &uistyle::DANGER_HI; a1 = 248; }
                else if (kind == SK_OLDVER) { c1 = &uistyle::AMBER_HI; a1 = 242; }
                else if (sel)               { c1 = &uistyle::TEXT_HI; a1 = 250; }
                std::string shown1 = fit(line1, DETAIL_MAX);
                font.drawStringColor(r, shown1.c_str(), DETAIL_X, rowTop + 5, 2, c1->r, c1->g, c1->b, a1);

                // 详情第二行：版本 + 日期/时间；BACKUP 用琥珀标记跟在后面。
                if (!line2.empty()) {
                    std::string shown2 = fit(line2, DETAIL_MAX);
                    font.drawStringColor(r, shown2.c_str(), DETAIL_X, rowTop + 21, 2,
                                         uistyle::DIM.r, uistyle::DIM.g, uistyle::DIM.b, sel ? 245 : 235);
                    if (kind == SK_BACKUP) {
                        int bx = DETAIL_X + (int)shown2.size() * 12 + 34;
                        if (bx + 6 * 12 <= 744) {
                            uistyle::dot(r, bx - 10, rowTop + 28, uistyle::AMBER, 245);
                            font.drawStringColor(r, "BACKUP", bx, rowTop + 21, 2,
                                                 uistyle::AMBER_HI.r, uistyle::AMBER_HI.g,
                                                 uistyle::AMBER_HI.b, 250);
                        }
                    }
                }
            }

            if (sel) {
                UIRenderer::drawMenuCursor(r, 62, rowMidY, 10);
                int lw = (int)label.size() * 6 * 3;
                UIRenderer::drawMenuUnderline(r, 80, labelY + 25, lw);
            }
        }
        const char* hint = fromPause ? "W/S:select  ENTER:confirm  ESC:back to pause"
                                     : "W/S:select  ENTER:confirm  ESC:back";
        uistyle::hint(r, font, hint, 545);
        drawStatus(r, font);
        drawConfirm(r, font);
    }

    void fillSlotInfo(const SaveMeta& m, std::string& info) {
        if (!m.valid) {
            // 损坏槽显示明确原因：OLD SAVE (v9) / NEWER SAVE (v11) / DAMAGED - CHECKSUM 等
            info = m.broken ? m.brokenText() : emptyText();
            return;
        }
        std::string chap = m.chapterTitle[0] ? std::string(m.chapterTitle) : std::string("?");
        std::string seg = segmentName(m.flow);
        info = chap;
        if (!seg.empty()) info += " / " + seg;
        info += "  SCORE " + SaveSystem::toStr(m.score);
        if (m.playerHP > 0) info += "  HP " + SaveSystem::toStr(m.playerHP);
        info += "  v" + m.versionText();
        info += "  " + m.timeText();
        if (m.fromBackup) info = "BACKUP - " + info;   // 主档损坏，读档将回退到 .bak
    }

    static std::string segmentName(int flow) {
        switch (flow) {
            case 0: return "GATE";
            case 1: return "CORRIDOR";
            case 2: return "SPHERE";
            case 3: return "CHASE";
            case 4: return "LAB";
            case 5: return "BOSS";
            case 6: return "ENDED";
            default: return "";
        }
    }
    static const char* emptyText() { return "- EMPTY -"; }

    // 路径过长时保留尾部（比截断尾部更有用：目录名在最后）。
    static std::string fitTail(const std::string& s, int maxChars) {
        if ((int)s.size() <= maxChars) return s;
        if (maxChars <= 2) return s.substr(0, maxChars);
        return ".." + s.substr(s.size() - (size_t)(maxChars - 2));
    }

    void drawBrowser(SDL_Renderer* r, const Font& font) {
        rendererBg(r);
        {
            ArtFX::BlendGuard guard(r);
            uistyle::frame(r, 26, 22, WIN_WIDTH - 52, WIN_HEIGHT - 44, 24, 105);
        }
        {
            const char* title = browser.saveMode ? "SAVE AS - CHOOSE FILE" : "LOAD FROM FILE";
            uistyle::title(r, font, title, 36, 3);
        }
        {
            ArtFX::BlendGuard guard(r);
            uistyle::rule(r, CENTER_X, 68, 190, uistyle::LINE, 150, true);
            // 当前目录（尾部优先，最多 58 字符，避免长路径溢出）；
            // y=82..96：与上方分隔线/下方列表面板各留 ~6px 呼吸空间。
            uistyle::fill(r, 46, 85, 2, 10, uistyle::CYAN, 200);
            font.drawStringColor(r, fitTail(browser.displayDir(), 58).c_str(), 56, 82, 2,
                                 uistyle::CYAN.r, uistyle::CYAN.g, uistyle::CYAN.b, 232);
            uistyle::panel(r, 40, 104, 720, 366, uistyle::LINE, 238);
            uistyle::frame(r, 35, 99, 730, 376, 16, 78);
        }

        const int VISIBLE = 9, GAP = 40, ROW_H = 32;
        const int row0 = 110;
        for (int s = 0; s < VISIBLE; ++s) {
            int idx = browser.scroll + s;
            if (idx >= (int)browser.rows.size()) break;
            const FileBrowser::Row& row = browser.rows[idx];
            int rowTop = row0 + s * GAP;
            bool sel = (idx == browser.cursor);
            if (sel) {
                ArtFX::BlendGuard guard(r);
                uistyle::selection(r, 52, rowTop, 696, ROW_H);
            }
            // 语义色：新建存档 = 琥珀（可操作）；目录 = 冷青（导航/信息）；
            // 存档 = 冰白；其余 = 钢灰。选中行统一用琥珀亮色。
            const uistyle::C* c = &uistyle::DIM;
            if (sel) c = &uistyle::AMBER_HI;
            else if (row.isNew) c = &uistyle::AMBER;
            else if (row.isDir) c = &uistyle::CYAN;
            else if (row.isSav) c = &uistyle::TEXT;
            else c = &uistyle::DIM;
            font.drawStringColor(r, fit(row.label, 48).c_str(), 80, rowTop + 9, 2,
                                 c->r, c->g, c->b, sel ? 250 : 235);
            if (sel) UIRenderer::drawMenuCursor(r, 62, rowTop + 16, 10);
        }
        if (browser.rows.empty()) {
            font.drawStringColor(r, "(EMPTY FOLDER)", 80, 119, 2,
                                 uistyle::DIM.r, uistyle::DIM.g, uistyle::DIM.b, 230);
        }
        // 滚动指示：条目超过一屏时在面板右侧画一条冷钢滚动槽 + 琥珀/冰白滑块。
        {
            int total = (int)browser.rows.size();
            if (total > VISIBLE) {
                ArtFX::BlendGuard guard(r);
                int trackX = 746, trackY = 112, trackH = 346;
                uistyle::fill(r, trackX, trackY, 2, trackH, uistyle::LINE, 70);
                int maxScroll = total - VISIBLE;
                int thumbH = trackH * VISIBLE / total;
                if (thumbH < 20) thumbH = 20;
                int sc = browser.scroll;
                if (sc < 0) sc = 0;
                if (sc > maxScroll) sc = maxScroll;
                int thumbY = trackY + (maxScroll > 0 ? (trackH - thumbH) * sc / maxScroll : 0);
                uistyle::fill(r, trackX, thumbY, 2, thumbH, uistyle::TEXT, 190);
            }
        }
        const char* hint = "W/S:move  ENTER:open/select  BKSP:up dir  ESC:cancel";
        uistyle::hint(r, font, hint, 545);
        drawStatus(r, font);
    }

    void rendererBg(SDL_Renderer* r) {
        // 冷墨深空：垂直渐变 + 稀疏冷星 + 极淡地平线光。完全确定（固定 hash），
        // 与 Ch2 深空宁静基调一致，不会因截图时间差造成像素漂移。
        ArtFX::BlendGuard guard(r);
        uistyle::gradientV(r, 0, 0, WIN_WIDTH, WIN_HEIGHT,
                           uistyle::C{6, 10, 17}, uistyle::C{1, 2, 5});
        uistyle::starfield(r, 150, 37);
        // 少量稍亮星 + 冷色十字星（保留"在宇宙里"的空间感，但不再泛绿）。
        for (int i = 0; i < 14; ++i) {
            int x = (int)(ArtFX::hash01(i * 53 + 7) * WIN_WIDTH);
            int y = (int)(ArtFX::hash01(i * 89 + 19) * (WIN_HEIGHT - 140));
            int b = 120 + (int)(ArtFX::hash01(i * 17 + 3) * 80);
            uistyle::C sc{b, (int)(b * 1.03), (int)(b * 1.12)};
            uistyle::fill(r, x, y, 1, 1, sc, 210);
            if (i % 5 == 0) {
                uistyle::fill(r, x - 2, y, 5, 1, sc, 105);
                uistyle::fill(r, x, y - 2, 1, 5, sc, 105);
            }
        }
        // 远处冷色地平线光（低对比）。
        uistyle::gradientV(r, 0, 468, WIN_WIDTH, 132,
                           uistyle::C{8, 14, 22}, uistyle::C{2, 4, 8}, 215, 255);
        uistyle::fill(r, 0, 468, WIN_WIDTH, 1, uistyle::LINE, 48);
        for (int i = 0; i < 7; ++i) {
            int y = 482 + i * 16;
            uistyle::fill(r, 0, y, WIN_WIDTH, 1, uistyle::C{60, 86, 104}, 26 + (6 - i) * 4);
        }
        // 顶部压暗，让标题区与星空分层。
        uistyle::gradientV(r, 0, 0, WIN_WIDTH, 120,
                           uistyle::C{2, 4, 8}, uistyle::C{2, 4, 8}, 170, 0);
    }

    void drawCentered(const Font& font, SDL_Renderer* r, const std::string& text, int y, int scale) {
        int w = (int)text.size() * 6 * scale;
        font.drawString(r, text.c_str(), CENTER_X - w / 2, y, scale);
    }

    void drawStatus(SDL_Renderer* r, const Font& font) {
        if (statusTimer <= 0 || statusText.empty()) return;
        // 贴在屏幕最底部（566..596）：不压保存/读档/浏览器界面 y=545 的操作提示行，
        // 也不压暂停菜单（y≤480）与 AUTOSAVE 告警行（y=502）。
        // 状态语义：成功=薄荷 / 失败=绯红 / 提示（备份回退等）=琥珀 / 信息=冷青。
        std::string text = fit(statusText, 58);
        int tw = (int)text.size() * 12;
        int w = tw + 52;
        int x = CENTER_X - w / 2;
        const uistyle::C* accent = &uistyle::CYAN;
        const uistyle::C* tcol = &uistyle::CYAN_HI;
        if (statusKind == ST_SUCCESS)      { accent = &uistyle::MINT; tcol = &uistyle::MINT_HI; }
        else if (statusKind == ST_ERROR)   { accent = &uistyle::DANGER; tcol = &uistyle::DANGER_HI; }
        else if (statusKind == ST_NOTICE)  { accent = &uistyle::AMBER; tcol = &uistyle::AMBER_HI; }
        {
            ArtFX::BlendGuard guard(r);
            uistyle::panel(r, x, WIN_HEIGHT - 34, w, 30, *accent, 248);
            uistyle::dot(r, x + 16, WIN_HEIGHT - 19, *accent, 245);
        }
        font.drawStringColor(r, text.c_str(), CENTER_X - tw / 2, WIN_HEIGHT - 26, 2,
                             tcol->r, tcol->g, tcol->b, 250);
    }

    void drawConfirm(SDL_Renderer* r, const Font& font) {
        if (!confirmActive) return;
        // 确认框 = 当前焦点交互：墨玻璃 + 琥珀细边（暖色只给此刻的抉择）。
        {
            ArtFX::BlendGuard guard(r);
            uistyle::fill(r, 0, 0, WIN_WIDTH, WIN_HEIGHT, uistyle::C{2, 4, 8}, 210);
        }
        int w = 600, h = 112;
        int x = CENTER_X - w / 2, y = WIN_HEIGHT / 2 - h / 2;
        {
            ArtFX::BlendGuard guard(r);
            uistyle::panel(r, x, y, w, h, uistyle::AMBER, 250);
            ArtFX::bracket(r, x + 7, y + 7, w - 14, h - 14, 12,
                           uistyle::AMBER.r, uistyle::AMBER.g, uistyle::AMBER.b, 150);
        }
        // 确认文案最长 43 字符（"LOAD SLOT 1? CURRENT PROGRESS WILL BE LOST"）→ 516px，
        // 600 面板内两侧各留 42px；fit(46) 兜底防止未来文案溢出。
        std::string shown = fit(confirmText, 46);
        int tw = (int)shown.size() * 12;
        font.drawStringColor(r, shown.c_str(), CENTER_X - tw / 2, y + 28, 2,
                             uistyle::TEXT_HI.r, uistyle::TEXT_HI.g, uistyle::TEXT_HI.b, 255);
        // 选项行：ENTER:YES = 琥珀（确认动作），ESC:NO = 钢灰；保持原文案与间距。
        const char* yes = "ENTER:YES";
        const char* no = "ESC:NO";
        int hw = 19 * 12;   // "ENTER:YES    ESC:NO" 共 19 字符
        int hx = CENTER_X - hw / 2;
        font.drawStringColor(r, yes, hx, y + 68, 2,
                             uistyle::AMBER_HI.r, uistyle::AMBER_HI.g, uistyle::AMBER_HI.b, 250);
        font.drawStringColor(r, no, hx + 13 * 12, y + 68, 2,
                             uistyle::DIM.r, uistyle::DIM.g, uistyle::DIM.b, 235);
    }

    // 状态提示在任意界面顶部绘制（LOAD 失败信息等）
    void drawStatusOverlay(SDL_Renderer* r, const Font& font) { drawStatus(r, font); }
};
