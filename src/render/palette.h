#pragma once
//
// SPEC §3.3-2 / §3.3-3：限量调色板 + 抖动量化。
//
//   · 每个视图一套 ≤32 色 LUT，**写死在源码里**（不是配置文件），带名字。
//   · 所有最终像素色 = LUT 色经抖动混合而来 —— 24bit 全彩等于「没有调色」。
//   · 抖动 = 4×4 Bayer 有序抖动（空间）+ 帧序号相位（时间，量化补偿，
//     相当于多 2bit 色深）。时间抖动只许用帧序号，不许用墙钟（SPEC §8 确定性）。
//
#include <cstdint>

#include "core/types.h"

namespace tmv {

inline constexpr int kMaxPaletteColors = 32;

struct Palette {
  const char* name;    // "ember" / "cyanotype" …
  const char* family;  // 色相家族，写进 README 的导演阐述
  int count;           // 1..32
  const Rgb* lut;      // 指向静态表
};

// 内置调色板。不认识的返回 nullptr（由调用方回落到 defaultPalette）。
[[nodiscard]] const Palette* paletteByName(const char* name) noexcept;
[[nodiscard]] const Palette* defaultPalette() noexcept;

// 每个视图的默认调色板（README 的导演阐述里要对得上）
[[nodiscard]] const Palette* paletteForView(int viewIndex) noexcept;
[[nodiscard]] const char* paletteNameForView(int viewIndex) noexcept;

// 4×4 Bayer 有序抖动的阈值（0..1）。x/y 用**子格**坐标。
[[nodiscard]] float bayer4x4(int x, int y) noexcept;

// 时间抖动相位 0..1：只由帧序号决定（同一帧永远同一个值）。
[[nodiscard]] float temporalDither(std::uint64_t frameIndex) noexcept;

// 空间 + 时间抖动合并成一次偏移量（0..1）
[[nodiscard]] float ditherOffset(int x, int y, std::uint64_t frameIndex) noexcept;

// 量化：c 先按 dither(0..1) 做有序抖动偏移，再取 LUT 里最近的色。
[[nodiscard]] Rgb quantizeToPalette(const Palette& palette, const Rgb& c,
                                    float dither) noexcept;

}  // namespace tmv