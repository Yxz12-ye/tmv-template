#include "app/run.h"

#include <cstdio>

namespace tmv {

int run(const Options& opt) {
  // TODO: 四个子命令的装配都在这里接起来。
  //
  //   渲染流水线（SPEC §0，顺序不许改）：
  //     Frame → Canvas(浮点子格) → Post(浮点域) → Palette 量化+抖动
  //           → Glyph 覆盖率选字母表项 + 双色抽取 → 差分 + 颜色状态机
  //           → 一次 WriteConsoleW
  //
  //   Play  : collectAudioFiles → AudioSource → SpscRing → WasapiBackend
  //           → Analyzer → VizState + Canvas + PostStage → GlyphFrame → Terminal
  //           主循环按帧推进（不以墙钟推进状态，SPEC §6）；
  //           帧时钟用 QPC 并以音频播放位置做漂移校正（SPEC §4：60 分钟偏移 ≤ 1 帧）
  //   Probe : 解码 → Analyzer → 每帧一行 CSV 到 stdout（SPEC §5）
  //   Render: 忽略时钟，从文件开头按 opt.fps 虚拟播放到 opt.atSec，
  //           渲染那一帧并输出 ANSI（SPEC §8，必须逐字节可复现）
  //   Capture: 与 Render 完全同一条量化路径（Canvas → Post → Palette → Glyph），
  //           只是最后把字形 mask 按像素写成 BMP（垂直 2×），不许另写一套「好看的导出」
  //   Synth : 程序内合成 120BPM 鼓点 + C–Am–F–G + 20Hz→16kHz 扫频（SPEC §9）
  //
  //   退出路径（SPEC §10）：Ctrl-C / 关窗口 / 改窗口大小 / stdout 被重定向，
  //   都必须保证 Terminal::shutdown() 与 KeySource::shutdown() 被调用一次。
  //   SetConsoleCtrlHandler 里只做「置标志位」，真正的还原放在主循环退出后做。
  std::fprintf(stderr, "tmv: %s 还没实现（这是模板骨架，见 AGENTS.md 的任务清单）\n",
               commandName(opt.cmd));
  return 2;
}

}  // namespace tmv