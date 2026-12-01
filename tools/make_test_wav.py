#!/usr/bin/env python3
"""生成一段确定性的测试音频（wav），用来验证分析器/渲染器。

    python3 tools/make_test_wav.py out.wav [--seconds 30] [--rate 48000]

内容（对应 SPEC §6 的「标准答案」）：
  · 120 BPM 4/4：kick 每拍、snare 第 2/4 拍、hihat 每半拍
  · C–Am–F–G 四小节循环（正弦叠加 + 简单 ADSR）
  · 20Hz → 16kHz 对数扫频，每 8 小节一遍

只依赖标准库；不用 numpy，输出逐字节可复现。
"""

import argparse
import math
import struct
import wave

BPM = 120.0
CHORDS = [
    ("C",  [261.63, 329.63, 392.00]),
    ("Am", [220.00, 261.63, 329.63]),
    ("F",  [174.61, 220.00, 261.63]),
    ("G",  [196.00, 246.94, 293.66]),
]


def adsr(t, dur, attack=0.01, release=0.12):
    if t < attack:
        return t / attack
    if t > dur - release:
        return max(0.0, (dur - t) / release)
    return 1.0


def build(seconds, rate):
    frames = int(seconds * rate)
    beat = 60.0 / BPM
    bar = beat * 4
    buf = [0.0] * frames

    for i in range(frames):
        t = i / rate
        pos_in_bar = t % bar
        bar_index = int(t // bar)
        chord = CHORDS[bar_index % len(CHORDS)][1]

        # ── kick：每拍开头，频率下滑 + 指数衰减
        beat_phase = pos_in_bar % beat
        if beat_phase < 0.12:
            f = 120.0 * math.exp(-beat_phase * 40.0) + 45.0
            s = 0.9 * math.sin(2.0 * math.pi * f * beat_phase) * math.exp(-beat_phase * 30.0)
            buf[i] += s

        # ── snare：第 2、4 拍，噪声 + 短包络（用确定性的伪噪声）
        snare_pos = pos_in_bar - beat
        if 0.0 <= snare_pos < 0.10:
            n = ((i * 1103515245 + 12345) >> 8) & 0xFFFF
            noise = (n / 32768.0) - 1.0
            buf[i] += 0.45 * noise * math.exp(-snare_pos * 40.0)
        snare_pos = pos_in_bar - beat * 3
        if 0.0 <= snare_pos < 0.10:
            n = ((i * 1103515245 + 12345) >> 8) & 0xFFFF
            noise = (n / 32768.0) - 1.0
            buf[i] += 0.45 * noise * math.exp(-snare_pos * 40.0)

        # ── hihat：每半拍，短促高频
        hat_phase = pos_in_bar % (beat * 0.5)
        if hat_phase < 0.03:
            n = ((i * 22695477 + 1) >> 8) & 0xFFFF
            noise = (n / 32768.0) - 1.0
            buf[i] += 0.15 * noise * math.exp(-hat_phase * 200.0)

        # ── 和弦：一小节一个，正弦叠加 + ADSR
        env = adsr(pos_in_bar, bar, 0.02, 0.15)
        tone = sum(math.sin(2.0 * math.pi * f * t) for f in chord) / len(chord)
        buf[i] += 0.25 * tone * env

        # ── 扫频：每 8 小节（16 秒）一遍，20Hz → 16kHz 对数
        sweep_period = bar * 8
        sphase = (t % sweep_period) / sweep_period
        f0, f1 = 20.0, 16000.0
        f = f0 * (f1 / f0) ** sphase
        buf[i] += 0.12 * math.sin(2.0 * math.pi * f * t) * (0.5 + 0.5 * math.sin(2.0 * math.pi * 0.25 * t))

    # 归一化到 -1.5 dBFS 以内，再转 16 bit
    peak = max(1e-9, max(abs(x) for x in buf))
    gain = 10 ** (-1.5 / 20.0) / peak
    out = bytearray()
    for x in buf:
        v = int(max(-32768.0, min(32767.0, x * gain * 32767.0)))
        out += struct.pack("<hh", v, v)  # 左右相同 → 单声道内容、双声道容器
    return bytes(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out", type=str)
    ap.add_argument("--seconds", type=float, default=30.0)
    ap.add_argument("--rate", type=int, default=48000)
    args = ap.parse_args()

    data = build(args.seconds, args.rate)
    with wave.open(args.out, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(args.rate)
        w.writeframes(data)
    print(f"wrote {args.out}: {args.seconds:.1f}s @ {args.rate}Hz stereo, "
          f"{len(data)} bytes")


if __name__ == "__main__":
    main()