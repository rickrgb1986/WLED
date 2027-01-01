#pragma once
#include "wled.h"
#include <HTTPClient.h>

class PushIPUsermod : public Usermod {
  private:
    bool ipSent = false;
    unsigned long lastAttempt = 0;
    const char* targetPath = ":8080/esp_ip?ip=";

  public:
    void connected() {
      ipSent = false;
    }

    void loop() {
      if (!WLED_CONNECTED || ipSent) return;
      if (millis() - lastAttempt < 3000) return;
      lastAttempt = millis();

      IPAddress gw = WiFi.gatewayIP();
      String myIP = WiFi.localIP().toString();
      if (gw == IPAddress(0, 0, 0, 0) || myIP == "0.0.0.0") return;

      HTTPClient http;
      String url = "http://" + gw.toString() + targetPath + myIP;

      http.begin(url);
      http.setTimeout(2000);
      int httpCode = http.GET();
      http.end();

      if (httpCode > 0 && httpCode < 400) {
        ipSent = true;
      }
    }

    uint16_t getId() {
      return USERMOD_ID_UNSPECIFIED;
    }
};

