#!/usr/bin/env python3
"""Packs resources/icons/flashprint.iconset/*.png into resources/icons/flashprint.icns
(no macOS tools needed). Regenerate the PNGs with: flashprint --export-icons resources/icons"""
import struct
from pathlib import Path

ICONS = Path(__file__).resolve().parents[1] / "resources" / "icons"
# ICNS type → PNG in the iconset
TYPES = [("icp4", "icon_16x16.png"), ("icp5", "icon_32x32.png"), ("ic07", "icon_128x128.png"),
         ("ic08", "icon_256x256.png"), ("ic09", "icon_512x512.png"), ("ic10", "icon_512x512@2x.png"),
         ("ic11", "icon_16x16@2x.png"), ("ic12", "icon_32x32@2x.png"), ("ic13", "icon_128x128@2x.png"),
         ("ic14", "icon_256x256@2x.png")]

chunks = b""
for kind, name in TYPES:
    data = (ICONS / "flashprint.iconset" / name).read_bytes()
    chunks += kind.encode() + struct.pack(">I", len(data) + 8) + data
(ICONS / "flashprint.icns").write_bytes(b"icns" + struct.pack(">I", len(chunks) + 8) + chunks)
print("wrote", ICONS / "flashprint.icns")
