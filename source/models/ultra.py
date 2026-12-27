"""The extra mesh and skin shown only when a fish comes close on Ultra."""
import os
import struct

import numpy as np
from scipy import ndimage

from order import order


def unit(a):
    return a / np.maximum(np.linalg.norm(a, axis=-1, keepdims=True), 1e-9)


def slopes(v, uv, f, face, normal, picked):
    """Resolve the scan's normals along the two directions of the new atlas.
    The renderer rebuilds these directions on the bent, moving surface."""
    a, b, c = f.T
    u, t = uv[b] - uv[a], uv[c] - uv[a]
    sign = np.sign(u[:, 0] * t[:, 1] - t[:, 0] * u[:, 1])[:, None]
    tangent = ((v[b] - v[a]) * t[:, 1:] - (v[c] - v[a]) * u[:, 1:]) * sign
    n, x = unit(normal), tangent[face]
    x = unit(x - n * (n * x).sum(1, keepdims=True))
    y = np.cross(n, x) * sign[face]
    return np.stack([(picked * axis).sum(1) for axis in (x, y)], 1)


def bc5(image):
    """Two separate eight-step ramps in each block of 4 by 4 texels."""
    k = len(image) // 4
    values = image.reshape(k, 4, k, 4, 2).transpose(0, 2, 4, 1, 3).reshape(-1, 16)
    values = np.round(np.clip(values * 255 + 128, 0, 255)).astype(int)
    a, b = values.max(1), values.min(1)
    pos = np.rint(7 * (a[:, None] - values) / np.maximum(a - b, 1)[:, None]).astype(int)
    indices = np.array([0, 2, 3, 4, 5, 6, 7, 1], np.uint64)[pos]
    bits = (indices << (16 + 3 * np.arange(16, dtype=np.uint64))).sum(1)
    return (bits | (a + 256 * b).astype(np.uint64)).astype('<u8').tobytes()


def chain(image, encode, gamma=1):
    """Stop before a mip would leave a partial block at the edge."""
    while len(image) % 4 == 0:
        yield encode(image)
        k = len(image) // 2
        image = (image ** gamma).reshape(k, 2, k, 2, -1).mean((1, 3)) ** (1 / gamma)


def save(path, info, image, relief, arrays, uv, f):
    from bake import pack, dxt1
    tri, old = order(f, len(uv))
    if len(old) > 65535:
        raise ValueError('Too many vertices for 16-bit indices')
    v, n, part, flex, ray = [a[old] for a in arrays]
    # A small amount of photographic detail picks out markings finer than the scan.
    grey = image.mean(2)
    dy, dx = np.gradient(ndimage.gaussian_filter(grey, .7))
    relief -= .65 * np.stack([dx, dy], 2)
    r = info.get('down', 3)
    if r < 1 or len(image) % (4 * r):
        raise ValueError('Both texture widths must be multiples of four')
    k = len(image) // r
    relief = relief.reshape(k, r, k, r, 2).mean((1, 3))
    image = np.clip(image + .6 * (grey - ndimage.gaussian_filter(grey, 1.2))[:, :, None], 0, 1)
    with open(path + '.part', 'wb') as out:
        out.write(struct.pack('<4sIIIIf', b'FIN1', len(old), tri.size, len(image), k, info.get('pupil', .52)))
        out.write(pack(v, n, np.rint(uv[old] * 65535), part, flex, ray))
        out.write(tri.astype('<u2').tobytes() + b'\0' * (-tri.size * 2 % 4))
        out.writelines(chain(image, dxt1, 2.2))
        out.writelines(chain(relief, bc5))
    os.replace(path + '.part', path)
    return os.path.getsize(path)
