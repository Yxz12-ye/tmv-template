#pragma once
//
// 解码层（§4）：文件 / 目录（递归）→ 交错 float PCM。
//
// 路径一律是 UTF-8（main.cpp 从 wmain 的 UTF-16 转过来了），
// 与文件系统之间用 char8_t 视图转换，不经过 ANSI 代码页。
//
// 支持的格式由 third_party 里的单头文件库提供实现：
//   .wav  → dr_wav      .flac → dr_flac
//   .mp3  → dr_mp3      .ogg  → stb_vorbis
// 这几个库的头文件由 src/vendor/decoders_impl.c 里的宏展开实现代码。
//
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace tmv {

struct AudioFormat {
  int channels{2};
  double sampleRate{48000.0};
  std::uint64_t totalFrames{0};   // 0 = 未知（例如某些流式 mp3）
};

class AudioSource {
 public:
  virtual ~AudioSource() = default;

  [[nodiscard]] virtual const AudioFormat& format() const noexcept = 0;

  // 读「帧」（一帧 = channels 个采样），交错写入 out。
  // 返回实际读到的帧数；0 表示结束（不是错误）。
  virtual std::size_t read(float* interleaved, std::size_t frames) = 0;

  // 精确定位到采样帧（§4「seek 精确到采样」）。返回 false 表示不支持或越界。
  virtual bool seekFrame(std::uint64_t frame) = 0;

  [[nodiscard]] virtual const std::string& path() const noexcept = 0;
};

// 把任意支持的容器解码成 float32 交错流。失败返回 nullptr 并写 err（损坏文件不崩，§10）。
std::unique_ptr<AudioSource> openAudioFile(const std::string& path, std::string* err);

// 输入是文件 → 返回自身；是目录 → 递归收集支持的音频文件（按路径排序，保证确定性）
std::vector<std::string> collectAudioFiles(const std::string& path, bool recursive,
                                           std::string* err);

// 扩展名是否属于支持格式（小写比较，"wav"/"flac"/"mp3"/"ogg"）
[[nodiscard]] bool isSupportedExtension(const std::string& path) noexcept;

}  // namespace tmv