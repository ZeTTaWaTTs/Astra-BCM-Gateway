#pragma once
#include <Arduino.h>
#include "config.h"

#if TID_BLE_ENABLED
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#endif

class BleTransport {
public:
  void begin();
  void update();
  bool readLine(String& out);
  void sendLine(const String& line);
  bool connected() const;
  bool enabled() const;

#if TID_BLE_ENABLED
  // Called by BLE callbacks. Public only to keep callback glue tiny.
  void onWrite(BLECharacteristic* characteristic);
  void onConnect();
  void onDisconnect();
#endif

private:
#if TID_BLE_ENABLED
  struct RxChunk {
    uint16_t len;
    char data[TID_BLE_RX_CHUNK_MAX];
  };

  BLEServer* server_ = nullptr;
  BLECharacteristic* tx_ = nullptr;
  QueueHandle_t chunkQueue_ = nullptr;
  QueueHandle_t lineQueue_ = nullptr;
  String stream_;
  unsigned long lastRxAt_ = 0;
  volatile bool connected_ = false;
  volatile bool restartAdvertising_ = false;

  void ingest(const char* data, size_t len);
  void flushLine();
  void queueLine(const String& line);
#endif
};
