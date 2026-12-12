"""Settings shared by the companion editor and the hardware dashboard."""
import hashlib
import json
from pathlib import Path

from config_store import write_atomic

APPS = {
    'Discord': 'discord.exe',
    'Spotify': 'spotify.exe',
    'OBS': 'obs64.exe',
    'Chrome': 'chrome.exe',
    'Terminal': 'wt.exe',
}
DEFAULT_APPS = ('Discord', 'Spotify', 'OBS')


def shortcuts(profiles, apps=None):
    path = Path(profiles).with_name('dashboard-shortcuts.local.json')

    def valid(items):
        return (isinstance(items, list) and len(items) == 3
                and all((isinstance(item, str) and item in APPS)
                        or (isinstance(item, dict)
                            and all(isinstance(item.get(key), str) for key in ('name', 'target', 'icon'))
                            and 0 < len(item['target']) <= 2048) for item in items))

    if apps is not None:
        if not valid(apps):
            raise ValueError('Choose an app for each of the three dashboard shortcuts')
        write_atomic(path, json.dumps(apps).encode('utf-8'))
        return apps
    try:
        saved = json.loads(path.read_text(encoding='utf-8'))
    except (OSError, ValueError):
        saved = None
    return saved if valid(saved) else list(DEFAULT_APPS)


def installed_target(programs, name):
    aliases = {'OBS': ('obs studio', 'obs'), 'Chrome': ('google chrome', 'chrome'),
               'Terminal': ('windows terminal', 'terminal')}
    names = aliases.get(name, (name.casefold(),))
    return next((item['target'] for item in programs if item['name'].casefold() in names), None)


def app_name(item):
    return item if isinstance(item, str) else item['name']


def options(outputs):
    devices = outputs.get('devices', [])
    current = outputs.get('current')
    chosen = devices[:4]
    selected = next((item for item in devices if item['id'] == current), None)
    if selected and selected not in chosen:
        chosen[-1:] = [selected]
    ids = [item['id'] for item in chosen]
    revision = hashlib.sha256(json.dumps(ids).encode()).hexdigest()[:8]
    names = [' '.join(item['name'].replace('|', ' ').split()).encode('utf-8')[:72].decode('utf-8', 'ignore')
             for item in chosen]
    return ids, {'output_names': '|'.join(names), 'output_revision': revision,
                 'output_selected': ids.index(current) if current in ids else 0}
