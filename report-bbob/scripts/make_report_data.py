#!/usr/bin/env python3
"""Generate the tables, TikZ figures and statistics of the BBOB island report.

Reads runs/bbob_islands20261217/f<N>/<topology>_<migration>_r<rep>/results.csv and
runs/bbob_screen20261217/, and writes report-bbob/tables/*.tex, report-bbob/figures/*.tex and
report-bbob/data/summary.txt. Standard library only.
"""
import csv
import re
import statistics
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import stats  # noqa: E402

REPO = Path(__file__).resolve().parents[2]
RUNS = REPO / "runs" / "bbob_islands20261217"
SCREEN = REPO / "runs" / "bbob_screen20261217"
OUT = REPO / "report-bbob"
TAB, FIG, DATA = OUT / "tables", OUT / "figures", OUT / "data"
for d in (TAB, FIG, DATA):
    d.mkdir(parents=True, exist_ok=True)

FUNCS = [int(x) for x in __import__("os").environ.get("FUNCS", "15 16 18 19 23 24").split()]
FNAME = {15: "Rastrigin (rotated)", 16: "Weierstrass", 17: "Schaffer F7", 18: "Schaffer F7, ill-cond.",
         19: "Griewank--Rosenbrock", 20: "Schwefel $x\\sin x$", 21: "Gallagher, 101 peaks",
         22: "Gallagher, 21 peaks", 23: "Katsuura", 24: "Lunacek bi-Rastrigin"}
FOPT = {15: 1000.0, 16: 71.35, 18: -16.94, 19: -102.55, 23: 6.87, 24: 102.61}  # instance 1
TOPOS = ["graph", "tree", "ring"]
TOPO_LABEL = {"graph": "graph", "tree": "tree", "ring": "ring"}
MIGS = ["base", "pbwr", "pbest"]
MIG_LABEL = {"base": "M1", "pbwr": "M2", "pbest": "M3"}
OPT = {1: "HO", 2: "WOA", 3: "GWO", 4: "SHADE"}
OPT_ORDER = ["HO", "GWO", "WOA", "SHADE"]
REPS = range(1, 31)
FLOOR = 1e-8  # COCO precision target; smaller errors are reported as < 1e-8
ALPHA = 0.05

summary_lines = []


def log(line=""):
    summary_lines.append(line)
    print(line)


# ----------------------------------------------------------------------------- loading
def load_run(path):
    rows = list(csv.reader(open(path)))[1:]
    n = (len(rows[0]) - 1) // 2
    types = [[OPT[int(r[1 + 2 * i])] for i in range(n)] for r in rows]
    fit = [[float(r[2 + 2 * i]) for i in range(n)] for r in rows]
    return types, fit


data = {}
for f in FUNCS:
    for t in TOPOS:
        for m in MIGS:
            runs = []
            for r in REPS:
                types, fit = load_run(RUNS / f"f{f}" / f"{t}_{m}_r{r}" / "results.csv")
                best = [min(row) - FOPT[f] for row in fit]
                runs.append(dict(types=types, fit=fit, best=best, final=best[-1]))
            data[(f, t, m)] = runs
n_gen = len(data[(FUNCS[0], "graph", "base")][0]["best"]) - 1
n_isl = len(data[(FUNCS[0], "graph", "base")][0]["types"][0])


def fmt_err(x):
    if x < FLOOR:
        return "$<10^{-8}$"
    mant, exp = f"{x:.2e}".split("e")
    return f"${mant}\\mathrm{{e}}{{{int(exp)}}}$"


def fmt_p(p):
    if p < 1e-4:
        return "$<10^{-4}$"
    return f"{p:.4f}"


# ----------------------------------------------------------------------------- neighbours
def neighbours(topo, n):
    if topo == "graph":
        return {i: [j for j in range(n) if j != i] for i in range(n)}
    if topo == "tree":
        g = {i: [] for i in range(n)}
        for i in range(n):
            for c in (2 * i + 1, 2 * i + 2):
                if c < n:
                    g[i].append(c)
                    g[c].append(i)
        return g
    return {i: [(i + 1) % n, (i - 1) % n] for i in range(n)}


# ----------------------------------------------------------------------------- table: functions
with open(TAB / "functions.tex", "w") as fh:
    for f in FUNCS:
        fh.write(f"f{f} & {FNAME[f]} & ${FOPT[f]:g}$ \\\\\n")

# ----------------------------------------------------------------------------- table: screening
screen = defaultdict(list)
for p in SCREEN.glob("*/*/out.txt"):
    nums = list(map(int, re.findall(r"\d+", p.parent.name)))
    m = re.search(r"Error: (\S+)", p.read_text())
    if p.parent.parent.name == "shade_screen":
        d, f, r = nums
        o = 4
    else:
        o, d, f, r = nums
    if f >= 15:
        screen[(o, d, f)].append(float(m.group(1)))
with open(TAB / "screening.tex", "w") as fh:
    for f in range(15, 25):
        cells = []
        for o in (1, 3, 2, 4):
            e = screen[(o, 10, f)]
            cells.append(f"{sum(x < FLOOR for x in e)} & {fmt_err(statistics.median(e))}")
        mark = "\\textbf{" if f in FUNCS else "{"
        fh.write(f"{mark}f{f}}} & {FNAME[f]} & " + " & ".join(cells) + " \\\\\n")

# ----------------------------------------------------------------------------- table: final error
log("=== Final error (median, Q1, Q3) ===")
with open(TAB / "final_error.tex", "w") as fh:
    for f in FUNCS:
        meds = {(t, m): statistics.median(r["final"] for r in data[(f, t, m)]) for t in TOPOS for m in MIGS}
        means = {(t, m): statistics.mean(r["final"] for r in data[(f, t, m)]) for t in TOPOS for m in MIGS}
        best_cfg = min(meds, key=lambda k: (meds[k], means[k]))
        for ti, t in enumerate(TOPOS):
            cells = []
            for m in MIGS:
                fin = sorted(r["final"] for r in data[(f, t, m)])
                q1, q3 = fin[7], fin[22]
                cell = f"{fmt_err(meds[(t, m)])}"
                if (t, m) == best_cfg:
                    cell = "\\cellcolor{gray!20}" + cell
                cells.append(cell + f" & {fmt_err(q1)}--{fmt_err(q3)}")
                log(f"f{f} {t:5s} {m:5s} median {meds[(t, m)]:.3e} q1 {q1:.3e} q3 {q3:.3e}")
            head = f"\\multirow{{3}}{{*}}{{f{f}}} & \\multirow{{3}}{{*}}{{${FOPT[f]:g}$}}" if ti == 0 else " & "
            fh.write(f"{head} & {t} & " + " & ".join(cells) + " \\\\\n")
        if f != FUNCS[-1]:
            fh.write("\\midrule\n")

with open(TAB / "solved.tex", "w") as fh:
    for f in FUNCS:
        cells = [str(sum(r["final"] < FLOOR for r in data[(f, t, m)])) for t in TOPOS for m in MIGS]
        fh.write(f"f{f} & " + " & ".join(cells) + " \\\\\n")
        log(f"solved f{f}: " + " ".join(cells))

# ----------------------------------------------------------------------------- rank-sum tests
def pairwise_table(fname, groups, compare_label):
    """groups: list of (row_label, [(name, key)]) ; tests all pairs within each group, Holm per function."""
    lines = []
    for f in FUNCS:
        tests = []
        for row_label, items in groups:
            for i in range(len(items)):
                for j in range(i + 1, len(items)):
                    (na, ka), (nb, kb) = items[i], items[j]
                    a = [r["final"] for r in data[(f, *ka)]]
                    b = [r["final"] for r in data[(f, *kb)]]
                    p, z = stats.rank_sum(a, b)
                    tests.append([row_label, na, nb, p, z])
        adj = stats.holm([t[3] for t in tests])
        for t, pa in zip(tests, adj):
            t.append(pa)
        lines.append((f, tests))
    with open(TAB / fname, "w") as fh:
        for f, tests in lines:
            for k, (row_label, na, nb, p, z, pa) in enumerate(tests):
                if pa < ALPHA:
                    winner = na if z < 0 else nb
                    verdict = f"\\textbf{{{winner}}}"
                else:
                    verdict = "--"
                head = f"\\multirow{{{len(tests)}}}{{*}}{{f{f}}}" if k == 0 else ""
                fh.write(f"{head} & {row_label} & {na} vs {nb} & {fmt_p(p)} & {fmt_p(pa)} & {verdict} \\\\\n")
                log(f"{compare_label} f{f} {row_label} {na} vs {nb}: p={p:.4g} holm={pa:.4g} z={z:.2f}")
            if f != FUNCS[-1]:
                fh.write("\\midrule\n")
    return lines


log("\n=== Wilcoxon rank-sum: migration options within each topology ===")
mig_tests = pairwise_table("ranksum_migration.tex",
                           [(t, [(MIG_LABEL[m], (t, m)) for m in MIGS]) for t in TOPOS], "MIG")
log("\n=== Wilcoxon rank-sum: topologies within each migration option ===")
topo_tests = pairwise_table("ranksum_topology.tex",
                            [(MIG_LABEL[m], [(t, (t, m)) for t in TOPOS]) for m in MIGS], "TOPO")


def count_wins(lines):
    wins = Counter()
    for f, tests in lines:
        for row_label, na, nb, p, z, pa in tests:
            if pa < ALPHA:
                wins[(na if z < 0 else nb, nb if z < 0 else na)] += 1
    return wins


log("\nsignificant wins (winner, loser): migration " + str(dict(count_wins(mig_tests))))
log("significant wins (winner, loser): topology " + str(dict(count_wins(topo_tests))))

# ----------------------------------------------------------------------------- Friedman tests
def med(f, t, m):
    return statistics.median(r["final"] for r in data[(f, t, m)])


log("\n=== Friedman tests on median final error ===")
fried_results = []
# (a) all nine configurations, blocks = functions
cfgs = [(t, m) for t in TOPOS for m in MIGS]
rows = [[med(f, t, m) for (t, m) in cfgs] for f in FUNCS]
fr_all = stats.friedman(rows)
fried_results.append(("All nine configurations", "functions (6)", fr_all,
                      [f"{t}/{MIG_LABEL[m]}" for t, m in cfgs], rows))
# (b) topology, blocks = function x migration
rows = [[med(f, t, m) for t in TOPOS] for f in FUNCS for m in MIGS]
fr_topo = stats.friedman(rows)
fried_results.append(("Topology", "function $\\times$ migration (18)", fr_topo, TOPOS, rows))
# (c) migration, blocks = function x topology
rows = [[med(f, t, m) for m in MIGS] for f in FUNCS for t in TOPOS]
fr_mig = stats.friedman(rows)
fried_results.append(("Migration option", "function $\\times$ topology (18)", fr_mig,
                      [MIG_LABEL[m] for m in MIGS], rows))

with open(TAB / "friedman.tex", "w") as fh:
    for name, blocks_desc, fr, labels, rows in fried_results:
        ranks = ", ".join(f"{lab}~{r:.2f}" for lab, r in zip(labels, fr["mean_ranks"]))
        fh.write(f"{name} & {blocks_desc} & {fr['k']} & ${fr['chi2']:.2f}$ & {fmt_p(fr['p_chi2'])} & "
                 f"${fr['F']:.2f}$ & {fmt_p(fr['p_F'])} \\\\\n")
        fh.write(f"\\multicolumn{{7}}{{@{{}}p{{0.95\\textwidth}}@{{}}}}{{\\footnotesize Mean ranks: {ranks}}}"
                 " \\\\[2pt]\n")
        log(f"{name}: k={fr['k']} n={fr['n']} chi2={fr['chi2']:.3f} p={fr['p_chi2']:.4g} "
            f"F={fr['F']:.3f} pF={fr['p_F']:.4g} ranks={[round(x, 2) for x in fr['mean_ranks']]}")

# Post-hoc: Wilcoxon signed-rank over the 18 blocks, Holm-adjusted, for topology and migration.
log("\n=== Post-hoc Wilcoxon signed-rank (18 blocks), Holm ===")
with open(TAB / "signedrank.tex", "w") as fh:
    for factor, labels, rows in (("Topology", TOPOS, fried_results[1][4]),
                                 ("Migration", [MIG_LABEL[m] for m in MIGS], fried_results[2][4])):
        tests = []
        for i in range(3):
            for j in range(i + 1, 3):
                a = [r[i] for r in rows]
                b = [r[j] for r in rows]
                p, wp, wm, n = stats.signed_rank(a, b)
                wins_a = sum(x < y for x, y in zip(a, b))
                tests.append([labels[i], labels[j], p, wp, wm, n, wins_a])
        adj = stats.holm([t[2] for t in tests])
        for k, (t, pa) in enumerate(zip(tests, adj)):
            la, lb, p, wp, wm, n, wins_a = t
            better = la if wp < wm else lb
            verdict = f"\\textbf{{{better}}}" if pa < ALPHA else "--"
            head = f"\\multirow{{3}}{{*}}{{{factor}}}" if k == 0 else ""
            fh.write(f"{head} & {la} vs {lb} & {wins_a}/{n - wins_a if n else 0} & ${wp:g}$ & ${wm:g}$ & "
                     f"{fmt_p(p)} & {fmt_p(pa)} & {verdict} \\\\\n")
            log(f"{factor} {la} vs {lb}: wins {wins_a}/{len(rows)} W+={wp} W-={wm} n={n} p={p:.4g} holm={pa:.4g}")
        if factor == "Topology":
            fh.write("\\midrule\n")

# ----------------------------------------------------------------------------- initial distribution
log("\n=== Initial distribution ===")
with open(TAB / "initial_mix.tex", "w") as fh:
    for t in TOPOS:
        g = neighbours(t, n_isl)
        edges = {(min(i, j), max(i, j)) for i in g for j in g[i]}
        fr_het, same_nb = [], []
        for f in FUNCS:
            for m in MIGS:
                for r in data[(f, t, m)]:
                    ty = r["types"][0]
                    fr_het.append(sum(ty[i] != ty[j] for i, j in edges) / len(edges))
                    same_nb.append(sum(all(ty[v] == ty[i] for v in g[i]) for i in g))
        line = (f"{t} & {len(edges)} & {2 * len(edges) / n_isl:.2f} & {statistics.mean(fr_het):.3f} & "
                f"{min(fr_het):.3f}--{max(fr_het):.3f} & {statistics.mean(same_nb):.2f} \\\\\n")
        fh.write(line)
        log(f"{t}: edges {len(edges)} mean hetero fraction {statistics.mean(fr_het):.3f} "
            f"range {min(fr_het):.3f}-{max(fr_het):.3f} isolated-homogeneous islands {statistics.mean(same_nb):.2f}")

COLOR = {"HO": "cHO", "GWO": "cGWO", "WOA": "cWOA", "SHADE": "cSHADE"}
LETTER = {"HO": "H", "GWO": "G", "WOA": "W", "SHADE": "S"}


def topo_positions(t, n):
    import math
    if t == "tree":
        pos = {}
        level, start = 0, 0
        while start < n:
            count = min(2 ** level, n - start)
            width = 2 ** level
            for k in range(count):
                x = (k + 0.5) / width * 11.0
                pos[start + k] = (x, -level * 1.25)
            start += 2 ** level
            level += 1
        return pos
    radius = 2.6
    return {i: (radius * math.cos(math.pi / 2 - 2 * math.pi * i / n),
                radius * math.sin(math.pi / 2 - 2 * math.pi * i / n)) for i in range(n)}


def topology_picture(t, types, scale=1.0):
    g = neighbours(t, n_isl)
    pos = topo_positions(t, n_isl)
    out = [f"\\begin{{tikzpicture}}[scale={scale}, every node/.style={{transform shape}}]"]
    edges = sorted({(min(i, j), max(i, j)) for i in g for j in g[i]})
    style = "draw=gray!35, line width=0.2pt" if t == "graph" else "draw=gray!70, line width=0.6pt"
    for i, j in edges:
        het = types[i] != types[j]
        st = style if t == "graph" else (style + ("" if het else ", dashed"))
        out.append(f"\\draw[{st}] ({pos[i][0]:.3f},{pos[i][1]:.3f}) -- ({pos[j][0]:.3f},{pos[j][1]:.3f});")
    for i in range(n_isl):
        o = types[i]
        out.append(f"\\node[island, fill={COLOR[o]}] at ({pos[i][0]:.3f},{pos[i][1]:.3f}) "
                   f"{{\\textcolor{{white}}{{\\textbf{{{LETTER[o]}}}}}}};")
        if t != "tree":
            ang = 90 - 360 * i / n_isl
            out.append(f"\\node[font=\\tiny, gray] at ({ang}:{3.05}) {{{i}}};")
        else:
            out.append(f"\\node[font=\\tiny, gray, below=1.5mm] at ({pos[i][0]:.3f},{pos[i][1]:.3f}) {{{i}}};")
    out.append("\\end{tikzpicture}")
    return "\n".join(out)


# Example initial layouts: run 1 of M1 on f15 for each topology.
for t in TOPOS:
    ty = data[(15, t, "base")][0]["types"][0]
    (FIG / f"initial_{t}.tex").write_text(topology_picture(t, ty, 0.78 if t != "tree" else 0.95))

# ----------------------------------------------------------------------------- representative runs
def representative(f, t, m):
    runs = data[(f, t, m)]
    order = sorted(range(len(runs)), key=lambda i: runs[i]["final"])
    return order[len(order) // 2]  # upper median run


GEN_W = 4.3  # cm for 100 generations
ROW_H = 0.115  # cm per island


def island_map(run):
    types = run["types"]
    out = []
    width = GEN_W / (n_gen + 1)
    for i in range(n_isl):
        y = (n_isl - 1 - i) * ROW_H
        g = 0
        while g <= n_gen:
            o = types[g][i]
            h = g
            while h + 1 <= n_gen and types[h + 1][i] == o:
                h += 1
            out.append(f"\\fill[{COLOR[o]}] ({g * width:.4f},{y:.4f}) rectangle ({(h + 1) * width:.4f},"
                       f"{y + ROW_H:.4f});")
            g = h + 1
    for g in range(10, n_gen + 1, 10):
        x = g * width
        out.append(f"\\draw[white, line width=0.15pt] ({x:.4f},0) -- ({x:.4f},{n_isl * ROW_H:.4f});")
    out.append(f"\\draw[black!60, line width=0.3pt] (0,0) rectangle ({GEN_W:.4f},{n_isl * ROW_H:.4f});")
    for g in (0, 50, 100):
        out.append(f"\\node[font=\\tiny, below] at ({(g + 0.5) * width:.4f},0) {{{g}}};")
    return "\n".join(out)


for f in FUNCS:
    lines = ["\\begin{tikzpicture}"]
    for ti, t in enumerate(TOPOS):
        for mi, m in enumerate(MIGS):
            ox, oy = mi * (GEN_W + 0.55), -ti * (n_isl * ROW_H + 0.95)
            k = representative(f, t, m)
            run = data[(f, t, m)][k]
            lines.append(f"\\begin{{scope}}[shift={{({ox:.3f},{oy:.3f})}}]")
            lines.append(island_map(run))
            lines.append(f"\\node[font=\\scriptsize, anchor=south west, inner sep=1pt] at (0,{n_isl * ROW_H:.3f}) "
                         f"{{{t}, {MIG_LABEL[m]} \\quad error {fmt_err(run['final'])}}};")
            if mi == 0:
                lines.append(f"\\node[font=\\tiny, rotate=90, anchor=south] at (-0.05,{n_isl * ROW_H / 2:.3f}) "
                             "{island};")
            lines.append("\\end{scope}")
    lines.append("\\end{tikzpicture}")
    (FIG / f"islands_f{f}.tex").write_text("\n".join(lines))

# ----------------------------------------------------------------------------- optimizer shares
def shares(f, t, m):
    runs = data[(f, t, m)]
    res = {o: [] for o in OPT_ORDER}
    for g in range(n_gen + 1):
        c = Counter()
        for r in runs:
            c.update(r["types"][g])
        total = len(runs) * n_isl
        for o in OPT_ORDER:
            res[o].append(c[o] / total)
    return res


share_final = {}
for f in FUNCS:
    lines = ["\\begin{tikzpicture}",
             "\\begin{groupplot}[group style={group size=3 by 3, horizontal sep=6mm, vertical sep=9mm,"
             " xticklabels at=edge bottom, yticklabels at=edge left}, width=5.3cm, height=3.4cm,"
             " xmin=0, xmax=100, ymin=0, ymax=1, stack plots=y, area style, enlarge x limits=false,"
             " tick label style={font=\\tiny}, title style={font=\\scriptsize, yshift=-1.5mm},"
             " xtick={0,50,100}, ytick={0,0.5,1}]"]
    for t in TOPOS:
        for m in MIGS:
            sh = shares(f, t, m)
            share_final[(f, t, m)] = {o: sh[o][-1] for o in OPT_ORDER}
            lines.append(f"\\nextgroupplot[title={{{t}, {MIG_LABEL[m]}}}]")
            for o in OPT_ORDER:
                pts = " ".join(f"({g},{sh[o][g]:.4f})" for g in range(0, n_gen + 1, 2))
                lines.append(f"\\addplot[draw=none, fill={COLOR[o]}] coordinates {{{pts}}} \\closedcycle;")
    lines += ["\\end{groupplot}", "\\end{tikzpicture}"]
    (FIG / f"shares_f{f}.tex").write_text("\n".join(lines))

with open(TAB / "final_shares.tex", "w") as fh:
    for f in FUNCS:
        for ti, t in enumerate(TOPOS):
            cells = []
            for m in MIGS:
                s = share_final[(f, t, m)]
                cells.append(" & ".join(f"{100 * s[o]:.0f}" for o in OPT_ORDER))
            head = f"\\multirow{{3}}{{*}}{{f{f}}}" if ti == 0 else ""
            fh.write(f"{head} & {t} & " + " & ".join(cells) + " \\\\\n")
        if f != FUNCS[-1]:
            fh.write("\\midrule\n")

# Single-optimizer endings and number of distinct optimizers at the end.
log("\n=== Diversity of optimizers at the end ===")
with open(TAB / "final_diversity.tex", "w") as fh:
    for t in TOPOS:
        cells = []
        for m in MIGS:
            single = sum(len(set(r["types"][-1])) == 1 for f in FUNCS for r in data[(f, t, m)])
            distinct = statistics.mean(len(set(r["types"][-1])) for f in FUNCS for r in data[(f, t, m)])
            cells.append(f"{single} & {distinct:.2f}")
            log(f"{t} {m}: single-optimizer endings {single}/180, mean distinct {distinct:.2f}")
        fh.write(f"{t} & " + " & ".join(cells) + " \\\\\n")

# ----------------------------------------------------------------------------- convergence curves
for f in FUNCS:
    lines = ["\\begin{tikzpicture}",
             "\\begin{groupplot}[group style={group size=3 by 1, horizontal sep=5mm, yticklabels at=edge left},"
             " width=5.6cm, height=4.4cm, xmin=0, xmax=100, ymode=log, tick label style={font=\\tiny},"
             " title style={font=\\scriptsize}, xlabel={generation}, xlabel style={font=\\scriptsize},"
             " ylabel style={font=\\scriptsize}, xtick={0,25,50,75,100}, legend style={font=\\tiny}]"]
    for ti, t in enumerate(TOPOS):
        opts = f"title={{{t}}}" + (", ylabel={median error $f-f^\\ast$}" if ti == 0 else "")
        if ti == 2:
            opts += ", legend pos=north east"
        lines.append(f"\\nextgroupplot[{opts}]")
        for m, style in zip(MIGS, ("black, thick", "cM2, thick, dashed", "cM3, thick, densely dotted")):
            runs = data[(f, t, m)]
            pts = " ".join(f"({g},{max(FLOOR, statistics.median(r['best'][g] for r in runs)):.6e})"
                           for g in range(0, n_gen + 1))
            lines.append(f"\\addplot[{style}] coordinates {{{pts}}};")
            if ti == 2:
                lines.append(f"\\addlegendentry{{{MIG_LABEL[m]}}}")
    lines += ["\\end{groupplot}", "\\end{tikzpicture}"]
    (FIG / f"convergence_f{f}.tex").write_text("\n".join(lines))

# ----------------------------------------------------------------------------- reconfigurations
log("\n=== Optimizer changes per run (median) ===")
with open(TAB / "changes.tex", "w") as fh:
    for f in FUNCS:
        cells = []
        for t in TOPOS:
            for m in MIGS:
                ch = [sum(r["types"][g][i] != r["types"][g - 1][i] for g in range(1, n_gen + 1)
                          for i in range(n_isl)) for r in data[(f, t, m)]]
                cells.append(f"{statistics.median(ch):g}")
        fh.write(f"f{f} & " + " & ".join(cells) + " \\\\\n")

(DATA / "summary.txt").write_text("\n".join(summary_lines) + "\n")
print("\nwrote", TAB, FIG, DATA)
