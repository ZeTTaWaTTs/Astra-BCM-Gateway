#pragma once
#include <stdint.h>

// Deve ser IDENTICO ao pacote do usermod AstraDimmer (WLED).
#define DIMMER_MAGIC          0x52545341UL  // "ASTR"
#define DIMMER_VERSION        1
#define DIMMER_CHANNEL        1
#define DIMMER_FLAG_SIMULATED 0x01

struct __attribute__((packed)) DimmerPacket {
  uint32_t magic;
  uint8_t  version;
  uint16_t voltage_mV;
  uint32_t sequence;
  uint8_t  flags;
};
static_assert(sizeof(DimmerPacket) == 12, "Pacote deve ter 12 bytes");
