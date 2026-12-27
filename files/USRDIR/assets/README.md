# Packaged assets

This folder is copied into the PS3 PKG at `/USRDIR/assets`.

The build workflow generates original fallback PNGs in `generated/` before packaging. The game loads these exact optional paths:

- `generated/characters/teacher/teacher_000.png` through `teacher_007.png` (up to 8 frames).
- `generated/characters/monitor/monitor_000.png` through `monitor_003.png` (patrol animation).
- `generated/characters/keeper/keeper_000.png` through `keeper_003.png` (floating-page animation).
- `generated/items/notebook/notebook_000.png` (notebook sprite).
- `generated/ui/title/title_000.png` (title background).
- `generated/environment/floor/floor_000.png` (repeating floor texture).
- `generated/environment/wall/wall_000.png` (repeating wall texture).

Only images placed in `assets/import/authorized/` are processed for the PKG. Files kept in `assets/import/` are an inspection/reference archive and are not automatically included or redistributed.

The game also synthesizes original background music and sound effects at runtime. Save data is written to local console storage under the BALDI0001 save filename.

If an authorised texture is missing, the build creates original fallback art, so the game remains playable without external image files.
