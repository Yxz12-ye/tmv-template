#pragma once
//
// HUD（§4 布局）：主画布 + HUD。
// 内容：带波形缩略的进度条、BPM、调性、当前和弦、L/R 电平、时间、文件名。
// 随终端尺寸自适应；SIGWINCH 之后必须不闪不崩（重排不要清空整屏）。
//
#include <string>

#include "feature/frame.h"
#include "render/canvas.h"

namespace tmv {

struct PlaybackInfo {
  std::string title;
  double positionSec{0.0};
  double durationSec{0.0};
  bool paused{false};
  float volume{1.0f};
  const char* viewName{"scope"};
};

// 在 canvas 的底部若干行画 HUD；返回 HUD 占用的像素高度（供主画布收缩）
int drawHud(Canvas& canvas, const Frame& frame, const PlaybackInfo& info);

// 帮助浮层（按 h 触发）
void drawHelp(Canvas& canvas);

}  // namespace tmv