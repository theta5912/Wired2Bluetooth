// 스위치 안정 판단을 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdint>
#include <cstdio>

#include "../../src/core/switch_debounce.h"

static const uint32_t STABLE = 50;

int main()
{
  // 처음 값은 그대로 안정 값이다
  SwitchDebounce sw(STABLE, false);
  assert(!sw.update(false, 0));

  // 바뀐 값이 정해진 시간 동안 이어져야 바뀐다
  assert(!sw.update(true, 10));
  assert(!sw.update(true, 59));
  assert(sw.update(true, 60));

  // 짧게 튄 값은 무시한다
  assert(sw.update(false, 70));
  assert(sw.update(true, 80));
  assert(sw.update(true, 200));

  // 튀다가 다시 시작하면 그때부터 센다
  assert(sw.update(false, 210));
  assert(sw.update(true, 230));
  assert(sw.update(false, 240));
  assert(sw.update(false, 289));
  assert(!sw.update(false, 290));

  // millis()가 한 바퀴 돌아도 뺄셈으로 센다
  SwitchDebounce wrap(STABLE, false);
  wrap.update(false, 0xFFFFFFF0u);
  assert(!wrap.update(true, 0xFFFFFFF0u));
  assert(wrap.update(true, 0x00000030u));

  std::puts("switch_debounce: 통과");
  return 0;
}
