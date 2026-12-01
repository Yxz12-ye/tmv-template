#pragma once
//
// SPEC §6：视图层。
//
// 四个视图，覆盖 时域 / 频域 / 音高域 / 事件域。**形式完全由实现者决定**：
// 这里只给「槽位」和「契约」，一个字都不规定构图——画什么、怎么动、什么形状，
// 都由每个视图自己决定。
//
// 契约（只有这几条硬约束，全部来自 SPEC）：
//   · 纯渲染：不读时钟、不读音频、不读全局；每帧只吃 Frame，状态只在自己的对象里
//   · 几何用覆盖率写进浮点 Canvas（render/canvas.h），颜色从调色板来（render/palette.h）
//   · 不要自己量化 / 自己上色 / 自己选字形——那是 render 层之后统一做的事
//   · 同一输入 + 同一参数 → 逐字节相同输出（随机数只用于初始化）
//   · 切视图 / seek 时 reset() 被调用，历史状态不许留残影
//
#include <cstdint>
#include <memory>

#include "core/types.h"
#include "feature/frame.h"
#include "render/canvas.h"
#include "render/palette.h"

namespace tmv {

// 可用绘图区（子格坐标）：画框与 HUD 之外的矩形。
// 视图应当只在里面构图；尺寸随窗口变化，布局要能退化。
struct Viewport {
  int x{0};
  int y{0};
  int w{0};
  int h{0};
};

class View {
 public:
  virtual ~View() = default;

  // --view 用的名字（小写、短）
  [[nodiscard]] virtual const char* name() const noexcept = 0;

  // 这个视图负责的域，写进 --stats 与 README
  [[nodiscard]] virtual const char* domain() const noexcept = 0;

  // seek / 切歌 / 切视图：清空所有历史
  virtual void reset() noexcept = 0;

  // 画一帧。frame 是这一帧的全部输入，canvas 是浮点子格缓冲。
  virtual void render(const Frame& frame, Canvas& canvas, const Viewport& area) = 0;
};

// ── 四个槽位（各自定义在 src/viz/<域>.cpp）──────────────────────────────
// 返回 nullptr = 这个槽位还没实现（程序会明确报错，不会静默跳过）
std::unique_ptr<View> makeTimeView();
std::unique_ptr<View> makeFrequencyView();
std::unique_ptr<View> makePitchView();
std::unique_ptr<View> makeEventView();

struct ViewSlot {
  const char* name;                   // --view 的名字
  const char* domain;                 // 域标签
  std::unique_ptr<View> (*create)();  // 工厂
};

inline constexpr int kViewCount = 4;

[[nodiscard]] const ViewSlot* viewSlots() noexcept;

// 名字 → 槽位下标；不认识返回 -1
[[nodiscard]] int findViewSlot(const char* name) noexcept;

// 视图切换的交叉淡入：两张画布按 t∈[0,1] 混到 out（浮点域，量化之前）
void blendCanvases(const Canvas& a, const Canvas& b, float t, Canvas& out) noexcept;

}  // namespace tmv