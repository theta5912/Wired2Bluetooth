#pragma once

#include <stdint.h>

// v2 전원 스위치(GPIO37)와 키보드 전원(GPIO21). docs/Design.md의 B안 소프트 오프를 따른다.
// W2B_POWER_SWITCH로 빌드한 기기에서만 동작하고, 그 밖의 기기에서는 아무 일도 하지 않는다.
namespace PowerControl
{
  // 키보드 전원을 LOW로 준비하고 이전 딥슬립의 홀드를 해제한다
  void begin();

  // 부팅 때 스위치가 안정되면 켜짐 상태에서만 키보드 전원을 공급한다
  bool switchOffAtBoot();

  // 주기적으로 불러 스위치가 꺼진 상태로 안정되면 true를 돌려준다
  bool switchOff(uint32_t nowMs);

  // 대기(light sleep) 중 스위치를 끄면 깨어나도록 쓸 핀. 스위치가 없으면 UsbSuspend::NO_PIN
  uint8_t switchPin();

  // 공급 중인 키보드 전원을 offMs 동안 끊었다가 다시 켠다. 허브가 든 키보드까지 처음 상태로 돌린다.
  // 공급하지 않던 중이거나 스위치가 없는 기기에서는 아무 일도 하지 않는다. 그동안 태스크는 기다린다
  void cycleKeyboardPower(uint32_t offMs);

  // 딥슬립 동안 키보드 전원과 백라이트, 배터리 측정 회로를 끈다
  void prepareDeepSleepOutputs();

  // 딥슬립에서 깨어날 조건을 정한다. 스위치로 끈 경우는 스위치를 켤 때만 깨어난다.
  // 그 밖의 절전은 GPIO0 버튼으로 깨어나고, 스위치가 있으면 스위치를 끌 때도 깨어나 소프트 오프로 넘어간다
  void configureDeepSleepWake(bool bSoftOff);
}
