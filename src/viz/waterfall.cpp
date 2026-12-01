// §6 waterfall —— 频域
//
// 要做的事：
//   · 滚动瀑布声谱：纵轴对数频率并标 mel 刻度，能量映射到调色板 LUT 里的一档
//   · 顶部叠加峰值保持包络 + 实时频谱曲线
//
// v2 的画法约束：
//   · 历史行进 WaterfallState::rows（浮点），每帧写一行、指针环形推进；
//   · 能量 → LUT 位置必须单调（明度优先），不许彩虹色带（SPEC §0）
//   · 噪声底要压到接近纸色，否则铺满之后整屏都是可见的底色，糊成一片
//
// 导演阐述见 README（构图骨架建议：横向长条）。
#include "viz/viz.h"

namespace tmv {

void renderWaterfall(const Frame& frame, VizState& state, Canvas& canvas) {
  // TODO(§6)
  (void)frame;
  (void)state;
  (void)canvas;
}

}  // namespace tmv