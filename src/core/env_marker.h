#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// 받은 펌웨어 안에서 빌드 환경 표시 "W2B_ENV:<이름>;"를 찾아 기대한 이름과 비교한다.
// 칩이 같아 칩 검사로는 ttgo-internal과 ttgo-external을 구분할 수 없기 때문이다.
// 조각으로 나뉘어 들어와도 이어서 찾는다. 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
class EnvMarkerFinder
{
  public:
    enum Result
    {
      SEARCHING,
      MATCH,
      MISMATCH
    };

    static const size_t MAX_NAME = 31;

    EnvMarkerFinder() : m_expected(""), m_prefix(0), m_nameLen(0), m_bCollecting(false), m_result(SEARCHING)
    {
    }

    void reset(const char* expected)
    {
      m_expected = expected;
      m_prefix = 0;
      m_nameLen = 0;
      m_bCollecting = false;
      m_result = SEARCHING;
    }

    Result feed(const uint8_t* data, size_t len)
    {
      for(size_t i = 0; i < len && m_result == SEARCHING; i++)
      {
        feedByte(data[i]);
      }
      return m_result;
    }

    Result result() const
    {
      return m_result;
    }

  private:
    static const char* prefix()
    {
      return "W2B_ENV:";
    }

    static bool isNameChar(uint8_t c)
    {
      return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
    }

    void feedByte(uint8_t c)
    {
      if(m_bCollecting)
      {
        if(c == ';' && m_nameLen > 0)
        {
          m_name[m_nameLen] = 0;
          m_result = strcmp(m_name, m_expected) == 0 ? MATCH : MISMATCH;
          return;
        }
        if(isNameChar(c) && m_nameLen < MAX_NAME)
        {
          m_name[m_nameLen++] = (char)c;
          return;
        }
        // 이름 글자가 아니면 표시가 아니다. 찾는 코드에 들어 있는 접두어 자체가 이 경우다
        m_bCollecting = false;
        m_nameLen = 0;
      }

      const char* p = prefix();
      if(c == (uint8_t)p[m_prefix])
      {
        m_prefix++;
        if(p[m_prefix] == 0)
        {
          m_bCollecting = true;
          m_prefix = 0;
        }
      }
      else
      {
        m_prefix = c == (uint8_t)p[0] ? 1 : 0;
      }
    }

    const char* m_expected;
    size_t m_prefix;
    char m_name[MAX_NAME + 1];
    size_t m_nameLen;
    bool m_bCollecting;
    Result m_result;
};
