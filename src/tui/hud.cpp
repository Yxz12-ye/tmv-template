#include "tui/hud.h"

namespace tmv {

int drawHud(Canvas& /*canvas*/, const Frame& /*frame*/, const PlaybackInfo& /*info*/) {
  // TODO(§4): 进度条（含波形缩略）、BPM/调性/和弦、L/R 电平条、时间、文件名。
  //           永远返回 2 行 × 2 子像素 = 4 像素高，或按终端高度自适应。
  return 0;
}

void drawHelp(Canvas& /*canvas*/) {
  // TODO(§2): 键位说明浮层
}

}  // namespace tmv