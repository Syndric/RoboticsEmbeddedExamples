/**
 * @file blink/main.cpp
 * @author Aldem Pido
 * @date 5/8/26
 * @brief Basic implementation of threaded subsystem
 */
#include <Arduino.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

#include <BlinkSubsystem.h>

BlinkSubsystem blink(Subsystem::BaseSetup{"blink", 4096, 1, 1, 500});

void setup() {
  Serial.begin(115200);
  blink.startTask();
}

void loop() { delay(1000); }
