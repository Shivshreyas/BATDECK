# BATDECK performance notes

Target: Waveshare ESP32-P4 4.3-inch, 800 x 480 RGB565, ESP-IDF 6.1, LVGL 9.6, Windows companion. Results are measurements from one development device, not a universal FPS guarantee.

| Test | Result |
| --- | --- |
| System layout acknowledgement, 1.2.5 to 1.2.6 | median 156 ms to 42 ms |
| Macros layout acknowledgement, 1.2.5 to 1.2.6 | median 35 ms to 11 ms |
| Isolated page-footer animation, 1.2.6 to 1.2.7 | median 4 to 13 redraws; slowest-frame median 67 ms to 17 ms |
| Full-page snapshot slide, 1.3.0 (12 page-position transitions) | median 8 redraws per 400 ms observation window; slowest-frame median 65 ms |
| Actual 20-switch stress test, 1.3.0 | median layout acknowledgement 37.2 ms, no detected host disconnect |

The footer and full-page measurements are different workloads. A 220 ms full-page animation moves far more pixels than a footer-only animation; the redraw count includes settling frames, and is not a measured display FPS. The snapshot slide preserves live controls underneath, guards against touches on moving tiles, and frees both snapshots after completion. If a snapshot cannot be allocated, navigation falls back to the lightweight footer effect. The hardware test preserved the same boot identity across 12 slide transitions and the device returned to its approximately 28.7 MB free PSRAM baseline.

The protocol advertises cfgAck on compatible boards. The host sends offset-checked 768-byte blocks and waits for cumulative acknowledgements, then commits the complete layout. Older firmware uses the existing 380-byte paced path. The fast path falls back to that older protocol on an acknowledgement error.

This is a source release. The public font default remains open-licensed Manrope. Build matching firmware for your board following the project documentation; use app-only OTA for the Waveshare 4.3-inch target and keep the previous slot available for rollback.


## v1.3.1: consistent slides and icon stability

The same 220 ms RGB565 transition now covers dashboard, shortcut pages and audio mixer. The compositor captures the outgoing view before hiding it and the incoming mixer/dashboard after refreshing their controls. During a swipe, the outgoing frame can remain visible for up to 180 ms if the layout arrives before its page position; the animation overlay prevents accidental taps while the frame is held. The host also prefetches nearby existing image IDs during idle time, with a budget of at most 1 MiB or one quarter of the image cache, and yields for interactive jobs.

- Native LVGL verification: seven full-content moves in each of the classic and vertical layouts, in both directions, and a simulated physical swipe with intentionally delayed page-position packets in each layout. All passed.
- Device verification: seven view/page transitions on the Waveshare 4.3-inch device running 1.3.1; each reported its expected view, rendered 8–9 updates during a 550 ms observation window, and retained the same boot identity. Free PSRAM delta across the test was -16 bytes. This is not a display FPS measurement.
- 39 focused tests covering the slide contract, adjacent image prefetch, deferred assets, image cache, swipe sync and layout transport passed. The image cache change reduces cold-icon placeholder flashes; it does not imply that every custom image is always cached.


## v1.3.2: tap-only shortcut feedback

Removed the shortcut tile's default pressed styling and unconditional release fade. The existing acknowledged-action flash remains the feedback for accepted taps and configured hold actions. A simulated 160 ms contact followed by either upward or downward swipe leaves the pressed tile unchanged and emits no key event; a deliberate tap emits exactly one event and lights its tile. Verified in both layouts; the seven-transition and delayed-packet slide checks still pass. The 50 focused regressions include press races and layout transport.
