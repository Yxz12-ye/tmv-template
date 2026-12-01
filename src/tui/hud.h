#pragma once
//
// HUD（SPEC §3.3-4 / §0-D）：不超过 3 行文字，等宽排布，时间码右对齐。
//
// 这一层只往**字符格**里写字（GlyphFrame），不碰浮点画布 ——
// HUD 是「排版」，不是「图像」，所以它必须走同一条字符格路径，
// 但颜色也来自同一套 LUT，否则会跳出色系。
//
#include <cstdint>

#include "core/types.h"
#include "feature/frame.h"
#include "render/glyph.h"
#include "render/palette.h"

namespace tmv {

// 播放信息用固定缓冲（实时路径零分配，SPEC §3.4）
struct PlaybackInfo {
  char title[96]{};
  double positionSec{0.0};
  double durationSec{0.0};
  bool paused{false};
  float volume{1.0f};
  const char* viewName{"scope"};
};

// 内嵌画框之后剩给图像的矩形（字符格坐标）
struct ContentBox {
  int x{0};
  int y{0};
  int w{0};
  int h{0};
};

// 画外框 + 留边，返回内部可绘制区域（SPEC §3.3-4：至少 1 格留边 + 内嵌分隔框）
[[nodiscard]] ContentBox drawFrame(GlyphFrame& glyphs, const Palette& palette);

// 在字符格底部画 ≤3 行 HUD，返回占用的行数（0 = 空间不够，整块不画）
int drawHud(GlyphFrame& glyphs, const Frame& f, const PlaybackInfo& info);

// 帮助浮层（按 h 触发）。会盖住画面，退出浮层时由调用方重建字符格。
void drawHelp(GlyphFrame& glyphs);

}  // namespace tmv