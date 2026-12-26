#include "CommandParser.h"

String CommandParser::fieldAt(const String& line, int index) {
  int start = 0;
  int current = 0;

  while (true) {
    int sep = line.indexOf('|', start);
    if (current == index) {
      if (sep < 0) return line.substring(start);
      return line.substring(start, sep);
    }
    if (sep < 0) return String();
    start = sep + 1;
    current++;
  }
}

BridgeCommand CommandParser::parse(String line) const {
  BridgeCommand cmd;
  line.trim();
  if (line.length() == 0) return cmd;

  String verb = fieldAt(line, 0);
  verb.toUpperCase();

  if (verb == "PING") {
    cmd.type = BridgeCommandType::PING;
  } else if (verb == "HELLO") {
    cmd.type = BridgeCommandType::HELLO;
  } else if (verb == "MEDIA") {
    cmd.type = BridgeCommandType::MEDIA;
    cmd.state = fieldAt(line, 1);
    cmd.artist = fieldAt(line, 2);
    cmd.title = fieldAt(line, 3);
    cmd.state.toUpperCase();
  } else if (verb == "TEXT") {
    cmd.type = BridgeCommandType::TEXT;
    cmd.text = fieldAt(line, 1);
  } else if (verb == "CLEAR") {
    cmd.type = BridgeCommandType::CLEAR;
  } else if (verb == "BOOT") {
    cmd.type = BridgeCommandType::BOOT;
  } else if (verb == "STATUS") {
    cmd.type = BridgeCommandType::STATUS;
  } else if (verb == "AA") {
    cmd.type = BridgeCommandType::AA;
    cmd.state = fieldAt(line, 1);
    cmd.state.toUpperCase();
  } else {
    cmd.type = BridgeCommandType::UNKNOWN;
    cmd.text = line;
  }

  return cmd;
}
