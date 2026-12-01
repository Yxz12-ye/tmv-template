#include "render/canvas.h"

namespace tmv {

Canvas::Canvas(int cols, int rows) : cols_(cols > 0 ? cols : 1),
                                     rows_(rows > 0 ? rows : 1) {
  px_.assign(static_cast<std::size_t>(pixelW()) * static_cast<std::size_t>(pixelH()), Rgb{});
}

void Canvas::resize(int cols, int rows) {
  cols_ = cols > 0 ? cols : 1;
  rows_ = rows > 0 ? rows : 1;
  px_.assign(static_cast<std::size_t>(pixelW()) * static_cast<std::size_t>(pixelH()), Rgb{});
}

void Canvas::clear(Rgb c) noexcept {
  for (auto& p : px_) p = c;
}

void Canvas::put(int x, int y, Rgb c) noexcept {
  if (!inside(x, y)) return;
  px_[index(x, y)] = c;
}

void Canvas::blend(int x, int y, Rgb c, float alpha) noexcept {
  if (!inside(x, y)) return;
  const float a = clamp01(alpha);
  Rgb& dst = px_[index(x, y)];
  dst.r = static_cast<uint8_t>(static_cast<float>(dst.r) + (static_cast<float>(c.r) - static_cast<float>(dst.r)) * a);
  dst.g = static_cast<uint8_t>(static_cast<float>(dst.g) + (static_cast<float>(c.g) - static_cast<float>(dst.g)) * a);
  dst.b = static_cast<uint8_t>(static_cast<float>(dst.b) + (static_cast<float>(c.b) - static_cast<float>(dst.b)) * a);
}

Rgb Canvas::at(int x, int y) const noexcept {
  if (!inside(x, y)) return Rgb{};
  return px_[index(x, y)];
}

void Canvas::vline(int x, int y0, int y1, Rgb c) noexcept {
  if (y0 > y1) {
    const int t = y0;
    y0 = y1;
    y1 = t;
  }
  for (int y = y0; y <= y1; ++y) put(x, y, c);
}

void Canvas::hline(int y, int x0, int x1, Rgb c) noexcept {
  if (x0 > x1) {
    const int t = x0;
    x0 = x1;
    x1 = t;
  }
  for (int x = x0; x <= x1; ++x) put(x, y, c);
}

}  // namespace tmv