# Packaged assets

This folder is copied into the PS3 PKG at `/USRDIR/assets`.

The build workflow generates original fallback PNGs in `generated/` before packaging. The game loads these exact optional paths:

- `generated/characters/teacher/teacher_000.png` through `teacher_007.png` (up to 8 walk frames).
- `generated/items/notebook/notebook_000.png` (notebook sprite).
- `generated/ui/title/title_000.png` (title background).
- `generated/environment/floor/floor_000.png` (repeating floor texture).
- `generated/environment/wall/wall_000.png` (repeating wall texture).

Only images placed in `assets/import/authorized/` are processed for the PKG. Files kept in `assets/import/` are an inspection/reference archive and are not automatically included or redistributed.

If an authorised texture is missing, the build creates original fallback art, so the game remains playable without external image files.
