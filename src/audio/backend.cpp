#include "audio/backend.h"

#include "audio/ring_buffer.h"

#if defined(TMV_BACKEND_ALSA)
#include <alsa/asoundlib.h>
#elif defined(TMV_BACKEND_PULSE)
#include <pulse/pulseaudio.h>
#endif

namespace tmv {

namespace {

#if defined(TMV_BACKEND_ALSA)

class AlsaBackend final : public AudioBackend {
 public:
  ~AlsaBackend() override { stop(); }

  bool start(const DeviceConfig& cfg, AudioRenderCallback cb, void* user,
             std::string* err) override {
    // TODO(§2): snd_pcm_open("default", SND_PCM_STREAM_PLAYBACK, 非阻塞模式)
    //           → snd_pcm_hw_params 设 SND_PCM_FORMAT_FLOAT_LE / channels / rate
    //           → 建立回调线程（snd_pcm_wait + snd_pcm_writei）
    //           回调里统计 underrun（-EPIPE → snd_pcm_prepare）
    (void)cfg;
    (void)cb;
    (void)user;
    if (err != nullptr) *err = "ALSA 后端尚未实现（模板骨架）";
    return false;
  }

  void stop() noexcept override {}
  [[nodiscard]] double latencyMs() const noexcept override { return 0.0; }
  [[nodiscard]] bool running() const noexcept override { return false; }
};

#elif defined(TMV_BACKEND_PULSE)

class PulseBackend final : public AudioBackend {
 public:
  ~PulseBackend() override { stop(); }

  bool start(const DeviceConfig& cfg, AudioRenderCallback cb, void* user,
             std::string* err) override {
    // TODO(§2): pa_simple_new 或异步 pa_context/pa_stream（后者延迟更低）
    //           → pa_stream_write 由写线程驱动，或 pa_stream_set_write_callback
    (void)cfg;
    (void)cb;
    (void)user;
    if (err != nullptr) *err = "PulseAudio 后端尚未实现（模板骨架）";
    return false;
  }

  void stop() noexcept override {}
  [[nodiscard]] double latencyMs() const noexcept override { return 0.0; }
  [[nodiscard]] bool running() const noexcept override { return false; }
};

#endif

}  // namespace

std::unique_ptr<AudioBackend> makeAudioBackend() {
#if defined(TMV_BACKEND_ALSA)
  return std::make_unique<AlsaBackend>();
#elif defined(TMV_BACKEND_PULSE)
  return std::make_unique<PulseBackend>();
#else
  return nullptr;
#endif
}

const char* audioBackendName() noexcept {
#if defined(TMV_BACKEND_ALSA)
  return "alsa";
#elif defined(TMV_BACKEND_PULSE)
  return "pulse";
#else
  return "none";
#endif
}

}  // namespace tmv