#pragma once

#include <stddef.h>
#include <stdint.h>

// 전압(mV)으로 잔량(%)을 구한다. 표의 두 점 사이는 직선으로 잇는다.
// 표는 전압이 높은 점부터 낮은 점 순서다. 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
class BatteryCurve
{
  public:
    static int level(int millivolts, const int* pMillivolts, const int* pPercents, size_t count)
    {
      if(count == 0)
      {
        return 0;
      }
      if(millivolts >= pMillivolts[0])
      {
        return pPercents[0];
      }
      for(size_t i = 1; i < count; i++)
      {
        if(millivolts >= pMillivolts[i])
        {
          int span = pMillivolts[i - 1] - pMillivolts[i];
          int offset = millivolts - pMillivolts[i];
          return pPercents[i] + (pPercents[i - 1] - pPercents[i]) * offset / span;
        }
      }
      return pPercents[count - 1];
    }
};
