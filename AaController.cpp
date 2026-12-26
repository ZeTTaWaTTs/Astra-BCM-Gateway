#include "AaController.h"
#include "config.h"

void AaController::begin() {
#if AA_RELAY_PHYSICAL_ENABLED
  pinMode(AA_RELAY_PIN, OUTPUT);
#endif
  apply();
}

bool AaController::setMode(const String& value) {
  String upper = value;
  upper.toUpperCase();

  if (upper == "OFF") mode_ = Mode::OFF;
  else if (upper == "ON") mode_ = Mode::ON;
  else if (upper == "AUTO") mode_ = Mode::AUTO;
  else return false;

  apply();
  return true;
}

void AaController::setLinkActive(bool active) {
  if (linkActive_ == active) return;
  linkActive_ = active;
  apply();
}

bool AaController::logicalOn() const {
  switch (mode_) {
    case Mode::OFF: return false;
    case Mode::ON: return true;
    case Mode::AUTO: return linkActive_;
  }
  return false;
}

String AaController::modeName() const {
  switch (mode_) {
    case Mode::OFF: return "OFF";
    case Mode::ON: return "ON";
    case Mode::AUTO: return "AUTO";
  }
  return "?";
}

String AaController::physicalName() const {
#if AA_RELAY_PHYSICAL_ENABLED
  return "RELAY";
#else
  return "MOCK";
#endif
}

void AaController::apply() {
  const bool output = logicalOn();
  lastOutput_ = output;

#if AA_RELAY_PHYSICAL_ENABLED
  const bool pinHigh = AA_RELAY_ACTIVE_HIGH ? output : !output;
  digitalWrite(AA_RELAY_PIN, pinHigh ? HIGH : LOW);
#endif
}
