#!/usr/bin/env python3
"""Generate the data-driven LaTeX tables and TikZ figures of the experiment report.

Reads the results.csv files written by bin/parallel_islands under runs/ and writes
LaTeX fragments to report/tables/ and report/figures/. Uses only the standard library.

Usage (from the repository root):  python3 report/scripts/make_report_data.py
"""
import csv
import statistics
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
RUNS = ROOT / "runs"
TABLES = ROOT / "report" / "tables"
FIGURES = ROOT / "report" / "figures"
NAMES = {"1": "HO", "2": "WOA", "3": "GWO", "4": "SHADE"}
ORDER = ["HO", "GWO", "WOA", "SHADE"]
CHECKPOINTS = list(range(0, 101, 10))
OPTIMUM = -9.66015  # Michalewicz, d = 10


class Run:
    """One parallel_islands run: optimizer type and best fitness per island and generation."""

    def __init__(self, path):
        rows = list(csv.reader(open(path)))
        data = rows[1:]
        self.n = (len(rows[0]) - 1) // 2
        self.types = [[NAMES[r[1 + 2 * i]] for r in data] for i in range(self.n)]
        self.fit = [[float(r[2 + 2 * i]) for r in data] for i in range(self.n)]
        self.gens = len(data)
        self.best = [min(self.fit[i][g] for i in range(self.n)) for g in range(self.gens)]

    def counts(self, g):
        c = Counter(self.types[i][g] for i in range(self.n))
        return [c[o] for o in ORDER]

    def switches(self):
        return sum(1 for i in range(self.n) for g in range(1, self.gens)
                   if self.types[i][g] != self.types[i][g - 1])

    def final_code(self):
        """Compact final composition, e.g. 'W' when all islands run WOA, or '23G+1H'."""
        c = Counter(self.types[i][-1] for i in range(self.n))
        if len(c) == 1:
            return next(iter(c))[0]
        return "+".join(f"{c[o]}{o[0]}" for o in ORDER if c[o])

    def final_types(self):
        c = Counter(self.types[i][-1] for i in range(self.n))
        return ", ".join(f"{c[o]} {o}" for o in ORDER if c[o])

    def first_hit(self, level=-9.6601):
        return next((g for g in range(self.gens) if self.best[g] <= level), None)


def fmt(v, digits=4):
    return f"${v:.{digits}f}$"


def write(path, text):
    path.write_text(text)
    print("wrote", path.relative_to(ROOT))


# ---------------------------------------------------------------- figures
def heatmap(run, cell_w=0.53, cell_h=0.23):
    """TikZ grid: one row per island (grouped by initial optimizer), one column per checkpoint."""
    order = sorted(range(run.n), key=lambda i: (ORDER.index(run.types[i][0]), i))
    out = ["\\begin{tikzpicture}[x=1cm,y=1cm]"]
    for c, g in enumerate(CHECKPOINTS):
        out.append(f"\\node[font=\\tiny,anchor=south] at ({c * cell_w + cell_w / 2:.3f},0.02) {{{g}}};")
    y = 0.0
    prev = None
    for i in order:
        start = run.types[i][0]
        if prev is not None and start != prev:
            y -= 0.1
        prev = start
        y -= cell_h
        out.append(f"\\node[font=\\tiny,anchor=east] at (-0.05,{y + cell_h / 2:.3f}) {{{i}}};")
        for c, g in enumerate(CHECKPOINTS):
            opt = run.types[i][g]
            x = c * cell_w
            ink = "white" if opt == "SHADE" else "black"
            out.append(
                f"\\fill[c{opt}] ({x + 0.015:.3f},{y + 0.012:.3f}) rectangle ({x + cell_w - 0.015:.3f},{y + cell_h - 0.012:.3f});"
                f"\\node[font=\\fontsize{{5}}{{6}}\\selectfont,text={ink}] at ({x + cell_w / 2:.3f},{y + cell_h / 2:.3f}) {{{opt[0]}}};")
    out.append(f"\\node[font=\\scriptsize,rotate=90] at (-0.62,{y / 2:.3f}) {{island}};")
    out.append(f"\\node[font=\\scriptsize,anchor=south] at ({len(CHECKPOINTS) * cell_w / 2:.3f},0.27) {{generation}};")
    out.append("\\end{tikzpicture}")
    return "\n".join(out)


def convergence_axis(runs, title, ymin, ymax):
    styles = {"graph": "cHO, thick", "tree": "cGWO, thick, densely dashed"}
    out = ["\\begin{tikzpicture}",
           "\\begin{axis}[width=0.96\\linewidth,height=5.4cm,xmin=0,xmax=100,"
           f"ymin={ymin},ymax={ymax},xlabel={{generation}},ylabel={{best fitness}},"
           "tick label style={font=\\scriptsize},label style={font=\\small},"
           "legend pos=north east,legend style={font=\\scriptsize},"
           "grid=major,grid style={gray!20}]"]
    for name, run in runs:
        pts = " ".join(f"({g},{v:.5f})" for g, v in enumerate(run.best))
        out.append(f"\\addplot[{styles[name]}, const plot] coordinates {{{pts}}};")
        out.append(f"\\addlegendentry{{{name}}}")
    out.append(f"\\addplot[gray, densely dotted, domain=0:100] {{{OPTIMUM}}};")
    out.append("\\addlegendentry{optimum}")
    out.append("\\end{axis}\\end{tikzpicture}")
    return "\n".join(out)


def counts_axis(run, title, optimizers):
    out = ["\\begin{tikzpicture}",
           "\\begin{axis}[width=\\linewidth,height=4.6cm,xmin=0,xmax=100,ymin=0,"
           f"ymax={run.n},xlabel={{generation}},ylabel={{islands}},"
           "tick label style={font=\\scriptsize},label style={font=\\small},"
           "legend columns=-1,legend style={font=\\scriptsize,at={(0.5,1.03)},anchor=south,draw=none,"
           "/tikz/every even column/.append style={column sep=6pt}},grid=major,grid style={gray!20}]"]
    dash = {"HO": "solid", "GWO": "densely dashed", "WOA": "densely dotted", "SHADE": "dashdotted"}
    for o in optimizers:
        k = ORDER.index(o)
        pts = " ".join(f"({g},{run.counts(g)[k]})" for g in range(run.gens))
        out.append(f"\\addplot[c{o}, very thick, {dash[o]}, const plot] coordinates {{{pts}}};")
        out.append(f"\\addlegendentry{{{o}}}")
    out.append("\\end{axis}\\end{tikzpicture}")
    return "\n".join(out)


# ---------------------------------------------------------------- data
exp_a = {t: Run(RUNS / f"f8_stg5_{t}" / "results.csv") for t in ("graph", "tree")}
exp_b = {t: Run(RUNS / f"f8_stg5_thr1e-7_24isl_{t}" / "results.csv") for t in ("graph", "tree")}
choices = ("best", "worst", "diversity", "random")
exp_c = {c: Run(RUNS / "f8_choice_policies_24isl" / c / "results.csv") for c in choices}
exp_d = {(t, c, r): Run(RUNS / "f8_4opt_24isl" / f"{t}_{c}_r{r}" / "results.csv")
         for t in ("graph", "tree") for c in choices for r in range(1, 6)}

# ---------------------------------------------------------------- tables
rows = []
for label, exp, isl, thr in (("A", exp_a, 12, "$10^{-6}$"), ("B", exp_b, 24, "$10^{-7}$")):
    for t in ("graph", "tree"):
        run = exp[t]
        worst_island = max(run.fit[i][-1] for i in range(run.n))
        rows.append(f"{label} & {isl} & {thr} & {t} & {fmt(run.best[10])} & {fmt(run.best[50])} & "
                    f"{fmt(run.best[-1])} & {fmt(worst_island)} & {run.switches()} & {run.final_types()} \\\\")
write(TABLES / "exp_ab_summary.tex", "\n".join(rows) + "\n")

rows = []
for g in CHECKPOINTS:
    cells = []
    for t in ("graph", "tree"):
        c = exp_b[t].counts(g)
        cells.append(f"{c[0]}/{c[1]}/{c[2]} & {fmt(exp_b[t].best[g])}")
    rows.append(f"{g} & " + " & ".join(cells) + " \\\\")
write(TABLES / "exp_b_checkpoints.tex", "\n".join(rows) + "\n")

rows = []
for c in choices:
    run = exp_c[c]
    k50 = run.counts(50)
    rows.append(f"\\texttt{{{c}}} & {k50[0]}/{k50[1]}/{k50[2]} & {run.final_types()} & {run.switches()} & "
                f"{fmt(run.best[-1])} \\\\")
write(TABLES / "exp_c_choices.tex", "\n".join(rows) + "\n")

rows = []
for t in ("graph", "tree"):
    for c in choices:
        runs = [exp_d[(t, c, r)] for r in range(1, 6)]
        finals = [r.best[-1] for r in runs]
        hits = sum(f <= -9.6601 for f in finals)
        first = [r.first_hit() for r in runs]
        final = ", ".join(r.final_code() for r in runs)
        sw = ", ".join(str(r.switches()) for r in runs)
        rows.append(f"{t} & \\texttt{{{c}}} & {fmt(statistics.median(finals))} & {hits}/5 & "
                    f"{max(first)} & {sw} & {final} \\\\")
write(TABLES / "exp_d_summary.tex", "\n".join(rows) + "\n")

# ---------------------------------------------------------------- figures
write(FIGURES / "convergence.tex",
      "\\begin{subfigure}[t]{0.49\\textwidth}\\centering\n"
      + convergence_axis([("graph", exp_a["graph"]), ("tree", exp_a["tree"])],
                         "Exp.~A: 12 islands, threshold $10^{-6}$", -9.75, -7.8)
      + "\n\\caption{Experiment A}\\label{fig:conv-a}\\end{subfigure}\\hfill\n"
      "\\begin{subfigure}[t]{0.49\\textwidth}\\centering\n"
      + convergence_axis([("graph", exp_b["graph"]), ("tree", exp_b["tree"])],
                         "Exp.~B: 24 islands, threshold $10^{-7}$", -9.75, -8.9)
      + "\n\\caption{Experiment B}\\label{fig:conv-b}\\end{subfigure}\n")

write(FIGURES / "heatmap_exp_b.tex",
      "\\begin{subfigure}[t]{0.49\\textwidth}\\centering\n" + heatmap(exp_b["graph"])
      + "\n\\caption{Complete graph}\\end{subfigure}\\hfill\n"
      "\\begin{subfigure}[t]{0.49\\textwidth}\\centering\n" + heatmap(exp_b["tree"])
      + "\n\\caption{Binary tree}\\end{subfigure}\n")

parts = []
for k, c in enumerate(choices):
    parts.append("\\begin{subfigure}[t]{0.49\\textwidth}\\centering\n"
                 + counts_axis(exp_c[c], f"choice \\texttt{{{c}}}", ("HO", "GWO", "WOA"))
                 + f"\n\\caption{{\\texttt{{{c}}}}}\\end{{subfigure}}" + ("\\hfill\n" if k % 2 == 0 else "\n\n"))
write(FIGURES / "choice_counts.tex", "".join(parts))

write(FIGURES / "heatmap_exp_d.tex",
      "\\begin{subfigure}[t]{0.49\\textwidth}\\centering\n"
      + heatmap(exp_d[("graph", "best", 1)])
      + "\n\\caption{Complete graph, choice \\texttt{best}, run 1}\\end{subfigure}\\hfill\n"
      "\\begin{subfigure}[t]{0.49\\textwidth}\\centering\n"
      + heatmap(exp_d[("tree", "worst", 1)])
      + "\n\\caption{Binary tree, choice \\texttt{worst}, run 1}\\end{subfigure}\n")

# Values quoted in the text, printed for cross-checking.
for t in ("graph", "tree"):
    print("Exp A", t, exp_a[t].best[-1], "Exp B", t, exp_b[t].best[-1])
print("Exp D first hits:", sorted({r.first_hit() for r in exp_d.values()}))
print("Exp D island that first reached the optimum:",
      Counter(exp_d_run.types[min(range(exp_d_run.n), key=lambda i: exp_d_run.fit[i][0])][0]
              for exp_d_run in exp_d.values()))
