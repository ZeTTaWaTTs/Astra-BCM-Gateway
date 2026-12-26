# TID Bridge ESP V0.3

## Marquee / MediaSession
- TID virtual/real width set to 10 characters.
- Infinite circular marquee while MEDIA state is PLAY.
- Direction: right to left.
- Initial text enters from the right edge.
- Only 3 spaces between the end and beginning of each loop.
- No complete blank-screen gap between cycles.
- Repeated PLAY metadata for the same track does not restart scrolling.
- PAUSE has a 750 ms grace period.
- A quick PAUSE -> PLAY for the same track preserves the current scroll position.
- After a real pause, PLAY resumes from the stored circular position.

## Hardware
- Physical TidBus remains disabled (`TID_PHYSICAL_BUS_ENABLED = 0`) until bench validation.
- BLE + USB command transports remain enabled.
- The upcoming real TidBus implementation can reuse this renderer unchanged.
