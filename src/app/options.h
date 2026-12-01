#pragma once
//
// 命令行接口（SPEC §8 §4 §9 §11）。
//
//   tmv [play] [文件或目录] [--no-audio] [--stats] [--color <档位>]
//   tmv probe   <file> --fps 60
//   tmv render  <file> --view <name> --at <秒> --size 240x64 [--glyph auto] [--palette <名>] [--no-post]
//   tmv capture <file> --view <name> --at <秒> --out shot.bmp
//   tmv synth   [--stats]
//   tmv --help
//
#include <cstdio>
#include <string>

#include "core/types.h"
#include "render/color.h"
#include "render/glyph.h"
#include "render/palette.h"

namespace tmv {

enum class Command { None, Play, Probe, Render, Capture, Synth, Help };

inline constexpr int kMinFps = 1;
inline constexpr int kMaxFps = 240;

// 显式 --size 的允许范围。实时播放的画幅还要再 clamp 到窗口大小
// 与 320×90（SPEC §3.1）；这里的下限比 80×24 更宽松，是为了让 render/capture
// 能在小画幅下做构图调试。
inline constexpr int kMinSizeCols = 40;
inline constexpr int kMinSizeRows = 20;
inline constexpr int kMaxSizeCols = kMaxCols;
inline constexpr int kMaxSizeRows = kMaxRows;

struct Options {
  Command cmd{Command::None};

  // 输入
  std::string path;      // 文件或目录（UTF-8）
  bool recursive{true};  // 目录递归（SPEC §4）

  // probe
  int fps{60};

  // render / capture（确定性回放，SPEC §8）
  std::string view{"scope"};
  double atSec{0.0};
  int cols{240};  // 基准画幅（SPEC §3.4 的性能按这个计）
  int rows{64};
  std::string out;  // capture 的 BMP 输出路径

  // 渲染档位（SPEC §8 新增参数）
  GlyphSet glyph{GlyphSet::Auto};
  const Palette* palette{nullptr};  // nullptr = 用视图默认调色板
  bool noPost{false};               // 关后处理，用于对比验收

  // 通用
  ColorDepth color{ColorDepth::TrueColor};
  bool noAudio{false};  // SPEC §10：设备打不开时静音可视化
  bool stats{false};    // SPEC §11
};

// 解析 argv。成功时 err 为空；失败时 err 是可打印的中文错误（调用方打 usage 并退出 2）。
Options parseArgs(int argc, char** argv, std::string* err);

void printUsage(std::FILE* out);

[[nodiscard]] const char* commandName(Command c) noexcept;

}  // namespace tmv