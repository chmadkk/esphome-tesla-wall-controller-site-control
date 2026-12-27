#pragma once

#include <atomic>
#include <cstdint>
#include <cstring>
#include <driver/uart.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_timer.h>
#include <esp_http_client.h>
#include <ArduinoJson.h>
#include <cmath>
#include <algorithm>
#include <new>
#include <string>
#include "site_controller_protocol.h"
#include "site_controller_policy.h"

// FC100 diagnostics and time-limited current control.
class SiteControllerControl {
 public:
  std::atomic<int> state{0};       // 0 starting, 1 waiting for PASS, 2 PASS, 3 read reply, 4 reconnecting, -1 UART error
  std::atomic<uint32_t> probes{0};
  std::atomic<uint32_t> passes{0};
  std::atomic<uint32_t> replies{0};
  std::atomic<uint32_t> timeouts{0};
  std::atomic<int> last_timeout_operation{0};  // 1 read, 2 limit, 3 stop, 4 start
  std::atomic<uint32_t> crc_errors{0};
  std::atomic<uint32_t> last_reply_ms{0};
  std::atomic<int> last_response_type{0};  // 0 none, 1 typed read, 2 TEDAPI error
  std::atomic<bool> enabled{false};
  std::atomic<int> max_current_a{16};
  std::atomic<int> main_limit_a{25};
  std::atomic<int> reserve_percent{10};
  std::atomic<float> shelly_a{NAN}, shelly_b{NAN}, shelly_c{NAN};
  std::atomic<uint32_t> shelly_ms{0};
  std::atomic<int> requested_a{0}, confirmed_a{0};
  std::atomic<uint32_t> writes{0}, confirmed_writes{0};
  std::atomic<int> last_error{0};
  std::atomic<bool> charge_stopped{false};
  std::atomic<bool> manual_stop{false}, start_requested{false};
  std::atomic<uint32_t> stop_replies{0}, start_replies{0};
  std::atomic<int> shelly_http_status{0}, shelly_errors{0};
  std::atomic<bool> reevaluate{false};

  void configure(const std::string &shelly_host, int main_amps) {
    if (started_.load()) return;
    shelly_url_ = "http://" + shelly_host + "/rpc/EM.GetStatus?id=0";
    main_limit_a.store(main_amps);
  }

  void start() {
    if (started_.exchange(true)) return;
    if (xTaskCreate(task_entry, "site_control", 6144, this, 12, nullptr) != pdPASS)
      state.store(-1);
    xTaskCreate(shelly_entry, "shelly_direct", 8192, this, 2, nullptr);
  }

 private:
  std::atomic<bool> started_{false};
  std::string shelly_url_;
  static uint32_t now_ms() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

  static void task_entry(void *arg) {
    static_cast<SiteControllerControl *>(arg)->run();
    vTaskDelete(nullptr);
  }

  void send_read() {
    const auto frame = twc_site_protocol::read_limit();
    uart_write_bytes(UART_NUM_1, frame.data(), frame.size());
  }

  void send_limit(int amps) {
    const auto frame = twc_site_protocol::set_limit(static_cast<uint8_t>(amps));
    uart_write_bytes(UART_NUM_1, frame.data(), frame.size());
    requested_a.store(amps);
    writes.fetch_add(1);
  }

  void send_charge_command(uint8_t command) {
    const auto frame = twc_site_protocol::charge_command(command);
    uart_write_bytes(UART_NUM_1, frame.data(), frame.size());
  }

  struct Body { char data[2048]; size_t size = 0; bool overflow = false; };
  static esp_err_t receive_http(esp_http_client_event_t *event) {
    if (event->event_id != HTTP_EVENT_ON_DATA || event->data_len <= 0) return ESP_OK;
    auto &body = *static_cast<Body *>(event->user_data);
    const size_t count = static_cast<size_t>(event->data_len);
    if (count > sizeof(body.data) - body.size) body.overflow = true;
    else if (!body.overflow) {
      std::memcpy(body.data + body.size, event->data, count);
      body.size += count;
    }
    return ESP_OK;
  }

  static bool current(JsonObjectConst root, const char *name, float &value) {
    JsonVariantConst field = root[name];
    if (!(field.is<float>() || field.is<double>() || field.is<int>() ||
          field.is<unsigned int>())) return false;
    value = field.as<float>();
    return std::isfinite(value) && value >= 0.0f;
  }

  static void shelly_entry(void *arg) {
    auto &self = *static_cast<SiteControllerControl *>(arg);
    for (;;) {
      bool valid = false;
      Body *body = new (std::nothrow) Body;
      if (body != nullptr) {
        esp_http_client_config_t config = {};
        config.url = self.shelly_url_.c_str();
        config.method = HTTP_METHOD_GET;
        config.timeout_ms = 800;
        config.disable_auto_redirect = true;
        config.event_handler = receive_http;
        config.user_data = body;
        auto *client = esp_http_client_init(&config);
        if (client != nullptr) {
          const esp_err_t err = esp_http_client_perform(client);
          self.shelly_http_status.store(esp_http_client_get_status_code(client));
          if (err == ESP_OK && self.shelly_http_status.load() == 200 && !body->overflow) {
            JsonDocument doc;
            if (!deserializeJson(doc, body->data, body->size) && doc["id"].is<int>() &&
                doc["id"].as<int>() == 0) {
              JsonObjectConst root = doc.as<JsonObjectConst>();
              float a, b, c;
              if (current(root, "a_current", a) && current(root, "b_current", b) &&
                  current(root, "c_current", c)) {
                self.shelly_a.store(a); self.shelly_b.store(b); self.shelly_c.store(c);
                self.shelly_ms.store(now_ms());
                self.reevaluate.store(true);
                valid = true;
              }
            }
          }
          esp_http_client_cleanup(client);
        }
        delete body;
      }
      if (!valid) self.shelly_errors.fetch_add(1);
      vTaskDelay(pdMS_TO_TICKS(500));
    }
  }

  void run() {
    const uart_config_t config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .rx_flow_ctrl_thresh = 0,
        .source_clk = UART_SCLK_DEFAULT,
    };
    if (uart_param_config(UART_NUM_1, &config) != ESP_OK ||
        uart_set_pin(UART_NUM_1, 22, 21, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK ||
        uart_driver_install(UART_NUM_1, 2048, 0, 0, nullptr, 0) != ESP_OK) {
      state.store(-1);
      return;
    }
    uart_set_rx_full_threshold(UART_NUM_1, 1);
    // The Wall Connector stays in routed mode across an ESP OTA reboot. Try
    // a read before waiting for a new TESLA/PASS exchange.
    state.store(4);
    const uint8_t probe[] = {'T', 'E', 'S', 'L', 'A', 0};
    const uint8_t pass[] = {'P', 'A', 'S', 'S', 0};
    uint8_t frame[256] = {};
    size_t used = 0;
    size_t probe_used = 0;
    size_t pass_used = 0;
    bool waiting_reply = false;
    bool read_after_write = false;
    enum class Pending { NONE, READ, LIMIT, STOP, START };
    Pending pending = Pending::NONE;
    bool stopped_by_us = false;
    bool stop_acknowledged = false;
    bool resume_limit_confirmed = false;
    uint32_t last_limit_ms = 0;
    uint32_t resume_hold_until_ms = 0;
    uint32_t read_sent_ms = 0;
    uint32_t next_read_ms = now_ms() + 1000;
    uint32_t probe_seen_ms = 0;
    uint32_t last_byte_ms = 0;
    twc_site_policy::FloorOverloadDebounce overload_debounce;
    for (;;) {
      uint8_t byte = 0;
      const int got = uart_read_bytes(UART_NUM_1, &byte, 1, pdMS_TO_TICKS(1));
      const uint32_t now = now_ms();
      if (got == 1) {
        // Discard a partial frame after a bus-idle gap.
        if (used && static_cast<uint32_t>(now - last_byte_ms) > 2) used = 0;
        last_byte_ms = now;
        // Check the start-up token on every byte, including after a reconnect.
        if (byte == probe[probe_used]) {
          if (++probe_used == sizeof(probe)) {
            uart_write_bytes(UART_NUM_1, probe, sizeof(probe));
            probes.fetch_add(1);
            probe_used = 0;
            pass_used = 0;
            used = 0;
            waiting_reply = false;
            pending = Pending::NONE;
            stopped_by_us = false;
            stop_acknowledged = false;
            resume_limit_confirmed = false;
            resume_hold_until_ms = 0;
            charge_stopped.store(false);
            probe_seen_ms = now;
            next_read_ms = now + 1500;
            state.store(1);
            continue;
          }
        } else {
          probe_used = byte == probe[0] ? 1 : 0;
        }
        if (state.load() == 1) {
          if (byte == pass[pass_used]) {
            if (++pass_used == sizeof(pass)) {
              passes.fetch_add(1);
              state.store(2);
              next_read_ms = now + 100;
              pass_used = 0;
              used = 0;
            }
          } else {
            pass_used = byte == pass[0] ? 1 : 0;
          }
          continue;
        }
        if (used < sizeof(frame)) frame[used++] = byte;
        else used = 0;
        if (used && frame[0] != 0x10) used = 0;  // Ignore meter traffic at address 1.
        // FC100 reply is address, function, length, protobuf, CRC16.
        if (used >= 3 && frame[0] == 0x10 && frame[1] == 0x64 &&
            used == static_cast<size_t>(frame[2]) + 5) {
          const uint16_t crc = twc_site_protocol::crc16(frame, used - 2);
          if (frame[used - 2] == (crc & 0xff) && frame[used - 1] == (crc >> 8)) {
            // Family 6 / tag 28 is the typed reply to the read request.
            if (used >= 8 && frame[3] == 0x32 && frame[5] == 0xe2 && frame[6] == 0x01) {
              replies.fetch_add(1);
              last_reply_ms.store(now);
              last_response_type.store(1);
              // The tag-28 response contains provOpParams as field 1.
              // Only record a verified integer limit, never an echo as proof.
              if (used >= 13 && frame[8] == 0x0a && frame[10] == 0x08) {
                const int confirmed = frame[11];
                confirmed_a.store(confirmed);
                if (read_after_write && confirmed == requested_a.load()) {
                  confirmed_writes.fetch_add(1);
                  if ((stopped_by_us || start_requested.load()) && confirmed == 6)
                    resume_limit_confirmed = true;
                }
              }
              read_after_write = false;
              state.store(3);
              waiting_reply = false;
              pending = Pending::NONE;
              next_read_ms = resume_limit_confirmed ? now + 100 : now + 5000;
            } else if (used >= 8 && frame[3] == 0x32 && frame[5] == 0xca && frame[6] == 0x01) {
              // 6/25 is only an echo. Follow it with 6/27 readback.
              waiting_reply = false;
              pending = Pending::NONE;
              read_after_write = true;
              next_read_ms = now + 100;
            } else if (used >= 9 && frame[3] == 0x32 &&
                       frame[5] == 0xc2 && frame[6] == 0x02) {
              // 6/40 acknowledges a charge command; it has no state field.
              if (pending == Pending::STOP) {
                stopped_by_us = true;
                stop_acknowledged = true;
                charge_stopped.store(true);
                stop_replies.fetch_add(1);
              } else if (pending == Pending::START) {
                stopped_by_us = false;
                stop_acknowledged = false;
                charge_stopped.store(false);
                start_requested.store(false);
                resume_limit_confirmed = false;
                resume_hold_until_ms = now + 30000;
                start_replies.fetch_add(1);
              }
              waiting_reply = false;
              const bool was_start = pending == Pending::START;
              pending = Pending::NONE;
              next_read_ms = was_start ? now + 5000 : now + 100;
            } else if (frame[3] == 0x22) {
              // TEDAPI family 4 / tag 1 error response.
              last_response_type.store(2);
              last_error.fetch_add(1);
              waiting_reply = false;
              pending = Pending::NONE;
              read_after_write = false;
              next_read_ms = now + 5000;
            }
          } else {
            crc_errors.fetch_add(1);
          }
          used = 0;
        }
      }
      if (waiting_reply && static_cast<int32_t>(now - read_sent_ms) >= 1200) {
        last_timeout_operation.store(static_cast<int>(pending));
        waiting_reply = false;
        pending = Pending::NONE;
        read_after_write = false;
        timeouts.fetch_add(1);
        next_read_ms = now + 1000;
        used = 0;
      }
      // If PASS was missed, a routed-mode read may still succeed.
      if (state.load() == 1 && probe_seen_ms &&
          static_cast<uint32_t>(now - probe_seen_ms) >= 1500) state.store(4);
      if (state.load() >= 2 && !waiting_reply &&
          reevaluate.exchange(false) &&
          static_cast<uint32_t>(now - last_limit_ms) >= 1000) {
        const uint32_t sample_ms = shelly_ms.load();
        const bool fresh = twc_site_policy::sample_fresh(now, sample_ms);
        const float worst = std::max(shelly_a.load(), std::max(shelly_b.load(), shelly_c.load()));
        const float budget = twc_site_policy::budget(main_limit_a.load(), reserve_percent.load());
        const bool stop_due = overload_debounce.update(
            now, fresh && enabled.load() && !stopped_by_us &&
            requested_a.load() == 6 &&
            confirmed_a.load() == 6, worst, budget);
        const int requested = requested_a.load();
        const int max_a = std::clamp(max_current_a.load(), 6, 16);
        const bool hold_at_six = resume_hold_until_ms &&
            static_cast<int32_t>(now - resume_hold_until_ms) < 0;
        const bool limit_change_needed = !stopped_by_us &&
            twc_site_policy::next_limit(worst, budget, requested, max_a,
                                        hold_at_six) != requested;
        if (manual_stop.load() || start_requested.load() ||
            (enabled.load() && (!fresh || max_current_a.load() < requested_a.load())) ||
            stop_due || (enabled.load() && fresh && limit_change_needed))
          next_read_ms = now;
      }
      if (state.load() >= 2 && !waiting_reply && static_cast<int32_t>(now - next_read_ms) >= 0) {
        const uint32_t sample_ms = shelly_ms.load();
        const bool fresh = twc_site_policy::sample_fresh(now, sample_ms);
        const float worst = std::max(shelly_a.load(), std::max(shelly_b.load(), shelly_c.load()));
        const float budget = twc_site_policy::budget(main_limit_a.load(), reserve_percent.load());
        const int max_a = std::max(6, std::min(16, max_current_a.load()));
        const int previous = requested_a.load();
        // Give the charger time to reach a confirmed 6 A limit. Only a
        // sustained deficit at that floor triggers an automatic 6/39 stop.
        const bool stop_due = overload_debounce.update(
            now, fresh && enabled.load() && !stopped_by_us && previous == 6 &&
            confirmed_a.load() == 6, worst, budget);
        if ((manual_stop.load() || (enabled.load() && (!fresh || stop_due))) &&
            !stop_acknowledged) {
          resume_limit_confirmed = false;
          send_charge_command(2);
          pending = Pending::STOP;
          stopped_by_us = true;
          stop_acknowledged = false;
          charge_stopped.store(true);
          next_read_ms = now + 5000;
        } else if (read_after_write || manual_stop.load() ||
                   (!enabled.load() && !start_requested.load())) {
          send_read();
          pending = Pending::READ;
        } else if (stopped_by_us || start_requested.load()) {
          // Resume only when the measured non-charger load leaves room for 6 A.
          if (fresh && worst <= budget - 6.5f) {
            if (!resume_limit_confirmed) {
              send_limit(6);
              last_limit_ms = now;
              pending = Pending::LIMIT;
            } else {
              send_charge_command(1);
              pending = Pending::START;
            }
          } else {
            send_read();
            pending = Pending::READ;
          }
        } else {
          const bool hold_at_six = resume_hold_until_ms &&
              static_cast<int32_t>(now - resume_hold_until_ms) < 0;
          const int next_a = twc_site_policy::next_limit(
              worst, budget, previous, max_a, hold_at_six);
          send_limit(next_a);
          last_limit_ms = now;
          pending = Pending::LIMIT;
        }
        waiting_reply = true;
        read_sent_ms = now;
        used = 0;
      }
    }
  }
};

inline SiteControllerControl &site_controller_control() {
  static SiteControllerControl instance;
  return instance;
}
