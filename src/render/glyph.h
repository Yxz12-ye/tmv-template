#pragma once
//
// SPEC §3.2 / §3.3：子格字母表。
//
//   一格 = 前景色 + 背景色 + 一个字形 mask（约 50 bit），不是「一个色块」。
//   这一层的任务：把 Canvas 的浮点覆盖率 + 颜色，变成**字符格**（字形 + 双色）。
//
//   half    ▀ ▄ █    1×2 子采样（最小可用档，垂直 ≥2 是硬底线）
//   quad    ▘▝▖▗▚▞   2×2
//   octant  1/8 块    2×4（Legacy Computing，SMP 码位，写 UTF-16 要代理对）
//   braille ⠀…⣿      2×4，单色换分辨率
//   auto    逐格选择（局部色差大 → 双色档；色差小但要细节 → braille）
//
#include <cstdint>
#include <vector>

#include "core/types.h"
#include "render/canvas.h"
#include "render/palette.h"

namespace tmv {

enum class GlyphSet : std::uint8_t { Auto, Half, Quad, Octant, Braille };

[[nodiscard]] const char* glyphSetName(GlyphSet s) noexcept;
[[nodiscard]] GlyphSet parseGlyphSet(const char* s) noexcept;

// 每格承载的垂直子像素数（硬底线 ≥2，SPEC §3.2）
[[nodiscard]] int verticalSubpixels(GlyphSet s) noexcept;

// 有效像素数：cols × rows × (每格水平子格 × 垂直子格)，按 SPEC §3.2 表折算
[[nodiscard]] int effectivePixels(int cols, int rows, GlyphSet s) noexcept;

// 运行期字形表探测（SPEC §3.2）：终端字体不支持某档时降级到 half 并提示，
// 不许画成豆腐块。返回实际可用的最高档。
[[nodiscard]] GlyphSet resolveGlyphSet(GlyphSet requested, bool* degraded) noexcept;

// 一个字符格（POD：char32_t + 两个 24bit 色）
struct GlyphCell {
  char32_t glyph{U' '};
  Rgb fg{};
  Rgb bg{};
};

// 字符格缓冲：预分配、复用，per-frame 不分配
class GlyphFrame {
 public:
  GlyphFrame() = default;
  GlyphFrame(int cols, int rows) { resize(cols, rows); }

  void resize(int cols, int rows);

  [[nodiscard]] int cols() const noexcept { return cols_; }
  [[nodiscard]] int rows() const noexcept { return rows_; }

  [[nodiscard]] GlyphCell& at(int x, int y) noexcept {
    return cells_[static_cast<std::size_t>(y) * static_cast<std::size_t>(cols_) +
                  static_cast<std::size_t>(x)];
  }
  [[nodiscard]] const GlyphCell& at(int x, int y) const noexcept {
    return cells_[static_cast<std::size_t>(y) * static_cast<std::size_t>(cols_) +
                  static_cast<std::size_t>(x)];
  }

  void fill(Rgb bg) noexcept;

  // HUD / 帮助浮层用：写单个字符与一段 ASCII 文本（越界丢弃）
  void putChar(int x, int y, char32_t glyph, Rgb fg, Rgb bg) noexcept;
  void putText(int x, int y, const char* ascii, Rgb fg, Rgb bg) noexcept;

  [[nodiscard]] const std::vector<GlyphCell>& cells() const noexcept { return cells_; }

 private:
  int cols_{0};
  int rows_{0};
  std::vector<GlyphCell> cells_;
};

struct GlyphConfig {
  GlyphSet set{GlyphSet::Auto};
  // 运行期探测失败时降级到的档（SPEC §3.2：不支持就降级并提示，不许画豆腐块）
  GlyphSet fallback{GlyphSet::Half};
};

// --stats 的字形分布（SPEC §8.1-3：单一档 100% 说明没用上字母表）
// degraded = 请求了高级档但被降级（SPEC §3.4：降档必须体现在 --stats 里，不许静默）
struct GlyphUsage {
  float half{0.0f};
  float quad{0.0f};
  float octant{0.0f};
  float braille{0.0f};
  bool degraded{false};
};

// 量化路径的最后一环：Canvas(浮点子格) + 调色板 + 帧序号 → 字符格。
//   · 颜色一律经 quantizeToPalette 出来（不许直接输出 24bit 原值）
//   · 抖动用 bayer4x4 + temporalDither(frameIndex)
//   · 选择器输入只有「SDF 覆盖率」与「局部色差」，运行期确定性
void buildGlyphFrame(const Canvas& canvas, const Palette& palette, const GlyphConfig& cfg,
                     std::uint64_t frameIndex, GlyphFrame& out, GlyphUsage* usage);

}  // namespace tmv