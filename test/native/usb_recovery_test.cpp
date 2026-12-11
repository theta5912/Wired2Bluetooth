// USB 오류 재시도 규칙을 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdint>
#include <cstdio>

#include "../../src/core/usb_recovery.h"

static void testWaitsBeforeRetry()
{
  UsbRecovery recovery(2000, 3);
  assert(!recovery.shouldRetry(true, 1000));
  assert(!recovery.shouldRetry(true, 2999));
  assert(recovery.shouldRetry(true, 3000));
  assert(recovery.attempts() == 1);
}

static void testShortErrorDoesNotRetry()
{
  UsbRecovery recovery(2000, 3);
  assert(!recovery.shouldRetry(true, 0));
  assert(!recovery.shouldRetry(false, 1000));
  // 오류가 다시 나면 시간을 처음부터 잰다
  assert(!recovery.shouldRetry(true, 1500));
  assert(!recovery.shouldRetry(true, 3000));
  assert(recovery.shouldRetry(true, 3500));
}

static void testStopsAfterMaxAttempts()
{
  UsbRecovery recovery(100, 2);
  uint32_t now = 0;
  int retries = 0;
  for(int i = 0; i < 50; i++)
  {
    if(recovery.shouldRetry(true, now))
    {
      retries++;
    }
    now += 60;
  }
  assert(retries == 2);
  recovery.reset();
  assert(!recovery.shouldRetry(true, now));
  assert(recovery.shouldRetry(true, now + 100));
}

static void testMillisWrap()
{
  UsbRecovery recovery(2000, 3);
  assert(!recovery.shouldRetry(true, 0xFFFFFF00u));
  assert(!recovery.shouldRetry(true, 100));
  assert(recovery.shouldRetry(true, 0xFFFFFF00u + 2000));
}

int main()
{
  testWaitsBeforeRetry();
  testShortErrorDoesNotRetry();
  testStopsAfterMaxAttempts();
  testMillisWrap();
  std::puts("usb_recovery: 통과");
  return 0;
}
