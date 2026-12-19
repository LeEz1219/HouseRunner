#!/usr/bin/env python3
"""Run from the game root with python3 -B tests/survival_stats_test.py."""
import csv
import io
import math
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import survival_report as stats


def trial(t, died, seed=1, cap=6000, **changes):
    row = dict.fromkeys(stats.COLUMNS, 0)
    row.update(difficulty="Medium", day_s=300, afternoon_s=180, night_s=120,
               hero="Relay", profile="ordinary", seed=seed, traits_enabled=1,
               limit_s=cap, seconds=t, died=int(died), killer="Ant" if died else "")
    row["class"] = "Robot"
    row.update(changes)
    return row


def read(*rows):
    buf = io.StringIO()
    names = stats.COLUMNS + (["spawn"] if "spawn" in rows[0] else [])
    writer = csv.DictWriter(buf, fieldnames=names)
    writer.writeheader()
    writer.writerows(rows)
    buf.seek(0)
    return list(stats.read_rows(buf))


class SurvivalStatistics(unittest.TestCase):
    def test_median_when_exactly_half_died(self):
        # Deaths and administrative caps from the proposed calibration.
        for level, deaths, cap in (("Easy", [3.8, 3.9, 4.7, 5.3, 7.2], 10),
                                   ("Medium", [.3, 1.1, 1.1, 1.7, 2.2], 4.5)):
            values = deaths + [cap] * 5
            rows = read(*(trial(t*600, i<5, i, cap*600, difficulty=level)
                          for i, t in enumerate(values)))
            km = stats.Curve(rows)
            self.assertAlmostEqual(km.median / 600, deaths[-1])
            self.assertAlmostEqual(km.rmst(cap*600) / 600, sum(values) / 10)
            self.assertAlmostEqual(km.at(cap*600), .5)
            self.assertIsNone(km.at(cap*600+1))
            self.assertEqual(stats.median_interval(rows), (600*deaths[1], math.inf))
            self.assertIn("exactly 50%", stats.report(rows))

    def test_interim_censoring(self):
        durations = [1.06, 1.08, 2.14, 2.29, 2.65] + [3] * 10
        rows = read(*(trial(t*600, i<5, i, 1800) for i, t in enumerate(durations)))
        km = stats.Curve(rows)
        self.assertIsNone(km.median)
        self.assertAlmostEqual(km.at(1500), 11/15)
        self.assertAlmostEqual(km.at(1800), 10/15)
        self.assertIn("Not reached", stats.report(rows))

    def test_tied_deaths_and_censoring(self):
        rows = read(trial(30, 1, 1), trial(30, 0, 2, 30), trial(50, 1, 3), trial(70, 1, 4))
        km = stats.Curve(rows)
        self.assertEqual(km.at(29), 1)
        self.assertEqual(km.at(30), .75)
        self.assertEqual(km.at(50), .375)
        self.assertEqual(km.at(100), 0)
        self.assertEqual(km.median, 50)
        self.assertEqual(km.rmst(100), 30 + .75*20 + .375*20)
        self.assertIn("RMST through 0.05 days", stats.report(rows))

    def test_all_censored(self):
        rows = read(trial(30, 0, 1, 30))
        km = stats.Curve(rows)
        self.assertEqual(km.at(30), 1)
        self.assertEqual(km.rmst(30), 30)
        self.assertIsNone(km.at(31))
        self.assertIsNone(km.median)
        with self.assertRaises(ValueError):
            km.rmst(31)
        result = stats.report(rows, heroes=True)
        self.assertIn("Relay", result)
        self.assertIn("sampling uncertainty", result)
        self.assertIn("lower bounds", result)
        self.assertIn("| Night | 0.00 | — |", result)

    def test_interval_rank(self):
        self.assertEqual([stats.median_rank(n) for n in (1, 5, 6, 10, 30)], [0, 0, 1, 2, 10])
        rows = read(*(trial(n, 1, n) for n in range(1, 31)))
        self.assertEqual(stats.median_interval(rows), (10, 21))
        rows[0]["seed"] = rows[1]["seed"]
        self.assertIsNone(stats.median_interval(rows))

    def test_landmark_uncertainty(self):
        # The interim sample had eleven of fifteen runs alive at 2.5 days.
        rows = read(*(trial(600 if i < 4 else 1500, int(i < 4), i, 1500) for i in range(15)))
        low, high = stats.survival_bounds(rows, 1500)
        self.assertAlmostEqual(low, .4805, places=3)
        self.assertAlmostEqual(high, .8910, places=3)
        self.assertIsNone(stats.survival_bounds(rows, 1501))
        rows[0]["seed"] = rows[1]["seed"]
        self.assertIsNone(stats.survival_bounds(rows, 600))

    def test_dawn_spike(self):
        rows = read(trial(599,1,1), trial(620,1,2), trial(725,1,3))
        self.assertIn("120 seconds was **50.0%**", stats.report(rows))

    def test_schedule_and_exposure(self):
        self.assertEqual(stats.exposure(150, (30, 120, 60)), [30, 120, 0])
        self.assertEqual(stats.exposure(390, (30, 120, 60)), [60, 240, 90])
        rows = read(trial(390, 1, 1, day_s=30, afternoon_s=120, night_s=60,
                          day_damage=1, afternoon_damage=8, night_damage=6, damage=15))
        minutes, rates = stats.phase_stats(rows)
        self.assertEqual(minutes, [1, 4, 1.5])
        self.assertEqual(rates, [1, 2, 4])
        self.assertNotIn("design target", stats.report(rows))

    def test_cohort_separation(self):
        rows = read(trial(60, 1), trial(60, 1, profile="expert"),
                    trial(60, 1, traits_enabled=0), trial(60, 1, difficulty="Hard"),
                    trial(60, 1, day_s=180, afternoon_s=300))
        self.assertEqual(stats.report(rows).count("## "), 5)
        report = stats.report(read(trial(60, 1, spawn=1), trial(60, 1, spawn=2)))
        self.assertEqual(report.count("## "), 2)
        self.assertIn("Living room", report)
        self.assertIn("Coffee table", report)
        self.assertEqual(report.count("design target"), 1)
        with self.assertRaisesRegex(ValueError, "duplicate trial"):
            stats.report(rows + [rows[0]])

    def test_invalid_rows(self):
        for row in (trial(25, 0), trial(10, 2), trial(-1, 1), trial(6100, 1),
                    trial(15, 1, night_s=0), trial(30, 1, day_damage=math.nan), trial(15, 1, spawn=10)):
            with self.subTest(row=row), self.assertRaises(ValueError):
                read(row)
        with self.assertRaisesRegex(ValueError, "no trials"):
            stats.report([])


if __name__ == "__main__":
    unittest.main()
