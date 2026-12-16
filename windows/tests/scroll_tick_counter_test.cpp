// 独立纯算法自测：F0 滚动计数——一次连续手势只计 1 次（与距离无关）。
// 编译：clang++ -std=c++17 -I ../src/client/core scroll_tick_counter_test.cpp -o /tmp/st_test
// 或直接运行 windows/tests/run_tests.sh。
#include "scroll_tick_counter.h"

#include <cstdint>
#include <cstdio>
#include <limits>

using niuma::client::core::ScrollTickCounter;

static int g_fail = 0;
static int g_checks = 0;
#define CHECK(cond)                                                       \
  do {                                                                    \
    ++g_checks;                                                           \
    if (!(cond)) {                                                        \
      std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
      ++g_fail;                                                           \
    }                                                                     \
  } while (0)

int main() {
  // --- 常量 ---
  CHECK(ScrollTickCounter::kWheelDelta == 120);
  CHECK(ScrollTickCounter::kMaxTicksPerEvent == 1);
  CHECK(ScrollTickCounter::kMaxTicksPerGesture == 1);
  CHECK(ScrollTickCounter::kIdleGestureGapMs == 350);

  // --- 一条事件开启手势并计 1；同手势内后续事件不再计 ---
  {
    ScrollTickCounter counter;
    CHECK(!counter.active());
    CHECK(counter.Consume(120, true) == 1);
    CHECK(counter.active());
    CHECK(counter.counted());
    CHECK(counter.Consume(120, false) == 0);
    CHECK(counter.Consume(240, false) == 0);
    CHECK(counter.Consume(480, false) == 0);
    CHECK(counter.gesture_ticks() == 1);
  }

  // --- 与距离无关：超大/超小增量同样只计 1 ---
  {
    ScrollTickCounter counter;
    CHECK(counter.Consume(1, true) == 1);
    CHECK(counter.Consume(0, false) == 0);
    ScrollTickCounter big;
    CHECK(big.Consume(std::numeric_limits<int>::max(), true) == 1);
  }

  // --- 新手势（手指重新落下/空闲超时）重新计 1 ---
  {
    ScrollTickCounter counter;
    CHECK(counter.Consume(120, true) == 1);
    CHECK(counter.Consume(120, false) == 0);
    CHECK(counter.Consume(120, true) == 1);   // 新手势
    CHECK(counter.Consume(120, false) == 0);
    counter.BeginGesture();
    CHECK(counter.Consume(120, false) == 1);  // 显式开始新手势
    CHECK(counter.Consume(120, false) == 0);
  }

  // --- 零增量事件不消耗本次手势的唯一计数 ---
  {
    ScrollTickCounter counter;
    CHECK(counter.Consume(0, true) == 0);
    CHECK(!counter.counted());
    CHECK(counter.Consume(120, false) == 1);
    CHECK(counter.Consume(0, false) == 0);
    CHECK(counter.gesture_ticks() == 1);
  }

  // --- 一次触控板式的长手势：几十条小事件只计 1 ---
  {
    ScrollTickCounter counter;
    int total = 0;
    for (int i = 0; i < 200; ++i) total += counter.Consume(3, i == 0);
    CHECK(total == 1);
    CHECK(counter.gesture_ticks() == 1);
  }

  // --- 空闲判定辅助（Windows 无 scrollPhase 时的边界近似）---
  CHECK(!ScrollTickCounter::IdleGapExceeded(1000, 1350));  // 恰好 350ms：同一手势
  CHECK(ScrollTickCounter::IdleGapExceeded(1000, 1351));
  CHECK(ScrollTickCounter::IdleGapExceeded(0, 351));
  CHECK(!ScrollTickCounter::IdleGapExceeded(1000, 1000));
  CHECK(!ScrollTickCounter::IdleGapExceeded(1000, 999));  // 时钟回退：不开启新手势

  // --- 返回值始终是 0 或 1 ---
  {
    for (int delta = -2000; delta <= 2000; delta += 7) {
      ScrollTickCounter counter;
      const int first = counter.Consume(delta, true);
      CHECK(first >= 0 && first <= 1);
      CHECK(counter.Consume(delta, false) == 0);
    }
  }

  if (g_fail == 0) std::printf("scroll_tick_counter_test: OK (%d checks)\n", g_checks);
  else std::printf("scroll_tick_counter_test: %d FAILURES (%d checks)\n", g_fail, g_checks);
  return g_fail == 0 ? 0 : 1;
}
