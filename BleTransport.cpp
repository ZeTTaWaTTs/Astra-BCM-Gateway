#include "BleTransport.h"

#if TID_BLE_ENABLED
namespace {
class TidBleServerCallbacks : public BLEServerCallbacks {
public:
  explicit TidBleServerCallbacks(BleTransport& owner) : owner_(owner) {}
  void onConnect(BLEServer*) override { owner_.onConnect(); }
  void onDisconnect(BLEServer*) override { owner_.onDisconnect(); }
private:
  BleTransport& owner_;
};

class TidBleRxCallbacks : public BLECharacteristicCallbacks {
public:
  explicit TidBleRxCallbacks(BleTransport& owner) : owner_(owner) {}
  void onWrite(BLECharacteristic* characteristic) override { owner_.onWrite(characteristic); }
private:
  BleTransport& owner_;
};
}
#endif

void BleTransport::begin() {
#if TID_BLE_ENABLED
  chunkQueue_ = xQueueCreate(TID_BLE_RX_QUEUE_DEPTH, sizeof(RxChunk));
  lineQueue_ = xQueueCreate(TID_BLE_RX_QUEUE_DEPTH, sizeof(RxChunk));

  BLEDevice::init(TID_BLE_DEVICE_NAME);

  server_ = BLEDevice::createServer();
  server_->setCallbacks(new TidBleServerCallbacks(*this));

  BLEService* service = server_->createService(TID_BLE_SERVICE_UUID);

  tx_ = service->createCharacteristic(
    TID_BLE_TX_UUID,
    BLECharacteristic::PROPERTY_NOTIFY
  );
  tx_->addDescriptor(new BLE2902());

  BLECharacteristic* rx = service->createCharacteristic(
    TID_BLE_RX_UUID,
    BLECharacteristic::PROPERTY_WRITE
  );
  rx->setCallbacks(new TidBleRxCallbacks(*this));

  service->start();

  BLEAdvertising* advertising = server_->getAdvertising();
  advertising->addServiceUUID(TID_BLE_SERVICE_UUID);
  advertising->start();

  Serial.print("BLE|READY|NAME=");
  Serial.println(TID_BLE_DEVICE_NAME);
#else
  Serial.println("BLE|DISABLED");
#endif
}

void BleTransport::update() {
#if TID_BLE_ENABLED
  if (restartAdvertising_) {
    restartAdvertising_ = false;
    delay(50);
    if (server_) server_->startAdvertising();
    Serial.println("BLE|ADVERTISING");
  }

  RxChunk chunk{};
  while (chunkQueue_ && xQueueReceive(chunkQueue_, &chunk, 0) == pdTRUE) {
    ingest(chunk.data, chunk.len);
  }

  // A generic BLE terminal may send one WRITE without a trailing newline.
  // If no more fragments arrive for a short period, treat it as a command.
  if (stream_.length() && lastRxAt_ && millis() - lastRxAt_ >= TID_BLE_RX_IDLE_FLUSH_MS) {
    flushLine();
  }
#endif
}

bool BleTransport::readLine(String& out) {
#if TID_BLE_ENABLED
  if (!lineQueue_) return false;
  RxChunk item{};
  if (xQueueReceive(lineQueue_, &item, 0) != pdTRUE) return false;
  out = String(item.data).substring(0, item.len);
  return true;
#else
  (void)out;
  return false;
#endif
}

void BleTransport::sendLine(const String& line) {
#if TID_BLE_ENABLED
  if (!connected_ || !tx_) return;

  String payload = line;
  payload += '\n';

  for (size_t offset = 0; offset < payload.length(); offset += TID_BLE_NOTIFY_CHUNK) {
    size_t n = min(static_cast<size_t>(TID_BLE_NOTIFY_CHUNK), payload.length() - offset);
    tx_->setValue(
      reinterpret_cast<uint8_t*>(const_cast<char*>(payload.c_str() + offset)),
      n
    );
    tx_->notify();
    delay(4);
  }
#else
  (void)line;
#endif
}

bool BleTransport::connected() const {
#if TID_BLE_ENABLED
  return connected_;
#else
  return false;
#endif
}

bool BleTransport::enabled() const {
  return TID_BLE_ENABLED != 0;
}

#if TID_BLE_ENABLED
void BleTransport::onWrite(BLECharacteristic* characteristic) {
  if (!chunkQueue_) return;

  String value = characteristic->getValue();
  size_t offset = 0;
  while (offset < value.length()) {
    RxChunk chunk{};
    chunk.len = min(static_cast<size_t>(TID_BLE_RX_CHUNK_MAX - 1), value.length() - offset);
    memcpy(chunk.data, value.c_str() + offset, chunk.len);
    chunk.data[chunk.len] = '\0';
    xQueueSend(chunkQueue_, &chunk, 0);
    offset += chunk.len;
  }
}

void BleTransport::onConnect() {
  connected_ = true;
  restartAdvertising_ = false;
  Serial.println("BLE|CONNECTED");
}

void BleTransport::onDisconnect() {
  connected_ = false;
  restartAdvertising_ = true;
  Serial.println("BLE|DISCONNECTED");
}

void BleTransport::ingest(const char* data, size_t len) {
  lastRxAt_ = millis();

  for (size_t i = 0; i < len; ++i) {
    char c = data[i];
    if (c == '\r') continue;

    if (c == '\n') {
      flushLine();
      continue;
    }

    if (stream_.length() < 512) {
      stream_ += c;
    } else {
      stream_ = "";
      queueLine("__ERR_LINE_TOO_LONG__");
    }
  }
}

void BleTransport::flushLine() {
  stream_.trim();
  if (stream_.length()) queueLine(stream_);
  stream_ = "";
  lastRxAt_ = 0;
}

void BleTransport::queueLine(const String& line) {
  if (!lineQueue_) return;

  RxChunk item{};
  item.len = min(static_cast<size_t>(TID_BLE_RX_CHUNK_MAX - 1), line.length());
  memcpy(item.data, line.c_str(), item.len);
  item.data[item.len] = '\0';
  xQueueSend(lineQueue_, &item, 0);
}
#endif
