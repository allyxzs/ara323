"""Gera assets/demo.gif, assets/print.png e assets/wave.svg (ilustrações).

O GIF anima a série de Fourier formando a onda quadrada, com
N = 1, 3, 5, 9, 15 e 25 termos. O PNG é o espectro estático de
um sinal de dois tons (1 Hz + 20 Hz). O SVG é a prévia
ilustrativa da onda quadrada com a soma parcial N=9. As somas
parciais usam os mesmos coeficientes do projeto (b_k = 4/(pi k)
para k ímpar) e o espectro é calculado por DFT direta.
"""
import cmath
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parents[1] / "assets"

try:
    FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"

    def font(n):
        return ImageFont.truetype(FONT, n)

    def font_bold(n):
        return ImageFont.truetype(FONT.replace("DejaVuSans.ttf", "DejaVuSans-Bold.ttf"), n)
except OSError:
    def font(n):
        return ImageFont.load_default()

    font_bold = font

BG = "#1b1829"
GRID = "#2b2542"
AXIS = "#6b5f80"
PURPLE = "#7c4dff"
GREEN = "#00c853"
CYAN = "#00e5ff"
TEXT = "#c9a9e9"
WHITE = "#ffffff"


def partial_square(n_terms, t):
    """Soma parcial da quadrada com N termos (k ímpares)."""
    s = 0.0
    k = 1
    for _ in range(n_terms):
        s += (4.0 / (math.pi * k)) * math.sin(k * t)
        k += 2
    return s


def square_exact(t):
    x = (t + math.pi) % (2 * math.pi) - math.pi
    return 1.0 if x >= 0 else -1.0


def draw_grid(draw, w, h, ml, mr, mt, mb):
    for i in range(5):
        x = ml + (w - ml - mr) * i / 4
        draw.line([(x, mt), (x, h - mb)], fill=GRID, width=1)
        y = mt + (h - mt - mb) * i / 4
        draw.line([(ml, y), (w - mr, y)], fill=GRID, width=1)
    draw.line([(ml, h - mb), (w - mr, h - mb)], fill=AXIS, width=2)
    draw.line([(ml, mt), (ml, h - mb)], fill=AXIS, width=2)


def demo_gif():
    W, H = 820, 560
    ml, mr, mt, mb = 70, 30, 50, 50
    frames = []
    for n_terms in (1, 3, 5, 9, 15, 25):
        img = Image.new("RGB", (W, H), BG)
        draw = ImageDraw.Draw(img)
        draw.text((24, 14),
                  f"Série de Fourier da onda quadrada — N = {n_terms} termos",
                  fill=TEXT, font=font_bold(20))
        draw_grid(draw, W, H, ml, mr, mt, mb)
        ts = [(-math.pi + 2 * math.pi * i / 200) for i in range(201)]
        # Onda exata (cinza).
        px = [ml + (W - ml - mr) * (t + math.pi) / (2 * math.pi) for t in ts]
        py = [H - mb - (H - mt - mb) * (square_exact(t) + 1.3) / 2.6
              for t in ts]
        draw.line(list(zip(px, py)), fill=AXIS, width=2)
        # Soma parcial (verde).
        py2 = [H - mb - (H - mt - mb) * (partial_square(n_terms, t) + 1.3) / 2.6
               for t in ts]
        draw.line(list(zip(px, py2)), fill=GREEN, width=3)
        draw.text((W // 2 - 20, H - 30), "t (rad)", fill=TEXT, font=font(15))
        frames.append(img)
    frames[0].save(
        OUT / "demo.gif", save_all=True, append_images=frames[1:],
        duration=[700] * 5 + [2000], loop=0, optimize=True,
    )
    print(f"demo.gif: {len(frames)} quadros")


def print_png():
    W, H = 820, 560
    ml, mr, mt, mb = 70, 30, 50, 50
    N, fs = 200, 100.0
    x = [math.sin(2 * math.pi * 1 * n / fs) +
         math.sin(2 * math.pi * 20 * n / fs) for n in range(N)]
    # DFT direta, bins 0..N/2.
    mags = []
    for k in range(N // 2 + 1):
        s = sum(x[n] * cmath.exp(-2j * math.pi * k * n / N)
                for n in range(N))
        mags.append(abs(s))
    mmax = max(mags)
    img = Image.new("RGB", (W, H), BG)
    draw = ImageDraw.Draw(img)
    draw.text((24, 14), "Espectro — dois tons: 1 Hz + 20 Hz (fs = 100 Hz)",
              fill=TEXT, font=font_bold(20))
    draw_grid(draw, W, H, ml, mr, mt, mb)
    fmax = fs / 2
    for k, m in enumerate(mags):
        if m < 0.5:
            continue
        f = k * fs / N
        px = ml + (W - ml - mr) * f / fmax
        py = H - mb - (H - mt - mb) * m / (mmax * 1.1)
        draw.line([(px, H - mb), (px, py)], fill=PURPLE, width=4)
        draw.text((px - 14, py - 24), f"{f:.0f} Hz", fill=TEXT,
                  font=font(15))
    draw.text((W // 2 - 60, H - 30), "frequência (Hz)", fill=TEXT,
              font=font(15))
    img.save(OUT / "print.png")
    print("print.png gerado")


def f1(x):
    r = round(x * 10) / 10
    return str(int(r)) if r == int(r) else str(r)


def wave_svg():
    w, h = 640, 470
    ml, mr, mt, mb = 56, 20, 20, 66
    ts = [(-math.pi + 2 * math.pi * i / 200) for i in range(201)]

    def px(t):
        return ml + (w - ml - mr) * (t + math.pi) / (2 * math.pi)

    def py(v):
        return (h - mb) - (h - mt - mb) * (v + 1.3) / 2.6

    parts = []
    parts.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}"><rect width="{w}" height="{h}" fill="{BG}"/>')
    for i in range(5):
        x = ml + (w - ml - mr) * i / 4
        parts.append(f'<line x1="{f1(x)}" y1="{mt}" x2="{f1(x)}" y2="{h - mb}" stroke="{GRID}" stroke-width="1"/>')
        y = mt + (h - mt - mb) * i / 4
        parts.append(f'<line x1="{ml}" y1="{f1(y)}" x2="{w - mr}" y2="{f1(y)}" stroke="{GRID}" stroke-width="1"/>')
    exact = " ".join(f"{f1(px(t))},{f1(py(square_exact(t)))}" for t in ts)
    parts.append(f'<polyline fill="none" stroke="{AXIS}" stroke-width="1.5" points="{exact}"/>')
    soma = " ".join(f"{f1(px(t))},{f1(py(partial_square(9, t)))}" for t in ts)
    parts.append(f'<polyline fill="none" stroke="{GREEN}" stroke-width="2.5" points="{soma}"/>')
    parts.append(f'<text x="{w - mr}" y="{mt + 16}" fill="{GREEN}" font-family="Arial" font-size="13" text-anchor="end">N = 9</text>')
    parts.append(f'<text x="{w // 2}" y="{h - mb + 18}" fill="{TEXT}" font-family="Arial" font-size="13" text-anchor="middle">t (rad)</text>')
    parts.append(f'<text x="{w // 2}" y="{h - 8}" fill="{AXIS}" font-family="Arial" font-size="12" text-anchor="middle">Prévia ilustrativa — onda quadrada e soma parcial com N=9 termos.</text>')
    parts.append("</svg>")
    (OUT / "wave.svg").write_text("".join(parts), encoding="utf-8")
    print("wave.svg gerado")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    demo_gif()
    print_png()
    wave_svg()
    for name in ("demo.gif", "print.png", "wave.svg"):
        p = OUT / name
        print(f"{name}: {p.stat().st_size} bytes")
