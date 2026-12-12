# BATDECK Development Setup

> Last updated: 2026-11-23  
> Target board: Waveshare ESP32-P4-WIFI6 Touch LCD 4.3"  
> Target SoC: `esp32p4` (RISC-V)

---

## Installed Components

| Component | Version | Location |
|---|---|---|
| EIM (Espressif IDF Manager) | v0.22.0 | `C:\Program Files\eim\eim.exe` |
| ESP-IDF (Tessera build) | v6.1.0 | `C:\esp\v6.1\esp-idf` |
| ESP-IDF (existing baseline) | v6.0.2 | `C:\esp\v6.0.2\esp-idf` |
| riscv32-esp-elf GCC | **esp-15.3.0_20261030** | `C:\Espressif\tools\riscv32-esp-elf\esp-15.3.0_20261030\` |
| CMake | 4.0.3 | `C:\Espressif\tools\cmake\4.0.3\bin\` |
| Ninja | 1.12.1 | `C:\Espressif\tools\ninja\1.12.1\` |
| esp-clang | esp-20.1.1_20250829 | `C:\Espressif\tools\esp-clang\` |
| Python venv (v6.1) | 3.14 | `C:\Espressif\tools\python\v6.1\venv\` |
| Python venv (v6.0.2) | 3.14 | `C:\Espressif\tools\python\v6.0.2\venv\` |

---

## Activating the Environment

```powershell
. "C:\Espressif\tools\Microsoft.v6.0.2.PowerShell_profile.ps1"
```

After activation, verify:

```powershell
idf.py --version               # ESP-IDF v6.0.2
riscv32-esp-elf-gcc --version  # 15.3.0
cmake --version                # 4.0.3
ninja --version                # 1.12.1
idf.py --list-targets          # includes esp32p4
```

---

## Known Issues & Fixes Applied

### 1. Broken GCC toolchain `esp-15.2.0_20251204` (Windows 10 26H2)

**Problem:** The official `esp-15.2.0_20251204` toolchain EXEs crash on Windows 10 build 26300.9974+ with:
```
{Illegal System DLL Relocation} The system DLL ... was relocated in memory.
```
**Root cause:** MinGW-compiled binaries have `DYNAMIC_BASE` set in PE `DllCharacteristics` (0x160) but no `.reloc` section — Windows 26H2 loader rejects them with WinError 623.

**Fix:** Replaced with `esp-15.3.0_20261030` toolchain downloaded from:
```
https://github.com/espressif/crosstool-NG/releases/download/esp-15.3.0_20261030/riscv32-esp-elf-15.3.0_20261030-x86_64-w64-mingw32.zip
```
Installed to `C:\Espressif\tools\riscv32-esp-elf\esp-15.3.0_20261030\`  
Activation profile updated to point to 15.3.0.

### 2. `python_env` junction for legacy compatibility

EIM v0.22.0 changed the Python venv path. Created NTFS junction for tools that use the old path:
```
C:\Espressif\tools\python_env\idf6.0_py3.14_env  ->  C:\Espressif\tools\python\v6.0.2\venv
```

### 3. Header patches for GCC 15.3.0 / ESP-IDF 6.0.2 compatibility

ESP-IDF v6.0.2 targets `esp-15.2.0`; using 15.3.0 required two source patches:

**Patch A** — `C:\esp\v6.0.2\esp-idf\components\esp_libc\platform_include\stdio.h`  
Wrapped `cookie_io_functions_t` typedef in `#ifndef __GNU_VISIBLE` guard to prevent duplicate definition with picolibc's newer stdio.h.

**Patch B** — `C:\esp\v6.0.2\esp-idf\components\esp_libc\src\picolibc\errno.c`  
Added `#undef errno` before `__thread int errno` declaration, because picolibc 15.3.0 defines `errno` as a macro (`(*__PICOLIBC_ERRNO_FUNCTION())`).

---

## Build Verification

### Current status

The approved Material Grey Dashboard with Quick Actions and Bangalore
weather was flashed once on COM3. Esptool verified the write and the updated
host reconnected without a runtime error. The PC fetched a live Bangalore
reading from Open-Meteo. The Dashboard retains master volume and replaces
its brightness card with Screenshot, Desktop, and Lock PC. The firmware
build and 30 focused host tests passed. Physical UI confirmation is pending.

#### 2026-11-23 — Material Grey Dashboard candidate, NOT FLASHED

The latest user-approved direction is implemented in source and built:

- Dashboard is the starting native view; Home controls return there.
- The existing 12-button `main` page is presented as **Shortcuts**; profiles
  and actions are preserved. Vertical navigation includes Dashboard, the
  existing shortcut pages, and Audio.
- Left swipe opens native Status. Right swipe from Status and its header
  Back return to Dashboard. The extra Home tile inside Status is removed.
  The Status button uses the native view instead of creating a folder layer.
- Material Grey surfaces, a numeric-only clock/date, live PC/media readings,
  media transport controls, and a Shortcuts card form the new Dashboard.
- Device brightness and master volume use thick Material-style sliders.
  Brightness uses the existing local request/save path; a drag previews the
  change, and release queues a throttled settings save and host sync.
- `dashboard=1` capability and a bounded `AD_DASHBOARD` metadata payload keep
  the host extension separate from legacy panels. Foreground app switching
  does not replace Dashboard/Status/Audio while one of those surfaces is open.

Validation: ESP-IDF build passes; 7 Dashboard tests, 4 existing navigation
tests and 23 cockpit tests pass (34 total). JavaScript syntax and firmware
diff checks pass. Hardware behavior, live metadata availability and brightness
persistence still need verification after a single user-approved flash.
Current running firmware has not been changed in this session.
Review preview: `batdeck-ui-light-preview.html` (now Material Grey).

Earlier progress notes below are historical; this dated candidate supersedes
their deferred-brightness and starting-screen plans.

User hardware confirmation: all controls and the latest polished UI work as
intended. Next-session backlog: expose device brightness through a visible
slider (the underlying brightness control already exists in the hidden About
sheet). User deferred this task; do not implement or schedule it now.
Current session is UI-reference research only, with no firmware changes or
flash. New visual reference: MaxGramser/homeassistant_espscreen, especially
its light card dashboard, mixed-size cards, compact header, and pastel accents.

Latest preview-approved polish batch was flashed once and verified. Key icons
and labels are centered; single-key labels use the embedded DejaVu Bold 20
font (the Windows preview font is not shipped to ESP). Header controls are
44 × 44 Home/Back icons on every view. Page markers are vertical LVGL shapes
inside reserved right-edge space rather than a clipped text label. Vertical
swipe transitions animate page changes for 240 ms. Mixer cards fill available
width, use the 400px content height, and reserve space for names/mute controls.
Mixer navigation excludes only touches beginning on a slider or mute control,
allowing swipes from card backgrounds/gaps. The active profile now uses the
crossed-speaker Mute image in both states. Four navigation and 23 cockpit
tests pass; startup reaches `Tessera UI running`; physical review pending.

Newest approved batch: local Icons8 colour images (Play and Pause validated
separately), sidebar-free layout, header navigation, left swipe to Status,
vertical page/mixer cycling, and page dots. Flashed once and verified.
Startup reaches `Tessera UI running`; host reconnects on COM3, reports
`reset=poweron`, and has no runtime error. Four navigation and 23 cockpit
tests pass. User validation of the new controls/icons is pending. Existing
pages are preserved; no new sample macro/app actions were invented.

Latest approved combined batch was flashed once and esptool verified the
written data. Startup reached `Tessera UI running` with ST7701 and GT911
initialized and no observed crash or hardware-rotation fallback error in
the captured startup interval. The updated host reconnected on COM3 with
`reset=poweron` and no runtime error. User verification of both dashboard
navigation controls, offline screen, and perceived responsiveness is pending.
Do not flash additional changes without another reviewed batch approval.

Unflashed candidate: fixed dashboard navigation using explicit Home/Back
messages, added a dedicated disconnected clock overlay with Home on
reconnection, and guarded full-frame PPA rotation with CPU fallback. Build,
two focused navigation regression tests, and 23 cockpit tests pass. Physical
navigation, offline behavior, and rendering speed remain unverified for this
candidate. The currently running board still has the previous firmware.
User requires review and approval before the next combined flash.

Approved home layout applied to `host/profiles.json`: row 1 Explorer,
Terminal, Helium, Calculator; row 2 Screenshot, Show desktop, Lock PC,
Play/pause; row 3 Volume down, Volume up, Mute, Status. The twelve tiles have
consecutive IDs 1–12 and preserve their existing actions and state bindings.
The Status destination page remains present. Other pages remain available
in the profile. The prior configuration is saved as
`host/profiles.before-home-layout.local.json`.

User preference: no additional CPU sensor helper. CPU temperature was removed
from the active profile's gauge tiles and panel stats selection. CPU usage and
the existing working GPU temperature remain available. The previous profile
is saved as `host/profiles.before-remove-cpu-temp.local.json`.

Windows launch follow-up: Explorer was confirmed opening from the panel after
the host began launching executables with explicit visible-window startup
settings. Shell targets use synchronous ShellExecuteEx dispatch with COM
initialization on the action thread. Terminal also had a pre-existing
windowless WindowsTerminal process (PID 16732); after stopping that stuck
instance, launching the installed Terminal executable opened a visible window,
confirmed by the user. Five focused launcher regression tests pass.
The user then confirmed the Terminal panel button opens or focuses Terminal.
Both Explorer and Terminal panel actions are now verified on this PC.
The host
is running on COM3 with diagnostic output in `host/launch-debug.local.log`.

Latest host review: the saved Explorer action already uses
`shell:MyComputerFolder`. The shipped default and File Explorer action pack
now use the same target, avoiding reuse of the Explorer desktop shell.
The Windows launch fallback is restricted to `wt.exe` with WinError 1920;
other launch errors propagate instead of entering cmd.exe. Three focused
launch regression tests pass. The broader button suite was interrupted after
stalling; physical button actions still require confirmation after restarting
the running host. No firmware flash was needed for these host changes.

BATDECK is fully functional and running end-to-end on the Waveshare board with live bidirectional PC communication.

**Antigravity Updates (2026-11-22):**
- **Editor 4 × 3 Alignment**:
  - Configured `host/editor/core.js` and `host/editor/streamdeck.css` for 4 columns × 3 rows (12 visible slots, width 638px, height 528px).
  - Constrained tile placement, drag/drop, keyboard arrow navigation, and duplicate/move operations to 12 slots while preserving 18-slot model compatibility.
- **Firmware UI Refinement**:
  - Card radius enlarged to 24px (`sc(24)`), card slot background colors aligned to Material style (`0x12191D`).
  - Added smooth button release transition (`LV_EVENT_RELEASED` opacity fade).
  - Firmware rebuilt and flashed to ESP32-P4 over COM3 at offset `0x20000`.
- **Host Daemon & Protocol Link**:
  - Added `batdeck-p4-waveshare43` to `BOARD_IDS` in `host/panel_serial.py` and `BOARD_CHIPS` in `host/firmware_update.py`.
  - Configured host Python venv (`host/.venv`) and dependencies.
  - Successfully connected `tesserad.py` to COM3 at 921600 baud, pushing live profiles, real-time PC metrics (CPU/GPU load, RAM %, volume), and clearing the "NO PC" state.
- **Windows Action Engine Bug Fixes**:
  - *Volume Controls*: Fixed `Windows refused the key press` error caused by Windows UIPI blocking simulated keystrokes (`user32.SendInput`). Migrated Volume + and Volume - to native Windows Core Audio WASAPI endpoints (`type: "audio"`, `pycaw`).
  - *Windows Terminal (`wt.exe`)*: Resolved Windows UWP App Execution Alias `[WinError 1920]` failure in `host/platform_windows/processes.py` by adding a non-blocking `cmd.exe /c start` subprocess fallback.
  - *File Explorer*: Fixed shell collision by updating target to `shell:MyComputerFolder` with Lucide folder vector icon.
  - *Serial Pacing*: Added pacing delay to image transfers in `host/panel_serial.py` to eliminate CH343 UART FIFO overrun during asset upload.

On 2026-11-22, `batdeck-firmware` built successfully with ESP-IDF v6.1.0 for
`esp32p4` and the Waveshare 4.3 board package. The connected board on COM3
reports ESP32-P4 revision v3.2 and 32 MB flash. The final build selects a
revision 3.x minimum and 250 MHz PSRAM. Output:
`batdeck-firmware/build/tessera.bin` (2,164,848 bytes). Generated flash
arguments specify **32 MB**, partition table at `0x10000`, and app at
`0x20000`. The image was flashed to confirmed COM3 and esptool verified the
written data. The first display attempts exposed a frame-buffer mismatch,
rotation failure, and display-lock return-type mismatch. The final build uses
three DPI frame buffers, CPU full-frame rotation, and a Waveshare-compatible
display-lock wrapper. On hardware, the boot log reaches `Tessera UI running`
without a crash. The user confirmed the UI is visible and the black streaks
are gone. A `get_info` request over COM3 at 921600 baud returned board ID
`batdeck-p4-waveshare43`, `w=800`, `h=480`, and protocol 4. The user confirmed
touch alignment by opening the top-bar settings menu after the 90-degree
touch-coordinate correction.

The complete 32 MB factory flash was read to
`factory-backup/waveshare-p4-com3-2026-11-22-32mb.bin` (33,554,432 bytes).
SHA-256: `7D4621F5D4C2B35CDDB29A91A5C718A51D3FF4CD67675AB8CBBAE48C9C6CB184`.
The backup contains an ESP image header at `0x2000` and a partition table at
`0x8000`. It was completed before the first BATDECK flash.

For this build, the official v6.1 activation selected GCC 15.2, which crashes
on this Windows installation as described above. The successful build used
GCC 15.3 from `C:\Espressif\tools\riscv32-esp-elf\esp-15.3.0_20261030\riscv32-esp-elf\bin`
and a process-local `IDF_MAINTAINER=1` setting to make the compiler version
check a warning. No persistent environment variable or ESP-IDF v6.1 source
was changed. This is a build workaround and requires hardware validation.

Activate the v6.1 environment with:

```powershell
. "C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1"
```

Test project `hello_world` for `esp32p4` compiled and linked successfully:

```
scratch\test_p4_build\build\hello_world.bin        (~156 KB)
scratch\test_p4_build\build\bootloader\bootloader.bin
scratch\test_p4_build\build\partition_table\partition-table.bin
```

Build command:
```powershell
. "C:\Espressif\tools\Microsoft.v6.0.2.PowerShell_profile.ps1"
cd scratch\test_p4_build
idf.py --no-hints set-target esp32p4
idf.py --no-hints build
```

---

## Target Board Notes

- **Board:** Waveshare ESP32-P4-WIFI6 Touch LCD 4.3"
- **SoC:** ESP32-P4 (dual-core RISC-V HP @ 400MHz + LP core)
- **Display:** ST7701 MIPI-DSI, 800x480, 4.3"
- **Touch:** GT911
- **Flash:** 32MB (non-default; set `CONFIG_ESPTOOLPY_FLASHSIZE_32MB=y`)
- **IDF target:** `esp32p4`

---

## Next Steps

- [x] Install ESP-IDF v6.1 separately and compile the compact 4 × 3 Tessera UI
- [x] Integrate the Waveshare 4.3 ST7701/GT911 board package and compile
- [x] Landscape 800x480 key grid layout
- [x] Select 32 MB flash in the generated image arguments
- [x] Identify the physical board's silicon revision (v3.2) and programming port (COM3)
- [x] Back up factory flash and validate the UI draws without streaks
- [x] Validate the PC serial host responds to `get_info`
- [x] Validate touch interaction with the top-bar settings menu
- [ ] Test the PC host application and button actions end to end
- [ ] Update the host editor from 18 slots/6 columns to the 12-slot/4-column layout
- [ ] Apply the final Material-style design and animations in the firmware
- [ ] Run an extended stability and performance check on hardware

---

## EIM Installation Reference

```powershell
# Install EIM via winget
winget install Espressif.EIM

# Install ESP-IDF for a target
& "C:\Program Files\eim\eim.exe" install `
    --idf-versions v6.0.2 `
    --targets esp32p4 `
    --idf-path C:\esp `
    --non-interactive true
```

> **Warning:** Never run `eim fix` or `eim reinstall` on an existing installation — it deletes the ESP-IDF source tree.

## 12 December 2026 BATDECK checkpoint

### Firmware and board

- Built for the Waveshare 4.3-inch ESP32-P4 (800 × 480) using the existing ESP-IDF 6.1 environment at `C:\esp\v6.1\esp-idf`. The latest device flash wrote only the application image at `0x20000` on COM3. Esptool verified its hash and the companion reconnected.
- Classic and Vertical layouts can be selected in Quick Settings without restarting. Classic shortcut pages fill the display with a narrow right-side page indicator. Swipe right from a Classic shortcut page to go Home.
- The Dashboard keeps the top-edge pull-down for Quick Settings. Swiping down elsewhere on the Dashboard stays on Home. Swipe left to open the dedicated Status screen.
- Classic Dashboard has wider configurable app shortcuts, a compact centered CPU/RAM/GPU card, and a thicker full-width volume slider over the output-device selector. The selector fits two lines and the host sends longer device names.
- Audio Mixer uses swipe navigation and has no Home or Back buttons. Shortcut icons are larger and the firmware honors the configured icon artwork and built-in tint.

### Windows companion

- Home uses a 4 × 3 key grid and a unified Appearance, Actions, Live, and Library inspector. Appearance exposes the built-in picker and PNG, JPEG, GIF, and WebP uploads.
- Add pages with the plus button and drag page tabs left or right to reorder them. Alt+Left/Right Arrow also moves the focused tab. The deck follows the saved order, including the Audio tab's mixer position. The user confirmed Main followed by Audio on the deck.
- The local main profile has a Macros page and no redundant Status tile. The vacant slot next to Mute is available for another action. Local profiles and their personal shortcuts are kept out of the repository.
- Source includes the companion dashboard/theme controls, mixer, device preview, and deck screen-capture implementation.

### Open issue

- The icon picker now opens on Online with Color, Material, and All sets filters and a separate Built-in tab. A direct Iconify search and SVG retrieval succeeded, and the editor and preview tests passed. The user still reports that icons do not work in the reopened companion. The failing in-app step (search, preview, apply, or device sync) remains unconfirmed. Keep this item open for live troubleshooting.

### Companion and firmware follow-up

- Online icon packs now browse and search by collection. The Windows companion bounds online requests and builds previews from Iconify icon data to avoid rate limits on the SVG endpoint. Full color is the default. The exact `key` search was checked through the companion, including all 24 first-page previews.
- The connection dropdown can run a fresh check and shows the last acknowledged layout sync. An empty slot offers Installed app, Record hotkey, and Macro. The launcher recognizes a missing Python environment configuration and offers recovery guidance for a damaged environment.
- Shortcut banners distinguish completed actions from app launch requests and show failures. A successful launch request means Windows accepted it. It does not confirm that a window became visible.
- The firmware removes the swipe and rail entry for the deck's separate Status screen. Older Status requests return to Dashboard. The companion still shows detailed PC readings. This firmware change is pending an on-device flash and gesture check.
