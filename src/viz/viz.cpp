#include "viz/viz.h"

#include <algorithm>
#include <cstring>

namespace tmv {

const ViewDesc* viewTable() noexcept {
  static const ViewDesc kViews[kViewCount] = {
      {"scope", &renderScope},
      {"waterfall", &renderWaterfall},
      {"chroma", &renderChroma},
      {"field", &renderField},
  };
  return kViews;
}

int findView(const char* name) noexcept {
  if (name == nullptr) return -1;
  const ViewDesc* v = viewTable();
  for (int i = 0; i < kViewCount; ++i) {
    if (std::strcmp(v[i].name, name) == 0) return i;
  }
  return -1;
}

void VizState::resetViewStates() noexcept {
  scope = ScopeState{};
  chroma = ChromaState{};
  field.particles.clear();  // 保留容量，不释放（实时路径不重新分配）
  field.breath = 0.0f;
  field.quiet = 0.0f;
  field.rng = 0x9E3779B97F4A7C15ull;

  waterfall.head = 0;
  waterfall.written = 0;
  waterfall.peakDecay = 0.0f;
  waterfall.peakHold.fill(0.0f);
  // rows 只清内容不释放：尺寸在 resize 时定下，之后每帧复用
  std::fill(waterfall.rows.begin(), waterfall.rows.end(), 0.0f);
}

void blendCanvases(const Canvas& a, const Canvas& b, float t, Canvas& out) noexcept {
  const float k = clamp01(t);
  if (!a.sameSize(out) || !b.sameSize(out)) {
    // 尺寸不一致说明调用方没在 resize 时同步——直接把 a 拷过去，别做无意义的混合
    if (a.sameSize(out)) {
      std::copy(a.rgbData(), a.rgbData() + static_cast<std::size_t>(out.subW()) *
                                            static_cast<std::size_t>(out.subH()) * 3u,
                out.rgbData());
      std::copy(a.coverageData(),
                a.coverageData() + static_cast<std::size_t>(out.subW()) *
                                       static_cast<std::size_t>(out.subH()),
                out.coverageData());
    }
    return;
  }

  const std::size_t n3 = static_cast<std::size_t>(out.subW()) *
                         static_cast<std::size_t>(out.subH()) * 3u;
  const std::size_t n1 = n3 / 3u;
  float* dst = out.rgbData();
  float* dstCov = out.coverageData();

  for (std::size_t i = 0; i < n3; ++i) {
    dst[i] = lerpf(a.rgbData()[i], b.rgbData()[i], k);
  }
  for (std::size_t i = 0; i < n1; ++i) {
    dstCov[i] = lerpf(a.coverageData()[i], b.coverageData()[i], k);
  }
}

}  // namespace tmv