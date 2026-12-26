"""view.py OUT.jpg PREFIX... : downloaded scans from the side, from above and from the front, two to a row."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from concurrent.futures import ProcessPoolExecutor
from PIL import Image, ImageDraw
from scan import Scan, splat
from fetch import scan_path

def cell(name):
    try: p, n, c = Scan(scan_path(name)).points(900000)
    except Exception as e: print(name, repr(e)[:200]); return np.zeros((250, 705, 3), np.uint8)
    low, high = p.min(0), p.max(0); mid = (low + high) / 2; size = high - low; s = 450 / max(size[0], size[2]); H = 250
    side = splat(p, c, (1, 0, 0), (0, 1, 0), 470, H, mid, s); back = splat(p, c, (1, 0, 0), (0, 0, -1), 470, H, mid, s)[::2, ::2]; front = splat(p, c, (0, 0, 1), (0, 1, 0), 470, H, mid, s)[::2, ::2]
    im = Image.fromarray(np.concatenate([side, np.concatenate([back, front])], 1)); ImageDraw.Draw(im).text((6, 4), name + '  %.2f x %.2f x %.2f' % tuple(size / size[0]), fill=(255, 255, 0)); return np.asarray(im)
if __name__ == '__main__':
    with ProcessPoolExecutor(8) as ex: cells = list(ex.map(cell, sys.argv[2:]))
    if len(cells) % 2: cells.append(np.zeros_like(cells[0]))
    Image.fromarray(np.concatenate([np.concatenate(cells[i:i + 2], 1) for i in range(0, len(cells), 2)])).save(sys.argv[1], quality=90)
