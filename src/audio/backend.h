#pragma once
//
// 音频输出后端（SPEC §4）：WASAPI 共享模式 + 事件驱动，缓冲 10–20ms。
//
// 数据流：解码线程 → 无锁 SPSC 环形缓冲 → 音频线程（WASAPI 事件回调）。
// 运行时可被 --no-audio 关掉（SPEC §10：设备打不开时静音可视化照常）。
//
// 不许用 WASAPI 的自动转换开关（AUTOCONVERTPCM / SRC_DEFAULT_QUALITY）：
// 采样率与声道转换自己写（SPEC §2）。
//
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace tmv {

struct DeviceConfig {
  int channels{2};
  double sampleRate{48000.0};
  int periodFrames{480};  // 每次回调的帧数：480@48k = 10ms（SPEC §4 的 10–20ms）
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

  // 估计的输出延迟（毫秒），--stats 的「音画偏移估计」要用
  [[nodiscard]] virtual double latencyMs() const noexcept = 0;
  [[nodiscard]] virtual bool running() const noexcept = 0;

  // underrun 次数（--stats 硬指标：必须为 0）
  [[nodiscard]] virtual std::uint64_t underruns() const noexcept = 0;
};

// 创建设备后端。设备打不开时 start() 返回 false 并写 err，
// 调用方应回退到静音模式（不是崩溃）。
std::unique_ptr<AudioBackend> makeAudioBackend();

// "wasapi" / "none"
[[nodiscard]] const char* audioBackendName() noexcept;

}  // namespace tmv