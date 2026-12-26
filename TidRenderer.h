#pragma once
#include <Arduino.h>
#include "TidBus.h"

class TidRenderer {
public:
  explicit TidRenderer(TidBus& bus);

  void begin();
  void update();

  void clear();
  void showStatic(const String& text);
  void showScrolling(const String& text);
  void showMedia(const String& artist, const String& title, const String& state);
  void playBootAnimation();

  // Transport lost: stop animation without changing the current TID frame.
  // Internal scroll position is retained for resume after reconnect.
  void freezeOnLinkLoss();

  String currentSourceText() const;
  String currentModeName() const;

private:
  enum class Mode { STATIC_TEXT, SCROLL, BOOT_ANIMATION, MEDIA_PAUSED };

  TidBus& bus_;
  Mode mode_ = Mode::STATIC_TEXT;

  String sourceText_;
  String scrollBuffer_;
  size_t scrollIndex_ = 0;
  unsigned long nextTick_ = 0;

  bool entering_ = false;
  String entryBuffer_;

  // Media state: used to preserve the marquee across short PAUSE -> PLAY events.
  // mediaLine_: track actually associated with the current marquee.
  // pendingPauseLine_: metadata carried by a PAUSE packet, which may already
  // belong to the next track during Android/MediaSession transitions.
  String mediaLine_;
  String pendingPauseLine_;
  bool mediaPausePending_ = false;
  unsigned long mediaPauseDeadline_ = 0;
  Mode mediaModeBeforePause_ = Mode::STATIC_TEXT;

  size_t bootIndex_ = 0;
  // Boot always waits for a successful physical transmission. An optional
  // TID_BOOT_INTERVAL_MS can then add visual pacing between frames.
  uint32_t bootQueuedAtOkCount_ = 0;
  bool bootWaitingForPhysicalSend_ = false;

  void renderStatic();
  void renderScroll();
  void renderBoot();
  void renderCircularFrame();
  void startCircularScroll(const String& normalizedText, bool preservePosition);
  void commitMediaPause();
};
