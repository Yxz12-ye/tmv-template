#include "render/palette.h"

#include <cstring>

namespace tmv {

namespace {

// ── 四套内置 LUT（每套 ≤32 色，全部写死在这里，不是配置文件） ──────────────
// 调色板是美术决定，不是配置项：改这里等于换风格，README 的导演阐述要跟着改。

// 铜红 → 骨白，单一色相家族的明度阶梯 + 一点色相偏移
constexpr Rgb kEmber[] = {
    rgb(0x0d, 0x07, 0x06), rgb(0x1f, 0x0d, 0x08), rgb(0x38, 0x14, 0x0a),
    rgb(0x57, 0x1c, 0x0b), rgb(0x79, 0x25, 0x0a), rgb(0x9c, 0x32, 0x09),
    rgb(0xbf, 0x46, 0x0e), rgb(0xd9, 0x66, 0x1c), rgb(0xe8, 0x8c, 0x33),
    rgb(0xf2, 0xb1, 0x55), rgb(0xfa, 0xd2, 0x83), rgb(0xff, 0xe9, 0xb8),
    rgb(0xff, 0xf7, 0xdf),
};

// 蓝晒（cyanotype）：普鲁士蓝到纸白
constexpr Rgb kCyanotype[] = {
    rgb(0x02, 0x06, 0x0f), rgb(0x04, 0x0f, 0x22), rgb(0x06, 0x1c, 0x38),
    rgb(0x0a, 0x2c, 0x52), rgb(0x0e, 0x40, 0x6e), rgb(0x14, 0x59, 0x86),
    rgb(0x1d, 0x76, 0x9c), rgb(0x2f, 0x96, 0xb0), rgb(0x51, 0xb3, 0xbf),
    rgb(0x7f, 0xcc, 0xd0), rgb(0xb4, 0xe2, 0xe4), rgb(0xe0, 0xf5, 0xf6),
};

// 兰花紫：紫罗兰到脂粉白
constexpr Rgb kOrchid[] = {
    rgb(0x0b, 0x04, 0x10), rgb(0x1b, 0x08, 0x24), rgb(0x30, 0x0d, 0x3c),
    rgb(0x48, 0x13, 0x56), rgb(0x62, 0x1a, 0x72), rgb(0x7d, 0x24, 0x8d),
    rgb(0x99, 0x33, 0xa3), rgb(0xb4, 0x4c, 0xb4), rgb(0xcf, 0x6f, 0xbf),
    rgb(0xe4, 0x96, 0xc8), rgb(0xf2, 0xbd, 0xd6), rgb(0xfc, 0xe0, 0xe9),
};

// 骨灰（bone）：几乎无彩，靠明度与抖动撑结构——去色测试的主场
constexpr Rgb kBone[] = {
    rgb(0x05, 0x05, 0x05), rgb(0x10, 0x10, 0x10), rgb(0x1d, 0x1d, 0x1b),
    rgb(0x2c, 0x2c, 0x28), rgb(0x3d, 0x3d, 0x38), rgb(0x51, 0x51, 0x4a),
    rgb(0x68, 0x68, 0x5f), rgb(0x82, 0x82, 0x76), rgb(0x9e, 0x9e, 0x90),
    rgb(0xbb, 0xbb, 0xab), rgb(0xd6, 0xd6, 0xc6), rgb(0xf0, 0xf0, 0xe2),
};

constexpr Palette kPalettes[] = {
    {"ember", "铜红 / 橙", static_cast<int>(sizeof(kEmber) / sizeof(kEmber[0])), kEmber},
    {"cyanotype", "普鲁士蓝 / 青", static_cast<int>(sizeof(kCyanotype) / sizeof(kCyanotype[0])),
     kCyanotype},
    {"orchid", "紫罗兰 / 粉", static_cast<int>(sizeof(kOrchid) / sizeof(kOrchid[0])), kOrchid},
    {"bone", "无彩 / 明度", static_cast<int>(sizeof(kBone) / sizeof(kBone[0])), kBone},
};

constexpr int kPaletteCount = static_cast<int>(sizeof(kPalettes) / sizeof(kPalettes[0]));

// 4×4 Bayer 矩阵 / 16（标准有序抖动）
constexpr int kBayer4[4][4] = {
    {0, 8, 2, 10},
    {12, 4, 14, 6},
    {3, 11, 1, 9},
    {15, 7, 13, 5},
};

}  // namespace

const Palette* paletteByName(const char* name) noexcept {
  if (name == nullptr) return nullptr;
  for (int i = 0; i < kPaletteCount; ++i) {
    if (std::strcmp(kPalettes[i].name, name) == 0) return &kPalettes[i];
  }
  return nullptr;
}

const Palette* defaultPalette() noexcept { return &kPalettes[0]; }

const Palette* paletteForView(int viewIndex) noexcept {
  // 视图顺序与 viz.cpp 的 viewSlots() 一致：time / freq / pitch / event
  // （这只是默认配色的分工，不限制任何视图的构图）
  if (viewIndex < 0 || viewIndex >= kPaletteCount) return defaultPalette();
  return &kPalettes[viewIndex];
}

const char* paletteNameForView(int viewIndex) noexcept {
  return paletteForView(viewIndex)->name;
}

float bayer4x4(int x, int y) noexcept {
  const int xi = ((x % 4) + 4) % 4;
  const int yi = ((y % 4) + 4) % 4;
  return static_cast<float>(kBayer4[yi][xi]) * (1.0f / 16.0f);
}

float temporalDither(std::uint64_t frameIndex) noexcept {
  // 帧序号 → [0,1)：黄金比例小数部分，确定性、与墙钟无关
  const double v = static_cast<double>(frameIndex) * 0.6180339887498949;
  const double frac = v - static_cast<double>(static_cast<std::uint64_t>(v));
  return static_cast<float>(frac);
}

float ditherOffset(int x, int y, std::uint64_t frameIndex) noexcept {
  return 0.7f * bayer4x4(x, y) + 0.3f * temporalDither(frameIndex);
}

Rgb quantizeToPalette(const Palette& palette, const Rgb& c, float dither) noexcept {
  const int n = palette.count > 0 ? palette.count : 1;
  if (palette.lut == nullptr) return c;

  // 抖动幅度 ≈ 一格 LUT 的间距：量化误差被摊成噪声，等效多 2bit 色深
  const float amp = 255.0f / static_cast<float>(n);
  const float off = (clamp01(dither) - 0.5f) * amp;

  const float r = clampf(static_cast<float>(c.r) + off, 0.0f, 255.0f);
  const float g = clampf(static_cast<float>(c.g) + off, 0.0f, 255.0f);
  const float b = clampf(static_cast<float>(c.b) + off, 0.0f, 255.0f);

  // TODO(§3.3-2): 距离换成 Oklab（render/color.h 里有转换），现在用加权 RGB，
  //               在深色段会略微偏暗，明度优先的骨架因此够用但不理想。
  int best = 0;
  float bestD = 3.0e38f;
  for (int i = 0; i < n; ++i) {
    const float dr = r - static_cast<float>(palette.lut[i].r);
    const float dg = g - static_cast<float>(palette.lut[i].g);
    const float db = b - static_cast<float>(palette.lut[i].b);
    const float d = 2.0f * dr * dr + 4.0f * dg * dg + 3.0f * db * db;
    if (d < bestD) {
      bestD = d;
      best = i;
    }
  }
  return palette.lut[best];
}

}  // namespace tmv