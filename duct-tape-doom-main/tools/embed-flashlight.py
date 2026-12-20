"""Embed the original QuakeVR flashlight data; see assets/flashlight/README.md."""
from pathlib import Path

root = Path(__file__).resolve().parents[1] / "assets" / "flashlight"
lines = ["// QuakeVR flashlight assets, Vittorio Romeo; see README.md and QUAKEVR-GPL-2.0.txt.", "#pragma once"]
for name, filename in (("handheld_mdl", "vrflashlight.mdl"), ("handheld_png", "vrflashlight.png")):
    data = (root / filename).read_bytes()
    lines.append(f"static const unsigned char {name}[]={{")
    lines.extend(",".join(str(b) for b in data[i:i+32]) + "," for i in range(0, len(data), 32))
    lines.append("};")
(root / "embedded.h").write_text("\n".join(lines) + "\n", encoding="ascii")
