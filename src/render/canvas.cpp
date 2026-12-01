#include "render/canvas.h"

#include <algorithm>
#include <cmath>

namespace tmv {

Canvas::Canvas(int cols, int rows) {
  resize(cols, rows);
}

void Canvas::resize(int cols, int rows) {
  cols_ = cols > 0 ? cols : 1;
  rows_ = rows > 0 ? rows : 1;
  const std::size_t n =
      static_cast<std::size_t>(subW()) * static_cast<std::size_t>(subH());
  rgb_.assign(n * 3u, 0.0f);
  cov_.assign(n, 0.0f);
}

void Canvas::clear() noexcept {
  std::fill(rgb_.begin(), rgb_.end(), 0.0f);
  std::fill(cov_.begin(), cov_.end(), 0.0f);
}

void Canvas::fill(Rgb color) noexcept {
  const float r = channelOf(color.r);
  const float g = channelOf(color.g);
  const float b = channelOf(color.b);
  for (std::size_t i = 0; i + 2 < rgb_.size(); i += 3) {
    rgb_[i + 0] = r;
    rgb_[i + 1] = g;
    rgb_[i + 2] = b;
  }
  std::fill(cov_.begin(), cov_.end(), 1.0f);
}

void Canvas::plot(int x, int y, Rgb color, float coverage) noexcept {
  if (!inside(x, y)) return;
  const float a = clamp01(coverage);
  if (a <= 0.0f) return;

  const std::size_t i = index(x, y);
  const float dstA = cov_[i];
  const float outA = a + dstA * (1.0f - a);
  if (outA <= 0.0f) return;

  const float inv = 1.0f / outA;
  const float keep = dstA * (1.0f - a);
  float* p = rgb_.data() + i * 3u;
  p[0] = (channelOf(color.r) * a + p[0] * keep) * inv;
  p[1] = (channelOf(color.g) * a + p[1] * keep) * inv;
  p[2] = (channelOf(color.b) * a + p[2] * keep) * inv;
  cov_[i] = outA;
}

void Canvas::addLight(int x, int y, Rgb color, float amount) noexcept {
  if (!inside(x, y)) return;
  const float a = clamp01(amount);
  if (a <= 0.0f) return;

  const std::size_t i = index(x, y);
  float* p = rgb_.data() + i * 3u;
  p[0] = clamp01(p[0] + channelOf(color.r) * a);
  p[1] = clamp01(p[1] + channelOf(color.g) * a);
  p[2] = clamp01(p[2] + channelOf(color.b) * a);
  // 有光就该看得见：覆盖率按 a 抬升（不是覆盖，取上限）
  cov_[i] = cov_[i] + (1.0f - cov_[i]) * a;
}

float Canvas::coverageAt(int x, int y) const noexcept {
  if (!inside(x, y)) return 0.0f;
  return cov_[index(x, y)];
}

Rgb Canvas::colorAt(int x, int y) const noexcept {
  if (!inside(x, y)) return Rgb{};
  const std::size_t i = index(x, y);
  const float* p = rgb_.data() + i * 3u;
  return rgb(toByte(p[0]), toByte(p[1]), toByte(p[2]));
}

void Canvas::vline(int x, int y0, int y1, Rgb color, float coverage) noexcept {
  if (y0 > y1) std::swap(y0, y1);
  for (int y = y0; y <= y1; ++y) plot(x, y, color, coverage);
}

void Canvas::hline(int y, int x0, int x1, Rgb color, float coverage) noexcept {
  if (x0 > x1) std::swap(x0, x1);
  for (int x = x0; x <= x1; ++x) plot(x, y, color, coverage);
}

void Canvas::line(float x0, float y0, float x1, float y1, Rgb color, float width,
                  float coverage) noexcept {
  // 覆盖率来自「子格中心到线段的距离」——解析抗锯齿，不是画完再模糊（SPEC §0-C）
  const float half = 0.5f * (width > 0.0f ? width : 1.0f);
  const float dx = x1 - x0;
  const float dy = y1 - y0;
  const float len2 = dx * dx + dy * dy;

  const int minX = static_cast<int>(std::floor(std::min(x0, x1) - half - 1.0f));
  const int maxX = static_cast<int>(std::ceil(std::max(x0, x1) + half + 1.0f));
  const int minY = static_cast<int>(std::floor(std::min(y0, y1) - half - 1.0f));
  const int maxY = static_cast<int>(std::ceil(std::max(y0, y1) + half + 1.0f));

  for (int y = minY; y <= maxY; ++y) {
    for (int x = minX; x <= maxX; ++x) {
      const float px = static_cast<float>(x);
      const float py = static_cast<float>(y);
      float t = 0.0f;
      if (len2 > 1e-6f) t = clamp01(((px - x0) * dx + (py - y0) * dy) / len2);
      const float cx = x0 + dx * t;
      const float cy = y0 + dy * t;
      const float dist = std::sqrt((px - cx) * (px - cx) + (py - cy) * (py - cy));
      const float cov = clamp01(half + 0.5f - dist) * clamp01(coverage);
      if (cov > 0.0f) plot(x, y, color, cov);
    }
  }
}

void Canvas::rect(int x, int y, int w, int h, Rgb color, float coverage) noexcept {
  if (w <= 0 || h <= 0) return;
  for (int yy = y; yy < y + h; ++yy) {
    for (int xx = x; xx < x + w; ++xx) plot(xx, yy, color, coverage);
  }
}

void Canvas::swapWith(Canvas& other) noexcept {
  std::swap(cols_, other.cols_);
  std::swap(rows_, other.rows_);
  rgb_.swap(other.rgb_);
  cov_.swap(other.cov_);
}

}  // namespace tmv