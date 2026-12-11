#pragma once

#include <stdint.h>
#include <string.h>

// 칩 고유 MAC과 슬롯 번호로 BLE 주소를 만든다. 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
// 규칙의 이유는 docs/Design.md 6.5절을 본다.
class BleAddress
{
  public:
    static const size_t LEN = 6;

    // 첫 바이트만 바꾼다. 칩마다 다른 뒤쪽 바이트를 그대로 두어 기기끼리 겹치지 않게 하고,
    // ESP32가 BT 주소를 만들 때 더하는 마지막 바이트와도 부딪히지 않는다.
    static void forSlot(const uint8_t* chipMac, unsigned slot, uint8_t* out)
    {
      const uint8_t LOCAL_BIT = 0x02;      // 제조사 할당 주소와 겹치지 않게 한다
      const uint8_t MULTICAST_BIT = 0x01;  // 켜져 있으면 esp_base_mac_addr_set이 거부한다
      const unsigned SLOT_SHIFT = 2;

      memcpy(out, chipMac, LEN);
      out[0] = (uint8_t)((chipMac[0] | LOCAL_BIT) & ~MULTICAST_BIT);
      out[0] = (uint8_t)(out[0] ^ (slot << SLOT_SHIFT));
    }
};
