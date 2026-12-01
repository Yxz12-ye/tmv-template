#pragma once
//
// 终端：raw mode / alt screen / 尺寸 / 差分重绘（§4、§7）。
//
// 硬约束：
//   · 一帧一次 write()；160×50@60fps 平均每帧输出 ≤ 60KB
//   · 差分重绘，只写变化的格子；颜色状态机只在线色真变时输出转义
//   · 无论怎么退出（SIGINT/SIGTERM/Ctrl-Z/管道断开），终端必须还原：
//     raw mode 关闭、光标显示、退出 alt screen、光标归位
//
#include <termios.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/types.h"
#include "render/canvas.h"
#include "render/color.h"

namespace tmv {

class Terminal {
 public:
  Terminal() = default;
  ~Terminal();

  Terminal(const Terminal&) = delete;
  Terminal& operator=(const Terminal&) = delete;

  // 进入 raw mode + alt screen + 隐藏光标。失败时写 err 并返回 false（此时不该继续跑可视化）。
  bool init(ColorDepth depth, std::string* err);

  // 幂等：可以在信号处理器路径和正常退出路径都调。
  void shutdown() noexcept;

  [[nodiscard]] int cols() const noexcept { return cols_; }
  [[nodiscard]] int rows() const noexcept { return rows_; }

  // 处理 SIGWINCH：有变化时更新 cols_/rows_ 并返回 true（调用方 resize 画布）
  bool pollResize() noexcept;

  // 把画布编成 ANSI 并写出。要求：一帧一次 write()。
  void present(const Canvas& canvas);

  // 立即往 fd 写一段字节（信号安全路径之外用）
  void writeRaw(const char* data, std::size_t len) noexcept;

  [[nodiscard]] std::size_t lastFrameBytes() const noexcept { return lastFrameBytes_; }

 private:
  void querySize() noexcept;

  int fdIn_{-1};
  int fdOut_{-1};
  int cols_{160};
  int rows_{50};
  bool active_{false};
  struct termios saved_{};
  bool haveSaved_{false};

  // 差分重绘的状态
  std::vector<Rgb> prev_{};
  std::size_t lastFrameBytes_{0};
  std::uint8_t curFgSet_{0};
  Rgb curFg_{};
  Rgb curBg_{};
  ColorDepth depth_{ColorDepth::TrueColor};
  std::string out_{};  // 每帧复用的编码缓冲，避免每帧分配
};

}  // namespace tmv