"""Optional online icon discovery through the public Iconify API (user-initiated, host-side proxy).

The editor never talks to the internet itself: it asks this module, which only reaches api.iconify.design,
validates what comes back and hands the editor plain data. Nothing is requested until the user searches.
Iconify aggregates open-source icon sets with different licenses; the editor tells the user to check them.
"""
from __future__ import annotations

import json
import os
from pathlib import Path
import re
import subprocess
import urllib.parse
import urllib.request

API = 'https://api.iconify.design'
TIMEOUT_SECONDS = 6
MAX_ICONS = 48
MAX_SVG_BYTES = 64 * 1024
PACKS = ('fluent-color', 'material-symbols', 'simple-icons', 'flat-color-icons')
ICON_ID = re.compile(r'[a-z0-9][a-z0-9-]{0,40}:[a-z0-9][a-z0-9-]{0,80}')
COLOR = re.compile(r'#[0-9A-Fa-f]{6}')
FORBIDDEN = re.compile(r'(?i)<\s*(script|foreignObject|iframe|image|use)\b|\bon\w+\s*=|javascript:|xlink:href|href\s*=')


def _fetch(url: str, limit: int, opener=urllib.request.urlopen) -> bytes:
    if os.name == 'nt' and opener is urllib.request.urlopen:
        curl = Path(os.environ.get('SystemRoot', r'C:\Windows')) / 'System32' / 'curl.exe'
        if curl.is_file():
            # urllib's Windows name resolution can outlive the socket timeout.
            # The system curl gives the whole request, including DNS, a deadline.
            command = [str(curl), '-q', '--fail', '--silent', '--show-error',
                       '--connect-timeout', '4', '--max-time', str(TIMEOUT_SECONDS),
                       '--max-filesize', str(limit), '--user-agent', 'BATDECK', url]
            try:
                result = subprocess.run(command, capture_output=True, check=True,
                                        timeout=TIMEOUT_SECONDS + 2, creationflags=subprocess.CREATE_NO_WINDOW)
            except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as exc:
                raise OSError('Iconify did not return a usable response') from exc
            return result.stdout[:limit + 1]
    request = urllib.request.Request(url, headers={'User-Agent': 'BATDECK'})
    with opener(request, timeout=TIMEOUT_SECONDS) as reply:
        return reply.read(limit + 1)


def search(query: str, opener=urllib.request.urlopen, *, collection: str = 'all', pack: str = '') -> list[str]:
    """Icon ids like 'mdi:home' matching `query`."""
    query = query.strip()
    if not 2 <= len(query) <= 40:
        raise ValueError('Type at least two letters to search')
    prefixes = {
        'color': 'flat-color-icons,fluent-color,noto,twemoji,logos,skill-icons',
        'material': 'material-symbols,mdi,ic',
        'all': '',
    }
    if collection not in prefixes:
        raise ValueError('Choose Color, Material or All sets')
    params = {'query': query, 'limit': MAX_ICONS}
    if pack:
        if pack not in PACKS:
            raise ValueError('Choose an available icon pack')
        params['prefix'] = pack
    elif prefixes[collection]:
        params['prefixes'] = prefixes[collection]
    url = f'{API}/search?' + urllib.parse.urlencode(params)
    raw = _fetch(url, 256 * 1024, opener)
    try:
        data = json.loads(raw)
    except ValueError as exc:
        raise ValueError('The icon service sent an unreadable answer') from exc
    icons = data.get('icons') if isinstance(data, dict) else None
    if not isinstance(icons, list):
        raise ValueError('The icon service sent an unexpected answer')
    return [icon for icon in icons if isinstance(icon, str) and ICON_ID.fullmatch(icon)][:MAX_ICONS]


def browse(pack: str, opener=urllib.request.urlopen) -> list[str]:
    """Return validated IDs for a curated pack, without fetching its artwork."""
    if pack not in PACKS:
        raise ValueError('Choose an available icon pack')
    limit = 2 * 1024 * 1024
    raw = _fetch(f'{API}/collection?' + urllib.parse.urlencode({'prefix': pack}), limit, opener)
    if len(raw) > limit:
        raise ValueError('This icon pack is too large to browse')
    try:
        data = json.loads(raw)
    except ValueError as exc:
        raise ValueError('The icon service sent an unreadable pack') from exc
    if not isinstance(data, dict) or data.get('prefix') != pack:
        raise ValueError('The icon service returned a different pack')
    categories = data.get('categories', {})
    groups = [data.get('uncategorized', [])]
    if isinstance(categories, dict):
        groups.extend(categories.values())
    ids = (f'{pack}:{name}' for group in groups if isinstance(group, list)
           for name in group if isinstance(name, str))
    return list(dict.fromkeys(icon for icon in ids if ICON_ID.fullmatch(icon)))


def svg(icon_id: str, color: str = '#FFFFFF', opener=urllib.request.urlopen) -> str:
    """The SVG of one icon, drawn in `color` at 144 px, checked to contain nothing but shapes."""
    if not ICON_ID.fullmatch(icon_id or ''):
        raise ValueError('Not a valid icon name')
    if not COLOR.fullmatch(color or ''):
        raise ValueError('The color must look like #RRGGBB')
    prefix, name = icon_id.split(':')
    # Iconify serves icon data separately from its rate-limited SVG render endpoint.
    query = urllib.parse.urlencode({'icons': name})
    raw = _fetch(f'{API}/{prefix}.json?{query}', MAX_SVG_BYTES, opener)
    if len(raw) > MAX_SVG_BYTES:
        raise ValueError('The icon is unreasonably large')
    try:
        data = json.loads(raw)
        icons = data['icons']
        aliases = data.get('aliases', {})
        trail = []
        item = icons.get(name)
        while item is None and name in aliases and len(trail) < 8:
            alias = aliases[name]
            trail.insert(0, alias)
            name = alias['parent']
            item = icons.get(name)
        icon = dict(item)
        for alias in trail:
            for flag in ('hFlip', 'vFlip'):
                icon[flag] = bool(icon.get(flag)) ^ bool(alias.get(flag))
            icon['rotate'] = (int(icon.get('rotate', 0)) + int(alias.get('rotate', 0))) % 4
        body = icon['body']
        width = icon.get('width', data.get('width', 16))
        height = icon.get('height', data.get('height', 16))
        rotation = int(icon.get('rotate', 0)) % 4
    except (TypeError, ValueError, KeyError, AttributeError) as exc:
        raise ValueError('The icon service did not return artwork for this icon') from exc
    if not all(type(v) is int and 1 <= v <= 4096 for v in (width, height)):
        raise ValueError('The icon service returned invalid icon dimensions')
    if not isinstance(body, str) or FORBIDDEN.search(body):
        raise ValueError('The icon service sent something that is not a plain icon')
    if icon.get('hFlip') or icon.get('vFlip'):
        x, y = bool(icon.get('hFlip')), bool(icon.get('vFlip'))
        body = f'<g transform="translate({width if x else 0} {height if y else 0}) scale({-1 if x else 1} {-1 if y else 1})">{body}</g>'
    if rotation:
        x, y = ((height, 0), (width, height), (0, width))[rotation - 1]
        body = f'<g transform="translate({x} {y}) rotate({rotation * 90})">{body}</g>'
        if rotation % 2:
            width, height = height, width
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" '
            f'height="144" width="{144 * width / height:g}" color="{color}">{body}</svg>')
