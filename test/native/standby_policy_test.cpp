// 대기 판단 규칙을 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdint>
#include <cstdio>

#include "../../src/core/standby_policy.h"

static void testSupportsKeyWake()
{
  // 시제품에서 확인한 값: PD-KB300은 직접 연결, PD-KB400B는 허브 뒤
  assert(StandbyPolicy::supportsKeyWake(0xA0, 1));
  assert(!StandbyPolicy::supportsKeyWake(0x80, 9));
  assert(!StandbyPolicy::supportsKeyWake(0x80, 1));
  assert(!StandbyPolicy::supportsKeyWake(0xA0, 9));
}

static void testCauseFromWake()
{
  assert(StandbyPolicy::causeFromWake(true, false) == StandbyPolicy::WAKE_TIMER);
  assert(StandbyPolicy::causeFromWake(true, true) == StandbyPolicy::WAKE_TIMER);
  assert(StandbyPolicy::causeFromWake(false, true) == StandbyPolicy::WAKE_KEY);
  assert(StandbyPolicy::causeFromWake(false, false) == StandbyPolicy::WAKE_BUTTON);
}

static void testInputAgeAfterWake()
{
  assert(StandbyPolicy::inputAgeAfterWake(StandbyPolicy::WAKE_KEY, 1800000, 60000) == 1740000);
  assert(StandbyPolicy::inputAgeAfterWake(StandbyPolicy::WAKE_BUTTON, 1800000, 60000) == 0);
  assert(StandbyPolicy::inputAgeAfterWake(StandbyPolicy::WAKE_TIMER, 1800000, 60000) == 0);
  // 시험 빌드처럼 무입력 시간이 짧아도 곧바로 다시 잠들지 않는다
  assert(StandbyPolicy::inputAgeAfterWake(StandbyPolicy::WAKE_KEY, 60000, 60000) == 0);
}

int main()
{
  testSupportsKeyWake();
  testCauseFromWake();
  testInputAgeAfterWake();
  std::puts("standby_policy: 통과");
  return 0;
}
