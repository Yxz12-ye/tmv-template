#pragma once
//
// SPEC §6 视图层：渲染器是纯函数
//
//     void render(const Frame&, VizState&, Canvas&)
//
// 不读时钟、不读音频、不读全局；状态推进以帧为单位，不以墙钟。
// 唯一可变的持久状态就是 VizState，它由 app 层持有并原样传给每个视图。
//
// 四个视图必须分别扎根于四个不同的信号域：
//   scope     —— 时域
//   waterfall —— 频域
//   chroma    —— 音高域
//   field     —— 事件域
//
// v2 的变化：画的是**浮点子格 Canvas**（render/canvas.h）。
//   · 几何用覆盖率（SDF）画，不要「先画 1 像素再模糊」
//   · 颜色从调色板 LUT 里取（render/palette.h），不要直接拍 24bit 原色
//   · 量化、抖动、字形选择都在 render 层之后统一做，视图里不许自己量化
//
#include <array>
#include <cstdint>
#include <vector>

#include "core/types.h"
#include "feature/frame.h"
#include "render/canvas.h"

namespace tmv {

// ── 1. scope：触发式示波器 + 立体声矢量示波器 ────────────────────────────
struct ScopeState {
  int trigger{-1};                  // 本帧触发点（样本下标）
  std::array<float, 4096> histL{};  // 矢量示波器的 L/R 余辉点（环形）
  std::array<float, 4096> histR{};
  int histCount{0};
  int histHead{0};
  float cameraDrift{0.0f};  // 镜头缓慢漂移（由 lufs 长时均值调制幅度）
};

// ── 2. waterfall：滚动声谱 ───────────────────────────────────────────────
struct WaterfallState {
  std::vector<float> rows;  // 历史行：subW × 行数 × 3（浮点，不做 8bit 截断）
  int head{0};
  int written{0};
  std::array<float, kNumBins> peakHold{};
  float peakDecay{0.0f};
};

// ── 3. chroma：12 半音圆环 ───────────────────────────────────────────────
struct ChromaState {
  std::array<float, kPitchClasses> smoothed{};
  float ringTone{0.0f};     // 换调时整体色调的过渡值（0..1 对应 LUT 位置）
  float targetTone{0.0f};
  float onsetFlash{0.0f};   // 只由 onset 驱动，不由音量驱动
};

// ── 4. field：onset 驱动的粒子系统 ───────────────────────────────────────
struct Particle {
  float x{0.0f};
  float y{0.0f};
  float vx{0.0f};
  float vy{0.0f};
  float life{0.0f};
  float maxLife{1.0f};
  float tone{0.0f};  // LUT 位置，不是 RGB：颜色必须从调色板来
};

struct FieldState {
  std::vector<Particle> particles;
  // 随机数只用于初始化与生成参数；运行期每次变化都必须能追溯到 Frame 字段
  std::uint64_t rng{0x9E3779B97F4A7C15ull};
  float breath{0.0f};  // 低频能量驱动的背景呼吸
  float quiet{0.0f};   // 长时间静音的衰减量（不能断崖式全黑，也不能停住）
};

// ── 所有视图共享的持久状态 ───────────────────────────────────────────────
struct VizState {
  ScopeState scope;
  WaterfallState waterfall;
  ChromaState chroma;
  FieldState field;

  int current{0};         // 当前视图下标
  int previous{0};        // 上一个视图（交叉淡入用）
  float crossfade{1.0f};  // 0 → 切换刚开始，1 → 已经切完（200–300ms）

  // seek / 切歌 / 切视图时全部清零（SPEC §4「不留旧状态残影」）
  void resetViewStates() noexcept;
};

using RenderFn = void (*)(const Frame&, VizState&, Canvas&);

struct ViewDesc {
  const char* name;
  RenderFn render;
};

inline constexpr int kViewCount = 4;

// scope / waterfall / chroma / field 的实现表（定义在 viz.cpp）
[[nodiscard]] const ViewDesc* viewTable() noexcept;

// 名字 → 下标；不认识返回 -1
[[nodiscard]] int findView(const char* name) noexcept;

// 视图切换的交叉淡入：把两张画布按 t∈[0,1] 混到 out（浮点域，量化之前）
void blendCanvases(const Canvas& a, const Canvas& b, float t, Canvas& out) noexcept;

// ── 各视图实现（src/viz/*.cpp）─────────────────────────────────────────
void renderScope(const Frame& frame, VizState& state, Canvas& canvas);
void renderWaterfall(const Frame& frame, VizState& state, Canvas& canvas);
void renderChroma(const Frame& frame, VizState& state, Canvas& canvas);
void renderField(const Frame& frame, VizState& state, Canvas& canvas);

}  // namespace tmv