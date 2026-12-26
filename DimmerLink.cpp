#include "DimmerLink.h"
#include "DimmerPacket.h"
#include "config.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>

static const uint8_t PANEL_MAC[6] = DIMMER_PANEL_MAC;

void DimmerLink::begin() {
  // Nao desligar o modem sleep: ele e necessario para Wi-Fi e BLE juntos.
  WiFi.mode(WIFI_STA);
  esp_wifi_set_channel(DIMMER_CHANNEL, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("DIMMER|ERR|ESPNOW_INIT");
    return;
  }

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, PANEL_MAC, 6);
  peer.channel = DIMMER_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("DIMMER|ERR|PEER");
    return;
  }

  testMv_ = DIMMER_TEST_MIN_MV;
  testStep_ = DIMMER_TEST_STEP_MV;
  ready_ = true;
  Serial.println("DIMMER|READY");
}

uint16_t DimmerLink::readMillivolts() {
#if DIMMER_SIMULATE
  // Valor ficticio: sobe e desce entre MIN e MAX.
  const uint16_t value = testMv_;
  testMv_ += testStep_;
  if (testMv_ >= DIMMER_TEST_MAX_MV) {
    testMv_ = DIMMER_TEST_MAX_MV;
    testStep_ = -DIMMER_TEST_STEP_MV;
  } else if (testMv_ <= DIMMER_TEST_MIN_MV) {
    testMv_ = DIMMER_TEST_MIN_MV;
    testStep_ = DIMMER_TEST_STEP_MV;
  }
  return value;
#else
#error "Leitura do INA226 ainda nao implementada. Use DIMMER_SIMULATE 1."
#endif
}

void DimmerLink::update() {
  if (!ready_ || millis() - lastSendAt_ < DIMMER_SEND_INTERVAL_MS) return;
  lastSendAt_ = millis();

  DimmerPacket packet = {};
  packet.magic = DIMMER_MAGIC;
  packet.version = DIMMER_VERSION;
  packet.sequence = ++seq_;
  packet.voltage_mV = readMillivolts();
  packet.flags = DIMMER_SIMULATE ? DIMMER_FLAG_SIMULATED : 0;

  const esp_err_t result = esp_now_send(
      PANEL_MAC, reinterpret_cast<const uint8_t*>(&packet), sizeof(packet));

  // Loga 1 vez a cada 10 envios para nao poluir o Serial.
  if (packet.sequence % 10 == 0 || result != ESP_OK) {
    Serial.printf("DIMMER|MV=%u|SIM=%u|TX=%s\n",
                  static_cast<unsigned>(packet.voltage_mV),
                  static_cast<unsigned>(packet.flags & DIMMER_FLAG_SIMULATED),
                  result == ESP_OK ? "QUEUED" : "ERR");
  }
}
