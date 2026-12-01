#pragma once
//
// Win32 控制台后端（SPEC §1 §3.4 §10）。
//
// 硬约束：
//   · 控制台子系统程序：只用控制台 API + VT 转义，不创建窗口、不碰 GDI/D2D/D3D
//   · 一帧一次 WriteConsoleW；差分重绘只写变化的格；颜色状态机只在颜色真变时发 SGR
//   · 画幅跟随窗口并 clamp 到 320×90（SPEC §3.1）
//   · 无论怎么退出（Ctrl-C / 关窗口 / 改大小 / stdout 被重定向），控制台必须还原：
//     原 console mode、光标可见、退出备用屏幕、光标归位
//
#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/types.h"
#include "render/color.h"
#include "render/glyph.h"

namespace tmv {

class Terminal {
 public:
  Terminal() = default;
  ~Terminal();

  Terminal(const Terminal&) = delete;
  Terminal& operator=(const Terminal&) = delete;

  // 进入备用屏幕 + 隐藏光标 + 打开 VT 处理。
  // stdout 被重定向（不是控制台）时不报错，退化成纯文本输出（SPEC §10）。
  bool init(ColorDepth depth, std::string* err);

  // 幂等：正常退出路径与 Ctrl-C 处理里都可以调。
  void shutdown() noexcept;

  [[nodiscard]] int cols() const noexcept { return cols_; }
  [[nodiscard]] int rows() const noexcept { return rows_; }

  // 窗口尺寸变了就更新 cols_/rows_ 并返回 true（调用方据此重建画布）。
  bool pollResize() noexcept;

  // 把字符格编成 ANSI 并写出。要求：差分 + 颜色状态机 + 一帧一次写。
  void present(const GlyphFrame& frame);

  void writeRawUtf8(const char* utf8, std::size_t len) noexcept;

  [[nodiscard]] std::size_t lastFrameBytes() const noexcept { return lastFrameBytes_; }
  [[nodiscard]] bool attached() const noexcept { return console_; }

 private:
  void querySize() noexcept;
  void flushWide() noexcept;

  struct OutCell {
    char32_t glyph{U' '};
    Rgb fg{};
    Rgb bg{};
  };

  HANDLE hOut_{INVALID_HANDLE_VALUE};
  HANDLE hIn_{INVALID_HANDLE_VALUE};
  DWORD savedOutMode_{0};
  DWORD savedInMode_{0};
  bool saved_{false};
  bool console_{false};
  bool active_{false};

  int cols_{240};
  int rows_{64};
  ColorDepth depth_{ColorDepth::TrueColor};

  std::vector<OutCell> prev_;
  std::wstring out_;
  std::string utf8_;
  std::size_t lastFrameBytes_{0};
};

}  // namespace tmv