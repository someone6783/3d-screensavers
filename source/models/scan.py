"""Reading a photogrammetry scan: its triangles, its photographs, and points sampled from both."""
import json, struct, io
import numpy as np
from PIL import Image

KIND = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
WIDTH = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}

class Scan:
    """vertices (n,3), faces (m,3), uv (n,2), image index per face, images as float sRGB arrays."""
    def __init__(self, path):
        data = open(path, 'rb').read()
        if data[:4] != b'glTF': raise SystemExit(path + ' is not a binary glTF file')
        size, _ = struct.unpack_from('<II', data, 12); doc = json.loads(data[20:20 + size]); blob = data[20 + size + 8:]
        def view(i):
            v = doc['bufferViews'][i]; at = v.get('byteOffset', 0); return blob[at:at + v['byteLength']], v.get('byteStride')
        def accessor(i):
            a = doc['accessors'][i]; raw, stride = view(a['bufferView']); kind = np.dtype(KIND[a['componentType']]); w = WIDTH[a['type']]
            at = a.get('byteOffset', 0); step = kind.itemsize * w
            if stride and stride != step:
                rows = np.frombuffer(raw, np.uint8, offset=at)[: (a['count'] - 1) * stride + step]
                index = (np.arange(a['count'])[:, None] * stride + np.arange(step)[None]).ravel()
                return np.frombuffer(rows[index].tobytes(), kind).reshape(-1, w)
            return np.frombuffer(raw, kind, a['count'] * w, at).reshape(-1, w)
        images = {}
        def picture(material):
            m = doc['materials'][material]; t = m.get('pbrMetallicRoughness', {}).get('baseColorTexture') or m.get('emissiveTexture')
            if not t:
                e = m.get('extensions', {}).get('KHR_materials_pbrSpecularGlossiness', {}); t = e.get('diffuseTexture')
            if not t: return None
            source = doc['textures'][t['index']]['source']
            if source not in images:
                raw, _ = view(doc['images'][source]['bufferView']); images[source] = np.asarray(Image.open(io.BytesIO(raw)).convert('RGB'))
            return source
        V, F, T, M, base = [], [], [], [], 0
        def walk(i, parent):
            nonlocal base
            n = doc['nodes'][i]; local = np.eye(4)
            if 'matrix' in n: local = np.array(n['matrix'], float).reshape(4, 4).T
            else:
                x, y, z, w = n.get('rotation', [0, 0, 0, 1])
                local[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * np.array(n.get('scale', [1, 1, 1]))
                local[:3, 3] = n.get('translation', [0, 0, 0])
            world = parent @ local
            if 'mesh' in n:
                for p in doc['meshes'][n['mesh']]['primitives']:
                    if p.get('mode', 4) != 4 or 'TEXCOORD_0' not in p['attributes'] or 'material' not in p: continue
                    v = accessor(p['attributes']['POSITION']).astype(float); f = accessor(p['indices']).astype(np.int64).reshape(-1, 3)
                    image = picture(p['material'])
                    if len(f) <= 12 or image is None: continue   # the maker's signature cube
                    V.append(v @ world[:3, :3].T + world[:3, 3]); F.append(f + base); T.append(accessor(p['attributes']['TEXCOORD_0']).astype(float)); M.append(np.full(len(f), image)); base += len(v)
            for c in n.get('children', []): walk(c, world)
        for i in doc['scenes'][doc.get('scene', 0)]['nodes']: walk(i, np.eye(4))
        self.v, self.f, self.uv, self.m, self.images = np.concatenate(V), np.concatenate(F), np.concatenate(T), np.concatenate(M), images

    def weld(self):
        """Join the vertices that the texture seams split. Returns positions and faces only."""
        span = np.ptp(self.v, axis=0).max(); key = np.round(self.v / span * 2e6).astype(np.int64)
        _, first, back = np.unique(key, axis=0, return_index=True, return_inverse=True)
        f = back.ravel()[self.f]; keep = (f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 2] != f[:, 0])
        return self.v[first], f[keep]

    def points(self, count, seed=1):
        """Evenly scattered points: position, face normal, colour 0..1 (sRGB)."""
        a, b, c = (self.v[self.f[:, i]] for i in range(3)); n = np.cross(b - a, c - a); area = np.linalg.norm(n, axis=1); rng = np.random.default_rng(seed)
        want = area / area.sum() * count; each = np.floor(want).astype(int); each += rng.random(len(each)) < want - each; face = np.repeat(np.arange(len(each)), each)
        r = rng.random((len(face), 2)); flip = r.sum(1) > 1; r[flip] = 1 - r[flip]; w = np.c_[1 - r.sum(1), r]
        p = (a[face] * w[:, :1] + b[face] * w[:, 1:2] + c[face] * w[:, 2:]); t = np.einsum('ij,ijk->ik', w, self.uv[self.f[face]])
        colour = np.zeros((len(face), 3), np.float32); image = self.m[face]
        for k, picture in self.images.items():
            on = image == k
            if not on.any(): continue
            h, wide = picture.shape[:2]; x = (t[on, 0] % 1) * wide - .5; y = (t[on, 1] % 1) * h - .5; x0 = np.floor(x).astype(int); y0 = np.floor(y).astype(int); fx = (x - x0)[:, None]; fy = (y - y0)[:, None]
            at = lambda i, j: picture[np.clip(j, 0, h - 1), np.clip(i, 0, wide - 1)].astype(np.float32)
            colour[on] = ((at(x0, y0) * (1 - fx) + at(x0 + 1, y0) * fx) * (1 - fy) + (at(x0, y0 + 1) * (1 - fx) + at(x0 + 1, y0 + 1) * fx) * fy) / 255
        return p.astype(np.float32), (n[face] / np.maximum(area[face], 1e-30)[:, None]).astype(np.float32), colour

def splat(p, c, right, up, width, height, middle, scale, shade=None):
    """Points drawn nearest-first into a picture, for looking at a scan without a graphics card."""
    right, up = np.array(right, float), np.array(up, float); toward = np.cross(right, up); q = p - middle
    x = np.floor(q @ right * scale + width / 2).astype(int); y = np.floor(height / 2 - q @ up * scale).astype(int); z = q @ toward
    on = (x >= 0) & (x < width) & (y >= 0) & (y < height); at = y[on] * width + x[on]; order = np.lexsort((z[on], at)); at = at[order]; last = np.r_[at[1:] != at[:-1], True]
    out = np.full((height * width, 3), .16, np.float32); col = c[on][order][last]
    out[at[last]] = col if shade is None else col * shade[on][order][last][:, None]
    return (np.clip(out, 0, 1).reshape(height, width, 3) * 255).astype(np.uint8)
