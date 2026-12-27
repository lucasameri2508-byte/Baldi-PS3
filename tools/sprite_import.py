#!/usr/bin/env python3
"""Prepare authorised PNG sprite sheets for the Baldi-PS3 asset pipeline.

Only files inside the explicitly selected input folder are processed. The CI
workflow points this tool at assets/import/authorized, never assets/import.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import sys
from pathlib import Path
from typing import Iterable

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage


SUPPORTED = {".png", ".webp", ".bmp", ".tga"}


def safe_name(value: str) -> str:
    value = value.lower().strip()
    value = re.sub(r"[^a-z0-9_-]+", "_", value)
    return value.strip("_") or "sprite"


def parse_grid(value: str) -> tuple[int, int]:
    match = re.fullmatch(r"\s*(\d+)\s*[xX]\s*(\d+)\s*", value)
    if not match:
        raise argparse.ArgumentTypeError("Grid must look like 4x2")
    cols, rows = map(int, match.groups())
    if cols < 1 or rows < 1 or cols > 64 or rows > 64:
        raise argparse.ArgumentTypeError("Grid values must be from 1 to 64")
    return cols, rows


def alpha_boxes(image: Image.Image, threshold: int, min_area: int) -> list[tuple[int, int, int, int]]:
    alpha = np.asarray(image.getchannel("A"), dtype=np.uint8)
    mask = alpha >= threshold
    if not mask.any():
        return []

    labels, count = ndimage.label(mask, structure=np.ones((3, 3), dtype=np.uint8))
    if count == 0:
        return []

    counts = np.bincount(labels.ravel(), minlength=count + 1)
    slices = ndimage.find_objects(labels)
    boxes: list[tuple[int, int, int, int]] = []
    for label_id, region in enumerate(slices, start=1):
        if region is None or counts[label_id] < min_area:
            continue
        y_slice, x_slice = region
        boxes.append((x_slice.start, y_slice.start, x_slice.stop, y_slice.stop))

    boxes.sort(key=lambda b: (b[1], b[0], b[3], b[2]))
    return boxes


def grid_boxes(width: int, height: int, cols: int, rows: int) -> list[tuple[int, int, int, int]]:
    boxes = []
    for row in range(rows):
        y1 = round(row * height / rows)
        y2 = round((row + 1) * height / rows)
        for col in range(cols):
            x1 = round(col * width / cols)
            x2 = round((col + 1) * width / cols)
            boxes.append((x1, y1, x2, y2))
    return boxes


def crop_sprite(
    image: Image.Image,
    box: tuple[int, int, int, int],
    padding: int,
    max_size: int,
) -> Image.Image | None:
    x1, y1, x2, y2 = box
    x1 = max(0, x1 - padding)
    y1 = max(0, y1 - padding)
    x2 = min(image.width, x2 + padding)
    y2 = min(image.height, y2 + padding)
    crop = image.crop((x1, y1, x2, y2)).convert("RGBA")

    alpha_bounds = crop.getchannel("A").getbbox()
    if alpha_bounds is None:
        return None
    crop = crop.crop(alpha_bounds)
    if crop.width < 1 or crop.height < 1:
        return None

    longest = max(crop.width, crop.height)
    if max_size > 0 and longest > max_size:
        ratio = max_size / float(longest)
        new_size = (max(1, round(crop.width * ratio)), max(1, round(crop.height * ratio)))
        crop = crop.resize(new_size, Image.Resampling.LANCZOS)
    return crop


def main() -> int:
    parser = argparse.ArgumentParser(description="Crop and prepare authorised sprite sheets.")
    parser.add_argument("--input", type=Path, default=Path("assets/import/authorized"))
    parser.add_argument("--output", type=Path, default=Path("files/USRDIR/assets/generated"))
    parser.add_argument("--mode", choices=("auto", "grid", "single"), default="auto")
    parser.add_argument("--grid", type=parse_grid, default=(4, 2), help="Grid columns x rows, used with --mode grid")
    parser.add_argument("--config", type=Path, default=Path("assets/sprite-config.json"),
                        help="Optional JSON map of per-file crop modes and grid sizes")
    parser.add_argument("--alpha-threshold", type=int, default=8)
    parser.add_argument("--min-area", type=int, default=12)
    parser.add_argument("--padding", type=int, default=2)
    parser.add_argument("--max-size", type=int, default=512)
    args = parser.parse_args()

    if not 0 <= args.alpha_threshold <= 255:
        parser.error("--alpha-threshold must be between 0 and 255")
    if args.min_area < 1 or args.padding < 0 or args.max_size < 0:
        parser.error("--min-area must be positive; padding and max-size cannot be negative")

    input_root = args.input.resolve()
    output_root = args.output.resolve()
    config_path = args.config
    if not config_path.is_absolute():
        config_path = (Path.cwd() / config_path).resolve()
    try:
        config = json.loads(config_path.read_text(encoding="utf-8")) if config_path.exists() else {}
        if not isinstance(config, dict):
            raise ValueError("The config root must be a JSON object")
    except (OSError, json.JSONDecodeError, ValueError) as exc:
        parser.error(f"Cannot read sprite config {config_path}: {exc}")
    if input_root == output_root or input_root in output_root.parents:
        parser.error("Output folder cannot be inside the input folder")
    if output_root in input_root.parents:
        parser.error("Output folder cannot be an ancestor of the input folder")

    output_root.parent.mkdir(parents=True, exist_ok=True)
    if output_root.exists():
        shutil.rmtree(output_root)
    output_root.mkdir(parents=True, exist_ok=True)

    if not input_root.exists():
        print(f"No authorised import folder found: {input_root}")
        (output_root / "manifest.json").write_text(
            json.dumps({"assets": [], "note": "No authorised image files were supplied."}, indent=2),
            encoding="utf-8",
        )
        return 0

    files = sorted(
        p for p in input_root.rglob("*")
        if p.is_file() and p.suffix.lower() in SUPPORTED
    )
    manifest: list[dict] = []
    skipped: list[dict] = []
    preview_files: list[Path] = []

    for source in files:
        try:
            with Image.open(source) as opened:
                opened.load()
                image = opened.convert("RGBA")
        except Exception as exc:
            skipped.append({"source": str(source.relative_to(input_root)), "reason": str(exc)})
            print(f"SKIP {source.name}: {exc}", file=sys.stderr)
            continue

        relative_source = source.relative_to(input_root).as_posix()
        file_config = config.get(relative_source, {})
        if not isinstance(file_config, dict):
            skipped.append({"source": relative_source, "reason": "Config entry must be an object"})
            continue
        file_mode = file_config.get("mode", args.mode)
        if file_mode not in ("auto", "grid", "single"):
            skipped.append({"source": relative_source, "reason": f"Invalid crop mode: {file_mode}"})
            continue

        if file_mode == "single":
            boxes = [(0, 0, image.width, image.height)]
        elif file_mode == "grid":
            try:
                file_grid = parse_grid(str(file_config.get("grid", f"{args.grid[0]}x{args.grid[1]}")))
            except argparse.ArgumentTypeError as exc:
                skipped.append({"source": relative_source, "reason": str(exc)})
                continue
            cols, rows = file_grid
            if cols > image.width or rows > image.height:
                skipped.append({"source": relative_source, "reason": "Grid has more cells than image pixels"})
                continue
            boxes = grid_boxes(image.width, image.height, cols, rows)
        else:
            boxes = alpha_boxes(image, args.alpha_threshold, args.min_area)
            if not boxes:
                # Fully transparent or unusual files are not silently turned into frames.
                skipped.append({"source": str(source.relative_to(input_root)), "reason": "No visible alpha pixels"})
                continue
            # A single opaque object is a useful one-frame sprite; an atlas with no
            # transparency should be explicitly handled with --mode grid.
            if len(boxes) == 1 and boxes[0] == (0, 0, image.width, image.height):
                print(f"NOTE {source.name}: one connected region; use --mode grid for a packed sheet.")

        relative_parent = source.parent.relative_to(input_root)
        dest_dir = output_root / relative_parent / safe_name(source.stem)
        dest_dir.mkdir(parents=True, exist_ok=True)
        frames = []
        frame_index = 0

        for box in boxes:
            sprite = crop_sprite(image, box, args.padding, args.max_size)
            if sprite is None:
                continue
            frame_name = f"{safe_name(source.stem)}_{frame_index:03d}.png"
            destination = dest_dir / frame_name
            sprite.save(destination, format="PNG", optimize=True)
            preview_files.append(destination)
            frames.append({
                "file": destination.relative_to(output_root).as_posix(),
                "width": sprite.width,
                "height": sprite.height,
                "source_bounds": list(box),
                "has_alpha": sprite.getchannel("A").getextrema()[0] < 255,
            })
            frame_index += 1

        manifest.append({
            "source": str(source.relative_to(input_root)).replace("\\", "/"),
            "source_size": [image.width, image.height],
            "mode": file_mode,
            "frames": frames,
        })
        print(f"OK {source.name}: {len(frames)} frame(s)")

    result = {
        "format_version": 1,
        "generator": "Baldi-PS3 sprite importer",
        "source_folder": "assets/import/authorized",
        "assets": manifest,
        "skipped": skipped,
    }
    (output_root / "manifest.json").write_text(
        json.dumps(result, indent=2, ensure_ascii=False), encoding="utf-8"
    )

    # A compact visual index makes it easy to inspect frame order before shipping.
    if preview_files:
        columns, cell_w, cell_h, thumb_size = 4, 160, 164, 128
        rows = (len(preview_files) + columns - 1) // columns
        sheet = Image.new("RGB", (columns * cell_w, rows * cell_h), (34, 39, 45))
        draw = ImageDraw.Draw(sheet)
        for index, file_path in enumerate(preview_files):
            with Image.open(file_path) as frame:
                thumb = frame.convert("RGBA")
                thumb.thumbnail((thumb_size, thumb_size), Image.Resampling.LANCZOS)
            tile = Image.new("RGBA", (thumb_size, thumb_size), (74, 74, 74, 255))
            checker = ImageDraw.Draw(tile)
            for yy in range(0, thumb_size, 16):
                for xx in range(0, thumb_size, 16):
                    if ((xx // 16) + (yy // 16)) % 2:
                        checker.rectangle((xx, yy, xx + 15, yy + 15), fill=(105, 105, 105, 255))
            tile.alpha_composite(thumb, ((thumb_size - thumb.width) // 2, (thumb_size - thumb.height) // 2))
            col, row = index % columns, index // columns
            x, y = col * cell_w + 16, row * cell_h + 4
            sheet.paste(tile.convert("RGB"), (x, y))
            draw.text((x, y + thumb_size + 5), file_path.name[:22], fill=(242, 240, 230))
        sheet.save(output_root / "preview.png", format="PNG", optimize=True)

    print(f"Finished: {sum(len(x['frames']) for x in manifest)} frame(s) from {len(manifest)} image(s).")
    if skipped:
        print(f"Skipped: {len(skipped)} image(s).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
