// Six Stars Lightbox
// Copyright 2026 Paliur (https://paliur.com)
// Licensed under the PolyForm Noncommercial License 1.0.0: https://polyformproject.org/licenses/noncommercial/1.0.0

#pragma once
#include <Arduino.h>

// Active-low push button with debounce, click and long-press events.
class Button {
public:
  Button(uint8_t pin, unsigned long longPressMs = 0) : pin_(pin), longPressMs_(longPressMs) {}

  void begin() { pinMode(pin_, INPUT_PULLUP); }

  void update(unsigned long now) {
    clicked_ = false;
    longPressed_ = false;

    bool raw = digitalRead(pin_) == LOW;
    if (raw != lastRaw_) {
      lastRaw_ = raw;
      changedAt_ = now;
    }
    if (now - changedAt_ >= DEBOUNCE_MS && raw != down_) {
      down_ = raw;
      if (down_) {
        pressedAt_ = now;
        consumed_ = false;
      } else if (!consumed_) {
        clicked_ = true;
      }
    }
    if (down_ && !consumed_ && longPressMs_ > 0 && now - pressedAt_ >= longPressMs_) {
      longPressed_ = true;
      consumed_ = true;
    }
  }

  bool isDown() const { return down_; }
  bool wasClicked() const { return clicked_; }
  bool wasLongPressed() const { return longPressed_; }
  unsigned long heldFor(unsigned long now) const { return down_ ? now - pressedAt_ : 0; }

  // Cancels the click and long-press events of the current press (used for button combos).
  void consume() { consumed_ = true; }

private:
  static constexpr unsigned long DEBOUNCE_MS = 30;

  uint8_t pin_;
  unsigned long longPressMs_;
  bool lastRaw_ = false;
  bool down_ = false;
  bool consumed_ = false;
  bool clicked_ = false;
  bool longPressed_ = false;
  unsigned long changedAt_ = 0;
  unsigned long pressedAt_ = 0;
};

// Quadrature rotary encoder read by polling. read() returns -1, 0 or +1 detent.
class RotaryEncoder {
public:
  RotaryEncoder(uint8_t pinA, uint8_t pinB, int8_t direction, uint8_t stepsPerDetent)
    : pinA_(pinA), pinB_(pinB), direction_(direction), stepsPerDetent_(stepsPerDetent) {}

  void begin() {
    pinMode(pinA_, INPUT_PULLUP);
    pinMode(pinB_, INPUT_PULLUP);
    state_ = readPins();
  }

  int read() {
    static const int8_t TRANSITIONS[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
    state_ = ((state_ << 2) | readPins()) & 0x0F;
    steps_ += TRANSITIONS[state_];
    if (steps_ >= stepsPerDetent_) {
      steps_ = 0;
      return direction_;
    }
    if (steps_ <= -stepsPerDetent_) {
      steps_ = 0;
      return -direction_;
    }
    return 0;
  }

private:
  uint8_t readPins() const { return (digitalRead(pinA_) << 1) | digitalRead(pinB_); }

  uint8_t pinA_, pinB_;
  int8_t direction_;
  int8_t stepsPerDetent_;
  uint8_t state_ = 0;
  int8_t steps_ = 0;
};
