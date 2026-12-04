#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
// Keep Arduino_JSON after TFT/ESP32 headers: its typeof macro conflicts otherwise.
#include <Arduino_JSON.h>
#include "secrets.h"
#include "Rules.h"

TFT_eSPI tft;
TFT_eSprite screen(&tft);
Preferences prefs;
const int SERVO_PIN = 27;
const int PWM_CHANNEL = 4;
const char *items[] = {"COAT",    "SCARF",      "UMBRELLA",
                       "SUN HAT", "SUNGLASSES", "IDLE (left)"};
// Original pulse order. The one-time direction correction in setup() mirrors
// these defaults for this build; stored calibration overrides them afterward.
int pulses[] = {1000, 1250, 1500, 1750, 2000, 800};
const char *url = "https://api.open-meteo.com/v1/"
                  "forecast?latitude=40.8075&longitude=-73.9626&current="
                  "apparent_temperature,weather_code,is_day&timezone=America%"
                  "2FNew_York&hourly=apparent_temperature,precipitation_"
                  "probability,uv_index,weather_code&forecast_hours=3";
const Forecast demos[] = {{5, 80, 1, false},
                          {25, 0, 6, false},
                          {18, 70, 4, false},
                          {20, 90, 1, true},
                          {20, 0, 1, false}};
QueueHandle_t results;
struct Result {
  Forecast forecast;
  float currentFeels;
  bool ok;
};
float currentFeels = 0;
const char *scenarios[] = {"COLD + RAIN", "SUNNY", "RAIN + SUN", "THUNDERSTORM",
                           "MILD + DRY"};
Forecast live = {0, 0, 0, false};
bool hasLive = false;
bool failed = false;
bool demo = false;
int scene = 0;
int selected = -1;
int calibration = -1;
int pulseNow = 1500;
unsigned long fetchedAt = 0;
unsigned long movedAt = 0;
unsigned long drawAt = 0;
unsigned long pwmAt = 0;

void fetchTask(void *) {
  for (;;) {
    Result result = {};
    if (WiFi.status() != WL_CONNECTED) {
      WiFi.disconnect();
      vTaskDelay(pdMS_TO_TICKS(150));
      int count = WiFi.scanNetworks();
      Serial.printf("SCAN count=%d target=%s\n", count, WIFI_SSID);
      for (int i = 0; i < count; ++i) {
        String found = WiFi.SSID(i);
        Serial.printf("NETWORK %s channel=%d RSSI=%d\n", found.c_str(),
                      WiFi.channel(i), WiFi.RSSI(i));
      }
      WiFi.scanDelete();
      if (strlen(WIFI_SSID))
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      for (int n = 0; n < 20 && WiFi.status() != WL_CONNECTED; ++n)
        vTaskDelay(pdMS_TO_TICKS(500));
    }
    if (WiFi.status() == WL_CONNECTED) {
      WiFiClientSecure client;
      // Public, non-sensitive forecast only; see README about TLS verification.
      client.setInsecure();
      HTTPClient http;
      http.setConnectTimeout(6000);
      http.setTimeout(6000);
      if (http.begin(client, url) && http.GET() == 200) {
        JSONVar root = JSON.parse(http.getString());
        JSONVar h = root["hourly"];
        const char *fields[] = {"apparent_temperature",
                                "precipitation_probability", "uv_index",
                                "weather_code"};
        bool valid = JSON.typeof(root) != "undefined";
        for (int j = 0; j < 4; ++j) {
          valid = valid && JSON.typeof(h[fields[j]]) == "array" &&
                  h[fields[j]].length() >= 3;
          for (int i = 0; valid && i < 3; ++i)
            valid = JSON.typeof(h[fields[j]][i]) == "number";
        }
        valid = valid && JSON.typeof(root["current"]["apparent_temperature"]) ==
                             "number";
        valid = valid &&
                JSON.typeof(root["current"]["weather_code"]) == "number" &&
                JSON.typeof(root["current"]["is_day"]) == "number";
        if (valid) {
          int currentCode = (int)root["current"]["weather_code"];
          result.forecast.sunny = (int)root["current"]["is_day"] == 1 &&
                                  currentCode >= 0 && currentCode <= 2;
          result.currentFeels = (double)root["current"]["apparent_temperature"];
          result.forecast.cold = 100;
          for (int i = 0; i < 3; ++i) {
            float temp = (double)h["apparent_temperature"][i];
            int rain = (int)h["precipitation_probability"][i];
            float uv = (double)h["uv_index"][i];
            int code = (int)h["weather_code"][i];
            result.forecast.cold = min(result.forecast.cold, temp);
            result.forecast.rain = max(result.forecast.rain, rain);
            result.forecast.uv = max(result.forecast.uv, uv);
            result.forecast.storm |= code == 95 || code == 96 || code == 99;
          }
          result.ok = true;
        }
      }
      http.end();
    }
    xQueueOverwrite(results, &result);
    // Retry failures sooner; successful forecasts refresh every four minutes.
    vTaskDelay(pdMS_TO_TICKS(result.ok ? 240000 : 15000));
  }
}

void draw() {
  uint16_t bg = demo ? TFT_MAROON : TFT_NAVY;
  screen.fillSprite(bg);
  screen.setTextColor(TFT_WHITE, bg);
  screen.setTextWrap(false);
  screen.setTextSize(2);
  screen.setCursor(6, 4);
  if (calibration >= 0) {
    screen.print("ALIGN POINTER");
    screen.setTextSize(1);
    screen.setCursor(6, 32);
    screen.printf("%s : %d us", items[calibration], pulses[calibration]);
    screen.setCursor(6, 57);
    screen.print("Button 0: -10  Button 35: +10");
    screen.setCursor(6, 80);
    screen.print("Hold both: save and next item");
    screen.pushSprite(0, 0);
    return;
  }
  bool stale = failed || WiFi.status() != WL_CONNECTED;
  screen.print(demo ? "SAMPLE WEATHER"
                    : (hasLive && stale ? "SAVED WEATHER" : "LIVE WEATHER"));
  screen.setTextSize(1);
  screen.setCursor(6, 25);
  screen.print(demo ? scenarios[scene] : "Morningside Heights, NYC");
  if (!demo && !hasLive) {
    screen.setCursor(6, 48);
    screen.print(WiFi.status() == WL_CONNECTED
                     ? "Downloading forecast..."
                     : "Connecting to Barnard Guest...");
    screen.setCursor(6, 70);
    screen.print("Waiting for real weather data.");
  } else {
    Forecast f = demo ? demos[scene] : live;
    uint8_t mask = recommend(f);
    screen.setTextSize(2);
    screen.setCursor(6, 39);
    screen.printf("Feels %s%.0fC", demo ? "" : "now ",
                  demo ? f.cold : currentFeels);
    screen.setTextSize(1);
    screen.setCursor(6, 59);
    screen.printf("Forecast low %.0fC | Rain %d%%", f.cold, f.rain);
    screen.setCursor(6, 71);
    if (f.storm)
      screen.print("THUNDER: check alerts / stay in");
    else
      screen.printf("3-hour outlook | UV %.1f | Bring:", f.uv);
    if (!mask) {
      screen.setCursor(6, 86);
      screen.print(f.storm ? "Check conditions before leaving"
                           : "Nothing extra needed");
    }
    for (int i = 0, row = 0; i < 5; ++i) {
      if (mask & (1 << i)) {
        screen.setCursor(6 + (row % 2) * 118, 85 + (row / 2) * 11);
        screen.print(items[i]);
        ++row;
      }
    }
    screen.setCursor(6, 111);
    if (demo)
      screen.printf("FAKE DATA - example %d of 5", scene + 1);
    else
      screen.printf("Open-Meteo | %lum old%s", (millis() - fetchedAt) / 60000,
                    stale ? " OFFLINE" : "");
  }
  screen.setCursor(6, 124);
  screen.print(demo ? "0: back to LIVE  35: next example"
                    : "Automatic updates - no buttons needed");
  screen.pushSprite(0, 0);
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  pinMode(35, INPUT); // This board provides the button pull-up externally.
  tft.init();
  tft.setRotation(3); // 180-degree flip for the mounted board.
  screen.createSprite(240, 135);
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);
  prefs.begin("weather-rack", false);
  for (int i = 0; i < 6; ++i) {
    String key = "p" + String(i);
    pulses[i] = prefs.getInt(key.c_str(), pulses[i]);
  }
  // Correct the observed mirrored mounting once; preserve later calibration.
  if (!prefs.getBool("directionFixed", false)) {
    int previousCoat = pulses[0];
    int previousScarf = pulses[1];
    pulses[0] = pulses[4];
    pulses[1] = pulses[3];
    pulses[3] = previousScarf;
    pulses[4] = previousCoat;
    pulses[5] = 3000 - pulses[5];
    for (int i = 0; i < 6; ++i) {
      String key = "p" + String(i);
      prefs.putInt(key.c_str(), pulses[i]);
    }
    prefs.putBool("directionFixed", true);
  }
  ledcSetup(PWM_CHANNEL, 50, 16);
  ledcAttachPin(SERVO_PIN, PWM_CHANNEL);
  ledcWrite(PWM_CHANNEL, 1500UL * 65535 / 20000);
  // Hold both buttons while running to enter physical alignment calibration.
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  if (strlen(WIFI_SSID))
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  results = xQueueCreate(1, sizeof(Result));
  xTaskCreatePinnedToCore(fetchTask, "weather", 12288, nullptr, 1, nullptr, 0);
  draw();
}

void loop() {
  unsigned long now = millis();
  // USB setup commands: u = hold umbrella position; l = resume normal
  // operation. Positions 0..5 select an item; s saves its adjusted pulse.
  if (Serial.available()) {
    char command = Serial.read();
    if (command == 'u')
      calibration = 2;
    if (command >= '0' && command <= '5')
      calibration = command - '0';
    if (command == 'l') {
      calibration = -1;
      demo = false;
      selected = -1;
      movedAt = 0;
    }
    if (command == 's' && calibration >= 0) {
      String key = "p" + String(calibration);
      prefs.putInt(key.c_str(), pulses[calibration]);
    }
    Serial.printf("ALIGN item=%d pulse=%d\n", calibration,
                  calibration >= 0 ? pulses[calibration] : pulseNow);
  }
  static unsigned long diagnosticAt = 0;
  if (now - diagnosticAt > 5000) {
    Serial.printf("WIFI status=%d RSSI=%d IP=%s LIVE=%d\n", (int)WiFi.status(),
                  WiFi.RSSI(), WiFi.localIP().toString().c_str(), hasLive);
    diagnosticAt = now;
  }
  Result result;
  if (xQueueReceive(results, &result, 0) == pdTRUE) {
    failed = !result.ok;
    Serial.printf("FORECAST success=%d\n", result.ok);
    if (result.ok) {
      live = result.forecast;
      currentFeels = result.currentFeels;
      hasLive = true;
      fetchedAt = now;
      selected = -1;
      movedAt = 0;
    }
  }
  static bool aPrev = false, bPrev = false, bothSaved = false;
  static unsigned long bothSince = 0, lastKey = 0;
  bool a = digitalRead(0) == LOW, b = digitalRead(35) == LOW;
  if (a && b) {
    if (!bothSince)
      bothSince = now;
    if (now - bothSince > 1200 && !bothSaved) {
      bothSaved = true;
      if (calibration < 0)
        calibration = 0;
      else {
        String key = "p" + String(calibration);
        prefs.putInt(key.c_str(), pulses[calibration]);
        if (++calibration == 6)
          calibration = -1;
      }
    }
  } else {
    bothSince = 0;
    bothSaved = false;
    if (now - lastKey > 180) {
      if (a && !aPrev && !bPrev) {
        if (calibration >= 0)
          pulses[calibration] = max(800, pulses[calibration] - 10);
        else {
          demo = false;
          selected = -1;
          movedAt = 0;
        }
        lastKey = now;
      }
      if (b && !bPrev && !aPrev) {
        if (calibration >= 0)
          pulses[calibration] = min(2200, pulses[calibration] + 10);
        else if (demo) {
          scene = (scene + 1) % 5;
          selected = -1;
          movedAt = 0;
        }
        lastKey = now;
      }
    }
  }
  static unsigned long exampleHeldAt = 0;
  if (b && !a && !demo && calibration < 0) {
    if (!exampleHeldAt)
      exampleHeldAt = now;
    if (now - exampleHeldAt >= 3000) {
      demo = true;
      scene = 0;
      selected = -1;
      movedAt = 0;
    }
  } else
    exampleHeldAt = 0;
  aPrev = a;
  bPrev = b;
  Forecast f = demo ? demos[scene] : live;
  uint8_t mask = (demo || hasLive) ? recommend(f) : 0;
  if (calibration < 0 && now - movedAt > 2500) {
    selected = -1;
    static int last = -1;
    for (int n = 1; n <= 5; ++n) {
      int i = (last + n) % 5;
      if (mask & (1 << i)) {
        selected = i;
        last = i;
        break;
      }
    }
    movedAt = now;
  }
  int target = calibration >= 0
                   ? pulses[calibration]
                   : (selected >= 0 ? pulses[selected] : pulses[5]);
  if (now - pwmAt >= 20) {
    pulseNow += constrain(target - pulseNow, -12, 12);
    ledcWrite(PWM_CHANNEL, (uint32_t)pulseNow * 65535UL / 20000UL);
    pwmAt = now;
  }
  if (now - drawAt > 350) {
    draw();
    drawAt = now;
  }
  delay(5);
}
