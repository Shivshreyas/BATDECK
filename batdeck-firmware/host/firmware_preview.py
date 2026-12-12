"""Desktop rendering for the editor, isolated from the device and action runner."""
import base64
from io import BytesIO
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import zlib

from PIL import Image, ImageDraw

from cockpit import dashboard_payload, stats_payload
from dashboard_settings import app_name
from deck_assets import media_artwork
from process_flags import NO_WINDOW

VIEWS = {'shortcuts': 0, 'agents': 1, 'mixer': 2, 'status': 3, 'dashboard': 4, 'ambient': 5, 'focus': 6}
WEATHER = {
    'clear': '26 C, Clear sky - Bangalore',
    'cloudy': '22 C, Overcast - Bangalore',
    'rain': '20 C, Rain showers - Bangalore',
    'none': '',
}


def sample_art():
    picture = Image.new('RGB', (72, 72), '#443e68')
    draw = ImageDraw.Draw(picture)
    draw.ellipse((42, 12, 61, 31), fill='#f6cb94')
    draw.polygon([(0, 47), (19, 25), (38, 46), (54, 39), (72, 49), (72, 72), (0, 72)],
                 fill='#58679a')
    draw.polygon([(0, 57), (24, 44), (38, 54), (61, 47), (72, 54), (72, 72), (0, 72)],
                 fill='#242846')
    encoded = BytesIO()
    picture.save(encoded, 'PNG')
    return media_artwork(encoded.getvalue())


def render(root: Path, request: dict, live_status=None, *, device_apps=None, assets=None):
    candidates = (root / 'build/native/render_screens.exe',
                  root / 'build/native/Release/render_screens.exe',
                  root / 'build/native/render_screens')
    executable = next((path for path in candidates if path.is_file()), None)
    if executable is None:
        raise ValueError('The desktop firmware renderer has not been built. Build render_screens in build/native, then try again.')

    view = request.get('view', 'dashboard')
    weather = request.get('weather', 'cloudy')
    media = request.get('media', 'playing')
    volume = request.get('volume', 72)
    touch = request.get('touch')
    if (view not in VIEWS or weather not in WEATHER or media not in ('playing', 'paused', 'none')
            or type(volume) is not int or not 0 <= volume <= 100):
        raise ValueError('Invalid preview settings')
    if touch is not None and (
        not isinstance(touch, list) or len(touch) != 4
        or any(type(value) is not int or not 0 <= value < limit
               for value, limit in zip(touch, (800, 480, 800, 480)))
    ):
        raise ValueError('Invalid preview touch')

    readings = {'cpu_load': '24', 'ram': '62', 'disk': '38', 'uptime': '3h 24m'}
    if request.get('gpu', True):
        readings.update(gpu_load='18', gpu_temp='51')
    faders = [{'id': 'speaker', 'name': 'Master', 'level': volume, 'muted': False, 'color': '#C5AEE0'},
              {'id': 'mic', 'name': 'Mic', 'level': 90, 'muted': False, 'mic': True, 'color': '#A8C7FA'}]
    state = {'volume': volume}
    if media != 'none':
        state.update(title='Evening Drive', artist='Nova Coast', status=media.upper(), position=84, duration=220)
    artwork, pixels = sample_art() if media != 'none' and request.get('art', True) else ('', b'')
    if live_status is not None:
        variables = live_status.get('variables', {})
        track = variables.get('pc:track')
        speaker = next((item for item in live_status.get('mixer', []) if item.get('id') == 'speaker'), {})
        state = {'title': track if track and track != 'No music' else '',
                 'status': variables.get('pc:playing', ''), 'volume': speaker.get('level'),
                 'speaker_muted': speaker.get('muted', False)}
        readings = live_status.get('stats', {})
        faders = live_status.get('mixer', [])
        artwork, pixels = '', b''
        touch = None  # live data is read-only, including the simulated actions
    with TemporaryDirectory() as folder:
        work = Path(folder)
        frame = work / 'frame.ppm'
        payload = work / 'dashboard.json'
        data = json.loads(dashboard_payload(state, WEATHER[weather], artwork, readings))
        data.update(event='Project check-in', event_time='15:00–15:30',
                    output_names='WH-1000XM4|Speakers|USB headset', output_revision='01234567',
                    output_selected=0, apps=[app_name(item)[:15] for item in (device_apps or ['Discord', 'Spotify', 'OBS'])])
        data.update(status=json.loads(stats_payload(readings, {}, ['cpu_load', 'ram', 'gpu_load',
                                                                    'gpu_temp', 'disk', 'uptime'])),
                    mixer={'faders': faders})
        icon_data = {}
        icons = []
        for app in device_apps or []:
            icon = app.get('icon', '') if isinstance(app, dict) else ''
            if assets and icon.startswith('im:') and assets.exists(icon):
                icon_data[icon] = assets.read(icon)
                icons.append(icon)
            else:
                icons.append('')
        data['app_icons'] = icons
        payload.write_text(json.dumps(data, ensure_ascii=False), encoding='utf-8')
        fields = ['preview', str(frame), str(payload), str(VIEWS[view])]
        if touch is not None:
            fields.extend(map(str, touch))
        lines = []
        if artwork:
            blob = work / 'artwork.bin'
            blob.write_bytes(pixels)
            lines.append(f'image\t{artwork}\t{zlib.crc32(pixels)}\t{blob}')
        for index, (icon, raw) in enumerate(icon_data.items()):
            blob = work / f'shortcut-{index}.bin'
            blob.write_bytes(raw)
            lines.append(f'image\t{icon}\t{zlib.crc32(raw)}\t{blob}')
        lines.append('\t'.join(fields))
        manifest = work / 'manifest.txt'
        manifest.write_text('\n'.join(lines) + '\n', encoding='utf-8')
        try:
            result = subprocess.run([str(executable), str(manifest)], capture_output=True, timeout=10,
                                    env=dict(os.environ, TESSERA_SCREEN='800x480'), creationflags=NO_WINDOW)
        except (OSError, subprocess.TimeoutExpired) as exc:
            raise ValueError('The desktop firmware renderer could not run') from exc
        if result.returncode or not frame.is_file():
            raise ValueError('The desktop firmware renderer failed. Rebuild render_screens and try again.')
        reply = json.loads(Path(str(frame) + '.json').read_text(encoding='utf-8'))
        rendered = BytesIO()
        with Image.open(frame) as image:
            image.save(rendered, 'PNG')
        reply['frame'] = base64.b64encode(rendered.getvalue()).decode('ascii')
        return reply
