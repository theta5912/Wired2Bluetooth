#pragma once

#include <stdint.h>

// 측정 전압을 최근 N번 평균한다. 한 번씩 튀는 값이 잔량 표시를 흔들지 않게 한다.
// 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
template<int N>
class MovingAverage
{
  public:
    MovingAverage() : m_count(0), m_next(0), m_sum(0)
    {
    }

    // 외부 전원이 들어오거나 빠지는 등 값이 크게 바뀌면 지난 값을 버린다
    void reset()
    {
      m_count = 0;
      m_next = 0;
      m_sum = 0;
    }

    // 새 값을 넣고 지금까지의 평균을 돌려준다
    int add(int value)
    {
      if(m_count == N)
      {
        m_sum -= m_values[m_next];
      }
      else
      {
        m_count++;
      }
      m_values[m_next] = value;
      m_sum += value;
      m_next = (m_next + 1) % N;
      return (int)(m_sum / m_count);
    }

  private:
    int m_values[N];
    int m_count;
    int m_next;
    int32_t m_sum;
};

// 잔량(%)이 정해진 폭 이상 바뀌어야 표시 값을 바꾼다
class LevelHysteresis
{
  public:
    explicit LevelHysteresis(int step) : m_step(step), m_level(-1)
    {
    }

    void reset()
    {
      m_level = -1;
    }

    int update(int level)
    {
      int diff = level - m_level;
      if(m_level < 0 || diff >= m_step || -diff >= m_step)
      {
        m_level = level;
      }
      return m_level;
    }

  private:
    int m_step;
    int m_level;
};
