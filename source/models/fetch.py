"""fetch.py PREFIX... : downloads scans (first letters of their Sketchfab id) and records who made them.

The files come from Objaverse, a public mirror of openly licensed Sketchfab models, so no account is needed."""
import gzip, json, os, sys, urllib.request
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__)); STORE = os.path.join(HERE, '..', 'build', 'models'); MIRROR = 'https://huggingface.co/datasets/allenai/objaverse/resolve/main/'

def get(url): return urllib.request.urlopen(urllib.request.Request(url, headers={'User-Agent': 'curl/8'}), timeout=120).read()
def index():
    path = os.path.join(STORE, 'paths.json.gz')
    if not os.path.exists(path): os.makedirs(STORE, exist_ok=True); open(path, 'wb').write(get(MIRROR + 'object-paths.json.gz'))
    return json.load(gzip.open(path))
def scan_path(prefix): return os.path.join(STORE, 'glb', prefix + '.glb')
def fetch(prefixes):
    os.makedirs(os.path.join(STORE, 'glb'), exist_ok=True); paths = None; about_path = os.path.join(STORE, 'about.json'); about = json.load(open(about_path)) if os.path.exists(about_path) else {}
    need = [p for p in prefixes if not os.path.exists(scan_path(p)) or p not in about]
    if need: paths = index()
    def one(p):
        full = [k for k in paths if k.startswith(p)]
        if len(full) != 1: return p, None, '%d scans start with that' % len(full)
        try:
            if not os.path.exists(scan_path(p)):
                data = get(MIRROR + paths[full[0]]); open(scan_path(p) + '.part', 'wb').write(data); os.rename(scan_path(p) + '.part', scan_path(p))
            m = json.loads(get('https://api.sketchfab.com/v3/models/' + full[0]))
            return p, dict(uid=full[0], name=m['name'], author=m['user']['displayName'], licence=m['license']['label'] if m.get('license') else '?', page='https://sketchfab.com/3d-models/' + full[0]), ''
        except Exception as e: return p, None, repr(e)[:90]
    with ThreadPoolExecutor(8) as ex:
        for p, a, error in ex.map(one, need):
            if a: about[p] = a
            else: print(p, 'FAILED:', error)
    json.dump(about, open(about_path, 'w'), indent=1, ensure_ascii=False); return about
if __name__ == '__main__':
    about = fetch(sys.argv[1:])
    for p in sys.argv[1:]:
        if p in about: print(p, about[p]['name'], '|', about[p]['author'], '|', about[p]['licence'], '| %.0f MB' % (os.path.getsize(scan_path(p)) / 1e6))
