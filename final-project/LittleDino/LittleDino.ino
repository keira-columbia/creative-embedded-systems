// Little Dino | Kira Dabbagh | TTGO T-Display V1.1, USB on the left.
// Use TFT_eSPI Setup25. GPIO27 receives only the divided echo.
#include <TFT_eSPI.h>
TFT_eSPI display;
TFT_eSprite face(&display);
const int trig = 26, echoPin = 27, feed = 0, play = 35;
int food = 70, joy = 65, energy = 85, cm = -1, nearScore = 0;
bool asleep = false, greeted = false, petted = false;
uint32_t lastVisit = 0, lastTick = 0, lastRest = 0, lastFrame = 0,
         lastEvent = 0;
bool napWarning = false;
uint32_t napStart = 0;
const char *message = "Hello!";
// Only a new gesture or button edge resets both nap timers.
void react(const char *words, uint32_t now) {
  message = words;
  lastVisit = lastEvent = now;
  asleep = false;
  napWarning = false;
}
void makeIris();
void setup() {
  Serial.begin(115200);
  pinMode(trig, OUTPUT);
  digitalWrite(trig, LOW);
  pinMode(echoPin, INPUT_PULLDOWN);
  pinMode(feed, INPUT_PULLUP);
  pinMode(play, INPUT);
  display.init();
  display.setRotation(3);
  face.setSwapBytes(false);
  makeIris();
  face.createSprite(240, 135);
  face.setTextDatum(MC_DATUM);
}
void sense(uint32_t now) {
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long us = pulseIn(echoPin, HIGH, 24000);
  cm = us >= 116 && us <= 23200 ? int(us / 58) : -1;
  // A short approach counts even if one echo misses the hand.
  static int away = 0;
  if (cm >= 2 && cm <= 25) {
    away = 0;

    if (!greeted) {
      greeted = true;
      react("Hi there!", now);
      Serial.print("HELLO ");
    }
  } else if (cm < 0 || cm >= 29) {
    if (away < 4) away++;
    if (away >= 4) {
      greeted = false;
      petted = false;
      nearScore = 0;
    }
  } else
    away = 0;
  // Two close samples can score a pet. A miss costs just one point.
  if (cm >= 2 && cm <= 20)
    nearScore = min(4, nearScore + 2);
  else
    nearScore = max(0, nearScore - 1);
  if (nearScore >= 4 && !petted) {
    petted = true;
    joy = min(100, joy + 15);
    react("Purr...", now);
    Serial.print("PET ");
  }
  // A second, closer approach can interrupt a nap even within the greeting
  // zone.
  static int closeSamples = 0, farSamples = 0;
  static bool closeHeld = false;
  if (cm >= 2 && cm <= 10) {
    farSamples = 0;
    closeSamples = min(2, closeSamples + 1);
    if (closeSamples == 2 && !closeHeld) {
      closeHeld = true;
      if (asleep || napWarning || now - lastVisit > 1000) react("Purr...", now);
    }
  } else {
    closeSamples = 0;
    if (cm < 0 || cm >= 15)
      farSamples = min(3, farSamples + 1);
    else
      farSamples = 0;
    if (farSamples >= 3) closeHeld = false;
  }
  Serial.println(cm);
}
void buttons(uint32_t now) {
  static bool prevF = false, prevP = false;
  bool f = !digitalRead(feed), p = !digitalRead(play);
  if (f && !prevF) {
    food = min(100, food + 25);
    react("Yum!", now);
  } else if (p && !prevP) {
    if (energy < 15)
      react("Sleepy...", now);
    else {
      joy = min(100, joy + 20);
      energy -= 15;
      food = max(0, food - 5);
      react("Whee!", now);
    }
  }
  prevF = f;
  prevP = p;
}
// Draw each amber iris once, then move it under the eyelids.
uint16_t iris[55][55];
void makeIris() {
  for (int y = -27; y <= 27; y++)
    for (int x = -27; x <= 27; x++) {
      float r = sqrtf(x * x + y * y), a = atan2f(y, x);
      float light = constrain((y + 24) / 48.f, 0.f, 1.f);
      float grain = 0.81f + 0.14f * sinf(57 * a + r * .25f) +
                    0.11f * cosf(91 * a) + 0.06f * cosf(23 * a - r * .7f);
      float k =
          grain * (.55f + .65f * light) * constrain((27 - r) / 5.f, 0.f, 1.f);
      iris[y + 27][x + 27] = display.color565(
          min(255, int(247 * k)), int((115 + 60 * light) * k), int(35 * k));
    }
}
void eye(int x, int y, int gaze, int lid, bool sad) {
  const uint16_t ink = 0x0843;
  if (lid >= 30) {
    for (int i = -23; i <= 23; i++)
      face.fillCircle(x + i, y + 4 - i * i / 65, 2, 0xA755);
    return;
  }
  face.fillCircle(x, y, 34, 0x3289);
  face.fillCircle(x, y, 33, 0x86B2);
  face.fillCircle(x, y + 1, 32, 0x1966);
  face.fillCircle(x, y, 30, 0xFFF9);
  int u = x + gaze + (x < 120 ? 2 : -2);
  for (int j = -27; j <= 27; j++) {
    int w = int(sqrtf(729 - j * j));
    face.pushImage(u - w, y + j, 2 * w + 1, 1, &iris[j + 27][27 - w]);
  }
  face.fillEllipse(u, y - 1, 16, 23, 0x1083);
  face.fillEllipse(u, y - 2, 14, 21, 0x0021);
  for (int j = -17; j <= -5; j++) {
    int w = int(12 * sqrtf(1.f - sq((j + 11) / 7.f)));
    face.drawFastHLine(u - w, y + j, 2 * w + 1,
                       display.color565(9, 21 - j, 30 - 2 * j));
  }
  for (int i = -9; i <= 9; i++)
    face.drawPixel(u + i, y + 24 - i * i / 45, 0xFF50);
  face.fillCircle(u - 8, y - 12, 7, TFT_WHITE);
  face.fillCircle(u + 9, y + 8, 3, 0xDFFF);
  face.fillCircle(u + 3, y - 16, 2, TFT_WHITE);
  if (lid) {
    face.fillRect(x - 34, y - 34, 69, lid, ink);
    face.fillRect(x - 34, y + 35 - lid, 69, lid, ink);
  }
  if (sad)
    for (int i = -14; i <= 14; i++)
      face.fillCircle(x + i, y - 26 + (x < 120 ? -i : i) / 3, 2, 0xA755);
}
void drawPet(uint32_t now) {
  const uint16_t bg = 0x0843, mint = 0x9FF5, peach = 0xFCB0;
  face.fillSprite(bg);
  face.setTextColor(mint, bg);
  bool excited = !asleep && now - lastEvent < 1800;
  bool sad = !excited && (food < 30 || joy < 30);
  const char *m = asleep       ? "Zzz..."
                  : excited    ? message
                  : napWarning ? "Nap time"
                  : food < 30  ? "Feed me"
                  : joy < 30   ? "Play?"
                               : "Hi!";
  face.drawString(m, 120, 30, 2);
  int y = 71 + (excited ? int(2 * sin(now * .025)) : 0);
  int gaze = int(2 * sin(now * .002));
  int phase = now % 3700;
  int lid = asleep ? 32 : max(0, 32 - abs(phase - 160) / 5);
  eye(65, y, gaze, lid, sad);
  eye(175, y, gaze, lid, sad);
  for (int x = 29; x <= 211; x += 182) face.fillEllipse(x, 95, 9, 4, peach);
  // Rounded muzzle with a soft highlight and inset nostrils.
  int nose = 81 + (now / 850) % 2;
  face.fillEllipse(120, nose + 2, 25, 17, 0x2207);
  for (int j = -16; j <= 16; j++) {
    int w = int(25 * sqrtf(1.f - sq(j / 16.f)));
    float t = 1.f - sq((j + 6) / 25.f);
    face.drawFastHLine(
        120 - w, nose + j, 2 * w + 1,
        display.color565(42 + 101 * t, 93 + 118 * t, 69 + 66 * t));
  }
  face.fillEllipse(120, nose - 11, 6, 1, 0xC7B6);
  for (int side = -1; side <= 1; side += 2) {
    int nx = 120 + side * 10;
    face.fillEllipse(nx, nose, 5, 6, 0xBFB4);
    face.fillEllipse(nx, nose - 1, 5, 6, 0x3C09);
    for (int j = -4; j <= 4; j++)
      face.drawFastHLine(nx - 2 - side * j / 3, nose - 1 + j,
                         abs(j) == 4 ? 3 : 5, 0x10E4);
  }
  for (int i = -11; i <= 11; i++)
    face.fillCircle(120 + i, nose + 10 + (sad ? 1 : -1) * i * i / 23, 1,
                    0x10E4);
  int values[] = {food, joy, energy};
  const char *names[] = {"FOOD", "JOY", "ENERGY"};
  uint16_t colors[] = {0xA7B2, 0xFBF3, 0xFE29};
  for (int i = 0; i < 3; i++) {
    int x = 6 + 78 * i;
    face.setTextColor(colors[i], bg);
    face.drawString(String(names[i]) + " " + String(values[i]), x + 36, 7, 1);
    face.fillRect(x, 14, 72, 6, 0x2947);
    face.fillRect(x, 14, 72 * values[i] / 100, 6, colors[i]);
  }
  face.setTextColor(TFT_WHITE, bg);
  face.drawString("Top: Feed   Bottom: Play", 120, 120, 2);
  if (excited && strcmp(message, "Purr...") == 0) {
    for (int x = 15; x <= 225; x += 210) {
      int y = 65 - ((now - lastEvent) / 45) % 32;
      face.fillCircle(x - 4, y, 5, 0xFAD1);
      face.fillCircle(x + 4, y, 5, 0xFAD1);
      face.fillTriangle(x - 9, y + 1, x + 9, y + 1, x, y + 11, 0xFAD1);
    }
  }
  face.pushSprite(0, 0);
}
// Finish the reaction before starting a five-second low-energy warning.
void updateSleep(uint32_t now) {
  if (asleep) return;
  if (energy < 15 && !napWarning && now - lastEvent >= 1800) {
    napWarning = true;
    napStart = now;
  }
  if (napWarning ? now - napStart >= 5000 : now - lastVisit >= 10000) {
    asleep = true;
    napWarning = false;
    lastRest = now;
    Serial.println("SLEEP");
  }
}
void loop() {
  uint32_t now = millis();
  if (now - lastFrame < 50) return;
  lastFrame = now;
  static uint32_t lastPing = 0;
  buttons(now);
  if (now - lastPing >= 100) {
    lastPing = now;
    sense(now);
  }
  updateSleep(now);
  if (now - lastTick >= 60000) {
    lastTick = now;
    food = max(0, food - 2);
    joy = max(0, joy - 3);
  }
  if (now - lastRest >= 2000) {
    lastRest = now;
    if (asleep) energy = min(100, energy + 5);
  }
  drawPet(now);
}
