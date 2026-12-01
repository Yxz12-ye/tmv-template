#pragma once
//
// SPEC §0 / §3.3-1：画布是**浮点 RGB 子格缓冲**，不是「一格一个颜色」。
//
//   每帧一块 float RGB[cols*2][rows*4] + 一块 float coverage[cols*2][rows*4]，
//   按最高档（八分块 2×4）分配，实际用多少由 glyph 阶段按档位决定。
//   渲染流程里它是**量化之前**的那层：后处理（render/post.h）就在这块缓冲上做。
//
// 约定：
//   · 坐标单位是**子格**（0..subW-1, 0..subH-1），不是字符格。
//   · 颜色以 source-over 方式合成到 float 缓冲，不做 8bit 截断（那是最后一步的事）。
//   · 所有成员在构造时分配，绘制路径零分配（实时路径硬要求）。
//   · 几何用**覆盖率**（SDF）写进 coverage，不许「先画再模糊」（SPEC §0-C）。
//
#include <cstddef>
#include <vector>

#include "core/types.h"

namespace tmv {

class Canvas {
 public:
  Canvas(int cols, int rows);

  void resize(int cols, int rows);

  [[nodiscard]] int cols() const noexcept { return cols_; }
  [[nodiscard]] int rows() const noexcept { return rows_; }

  // 子格分辨率：宽 = cols × 2，高 = rows × 4（最高档；其余档只用其中一部分）
  [[nodiscard]] int subW() const noexcept { return cols_ * kSubX; }
  [[nodiscard]] int subH() const noexcept { return rows_ * kSubY; }

  // 清成纯黑（覆盖率归零）
  void clear() noexcept;

  // 用某个颜色铺满（覆盖率 = 1），用于背景层
  void fill(Rgb color) noexcept;

  // 用覆盖率写一个子格：source-over 合成，alpha = coverage
  void plot(int x, int y, Rgb color, float coverage) noexcept;

  // 加光（粒子 / 泛光）：只加颜色，不改覆盖率
  void addLight(int x, int y, Rgb color, float amount) noexcept;

  [[nodiscard]] float coverageAt(int x, int y) const noexcept;
  [[nodiscard]] Rgb colorAt(int x, int y) const noexcept;

  // ── 基础图元（内部都用覆盖率算抗锯齿；越界丢弃，渲染器不必自己裁剪） ──
  void vline(int x, int y0, int y1, Rgb color, float coverage = 1.0f) noexcept;
  void hline(int y, int x0, int x1, Rgb color, float coverage = 1.0f) noexcept;
  void line(float x0, float y0, float x1, float y1, Rgb color, float width = 1.0f,
            float coverage = 1.0f) noexcept;
  void rect(int x, int y, int w, int h, Rgb color, float coverage = 1.0f) noexcept;

  // ── 原始缓冲（后处理 / 量化直接用，避免逐格函数调用开销） ──
  [[nodiscard]] const float* rgbData() const noexcept { return rgb_.data(); }
  [[nodiscard]] float* rgbData() noexcept { return rgb_.data(); }
  [[nodiscard]] const float* coverageData() const noexcept { return cov_.data(); }
  [[nodiscard]] float* coverageData() noexcept { return cov_.data(); }

  // 拖影 / 双重缓冲：同尺寸才能交换
  [[nodiscard]] bool sameSize(const Canvas& other) const noexcept {
    return cols_ == other.cols_ && rows_ == other.rows_;
  }
  void swapWith(Canvas& other) noexcept;

 private:
  [[nodiscard]] bool inside(int x, int y) const noexcept {
    return x >= 0 && y >= 0 && x < subW() && y < subH();
  }
  [[nodiscard]] std::size_t index(int x, int y) const noexcept {
    return static_cast<std::size_t>(y) * static_cast<std::size_t>(subW()) +
           static_cast<std::size_t>(x);
  }

  int cols_{0};
  int rows_{0};
  std::vector<float> rgb_;  // subW * subH * 3，0..1
  std::vector<float> cov_;  // subW * subH，0..1
};

}  // namespace tmv