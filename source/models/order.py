#!/usr/bin/env python3
"""Puts the triangles of a mesh in an order that graphics cards draw quickly.

A card keeps the last few vertices it worked out. Triangles that share them
should follow each other, or every vertex is worked out several times over.
(Sander, Nehab and Barczak, "Fast Triangle Reordering for Vertex Locality",
2007.) bake.py calls this; run by itself it reorders finished files in place.

  order.py baked/NAME.scan...
"""
import struct
import sys

import numpy as np

CACHE = 16


def order(triangles, count):
    """Returns the triangles reordered, and the old index of each new vertex."""
    tri = np.asarray(triangles).reshape(-1, 3)
    users = [[] for _ in range(count)]
    for t, corners in enumerate(tri.tolist()):
        for v in corners:
            users[v].append(t)
    corners = tri.tolist()
    left = [len(u) for u in users]
    stamp, clock = [0] * count, CACHE + 1
    done, out, dead, scan, fan = [False] * len(corners), [], [], 0, 0
    while fan >= 0:
        ring = []
        for t in users[fan]:
            if done[t]:
                continue
            done[t] = True
            out.append(corners[t])
            for v in corners[t]:
                dead.append(v)
                ring.append(v)
                left[v] -= 1
                if clock - stamp[v] > CACHE:
                    stamp[v] = clock
                    clock += 1
        # Next, the neighbour that has been held longest and will still be
        # there when all its triangles are drawn.
        fan, best = -1, -1
        for v in ring:
            if left[v] > 0:
                age = clock - stamp[v]
                score = age if age + 2 * left[v] <= CACHE else 0
                if score > best:
                    fan, best = v, score
        while fan < 0 and dead:
            v = dead.pop()
            if left[v] > 0:
                fan = v
        while fan < 0 and scan < count:
            if left[scan] > 0:
                fan = scan
            scan += 1
    out = np.array(out)
    # Vertices are then stored in the order they are first needed.
    flat = out.ravel()
    kept, first = np.unique(flat, return_index=True)
    old = kept[np.argsort(first)]
    new = np.zeros(count, int)
    new[old] = np.arange(len(old))
    return new[out], old


def reorder(path):
    data = open(path, 'rb').read()
    assert data[:4] == b'SCAN', path
    levels = struct.unpack('I', data[8:12])[0]
    at = 52 + levels * 8
    counts = struct.unpack('%dI' % (levels * 2), data[52:at])
    heads, meshes = b'', b''
    for points, corners in zip(counts[::2], counts[1::2]):
        vertices = np.frombuffer(data, 'V24', points, at)
        at += points * 24
        indices = np.frombuffer(data, '<u2', corners, at)
        at += (corners * 2 + 3) // 4 * 4
        tri, old = order(indices, points)
        assert len(tri) * 3 == corners
        heads += struct.pack('<II', len(old), corners)
        meshes += vertices[old].tobytes() + tri.astype('<u2').tobytes() + b'\0' * (-corners * 2 % 4)
    open(path, 'wb').write(data[:52] + heads + meshes + data[at:])


if __name__ == '__main__':
    for name in sys.argv[1:]:
        if name.endswith('.ultra.scan'): continue  # already ordered before packing
        reorder(name)
