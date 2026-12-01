#pragma once
//
// SPEC §7：统一后处理阶段，作用在**浮点子格 RGB 缓冲**上，位于量化之前。
//
// 硬要求：
//   · 至少三项效果（候选：泛光 / 拖影 / 色散 / 扫描线 / 暗角 / 镜头晃动 / 颗粒）
//   · 每一项都必须被音频特征调制，不许是恒定滤镜
//   · 拖影历史每帧全量更新，seek / 切视图 / 切歌时清零
//   · 不许把画面糊成一片：--no-post 对比时「结构还在，但明显廉价」
//
// 调制矩阵（实现就在 derive() 里，README 里要抄一份）：
//
//   效果        调制字段           曲线
//   泛光        onsetStrength      attack 快 / release 慢
//   色散        L/R 相关系数        相关性低 → 色散大
//   拖影衰减    bpm                60bpm 长拖影 / 180bpm 短拖影
//   暗角        lufs               安静时暗角重
//   镜头晃动    beatPhase          每拍一次微冲，幅度由 onsetStrength
//   颗粒        flux               静音时近似为零
//
#include <cstdint>
#include <vector>

#include "core/types.h"
#include "feature/frame.h"
#include "render/canvas.h"

namespace tmv {

// 一帧的后处理参数（全部由 Frame 推导，不会有「恒定滤镜」）
struct PostParams {
  float bloom{0.0f};        // 0..1  泛光强度
  float bloomRadius{0.0f};  // 子格单位
  float aberration{0.0f};   // 0..1  色散量（R/B 通道横向错位）
  float trailDecay{0.0f};   // 0..1  拖影衰减（越小拖得越长）
  float vignette{0.0f};     // 0..1  暗角
  float scanline{0.0f};     // 0..1  扫描线
  float grain{0.0f};        // 0..1  胶片颗粒
  float shakeSubX{0.0f};    // 子格单位的镜头晃动
  float shakeSubY{0.0f};
};

class PostStage {
 public:
  void resize(int cols, int rows);

  // seek / 切视图 / 切歌：清空拖影历史与平滑器（SPEC §4「不留旧状态残影」）
  void reset() noexcept;

  // Frame → PostParams（调制矩阵；平滑器在这里按帧推进，所以确定性成立）
  void derive(const Frame& frame, PostParams& out) noexcept;

  // 在浮点缓冲上做后处理。frameIndex 只用于颗粒/抖动的相位，与帧序号绑定。
  void apply(const PostParams& params, Canvas& canvas, std::uint64_t frameIndex) noexcept;

 private:
  // 拖影历史：每帧全量更新（rgb 三通道，子格分辨率）
  std::vector<float> trail_;
  int cols_{0};
  int rows_{0};
  bool trailValid_{false};

  // 调制用的平滑器：attack 快、release 慢
  Smoother bloom_{};
  Smoother flux_{};
  Smoother lufs_{};
  Smoother corr_{};
  bool smoothersReady_{false};
};

}  // namespace tmv