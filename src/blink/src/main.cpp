/**
 * @file blink/main.cpp
 * @author Aldem Pido
 * @date 5/8/26
 * @brief Basic implementation of threaded subsystem
 */
#include <Arduino.h>

#include <BlinkSubsystem.h>
#include <LoggerSubsystem.h>

LoggerSubsystem logger(Subsystem::BaseSetup{"log", 4096, 1, 0, 1});
BlinkSubsystem blink(Subsystem::BaseSetup{"blink", 4096, 1, 1, 500});

void setup() {
  Serial.begin(115200);
  delay(1000);
  logger.startTask();
  blink.setLogger(logger.makeCallback());
  blink.startTask();
}

void loop() { delay(1000); }
