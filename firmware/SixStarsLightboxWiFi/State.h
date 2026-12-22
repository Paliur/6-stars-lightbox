// Six Stars Lightbox
// Copyright 2026 Paliur (https://paliur.com)
// Licensed under the PolyForm Noncommercial License 1.0.0: https://polyformproject.org/licenses/noncommercial/1.0.0

#pragma once
#include <Arduino.h>

enum class Mode : uint8_t { Gta, Effect, Calibration };

enum class Effect : uint8_t { RainbowChase, ColorWheel, Confetti, Police, SplitBeacon, Custom, Count };

enum class GtaColor : uint8_t { White, Red };

enum class NetworkState : uint8_t { Off, Connecting, Online };

// Everything restored at power-up. Bump VERSION when the layout changes.
struct SavedState {
  static constexpr uint8_t VERSION = 1;

  uint8_t version = VERSION;
  Mode mode = Mode::Gta;
  GtaColor gtaColor = GtaColor::White;
  bool gtaBlink = false;
  uint8_t litStars = 6;
  Effect effect = Effect::RainbowChase;
  uint8_t effectSpeed = 5;
};

struct Rgbw {
  uint8_t r, g, b, w;
};

enum class Animation : uint8_t { Steady, Blink, Breathe, Count };

// One star in custom mode. A white star uses its calibrated white instead of r, g, b.
struct CustomStar {
  bool on = true;
  bool white = true;
  uint8_t r = 255, g = 255, b = 255;
  Animation animation = Animation::Steady;
};

struct CustomSettings {
  static constexpr uint8_t VERSION = 1;

  uint8_t version = VERSION;
  uint8_t speed = 5;   // 1 to MAX_EFFECT_SPEED
  bool wave = false;   // animations start one after the other instead of together
};
