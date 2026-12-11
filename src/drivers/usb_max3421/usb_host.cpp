// 키보드 인식, 키 리포트를 큐에 넣기, 대기 진입과 복귀, USB 태스크
#include "app/app.h"

// 이 모듈이 소유하는 상태. 다른 모듈은 아래 함수로만 읽고 바꾼다
//  키보드 인식 상태. USB 태스크가 쓰고 BLE, 시스템 태스크가 읽는다
static volatile bool g_bKeyboardAttached = false;
static volatile unsigned long g_ulKeyboardDetachedAt = 0;
//  USB 태스크가 키보드를 인식할 때 정한다
static volatile bool g_bKeyWakeSupported = false;
//  부팅 후 키보드를 처음 인식해 BLE 이름이 정해졌는지 나타낸다
static volatile bool g_bBleNameReady = false;
static char g_szBleName[BleName::MAX_LEN + 1] = {0};
RTC_DATA_ATTR static int nInitialed = 0;
//  호스트가 마지막으로 보낸 잠금 키 LED. 키보드를 새로 인식하면 다시 보낸다
static uint8_t g_uHostLeds = 0;
//  LED 전달이 실패하거나 느렸던 키보드에는 더 보내지 않는다. 새로 인식하면 다시 시도한다
static bool g_bLedForwardOff = false;

namespace UsbHost
{
  bool keyboardAttached() { return g_bKeyboardAttached; }
  unsigned long keyboardDetachedAt() { return g_ulKeyboardDetachedAt; }
  bool keyWakeSupported() { return g_bKeyWakeSupported; }
  bool bleNameReady() { return g_bBleNameReady; }
  const char* bleName() { return g_szBleName; }

  //  절전 직전에 USB 칩을 리셋하고 절전 상태로 둔다. 부팅하면 Init()의 칩 리셋이 USBCTL을 지워 풀린다.
  //  USB 태스크를 먼저 세운 뒤 부른다
  void powerDown()
  {
    MAX3421_RESET
    Usb.regWr(rUSBCTL, bmPWRDOWN);
  }
}

// 이 모듈의 설정 값
//  키보드 신호로 깨어났는데 입력이 없으면 이 시간 뒤 다시 대기한다
#define   TIMER_WAKE_NO_INPUT     60000UL
#define   PIN_MAX3421_INT         17
//  USB 규격이 재개 뒤 장치에 주는 복구 시간
#define   USB_RESUME_RECOVERY_MS  10
//  인식 오류 상태가 이만큼 이어지면 버스를 리셋해 다시 인식한다. 응답하지 않는 키보드는 뽑아야 하므로 횟수를 제한한다
#define   USB_ERROR_RETRY_MS      2000
#define   USB_ERROR_RETRY_MAX     5
//  키보드가 없는 동안 버스 상태를 직접 확인하는 간격. 연결 감지 인터럽트를 놓쳐도 찾게 한다
#define   USB_PROBE_PERIOD_MS     1000
//  다시 인식시킬 때 키보드 전원을 끊는 시간 (v2). 허브가 든 키보드도 전원이 완전히 빠지도록 넉넉히 둔다
#define   KEYBOARD_POWER_CYCLE_MS 500
//  라이브러리 전송 시간 초과 뒤 곧바로 다시 인식시키는 최대 횟수. 넘으면 USB 오류로 두어 느린 복구(USB_RETRY_MS 간격)로 넘긴다
#define   USB_FAST_RESTART_MAX    5
//  키보드가 이만큼 붙어 있으면 안정된 것으로 보고 위 횟수를 다시 센다
#define   USB_STABLE_ATTACH_MS    10000
//  빠른 재인식을 느린 복구와 구분하는 기기 로그 글자
#define   USB_RETRY_FAST_TEXT     "fast"
//  다시 인식시킬 때 USB 칩이 발진하지 않으면 USB_ERROR에 남기는 값
#define   USB_ERROR_CHIP_RESET    0xC0
//  버스 표본 요청이 끝나기를 기다리는 한도
#define   USB_SAMPLE_WAIT_MS      5
//  LED 전달이 이보다 오래 걸리면 기록하고 그 키보드에는 더 보내지 않는다
#define   LED_FORWARD_SLOW_MS     100
//  USB 태스크의 한 바퀴가 이보다 오래 걸리면 기록한다. 같은 기록은 이 간격보다 자주 남기지 않는다
#define   USB_SLOW_MS             200
#define   USB_SLOW_LOG_GAP_MS     10000
//  연결 감지 플래그가 계속 서 있어도 부팅·절전 기록이 밀리지 않게 한다
#define   USB_IRQ_LOG_GAP_MS      (60UL * 1000)
//  잠들기 전에 로그 쓰기와 화면 끄기가 끝날 시간을 둔다
#define   STANDBY_SETTLE_MS       200
//  USB 태스크가 멈췄다고 알릴 때까지 기다리는 한도
#define   USB_STOP_WAIT_MS        200
//  USB 문자열 디스크립터를 받을 크기. 제품명 길이 한도보다 길면 된다
#define   USB_STRING_BUF_SIZE   64

// 이 모듈에서만 쓰는 상태
static UiKeyState g_usbKeyState = {0, 0, 0};
//  링커가 지우지 않도록 부팅 때 직렬로 한 번 출력한다
//  절전 직전에 USB 칩을 리셋하기 전에 USB 태스크를 멈춘다
static volatile bool g_bUsbStopRequest = false;
static volatile bool g_bUsbStopped = false;

static const ConsumerKey CONSUMER_KEYS[] = CONSUMER_KEY_TABLE;


void pushQueueItem(QueuedReport& item)
{
  //  BLE 태스크가 큐를 비울 때까지 더 넣지 않는다
  if(g_bKeyQueueOverflow)
  {
    return;
  }

  item.pushedMs = millis();

  if(xQueueSendToBack(g_keyQueue, &item, 0) != pdTRUE)
  {
    g_bKeyQueueOverflow = true;
  }
  Diag::countPushed();
}


void pushKeyReport(const KeyReport& report)
{
  static TranslatedReport prev;

  g_bKeysHeld = !KeyGate::isEmptyReport((const uint8_t*)&report, sizeof(KeyReport));

  TranslatedReport next;
  KeyTranslate::translate((const uint8_t*)&report, CONSUMER_KEYS, sizeof(CONSUMER_KEYS) / sizeof(CONSUMER_KEYS[0]), next);

  bool bMediaChanged = memcmp(next.media, prev.media, sizeof(next.media)) != 0;
  bool bKeysChanged = memcmp(next.keys, prev.keys, sizeof(next.keys)) != 0;
  prev = next;

  QueuedReport item;
  memset(&item, 0, sizeof(item));

  if(bMediaChanged)
  {
    memcpy(item.media, next.media, sizeof(item.media));
    item.bMedia = true;
    pushQueueItem(item);
    item.bMedia = false;
  }

  //  볼륨 키만 바뀌었으면 같은 키보드 리포트를 다시 보내지 않는다
  if(bKeysChanged || !bMediaChanged)
  {
    memcpy(&item.report, next.keys, sizeof(item.report));
    pushQueueItem(item);
  }
}


void postUsbKeyState()
{
  xQueueOverwrite(g_uiMailbox, &g_usbKeyState);
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////
//  Keyboard Report Parser class implementations
void KbdRptParser::OnKeyReport(KBDINFO* buf)
{
  //  USB 태스크에서는 큐에 넣기만 하고 화면과 BLE를 기다리지 않는다
  pushKeyReport(*(KeyReport*)buf);
}


void KbdRptParser::OnControlKeysChanged(uint8_t before, uint8_t after) {
  g_usbKeyState.modifiers = after;
  postUsbKeyState();
  System::markKeyInput();
}


void KbdRptParser::OnKeyDown(uint8_t mod, uint8_t key)
{
  g_usbKeyState.keyModifiers = mod;
  g_usbKeyState.key = key;
  postUsbKeyState();
  System::markKeyInput();
}


void KbdRptParser::OnKeyUp(uint8_t mod, uint8_t key)
{
  g_usbKeyState.key = 0;
  postUsbKeyState();
  System::markKeyInput();
}



////////////////////////////////////////////////////////////////////////////////////////////////////////////
//  Global Objects
USB   Usb;
//  허브를 거친 키보드도 인식한다
USBHub  Hub(&Usb);

#ifdef HIDCOMPOSITE
HIDBoot<USB_HID_PROTOCOL_KEYBOARD>  HidComposite(&Usb);
#endif  //HIDCOMPOSITE
HIDBoot<USB_HID_PROTOCOL_KEYBOARD>  HidKeyboard(&Usb);


KbdRptParser Prs;


//  USB 태스크가 리셋 중인 칩과 통신하면 전송 시간 초과(5초)까지 기다리며,
//  우선순위가 높아 그동안 이 태스크가 멈춘다. 리셋 전에 USB 태스크를 세운다
void stopUsbTask()
{
  g_bUsbStopRequest = true;

  unsigned long ulStart = millis();
  while(!g_bUsbStopped && millis() - ulStart < USB_STOP_WAIT_MS)
  {
    vTaskDelay(pdMS_TO_TICKS(1));
  }
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////
//  태스크

//  키보드를 뽑으면 뗌 리포트가 오지 않으므로 직접 넣어 키가 끼지 않게 한다
void handleUsbDetach()
{
  KeyReport released;
  memset(&released, 0, sizeof(released));
  pushKeyReport(released);

  memset(&g_usbKeyState, 0, sizeof(g_usbKeyState));
  postUsbKeyState();

  g_bKeyWakeSupported = false;
  DeviceLog::log(EventLog::KEYBOARD_DETACH);

  //  시스템 태스크가 시각을 읽기 전에 기록되도록 시각을 먼저 쓴다
  g_ulKeyboardDetachedAt = millis();
  g_bKeyboardAttached = false;
}


//  키보드의 USB 주소를 돌려준다. 없으면 0이다.
//  먼저 등록된 드라이버가 키보드를 잡으므로 두 드라이버를 모두 본다
//  호스트의 잠금 키 상태를 화면 글자와 키보드 LED에 반영한다. USB 칩을 다루므로 USB 태스크에서만 부른다.
//  LED가 없는 키보드는 요청을 거절할 수 있어 결과는 보지 않는다
//  LED가 없는 키보드는 요청을 거절하거나 응답하지 않을 수 있다. 응답이 없으면 전송 시간 초과까지
//  USB 태스크가 다른 일을 못 하므로, 실패하거나 느리면 기록하고 그 키보드에는 더 보내지 않는다
void applyHostLeds()
{
  Prs.setLockLeds(g_uHostLeds);
  if(g_bLedForwardOff)
  {
    return;
  }

  uint8_t uLeds = g_uHostLeds;
  uint8_t uCode = 0;
  unsigned long ulStart = millis();
#ifdef HIDCOMPOSITE
  if(HidComposite.isReady())
  {
    uCode = HidComposite.SetReport(0, 0, 2, 0, 1, &uLeds);
  }
  else
#endif  //HIDCOMPOSITE
  if(HidKeyboard.isReady())
  {
    uCode = HidKeyboard.SetReport(0, 0, 2, 0, 1, &uLeds);
  }
  else
  {
    return;
  }

  unsigned long ulElapsed = millis() - ulStart;
  if(uCode != 0 || ulElapsed > LED_FORWARD_SLOW_MS)
  {
    char szText[DeviceLog::TEXT_SIZE];
    snprintf(szText, sizeof(szText), "ms=%lu", ulElapsed);
    DeviceLog::log(EventLog::USB_LED_FAIL, uCode, szText);
    g_bLedForwardOff = true;
  }
}


uint8_t getKeyboardAddress()
{
#ifdef HIDCOMPOSITE
  if(HidComposite.isReady())
  {
    return HidComposite.GetAddress();
  }
#endif  //HIDCOMPOSITE

  return HidKeyboard.isReady() ? HidKeyboard.GetAddress() : 0;
}


//  키보드의 제품명을 읽는다. 실패하면 빈 문자열로 두어 기본 이름을 쓰게 한다
void readKeyboardProduct(char* szOut, size_t outSize)
{
  szOut[0] = 0;

  uint8_t uAddress = getKeyboardAddress();
  USB_DEVICE_DESCRIPTOR desc;

  if(Usb.getDevDescr(uAddress, 0, sizeof(desc), (uint8_t*)&desc) != 0 || desc.iProduct == 0)
  {
    return;
  }

  uint8_t aBuf[USB_STRING_BUF_SIZE];
  memset(aBuf, 0, sizeof(aBuf));

  //  0번 문자열에는 장치가 지원하는 언어 ID가 들어 있다
  if(Usb.getStrDescr(uAddress, 0, 4, 0, 0, aBuf) != 0 || aBuf[0] < 4)
  {
    return;
  }

  uint16_t uLanguage = aBuf[2] | (aBuf[3] << 8);
  memset(aBuf, 0, sizeof(aBuf));

  if(Usb.getStrDescr(uAddress, 0, sizeof(aBuf), desc.iProduct, uLanguage, aBuf) != 0)
  {
    return;
  }

  BleName::fromUsbString(aBuf, sizeof(aBuf), szOut, outSize);
}


//  키보드가 키 입력으로 깨우기를 지원하는지 읽는다. 읽지 못하면 지원하지 않는 것으로 둔다
bool readKeyWakeSupport()
{
  uint8_t uAddress = getKeyboardAddress();
  USB_CONFIGURATION_DESCRIPTOR conf;

  if(Usb.getConfDescr(uAddress, 0, sizeof(conf), 0, (uint8_t*)&conf) != 0)
  {
    return false;
  }

  return StandbyPolicy::supportsKeyWake(conf.bmAttributes, uAddress);
}


void handleKeyboardAttach()
{
  g_bKeyWakeSupported = readKeyWakeSupport();
  g_bKeyboardAttached = true;
  DeviceLog::log(EventLog::KEYBOARD_ATTACH, g_bKeyWakeSupported ? 1 : 0);
  g_bLedForwardOff = false;
  applyHostLeds();

  //  이름은 부팅 후 처음 인식할 때 한 번만 정한다. 다른 키보드로 바꾸면 다음 부팅에 반영된다
  if(g_bBleNameReady)
  {
    return;
  }

  char szProduct[BleName::MAX_LEN + 1];
  readKeyboardProduct(szProduct, sizeof(szProduct));
  BleName::compose(szProduct, STR_BLE_NAME_FALLBACK, STR_BLE_NAME_NUMBER_PREFIX, Startup::slot(), g_szBleName, sizeof(g_szBleName));

  g_bBleNameReady = true;
}


//  부팅할 때처럼 처음부터 다시 인식시킨다.
//  키보드가 연결된 상태로 보이면 라이브러리가 드라이버를 해제하지 않으므로 직접 해제한다.
//  버스 리셋만으로는 키보드를 바꿔 꽂은 뒤 허브 상태 확인의 토글 오류가 계속됐고 재시작하면 나았다(2026-12-11).
//  그래서 USB 칩을 리셋해 레지스터까지 처음 상태로 돌리고, v2는 키보드 전원도 잠깐 끊는다
void restartUsbEnumeration()
{
  Hub.Release();
#ifdef HIDCOMPOSITE
  HidComposite.Release();
#endif  //HIDCOMPOSITE
  HidKeyboard.Release();
  PowerControl::cycleKeyboardPower(KEYBOARD_POWER_CYCLE_MS);
  MAX3421_RESET
  if(Usb.Init() == -1)
  {
    DeviceLog::log(EventLog::USB_ERROR, USB_ERROR_CHIP_RESET);
  }
  Usb.setUsbTaskState(USB_DETACHED_SUBSTATE_INITIALIZE);
}


//  재개 뒤 응답하지 않는 키보드가 있어 버스를 리셋해 다시 인식시킨다
void reenumerateIfKeyboardSilent(uint8_t uAddress)
{
  USB_DEVICE_DESCRIPTOR desc;

  vTaskDelay(pdMS_TO_TICKS(USB_RESUME_RECOVERY_MS));
  uint8_t uCode = Usb.getDevDescr(uAddress, 0, sizeof(desc), (uint8_t*)&desc);
  if(uCode == 0)
  {
    return;
  }

  DeviceLog::log(EventLog::USB_ERROR, uCode);
  restartUsbEnumeration();
}


//  USB 칩은 이 태스크만 다루므로 진입과 복귀를 모두 여기서 한다
void runStandby()
{
  uint8_t uAddress = getKeyboardAddress();
  uint8_t uFeature = uAddress == 0 ? hrNAK : Usb.ctrlReq(uAddress, 0, bmREQ_SET, USB_REQUEST_SET_FEATURE,
    USB_FEATURE_DEVICE_REMOTE_WAKEUP, 0, 0, 0, 0, NULL, NULL);

  //  깨우기를 켜지 못하면 키로 깨어날 수 없다. 대기를 풀면 시스템 태스크가 딥슬립으로 보낸다
  if(uFeature != 0)
  {
    g_bKeyWakeSupported = false;
    System::endStandby();
    return;
  }

  while(!BleLink::stopped())
  {
    vTaskDelay(pdMS_TO_TICKS(BLE_WAIT_MS));
  }

  DeviceLog::log(EventLog::STANDBY_ENTER);

  uint8_t uMode = Usb.regRd(rMODE);
  uint8_t uHien = Usb.regRd(rHIEN);

  pinMode(PIN_MAX3421_INT, INPUT_PULLUP);
  UsbSuspend::suspend(Usb, uMode);
  vTaskDelay(pdMS_TO_TICKS(STANDBY_SETTLE_MS));
  Usb.regWr(rHIRQ, bmRWUIRQ | bmCONDETIRQ | bmFRAMEIRQ | bmBUSEVENTIRQ);

  const UsbSuspend::WakePins pins = {PIN_MAX3421_INT, PIN_SLEEP_BUTTON, BUTTON_PIN, PowerControl::switchPin()};
  StandbyPolicy::WakeCause cause = UsbSuspend::sleepUntilWake(pins, TIMER_STANDBY_TO_SLEEP);
  PowerControl::configureDeepSleepWake(false);
  DeviceLog::log(EventLog::STANDBY_EXIT, cause);

  //  외부 전원이 있으면 자동 절전하지 않는다는 규칙을 대기 시간이 끝날 때도 지킨다
  if(cause == StandbyPolicy::WAKE_TIMER && Battery::readMillivolts() < MIN_EXTERNAL_POWER_MV)
  {
    System::reportStandbyExpired();
    esp_task_wdt_delete(NULL);
    while(1)
    {
      vTaskDelay(portMAX_DELAY);
    }
  }

  UsbSuspend::resume(Usb, uMode, uHien);
  reenumerateIfKeyboardSilent(uAddress);

  if(cause == StandbyPolicy::WAKE_BUTTON)
  {
    waitForButtonsReleased();
  }
  System::cancelSleepButton();
  attachInterrupt(digitalPinToInterrupt(PIN_SLEEP_BUTTON), onPowerButton, FALLING);

  System::setInputAge(StandbyPolicy::inputAgeAfterWake(cause, TIMER_TO_SLEEP, TIMER_WAKE_NO_INPUT));
  System::endStandby();
}


#ifdef W2B_USB_DIAG
// 진단 빌드: USB 칩 레지스터를 읽고 써서 SPI 연결 문제와 발진 문제를 구분한다.
// REV가 0x12/0x13이면 읽기(SCK, MISO, SS)는 된다. 쓰고 읽은 값이 같으면 MOSI도 된다.
// USBIRQ의 b0(OSCOKIRQ)가 1이면 발진이 시작된 것이다
static void usbDiagReport()
{
  const uint8_t patterns[] = {0x5A, 0xA5};
  uint8_t readBack[2];

  for(size_t i = 0; i < 2; i++)
  {
    Usb.regWr(rPERADDR, patterns[i]);
    readBack[i] = Usb.regRd(rPERADDR);
  }
  Usb.regWr(rPERADDR, 0);

  Serial.printf("USB_DIAG REV=0x%02X USBIRQ=0x%02X USBCTL=0x%02X WR5A=0x%02X WRA5=0x%02X\n",
                Usb.regRd(rREVISION), Usb.regRd(rUSBIRQ), Usb.regRd(rUSBCTL), readBack[0], readBack[1]);
}
#endif  // W2B_USB_DIAG

//  라이브러리 전송 시간 초과가 새로 났으면 위치와 USB 상태를 기록한다. 값은 라이브러리의 위치 번호다 (docs/Build.md)
static void logXferTimeout(uint16_t& uLogged)
{
  if(Usb.getXferTimeoutCount() == uLogged)
  {
    return;
  }
  char szText[DeviceLog::TEXT_SIZE];
  snprintf(szText, sizeof(szText), "state=%02X", Usb.getUsbTaskState());
  DeviceLog::log(EventLog::USB_TRANSFER_TIMEOUT, Usb.getXferTimeoutSite(), szText);
  uLogged = Usb.getXferTimeoutCount();
}

void usbTask(void* param)
{
  Serial.println("Start Keyboard Sys");

  if(!nInitialed)
  {
    for(size_t i = 0; i < 2; i++)
    {
      MAX3421_RESET

      if(Usb.Init() == -1)
      {
        Serial.println("OSC did not start.");
      }
#ifdef W2B_USB_DIAG
      usbDiagReport();
#endif
      vTaskDelay(200);
#ifdef HIDCOMPOSITE
      HidComposite.SetReportParser(0, &Prs);
#endif  //HIDCOMPOSITE
      HidKeyboard.SetReportParser(0, &Prs);

      for(int j = 0; j < 100; j++)
      {
        Usb.Task();
      }

      nInitialed = true;
      Serial.println("Keyboard Sys Started");
    }
  }
  else
  {
    MAX3421_RESET

    if(Usb.Init() == -1)
    {
      Serial.println("OSC did not start.");
    }

    vTaskDelay(200);

#ifdef HIDCOMPOSITE
    HidComposite.SetReportParser(0, &Prs);
#endif  //HIDCOMPOSITE
    HidKeyboard.SetReportParser(0, &Prs);

    Serial.println("Keyboard Sys Already Started");
  }

  bool bPrevKeyboard = false;
  bool bPrevUsbError = false;
  UsbRecovery recovery(USB_ERROR_RETRY_MS, USB_ERROR_RETRY_MAX);
  unsigned long ulLastProbe = millis();
  unsigned long ulLastSlowLog = 0;
  //  첫 발생은 부팅 직후에도 기록한다. 부호 없는 시각 차는 millis() 순환도 처리한다
  unsigned long ulLastIrqLog = millis() - USB_IRQ_LOG_GAP_MS;
  uint16_t uLoggedTimeouts = Usb.getXferTimeoutCount();
  uint8_t uFastRestarts = 0;
  unsigned long ulAttachedAt = millis();
  esp_task_wdt_add(NULL);

  while(1)
  {
    //  매 바퀴 워치독에 살아 있음을 알린다
    esp_task_wdt_reset();
    unsigned long ulLoopStart = millis();

    if(g_bUsbStopRequest)
    {
      g_bUsbStopped = true;
      //  잠들기 직전에 멈추는 것이므로 워치독 감시에서 뺀다
      esp_task_wdt_delete(NULL);
      while(1)
      {
        vTaskDelay(portMAX_DELAY);
      }
    }

    if(System::standby())
    {
      runStandby();
    }

    //  INT 핀으로 연결 변화를 알아채지 못한 일이 있어, 연결 감지 플래그를 레지스터에서 직접 확인한다.
    //  핀이 높은데 플래그가 서 있으면 핀으로는 놓쳤을 경우라 기록한다
    if(Usb.regRd(rHIRQ) & bmCONDETIRQ)
    {
      if(digitalRead(PIN_MAX3421_INT) == HIGH && ulLoopStart - ulLastIrqLog >= USB_IRQ_LOG_GAP_MS)
      {
        DeviceLog::log(EventLog::USB_IRQ_POLLED, Usb.getUsbTaskState());
        ulLastIrqLog = ulLoopStart;
      }
      Usb.IntHandler();
    }

    //  라이브러리가 끝없이 기다리던 전송을 제한으로 끊었으면(허브 상태 확인 등) 인식 상태가 어긋난 것이라
    //  곧바로 처음부터 다시 인식시킨다. 횟수를 넘으면 오류로 두어 아래의 느린 복구로 넘긴다.
    //  LED 전달의 시간 초과는 그쪽에서 따로 처리한다
    uint16_t uTimeoutsBefore = Usb.getXferTimeoutCount();
    Usb.Task();
    if(Usb.getXferTimeoutCount() != uTimeoutsBefore)
    {
      logXferTimeout(uLoggedTimeouts);
      if(uFastRestarts < USB_FAST_RESTART_MAX)
      {
        uFastRestarts++;
        DeviceLog::log(EventLog::USB_RETRY, uFastRestarts, USB_RETRY_FAST_TEXT);
        restartUsbEnumeration();
      }
      else
      {
        Usb.setUsbTaskState(USB_STATE_ERROR);
      }
    }
    if(Diag::takeUsbErrorRequest())
    {
      Usb.setUsbTaskState(USB_STATE_ERROR);
    }

    //  호스트가 잠금 키 상태를 바꾸면 키보드 LED에 전달한다 (B21)
    if(bleHid.takeLeds(&g_uHostLeds))
    {
      applyHostLeds();
    }

    //  LED 전달에서 난 시간 초과도 기록한다
    logXferTimeout(uLoggedTimeouts);

    //  허브가 있으면 USB 상태만으로는 키보드 유무를 알 수 없어 키보드 드라이버 상태를 본다
    bool bKeyboard = getKeyboardAddress() != 0;
    if(bKeyboard && !bPrevKeyboard)
    {
      handleKeyboardAttach();
      recovery.reset();
      ulAttachedAt = millis();
    }
    //  인식한 뒤 오래 붙어 있으면 빠른 재인식 횟수를 다시 센다
    if(bKeyboard && millis() - ulAttachedAt >= USB_STABLE_ATTACH_MS)
    {
      uFastRestarts = 0;
    }
    else if(!bKeyboard && bPrevKeyboard)
    {
      handleUsbDetach();
      //  실제로 뽑아 버스가 비었으면, 다음에 꽂을 장치를 부팅 직후처럼 깨끗한 상태에서 인식하게 한다.
      //  다른 키보드로 바꿔 꽂으면 앞 장치의 상태가 남아 허브 상태 확인이 실패하고 재시작해야 나았다(2026-12-11).
      //  다시 인식시키느라 드라이버를 해제한 경우는 장치가 꽂혀 있어 여기에 오지 않는다
      if(Usb.getVbusState() == SE0)
      {
        DeviceLog::log(EventLog::USB_RETRY, 0);
        restartUsbEnumeration();
        uFastRestarts = 0;
      }
    }
    bPrevKeyboard = bKeyboard;

    bool bUsbError = Usb.getUsbTaskState() == USB_STATE_ERROR;
    if(bUsbError && !bPrevUsbError)
    {
      DeviceLog::log(EventLog::USB_ERROR);
    }
    bPrevUsbError = bUsbError;

    //  꽂았는데 감지하지 못한 일이 있어, 장치를 기다리는 동안 버스 상태를 직접 읽는다.
    //  꽂는 순간 접점이 튀어 비정상(SE1)으로 읽히면 라이브러리가 그 상태에 머물고 다시 읽지 않으므로,
    //  비정상 상태에서도 읽어 정상(FS, LS)으로 바뀌면 인식 절차가 이어지게 한다
    uint8_t uTaskState = Usb.getUsbTaskState();
    bool bWaitingForBus = uTaskState == USB_DETACHED_SUBSTATE_WAIT_FOR_DEVICE || uTaskState == USB_DETACHED_SUBSTATE_ILLEGAL;
    if(bWaitingForBus && millis() - ulLastProbe >= USB_PROBE_PERIOD_MS)
    {
      uint8_t uBefore = Usb.getVbusState();
      //  버스 상태 비트는 표본을 요청해야 지금 값으로 바뀐다
      Usb.regWr(rHCTL, bmSAMPLEBUS);
      unsigned long ulSampleStart = millis();
      while((Usb.regRd(rHCTL) & bmSAMPLEBUS) == 0 && millis() - ulSampleStart < USB_SAMPLE_WAIT_MS);
      Usb.busprobe();
      uint8_t uAfter = Usb.getVbusState();
      if(uAfter != uBefore && uAfter != SE0)
      {
        DeviceLog::log(EventLog::USB_PROBE_FOUND, uAfter);
      }
      ulLastProbe = millis();
    }

    //  사용자가 뽑았다가 다시 꽂으면 시도 횟수를 새로 센다
    if(Usb.getVbusState() == SE0)
    {
      recovery.reset();
    }
    if(recovery.shouldRetry(bUsbError, millis()))
    {
      DeviceLog::log(EventLog::USB_RETRY, recovery.attempts());
      restartUsbEnumeration();
      bPrevUsbError = false;
    }

    //  USB 태스크는 우선순위가 높아 오래 붙잡으면 같은 코어의 시스템, 화면 태스크가 멈춘다. 원인을 찾을 수 있게 남긴다
    unsigned long ulLoopMs = millis() - ulLoopStart;
    if(ulLoopMs > USB_SLOW_MS && millis() - ulLastSlowLog > USB_SLOW_LOG_GAP_MS)
    {
      char szText[DeviceLog::TEXT_SIZE];
      snprintf(szText, sizeof(szText), "state=%02X", Usb.getUsbTaskState());
      DeviceLog::log(EventLog::USB_SLOW, (int32_t)ulLoopMs, szText);
      ulLastSlowLog = millis();
    }

    //  같은 코어의 낮은 우선순위 태스크가 돌 수 있게 양보한다
    vTaskDelay(1);
  }
}
