#!/usr/bin/env python3
"""Adds the two models for fish far away, and the picture they wear.

A few hundred triangles can't follow the patches that the full texture is cut
into. These models wear one picture of the whole fish from the side instead,
so where a point lies on the picture depends only on where it is on the fish.

  distant.py baked/NAME.scan...    replaces them in finished files
"""
import json
import os
import struct
import sys

import numpy as np
from scipy import ndimage
from scipy.spatial import cKDTree

PICTURE = 256
TAIL, PECTORAL = 4, 5
VERTEX = np.dtype([('p', '<i2', 3), ('uv', '<u2', 2), ('ray', '<i2', 3), ('n', 'i1', 3), ('part', 'u1'), ('flex', 'u1'), ('pad', 'u1', 3)])


def unpack(data, size):
    """The colours in a block-compressed picture."""
    block = np.frombuffer(data, [('ends', '<u2', 2), ('bits', '<u4')], (size // 4) ** 2)
    e = block['ends'].astype(int)
    ends = np.stack([(e >> 11) / 31, (e >> 5 & 63) / 63, (e & 31) / 31], -1)
    a, b = ends[:, 0], ends[:, 1]
    four = (e[:, 0] > e[:, 1])[:, None]
    table = np.stack([a, b, np.where(four, (2 * a + b) / 3, (a + b) / 2), np.where(four, (a + 2 * b) / 3, 0)], 1)
    pick = block['bits'][:, None] >> (2 * np.arange(16, dtype=np.uint32)) & 3
    texels = np.take_along_axis(table, pick[..., None].astype(int), 1)
    k = size // 4
    return texels.reshape(k, k, 4, 4, 3).transpose(0, 2, 1, 3, 4).reshape(size, size, 3)


def side_view(p, uv, tri, image, low, high):
    """The fish seen from its left, filling the picture; what is around it repeats its edge."""
    n = PICTURE * 2
    at = (p[:, :2] - low[:2]) / (high[:2] - low[:2]) * n
    out, depth = np.zeros((n, n, 3)), np.full((n, n), -9.)
    size = len(image)
    for a, b, c in tri:
        q = at[[a, b, c]]
        area = (q[1, 0] - q[0, 0]) * (q[2, 1] - q[0, 1]) - (q[2, 0] - q[0, 0]) * (q[1, 1] - q[0, 1])
        if abs(area) < 1e-9:
            continue
        x0, y0 = np.maximum(np.floor(q.min(0) - .5).astype(int), 0)
        x1, y1 = np.minimum(np.ceil(q.max(0) + .5).astype(int), n)
        x, y = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5)
        w1 = ((x - q[0, 0]) * (q[2, 1] - q[0, 1]) - (q[2, 0] - q[0, 0]) * (y - q[0, 1])) / area
        w2 = ((q[1, 0] - q[0, 0]) * (y - q[0, 1]) - (x - q[0, 0]) * (q[1, 1] - q[0, 1])) / area
        w0 = 1 - w1 - w2
        z = w0 * p[a, 2] + w1 * p[b, 2] + w2 * p[c, 2]
        on = (w0 >= -1e-6) & (w1 >= -1e-6) & (w2 >= -1e-6) & (z > depth[y0:y1, x0:x1])
        if not on.any():
            continue
        t = w0[on, None] * uv[a] + w1[on, None] * uv[b] + w2[on, None] * uv[c]
        t = np.clip((t * size).astype(int), 0, size - 1)
        depth[y0:y1, x0:x1][on] = z[on]
        out[y0:y1, x0:x1][on] = image[t[:, 1], t[:, 0]]
    near = ndimage.distance_transform_edt(depth < -8, return_distances=False, return_indices=True)
    out = out[near[0], near[1]] ** 2.2
    return out.reshape(PICTURE, 2, PICTURE, 2, 3).mean((1, 3)) ** (1 / 2.2)


def fewer(p, tri, count, care):
    """Fewer triangles, spending them where there is most to take care of."""
    import pymeshlab as ml
    s = ml.MeshSet(verbose=False)
    s.add_mesh(ml.Mesh(p, tri, v_scalar_array=care))
    s.meshing_remove_duplicate_faces()
    s.meshing_repair_non_manifold_edges()
    s.meshing_decimation_quadric_edge_collapse(
        targetfacenum=int(count), qualitythr=.3, preservenormal=True, preservetopology=False,
        optimalplacement=True, planarquadric=True, planarweight=.0005, qualityweight=True, autoclean=True)
    m = s.current_mesh()
    return m.vertex_matrix(), m.face_matrix().astype(np.int64)


def distant(path, faces):
    from bake import dxt1, mips, pieces
    data = open(path, 'rb').read()
    assert data[:4] == b'SCAN', path
    held, size = struct.unpack('II', data[8:16])
    low, high = np.array(struct.unpack('6f', data[28:52])).reshape(2, 3)
    at = 52 + held * 8
    counts = struct.unpack('%dI' % (held * 2), data[52:at])
    meshes = []
    for points, corners in zip(counts[::2], counts[1::2]):
        v = np.frombuffer(data, VERTEX, points, at)
        at += points * VERTEX.itemsize
        meshes.append((v, np.frombuffer(data, '<u2', corners, at).reshape(-1, 3)))
        at += (corners * 2 + 3) // 4 * 4
    length = sum((w // 4) ** 2 * 8 for w in (size >> k for k in range(16)) if w >= 4)
    skin = data[at:at + length]
    v, tri = meshes[0]
    p, uv = v['p'] / 16384, v['uv'] / 65535
    still = v['part'][tri[:, 0]] != PECTORAL
    picture = side_view(p, uv, tri[still], unpack(skin, size), low, high)
    # Join up what the seams of the texture had parted.
    places, first, back = np.unique(v['p'], axis=0, return_index=True, return_inverse=True)
    # The outline of the fins, above all of the tail, is what tells fish apart.
    care = np.select([v['part'][first] == TAIL, v['part'][first] > 0], [40., 8.], 1.)
    whole = back.ravel()[tri]
    whole = whole[(whole[:, 0] != whole[:, 1]) & (whole[:, 1] != whole[:, 2]) & (whole[:, 2] != whole[:, 0])]
    tree = cKDTree(p)
    meshes = meshes[:2]
    for count in faces:
        q, t = fewer(places / 16384, whole, count, care)
        t = pieces(q, t, .004)
        used, t = np.unique(t, return_inverse=True)
        q, t = q[used], t.reshape(-1, 3)
        out = v[tree.query(q)[1]].copy()
        out['p'] = np.round(np.clip(q, -1.999, 1.999) * 16384)
        out['uv'] = np.round(np.clip((q[:, :2] - low[:2]) / (high[:2] - low[:2]), 0, 1) * 65535)
        meshes.append((out, t))
    heads = b''.join(struct.pack('<II', len(a), b.size) for a, b in meshes)
    body = b''.join(a.tobytes() + b.astype('<u2').tobytes() + b'\0' * (-b.size * 2 % 4) for a, b in meshes)
    head = b'SCAN' + struct.pack('<II', 3, len(meshes)) + data[12:52]
    open(path, 'wb').write(head + heads + body + skin + b''.join(dxt1(m) for m in mips(picture)))
    return picture


if __name__ == '__main__':
    from order import reorder
    book = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'models.json')))
    for name in sys.argv[1:]:
        if name.endswith('.ultra.scan'): continue
        distant(name, book[os.path.basename(name)[:-5]]['faces'][2:])
        reorder(name)
