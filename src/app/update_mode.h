#pragma once

#include <Arduino.h>
#include <IPAddress.h>

// 무선 업데이트 모드. 저장된 공유기에 먼저 접속하고, 안 되면 자체 AP를 연다.
// 브라우저나 curl로 올린 펌웨어를 받는다. 화면은 그리지 않고 상태만 알려 준다.
// 설계는 docs/Design.md 6.9절
namespace UpdateMode
{
  enum State
  {
    WAITING,
    RECEIVING,
    DONE,
    FAILED
  };

  // 공유기 정보가 저장되어 있는지 알려 주고 이름을 돌려준다. 비밀번호는 밖으로 내지 않는다
  bool savedNetwork(char* szSsid, size_t ssidSize);

  // 저장된 공유기에 접속한다. timeoutMs 안에 안 되면 false
  bool beginStation(const char* hostname, uint32_t timeoutMs, const char* envName);

  // 자체 AP를 연다. 이 페이지에서 공유기 정보를 저장할 수 있다
  bool beginAccessPoint(const char* ssid, const char* password, const char* envName);

  void loop();
  State state();
  size_t receivedBytes();
  IPAddress address();
  // 페이지에서 공유기 정보를 새로 저장했는지 알려 준다
  bool networkSaved();
}
