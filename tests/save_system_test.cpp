// tests/save_system_test.cpp — SaveSystem / GameSettings 负向与完整性测试矩阵（S1/S2 / D）
//
// 独立于窗口/音频/游戏逻辑：只 include save_system.h，不依赖 SDL。
// 通过 HUNTRESS_SAVE_DIR 把存档目录重定向到 /tmp/huntress_save_test_<pid>，跑完自清理，
// 不会碰仓库里的 saves/。
//
// Build (from repo root):
//   clang++ -std=c++11 tests/save_system_test.cpp -o /tmp/save_system_test
// Run:
//   /tmp/save_system_test        # exit code 0 == PASS
//
// 覆盖矩阵：
//   A. 文件布局 / 正常往返 / .bak 轮换 / keepBackup=false / 精确长度
//   B. 读取负向：坏 magic、短文件、0 字节、截断、payload 改 1 字节 CRC 错、
//      新版本 fmtVer=11、旧版本 fmtVer=9/v1、文件尾部多 1 字节
//   C. CRC 合法但 payload 结构错：payload 截短、payload 尾部多 1 字节（精确消费）
//   D. 写入失败：目标是目录 / 父目录不存在 / 只读目录 → false、旧档不变、无 tmp 残留
//   E. .bak 回退：主档损坏 / 主档缺失 / 双坏 / 智能轮换保留好备份 / 清理伴随文件 /
//      listDir 与 FileBrowser 过滤 .tmp/.bak/隐藏文件
//   F. GameSettings：原子写、v2 往返、未知键/缺键/越界/坏行/注释/CRLF/超长行、
//      v1 兼容、写失败不改旧档、保存时 clamp
//
// 注：Game 层的"失败不留下半加载状态"（章节/机体回滚）、AUTO 失败可见、GAME SAVED 反馈、
//     BGM 连续性由 `./shooter --selftest` 的 [persist] / [bgm] 段覆盖（需完整 Game 状态）。

#include "../v2.0.0/multiple code files/save_system.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { ++g_pass; printf("  PASS: %s\n", (msg)); } \
    else { ++g_fail; printf("  FAIL: %s  [%s:%d]\n", (msg), __FILE__, __LINE__); } \
} while (0)

static void section(const char* name) { printf("\n== %s ==\n", name); }

static std::string g_dir;

static std::string p(const std::string& name) { return g_dir + "/" + name; }

static std::vector<unsigned char> bytesOf(const std::string& s) {
    return std::vector<unsigned char>(s.begin(), s.end());
}

static bool writeRaw(const std::string& path, const std::vector<unsigned char>& bytes) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    bool ok = bytes.empty() || fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
    if (fclose(f) != 0) ok = false;
    return ok;
}

static std::vector<unsigned char> readRaw(const std::string& path) {
    std::vector<unsigned char> out;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return out;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz > 0) {
        out.resize((size_t)sz);
        if (fread(out.data(), 1, (size_t)sz, f) != (size_t)sz) out.clear();
    }
    fclose(f);
    return out;
}

static bool existsAny(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

static bool isDirPath(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

// 列出目录内全部条目名（含隐藏文件），排序后返回
static std::vector<std::string> scanDir(const std::string& dir) {
    std::vector<std::string> out;
    DIR* d = opendir(dir.c_str());
    if (!d) return out;
    struct dirent* e;
    while ((e = readdir(d)) != NULL) {
        std::string n = e->d_name;
        if (n == "." || n == "..") continue;
        out.push_back(n);
    }
    closedir(d);
    std::sort(out.begin(), out.end());
    return out;
}

static void patchU32(std::vector<unsigned char>& file, size_t off, uint32_t v) {
    if (off + 4 <= file.size()) memcpy(file.data() + off, &v, 4);
}

// 迷你状态：模拟 Game::serializeAll 的"SaveMeta + 若干字段"布局（用于 pack/unpack/精确消费测试）
struct MiniState {
    SaveMeta meta;
    int score;
    double hp;
    std::vector<int> nums;
    std::string label;
    bool flag;

    MiniState() : score(0), hp(0.0), flag(false) {}

    template <class Ar> void visit(Ar& ar) {
        ar.ioObj(meta);
        ar.ioNum(score);
        ar.ioNum(hp);
        ar.ioVecNum(nums);
        ar.ioStr(label);
        ar.ioBool(flag);
    }

    void fill(int sc, double health, const char* lbl) {
        meta.savedAt = 1700000000u + (uint32_t)sc;
        meta.score = sc;
        meta.chapterIdx = 1;
        meta.setTitle("CH2 TEST");
        meta.playerHP = health;
        meta.flow = 3;
        meta.plane = 1;
        meta.playFrames = 1234;
        score = sc;
        hp = health;
        nums.assign(6, sc);
        nums.push_back(-5);
        label = lbl;
        flag = (sc % 2) == 1;
    }

    static std::vector<unsigned char> payloadOf(MiniState& st) {
        SaveArchive w(true);
        st.visit(w);
        return w.buf;
    }

    // 按 Game::loadFromPath 的规则解析：ar.bad 或未精确消费都算失败
    static bool parseStrict(const std::vector<unsigned char>& payload, MiniState& out,
                            std::string& why) {
        SaveArchive r(false);
        r.buf = payload;
        out.visit(r);
        if (r.bad) { why = "STRUCTURE BAD"; return false; }
        if (r.rp != r.buf.size()) { why = "TRAILING PAYLOAD"; return false; }
        return true;
    }
};

static std::string g_settingsPath;

static std::string settingsFixture(const std::string& text) {
    if (!writeRaw(g_settingsPath, bytesOf(text))) return std::string();
    return text;
}

// ---- 递归清理本测试自己的临时目录 ----
static void cleanupTempDir(const std::string& dir) {
    std::vector<std::string> names = scanDir(dir);
    for (size_t i = 0; i < names.size(); ++i) {
        std::string full = dir + "/" + names[i];
        if (isDirPath(full)) {
            chmod(full.c_str(), 0755);
            std::vector<std::string> sub = scanDir(full);
            for (size_t j = 0; j < sub.size(); ++j) remove((full + "/" + sub[j]).c_str());
            rmdir(full.c_str());
        } else {
            remove(full.c_str());
        }
    }
    rmdir(dir.c_str());
}

int main() {
    char dirBuf[256];
    snprintf(dirBuf, sizeof(dirBuf), "/tmp/huntress_save_test_%d", (int)getpid());
    g_dir = dirBuf;
    setenv("HUNTRESS_SAVE_DIR", g_dir.c_str(), 1);
    cleanupTempDir(g_dir);
    if (!SaveSystem::ensureDir(g_dir)) {
        printf("cannot create temp dir %s\n", g_dir.c_str());
        return 2;
    }
    printf("save_system_test: temp dir = %s\n", g_dir.c_str());

    const std::string sw = "SFSSAVE0";
    MiniState stA, stB;
    stA.fill(42, 2.5, "alpha");
    stB.fill(77, 4.5, "beta");
    std::vector<unsigned char> payA = MiniState::payloadOf(stA);
    std::vector<unsigned char> payB = MiniState::payloadOf(stB);
    std::vector<unsigned char> fileA = SaveSystem::pack(payA);

    // =====================================================================
    section("A. layout / round-trip / backup rotation / exact size");
    // =====================================================================
    CHECK(sizeof(SaveHeader) == 24, "SaveHeader is 24 bytes (8 magic + 4 u32)");
    CHECK(offsetof(SaveHeader, fmtVer) == 8 && offsetof(SaveHeader, gameVer) == 12 &&
          offsetof(SaveHeader, payloadBytes) == 16 && offsetof(SaveHeader, payloadCrc32) == 20,
          "SaveHeader field offsets unchanged (8/12/16/20)");

    {
        SaveHeader h;
        memcpy(&h, fileA.data(), sizeof(h));
        CHECK(memcmp(h.magic, SAVE_MAGIC, 8) == 0, "pack(): magic = SFSSAVE0");
        CHECK(h.fmtVer == SAVE_FORMAT_VERSION && SAVE_FORMAT_VERSION == 10,
              "pack(): fmtVer == SAVE_FORMAT_VERSION == 10 (format not bumped)");
        CHECK(h.gameVer == SAVE_GAME_VERSION, "pack(): gameVer == SAVE_GAME_VERSION");
        CHECK(h.payloadBytes == payA.size() && fileA.size() == sizeof(SaveHeader) + payA.size(),
              "pack(): payloadBytes exact and file = header + payload");
        CHECK(h.payloadCrc32 == saveCrc32(payA.data(), payA.size()), "pack(): CRC32 matches payload");
    }

    const std::string rt = p("roundtrip.sav");
    {
        std::string werr = "unset";
        double ms = -1.0;
        bool wrote = SaveSystem::writeBytes(rt, fileA, true, &werr, &ms);
        CHECK(wrote && werr.empty(), "writeBytes(): first write ok, errOut cleared");
        CHECK(ms >= 0.0, "writeBytes(): reports elapsed ms");
        CHECK(readRaw(rt) == fileA, "file bytes identical to packed bytes");
        CHECK(!existsAny(SaveSystem::tempPath(rt)), "point-prefixed .tmp cleaned after write");
        CHECK(!existsAny(SaveSystem::backupPath(rt)), "no .bak on first write (nothing to rotate)");
        CHECK(SaveSystem::tempPath(rt) == p(".roundtrip.sav.tmp") &&
              SaveSystem::backupPath(rt) == p(".roundtrip.sav.bak"),
              "temp/backup use hidden dot-prefixed sibling names");

        std::vector<unsigned char> fromDisk;
        CHECK(SaveSystem::readBytes(rt, fromDisk) && fromDisk == fileA, "readBytes() round-trips file");
        SaveArchive ar(false);
        std::string err = "unset";
        int kind = -1;
        CHECK(SaveSystem::unpack(fromDisk, ar, err, &kind) && kind == SaveSystem::SE_NONE && err.empty(),
              "unpack(): valid file accepted");
        MiniState loaded;
        loaded.visit(ar);
        CHECK(!ar.bad && ar.rp == ar.buf.size(), "payload fully consumed (rp == buf.size)");
        CHECK(loaded.score == 42 && loaded.hp == 2.5 && loaded.label == "alpha" &&
              loaded.flag == false && loaded.nums.size() == 7 && loaded.nums[0] == 42,
              "round-trip restores all MiniState fields");
        SaveMeta rm; std::string rerr;
        CHECK(SaveSystem::readMeta(rt, rm, rerr) && rm.valid && !rm.fromBackup && !rm.broken &&
              rm.score == 42 && rm.flow == 3 && rm.plane == 1,
              "readMeta(): valid primary summary (no backup flag)");
    }

    // 覆盖写：旧档轮换为隐藏 .bak
    {
        std::vector<unsigned char> fileB = SaveSystem::pack(payB);
        CHECK(SaveSystem::writeBytes(rt, fileB), "writeBytes(): overwrite ok");
        CHECK(readRaw(rt) == fileB, "primary replaced by new bytes");
        CHECK(readRaw(SaveSystem::backupPath(rt)) == fileA, ".bak holds previous good file");
        CHECK(!existsAny(SaveSystem::tempPath(rt)), "no .tmp after overwrite");
        SaveMeta rm; std::string rerr;
        CHECK(SaveSystem::readMeta(rt, rm, rerr) && rm.score == 77 && !rm.fromBackup,
              "readMeta(): primary (77) preferred over .bak (42)");
        // 隐藏伴随文件不进 listDir / FileBrowser
        std::vector<SaveSystem::Entry> ents;
        SaveSystem::listDir(g_dir, ents);
        bool listedBak = false, listedTmp = false, listedRt = false;
        for (size_t i = 0; i < ents.size(); ++i) {
            if (ents[i].name == ".roundtrip.sav.bak") listedBak = true;
            if (ents[i].name == ".roundtrip.sav.tmp") listedTmp = true;
            if (ents[i].name == "roundtrip.sav") listedRt = true;
        }
        CHECK(listedRt && !listedBak && !listedTmp, "listDir(): hides dot .bak/.tmp, lists real .sav");
    }

    // keepBackup=false：不留下 .bak（--mknodes 行为）
    {
        const std::string nb = p("nobak.sav");
        std::vector<unsigned char> fileB = SaveSystem::pack(payB);
        CHECK(SaveSystem::writeBytes(nb, fileA, false), "writeBytes(keepBackup=false): first write ok");
        CHECK(SaveSystem::writeBytes(nb, fileB, false), "writeBytes(keepBackup=false): overwrite ok");
        CHECK(readRaw(nb) == fileB, "keepBackup=false: primary updated");
        CHECK(!existsAny(SaveSystem::backupPath(nb)), "keepBackup=false: no .bak created");
        CHECK(!existsAny(SaveSystem::tempPath(nb)), "keepBackup=false: no .tmp left");
        SaveSystem::removeSidecars(nb);
        remove(nb.c_str());
    }

    // =====================================================================
    section("B. read rejection matrix (header / version / length / CRC)");
    // =====================================================================
    {
        const std::string path = p("good.sav");
        CHECK(writeRaw(path, fileA), "fixture: valid file written by raw helper");
        std::vector<unsigned char> file;
        SaveArchive ar(false);
        std::string err;
        int kind = -1;
        SaveMeta meta;

        // 坏 magic
        {
            std::vector<unsigned char> bad = fileA;
            bad[0] = 'X';
            CHECK(!SaveSystem::unpack(bad, ar, err, &kind) && kind == SaveSystem::SE_BAD_MAGIC &&
                  err == "NOT A SAVE FILE", "bad magic -> NOT A SAVE FILE (SE_BAD_MAGIC)");
            writeRaw(path, bad);
            std::string e;
            CHECK(!SaveSystem::readMeta(path, meta, e) && meta.broken &&
                  meta.brokenCode == SaveSystem::SE_BAD_MAGIC &&
                  meta.brokenText().find("DAMAGED") != std::string::npos,
                  "bad magic -> readMeta broken with DAMAGED reason");
        }
        // 短文件（< header）
        {
            std::vector<unsigned char> tiny(10, 0x41);
            CHECK(!SaveSystem::unpack(tiny, ar, err, &kind) && kind == SaveSystem::SE_TOO_SHORT &&
                  err == "FILE TOO SHORT", "10-byte file -> FILE TOO SHORT (SE_TOO_SHORT)");
            writeRaw(path, tiny);
            std::string e;
            CHECK(!SaveSystem::readMeta(path, meta, e) && meta.broken &&
                  meta.brokenText().find("TOO SHORT") != std::string::npos,
                  "short file -> readMeta reason DAMAGED - TOO SHORT");
        }
        // 0 字节 / 不存在的文件
        {
            writeRaw(path, std::vector<unsigned char>());
            std::vector<unsigned char> out;
            CHECK(!SaveSystem::readBytes(path, out), "0-byte file -> readBytes false");
            std::string e;
            CHECK(!SaveSystem::readMeta(path, meta, e) && meta.broken &&
                  meta.brokenText() == "UNREADABLE", "0-byte file -> readMeta reason UNREADABLE");
            CHECK(!SaveSystem::readMeta(p("does_not_exist.sav"), meta, e) && meta.broken,
                  "missing file -> readMeta false with broken flag");
        }
        // header 后截断（payloadBytes 大于实际）
        {
            std::vector<unsigned char> cut = fileA;
            cut.resize(cut.size() - 5);
            CHECK(!SaveSystem::unpack(cut, ar, err, &kind) && kind == SaveSystem::SE_TRUNCATED &&
                  err == "FILE TRUNCATED", "truncated file -> FILE TRUNCATED (SE_TRUNCATED)");
            writeRaw(path, cut);
            std::string e;
            CHECK(!SaveSystem::readMeta(path, meta, e) &&
                  meta.brokenText().find("TRUNCATED") != std::string::npos,
                  "truncated file -> readMeta reason DAMAGED - TRUNCATED");
        }
        // payload 改 1 字节 → CRC 错
        {
            std::vector<unsigned char> bad = fileA;
            bad[sizeof(SaveHeader) + 3] ^= 0x01;
            CHECK(!SaveSystem::unpack(bad, ar, err, &kind) && kind == SaveSystem::SE_CRC &&
                  err == "CHECKSUM MISMATCH", "1-byte payload flip -> CHECKSUM MISMATCH (SE_CRC)");
            writeRaw(path, bad);
            std::string e;
            CHECK(!SaveSystem::readMeta(path, meta, e) &&
                  meta.brokenText() == "DAMAGED - CHECKSUM",
                  "CRC mismatch -> readMeta reason DAMAGED - CHECKSUM");
        }
        // 新版本 fmtVer = 11
        {
            std::vector<unsigned char> nw = fileA;
            patchU32(nw, offsetof(SaveHeader, fmtVer), SAVE_FORMAT_VERSION + 1);
            CHECK(!SaveSystem::unpack(nw, ar, err, &kind) && kind == SaveSystem::SE_NEW_FORMAT &&
                  err == "NEWER SAVE (v11) - UPDATE GAME",
                  "fmtVer 11 -> NEWER SAVE (v11) - UPDATE GAME (SE_NEW_FORMAT)");
            writeRaw(path, nw);
            std::string e;
            CHECK(!SaveSystem::readMeta(path, meta, e) && meta.broken &&
                  std::string(meta.brokenReason) == "NEWER SAVE (v11) - UPDATE GAME",
                  "fmtVer 11 -> readMeta reason NEWER SAVE (v11) - UPDATE GAME");
        }
        // 旧版本 fmtVer = 9（以及 v1）：拒绝而非迁移
        {
            std::vector<unsigned char> old = fileA;
            patchU32(old, offsetof(SaveHeader, fmtVer), 9);
            CHECK(!SaveSystem::unpack(old, ar, err, &kind) && kind == SaveSystem::SE_OLD_FORMAT &&
                  err == "OLD SAVE (v9) - INCOMPATIBLE",
                  "fmtVer 9 -> OLD SAVE (v9) - INCOMPATIBLE (SE_OLD_FORMAT, no migration)");
            writeRaw(path, old);
            std::string e;
            CHECK(!SaveSystem::readMeta(path, meta, e) && meta.broken &&
                  std::string(meta.brokenReason) == "OLD SAVE (v9) - INCOMPATIBLE",
                  "fmtVer 9 -> readMeta reason OLD SAVE (v9) - INCOMPATIBLE");
            std::vector<unsigned char> v1 = fileA;
            patchU32(v1, offsetof(SaveHeader, fmtVer), 1);
            CHECK(!SaveSystem::unpack(v1, ar, err, &kind) && kind == SaveSystem::SE_OLD_FORMAT &&
                  err.find("OLD SAVE (v1)") != std::string::npos,
                  "fmtVer 1 -> OLD SAVE (v1) rejected");
        }
        // 文件尾部多 1 字节
        {
            std::vector<unsigned char> extra = fileA;
            extra.push_back(0xAA);
            CHECK(!SaveSystem::unpack(extra, ar, err, &kind) && kind == SaveSystem::SE_TRAILING &&
                  err == "TRAILING DATA", "file + 1 trailing byte -> TRAILING DATA (SE_TRAILING)");
            writeRaw(path, extra);
            std::string e;
            CHECK(!SaveSystem::readMeta(path, meta, e) &&
                  meta.brokenText() == "DAMAGED - EXTRA DATA",
                  "file trailing byte -> readMeta reason DAMAGED - EXTRA DATA");
        }
        remove(path.c_str());
    }

    // =====================================================================
    section("C. CRC-valid but structurally wrong payload (exact consumption)");
    // =====================================================================
    {
        // C1) payload 截短一半 + 重新 pack（header/CRC 完全合法）
        std::vector<unsigned char> shortPay(payA.begin(), payA.begin() + payA.size() / 2);
        std::vector<unsigned char> shortFile = SaveSystem::pack(shortPay);
        SaveArchive ar(false);
        std::string err;
        CHECK(SaveSystem::unpack(shortFile, ar, err),
              "CRC-valid truncated payload passes header/CRC (so load must reject later)");
        MiniState out;
        std::string why;
        CHECK(!MiniState::parseStrict(shortPay, out, why) && why == "STRUCTURE BAD",
              "truncated payload -> strict parse rejects (STRUCTURE BAD)");
        // C2) payload 尾部多 1 字节 + 重新 pack（CRC 合法）：parse 成功但未精确消费 → 拒绝
        std::vector<unsigned char> tailPay = payA;
        tailPay.push_back(0xAA);
        std::vector<unsigned char> tailFile = SaveSystem::pack(tailPay);
        CHECK(SaveSystem::unpack(tailFile, ar, err),
              "CRC-valid payload+1 byte passes header/CRC");
        MiniState out2;
        CHECK(!MiniState::parseStrict(tailPay, out2, why) && why == "TRAILING PAYLOAD",
              "payload+1 byte -> strict parse rejects (TRAILING PAYLOAD)");
        // C3) 同一截短 payload 若 meta 仍完整：readMeta 可读摘要（load 阶段才失败）
        std::vector<unsigned char> metaOnly(payA.begin(), payA.begin() + 80);
        std::vector<unsigned char> metaFile = SaveSystem::pack(metaOnly);
        const std::string mp = p("metaonly.sav");
        writeRaw(mp, metaFile);
        SaveMeta rm; std::string rerr;
        CHECK(SaveSystem::readMeta(mp, rm, rerr) && rm.valid && rm.score == 42,
              "meta-only truncated payload: readMeta still shows summary (load later fails safely)");
        CHECK(!MiniState::parseStrict(metaOnly, out, why), "meta-only payload fails strict full parse");
        remove(mp.c_str());
        // C4) 合法 payload 但结构更短的"另一个类型"（只写 1 个 int 后重新 pack）
        SaveArchive w(true);
        int only = 5;
        w.ioNum(only);
        std::vector<unsigned char> tiny = SaveSystem::pack(w.buf);
        CHECK(SaveSystem::unpack(tiny, ar, err), "tiny CRC-valid struct passes unpack");
        CHECK(!MiniState::parseStrict(w.buf, out, why), "tiny payload -> strict parse STRUCTURE BAD");
    }

    // =====================================================================
    section("D. write failures keep old file intact and leave no .tmp");
    // =====================================================================
    {
        // D1) 目标是目录
        const std::string targetDir = p("blocked_target");
        mkdir(targetDir.c_str(), 0755);
        writeRaw(targetDir + "/sentinel.txt", bytesOf("keep"));
        std::string werr;
        double ms = -1.0;
        CHECK(!SaveSystem::writeBytes(targetDir, fileA, true, &werr, &ms),
              "writeBytes(): target is a directory -> false");
        CHECK(werr == "TARGET IS NOT A FILE", "writeBytes(): error TARGET IS NOT A FILE");
        CHECK(ms >= 0.0, "writeBytes(): failure still reports ms");
        CHECK(isDirPath(targetDir) && readRaw(targetDir + "/sentinel.txt") == bytesOf("keep"),
              "target directory and its contents untouched");
        CHECK(!existsAny(SaveSystem::tempPath(targetDir)) && !existsAny(SaveSystem::backupPath(targetDir)),
              "no .tmp/.bak sibling created for directory target");

        // D2) 父目录不存在
        const std::string missingDir = p("no_such_dir");
        werr.clear();
        CHECK(!SaveSystem::writeBytes(missingDir + "/x.sav", fileA, true, &werr),
              "writeBytes(): missing parent dir -> false");
        CHECK(werr == "CANNOT OPEN TEMP FILE", "writeBytes(): error CANNOT OPEN TEMP FILE");
        CHECK(!existsAny(missingDir), "missing parent dir was not created");

        // D3) 只读目录：旧档必须保持不变、无 tmp
        const std::string roDir = p("ro_dir");
        mkdir(roDir.c_str(), 0755);
        const std::string roFile = roDir + "/keep.sav";
        CHECK(SaveSystem::writeBytes(roFile, fileA), "fixture: file written inside ro_dir");
        CHECK(chmod(roDir.c_str(), 0555) == 0, "fixture: ro_dir chmod 0555");
        std::vector<unsigned char> fileB = SaveSystem::pack(payB);
        werr.clear();
        bool roFail = SaveSystem::writeBytes(roFile, fileB, true, &werr);
        CHECK(!roFail, "writeBytes(): read-only directory -> false");
        CHECK(werr == "CANNOT OPEN TEMP FILE", "writeBytes(): read-only dir error CANNOT OPEN TEMP FILE");
        CHECK(readRaw(roFile) == fileA, "read-only dir: old save bytes unchanged");
        CHECK(!existsAny(SaveSystem::tempPath(roFile)) && !existsAny(SaveSystem::backupPath(roFile)),
              "read-only dir: no .tmp / .bak left");
        CHECK(chmod(roDir.c_str(), 0755) == 0, "fixture: ro_dir chmod restored");
        remove(roFile.c_str());
    }

    // =====================================================================
    section("E. .bak fallback / smart rotation / sidecar cleanup / list filters");
    // =====================================================================
    {
        const std::string x = p("fallback.sav");
        std::vector<unsigned char> fileB = SaveSystem::pack(payB);
        CHECK(SaveSystem::writeBytes(x, fileA), "fixture: primary = 42");
        CHECK(SaveSystem::writeBytes(x, fileB), "fixture: primary = 77, .bak = 42");
        CHECK(readRaw(SaveSystem::backupPath(x)) == fileA, ".bak = 42");

        // 主档损坏（CRC 错）→ readMeta 回退 .bak 并带 fromBackup
        std::vector<unsigned char> bad = fileB;
        bad[bad.size() - 3] ^= 0xFF;
        writeRaw(x, bad);
        SaveMeta rm; std::string rerr;
        CHECK(SaveSystem::readMeta(x, rm, rerr) && rm.valid && rm.fromBackup && rm.score == 42,
              "corrupt primary -> readMeta falls back to .bak (score 42, fromBackup)");
        CHECK(SaveMeta().fromBackup == false && SaveMeta().broken == false &&
              SaveMeta().brokenCode == 0,
              "SaveMeta UI-only fields default clean");
        // 主档与 .bak 都坏 → 明确失败，原因来自主档
        std::string bakP = SaveSystem::backupPath(x);
        std::vector<unsigned char> badBak = readRaw(bakP);
        badBak[badBak.size() - 3] ^= 0xFF;
        writeRaw(bakP, badBak);
        CHECK(!SaveSystem::readMeta(x, rm, rerr) && rm.broken &&
              rm.brokenText() == "DAMAGED - CHECKSUM" && SaveSystem::hasSaveOrBackup(x),
              "both primary and .bak corrupt -> readMeta false, primary broken reason reported");
        // 主档缺失、仅剩 .bak（轮换窗口崩溃）：仍能恢复，并报告备份原因
        remove(x.c_str());
        writeRaw(bakP, fileA);
        CHECK(SaveSystem::readMeta(x, rm, rerr) && rm.valid && rm.fromBackup && rm.score == 42,
              "primary missing + good .bak -> readMeta recovers from backup");
        remove(bakP.c_str());
        remove(x.c_str());

        // 智能轮换：主档坏 + 已有好备份时，新写入保留好备份（不把坏主档覆盖成 .bak）
        const std::string y = p("smart.sav");
        CHECK(SaveSystem::writeBytes(y, fileA), "smart: write A (42)");
        CHECK(SaveSystem::writeBytes(y, fileB), "smart: write B (77) -> .bak = A");
        {
            std::vector<unsigned char> corrupt = fileB;
            corrupt[corrupt.size() - 2] ^= 0xAA;
            writeRaw(y, corrupt);                         // 主档坏；.bak 仍是 A
            MiniState stC; stC.fill(99, 3.5, "gamma");
            std::vector<unsigned char> fileC = SaveSystem::pack(MiniState::payloadOf(stC));
            CHECK(SaveSystem::writeBytes(y, fileC), "smart: write C over corrupt primary");
            CHECK(readRaw(y) == fileC, "smart: primary replaced by C");
            CHECK(readRaw(SaveSystem::backupPath(y)) == fileA,
                  "smart: good .bak (A) preserved instead of rotating corrupt primary");
            // 若新主档 C 也坏了，仍能回退到 A
            std::vector<unsigned char> corruptC = fileC;
            corruptC[corruptC.size() - 4] ^= 0x55;
            writeRaw(y, corruptC);
            SaveMeta sm; std::string se;
            CHECK(SaveSystem::readMeta(y, sm, se) && sm.fromBackup && sm.score == 42,
                  "smart: corrupt C still recovers the preserved good backup (A)");
        }
        SaveSystem::removeSidecars(y); remove(y.c_str());

        // removeSidecars：清理隐藏 + 旧版可见伴随文件
        const std::string z = p("sidecar.sav");
        writeRaw(z, fileA);
        writeRaw(SaveSystem::backupPath(z), fileA);
        writeRaw(SaveSystem::tempPath(z), fileA);
        writeRaw(z + ".bak", fileA);
        writeRaw(z + ".tmp", fileA);
        SaveSystem::removeSidecars(z);
        CHECK(!existsAny(SaveSystem::backupPath(z)) && !existsAny(SaveSystem::tempPath(z)) &&
              !existsAny(z + ".bak") && !existsAny(z + ".tmp"),
              "removeSidecars(): removes hidden and legacy visible .bak/.tmp");
        CHECK(existsAny(z), "removeSidecars(): primary save untouched");
        remove(z.c_str());

        // listDir / FileBrowser 过滤：隐藏文件 + 旧版 .tmp/.bak 后缀都不出现
        const std::string fdir = p("filter_dir");
        mkdir(fdir.c_str(), 0755);
        writeRaw(fdir + "/.hidden.sav", fileA);
        writeRaw(fdir + "/legacy.sav.tmp", fileA);
        writeRaw(fdir + "/legacy.sav.bak", fileA);
        writeRaw(fdir + "/plain.txt", bytesOf("x"));
        writeRaw(fdir + "/visible.sav", fileA);
        std::vector<SaveSystem::Entry> ents;
        SaveSystem::listDir(fdir, ents);
        bool vVisible = false, anyHiddenOrTmp = false;
        for (size_t i = 0; i < ents.size(); ++i) {
            if (ents[i].name == "visible.sav") vVisible = true;
            if (ents[i].name[0] == '.' ||
                (ents[i].name.size() > 4 && ents[i].name.compare(ents[i].name.size() - 4, 4, ".tmp") == 0) ||
                (ents[i].name.size() > 4 && ents[i].name.compare(ents[i].name.size() - 4, 4, ".bak") == 0))
                anyHiddenOrTmp = true;
        }
        CHECK(vVisible && !anyHiddenOrTmp, "listDir(): skips hidden files and .tmp/.bak suffixes");
        FileBrowser fb;
        fb.open(fdir, false);
        // 读档模式：只列 ../ + visible.sav（plain.txt 非 .sav 不列；.tmp/.bak 被过滤）
        bool fbLoadOk = (fb.rows.size() == 2 && fb.rows[0].label == "../" &&
                         fb.rows[1].label == "visible.sav");
        fb.open(fdir, true);
        bool fbSaveOk = false;
        for (size_t i = 0; i < fb.rows.size(); ++i)
            if (fb.rows[i].label == "visible.sav") fbSaveOk = true;
        for (size_t i = 0; i < fb.rows.size(); ++i)
            if (fb.rows[i].label.find(".tmp") != std::string::npos ||
                fb.rows[i].label.find(".bak") != std::string::npos) fbSaveOk = false;
        CHECK(fbLoadOk, "FileBrowser(load): only visible .sav rows");
        CHECK(fbSaveOk, "FileBrowser(save-as): no .tmp/.bak rows");
        std::vector<std::string> fnames = scanDir(fdir);
        for (size_t i = 0; i < fnames.size(); ++i) remove((fdir + "/" + fnames[i]).c_str());
        rmdir(fdir.c_str());
    }

    // =====================================================================
    section("F. GameSettings (atomic write / robust parse / v1 compat / new keys)");
    // =====================================================================
    g_settingsPath = SaveSystem::settingsPath();
    {
        // F1) 文件不存在 → 默认值
        remove(g_settingsPath.c_str());
        GameSettings gs;
        gs.aimAssist = 1; gs.bgm = 2; gs.reduceShake = 1;   // 先弄脏，验证 load 重置为默认
        CHECK(!gs.load(), "no settings.dat -> load() returns false");
        CHECK(gs.aimAssist == 0 && gs.voiceLang == 0 && gs.bgm == 7 && gs.sfx == 7 &&
              gs.eqLow == 0 && gs.eqMid == 0 && gs.eqHigh == 0 &&
              gs.reduceShake == 0 && gs.reduceFlash == 0,
              "missing file -> all defaults (incl. reduce_shake/reduce_flash = 0)");

        // F2) v2 往返（含新字段）
        gs.aimAssist = 1; gs.voiceLang = 2; gs.bgm = 3; gs.sfx = 9;
        gs.eqLow = -2; gs.eqMid = 4; gs.eqHigh = 1;
        gs.reduceShake = 1; gs.reduceFlash = 1;
        CHECK(gs.save(), "save(): v2 settings written");
        CHECK(!existsAny(SaveSystem::tempPath(g_settingsPath)),
              "save(): no .tmp left (atomic write via writeBytes)");
        CHECK(!existsAny(SaveSystem::backupPath(g_settingsPath)),
              "save(): settings write does not create .bak");
        std::vector<unsigned char> raw = readRaw(g_settingsPath);
        std::string text(raw.begin(), raw.end());
        CHECK(text.find("version 2\n") == 0, "file starts with 'version 2'");
        CHECK(text.find("reduce_shake 1\n") != std::string::npos &&
              text.find("reduce_flash 1\n") != std::string::npos,
              "file contains reduce_shake / reduce_flash keys");
        GameSettings g2;
        CHECK(g2.load(), "load(): v2 file read");
        CHECK(g2.aimAssist == 1 && g2.voiceLang == 2 && g2.bgm == 3 && g2.sfx == 9 &&
              g2.eqLow == -2 && g2.eqMid == 4 && g2.eqHigh == 1 &&
              g2.reduceShake == 1 && g2.reduceFlash == 1 &&
              g2.loadedVersion == 2 && g2.badLines == 0,
              "v2 round-trip: all 9 values + loadedVersion=2 + badLines=0");

        // F3) 未知键忽略 / 越界 clamp / 缺键默认
        settingsFixture("version 2\n"
                        "unknown_key 42\n"
                        "future_setting -7\n"
                        "aim_assist 9\n"
                        "voice_lang -3\n"
                        "bgm 0\n"
                        "sfx 99\n"
                        "eq_low 42\n"
                        "eq_mid -99\n"
                        "eq_high 5\n"
                        "reduce_shake 5\n"
                        "reduce_flash -2\n");
        GameSettings g3;
        CHECK(g3.load(), "load(): unknown keys + out-of-range values tolerated");
        CHECK(g3.aimAssist == 1 && g3.voiceLang == 0 && g3.bgm == 1 && g3.sfx == 10 &&
              g3.eqLow == 5 && g3.eqMid == -5 && g3.eqHigh == 5 &&
              g3.reduceShake == 1 && g3.reduceFlash == 0,
              "unknown keys ignored; out-of-range clamped to valid ranges");
        CHECK(g3.badLines == 0 && g3.loadedVersion == 2,
              "unknown keys are not counted as malformed lines");
        // 缺键默认：只写一部分 key
        settingsFixture("version 2\nbgm 4\nreduce_shake 1\n");
        GameSettings g4;
        CHECK(g4.load() && g4.bgm == 4 && g4.reduceShake == 1 && g4.reduceFlash == 0 &&
              g4.sfx == 7 && g4.eqLow == 0 && g4.aimAssist == 0 && g4.voiceLang == 0,
              "missing keys fall back to defaults");

        // F4) 坏行忽略、注释、CRLF、行尾多余 token、重复键后者生效
        settingsFixture("# comment line\r\n"
                        "version 2\r\n"
                        "bgm 6\r\n"
                        "garbage line\r\n"
                        "aim_assist\r\n"
                        "sfx abc\r\n"
                        "eq_low 3 extra\r\n"
                        "eq_high 2 # inline comment\r\n"
                        "reduce_flash 1\r\n"
                        "sfx 8\r\n"
                        "reduce_shake\r\n"
                        "\r\n");
        GameSettings g5;
        CHECK(g5.load(), "load(): malformed lines / comments / CRLF tolerated");
        CHECK(g5.bgm == 6 && g5.eqLow == 0 && g5.eqHigh == 2 && g5.reduceFlash == 1 &&
              g5.sfx == 8,
              "good lines still parsed around bad lines; last duplicate wins");
        CHECK(g5.aimAssist == 0 && g5.voiceLang == 0 && g5.reduceShake == 0 &&
              g5.eqMid == 0 && g5.eqHigh == 2,
              "missing/invalid keys keep defaults; malformed 'eq_low 3 extra' ignored; inline comment stripped");
        CHECK(g5.badLines == 5, "badLines counts exactly the 5 malformed lines");
        // 数字越界/非整数/带小数/超长行
        std::string longLine(1500, 'x');
        settingsFixture("version 2\n"
                        "bgm 5.5\n"
                        "sfx 0x10\n"
                        "aim_assist 999999999999999999999999\n" +
                        longLine + "\n"
                        "eq_mid -4\n");
        GameSettings g6;
        CHECK(g6.load(), "load(): decimals/hex/overflow/long line tolerated");
        CHECK(g6.bgm == 7 && g6.sfx == 7 && g6.aimAssist == 0 && g6.eqMid == -4,
              "bad numeric forms (5.5/0x10/overflow) ignored; long line does not break later lines");
        CHECK(g6.badLines >= 4, "badLines counts malformed numeric/long lines");
        // 全垃圾文件 → 全默认
        settingsFixture("not a settings file at all\n@@@\n");
        GameSettings g7;
        CHECK(g7.load() && g7.bgm == 7 && g7.sfx == 7 && g7.aimAssist == 0 &&
              g7.loadedVersion == 1 && g7.badLines >= 2,
              "all-garbage file -> defaults, loadedVersion treated as v1");
        // 无 version 行的旧文件 → 按 v1
        settingsFixture("aim_assist 1\nbgm 9\n");
        GameSettings g8;
        CHECK(g8.load() && g8.loadedVersion == 1 && g8.aimAssist == 1 && g8.bgm == 9 &&
              g8.reduceShake == 0 && g8.reduceFlash == 0,
              "version-less legacy file parsed as v1 with reduce_* defaults 0");

        // F5) v1 兼容（复刻仓库现有 saves/settings.dat 的 v1 文本）→ 读入 + 升级写回 v2
        settingsFixture("version 1\n"
                        "aim_assist 1\n"
                        "voice_lang 0\n"
                        "bgm 6\n"
                        "sfx 5\n"
                        "eq_low 2\n"
                        "eq_mid -1\n"
                        "eq_high 3\n");
        GameSettings g9;
        CHECK(g9.load() && g9.loadedVersion == 1 && g9.aimAssist == 1 && g9.bgm == 6 &&
              g9.sfx == 5 && g9.eqLow == 2 && g9.eqMid == -1 && g9.eqHigh == 3 &&
              g9.reduceShake == 0 && g9.reduceFlash == 0 && g9.badLines == 0,
              "v1 settings file loads (reduce_* default 0, badLines=0)");
        CHECK(g9.save(), "v1 settings upgraded on save");
        std::string upgraded(readRaw(g_settingsPath).begin(), readRaw(g_settingsPath).end());
        GameSettings g10;
        CHECK(g10.load() && g10.loadedVersion == 2 && g10.aimAssist == 1 && g10.bgm == 6 &&
              g10.reduceShake == 0 && g10.reduceFlash == 0,
              "after upgrade: file is v2, values preserved, new keys present as 0");

        // F6) 保存时 clamp（内存脏值不落盘）
        GameSettings g11;
        g11.bgm = 99; g11.sfx = -5; g11.eqLow = 42; g11.eqHigh = -42;
        g11.aimAssist = 7; g11.voiceLang = 9; g11.reduceShake = 5; g11.reduceFlash = -3;
        CHECK(g11.save(), "save(): dirty out-of-range values clamped on write");
        GameSettings g12;
        CHECK(g12.load() && g12.bgm == 10 && g12.sfx == 1 && g12.eqLow == 5 &&
              g12.eqHigh == -5 && g12.aimAssist == 1 && g12.voiceLang == 2 &&
              g12.reduceShake == 1 && g12.reduceFlash == 0,
              "clamped values read back in range");

        // F7) 原子写失败：只读目录 → false、旧 settings.dat 不变、无 .tmp
        settingsFixture("version 2\nbgm 6\nreduce_shake 1\n");
        std::vector<unsigned char> before = readRaw(g_settingsPath);
        CHECK(chmod(g_dir.c_str(), 0555) == 0, "fixture: save dir chmod 0555");
        GameSettings g13;
        g13.bgm = 2;
        bool failSave = g13.save();
        CHECK(!failSave, "save(): read-only dir -> returns false");
        CHECK(readRaw(g_settingsPath) == before, "save() failure leaves previous settings.dat unchanged");
        CHECK(!existsAny(SaveSystem::tempPath(g_settingsPath)), "save() failure leaves no .tmp");
        CHECK(chmod(g_dir.c_str(), 0755) == 0, "fixture: save dir chmod restored");
        GameSettings g14;
        CHECK(g14.load() && g14.bgm == 6 && g14.reduceShake == 1,
              "old settings.dat still loads after failed save");
    }

    // ---- cleanup ----
    chmod(g_dir.c_str(), 0755);
    cleanupTempDir(g_dir);

    printf("\n==================================================\n");
    printf("save_system_test: %d passed, %d failed\n", g_pass, g_fail);
    printf("%s\n", g_fail == 0 ? "PASS" : "FAIL");
    return g_fail == 0 ? 0 : 1;
}
