// 화면 상태 계산을 PC에서 시험한다. 실행 방법은 docs/Build.md를 본다.
#include <cassert>
#include <cstdint>
#include <cstdio>

#include "../../src/core/display_state.h"

static const uint32_t OFF_AFTER = 3000;

int main()
{
  // 항상 켜짐
  assert(DisplayState::isOn(true, true, true, 100000, OFF_AFTER));
  // 자동: 끊겨 있으면 켜짐
  assert(DisplayState::isOn(false, true, false, 100000, OFF_AFTER));
  // 자동: 연결 직후에는 켜 두고 시간이 지나면 끈다
  assert(DisplayState::isOn(false, true, true, 2999, OFF_AFTER));
  assert(!DisplayState::isOn(false, true, true, 3000, OFF_AFTER));
  // 자동: 키보드가 없으면 연결되어 있어도 켬
  assert(DisplayState::isOn(false, false, true, 100000, OFF_AFTER));
  std::puts("display_state: 통과");
  return 0;
}
