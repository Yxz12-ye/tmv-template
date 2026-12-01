#pragma once
//
// 最底层的无依赖小工具。任何一层都可以 include 它。
//
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace tmv {

// 8 位 RGB。画布内部用这个，终端色深的量化在 render/color 里做。
struct Rgb {
  uint8_t r{0};
  uint8_t g{0};
  uint8_t b{0};
};

[[nodiscard]] constexpr Rgb rgb(uint8_t r, uint8_t g, uint8_t b) noexcept {
  return Rgb{r, g, b};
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

// ---------------------------------------------------------------------------
// 一阶平滑器：attack 快、release 慢（§3「所有可视量都要有 attack 快、release 慢
// 的平滑，不许硬跳」）。
//
// 用法：每个「帧」调用一次 update(target)，取 value()。
// 时间常数与帧率绑定，所以按帧推进而不是按墙钟——确定性回放（§5）才成立。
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