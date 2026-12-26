#pragma once

// ================= ASTRA ZT • TID Bridge V0.4.6 =================
// Target: Seeed Studio XIAO ESP32-S3 + 4ch BSS138 level converter
//
// V0.4.6 keeps the proven BSS138 physical backend untouched and gives BLE absolute RX priority.
// While BLE is connected, USB CDC command RX is ignored so a multimedia USB host cannot
// inject/stall command processing. USB remains available as a bench fallback after BLE disconnects.
//
// BSS138 side mapping:
//   XIAO D0/GPIO1 -> LV1 -> HV1 -> TID SCL
//   XIAO D1/GPIO2 -> LV2 -> HV2 -> TID SDA
//   XIAO D2/GPIO3 -> LV3 -> HV3 -> TID MRQ
//   XIAO 3V3      -> LV
//   XIAO VBUS/5V  -> HV
//   XIAO GND      -> GND -> vehicle/TID GND
//
// IMPORTANT: AA remains external (radio REMOTE) in this version.
// The relay is intentionally NOT enabled yet.

#define TID_PIN_SCL D0
#define TID_PIN_SDA D1
#define TID_PIN_MRQ D2

#define AA_RELAY_PIN D3
#define AA_RELAY_PHYSICAL_ENABLED 0
#define AA_RELAY_ACTIVE_HIGH 1


// USB CDC command input policy.
// Production default: BLE owns RX whenever it is connected.
#define TID_USB_COMMANDS_ENABLED 1
#define TID_USB_RX_WHEN_BLE_CONNECTED 0
#define TID_USB_RX_MAX_BYTES_PER_LOOP 64
#define TID_USB_RX_DISCARD_MAX 256

// Bluetooth Low Energy transport (Nordic UART Service / NUS).
#define TID_BLE_ENABLED 1
#define TID_BLE_DEVICE_NAME "ASTRA-ZT-TID"
#define TID_BLE_SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define TID_BLE_RX_UUID      "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define TID_BLE_TX_UUID      "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
#define TID_BLE_RX_IDLE_FLUSH_MS 80
#define TID_BLE_RX_CHUNK_MAX 128
#define TID_BLE_RX_QUEUE_DEPTH 12
#define TID_BLE_NOTIFY_CHUNK 20

// Opel TID radio field.
#define TID_TEXT_WIDTH 10

// Renderer behavior already validated in V0.4.0.
#define TID_SCROLL_INTERVAL_MS 250
// Extra visual delay between successful boot frames.
// 0 = fastest possible, paced only by the physical TID protocol.
// Increase this value (e.g. 20, 50, 100) if you want a slower boot sweep.
#define TID_BOOT_INTERVAL_MS 0
#define TID_SCROLL_GAP_CHARS 3
#define TID_MEDIA_PAUSE_GRACE_MS 750
#define TID_BOOT_FINAL_HOLD_MS 500

#define TID_LINK_TIMEOUT_MS 10000

// -------- Physical TID timing --------
// Kept from BibliotecaTID-2016-jun-09.
#define TID_BIT_SETUP_US        5
#define TID_CLOCK_HIGH_US      50
#define TID_CLOCK_LOW_US       50
#define TID_DELAY_US          150
#define TID_DELAY_300_US      150
#define TID_DELAY_100_US      100
#define TID_START_PHASE_US    100
#define TID_STOP_SDA_US       100
#define TID_STOP_MRQ_US       500
#define TID_STOP_SCL_US       100
#define TID_STOP_FINAL_US     100

// Original implementation waits forever. We only add a bounded wait so a
// disconnected TID cannot lock BLE/USB forever; successful timing is unchanged.
#define TID_WAIT_TIMEOUT_US 10000UL

// The TID radio field needs continuous refresh. A complete transaction itself
// takes most of the interval, so this is only the minimum idle gap after stop.
#define TID_REFRESH_GAP_US 1500UL
#define TID_RETRY_AFTER_FAIL_MS 120UL

#define TID_BRIDGE_VERSION "0.4.7"
#define TID_PROJECT_NAME "ASTRA_ZT_TID"
#define TID_BACKEND_NAME "BSS138"

// -------- Dimmer do painel (ESP-NOW) --------
#define DIMMER_SIMULATE          1     // 1 = valor ficticio (sem INA226)
#define DIMMER_SEND_INTERVAL_MS  100
#define DIMMER_TEST_MIN_MV       0     // faixa inventada, so para teste
#define DIMMER_TEST_MAX_MV       12000
#define DIMMER_TEST_STEP_MV      125
// Broadcast. Depois pode trocar pelo MAC do ESP do painel.
#define DIMMER_PANEL_MAC {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF}
