"""Non-parametric tests used in the report (standard library only).

- Wilcoxon rank-sum (Mann-Whitney U) for two independent samples, normal approximation with tie and
  continuity corrections (n = 30 per sample).
- Wilcoxon signed-rank for paired samples, exact null distribution (average ranks for ties, zero
  differences dropped).
- Friedman test with tie-corrected chi-square statistic and the Iman-Davenport F variant.
- Holm step-down correction.
"""
import math


def average_ranks(values):
    order = sorted(range(len(values)), key=lambda i: values[i])
    ranks = [0.0] * len(values)
    i = 0
    while i < len(order):
        j = i
        while j + 1 < len(order) and values[order[j + 1]] == values[order[i]]:
            j += 1
        r = (i + j) / 2 + 1
        for k in range(i, j + 1):
            ranks[order[k]] = r
        i = j + 1
    return ranks


def rank_sum(a, b):
    """Two-sided Wilcoxon rank-sum test. Returns (p, z); z < 0 means a tends to be smaller."""
    values = list(a) + list(b)
    ranks = average_ranks(values)
    n1, n2 = len(a), len(b)
    n = n1 + n2
    r1 = sum(ranks[:n1])
    u = r1 - n1 * (n1 + 1) / 2
    mu = n1 * n2 / 2
    counts = {}
    for v in values:
        counts[v] = counts.get(v, 0) + 1
    ties = sum(t ** 3 - t for t in counts.values())
    var = n1 * n2 / 12 * ((n + 1) - ties / (n * (n - 1)))
    if var == 0:
        return 1.0, 0.0
    diff = u - mu
    z = (diff - math.copysign(0.5, diff)) / math.sqrt(var) if diff != 0 else 0.0
    return min(1.0, math.erfc(abs(z) / math.sqrt(2))), z


def signed_rank(a, b):
    """Two-sided exact Wilcoxon signed-rank test on pairs (a_i, b_i).

    Returns (p, w_plus, w_minus, n_used); w_plus is the rank sum of positive differences a - b.
    """
    d = [x - y for x, y in zip(a, b) if x != y]
    n = len(d)
    if n == 0:
        return 1.0, 0.0, 0.0, 0
    ranks = average_ranks([abs(x) for x in d])
    w_plus = sum(r for r, x in zip(ranks, d) if x > 0)
    w_minus = sum(r for r, x in zip(ranks, d) if x < 0)
    # Exact null distribution of W+ on doubled (integer) ranks.
    doubled = [int(round(2 * r)) for r in ranks]
    total = sum(doubled)
    dist = [0] * (total + 1)
    dist[0] = 1
    for r in doubled:
        for s in range(total, r - 1, -1):
            dist[s] += dist[s - r]
    count = 2 ** n
    observed = int(round(2 * min(w_plus, w_minus)))
    tail = sum(dist[: observed + 1]) / count
    return min(1.0, 2 * tail), w_plus, w_minus, n


def _gamma_q(s, x):
    """Regularized upper incomplete gamma function Q(s, x)."""
    if x <= 0:
        return 1.0
    if x < s + 1:
        term = total = 1.0 / s
        k = s
        for _ in range(10000):
            k += 1
            term *= x / k
            total += term
            if abs(term) < abs(total) * 1e-15:
                break
        return 1.0 - total * math.exp(-x + s * math.log(x) - math.lgamma(s))
    # Continued fraction (Lentz).
    tiny = 1e-300
    b = x + 1 - s
    c = 1 / tiny
    d = 1 / b
    h = d
    for i in range(1, 10000):
        an = -i * (i - s)
        b += 2
        d = an * d + b
        d = tiny if abs(d) < tiny else d
        c = b + an / c
        c = tiny if abs(c) < tiny else c
        d = 1 / d
        delta = d * c
        h *= delta
        if abs(delta - 1) < 1e-15:
            break
    return math.exp(-x + s * math.log(x) - math.lgamma(s)) * h


def chi2_sf(x, df):
    return _gamma_q(df / 2, x / 2)


def _betacf(a, b, x):
    tiny = 1e-300
    qab, qap, qam = a + b, a + 1, a - 1
    c, d = 1.0, 1 - qab * x / qap
    d = tiny if abs(d) < tiny else d
    d = 1 / d
    h = d
    for m in range(1, 10000):
        m2 = 2 * m
        aa = m * (b - m) * x / ((qam + m2) * (a + m2))
        d = 1 + aa * d
        d = tiny if abs(d) < tiny else d
        c = 1 + aa / c
        c = tiny if abs(c) < tiny else c
        d = 1 / d
        h *= d * c
        aa = -(a + m) * (qab + m) * x / ((a + m2) * (qap + m2))
        d = 1 + aa * d
        d = tiny if abs(d) < tiny else d
        c = 1 + aa / c
        c = tiny if abs(c) < tiny else c
        d = 1 / d
        delta = d * c
        h *= delta
        if abs(delta - 1) < 1e-15:
            break
    return h


def _betai(a, b, x):
    if x <= 0:
        return 0.0
    if x >= 1:
        return 1.0
    front = math.exp(math.lgamma(a + b) - math.lgamma(a) - math.lgamma(b) + a * math.log(x)
                     + b * math.log(1 - x))
    if x < (a + 1) / (a + b + 2):
        return front * _betacf(a, b, x) / a
    return 1 - front * _betacf(b, a, 1 - x) / b


def f_sf(f, d1, d2):
    if f <= 0:
        return 1.0
    return _betai(d2 / 2, d1 / 2, d2 / (d2 + d1 * f))


def friedman(blocks):
    """Friedman test. blocks: list of lists (one value per treatment, lower is better).

    Returns dict with mean ranks, chi2, p_chi2, F (Iman-Davenport), p_F, n blocks, k treatments.
    """
    n = len(blocks)
    k = len(blocks[0])
    rank_rows = [average_ranks(row) for row in blocks]
    mean_ranks = [sum(r[j] for r in rank_rows) / n for j in range(k)]
    sum_sq = sum(sum(x * x for x in r) for r in rank_rows)
    rank_totals = [sum(r[j] for r in rank_rows) for j in range(k)]
    # Tie-corrected statistic (Conover).
    a = sum_sq
    c = n * k * (k + 1) ** 2 / 4
    if a == c:
        return dict(mean_ranks=mean_ranks, chi2=0.0, p_chi2=1.0, F=0.0, p_F=1.0, n=n, k=k)
    chi2 = (k - 1) * (sum(t * t for t in rank_totals) - n * c) / (a - c)
    p_chi2 = chi2_sf(chi2, k - 1)
    f_stat = (n - 1) * chi2 / (n * (k - 1) - chi2) if n * (k - 1) != chi2 else float("inf")
    p_f = f_sf(f_stat, k - 1, (k - 1) * (n - 1)) if math.isfinite(f_stat) else 0.0
    return dict(mean_ranks=mean_ranks, chi2=chi2, p_chi2=p_chi2, F=f_stat, p_F=p_f, n=n, k=k)


def holm(pvalues):
    """Holm step-down adjusted p-values, in the input order."""
    m = len(pvalues)
    order = sorted(range(m), key=lambda i: pvalues[i])
    adjusted = [0.0] * m
    running = 0.0
    for rank, i in enumerate(order):
        running = max(running, min(1.0, (m - rank) * pvalues[i]))
        adjusted[i] = running
    return adjusted
