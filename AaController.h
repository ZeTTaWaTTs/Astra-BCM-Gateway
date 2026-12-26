#pragma once
#include <Arduino.h>

class AaController {
public:
  enum class Mode { OFF, ON, AUTO };

  void begin();
  bool setMode(const String& value);
  void setLinkActive(bool active);

  bool logicalOn() const;
  String modeName() const;
  String physicalName() const;

private:
  Mode mode_ = Mode::AUTO;
  bool linkActive_ = false;
  bool lastOutput_ = false;

  void apply();
};
