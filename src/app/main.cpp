// tmv — 终端音乐可视化器
//
// 入口只做三件事：解析参数、处理 --help、把活交给 app::run()。
// 所有状态都在各层自己的对象里，这里不持有任何东西。
#include <cstdio>
#include <string>

#include "app/options.h"
#include "app/run.h"

int main(int argc, char** argv) {
  using namespace tmv;

  std::string err;
  const Options opt = parseArgs(argc, argv, &err);

  if (!err.empty()) {
    std::fprintf(stderr, "tmv: %s\n\n", err.c_str());
    printUsage(stderr);
    return 2;
  }

  switch (opt.cmd) {
    case Command::Help:
      printUsage(stdout);
      return 0;
    case Command::None:
      printUsage(stdout);
      return 1;
    case Command::Play:
    case Command::Probe:
    case Command::Render:
    case Command::Synth:
      return run(opt);
  }
  return 1;
}