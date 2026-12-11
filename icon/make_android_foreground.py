"""Write Android adaptive-icon foregrounds that keep the icon inside the 66dp safe zone."""
import sys
from PIL import Image

src, res = sys.argv[1], sys.argv[2]
icon = Image.open(src).convert("RGBA")
icon = icon.crop(icon.split()[3].getbbox())
for d in ("mdpi", "hdpi", "xhdpi", "xxhdpi", "xxxhdpi"):
    p = f"{res}/mipmap-{d}/ic_launcher_foreground.png"
    size = Image.open(p).size[0]
    box = round(size * 0.60)          # content box inside the 66/108 safe circle
    k = box / max(icon.size)
    im = icon.resize((round(icon.size[0] * k), round(icon.size[1] * k)), Image.LANCZOS)
    out = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    out.alpha_composite(im, ((size - im.size[0]) // 2, (size - im.size[1]) // 2))
    out.save(p)
    print(p, size)
