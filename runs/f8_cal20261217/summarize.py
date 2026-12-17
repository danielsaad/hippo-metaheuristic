#!/usr/bin/env python3
"""Summarize the 2026-12-17 Michalewicz island experiments (standard library only)."""
import csv, statistics, math
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent
NAMES = {"1": "HO", "2": "WOA", "3": "GWO", "4": "SHADE"}
OPT = -9.6601  # within 1e-4 of the 10-D optimum (-9.66015)

def load(path):
    rows = list(csv.reader(open(path)))
    d = rows[1:]; n = (len(rows[0]) - 1) // 2
    best = [min(float(r[2 + 2 * i]) for i in range(n)) for r in d]
    types = [[NAMES[r[1 + 2 * i]] for i in range(n)] for r in d]
    hit = next((g for g, b in enumerate(best) if b <= OPT), None)
    first = None
    if hit is not None:
        r = d[hit]; i = min(range(n), key=lambda i: float(r[2 + 2 * i])); first = NAMES[r[1 + 2 * i]]
    final = Counter(types[-1])
    changes = sum(1 for g in range(1, len(d)) for i in range(n) if types[g][i] != types[g - 1][i])
    return dict(final_best=best[-1], hit=hit, first=first, final=final, changes=changes,
                single=len(final) == 1, best10=best[10], best50=best[50])

def ranksum_p(a, b):
    """Two-sided Mann-Whitney U test, normal approximation with tie correction."""
    allv = sorted((v, k) for k, xs in enumerate((a, b)) for v in xs)
    ranks = [0.0] * len(allv); i = 0; ties = 0.0
    while i < len(allv):
        j = i
        while j + 1 < len(allv) and allv[j + 1][0] == allv[i][0]: j += 1
        r = (i + j) / 2 + 1
        for k in range(i, j + 1): ranks[k] = r
        t = j - i + 1; ties += t ** 3 - t; i = j + 1
    n1, n2 = len(a), len(b); N = n1 + n2
    r1 = sum(r for r, (v, k) in zip(ranks, allv) if k == 0)
    u = r1 - n1 * (n1 + 1) / 2; mu = n1 * n2 / 2
    var = n1 * n2 / 12 * ((N + 1) - ties / (N * (N - 1)))
    if var == 0: return 1.0
    z = (abs(u - mu) - 0.5) / math.sqrt(var)
    return math.erfc(max(z, 0) / math.sqrt(2))

res = {}
for design in ("3opt", "4opt"):
    for topo in ("graph", "tree"):
        for ch in ("best", "worst", "diversity", "random"):
            res[(design, topo, ch)] = [load(ROOT / design / f"{topo}_{ch}_r{r}" / "results.csv") for r in range(1, 31)]

for design in ("3opt", "4opt"):
    print(f"\n=== {design}: final best over 30 runs ===")
    print(f"{'topology':6s} {'choice':9s} {'median':>8s} {'mean':>8s} {'worst':>8s} {'hit':>5s} "
          f"{'hit gen med':>11s} {'first hit by':>18s} {'1 opt at end':>12s} {'chg med':>7s}  final optimizer (runs)")
    for topo in ("graph", "tree"):
        for ch in ("best", "worst", "diversity", "random"):
            rs = res[(design, topo, ch)]; f = [r["final_best"] for r in rs]
            hits = [r["hit"] for r in rs if r["hit"] is not None]
            firsts = Counter(r["first"] for r in rs if r["first"])
            fin = Counter("+".join(sorted(r["final"])) if not r["single"] else next(iter(r["final"])) for r in rs)
            print(f"{topo:6s} {ch:9s} {statistics.median(f):8.4f} {statistics.mean(f):8.4f} {max(f):8.4f} "
                  f"{len(hits):2d}/30 {statistics.median(hits) if hits else float('nan'):11.1f} "
                  f"{', '.join(f'{k} {v}' for k, v in firsts.most_common()):>18s} "
                  f"{sum(r['single'] for r in rs):9d}/30 {statistics.median(r['changes'] for r in rs):7.1f}  "
                  f"{', '.join(f'{k} {v}' for k, v in fin.most_common())}")
    print("graph vs tree, rank-sum p-value per choice:",
          {ch: round(ranksum_p([r['final_best'] for r in res[(design, 'graph', ch)]],
                                [r['final_best'] for r in res[(design, 'tree', ch)]]), 4)
           for ch in ("best", "worst", "diversity", "random")})

print("\n=== 3opt vs 4opt (all topologies and choices pooled) ===")
for design in ("3opt", "4opt"):
    f = [r["final_best"] for k, rs in res.items() if k[0] == design for r in rs]
    print(design, "median", round(statistics.median(f), 4), "hit", sum(v <= OPT for v in f), "/", len(f))
