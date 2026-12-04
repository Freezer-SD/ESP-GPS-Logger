#!/usr/bin/env python3
"""Maakt web-logo's van de bronnen in logos/sources.

Uitvoer: web/licht/  (voor een lichte achtergrond) en web/donker/ (voor een donkere),
alle PNG's 256x128, transparant, inhoud passend binnen 240x112.
Bestandsnaam: <merk>_<logo|tekst>_<kleur|zw>.png
Nodig: pillow, numpy, scipy, resvg-py.
Gebruik: maak_web_logos.py [merk ...]   (zonder argument: alles)
"""
import csv, io, os, sys
import numpy as np
import resvg_py
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage

HOME = os.path.expanduser('~')
SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'sources')
OUT = os.path.join(HOME, 'Documents/Arduino/gear_logos/web')
CW, CH, FW, FH = 256, 128, 240, 112
WORK = 1600                      # langste zijde van de werkafbeelding
FONT = '/System/Library/Fonts/Supplemental/Arial Bold Italic.ttf'
INK = {'licht': (0, 0, 0), 'donker': (255, 255, 255)}
WHITE, BLACK = (255, 255, 255), (0, 0, 0)


def hexrgb(h):
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


# ---------------------------------------------------------------- laden
_cache = {}


def load(name):
    if name not in _cache:
        p = os.path.join(SRC, name)
        if name.lower().endswith('.svg'):
            first = Image.open(io.BytesIO(bytes(resvg_py.svg_to_bytes(svg_path=p, width=WORK))))
            if first.height > WORK:
                first = Image.open(io.BytesIO(bytes(resvg_py.svg_to_bytes(svg_path=p, height=WORK))))
            im = first.convert('RGBA')
        else:
            im = Image.open(p).convert('RGBA')
            s = WORK / max(im.size)
            if s > 1:
                im = im.convert('RGBa').resize((round(im.width * s), round(im.height * s)), Image.LANCZOS).convert('RGBA')
        _cache[name] = np.asarray(im).astype(np.float32)
    return _cache[name]


def flat(a, bg):
    """RGB na samenvoegen met de achtergrondkleur."""
    al = a[..., 3:] / 255.0
    return a[..., :3] * al + np.array(bg, np.float32) * (1 - al)


def corner_bg(a):
    if a[..., 3].min() < 10:      # transparante bron
        return WHITE
    k = max(4, min(a.shape[:2]) // 100)
    s = np.concatenate([a[:k, :k, :3], a[:k, -k:, :3], a[-k:, :k, :3], a[-k:, -k:, :3]]).reshape(-1, 3)
    return tuple(np.median(s, axis=0))


def lum(rgb):
    return rgb[..., 0] * .299 + rgb[..., 1] * .587 + rgb[..., 2] * .114


def ramp(x, lo, hi):
    return np.clip((x - lo) / (hi - lo), 0, 1)


# ---------------------------------------------------------------- bewerkingen
def op_mono(a, theme, bg=None, lo=.10, hi=.90, pal=None):
    """Eenkleurig: dekking uit het verschil met de achtergrond. pal = [(hex, niveau)] voor kleurbronnen."""
    bg = hexrgb(bg) if bg else corner_bg(a)
    rgb = flat(a, bg)
    b = np.array(bg, np.float32)
    if pal:
        best = np.full(rgb.shape[:2], 1e12, np.float32)
        alpha = np.zeros(rgb.shape[:2], np.float32)
        for h, level in pal:
            v = np.array(hexrgb(h), np.float32) - b
            t = np.clip(((rgb - b) @ v) / (v @ v), 0, 1)
            d = (((rgb - b) - t[..., None] * v) ** 2).sum(-1)
            m = d < best
            best[m] = d[m]
            alpha[m] = ramp(t, .15, .85)[m] * level
    else:
        d = np.abs(lum(rgb) - lum(b[None, None, :]))
        top = np.percentile(d[d > 40], 90) if (d > 40).any() else 255
        alpha = ramp(d / top, lo, hi)
    out = np.zeros(a.shape, np.float32)
    out[..., :3] = INK[theme]
    out[..., 3] = alpha * 255
    return out


def op_cut(a, theme, bg=None, t0=18, t1=70, flood=False, d2w=False, w2k=False, swap=None):
    """Kleur behouden, achtergrond weg.
    flood: alleen achtergrond die aan de rand vastzit (witte vlakken binnenin blijven).
    d2w: donkere grijs/zwart wordt wit in het donkere thema.
    w2k: wit/lichtgrijs wordt zwart in het lichte thema.
    swap: {thema: [(van-hex, naar-hex, tolerantie)]}."""
    bg = hexrgb(bg) if bg else corner_bg(a)
    rgb = flat(a, bg)
    b = np.array(bg, np.float32)
    dist = np.sqrt(((rgb - b) ** 2).sum(-1))
    alpha = ramp(dist, t0, t1)
    if flood:
        lab, _ = ndimage.label(alpha < .999)
        edge = np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))
        outside = np.isin(lab, edge[edge > 0])
        alpha = np.where(outside, alpha, 1.0)
    # randkleur terugrekenen (geen waas van de oude achtergrond)
    al = np.maximum(alpha, .05)[..., None]
    col = np.clip((rgb - (1 - al) * b) / al, 0, 255)
    soft = (alpha > 0) & (alpha < .999)
    if soft.any():
        solid = alpha >= .999
        if solid.any():
            idx = ndimage.distance_transform_edt(~solid, return_distances=False, return_indices=True)
            near = rgb[idx[0], idx[1]]
            dn = ndimage.distance_transform_edt(~solid)
            use = soft & (dn < 8)
            col[use] = near[use]
    mx, mn = col.max(-1), col.min(-1)
    sat = (mx - mn) / np.maximum(mx, 1)
    neutral = np.maximum(1 - ramp(sat, .22, .40), 1 - ramp(mx - mn, 30, 55))

    def mix(w, target):
        nonlocal col
        col = col * (1 - w[..., None]) + np.array(target, np.float32) * w[..., None]

    if d2w and theme == 'donker':
        mix(neutral * (1 - ramp(lum(col), 100, 170)), WHITE)
    if w2k and theme == 'licht':
        mix(neutral * ramp(lum(col), 140, 200), INK['licht'])
    for frm, to, tol in (swap or {}).get(theme, []):
        d = np.sqrt(((col - np.array(hexrgb(frm), np.float32)) ** 2).sum(-1))
        mix(1 - ramp(d, tol * .7, tol), hexrgb(to))
    out = np.dstack([col, alpha * a[..., 3].clip(0, 255) if a[..., 3].min() < 10 and not flood else alpha * 255])
    return out.astype(np.float32)


def op_box(a, theme, bg=None, pad=.14, radius=.10, tol=60, inset=0.0, square=False):
    """Logo met eigen gekleurd vlak: vlak houden, overtollige rand eromheen weg, hoeken afronden."""
    if inset:
        h, w = a.shape[:2]
        iy, ix = int(h * inset), int(w * inset)
        a = a[iy:h - iy, ix:w - ix]
    bg = hexrgb(bg) if bg else corner_bg(a)
    rgb = flat(a, bg)
    m = np.sqrt(((rgb - np.array(bg, np.float32)) ** 2).sum(-1)) > tol
    m = ndimage.binary_opening(m, iterations=2)
    ys, xs = np.where(m)
    x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
    p = int(pad * min(x1 - x0, y1 - y0))
    cw, ch = x1 - x0 + 2 * p, y1 - y0 + 2 * p
    if square:
        cw = ch = max(cw, ch)
    ox, oy = (cw - (x1 - x0)) // 2, (ch - (y1 - y0)) // 2
    box = np.zeros((ch, cw, 3), np.float32) + np.array(bg, np.float32)
    box[oy:oy + y1 - y0, ox:ox + x1 - x0] = rgb[y0:y1, x0:x1]
    mask = Image.new('L', (cw, ch), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, cw - 1, ch - 1), int(radius * min(cw, ch)), fill=255)
    return np.dstack([box, np.asarray(mask, np.float32)])


def op_disc(a, theme, centre, r):
    """Rond logo: alles binnen de cirkel dekkend houden (ook witte banen), daarbuiten doorzichtig."""
    h, w = a.shape[:2]
    yy, xx = np.mgrid[:h, :w]
    d = np.sqrt((xx - centre[0] * w) ** 2 + (yy - centre[1] * h) ** 2)
    return np.dstack([flat(a, WHITE), np.clip(r * w - d + .5, 0, 1) * 255]).astype(np.float32)


def op_split(a, theme, colours, limit=54):
    """Zwart-witbron met twee tinten inkleuren: colours = {thema: (hex voor donker, hex voor grijs)}.
    De kleur van elke pixel volgt uit het dichtstbijzijnde volle vlak, zodat randen geen andere kleur krijgen."""
    bg = np.array(corner_bg(a), np.float32)
    rgb = flat(a, bg)
    dist = np.sqrt(((rgb - bg) ** 2).sum(-1))
    core = ndimage.binary_erosion(dist > 250, iterations=3)
    idx = ndimage.distance_transform_edt(~core, return_distances=False, return_indices=True)
    dark = lum(ndimage.median_filter(rgb, size=(5, 5, 1)))[idx[0], idx[1]] < limit
    full = np.where(dark, np.median(dist[core & dark[...]]), np.median(dist[core & ~dark]))
    low, high = (np.array(hexrgb(c), np.float32) for c in colours[theme])
    col = np.where(dark[..., None], low, high)
    return np.dstack([col, ramp(dist / full, .15, .85) * 255]).astype(np.float32)


OPS = {'split': op_split, 'mono': op_mono, 'cut': op_cut, 'box': op_box, 'disc': op_disc}


# ---------------------------------------------------------------- samenstellen
def to_image(layer):
    return Image.fromarray(layer.clip(0, 255).astype(np.uint8))


def rim_layer(layer, r):
    """Lichte rand om een donker vlak, zodat het op een donkere achtergrond zichtbaar blijft."""
    yy, xx = np.mgrid[-r:r + 1, -r:r + 1]
    d = ndimage.grey_dilation(layer[..., 3], footprint=(xx ** 2 + yy ** 2) <= r * r + 1)
    out = np.zeros(layer.shape, np.float32)
    out[..., :3] = (230, 237, 243)
    out[..., 3] = d * .9
    return out


def region(a, box):
    h, w = a.shape[:2]
    x0, y0, x1, y1 = box
    return int(x0 * w), int(y0 * h), int(round(x1 * w)), int(round(y1 * h))


def build(spec, theme):
    parts = spec['parts']
    a = load(spec['src']).copy()
    h, w = a.shape[:2]
    for e in spec.get('erase', []):          # gebieden wegpoetsen: rechthoek of veelhoek
        pts = e if isinstance(e[0], tuple) else [(e[0], e[1]), (e[2], e[1]), (e[2], e[3]), (e[0], e[3])]
        m = Image.new('1', (w, h), 0)
        ImageDraw.Draw(m).polygon([(x * w, y * h) for x, y in pts], fill=1)
        a[np.asarray(m)] = (*hexrgb(spec.get('erasecol', 'ffffff')), 255)
    if 'circle' in spec:                     # alles buiten de cirkel wit
        cx, cy, r = spec['circle']
        yy, xx = np.mgrid[:h, :w]
        outside = (xx - cx * w) ** 2 + (yy - cy * h) ** 2 > (r * w) ** 2
        a[outside] = (255, 255, 255, 255)
    if len(parts) == 1 and parts[0][0] in ('box', 'disc'):
        kind, box, kw = parts[0]
        x0, y0, x1, y1 = region(a, box)
        return OPS[kind](a[y0:y1, x0:x1], theme, **kw)
    canvas = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    bg_all = corner_bg(a)
    for kind, box, kw in parts:
        x0, y0, x1, y1 = region(a, box)
        kw = dict(kw)
        if kind not in ('box', 'split') and 'bg' not in kw:
            kw['bg'] = '%02x%02x%02x' % tuple(int(round(float(v))) for v in bg_all)
        rim = kw.pop('rim', False)
        clip = kw.pop('clip', None)
        lay = OPS[kind](a[y0:y1, x0:x1], theme, **kw)
        if clip:
            m = Image.new('1', (w, h), 0)
            ImageDraw.Draw(m).polygon([(x * w, y * h) for x, y in clip], fill=1)
            lay[..., 3] *= np.asarray(m)[y0:y1, x0:x1]
        if rim and theme == 'donker':
            canvas.alpha_composite(to_image(rim_layer(lay, max(2, h // 200))), (x0, y0))
        canvas.alpha_composite(to_image(lay), (x0, y0))
    return np.asarray(canvas).astype(np.float32)


def finish(layer):
    al = layer[..., 3]
    m = al > 40
    lab, n = ndimage.label(m)
    if n > 1:                                # losse spikkels weg
        size = ndimage.sum(m, lab, range(1, n + 1))
        small = np.isin(lab, 1 + np.where(size < m.size * 6e-6)[0])
        layer = layer.copy()
        layer[..., 3] = np.where(small, 0, al)
        m &= ~small
    ys, xs = np.where(m)
    layer = layer[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    im = Image.fromarray(layer.clip(0, 255).astype(np.uint8))
    fw, fh = FW, FH
    s = min(fw / im.width, fh / im.height)
    size = (max(1, round(im.width * s)), max(1, round(im.height * s)))
    im = im.convert('RGBa').resize(size, Image.LANCZOS).convert('RGBA')
    out = Image.new('RGBA', (CW, CH), (0, 0, 0, 0))
    out.alpha_composite(im, ((CW - im.width) // 2, (CH - im.height) // 2))
    return out, s


# ---------------------------------------------------------------- recepten
FULL = (0, 0, 1, 1)


def S(src, *parts, **extra):
    return dict(src=src, parts=list(parts), **extra)


def mono(src, box=FULL, **kw):
    extra = {k: kw.pop(k) for k in ('erase', 'erasecol', 'circle', 'note') if k in kw}
    return S(src, ('mono', box, kw), **extra)


def cut(src, box=FULL, **kw):
    extra = {k: kw.pop(k) for k in ('erase', 'erasecol', 'circle', 'note') if k in kw}
    return S(src, ('cut', box, kw), **extra)


def boxed(src, box=FULL, **kw):
    return S(src, ('box', box, kw))


def dark(*cols, tol=90):
    return {'donker': [(c, 'ffffff', tol) for c in cols]}


L = {}


def brand(name, lk=None, lz=None, tk=None, tz=None, **extra):
    d = {'logo_kleur': lk, 'logo_zw': lz, 'tekst_kleur': tk, 'tekst_zw': tz}
    d.update(extra)
    L[name] = {k: v for k, v in d.items() if v}


brand('av-boards',
      cut('AV color.png', (0, 0, 1, .81), d2w=True), mono('AV BW.png', (0, .05, 1, .76)),
      cut('AV color.png', d2w=True), mono('AV BW.png'))
brand('bic', lz=mono('bic logo BW.svg'),
      tz=dict(row=[mono('bic logo BW.svg'), mono('bic tekst.svg')]))      # logo links van het woordmerk
brand('black-project',
      cut('black project.png', w2k=True, t0=30, t1=90),
      mono('black project.png', pal=[('ffffff', 1), ('ed1c2b', .75)]),
      tz=mono('black project tekst.svg'))
C3PAL = [('ff0000', 1), ('ffffff', 0)]
brand('c3',
      lk=S('C3 color.jpeg', ('cut', (0, 0, 1, .70), dict(bg='303030', t0=90, t1=150))),
      lz=S('C3 color.jpeg', ('mono', (0, 0, 1, .70), dict(bg='303030', pal=C3PAL))),
      tk=S('C3 color.jpeg', ('cut', (0, 0, 1, .70), dict(bg='303030', t0=90, t1=150)),
           ('mono', (0, .70, 1, 1), dict(bg='303030', lo=.35, hi=.8))),
      tz=S('C3 color.jpeg', ('mono', (0, 0, 1, .70), dict(bg='303030', pal=C3PAL)),
           ('mono', (0, .70, 1, 1), dict(bg='303030', lo=.35, hi=.8))))
brand('carbon-art', lz=mono('carbon art logo BW.svg'), tz=mono('CarbonArt logo tekst BW.png'))
brand('challenger',
      cut('Challenger sails tekst color.png', (0, 0, 1, .59), bg='ffffff', d2w=True),
      mono('Challenger logo BW.png'),
      cut('Challenger sails tekst color.png', bg='ffffff', d2w=True),
      mono('Challenger sails tekst BW.jpeg'))
brand('chopper', lz=mono('Chopper logo BW.png'), tz=mono('Chopper BW.png'))
brand('duotone', lz=mono('Duotone.png'), tz=mono('Duotone logo and tekst.jpeg'))
brand('exocet', lz=mono('Exocet logo BW.png'),
      tk=cut('Exocet color.png', d2w=True),
      tz=mono('Exocet color.png', pal=[('111111', 1), ('9bc53d', 0)]))
F4PAL = [('ed1c24', 1), ('97999b', .55)]
F2K = cut('F2 color.png', flood=True, rim=True)
F2Z = mono('F2 color.png', pal=[('000000', 1), ('ff0000', .7)])
brand('f2', F2K, F2Z,
      dict(below=F2K, text='Fun & Function'), dict(below=F2Z, text='Fun & Function'))
brand('f4-foils',
      cut('F4 foil logo color.png', (0, 0, 1, .67)),
      mono('F4 foil logo color.png', (0, 0, 1, .67), pal=F4PAL),
      cut('F4 foil logo color.png'),
      mono('F4 foil logo color.png', pal=F4PAL))
brand('fanatic',
      boxed('Fanatic logo Color.png', pad=.16, square=True), mono('Fanatic logo BW.png'),
      boxed('Fanatic Color.png', pad=.22), mono('Fanatic BW.png'))
brand('fmx',
      cut('FMX logo color.png', d2w=True),
      mono('FMX logo color.png', pal=[('000000', 1), ('dd0000', .65)]),
      # kleur met tekst: opmaak van de zwart-witversie, donkere tint wordt zwart (donker thema: wit), grijs wordt rood
      S('FMX BW.png', ('split', FULL, dict(colours={'licht': ('000000', 'dd0000'), 'donker': ('ffffff', 'dd0000')}))),
      mono('FMX BW.png', lo=.05, hi=.75))
brand('ga-driehoek', lz=mono('GASails.jpg'), tz=mono('GA-tower-gaastra-sails.jpg'))
brand('ga-sails', lz=mono('GA-SAILS-WP-Logo-grey.png', (0, 0, 1, .73)), tz=mono('GA-SAILS-WP-Logo-grey.png'))
brand('gaastra',
      cut('gaastra-1.svg', (0, 0, 1, .78), flood=True, rim=True),
      mono('gaastra-1-logo-black-and-white.png', (0, 0, 1, .78)),
      S('gaastra-1.svg', ('cut', (0, 0, 1, .782), dict(flood=True, rim=True)),
        ('cut', (0, .782, 1, 1), dict(d2w=True, swap=dark('223760', '21355e', tol=130)))),
      mono('gaastra-1-logo-black-and-white.png'))
GW = (0, 0, .155, 1)                     # alleen het embleem, zonder de letters
GSW = dark('15264b', tol=110)
brand('gaastra-extra',
      cut('gaastra.svg', GW, swap=GSW), mono('gaastra.svg', GW),
      cut('gaastra.svg', swap=GSW), mono('gaastra.svg'))
brand('goya', lz=mono('Goya logo tekst BW.png', (0, .12, 1, .635)), tz=mono('Goya logo tekst BW.png'))
brand('gunsails',
      cut('Gunsails.png', (0, 0, 1, .62), flood=True),
      mono('Gunsails.png', (0, 0, 1, .62), pal=[('d0112b', 1)]),
      cut('Gunsails-Logo.png.mst.webp'),
      mono('Gunsails-Logo.png.mst.webp', pal=[('d0112b', 1)]))
HK = boxed('Hurricane Color.jpeg', pad=.04, radius=.08)
HZ = mono('Hurricane Color.jpeg', pal=[('ffffff', 1)])
brand('hurricane', HK, HZ, HK, HZ)
JPC = 'JP australia tekst en logo color.png'
JPW = cut(JPC, (0, 0, 1, .11), flood=True)
JPZ = mono(JPC, (0, 0, 1, .11), pal=[('1a1a18', 1), ('ffed00', 0)])
brand('jp', cut(JPC, (0, .24, .44, .62), flood=True), mono('JP logo BW.png'), JPW, JPZ)
# remap: (van-a, van-b, naar-a, naar-b) verschuift de kleurlijn a-b
JPBL = boxed('JP logo Blue.png', pad=.12)
BLUE, YEL, DK = '0099cd', 'ffed00', '1a1a18'
brand('jp-extra1',
      JPBL,
      dict(JPBL, knockout=BLUE),
      dict(JPW, remap={t: [(YEL, DK, BLUE, DK)] for t in INK}),
      JPZ)
STAR = cut(JPC, (.30, .42, 1, 1), flood=True, rim=True, erase=[(0, 0, .45, .60)])
STARZ = mono(JPC, (.30, .42, 1, 1), bg='ffffff', pal=[(DK, 1), (YEL, 0)], erase=[(0, 0, .45, .60)])
brand('jp-extra2', STAR, STARZ, STAR, STARZ)
LES = mono('design lessacher logo en tekst.svg')
brand('lessacher', lz=LES, tz=LES)
brand('lisa', lz=mono('Lisa logo BW.png'), tz=mono('Lisa logo BW.png'))
brand('loftsails',
      cut('Loftsails.jpeg', (0, 0, 1, .63), d2w=True), mono('Loftsails logo.png'),
      cut('Loftsails.jpeg', d2w=True), mono('Loftsails.jpeg', pal=[('000000', 1), ('fb0007', .7)]))
brand('maui-sails',
      cut('MauiSails logo.png', (0, .15, 1, .635), swap=dark('1e3035', tol=110)),
      mono('MauiSails logo.png', (0, .15, 1, .635)),
      cut('MauiSails logo.png', swap=dark('1e3035', tol=110)),
      mono('MauiSails logo.png'))
MUFBOX = (.03, .05, .97, .95)
brand('maui-ultra-fins',
      cut('MUF logo color.png', MUFBOX, bg='ffffff'),
      mono('MUF logo color.png', MUFBOX, bg='ffffff', pal=[('ff0000', 1)]),
      cut('MUF color.png'), mono('MUF color.png', pal=[('e61b23', 1)]))
MI = dark('2e2f7d', '15265a', tol=100)
MC = 'Mistral color.jpeg'
MPAL = [('2e2f7d', 1), ('d71f45', 1)]
brand('mistral',
      cut(MC, (0, 0, 1, .676), swap=MI), mono(MC, (0, 0, 1, .676), bg='fcfcfc', pal=MPAL),
      cut(MC, swap=MI), mono(MC, bg='fcfcfc', pal=MPAL))
MW = cut('Mistral tekst color.svg', swap=MI)
MWZ = mono('Mistral tekst color.svg', pal=[('122655', 1), ('cc0035', 1)])
brand('mistral-extra', MW, MWZ, MW, MWZ)
brand('naish', lz=mono('Naish logo.png'), tz=mono('Naish tekst.jpeg'))
NPBLUE = {'licht': [('111418', '212d67', 60)]}
brand('neilpryde',
      cut('NP color.jpeg'), mono('NP BW.png', (0, .2, 1, .62)),
      S('NP BW.png', ('mono', FULL, {}), tint={'licht': '212d67'}),
      mono('NP BW.png'))
NPH = cut('NP heritage.jpg.webp')
NPHZ = mono('NP heritage.jpg.webp', pal=[('de0431', 1)])
brand('neilpryde-extra', NPH, NPHZ, NPH, NPHZ)
NSN = (cut('North Sails logo Color new.png', flood=True), mono('North Sails logo BW new.png'))
brand('north-sails', *NSN, *NSN)
NSO = (S('North Sails logo Color old.png', ('disc', FULL, dict(centre=(.496, .506), r=.449))),
       mono('North Sails logo BW old.jpeg', circle=(.4575, .4555, .338), lo=.28, hi=.85))
brand('north-sails-oud', *NSO, *NSO)
brand('nove-nove', lz=mono('NoveNove logo BW.jpeg'), tz=mono('NoveNove logo BW.jpeg'))
OH = mono('OneHundredBoardz logo.png')
brand('one-hundred', lz=OH, tz=OH)
brand('patrik', lz=mono('Patrik logo.jpg', lo=.3, hi=.9), tz=mono('patrik logo tekst BW svg.svg'))
PH = {'donker': [('062033', 'ffffff', 90)]}
brand('phantom',
      cut('Phantom logo Color.png', swap=PH), mono('Phantom logo BW.png'),
      S('Phantom color.png', ('mono', FULL, {}), tint={'licht': '00344c'}),
      mono('Phantom color.png'))
brand('point-7',
      boxed('Point7 logo.png', pad=.12), mono('Point7 logo.png', pal=[('ffffff', 1), ('0f8a3c', .55), ('d4111e', .75)]),
      tz=mono('Point7.jpg'))
brand('rrd',
      boxed('RRD logo Color.jpeg', inset=.045, pad=.07), mono('RRD logo BW.png'),
      tz=mono('RRD BW.png'))
S2BOX = (.25, .27, .75, .732)
S2PAL = [('ffc800', 1), ('e8700c', 1), ('d01c18', 1), ('ffffff', 0)]
S2INK = ('mono', S2BOX, dict(bg='000000', pal=S2PAL))
S2CUT = [(.5345, .505), (.75, .505), (.75, .61), (.5135, .61), (.5165, .585)]      # het woord MAUI
S2REST = [(.25, .27), (.75, .27), (.75, .505), (.5345, .505), (.5165, .585), (.5135, .61), (.75, .61),
          (.75, .732), (.25, .732)]
brand('s2-maui',
      cut('S2 maui logo color.png', (.25, .27, .75, .732), bg='000000', t0=30, t1=100, w2k=True,
          erase=[[(.5345, .505), (.75, .505), (.75, .61), (.5135, .61), (.5165, .585)], (.66, .27, .75, .61)], erasecol='000000'),
      S('S2 maui logo color.png', S2INK, erase=[S2CUT, (.66, .27, .75, .61)], erasecol='000000'),
      cut('S2 maui logo color.png', (.25, .27, .75, .732), bg='000000', t0=30, t1=100, w2k=True),
      S('S2 maui logo color.png', ('mono', S2BOX, dict(bg='000000', pal=S2PAL, clip=S2REST)),
        ('mono', S2BOX, dict(bg='000000', clip=S2CUT)),
        erase=[(.7225, .27, .75, .61)], erasecol='000000'))     # zonder het (r)-teken
brand('select', lz=mono('Select BW.png', (0, 0, 1, .605)), tz=mono('Select BW.png'))
SV = 'severne-logo-box.jpg'
SVBOX = (.19, .19, .81, .715)
SVTXT = ('mono', (.15, .722, .85, .80), dict(bg='000000'))
SVKL = ('cut', SVBOX, dict(bg='000000', flood=True))
SVZW = ('mono', (.195, .2, .805, .705), dict(bg='e21b22', lo=.3, hi=.85, invert=True))
brand('severne', S(SV, SVKL), S(SV, SVZW), S(SV, SVKL, SVTXT), S(SV, SVZW, SVTXT))
brand('simmer', lz=mono('Simmer logo BW.png'), tz=mono('Simmer logo tekst.png'))
ST = 'Starboard logo Color.png'
brand('starboard',
      cut(ST, (0, .12, 1, .76), flood=True, rim=True),
      mono('Starboard logo BW.png'),
      S(ST, ('cut', (0, .12, 1, .76), dict(flood=True, rim=True)), ('cut', (0, .78, 1, .92), dict(d2w=True))),
      # zwart-wit: strak los logo boven het woordmerk, in de verhouding van de kleurversie
      dict(stack=[mono('Starboard logo BW.png'), mono(ST, (0, .76, 1, .92))], ratio=.428, gap=.073))
brand('tabou',
      cut('Tabou logo Color.png', flood=True), mono('Tabou logo BW.png'),
      cut('Tabou Color.png', d2w=True), mono('Tabou BW.png'))
brand('thommen', lz=dict(mono('Thommen tekst and logo.png', (.71, .36, .975, .66), lo=.05, hi=.8), thr=.22),
      tz=mono('Thommen tekst.png'))
FFK = cut('future fly color.svg', bg='000000', flood=True)
FFZ = mono('future fly color.svg', bg='000000', pal=[('f20d0d', 1), ('ffffff', 0)])
FFT = mono('future fly tekst.svg')
brand('future-fly', FFK, FFZ,
      dict(stack=[FFK, FFT], ratio=.55, gap=.11), dict(stack=[FFZ, FFT], ratio=.55, gap=.11))
brand('z-fins',
      cut('Zfin logo color.png', (0, .1, 1, .70)),
      mono('Zfin logo color.png', (0, .1, 1, .70), pal=[('333333', 1), ('fcc40f', 0)]),
      cut('Zfin logo tekst color.png', bg='000000', t0=15, t1=45, w2k=True),
      S('Zfin logo tekst color.png', ('mono', (0, .1, 1, .70), dict(bg='000000', pal=[('333333', 1), ('fcc40f', 0)])),
        ('mono', (0, .70, 1, 1), dict(bg='000000'))))


# ontbreekt een kleurversie, dan geldt de zwarte voor beide
for _d in L.values():
    for _k in ('logo', 'tekst'):
        if _k + '_zw' in _d and _k + '_kleur' not in _d:
            _d[_k + '_kleur'] = dict(_d[_k + '_zw'], zwart=True)


def remap(layer, rules, tol=90):
    layer = layer.copy()
    src = layer[..., :3].copy()
    for fa, fb, ta, tb in rules:
        fa, fb, ta, tb = (np.array(hexrgb(c), np.float32) for c in (fa, fb, ta, tb))
        v = fb - fa
        t = np.clip(((src - fa) * v).sum(-1) / (v * v).sum(), 0, 1)
        d = np.sqrt((((src - fa) - t[..., None] * v) ** 2).sum(-1))
        w = (1 - ramp(d, tol * .6, tol))[..., None]
        layer[..., :3] = layer[..., :3] * (1 - w) + (ta + t[..., None] * (tb - ta)) * w
    return layer


def layer_of(spec, theme):
    spec = dict(spec)
    parts = []
    for kind, box, kw in spec['parts']:
        kw = dict(kw)
        inv = kw.pop('invert', False)
        parts.append((kind, box, kw, inv))
    if any(p[3] for p in parts):             # zwart-wit van een gekleurd vlak: vlak dekkend, tekening uitgespaard
        a = load(spec['src'])
        h, w = a.shape[:2]
        canvas = Image.new('RGBA', (w, h), (0, 0, 0, 0))
        for kind, box, kw, inv in parts:
            x0, y0, x1, y1 = region(a, box)
            lay = OPS[kind](a[y0:y1, x0:x1], theme, **kw)
            if inv:
                lay[..., 3] = 255 - lay[..., 3]
            canvas.alpha_composite(Image.fromarray(lay.clip(0, 255).astype(np.uint8)), (x0, y0))
        layer = np.asarray(canvas).astype(np.float32)
    else:
        spec['parts'] = [p[:3] for p in parts]
        layer = build(spec, theme)
    if theme in spec.get('remap', {}):
        layer = remap(layer, spec['remap'][theme])
    if 'knockout' in spec:                   # vlakkleur wordt inkt, wit wordt doorzichtig
        base = np.array(hexrgb(spec['knockout']), np.float32)
        v = 255 - base
        t = np.clip(((layer[..., :3] - base) @ v) / (v @ v), 0, 1)
        layer = layer.copy()
        layer[..., 3] *= 1 - ramp(t, .15, .85)
        layer[..., :3] = INK[theme]
    tint = spec.get('tint', {}).get(theme)
    if tint:
        layer = layer.copy()
        layer[..., :3] = hexrgb(tint)
    return layer


def trimmed(spec, theme):
    im = to_image(layer_of(spec, theme))
    return im.crop(im.getchannel('A').point(lambda v: 255 if v > 40 else 0).getbbox())


def scaled(im, height):
    size = (max(1, round(im.width * height / im.height)), max(1, round(height)))
    return im.convert('RGBa').resize(size, Image.LANCZOS).convert('RGBA')


def join_row(spec, theme, gap=.3):
    """Logo links naast het woordmerk, even hoog en verticaal gecentreerd."""
    left, right = (trimmed(s, theme) for s in spec['row'])
    left = scaled(left, right.height)
    g = round(gap * right.height)
    out = Image.new('RGBA', (left.width + g + right.width, right.height), (0, 0, 0, 0))
    out.alpha_composite(left, (0, 0))
    out.alpha_composite(right, (left.width + g, 0))
    return out


def join_below(spec, theme, gap=.09):
    """Tekstregel onder het logo, precies even breed als het logo."""
    logo = trimmed(spec['below'], theme)
    probe = ImageFont.truetype(FONT, 400).getbbox(spec['text'])
    font = ImageFont.truetype(FONT, round(400 * logo.width / (probe[2] - probe[0])))
    x0, y0, x1, y1 = font.getbbox(spec['text'])
    g = round(gap * logo.height)
    out = Image.new('RGBA', (max(logo.width, x1 - x0), logo.height + g + y1 - y0), (0, 0, 0, 0))
    out.alpha_composite(logo, ((out.width - logo.width) // 2, 0))
    ImageDraw.Draw(out).text(((out.width - (x1 - x0)) // 2 - x0, logo.height + g - y0), spec['text'],
                             font=font, fill=INK[theme] + (255,))
    return out


def pure_bw(layer, thr):
    """Alleen zuiver zwart, zuiver wit of doorzichtig. Zachte randen ontstaan pas bij het verkleinen."""
    out = np.zeros(layer.shape, np.float32)
    out[..., :3] = np.where(lum(layer[..., :3])[..., None] > 127, 255, 0)
    smooth = ndimage.gaussian_filter(layer[..., 3], max(layer.shape[:2]) / 900)
    out[..., 3] = np.where(smooth >= thr * 255, 255, 0)
    return out


def join_stack(spec, theme):
    """Logo boven het woordmerk; ratio = logobreedte / tekstbreedte, gap = tussenruimte / logohoogte."""
    top, bottom = (trimmed(s, theme) for s in spec['stack'])
    top = scaled(top, top.height * spec['ratio'] * bottom.width / top.width)
    g = round(spec['gap'] * top.height)
    out = Image.new('RGBA', (max(top.width, bottom.width), top.height + g + bottom.height), (0, 0, 0, 0))
    out.alpha_composite(top, ((out.width - top.width) // 2, 0))
    out.alpha_composite(bottom, ((out.width - bottom.width) // 2, top.height + g))
    return out


def render(spec, theme, bw=False):
    if 'row' in spec:
        layer = np.asarray(join_row(spec, theme)).astype(np.float32)
    elif 'below' in spec:
        layer = np.asarray(join_below(spec, theme)).astype(np.float32)
    elif 'stack' in spec:
        layer = np.asarray(join_stack(spec, theme)).astype(np.float32)
    else:
        layer = layer_of(spec, theme)
    if bw:
        layer = pure_bw(layer, spec.get('thr', .5))
    out, s = finish(layer)
    if bw:                                   # ook na het verkleinen geen tussenkleuren, alleen zachte randen
        a = np.asarray(out).copy()
        a[..., :3] = np.where(lum(a[..., :3].astype(np.float32))[..., None] > 127, 255, 0)
        out = Image.fromarray(a)
    return out, s


def describe(spec):
    """Bron en bewerking voor bronnen.csv."""
    if 'row' in spec:
        d = [describe(s) for s in spec['row']]
        src, op = ' + '.join(x[0] for x in d), 'naast elkaar'
    elif 'stack' in spec:
        d = [describe(s) for s in spec['stack']]
        src, op = ' + '.join(x[0] for x in d), 'logo boven woordmerk'
    elif 'below' in spec:
        src, op = describe(spec['below'])[0], 'met tekst "%s" eronder' % spec['text']
    else:
        src, op = spec['src'], '+'.join(p[0] for p in spec['parts'])
    if spec.get('zwart'):
        op += ' (zwart, geen kleurversie)'
    return src, op


def main(only):
    rows = []
    for name in sorted(L):
        if only and name not in only:
            continue
        for slot, spec in L[name].items():
            for theme in ('licht', 'donker'):
                os.makedirs(os.path.join(OUT, theme), exist_ok=True)
                img, scale = render(spec, theme, bw=slot.endswith('_zw') or spec.get('zwart', False))
                img.save(os.path.join(OUT, theme, f'{name}_{slot}.png'), optimize=True)
            rows.append([f'{name}_{slot}.png', *describe(spec)])
        print(name, end=' ', flush=True)
    if not only:
        with open(os.path.join(OUT, 'bronnen.csv'), 'w', newline='') as f:
            c = csv.writer(f)
            c.writerow(['bestand', 'bron in sources', 'bewerking'])
            c.writerows(rows)
    print('\n', len(rows), 'logo\'s per thema')


if __name__ == '__main__':
    main(sys.argv[1:])
