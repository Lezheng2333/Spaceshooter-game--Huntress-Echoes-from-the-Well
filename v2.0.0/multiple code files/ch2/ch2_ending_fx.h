#pragma once
// ============================================================================
// ch2_ending_fx.h — Ch2EndFX：第二章结尾「井种 · 黑洞」过场用的屏幕空间特效库
//
// 定位：纯 SDL2 绘制的可复用电影后处理工具箱。所有函数都画到「当前渲染目标」，
//       默认目标是 800x600（窗口后缓冲或一张 800x600 的 target texture 均可）。
//       任何函数都不修改游戏状态、不使用随机数（grain 用整数哈希），
//       同参数同帧重绘结果一致，读档帧不会闪烁。
//
// 约定：
//   * 只依赖 SDL2（<SDL.h>），不包含项目内其它头文件；
//   * 函数离开前恢复自己改过的状态：渲染器 draw blend / clip / scale / viewport，
//     以及调用方传入纹理的 blend mode / color mod / alpha mod；
//     绝不把渲染目标留在本库自己设过的 texture 上（TargetGuard 负责还原）；
//   * per-frame 零分配：所有中间 target / 蒙版纹理都按 SDL_Renderer* 缓存在
//     函数内静态 Cache 里（渲染器指针变化时重建，可用 invalidate() 主动清空）；
//   * 时间无关的「抖动」全部来自整数哈希，确定且无需帧计数器。
//
// 典型结尾过场用法（60 FPS，800x600）：
//   composeCamera(r, worldTex, worldW, worldH, zoom, focusX, focusY, shakeX, shakeY);
//   warpLens(r, frameTex, 400, 300, lensAmt, shakeX, shakeY);
//   bloom(r, frameTex, 40, 170, 200, 255);
//   chromatic(r, frameTex, 1.5);
//   vignette(r, 110, 4, 0, 20);
//   grain(r, cutsceneFrame, 34);
//   letterbox(r, 46, 235);
// ============================================================================

#include <SDL.h>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <vector>

namespace Ch2EndFX {

// ---------------------------------------------------------------------------
// 0. 常量与纯函数工具
// ---------------------------------------------------------------------------
static const int FX_W = 800;   // 设计分辨率宽
static const int FX_H = 600;   // 设计分辨率高

inline int clampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline double clampD(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }

// 平滑阶跃：0..1，两端导数为 0，避免蒙版出现硬边。
inline double smoothStep(double edge0, double edge1, double x) {
    if (edge1 <= edge0) return x < edge0 ? 0.0 : 1.0;
    double t = clampD((x - edge0) / (edge1 - edge0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

// 整数哈希（lowbias32 变体）。纯函数、无状态：同输入必然同输出。
inline uint32_t hashU32(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352dU;
    x ^= x >> 15; x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}
// 双参数混合哈希（grain 的 (frame,x) → 坐标 / 抖动）。
inline uint32_t hashMix(uint32_t a, uint32_t b) {
    uint32_t h = hashU32(a);
    h ^= hashU32(b + 0x9e3779b9U + (h << 6) + (h >> 2));
    return hashU32(h);
}
// [0,1) 确定性浮点随机。
inline double hash01(uint32_t a, uint32_t b = 0) {
    return (double)(hashMix(a, b) & 0x00FFFFFFu) / 16777216.0;
}

// ---------------------------------------------------------------------------
// 1. SDL 状态守卫（RAII）
//    这些守卫保证本库「借」出去的状态在离开作用域时原样归还。
// ---------------------------------------------------------------------------

// 渲染器状态：draw blend mode / clip rect / scale / viewport。
// 后处理一律按整帧绘制，因此构造时临时把 clip 清空、scale 归 1、viewport 铺满。
class RenderStateGuard {
    SDL_Renderer* ren_;
    SDL_BlendMode prevBlend_;
    SDL_Rect prevClip_;
    bool prevClipOn_;
    SDL_Rect prevViewport_;
    float prevScaleX_, prevScaleY_;

public:
    explicit RenderStateGuard(SDL_Renderer* r)
        : ren_(r), prevBlend_(SDL_BLENDMODE_BLEND), prevClipOn_(false),
          prevScaleX_(1.0f), prevScaleY_(1.0f) {
        prevClip_.x = prevClip_.y = prevClip_.w = prevClip_.h = 0;
        prevViewport_.x = prevViewport_.y = prevViewport_.w = prevViewport_.h = 0;
        if (!ren_) return;
        SDL_GetRenderDrawBlendMode(ren_, &prevBlend_);
        SDL_RenderGetClipRect(ren_, &prevClip_);
        prevClipOn_ = (SDL_RenderIsClipEnabled(ren_) == SDL_TRUE);
        SDL_RenderGetScale(ren_, &prevScaleX_, &prevScaleY_);
        SDL_RenderGetViewport(ren_, &prevViewport_);
        // 后处理按 800x600 整帧坐标书写，屏蔽调用方残留的裁剪 / 缩放 / 视口。
        SDL_RenderSetClipRect(ren_, nullptr);
        SDL_RenderSetScale(ren_, 1.0f, 1.0f);
        SDL_RenderSetViewport(ren_, nullptr);
    }
    ~RenderStateGuard() {
        if (!ren_) return;
        SDL_RenderSetScale(ren_, prevScaleX_, prevScaleY_);
        SDL_RenderSetViewport(ren_, &prevViewport_);
        if (prevClipOn_) SDL_RenderSetClipRect(ren_, &prevClip_);
        else SDL_RenderSetClipRect(ren_, nullptr);
        SDL_SetRenderDrawBlendMode(ren_, prevBlend_);
    }
    RenderStateGuard(const RenderStateGuard&) = delete;
    RenderStateGuard& operator=(const RenderStateGuard&) = delete;
};

// 调用方纹理状态：blend mode / color mod / alpha mod。
// 注意：SDL2 没有 SDL_GetTextureScaleMode，纹理缩放模式无法读取；
// 本库对传入纹理统一设为线性过滤（SDL 默认值，保持原样即可），不做"恢复"。
class TextureStateGuard {
    SDL_Texture* tex_;
    SDL_BlendMode prevBlend_;
    Uint8 prevR_, prevG_, prevB_, prevA_;

public:
    explicit TextureStateGuard(SDL_Texture* t)
        : tex_(t), prevBlend_(SDL_BLENDMODE_NONE),
          prevR_(255), prevG_(255), prevB_(255), prevA_(255) {
        if (!tex_) return;
        SDL_GetTextureBlendMode(tex_, &prevBlend_);
        SDL_GetTextureColorMod(tex_, &prevR_, &prevG_, &prevB_);
        SDL_GetTextureAlphaMod(tex_, &prevA_);
    }
    ~TextureStateGuard() {
        if (!tex_) return;
        SDL_SetTextureBlendMode(tex_, prevBlend_);
        SDL_SetTextureColorMod(tex_, prevR_, prevG_, prevB_);
        SDL_SetTextureAlphaMod(tex_, prevA_);
    }
    TextureStateGuard(const TextureStateGuard&) = delete;
    TextureStateGuard& operator=(const TextureStateGuard&) = delete;
};

// 渲染目标守卫：析构时把 render target 还原成"收到它时的那一张"。
class TargetGuard {
    SDL_Renderer* ren_;
    SDL_Texture* prev_;

public:
    explicit TargetGuard(SDL_Renderer* r) : ren_(r), prev_(nullptr) {
        if (ren_) prev_ = SDL_GetRenderTarget(ren_);
    }
    ~TargetGuard() { if (ren_) SDL_SetRenderTarget(ren_, prev_); }
    SDL_Texture* previous() const { return prev_; }
    TargetGuard(const TargetGuard&) = delete;
    TargetGuard& operator=(const TargetGuard&) = delete;
};

// ---------------------------------------------------------------------------
// 2. 按渲染器缓存的中间纹理（per-frame 零分配的关键）
// ---------------------------------------------------------------------------
struct Cache {
    SDL_Renderer* ren = nullptr;
    SDL_Texture* quarter = nullptr;  // 200x150 target：bloom 一次降采样
    SDL_Texture* eighth = nullptr;   // 100x75  target：bloom 二次降采样（宽光晕）
    SDL_Texture* warpA = nullptr;    // 800x600 target：warpLens 行带中间帧
    SDL_Texture* warpB = nullptr;    // 800x600 target：warpLens 列带中间帧
    SDL_Texture* vignette = nullptr; // 800x600 static：径向暗角蒙版（alpha 图）
    SDL_Texture* vigBaked = nullptr; // [vignetteBaked] 预烘焙 (color,strength) 暗角副本
    int vigKeyS = -1, vigKeyR = -1, vigKeyG = -1, vigKeyB = -1;
    SDL_Texture* glow = nullptr;     // 512x512 static：同心圆辉光贴图（alpha 图）
    std::vector<SDL_Point> grains;    // grain 亮粒缓存（reserve 后不再分配）
    std::vector<SDL_Point> grainsDim; // grain 暗粒缓存
};

inline Cache& rawCache() {
    static Cache c;
    return c;
}

// 取当前渲染器对应的缓存。渲染器指针变化时放弃旧纹理引用：
// 旧纹理归属于旧渲染器，随渲染器一起销毁（不在这里 Destroy，避免访问已销毁渲染器）。
inline Cache& cache(SDL_Renderer* r) {
    Cache& c = rawCache();
    if (c.ren != r) {
        c.quarter = c.eighth = c.warpA = c.warpB = c.vignette = c.glow = nullptr;
        c.vigBaked = nullptr; c.vigKeyS = c.vigKeyR = c.vigKeyG = c.vigKeyB = -1;
        c.ren = r;
    }
    if (c.grains.capacity() < 2048) c.grains.reserve(2048);
    if (c.grainsDim.capacity() < 2048) c.grainsDim.reserve(2048);
    return c;
}

// 主动释放全部缓存纹理（切场景 / 退出前调用；必须在渲染器仍有效时调用）。
inline void invalidate() {
    Cache& c = rawCache();
    if (c.ren) {
        if (c.quarter) SDL_DestroyTexture(c.quarter);
        if (c.eighth) SDL_DestroyTexture(c.eighth);
        if (c.warpA) SDL_DestroyTexture(c.warpA);
        if (c.warpB) SDL_DestroyTexture(c.warpB);
        if (c.vignette) SDL_DestroyTexture(c.vignette);
        if (c.vigBaked) SDL_DestroyTexture(c.vigBaked);
        if (c.glow) SDL_DestroyTexture(c.glow);
    }
    c.quarter = c.eighth = c.warpA = c.warpB = c.vignette = c.glow = nullptr;
    c.vigBaked = nullptr; c.vigKeyS = c.vigKeyR = c.vigKeyG = c.vigKeyB = -1;
    c.ren = nullptr;
}

// ---------------------------------------------------------------------------
// 3. 纹理创建 / 确保存在
// ---------------------------------------------------------------------------
inline SDL_Texture* makeRenderTargetTex(SDL_Renderer* r, int w, int h) {
    if (!r) return nullptr;
    SDL_Texture* t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888,
                                       SDL_TEXTUREACCESS_TARGET, w, h);
    if (!t) t = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888,
                                  SDL_TEXTUREACCESS_TARGET, w, h);
    if (t) {
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE);
        SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
    }
    return t;
}

inline SDL_Texture* ensureRT(SDL_Renderer* r, SDL_Texture*& slot, int w, int h) {
    if (!slot) slot = makeRenderTargetTex(r, w, h);
    return slot;
}

inline SDL_Texture* makeStaticAlphaTexture(SDL_Renderer* r, SDL_Surface* s) {
    if (!r || !s) return nullptr;
    SDL_Texture* t = SDL_CreateTexture(r, s->format->format,
                                       SDL_TEXTUREACCESS_STATIC, s->w, s->h);
    if (t) {
        SDL_UpdateTexture(t, nullptr, s->pixels, s->pitch);
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
    }
    return t;
}

// ---------------------------------------------------------------------------
// 4. 蒙版纹理构建（只建一次）
// ---------------------------------------------------------------------------

// 径向暗角：800x600，RGB=255、A=平滑径向分布；绘制时用 color mod 染暗角颜色、
// 用 alpha mod 控制强度。中心 52% 半径内完全透明，四角最强。
inline SDL_Texture* ensureVignette(SDL_Renderer* r, Cache& c) {
    if (c.vignette) return c.vignette;
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, FX_W, FX_H, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) return nullptr;
    Uint32* px = reinterpret_cast<Uint32*>(s->pixels);
    const int pitchPx = s->pitch / 4;
    for (int y = 0; y < FX_H; ++y) {
        double dy = ((double)y + 0.5 - FX_H * 0.5) / (FX_H * 0.5);
        for (int x = 0; x < FX_W; ++x) {
            double dx = ((double)x + 0.5 - FX_W * 0.5) / (FX_W * 0.5);
            double rr = std::sqrt(dx * dx + dy * dy);            // 0..约 1.414
            double t = smoothStep(0.52, 1.32, rr);               // 0 中心 → 1 四角
            int a = (int)std::lround(t * t * 255.0);             // 二次衰减更自然
            px[y * pitchPx + x] = SDL_MapRGBA(s->format, 255, 255, 255, (Uint8)clampI(a, 0, 255));
        }
    }
    c.vignette = makeStaticAlphaTexture(r, s);
    SDL_FreeSurface(s);
    return c.vignette;
}

// 辉光贴图：512x512，用 16 个「从外到内」的实心圆盘叠加，累积出 (1-t)^2 的
// 二次径向衰减（这与逐帧现场画 16 个同心圆盘的结果一致，但只在首帧算一次）。
// 绘制时 ADD 混合 + color mod 染色 + alpha mod 控制最大亮度，任意半径线性缩放。
inline SDL_Texture* ensureGlow(SDL_Renderer* r, Cache& c) {
    if (c.glow) return c.glow;
    const int SIZE = 512;
    const int STEPS = 20;                       // 12~20 步之间
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, SIZE, SIZE, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) return nullptr;
    std::vector<Uint8> alpha((size_t)SIZE * SIZE, 0);   // 构建期一次性分配
    const double R = SIZE * 0.5;
    const double cxf = SIZE * 0.5, cyf = SIZE * 0.5;
    // 由外到内绘制同心圆盘；每个盘贡献 A(t_i)-A(t_{i+1})，叠加后等于 A(t)。
    for (int i = STEPS; i >= 1; --i) {
        double t0 = (double)i / STEPS;
        double t1 = (double)(i - 1) / STEPS;
        double a0 = (1.0 - t0) * (1.0 - t0);
        double a1 = (1.0 - t1) * (1.0 - t1);
        int add = (int)std::lround((a1 - a0) * 255.0);   // 该圆盘的 alpha 增量
        if (add <= 0) continue;
        int rad = (int)std::lround(R * t0);
        for (int y = -rad; y <= rad; ++y) {
            int yy = (int)cyf + y;
            if (yy < 0 || yy >= SIZE) continue;
            double half = std::sqrt((double)(rad * rad - y * y));
            int x0 = clampI((int)std::lround(cxf - half), 0, SIZE - 1);
            int x1 = clampI((int)std::lround(cxf + half), 0, SIZE - 1);
            Uint8* row = &alpha[(size_t)yy * SIZE];
            for (int x = x0; x <= x1; ++x) {
                int v = (int)row[x] + add;
                row[x] = (Uint8)(v > 255 ? 255 : v);
            }
        }
    }
    // 离散圆盘叠加会在环边界留下 alpha 台阶；构建期做两遍 3x3 平滑 + 一点
    // 确定性抖动，把同心环带抹成连续渐变（只在建纹理时算一次，不影响逐帧性能）。
    std::vector<Uint8> tmp(alpha.size(), 0);
    for (int pass = 0; pass < 2; ++pass) {
        for (int y = 0; y < SIZE; ++y) {
            int ym = (y > 0) ? y - 1 : 0;
            int yp = (y < SIZE - 1) ? y + 1 : SIZE - 1;
            for (int x = 0; x < SIZE; ++x) {
                int xm = (x > 0) ? x - 1 : 0;
                int xp = (x < SIZE - 1) ? x + 1 : SIZE - 1;
                int sum = 0;
                sum += alpha[(size_t)ym * SIZE + xm];
                sum += alpha[(size_t)ym * SIZE + x];
                sum += alpha[(size_t)ym * SIZE + xp];
                sum += alpha[(size_t)y * SIZE + xm];
                sum += alpha[(size_t)y * SIZE + x];
                sum += alpha[(size_t)y * SIZE + xp];
                sum += alpha[(size_t)yp * SIZE + xm];
                sum += alpha[(size_t)yp * SIZE + x];
                sum += alpha[(size_t)yp * SIZE + xp];
                tmp[(size_t)y * SIZE + x] = (Uint8)(sum / 9);
            }
        }
        alpha.swap(tmp);
    }
    Uint32* px = reinterpret_cast<Uint32*>(s->pixels);
    const int pitchPx = s->pitch / 4;
    for (int y = 0; y < SIZE; ++y) {
        for (int x = 0; x < SIZE; ++x) {
            int v = (int)alpha[(size_t)y * SIZE + x];
            v += (int)(hash01((uint32_t)x, (uint32_t)y) * 3.0) - 1;   // 抖动打散残留台阶
            px[y * pitchPx + x] = SDL_MapRGBA(s->format, 255, 255, 255,
                                              (Uint8)clampI(v, 0, 255));
        }
    }
    c.glow = makeStaticAlphaTexture(r, s);
    SDL_FreeSurface(s);
    return c.glow;
}

// 用黑底 + NONE 混合把一张 target texture 清空。
inline void clearTargetBlack(SDL_Renderer* r) {
    if (!r) return;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
}

// ===========================================================================
//                               公共 API
// ===========================================================================

// ---------------------------------------------------------------------------
// composeCamera — 虚拟摄像机：把 worldTex 的 800x600 裁剪窗口画进当前目标。
//   zoom    >= 1.0（<1 或 NaN 会被夹到 1.0）
//   focus   worldTex 像素坐标（以左上角为原点）；该点被放到屏幕 (400+ox, 300+oy)
//   裁剪窗口按纹理边界夹紧：焦点贴边时改为「平移」，绝不采样到纹理外。
//   zoom=1、focus=(worldW/2,worldH/2)、ox=oy=0 时是严格 1:1 全帧 blit。
// 纹理比视野还小时退化为「整张放大 + 黑底」，保证不采样越界。
// ---------------------------------------------------------------------------
inline void composeCamera(SDL_Renderer* r, SDL_Texture* worldTex, int worldW, int worldH,
                          double zoom, double focusX, double focusY, int ox, int oy) {
    if (!r || !worldTex || worldW <= 0 || worldH <= 0) return;
    if (!(zoom >= 1.0)) zoom = 1.0;          // 同时兜住 NaN
    if (zoom > 64.0) zoom = 64.0;

    RenderStateGuard rsg(r);
    TextureStateGuard tsg(worldTex);
    // 世界纹理按「原样 1:1 拷贝」处理：先压掉调用方可能残留的混合/染色。
    SDL_SetTextureBlendMode(worldTex, SDL_BLENDMODE_NONE);
    SDL_SetTextureColorMod(worldTex, 255, 255, 255);
    SDL_SetTextureAlphaMod(worldTex, 255);
    SDL_SetTextureScaleMode(worldTex, SDL_ScaleModeLinear);   // SDL2 无 getter；线性本就是默认

    const double viewW = (double)FX_W / zoom;   // 视野在纹理像素里的尺寸
    const double viewH = (double)FX_H / zoom;

    if (viewW > (double)worldW || viewH > (double)worldH) {
        // 纹理比视野小：无法裁出整帧，退化为整张纹理按 zoom 放大并让焦点居中。
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderFillRect(r, nullptr);
        SDL_FRect dst;
        dst.x = (float)((FX_W * 0.5 + ox) - focusX * zoom);
        dst.y = (float)((FX_H * 0.5 + oy) - focusY * zoom);
        dst.w = (float)((double)worldW * zoom);
        dst.h = (float)((double)worldH * zoom);
        SDL_RenderCopyF(r, worldTex, nullptr, &dst);
        return;
    }

    // 让 focus 落在 (400+ox, 300+oy) 时裁剪窗口的左上角。
    double left = focusX - (FX_W * 0.5 + ox) / zoom;
    double top = focusY - (FX_H * 0.5 + oy) / zoom;
    // 边界夹紧：优先保证不越界，焦点因此可能略微偏离中心（摄像机撞墙行为）。
    left = clampD(left, 0.0, (double)worldW - viewW);
    top = clampD(top, 0.0, (double)worldH - viewH);

    // SDL2 的 SDL_RenderCopyF 只支持浮点"目标"矩形，源矩形必须整数：
    // 这里把裁剪窗口四舍五入到整像素，再夹一次边界，保证绝不采样到纹理外。
    SDL_Rect src;
    src.x = (int)std::lround(left);
    src.y = (int)std::lround(top);
    src.w = std::max(1, (int)std::lround(viewW));
    src.h = std::max(1, (int)std::lround(viewH));
    if (src.x + src.w > worldW) src.w = std::max(1, worldW - src.x);
    if (src.y + src.h > worldH) src.h = std::max(1, worldH - src.y);
    SDL_FRect dst;
    dst.x = 0.0f;
    dst.y = 0.0f;
    dst.w = (float)FX_W;
    dst.h = (float)FX_H;
    SDL_RenderCopyF(r, worldTex, &src, &dst);
}

// ---------------------------------------------------------------------------
// blit — 全帧原样拷贝（可带整体偏移，用于震动后的补帧）。
// ---------------------------------------------------------------------------
inline void blit(SDL_Renderer* r, SDL_Texture* tex, int ox = 0, int oy = 0) {
    if (!r || !tex) return;
    RenderStateGuard rsg(r);
    TextureStateGuard tsg(tex);
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE);
    SDL_SetTextureColorMod(tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(tex, 255);
    SDL_SetTextureScaleMode(tex, SDL_ScaleModeLinear);
    if (ox == 0 && oy == 0) {
        SDL_RenderCopy(r, tex, nullptr, nullptr);
    } else {
        SDL_Rect dst;
        dst.x = ox;
        dst.y = oy;
        dst.w = FX_W;
        dst.h = FX_H;
        SDL_RenderCopy(r, tex, nullptr, &dst);
    }
}

// ---------------------------------------------------------------------------
// warpLens — 引力透镜（2D）：行带水平错切 + 列带垂直错切。
//   以 (cx,cy) 为透镜中心，沿纵向距离做差速旋转（行带水平位移），
//   再沿横向距离做正交方向的差速旋转（列带垂直位移），合成 2D 旋涡/透镜感。
//   同时因为列/行带留了 1~5% 的量程余量，画面会有轻微向心收缩（引力放大感）。
//   strength 0..1（0 = 严格全帧拷贝）；shakeX/shakeY 为整帧抖动偏移。
//   注意：若调用方已用 composeCamera 把 shake 施加到源帧（画面内容已平移），则这里必须传
//   shakeX=shakeY=0，并把 (cx,cy) 加上同一 (shakeX,shakeY) 对齐源帧里的透镜中心，否则背景
//   会被二次震动且透镜中心与主体错位（见 ch2_ending.h render() 的步骤 4）。
//   读源帧、写两张缓存 target，再复制到当前目标 —— 不依赖帧计数器，确定性。
// ---------------------------------------------------------------------------
inline void warpLens(SDL_Renderer* r, SDL_Texture* frameTex, double cx, double cy,
                     double strength, int shakeX, int shakeY) {
    if (!r || !frameTex) return;
    strength = clampD(strength, 0.0, 1.0);

    RenderStateGuard rsg(r);
    TextureStateGuard tsg(frameTex);
    SDL_SetTextureBlendMode(frameTex, SDL_BLENDMODE_NONE);
    SDL_SetTextureColorMod(frameTex, 255, 255, 255);
    SDL_SetTextureAlphaMod(frameTex, 255);
    SDL_SetTextureScaleMode(frameTex, SDL_ScaleModeLinear);

    // 强度 0：纯拷贝。抖动为 0 时就是严格全帧拷贝（可被像素比对）。
    if (strength <= 0.0001) {
        if (shakeX == 0 && shakeY == 0) {
            SDL_RenderCopy(r, frameTex, nullptr, nullptr);
        } else {
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
            SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
            SDL_RenderFillRect(r, nullptr);
            SDL_Rect dst;
            dst.x = shakeX;
            dst.y = shakeY;
            dst.w = FX_W;
            dst.h = FX_H;
            SDL_RenderCopy(r, frameTex, nullptr, &dst);
        }
        return;
    }

    Cache& c = cache(r);
    SDL_Texture* A = ensureRT(r, c.warpA, FX_W, FX_H);
    SDL_Texture* B = ensureRT(r, c.warpB, FX_W, FX_H);
    if (!A || !B) {   // 无法建 target：退回纯拷贝，保证画面正确（只是没透镜）
        SDL_RenderCopy(r, frameTex, nullptr, nullptr);
        return;
    }

    // 高斯衰减半径 / 最大差速旋转角（约 11.5°，只在中心附近有效）。
    const double sigma = 118.0;
    const double rot = 0.17 * strength;
    // 向心放大：冲击参数越小横向/纵向拉伸越多，叠加出"被黑洞吸近"的透镜感。
    const double bulge = 0.045 * strength;
    // 边缘覆盖余量：> 最大位移 + 抖动，保证行带/列带放大后不露黑边。
    const int margin = (int)std::lround(strength * 22.0) + 2;

    {
        TargetGuard tg(r);   // 离开作用域时把 render target 还给调用方

        // ---- 第一趟：水平行带（4px/带），围绕 cy 做差速旋转 -----------------
        SDL_SetRenderTarget(r, A);
        clearTargetBlack(r);
        for (int y = 0; y < FX_H; y += 4) {
            int h = std::min(4, FX_H - y);
            double dy = (double)(y + h / 2) - cy;
            double g = std::exp(-(dy * dy) / (2.0 * sigma * sigma));
            double dx = -rot * g * dy;   // 行带水平位移 ≈ 绕 (cx,cy) 的旋转分量
            // 确定性微扰：打散整齐的"切片"感，但同参数每帧结果一致。
            dx += (hash01((uint32_t)(y / 4)) - 0.5) * 0.8 * strength;
            int off = (int)std::lround(dx);
            // 以屏幕中心为基准做横向放大：dst 宽度乘以 (1 + bulge*g)。
            double dstW = (double)(FX_W + margin * 2) * (1.0 + bulge * g);
            SDL_Rect src;
            src.x = 0; src.y = y; src.w = FX_W; src.h = h;
            SDL_Rect dst;
            dst.x = (int)std::lround(FX_W * 0.5 - dstW * 0.5 + off);
            dst.y = y;
            dst.w = (int)std::lround(dstW);
            dst.h = h;
            SDL_RenderCopy(r, frameTex, &src, &dst);
        }

        // ---- 第二趟：垂直列带（4px/带），围绕 cx 做差速旋转 -----------------
        SDL_SetRenderTarget(r, B);
        clearTargetBlack(r);
        for (int x = 0; x < FX_W; x += 4) {
            int w = std::min(4, FX_W - x);
            double dx = (double)(x + w / 2) - cx;
            double g = std::exp(-(dx * dx) / (2.0 * sigma * sigma));
            double dy = rot * g * dx;    // 列带垂直位移 ≈ 正交方向的旋转分量
            dy += (hash01((uint32_t)(x / 4), 77u) - 0.5) * 0.8 * strength;
            int off = (int)std::lround(dy);
            // 以屏幕中心为基准做纵向放大。
            double dstH = (double)(FX_H + margin * 2) * (1.0 + bulge * g);
            SDL_Rect src;
            src.x = x; src.y = 0; src.w = w; src.h = FX_H;
            SDL_Rect dst;
            dst.x = x;
            dst.y = (int)std::lround(FX_H * 0.5 - dstH * 0.5 + off);
            dst.w = w;
            dst.h = (int)std::lround(dstH);
            SDL_RenderCopy(r, A, &src, &dst);
        }
    }

    // ---- 输出：整帧（可带抖动偏移）------------------------------------------
    if (shakeX == 0 && shakeY == 0) {
        SDL_RenderCopy(r, B, nullptr, nullptr);
    } else {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderFillRect(r, nullptr);
        SDL_Rect dst;
        dst.x = shakeX;
        dst.y = shakeY;
        dst.w = FX_W;
        dst.h = FX_H;
        SDL_RenderCopy(r, B, nullptr, &dst);
    }
}

// ---------------------------------------------------------------------------
// bloom — 廉价软光晕：1/4 + 1/8 降采样后加性放回，用 color mod 染色。
//   strength 0..100（0 = 不做任何事），cr/cg/cb 为光晕颜色。
//   只做"加"，不画底帧 —— 调用方应先把 frameTex 画到目标上。
// ---------------------------------------------------------------------------
inline void bloom(SDL_Renderer* r, SDL_Texture* frameTex, int strength, int cr, int cg, int cb) {
    if (!r || !frameTex) return;
    strength = clampI(strength, 0, 100);
    if (strength <= 0) return;

    Cache& c = cache(r);
    SDL_Texture* q = ensureRT(r, c.quarter, FX_W / 4, FX_H / 4);
    SDL_Texture* e = ensureRT(r, c.eighth, FX_W / 8, FX_H / 8);
    if (!q || !e) return;

    RenderStateGuard rsg(r);
    TextureStateGuard tsg(frameTex);
    SDL_SetTextureBlendMode(frameTex, SDL_BLENDMODE_NONE);
    SDL_SetTextureColorMod(frameTex, 255, 255, 255);
    SDL_SetTextureAlphaMod(frameTex, 255);
    SDL_SetTextureScaleMode(frameTex, SDL_ScaleModeLinear);

    SDL_Texture* prevTarget = SDL_GetRenderTarget(r);
    {
        TargetGuard tg(r);

        // 1) 1/4 降采样
        SDL_SetRenderTarget(r, q);
        clearTargetBlack(r);
        SDL_RenderCopy(r, frameTex, nullptr, nullptr);

        // 2) 1/8 降采样
        SDL_SetRenderTarget(r, e);
        clearTargetBlack(r);
        SDL_RenderCopy(r, q, nullptr, nullptr);

        // 3) 1/8 放大回 1/4 并叠加 —— 得到更宽更软的光晕底
        SDL_SetRenderTarget(r, q);
        SDL_SetTextureBlendMode(e, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(e, 255, 255, 255);
        SDL_SetTextureAlphaMod(e, 170);
        SDL_RenderCopy(r, e, nullptr, nullptr);

        // 4) 把光晕加性叠到调用方目标上（染色 + 强度即 alpha）
        SDL_SetRenderTarget(r, prevTarget);
        SDL_SetTextureBlendMode(q, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(q, (Uint8)clampI(cr, 0, 255),
                                  (Uint8)clampI(cg, 0, 255),
                                  (Uint8)clampI(cb, 0, 255));
        SDL_SetTextureAlphaMod(q, (Uint8)clampI((int)std::lround(strength * 2.4), 0, 235));
        SDL_RenderCopy(r, q, nullptr, nullptr);
    }

    // 还原缓存纹理默认状态，避免下一帧读到上一次的染色。
    SDL_SetTextureColorMod(q, 255, 255, 255);
    SDL_SetTextureAlphaMod(q, 255);
    SDL_SetTextureBlendMode(q, SDL_BLENDMODE_NONE);
    SDL_SetTextureColorMod(e, 255, 255, 255);
    SDL_SetTextureAlphaMod(e, 255);
    SDL_SetTextureBlendMode(e, SDL_BLENDMODE_NONE);
}

// ---------------------------------------------------------------------------
// chromatic — 镜头色散：红/蓝通道各画一张加性副本，红略放大、蓝略缩小，
//   形成从中心向外的径向色边（px 0..4，0 = 无操作）。只做"加"，不画底帧。
// ---------------------------------------------------------------------------
inline void chromatic(SDL_Renderer* r, SDL_Texture* frameTex, double px) {
    if (!r || !frameTex) return;
    if (!(px > 0.0)) return;                 // 0 / 负数 = no-op
    px = clampD(px, 0.0, 4.0);
    int a = clampI((int)std::lround(34.0 + px * 16.0), 24, 110);   // 强度随 px 增长但保持"微弱"

    RenderStateGuard rsg(r);
    TextureStateGuard tsg(frameTex);
    SDL_SetTextureBlendMode(frameTex, SDL_BLENDMODE_ADD);
    SDL_SetTextureScaleMode(frameTex, SDL_ScaleModeLinear);

    // 红：略放大（向外偏移）；蓝：略缩小（向内偏移）。
    SDL_FRect red;
    red.x = (float)(-px);
    red.y = (float)(-px * 0.75);
    red.w = (float)(FX_W + 2.0 * px);
    red.h = (float)(FX_H + 1.5 * px);
    SDL_FRect blue;
    blue.x = (float)(px);
    blue.y = (float)(px * 0.75);
    blue.w = (float)(FX_W - 2.0 * px);
    blue.h = (float)(FX_H - 1.5 * px);

    SDL_SetTextureColorMod(frameTex, 255, 40, 40);
    SDL_SetTextureAlphaMod(frameTex, (Uint8)a);
    SDL_RenderCopyF(r, frameTex, nullptr, &red);

    SDL_SetTextureColorMod(frameTex, 40, 60, 255);
    SDL_SetTextureAlphaMod(frameTex, (Uint8)(a * 3 / 4));
    SDL_RenderCopyF(r, frameTex, nullptr, &blue);
}

// ---------------------------------------------------------------------------
// radialBlur — 径向（变焦）模糊：围绕 (cx,cy) 叠加若干张逐渐放大的低 alpha 副本。
//   strength = 最大屏幕空间偏移（px，0..120）；samples 会被夹到 5..8。
//   不画底帧 —— 调用方先画 frameTex。读/写不同纹理，每张副本逐次缩放绘制。
// ---------------------------------------------------------------------------
inline void radialBlur(SDL_Renderer* r, SDL_Texture* frameTex, double cx, double cy,
                       double strength, int samples) {
    if (!r || !frameTex) return;
    if (!(strength > 0.0)) return;
    strength = clampD(strength, 0.0, 120.0);
    samples = clampI(samples, 5, 8);
    RenderStateGuard rsg(r);
    TextureStateGuard tsg(frameTex);
    SDL_SetTextureBlendMode(frameTex, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(frameTex, 255, 255, 255);
    SDL_SetTextureScaleMode(frameTex, SDL_ScaleModeLinear);

    // 屏幕最远角到 (cx,cy) 的距离，用来把"像素偏移"换算成缩放比例。
    double dx0 = std::max(cx, (double)FX_W - cx);
    double dy0 = std::max(cy, (double)FX_H - cy);
    double maxR = std::sqrt(dx0 * dx0 + dy0 * dy0);
    if (maxR < 1.0) maxR = 1.0;

    for (int i = samples; i >= 1; --i) {
        double t = (double)i / (double)samples;      // 1 = 最大缩放
        double s = 1.0 + (strength * t) / maxR;
        int a = clampI((int)std::lround(24.0 - 10.0 * t), 8, 26);
        SDL_SetTextureAlphaMod(frameTex, (Uint8)a);
        SDL_FRect dst;
        dst.x = (float)(cx - cx * s);
        dst.y = (float)(cy - cy * s);
        dst.w = (float)((double)FX_W * s);
        dst.h = (float)((double)FX_H * s);
        SDL_RenderCopyF(r, frameTex, nullptr, &dst);
    }
}

// ---------------------------------------------------------------------------
// vignette — 缓存的 800x600 径向暗角蒙版：strength 0..200，暗角颜色可调。
//   一次 RenderCopy，零逐帧分配。
// ---------------------------------------------------------------------------
inline void vignette(SDL_Renderer* r, int strength, int cr, int cg, int cb) {
    if (!r) return;
    strength = clampI(strength, 0, 200);
    if (strength <= 0) return;

    Cache& c = cache(r);
    SDL_Texture* v = ensureVignette(r, c);
    if (!v) return;

    RenderStateGuard rsg(r);
    SDL_SetTextureBlendMode(v, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(v, (Uint8)clampI(cr, 0, 255),
                              (Uint8)clampI(cg, 0, 255),
                              (Uint8)clampI(cb, 0, 255));
    SDL_SetTextureAlphaMod(v, (Uint8)strength);
    SDL_RenderCopy(r, v, nullptr, nullptr);
    SDL_SetTextureColorMod(v, 255, 255, 255);
    SDL_SetTextureAlphaMod(v, 255);
}

// ---------------------------------------------------------------------------
// vignetteBaked — vignette() 的预烘焙版本：把 (strength, color) 直接烘进静态
//   800x600 贴图，逐帧只需一次无 color/alpha mod 的 BLEND copy（软件渲染器下
//   省掉每帧 mod 开销）。像素与 vignette() 等价（≥1 LSB 舍入差，见 perf 记录）。
//   仅用于 strength/color 在连续帧内恒定的场景（如 Ch3 过场）；其余仍用 vignette()。
//   缓存按 (strength, color) 键控；每换一个组合重建一次（约 1~3 ms，可忽略）。
// ---------------------------------------------------------------------------
inline void vignetteBaked(SDL_Renderer* r, int strength, int cr, int cg, int cb) {
    if (!r) return;
    strength = clampI(strength, 0, 200);
    if (strength <= 0) return;
    Cache& c = cache(r);
    const int rr = clampI(cr, 0, 255), gg = clampI(cg, 0, 255), bb = clampI(cb, 0, 255);
    if (!c.vigBaked || c.vigKeyS != strength || c.vigKeyR != rr || c.vigKeyG != gg || c.vigKeyB != bb) {
        if (c.vigBaked) SDL_DestroyTexture(c.vigBaked);
        c.vigBaked = nullptr;
        SDL_Surface* mask = SDL_CreateRGBSurfaceWithFormat(0, FX_W, FX_H, 32, SDL_PIXELFORMAT_ARGB8888);
        if (mask) {
            Uint32* mp = reinterpret_cast<Uint32*>(mask->pixels);
            const int mpitch = mask->pitch / 4;
            for (int y = 0; y < FX_H; ++y) {
                double dy = ((double)y + 0.5 - FX_H * 0.5) / (FX_H * 0.5);
                for (int x = 0; x < FX_W; ++x) {
                    double dx = ((double)x + 0.5 - FX_W * 0.5) / (FX_W * 0.5);
                    double rr2 = std::sqrt(dx * dx + dy * dy);
                    double t = smoothStep(0.52, 1.32, rr2);
                    int a = clampI((int)std::lround(t * t * 255.0), 0, 255);
                    int ba = (a * strength) / 255;
                    // 旧路径用 SDL color/alpha mod；软件渲染器 color mod 等价于 (c*255)>>8。
                    mp[y * mpitch + x] = SDL_MapRGBA(mask->format,
                        (Uint8)((rr * 255) >> 8), (Uint8)((gg * 255) >> 8), (Uint8)((bb * 255) >> 8), (Uint8)ba);
                }
            }
            c.vigBaked = makeStaticAlphaTexture(r, mask);
            SDL_FreeSurface(mask);
            c.vigKeyS = strength; c.vigKeyR = rr; c.vigKeyG = gg; c.vigKeyB = bb;
        }
    }
    if (!c.vigBaked) return;
    RenderStateGuard rsg(r);
    SDL_SetTextureBlendMode(c.vigBaked, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(c.vigBaked, 255, 255, 255);
    SDL_SetTextureAlphaMod(c.vigBaked, 255);
    SDL_RenderCopy(r, c.vigBaked, nullptr, nullptr);
}

// ---------------------------------------------------------------------------
// grain — 确定性胶片颗粒：每帧 900~1600 个稀疏像素，坐标/数量都由
//   (frame, i) 的哈希决定，同帧重绘完全一致，不是"成块闪烁"。
//   strength 0..80（alpha）；亮粒 / 暗粒两批各一次 SDL_RenderDrawPoints。
// ---------------------------------------------------------------------------
inline void grain(SDL_Renderer* r, int frame, int strength) {
    if (!r) return;
    strength = clampI(strength, 0, 80);
    if (strength <= 0) return;

    Cache& c = cache(r);
    const int n = 900 + (int)(hashU32((uint32_t)frame * 0x9e3779b9U) % 701U);  // 900..1600
    const int nBright = n / 3;
    c.grains.clear();
    c.grainsDim.clear();
    for (int i = 0; i < n; ++i) {
        uint32_t h = hashMix((uint32_t)i, (uint32_t)frame * 0x85ebca6bU + 0x12345U);
        SDL_Point p;
        p.x = (int)(h % (uint32_t)FX_W);
        p.y = (int)((h >> 13) % (uint32_t)FX_H);
        if (i < nBright) c.grains.push_back(p);
        else c.grainsDim.push_back(p);
    }

    RenderStateGuard rsg(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (!c.grains.empty()) {
        SDL_SetRenderDrawColor(r, 236, 240, 255, (Uint8)strength);
        SDL_RenderDrawPoints(r, c.grains.data(), (int)c.grains.size());
    }
    if (!c.grainsDim.empty()) {
        SDL_SetRenderDrawColor(r, 170, 180, 205, (Uint8)clampI(strength / 2, 0, 255));
        SDL_RenderDrawPoints(r, c.grainsDim.data(), (int)c.grainsDim.size());
    }
}

// ---------------------------------------------------------------------------
// letterbox — 上下黑边（barPx 每边），alpha 控制不透明度；贴边一条 1px 半透明
//   软边线让黑边与画面过渡自然。barPx <= 0 时无操作。
// ---------------------------------------------------------------------------
inline void letterbox(SDL_Renderer* r, int barPx, int alpha = 255) {
    if (!r) return;
    barPx = clampI(barPx, 0, FX_H / 2 - 1);
    alpha = clampI(alpha, 0, 255);
    if (barPx <= 0 || alpha <= 0) return;

    RenderStateGuard rsg(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, (Uint8)alpha);
    SDL_Rect top;
    top.x = 0; top.y = 0; top.w = FX_W; top.h = barPx;
    SDL_Rect bot;
    bot.x = 0; bot.y = FX_H - barPx; bot.w = FX_W; bot.h = barPx;
    SDL_RenderFillRect(r, &top);
    SDL_RenderFillRect(r, &bot);

    // 1px 软边：画面一侧压一条半透明线，再向外一条更淡的过渡线。
    SDL_SetRenderDrawColor(r, 0, 0, 0, (Uint8)(alpha * 55 / 100));
    SDL_RenderDrawLine(r, 0, barPx, FX_W, barPx);
    SDL_RenderDrawLine(r, 0, FX_H - barPx - 1, FX_W, FX_H - barPx - 1);
    SDL_SetRenderDrawColor(r, 0, 0, 0, (Uint8)(alpha * 22 / 100));
    SDL_RenderDrawLine(r, 0, barPx + 1, FX_W, barPx + 1);
    SDL_RenderDrawLine(r, 0, FX_H - barPx - 2, FX_W, FX_H - barPx - 2);
}

// ---------------------------------------------------------------------------
// streak — 横向变形宽银幕光斑（anamorphic flare）：以 (x,y) 为心的细长加性光带，
//   逐行二次衰减出"中间亮、上下柔"的横向条纹。len 为全长（px），thickness 为
//   纵向厚度（px），颜色 + alpha 可控。
// ---------------------------------------------------------------------------
inline void streak(SDL_Renderer* r, int x, int y, double len, double thickness,
                   int cr, int cg, int cb, int alpha) {
    if (!r || alpha <= 0 || !(len > 0.5)) return;
    len = clampD(len, 1.0, FX_W * 2.0);
    thickness = clampD(thickness, 1.0, 32.0);
    const int th = clampI((int)std::lround(thickness), 1, 32);

    RenderStateGuard rsg(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    SDL_SetRenderDrawColor(r, (Uint8)clampI(cr, 0, 255),
                              (Uint8)clampI(cg, 0, 255),
                              (Uint8)clampI(cb, 0, 255), (Uint8)clampI(alpha, 0, 255));
    for (int i = 0; i < th; ++i) {
        // t: -1..1，中央行最亮；fall 为二次衰减
        double t = (th == 1) ? 0.0 : ((double)i / (double)(th - 1)) * 2.0 - 1.0;
        double fall = 1.0 - t * t;
        if (fall <= 0.02) continue;
        double halfLen = len * 0.5 * (0.45 + 0.55 * fall);
        int yy = y + i - th / 2;
        int a = (int)std::lround(alpha * fall * fall);
        if (a <= 0) continue;
        SDL_SetRenderDrawColor(r, (Uint8)clampI(cr, 0, 255),
                                  (Uint8)clampI(cg, 0, 255),
                                  (Uint8)clampI(cb, 0, 255), (Uint8)clampI(a, 0, 255));
        SDL_RenderDrawLine(r, (int)std::lround(x - halfLen), yy,
                              (int)std::lround(x + halfLen), yy);
    }
    // 中央一线更亮的核心，避免光带中间发灰。
    SDL_SetRenderDrawColor(r, (Uint8)clampI(cr, 0, 255),
                              (Uint8)clampI(cg, 0, 255),
                              (Uint8)clampI(cb, 0, 255), (Uint8)clampI(alpha, 0, 255));
    SDL_RenderDrawLine(r, (int)std::lround(x - len * 0.28), y,
                          (int)std::lround(x + len * 0.28), y);
}

// ---------------------------------------------------------------------------
// glowDisc — 软加性径向辉光。用缓存的 512x512 同心圆辉光贴图（16 步、
//   二次衰减），任意半径线性缩放，只做一次 RenderCopy；color mod 染色，
//   alpha mod 控制最大亮度（maxAlpha 0..255）。不画底帧。
// ---------------------------------------------------------------------------
inline void glowDisc(SDL_Renderer* r, int cx, int cy, int radius,
                     int cr, int cg, int cb, int maxAlpha) {
    if (!r || radius <= 0) return;
    radius = clampI(radius, 1, 1024);
    maxAlpha = clampI(maxAlpha, 0, 255);
    if (maxAlpha <= 0) return;

    Cache& c = cache(r);
    SDL_Texture* g = ensureGlow(r, c);
    if (!g) return;

    RenderStateGuard rsg(r);
    SDL_SetTextureBlendMode(g, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(g, (Uint8)clampI(cr, 0, 255),
                              (Uint8)clampI(cg, 0, 255),
                              (Uint8)clampI(cb, 0, 255));
    SDL_SetTextureAlphaMod(g, (Uint8)maxAlpha);
    SDL_FRect dst;
    dst.x = (float)(cx - radius);
    dst.y = (float)(cy - radius);
    dst.w = (float)(radius * 2);
    dst.h = (float)(radius * 2);
    SDL_RenderCopyF(r, g, nullptr, &dst);
}

} // namespace Ch2EndFX
