#!/usr/bin/env python3
"""Render assets/preview.png from the PGM panels written by `morph demo`.

Usage: python3 tools/make_preview.py [panel_dir] [out_png]
Defaults: build/demo_out assets/preview.png
Only Pillow is required; the morphology itself is all C.
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

SCALE = 3
GAP = 16
TITLE_H = 36
HEADER_H = 70
FOOTER_H = 46
BG = (16, 19, 27)
PANEL_BG = (10, 12, 18)
TEXT = (235, 240, 248)
MUTED = (160, 172, 190)
ACCENT = (32, 161, 69)
PALETTE = [(32, 161, 69), (56, 132, 255), (255, 170, 40),
           (230, 80, 120), (150, 100, 255), (40, 200, 200)]


def read_pgm(path):
    data = Path(path).read_bytes()
    tokens, i = [], 0
    while len(tokens) < 4:
        while i < len(data) and chr(data[i]).isspace():
            i += 1
        if data[i:i + 1] == b"#":
            while data[i:i + 1] != b"\n":
                i += 1
            continue
        start = i
        while i < len(data) and not chr(data[i]).isspace():
            i += 1
        tokens.append(data[start:i].decode())
    i += 1  # single whitespace after maxval
    magic, w, h, _maxval = tokens[0], int(tokens[1]), int(tokens[2]), tokens[3]
    if magic == "P5":
        return Image.frombytes("L", (w, h), data[i:i + w * h])
    values = [int(v) for v in data[i:].split()][: w * h]
    img = Image.new("L", (w, h))
    img.putdata(values)
    return img


def read_stats(panel_dir):
    stats = {}
    for line in (Path(panel_dir) / "stats.txt").read_text().splitlines():
        key, _, value = line.partition("=")
        stats[key.strip()] = value.strip()
    return stats


def colorize_labels(gray):
    values = sorted({v for v in gray.getdata() if v})
    lut = {v: PALETTE[i % len(PALETTE)] for i, v in enumerate(values)}
    out = Image.new("RGB", gray.size, PANEL_BG)
    out.putdata([lut.get(v, PANEL_BG) for v in gray.getdata()])
    return out


def font(size, bold=False):
    names = ["DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf"]
    for base in ("/usr/share/fonts/truetype/dejavu/", ""):
        for name in names:
            try:
                return ImageFont.truetype(base + name, size)
            except OSError:
                continue
    return ImageFont.load_default()


def main():
    panel_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("build/demo_out")
    out_path = Path(sys.argv[2]) if len(sys.argv) > 2 else Path("assets/preview.png")
    stats = read_stats(panel_dir)

    panels = [
        ("original.pgm", f"1  Original + salt noise — {stats['components_before']} components", False),
        ("opening.pgm", f"2  Opening 3x3 — {stats['components_after']} components left", False),
        ("closing.pgm", f"3  Closing 9x9 — ring hole {stats['hole_before']} -> {stats['hole_after']} px", False),
        ("gradient.pgm", "4  Morphological gradient (dilate - erode)", False),
        ("skeleton.pgm", f"5  Zhang-Suen skeleton — {stats['skeleton_pixels']} px", False),
        ("components.pgm", f"6  Connected components after opening ({stats['components_after']})", True),
    ]
    images = []
    for name, title, colorize in panels:
        gray = read_pgm(panel_dir / name)
        img = colorize_labels(gray) if colorize else gray.convert("RGB")
        images.append((img, title))

    pw, ph = images[0][0].size[0] * SCALE, images[0][0].size[1] * SCALE
    width = 3 * pw + 4 * GAP
    height = HEADER_H + 2 * (TITLE_H + ph) + 3 * GAP + FOOTER_H
    canvas = Image.new("RGB", (width, height), BG)
    draw = ImageDraw.Draw(canvas)
    draw.text((GAP, 14), "image-morphology-lab", font=font(30, bold=True), fill=TEXT)
    draw.text((GAP, 48),
              "Binary + grayscale morphology in pure C11 — every panel below is real program output",
              font=font(17), fill=MUTED)

    for idx, (img, title) in enumerate(images):
        col, row = idx % 3, idx // 3
        x = GAP + col * (pw + GAP)
        y = HEADER_H + GAP + row * (TITLE_H + ph + GAP)
        draw.rectangle([x, y, x + pw - 1, y + TITLE_H + ph - 1],
                       outline=(52, 62, 80), width=1)
        draw.text((x + 10, y + 8), title, font=font(17, bold=True), fill=TEXT)
        big = img.resize((pw, ph), Image.NEAREST)
        canvas.paste(big, (x, y + TITLE_H))

    footer = (f"Opening removed {stats['salt_pixels']} isolated salt pixels "
              f"({stats['components_before']} -> {stats['components_after']} components)  •  "
              f"Otsu threshold on grayscale twin: {stats['otsu_threshold']}  •  "
              "160x120 synthetic scene, deterministic seed")
    draw.text((GAP, height - FOOTER_H + 12), footer, font=font(17), fill=ACCENT)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    canvas.save(out_path)
    print(f"wrote {out_path} ({width}x{height}, {out_path.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
