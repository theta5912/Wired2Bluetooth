#pragma once

#include <stdint.h>

// 대기 단계의 판단 규칙. 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
class StandbyPolicy
{
  public:
    enum WakeCause
    {
      WAKE_KEY = 1,
      WAKE_BUTTON = 2,
      WAKE_TIMER = 3
    };

    // 구성 디스크립터의 remote wakeup 비트를 본다.
    // 허브 뒤 키보드는 허브까지 깨우기를 켜야 하는데 시험할 장비가 없어 대기를 쓰지 않는다
    static bool supportsKeyWake(uint8_t bmAttributes, uint8_t usbAddress)
    {
      const uint8_t ATTR_REMOTE_WAKEUP = 0x20;
      const uint8_t ADDRESS_PARENT_MASK = 0x38;

      bool bRemoteWakeup = (bmAttributes & ATTR_REMOTE_WAKEUP) != 0;
      bool bBehindHub = (usbAddress & ADDRESS_PARENT_MASK) != 0;
      return bRemoteWakeup && !bBehindHub;
    }

    static WakeCause causeFromWake(bool bTimer, bool bKeyboardSignal)
    {
      if(bTimer)
      {
        return WAKE_TIMER;
      }
      return bKeyboardSignal ? WAKE_KEY : WAKE_BUTTON;
    }

    // 깨어난 뒤 마지막 입력을 얼마 전으로 칠지 돌려준다.
    // 키보드 신호로 깨어났는데 입력이 없으면 가짜 깨우기로 보고 noInputMs 뒤 다시 대기한다
    static uint32_t inputAgeAfterWake(WakeCause cause, uint32_t idleLimitMs, uint32_t noInputMs)
    {
      if(cause != WAKE_KEY || idleLimitMs <= noInputMs)
      {
        return 0;
      }
      return idleLimitMs - noInputMs;
    }
};
