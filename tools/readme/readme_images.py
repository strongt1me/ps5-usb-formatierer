"""README-Bilder ins Repository: docs/images/logo.png (abgerundet, transparent) und docs/images/<sprache>/*.webp"""
import os
import sys

from PIL import Image, ImageDraw

RAW = sys.argv[1]
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
DST = os.path.join(ROOT, "docs", "images")
os.makedirs(DST, exist_ok=True)

icon = Image.open(os.path.join(ROOT, "usb_format", "app", "art", "icon.png")).convert("RGBA")
icon = icon.resize((320, 320), Image.LANCZOS)
mask = Image.new("L", icon.size, 0)
ImageDraw.Draw(mask).rounded_rectangle((0, 0, 319, 319), radius=64, fill=255)
icon.putalpha(mask)
icon.save(os.path.join(DST, "logo.png"), optimize=True)

def panels(im, x=268):
    """Bedienfelder (Kopf, Laufwerk, Reiterinhalt) als (oben, unten): Zeilen, in denen Spalte x die Farbe der Felder hat.
    x liegt im Innenrand der Felder, links neben ihrem Inhalt; die Farbe gibt das Kopffeld vor."""
    panel = im.getpixel((x, 150))
    out, start = [], None
    for y in range(im.height):
        hit = sum(abs(a - b) for a, b in zip(im.getpixel((x, y)), panel)) < 12
        if hit and start is None:
            start = y
        elif not hit and start is not None:
            out.append((start, y))
            start = None
    if start is not None:
        out.append((start, im.height))
    return [r for r in out if r[1] - r[0] > 40]


total = 0
for lang in ("de", "en", "it", "es", "fr"):
    d = os.path.join(DST, lang)
    os.makedirs(d, exist_ok=True)
    for name in ("web", "ps5", "dialog", "light", "help", "backup", "win_ps5", "win_std", "win_expert"):
        im = Image.open(os.path.join(RAW, f"{name}_{lang}.png")).convert("RGB")
        if name in ("web", "backup"):   # an Feldgrenzen schneiden, nie mitten durch Text oder Knöpfe
            p = panels(im)
            if len(p) < 3 or p[-1][1] >= im.height - 60:
                sys.exit(f"{name}_{lang}.png: Felder nicht gefunden oder Seite länger als das Bild ({p})")
            bottom = p[-1][1] + 60   # darunter Rand der Karte und die Fußzeile
            if name == "backup":   # Ausschnitt: Laufwerke, Reiter und der Bereich "Sichern & wiederherstellen"
                im = im.crop((116, p[1][0] - 14, 1164, bottom))
            else:
                im = im.crop((0, 0, im.width, bottom))
        if name in ("ps5", "dialog", "light", "help"):   # Galerie: alle im selben Seitenverhältnis (1,45 : 1)
            h = min(im.height, round(im.width / 1.45))
            w = min(im.width, round(h * 1.45))
            x = (im.width - w) // 2
            im = im.crop((x, 0, x + w, h))
        out = os.path.join(d, f"{name}.webp")
        im.save(out, "WEBP", quality=88, method=6)
        total += os.path.getsize(out)
print(f"logo.png {os.path.getsize(os.path.join(DST, 'logo.png'))} Bytes, 45 Bilder zusammen {total / 1e6:.1f} MB")
