#!/usr/bin/env python3
"""Run with python3 -B tests/encounter_study_test.py from the game root."""
import csv
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
import encounter_study as study
from survival_report import COLUMNS


def trial(i, tier="Medium", current=False):
    row = dict.fromkeys(COLUMNS, 0)
    cap = study.LIMITS[tier]
    row.update(difficulty=tier, profile="ordinary", traits_enabled=1, hero=f"Hero {i%33}",
               seed=study.seed(i), spawn=2, day_s=300, afternoon_s=180, night_s=120,
               seconds=cap, limit_s=cap, quiet_s=180, killer="")
    row["class"] = "Robot"
    if current:
        row.update(dict.fromkeys(study.EXTRA, 0))
        row.update(contact_s=120, long_gap_s=325, searches_s=250, peak_menace=93,
                   remote_calls=12, remote_orders=15, unsensed_calls=3)
    return row


def write(path, rows):
    with path.open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


class Study(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.now = self.root/"new"
        self.now.mkdir()
        self.current = self.now/"medium.csv"
        self.baseline = self.root/"medium.csv"
        write(self.baseline, [trial(i) for i in reversed(range(99))])

    def test_full_roster_passes_and_reordered_files(self):
        for n in (33, 66, 99):
            write(self.current, [trial(i, current=True) for i in reversed(range(n))])
            old, new = study.pair(self.root, self.now, "Medium")
            self.assertEqual(len(old), n)
            self.assertEqual([r["seed"] for r in old], [study.seed(i) for i in range(n)])
            self.assertEqual([r["hero"] for r in old], [r["hero"] for r in new])

    def test_reject_wrong_identity_profile_and_clock(self):
        for key, value in [("class", "Alien"), ("hero", "unknown"), ("difficulty", "Hard"),
                           ("traits_enabled", 0), ("day_s", 270), ("spawn", 1),
                           ("profile", "beginner"), ("seed", 123), ("seed", study.seed(0))]:
            with self.subTest(key=key):
                rows = [trial(i, current=True) for i in range(33)]
                rows[1][key] = value
                write(self.current, rows)
                with self.assertRaises(ValueError):
                    study.pair(self.root, self.now, "Medium")

    def test_caps_and_incomplete_exports(self):
        rows = [trial(i, current=True) for i in range(33)]
        write(self.current, rows[:-1])
        with self.assertRaisesRegex(ValueError, "33, 66 or 99"):
            study.pair(self.root, self.now, "Medium")
        rows[6].update(limit_s=1800, seconds=1800)
        write(self.current, rows)
        with self.assertRaisesRegex(ValueError, "cap"):
            study.pair(self.root, self.now, "Medium")
        write(self.current, [trial(i) for i in range(33)])
        with self.assertRaisesRegex(ValueError, "missing Director"):
            study.pair(self.root, self.now, "Medium")

    def test_invalid_telemetry(self):
        for key, value in [("remote_calls", 2), ("remote_orders", 10), ("replans", -1),
                           ("replans", .1), ("relief_s", "NaN"), ("searches_s", 3000),
                           ("peak_menace", 101), ("quiet_s", 601), ("contact_s", "inf")]:
            with self.subTest(key=key):
                rows = [trial(i, current=True) for i in range(33)]
                rows[0][key] = value
                write(self.current, rows)
                with self.assertRaises(ValueError):
                    study.pair(self.root, self.now, "Medium")

    def test_clock_rounding_and_threshold_inclusion(self):
        rows = [trial(i, current=True) for i in range(33)]
        rows[0].update(quiet_s=600.19745, long_gap_s=680)
        rows[1]["quiet_s"] = 179.999
        write(self.current, rows)
        old, new = study.pair(self.root, self.now, "Medium")
        self.assertEqual(new[0]["quiet_s"], 600)
        self.assertEqual(new[0]["long_gap_s"], 680)
        self.assertEqual(study.threshold(new, 180), 32)
        self.assertEqual(study.shifts(old, new, 180), (1, 0))

    def test_both_runs_must_have_time_for_gap(self):
        old = [dict(quiet_s=q, seconds=t) for q, t in [(20, 90), (185, 200), (190, 200), (10, 600)]]
        new = [dict(quiet_s=q, seconds=t) for q, t in [(10, 90), (15, 60), (201, 220), (180, 400)]]
        self.assertEqual(study.outcomes("Hard", old, new), ("Hard", 1, 1, 2, 2, "1 / 2", "2 / 2"))
        self.assertEqual(study.outcomes("Hard", old[:1], new[:1])[-2:], ("—", "—"))

    def test_all_capped_and_mixed_deaths(self):
        rows = [trial(i) for i in range(33)]
        self.assertEqual(study.survival("Medium", "Baseline", rows)[-4:], ("Not reached", "30.00", 33, 40))
        for r in rows[:22]:
            r.update(seconds=300, died=1)
        self.assertEqual(study.survival("Medium", "Baseline", rows)[-4:], ("0.50", "13.33", 11, 40))

    def test_common_horizon_and_equal_exposure(self):
        old = [trial(i) for i in range(4)]
        new = [trial(i, current=True) for i in range(4)]
        new[0].update(died=1, seconds=600)
        old[1].update(died=1, seconds=300)
        old[2].update(died=1, seconds=2000)
        new[3].update(quiet_s=179)
        self.assertEqual(study.matched("Medium", old, new), ("Medium", 1, 1, "+1.25", 1, "1 / 1", "0 / 1"))
        self.assertEqual(study.matched("Medium", old[:3], new[:3])[-3:], (0, "—", "—"))

    def test_weighted_rates_and_zero_dispatches(self):
        rows = [trial(i, current=True) for i in range(2)]
        rows[0].update(seconds=300, hunts=2, unsensed_calls=0, remote_calls=0)
        rows[1].update(seconds=60, hunts=1, unsensed_calls=0, remote_calls=0)
        self.assertEqual(study.rate(rows, "hunts"), .5)
        self.assertEqual(study.navigation("Hard", rows)[2], "—")

    def test_standalone_chart_and_escaped_names(self):
        old = [trial(i) for i in range(33)]
        new = [trial(i, current=True) for i in range(33)]
        old[27]["hero"] = new[27]["hero"] = "<img onerror=alert(1)>"
        report = study.render({"Medium": (old, new)})
        self.assertIn("&lt;img onerror", report)
        self.assertNotIn("<img onerror", report)
        self.assertNotIn("@@", report)
        self.assertNotIn("https://", report)
        self.assertEqual(report.count("data-gaps="), 2)
        self.assertIn("296816", report)
        self.assertIn("328492", report)
        self.assertIn("33 / 33", report)
        self.assertNotIn("Two Medium runs", study.render({"Easy": (old, new)}))

    def test_first_day_pairs(self):
        old = [trial(i) for i in range(33)]
        new = [trial(i, current=True) for i in range(33)]
        write(self.current, new)
        cohorts = {"Medium": study.pair(self.root, self.now, "Medium")}
        self.assertEqual(study.first_day(self.now, cohorts), "")
        for v, data in [("baseline", old), ("release", new)]:
            for row in data:
                row.update(limit_s=600, seconds=600)
            write(self.now/f"first-day-{v}.csv", data)
        self.assertIn("One full day on Medium", study.first_day(self.now, cohorts))
        new[1]["hero"] = "Wrong hero"
        write(self.now/"first-day-release.csv", new)
        with self.assertRaises(ValueError):
            study.first_day(self.now, cohorts)

    def test_simulation_refuses_to_overwrite(self):
        self.current.write_text("existing content")
        with self.assertRaises(ValueError):
            study.simulate(self.now, ["Hard", "Medium"], 33, 1)
        self.assertEqual(self.current.read_text(), "existing content")

    def test_simulation_schedule_and_end_to_end(self):
        def fake_lab(command, cwd, check, stdout):
            self.assertTrue(check)
            self.assertEqual(command[1:3], ["--balance", "medium"])
            for flag, wanted in [("--seed", 83003), ("--stride", 7919), ("--minutes", 40),
                                 ("--runs", 33), ("--jobs", 2), ("--travel", 2)]:
                self.assertEqual(command[command.index(flag)+1], str(wanted))
            write(Path(stdout.name), [trial(i, current=True) for i in range(33)])
        out = self.root/"test.html"
        args = ["study", "--baseline", str(self.root), "--current", str(self.now), "--html", str(out),
                "--tiers", "medium", "--simulate", "33", "--jobs", "2"]
        with patch.object(sys, "argv", args), patch.object(study.subprocess, "run", fake_lab), \
                patch("sys.stderr"), patch("sys.stdout"):
            study.main()
        self.assertTrue(self.current.exists())
        self.assertIn("<title>HouseRunner · Historical comparison", out.read_text())


if __name__ == "__main__":
    unittest.main()
