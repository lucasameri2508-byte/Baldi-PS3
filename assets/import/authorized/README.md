# Authorized art goes here

Put only artwork that you created yourself or that you have explicit permission to use and redistribute in the PS3 game package.

The import workflow reads PNG, WebP, BMP and TGA files from this folder only. It does not process the sibling `assets/import/` folder, where reference files may be kept for private inspection.

Suggested layout:
- `characters/baldi.png`
- `items/notebook.png`
- `environment/wall.png`
- `ui/title.png`

For transparent sprite sheets, the importer automatically separates disconnected visible regions. For tightly packed sheets with no transparent gaps, run locally with `--mode grid --grid COLSxROWS`. Never overwrite your original source sheets.
