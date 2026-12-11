#pragma once

#include <stdint.h>

#include "core/event_log.h"

// 기기 로그. 어느 태스크에서나 log()로 남기고, 파일 쓰기는 flush()를 부르는 한 태스크가 한다.
// SPIFFS에 새 파일과 이전 파일 두 개로 최근 기록만 유지한다. 형식은 docs/Build.md를 본다.
namespace DeviceLog
{
  const int TEXT_SIZE = 32;

  // fsReady가 false면 아무것도 남기지 않는다. 마운트 실패에도 키보드는 동작해야 하기 때문이다
  void begin(bool fsReady);
  void setBootCount(uint32_t bootCount);
  void log(EventLog::Type type, int32_t value = 0, const char* szText = "");
  void flush();
  // 직렬로 두 파일을 출력한다
  void dump();
  // 파일 쓰기에 걸린 가장 긴 시간(ms). 진단 출력용
  uint32_t writeMaxMs();
}
