"""bake.py [NAME...] : turns the scans listed in models.json into the small files the screensavers carry.

Each scan is laid along the engine's fish frame (snout at s=0, tail tip at s=1, +y up, +z to the fish's
right), straightened, simplified, retextured and told which parts are fins."""
import ctypes, json, os, struct, subprocess, sys, tempfile, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from scipy import ndimage, sparse
from scipy.sparse import csgraph
from scipy.spatial import cKDTree
from distant import distant
from order import reorder
from scan import Scan, splat
from fetch import scan_path, fetch, STORE

HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, 'baked'); LOOK = os.path.join(STORE, 'look')
BODY, DORSAL, SOFT, ANAL, TAIL, PECTORAL, PELVIC = range(7)
step01 = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))

def reduce(v, f, count, uv=None):
    """Fewer triangles. With uv (three per face), the seams of the texture are kept."""
    import pymeshlab as ml
    s = ml.MeshSet(verbose=False)
    if uv is None:
        s.add_mesh(ml.Mesh(v, f)); s.meshing_remove_duplicate_faces(); s.meshing_repair_non_manifold_edges()
        s.meshing_decimation_quadric_edge_collapse(targetfacenum=int(count), qualitythr=.4, preservenormal=True, preservetopology=False, optimalplacement=True, planarquadric=True, planarweight=.0005, autoclean=True)
        m = s.current_mesh(); return m.vertex_matrix(), m.face_matrix().astype(np.int64), None
    # The filter only believes coordinates that come with a picture, so go through a file.
    with tempfile.TemporaryDirectory(dir=STORE) as d:
        from PIL import Image
        Image.new('RGB', (4, 4)).save(d + '/t.png'); open(d + '/m.mtl', 'w').write('newmtl m\nmap_Kd t.png\n')
        with open(d + '/m.obj', 'w') as o:
            o.write('mtllib m.mtl\n'); np.savetxt(o, v, 'v %.8f %.8f %.8f'); np.savetxt(o, uv.reshape(-1, 2), 'vt %.8f %.8f'); o.write('usemtl m\n'); t = np.arange(len(f) * 3).reshape(-1, 3) + 1
            np.savetxt(o, np.stack([f + 1, t], 2).reshape(-1, 6), 'f %d/%d %d/%d %d/%d')
        s.load_new_mesh(d + '/m.obj')
        s.meshing_decimation_quadric_edge_collapse_with_texture(targetfacenum=int(count), extratcoordw=.6, preservenormal=True, optimalplacement=False, planarquadric=True)
    m = s.current_mesh(); return m.vertex_matrix(), m.face_matrix().astype(np.int64), m.wedge_tex_coord_matrix().reshape(-1, 3, 2)

def pieces(v, f, least):
    """Drops loose crumbs smaller than a share of the whole area."""
    n = len(v); g = sparse.coo_matrix((np.ones(len(f) * 2), (np.r_[f[:, 0], f[:, 1]], np.r_[f[:, 1], f[:, 2]])), (n, n)); _, label = csgraph.connected_components(g, False)
    area = np.linalg.norm(np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]]), axis=1); total = np.bincount(label[f[:, 0]], area, label.max() + 1); return f[total[label[f[:, 0]]] > least * area.sum()]

class Core:
    """The body without its fins: a solid copy of the fish, opened with a ball that thin parts cannot hold."""
    def __init__(self, p, radius, cell=1 / 320):
        self.cell = cell; self.low = p.min(0) - cell * 8; shape = np.ceil((p.max(0) + cell * 8 - self.low) / cell).astype(int); grid = np.zeros(shape, bool); grid[tuple(self.at(p).T)] = True
        solid = ndimage.binary_closing(grid, iterations=2); hull = np.ones(shape, bool); r = radius / cell
        for axis in range(3): hull &= np.maximum.accumulate(solid, axis) & np.flip(np.maximum.accumulate(np.flip(solid, axis), axis), axis)  # enclosed from every side, even where a mouth is open
        solid = ndimage.binary_fill_holes(solid) | hull
        inside = ndimage.distance_transform_edt(solid) > r; label, n = ndimage.label(inside)
        if n > 1: inside = label == 1 + np.argmax(ndimage.sum(inside, label, range(1, n + 1)))
        self.solid = ndimage.distance_transform_edt(~inside) <= r; self.away = ndimage.distance_transform_edt(~self.solid) * cell
        along = self.solid.any((1, 2)); s = np.nonzero(along)[0]; self.first, self.last = self.low[0] + s[0] * cell, self.low[0] + s[-1] * cell
        self.count = shape[0]; self.s = self.low[0] + (np.arange(shape[0]) + .5) * cell; self.profile = np.full((shape[0], 4), np.nan)
        for i in s:
            y, z = np.nonzero(self.solid[i]); self.profile[i] = self.low[1] + (y.min()) * cell, self.low[1] + (y.max() + 1) * cell, self.low[2] + z.min() * cell, self.low[2] + (z.max() + 1) * cell
        good = ~np.isnan(self.profile[:, 0]); self.profile = np.stack([np.interp(self.s, self.s[good], ndimage.gaussian_filter1d(self.profile[good, k], 3)) for k in range(4)], 1)
    def at(self, p): return np.floor((p - self.low) / self.cell).astype(int)
    def distance(self, p):
        return ndimage.map_coordinates(self.away, ((p - self.low) / self.cell - .5).T, order=1, mode='nearest')
    def slice(self, s): return [np.interp(s, self.s, self.profile[:, k]) for k in range(4)]  # bottom, top, left, right

def stand(scan, info):
    """Puts the scan in the fish frame. Returns a function for positions and one for directions."""
    p, _, _ = scan.points(400000, 3); turn = np.array(info.get('turn', [[-1, 0, 0], [0, 1, 0], [0, 0, -1]]), float)  # ffish.asia scans face -x
    q = p @ turn.T; high, low = q.max(0), q.min(0); size = high[0] - low[0]; q = np.c_[(high[0] - q[:, 0]) / size, (q[:, 1:] - (low[1:] + high[1:]) / 2) / size]
    tilt = np.radians(info.get('tilt', 0)); c, s = np.cos(tilt), np.sin(tilt); lift = lambda a: np.c_[a[:, 0], a[:, 1] + a[:, 0] * np.tan(tilt), a[:, 2]]; q = lift(q)
    core = Core(q, info.get('ball', .016)); b, t, l, r = core.slice(core.s); on = (core.s > core.first + .02) & (core.s < core.last - .02)
    if info.get('straight', True): fit = np.polynomial.Polynomial.fit(core.s[on], ((l + r) / 2)[on], 4, w=np.sqrt((t - b)[on])); end = core.last - .02; slope = fit.deriv()(end)
    else: fit, end, slope = (lambda s: s * 0), 2, 0
    middle = lambda s: np.where(s < end, fit(np.minimum(s, end)), fit(end) + (s - end) * slope)
    mid = on & (core.s > .2) & (core.s < .6); level = np.mean((b + t)[mid] / 2) if not info.get('flat') else 0
    def place(v):
        a = v @ turn.T; a = lift(np.c_[(high[0] - a[:, 0]) / size, (a[:, 1:] - (low[1:] + high[1:]) / 2) / size]); a[:, 2] -= middle(a[:, 0]); a[:, 1] -= level; return a
    def aim(n): a = n @ turn.T; a[:, 0] *= -1; return a
    return place, aim

def shut(v, jaw):
    """Closes a gaping mouth: turns the lower jaw up about its hinge. jaw = s, y, degrees, and the slope of the gape."""
    if not jaw: return v
    hs, hy, angle, slope = jaw; ahead = hs - v[:, 0]; line = hy + slope * ahead  # the middle of the gape runs forward from the hinge
    w = step01(0, 1, ahead / max(hs, 1e-3) * 2.2 + .25) * (ahead > -.2 * hs) * step01(.004, -.004, v[:, 1] - line); a = np.radians(angle) * w; x, y = -(v[:, 0] - hs), v[:, 1] - hy
    out = v.copy(); out[:, 0] = hs - (x * np.cos(a) - y * np.sin(a)); out[:, 1] = hy + x * np.sin(a) + y * np.cos(a); return out

def fins(v, f, info, points):
    """Labels every vertex with its part, its place along the fin (0 at the root), and the ray from the root to it."""
    core = Core(points, info.get('ball', .016), 1 / 256)
    n = len(v); away = core.distance(v); part = np.zeros(n, int); ray = np.zeros((n, 3)); flex = np.zeros(n); s, y, z = v.T; bottom, top, left, right = core.slice(s)
    tail = info.get('tail', core.last - .02); limit = info.get('thin', .008)
    while True:
        thin = (away > limit) & (s > info.get('skip', .06)); keep = thin[f].all(1); g = sparse.coo_matrix((np.ones(keep.sum() * 2), (np.r_[f[keep, 0], f[keep, 1]], np.r_[f[keep, 1], f[keep, 2]])), (n, n)); count, label = csgraph.connected_components(g, False)
        size = np.bincount(label[thin], minlength=count); found = []
        if size.max() < .3 * n or limit > .02: break
        limit *= 1.25  # some skin stands proud of the core and joins the fins together
    for k in np.nonzero(size > max(6, n * .0012))[0]:
        on = thin & (label == k); reach = away[on].max()
        if reach < .02: continue
        if np.median(s[on]) > tail or (away[on & (s > tail)].size and s[on].max() > .97 and s[on].min() > tail - .06): continue  # the tail itself
        root = on & (away < max(.016, np.quantile(away[on], .12))); c = v[root].mean(0); b, t, l, r = (np.interp(c[0], core.s, core.profile[:, j]) for j in range(4)); h = (c[1] - (b + t) / 2) / max(1e-3, (t - b) / 2); side = c[2] / max(1e-3, (r - l) / 2)
        found.append(dict(on=on, root=root, c=c, h=h, side=side, reach=reach, mean=v[on].mean(0)))
    pairs = [q for q in found if abs(q['side']) > .3 and q['h'] < .75 and abs(q['mean'][2]) > .012]; spare = [q for q in found if not any(q is p for p in pairs)]
    for sign in (1, -1):
        mine = sorted((q for q in pairs if q['side'] * sign > 0), key=lambda q: q['c'][0] - .25 * q['h'])
        for i, q in enumerate(mine): q['part'] = PECTORAL if i == 0 and (len(mine) > 1 or q['h'] > -.8 or q['c'][0] < .33) else PELVIC
    under = sorted((q for q in spare if q['h'] <= 0), key=lambda q: q['c'][0])
    for q in spare: q['part'] = (DORSAL if q['c'][0] < .5 else SOFT) if q['h'] > 0 else ANAL if q['c'][0] > .55 or (q is under[-1] and q['c'][0] > .4) else PELVIC
    for q in found: q['part'] = info.get('parts', {}).get('%.2f,%.1f' % (q['c'][0], q['h']), q['part'])
    for q in found:
        if s[q['on']].max() > .95: q['on'] &= s <= tail  # it runs into the tail
        on = q['on']; part[on] = q['part']
        if q['part'] in (PECTORAL, PELVIC):
            axis = v[q['root']] - q['c']; w, e = np.linalg.eigh(axis.T @ axis); along = e[:, 2]; span = np.abs(axis @ along).max(); t = np.clip((v[on] - q['c']) @ along, -span, span)[:, None] * along; root = q['c'] + t
            ray[on] = v[on] - root; far = np.linalg.norm(ray[on], axis=1); flex[on] = np.clip(far / np.quantile(far, .98), 0, 1); q['spread'] = np.degrees(np.arctan2(abs(ray[on][:, 2]).mean(), ray[on][:, 0].mean()))
        else:
            edge = np.where(v[on, 1] > (top[on] + bottom[on]) / 2, top[on], bottom[on]); ray[on, 1] = v[on, 1] - edge; flex[on] = np.clip(np.abs(ray[on, 1]) / max(.02, np.quantile(np.abs(ray[on, 1]), .98)), 0, 1)
    on = (s > tail) & (part == BODY); part[on] = TAIL; b, t, _, _ = (np.interp(tail, core.s, core.profile[:, j]) for j in range(4)); flex[on] = np.clip((s[on] - tail) / (1 - tail), 0, 1); ray[on, 1] = y[on] - (b + t) / 2
    return part, flex, ray, found, core, tail

def rest(v, normal, part, flex, ray, found, angle=28.):
    """Lays the paired fins back to the pose the engine starts from, bending at the root so nothing tears."""
    for q in found:
        if q['part'] != PECTORAL: continue
        on = q['on']; side = np.sign(q['side']); far = ray[on]; now = np.arctan2(np.mean(far[:, 2] * side * flex[on]), np.mean(far[:, 0] * flex[on])); a = (np.radians(angle) - now) * step01(0, .3, flex[on]); c, k = np.cos(a), np.sin(a)
        x, z = far[:, 0], far[:, 2] * side; turned = np.c_[x * c - z * k, far[:, 1], (x * k + z * c) * side]; v[on] += turned - far; ray[on] = turned
        x, z = normal[on, 0], normal[on, 2] * side; normal[on] = np.c_[x * c - z * k, normal[on, 1], (x * k + z * c) * side]

def unwrap(v, n, f, res):
    lib = os.path.join(STORE, 'libunwrap.so')
    if not os.path.exists(lib):
        d = os.path.join(STORE, 'xatlas'); os.makedirs(d, exist_ok=True)
        for file in ('xatlas.cpp', 'xatlas.h'): subprocess.check_call(['curl', '-sSfL', '-A', 'curl/8', '-o', os.path.join(d, file), 'https://raw.githubusercontent.com/jpcy/xatlas/master/source/xatlas/' + file])
        subprocess.check_call(['g++', '-O2', '-shared', '-fPIC', '-std=c++17', '-w', '-I' + d, os.path.join(HERE, 'unwrap.cpp'), os.path.join(d, 'xatlas.cpp'), '-o', lib, '-lpthread'])
    call = ctypes.CDLL(lib).unwrap; pf, pu, pi = (ctypes.POINTER(t) for t in (ctypes.c_float, ctypes.c_uint32, ctypes.c_int)); call.argtypes = [pf, pf, ctypes.c_int, pu, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_float, pu, pf, pu, ctypes.c_int, pi, pi]
    a, b, c = v.astype(np.float32).copy(), n.astype(np.float32).copy(), f.astype(np.uint32).copy(); cap = len(f) * 3; ref, uv, face = np.zeros(cap, np.uint32), np.zeros((cap, 2), np.float32), np.zeros(cap, np.uint32); w, h = ctypes.c_int(), ctypes.c_int(); at = lambda x, t: x.ctypes.data_as(t)
    k = call(at(a, pf), at(b, pf), len(v), at(c, pu), len(f), res, 4, 6., at(ref, pu), at(uv, pf), at(face, pu), cap, ctypes.byref(w), ctypes.byref(h))
    if k < 0: raise SystemExit('unwrapping failed')
    return ref[:k].astype(int), uv[:k].astype(float), face.reshape(-1, 3).astype(int), w.value >> 16, h.value >> 16

def paint(v, n, f, uv, size, points, normals, colours, relief=None):
    """Fills the new texture: each texel takes the photographs' colour at the nearest points that face its way."""
    where, facing, owner = np.zeros((size, size, 3), np.float32), np.zeros((size, size, 3), np.float32), np.zeros((size, size), bool); T = uv[f] * size - .5
    if relief is not None: face = np.zeros_like(owner, int)
    for i in range(len(f)):
        a, b, c = T[i]; x0, y0 = np.floor(T[i].min(0) - 1).astype(int).clip(0); x1, y1 = np.ceil(T[i].max(0) + 1).astype(int).clip(max=size - 1); area = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        if abs(area) < 1e-9 or x1 < x0 or y1 < y0: continue
        X, Y = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1)); u = ((X - a[0]) * (c[1] - a[1]) - (Y - a[1]) * (c[0] - a[0])) / area; w = ((b[0] - a[0]) * (Y - a[1]) - (b[1] - a[1]) * (X - a[0])) / area; r = 1 - u - w
        slack = .75 / max(1e-6, np.sqrt(abs(area))); on = (u > -slack) & (w > -slack) & (r > -slack); sure = (u >= 0) & (w >= 0) & (r >= 0); on &= sure | ~owner[y0:y1 + 1, x0:x1 + 1]
        U, W, R = u[on][:, None], w[on][:, None], r[on][:, None]; where[Y[on], X[on]] = v[f[i, 0]] * R + v[f[i, 1]] * U + v[f[i, 2]] * W; facing[Y[on], X[on]] = n[f[i, 0]] * R + n[f[i, 1]] * U + n[f[i, 2]] * W; owner[Y[sure & on], X[sure & on]] = True
        owner[Y[on], X[on]] |= True
        if relief is not None: face[Y[on], X[on]] = i
    at = np.nonzero(owner); P, N = where[at], facing[at]; out = np.zeros((size, size, 3), np.float32); picked = np.zeros((len(P), 3), np.float32); tree = cKDTree(points, leafsize=24)
    for i in range(0, len(P), 200000):
        d, j = tree.query(P[i:i + 200000], k=10, workers=6); w = 1 / (d + 2e-4) ** 2 * (.02 + np.clip(np.einsum('ijk,ik->ij', normals[j], N[i:i + 200000]), 0, 1)); picked[i:i + 200000] = (colours[j] * w[..., None]).sum(1) / w.sum(1)[:, None]
        if relief is not None:
            from ultra import slopes, unit
            sl = slice(i, i + 200000)
            picked_n = unit((normals[j] * w[..., None]).sum(1))
            relief[at[0][sl], at[1][sl]] = slopes(v, uv, f, face[at[0][sl], at[1][sl]], N[sl], picked_n)
    out[at] = picked; _, near = ndimage.distance_transform_edt(~owner, return_indices=True)
    if relief is not None: relief[:] = relief[near[0], near[1]]
    return out[near[0], near[1]], owner

def dxt1(image):
    """Block compression, four bits a texel, which every graphics card reads directly."""
    h, w = image.shape[:2]; B = image.reshape(h // 4, 4, w // 4, 4, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 3) * 255; mean = B.mean(1, keepdims=True); D = B - mean; cov = np.einsum('bij,bik->bjk', D, D); axis = np.ones((len(B), 3)) / np.sqrt(3)
    for _ in range(8): axis = np.einsum('bij,bj->bi', cov, axis); axis /= np.maximum(np.linalg.norm(axis, axis=1, keepdims=True), 1e-9)
    t = np.einsum('bij,bj->bi', D, axis); lo, hi = t.min(1), t.max(1); inset = (hi - lo) / 32; ends = [mean[:, 0] + axis * (e)[:, None] for e in (hi - inset, lo + inset)]; scale = np.array([31, 63, 31]); best = None
    for _ in range(3):
        q = [np.clip(np.round(e / 255 * scale), 0, scale).astype(int) for e in ends]; code = [(e[:, 0] << 11) | (e[:, 1] << 5) | e[:, 2] for e in q]; swap = code[0] < code[1]; a, b = np.where(swap[:, None], q[1], q[0]), np.where(swap[:, None], q[0], q[1]); A, C = a / scale * 255, b / scale * 255
        table = np.stack([A, C, (2 * A + C) / 3, (A + 2 * C) / 3], 1); err = ((B[:, :, None] - table[:, None]) ** 2).sum(-1); pick = err.argmin(-1); cost = err.min(-1).sum(-1); data = (np.maximum(*code), np.minimum(*code), pick, cost)
        if best is None: best = list(data)
        else:
            better = cost < best[3]
            for i in range(4): best[i] = np.where(better.reshape(-1, *[1] * (best[i].ndim - 1)), data[i], best[i])
        weight = np.array([1, 0, 2 / 3, 1 / 3])[pick]; aa, bb, ab = (weight ** 2).sum(1), ((1 - weight) ** 2).sum(1), (weight * (1 - weight)).sum(1); det = aa * bb - ab * ab; ok = det > 1e-3; x, y = (B * weight[..., None]).sum(1), (B * (1 - weight)[..., None]).sum(1); d = np.where(ok, det, 1)[:, None]
        ends = [np.where(ok[:, None], np.clip((x * bb[:, None] - y * ab[:, None]) / d, 0, 255), A), np.where(ok[:, None], np.clip((y * aa[:, None] - x * ab[:, None]) / d, 0, 255), C)]
    c0, c1, pick = best[:3]; flat = c0 == c1; pick = np.where(flat[:, None], 0, pick); bits = (pick.astype(np.uint32) << (2 * np.arange(16, dtype=np.uint32))).sum(1).astype(np.uint32); out = np.empty(len(B), np.dtype([('a', '<u2'), ('b', '<u2'), ('i', '<u4')])); out['a'], out['b'], out['i'] = c0, c1, bits; return out.tobytes()

def mips(image):
    out = [image]; light = image ** 2.2
    while light.shape[0] > 4: k = light.shape[0] // 2; light = light.reshape(k, 2, k, 2, 3).mean((1, 3)); out.append(light ** (1 / 2.2))
    return out

def lift(image):
    # Dark skins photographed for a catalogue vanish under water, so bring them up without whitening what is pale.
    light = np.clip(image, 0, 1) ** 2.2; middle = np.median(light[::4, ::4] @ [.3, .59, .11]); gain = np.clip((.18 / max(middle, .01)) ** .8, 1, 2.6); return (light * gain / (1 + light * (gain - 1))) ** (1 / 2.2)
def split(v, f, uvw, extra):
    """One vertex for each different pairing of position and texture coordinate."""
    key = np.c_[f.reshape(-1, 1), np.round(uvw.reshape(-1, 2) * 65535).astype(int)]; u, first, back = np.unique(key, axis=0, return_index=True, return_inverse=True); at = u[:, 0]; return [a[at] for a in extra], u[:, 1:], back.ravel().reshape(-1, 3)

def pack(v, n, uv, part, flex, ray):
    out = np.zeros(len(v), np.dtype([('p', '<i2', 3), ('uv', '<u2', 2), ('ray', '<i2', 3), ('n', 'i1', 3), ('part', 'u1'), ('flex', 'u1'), ('pad', 'u1', 3)])); out['p'] = np.round(np.clip(v, -1.999, 1.999) * 16384); out['uv'] = uv; out['ray'] = np.round(np.clip(ray, -1.999, 1.999) * 16384); n = n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9); out['n'] = np.round(n * 127); out['part'] = part; out['flex'] = np.round(flex * 255); return out.tobytes()

COLOUR = np.array([[.6, .6, .6], [1, .3, .2], [1, .7, .1], [.2, .8, .3], [.2, .5, 1], [1, .2, .9], [.1, .9, .9]])
def bake(name, info, quick=False, close=False):
    began = time.time(); scan = Scan(scan_path(info['scan'])); place, aim = stand(scan, info); v, f = scan.weld(); f = pieces(v, f, .0008); v = shut(place(v), info.get('jaw')); size = info.get('texture', 1024); faces = info.get('faces', [9000, 2400, 420, 130])
    if close:
        faces, size = ([25000], 1152) if size == 1024 else ([12000], 576)
        size = info.get('ultra', size)
    P, N, C = scan.points(2500000 if quick else 5000000); P, N = shut(place(P), info.get('jaw')), aim(N); N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)
    V, F, _ = reduce(v, f, faces[0]); a, b, c = (V[F[:, i]] for i in range(3)); flat = np.cross(b - a, c - a); normal = np.zeros_like(V)
    for i in range(3): np.add.at(normal, F[:, i], flat)
    normal /= np.maximum(np.linalg.norm(normal, axis=1, keepdims=True), 1e-9)
    if np.mean(np.einsum('ij,ij->i', N[cKDTree(P[::50]).query(V)[1] * 50], normal)) < 0: F = F[:, ::-1]; normal *= -1
    tree = cKDTree(P[::4]); _, j = tree.query(V, k=24, workers=6); near = N[::4][j]; w = np.clip(np.einsum('ijk,ik->ij', near, normal) - .2, 0, 1); soft = (near * w[..., None]).sum(1); normal = np.where(w.sum(1, keepdims=True) > 1, soft / np.maximum(np.linalg.norm(soft, axis=1, keepdims=True), 1e-9), normal)
    part, flex, ray, found, core, tail = fins(V, F, info, P[::3]); C = C.copy()
    if 'eye' in info and info['eye'][2] > 0:
        # A dead eye is clouded: draw the pupil dark again and keep the photographed iris.
        es, ey, er = info['eye'][:3]; d = np.hypot(P[:, 0] - es, P[:, 1] - ey) / er; on = d < 1; on &= np.abs(P[:, 2]) > np.abs(P[on, 2]).max() - 2 * er; pupil = info.get('pupil', .52); k = step01(pupil + .06, pupil - .06, d[on])[:, None]; C[on] = C[on] * (1 - k) + np.array([.015, .016, .022]) * k
    report = '%-12s body to %.2f, tail from %.2f; ' % (name, core.last, tail) + ' '.join('%s@%.2f,%.1f%s' % (['body', 'dorsal', 'soft', 'anal', 'tail', 'PECT', 'pelv'][q['part']], q['c'][0], q['h'], '(%.0f)' % q['spread'] if 'spread' in q else '') for q in sorted(found, key=lambda q: q['c'][0]))
    os.makedirs(LOOK, exist_ok=True); from PIL import Image, ImageDraw
    if quick:
        W, H, k = 1000, 560, 940; mid = np.array([.5, 0, 0]); side = splat(np.c_[P[:, 0], P[:, 1], -P[:, 2]], C, (1, 0, 0), (0, 1, 0), W, H, mid, k); other = COLOUR[part[cKDTree(V).query(P[::3], workers=6)[1]]].astype(np.float32); marks = splat(np.c_[P[::3, 0], P[::3, 1], -P[::3, 2]], other * (.55 + .45 * np.abs(N[::3, 2:3])), (1, 0, 0), (0, 1, 0), W, H, mid, k); under = splat(P[::3], other, (1, 0, 0), (0, 0, -1), W, H, mid, k)
        im = Image.fromarray(np.concatenate([side, np.concatenate([marks[::2, ::2], under[::2, ::2]], 1)])); draw = ImageDraw.Draw(im)
        for i in range(0, 101, 5): x = 500 + (i / 100 - .5) * k; draw.line([(x, 0), (x, H)], fill=(90, 90, 40) if i % 10 else (150, 150, 60)); draw.text((x + 2, 2), '%.2f' % (i / 100), fill=(255, 255, 0))
        for i in range(-6, 7): y = 280 - i * .05 * k; draw.line([(0, y), (W, y)], fill=(90, 90, 40)); draw.text((2, y), '%.2f' % (i * .05), fill=(255, 255, 0))
        draw.text((60, H - 14), report, fill=(120, 255, 120)); im.save(os.path.join(LOOK, name + '.jpg'), quality=90)
        k, W = 2000, 520; near = P[:, 0] < .27; head = Image.fromarray(splat(np.c_[P[near, 0], P[near, 1], -P[near, 2]], C[near], (1, 0, 0), (0, 1, 0), W, W, np.array([.125, 0, 0]), k)); draw = ImageDraw.Draw(head)
        for i in range(0, 26): x = W / 2 + (i * .01 - .125) * k; draw.line([(x, 0), (x, W)], fill=(150, 150, 60) if i % 5 == 0 else (80, 80, 40)); i % 5 or draw.text((x + 2, 2), '%.2f' % (i * .01), fill=(255, 255, 0))
        for i in range(-12, 13): y = W / 2 - i * .01 * k; draw.line([(0, y), (W, y)], fill=(150, 150, 60) if i % 5 == 0 else (80, 80, 40)); i % 5 or draw.text((2, y), '%.2f' % (i * .01), fill=(255, 255, 0))
        draw.text((60, W - 14), name, fill=(120, 255, 120)); head.save(os.path.join(LOOK, name + '-head.jpg'), quality=90); return report
    ref, uv, UF, atlases, charts = unwrap(V, normal, F, size); U, UN = V[ref], normal[ref]
    relief = np.zeros((size, size, 2), np.float32) if close else None
    image, owner = paint(U, UN, UF, uv, size, P, N, C, relief)
    image = lift(image)
    rest(V, normal, part, flex, ray, found, info.get('spread', 28.))
    if close:
        from ultra import save
        path = os.path.join(OUT, name + '.ultra.scan')
        length = save(path, info, image, relief, [a[ref] for a in (V, normal, part, flex, ray)], uv, UF)
        return report + ' | %d triangles, %d texels across, %.0f KB, %.0f s' % (len(F), size, length / 1024, time.time() - began)
    levels = []; wedge = uv[UF]; geometry = (V, F)
    for i, count in enumerate(faces[:2]):
        if i == 0: X = [V, normal, part, flex, ray]; g, w = F, wedge
        else:
            lv, g, w = reduce(V, F, count, wedge); j = cKDTree(V).query(lv)[1]; X = [lv, normal[j], part[j], flex[j], ray[j]]
        X, tex, g = split(X[0], g, w, X); levels.append((X, tex, g))
    levels_out = b''; heads = b''
    for X, tex, g in levels:
        if len(X[0]) > 65535: raise SystemExit(name + ' has too many vertices')
        heads += struct.pack('<II', len(X[0]), g.size); levels_out += pack(X[0], X[1], tex, X[2], X[3], X[4]) + g.astype('<u2').tobytes() + b'\0' * (-g.size * 2 % 4)
    chain = [dxt1(m) for m in mips(image)]; eye = info.get('eye', [0, 0, 0]); eye = [0, 0, 0] if info.get('dry') else eye; low, high = V.min(0), V.max(0)
    data = b'SCAN' + struct.pack('<IIIfff', 2, len(levels), size, *eye[:3]) + struct.pack('<ffffff', *low, *high) + heads + levels_out + b''.join(chain); os.makedirs(OUT, exist_ok=True); open(os.path.join(OUT, name + '.scan'), 'wb').write(data)
    distant(os.path.join(OUT, name + '.scan'), faces[2:]); reorder(os.path.join(OUT, name + '.scan'))
    Image.fromarray((image * 255).astype(np.uint8)).save(os.path.join(LOOK, name + '-skin.jpg'), quality=88)
    return report + ' | %s triangles, %d charts, texture %.0f%% full, %.0f KB, %.0f s' % ('/'.join(str(len(g)) for _, _, g in levels), charts, owner.mean() * 100, len(data) / 1024, time.time() - began)

def job(a):
    try: return bake(*a)
    except BaseException as e:
        import traceback; return '%s FAILED: %s' % (a[0], traceback.format_exc()[-500:])
if __name__ == '__main__':
    from concurrent.futures import ProcessPoolExecutor
    book = json.load(open(os.path.join(HERE, 'models.json'))); names = [a for a in sys.argv[1:] if a not in ('--look', '--ultra')] or list(book); fetch([book[n]['scan'] for n in names])
    with ProcessPoolExecutor(int(os.environ.get('JOBS', 5))) as ex:
        for line in ex.map(job, [(n, book[n], '--look' in sys.argv, '--ultra' in sys.argv) for n in names]): print(line, flush=True)
