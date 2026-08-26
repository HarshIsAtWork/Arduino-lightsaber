#pragma once
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "config.h"
#include "SettingsManager.h"
 
class WebInterface {
public:
    void begin() {
        // AP mode: the saber creates its own network. No internet dependency,
        // no need to know your home WiFi credentials at flash time. Trade-off:
        // you must connect your phone to "Lightsaber-Config" to change settings,
        // and you lose that connection's internet while you do it.
        WiFi.mode(WIFI_AP);
        WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASSWORD);
 
        _server = new AsyncWebServer(WEB_SERVER_PORT);
 
        _server->serveStatic("/", LittleFS, "/www/").setDefaultFile("index.html");
 
        _server->on("/api/config", HTTP_GET, [](AsyncWebServerRequest *req) {
            JsonDocument doc;
            auto &s = Settings.get();
            doc["colorR"] = s.colorR;
            doc["colorG"] = s.colorG;
            doc["colorB"] = s.colorB;
            doc["brightness"] = s.brightness;
            doc["volume"] = s.volume;
            doc["ledsPerStrip"] = s.ledsPerStrip;
            doc["gyroThreshold"] = s.gyroThreshold;
            doc["accelThreshold"] = s.accelThreshold;
            doc["flickerEnabled"] = s.flickerEnabled;
            String out;
            serializeJson(doc, out);
            req->send(200, "application/json", out);
        });
 
        // POST body is JSON, application/json — handled via the body handler
        // overload since ESPAsyncWebServer doesn't buffer JSON bodies by default.
        AsyncCallbackJsonWebHandler *handler = new AsyncCallbackJsonWebHandler(
            "/api/config",
            [](AsyncWebServerRequest *req, JsonVariant &json) {
                JsonObject obj = json.as<JsonObject>();
                auto &s = Settings.get();
                if (obj["colorR"].is<int>()) s.colorR = obj["colorR"];
                if (obj["colorG"].is<int>()) s.colorG = obj["colorG"];
                if (obj["colorB"].is<int>()) s.colorB = obj["colorB"];
                if (obj["brightness"].is<int>()) s.brightness = obj["brightness"];
                if (obj["volume"].is<int>()) s.volume = obj["volume"];
                if (obj["ledsPerStrip"].is<int>()) {
                    uint16_t v = obj["ledsPerStrip"];
                    s.ledsPerStrip = (v > LEDS_PER_STRIP_MAX) ? LEDS_PER_STRIP_MAX : v;
                }
                if (obj["gyroThreshold"].is<float>()) s.gyroThreshold = obj["gyroThreshold"];
                if (obj["accelThreshold"].is<float>()) s.accelThreshold = obj["accelThreshold"];
                if (obj["flickerEnabled"].is<bool>()) s.flickerEnabled = obj["flickerEnabled"];
                Settings.save();
                req->send(200, "application/json", "{\"ok\":true}");
            });
        _server->addHandler(handler);
 
        // Manual ignite/retract from the web UI, for testing without swinging
        // the thing around and hoping the accelerometer cooperates.
        _server->on("/api/ignite", HTTP_POST, [this](AsyncWebServerRequest *req) {
            if (_igniteCallback) _igniteCallback();
            req->send(200, "application/json", "{\"ok\":true}");
        });
        _server->on("/api/retract", HTTP_POST, [this](AsyncWebServerRequest *req) {
            if (_retractCallback) _retractCallback();
            req->send(200, "application/json", "{\"ok\":true}");
        });
 
        _server->begin();
    }
 
    void onIgnite(void (*cb)()) { _igniteCallback = cb; }
    void onRetract(void (*cb)()) { _retractCallback = cb; }
 
private:
    AsyncWebServer *_server = nullptr;
    void (*_igniteCallback)() = nullptr;
    void (*_retractCallback)() = nullptr;
};
 
extern WebInterface Web;
 
