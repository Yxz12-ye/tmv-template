// tmv — 终端音乐影像播放器
//
// 入口只做三件事：解析参数、处理 --help、把活交给 app::run()。
// 所有状态都在各层自己的对象里，这里不持有任何东西。
//
// 用 wmain：Windows 的 main(char**) 拿到的是 ANSI 代码页的路径，
// 中文/emoji 目录会直接烂掉。这里统一转成 UTF-8 再往下传。
#include <windows.h>

#include <cstdio>
#include <string>
#include <vector>

#include "app/options.h"
#include "app/run.h"

namespace {

std::string toUtf8(const wchar_t* w) {
  if (w == nullptr) return {};
  const int need = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
  if (need <= 1) return {};
  std::string out(static_cast<std::size_t>(need) - 1u, '\0');
  WideCharToMultiByte(CP_UTF8, 0, w, -1, out.data(), need, nullptr, nullptr);
  return out;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
  using namespace tmv;

  // 控制台按 UTF-8 输出：--help / 错误信息里的中文才不会变乱码
  SetConsoleOutputCP(CP_UTF8);

  std::vector<std::string> storage;
  storage.reserve(static_cast<std::size_t>(argc));
  for (int i = 0; i < argc; ++i) storage.push_back(toUtf8(argv[i]));

  std::vector<char*> args;
  args.reserve(storage.size());
  for (std::string& s : storage) args.push_back(s.data());

  std::string err;
  const Options opt = parseArgs(argc, args.data(), &err);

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
    case Command::Capture:
    case Command::Synth:
      return run(opt);
  }
  return 1;
}