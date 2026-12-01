#include "render/glyph.h"

#include <cstring>

namespace tmv {

namespace {

struct CellSample {
  Rgb color{};
  float coverage{0.0f};
};

// 在子格缓冲上取一块区域的平均颜色与平均覆盖率。
// 颜色按覆盖率加权（空像素不参与平均），避免边缘被黑边拉暗。
CellSample sampleRegion(const Canvas& canvas, int x0, int y0, int sx, int sy) noexcept {
  double sr = 0.0;
  double sg = 0.0;
  double sb = 0.0;
  double sa = 0.0;
  int n = 0;

  for (int dy = 0; dy < sy; ++dy) {
    for (int dx = 0; dx < sx; ++dx) {
      const int x = x0 + dx;
      const int y = y0 + dy;
      if (x < 0 || y < 0 || x >= canvas.subW() || y >= canvas.subH()) continue;
      const float a = canvas.coverageAt(x, y);
      const Rgb c = canvas.colorAt(x, y);
      sr += static_cast<double>(c.r) * static_cast<double>(a);
      sg += static_cast<double>(c.g) * static_cast<double>(a);
      sb += static_cast<double>(c.b) * static_cast<double>(a);
      sa += static_cast<double>(a);
      ++n;
    }
  }

  CellSample out;
  if (n > 0) out.coverage = static_cast<float>(sa / static_cast<double>(n));
  if (sa > 1e-6) {
    const auto ri = static_cast<std::uint8_t>(sr / sa + 0.5);
    const auto gi = static_cast<std::uint8_t>(sg / sa + 0.5);
    const auto bi = static_cast<std::uint8_t>(sb / sa + 0.5);
    out.color = rgb(ri, gi, bi);
  }
  return out;
}

}  // namespace

const char* glyphSetName(GlyphSet s) noexcept {
  switch (s) {
    case GlyphSet::Auto:    return "auto";
    case GlyphSet::Half:    return "half";
    case GlyphSet::Quad:    return "quad";
    case GlyphSet::Octant:  return "octant";
    case GlyphSet::Braille: return "braille";
  }
  return "?";
}

GlyphSet parseGlyphSet(const char* s) noexcept {
  if (s == nullptr) return GlyphSet::Auto;
  if (std::strcmp(s, "half") == 0) return GlyphSet::Half;
  if (std::strcmp(s, "quad") == 0) return GlyphSet::Quad;
  if (std::strcmp(s, "octant") == 0) return GlyphSet::Octant;
  if (std::strcmp(s, "braille") == 0) return GlyphSet::Braille;
  return GlyphSet::Auto;  // "auto" / 不认识
}

int verticalSubpixels(GlyphSet s) noexcept {
  switch (s) {
    case GlyphSet::Half:    return 2;
    case GlyphSet::Quad:    return 2;
    case GlyphSet::Octant:  return 4;
    case GlyphSet::Braille: return 4;
    case GlyphSet::Auto:    break;
  }
  return 2;  // Auto 未探测前按保底档算，不许在 --stats 里虚报
}

int effectivePixels(int cols, int rows, GlyphSet s) noexcept {
  int sx = 1;
  int sy = 2;
  switch (s) {
    case GlyphSet::Half:    sx = 1; sy = 2; break;
    case GlyphSet::Quad:    sx = 2; sy = 2; break;
    case GlyphSet::Octant:  sx = 2; sy = 4; break;
    case GlyphSet::Braille: sx = 2; sy = 4; break;
    case GlyphSet::Auto:    sx = 1; sy = 2; break;
  }
  if (cols <= 0 || rows <= 0) return 0;
  return cols * sx * rows * sy;
}

GlyphSet resolveGlyphSet(GlyphSet requested, bool* degraded) noexcept {
  if (degraded != nullptr) *degraded = false;
  // TODO(§3.2): 运行期字形表探测（GetConsoleFontSize / 试写一次 braille 与八分块，
  //             看是否画成豆腐块），不支持就把 requested 降级到 half 并把 degraded 置真。
  //             现在还没探测，所以返回请求值，不假装支持。
  return requested;
}

void GlyphFrame::resize(int cols, int rows) {
  cols_ = cols > 0 ? cols : 1;
  rows_ = rows > 0 ? rows : 1;
  cells_.assign(static_cast<std::size_t>(cols_) * static_cast<std::size_t>(rows_),
                GlyphCell{});
  fill(rgb(0, 0, 0));
}

void GlyphFrame::fill(Rgb bg) noexcept {
  for (auto& cell : cells_) {
    cell.glyph = U' ';
    cell.fg = bg;
    cell.bg = bg;
  }
}

void GlyphFrame::putChar(int x, int y, char32_t glyph, Rgb fg, Rgb bg) noexcept {
  if (x < 0 || y < 0 || x >= cols_ || y >= rows_) return;
  GlyphCell& cell = at(x, y);
  cell.glyph = glyph;
  cell.fg = fg;
  cell.bg = bg;
}

void GlyphFrame::putText(int x, int y, const char* ascii, Rgb fg, Rgb bg) noexcept {
  if (ascii == nullptr) return;
  int cx = x;
  for (const char* p = ascii; *p != '\0'; ++p) {
    const auto ch = static_cast<unsigned char>(*p);
    putChar(cx, y, static_cast<char32_t>(ch), fg, bg);
    ++cx;
  }
}

void buildGlyphFrame(const Canvas& canvas, const Palette& palette, const GlyphConfig& cfg,
                     std::uint64_t frameIndex, GlyphFrame& out, GlyphUsage* usage) {
  const int cols = canvas.cols();
  const int rows = canvas.rows();
  if (out.cols() != cols || out.rows() != rows) out.resize(cols, rows);

  // TODO(§3.2): quad / octant / braille 的字形表与逐格选择器（auto）。
  //   选择器输入必须是「SDF 覆盖率 + 局部色差」，且同输入逐字节同输出。
  //   现在只实现 half 档；请求其它档时先降级并在 --stats 里报 degraded，
  //   绝不画豆腐块、也不假装支持。
  const bool requestWasHigher = cfg.set != GlyphSet::Half;

  const Rgb paper = palette.count > 0 ? palette.lut[0] : rgb(0, 0, 0);

  for (int y = 0; y < rows; ++y) {
    for (int x = 0; x < cols; ++x) {
      const int sx = x * kSubX;
      const int sy = y * kSubY;

      // half = 1×2：每格上下两半，各取 2×2 个子格平均
      const CellSample top = sampleRegion(canvas, sx, sy, kSubX, 2);
      const CellSample bottom = sampleRegion(canvas, sx, sy + 2, kSubX, 2);

      const float dither = ditherOffset(x, y, frameIndex);
      GlyphCell& cell = out.at(x, y);

      if (top.coverage <= 0.01f && bottom.coverage <= 0.01f) {
        cell.glyph = U' ';
        cell.fg = paper;
        cell.bg = paper;
        continue;
      }

      const Rgb cTop = quantizeToPalette(palette, top.color, dither);
      const Rgb cBottom = quantizeToPalette(palette, bottom.color, dither);

      // 哪个半格写前景色，就用哪个半块字符（▀ 上半 / ▄ 下半），
      // 保证「前景色」落在有墨的那一半，配色才不被背景吃掉。
      if (top.coverage >= bottom.coverage) {
        cell.glyph = U'\u2580';  // ▀
        cell.fg = cTop;
        cell.bg = cBottom;
      } else {
        cell.glyph = U'\u2584';  // ▄
        cell.fg = cBottom;
        cell.bg = cTop;
      }
    }
  }

  if (usage != nullptr) {
    // 目前只有 half 一档在跑；接上 quad/octant/braille 之后按格计数。
    usage->half = 1.0f;
    usage->quad = 0.0f;
    usage->octant = 0.0f;
    usage->braille = 0.0f;
    usage->degraded = requestWasHigher;
  }
}

}  // namespace tmv