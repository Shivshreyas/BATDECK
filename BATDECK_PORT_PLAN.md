# BATDECK firmware port brief

The interactive 800 × 480 design preview is `batdeck-ui-preview.html`. It is a browser prototype, not ESP32 firmware. The Tessera source was cloned into `tessera-reference` for inspection and remains unmodified. `batdeck-firmware` is a separate working copy.

## Current implementation

2026-11-23 preview option: replace Dashboard brightness with Quick Actions
(Screenshot, Show Desktop, Lock PC) and show compact Bangalore weather beside
the digital clock. `batdeck-ui-light-preview.html` now demonstrates this option
with a small partly-cloudy SVG and a clearly labelled sample 26°C reading.
No weather provider is connected and preview quick actions do not run PC
commands. User approval of this option is pending. Firmware candidate still
contains device brightness; do not flash it as though these newer choices
were implemented. No firmware changes/flash in this preview-only turn.

### 2026-11-23 candidate — awaiting one reviewed flash

Implemented the approved Material Grey Dashboard as native view 4, with Home
returning to Dashboard and the current key page labelled Shortcuts. It has a
digital-only clock/date, live bounded media metadata and controls, compact PC
stats, thick device-brightness/master-volume sliders, and a Shortcuts card.
The host advertises/uses `dashboard=1`, adds Dashboard to vertical navigation,
and preserves legacy behavior for panels without that capability.

Status now has one route: the native stats view, with no extra in-content Home
tile. A right swipe and header Back return directly to Dashboard. Status
folder actions are intercepted for dashboard-capable panels so no stale
folder page can reappear. Existing pages and actions remain available.

Brightness reuses the existing local model request and throttled persistence
path. Volume and media use existing Windows control actions. Missing PC/media
readings are shown as unavailable, not sample data. The media backdrop is a
static illustration, not fetched album artwork. The preview is updated with
the same navigation, numeric clock and thick sliders.

Build passes. Seven Dashboard tests, four navigation tests and all 23 cockpit
tests pass. Source diff and preview syntax checks pass. No flash performed;
the user must review this batch before a single flash. Physical navigation,
slider behavior and brightness persistence remain to be checked on hardware.
The dated candidate above supersedes the historical implementation notes below.

Light design exploration: `batdeck-ui-light-preview.html` is a separate
800 × 480 interactive prototype inspired by the user's MaxGramser screenshot.
It starts on a mixed-size Dashboard: media art/play control, clock/date, compact
CPU/RAM/GPU readings, pastel brightness and volume sliders, and a Shortcuts
card leading to the 12-key Home. All existing preview pages receive the light
card treatment. Readings/media are samples; sliders affect only the prototype.
The existing dark preview is preserved. Syntax/local asset checks passed;
visual user review remains pending. No device changes or flash. Brightness
firmware implementation remains deferred to a later session.

Hardware review passed: the user reports everything works as intended after
the latest polish flash. Defer the visible device-brightness slider to a later
session. For future preview exploration, study the screenshot and UI elements
in https://github.com/MaxGramser/homeassistant_espscreen: pale neutral canvas,
white rounded cards, pastel state accents, compact header, large values, and
mixed-size widgets. Preserve BATDECK's functionality and current working
firmware while exploring a preview variant. No new flash requested.

Latest approved polish batch has now been ported and flashed once. Centered
icons and bold embedded labels, vertical non-text page markers, icon-only
44px header controls, direction-aware vertical animations, and mixer content
geometry replace the earlier clipped layout. Mixer swipes may start on card
backgrounds/gaps while sliders/mute buttons are excluded. Mute's unmuted state
no longer reuses Volume Up's image. Build and 27 focused tests pass; esptool
verified the flash and startup reached `Tessera UI running`. User hardware
review remains pending. No further flash without reviewed batch approval.

Preview refinement requested after review: center each key's icon and label;
use Segoe UI Variable Display with 700-weight, 20px labels and bolder headings.
Remove the Audio-only header restriction in the HTML gesture handler. Swipes
from channel backgrounds/gaps now navigate, while range inputs and mute
buttons remain excluded. A swipe up past Audio wraps to Home; down goes to
Apps. JavaScript syntax and extracted forward/reverse cycle checks pass.
Both preview HTML files are synchronized. These refinements are not yet
ported to firmware or flashed. Choose a compatible embedded font when porting
the approved typography; Windows fonts are not automatically available on ESP.

Latest review cycle: user reported clipped horizontal page dots, oversized
text fallback buttons with poor header spacing, Mute sharing Volume Up's
unmuted-state icon, absent vertical swipe animation, and mixer bottom clipping.
The user requires the HTML preview to cover these fixes before firmware work
and one later reviewed flash. `batdeck-ui-preview.html` was rewritten as an
800 × 480 review with Home, sample Macros/Apps, full Status, and a four-channel
Audio mixer. It uses vertical right-edge dots with reserved space, consistent
44 × 44 Back/Home icon controls on every page, an unmistakable crossed-speaker
Mute icon in both states, direction-aware 240 ms vertical page animations,
and mixer tracks sized inside the content rectangle with full mute buttons.
Slides respect reduced motion and mixer gestures start at the header.
Syntax and eleven local PNG assets were checked. Browser visual inspection
was blocked by the browser's local-file URL policy; user visual review is
still required. No firmware code or flash was changed in this review cycle.

Latest batch flashed once after explicit approval: sidebar removed; full-width
keys; header Home on all views and Back on Status/Audio; left swipe opens
Status; vertical swipes cycle existing profile pages and the native Audio
mixer. Future pages join the sequence automatically. Mixer swipes start in
the header so faders retain their normal drag behavior. Page dots are driven
by the host via `AD_PAGE_POS`. Full-colour Icons8 images are cached locally
through Tessera's existing `Assets` pipeline, including separate Play and
Pause state icons. Credits are in `host/assets/ICONS8-CREDITS.md`.
The build, four navigation tests, 23 cockpit tests, and diff check pass.
esptool verified the flash; startup reached `Tessera UI running`, and the
host reconnected on COM3 with no runtime error. Physical UI confirmation is
pending. No more flashes without another batch review and approval.

## Pending combined update — do not flash without user review

Latest approved navigation/design direction (supersedes the previous rail):
remove the sidebar; swipe left opens Status; swipe up/down moves through
Home, Macros, Apps, Audio mixer, and future pages. Header Back returns to the
previous page from Status/Audio, with a visible Home control and page dots.
Mixer navigation gestures start from its header so slider drags remain audio
adjustments. Use flat full-colour Icons8 Color-style icons, neutral cards,
and no neon/glow. The HTML preview now references Icons8 Color images with
attribution. Preview images need internet; final device assets must be
packaged locally, checked for successful loading, and retain required credits.
These latest navigation changes are not yet implemented or flashed.

Candidate built successfully after the latest review. Explicit firmware
`nav` Home/Back messages now queue the host's existing navigation actions;
two regression tests cover returning from an ordinary folder with no rail
shortcut history. All 23 cockpit tests pass. The disconnected overlay shows
BATDECK, the last-synchronized clock, and PC disconnected, covering cached
profiles. Reconnection requests Home once. Full-frame PPA rotation is retried
using the known physical framebuffer size and falls back to CPU on an API
error instead of aborting. Hardware validation and frame-time measurement are
pending the user's approval for one combined flash. Offline auto-dimming is
not implemented in this candidate; it retains existing brightness behavior.

- Fix Status Home and right-swipe navigation together. The existing Keys rail
  event only returns from rail shortcuts, not ordinary folder navigation;
  the native dashboard needs an explicit host Back/Home navigation request.
- Replace cached key pages on disconnect with a dedicated offline screen.
  The firmware persists `/store/layout.json`; deleting a PC profile does not
  by itself invalidate that stored layout. Proposed offline design: BATDECK
  mark, large local clock, compact PC disconnected indicator, auto-dim, and
  automatic return to the approved Home page on reconnection. Clock remains
  based on last PC synchronization; do not imply fresh online data.
- Investigate lag before adding more animation. Current working workaround
  uses CPU rotation with double full-frame rendering, while PPA rotation is
  disabled after observed crashes. Measure draw time and touch response;
  fix buffer allocation and hardware rotation or reduce redraw work. Do not
  promise a particular FPS until measured on the physical board.
- User requested one reviewed batch of changes and explicit notice before
  the next flash. No further flash is authorized until that review.

Material firmware update: dark neutral cards with borders and left-aligned
labels; a full-width native Status dashboard with eleven readings and a Home
tile; 200 ms view transitions; and input-device-level right-swipe Back with
slower-swipe thresholds. Host and firmware stat limits are both eleven. The
Status folder routes to the native dashboard, and Back waits for host context
before showing Home to avoid exposing the old gauge page. Builds and flash
verification passed; 23 cockpit tests passed. Final physical navigation
confirmation is pending. Preview metrics remain illustrative; firmware uses
the PC's actual available readings.

Preview update: `batdeck-ui-preview.html` now shows the approved twelve Home
controls and a Status dashboard without CPU temperature. Status opens with a
220 ms slide/fade; Home returns with the reverse direction. Keys use a subtle
110 ms press scale and 160 ms colour response. Status supports right swipe,
a visible Home tile, and a top-bar Back control. Reduced-motion preference
disables animation. Dashboard values are illustrative. These new page
animations are preview-only and must be measured on the board before porting.

`batdeck-firmware` now selects the Waveshare 4.3 board package, rotates its native 480 × 800 panel to 800 × 480, and shows twelve model slots in a four-column, three-row grid. The host reports the rotated size. The Waveshare BSP is copied locally from Waveshare's component repository; its LVGL and codec version constraints were aligned with Tessera's dependencies. The display adapter is also copied locally with a CPU full-frame rotation workaround. ESP-IDF v6.1.0 built the image successfully on 2026-11-22. It was flashed to the detected revision v3.2 board. The boot log reaches `Tessera UI running`, and the user confirmed the screen displays the UI without black streaks. Touch alignment was confirmed by opening the top-bar settings menu, and the PC serial host returned the correct board ID and 800 × 480 resolution. Slots 13–18 remain in Tessera's model and host editor but are not shown in this compact view.

## What Tessera already provides

- `main/ui/ui.cpp`: LVGL screen construction, keys, Lucide glyphs, uploaded images, gauges, hold confirmation, feedback pulses, page gestures, connection status, agents, mixer, and status screens.
- `main/deck_model.c` and `.h`: up to 18 buttons, touch event queue, page and state model.
- `main/deck_images.cpp`: image and animated image cache.
- `main/main.cpp`: board BSP startup, LVGL task, USB host protocol, rollback behavior.
- `host/editor/app.js`, `host/config_check.py`, and `host/control_api.py`: the editor and protocol assume 18 slots on a 6 × 3 grid.
- `main/Kconfig.projbuild`: the working copy adds a Waveshare 4.3 P4 board choice alongside Guition and CrowPanel 7.

## Milestones and remaining work

1. ESP-IDF 6.1 is installed separately at `C:\esp\v6.1\esp-idf`. Tessera's manifest requires `>=6.1,<6.2`; the existing 6.0.2 environment remains available.
2. A separate BATDECK working copy exists. Keep `tessera-reference` intact.
3. Done: add the Waveshare 4.3 P4 board choice and board ID; initialize ST7701 and GT911; rotate the display and touch to 800 × 480.
4. Done: configure 32 MB flash and a revision 3.x/250 MHz PSRAM profile after detecting the physical chip as revision v3.2.
5. Done (Antigravity): show a 4 × 3 grid with 12 visible slots. Aligned the host web editor (`host/editor/core.js` and CSS) to the 4 × 3 layout (12 visible slots, slots 13–18 hidden to maintain model compatibility).
6. Done (Antigravity): refined card geometry (24px radius), card slot styling, and smooth touch release animations (`LV_EVENT_RELEASED` opacity fade) in firmware.
7. Done (Antigravity): host daemon (`tesserad.py`) communication over COM3 at 921600 baud, native board recognition for `batdeck-p4-waveshare43`, and live real-time synchronization.
8. Done (Antigravity): Windows action execution engine fixes:
   - Volume control: Migrated from synthetic keystroke injection (`SendInput` blocked by Windows UIPI) to native Windows Core Audio (`pycaw` WASAPI endpoint control).
   - Windows Terminal (`wt.exe`): Implemented subprocess shell launch fallback in `platform_windows/processes.py` resolving Windows Store App Execution Alias `WinError 1920`.
   - File Explorer: Targeted `shell:MyComputerFolder` with native vector folder icon to eliminate desktop shell conflict.
   - Serial Image Transfer: Added pacing delay to `host/panel_serial.py` to eliminate CH343 UART FIFO overrun during asset upload.

## Companion-first roadmap

The current priority is the BATDECK companion on Windows. Verify the opening Dashboard, Home key editor, theme persistence, and Firmware Preview in the browser and desktop window. Keep the connected-board workflow reliable across startup and USB reconnects.

The future hosted configurator follows the VIA model. The first milestone is an HTTPS site that connects to a plugged-in deck via Web Serial, reads the current layout, saves a key change, and confirms the change survives a power cycle. Validate Chrome on Windows and macOS before extending direct configuration to icons, brightness, or dashboard widgets. System-wide macros, per-app audio, and PC telemetry remain companion features.

## Feature to-do

- [ ] **Bluetooth keyboard mode.** Pair BATDECK with a computer as a Bluetooth LE keyboard. Verify that play/pause, track navigation, volume, mute, and simple keyboard shortcuts work with the companion closed. Keep per-app audio controls and PC telemetry in the companion.
- [ ] **Stand-alone phone setup.** Open a local setup page from Quick Settings to configure Wi-Fi, city, time zone, and clock format.
- [ ] **Home Assistant controls.** Revisit once a Home Assistant instance is available. Start with a desk light toggle and configurable scenes.

## Flashing and recovery

Flashing will replace the running factory application. Before doing it, preserve a verified full 32 MB flash backup and confirm the factory recovery image and recovery procedure. Use the board's ESP32-P4 programming USB/UART port and identify its COM number in Device Manager; do not guess the port. Activate the matching ESP-IDF 6.1 EIM profile, open the BATDECK firmware project, and use `idf.py -p COMx flash monitor` only after the build, partition table, flash-size setting, and port have been checked. Do not flash Tessera's current Guition/CrowPanel binaries to this Waveshare board.

Espressif's generic P4 command reference: https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32p4/get-started/windows-start-project.html

The complete factory flash backup is recorded in `DEVELOPMENT_SETUP.md`. Flashing was performed only after the user's explicit approval.
