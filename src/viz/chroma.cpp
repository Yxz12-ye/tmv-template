// §6 chroma —— 音高域
//
// 要做的事：
//   · 12 半音圆环，每级一个扇形，energy → 半径与 LUT 位置
//   · 中心显示调性与当前和弦
//   · 换调时整个环的色调跟着切（ChromaState::ringTone 缓动过去，不许硬切）
//   · 起音时外圈闪一下 —— 由 onset 驱动，不是由音量驱动（SPEC §6 硬要求）
//
// v2 的画法约束：
//   · 扇形的抗锯齿靠覆盖率（极角/半径的解析距离），不是先画再模糊
//   · 非响度视觉量：这里天然是 f0 / 调性 / 和弦 —— README 里要说清为什么它对音乐重要
//
// 导演阐述见 README（构图骨架建议：中心放射）。
#include "viz/viz.h"

namespace tmv {

void renderChroma(const Frame& frame, VizState& state, Canvas& canvas) {
  // TODO(§6)
  (void)frame;
  (void)state;
  (void)canvas;
}

}  // namespace tmv