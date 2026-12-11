#include "core/device_log.h"

#include <Arduino.h>
#include <SPIFFS.h>

namespace
{
  const char* LOG_FILE_NEW = "/log_new.txt";
  const char* LOG_FILE_OLD = "/log_old.txt";
#ifndef LOG_FILE_LIMIT
  //  시험할 때 빌드 옵션으로 줄일 수 있다
  const size_t FILE_LIMIT = 32000;
#else
  const size_t FILE_LIMIT = LOG_FILE_LIMIT;
#endif
  const int LINE_SIZE = 96;
  const int QUEUE_LENGTH = 32;

  struct QueuedEvent
  {
    uint32_t ms;
    int32_t value;
    uint8_t type;
    char text[DeviceLog::TEXT_SIZE];
  };

  QueueHandle_t g_queue = NULL;
  bool g_bFsReady = false;
  uint32_t g_uBootCount = 0;
  volatile uint32_t g_uDropped = 0;
  uint32_t g_uWriteMaxMs = 0;

  void printFile(const char* szPath)
  {
    File file = SPIFFS.open(szPath, FILE_READ);
    if(!file)
    {
      return;
    }

    while(file.available())
    {
      String strLine = file.readStringUntil('\n');
      Serial.println(strLine);
      vTaskDelay(1);
    }
    file.close();
  }
}

namespace DeviceLog
{
  void begin(bool fsReady)
  {
    g_bFsReady = fsReady;
    g_queue = xQueueCreate(QUEUE_LENGTH, sizeof(QueuedEvent));
  }

  void setBootCount(uint32_t bootCount)
  {
    g_uBootCount = bootCount;
  }

  void log(EventLog::Type type, int32_t value, const char* szText)
  {
    if(!g_bFsReady || g_queue == NULL)
    {
      return;
    }

    QueuedEvent event;
    event.ms = millis();
    event.value = value;
    event.type = (uint8_t)type;
    snprintf(event.text, sizeof(event.text), "%s", szText);

    if(xQueueSend(g_queue, &event, 0) != pdTRUE)
    {
      g_uDropped = g_uDropped + 1;
    }
  }

  void flush()
  {
    if(g_queue == NULL || (uxQueueMessagesWaiting(g_queue) == 0 && g_uDropped == 0))
    {
      return;
    }

    unsigned long ulStart = millis();

    File file = SPIFFS.open(LOG_FILE_NEW, FILE_APPEND);
    if(!file)
    {
      return;
    }

    char szLine[LINE_SIZE];
    QueuedEvent event;

    while(xQueueReceive(g_queue, &event, 0) == pdTRUE)
    {
      EventLog::formatLine(szLine, sizeof(szLine), g_uBootCount, event.ms, (EventLog::Type)event.type, event.value, event.text);
      file.print(szLine);
    }

    if(g_uDropped > 0)
    {
      EventLog::formatLine(szLine, sizeof(szLine), g_uBootCount, millis(), EventLog::EVENTS_DROPPED, g_uDropped, "");
      file.print(szLine);
      g_uDropped = 0;
    }

    size_t fileSize = file.size();
    file.close();

    if(EventLog::shouldRotate(fileSize, FILE_LIMIT))
    {
      SPIFFS.remove(LOG_FILE_OLD);
      SPIFFS.rename(LOG_FILE_NEW, LOG_FILE_OLD);
    }

    unsigned long ulElapsed = millis() - ulStart;
    if(ulElapsed > g_uWriteMaxMs)
    {
      g_uWriteMaxMs = ulElapsed;
    }
  }

  void dump()
  {
    flush();
    Serial.println("=== LOG BEGIN ===");
    if(!g_bFsReady)
    {
      Serial.println("SPIFFS is not mounted");
    }
    printFile(LOG_FILE_OLD);
    printFile(LOG_FILE_NEW);
    Serial.println("=== LOG END ===");
  }

  uint32_t writeMaxMs()
  {
    return g_uWriteMaxMs;
  }
}
