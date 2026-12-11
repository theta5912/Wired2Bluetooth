#pragma once

#include <stddef.h>
#include <stdint.h>

// 표에 있는 USB 키를 키보드 리포트에서 빼고 미디어 키로 바꾼다.
// 호스트에 알린 키보드 리포트의 상한이 0x65라 볼륨 키는 그대로 보내면 무시된다.
// 표는 content/consumer_keys.json에 있다. 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
// 미디어 리포트는 소비자 사용 코드 하나(16비트, 하위 바이트 먼저)라 한 번에 한 키만 보낸다.
struct ConsumerKey
{
  uint8_t usbKey;
  uint8_t media[2];
};

struct TranslatedReport
{
  uint8_t keys[8];
  uint8_t media[2];
};

class KeyTranslate
{
  public:
    static void translate(const uint8_t* report, const ConsumerKey* table, size_t tableSize, TranslatedReport& out)
    {
      const size_t FIRST_KEY = 2;
      const size_t REPORT_SIZE = 8;

      out.media[0] = 0;
      out.media[1] = 0;
      out.keys[0] = report[0];
      out.keys[1] = report[1];

      size_t next = FIRST_KEY;
      for(size_t i = FIRST_KEY; i < REPORT_SIZE; i++)
      {
        const ConsumerKey* consumer = find(report[i], table, tableSize);
        if(consumer != NULL)
        {
          // 미디어 키가 여럿 눌리면 리포트에서 앞에 있는 키 하나만 보낸다
          if(out.media[0] == 0 && out.media[1] == 0)
          {
            out.media[0] = consumer->media[0];
            out.media[1] = consumer->media[1];
          }
        }
        else if(report[i] != 0)
        {
          out.keys[next] = report[i];
          next++;
        }
      }

      while(next < REPORT_SIZE)
      {
        out.keys[next] = 0;
        next++;
      }
    }

  private:
    static const ConsumerKey* find(uint8_t key, const ConsumerKey* table, size_t tableSize)
    {
      for(size_t i = 0; i < tableSize; i++)
      {
        if(table[i].usbKey == key)
        {
          return &table[i];
        }
      }
      return NULL;
    }
};
