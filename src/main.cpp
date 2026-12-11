// 시작, 태스크 생성, 업데이트 모드 진입
#include "app/app.h"

// 이 모듈이 소유하는 상태. 다른 모듈은 아래 함수로만 읽고 바꾼다
static unsigned int g_nDevice = 99;
RTC_NOINIT_ATTR static uint32_t g_uBootModeRequest;

namespace Startup
{
  unsigned int slot() { return g_nDevice; }
  void requestUpdateBoot() { g_uBootModeRequest = BOOT_MODE_UPDATE; }
}

// 이 모듈의 설정 값
//  태스크 설정. 코어 0은 BLE, 코어 1은 USB와 시스템과 화면이다 (docs/Design.md 6.2절)
#define   CORE_BLE                  0
#define   CORE_APP                  1
#define   TASK_PRIO_INPUT           5
#define   TASK_PRIO_SYSTEM          3
#define   TASK_PRIO_UI              1
//  작업이 멈췄다고 보고 재시작하기까지의 시간. USB 전송 시간 초과(5초)보다 충분히 길게 둔다
#define   TASK_WATCHDOG_S           30
#define   STACK_USB                 8192
#define   STACK_BLE                 4096
//  로그 파일을 이 태스크에서 쓴다
#define   STACK_SYSTEM              6144
#define   STACK_UI                  10000
#define   TIME_LONG_CLICK 2000
#define   UPDATE_IDLE_TIMEOUT_MS  (5UL*60*1000)
#define   UPDATE_SCREEN_PERIOD_MS 1000
#define   UPDATE_PASSWORD_DIGITS  8
//  저장된 공유기에 접속을 기다리는 시간. 넘으면 자체 Wi-Fi를 연다
#define   UPDATE_STATION_TIMEOUT_MS 15000
#define   UPDATE_RESTART_DELAY_MS 1500
#define   ADDR_BOOT_COUNT   4

// 이 모듈에서만 쓰는 상태
static bool g_bFsReady = false;

const char W2B_ENV_MARKER[] = "W2B_ENV:" W2B_ENV_NAME ";";


////////////////////////////////////////////////////////////////////////////////////////////////////////////
//  Initialize
//  GPIO14가 배터리 전압 측정 회로의 전원을 켠다. 배터리로만 동작할 때 필요하다 (Design 2.3절)
void pinoutInit(){
  pinMode(PIN_BATTERY_ADC_ENABLE, OUTPUT);
  digitalWrite(PIN_BATTERY_ADC_ENABLE, HIGH);
}


//  마운트에 실패해도 키보드는 쓸 수 있어야 하므로 멈추지 않는다.
//  화면 이미지와 기기 로그만 빠진다. 포맷하면 이미지까지 지워지므로 하지 않는다
void SPIFFSInit(){
  g_bFsReady = SPIFFS.begin(false, "/spiffs", 10, SPIFFS_PARTITION_LABEL);
  if(!g_bFsReady)
  {
    Serial.println("SPIFFS initialisation failed. Images and log are off.");
    return;
  }
  Serial.println("\r\nInitialisation done.");
}


void startTasks()
{
  //  USB, 시스템 태스크가 이 시간 넘게 멈추면 재시작한다. 코어 기본 5초를 늘려 설정한다
  esp_task_wdt_init(TASK_WATCHDOG_S, true);

  TaskHandle_t hUsb = NULL;
  TaskHandle_t hBle = NULL;
  TaskHandle_t hSystem = NULL;
  TaskHandle_t hUi = NULL;

  xTaskCreatePinnedToCore(usbTask, "usb", STACK_USB, NULL, TASK_PRIO_INPUT, &hUsb, CORE_APP);
  xTaskCreatePinnedToCore(bleTask, "ble", STACK_BLE, NULL, TASK_PRIO_INPUT, &hBle, CORE_BLE);
  xTaskCreatePinnedToCore(systemTask, "system", STACK_SYSTEM, NULL, TASK_PRIO_SYSTEM, &hSystem, CORE_APP);
  xTaskCreatePinnedToCore(uiTask, "ui", STACK_UI, NULL, TASK_PRIO_UI, &hUi, CORE_APP);

  Diag::setTasks(hUsb, hBle, hSystem, hUi);
}


void initMAC()
{
  EEPROM.begin(256);

  int nDevice = EEPROM.read(0);
  if(MAXDEVICE <= nDevice)
  {
    nDevice = 0;
  }

  g_nDevice = nDevice + 1;

  //  주소는 칩 고유 값과 슬롯 번호로 만들어 기기마다 펌웨어를 고치지 않는다
  uint8_t aChipMac[BleAddress::LEN];
  uint8_t aAddress[BleAddress::LEN];
  esp_efuse_mac_get_default(aChipMac);
  BleAddress::forSlot(aChipMac, nDevice, aAddress);

  Serial.printf("Slot %d base MAC %.2X:%.2X:%.2X:%.2X:%.2X:%.2X\n",
    nDevice,
    aAddress[0],
    aAddress[1],
    aAddress[2],
    aAddress[3],
    aAddress[4],
    aAddress[5]);

  if(esp_base_mac_addr_set(aAddress) == ESP_OK)
  {
    Serial.println("MAC Address OK");
  }
  else
  {
    Serial.println("MAC Address Failed");
  }
}


//  시계가 없어 재부팅 순서를 부팅 번호로 구분한다
void logBoot()
{
  uint32_t uBootCount = 0;
  EEPROM.get(ADDR_BOOT_COUNT, uBootCount);
  uBootCount = uBootCount + 1;
  EEPROM.put(ADDR_BOOT_COUNT, uBootCount);
  EEPROM.commit();
  DeviceLog::setBootCount(uBootCount);

  char szText[DeviceLog::TEXT_SIZE];
  //  app은 실행 중인 펌웨어 영역이다. 무선 업데이트 뒤 바뀐다
  const esp_partition_t* pRunning = esp_ota_get_running_partition();
  snprintf(szText, sizeof(szText), "wake=%d slot=%u mv=%d app=%d",
    (int)esp_sleep_get_wakeup_cause(),
    g_nDevice,
    Battery::readMillivolts(),
    pRunning != NULL ? (int)(pRunning->subtype - ESP_PARTITION_SUBTYPE_APP_OTA_MIN) : -1);
  DeviceLog::log(EventLog::BOOT, (int32_t)esp_reset_reason(), szText);
}


//  롤백을 쓰려면 Arduino 코어가 시작할 때 바로 확정하지 않게 한다
extern "C" bool verifyRollbackLater()
{
  return true;
}


//  BLE와 USB를 시작하지 않고 Wi-Fi로 펌웨어를 받는다. 끝나거나 취소하면 재시작한다
void runUpdateMode()
{
  uint8_t aMac[6];
  esp_efuse_mac_get_default(aMac);
  char szHostname[32];
  snprintf(szHostname, sizeof(szHostname), "%s%02x%02x", STR_UPDATE_HOSTNAME_PREFIX, aMac[4], aMac[5]);

  char szLine1[48];
  char szLine2[48];
  char szSavedSsid[33];
  bool bStarted = false;

  if(UpdateMode::savedNetwork(szSavedSsid, sizeof(szSavedSsid)))
  {
    snprintf(szLine1, sizeof(szLine1), "%s%s", STR_UPDATE_LABEL_WIFI, szSavedSsid);
    drawUpdateScreen(szLine1, "", "");
    bStarted = UpdateMode::beginStation(szHostname, UPDATE_STATION_TIMEOUT_MS, W2B_ENV_NAME);
    snprintf(szLine2, sizeof(szLine2), "%s.local", szHostname);
  }

  if(!bStarted)
  {
    char szSsid[32];
    snprintf(szSsid, sizeof(szSsid), "%s%02X%02X", STR_UPDATE_SSID_PREFIX, aMac[4], aMac[5]);
    char szPassword[UPDATE_PASSWORD_DIGITS + 1];
    for(int i = 0; i < UPDATE_PASSWORD_DIGITS; i++)
    {
      szPassword[i] = '0' + (esp_random() % 10);
    }
    szPassword[UPDATE_PASSWORD_DIGITS] = 0;

    bStarted = UpdateMode::beginAccessPoint(szSsid, szPassword, W2B_ENV_NAME);
    snprintf(szLine1, sizeof(szLine1), "%s%s", STR_UPDATE_LABEL_SSID, szSsid);
    snprintf(szLine2, sizeof(szLine2), "%s%s", STR_UPDATE_LABEL_PASSWORD, szPassword);
  }

  //  비밀번호는 화면에만 보여 준다
  Serial.printf("update mode %s ip=%s host=%s\n", bStarted ? "on" : "failed", UpdateMode::address().toString().c_str(), szHostname);
  drawUpdateScreen(szLine1, szLine2, bStarted ? "" : STR_UPDATE_FAILED);

  unsigned long ulStart = millis();
  unsigned long ulLastDraw = 0;
  UpdateMode::State prevState = UpdateMode::WAITING;
  waitForButtonsReleased();

  while(1)
  {
    UpdateMode::loop();
    UpdateMode::State state = UpdateMode::state();

    if(state != prevState)
    {
      Serial.printf("update state=%d received=%u\n", (int)state, (unsigned)UpdateMode::receivedBytes());
    }

    if(state != prevState || (state == UpdateMode::RECEIVING && millis() - ulLastDraw >= UPDATE_SCREEN_PERIOD_MS))
    {
      char szStatus[32];
      if(state == UpdateMode::RECEIVING)
      {
        snprintf(szStatus, sizeof(szStatus), "%s%u", STR_UPDATE_LABEL_RECEIVED, (unsigned)(UpdateMode::receivedBytes() / 1024));
      }
      else
      {
        snprintf(szStatus, sizeof(szStatus), "%s", state == UpdateMode::DONE ? STR_UPDATE_DONE : (state == UpdateMode::FAILED ? STR_UPDATE_FAILED : ""));
      }
      drawUpdateScreen(szLine1, szLine2, szStatus);
      ulLastDraw = millis();
      prevState = state;
    }

    if(state == UpdateMode::DONE)
    {
      DeviceLog::log(EventLog::UPDATE_RESULT, 1);
      DeviceLog::flush();
      delay(UPDATE_RESTART_DELAY_MS);
      esp_restart();
    }

    //  업로드가 없거나 GPIO0을 누르면 일반 모드로 돌아간다
    bool bIdle = state != UpdateMode::RECEIVING && millis() - ulStart >= UPDATE_IDLE_TIMEOUT_MS;
    if(bIdle || digitalRead(PIN_SLEEP_BUTTON) == LOW)
    {
      DeviceLog::log(EventLog::UPDATE_RESULT, 0);
      DeviceLog::flush();
      esp_restart();
    }

    delay(1);
  }
}


void setup()
{
  //  v2는 스위치를 확인할 때까지 키보드 전원을 꺼 둔다
  PowerControl::begin();

  //  USB Host turn on
  pinMode(PIN_RST, OUTPUT);

  MAX3421_RESET

  pinMode(0, INPUT);
  pinMode(BUTTON_PIN, INPUT);

  //  Serial begin
  Serial.begin( 115200 );
#if !defined(__MIPSEL__)
  while (!Serial); // Wait for serial port to connect - used on Leonardo, Teensy and other boards with built-in USB CDC serial connection
#endif
  Serial.println("Start");
  Serial.println(W2B_ENV_MARKER);
  
  
  //  initialize
  pinoutInit();
  SPIFFSInit();
  displayInit();

  DeviceLog::begin(g_bFsReady);
  g_keyQueue = xQueueCreate(KEY_QUEUE_LENGTH, sizeof(QueuedReport));
  g_uiMailbox = xQueueCreate(1, sizeof(UiKeyState));

  PowerControl::configureDeepSleepWake(false);
  attachInterrupt(digitalPinToInterrupt(PIN_SLEEP_BUTTON), onPowerButton, FALLING);

  //  주소는 BLE를 켜기 전에 정해야 한다. BLE는 키보드를 인식한 뒤 bleTask가 켠다
  initMAC();
  logBoot();

#ifdef W2B_ROLLBACK_TEST
  //  롤백 시험용: 정상 확정(10초) 전에 일부러 멈춘다. 무선으로 올리면 부트로더가 이전 펌웨어로 돌아가야 한다
  DeviceLog::flush();
  Serial.println("ROLLBACK TEST: abort");
  delay(ROLLBACK_TEST_DELAY_MS);
  abort();
#endif

  //  스위치를 끈 채 전원이 들어오면(충전기 연결 등) 기록만 남기고 다시 잠든다. 충전은 계속된다
  if(PowerControl::switchOffAtBoot())
  {
    powerOff(true);
  }

  //  전원을 새로 넣었으면 RTC 메모리 값이 임의라 소프트웨어 재시작일 때만 본다
  bool bUpdateRequested = esp_reset_reason() == ESP_RST_SW && g_uBootModeRequest == BOOT_MODE_UPDATE;
  g_uBootModeRequest = 0;
  if(bUpdateRequested)
  {
    runUpdateMode();
  }

  measureBattery();

  button.begin(BUTTON_PIN);
  button.setClickHandler(clickBtn);
  button.setDoubleClickHandler(clickBtn);
  button.setLongClickTime(TIME_LONG_CLICK);
  //  떼었을 때 처리해야 더 길게 누르는 페어링 삭제와 겹치지 않는다
  button.setLongClickHandler(longclickBtn);

  System::markKeyInput();

  loadPreferenceDisplay();

  startTasks();
}


void loop()
{
  //  할 일은 모두 태스크에 있다. 빈 loop가 코어 1을 차지하지 않게 없앤다
  vTaskDelete(NULL);
}
