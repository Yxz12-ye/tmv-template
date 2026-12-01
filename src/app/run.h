#pragma once
//
// app 层：把 Options 变成一次真正的运行。
// 这里负责组装各层（解码 → 环形缓冲 → 分析 → 渲染 → 终端），本身不含算法。
//
#include "app/options.h"

namespace tmv {

// 返回进程退出码：0 成功，1 运行时错误，2 用法错误
int run(const Options& opt);

}  // namespace tmv