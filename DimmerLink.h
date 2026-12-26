#pragma once
#include <Arduino.h>

// Envia a tensao do reostato para o ESP do painel via ESP-NOW.
class DimmerLink {
public:
  void begin();
  void update();   // chamar no loop(); nao bloqueia

private:
  uint16_t readMillivolts();

  bool ready_ = false;
  uint32_t lastSendAt_ = 0;
  uint32_t seq_ = 0;
  int32_t testMv_ = 0;
  int32_t testStep_ = 0;
};
