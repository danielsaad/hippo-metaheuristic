#!/usr/bin/env python3
"""Per-optimizer island run time under the full 24-island parallel load."""
import re, statistics
from collections import defaultdict
from pathlib import Path

import sys
ROOT = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path(__file__).resolve().parent
NAMES = {1: "HO", 2: "WOA", 3: "GWO", 4: "SHADE"}
PAT = re.compile(r"Island (\d+) generation (\d+) optimizer (\d+) run time ([\d.]+) ms")
print(f"{'f':>4} | median ms per island-generation: HO WOA GWO SHADE | ratio to HO | gen makespan med | wall s")
for f in (15, 16, 18, 19, 23, 24):
    t = defaultdict(list); gen_max = defaultdict(float); walls = []
    for rep in (1, 2, 3):
        d = ROOT / f"f{f}_r{rep}"
        walls.append(float((d / "wall.txt").read_text()))
        for line in (d / "timing.log").read_text().splitlines():
            m = PAT.search(line)
            if not m or int(m.group(2)) == 0:
                continue
            t[NAMES[int(m.group(3))]].append(float(m.group(4)))
            key = (rep, int(m.group(2)))
            gen_max[key] = max(gen_max[key], float(m.group(4)))
    med = {o: statistics.median(t[o]) for o in NAMES.values()}
    print(f"f{f:<3} | " + " ".join(f"{med[o]:6.2f}" for o in NAMES.values()) + " | " +
          " ".join(f"{med[o] / med['HO']:4.2f}" for o in NAMES.values()) +
          f" | {statistics.median(gen_max.values()):6.2f} | {statistics.median(walls):5.2f}")
