#pragma once
//
// §5 要求自己写 FFT（radix-2 或 split-radix）+ Hann 窗，帧长 1024/2048，50% 重叠。
// 这里只给接口：实现留给自己写。
//
#include <complex>
#include <cstddef>
#include <vector>

namespace tmv {

// 原地 radix-2 迭代 FFT。size 必须是 2 的幂。
class Fft {
 public:
  explicit Fft(int size);

  [[nodiscard]] int size() const noexcept { return n_; }

  // 原地正变换：re/im 各 n 个元素，输入时 im 应为 0。
  void forward(float* re, float* im) const;

  // 便捷入口：时域 input[n] → 幅度谱 outBins[n/2+1]（已做 2/N 归一化）
  void magnitudeSpectrum(const float* input, float* outBins) const;

 private:
  int n_{0};
  int levels_{0};
  std::vector<std::complex<float>> twiddles_;  // 预计算 e^{-2πik/N}
  std::vector<int> bitrev_;                    // 位反转置换表
};

// 周期型 Hann 窗（w[i] = 0.5 - 0.5·cos(2πi/n)），配合 50% 重叠做 COLA
void hannWindow(std::size_t n, float* out);

[[nodiscard]] std::vector<float> makeHann(std::size_t n);

}  // namespace tmv