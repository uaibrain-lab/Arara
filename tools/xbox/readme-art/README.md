# README art

The pictures in `docs/assets/readme` are drawn by these scripts from the app's own logo
(`dist/uwp/Assets/AraraLockup.svg`), fonts (Inter) and palette (`src/jadyx/ui/ui_painter.h`), and the
settings screens follow `DrawSettings`/`DrawSettingsRow` in `src/jadyx/library/uwp_library_canvas.cpp`.
They are illustrations, not screenshots. Each takes the repository root and an output path or folder:

    python3 -I card.py . docs/assets/readme/arara-card.png
    python3 -I platforms.py . docs/assets/readme/platforms.png
    python3 -I settings-screens.py . docs/assets/readme

They need Pillow.
