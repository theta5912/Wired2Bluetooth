#pragma once

#include <stdint.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// 진단 빌드(W2B_STATS)의 개수 세기, 상태 출력, 직렬 시험 명령.
// 일반 빌드에서는 아무 일도 하지 않아 부르는 쪽에 #ifdef를 두지 않는다. 키 내용은 남기지 않고 개수만 센다.
namespace Diag
{
  void countPushed();
  void countSent();
  void countPurged();

  // 스택 여유를 출력할 태스크를 알려 준다
  void setTasks(TaskHandle_t usb, TaskHandle_t ble, TaskHandle_t system, TaskHandle_t ui);

  // 시험 명령 e로 요청한 USB 오류 흉내를 USB 태스크가 한 번 가져간다
  bool takeUsbErrorRequest();

  // 시스템 태스크가 주기적으로 부른다. 5초마다 상태를 한 줄 출력한다
  void printStatsIfDue(uint32_t nowMs);

  // 직렬로 받은 시험 명령을 처리한다. 명령 목록은 docs/Build.md
  void runCommand(int nCommand);
}
