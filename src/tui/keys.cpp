#include "tui/keys.h"

namespace tmv {

Key mapVirtualKey(unsigned int vk) noexcept {
  switch (vk) {
    case VK_SPACE:  return Key::Space;
    case VK_LEFT:   return Key::Left;
    case VK_RIGHT:  return Key::Right;
    case VK_UP:     return Key::Up;
    case VK_DOWN:   return Key::Down;
    case VK_TAB:    return Key::Tab;
    case VK_ESCAPE: return Key::Escape;
    case 'H':       return Key::Help;
    case 'Q':       return Key::Quit;
    case 'N':       return Key::NextTrack;
    case 'P':       return Key::PrevTrack;
    default:        break;
  }
  return Key::None;
}

KeySource::~KeySource() { shutdown(); }

bool KeySource::init(std::string* err) {
  hIn_ = GetStdHandle(STD_INPUT_HANDLE);
  if (hIn_ == nullptr || hIn_ == INVALID_HANDLE_VALUE) {
    if (err != nullptr) *err = "拿不到标准输入句柄";
    return false;
  }

  DWORD mode = 0;
  if (GetConsoleMode(hIn_, &mode) == 0) {
    if (err != nullptr) *err = "标准输入不是控制台（输入被重定向），键位不可用";
    return false;
  }
  savedMode_ = mode;
  saved_ = true;

  // 关行缓冲/回显；关 QuickEdit，否则鼠标在窗口里一划就把输入冻住
  DWORD want = mode;
  want &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
  want |= ENABLE_EXTENDED_FLAGS;
  want &= ~ENABLE_QUICK_EDIT_MODE;
  if (SetConsoleMode(hIn_, want) == 0) {
    if (err != nullptr) *err = "SetConsoleMode 失败（无法关闭行缓冲）";
    return false;
  }
  active_ = true;
  return true;
}

void KeySource::shutdown() noexcept {
  if (active_ && saved_) {
    SetConsoleMode(hIn_, savedMode_);
  }
  saved_ = false;
  active_ = false;
}

int KeySource::poll(KeyEvent* out, int max) noexcept {
  if (!active_ || out == nullptr || max <= 0) return 0;

  int produced = 0;
  INPUT_RECORD records[16];

  while (produced < max) {
    DWORD available = 0;
    if (GetNumberOfConsoleInputEvents(hIn_, &available) == 0 || available == 0) break;

    DWORD read = 0;
    if (ReadConsoleInputW(hIn_, records, 16, &read) == 0 || read == 0) break;

    for (DWORD i = 0; i < read && produced < max; ++i) {
      if (records[i].EventType != KEY_EVENT) continue;
      const KEY_EVENT_RECORD& key = records[i].Event.KeyEvent;
      if (key.bKeyDown == FALSE) continue;

      const Key mapped = mapVirtualKey(static_cast<unsigned int>(key.wVirtualKeyCode));
      if (mapped == Key::None) continue;

      out[produced].key = mapped;
      out[produced].repeat = key.wRepeatCount > 1;
      ++produced;
    }
  }
  return produced;
}

}  // namespace tmv