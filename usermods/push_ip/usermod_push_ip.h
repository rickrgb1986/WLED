#pragma once
#include "wled.h"
#include <HTTPClient.h>

class PushIPUsermod : public Usermod {
  private:
    bool ipSent = false;
    int lastHttpCode = 0;
    unsigned long lastAttempt = 0;
    unsigned long lastSuccessMs = 0;
    String lastTargetUrl = "";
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

      String url = "http://" + gw.toString() + targetPath + myIP;
      lastTargetUrl = url;

      HTTPClient http;
      http.begin(url);
      http.setTimeout(2000);
      int httpCode = http.GET();
      http.end();

      lastHttpCode = httpCode;
      if (httpCode > 0 && httpCode < 400) {
        ipSent = true;
        lastSuccessMs = millis();
      }
    }

    void addToJsonInfo(JsonObject& root) {
      JsonObject user = root["u"];
      if (user.isNull()) user = root.createNestedObject("u");

      JsonArray status = user.createNestedArray("PushIP");
      status.add(ipSent ? "loaded + sent" : "loaded (waiting)");
      status.add(lastHttpCode);
      if (lastTargetUrl.length() > 0) {
        status.add(lastTargetUrl);
      }
    }

    uint16_t getId() {
      return USERMOD_ID_UNSPECIFIED;
    }
};
