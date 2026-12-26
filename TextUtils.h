#pragma once
#include <Arduino.h>

namespace TextUtils {
  String normalizeForTid(const String& input);
  String fitFrame(const String& input, size_t width);
  String mediaLine(const String& artist, const String& title);
}
