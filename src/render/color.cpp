#include "render/color.h"

#include <cstring>

namespace tmv {

// TODO(§3.3): 下面四个函数是骨架里的占位实现——它们**没有**做正确的色彩空间转换，
// 只是保证编译通过、接口固定。写真正实现时把 (void) 标记删掉。
//
// 参考：
//   l = 0.4122214708*r + 0.5363325363*g + 0.0514459929*b   （线性 RGB）
//   再取立方根、乘 Oklab 矩阵；Rgb 要先做 sRGB → 线性（pow 2.2 左右或精确曲线）。

Oklab toOklab(Rgb c) noexcept {
  const float r = static_cast<float>(c.r) / 255.0f;
  const float g = static_cast<float>(c.g) / 255.0f;
  const float b = static_cast<float>(c.b) / 255.0f;
  return Oklab{0.2126f * r + 0.7152f * g + 0.0722f * b, 0.0f, 0.0f};
}

Rgb fromOklab(Oklab lab) noexcept {
  const float v = clamp01(lab.L);
  const auto q = static_cast<uint8_t>(v * 255.0f + 0.5f);
  return Rgb{q, q, q};
}

Rgb mixOklab(Rgb x, Rgb y, float t) noexcept {
  // TODO(§3.3): 转为 Oklab 插值再转回；当前退化成整数线性插值。
  const float k = clamp01(t);
  return rgb(static_cast<uint8_t>(lerpf(static_cast<float>(x.r), static_cast<float>(y.r), k)),
             static_cast<uint8_t>(lerpf(static_cast<float>(x.g), static_cast<float>(y.g), k)),
             static_cast<uint8_t>(lerpf(static_cast<float>(x.b), static_cast<float>(y.b), k)));
}

Rgb sampleRamp(const Rgb* stops, int stopCount, float t) noexcept {
  if (stops == nullptr || stopCount <= 0) return Rgb{};
  if (stopCount == 1) return stops[0];
  const float k = clamp01(t) * static_cast<float>(stopCount - 1);
  const int i = static_cast<int>(k);
  if (i >= stopCount - 1) return stops[stopCount - 1];
  return mixOklab(stops[i], stops[i + 1], k - static_cast<float>(i));
}

ColorDepth parseColorDepth(const char* s) noexcept {
  if (s == nullptr) return ColorDepth::TrueColor;
  if (std::strcmp(s, "256") == 0) return ColorDepth::Ansi256;
  if (std::strcmp(s, "16") == 0) return ColorDepth::Ansi16;
  if (std::strcmp(s, "ascii") == 0) return ColorDepth::Ascii;
  return ColorDepth::TrueColor;  // "truecolor" / "auto"
}

const char* colorDepthName(ColorDepth d) noexcept {
  switch (d) {
    case ColorDepth::TrueColor: return "truecolor";
    case ColorDepth::Ansi256:   return "256";
    case ColorDepth::Ansi16:    return "16";
    case ColorDepth::Ascii:     return "ascii";
  }
  return "?";
}

uint8_t quantize256(Rgb c) noexcept {
  // TODO(§3.3): 6×6×6 立方 + 24 级灰阶里取欧氏距离最近者。当前是粗糙的 3-3-2 近似。
  const uint8_t r = static_cast<uint8_t>(c.r * 5 / 255);
  const uint8_t g = static_cast<uint8_t>(c.g * 5 / 255);
  const uint8_t b = static_cast<uint8_t>(c.b * 5 / 255);
  return static_cast<uint8_t>(16 + 36 * r + 6 * g + b);
}

uint8_t quantize16(Rgb c) noexcept {
  // TODO(§3.3): 16 色调色板最近邻。当前只按亮度粗分。
  const int lum = (c.r * 299 + c.g * 587 + c.b * 114) / 1000;
  return static_cast<uint8_t>(lum > 127 ? 15 : 0);
}

}  // namespace tmv