#include "render/terminal.h"

#include <algorithm>

namespace tmv {

namespace {

constexpr const wchar_t* kEnterAltScreen = L"\x1b[?1049h";
constexpr const wchar_t* kLeaveAltScreen = L"\x1b[?1049l";
constexpr const wchar_t* kHideCursor = L"\x1b[?25l";
constexpr const wchar_t* kShowCursor = L"\x1b[?25h";
constexpr const wchar_t* kResetSgr = L"\x1b[0m";
constexpr const wchar_t* kHomeCursor = L"\x1b[H";
constexpr const wchar_t* kClearScreen = L"\x1b[2J";

// 只用字符密度时的梯度（SPEC §4 的 ascii 档）
constexpr const char* kDensity = " .:-=+*#%@";

// 16 色 ANSI 调色板的代表色（用于状态比较）
constexpr Rgb kAnsi16[16] = {
    rgb(0, 0, 0),     rgb(128, 0, 0),   rgb(0, 128, 0),   rgb(128, 128, 0),
    rgb(0, 0, 128),   rgb(128, 0, 128), rgb(0, 128, 128), rgb(192, 192, 192),
    rgb(128, 128, 128), rgb(255, 0, 0), rgb(0, 255, 0),   rgb(255, 255, 0),
    rgb(0, 0, 255),   rgb(255, 0, 255), rgb(0, 255, 255), rgb(255, 255, 255),
};

// xterm 256 色里 6 级立方体的台阶
constexpr int kCubeLevels[6] = {0, 95, 135, 175, 215, 255};

void appendUtf16(std::wstring& s, char32_t cp) {
  if (cp <= 0xFFFFu) {
    s.push_back(static_cast<wchar_t>(cp));
    return;
  }
  const char32_t v = cp - 0x10000u;
  s.push_back(static_cast<wchar_t>(0xD800u + ((v >> 10) & 0x3FFu)));
  s.push_back(static_cast<wchar_t>(0xDC00u + (v & 0x3FFu)));
}

void appendAscii(std::wstring& s, const char* text) {
  for (const char* p = text; *p != '\0'; ++p) {
    s.push_back(static_cast<wchar_t>(static_cast<unsigned char>(*p)));
  }
}

void appendWide(std::wstring& s, const wchar_t* text) {
  for (const wchar_t* p = text; *p != L'\0'; ++p) s.push_back(*p);
}

void appendInt(std::wstring& s, int v) {
  wchar_t buf[12];
  int n = 0;
  if (v == 0) {
    s.push_back(L'0');
    return;
  }
  if (v < 0) {
    s.push_back(L'-');
    v = -v;
  }
  while (v > 0 && n < static_cast<int>(sizeof(buf) / sizeof(buf[0]))) {
    buf[n++] = static_cast<wchar_t>(L'0' + (v % 10));
    v /= 10;
  }
  while (n > 0) s.push_back(buf[--n]);
}

[[nodiscard]] bool sameRgb(const Rgb& a, const Rgb& b) noexcept {
  return a.r == b.r && a.g == b.g && a.b == b.b;
}

// 色深降级：真彩原样，256/16 取最近色，ascii 不用颜色
[[nodiscard]] Rgb quantizeForDepth(ColorDepth depth, Rgb c) noexcept {
  switch (depth) {
    case ColorDepth::TrueColor:
      return c;
    case ColorDepth::Ansi256: {
      const int idx = static_cast<int>(quantize256(c));
      if (idx >= 16) {
        const int n = idx - 16;
        const int r = n / 36;
        const int g = (n / 6) % 6;
        const int b = n % 6;
        return rgb(static_cast<std::uint8_t>(kCubeLevels[r]),
                   static_cast<std::uint8_t>(kCubeLevels[g]),
                   static_cast<std::uint8_t>(kCubeLevels[b]));
      }
      return kAnsi16[idx];
    }
    case ColorDepth::Ansi16:
      return kAnsi16[static_cast<int>(quantize16(c)) & 15];
    case ColorDepth::Ascii:
      break;
  }
  return rgb(255, 255, 255);
}

void appendSgr(std::wstring& s, bool foreground, ColorDepth depth, Rgb c) {
  appendAscii(s, "\x1b[");
  if (depth == ColorDepth::TrueColor) {
    appendAscii(s, foreground ? "38;2;" : "48;2;");
    appendInt(s, static_cast<int>(c.r));
    s.push_back(L';');
    appendInt(s, static_cast<int>(c.g));
    s.push_back(L';');
    appendInt(s, static_cast<int>(c.b));
  } else if (depth == ColorDepth::Ansi256) {
    appendAscii(s, foreground ? "38;5;" : "48;5;");
    appendInt(s, static_cast<int>(quantize256(c)));
  } else {
    const int idx = static_cast<int>(quantize16(c)) & 15;
    const int base = foreground ? (idx < 8 ? 30 : 90) : (idx < 8 ? 40 : 100);
    appendInt(s, base + (idx & 7));
  }
  s.push_back(L'm');
}

}  // namespace

Terminal::~Terminal() { shutdown(); }

bool Terminal::init(ColorDepth depth, std::string* err) {
  depth_ = depth;
  hOut_ = GetStdHandle(STD_OUTPUT_HANDLE);
  hIn_ = GetStdHandle(STD_INPUT_HANDLE);

  DWORD mode = 0;
  console_ = (hOut_ != nullptr && hOut_ != INVALID_HANDLE_VALUE &&
              GetConsoleMode(hOut_, &mode) != 0);

  if (console_) {
    savedOutMode_ = mode;
    saved_ = true;

    // 打开 VT 处理：这样 alt screen / SGR / 光标移动都走转义序列，
    // 不必一格格调 SetConsoleTextAttribute。
    const DWORD want = mode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING |
                       ENABLE_WRAP_AT_EOL_OUTPUT;
    if (SetConsoleMode(hOut_, want) == 0) {
      if (err != nullptr) {
        *err = "这个控制台不支持虚拟终端序列（ENABLE_VIRTUAL_TERMINAL_PROCESSING）；"
               "请用 Windows Terminal 或 Windows 10 1511+ 的新控制台";
      }
      return false;
    }
  }

  querySize();
  prev_.assign(static_cast<std::size_t>(cols_) * static_cast<std::size_t>(rows_), OutCell{});
  active_ = true;

  if (console_) {
    out_.clear();
    appendWide(out_, kEnterAltScreen);
    appendWide(out_, kHideCursor);
    appendWide(out_, kResetSgr);
    appendWide(out_, kClearScreen);
    appendWide(out_, kHomeCursor);
    flushWide();
    out_.clear();
  }
  return true;
}

void Terminal::shutdown() noexcept {
  if (!active_) return;
  active_ = false;

  if (console_) {
    // 顺序固定：复位 SGR → 显示光标 → 退出备用屏幕 → 光标归位 → 还原 console mode
    out_.clear();
    appendWide(out_, kResetSgr);
    appendWide(out_, kShowCursor);
    appendWide(out_, kLeaveAltScreen);
    appendWide(out_, kHomeCursor);
    flushWide();
    out_.clear();
  }
  if (saved_ && hOut_ != nullptr && hOut_ != INVALID_HANDLE_VALUE) {
    SetConsoleMode(hOut_, savedOutMode_);
    saved_ = false;
  }
  console_ = false;
}

void Terminal::querySize() noexcept {
  if (!console_) {
    // stdout 被重定向：按基准画幅 240×64 走（SPEC §3.4 的性能基准）
    cols_ = 240;
    rows_ = 64;
    return;
  }
  CONSOLE_SCREEN_BUFFER_INFO info{};
  if (GetConsoleScreenBufferInfo(hOut_, &info) == 0) return;

  int c = static_cast<int>(info.srWindow.Right) - static_cast<int>(info.srWindow.Left) + 1;
  int r = static_cast<int>(info.srWindow.Bottom) - static_cast<int>(info.srWindow.Top) + 1;
  if (c < 1) c = 1;
  if (r < 1) r = 1;
  // clamp 到 320×90；窗口比 80×24 还小时照实用小尺寸（布局要能退化，SPEC §3.1）
  cols_ = c > kMaxCols ? kMaxCols : c;
  rows_ = r > kMaxRows ? kMaxRows : r;
}

bool Terminal::pollResize() noexcept {
  const int oldCols = cols_;
  const int oldRows = rows_;
  querySize();
  if (cols_ == oldCols && rows_ == oldRows) return false;

  prev_.assign(static_cast<std::size_t>(cols_) * static_cast<std::size_t>(rows_), OutCell{});
  return true;
}

void Terminal::present(const GlyphFrame& frame) {
  const int cols = frame.cols();
  const int rows = frame.rows();
  const std::size_t cells = static_cast<std::size_t>(cols) * static_cast<std::size_t>(rows);
  if (prev_.size() != cells) prev_.assign(cells, OutCell{});

  out_.clear();
  out_.reserve(cells * 6u);

  int cursorX = -1;
  int cursorY = -1;
  Rgb curFg{};
  Rgb curBg{};
  bool fgSet = false;
  bool bgSet = false;

  for (int y = 0; y < rows; ++y) {
    for (int x = 0; x < cols; ++x) {
      const GlyphCell& cell = frame.at(x, y);
      const Rgb fg = quantizeForDepth(depth_, cell.fg);
      const Rgb bg = quantizeForDepth(depth_, cell.bg);

      char32_t glyph = cell.glyph;
      if (depth_ == ColorDepth::Ascii) {
        // 纯 ASCII 档：字形只由密度表达亮度（SPEC §4 颜色降级）
        const int lum = (static_cast<int>(cell.fg.r) * 299 + static_cast<int>(cell.fg.g) * 587 +
                         static_cast<int>(cell.fg.b) * 114) /
                        1000;
        const int steps = static_cast<int>(sizeof(kDensity) - 2u);  // 去掉结尾 '\0'
        int idx = lum * steps / 255;
        if (idx < 0) idx = 0;
        if (idx > steps) idx = steps;
        glyph = static_cast<char32_t>(static_cast<unsigned char>(kDensity[idx]));
      }

      const std::size_t i = static_cast<std::size_t>(y) * static_cast<std::size_t>(cols) +
                            static_cast<std::size_t>(x);
      OutCell& prev = prev_[i];
      if (prev.glyph == glyph && sameRgb(prev.fg, fg) && sameRgb(prev.bg, bg)) continue;

      if (cursorX != x || cursorY != y) {
        appendAscii(out_, "\x1b[");
        appendInt(out_, y + 1);
        out_.push_back(L';');
        appendInt(out_, x + 1);
        out_.push_back(L'H');
        cursorX = x;
        cursorY = y;
      }

      if (depth_ != ColorDepth::Ascii) {
        if (!fgSet || !sameRgb(fg, curFg)) {
          appendSgr(out_, true, depth_, fg);
          curFg = fg;
          fgSet = true;
        }
        if (!bgSet || !sameRgb(bg, curBg)) {
          appendSgr(out_, false, depth_, bg);
          curBg = bg;
          bgSet = true;
        }
      } else if (fgSet) {
        appendAscii(out_, "\x1b[0m");
        fgSet = false;
        bgSet = false;
      }

      appendUtf16(out_, glyph);
      prev.glyph = glyph;
      prev.fg = fg;
      prev.bg = bg;

      ++cursorX;
    }
  }

  if (out_.empty()) {
    lastFrameBytes_ = 0;
    return;
  }
  flushWide();
}

void Terminal::flushWide() noexcept {
  if (out_.empty()) {
    lastFrameBytes_ = 0;
    return;
  }
  if (console_) {
    DWORD written = 0;
    const DWORD chars = static_cast<DWORD>(out_.size());
    WriteConsoleW(hOut_, out_.data(), chars, &written, nullptr);
    lastFrameBytes_ = static_cast<std::size_t>(written) * 2u;  // 粗估：UTF-16 每单位 2 字节
    return;
  }
  // 被重定向：转成 UTF-8 走 WriteFile，管道断了就放弃这一帧，不要死循环
  const int need = WideCharToMultiByte(CP_UTF8, 0, out_.data(), static_cast<int>(out_.size()),
                                       nullptr, 0, nullptr, nullptr);
  if (need <= 0) {
    lastFrameBytes_ = 0;
    return;
  }
  utf8_.resize(static_cast<std::size_t>(need));
  WideCharToMultiByte(CP_UTF8, 0, out_.data(), static_cast<int>(out_.size()), utf8_.data(), need,
                      nullptr, nullptr);
  DWORD written = 0;
  WriteFile(hOut_, utf8_.data(), static_cast<DWORD>(utf8_.size()), &written, nullptr);
  lastFrameBytes_ = static_cast<std::size_t>(written);
}

void Terminal::writeRawUtf8(const char* utf8, std::size_t len) noexcept {
  if (utf8 == nullptr || len == 0) return;
  if (console_) {
    const int need = MultiByteToWideChar(CP_UTF8, 0, utf8, static_cast<int>(len), nullptr, 0);
    if (need <= 0) return;
    std::wstring tmp(static_cast<std::size_t>(need), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8, static_cast<int>(len), tmp.data(), need);
    DWORD written = 0;
    WriteConsoleW(hOut_, tmp.data(), static_cast<DWORD>(tmp.size()), &written, nullptr);
    return;
  }
  DWORD written = 0;
  WriteFile(hOut_, utf8, static_cast<DWORD>(len), &written, nullptr);
}

}  // namespace tmv