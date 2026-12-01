# tmv — 终端音乐可视化器

在 Linux 终端里放歌，同时把声音画出来。

> **这是一个模板 / 骨架仓库**：构建系统、目录分层、类型契约、第三方解码库都已就位，
> 算法与渲染的实现留空（`src/` 里搜 `TODO(` 能看到全部任务点）。
> 需求原文见 [`SPEC.md`](SPEC.md)，实现约定见 [`AGENTS.md`](AGENTS.md)。

---

## 构建

```bash
# 依赖：g++ >= 13（C++20）、CMake >= 3.20、ALSA 或 PulseAudio 开发包
sudo apt install build-essential cmake ninja-build pkg-config libasound2-dev

./scripts/check-env.sh                      # 环境自检（只读，会告诉你缺什么）
cmake --preset release && cmake --build --preset release
./build/tmv --help
```

一条命令、一个产物：`build/tmv`。

可选：`-DTMV_AUDIO_BACKEND=pulse` 编出 PulseAudio 版本；
`-DTMV_WERROR=OFF` 临时允许警告通过（默认警告即错误）。

> 环境自检与构建验证都在 **WSL（Ubuntu 24.04）** 里跑；
> WSL 里必须先 `sudo apt install libasound2-dev`，否则只有无声版本能编译通过。

## 目录

```
CMakeLists.txt          一份构建文件，产出单个可执行文件
CMakePresets.json       release / debug（debug 带 ASan+UBSan）
SPEC.md                 需求原文（勿改）
AGENTS.md               分层契约、构建门、里程碑与验收
third_party/            dr_wav / dr_mp3 / dr_flac / stb_vorbis（随源码提交，构建离线）
src/
├── core/               基础类型、Smoother
├── audio/              解码、无锁环形缓冲、ALSA/Pulse 后端
├── dsp/                FFT、Hann
├── feature/            Frame（特征总线）、Analyzer
├── render/             Canvas（▀▄ 半块子像素）、颜色（Oklab）、终端
├── viz/                scope / waterfall / chroma / field + VizState
├── tui/                键位、HUD
├── app/                参数解析、run()、main()
└── vendor/             第三方单头库的唯一实现 TU
scripts/check-env.sh    构建环境自检
tools/make_test_wav.py  生成确定性测试音频（120BPM + C–Am–F–G + 扫频）
```

## 用法

```
tmv [play] <文件或目录>     播放 + 实时可视化（目录默认递归）
tmv probe  <文件> --fps 60  把每帧特征导成 CSV
tmv render <文件> --view waterfall --at 12.5 --size 160x50 > frame.ansi
tmv synth                   程序内合成测试音频（不落盘）
```

选项：`--no-audio`、`--stats`、`--color truecolor|256|16|ascii`、`--no-recursive`。
详见 `./build/tmv --help`。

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

| 视图 | 信号域 | 说明 |
| --- | --- | --- |
| `scope` | 时域 | 触发式示波器 + 立体声矢量示波器 |
| `waterfall` | 频域 | 滚动瀑布声谱，对数频率 + 峰值保持包络 |
| `chroma` | 音高域 | 12 半音圆环，中心显示调性与和弦 |
| `field` | 事件域 | onset 驱动的粒子系统，低频驱动背景呼吸 |

切换视图有 200–300ms 交叉淡入。

## 性能

<!-- TODO(交付时填): 在你自己的机器上跑 ./build/tmv <某个文件> --stats，把真实输出贴在这里。
     目标（160×50 / truecolor / 60fps）：p99 ≤ 16.7ms、CPU ≤ 25% 单核、underrun = 0、音画延迟 ≤ 30ms。
     不许编数字。 -->

```
（尚未测量 —— 实现完成后填入真实 --stats 输出）
```

## 快照

<!-- TODO(交付时填): ./build/tmv render <文件> --view scope --at 5 --size 100x30 > frame.ansi
     然后把那段 ANSI 作为代码块贴进来（或附上文件）。 -->

## 依赖

| 依赖 | 用途 | 来源 |
| --- | --- | --- |
| C++20 标准库 | 全部 | 系统 |
| libasound（ALSA）或 libpulse | 音频输出，二选一 | 系统包 `libasound2-dev` / `libpulse-dev` |
| termios / ioctl / ANSI | 终端控制 | 系统 |
| dr_wav / dr_mp3 / dr_flac / stb_vorbis | wav/mp3/flac/ogg 解码 | 已随源码提交在 `third_party/` |

不使用任何 FFT、DSP、音频框架、TUI 库 —— 那些都是本项目自己实现的部分。