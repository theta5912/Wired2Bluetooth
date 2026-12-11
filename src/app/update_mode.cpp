#include "app/update_mode.h"

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Update.h>

#include "core/env_marker.h"
#include "generated_strings.h"

namespace
{
  const uint16_t HTTP_PORT = 80;
  const char* PREF_NAMESPACE = "w2b_wifi";
  const char* PREF_SSID = "ssid";
  const char* PREF_PASSWORD = "pass";
  const size_t SSID_MAX = 32;
  const size_t PASSWORD_MAX = 64;
  const uint32_t CONNECT_POLL_MS = 100;

  WebServer g_server(HTTP_PORT);
  UpdateMode::State g_state = UpdateMode::WAITING;
  size_t g_received = 0;
  const char* g_envName = "";
  EnvMarkerFinder g_finder;
  bool g_bRejected = false;
  bool g_bStation = false;
  bool g_bNetworkSaved = false;

  void sendPage()
  {
    g_server.send(200, "text/html; charset=utf-8", STR_UPDATE_PAGE);
  }

  void fail()
  {
    if(Update.isRunning())
    {
      Update.abort();
    }
    g_state = UpdateMode::FAILED;
  }

  //  조각마다 불린다. 환경 표시가 다르면 바로 멈추고, 끝까지 없으면 적용하지 않는다
  void receiveChunk()
  {
    HTTPUpload& upload = g_server.upload();

    if(upload.status == UPLOAD_FILE_START)
    {
      g_finder.reset(g_envName);
      g_received = 0;
      g_bRejected = false;
      g_state = Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH) ? UpdateMode::RECEIVING : UpdateMode::FAILED;
      return;
    }

    if(g_state != UpdateMode::RECEIVING)
    {
      return;
    }

    if(upload.status == UPLOAD_FILE_WRITE)
    {
      if(g_finder.feed(upload.buf, upload.currentSize) == EnvMarkerFinder::MISMATCH)
      {
        g_bRejected = true;
        fail();
        return;
      }
      if(Update.write(upload.buf, upload.currentSize) != upload.currentSize)
      {
        fail();
        return;
      }
      g_received += upload.currentSize;
    }
    else if(upload.status == UPLOAD_FILE_END)
    {
      if(g_finder.result() != EnvMarkerFinder::MATCH)
      {
        g_bRejected = true;
        fail();
        return;
      }
      g_state = Update.end(true) ? UpdateMode::DONE : UpdateMode::FAILED;
    }
    else if(upload.status == UPLOAD_FILE_ABORTED)
    {
      fail();
    }
  }

  void finishUpload()
  {
    if(g_state == UpdateMode::DONE)
    {
      g_server.send(200, "text/plain; charset=utf-8", STR_UPDATE_HTTP_DONE);
    }
    else if(g_bRejected)
    {
      g_server.send(400, "text/plain; charset=utf-8", STR_UPDATE_HTTP_WRONG_ENV);
    }
    else
    {
      g_server.send(500, "text/plain; charset=utf-8", STR_UPDATE_HTTP_FAILED);
    }
  }

  //  공유기 정보를 기기의 NVS에만 저장한다. 다음 업데이트 모드부터 쓴다
  void saveNetwork()
  {
    String ssid = g_server.arg("ssid");
    String password = g_server.arg("password");
    if(ssid.length() == 0 || ssid.length() > SSID_MAX || password.length() > PASSWORD_MAX)
    {
      g_server.send(400, "text/plain; charset=utf-8", STR_UPDATE_HTTP_WIFI_INVALID);
      return;
    }

    Preferences prefs;
    prefs.begin(PREF_NAMESPACE, false);
    prefs.putString(PREF_SSID, ssid);
    prefs.putString(PREF_PASSWORD, password);
    prefs.end();
    g_bNetworkSaved = true;
    g_server.send(200, "text/plain; charset=utf-8", STR_UPDATE_HTTP_WIFI_SAVED);
  }

  void startServer()
  {
    g_server.on("/", HTTP_GET, sendPage);
    g_server.on("/update", HTTP_POST, finishUpload, receiveChunk);
    g_server.on("/wifi", HTTP_POST, saveNetwork);
    g_server.begin();
  }
}

namespace UpdateMode
{
  bool savedNetwork(char* szSsid, size_t ssidSize)
  {
    Preferences prefs;
    prefs.begin(PREF_NAMESPACE, true);
    String ssid = prefs.getString(PREF_SSID, "");
    prefs.end();
    snprintf(szSsid, ssidSize, "%s", ssid.c_str());
    return ssid.length() > 0;
  }

  bool beginStation(const char* hostname, uint32_t timeoutMs, const char* envName)
  {
    Preferences prefs;
    prefs.begin(PREF_NAMESPACE, true);
    String ssid = prefs.getString(PREF_SSID, "");
    String password = prefs.getString(PREF_PASSWORD, "");
    prefs.end();
    if(ssid.length() == 0)
    {
      return false;
    }

    g_envName = envName;
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(hostname);
    WiFi.begin(ssid.c_str(), password.c_str());

    uint32_t start = millis();
    while(WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs)
    {
      delay(CONNECT_POLL_MS);
    }
    if(WiFi.status() != WL_CONNECTED)
    {
      WiFi.disconnect(true);
      return false;
    }

    g_bStation = true;
    MDNS.begin(hostname);
    MDNS.addService("http", "tcp", HTTP_PORT);
    startServer();
    return true;
  }

  bool beginAccessPoint(const char* ssid, const char* password, const char* envName)
  {
    g_envName = envName;
    g_bStation = false;
    WiFi.mode(WIFI_AP);
    if(!WiFi.softAP(ssid, password))
    {
      return false;
    }
    startServer();
    return true;
  }

  void loop()
  {
    g_server.handleClient();
  }

  State state()
  {
    return g_state;
  }

  size_t receivedBytes()
  {
    return g_received;
  }

  IPAddress address()
  {
    return g_bStation ? WiFi.localIP() : WiFi.softAPIP();
  }

  bool networkSaved()
  {
    return g_bNetworkSaved;
  }
}
