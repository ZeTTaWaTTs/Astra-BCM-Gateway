# V0.4.6 — BLE priority / USB RX lockout

- BLE now has absolute command-input priority.
- While BLE is connected, firmware does not consume or parse USB CDC RX data.
- USB RX remains available as a bench fallback when BLE is disconnected.
- USB processing is byte-budgeted so a noisy host cannot monopolize the main loop.
- Pending/stale USB input is discarded on BLE connect/disconnect transitions.
- STATUS reports `USBRX=LOCKED_BY_BLE`, `READY`, or `OFF`.
- BSS138 driver, TID protocol timings, refresh cadence, renderer, boot pacing and marquee values are unchanged from V0.4.5.
