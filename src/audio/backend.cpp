#include "audio/backend.h"

#include <windows.h>

#include <audioclient.h>
#include <avrt.h>
#include <mmdeviceapi.h>

namespace tmv {

namespace {

// IAudioClient 一次 Read/Release 都不能漏：COM 引用计数在这里集中处理
template <typename T>
void releaseCom(T*& p) noexcept {
  if (p != nullptr) {
    p->Release();
    p = nullptr;
  }
}

class WasapiBackend final : public AudioBackend {
 public:
  ~WasapiBackend() override { stop(); }

  bool start(const DeviceConfig& cfg, AudioRenderCallback cb, void* user,
             std::string* err) override {
    // TODO(§4): 按下面的顺序接起来（骨架里一行都还没做，先如实返回失败）：
    //
    //   1. CoInitializeEx(nullptr, COINIT_MULTITHREADED)
    //   2. CoCreateInstance(__uuidof(MMDeviceEnumerator), ...) → GetDefaultAudioEndpoint(eRender, eConsole)
    //   3. IAudioClient::Initialize(
    //        AUDCLNT_SHAREMODE_SHARED,
    //        AUDCLNT_STREAMFLAGS_EVENTCALLBACK,     // 事件驱动
    //        periodFrames, 0,                      // hnsBufferDuration / hnsPeriodicity
    //        &mixFormat, nullptr)                  // 共享模式必须吃设备的 mix format
    //   4. SetEventHandle(hEvent)；IAudioClient::GetService(IID_IAudioRenderClient)
    //   5. 开一个线程：AvSetMmThreadCharacteristicsW(L"Pro Audio", ...) →
    //      WaitForSingleObject(hEvent) → GetBuffer → 调 cb() → ReleaseBuffer
    //   6. GetCurrentPadding 判饥饿；回调拿不到数据时补静音并 ++underruns_
    //
    //   注意：设备通常是 48k float32 stereo；44.1k/96k、单声道在这里不做转换，
    //         转换链在 audio/ 里的重采样器上（windowed-sinc，多相）。
    (void)cfg;
    (void)cb;
    (void)user;
    if (err != nullptr) *err = "WASAPI 后端尚未实现（模板骨架，见 TODO(§4)）";
    return false;
  }

  void stop() noexcept override {
    running_ = false;
    if (thread_ != nullptr) {
      // 正式实现要在这里给事件置位并 WaitForSingleObject(thread_) 收线程
      CloseHandle(thread_);
      thread_ = nullptr;
    }
    releaseCom(render_);
    releaseCom(client_);
    releaseCom(device_);
    releaseCom(enumerator_);
    if (event_ != nullptr) {
      CloseHandle(event_);
      event_ = nullptr;
    }
    if (comInitialized_) {
      CoUninitialize();
      comInitialized_ = false;
    }
    latencyMs_ = 0.0;
  }

  [[nodiscard]] double latencyMs() const noexcept override { return latencyMs_; }
  [[nodiscard]] bool running() const noexcept override { return running_; }
  [[nodiscard]] std::uint64_t underruns() const noexcept override { return underruns_; }

 private:
  IMMDeviceEnumerator* enumerator_{nullptr};
  IMMDevice* device_{nullptr};
  IAudioClient* client_{nullptr};
  IAudioRenderClient* render_{nullptr};
  HANDLE event_{nullptr};
  HANDLE thread_{nullptr};
  bool comInitialized_{false};
  bool running_{false};
  std::uint64_t underruns_{0};
  double latencyMs_{0.0};
};

}  // namespace

std::unique_ptr<AudioBackend> makeAudioBackend() {
  return std::make_unique<WasapiBackend>();
}

const char* audioBackendName() noexcept { return "wasapi"; }

}  // namespace tmv