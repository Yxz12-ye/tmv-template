#include "render/terminal.h"

#include <sys/ioctl.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstring>

namespace tmv {

namespace {

volatile std::sig_atomic_t g_resizePending = 0;

extern "C" void onSigwinch(int) { g_resizePending = 1; }

constexpr const char* kEnterAltScreen = "\x1b[?1049h";
constexpr const char* kLeaveAltScreen = "\x1b[?1049l";
constexpr const char* kHideCursor = "\x1b[?25l";
constexpr const char* kShowCursor = "\x1b[?25h";
constexpr const char* kResetSgr = "\x1b[0m";
constexpr const char* kHomeCursor = "\x1b[H";

void writeAll(int fd, const char* data, std::size_t len) noexcept {
  std::size_t off = 0;
  while (off < len) {
    const ssize_t n = ::write(fd, data + off, len - off);
    if (n > 0) {
      off += static_cast<std::size_t>(n);
      continue;
    }
    if (n < 0 && errno == EINTR) continue;
    break;  // 管道断了 / EAGAIN：放弃这一帧，不要死循环
  }
}

}  // namespace

Terminal::~Terminal() { shutdown(); }

bool Terminal::init(ColorDepth depth, std::string* err) {
  depth_ = depth;
  fdIn_ = STDIN_FILENO;
  fdOut_ = STDOUT_FILENO;

  if (::tcgetattr(fdIn_, &saved_) != 0) {
    if (err != nullptr) *err = std::string("tcgetattr 失败（不是终端？）: ") + std::strerror(errno);
    return false;
  }
  haveSaved_ = true;

  struct termios raw = saved_;
  raw.c_iflag &= ~static_cast<tcflag_t>(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON);
  raw.c_oflag &= ~static_cast<tcflag_t>(OPOST);
  raw.c_lflag &= ~static_cast<tcflag_t>(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
  raw.c_cflag &= ~static_cast<tcflag_t>(CSIZE | PARENB);
  raw.c_cflag |= static_cast<tcflag_t>(CS8);
  raw.c_cc[VMIN] = 0;
  raw.c_cc[VTIME] = 0;

  if (::tcsetattr(fdIn_, TCSAFLUSH, &raw) != 0) {
    if (err != nullptr) *err = std::string("tcsetattr 失败: ") + std::strerror(errno);
    return false;
  }
  active_ = true;

  std::signal(SIGWINCH, onSigwinch);

  querySize();
  writeRaw(kEnterAltScreen, std::strlen(kEnterAltScreen));
  writeRaw(kHideCursor, std::strlen(kHideCursor));
  writeRaw(kResetSgr, std::strlen(kResetSgr));
  writeRaw(kHomeCursor, std::strlen(kHomeCursor));

  prev_.assign(static_cast<std::size_t>(cols_) * static_cast<std::size_t>(rows_) * 2, Rgb{});
  return true;
}

void Terminal::shutdown() noexcept {
  if (!active_) return;
  active_ = false;

  // 顺序固定：复位 SGR → 显示光标 → 退出 alt screen → 光标归位 → 恢复 termios
  writeRaw(kResetSgr, std::strlen(kResetSgr));
  writeRaw(kShowCursor, std::strlen(kShowCursor));
  writeRaw(kLeaveAltScreen, std::strlen(kLeaveAltScreen));
  writeRaw(kHomeCursor, std::strlen(kHomeCursor));

  if (haveSaved_) {
    ::tcsetattr(fdIn_, TCSAFLUSH, &saved_);
    haveSaved_ = false;
  }
  std::signal(SIGWINCH, SIG_DFL);
}

void Terminal::querySize() noexcept {
  struct winsize ws {};
  if (::ioctl(fdOut_, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
    cols_ = ws.ws_col;
    rows_ = ws.ws_row;
  }
}

bool Terminal::pollResize() noexcept {
  if (g_resizePending == 0) return false;
  g_resizePending = 0;

  const int oldCols = cols_;
  const int oldRows = rows_;
  querySize();
  if (cols_ == oldCols && rows_ == oldRows) return false;

  prev_.assign(static_cast<std::size_t>(cols_) * static_cast<std::size_t>(rows_) * 2, Rgb{});
  writeRaw(kResetSgr, std::strlen(kResetSgr));
  return true;
}

void Terminal::present(const Canvas& canvas) {
  // TODO(§4 画布): 差分重绘 + 颜色状态机 + 一帧一次 write()。
  //   1. 逐格把 pixel 对 (y*2, y*2+1) 组合成 ▀ / ▄ / █ / 空格
  //   2. 只输出与 prev_ 不同的格子；光标只在跳格时移动（\x1b[<row>;<col>H）
  //   3. 前景/背景色各自记一份状态，只有真的变了才发 SGR
  //   4. 按 depth_ 走 quantize256 / quantize16 / ascii
  //   5. 全部追加到 out_，最后 writeAll(fdOut_, out_.data(), out_.size())
  lastFrameBytes_ = 0;
  (void)canvas;
}

void Terminal::writeRaw(const char* data, std::size_t len) noexcept {
  if (fdOut_ < 0) return;
  writeAll(fdOut_, data, len);
}

}  // namespace tmv