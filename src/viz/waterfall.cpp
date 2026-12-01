// §4.2 waterfall —— 频域
//
// 要做的事：
//   · 滚动瀑布声谱：纵轴对数频率（标 mel 刻度），能量映射到一条自己设计的
//     感知均匀色带（不要彩虹，用 color.h 的 Oklab 插值）
//   · 顶部叠加峰值保持包络 + 实时频谱曲线
//   · 每帧把最左边一列推进历史（WaterfallState::rows / head）
#include "viz/viz.h"

namespace tmv {

void renderWaterfall(const Frame& frame, VizState& state, Canvas& canvas) {
  // TODO(§4.2)
  (void)frame;
  (void)state;
  (void)canvas;
}

}  // namespace tmv