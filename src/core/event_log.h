#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

// 기기 상태 변화를 한 줄 문자열로 만든다. 하드웨어에 의존하지 않아 PC에서 시험할 수 있다.
// 키 입력 내용은 남기지 않는다. 형식과 값의 뜻은 docs/Build.md를 본다.
class EventLog
{
  public:
    enum Type
    {
      BOOT,
      KEYBOARD_ATTACH,
      KEYBOARD_DETACH,
      USB_ERROR,
      BLE_START,
      BLE_CONNECT,
      BLE_READY,
      BLE_DISCONNECT,
      BLE_LOW_POWER,
      POWER_ON,
      POWER_OFF,
      HEARTBEAT,
      KEY_PURGE,
      SLOT_CHANGE,
      SLEEP_IDLE,
      SLEEP_BUTTON,
      STANDBY_ENTER,
      STANDBY_EXIT,
      RESTART_NO_KEYBOARD,
      USB_RETRY,
      USB_PROBE_FOUND,
      USB_IRQ_POLLED,
      POWER_SWITCH_OFF,
      BLE_ADV_FAIL,
      USB_LED_FAIL,
      USB_SLOW,
      PAIRING_FORGET,
      UPDATE_MODE,
      UPDATE_RESULT,
      USB_TRANSFER_TIMEOUT,
      EVENTS_DROPPED
    };

    static const char* name(Type type)
    {
      switch(type)
      {
        case BOOT:                return "BOOT";
        case KEYBOARD_ATTACH:     return "KBD_ATTACH";
        case KEYBOARD_DETACH:     return "KBD_DETACH";
        case USB_ERROR:           return "USB_ERROR";
        case BLE_START:           return "BLE_START";
        case BLE_CONNECT:         return "BLE_CONNECT";
        case BLE_READY:           return "BLE_READY";
        case BLE_DISCONNECT:      return "BLE_DISCONNECT";
        case BLE_LOW_POWER:       return "BLE_LOW_POWER";
        case POWER_ON:            return "POWER_ON";
        case POWER_OFF:           return "POWER_OFF";
        case HEARTBEAT:           return "HEARTBEAT";
        case KEY_PURGE:           return "KEY_PURGE";
        case SLOT_CHANGE:         return "SLOT_CHANGE";
        case SLEEP_IDLE:          return "SLEEP_IDLE";
        case SLEEP_BUTTON:        return "SLEEP_BUTTON";
        case STANDBY_ENTER:       return "STANDBY_ENTER";
        case STANDBY_EXIT:        return "STANDBY_EXIT";
        case RESTART_NO_KEYBOARD: return "RESTART_NO_KBD";
        case USB_RETRY:           return "USB_RETRY";
        case USB_PROBE_FOUND:     return "USB_PROBE_FOUND";
        case USB_IRQ_POLLED:      return "USB_IRQ_POLLED";
        case POWER_SWITCH_OFF:    return "POWER_SWITCH_OFF";
        case BLE_ADV_FAIL:        return "BLE_ADV_FAIL";
        case USB_LED_FAIL:        return "USB_LED_FAIL";
        case USB_SLOW:            return "USB_SLOW";
        case PAIRING_FORGET:      return "PAIRING_FORGET";
        case UPDATE_MODE:         return "UPDATE_MODE";
        case UPDATE_RESULT:       return "UPDATE_RESULT";
        case USB_TRANSFER_TIMEOUT: return "USB_XFER_TIMEOUT";
        case EVENTS_DROPPED:      return "EVENTS_DROPPED";
      }
      return "UNKNOWN";
    }

    // 형식: 부팅번호 부팅후ms 이름 값 [글자]
    static void formatLine(char* out, size_t outSize, uint32_t bootCount, uint32_t ms, Type type, int32_t value, const char* text)
    {
      if(text[0] != 0)
      {
        snprintf(out, outSize, "%lu %lu %s %ld %s\n", (unsigned long)bootCount, (unsigned long)ms, name(type), (long)value, text);
      }
      else
      {
        snprintf(out, outSize, "%lu %lu %s %ld\n", (unsigned long)bootCount, (unsigned long)ms, name(type), (long)value);
      }
    }

    static bool shouldRotate(size_t fileSize, size_t limit)
    {
      return limit <= fileSize;
    }
};
