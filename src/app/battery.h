#pragma once

// 배터리 전압 측정. T-Display는 배터리 노드를 100K/100K로 나눠 GPIO34에 넣는다(GPIO14로 측정 회로를 켠다).
// 칩에 저장된 공장 보정값을 쓰는 analogReadMilliVolts로 읽어, 경험값을 곱하던 18650CL을 대신한다.
namespace Battery
{
  // 배터리 노드 전압(mV). 외부 전원(USB)이 있으면 셀이 아니라 그쪽 전압이 읽힌다
  int readMillivolts();

  // 전압으로 잔량(%)을 구한다. 곡선은 content/battery.json
  int levelPercent(int millivolts);
}
