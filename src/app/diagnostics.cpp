#include "app/app.h"

//  상태를 출력하는 간격
#define   STATS_PERIOD_MS   5000

namespace Diag
{
#ifdef W2B_STATS
  // 이 모듈이 소유하는 진단 상태
  static volatile uint32_t g_uPushed = 0;
  static volatile uint32_t g_uSent = 0;
  static volatile uint32_t g_uPurged = 0;
  static volatile bool g_bUsbErrorRequested = false;
  static TaskHandle_t g_hUsb = NULL;
  static TaskHandle_t g_hBle = NULL;
  static TaskHandle_t g_hSystem = NULL;
  static TaskHandle_t g_hUi = NULL;
  static uint32_t g_uLastStatsMs = 0;

  void countPushed() { g_uPushed = g_uPushed + 1; }
  void countSent() { g_uSent = g_uSent + 1; }
  void countPurged() { g_uPurged = g_uPurged + 1; }

  void setTasks(TaskHandle_t usb, TaskHandle_t ble, TaskHandle_t system, TaskHandle_t ui)
  {
    g_hUsb = usb;
    g_hBle = ble;
    g_hSystem = system;
    g_hUi = ui;
  }

  bool takeUsbErrorRequest()
  {
    if(!g_bUsbErrorRequested)
    {
      return false;
    }
    g_bUsbErrorRequested = false;
    return true;
  }

  static void printStats()
  {
    Serial.printf("stats mv=%d raw=%d power=%d usb=%02X kbd=%d ready=%d held=%d queued=%u pushed=%u sent=%u purged=%u logw=%u cpu=%u heap=%u stack usb=%u ble=%u sys=%u ui=%u\n",
      Battery::readMillivolts(),
      analogRead(34),
      System::externalPower(),
      Usb.getUsbTaskState(),
      UsbHost::keyboardAttached(),
      bleHid.isReadyToSend(),
      g_bKeysHeld,
      uxQueueMessagesWaiting(g_keyQueue),
      g_uPushed,
      g_uSent,
      g_uPurged,
      DeviceLog::writeMaxMs(),
      getCpuFrequencyMhz(),
      esp_get_free_heap_size(),
      uxTaskGetStackHighWaterMark(g_hUsb),
      uxTaskGetStackHighWaterMark(g_hBle),
      uxTaskGetStackHighWaterMark(g_hSystem),
      uxTaskGetStackHighWaterMark(g_hUi));

    if(UsbHost::bleNameReady() && !BleLink::stopped())
    {
      //  값은 esp_power_level_t이다. 0이 -12dBm, 7이 +9dBm
      Serial.printf("txpower default=%d adv=%d conn0=%d low=%d\n",
        esp_ble_tx_power_get(ESP_BLE_PWR_TYPE_DEFAULT),
        esp_ble_tx_power_get(ESP_BLE_PWR_TYPE_ADV),
        esp_ble_tx_power_get(ESP_BLE_PWR_TYPE_CONN_HDL0),
        BleLink::lowPower());
      Serial.printf("display on=%d pref=%d\n", Display::isOn(), System::displayPreference());
    }
  }

  void printStatsIfDue(uint32_t nowMs)
  {
    if(nowMs - g_uLastStatsMs < STATS_PERIOD_MS)
    {
      return;
    }
    g_uLastStatsMs = nowMs;
    printStats();
  }

  //  전송 경로 시험은 빈 리포트만 넣어 호스트에 글자가 입력되지 않는다
  void runCommand(int nCommand)
  {
    KeyReport released;
    memset(&released, 0, sizeof(released));

    switch(nCommand)
    {
      //  o: 전송보다 빠르게 넣어 큐가 넘치게 한다
      case 'o':
        for(int i = 0; i < KEY_QUEUE_LENGTH * 2; i++)
        {
          pushKeyReport(released);
        }
        break;

      //  d: 키보드 분리 처리를 흉내 내 유예 시간 뒤 재시작을 시험한다
      case 'd':
        handleUsbDetach();
        break;

      //  x: 기기 쪽에서 연결을 끊어 재연결과 출력 복구를 시험한다
      case 'x':
        if(bleHid.isConnected())
        {
          NimBLEServer* pServer = NimBLEDevice::getServer();
          pServer->disconnect(pServer->getPeerInfo(0).getConnHandle());
        }
        break;

      //  v, V: 볼륨 키를 눌렀다 뗀다. 호스트의 볼륨이 실제로 바뀐다
      case 'v':
      case 'V':
      {
        KeyReport volume = released;
        volume.keys[0] = (nCommand == 'v') ? 0x80 : 0x81;
        pushKeyReport(volume);
        vTaskDelay(pdMS_TO_TICKS(50));
        pushKeyReport(released);
        break;
      }

      //  u: 두 버튼을 누르지 않고 업데이트 모드로 재시작한다
      case 'u':
        requestUpdateMode();
        break;

      //  e: USB 인식 오류 상태를 흉내 내 자동 복구를 시험한다
      case 'e':
        g_bUsbErrorRequested = true;
        break;

      //  s: 무입력 시간을 기다리지 않고 대기 또는 딥슬립으로 간다
      case 's':
        enterIdleState();
        break;

      //  m: 화면 모드 버튼을 길게 누른 것과 같다
      case 'm':
        savePreferenceDisplay();
        break;

      //  b: 저장된 페어링 수와 호스트 주소를 출력한다. 저장 한도를 넘으면 가장 오래된 것이 지워진다
      case 'b':
      {
        int nBonds = NimBLEDevice::getNumBonds();
        Serial.printf("bonds count=%d max=%d\n", nBonds, CONFIG_BT_NIMBLE_MAX_BONDS);
        for(int i = 0; i < nBonds; i++)
        {
          Serial.printf("bond %d %s\n", i, NimBLEDevice::getBondedAddress(i).toString().c_str());
        }
        break;
      }

      //  p: 빠른 타자 속도로 넣어 모두 전송되는지 본다
      case 'p':
        for(int i = 0; i < 200; i++)
        {
          pushKeyReport(released);
          vTaskDelay(pdMS_TO_TICKS(20));
        }
        break;

      default:
        break;
    }
  }
#else
  void countPushed() {}
  void countSent() {}
  void countPurged() {}
  void setTasks(TaskHandle_t, TaskHandle_t, TaskHandle_t, TaskHandle_t) {}
  bool takeUsbErrorRequest() { return false; }
  void printStatsIfDue(uint32_t) {}
  void runCommand(int) {}
#endif
}
