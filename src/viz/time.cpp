// 时域槽位。
//
// 这个视图只回答一件事：**声音在时间上长什么样**。
// 画什么形状、怎么动、占多少版面，全由你决定——这里刻意不给构图建议。
//
// SPEC §6 的通用要求（四个视图都要满足）：
//   · 至少有一个视觉量**不是响度**，并在 README 的导演阐述里说明它对音乐为什么重要
//   · 不许主要由整体响度驱动的柱状 / 块状图；不许彩虹色带；不许与音频无关的装饰动画
//   · 静音时不许全黑、不许静止（极慢极暗的呼吸）
//
// 画法约束（SPEC §0 / §3.3）：
//   · 用覆盖率画进浮点 Canvas，颜色取 paletteForView(0)，不要自己量化
//   · 位移 / 缩放用缓动；状态按帧推进，不许读墙钟
#include "render/palette.h"
#include "viz/viz.h"

namespace tmv {
namespace {

class TimeView final : public View {
 public:
  [[nodiscard]] const char* name() const noexcept override { return "time"; }
  [[nodiscard]] const char* domain() const noexcept override { return "时域"; }

  void reset() noexcept override {
    // TODO(§4)：seek / 切歌 / 切视图时清空所有历史
  }

  void render(const Frame& frame, Canvas& canvas, const Viewport& area) override {
    // TODO(§6)
    (void)frame;
    (void)canvas;
    (void)area;
  }

 private:
  // 这个视图自己的状态放在这里，怎么组织都行。
};

}  // namespace

std::unique_ptr<View> makeTimeView() { return std::make_unique<TimeView>(); }

}  // namespace tmv