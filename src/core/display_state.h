#pragma once

#include <stdint.h>

// 화면을 켤지 상태에서 계산한다. 토글이 없어 켜짐과 꺼짐이 뒤집히지 않는다.
// 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
class DisplayState
{
  public:
    // 키보드가 없으면 연결 안내를 볼 수 있게 켠다
    static bool isOn(bool bAlwaysOn, bool bKeyboard, bool bConnected, uint32_t msSinceConnected, uint32_t offAfterMs)
    {
      return bAlwaysOn || !bKeyboard || !bConnected || msSinceConnected < offAfterMs;
    }
};
