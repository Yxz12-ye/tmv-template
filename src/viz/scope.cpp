// §6 scope —— 时域
//
// 要做的事：
//   · 触发式示波器：用上升过零或最大斜率对齐 Frame::scopeL/R 里的窗口，
//     让它横向稳定不抖，窗内 2–3 个周期
//   · 叠加立体声矢量示波器：横轴 L、纵轴 R 的散点 + 中心十字 + 相关系数
//   · 单声道（corrLR ≈ 1）时退化成一条 45° 斜线
//
// v2 的画法约束：
//   · 用 Canvas::line / plot 传**覆盖率**（线的抗锯齿由距离算出来），
//     颜色从 paletteForView(0) 的 LUT 里取，别写死 24bit 原色
//   · 镜头漂移（ScopeState::cameraDrift）用 easeInOutCubic，幅度由 lufs 长时均值调制
//
// README 的导演阐述要能对上：冲击点 / 所在域 / 构图骨架 / 调色板 / 字母表档位 /
// 视觉量 → Frame 字段映射 / 非响度视觉量 / 后处理用哪几项。
#include "viz/viz.h"

namespace tmv {

void renderScope(const Frame& frame, VizState& state, Canvas& canvas) {
  // TODO(§6)
  (void)frame;
  (void)state;
  (void)canvas;
}

}  // namespace tmv