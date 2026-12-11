#include "drivers/usb_max3421/usb_suspend.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

namespace
{
  const uint32_t SUSPEND_SETTLE_MS = 20;
  const uint32_t RESUME_TIMEOUT_MS = 100;

  //  gpio_wakeup_disable은 인터럽트 종류를 낮은 레벨로 남긴다. 그대로 두면 다음 pinMode가
  //  그 인터럽트를 켜고, 핀이 낮은 동안 인터럽트가 끝없이 들어와 CPU가 멈춘다
  void disableGpioWake(gpio_num_t pin)
  {
    gpio_wakeup_disable(pin);
    gpio_set_intr_type(pin, GPIO_INTR_DISABLE);
  }
}

namespace UsbSuspend
{
  void suspend(USB& usb, uint8_t mode)
  {
    usb.regWr(rHIEN, bmRWUIE | bmCONDETIE);
    usb.regWr(rMODE, mode & ~bmSOFKAENAB);
    vTaskDelay(pdMS_TO_TICKS(SUSPEND_SETTLE_MS));
  }

  //  키보드가 보낸 K 상태를 이어받아 20ms 재개 신호를 보내고, 끝나면 곧바로 SOF를 되살린다
  void resume(USB& usb, uint8_t mode, uint8_t hien)
  {
    unsigned long ulStart = millis();
    usb.regWr(rHIRQ, bmBUSEVENTIRQ);
    usb.regWr(rHCTL, bmSIGRSM);
    while((usb.regRd(rHIRQ) & bmBUSEVENTIRQ) == 0 && millis() - ulStart < RESUME_TIMEOUT_MS)
    {
    }
    usb.regWr(rMODE, mode);
    usb.regWr(rHIRQ, bmRWUIRQ | bmBUSEVENTIRQ);
    usb.regWr(rHIEN, hien);
  }

  //  ext0는 핀을 RTC 입력으로 바꾸므로 대기 중에는 GPIO 깨우기를 쓰고, 깨어나면 딥슬립용으로 되돌린다
  StandbyPolicy::WakeCause sleepUntilWake(const WakePins& pins, uint32_t timerMs)
  {
    //  ext1(v2 스위치)도 핀을 RTC 입력으로 바꾸므로 함께 끈다
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_EXT0);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_EXT1);
    //  레벨 깨우기가 설정된 핀에 인터럽트가 켜져 있으면 깨어난 뒤 인터럽트가 계속 들어온다
    detachInterrupt(digitalPinToInterrupt(pins.sleepButton));

    gpio_wakeup_enable((gpio_num_t)pins.keyboardInt, GPIO_INTR_LOW_LEVEL);
    gpio_wakeup_enable((gpio_num_t)pins.sleepButton, GPIO_INTR_LOW_LEVEL);
    gpio_wakeup_enable((gpio_num_t)pins.frontButton, GPIO_INTR_LOW_LEVEL);
    //  대기 중 스위치를 끄면 깨어나고, 시스템 태스크가 소프트 오프로 보낸다
    if(pins.powerSwitch != NO_PIN)
    {
      gpio_wakeup_enable((gpio_num_t)pins.powerSwitch, GPIO_INTR_HIGH_LEVEL);
    }
    esp_sleep_enable_gpio_wakeup();
    esp_sleep_enable_timer_wakeup((uint64_t)timerMs * 1000);

    esp_light_sleep_start();

    bool bTimer = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER;
    bool bKeyboardSignal = digitalRead(pins.keyboardInt) == LOW;

    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    disableGpioWake((gpio_num_t)pins.keyboardInt);
    disableGpioWake((gpio_num_t)pins.sleepButton);
    disableGpioWake((gpio_num_t)pins.frontButton);
    if(pins.powerSwitch != NO_PIN)
    {
      disableGpioWake((gpio_num_t)pins.powerSwitch);
    }

    return StandbyPolicy::causeFromWake(bTimer, bKeyboardSignal);
  }
}
