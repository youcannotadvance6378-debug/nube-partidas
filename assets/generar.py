"""Genera el icono y las pantallas de carga (dibujo propio)."""
import os
from PIL import Image, ImageDraw, ImageFont

BG, BLUE, WHITE, GREY, DARK = (18, 22, 34), (80, 156, 255), (240, 243, 250), (150, 158, 178), (30, 36, 54)
HERE = os.path.dirname(os.path.abspath(__file__))
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"


def logo(size):
    """Nube con un disquete, dibujada a 4x para suavizar los bordes."""
    n = size * 4
    im = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    u = n / 100
    box = lambda a, b, c, e: [a * u, b * u, c * u, e * u]
    for shape in (box(6, 38, 46, 78), box(24, 18, 70, 66), box(52, 34, 94, 78)):
        d.ellipse(shape, fill=BLUE)
    d.rounded_rectangle(box(22, 52, 78, 78), radius=6 * u, fill=BLUE)
    d.polygon([(33 * u, 38 * u), (62 * u, 38 * u), (68 * u, 44 * u), (68 * u, 73 * u), (33 * u, 73 * u)], fill=WHITE)
    d.rectangle(box(40, 38, 58, 49), fill=DARK)
    d.rectangle(box(51, 40, 55, 47), fill=WHITE)
    d.rectangle(box(39, 56, 62, 73), fill=DARK)
    for y in (60, 65):
        d.rectangle(box(42, y, 59, y + 2), fill=WHITE)
    return im.resize((size, size), Image.LANCZOS)


def splash(w, h):
    im = Image.new("RGB", (w, h), BG)
    d = ImageDraw.Draw(im)
    art = logo(int(h * 0.52))
    im.paste(art, ((w - art.width) // 2, int(h * 0.12)), art)
    for text, y, size, color in (("Nube Partidas", 0.66, 0.11, WHITE),
                                 ("Your game saves on your own Google Drive", 0.82, 0.045, GREY)):
        d.text((w / 2, h * y), text, font=ImageFont.truetype(FONT, int(h * size)), fill=color, anchor="ma")
    return im


icon = Image.new("RGBA", (128, 128), BG + (255,))
art = logo(120)
icon.paste(art, (4, 4), art)
icon.save(os.path.join(HERE, "icono.png"))
splash(1280, 720).save(os.path.join(HERE, "carga_tv.png"))
splash(854, 480).save(os.path.join(HERE, "carga_gamepad.png"))
