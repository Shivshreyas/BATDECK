<div align="center">

<img src="docs/assets/brand.svg" width="76" alt="BATDECK geometric B icon">

# BATDECK

**A compact, personal command center for your PC.**

A DIY touch macro deck powered by the Waveshare ESP32-P4 4.3″ panel — designed to put the controls you use most within reach.

<img alt="Waveshare 4.3 inch" src="https://img.shields.io/badge/Hardware-Waveshare%204.3%22-D3EE8D?style=flat-square&labelColor=192120">
<img alt="800 by 480 display" src="https://img.shields.io/badge/Display-800%C3%97480-D3EE8D?style=flat-square&labelColor=192120">
<img alt="Windows 10/11 host" src="https://img.shields.io/badge/Host-Windows%2010%2F11-9ED0FF?style=flat-square&labelColor=192120">
<img alt="ESP-IDF 6.1 and LVGL 9.6" src="https://img.shields.io/badge/Firmware-ESP--IDF%206.1%20%2F%20LVGL%209.6-D3EE8D?style=flat-square&labelColor=192120">

[Interactive website](https://batdeck-command-center.frizzyember8192.chatgpt.site) · [Website source](website/) · [Features](#what-it-does) · [Hardware](#what-you-need) · [Print the enclosure](#print-the-v3-desk-pod) · [Get started](#get-started) · [Development](#project-layout)

<img src="docs/assets/v3-front.jpg" width="1000" alt="CAD-based render of BATDECK V3 rear stand and slim front frame with the native dashboard on its touchscreen">

<sub>V3 enclosure render from the actual printable CAD mesh. Display graphics are real firmware output with synthetic demonstration data; the underlying display and PCB are simplified envelopes.</sub>
</div>

## What it does

BATDECK takes the original [Tessera](https://github.com/catorendal-a11y/tessera-deck) macro-deck project and adapts it to a smaller desk companion. Its Command Center interface is tuned for a 4.3″ touch display, with a clean monochrome shortcut grid and gesture-first navigation.

| **Command Center** | **Precision Grid** |
|---|---|
| ![Native dashboard](docs/assets/dashboard.png) | ![Native shortcut grid](docs/assets/shortcuts.png) |
| Media controls, PC telemetry, weather, quick launch and output volume. | Twelve configurable shortcuts per page, with consistent theme colors and legible icons. |
| **Audio mixer** | **BATDECK startup** |
| ![Native mixer](docs/assets/mixer.png) | ![Native startup screen](docs/assets/boot.png) |
| Master level, per-app faders and mute controls for supported Windows audio sessions. | A minimal, theme-matched startup screen and matching Windows companion icon. |

<sub>All four screen images are 800×480 captures of the actual LVGL firmware rendered on the native test harness. Names, playback and sensor readings are demonstration values.</sub>

### New in v1.3.2

- Shortcut tiles remain visually unchanged on touch-down and swipe. A confirmed tap still highlights the tile and sends exactly one action.
- Explicit long-press/confirmation feedback and page transitions are unchanged.
- Verified in the LVGL simulator with upward and downward swipes and confirmed taps in both layouts; 50 focused regression tests passed.

### New in v1.3.1

- Consistent full-page vertical slides across the dashboard, shortcut pages and audio mixer, in both directions.
- Keep the outgoing shortcut frame visible when the layout arrives before its page-position message; no intermediate grid flash.
- Preload nearby raster shortcut icons during idle time, with a bounded cache budget and interruptible uploads.
- Verified seven physical page transitions without a reboot or meaningful PSRAM loss, both layout modes in the native simulator, and 39 focused regression tests.

### New in v1.3.0

- Faster, capability-negotiated USB layout transfer with the original paced protocol as a fallback.
- Dirty-region rendering with tear-safe double buffering, instead of repainting the entire display for every detail.
- Full shortcut-page swipe transitions using RGB565 snapshots of the outgoing and incoming layouts; moving controls cannot trigger actions.
- Verified on the Waveshare ESP32-P4 4.3-inch device: 20 consecutive layout switches completed with a median acknowledgement of approximately 37 ms. The earlier System-page comparison was 156 ms before optimization and 42 ms after the USB change.
- See [performance notes](docs/PERFORMANCE.md) for the separate footer and full-page animation tests and their limitations.

### Built for daily use

- **Touch shortcuts:** launch apps, invoke hotkeys, run macros and organize commands across profiles and pages.
- **Media control:** transport buttons, track title, artwork when supplied by Windows, and an animated progress indicator.
- **PC status:** CPU/RAM/GPU readouts from supported host sensors and a compact weather/time strip.
- **Audio control:** quick output level and dedicated mixer, including per-app volume controls where available.
- **Five themes:** Graphite, Ink Blue, Clay Grey, Plum Slate and Lime.
- **Gesture navigation:** swipe between pages or surfaces; swipe down from the top edge of the dashboard for Quick Settings.
- **Desk-friendly idle behavior:** dimming, an ambient clock and a wake gesture path that avoids accidental shortcut activation.
- **Windows companion:** edit shortcut actions, profiles and icon assignments in the local desktop editor, preview firmware screens, and manage the USB host.

## What you need

| Item | Specification |
|---|---|
| Touch panel | **Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3**, SKU 33874 (non-camera variant used for this build) |
| Display | 4.3″ MIPI-DSI touchscreen, 800 × 480 landscape |
| Controller | ESP32-P4 rev 3.x configuration, 32 MB flash, PSRAM |
| PC | Windows 10/11 with USB data connection; the BATDECK-specific build has been tested on Windows |
| Cable | USB-C data cable to the correct board port |
| Optional enclosure | Printed V3 front frame and rigid rear stand, four M2 × 10 mm countersunk screws and optional rubber feet |

> Other ESP32-P4, ESP32-S3 and seven-inch panels use different board configurations. Do not install this Waveshare firmware on them. Linux support originates from Tessera; this BATDECK variant's current hardware and companion have been tested on Windows.

## Print the V3 desk pod

<div align="center">
<img src="docs/assets/v3-exploded.jpg" width="900" alt="Exploded CAD assembly: front frame, display envelope and rigid rear stand">
<br>
<sub>Exploded CAD illustration: slim front frame → touchscreen (inserted from the rear) → rigid rear stand.</sub>
</div>

The final V3 uses a separate slim front frame and an angled rear stand, rather than the earlier friction-fit clips. The printed frame is designed for the 4.3″ panel and the stand supports it at **40°** above the desk. Both USB-C connector regions are relieved.

<div align="center">
<img src="docs/assets/v3-rear.jpg" width="900" alt="Rear three-quarter render showing the 40-degree desk stand, open rear space and two USB-C reliefs">
<br>
<sub>Rear CAD render showing support structure and port reliefs. The connector bodies are illustrative.</sub>
</div>

| Print file | Purpose |
|---|---|
| [Front frame STL](3d%20print%20case/v3/BATDECK-V3-Front-Frame.stl) | Slim frame, printed face down |
| [Rear stand STL](3d%20print%20case/v3/BATDECK-V3-Rear-Stand.stl) | Rigid support, printed with base down |
| [A1 geometry plate (3MF)](3d%20print%20case/v3/BATDECK-V3-A1-Plate.3mf) | Both pieces arranged for slicing, not pre-sliced |
| [Fit-check frame](3d%20print%20case/v3/BATDECK-V3-Fit-Check-Frame.stl) | Small-depth fit sample before a full print |
| [M2 countersunk screw test](3d%20print%20case/v3/BATDECK-V3-M2-CSK-Test.stl) | Verify screw/pilot tolerances |
| [OpenSCAD source](3d%20print%20case/v3/BATDECK-V3.scad) | Editable CAD geometry |

**Suggested starting setup:** PLA, 0.4 mm nozzle, 0.20 mm layers, four walls and 15–20% infill. Slice the stand with appropriate local support under angled features and inspect the layers. The frame is designed to print face down without support.

The V3 enclosure has been physically assembled successfully on the reference build. The screw pilots were tighter than expected, so print the small tolerance coupon first. Never force or heat screws against a populated board or squeeze the screen glass. Adjust the pilot tolerance or reprint if the screw does not start by hand.

See the [printing and assembly guide](3d%20print%20case/v3/README.md) for the exact orientation, ports and retention details.

## Get started

### 1. Windows companion

1. Open the [firmware and companion folder](batdeck-firmware/).
2. Run **Tessera.cmd** (the launcher retains its original filename for compatibility). On first run it creates the Python environment, installs dependencies and opens the BATDECK editor. Python 3.11+ and WebView2 are used by the companion.
3. Connect the supported panel using its USB data port. The editor should report **PC online** when the host and panel have linked.
4. Configure a page of shortcuts and try an ordinary action on the physical deck. Use the preview for testing layout and touch gestures before operating the PC.

The Windows taskbar/tray icon uses the BATDECK keycap mark. If the old icon remains on an already-open editor, close and reopen the editor normally.

### 2. Firmware

This repository stores source, not a generic flashable package. Use the tracked Waveshare board configuration and ESP-IDF 6.1 to build the firmware, then package it with the explicit Waveshare board ID. On an already-running, matching BATDECK panel use the companion's **Panel → Panel firmware and updates → Update (keeps settings)**. The installer verifies the board, protocol, display, app and exact A/B layout before app-only OTA.

**Do not use a generic upstream Tessera release or a raw app image at offset 0x10000 for this board.** BATDECK uses a different A/B partition layout. See [build, verify and update](docs/BUILD-BATDECK.md) for the current board, partition and recovery details.

### 3. Navigate

| Gesture | Behavior |
|---|---|
| Swipe vertically | Move between deck pages or surfaces according to the current view/layout |
| Swipe right from shortcut page | Return to the dashboard in the Classic layout |
| Swipe down from the top edge of the dashboard | Quick Settings |
| Tap or drag a visible control | Run its assigned action or adjust its level |
| Swipe while dimmed or showing the ambient clock | Wake and continue the navigation gesture; lock and control protections still apply |

## Project layout

~~~text
BATDECK/
├── batdeck-firmware/      ESP-IDF firmware, LVGL UI, Windows companion and tests
├── 3d print case/
│   └── v3/               Final printable CAD, 3MF and assembly guide
├── docs/
│   ├── assets/           Native previews and CAD-based renders
│   └── BUILD-BATDECK.md  Board-specific setup and update guidance
└── README.md             This guide
~~~

- [Build, verify and update BATDECK](docs/BUILD-BATDECK.md)
- [BATDECK development notes](DEVELOPMENT_SETUP.md)
- [Original firmware README](batdeck-firmware/README.md) and [protocol documentation](batdeck-firmware/docs/PROTOCOL.md)
- [Upstream verification notes](batdeck-firmware/VERIFICATION.md)

## Project status and credits

This is the personal BATDECK development snapshot. The target Waveshare board has booted and connected successfully after app-only A/B updates; native simulations exercise the dashboard, shortcut themes, mixer, startup and touch behavior. Physical results can depend on the display revision, cable, print tolerances and installed Windows sensor/audio providers.

BATDECK is a customized build of **[Tessera by catorendal-a11y](https://github.com/catorendal-a11y/tessera-deck)**. The original [MIT license](batdeck-firmware/LICENSE) and upstream notices remain intact. Board support libraries and bundled fonts/icons retain their own licenses, including [Lucide](batdeck-firmware/vendor/lucide/LICENSE), [Manrope](batdeck-firmware/main/ui/fonts/Manrope-OFL.txt), [JetBrains Mono](batdeck-firmware/main/ui/fonts/JetBrainsMono-OFL.txt) and [DejaVu](batdeck-firmware/main/ui/fonts/DejaVu-license.txt). Typography: [Manrope](https://fonts.google.com/specimen/Manrope), a SIL Open Font License typeface, is the public-release default. Satoshi was used in earlier BATDECK designs and remains available free for personal and commercial use directly from [Fontshare](https://www.fontshare.com/fonts/satoshi), under its own license. Choose any compatible typeface you are licensed to use.

<sub>Built for the desk, not the cloud. Personal profiles, live runtime data, credentials, device captures and compiled builds are deliberately excluded from this source snapshot.</sub>
