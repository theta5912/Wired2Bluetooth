#pragma once

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <string>

// 키보드 리포트: 수정 키, 예약, 키 6개
typedef struct
{
  uint8_t modifiers;
  uint8_t reserved;
  uint8_t keys[6];
} KeyReport;

// 소비자(미디어) 리포트: 소비자 사용 코드 하나(16비트, 하위 바이트 먼저). 0이면 뗀 상태
typedef uint8_t MediaKeyReport[2];

// BLE HID 키보드 (HID over GATT). 키보드 리포트(ID 1)와 소비자 리포트(ID 2)를 보낸다.
// 리포트 설명자는 USB HID 1.11 규격 부록 B.1의 키보드 설명자와 HID Usage Tables의 Consumer 페이지로,
// 서비스는 NimBLE의 NimBLEHIDDevice로 직접 작성했다(2026-12-10).
// 설명자나 장치 정보가 바뀌면 이미 페어링한 호스트에서 한 번 다시 페어링해야 할 수 있다
class BleHid : public NimBLEServerCallbacks, public NimBLECharacteristicCallbacks
{
  public:
    BleHid(const char* szName, const char* szManufacturer, uint8_t batteryLevel);

    // 이름은 begin() 전에 정한다
    void setName(const char* szName);
    // BLE를 켜고 광고를 시작한다. 광고를 시작하지 못하면 false
    bool begin();
    // 대기에 들어갈 때 BLE를 끈다. 페어링 정보는 NVS에 남고 begin()으로 다시 켠다
    void end();

    bool isConnected();
    // 연결, 알림 구독, 암호화가 모두 끝났는지. 연결 직후 보내면 호스트가 버릴 수 있다
    bool isReadyToSend();

    void sendReport(KeyReport* pKeys);
    void sendReport(MediaKeyReport* pKeys);
    void releaseAll();
    // 연결 중이면 호스트에 알린다. 값만 바꾸면 호스트는 연결할 때만 읽는다
    void setBatteryLevel(uint8_t level);
    // 호스트가 보낸 LED 상태가 바뀌었으면 꺼내 준다. USB 태스크가 키보드로 전달한다 (B21)
    bool takeLeds(uint8_t* pLeds);

  protected:
    void onConnect(NimBLEServer* pServer) override;
    void onDisconnect(NimBLEServer* pServer) override;
    // 호스트가 보낸 LED 상태(Caps Lock 등). NimBLE 태스크에서 불리므로 값만 남긴다
    void onWrite(NimBLECharacteristic* pCharacteristic) override;

  private:
    NimBLEHIDDevice* m_pHid;
    NimBLECharacteristic* m_pInputKeyboard;
    NimBLECharacteristic* m_pOutputKeyboard;
    NimBLECharacteristic* m_pInputMedia;
    std::string m_name;
    std::string m_manufacturer;
    uint8_t m_batteryLevel;
    volatile bool m_bConnected;
    volatile uint8_t m_uLeds;
    volatile bool m_bLedsChanged;
};
