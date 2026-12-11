// 볼륨 키 변환 규칙을 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../../src/core/key_translate.h"

// content/consumer_keys.json과 같은 소비자 사용 코드 (음소거 0x00E2, 볼륨 업 0x00E9, 볼륨 다운 0x00EA)
static const ConsumerKey TABLE[] = {
  {0x7F, {0xE2, 0x00}},
  {0x80, {0xE9, 0x00}},
  {0x81, {0xEA, 0x00}}
};
static const size_t TABLE_SIZE = sizeof(TABLE) / sizeof(TABLE[0]);

static TranslatedReport run(const uint8_t* report)
{
  TranslatedReport out;
  KeyTranslate::translate(report, TABLE, TABLE_SIZE, out);
  return out;
}

static void testNormalKeysPassThrough()
{
  const uint8_t report[8] = {0x02, 0, 0x04, 0x05, 0, 0, 0, 0};
  TranslatedReport out = run(report);
  assert(memcmp(out.keys, report, 8) == 0);
  assert(out.media[0] == 0 && out.media[1] == 0);
}

static void testVolumeBecomesMedia()
{
  const uint8_t report[8] = {0, 0, 0x80, 0, 0, 0, 0, 0};
  const uint8_t empty[8] = {0};
  TranslatedReport out = run(report);
  assert(memcmp(out.keys, empty, 8) == 0);
  assert(out.media[0] == 0xE9 && out.media[1] == 0x00);
}

static void testRemainingKeysCloseTheGap()
{
  const uint8_t report[8] = {0x01, 0, 0x04, 0x81, 0x05, 0, 0, 0};
  const uint8_t expected[8] = {0x01, 0, 0x04, 0x05, 0, 0, 0, 0};
  TranslatedReport out = run(report);
  assert(memcmp(out.keys, expected, 8) == 0);
  assert(out.media[0] == 0xEA);
}

static void testFirstMediaKeyWins()
{
  const uint8_t report[8] = {0, 0, 0x7F, 0x80, 0, 0, 0, 0};
  TranslatedReport out = run(report);
  assert(out.media[0] == 0xE2 && out.media[1] == 0x00);
}

static void testUnknownHighKeyStays()
{
  const uint8_t report[8] = {0, 0, 0x66, 0, 0, 0, 0, 0};
  TranslatedReport out = run(report);
  assert(memcmp(out.keys, report, 8) == 0);
  assert(out.media[0] == 0);
}

int main()
{
  testNormalKeysPassThrough();
  testVolumeBecomesMedia();
  testRemainingKeysCloseTheGap();
  testFirstMediaKeyWins();
  testUnknownHighKeyStays();
  std::puts("key_translate: 통과");
  return 0;
}
