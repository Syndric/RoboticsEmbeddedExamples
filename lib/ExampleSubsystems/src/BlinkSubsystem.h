/**
 * @file BlinkSubsystem.h
 * @author Aldem Pido
 * @date 5/8/26
 * @brief Ultra simple subsystem that blinks LED
 */
#pragma once
#include "ThreadedSubsystem.h"

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#pragma message("No LED_BUILTIN defined, defaulting to Pin 2")
#endif

class BlinkSubsystem : public Subsystem::ThreadedSubsystem {
 public:
  using Subsystem::ThreadedSubsystem::ThreadedSubsystem;

 protected:
  bool initRaw() override {
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);
    log(Subsystem::LoggerLevel::Info, _setup.id,
        "init: LED on pin " + std::to_string(LED_BUILTIN));
    return true;
  }

  void updateRaw() override {
    _state = !_state;
    digitalWrite(LED_BUILTIN, _state ? HIGH : LOW);
  }

 private:
  bool _state = false;
};