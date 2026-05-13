/**
 * @file wifi/main.cpp
 * @author Aldem Pido
 * @date 5/8/26
 * @brief Basic implementation of wifi subsystem
 *
 * WIFI_SSID/WIFI_PASS/STATIC_IP/GATEWAY/SUBNET come from
 * platformio/network.ini via build_flags in src/wifi/platformio.ini.
 */
#include <Arduino.h>
#include <WiFi.h>

#include <BlinkSubsystem.h>
#include <ESP32WiFiSubsystem.h>
#include <LoggerSubsystem.h>

#if !defined(WIFI_SSID) || !defined(WIFI_PASS)
#error "WIFI_SSID/WIFI_PASS not defined. Copy platformio/network.ini.example to network.ini."
#endif

#if defined(STATIC_IP) && defined(GATEWAY) && defined(SUBNET)
#define WIFI_STATIC_IP IPAddress(STATIC_IP)
#define WIFI_GATEWAY   IPAddress(GATEWAY)
#define WIFI_SUBNET    IPAddress(SUBNET)
#else
#define WIFI_STATIC_IP IPAddress()
#define WIFI_GATEWAY   IPAddress()
#define WIFI_SUBNET    IPAddress()
#endif

LoggerSubsystem logger(Subsystem::BaseSetup{"log", 4096, 1, 0, 50});
BlinkSubsystem blink(Subsystem::BaseSetup{"blink", 4096, 1, 1, 500});
ESP32WiFiSubsystem wifi(ESP32WiFiSubsystemSetup(
    "wifi", 4096, 1, 1, 100, WIFI_SSID, WIFI_PASS,
    10000, 5000, 5,
    WIFI_STATIC_IP, WIFI_GATEWAY, WIFI_SUBNET));

void setup() {
  Serial.begin(115200);
  logger.startTask();
  blink.setLogger(logger.makeCallback());
  wifi.setLogger(logger.makeCallback());

  blink.startTask();
  wifi.startTask();
}

void loop() { delay(1000); }
