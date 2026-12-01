// §4.4 field —— 事件域
//
// 要做的事：
//   · onset 驱动的粒子系统：粒子有速度、重力、寿命、淡出；
//     onset 强度决定生成数量与初速
//   · 粒子留轨迹，靠衰减做余晖
//   · 低频能量（Frame::lowEnergy）驱动背景的缓慢呼吸
//   · 长时间静音时画面缓慢归于平静：不能断崖式全黑，也不能停住不动
//   · 粒子池预分配，实时路径零分配
#include "viz/viz.h"

namespace tmv {

void renderField(const Frame& frame, VizState& state, Canvas& canvas) {
  // TODO(§4.4)
  (void)frame;
  (void)state;
  (void)canvas;
}

}  // namespace tmv