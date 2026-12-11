#!/usr/bin/env python3
"""Embed lookup data in ZX; keep the original public-domain tables alongside."""

import json
from pathlib import Path

root = Path(__file__).parent
lines = ["/* Generated from the adjacent public-domain IANA tables by generate.py. */"]
for name, source in [
    ("zone1970_table", "zone1970.tab"),
    ("zone_table", "zone.tab"),
    ("zone_links", "backward"),
]:
    lines.append("static const char " + name + "[] =")
    for line in (root / source).read_text().splitlines():
        if source == "backward":
            if not line.startswith("Link"):
                continue
            line = " ".join(line.split()[:3])
        else:
            if not line or line.startswith("#"):
                continue
            line = "\t".join(line.split("\t")[:3])
        lines.append("    " + json.dumps(line + "\n"))
    lines[-1] += ";"
(root / "tables.h").write_text("\n".join(lines) + "\n")
