// espnow_link.cpp - see espnow_link.h.
#include "espnow_link.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include <algorithm>
#include <cstring>

#include <EStopCore.h>

#include "pins.h"

namespace estop {
namespace hal {

namespace {

uint8_t peer[6] = {};
QueueHandle_t queue = nullptr;

void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (info == nullptr || data == nullptr || len < 0) return;
  if (std::memcmp(info->src_addr, peer, 6) != 0) return;  // only the paired device
  RxFrame f = {};
  f.len = static_cast<uint16_t>(len > 0xFFFF ? 0xFFFF : len);
  std::memcpy(f.data, data, std::min(static_cast<size_t>(len), sizeof f.data));
  f.rssi = info->rx_ctrl != nullptr ? static_cast<int8_t>(info->rx_ctrl->rssi) : int8_t{0};
  xQueueSend(queue, &f, 0);  // queue full -> frame lost -> at worst a timeout -> STOP
}

bool ok(esp_err_t e, const char* what) {
  if (e != ESP_OK) Serial.printf("[radio] %s failed: %s\n", what, esp_err_to_name(e));
  return e == ESP_OK;
}

}  // namespace

bool linkBegin(const uint8_t peer_mac[6]) {
  // Enable the RF switch and select the external U.FL antenna (as in Seeed's example),
  // before Wi-Fi starts.
  pinMode(pins::RF_SWITCH_ENABLE, OUTPUT);
  digitalWrite(pins::RF_SWITCH_ENABLE, LOW);
  delay(100);
  pinMode(pins::ANTENNA_SELECT, OUTPUT);
  digitalWrite(pins::ANTENNA_SELECT, HIGH);

  std::memcpy(peer, peer_mac, 6);
  queue = xQueueCreate(16, sizeof(RxFrame));
  if (queue == nullptr) return false;

  if (!WiFi.mode(WIFI_STA)) return false;
  WiFi.setSleep(false);  // no modem sleep, it causes packet loss
  if (!ok(esp_wifi_set_channel(cfg::ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE), "esp_wifi_set_channel")) return false;
  if (!ok(esp_now_init(), "esp_now_init")) return false;
  esp_now_register_recv_cb(onReceive);

  esp_now_peer_info_t p = {};
  std::memcpy(p.peer_addr, peer_mac, 6);
  p.channel = cfg::ESPNOW_CHANNEL;
  p.ifidx = WIFI_IF_STA;
  return ok(esp_now_add_peer(&p), "esp_now_add_peer");
}

bool linkSend(const void* data, size_t len) {
  return esp_now_send(peer, static_cast<const uint8_t*>(data), len) == ESP_OK;
}

bool linkReceive(RxFrame& out) { return queue != nullptr && xQueueReceive(queue, &out, 0) == pdTRUE; }

}  // namespace hal
}  // namespace estop
