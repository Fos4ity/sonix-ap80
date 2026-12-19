#!/usr/bin/env python3
"""Draws the Standalone tracks tile (tiles/standalone.png) for each icon pack on
the card, in that pack's own tile style, and the built-in picture
(sonix-player/assets/icons/standalone.png) from the built-in Statistics tile,
recoloured, with its glyph swapped.

usage: python3 standalone_pack_tiles.py <repo root> <lucide-static icons dir>
                                        <phosphor-core assets dir>
"""
import colorsys, io, os, re, sys
import cairosvg
from PIL import Image, ImageDraw

ROOT, LUC, PHO = sys.argv[1:4]
PACKS = os.path.join(ROOT, "ap80/sdcard/sonix-resource-overlay/icons")
TEAL = (167, 139, 250)       # the built-in tile's violet, lifted for dark screens
TEAL_FILL = (118, 80, 207)   # Phosphor Fill's plate
MOSAIC = "#4C5765"           # a Mosaic colour no Music tile uses yet
BUILTIN_HUE = 0.75           # violet, on the built-in tile's lightness and saturation
GLYPH = "file-music"
STROKE = {"Lucide Bold": 2.75, "Lucide Thin": 1.25, "Glass": 1.25}


def svg_png(svg, px, stroke=None, colour="#fff", scale_from=2.0):
    if stroke is not None:
        k = stroke / scale_from
        svg = re.sub(r'stroke-width="([\d.]+)"', lambda m: f'stroke-width="{float(m.group(1)) * k:.3f}"', svg)
    svg = svg.replace("currentColor", colour)
    png = cairosvg.svg2png(bytestring=svg.encode(), output_width=px, output_height=px)
    return Image.open(io.BytesIO(png)).convert("RGBA")


def hexc(c):
    return "#%02x%02x%02x" % c


def lucide_tile(stroke):
    im = Image.new("RGBA", (160, 160), (0, 0, 0, 0))
    g = svg_png(open(os.path.join(LUC, GLYPH + ".svg")).read(), 124, stroke, hexc(TEAL))
    im.alpha_composite(g, (18, 18))
    return im


def nothing_tile(dark):
    # As fill_icon_packs.py: a circle, the glyph as a dot matrix, a red dot.
    SS, N = 4, 256
    S = N * SS
    bg = (242, 242, 242, 255) if dark else (20, 20, 20, 255)
    fg = (0, 0, 0, 255) if dark else (242, 242, 242, 255)
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    m = int(S * 0.04)
    d.ellipse([m, m, S - m, S - m], fill=bg)
    gs = int(S * 0.50)
    mask = svg_png(open(os.path.join(LUC, GLYPH + ".svg")).read(), gs, 1.9, "#000").split()[3]
    pitch, r = int(gs / 19), gs / 19 * 0.42
    dots = Image.new("L", (gs, gs), 0)
    dd = ImageDraw.Draw(dots)
    small = mask.resize((gs // pitch, gs // pitch), Image.BOX)
    for y in range(small.height):
        for x in range(small.width):
            if small.getpixel((x, y)) > 85:
                cx, cy = x * pitch + pitch / 2, y * pitch + pitch / 2
                dd.ellipse([cx - r, cy - r, cx + r, cy + r], fill=255)
    im.paste(Image.new("RGBA", (gs, gs), fg), ((S - gs) // 2, (S - gs) // 2), dots)
    rr, cx, cy = S * 0.065, S * 0.80, S * 0.20
    d.ellipse([cx - rr, cy - rr, cx + rr, cy + rr], fill=(215, 25, 33, 255))
    return im.resize((N, N), Image.LANCZOS)


def mosaic_tile():
    colour = tuple(int(MOSAIC[i:i + 2], 16) for i in (1, 3, 5))
    im = Image.new("RGBA", (160, 160), colour + (255,))
    g = int(160 * 0.5)
    glyph = svg_png(open(os.path.join(LUC, GLYPH + ".svg")).read(), g, 1.25, "#ffffff")
    im.alpha_composite(glyph, ((160 - g) // 2, (160 - g) // 2))
    return im


def phosphor_fill_tile():
    base = Image.open(os.path.join(PACKS, "Phosphor Fill", "tiles", "album.png")).convert("RGBA")
    im = Image.new("RGBA", base.size, TEAL_FILL + (255,))
    im.putalpha(base.split()[3])
    g = svg_png(open(os.path.join(PHO, "fill", "file-audio-fill.svg")).read(), 80, None, "#fff")
    im.alpha_composite(g, ((base.width - 80) // 2, (base.height - 80) // 2))
    return im


def phosphor_duotone_tile():
    g = svg_png(open(os.path.join(PHO, "duotone", "file-audio-duotone.svg")).read(), 128, None, hexc(TEAL))
    im = Image.new("RGBA", (160, 160), (0, 0, 0, 0))
    im.alpha_composite(g, (16, 16))
    return im


def builtin_tile():
    # The built-in Statistics tile: its bars painted out with the colour beside
    # them, the whole tile turned violet, the glyph drawn on the front square.
    src = Image.open(os.path.join(ROOT, "sonix-player/assets/icons/stats.png")).convert("RGBA")
    px = src.load()
    out = src.copy()
    po = out.load()
    for y in range(src.height):
        last = None
        for x in range(src.width):
            c = px[x, y]
            if c[0] > 102 and c[3] > 100 and 28 <= x <= 76 and 66 <= y <= 106:
                if last:
                    po[x, y] = last
            else:
                last = c
    for y in range(out.height):
        for x in range(out.width):
            r, g, b, a = po[x, y]
            if a:
                _, light, sat = colorsys.rgb_to_hls(r / 255, g / 255, b / 255)
                r2, g2, b2 = colorsys.hls_to_rgb(BUILTIN_HUE, light, sat)
                po[x, y] = (int(r2 * 255), int(g2 * 255), int(b2 * 255), a)
    glyph = svg_png(open(os.path.join(LUC, GLYPH + ".svg")).read(), 46, 2.6, "#ffffff")
    out.alpha_composite(glyph, (52 - 23, 86 - 23))
    return out


def main():
    made = {
        "Lucide Bold": lucide_tile(STROKE["Lucide Bold"]),
        "Lucide Thin": lucide_tile(STROKE["Lucide Thin"]),
        "Glass": lucide_tile(STROKE["Glass"]),
        "Nothing": nothing_tile(True),
        "Nothing Light": nothing_tile(False),
        "Mosaic": mosaic_tile(),
        "Phosphor Fill": phosphor_fill_tile(),
        "Phosphor Duotone": phosphor_duotone_tile(),
    }
    for pack, im in made.items():
        out = os.path.join(PACKS, pack, "tiles", "standalone.png")
        im.save(out, optimize=True)
        print(out)
    out = os.path.join(ROOT, "sonix-player/assets/icons/standalone.png")
    builtin_tile().save(out, optimize=True)
    print(out)


main()
