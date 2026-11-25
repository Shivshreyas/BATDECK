"""Live PC state for the deck: speaker/microphone mute, volume and the current media session.

A background thread polls the system's sound and media (Windows: platform_windows/audio.py and media.py; Linux:
platform_linux) and exposes the result as label variables ($(pc:track) ...) and boolean flags that toggle buttons
follow. Both readers are injectable so the logic can be tested without audio hardware.
"""
from __future__ import annotations

import re
import threading
from typing import Callable

from program_name import SUFFIX

POLL_SECONDS = 1.0
FLAG_SOURCES = ('speaker_muted', 'mic_muted', 'media_playing', 'media_shuffle', 'media_repeat', 'remote_playing')
EMPTY = {'volume': None, 'speaker_muted': False, 'mic_muted': False,
         'title': '', 'artist': '', 'status': '', 'position': 0.0, 'duration': 0.0, 'shuffle': None, 'repeat': ''}


AUDIO_OPERATIONS = ('toggle', 'mute', 'unmute', 'volume', 'up', 'down')
APP_TARGET = re.compile(rf'app:([A-Za-z0-9_.-]{{1,64}}{SUFFIX})', re.IGNORECASE)  # a trailing .exe is optional on Linux


def check_audio(action: dict) -> None:
    """Validate an `audio` action: target speaker, mic or app:NAME.exe and what to do with it."""
    target = action.get('target')
    if not isinstance(target, str) or (target not in ('speaker', 'mic') and not APP_TARGET.fullmatch(target)):
        raise ValueError('audio: target is speaker, mic or app:NAME.exe')
    if action.get('op', 'toggle') not in AUDIO_OPERATIONS:
        raise ValueError(f'audio: op must be one of {", ".join(AUDIO_OPERATIONS)}')
    for key, low, high in (('value', 0, 100), ('step', 1, 50)):
        if key in action and (type(action[key]) is not int or not low <= action[key] <= high):
            raise ValueError(f'audio: {key} must be a whole number from {low} to {high}')
    if action.get('op') == 'volume' and 'value' not in action:
        raise ValueError('audio: volume needs a value from 0 to 100')


MEDIA_OPERATIONS = ('shuffle', 'repeat')


def check_media(action: dict) -> None:
    if action.get('op') not in MEDIA_OPERATIONS:
        raise ValueError(f'media: op must be one of {", ".join(MEDIA_OPERATIONS)}')


class PcState:
    def __init__(self, audio: Callable[[], dict] | None = None, media: Callable[[], dict] | None = None,
                 interval: float = POLL_SECONDS, remote: Callable[[], dict] | None = None):
        import system_audio  # the readers of this system, unless the caller brings its own
        self._audio = system_audio.read_audio if audio is None else audio
        self._media = system_audio.MediaReader() if media is None else media
        self._remote = remote  # {'remote:track': ..., 'remote:artist': ..., 'remote_playing': ...} of a paired device; None: not used
        self._interval = interval
        self._lock = threading.Lock()
        self._audio_lock = threading.Lock()
        self._values = dict(EMPTY)
        self._stop = threading.Event()
        self._threads: list[threading.Thread] = []
        self._errors: dict[str, str] = {}

    @property
    def error(self) -> str:
        with self._lock:
            return '; '.join(self._errors.values())

    def start(self) -> None:
        if self._threads:
            return
        readers = [('media', self._media), ('audio', self._audio)]
        if self._remote:
            readers.append(('remote', self._remote))
        for source, reader in readers:
            thread = threading.Thread(target=self._loop, args=(source, reader), name=f'pc-{source}', daemon=True)
            self._threads.append(thread)
            thread.start()

    def stop(self) -> None:
        self._stop.set()
        for thread in self._threads:
            thread.join(2)

    def _loop(self, source, reader) -> None:
        try:
            while not self._stop.is_set():
                self._sample(source, reader)
                self._stop.wait(self._interval)
        finally:
            if source == 'media':
                close = getattr(self._media, 'close', None)
                if close:
                    close()

    def _sample(self, source, reader) -> None:
        try:
            if source == 'audio':
                self.refresh_audio()
            else:
                reading = reader()
                with self._lock:
                    self._values.update(reading)
        except Exception as exc:  # one unavailable system source must not stop updates from the others
            with self._lock:
                self._errors[source] = str(exc) or type(exc).__name__
        else:
            with self._lock:
                self._errors.pop(source, None)

    def poll(self) -> None:
        """One synchronous sampling round for callers that do not run the workers."""
        self._sample('audio', self._audio)
        self._sample('media', self._media)
        if self._remote:
            self._sample('remote', self._remote)

    def refresh_audio(self) -> None:
        """Read back the Windows endpoint after a speaker or microphone command."""
        with self._audio_lock:
            reading = self._audio()
            with self._lock:
                self._values.update(reading)

    def snapshot(self) -> dict:
        with self._lock:
            return dict(self._values)

    def flag(self, source: str) -> bool:
        values = self.snapshot()
        if source == 'media_playing':
            return values['status'] == 'PLAYING'
        if source == 'media_shuffle':
            return values['shuffle'] is True
        if source == 'media_repeat':
            return values['repeat'] in ('track', 'list')
        return bool(values.get(source, False))

    def variables(self) -> dict[str, str]:
        values = self.snapshot()
        volume = values['volume']
        track = ' - '.join(part for part in (values['artist'], values['title']) if part)
        return {'pc:volume': '' if volume is None else f'{volume}%',
                'pc:speaker': 'MUTED' if values['speaker_muted'] else 'ON',
                'pc:mic': 'MUTED' if values['mic_muted'] else 'LIVE',
                'pc:track': values['title'] or 'No music', 'pc:artist': values['artist'], 'pc:media': track,
                'pc:playing': values['status'],
                'pc:shuffle': '' if values['shuffle'] is None else 'ON' if values['shuffle'] else 'OFF',
                'pc:repeat': {'none': 'OFF', 'list': 'ALL', 'track': 'ONE'}.get(values['repeat'], ''),
                'remote:track': values.get('remote:track', ''), 'remote:artist': values.get('remote:artist', '')}
