#include "app/app.h"

#include "core/battery_curve.h"
#include "generated_battery.h"

#define   BATTERY_ADC_PIN     34
//  분압 저항 100K/100K
#define   BATTERY_DIVIDER     2
//  흔들림을 줄이려고 여러 번 읽어 평균한다
#define   BATTERY_READS       16

namespace Battery
{
  static const int g_curveMillivolts[] = BATTERY_CURVE_MV;
  static const int g_curvePercents[] = BATTERY_CURVE_PERCENT;

  int readMillivolts()
  {
    uint32_t uSum = 0;
    for(int i = 0; i < BATTERY_READS; i++)
    {
      uSum += analogReadMilliVolts(BATTERY_ADC_PIN);
    }
    return (int)(uSum / BATTERY_READS) * BATTERY_DIVIDER;
  }

  int levelPercent(int millivolts)
  {
    return BatteryCurve::level(millivolts, g_curveMillivolts, g_curvePercents,
      sizeof(g_curveMillivolts) / sizeof(g_curveMillivolts[0]));
  }
}
