"""Receive an explicitly requested RGB565 frame from BATDECK."""
from pathlib import Path
import re
import time

from PIL import Image


class ScreenCapture:
    def __init__(self, token: str):
        self.token = token
        self.started = time.monotonic()
        self.attempts = 1
        self.size = None
        self.pixels = bytearray()

    def receive(self, line: str, folder: Path) -> bool:
        """Return true when the transfer ends or is rejected."""
        body = line.removeprefix('AD_SCREEN ')
        if body.startswith('BEGIN ') and self.size is None:
            match = re.fullmatch(r'BEGIN (\d{1,4}) (\d{1,4})', body)
            if match and tuple(map(int, match.groups())) == (800, 480):
                self.size = (800, 480)
                return False
        elif body == 'END' and self.size and len(self.pixels) == 800 * 480 * 2:
            path = folder / f'deck-screen-{self.token}.local.png'
            temporary = path.with_suffix('.tmp')
            try:
                Image.frombytes('RGB', self.size, bytes(self.pixels), 'raw', 'BGR;16').save(temporary, 'PNG')
                temporary.replace(path)
                return True
            finally:
                temporary.unlink(missing_ok=True)
        elif self.size and len(body) == 1024 and len(self.pixels) < 800 * 480 * 2:
            try:
                chunk = bytes.fromhex(body)
            except ValueError:
                pass
            else:
                if len(chunk) == 512:
                    self.pixels.extend(chunk)
                    return False
        (folder / f'deck-screen-{self.token}.local.error').write_text('The deck did not return a complete screenshot.', encoding='utf-8')
        return True
