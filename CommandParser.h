#pragma once
#include <Arduino.h>

enum class BridgeCommandType {
  NONE,
  PING,
  HELLO,
  MEDIA,
  TEXT,
  CLEAR,
  BOOT,
  STATUS,
  AA,
  UNKNOWN
};

struct BridgeCommand {
  BridgeCommandType type = BridgeCommandType::NONE;
  String state;
  String artist;
  String title;
  String text;
};

class CommandParser {
public:
  BridgeCommand parse(String line) const;

private:
  static String fieldAt(const String& line, int index);
};
