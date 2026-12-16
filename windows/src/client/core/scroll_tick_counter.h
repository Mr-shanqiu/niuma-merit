#pragma once

// F0 · 滚动计数（Windows 纯逻辑层，无 Win32 依赖）。
//
// 与 macOS 的 ScrollTickCounter 同一语义（2026-12 用户定稿）：
//   - 一次连续手势只计 1 次功德，与滚动距离/事件条数/惯性无关；
//   - 手势边界由调用方判定（Windows 无 scrollPhase）：手指重新落下、空闲
//     超过 kIdleGestureGapMs(350ms)、监听器重启时传 new_gesture=true；
//   - 零增量事件不消耗本次手势的唯一计数。
//
// 本层不做 I/O、不读时钟、不调用平台 API。
//
// 契约：CONTRACT_096 §2（计数为 uint64）。

#include <cstdint>

namespace niuma {
namespace client {
namespace core {

class ScrollTickCounter {
 public:
  // WHEEL_DELTA 保留为兼容常量；计数已与距离无关（见 Consume）。
  static constexpr int kWheelDelta = 120;
  // 与 macOS 同步（2026-12-11/16 用户定）：一次连续手势只计 1 次功德。
  static constexpr int kMaxTicksPerEvent = 1;
  static constexpr int kMaxTicksPerGesture = 1;
  // 与 macOS kIdleGestureGap(0.35s) 对齐：调用方用它判定「空闲即新手势」。
  static constexpr std::uint64_t kIdleGestureGapMs = 350;

  // 调用方判定新手势时使用；now < last 视为时钟回退，不开启新手势。
  static bool IdleGapExceeded(std::uint64_t last_ms, std::uint64_t now_ms) noexcept {
    return now_ms >= last_ms && now_ms - last_ms > kIdleGestureGapMs;
  }

  // 显式开始一次新手势。
  void BeginGesture() noexcept { active_ = true; counted_ = false; }

  // wheel_delta：WM_MOUSEWHEEL / WM_MOUSEHWHEEL 的带符号增量。
  // 一次连续手势（同一手势内多条事件，含触控板惯性）只计 1 次；与距离无关。
  // 返回本次事件应增加的功德数（0 或 1）。
  int Consume(int wheel_delta, bool new_gesture) noexcept {
    if (wheel_delta == 0) return 0;   // 空事件不消耗本次手势的唯一计数
    if (new_gesture || !active_) BeginGesture();
    if (counted_) return 0;
    counted_ = true;
    return 1;
  }

  bool active() const noexcept { return active_; }
  bool counted() const noexcept { return counted_; }
  int gesture_ticks() const noexcept { return counted_ ? 1 : 0; }
  std::uint64_t residue() const noexcept { return 0; }

 private:
  bool active_ = false;    // 首条事件自动开启手势
  bool counted_ = false;   // 本次手势是否已计过 1
};

}  // namespace core
}  // namespace client
}  // namespace niuma
