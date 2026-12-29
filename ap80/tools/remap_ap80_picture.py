#!/usr/bin/env python3
"""Draw the AP80 Pro Max for the "Remap buttons" page: the right side with the
volume wheel, the three buttons and the LED, seen past the edge of the screen.

The player is a small model in tenths of its height, turned by YAW and shaded
flat; nothing is taken from a photograph. Two pictures come out, the silver
player for dark themes and the black one for light themes.

usage: remap_ap80_picture.py <output dir>       (needs node with playwright)

It also prints where the buttons ended up, for AP80_HITS in remap.c.
"""
import math
import os
import subprocess
import sys

W, H = 126, 520          # the picture, in panel pixels
BODY = 820.0             # height of the case in model units; it is 150 deep
CREST = 30.0             # how far the crest stands above the case
S = (H - 1) / (BODY + CREST)
YAW = math.radians(62)   # 90 would be straight at the side
FLANK_X = W - 9 - 150 * S * math.sin(YAW)  # where the front edge falls

WHEEL_Y, WHEEL_R = 248, 68
BUTTONS = [("prev", 437), ("play", 534), ("next", 631)]
LED_Y = 729


def p(y, z, x=0.0):
    """Model to picture: y down the side, z from the front to the back, x out."""
    return (FLANK_X + (x * math.cos(YAW) + z * math.sin(YAW)) * S, (y + CREST) * S)


def path(points):
    return "M" + " L".join("%.2f,%.2f" % q for q in points) + " Z"


def poly(points, fill, extra=""):
    # Stroked in its own fill, or the seams between the facets shine through.
    return '<path d="%s" fill="%s" stroke="%s" stroke-width=".5" stroke-linejoin="round" %s/>' % (
        path(points), fill, fill, extra)


def ring(y, z, x, r, n=72):
    return [p(y + r * math.sin(2 * math.pi * i / n), z + r * math.cos(2 * math.pi * i / n), x) for i in range(n)]


SILVER = dict(top="#eef0f2", front="#d9dbde", front2="#c3c6ca", plate="#b4b7bb", plate2="#a2a5aa", back="#85888d",
              back2="#777a7f", low="#696c71", notch="#8b8076", notch2="#57504a", rim="#f4f5f6", edge="#7c7f84",
              btn="#d3d5d8", btn_side="#7a7d82", btn_line="#6b6e73", mark="#54575c", seat="#7f8287")
BLACK = dict(top="#5b5d61", front="#4c4e52", front2="#424448", plate="#36383b", plate2="#2c2e31", back="#232427",
             back2="#1e1f22", low="#191a1c", notch="#54473a", notch2="#241f1a", rim="#6a6c70", edge="#0f1011",
             btn="#4a4c50", btn_side="#17181a", btn_line="#141517", mark="#b9bbbf", seat="#1a1b1d")


def draw(c):
    o = []
    # --- the front: a metal rim, the glass, and the dark panel behind it
    far = -(FLANK_X + 6) / (math.cos(YAW) * S)
    peak = -120
    o.append(poly([p(0, 0, 0), p(-8, 0, -25), p(-CREST, 0, peak), p(-12, 0, far), p(6, 0, far), p(6, 0, 0)], c["top"]))
    o.append(poly([p(-8, 0, -25), p(-CREST, 0, peak), p(4, 0, -70)], c["front2"]))
    o.append(poly([p(0, 0, 0), p(0, 0, far), p(BODY, 0, far), p(BODY, 0, 0)], c["rim"]))
    o.append(poly([p(7, 0, -11), p(7, 0, far), p(BODY - 7, 0, far), p(BODY - 7, 0, -11)], "url(#glass)"))
    o.append(poly([p(62, 0, -44), p(62, 0, far), p(BODY - 92, 0, far), p(BODY - 92, 0, -44)], "url(#panel)"))
    o.append('<path d="M%.2f,%.2f L%.2f,%.2f" stroke="#fff" stroke-opacity=".28" stroke-width=".8"/>' % (
        p(9, 0, -12) + p(BODY - 9, 0, -12)))

    # --- the side: first its outline, then the notch the wheel turns in
    o.append(poly([p(0, 0), p(0, 150), p(BODY, 150), p(BODY, 0)], c["plate"]))
    o.append(poly([p(120, 0), p(120, 150), p(380, 150), p(380, 0)], "url(#notch)"))

    # the block above the wheel
    a, b, d, e, m = p(10, 24, 8), p(10, 128, 8), p(111, 116, 10), p(111, 34, 10), p(145, 75, 11)
    o.append(poly([p(0, 0), a, e, p(146, 0)], c["front"]))
    o.append(poly([p(0, 0), p(0, 150), b, a], c["top"]))
    o.append(poly([p(0, 150), b, d, p(146, 150)], c["back"]))
    o.append(poly([a, b, d, m, e], "url(#plate)"))
    o.append(poly([e, m, p(166, 72, -4), p(146, 0)], c["low"]))
    o.append(poly([d, m, p(166, 78, -4), p(146, 150)], c["back2"]))

    # the long plate with the buttons, narrowing towards the LED
    n, f, g = p(326, 75, 11), p(396, 20, 10), p(396, 130, 10)
    q, r, t = p(752, 40, 9), p(790, 75, 9), p(752, 110, 9)
    o.append(poly([p(356, 0), n, f], c["top"]))
    o.append(poly([p(356, 0), p(330, 70, -4), n], c["front2"]))
    o.append(poly([p(356, 150), n, g], c["plate2"]))
    o.append(poly([p(356, 150), p(330, 80, -4), n], c["back"]))
    o.append(poly([p(356, 0), f, q, p(BODY, 0)], c["front"]))
    o.append(poly([p(356, 150), g, t, p(BODY, 150)], c["back"]))
    o.append(poly([p(BODY, 0), q, r], c["front2"]))
    o.append(poly([p(BODY, 150), t, r], c["low"]))
    o.append(poly([p(BODY, 0), r, p(BODY, 150)], c["back2"]))
    o.append(poly([n, f, q, r, t, g], "url(#plate)"))
    o.append('<path d="M%.2f,%.2f L%.2f,%.2f" stroke="%s" stroke-width=".9"/>' % (p(0, 0) + p(BODY, 0) + (c["edge"],)))

    # --- the wheel: the knurled band, then the bevel and the dished face
    base, rim_x, face_x = 2, 26, 36
    hull = [q for q in ring(WHEEL_Y, 75, base, WHEEL_R)]
    o.append(poly(ring(WHEEL_Y + 5, 80, 0, WHEEL_R + 3), "#000", 'opacity=".35"'))
    steps = 72
    for i in range(steps):
        # Only the half turned to the viewer; the rest is under the face.
        t0, t1 = 2 * math.pi * i / steps, 2 * math.pi * (i + 1) / steps
        if math.cos((t0 + t1) / 2) > 0.05:
            continue
        lean = 0.10
        quad = [p(WHEEL_Y + WHEEL_R * math.sin(k), 75 + WHEEL_R * math.cos(k), x)
                for k, x in ((t0, base), (t1, base), (t1 + lean, rim_x), (t0 + lean, rim_x))]
        light = 0.62 + 0.38 * math.sin(-(t0) + 0.4) if i % 2 else 0.35 + 0.2 * math.sin(-(t0) + 0.4)
        o.append(poly(quad, "rgb(%d,%d,%d)" % (236 * light, 186 * light, 132 * light)))
    o.append(poly(ring(WHEEL_Y, 75, rim_x, WHEEL_R), "url(#bevel)"))
    o.append(poly(ring(WHEEL_Y, 75, face_x, 45), "#8d6243"))
    o.append(poly(ring(WHEEL_Y, 75, face_x, 42), "url(#dish)"))

    # --- the buttons: stretched hexagons, standing 7 units proud
    def hexagon(y, x, grow=0.0):
        l, w = 38 + grow, 18 + grow
        return [p(y - l, 65, x), p(y - l, 85, x), p(y - l + 20, 75 + w, x), p(y + l - 20, 75 + w, x),
                p(y + l, 85, x), p(y + l, 65, x), p(y + l - 20, 75 - w, x), p(y - l + 20, 75 - w, x)]

    for name, y in BUTTONS:
        o.append(poly(hexagon(y, 10, 4), c["seat"]))
        for x in range(10, 18):
            o.append(poly(hexagon(y, x), c["btn_side"]))
        o.append('<path d="%s" fill="%s" stroke="%s" stroke-width=".6"/>' % (path(hexagon(y, 18)), c["btn"], c["btn_line"]))

        def line(pts):
            return '<path d="M%s" fill="none" stroke="%s" stroke-width="1.3" stroke-linecap="round" stroke-linejoin="round"/>' % (
                " L".join("%.2f,%.2f" % p(yy, zz, 18) for yy, zz in pts), c["mark"])
        if name == "prev":
            o.append(line([(y + 6, 65), (y - 7, 75), (y + 6, 85)]))
        elif name == "next":
            o.append(line([(y - 6, 65), (y + 7, 75), (y - 6, 85)]))
        else:
            o.append(line([(y - 1, 65), (y + 12, 75), (y - 1, 85)]))
            o.append(line([(y - 14, 70), (y - 7, 70)]))
            o.append(line([(y - 14, 80), (y - 7, 80)]))

    # --- the LED
    led = [p(LED_Y - 14 + (5 - 5 * math.cos(k)), 75 + 5.5 * math.sin(k), 10) for k in (i * math.pi / 8 for i in range(-4, 5))]
    led += [p(LED_Y + 14 - (5 - 5 * math.cos(k)), 75 - 5.5 * math.sin(k), 10) for k in (i * math.pi / 8 for i in range(-4, 5))]
    o.append('<path d="%s" fill="#35e0ea" stroke="#0d8b95" stroke-width=".7"/>' % path(led))

    def grad(gid, stops, box):
        return '<linearGradient id="%s" x1="%s" y1="%s" x2="%s" y2="%s">%s</linearGradient>' % (
            (gid,) + box + ("".join('<stop offset="%s" stop-color="%s"/>' % s for s in stops),))
    defs = (grad("glass", ((0, "#0b0c0e"), (1, "#1b1d21")), (0, 0, 1, 0))
            + grad("panel", ((0, "#363a42"), (.55, "#1d2025"), (1, "#0c0d0f")), (0, 0, .25, 1))
            + grad("plate", ((0, c["plate"]), (.5, c["plate"]), (1, c["plate2"])), (0, 0, 0, 1))
            + grad("notch", ((0, c["notch2"]), (.5, c["notch"]), (1, c["notch2"])), (0, 0, 1, 0))
            + grad("bevel", ((0, "#f2cfa4"), (.45, "#c99566"), (1, "#8a5d3c")), (0, 0, .7, 1))
            + grad("dish", ((0, "#b98062"), (.6, "#dcae90"), (1, "#f0cdb2")), (0, 0, .6, 1)))
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d"><defs>%s</defs>%s</svg>' % (W, H, defs, "".join(o)))


SHOT = """
const { chromium } = require('playwright');
const fs = require('fs');
(async () => {
  const b = await chromium.launch();
  for (const [svg, png] of JSON.parse(process.argv[2])) {
    const page = await b.newPage({ viewport: { width: %d, height: %d } });
    await page.setContent('<body style="margin:0;background:transparent">' + fs.readFileSync(svg, 'utf8'));
    await page.screenshot({ path: png, omitBackground: true });
  }
  await b.close();
})();
""" % (W, H)

if __name__ == "__main__":
    import json
    import tempfile
    out = sys.argv[1]
    with tempfile.TemporaryDirectory() as tmp:
        jobs = []
        for name, colours in (("dark", SILVER), ("light", BLACK)):
            svg = os.path.join(tmp, name + ".svg")
            with open(svg, "w") as f:
                f.write(draw(colours))
            jobs.append([svg, os.path.abspath(os.path.join(out, "remap-ap80-%s.png" % name))])
        js = os.path.join(tmp, "shot.js")
        with open(js, "w") as f:
            f.write(SHOT)
        subprocess.run(["node", js, json.dumps(jobs)], check=True)
    print("wheel: centre %.0f, radius %.0f" % (p(WHEEL_Y, 75)[1], WHEEL_R * S))
    for name, y in BUTTONS:
        print("%s: centre %.0f, height %.0f" % (name, p(y, 75)[1], 76 * S))
