#!/usr/bin/env python3
"""Compare probabilistic migration (this folder) with the baseline runs in ../f8_cal20261217."""
import statistics
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BASE = ROOT.parent / "f8_cal20261217"
# Reuse load() and ranksum_p() without executing the baseline report.
src = (BASE / "summarize.py").read_text().split("res = {}")[0]
ns = {"__file__": str(BASE / "summarize.py")}; exec(compile(src, "base_summarize", "exec"), ns)
load, ranksum_p, OPT = ns["load"], ns["ranksum_p"], ns["OPT"]

def runs(folder):
    return [load(folder.parent / f"{folder.name}_r{r}" / "results.csv") for r in range(1, 31)]

print(f"{'design':6s} {'topo':5s} {'choice':6s} {'variant':8s} {'median':>8s} {'mean':>8s} {'worst':>8s} "
      f"{'hit':>5s} {'hit gen':>7s} {'1 opt':>6s} {'p vs base':>9s}  final optimizers")
for design in ("3opt", "4opt"):
    for topo in ("graph", "tree"):
        for choice in ("best", "random"):
            base = runs(BASE / design / f"{topo}_{choice}")
            fb = [r["final_best"] for r in base]
            for name, rs in (("baseline", base),
                             ("pbwr", runs(ROOT / design / f"pbwr_{topo}_{choice}")),
                             ("pbest", runs(ROOT / design / f"pbest_{topo}_{choice}"))):
                f = [r["final_best"] for r in rs]
                hits = [r["hit"] for r in rs if r["hit"] is not None]
                fin = Counter("+".join(sorted(r["final"])) for r in rs)
                p = "" if name == "baseline" else f"{ranksum_p(f, fb):.3f}"
                print(f"{design:6s} {topo:5s} {choice:6s} {name:8s} {statistics.median(f):8.4f} "
                      f"{statistics.mean(f):8.4f} {max(f):8.4f} {len(hits):2d}/30 "
                      f"{statistics.median(hits) if hits else float('nan'):7.1f} "
                      f"{sum(r['single'] for r in rs):3d}/30 {p:>9s}  "
                      f"{', '.join(f'{k} {v}' for k, v in fin.most_common(3))}")
        print()
