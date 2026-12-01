# tmv — 终端音乐影像播放器

在 **Windows Terminal** 里放歌，同时把声音配成一段影像。
硬标准：截一张图发出去，别人不该一眼认出这是终端。

> **这是一个模板 / 骨架仓库**：构建系统、目录分层、类型契约、第三方解码库都已就位，
> 算法与美术的实现留空（`src/` 里搜 `TODO(` 能看到全部任务点）。
> 需求原文见 [`SPEC.md`](SPEC.md)（规格 **v2**），实现约定见 [`AGENTS.md`](AGENTS.md)。
>
> 模板 v1（Linux / ALSA / Pulse / termios / 160×50）**已作废**，不要再往回退。

---

## 构建（Windows x64）

需要：Visual Studio 2026（或 2019/2022）带 **C++ 桌面开发** 工作负载、Windows SDK 10、
CMake ≥ 3.20、Ninja。

```powershell
.\scripts\check-env.ps1      # 环境自检（只读，会告诉你缺什么）
.\scripts\build.ps1          # 一条命令构建
.\build\tmv.exe --help
```

`build.ps1` 会自动加载 MSVC 环境（`vcvars64.bat`），然后跑：

```
cmake --preset release && cmake --build --preset release
```

一条命令、一个产物：`build\tmv.exe`（控制台子系统，不创建窗口）。

可选：

- `.\scripts\build.ps1 -Preset debug` → `build-debug\tmv.exe`（Debug + 运行时检查）
- `.\scripts\build.ps1 -Fresh` → 删掉构建目录重配
- `-DTMV_WERROR=OFF` 临时允许警告通过（默认 `/W4 /WX`，警告即失败）
- 在 **Developer PowerShell for VS** 里可以直接用 CMake 预设，效果一样

### 三条构建路线（产物都是 `tmv.exe`）

| 路线 | 命令 | 需要 | 产物 | 用途 |
| --- | --- | --- | --- | --- |
| Ninja + MSVC（默认） | `.\scripts\build.ps1` | vcvars64 | `build\tmv.exe` | 日常开发：增量最快，带 `compile_commands.json` |
| Visual Studio 生成器 | `cmake --preset vs && cmake --build --preset vs` | CMake ≥ 4.2 | `build-vs\Release\tmv.exe` | 不需要 vcvars；工程能直接在 VS / VS Code 里打开 |
| clang-cl | `.\scripts\build.ps1 -Preset clang` | Clang ≥ 22 | `build-clang\tmv.exe` | 第二套编译器自检（可选） |

三者的 `/W4 /WX`、代码、产物行为完全一致，区别只在构建目录布局和是否需要提前加载 MSVC 环境。

背景（免得再踩一次）：

- `Visual Studio 18 2026` 生成器是 **CMake 4.2** 才加进来的。本机 CMake 4.5.1 已支持，
  所以 `--preset vs` 在普通终端里就能直接跑；4.0.4 那个版本会报
  `Could not create named generator Visual Studio 18 2026`。
- clang-cl 能不能用，取决于 **Clang 版本下限**：MSVC 14.5x 的 STL 要求 Clang ≥ 22。
  本机现在是 Clang 23.1.6，可以建；之前的 21 会直接 `static_assert` 失败（STL1000）。

> 实测环境（本机）：Windows 11 26200 / VS 2026 18.12（MSVC 19.52）/ Windows SDK 10.0.26100 /
> CMake 4.5.1 / Ninja 1.13.1 / Clang 23.1.6 —— 三条路线都实测零警告。

## 目录

```
CMakeLists.txt         一份构建文件，产出单个 build\tmv.exe
CMakePresets.json      release / debug（Ninja + MSVC）
SPEC.md                需求原文 v2（勿改）
AGENTS.md              分层契约、构建门、里程碑与验收
third_party/           dr_wav / dr_mp3 / dr_flac / stb_vorbis（随源码提交，构建离线）
src/
├── core/              基础类型、Smoother、缓动、画幅上限
├── audio/             解码、无锁环形缓冲、WASAPI 后端（事件驱动）
├── dsp/               FFT、Hann
├── feature/           Frame（特征总线）、Analyzer
├── render/            Canvas（浮点子格）/ post（后处理）/ palette（LUT+抖动）
│                      / glyph（子格→字形）/ color（Oklab、色深）/ terminal（Win32 控制台）
├── viz/               scope / waterfall / chroma / field + VizState
├── tui/               键位（ReadConsoleInputW）、HUD（≤3 行）
├── app/               参数解析、run()、main()
└── vendor/            第三方单头库的唯一实现 TU
scripts/build.ps1      构建包装（自动加载 MSVC 环境）
scripts/check-env.ps1  构建环境自检
tools/make_test_wav.py 生成确定性测试音频（120BPM + C–Am–F–G + 扫频）
```

## 用法

```
tmv [play] <文件或目录>            播放 + 实时可视化（目录默认递归）
tmv probe  <文件> --fps 60         把每帧特征导成 CSV
tmv render <文件> --view waterfall --at 12.5 --size 240x64 > frame.ansi
tmv capture <文件> --view chroma --at 8 --out shot.bmp
tmv synth                          程序内合成测试音频（不落盘）
```

选项：`--no-audio`、`--stats`、`--color truecolor|256|16|ascii`、`--no-recursive`、
`--glyph auto|half|quad|octant|braille`、`--palette ember|cyanotype|orchid|bone`、`--no-post`。
详见 `.\build\tmv.exe --help`。

画幅：跟随窗口并 clamp 到 **320×90**（天花板），性能基准画幅 **240×64**，最小 80×24。

## 键位

| 键 | 作用 |
| --- | --- |
| 空格 | 暂停 / 继续 |
| ← / → | 后退 / 前进 5 秒（按住连续） |
| ↑ / ↓ | 音量 |
| n / p | 下一首 / 上一首 |
| Tab | 切换视图 |
| h | 帮助 |
| q | 退出 |

## 视图

| 视图 | 信号域 | 调色板 | 构图骨架（建议） |
| --- | --- | --- | --- |
| `scope` | 时域 | `ember` | 横向长条（触发式示波器 + 立体声矢量） |
| `waterfall` | 频域 | `cyanotype` | 横向长条 + 顶部包络 |
| `chroma` | 音高域 | `orchid` | 中心放射（12 半音环） |
| `field` | 事件域 | `bone` | 大留白（onset 粒子） |

切换视图有 200–300ms 交叉淡入（浮点域混合，量化之前）。

### 导演阐述（每视图一段）

<!-- TODO(交付时填): 按 SPEC §6 的模板逐个视图写。模板如下，四段都要有。
     与代码对不上时，以说明为准（说明不达标就去改代码）。 -->

```
### 视图名 · 调色板名
- 冲击点：
- 所在域：时域 / 频域 / 音高域 / 事件域
- 构图骨架：中心放射 / 横向长条 / 网格 / 大留白
- 调色板：≤32 色，名字与色相家族
- 字母表档位：half / quad / octant / braille（或 auto 的倾向）
- 视觉量 → Frame 字段映射表：逐条列
- 非响度视觉量：至少一个，并说明为什么它对音乐重要
- 后处理：用哪几项，各自被哪个字段调制
```

## 渲染流水线（顺序不许改，SPEC §0）

```
Frame → Canvas(浮点 RGB 子格) → Post(浮点域后处理)
      → Palette 量化 + 有序抖动 + 时间抖动
      → Glyph 覆盖率选字母表项 + 双色抽取
      → 差分 + 颜色状态机 → 一次 WriteConsoleW
```

先量化再画出来必然像「像素游戏」；先画完再量化，才像胶片套印。

### 子格字母表（有效像素从这里来）

| 档 | 字形 | 每格子采样 | 240×64 有效像素 | 320×90 有效像素 |
| --- | --- | --- | --- | --- |
| `half` | ▀ ▄ █ | 1×2 | 240×128 | 320×180 |
| `quad` | ▘▝▖▗▚▞ | 2×2 | 480×128 | 640×180 |
| `octant` | Legacy Computing 1/8 块 | 2×4 | 480×256 | 640×360 |
| `braille` | ⠀…⣿ | 2×4 | 480×256 | 640×360 |

模板目前实现了 `half`；其余档在 `render/glyph.cpp` 里是任务点（降级时 `--stats` 会报 `degraded`）。

### 后处理调制矩阵

| 效果 | 调制字段 | 曲线 | 状态 |
| --- | --- | --- | --- |
| 拖影 | `bpm` | 60bpm 长拖影 / 180bpm 短拖影 | 已接 |
| 暗角 | `lufs` | 安静时暗角重 | 已接 |
| 扫描线 | `flux` | 安静时几乎不可见 | 已接 |
| 泛光 | `onsetStrength` | attack 快 / release 慢 | TODO |
| 色散 | `L/R 相关系数` | 相关性低 → 色散大 | TODO |
| 颗粒 | `flux` | 静音时近似为零 | TODO |
| 镜头晃动 | `beatPhase` | 每拍一次微冲，幅度由 `onsetStrength` | TODO |

`--no-post` 用来看清楚后处理到底做了多少事（验收标准：结构还在，但明显廉价）。

## 性能

<!-- TODO(交付时填): 在自己机器上跑 .\build\tmv.exe <文件> --stats，把真实输出贴进来。
     目标（240×64 / truecolor / 60fps）：p99 ≤ 16.7ms、CPU ≤ 25% 单核、underrun = 0；
     另外 320×90@30fps 必须能跑并报数。不许编数字。 -->

```
（尚未测量 —— 实现完成后填入真实 --stats 输出）
```

## 快照

<!-- TODO(交付时填): 一到两张 capture 导出的 BMP（选构图差异最大的两个视图），
     并附一段 render 出来的 ANSI。 -->

```
（尚未生成）
```

## 依赖

| 依赖 | 用途 | 来源 |
| --- | --- | --- |
| C++20 标准库 | 全部 | 系统 |
| Win32 控制台 API | 画幅 / 输入 / 一次 `WriteConsoleW` | Windows SDK |
| WASAPI（`IAudioClient` / `IAudioRenderClient`） | 事件驱动共享模式音频输出 | Windows SDK |
| dr_wav / dr_mp3 / dr_flac / stb_vorbis | wav/mp3/flac/ogg 解码 | 已随源码提交在 `third_party/` |

不使用任何音频框架、解码库、FFT/DSP 库、终端 UI 库 —— 那些都是本项目自己实现的部分。
WASAPI 的自动转换开关（`AUTOCONVERTPCM`）同样禁用：重采样自己写。