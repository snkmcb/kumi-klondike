"""Render the repository card from the current gameplay capture and Windows icon."""
from pathlib import Path

import resvg_py

here = Path(__file__).resolve().parent
for asset in ("../screenshots/gameplay.png", "../../src/platform/windows/resources/klondike.svg"):
    if not (here / asset).is_file():
        raise FileNotFoundError(asset)

png = resvg_py.svg_to_bytes(
    svg_path=str(here / "social-preview.svg"),
    resources_dir=str(here),
)
(here / "social-preview.png").write_bytes(png)
