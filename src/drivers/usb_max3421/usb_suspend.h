#pragma once

#include <stdint.h>

#include <Usb.h>

#include "core/standby_policy.h"

// MAX3421E로 USB 버스를 재우고 깨우는 일과 light sleep 깨우기 설정. 대기 단계(Design 7.2)에서 쓴다
namespace UsbSuspend
{
  // 쓰지 않는 깨우기 핀
  const uint8_t NO_PIN = 0xFF;

  struct WakePins
  {
    uint8_t keyboardInt;  // MAX3421E INT. 키보드 깨우기 신호에 낮아진다
    uint8_t sleepButton;  // GPIO0
    uint8_t frontButton;  // GPIO35
    uint8_t powerSwitch;  // v2 전원 스위치. 끄면 높아진다. 없으면 NO_PIN
  };

  // SOF를 멈추면 3ms 뒤 키보드가 suspend한다. INT는 깨우기와 연결 변화에만 내려간다
  void suspend(USB& usb, uint8_t mode);

  // 재개 신호를 보내고 곧바로 SOF를 되살린다. 연결 변화 표시는 지우지 않는다
  void resume(USB& usb, uint8_t mode, uint8_t hien);

  // light sleep에 들어갔다가 깨어난 원인을 돌려준다. sleepButton의 인터럽트는 떼어 둔 채로 돌아온다.
  // 딥슬립 깨우기 설정은 모두 지운 채 돌아오므로 부른 쪽이 다시 정한다
  StandbyPolicy::WakeCause sleepUntilWake(const WakePins& pins, uint32_t timerMs);
}
