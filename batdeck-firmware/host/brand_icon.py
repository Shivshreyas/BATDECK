"""BATDECK's original geometric keycap monogram, shared by the ICO and live tray.
The 128-unit geometry is identical to the panel boot mark and editor SVG.
No external assets are needed; Pillow is already a companion dependency.
"""
from pathlib import Path
from PIL import Image, ImageDraw

SURFACE = (16, 22, 22, 255)
OUTLINE = (53, 70, 61, 255)
INK = (211, 238, 141, 255)
# Keep the three connected/waiting/stopped indicators visible, even at 16px.
STATE_COLORS = {'connected': (53, 208, 127), 'waiting': (255, 183, 77), 'stopped': (255, 112, 112)}
ICON_SIZES = (16, 20, 24, 32, 40, 48, 64, 128, 256)
KEYCAPS = ((24, 24, 25, 80, 7), (55, 24, 49, 36, 9), (55, 68, 49, 36, 9))

def make_icon(state: str | None = None, size: int = 64) -> Image.Image:
    """Draw one monogram with an optional independent status badge."""
    n = size * 4
    image = Image.new('RGBA', (n, n), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    def rect(x, y, w, h, radius, color):
        bounds = tuple(round(v*n/128) for v in (x,y,x+w,y+h))
        draw.rounded_rectangle((bounds[0],bounds[1],bounds[2]-1,bounds[3]-1),
                               radius=max(1,round(radius*n/128)),fill=color)
    rect(0, 0, 128, 128, 26, OUTLINE)
    rect(2, 2, 124, 124, 24, SURFACE)
    for x,y,w,h,r in KEYCAPS:rect(x,y,w,h,r,INK)
    if state is not None:
        rect(98, 98, 30, 30, 15, SURFACE)
        rect(103, 103, 20, 20, 10, STATE_COLORS[state]+(255,))
    return image.resize((size,size),Image.Resampling.LANCZOS)

if __name__ == '__main__':
    output = Path(__file__).with_name('tessera.ico') # preserve existing installed shortcut path
    images = [make_icon(None, size) for size in ICON_SIZES]
    images[-1].save(output, sizes=[(size,size) for size in ICON_SIZES], append_images=images[:-1])
