# Build, verify and update BATDECK

[← Back to BATDECK](../README.md)

## Reference hardware and software

- Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 (SKU 33874), 800×480 landscape.
- ESP32-P4 rev 3.x, 32 MB flash, 32 MB PSRAM (the reference build uses the 250 MHz profile).
- ESP-IDF 6.1; the working Windows build uses RISC-V GCC 15.3 with the existing compatible toolchain.
- LVGL 9.6, Python 3.11+ for the Windows host.

The tracked `batdeck-firmware/sdkconfig` selects the Waveshare board and compact twelve-key UI. It is intentionally not the stock seven-inch Tessera configuration. Do not reset or blindly regenerate it on an existing checkout. The older development setup notes are historical and describe a toolchain workaround specific to the reference PC.

## Build from source

Use an activated ESP-IDF 6.1 shell and verify that the expected compiler runs:

~~~powershell
idf.py --version
riscv32-esp-elf-gcc --version
cd batdeck-firmware
idf.py build
~~~

Check the configuration before building:

~~~text
CONFIG_TESSERA_BOARD_P4_WAVESHARE43=y
CONFIG_TESSERA_UI_COMPACT_12=y
CONFIG_TESSERA_BOARD_ID="batdeck-p4-waveshare43"
~~~

The ESP32-P4 target, revision, flash size and PSRAM settings must match your board. If creating a new configuration from scratch, select the correct board and memory/revision profile using ESP-IDF's menuconfig and review the resulting configuration. The committed configuration is the reference for this project.

Build output stays in `build/` and is excluded from Git. Confirm the generated application is an ESP32-P4 image of an appropriate size, with a valid checksum and validation hash. ESP-IDF's build also checks whether the application fits the configured partition.

~~~powershell
python -m esptool --chip esp32p4 image-info build/tessera.bin
~~~

## Existing BATDECK panel: app-only update

The reference device uses an A/B layout with two application slots. Inspect the tracked [partitions.csv](../batdeck-firmware/partitions.csv) and your generated `build/flasher_args.json` instead of guessing offsets.

| Region | Reference offset |
|---|---:|
| Partition table | 0x10000 |
| OTA app 0 | 0x20000 |
| OTA app 1 | 0x620000 |
| App slot size | 0x600000 (6 MiB) |

**Important:** Keep the previous verified firmware as a recovery source. Never write a raw application image to 0x10000; that is the partition table on this layout. Never erase the entire flash for an ordinary update. Do not use an upstream updater or release package unless it explicitly identifies this BATDECK Waveshare board and understands the A/B layout.

Create the board-specific verified firmware package from the built images:

~~~powershell
host\.venv\Scripts\python.exe tools\package_firmware.py build dist --board batdeck-p4-waveshare43
~~~

The command produces **tessera-firmware-batdeck-p4-waveshare43-1.2.5.zip** (version comes from the source) and a SHA-256 sidecar. Keep the package in the ignored dist directory, not in Git.

On a running, matching BATDECK panel, open **Panel → Panel firmware and updates** in the Windows companion. Choose the local verified BATDECK package and **Update (keeps settings)**, then install. The Waveshare guard refuses the generic Full install/raw USB path and checks the exact 32 MB A/B geometry, application location, board ID, protocol 4, OTA capability and 800×480 display; the serial target is checked again before writing.

The app-only OTA transport has been tested on the reference hardware. Its developer safety workflow is:

1. Confirm the physical USB device and the firmware handshake: board ID `batdeck-p4-waveshare43`, supported protocol and OTA capability, 800×480 display.
2. Build and verify the app image (correct target, size, SHA-256, checksum). Compare the current partition table and bootloader to the saved working versions.
3. Save the previous app and relevant profiles/settings. Stop only the BATDECK host so it releases the serial port; do not run two hosts on one port.
4. Transfer **only** the verified application image through the OTA protocol. The panel writes its inactive slot and acknowledges the checksum before booting.
5. Verify the new boot identity, clean reset, stable uptime, PSRAM/display/touch initialization and host reconnection. Leave the previous application slot intact. Restore the host on every exit path.

The editor's matching-package validation and refusal paths are exercised by targeted automated tests; the reference hardware was updated using the same app-only serial transport. A new or blank panel requires a separate, board-specific provisioning workflow with the bootloader, partition table and initial application matched to the build. Review the generated flash arguments and the exact chip/board before provisioning. Back up an existing working device first; never apply the blank-device flow to a provisioned panel casually.

## Windows host

From the firmware directory, run `Tessera.cmd`. The host is the sole owner of the USB serial link; the editor communicates locally through the companion.

The launcher and protocol symbols may retain Tessera names for compatibility. The visible application and startup screen are BATDECK. Upstream documentation is useful for architecture and features, but upstream firmware builds/updates are not interchangeable with this Waveshare-specific build.

## Test and preview

~~~powershell
host\.venv\Scripts\python.exe -m unittest discover -s tests
cmake --build build/native --target render_screens
~~~

The native renderer requires an appropriate **host** C/C++ compiler and a configured native-build directory with LVGL dependencies. It does not run on the ESP32 compiler. In the Windows editor use Firmware preview to see the UI and test gestures with sample values without triggering PC shortcuts.

The native preview images in this repository use demo values; the CAD renders depict the actual printable V3 mesh, with simplified display/board envelopes.

Keep `host/profiles.json`, imported assets, credentials, runtime logs/state, build outputs, firmware binaries and personal captures outside the Git snapshot.
