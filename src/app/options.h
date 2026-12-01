#pragma once
//
// 命令行接口（§2 §5 §6 §8）。
//
//   tmv [play] [文件或目录] [--no-audio] [--stats] [--color <档位>]
//   tmv probe <file> --fps 60
//   tmv render <file> --view <name> --at <秒> --size 160x50 --color truecolor
//   tmv synth [--stats]
//   tmv --help
//
#include <cstdio>
#include <string>

#include "render/color.h"

namespace tmv {

enum class Command { None, Play, Probe, Render, Synth, Help };

inline constexpr int kMinFps = 1;
inline constexpr int kMaxFps = 240;
inline constexpr int kMinSize = 8;
inline constexpr int kMaxSize = 400;

struct Options {
  Command cmd{Command::None};

  // 输入
  std::string path;        // 文件或目录
  bool recursive{true};    // 目录递归（§2）

  // probe
  int fps{60};

  // render（确定性回放，§5）
  std::string view{"scope"};
  double atSec{0.0};
  int cols{160};
  int rows{50};

  // 通用
  ColorDepth color{ColorDepth::TrueColor};
  bool noAudio{false};     // §7：设备打不开时静音可视化
  bool stats{false};       // §8
};

// 解析 argv。成功时 err 为空；失败时 err 是可打印的中文错误（调用方打 usage 并退出 2）。
Options parseArgs(int argc, char** argv, std::string* err);

void printUsage(std::FILE* out);

[[nodiscard]] const char* commandName(Command c) noexcept;

}  // namespace tmv