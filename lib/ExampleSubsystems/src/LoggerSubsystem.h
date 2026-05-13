/**
 * @file LoggerSubsystem.h
 * @author Aldem Pido
 * @date 5/12/26
 * @brief Async logger subsystem.
 *
 * Producers (any task / ISR-safe variant not provided) call enqueue() which
 * pushes a fixed-size message onto a thread safe queue.
 */
#pragma once

#include <Arduino.h>
#include <ThreadedSubsystem.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <queue>
#include <vector>

#ifndef LOGGER_USE_ESP_LOG
#define LOGGER_USE_ESP_LOG 0
#endif

#if LOGGER_USE_ESP_LOG
#include <esp_log.h>
#endif

class LoggerSubsystem : public Subsystem::ThreadedSubsystem {
 public:
  static constexpr size_t kIdLen = 16;
  static constexpr size_t kMsgLen = 128;

  struct LogMsg {
    Subsystem::LoggerLevel level;
    uint32_t seq;
    uint32_t ms;
    char id[kIdLen];
    char msg[kMsgLen];
  };

  LoggerSubsystem(const Subsystem::BaseSetup& setup, size_t queueLen = 32)
      : Subsystem::ThreadedSubsystem(setup), _queueLen(queueLen) {}

  /// Producer-side: thread-safe enqueue. Non-blocking (0 tick timeout).
  bool enqueue(Subsystem::LoggerLevel level, const char* id, const char* msg) {
    if (!_xQueue) return false;
    LogMsg m{};
    m.level = level;
    m.seq = _seq.fetch_add(1, std::memory_order_relaxed);
    m.ms = millis();
    std::strncpy(m.id, id ? id : "", kIdLen - 1);
    std::strncpy(m.msg, msg ? msg : "", kMsgLen - 1);
    return xQueueSend(_xQueue, &m, 0) == pdTRUE;
  }

  /// Returns a callback compatible with ThreadedSubsystem::setLogger().
  std::function<void(Subsystem::LoggerLevel, const std::string&,
                     const std::string&)>
  makeCallback() {
    return [this](Subsystem::LoggerLevel l, const std::string& s,
                  const std::string& m) {
      this->enqueue(l, s.c_str(), m.c_str());
    };
  }

 protected:
  bool initRaw() override {
    _xQueue = xQueueCreate(_queueLen, sizeof(LogMsg));
    if (!_xQueue) return false;
    // Native USB CDC (HWCDC) tuning. Default TX ring is small (~256 B); under
    // verbose load it overruns and drops bytes mid-string. Enlarge it and use
    // a short non-zero timeout so writes wait briefly for drain instead of
    // silently truncating. Only applies to MODE=1 (TinyUSB / HWCDC) — the
    // USB-Serial-JTAG path (MODE=0) uses a different class without these.
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE == 1
    Serial.setTxBufferSize(2048);
    Serial.setTxTimeoutMs(20);
#endif
#if LOGGER_USE_ESP_LOG
    // Route esp_log to active Serial (USB CDC when ARDUINO_USB_CDC_ON_BOOT=1).
    Serial.setDebugOutput(true);
    // Mirror compile-time level into runtime so esp_log_write isn't gated by
    // the IDF default (typically ESP_LOG_ERROR).
#ifdef CORE_DEBUG_LEVEL
    esp_log_level_set("*", static_cast<esp_log_level_t>(CORE_DEBUG_LEVEL));
#endif
#endif
    return true;
  }

  void updateRaw() override {
    LogMsg in;
    while (xQueueReceive(_xQueue, &in, 0) == pdTRUE) {
      _pq.push(in);
    }
    while (!_pq.empty()) {
      const LogMsg& top = _pq.top();
#if LOGGER_USE_ESP_LOG
      switch (top.level) {
        case Subsystem::LoggerLevel::Communication:
          Serial.write(reinterpret_cast<const uint8_t*>(top.msg),
                       strnlen(top.msg, kMsgLen));
          break;
        case Subsystem::LoggerLevel::Error:   ESP_LOGE(top.id, "%s", top.msg); break;
        case Subsystem::LoggerLevel::Warning: ESP_LOGW(top.id, "%s", top.msg); break;
        case Subsystem::LoggerLevel::Info:    ESP_LOGI(top.id, "%s", top.msg); break;
        case Subsystem::LoggerLevel::Debug:   ESP_LOGD(top.id, "%s", top.msg); break;
        case Subsystem::LoggerLevel::Verbose: ESP_LOGV(top.id, "%s", top.msg); break;
      }
      _pq.pop();
#else
      char buf[kMsgLen + kIdLen + 32];
      int n;
      if (top.level == Subsystem::LoggerLevel::Communication) {
        n = std::snprintf(buf, sizeof(buf), "%s", top.msg);
      } else {
        n = std::snprintf(buf, sizeof(buf), "%c (%lu) %s: %s\n",
                          levelChar(top.level),
                          static_cast<unsigned long>(top.ms), top.id, top.msg);
      }
      _pq.pop();
      if (n <= 0) continue;
      if (n > static_cast<int>(sizeof(buf))) n = sizeof(buf);
      // HWCDC bool stays true after monitor close; only TX-ring space tells
      // us the host stopped draining. If no space, drop instead of blocking
      // — keeps logger task non-blocking when host is gone.
      if (Serial.availableForWrite() < n) continue;
      Serial.write(reinterpret_cast<const uint8_t*>(buf), n);
#endif
    }
  }

 private:
#if LOGGER_USE_ESP_LOG
  static char levelChar(Subsystem::LoggerLevel l) {
    switch (l) {
      case Subsystem::LoggerLevel::Error:   return 'E';
      case Subsystem::LoggerLevel::Warning: return 'W';
      case Subsystem::LoggerLevel::Info:    return 'I';
      case Subsystem::LoggerLevel::Debug:   return 'D';
      case Subsystem::LoggerLevel::Verbose: return 'V';
      default:                              return '?';
    }
  }
#endif

  struct LogCmp {
    bool operator()(const LogMsg& a, const LogMsg& b) const {
      if (a.level != b.level) {
        return static_cast<uint8_t>(a.level) > static_cast<uint8_t>(b.level);
      }
      return a.seq > b.seq;
    }
  };

  size_t _queueLen;
  QueueHandle_t _xQueue = nullptr;
  std::priority_queue<LogMsg, std::vector<LogMsg>, LogCmp> _pq;
  std::atomic<uint32_t> _seq{0};
};
