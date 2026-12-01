你在一个 C++20 / Windows 控制台项目里实现四个可视化视图。仓库是从 tmv-template 复制的。

第一步：读 SPEC.md（需求原文）和 AGENTS.md（分层契约与构建门）。它们优先于你的偏好。

## 任务范围

src/viz/time.cpp、freq.cpp、pitch.cpp、event.cpp 各是一个空槽位（class ...View : public View），
现在都只有 TODO(§6)。请把四个 render() 实现出来。除此之外只允许改 README 的「导演阐述」段落。

四个视图各自负责的域：
- time  —— 时域：声音随时间的形状（波形、包络、瞬态、声场随时间的起伏）
- freq  —— 频域：能量在频率上的分布与变化
- pitch —— 音高域：音级、调性、和声、单音基频
- event —— 事件域：起音、节拍、乐句这类离散的「什么时候发生了什么」

**画什么、怎么动、怎么排版，完全由你决定。模板刻意没有预设任何构图，也不要去套现成作品的排布。**
你可以自由增加私有成员、辅助函数、内部结构体；只要不动模板给的流水线接口。

## 硬要求（全部来自 SPEC）

1. 每个视图至少有一个视觉量**不是响度**（相位、音高、调性、起音时刻、立体声宽度、频谱分布……），
   并在 README 的导演阐述里说明它为什么对音乐重要。
2. 四个视图的**构图骨架与运动骨架要一眼可分**。并排看如果像「同一个东西换了颜色/换了方向」，就是不达标。
3. 不许：彩虹色带；主要由整体响度驱动的柱状/块状图；与音频无关的装饰动画。
4. 静音时不许全黑、不许静止：要极慢、极暗的呼吸（由 rms 与低频能量驱动）。
5. 确定性：同一输入 + 同一参数 → 逐字节相同输出。随机数只用于初始化；
   运行期每一次变化都必须能追溯到 Frame 里的某个字段；时间抖动只用帧序号，不许用墙钟。
6. 实时路径零分配：缓冲在构造或首次 render 时按画幅分配，之后每帧复用（只有画幅变了才重分配）。
7. 画法：几何用**覆盖率**写进浮点 Canvas（plot / line / addLight，越界自动丢弃）；
   颜色一律从 paletteForView(下标) 的 LUT 里取；**不要**自己量化、不要自己挑字形、不要画字符。
8. 只画在传入的 Viewport 内（那是画框与 HUD 之外的可用矩形），尺寸变化时布局要能退化。
9. 位移/缩放用缓动（core/types.h 有 easeInOutCubic），状态按帧推进。
10. 切视图/seek 时 reset() 会被调用，历史里不许留残影。

## 交付

- 四个 .cpp 实现完，TODO(§6) 全部消失，每个视图有自己的状态与构图。
- README 里按 SPEC §6 的模板补四段导演阐述：冲击点 / 所在域 / 构图骨架 / 调色板 / 字母表档位 /
  视觉量 → Frame 字段映射表 / 非响度视觉量 / 后处理用哪几项。
- .\scripts\build.ps1 零警告（/W4 /WX）。

## 自检（必须真的跑过，别只声明）

  .\scripts\build.ps1
  python tools\make_test_wav.py t.wav
  .\build\tmv.exe capture t.wav --view time  --at 8 --out a.bmp
  .\build\tmv.exe capture t.wav --view freq  --at 8 --out b.bmp
  .\build\tmv.exe capture t.wav --view pitch --at 8 --out c.bmp
  .\build\tmv.exe capture t.wav --view event --at 8 --out d.bmp
  （四张并排看：构图与运动是否真的不同；再把其中一张转灰度，结构还读得懂吗）
  .\build\tmv.exe render t.wav --view freq --at 8 --size 240x64 > f1.ansi
  .\build\tmv.exe render t.wav --view freq --at 8 --size 240x64 > f2.ansi
  cmp f1.ansi f2.ansi      # 必须完全一致

## 不许

- 不许四个视图都用同一种几何（例如都做成满屏波形、都做成满屏频谱、都做成圆环）。
- 不许把「开了后处理 vs --no-post」的差别当成表现形式上的差别。
- 不许假实现、不许留空壳、不许把 TODO 改成注释就算做完。