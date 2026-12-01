// 频域槽位。
//
// 这个视图只回答一件事：**能量在频率上怎么分布**。
// 形状、方向、是否留历史、是否分带，全由你决定——这里不给构图建议。
//
// SPEC §6 的通用要求：非响度视觉量至少一个；不许响度柱状图、彩虹色带、与音频无关的装饰；
// 静音时不许全黑也不许静止。
//
// 画法约束（SPEC §0 / §3.3）：
//   · 覆盖率写进浮点 Canvas，颜色取 paletteForView(1)，不要自己量化
//   · 明度结构优先于色相（去色测试要能读懂）
#include "render/palette.h"
#include "viz/viz.h"

namespace tmv {
namespace {

class FrequencyView final : public View {
 public:
  [[nodiscard]] const char* name() const noexcept override { return "freq"; }
  [[nodiscard]] const char* domain() const noexcept override { return "频域"; }

  void reset() noexcept override {
    // TODO(§4)：清空历史（帧缓冲 / 峰值保持 / 平滑器…）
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

std::unique_ptr<View> makeFrequencyView() { return std::make_unique<FrequencyView>(); }

}  // namespace tmv