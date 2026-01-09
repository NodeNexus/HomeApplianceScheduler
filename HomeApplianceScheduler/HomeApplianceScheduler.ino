/*
 * ESP32 home appliance scheduler
 * Two relays, one on/off period per appliance per weekday, timed by a DS3231.
 * The plan survives power cuts and needs no internet connection.
 */
#include <WiFi.h>
#include <Wire.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <RTClib.h>
#include "page.h"

const char *AP_SSID = "Scheduler-ESP32";
const char *AP_PASSWORD = "change-me-123";  // 8 characters or more

constexpr uint8_t RELAY_PINS[2] = {19, 18};
constexpr uint8_t RELAY_ON = HIGH;  // use LOW for relay boards that switch on a low signal

struct Period {
  uint16_t on, off;  // minutes after midnight, equal means unused
};
Period plan[2][7] = {};  // [appliance][weekday], Sunday is 0

RTC_DS3231 rtc;
Preferences prefs;
AsyncWebServer server(80);

bool rtcFound = false, clockValid = false, relayOn[2] = {false, false};
uint32_t clockNow = 0;
// Web handlers run in another task, so they leave work here for loop() to do.
volatile uint32_t pendingClock = 0;
volatile bool planChanged = false;

bool isActive(const Period *week, uint8_t day, uint16_t minute) {
  const Period &today = week[day], &yesterday = week[(day + 6) % 7];
  if (today.on < today.off && minute >= today.on && minute < today.off) return true;
  if (today.on > today.off && minute >= today.on) return true;    // runs past midnight tonight
  return yesterday.on > yesterday.off && minute < yesterday.off;  // still running from last night
}

// Reads a whole number from the posted form. False if it is missing or out of range.
bool formNumber(AsyncWebServerRequest *request, const char *name, long low, long high, long &out) {
  if (!request->hasParam(name, true)) return false;
  const String text = request->getParam(name, true)->value();
  char *end = nullptr;
  out = strtol(text.c_str(), &end, 10);
  return text.length() > 0 && *end == '\0' && out >= low && out <= high;
}

void updateRelays() {
  const DateTime now(clockNow);
  for (int i = 0; i < 2; i++) {
    const bool on = rtcFound && clockValid && isActive(plan[i], now.dayOfTheWeek(), now.hour() * 60 + now.minute());
    if (on != relayOn[i]) Serial.printf("Appliance %d %s\n", i + 1, on ? "on" : "off");
    relayOn[i] = on;
    digitalWrite(RELAY_PINS[i], on ? RELAY_ON : !RELAY_ON);
  }
}

void setup() {
  Serial.begin(115200);
  for (uint8_t pin : RELAY_PINS) {
    digitalWrite(pin, !RELAY_ON);
    pinMode(pin, OUTPUT);
  }
  prefs.begin("scheduler");
  if (prefs.getBytesLength("plan") == sizeof(plan)) prefs.getBytes("plan", plan, sizeof(plan));

  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.printf("Join Wi-Fi \"%s\" and open http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", PAGE);
  });
  server.on("/api/state", HTTP_GET, [](AsyncWebServerRequest *request) {
    const DateTime now(clockNow);
    JsonDocument doc;
    doc["rtc"] = rtcFound;
    doc["valid"] = clockValid;
    doc["day"] = now.dayOfTheWeek();
    doc["minute"] = now.hour() * 60 + now.minute();
    for (int i = 0; i < 2; i++) {
      doc["relays"][i] = relayOn[i];
      for (int d = 0; d < 7; d++) {
        doc["plan"][i][d][0] = plan[i][d].on;
        doc["plan"][i][d][1] = plan[i][d].off;
      }
    }
    String body;
    serializeJson(doc, body);
    request->send(200, "application/json", body);
  });
  server.on("/api/plan", HTTP_POST, [](AsyncWebServerRequest *request) {
    long device, day = 0, on, off;
    const bool everyDay = request->hasParam("day", true) && request->getParam("day", true)->value() == "all";
    if (!formNumber(request, "device", 1, 2, device) || !formNumber(request, "on", 0, 1439, on) ||
        !formNumber(request, "off", 0, 1439, off) || (!everyDay && !formNumber(request, "day", 0, 6, day))) {
      request->send(400, "text/plain", "Check the appliance, day and times.");
      return;
    }
    for (long d = everyDay ? 0 : day; d <= (everyDay ? 6 : day); d++) plan[device - 1][d] = {(uint16_t)on, (uint16_t)off};
    planChanged = true;
    request->send(200, "text/plain", "Saved.");
  });
  server.on("/api/clock", HTTP_POST, [](AsyncWebServerRequest *request) {
    long epoch;
    if (!formNumber(request, "epoch", 1700000000L, 2147483647L, epoch)) {
      request->send(400, "text/plain", "That time does not look right.");
      return;
    }
    pendingClock = epoch;
    request->send(200, "text/plain", "Clock set.");
  });
  server.begin();
}

void loop() {
  static uint32_t lastTry = -5000;
  if (!rtcFound && millis() - lastTry >= 5000) {
    lastTry = millis();
    rtcFound = rtc.begin();
    if (rtcFound) clockValid = !rtc.lostPower();
    else Serial.println("DS3231 not found. Check SDA (GPIO21) and SCL (GPIO22).");
  }
  if (rtcFound && pendingClock) {
    rtc.adjust(DateTime((uint32_t)pendingClock));
    pendingClock = 0;
    clockValid = true;
  }
  if (planChanged) {
    planChanged = false;
    prefs.putBytes("plan", plan, sizeof(plan));
  }
  if (rtcFound) clockNow = rtc.now().unixtime();
  updateRelays();
  delay(250);
}
