#pragma once

#include <stdint.h>

// 스위치 입력이 일정 시간 같은 값을 유지해야 바뀐 것으로 본다. 접점이 튀거나 잡음이 들어와도 끄지 않게 한다.
// 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
class SwitchDebounce
{
  public:
    SwitchDebounce(uint32_t stableMs, bool initialLevel)
      : m_stableMs(stableMs), m_stable(initialLevel), m_candidate(initialLevel), m_candidateSinceMs(0), m_bStarted(false)
    {
    }

    // 지금 읽은 값을 넣고, 안정된 값을 돌려준다
    bool update(bool level, uint32_t nowMs)
    {
      if(!m_bStarted || level != m_candidate)
      {
        m_bStarted = true;
        m_candidate = level;
        m_candidateSinceMs = nowMs;
      }

      if(m_candidate != m_stable && nowMs - m_candidateSinceMs >= m_stableMs)
      {
        m_stable = m_candidate;
      }
      return m_stable;
    }

    bool stable() const
    {
      return m_stable;
    }

  private:
    uint32_t m_stableMs;
    bool m_stable;
    bool m_candidate;
    uint32_t m_candidateSinceMs;
    bool m_bStarted;
};
