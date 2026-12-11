#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// USB 키보드의 제품명으로 BLE 장치 이름을 만든다. 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
// 규칙의 이유는 docs/Design.md 6.5절을 본다.
class BleName
{
  public:
    // 스캔 응답 한 패킷에 다 들어가는 길이(31 - 2). NimBLE 한도 31을 넘기면 초기화가 assert로 멈춘다.
    static const size_t MAX_LEN = 29;

    // USB 문자열 디스크립터(UTF-16LE)에서 출력 가능한 ASCII만 꺼낸다. 형식이 틀리면 빈 문자열이다.
    static void fromUsbString(const uint8_t* descriptor, size_t size, char* out, size_t outSize)
    {
      const uint8_t USB_DESCRIPTOR_TYPE_STRING = 3;
      const size_t HEADER_LEN = 2;

      out[0] = 0;

      if(size < HEADER_LEN || descriptor[1] != USB_DESCRIPTOR_TYPE_STRING)
      {
        return;
      }

      // 장치가 알린 길이를 믿지 않고 받은 크기 안에서만 읽는다
      size_t end = descriptor[0] < size ? descriptor[0] : size;
      size_t len = 0;

      for(size_t i = HEADER_LEN; i + 1 < end && len + 1 < outSize; i += 2)
      {
        char ch = (char)descriptor[i];
        bool bAscii = descriptor[i + 1] == 0 && 0x20 <= descriptor[i] && descriptor[i] <= 0x7E;
        bool bLeadingSpace = len == 0 && ch == ' ';

        if(bAscii && !bLeadingSpace)
        {
          out[len] = ch;
          len++;
          out[len] = 0;
        }
      }

      trimTrailingSpaces(out);
    }

    // 번호가 잘리지 않도록 제품명 쪽을 줄인다. 제품명이 비어 있으면 기본 이름을 쓴다.
    static void compose(const char* product, const char* fallback, const char* numberPrefix, unsigned number, char* out, size_t outSize)
    {
      char suffix[16];
      snprintf(suffix, sizeof(suffix), "%s%u", numberPrefix, number);

      const char* base = product[0] != 0 ? product : fallback;
      size_t maxLen = outSize - 1 < MAX_LEN ? outSize - 1 : MAX_LEN;
      size_t suffixLen = strlen(suffix);
      size_t room = suffixLen < maxLen ? maxLen - suffixLen : 0;
      size_t baseLen = strlen(base) < room ? strlen(base) : room;

      memcpy(out, base, baseLen);
      out[baseLen] = 0;
      trimTrailingSpaces(out);

      strncat(out, suffix, maxLen - strlen(out));
    }

  private:
    static void trimTrailingSpaces(char* text)
    {
      size_t len = strlen(text);

      while(len > 0 && text[len - 1] == ' ')
      {
        len--;
        text[len] = 0;
      }
    }
};
