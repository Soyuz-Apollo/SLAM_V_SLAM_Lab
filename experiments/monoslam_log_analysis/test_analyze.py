import csv
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from analyze import Sample, parse_log, summarize

HERE = Path(__file__).resolve().parent


class AnalysisTests(unittest.TestCase):
    def test_parser_ignores_unrelated_lines(self):
        self.assertEqual(parse_log(["starting\n", "Visible features: 3/5\n", "end"]), [Sample(3, 5)])

    def test_malformed_record(self):
        with self.assertRaisesRegex(ValueError, "malformed"):
            parse_log(["Visible features: nope"])

    def test_impossible_count(self):
        with self.assertRaisesRegex(ValueError, "exceeds"):
            parse_log(["Visible features: 6/5"])

    def test_no_samples(self):
        with self.assertRaisesRegex(ValueError, "no 'Visible"):
            parse_log(["initialization failed"])

    def test_metrics_and_boundary(self):
        data = [Sample(3, 10), Sample(1, 10), Sample(0, 0), Sample(6, 12), Sample(1, 12)]
        result = summarize(data, 0.3)
        self.assertAlmostEqual(result["mean_visibility_fraction"], (0.3 + 0.1 + 0.5 + 1/12)/4)
        self.assertEqual(result["low_intervals"], [{"start": 2, "end": 3}, {"start": 5, "end": 5}])
        self.assertEqual(result["longest_low_streak"], 2)
        self.assertEqual(result["map_net_change"], 2)
        self.assertEqual(result["low_samples"], 3)
        self.assertEqual(result["zero_map_samples"], 1)

    def test_zero_map(self):
        result = summarize([Sample(0, 0)])
        self.assertIsNone(result["mean_visibility_fraction"])
        self.assertEqual(result["low_samples"], 1)

    def test_invalid_threshold(self):
        with self.assertRaises(ValueError):
            summarize([Sample(1, 1)], float("nan"))

    def test_cli_comparison_and_exports(self):
        with tempfile.TemporaryDirectory() as temp:
            temp = Path(temp)
            source = HERE / "examples" / "synthetic.log"
            output = temp / "report.json"
            result = subprocess.run(
                [sys.executable, str(HERE / "analyze.py"), str(source), str(source),
                 "--json", str(output), "--csv-dir", str(temp / "csv")],
                capture_output=True, text=True, check=True,
            )
            report = json.loads(output.read_text())
            self.assertEqual(len(report["runs"]), 2)
            self.assertEqual(report, json.loads(result.stdout))
            with (temp / "csv" / "01_synthetic.csv").open(newline="") as stream:
                rows = list(csv.DictReader(stream))
            self.assertEqual(len(rows), report["runs"][0]["samples"])
            self.assertEqual(rows[0]["sample"], "1")

    def test_cli_refuses_overwrite(self):
        with tempfile.TemporaryDirectory() as temp:
            output = Path(temp) / "report.json"
            output.write_text("keep")
            result = subprocess.run(
                [sys.executable, str(HERE / "analyze.py"), str(HERE / "examples" / "synthetic.log"),
                 "--json", str(output)], capture_output=True, text=True,
            )
            self.assertEqual(result.returncode, 2)
            self.assertEqual(output.read_text(), "keep")


if __name__ == "__main__":
    unittest.main()
