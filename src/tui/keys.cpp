#include "tui/keys.h"

namespace tmv {

KeyEvent KeyDecoder::feed(const char* /*data*/, std::size_t /*len*/) noexcept {
  // TODO(§2): 解析 ' '、'q'、'h'、'n'、'p'、'\t' 以及 ESC [ A/B/C/D。
  //           ESC 单独出现要能区分「按下 ESC」和「序列前缀」（用短超时或长度判断）。
  return KeyEvent{};
}

}  // namespace tmv