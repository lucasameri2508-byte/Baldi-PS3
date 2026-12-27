# Sprite import configuration

This file tells the importer how to crop specific authorised files. Paths are relative to `assets/import/authorized/`.

| Input file | Crop | Output used by game |
|---|---|---|
| `characters/teacher.png` | 4 frames in a horizontal row | Animated teacher |
| `items/notebook.png` | One image | Notebook |
| `ui/title.png` | One image | Title-screen background |
| `environment/floor.png` | One image | Repeating floor texture |
| `environment/wall.png` | One image | Repeating wall texture |

A sprite sheet with another layout can be changed by editing `grid`, for example `4x2` or `3x4`. Use `auto` when each sprite is separated by transparent pixels.
