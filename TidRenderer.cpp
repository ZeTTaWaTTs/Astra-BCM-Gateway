#include "TidRenderer.h"
#include "TextUtils.h"
#include "config.h"

namespace {
// Full-width 10-column sweep. V0.4.1 accidentally topped out at 8 columns.
const char* BOOT_FRAMES[] = {
  ">         ",
  "=>        ",
  "==>       ",
  "===>      ",
  "====>     ",
  "=====>    ",
  "======>   ",
  "=======>  ",
  "========> ",
  "==========",
  " =========",
  "  ========",
  "   =======",
  "    ======",
  "     =====",
  "      ====",
  "       ===",
  "        ==",
  "         ="
};
const size_t BOOT_FRAME_COUNT = sizeof(BOOT_FRAMES) / sizeof(BOOT_FRAMES[0]);

String spaces(size_t count) {
  String out;
  out.reserve(count);
  for (size_t i = 0; i < count; ++i) out += ' ';
  return out;
}
}

TidRenderer::TidRenderer(TidBus& bus) : bus_(bus) {}

void TidRenderer::begin() {
  clear();
}

void TidRenderer::clear() {
  mode_ = Mode::STATIC_TEXT;
  sourceText_ = "";
  mediaLine_ = "";
  pendingPauseLine_ = "";
  mediaPausePending_ = false;
  mediaPauseDeadline_ = 0;
  entering_ = false;
  scrollBuffer_ = "";
  entryBuffer_ = "";
  scrollIndex_ = 0;
  nextTick_ = 0;
  bus_.showFrame(TextUtils::fitFrame("", TID_TEXT_WIDTH));
}

void TidRenderer::showStatic(const String& text) {
  mode_ = Mode::STATIC_TEXT;
  sourceText_ = TextUtils::normalizeForTid(text);
  mediaPausePending_ = false;
  entering_ = false;
  nextTick_ = 0;
  renderStatic();
}

void TidRenderer::startCircularScroll(const String& normalizedText, bool preservePosition) {
  sourceText_ = normalizedText;

  if (sourceText_.length() <= TID_TEXT_WIDTH) {
    mode_ = Mode::STATIC_TEXT;
    entering_ = false;
    renderStatic();
    return;
  }

  mode_ = Mode::SCROLL;

  // First appearance: enter from the RIGHT, one character at a time.
  // Example for 10-char TID: "         M" -> "        ME" -> ...
  if (!preservePosition) {
    entering_ = true;
    entryBuffer_ = spaces(TID_TEXT_WIDTH) + sourceText_;
    scrollIndex_ = 1; // skip the fully blank frame
  }

  // Infinite circular marquee after entry.
  // Only 3 spaces separate end from beginning, so the TID never has
  // to go completely blank between loops.
  scrollBuffer_ = sourceText_ + spaces(TID_SCROLL_GAP_CHARS);

  if (preservePosition && scrollBuffer_.length() > 0) {
    scrollIndex_ %= scrollBuffer_.length();
  }

  nextTick_ = 0;
  renderScroll();
}

void TidRenderer::showScrolling(const String& text) {
  const String normalized = TextUtils::normalizeForTid(text);
  startCircularScroll(normalized, false);
}

void TidRenderer::showMedia(const String& artist, const String& title, const String& state) {
  const String line = TextUtils::normalizeForTid(TextUtils::mediaLine(artist, title));

  String upperState = state;
  upperState.toUpperCase();

  if (upperState == "PLAY" || upperState == "PLAYING") {
    const bool sameActiveTrack = (line == mediaLine_);

    // Resume only when the same track is still ACTUALLY scrolling.
    // A PAUSE event may already contain metadata for the next track.
    if (sameActiveTrack && mediaPausePending_ && mode_ == Mode::SCROLL) {
      mediaPausePending_ = false;
      mediaPauseDeadline_ = 0;
      pendingPauseLine_ = "";
      return;
    }

    // PLAY after a real PAUSE of the same track: resume from the exact
    // preserved renderer state. No new entrance and no position reset.
    if (sameActiveTrack && mode_ == Mode::MEDIA_PAUSED) {
      mediaPausePending_ = false;
      mediaPauseDeadline_ = 0;
      pendingPauseLine_ = "";
      mode_ = mediaModeBeforePause_;
      nextTick_ = 0;
      return;
    }

    // Repeated PLAY metadata for an already-scrolling track must not restart it.
    if (sameActiveTrack && mode_ == Mode::SCROLL && !mediaPausePending_) {
      return;
    }

    // New track: start from the right.
    mediaLine_ = line;
    pendingPauseLine_ = "";
    mediaPausePending_ = false;
    mediaPauseDeadline_ = 0;
    startCircularScroll(mediaLine_, false);
    return;
  }

  if (upperState == "PAUSE" || upperState == "PAUSED") {
    // Do NOT replace mediaLine_ yet. During track transitions Android can emit
    // PAUSE carrying metadata for the NEXT song while the old song is still
    // the active marquee. Keep the pending line separate until the grace
    // period actually expires.
    pendingPauseLine_ = line;
    mediaModeBeforePause_ = mode_;
    mediaPausePending_ = true;
    mediaPauseDeadline_ = millis() + TID_MEDIA_PAUSE_GRACE_MS;
    return;
  }

  mediaLine_ = line;
  pendingPauseLine_ = "";
  mediaPausePending_ = false;
  mediaPauseDeadline_ = 0;
  showStatic(line);
}

void TidRenderer::commitMediaPause() {
  mediaPausePending_ = false;
  mediaPauseDeadline_ = 0;
  pendingPauseLine_ = "";

  // Freeze only: do NOT write "PAUSE" and do NOT alter scrollIndex_,
  // entering_, scrollBuffer_ or the currently visible TID frame.
  // Those values remain intact so PLAY can resume from the exact position.
  mode_ = Mode::MEDIA_PAUSED;
  nextTick_ = 0;
}

void TidRenderer::freezeOnLinkLoss() {
  mediaPausePending_ = false;
  mediaPauseDeadline_ = 0;
  pendingPauseLine_ = "";

  // Save whichever renderer mode was active and then stop update().
  // Nothing is written to TidBus, so the currently visible frame stays put.
  mediaModeBeforePause_ = mode_;
  mode_ = Mode::MEDIA_PAUSED;
  nextTick_ = 0;
}

void TidRenderer::playBootAnimation() {
  mode_ = Mode::BOOT_ANIMATION;
  sourceText_ = "ASTRA ZT";
  mediaPausePending_ = false;
  entering_ = false;
  bootIndex_ = 0;
  nextTick_ = 0;
  bootQueuedAtOkCount_ = bus_.okCount();
  bootWaitingForPhysicalSend_ = false;
  renderBoot();
}

void TidRenderer::update() {
  const unsigned long now = millis();

  if (mediaPausePending_ &&
      static_cast<long>(now - mediaPauseDeadline_) >= 0) {
    commitMediaPause();
  }

  switch (mode_) {
    case Mode::STATIC_TEXT:
    case Mode::MEDIA_PAUSED:
      break;
    case Mode::SCROLL:
      renderScroll();
      break;
    case Mode::BOOT_ANIMATION:
      renderBoot();
      break;
  }
}

void TidRenderer::renderStatic() {
  // Keep the ASTRA ZT signature visually centered in the 10-character TID field.
  // 8 visible characters -> 1 blank at each side: " ASTRA ZT ".
  if (sourceText_ == "ASTRA ZT") {
    bus_.showFrame(" ASTRA ZT ");
    return;
  }

  bus_.showFrame(TextUtils::fitFrame(sourceText_, TID_TEXT_WIDTH));
}

void TidRenderer::renderCircularFrame() {
  if (scrollBuffer_.length() == 0) {
    renderStatic();
    return;
  }

  String frame;
  frame.reserve(TID_TEXT_WIDTH);

  for (size_t i = 0; i < TID_TEXT_WIDTH; ++i) {
    const size_t idx = (scrollIndex_ + i) % scrollBuffer_.length();
    frame += scrollBuffer_[idx];
  }

  bus_.showFrame(TextUtils::fitFrame(frame, TID_TEXT_WIDTH));
  scrollIndex_ = (scrollIndex_ + 1) % scrollBuffer_.length();
}

void TidRenderer::renderScroll() {
  const unsigned long now = millis();
  if (nextTick_ != 0 && static_cast<long>(now - nextTick_) < 0) return;

  if (sourceText_.length() <= TID_TEXT_WIDTH) {
    renderStatic();
    return;
  }

  if (entering_) {
    if (scrollIndex_ + TID_TEXT_WIDTH <= entryBuffer_.length()) {
      const String frame = entryBuffer_.substring(
        scrollIndex_,
        scrollIndex_ + TID_TEXT_WIDTH
      );
      bus_.showFrame(TextUtils::fitFrame(frame, TID_TEXT_WIDTH));
      scrollIndex_++;

      // Once the text is fully established, switch seamlessly to the
      // circular buffer at the equivalent next position.
      if (scrollIndex_ > TID_TEXT_WIDTH) {
        entering_ = false;
        scrollIndex_ = 1 % scrollBuffer_.length();
      }

      nextTick_ = now + TID_SCROLL_INTERVAL_MS;
      return;
    }

    entering_ = false;
    scrollIndex_ = 0;
  }

  renderCircularFrame();
  nextTick_ = now + TID_SCROLL_INTERVAL_MS;
}

void TidRenderer::renderBoot() {
  const unsigned long now = millis();

  // First, wait until the current frame has really crossed the physical TID
  // bus. This is mandatory regardless of the visual speed setting.
  if (bootWaitingForPhysicalSend_) {
    if (bus_.okCount() == bootQueuedAtOkCount_) return;
    bootWaitingForPhysicalSend_ = false;

    // Optional visual pacing. With 0, the next frame is released immediately
    // and the proven TID protocol itself becomes the only speed limiter.
    if (TID_BOOT_INTERVAL_MS > 0) {
      nextTick_ = now + TID_BOOT_INTERVAL_MS;
      return;
    }
  }

  if (TID_BOOT_INTERVAL_MS > 0 && nextTick_ != 0 &&
      static_cast<long>(now - nextTick_) < 0) {
    return;
  }
  nextTick_ = 0;

  if (bootIndex_ < BOOT_FRAME_COUNT) {
    bus_.showFrame(TextUtils::fitFrame(BOOT_FRAMES[bootIndex_], TID_TEXT_WIDTH));
    bootIndex_++;
    bootQueuedAtOkCount_ = bus_.okCount();
    bootWaitingForPhysicalSend_ = true;
    return;
  }

  // ASTRA ZT fits in the 10-character TID field and remains centered/static.
  mode_ = Mode::STATIC_TEXT;
  sourceText_ = "ASTRA ZT";
  renderStatic();
}

String TidRenderer::currentSourceText() const {
  return sourceText_;
}

String TidRenderer::currentModeName() const {
  switch (mode_) {
    case Mode::STATIC_TEXT: return "STATIC";
    case Mode::SCROLL: return "SCROLL";
    case Mode::BOOT_ANIMATION: return "BOOT";
    case Mode::MEDIA_PAUSED: return "PAUSED";
  }
  return "?";
}
