================================================================
  HUNTRESS: ECHOES FROM THE WELL — 开发日志

================================================================

Ver 0.0.1 | 2026-05-06

----------------------------------------------------------------

  Ver 0.0.1 | 项目初始化 + 透视优化
    - 创建 SDL2 窗口（800x600），主游戏循环

    - 星空背景：随机生成星点，原地正弦闪烁

    - 优化子弹飞行轨迹，使其符合空间透视学原理

    - 重构背景场景构造，景深更自然

    - 解决子弹"被远端中心点吸入"的视觉问题

  Ver 0.0.2 | 飞机上下移动 + 左右翻滚倾斜
    - 新增上下移动（W/S），原先仅支持左右（A/D）

    - 左右移动时飞机向移动方向自然翻滚倾斜

  Ver 0.0.3 | 外星飞船透视优化 + 子弹散射调整
    - 外星飞船放大，移动遵循空间透视原理

    - 子弹散射减小，弹道整体路径符合玩家预期

    - 透视消失点上移，与地平线相交区域占画面宽度 80%

    - 地平线以上纯星空，透视线不再上延

    - 外星飞船从星空顶端透视线范围内刷新

    - 外星飞船初始速度减半，60 秒后才逐渐加速

----------------------------------------------------------------

  Ver 0.1.0 | 外星飞船系统 + 基地 + 游戏结束
    - 外星飞船：体积较大、移动较慢、从上向下沿透视线飞行

    - 被击中 5-10 次爆炸，简易爆炸粒子特效（红/白色）

    - 玩家分数 +1，随时间推移飞船数量增加、速度变快

    - 圆拱形基地覆盖画面底部，飞船触碰→玩家失败

    - 失败画面放大最终得分，"退出程序"/"再来一次"选项

  Ver 0.1.1 | 基地血量 + 子弹优化
    - 基地 10 点 HP，HUD 用 10 颗小爱心展示

    - 飞船碰基地扣 1 HP，HP=0→GAME OVER

    - 子弹 85% 射程后失效并变透明，解决滞留子弹秒杀问题

    - 外星飞船刷新后沿透视线直接移动（轨迹简化，更容易命中）

  Ver 0.1.2 | 暂停系统 + 3 秒倒计时
    - ESC 暂停，菜单：RESUME / RESTART / EXIT

    - 恢复游戏时 3 秒倒计时（画面中央巨大白色数字）

    - 倒计时特效：数字"从画面内向外蹦出"的裸眼 3D 感

    - 更大透明版数字从本体扩散+爆炸白色粒子碎片消散

  Ver 0.1.3 | 外星飞船入场无敌 + 顶部突袭
    - 飞船蓝色登场阶段+完成后 3 帧无敌

    - 无敌期间子弹碰撞→子弹消失，飞船不受伤害

    - 新增从屏幕顶端直接突袭入场的刷新方式

    - 外星飞船无敌=蓝色，可受击=红色

----------------------------------------------------------------

  Ver 0.2.0 | 冲击波系统
    - 绿色冲击波沿透视线扩散，快速渐隐

    - 基地释放时绿色特效覆盖圆拱顶部

    - 冲击波升级：每级+1 伤害，子弹+10%数量/速度

    - 外星飞船血量随机 3-5（等级提升范围也提升）

    - 飞船触碰冲击波每帧只判定一次伤害

    - 60 分后外星飞船刷新明显加快

----------------------------------------------------------------

  Ver 0.3.0 | Boss 系统
    - 分数 ≥200 触发 Boss 登场动画

    - Boss 状态机：INTRO → FIGHT → PHASE2 → DEFEAT

    - 场上飞船移速降 20% 无敌，玩家不能射击但可移动

    - 基地冲击波停止，基地无敌

    - 超大型 Boss 从顶部降下，10000 HP，宽血条

    - 登场完毕→画面震动 1 秒→逐个吸收外星飞船

    - Boss 战期间飞船从 Boss 中心向外突袭释放

    - Boss 左右移动（∞形路径），受击高亮+命中爆炸

    - HP<50% 触发 Phase2

  Ver 0.3.1 | Boss 吸收动画
    - 蓝色光束从 Boss 射向飞船→击中→蓝色受击特效

    - 飞船超大半螺旋收缩吸入 Boss

    - 逐个吸收（上一个完成 0.3 秒后再下一个）

    - 吸收形成淡红色血条：等比例压缩本体红条长度

    - 光束未命中→飞出画面→冷却→重新发射

    - BUGFIX: 最后一个飞船吸收被跳过修复

    - BUGFIX: 吸收完成后未进入 Boss 战修复

  Ver 0.3.2 | Boss 治疗红波
    - Phase2 后每 7 秒释放透视椭圆形红色冲击波

    - 碰到一个外星飞船→Boss 回 30 HP（多次调优: 5→10→20→50→30）

    - 红色粒子飞向血条末端，移动时间 1 秒

    - 50% 血量后红波叠加到血条末端（不压缩本体）

    - Boss 登场/Phase2 动画期间 Boss 无敌

    - BUGFIX: "bos"→"BOSS" 名称修正

  Ver 0.3.3 | Boss 血条优化
    - 血条宽度缩减为画面 50%

    - 淡红色超出边框时动态重绘边框

    - 血量减至本体红线时边框停止缩短

----------------------------------------------------------------

  Ver 0.4.0 | 菜单系统 + 测试模式
    - 开始界面：PLAY / TEST / OPTIONS / EXIT

    - 黄色箭头+黄色下划线指示当前选项

    - 测试模式：选择初始分数（30/60/90/120/150/180）

    - 选择后直接进入对应游戏状态

    - 测试模式后续新增：分数 200（直达 Boss）、Boss 二阶段、
      Boss 1HP，默认创建 5 个测试敌人

    - OPTIONS 菜单：AIM ASSIST 开关（绿色 ON/红色 OFF）

    - 暂停菜单增加 OPTIONS 和"BACK TO MAIN MENU"

    - 所有菜单黄色下划线统一、操作提示语居中（y=490）

    - 版本号左下角显示

    - BUGFIX: "confirm" 缺 'f' 修复

    - BUGFIX: 菜单闪烁、Back 无响应修复

    - BUGFIX: 瞄准辅助默认关闭状态修复

    - BUGFIX: 暂停 ESC 行为与 resume 统一（+3 秒倒数）

----------------------------------------------------------------

  Ver 0.5.0 | 瞄准辅助系统
    - 默认位置：子弹飞行距离 40%（有效射程 80%的一半）

    - 外观：正方形（四边中间 60%断开）+ 中央白色瞄准点

    - 有效射程内有敌人→方形缩小、白点吸附到碰撞判定点

    - 多敌人优先吸附最近的（先碰撞的）

    - 吸附过程平滑过渡（不直接消失），延长缩小时间

    - 对 Boss 同样有效

    - BUGFIX: 吸附目标命中率修复

----------------------------------------------------------------

  Ver 0.6.0 | 音频系统
    - SDL 音频回调，44100Hz 浮点采样

    - 射击声：密特罗德风格高频扫频

    - Boss 登场音效：5 层和弦，震慑力强

    - Boss 受击音效：低沉哀鸣

    - 外星飞船受击音效：低频+噪声

    - BGM：8bit 旋律（32 音符）+ 低频贝斯 + ADSR 包络

    - Bass 脉动效果（LFO 调制）

    - Boss 战自动切换 BGM（更快 BPM + 更高音 + 更强 bass）

    - 音量控制：BGM 1-10 / SFX 1-10

    - EQ 三段均衡：低频/中频/高频 各 -5~+5

  Ver 0.6.1 | SOUND 子菜单
    - Options 内新增 SOUND 子菜单入口

    - BGM 音量 / SFX 音量 / EQ 低中高频 独立调节

    - ESC 返回上级菜单

----------------------------------------------------------------

  Ver 0.7.0 | Boss 战败完整序列
    - Boss 爆炸 5 秒：小爆炸(每 6 帧)+大爆炸(每 20 帧)

    - 最终大爆炸→逐个消灭残存飞船(60 帧间隔)

    - 黄色"MISSION COMPLETE"大字弹出

    - 飞机 smoothstep 缓动回中加速

    - 飞机快速直线飞出画面（无翻滚）

    - 烟花系统：彩色粒子底部喷射

    - 烟花 2 秒后淡入结束画面

    - 结束标题："HUNTRESS: ECHOES FROM THE WELL"

    - BUGFIX: Boss 血条见底游戏不结束修复

    - BUGFIX: 结束界面黑屏修复

    - BUGFIX: MISSION COMPLETE 截断(text[16]→[32])

    - BUGFIX: 飞机飞离上下翻转(地平线以上机头朝上)

----------------------------------------------------------------

  Ver 0.8.0 | 飞机翻滚动画重设计
    - 仅移动方向改变时触发 360° 完整翻滚

    - 静止→移动首帧也触发翻滚

    - smoothstep 缓动，20 帧一圈

    - 飞机机头始终对齐透视消失点（heading direction）

    - 机翼随翻滚旋转+倾斜（双层变换：旋转+roll）

  Ver 0.8.1 | 透视椭圆 + 字体 + 界面打磨
    - 治疗红波改为透视圆形（perspEllipse）

    - Phase2 圆形冲击波改为透视圆形

    - 新增 12 个字符：/ - + . b d h j k w z

    - 窗口标题："Huntress: Echoes from the Well"

    - 游戏内标题："HUNTRESS: ECHOES FROM THE WELL"

    - 暂停页面/Option 缺失字母补全

    - 版本号字体放大

----------------------------------------------------------------

  Ver 0.9.0 | 冲击波能量系统重设计
    - 从"命中次数触发"改为"得分累积触发"

    - 1 分 = 1 点能量，满 30 升级冲击波

    - 30 分首次升级：10 秒间隔自动释放

    - 60 分：8 秒；90 分：6 秒；120 分：4 秒

    - 150 分:2 秒；≥180 分:1 秒+能量条常绿永满

    - "Level UP"绿色浮动文字(飞机上方弹出)

    - BUGFIX: 180 分后不再触发 Level UP 特效

  Ver 0.9.1 | macOS App 封装 + 兼容性修复
    - 封装为 macOS .app bundle，内置 SDL2 动态库

    - 代码签名，兼容 macOS 11.0+

    - 支持 Apple Silicon (M1/M4) 原生运行

    - 压缩为 .zip 分发

================================================================
  Ver 1.0.0 | 2026-05-09
  v0.x.x 全部内容的稳定归档
  源代码：space_shooting ver1.0.0.cpp
  封装：Huntress: Echoes from the Well ver1.0.0.app / Huntress: Echoes from the Well ver1.0.0.zip
  最低系统要求：macOS 11.0

================================================================

Ver 1.0.1 | 2026-05-08

----------------------------------------------------------------

  Ver 1.0.1 | CHAPTER 篇章选择系统
    - 开始界面新增 CHAPTER 选项（位于 PLAY 下方第二项）

    - 点击进入 Chapter 1-5 选择界面

    - Chapter 1 可选（包含 v1.0.0 全部游戏内容）

    - Chapter 2-5 灰色锁定预留

  Ver 1.0.2 | 测试模式菜单优化
    - 删除测试模式菜单底部的操作提示语

  Ver 1.0.3 | BUGFIX 批量修复
    - MISSION COMPLETE 文字截断修复（FloatingText.text[16]→[32]）

    - 飞机飞出画面上下翻转修复（地平线以上机头强制朝上）

    - 修复同时应用于 v1.0.0 源码

  Ver 1.0.4 | 外星飞船碰撞判定优化
    - 增大碰撞判定半径：22.0*scale+8.0 → 28.0*scale+12.0

    - 已随透视缩放（远小近大），但整体偏小，尤其在近处

    - 命中范围增大 33-44%，改善近距离射击体验

    - 项目交接 + README 更新：Claude 新会话接手开发；版本体系明确
      （v1.0.0 归档 v0.x.x，v2.0.0 将归档 v1.x.x）；编译命令/项目结构
      指向正确文件名

  Ver 1.0.4-refactored | 2026-05-10  (平行分支 — 完成后转正为开发主线)
    - 创建新源码文件：space_shooting ver2.0.0 refactored.cpp (单文件, 20个类)

    - 可执行文件：shooter_refactored (与原始 shooter 并列)

    - 原始代码/可执行文件完好保留

    - OOP 重构 — 组合优于继承、数据驱动（ChapterConfig）、函数指针替代虚函数

    - 核心类：Renderer / AudioEngine / Player / BulletManager / AlienManager /
      ParticleManager / ShockwaveManager / Boss+BossConfig / ChapterConfig+
      ChapterManager+Background / Font+UIRenderer+MenuStateMachine / Game

    - Boss 吸收状态机去重：Intro 和 Phase2 共享 updateAbsorbStateMachine()
      和 updateAbsorbAnimations()

    - Alien 多态：int alienType tag + 函数指针，不引入虚函数

    - ChapterConfig 数据驱动：5 个章节预配置差异化参数（生成速度/血量/Boss
      属性/背景色/星星数量），Chapter 2-5 预留解锁机制

    - 7-Phase 渐进重构：Phase 1-2 基础提取 → Phase 3 Boss去重 → Phase 4
      章节系统 → Phase 5 UI整合 → Phase 6 Game主控 → Phase 7 调试

    - main() 从 ~800行缩减至 15行

    - 编译修复：static const double→constexpr / AbsorbState 提升 public /
      Background 成员指针化 / soundCursor 同步 / ESC 事件边沿触发

    - 当前状态：22 个 bug 全部修复，编译零错误零警告，运行正常

    - 待验证：全流程功能测试（Play/Boss/Test/菜单/暂停/GameOver）

    - 全量设计审计 (2026-05-10): 对照开发日志 v0.0.1 至 v1.0.4 全部版本，
      逐项比对原始代码与重构代码的游戏设计要素，确认以下全部一致：
      透视系统(3函数) / 星空闪烁 / WASD+翻滚 / 外星缩放 / 菱形外形 /
      圆拱基地 / 爆炸粒子 / 10HP星号 / 子弹85%失效 / 暂停+倒计时碎裂 /
      蓝无敌红受击 / 绿色冲击波渐隐 / Alien HP 3-5 / per-frame唯一命中 /
      Boss 200分触发 / 五阶段状态机(INTRO→FIGHT→PHASE2→DEFEAT) /
      HP 1000 / ∞形移动 / 蓝色光束吸收+螺旋收缩 / 治疗红波420帧30HP /
      血条400px / 5项开始菜单 / 黄色光标 / 9项测试模式 / 瞄准辅助 /
      44100Hz音频+全部SFX / BGM 32+16音符Boss切换 / 音量EQ滑条 /
      Boss 5秒爆炸+链式清场 / MISSION COMPLETE / smoothstep回中 /
      烟花2秒淡入 / 飞机上翻修复 / 方向改变翻滚 / 机头对齐消失点 /
      治疗红波+Phase2冲击波透视圆形 / 12新增字符 / 能量条得分驱动 /
      180分常绿 / Chapter 1-5选择 / 碰撞半径28*scale+12

    - 重构转正确认：OOP 重构版（Ver 1.0.4-refactored）经过 22 个 bug 修复
      及全量设计审计，已与原始版功能完全一致。后续所有开发将基于重构版进行，
      原始代码保留为历史参考

    - BUGFIX: 逐行比对原始代码，共发现并修复 22 个 bug
        Bug 1  星空不更新 (background->update 未调用)
        Bug 2  冲击波缺绿色粒子 (spawn 未生成拱顶特效)
        Bug 3  外星 HP 不随分数增长 (spawn 缺 score 参数)
        Bug 4  gameOver menuSelection 未重置
        Bug 5  resetGame 缺 10 个状态重置
        Bug 6  Boss 冲击波碰撞 lastHitBySW 不写回
        Bug 7  Boss 冲击波碰撞 flashTimer 未设
        Bug 8  alienScale 缺 >1.0 钳制
        Bug 9  PLAY atStartScreen 顺序错误
        Bug 10 Chapter 选择后回开始界面
        Bug 11 Test 模式同 Bug 10
        Bug 12 菜单界面背景绘制错误 — 所有菜单画了透视线而非星星(drawStart/
          Chapter/Test/Option/Sound 五个方法)
        Bug 13 能量条 X 坐标偏移 — 公式从 -10*14-14 改回 (BASE_MAX_HP-1)*14
        Bug 14 LEVEL UP 浮动文字不消失 — floatingTextMgr.update() 从未调用
        Bug 15 Test 模式完全不可用 — resetGame() 清空状态；BOSS 模式 Boss 属
          性设置不完整(y/hp/maxHp/active 缺失)；BOSS 1HP 不应创建测试外星
        Bug 16 冲击波参数 double-divide — BulletManager/ShockwaveManager
          的 updateParams(score/30) 内部又 scoreLevel/30，lv 始终 clamp 到 1
        Bug 17 GameOver 界面空格键触发确认 — 改为仅 SDL_SCANCODE_RETURN
        Bug 18 Boss 一阶段释放治疗红波 — updateAbsorbStateMachine() 被 Intro
          和 Phase2 共用，healWavesEnabled=true 在 Intro 吸收完成后错误触发
        Bug 19 Boss 战败序列断裂 — updateBossDefeat() 在 frame 300 最终爆炸处
          缺少 boss.setActive(false) 和 defeatAlienTimer=0；缺少
          floatingTextMgr.update() 调用
        Bug 20 冲击波击杀后参数不更新 — collideWithAlien() 内 score++ 后未调用
          bulletMgr/shockwaveMgr.updateParams()，参数停滞在旧等级
        Bug 21 结束界面不显示 — missionComplete 被单独 else-if 分支拦截，
          updateBossDefeat() 不再执行，defeatFadeTimer 停止递增，
          遮罩透明度卡在 3/255 不可见
        Bug 22 Boss动画阶段外星飞船未全部变蓝 — alienMgr.update() 在入场
          完成时将 invincibleFrames 从 -1 覆盖为 3，3帧后 decrement 到 0
          变红；修复为 update() 后重新 setAllInvincible()

----------------------------------------------------------------

  Ver 1.1.0 | 2026-05-10  (重构转正 — 首个稳定版本)
    - 重构版（OOP，20个类）正式转为开发主线，原始代码标记为 deprecated

    - 代码文件：space_shooting ver2.0.0 developing.cpp

    - 封装：Huntress: Echoes from the Well ver1.1.0.app / Huntress: Echoes from the Well ver1.1.0.zip

    - macOS 11.0+ (Apple Silicon 原生)

    - 后续所有开发将基于此版本继续

  Ver 1.1.1 | 音频系统优化 — BGM/SFX 音量重新平衡
    - BGM 基频翻倍（旋律 0.025→0.045 / 贝斯 0.018→0.030；
      Boss 旋律 0.035→0.055），17 个 SFX 统一降低 33-40%
      （0.30-0.55→0.18-0.35），主音量从线性除法(x/5, x/7)
      改为平方曲线(x²/70)，每格幅度显著增大，BGM 不再被淹没

  Ver 1.1.2 | Test 模式菜单层级重构
    - Test 模式改为二级菜单：进入后先选 Chapter（1-5）再选测试目标，
      Chapter 1 开放全部 9 项测试（30/60/90/120/150/180/200BOSS/
      BOSS PH.2/BOSS 1HP），Chapter 2-5 灰色锁定预留；ESC 从分数
      选择层返回 Chapter 选择层，再按 ESC 返回开始界面

    - BUGFIX: 边沿检测变量 upWas/downWas/enterWas/escWas 被错误
      放在 else 分支内部，Chapter 选择层从不更新导致光标乱跑并无法
      点击进入 Chapter 1；移到方法作用域层级修复

----------------------------------------------------------------

  Ver 1.2.0 | Chapter 2 侧滚背景系统
    - ChapterConfig 新增 isSideScrolling 字段，Chapter 2 设为 true

    - 新增 SideScrollingBackground 类：三图层视差滚动（远0.25x/中0.55x/近1.0x）

    - 程序化地形生成，随镜头滚动动态生成前方元素、自动清理视野外元素

    - 群山地形：蓝色天空渐变，三层三角形山峰剪影，雪冠，松树点缀

    - 非洲草原地形：橙黄暖色天空，起伏丘陵，猴面包树（粗干+分枝+叶簇）、
      金合欢树

    - 赛博都市地形：深紫暗色天空，三层矩形建筑剪影，霓虹窗户灯光
      （青/洋红/黄/绿/橙），近处高楼霓虹边框+屋顶天线/水塔

    - 地形自动轮转：每约 18 秒切换一种，切换时天空 200px 渐变过渡

    - 数字键 1/2/3 手动锁定地形，0 恢复自动循环，左上角显示地形名称和模式

    - Test 模式开放 Chapter 2（跳过分数选择，直接进入侧滚背景演示）

    - Chapter 2 飞机侧视图绘制（类似战斗机剪影），WASD 移动、空格水平射击

    - 侧滚模式暂停/恢复功能正常

  Ver 1.2.1 | Chapter 2 背景系统迭代优化
    - 画风统一为镂空线条风格（与第一章一致），移除所有大色块填充

    - 天空改为黑色布满闪烁星空（400 颗，12% 十字芒星），三层地形共享星
      空背景，星空以极慢视差（0.06x）独立滚动

    - 飞机恢复第一章三角形+机翼+尾翼形状，中心线改水平（机头朝右），
      无透视效果；侧滚模式暂时移除射击系统

    - 山峰改为独立三角形轮廓：清晰尖峰+凹曲线边坡（t^1.8），边缘分形噪
      声（±2px），内部等高线纹理（2-3 条水平弧形），水墨画风格疏密有致

    - 山峰生成改为簇群式：每簇 1-3 座，22% 概率主峰（高度×1.5），簇间距
      240-380 单位留白；远山淡灰绿（g=110）雾状隐现，中山中绿（g=75），
      近山深绿（g=48）带松树

    - 草原草地改为世界坐标定位的淡黄色细线，以 0.30x 慢速视差滚动；
      灌木用放射状短弧线，猴面包树用粗干轮廓+分枝+横纹纹理

    - 赛博都市重构为"呼吸方块"：浮动于画面底部 20% 区域，非线性 cubic
      sin 缩放（±15%），方块内部 2×2/3×3/4×4 霓虹方格矩阵（五色+
      白晕双线），光源般闪烁

    - 场景过渡重设计（400 单位过渡带）：山脉→草原时山峰逐级缩小变缓
      （密度²），草原从小草(d>0.05)→灌木(d>0.35)→猴面包树(d>0.65)
      梯次出现；城市呼吸方块从 d>0.1 逐渐成长，举一反三

    - 草原地面细草线和城市地面霓虹光晕短线均受密度控制，过渡带边缘自然
      稀疏

    - 修复山脊连续性（sampleRidge 自动 wrap）、草原草地视差滚动、呼吸方
      块底部定位等多项问题

  Ver 1.2.2 | 廊桥背景系统重设计 + OOP 代码优化
    - 删除全部山峰/草原/霓虹方块随机地形代码（~450 行），SideScrolling-
      Background 类完全重写为廊桥背景

    - 星空系统保留：400 颗闪烁星+十字芒星，视差降至 0.015（几乎静止）

    - 金属地面：深灰底色(22,24,30)，5 条纵向接缝轨道以二次方透视间距排列
      （近疏远密），每条接缝为固定 y 位置的短横线，随廊桥同步向左滚动

    - 金属支柱：世界坐标等距排列（间距 330 单位），深灰主体(55,55,65)+
      两侧亮边(蓝灰 80/90/120)+底部三角支撑，每 5 根一根加粗主支柱，顶部
      向消失点 VP(CENTER_X, -60) 略微倾斜（0.85 系数）

    - 玻璃面板：每对支柱之间一面大型玻璃，Minecraft 风格设计——四边淡蓝白
      边框+四个角 L 形高光+内部横纵纹理线+中央微光对角线，无外边框，玻璃
      边缘贴合支柱倾斜角度呈梯形，完整出画后才消失

    - 地面与玻璃墙呈 120° 夹角，地板接缝消失点 VP_FLOOR_X 与支柱消失点
      VP_X 分属不同平面

    - 廊桥以 3.5 px/帧快速左移，支柱约 1.5 秒出现一根

    - OOP 优化：移除空 public:/private: 声明，移除地形系统遗留的三个 stub
      方法（setForcedTerrain/getForcedTerrain/getCurrentTerrain），提取
      pruneDoubleVec 模板消除接缝裁剪重复代码

    - 删除地形切换数字键控制（1/2/3/0）和 HUD 地形名称显示

    - BUGFIX: 修复支柱/玻璃在画面左端提前消失问题（裁剪边界从 -200 扩至
      -500，绘制边界扩至 ±100-120px）

    - BUGFIX: 修复地面接缝"桌面弹球"式上下弹跳问题（改为固定 y 位置的水平
      滚动短横线，不再根据屏幕 x 动态计算 y）

    - BUGFIX: 修复玻璃面板依赖的支柱被提前清理导致玻璃半途消失的问题

  Ver 1.2.3 | 章节解锁系统 + Chapter 2 程序化 BGM
    - 新增章节顺序解锁机制：正常游玩模式下，通关当前章节自动解锁下一章
      （第一章默认解锁，依次解锁至第五章），TEST 模式不受此限制

    - Chapter 2 专属程序化背景音乐系统：在 AudioEngine 中新增独立的 BGM
      模式，通过 volatile bool ch2Bgm 标志在主线程和音频线程间同步状态

    - 进入 Chapter 2（侧滚廊桥）时自动切换 Ch2 BGM，返回菜单/退出时切回
      普通 BGM；Boss 战时自动切回 Boss BGM（ch2Bgm && !bossFight）

    - Ch2 BGM 基于用户提供的 32-bit WAV 音频文件进行 FFT 频谱分析后手工
      转录：126 个旋律音符（16 分音符精度，250ms/音符）+ 64 个 Bass 音符
      （8 分音符精度），形成 32 秒循环

    - 音乐特征：C# 大调，~60 BPM，缓慢空灵的 Pad 质感；和弦进行 C#→A#m
      →F→C#→D#m→F→D→C# 循环；旋律以高音"闪烁"音色（G#4/A#5/C6）交
      替和弦内声部；Bass 以低音和声基础（C#2/A#1/F2/D#2/G#2）跟随和弦

    - 旋律使用 Pad 包络（柔起音 15%、满延留 80%、缓释放 12%），Bass 使
      用温暖延留包络（平滑起音、85%延留、缓释放 10%），模拟氛围持续音

    - 章节选择画面光标优化：W/S 上下移动时自动跳过未解锁的灰色章节，仅在
      已解锁章节之间循环

    - BUGFIX: ch2Bgm 标志加 volatile 关键字解决音频线程读到主线程旧缓存
      值的问题（导致进入 Chapter 2 后仍然播放普通 BGM）

  Ver 1.2.4 | 射击手感优化 + 第二章飞机重设计 + 能量罩系统
    - 外星飞船爆炸音效重设计：从低频轰鸣改为高频短促碎裂感——小爆炸用
      600Hz 噪声(35ms)+1400Hz 正弦"啪"声(16ms)，大爆炸分层叠加
      （500+200Hz 噪声 + 1800→400Hz 扫频 22ms），模拟碾碎芝麻的脆裂声

    - 碰撞箱深度自适应优化：alienScale 从 0.17+0.83*depth 改回 v1.0.0
      的 0.08+0.92*depth，hitRadius=28*scale+10，远处从 ~17px 缩至 ~12px
      （接近 v1.0.0 手感），近处保持 ~38px；瞄准辅助吸附半径与子弹碰撞
      半径完全同步，确保子弹能打中的敌人一定被瞄准辅助锁定

    - 第二章飞机可飞行范围扩大至全屏（仅留 10px 四周边距），右侧限制在
      x≤630（HUD 左侧边缘），避免遮挡分数显示

    - 第二章飞机造型重设计：上翼完整（远侧，透视缩窄至 55%）、下翼带可
      见缺口（内段+分离翼尖）；机身远侧透视缩窄（上腰 6px vs 下腰 10px），
      飞机平面与廊桥地面平行

    - 新增右侧能量罩隐形墙系统（x=642，机头尖端最右位置）：飞机触碰时触发
      持续动画特效——屏障核心白热线（青白辉光，上下衰减）+ 5 层青蓝渐变
      内层辉光向右释放 + 锯齿状闪电分支动态闪烁 + 22 个白色能量火花粒子；
      wallAnimFrame 帧计数器驱动动画持续播放，wallContactY 跟随飞机 y 坐标

    - Boss 名称系统：BossConfig 新增 name 字段，第一章 Boss 更名为
      TELAMONDO，显示在血量条左侧（自适应名称长度）；第二至五章 Boss 配置
      暂用 Ch1 占位，待后续各章专属设计

    - 开始画面版本号同步至 Ver 1.2.4

    - BUGFIX: 子弹命中后未消失问题——碰撞时同时设置 active=false 和
      canDamage=false 双重标记，增加冗余安全网

  Ver 1.2.5 | 第二章弹幕敌人系统 + 瞄准辅助 + 音效优化
    - 新增 DanmakuManager 类（OOP 封装）：弹幕敌人状态机（入场→无敌射击→
      可受击→循环），螺旋弹幕图案（参考尼尔机械纪元），入场蓝色残影特效，
      受击/击败动画（震动+爆炸粒子），紫色弹幕子弹可被玩家子弹击碎

    - Chapter 2 玩家子弹系统：新增 Bullet::sideScroll 标志，侧滚模式子弹
      恒定速度向右飞行（dx=10），不受 Chapter 1 射程衰减限制；轻微散射偏移
      (±0.16) 提升射击手感但不失精准度

    - Chapter 2 瞄准辅助系统：drawAimAssistSide() 水平射线投射+十字准星，
      敌人吸附半径 24px、子弹吸附半径 16px，与碰撞判定完全同步；无射程限制
      （区别于 Chapter 1 的 85% 射程限制）

    - 第二章 HUD：右上角 3 颗心心显示玩家 HP（初始 3），复用第一章基地受击
      减血逻辑；能级条与第一章样式一致；HUD 元素不重叠

    - 弹幕敌人透视绘制：根据摄像机位置进行深度透视变换（远小近大），菱形/
      楔形线框造型，与第一章敌机风格统一

    - 音效系统优化：
      - 新增 sndCrystalCrush()：方波扫频 2200→500Hz(24ms) + 噪音冲击 800Hz
        (18ms) + 高频正弦闪光 3600→1200Hz(10ms)，与 sndShoot/sndHit 的
        电子游戏风格统一（方波 8-bit 感+噪音纹理+水晶玻璃顶端）
      - 新增 sndPlayerHit()：三层沉重受击音效（低频 80Hz+中频 200Hz 方波+
        超低频 40Hz 轰鸣），表现玩家机体受损的重量感

    - 视觉特效：玩家受伤时头顶飘出红色立体 "HP -1" 字样（带阴影深度感），
      浮动上升后渐隐消失

    - 弹幕敌人击败后现存弹幕继续飞行（仍可被玩家击碎），不受敌人消失影响

    - BUGFIX: Chapter 2 子弹不可见（dx 过大导致一帧飞出屏幕）

    - BUGFIX: 弹幕敌人被击败后爆炸特效不触发（defeatTimer 逻辑修复）

    - BUGFIX: 右上角血量显示不正确（Chapter 1/2 HUD 互斥条件修复）

    - BUGFIX: 瞄准辅助吸附到碰撞范围外的目标（吸附半径与碰撞半径同步收紧）

  Ver 1.2.6 | Chapter 2 普敌系统 + 玩家无敌帧 + HUD 优化
    - 新增 Ch2AlienManager：第二章普通外星飞船（Ch2 普敌），OOP 封装
      - 造型：上下两个三角形拼成菱形 + 水平分割线（与第一章敌机画法一致，代码复用）
      - 登场：从任意边界（上下左右）cubic ease-out 突袭入场，目标位置在隐形墙右侧
        空间（x:640-780），入场无敌帧 3 帧 + 蓝色粒子拖尾（与第一章一致）
      - 移动：缓慢左移 0.35 px/帧（= 廊桥背景滚动速度 3.5 的 10%）
      - 射击：无敌结束后立即向玩家位置发射 5 发点射（每发间隔 8 帧），之后每 3 秒
        一轮；水晶子弹速度 1.5、hp=3（与弹幕敌人子弹参数一致）
      - 血量 10，无血条；被击败触发第一章爆炸特效；离开画面左边界后直接消失
      - 子弹继承 Ch2ShooterBase 特性：敌人离场/被击败后子弹继续飞行直至出画

    - 玩家无敌帧系统：PlayerBase 新增 invFrames 字段（所有章节通用）
      - 受伤后 1 秒（60 帧）无敌，期间飞机闪烁（每 4 帧切换可见/不可见）
      - 无敌期间玩家飞机与敌人子弹不发生碰撞

    - HUD 系统重构：提取 HUDBase 类（静态 drawScore/drawHPHearts/drawEnergyBar）
      - SCORE 右对齐到画面右边缘，格式 "SCORE:%-4d"，数字后补空格保持定宽
      - SCORE / HP 心心 / 能量条三者右端对齐（rightEdge = WIN_WIDTH - 10）

    - 优化：Chapter 2 玩家子弹缩短拖尾（12px→6px），飞行速度增加 10%（dx: 10→11）

    - 优化：弹幕敌人前后移动速度降低 42%，登场拖尾改为 5 个小型蓝色粒子点

    - BUGFIX: Ch2 普敌登场后不发射子弹（fireVolleyTimer 状态机修复）

    - BUGFIX: Ch2 普敌离场后子弹停止飞行（离场时标记 defeated 使子弹继续更新）

    - BUGFIX: 第二章右上角 HUD 混乱（SCORE/HP/能量条缺失或重叠）

  Ver 1.2.7 | 代码重构：全量命名规范化 + 继承体系 + 文件编排
    - 全量类命名规范化：Chapter 1 专用类加 Ch1 前缀（12 个），Chapter 2 专用类加
      Ch2 前缀（7 个），两章共享基础设施保持无前缀（14 个）

    - 继承体系设计（消除重复代码）：
      - BulletBase（x,y,dx,dy,active）→ Ch1Bullet（+透视射程衰减字段）
      - EnemyData（active,entering,defeated,hp,maxHp,enterFrame,enterDuration,
        invincibleFrames）→ Ch1Alien / Ch2DanmakuEnemy / Ch2Alien
      - Ch2ShooterBase（bullets,playerHP,gameOver,updateBullets,drawBullets）
        → Ch2DanmakuManager / Ch2AlienManager（子弹碰撞/飞行/绘制逻辑消除 ~80 行重复）
      - PlayerBase（x,y,rollAngle,rollTarget,invFrames）→ Ch1Player
        （+handleInput/getT），invFrames 所有后续章节通用
      - HUDBase（drawScore/drawHPHearts/drawEnergyBar）→ Ch1/Ch2 统一调用

    - 文件结构重编排：共享数据 → Ch1 数据 → Ch2 数据 → 共享基础设施 → Ch1 系统
      → Ch2 系统 → 游戏框架（Game/main），父类在前子类在后

    - 移除 Ch2ShooterBase 中的 drawHUD（HUD 不属于敌人系统，已移至 HUDBase）

    - 禁用弹幕敌人（DanmakuManager）为 Ch2 普敌测试让路，代码保留后续恢复

  Ver 1.2.8 | Chapter 2 测试模式增强 + 多敌人同屏 + 瞄准辅助组件化
    - 测试模式新增按键控制（仅 TEST 模式可用）：
      - 按 1：刷新一个 Ch2 普敌（边沿触发，按一下只刷一个）
      - 按 2：刷新一个弹幕敌人（入场 x 随机范围 400-630，画面中央到隐形墙之间）
      - 画面左上角显示 "press 1/2" 提示文字
      - 能量条暂时冻结（细节后续设计），分数正常累计（普敌 1 分，弹幕 5 分）

    - Ch2AlienManager 向量化重构：单敌人 → std::vector<Ch2Alien>，支持多个普敌同屏

    - Ch2DanmakuManager 向量化重构：单敌人 → std::vector<Ch2DanmakuEnemy>，
      支持多个弹幕敌人同屏，重新启用 update/draw

    - 瞄准辅助组件化（AimAssist）：合并为单一类嵌入 PlayerBase，每个玩家实例自带
      瞄准辅助状态（snapProgress + update + draw），后续章节直接复用

    - PlayerBase 提取：x/y/rollAngle/rollTarget/lastMoveDir/invFrames/aimAssist，
      Ch1Player 继承后添加 handleInput/getT

    - 优化 Ch2 普敌入场：只会从画面四条边刷新（startX/y 均在边缘外），突袭到隐形墙
      右侧空间（targetX: 640-780）；右侧入口修正为 x=810（真正画面外）

    - 优化 Ch2 弹幕敌人入场：增加右下角刷新位置，随机从右上角或右下角入场

    - BUGFIX: 按键 1/2 每帧重复触发 → 添加边沿检测（keyNow && !keyWas）

    - BUGFIX: 弹幕敌人入场阶段 leg 字段未初始化导致绘制异常

  Ver 1.2.9 | 玩家飞机继承体系 + NightElf 三炮战机 + 多枪系统
    - Player 基类虚方法体系：draw / handleInput / getGunCount / getGunOffset，
      每种飞机子类自行实现绘制、操控和枪口布局

    - TrainingPlane（Chapter 1 训练机，原 Ch1Player）：透视三角机身 + 机翼线 +
      尾翼，单炮布局，保留 getT() 透视定位能力

    - NightElf（Chapter 2 暗夜精灵）：30° 锐角机头 + 120° 内凹燕尾（以机翼线
      为对称轴翻转），上半机身扫描线填充，3 炮布局（机头尖端 + 上/下翼尖平行
      线前端），侧滚模式火力三倍

    - Druid（第三章备用设计）：双尾翼 boomerang 造型 + 中心导航线，代码已预留，
      后续章节激活

    - 多枪射击系统：getGunCount() 返回枪数，getGunOffset(idx) 返回每把枪相对
      坐标，射击循环遍历所有枪口，addBulletSideScrollAt 支持任意枪位发射

    - Game 类重构：player 从具体子类改为 Player* 指针，根据章节动态切换
      TrainingPlane/NightElf；drawPlane()/drawPlaneFlat() 移入各子类 draw()

    - Ch2ShooterBase/enemy manager 参数泛化：Ch1Player& → Player&，任意飞机
      均可与第二章敌人系统交互

    - 无敌闪烁逻辑下沉：从 Game::drawPlaneFlat 移入各子类 draw()，每架飞机自
      行处理 invFrames 闪烁遮蔽

  Ver 1.2.10 | 代码质量提升 + 敌人互斥 + 碰撞优化 + Bug 修复
    - 代码重构：MenuKeys 辅助结构消除 4 个屏幕处理器的按键读取样板代码；
      Player::resetState() 消除三架子机 reset() 重复；Ch2ShooterBase::
      computeHPColor() 消除两处 HP 颜色计算重复；消除全部 11 个编译器 warning

    - 敌人互斥系统：弹幕敌人 baseY 垂直分散(200-360)；入场目标间距检测(≥80px，
      最多5次重试)；per-enemy moveSpeed 错开振荡节奏

    - 玩家受击优化：同一帧只扣一滴血（命中后 break），触发无敌闪烁

    - 隐形墙碰撞优化：机头位置检测（Player::getNoseOffset()虚方法），NightElf
      机头不再越过隐形墙

    - Game Over 界面重构：删除 EXIT，新增 BACK TO MAIN MENU，PLAY AGAIN 改为
      重新进入当前章节

    - BUGFIX: 瞄准辅助遗漏弹幕敌人 — drawAimAssistSide() 新增 dmMgr 敌人本体
      和子弹检测

    - BUGFIX: 玩家受伤 HUD 心心不减少 — Ch2ShooterBase 的 playerHP/gameOver
      改为引用，两个 enemy manager 共享同一份状态

    - BUGFIX: 暂停倒计时粒子/数字错位 — spawnDigitShatter 从切换帧改到每数字
      第一帧触发

    - BUGFIX: 弹幕敌人入场后瞬移 — 用 per-enemy moveSpeed(0.005~0.009)替代
      随机 movePhase，入场结束从 0 开始平滑振荡

    - BUGFIX: 倒计时结束暂停菜单闪一帧 — drawPauseMenu 加 paused 条件

    - BUGFIX: 测试模式 Chapter 1 显示飞机2 — 分数选择确认时加 resetGame()调用

  Ver 1.2.11 | 旁白对话系统 + 字体增强 + 星空全屏
    - 旁白系统（NarrationSystem）：章节开场/结尾剧情讲解，文本框暗绿配色
      （夜精灵色系），打字机逐字出现 + Mario easeOutBack 弹出特效，按 ENTER
      逐行推进，结束后自动进入游戏。PLAY/CHAPTER SELECT 触发，测试模式跳过

    - 队友对话子系统：游戏内画面左侧弹出，打字机出现 + 停留 3.3 秒 +
      easeOut 非线性上浮渐隐消失，自动提行（38字符/行），弹出时电报音效
      （sndTeletype: 2400→1800Hz 科幻终端提示音；sndVillainTalk 反派音效保留）

    - 对话绘制层级：置于粒子层之后、敌人/子弹层之前，可被敌人遮挡

    - 对话位置位于 Chapter 1 地平线（HORIZON_Y=200）

    - 字体库扩充：新增 24 个键盘可打符号（逗号、撇号、引号、问号、括号、
      比较符、数学符号等），消除旁白中标点乱码

    - 字体渲染升级：drawChar/drawString 支持浮点缩放（SDL_FRect+
      SDL_RenderFillRectF），新增 mul 参数支持整数倍像素渲染（1x/2x/3x等）

    - 星空全屏优化：菜单/旁白界面星空布满全屏（drawStarsFullscreen），
      游戏场景保持天空区域限定绘制

    - 第一章 30 分时触发队友对话测试（三句 + 一句长句验证自动提行）

  Ver 1.2.12 | 第一章剧情旁白 + 对话系统完善 + 代码质量
    - 第一章开幕旁白剧本：Martha 故事线（Stellar Calendar 24th / Life 基地
      遇袭 / 塔台通讯中断），9 个文本框，支持 \n 换行+自动折行(36字符/行)，
      文本框高度随行数动态增加

    - 中心旁白增加多行渲染：Line 结构改为 vlines 向量，按 \n 拆分后每行
      独立折行，draw() 根据 maxLineLen 和 numLines 计算动态框尺寸

    - 对话系统增加说话人标签（speaker 字段）：Ally / Tower，名字用浅黄绿色
      (180,200,160) 渲染于内容上方，同一说话人连续发言时名字保持不动仅内容切换，
      说完后名字+内容一起上浮消失

    - 对话触发改为分数跨阈值检测（lastScore < 阈值 && score >= 阈值），
      测试模式选高分不会触发之前所有对话；得分 15 新增塔台通讯恢复提示

    - 对话显示停留时间缩短至约 2 秒（200→120 帧）

    - 章节旁白打字机增加电报音效（popCTicks + sndTeletype）

    - 基地燃烧特效：每 4 帧随机位置橙黄火焰粒子，每 30 帧大型爆燃，
      每 6 帧白色烟雾上升，贴合剧情中基地遇袭残骸场景

    - 字体 g 字型优化：碗部扩至 4 行(0x0E/11/11/0E)，降部保持右缘单像素，
      底部 2 像素钩脚(0x06)

    - 代码质量优化：
      - Game 增加 ~Game() 析构函数释放 background/sideBg 堆内存
      - FloatingTextManager::clear() / Ch1AlienManager::pushAlien() 封装
      - Ch1Boss::triggerPhase2() 封装 Phase2 状态切换（替代 10 行 Ref 操作）
      - Ch1ParticleManager → ParticleManager / Ch1BulletManager → BulletManager
        重命名（Ch1/Ch2 共享去掉 Ch1 前缀）

    - BUGFIX: 测试模式任意分数选入皆为 30 分 — resetGame() 清零
      testScoreSelection，修复为先保存 savedSel 再取分

    - BUGFIX: 对话队列重复触发 — startDialogue() 增加 erase 已播放条目逻辑

  Ver 1.2.13 | 暂停页对话历史 + 对话系统完善 + 开场流程优化
    - 暂停页面重新设计：左半菜单左对齐，A/D 切换焦点；右半对话历史日志，
      默认显示最近 3 条（100%-50%-30% 透明度），焦点移动→边界滚动，
      每次打开自动刷新至最新，自动折行（30字符/行）

    - 对话系统完善：说话人更新为 Ally / Bryssa / Tower，
      新增 8 个分数触发点（0/3/15/20/30/40/50/61），13 条对话内容

    - 对话历史记录：每条对话上浮消失后写入 history，pauseHistoryFocused 切换

    - 开场流程优化：旁白结束后立即弹出 0 分对话，敌人等对话结束后才刷新
      （enemiesEnabled 门控）；ESC 跳过全部开幕旁白直接进入游戏

    - ENTER 不再跳过游戏内对话（仅旁白可用 ENTER 推进）

    - SPACE 键仅用于射击，所有确认/跳过操作改为纯 ENTER

    - 所有菜单光标/焦点改为边界钳制（不再回绕）

    - 测试模式新增 0 分选项

    - 字体优化：双引号收紧(0x0A)、小写 g 多轮调整定型
      (0x00/0E/11/0F/01/11/1F)

    - BUGFIX: 历史对话 DLine::historyRecorded 未初始化导致记录丢失

    - BUGFIX: 历史对话符号错误（idx 上下索引反号）

    - BUGFIX: 2条对话时无法显示两条 — maxScroll 调整

  Ver 1.2.14 | OOP 重构 + Bug 修复
    - OOP 重构：NarrationSystem 拆分为 3 个独立类
      （NarrationSystem 中心旁白 / DialogueSystem 游戏对话 / DialogueHistory 历史记录），
      DialogueSystem 组合 DialogueHistory，职责清晰

    - 对话触发标志优化：8 个 dTrigXX 布尔值替换为 triggeredScores[64] 数组，
      新增对话只需添加对应分数索引

    - 提取共享绘制函数 drawTextLine()，消除中心旁白/对话/历史三处重复绘制代码

    - 暂停页历史滚动逻辑封装至 DialogueHistory::moveUp()/moveDown()/resetView()

    - BUGFIX: Boss 蓝色追踪弹变成白色横弹 — addBossBeam() 未初始化 sideScroll=false

  Ver 1.2.15 | 对话系统扩充 + 第一章章节守卫 + 测试模式历史预填充
    - 对话系统大幅扩充：
      - 说话人名称更新：Ally (ai copilot) / Tower (ai) / Bryssa from Tower
      - 新增 13 个分数触发点（55/70/80/90/105/120/160/180/195/210），
        覆盖从系统自检到 Telamondo 主力舰逼近的完整叙事弧线
      - Score 3 对话拆为两句，speaker 由 Bryssa 改为 Ally
      - Score 20/61 第二句 speaker 由 Tower 改为 Bryssa from Tower
      - Score 50 移除 Ally 第二句；Score 61 第二句加 "Watch out!"
      - Boss 半血进入二阶段时触发新对话：
        "Telamondo can absorb energy!" 三句
      - 开幕旁白 Flight code B295 → 21395

    - 第一章章节守卫：所有 Ch1 对话触发包裹在 chapterNumber==1 检查中，
      第二章 score 从 0 重新计数不会触发第一章对话；
      enemiesEnabled 在非第一章直接启用

    - 测试模式历史预填充：从任意分数进入测试，低于该分数的所有对话
      直接写入暂停页历史日志，方便回顾完整对话链；
      PH() 宏精简重复代码

    - Boss Phase2 对话触发统一：新增 bossPhase2DialogueTriggered 标志，
      非分数触发归入统一对话区块，所有对话代码集中管理

    - triggeredScores 数组扩容：64 → 256，支持 200+ 分数对话

    - 字体 g 字型重新设计：(0x00/0F/11/0F/01/19/0F) 顶部留空、碗部饱满、降部左勾

  Ver 1.2.16 | 角色对话音效 + Boss 震爆音量修复
    - 角色专用对话音效：
      - Ally (ai copilot): 高频正弦 blip（3200→2200Hz），AI 助理感
      - Tower (ai): 中低频 noise sweep（800→400Hz），塔台无线电感
      - Bryssa from Tower: 中高频方波 sweep（1500→600Hz），人类通讯官
      - 系统消息 (空 speaker): 纯正弦 ping（1000Hz），系统提示
      - 开幕旁白保持原 sndTeletype() 音效不受影响
      - DialogueSystem 新增 currentSpeaker() 方法，按角色名自动匹配音效

    - 对话历史即时写入：pop-in 动画结束后立即写入 history，
      不再等到整条对话上浮消失才记录

    - BUGFIX: Bryssa 对话匹配到 Tower 音效 — "Bryssa from Tower" 包含 "Tower"
      导致 Bryssa 优先匹配错误，调整 if-else 顺序修复

    - BUGFIX: Boss 二阶段震动/爆炸音效过大、不受音量控制 —
      sndShake 音量 0.22→0.12、时长 100→80ms、触发间隔放宽；
      sndExplosionBig 三层音量分别降低（0.19/0.14/0.10 → 0.12/0.09/0.07）

  Ver 1.2.17 | 结束页面重设计 + 透视速度 + 第二章开幕旁白 + BGM优化
    - 结束页面（Mission Complete）重设计：
      - MISSION COMPLETE 用旁白风格墨绿文本框展示
      - 两个菜单选项居中显示：NEXT CHAPTER / BACK TO MAIN MENU
      - 光标改为黄色下划线；NEXT CHAPTER 直接进入下一章开幕旁白

    - 第一章透视移动优化：
      - 移动速度随高度缩放（speedFactor = perspWidth(y)/perspWidth(400)）
      - 靠近地平线速度慢（~0.7x），靠近下端速度快（~1.3x），中间保持默认

    - 暂停页面优化：右半区域新增 "HISTORY DIALOGUE" 白色标题，与 PAUSED 同高

    - 开始页面和暂停页面取消 BGM；预留 setStartBgm() 接口

    - 第二章开幕旁白完整重写（12页），文学性氛围感大幅提升

    - 对话单行最大长度 38→20 字符，紧凑显示

    - 开幕旁白细节修正：Flight code B295→21395，Huntress 措辞优化

    - 字体库补充小写 q（p 的镜像对称），所有 ASCII 可打印字符完整

    - BUGFIX: 第一章子弹横飞 — 透视移动中 x 重赋值与 getT() 不一致，
      简化为独立 x/y 移动+速度缩放，移除透视线保持逻辑

    - BUGFIX: 第二章背景玻璃在画面内刷新 — genAhead 预生成边距 300→600，
      星点 wrap 边距 200→400

  Ver 1.2.18 | 球体Boss战 + 夜精灵能量条 + 对话修复
    - 新增 Ch2SphereBoss 球体Boss类：蓝色六角密铺菱形球体，7 状态机
      （入场→激活→战斗→碎裂→震动→突袭飞散→结束），固定种子乱序碎裂，
      菱形碎片物理（重力/落地/透视散落），碰撞检测（圆形判定）

    - 球体入场动画：右侧滚动入场，背景随距离减速至静止

    - 激活动画：菱形从下到上蓝→橙随机窗口逐个激活，~160 帧完成

    - 受击碎片弹出：每发子弹命中弹出 1 个菱形，HP=500，HP=0 进入碎裂流程

    - 碎裂→震动→突袭全流程：全菱形碎裂弹出后连锁震动传播(fade-in振幅→飞出)，
      碎片向随机方向飞散消失

    - 测试模式 Chapter 2 直接进入球体 Boss 入场流程（替代手动刷怪）

    - 新增 NightElfEnergy 白色能量条系统：50 次命中蓄满，0.5s 无命中衰减，
      蓄满触发 15 秒 triple-fire 三炮模式，最后 3 秒加速倒计时提示音

    - 新增 sndTripleOn(crisp metallic ping) / sndTripleCountdown(short beep)

    - 白色能量条 HUD 绘制在绿色能量条下方，triple 脉冲/充能/衰减三色态

    - NightElf 枪数降至 1（triple-fire 激活时覆盖为 3 炮）

    - 能量命中追踪链：manager 更新+球体碰撞→统一汇总→energy.update→命中清零

    - 对话触发防级联：每个触发点同步设置 lastScore=score，帧级仅在无对话时更新

    - 对话内容精简：移除 Score 40/90/210 部分台词，Score 70 措辞修正

    - BGM 静音范围扩大：章节选择/测试选择/设置/音效菜单/任务完成全部静音

    - BUGFIX: 对话级联触发 — lastScore 在各触发点同步更新+帧级加对话活跃守卫

    - BUGFIX: 历史焦点需按两次上键 — focusSlot 在 resetView/moveUp/moveDown
      中钳制至 maxSlot

    - BUGFIX: NEXT CHAPTER 回到开始画面 — resetGame()后设置 atStartScreen=false

    - BUGFIX: 部分菜单未静音 — BGM off 条件覆盖全部非游戏界面

  Ver 1.2.19 | 自动出敌系统 + Ch2训练机 + 测试双入口
    - 新增自动出敌系统（autoSpawnPhase 状态机，从球体Boss DONE后触发）：
      - Wave 1: 3只普敌，全部消灭+score≥3→Wave 2
      - Wave 2: 5只普敌，全部消灭+score≥8→Wave 3
      - Wave 3: 初始5只+4轮增援（每消灭3只补3只）+飞出即补→弹幕敌人

    - 全部波次统一逃逸检测（帧间delta公式）：敌人飞出画面立刻补充，
      aliveLast/aliveKills last快照+queued计入防重复检测

    - 统一spawn pump：queue-driven，不限phase，逃逸替补和增援均在0.2s间隔生成

    - 波次过渡使用分数门槛（真实击杀），飞出≠击杀不推进波次

    - 新增 Ch2Trainer 横版训练机（与Ch1 TrainingPlane同一飞机侧视角度，1:1尺寸），
      Ch2当前使用trainer单发基础射击，NightElf类和NightElfEnergy系统搁置保留

    - 第二章测试模式双入口：SPHERE BOSS FULL（完整Boss入场+动画+战斗）/
      COMBAT ONLY（跳过Boss直接进入自动出敌波次）

    - 删除 press 1/2 手动刷怪代码和key1Was/key2Was边沿检测变量

    - 新增 Ch2AlienManager::countLiving() 统计存活普敌数

    - BUGFIX: autoSpawnPhase=2/4逃逸替补入队后spawn pump未执行 —
      将spawn pump从phase-gated改为queue-driven（if autoSpawnQueued>0）

    - BUGFIX: Wave 3逃逸检测无限刷新 — expectedAlive公式累积重复计算，
      改为帧间delta（aliveLost-killsGained）

  Ver 1.2.20 | 脉冲技能系统 + 技能球获取流程
    - 新增 Ch2PulseSystem 脉冲技能系统：
      - 绿色能量条与白色能量条等长（10*14px），30格容量，命中敌人+1格
      - 能量满后HUD呼吸动画（亮绿↔暗绿），按一次Shift即释放全屏白色冲击波
      - 冲击波双层同心圆扩散（8px/帧），碰撞清屏弹幕+对敌人1伤害
      - 碰撞ID机制（Ch1Shockwave同款）：每波唯一ID，lastHitByPulse防重复伤害

    - 新增 Ch2SkillOrb 技能球获取流程：
      - 击败第一个弹幕敌人→动画结束后原地生成漂浮技能球
      - 技能球缓慢漂浮（边界反弹），包裹18边形白色保护罩（18次命中击碎）
      - 子弹命中护罩有碎裂粒子特效+音效，一次性全部碎开向外飞散渐隐
      - 护罩碎后显现金黄色发光核心（多层羽化边缘），按住Shift靠近吸收
      - 吸收持续5秒，期间粒子从核心飞向玩家，松开Shift能量快速流失归零
      - 吸收完成解锁脉冲技能，同时刷10只普敌供玩家体验

    - 吸收期间绿色能量条同步增长（每10帧+1格，300帧刚好满30）

    - 测试模式新增第三入口 PULSE ORB TEST（分数25+弹幕敌人，直接测试技能球流程）

    - 隐形能量墙限制条件优化：仅在战斗阶段（autoSpawnPhase>0）生效

    - 清理死代码：charge蓄力机制残留（charging/chargeTimer/shakePhase）、
      key1Was/key2Was手动刷怪变量残留

    - BUGFIX: 能量满后按Shift无反应 — release()残留charge守卫条件导致脉冲从不释放

    - BUGFIX: 吸收时能量条不增长 — getFill()的unlocked门控在吸收期间锁0%

    - BUGFIX: 吸收时能量条不增长重新修复 — getFill()彻底移除unlocked门控

  Ver 1.2.21 | 代码架构重构：单文件→28个多文件模块化
    - 全量代码重构：从6633行单文件拆分为28个头文件+1个main.cpp的结构化项目

    - 文件结构映射：
      - types.h — 全部18个struct（Star/FloatingText/BossConfig/ChapterConfig/FontChar/ActiveSound/
        MenuItem/Ch1Particle/BulletBase/Ch1Bullet/EnemyData/Ch1Alien/Ch1Shockwave/Ch1HealWave/
        Ch2EnemyBullet/Ch2PulseWave/Ch2DanmakuEnemy/Ch2Alien/ShieldDebris）
      - constants.h — WIN_WIDTH/WIN_HEIGHT/CENTER_X/HORIZON_Y/perspLeft/perspRight/perspWidth
      - font.h / renderer.h / audio.h — Font+Renderer+AudioEngine（共享基础设施）
      - floating_text.h — FloatingTextManager
      - dialogue.h — DialogueHistory + DialogueSystem + drawTextLine
      - narration.h — NarrationSystem
      - particles.h — ParticleManager（spawnExplosion/spawnWhiteParticle/spawnGreenParticle等）
      - aim_assist.h — AimAssist组件
      - player.h — Player基类 + TrainingPlane/Ch2Trainer/NightElf[DORMANT]/Druid[DORMANT]
      - bullets.h — BulletManager（addBullet/addBulletSideScrollAt/update/draw）
      - chapter_manager.h — ChapterManager（章节配置/解锁/切换）
      - ui.h — UIRenderer + MenuStateMachine + MenuKeys
      - game.h — Game类（2144行，含全部状态机+全部方法）
      - main.cpp — #include所有头文件 + main()
      - ch1/ — Ch1ShockwaveManager / Ch1AlienManager / Ch1Boss / Ch1Background（4个文件）
      - ch2/ — Ch2Background / Ch2ShooterBase / Ch2DanmakuManager / Ch2AlienManager /
        Ch2SphereBoss / Ch2PulseSystem+Ch2PulseWave / Ch2SkillOrb / HUDBase（8个文件）

    - 全部实现内联在头文件中（#pragma once，单翻译单元编译）

    - 新编译命令：cd "v2.0.0/multiple code files" && make

    - 休眠资产[DORMANT]标注规范：NightElf（门禁序列激活后）/
      NightElfEnergy（NightElf联动）/Druid（Chapter 3）/
      setStartBgm() — 均为完整保留的未激活代码

    - 旧单文件存档为 v2.0.0/space_shooting ver1.2.20 single-file archive.cpp

    - 零行逻辑修改，纯剪切粘贴重构

  Ver 1.2.22 | 第二章完整流程整合：门禁序列 + NightElf升级 + 章节Boss + 结局
    - 新增 Ch2GateScene 门禁场景（新文件 ch2/ch2_gate.h，316行）：
      - 画面右侧巨大真空门（双面板+上下监视扫描头+指示灯），镂空线稿风格
      - Ally 脉冲解锁序列：以飞机为圆心的5层同心圆脉冲组，每2秒一组共5组，
        每组消耗绿色能量条 1/5（满格30→0），最外圈圆最亮形成渐变
      - 门指示灯亮起→窄扇形红色扫描光束锁定教练机→Moonwell AI 三段对话
      - 大门双面板缓缓分开，玩家驾驶飞机向右飞入门内（白色淡入转场）
      - ESC 一键跳过整段门禁演出（直接开门）；门禁阶段禁用射击

    - 新增 Ch2LabScene 中央研究室场景（新文件 ch2/ch2_lab.h，103行）：
      - 圆形研究室（圆墙+径向肋条+旋转雷达光扫+顶光锥），廊桥背景停止滚动
      - 暗夜精灵号停放在基座上（底座呼吸光环+光柱），"CENTRAL LAB"白色大字

    - 新增 Ch2WardenBoss 章节Boss（新文件 ch2/ch2_boss.h，350行）：
      - 名称 "MOONWELL WARDEN"，350 HP，175 HP 半血狂暴（ENRAGED）
      - 造型：大菱形核心+8枚环绕碎片+4片旋转刀刃，镂空线稿风格
      - 三种弹幕模式循环：放射弹幕/瞄准三连发/螺旋弹幕，狂暴后加速加密
      - 周期性召唤2只普敌增援；水晶子弹可被玩家子弹击碎；Boss战自动切Boss BGM
      - 击败流程：DYING 链式爆炸→清场→结局旁白→MISSION COMPLETE

    - 第二章流程状态机（Ch2Flow 七段）：
      门禁GATE→廊桥CORRIDOR→球体SPHERE→追逐CHASE→研究室LAB→Boss BOSS→结局ENDED
      - 廊桥飞行对话结束后，球体Boss在任意滚动距离前方1200单位处生成
        （新增 startEnteringAt，修正世界坐标与滚动距离的耦合）
      - 脉冲解锁+波次清场后自动进入中央研究室
      - 触碰暗夜精灵号→粒子汇聚升级动画→飞机切换为 NightElf
      - NightElf 激活：白色能量条（绿条下方），命中50次充能→15秒三炮模式
        （triple-fire），最后3秒倒计时提示音，"TRIPLE FIRE!"浮动文字
      - 升级后 Warden 拦截去路→击败→清场→结局旁白（4页）→MISSION COMPLETE
      - NEXT CHAPTER 解锁第三章并直接进入其开幕旁白

    - 第二章剧情对话全部接入（12组触发点，含新说话人 Martha / Moonwell (ai)）：
      门前 Bryssa/Martha/Ally 对话→Moonwell AI 扫描对话→廊桥对话→球体遭遇/
      激活→追逐提示→技能球提示→脉冲解锁提示→研究室发现→升级讲解→Boss警报→狂暴警告

    - 新增角色语音音效：sndMarthaTalk / sndMoonwellTalk

    - 测试模式第二章扩展为6入口：SPHERE BOSS FULL / COMBAT ONLY / PULSE ORB TEST /
      GATE SEQUENCE / NIGHTELF LAB / WARDEN BOSS

    - HUD 扩展：白色能量条三色态（充能白/衰减灰/三发脉冲青）+ 通用Boss血条
      （球体Boss血条"???"显示于球体上方，按剧本补全）

    - 瞄准辅助吸附章节Boss；脉冲释放移至公共区（Boss战/研究室同样可用）；
      Boss/球体命中计能量（白色能量条与绿色能量条联动）

    - 无头集成测试验证全流程（门禁→结局 全阶段自动机 + Ch1 回归冒烟，
      GATE/SPHERE/CHASE/LAB/BOSS/ENDED 各阶段状态断言全部通过）

    - BUGFIX: 门禁阶段飞机被活动范围钳制无法进门 — 开门后放宽活动范围至门内

    - BUGFIX: Boss死亡后流程卡死 — 结局旁白触发时同步切换 C2_ENDED

    - BUGFIX: 研究室升级后飞机被吸回基座 — 停泊位置赋值限定在触碰前

    - BUGFIX: 场景转场白屏卡死 — 淡出计时器移入公共区统一推进

  Ver 1.2.22 (补充) | 第一/二章旁白对话双语语音配音 (VOICE OVER,版本号不变)
    - AudioEngine 新增语音播放通道:playVoice()/stopVoice()/voicePlaying()
      - 支持 8/16-bit int 与 32-bit float WAV(任意采样率/声道),
        加载时归一化为 mono 44.1kHz float,线性重采样
      - 与 SFX 通道独立混音(固定增益 0.9),语音不受 BGM 静音影响;
        播放/停止均在 SDL_LockAudioDevice 保护下操作(回调线程安全)
      - 新增 voiceCrc32()(标准 CRC-32/IEEE,与 Python zlib.crc32 逐字节一致)

    - 语音挂钩:旁白页切换/对话行切换时自动播放配音
      - 文本 → 文件映射走 voice/voice_manifest.txt(<lang> <crc32> <相对路径>,
        启动时加载),文本改动自动映射新文件,缺失文件静默跳过
      - 旁白打字机字母弹出音效(sndTeletype)始终保留,与配音同时播放
      - 对话行有真实语音时自动屏蔽合成"电报音"音效(无声文件则保留原音效)
      - ESC 跳过旁白 / 暂停 / 旁白结束 时自动停止语音

    - 设置新增 VOICE LANG 开关(OPTIONS 菜单第 2 项),三态循环:
      0=中文(ZH,默认)/ 1=English(EN)/ 2=OFF(关闭配音,仅保留字母弹出音效)

    - 音频文件按章节+角色分文件夹命名:
      voice/<zh|en>/ch<N>/nar_XX.wav(旁白页)+ dlg_<角色>_XX.wav(对话句),
      角色缩写 narrator/martha/bryssa/ally/tower/moonwell/system

    - 语音资源管线 tools/voice_pipeline.py:
      - collect:从 game.h 自动提取全部旁白页+对话行并按章节归属(第一章对话
        位于 updateGameplay,第二章位于 updateCh2Gate~updateBossDefeat 区间),
        C 转义还原原文,内置 104 条中英对照表(100% 覆盖)→ voice_script.json
      - generate:按"角色→音色"映射合成双语 WAV(edge-tts 在线 / piper 离线 /
        gpt-sovits API 三种后端),--chapters 按章节过滤,6 线程并行+失败重试,
        纯标点句("……")自动跳过(无声停顿),结尾自动生成 voice_manifest.txt

    - 已生成第一+二章全部语音(182 个文件,34MB,22050Hz 16bit mono):
      第一章 11 页旁白+34 句对话;第二章 15 页开幕旁白+4 页结局旁白+32 句剧情对话;
      角色音色映射:旁白 zh-Yunyang/en-Christopher;Martha zh-Xiaoxiao/en-Jenny;
      Ally zh-Yunxi/en-Guy;Tower zh-Yunjian/en-Brian;Bryssa zh-Xiaoyi/en-Sonia;
      Moonwell zh-Yunjian(慢速)/en-Andrew;系统 zh-Yunxi/en-Aria

    - 无头测试验证:manifest 加载/zh·en·OFF 三态/第一章第二章语音命中/
      标点静默/选项三态循环,全部通过

    - BUGFIX: 语音通道推入无锁保护 — 与音频回调存在数据竞争,补
      SDL_LockAudioDevice 包裹

  Ver 1.2.23 | 测试模式退役：全量存档 / 读档回到存档瞬间同一帧 / 自由读档与另存为
    - 存档系统上线，TEST 测试模式改为隐藏入口（--test），主菜单原位置换成 LOAD GAME

    - 新增存档系统（新文件 save_system.h）：
      - 文件格式：magic "SFSSAVE0" + 格式版本 + 游戏版本 + payload 长度 + CRC32 + payload
      - 写入采用 临时文件 + rename，中途失败不会留下半个存档
      - payload 最前端是 SaveMeta 摘要（章节/章节名/分数/血量/流程段落/游戏版本/时间戳），
        读档列表只解析摘要，不反序列化整份状态

    - 全量状态快照（Game::serializeAll()，字段顺序即存档字节顺序）：
      - 玩家三架子机（教练机/Ch2Trainer/暗夜精灵号，含无敌帧、滚转角、瞄准辅助进度）、
        飞行中的玩家子弹（透视弹道与侧滚弹道）、基地血量、分数、难度计时、章节与
        Ch1 剧情触发位图 triggeredScores[256]
      - Ch1：外星飞船（含入场动画/被吸收状态）、Boss TELAMONDO 全状态（阶段/吸收状态机/
        治疗波）、冲击波（含 pending/lastLevel，避免读档瞬间白放一发）、粒子、浮动文字、星空
      - Ch2：门禁场景（阶段/脉冲环组/开门进度/扫描光束）、球体Boss（六角密铺格子激活与
        碎裂顺序表/碎片物理）、普敌与弹幕敌人（含螺旋角/发射计时）、敌方子弹、技能球
        （护罩/吸收进度/碎片）、绿色脉冲能量与冲击波环、白色能量条（含三连发剩余时间）、
        Warden Boss（弹幕模式循环/召唤计时）、研究室计时、廊桥滚动与星星/立柱/地板缝
      - 对话系统（队列/打字机已显示字数/淡出位移/历史记录/暂停菜单滚动焦点）、
        旁白系统（当前页/逐字进度）、流程状态机 ch2Flow 与全部 *Queued 一次性标记、
        自动出敌调度、章节 Boss 击破演出计时

    - 读档语义（按需求定制）：读档后定格在"暂停 + 暂停菜单"，画面就是存档瞬间那一帧；
      玩家选 RESUME → 3-2-1 倒计时 → 从原状态继续
      - 读档后强制 countdown=-1，避免"读档即自动倒计时"，一定要玩家自己退菜单
      - 复位所有按键边沿检测与对话/旁白的 ENTER 抑制，防止读档瞬间被按住的键跳过内容
      - 跨章节读档：按存档章节重建章节配置与星空背景、重新绑定 Boss 配置与机体指针

    - 存档界面（新文件 save_menu.h）：
      - 暂停菜单新增 SAVE GAME / LOAD GAME（原 5 项 → 7 项）
      - 槽位：AUTO（自动槽）+ SLOT 1-6，列表显示章节/流程段落/分数/血量/存档版本/时间
      - 空槽位、损坏或版本不符的槽位分别显示 EMPTY / UNREADABLE，可读档时给出精确失败原因
      - 覆盖槽位、覆盖文件、读档覆盖当前进度都有 ENTER/ESC 二次确认
      - 游戏内迷你文件浏览器（自由读档 + 另存为任意路径）：W/S 移动、ENTER 进入目录或选中、
        BACKSPACE 返回上级、ESC 返回；另存为首行是自动命名的 [ NEW FILE ]

    - 自动存档：每章开始（PLAY/CHAPTER/下一章/重开）、Ch2 每次流程段落切换写入 AUTO 槽
      （旁白阻塞结束后才落盘；结局段落不覆盖 AUTO 槽）

    - 存档位置：优先 ./saves/（开发时在可执行文件旁，与 voice/ 同级），
      不可写则自动回退 ~/Library/Application Support/HuntressEchoesFromTheWell/saves/
      （发布成 .app 后从 Finder 启动时 cwd=/，且写进 bundle 会破坏签名）；
      环境变量 HUNTRESS_SAVE_DIR 可强制指定（兼容旧 SFSS_SAVE_DIR）

    - OPTIONS 设置持久化：瞄准辅助 / VOICE LANG / BGM·SFX 音量 / 三段 EQ 存入
      saves/settings.dat，改动即落盘，退出前再存一次，启动时自动恢复

    - 版本与结构规则：存档只按格式版本把关（SAVE_FORMAT_VERSION）+ CRC32 校验，
      游戏版本号仅作显示诊断，因此小版本更新不会作废玩家存档；
      任何改动 serializeAll 字段顺序/类型的修改都必须把格式版本 +1

    - 开发自检 ./shooter --selftest（无窗口，返回码 0=PASS），把"存档→继续玩→读档"
      的等价性做成可回归验证：
      - 4 个状态场景（第二章追逐战 / 第二章门禁对话 / 章节Boss Warden / 第一章 Telamondo）
        各跑 180 帧改变状态后读档，比对"重新序列化的状态字节"与"重绘画面的像素"
      - 结果：4 个场景状态字节完全一致，门禁/Boss/第一章三个场景画面逐像素一致（差异 0），
        追逐战仅技能球呼吸光效存在 ±8/255 的实时钟差异
      - 菜单接线自检（合成按键驱动真实单帧逻辑）：主菜单→LOAD GAME→AUTO 槽→确认→读档→
        RESUME 倒计时→恢复；ESC 暂停→SAVE GAME→写槽位；文件浏览器进出；跨章节读档；
        设置持久化往返；BACK 返回主菜单
      - 自检把存档目录重定向到 /tmp，不会污染玩家真实存档
      - 同时导出 5 张界面截图（/tmp/sfss_shots/01_start ~ 05_file_browser.bmp），
        便于人工核对排版（已核对：读档列表 9 行、存档列表 8 行、暂停菜单 7 项、
        文件浏览器 4 行，右边距 ≥28px 无越界/重叠）

    - 代码结构调整：Game::run() 的单帧逻辑抽成 stepFrame()（主循环只做事件轮询/限帧/
      present），使菜单与存档流程可以被合成按键自动化验证

    - 测试模式保留但隐藏：./shooter --test 才显示 TEST 入口，代码标注
      [DORMANT — 激活条件：命令行参数 --test]，便于开发时跳关复现

    - BUGFIX: SaveMeta.chapterTitle 字符串尾部未清零导致存档字节不确定（无法做逐字节
      校验），改为写入前整块 memset

    - BUGFIX: 从暂停菜单以外的路径打开存/读档界面时其它界面标志未清空，单帧分派会继续
      停在旧界面（例如主菜单），统一收进 beginSaveLoadScreen()

  Ver 1.2.23 (补充) | 节点存档生成器：用存档文件取代 TEST 模式的跳关功能（版本号不变）
    - 新增开发命令 ./shooter --mknodes：一条命令把游戏摆到 34 个测试节点并生成对应存档文件

    - 节点存档（saves/nXX_*.sav，共 34 个，含 saves/NODES_README.txt 清单说明）：
      - 第一章 13 个：开场 / 分数 30·60·90·120·150·180（冲击波 Lv1~Lv6）/
        Boss 登场 / 一阶段战斗 / 吸收小怪回血阶段 / 二阶段半血持续战斗 /
        Boss 剩 1 血 / 击破演出
      - 第二章 21 个：开场 / 门禁脉冲·扫描·开门 / 廊桥飞行 / 球体入场·战斗·碎裂 /
        追逐战第 1·3 波 / 弹幕敌人 / 技能球护罩·吸收 / 脉冲满能量 / 暗夜精灵三连发 /
        中央研究室 / 研究室升级 / Warden 登场·战斗·狂暴·击破
      - 读取方式：主菜单 LOAD GAME → BROWSE FILE... → 选文件 → 确认 → 定格在存档那一帧 →
        RESUME 倒计时后继续；也可把 nXX_*.sav 改名为 slotN.sav 直接进槽位列表

    - 生成时每个节点都要过三道校验，全部通过才算成功（避免"生成成功但节点内容不对"）：
      状态自校验（流程枚举/阶段/坐标是否真的到位）、文件回读校验（摘要可读）、
      真正读档并渲染一帧的空白校验（墨迹覆盖率必须 > 0.05%）

    - 与旧 TEST 模式的差异：节点存档是完整合法的游戏状态（含飞行中的子弹/敌人/对话进度），
      TEST 模式则改为 --test 隐藏入口保留；节点生成器成为跳关功能的新维护点

    - 维护方式：游戏加了新内容 → nodeTable() 加一行、buildNodeState() 加一个 case、
      nodeVerify() 加一条校验，重跑 ./shooter --mknodes 即可刷新全部节点存档，
      不会再出现测试模式长期失修的情况

    - 顺带重构：旧 TEST 模式中"按分数预填充第一章对话历史"的代码抽成
      prepopulateCh1History()，测试菜单与节点生成器共用，避免两处逻辑各走一边

    - BUGFIX: 节点空跑只调用 updateGameplay()，而侧滚背景的推进在主循环 stepFrame() 里，
      导致背景不滚动、球体 Boss 永远卡在 ENTERING —— 节点推进改为与主循环同序
      （先更新背景再 updateGameplay）

  Ver 1.2.23 (补充) | 开始开发配套工具 Asset Studio 素材工坊（独立目录 tools/asset_studio）
    - 立项：把 TEST 模式退役后失去的"素材草稿箱"补回来 —— 存档系统管"从任意节点测玩法"，
      工坊管"做素材"，两者互补；附属独立开发日志 tools/asset_studio/DEVELOPMENT_LOG.md

    - 工具直接调用游戏真实绘制代码渲染（本作素材是 C++ 绘制代码而非图片文件），
      并自定义 SDL_SetRenderDrawColor 覆盖动态库中的同名符号，实现零侵入换阵营配色

    - 主游戏零改动：素材注册表放在工具侧、靠 include 游戏头文件工作，单向依赖，
      游戏完全不知道工坊存在

    - 入口 tools/asset_studio/studio.sh，画廊 http://127.0.0.1:8791/

  Ver 1.2.24 | 第二章流程与画面 QA 修复（2026-11-02）
    - 新增第二章 18 项回归检查，随 --selftest 执行：门禁暂停/恢复、背景冻结、增援等待、机体重置及门禁到结局七段顺序流程

    - 本轮验证：-Wall -Wextra 编译零警告、--selftest 全部通过、34 个节点生成与回读通过

    - QA 战斗通过注入命中并维持玩家存活验证推进与碰撞，不作为难度平衡或人工通关结论；七阶段截图输出 /tmp/sfss_ch2_qa/

    - 门禁操作改为 ESC 暂停/恢复、TAB 跳过演出，左下角显示提示；跳过演出同步消耗门禁脉冲能量，支持门禁阶段暂停存档

    - Warden 死亡演出保留逐渐衰暗的机体；入场平滑移至战斗位置，Boss 名称移到血条下方，避免与血条重叠

    - 第二章对话移至战斗实体之后绘制，避免被敌机与弹幕遮挡；结局旁白开始时清理战斗对话与语音

    - 编译检查启用 -Wall -Wextra，清理现有 7 条未使用参数/变量与初始化顺序警告；存档字段布局保持不变，格式版本仍为 1

    - 发布封装内置第一/二章 182 个中英语音文件；新增启动器定位资源并将存档写入用户目录；SDL2 从稳定归档提取以保留 macOS 11 兼容目标

    - BUGFIX: 球体随机碎裂顺序与数组遍历顺序不同，游标越过未处理单元后永久卡在 SHATTERING — 每次选取仍在球体上的最小碎裂序号，中心单元光照计算同时避免除零

    - BUGFIX: 门禁 ESC 分支抢走暂停、读档界面的返回键 — 跳过演出限定为实际游玩中的 TAB，菜单与倒计时不再误开门

    - BUGFIX: 暂停/倒计时/存读档界面仍推进廊桥滚动 — 冻结世界背景，旁白背景只由旁白更新一次

    - BUGFIX: 追逐战空场时忽略待刷增援而提前进研究室 — 转场同时检查 autoSpawnQueued，进入研究室清理遗留敌弹

    - BUGFIX: 第二章非战斗段可向右飞出屏幕、重开后 NightElf 沿用旧无敌帧/三炮状态 — 补屏幕边界钳制并完整重置机体

    - BUGFIX: 瞄准辅助在 draw 中推进吸附动画，反复重绘改变暂停/读档画面 — 仅在玩法更新时推进吸附状态

    - BUGFIX: 技能球呼吸颜色超过 255 后转换 Uint8 溢出，局部突然变暗 — 输出前钳制颜色范围

  Ver 1.2.24 (补充) | 修复发布后开发目录 shooter 无法启动（2026-11-07）
    - BUGFIX: 发布脚本将开发目录 shooter 覆盖为依赖 .app 内 Frameworks 的发布产物，直接运行时报动态库缺失 — 发布编译改用临时目录独立产物，并重新编译开发版 shooter

  Ver 1.2.24 (补充) | 纯代码动态 BGM 与音效混音系统优化（2026-11-07）
    - BGM 保持实时代码合成，不新增外部音频素材；第一章、第二章与 Boss 使用独立乐谱状态，曲目切换和暂停采用 200ms 淡出/淡入，避免硬切爆音

    - 第二章探索/球体/追逐按流程叠加星光高声部与低频推进，第一章按分数提升编曲密度；Boss 战加入和声、低频鼓点与代码噪声镲片，吸收阶段继续保持 Boss 音乐

    - 混音增加对白自动压低 BGM、48 声部上限与关键响声替换策略、tanh 柔性母带限幅；敌方射击改用更低沉且较轻的独立音色，避免压住玩家武器反馈

    - 音频回调共享开关、音量和 EQ 改为原子状态，噪声发生器从全局 rand() 改为回调内确定性 xorshift，消除主线程/音频线程数据竞争

    - 新增 --selftest 音频巡检：离线渲染三套乐谱并检查 RMS/峰值/非有限数，追加 48 声部压力混音；当前压力峰值 0.9462，完整存档/UI/第二章 18 项回归全部通过

    - BUGFIX: 第二章乐谱切换到 16 音 Boss 乐谱时沿用最多 126 的音符下标，可能越界读取 — 切歌在静音点重置全部演奏状态

  Ver 1.2.24 (补充) | 第二章门禁：真空大门造型与扫描/开门演出重构（2026-11-07）
    - 真空大门造型重做：门体由线框改为分层硬表面，增加横向装甲带、倒角八边形门洞、
      门柱肩部、对接夹具、状态灯柱、七段数码门禁编号与警示斜纹，断电/通电/扫描/开启各有独立配色

    - 开门动画：36 帧解锁（夹具回缩、门板震颤、门缝爆白光与火花）+ 112 帧缓动对开，
      露出带远端出口的纵深通道；门缘热光转冷光，门柱灯由红转青

    - 扫描启动动画：设施重启时灯柱自下而上重新点亮并电压闪烁，扫描镜头电火花、
      红束断续充能后再下扫锁定；锁定框、环形进度、栅格扫描与红色边缘压迫同步出现

    - 扫描时间轴：28 帧通电 → 26 帧展束 → 62 帧下扫 → 90 帧锁定（第 196 帧验证转绿）
      → 62 帧回收，共 268 帧；验证通过后门体灯柱与门缝转绿，随后才开门

    - 音效复用现有合成音：充能提示、锁定 ping、验证 ping、解锁低频闷响，不新增音频素材

    - 兼容性：动画全部由既有存档字段（stage/timer/doorOpen/beamTimer/pulseCount）推导，
      未改 visit()，SAVE_FORMAT_VERSION 不变，旧存档与 34 个节点存档可继续读取

    - 回归：-Wall -Wextra 零警告；--selftest 全绿（含自然门禁对话/脉冲/扫描/开门序列）；
      /tmp/sfss_ch2_qa/ 新增 01b~01e 四张门禁阶段截图

    - 开发日志整理：各版本条目统一补空行；1.0.4-refactored 的 22 条 BUGFIX 移到块尾；
      音频补充块的 --selftest 条目移到 BUGFIX 之前

    - BUGFIX: 白色脉冲环未开启绘制混合模式，圆环的 alpha 渐隐不生效、消失时硬切 — drawRings 显式启用并在结束时还原 BLEND

  Ver 1.2.24 (补充) | 第二章场景转场 + 廊桥/研究室美术重做（2026-11-07）
    - 新增第二章场景转场系统：淡出 → 最暗帧换场 → 淡入 + 飞机从画面左侧缓动飞入；
      门禁/廊桥用白场，追逐/研究室用黑场；转场期间冻结输入，96 帧后交还控制

    - 门禁→廊桥与追逐→研究室都改走统一转场：换场统一在 ch2FadeTimer 第 24 帧执行，
      廊桥入场 x=170、研究室入场 x=300；自动存档点仍在 enterCh2Flow 切换时标记

    - 廊桥美术重做：窗外加行星弧面、远处 Moonwell 环站与第二层远景桁架；顶部吊灯与光锥、
      玻璃框料/反光/灰尘、地面纵深网格与灯池、立柱倒影/信标/全息标牌、近景栏杆与悬浮尘埃

    - 研究室改为完整场景（不再叠在廊桥背景上）：环形观景窗+星空/行星、逐段通电的墙灯、
      下半圆地板同心环、左侧气闸入口、右侧出口闸门、中央基座与旋转全息环、光柱/尘埃

    - 进入研究室时按 timer 做通电启动：墙灯逐段亮起、全息环展开，正好覆盖转场飞入；
      研究室在 C2_LAB / C2_BOSS / C2_ENDED 持续绘制并继续播放动画，Warden 战留在圆厅内

    - 兼容性：转场复用已入档的 ch2FadeTimer，没有新增存档字段，SAVE_FORMAT_VERSION 不变；
      旧存档与 34 个节点存档仍可读取

    - 回归：-Wall -Wextra 零警告；--selftest 全绿（含门禁→廊桥、追逐→研究室的自然流程）；
      /tmp/sfss_ch2_qa/ 新增 01f 淡出、01g 廊桥飞入、04b 研究室飞入截图

    - BUGFIX: 转场遮罩只设了 alpha 但未启用绘制混合模式，白场实际是全屏硬闪 — 遮罩显式启用并还原 BLEND，渐变生效

    - BUGFIX: Warden 战开始时研究室圆厅被廊桥背景替换，场景硬切回廊桥 — C2_BOSS / C2_ENDED 也绘制研究室

  Ver 1.2.25 | 第二章门禁/场景转场/背景美术 + 音频混音发布（2026-11-07）
    - 发布汇总：真空大门与扫描/开门演出、门禁→廊桥/追逐→研究室的淡出淡入+左侧飞入、
      廊桥与研究室美术重做，以及纯代码 BGM/音效混音优化（细项见上方 1.2.24 补充条目）

    - 门禁段：重启灯柱、红束断续充能/下扫锁定、验证转绿、夹具解锁、门板缓动与纵深通道；
      ESC 暂停、TAB 跳过演出保持可用

    - 场景转场：白场/黑场 + 飞机从画面左侧缓动飞入；研究室圆厅在 Warden 战与结局中延续；
      转场复用 ch2FadeTimer，未新增存档字段

    - 廊桥/研究室：窗外行星与远景桁架、吊灯/地面光池/前景栏杆；环形观景窗、气闸入口、
      出口闸门、基座全息与进入时逐段通电

    - 音频：三套乐谱 200ms 淡变、第二章流程强度分层、对白 ducking、48 声部上限与柔性母带限幅；
      --selftest 含音频压力巡检

    - 兼容性：SAVE_FORMAT_VERSION 仍为 1，SAVE_GAME_VERSION 升为 10225；旧存档与节点存档可读取

    - 回归：-Wall -Wextra 零警告；--selftest 全绿；配套 Asset Studio v0.1.3 源码不变

    - BUGFIX: 合入脉冲环/转场遮罩 BLEND、球体碎裂卡关、Warden 战研究室背景回退等修复

  Ver 1.2.25 (补充) | 廊桥场景美术细节强化（2026-11-08）
    - 深空：行星改为实心弧面（星场之后绘制），增加大气辉光/晨昏渐变/云带/风暴/陆地暗示；
      补充银河带、星云、远景星系、星团、亮星、月球、带太阳能板的 Moonwell 环站、漂浮碎石与远处航船

    - 吊灯/顶部：新增长桁架（立杆/交叉腹杆/电缆槽），灯具改为吊架+灯罩+格栅+冷白扩散板，
      增加状态灯、检修牌、每三盏一盏红色应急灯，体积光锥更明显并带锥内尘埃

    - 立柱/倒影：立柱改为实心柱身，补柱帽/分板/铆钉/线缆/维护梯/状态面板；倒影改为分段带波纹的
      镜面柱影，补柱脚接触高光、灯带/应急灯倒影，并把柱体适当加宽

    - 地面/玻璃/前景：湿地反光层、填充式光池与向下铺开的光楔、纵深网格倒角、面板螺栓、
      检修舱盖、导向箭头、近景跑道灯；玻璃加冷色薄雾/灯影/冷凝水痕；前景栏杆补链索与警示牌

    - 兼容性：纯绘制改动，未新增存档字段，SAVE_FORMAT_VERSION 不变；旧存档与节点存档可读

    - 回归：-Wall -Wextra 零警告；--selftest 全绿（含 ch2-chase 逐像素读档校验）；
      走廊背景软件渲染约 2.1ms/帧，GPU 路径余量充足

    - BUGFIX: 行星弧面原先在星场之前绘制，星点会透过行星表面 — 行星改为实心弧面并移到星场之后

  Ver 1.2.25 (补充) | 廊桥室内门禁与红光锁定强化（2026-11-08）
    - 新增 ch2/ch2_airlock.h 的 Ch2AirlockScene：廊桥尽头的室内小型真空门禁，整高双门板舱壁 +
      左侧控制柱（扫描头/七段编号 12/八格状态灯/警示斜纹/线缆），门后是明亮内舱；风格与开场大门同语言但尺寸更小、扫描头侧置

    - 流程新增 C2_AIRLOCK（**追加在 Ch2Flow 枚举末尾**，旧档 flow=0..6 数值不变）：追逐段清场后进入，
      廊桥背景停住，玩家飞到舱门前；红光扫描 → 锁定 → 验证 → 双门板对开 → 玩家穿过 x>720 → 黑淡出 → 中央研究室

    - 开场大门红光扫描重做：SCAN_VERIFY_AT 196→276、SCAN_TOTAL 268→348，红色扫描约 4.1 秒；
      扫描束/镜头/锁定框从慢闪 → 锁定后闪动加快、亮占空比增大 → 206 帧起常亮，再转绿验证

    - 室内门禁复用同一套红光锁定：30 帧通电、160 帧锁定、160..250 慢闪渐常亮、266 帧转绿、278..348 开门；
      无新增脉冲小游戏，验证通过即放行

    - 音频：门禁通电/锁定/验证/开门分别接入既有提示音；AIRLOCK 段沿用追逐 BGM 强度，转场后交回研究室

    - 兼容性：Ch2AirlockScene 无状态（阶段/开门进度由既有 ch2PhaseTimer 推导），不新增存档字段，
      SAVE_FORMAT_VERSION 不变；C2_AIRLOCK 只在枚举末尾追加

    - 回归：--selftest 全绿（新增 corridor airlock scan and open 检查）；03b_airlock / 03c_airlock_open /
      03d_airlock_pass 截图已加入 QA 序列

  Ver 1.2.25 (补充) | 球体 Boss 三连掉落 + 异化重排（2026-11-08）
    - 球体 Boss（Ch2SphereBoss，HUD 显示 ???）改为每发子弹随机打落 3 个菱形；
      血条 maxHp = 菱形总数，hitDiamonds(3) 按实际掉落数扣血，血条见底时球体上不再有菱形

    - 球体碎裂后先等所有菱形真正落到地面（debris.onGround）再进入 SHAKING；
      碎裂/落地期间保留空血条，玩家能看到「血量 0 + 全部菱形在地上」的同步画面

    - 球体排布：规则六角网格改为低频形变 + 旋涡 + 每格大小/角度扰动；三个不规则暗坑、
      深色本体/外膜/棘刺、内部搏动核心；约 7.5% 的菱形持续微颤，整体缓慢呼吸，制造「像有生命」的错觉

    - 地面震动/飞出之后：追逐第一波改为从地面升起的橙色菱形（forceSpawnFromShards），
      屏幕显示 SHARDS INBOUND，对白改为「The shards — they're coming back around! Incoming!」；
      玩家能明确认出是刚才散落的同一批菱形追来

    - 兼容性：没有新增存档字段；旧档球体 maxHp=500 与剩余菱形数脱节，读档时 normalizeHpToCells() 重映射

    - 回归：--selftest 全绿（新增 sphere drops 3 diamonds per hit with HP sync / sphere debris all grounded before shaking）；
      新增 02a_sphere_3drop / 02b_sphere_ground / 03b_shards_return QA 截图

    - BUGFIX: 旧存档球体 maxHp 固定 500、与剩余菱形数脱节 — 读档时按剩余 onSphere 数重映射

  Ver 1.2.25 (补充) | 球体 Boss 幽灵退场 + 旧版震动回归（2026-11-08）
    - HP 归零后的 SHATTERING 新增 130 帧黑球幽灵阶段：本体拉长/扭曲、长出尾须、苍白波纹轮廓 + 余影，
      三个暗坑拉成竖缝并带微光；黑球向上/向右飘走并淡出，空血条保留在幽灵阶段

    - 幽灵消失且所有残骸落地后才进入 SHAKING；地面震动恢复改版前的视觉与节奏：灰白 8px 清晰菱形、
      逐颗延迟/振幅递增、随机方向飞出；移除橙色光晕/拖尾/地面能量环，SHAKING 期间不再显示血条

    - 保留上一版的地面第一波衔接（橙色残骸从地面升起 + SHARDS INBOUND），不影响追逐战

    - 回归：--selftest 全绿（新增 sphere black body ghost phase；第二章共 25 项）；新增 02b_sphere_ghost /
      02c_sphere_shake QA 截图

    - BUGFIX: 上一版地面震动被橙色光晕、拖尾、地面能量环和空血条削弱了可读性 — 恢复改版前灰白清晰菱形与无额外光效的震动/飞出节奏

  Ver 1.2.26 | 廊桥室内门禁 + 球体 Boss 死亡演出（2026-11-08）
    - 廊桥场景二轮美术：实心行星与大气/云带/风暴、银河/星云/星团、月球/环站/碎石/航船，
      顶部桁架与灯具/应急灯/体积光，实心立柱/湿地倒影/光池/舱盖/跑道灯

    - 廊桥尽头新增室内小型真空门禁（Ch2AirlockScene）：整高双门板 + 侧置扫描头 + 七段编号 + 状态灯；
      新流程 C2_AIRLOCK 接在追逐段之后，红光扫描/验证通过后直接开门，玩家飞过舱门进入研究室

    - 开场大门与室内门禁共用红光节奏：扫描时间延长，锁定后从慢闪逐渐加快/常亮，再转绿验证；
      大门约 4.1 秒红扫，室内门禁约 3.9 秒

    - 球体 Boss（Ch2SphereBoss）：每发子弹随机打落 3 个菱形，maxHp=菱形总数、按实际掉落数扣血；
      异化排布（扭曲网格/大小角度差/三暗坑/深色本体/约 7.5% 微颤）；HP 归零后黑球幽灵化飘走，
      随后灰白残骸按改版前节奏震动/飞出，最后地面残骸升起的 SHARDS INBOUND 第一波衔接追逐

    - 兼容/QA：未新增存档字段，SAVE_FORMAT_VERSION 不变；--selftest 第二章 25 项全绿；
      Asset Studio v0.1.3 编译与 78/78 自检通过

    - BUGFIX: 旧存档球体 maxHp=500 与剩余菱形数脱节 — 读档时 normalizeHpToCells() 重映射

    - BUGFIX: 上一版地面震动被橙色光晕/拖尾/地面能量环削弱 — 恢复改版前灰白清晰菱形与无额外光效的震动/飞出节奏

  Ver 1.2.27 | 2026-11-09 | 美术 / 音乐 / 音效 / 特效全面强化（表现层，不动 gameplay）
    - 全局终端质感：Renderer 内置静态 CRT 扫描线 + 暗角后处理，所有菜单、战斗、旁白、存读档截图
      走同一绘制出口；F2 可实时开关。该后处理不读游戏状态，不改任何绘制坐标

    - 第一章重做：深空渐变/星云/行星环/远景前哨、青绿空气透视地面、实心带装甲带与机库灯光的基地、
      玩家机深色蒙皮+座舱+双尾焰、六边形能量敌机、分层堡垒 Boss（轨道护盾/肩舱/核心竖瞳）、
      多层弹道辉光、火花拖尾、双层绿色冲击波

    - 第二章增强：Warden 改为实心八边能量躯干+中央核心眼+双层轨道碎片+能量刃；敌方弹改为带尾迹的辉光菱形；
      脉冲环、技能球呼吸改为存档状态推导；廊桥新增由已存档 scrollX 推导的速度光点与暖色微尘

    - UI/叙事：标题、章节、选项、声音、暂停、游戏结束、任务完成、存读档全部统一仪器面板/切角框/状态灯；
      对话与旁白改为带面板、通讯标签、打字机光标与进度点的终端界面；修复 BROWSE FILE 行信息列文字重叠

    - 音频：新增独立标题主题（A/G/C/F 慢速 pad + 钟声 + sub pulse）；CH1/Boss 增加和声床与指数衰减琶音，
      CH2 增加冷色 pad/微光琶音；SFX 扩展为三角/锯齿/窄脉冲/低通噪声多波形并重做射击/命中/爆炸/
      冲击波/Boss 入场/玩家受伤音色；菜单移动/确认/返回新增独立反馈音

    - 状态兼容：新增的视觉动画全部由既有存档字段（scrollX / timer / spinAngle / playFrames / 已显示字数）
      或纯常量推导，没有新增任何 Game/子系统存档字段，SAVE_FORMAT_VERSION 不变；F2 与菜单音效不入档

    - BUGFIX: Ch1Particle 长寿命烟花 fade > 1 导致颜色分量溢出；现在 clamp 后自然淡出
    - BUGFIX: LOAD/SAVE 列表 BROWSE FILE 标签过长时与右侧说明重叠；信息列改为按标签宽度动态定位

    - 回归：make -Wall -Wextra 零警告；--selftest 全绿（存档字节/像素 frame=OK，maxdiff=0；
      第二章 25 项流程、Ch1 Boss、音频三套乐谱 + 标题主题、48 声部压力巡检全 PASS）；
      Asset Studio 重编译通过、--verify-all 78/78；asset_studio unittest 4/4

  Ver 1.2.27 (补充) | 2026-11-09 | 音频导演轮：demo BGM 移植 + 打字机/冲击波/第二章细节音
    - 第一章 BGM 彻底切换到 First Flight demo 的 92 BPM CH1 与 132 BPM Boss 乐句：
      移植 demo 的 Bass / Arp / Pad / Melody / Kick / Hat 编排与三层强度（0/1/2），
      Boss 的 Ostinato / Tritone Stab / High Line / Kick / Noise / Layer2 加花逐项对齐；
      30 分加入 layer1，120 分加入 layer2；Ch1 Boss 从 PHASE_BOSS_INTRO 起切换到 Boss 轨，
      二阶段/击破演出进入 layer2。没有保留旧版自编 CH1/Boss 旋律

    - 打字机音效重做：移除刺耳 2.4 kHz 扫频，改为 D 小调四音高软三角波木鱼 +
      146.83 Hz 低频体 + 4ms 低通噪声齿；连续台词使用轮换音高，不再是同一条高频蜂鸣

    - 第一章基地光波重做：由刺耳高频扫频改为 D 根音 + 五度 + 八度的 430ms 低频能量脉冲，
      加入很轻的空气噪声与高八度闪烁；冲击波命中改为 D 小调木质短击

    - 第二章细节音：球体登场低频嗡鸣、激活期玻璃琶音、激活完成锁定和弦、
      打落菱形的晶体命中、黑球幽灵飘走的 1.5 秒下坠/风声、幽灵消失、
      碎片落地、地面震动低频、逐批碎片起飞、SHARDS INBOUND 回归蜂群

    - 其它细节：Warden 狂暴独立警报、三种弹幕模式切换提示、召唤增援/普通敌机入场/逃逸提示、
      技能球护罩命中与破罩、吸收充能脉冲、脉冲技能解锁、研究室升级充能、
      Ch2 场景转场低频 swell；Warden 狂暴/模式切换只读取既有状态发提示音，不改变状态机

    - 兼容性：所有新增计时器均为 audio-only 或纯局部变量，不参与 Game/子系统的存档序列化；
      没有改碰撞、输入、生成或流程状态机，SAVE_FORMAT_VERSION 不变；读档像素回归 maxdiff=0

    - 回归：make -Wall -Wextra 零警告；--selftest 全绿（Ch1/Ch2/Boss/Title 音频巡检、
      48 声部限幅、4 个存档场景 frame=OK、第二章 25 项流程）；Asset Studio --verify-all 78/78

    - 发布：Release Version/Huntress: Echoes from the Well ver1.2.27.app + Huntress: Echoes from the Well ver1.2.27.zip；
      Info.plist 1.2.27、内置 SDL2 dylib、183 个语音资源、ad-hoc codesign；解压包内重新运行 selftest PASS

  Ver 1.2.28（已发布） | 2026-11-10 | 叙事字体吸收 + 无边框角色对白
    - 新增 demo_stroke_font.h：从 First Flight demo 移植 95 字形程序化 stroke font（6x10 字形框、
      固定 0.70em 字距、UTF-8 常用标点降级映射），不引入任何外部字体文件

    - 章节开场旁白正文改用 demo stroke font；MISSION LOG 标签、进度点与 ENTER 提示仍保持原像素 UI 字体

    - 游戏内角色对白移除通讯面板/外框/切角/COMMS 标签/打字机光标，仅保留：
      ① 发言角色名（保持原 5x7 像素字体） ② 对白正文（demo stroke font）
      为无背景板状态增加低 alpha 深色文字阴影，保证在廊桥高密度线条与星场上仍可读

    - 对白打字机进度、淡出位移、历史记录和语音 CRC 映射均未改变；无 gameplay/存档字段改动

    - 回归：make -Wall -Wextra 零警告；--selftest 全绿（4 个场景 frame=OK / maxdiff=0，
      第二章 25 项与音频巡检 PASS）；Asset Studio --verify-all 78/78，单元测试 4/4

    - 发布：v1.2.28 正式包包含 demo stroke font、无文本框对白、切角玻璃菜单、门禁独立背景、
      星光降噪、能量规则调整与 Warden 弹幕密度降低；详见后续发布记录

  Ver 1.2.28（已发布 · 补充） | 2026-11-10 | 菜单文本框统一升级
    - ArtFX::techPanel 重做：切角熏黑玻璃底、顶部极淡冷色渐变、4px 扫描纹理、双层细轮廓、
      顶部高光与左缘短光轨；ArtFX::bracket 改为双层短角线。全部为几何绘制，不新增文字

    - 标题菜单：移除顶部状态小字、标题下方小字、菜单序号与存档路径小字；新增整块切角玻璃菜单底板，
      选中项用更亮的内部玻璃层 + 双层角线浮起

    - 章节选择：移除顶部说明小字、章节序号、章节副标题与 LOCKED 小字；锁定章节改为纯几何锁形图标，
      五章共用一个切角玻璃列表容器，选中项内部高亮

    - OPTIONS / SOUND：移除标题下说明小字；选项列表、声音滑杆列表各放入一整块切角玻璃容器，
      选中行用内部亮层 + 角线强调；功能值（ON/OFF、语言、滑杆数值）保留

    - 暂停菜单：移除 FLIGHT OPS / RECORDED TRANSMISSIONS / 空记录副说明小字；左右两块面板保留，
      左侧选中菜单项增加双层角线高亮

    - 存/读档：移除 BROWSE FILE / SAVE AS 行的说明性小字；列表容器和选中行统一切角玻璃语言，
      槽位标题、存档元数据、路径等功能信息保留

    - GAME OVER / MISSION COMPLETE：移除 SIGNAL LOST / THE MOONWELL LINE HOLDS 等装饰小字；
      标题、分数、菜单框统一新面板风格

    - 章前旁白：移除 MISSION LOG // ARCHIVE TRANSMISSION 小字；文本框改为切角玻璃面板，
      正文按 demo 风格逐行居中，底部仅保留几何页面进度点；无新增装饰文字

    - 兼容性：只改 UI 绘制与面板几何，无 gameplay/存档字段变化；--selftest 的读档帧像素回归仍为 maxdiff=0

    - 回归：make -Wall -Wextra 零警告；--selftest 全绿；Asset Studio --verify-all 78/78；单元测试 4/4

  Ver 1.2.28（已发布 · 补充 2） | 2026-11-10 | 门禁独立背景 + 第一章星光降噪
    - 第二章门禁不再复用第一章的 drawStarsFullscreen（其星星只分布在画面上半段，
      导致门禁画面下半屏几乎纯黑）

    - 新增 Ch2Background::drawGateBackdrop：门禁场景独立全屏深空背景
      · 全屏深蓝黑渐变 + 大而暗的星云，不加载廊桥室内结构
      · 从既有 400 颗星中取约 1/5，亮度低、慢速小振幅呼吸；十字星芒只占极少数
      · 108 颗固定哈希微尘 + 16 颗稍亮微尘铺满下半屏，不闪烁
      · 左下方远处 Moonwell 星体与极淡环站弧线，提供尺度但保持低对比度
      · 所有元素只依赖已存档的 stars / scrollX，无新增存档字段

    - 第一章星光降噪
      · 战斗层绘制星数约减半，菜单层保留约 70%；移除旧版额外叠加的 90 颗星尘层
      · 闪烁对比度降低（0.58..1.00 平滑呼吸，而非 0.48..1.00 快速明灭），
        星相推进速度 ×0.55
      · 跨屏星芒从常见改为 h%71 极少数才出现，亮度也降低；
        战斗层只保留 22 颗静态极暗微尘补充空间层次
      · 保留行星、星云、地平线与基地原有构图，不改变画面职责与可读性

    - 兼容性：纯背景绘制/星相推进调整，无 gameplay、碰撞、输入、存档字段变化；
      读档像素回归仍为 maxdiff=0

    - 回归：make -Wall -Wextra 零警告；--selftest 全绿；Asset Studio --verify-all 78/78；单元测试 4/4

  Ver 1.2.28（已发布 · 补充 3） | 2026-11-10 | 夜精灵充能调整 + Warden 弹幕密度 -20%
    - 玩家直接命中敌人：能量计数由 +1 改为 +2
      · 普通敌机/弹幕敌机/玩家子弹命中 Warden 本体均适用
      · Pulse 波直接命中敌人同样按 +2 计入（冲击波伤害仍保持 1，未改动）

    - 玩家摧毁敌方子弹：新增能量 +1
      · 玩家子弹击毁普通/弹幕敌机子弹时触发
      · 玩家子弹击毁 Warden 子弹时触发
      · Pulse 波清除敌弹时也按每颗 +1 触发
      · 未击毁/未命中的子弹不计数

    - NightElf 白色能量条上限 50 → 100；因直接命中 +2，纯命中充满时间保持不变
      · 满条后仍进入 15 秒三连发
      · 无命中 0.5 秒后仍按 5 秒清空整条（每帧衰减量随上限等比翻倍）
      · 绿色 Pulse 能量条上限保持 30；两套能量继续共享 playerHitCount，
        因此直击 +2、摧毁敌弹 +1 同时作用于两条能量
      · Pulse 冲击波伤害保持 1，不做改动

    - Warden 弹幕密度整体降低约 20%
      · 环形弹：普通 14→11，狂暴 20→16（约 -20%）
      · 瞄准弹：发射间隔 42→46 帧
      · 螺旋弹：保留每 7 帧节奏，但每 5 次螺旋齐射跳过第 5 次（-20% 齐射数）
      · 子弹速度、伤害、碰撞、预警音和弹幕模式顺序均未改变

    - 兼容性：无新增存档字段，SAVE_FORMAT_VERSION 不变；新增/修改均为运行时数值与碰撞计数

    - 回归：make -Wall -Wextra 零警告；--selftest 全绿（4 个场景 frame=OK / maxdiff=0，
      第二章 25 项全 PASS）；Asset Studio --verify-all 78/78；单元测试 4/4

  Ver 1.2.28 | 2026-11-10 | 正式发布
    - 发布产物：v2.0.0/Release Version/Huntress: Echoes from the Well ver1.2.28.app + Huntress: Echoes from the Well ver1.2.28.zip
    - Info.plist 1.2.28、游戏内版本 1.2.28、SAVE_GAME_VERSION 10228；SAVE_FORMAT_VERSION 保持 1
    - 包内含 arm64 主程序、内置 SDL2 dylib、183 个语音资源；ad-hoc codesign 验证通过
    - 解压 zip 后重新执行 --selftest：RESULT PASS，4 个场景 frame=OK / maxdiff=0
    - zip SHA-256：1484c2d90da350865fd6cfa9a1336fb3469da3566d88c5d44214576d638182c0


  Ver 1.2.28（重新发布） | 2026-11-10 | Pulse 回复 + 爱心血量 + 技能球提示/教学
    - 玩家实际释放 Pulse 冲击波（满能量 + 按下 Shift）时回复 1 HP；
      上限为现有 3 颗心，满血时释放不溢出。冲击波伤害仍为 1，未改动

    - 玩家生命心心重绘：改用早期版本式的 7×7 像素爱心（放大 2 倍），
      加入暗红轮廓、亮红填充与左上高光；空血槽保留完整心形但整体压暗。
      Ch1 基地完整度继续使用绿色分段条，不变

    - 技能球核心处于可吸收范围时，在画面水平中心、垂直中心下方显示
      "press SHIFT to absorb"；文字 alpha 使用已存档 playFrames / absorbTimer
      做呼吸闪烁，读档帧像素对比保持确定

    - 吸收完成、获得 Pulse 技能后，在追逐战内弹出技能说明卡并冻结世界更新：
      · 背景停止更新、BGM 静音、playFrames 停止
      · 说明释放键、清弹、充能来源、Pulse 伤害与释放回血
      · ENTER / ESC 关闭；弹窗弹出瞬间已按住的键会被吞掉，需重新按键确认
      · 使用已序列化的 dPulseQueued 保证每个存档只出现一次；弹窗本身不写入存档，
        读档收尾时强制关闭，避免把暂停态写进旧档

    - QA 增加：吸收提示截图、技能弹窗截图、弹窗出现断言；其余回归保持不变

    - 重新打包 v1.2.28：App / zip 覆盖更新，tag 与 GitHub Release asset 同步替换
    - 重新打包校验：App 内与解压 zip 内 --selftest 均 PASS（4 场景 frame=OK / maxdiff=0，
      25 项第二章流程含技能弹窗断言 PASS）
    - 新 zip SHA-256：ea0a4740ea48810f78cfe6bc60cf1d774c420c562b89de27805930aa298d27b3

    - 文案修正：技能球吸收提示 "press SHIFT to obsorb" → "press SHIFT to absorb"（拼写修正，重新打包）
    - absorb 拼写修正新 zip SHA-256：f7182e35213035c7fb68ff04c3937092899123942a90d7084f725bd6b31ac1ee
    - 技能说明卡排版：标题 PULSE SKILL ACQUIRED 保持全大写；正文改为句首大写；
      “Each release restores 1 HP”中的“1 HP”改为红色强调，表示回血
    - 同步更新 narration_scripts.xlsx 中技能说明卡实际中英文本与红色 HP 备注
    - 本次重新打包新 zip SHA-256：e6721ee2b100be62f28c14e566ad5121899a83012c67a92d8eacf959267c9343

    - 能量规则修正：Pulse 冲击波清除敌方子弹不再增加能量；
      玩家子弹摧毁敌方子弹仍 +1，直接命中敌人仍 +2。
      同步更新 README、流程 TXT 与发布说明中的能量描述。
    - Pulse 清弹不回能修正后的 v1.2.28 zip SHA-256：
      352ade69fa6cf04e1dbe54fc59ff6735c0b3fcca956641e8f16f4d48f54ab573

  Ver 1.2.29 | 2026-11-10 | NightElf 换机演出 + 新机体说明卡 + 血量/Boss 调整（开发中，未发布）
    - 第二章研究室触碰 NightElf 后的升级演出重做：金色粒子向基座汇聚 → 全屏金色爆闪 → 放射光/贯穿光柱/轨道火花/金色冲击环 → 中央 "NIGHTELF ACQUIRED" 标题，并在最亮帧完成教练机到 NightElf 的换机，避免硬切

    - 新增 NightElf 专用升级 BGM：C# 大调 16 步进约 4.8 秒的程序化 fanfare（低音推进 + 三角波和声 + 高音琶音 + 终段五音上行）；同时新增充能、爆闪、完成三组专用升级音效，整段演出期间持续播放

    - 升级音乐与金色特效结束后才弹出新机体说明卡并冻结世界：展示 5 HP 装甲、白色能量充能规则（直接命中 +2 / 摧毁敌弹 +1）、满条 15 秒三连发，以及保留的 Pulse 技能；ENTER / ESC 关闭，弹窗需松开再按，避免按住 Enter 自动跳过

    - NightElf 初始血量改为 5 点，教练机保持 3 点；HUD 根据当前机体动态显示 3/5 颗像素爱心，Pulse 释放回血上限同步随机体变化；换机完成时血量补满至 5

    - Warden Boss 最大血量 350 → 500，半血狂暴阈值同步 175 → 250，其余弹幕模式、伤害、速度和战斗流程不变

    - 兼容性：升级演出仍由已存档的 labUpgradeState / labUpgradeTimer 推导，弹窗为纯运行时状态；没有新增存档字段，SAVE_FORMAT_VERSION 不变

    - 回归：make -Wall -Wextra 零警告；--selftest RESULT PASS（含 NightElf 5 HP、金色换机帧、说明卡出现/关闭、Warden 500 HP 与狂暴阈值断言）；新增 QA 截图 04c_upgrade_flash.bmp / 04d_nightelf_skillcard.bmp

----------------------------------------------------------------

  Ver 1.2.28 | 2026-11-12 | 品牌重构与重新封装
    - 游戏正式更名为 Huntress: Echoes from the Well
    - 开始页重新排版：HUNTRESS 作为唯一主标题（scale 7），ECHOES FROM THE WELL 作为副标题（scale 3，无前导冒号）
    - 窗口标题、节点存档说明、设计文档、README、发布脚本、Bundle 标识与分发 App 名称同步更新
    - 重新封装 v1.2.28：Huntress: Echoes from the Well ver1.2.28.app + zip（ad-hoc codesign 通过）
    - 分发版存档目录改为 "<游戏名> save files"，与 .app 同级；开发版继续写入项目根目录 saves/
    - SAVE_FORMAT_VERSION 与存档 magic 保持不变，已有存档继续兼容

----------------------------------------------------------------

  Ver 1.2.29 (补充) | 2026-11-18 | NightElf 机体定稿 + 休眠德鲁伊家族
    - 主美从五套重设计中选定 C 案作为现役 NightElf：大后掠翼 + 翼尖双发 + 中央主发，三股尾焰落在同一条尾线，中轴尖头胶囊座舱；名称仍为暗夜精灵 / NightElf，不采用「三叉戟」

    - 新增 ship_art.h：ShipArt 共用画笔 + paintNightElf / paintDryad / paintDruidWraithlight 三套绘制；player.h 的 NightElf::draw 改为调用 paintNightElf

    - NightElf 机头偏移 32 → 34；三炮炮口由上下翼尖 (29,±8) 改为机鼻 (34,0) + 上下前翼 (28,±6)，与新的三发布局对齐

    - 新增休眠资产 Dryad（树妖，月银飞翼 + 三座短舱）与 DruidWraithlight（德鲁伊·幽光，无尾箭头 + 三缝尾喷）；两者均标 [DORMANT]，未接入 Game，不产生存档字段；原版 Druid 的绘制/行为完全不动

    - 素材工坊 0.2.2：reg_players.h 改用三套真实游戏绘制；A/D 概念稿与临时「暗夜精灵方案」章节删除；NightElf 画廊条目更新为定稿描述；新增树妖 / 德鲁伊·幽光条目（休眠资产）；原德鲁伊条目保留

    - 画廊总数 109 → 106；定稿家族总览 docs/nightelf_final_sheet.png；图片 URL 带构建时间，重建后不会读到 24h 旧图

    - 兼容性：无新增可序列化状态，SAVE_FORMAT_VERSION 不变；旧存档可继续读取

    - 验证：游戏 make 零警告；./shooter --selftest RESULT PASS；素材工坊 --verify-all 82 项通过、UI 冒烟 126 项全绿（106 张素材）

----------------------------------------------------------------

  Ver 1.2.29 (补充) | 2026-11-18 | 训练机·雨燕定稿 + 碰撞盒优化
    - 训练机默认采用 B 方案「雨燕」：TrainingPlane / Ch2Trainer 改为调用
      ShipArt::TrainerView + paintSwift；第一章透视与第二章侧滚共用同一张俯视平面图，
      第二章按 (x,y)->(-y,x) 旋转 90°；游戏内名称仍为 Trainer，补充剧情名为「雨燕」

    - 新增休眠资产 TrainerUpgrade（训练机升级·狮鹫）：D 方案定稿，默认第二章侧滚，
      drawView(r,false) 可出第一章透视；未接入 Game，不新增存档字段

    - 碰撞盒从"以玩家坐标为中心的 16/14px 大圆"改为机体中段水平胶囊：
      Player 新增 getHitBack/getHitFront/getHitRadius + hitByCircle；
      训练机 8/9/4，暗夜精灵 12/22/5；Ch2ShooterBase / Ch2Boss 的玩家受弹判定同步替换；
      Warden 机体碰撞改为 Boss 圆 vs 玩家胶囊；翼尖/长机鼻尖端/尾焰不再参与判定

    - 素材工坊：训练机两条目改名并直接调用新绘制；新增「训练机升级·狮鹫」休眠条目；
      A/C/E 概念稿与临时「训练机方案」章节删除；画廊总数 111 → 107；
      两个 Ch2 玩家条目新增「显示碰撞盒」绿色胶囊叠加层；缩略图与真实 draw 同步

    - 兼容性：无新增可序列化状态，SAVE_FORMAT_VERSION 不变；旧存档可继续读取

    - 验证：make 零警告；./shooter --selftest RESULT PASS（新增 7 项 hitbox 回归）；
      工坊 --verify-all 84 项、UI 冒烟 126/126（107 张素材）

----------------------------------------------------------------

  Ver 1.2.29 | 2026-11-18 | 发布：Echo Array 图标 + README 视觉化 + 发布流程图标化
    - 新版 macOS App 图标定稿：02「ECHO ARRAY」/ Echo Array；深空蓝黑底、奶油井沿、绿色回声、红色扫描弦、香槟金实心抽象舰形；只保留 HUNTRESS / ECHOES FROM THE WELL 两行文字；交付 1024 方形稿、macOS squircle 预览、Dock 图与 10 个 rep 的 Huntress.icns

    - 图标设计过程与旧资产清理：art/icon/huntress/ 保留可编辑 huntress_icon.html、_pipeline、preview；其余概念稿与旧 planet_icon 资产已删除；图标中央色块由 09 变体再缩小 10%，下移至井沿视觉中心

    - 发布脚本 .claude/skills/release.sh 增加图标封装：复制 Huntress.icns 到 Contents/Resources/、写入 CFBundleIconFile、校验 icns 与 plist、再签名；--package-only 同样带图标；git add 增加 art/

    - README 全面视觉化：新增 art/readme/hero.png、两张 HTML/SVG 构成主义章节海报、实际游戏截图（开始页、Ch1 TELAMONDO、Moonwell 门禁扫描、Proliferatrix 球体、NightElf 换取金色爆闪、Warden）、像素舰船海报放大版、图标设计板与 Dock；README 下载链接 / What's New / 项目结构 / Asset Studio 版本同步更新

    - --selftest 增加 Chapter I 战斗截图导出（/tmp/sfss_readme_shots/ch1_boss.bmp），仅自检路径，不影响正常游玩

    - 版本号：开始页 Ver 1.2.28 → 1.2.29；SAVE_GAME_VERSION 10228 → 10229（仅显示，SAVE_FORMAT_VERSION 不变，旧存档兼容）

    - 验证：make -Wall -Wextra 零警告；./shooter --selftest RESULT PASS；图标 .icns 10 个 rep 回读通过；macOS squircle alpha bbox = (100,100,924,924)；发布包 Huntress: Echoes from the Well ver1.2.29.app + .zip

----------------------------------------------------------------

  Ver 1.2.29 (补充) | 2026-11-18 | Windows 构建指南 + Windows 图标
    - 官方发布仍只提供 macOS .app；新增 docs/BUILD_WINDOWS.md：MSYS2 UCRT64 + SDL2 编译、窗口/控制台双构建、Huntress.ico 嵌入、SDL2.dll/voice/ 打包、便携存档 .bat、--selftest 验收、MSVC 移植注意与 AI-agent checklist

    - 新增 art/icon/huntress/Huntress.ico（16–256 共 7 个尺寸）；README 平台说明 / 下载区 / 编译区 / 项目结构 / 图标说明同步补充 Windows 入口

    - 未改游戏源码、存档格式、版本号或已发布 v1.2.29 安装包；本次仅文档与 Windows 图标资产，推送 main

----------------------------------------------------------------

  Ver 1.2.30 | 2026-12-08 | 发布：Aggregatrix 关底 Boss 重制 + 全屏研究室 + 自动充能 / 半心 HUD
    - 第二章关底 Boss 采用素材工坊方案 2「消化母体」：主体小心脏（竖瞳 + 动脉），正面六边形细胞膜大盾（细胞核 / 血管 / 外缘绒毛 / 呼吸波），盾外 2 枚卵形游离盾；半血有丝分裂 2 → 4 枚，四盾按对角线成对、各自节奏

    - 游离盾狙击：3 秒浅红扫描线跟随 → 锁定后 1 秒闪烁加速 → 1 秒熔融激光射向最后锁定点；一阶段 A/B 两盾扫描/锁定/激光各错开 0.5 秒（restTimer 60/90），二阶段每盾激光间隔 5~7 秒随机（300+hash01()*120 帧），玩家可提前离开锁定点

    - 主体弹幕三种循环（盾面细胞喷发 / 核心瞄准齐射 / 环心不规则爆发，含随机缺发与慢速重弹），一阶段密度下调 10%（density 0.90），二阶段数量 ×0.55、间隔 ×~1.6；半血分裂 90 帧无敌并清空弹幕

    - 取消 Boss 战普通棱形敌人刷新；Boss 战玩家活动边界收缩到机头 x=470（能量帘提示）；命中改为透视反变换后的六边形盾面 + 核心圆，绘制/命中/瞄准/脉冲判定共用同一组常数（k=0.20 / hcomp=0.82 / SHIELD_CX=590）

    - 主盾透视方向修正为「右侧靠核心更近更大、左侧朝玩家更远更小」，盾面法线朝向玩家；投影 s=1/(1-u*k)、命中反变换 u=q/(1+q*k)，六边形与游离盾轨道/本体一起按同一朝向变形

    - 中央研究室扩成全屏球形大厅：800x600 整个画布都是球形大厅内部（巨型环形观景穹顶 / 14 道放射窗棂 / 30 盏逐段点亮窗框灯 / 透视椭圆地板），左右气闸门框与地面设备最终按反馈全部移除，只保留中央基座、全息光柱与房间正中的暗夜精灵原型机

    - 击败演出重做为 240 帧分阶段：盾面细胞按各自延迟撕裂/旋转/飞散 → 4 枚游离盾依次爆裂 → 核心 140 帧塌缩（全屏白闪 + 三重冲击环）→ 余烬压暗衔接结局；新增屏幕震动（shakeTimer/X/Y 入档）与 sndAggregatrixCollapse 低频塌缩音效

    - 能量条重做：白色能量条移除命中/击杀充能，改为 900 帧（15 秒）自动充满并自动进入三炮，三炮 15 秒后 1 秒淡出再充能；绿色 Pulse 解锁后 300 帧（5 秒）自动充满，命中不再充能，释放清空后重新计时；门禁段与技能球吸收流程保持原逻辑

    - Pulse 释放回血由 +1 HP 改为 +0.5 HP；Ch2 血量由 int 改为 double（敌方子弹/激光伤害仍为 1.0 HP），HUD 爱心支持半颗心（左半边点亮），SaveMeta.playerHP 同步支持 4.5 这类显示

    - UI 同步：NightElf 技能卡 WHITE ENERGY / TRIPLE FIRE 与 Pulse 教学改为自动充能说明；Pulse 回血文案改为 0.5 HP；TEST 菜单末项 WARDEN BOSS → AGGREGATRIX BOSS；Ch1 屏幕震动不再在第二章渲染路径生效，修复研究室 QA 截图被 gameOver 背景劫持的问题

    - 存档：SAVE_FORMAT_VERSION 1 → 4（Aggregatrix 游离盾/计时、击败震动、Ch2 血量 double），SAVE_GAME_VERSION 10229 → 10230，游戏内 Ver 1.2.30；v1.2.29 及此前开发版存档不兼容

    - 节点与自检：--mknodes 34 个节点（n31-n34 Aggregatrix 登场/战斗/分裂/击破）重新生成 34 ok / 0 failed；--selftest 新增一阶段 0.5 秒错开、激光命中/打空、半血四盾、白光 900 帧/绿光 300 帧充能、Pulse 回血 0.5 HP、半心 HUD 等断言

    - 素材工坊 v0.2.6：ch2.boss.aggregatrix（7 状态 × 20 帧 + 真实研究室场景）、全屏研究室预览、新音效 audio.sfx.agg_scan / agg_lock / agg_laser / agg_split / agg_collapse（SFX 52→57、音频 57→62、素材 110→115）；HUD 绿/白能量条与爱心血量描述/半心预览同步

    - 验证：make 零警告；./shooter --selftest RESULT PASS；./shooter --mknodes 34 ok / 0 failed；工坊 --verify-all 111 项、audiopreview 62 项、后端 unittest 13 项、无头画廊 UI 冒烟 129/129（115 张素材）

    - 发布包：`v2.0.0/Release Version/Huntress: Echoes from the Well ver1.2.30.app` + `Huntress: Echoes from the Well ver1.2.30.zip`
      （GitHub Release：https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.2.30；
      zip SHA-256：cf085f5d655851b8c488794b7d7bc334eacbc628e696c375faaa3c5187a6dbde）

----------------------------------------------------------------

  Ver 1.2.30 (补充) | 2026-12-08 | 发布后文档一致性巡检
    - story/游戏实际台本/narration_scripts_flow_analysis.txt 标记为 v1.2.28 历史归档，并追加「八、v1.2.30 现状补记」：Aggregatrix 500 HP / 六边盾 / 2→4 游离盾 / 扫描锁定激光 / 全屏研究室 / 自动充能 / 0.5 HP 半心 / 存档 v4

    - tools/voice_pipeline.py 与 tools/voice_script.json 按当前 game.h 重新 collect：结局旁白由 “The Warden falls.” 改为 “Aggregatrix falls.”，补齐新 Boss 台词中文；翻译覆盖 102/102。voice/ 目录 WAV/manifest 为本地生成资源，未重新生成（发布包仍为旧配音，缺失行会回退到合成音效）

    - tools/asset_studio/SPEC.md 顶部增加历史说明：第 1–17 节为历史设计发现，旧 Warden / 旧 HP / 旧能量规则已被 v1.2.30 取代，当前同步见第 18 节

    - 仅文档与语音脚本改动，未改游戏代码/存档格式，不触发新版本发布；GitHub Release v1.2.30 保持为当前版本


----------------------------------------------------------------

  Ver 1.2.30 (补充 3) | 2026-12-08 | App 图标满幅修正（只更新 Release 附件，不升版本）
    - 第一次尝试：把 icns 内容区从 824 放大到 1024（透明圆角）。下载后仍有灰边——排查发现 macOS 26/27 会对**带透明画布**的旧式 `icns` 套一个浅灰默认底板，并把图标缩进底板中间，透明圆角反而被判定为 legacy 图标

    - 最终修正：`Huntress.icns` 改为从**不透明 1024×1024 原图**（`huntress_icon_1024.png`，alpha 全 255）打包；macOS 自己套用圆角 App 图标容器，图像直接占满，不再出现灰色底板

    - 重新生成 `Huntress.icns`（10 rep）；`Huntress.ico` / 预览图 / Dock 预览改用系统实际渲染结果（`NSWorkspace` 取 App 图标）；`dock_preview.py` 新增 `--pre-rendered`，`_pipeline/huntress_icon_mac.png` 改为 icns 使用的原图

    - 只替换 `v2.0.0/Release Version/Huntress: Echoes from the Well ver1.2.30.app` 的图标并重新签名/打包，GitHub Release v1.2.30 的 zip 附件原地替换；无新 tag、无新版本、游戏代码/存档/版本号均未变

    - 最终 zip：24,508,774 bytes，SHA-256 cf085f5d655851b8c488794b7d7bc334eacbc628e696c375faaa3c5187a6dbde（GitHub Release assets 已回读校验）

    - 验证：用 NSWorkspace 对「从发布 zip 解压出的 App」取图标，深色画面横向覆盖 100–923 px（旧透明方案仅 232–791 px），确认不再缩进灰色底板；codesign 通过、包内 `--selftest` PASS


----------------------------------------------------------------

  Ver 1.2.31 (开发中，未单独发布；Ch2 内容随 1.3.1 发布) | 2026-12-09 | 第二章僚机 + 井种结尾过场（Ch2）
    - 第二章关底新增僚机 Ch2Wingman：获得暗夜精灵后布丽莎驾驶教练机（雨燕）在玩家左后方编队；每 300 帧（5 秒）一次循环——锁定 Aggregatrix 核心 1.5 秒 → 发射 0.5 秒激光 → 归位冷却；激光纯演出、不调用任何伤害接口（Boss 血量零变化），带锁定准星收束、命中星芒、尾烟/补丁火花；首次锁定有 Bryssa/Ally 台词；`wingman.visit` 已入档，读档后循环继续

    - 第二章结尾过场 Ch2EndingCutscene（C2_ENDING，2280 帧 ≈ 38 秒，8 个阶段）：Aggregatrix 击破后实验室余震/红灯/穹顶破口 → 爆炸中心缓慢出现极小黑洞（暖色引力辉光/吸积盘/光子环/透镜光弧/螺旋吸积流）→ 玛莎全推力向左逃、与吸力拉扯（可按住 A/SPACE 加强演出，不会失败）→ 布丽莎教练机被拖住、26 条电影式字幕道别（液压坏/弹射座椅早拆了/通讯设备在井心/铃铛/“Fly, 21395”）→ 慢镜头被吞入视界（机体拉长残影 + 银铃 + 心跳 + Ally 接管）→ 吸力衰减、黑洞瞬间收缩消失（白闪 + 三重冲击环）→ 原地留下大功率通讯设备（双碟天线/状态灯/磁锁绿色弧线回收）→ 淡出接旁白

    - 过场表现力：`composeWarp()` 引力透镜后处理（逐 4px 行带横向剪切 + 屏幕震动）；暗夜精灵通过离屏纹理水平翻转绘制为机头朝左、尾焰朝右 + 加色光晕、速度线；碎片玻璃/金属/线缆三类受引力旋入、拖尾限长；电影黑边 + 地点/状态/章节/时间码 + 说话人彩色字幕（MARTHA 白绿 / BRYSSA 暖金 / ALLY 冰蓝）

    - 新音效（纯代码合成）：sndWingmanLock / sndWingmanLaser / sndGravityBirth / sndGravityPulse / sndGravityStrain / sndHeartbeat / sndBell / sndBlackHoleCollapse / sndCommsBeam / sndAlarmPulse

    - 同批上马的第三章粗略版 Ch3GlassPalace（1952 行，3×3 镜宫迷宫 + 三锁门 + Carceratrix）已被 **1.3.0 的东方神殿 1:1 重制整体取代**；其记录与版本沿革移到 1.3.0 条目，这里不再保留实现细节

    - 第四章粗略版 Ch4Nest（2142 行，含两轮视觉强化：三段视差背景/五 Boss 放大/发光弹幕/暗角扫描线/井壳玻璃球与黑洞吸积环；保留至 1.3.1，不属 Ch3 重制范围）：纵版射击三段巢穴（喉咙/教堂/核心门）；Fornax/Chorus/Portcullis 三个机制中 Boss + 3 个 CHECKPOINT（自动回满 + AUTO 存档请求）；Proliferatrix 打到 1/3 血逃走（不可击杀）；井壳黑洞 Boss（4 潮汐环 → 接缝 → 玻璃碎裂）；布丽莎救援过场；90 秒限时逃亡；玩家死亡内部回检查点

    - Game 接线（Ch3 部分为当时粗略版集成记录，1.3.0 已重写；Ch2/Ch4 部分保留）：新增 `chapterMode()`（0=Ch1 透视 / 1=Ch2 侧滚 / 2=Ch3 俯视 / 3=Ch4 纵版）；`C2_ENDING` 追加在 Ch2Flow 末尾（旧 0..7 数值不变）；Ch2/Ch3/Ch4 共用 `updateMissionCompleteMenu()`（结算边沿改用成员变量，读档/旁白结束不误触发；第四章结算返回主菜单、不再解锁 Ch5 占位）；章节标题 Ch3 THE GLASS PALACE / Ch4 THE NEST；第三、四章开场/收束旁白补全

    - 隐藏 TEST 模式（--test）新增：第一~四章可直接进入；Ch2 子菜单新增 ENDING CUTSCENE 直达；Ch3 子菜单 FROM START / BOSS FIGHT；Ch4 子菜单 FROM START / BOSS 1 / ESCAPE —— 方便人工验收新内容

    - 存档 SAVE_FORMAT_VERSION 4 → 6：新增 wingman / endingCutscene / ch3Scene / ch4Scene / ch3EpilogueStarted / ch4EpilogueStarted；过场中可暂停存档并回到同一帧（字幕与轨迹全部由 timer 推导）；v1.2.30 及更早存档不兼容

    - 自检：`--selftest` 新增僚机参战/激光 0.5 秒/零伤害/5 秒节奏、击破进入过场、过场中段整机存档往返、通讯设备生成、过场→旁白→结算；第三/四章章节启动/整机存档往返/Boss 通关/收束旁白/结算、Ch3→Ch4 与 Ch4→主菜单的结算跳转；仍 RESULT PASS

    - 模块独立测试：`tests/ch3_smoke.cpp` 与 `tests/ch4_smoke.cpp`（SDL dummy 无头；脚本化通关 / 存档字节级往返 / 各阶段 draw 不崩）；Ch4 额外校验恰好 3 次检查点自动存档请求

    - 文档：`docs/CH3_CH4_ROUGH_PLAN.md`（模块合同与验收标准）、`docs/CH2_ENDING_CUTSCENE.md`（时间轴/台词表/画面细节/QA 说明）

    - 备注：本轮为开发中版本、未单独发布（Ch2 内容随 1.3.1 发布；Ch3 重制见 1.3.0/1.3.1）；未升 SAVE_GAME_VERSION（仍 10230）；未更新 voice/ 语音资源（新台词/旁白缺 WAV 时自动回退合成电报音）

----------------------------------------------------------------

  Ver 1.2.31 (补充) | 2026-12-09 | 第二章结尾过场电影化重制（视觉 / 配乐 / 台词节奏）
    - 时间轴重制：过场从 2280 帧（38 秒）扩展到 **4520 帧（75.3 秒）**、7 个段落（AFTERMATH / BIRTH / STRUGGLE / SACRIFICE / COLLAPSE / RETRIEVE / FADE）；新增 `T_ATTACH`（磁锁接合）事件；全部演出仍由 `timer` 推导，读档无缝续播

    - 视觉管线重构：过场先画到 **1600×1200 世界画布**，再由 `Ch2EndFX::composeCamera` 做 800×600 虚拟镜头裁切（1.0–1.55 推拉/焦点摇移/震动），接着 `warpLens` 2D 引力透镜 → 辉光/色差/调色/暗角/胶片颗粒/径向模糊 → 黑边与字幕；字幕与 HUD 不参与变形

    - 分镜表：余震极缓推近 → 井种诞生推向黑洞 → 拉扯段缓拉再推近 → 牺牲段硬切近景并随坠落推入 → 坍缩硬切宽景 + 内爆短促推镜 → 回收从两台载机往后上方缓推 → 收束极缓推近；叠加手持呼吸感

    - 场景重做：穹顶主肋/玻璃分格与反光带/左上巨大破口（星云、悬垂碎玻璃、灼热断面）/放射裂纹/中景断裂检修廊桥/垂落电缆与破灯架/旋转红色警示光柱/破口漏下冷色体积光/两层地面残火（火舌、白热核心、黑烟、火星）/破口持续掉落碎片/碎玻璃反光/近景断台与栏杆剪影

    - 黑洞重做：吸积盘前后分绘 + 多普勒增亮 + 湍流热结、纯黑事件视界 + 光子环、爱因斯坦环碎弧、螺旋坠落物质流、诞生闪光、跨视界白热环；坍缩段悬停颤抖 → 最后 8 帧瞬间收缩 → 内爆三重扩张冲击环 + 径向模糊

    - 飞船重做：暗夜精灵外轮廓柔光 + 暖/冷双色边缘光 + 分层尾焰与电离火花 + 全推力速度线/能量环；失去后座舱里银铃闪一次银光。教练机被拖拽横滚/黑烟/故障灯/火花、坠落末段多层残影 + 白热拖尾

    - 通讯阵列重做：整体 1.35 倍放大、双碟天线/金色识别条/散热鳍片/顶端信标/三颗状态灯（冰蓝→接合后常绿）、冷色光柱 + 地面光池、磁锁绿色能量弧、接合冲击波；`COMMS ARRAY SECURED` 电影化提示

    - 台词节奏重制：26 条旧台词 → **28 条新台词**（按"可读性"逐条配速，`Cue` 增加 `rate/hold`：打字速度 1.2–2.4 字/帧 + 打完停留 26–120 帧，淡出对齐下一条）；全片约 20 秒无字幕，最重要的两段静默落在跨视界（3048–3130）与内爆（3405–3660）；新增 `docs/CH2_CUTSCENE_SCRIPT_DRAFT.md`（28 条台词中英对照、表演/潜台词分析、节奏表、设定风险清单）

    - 专属配乐与音效：新增 `ch2/ch2_cutscene_audio.h`（`Ch2CutsceneAudio`，自包含 DSP，44.1kHz 单声道，music/sfx 双总线，时间轴 4520 帧，零音频文件）；配乐为 C# 小调/大调 60 BPM 数据驱动乐谱（长音 → 脉冲 → 弦乐固定音型 + 布莱萨动机 → 慢镜头挽歌 → 3060 全停只剩银铃/心跳 → 坍缩不协和簇 + 反向膨胀 → 内爆低频下潜 → 温暖回收 → 终和弦淡出），另含火焰/推进器/重力嗡鸣/警铃/风噪环境音与 20+ 种时间轴音效；`audio.h` 新增 `MUSIC_CUTSCENE` 模式、`setCutsceneMusic/setCutsceneFrame`（读档 seek 对齐、暂停冻结时钟）与整体混音

    - 后处理库：新增 `ch2/ch2_ending_fx.h`（namespace `Ch2EndFX`，850 行，纯 SDL2）：`composeCamera` / `warpLens` / `bloom` / `chromatic` / `radialBlur` / `vignette` / `grain` / `letterbox` / `streak` / `glowDisc`；缓存纹理按渲染器复用，逐帧零分配

    - 开发工具：`./shooter --cutscene-qa [outdir] [frames]`（关键节拍/区间/列表截图，打印 warp/半径/碎片数，便于审片）；`./shooter --cutscene-audio /tmp/cutscene.wav`（把实际混音离线渲染成 75.33 秒 WAV 供审听/频谱复核，实测峰值 0.52、无削顶）

    - 结局旁白重写 5 页：修正"教练机/通讯阵列/银铃"的叙述（"The trainer was gone." / 阵列"was still there. Intact." / "The silver bell under her seat stayed silent all the way back."）

    - 图片资产：`art/readme/v1.2.31/ch2_ending_{birth,struggle,sacrifice,collapse,retrieve}.png` 全部从新过场重新截取

    - 自检：`--selftest` RESULT PASS（含过场中段整机存档往返、设备生成、交接旁白、结局结算）；音频巡检新增 `mode=cutscene` 能量/峰值检查

    - BUGFIX: 旧 `composeWarp()` 在逐行/逐列剪切时于透镜中心产生断缝与"双黑洞"重影 → 改用差速旋转透镜（中心位移为 0、向外先增后减），并交由 `Ch2EndFX::warpLens` 统一处理安全边

    - BUGFIX: "失去的瞬间"黑场按绘制顺序盖住了 `BRYSSA!` 字幕 → 调整 overlay 顺序为 压暗 → 字幕/提示 → 白闪 → 淡出

    - BUGFIX: 地板反光用逐行矩形绘制、对比过高时呈"橙色鸡蛋/硬边光斑" → 改为逐行 1px 柔和椭圆光斑并整体压暗

    - 备注：本轮为开发中版本、未单独发布（Ch2 内容随 1.3.1 发布）；存档格式不变（仍 `SAVE_FORMAT_VERSION 6` / `SAVE_GAME_VERSION 10230`）；未生成新台词语音（过场按字幕演出，`voice/` 保持旧资源；后续可用 `tools/voice_pipeline.py` 扩展生成）

----------------------------------------------------------------

  Ver 1.2.31 (补充 2) | 2026-12-09 | 结尾过场第二轮打磨（镜头光斑 / 灾难细节 / VO 可行性验证）
    - 过场新增变形宽银幕横向镜头光斑（井种诞生 / 跨视界 / 内爆三处，随事件淡入淡出）；牺牲段新增向视界汇聚的吸积细线；教练机被吞入时的白热描边加粗提亮

    - 余震段新增天花板破损灯具持续掉落的火花（0–1400 帧）；背景新增右上角悬垂的断裂廊桥段剪影（含断口线缆），强化灾难纵深；穹顶窗棂加密并提高剪影/冷边对比、玻璃反光带略增强

    - 验证配音（VO）可行性后决定维持"无线电字幕"演出：edge-tts 实测 28 条台词自然语速英文约 97 秒、中文约 100 秒，超过 75.3 秒过场长度，加速 30% 也无法留出呼吸间隙；结论与后续方案写入 `docs/CH2_ENDING_CUTSCENE.md` 与剧本草案 R6

    - 性能与回归：双重画布渲染每帧约 13 ms（含截图回读/BMP 写出，Metal 后端）；clean build 零错误、`--selftest` RESULT PASS、过场音频混音峰值 0.52 无削顶、全序列 452 帧亮度扫描无异常空帧

----------------------------------------------------------------

  Ver 1.2.31 (补充 3) | 2026-12-09 | 结尾过场第三轮：ENTER 手动推进 / 无缝循环 BGM + 音效分离 / Boss 爆炸衔接与实验室连续性
    - 交互重制：台词改为**每句按 ENTER 才进入下一句**。故事时间 `timer` 在每句打字完成 +8 帧后冻结并显示闪烁 `▼ ENTER`，玩家按键才继续；新增实时动画时钟 `animFrame`（火焰/烟/余烬/尘埃/手持镜头/闪烁在等待中继续），台词打字时按 ENTER 可立即显示整句；等待期间 BGM 继续循环、音效不触发（动画事件未发生）

    - BGM 重写为**可无缝循环**的 32 秒乐段：60 BPM、8 小节 C# 小调（G#m→C#m 终止式回到循环点）、9 个音乐层按 6 个场景（余震/井种/拉扯/牺牲/坍缩/回收）平滑交叉淡化；纯代码加法合成 + 慢起音 pad + 双失谐 + 合唱 + Schroeder 混响，32s 接缝实测无爆音；BGM 时钟独立于过场时间轴（`--selftest` 验证等待台词时 BGM 继续）

    - 音效与 BGM 彻底分离：删除原先把音乐/音效都绑在 4520 帧谱表上的双总线引擎；音效全部改为过场 `update()` 在动画事件帧调用 `AudioEngine::snd*`（新增 `sndCutsceneBlast/sndGlassBlowout/sndMetalGroan/sndDebrisRain/sndGravityRiser/sndHullCrack/sndImplosion/sndMagLock/sndSignalLock/sndFireCrackle/sndThrusterBurst`），时间轴暂停时自然安静，事件发生时精确发声

    - 音频设备升级为**立体声输出**（其余系统居中双单声道；过场 BGM 有真实左右失谐/混响声场），`audio.h` 内部单声道混音 + 过场 L/R 总线合并 + 双层软限幅；离线 WAV 改为立体声（循环 BGM + 关键事件音效）；自检阈值与 block 尺寸同步为立体声

    - Boss 爆炸 → 过场衔接：击败演出在 `deathTimer>=140`（核心塌缩白闪）时立即切进过场，不再等死亡演出末尾的压暗；过场第一帧 `flashAlpha=255` 延续白闪，开场镜头改为与 Boss 战同机位 **1.00x / (400,300)**，剪辑点被闪光吃掉

    - 场景连续性：过场背景改为**直接复用 Boss 战的 `Ch2LabScene`**（viewport 画进世界画布中央 800×600，与 Boss 战同一房间/灯/地平线/中央基座），外围用同配色公式补齐；破坏层改为"当着玩家面发生"：开场冲击环 + Aggregatrix 六边形残片 + 高温碎屑 → 破口撕开/裂纹生长/掉落玻璃 → 应急红灯上线（34–94 帧）→ 残火点火（55 帧起）→ 调色由实验室冷蓝过渡到应急橙红；井种出现在 Boss 核心同一坐标，解释"实验室为什么变成这样"

    - 存档格式 v6→**v7**：`Ch2EndingCutscene::visit()` 末尾新增 `animFrame / waitingForEnter / ackedCue / prevEnter`；读档仍停在原来那句台词

    - 工具与文档：`--cutscene-qa`、`--selftest` 自动模拟 ENTER（可无人值守跑完整段），并新增"不按 ENTER 时时间轴冻结、按 ENTER 继续"回归用例；`tests/cutscene_audio_preview.cpp` 重写为 96 秒循环渲染 + 接缝/声场/电平分析（PASS）；重写 `docs/CH2_ENDING_CUTSCENE.md`，`CLAUDE.md` 脆弱点同步

    - 图片资产：`art/readme/v1.2.31/ch2_ending_{aftermath,birth,struggle,collapse,retrieve,transition}.png` 与 `ch2_ending_storyboard.png` 重新生成

    - 自检：clean build 零错误；`--selftest` RESULT PASS；`--cutscene-qa` 全帧 PASS；离线混音峰值 0.543 无削顶；BGM 循环接缝样本跳变≈0

    - BUGFIX: `ArtFX::fillPoly` 面向 800×600 屏幕坐标、会把 y>616 的顶点裁掉，在 1600×1200 世界画布上导致下半屏碎片/废墟/前景剪影消失 → 新增画布安全版 `ch2end::fillPolyA`（过场全部多边形改用）

    - BUGFIX: 破口内的"玻璃裂纹"原先画在破口填黑之后，看起来像裂缝悬在洞里 → 改为先画裂纹再用破口填黑覆盖内部

    - BUGFIX: 前景电缆/观测台/护栏按画布坐标绘制（canvas y 1000+）永远在镜头外 → 改为 `CY()` 世界坐标映射到可见底部区域

----------------------------------------------------------------

  Ver 1.2.31 (补充 4) | 2026-12-15 | 第二章结尾过场纯画面重制 + 第三章开场承接解释
    - 过场改为**纯画面叙事、自动播放**：删除全部 28 条台词与字幕（`Cue`/`cueTable`/`drawSubtitle`）、画面文字（顶部段落条/时间码 `T+mm:ss:ff`/`▼ ENTER`/全推力提示）与 ENTER 手动推进；`update()` 忽略输入，时间轴只由 `timer` 推进；`drawOverlay()` 仅保留电影黑边/黑暗幕/白闪/淡出；总长 4680 帧 = 78.0 秒（原 4520 帧 / 75.3 秒）；`--test` Option 6 改为 `begin(332,294,420,336)`

    - 新时间轴 12 叙事节拍：`T_RELIEF 150 / T_SILENCE 450 / T_ANOMALY 690 / T_HOLE 1160 / T_ESCAPE 1620 / T_TETHER 1870 / T_SNAP 2150 / T_LOSS 2460 / T_SINK 2980 / T_COLLAPSE 3300 / T_IMPLODE 3540 / T_RETRIEVE 3840 / T_ATTACH 4020 / T_FADE 4440 / T_DONE 4680`；朝向翻转 `T_TURN_OUT 1410 / T_TURN_BACK 2180 / T_TURN_LEAVE 4100`；构图锚点 `HOLE_X/Y=720/295`（= Boss 核心）、`ARR_X/Y=600/272`（回收基座）

    - 分段重写：余波（继承 Boss 白闪）→ **假胜利**（阵列亮绿 + 绿色扫描环 + 暖白晨光/整体提亮；两机闪灯、教练机摇翼两下、长机回应摇翼；银铃第一次轻响 + 座舱银光；镜头 345–425 推到 1.36–1.42）→ **寂静**（BGM 静，只剩 3 个极轻音效）→ **异常渐起**（绿灯闪烁/阵列冒火花/尘埃碎片浮起/灯光失稳/地板与穹顶裂纹/针尖黑洞 = 黑色暗核 + 白金光环 + 透镜弯折）→ **黑洞成形**（事件视界/背面与前景吸积盘/光子环/多普勒亮弧；穹顶破口 1120 起、残火 1210–1410、红灯/光柱/烟；两机掉头）→ **外逃**（1700 教练机熄火咳嗽两下 + 黑烟；1870 放拖缆短暂拉回；2030 起绷紧；2150 缆断、教练机被拖回；2280 回正、2296–2392 面对长机摇翼两下；2332–2388 告别闪灯；2382 最后一次喷焰把长机推开，非爆炸）→ **失去**（慢镜头螺旋坠落、机体拉长、末段缩小沉入黑盘；2980 跨视界白闪 165 + 银铃 + 心跳；黑幕 `T_SINK+8..+176` alpha 178，其上重绘洞环与长机座舱银光）→ **坍缩**（3300 起收缩，3540 内爆白闪 + 三重冲击环/射线/径向模糊；阵列原地完好）→ **归航**（长机折返、阵列沿弧线飞向机腹、4020 磁锁接合/绿灯；4100 掉头带阵列离场）→ **淡出** → `C2_ENDED` 黑底 + MISSION COMPLETE

    - 黑洞**分层遮挡**与**去橙**：`drawHolePass(r, nearPass)` 拆 far（外晕/背面盘/透镜弧/吸积流，在教练机之前）与 near（事件视界/前景盘/光子环/吞没闪光/冲击环，在教练机之后）；`drawWorldActors` 顺序固定为 `shards → anomalyAmbient → victoryFx → holeFar → array → retrievalFx → tether → trainer → holeNear → ship → foreground`，教练机真正被黑盘遮挡；黑洞段整屏调色改冷蓝紫（不再整屏染橙），针尖先立黑核再画白金光环，暖色只留给黑盘白环/火点/边缘光

    - 结局交接与 Ch3 开场：删除 `startCh2Epilogue()`，`C2_ENDING` 播完直接 `enterCh2Flow(C2_ENDED)` → `updateCh2Ended` 直接进 MISSION COMPLETE（无旁白阻塞）；`C2_ENDED` 保持黑底只叠 MISSION COMPLETE 面板；`ch2EpilogueStarted` 保留原名作"过场已交接"标记；原 Ch2 5 页解释（井种闭合/阵列完好/独自归航/银铃沉默/任务完成）整体并入 `startChapterNarration()` 的 `case 2` → **第三章开场 12 页**（标题 + 7 页 Ch2 回顾/结果 + 4 页 Ch3 起点；P07 最终为 `The well closed.\nWhen it was gone, the array\nwas still there. Intact.`），与 `docs/CH3_OPENING_NARRATION_DRAFT.md` 逐字对齐

    - 音频 8 场景：`ch2_cutscene_audio.h` 由 6 场景扩为 **8 场景**（0 假胜利 / 1 寂静 / 2 异常 / 3 黑洞成形 / 4 外逃 / 5 失去 / 6 坍缩 / 7 归航），保持 32 秒无缝循环 / 60 BPM / C# 小调 / 9 层配器 / 立体声 + Schroeder 混响；场景交叉淡化时间常数收紧到 0.30s；`getMusicScene()` 对应 0..7（0–150、450–690、2980–3180、4440–4680 复用 1）；音效事件表 92 精确帧 / 106 调用 + 9 条周期规则（含 242/2980 两次银铃、2980/3020/3090 三声心跳、1700/1706 熄火、2382 喷焰推开）；`audio.h::renderCutsceneToWav` 与 `main.cpp --cutscene-audio` 改为 `T_DONE = 4680` 帧 / 78.0s；`audio.h` 自检 `mode=cutscene` 改为逐 8 场景预热巡检

    - QA 与自检更新：`--cutscene-qa` 默认 62 个新节拍（覆盖 0..4660）、不再模拟 ENTER、截图前清零震动；`--selftest` 过场断言改为自动播放（无输入推进）/中段存档往返/`bellRung`/`collapseEventDone`/`deviceRevealed`/`deviceAttached`/直接交接 `C2_ENDED` 无 Ch2 旁白/直接进 MISSION COMPLETE/Ch3 开场含 `Aggregatrix` + `black hole` + `Bryssa wakes`

    - 存档兼容：`SAVE_FORMAT_VERSION = 7`、`SAVE_GAME_VERSION = 10231` 不变；`visit()` 字段顺序与 v1.2.31.1 完全一致（`animFrame/waitingForEnter/ackedCue/prevEnter` 保留为 v7 兼容槽位，waiting 恒 false、ackedCue 恒 -1）；旧 v7 过场中段存档可读但节拍按新时间轴错位（不建议读取）；`save_system.h` v7 注释同步为"结尾过场兼容槽位（自动播放后保留）/动画帧等状态"

    - 文档与工具同步：重写 `docs/CH2_ENDING_CUTSCENE.md`（新时间轴/分镜/黑洞遮挡/8 场景音频/存档/QA/README 用图）；`docs/CH2_CUTSCENE_SCRIPT_DRAFT.md` 顶部标 **SUPERSEDED**（保留作叙事参考）；`docs/CH3_OPENING_NARRATION_DRAFT.md` 改为已采纳版（12 页逐字一致 + 语音现状 + 连续性风险）；`docs/CH3_CH4_ROUGH_PLAN.md` 加衔接说明；`CLAUDE.md` 命令/当前焦点/已知脆弱点/文件表/语音现状同步；`tools/voice_pipeline.py` 移除 `startCh2Epilogue` 死块并补 Ch3 12 页（及 Ch4/Ch5 开场、3 条僚机对话）中文映射，提取 112 条 / ZH 覆盖 100%（未运行 generate，未改 WAV/manifest）；`art/readme/v1.2.31/` 过场图重新生成为 11 张节拍图 + storyboard（旧 `enter_wait`/`transition` 删除）；README 未同步

    - 验证：当前源码 clean build（clang++ 临时输出 `/tmp/shooter_docs_check`）零错误；`--selftest` **RESULT: PASS**（exit 0，68 项 `: PASS` + 音频 `limiter=PASS`，0 FAIL）；`--cutscene-qa` 默认 62 帧 **PASS**；`--cutscene-audio` 78.00s / 4680 帧、peak **0.546**、RMS **0.0491**、`|v|>=0.9` 样本 0、削顶 0、静默 421 帧；`tests/cutscene_audio_preview.cpp` **PASS**（纯 BGM peak 0.292、全局相关 0.928、音乐段 RMS 0.0386–0.0759、寂静段 0.00013–0.00047、最大采样跳变 0.0201、8 场景 32s 循环接缝通过）；`audio.h` 自检 8 场景 rms = 0.0314 / 0.0001 / 0.0467 / 0.0619 / 0.0379 / 0.0274 / 0.0435 / 0.0325

    - BUGFIX: 过场结束由 `C2_ENDED` 重绘明亮实验室，造成"黑场 → 亮实验室"一帧闪切 → `C2_ENDED` 保持黑底，只叠 MISSION COMPLETE 面板

    - BUGFIX: 旧过场教练机叠在黑洞上淡出、不像被吞 → 黑洞拆 far/near 两遍绘制，near 在教练机之后，并配合末段缩小沉入黑盘与跨视界遮挡

    - BUGFIX: 旧过场黑洞段整屏染橙、针尖像"橙色光球" → 黑洞段调色改冷蓝紫，针尖先立黑核再画白金光环，暖色只留火光/边缘光

    - 备注：开发中版本、未单独发布（Ch2 内容随 1.3.1 发布；Ch3 开场 12 页旁白逐字保留至 1.3.0/1.3.1，见 1.3.0 条目）；`Ch3/Ch4` 模块、Boss 战、Ch1、`ch2_ending_fx.h`（API 未变）、`ch2_boss.h` 未改；未重生成 `voice/` WAV；`README.md` 未更新；Ch3 结尾 vs Ch4 开场的既有矛盾未动（已记入文档风险）

----------------------------------------------------------------

  Ver 1.3.0 (开发里程碑，未单独发布；随 1.3.1 发布) | 2026-12-15 | 第三章《镜宫》重制：ALttP 东方神殿 1:1 + 棱镜炮 + 镜之布莱萨（Ch3）
    - 历史沿革（1.2.31 的 Ch3 粗略版，已被本次重制整体取代）：第三章粗略版 Ch3GlassPalace（1952 行，含一轮视觉强化）：垂直俯视 3×3 镜宫迷宫；Bryssa 徒步 + 脉冲手枪；3 枚能量碎片（每枚 +1 HP + 全屏冲击波）；机关水晶/重力井/中央三锁门；Carceratrix Boss（环形弹/瞄准三连/旋转激光，Shift 护罩吸收 → 松开反击）；宫殿瓦解结尾；全部状态可存档。1.3.0 起替换为下方 21 间房东方神殿 1:1 重制；旧 1952 行 `ch3/ch3_glass_palace.h` API、三锁门、Carceratrix 均为历史（旧合同见 `docs/CH3_CH4_ROUGH_PLAN.md` 顶部说明）

    - 章节整体重制：旧 3×3 镜宫迷宫 + Carceratrix 替换为《塞尔达传说：众神的三角力量》第一迷宫 **Eastern Palace（东方神殿）1:1 复刻**——21 间房（1F 1A–1P 共 15 间，原作无 1I；2F 2A–2F 共 6 间，2F 为 Boss 房，由 `ch3_cinema.h` 电影化呈现）；27 对门/共享锁位；原版房间结构、敌人、机关（罐下开关/桥面暗砖/地砖陷阱/暗房/火盆/传送地砖/伏击封门/清场开门）、宝箱与钥匙一一对应；英文房名（THE THRESHOLD / GLASS BRIDGE / ROLLING GALLERY / HALL OF REFLECTION / PRISM STAIR / FIRST ECHO / CHART ROOM / HALL OF ECHOES / SILENT ROOM / COMPASS CHAMBER / DARK GALLERY / URN GALLERY / VAULT OF THE BIG KEY / CANDLELIT DARK / TREASURY OF LIGHT / UPPER LANDING / SENTINEL FLOOR / UPPER GALLERY / CRIMSON WATCH / LAST MIRROR / LOOKING-GLASS）为镜宫化命名

    - 钥匙 / 宝箱映射：2 把小钥匙（1M 东墙最上方罐 / 1O 持钥匙金镜卫）→ 2 扇小钥匙门（1C↔1L、1O↔2A）；大钥匙（1N 清场后踩中央地砖落箱）→ 1N↔1H 大钥匙门 + 1D 大宝箱；1C 100 卢比→能量触发碎片 0、1G 地图→碎片 1、1K 罗盘→碎片 2、1P 18 蓝卢比→碎片 3（**1.3.1 起 1G/1K 恢复为「地图+碎片 1」「罗盘+碎片 2」双奖励，见 1.3.1**）；1D 大宝箱→**棱镜炮 Prism Cannon**（原 Bow）；1M/1O 小钥匙保持原版；碎片为可选收集（+2 HP、清弹、眩晕、全屏脉冲、自动存档），不卡主线

    - 新关键道具 **棱镜炮 Prism Cannon**：按住 Shift 以 2D Z-target 方式锁定最近有效目标（敌/镜分身/Boss；Bubble 不可锁；带朝向加权）；蓄力 **2.0 秒（120 帧）** 后开炮；普通敌人（含赤镜卫）一击必杀，落点 48px 内溅射 2 伤（可波及罐子/火盆/清弹）；**开炮击杀且 Shift 仍按住 → 22 帧后自动续锁下一目标**（HUD 显示 CHAIN LOCK、`chainCount` 计数）；目标存活（Boss 未死）则必须松开 Shift 再按；松开取消蓄力；赤镜卫基础弹免疫、仅棱镜炮可击破；Boss 每发 24 伤（5 发击破）；射程 560、开炮冷却 30 帧；锁定环/2.0s 进度条/光束/命中/链锁提示全套 HUD 与特效

    - 基础攻击保留旧版手感：Space 脉冲弹（12 帧冷却、±0.055 rad 交替抖动、1 伤、无锁定/无追踪、枪口 8px 可贴脸）；可打罐/火盆/普通敌人；Bubble 穿透、赤镜卫显示 IMMUNE；不参与锁定与连锁

    - 新最终 Boss **镜之布莱萨 Mirror Bryssa**（Bryssa 的镜中倒影，致敬 OoT 水之神殿 Dark Link）：2F 大镜前 4 句登场台词 + 100 帧从镜中走出演出（镜面泛光→步出）；120 HP、5 发棱镜炮（24/发）；三阶段（≤80、≤40）循环镜弹扇（3/5 发）/镜片环（10/12/14 发）/镜光扫射（预警 52/46/40 帧 → 76/84/92 帧扫射）；潜镜瞬移（480/360/300 帧，64 帧不可锁，按玩家镜像位闪现）；镜分身 ECHO（1/2 阶段 2/3 只、1 HP、可锁可击碎，Boss 潜镜时优先锁定）；受击僵直 24 帧、阶段转场 84 帧无敌；接触/激光 1 伤；死亡重开本战

    - 击破演出 + 19 秒过场：PH_DYING 120 帧（镜面裂纹扩散/暗影消散/白闪）→ PH_ENDING 1140 帧 = 19.0s（倒影消散 → 镜面清明 → 白线展开 → Martha 的手伸出 → Bryssa 伸手 → 镜面合拢/碎裂 → 白场 → 余晖 → 黑场；6 条字幕：Mirror Bryssa `You're still here.` / Bryssa `I'm still here.` / Mirror Bryssa `Then go... before the mirror remembers you.` / Martha `Bryssa! Can you see me?` / Bryssa `Martha.` / Martha `Take my hand!`）；`isFinished()` → 收束旁白 → MISSION COMPLETE

    - 收束旁白改 5 页并与第四章对齐：`The glass palace came apart / in a storm of mirrors.` / `At the center of the white line, / a hand reached through.` / `Martha's voice: "I've got you. Hold on."` / `Bryssa reached for the hand. / The mirror closed around her.` / `The signal had led Martha to her. / It was not enough.`——Ch3 为镜内视角（手/声相接、镜面合拢），Ch4 开场的「The comms array came home. / Bryssa did not.」仍成立（外部救援在 Ch4），解决既有 Ch3/Ch4 连续性矛盾；**Ch3 开场 12 页旁白未改**（`game.h::startChapterNarration` case 2 逐字一致，规范化 sha256 `d5e23242…d5d69`）

    - 美术与过场：新增 `ch3/ch3_art.h`（5678 行：20 间探索房 + 开场 Mirror Palace 场景、1A 断崖残台、1D 大镜台/6 罐/南侧镜骷髅、1N 三态（未清场眼纹→清场金锁→落箱）、1P 基座碎片、1O 火盆明暗+金镜卫、2B/2C 中性镜纹地砖（不预高亮正确/陷阱砖）、镜面/吊灯/马赛克/甲胄像/瓮/箱/碎片/机关等）、`ch3/ch3_paint.h`（1893 行共用调色板/画笔）、`ch3/ch3_cinema.h`（4637 行：2F 大镜与镜之布莱萨/镜分身/镜光扫射/转阶段标题卡 ECHO·SHADOW、120 帧击破、19s 过场、FINISHED 余晖）；黑玻璃/银/青紫/玫瑰金镜宫风格、冷暖反射与 CRT 合成

    - 音频：新增 `ch3/ch3_audio.h`（1203 行，`Ch3Music` 立体声无缝循环，5 场景：0 探索 / 1 Boss / 2 Boss 狂暴 / 3 过场 / 4 余晖）与 `audio.h` Ch3 总线（`setCh3Bgm/setCh3Scene`，与 Ch2/Ch1 BGM 互斥、菜单/暂停静音）；新增 **26 个 Ch3 音效**：sndPrismLock / sndPrismTick / sndPrismFire / sndPrismChain / sndPrismImpact / sndLockBreak / sndKey / sndBigKey / sndChest / sndCannonGet / sndItemFanfare / sndDoorUnlock / sndDoorDenied / sndPot / sndShard / sndShardPulse / sndMirrorShatter / sndMirrorRipple / sndDarkBryssaTalk / sndBossLaserCharge / sndBossLaser / sndBossTeleport / sndHeart / sndPlate / sndTorch / sndAmbush

    - 房间翻译与已知偏差（详见 `docs/CH3_EASTERN_PALACE_REFERENCE.md` §9）：1A 两侧门为断崖残台（不可通行）；1H↔1K 单向镜缝（1K→1H，1H 侧提示 ONE-WAY MIRROR）；1L 入口门保持可通行（不落闸）；1H 推块省略（阶梯/立柱替代）；1O 两出口改 W/E 门（E→1P、W→2A 小钥匙）；2A 从 E 门到达 + 阶梯；1C 滚球改横向两轨 + 巨球（保留躲避/巨球进安全区意图）；1D 上下层以 y=205/405 门抽象，6 罐 + 2 开关（西开 7+8、东开 9+10；1H E 405 / 1E W 405 保持开放以便下层回 1D，1D 侧仍需开关）；1N 大钥匙箱落在被 Bubbles 看守的中央砖（清场后踩砖才落）；2B 3 只镜卫 + 4 地砖（南=正确），2C 正确砖在西北（原作资料有歧义，采旧版攻略）；2B/2C 候选地砖统一中性外观、不预高亮，踩中才揭示；房间提示与封门提示改为「One of them opens the way. / One glyph is true.」「THE TRUE TILE/GLYPH OPENS THE WAY」；1M 暗房 + 东墙顶罐；2E 6 罐；1J 4 罐；Bubble 清场消散（1L 同）；原版 1D 8 罐→6 罐

    - 存档 / 集成：`SAVE_FORMAT_VERSION 7 → 8`（Ch3GlassPalace 全新存档布局；v7 及更早不兼容）、`SAVE_GAME_VERSION 10231 → 10300`、主菜单 `Ver 1.3.0 dev`（1.3.1 发布时提升为 `SAVE_GAME_VERSION 10301`、主菜单 `Ver 1.3.1`，存档格式仍 v9）；`game.h` 接入 `Ch3GlassPalace`、`getMusicScene()` 5 场景、5 页 `startCh3Epilogue()`、`--test` Ch3 子菜单 `FROM START / 2F - MIRROR BRYSSA / 1D - PRISM CANNON`；`--selftest` Ch3 段更新（开场 12 页含 Aggregatrix/black hole/Bryssa wakes、INTRO、1A 探索、整机存档往返、Boss 击破→过场帧 620 截图→收束旁白→MISSION COMPLETE→Ch4）

    - 测试与文档：`tests/ch3_smoke.cpp` 全量无头门禁 T0–T11（数据合同/开场/房间机关与锁钥/宝箱碎片/1D 大宝箱/死亡重生/棱镜炮/镜之布莱萨/镜分身连锁/存档往返/全流程 1A→FINISHED）；新增 `docs/CH3_EASTERN_PALACE_REFERENCE.md`（逐房原版对照 + 33 项偏差（D1–D33）+ 来源 URL）与 `docs/CH3_EASTERN_PALACE_REMAKE.md`（设计/操作/棱镜炮规则/Boss 阶段/过场/独立审计）；QA 截图 `art/readme/v1.3.1_ch3/`（1.3.0 里程碑时为 11 张精选 + 91 张实机帧/5 张 contact sheet；**1.3.1 美术+地图升级后扩充为 10 张精选 + 196 张实机帧/7 张 contact sheet，见 1.3.1**；目录现为最终 1.3.1 版本）

    - 验证：clean build 零错误；`./shooter --selftest` **RESULT PASS**（71 项 PASS，含 Ch3 整机流程与 5 场景音频）；`tests/ch3_smoke.cpp` **PASS**（1.3.0 里程碑 2830 passed / 0 failed；1.3.1 最终 3201 passed / 0 failed，见下）；`tests/ch3_qa.cpp` 截图巡检 **91 张，退出码 0**（1.3.0 里程碑；1.3.1 最终 196 张/180 断言，见下）；独立审计（几何/图 1182 项、行为 175+19 项）全绿；`--cutscene-qa` / `--cutscene-audio`（Ch2）回归通过；`--mknodes` 34 节点（Ch1/Ch2）保持不变

    - BUGFIX: 站在任何未开启/上锁门的触发区时 `tryDoors()` 对拒绝/冷却分支返回 true，`updateExplore()` 提前 return → 敌人/子弹/锁定/机关/拾取全部冻结（1J 封门时可把 Stalfos 卡在出生倒计时，射击与 Shift 全失效）→ 仅真正 `enterRoom` 后返回 true，拒绝/冷却/提示分支返回 false（2F `startBoss` 保留）

    - BUGFIX: 镜之布莱萨阶段转场（84 帧）/受击僵直（24 帧）期间不调用 `updateLock()`，玩家在窗口内松开再按住 Shift 时 `suppressLock` 未解除、按住被吞 → `update()` 每帧 `!shiftNow` 时清除 `suppressLock` / `lockChainPending`；同时让 22 帧链锁冷却内的松开严格取消连锁

    - BUGFIX: 1N 清场前可预踩中央地砖，清场后不踩也会直接落箱 → 1N 地砖仅在 `cleared` 后生效（未清场时跳过），落箱仍需清场后实际踩砖

    - BUGFIX: 序列破坏路线中 1H 下侧 / 1E 下侧回不去 1D 下层（Telepathy 路线）→ 1H E 405（pair 8）与 1E W 405（pair 10）保持本侧开放，1D 侧仍由西/东开关控制（开关同时开 7+8 / 9+10）

    - BUGFIX: QA 钩子 `qaInvincible` 从不递减（实为永久无敌）、`qaTeleportRoom` 清空敌人却保留 1J/1D 的 `ambushStarted`（二次传送无敌人）→ 前者每帧递减，后者在未清场时复位伏击状态

    - BUGFIX: `Ch3PotDef.hidesSwitch` 值实际为"罐索引/标记"而契约注释写"对应 PlateDef 索引" → 注释改为标记语义，`PlateDef.potIndex` 作为唯一关联

    - BUGFIX: 1N 两只 Bubble 出生点落在中央台座实体内（纯视觉穿台）→ 移到台座外 (350/450, 250/356)

    - BUGFIX: `Ch1Alien::defeated` / `behaviorData` 在 `spawnAlien`/`spawnAlienFromBoss` 未初始化（栈垃圾字节被 `ioBool` 原样写入存档、读回归一为 0x01，`--selftest` ch1-boss 存档字节往返偶发 `bytes=BAD`）→ 生成时显式 `a.defeated = false` 并清零 `behaviorData`（既有 Ch1 隐患，顺手修复；selftest 由 FAIL 转 PASS）

    - BUGFIX: 站在上锁/封闭门触发区时，门边飘字每 42 帧重复生成而 FloatingText 寿命 90 帧 → 出现两层叠字；且靠侧门的提示飘字居中于玩家 x 会被屏幕边缘裁切 → 统一门边飘字冷却为 80 帧；新增 `sealedDoorFloat()` 短标签（`A HIDDEN SWITCH` / `TRUE TILE` / `TRUE GLYPH` / `OPENS FROM 1D` / `CLEAR THE ROOM` / `DEFEAT THE STALFOS` / `SEALED`）与 `spawnDoorFloat()` 按文本宽度向屏内夹紧；长提示仍常驻底部提示条

    - 备注：1.3.0 为开发里程碑、未单独发布（与 1.2.31 的 Ch2 内容、Ch4 粗略版一并在 1.3.1 发布）；`voice/` 未重生成（Ch3 开场 12 页仍无 WAV，运行期静默回退合成电报音；Ch3 模块内对白/过场字幕不在 `voice_pipeline.py` 提取范围）；README 下载版本在 1.3.1 发布时更新为 v1.3.1

----------------------------------------------------------------

  Ver 1.3.1 | 2026-12-15 | 发布：第三章 3渲2 美术升级 + 宫殿地图/罗盘（D35，存档 v9）
    - 发布记录：GitHub Release **v1.3.1**（`https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.1`）；发布包 `Huntress: Echoes from the Well ver1.3.1.app` / `.zip`（macOS 11+ arm64；zip size/SHA-256 见文末发布后补记）；本版包含 1.3.0 的第三章东方神殿重制、1.2.31 的 Ch2 僚机/纯画面结尾过场与 Ch4 粗略版；主菜单 `Ver 1.3.1`；存档格式 **v9**（`SAVE_FORMAT_VERSION=9`、`SAVE_GAME_VERSION=10301`，v8 及更早不兼容）

    - 美术升级（用户反馈：画面缺体积/纵深、不知道什么能互动、看起来挡路其实能走）：全部 21 间探索房 + 2F 竞技场/过场按「3渲2」立体模型语法重制——实体块严格在碰撞矩形内挤出（顶面+正面+倒角+主/轮廓光+投影+接触阴影），可通行物改读作齐平浮雕/镜面池/残影/真正的头顶悬挂；零碰撞改动（`ch3_rooms.h` 仅吊灯 props、1G/1K 宝箱类型与提示、13:51 视觉-only 位移：1L 镜池 150/650,430、1H 壁柱 150/650,112、1B 桥柱 348/452,236/394）

    - 实体读法：1A 底角 240×150 镜墙/顶墙/残骸路障（295,448 加 3D 残骸与路障块）；1D 列柱+阶梯台；1E 6 座棱晶基座（不再悬浮）；2D 两具 H≈24 哨兵长凳；1F/1G/1K/1L/1M/1N/1O/1P/2B/2C/2E 角落实体统一为哑光角锥（无宝石/无烛台/无框板）；1C 镜卫像/2A 四像落在 3D 基座；1H 长桌/侧块；1J 四角块+骸骨；2B 中央哑光墩、2C 中央阶梯祭台（取消椭圆眼/圆环）

    - 非实体读法：1A/1L 立镜 → 齐平镜池（反射/涟漪/可走人字纹）；北墙镜 → 墙面凹入镜窗；1D/1J/1N/2D/2E 传送镜 → 3D 门拱+纱幕；1G/1K/1M/1P 展柜 → 吊链玻璃圣物匣；1H 传送垫 → 齐平镜池+`[STEP] ECHO TILE`；1B 桥柱+铁链+深渊齿沿；1H 壁柱贴墙；所有离地雕像/骑士 → 半透明残影（光环+回声圈，无基座/无投影）；1J 骸骨在实体上 vs 地面平摊；1C/1G/2A/2C 孤立阶梯 → 低矮齐平浮雕平台；1A 断崖 → 绯红断口+护栏（取消金饰）

    - 语义色与提示层（D34）：琥珀金=可互动/就绪/可拾取；青银=结构/可走/安全；绯红=危险/陷阱/免疫；紫=镜/回声/单向；玫瑰金=建筑饰边；世界内键帽徽章 `[E]`/`[SPACE]`/`[STEP]`+短标签（仅最近可互动物；避让玩家/敌人；标题卡/对话期间隐藏）；隐藏开关罐（1A/1D/1F/2A）金色符文底环、1M 钥匙罐锁孔微光、1O 持钥匙金镜卫金色浮钥+`KEY BEARER`+光柱；2B/2C 仍严格中立（D33：四/三块候选砖同构同呼吸、无预高亮、`[STEP] TEST PLATE` 仅距离触发；2B 守卫砖 `TEST PLATE - GUARDED` 对全部被守卫候选一致）

    - 可读性：1O 0 灯下 4 火盆统一余烬+琥珀符环、Popo 浅色面具/金镜卫/哑光角锥/门墙可辨（对比度 +8%、亮像素占比 +21%，均值不变）；2B 环境眩光降低、2D 长凳与赤镜卫更突出；1L 三镜池反光+地砖三态；1N 宝箱/地砖/祭台去堆叠；1F 吊灯移出开关罐；2B/2C 轴心光柱移除；1M 吊灯减半；2D 长凳暖烛改冷铁尖饰

    - 2F/过场（art-cinema r2）：3D 黑玻璃竞技场+前景视差台口、骑士像移至侧墙壁龛、镜像分身/潜镜/扇/环预告；WARNING=琥珀虚线轨道+暗槽+行进箭头+落点准星倒计时+`WARNING` 秒数；ACTIVE=白紫棱柱光束+地面焦痕+反射+冲击；敌方弹改玫红/绯红/紫、玩家弹冷白青；3D 玻璃 Boss 血条/阶段牌；1140 帧过场 6 条字幕与时间轴不变

    - 提示文案（lead 定稿）：宝箱 `[E] OPEN CHEST - ENERGY SHARD` / `PALACE MAP + SHARD` / `COMPASS + SHARD` / `[E] OPEN THE BIG CHEST - PRISM CANNON` / `BIG KEY REQUIRED - PRISM CANNON`（无 E 键帽，玫瑰锁）/ `[E] CLAIM THE BIG KEY` / `DEFEAT THE SKULLS - N LEFT`；1O `[SPACE] SHOOT THE BRAZIER` / `[SPACE] LIGHT THE BRAZIERS - N / 4` / `THE GILDED EYEGORE HOLDS A KEY`；1N `CLEAR THE ROOM TO UNLOCK THE TILE` / `STEP ON THE TILE TO DROP THE CHEST`；2B/2C 封门提示开锁后关闭；`collectShard` 飘字 `+2 HP - PURGE BOLTS - STUN`；2E 倒地/清场提示 `DEFEAT EVERY ENEMY TO OPEN THE WAY`；1A `A LEDGE OVER THE ABYSS - NO WAY ACROSS`；`Game::drawFloatingTexts` 屏内夹紧（修 1C 右缘裁切）

    - 性能（QA bench，默认编译参数=release.sh，800×600 软件渲染，warmup 40+160 帧；最终 `perf_after.txt` 14:35）：11 项探索/Boss 场景 avg 6.28–10.76 ms 全部 <12 ms（1A 10.76、1O 10.07、2F Boss 9.77、1D 9.01）；**2F 过场手部/伸手拍 13.93 ms（SLOW，非操作画面）** 记为遗留（整段 1140 帧平均 11.45 ms）；地图覆盖层 **11.07 ms avg / 11.35 p95（冻结操作画面，PASS；2B 基础 6.49 + 覆盖层 ≈4.6；裁剪前 15.40）**；罗盘 HUD ≈7.1 ms；`perf_compare.txt`（14:36）仅过场一项 SLOW

    - 警告：`make` 0 warnings；`-Wall -Wextra` 10（Ch3 art 0、cinema 0；Ch3 逻辑 3 项既有；Ch2 5；game.h 2；基线旧树 11）

    - **宫殿地图（1G）与罗盘（1K）恢复（D35，用户新需求）**：原作道具回归且可用——1G 宝箱 `CHEST_MAP` = **宫殿地图 + 碎片 1**、1K 宝箱 `CHEST_COMPASS` = **罗盘 + 碎片 2**（双奖励；碎片 0–3 体系、1C/1P、1D 炮、1N 大钥匙不变）；`ch3/ch3_map.h`（header-only：`compute`/`drawMap`/`drawHud`）；**TAB/M** 开关 21 房地图覆盖层（1F 1A–1P 无 1I + 2F 2A–2F；已访/未知/清场✓/当前 YOU/目标环；27 对门锁状态：开/小钥匙/大钥匙/封印/单向/伏击/Boss；`TO 2F FROM 1O` 传送板；图例/页脚）；`E` 关闭；仅探索、开图冻结玩法；无图提示 `NO MAP - CHART ROOM HOLDS IT`；1G/1K 开箱飘字 `PALACE MAP`/`COMPASS` + 2 句对白 + `sndItemFanfare` + 自动存档

    - 罗盘指引：目标优先级 `1G 地图 → 1K 罗盘 → 仅当 smallKeys < 未开小钥匙门(5,22) 时的钥匙源(1M/1O 最近) → 1N 大钥匙 → 1D 棱镜炮 → 1C 碎片 → 1P 碎片 → 2F Boss`（无"剩余钥匙"可选目标步；1M/1O 标记保留至拾取）；顶栏 `[TAB] MAP`（62..148,60..82）与目标芯片（644..738,60..82，`1G`/`1M`/`2F`/`HERE`/`CLEAR`）；门外世界指引（金色人字纹+房间码）；房内目标悬浮环+标签；进房提示（任何仍有目标标记的房间，底部 y≈532–556，`COMPASS: ...`）；`enterRoom` 重置 `lastPingRoom`、真实门触发，`qaTeleportRoom` 保持截图安静；2F Boss/过场不显示地图/罗盘且 TAB 无效

    - 2B/2C 中立性：`compute()` 不读 plates/`correct`/`trap`（静态 grep 仅注释提及）；目标集合不含 2B/2C；无罗盘不画路径/标记；独立 `map_audit.cpp` **48/48**（优先级矩阵、标记、BFS 路径、房内目标、1N 地砖→宝箱、DYING→无目标、2B/2C 全模式无标记/非目标、2B 后期仅门级指引）；QA 实机断言覆盖 1G→1K→1N→1D→2F、真实 1O→1P 门提示、冻结、2F 禁用、存档往返

    - 存档 / 集成：`SAVE_FORMAT_VERSION 8 → 9`（`hasMap/hasCompass/mapOpen` 入 `Ch3GlassPalace::visit()`；v8 及更早不兼容）、`SAVE_GAME_VERSION 10232 → 10301`、主菜单 `Ver 1.3.1`；`Ch3GlassPalace::fillMapModel` + `draw()` 合成覆盖层/HUD + 进房 ping；`qaGiveMap/qaGiveCompass/qaSetMapOpen/qaSetMapFlags/qaSetCompassPing/qaResetPingRoom` + `qaMapTargetRoom/Kind/PathMask/MarkMask/GuideMode/Side/Label/X/Y`；`qaSkipToBoss` 同时给地图/罗盘

    - 测试与文档：`tests/ch3_smoke.cpp` **PASS 3201/0**（T0–T12：新增双奖励 1G/1K、对白/飘字、仅地图 TAB、无图提示/冷却、TAB/E/M、开图冻结、2F/对话门控、hasMap/hasCompass/mapOpen 存档往返、ping 倒计时、目标顺序、1O 亮度）；`tests/ch3_qa.cpp` **196 张（rooms 40 / boss 9 / cutscene 18 / lock 9 / ui 15 / affordance 93 / map 12）、180/180 断言、exit 0**；`--selftest` 71 PASS；`--mknodes` 34 ok；`ch4_smoke` PASS；`--mknodes`/Ch1/Ch2 不变；QA 产物 `art/readme/v1.3.1_ch3/`（196 `shots/`、7 张 contact sheets、`before_upgrade/` 180 旧美术基线、`before_after_rooms` 28 对、`before_after_affordance` 23 对、`perf_before/after/compare`、10 张精选 README 图 + `contact_all_rooms`、`README.txt`、`shot_manifest.txt`、`make_contact_sheets.py`）

    - 文档：新增 `docs/CH3_ART_UPGRADE.md`（3渲2 已实现语法/逐房矩阵/V-A1–V-A20/提示表/2B-2C 中立/1O 亮度/性能/门禁/遗留）、`docs/CH3_MAP_COMPASS.md`（双奖励/状态机/21 房覆盖层/罗盘优先级/中立性/存档 v9/审计 48-48）、`docs/CH3_ART_DIRECTION_AUDIT.md`（art-audit 前态审计+规范+§P/§Q/§R 复核）；更新 Reference（D34/D35、1G/1K 双奖励、提示、存档 v9、1G/1K 小节、6 项表）、REMake（§7.3 地图/罗盘、§11.5/11.6、D35、性能/遗留）、README（What's New、TAB/M、地图/罗盘截图、196 帧/180 断言、v9、警告口径、结构）、CLAUDE.md（焦点/脆弱点/文件表/文档表/v9）

    - 发布前终验（1.3.1 冻结树）：`make -B` 0 warnings；`./shooter --selftest` **PASS（71/71）**；`tests/ch3_smoke.cpp` **3201 passed / 0 failed**；`tests/ch4_smoke.cpp` PASS；`--mknodes` 34 ok / 0 bad；`tests/ch3_qa.cpp --all --tag=after` **196 shots / 180/180 checks / exit 0**；打包后的 `.app`（`Release Version/Huntress: Echoes from the Well ver1.3.1.app`）内 `--selftest` **PASS**；zip 可解压/签名校验通过；GitHub Release `v1.3.1` 附件与 tag 回读校验通过

    - 遗留（非阻塞）：2F 过场手部拍 13.93 ms（13.5–14.2 波动；非操作画面；整段平均 11.45 ms）；地图覆盖层 11.07 ms（冻结画面，PASS，p95 11.35）；2F 角落壁龛约 16px 可踏边；1N 清场瞬间大飘字与徽章短暂同屏（QA 等 100 帧取净帧）；`1O` 像素字体易读作 `10`；`TO 2F FROM 1O` 传送板易读作房间；2F 面板 "FROM 1O" 重复；图例 `CLEARED` 贴近边框；隐藏开关/钥匙罐待机微光为刻意清晰化（D34）；`voice/` 未重生成（Ch3 对白/地图对白/过场字幕仍无配音）；QA 逐帧为模块级无头捕获，音频为离线 RMS/限幅校验

    - BUGFIX: `ch3_map.h` 的 1G/1K 目标标记最初只认 `CHEST_SHARD + shardIndex 1/2`，而 14:11 后 1G/1K 宝箱类型为 `CHEST_MAP`(4)/`CHEST_COMPASS`(5) → `MK_MAP`/`MK_COMPASS` 永不置位、优先级 1–2 失效（罗盘指去钥匙源）→ 改为按 `CHEST_MAP`/`CHEST_COMPASS` 判定并按 `!hasMap`/`!hasCompass` 所有权门控（QA 旗标摆拍与真实开箱均一致）

    - BUGFIX: `MK_SHARD` 地图图标误用美术大型 `drawShardIcon` → 1P 房间与 `FLOOR SHARD` 图例处出现巨型暖色光斑遮挡地图 → 改为小号碎片图形

    - BUGFIX: 无图提示原文本 `NO MAP - THE CHART ROOM HOLDS IT` 31 字符超出 `FloatingText::text[32]`（最多 30）被截断 → 缩短为 `NO MAP - CHART ROOM HOLDS IT`（29 字符）

    - BUGFIX: 1D 无大钥匙时世界徽章 `[E] BIG KEY REQUIRED` 与底部 `[E] OPEN - BIG KEY REQUIRED` 语义矛盾（暗示可按 E 开门）→ 底部改 `BIG KEY REQUIRED - PRISM CANNON`，徽章去 E 键帽、改玫瑰锁+大钥匙图标与玫瑰光环

    - BUGFIX: 2B/2C 中轴吊灯光柱只穿过北侧候选砖（中立性泄漏）→ 移除 2B/2C 吊灯/光柱并改为对称四向地槽；2C 中央大椭圆眼/2B 椭圆眼盒与候选砖争视觉焦点 → 分别改阶梯哑光祭台/哑光墩

    - BUGFIX: 1F 吊灯（400,330）与 6 支暖烛正好盖住中心隐藏开关罐（400,345）→ 移除该吊灯并全房修剪吊灯（1D/1G/1H/1J/1K/1L/1M/1N/1O/1P/2A/2D/2B/2C/2E），1D 吊灯抬到 y≈176、1M/1L/1O 减半

    - BUGFIX: 1C/1G/2A/2C 孤立阶梯（非实体）却画成全 3D 阶梯（看起来像出口/挡路）→ 孤立阶梯改低矮齐平浮雕平台，仅门/台对齐阶梯保留 3D

    - BUGFIX: 1A/1L 立镜道具看似挡路（实为可走）→ 改齐平镜池；离地雕像/骑士看似实体 → 改半透明残影；展柜看似落地可拾取 → 改吊链圣物匣

    - BUGFIX: 小实体（1P/1K/1L/1M/1N/1O/1G/1J/1H/2B/2C/2E 角落实体）画出框板/玫瑰饰带/烛台/青色屏，像宝箱/烛台/圣物匣 → 统一哑光角锥（无框板/饰带/烛台/发光），全场景实体烛台移除

    - BUGFIX: 2E 四角 32×32 实体带金烛（深红房内像烛台/宝箱）→ 改哑光深色墩；1A 残骸带金/星屑闪光像可拾取 → 改焦黑 3D 残骸+路障、去闪光；1L 镜池过暗像坑 → 提亮反光+倒影+可走人字纹

    - BUGFIX: S 门提示徽章落在玩家身上（2E 400,470 / 1K 400,460），且通用 `SEALED - PUZZLE LOCK` 抢房间专属提示 → SEALED/ONE-WAY 不再出徽章（仅小/大钥匙锁保留），徽章避让玩家/敌人（1L 地砖徽章移至砖上方、1K 大钥匙门徽章 y486）

    - BUGFIX: 1N 宝箱与地砖同为金色锁孔环、吊灯/镜卫/祭台/大飘字重叠 → 宝箱改大号 3D+大钥匙徽记+`[E] CLAIM THE BIG KEY`、地砖改平嵌锁孔+`[STEP] DROP THE CHEST`（y≈310）、祭台改哑光大钥匙浮雕、去吊灯；QA 等 100 帧取净帧

    - BUGFIX: 棱镜炮开炮瞬间全屏白闪 55 会盖住光束/命中/场景 → 压到 18（克制边缘闪）；2B/2C 正确砖已开锁后仍显示兜底提示 → 按 pair 24/25 开锁位关闭；1D 伏击提示无进度 → `DEFEAT THE SKULLS - N LEFT`

    - BUGFIX: 2F 角落骑士基座位于可达地面（约 44×19px 可踩入）→ 移至侧墙壁龛（约 16px 边缘可踏，接受）；QA `tour_boss` 未发棱镜炮导致 Boss 截图显示 `NOT YET FOUND`/`PRISM CANNON REQUIRED` 且无锁定准星 → 补 `qaGiveCannon()`、开箱/过场/入场字幕按真机重拍

    - BUGFIX: 地图覆盖层打开时 2B 基础帧 6.5 ms + 全量重绘 15.4 ms 超 12 ms → 覆盖层改不透明填充/去背景大光晕/去标题与路径光/关页脚阴影，降至 11.07 ms（PASS，2B 基础 6.49 + 覆盖层 ≈4.6）；过场在纯白/纯黑满屏段跳过后处理与前景、裁 inlay 密度，帧 500 由 16.3 → 13.93 ms（仍 >12，非操作画面，记为遗留）

    - 发布后补记（2026-12-15）：发布包 `Huntress: Echoes from the Well ver1.3.1.zip` = **25,166,285 bytes**，SHA-256 `a632849ed7fdf8dab8e4d1ffbeb87b96f8160fc86aec0316dd5af3881dc47ac5`（本地 zip 与 GitHub Release API 返回的附件 digest 完全一致；tag `v1.3.1` 与附件信息已回读校验）；tag `v1.3.1` → commit `886aaf7`（`Ver 1.3.1: Chapter III 3渲2 Art Upgrade + Palace Map & Compass`；GitHub 附件名 `Huntress.Echoes.from.the.Well.ver1.3.1.zip`）；`.app` 与解压 zip 内 `--selftest` 均 PASS、codesign 校验通过；GitHub Release 已发布并回读校验。

---

  Ver 1.3.1 (补充，未重新发布) | 2026-12-16 | 第三章 · 迷宫门口默认存档（--mknodes n35_ch3_start.sav）
    - 需求：给第三章增加一个"在迷宫门口"的默认存档文件；沿用现有节点存档体系（`--mknodes`）新增 **n35_ch3_start.sav**（n01–n34 为 Ch1/Ch2，n35 为 Ch3 入口）
    - 实现：`NODE_COUNT 34 → 35`；`nodeTable()` 增加 `n35_ch3_start.sav`（标题「第三章 · 迷宫门口」）；新增 `nodeResetCh3()` 公共底座 + `buildNodeState()` case 34：选中 Ch3 → `resetGame()` → 跳过 12 页开场旁白（ENTER 交替，同 selftest）→ `ch3Scene.qaSkipIntro()` → 空跑 30 帧稳定 → 落盘；`nodeVerify()` case 34 校验 `chapterMode()==2`、`PH_EXPLORE`、`roomId==1A`、位置 400,508、6 HP、无小钥匙/大钥匙/棱镜炮/地图/罗盘/碎片、`openLocks==0`、地图未开；`generateNodeSaves()` 的 NODES_README 增补范围说明；`main.cpp` 注释同步
    - 存档状态：**1A THE THRESHOLD 入口（400,508）**；开场 12 页旁白与 1A 醒来 3 句对白已跳过；6 心、全道具初始、所有门锁未开、房间 1A 已访问；读档后停在存档帧，RESUME 即可走（HUD/标题卡正常）
    - 读取方式：开发版默认存档目录（项目根 `saves/`）的 `n35_ch3_start.sav` → LOAD GAME → BROWSE FILE；未改动 `saves/` 里原有的 `auto.sav` / `slot1.sav`。**发行版不放默认存档**：已按要求移除发布版存档目录里的预置副本，仅开发版 `saves/` 保留 n35（后续若重打发布包也不会带入）
    - 验证：`make -B` 0 warnings；`./shooter --mknodes` **35 ok / 0 failed**（state-ok + file-ok + reload 35 ok；n35 ink=100.0%）；`--selftest` **PASS（71 项）**；存档格式仍 v9 / `SAVE_GAME_VERSION 10301`（未改玩法/未新增存档字段/未改版本号/未重新打包）
    - 文档：`saves/NODES_README.txt`（自动生成，35 条）；README、CLAUDE、`docs/CH3_MAP_COMPASS.md`、`docs/CH3_ART_UPGRADE.md`、`docs/CH3_EASTERN_PALACE_REMAKE.md`、`docs/第三章镜宫流程_大白话.txt` 同步「35 节点 / n35 第三章迷宫门口」

---

  Ver 1.3.1 (补充，未重新发布) | 2026-12-16 | 第三章流程 Word 图文版 + 1F/2F 地图总览；发行版默认存档移除
    - 默认存档（按用户要求）：**删除发布版 .app 默认存档目录里的预置副本**（`v2.0.0/Release Version/Huntress: Echoes from the Well save files/` 恢复为原有 `auto.sav` + `settings.dat`）；仅开发版默认存档目录（项目根 `saves/`）保留 `n35_ch3_start.sav`（`--mknodes` 生成；n01–n34 为 Ch1/Ch2，n35 为 Ch3 迷宫门口）。README/CLAUDE/流程 TXT 同步"开发版默认存档、发行版不预置"
    - Word 图文版：`docs/第三章镜宫流程_大白话.docx`（由 `docs/第三章镜宫流程_大白话.txt` 转换并重新排版；A4 纵向，Word for Mac 16.115 实开 **51 页 / 23,794 字 / 35 个嵌入图像 / 8 张编号表**）；含封面、写在前面、目录（11 章 + 23 站一览）、**地图总览（1F 一张、2F 一张）**、一/二/三/四/五/六/七/八/九/十全部章节；23 站逐站配对应房间实机图（1M / 1N / 1D 大宝箱为双图并排）；1P 在第八节配图；Boss 章配 P1 / P2 / 激光 / 过场 beat 4 / beat 5；共 34 张编号图 + 封面拼图
    - 新增配图与脚本：`art/readme/ch3_walkthrough/map_1F.png`（2200×1660；15 房 / 22 对门 / 关键道具 / 推荐主线 / 图例与推图提醒）、`map_2F.png`（2200×1540；6 房 / 门对 23–27 / 机关与清场 / Boss 风险）、`cover_strip.png`、`make_maps.py`、`build_docx.py`、`README.txt`；地图布局取自 `ch3_rooms.h` / `ch3_map.h`，截图取自 `art/readme/v1.3.1_ch3/shots/`
    - QA：Word 实开检查封面 / 目录 / 地图 / 规则 / 1A / 1M / 1N 双图 / 房间速查 / 4.1 / 4.3 / 6.2–6.6 / 过场图 / 收束旁白，表格列宽与图像无溢出；图 1–34 连续无缺号；无 `====` 残留、`（全文完）` 单次；Release Version 存档目录已确认只剩原 `auto.sav` + `settings.dat`；开发版 `saves/n35_ch3_start.sav` 保留
    - 备注：仅文档 / 配图 / 存档目录清理；未改玩法、存档格式、版本号；未重新发布 zip；改动未 commit/push

---

  Ver 1.3.2-dev (开发中，未发布，工作树；post-v1.3.1) | 2026-12-17 | 1A 巨镜 / 1B 双水晶改版（存档 v10）
    - 需求与范围：按用户反馈 `docs/镜宫修改意见.txt`，**只重做 1A 与 1B**（其余 19 间房、房间图、27 对门/锁、宝箱与碎片、地图/罗盘优先级、Boss/过场/收束旁白均与 v1.3.1 相同）；权威设计/数值/状态机/取舍见 `docs/CH3_1A_1B_REDESIGN.md`；版本显示 `Ver 1.3.2-dev`，存档 **v10**（`SAVE_FORMAT_VERSION=10`、`SAVE_GAME_VERSION=10302`；v9 及更早不兼容）；**v1.3.1 发布版不包含本改版**（发布包/版本号/README 下载徽章仍为 v1.3.1）

    - 1A THE THRESHOLD —— 空厅 + 中央巨镜：删除旧 1A 全部罐子/中罐开关/教练机残骸/两侧断崖观景口/侧镜/雕像/马赛克/吊灯/拱门；玩家出生最下方 (400,508)；中央巨镜 `PROP_MIRROR_EVENT` (400,238) 视觉 288×200、碰撞矩形 262..538 × 146..330（左右各留约 200px 绕行北门 400,84）；互动点 (400,380) 半径 96（仅镜前正面）；观看位 (400,430)。**Shift 边沿**触发 582 帧（≈9.7s）演出：APPROACH 30（自动退到观看位、面朝镜子、输入冻结）→ DARKEN 300（5.0s，镜中 Bryssa 倒影由彩色渐变为纯黑）→ EYES 40（红眼 + 红光 + 轻震）→ PUNCH 44（前 11f 蓄力，timer=12 命中，24f 内展开**辐射状裂纹**；**镜子不碎裂、无破洞**）→ SHADOW 84（黑影遁入镜面深处、缩小淡出）→ ENERGY 84（镜背→北门绿色能量管线从镜子侧快速充盈、暗门被点亮）→ DONE：`openLocks |= 1<<LB_PAIR_1`（pair 1）、`rooms[1A].cleared=true`、`extras|=1`、自动存档；此后保留裂纹 + ~30% 淡影、Shift 不重播（靠近提示 `THE MIRROR IS CRACKED`）。演出中移动/射击/门/E/机关/`TAB·M`/`updateLock` 全部冻结（`updateExplore` 提前返回）；`v.lock.held/search` 强制 0；ESC 暂停/读档仍可用

    - 1B THE GLASS BRIDGE —— 无怪双水晶：删除 3 Popo、吊灯、旧雕像、桥面暗砖；桥/坑轮廓不变（坑 56,236,302,158 / 442,236,302,158；桥 x358..442），**深渊恢复 v1.3.1 虚空外观**（深紫/青虚空 + 星点/雾光/漂浮碎镜片 + 抬升边沿/内壁 + 上下边沿断裂玻璃锯齿；仅优化锯齿排布：均匀间距、贴齐边沿、裁在坑宽内、避开桥口/矮柱/角落；桥面/水晶/编织缆线为新版）；保留四角矮柱（不挡路）；上墙镜 (170,160)/(630,160) 改为**功能墙镜**（靠近映出 Bryssa 倒影；满强度 r38 / 衰减 118）；两枚 **水晶20**（正二十面体）位于 (140,460)/(660,460)（原雕像位；命中 R25、碰撞 R20、各需 **20 发** Space 基础弹）；中央 **水晶8**（正八面体）位于 (400,320)（原暗砖位；命中 R30、碰撞 R26、未觉醒时挡路）。每命中水晶20 一次：+1 命中、亮度上升、发射一颗绿色光子沿管线 **14f** 飞向水晶8；光子抵达后水晶8 charge +1（0..40；一枚打满 20 发 = 50%，两枚 40 发 = 100%），水晶8 逐渐发荧光。**停火 42f** 或**改打另一枚** → 被冷落的水晶20 在 **24f** 内快速暗淡、光子沿管线退回、进度清零（`ENERGY RECALLED`，须从 0 重打）；已满（FULL）永不衰减、再打无效（`CRYSTAL 20 IS FULL` / `ALREADY FULL`，独立音效）。两枚满且全部光子抵达 → 心脏水晶觉醒（`THE HEART AWAKENS`）：72f 底座→北门管线充能（`CRYSTAL_EV_DOOR_LIT` → `openLocks |= 1<<LB_PAIR_2`、`extras|=2`、`THE SPAN IS LIT`、自动存档）；旋转：**慢速 8 段三次贝塞尔（480f/圈，时快时慢）** → 玩家进入 **R1=150** 快转（96f/圈）→ 进入 **R2=88** 分裂为 **8 个三棱锥** 向 8 方向散开（22f，可通行）→ 离开 R2 重新聚合（26f）并快转 → 离开 R1 回慢转；上下通过完全对称（按距离判定）；`canStand` 动态碰撞（水晶20 常挡、水晶8 未分裂/聚合中挡；玩家恰在内部时允许朝外逃逸防卡死）；打水晶8 被吸收（`FEED THE OUTER CRYSTALS` / `THE HEART IS SEALED`）；**1B `cleared` 在心脏觉醒（heart full）时置位**（不是门亮）；autosave：每枚水晶20 打满、心脏觉醒、北门点亮；离开/进入 1B 清未满进度（FULL 与已觉醒保留）

    - 类与文件：新增 **`ch3/ch3_mirror.h`**（`Ch3Mirror` / `Ch3MirrorSystem`：`MIRROR_MODE_WALL/EVENT`、`IDLE→APPROACH→DARKEN→EYES→PUNCH→SHADOW→ENERGY→DONE`、可存档字段 `state/timer/totalTimer/near/reflect/darken/eyes/punch/shadow/crack/energy/done/doorLit`、事件 `MIRROR_EV_*`、几何常数、`visit()`；后续房间可继续 `configure()` 镜子）；新增 **`ch3/ch3_crystal.h`**（`Ch3CrystalPuzzle`：两枚水晶20/光子池/水晶8 心脏/慢 Bezier·快转·分裂·聚合/门管线/碰撞与命中查询/`resetPartials`/`visit()`/`CRYSTAL_EV_*`）；新增 **`ch3/ch3_scenes_1a1b.h`**（1A/1B 专用绘制，art agent 16:08–16:27 落盘，最终 2,602 行：巨镜/倒影/裂纹/编织 S 形能量缆线、水晶多面体/光子/分裂、恢复 v1.3.1 虚空（星点/雾光/漂浮碎镜片/断裂玻璃锯齿，仅优化排布）、墙镜倒影、门上标签/cue；`ch3_art.h` 仅 +15/−3 路由）并接入 `ch3_art.h`（`drawIntro` 改巨镜空厅、1A/1B 路由到新场景）；`ch3_types.h` 增 `PROP_MIRROR_EVENT(22)/PROP_CRYSTAL20(23)/PROP_CRYSTAL8(24)` + `Ch3View::mirrors/crystals`；`ch3_rooms.h` 1A/1B 重写（`PROP_LEDGE_GAP` 保留枚举但不再使用）；`ch3_glass_palace.h`/`_explore.inc`：状态成员、reset/visit（`mirrors`/`crystals` 插在 `rooms` 后、`enemies` 前）、`buildView` 提示、`canStand`、`enterRoom`/`qaTeleportRoom`、`updateExplore`、子弹命中、事件→音效/飘字/震屏/自动存档/开门；QA 钩子 `qaStageMirror(state,timer)`、`qaSetCrystalProgress(hitsA,hitsB,arrivedA,arrivedB)` 及 `getMirror*`/`isMirror*`/`getWallMirrorNear`/`getCrystal20*`/`getCrystal8*`/`isCrystal*` 等 getters；`audio.h` 新增 **15 个 Ch3 SFX**（`sndMirrorActivate/Eyes/Punch/Shadow/ConduitStart`、`sndConduitDone`、`sndCrystalHit(step)/Full/Locked/Drain`、`sndPhotonArrive(pipe)`、`sndCrystalAwaken/SpinUp/Split/Reform`）；`save_system.h` v10/10302；`game.h` `Ver 1.3.2-dev` + node 35（`n35_ch3_start.sav`）校验扩展为 `MIRROR_IDLE`/水晶 0/0/未觉醒/门未亮/`openLocks=0`

    - 提示与飘字（1A）：`[SHIFT] LOOK INTO THE MIRROR` / `THE MIRROR IS CRACKED`；封门提示 `THE MIRROR HOLDS THE WAY`（label `WAKE THE MIRROR`）；飘字 `THE GLASS REMEMBERS` / `SOMETHING LOOKS BACK` / `THE GLASS CRACKS` / `THE WAY IS LIT`。1B：`[SPACE] SHOOT THE CRYSTAL - n / 20` / `CRYSTAL 20 IS FULL` / `ENERGY RECALLED - SHOOT TO REFILL` / `FEED BOTH CRYSTALS - THE HEART IS DIM` / `THE HEART FEEDS THE SPAN` / `THE HEART MAKES WAY` / `THE HEART IS AWAKE - THE SPAN IS LIT`；封门 `FEED BOTH CRYSTALS TO WAKE THE SPAN`（label `FEED THE CRYSTALS`）；飘字 `CRYSTAL 20 CHARGED` / `ALREADY FULL` / `ENERGY RECALLED` / `THE HEART AWAKENS` / `THE SPAN IS LIT`；1B→1A 回门提示 `THE WAY BACK IS DARK`。旧 1A/1B 提示（`A LEDGE OVER THE ABYSS - NO WAY ACROSS`、`ABYSS - NO CROSSING`、`STEP ON THE DARK BRIDGE SLAB`、`THE BRIDGE ANSWERS` 等）移除

    - 地图/罗盘与存档：pair 1/2 仍为 `DL_SEALED` + `openLocks` 位，**房间图/覆盖层/目标优先级/2B-2C 中立性/D35 双奖励不变**；`ch3_map.h` 未改；1A → 1G 指引不变；演出中 `TAB/M` 被拒且 `mapOpen` 强制关闭（`mirrorBusy`）；`1A.cleared`=巨镜完成、`1B.cleared`=心脏觉醒（仅房间标志，不参与目标逻辑）；存档 v10 追加 `mirrors`/`crystals`（v9 及更早不兼容 → `--mknodes` 重新生成 35 节点；旧 v9 节点档失效）

    - 文档：新增 `docs/CH3_1A_1B_REDESIGN.md`（lead：权威设计/数值/状态机/已知取舍）；更新 `docs/CH3_EASTERN_PALACE_REFERENCE.md`（D36、1A/1B 矩阵与细注、锁表 pair 1/2、机制/路线/审计项）、`docs/CH3_EASTERN_PALACE_REMAKE.md`（操作/流程/房间表/§7.1/§7.3/§8/§9/§10/新 §11.7 + 变更记录）、`docs/CH3_ART_UPGRADE.md`（新 §11 1A/1B 美术契约 + 旧 1A/1B 行标注 superseded）、`docs/CH3_MAP_COMPASS.md`（新 §12 影响/不变项/存档 v10/cleared/提示）、`README.md`（新增「Unreleased / working tree — Ver 1.3.2-dev」小节；下载/最新发布仍为 v1.3.1；Shift/TAB 操作、v9 发布 vs v10 工作树、验证状态）、`CLAUDE.md`（焦点/脆弱点/文件表/测试/文档）、`art/readme/ch3_walkthrough/README.txt`；TXT 流程攻略与 `map_1F/2F.png` 由 lead 更新、DOCX 已用 v1.3.2 QA 图重建（51 页 / 36 图 + 封面 / 8 表 / 25,556 字）；1A/1B QA 产物 `art/readme/v1.3.2_ch3/` 由 qa-ch3 在冻结树重拍（235 张 / 513 检查 / 0 失败）

    - 已知边界/取舍（详见 `docs/CH3_1A_1B_REDESIGN.md` §8）：**开场 12 页旁白未改**（仍含 `Bryssa wakes in the wreck of her trainer`，作为文字追溯；1A 场景/`drawIntro` 已无残骸；3 句醒来对白未改）；**水晶8 进度按光子抵达计**（第 40 发后约需 14f ≈ 0.23s 才 100%/触发觉醒，50% 亦同）；**停火宽限 42f**（连续射击间隔 12f，约漏 3 发才判停火；改打另一枚立即回收）；**水晶20 打满后不衰减**；**1A 完成后倒影不恢复彩色**（裂纹 + 30% 淡影；需剧情回归可另加状态）；**演出中 TAB 无效**（避免冻结停表；ESC 暂停/读档仍可，读档从当前镜态继续）；**旧 v9 存档/节点不兼容**；**1B 半途进度离房即清零**（已打满/已觉醒保留）；**v1.3.1 发布版不含本改版**

    - **验证状态（frozen 树终验，全部通过；2026-12-17 16:27–16:40）**：build `make -B` exit 0、**0 warnings**；`-Wall -Wextra` **10**（art 0 / cinema 0 / Ch3 逻辑 3（explore.inc 2、boss.inc 1）/ Ch2 5 / `game.h` 2，同 v1.3.1）；`--selftest` **PASS 71 检查 / 0 失败**（70 `: PASS` + limiter）；`tests/ch3_smoke.cpp` **PASS 6036 passed / 0 failed**（exit 0；全流程 **13,553 帧** / 预算 43,200；**17 AUTO** @ 629 1223 1659 1673 1745 2275 3556 4087 4871 4885 5061 5752 7707 7916 11159 11313 12292；T13 81 / T14 211；自然开场 71 帧；墙钟 ~1.98s）；`ch4_smoke` PASS；`tests/ch3_qa.cpp --all --tag=after` **235 张 / 513 检查 passed / 0 failed**（exit 0；1A 13 + 1B 19 + 其他房 36 + boss 9 + cutscene 18 + lock 9 + ui 19 + affordance 100 + map 12），`art/readme/v1.3.2_ch3/` 已在冻结树重拍（235 PNG、`shot_manifest.txt` 235、README 557 行、8 contact sheet + `contact_all_rooms`（21 房）+ `before_after_1a1b`（11 对）+ 16 精选、`perf_after` 22 / `perf_compare` / `perf_v1.3.1`、`make_contact_sheets.py`；无临时目录；`v1.3.1_ch3/` 未动）；perf（默认参数，22 场景，负载 3.1–3.5）：**1A 7.68–8.03**（idle 7.71 / eyes 7.68 / done 8.03，p95 ≤8.31）、**1B 9.83–11.26**（crystals 9.91 / one_full 9.83 / heart_full 11.06（p95 11.47）/ split 11.26（p95 11.32））、其他房 6.69–10.57（1D 9.56、1O 10.57、2F boss 10.30、1E 8.96、1N 7.91、1J 8.04、2E 8.12、2C 7.52、2B 6.69、1P 6.93、compass 7.22、1G 7.06、1K 6.71）、`map_overlay_2B` 11.47 PASS、`2F_cutscene_500` 14.98 SLOW（既有非动作遗留）；未变房 +0.14–0.65 ms vs v1.3.1 (non-cutscene unchanged rooms)；`--mknodes` **35/35 ok、0 failed；reload 35 ok**（v10；`saves/` n01–n35 + `NODES_README.txt`，`auto.sav`/`slot1.sav` 未动；发行包存档目录仅 `auto.sav` + `settings.dat`）；walkthrough DOCX 重建（51 页 / 36 编号图 + 封面拼图 / 8 编号表 / 25,556 字；封面 + 第 1 站两联图 3/4 + 第 2 站两联图 5/6 + 2F 地图 Word 目检）；最终 art/QA 事实：恢复 v1.3.1 虚空 + 优化锯齿（每缘每坑 11 枚，安全段 72..334 / 470..728，桥口 336..468 无锯齿；QA：坑亮度 9..22（14.0）、b−r>10、b−g>6、星/碎片亮像素 ≥20/坑样本 97/172、桥面 38.7 > 坑+15、上/下锯齿亮像素 886/912 与 349/369、桥口亮像素 0）、Catmull-Rom 编织缆线（1A 环 x520..622×y100..194 + 段 x440..520×y98..140；1B A x130..398×y340..524、B x402..672×y340..524、heart→door x382..442×y104..332）、`THE WAY BACK IS DARK` / `THE SPAN IS WAKING`、撞门浮字在玩家下方（`py<150 → py+44`）、`THE SPAN IS LIT` y=172、1A 演出飘字 y=354；QA 更新缆线/虚空/门提示断言（+9）；此前 4 处 cue/浮字缺陷全部 FIXED。

    - 独立视觉审计（ch3-verifier，16:18–16:30，16:19–16:23 树；重编 art 预览 harness 抓 46 帧 + 像素测量 + 代码走查）：**1A + 1B 水晶/缆线/提示 PASS**（1B 深渊的 16:16 黑+羽化中间版测量已作废，见下）——1A 镜面亮像素 0.69%→DONE 7.91%（无破洞/不碎裂，镜框完整）、红眼红像素 0.24%→3.59%、门区均值 57.5→184.1、缆线区 49.3→151.7（中段）；墙镜反射 +13 均值；N 标签 `THE SPAN IS WAKING`/点亮后隐藏、`[SPACE] CRYSTAL 20 - n / 20` 与浮字带/管线无重叠、分裂 8 锥+光柱+箭头、`THE WAY BACK IS DARK`/标签侧移均验证。详见 `docs/CH3_ART_UPGRADE.md` §11.6。
    - **用户反馈后段改动（16:24 起，supersede 上面的黑+羽化深渊）**：**1B 深渊恢复 v1.3.1 外观**——深紫/青虚空 + 星点/雾光/漂浮碎镜片 + 抬升边沿/内壁 + 上下边沿断裂玻璃锯齿（仅优化锯齿排布：均匀间距、贴齐边沿、裁在坑宽内、避开桥口/矮柱/角落）；桥面/水晶/编织缆线为新版；无怪/无吊灯/旧雕像/旧桥板。逻辑微调同日落盘：`sealedDoorHint(1B,2)` 在 heart.full && !doorLit 返回 `THE SPAN IS WAKING`；`sealedDoorFloat(1B,1)` = `THE WAY BACK IS DARK`；**北门撞门浮字改在玩家下方**（`spawnDoorFloat`: `py<150 → py+44`，否则 `py-26`）——解决 `WAKE THE MIRROR`/`FEED THE CRYSTALS` 上飘压 HUD；`THE SPAN IS LIT` 浮字移到 y=172（避开点亮门白核）；`build_docx.py` 指向 `art/readme/v1.3.2_ch3/shots`，新增 1A/1B 两联图与门对表，`cover_strip.png` 重拍（新 1A 红眼 + 旧 1D/2F）；walkthrough README + docx 重建待 QA 重拍。**恢复虚空版复审（ch3-verifier，16:26 build，2,602–2,609 行）PASS**：深渊内部（90..320×260..385）均值 14.8 / p95 28.9 / 亮像素 0.82%（旧 v1.3.1：13.3 / 24.8 / 0.75%；16:16 黑+羽化中间版 4.0 / 7.7 / 0.04% 作废）→ 星点/雾光/漂浮碎镜片已恢复；锯齿按 art/QA 定稿为**每缘每坑 11 枚**（安全段左 72..334 / 右 470..728，间距 22–24px，336..468 桥口段无锯齿，距角 ≥16px；verifier 在 idle 帧 344–345/456–457 测得的亮列实为边沿星芒/碎镜高光，非锯齿）；下缘玫红锯齿两坑目视无桥口/矮柱/角落冲突；N 门撞门浮字在玩家下方验证（`1A_door_locked` `WAKE THE MIRROR`≈y112、`1B_door_locked` `FEED THE CRYSTALS`≈y118，不压 HUD）；`THE SPAN IS LIT` y=172 避开点亮门白核；perf（16:26 树，负载 3.4–4.4）：1A 7.25–8.11（intro 9.50 / flow 7.58）、1B 9.33–11.59（fast_spin 11.59 最高 / awake 11.16 / split 10.99 / wall_near 11.01 / both_full 10.91）→ 均 <12。（后于 16:27 冻结树刷新：`/tmp/ch3_1a1b_final` 与 `art/readme/v1.3.2_ch3` 均已在冻结树重做；最终行数 2,602 @16:27；详见 2209/2214 两条。）
    - 审计缺陷及最终处置（全部已解决/已验收）：① **性能**：16:19 版 1B 10.09–12.84（awake/split 超/贴 12ms）→ 16:21/16:23 修剪 → 恢复虚空 16:26 版 1B 9.33–11.59 → **冻结树 QA 终版 1A 7.68–8.03 / 1B 9.83–11.26（heart_full p95 11.47、split p95 11.32）/ 其他房 6.69–10.57 / `map_overlay_2B` 11.47 PASS**，仅 `2F_cutscene_500` 14.98 SLOW（既有非动作遗留）；② **N 门撞门浮字压 HUD** → 逻辑改在玩家下方（`spawnDoorFloat`: `py<150 → py+44`）+ `THE SPAN IS LIT` y=172，已修复并 QA 复验（y≈112..134）；③ **`room_1A_intro` t=86 对白压标题面板左缘**：既有 intro 构图，QA 按 t=86 拍摄、可接受（未改代码/美术）；④ **证据过期** → 已全部在冻结树重建：`/tmp/ch3_1a1b_final` 刷新、`art/readme/v1.3.2_ch3/` 重拍（235/513）、`build_docx.py` 指向 `v1.3.2_ch3/shots`、`cover_strip.png` 重拍（新 1A 红眼 + 旧 1D/2F）、walkthrough README 更新、DOCX 重建（51 页 / 36 图 + 封面 / 8 表 / 25,556 字）；⑤ **恢复虚空后的 1B 复审** → PASS（内部均值 14.8/旧 13.3、亮像素 0.82%/旧 0.75%；坑亮度 9..22 实测 14.0；星/碎片亮像素 97/172；桥面 38.7 > 坑+15；上/下锯齿 886/912 与 349/369；桥口亮隙 0 亮像素；每缘每坑 11 枚，安全段 72..334 / 470..728）；⑥ 次要：`1A_done_door_near` 玩家头部略被门光覆盖、1B 南门标签仅摆拍状态可见（真实流程 pair1 已开）——保留为可接受。此前 4 处 cue/浮字缺陷（C20 左/右浮字与 cue 重叠、DRAIN 三次 `ENERGY RECALLED`、`FEED BOTH CRYSTALS` 在充能期不切换）在冻结美术中全部 FIXED，QA README 已标 [FIXED]。
    - **art 冻结与终版验收（16:27–16:40）**：`ch3_scenes_1a1b.h` **2,602 行 / 134,977 字节 / mtime 16:27 / sha256 `a6ec11fba2b806cea26cbec4eec45341f9b5f08ee834b95242788752d6e6d171`**；`ch3_art.h` +15/−3 sha256 `adc36053…830e`；`ch3_paint.h` 不变。art 自报 frozen 树：**make -B 0 warnings、3 个 art 头 `-Wall -Wextra` 0、`--selftest` 71/0、`tests/ch3_smoke.cpp` 6036/0**（lead/QA 冻结树终值：`--selftest` PASS 71/0、`ch3_smoke` 6036/0、`ch4_smoke` PASS）。art 终版 3 次 perf（默认参数，负载 3.3–4.4）：**1A 7.05–8.58（intro 9.27–9.52 / flow 7.42–7.63）；1B idle 9.24–9.74 / both_full 10.73–10.78 / awake 10.80–11.45 / fast_spin 10.77–10.89 / split 10.92–11.10 / wall_near 10.74–10.85 / firing-flow 9.60–10.22 / split-hold 10.83–11.14；`-O2` max 10.49**（均 <12）。`/tmp/ch3_1a1b_final` 已按最终树刷新：MANIFEST 含恢复虚空/锯齿几何、缆线控制点与包围盒、cue 带（C20 在 FULL/DRAIN 隐藏、心脏 y≈248..266、SHIFT y≈340..362 + 环 388、标签 y94..110/侧滑 & S y509..525）、浮字 y（演出 354、`THE SPAN IS LIT` 172、北门撞门在玩家下方）、perf 日志与最终计数；46 帧 + 四张 final 拼图 + 裁切。锯齿以代码为准：**每缘每坑 11 枚**（左 72..334 / 右 470..728，间距 22–24px，336..468 桥口无锯齿）；QA 已验证桥口亮隙 <15px。qa-ch3 已在 16:27 冻结树重拍 `art/readme/v1.3.2_ch3/`（235 张 / 513 检查 / 0 失败；16:16–16:17 旧集为预编织缆线/预虚空版）；DOCX 已重建（51 页 / 36 图 + 封面 / 8 表 / 25,556 字）；终验数字已全部回填（详见 2209 终验）。

    - 事实核对备注：`MIRROR_1A_SOLID_W/H=276/184` @ (262,146) → 262..538×146..330 与设计文档一致（视觉镜面 288×200 为另一矩形，非冲突）；`CRYSTAL8_HIT_RADIUS=30`（子弹命中，设计文档只列 solid R26，此处补记）；1B autosave 三次（每枚水晶20 打满在命中帧、心脏觉醒在光子抵达帧、门亮在 72f 管线末）；`README.md` 下载/最新发布保持 v1.3.1，工作树单列；**16:17 逻辑已修**：`sealedDoorHint(1B,2)` 在 heart.full && !doorLit 返回 `THE SPAN IS WAKING`（与美术标签一致）、`sealedDoorFloat(1B,1)` 改为 `THE WAY BACK IS DARK`（原 `THE MIRROR`）；1B 南门关闭态仅 QA/传送可达（真实流程进 1B 前 pair1 已开）

---

  Ver 1.3.2-dev (补充，未发布，工作树) | 2026-12-26 | 健壮性 / 无障碍设置 / 锁图门禁 / 2F 过场性能（存档仍 v10）
    - 范围声明：post-v1.3.1 工作树继续迭代；**未发版、未 commit/push、版本号仍 `Ver 1.3.2-dev`、存档仍 v10 / `SAVE_GAME_VERSION=10302`**（不改字段/格式；v9 及更早仍不兼容）；v1.3.1 发布包与下载链接不动；本轮为 12-17 1A/1B 改版之上的稳定性/无障碍/门禁/性能补充

    - 存档健壮性（S1/S2/U1；布局仍 v10）：`SaveSystem::writeBytes` 改为原子写——点前缀 `.<name>.tmp` + `fflush/fsync/fclose` → 旧档轮换为 `.<name>.bak`（旧档已坏且已有 `.bak` 时保留好备份）→ `rename` 原子替换 → 目录 fsync；`keepBackup=false` 仅用于 `--mknodes`（`removeSidecars` 清理伴随文件，`saves/` 不留 `.bak`）；读档/槽位摘要主档缺失或损坏时自动回退 `.bak`（槽位标 `BACKUP -`、确认框提示读备份、成功后暂停页 `LOADED FROM BACKUP`）；`unpack` 要求文件长度精确等于 header+payload（截断 / 尾部多字节拒绝），`loadFromPath` 失败整份回滚不污染内存；槽位给出明确原因（`OLD SAVE (v9) - INCOMPATIBLE` / `NEWER SAVE (v11) - UPDATE GAME` / `DAMAGED - CHECKSUM|TRUNCATED|EXTRA DATA|BAD STRUCTURE|…` / `SAVE DATA CORRUPTED` / `TRAILING DATA` / `CHECKSUM MISMATCH (BACKUP FAILED)`）；旧版本槽位不再弹必败的 `LOAD ANYWAY`；AUTO 写盘失败不再静默（HUD 飘字 `AUTOSAVE FAILED` + 暂停页 `AUTOSAVE FAILED - WILL RETRY`，保留 `pendingAutoSave` 并在下一安全边界重试）；手动保存成功在保存界面停 `GAME SAVED` 54 帧（`SAVE_SUCCESS_HOLD_FRAMES`）后自动返回并在暂停页显示 toast，失败留在界面显示 `SAVE FAILED: <原因>`；暂停子菜单（OPTIONS / SOUND / SAVE / LOAD）往返不再重置 BGM 时钟（`pausedSubmenu`）；`startJustEntered` 吸收回主菜单时按住的 ENTER；`SaveMeta.fromBackup/brokenCode/brokenReason` 仅界面诊断、不入 `visit()`；`--mknodes` 不清 `auto.sav`/`slot1.sav`

    - 无障碍设置（OPTIONS 5 行：AIM ASSIST / VOICE LANG / **REDUCE SHAKE** / **REDUCE FLASH** / SOUND）：`GameSettings` 升 v2（`reduce_shake`/`reduce_flash`，默认 0；旧 v1 `settings.dat` 缺键默认 OFF、未知键/坏行忽略；`save()` 复用 `writeBytes` 原子写、不轮换 `.bak`；`--selftest` 往返含两项）；`Game::reduceShakeOn/reduceFlashOn` 为运行态（持久化在 `settings.dat`，**不入存档**）；`applyAccessibility()` 下发 Ch3 / Ch4 / Ch2 关底 Boss（Ch1/Ch2 Boss 整屏 `shakeTex` 位移在 `drawGameplayFrame` 归零）；**只缩放视觉**——Ch3 `v.shakeX/Y=0`、`whiteFlash/4`、`cutsceneView.flashWhite/4`+`shake=0`；Ch4 位移归零、白闪 `effFlashAlpha` ×0.35；Ch2 Boss 爆闪 ×0.35；Ch2 结尾过场 `renderShakeX/Y` + `renderFlashAlpha`（渲染期临时值，不改存档字段）；时间轴/事件帧/碰撞/伤害/掉落/音频/存档全部不变；`HUNTRESS_REDUCE_SHAKE`/`HUNTRESS_REDUCE_FLASH` 仅探针覆盖；默认 OFF 时 QA 222/235 帧与基准完全相同 + 13 张 2F cut_* 帧仅暗角区 ≤1 LSB；已知残余：`ch3_cinema.h` 冻结美术内建白闪（2F DYING 末段 p>0.82、ENDING beat5 `cutCameraAt` ~8px spike）不从 view 缩放

    - 门锁图软锁门禁：新增 `tests/ch3_lock_graph.cpp`（独立无头、不链 SDL、不硬编码门表；读 `ch3::roomDefs()` / `doorPassable()` / 镜·水晶常量）——**1,295 检查 / 0 错误**（静态 734 + 几何 550 + 状态 11；exit 0；~0.2 s）；状态空间 **39,600 态 / 91 目标 / 0 死端 / 最短 25**；9/9 变异自检（third-key、no-key-source、flip-side、flip-target、drop-1m-key、single-key-open、no-cannon-source、red-key-bearer、valid-shift）；`WARN` 2D 无炮 299（可逆、pair 25 已开、非软锁）；与 `ch3_smoke` 真实输入路线互补

    - 2F 过场性能（P1–P4；不改时间轴/画面/音频）：`ch3_cinema.h` 不透明 `fillR/lineA` 走 `SDL_BLENDMODE_NONE`、删两处死填充（hall 整屏底色 / `glass_base_grad` beat≥2）、`vignette` 改 `Ch2EndFX::vignetteBaked`；**新增 Ch3 专用 `ArtFX::fillPolyFast`（不透明 NONE + 模拟 BLEND「跳过 1px 横向跨度」；`ch3_types.h` 的 `fillPoly`/`fillDiamond`/… 与 `ch3_cinema.h::polyA` 改调），原 `ArtFX::fillPoly` 恢复基线（Ch2 `ship_art`/Ch1/Ch4/UI 像素不变）**；`ch2_ending_fx.h` 新增 `vignetteBaked`（原 `vignette()` 保留给 Boss/Ch2）；Ch3 过场像素差 vs 基线仅暗角区 ≤1 LSB（6 帧；其余 0）；Ch2 过场 62/62 帧逐字节相同；**`2F_cutscene_500` 14.98 → 10.95–11.92 ms avg（mean 11.31）/ p95 11.12–12.66（PASS；3/3 avg <12）**；`2F_boss_p3` 10.30 → 8.53–9.29；`map_overlay_2B` 10.43–11.39 PASS；**22/22 场景 avg 6.06–11.92 <12 ms**（1A 6.62–7.64 / 1B 8.66–10.42 / 其他房 6.06–10.34）。主表 = verifier 空载 `-O1` ×3（QA 官方编译命令；load 3.3–4.4；仅 run1 load 4.4 的 2F p95 12.66 与 map p95 12.05 略 >12，run2/3 2F p95 11.65/11.12）；同机配对 `-O1` 基线→终验两轮：2F 14.12/17.25→10.99/11.17、14.07→11.03；2F_boss 9.26→8.60、9.43→8.81；map 10.74→10.64、10.86→10.67；1A 6.77→6.68；1B_heart 9.82→9.76；1B_split 9.96→9.86；初始默认 flags 基线（3 次）1A 7.08–7.34 / 1B 9.53–10.91 / 2F 14.50–14.66 / map 11.26–11.53 / 2F_boss 10.22–10.33 保留；默认 `-O0` 终验受并发负载波动（2F 11.59–12.53）不列主表

    - Ch3 / Ch4 / Ch2 / 音频小修：① 1A 提示/世界 cue/触发统一 **r96**（`mirrorPromptVisible()`；`(400,481)` 无提示无 cue、`(400,470)` 提示+触发；`ch3_scenes_1a1b.h` 仅 2 行 cue 判定修正 → 仍 2,602 行 / **134,942 字节 / sha256 `79d5d465…ddd0a9`**）；1B 打未分裂心脏三态 `FEED THE OUTER CRYSTALS` / `THE HEART FEEDS THE SPAN` / `THE HEART IS AWAKE`（删 `THE HEART IS SEALED`）；`Ch3Mirror::autoSave` 死字段删除；`interactWas` 非存档 + `suppressHeldInput()`（finishLoad/倒计时/enterRoom/qaTeleport/1A 冻结/死亡）——读档/恢复/进房按住 E 不误触；② Ch2 结尾 `warpLens` 震屏二次叠加修复（传 `lensSX+shakeX, lensSY+shakeY, warp, 0, 0`；bg/actor 均 1×；`cameraAt()` 未改、开场无夹边；`--cutscene-qa` 62 帧逐字节不变）；③ Ch4 `drawScreenFx` 消费 `flashTimer`（环破 20 / 井壳 40，α=min(255,flashTimer×4)；FINISHED 仍 `drawFinalFlash`）；④ 音频 10 个 gameplay SFX 确定性 3-take 变体（`sndShoot/sndEnemyShoot/sndHit/sndBossHit/sndCrystalLocked/sndPrismImpact/sndPrismChain/sndLockBreak/sndPhotonArrive/sndCrystalHit`；±0.5 半音 / ±1.5 dB，后两者 ±0.3 / ±1.0 微差；全部过场 SFX 排除 → `--cutscene-audio` WAV sha 不变 `efd37a24…932d`）+ voice ducking 平滑包络（attack 10 ms / release 90% 380 ms；可选 `duckBgm` 未接）

    - 验证（2026-12-26 工作树终验）：`make -B` exit 0、**0 warnings**；`-Wall -Wextra` **10**（与 12-17 同拆分：art 0 / cinema 0 / Ch3 逻辑 3 / Ch2 5 / game.h 2）；`--selftest` **PASS 94 项 / 0 失败**（70 原 + 16 存档健壮性 + 6 BGM 连续性 + 1 无障碍 + limiter）；`tests/ch3_smoke.cpp` **6076 passed / 0 failed**（13,553 帧 / 17 AUTO；T13 102 / T14 219；T10 +11）；`tests/ch3_lock_graph.cpp` **1,295 / 0**；`tests/ch4_smoke.cpp` **15 / 0 PASS**；`tests/save_system_test.cpp` **122 / 0 PASS**；`tests/audio_sfx_variation.cpp` **69 / 0 PASS**；`tests/accessibility_test.cpp` **78 / 0 PASS**；`tests/ch3_qa.cpp --all` **235 shots / 513 checks / 0 failed**（exit 0；**222/235 帧与 12-17 基线完全相同 + 13 张 2F cut_* 帧仅暗角区 ≤1 LSB**）；`--mknodes` **35/35 ok + reload 35 ok**（v10；无 `.bak`）；`--cutscene-qa` 62/62 帧与基线逐字节相同（P2 收窄为 Ch3 专用 `fillPolyFast` 后恢复）/ `--cutscene-audio` 4680 帧 78.0 s（sha 不变）/ `cutscene_audio_preview` PASS

    - 性能终验口径（2026-12-26）：主表 = verifier 空载 `-O1` ×3（QA 官方编译命令；load 3.3–4.4；1A_idle 6.62/7.00/6.72）：`2F_cutscene_500` 10.95–11.92 avg（mean 11.31）/ p95 11.12–12.66；`2F_boss_p3` 8.53–9.29；`map_overlay_2B` 10.43–11.39；1A 6.62–7.64；1B 8.66–10.42；其他房 6.06–10.34；22/22 avg 6.06–11.92 全 <12；仅 run1 load 4.4 的 2F p95 12.66 / map p95 12.05 略 >12（run2/3 2F p95 11.65/11.12）；代表 run2 = `perf_after.txt`（tag=after；2F 11.07/11.65）；`perf_compare.txt` 已重建（2F 13.93→11.07 代表值；paired `-O1` 14.12/17.25→10.99/11.17，二轮 14.07→11.03）；初始默认 flags 基线保留（1A 7.08–7.34 / 1B 9.53–10.91 / 2F 14.50–14.66 / map 11.26–11.53 / 2F_boss 10.22–10.33）；默认 `-O0` 终验受并发负载 2F 11.59–12.53 不列主表

    - 文档校正（Lead 终验反馈）：QA 复跑不是 235/235 逐字节相同，而是 **222/235 帧完全相同 + 13 张 2F `cut_*` 帧仅暗角区 ≤1 LSB**（P4 `vignetteBaked`；约 8.6–11.3 万像素，均在 r≥0.71 暗角（暗角蒙版自 r≈0.52 起））；`accessibility_test.cpp` 最终 **78/0**；P2 改为 Ch3 专用 `fillPolyFast`；全部文档已按此更新。

    - 文档：README（Unreleased 小节：存档健壮性 / 无障碍 / 锁图门禁 / 2F 性能 / Ch2·Ch3·Ch4·音频修复 / 12-26 终验数字；Controls 加 OPTIONS 行；Save system/Save robustness；Developer commands 加新门禁；Project Structure 52 headers + 新测试；v1.3.1 历史保持）；CLAUDE（当前焦点 12-26 条 + 脆弱点：存档健壮性/设置无障碍/Ch4 白闪/音频/2F 性能/门锁图/Ch2 warpLens；文件表行数与测试行刷新；检查清单 T0–T14 + lock_graph + 新测试）；`docs/CH3_1A_1B_REDESIGN.md`（r96/三态/边沿/自动存档健壮性/§8 错位条目归位/§9 12-26 终验）；`docs/CH3_EASTERN_PALACE_REFERENCE.md`（4 处 pending 清掉 + D36 终验 + §8.3 锁图门禁 + §10.2 命令 + 12-26 变更记录）；`docs/CH3_EASTERN_PALACE_REMAKE.md`（§11.7 新增 12-26 工作树段 + §10 清单 + 变更记录修正 §11 引用）；`docs/CH3_ART_UPGRADE.md`（r96/DONE 提示/三态/§11.7 12-26 pass + 新 art 哈希）；`docs/CH3_MAP_COMPASS.md`（§12 12-26 终验 + map_audit 历史外部审计说明）；`docs/CH2_ENDING_CUTSCENE.md`（warpLens 修复 + 无障碍 §8.4 + 文件表快照注）；`docs/第三章镜宫流程_大白话.txt`（日期/适用版本/OPTIONS/存档备份/末尾门禁双口径）+ **DOCX 重建**（36 编号图 + 封面 / 8 编号表 / 37 嵌入图；LibreOffice 61 页，旧 12-17 版同为 61 页；Word 页/字数未复测）；`art/readme/v1.3.2_ch3/README.txt`（2026-12-26 工作树段 + 新门禁命令 + perf 注）；`art/readme/ch3_walkthrough/README.txt` + `build_docx.py`（日期 2026-12-26 / 适用版本注）

    - 未发布状态：`v1.3.2-dev` 仍为工作树开发版；`v2.0.0/Release Version/` 仍只有 v1.3.1；不改 `SAVE_GAME_VERSION` / 不改 `Ver` 字符串 / 不改存档布局

    - BUGFIX: Ch2 结尾过场 `warpLens` 在 `composeCamera` 已施加震屏后再次叠加 shake → 背景/地板/穹顶位移约 2×；改为传 `(lensSX+shakeX, lensSY+shakeY, warp, 0, 0)`，bg/actor 均恰好 1×、透镜中心对齐源帧黑洞；62 帧逐字节不变

    - BUGFIX: Ch4 `drawScreenFx` 声明了 `flashTimer` 但从未消费（环破 20 / 井壳 40 只有值不显示）→ 非 FINISHED 时叠 `min(255, flashTimer*4)` 白闪（与 `drawFinalFlash` 同式），`ch4_smoke` 新增真实事件 + 暗帧注入亮度验证

    - BUGFIX: 1A 世界 cue 用 `dist ≤108`（r96+12 环带）而提示/触发用 r96 → `(400,481)` 等位置出现 cue 却不触发/无提示；统一改 `m->inInteractRange`（r96 单一事实源），`mirrorPromptVisible()` 同步；QA 222/235 帧完全相同 + 13 张 2F cut_* 帧仅暗角区 ≤1 LSB

    - BUGFIX: 读档/暂停恢复/进房/1A 冻结解冻时按住 E 会在首帧产生幻影互动（开箱/触发镜）→ `interactWas` 边沿同步 + `suppressHeldInput()`；`ch3_smoke` T10/T13 覆盖

    - BUGFIX: 1B 心脏未分裂时打它显示已失效的 `THE HEART IS SEALED` → 三态 `FEED THE OUTER CRYSTALS` / `THE HEART FEEDS THE SPAN` / `THE HEART IS AWAKE`

    - BUGFIX: 主档损坏时只能读失败；AUTO 写失败静默；保存成功后 `GAME SAVED` 被立刻关屏吞掉；旧版本槽位仍弹必败 `LOAD ANYWAY`；暂停进入 OPTIONS/SOUND/SAVE/LOAD 返回后 BGM 时钟重置 → `.bak` 回退 + 明确原因 + AUTO 失败告警/重试 + `GAME SAVED` 54f + 禁 `LOAD ANYWAY` + `pausedSubmenu` BGM 连续

    - BUGFIX: 同一帧三炮/连续射击同参数同相叠峰、对白 ducking 硬切（块量化）、`--cutscene-audio` 与游戏 SFX 共用随机源风险 → 确定性 3-take 变体（过场 SFX 排除）+ 逐采样 ducking 包络；WAV sha 不变、`audio_sfx_variation` 69/0

    - BUGFIX: `2F_cutscene_500` 14.98 ms 长期 SLOW（不透明填充走 BLEND 慢路径 + 死填充 + 带 mod 的全屏 vignette）→ P1–P4 无损/≤1 LSB 优化至 10.95–11.92 ms（mean 11.31；`-O1` ×3 主表；默认 flags 基线 14.50–14.66；同机配对 `-O1` 14.12→10.99）PASS

    - BUGFIX: P2 最初改全局 `ArtFX::fillPoly`（不透明 NONE + 1px 跨度模拟）→ Ch2 过场 58/62 帧出现稀疏星芒/微尘像素差（Ch2 `ship_art` 描边也走该函数）；收窄为**新增 Ch3 专用 `ArtFX::fillPolyFast`**、原 `ArtFX::fillPoly` 恢复基线，`ch3_types.h`/`ch3_cinema.h` 改调 Fast → Ch2 `--cutscene-qa` 恢复 62/62 逐字节相同，2F 性能保持；Ch3 QA 的 13 张 2F `cut_*` 帧仅暗角区 ≤1 LSB（`vignetteBaked`）

    - BUGFIX: `docs/CH3_EASTERN_PALACE_REMAKE.md` 交叉引用 `ART_UPGRADE §13` 断链、`CH3_1A_1B_REDESIGN.md` §8 三条落在 §9 之后、`CH3_EASTERN_PALACE_REFERENCE.md` 4 处 pending 与同文终验矛盾、README `49 headers`/Word `35 images`/CLAUDE `T0–T11` 与 `explore.inc` 行数过期 → 本轮全部同步

---

  Ver 1.3.2-dev (补充 2，未发布，工作树) | 2026-12-26 | 全项目 UI / 美术 / 过场美术优化（"冷玻璃 · 静信号"）
    - 需求与范围：按用户要求做一次覆盖全项目的 UI / 美术 / 过场美术整理，重点解决第三章"太杂乱、颜色太多、要素太多、可互动与不可互动分不清、整体风格和前两章差距过大"；**以第二章的深空冷静克制为基线**，让第三章在保留"镜宫"华丽的同时回到同一种太空冷感。本轮**只改游戏代码 + 重新编译 + 填写开发日志**；不改玩法/碰撞/时序/RNG/存档布局/音频触发/输入/提示文案/过场字幕与时间轴；不发布、不改版本号（仍 `Ver 1.3.2-dev`、`SAVE_FORMAT_VERSION=10`、`SAVE_GAME_VERSION=10302`）、不 commit/push；`README.md`/`docs/`/`art/readme/v1.3.2_ch3/` 未更新（历史基线保留）。
    - **DOCX 冻结（用户要求）**：`docs/第三章镜宫流程_大白话.docx` 标记为**只读交付物**——`chmod 444`（`-r--r--r--`，mtime 仍 2026-12-26 01:20:06，大小 8,525,139 bytes，sha256 `b4754570715d0477aeca48956cf5e8af611ce55576e1c839c02bbed735ba54ec` 未变）；`art/readme/ch3_walkthrough/build_docx.py` 增加保护：目标存在时默认拒绝写入并打印 `FROZEN:`，只有显式 `HUNTRESS_WALKTHROUGH_DOCX_REBUILD=1`（用户明确要求）才会重建；`art/readme/ch3_walkthrough/README.txt` 与 `CLAUDE.md` 文档表加入冻结说明。以后任何美术/QA/文档轮次都**不要自动重建或覆盖它**。

    - 共享美术方向「Cold Glass, Quiet Signal / 冷玻璃 · 静信号」：
      · 语义色严格化（沿用并落实 D34）：**AMBER/GOLD（暖香槟）= 可互动/就绪/收集/焦点**（宝箱、钥匙、门锁/钥匙孔、拉杆/开关、火盆、可击碎罐的提示、可踩砖、事件镜/水晶、拾取物、世界键帽、HUD 钥匙/碎片、菜单选中项、地图目标/当前/路径）；**FRAME/SILVER/STEEL/CYAN（冷）= 结构/可走/非互动装饰**（镜框、拱券、柱、吊灯、雕像、旗帜、壁镜、祭台、马赛克、地砖纹样、灯池）；**EMERALD/MINT = 已解开/充能/苏醒的能量信号**（1A/1B 管线、水晶、点亮的门）；**CRIMSON = 危险/陷阱/免疫/敌弹**；**VIOLET = 镜/回声/单向**。暖金不再用于任何非互动装饰。
      · 降噪：`ch3_paint.h` 全局 `glow()` ×0.62、`star()` ×0.58（新增 `glowKey()/starKey()` 供焦点用）；`ch3_art.h` 重写外框/地面/主题/道具/门/提示；`ch3_scenes_1a1b.h`、`ch3_cinema.h` 自重绘并同步降 bloom/粒子/笔触密度；第三章从"玫瑰金珠宝盒"改为"黑玻璃 + 冷锡银 + 冰青 + 少量暖香槟焦点"。
      · 保留华丽：拱券/镜框/立柱/吊灯/星盘/马赛克等仍以多层冷银/冰青线脚与轮廓呈现（更少圈层/更少平行金边与钉珠）；第三章各房平均 edge 11.15→7.19、hiEdge 15.20→9.18、warm 6.64→1.30%、lum 37.75→23.81（Ch2 参考 lum 16–20 / edge 3.8–5.7，Ch3 仍比 Ch2 多一层镜宫纹样，但已回到同一冷暗语域）。

    - 第三章探索美术（`ch3/ch3_art.h` 7,835 行 / 425,153 bytes / sha256 `558bb0ce7dea5b6b…`；`ch3/ch3_paint.h` 2,484 行 / sha256 `c3e2b79c9432…`）：重写 `drawBackdrop`（近黑海军蓝 + 低 alpha 冷舞台辉光）、`drawOuterFrame`（冷黑玻璃/冷锡银 proscenium：2 层冷钢檐口 + 6 个中央凹板 + 稀疏齿饰、柱身 3 浅槽 + 1 黑玻璃光槽 + 3 道冷锡箍 + 涡卷柱头；**删除全部 6 个暖烛台/溢光、金钉、金角饰、暖棕檐口/柱头/地唇**，保留 HUD 安全区 x62..150 / 650..738 y60..82 安静）、`drawFloorBase`（近黑玻璃地、9×11 低 alpha 网格、单冷嵌线，砍掉高光/暖光池）、`drawGlossReflections`（按门态冷光，钥匙锁仅留极弱琥珀提示）、21 房 `theme1A–2F`（环/层减少 30–40%；1G 90 星尘+18 星点→冷星座；1O 24 火星→0，火盆只在点亮后暖；1E 5 色棱镜扇→3 冷三角 + 4 微光；1P 8 浮尘→5、10 微光→3；1K 星盘 3→2 环、36→24 刻度、12→8 星座、8→4 月；2D 金线→2 道克制绯红弧；2B/2C 候选砖统一冷石座 + 静默琥珀箭头/按纹，保持 D33 中立不预高亮；1N 宝库环/钥匙孔/中心只在 `cleared&&!chestDropped` 时琥珀，守卫期紫/冷、开箱后银）、门（冷钢框；小/大钥匙锁 = 琥珀/金钥匙孔+钥匙图标；开=冷青；封=冷/紫/2D 绯红/1B 冷青；单向=紫；伏击/Boss=绯红；标签语义色）、道具（吊灯→冷锡轮 + 6 冷冰灯 + 3 水晶坠；壁镜/旗帜/悬匣/祭台/基座/雕像/骑士/骨堆/阶梯/轨道/棱镜方柱 全部冷化去金；1E 棱柱改暗玻璃/冷锡结构；2B/2C 轨道/滚球→冷锻铁 + 克制绯红符文；1C 中央祭台/马赛克/壁镜冷化，只保留右侧宝箱为暖焦点；1D 六罐改冷青瓷/钢/紫灰 + 锡口，隐藏开关罐保留琥珀底符环，普通罐仅靠近时显琥珀符/边，1M 钥匙罐 idle 仅冷刻钥匙孔、靠近才琥珀）、敌人/拾取（Stalfos/Popo/Skull/Eyegore 冷银/冰；钥匙搬运者保留金钥匙+`KEY BEARER`；Pickup 光晕由青改琥珀；PrismShard 改暖象牙/琥珀受光面；Chest 保持暖焦点）、`drawChandelierCool` / `drawOverhead` / `drawDarkPass` / `drawOverlays` / `drawMosaic` / `drawTitleCard`（冷烟玻璃牌匾 + 冷锡倒角，仅 "CHAPTER 3" 一点暖焦点）/ `drawInteractionCues`（琥珀键帽/标签/环；`BIG KEY REQUIRED` 玫瑰→琥珀/金；开关/守卫徽章侧置/翻下，避开 "A SWITCH!" 浮字与顶墙 banner；1M/1O cue 翻到 y<188 以下，避免压门/横幅）。
    - 1A / 1B（`ch3/ch3_scenes_1a1b.h` 2,733 行 / 145,921 bytes / sha256 `493e0857f05e2bf1…`）：1A 空厅保持极静，巨镜为唯一仪式焦点——冷锡/银多层框 + 黑玻璃倒影，gems 冰蓝 idle、仅进入互动半径/提示时转琥珀/象牙，红眼用克制血红玻璃 + `glowKey` 保持 r/g 1.89、眼区 2.86；裂纹 13 放射 + 2 弧、冰白、不碎裂；能量管线改细钢鞘 + 单条淡薄荷线（emerald）；门/终端冷钢；地板 3 冷环 + 8 短刻 + 单侧冷嵌（删除侧圆章/金星）；intro/overhead 冷化。1B 深渊恢复并冷化：深靛紫虚空 + 20 星/5 冰片/坑（QA star/shards 128/259、pit 15.92、b−r 27.7、b−g 27.4）、上下断齿均冰/银（顶 870/894、底 337/350、桥口 0）、桥面暗海军蓝玻璃 + 冷钢栏 + 冰鼻（deck 35.95 > pit+15）；电缆改暗钢鞘 + 细薄荷能量线（A/B 沿桥栏走、heart→door S 弯），idle 暗、充能/觉醒才亮；水晶20 冷冰→薄荷（idle 51→charging 162.9/full 149.9），水晶8 冷→薄荷（61.1→172.4，split 128.6；8 棱锥让路）；壁镜冷锡框（idle 20.9→near 44.6）；门：N 点亮薄荷、S 回门冷青；S 门标签只在 S 门附近显示（出生点隐藏），持续文字层压到"顶部提示 + 底部提示/近距 cue"。
    - 2F 镜之布莱萨 + 结尾过场（`ch3/ch3_cinema.h` 6,304 行 / 367,720 bytes / sha256 `23273ad04245…`）：`moodFor` P0 冰青/银、P1 静紫/钢、P2 克制绯红/墨（无霓虹粉/品红洗屏）；竞技场改为黑玻璃 + 冷锡/银镜框 + 冷钢骑士剪影 + 冷晶吊灯/悬饰/地纹，装饰密度降 ~35–45%；Boss 弹幕/镜片环/激光/预警/ECHO 分身/玩家棱镜光束重新配色（敌弹克制绯红/玫瑰 + 深描边 + 亮核 + 短拖尾；玩家冰白/青；预警琥珀/红保持最亮；分身紫/冰）；Boss 条改墨玻璃 + 冷钢发丝 + 冰白名 + 绯红 HP + 相位 pip，登场/转阶段牌匾冷化；**结尾过场**保留全部 beat/帧段/机位/6 条字幕与时间轴/音频：黑玻璃大厅 + 紫/墨帷幕 + 冷晶吊灯 + 稀疏冷尘；镜面为冷虚空/黑玻璃 + 银裂 + 冷雾，暖象牙/香槟只给手、白线、Bryssa 倒影与余晖；余晖改冷海军蓝/靛 + 暗银碎镜 + 小象牙核/余烬（非棕褐）；字幕冰白 + 语义色说话人（Mirror Bryssa 克制绯/玫瑰、Bryssa 青、Martha 琥珀）；白闪段结构不变。量化：boss lum 43.28→29.00 / edge 12.89→7.76 / hiEdge 17.16→10.61 / warm 7.69→2.34% / gold 0.40→0.08%；cutscene（18 帧均）warm 10.34→0.06% / gold 1.91→0.02% / edge 5.77→3.45 / hiEdge 7.15→3.78；分 beat：0–1 lum 20.4–21.7 / edge 4.05–4.73，beat2 28.2/33.2，beat3–4 35.2–36.6 / edge 5.10–5.49 / hiEdge 5.43–6.34，afterglow lum 29.7 / edge 1.12；白场 860/900/1040 不变。
    - 第三章 HUD / 提示 / 地图（`ch3_paint.h` HUD 段 L1903–2484 + `ch3_map.h` 2,633 行 / 124,264 bytes / sha256 `86033b6cf946…`）：顶栏改墨玻璃 + 冷钢发丝 + 冰青；红心、琥珀钥匙/大钥匙/碎片（共享 `drawSmallKeyIcon`/`drawBigKeyIcon` 改暖；`shardAccent` 琥珀/青/紫）、冰青房间块、冷终端棱镜炮读数（READY/CHAIN 琥珀、LOCKING/SEARCH 青、RECHARGING/冷却 暗绯红；保留全部状态字/遥测/20 段条）；去掉玫瑰金倒角/宝石/钉珠。底部条：墨玻璃 + 冷钢发丝；交互提示（`[KEY] …`、TOUCH TO UNLOCK、STEP ON、SHOOT THE URN）琥珀键帽+琥珀字；状态/条件提示（LOCKED / BIG KEY REQUIRED / THE DOORS ARE SEALED / FEED BOTH CRYSTALS）冷玻璃+冰字；去掉重复 SHIFT；bossMode 控制条去掉 `[E] OPEN`（WASD/SPACE/SHIFT + ESC）。房间 toast 缩为 420×48 冷牌（y88–136），1J/1N 及战斗/交互闪光期不显示（房间名仍在顶栏），安静房间保留；解决 1J/1N 文本叠层。地图覆盖层改冷战术玻璃：深墨底、冷钢/青房间砖与门、琥珀目标/当前/路径、绯红锁/伏击/Boss、薄荷已清、紫单向；标题冰白+青、无金匾；门锁 = 绯红锁线/徽章 + 琥珀钥匙孔/钥匙图标；房间名 21 个全部适配（1D/1N/1C/1B 两行，2F 单行）；进度条/计数放大到 scale 2；**图例重做为 3 行 scale 2**（DOORS: OPEN/SMALL KEY/BIG KEY/SEALED/ONE-WAY/AMBUSH/BOSS；MARKS: CHEST/MAP/COMPASS/BIG KEY/SMALL KEY/SHARD/BOSS；[YOU] YOUR ROOM / ✓CLEARED / PATH / TARGET；概念/图标保留，过长标签缩写如 BOSS SEAL→BOSS、SHARD CHEST→CHEST、PALACE MAP→MAP、FLOOR SHARD→SHARD，去掉装饰性小字）；`[TAB] MAP` 与罗盘 chip 改冷切角墨 chip；罗盘/路径/目标/2F 门控/2A 到达提示/1A/1B 无标记/优先级全部不变；**`[YOU]` 徽章移到房间砖标题行（代码右侧）**——修复独立审计 P1（原位置压住 1C 砖底边 / 2E 砖右上角与边框；现在 1F/2F 均在砖内，不再遮边框/房间名）。量化：in-room UI warm 7.24→1.34% / edge 12.28→8.05 / hiEdge 16.44→10.20；map warm 5.29→0.93% / hiSat 63.62→40.21 / edge 11.66→8.99 / hiEdge 14.43→10.78；全量图仍因 scale-2 图例/标题/砖块较密，单帧 edge 12–16（可读性优先的取舍）。
    - 全项目 UI / 菜单 / 读档 / 对话 / 旁白 / 各章 HUD（新增 `ui_style.h` 231 行；改 `ui.h`、`save_menu.h`、`narration.h`、`dialogue.h`、`ch2/ch2_hud.h`、`game.h`、`ch4/ch4_nest.h` HUD、`ch2/ch2_boss.h` HP 条、`Makefile` 依赖）：统一为 "HUNTRESS terminal, cold with warm focus"——墨玻璃/切角面板 + 冷钢发丝 + 冰白标题 + 琥珀选中/焦点 + 薄荷启用/成功/能量 + 青信息 + 绯危险。
      · 主菜单：冰白 HUNTRESS/副题、冷钢规则、琥珀选中行/光标、冷墨玻璃菜单板、`Ver 1.3.2-dev`；章节选择：5 行（CHAPTER 1–5 + 副题 + OPEN/LOCKED）、琥珀焦点、冷面板；OPTIONS/SOUND：5 行/音量条（琥珀值/青 EQ cut/冰零线）、ON=薄荷/OFF=钢；暂停：冷面板 + 对话历史（语义角色名：Bryssa 青 / Martha·Vera·Nora 琥珀 / Mirror Bryssa·Chorus 等克制绯红 / Ally·电台 薄荷冰；正文冰白；选中项琥珀）；GAME OVER（克制绯红）、MISSION COMPLETE（冷玻璃/琥珀）、倒计时（冰白大数字 + 绯红环）、确认框/保存状态/文件浏览器、Pulse 教程/NightElf 说明弹窗/球体吸收提示全部冷化。
      · 读档/存档槽：**修复溢出**——两行详情列（line1 = 章节/段落 + SCORE + HP；line2 = 版本 + 日期时间），`fit(43)` 硬上限；实测最长行 `DEEP SPACE / CORRIDOR  SCORE 12345  HP 3.5` 右缘 x=725（行右 748 / 面板 758）；完整日期时间、`BACKUP` 标记、`OLD SAVE (v9) - INCOMPATIBLE`、`NEWER SAVE (v11) - UPDATE GAME`、`DAMAGED - CHECKSUM` 均不裁切（OLDER 557 / NEWER 581 / DAMAGED 437 / date+BACKUP ~608）；保留旧 `fillSlotInfo()` 字符串与全部槽位语义/确认框/状态条。
      · 旁白（`narration.h`）：墨玻璃面板 + 冷角括号 + 象牙/冰白正文 + 琥珀当前页条/钢点；36 字符换行/翻页/ENTER/语音触发不变。对话（`dialogue.h` draw-only）：角色名语义色 + 冰白正文 + 左实右淡墨底 + 青边标；位置/换行/打字机/淡出不变。**Ch3 开场 12 页与收束 5 页文字未改**。
      · HUD：`HUDBase`（Ch1/Ch2 共用）改墨玻璃/冷钢；红心（含半心）、薄荷能量、冰白分数、绯红 Boss 条；Ch1 base HP 由绿段改绯红段（统一"生命=红"）；Ch2 关底 Aggregatrix HP 条改冷板 + 绯红 HP + 冰白名 + 相位 pip（`ch2_boss.h::drawHPBar`，保留全部阶段/血量逻辑）；Ch4 HUD 改 score slate + 心/状态面板 + 钢区域牌（THROAT/CHURCH/CORE GATE/CORE WELL/COLLAPSE）+ 绯红 ESCAPE + Boss slate + 薄荷 CHECKPOINT + PULSE slate（仅 drawHUD，玩法/数值/位置不变）。
      · 暂停页世界飘字残影修复：新增 `suppressWorldFloats()`（paused/gameOver/模态弹窗期间不画世界层 FloatingText，状态不变）+ 额外墨色 scrim；`06_autosave_failed` 只保留 `• AUTOSAVE FAILED - WILL RETRY`（y=505，不再有世界层 `AUTOSAVE FAILED` 残影）；`07/08` 的 `LEVEL UP!` 残影消失；`05` 路径上移 6–8px、长路径 `fitTail(58)`。
      · `dumpScreens` 诊断截图扩到 01..22（原 01–05/09 文件名/内容口径不变；新增 10_chapter / 11_narration / 12_gameover / 13_mission_complete / 14_sound / 15_slot_states / 16_slot_confirm / 17_pause_history / 18_ch1_hud / 19_ch2_hud / 20_ch2_dialogue / 21_countdown / 22_narration_ch4），`--selftest` 仍 94/0。
    - 第四章「巢穴」美术整理（`ch4/ch4_nest.h` 3,973 行 / 209,374 bytes / sha256 `f56210f3a653…`；只改绘制，保留既有 12-26 无障碍/白闪与 `drawHUD`）：喉道（黑曜/暗红有机腔、肋拱、细钢管道、稀疏琥珀警示灯/余烬）、教堂（尖拱/细柱/青紫玫瑰窗/冷光柱/声波/尘）、闸门（钢叶/细铆带/琥珀缝/链条/巨阀轮/绯红频闪）、深井（冷紫海军蓝太空/星点/吸积盘/钢格环/空中心）、崩塌逃亡（钢舱壁/桁架/克制绯红频闪/余烬）、结局（冷太空/黎明）；玩家/僚机冰银+青舱盖+琥珀点缀；敌机/弹幕/障碍冷核/绯红/琥珀/青语义；Fornax（冷钢甲 + 琥珀炉心/冷却塔弱点击破）、Chorus（冷钢管风琴 + 玻璃管 + 青核）、Portcullis（钢闸/锁链 + 琥珀核心/弱链 + 克制绯红激光网）、Proliferatrix（紫黑卵 + 琥珀凹点）、Well（冷黑洞 + 暖光子环，呼应 Ch2 结尾）、Rescue/Exit/Final（断机 + 薄荷生命脉冲/琥珀光柱/克制警报；出口琥珀金；结局冷太空+黎明）。**BUGFIX（视觉）**：`drawRescue`/`drawFinalFlash` 的 alpha 叠加补 `ArtFX::BlendGuard`——此前渲染器处于 NONE 模式，RESCUE 警报是平铺不透明红、FINISHED 忽略 REDUCE FLASH；公式本身（ring20/crack40、flashTimer×4、effFlashAlpha ×0.35、WELL 覆盖）不变。real play FINISHED（flashTimer=60→α240）仍近白，debugSkipTo(FINISHED) 显示黎明；RESCUE 半透明 22/40（reduce 8/14）。Ch4 perf（自测 SW，含 HUD）：1.79–2.69 ms（基线 0.64–1.95）。
    - 语义飘字整理（`ch3/ch3_glass_palace_explore.inc` / `ch3_glass_palace.h`，仅 RGB）：危险/伏击/陷阱/免疫/坠落 = 克制绯红（`THE DOORS SEAL`/`THE MIRROR BITES BACK`/`DEFEAT THE STALFOS`/`DEFEAT THE SKULLS`/`A TRAP!`/`IMMUNE`/`THE MIRROR TAKES YOU`/`FALLEN`）；交互/收集/可踩 = 琥珀（`THE TILE IS CLEAR - STEP ON IT`/`A SWITCH`/`A KEY!`/`ENERGY TRIGGER SHARD`/`SMALL KEY`…）；能量/解谜/开门 = 薄荷（`THE FLOOR ANSWERS`/`THE WAY OPENS`/`A DOOR OPENS`/`+2 HP…`）；镜/单向 = 紫（`ONE-WAY MIRROR`）；`THE GLASS CRACKS` 转亮绯红；`THE HEART AWAKENS`/`THE SPAN IS LIT` 等保持薄荷。
    - 文件与职责（本轮变化；完整哈希见本节末）：新增 `ui_style.h`；`ch3/ch3_paint.h`（调色板/克制度/图标/锁定与光束语义/HUD 段）、`ch3/ch3_art.h`、`ch3/ch3_scenes_1a1b.h`、`ch3/ch3_cinema.h`、`ch3/ch3_map.h`、`ch3/ch3_glass_palace.h`、`ch3/ch3_glass_palace_explore.inc`、`ch2/ch2_boss.h`、`ch2/ch2_hud.h`、`ch4/ch4_nest.h`、`game.h`、`save_menu.h`、`narration.h`、`dialogue.h`、`ui.h`、`Makefile`；`art_fx.h` / `ch2_ending_fx.h` / `ch2_ending.h` / 测试文件 / 存档布局 / 音频触发均未改；`ch3_art.h` 7835 行 sha `558bb0ce7dea…`；`ch3_scenes_1a1b.h` 2733 行 sha `493e0857f05e…`；`ch3_cinema.h` 6304 行 sha `23273ad04245…`；`ch3_map.h` 2633 行 sha `86033b6cf946…`；`ch3_paint.h` 2484 行 sha `c3e2b79c9432…`；`ch4_nest.h` 3973 行 sha `f56210f3a653…`；`game.h` 7330 行 sha `929487ade885…`；`ch2_boss.h` 1716 行 sha `2bbc59b14863…`；`ui_style.h` 231 行；`dialogue.h` 349 行；`save_menu.h` 481 行；`narration.h` 211 行。
    - 验证（2026-12-26 最终冻结树；`shooter` 已重新编译，二进制 4,117,400 bytes / sha256 `a4139e8162d98037…`；含最后的地图 `[YOU]` 徽章修复，之后重跑全部门禁）：`make -B` exit 0 / **0 warnings**；`-Wall -Wextra` **10**（与基线同数：ch2_boss 1、ch2_wingman 2、ch2_ending 2、ch3 explore.inc 2、ch3 boss.inc 1、game.h 2；**本轮重绘/新增的 Ch3 art/1a1b/cinema/HUD/map、UI、Ch4 全部 0 warning**）；`--selftest` **94 PASS / 0 FAIL**；`ch3_smoke` **6076 / 0**（13,553 帧 / 17 AUTO；T13 102 / T14 219）；`ch3_lock_graph` **1,295 / 0**（9/9 变异，39,600 态/91 目标/0 死端）；`ch4_smoke` **15 / 0**；`save_system_test` **122 / 0**；`audio_sfx_variation` **69 / 0**；`accessibility_test` **78 / 0**；`ch3_qa --all` **235 张 / 513 检查 / 0 失败**（exit 0；**未改测试**，所有旧亮度/语义断言继续通过；`--all` 含 bench；地图修复后复跑仍 513/0）；`--mknodes`（临时 `HUNTRESS_SAVE_DIR`）**35 ok / reload 35 ok**；`--cutscene-qa` **62/62 帧与基线逐字节相同**（Ch2 结尾未动；地图修复后复跑仍 62/62）；`--cutscene-audio` WAV sha256 `efd37a249d94b5cfb6928149acb4b8c005f29dadaa971803d2ac03654f51932d` 与基线相同；`--selftest` 截图 01..22 正常。
    - 性能（最终代码 clean `-O1` 官方 QA 编译 ×3；22 场景）：**全部 avg 4.41–9.81 ms（<12）；全部 p95 4.64–10.09（无一 >12）**；`2F_cutscene_500` 9.53 / 9.56 / 9.81（基线 10.95–11.92；p95 9.77–10.09）；`map_overlay_2B` 8.92 / 8.91 / 9.09（基线 10.43–11.39；p95 9.07–9.23）；`2F_boss_p3` 5.98 / 5.99 / 6.21（基线 8.53–9.29）；1A idle 5.68 / 5.79 / 5.73（基线 6.62–7.64）；1B crystals 7.76 / 7.76 / 7.77、one_full 7.56–7.73、heart_full 8.61 / 8.58 / 8.26、split 8.20–8.60（基线 8.66–10.42）；1O_lit 8.08–8.62；2C_orbs 5.23–5.42；2E 5.78–6.15；其余 4.41–8.60。Ch4 自测 1.79–2.69 ms（基线 0.64–1.95）。
    - 量化对比（`/tmp/huntress_2026-12-26_qa/metrics_compare.txt`；同帧集合均值，前→后）：① 其他 20 房（1C–2F，36 帧）：lum 37.75→23.81、warm 6.64→1.30%、gold 0.84→0.46%、red 2.12→0.47%、gt45 6.82→3.24%、hot 3.13→1.49%、edge 11.15→7.19、hiEdge 15.20→9.18；② 1A（13）：lum 34.99→23.43、warm 6.55→0.66%、edge 10.23→6.78、hiEdge 13.18→8.11；③ 1B（19）：lum 38.95→28.78、warm 6.02→0.31%、edge 12.34→8.52、hiEdge 16.34→10.49（hiSat 66.28→69.52 为深靛虚空高饱和，保留 QA b−r/b−g 要求）；④ Boss（9）：lum 43.28→29.00、warm 7.69→2.34%、edge 12.89→7.76、hiEdge 17.16→10.61；⑤ 过场（18，含白场）：warm 10.34→0.06%、gold 1.91→0.02%、edge 5.77→3.45、hiEdge 7.15→3.78（分 beat 见上；白场不变）；⑥ 房间内 UI（19）：warm 7.24→1.34%、edge 12.28→8.05、hiEdge 16.44→10.20；⑦ 地图（12）：lum 34.14→23.66、warm 5.29→0.93%、hiSat 63.62→40.21、edge 11.66→8.99、hiEdge 14.43→10.78；⑧ Affordance（100）：warm 6.52→1.17%、edge 11.45→7.41、hiEdge 15.41→9.34。基准 Ch2：lab lum 16.7/edge 3.8；gate 17.7/3.8；Aggregatrix 19.5/5.4；Ch2 结尾 aftermath 19.7/3.2。
    - 已知残留 / 取舍：① 地图覆盖层整帧 edge 仍 12–16（scale-2 可读图例/标题/21 房砖块所致；hiSat 已 63.6→40.2、warm 5.29→0.93；图例标签做了缩写，概念/图标保留）；② 2C（满载轨道+3 砖）edge ~9.9 / hiEdge ~13.7、1D_skulls 因 4 骷髅+绯红浮字略高；③ 满载 HUD 顶栏 hiEdge 14.3 vs 13 指导值（空载 10.9–11.9；由 13 个亮图标主导）；④ 1J/1N 不显示房间名 toast（房间名在顶栏），避免与伏击/清场浮字叠层；⑤ bossMode 底部控制去掉 `E OPEN` 与重复 SHIFT；⑥ Ch4 的 BlendGuard 修复使 RESCUE/FINISHED 视觉从"不透明红/忽略 reduce"变为正确半透明/尊重 reduce-flash（公式/时序未变；`ch4_smoke`/`accessibility` 通过）；⑦ Ch4 CP 标签与 `CHECKPOINT REACHED` 浮字略有重叠（既有布局）；Ch4 敌机/玩家仍比 Ch3 简洁；⑧ 1J 右门 `DEFEAT THE STALFOS` 浮字靠右可能压到右 `SEALED` 小牌；⑨ Ch1 世界美术（绿色基地/`LEVEL UP!`）保留原样，仅 HUD/dialogue/narration/menu 冷化；Ch2 竞技场世界美术保留原样，仅 HP 条重绘；`--test` 休眠 TEST 菜单未重绘；⑩ 2F P2/P3 `SHARD RING` 静帧仍见 12 枚镜片在出生点聚成橙色花环（弹幕时序未改；已缩小视觉半径/拖尾）；⑪ `art/readme/v1.3.2_ch3/` 作为历史基线未重拍，新证据全在 `/tmp`（见下）；`art/readme/ch3_walkthrough/build_docx.py` 默认拒绝覆盖 DOCX；⑫ 本轮无新存档字段、无版本号/发布包变更、无 commit/push。
    - 证据（全部在 `/tmp`，仓库 `art/readme/` 不覆盖）：`/tmp/huntress_2026-12-26_qa/`（235 帧 PNG + 9 张联表 + `contact_all_rooms.png` + `qa.log` + `perf_after/run2/run3.txt` + `metrics_compare.txt`；地图 `[YOU]` 修复后的 12 张 `map_*` 已刷新）；`/tmp/huntress_2026-12-26_ui/`（01..22 最终 selftest 截图、`contact_ui_final.png`、`ingame_selftest/` 48 帧最终实机帧（含 `05_aggregatrix_final.png` 最终 Aggregatrix 全帧、Ch2 结尾/Ch3 探索/Ch4 全流程）、`qa/`、Ch4 `ch4_final|r3|r2` + `ingame_09*` + 联表、`cinema_final/`、`ch2bar_0/1.png`、`ch2_cutscene_after/`）；`/tmp/huntress_2026-12-26_invariants/`（make/warnings、selftest、smoke、ch4、lock_graph、save、audio、accessibility、mknodes、cutscene 对比、DOCX sha/权限、shooter sha）；基线 `/tmp/ch3_baseline`、`/tmp/cut2_baseline`、`/tmp/sfss_shots_png`。
    - 独立视觉复审（art-critic，第二次审计）：**A–H 全部 PASS，无 P0 阻塞**；唯一 P1 为地图 `[YOU]` 徽章贴边/压角（已按建议移到标题行修复并复跑 QA/性能）；其余 P2 为可读性/残留（1D/2C 密度、1J 计数器与浮字、1B 事件瞬间多层文字、地图 scale-2 图例致 edge 偏高、Ch1 世界绿色、Ch4 CP 标签重叠、2F 镜片出生花环、休眠 TEST 菜单/README 旧描述未改等）。Ch2 Aggregatrix 最终全帧（`05_aggregatrix_final.png`，最终 selftest 10:21）确认新 HP 条与整体冷 HUD 一致。

---

  Ver 1.3.2（正式发布，2026-12-26） | 1A/1B 改版 + 「冷玻璃 · 静信号」全项目 UI/美术 + 2026-12-26 健壮性 / 无障碍 / 门禁 / 2F 性能 / 音频
    - 发布信息：GitHub Release tag **`v1.3.2`**，标题 `Ver 1.3.2: 1A/1B Redesign + Cold Glass UI/Art Refresh`，2026-12-26；仓库 `Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well`，Release URL `https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.2`；上一发布 `v1.3.1`（2026-12-15）。本版汇总三条工作线并**正式发布**：① 2026-12-17 **1A/1B 改版**（save v10）；② 2026-12-26 **健壮性 / 无障碍 / 门禁 / 2F 性能 / 音频** 轮；③ 2026-12-26 **「Cold Glass, Quiet Signal / 冷玻璃 · 静信号」全项目 UI/美术**轮。三条工作线各自的技术细节见本文件 2026-12-17 / 2026-12-26 补充 1 / **补充 2** 条目，本节只记发布状态与发布产物；**玩法/碰撞/时序/RNG/存档布局/音频触发/提示文案未因发布改变**。
    - 版本 / 存档：`game.h` 标题 `"Ver 1.3.2-dev"` → **`"Ver 1.3.2"`**；`save_system.h` 注释同步 `Ver 1.3.2`；`SAVE_FORMAT_VERSION = 10`、`SAVE_GAME_VERSION = 10302` 不变（v9 及更早不兼容）；`settings.dat` v2；`--mknodes` 35 节点（`n35_ch3_start.sav` = 1A 入口；`--mknodes` 35/35 + reload 35）；版本号仅改显示，不写任何新存档字段。上一版 v1.3.1 为 v9 / 10301。
    - 发布包：`v2.0.0/Release Version/Huntress: Echoes from the Well ver1.3.2.app` + `Huntress: Echoes from the Well ver1.3.2.zip`（`release.sh 1.3.2 ... --package-only`：`-mmacosx-version-min=11.0` 重新编译，链接 v1.0.0 归档内 libSDL2-2.0.0.dylib，打包 icon/voice/SDL2，ad-hoc codesign）。**zip 25,317,683 bytes，SHA-256 `ae07a8cba63b74f70078ed5655a5ebca7cdc7dd4d43f705b5a8e058275f4cc2c`**；zip 解包 409 entries / 43,876,347 bytes；GitHub Release 附件名 **`Huntress.Echoes.from.the.Well.ver1.3.2.zip`**（同一字节的改名列；本地 original name 保留空格/冒号）；`.app` CFBundleShortVersionString / CFBundleVersion = **1.3.2**，`codesign --verify --deep --strict` valid、`otool -L` 指向 `@executable_path/../Frameworks/libSDL2-2.0.0.dylib`，icon `Huntress.icns` + voice（en/zh）在包内；**打包 app 与 `ditto -x -k` 解压 zip 后 app 的 `--selftest` 均 94 PASS / RESULT: PASS**。（`unzip` 命令行解压会保留 ditto 的 AppleDouble 元数据导致 codesign 资源校验报 sealed resource invalid；macOS 双击/`ditto` 解压正常，v1.3.1 同；验收用 `ditto` 解包 + 原 app 直接运行。）
    - 发布前门禁（最终代码；发布后未改代码）：`make -B` **0 warnings**；`-Wall -Wextra` **10**（同基线；新/重绘的 Ch3 art/1a1b/cinema/HUD/map、UI、Ch4 均 0）；`--selftest` **94/0**；`ch3_smoke` **6076/0**（13,553 帧 / 17 AUTO；T13 102 / T14 219）；`ch3_lock_graph` **1,295/0**（9/9 变异；39,600 态 / 91 目标 / 0 死端）；`ch4_smoke` **15/0**；`save_system_test` **122/0**；`audio_sfx_variation` **69/0**；`accessibility_test` **78/0**；`ch3_qa --all` **235 张 / 513 检查 / 0 失败**（最终美术重拍）；`--cutscene-qa` **62/62 帧逐字节相同**；`--cutscene-audio` WAV sha256 `efd37a249d94b5cfb6928149acb4b8c005f29dadaa971803d2ac03654f51932d`；`--mknodes` 35/35 + reload 35。性能（clean `-O1` ×3，22 场景）：**全部 avg 4.41–9.81 ms / p95 4.64–10.09 ms（无一 >12）**；`2F_cutscene_500` 9.53 / 9.56 / 9.81，`map_overlay_2B` 8.92 / 8.91 / 9.09，`2F_boss_p3` 5.98 / 5.99 / 6.21，1A 5.68–6.02（idle 5.68–5.79），1B crystals 7.76–7.77 / heart 8.26–8.61；默认 flags QA（与 release.sh 同默认）：2F 9.88 / map 9.39 / 1A 5.88 / 1B heart 9.11；Ch4 自测 1.79–2.69 ms。art-critic 第二次审计 **A–H PASS，无 P0**，唯一 P1（地图 `[YOU]` 徽章压边）已修复并复跑。
    - 文档发布态（2026-12-26）：`README.md` 先重写为 v1.3.2 发布首页（546 行），随后按用户反馈「readme 写那么多干嘛，精简一点，重新发布 readme」→ **再次重写为 96 行精简版**（2026-12-30 再按用户反馈「不需要那么多游戏画面，保留之前 readme 里的几张艺术海报」→ 移除 README 内嵌游戏截图，恢复旧 README 的 4 张艺术海报（2 章构造主义海报 + 2 张像素机设海报）+ App Icon 图，仅留 3 个图库链接，README 113 行）：简介 / 下载+校验和 / What's New 六组要点 / 4 张主视觉（联系表、过场、地图、UI+Ch4）+ 3 个图库链接 / 操作表 / 构建与门禁 / 文档链接 / License；详细历史、逐项指标、结构与 QA 数据留在本日志、`CLAUDE.md` 与 `docs/`，不再铺在 README。初版曾把截图、v1.3.1 历史、测试表和目录树全展开；精简后链接自检 21 本地链接 0 missing。DOCX 冻结说明保留（pre-Cold-Glass 捕捉/文字、流程仍有效、不要重建）。`CLAUDE.md`（464→490 行）当前焦点改为 v1.3.2 已发布（tag/zip/sha/package/URL + 三工作线 + Cold Glass 文件哈希/指标/门禁 + 证据），旧 12-26/12-17 dev 条目保留并明确标为「发布前工作树（历史，已并入 v1.3.2）」；「当前发布版本 v1.3.2」+「上一发布版本 v1.3.1」；roadmap ✅；文件数 53 headers + `ui_style.h`。docs 六篇更新到发布态：`CH3_ART_UPGRADE.md` **+§12** 最终 Cold Glass 记录、`CH3_EASTERN_PALACE_REMAKE.md` **+§11.8**（§11.7 标 pre-Cold-Glass）、`CH3_MAP_COMPASS.md` **+§12.7**、`CH3_1A_1B_REDESIGN.md` **+§9.1**、`CH3_EASTERN_PALACE_REFERENCE.md`、`CH2_ENDING_CUTSCENE.md`（版本措辞）；旧 12-26 / 12-17 表标历史并加 artifact note。README 链接自检：115 链接 / 45 图 / 内部 anchor 全部 0 missing；docs 94 处 `v1.3.2` 资产引用 0 missing。剩余 `1.3.2-dev/未发布` 只在明确历史块/冻结 TXT；`docs/第三章镜宫流程_大白话.txt` 未动。
    - 资产整理（`art/readme/`）：`v1.3.2_ch3/` 由 12-17 旧 QA 集**整体刷新为最终美术**——51M / 270 文件：`shots/` 235 张最终 PNG（与 `/tmp/huntress_2026-12-26_qa/final_png` 235/235 md5 同；名字集同旧 235）、9 张 contact（=final）、16 张 curated（15 精选 + 新 `before_after_art.png` 12 对 pre-art↔final；`cutscene_hand`←cut_0760、`cutscene_shatter`←cut_0820、`boss_phase2_clones`←boss_phaseII、`boss_phase3_laser`←boss_laser、`chain_lock`←lock_chain_acquire、`lock_ready`←lock_119、`room_1N_drop`←room_1N_chest_drop）、`perf_v1.3.2_run1/2/3.txt`（= `/tmp` 三次 clean run）+ `perf_compare.txt`（v1.3.1 / pre-art / final）+ `perf_pre_art_2026-12-26.txt` + `perf_v1.3.2_default_flags.txt`、`README.txt`（198 行重写）、`shot_manifest.txt`（235 项 + v1.3.2 头）、`make_contact_sheets.py`（由 final 工具改写，可复现 9/9 联表 md5）、`make_before_after_art.py`；旧 `before_after_1a1b.png` / `room_1O.png` / `room_1A_mirror_eyes.png` / `room_1B_crystals_idle.png` / `perf_after.txt` / `perf_v1.3.1.txt` 删除（12-17 旧集从未入库；旧嵌入图仍在冻结 DOCX 中）。**新 `art/readme/v1.3.2_ui/`**（9.5M / 65 文件）：`01_start..22_narration_ch4` 22 屏、`contact_ui_final.png`、`before_after_ui.png`（9 对 pre-UI↔final）、`ch4/` 3 联表 + 27 全阶段帧、`ingame/` 8 帧（`05_aggregatrix_final`、`08…`、`09…`）、`selftest_final.log`、`README.txt`、`make_before_after_ui.py`。`art/readme/ch3_walkthrough/README.txt` 末尾加 15 行冻结/发布说明（图/脚本未动）；`art/readme/v1.3.1_ch3/` 不动（历史基线）。`.DS_Store` 清理；`tests/Deepseek根据任务书从头制作的小样/`（与本作无关的旧样例，未跟踪）移至 `/tmp/huntress_release_cleanup/`；`.gitignore` 增加 `v2.0.0/Release Version/`（发布包/伴随存档目录不入库，zip 走 GitHub Release 附件）。发布包同字节改名版 `Huntress.Echoes.from.the.Well.ver1.3.2.zip` 与原件并存于 `Release Version/`（均被 ignore）。
    - 冻结 DOCX（用户 2026-12-26 要求）：`docs/第三章镜宫流程_大白话.docx` 全程**未改**——`-r--r--r--`、8,525,139 bytes、mtime 2026-12-26 01:20:06、sha256 `b4754570715d0477aeca48956cf5e8af611ce55576e1c839c02bbed735ba54ec`；README/CLAUDE/docs 均写明其为 Cold Glass 美术轮之前的捕捉/文字（流程与内容仍有效，最终美术见 `v1.3.2_ch3`/`v1.3.2_ui`），**不要重建**（`build_docx.py` guard 未动；`HUNTRESS_WALKTHROUGH_DOCX_REBUILD=1` 仅用户明确要求）。`docs/第三章镜宫流程_大白话.txt`、`docs/镜宫修改意见.txt`、`art/readme/ch3_walkthrough` 的图/地图/脚本亦未改。
    - 发布说明：`/tmp/release_notes_v1.3.2.md`（89 行，GitHub Release 正文：三条工作线、指标、门禁、存档兼容、冻结 DOCX、残留、下载/校验和/包信息）；`/tmp/release_docs_report.md`、`/tmp/release_assets_report.md`、`/tmp/release_facts_v1.3.2.md` 为发布证据。最终 workspace 证据在 `/tmp/huntress_2026-12-26_qa/`、`/tmp/huntress_2026-12-26_ui/`、`/tmp/huntress_2026-12-26_invariants/`（原样保留，不删除）；`art/readme/v1.3.2_ch3` 与 `v1.3.2_ui` 已把最终证据正式入库。
    - 遗留 / 已知（同前，未因发布改变）：地图整帧 edge 12–16（可读 scale-2 图例/标题/21 砖块）；2C/1D 略密；满载顶栏 hiEdge ~14.3；1J/1N 不弹房间 toast；Ch1 世界绿/Ch2 竞技场世界美术未改（仅 UI 冷化/HP 条）；Ch4 CV 标签与 CHECKPOINT 浮字重叠；2F SHARD RING 出生花环；`--test` 休眠菜单未重绘；DOCX 冻结为 pre-Cold-Glass；`voice/` 未重生成（Ch3 开场/模块对白/6 条过场字幕仍静音回退，字幕照常显示）。
    - 发布后补记（2026-12-26 11:14 CST）：release commit **`11723fc5765b23f5b0fd2a796e57aa60c668fcad`**（`Ver 1.3.2: 1A/1B Redesign + Cold Glass UI/Art Refresh`，390 files changed / 26,734 insertions / 5,821 deletions）；已 `git push origin main`（91ccdbb…11723fc）并创建 **GitHub Release `v1.3.2`**（publishedAt 2026-12-26T03:14:32Z；isDraft=false / isPrerelease=false）。回读校验：tag `v1.3.2` → commit `11723fc5765b23f5b0fd2a796e57aa60c668fcad` = remote main HEAD；Release 附件 **`Huntress.Echoes.from.the.Well.ver1.3.2.zip`** = 25,317,683 bytes，API digest `sha256:ae07a8cba63b74f70078ed5655a5ebca7cdc7dd4d43f705b5a8e058275f4cc2c` 与本地 zip 完全一致；Release URL `https://github.com/Lezheng2333/Spaceshooter-game--Huntress-Echoes-from-the-Well/releases/tag/v1.3.2`。`gh release download` 回拉附件、`ditto -x -k` 解包 → `codesign --verify --deep --strict` valid、`CFBundleShortVersionString=1.3.2`、解包 app `--selftest` **94 PASS / RESULT: PASS**；`README.md`/`CLAUDE.md` 已补 tag→commit；发布后工作树除本次补记外 clean。标签/附件/标题/正文/README 下载链接均已回读。随后按用户反馈精简 README 并重新发布：commit `ae3d0f7`（`Docs: simplify README for v1.3.2 and record release info`；README 546→96 行、CLAUDE 补 tag→commit、本日志补发布后记录），`git push origin main` 至 `ae3d0f7`；GitHub Release v1.3.2 正文同步精简为 **26 行**（`gh release edit v1.3.2 --notes-file /tmp/release_notes_v1.3.2_short.md`；tag/commit/附件/校验和均未变）；GitHub README 回读 96 行。2026-12-30 再按用户反馈更新 README：移除内嵌游戏画面，恢复 4 张艺术海报 + App Icon 图（README 113 行；游戏画面只保留 v1.3.2_ch3 / v1.3.2_ui / v1.3.1_ch3 三个图库链接），已 `git push origin main`；tag/附件/zip 未变。
