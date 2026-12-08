"""Spielbilder (icon0.png) für die Vorschau-Daten: Farbverlauf mit den Initialen des Spiels - keine fremden Cover.
Aufruf: python3 preview_icons.py <ausgabe.png> "<Spielname>" <farbton 0-359>"""
import colorsys
import sys

from PIL import Image, ImageDraw, ImageFont

out, name, hue = sys.argv[1], sys.argv[2], int(sys.argv[3]) / 360
S = 256
top = tuple(int(c * 255) for c in colorsys.hsv_to_rgb(hue, 0.55, 0.95))
bottom = tuple(int(c * 255) for c in colorsys.hsv_to_rgb((hue + 0.08) % 1, 0.85, 0.45))
im = Image.new("RGB", (S, S))
px = im.load()
for y in range(S):
    for x in range(S):
        t = (x + y) / (2 * (S - 1))
        px[x, y] = tuple(round(a + (b - a) * t) for a, b in zip(top, bottom))
words = [w for w in name.replace(":", " ").split() if w[:1].isalnum()]
text = "".join(w[0] for w in words[:2]).upper()
d = ImageDraw.Draw(im)
font = ImageFont.load_default(size=120)
box = d.textbbox((0, 0), text, font=font)
d.text(((S - (box[2] - box[0])) / 2 - box[0], (S - (box[3] - box[1])) / 2 - box[1]), text, font=font, fill=(255, 255, 255))
im.save(out)
