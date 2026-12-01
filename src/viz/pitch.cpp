// 音高域槽位。
//
// 这个视图只回答一件事：**现在是哪些音，和声关系如何**。
// 用圆、用网格、用线、用面，都是你的选择——这里不给构图建议。
//
// SPEC §6 的通用要求：非响度视觉量至少一个（这里天然是音高 / 调性 / 和弦）；
// 不许响度柱状图、彩虹色带、与音频无关的装饰；静音时不许全黑也不许静止。
//
// 画法约束（SPEC §0 / §3.3）：
//   · 覆盖率写进浮点 Canvas，颜色取 paletteForView(2)，不要自己量化
#include "render/palette.h"
#include "viz/viz.h"

namespace tmv {
namespace {

class PitchView final : public View {
 public:
  [[nodiscard]] const char* name() const noexcept override { return "pitch"; }
  [[nodiscard]] const char* domain() const noexcept override { return "音高域"; }

  void reset() noexcept override {
    // TODO(§4)：清空历史与平滑状态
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

std::unique_ptr<View> makePitchView() { return std::make_unique<PitchView>(); }

}  // namespace tmv