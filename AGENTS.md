# AGENTS.md — 给实现者（你）的工作约定

需求原文在 **`SPEC.md`**（逐字复制，别改）。本文件只讲「怎么在这个仓库里干活」：
边界、构建门、分层契约、验收方式。两者冲突时以 **`SPEC.md`** 为准。

> 本模板已按 **规格 v2**（Windows / WASAPI / 子格字母表 / 浮点域后处理）重建。
> v1 的 Linux 版（ALSA / Pulse / termios / 160×50）**已作废**，不要往回退。

---

## 0. 先做环境自检

```powershell
.\scripts\check-env.ps1          # 只读，打印每个依赖的 OK / MISS / WARN
```

已验证的本机环境（Windows 11 26200 x64）：

| 依赖 | 实测 |
| --- | --- |
| Visual Studio 2026（v145，MSVC 19.52） | OK —— 提供 `cl.exe` |
| Windows SDK 10.0.26100（`D:\Windows Kits\10`） | OK —— 带 `audioclient.h` / `mmdeviceapi.h` / `ole32.lib` / `avrt.lib` |
| CMake 4.5.1 / Ninja 1.13.1 | OK —— ≥ 4.2，所以 `--preset vs`（VS 2026 生成器）也能用 |
| Python 3.14（`tools/make_test_wav.py` 用） | OK |
| Clang 23.1.6 | OK（可选路线 `-Preset clang`）；**Clang < 22 不行** —— MSVC 14.5x 的 STL 要求 Clang ≥ 22 |

---

## 1. 构建门（每次改完都要过）

```powershell
.\scripts\build.ps1
```

它做的事：找 `vcvars64.bat` → 进 MSVC 环境 → `cmake --preset release` → `cmake --build --preset release`。

- 等价于在 **Developer PowerShell for VS 2026** 里跑：
  `cmake --preset release && cmake --build --preset release`
  （普通 pwsh 里直接跑 preset 会找不到 `cl`，因为 MSVC 的头/库路径由 `vcvars64` 注入）
- 必须 **零警告**。`/W4 /WX` 在 `CMakeLists.txt` 里是默认值；要临时看警告可 `-DTMV_WERROR=OFF`。
- 产物是**单个可执行文件** `build\tmv.exe`。
- 构建期**不联网**：不许加 `FetchContent`、`ExternalProject`、任何 `download`。
- 新增 `.cpp` 不用改 `CMakeLists.txt`（`file(GLOB_RECURSE ... CONFIGURE_DEPENDS)` 自动收）。
- 也可以不用 vcvars：`cmake --preset vs && cmake --build --preset vs`（产物 `build-vs\Release\tmv.exe`）。
  VS 2026 生成器是 **CMake ≥ 4.2** 才有的，本机 4.5.1 已支持；低于 4.2 会报
  `Could not create named generator Visual Studio 18 2026`。
- 想换编译器再自检一遍：`.\scripts\build.ps1 -Preset clang`（需要 Clang ≥ 22，产物 `build-clang\tmv.exe`）。
  同一份代码两套编译器都零警告，才算真的没靠 MSVC 的宽松活着。

---

## 2. 边界（红线）

允许：C++20 标准库；Win32 控制台 API；**WASAPI**（`IAudioClient` / `IAudioRenderClient`）；
线程与事件对象（`CreateEvent` / `WaitForSingleObject`）；QPC；
`third_party/` 里已带的四个解码库；自己写十几行 BMP 头。

禁止引入任何第三方库或框架：

| 类别 | 具体 |
| --- | --- |
| 音频框架 | miniaudio、PortAudio、XAudio2、DirectSound、SDL、BASS、SoLoud |
| 解码 / 重采样 | FFmpeg、libav*、libsamplerate、soxr |
| DSP / FFT | FFTW、kissfft、pffft、aubio、Essentia |
| 终端 / UI | ncurses、PDCurses、notcurses、FTXUI、Dear ImGui |
| 会替你做活的东西 | 任何现成的 FFT / 重采样 / 起音检测 / 节拍估计 / 色度分析 / 终端布局 / dithering |

另外：

- **不许创建窗口**，不许 GDI / Direct2D / Direct3D / OpenGL。控制台子系统程序就是控制台子系统程序。
- **不许用 WASAPI 的自动转换开关**（`AUTOCONVERTPCM` / `SRC_DEFAULT_QUALITY`）——重采样自己写。
- `third_party/` 里的文件**一个字都不要改**（要升级见 `third_party/README.md`），也不要把它们换成 submodule。

---

## 3. 分层契约

```
src/
├── core/types.h           Rgb / clamp / Smoother / 缓动 / 画幅上限 —— 已实现
├── audio/                 解码 + 无锁环形缓冲 + WASAPI 后端（事件驱动）
├── dsp/                   FFT / Hann / 重采样   ← 全部自己写
├── feature/               Frame（特征总线）、Analyzer
├── render/
│   ├── canvas.h           浮点 RGB 子格缓冲（cols*2 × rows*4）—— v2 的核心
│   ├── post.h             后处理（浮点域，量化之前）
│   ├── palette.h          ≤32 色 LUT + 4×4 Bayer + 时间抖动
│   ├── glyph.h            子格覆盖率 → 字母表项 + 双色抽取
│   ├── color.h            Oklab / 色深降级
│   └── terminal.h         Win32 控制台：差分 + 颜色状态机 + 一帧一次 WriteConsoleW
├── viz/                   四个视图 + VizState
├── tui/                   键位（ReadConsoleInputW）、HUD（≤3 行）
├── app/                   参数解析、run()、main()
└── vendor/                third_party 的唯一实现 TU
```

依赖方向（**单向，不许反向**）：

```
app → tui, viz, feature, audio, render, dsp, core
viz → feature(frame), render(canvas, glyph, palette, color), core
tui → render(glyph), feature(frame), core
feature → dsp, core
render → core
audio → core
```

几条**不许破**的约定：

1. **`render(const Frame&, VizState&, Canvas&)` 是纯函数**：不读时钟、不读音频、不读全局、
   不写静态变量。唯一可变状态是传进来的 `VizState`。状态推进以**帧**为单位。
2. **渲染层不碰音频**：波形、频谱、mel 都在 `Frame` 里（`scopeL/scopeR`、`spectrum`、`mel`）。
   要加新字段就加在 `feature/frame.h`，不要在 viz 里 include `audio/`。
3. **`Frame` 是纯数据**：定长数组 + 标量，别放 `std::vector`/`std::string`（实时路径零分配）。
4. **实时路径零分配零锁**：音频回调、`present()`、每帧渲染循环里不许 `new`/`malloc`/
   `std::string` 拼接/加锁/文件 IO/抛异常。需要缓冲就在构造时预分配、循环里复用。
5. **渲染流水线的顺序不许改**（SPEC §0）：

   ```
   Frame → Canvas(浮点子格) → Post(浮点域) → Palette 量化+抖动
         → Glyph 覆盖率选字母表项 + 双色抽取 → 差分 + 颜色状态机 → 一次 WriteConsoleW
   ```

   **禁止**先量化再画，**禁止**在字符格上做模糊。
6. **确定性**：同一输入 + 同一参数 → 逐字节相同输出。随机数只用于初始化；
   运行期每一次变化都必须能追溯到 `Frame` 里的某个字段（`viz/field.cpp` 的粒子系统尤其注意）。
   时间抖动只许用**帧序号**做相位，不许用墙钟。
7. **字形的几何来源必须是 SDF 覆盖率**（浮点），不许「先画成 1 像素再模糊」。

---

## 4. 里程碑与验收

按这个顺序做，每个里程碑都要能跑出东西再往下走。

| # | 内容 | 验收 |
| --- | --- | --- |
| M1 | CMake + 骨架 + `--help` | `.\scripts\build.ps1` 零警告；`.\build\tmv.exe --help` 正常 |
| M2 | 解码 wav/flac/mp3/ogg → `tmv probe` 输出 CSV | `python tools\make_test_wav.py t.wav && .\build\tmv.exe probe t.wav --fps 60 \| more` |
| M3 | FFT + mel + RMS/LUFS + 通量/onset | probe CSV 里 flux 在 kick 位置有尖峰 |
| M4 | BPM/beatPhase、chroma/key/chord、f0 | 对 `synth` 的鼓点+进行，probe 应报 ≈120 BPM / C 大调 |
| M5 | Win32 控制台 + Canvas + Glyph(half) + 差分重绘 + `tmv render` | `tmv render t.wav --at 5 --size 240x64 > f1.ansi` 两次输出 `cmp` 相同 |
| M6 | 四个视图 + HUD + 交叉淡入 + 颜色降级 | 四档 `--color` 都能看；改窗口大小不闪 |
| M7 | 调色板量化 + 抖动 + 后处理三项以上 + `--no-post` 对比 | 关掉后处理：结构还在，但明显廉价 |
| M8 | WASAPI 播放 + `--stats` | 240×64 下 p99 ≤ 16.7ms、underrun = 0；320×90@30 能跑并报数 |

**M5 之后每加一个视图 / 每改一次后处理，都要回来重跑 `render` 的逐字节一致性检查。**

---

## 5. 交付前自检

- [ ] `.\scripts\build.ps1` 零警告（`/W4 /WX`）
- [ ] `tmv render ... > a.ansi` 跑两次 `cmp` 一致（**关掉后处理也一样**）
- [ ] 四个视图在 truecolor / 256 / 16 / ascii 四档下都能看
- [ ] `--glyph half|quad|octant|braille|auto` 五档都不画成豆腐块；不支持的档自动降级并提示
- [ ] `--no-post` 前后对比：结构还在，但明显廉价（SPEC §7）
- [ ] 美术三条：截图外行测试 / 去色测试 / `--stats` 字形分布不是单一档 100%
- [ ] `--no-audio` 下可视化照常
- [ ] 损坏文件（`fsutil file createnew bad.wav 1000` 之后乱写）报错跳过，不崩
- [ ] Ctrl-C / 关窗口 / 改窗口大小 / `| more` 之后控制台恢复（原 mode、光标可见、退出 alt screen、光标归位）
- [ ] `--stats` 的真实数字填进 `README.md`（不许编），含有效像素数、字形分布、后处理开销
- [ ] `README.md` 有键位、视图说明、**导演阐述（每视图一段）**、**后处理调制矩阵**、一段真实 `--stats`、1–2 张 `capture` BMP
- [ ] 没有「看起来像那么回事」的假实现：写不了就报错，不要返回假数据

`src/` 里所有 `TODO(§x)` 注释都是给你的任务点，标记消失 = 那块做完了。