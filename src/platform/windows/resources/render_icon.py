"""Rebuild the embedded Windows icon from its two SVG masters."""
from pathlib import Path
from struct import pack

import resvg_py

here = Path(__file__).parent
sizes = (16, 20, 24, 32, 40, 48, 64, 96, 128, 256)
directory = bytearray(pack("<HHH", 0, 1, len(sizes)))
images = bytearray()
for size in sizes:
    source = here / ("klondike-small.svg" if size <= 32 else "klondike.svg")
    png = resvg_py.svg_to_bytes(svg_path=str(source), width=size, height=size)
    offset = 6 + 16 * len(sizes) + len(images)
    directory.extend(pack("<BBBBHHII", size % 256, size % 256, 0, 0, 1, 32, len(png), offset))
    images.extend(png)
(here / "klondike.ico").write_bytes(directory + images)
