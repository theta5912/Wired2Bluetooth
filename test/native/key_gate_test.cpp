// 키 큐 판단 규칙을 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdint>
#include <cstdio>

#include "../../src/core/key_gate.h"

static const uint8_t EMPTY[8] = {0};
static const uint8_t KEY_A[8] = {0, 0, 0x04, 0, 0, 0, 0, 0};
static const uint8_t SHIFT_ONLY[8] = {0x02, 0, 0, 0, 0, 0, 0, 0};

static void testEmptyReport()
{
  assert(KeyGate::isEmptyReport(EMPTY, 8));
  assert(!KeyGate::isEmptyReport(KEY_A, 8));
  assert(!KeyGate::isEmptyReport(SHIFT_ONLY, 8));
}

static void testExpiry()
{
  KeyGate gate(5000);
  assert(!gate.isExpired(6000, 1000));
  assert(gate.isExpired(6001, 1000));
  // millis()가 한 바퀴 돈 경우
  assert(!gate.isExpired(100, 0xFFFFFF00u));
  assert(gate.isExpired(6000, 0xFFFFFF00u));
}

static void testSendsAllWithoutPurge()
{
  KeyGate gate(5000);
  assert(gate.shouldSend(KEY_A, 8));
  assert(gate.shouldSend(EMPTY, 8));
}

static void testPurgeWithoutHeldKeys()
{
  KeyGate gate(5000);
  gate.onPurged(false);
  assert(gate.shouldSend(KEY_A, 8));
}

static void testPurgeWithHeldKeysDiscardsUntilRelease()
{
  KeyGate gate(5000);
  gate.onPurged(true);
  assert(!gate.shouldSend(KEY_A, 8));
  assert(!gate.shouldSend(SHIFT_ONLY, 8));
  // 모두 뗀 리포트는 호스트에 보내 키가 끼지 않게 한다
  assert(gate.shouldSend(EMPTY, 8));
  assert(gate.shouldSend(KEY_A, 8));
}

static void testMediaDuringDiscard()
{
  const uint8_t mediaUp[2] = {32, 0};
  const uint8_t mediaEmpty[2] = {0, 0};
  KeyGate gate(5000);
  assert(gate.shouldSendMedia(mediaUp, 2));
  gate.onPurged(true);
  assert(!gate.shouldSendMedia(mediaUp, 2));
  assert(gate.shouldSendMedia(mediaEmpty, 2));
  // 미디어 뗌은 버리는 상태를 풀지 않는다
  assert(!gate.shouldSend(KEY_A, 8));
}

int main()
{
  testEmptyReport();
  testExpiry();
  testSendsAllWithoutPurge();
  testPurgeWithoutHeldKeys();
  testPurgeWithHeldKeysDiscardsUntilRelease();
  testMediaDuringDiscard();
  std::puts("key_gate: 통과");
  return 0;
}
