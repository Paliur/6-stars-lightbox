// Six Stars Lightbox
// Copyright 2026 Paliur (https://paliur.com)
// Licensed under the PolyForm Noncommercial License 1.0.0: https://polyformproject.org/licenses/noncommercial/1.0.0

#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include "Input.h"
#include "SpiLedStrip.h"
#include "State.h"
#include "WebPage.h"
#include "SetupPage.h"
#include "Logo.h"

const int NUM_STARS = 6;

const int LEDS_PER_STAR = 7;
const int CENTER_LED = 0;  // index of the center LED on each disc; the other six form the ring

const uint8_t PIN_LEDS = 4;
const uint8_t PIN_ENCODER_A = 5;
const uint8_t PIN_ENCODER_B = 6;
const uint8_t PIN_ENCODER_BUTTON = 7;
const uint8_t PIN_COLOR_BUTTON = 10;
const uint8_t PIN_MODE_BUTTON = 3;

const int8_t ENCODER_DIRECTION = -1;  // set to 1 if turning clockwise goes the wrong way
const uint8_t ENCODER_STEPS_PER_DETENT = 4;

const uint16_t MAX_CURRENT_MA = 1200;  // LEDs are dimmed when a frame would draw more
const uint8_t MA_PER_CHANNEL = 17;     // approximate draw of one LED channel at full power

// Cool white, before calibration. Values set in calibration mode are stored on the board per star
// (star 1 is the first on the data line, on the right seen from the front).
const uint8_t DEFAULT_WHITE_BLUE = 60;
const uint8_t DEFAULT_WHITE_GREEN = 10;
const uint8_t WHITE_W = 255;
const Rgbw GTA_RED = {255, 0, 0, 0};

const unsigned long BLINK_HALF_PERIOD_MS = 500;
const unsigned long MODE_LONG_PRESS_MS = 2000;
const unsigned long CALIBRATION_COMBO_MS = 3000;
const unsigned long FRAME_MS = 20;
const unsigned long SAVE_DELAY_MS = 3000;  // waits for the settings to settle before writing flash
const uint8_t CALIBRATION_STEP = 3;
const uint8_t CALIBRATION_FLASHES = 3;
const unsigned long CALIBRATION_FLASH_MS = 200;
const uint8_t MAX_EFFECT_SPEED = 10;

const char *HOSTNAME = "sixstars";
const char *SETUP_NETWORK = "SixStars-Setup";
const unsigned long PAIRING_HOLD_MS = 5000;
const unsigned long PAIRING_TIMEOUT_MS = 10UL * 60 * 1000;
const Rgbw PAIRING_COLOR = {0, 0, 255, 0};
const unsigned long RESTART_DELAY_MS = 1500;
const char *EFFECT_NAMES[] = {"Rainbow chase", "Color wheel", "Confetti", "Police", "Split beacon", "Custom"};
const uint8_t CUSTOM_HUES = 24;  // knob steps around the color wheel in the Custom effect, plus white

const int NUM_LEDS = NUM_STARS * LEDS_PER_STAR;

SpiLedStrip strip;
Preferences storage;

RotaryEncoder knob(PIN_ENCODER_A, PIN_ENCODER_B, ENCODER_DIRECTION, ENCODER_STEPS_PER_DETENT);
Button knobButton(PIN_ENCODER_BUTTON, PAIRING_HOLD_MS);
Button colorButton(PIN_COLOR_BUTTON);
Button modeButton(PIN_MODE_BUTTON, MODE_LONG_PRESS_MS);

SavedState state;
bool powerOn = true;
bool saveRequested = false;
unsigned long lastChangeAt = 0;

uint8_t whiteBlue[NUM_STARS];
uint8_t whiteGreen[NUM_STARS];
int calibrationStar = 0;
bool calibratingBlue = true;
unsigned long calibrationFlashUntil = 0;
Mode modeBeforeCalibration = Mode::Gta;
bool comboHandled = false;

WebServer server(80);
DNSServer dnsServer;
NetworkState network = NetworkState::Off;
String savedSsid;
String savedPassword;
bool mdnsStarted = false;
bool pairing = false;
bool serverStarted = false;
unsigned long pairingStartedAt = 0;
unsigned long restartAt = 0;

CustomStar customStars[NUM_STARS];
CustomSettings custom;
int customKnobColor = 0;  // 0: white, 1 to CUSTOM_HUES: hues around the wheel

Rgbw frame[NUM_LEDS];
Rgbw sentFrame[NUM_LEDS];
float effectTime = 0;
float confettiFrom[NUM_LEDS], confettiTo[NUM_LEDS], confettiProgress[NUM_LEDS];

// Fully saturated color; turns = 0 to 1 around the color wheel (red, yellow, green, cyan, blue, magenta).
Rgbw hue(float turns) {
  float h = (turns - floorf(turns)) * 6;
  int sector = int(h);
  uint8_t rise = uint8_t((h - sector) * 255);
  uint8_t fall = 255 - rise;
  switch (sector) {
    case 0: return {255, rise, 0, 0};
    case 1: return {fall, 255, 0, 0};
    case 2: return {0, 255, rise, 0};
    case 3: return {0, fall, 255, 0};
    case 4: return {rise, 0, 255, 0};
    default: return {255, 0, fall, 0};
  }
}

Rgbw starWhite(int star) {
  return {0, whiteGreen[star], whiteBlue[star], WHITE_W};
}

// Position of a ring LED around the disc, 0 to 5.
int ringPosition(int led) {
  return (led - CENTER_LED - 1 + LEDS_PER_STAR) % LEDS_PER_STAR;
}

bool isLeftHalf(int star) {
  return star >= NUM_STARS / 2;
}

// Two flashes on side 0 during the first half of each cycle, two on side 1 during the second half.
bool beaconFlash(float cycle, int side) {
  float t = cycle - floorf(cycle) - side * 0.5f;
  return (t >= 0 && t < 0.09f) || (t >= 0.16f && t < 0.25f);
}

uint32_t milliamps(Rgbw color) {
  return uint32_t(color.r + color.g + color.b + color.w) * MA_PER_CHANNEL / 255;
}

void fillStar(int star, Rgbw color) {
  for (int i = 0; i < LEDS_PER_STAR; i++) frame[star * LEDS_PER_STAR + i] = color;
}

// Returns the draw of all stars lit: the current cap is based on it, so blinking or changing the
// number of lit stars never changes the brightness of the others.
uint32_t renderGta(unsigned long now) {
  bool visible = !state.gtaBlink || (now / BLINK_HALF_PERIOD_MS) % 2 == 0;
  uint32_t fullDraw = 0;
  for (int star = 0; star < NUM_STARS; star++) {
    Rgbw color = state.gtaColor == GtaColor::White ? starWhite(star) : GTA_RED;
    fullDraw += milliamps(color) * LEDS_PER_STAR;
    bool lit = visible && star < state.litStars;
    fillStar(star, lit ? color : Rgbw{0, 0, 0, 0});
  }
  return fullDraw;
}

void renderEffect() {
  const Rgbw red = {255, 0, 0, 0};
  const Rgbw blue = {0, 0, 255, 0};
  const Rgbw off = {0, 0, 0, 0};

  for (int star = 0; star < NUM_STARS; star++) {
    for (int led = 0; led < LEDS_PER_STAR; led++) {
      int index = star * LEDS_PER_STAR + led;
      bool center = led == CENTER_LED;
      Rgbw color = off;

      switch (state.effect) {
        case Effect::RainbowChase:
          color = hue(effectTime * 0.25f - star / 6.0f);
          break;
        case Effect::ColorWheel:
          if (!center) color = hue(ringPosition(led) / 6.0f + effectTime * 0.15f + star / 12.0f);
          break;
        case Effect::Confetti: {
          float delta = confettiTo[index] - confettiFrom[index];
          delta -= roundf(delta);
          color = hue(confettiFrom[index] + delta * confettiProgress[index]);
          break;
        }
        case Effect::Police: {
          int side = isLeftHalf(star) ? 0 : 1;
          if (beaconFlash(effectTime, side)) color = side == 0 ? red : blue;
          break;
        }
        case Effect::SplitBeacon: {
          int side = ringPosition(led) < 3 ? 0 : 1;
          if (!center && beaconFlash(effectTime + star * 0.5f, side)) color = side == 0 ? red : blue;
          break;
        }
        default:
          break;
      }
      frame[index] = color;
    }
  }
}

uint32_t renderCalibration(unsigned long now) {
  uint32_t fullDraw = 0;
  for (int star = 0; star < NUM_STARS; star++) {
    fillStar(star, starWhite(star));
    fullDraw += milliamps(starWhite(star)) * LEDS_PER_STAR;
  }
  if (now < calibrationFlashUntil && (calibrationFlashUntil - now) / CALIBRATION_FLASH_MS % 2 == 1) {
    fillStar(calibrationStar, {0, 0, 0, 0});
  }
  return fullDraw;
}

Rgbw customColor(int star) {
  const CustomStar &c = customStars[star];
  return c.white ? starWhite(star) : Rgbw{c.r, c.g, c.b, 0};
}

Rgbw scaled(Rgbw color, float level) {
  return {uint8_t(color.r * level), uint8_t(color.g * level), uint8_t(color.b * level), uint8_t(color.w * level)};
}

// Returns the draw of all lit stars at full level, for the same reason as renderGta().
uint32_t renderCustom(unsigned long now) {
  float period = 2.2f - 0.2f * custom.speed;  // seconds per cycle: 2 s at speed 1, 0.2 s at speed 10
  uint32_t fullDraw = 0;
  for (int star = 0; star < NUM_STARS; star++) {
    const CustomStar &c = customStars[star];
    Rgbw color = customColor(star);
    if (!c.on) {
      fillStar(star, {0, 0, 0, 0});
      continue;
    }
    fullDraw += milliamps(color) * LEDS_PER_STAR;
    float phase = now / 1000.0f / period + (custom.wave ? star / float(NUM_STARS) : 0);
    phase -= floorf(phase);
    float level = 1;
    if (c.animation == Animation::Blink) level = phase < 0.5f ? 1 : 0;
    if (c.animation == Animation::Breathe) level = 0.55f - 0.45f * cosf(phase * 2 * PI);
    fillStar(star, scaled(color, level));
  }
  return fullDraw;
}

// Two short flashes, then a one-second pause.
void renderPairing(unsigned long now) {
  unsigned long t = (now - pairingStartedAt) % 1450;
  bool lit = t < 150 || (t >= 300 && t < 450);
  for (int star = 0; star < NUM_STARS; star++) fillStar(star, lit ? PAIRING_COLOR : Rgbw{0, 0, 0, 0});
}

void advanceEffects(float seconds) {
  float step = seconds * state.effectSpeed / 5.0f;
  effectTime += step;
  for (int i = 0; i < NUM_LEDS; i++) {
    confettiProgress[i] += step * 0.5f;
    if (confettiProgress[i] >= 1) {
      confettiFrom[i] = confettiTo[i];
      confettiTo[i] = random(1000) / 1000.0f;
      confettiProgress[i] = random(300) / 1000.0f;
    }
  }
}

// Scales the frame down if drawMa exceeds MAX_CURRENT_MA (0: use the frame's own draw), then sends it only if it changed.
void showFrame(uint32_t drawMa) {
  if (drawMa == 0) {
    for (const Rgbw &p : frame) drawMa += milliamps(p);
  }
  float scale = drawMa > MAX_CURRENT_MA ? float(MAX_CURRENT_MA) / drawMa : 1.0f;

  bool changed = false;
  for (int i = 0; i < NUM_LEDS; i++) {
    Rgbw p = frame[i];
    if (scale < 1) p = {uint8_t(p.r * scale), uint8_t(p.g * scale), uint8_t(p.b * scale), uint8_t(p.w * scale)};
    if (memcmp(&p, &sentFrame[i], sizeof(Rgbw)) != 0) changed = true;
    sentFrame[i] = p;
  }
  if (!changed) return;

  for (int i = 0; i < NUM_LEDS; i++) strip.setPixel(i, sentFrame[i].r, sentFrame[i].g, sentFrame[i].b, sentFrame[i].w);
  strip.show();
}

void requestSave(unsigned long now) {
  saveRequested = true;
  lastChangeAt = now;
}

void loadSettings() {
  storage.begin("lightbox", true);
  SavedState saved;
  if (storage.getBytes("state", &saved, sizeof(saved)) == sizeof(saved) && saved.version == SavedState::VERSION) {
    state = saved;
  }
  memset(whiteBlue, DEFAULT_WHITE_BLUE, NUM_STARS);
  memset(whiteGreen, DEFAULT_WHITE_GREEN, NUM_STARS);
  if (storage.getBytesLength("blue") == NUM_STARS) storage.getBytes("blue", whiteBlue, NUM_STARS);
  if (storage.getBytesLength("green") == NUM_STARS) storage.getBytes("green", whiteGreen, NUM_STARS);
  CustomSettings savedCustom;
  if (storage.getBytes("custom", &savedCustom, sizeof(savedCustom)) == sizeof(savedCustom) &&
      savedCustom.version == CustomSettings::VERSION &&
      storage.getBytesLength("customStars") == sizeof(customStars)) {
    custom = savedCustom;
    storage.getBytes("customStars", customStars, sizeof(customStars));
  }
  storage.end();

  if (state.mode >= Mode::Calibration) state.mode = Mode::Gta;
  if (state.litStars > NUM_STARS) state.litStars = NUM_STARS;
  if (state.effect >= Effect::Count) state.effect = Effect::RainbowChase;
  state.effectSpeed = constrain(state.effectSpeed, 1, MAX_EFFECT_SPEED);
  custom.speed = constrain(custom.speed, 1, MAX_EFFECT_SPEED);
  for (CustomStar &c : customStars) {
    if (c.animation >= Animation::Count) c.animation = Animation::Steady;
  }
}

void saveState() {
  storage.begin("lightbox", false);
  storage.putBytes("state", &state, sizeof(state));
  storage.putBytes("custom", &custom, sizeof(custom));
  storage.putBytes("customStars", customStars, sizeof(customStars));
  storage.end();
}

void saveCalibration() {
  storage.begin("lightbox", false);
  storage.putBytes("blue", whiteBlue, NUM_STARS);
  storage.putBytes("green", whiteGreen, NUM_STARS);
  storage.end();
}

void handleGtaControls(int turn, unsigned long now) {
  if (turn != 0) {
    state.litStars = constrain(state.litStars + turn, 0, NUM_STARS);
    requestSave(now);
  }
  if (colorButton.wasClicked()) {
    state.gtaColor = state.gtaColor == GtaColor::White ? GtaColor::Red : GtaColor::White;
    requestSave(now);
  }
  if (modeButton.wasClicked()) {
    state.gtaBlink = !state.gtaBlink;
    requestSave(now);
  }
  if (modeButton.wasLongPressed()) {
    state.mode = Mode::Effect;
    requestSave(now);
  }
}

// Knob in the Custom effect: one color for all stars, white then CUSTOM_HUES hues.
void turnCustomColor(int turn) {
  customKnobColor = (customKnobColor + turn + CUSTOM_HUES + 1) % (CUSTOM_HUES + 1);
  Rgbw color = hue((customKnobColor - 1) / float(CUSTOM_HUES));
  for (CustomStar &c : customStars) {
    c.white = customKnobColor == 0;
    c.r = color.r;
    c.g = color.g;
    c.b = color.b;
  }
}

void handleEffectControls(int turn, unsigned long now) {
  if (turn != 0) {
    if (state.effect == Effect::Custom) turnCustomColor(turn);
    else state.effectSpeed = constrain(state.effectSpeed + turn, 1, MAX_EFFECT_SPEED);
    requestSave(now);
  }
  if (modeButton.wasClicked()) {
    state.effect = Effect((uint8_t(state.effect) + 1) % uint8_t(Effect::Count));
    requestSave(now);
  }
  if (colorButton.wasClicked() || modeButton.wasLongPressed()) {
    state.mode = Mode::Gta;
    requestSave(now);
  }
}

void selectCalibrationStar(int star, unsigned long now) {
  calibrationStar = star;
  calibrationFlashUntil = now + 2 * CALIBRATION_FLASHES * CALIBRATION_FLASH_MS;
}

void startCalibration(unsigned long now) {
  powerOn = true;
  modeBeforeCalibration = state.mode;
  state.mode = Mode::Calibration;
  calibratingBlue = true;
  selectCalibrationStar(0, now);
}

void resetCalibrationStar() {
  whiteBlue[calibrationStar] = DEFAULT_WHITE_BLUE;
  whiteGreen[calibrationStar] = DEFAULT_WHITE_GREEN;
}

void finishCalibration() {
  saveCalibration();
  state.mode = modeBeforeCalibration;
}

void handleCalibrationControls(int turn, unsigned long now) {
  if (turn != 0) {
    uint8_t &value = calibratingBlue ? whiteBlue[calibrationStar] : whiteGreen[calibrationStar];
    value = constrain(value + turn * CALIBRATION_STEP, 0, 255);
  }
  if (colorButton.wasClicked()) calibratingBlue = !calibratingBlue;
  if (modeButton.wasClicked()) selectCalibrationStar((calibrationStar + 1) % NUM_STARS, now);
  if (modeButton.wasLongPressed()) resetCalibrationStar();
  if (knobButton.wasClicked()) finishCalibration();
}

// Color + Mode held together: both presses are cancelled, and after CALIBRATION_COMBO_MS calibration starts.
bool handleCalibrationCombo(unsigned long now) {
  if (!colorButton.isDown() || !modeButton.isDown()) {
    comboHandled = false;
    return false;
  }
  colorButton.consume();
  modeButton.consume();
  unsigned long held = min(colorButton.heldFor(now), modeButton.heldFor(now));
  if (!comboHandled && held >= CALIBRATION_COMBO_MS && state.mode != Mode::Calibration) {
    comboHandled = true;
    startCalibration(now);
  }
  return true;
}

void handleControls(unsigned long now) {
  int turn = knob.read();
  knobButton.update(now);
  colorButton.update(now);
  modeButton.update(now);

  if (pairing) {
    if (knobButton.wasClicked() || knobButton.wasLongPressed()) stopPairing();
    return;
  }
  if (handleCalibrationCombo(now)) return;

  if (state.mode == Mode::Calibration) {
    handleCalibrationControls(turn, now);
    return;
  }
  if (knobButton.wasLongPressed()) {
    startPairing();
    return;
  }
  if (knobButton.wasClicked()) powerOn = !powerOn;
  if (!powerOn) return;

  if (state.mode == Mode::Gta) handleGtaControls(turn, now);
  else handleEffectControls(turn, now);
}

String stateJson() {
  String json = "{";
  json += "\"power\":" + String(powerOn ? "true" : "false");
  const char *modes[] = {"gta", "effect", "calibration"};
  json += ",\"mode\":\"" + String(modes[uint8_t(state.mode)]) + "\"";
  json += ",\"color\":\"" + String(state.gtaColor == GtaColor::White ? "white" : "red") + "\"";
  json += ",\"blink\":" + String(state.gtaBlink ? "true" : "false");
  json += ",\"litStars\":" + String(state.litStars);
  json += ",\"numStars\":" + String(NUM_STARS);
  json += ",\"effect\":" + String(uint8_t(state.effect));
  json += ",\"speed\":" + String(state.effectSpeed);
  json += ",\"maxSpeed\":" + String(MAX_EFFECT_SPEED);
  json += ",\"network\":\"" + jsonEscape(savedSsid) + "\"";
  json += ",\"customSpeed\":" + String(custom.speed);
  json += ",\"customWave\":" + String(custom.wave ? "true" : "false");
  json += ",\"customStars\":\"" + customStarsText() + "\"";
  json += ",\"calibrationStar\":" + String(calibrationStar);
  json += ",\"whiteBlue\":[" + byteList(whiteBlue) + "]";
  json += ",\"whiteGreen\":[" + byteList(whiteGreen) + "]";
  json += ",\"effects\":[";
  for (uint8_t i = 0; i < uint8_t(Effect::Count); i++) {
    json += String(i ? "," : "") + "\"" + EFFECT_NAMES[i] + "\"";
  }
  return json + "]}";
}

String byteList(const uint8_t *values) {
  String text;
  for (int star = 0; star < NUM_STARS; star++) text += String(star ? "," : "") + values[star];
  return text;
}

// Custom stars as text, one star per ";": on,color,animation with color "white" or "rrggbb".
String customStarsText() {
  String text;
  char hex[7];
  for (int star = 0; star < NUM_STARS; star++) {
    const CustomStar &c = customStars[star];
    snprintf(hex, sizeof(hex), "%02x%02x%02x", c.r, c.g, c.b);
    text += String(star ? ";" : "") + (c.on ? "1," : "0,") + (c.white ? "white" : hex) + "," + uint8_t(c.animation);
  }
  return text;
}

void parseCustomStars(const String &text) {
  int start = 0;
  for (int star = 0; star < NUM_STARS && start < int(text.length()); star++) {
    int end = text.indexOf(';', start);
    if (end < 0) end = text.length();
    String item = text.substring(start, end);
    int comma1 = item.indexOf(','), comma2 = item.lastIndexOf(',');
    if (comma1 > 0 && comma2 > comma1) {
      CustomStar &c = customStars[star];
      String color = item.substring(comma1 + 1, comma2);
      c.on = item[0] == '1';
      c.white = color == "white";
      if (!c.white && color.length() == 6) {
        long value = strtol(color.c_str(), nullptr, 16);
        c.r = value >> 16;
        c.g = value >> 8;
        c.b = value;
      }
      c.animation = Animation(constrain(item.substring(comma2 + 1).toInt(), 0, int(Animation::Count) - 1));
    }
    start = end + 1;
  }
}

// Applies the posted fields; any field may be omitted.
void handleCalibrationSet(unsigned long now) {
  if (server.hasArg("calibrationStar")) {
    selectCalibrationStar(constrain(server.arg("calibrationStar").toInt(), 0, NUM_STARS - 1), now);
  }
  if (server.hasArg("blue")) whiteBlue[calibrationStar] = constrain(server.arg("blue").toInt(), 0, 255);
  if (server.hasArg("green")) whiteGreen[calibrationStar] = constrain(server.arg("green").toInt(), 0, 255);
  if (server.hasArg("reset")) resetCalibrationStar();
  if (server.hasArg("done")) finishCalibration();
}

void handleSet() {
  unsigned long now = millis();
  if (state.mode == Mode::Calibration) {
    handleCalibrationSet(now);
  } else if (server.hasArg("calibrate")) {
    startCalibration(now);
  } else {
    if (server.hasArg("power")) powerOn = server.arg("power") == "1";
    if (server.hasArg("mode")) {
      String mode = server.arg("mode");
      state.mode = mode == "effect" ? Mode::Effect : Mode::Gta;
    }
    if (server.hasArg("customStars")) parseCustomStars(server.arg("customStars"));
    if (server.hasArg("customSpeed")) custom.speed = constrain(server.arg("customSpeed").toInt(), 1, MAX_EFFECT_SPEED);
    if (server.hasArg("customWave")) custom.wave = server.arg("customWave") == "1";
    if (server.hasArg("color")) state.gtaColor = server.arg("color") == "red" ? GtaColor::Red : GtaColor::White;
    if (server.hasArg("blink")) state.gtaBlink = server.arg("blink") == "1";
    if (server.hasArg("litStars")) state.litStars = constrain(server.arg("litStars").toInt(), 0, NUM_STARS);
    if (server.hasArg("effect")) state.effect = Effect(constrain(server.arg("effect").toInt(), 0, int(Effect::Count) - 1));
    if (server.hasArg("speed")) state.effectSpeed = constrain(server.arg("speed").toInt(), 1, MAX_EFFECT_SPEED);
    requestSave(now);
  }
  server.send(200, "application/json", stateJson());
}

String jsonEscape(const String &text) {
  String out;
  for (char c : text) {
    if (c == '"' || c == '\\') out += '\\';
    if (uint8_t(c) >= 0x20) out += c;
  }
  return out;
}

void sendStatic(const char *type, const char *content, size_t length) {
  server.sendHeader("Cache-Control", "max-age=86400");
  server.send_P(200, type, content, length);
}

// Networks found by the last scan, strongest first. A new scan starts when the page asks and none is running.
void handleNetworks() {
  int found = WiFi.scanComplete();
  if (found <= 0) {  // not started, failed, or empty: scan (again) until networks show up
    if (found != WIFI_SCAN_RUNNING) {
      WiFi.scanDelete();
      WiFi.scanNetworks(true);
    }
    server.send(200, "application/json", "{\"scanning\":true,\"networks\":[]}");
    return;
  }
  String json = "{\"scanning\":false,\"networks\":[";
  int listed = 0;
  for (int i = 0; i < found; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    bool duplicate = false;
    for (int j = 0; j < i; j++) duplicate |= WiFi.SSID(j) == ssid;
    if (duplicate) continue;
    json += String(listed++ ? "," : "") + "{\"ssid\":\"" + jsonEscape(ssid) + "\",\"rssi\":" + WiFi.RSSI(i) +
            ",\"secure\":" + (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "false" : "true") + "}";
  }
  WiFi.scanDelete();
  WiFi.scanNetworks(true);
  server.send(200, "application/json", json + "]}");
}

void handleWifiSave() {
  String ssid = server.arg("ssid");
  if (ssid.isEmpty() || ssid.length() > 32 || server.arg("password").length() > 64) {
    server.send(400, "application/json", "{\"ok\":false}");
    return;
  }
  storage.begin("wifi", false);
  storage.putString("ssid", ssid);
  storage.putString("password", server.arg("password"));
  storage.end();
  server.send(200, "application/json", "{\"ok\":true,\"host\":\"" + String(HOSTNAME) + ".local\"}");
  restartAt = millis() + RESTART_DELAY_MS;
}

void handleWifiPair() {
  server.send(200, "application/json", "{\"ok\":true}");
  startPairing();
}

void handleWifiOff() {
  server.send(200, "application/json", "{\"ok\":true}");
  storage.begin("wifi", false);
  storage.clear();
  storage.end();
  restartAt = millis() + RESTART_DELAY_MS;
}

// Any unknown address during pairing leads to the setup page: this is what makes phones open it by themselves.
void handleNotFound() {
  if (pairing) {
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
  } else {
    server.send(404, "text/plain", "Not found");
  }
}

// The Wi-Fi mode must be set before the web server starts: it brings up the network stack.
void startServer() {
  if (serverStarted) return;
  server.on("/", []() {
    const char *page = pairing ? SETUP_PAGE : WEB_PAGE;
    server.send_P(200, "text/html", page, strlen(page));
  });
  server.on("/logo.svg", []() { sendStatic("image/svg+xml", LOGO_SVG, strlen(LOGO_SVG)); });
  server.on("/apple-touch-icon.png", []() {
    sendStatic("image/png", (const char *)APPLE_TOUCH_ICON_PNG, sizeof(APPLE_TOUCH_ICON_PNG));
  });
  server.on("/api/state", []() { server.send(200, "application/json", stateJson()); });
  server.on("/api/set", HTTP_POST, handleSet);
  server.on("/api/networks", handleNetworks);
  server.on("/api/wifi", HTTP_POST, handleWifiSave);
  server.on("/api/wifi/pair", HTTP_POST, handleWifiPair);
  server.on("/api/wifi/off", HTTP_POST, handleWifiOff);
  server.onNotFound(handleNotFound);
  server.begin();
  serverStarted = true;
}

// The station side stays idle during pairing: scanning fails while it is busy trying to join a network.
void startPairing() {
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(SETUP_NETWORK);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  dnsServer.start(53, "*", WiFi.softAPIP());
  startServer();
  pairing = true;
  pairingStartedAt = millis();
  Serial.printf("Pairing: join \"%s\", then open http://%s\n", SETUP_NETWORK, WiFi.softAPIP().toString().c_str());
}

void stopPairing() {
  pairing = false;
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  if (savedSsid.isEmpty()) {
    WiFi.mode(WIFI_OFF);
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(savedSsid.c_str(), savedPassword.c_str());
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    network = NetworkState::Connecting;
  }
}

void startNetwork() {
  storage.begin("wifi", true);
  savedSsid = storage.getString("ssid", "");
  savedPassword = storage.getString("password", "");
  storage.end();

  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  if (savedSsid.isEmpty()) {
    WiFi.mode(WIFI_OFF);
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(savedSsid.c_str(), savedPassword.c_str());
  // Many ESP32-C3 Super Mini boards cannot connect at full transmit power (poor antenna matching).
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  network = NetworkState::Connecting;
  startServer();
}

void updateNetwork() {
  unsigned long now = millis();
  if (pairing && now - pairingStartedAt > PAIRING_TIMEOUT_MS) stopPairing();

  if (network == NetworkState::Connecting && WiFi.status() == WL_CONNECTED) {
    network = NetworkState::Online;
    if (!mdnsStarted) {
      mdnsStarted = MDNS.begin(HOSTNAME);
      MDNS.addService("http", "tcp", 80);
    }
    Serial.printf("Connected to %s: http://%s.local (%s)\n", savedSsid.c_str(), HOSTNAME, WiFi.localIP().toString().c_str());
  }

  if (pairing) dnsServer.processNextRequest();
  if (serverStarted) server.handleClient();
  if (restartAt != 0 && now >= restartAt) ESP.restart();
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);  // never block when no serial monitor is open
#endif

  knob.begin();
  knobButton.begin();
  colorButton.begin();
  modeButton.begin();

  loadSettings();
  for (int i = 0; i < NUM_LEDS; i++) {
    confettiFrom[i] = random(1000) / 1000.0f;
    confettiTo[i] = random(1000) / 1000.0f;
    confettiProgress[i] = random(1000) / 1000.0f;
  }

  if (!strip.begin(PIN_LEDS, NUM_LEDS)) Serial.println("LED driver failed to start");
  strip.show();

  startNetwork();
}

void loop() {
  unsigned long now = millis();
  handleControls(now);
  updateNetwork();

  if (saveRequested && now - lastChangeAt >= SAVE_DELAY_MS) {
    saveState();
    saveRequested = false;
  }

  static unsigned long lastFrameAt = 0;
  if (now - lastFrameAt < FRAME_MS) return;
  float seconds = (now - lastFrameAt) / 1000.0f;
  lastFrameAt = now;

  uint32_t drawMa = 0;
  if (pairing) {
    renderPairing(now);
  } else if (!powerOn) {
    memset(frame, 0, sizeof(frame));
  } else if (state.mode == Mode::Gta) {
    drawMa = renderGta(now);
  } else if (state.mode == Mode::Effect && state.effect == Effect::Custom) {
    drawMa = renderCustom(now);
  } else if (state.mode == Mode::Effect) {
    advanceEffects(seconds);
    renderEffect();
  } else {
    drawMa = renderCalibration(now);
  }
  showFrame(drawMa);
}
