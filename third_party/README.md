# third_party

四个单头文件音频解码库，**随源码一起提交**，保证构建期完全离线
（`CMakeLists.txt` 里没有任何 `FetchContent` / `download`）。

| 文件 | 版本 | 许可 | SHA-256 |
| --- | --- | --- | --- |
| `dr_libs/dr_wav.h` | v0.14.7 | Public Domain / MIT-0 | `B5E762ADF507B1D7ED02BC479475B5520A80522F32FA8E25701C4279E50F5969` |
| `dr_libs/dr_mp3.h` | v0.7.5 | Public Domain / MIT-0 | `BD539C0CAFEE96A73B6075607AA3CAAE375CA1EDA7EEB8479B87B33B16212570` |
| `dr_libs/dr_flac.h` | v0.13.5 | Public Domain / MIT-0 | `BD569C910A7C465E481FD50AF84E2871E81E2154E30AC510D98F953CC0D5A546` |
| `stb/stb_vorbis.c` | v1.25 | Public Domain / MIT | `97A8FEBC738E6A29FAFC8D8BC557C7F17AD3DB7BA6544485F59395CC6008B764` |

来源：`https://github.com/mackron/dr_libs`、`https://github.com/nothings/stb`（master，2026-11-29 拉取）。
许可全文在各文件末尾，**没有删改**。

## 用法

这些是「头文件形态」的库：实现代码必须恰好在一个翻译单元里展开，
所以本仓库用 `src/vendor/decoders_impl.c` 统一打开宏：

```c
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"
#define DR_FLAC_IMPLEMENTATION
#include "dr_flac.h"
#include "stb_vorbis.c"
```

其余 `.cpp` 只 `#include "dr_wav.h"` 之类，直接用声明，**不要再打开 IMPLEMENTATION 宏**
（否则重复符号）。该文件在 CMake 里挂了 `-w`，第三方代码的警告不参与「零警告」要求。

## 升级

换新版本时：替换文件 → 更新本表里的版本与 SHA-256 → 确认 `src/vendor/decoders_impl.c`
里的宏名没变。**不要**顺手 `git submodule` 或改成联网拉取。