#include "wled.h"
#include <HTTPClient.h>
/*
 * This v1 usermod file allows you to add own functionality to WLED more easily
 * See: https://github.com/wled-dev/WLED/wiki/Add-own-functionality
 * EEPROM bytes 2750+ are reserved for your custom use case. (if you extend #define EEPSIZE in const.h)
 * If you just need 8 bytes, use 2551-2559 (you do not need to increase EEPSIZE)
 *
 * Consider the v2 usermod API if you need a more advanced feature set!
 */

//Use userVar0 and userVar1 (API calls &U0=,&U1=, uint16_t)

namespace {
  bool ipPushPending = false;
  unsigned long lastIpPushAttempt = 0;
  int lastIpPushCode = 0;
  unsigned long ipPushCount = 0;
  String lastIpPushUrl = "";
  const uint16_t taskerPort = 8080;
  const char* taskerPath = "/esp_ip";
}

//gets called once at boot. Do all initialization that doesn't depend on network here
void userSetup()
{
  userVar0 = 0;
}

//gets called every time WiFi is (re-)connected. Initialize own network interfaces here
void userConnected()
{
  ipPushPending = true;
}

//loop. You can use "if (WLED_CONNECTED)" to check for successful connection
void userLoop()
{
  if (!WLED_CONNECTED || !ipPushPending) return;

  if (millis() - lastIpPushAttempt < 3000) return;
  lastIpPushAttempt = millis();

  IPAddress gw = WiFi.gatewayIP();
  IPAddress localIp = WiFi.localIP();
  if (gw == IPAddress(0, 0, 0, 0) || localIp == IPAddress(0, 0, 0, 0)) return;

  String url = "http://" + gw.toString() + ":" + String(taskerPort) + taskerPath + "?ip=" + localIp.toString();
  lastIpPushUrl = url;

  HTTPClient http;
  http.begin(url);
  http.setTimeout(2000);
  int httpCode = http.GET();
  http.end();

  lastIpPushCode = httpCode;
  if (httpCode > 0) {
    userVar0 = (uint16_t)httpCode;
  }

  if (httpCode > 0 && httpCode < 400) {
    ipPushPending = false;
    ipPushCount++;
  }
}
