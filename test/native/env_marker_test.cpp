// 펌웨어 빌드 환경 표시 찾기를 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../../src/core/env_marker.h"

static EnvMarkerFinder::Result feedAll(EnvMarkerFinder& finder, const char* text, size_t len)
{
  return finder.feed((const uint8_t*)text, len);
}

static void testMatch()
{
  EnvMarkerFinder finder;
  finder.reset("ttgo-internal");
  const char image[] = "\x01\x02junk W2B_ENV:ttgo-internal; more";
  assert(feedAll(finder, image, sizeof(image)) == EnvMarkerFinder::MATCH);
}

static void testMismatch()
{
  EnvMarkerFinder finder;
  finder.reset("ttgo-internal");
  const char image[] = "abc W2B_ENV:ttgo-external; def";
  assert(feedAll(finder, image, sizeof(image)) == EnvMarkerFinder::MISMATCH);
}

static void testPrefixInCodeIsSkipped()
{
  // 찾는 코드의 접두어 문자열은 뒤에 NUL이 와서 표시로 보지 않는다
  EnvMarkerFinder finder;
  finder.reset("ttgo-internal");
  const char image[] = "W2B_ENV:\0\0xx W2B_ENV:ttgo-internal;";
  assert(feedAll(finder, image, sizeof(image)) == EnvMarkerFinder::MATCH);
}

static void testSplitAcrossChunks()
{
  EnvMarkerFinder finder;
  finder.reset("leaf-s3");
  const char image[] = "zzzzW2B_ENV:leaf-s3;zz";
  for(size_t i = 0; i < sizeof(image); i++)
  {
    finder.feed((const uint8_t*)&image[i], 1);
  }
  assert(finder.result() == EnvMarkerFinder::MATCH);
}

static void testRepeatedPrefixChar()
{
  EnvMarkerFinder finder;
  finder.reset("a");
  const char image[] = "WW2B_ENV:a;";
  assert(feedAll(finder, image, sizeof(image)) == EnvMarkerFinder::MATCH);
}

static void testNotFound()
{
  EnvMarkerFinder finder;
  finder.reset("ttgo-internal");
  const char image[] = "no marker here W2B_ENV:";
  assert(feedAll(finder, image, sizeof(image)) == EnvMarkerFinder::SEARCHING);
}

int main()
{
  testMatch();
  testMismatch();
  testPrefixInCodeIsSkipped();
  testSplitAcrossChunks();
  testRepeatedPrefixChar();
  testNotFound();
  std::puts("env_marker: 통과");
  return 0;
}
