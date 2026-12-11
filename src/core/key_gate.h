#pragma once

#include <stddef.h>
#include <stdint.h>

// 키 큐의 판단 규칙. 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
// 규칙의 이유는 docs/Design.md 6.4절을 본다.
class KeyGate
{
  public:
    explicit KeyGate(uint32_t ttlMs) : m_ttlMs(ttlMs), m_bDiscard(false) {}

    static bool isEmptyReport(const uint8_t* report, size_t len)
    {
      for(size_t i = 0; i < len; i++)
      {
        if(report[i] != 0)
        {
          return false;
        }
      }
      return true;
    }

    // millis()가 넘어가도 뺄셈 결과는 경과 시간이다
    bool isExpired(uint32_t nowMs, uint32_t pushedMs) const
    {
      return nowMs - pushedMs > m_ttlMs;
    }

    // 큐를 비울 때 눌린 키가 있으면, 모두 뗄 때까지 입력을 버린다.
    // 일부만 보내면 다른 글자나 조합키가 입력될 수 있기 때문이다.
    void onPurged(bool bKeysHeld)
    {
      m_bDiscard = bKeysHeld;
    }

    bool shouldSend(const uint8_t* report, size_t len)
    {
      if(!m_bDiscard)
      {
        return true;
      }

      if(!isEmptyReport(report, len))
      {
        return false;
      }

      m_bDiscard = false;
      return true;
    }

    // 미디어 키는 뗌을 항상 보내 끼지 않게 한다. 다른 키가 눌려 있을 수 있어 버리는 상태는 풀지 않는다.
    bool shouldSendMedia(const uint8_t* media, size_t len) const
    {
      return !m_bDiscard || isEmptyReport(media, len);
    }

  private:
    uint32_t m_ttlMs;
    bool m_bDiscard;
};
