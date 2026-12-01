// §4.1 scope —— 时域
//
// 要做的事：
//   · 触发式示波器：用上升过零或最大斜率对齐 Frame::scopeL/R 里的窗口，
//     让它横向稳定不抖，窗内 2–3 个周期
//   · 叠加立体声矢量示波器：横轴 L、纵轴 R 的散点 + 中心十字 + 相关系数
//   · 单声道（corrLR ≈ 1）时退化成一条 45° 斜线
#include "viz/viz.h"

namespace tmv {

void renderScope(const Frame& frame, VizState& state, Canvas& canvas) {
  // TODO(§4.1)
  (void)frame;
  (void)state;
  (void)canvas;
}

}  // namespace tmv