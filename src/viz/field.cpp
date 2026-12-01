// §6 field —— 事件域
//
// 要做的事：
//   · onset 驱动的粒子系统：粒子有速度、重力、寿命、淡出，onset 强度决定生成数量与初速
//   · 粒子留轨迹，靠衰减做余晖；低频能量驱动背景的缓慢呼吸
//   · 长时间静音时画面缓慢归于平静，不能断崖式全黑，也不能停住不动
//     （静音要有「底噪呼吸」：由 rms 与时钟的低频分量驱动，且极慢、极暗）
//
// 确定性约束（SPEC §8）：
//   · 随机数只用于初始化与生成参数（FieldState::rng），
//     运行期每一次变化都必须能追溯到 Frame 里的某个字段
//   · 粒子的颜色用 tone（LUT 位置）而不是 RGB，量化统一在 render 层之后做
//
// 导演阐述见 README（构图骨架建议：大留白）。
#include "viz/viz.h"

namespace tmv {

void renderField(const Frame& frame, VizState& state, Canvas& canvas) {
  // TODO(§6)
  (void)frame;
  (void)state;
  (void)canvas;
}

}  // namespace tmv