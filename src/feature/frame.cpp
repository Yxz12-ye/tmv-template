#include "feature/frame.h"

namespace tmv {

const char* keyName(Key k) noexcept {
  switch (k) {
    case Key::C:  return "C";
    case Key::Cs: return "C#";
    case Key::D:  return "D";
    case Key::Ds: return "D#";
    case Key::E:  return "E";
    case Key::F:  return "F";
    case Key::Fs: return "F#";
    case Key::G:  return "G";
    case Key::Gs: return "G#";
    case Key::A:  return "A";
    case Key::As: return "A#";
    case Key::B:  return "B";
    case Key::Unknown: break;
  }
  return "?";
}

const char* Chord::name() const noexcept {
  // TODO(§3/§4.3): 用固定缓冲区拼 "Am"、"F#dim"；当前只覆盖三和弦大小调。
  // 注意返回值必须稳定，不要返回指向局部变量的指针。
  static constexpr const char* kRoots[12] = {"C",  "C#", "D",  "D#", "E",  "F",
                                             "F#", "G",  "G#", "A",  "A#", "B"};
  static thread_local char buf[8];
  if (root < 0 || root > 11) return "?";
  const char* r = kRoots[root];
  int n = 0;
  while (r[n] != '\0' && n < 3) {
    buf[n] = r[n];
    ++n;
  }
  if (minor) buf[n++] = 'm';
  buf[n] = '\0';
  return buf;
}

}  // namespace tmv