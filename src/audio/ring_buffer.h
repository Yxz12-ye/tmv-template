#pragma once
//
// §4 无锁环形缓冲：解码线程写、音频回调读（单生产者单消费者）。
//
// 硬约束：
//   · 回调里不加锁、不 malloc、不做文件 IO、不抛异常
//   · 容量是 2 的幂，用位掩码取模
//   · 读写索引各自独占缓存行（避免 false sharing）
//
// 这里只声明接口与内存序约定，实现留给自己写。
//
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace tmv {

template <typename T>
class SpscRing {
 public:
  explicit SpscRing(std::size_t capacityPow2);
  ~SpscRing();

  SpscRing(const SpscRing&) = delete;
  SpscRing& operator=(const SpscRing&) = delete;

  [[nodiscard]] std::size_t capacity() const noexcept { return mask_ + 1; }
  [[nodiscard]] std::size_t readable() const noexcept;

  // 生产者：写入最多 n 个元素，返回实际写入数（不会阻塞）
  std::size_t write(const T* src, std::size_t n) noexcept;

  // 消费者：读取最多 n 个元素，返回实际读取数（不会阻塞）
  std::size_t read(T* dst, std::size_t n) noexcept;

  // 消费者：只丢弃 n 个元素（切歌 / seek 时清空积压）
  std::size_t discard(std::size_t n) noexcept;

  void clear() noexcept;

 private:
  static constexpr std::size_t kCacheLine = 64;
  std::vector<T> buf_{};
  std::size_t mask_{0};
  // TODO(§4): 下面两个索引要各自独占缓存行（alignas(kCacheLine)）
  alignas(kCacheLine) std::atomic<std::size_t> writePos_{0};
  alignas(kCacheLine) std::atomic<std::size_t> readPos_{0};
};

}  // namespace tmv