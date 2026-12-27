"""Firmware packages and USB installation for the Tessera panel.

A package is a zip with the ESP-IDF images and a manifest that names the board, the chip, the
version, the host protocol and the SHA-256 of every image. Installing verifies all of that before a
single byte is written, writes only what is needed (the application image by default, so settings
stored on the panel survive) and reports progress.

A panel that reports "ota":1 in its handshake receives the application over its own USB line protocol
into the idle A/B slot; it verifies the image, boots it and goes back to the previous slot if the new
firmware never confirms itself. Everything else uses esptool through the chip's ROM bootloader, which
stays available however the flash ends up, so a failed update can always be retried.
"""
from __future__ import annotations

import contextlib
import hashlib
import json
import re
import subprocess
from process_flags import NO_WINDOW
import time
import sys
import tempfile
import threading
import zipfile
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

FORMAT = 1
BOARD_ID = 'tessera-p4'  # the default board of build_package
CHIP = 'esp32p4'
BOARD_CHIPS = {'tessera-p4': 'esp32p4', 'tessera-p4-crowpanel7': 'esp32p4', 'tessera-s3-ws7': 'esp32s3', 'tessera-s3-8048s070': 'esp32s3', 'batdeck-p4-waveshare43': 'esp32p4'}
MANIFEST = 'manifest.json'
APP_OFFSET = 0x10000  # original Tessera board packaging
WAVESHARE_BOARD = 'batdeck-p4-waveshare43'
WAVESHARE_APP_OFFSET = 0x20000
WAVESHARE_SLOT_SIZE = 0x600000
WAVESHARE_OTA_ONLY = ('BATDECK Waveshare 4.3 requires a verified app-only OTA update. '
                      'Generic Full install/raw USB flashing is disabled to protect its partition table and user data. '
                      'Use Update with the matching running BATDECK firmware and USB cable.')
OTADATA_NAME = 'ota_data_initial.bin'  # written with the app by esptool so the bootloader starts ota_0 again
MAX_IMAGE_BYTES = 8 * 1024 * 1024
PROGRESS = re.compile(r'(\d+(?:\.\d+)?)\s*%')
OUTPUT_TAIL = 400
ESPTOOL_TIMEOUT = 300  # seconds; a full write takes about one minute


class PackageError(ValueError):
    """The package is damaged, for another board or not supported by this host."""


class InstallError(RuntimeError):
    pass


@dataclass(frozen=True)
class Image:
    offset: int
    name: str
    data: bytes


@dataclass(frozen=True)
class Package:
    path: Path
    version: str
    protocol: int
    flash: dict
    images: tuple[Image, ...]
    needs_full: bool = False  # A/B layout: a panel without it ("ota" missing) must get the full install once
    board: str = BOARD_ID
    chip: str = CHIP

    @property
    def app(self) -> Image:
        offset = WAVESHARE_APP_OFFSET if self.board == WAVESHARE_BOARD else APP_OFFSET
        return next(image for image in self.images if image.offset == offset)

    @property
    def otadata(self) -> Image | None:
        return next((image for image in self.images if image.name == OTADATA_NAME), None)


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def package_name(board: str, version: str) -> str:
    """tessera-firmware-<version>.zip for the P4 (as always), tessera-firmware-<board>-<version>.zip for the others."""
    return f'tessera-firmware-{version}.zip' if board == BOARD_ID else f'tessera-firmware-{board}-{version}.zip'


def app_slot_size(table: bytes) -> int | None:
    """Size of the application slot (factory or ota_0) in a binary ESP-IDF partition table; None if unreadable."""
    for start in range(0, len(table) - 31, 32):
        entry = table[start:start + 32]
        if entry[:2] != b'\xaa\x50':
            break
        if entry[2] == 0 and entry[3] in (0, 0x10):  # type app, subtype factory or ota_0
            return int.from_bytes(entry[8:12], 'little')
    return None


def validate_waveshare_images(images, flash, needs_full):
    """Only accept the exact installed 32MB A/B partition layout; never treat its
    partition-table at 0x10000 as an app. Other board formats are unchanged."""
    by_offset = {image.offset: image for image in images}
    if len(by_offset) != len(images) or flash.get('flash_size') != '32MB' or not needs_full:
        raise PackageError('BATDECK Waveshare 4.3 requires its 32MB A/B firmware package')
    table_image = by_offset.get(0x10000)
    ota_data = by_offset.get(0x15000)
    application = by_offset.get(WAVESHARE_APP_OFFSET)
    if (not table_image or table_image.name != 'partition-table.bin' or
            not ota_data or ota_data.name != OTADATA_NAME or len(ota_data.data) != 0x2000):
        raise PackageError('BATDECK package has missing or misplaced partition metadata')
    table = table_image.data
    expected = ((1, 2, 0x11000, 0x4000, b'nvs'),
                (1, 0, 0x15000, 0x2000, b'otadata'),
                (1, 1, 0x17000, 0x1000, b'phy_init'),
                (0, 0x10, WAVESHARE_APP_OFFSET, WAVESHARE_SLOT_SIZE, b'ota_0'),
                (0, 0x11, 0x620000, WAVESHARE_SLOT_SIZE, b'ota_1'),
                (1, 0x82, 0xc20000, 0x3f0000, b'storage'))
    entries = []
    for start in range(0, len(table) - 31, 32):
        entry = table[start:start + 32]
        if entry[:2] != b'\xaa\x50':
            break
        entries.append((entry[2], entry[3], int.from_bytes(entry[4:8], 'little'),
                        int.from_bytes(entry[8:12], 'little'), entry[12:28].split(b'\0', 1)[0]))
    end = len(expected) * 32
    if (tuple(entries) != expected or table[end:end + 16] != b'\xeb\xeb' + b'\xff' * 14
            or table[end + 16:end + 32] != hashlib.md5(table[:end]).digest()):
        raise PackageError('BATDECK partition table does not match the installed A/B layout or checksum')
    # ESP image header magic and extended header chip ID (0x12 = ESP32-P4).
    # The panel's OTA backend validates the complete application before selecting it.
    if (not application or application.name != 'tessera.bin' or not (24 <= len(application.data) <= WAVESHARE_SLOT_SIZE)
            or application.data[0] != 0xe9 or application.data[12:14] != b'\x12\x00'):
        raise PackageError('BATDECK package is missing a valid ESP32-P4 application at 0x20000')
    return application


def waveshare_ota_ready(info):
    return (isinstance(info, dict) and info.get('boardId') == WAVESHARE_BOARD
            and type(info.get('protocol')) is int and info['protocol'] == 4
            and type(info.get('ota')) is int and info['ota'] == 1
            and info.get('w') == 800 and info.get('h') == 480 and not info.get('protocolUnknown'))


def build_package(build_dir: Path, out_dir: Path, version: str, protocol: int,
                  board: str = BOARD_ID, chip: str = CHIP) -> Path:
    """Zip the images listed in the ESP-IDF build's flasher_args.json together with a manifest."""
    if BOARD_CHIPS.get(board) != chip:
        raise PackageError(f'{board!r} is not a known board for chip {chip!r}')
    build_dir, out_dir = Path(build_dir), Path(out_dir)
    args = json.loads((build_dir / 'flasher_args.json').read_text(encoding='utf-8'))
    files = []
    blobs = {}
    for offset, relative in sorted(args['flash_files'].items(), key=lambda item: int(item[0], 16)):
        data = (build_dir / relative).read_bytes()
        name = Path(relative).name
        blobs[name] = data
        files.append({'offset': offset, 'file': name, 'sha256': sha256(data)})
    # Every image the build flashes goes in, ota_data_initial.bin included. Its presence marks the A/B partition
    # table, which a panel still on the old single-slot table only gets from a full install.
    manifest = {'format': FORMAT, 'board': board, 'chip': chip, 'version': version, 'protocol': protocol,
                'flash': {key: args['flash_settings'][key] for key in ('flash_mode', 'flash_size', 'flash_freq')},
                'files': files, 'needs_full': OTADATA_NAME in blobs}
    if board == WAVESHARE_BOARD:
        if protocol != 4:
            raise PackageError('BATDECK Waveshare 4.3 packages must use protocol 4')
        validate_waveshare_images(tuple(Image(int(f['offset'], 16), f['file'], blobs[f['file']]) for f in files),
                                  manifest['flash'], manifest['needs_full'])
    out_dir.mkdir(parents=True, exist_ok=True)
    target = out_dir / package_name(board, version)
    with zipfile.ZipFile(target, 'w', zipfile.ZIP_DEFLATED) as archive:
        archive.writestr(MANIFEST, json.dumps(manifest, indent=2) + '\n')
        for name, data in blobs.items():
            archive.writestr(name, data)
    (out_dir / (target.name + '.sha256')).write_text(f'{sha256(target.read_bytes())}  {target.name}\n')
    return target


def load_package(path: Path, supported_protocols: tuple[int, ...]) -> Package:
    """Read and fully verify a package; raises PackageError with a plain explanation."""
    path = Path(path)
    try:
        archive = zipfile.ZipFile(path)
    except (OSError, zipfile.BadZipFile) as exc:
        raise PackageError(f'{path.name} is not a firmware package: {exc}') from exc
    with archive:
        try:
            manifest = json.loads(archive.read(MANIFEST))
        except Exception as exc:  # zipfile raises BadZipFile, zlib.error, NotImplementedError and more
            raise PackageError('The package has no readable manifest.json') from exc
        if not isinstance(manifest, dict) or manifest.get('format') != FORMAT:
            raise PackageError('The package format is not supported by this version of Tessera')
        board, chip = manifest.get('board'), manifest.get('chip')
        if not isinstance(board, str) or BOARD_CHIPS.get(board) != chip:
            raise PackageError(f'The package is for {board!r}, not for a Tessera panel')
        protocol = manifest.get('protocol')
        if type(protocol) is not int or protocol not in supported_protocols:
            raise PackageError(f'The firmware speaks protocol {protocol!r}, this host supports '
                               f'{supported_protocols[0]}-{supported_protocols[-1]}. Update Tessera first.')
        version = manifest.get('version')
        flash = manifest.get('flash')
        if (not isinstance(version, str) or not version or not isinstance(flash, dict)
                or any(not isinstance(flash.get(key), str) for key in ('flash_mode', 'flash_size', 'flash_freq'))
                or not isinstance(manifest.get('files', []), list)):
            raise PackageError('The manifest is incomplete')
        images = []
        for entry in manifest.get('files', []):
            try:
                offset, name, expected = int(entry['offset'], 16), entry['file'], entry['sha256']
            except (KeyError, TypeError, ValueError) as exc:
                raise PackageError('The manifest lists an unreadable file') from exc
            if not isinstance(name, str) or Path(name).name != name or name == MANIFEST:
                raise PackageError(f'Unsafe file name in the package: {name!r}')
            try:
                info = archive.getinfo(name)
            except KeyError as exc:
                raise PackageError(f'{name} is listed but missing from the package') from exc
            if info.file_size > MAX_IMAGE_BYTES:
                raise PackageError(f'{name} is larger than {MAX_IMAGE_BYTES // 1024 // 1024} MiB')
            try:
                data = archive.read(name)
            except Exception as exc:  # a damaged member: one bad package must not break the whole list
                raise PackageError(f'{name} is damaged: {exc}') from exc
            if sha256(data) != expected:
                raise PackageError(f'{name} is damaged (checksum mismatch)')
            images.append(Image(offset, name, data))
    if board == WAVESHARE_BOARD and protocol != 4:
        raise PackageError('BATDECK Waveshare 4.3 packages must use protocol 4')
    app = (validate_waveshare_images(images, flash, manifest.get('needs_full') is True)
           if board == WAVESHARE_BOARD else next((image for image in images if image.offset == APP_OFFSET), None))
    if app is None:
        raise PackageError('The package has no application image')
    table = next((image.data for image in images if image.name == 'partition-table.bin'), b'')
    slot = app_slot_size(table)
    if slot is not None and len(app.data) > slot:
        raise PackageError(f'The application ({len(app.data)} bytes) does not fit its {slot // 1024} KiB flash slot')
    if len({image.offset for image in images}) != len(images):
        raise PackageError('Two images share one flash address')
    return Package(path, version, protocol, flash, tuple(sorted(images, key=lambda image: image.offset)),
                   manifest.get('needs_full') is True, board, chip)


def command_line(package: Package, port: str, folder: Path, mode: str = 'app', baud: int = 460800) -> list[str]:
    """The esptool command for `mode`: 'app' (application only, keeps settings) or 'full' (all images).

    'app' also resets the OTA data, or the bootloader would keep starting a slot left by an over-USB update.
    """
    if package.board == WAVESHARE_BOARD:
        raise InstallError(WAVESHARE_OTA_ONLY)
    if mode not in ('app', 'full'):
        raise ValueError("mode must be 'app' or 'full'")
    chosen = [image for image in (package.otadata, package.app) if image] if mode == 'app' else list(package.images)
    arguments = [sys.executable, '-m', 'esptool', '--chip', package.chip, '-p', port, '-b', str(baud),
                 '--before', 'default-reset', '--after', 'hard-reset', 'write-flash',
                 '--flash-mode', package.flash['flash_mode'], '--flash-size', package.flash['flash_size'],
                 '--flash-freq', package.flash['flash_freq']]
    for image in chosen:
        arguments += [hex(image.offset), str(folder / image.name)]
    return arguments


def run_esptool(arguments: list[str], progress: Callable[[float], None]) -> tuple[int, str]:
    """Run esptool, forwarding its percentage output; returns (exit code, tail of the output)."""
    process = subprocess.Popen(arguments, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                               encoding='utf-8', errors='replace', bufsize=1,
                               creationflags=NO_WINDOW)
    tail = ''
    assert process.stdout is not None
    watchdog = threading.Timer(ESPTOOL_TIMEOUT, process.kill)
    watchdog.daemon = True
    watchdog.start()
    try:
        for chunk in iter(process.stdout.readline, ''):
            tail = (tail + chunk)[-OUTPUT_TAIL:]
            found = PROGRESS.findall(chunk)
            if found:
                progress(min(100.0, float(found[-1])))
        code = process.wait()
    finally:  # also when reading fails: a timer left running would kill a later process
        watchdog.cancel()
    return code, tail.strip()


def serial_ota(port: str, data: bytes, progress: Callable[[float], None], *, expected_board=None) -> None:
    """Send the application over the panel's own USB connection (the host is stopped, so the port is free)."""
    from panel_serial import PanelSerial
    for attempt in (1, 2):
        panel = PanelSerial(port, lambda *_: None)
        try:
            if expected_board == WAVESHARE_BOARD and not waveshare_ota_ready(panel.info):
                raise InstallError(WAVESHARE_OTA_ONLY + ' The re-opened USB target did not match.')
            panel.ota_upload(data, progress)
            return
        except TimeoutError:
            # Seen on a panel that had run for hours: it stopped acknowledging partway, and a second try worked.
            # The panel keeps its running firmware either way, so one fresh start of the upload is safe.
            if attempt == 2:
                raise
            try:
                panel.send_line('AD_OTA_ABORT')
            except OSError:
                pass
        finally:
            panel.close()
        time.sleep(2)


def install(package: Package, port: str, identify: Callable[[str], dict | None], mode: str = 'app',
            force: bool = False, progress: Callable[[str, float], None] = lambda stage, percent: None,
            runner: Callable | None = None, ota: Callable | None = None) -> dict:
    """Verify the target and flash it. Never touches a port that identifies as a different board.

    `identify(port)` returns the panel's get_info answer, None when it stays silent (blank or broken
    firmware: allowed only with force=True after the chip check done by esptool) and raises
    PackageError for a device that is clearly not a Tessera panel. In 'app' mode a panel that reports
    "ota":1 is updated over its USB connection with `ota` (serial_ota by default) instead of esptool.
    A Tessera panel whose protocol this host does not speak comes back as {"protocolUnknown": True}
    and can only get the full install.
    """
    if package.board == WAVESHARE_BOARD:
        if mode != 'app':
            raise InstallError(WAVESHARE_OTA_ONLY)
        if package.protocol != 4:
            raise PackageError('BATDECK Waveshare 4.3 packages must use protocol 4')
        validate_waveshare_images(package.images, package.flash, package.needs_full)
    progress('checking', 0)
    info = identify(port)
    if package.board == WAVESHARE_BOARD and not waveshare_ota_ready(info):
        raise InstallError(WAVESHARE_OTA_ONLY + ' The USB target did not report the required board, protocol and display.')
    if info is None and not force:
        raise InstallError(f'{port} did not answer as a Tessera panel. If it is new, blank or its firmware is broken, '
                           'choose "Full install" and tick "Install anyway", then try again. '
                           'The chip type is still verified before writing.')
    if info and info.get('boardId') not in (None, package.board):
        raise InstallError(f'This package is for {package.board}, but the connected panel is {info["boardId"]}. '
                           'Choose the package that matches the panel.')
    previous = (info or {}).get('firmwareVersion')
    has_slots = (info or {}).get('ota') == 1
    if mode == 'app' and (info or {}).get('protocolUnknown'):
        raise InstallError('The panel runs firmware this version of Tessera cannot talk to, such as the Wi-Fi beta '
                           'or a newer release. To install this one, choose "Full install".')
    if mode == 'app' and package.needs_full and not has_slots:
        raise InstallError("This firmware changes how the panel's flash is divided (A/B slots for updates over USB). "
                           'Install it once with "Full install"; later updates can use "Update" again.')
    if mode == 'app' and has_slots and not package.needs_full:
        # An older single-slot firmware would never confirm itself, so the bootloader would roll it back.
        raise InstallError('This firmware is older than the A/B flash layout the panel has now. '
                           'Install it with "Full install".')
    if mode == 'app' and has_slots:
        progress('writing', 0)
        try:
            report = lambda percent: progress('writing', percent)
            if ota is not None:
                ota(port, package.app.data, report)
            elif package.board == WAVESHARE_BOARD:
                serial_ota(port, package.app.data, report, expected_board=package.board)
            else:
                serial_ota(port, package.app.data, report)
        except (OSError, ValueError) as exc:  # TimeoutError is an OSError
            raise InstallError(f'The update over USB failed ({exc}). The panel keeps its current firmware; '
                               'unplug and plug in the cable and try again.') from exc
        progress('done', 100)
        return {'previous': previous, 'installed': package.version, 'mode': mode}
    with tempfile.TemporaryDirectory(prefix='tessera-firmware-') as folder:
        for image in package.images:
            (Path(folder) / image.name).write_bytes(image.data)
        progress('writing', 0)
        code, tail = (runner or run_esptool)(command_line(package, port, Path(folder), mode),
                            lambda percent: progress('writing', percent))
    if code:
        raise InstallError('Flashing failed and the panel may be in download mode. Unplug the cable, plug it in '
                           f'again and retry; the ROM bootloader always allows another attempt. {tail}')
    progress('done', 100)
    return {'previous': previous, 'installed': package.version, 'mode': mode}


def find_packages(folders: list[Path], supported_protocols: tuple[int, ...]) -> list[dict]:
    """Verified packages found in `folders`, newest first; damaged ones are listed with their error."""
    found = []
    for folder in folders:
        for path in sorted(Path(folder).glob('tessera-firmware-*.zip')):
            with contextlib.suppress(OSError):
                try:
                    package = load_package(path, supported_protocols)
                    found.append({'path': str(path), 'version': package.version, 'protocol': package.protocol,
                                  'bytes': len(package.app.data), 'needs_full': package.needs_full, 'board': package.board, 'error': None})
                except PackageError as exc:
                    found.append({'path': str(path), 'version': None, 'protocol': None, 'bytes': 0, 'board': None, 'error': str(exc)})
    return sorted(found, key=lambda item: ([int(n) for n in re.findall(r'\d+', item['version'] or '')], item['path']),
                  reverse=True)
