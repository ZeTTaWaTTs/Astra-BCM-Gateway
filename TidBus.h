#pragma once
#include <Arduino.h>

class TidBus {
public:
  void begin();
  void update();
  void showFrame(const String& frame);
  void release();
  bool physicalEnabled() const;

  const String& currentFrame() const;
  uint32_t frameRevision() const;

  bool healthy() const;
  uint32_t okCount() const;
  uint32_t failCount() const;
  const char* lastError() const;

private:
  String lastFrame_;
  uint32_t frameRevision_ = 0;

  uint32_t okCount_ = 0;
  uint32_t failCount_ = 0;
  const char* lastError_ = "NOT_STARTED";
  bool healthy_ = false;
  bool frameAvailable_ = false;
  unsigned long nextAttemptUs_ = 0;
  unsigned long nextRetryMs_ = 0;

  void lineLow(uint8_t pin);
  void lineRelease(uint8_t pin);
  bool waitLine(uint8_t pin, uint8_t level, uint32_t timeoutUs);

  bool startTid();
  bool sendByte(uint8_t data);
  bool sendData(uint8_t data);
  bool sendAddress();
  void stopTid();
  bool sendCycle();

  void setFailure(const char* error);
};
