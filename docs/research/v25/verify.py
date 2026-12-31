"""Recompute the public arithmetic. Python 3.10+, standard library, offline.

No per-query text or replay arrays are used. Intervals and unadjusted
bootstrap p-values are inputs. This program checks their internal agreement
and applies the 270-test Holm correction again.
"""
import csv
import json
import math
from collections import Counter
from itertools import combinations
from pathlib import Path


ROOT = Path(__file__).resolve().parent


def checked(test, label):
    if not test:
        raise ValueError(label)


def same(a, b):
    checked(math.isclose(float(a), float(b), rel_tol=1e-11, abs_tol=1e-10), (a, b))


def table(name):
    with (ROOT / name).open("r", encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def embedded(ident):
    text = (ROOT / "Results.html").read_text("utf-8")
    prefix = f'<script type="application/json" id="{ident}">'
    checked(text.count(prefix) == 1, ident)
    return json.loads(text.split(prefix)[1].split("</script>")[0])


def ok(group):
    a, h = group["live"], group["host"]
    return (10 * a["X"] >= 9 * a["R"] and 50 * a["U"] < a["S"]
            and a["hit"] >= h["hit"] and a["three"] >= h["three"])


def study_counts():
    studies = json.loads((ROOT / "studies.json").read_text("utf-8"))
    checked(studies == embedded("facts"), "embedded study counts")
    checked([s["model"] for s in studies] == ["V25", "Reserve", "Tail"], "order")
    pooled, denominators = {}, {}
    for name, s in zip(("main", "extra", "last"), studies):
        first, second, joined = s["groups"]
        checked(first.keys() == second.keys() == joined.keys(), "columns")
        for rule in joined:
            checked({k: n + second[rule][k] for k, n in first[rule].items()}
                    == joined[rule], (name, rule))
        pooled[name] = joined
        for wave, group in enumerate((first, second), start=s["first"]):
            h, v, current = group["host"], group["value"], group["live"]
            denominators[wave] = h["n"]
            for rule, c in group.items():
                checked(all(type(x) is int and x >= 0 for x in c.values()), rule)
                checked(all(c[k] == h[k] for k in ("R", "S", "n", "eligible")), rule)
                checked(c["R"] + c["S"] == c["n"], rule)
                checked(c["X"] <= c["R"] and c["Y"] + c["U"] <= c["S"], rule)
                checked(c["hit"] == c["X"] + c["Y"], rule)
                checked(c["k"] == c["harm"] + c["help"] + c["wasted"], rule)
                checked(c["hit"] - h["hit"] == c["help"] - c["harm"], rule)
                checked(c["three"] - h["three"] == c["gain3"] - c["harm3"], rule)
                checked(c["three"] <= min(c["hit"], c["eligible"]), rule)
                if rule.endswith(("K", "D")) or rule == "sites":
                    checked(c["k"] == v["k"], rule)
            print(f'{wave} {s["model"]:7}  n={h["n"]:6}  '
                  f'reuse={current["X"]/current["R"]:.4%}  '
                  f'false={current["U"]/current["S"]:.4%}  '
                  f'heads={current["hit"]-h["hit"]:+d}  '
                  f'triples={current["three"]-h["three"]:+d}')
        passes = ok(first) and ok(second) and all(
            a["X"][0] >= 0.90 and a["U"][1] < 0.02
            for a in s["intervals"].values())
        checked(passes == s["stable"] and not passes, name)
    checked(sum(denominators.values()) == 360802, "cross-document count")
    a = pooled["main"]
    checked([a[v]["hit"] - a["value"]["hit"] for v in ("K", "D", "sites")]
            == [-2292, 571, 28], "intervention sites")
    diffs = {k: sum(g["UtilityK"][k] - g["value"][k] for g in pooled.values())
             for k in ("hit", "three", "harm", "U")}
    checked(diffs == dict(hit=1634, three=834, harm=-649, U=-541), "pooled K")
    checked(sum(g["value"]["k"] for g in pooled.values()) == 15976, "K")
    print("Utility - Value, K=15976", diffs)
    return pooled, denominators


def comparisons(pooled):
    data = embedded("tests")
    archive = data["contrasts"]
    rows = table("effects.csv")
    checked(len(rows) == len(archive) == 270 and data["repetitions"] == 12000, "size")
    denom = {"X": "R", "U": "S", "hit": "n", "harm": "n", "three": "eligible"}
    expected = {(s, frozenset(pair), m, k) for s in pooled
                for pair in combinations(["V25", "Utility", "Strict", "Value"], 2)
                for m in ("live", "ValueK", "ValueD") for k in denom}
    worst = []
    for row in rows:
        s, ab, m, k = [row[j] for j in ("study", "pair", "allocation", "metric")]
        g = pooled[s]
        pair = ab.split("-")
        expected.remove((s, frozenset(pair), m, k))
        a, b = [g["value" if j == "Value" else j + (m[-1] if m != "live" else "")]
                for j in pair]
        n = a[denom[k]]
        delta = a[k] - b[k]
        q = archive[f"{s}/{ab}/{m}_{k}"]
        checked(n == b[denom[k]] and delta == int(row["delta_count"]) == q["count"], ab)
        same(100 * delta / n, row["delta_percentage_points"])
        same(delta / n, q["effect"])
        sign = -1 if k in ("U", "harm") else 1
        good = True
        for axis in ("block", "spell"):
            lo, hi = q[axis + "s"]
            checked(lo <= hi, ab)
            same(100 * lo, row[axis + "_low_pp"])
            same(100 * hi, row[axis + "_high_pp"])
            same(q["p_" + axis + "s"], row["p_" + axis])
            good &= min(sign * lo, sign * hi) > 0
        worst.append((max(float(row["p_block"]), float(row["p_spell"])), row, q, good))
    checked(not expected, "missing pair")
    prev = 0
    for i, (p, row, q, good) in enumerate(sorted(worst, key=lambda t: t[0])):
        checked(0 < p <= 1, p)
        prev = max(prev, min(1, (len(worst) - i) * p))
        same(prev, row["holm_270"])
        same(prev, q["holm"])
        checked((good and prev < .05) == q["pass"] == bool(int(row["favorable_and_supported"])),
                "classification")
    print("270 paired contrasts and Holm adjustments checked")


def display(denominators):
    rows = table("third.csv")
    for group in ("all", "visible"):
        seen, counts = set(), Counter()
        for row in rows:
            if row["scope"] != group:
                continue
            n = int(row["wave"])
            checked(n not in seen, n)
            seen.add(n)
            a = {k: int(v) for k, v in row.items() if k not in ("scope", "wave")}
            checked(a["new3"] - a["old3"] == a["gain"] - a["loss"], n)
            checked(a["gain"] + a["loss"] <= a["change"] <= a["n"], n)
            checked(a["n"] == denominators[n] if group == "all" else a["n"] <= denominators[n], n)
            counts.update(a)
        checked(seen == set(denominators), group)
        net = counts["gain"] - counts["loss"]
        print(f'{group}: net={net}, queries={counts["n"]}, per 1000={1000*net/counts["n"]:.3f}')
        checked((counts["n"], counts["change"], counts["gain"], counts["loss"])
                == ((360802, 851, 829, 2) if group == "all" else (357355, 731, 711, 2)), group)
    checked(len(rows) == 12, "scope")


if __name__ == "__main__":
    groups, counts = study_counts()
    comparisons(groups)
    display(counts)
    print("OK. Aggregate arithmetic only. No raw-data replay or new bootstrap draws.")
