#include "audio/audio_source.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace tmv {

namespace {

namespace fs = std::filesystem;

// 路径统一用 UTF-8 的 std::string 传递（argv 已在 main.cpp 里从 UTF-16 转过来），
// 与 Windows 的文件系统之间用 char8_t 视图转换，不经过 ANSI 代码页。
[[nodiscard]] fs::path fromUtf8(const std::string& s) {
  const auto* p = reinterpret_cast<const char8_t*>(s.data());
  return fs::path(std::u8string(p, s.size()));
}

[[nodiscard]] std::string toUtf8(const fs::path& p) {
  const std::u8string u8 = p.u8string();
  return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

std::string lowerExt(const std::string& path) {
  const auto dot = path.find_last_of('.');
  if (dot == std::string::npos) return {};
  std::string ext = path.substr(dot + 1);
  for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return ext;
}

}  // namespace

bool isSupportedExtension(const std::string& path) noexcept {
  const std::string ext = lowerExt(path);
  return ext == "wav" || ext == "flac" || ext == "mp3" || ext == "ogg";
}

std::vector<std::string> collectAudioFiles(const std::string& path, bool recursive,
                                           std::string* err) {
  std::vector<std::string> out;

  std::error_code ec;
  const fs::path p = fromUtf8(path);
  if (!fs::exists(p, ec)) {
    if (err != nullptr) *err = "路径不存在: " + path;
    return out;
  }

  if (fs::is_regular_file(p, ec)) {
    if (!isSupportedExtension(path)) {
      if (err != nullptr) *err = "不支持的音频格式: " + path;
      return out;
    }
    out.push_back(toUtf8(p));
    return out;
  }

  if (!fs::is_directory(p, ec)) {
    if (err != nullptr) *err = "既不是文件也不是目录: " + path;
    return out;
  }

  const auto opts = fs::directory_options::skip_permission_denied;
  if (recursive) {
    for (auto it = fs::recursive_directory_iterator(p, opts, ec);
         it != fs::recursive_directory_iterator(); it.increment(ec)) {
      if (ec) {
        ec.clear();
        continue;  // 坏目录/坏符号链接跳过，不中断整个扫描
      }
      if (!it->is_regular_file(ec)) continue;
      const std::string s = toUtf8(it->path());
      if (isSupportedExtension(s)) out.push_back(s);
    }
  } else {
    for (auto it = fs::directory_iterator(p, opts, ec); it != fs::directory_iterator();
         it.increment(ec)) {
      if (ec) {
        ec.clear();
        continue;
      }
      if (!it->is_regular_file(ec)) continue;
      const std::string s = toUtf8(it->path());
      if (isSupportedExtension(s)) out.push_back(s);
    }
  }

  // 排序：目录遍历顺序在不同文件系统上不一样，确定性回放（SPEC §8）要求这里固定
  std::sort(out.begin(), out.end());
  return out;
}

std::unique_ptr<AudioSource> openAudioFile(const std::string& path, std::string* err) {
  // TODO(§4): 按扩展名分派到 dr_wav / dr_flac / dr_mp3 / stb_vorbis，
  //           统一输出 float32 交错 PCM（单声道复制成双声道、>2 声道只保留前两路）。
  //           要求：read() 不做 malloc；seekFrame() 精确到采样；
  //           打不开/损坏的文件返回 nullptr 并写 err（不崩，SPEC §10）。
  (void)path;
  if (err != nullptr) *err = "音频解码尚未实现（模板骨架，见 TODO(§4)）";
  return nullptr;
}

}  // namespace tmv