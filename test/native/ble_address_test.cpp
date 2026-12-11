// BLE 주소 규칙을 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../../src/core/ble_address.h"

static const unsigned SLOT_COUNT = 3;
static const uint8_t CHIP_A[6] = {0x24, 0x0A, 0xC4, 0x12, 0x34, 0x56};
static const uint8_t CHIP_B[6] = {0x24, 0x0A, 0xC4, 0x12, 0x34, 0x57};

static void testAlwaysUnicastAndLocal()
{
  // 첫 바이트의 모든 값에서 조건을 지키는지 본다
  for(unsigned first = 0; first < 256; first++)
  {
    uint8_t chip[6] = {(uint8_t)first, 1, 2, 3, 4, 5};
    for(unsigned slot = 0; slot < SLOT_COUNT; slot++)
    {
      uint8_t out[6];
      BleAddress::forSlot(chip, slot, out);
      assert((out[0] & 0x01) == 0);
      assert((out[0] & 0x02) != 0);
    }
  }
}

static void testSlotsDiffer()
{
  uint8_t a[6], b[6], c[6];
  BleAddress::forSlot(CHIP_A, 0, a);
  BleAddress::forSlot(CHIP_A, 1, b);
  BleAddress::forSlot(CHIP_A, 2, c);
  assert(memcmp(a, b, 6) != 0);
  assert(memcmp(a, c, 6) != 0);
  assert(memcmp(b, c, 6) != 0);
}

static void testChipsDiffer()
{
  for(unsigned slotA = 0; slotA < SLOT_COUNT; slotA++)
  {
    for(unsigned slotB = 0; slotB < SLOT_COUNT; slotB++)
    {
      uint8_t a[6], b[6];
      BleAddress::forSlot(CHIP_A, slotA, a);
      BleAddress::forSlot(CHIP_B, slotB, b);
      assert(memcmp(a, b, 6) != 0);
    }
  }
}

static void testSameInputSameAddress()
{
  // 재부팅해도 주소가 같아야 페어링이 유지된다
  uint8_t a[6], b[6];
  BleAddress::forSlot(CHIP_A, 1, a);
  BleAddress::forSlot(CHIP_A, 1, b);
  assert(memcmp(a, b, 6) == 0);
}

static void testKeepsChipBytes()
{
  uint8_t out[6];
  BleAddress::forSlot(CHIP_A, 2, out);
  assert(memcmp(out + 1, CHIP_A + 1, 5) == 0);
}

int main()
{
  testAlwaysUnicastAndLocal();
  testSlotsDiffer();
  testChipsDiffer();
  testSameInputSameAddress();
  testKeepsChipBytes();
  std::puts("ble_address: 통과");
  return 0;
}
