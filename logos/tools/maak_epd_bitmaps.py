#!/usr/bin/env python3
"""E-paper merklogo's per schermresolutie, zonder schaling op de logger.

Uitvoer in gear_logos/epd/:
  Logos_213.h  merklogo's 44x44, ESP-logo 40x40   (2,13")
  Logos_266.h  merklogo's 56x56, ESP-logo 50x50   (2,66")
  png/<maat>/<naam>.png en overzicht.png als voorbeeld.
Formaat merklogo's: zoals Fonts/BitmapSurfbuddies.h (rijen MSB eerst, byte-uitgelijnd, 0 = inkt, gespiegeld),
dezelfde arraynamen; ESP-logo zoals runtimeLogo (1 = inkt, niet gespiegeld).
Bron: de zwart-wit weblogo's, opnieuw opgebouwd op volle resolutie met maak_web_logos.py.
Uitzonderingen: uit Simons nieuwe referentiebestanden (REFERENCES).
Nodig: pillow, numpy, scipy, resvg-py.
"""
import io, os, re, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import maak_web_logos as W

FW = os.path.join(HERE, '..', 'Rtos6_ui')
OUT = os.path.join(HERE, 'epd')
SIZES = {'213': (44, 40), '266': (56, 50)}          # merklogo, ESP-logo

# (arraynaam, board-nr, zeil-nr, bron) ; bron = slug van een weblogo, of None = huidige bitmap houden
LOGOS = [
    ('Starboard_logoS_zwart', 1, None, 'starboard'),
    ('Fanatic_logoS_zwart', 2, None, 'fanatic'),
    ('JP_logoS_zwart', 3, None, 'jp'),
    ('NoveNove_logoS_zwart', 4, None, 'nove-nove'),
    ('Mistral_logoS_zwart', 5, None, 'mistral'),
    ('Goya_logoS_zwart', 6, None, 'goya'),
    ('Patrik_logoS_zwart', 7, 15, 'patrik'),
    ('Severne_logoS_zwart', 8, 10, None),             # Simon: oude versie mooier
    ('Tabou_logoS_zwart', 9, None, 'tabou'),
    ('F2_logo_zwart', 10, None, None),                # Simon: oude versie mooier
    ('epd_bitmap_Schwechater', 11, None, None),       # geen weblogo (Schweighofer)
    ('Thommen1_logo_BW', 12, None, None),             # Simon: oude versie mooier
    ('BIC_logo_BW', 13, None, 'bic'),
    ('Carbon_art', 14, None, 'carbon-art'),
    ('FutureFly_logo_zwart', 15, None, 'future-fly'),
    ('OneHundred_logoS_zwart', 16, None, 'one-hundred'),
    ('FMX_logoS_zwart', 17, None, 'fmx'),
    ('Phantom_logoS_zwart', 18, 14, 'phantom'),
    ('f4_foils_logoS_zwart', 19, None, 'f4-foils'),
    ('Logo_LISA', 20, None, 'lisa'),
    ('GAsails_logoS_zwart', None, 1, 'ga-driehoek'),
    ('DuoTone_logoS_zwart', None, 2, 'duotone'),
    ('NP_logoS_zwart', None, 3, 'neilpryde-extra'),
    ('Pryde_logoS_zwart', None, 4, 'neilpryde'),
    ('Loftsails_logoS_zwart', None, 5, None),          # Simon: oude versie mooier
    ('Gunsails_logoS_zwart', None, 6, 'gunsails'),
    ('Point7_logoS_zwart', None, 7, 'point-7'),
    ('Simmer_logoS_zwart', None, 8, 'simmer'),
    ('Naish_logoS_zwart', None, 9, 'naish'),
    ('S2maui_logoS_zwart', None, 11, 's2-maui'),
    ('North_Sails_logoS_zwart', None, 12, 'north-sails'),
    ('Challenger_Sails_logoS_zwart', None, 13, 'challenger'),
    ('Logo_LISA_vertical', None, 16, None),           # Simon: oude versie mooier
]
# Nieuwe referenties van Simon (3-12-2026, in logos/sources) voor de uitzonderingen.
REFERENCES = {
    'Severne_logoS_zwart': 'Severne-logo-black.png',
    'F2_logo_zwart': 'F2logo.png',                    # Simon 3-12: beter dan f2-3logo.png
    # Schwechater: Simon 3-12: de oude ovale bitmap blijft (79x132), verkleind naar de logohoogte.
    'Thommen1_logo_BW': 'Thommen1_logo_BW.png',
    'Loftsails_logoS_zwart': 'Loftsails_logo_BW.png',
    'Logo_LISA_vertical': 'lisa-logo-color.png',
}
FILLED = set()
LIGHT_INK = {'epd_bitmap_Schwechater'}       # alleen de witte letters zijn inkt, zonder rode schaduw
# Alternatief uit een nieuwe bron voor de uitzonderingen, alleen als voorbeeld (niet in de headers).
ALTERNATIVES = {}


def current_bitmaps():
    """Huidige merklogo's uit de firmware: naam -> (zwart/wit-array, b, h)."""
    src = open(os.path.join(FW, 'Fonts', 'BitmapSurfbuddies.h'), errors='replace').read()
    data = {}
    for m in re.finditer(r'(\w+)\s*\[\s*\d*\s*\]\s*PROGMEM\s*=\s*\{(.*?)\};', src, re.S):
        body = re.sub(r'//[^\n]*', '', m.group(2))
        data[m.group(1)] = bytes(int(x, 0) for x in re.findall(r'0[xX][0-9a-fA-F]+|\b\d+\b', body))
    cpp = open(os.path.join(FW, 'E_paper.cpp'), errors='replace').read()
    dims = {n: (int(w), int(h)) for n, w, h in re.findall(r'return logo\((\w+), (\d+), (\d+)\)', cpp)}
    out = {}
    for name, (w, h) in dims.items():
        rb = (w + 7) // 8
        bits = np.unpackbits(np.frombuffer(data[name].ljust(rb * h, b'\xff'), np.uint8)).reshape(h, rb * 8)[:, :w]
        out[name] = (bits == 0)[:, ::-1]               # True = inkt, niet meer gespiegeld
    return out


def web_mask(slug):
    """Zwart-wit weblogo op volle resolutie: True = inkt."""
    spec = W.L[slug]['logo_zw']
    layer = W.pure_bw(W.layer_of(spec, 'licht'), spec.get('thr', .5))
    return (layer[..., 3] > 127) & (layer[..., 0] < 128)


def ref_mask(name):
    """Referentiebestand: alles wat duidelijk niet wit en niet doorzichtig is, is inkt (wit binnen het logo blijft wit)."""
    ref = REFERENCES[name]
    file, box = ref if isinstance(ref, tuple) else (ref, (0, 0, 1, 1))
    a = W.load(file)
    x0, y0, x1, y1 = W.region(a, box)
    a = a[y0:y1, x0:x1]
    if name in FILLED:                                # hele vorm inkt (letters met witte binnenkant)
        return ndimage.binary_fill_holes(a[..., 3] > 127)
    if name in LIGHT_INK:
        return (a[..., 3] > 127) & (W.lum(a[..., :3]) > 170)
    rgb = W.flat(a, W.WHITE)
    return np.sqrt(((rgb - 255) ** 2).sum(-1)) > 110


def f2_bitmap(box):
    """F2 uit f2-3logo.png (links onder): rode F en zwarte 2 met hun zwarte rand, en altijd een witte lijn
    van 1 pixel tussen vulling en rand (in de bron maar ~4 px breed, die zou bij verkleinen wegvallen)."""
    file, crop = REFERENCES['F2_logo_zwart']
    a = W.load(file)
    x0, y0, x1, y1 = W.region(a, crop)
    rgb = W.flat(a[y0:y1, x0:x1], W.WHITE)
    ink = np.sqrt(((rgb - 255) ** 2).sum(-1)) > 110
    lab, n = ndimage.label(ink)
    top = set(lab[0][lab[0] > 0])                    # staart van het logo erboven
    ink &= ~np.isin(lab, list(top))
    outside = ~ndimage.binary_fill_holes(ink)       # achtergrond rond het logo
    lab, n = ndimage.label(ink)
    rim = np.isin(lab, np.unique(lab[ndimage.binary_dilation(outside) & ink]))
    fill = ink & ~rim                                # rode F en zwarte 2, binnen de witte lijn
    whole = ndimage.binary_fill_holes(ink)
    small_whole, small_fill = (fit_like(m, whole, box) for m in (whole, fill))
    ring = ndimage.binary_dilation(small_fill) & ~small_fill
    return small_whole & ~ring


def fit_like(mask, ref, box):
    """Als fit(), maar met de uitsnede en schaal van ref, zodat lagen precies op elkaar passen."""
    ys, xs = np.where(ref)
    ys0, ys1, xs0, xs1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    m = mask[ys0:ys1, xs0:xs1]
    h, w = m.shape
    s = min(box / w, box / h)
    tw, th = max(1, round(w * s)), max(1, round(h * s))
    im = Image.fromarray((m * 255).astype(np.uint8)).resize((tw * 8, th * 8), Image.BOX).resize((tw, th), Image.BOX)
    out = np.zeros((box, box), bool)
    out[(box - th) // 2:(box - th) // 2 + th, (box - tw) // 2:(box - tw) // 2 + tw] = np.asarray(im) >= 128
    return out


def fit(mask, box):
    """Bijsnijden en zacht verkleinen (oppervlakte-gemiddelde) naar binnen box x box, dan drempel."""
    ys, xs = np.where(mask)
    mask = mask[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    h, w = mask.shape
    s = min(box / w, box / h)
    tw, th = max(1, round(w * s)), max(1, round(h * s))
    # licht gladstrijken (0,35 doelpixel): ruis en trapjes van de bron vallen weg, dunne lijnen breken minder
    soft = ndimage.gaussian_filter(mask.astype(np.float32), 0.35 / s) if s < 1 else mask.astype(np.float32)
    im = Image.fromarray((soft * 255).astype(np.uint8))
    if s < 1:                                         # voorfilter, anders kleven dunne lijnen aan elkaar
        big = im.resize((tw * 8, th * 8), Image.BOX)
        im = big.resize((tw, th), Image.BOX)
    else:
        im = im.resize((tw, th), Image.LANCZOS)
    small = np.asarray(im) >= 128
    out = np.zeros((box, box), bool)
    out[(box - th) // 2:(box - th) // 2 + th, (box - tw) // 2:(box - tw) // 2 + tw] = small
    return out


def fit_keep(mask, box):
    """Voor een hoge bitmap (Schwechater): hoogte box, breedte naar verhouding."""
    ys, xs = np.where(mask)
    mask = mask[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    h, w = mask.shape
    tw = max(1, round(w * box / h))
    # Lanczos houdt de witte letters in het ovaal het best leesbaar (getest 3-12 tegen box en nearest).
    im = Image.fromarray((mask * 255).astype(np.uint8)).resize((tw, box), Image.LANCZOS)
    return np.asarray(im) >= 128


def c_array(name, mask, comment, invert_mirror=True):
    h, w = mask.shape
    bits = ~mask[:, ::-1] if invert_mirror else mask
    rb = (w + 7) // 8
    pad = np.zeros((h, rb * 8), bool) | invert_mirror
    pad[:, :w] = bits
    data = np.packbits(pad, axis=1).tobytes()
    rows = ['\t' + ', '.join('0x%02x' % b for b in data[i:i + 16]) + ',' for i in range(0, len(data), 16)]
    rows[-1] = rows[-1].rstrip(',')
    return f'// {comment}\nconst unsigned char {name}[{len(data)}] PROGMEM = {{\n' + '\n'.join(rows) + '\n};\n'


def esp_logo():
    """ESP-GPS-logo uit het 180-px app-icoon (favicon.h): True = inkt."""
    src = open(os.path.join(FW, 'favicon.h')).read()
    a = src.index('kEspGpsIcon180[] PROGMEM = {')
    body = src[a:src.index('};', a)]
    png = bytes(int(x, 0) for x in re.findall(r'0x[0-9a-fA-F]+', body))
    im = Image.open(io.BytesIO(png)).convert('RGBA')
    bg = Image.new('RGBA', im.size, 'white')
    bg.alpha_composite(im)
    g = np.asarray(bg.convert('L'))
    ink = g < 128
    # alleen het donkere symbool: buitenrand (afgeronde tegel) weglaten als die aan de rand vastzit
    lab, n = ndimage.label(~ink)
    return ink, im


def main():
    os.makedirs(OUT, exist_ok=True)
    cur = current_bitmaps()
    masks = {}
    for name, b, z, slug in LOGOS:
        masks[name] = ('web', web_mask(slug)) if slug else ('ref', ref_mask(name)) if name in REFERENCES else ('oud', cur[name])
    alts = {n: web_mask(s) for n, s in ALTERNATIVES.items()}
    esp, esp_png = esp_logo()
    made = {}
    for res, (box, ebox) in SIZES.items():
        parts = [f'// E-paper merklogo\'s {box}x{box} voor het {res[0]},{res[1:]}" scherm, gemaakt met gear_logos/maak_epd_bitmaps.py.\n'
                 f'// Formaat merklogo\'s: als Fonts/BitmapSurfbuddies.h (0 = inkt, gespiegeld); tekenen met logo(naam, b, h).\n'
                 f'#pragma once\n#define LOGO_PX {box}\n#define ESP_LOGO_PX {ebox}\n\n']
        made[res] = {}
        for name, b, z, slug in LOGOS:
            kind, m = masks[name]
            if name == 'epd_bitmap_Schwechater':      # hoog logo: op logohoogte, midden in een vierkant (Simon: alles vierkant)
                k = fit_keep(m, box)
                bm = np.zeros((box, box), bool)
                bm[:, (box - k.shape[1]) // 2:(box - k.shape[1]) // 2 + k.shape[1]] = k
            else:
                bm = fit(m, box)
            made[res][name] = bm
            where = ', '.join(x for x in (f'board {b}' if b else '', f'zeil {z}' if z else '') if x)
            src = f'weblogo {slug}' if slug else f'referentie {REFERENCES[name]}'.replace('(', '').replace(')', '') if name in REFERENCES else 'huidige bitmap, herschaald'
            parts.append(c_array(name, bm, f'{where}: {src}, {bm.shape[1]}x{bm.shape[0]}'))
            d = os.path.join(OUT, 'png', res)
            os.makedirs(d, exist_ok=True)
            Image.fromarray(np.where(bm, 0, 255).astype(np.uint8)).save(os.path.join(d, name + '.png'))
        em = fit(esp, ebox)
        made[res]['ESP'] = em
        parts.append(c_array('runtimeLogo', em, f'ESP-GPS-logo {ebox}x{ebox} uit het app-icoon (formaat runtimeLogo: 1 = inkt)', invert_mirror=False))
        Image.fromarray(np.where(em, 0, 255).astype(np.uint8)).save(os.path.join(OUT, 'png', res, 'ESP_logo.png'))
        with open(os.path.join(OUT, f'Logos_{res}.h'), 'w') as f:
            f.write('\n'.join(parts))
        print(res, len(made[res]), 'bitmaps')
    overview(cur, made, alts, esp)


def overview(cur, made, alts, esp):
    F = ImageFont.truetype('/System/Library/Fonts/Supplemental/Arial.ttf', 13)
    FB = ImageFont.truetype('/System/Library/Fonts/Supplemental/Arial Bold.ttf', 18)
    Z = 3
    rows = [(n, b, z, s) for n, b, z, s in LOGOS] + [('ESP', None, None, 'esp')]
    cols = ['huidig (48)', '2,13" (44)', '2,66" (56)', 'alternatief 56']
    CW, RH, LW = 56 * Z + 16, 56 * Z + 26, 190
    out = Image.new('RGB', (LW + len(cols) * CW, 50 + len(rows) * RH), (226, 229, 234))
    d = ImageDraw.Draw(out)
    d.text((10, 12), 'E-paperlogo\'s op ware pixelmaat x3 (geel = uitzondering: nieuwe referentie of oude bitmap)', font=FB, fill='black')
    for j, c in enumerate(cols):
        d.text((LW + j * CW + 6, 34), c, font=F, fill='black')
    for i, (name, b, z, slug) in enumerate(rows):
        y = 52 + i * RH
        keep = slug is None
        d.rectangle((0, y - 2, out.width, y + RH - 6), fill=(255, 243, 200) if keep else (226, 229, 234))
        label = 'ESP-GPS-logo' if name == 'ESP' else ' / '.join(x for x in (f'board {b}' if b else '', f'zeil {z}' if z else '') if x)
        d.text((8, y + 6), label, font=FB, fill='black')
        d.text((8, y + 30), slug or str(REFERENCES.get(name, 'oud gehouden'))[:40], font=F, fill='black')
        imgs = [cur.get(name) if name != 'ESP' else None, made['213'][name], made['266'][name], None]
        if name in alts:
            imgs[3] = fit(alts[name], 56)
        for j, m in enumerate(imgs):
            if m is None:
                continue
            p = Image.fromarray(np.where(m, 0, 255).astype(np.uint8)).resize((m.shape[1] * Z, m.shape[0] * Z), Image.NEAREST)
            p.thumbnail((56 * Z, 56 * Z))
            cell = Image.new('L', (56 * Z, 56 * Z), 255)
            cell.paste(p, ((56 * Z - p.width) // 2, (56 * Z - p.height) // 2))
            out.paste(cell, (LW + j * CW + 6, y))
    out.save(os.path.join(OUT, 'overzicht.png'))


if __name__ == '__main__':
    main()
