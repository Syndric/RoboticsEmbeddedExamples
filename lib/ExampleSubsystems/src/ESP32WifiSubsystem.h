/**
 * @file ESP32WiFiSubsystem.h
 * @author Aldem Pido
 * @date 5/12/26
 * @brief ESP32 WiFi connection management subsystem
 */
#pragma once

#include <Arduino.h>
#include <ThreadedSubsystem.h>
#include <elapsedMillis.h>
#include <WiFi.h>

#ifndef ENABLE_ARDUINO_OTA
#define ENABLE_ARDUINO_OTA 0
#endif

#if ENABLE_ARDUINO_OTA
#include <ArduinoOTA.h>
#endif

enum class WiFiState : uint8_t {
    DISCONNECTED = 0,
    CONNECTING = 1,
    CONNECTED = 2,
    RECONNECTING = 3,
    FAILED = 4
};

class ESP32WiFiSubsystemSetup : public Subsystem::BaseSetup {
    public:
    const char* ssid;
    const char* password;
    uint32_t connection_timeout_ms = 10000;
    uint32_t reconnect_interval_ms = 5000;
    uint8_t max_retries = 5;
    // Static IP config. 0.0.0.0 sentinel = DHCP. Set static_ip non-zero to force static.
    IPAddress static_ip;
    IPAddress gateway;
    IPAddress subnet;
    IPAddress dns1;
    IPAddress dns2;

    ESP32WiFiSubsystemSetup(const std::string& id, uint32_t usStackDepth,
                            uint8_t uxPriority, uint8_t xCoreID,
                            uint32_t delayMs, const char* ssid,
                            const char* password,
                            uint32_t connection_timeout_ms = 10000,
                            uint32_t reconnect_interval_ms = 5000,
                            uint8_t max_retries = 5,
                            IPAddress static_ip = IPAddress(),
                            IPAddress gateway = IPAddress(),
                            IPAddress subnet = IPAddress(),
                            IPAddress dns1 = IPAddress(),
                            IPAddress dns2 = IPAddress())
        : Subsystem::BaseSetup(id, usStackDepth, uxPriority, xCoreID, delayMs),
          ssid(ssid),
          password(password),
          connection_timeout_ms(connection_timeout_ms),
          reconnect_interval_ms(reconnect_interval_ms),
          max_retries(max_retries),
          static_ip(static_ip),
          gateway(gateway),
          subnet(subnet),
          dns1(dns1),
          dns2(dns2) {}
};

class ESP32WiFiSubsystem : public Subsystem::ThreadedSubsystem {
    public:
    ESP32WiFiSubsystem(const ESP32WiFiSubsystemSetup& setup)
        : Subsystem::ThreadedSubsystem(setup), _setup(setup) {}

    WiFiState getState() const { return _state; }
    bool isConnected() const { return _state == WiFiState::CONNECTED; }

    protected:
    const ESP32WiFiSubsystemSetup _setup;

    bool initRaw() override {
        if (_setup.ssid == nullptr) {
            log(Subsystem::LoggerLevel::Error, _setup.id, "ssid is null");
            return false;
        }
        WiFi.mode(WIFI_STA);
        if (_setup.static_ip != IPAddress()) {
            if (!WiFi.config(_setup.static_ip, _setup.gateway, _setup.subnet,
                             _setup.dns1, _setup.dns2)) {
                log(Subsystem::LoggerLevel::Warning, _setup.id,
                    "WiFi.config failed");
            } else {
                log(Subsystem::LoggerLevel::Info, _setup.id,
                    std::string("static ip=") +
                        _setup.static_ip.toString().c_str());
            }
        }
        log(Subsystem::LoggerLevel::Info, _setup.id,
            std::string("init: ssid=") + _setup.ssid);
        attemptConnection();
        return true;
    }

    void updateRaw() override {
        switch (_state) {
            case WiFiState::CONNECTING:
                if (WiFi.status() == WL_CONNECTED) {
                    _retry_count = 0;
                    _state = WiFiState::CONNECTED;
                    log(Subsystem::LoggerLevel::Info, _setup.id,
                        std::string("connected: ip=") +
                            WiFi.localIP().toString().c_str());
#if ENABLE_ARDUINO_OTA
                    ArduinoOTA.begin();
                    log(Subsystem::LoggerLevel::Info, _setup.id, "OTA ready");
#endif
                } else if (_check_timer >= _setup.connection_timeout_ms) {
                    log(Subsystem::LoggerLevel::Warning, _setup.id,
                        "connect timeout");
                    _state = WiFiState::RECONNECTING;
                    _check_timer = 0;
                }
                break;

            case WiFiState::CONNECTED:
                if (WiFi.status() != WL_CONNECTED) {
                    log(Subsystem::LoggerLevel::Warning, _setup.id,
                        "link lost");
                    _state = WiFiState::RECONNECTING;
                    _check_timer = 0;
                }
#if ENABLE_ARDUINO_OTA
                else {
                    ArduinoOTA.handle();
                }
#endif
                break;

            case WiFiState::RECONNECTING:
                if (_check_timer >= _setup.reconnect_interval_ms) {
                    if (_retry_count >= _setup.max_retries) {
                        log(Subsystem::LoggerLevel::Error, _setup.id,
                            "max retries reached, giving up");
                        _state = WiFiState::FAILED;
                    } else {
                        ++_retry_count;
                        log(Subsystem::LoggerLevel::Info, _setup.id,
                            "retry " + std::to_string(_retry_count) + "/" +
                                std::to_string(_setup.max_retries));
                        attemptConnection();
                    }
                }
                break;

            case WiFiState::FAILED:
            case WiFiState::DISCONNECTED:
            default:
                break;
        }
    }

    private:
    WiFiState _state = WiFiState::DISCONNECTED;
    uint8_t _retry_count = 0;
    elapsedMillis _check_timer;

    void attemptConnection() {
        WiFi.disconnect(false);
        WiFi.begin(_setup.ssid, _setup.password);
        _state = WiFiState::CONNECTING;
        _check_timer = 0;
        log(Subsystem::LoggerLevel::Debug, _setup.id, "WiFi.begin called");
    }
};
