#include "dsp/fft.h"

#include <cmath>

namespace tmv {

namespace {
constexpr double kPi = 3.14159265358979323846;
}  // namespace

Fft::Fft(int size) : n_(size > 0 ? size : 1) {
  levels_ = 0;
  while ((1 << levels_) < n_) ++levels_;

  twiddles_.resize(static_cast<std::size_t>(n_) / 2);
  for (int i = 0; i < n_ / 2; ++i) {
    const double phase = -2.0 * kPi * static_cast<double>(i) / static_cast<double>(n_);
    twiddles_[static_cast<std::size_t>(i)] = {static_cast<float>(std::cos(phase)),
                                              static_cast<float>(std::sin(phase))};
  }

  bitrev_.resize(static_cast<std::size_t>(n_));
  for (int i = 0; i < n_; ++i) {
    int r = 0;
    for (int b = 0; b < levels_; ++b) r |= ((i >> b) & 1) << (levels_ - 1 - b);
    bitrev_[static_cast<std::size_t>(i)] = r;
  }
}

void Fft::forward(float* re, float* im) const {
  // TODO(§3): 位反转置换 + 蝶形。当前是空实现（骨架），不要当成能用。
  (void)re;
  (void)im;
}

void Fft::magnitudeSpectrum(const float* input, float* outBins) const {
  // TODO(§3): 拷贝 input → re，im 置零，forward，再取模长并按 2/N 归一化。
  (void)input;
  (void)outBins;
}

void hannWindow(std::size_t n, float* out) {
  if (n == 0) return;
  if (n == 1) {
    out[0] = 1.0f;
    return;
  }
  const double twoPiOverN = 2.0 * kPi / static_cast<double>(n);
  for (std::size_t i = 0; i < n; ++i) {
    out[i] = static_cast<float>(0.5 - 0.5 * std::cos(twoPiOverN * static_cast<double>(i)));
  }
}

std::vector<float> makeHann(std::size_t n) {
  std::vector<float> w(n);
  hannWindow(n, w.data());
  return w;
}

}  // namespace tmv