// 전압 평균과 잔량 히스테리시스를 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdio>

#include "../../src/core/battery_filter.h"

int main()
{
  // 처음에는 넣은 값까지의 평균
  MovingAverage<4> avg;
  assert(avg.add(4000) == 4000);
  assert(avg.add(4100) == 4050);

  // 창이 차면 가장 오래된 값을 뺀다
  avg.add(4100);
  avg.add(4100);
  assert(avg.add(4100) == 4100);

  // 튀는 값 하나는 평균에 조금만 반영된다
  assert(avg.add(4000) == 4075);

  // 초기화하면 새 값부터 다시 센다
  avg.reset();
  assert(avg.add(4900) == 4900);

  // 히스테리시스: 첫 값은 그대로, 1% 흔들림은 무시, 2% 이상이면 바꾼다
  LevelHysteresis level(2);
  assert(level.update(97) == 97);
  assert(level.update(98) == 97);
  assert(level.update(96) == 97);
  assert(level.update(95) == 95);
  assert(level.update(99) == 99);

  // 초기화하면 다음 값을 그대로 쓴다
  level.reset();
  assert(level.update(50) == 50);

  std::puts("battery_filter: 통과");
  return 0;
}
