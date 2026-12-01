#pragma once
//
// 键盘输入（§2）：空格暂停、←/→ 前后 5 秒（按住连续）、↑/↓ 音量、
// n/p 切歌、Tab 换视图、h 帮助、q 退出。
//
#include <cstddef>
#include <cstdint>
#include <string>

namespace tmv {

enum class Key : std::uint8_t {
  None = 0,
  Space,
  Left,
  Right,
  Up,
  Down,
  NextTrack,
  PrevTrack,
  Tab,
  Help,
  Quit,
  Escape,
};

struct KeyEvent {
  Key key{Key::None};
  bool repeat{false};   // 按住不放产生的重复（←/→/↑/↓ 需要连续生效）
};

// 把终端读到的字节流（含 ESC [ C 这类方向键序列）解析成键事件。
// 需要在 raw mode 下用 VMIN=0/VTIME=0 非阻塞读，残留的半截序列要能拼到下一批。
class KeyDecoder {
 public:
  // 返回解析出的键，没有完整键时返回 None
  KeyEvent feed(const char* data, std::size_t len) noexcept;

  void reset() noexcept { pending_.clear(); }

 private:
  std::string pending_;
};

}  // namespace tmv