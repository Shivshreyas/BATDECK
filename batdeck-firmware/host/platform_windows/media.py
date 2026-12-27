"""The media session on Windows (WinRT System Media Transport Controls): reading it, and changing shuffle and repeat."""
from __future__ import annotations

import asyncio
import time
from datetime import datetime

from deck_assets import media_artwork
from pc_state import check_media


async def _read_with_deadline(operation, seconds):
    """Keep the worker loop responsive while WinRT completes on another thread."""
    task = asyncio.ensure_future(operation)
    loop = asyncio.get_running_loop()
    deadline = loop.time() + seconds
    try:
        while not task.done():
            remaining = deadline - loop.time()
            if remaining <= 0:
                raise TimeoutError('Windows media read timed out')
            await asyncio.wait({task}, timeout=min(remaining, 0.05))
        return task.result()
    finally:
        if not task.done():
            task.cancel()


class MediaReader:
    """Reads the current Windows media session (Spotify, browsers, players ...)."""

    def __init__(self):
        self._loop = None
        self._manager = None
        self._art_key = None
        self._art_retry = 0.0
        self._art = ('', b'')

    async def _read_artwork(self, session, properties):
        key = (session.source_app_user_model_id, properties.title, properties.artist, properties.album_title)
        if key != self._art_key:
            self._art_key, self._art_retry, self._art = key, 0.0, ('', b'')
        if not self._art[0] and time.monotonic() >= self._art_retry:
            try:
                # Browsers may publish media metadata before a thumbnail.
                # A missing reference is not a failed image transfer: retry on the next poll.
                reference = properties.thumbnail
                if reference is None:
                    return self._art
                self._art_retry = time.monotonic() + 15
                self._art = await _read_with_deadline(self._thumbnail(reference), 1.0)
            except (AttributeError, ImportError, OSError, ValueError, RuntimeError, TypeError):
                pass
        return self._art

    @staticmethod
    async def _thumbnail(reference):
        if reference is None:
            return '', b''
        stream = await reference.open_read_async()
        try:
            from winrt.windows.storage.streams import DataReader
            size = stream.size
            if not 0 < size <= 2 * 1024 * 1024:
                return '', b''
            reader = DataReader(stream)
            try:
                if await reader.load_async(size) != size:
                    return '', b''
                raw = bytearray(size)
                reader.read_bytes(raw)
                return media_artwork(raw)
            finally:
                reader.close()
        finally:
            stream.close()

    def close(self) -> None:
        if self._loop is not None:
            self._loop.close()
            self._loop = None
        self._manager = None

    def __call__(self) -> dict:
        try:
            from winrt.windows.media.control import GlobalSystemMediaTransportControlsSessionManager as Manager
        except ImportError as exc:
            raise OSError(f'media control is not installed: {exc}') from exc
        if self._loop is None:
            self._loop = asyncio.new_event_loop()
        return self._loop.run_until_complete(_read_with_deadline(self._read(Manager), 2.0))

    async def _read(self, manager_type) -> dict:
        if self._manager is None:
            self._manager = await manager_type.request_async()
        session = self._manager.get_current_session()
        if session is None or int(session.get_playback_info().playback_status) != 4:
            session = next((candidate for candidate in self._manager.get_sessions()
                            if int(candidate.get_playback_info().playback_status) == 4), session)
        if session is None:
            self._art_key, self._art = None, ('', b'')
            return {'title': '', 'artist': '', 'status': '', 'position': 0.0, 'duration': 0.0,
                    'shuffle': None, 'repeat': '', 'artwork': self._art}
        properties = await session.try_get_media_properties_async()
        info = session.get_playback_info()
        status = info.playback_status
        position, duration = 0.0, 0.0
        try:  # not every player reports a timeline; the bar is then left out
            timeline = session.get_timeline_properties()
            position = (timeline.position - timeline.start_time).total_seconds()
            duration = (timeline.end_time - timeline.start_time).total_seconds()
        except (AttributeError, OSError, ValueError, TypeError):
            pass
        if int(status) == 4 and duration > 0:
            updated = getattr(timeline, 'last_updated_time', None)
            if updated is not None and updated.tzinfo is not None:
                age = (datetime.now(updated.tzinfo) - updated).total_seconds()
                if 0 < age < duration:
                    position += age
            position = min(duration, max(0, position))
        shuffle, repeat = None, ''
        try:  # a failure here must not cost the title and the playing state
            shuffle = info.is_shuffle_active  # None when the player does not report it
        except (AttributeError, OSError, ValueError, TypeError):
            shuffle = None
        try:  # reading the mode needs winrt-Windows.Media for its enum; without it only repeat is lost
            if info.auto_repeat_mode is not None:
                repeat = REPEAT_NAMES.get(int(info.auto_repeat_mode), '')
        except (AttributeError, OSError, ValueError, TypeError, ImportError):
            repeat = ''
        return {'title': properties.title or '', 'artist': properties.artist or '',
                'status': {4: 'PLAYING', 5: 'PAUSED', 3: 'STOPPED'}.get(int(status), ''),
                'position': position, 'duration': duration, 'shuffle': shuffle, 'repeat': repeat,
                'artwork': await self._read_artwork(session, properties)}


REPEAT_NAMES = {0: 'none', 1: 'track', 2: 'list'}  # MediaPlaybackAutoRepeatMode


NEXT_REPEAT = {0: 2, 2: 1, 1: 0}  # off, all, one, off


async def _change_media_option(session, operation: str) -> bool:
    """Toggle shuffle or cycle repeat on a media session; False when the player cannot do it."""
    info = session.get_playback_info()
    controls = info.controls
    if operation == 'shuffle':
        if info.is_shuffle_active is None or not controls.is_shuffle_enabled:
            return False
        return bool(await session.try_change_shuffle_active_async(not info.is_shuffle_active))
    try:
        mode = info.auto_repeat_mode
    except ImportError as exc:  # the value's enum lives in winrt-Windows.Media
        raise OSError('Repeat needs the winrt-Windows.Media package. Run Tessera.cmd once to install it.') from exc
    if mode is None or not controls.is_repeat_enabled:
        return False
    # the enum class comes from the value itself, so nothing more is imported here
    return bool(await session.try_change_auto_repeat_mode_async(type(mode)(NEXT_REPEAT[int(mode)])))


def control_media(operation: str) -> None:
    """Toggle shuffle or cycle repeat in the current media session. A player without it is left alone, and the
    OSError says so: otherwise the key would report success for a press that changed nothing."""
    check_media({'op': operation})
    try:
        import asyncio
        from winrt.windows.media.control import GlobalSystemMediaTransportControlsSessionManager as Manager
    except ImportError as exc:
        raise OSError(f'media control is not installed: {exc}') from exc

    async def work():
        session = (await Manager.request_async()).get_current_session()
        if session is None:
            raise OSError('No player is open in the Windows media controls')
        if not await _change_media_option(session, operation):
            raise OSError(f'This player does not offer {operation}')

    asyncio.run(work())
