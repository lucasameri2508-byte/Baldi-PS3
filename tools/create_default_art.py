#!/usr/bin/env python3
"""Generate original fallback art for Baldi-PS3.

The assets are drawn from scratch with Pillow. Existing imported authorised
assets are never overwritten.
"""
from __future__ import annotations

import argparse
from pathlib import Path
from PIL import Image, ImageDraw


def draw_teacher_frame(frame: int) -> Image.Image:
    im = Image.new("RGBA", (96, 144), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)

    # Feet and legs: the offset changes slightly to create a looping walk cycle.
    leg_a = [(-3, 4), (1, 0), (3, -2), (0, -4)][frame % 4]
    leg_b = [(-3, -2), (0, -4), (3, 2), (0, 4)][frame % 4]
    d.rectangle((34 + leg_a[0], 96, 45 + leg_a[0], 126 + leg_a[1]), fill="#233344", outline="#101b28")
    d.rectangle((52 + leg_b[0], 96, 63 + leg_b[0], 126 + leg_b[1]), fill="#233344", outline="#101b28")
    d.rectangle((29 + leg_a[0], 124 + leg_a[1], 46 + leg_a[0], 133 + leg_a[1]), fill="#342d32", outline="#101018")
    d.rectangle((51 + leg_b[0], 124 + leg_b[1], 69 + leg_b[0], 133 + leg_b[1]), fill="#342d32", outline="#101018")

    # Arms swing in opposite directions.
    swing = [-5, -2, 5, 2][frame % 4]
    d.rectangle((20, 58 + swing, 31, 91 + swing), fill="#d59a71", outline="#432e2b")
    d.rectangle((66, 58 - swing, 77, 91 - swing), fill="#d59a71", outline="#432e2b")
    d.rectangle((19, 84 + swing, 31, 96 + swing), fill="#d59a71", outline="#432e2b")
    d.rectangle((66, 84 - swing, 78, 96 - swing), fill="#d59a71", outline="#432e2b")

    # Teal cardigan and warm shirt: a distinct original school staff character.
    d.rectangle((29, 48, 67, 103), fill="#286a70", outline="#142e3b", width=3)
    d.rectangle((43, 49, 55, 101), fill="#e7c56f", outline="#6e5633")
    d.rectangle((47, 57, 51, 82), fill="#29465a")
    d.rectangle((32, 91, 64, 98), fill="#1d535b")
    d.rectangle((55, 58, 60, 66), fill="#e6dcb5")

    # Head, hair, ears and face.
    d.rectangle((34, 13, 62, 45), fill="#e1ad83", outline="#4b3029", width=2)
    d.rectangle((29, 12, 39, 27), fill="#34303c")
    d.rectangle((37, 7, 61, 18), fill="#34303c")
    d.rectangle((58, 15, 66, 29), fill="#34303c")
    d.rectangle((30, 20, 34, 29), fill="#e1ad83")
    d.rectangle((62, 20, 66, 29), fill="#e1ad83")
    d.rectangle((40, 27, 44, 31), fill="#20242b")
    d.rectangle((53, 27, 57, 31), fill="#20242b")
    d.rectangle((43, 36, 54, 38), fill="#8e4f4c")
    # Round glasses, drawn as pixel outlines.
    d.rectangle((37, 24, 47, 33), outline="#344c5b", width=2)
    d.rectangle((50, 24, 60, 33), outline="#344c5b", width=2)
    d.line((47, 28, 50, 28), fill="#344c5b", width=2)

    # Collar, name badge and small book carried in the left hand.
    d.polygon([(39, 48), (48, 55), (43, 62)], fill="#f2e8d1")
    d.polygon([(57, 48), (48, 55), (54, 62)], fill="#f2e8d1")
    d.rectangle((56, 72, 64, 83), fill="#e8d8a1", outline="#31404a")
    d.rectangle((8, 77 + swing, 20, 94 + swing), fill="#a34f55", outline="#452d3b")
    d.rectangle((11, 79 + swing, 17, 91 + swing), fill="#f3e7c9")
    return im


def draw_monitor_frame(frame: int) -> Image.Image:
    """Draw an original school night-watch character with a four-frame walk cycle."""
    im = Image.new("RGBA", (96, 144), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)

    leg_a = [(-3, 3), (1, -2), (3, 2), (0, -3)][frame % 4]
    leg_b = [(-2, -2), (0, 3), (3, -1), (0, 3)][frame % 4]
    d.rectangle((34 + leg_a[0], 96, 44 + leg_a[0], 126 + leg_a[1]), fill="#1d2b3b", outline="#101820")
    d.rectangle((52 + leg_b[0], 96, 62 + leg_b[0], 126 + leg_b[1]), fill="#1d2b3b", outline="#101820")
    d.rectangle((27 + leg_a[0], 124 + leg_a[1], 46 + leg_a[0], 134 + leg_a[1]), fill="#342d32", outline="#101018")
    d.rectangle((50 + leg_b[0], 124 + leg_b[1], 70 + leg_b[0], 134 + leg_b[1]), fill="#342d32", outline="#101018")

    swing = [-4, -1, 4, 1][frame % 4]
    d.rectangle((19, 60 + swing, 30, 94 + swing), fill="#d1a17d", outline="#3c2b2a")
    d.rectangle((66, 60 - swing, 77, 94 - swing), fill="#d1a17d", outline="#3c2b2a")
    d.rectangle((29, 49, 67, 103), fill="#294765", outline="#15283c", width=3)
    d.rectangle((36, 54, 60, 95), fill="#d1a34f", outline="#6c512a", width=2)
    d.rectangle((43, 61, 53, 89), fill="#f0d49a")
    d.rectangle((55, 71, 63, 83), fill="#26384c")

    # Face, short hair and a distinctive watchman's cap.
    d.rectangle((34, 14, 62, 46), fill="#d9ad88", outline="#4b3029", width=2)
    d.rectangle((31, 10, 38, 28), fill="#33303a")
    d.rectangle((39, 7, 60, 17), fill="#33303a")
    d.rectangle((59, 16, 65, 29), fill="#33303a")
    d.rectangle((40, 27, 44, 31), fill="#20242b")
    d.rectangle((53, 27, 57, 31), fill="#20242b")
    d.rectangle((43, 37, 55, 39), fill="#82504a")
    d.rectangle((29, 11, 67, 19), fill="#25364d", outline="#101820", width=2)
    d.rectangle((24, 17, 72, 21), fill="#344d6a", outline="#101820")
    d.rectangle((45, 12, 53, 16), fill="#d1a34f")
    d.rectangle((56, 58, 63, 72), fill="#ece0c0", outline="#344454")
    return im


def draw_keeper_frame(frame: int) -> Image.Image:
    """Original floating paper creature attracted to sprinting players."""
    im = Image.new("RGBA", (96, 144), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    bob = [0, -2, 0, 2][frame % 4]
    flap = [-3, 0, 3, 0][frame % 4]
    d.polygon([(29, 39 + bob), (64, 35 + bob), (75, 91 + bob),
               (63, 116 + bob), (49, 108 + bob), (34, 119 + bob),
               (20, 96 + bob)], fill="#dfe6dc", outline="#4b6267")
    d.rectangle((30, 48 + bob, 64, 89 + bob), fill="#b8ccd6", outline="#526d79", width=2)
    d.polygon([(28, 86 + bob), (42, 94 + bob), (34, 111 + bob),
               (22, 101 + bob)], fill="#e9eee2", outline="#687c7b")
    d.polygon([(62, 86 + bob), (75, 97 + bob), (65, 112 + bob),
               (55, 98 + bob)], fill="#e9eee2", outline="#687c7b")
    d.polygon([(30, 58 + bob), (17, 67 + flap), (8, 85 + flap),
               (18, 91 + flap), (37, 75 + bob)], fill="#e6eadf", outline="#526d79")
    d.polygon([(64, 57 + bob), (78, 66 - flap), (88, 83 - flap),
               (78, 92 - flap), (58, 75 + bob)], fill="#e6eadf", outline="#526d79")
    d.polygon([(31, 37 + bob), (42, 17 + bob), (55, 34 + bob),
               (66, 14 + bob), (69, 47 + bob)], fill="#a9c2cf", outline="#526d79", width=2)
    d.rectangle((39, 55 + bob, 45, 63 + bob), fill="#17232a")
    d.rectangle((54, 55 + bob, 60, 63 + bob), fill="#17232a")
    d.line((44, 76 + bob, 55, 76 + bob), fill="#8a5963", width=3)
    d.line((38, 47 + bob, 60, 47 + bob), fill="#8aa2a8", width=2)
    d.rectangle((41, 89 + bob, 56, 102 + bob), fill="#d6cda9", outline="#607477")
    d.rectangle((46, 92 + bob, 51, 98 + bob), fill="#657d81")
    return im


def draw_notebook() -> Image.Image:
    im = Image.new("RGBA", (64, 72), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rectangle((8, 5, 56, 66), fill="#244f86", outline="#172d4d", width=3)
    d.rectangle((13, 9, 52, 62), fill="#f1e6c7", outline="#b5a982", width=2)
    d.rectangle((16, 9, 21, 62), fill="#d3b35f")
    for y in (23, 31, 39, 47, 55):
        d.line((25, y, 48, y), fill="#8098a7", width=2)
    d.rectangle((25, 13, 45, 18), fill="#d7c58c")
    d.rectangle((8, 5, 56, 10), fill="#3b76b4")
    return im


def draw_title() -> Image.Image:
    im = Image.new("RGBA", (848, 512), "#273b43")
    d = ImageDraw.Draw(im)
    # A stylised original school corridor converging towards the centre.
    d.rectangle((0, 0, 847, 511), fill="#263941")
    d.polygon([(0, 0), (848, 0), (565, 190), (283, 190)], fill="#d8d0b9")
    d.polygon([(0, 0), (283, 190), (283, 512), (0, 512)], fill="#b9b29f")
    d.polygon([(848, 0), (565, 190), (565, 512), (848, 512)], fill="#a9a18f")
    d.polygon([(283, 190), (565, 190), (848, 512), (0, 512)], fill="#6e7274")
    d.polygon([(283, 190), (565, 190), (650, 512), (198, 512)], fill="#b6ad98")
    # Floor checker tiles.
    for row in range(7):
        y = 218 + row * 42
        span = 28 + row * 25
        center = 424
        for col in range(-4, 5):
            x = center + col * span
            color = "#99958a" if (row + col) % 2 else "#d3cbb7"
            d.polygon([(x, y), (x + span // 2, y - 12), (x + span, y), (x + span // 2, y + 14)],
                      fill=color, outline="#696b6a")
    # Classroom doors and wall notices.
    for x, y, side in ((90, 105, 1), (660, 112, -1), (35, 270, 1), (760, 275, -1)):
        d.rectangle((x, y, x + 72, y + 170), fill="#694c3d", outline="#392f31", width=5)
        d.rectangle((x + 10, y + 20, x + 62, y + 115), fill="#9a7456", outline="#3e3632", width=3)
        d.rectangle((x + 51, y + 132, x + 58, y + 142), fill="#e6c36e")
        if side > 0:
            d.rectangle((x + 83, y + 20, x + 130, y + 82), fill="#ece1c5", outline="#72766e", width=3)
    # Ceiling lights and chalkboard-like title panel.
    d.rectangle((318, 43, 530, 60), fill="#fff1c9", outline="#8d887b", width=3)
    d.rectangle((298, 70, 550, 82), fill="#f7e8bc")
    d.rectangle((241, 278, 607, 397), fill="#263b3a", outline="#d7cba9", width=8)
    d.rectangle((258, 295, 590, 380), outline="#78918a", width=3)
    d.line((275, 329, 568, 329), fill="#c5d0b5", width=3)
    d.line((300, 350, 540, 350), fill="#c5d0b5", width=3)
    # Subtle border.
    d.rectangle((8, 8, 839, 503), outline="#e6d9b8", width=7)
    return im


def draw_floor() -> Image.Image:
    im = Image.new("RGBA", (128, 128), "#aaa697")
    d = ImageDraw.Draw(im)
    for row in range(4):
        for col in range(4):
            x, y = col * 32, row * 32
            color = "#aaa79b" if (row + col) % 2 else "#d0cabb"
            d.rectangle((x, y, x + 31, y + 31), fill=color, outline="#76766f", width=2)
            d.line((x + 4, y + 26, x + 26, y + 26), fill="#c4beaf", width=1)
    return im


def draw_wall() -> Image.Image:
    im = Image.new("RGBA", (128, 128), "#d7d0bd")
    d = ImageDraw.Draw(im)
    for y in range(0, 128, 32):
        d.line((0, y, 128, y), fill="#c1b9a7", width=2)
    for x in range(0, 128, 32):
        d.line((x, 0, x, 128), fill="#e6dfce", width=1)
    d.rectangle((0, 96, 127, 127), fill="#9a8b75")
    d.line((0, 96, 127, 96), fill="#eee3cc", width=3)
    d.rectangle((6, 7, 11, 12), fill="#c5bdab")
    d.rectangle((81, 48, 85, 52), fill="#c5bdab")
    d.rectangle((42, 72, 47, 76), fill="#c5bdab")
    return im


def save_if_missing(path: Path, image: Image.Image, force: bool) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists() and not force:
        print(f"KEEP {path}")
        return
    image.save(path, format="PNG", optimize=True)
    print(f"MADE {path}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate original fallback game art.")
    parser.add_argument("--output", type=Path, default=Path("files/USRDIR/assets/generated"))
    parser.add_argument("--force", action="store_true", help="Replace existing files (not recommended)")
    args = parser.parse_args()
    root = args.output

    teacher_dir = root / "characters" / "teacher"
    teacher_first = teacher_dir / "teacher_000.png"
    if not teacher_first.exists() or args.force:
        for frame in range(4):
            save_if_missing(teacher_dir / f"teacher_{frame:03d}.png", draw_teacher_frame(frame), args.force)

    monitor_dir = root / "characters" / "monitor"
    monitor_first = monitor_dir / "monitor_000.png"
    if not monitor_first.exists() or args.force:
        for frame in range(4):
            save_if_missing(monitor_dir / f"monitor_{frame:03d}.png", draw_monitor_frame(frame), args.force)

    keeper_dir = root / "characters" / "keeper"
    keeper_first = keeper_dir / "keeper_000.png"
    if not keeper_first.exists() or args.force:
        for frame in range(4):
            save_if_missing(keeper_dir / f"keeper_{frame:03d}.png", draw_keeper_frame(frame), args.force)

    save_if_missing(root / "items" / "notebook" / "notebook_000.png", draw_notebook(), args.force)
    save_if_missing(root / "ui" / "title" / "title_000.png", draw_title(), args.force)
    save_if_missing(root / "environment" / "floor" / "floor_000.png", draw_floor(), args.force)
    save_if_missing(root / "environment" / "wall" / "wall_000.png", draw_wall(), args.force)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
