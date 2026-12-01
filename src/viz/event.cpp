// 事件域槽位。
//
// 这个视图只回答一件事：**什么时刻发生了什么事**（起音、节拍、乐句边界…）。
// 事件的表达形式完全自由——这里不给构图建议。
//
// SPEC §6 的通用要求：非响度视觉量至少一个（事件时刻本身就是）；
// 静音时不许全黑也不许静止（要有极慢极暗的呼吸）；
// 运行期每一次变化都必须能追溯到 Frame 的某个字段，随机数只用于初始化。
//
// 画法约束（SPEC §0 / §3.3）：
//   · 覆盖率写进浮点 Canvas，颜色取 paletteForView(3)，不要自己量化
#include "render/palette.h"
#include "viz/viz.h"

namespace tmv {
namespace {

class EventView final : public View {
 public:
  [[nodiscard]] const char* name() const noexcept override { return "event"; }
  [[nodiscard]] const char* domain() const noexcept override { return "事件域"; }

  void reset() noexcept override {
    // TODO(§4)：清空历史
  }

  void render(const Frame& frame, Canvas& canvas, const Viewport& area) override {
    // TODO(§6)
    (void)frame;
    (void)canvas;
    (void)area;
  }

 private:
  // 自己的状态放这里。
};

}  // namespace

std::unique_ptr<View> makeEventView() { return std::make_unique<EventView>(); }

}  // namespace tmv