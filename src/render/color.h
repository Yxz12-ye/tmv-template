#pragma once
//
// §3.3-2 / §8 颜色：
//   · 色带在感知均匀空间里插值（Oklab），不要直接拿 RGB 线性插值
//   · 限量调色板（render/palette.h）才是颜色来源；这里是色彩空间工具与终端色深降级
//   · 颜色降级：truecolor → 256 → 16 → 纯 ASCII，四档都得能看
//
#include <cstdint>

#include "core/types.h"

namespace tmv {

// ---------------------------------------------------------------------------
// Oklab（Björn Ottosson）。这里只放声明与常量，实现留给自己写。
// ---------------------------------------------------------------------------
struct Oklab {
  float L{0.0f};
  float a{0.0f};
  float b{0.0f};
};

// sRGB(0..1) ↔ Oklab
[[nodiscard]] Oklab toOklab(Rgb c) noexcept;
[[nodiscard]] Rgb fromOklab(Oklab lab) noexcept;

// 在 Oklab 空间里插值，t=0 → x，t=1 → y
[[nodiscard]] Rgb mixOklab(Rgb x, Rgb y, float t) noexcept;

// 多段色带：在给定控制点上按 t∈[0,1] 取色，段内 Oklab 插值
[[nodiscard]] Rgb sampleRamp(const Rgb* stops, int stopCount, float t) noexcept;

// ---------------------------------------------------------------------------
// 色深
// ---------------------------------------------------------------------------
enum class ColorDepth : uint8_t {
  TrueColor,  // 24-bit
  Ansi256,    // 256 色
  Ansi16,     // 16 色
  Ascii,      // 只靠字符密度
};

// "truecolor" / "256" / "16" / "ascii" / "auto"；不认识的返回 TrueColor
[[nodiscard]] ColorDepth parseColorDepth(const char* s) noexcept;
[[nodiscard]] const char* colorDepthName(ColorDepth d) noexcept;

// 6×6×6 立方 + 灰阶最近的 256 色索引（返回 0..255）
[[nodiscard]] uint8_t quantize256(Rgb c) noexcept;

// 16 色里最接近的一个（返回 0..15，ANSI 顺序）
[[nodiscard]] uint8_t quantize16(Rgb c) noexcept;

}  // namespace tmv