#include "tui/hud.h"

#include <cstdio>
#include <cstring>

namespace tmv {

namespace {

// 从 LUT 里按比例取一档（不越界）
[[nodiscard]] Rgb lutAt(const Palette& palette, float t) noexcept {
  const int n = palette.count > 0 ? palette.count : 1;
  if (palette.lut == nullptr) return rgb(255, 255, 255);
  int i = static_cast<int>(clamp01(t) * static_cast<float>(n - 1) + 0.5f);
  if (i < 0) i = 0;
  if (i > n - 1) i = n - 1;
  return palette.lut[i];
}

[[nodiscard]] int textWidth(const char* s) noexcept {
  return s == nullptr ? 0 : static_cast<int>(std::strlen(s));
}

void clearRow(GlyphFrame& glyphs, int y, Rgb fg, Rgb bg) noexcept {
  const int cols = glyphs.cols();
  for (int x = 0; x < cols; ++x) glyphs.putChar(x, y, U' ', fg, bg);
}

// 时间码 "mm:ss"
void formatTime(double seconds, char* out, int capacity) noexcept {
  if (seconds < 0.0) seconds = 0.0;
  const int total = static_cast<int>(seconds);
  const int mm = total / 60;
  const int ss = total % 60;
  std::snprintf(out, static_cast<std::size_t>(capacity), "%02d:%02d", mm, ss);
}

}  // namespace

ContentBox drawFrame(GlyphFrame& glyphs, const Palette& palette) {
  const int cols = glyphs.cols();
  const int rows = glyphs.rows();

  ContentBox box{};
  if (cols < 8 || rows < 6) {
    // 太小就完全不要框：画框在 60×10 以下只会吃掉本来就少的格子（布局退化）
    box.x = 0;
    box.y = 0;
    box.w = cols;
    box.h = rows;
    return box;
  }

  const Rgb line = lutAt(palette, 0.45f);
  const Rgb paper = lutAt(palette, 0.0f);

  // 四角 + 四边：细的 box drawing（不是 █ 那种厚块）
  glyphs.putChar(0, 0, U'\u250C', line, paper);                   // ┌
  glyphs.putChar(cols - 1, 0, U'\u2510', line, paper);            // ┐
  glyphs.putChar(0, rows - 1, U'\u2514', line, paper);            // └
  glyphs.putChar(cols - 1, rows - 1, U'\u2518', line, paper);     // ┘
  for (int x = 1; x < cols - 1; ++x) {
    glyphs.putChar(x, 0, U'\u2500', line, paper);                 // ─
    glyphs.putChar(x, rows - 1, U'\u2500', line, paper);
  }
  for (int y = 1; y < rows - 1; ++y) {
    glyphs.putChar(0, y, U'\u2502', line, paper);                 // │
    glyphs.putChar(cols - 1, y, U'\u2502', line, paper);
  }

  box.x = 1;
  box.y = 1;
  box.w = cols - 2;
  box.h = rows - 2;
  return box;
}

int drawHud(GlyphFrame& glyphs, const Frame& f, const PlaybackInfo& info) {
  const int cols = glyphs.cols();
  const int rows = glyphs.rows();
  if (rows < 8 || cols < 40) return 0;  // 空间不够就整块不画，不许挤成一团

  const Palette* palette = defaultPalette();
  const Rgb dim = lutAt(*palette, 0.35f);
  const Rgb bright = lutAt(*palette, 0.92f);
  const Rgb paper = rgb(0, 0, 0);

  const int y0 = rows - 4;  // 底部 3 行 HUD，最底一行留给外框
  if (y0 <= 2) return 0;

  for (int y = y0; y < rows - 1; ++y) clearRow(glyphs, y, dim, paper);

  char line[192];

  // 第 1 行：曲名（左） + 时间码（右对齐）
  char clock[16];
  char endClock[16];
  formatTime(info.positionSec, clock, static_cast<int>(sizeof(clock)));
  formatTime(info.durationSec, endClock, static_cast<int>(sizeof(endClock)));
  std::snprintf(line, sizeof(line), "%s %s", info.paused ? "||" : ">", info.title);
  glyphs.putText(2, y0, line, bright, paper);
  std::snprintf(line, sizeof(line), "%s / %s", clock, endClock);
  int w = textWidth(line);
  int startX = cols - 3 - w;
  if (startX < 2) startX = 2;
  glyphs.putText(startX, y0, line, bright, paper);

  // 第 2 行：BPM / 调性 / 和弦 / 视图名（都是非响度信息）
  std::snprintf(line, sizeof(line), "%3.0f BPM   key %s   %s   view %s",
                static_cast<double>(f.bpm), keyName(f.key), f.chord.name(), info.viewName);
  glyphs.putText(2, y0 + 1, line, dim, paper);

  // 第 3 行：进度条 + L/R 电平（字符密度表达，不许画成柱状图）
  const int barW = cols - 24;
  const double dur = info.durationSec > 0.0 ? info.durationSec : 1.0;
  const double pos = clamp01(static_cast<float>(info.positionSec / dur));
  const int filled = static_cast<int>(pos * static_cast<double>(barW));

  line[0] = '\0';
  std::size_t used = 0;
  line[used++] = '[';
  for (int i = 0; i < barW && used + 2 < sizeof(line); ++i) {
    line[used++] = i < filled ? '=' : ' ';
  }
  line[used++] = ']';
  line[used] = '\0';
  glyphs.putText(2, y0 + 2, line, dim, paper);

  char lr[32];
  std::snprintf(lr, sizeof(lr), "L%3.0f R%3.0f", static_cast<double>(f.peakL * 100.0f),
                static_cast<double>(f.peakR * 100.0f));
  int lrX = cols - 3 - textWidth(lr);
  if (lrX > 2 + barW + 2) glyphs.putText(lrX, y0 + 2, lr, dim, paper);

  // TODO(§0-D / §3.3-4): 进度条里的波形缩略（用 Frame::scopeL 抽稀）、
  //                      音量与暂停状态的图标级排版、以及窄窗口下的降级布局。
  return 3;
}

void drawHelp(GlyphFrame& glyphs) {
  const int cols = glyphs.cols();
  const int rows = glyphs.rows();
  if (cols < 40 || rows < 10) return;

  const Palette* palette = defaultPalette();
  const Rgb paper = lutAt(*palette, 0.0f);
  const Rgb fg = lutAt(*palette, 0.9f);

  const int w = 44;
  const int h = 9;
  const int x0 = (cols - w) / 2;
  const int y0 = (rows - h) / 2;

  for (int y = y0; y < y0 + h && y < rows; ++y) {
    for (int x = x0; x < x0 + w && x < cols; ++x) glyphs.putChar(x, y, U' ', fg, paper);
  }

  static const char* kHelp[] = {
      "  space  pause / resume        ",
      "  <-/->  seek -/+ 5s          ",
      "  up/dn  volume               ",
      "  n / p  next / prev track    ",
      "  tab    next view            ",
      "  h      this help            ",
      "  q      quit                 ",
  };
  const int lines = static_cast<int>(sizeof(kHelp) / sizeof(kHelp[0]));
  for (int i = 0; i < lines; ++i) {
    glyphs.putText(x0 + 1, y0 + 1 + i, kHelp[i], fg, paper);
  }
}

}  // namespace tmv