#include "app/app.h"

#include <driver/gpio.h>

#include "core/switch_debounce.h"

//  스위치를 켜면 GND에 닫혀 LOW, 끄면 열려 외부 풀업으로 HIGH다. 꺼진 동안 풀업에 전류가 흐르지 않는다
#define   POWER_SWITCH_OFF_LEVEL    HIGH
//  접점이 튀어도 끄지 않도록 이만큼 같은 값이 이어져야 바뀐 것으로 본다
#define   POWER_SWITCH_STABLE_MS    100
//  부팅 때 스위치 값이 안정되기를 기다리는 한도
#define   POWER_SWITCH_BOOT_WAIT_MS 300

namespace PowerControl
{
#ifdef W2B_POWER_SWITCH
  static SwitchDebounce g_switch(POWER_SWITCH_STABLE_MS, false);

  static bool readSwitchOff()
  {
    return digitalRead(PIN_POWER_SWITCH) == POWER_SWITCH_OFF_LEVEL;
  }
#endif

  void begin()
  {
#ifdef W2B_POWER_SWITCH
    pinMode(PIN_KEYBOARD_POWER, OUTPUT);
    digitalWrite(PIN_KEYBOARD_POWER, LOW);
    // 깨어나도 스위치를 확인할 때까지 LOW가 이어지도록 출력을 준비한 뒤 홀드를 푼다
    gpio_deep_sleep_hold_dis();
    gpio_hold_dis((gpio_num_t)PIN_KEYBOARD_POWER);
    //  GPIO34~39는 내부 풀업이 없어 외부 100K 풀업을 쓴다
    pinMode(PIN_POWER_SWITCH, INPUT);
#endif
  }

  bool switchOffAtBoot()
  {
#ifdef W2B_POWER_SWITCH
    //  읽은 값이 안정 시간 동안 이어지는지 본다. 바뀌면 바뀐 값으로 다시 센다
    unsigned long ulStart = millis();
    unsigned long ulSince = ulStart;
    bool bOff = readSwitchOff();
    while(millis() - ulStart < POWER_SWITCH_BOOT_WAIT_MS && millis() - ulSince < POWER_SWITCH_STABLE_MS)
    {
      delay(5);
      bool bNow = readSwitchOff();
      if(bNow != bOff)
      {
        bOff = bNow;
        ulSince = millis();
      }
    }
    g_switch = SwitchDebounce(POWER_SWITCH_STABLE_MS, bOff);
    digitalWrite(PIN_KEYBOARD_POWER, bOff ? LOW : HIGH);
    return bOff;
#else
    return false;
#endif
  }

  bool switchOff(uint32_t nowMs)
  {
#ifdef W2B_POWER_SWITCH
    return g_switch.update(readSwitchOff(), nowMs);
#else
    (void)nowMs;
    return false;
#endif
  }

  uint8_t switchPin()
  {
#ifdef W2B_POWER_SWITCH
    return PIN_POWER_SWITCH;
#else
    return UsbSuspend::NO_PIN;
#endif
  }

  void cycleKeyboardPower(uint32_t offMs)
  {
#ifdef W2B_POWER_SWITCH
    if(digitalRead(PIN_KEYBOARD_POWER) != HIGH)
    {
      return;
    }
    digitalWrite(PIN_KEYBOARD_POWER, LOW);
    vTaskDelay(pdMS_TO_TICKS(offMs));
    digitalWrite(PIN_KEYBOARD_POWER, HIGH);
#else
    (void)offMs;
#endif
  }

  void prepareDeepSleepOutputs()
  {
#ifdef W2B_POWER_SWITCH
    // ESP32는 딥슬립 때 디지털 패드 전체를 홀드하므로 먼저 부하를 끈다
    digitalWrite(PIN_DISPLAY_BACKLIGHT, LOW);
    digitalWrite(PIN_BATTERY_ADC_ENABLE, LOW);
    digitalWrite(PIN_KEYBOARD_POWER, LOW);
    // GPIO21을 풀어 두면 TTGO의 10K 풀업(R42)이 2N3904를 다시 켠다
    gpio_hold_en((gpio_num_t)PIN_KEYBOARD_POWER);
    gpio_deep_sleep_hold_en();
#endif
  }

  void configureDeepSleepWake(bool bSoftOff)
  {
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
#ifdef W2B_POWER_SWITCH
    if(bSoftOff)
    {
      esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_POWER_SWITCH, !POWER_SWITCH_OFF_LEVEL);
      return;
    }
    //  ext1은 한 핀이면 ANY_HIGH가 HIGH, ALL_LOW가 LOW 깨우기다
    esp_sleep_enable_ext1_wakeup(1ULL << PIN_POWER_SWITCH,
      POWER_SWITCH_OFF_LEVEL == HIGH ? ESP_EXT1_WAKEUP_ANY_HIGH : ESP_EXT1_WAKEUP_ALL_LOW);
#else
    (void)bSoftOff;
#endif
    esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_SLEEP_BUTTON, 0);
  }
}
