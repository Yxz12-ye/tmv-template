#include "app/options.h"

#include <cstdlib>
#include <cstring>
#include <string_view>

#include "viz/viz.h"

namespace tmv {

namespace {

bool takeValue(int argc, char** argv, int* i, const char* name, std::string* out,
               std::string* err) {
  if (*i + 1 >= argc) {
    *err = std::string("选项 ") + name + " 需要一个值";
    return false;
  }
  ++(*i);
  *out = argv[*i];
  return true;
}

bool parseInt(std::string_view s, int lo, int hi, int* out) {
  if (s.empty()) return false;
  const std::string tmp(s);
  char* end = nullptr;
  const long v = std::strtol(tmp.c_str(), &end, 10);
  if (end == tmp.c_str() || *end != '\0') return false;
  if (v < lo || v > hi) return false;
  *out = static_cast<int>(v);
  return true;
}

bool parseSize(std::string_view s, int* cols, int* rows) {
  const auto x = s.find('x');
  if (x == std::string_view::npos) return false;
  return parseInt(s.substr(0, x), kMinSizeCols, kMaxSizeCols, cols) &&
         parseInt(s.substr(x + 1), kMinSizeRows, kMaxSizeRows, rows);
}

bool parseFrac(std::string_view s, double* out) {
  if (s.empty()) return false;
  const std::string tmp(s);
  char* end = nullptr;
  const double v = std::strtod(tmp.c_str(), &end);
  if (end == tmp.c_str() || *end != '\0' || v < 0.0) return false;
  *out = v;
  return true;
}

Command commandFromName(std::string_view name) {
  if (name == "play") return Command::Play;
  if (name == "probe") return Command::Probe;
  if (name == "render") return Command::Render;
  if (name == "capture") return Command::Capture;
  if (name == "synth") return Command::Synth;
  return Command::None;
}

bool validGlyphName(std::string_view s) {
  return s == "auto" || s == "half" || s == "quad" || s == "octant" || s == "braille";
}

}  // namespace

Options parseArgs(int argc, char** argv, std::string* err) {
  Options opt;
  bool cmdExplicit = false;

  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);

    if (arg == "-h" || arg == "--help") {
      opt.cmd = Command::Help;
      return opt;
    }
    if (arg == "--stats") {
      opt.stats = true;
      continue;
    }
    if (arg == "--no-audio") {
      opt.noAudio = true;
      continue;
    }
    if (arg == "--no-recursive") {
      opt.recursive = false;
      continue;
    }
    if (arg == "--no-post") {
      opt.noPost = true;
      continue;
    }

    std::string value;
    if (arg == "--fps") {
      if (!takeValue(argc, argv, &i, "--fps", &value, err)) return opt;
      if (!parseInt(value, kMinFps, kMaxFps, &opt.fps)) {
        *err = "--fps 需要 " + std::to_string(kMinFps) + ".." + std::to_string(kMaxFps) +
               " 之间的整数，实际是 '" + value + "'";
        return opt;
      }
      continue;
    }
    if (arg == "--view") {
      if (!takeValue(argc, argv, &i, "--view", &value, err)) return opt;
      if (findView(value.c_str()) < 0) {
        *err = "不认识的视图 '" + value + "'（可用：scope / waterfall / chroma / field）";
        return opt;
      }
      opt.view = value;
      continue;
    }
    if (arg == "--at") {
      if (!takeValue(argc, argv, &i, "--at", &value, err)) return opt;
      if (!parseFrac(value, &opt.atSec)) {
        *err = "--at 需要一个非负秒数，实际是 '" + value + "'";
        return opt;
      }
      continue;
    }
    if (arg == "--size") {
      if (!takeValue(argc, argv, &i, "--size", &value, err)) return opt;
      if (!parseSize(value, &opt.cols, &opt.rows)) {
        *err = "--size 需要形如 240x64（列 " + std::to_string(kMinSizeCols) + ".." +
               std::to_string(kMaxSizeCols) + "，行 " + std::to_string(kMinSizeRows) + ".." +
               std::to_string(kMaxSizeRows) + "），实际是 '" + value + "'";
        return opt;
      }
      continue;
    }
    if (arg == "--out") {
      if (!takeValue(argc, argv, &i, "--out", &value, err)) return opt;
      opt.out = value;
      continue;
    }
    if (arg == "--glyph") {
      if (!takeValue(argc, argv, &i, "--glyph", &value, err)) return opt;
      if (!validGlyphName(value)) {
        *err = "不认识的 --glyph '" + value +
               "'（可用：auto / half / quad / octant / braille）";
        return opt;
      }
      opt.glyph = parseGlyphSet(value.c_str());
      continue;
    }
    if (arg == "--palette") {
      if (!takeValue(argc, argv, &i, "--palette", &value, err)) return opt;
      opt.palette = paletteByName(value.c_str());
      if (opt.palette == nullptr) {
        *err = "不认识的调色板 '" + value + "'（可用：ember / cyanotype / orchid / bone）";
        return opt;
      }
      continue;
    }
    if (arg == "--color") {
      if (!takeValue(argc, argv, &i, "--color", &value, err)) return opt;
      if (value != "truecolor" && value != "256" && value != "16" && value != "ascii" &&
          value != "auto") {
        *err = "不认识的 --color '" + value +
               "'（可用：truecolor / 256 / 16 / ascii / auto）";
        return opt;
      }
      opt.color = parseColorDepth(value.c_str());
      continue;
    }
    if (!arg.empty() && arg[0] == '-') {
      *err = "不认识的选项 '" + std::string(arg) + "'";
      return opt;
    }

    // 位置参数：第一个可能是子命令，其余是路径
    if (!cmdExplicit) {
      const Command c = commandFromName(arg);
      if (c != Command::None) {
        opt.cmd = c;
        cmdExplicit = true;
        continue;
      }
      cmdExplicit = true;  // 第一个位置参数已经当成路径用了
      opt.cmd = Command::Play;
    }
    if (!opt.path.empty()) {
      *err = "多余的参数 '" + std::string(arg) + "'";
      return opt;
    }
    opt.path = arg;
  }

  if (opt.cmd == Command::None) {
    opt.cmd = Command::Play;
  }

  // 每个子命令各自的前置条件
  switch (opt.cmd) {
    case Command::Probe:
    case Command::Render:
      if (opt.path.empty()) {
        *err = std::string("tmv ") + commandName(opt.cmd) + " 需要指定一个音频文件";
      }
      break;
    case Command::Capture:
      if (opt.path.empty()) *err = "tmv capture 需要指定一个音频文件";
      else if (opt.out.empty()) *err = "tmv capture 需要 --out <文件.bmp>";
      break;
    case Command::Play:
      if (opt.path.empty()) {
        *err = "请给出音频文件或目录（或者用 --help 看用法）";
      }
      break;
    case Command::Synth:
    case Command::Help:
    case Command::None:
      break;
  }
  return opt;
}

const char* commandName(Command c) noexcept {
  switch (c) {
    case Command::Play:    return "play";
    case Command::Probe:   return "probe";
    case Command::Render:  return "render";
    case Command::Capture: return "capture";
    case Command::Synth:   return "synth";
    case Command::Help:    return "help";
    case Command::None:    return "(none)";
  }
  return "?";
}

void printUsage(std::FILE* out) {
  std::fprintf(out,
      "tmv — 在 Windows Terminal 里放歌，同时把声音画成一段影像\n"
      "\n"
      "用法:\n"
      "  tmv [play] <文件或目录> [选项]     播放 + 实时可视化\n"
      "  tmv probe  <文件> [--fps N]        把每帧特征导成 CSV（stdout）\n"
      "  tmv render <文件> [选项]            从开头虚拟播放到 --at，输出那一帧 ANSI\n"
      "  tmv capture <文件> --out <file.bmp> 把那一帧写成 BMP（垂直 2×）\n"
      "  tmv synth  [选项]                  程序内合成一段测试音频（不落盘）\n"
      "\n"
      "选项:\n"
      "  --no-audio          不开音频设备，只做静音可视化\n"
      "  --stats             退出时打印帧时间/CPU/underrun/字形分布等统计\n"
      "  --color <档位>      truecolor | 256 | 16 | ascii | auto（默认 truecolor）\n"
      "  --no-recursive      目录输入时不递归\n"
      "\n"
      "probe:\n"
      "  --fps N             分析帧率（1..240，默认 60）\n"
      "\n"
      "render / capture（确定性回放）:\n"
      "  --view <名字>       scope | waterfall | chroma | field（默认 scope）\n"
      "  --at <秒>           输出该时刻的那一帧\n"
      "  --size <宽x高>      例如 240x64（基准）/ 320x90（天花板），默认 240x64\n"
      "  --glyph <档>        auto | half | quad | octant | braille（默认 auto）\n"
      "  --palette <名字>    ember | cyanotype | orchid | bone（默认按视图）\n"
      "  --no-post           关掉后处理（用来看清楚它到底做了多少事）\n"
      "  --out <文件.bmp>    capture 的输出路径\n"
      "\n"
      "键位:\n"
      "  空格 暂停   <-/-> 前后 5 秒（按住连续）   ↑/↓ 音量\n"
      "  n/p 切歌    Tab 换视图                    h 帮助   q 退出\n"
      "\n"
      "示例:\n"
      "  tmv %%USERPROFILE%%\\Music\n"
      "  tmv probe test.wav --fps 60 > frames.csv\n"
      "  tmv render test.wav --view waterfall --at 12.5 --size 240x64 > frame.ansi\n"
      "  tmv capture test.wav --view chroma --at 8 --out shot.bmp\n");
}

}  // namespace tmv