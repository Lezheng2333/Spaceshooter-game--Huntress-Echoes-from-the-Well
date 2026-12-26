#pragma once

// ============== SaveSystem — 存档格式 / 文件 IO / 设置持久化 ==============
// 存档文件布局（全部小端序）：
//   SaveHeader { char magic[8]="SFSSAVE0"; u32 fmtVer; u32 gameVer; u32 payloadBytes; u32 payloadCrc32; }
//   payload    { SaveMeta; 各系统状态 ... }   ← 由 Game::serializeAll() 以固定顺序写入
// 读档时先校验 magic/版本/长度/CRC，任何一项失败都拒绝载入并提示，不会崩溃。
//
// 落盘原子性（S1）：
//   写入：点前缀临时文件 `.<name>.tmp` → fflush + fsync + fclose → 旧档轮换为 `.<name>.bak`
//         → rename(tmp, path) 原子替换 → fsync 目录。任何一步失败都保留旧档、清理 tmp。
//   读取：主文件校验失败时自动尝试 `.<name>.bak`；readMeta/loadFromPath 都支持回退。
//   --mknodes 等批量生成可传 keepBackup=false，不留下 .bak。
// 布局/版本号不变：SAVE_FORMAT_VERSION 仍为 10；SaveMeta 的 broken/fromBackup 字段仅界面用。

#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>
#include <algorithm>

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static const char SAVE_MAGIC[8] = {'S', 'F', 'S', 'S', 'A', 'V', 'E', '0'};
static const uint32_t SAVE_FORMAT_VERSION = 10;   // v10: Ch3 1A 巨镜 / 1B 双水晶机关（Ch3GlassPalace::visit 追加 mirrors/crystals；v9 及更早不兼容；post-v1.3.1 dev）
static const uint32_t SAVE_GAME_VERSION = 10302;  // 游戏版本：major*10000 + minor*100 + patch（Ver 1.3.2；1A/1B 改版）

// ============== CRC32 ==============
static inline uint32_t saveCrc32(const unsigned char* d, size_t n) {
    static uint32_t table[256];
    static bool init = false;
    if (!init) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        init = true;
    }
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; ++i) c = table[(c ^ d[i]) & 0xFFu] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

// ============== SaveArchive — 双端序列化（writing=true 写，false 读） ==============
// 用法：每个状态类实现 template<class Ar> void visit(Ar& ar) { ar.ioNum(field); ... }
class SaveArchive {
public:
    static const uint32_t MAX_ELEMS = 300000;   // 向量长度上限（防损坏文件炸内存）
    static const uint32_t MAX_STRING = 200000;  // 字符串长度上限

    bool writing;
    bool bad;                      // 读取越界 / 非法长度 → true
    std::vector<unsigned char> buf; // 写=输出缓冲，读=输入数据
    size_t rp;                     // 读指针

    explicit SaveArchive(bool w = true) : writing(w), bad(false), rp(0) {}

    void raw(void* p, size_t n) {
        if (bad || n == 0) return;
        if (writing) {
            const unsigned char* s = (const unsigned char*)p;
            buf.insert(buf.end(), s, s + n);
        } else {
            if (rp + n > buf.size()) { bad = true; memset(p, 0, n); return; }
            memcpy(p, buf.data() + rp, n);
            rp += n;
        }
    }

    // 数值（bool 请用 ioBool；enum 请用 ioEnum）
    template <class T> void ioNum(T& v) { raw(&v, sizeof(T)); }

    void ioBool(bool& v) {
        unsigned char b = v ? 1 : 0;
        raw(&b, 1);
        if (!writing) v = (b != 0);
    }

    template <class E> void ioEnum(E& v) {
        int t = (int)v;
        ioNum(t);
        if (!writing) v = (E)t;
    }

    void ioBytes(void* p, size_t n) { raw(p, n); }

    void ioStr(std::string& s) {
        uint32_t n = writing ? (uint32_t)s.size() : 0u;
        ioNum(n);
        if (bad) return;
        if (n > MAX_STRING) { bad = true; if (!writing) s.clear(); return; }
        if (writing) { if (n) raw(&s[0], n); }
        else { s.resize(n); if (n) raw(&s[0], n); }
    }

    template <class T> void ioVecStr(std::vector<T>& v) {   // T = std::string
        uint32_t n = writing ? (uint32_t)v.size() : 0u;
        ioNum(n);
        if (bad) return;
        if (n > MAX_ELEMS) { bad = true; if (!writing) v.clear(); return; }
        if (!writing) v.resize(n);
        for (uint32_t i = 0; i < n; ++i) ioStr(v[i]);
    }

    template <class T> void ioVecNum(std::vector<T>& v) {   // T = POD 数值
        uint32_t n = writing ? (uint32_t)v.size() : 0u;
        ioNum(n);
        if (bad) return;
        if (n > MAX_ELEMS) { bad = true; if (!writing) v.clear(); return; }
        if (!writing) v.resize(n);
        if (n) raw(v.data(), (size_t)n * sizeof(T));
    }

    template <class T> void ioVecObj(std::vector<T>& v) {   // T 需实现 visit(Ar&)
        uint32_t n = writing ? (uint32_t)v.size() : 0u;
        ioNum(n);
        if (bad) return;
        if (n > MAX_ELEMS) { bad = true; if (!writing) v.clear(); return; }
        if (!writing) v.resize(n);
        for (uint32_t i = 0; i < n; ++i) v[i].visit(*this);
    }

    template <class T> void ioObj(T& v) { v.visit(*this); }
};

// ============== SaveHeader ==============
#pragma pack(push, 1)
struct SaveHeader {
    char magic[8];
    uint32_t fmtVer;
    uint32_t gameVer;
    uint32_t payloadBytes;
    uint32_t payloadCrc32;
};
#pragma pack(pop)

// ============== SaveMeta — 存档槽列表所需的摘要（位于 payload 最前端） ==============
struct SaveMeta {
    uint32_t fmtVer;
    uint32_t gameVer;
    uint32_t savedAt;        // unix 时间戳
    uint32_t playFrames;     // 本局游戏帧数
    int chapterIdx;          // 0-based 章节
    char chapterTitle[24];   // 章节名（显示用）
    int score;
    int baseHP;              // Ch1 基地血量
    double playerHP;         // Ch2 战机血量（v4：支持 0.5 HP 半心）
    int flow;                // Ch2Flow（-1 = 第一章）
    int plane;               // 0=Ch2Trainer 1=NightElf 2=TrainingPlane
    bool valid;
    bool broken;             // 文件存在但读不出（损坏 / 版本不符）——仅界面用，不入档
    // ---- 以下字段仅界面/诊断用：不参与 visit()，不改变 v10 存档布局 ----
    bool fromBackup;         // 主档损坏/缺失，摘要来自 .bak（读档时会回退到备份）
    int brokenCode;          // SaveSystem::SaveErrKind（0=正常）
    char brokenReason[40];   // 槽位显示的明确原因（OLD SAVE / NEWER SAVE / DAMAGED - ...）

    SaveMeta() : fmtVer(SAVE_FORMAT_VERSION), gameVer(SAVE_GAME_VERSION), savedAt(0), playFrames(0),
                 chapterIdx(0), score(0), baseHP(0), playerHP(0.0), flow(-1), plane(0),
                 valid(false), broken(false), fromBackup(false), brokenCode(0) {
        chapterTitle[0] = '\0';
        brokenReason[0] = '\0';
    }

    void setTitle(const char* t) {
        // 必须整块清零：snprintf 不会填充尾部，否则存档字节不确定（无法做逐字节校验）
        memset(chapterTitle, 0, sizeof(chapterTitle));
        snprintf(chapterTitle, sizeof(chapterTitle), "%s", t ? t : "");
    }

    template <class Ar> void visit(Ar& ar) {
        ar.ioNum(fmtVer);
        ar.ioNum(gameVer);
        ar.ioNum(savedAt);
        ar.ioNum(playFrames);
        ar.ioNum(chapterIdx);
        ar.ioBytes(chapterTitle, sizeof(chapterTitle));
        ar.ioNum(score);
        ar.ioNum(baseHP);
        ar.ioNum(playerHP);
        ar.ioNum(flow);
        ar.ioNum(plane);
    }

    std::string versionText() const {
        char b[24];
        snprintf(b, sizeof(b), "%u.%u.%u", gameVer / 10000, (gameVer / 100) % 100, gameVer % 100);
        return std::string(b);
    }

    std::string timeText() const {
        if (savedAt == 0) return "--";
        time_t t = (time_t)savedAt;
        struct tm tmv;
        localtime_r(&t, &tmv);
        char b[32];
        strftime(b, sizeof(b), "%Y-%m-%d %H:%M", &tmv);
        return std::string(b);
    }

    // 损坏槽位的明确原因（旧档/新档/损坏）；空时退回旧文案
    std::string brokenText() const {
        if (brokenReason[0]) return std::string(brokenReason);
        return std::string("UNREADABLE / WRONG VERSION");
    }
};

// ============== SaveSystem — 路径解析 / 文件读写 / 目录枚举 ==============
class SaveSystem {
public:
    // 存档读取失败原因分类（仅用于 UI 展示与诊断，不进存档）
    enum SaveErrKind {
        SE_NONE = 0,
        SE_READ,          // 文件打不开/空文件
        SE_TOO_SHORT,     // 比文件头还短
        SE_BAD_MAGIC,     // 不是存档文件
        SE_OLD_FORMAT,    // 旧版存档（如 v9）
        SE_NEW_FORMAT,    // 更新版本的存档（如 v11）
        SE_TRUNCATED,     // payloadBytes 大于文件实际长度
        SE_TRAILING,      // 文件在 payload 之后还有多余字节
        SE_CRC,           // CRC32 不匹配
        SE_META,          // 摘要读取越界
        SE_STRUCTURE      // Game 层：payload 结构不符 / 截短 / 未精确消费
    };

    static bool dirExists(const std::string& p) {
        struct stat st;
        return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
    }
    static bool fileExists(const std::string& p) {
        struct stat st;
        return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
    }
    static bool ensureDir(const std::string& p) {
        if (dirExists(p)) return true;
        return mkdir(p.c_str(), 0755) == 0;
    }
    static bool writable(const std::string& p) { return access(p.c_str(), W_OK) == 0; }

    static std::string appSupportDir() {
        const char* home = getenv("HOME");
        std::string base = home ? std::string(home) : std::string(".");
        return base + "/Library/Application Support/HuntressEchoesFromTheWell";
    }

    // 存档根目录优先级：
    //   1. 环境变量 HUNTRESS_SAVE_DIR（兼容旧变量 SFSS_SAVE_DIR）
    //   2. 开发构建注入的项目根目录/saves（Makefile 的 SFSS_PROJECT_SAVE_DIR）
    //   3. 当前工作目录的 ./saves（兼容旧的开发运行方式）
    //   4. ~/Library/Application Support/HuntressEchoesFromTheWell/saves（便携版兜底）
    // 项目路径在编译期写入，因此无论从哪个目录启动 shooter，都不会再把存档写到启动目录。
    static const std::string& baseDir() {
        static std::string cached;
        if (!cached.empty()) return cached;
        const char* forced = getenv("HUNTRESS_SAVE_DIR");
        if (!forced || !forced[0]) forced = getenv("SFSS_SAVE_DIR");  // 旧启动器兼容
        if (forced && forced[0]) {
            std::string dir = forced;
            ensureDir(dir);
            cached = dir;
            return cached;
        }
#ifdef SFSS_PROJECT_SAVE_DIR
        // 路径由 Makefile 以绝对路径注入；拷贝二进制到其他机器导致目录不可写时自动回退。
        std::string projectSaves = SFSS_PROJECT_SAVE_DIR;
        if (ensureDir(projectSaves) && writable(projectSaves)) {
            cached = projectSaves;
            return cached;
        }
#endif
        std::string local = "saves";
        if (ensureDir(local) && writable(local)) { cached = local; return cached; }
        std::string app = appSupportDir();
        ensureDir(app);
        std::string sub = app + "/saves";
        ensureDir(sub);
        cached = sub;
        return cached;
    }

    static std::string slotPath(int idx) {
        char name[32];
        if (idx <= 0) snprintf(name, sizeof(name), "/auto.sav");
        else          snprintf(name, sizeof(name), "/slot%d.sav", idx);
        return baseDir() + name;
    }
    static const char* slotLabel(int idx) {
        static const char* labels[7] = {"AUTO", "SLOT 1", "SLOT 2", "SLOT 3", "SLOT 4", "SLOT 5", "SLOT 6"};
        if (idx < 0) idx = 0;
        if (idx > 6) idx = 6;
        return labels[idx];
    }
    static const int SLOT_COUNT = 7;   // 0=AUTO（自动写入） 1..6=手动槽

    static std::string settingsPath() { return baseDir() + "/settings.dat"; }

    // ---- 点前缀伴随文件：/dir/slot1.sav → /dir/.slot1.sav.tmp / /dir/.slot1.sav.bak ----
    // 点前缀保证 listDir()/FileBrowser 天然隐藏，不会把临时文件/备份当存档列出来。
    static std::string siblingHidden(const std::string& path, const char* suffix) {
        size_t pos = path.find_last_of('/');
        if (pos == std::string::npos) return std::string(".") + path + suffix;
        return path.substr(0, pos + 1) + "." + path.substr(pos + 1) + suffix;
    }
    static std::string backupPath(const std::string& path) { return siblingHidden(path, ".bak"); }
    static std::string tempPath(const std::string& path) { return siblingHidden(path, ".tmp"); }
    static std::string dirOf(const std::string& path) {
        size_t pos = path.find_last_of('/');
        if (pos == std::string::npos) return std::string(".");
        if (pos == 0) return std::string("/");
        return path.substr(0, pos);
    }
    static bool hasSaveOrBackup(const std::string& path) {
        return fileExists(path) || fileExists(backupPath(path));
    }
    // 清理某存档的 .bak/.tmp 伴随文件（含旧版可见命名 path+".bak"/path+".tmp"）。
    // --mknodes 刷新节点前调用，保证 saves/ 只留下 n01–n35 + NODES_README（不碰其它存档）。
    static void removeSidecars(const std::string& path) {
        remove(backupPath(path).c_str());
        remove(tempPath(path).c_str());
        remove((path + ".bak").c_str());
        remove((path + ".tmp").c_str());
    }

    // 目标文件是否像一份完整合法的当前版本存档（header/版本/长度/CRC；不解析 payload）
    static bool saveFileLooksValid(const std::string& path) {
        std::vector<unsigned char> file;
        std::string e;
        if (!readBytes(path, file)) return false;
        SaveArchive ar(false);
        return unpack(file, ar, e);
    }

    // 原子写盘（S1）：
    //   1) 点前缀 tmp 写入 + fflush + fsync + fclose（close 不等于落盘）；
    //   2) keepBackup 时把现有旧档轮换为 .bak（若旧档本身已损坏且已有 .bak，则保留旧 .bak，
    //      不把唯一的好备份覆盖成坏文件）；
    //   3) rename(tmp, path) 原子替换；失败时尽量把旧档放回原位并清理 tmp；
    //   4) fsync 目录（尽力而为）。
    // 返回 false 时 errOut（若给出）说明原因；msOut（若给出）回写耗时毫秒。
    // 目标路径已存在但不是普通文件（例如目录）→ 直接拒绝，绝不改动它。
    static bool writeBytes(const std::string& path, const std::vector<unsigned char>& data,
                           bool keepBackup = true, std::string* errOut = nullptr, double* msOut = nullptr) {
        auto t0 = std::chrono::steady_clock::now();
        auto finish = [&](bool ok, const char* msg) -> bool {
            if (msOut) *msOut = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - t0).count();
            if (errOut) *errOut = ok ? std::string() : std::string(msg);
            return ok;
        };
        const std::string dir = dirOf(path);
        const std::string tmp = tempPath(path);
        const std::string bak = backupPath(path);

        struct stat st;
        if (stat(path.c_str(), &st) == 0 && !S_ISREG(st.st_mode))
            return finish(false, "TARGET IS NOT A FILE");

        // ---- 1) 写临时文件并落盘 ----
        FILE* f = fopen(tmp.c_str(), "wb");
        if (!f) return finish(false, "CANNOT OPEN TEMP FILE");
        bool writeOk = true, syncOk = true;
        if (!data.empty() && fwrite(data.data(), 1, data.size(), f) != data.size()) writeOk = false;
        if (writeOk && fflush(f) != 0) writeOk = false;
        if (writeOk && fsync(fileno(f)) != 0) syncOk = false;
        if (fclose(f) != 0) writeOk = false;
        if (!writeOk || !syncOk) {
            remove(tmp.c_str());
            return finish(false, writeOk ? "FSYNC FAILED" : "WRITE FAILED");
        }

        // ---- 2) 旧档轮换为 .bak ----
        bool rotated = false;
        if (keepBackup && fileExists(path)) {
            bool targetLooksValid = saveFileLooksValid(path);
            bool bakExists = fileExists(bak);
            if (targetLooksValid || !bakExists) {
                if (bakExists && remove(bak.c_str()) != 0) {
                    remove(tmp.c_str());
                    return finish(false, "BACKUP FAILED");
                }
                if (rename(path.c_str(), bak.c_str()) != 0) {
                    remove(tmp.c_str());
                    return finish(false, "BACKUP FAILED");
                }
                rotated = true;
            }
        }

        // ---- 3) 原子替换 ----
        if (rename(tmp.c_str(), path.c_str()) != 0) {
            // Windows/MSVCRT：目标存在时 rename 可能失败 → 目标已轮换到 .bak 后重试
            bool retried = false;
            if (fileExists(path) && remove(path.c_str()) == 0)
                retried = (rename(tmp.c_str(), path.c_str()) == 0);
            if (!retried) {
                if (rotated) rename(bak.c_str(), path.c_str());   // 尽力放回旧档
                remove(tmp.c_str());
                return finish(false, "RENAME FAILED");
            }
        }

        // ---- 4) 目录项落盘（失败不撤销已完成的原子替换）----
        int dfd = open(dir.c_str(), O_RDONLY);
        if (dfd >= 0) { fsync(dfd); close(dfd); }
        return finish(true, "");
    }

    static bool readBytes(const std::string& path, std::vector<unsigned char>& out) {
        out.clear();
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return false;
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        if (sz <= 0) { fclose(f); return false; }
        fseek(f, 0, SEEK_SET);
        out.resize((size_t)sz);
        bool ok = (fread(out.data(), 1, (size_t)sz, f) == (size_t)sz);
        fclose(f);
        if (!ok) out.clear();
        return ok;
    }

    // 组装完整存档文件内容（header + payload + CRC）
    static std::vector<unsigned char> pack(const std::vector<unsigned char>& payload) {
        SaveHeader h;
        memcpy(h.magic, SAVE_MAGIC, 8);
        h.fmtVer = SAVE_FORMAT_VERSION;
        h.gameVer = SAVE_GAME_VERSION;
        h.payloadBytes = (uint32_t)payload.size();
        h.payloadCrc32 = saveCrc32(payload.empty() ? (const unsigned char*)"" : payload.data(),
                                   payload.size());
        std::vector<unsigned char> out;
        out.resize(sizeof(SaveHeader));
        memcpy(out.data(), &h, sizeof(SaveHeader));
        out.insert(out.end(), payload.begin(), payload.end());
        return out;
    }

    // 校验 header + 版本 + 长度 + CRC；成功时把 payload 交给 ar（已就绪的读档 archive）。
    // 文件长度必须精确等于 header + payloadBytes（尾部多字节视为损坏，不静默忽略）。
    // kindOut（可选）回写 SaveErrKind，供槽位列表显示明确原因。
    static bool unpack(std::vector<unsigned char>& file, SaveArchive& ar, std::string& err,
                       int* kindOut = nullptr) {
        if (kindOut) *kindOut = SE_NONE;
        err.clear();
        if (file.size() < sizeof(SaveHeader)) {
            err = "FILE TOO SHORT";
            if (kindOut) *kindOut = SE_TOO_SHORT;
            return false;
        }
        SaveHeader h;
        memcpy(&h, file.data(), sizeof(SaveHeader));
        if (memcmp(h.magic, SAVE_MAGIC, 8) != 0) {
            err = "NOT A SAVE FILE";
            if (kindOut) *kindOut = SE_BAD_MAGIC;
            return false;
        }
        // 只按"存档结构版本"把关：格式没变就允许读旧版本的档（游戏版本号仅作显示/诊断）。
        // 规则：任何影响 serializeAll() 字段顺序/类型的改动，都必须把 SAVE_FORMAT_VERSION +1。
        // 不做旧档迁移：旧版（v9 及更早）与更新版本（v11+）都明确拒绝并给出可读原因。
        if (h.fmtVer != SAVE_FORMAT_VERSION) {
            if (h.fmtVer < SAVE_FORMAT_VERSION) {
                err = "OLD SAVE (v" + toStr((int)h.fmtVer) + ") - INCOMPATIBLE";
                if (kindOut) *kindOut = SE_OLD_FORMAT;
            } else {
                err = "NEWER SAVE (v" + toStr((int)h.fmtVer) + ") - UPDATE GAME";
                if (kindOut) *kindOut = SE_NEW_FORMAT;
            }
            return false;
        }
        size_t expected = sizeof(SaveHeader) + (size_t)h.payloadBytes;
        if (file.size() < expected) {
            err = "FILE TRUNCATED";
            if (kindOut) *kindOut = SE_TRUNCATED;
            return false;
        }
        if (file.size() > expected) {
            err = "TRAILING DATA";
            if (kindOut) *kindOut = SE_TRAILING;
            return false;
        }
        const unsigned char* p = file.data() + sizeof(SaveHeader);
        if (saveCrc32(p, h.payloadBytes) != h.payloadCrc32) {
            err = "CHECKSUM MISMATCH";
            if (kindOut) *kindOut = SE_CRC;
            return false;
        }
        ar.writing = false;
        ar.bad = false;
        ar.rp = 0;
        ar.buf.assign(p, p + h.payloadBytes);
        return true;
    }

    // 用失败原因填充 SaveMeta 的 UI-only 字段（不进 visit）
    static void fillBrokenMeta(SaveMeta& m, int kind, const std::string& err) {
        m = SaveMeta();
        m.valid = false;
        m.broken = true;
        m.brokenCode = kind;
        const char* reason = "UNREADABLE";
        switch (kind) {
            case SE_TOO_SHORT:  reason = "DAMAGED - TOO SHORT"; break;
            case SE_BAD_MAGIC:  reason = "DAMAGED - NOT A SAVE"; break;
            case SE_TRUNCATED:  reason = "DAMAGED - TRUNCATED"; break;
            case SE_TRAILING:   reason = "DAMAGED - EXTRA DATA"; break;
            case SE_CRC:        reason = "DAMAGED - CHECKSUM"; break;
            case SE_META:       reason = "DAMAGED - META"; break;
            case SE_STRUCTURE:  reason = "DAMAGED - BAD STRUCTURE"; break;
            case SE_OLD_FORMAT:
            case SE_NEW_FORMAT:
                snprintf(m.brokenReason, sizeof(m.brokenReason), "%s", err.c_str());
                return;
            default: break;
        }
        snprintf(m.brokenReason, sizeof(m.brokenReason), "%s", reason);
    }

    // 单文件读摘要（不尝试备份）；失败时 meta 带上明确原因。
    static bool readMetaSingle(const std::string& path, SaveMeta& meta, std::string& err) {
        meta = SaveMeta();
        std::vector<unsigned char> file;
        if (!readBytes(path, file)) {
            err = "CANNOT READ FILE";
            fillBrokenMeta(meta, SE_READ, err);
            return false;
        }
        SaveArchive ar(false);
        int kind = SE_NONE;
        if (!unpack(file, ar, err, &kind)) {
            fillBrokenMeta(meta, kind, err);
            return false;
        }
        meta = SaveMeta();
        meta.visit(ar);
        if (ar.bad) {
            err = "META CORRUPTED";
            fillBrokenMeta(meta, SE_META, err);
            return false;
        }
        meta.valid = true;
        meta.broken = false;
        return true;
    }

    // 只读摘要（供读档列表显示），不解析完整状态。
    // 主文件失败时自动尝试 .bak；来自备份时 meta.fromBackup=true（槽位显示 BACKUP 标记，
    // 读档会回退到备份并提示 LOADED FROM BACKUP）。
    static bool readMeta(const std::string& path, SaveMeta& meta, std::string& err) {
        std::string perr;
        if (readMetaSingle(path, meta, perr)) {
            meta.fromBackup = false;
            err.clear();
            return true;
        }
        const std::string bak = backupPath(path);
        if (fileExists(bak)) {
            SaveMeta bm;
            std::string berr;
            if (readMetaSingle(bak, bm, berr)) {
                bm.fromBackup = true;
                meta = bm;
                err.clear();
                return true;
            }
            if (perr == "CANNOT READ FILE") {   // 主档缺失：报告备份的问题
                meta = bm;
                meta.fromBackup = false;
                err = berr;
                return false;
            }
        }
        err = perr;
        return false;
    }

    static std::string toStr(double v) {
        char b[32];
        double rounded = std::floor(v + 1e-6);
        if (std::fabs(v - rounded) < 0.001) snprintf(b, sizeof(b), "%d", (int)rounded);
        else snprintf(b, sizeof(b), "%.1f", v);
        return std::string(b);
    }
    static std::string toStr(int v) {
        char b[16];
        snprintf(b, sizeof(b), "%d", v);
        return std::string(b);
    }

    // 目录枚举：先子目录（按名字排序），后文件；"." 与隐藏文件跳过
    struct Entry { std::string name; bool isDir; };
    static void listDir(const std::string& dir, std::vector<Entry>& out) {
        out.clear();
        DIR* d = opendir(dir.c_str());
        if (!d) return;
        struct dirent* e;
        while ((e = readdir(d)) != NULL) {
            std::string n = e->d_name;
            if (n == "." || n == "..") continue;
            if (n.size() > 0 && n[0] == '.') continue;   // 隐藏文件（含 .tmp/.bak 伴随文件）
            // 旧版遗留的可见临时/备份名（path+".tmp"/path+".bak"）同样不进列表
            if (n.size() > 4 && n.compare(n.size() - 4, 4, ".tmp") == 0) continue;
            if (n.size() > 4 && n.compare(n.size() - 4, 4, ".bak") == 0) continue;
            std::string full = dir + "/" + n;
            struct stat st;
            if (stat(full.c_str(), &st) != 0) continue;
            Entry en;
            en.name = n;
            en.isDir = S_ISDIR(st.st_mode);
            out.push_back(en);
        }
        closedir(d);
        std::sort(out.begin(), out.end(), [](const Entry& a, const Entry& b) {
            if (a.isDir != b.isDir) return a.isDir > b.isDir;
            return a.name < b.name;
        });
    }

    static std::string parentOf(const std::string& dir) {
        if (dir == "/" || dir.empty()) return "/";
        size_t pos = dir.find_last_of('/');
        if (pos == std::string::npos) return ".";
        if (pos == 0) return "/";
        return dir.substr(0, pos);
    }

    // 自动文件名（另存为用）：save_20250829_142600.sav
    static std::string autoFileName() {
        time_t t = time(nullptr);
        struct tm tmv;
        localtime_r(&t, &tmv);
        char b[64];
        strftime(b, sizeof(b), "save_%Y%m%d_%H%M%S.sav", &tmv);
        return std::string(b);
    }
};

// ============== FileBrowser — 游戏内迷你文件浏览器（自由读档 / 另存为） ==============
class FileBrowser {
public:
    struct Row {
        std::string label;   // 显示文本
        std::string path;    // 完整路径（".." 行为父目录）
        bool isDir;
        bool isNew;          // 另存为模式下的"新文件"行
        bool isSav;
    };

    std::string dir;
    std::vector<Row> rows;
    int cursor;
    bool saveMode;          // false=读档模式（选文件读取） true=另存为模式（选目录/文件名）
    std::string newName;    // 另存为模式下的自动文件名
    int scroll;

    FileBrowser() : cursor(0), saveMode(false), scroll(0) {}

    void open(const std::string& startDir, bool saveAs) {
        dir = startDir;
        saveMode = saveAs;
        cursor = 0;
        scroll = 0;
        refresh();
    }

    void refresh() {
        rows.clear();
        // 另存为模式：第一行是"新文件"（自动命名），读档模式没有
        if (saveMode) {
            Row r;
            r.label = "[ NEW FILE: " + newName + " ]";
            r.path = dir + "/" + newName;
            r.isDir = false; r.isNew = true; r.isSav = true;
            rows.push_back(r);
        }
        if (dir != "/") {
            Row up;
            up.label = "../";
            up.path = SaveSystem::parentOf(dir);
            up.isDir = true; up.isNew = false; up.isSav = false;
            rows.push_back(up);
        }
        std::vector<SaveSystem::Entry> entries;
        SaveSystem::listDir(dir, entries);
        for (size_t i = 0; i < entries.size(); ++i) {
            Row r;
            r.isDir = entries[i].isDir;
            r.isNew = false;
            r.isSav = false;
            r.path = dir + "/" + entries[i].name;
            if (r.isDir) {
                r.label = entries[i].name + "/";
            } else {
                r.label = entries[i].name;
                size_t n = entries[i].name.size();
                r.isSav = (n > 4 && entries[i].name.compare(n - 4, 4, ".sav") == 0);
            }
            if (!r.isDir && !saveMode && !r.isSav) continue;   // 读档模式只列 .sav
            rows.push_back(r);
        }
        if (cursor >= (int)rows.size()) cursor = (int)rows.size() - 1;
        if (cursor < 0) cursor = 0;
        clampScroll();
    }

    void clampScroll() {
        const int VISIBLE = 9;
        if (cursor < scroll) scroll = cursor;
        if (cursor >= scroll + VISIBLE) scroll = cursor - VISIBLE + 1;
        if (scroll < 0) scroll = 0;
    }

    void move(int d) {
        if (rows.empty()) return;
        cursor += d;
        if (cursor < 0) cursor = 0;
        if (cursor >= (int)rows.size()) cursor = (int)rows.size() - 1;
        clampScroll();
    }

    const Row* current() const {
        if (cursor < 0 || cursor >= (int)rows.size()) return nullptr;
        return &rows[cursor];
    }

    bool enterDir(const std::string& p) {
        if (!SaveSystem::dirExists(p)) return false;
        dir = p;
        cursor = 0; scroll = 0;
        refresh();
        return true;
    }

    bool goUp() {
        if (dir == "/") return false;
        return enterDir(SaveSystem::parentOf(dir));
    }

    std::string displayDir() const {
        // 路径过长时省略中段
        if (dir.size() <= 46) return dir;
        return "..." + dir.substr(dir.size() - 43);
    }
};

// ============== GameSettings — OPTIONS 设置持久化 ==============
// settings.dat 为逐行 "key value" 文本（version 2 起新增 reduce_shake / reduce_flash）：
//   - 逐行健壮解析：坏行/未知键忽略；缺键用默认值；越界 clamp；v1 老文件（无 reduce_*）兼容。
//   - save() 复用 SaveSystem::writeBytes（点前缀 tmp + fsync + rename 原子替换），返回 bool；
//     settings 不做 .bak 轮换（解析本身能容忍缺键/坏行，缺省即默认值）。
struct GameSettings {
    int aimAssist;   // 0/1
    int voiceLang;   // 0=中文 1=English 2=OFF
    int bgm, sfx;    // 1..10
    int eqLow, eqMid, eqHigh;  // -5..5
    int reduceShake, reduceFlash;  // 0/1 无障碍：减少震动 / 减少闪屏（v2 新增；默认 0，不进存档 payload）
    // 仅诊断用（不写盘、不入档）
    int loadedVersion;   // 读到的 version 行（缺省按 v1）
    int badLines;        // load() 忽略的畸形行数

    static const int SETTINGS_VERSION = 2;

    GameSettings() : aimAssist(0), voiceLang(0), bgm(7), sfx(7), eqLow(0), eqMid(0), eqHigh(0),
                     reduceShake(0), reduceFlash(0), loadedVersion(0), badLines(0) {}

    static int clampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
    static int clampLong(long v, int lo, int hi) {
        return v < (long)lo ? lo : (v > (long)hi ? hi : (int)v);
    }

    // 逐行解析；返回 true=读到了文件（即使有坏行），false=文件不存在（保持默认值）。
    // 先整体重置为默认值，保证"缺键默认"。
    bool load() {
        *this = GameSettings();
        FILE* f = fopen(SaveSystem::settingsPath().c_str(), "rb");
        if (!f) return false;
        char line[1024];
        while (fgets(line, sizeof(line), f)) {
            // 去掉注释（# 起）与首尾空白/CR/LF
            char* hash = strchr(line, '#');
            if (hash) *hash = '\0';
            size_t n = strlen(line);
            while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' ||
                             line[n - 1] == ' ' || line[n - 1] == '\t')) line[--n] = '\0';
            char* p = line;
            while (*p == ' ' || *p == '\t') ++p;
            if (!*p) continue;

            // key token
            char* key = p;
            while (*p && *p != ' ' && *p != '\t') ++p;
            if (*p) *p++ = '\0';
            while (*p == ' ' || *p == '\t') ++p;
            if (!*p) { badLines++; continue; }          // 只有键没有值 → 坏行

            // value token（必须是完整十进制整数；行尾多余 token 视为坏行）
            char* valTok = p;
            while (*p && *p != ' ' && *p != '\t') ++p;
            if (*p) *p++ = '\0';
            while (*p == ' ' || *p == '\t') ++p;
            if (*p) { badLines++; continue; }
            errno = 0;
            char* endp = nullptr;
            long lv = strtol(valTok, &endp, 10);
            if (endp == valTok || *endp != '\0' || errno == ERANGE) { badLines++; continue; }

            if (strcmp(key, "version") == 0) {
                if (lv < 1) badLines++;
                else loadedVersion = clampLong(lv, 1, 1000000);
            } else if (strcmp(key, "aim_assist") == 0) aimAssist = clampLong(lv, 0, 1);
            else if (strcmp(key, "voice_lang") == 0) voiceLang = clampLong(lv, 0, 2);
            else if (strcmp(key, "bgm") == 0) bgm = clampLong(lv, 1, 10);
            else if (strcmp(key, "sfx") == 0) sfx = clampLong(lv, 1, 10);
            else if (strcmp(key, "eq_low") == 0) eqLow = clampLong(lv, -5, 5);
            else if (strcmp(key, "eq_mid") == 0) eqMid = clampLong(lv, -5, 5);
            else if (strcmp(key, "eq_high") == 0) eqHigh = clampLong(lv, -5, 5);
            else if (strcmp(key, "reduce_shake") == 0) reduceShake = clampLong(lv, 0, 1);
            else if (strcmp(key, "reduce_flash") == 0) reduceFlash = clampLong(lv, 0, 1);
            // 未知键：忽略（向前兼容新版本可能追加的键）
        }
        fclose(f);
        if (loadedVersion == 0) loadedVersion = 1;   // 没有 version 行 → 视为旧 v1
        return true;
    }

    // 原子写：点前缀 tmp + fsync + rename；写失败返回 false（旧 settings.dat 不受影响）。
    bool save() const {
        std::string out;
        char b[64];
        snprintf(b, sizeof(b), "version %d\n", SETTINGS_VERSION); out += b;
        snprintf(b, sizeof(b), "aim_assist %d\n", clampInt(aimAssist, 0, 1)); out += b;
        snprintf(b, sizeof(b), "voice_lang %d\n", clampInt(voiceLang, 0, 2)); out += b;
        snprintf(b, sizeof(b), "bgm %d\n", clampInt(bgm, 1, 10)); out += b;
        snprintf(b, sizeof(b), "sfx %d\n", clampInt(sfx, 1, 10)); out += b;
        snprintf(b, sizeof(b), "eq_low %d\n", clampInt(eqLow, -5, 5)); out += b;
        snprintf(b, sizeof(b), "eq_mid %d\n", clampInt(eqMid, -5, 5)); out += b;
        snprintf(b, sizeof(b), "eq_high %d\n", clampInt(eqHigh, -5, 5)); out += b;
        snprintf(b, sizeof(b), "reduce_shake %d\n", clampInt(reduceShake, 0, 1)); out += b;
        snprintf(b, sizeof(b), "reduce_flash %d\n", clampInt(reduceFlash, 0, 1)); out += b;
        std::vector<unsigned char> bytes(out.begin(), out.end());
        std::string err;
        return SaveSystem::writeBytes(SaveSystem::settingsPath(), bytes, /*keepBackup=*/false, &err);
    }
};
