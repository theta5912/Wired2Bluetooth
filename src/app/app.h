#pragma once

// 펌웨어 모듈이 함께 쓰는 설정, 형식, 공유 상태, 함수 선언.
// 태스크 사이의 공유 상태는 여기 선언하고 app_state.cpp에 정의한다.
#include <Arduino.h>
#include <hidboot.h>
#include <usbhub.h>
#include "generated_strings.h"

#define HIDCOMPOSITE

#include "drivers/ble_hid/ble_hid.h"
#include <NimBLEDevice.h>
#include <SPI.h>

//  for battery check

//  for tft display
#include "SPIFFS.h" 
#include <TFT_eSPI.h>
#include <TJpg_Decoder.h>

//  240 * 135

#include  <EEPROM.h>
#include  <esp_bt.h>
#include  "esp_bt_defs.h"
#include  "esp_bt_main.h"
#include  "esp32-hal-cpu.h"

#include  "Button2.h"
#include  "core/key_gate.h"
#include  "core/ble_name.h"
#include  "core/ble_address.h"
#include  "core/key_translate.h"
#include  "core/display_state.h"
#include  "core/event_log.h"
#include  "core/standby_policy.h"
#include  "core/usb_recovery.h"
#include  "core/battery_filter.h"
#include  "core/device_log.h"
#include  "drivers/usb_max3421/usb_suspend.h"
#include  "app/update_mode.h"
#include  "app/power_control.h"
#include  "app/diagnostics.h"
#include  "app/battery.h"
#include  <esp_ota_ops.h>
#include  <driver/gpio.h>
#include  <esp_sleep.h>
#include  <esp_task_wdt.h>

//  키 큐 설정 (docs/Design.md 6.4절)
#define   KEY_QUEUE_LENGTH          128
#define   BLE_WAIT_MS               50

#define   UI_MIN_FRAME_MS           33

#define   BUTTON_PIN  35

//  무입력 절전 시간 30분. 시험할 때 빌드 옵션으로 바꿀 수 있다
#ifndef   TIMER_TO_SLEEP
#define   TIMER_TO_SLEEP  30UL*60*1000
#endif
//  키보드가 빠진 뒤 BLE를 유지하는 시간. 시험할 때 빌드 옵션으로 바꿀 수 있다
#ifndef   KEYBOARD_ABSENT_RESTART_MS
#define   KEYBOARD_ABSENT_RESTART_MS  (10UL*60*1000)
#endif
//  대기가 이만큼 이어지면 딥슬립으로 간다
#ifndef   TIMER_STANDBY_TO_SLEEP
#define   TIMER_STANDBY_TO_SLEEP  (8UL*60*60*1000)
#endif
#define   PIN_SLEEP_BUTTON        0
#define   PIN_DISPLAY_BACKLIGHT   4
#define   PIN_BATTERY_ADC_ENABLE  14
//  v2 전원 스위치와 키보드 전원 제어 (W2B_POWER_SWITCH 빌드에서만 쓴다)
#define   PIN_POWER_SWITCH        37
#define   PIN_KEYBOARD_POWER      21
//  재시작 뒤 업데이트 모드로 들어가라는 표시. 전원이 꺼지면 사라지는 RTC 메모리에 둔다
#define   BOOT_MODE_UPDATE        0x55504454UL

//  롤백 시험 빌드(W2B_ROLLBACK_TEST)가 멈추기 전에 기다리는 시간. 정상 확정 시간보다 짧아야 한다
#define   ROLLBACK_TEST_DELAY_MS  3000

//  시험할 때 없는 파티션 이름을 주어 마운트 실패를 만들 수 있다
#ifndef   SPIFFS_PARTITION_LABEL
#define   SPIFFS_PARTITION_LABEL  NULL
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////////////
//  TTGO T-DISPLAY

//  배터리 노드가 이 전압(mV) 이상이면 외부 전원(USB)으로 본다. 셀 최대 4.2V보다 높고 USB 전원 측정값보다 낮게 정한다.
//  시험할 때 아주 크게 주면 외부 전원이 있어도 배터리처럼 동작한다
#ifndef MIN_EXTERNAL_POWER_MV
#define MIN_EXTERNAL_POWER_MV  4500
#endif

//  reset pin for usb host shield 
#define PIN_RST   32
#define MAX3421_RESET digitalWrite(PIN_RST,1); digitalWrite(PIN_RST, 0); delay(10); digitalWrite(PIN_RST, 1);

const int MAXDEVICE = 3;

//  USB 태스크가 BLE 태스크로 보내는 키 리포트. 순서를 지키고 버리지 않는다.
typedef struct {
  KeyReport report;
  MediaKeyReport media;
  bool bMedia;
  uint32_t pushedMs;
} QueuedReport;

//  USB 태스크가 UI 태스크로 보내는 최신 키 상태. 화면이 느리면 덮어쓴다.
typedef struct {
  uint8_t modifiers;
  uint8_t keyModifiers;
  uint8_t key;
} UiKeyState;

////////////////////////////////////////////////////////////////////////////////////////////////////////////
//  Keyboard Report Parser class declaration
class KbdRptParser : public KeyboardReportParser
{
  public:
    //  호스트가 보낸 잠금 키 상태(비트 0 Num, 1 Caps, 2 Scroll)를 쓴다. 화면 글자의 대소문자도 이 값을 따른다
    void setLockLeds(uint8_t uLeds)
    {
      kbdLockingKeys.bLeds = uLeds;
    }

  protected:
    //  잠금 키를 눌러도 스스로 LED를 바꾸지 않는다. LED는 호스트가 보낸 상태를 따른다 (B21)
    uint8_t HandleLockingKeys(USBHID* hid, uint8_t key) override
    {
      (void)hid;
      (void)key;
      return 0;
    }

    void OnControlKeysChanged(uint8_t before, uint8_t after);

    void OnKeyDown	(uint8_t mod, uint8_t key);
    void OnKeyUp	(uint8_t mod, uint8_t key);

    void OnKeyReport(KBDINFO* buf);

  public:
    //  아래 그리기 함수는 UI 태스크에서만 부른다
    void drawPressed(uint8_t mod, uint8_t key);
    void eraseChar();
    void eraseUsageCode();
};

// 하드웨어 객체
extern BleHid bleHid;
extern Button2 button;
extern USB Usb;
#ifdef HIDCOMPOSITE
extern HIDBoot<USB_HID_PROTOCOL_KEYBOARD> HidComposite;
#endif
extern KbdRptParser Prs;

// 공유 상태. 태스크 사이 큐와 USB 태스크가 쓰고 BLE 태스크가 읽는 키 상태
extern QueueHandle_t g_keyQueue;
extern QueueHandle_t g_uiMailbox;
extern volatile bool g_bKeysHeld;
extern volatile bool g_bKeyQueueOverflow;


// 모듈이 소유한 상태를 다른 모듈이 읽고 바꾸는 함수
namespace UsbHost
{
  bool keyboardAttached();
  unsigned long keyboardDetachedAt();
  bool keyWakeSupported();
  bool bleNameReady();
  const char* bleName();
  void powerDown();
}

namespace BleLink
{
  bool wasConnected();
  unsigned long connectedAt();
  bool lowPower();
  bool stopped();
  void requestForget();
  bool forgetPending();
  int forgetResult();
  void cancelForget();
}

namespace System
{
  int batteryLevel();
  int batteryMillivolts();
  bool externalPower();
  void markKeyInput();
  void setInputAge(uint32_t ageMs);
  bool standby();
  void endStandby();
  void reportStandbyExpired();
  void cancelSleepButton();
  bool displayPreference();
}

namespace Display
{
  bool isOn();
  void postNotice(const char* szText);
  bool noticeShown();
  void clearNotice();
}

namespace Startup
{
  unsigned int slot();
  void requestUpdateBoot();
}

// usb_host.cpp: 키보드 인식, 키 큐에 넣기, 대기, USB 태스크
void pushQueueItem(QueuedReport& item);
void pushKeyReport(const KeyReport& report);
void postUsbKeyState();
void stopUsbTask();
void handleUsbDetach();
void applyHostLeds();
uint8_t getKeyboardAddress();
void readKeyboardProduct(char* szOut, size_t outSize);
bool readKeyWakeSupport();
void handleKeyboardAttach();
void restartUsbEnumeration();
void reenumerateIfKeyboardSilent(uint8_t uAddress);
void runStandby();
void usbTask(void* param);

// display.cpp: 화면 그리기와 UI 태스크
void displayInit();
void drawingText(const char* szText);
void drawDeviceNumber(unsigned int nDev);
void drawingBatteryIcon(const char* szFilePath);
bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap);
void drawBluetoothConnect(bool bConn);
void drawModifierChanges(uint8_t before, uint8_t after);
void displayConnectionInfo();
void displayBatteryInfo();
void redrawScreen(const UiKeyState& shown);
void applyDisplayState(const UiKeyState& shown);
void drawNotice(const char* szText);
void uiTask(void* param);
void drawUpdateScreen(const char* szLine1, const char* szLine2, const char* szStatus);

// ble_link.cpp: BLE 시작과 전송, BLE 태스크
void purgeKeyQueue(KeyGate& gate, bool bReady);
void setBleTxPower(esp_power_level_t level);
void applyBlePower();
void startBle();
int forgetBonds();
void stopBleForStandby();
void bleTask(void* param);

// system.cpp: 전원, 절전, 버튼, 직렬 명령, 시스템 태스크
void showNotice(const char* szText, unsigned long ulHoldMs);
void markAppValid();
void turnOff();
void powerOff(bool bAtBoot);
void enterIdleState();
void updateTimers();
void measureBattery();
void waitForButtonsReleased();
bool isSleepButtonConfirmed();
void handleSerialCommand();
void logHeartbeat();
void restartIfKeyboardAbsent();
void forgetPairing();
void requestUpdateMode();
void checkButtonHolds();
void systemTask(void* param);
void savePreferenceDisplay();
void loadPreferenceDisplay();
String convertToString(uint8_t* str);
bool isButtonGestureUsed();
void clickBtn(Button2& btn);
void longclickBtn(Button2& btn);
void onPowerButton();

// main.cpp: 시작과 업데이트 모드
void pinoutInit();
void SPIFFSInit();
void startTasks();
void initMAC();
void logBoot();
void runUpdateMode();
