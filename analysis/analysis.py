"""Group 5 - Tangible AI Literacy Toolkit: scoring and statistics.

Reads raw_answers_transcribed.csv (same folder) and prints every number used in
the final presentation and report. Requires pandas and scipy.
The data file is not in the public repository: participants were told that
only group results would be shared.
Answer keys are from the researcher protocol (study-materials/researcher_protocol_TR.pdf).
"""
from pathlib import Path
import pandas as pd
from scipy import stats

HERE = Path(__file__).parent
KEY, NEW, WEEK = "BDCACADBCD", "BAB", "BDCAC"
raw = pd.read_csv(HERE / "raw_answers_transcribed.csv", dtype=str).fillna("")


def score(ans, key):
    return sum(a == k for a, k in zip(ans, key))


def sus(items):
    v = [int(x) for x in items.split()]
    return 2.5 * sum((s - 1) if i % 2 == 0 else (5 - s) for i, s in enumerate(v))


d = pd.DataFrame({
    "code": raw.code, "group": raw.group,
    "pre": raw.pre_answers.map(lambda a: score(a, KEY)),
    "post": raw.post_answers.map(lambda a: score(a, KEY)),
    "new3": raw.new_11_13.map(lambda a: score(a, NEW)),
    "tlx": raw.tlx_MPTPerfEF.map(lambda s: sum(map(int, s.split())) / 6),
    "sus": raw.sus_items.map(lambda s: sus(s) if s and s != "" else None),
})
d["gain"] = d.post - d.pre
d["week_pct"] = raw.week1_answers.map(
    lambda a: None if not a else 100 * score(a, WEEK) / sum(c != "-" for c in a))
for q in (2, 4, 9):
    d[f"pre_q{q}"] = raw.pre_answers.str[q - 1] == KEY[q - 1]
    d[f"post_q{q}"] = raw.post_answers.str[q - 1] == KEY[q - 1]
d["conf_gain"] = sum(d[f"post_q{q}"].astype(int) - d[f"pre_q{q}"].astype(int) for q in (2, 4, 9))
d.loc[d.group == "B", "sus"] = None  # SUS only for the toolkit group

A, B = d[d.group == "A"], d[d.group == "B"]
for g, s in (("A toolkit", A), ("B sheet", B)):
    w = stats.wilcoxon(s.post, s.pre)
    print(f"{g}: pre {s.pre.mean():.1f} -> post {s.post.mean():.1f}, Wilcoxon p = {w.pvalue:.3f}")
for col in ["pre", "post", "gain", "new3", "week_pct", "conf_gain", "tlx"]:
    a, b = A[col].dropna(), B[col].dropna()
    u, p = stats.mannwhitneyu(a, b, alternative="two-sided")
    r = 2 * u / (len(a) * len(b)) - 1
    print(f"{col:10s} A {a.mean():6.2f} ({a.std():.2f}) n={len(a)} | B {b.mean():6.2f} ({b.std():.2f}) n={len(b)} | U={u} p={p:.3f} r={r:.2f}")
print(f"SUS (A): mean {A.sus.mean():.2f}, SD {A.sus.std():.1f}, >=68: {(A.sus >= 68).sum()}/10")
print("One-week item 2 ('98% sure can be wrong'):",
      stats.fisher_exact([[9, 0], [5, 5]]))
