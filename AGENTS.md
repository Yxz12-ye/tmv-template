# AGENTS.md — 给实现者（你）的工作约定

需求原文在 **`SPEC.md`**（逐字复制，别改）。本文件只讲「怎么在这个仓库里干活」：
边界、构建门、分层契约、验收方式。两者冲突时以 `SPEC.md` 为准。

---

## 0. 先做环境自检

```bash
./scripts/check-env.sh          # 只读，打印每个依赖的 OK / MISS / WARN
```

已验证的环境（WSL Ubuntu 24.04）：g++ 13.3、CMake 3.28、ninja 1.11、pkg-config 1.8。
**音频开发包需要装**（否则只能编译出无声版本）：

```bash
sudo apt install libasound2-dev        # 或者 libpulse-dev，二选一
```

---

## 1. 构建门（每次改完都要过）

```bash
cmake --preset release && cmake --build --preset release
```

- 必须 **零警告**。`TMV_WERROR=ON` 是默认值，警告即失败；要临时看警告可 `-DTMV_WERROR=OFF`。
- 产物是**单个可执行文件** `build/tmv`。
- 构建期**不联网**：不许加 `FetchContent`、`ExternalProject`、`find_package` 去网上下载东西。
- 新增 `.cpp` 不用改 `CMakeLists.txt`（`file(GLOB_RECURSE ... CONFIGURE_DEPENDS)` 自动收）。

---

## 2. 边界（红线）

允许：C++20 标准库；`libasound` 或 `libpulse`（**二选一**，直接对接）；
termios / ioctl / ANSI 转义；`third_party/` 里已带的四个解码库。

禁止引入任何第三方库，尤其是：

| 类别 | 具体 |
| --- | --- |
| FFT | FFTW、kissfft、pffft、muFFT、Intel IPP… |
| DSP | aubio、libsamplerate、soxr、rubberband、Essentia… |
| 音频/终端框架 | SDL、PortAudio、miniaudio、ncurses、notcurses、FTXUI、termbox… |
| 会替你做活的东西 | 任何现成的 FFT / 重采样 / 起音检测 / 节拍估计 / 色度分析 / 终端布局 |

`third_party/` 里的文件**一个字都不要改**（要升级见 `third_party/README.md`）。
也不要把它们换成 submodule。

---

## 3. 分层契约（已经搭好骨架，照着填）

```
src/
├── core/types.h        Rgb / clamp / Smoother（attack 快 release 慢）—— 已实现
├── audio/              解码 + 无锁环形缓冲 + ALSA/Pulse 后端
├── dsp/                FFT、Hann、重采样   ← 全部自己写
├── feature/            Frame（特征总线）、Analyzer
├── render/             Canvas（2× 子像素）、颜色、终端
├── viz/                四个视图 + VizState
├── tui/                键位解码、HUD
├── app/                参数解析、run()、main()
└── vendor/             third_party 的唯一实现 TU
```

依赖方向（**单向，不许反向**）：

```
app → tui, viz, feature, audio, render, dsp, core
viz → feature(frame), render(canvas, color), core
feature → dsp, core
render → core
audio → core
```

几条**不许破**的约定：

1. **`render(const Frame&, VizState&, Canvas&)` 是纯函数**：不读时钟、不读音频、不读全局、
   不写静态变量。唯一可变状态是传进来的 `VizState`。状态推进以**帧**为单位。
2. **渲染层不碰音频**：它需要的波形、频谱都已在 `Frame` 里（`scopeL/scopeR`、`spectrum`）。
   要加新字段就加在 `feature/frame.h`，不要在 viz 里 include `audio/`。
3. **`Frame` 是纯数据**：定长数组 + 标量，别放 `std::vector`/`std::string`（实时路径零分配）。
4. **实时路径零分配零锁**：音频回调、`present()`、每帧渲染循环里不许 `new`/`malloc`/`std::string` 拼接/
   加锁/文件 IO/抛异常。需要缓冲就在构造时预分配、循环里复用。
5. **确定性**：同一输入 + 同一参数 → 逐字节相同输出。随机数只用来自初始化；
   运行期每一次变化都必须能追溯到 `Frame` 里的某个字段（`viz/field.cpp` 的粒子系统尤其注意）。

---

## 4. 里程碑与验收

按这个顺序做，每个里程碑都要能跑出东西再往下走。

| # | 内容 | 验收 |
| --- | --- | --- |
| M1 | CMake + 骨架 + `--help` | `cmake --preset release && cmake --build --preset release` 零警告；`./build/tmv --help` 正常 |
| M2 | 解码 wav/flac/mp3/ogg → `tmv probe` 输出 CSV | `python3 tools/make_test_wav.py /tmp/t.wav && ./build/tmv probe /tmp/t.wav --fps 60 \| head` |
| M3 | FFT + mel + RMS/LUFS + 通量/onset | probe CSV 里 flux 在 kick 位置有尖峰 |
| M4 | BPM/beatPhase、chroma/key/chord、f0 | 对 `synth` 的鼓点+进行，probe 应报 ≈120 BPM / C 大调 |
| M5 | Canvas + Terminal 差分重绘 + `tmv render` | `tmv render /tmp/t.wav --at 5 --size 160x50 > f1.ansi` 两次输出 `cmp` 相同 |
| M6 | 四个视图 + HUD + 交叉淡入 + 颜色降级 | 四档 `--color` 都能看；`SIGWINCH` 不闪 |
| M7 | 播放线程 + ALSA/Pulse + `--stats` | 160×50 下 p99 ≤ 16.7ms、underrun = 0 |

**M5 之后每加一个视图，都要回来重跑一次 `render` 的逐字节一致性检查。**

---

## 5. 交付前自检

- [ ] `cmake --preset release && cmake --build --preset release` 零警告（`TMV_WERROR=ON`）
- [ ] `tmv render ... > a.ansi` 跑两次 `cmp a.ansi b.ansi` 一致
- [ ] 四个视图在 truecolor / 256 / 16 / ascii 四档下都能看
- [ ] `--no-audio` 下可视化照常
- [ ] 损坏文件（`head -c 1000 /dev/urandom > bad.wav`）报错跳过，不崩
- [ ] Ctrl-C / Ctrl-Z / `| head -1` 之后终端恢复（raw off、光标显示、退出 alt screen）
- [ ] `--stats` 的真实数字填进 `README.md`（不许编）
- [ ] `README.md` 里有键位、视图说明、依赖说明、一段真实 `--stats`、一张 ANSI 快照
- [ ] 没有「看起来像那么回事」的假实现：写不了就报错，不要返回假数据

`src/` 里所有 `TODO(§x)` 注释都是给你的任务点，标记消失 = 那块做完了。