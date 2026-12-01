#!/usr/bin/env bash
# 构建环境自检：确认这台机器能把这个工程建起来。
#
#   ./scripts/check-env.sh
#
# 退出码 0 = 全部就绪；1 = 有阻塞项（会打印修法）。
# 只读，不安装任何东西。

set -u

fail=0
ok()   { printf '  \033[32mOK\033[0m    %s\n' "$1"; }
bad()  { printf '  \033[31mMISS\033[0m  %s\n' "$1"; fail=1; }
warn() { printf '  \033[33mWARN\033[0m  %s\n' "$1"; }

echo "== 编译器 =="
if command -v g++ >/dev/null 2>&1; then
  ver=$(g++ -dumpfullversion -dumpversion | cut -d. -f1)
  if [ "${ver:-0}" -ge 13 ]; then
    ok "g++ $(g++ -dumpversion)（C++20 完整）"
  elif [ "${ver:-0}" -ge 11 ]; then
    warn "g++ $(g++ -dumpversion)：C++20 可用，但 <format> 等库特性可能要 13+"
  else
    bad "g++ $(g++ -dumpversion) 太旧，需要 13+（sudo apt install g++-13）"
  fi
else
  bad "没有 g++（sudo apt install g++）"
fi

echo "== 构建系统 =="
if command -v cmake >/dev/null 2>&1; then
  cmv=$(cmake --version | head -1 | awk '{print $3}')
  major=$(echo "$cmv" | cut -d. -f1); minor=$(echo "$cmv" | cut -d. -f2)
  if [ "$major" -gt 3 ] || { [ "$major" -eq 3 ] && [ "$minor" -ge 20 ]; }; then
    ok "cmake $cmv"
  else
    bad "cmake $cmv 太低，需要 >= 3.20"
  fi
else
  bad "没有 cmake（sudo apt install cmake）"
fi
command -v ninja  >/dev/null 2>&1 && ok "ninja $(ninja --version)"  || warn "没有 ninja，会退回 Makefiles"
command -v make   >/dev/null 2>&1 && ok "make $(make --version | head -1 | awk '{print $3}')" || warn "没有 make"
command -v pkg-config >/dev/null 2>&1 && ok "pkg-config $(pkg-config --version)" || bad "没有 pkg-config（sudo apt install pkg-config）"

echo "== 音频后端（二选一，至少要有一个）=="
have_audio=0
if pkg-config --exists alsa 2>/dev/null; then
  ok "ALSA 开发包 $(pkg-config --modversion alsa)"; have_audio=1
else
  warn "没有 ALSA 开发包（sudo apt install libasound2-dev）"
fi
if pkg-config --exists libpulse 2>/dev/null; then
  ok "PulseAudio 开发包 $(pkg-config --modversion libpulse)"; have_audio=1
else
  warn "没有 PulseAudio 开发包（sudo apt install libpulse-dev）"
fi
[ "$have_audio" -eq 1 ] || bad "ALSA 和 PulseAudio 都没有：能编译，但没有声音（只能 --no-audio）"

echo "== 可选 =="
command -v python3 >/dev/null 2>&1 && ok "python3 $(python3 --version 2>&1 | awk '{print $2}')（跑 tools/make_test_wav.py 用）" || warn "没有 python3，测试素材需自己准备"
command -v clang-format >/dev/null 2>&1 && ok "clang-format" || warn "没有 clang-format（只在想统一格式时需要）"

echo
if [ "$fail" -eq 0 ]; then
  echo "结论：环境就绪 —— cmake --preset release && cmake --build --preset release"
else
  echo "结论：有阻塞项，先按上面的提示补齐"
fi
exit "$fail"