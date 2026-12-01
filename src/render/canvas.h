#pragma once
//
// §4 画布：内部是 RGB 帧缓冲，最小单位是「半个字符」——纵向每格 2 个子像素，
// 输出时用 ▀ / ▄ / █ / 空格 组合（不许整格糊一个颜色）。
//
// 这一层只管像素；终端编码、差分重绘、颜色状态机都在 render/terminal。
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

  // 子像素分辨率：宽 = 列数，高 = 行数 × 2
  [[nodiscard]] int pixelW() const noexcept { return cols_; }
  [[nodiscard]] int pixelH() const noexcept { return rows_ * 2; }

  void clear(Rgb c) noexcept;

  // 越界直接丢弃（渲染器不必自己裁剪）
  void put(int x, int y, Rgb c) noexcept;

  // 目标色按 alpha 混合（alphablend，不做 gamma 修正，需要时用 color.h 的 Oklab）
  void blend(int x, int y, Rgb c, float alpha) noexcept;

  [[nodiscard]] Rgb at(int x, int y) const noexcept;

  // 纵向画一条线（x 固定），供 waterfall / scope 用
  void vline(int x, int y0, int y1, Rgb c) noexcept;

  // 横向画一条线（y 固定），供进度条 / 中心十字用
  void hline(int y, int x0, int x1, Rgb c) noexcept;

  [[nodiscard]] const std::vector<Rgb>& pixels() const noexcept { return px_; }

 private:
  [[nodiscard]] bool inside(int x, int y) const noexcept {
    return x >= 0 && y >= 0 && x < pixelW() && y < pixelH();
  }
  [[nodiscard]] std::size_t index(int x, int y) const noexcept {
    return static_cast<std::size_t>(y) * static_cast<std::size_t>(cols_) +
           static_cast<std::size_t>(x);
  }

  int cols_{0};
  int rows_{0};
  std::vector<Rgb> px_;
};

}  // namespace tmv