"""Baker verdenskartet: ekte land og regioner (Natural Earth) og ekte høyder (Terrarium) blir til provinser og pikselkunst.

Kjør: python3 bak_kart.py <mappe med geojson> <mappe til høydefliser> <mappe med flagg-svg> <ut-mappe>
"""
import heapq, json, math, os, random, sys, unicodedata, urllib.request, zlib
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as nd
from unidecode import unidecode

NE, HOYDE, FLAGG, UT = sys.argv[1:5]
W, H = 5120, 2560          # største nivå. De andre er halvparten og en fjerdedel
R = W / (2 * math.pi)
LON0 = -169.0              # datolinjen ligger i Beringstredet
random.seed(4); rng = np.random.default_rng(4)
def miller(lat): return 1.25 * np.log(np.tan(np.pi / 4 + 0.4 * np.radians(lat)))
TOPP = miller(83.6)
def px(lon): return ((np.asarray(lon, float) - LON0) % 360) / 360 * W
def py(lat): return (TOPP - miller(np.clip(np.asarray(lat, float), -89, 89))) * R
def bredde(y): return np.degrees((np.arctan(np.exp((TOPP - np.asarray(y, float) / R) / 1.25)) - np.pi / 4) / 0.4)
def les(n): return json.load(open(f'{NE}/{n}.geojson'))['features']
def ringer(g):
    if not g: return
    for p in ([g['coordinates']] if g['type'] == 'Polygon' else g['coordinates']): yield p
def ren(s):  # skriften har bare latin-1
    return ''.join(c if ord(c) < 256 else unidecode(c) for c in unicodedata.normalize('NFC', s or '')).strip()

# ------------------------------------------------------------- land og regioner
SLA = {'SOL': 'SOM', 'CYN': 'CYP', 'ESB': 'CYP', 'WSB': 'CYP', 'ALD': 'FIN', 'KAB': 'KAZ', 'KAS': 'IND', 'USG': 'CUB', 'HKG': 'CHN', 'MAC': 'CHN', 'GGY': 'GBR', 'JEY': 'GBR', 'IMN': 'GBR', 'GIB': 'GBR',
       'FLK': 'GBR', 'PRI': 'USA', 'VIR': 'USA', 'NCL': 'FRA', 'GRL': 'DNK', 'FRO': 'DNK', 'SGS': 'GBR', 'VAT': 'ITA', 'SMR': 'ITA', 'MCO': 'FRA', 'LIE': 'CHE', 'AND': 'ESP', 'ABW': 'NLD', 'CUW': 'NLD'}
UTELATT = {'ATA', 'ATF', 'HMD', 'CLP', 'CSI', 'ATC', 'PGA', 'IOA', 'UMI', 'PCN', 'BMU', 'SHN', 'SPM', 'NFK', 'WLF', 'PYF', 'COK', 'NIU', 'TUV', 'TON', 'KIR', 'MHL', 'FSM', 'NRU', 'PLW', 'GUM', 'MNP', 'ASM', 'WSM', 'IOT',
           'AIA', 'BLM', 'MAF', 'SXM', 'MSR', 'VGB', 'KNA', 'ATG', 'DMA', 'GRD', 'LCA', 'VCT', 'BRB', 'CYM', 'TCA', 'MDV'}
reg = []; navn = []; land = []
for f in les('ne_10m_admin_1_states_provinces'):
    p = f['properties']; t = p['adm0_a3']
    if p['name'] in ('Crimea', 'Sevastopol'): t = 'UKR'
    t = SLA.get(t, t)
    if t in UTELATT or not f['geometry']: continue
    i = len(navn); navn.append(ren(p.get('name_en') or p['name'] or p['admin'])); land.append(t)
    for poly in ringer(f['geometry']):
        a = np.array(poly[0])[:, :2]; x = px(a[:, 0]); y = py(a[:, 1])
        if x.max() - x.min() > W / 2: x = np.where(x < W / 2, x + W, x)
        ar = abs(np.dot(x, np.roll(y, 1)) - np.dot(y, np.roll(x, 1))) / 2
        reg.append((ar, i, x, y))
reg.sort(key=lambda r: -r[0])
im = Image.new('I', (W, H), 0); d = ImageDraw.Draw(im)
for ar, i, x, y in reg:
    if ar < 5: continue
    for s in ((0, -W) if x.max() >= W else (0,)): d.polygon(list(zip((x + s).tolist(), y.tolist())), fill=i + 1)
A = np.array(im, np.int32)
im = Image.new('L', (W, H), 0); d = ImageDraw.Draw(im)
for f in les('ne_50m_lakes'):
    if f['properties']['scalerank'] > 4: continue
    for poly in ringer(f['geometry']):
        a = np.array(poly[0])[:, :2]; d.polygon(list(zip(px(a[:, 0]).tolist(), py(a[:, 1]).tolist())), fill=1)
        for hull in poly[1:]:
            a = np.array(hull)[:, :2]; d.polygon(list(zip(px(a[:, 0]).tolist(), py(a[:, 1]).tolist())), fill=0)
SJO = np.array(im) > 0
A[SJO] = 0
print('land', (A > 0).mean())

# ------------------------------------------------------------- høyder
def flis(q):
    z, x, y = q; f = f'{HOYDE}/{z}_{x}_{y}.png'
    if not os.path.exists(f):
        for n in range(4):
            try: b = urllib.request.urlopen(f'https://s3.amazonaws.com/elevation-tiles-prod/terrarium/{z}/{x}/{y}.png', timeout=30).read(); break
            except Exception:
                if n == 3: raise
        open(f, 'wb').write(b)
    return x, y, np.array(Image.open(f).convert('RGB'))
Z = 4; N = 256 << Z; E = np.zeros((N, N), np.float32)
with ThreadPoolExecutor(24) as ex:
    for x, y, a in ex.map(flis, [(Z, x, y) for x in range(1 << Z) for y in range(1 << Z)]):
        E[y * 256:y * 256 + 256, x * 256:x * 256 + 256] = a[..., 0] * 256. + a[..., 1] + a[..., 2] / 256. - 32768
lon = LON0 + (np.arange(W) + 0.5) / W * 360; lat = bredde(np.arange(H) + 0.5)
mx = ((lon + 180) % 360) / 360 * N; my = (1 - np.arcsinh(np.tan(np.radians(lat))) / np.pi) / 2 * N
hoyde = nd.map_coordinates(E, np.meshgrid(np.clip(my, 0, N - 1), mx, indexing='ij'), order=1, mode='grid-wrap').astype(np.float32)
del E
LAT = np.repeat(lat[:, None], W, 1).astype(np.float32)

# ------------------------------------------------------------- provinser
eier = np.array([''] + land); 
lon2 = np.repeat(((lon + 180) % 360 - 180)[None], H, 0).astype(np.float32)
europa = (lon2 > -12) & (lon2 < 40) & (LAT > 35) & (LAT < 61)
def maal(cx, cy):
    lo = (LON0 + cx / W * 360 + 180) % 360 - 180; la = float(bredde(cy))
    if -12 < lo < 40 and 35 < la < 61: return 560, 240
    if 124 < lo < 147 and 30 < la < 46: return 620, 260
    if la > 72: return 26000, 6000
    if la > 60: return (8000, 2500) if not 3 < lo < 32 else (1150, 420)
    if la < -15 and 112 < lo < 155: return 5000, 1800
    if la > 48: return 4200, 1500
    return 2100, 900
def par(a, b):
    m = (a != b) & (a > 0) & (b > 0); return np.stack([a[m], b[m]], 1)
def naboer(L, minst=1):
    q = np.concatenate([par(L[:, :-1], L[:, 1:]), par(L[:-1], L[1:]), par(L[:, -1:], L[:, :1])]); q.sort(1)
    u, n = np.unique(q, axis=0, return_counts=True); ut = defaultdict(set)
    for (a, b), c in zip(u.tolist(), n.tolist()):
        if c >= minst: ut[a].add(b); ut[b].add(a)
    return ut
n = len(eier); areal = np.bincount(A.ravel(), minlength=n).astype(float)
yy, xx = np.mgrid[0:H, 0:W]; cx = np.bincount(A.ravel(), xx.ravel(), n) / np.maximum(areal, 1); cy = np.bincount(A.ravel(), yy.ravel(), n) / np.maximum(areal, 1)
nab = naboer(A); til = np.arange(n)
def rot(i):
    while til[i] != i: til[i] = til[til[i]]; i = til[i]
    return i
ko = [(areal[i], i) for i in range(1, n) if areal[i]]; heapq.heapify(ko); storst = areal.copy()
per = defaultdict(set)
for i in range(1, n):
    if areal[i]: per[eier[i]].add(i)
while ko:
    a, i = heapq.heappop(ko)
    if til[i] != i or a != areal[i]: continue
    if a >= maal(cx[i], cy[i])[1]: continue
    k = {rot(j) for j in nab[i]} - {i}; k = [j for j in k if eier[j] == eier[i]]
    if k: j = min(k, key=lambda j: areal[j])
    else:
        k = [j for j in per[eier[i]] if j != i and til[j] == j]
        if not k: continue
        j = min(k, key=lambda j: math.hypot(cx[j] - cx[i], cy[j] - cy[i]))
        if math.hypot(cx[j] - cx[i], cy[j] - cy[i]) > (60 if a > 250 else 160 if a > 40 else 500): continue
    s = areal[i] + areal[j]; cx[j] = (cx[i] * areal[i] + cx[j] * areal[j]) / s; cy[j] = (cy[i] * areal[i] + cy[j] * areal[j]) / s; areal[j] = s
    if storst[i] > storst[j]: storst[j] = storst[i]; navn[j - 1] = navn[i - 1]
    til[i] = j; nab[j] |= nab[i]; per[eier[i]].discard(i); heapq.heappush(ko, (s, j))
L = np.array([rot(i) if i else 0 for i in range(n)])[A]
# store regioner deles, med ujevne grenser
stoy = lambda s: nd.gaussian_filter(rng.standard_normal((H, W), np.float32), s, mode=('nearest', 'wrap'))
vx = stoy(7); vx *= 9 / vx.std(); vy = stoy(7); vy *= 9 / vy.std()
Pnavn = ['']; Peier = ['']; P = np.zeros((H, W), np.int32); boks = nd.find_objects(L)
KANT = ['North', 'East', 'South', 'West']
for i, b in enumerate(boks, 1):
    if b is None: continue
    m = L[b] == i; ar = m.sum(); mal, minst = maal(cx[i], cy[i]); k = max(1, round(ar / mal)) if ar > 1.6 * mal else 1; ut = P[b]; base = len(Pnavn)
    if k == 1: ut[m] = base; Pnavn.append(navn[i - 1]); Peier.append(eier[i]); continue
    y, x = np.nonzero(m); pt = np.stack([x + vx[b][m], y + vy[b][m]], 1).astype(np.float32); u = pt[rng.choice(len(pt), min(len(pt), 4000), False)]; c = u[rng.choice(len(u), k, False)]
    for _ in range(25):
        v = ((u[:, None] - c[None]) ** 2).sum(2).argmin(1)
        for j in range(k):
            if (v == j).any(): c[j] = u[v == j].mean(0)
    v = np.concatenate([((q[:, None] - c[None]) ** 2).sum(2).argmin(1) for q in np.array_split(pt, max(1, len(pt) // 20000))])
    ut[y, x] = base + v; mid = c.mean(0)
    for j in range(k): 
        dx, dy = c[j] - mid; r = 'East' if abs(dx) > abs(dy) and dx > 0 else 'West' if abs(dx) > abs(dy) else 'South' if dy > 0 else 'North'
        Pnavn.append(f'{r} {navn[i - 1]}'); Peier.append(eier[i])
n = len(Pnavn); ar = np.bincount(P.ravel(), minlength=n)
# løse biter går til naboen
struct = np.ones((3, 3)); 
for i, b in enumerate(nd.find_objects(P), 1):
    if b is None: continue
    q, c = nd.label(P[b] == i, struct)
    if c < 2: continue
    s = np.bincount(q.ravel())[1:]
    for j in range(c):
        if j == s.argmax() or s[j] > 900: continue
        f = q == j + 1; g = nd.binary_dilation(f, struct) & ~f; v = P[b][g]; v = v[(v > 0) & (v != i)]
        v = [w for w in v.tolist() if Peier[w] == Peier[i]]
        if v: P[b][f] = max(set(v), key=v.count)
ar = np.bincount(P.ravel(), minlength=n); behold = [i for i in range(1, n) if ar[i] >= 6]
ny = np.zeros(n, np.int32); ny[behold] = np.arange(1, len(behold) + 1); P = ny[P]; Pnavn = [''] + [Pnavn[i] for i in behold]; Peier = [''] + [str(Peier[i]) for i in behold]; n = len(Pnavn)
print('provinser', n - 1, 'land', len(set(Peier)) - 1)

# ------------------------------------------------------------- hav: soner som skip går mellom
S = 4; Pl = P[2::S, 2::S].copy(); sjo = SJO[2::S, 2::S]; h, w = Pl.shape; hav = (Pl == 0) & ~sjo
fro = [(x + rng.uniform(-13, 13) + 21, y + rng.uniform(-13, 13) + 21) for y in range(0, h, 42) for x in range(0, w, 42)]
fr = np.zeros((h, w), np.int32)
for i, (x, y) in enumerate(fro, 1):
    x, y = int(x) % w, min(h - 1, max(0, int(y)))
    if hav[y, x]: fr[y, x] = i
_, (iy, ix) = nd.distance_transform_edt(fr == 0, return_indices=True); V = np.where(hav, fr[iy, ix], 0)
Hs = np.zeros((h, w), np.int32); k = 0
for i, b in enumerate(nd.find_objects(V), 1):
    if b is None: continue
    q, c = nd.label(V[b] == i)
    for j in range(1, c + 1): k += 1; Hs[b][q == j] = k
a = np.bincount(Hs.ravel()); nb = naboer(Hs); til = np.arange(len(a))
for i in np.argsort(a):
    if i == 0 or a[i] >= 260: continue
    q = {rot(j) for j in nb[i]} - {i}
    if q: j = max(q, key=lambda j: a[j]); til[i] = j; a[j] += a[i]; nb[j] |= nb[i]
    elif a[i] < 120: til[i] = 0
til[0] = 0; Hs = np.array([rot(i) if i else 0 for i in range(len(til))])[Hs]; u = np.unique(Hs); u = u[u > 0]; ny = np.zeros(len(til), np.int32); ny[u] = np.arange(n, n + len(u)); Hs = ny[Hs]
total = n + len(u); print('havsoner', len(u))
alle = np.where(Pl > 0, Pl, Hs)
nabo = naboer(P, 2); havnabo = naboer(alle)
for i, s in havnabo.items():
    for j in s:
        if (i >= n) != (j >= n) or (i >= n and j >= n): nabo[i].add(j); nabo[j].add(i)
# små øyer som ikke synes i det grove rutenettet
_, (iy, ix) = nd.distance_transform_edt(Hs == 0, return_indices=True)
def midter(L, k):
    inn = np.ones(L.shape, bool); inn[:, 1:] &= L[:, 1:] == L[:, :-1]; inn[:, :-1] &= L[:, :-1] == L[:, 1:]; inn[1:] &= L[1:] == L[:-1]; inn[:-1] &= L[:-1] == L[1:]
    e = nd.distance_transform_edt(inn).ravel(); f = L.ravel(); o = np.lexsort((e, f)); ff = f[o]; s = np.r_[np.nonzero(ff[1:] != ff[:-1])[0], len(ff) - 1]
    return {int(ff[i]): (int(o[i] % L.shape[1]), int(o[i] // L.shape[1])) for i in s if ff[i]}
midt = midter(P, n)
for i, (x, y) in midter(Hs, total).items(): midt[i] = (x * S + 2, y * S + 2)
for i in range(1, n):
    if not nabo[i]:
        x, y = midt[i]; j = int(Hs[iy[y // S, x // S], ix[y // S, x // S]]); nabo[i].add(j); nabo[j].add(i)

# ------------------------------------------------------------- terreng
hs = nd.zoom(hoyde, 0.25, order=1); ls = bredde(np.arange(h) * 4 + 2)[:, None]; relieff = nd.maximum_filter(hs, 5) - nd.minimum_filter(hs, 5)
ORKEN = Image.new('L', (w, h), 0); d = ImageDraw.Draw(ORKEN)
for f in les('ne_10m_geography_regions_polys'):
    if f['properties'].get('FEATURECLA') != 'Desert': continue
    for poly in ringer(f['geometry']):
        a = np.array(poly[0])[:, :2]; d.polygon(list(zip((px(a[:, 0]) / 4).tolist(), (py(a[:, 1]) / 4).tolist())), fill=1)
nf = lambda s: (lambda q: q / q.std())(nd.gaussian_filter(rng.standard_normal((h, w)), s, mode=('nearest', 'wrap')))
los = ((LON0 + np.arange(w) / w * 360 + 180) % 360 - 180)[None]
orken = (np.array(ORKEN) > 0) | (((np.abs(ls - 23) < 7.5 + nf(6)) & (los > -17) & (los < 58))) | ((ls > 14) & (ls < 31) & (los > 34) & (los < 60)) | ((ls < -19) & (ls > -31) & (los > 114) & (los < 144 + 2 * nf(6)))
is_ = (ls > 71 + 1.2 * nf(5)) | ((los > -58) & (los < -20) & (ls > 60 + nf(4))) & (hs > 500)
fjell = (relieff > 850) | ((hs > 2400) & (relieff > 420)); fjell &= ~is_
f1, f2 = nf(4), nf(9)
def felt(x0, x1, y0, y1): return (los > x0) & (los < x1) & (ls > y0) & (ls < y1)
skog = ((ls > 55) & (ls < 68) & (f1 > -0.7)) | ((ls > 43) & (ls <= 55) & (f1 + f2 * .5 > 0.75)) | (np.abs(ls) < 24) & (f1 > 1.2)
skog |= felt(-78, -48, -14, 5) & (f1 > -1.0) | felt(9, 30, -6, 5) & (f1 > -0.9) | felt(94, 156, -10, 21) & (f1 > -0.5) | felt(-92, -72, 30, 50) & (f1 > 0) | felt(-125, -115, 42, 56) & (f1 > -0.6)
skog &= ~orken & ~is_ & ~fjell
Pl2 = Pl.ravel(); an = np.maximum(np.bincount(Pl2, minlength=n), 1); del_ = lambda m: np.bincount(Pl2, m.ravel().astype(float), n) / an
dF, dS, dO, dI = del_(fjell), del_(skog), del_(orken), del_(is_)
terr = np.select([dF > .42, dI > .5, dO > .5, dS > .42], [2, 4, 3, 1], 0)

# ------------------------------------------------------------- byer og land
by = {}; hoved = {}
for f in sorted(les('ne_10m_populated_places_simple'), key=lambda f: -f['properties']['pop_max']):
    p = f['properties']; t = SLA.get(p['adm0_a3'], p['adm0_a3']); x, y = int(px(p['longitude'])) % W, int(py(p['latitude'])); 
    if not (0 <= y < H): continue
    hs_ = 'Admin-0 capital' == p['featurecla'] and p['adm0_a3'] == t
    r = 6; y0, x0 = max(0, y - r), max(0, x - r); sub = P[y0:y + r + 1, x0:x + r + 1]; q = np.argwhere(sub > 0); 
    if len(q) == 0: continue
    q = q[np.argsort(((q + [y0 - y, x0 - x]) ** 2).sum(1))]; i = next((int(sub[a, b]) for a, b in q if Peier[int(sub[a, b])] == t), 0); a, b = next(((a, b) for a, b in q if int(sub[a, b]) == i), (0, 0))
    if not i or p['pop_max'] < 60000 and not hs_ and t not in ('ISL', 'NOR', 'GRL'): continue
    if hs_ and t not in hoved: hoved[t] = i; by[i] = (ren(p['name']), int(x0 + b), int(y0 + a), int(p['pop_max']), 10)
    elif i not in by: by[i] = (ren(p['name']), int(x0 + b), int(y0 + a), int(p['pop_max']), 6 if p['pop_max'] > 5e6 else 4 if p['pop_max'] > 1e6 else 2 if p['pop_max'] > 3e5 else 1)
KORT = {'United States of America': 'United States', 'Dem. Rep. Congo': 'DR Congo', 'Central African Rep.': 'Central Africa', 'Bosnia and Herz.': 'Bosnia', 'Dominican Rep.': 'Dominican Rep.', 'Eq. Guinea': 'Eq. Guinea', 'S. Sudan': 'South Sudan', 'W. Sahara': 'Western Sahara', 'eSwatini': 'Eswatini'}
FARGE = {'NOR': '#b8483e', 'SWE': '#4a86b8', 'FIN': '#c9d3d6', 'DNK': '#c77b62', 'ISL': '#6b8fc4', 'DEU': '#7d8478', 'FRA': '#4a63ad', 'GBR': '#b8606a', 'IRL': '#4f9a5a', 'ESP': '#d9b045', 'PRT': '#3f8a5c', 'ITA': '#5f9e54', 'POL': '#d68a9c', 'UKR': '#d8c25a',
         'RUS': '#5f7a4a', 'BLR': '#8fae5a', 'USA': '#4f7fae', 'CAN': '#b5574a', 'MEX': '#5c9a62', 'BRA': '#58a04e', 'ARG': '#86b9d6', 'CHN': '#c9a13f', 'IND': '#cf8440', 'JPN': '#d8d0b4', 'AUS': '#4f9c8a', 'TUR': '#a86a4a', 'EGY': '#c8b06a', 'ZAF': '#a5794a',
         'SAU': '#4d8455', 'IRN': '#7a9c70', 'KAZ': '#6cb0b4', 'MNG': '#a0704e', 'IDN': '#b05a58', 'NZL': '#5a6fa8', 'DZA': '#76a05e', 'LBY': '#8a7bb0', 'SDN': '#b8894e', 'COD': '#5a8fc0', 'NLD': '#e08a3c', 'GRC': '#6aa4cc', 'ROU': '#d0a83e', 'HUN': '#9a5f4c', 'AUT': '#cfc3b2', 'CZE': '#6a7fb8', 'CHE': '#c4544c'}
PAL = ['#b0584c', '#4f84b4', '#6aa055', '#d3aa48', '#8a6fae', '#4f9d8c', '#cf8450', '#a7b05a', '#b56b8e', '#6c7fb6', '#94694a', '#7fb0a0', '#c8bd8e', '#5d7d52', '#a04f62', '#79a4c4']
rgb = lambda s: np.array([int(s[i:i + 2], 16) for i in (1, 3, 5)], float)
info = {f['properties']['ADM0_A3']: f['properties'] for f in les('ne_50m_admin_0_countries')}
tags = sorted(set(Peier[1:])); lnab = defaultdict(set)
for i in range(1, n):
    for j in nabo[i]:
        if j < n and Peier[j] != Peier[i]: lnab[Peier[i]].add(Peier[j])
arL = np.bincount(P.ravel(), minlength=n); arT = defaultdict(int)
for i in range(1, n): arT[Peier[i]] += int(arL[i])
farge = {t: FARGE[t] for t in tags if t in FARGE}
for t in sorted(tags, key=lambda t: -arT[t]):
    if t in farge: continue
    v = [rgb(farge[q]) for q in lnab[t] if q in farge]; farge[t] = max(PAL, key=lambda c: min([np.abs(rgb(c) - q).sum() for q in v] or [200]) + random.random() * 30)
linjer = [f'K {W} {H} {n - 1} {total - 1} {len(tags)}']; nr = {t: i for i, t in enumerate(tags)}
flagg = []
for t in tags:
    p = info.get(t) or {}; nv = p.get('NAME', t); nv = KORT.get(nv, nv); iso = p.get('ISO_A2_EH', 'XX').lower(); mine = [i for i in range(1, n) if Peier[i] == t]
    c = hoved.get(t) or max(mine, key=lambda i: (by.get(i, (0, 0, 0, 0))[3], arL[i]))
    if c not in by: by[c] = (Pnavn[c], *midt[c], 50000, 10)
    by[c] = (*by[c][:4], 10); f = f'{FLAGG}/{iso}.svg'
    flagg.append(f if os.path.exists(f) else f'{FLAGG}/xx.svg'); q = farge[t]
    linjer.append(f'L {t} {int(q[1:], 16)} {c} {int(p.get("GDP_MD") or 1000)} {int(p.get("POP_EST") or 1e5)} {ren(nv)}')
for i in range(1, n):
    b = by.get(i); linjer.append(f'P {nr[Peier[i]]} {midt[i][0]} {midt[i][1]} {terr[i]} {b[4] if b else 0} {b[1] if b else 0} {b[2] if b else 0} {Pnavn[i]}|{b[0] if b else ""}')
for i in range(n, total): linjer.append(f'S {midt[i][0]} {midt[i][1]}')
for i in range(1, total):
    q = [j for j in sorted(nabo[i]) if j > i]
    if q: linjer.append(f'N {i} ' + ' '.join(map(str, q)))
os.makedirs(UT, exist_ok=True); open(f'{UT}/verden.txt', 'w', encoding='latin-1', errors='replace').write('\n'.join(linjer) + '\n'); json.dump(flagg, open(f'{UT}/flagg.json', 'w'))

# ------------------------------------------------------------- pikselkunst
# koder: 0-7 landets farge, 8-15 med sand, 16-23 med snø, 32-39 vann (dypt til grunt), 40- faste farger
FAST = dict(kant=40, elv=41, tb=42, t1=43, t2=44, t3=45, gb=46, g1=47, g2=48, g3=49, fb=50, f1=51, f2=52, f3=53, sn=54, s2=55)
TRE = {5: [['.bb.', 'b32b', 'b21b', '.bb.'], ['.b..', 'b3b.', 'b2b.', 'bbb.']],
       1: [['..bbb..', '.b332b.', 'b33221b', 'b22211b', '.b111b.', '..bbb..'], ['.bbb..', 'b332b.', 'b3221b', 'b2111b', '.bbbb.']]}
GRAN = [['..b..', '.b3b.', '.b2b.', 'b321b', 'b221b', 'bbbbb'], ['...b...', '..b3b..', '..b2b..', '.b321b.', '.b221b.', 'b32211b', 'bbbbbbb']]
LGRAN = [['.b.', 'b3b', 'b2b', 'bbb']]
FJELL = {0: [['...b....', '..bsb...', '.bs2bb..', 'b3221b1b', '32221111']], 1: [['.....b......', '....bsb.....', '...bss2b....', '..bs3221bb..', '.b33221b31b.', 'b3322211b11b', '332222111111'], ['....b.....', '...bsb....', '..bs22b...', '.b33221bb.', 'b332211b1b', '3322211111']],
         2: [['.......b........', '......bsb.......', '.....bsssb......', '....bss32sb.b...', '...bs332211bsb..', '..b3332221bs21b.', '.b33322211b3211b', 'b333222111b32111', '3332222111132111'], ['.....b......', '....bsb.....', '...bsssb....', '..bs3221b...', '.b332211bbb.', 'b3322211b31b', '332222111311'], ['......b.......', '.....bsb..b...', '....bss2bbsb..', '...bs3221b31b.', '..b332211b211b', '.b3322211b2111', 'b33222111b2111']]}
def pynt(kode, fri, sprites, maske, gx, gy, kart, tetthet, niva):
    hh, ww = kode.shape; pkt = []
    for y in range(4, hh - 4, gy):
        for x in range((y // gy % 2) * gx // 2, ww, gx): pkt.append((y + random.randint(-gy // 3, gy // 3), x + random.randint(-gx // 3, gx // 3)))
    pkt.sort(); k = 0
    for y, x in pkt:
        if random.random() > tetthet or not (0 <= x < ww and 0 <= y < hh) or not maske[y, x]: continue
        s = random.choice(sprites); b, hb = len(s[0]), len(s); X, Y = x - b // 2, y - hb + 1
        if X < 1 or Y < 1 or X + b >= ww - 1 or not fri[Y:Y + hb, X:X + b].all(): continue
        k += 1
        for j, r in enumerate(s):
            for i, c in enumerate(r):
                if c != '.': kode[Y + j, X + i] = kart[c]
    return k
elver = []
for f in les('ne_50m_rivers_lake_centerlines'):
    p = f['properties']; g = f['geometry']
    if g and p['scalerank'] <= 6 and p['featurecla'] == 'River':
        for l in ([g['coordinates']] if g['type'] == 'LineString' else g['coordinates']): a = np.array(l)[:, :2]; elver.append((p['scalerank'], px(a[:, 0]), py(a[:, 1])))
for niva, s in enumerate((4, 2, 1)):
    hh, ww = H // s, W // s; p = P[s // 2::s, s // 2::s].copy()
    for _ in range(2):  # enslige piksler
        o, u_, v, hø = np.roll(p, 1, 0), np.roll(p, -1, 0), np.roll(p, 1, 1), np.roll(p, -1, 1); alene = (p != o) & (p != u_) & (p != v) & (p != hø); store = (arL[p] > 60 * s * s) | (p == 0); p = np.where(alene & store, np.where(o == u_, o, np.where(v == hø, v, o)), p)
    sj = SJO[s // 2::s, s // 2::s]; land_ = p > 0; e = hoyde[s // 2::s, s // 2::s]; g = nd.gaussian_filter(e, [1.6, 1.3, 1.1][niva])
    gy_, gx_ = np.gradient(g); lys = (gx_ + gy_) / ([900, 460, 240][niva]); lys = np.tanh(lys * 1.5) * 2.4
    fl = nd.gaussian_filter(rng.standard_normal((hh, ww)), [3, 5, 7][niva], mode=('nearest', 'wrap')); fl /= fl.std()
    t = np.clip(np.round(3.4 + lys + fl * 0.42), 0, 7).astype(np.uint8)
    prikk = rng.random((hh, ww)); t = np.where((prikk < .012) & (t < 7), t + 1, np.where((prikk > .988) & (t > 0), t - 1, t))
    om = lambda m: np.kron(m, np.ones((4 // s, 4 // s), bool)) if s < 4 else m
    # ujevn overgang mellom biomene
    yv, xv = np.mgrid[0:hh, 0:ww]; r1 = rng.integers(-3, 4, (hh, ww)) * (3 - s // 2) // 2 + fl * 5 / s; iy_, ix_ = np.clip(((yv + r1) * s / 4).astype(int), 0, h - 1), ((xv + np.roll(r1, 37, 1)) * s / 4).astype(int) % w
    kode = t.copy(); O, I_ = orken[iy_, ix_], is_[iy_, ix_]; kode = np.where(O, t + 8, kode); kode = np.where(I_, t + 16, kode)
    if niva:  # sanddyner og snøfokk
        dyne = np.sin(yv * .75 + np.sin(xv * .11) * 1.7 + fl) > .965; kode = np.where((O | I_) & dyne & (t < 7), kode + 1, kode)
    # vann
    avst = nd.distance_transform_edt(~land_); dyp = np.select([e > -120, e > -1200, e > -3500, e > -5000], [3, 2, 1.45, .8], 0.3) + nd.gaussian_filter(rng.standard_normal((hh, ww)), 6 / s + 1) * .5
    k1 = [1.5, 2.3, 3.2][niva]; v = np.clip(np.round(nd.gaussian_filter(dyp.astype(np.float32), [1.2, 2, 3.5][niva])), 0, 3); v = np.where(avst < k1 * 2.6, np.maximum(v, 4), v); v = np.where(avst <= k1, 5, v); v = np.where(sj, np.where(avst <= k1, 5, 4), v)
    kode = np.where(land_, kode, 32 + v).astype(np.uint8)
    b = rng.random((hh, ww)) < [.0012, .0009, .0007][niva]
    for y, x in np.argwhere(b & (avst > 12 / s + 3)):
        if 3 < x < ww - 7 and y > 1: c = kode[y, x]; q = 38 if c >= 36 else 36 if c == 35 else c + 1; kode[y, x:x + 2 + niva] = q; kode[y - 1, x + 2 + niva:x + 3 + niva * 2] = q
    if niva: # elver
        im = Image.new('L', (ww, hh), 0); d = ImageDraw.Draw(im)
        for sr, x, y in elver:
            if niva == 1 and sr > 5: continue
            br = np.nonzero(np.abs(np.diff(x)) > W / 2)[0]; 
            for q in np.split(np.arange(len(x)), br + 1):
                if len(q) > 1: d.line(list(zip((x[q] / s).tolist(), (y[q] / s).tolist())), fill=1, width=2 if niva == 2 and sr <= 3 else 1)
        kode[(np.array(im) > 0) & land_ & ~I_] = FAST['elv']
    kyst = land_ & (avst < 0.1) & (nd.binary_dilation(~land_)); fri = land_ & ~kyst & (kode != FAST['elv'])
    K = lambda *n_: dict(zip('b123s', [FAST[q] for q in n_]))
    rund, gran, fj = K('tb', 't1', 't2', 't3', 'sn'), K('gb', 'g1', 'g2', 'g3', 'sn'), {**K('fb', 'f1', 'f2', 'f3', 'sn')}
    M = om(fjell); Sk = om(skog); kald = np.abs(LAT[s // 2::s, s // 2::s]) > 52
    a = pynt(kode, fri, FJELL[niva], M, [8, 12, 16][niva], [5, 7, 9][niva], fj, .8, niva)
    if niva == 0: b_, c_ = pynt(kode, fri, TRE[5], Sk & ~kald, 6, 5, rund, .5, 0), pynt(kode, fri, LGRAN, Sk & kald, 6, 5, gran, .5, 0)
    else: b_, c_ = pynt(kode, fri, TRE[5] if niva == 1 else TRE[1], Sk & ~kald, [0, 8, 11][niva], [0, 6, 8][niva], rund, .6, niva), pynt(kode, fri, GRAN[:niva], Sk & kald, [0, 8, 10][niva], [0, 7, 8][niva], gran, .6, niva)
    kode[kyst] = FAST['kant']
    # havsonene legges i id-kartet på det groveste nivået, så skip kan finne veien dit musa peker
    if niva == 0: p = np.where((p == 0) & (Hs > 0), Hs, p)
    raa = np.concatenate([kode.ravel(), p.astype('<u2').view(np.uint8).reshape(-1, 2)[:, 0], p.astype('<u2').view(np.uint8).reshape(-1, 2)[:, 1]]).tobytes()
    open(f'{UT}/kart{niva}.z', 'wb').write(zlib.compress(raa, 9)); print('nivå', niva, ww, hh, 'fjell', a, 'trær', b_, c_, 'bytes', os.path.getsize(f'{UT}/kart{niva}.z'))
