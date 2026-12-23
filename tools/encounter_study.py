#!/usr/bin/env python3
"""Compare ordinary Survival trials on matching heroes, seeds and schedules.

From the game root after building HouseRunner, run either command on one line.

    python3 -B tools/encounter_study.py --baseline docs/lab --current docs/encounters
        --html docs/Director-study.html
    python3 -B tools/encounter_study.py --baseline docs/lab --current Build/Ubuntu/new-trials
        --simulate 33 --jobs 4 --html Build/Ubuntu/study.html

Each directory contains easy.csv, medium.csv and hard.csv. Select a subset with
--tiers medium hard. Omitting --simulate only reads existing trials. Simulation
uses the release seed order and refuses to replace any existing trial file.
"""
import argparse
import csv
from html import escape
import math
import os
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile

from survival_report import Curve, STANDARD, TARGETS, median_days, num, pct, read_rows

FIRST, STEP, ROSTER = 83003, 7919, 33
LIMITS = {"Easy": 6000, "Medium": 2400, "Hard": 1800}
COUNTS = ("remote_calls", "remote_orders", "unsensed_calls", "routes", "replans", "reroutes")
TIMES = ("relief_s", "searches_s", "contact_s", "long_gap_s")
EXTRA = COUNTS + TIMES + ("peak_menace",)
SAMPLES = (ROSTER, 2*ROSTER, 3*ROSTER)
CYCLE = sum(STANDARD)
ROOT = Path(__file__).resolve().parents[1]


def seed(i):
    return FIRST + i*STEP


def validate(row, tier, current):
    if (row["difficulty"] != tier or row["profile"] != "ordinary" or not row["traits_enabled"]
            or row.get("spawn") != 2 or row["schedule"] != STANDARD):
        raise ValueError("expected ordinary, traits on, coffee table, preset clock and matching difficulty")
    if row["limit_s"] != LIMITS[tier]:
        raise ValueError(f"expected {LIMITS[tier]} s cap. Whole-run gaps cannot be truncated retrospectively")
    # Baseline counted quiet time with a float accumulator. A full 72,000-tick
    # cycle could show 600.19745 s. Keep the measurement within its window.
    if row["quiet_s"] > min(CYCLE, row["seconds"]) + .25:
        raise ValueError("within-day quiet time exceeds observation window")
    row["quiet_s"] = min(CYCLE, row["seconds"], row["quiet_s"])
    for key in ("hunts", "attacks", "hits", "kills", "dispatches"):
        if not row[key].is_integer():
            raise ValueError("expected a count for " + key)
    if not current:
        if any(key in row for key in EXTRA):
            raise ValueError("baseline must be the historical baseline export")
        return
    for name in EXTRA:
        if name not in row:
            raise ValueError("missing Director column " + name)
        value = float(row[name])
        if not math.isfinite(value) or value < 0 or (name in COUNTS and not value.is_integer()):
            raise ValueError("invalid " + name)
        row[name] = value
    if row["unsensed_calls"] > row["remote_calls"] or row["remote_orders"] < row["remote_calls"]:
        raise ValueError("inconsistent assignment counts")
    if row["peak_menace"] > 100:
        raise ValueError("menace above 100")
    for k in TIMES:
        if row[k] > row["seconds"] + .01:
            raise ValueError("measured time exceeds observation window")
        row[k] = min(row[k], row["seconds"])


def load(path, tier, current):
    data = {}
    with path.open(encoding="utf-8-sig", newline="") as f:
        try:
            for row in read_rows(f):
                key = int(row["seed"])
                if key in data:
                    raise ValueError(f"duplicate seed {key}")
                validate(row, tier, current)
                data[key] = row
        except ValueError as err:
            raise ValueError(f"{path}, trial {len(data)+1} · {err}") from err
    n = len(data)
    if n not in (SAMPLES if current else (3*ROSTER,)):
        raise ValueError(f"{path} · expected " + ("33, 66 or 99 trials" if current else "99 historical trials"))
    if set(data) != {seed(i) for i in range(n)}:
        raise ValueError(f"{path} · unexpected seed sequence")
    rows = [data[seed(i)] for i in range(n)]
    if len({r["hero"] for r in rows[:ROSTER]}) != ROSTER:
        raise ValueError(f"{path} · duplicate hero in the first roster pass")
    for i, row in enumerate(rows):
        if (row["hero"], row["class"]) != (rows[i%ROSTER]["hero"], rows[i%ROSTER]["class"]):
            raise ValueError(f"{path} · inconsistent hero order at index {i}")
    return rows


def pair(baseline, current, tier):
    filename = tier.lower()+".csv"
    new = load(current/filename, tier, True)
    old = load(baseline/filename, tier, False)[:len(new)]
    for a, b in zip(old, new):
        if (a["hero"], a["class"]) != (b["hero"], b["class"]):
            raise ValueError(f'{tier} · hero or class mismatch for seed {int(a["seed"])}')
    return old, new


def simulate(current, tiers, runs, jobs):
    current.mkdir(parents=True, exist_ok=True)
    files = [current/(t.lower()+".csv") for t in tiers]
    if any(p.exists() for p in files):
        raise ValueError("choose an empty output directory for --simulate")
    with tempfile.TemporaryDirectory(dir=current) as work:
        for tier, path in zip(tiers, files):
            command = [str(ROOT/"Build/Ubuntu/HouseRunner"), "--balance", tier.lower(), "--profile", "ordinary",
                       "--runs", str(runs), "--jobs", str(jobs), "--seed", str(FIRST), "--stride",
                       str(STEP), "--minutes", str(LIMITS[tier]//60), "--travel", "2", "--cycle",
                       ",".join(map(str, STANDARD))]
            print(f"Running {runs} {tier} trials", file=sys.stderr)
            temporary = Path(work)/path.name
            with temporary.open("wb") as f:
                subprocess.run(command, cwd=ROOT, check=True, stdout=f)
            load(temporary, tier, True)
        for path in files:
            os.link(Path(work)/path.name, path)  # Exclusive create even if a second study starts


def total(rows, key):
    return sum(r[key] for r in rows)


def rate(rows, key):
    return 60 * total(rows, key) / total(rows, "seconds")


def gaps(rows):
    return sorted(r["quiet_s"] for r in rows)


def threshold(rows, seconds):
    return sum(r["quiet_s"] >= seconds for r in rows)


def shifts(old, new, seconds):
    """Neither count includes pairs where both saw the same outcome."""
    fewer = sum(a["quiet_s"] >= seconds > b["quiet_s"] for a, b in zip(old, new))
    more = sum(a["quiet_s"] < seconds <= b["quiet_s"] for a, b in zip(old, new))
    return fewer, more


def table(headers, rows, caption):
    def line(cells, tag):
        return "<tr>" + "".join(f"<{tag}>{escape(str(v))}</{tag}>" for v in cells) + "</tr>"
    return (f'<div class="wrap" tabindex="0"><table aria-label="{escape(caption)}"><thead>' +
            line(headers, "th") + "</thead><tbody>" + "".join(line(r, "td") for r in rows) +
            "</tbody></table></div>")


def chart(tier, old, new):
    """Empirical share of sessions with a quiet stretch at least x minutes long."""
    n = len(new)
    svg = [f'<svg viewBox="0 0 330 175" role="img" aria-label="{tier}, frequency of quiet stretches by duration">']
    for p in (0, .5, 1):
        y = 140 - p*122
        svg.append(f'<path d="M38 {y}H318" class="grid"/><text x="32" y="{y+4}" text-anchor="end">{p:.0%}</text>')
    for minutes in (0, 2, 4, 6, 8, 10):
        svg.append(f'<text x="{38+28*minutes}" y="161" text-anchor="middle">{minutes}m</text>')
    for rows, cls in [(old, "before"), (new, "after")]:
        values = gaps(rows)
        path = "M38 18"
        for i, t in enumerate(values, 1):
            x = 38+280*t/CYCLE
            path += f"H{x:.2f}"
            if t < CYCLE:
                path += f"V{18+122*i/n:.2f}"
        svg.append(f'<path class="{cls}" d="{path}H318" data-gaps="{",".join(map(str, values))}"/>')
    svg.append('<path class="marker" d="M122 13V144"/></svg>')
    return (f'<article><div class="between"><h3>{tier}</h3><span>{n} pairs</span></div>' +
            f'<div class="values"><b>{threshold(old, 180)} / {n}</b> <span>→</span> ' +
            f'<b>{threshold(new, 180)} / {n}</b></div>' + "".join(svg) + "</article>")


def survival(tier, build, rows):
    km = Curve(rows)
    low, high = TARGETS[tier]
    return (tier, build, len(rows), pct(km.at(CYCLE)), f'{low}–{high}', median_days(km, CYCLE),
            num(km.rmst(1800)/60), sum(not r["died"] for r in rows), LIMITS[tier]//60)


def navigation(tier, rows):
    calls = total(rows, "remote_calls")
    unknown = pct(total(rows, "unsensed_calls")/calls) if calls else "—"
    return (tier, num(rate(rows, "remote_calls")), unknown, num(rate(rows, "remote_orders")),
            num(rate(rows, "routes")), num(rate(rows, "replans")), num(rate(rows, "reroutes")))


def activity(tier, rows):
    seconds = total(rows, "seconds")
    return (tier, *(pct(total(rows, k)/seconds) for k in ("searches_s", "contact_s", "relief_s")),
            num(statistics.median(r["peak_menace"] for r in rows)),
            f'{statistics.median(r["long_gap_s"] for r in rows):.1f} s',
            f'{max(r["long_gap_s"] for r in rows):.1f} s')


def observations(tier, build, rows):
    values = gaps(rows)
    return (tier, build, f'{statistics.median(values):.1f}', f'{values[math.ceil(.9*len(rows))-1]:.1f}',
            f'{values[-1]:.1f}', *(f'{threshold(rows, t)} / {len(rows)}' for t in (120, 180)))


def outcomes(tier, old, new):
    comparable = [(a, b) for a, b in zip(old, new) if min(a["seconds"], b["seconds"]) >= 180]
    n = len(comparable)
    lost, added = shifts(old, new, 180)
    share = [f'{threshold(group, 180)} / {n}' for group in zip(*comparable)] if n else ["—", "—"]
    return tier, lost, added, len(old)-lost-added, n, *share


def matched(tier, old, new):
    """All planned caps cover 30 min. Whole-run gap comparisons require equal follow-up."""
    lost = gained = 0
    time_change = 0
    full = []
    for a, b in zip(old, new):
        t, u = a["seconds"], b["seconds"]
        lost += t > CYCLE >= u
        gained += u > CYCLE >= t
        time_change += min(u, 1800) - min(t, 1800)
        if not a["died"] and not b["died"]:
            full.append((a, b))
    n = len(full)
    gaps_at_cap = [f'{threshold(group, 180)} / {n}' for group in zip(*full)] if n else ["—", "—"]
    return tier, lost, gained, f"{time_change/(60*len(old)):+.2f}", n, *gaps_at_cap


def combat(tier, build, rows):
    return (tier, build, f'{total(rows, "seconds")/60:,.1f}',
            *(num(rate(rows, k)) for k in ("hunts", "attacks", "hits", "damage", "kills")))


def cases(cohorts):
    if "Medium" not in cohorts:
        return ""
    old, new = cohorts["Medium"]
    rows = []
    for index in (27, 31):
        for label, sample in (("Baseline", old), ("Director", new)):
            r = sample[index]
            rows.append((r["hero"], int(r["seed"]), label, num(r["seconds"]/60),
                         "Died" if r["died"] else "Capped", f'{r["quiet_s"]:.1f} s',
                         int(r["hunts"]), int(r["attacks"]), int(r["hits"])))
    return ('<h2>Two Medium runs that exposed the problem</h2>'
            '<p>Hollow and Taiga each went a full cycle without close contact in the baseline. '
            'Compare elapsed time alongside each gap. A run ending early has fewer chances for a long lull. '
            'Matching the initial conditions does not force the bots to follow the same path.</p>' +
            table(("Hero", "Seed", "Build", "Minutes", "Outcome", "Longest gap", "Chases", "Strikes", "Hits"),
                  rows, "Selected replays"))



def first_day(folder, cohorts):
    """Optional independent 600 s replays, paired to full-run identities."""
    if "Medium" not in cohorts:
        return ""
    paths = [folder/f"first-day-{v}.csv" for v in ("baseline", "release")]
    if not any(path.exists() for path in paths):
        return ""
    sets = []
    for path, full in zip(paths, cohorts["Medium"]):
        with path.open(encoding="utf-8-sig", newline="") as f:
            rows = list(read_rows(f))
        if len(rows) != len(full):
            raise ValueError(f"{path} · expected a complete first-day sample")
        rows.sort(key=lambda r: r["seed"])
        for short, entire in zip(rows, full):
            fields = ("seed", "difficulty", "hero", "class", "profile", "traits_enabled", "spawn", "schedule")
            if (short["limit_s"] != CYCLE or short["quiet_s"] > CYCLE + .25 or
                    any(short[key] != entire[key] for key in fields) or
                    abs(short["seconds"] - min(CYCLE, entire["seconds"])) > .01):
                raise ValueError(f"{path} · first-day run does not match the full run for seed {int(entire['seed'])}")
            short["quiet_s"] = min(CYCLE, short["quiet_s"])
        sets.append(rows)
    kept = [(a, b) for a, b in zip(*sets) if not a["died"] and not b["died"]]
    if not kept:
        return ""
    values = []
    for label, rows in zip(("Baseline", "Director"), zip(*kept)):
        values.append((label, len(rows), f'{statistics.median(gaps(rows)):.1f} s',
                       threshold(rows, 120), threshold(rows, 180),
                       *(num(total(rows, key)/len(rows)) for key in ("hunts", "attacks", "hits"))))
    return ('<h2>One full day on Medium</h2>'
            '<p>For each build we repeated the Medium runs with a ten-minute cap. '
            'This comparison keeps only pairs that survived all 600 seconds in both builds. '
            'Everyone had equally long to encounter a threat. These survivors are a selected subset. '
            'Combat columns show averages per run.</p>' +
            table(("Build", "Pairs", "Median longest gap", "≥ 120 s", "≥ 180 s", "Chases", "Strikes", "Hits"),
                  values, "Equal playtime during the first day"))


def render(cohorts, first=""):
    def builds():
        for tier, (old, new) in cohorts.items():
            yield tier, "Baseline", old
            yield tier, "Director", new
    comparisons = [(tier, old, new) for tier, (old, new) in cohorts.items()]
    fields = {
        "count": str(sum(len(new) for _, _, new in comparisons)),
        "charts": "".join(chart(*c) for c in comparisons),
        "gaps": table(("Tier", "Build", "Median · s", "90th · s", "Max · s", "≥ 120 s", "≥ 180 s"),
                      (observations(*b) for b in builds()), "Within-day quiet time"),
        "shifts": table(("Tier", "Baseline only", "Director only", "Unchanged", "Both ≥ 180 s", "Baseline gaps", "Director gaps"),
                        (outcomes(*c) for c in comparisons), "Matched changes for three-minute lulls"),
        "survival": table(("Tier", "Build", "Runs", "First dawn", "Goal · days", "Median days", "Mean min to 30", "Capped", "Limit · min"),
                          (survival(*b) for b in builds()), "Survival by difficulty and build"),
        "matched": table(("Tier", "Dawn lost", "Dawn gained", "Δ min to 30", "Both capped", "Baseline gaps", "Director gaps"),
                         (matched(*c) for c in comparisons), "Paired survival and equal exposure"),
        "combat": table(("Tier", "Build", "Minutes", "Chases", "Strikes", "Hits", "HP lost", "Kills"),
                        (combat(*b) for b in builds()), "Combat per minute"),
        "nav": table(("Tier", "Calls", "No detection", "Orders", "Plans", "Replans", "Reassignments"),
                     (navigation(t, new) for t, _, new in comparisons), "Director and navigation events per minute"),
        "activity": table(("Tier", "Searching", "Contact", "Relief", "Peak menace", "Median gap", "Worst gap"),
                          (activity(t, new) for t, _, new in comparisons), "Time allocation and cross-dawn gaps"),
        "cases": cases(cohorts),
        "first": first,
    }
    html = Path(__file__).with_suffix(".html.in").read_text(encoding="utf-8")
    for k, v in fields.items():
        html = html.replace("@@"+k+"@@", v)
    return html


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--baseline", type=Path, default=ROOT/"docs/lab")
    parser.add_argument("--current", type=Path, required=True)
    parser.add_argument("--html", type=Path, required=True)
    parser.add_argument("--tiers", choices=list(LIMITS), type=str.title, nargs="+", default=list(LIMITS))
    parser.add_argument("--simulate", choices=SAMPLES, type=int)
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    if args.html.suffix.lower() != ".html":
        parser.error("choose an .html output path")
    if len(set(args.tiers)) != len(args.tiers):
        parser.error("each tier can only appear once")
    if not 1 <= args.jobs <= 32:
        parser.error("--jobs must be between 1 and 32")
    try:
        if args.simulate:
            for tier in args.tiers:
                load(args.baseline/(tier.lower()+".csv"), tier, False)
            simulate(args.current, args.tiers, args.simulate, args.jobs)
        cohorts = {t: pair(args.baseline, args.current, t) for t in args.tiers}
        html = render(cohorts, first_day(args.current, cohorts))
        args.html.parent.mkdir(parents=True, exist_ok=True)
        args.html.write_text(html, encoding="utf-8")
    except (OSError, ValueError, csv.Error, subprocess.CalledProcessError) as exc:
        parser.error(str(exc))
    for tier, (old, new) in cohorts.items():
        print(f"{tier} · {len(new)} pairs · baseline → Director")
        for k in (120, 180):
            print(f"  Runs with gaps ≥ {k} s    {threshold(old, k)} → {threshold(new, k)}")
        print("  Median survival in days   " + " → ".join(median_days(Curve(r), CYCLE) for r in (old, new)))
        print("  First dawn                " + " → ".join(pct(Curve(r).at(CYCLE)) for r in (old, new)))


if __name__ == "__main__":
    main()
