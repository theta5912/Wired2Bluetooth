#pragma once

#include <stdint.h>

// USB가 인식 오류 상태에 머물 때 다시 인식을 시도할지 정한다.
// 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
class UsbRecovery
{
  public:
    UsbRecovery(uint32_t waitMs, uint8_t maxAttempts)
      : m_waitMs(waitMs), m_maxAttempts(maxAttempts), m_bInError(false), m_errorSinceMs(0), m_attempts(0)
    {
    }

    // 매 루프 오류 여부를 알려 준다. 오류가 waitMs 동안 이어지면 true를 돌려준다.
    // 키보드가 응답하지 않아 계속 실패하는 경우를 위해 시도 횟수를 제한한다
    bool shouldRetry(bool bError, uint32_t nowMs)
    {
      if(!bError)
      {
        m_bInError = false;
        return false;
      }

      if(!m_bInError)
      {
        m_bInError = true;
        m_errorSinceMs = nowMs;
        return false;
      }

      if(m_attempts >= m_maxAttempts || nowMs - m_errorSinceMs < m_waitMs)
      {
        return false;
      }

      m_attempts++;
      m_bInError = false;
      return true;
    }

    // 키보드를 인식했거나 사용자가 뽑았으면 횟수를 지운다
    void reset()
    {
      m_attempts = 0;
      m_bInError = false;
    }

    uint8_t attempts() const
    {
      return m_attempts;
    }

  private:
    uint32_t m_waitMs;
    uint8_t m_maxAttempts;
    bool m_bInError;
    uint32_t m_errorSinceMs;
    uint8_t m_attempts;
};
