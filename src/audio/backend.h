#pragma once
//
// 音频输出后端（§2）：解码线程 → 无锁环形缓冲 → 音频回调。
//
// 编译期二选一（CMake 里 TMV_BACKEND_ALSA / TMV_BACKEND_PULSE），
// 运行时可被 --no-audio 关掉（§7：设备打不开时静音可视化照常）。
//
#include <cstddef>
#include <memory>
#include <string>

namespace tmv {

struct DeviceConfig {
  int channels{2};
  double sampleRate{48000.0};
  int periodFrames{512};   // 每次回调的帧数，越小延迟越低、underrun 风险越大
};

// 音频回调。**必须**满足：不加锁、不 malloc、不做文件 IO、不抛异常。
// user 是调用方自己的上下文（通常是 AudioEngine*）。
using AudioRenderCallback = void (*)(float* out, std::size_t frames, void* user) noexcept;

class AudioBackend {
 public:
  virtual ~AudioBackend() = default;

  virtual bool start(const DeviceConfig& cfg, AudioRenderCallback cb, void* user,
                     std::string* err) = 0;
  virtual void stop() noexcept = 0;

  // 估计的输出延迟（毫秒），--stats 的「音画延迟估计」要用
  [[nodiscard]] virtual double latencyMs() const noexcept = 0;

  [[nodiscard]] virtual bool running() const noexcept = 0;
};

// 按编译期后端创建；设备打不开时返回 nullptr 并写 err（调用方应回退到静音模式）
std::unique_ptr<AudioBackend> makeAudioBackend();

// "alsa" / "pulse" / "none"
[[nodiscard]] const char* audioBackendName() noexcept;

}  // namespace tmv