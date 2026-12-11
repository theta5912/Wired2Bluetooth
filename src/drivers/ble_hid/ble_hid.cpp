#include "drivers/ble_hid/ble_hid.h"

#include <HIDTypes.h>

namespace
{
  const uint8_t REPORT_ID_KEYBOARD = 0x01;
  const uint8_t REPORT_ID_CONSUMER = 0x02;

  // 장치 정보 서비스의 PnP ID [벤더 ID 출처(0x02 = USB-IF), 벤더 ID, 제품 ID, 버전].
  // 호스트가 장치를 구분하는 값이라 바꾸면 다시 페어링해야 할 수 있다
  const uint8_t PNP_VENDOR_ID_SOURCE = 0x02;
  const uint16_t PNP_VENDOR_ID = 0xe502;
  const uint16_t PNP_PRODUCT_ID = 0xa111;
  const uint16_t PNP_PRODUCT_VERSION = 0x0210;

  // HID 정보: 국가 코드 없음, 원격 깨우기 지원
  const uint8_t HID_INFO_COUNTRY = 0x00;
  const uint8_t HID_INFO_FLAGS = 0x01;

  // 리포트 설명자
  // 1) 키보드: USB HID 1.11 부록 B.1의 키보드 설명자에 리포트 ID만 더했다.
  //    입력 8바이트 = 수정 키 비트 8개, 예약 1바이트, 키 코드 6개(0~0x65). 출력 1바이트 = LED 5비트 + 채움 3비트
  // 2) 소비자: Consumer 페이지의 사용 코드 하나를 그대로 보내는 배열 입력(0~0x3FF, 16비트)
  const uint8_t REPORT_MAP[] = {
    USAGE_PAGE(1),      0x01,          // Generic Desktop
    USAGE(1),           0x06,          // Keyboard
    COLLECTION(1),      0x01,          // Application
    REPORT_ID(1),       REPORT_ID_KEYBOARD,
    USAGE_PAGE(1),      0x07,          //   Keyboard/Keypad: 수정 키 (Left Ctrl ~ Right GUI)
    USAGE_MINIMUM(1),   0xE0,
    USAGE_MAXIMUM(1),   0xE7,
    LOGICAL_MINIMUM(1), 0x00,
    LOGICAL_MAXIMUM(1), 0x01,
    REPORT_SIZE(1),     0x01,
    REPORT_COUNT(1),    0x08,
    HIDINPUT(1),        0x02,          //   Data, Variable, Absolute
    REPORT_COUNT(1),    0x01,          //   예약 바이트
    REPORT_SIZE(1),     0x08,
    HIDINPUT(1),        0x01,          //   Constant
    REPORT_COUNT(1),    0x05,          //   LED: Num Lock ~ Kana
    REPORT_SIZE(1),     0x01,
    USAGE_PAGE(1),      0x08,          //   LEDs
    USAGE_MINIMUM(1),   0x01,
    USAGE_MAXIMUM(1),   0x05,
    HIDOUTPUT(1),       0x02,          //   Data, Variable, Absolute
    REPORT_COUNT(1),    0x01,          //   LED 채움 3비트
    REPORT_SIZE(1),     0x03,
    HIDOUTPUT(1),       0x01,          //   Constant
    REPORT_COUNT(1),    0x06,          //   키 코드 6개
    REPORT_SIZE(1),     0x08,
    LOGICAL_MINIMUM(1), 0x00,
    LOGICAL_MAXIMUM(1), 0x65,
    USAGE_PAGE(1),      0x07,          //   Keyboard/Keypad
    USAGE_MINIMUM(1),   0x00,
    USAGE_MAXIMUM(1),   0x65,
    HIDINPUT(1),        0x00,          //   Data, Array, Absolute
    END_COLLECTION(0),

    USAGE_PAGE(1),      0x0C,          // Consumer
    USAGE(1),           0x01,          // Consumer Control
    COLLECTION(1),      0x01,          // Application
    REPORT_ID(1),       REPORT_ID_CONSUMER,
    LOGICAL_MINIMUM(1), 0x00,
    LOGICAL_MAXIMUM(2), 0xFF, 0x03,
    USAGE_MINIMUM(1),   0x00,
    USAGE_MAXIMUM(2),   0xFF, 0x03,
    REPORT_SIZE(1),     0x10,          //   사용 코드 하나, 16비트
    REPORT_COUNT(1),    0x01,
    HIDINPUT(1),        0x00,          //   Data, Array, Absolute
    END_COLLECTION(0)
  };
}

BleHid::BleHid(const char* szName, const char* szManufacturer, uint8_t batteryLevel)
  : m_pHid(NULL), m_pInputKeyboard(NULL), m_pOutputKeyboard(NULL), m_pInputMedia(NULL),
    m_name(szName), m_manufacturer(std::string(szManufacturer).substr(0, 15)),
    m_batteryLevel(batteryLevel), m_bConnected(false), m_uLeds(0), m_bLedsChanged(false)
{
}

void BleHid::setName(const char* szName)
{
  m_name = szName;
}

bool BleHid::begin()
{
  NimBLEDevice::init(m_name);
  // 본딩(페어링 정보 저장)을 쓴다. 호스트가 다시 연결할 때 암호화 키를 재사용한다
  NimBLEDevice::setSecurityAuth(true, false, false);

  NimBLEServer* pServer = NimBLEDevice::createServer();
  // deinit이 서버와 함께 콜백을 지우지 않게 한다. 콜백은 이 객체 자신이다
  pServer->setCallbacks(this, false);

  // HID 서비스(0x1812), 장치 정보(0x180A), 배터리(0x180F)를 NimBLEHIDDevice가 만든다
  m_pHid = new NimBLEHIDDevice(pServer);
  m_pHid->manufacturer()->setValue(m_manufacturer);
  m_pHid->pnp(PNP_VENDOR_ID_SOURCE, PNP_VENDOR_ID, PNP_PRODUCT_ID, PNP_PRODUCT_VERSION);
  m_pHid->hidInfo(HID_INFO_COUNTRY, HID_INFO_FLAGS);
  m_pHid->reportMap((uint8_t*)REPORT_MAP, sizeof(REPORT_MAP));

  m_pInputKeyboard = m_pHid->inputReport(REPORT_ID_KEYBOARD);
  m_pOutputKeyboard = m_pHid->outputReport(REPORT_ID_KEYBOARD);
  m_pInputMedia = m_pHid->inputReport(REPORT_ID_CONSUMER);
  // 호스트가 보내는 LED 상태를 받는다
  m_pOutputKeyboard->setCallbacks(this);

  m_pHid->setBatteryLevel(m_batteryLevel);
  m_pHid->startServices();

  NimBLEAdvertising* pAdvertising = pServer->getAdvertising();
  pAdvertising->setAppearance(HID_KEYBOARD);
  pAdvertising->addServiceUUID(m_pHid->hidService()->getUUID());
  // 긴 이름이 광고 패킷에서 잘리지 않고 스캔 응답으로 옮겨 가게 한다
  pAdvertising->setScanResponse(true);
  return pAdvertising->start();
}

void BleHid::end()
{
  m_bConnected = false;
  NimBLEDevice::deinit(true);
  delete m_pHid;
  m_pHid = NULL;
  m_pInputKeyboard = NULL;
  m_pOutputKeyboard = NULL;
  m_pInputMedia = NULL;
}

bool BleHid::isConnected()
{
  return m_bConnected;
}

bool BleHid::isReadyToSend()
{
  // 연결만 되고 알림 구독이나 암호화가 끝나기 전에 보내면 호스트가 버린다
  if(!m_bConnected || m_pInputKeyboard == NULL || m_pInputKeyboard->getSubscribedCount() == 0)
  {
    return false;
  }
  NimBLEServer* pServer = NimBLEDevice::getServer();
  return pServer->getConnectedCount() > 0 && pServer->getPeerInfo(0).isEncrypted();
}

void BleHid::sendReport(KeyReport* pKeys)
{
  if(m_bConnected && m_pInputKeyboard != NULL)
  {
    m_pInputKeyboard->setValue((uint8_t*)pKeys, sizeof(KeyReport));
    m_pInputKeyboard->notify();
  }
}

void BleHid::sendReport(MediaKeyReport* pKeys)
{
  if(m_bConnected && m_pInputMedia != NULL)
  {
    m_pInputMedia->setValue((uint8_t*)pKeys, sizeof(MediaKeyReport));
    m_pInputMedia->notify();
  }
}

void BleHid::releaseAll()
{
  KeyReport released;
  memset(&released, 0, sizeof(released));
  sendReport(&released);
}

void BleHid::setBatteryLevel(uint8_t level)
{
  m_batteryLevel = level;
  if(m_pHid == NULL)
  {
    return;
  }
  m_pHid->setBatteryLevel(level);
  if(m_bConnected)
  {
    m_pHid->batteryLevel()->notify();
  }
}

void BleHid::onConnect(NimBLEServer* pServer)
{
  m_bConnected = true;
}

void BleHid::onDisconnect(NimBLEServer* pServer)
{
  m_bConnected = false;
}

void BleHid::onWrite(NimBLECharacteristic* pCharacteristic)
{
  NimBLEAttValue value = pCharacteristic->getValue();
  if(value.length() == 0)
  {
    return;
  }
  m_uLeds = value.data()[0];
  m_bLedsChanged = true;
}

bool BleHid::takeLeds(uint8_t* pLeds)
{
  if(!m_bLedsChanged)
  {
    return false;
  }
  m_bLedsChanged = false;
  *pLeds = m_uLeds;
  return true;
}
