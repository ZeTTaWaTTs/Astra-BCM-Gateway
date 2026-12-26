#include "TextUtils.h"

namespace {
char transliterate2(uint8_t lead, uint8_t trail) {
  // Common UTF-8 Latin-1 Portuguese characters (C3 xx)
  if (lead != 0xC3) return '?';
  switch (trail) {
    // A/a variants
    case 0x80: case 0x81: case 0x82: case 0x83: case 0x84: case 0x85:
    case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5: return 'A';
    // C/c
    case 0x87: case 0xA7: return 'C';
    // E/e
    case 0x88: case 0x89: case 0x8A: case 0x8B:
    case 0xA8: case 0xA9: case 0xAA: case 0xAB: return 'E';
    // I/i
    case 0x8C: case 0x8D: case 0x8E: case 0x8F:
    case 0xAC: case 0xAD: case 0xAE: case 0xAF: return 'I';
    // N/n
    case 0x91: case 0xB1: return 'N';
    // O/o
    case 0x92: case 0x93: case 0x94: case 0x95: case 0x96:
    case 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6: return 'O';
    // U/u
    case 0x99: case 0x9A: case 0x9B: case 0x9C:
    case 0xB9: case 0xBA: case 0xBB: case 0xBC: return 'U';
    // Y/y
    case 0x9D: case 0xBD: case 0xBF: return 'Y';
    default: return '?';
  }
}
}

String TextUtils::normalizeForTid(const String& input) {
  String out;
  out.reserve(input.length());

  for (size_t i = 0; i < input.length(); ++i) {
    uint8_t c = static_cast<uint8_t>(input[i]);

    if (c == 0xC3 && i + 1 < input.length()) {
      out += transliterate2(c, static_cast<uint8_t>(input[++i]));
      continue;
    }

    if (c >= 'a' && c <= 'z') c = static_cast<uint8_t>(c - 32);

    // Keep a conservative ASCII set likely to be usable on the TID.
    if ((c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') ||
        c == ' ' || c == '-' || c == '_' || c == '.' || c == ':' ||
        c == '/' || c == '>' || c == '<' || c == '=' || c == '*' ||
        c == '+' || c == '!' || c == '?') {
      out += static_cast<char>(c);
    } else if (c < 0x80) {
      out += ' ';
    }
  }

  // Collapse repeated spaces.
  while (out.indexOf("  ") >= 0) out.replace("  ", " ");
  out.trim();
  return out;
}

String TextUtils::fitFrame(const String& input, size_t width) {
  String s = input;
  if (s.length() > width) s = s.substring(0, width);
  while (s.length() < width) s += ' ';
  return s;
}

String TextUtils::mediaLine(const String& artist, const String& title) {
  String a = normalizeForTid(artist);
  String t = normalizeForTid(title);
  if (a.length() && t.length()) return a + " - " + t;
  if (t.length()) return t;
  if (a.length()) return a;
  return "SEM MIDIA";
}
