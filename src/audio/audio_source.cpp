#include "audio/audio_source.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace tmv {

namespace {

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
  namespace fs = std::filesystem;
  std::vector<std::string> out;

  std::error_code ec;
  const fs::path p(path);
  if (!fs::exists(p, ec)) {
    if (err != nullptr) *err = "路径不存在: " + path;
    return out;
  }

  if (fs::is_regular_file(p, ec)) {
    if (!isSupportedExtension(path)) {
      if (err != nullptr) *err = "不支持的音频格式: " + path;
      return out;
    }
    out.push_back(p.string());
    return out;
  }

  if (!fs::is_directory(p, ec)) {
    if (err != nullptr) *err = "既不是文件也不是目录: " + path;
    return out;
  }

  if (recursive) {
    for (auto it = fs::recursive_directory_iterator(
             p, fs::directory_options::skip_permission_denied, ec);
         it != fs::recursive_directory_iterator(); it.increment(ec)) {
      if (ec) {
        ec.clear();
        continue;  // 坏目录跳过，不中断整个扫描
      }
      if (!it->is_regular_file(ec)) continue;
      const std::string s = it->path().string();
      if (isSupportedExtension(s)) out.push_back(s);
    }
  } else {
    for (auto it = fs::directory_iterator(
             p, fs::directory_options::skip_permission_denied, ec);
         it != fs::directory_iterator(); it.increment(ec)) {
      if (ec) {
        ec.clear();
        continue;
      }
      if (!it->is_regular_file(ec)) continue;
      const std::string s = it->path().string();
      if (isSupportedExtension(s)) out.push_back(s);
    }
  }

  // 排序：目录遍历顺序在不同文件系统上不一样，确定性回放（§5）要求这里固定
  std::sort(out.begin(), out.end());
  return out;
}

std::unique_ptr<AudioSource> openAudioFile(const std::string& path, std::string* err) {
  // TODO(§2): 按扩展名分派到 dr_wav / dr_flac / dr_mp3 / stb_vorbis，
  //           统一输出 float32 交错 PCM（单声道复制成双声道、>2 声道只保留前两路）。
  //           要求：read() 不做 malloc；seekFrame() 精确到采样。
  (void)path;
  if (err != nullptr) *err = "音频解码尚未实现（模板骨架）";
  return nullptr;
}

}  // namespace tmv