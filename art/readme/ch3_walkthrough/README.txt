第三章《镜宫》流程文档配图与生成脚本
=====================================

本目录是 docs/第三章镜宫流程_大白话.docx（Word 图文版）的配图和生成脚本。

⚠ FROZEN（2026-12-26，用户要求）：docs/第三章镜宫流程_大白话.docx 已冻结为只读交付物
（chmod 444，sha256 b4754570…ba54ec），以后任何美术 / QA / 文档 / 版本更新都【不要】
自动重建或覆盖它。build_docx.py 已加保护：除非显式设置
HUNTRESS_WALKTHROUGH_DOCX_REBUILD=1 并得到用户明确指示，否则拒绝写入。配图脚本保留，
仅作历史留档；重生成前请先征得用户同意。

文件：
  map_1F.png        一楼（1F）结构总览：15 间房、22 对门（1–22）、关键道具、推荐主线（2200×1660）
  map_2F.png        二楼（2F）结构总览：6 间房、门对 23–27、机关/清场/Boss（2200×1540）
  cover_strip.png   封面三联实机画面：1A 巨镜（红眼）/ 1D 镜骷髅伏击 / 2F 镜之布莱萨（2320×790）
  make_maps.py      生成 map_1F.png / map_2F.png（布局取自 ch3_rooms.h / ch3_map.h）
  make_cover.py     用 v1.3.2 QA 实机图重做 cover_strip.png（1A 巨镜 / 1D / 2F）
  build_docx.py     读取 docs/第三章镜宫流程_大白话.txt + v1.3.2 QA 实机截图，生成 Word 文档

重新生成（在仓库根目录执行）：
  python3 art/readme/ch3_walkthrough/make_maps.py
  python3 art/readme/ch3_walkthrough/make_cover.py
  python3 art/readme/ch3_walkthrough/build_docx.py

2026-12-17 更新（1A/1B 改版，post-v1.3.1 工作树 Ver 1.3.2-dev，存档 v10）：
  - 正文 docs/第三章镜宫流程_大白话.txt 已按新 1A/1B 更新（第 1/2 站、房间速查、门对表、路线、
    卡关提示、1A/1B 数值速查、适用版本「v1.3.1 发布版 + 1A/1B 改版（存档 v10）」）；
    权威设计见 docs/CH3_1A_1B_REDESIGN.md。
  - 配图全部改用 art/readme/v1.3.2_ch3/shots/（235 张实机巡检帧中精选；1A/1B 为新版实机，
    其余房间同 v1.3.1；旧 v1.3.1_ch3/ 保持历史不动）。
  - 1A/1B 改用两张并排图：
      · 图 3 = room_1A_mirror_near.png（空厅巨镜 + Bryssa 倒影 + Shift cue）
      · 图 4 = room_1A_mirror_done.png（辐射裂纹保留 + 自然弯曲的绿色能量电缆点亮北门）
      · 图 5 = room_1B_crystal_one_full.png（左侧水晶20 打满 20 发 → 电缆全绿、水晶8 50%）
      · 图 6 = room_1B_core_split.png（水晶8 觉醒：8 个三棱锥让路 + 旧版虚空/优化锯齿边沿）
  - map_1F.png / map_2F.png 已重绘（make_maps.py 同步更新）：
      · 1A 标注：起点｜中央巨镜 · Shift 点亮北门（旧「3 罐+中罐开关」删除）
      · 1B 标注：双水晶20充能 · 水晶8→北门（旧「3 Popo / 桥面暗砖」删除）
      · 1F 图底注新增一行「新 1A/1B：1A 巨镜按 Shift 触发演出→点亮北门；1B 用 Space 打左右
        水晶20 各 20 发→充盈水晶8→开门（停火 / 换目标会回收能量）。」
      · 门对 1/2 说明改为「1A 巨镜演出完成」「1B 两枚水晶20 各 20 发 → 水晶8 觉醒」
      · 其余房间、门对、推荐主线与 v1.3.1 相同
  - cover_strip.png 已重做（新 1A 红眼图 + 旧 1D/2F 图；make_cover.py 可复现）。
  - Word 文档已重建：51 页、36 张编号图（+ 封面拼图）、8 张编号表、约 25,556 字；
    页眉/封面适用版本 = v1.3.2-dev（1A/1B 改版；存档 v10）；数据依据 v1.3.2-dev 工作树与
    v1.3.2 QA（235 张 / 513 检查 / 0 失败）。

说明：
  - 正文房间截图取自 art/readme/v1.3.2_ch3/shots/（v1.3.2 QA 实机 800×600 帧；1A/1B 32 张为
    新机制真实操作帧，其余房间为同树重拍）。
  - 地图按游戏内 21 房布局绘制：圈内数字 = 门对编号（与正文 4.3 门对总表一致）；
    1F 的 1P 为可选房；2F 唯一入口为 1O 西门（小钥匙门 22）。
  - 地图门线：亮绿 = 能量门（1A 巨镜 / 1B 双水晶）或进 2F 门；其余同图例。
  - 1A/1B 美术：1A 空厅 + 中央巨镜（只裂不碎）；1B 双水晶/墙镜/自然弯曲电缆 + 恢复旧版虚空
    （星点/雾光/碎镜片/抬升边沿/断裂玻璃锯齿；仅优化上下锯齿排布）。
  - 旧版文档（v1.3.1，2026-12-16，51 页 / 34 图）已被本次重建取代；v1.3.1 QA 图仍在
    art/readme/v1.3.1_ch3/ 作为历史基线。

2026-12-26 更新（工作树修订，Ver 1.3.2-dev 不变，存档仍 v10，未发布）：
  - 正文 docs/第三章镜宫流程_大白话.txt：整理日期 → 2026-12-26；适用版本加「2026-12-26 工作树修订」；
    操作段补 OPTIONS（AIM ASSIST / VOICE LANG / REDUCE SHAKE / REDUCE FLASH / SOUND，后两项默认 OFF、
    只减弱画面震动/白闪）；开头补存档备份说明（隐藏 .bak、损坏回退并提示 LOADED FROM BACKUP、
    v9 及更早仍不兼容）；末尾门禁改为双口径（v1.3.1 发布版历史 + v1.3.2-dev 2026-12-26 终验）。
  - Word 文档已重建（build_docx.py：页脚/整理日期 → 2026-12-26、适用版本注「2026-12-26 修订」）；
    结构机检：**37 张嵌入图 = 36 张编号图（1–36）+ 封面拼图**、8 条编号表（共 23 个表）、
    755 段落、0 处 `====` 残留、`（全文完）` 恰 1 次；正文 CJK 17,356 字 + 拉丁词 4,380（python-docx 统计；
    旧 12-17 版为 CJK 17,221 + 拉丁 4,303；净增 3 段 = 门禁双口径 2 段 + 封面存档/无障碍说明 1 段；2026-12-26 末次重建）。
  - 页数：本机无 Word；用 LibreOffice 转 PDF 复核，新版 **61 页**（旧 12-17 版同为 61 页 → 分页无变化），
    封面/页眉/页脚日期、门禁行、存档备份/无障碍说明均正确（封面已含 .bak/LOADED FROM BACKUP 与 REDUCE SHAKE/FLASH 一句；抽查封面 + 第 61 页）。Word 自带「页数/字数」无法在无 Word 环境复测：
    12-17 版 Word 统计为 51 页 / 25,556 字；本版正文 +3 段（+135 CJK +77 拉丁词），Word 页数预计仍为 51、
    字数约 25.7k，**待 Word 实开复核**。
  - 配图与地图未变（仍取 art/readme/v1.3.2_ch3/shots/；QA 222/235 帧与 12-17 完全相同 + 13 张 2F cut_* 帧仅暗角区 ≤1 LSB）。

2026-12-26 v1.3.2 发布（最终，追加说明）
----------------------------------------
  - Ver 1.3.2 已正式发布（GitHub Release v1.3.2；zip 25,317,683 bytes，sha256 ae07a8cb…f4cc2c）。
  - 本目录与 docs/第三章镜宫流程_大白话.docx 自 2026-12-26 01:20:06 起冻结：DOCX chmod 444 /
    8,525,139 bytes / sha256 b4754570715d0477aeca48956cf5e8af611ce55576e1c839c02bbed735ba54ec，
    未重建、未改动。**不要重建**（build_docx.py 默认拒绝；只有用户明确要求且设
    HUNTRESS_WALKTHROUGH_DOCX_REBUILD=1 才可重建）。
  - 冻结 DOCX 的内嵌截图与上文 2026-12-26 更新所述配图/地图，均是「Cold Glass 美术轮之前」的
    2026-12-26 捕捉；流程、文字、数值对 1A/1B 与存档 v10 仍有效，但画面不是最终 v1.3.2 美术。
  - 最终美术 QA（235 帧 / 513 检查 / 0 失败）见 art/readme/v1.3.2_ch3/；新 UI/Ch4 证据见
    art/readme/v1.3.2_ui/；art/readme/v1.3.1_ch3/ 为历史基线。发布说明、最终门禁与性能见
    README.md、docs/CH3_ART_UPGRADE.md §12、docs/CH3_EASTERN_PALACE_REMAKE.md §11.7–11.8。
  - 本目录的图片、map_*.png、cover_strip.png、build_docx.py、make_*.py 均未改动（仅追加本说明）；
    旧路径/文件名保持不变。
