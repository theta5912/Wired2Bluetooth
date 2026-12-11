// 전원과 절전, 배터리 측정, 버튼, 직렬 명령, 시스템 태스크
#include "app/app.h"

// 이 모듈이 소유하는 상태. 다른 모듈은 아래 함수로만 읽고 바꾼다
//  시스템 태스크가 측정하고 UI 태스크가 읽는 배터리 값
static volatile int g_nMeasuredBattery = 0;
static volatile int g_nMeasuredMillivolts = 0;
//  측정 주기(1초) × 창 크기만큼 평균한다. 잔량은 이 폭 이상 바뀌어야 표시를 바꾼다
#define   BATTERY_AVERAGE_WINDOW    10
#define   BATTERY_LEVEL_STEP        2
static MovingAverage<BATTERY_AVERAGE_WINDOW> g_batteryAverage;
static LevelHysteresis g_batteryHysteresis(BATTERY_LEVEL_STEP);
static volatile bool g_bMeasuredCharge = false;
static volatile unsigned long g_ulLastKeyInput = 0;
static volatile bool g_bTurnOff = false;
//  시스템 태스크가 켜고 USB 태스크가 끈다. 켜져 있는 동안 BLE와 화면이 꺼진다
static volatile bool g_bStandby = false;
//  대기 시간이 다 되어 딥슬립으로 가야 함을 시스템 태스크에 알린다
static volatile bool g_bStandbyExpired = false;
//  time check for when connected.
static volatile bool g_bPrefDisplay = true;

namespace System
{
  int batteryLevel() { return g_nMeasuredBattery; }
  int batteryMillivolts() { return g_nMeasuredMillivolts; }
  bool externalPower() { return g_bMeasuredCharge; }
  void markKeyInput() { g_ulLastKeyInput = millis(); }
  //  대기에서 깨어난 뒤 마지막 입력을 ageMs 전으로 둔다
  void setInputAge(uint32_t ageMs) { g_ulLastKeyInput = millis() - ageMs; }
  bool standby() { return g_bStandby; }
  void endStandby() { g_bStandby = false; }
  void reportStandbyExpired() { g_bStandbyExpired = true; }
  //  대기에서 깨운 버튼 누름을 절전 요청으로 처리하지 않는다
  void cancelSleepButton() { g_bTurnOff = false; }
  bool displayPreference() { return g_bPrefDisplay; }
}

// 이 모듈의 설정 값
#define   SYSTEM_PERIOD_MS          10
#define   BATTERY_MEASURE_PERIOD_MS 1000
#define   BUTTON_DEBOUNCE_MS      50
//  누른 채로 잠들면 GPIO0 깨우기가 곧바로 다시 켜므로 뗄 때까지 기다린다. 계속 눌린 경우의 한도
#define   BUTTON_RELEASE_TIMEOUT_MS 5000
//  절전 안내를 보여 주는 시간과, UI 태스크가 안내를 그릴 때까지 기다리는 한도
#define   SLEEP_NOTICE_MS         1000
#define   SLEEP_NOTICE_WAIT_MS    300
//  화면 모드를 바꿨을 때 안내를 보여 주는 시간
#define   DISPLAY_MODE_NOTICE_MS  1000
//  GPIO35를 이만큼 누르고 있으면 안내를 띄우고, 떼면 페어링을 지운다
#define   FORGET_HOLD_MS          8000
#define   FORGET_WAIT_MS          2000
#define   FORGET_NOTICE_MS        1500
//  GPIO35와 GPIO0을 함께 이만큼 누르면 업데이트 모드로 재시작한다
#define   UPDATE_HOLD_MS          5000
//  업데이트 모드: 배터리로만 동작할 때 필요한 전압, 업로드가 없을 때 일반 모드로 돌아가는 시간
#define   UPDATE_MIN_MV           3700
//  무선으로 받은 새 펌웨어가 이만큼 동작하면 정상으로 확정한다. 그 전에 멈추면 이전 펌웨어로 돌아간다
#define   APP_VALID_AFTER_MS      10000
#define   ADDR_PREF_DISPLAY 2
//  기기 로그는 device_log.cpp. 10분마다 상태를 한 줄 남긴다
#define   LOG_HEARTBEAT_MS      (10UL*60*1000)
#define   SERIAL_COMMAND_DUMP_LOG 'l'

// 이 모듈에서만 쓰는 상태
//  외부 전원(충전 또는 USB)이 마지막으로 확인된 시각
static unsigned long g_ulLastExternalPower = 0;
//  버튼 두 개를 함께 눌렀거나 페어링 삭제를 준비한 동안에는 버튼 클릭 동작을 하지 않는다
static volatile bool g_bButtonComboUsed = false;
static volatile bool g_bForgetArmed = false;

Button2 button;


//  안내를 그리게 하고 읽을 시간을 준다
void showNotice(const char* szText, unsigned long ulHoldMs)
{
  Display::postNotice(szText);

  unsigned long ulStart = millis();
  while(!Display::noticeShown() && millis() - ulStart < SLEEP_NOTICE_WAIT_MS)
  {
    vTaskDelay(pdMS_TO_TICKS(UI_MIN_FRAME_MS));
  }
  vTaskDelay(pdMS_TO_TICKS(ulHoldMs));
}


//  무선으로 받은 펌웨어를 정상으로 확정한다. USB로 올린 펌웨어에서는 아무 일도 하지 않는다
void markAppValid()
{
  esp_ota_mark_app_valid_cancel_rollback();
}


//  딥슬립 공통 절차. USB 칩과 키보드 전원을 끄고 깨어날 조건을 정한 뒤 잠든다
static void enterDeepSleep(EventLog::Type event, int32_t value, bool bSoftOff)
{
  //  절전까지 왔다면 이 펌웨어는 동작한다. 확정하지 않으면 깨어날 때 이전 펌웨어로 돌아간다
  markAppValid();

  Serial.println("STOP");
  DeviceLog::log(event, value);
  DeviceLog::flush();
  stopUsbTask();
  UsbHost::powerDown();
  PowerControl::prepareDeepSleepOutputs();
  PowerControl::configureDeepSleepWake(bSoftOff);
  esp_deep_sleep_start();
}


void turnOff()
{
  //  대기 시간이 끝나 잠드는 경우에는 화면을 켜지 않는다
  if(!g_bStandby)
  {
    showNotice(STR_SLEEP_NOTICE, SLEEP_NOTICE_MS);
  }
  waitForButtonsReleased();
  enterDeepSleep(g_bTurnOff ? EventLog::SLEEP_BUTTON : EventLog::SLEEP_IDLE, 0, false);
}


//  v2 전원 스위치를 끈 경우. 스위치를 켤 때만 깨어난다. 부팅할 때 꺼져 있었으면 안내 없이 잠든다
void powerOff(bool bAtBoot)
{
  if(!bAtBoot)
  {
    showNotice(STR_POWER_OFF_NOTICE, SLEEP_NOTICE_MS);
  }
  enterDeepSleep(EventLog::POWER_SWITCH_OFF, bAtBoot ? 1 : 0, true);
}


//  키로 깨울 수 있는 키보드만 대기로 가고, 나머지는 버튼으로 깨우는 딥슬립으로 간다
void enterIdleState()
{
  if(UsbHost::keyWakeSupported() && UsbHost::keyboardAttached())
  {
    g_bStandby = true;
  }
  else
  {
    turnOff();
  }
}


void updateTimers()
{
  //  USB 태스크가 언제든 끼어들 수 있으므로 시각을 먼저 읽고 millis()를 부른다.
  //  순서가 바뀌면 뺄셈이 음수가 되어 곧바로 절전에 들어갈 수 있다.
  unsigned long ulLastKey = g_ulLastKeyInput;
  unsigned long ulNow = millis();

  //  외부 전원이 있는 동안은 자동 절전하지 않아 BLE가 켜져 있다.
  //  전원 버튼으로 끄는 것은 그대로 동작하고, 전원이 빠지면 그때부터 시간을 센다.
  bool bIdleTimeout = ulNow - ulLastKey > TIMER_TO_SLEEP
    && ulNow - g_ulLastExternalPower > TIMER_TO_SLEEP;

  if(g_bTurnOff && !isSleepButtonConfirmed())
  {
    g_bTurnOff = false;
  }

  if(g_bTurnOff || g_bStandbyExpired)
  {
    turnOff();
  }
  else if(bIdleTimeout && !g_bStandby)
  {
    enterIdleState();
  }

  applyBlePower();
}


//  외부 전원 판단은 바로 하고, 잔량은 평균과 히스테리시스로 흔들림을 줄인다
void measureBattery()
{
  int nMillivolts = Battery::readMillivolts();
  bool bPrevCharge = g_bMeasuredCharge;
  g_bMeasuredCharge = MIN_EXTERNAL_POWER_MV <= nMillivolts;

  //  외부 전원이 들어오거나 빠지면 전압이 크게 바뀌므로 지난 값을 버린다
  if(g_bMeasuredCharge != bPrevCharge)
  {
    g_batteryAverage.reset();
    g_batteryHysteresis.reset();
    //  기록은 전압 × 100 단위로 남긴다
    DeviceLog::log(g_bMeasuredCharge ? EventLog::POWER_ON : EventLog::POWER_OFF, nMillivolts / 10);
  }

  int nAverage = g_batteryAverage.add(nMillivolts);
  g_nMeasuredMillivolts = nAverage;
  g_nMeasuredBattery = g_batteryHysteresis.update(Battery::levelPercent(nAverage));

  if(g_bMeasuredCharge)
  {
    g_ulLastExternalPower = millis();
  }
}


//  깨운 버튼이 절전이나 슬롯 변경으로 처리되지 않게 뗄 때까지 기다린다
//  직렬 포트의 DTR처럼 계속 눌린 것으로 보이는 경우에 멈추지 않게 한도를 둔다
void waitForButtonsReleased()
{
  unsigned long ulStart = millis();
  while((digitalRead(PIN_SLEEP_BUTTON) == LOW || digitalRead(BUTTON_PIN) == LOW)
    && millis() - ulStart < BUTTON_RELEASE_TIMEOUT_MS)
  {
    vTaskDelay(pdMS_TO_TICKS(BUTTON_DEBOUNCE_MS));
  }
  vTaskDelay(pdMS_TO_TICKS(BUTTON_DEBOUNCE_MS));
}


//  인터럽트는 뗄 때 튀는 신호에도 걸리므로 잠시 뒤에도 눌려 있을 때만 버튼으로 본다
bool isSleepButtonConfirmed()
{
  vTaskDelay(pdMS_TO_TICKS(BUTTON_DEBOUNCE_MS));
  //  GPIO35를 함께 누르면 업데이트 모드 조합이다
  return digitalRead(PIN_SLEEP_BUTTON) == LOW && digitalRead(BUTTON_PIN) == HIGH;
}




void handleSerialCommand()
{
  if(Serial.available() == 0)
  {
    return;
  }

  int nCommand = Serial.read();

  if(nCommand == SERIAL_COMMAND_DUMP_LOG)
  {
    DeviceLog::dump();
    return;
  }

  Diag::runCommand(nCommand);
}


void logHeartbeat()
{
  char szText[DeviceLog::TEXT_SIZE];
  //  메모리는 KB 단위로 지금 남은 양/부팅 뒤 가장 적었던 양
  snprintf(szText, sizeof(szText), "kbd=%d ready=%d heap=%u/%u", UsbHost::keyboardAttached(), bleHid.isReadyToSend(),
    (unsigned)(esp_get_free_heap_size() / 1024), (unsigned)(esp_get_minimum_free_heap_size() / 1024));
  DeviceLog::log(EventLog::HEARTBEAT, Battery::readMillivolts() / 10, szText);
}


//  키보드가 빠진 채 유예 시간이 지나면 재시작해 BLE가 꺼진 키보드 대기 상태로 돌아간다
void restartIfKeyboardAbsent()
{
  //  한 번도 인식하지 않았다면 BLE가 켜지지 않았으므로 재시작할 필요가 없다
  if(!UsbHost::bleNameReady() || UsbHost::keyboardAttached())
  {
    return;
  }

  //  시각을 먼저 읽고 millis()를 불러 뺄셈이 음수가 되지 않게 한다
  unsigned long ulDetachedAt = UsbHost::keyboardDetachedAt();

  if(millis() - ulDetachedAt > KEYBOARD_ABSENT_RESTART_MS)
  {
    Serial.println("Keyboard absent, restart");
    DeviceLog::log(EventLog::RESTART_NO_KEYBOARD);
    DeviceLog::flush();
    esp_sleep_enable_timer_wakeup(1);
    esp_deep_sleep_start();
  }
}


//  BLE 태스크에 페어링 삭제를 맡기고 결과를 보여 준 뒤 재시작한다
void forgetPairing()
{
  BleLink::requestForget();

  unsigned long ulStart = millis();
  while(BleLink::forgetPending() && millis() - ulStart < FORGET_WAIT_MS)
  {
    vTaskDelay(pdMS_TO_TICKS(BLE_WAIT_MS));
  }

  int nResult = BleLink::forgetResult();
  BleLink::cancelForget();
  DeviceLog::log(EventLog::PAIRING_FORGET, nResult);
  DeviceLog::flush();
  showNotice(nResult != 0 ? STR_FORGET_DONE : STR_FORGET_FAILED, FORGET_NOTICE_MS);
  if(nResult != 0)
  {
    esp_restart();
  }
  Display::clearNotice();
}


//  업데이트 모드로 재시작한다. 배터리로만 동작할 때 전압이 낮으면 하지 않는다
void requestUpdateMode()
{
  int nMillivolts = Battery::readMillivolts();
  if(nMillivolts < UPDATE_MIN_MV)
  {
    showNotice(STR_UPDATE_LOW_BATTERY, FORGET_NOTICE_MS);
    Display::clearNotice();
    return;
  }

  DeviceLog::log(EventLog::UPDATE_MODE, nMillivolts / 10);
  DeviceLog::flush();
  showNotice(STR_UPDATE_TITLE, SLEEP_NOTICE_MS);
  waitForButtonsReleased();
  Startup::requestUpdateBoot();
  esp_restart();
}


//  GPIO35 길게 누름(페어링 삭제)과 두 버튼 함께 누름(업데이트 모드)을 본다.
//  Button2의 클릭 처리 뒤에 불러야 뗄 때 표시를 지우기 전에 클릭 처리가 표시를 본다
void checkButtonHolds()
{
  static bool s_bComboHeld = false;
  static unsigned long s_ulComboAt = 0;
  static bool s_bHoldHeld = false;
  static unsigned long s_ulHoldAt = 0;

  bool bSleepButton = digitalRead(PIN_SLEEP_BUTTON) == LOW;
  bool bFrontButton = digitalRead(BUTTON_PIN) == LOW;
  unsigned long ulNow = millis();

  if(bSleepButton && bFrontButton)
  {
    g_bButtonComboUsed = true;
    if(!s_bComboHeld)
    {
      s_bComboHeld = true;
      s_ulComboAt = ulNow;
    }
    else if(ulNow - s_ulComboAt >= UPDATE_HOLD_MS)
    {
      requestUpdateMode();
      s_bComboHeld = false;
    }
  }
  else
  {
    s_bComboHeld = false;
  }

  if(bFrontButton && !bSleepButton && !g_bButtonComboUsed)
  {
    if(!s_bHoldHeld)
    {
      s_bHoldHeld = true;
      s_ulHoldAt = ulNow;
    }
    else if(!g_bForgetArmed && ulNow - s_ulHoldAt >= FORGET_HOLD_MS)
    {
      g_bForgetArmed = true;
      Display::postNotice(STR_FORGET_HINT);
    }
  }
  else if(!bFrontButton)
  {
    s_bHoldHeld = false;
    if(g_bForgetArmed)
    {
      forgetPairing();
      g_bForgetArmed = false;
    }
  }

  if(!bSleepButton && !bFrontButton)
  {
    g_bButtonComboUsed = false;
  }
}


void systemTask(void* param)
{
  bool bAppValid = false;

  unsigned long ulLastMeasure = millis();
  unsigned long ulLastHeartbeat = millis();

  esp_task_wdt_add(NULL);

  while(1)
  {
    esp_task_wdt_reset();

    if(PowerControl::switchOff(millis()))
    {
      powerOff(false);
    }

    //  깨운 버튼을 클릭으로 처리하지 않게 대기가 끝난 뒤에 본다
    if(!g_bStandby)
    {
      button.loop();
      checkButtonHolds();
    }

    if(!bAppValid && millis() >= APP_VALID_AFTER_MS)
    {
      markAppValid();
      bAppValid = true;
    }

    if(millis() - ulLastMeasure >= BATTERY_MEASURE_PERIOD_MS)
    {
      measureBattery();
      ulLastMeasure = millis();
    }

    updateTimers();
    restartIfKeyboardAbsent();

    Diag::printStatsIfDue(millis());

    if(millis() - ulLastHeartbeat >= LOG_HEARTBEAT_MS)
    {
      logHeartbeat();
      ulLastHeartbeat = millis();
    }

    handleSerialCommand();
    DeviceLog::flush();

    vTaskDelay(pdMS_TO_TICKS(SYSTEM_PERIOD_MS));
  }
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 
//  화면 모드(항상 켜짐, 자동 꺼짐)를 바꿔 저장하고 바뀐 모드를 잠깐 보여 준다
void savePreferenceDisplay()
{
  g_bPrefDisplay = !g_bPrefDisplay;

  EEPROM.write(ADDR_PREF_DISPLAY, g_bPrefDisplay);
  EEPROM.commit();

  showNotice(g_bPrefDisplay ? STR_DISPLAY_MODE_ALWAYS_ON : STR_DISPLAY_MODE_AUTO_OFF, DISPLAY_MODE_NOTICE_MS);
  Display::clearNotice();
}


void loadPreferenceDisplay()
{
  g_bPrefDisplay = EEPROM.read(ADDR_PREF_DISPLAY);

  Serial.print("loadPreferenceDisplay() ");
  Serial.println(g_bPrefDisplay);
  
}


String convertToString(uint8_t* str)
{
  return String((char*)str);
}


//  다른 버튼 동작에 쓰인 누름이면 클릭으로 처리하지 않는다
bool isButtonGestureUsed()
{
  return g_bButtonComboUsed || g_bForgetArmed;
}


void clickBtn(Button2& btn)
{
  if(isButtonGestureUsed())
  {
    return;
  }
  int nTimes = 0;
  
  switch(btn.getClickType())
  {
    case SINGLE_CLICK:
      nTimes = 1;
      break;
    case DOUBLE_CLICK:
      nTimes = 2;
      break;
  }

  int nDevice = EEPROM.read(0);

  for(int i = 0; i < nTimes; i++)
  {
    nDevice++;

    if(MAXDEVICE <= nDevice)
    {
      nDevice = 0;
    }
  }

  EEPROM.write(0, nDevice);
  EEPROM.commit();

  DeviceLog::log(EventLog::SLOT_CHANGE, nDevice);
  DeviceLog::flush();

  //  슬롯이 바뀌면 BLE 주소가 바뀌므로 다시 시작한다
  esp_sleep_enable_timer_wakeup(1);
  esp_deep_sleep_start();
}


void longclickBtn(Button2& btn)
{
  if(isButtonGestureUsed())
  {
    return;
  }
  savePreferenceDisplay();
}


//  플래시 작업 중에도 불릴 수 있어 IRAM에 둔다
void IRAM_ATTR onPowerButton()
{
  g_bTurnOff = true;
}
