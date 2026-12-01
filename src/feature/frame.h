#pragma once
//
// §5 特征总线：所有分析结果汇成这一个 Frame，渲染层只读它，不碰音频。
//
// 设计约束（别改坏）：
//   · Frame 是 POD 风格的纯数据，只含定长数组与标量——实时路径上零分配。
//   · 渲染器是纯函数 View::render(const Frame&, Canvas&, const Viewport&)：
//     它需要的一切时域/频域数据都必须已经装进 Frame，所以波形与频谱也在这里。
//   · 所有「可视量」是已经过 attack/release 平滑后的值；原始值放在 *_raw 字段里
//     供分析器自己用（例如节拍跟踪要的是未平滑的通量）。
//
#include <array>
#include <cstdint>

#include "core/types.h"

namespace tmv {

inline constexpr int kFftSize = 2048;             // 帧长 1024 或 2048（§5）
inline constexpr int kNumBins = kFftSize / 2 + 1; // 1025，含 DC 与 Nyquist
inline constexpr int kMaxMelBands = 48;           // §5：24–48 带
inline constexpr int kScopePoints = 1024;         // 传给 scope 的时域窗口长度（§6）

// 12 个半音
inline constexpr int kPitchClasses = 12;

enum class Key : uint8_t {
  C = 0, Cs, D, Ds, E, F, Fs, G, Gs, A, As, B,
  Unknown = 255,
};

// 返回 "C"、"C#"…；Unknown 返回 "?"
[[nodiscard]] const char* keyName(Key k) noexcept;

struct Chord {
  int root{-1};       // 0..11（C=0）；-1 = 未识别
  bool minor{false};
  // 返回 "C"、"Am"、"?"…；写进静态缓冲区之外的调用方请自行拼接
  [[nodiscard]] const char* name() const noexcept;
};

// ---------------------------------------------------------------------------
// 一帧完整特征
// ---------------------------------------------------------------------------
struct Frame {
  // ── 时间基准（确定性回放靠它，不靠墙钟，§5）
  uint64_t index{0};      // 从文件/合成起点算的帧序号
  double timeSec{0.0};    // 该帧对应的播放时刻

  // ── 时域（§6 scope / 矢量示波器）
  // 已按触发点对齐的窗口，渲染器画的时候直接照搬即可
  std::array<float, kScopePoints> scopeL{};
  std::array<float, kScopePoints> scopeR{};
  float corrLR{0.0f};     // L/R 相关系数 -1..1（单声道恒为 1）
  float peakL{0.0f};      // 0..1，含 attack/release 的显示值
  float peakR{0.0f};

  // ── 频域（§6 waterfall）
  std::array<float, kNumBins> spectrum{};   // 0..1 归一化的幅度谱（dB 压缩后）
  std::array<float, kMaxMelBands> mel{};    // 0..1 归一化的 mel 带能量
  int melBands{0};                          // 实际使用的带数（24–48）

  // ── 事件与节拍（§6 field / §7 后处理调制）
  float flux{0.0f};            // 频谱通量，已平滑
  float fluxRaw{0.0f};         // 未平滑，给节拍/起音跟踪用
  float onsetStrength{0.0f};   // 起音强度 0..1
  bool onset{false};           // 本帧是否发生起音事件
  float bpm{0.0f};             // 60–200
  float beatPhase{0.0f};       // 0..1，每拍绕一圈
  float lowEnergy{0.0f};       // 20–200 Hz 归一化能量（背景呼吸）

  // ── 音高域（§6 chroma）
  std::array<float, kPitchClasses> chroma{};
  Key key{Key::Unknown};
  Chord chord{};

  // ── 单音基频
  float f0{0.0f};              // Hz，0 = 无
  float f0Confidence{0.0f};    // 0..1

  // ── 响度
  float rms{0.0f};             // 0..1 线性
  float lufs{0.0f};            // 近似 LUFS（负值，-70..0）
};

}  // namespace tmv