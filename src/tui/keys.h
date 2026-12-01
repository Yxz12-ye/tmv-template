#pragma once
//
// 键盘输入（SPEC §4）：空格暂停、←/→ 前后 5 秒（按住连续）、↑/↓ 音量、
// n/p 切歌、Tab 换视图、h 帮助、q 退出。
//
// Windows 下不需要解析字节流：ReadConsoleInputW 直接给 KEY_EVENT_RECORD，
// 按住不放的重复由 wRepeatCount 表达（←/→/↑/↓ 的「按住连续」靠它）。
//
#include <windows.h>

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
  bool repeat{false};  // 按住不放产生的重复（←/→/↑/↓ 需要连续生效）
};

class KeySource {
 public:
  KeySource() = default;
  ~KeySource();

  KeySource(const KeySource&) = delete;
  KeySource& operator=(const KeySource&) = delete;

  // 关掉行缓冲与回显、关掉 QuickEdit（否则鼠标选中会卡住输入）。
  // stdin 不是控制台时返回 false 并写 err（render/probe 不需要键位）。
  bool init(std::string* err);
  void shutdown() noexcept;

  // 非阻塞读：最多取 max 条事件，返回取到的条数（没有输入就返回 0）。
  int poll(KeyEvent* out, int max) noexcept;

  [[nodiscard]] bool active() const noexcept { return active_; }

 private:
  HANDLE hIn_{INVALID_HANDLE_VALUE};
  DWORD savedMode_{0};
  bool saved_{false};
  bool active_{false};
};

// 虚拟键码 → Key（不认识的返回 Key::None）。供 poll 与自测共用。
[[nodiscard]] Key mapVirtualKey(unsigned int vk) noexcept;

}  // namespace tmv