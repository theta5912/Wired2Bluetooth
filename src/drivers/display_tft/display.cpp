// 화면 그리기와 UI 태스크. 화면은 UI 태스크만 그린다(업데이트 모드 제외)
#include "app/app.h"
#include "generated_screen.h"

// 이 모듈이 소유하는 상태. 다른 모듈은 아래 함수로만 읽고 바꾼다
static volatile bool g_bDisplay = true;
//  시스템 태스크가 켜면 UI 태스크가 절전 안내를 그리고 Shown을 켠다
//  시스템 태스크가 문구를 넣으면 UI 태스크가 화면 전체에 그리고 Shown을 켠다
static const char* volatile g_szNotice = NULL;
static volatile bool g_bNoticeShown = false;

namespace Display
{
  bool isOn() { return g_bDisplay; }
  //  안내를 UI 태스크에 맡긴다. 그리면 noticeShown()이 참이 된다
  void postNotice(const char* szText)
  {
    g_bNoticeShown = false;
    g_szNotice = szText;
  }
  bool noticeShown() { return g_bNoticeShown; }
  void clearNotice() { g_szNotice = NULL; }
}

// 이 모듈의 설정 값. 화면 좌표와 이미지 경로는 content/screen.json에서 생성한다
#define   UI_IDLE_PERIOD_MS         100
#define   TIMER_DISPLAY_BATTERY_INFO  1000
#define   TIMER_DISPLAY_OFF 3000
//  키 글자와 사용 코드에 쓰는 GFX 글꼴
#define FF1       &FreeMono9pt7b
#define FMB18     &FreeMonoBold18pt7b
#define GFXFF 1
#define TFT_ROTATION          3
#define ARRAY_SIZE(x)         (sizeof(x) / sizeof(x[0]))
//  배터리 아이콘은 상태 표시줄 오른쪽 끝에 둔다
#define BATTERY_ICON_X        (SCREEN_WIDTH - SCREEN_STATUS_BAR_BATTERY_ICON_WIDTH)
//  부팅 때 키보드를 인식하기까지 약 4초가 걸려, 그동안 안내가 잠깐 보였다 사라지지 않게 기다린다
#define KBD_MISSING_BOOT_WAIT_MS  6000

// 이 모듈에서만 쓰는 상태
static int g_nBatteryLevel = 0;
//  아직 그린 아이콘이 없음을 나타낸다. 0이면 첫 아이콘이 0번일 때 그려지지 않는다
static int g_nImg = -1;
static bool g_bBooting = false;
static bool g_bCharge = false;
static bool g_bDisplayBatteryInfo = true;
static unsigned long g_ulDisplayBatteryInfo = 0;
static bool g_bDisplayBTConn = false;
//  화면에 그린 키보드 안내 상태. -1은 아직 그리지 않음
static int g_nKeyboardMissingShown = -1;

static TFT_eSPI tft = TFT_eSPI();


//  수정 키 아이콘. bit는 HID 수정 키 비트다
typedef struct
{
  uint8_t bit;
  int16_t x;
  int16_t y;
  const char* image;
} ModifierIcon;

//  글꼴에 없는 키의 그림
typedef struct
{
  uint8_t usage;
  const char* image;
} KeyIcon;

static const ModifierIcon g_modifierIcons[] = SCREEN_MODIFIER_ICONS;
static const KeyIcon g_keyIcons[] = SCREEN_KEY_ICONS;
static const char* const g_batteryImages[] = SCREEN_STATUS_BAR_BATTERY_ICON_IMAGES;
static const int g_batteryLevels[] = SCREEN_STATUS_BAR_BATTERY_ICON_LEVELS;


void KbdRptParser::drawPressed(uint8_t mod, uint8_t key)
{
  if(!g_bDisplay)
  {
    return;
  }

  uint8_t uChar[2];
  memset(uChar, 0, sizeof(uChar));
  uChar[0] = OemToAscii(mod, key);

  eraseChar();
  if(uChar[0] != 0)
  {
    tft.setTextDatum(MC_DATUM);
    tft.setFreeFont(FMB18);
    tft.setTextSize(2);
    tft.drawString((char*)&uChar, SCREEN_KEY_CHAR_X, SCREEN_KEY_CHAR_Y, GFXFF);
    tft.setTextSize(1);
    tft.unloadFont();
  }

  //  글꼴에 없는 키는 그림으로 그린다
  for(size_t i = 0; i < ARRAY_SIZE(g_keyIcons); i++)
  {
    if(g_keyIcons[i].usage == key)
    {
      eraseChar();
      TJpgDec.drawFsJpg(SCREEN_KEY_CHAR_AREA_X + SCREEN_KEY_ICON_OFFSET_X, SCREEN_KEY_CHAR_AREA_Y + SCREEN_KEY_ICON_OFFSET_Y,
        g_keyIcons[i].image);
      break;
    }
  }

  //  기준점은 다른 그리기가 바꿔 두므로 매번 정한다. GFX 글꼴은 바탕을 칠하지 않아 먼저 지운다
  char szUsage[7];
  snprintf(szUsage, sizeof(szUsage), "> %02X <", key);
  eraseUsageCode();
  tft.setTextDatum(MC_DATUM);
  tft.setFreeFont(FF1);
  tft.drawString(szUsage, SCREEN_KEY_USAGE_X, SCREEN_KEY_USAGE_Y, GFXFF);
  tft.unloadFont();
}


void KbdRptParser::eraseChar()
{
  if(!g_bDisplay)
  {
    return;
  }

  tft.fillRect(SCREEN_KEY_CHAR_AREA_X, SCREEN_KEY_CHAR_AREA_Y, SCREEN_KEY_CHAR_AREA_WIDTH, SCREEN_KEY_CHAR_AREA_HEIGHT, TFT_BLACK);
}


void KbdRptParser::eraseUsageCode()
{
  if(!g_bDisplay)
  {
    return;
  }

  tft.fillRect(SCREEN_KEY_USAGE_AREA_X, SCREEN_KEY_USAGE_AREA_Y, SCREEN_KEY_USAGE_AREA_WIDTH, SCREEN_KEY_USAGE_AREA_HEIGHT, TFT_BLACK);
}


void displayInit(){
  tft.begin();
  //  재부팅해도 패널 메모리에 이전 화면이 남아 있고 begin()이 백라이트를 켠다.
  //  이전 화면이 비치지 않게 끄고, 첫 화면을 다 그린 뒤 uiTask에서 켠다.
  digitalWrite(PIN_DISPLAY_BACKLIGHT, LOW);
  tft.setRotation(TFT_ROTATION);
  tft.setTextColor(TFT_WHITE,TFT_BLACK);
  tft.fillScreen(TFT_BLACK);
  tft.setSwapBytes(true);
  TJpgDec.setJpgScale(1);
  TJpgDec.setCallback(tft_output);
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////
//  display

//  배터리 글자. 배터리 아이콘 왼쪽에 오른쪽 맞춤으로 쓴다
void drawingText(const char* szText){
  if(!g_bDisplay)
  {
    return;
  }

  int16_t clearX = SCREEN_STATUS_BAR_BATTERY_TEXT_CLEAR_X;
  tft.fillRect(clearX, 0, BATTERY_ICON_X - clearX, SCREEN_STATUS_BAR_HEIGHT, TFT_BLACK);
  tft.setTextDatum(MR_DATUM);
  tft.drawString(szText, BATTERY_ICON_X - SCREEN_STATUS_BAR_BATTERY_TEXT_GAP, SCREEN_STATUS_BAR_HEIGHT / 2, 4);
}


void drawDeviceNumber(unsigned int nDev)
{
  if(!g_bDisplay)
  {
    return;
  }

  String str = String("#" + String(nDev));
  tft.fillRect(0, 0, SCREEN_STATUS_BAR_SLOT_CLEAR_WIDTH, SCREEN_STATUS_BAR_HEIGHT, TFT_BLACK);
  tft.setTextDatum(MR_DATUM);
  tft.drawString(str, SCREEN_STATUS_BAR_SLOT_X, SCREEN_STATUS_BAR_SLOT_Y, 4);
}


void drawingBatteryIcon(const char* szFilePath){
  if(!g_bDisplay)
  {
    return;
  }

  TJpgDec.drawFsJpg(BATTERY_ICON_X, 0, szFilePath);
}


bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap)
{
  if(!g_bDisplay)
  {
    return 0;
  }
  
  if ( y >= tft.height() ) return 0;
  tft.pushImage(x, y, w, h, bitmap);
  return 1;
}


void drawBluetoothConnect(bool bConn)
{
  if(!g_bDisplay)
  {
    return;
  }

  TJpgDec.drawFsJpg(SCREEN_STATUS_BAR_BLUETOOTH_X, SCREEN_STATUS_BAR_BLUETOOTH_Y,
    bConn ? SCREEN_STATUS_BAR_BLUETOOTH_CONNECTED : SCREEN_STATUS_BAR_BLUETOOTH_DISCONNECTED);
}


//  키보드가 없으면 상태 표시줄 아래에 연결 안내를, 연결되면 그 자리를 지운다
void drawKeyboardMissing(bool bMissing)
{
  if(!g_bDisplay)
  {
    return;
  }

  tft.fillRect(0, SCREEN_STATUS_BAR_HEIGHT, tft.width(), tft.height() - SCREEN_STATUS_BAR_HEIGHT, TFT_BLACK);
  if(bMissing)
  {
    TJpgDec.drawFsJpg(SCREEN_KEYBOARD_MISSING_ICON_X, SCREEN_KEYBOARD_MISSING_ICON_Y, SCREEN_KEYBOARD_MISSING_ICON_IMAGE);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(STR_KEYBOARD_MISSING_LINE1, SCREEN_KEYBOARD_MISSING_TEXT_X, SCREEN_KEYBOARD_MISSING_LINE1_Y, 4);
    tft.drawString(STR_KEYBOARD_MISSING_LINE2, SCREEN_KEYBOARD_MISSING_TEXT_X, SCREEN_KEYBOARD_MISSING_LINE2_Y, 4);
  }
  g_nKeyboardMissingShown = bMissing ? 1 : 0;
}


//  키보드 연결 상태가 바뀌었을 때만 그린다
void displayKeyboardInfo()
{
  bool bBootWait = millis() < KBD_MISSING_BOOT_WAIT_MS;
  int nMissing = (UsbHost::keyboardAttached() || bBootWait) ? 0 : 1;
  if(nMissing != g_nKeyboardMissingShown)
  {
    drawKeyboardMissing(nMissing == 1);
  }
}


//  수정 키 하나의 아이콘을 켜졌으면 그리고 꺼졌으면 지운다
static void drawModifier(const ModifierIcon& icon, bool bOn)
{
  if(!g_bDisplay)
  {
    return;
  }

  if(bOn)
  {
    TJpgDec.drawFsJpg(icon.x, icon.y, icon.image);
  }
  else
  {
    tft.fillRect(icon.x, icon.y, SCREEN_MODIFIER_WIDTH, SCREEN_MODIFIER_HEIGHT, TFT_BLACK);
  }
}


//  바뀐 수정 키의 아이콘만 다시 그린다
void drawModifierChanges(uint8_t before, uint8_t after)
{
  uint8_t changed = before ^ after;
  for(size_t i = 0; i < ARRAY_SIZE(g_modifierIcons); i++)
  {
    if(changed & g_modifierIcons[i].bit)
    {
      drawModifier(g_modifierIcons[i], (after & g_modifierIcons[i].bit) != 0);
    }
  }
}


void displayConnectionInfo()
{
  if(bleHid.isConnected() != g_bDisplayBTConn || !g_bBooting )
  {
    g_bDisplayBTConn = bleHid.isConnected();
    drawBluetoothConnect(g_bDisplayBTConn);
    g_bBooting = true;
  }
}


//  남은 양이 단계 기준 몇 개 이상인지로 그림을 고른다. 마지막 그림은 충전 중이면서 가장 높은 단계일 때 쓴다
static int batteryImageIndex(int nBatteryLevel, bool bCharge)
{
  int nIndex = 0;
  for(size_t i = 0; i < ARRAY_SIZE(g_batteryLevels); i++)
  {
    if(nBatteryLevel >= g_batteryLevels[i])
    {
      nIndex = i + 1;
    }
  }
  if(bCharge && nIndex == (int)ARRAY_SIZE(g_batteryLevels))
  {
    nIndex = ARRAY_SIZE(g_batteryImages) - 1;
  }
  return nIndex;
}


void displayBatteryInfo()
{
  int nImg = 0;
  //  측정은 시스템 태스크가 한다. 화면 태스크는 ADC를 건드리지 않는다
  int nBatteryLevel = System::batteryLevel();
  bool bCharge = System::externalPower();

  if(g_bCharge != bCharge)
  {
    g_bDisplayBatteryInfo = true;
  }
#ifdef W2B_SHOW_VOLTS
  //  전압은 잔량보다 자주 바뀌므로 표시 주기마다 다시 그린다
  g_bDisplayBatteryInfo = true;
#endif

  if(nBatteryLevel != g_nBatteryLevel || g_bDisplayBatteryInfo)
  {
    nImg = batteryImageIndex(nBatteryLevel, bCharge);
    g_bDisplayBatteryInfo = true;
  }

  if(g_bDisplayBatteryInfo &&
    (millis() - g_ulDisplayBatteryInfo >= TIMER_DISPLAY_BATTERY_INFO))
  {
#ifdef W2B_SHOW_VOLTS
    //  전압 보정 시험용: 잔량 대신 측정 전압을 보여 준다. 멀티미터 값과 비교한다
    char szVolts[10];
    int nMillivolts = System::batteryMillivolts();
    snprintf(szVolts, sizeof(szVolts), STR_BATTERY_VOLTS_FORMAT, nMillivolts / 1000, (nMillivolts % 1000) / 10);
    drawingText(szVolts);
#else
    if(bCharge)
    {
      drawingText(STR_BATTERY_CHARGING);
    }
    else
    {
      char szLevel[8];
      snprintf(szLevel, sizeof(szLevel), "%d%%", nBatteryLevel);
      drawingText(szLevel);
    }
#endif

    if(nImg != g_nImg)
    {
      drawingBatteryIcon(g_batteryImages[nImg]);
      g_nImg = nImg;
    }

    g_nBatteryLevel = nBatteryLevel;
    g_bCharge = bCharge;
    g_bDisplayBatteryInfo = false;
    g_ulDisplayBatteryInfo = millis();
  }
}


//  화면은 이 태스크만 그린다
//  꺼진 동안 건너뛴 그리기가 있으므로 켤 때 전체를 다시 그린다
void redrawScreen(const UiKeyState& shown)
{
  tft.fillScreen(TFT_BLACK);
  drawDeviceNumber(Startup::slot());

  g_bBooting = false;
  g_nImg = -1;
  g_bDisplayBatteryInfo = true;
  g_ulDisplayBatteryInfo = millis() - TIMER_DISPLAY_BATTERY_INFO;
  displayConnectionInfo();
  displayBatteryInfo();
  g_nKeyboardMissingShown = -1;
  displayKeyboardInfo();

  drawModifierChanges(0, shown.modifiers);
  if(shown.key != 0)
  {
    Prs.drawPressed(shown.keyModifiers, shown.key);
  }
}


//  UI 태스크에서만 부른다. 켤 때는 다 그린 뒤 백라이트를 켠다
void applyDisplayState(const UiKeyState& shown)
{
  bool bConnected = BleLink::wasConnected();
  unsigned long ulConnectedAt = BleLink::connectedAt();
  bool bOn = !System::standby() && DisplayState::isOn(System::displayPreference(), UsbHost::keyboardAttached(), bConnected, millis() - ulConnectedAt, TIMER_DISPLAY_OFF);

  if(bOn == g_bDisplay)
  {
    return;
  }

  if(bOn)
  {
    g_bDisplay = true;
    redrawScreen(shown);
    digitalWrite(PIN_DISPLAY_BACKLIGHT, HIGH);
  }
  else
  {
    digitalWrite(PIN_DISPLAY_BACKLIGHT, LOW);
    g_bDisplay = false;
  }
}


//  절전이나 페어링 삭제 직전에 화면 전체를 안내로 바꾼다. 이후 다른 그리기는 하지 않는다
void drawNotice(const char* szText)
{
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(szText, tft.width() / 2, tft.height() / 2, 4);
  digitalWrite(PIN_DISPLAY_BACKLIGHT, HIGH);
}


void uiTask(void* param)
{
  UiKeyState shown = {0, 0, 0};
  UiKeyState next;
  //  안내가 화면에 남아 있는지. 안내를 지우면 원래 화면을 다시 그린다
  bool bNoticeOnScreen = false;

  //  아이콘이 조각별로 그려지는 과정이 보이지 않게 첫 화면을 다 그린 뒤 백라이트를 켠다
  drawDeviceNumber(Startup::slot());
  g_bDisplayBatteryInfo = true;
  g_ulDisplayBatteryInfo = millis() - TIMER_DISPLAY_BATTERY_INFO;
  displayConnectionInfo();
  displayBatteryInfo();
  displayKeyboardInfo();
  digitalWrite(PIN_DISPLAY_BACKLIGHT, HIGH);

  while(1)
  {
    const char* szNotice = g_szNotice;
    if(szNotice != NULL)
    {
      if(!g_bNoticeShown)
      {
        drawNotice(szNotice);
        g_bNoticeShown = true;
        bNoticeOnScreen = true;
      }
      vTaskDelay(pdMS_TO_TICKS(UI_IDLE_PERIOD_MS));
      continue;
    }

    //  안내는 화면이 꺼져 있어도 백라이트를 켜므로, 끝나면 원래 화면이나 꺼진 상태로 돌린다
    if(bNoticeOnScreen)
    {
      bNoticeOnScreen = false;
      if(g_bDisplay)
      {
        redrawScreen(shown);
      }
      else
      {
        digitalWrite(PIN_DISPLAY_BACKLIGHT, LOW);
      }
    }

    if(xQueueReceive(g_uiMailbox, &next, pdMS_TO_TICKS(UI_IDLE_PERIOD_MS)) == pdTRUE)
    {
      if(next.modifiers != shown.modifiers)
      {
        drawModifierChanges(shown.modifiers, next.modifiers);
      }

      if(next.key != shown.key)
      {
        if(next.key == 0)
        {
          Prs.eraseChar();
          Prs.eraseUsageCode();
        }
        else
        {
          Prs.drawPressed(next.keyModifiers, next.key);
        }
      }

      shown = next;
    }

    applyDisplayState(shown);
    displayConnectionInfo();
    displayBatteryInfo();
    displayKeyboardInfo();

    vTaskDelay(pdMS_TO_TICKS(UI_MIN_FRAME_MS));
  }
}


//  업데이트 모드 화면. 화면 태스크가 없으므로 여기서 직접 그린다.
//  공유기에 붙었으면 공유기 이름과 기기 이름을, 자체 Wi-Fi면 접속할 이름과 비밀번호를 보여 준다
void drawUpdateScreen(const char* szLine1, const char* szLine2, const char* szStatus)
{
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.drawString(STR_UPDATE_TITLE, SCREEN_UPDATE_TITLE_X, SCREEN_UPDATE_TITLE_Y, SCREEN_UPDATE_TITLE_FONT);
  tft.drawString(szLine1, SCREEN_UPDATE_LINE1_X, SCREEN_UPDATE_LINE1_Y, SCREEN_UPDATE_LINE1_FONT);
  tft.drawString(szLine2, SCREEN_UPDATE_LINE2_X, SCREEN_UPDATE_LINE2_Y, SCREEN_UPDATE_LINE2_FONT);
  tft.drawString(UpdateMode::address().toString(), SCREEN_UPDATE_ADDRESS_X, SCREEN_UPDATE_ADDRESS_Y, SCREEN_UPDATE_ADDRESS_FONT);
  tft.drawString(szStatus, SCREEN_UPDATE_STATUS_X, SCREEN_UPDATE_STATUS_Y, SCREEN_UPDATE_STATUS_FONT);
  digitalWrite(PIN_DISPLAY_BACKLIGHT, HIGH);
}
