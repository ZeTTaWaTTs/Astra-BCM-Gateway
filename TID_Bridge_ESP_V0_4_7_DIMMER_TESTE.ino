#include <Arduino.h>
#include "config.h"
#include "CommandParser.h"
#include "TidBus.h"
#include "TidRenderer.h"
#include "BleTransport.h"
#include "AaController.h"
#include "DimmerLink.h"

CommandParser parser;
TidBus tidBus;
TidRenderer tid(tidBus);
BleTransport ble;
AaController aa;
DimmerLink dimmer;

String usbRxLine;
unsigned long lastCommandAt = 0;
uint32_t lastPublishedFrameRevision = 0;

// Track transport edges so BLE loss freezes the renderer exactly where it is.
enum class CommandSource { USB, BLE };
CommandSource lastCommandSource = CommandSource::USB;
bool hadBleConnection = false;

void reply(const String& line) {
  Serial.println(line);
  ble.sendLine(line);
}

void publishAaState() {
  String line = "AASTATE|MODE=";
  line += aa.modeName();
  line += "|VALUE=";
  line += aa.logicalOn() ? "ON" : "OFF";
  line += "|PHYSICAL=";
  line += aa.physicalName();
  reply(line);
}

void publishFrame(bool force = false) {
  if (!force && tidBus.frameRevision() == lastPublishedFrameRevision) return;
  lastPublishedFrameRevision = tidBus.frameRevision();

  String line = "TIDFRAME|";
  line += tidBus.currentFrame(); // keep trailing spaces: they are part of the 10-char frame
  reply(line);
}

void publishStatus() {
  String status = "STATUS|VER=";
  status += TID_BRIDGE_VERSION;
  status += "|PROJECT=";
  status += TID_PROJECT_NAME;
  status += "|MODE=";
  status += tid.currentModeName();
  status += "|BUS=";
  status += TID_BACKEND_NAME;
  status += "|AA=";
  status += aa.logicalOn() ? "ON" : "OFF";
  status += "|AAMODE=";
  status += aa.modeName();
  status += "|BLE=";
  status += ble.connected() ? "CONNECTED" : (ble.enabled() ? "READY" : "OFF");
  status += "|USBRX=";
#if TID_USB_COMMANDS_ENABLED
#if TID_USB_RX_WHEN_BLE_CONNECTED
  status += "READY";
#else
  status += ble.connected() ? "LOCKED_BY_BLE" : "READY";
#endif
#else
  status += "OFF";
#endif
  status += "|TIDHEALTH=";
  status += tidBus.healthy() ? "OK" : "WAIT";
  status += "|TIDOK=";
  status += String(tidBus.okCount());
  status += "|TIDFAIL=";
  status += String(tidBus.failCount());
  status += "|TIDERR=";
  status += tidBus.lastError();
  status += "|FRAME=";
  status += tidBus.currentFrame();
  reply(status);
}

void printHelp() {
  Serial.println();
  Serial.println("=== ASTRA ZT • TID BRIDGE V0.4.6 REAL / BSS138 BLE-PRIORITY ===");
  Serial.println("Physical TID bus: ENABLED via BSS138 open-drain level converter");
  Serial.println("AA relay: LOGIC ONLY; AA remains on radio REMOTE in this test");
  Serial.println("Transports: BLE UART/NUS priority; USB CDC RX only while BLE is disconnected");
  Serial.println("Commands:");
  Serial.println("  PING");
  Serial.println("  HELLO|1");
  Serial.println("  TEXT|ASTRA ZT");
  Serial.println("  MEDIA|PLAY|LINKIN PARK|NUMB");
  Serial.println("  MEDIA|PAUSE|LINKIN PARK|NUMB");
  Serial.println("  AA|OFF / AA|ON / AA|AUTO");
  Serial.println("  BOOT");
  Serial.println("  CLEAR");
  Serial.println("  STATUS");
  Serial.println("Outgoing live preview: TIDFRAME|<10 chars>");
  Serial.println("STATUS also reports TIDOK/TIDFAIL/TIDERR");
  Serial.println();
}

void handleCommand(const BridgeCommand& cmd, CommandSource source) {
  lastCommandAt = millis();
  lastCommandSource = source;
  Serial.print(source == CommandSource::BLE ? "[BLE RX] " : "[USB RX] ");

  switch (cmd.type) {
    case BridgeCommandType::PING:
      Serial.println("PING");
      reply("PONG");
      break;

    case BridgeCommandType::HELLO:
      Serial.println("HELLO");
      reply(String("HELLO|") + TID_PROJECT_NAME + "|" + TID_BRIDGE_VERSION);
      publishAaState();
      publishFrame(true);
      break;

    case BridgeCommandType::MEDIA:
      Serial.println("MEDIA");
      tid.showMedia(cmd.artist, cmd.title, cmd.state);
      reply("OK|MEDIA");
      break;

    case BridgeCommandType::TEXT:
      Serial.println("TEXT");
      tid.showScrolling(cmd.text);
      reply("OK|TEXT");
      break;

    case BridgeCommandType::CLEAR:
      Serial.println("CLEAR");
      tid.clear();
      reply("OK|CLEAR");
      break;

    case BridgeCommandType::BOOT:
      Serial.println("BOOT");
      tid.playBootAnimation();
      reply("OK|BOOT");
      break;

    case BridgeCommandType::STATUS:
      Serial.println("STATUS");
      publishStatus();
      break;

    case BridgeCommandType::AA:
      Serial.println("AA");
      if (aa.setMode(cmd.state)) {
        reply(String("OK|AA|") + aa.modeName());
        publishAaState();
      } else {
        reply(String("ERR|AA_MODE|") + cmd.state);
      }
      break;

    case BridgeCommandType::UNKNOWN:
      Serial.println("UNKNOWN");
      reply(String("ERR|UNKNOWN|") + cmd.text);
      break;

    case BridgeCommandType::NONE:
      Serial.println("EMPTY");
      break;
  }
}

void readUsbCommands() {
#if TID_USB_COMMANDS_ENABLED
  // BLE has absolute RX priority in the installed-car profile.
  // Do not even consume USB bytes while BLE is connected: a noisy/active
  // USB host must never starve the TID refresh or the BLE command path.
#if !TID_USB_RX_WHEN_BLE_CONNECTED
  if (ble.connected()) return;
#endif

  uint16_t processed = 0;
  while (Serial.available() && processed < TID_USB_RX_MAX_BYTES_PER_LOOP) {
    ++processed;
    char c = static_cast<char>(Serial.read());
    if (c == '\r') continue;

    if (c == '\n') {
      if (usbRxLine.length()) {
        handleCommand(parser.parse(usbRxLine), CommandSource::USB);
        usbRxLine = "";
      }
      continue;
    }

    if (usbRxLine.length() < 512) {
      usbRxLine += c;
    } else {
      usbRxLine = "";
      reply("ERR|LINE_TOO_LONG");
    }
  }
#endif
}

void clearPendingUsbRx() {
  usbRxLine = "";
#if TID_USB_COMMANDS_ENABLED
  // Drain only a bounded amount. Never sit in a loop waiting for a USB host
  // that may be continuously sending data.
  uint16_t discarded = 0;
  while (Serial.available() && discarded < TID_USB_RX_DISCARD_MAX) {
    Serial.read();
    ++discarded;
  }
#endif
}

void readBleCommands() {
  String line;
  while (ble.readLine(line)) {
    if (line == "__ERR_LINE_TOO_LONG__") {
      reply("ERR|LINE_TOO_LONG");
    } else {
      handleCommand(parser.parse(line), CommandSource::BLE);
    }
  }
}

void setup() {
  Serial.begin(115200);

  unsigned long waitStart = millis();
  while (!Serial && millis() - waitStart < 2500) delay(10);

  tidBus.begin();
  aa.begin();
  tid.begin();
  ble.begin();
  dimmer.begin();

  Serial.print("READY|");
  Serial.print(TID_PROJECT_NAME);
  Serial.print('|');
  Serial.println(TID_BRIDGE_VERSION);
  printHelp();

  // Boot is rendered inside the ESP and the resulting 10-char frames are sent to the physical TID.
  tid.playBootAnimation();
}

void loop() {
  // Service BLE first so an active BLE link can immediately lock out USB RX.
  ble.update();

  const bool bleNowConnected = ble.connected();
  aa.setLinkActive(bleNowConnected);

  if (!hadBleConnection && bleNowConnected) {
    clearPendingUsbRx();
    Serial.println("ZT|BLE_LINK_UP|USB_RX_LOCKED");
    publishAaState();
    publishFrame(true);
  }

  if (hadBleConnection && !bleNowConnected &&
      lastCommandSource == CommandSource::BLE) {
    tid.freezeOnLinkLoss();
    clearPendingUsbRx(); // throw away stale bytes accumulated while BLE owned RX
    Serial.println("TID|FREEZE|BLE_LINK_LOST");
    // AA AUTO becomes OFF through aa.setLinkActive(false).
  }

  if (hadBleConnection != bleNowConnected) {
    publishAaState();
  }
  hadBleConnection = bleNowConnected;

  // USB bench commands are accepted only when BLE is not connected.
  readUsbCommands();
  readBleCommands();
  tid.update();
  tidBus.update();
  publishFrame();
  dimmer.update();

  if (lastCommandAt && millis() - lastCommandAt > TID_LINK_TIMEOUT_MS) {
    // Reserved for the future physical fail-safe.
  }

  delay(1);
}
