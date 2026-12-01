#pragma once
//
// 最底层的无依赖小工具。任何一层都可以 include 它。
//
// 这里只放「纯函数 + 纯数据」：不 include Windows 头、不持有全局状态。
//
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace tmv {

// ---------------------------------------------------------------------------
//  画幅上限（SPEC §3.1）：clamp 到 320 列 × 90 行，最小 80×24
// ---------------------------------------------------------------------------
inline constexpr int kMaxCols = 320;
inline constexpr int kMaxRows = 90;
inline constexpr int kMinCols = 80;
inline constexpr int kMinRows = 24;

// 子格采样上限：一格 2×4 = 八分块（SPEC §3.2）
inline constexpr int kSubX = 2;
inline constexpr int kSubY = 4;

// 8 位 RGB。画布内部是浮点，这个类型用于调色板、BMP 导出、终端量化。
struct Rgb {
  std::uint8_t r{0};
  std::uint8_t g{0};
  std::uint8_t b{0};
};

[[nodiscard]] constexpr Rgb rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) noexcept {
  return Rgb{r, g, b};
}

[[nodiscard]] constexpr float channelOf(std::uint8_t v) noexcept {
  return static_cast<float>(v) * (1.0f / 255.0f);
}

[[nodiscard]] constexpr std::uint8_t toByte(float v01) noexcept {
  const float v = v01 < 0.0f ? 0.0f : (v01 > 1.0f ? 1.0f : v01);
  return static_cast<std::uint8_t>(v * 255.0f + 0.5f);
}

[[nodiscard]] constexpr float clampf(float v, float lo, float hi) noexcept {
  return v < lo ? lo : (v > hi ? hi : v);
}

[[nodiscard]] constexpr float clamp01(float v) noexcept { return clampf(v, 0.0f, 1.0f); }

[[nodiscard]] constexpr float lerpf(float a, float b, float t) noexcept {
  return a + (b - a) * t;
}

// 把 0..1 映射到 [lo, hi]
[[nodiscard]] constexpr float remap01(float t, float lo, float hi) noexcept {
  return lo + (hi - lo) * clamp01(t);
}

// 把 v 从 [inLo, inHi] 线性映射到 0..1 并 clamp
[[nodiscard]] constexpr float normalize(float v, float inLo, float inHi) noexcept {
  if (inHi <= inLo) return 0.0f;
  return clamp01((v - inLo) / (inHi - inLo));
}

// ---------------------------------------------------------------------------
//  缓动（SPEC §3.3-5：所有位移/缩放用缓动，不用线性）
// ---------------------------------------------------------------------------
[[nodiscard]] constexpr float easeInOutCubic(float t) noexcept {
  const float x = clamp01(t);
  if (x < 0.5f) return 4.0f * x * x * x;
  const float u = -2.0f * x + 2.0f;          // 1 → 0
  return 1.0f - u * u * u * 0.5f;
}

[[nodiscard]] constexpr float easeOutCubic(float t) noexcept {
  const float x = 1.0f - clamp01(t);
  return 1.0f - x * x * x;
}

[[nodiscard]] constexpr float smoothstep01(float t) noexcept {
  const float x = clamp01(t);
  return x * x * (3.0f - 2.0f * x);
}

// ---------------------------------------------------------------------------
// 一阶平滑器：attack 快、release 慢（SPEC §5「所有可视量都要有 attack 快、
// release 慢的平滑，不许硬跳」）。
//
// 用法：每个「帧」调用一次 update(target)，取 value()。
// 时间常数与帧率绑定，所以按帧推进而不是按墙钟——确定性回放（SPEC §8）才成立。
// ---------------------------------------------------------------------------
class Smoother {
 public:
  // attackMs / releaseMs 是 10%→90% 的近似时间常数；updateHz 是每秒调用次数
  void configure(float attackMs, float releaseMs, float updateHz = 60.0f) noexcept {
    attackCoef_ = coef(attackMs, updateHz);
    releaseCoef_ = coef(releaseMs, updateHz);
  }

  float update(float target) noexcept {
    const float a = target > value_ ? attackCoef_ : releaseCoef_;
    value_ += (target - value_) * a;
    return value_;
  }

  [[nodiscard]] float value() const noexcept { return value_; }

  // seek / 切歌 / 切视图时清空（SPEC §4「不留旧状态残影」）
  void reset(float v = 0.0f) noexcept { value_ = v; }

 private:
  static float coef(float ms, float hz) noexcept {
    if (ms <= 0.0f || hz <= 0.0f) return 1.0f;
    const float dt = 1.0f / hz;
    return 1.0f - std::exp(-dt / (ms * 0.001f));
  }

  float value_{0.0f};
  float attackCoef_{1.0f};
  float releaseCoef_{1.0f};
};

}  // namespace tmv