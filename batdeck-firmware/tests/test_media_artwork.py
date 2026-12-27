"""Media thumbnails keep their colors and can arrive after the track metadata."""
from io import BytesIO
from pathlib import Path
import sys
import types
import unittest
from unittest.mock import AsyncMock

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'host'))
from deck_assets import media_artwork
from platform_windows.media import MediaReader


class ThumbnailEncodingTests(unittest.TestCase):
    def test_common_formats_preserve_color_and_fit_panel_limit(self):
        image = Image.new('RGB', (120, 80), (220, 44, 61))
        for fmt in ('PNG', 'JPEG', 'GIF', 'WEBP', 'BMP'):
            with self.subTest(fmt=fmt):
                raw = BytesIO()
                image.save(raw, fmt)
                identity, blob = media_artwork(raw.getvalue())
                self.assertRegex(identity, r'^im:[0-9a-f]{12}$')
                self.assertEqual(blob[:7], b'ADI1' + bytes((72, 72, 1)))
                self.assertLessEqual(len(blob), 72 * 72 * 5 + 13)
                # Each RLE run is length, B, G, R, A.
                self.assertTrue(any(blob[i+3] > blob[i+2] + 100
                                    for i in range(13, len(blob), 5)))


class ThumbnailTimingTests(unittest.IsolatedAsyncioTestCase):
    async def test_absent_reference_does_not_delay_late_thumbnail(self):
        reader = MediaReader()
        source = types.SimpleNamespace(source_app_user_model_id='browser')
        props = types.SimpleNamespace(title='track', artist='artist', album_title='album', thumbnail=None)
        reader._thumbnail = AsyncMock(return_value=('im:0123456789ab', b'pixels'))
        self.assertEqual(await reader._read_artwork(source, props), ('', b''))
        reader._thumbnail.assert_not_called()
        self.assertEqual(reader._art_retry, 0)
        props.thumbnail = object()
        self.assertEqual(await reader._read_artwork(source, props), ('im:0123456789ab', b'pixels'))
        reader._thumbnail.assert_awaited_once_with(props.thumbnail)
        props.title = 'different track'
        props.thumbnail = None
        self.assertEqual(await reader._read_artwork(source, props), ('', b''))
