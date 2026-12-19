#!/usr/bin/env python3
"""Summarize independent HouseRunner Survival lab trials using only Python 3.

    python3 tools/survival_report.py docs/trials.csv > docs/results.md

Multiple input files must use the same build and tuning. Use one report per
revision. Repeated seeds across cohorts can be useful for matched comparisons.
"""
import argparse
import bisect
import csv
import math
from collections import Counter, defaultdict
from functools import lru_cache
from itertools import groupby
from pathlib import Path


PHASES = ("day", "afternoon", "night")
STANDARD = (300, 180, 120)
PLACES = ("Living room", "Coffee table", "Sofa passage", "Plant cart", "Work desk",
          "TV console", "Espresso bar", "Kitchen", "Pantry")
TARGETS = {"Easy": (3, 8), "Medium": (1, 2.5), "Hard": (0.4, 1.2)}
TEXT = {"difficulty", "hero", "class", "profile", "killer"}
COLUMNS = """difficulty seed hero class profile traits_enabled day_s afternoon_s night_s
limit_s seconds died kills damage day_damage afternoon_damage night_damage healing
trait_healing prevented trait_s guard_s max_guard_s flight_s max_flight_s flights
taps charged secondaries ultimates ult_kills max_chain traits hunts attacks hits
dispatches quiet_s scares killer""".split()


def read_rows(source):
    reader = csv.DictReader(source)
    fields = reader.fieldnames or []
    missing = set(COLUMNS) - set(fields)
    if missing:
        raise ValueError("missing columns " + ", ".join(sorted(missing)))
    if len(fields) != len(set(fields)):
        raise ValueError("duplicate CSV column")
    for row in reader:
        try:
            if None in row or None in row.values():
                raise ValueError("unexpected number of fields")
            for name in COLUMNS:
                value = row[name].strip()
                if name in TEXT:
                    if not value and name != "killer":
                        raise ValueError("missing " + name)
                    row[name] = value
                else:
                    value = float(value)
                    if not math.isfinite(value) or value < 0:
                        raise ValueError("invalid " + name)
                    row[name] = value
            if row["difficulty"] not in TARGETS:
                raise ValueError("unknown difficulty")
            for name in ("died", "traits_enabled"):
                if row[name] not in (0, 1):
                    raise ValueError(name + " must be 0 or 1")
            if "spawn" in row:
                row["spawn"] = int(row["spawn"])
                if not 1 <= row["spawn"] <= len(PLACES):
                    raise ValueError("unknown spawn")
            if not row["seed"].is_integer():
                raise ValueError("expected integer seed")
            schedule = tuple(row[p + "_s"] for p in PHASES)
            if not all(x.is_integer() and x > 0 for x in schedule):
                raise ValueError("invalid phase length")
            row["schedule"] = tuple(map(int, schedule))
            t, cap = row["seconds"], row["limit_s"]
            if not 0 < t <= cap + 0.01:
                raise ValueError("elapsed time outside run limit")
            if not row["died"] and abs(cap - t) > 0.01:
                raise ValueError("incomplete trial stopped before its cap")
            if not row["died"]:
                row["seconds"] = cap
            yield row
        except ValueError as exc:
            raise ValueError(f"line {reader.line_num}, {exc}") from exc


class Curve:
    """Right-continuous product-limit estimate. At ties deaths precede censoring."""

    def __init__(self, rows):
        self.times = [0.0]
        self.survival = [1.0]
        self.area = [0.0]
        self.median = None
        at_risk = len(rows)
        observations = sorted((r["seconds"], r["died"]) for r in rows)
        for t, group in groupby(observations, key=lambda pair: pair[0]):
            outcomes = [event for _, event in group]
            deaths = sum(outcomes)
            previous = self.survival[-1]
            self.area.append(self.area[-1] + (t - self.times[-1]) * previous)
            s = previous * ((at_risk - deaths) / at_risk)
            self.times.append(t)
            self.survival.append(s)
            if self.median is None and s <= 0.5 + 1e-12:
                self.median = t
            at_risk -= len(outcomes)

    def at(self, t):
        if t > self.times[-1] and self.survival[-1] > 0:
            return None
        return self.survival[bisect.bisect_right(self.times, t) - 1]

    def rmst(self, horizon):
        """Integral of estimated survival through a prespecified common horizon."""
        if self.at(horizon) is None:
            raise ValueError("insufficient follow-up for the requested horizon")
        i = bisect.bisect_right(self.times, horizon) - 1
        return self.area[i] + (horizon - self.times[i]) * self.survival[i]


@lru_cache(maxsize=None)
def median_rank(n):
    """Largest k with P(Binomial(n, 1/2) < k) <= .025 using integer math."""
    mass, tail, k = 1, 0, 0
    threshold = (1 << n) // 40
    while tail + mass <= threshold:
        tail += mass
        mass = mass * (n - k) // (k + 1)
        k += 1
    return k


def median_interval(rows):
    # For complete data the endpoints are X_(k) and X_(n-k+1). Substituting
    # the censor times for the lower end and infinity for the upper end can
    # only widen that distribution-free interval, including with mixed caps.
    if len({r["seed"] for r in rows}) != len(rows):
        return None
    k = median_rank(len(rows))
    if not k:
        return None
    lower = sorted(r["seconds"] for r in rows)[k - 1]
    upper = sorted(r["seconds"] if r["died"] else math.inf for r in rows)[-k]
    return lower, upper


def survival_bounds(rows, t):
    """Wilson score bounds when every trial's landmark outcome is observed."""
    n = len(rows)
    if len({r["seed"] for r in rows}) < n:
        return None
    if any(r["seconds"] < t and not r["died"] for r in rows):
        return None
    survived = sum(not r["died"] or r["seconds"] > t for r in rows)
    p = survived / n
    z = 1.959963984540054
    center = (survived + z*z / 2) / (n + z*z)
    half = z * math.sqrt(n*p*(1-p) + z*z / 4) / (n + z*z)
    return max(0, center - half), min(1, center + half)


def exposure(seconds, schedule):
    """Observed seconds by phase including the last partially completed cycle."""
    days, remainder = divmod(seconds, sum(schedule))
    times = []
    for length in schedule:
        times.append(days * length + min(length, remainder))
        remainder = max(0, remainder - length)
    return times


def phase_stats(rows):
    by_phase = zip(*(exposure(r["seconds"], r["schedule"]) for r in rows))
    minutes = [sum(samples) / 60 for samples in by_phase]
    damage = [sum(r[p + "_damage"] for r in rows) for p in PHASES]
    rates = [d / m if m else None for d, m in zip(damage, minutes)]
    return minutes, rates


def pct(x):
    return "—" if x is None else f"{100*x:.1f}%"


def num(x):
    return "—" if x is None else f"{x:.2f}"


def count(n, noun, plural=None):
    return f"{n:,} {noun if n == 1 else (plural or noun + 's')}"


def median_days(curve, cycle):
    return "Not reached" if curve.median is None else num(curve.median / cycle)


def table(out, labels, data):
    def line(values):
        return "| " + " | ".join(str(v).replace("|", r"\|") for v in values) + " |"
    out.extend([line(labels), line(["---"] + ["---:"] * (len(labels) - 1))])
    out.extend(line(row) for row in data)
    out.append("")


def report(rows, heroes=False):
    groups = defaultdict(list)
    seen = set()
    for r in rows:
        group = (r["profile"], bool(r["traits_enabled"]), r["schedule"],
                 r.get("spawn", 0), r["difficulty"])
        key = (group, r["hero"], int(r["seed"]))
        if key in seen:
            raise ValueError(f"duplicate trial for {r['hero']} at seed {int(r['seed'])} in {group}")
        seen.add(key)
        groups[group].append(r)
    if not groups:
        raise ValueError("no trials")
    out = ["# HouseRunner Survival trials", "",
           f"{count(len(seen), 'simulated run')} across {count(len(groups), 'cohort')}. "
           "Cohorts separate difficulty, bot policy, trait setting, lighting schedule and spawn.", "",
           "Each heading lists day, afternoon and night lengths in minutes and seconds. "
           "A day is one complete cycle. Runs still alive at their cap are right-censored. "
           "The Kaplan–Meier median is the first time estimated survival reaches 50% or less. "
           "A dash indicates an unavailable estimate.", "",
           "The 95% median bounds use binomial order statistics assuming independent samples "
           "from the tested mix. Censored lifetimes count at their observed time for the lower "
           "bound and at infinity for the upper bound. Bounds are omitted below six trials "
           "or when heroes share seeds in one cohort. First-dawn survival uses 95% Wilson "
           "bounds when all outcomes at dawn are known and seeds are unique.", "",
           "Restricted mean survival time (RMST) averages time alive through the shortest cap "
           "in each cohort. Compare RMST only at equal horizons. Small groups are exploratory.", ""]
    for key in sorted(groups, key=lambda k: (k[:-1], list(TARGETS).index(k[-1]))):
        profile, traits_on, schedule, spawn, level = key
        subset = groups[key]
        cycle = sum(schedule)
        n = len(subset)
        cap = min(r["limit_s"] for r in subset)
        deaths = int(sum(r["died"] for r in subset))
        curve = Curve(subset)
        interval = median_interval(subset)
        ci = "—"
        if interval:
            low, high = interval
            ci = f"{num(low / cycle)} to " + (num(high / cycle) if math.isfinite(high) else "unbounded")
        schedule_text = " / ".join(f"{s//60:02}:{s%60:02}" for s in schedule)
        enabled = "on" if traits_on else "off"
        seeds = len({r["seed"] for r in subset})
        hero_count = len({r["hero"] for r in subset})
        location = f" · {PLACES[spawn-1]}" if spawn else " · unspecified spawn"
        out.extend([f"## {level} · {profile} · traits {enabled} · {schedule_text}{location}", "",
                    f"{count(n, 'run')}, {count(seeds, 'seed')}, {count(hero_count, 'hero', 'heroes')}. "
                    f"{count(deaths, 'death')} and {count(n - deaths, 'capped run')}.", ""])
        if profile == "ordinary" and traits_on and schedule == STANDARD and spawn in (0, 2):
            lo, hi = TARGETS[level]
            out.extend([f"The design target is {lo}–{hi} days. Estimated survival at these "
                        f"boundaries is {pct(curve.at(lo*cycle))} and {pct(curve.at(hi*cycle))}.", ""])
        cautions = []
        if n < 30:
            cautions.append("Fewer than 30 trials leave considerable sampling uncertainty.")
        if seeds < n:
            cautions.append("Shared seeds reduce the number of independent observations.")
        if curve.median is None:
            cautions.append("Follow-up ended before the estimated median. The capped runs give lower bounds on lifetime.")
        elif math.isclose(curve.survival[-1], 0.5):
            cautions.append("The curve ends at exactly 50% survival. The upper half of the run lengths remains unresolved.")
        elif n - deaths >= 0.25 * n:
            cautions.append("At least one quarter of runs reached their cap. Tail estimates are uncertain.")
        if cautions:
            out.extend([" ".join(cautions), ""])
        table(out, ["Median days", "95% bounds", f"RMST through {num(cap/cycle)} days",
                    "Death by 1 min", "Death by 3 min", "Survive first dawn"],
              [[median_days(curve, cycle), ci, num(curve.rmst(cap)/cycle) + " days",
                *(pct(1 - curve.at(t) if curve.at(t) is not None else None) for t in (60, 180)),
                pct(curve.at(cycle))]])
        dawn = curve.at(cycle)
        window = min(120, schedule[0])
        after = curve.at(cycle + window)
        bounds = survival_bounds(subset, cycle)
        if bounds:
            out.extend([f"First-dawn survival has a 95% interval of {pct(bounds[0])} to {pct(bounds[1])}.", ""])
        if dawn and after is not None:
            out.extend([f"Among runs reaching the first dawn, estimated mortality in the following "
                        f"{window} seconds was **{pct(1 - after / dawn)}**.", ""])
        killers = Counter(r["killer"] for r in subset if r["died"] and r["killer"])
        if killers:
            common = ", ".join(f"{name} ({n})" for name, n in killers.most_common(3))
            out.extend([f"Most frequent final attackers included {common}.", ""])
        minutes, rates = phase_stats(subset)
        ratio = rates[2] / rates[0] if rates[0] and rates[2] is not None else None
        table(out, ["Phase", "Observed minutes", "HP lost per minute"],
              [(p.title(), num(m), num(rate)) for p, m, rate in zip(PHASES, minutes, rates)])
        total = {k: sum(r[k] for r in subset) for k in COLUMNS if k not in TEXT}
        elapsed = total["seconds"] / 60
        x_kills = total["ult_kills"] / total["ultimates"] if total["ultimates"] else None
        table(out, ["Night / day damage rate", "Kills/min", "Healing/min", "Trait healing/min",
                    "Kills per ultimate", "Longest chain", "Longest quiet gap"],
              [[num(ratio), num(total["kills"]/elapsed), num(total["healing"]/elapsed),
                num(total["trait_healing"]/elapsed), num(x_kills),
                int(max(r["max_chain"] for r in subset)), f"{max(r['quiet_s'] for r in subset):.1f} s"]])
        table(out, ["Dispatches", "Hunts", "Strikes", "Hits", "Scares", "Longest guard", "Longest flight"],
              [[*(int(total[k]) for k in ("dispatches", "hunts", "attacks", "hits", "scares")),
                *(f"{max(r[k] for r in subset):.1f} s" for k in ("max_guard_s", "max_flight_s"))]])
        for field in (("class", "hero") if heroes else ("class",)):
            breakdown = []
            for name, members in groupby(sorted(subset, key=lambda r: r[field]), key=lambda r: r[field]):
                sample = list(members)
                group_curve = Curve(sample)
                duration = sum(r["seconds"] for r in sample)
                breakdown.append([name, len(sample), int(sum(r["died"] for r in sample)),
                                  median_days(group_curve, cycle), num(group_curve.rmst(cap)/cycle),
                                  *(pct(sum(r[k] for r in sample)/duration)
                                    for k in ("trait_s", "guard_s", "flight_s"))])
            table(out, [field.title(), "Runs", "Deaths", "Median days", "RMST days",
                        "Trait active", "Guarded", "In flight"], breakdown)
    return "\n".join(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("files", type=Path, nargs="+", help="trial CSV files from one build")
    parser.add_argument("--heroes", action="store_true", help="include individual hero summaries")
    args = parser.parse_args()
    rows = []
    try:
        for path in args.files:
            with path.open(encoding="utf-8-sig", newline="") as source:
                rows.extend(read_rows(source))
        print(report(rows, args.heroes))
    except (OSError, ValueError, csv.Error) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
