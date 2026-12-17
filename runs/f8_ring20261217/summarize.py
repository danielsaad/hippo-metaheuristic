#!/usr/bin/env python3
"""Ring topology (this folder) vs graph and tree (../f8_cal20261217, ../f8_probmig20261217), 4 optimizers."""
import statistics
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BASE = ROOT.parent / "f8_cal20261217"
PROB = ROOT.parent / "f8_probmig20261217"
src = (BASE / "summarize.py").read_text().split("res = {}")[0]
ns = {"__file__": str(BASE / "summarize.py")}; exec(compile(src, "base_summarize", "exec"), ns)
load = ns["load"]

def runs(prefix):
    return [load(prefix.parent / f"{prefix.name}_r{r}" / "results.csv") for r in range(1, 31)]

print(f"{'topo':5s} {'variant':6s} {'choice':6s} {'hit':>5s} {'hit gen':>7s} {'1 opt':>6s} {'chg med':>7s}  final optimizers")
for variant in ("base", "pbwr", "pbest"):
    for choice in ("best", "random"):
        for topo in ("graph", "tree", "ring"):
            if topo == "ring":
                rs = runs(ROOT / f"{variant}_{choice}")
            elif variant == "base":
                rs = runs(BASE / "4opt" / f"{topo}_{choice}")
            else:
                rs = runs(PROB / "4opt" / f"{variant}_{topo}_{choice}")
            hits = [r["hit"] for r in rs if r["hit"] is not None]
            fin = Counter("+".join(sorted(r["final"])) for r in rs)
            print(f"{topo:5s} {variant:6s} {choice:6s} {len(hits):2d}/30 "
                  f"{statistics.median(hits) if hits else float('nan'):7.1f} "
                  f"{sum(r['single'] for r in rs):3d}/30 {statistics.median(r['changes'] for r in rs):7.1f}  "
                  f"{', '.join(f'{k} {v}' for k, v in fin.most_common(3))}")
        print()
