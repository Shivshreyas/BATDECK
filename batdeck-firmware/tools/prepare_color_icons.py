"""Import Icons8 Color PNGs through Tessera's existing offline image cache."""
import base64
import json
import sys
from pathlib import Path
from urllib.request import urlopen, Request

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'host'))
from deck_assets import Assets

profile = ROOT / 'host/profiles.json'
original = profile.read_text(encoding='utf-8')
data = json.loads(original)
names = {'Explorer': 'folder-invoices', 'Terminal': 'console', 'Helium': 'chrome',
         'Calculator': 'calculator', 'Screenshot': 'screenshot', 'Show desktop': 'monitor',
         'Lock PC': 'lock', 'Play / pause': 'play', 'Volume -': 'low-volume',
         'Volume +': 'high-volume', 'Mute': 'mute', 'Status': 'dashboard-layout'}
assets = Assets(profile)
imported = {}
for label, name in dict(names, Pause='pause').items():
    url = f'https://img.icons8.com/color/96/{name}.png'
    with urlopen(Request(url, headers={'User-Agent': 'BATDECK icon importer'}), timeout=30) as response:
        raw = response.read(1024 * 1024)
    if not raw.startswith(b'\x89PNG\r\n\x1a\n'):
        raise ValueError(f'Invalid PNG for {label}')
    imported[label] = assets.import_image(base64.b64encode(raw).decode())
    print(label, imported[label])
for button in data['profiles']['main']['pages']['main']:
    label = button['label']
    if label in imported:
        result = imported[label]
        button['icon'] = result['id'] if isinstance(result, dict) else result
    if label == 'Play / pause':
        for state in button.get('states', []):
            result = imported['Pause' if state['label'] == 'Pause' else 'Play / pause']
            state['icon'] = result['id'] if isinstance(result, dict) else result
    elif label == 'Mute':
        for state in button.get('states', []):
            result = imported['Mute' if state['label'] == 'Muted' else 'Volume +']
            state['icon'] = result['id'] if isinstance(result, dict) else result
profile.with_name('profiles.before-color-icons.local.json').write_text(original, encoding='utf-8')
profile.write_text(json.dumps(data, indent=2) + '\n', encoding='utf-8')
(assets.root / 'ICONS8-CREDITS.md').write_text(
    'Button images: Icons8 Color — https://icons8.com/icons/color\n'
    'Sources: https://img.icons8.com/color/96/<icon-name>.png\n', encoding='utf-8')
