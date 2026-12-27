#!/usr/bin/env python3
"""Fail the CI build if runtime textures or the PS3 PKG are missing/broken."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

from PIL import Image

REQUIRED_PNGS = (
    "characters/teacher/teacher_000.png",
    "characters/teacher/teacher_001.png",
    "characters/teacher/teacher_002.png",
    "characters/teacher/teacher_003.png",
    "characters/monitor/monitor_000.png",
    "characters/monitor/monitor_001.png",
    "characters/monitor/monitor_002.png",
    "characters/monitor/monitor_003.png",
    "characters/keeper/keeper_000.png",
    "characters/keeper/keeper_001.png",
    "characters/keeper/keeper_002.png",
    "characters/keeper/keeper_003.png",
    "items/notebook/notebook_000.png",
    "ui/title/title_000.png",
    "environment/floor/floor_000.png",
    "environment/wall/wall_000.png",
)


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate generated game assets and the PS3 package.")
    parser.add_argument("--asset-root", type=Path, default=Path("files/USRDIR/assets/generated"))
    parser.add_argument("--pkg", type=Path, default=Path("BaldisBasicsPS3.pkg"))
    parser.add_argument("--minimum-pkg-bytes", type=int, default=16384)
    args = parser.parse_args()

    errors: list[str] = []
    root = args.asset_root

    manifest_path = root / "manifest.json"
    if not manifest_path.is_file():
        errors.append(f"Missing sprite manifest: {manifest_path}")
    else:
        try:
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            if not isinstance(manifest, dict) or not isinstance(manifest.get("assets"), list):
                errors.append("Sprite manifest must be a JSON object with an 'assets' array.")
        except (OSError, json.JSONDecodeError) as exc:
            errors.append(f"Invalid sprite manifest: {exc}")

    checked = 0
    for relative in REQUIRED_PNGS:
        path = root / relative
        if not path.is_file():
            errors.append(f"Missing required runtime texture: {path}")
            continue
        try:
            with Image.open(path) as image:
                if image.format != "PNG":
                    errors.append(f"Not a PNG file: {path}")
                    continue
                image.verify()
            with Image.open(path) as image:
                width, height = image.size
                if width < 1 or height < 1 or width > 4096 or height > 4096:
                    errors.append(f"Unsafe image dimensions {width}x{height}: {path}")
                    continue
                if image.getbbox() is None:
                    errors.append(f"Image is completely empty: {path}")
                    continue
            checked += 1
        except Exception as exc:  # Pillow raises several format-specific exceptions.
            errors.append(f"Cannot read {path}: {exc}")

    pkg = args.pkg
    if not pkg.is_file():
        errors.append(f"Missing PS3 PKG: {pkg}")
    elif pkg.stat().st_size < args.minimum_pkg_bytes:
        errors.append(
            f"PKG looks incomplete: {pkg.stat().st_size} bytes "
            f"(minimum {args.minimum_pkg_bytes})."
        )

    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    print(f"Validated {checked} runtime PNG textures.")
    print(f"Validated sprite manifest: {manifest_path}")
    print(f"Validated PS3 PKG: {pkg} ({pkg.stat().st_size:,} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
