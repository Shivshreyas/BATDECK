# BATDECK v1.3.0 performance notes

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
