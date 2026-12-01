#pragma once
//
// 分析器：把解码后的 PCM 变成一帧 Frame（§5）。
//
// 这个类活在自己的线程里（或 probe 的单线程循环里），不属于实时音频回调。
// 内部要自己实现：FFT+Hann、mel 滤波器组、RMS/峰值/LUFS、
// 频谱通量+自适应阈值、BPM 自相关、chroma+Krumhansl+和弦模板、f0。
//
#include <cstddef>
#include <vector>

#include "core/types.h"
#include "feature/frame.h"

namespace tmv {

struct AnalyzerConfig {
  int fftSize{kFftSize};        // 1024 或 2048
  int hopSize{0};               // 0 = 50% 重叠
  int melBands{32};             // 24–48
  double minHz{20.0};
  double maxHz{16000.0};
};

class Analyzer {
 public:
  explicit Analyzer(const AnalyzerConfig& cfg);
  ~Analyzer();

  Analyzer(const Analyzer&) = delete;
  Analyzer& operator=(const Analyzer&) = delete;

  // 喂交错 PCM（channels=1 或 2），输出一帧完整特征。
  // 只在攒够一个 hop 时才真正更新分析状态；返回 true 表示 out 被刷新。
  bool process(const float* interleaved, int channels, std::size_t frames,
               double sampleRate, Frame& out);

  // 切歌 / seek 后清空所有历史状态（§2「不留旧状态残影」）
  void reset();

  [[nodiscard]] int hopSize() const noexcept { return hop_; }

 private:
  AnalyzerConfig cfg_{};
  int hop_{0};
  // TODO(§5): FFT 实例、mel 滤波器组、通量自适应阈值历史、
  //           onset 包络环形缓冲、节拍相位、chroma 平滑、f0 分析窗口…
};

}  // namespace tmv