#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""One PNG of the screen shots tests/ui_shot.c writes (one PPM per view, 240 x 240):

  tools/ui_sheet.py build/host/ui build/host/ui_ble -o build/screen-sheet.png

Every folder is a block of its own: its name above the images, then the views in file-name order, six per row,
each with its own name under it. The CI run keeps the PNG (and the PPMs) as an artifact, so a changed view can be
looked at without a browser or an FM-1.

A folder that is not there is skipped (a test that did not run); with no images at all there is no PNG and the
exit status is still 0. Pillow reads PPM itself; no font or Raqm is needed for the labels.
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

PER_ROW, PAD, LABEL = 6, 8, 16


def label_font():
    try:
        return ImageFont.load_default(size=13)
    except TypeError:                                # (Pillow before 10.1: one bitmap size)
        return ImageFont.load_default()


def main(argv):
    out = None
    if "-o" in argv:
        i = argv.index("-o")
        out = Path(argv[i + 1])
        argv = argv[:i] + argv[i + 2:]
    if not argv:
        sys.exit(__doc__)
    folders = [(Path(p), sorted(Path(p).glob("*.ppm"))) for p in argv]
    folders = [(p, f) for p, f in folders if f]
    if not folders:
        print("ui_sheet: no PPMs in " + ", ".join(argv) + " (no sheet)")
        return 0
    font = label_font()
    cell_w, cell_h = 240 + PAD, 240 + LABEL + PAD
    width = PAD + PER_ROW * cell_w
    rows = sum((len(f) + PER_ROW - 1) // PER_ROW for _, f in folders)
    height = PAD + len(folders) * (LABEL + PAD) + rows * cell_h
    sheet = Image.new("RGB", (width, height), (18, 20, 24))
    draw = ImageDraw.Draw(sheet)
    y = PAD
    for folder, files in folders:
        draw.text((PAD, y), f"{folder}  ({len(files)})", font=font, fill=(242, 160, 61))
        y += LABEL + PAD
        for n, p in enumerate(files):
            x = PAD + (n % PER_ROW) * cell_w
            if n and n % PER_ROW == 0:
                y += cell_h
            try:
                sheet.paste(Image.open(p).convert("RGB"), (x, y))
            except Exception as e:                   # (a half-written PPM: say so, keep the sheet)
                draw.text((x + 4, y + 4), f"{p.name}: {e}", font=font, fill=(255, 90, 90))
            draw.text((x, y + 240 + 2), p.stem, font=font, fill=(163, 155, 143))
        y += cell_h
    out = out or Path("screen-sheet.png")
    out.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(out)
    print(f"ui_sheet: {sum(len(f) for _, f in folders)} screens in {len(folders)} folder(s) -> {out} "
          f"({sheet.width} x {sheet.height})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
