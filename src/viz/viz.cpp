#include "viz/viz.h"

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

}  // namespace tmv