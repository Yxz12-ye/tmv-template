#include "viz/viz.h"

#include <algorithm>
#include <cstring>

namespace tmv {

const ViewSlot* viewSlots() noexcept {
  static const ViewSlot kSlots[kViewCount] = {
      {"time", "时域", &makeTimeView},
      {"freq", "频域", &makeFrequencyView},
      {"pitch", "音高域", &makePitchView},
      {"event", "事件域", &makeEventView},
  };
  return kSlots;
}

int findViewSlot(const char* name) noexcept {
  if (name == nullptr) return -1;
  const ViewSlot* slots = viewSlots();
  for (int i = 0; i < kViewCount; ++i) {
    if (std::strcmp(slots[i].name, name) == 0) return i;
  }
  return -1;
}

void blendCanvases(const Canvas& a, const Canvas& b, float t, Canvas& out) noexcept {
  const float k = clamp01(t);
  const std::size_t pixels =
      static_cast<std::size_t>(out.subW()) * static_cast<std::size_t>(out.subH());

  if (!a.sameSize(out) || !b.sameSize(out)) {
    // 尺寸不一致说明调用方没在 resize 时同步——直接拷贝，不做无意义的混合
    if (a.sameSize(out)) {
      std::copy(a.rgbData(), a.rgbData() + pixels * 3u, out.rgbData());
      std::copy(a.coverageData(), a.coverageData() + pixels, out.coverageData());
    }
    return;
  }

  float* dst = out.rgbData();
  float* dstCov = out.coverageData();
  for (std::size_t i = 0; i < pixels * 3u; ++i) {
    dst[i] = lerpf(a.rgbData()[i], b.rgbData()[i], k);
  }
  for (std::size_t i = 0; i < pixels; ++i) {
    dstCov[i] = lerpf(a.coverageData()[i], b.coverageData()[i], k);
  }
}

}  // namespace tmv