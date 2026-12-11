// 기기 로그 형식을 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../../src/core/event_log.h"

static void testLineWithoutText()
{
  char line[80];
  EventLog::formatLine(line, sizeof(line), 12, 4121, EventLog::KEYBOARD_ATTACH, 0, "");
  assert(strcmp(line, "12 4121 KBD_ATTACH 0\n") == 0);
}

static void testLineWithText()
{
  char line[80];
  EventLog::formatLine(line, sizeof(line), 3, 100, EventLog::BLE_START, 0, "HHKB #1");
  assert(strcmp(line, "3 100 BLE_START 0 HHKB #1\n") == 0);
}

static void testLargeValues()
{
  char line[80];
  EventLog::formatLine(line, sizeof(line), 0xFFFFFFFFu, 0xFFFFFFFFu, EventLog::HEARTBEAT, -5, "");
  assert(strcmp(line, "4294967295 4294967295 HEARTBEAT -5\n") == 0);
}

static void testLongTextStaysInBuffer()
{
  char line[16];
  EventLog::formatLine(line, sizeof(line), 1, 1, EventLog::BOOT, 1, "abcdefghijklmnopqrstuvwxyz");
  assert(strlen(line) == sizeof(line) - 1);
}

static void testEveryTypeHasName()
{
  for(int type = EventLog::BOOT; type <= EventLog::EVENTS_DROPPED; type++)
  {
    assert(strcmp(EventLog::name((EventLog::Type)type), "UNKNOWN") != 0);
  }
}

static void testRotate()
{
  assert(!EventLog::shouldRotate(31999, 32000));
  assert(EventLog::shouldRotate(32000, 32000));
}

int main()
{
  testLineWithoutText();
  testLineWithText();
  testLargeValues();
  testLongTextStaysInBuffer();
  testEveryTypeHasName();
  testRotate();
  std::puts("event_log: 통과");
  return 0;
}
