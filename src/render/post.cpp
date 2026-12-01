#include "render/post.h"

#include <algorithm>
#include <cmath>

namespace tmv {

void PostStage::resize(int cols, int rows) {
  cols_ = cols > 0 ? cols : 1;
  rows_ = rows > 0 ? rows : 1;
  const std::size_t n = static_cast<std::size_t>(cols_ * kSubX) *
                        static_cast<std::size_t>(rows_ * kSubY) * 3u;
  trail_.assign(n, 0.0f);
  trailValid_ = false;
  smoothersReady_ = false;
}

void PostStage::reset() noexcept {
  std::fill(trail_.begin(), trail_.end(), 0.0f);
  trailValid_ = false;
  bloom_.reset(0.0f);
  flux_.reset(0.0f);
  lufs_.reset(0.0f);
  corr_.reset(0.5f);
  // 注意：配置参数不重置，只有历史状态清零（SPEC §7「seek / 切视图时清零」）
}

void PostStage::derive(const Frame& frame, PostParams& out) noexcept {
  if (!smoothersReady_) {
    // 按 60fps 的帧间隔配置；实时回放与 render 虚拟回放都走同一套系数，确定性一致
    bloom_.configure(45.0f, 260.0f);
    flux_.configure(30.0f, 220.0f);
    lufs_.configure(120.0f, 600.0f);
    corr_.configure(80.0f, 400.0f);
    smoothersReady_ = true;
  }

  const float onset = bloom_.update(clamp01(frame.onsetStrength));
  const float flux = flux_.update(clamp01(frame.flux));
  const float lufs = lufs_.update(normalize(frame.lufs, -40.0f, -10.0f));
  // -1..1 → 0..1（1 = 完全相关 = 单声道，0 = 两个声道互不相干）
  const float corr = corr_.update(clamp01(0.5f * (frame.corrLR + 1.0f)));

  out.bloom = onset;
  out.bloomRadius = remap01(onset, 2.0f, 7.0f);

  // 相关性低 → 色散大（立体声越宽越色散）
  out.aberration = clamp01(1.0f - corr);

  // 60bpm 长拖影 / 180bpm 短拖影：bpm 高 → 衰减系数大 → 尾巴短
  out.trailDecay = remap01(normalize(frame.bpm, 60.0f, 180.0f), 0.88f, 0.58f);

  // 安静时暗角重
  out.vignette = remap01(lufs, 0.80f, 0.22f);

  // 扫描线随整体活跃度收放（安静时几乎不可见，不让它变成静态滤镜）
  out.scanline = remap01(flux, 0.06f, 0.22f);

  // 颗粒由 flux 调制：静音时近似为零（SPEC §7 明确允许这一条，不算随机装饰）
  out.grain = flux * 0.30f;

  // 镜头晃动：每拍一次微冲，幅度由 onsetStrength（子格单位）
  const float phase = frame.beatPhase * 6.2831853f;
  const float amp = clamp01(frame.onsetStrength) * 1.1f;
  out.shakeSubX = std::sin(phase) * amp;
  out.shakeSubY = std::sin(phase * 2.0f) * amp * 0.5f;
}

void PostStage::apply(const PostParams& params, Canvas& canvas,
                      std::uint64_t /*frameIndex*/) noexcept {
  const int sw = canvas.subW();
  const int sh = canvas.subH();
  float* rgbBuf = canvas.rgbData();
  const std::size_t pixels = static_cast<std::size_t>(sw) * static_cast<std::size_t>(sh);

  // ── 1. 拖影（trail）：每帧全量更新，缓冲与画布同尺寸 ─────────────────────
  if (trail_.size() == pixels * 3u) {
    const float decay = clamp01(params.trailDecay);
    for (std::size_t i = 0; i < pixels * 3u; ++i) {
      const float lit = trailValid_ ? trail_[i] * decay : 0.0f;
      const float v = std::max(rgbBuf[i], lit);
      trail_[i] = v;
      rgbBuf[i] = v;
    }
    trailValid_ = true;
  }

  // ── 2. 暗角（vignette）：安静时重，由 lufs 调制 ──────────────────────────
  if (params.vignette > 0.001f) {
    const float cx = static_cast<float>(sw) * 0.5f;
    const float cy = static_cast<float>(sh) * 0.5f;
    const float norm = 1.0f / (cx * cx + cy * cy);
    const float amount = clamp01(params.vignette);
    for (int y = 0; y < sh; ++y) {
      const float dy = static_cast<float>(y) - cy;
      for (int x = 0; x < sw; ++x) {
        const float dx = static_cast<float>(x) - cx;
        const float r2 = (dx * dx + dy * dy) * norm;  // 0 = 中心，1 = 角
        const float k = 1.0f - amount * smoothstep01(clamp01((r2 - 0.15f) * 1.35f));
        const std::size_t i = (static_cast<std::size_t>(y) * static_cast<std::size_t>(sw) +
                               static_cast<std::size_t>(x)) * 3u;
        rgbBuf[i + 0] *= k;
        rgbBuf[i + 1] *= k;
        rgbBuf[i + 2] *= k;
      }
    }
  }

  // ── 3. 扫描线（scanline）：逐子格行交替压暗，幅度由 flux 调制 ────────────
  if (params.scanline > 0.001f) {
    const float amount = clamp01(params.scanline);
    for (int y = 1; y < sh; y += 2) {
      const float k = 1.0f - amount;
      const std::size_t rowBase = static_cast<std::size_t>(y) * static_cast<std::size_t>(sw) * 3u;
      for (int x = 0; x < sw; ++x) {
        const std::size_t i = rowBase + static_cast<std::size_t>(x) * 3u;
        rgbBuf[i + 0] *= k;
        rgbBuf[i + 1] *= k;
        rgbBuf[i + 2] *= k;
      }
    }
  }

  // TODO(§7): 泛光（bloom，onsetStrength 调制，在浮点域做分离高斯再叠加）、
  //           色散（aberration，R/B 通道按 corrLR 横向错位）、
  //           胶片颗粒（grain，flux 调制的确定性噪声）、
  //           镜头晃动（shakeSubX/Y，按 beatPhase 做子格平移）。
  //           四项都必须留在浮点域、量化之前（SPEC §0-F）。
}

}  // namespace tmv