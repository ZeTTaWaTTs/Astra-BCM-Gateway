#include "TidBus.h"
#include "config.h"

namespace {
// Original 10-character TID address, already encoded as used by the BR lib.
constexpr uint8_t TID_ADDRESS_10 = 0x9B;
}

void TidBus::lineLow(uint8_t pin) {
  // Open-drain LOW: output latch first, then enable output.
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
}

void TidBus::lineRelease(uint8_t pin) {
  // Open-drain HIGH: nobody drives HIGH. The BSS138 module/TID pull-up raises it.
  pinMode(pin, INPUT);
}

bool TidBus::waitLine(uint8_t pin, uint8_t level, uint32_t timeoutUs) {
  const uint32_t started = micros();
  while (digitalRead(pin) != level) {
    if ((uint32_t)(micros() - started) >= timeoutUs) return false;
    delayMicroseconds(1);
  }
  return true;
}

void TidBus::begin() {
  // BSS138 has no OE. Leave all three ESP pins released at boot.
  lineRelease(TID_PIN_SCL);
  lineRelease(TID_PIN_SDA);
  lineRelease(TID_PIN_MRQ);

  lastFrame_ = "          ";
  lastError_ = "READY";
  healthy_ = false;
  frameAvailable_ = false;
  nextAttemptUs_ = micros();
}

void TidBus::showFrame(const String& frame) {
  String normalized = frame;
  while (normalized.length() < TID_TEXT_WIDTH) normalized += ' ';
  if (normalized.length() > TID_TEXT_WIDTH) normalized.remove(TID_TEXT_WIDTH);

  if (normalized == lastFrame_ && frameAvailable_) return;

  lastFrame_ = normalized;
  frameAvailable_ = true;
  frameRevision_++;

  Serial.print("[TID REAL] [");
  Serial.print(lastFrame_);
  Serial.println("]");
}

void TidBus::update() {
  if (!frameAvailable_) return;

  const unsigned long nowMs = millis();
  if (!healthy_ && (long)(nowMs - nextRetryMs_) < 0) return;

  const unsigned long nowUs = micros();
  if ((long)(nowUs - nextAttemptUs_) < 0) return;

  const bool ok = sendCycle();
  if (ok) {
    healthy_ = true;
    lastError_ = "OK";
    okCount_++;
    nextAttemptUs_ = micros() + TID_REFRESH_GAP_US;
  } else {
    healthy_ = false;
    failCount_++;
    release();
    nextRetryMs_ = millis() + TID_RETRY_AFTER_FAIL_MS;
    nextAttemptUs_ = micros();
  }
}

bool TidBus::startTid() {
  // Original BR sequence, expressed as pull-LOW/release for BSS138.
  lineRelease(TID_PIN_SDA);

  lineLow(TID_PIN_MRQ);
  delayMicroseconds(TID_START_PHASE_US);
  if (!waitLine(TID_PIN_SDA, LOW, TID_WAIT_TIMEOUT_US)) {
    setFailure("START_SDA_LOW");
    return false;
  }

  lineRelease(TID_PIN_MRQ);
  delayMicroseconds(TID_START_PHASE_US);
  if (!waitLine(TID_PIN_SDA, HIGH, TID_WAIT_TIMEOUT_US)) {
    setFailure("START_SDA_HIGH");
    return false;
  }

  lineLow(TID_PIN_SDA);
  delayMicroseconds(TID_START_PHASE_US);
  lineLow(TID_PIN_SCL);
  delayMicroseconds(TID_START_PHASE_US);
  return true;
}

bool TidBus::sendByte(uint8_t data) {
  // Matches BibliotecaTID-2016-jun-09 timing. The only electrical adaptation
  // is that a logical 1 RELEASES the line instead of push-pull driving HIGH.
  lineLow(TID_PIN_SCL);

  for (uint8_t mask = 0x80; mask != 0; mask >>= 1) {
    if (data & mask) lineRelease(TID_PIN_SDA);
    else             lineLow(TID_PIN_SDA);

    delayMicroseconds(TID_BIT_SETUP_US);

    lineRelease(TID_PIN_SCL);
    delayMicroseconds(TID_CLOCK_HIGH_US);

    lineLow(TID_PIN_SCL);
    delayMicroseconds(TID_CLOCK_LOW_US);
  }

  delayMicroseconds(TID_DELAY_300_US);

  lineRelease(TID_PIN_SDA);
  delayMicroseconds(TID_DELAY_US);

  lineRelease(TID_PIN_SCL);
  delayMicroseconds(TID_DELAY_100_US);

  if (!waitLine(TID_PIN_SCL, HIGH, TID_WAIT_TIMEOUT_US)) {
    setFailure("BYTE_SCL_HIGH");
    return false;
  }

  delayMicroseconds(TID_DELAY_300_US);

  lineLow(TID_PIN_SCL);

  if (!waitLine(TID_PIN_SDA, HIGH, TID_WAIT_TIMEOUT_US)) {
    setFailure("BYTE_SDA_HIGH");
    return false;
  }

  // Keep SDA released until the first data bit of the next byte chooses LOW/1.
  lineRelease(TID_PIN_SDA);
  return true;
}

bool TidBus::sendData(uint8_t data) {
  // Odd parity generation copied from the BR library.
  uint8_t val = data;
  val ^= (val >> 4);
  val ^= (val >> 2);
  val ^= (val >> 1);
  val &= 0x01;

  const uint8_t parity = !val;
  const uint8_t encoded = (uint8_t)((data << 1) | parity);
  return sendByte(encoded);
}

bool TidBus::sendAddress() {
  if (!sendByte(TID_ADDRESS_10)) return false;
  lineLow(TID_PIN_MRQ);
  return true;
}

void TidBus::stopTid() {
  lineLow(TID_PIN_SDA);
  delayMicroseconds(TID_STOP_SDA_US);

  lineRelease(TID_PIN_MRQ);
  delayMicroseconds(TID_STOP_MRQ_US);

  lineRelease(TID_PIN_SCL);
  delayMicroseconds(TID_STOP_SCL_US);

  lineRelease(TID_PIN_SDA);
  delayMicroseconds(TID_STOP_FINAL_US);
}

bool TidBus::sendCycle() {
  if (!startTid()) return false;
  if (!sendAddress()) return false;

  // Three symbol/status bytes OFF, exactly as the known-working baseline.
  if (!sendData(0)) return false;
  if (!sendData(0)) return false;
  if (!sendData(0)) return false;

  for (size_t i = 0; i < TID_TEXT_WIDTH; ++i) {
    if (!sendData((uint8_t)lastFrame_.charAt(i))) return false;
  }

  stopTid();
  return true;
}

void TidBus::setFailure(const char* error) {
  lastError_ = error;
}

void TidBus::release() {
  lineRelease(TID_PIN_SCL);
  lineRelease(TID_PIN_SDA);
  lineRelease(TID_PIN_MRQ);
}

bool TidBus::physicalEnabled() const { return true; }
const String& TidBus::currentFrame() const { return lastFrame_; }
uint32_t TidBus::frameRevision() const { return frameRevision_; }
bool TidBus::healthy() const { return healthy_; }
uint32_t TidBus::okCount() const { return okCount_; }
uint32_t TidBus::failCount() const { return failCount_; }
const char* TidBus::lastError() const { return lastError_; }
