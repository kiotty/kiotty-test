"""Compose the kiotty fox with a "test" badge in the bottom-right corner."""
import sys
from PIL import Image, ImageDraw

SRC = sys.argv[1]
OUT = sys.argv[2]
S = 4  # supersampling factor
OUTLINE = (54, 23, 10, 255)
CREAM = (255, 236, 205, 255)

base = Image.open(SRC).convert("RGBA")
W = base.size[0]
CX, CY, R = 1060, 1060, 225          # badge centre / radius on the 1324 canvas
LW = 34                               # outline width, close to the fox's line


def layer():
    return Image.new("RGBA", (W * S, W * S), (0, 0, 0, 0))


def s(*v):
    return [int(x * S) for x in v]


def circle(d, fill):
    d.ellipse(s(CX - R, CY - R, CX + R, CY + R), fill=OUTLINE)
    d.ellipse(s(CX - R + LW, CY - R + LW, CX + R - LW, CY + R - LW), fill=fill)


def thick_line(d, pts, width, fill):
    pts = [(x * S, y * S) for x, y in pts]
    d.line(pts, fill=fill, width=int(width * S), joint="curve")
    r = width * S / 2
    for x, y in (pts[0], pts[-1]):
        d.ellipse([x - r, y - r, x + r, y + r], fill=fill)


def check(d, cx, cy, k, w_out, w_in, color):
    pts = [(cx - 95 * k, cy + 5 * k), (cx - 25 * k, cy + 75 * k), (cx + 105 * k, cy - 80 * k)]
    thick_line(d, pts, w_out, OUTLINE)
    thick_line(d, pts, w_in, color)


def badge_check():
    im = layer(); d = ImageDraw.Draw(im)
    circle(d, (92, 184, 92, 255))
    check(d, CX, CY, 1.15, 0, 62, CREAM)
    return im


def badge_flask():
    im = layer(); d = ImageDraw.Draw(im)
    circle(d, (120, 190, 230, 255))
    # flask simplified to a plain triangle, lower part filled with green liquid
    top, bottom, half = CY - 135, CY + 115, 135
    tri = [(CX, top), (CX + half, bottom), (CX - half, bottom)]
    d.polygon([(x * S, y * S) for x, y in tri], fill=CREAM)
    lv = CY + 15
    t = (lv - top) / (bottom - top)
    liquid = [(CX - half * t, lv), (CX + half * t, lv), (CX + half, bottom), (CX - half, bottom)]
    d.polygon([(x * S, y * S) for x, y in liquid], fill=(110, 200, 90, 255))
    d.line([(x * S, y * S) for x, y in tri + [tri[0], tri[1]]], fill=OUTLINE, width=int(28 * S), joint="curve")
    return im


def badge_clipboard():
    im = layer(); d = ImageDraw.Draw(im)
    circle(d, (250, 200, 80, 255))
    x0, y0, x1, y1 = CX - 105, CY - 125, CX + 105, CY + 140
    d.rounded_rectangle(s(x0, y0, x1, y1), radius=24 * S, fill=OUTLINE)
    d.rounded_rectangle(s(x0 + 22, y0 + 22, x1 - 22, y1 - 22), radius=10 * S, fill=CREAM)
    # clip
    d.rounded_rectangle(s(CX - 55, y0 - 30, CX + 55, y0 + 30), radius=14 * S, fill=OUTLINE)
    d.rounded_rectangle(s(CX - 35, y0 - 12, CX + 35, y0 + 12), radius=8 * S, fill=(170, 170, 170, 255))
    # check rows
    for i, yy in enumerate((CY - 30, CY + 55)):
        cx = x0 + 65
        pts = [(cx - 22, yy), (cx - 4, yy + 18), (cx + 26, yy - 20)]
        thick_line(d, pts, 16, (70, 160, 70, 255))
        thick_line(d, [(cx + 50, yy), (x1 - 45, yy)], 16, OUTLINE)
    return im


VARIANTS = {"a_check": badge_check, "b_flask": badge_flask, "c_clipboard": badge_clipboard}
for name, fn in VARIANTS.items():
    b = fn().resize((W, W), Image.LANCZOS)
    out = Image.alpha_composite(base, b)
    out.save(f"{OUT}/kiotty_test_{name}.png")
    print("wrote", name)
