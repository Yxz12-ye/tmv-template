#include "app/run.h"

#include <cstdio>

namespace tmv {

int run(const Options& opt) {
  // TODO: 四个子命令的装配都在这里接起来
  //
  //   Play  : collectAudioFiles → AudioSource → SpscRing → AudioBackend
  //           → Analyzer → VizState + Canvas → Terminal
  //           主循环按帧推进（不以墙钟推进状态，§4）
  //   Probe : 解码 → Analyzer → 每帧一行 CSV 到 stdout（§3）
  //   Render: 忽略时钟，从文件开头按 opt.fps 虚拟播放到 opt.atSec，
  //           渲染那一帧并输出 ANSI（§5，必须逐字节可复现）
  //   Synth : 程序内合成 120BPM 鼓点 + C–Am–F–G + 20Hz→16kHz 扫频（§6）
  //
  // 退出路径（§7）：SIGINT/SIGTERM/SIGWINCH/SIGTSTP/EPIPE 都必须保证
  //   Terminal::shutdown() 被调用一次。
  std::fprintf(stderr, "tmv: %s 还没实现（这是模板骨架，见 AGENTS.md 的任务清单）\n",
               commandName(opt.cmd));
  return 2;
}

}  // namespace tmv