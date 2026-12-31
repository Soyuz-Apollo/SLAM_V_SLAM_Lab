#!/usr/bin/env python3
"""Analyze feature tracking logs from the lab's MonoSLAM C++ implementation."""
import argparse
import csv
import json
import re
import statistics
import sys
from dataclasses import dataclass
from pathlib import Path

PATTERN = re.compile(r"^\s*Visible features:\s*(\d+)\s*/\s*(\d+)\s*$")


@dataclass(frozen=True)
class Sample:
    visible: int
    total: int

    @property
    def fraction(self):
        return self.visible / self.total if self.total else None


def parse_log(lines):
    samples = []
    for line_no, line in enumerate(lines, 1):
        if not line.lstrip().startswith("Visible features:"):
            continue
        match = PATTERN.fullmatch(line)
        if not match:
            raise ValueError(f"line {line_no}: malformed feature count")
        visible, total = map(int, match.groups())
        if visible > total:
            raise ValueError(f"line {line_no}: visible count exceeds map size")
        samples.append(Sample(visible, total))
    if not samples:
        raise ValueError("no 'Visible features: N/M' records found")
    return samples


def low_intervals(samples, threshold):
    """Return inclusive one-based sample ranges; zero map size counts as low."""
    intervals = []
    start = None
    for i, sample in enumerate(samples, 1):
        low = sample.fraction is None or sample.fraction < threshold
        if low and start is None:
            start = i
        elif not low and start is not None:
            intervals.append((start, i - 1))
            start = None
    if start is not None:
        intervals.append((start, len(samples)))
    return intervals


def summarize(samples, threshold=0.3):
    if not samples:
        raise ValueError("at least one sample required")
    if not 0 <= threshold <= 1:
        raise ValueError("threshold must be between 0 and 1")
    fractions = [s.fraction for s in samples if s.fraction is not None]
    intervals = low_intervals(samples, threshold)
    low_count = sum(end - start + 1 for start, end in intervals)
    return {
        "samples": len(samples),
        "zero_map_samples": sum(s.total == 0 for s in samples),
        "zero_visible_samples": sum(s.visible == 0 for s in samples),
        "mean_visible": statistics.mean(s.visible for s in samples),
        "median_visible": statistics.median(s.visible for s in samples),
        "mean_visibility_fraction": statistics.mean(fractions) if fractions else None,
        "map_initial": samples[0].total,
        "map_final": samples[-1].total,
        "map_peak": max(s.total for s in samples),
        "map_net_change": samples[-1].total - samples[0].total,
        "low_threshold": threshold,
        "low_samples": low_count,
        "low_sample_fraction": low_count / len(samples),
        "longest_low_streak": max((b - a + 1 for a, b in intervals), default=0),
        "low_intervals": [{"start": a, "end": b} for a, b in intervals],
    }


def write_csv(path, samples, threshold):
    with path.open("x", newline="", encoding="utf-8") as file:
        writer = csv.writer(file)
        writer.writerow(["sample", "visible", "map_size", "visibility_fraction", "low_visibility"])
        for i, sample in enumerate(samples, 1):
            fraction = sample.fraction
            writer.writerow([i, sample.visible, sample.total,
                             "" if fraction is None else fraction,
                             int(fraction is None or fraction < threshold)])


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="+", type=Path, help="one or more text logs")
    parser.add_argument("--threshold", type=float, default=0.3, help="low visibility fraction (default 0.3)")
    parser.add_argument("--json", type=Path, help="save comparison as JSON")
    parser.add_argument("--csv-dir", type=Path, help="save per-sample CSVs")
    args = parser.parse_args(argv)
    if not 0 <= args.threshold <= 1:
        parser.error("--threshold must be between 0 and 1")

    try:
        # Validate all inputs before creating any outputs.
        runs = []
        for path in args.logs:
            with path.open(encoding="utf-8", errors="replace") as stream:
                try:
                    samples = parse_log(stream)
                except ValueError as exc:
                    raise ValueError(f"{path}: {exc}") from exc
            runs.append((path, samples, summarize(samples, args.threshold)))

        report = {"schema_version": 1, "runs": [
            {"log": str(path), **summary} for path, _, summary in runs
        ]}
        payload = json.dumps(report, indent=2, allow_nan=False) + "\n"
        # Refuse to overwrite any source log or existing output file.
        targets = [args.json] if args.json else []
        if args.csv_dir:
            targets.extend(
                args.csv_dir / f"{index:02d}_{path.stem}.csv"
                for index, (path, _, _) in enumerate(runs, 1)
            )
        resolved = [p.resolve() for p in targets]
        if len(set(resolved)) != len(resolved):
            raise ValueError("output paths collide")
        sources = {p.resolve() for p, _, _ in runs}
        for target in targets:
            if target.resolve() in sources or target.exists():
                raise ValueError(f"output already exists or is an input: {target}")
        if args.csv_dir:
            args.csv_dir.mkdir(parents=True, exist_ok=True)
            for index, (path, samples, _) in enumerate(runs, 1):
                write_csv(args.csv_dir / f"{index:02d}_{path.stem}.csv", samples, args.threshold)
        if args.json:
            with args.json.open("x", encoding="utf-8") as file:
                file.write(payload)
        print(payload, end="")
        return 0
    except (ValueError, OSError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
