// 태스크 사이의 공유 상태. 선언은 app.h에 있다
#include "app/app.h"






//  USB 태스크가 BLE 태스크로 보내는 키 리포트. 순서를 지키고 버리지 않는다.


//  USB 태스크가 UI 태스크로 보내는 최신 키 상태. 화면이 느리면 덮어쓴다.

QueueHandle_t g_keyQueue = NULL;
QueueHandle_t g_uiMailbox = NULL;
volatile bool g_bKeysHeld = false;
volatile bool g_bKeyQueueOverflow = false;






