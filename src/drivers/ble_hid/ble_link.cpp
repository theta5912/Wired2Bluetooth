// BLE 시작과 출력 조절, 키 큐 전송, 페어링 삭제, BLE 태스크
#include "app/app.h"

// 이 모듈이 소유하는 상태. 다른 모듈은 아래 함수로만 읽고 바꾼다
//  시스템 태스크가 쓰고 UI 태스크가 읽는다. 시각을 먼저 기록한 뒤 상태를 바꾼다
static volatile bool g_bBleWasConnected = false;
static volatile unsigned long g_ulBleConnectedAt = 0;
static bool g_bBleLowPower = false;
//  BLE 태스크가 BLE를 끈 뒤 켜고, 다시 시작한 뒤 끈다
static volatile bool g_bBleStopped = false;
//  페어링 삭제는 NimBLE를 쓰는 BLE 태스크에서 한다. 결과 1은 연결된 호스트, 2는 전체
static volatile bool g_bForgetRequest = false;
static volatile int g_nForgetResult = 0;

namespace BleLink
{
  bool wasConnected() { return g_bBleWasConnected; }
  unsigned long connectedAt() { return g_ulBleConnectedAt; }
  bool lowPower() { return g_bBleLowPower; }
  bool stopped() { return g_bBleStopped; }

  //  페어링 삭제는 NimBLE를 쓰는 BLE 태스크에서 한다. 결과 1은 연결된 호스트, 2는 전체
  void requestForget()
  {
    g_nForgetResult = 0;
    g_bForgetRequest = true;
  }
  bool forgetPending() { return g_bForgetRequest; }
  int forgetResult() { return g_nForgetResult; }
  void cancelForget() { g_bForgetRequest = false; }
}

// 이 모듈의 설정 값
#define   KEY_QUEUE_TTL_MS          5000
#define   BLE_REPORT_GAP_MS         7
//  BLE 배터리 잔량을 다시 보고하는 간격
#define   BATTERY_REPORT_PERIOD_MS 60000
//  연결이 안정되면 낮추고, 끊기면 재연결이 잘 되도록 되돌린다
#define   BLE_LOW_POWER_AFTER_MS    20000UL
#define   BLE_TX_POWER_FULL         ESP_PWR_LVL_P9
#define   BLE_TX_POWER_LOW          ESP_PWR_LVL_N12
#define   CPU_MHZ_FULL              240
#define   CPU_MHZ_LOW               80

BleHid bleHid(STR_BLE_NAME_FALLBACK, STR_BLE_MANUFACTURER, 100);


//  큐를 전부 비운다. 일부만 보내면 다른 글자가 입력될 수 있다
void purgeKeyQueue(KeyGate& gate, bool bReady)
{
  xQueueReset(g_keyQueue);
  g_bKeyQueueOverflow = false;
  gate.onPurged(g_bKeysHeld);
  DeviceLog::log(EventLog::KEY_PURGE);
  Diag::countPurged();

  if(bReady)
  {
    KeyReport released;
    memset(&released, 0, sizeof(released));
    bleHid.sendReport(&released);

    MediaKeyReport mediaReleased = {0, 0};
    bleHid.sendReport(&mediaReleased);
  }
}


void setBleTxPower(esp_power_level_t level)
{
  esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_DEFAULT, level);
  esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, level);
}


//  송신 출력과 CPU 속도를 연결 상태에 맞춘다. 끊기면 최대 출력으로 광고한다
void applyBlePower()
{
  //  컨트롤러가 꺼져 있으면 출력을 설정할 수 없다. 다시 켤 때 startBle가 설정한다
  if(System::standby() || g_bBleStopped)
  {
    return;
  }

  bool bConnected = bleHid.isConnected();
  if(bConnected && !g_bBleWasConnected)
  {
    g_ulBleConnectedAt = millis();
  }
  g_bBleWasConnected = bConnected;

  //  재연결 직후 암호화가 끝나기 전에 낮추지 않도록 연결된 때부터 잰다
  bool bLowPower = bConnected && millis() - g_ulBleConnectedAt > BLE_LOW_POWER_AFTER_MS;
  if(bLowPower == g_bBleLowPower)
  {
    return;
  }

  g_bBleLowPower = bLowPower;
  setCpuFrequencyMhz(bLowPower ? CPU_MHZ_LOW : CPU_MHZ_FULL);
  setBleTxPower(bLowPower ? BLE_TX_POWER_LOW : BLE_TX_POWER_FULL);
  DeviceLog::log(EventLog::BLE_LOW_POWER, bLowPower ? 1 : 0);
}


void startBle()
{
  Serial.printf("BLE start at %lu ms, name: %s\n", millis(), UsbHost::bleName());
  DeviceLog::log(EventLog::BLE_START, 0, UsbHost::bleName());

  bleHid.setName(UsbHost::bleName());

  //  광고를 시작하지 못하면 호스트 목록에 나타나지 않는다. 원인을 찾을 수 있게 남긴다
  if(!bleHid.begin())
  {
    DeviceLog::log(EventLog::BLE_ADV_FAIL, Startup::slot());
  }
  //  컨트롤러가 켜진 begin() 뒤에 설정해야 적용된다
  setBleTxPower(BLE_TX_POWER_FULL);
  bleHid.releaseAll();
  bleHid.setBatteryLevel(System::batteryLevel());
}


//  연결된 호스트가 있으면 그 호스트만, 없으면 전체 페어링을 지운다.
//  슬롯마다 저장소를 나누지 않아 연결되지 않은 슬롯의 호스트는 구분할 수 없다
int forgetBonds()
{
  NimBLEServer* pServer = NimBLEDevice::getServer();
  if(pServer != NULL && pServer->getConnectedCount() > 0)
  {
    NimBLEDevice::deleteBond(pServer->getPeerInfo(0).getIdAddress());
    pServer->disconnect(pServer->getPeerInfo(0).getConnHandle());
    return 1;
  }

  NimBLEDevice::deleteAllBonds();
  return 2;
}


//  대기에 들어가기 전에 호스트에 눌린 키가 남지 않게 하고 BLE를 끈다
void stopBleForStandby()
{
  xQueueReset(g_keyQueue);

  if(bleHid.isReadyToSend())
  {
    KeyReport released;
    memset(&released, 0, sizeof(released));
    bleHid.sendReport(&released);

    MediaKeyReport mediaReleased = {0, 0};
    bleHid.sendReport(&mediaReleased);
    vTaskDelay(pdMS_TO_TICKS(BLE_WAIT_MS));
  }

  bleHid.end();
}


void bleTask(void* param)
{
  KeyGate gate(KEY_QUEUE_TTL_MS);
  QueuedReport item;

  //  키보드가 없으면 보낼 입력이 없으므로 BLE를 켜지 않는다
  while(!UsbHost::bleNameReady())
  {
    vTaskDelay(pdMS_TO_TICKS(BLE_WAIT_MS));
  }

  startBle();

  bool bPrevConnected = false;
  bool bPrevReady = false;
  int nReportedBattery = System::batteryLevel();
  unsigned long ulLastBatteryReport = millis();

  while(1)
  {
    if(g_bForgetRequest && !g_bBleStopped)
    {
      g_nForgetResult = forgetBonds();
      g_bForgetRequest = false;
    }

    if(System::standby())
    {
      stopBleForStandby();
      if(bPrevConnected)
      {
        DeviceLog::log(EventLog::BLE_DISCONNECT);
      }
      bPrevConnected = false;
      bPrevReady = false;
      g_bBleStopped = true;

      while(System::standby())
      {
        vTaskDelay(pdMS_TO_TICKS(BLE_WAIT_MS));
      }

      startBle();
      g_bBleStopped = false;
      continue;
    }

    bool bReady = bleHid.isReadyToSend();

    //  잔량이 바뀌었으면 주기적으로 호스트에 알린다. 측정값이 흔들려 매번 보내지 않는다
    if(bReady && millis() - ulLastBatteryReport >= BATTERY_REPORT_PERIOD_MS)
    {
      int nBattery = System::batteryLevel();
      if(nBattery != nReportedBattery)
      {
        bleHid.setBatteryLevel(nBattery);
        nReportedBattery = nBattery;
      }
      ulLastBatteryReport = millis();
    }

    bool bConnected = bleHid.isConnected();
    if(bConnected != bPrevConnected)
    {
      DeviceLog::log(bConnected ? EventLog::BLE_CONNECT : EventLog::BLE_DISCONNECT);
      bPrevConnected = bConnected;
    }
    if(bReady && !bPrevReady)
    {
      DeviceLog::log(EventLog::BLE_READY);
    }
    bPrevReady = bReady;

    if(g_bKeyQueueOverflow)
    {
      purgeKeyQueue(gate, bReady);
      continue;
    }

    if(!bReady)
    {
      //  호스트가 없는 동안 쌓인 입력이 나중에 들어가지 않게 한다
      if(xQueuePeek(g_keyQueue, &item, 0) == pdTRUE && gate.isExpired(millis(), item.pushedMs))
      {
        purgeKeyQueue(gate, false);
      }
      vTaskDelay(pdMS_TO_TICKS(BLE_WAIT_MS));
      continue;
    }

    if(xQueueReceive(g_keyQueue, &item, pdMS_TO_TICKS(BLE_WAIT_MS)) != pdTRUE)
    {
      continue;
    }

    bool bSend = item.bMedia
      ? gate.shouldSendMedia(item.media, sizeof(item.media))
      : gate.shouldSend((const uint8_t*)&item.report, sizeof(KeyReport));

    if(bSend)
    {
      if(item.bMedia)
      {
        bleHid.sendReport(&item.media);
      }
      else
      {
        bleHid.sendReport(&item.report);
      }
      Diag::countSent();
      vTaskDelay(pdMS_TO_TICKS(BLE_REPORT_GAP_MS));
    }
  }
}
