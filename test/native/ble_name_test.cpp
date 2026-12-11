// BLE 이름 규칙을 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../../src/core/ble_name.h"

static const char FALLBACK[] = "Default";
static const char PREFIX[] = " #";

// ASCII 문자열로 USB 문자열 디스크립터를 만든다
static size_t makeDescriptor(const char* text, uint8_t* out)
{
  size_t len = strlen(text);
  out[0] = (uint8_t)(2 + len * 2);
  out[1] = 3;
  for(size_t i = 0; i < len; i++)
  {
    out[2 + i * 2] = (uint8_t)text[i];
    out[3 + i * 2] = 0;
  }
  return 2 + len * 2;
}

static void testReadsProduct()
{
  uint8_t buf[64];
  char out[30];
  size_t size = makeDescriptor("HHKB Pro", buf);
  BleName::fromUsbString(buf, size, out, sizeof(out));
  assert(strcmp(out, "HHKB Pro") == 0);
}

static void testTrimsSpaces()
{
  uint8_t buf[64];
  char out[30];
  size_t size = makeDescriptor("  Keyboard  ", buf);
  BleName::fromUsbString(buf, size, out, sizeof(out));
  assert(strcmp(out, "Keyboard") == 0);
}

static void testDropsNonAscii()
{
  // 'A', 한글 '가'(U+AC00), 제어 문자, 'B'
  const uint8_t buf[] = {10, 3, 'A', 0, 0x00, 0xAC, 0x07, 0, 'B', 0};
  char out[30];
  BleName::fromUsbString(buf, sizeof(buf), out, sizeof(out));
  assert(strcmp(out, "AB") == 0);
}

static void testRejectsWrongType()
{
  const uint8_t buf[] = {4, 1, 'A', 0};
  char out[30];
  BleName::fromUsbString(buf, sizeof(buf), out, sizeof(out));
  assert(out[0] == 0);
}

static void testLengthClaimBeyondBuffer()
{
  // 장치가 실제보다 길다고 알려도 받은 크기 밖을 읽지 않는다
  const uint8_t buf[] = {255, 3, 'A', 0, 'B', 0};
  char out[30];
  BleName::fromUsbString(buf, sizeof(buf), out, sizeof(out));
  assert(strcmp(out, "AB") == 0);
}

static void testOutputBufferLimit()
{
  uint8_t buf[64];
  char out[4];
  size_t size = makeDescriptor("ABCDEFG", buf);
  BleName::fromUsbString(buf, size, out, sizeof(out));
  assert(strcmp(out, "ABC") == 0);
}

static void testComposeWithProduct()
{
  char out[BleName::MAX_LEN + 1];
  BleName::compose("HHKB", FALLBACK, PREFIX, 2, out, sizeof(out));
  assert(strcmp(out, "HHKB #2") == 0);
}

static void testComposeFallback()
{
  char out[BleName::MAX_LEN + 1];
  BleName::compose("", FALLBACK, PREFIX, 1, out, sizeof(out));
  assert(strcmp(out, "Default #1") == 0);
}

static void testLongProductKeepsNumber()
{
  char out[BleName::MAX_LEN + 1];
  BleName::compose("ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJ", FALLBACK, PREFIX, 3, out, sizeof(out));
  assert(strlen(out) == BleName::MAX_LEN);
  assert(strcmp(out, "ABCDEFGHIJKLMNOPQRSTUVWXYZ #3") == 0);
}

static void testCutDoesNotLeaveSpace()
{
  // 26번째 글자가 공백이면 잘린 뒤 공백이 남지 않아야 한다
  char out[BleName::MAX_LEN + 1];
  BleName::compose("ABCDEFGHIJKLMNOPQRSTUVWXY Z", FALLBACK, PREFIX, 1, out, sizeof(out));
  assert(strcmp(out, "ABCDEFGHIJKLMNOPQRSTUVWXY #1") == 0);
}

int main()
{
  testReadsProduct();
  testTrimsSpaces();
  testDropsNonAscii();
  testRejectsWrongType();
  testLengthClaimBeyondBuffer();
  testOutputBufferLimit();
  testComposeWithProduct();
  testComposeFallback();
  testLongProductKeepsNumber();
  testCutDoesNotLeaveSpace();
  std::puts("ble_name: 통과");
  return 0;
}
