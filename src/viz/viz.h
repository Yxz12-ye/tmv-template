#pragma once
//
// §4 视图层：渲染器是纯函数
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
#include <array>
#include <cstdint>
#include <vector>

#include "core/types.h"
#include "feature/frame.h"
#include "render/canvas.h"

namespace tmv {

// ── 1. scope：触发式示波器 + 立体声矢量示波器 ────────────────────────────
struct ScopeState {
  int trigger{-1};                 // 本帧触发点（样本下标）
  std::array<float, 4096> histL{}; // 矢量示波器的 L/R 余辉点（环形）
  std::array<float, 4096> histR{};
  int histCount{0};
  int histHead{0};
};

// ── 2. waterfall：滚动声谱 ───────────────────────────────────────────────
struct WaterfallState {
  std::vector<Rgb> rows;            // 历史行，pixelW() × colCount 个像素
  int head{0};
  int written{0};
  std::array<float, kNumBins> peakHold{};
  float peakDecay{0.0f};
};

// ── 3. chroma：12 半音圆环 ───────────────────────────────────────────────
struct ChromaState {
  std::array<float, kPitchClasses> smoothed{};
  float ringHue{0.0f};      // 换调时整体色调的过渡值
  float targetHue{0.0f};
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
  Rgb color{};
};

struct FieldState {
  std::vector<Particle> particles;
  // 随机数只用于初始化与生成参数；运行期每次变化都必须能追溯到 Frame 字段
  std::uint64_t rng{0x9E3779B97F4A7C15ull};
  float breath{0.0f};   // 低频能量驱动的背景呼吸
  float quiet{0.0f};    // 长时间静音的衰减量（不能断崖式全黑，也不能停住）
};

// ── 所有视图共享的持久状态 ───────────────────────────────────────────────
struct VizState {
  ScopeState scope;
  WaterfallState waterfall;
  ChromaState chroma;
  FieldState field;

  int current{0};          // 当前视图下标
  int previous{0};         // 上一个视图（交叉淡入用）
  float crossfade{1.0f};   // 0 → 切换刚开始，1 → 已经切完（200–300ms）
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

// ── 各视图实现（src/viz/*.cpp）─────────────────────────────────────────
void renderScope(const Frame& frame, VizState& state, Canvas& canvas);
void renderWaterfall(const Frame& frame, VizState& state, Canvas& canvas);
void renderChroma(const Frame& frame, VizState& state, Canvas& canvas);
void renderField(const Frame& frame, VizState& state, Canvas& canvas);

}  // namespace tmv