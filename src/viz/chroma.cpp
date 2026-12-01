// §4.3 chroma —— 音高域
//
// 要做的事：
//   · 12 半音圆环，每级一个扇形，能量 → 半径与亮度
//   · 中心显示调性和当前和弦；换调时整个环的色调跟着切（ChromaState::ringHue 过渡）
//   · 起音时外圈闪一下——由 Frame::onset / onsetStrength 驱动，不是由音量驱动
#include "viz/viz.h"

namespace tmv {

void renderChroma(const Frame& frame, VizState& state, Canvas& canvas) {
  // TODO(§4.3)
  (void)frame;
  (void)state;
  (void)canvas;
}

}  // namespace tmv