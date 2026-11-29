#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-2.1-or-later
"""CLI, initialization and real-sequence regressions; no Python OpenCV needed."""
import csv
import math
import pathlib
import re
import subprocess
import sys
import tempfile

args = sys.argv[1:]
gui = "--gui" in args
if gui:
    args.remove("--gui")
binary, generator = args[:2]


def run(args, ok=True):
    p = subprocess.run([binary, *map(str, args)], text=True, capture_output=True, timeout=120)
    if (p.returncode == 0) != ok:
        raise AssertionError(f"{args}: exit {p.returncode}\n{p.stdout}\n{p.stderr}")
    return p.stdout + p.stderr


with tempfile.TemporaryDirectory(prefix="original-test-") as tmp:
    d = pathlib.Path(tmp)
    subprocess.run([generator, str(d)], check=True)
    assert "SceneLib 1.0" in run(["--help"])
    run(["--unknown", "x"], ok=False)
    run(["--fps", "nan"], ok=False)
    run(["--settings", "missing.ini", "--camera", "0"], ok=False)
    common = ["--calibration", d/"camera.xml", "--max-frames", "60"]
    if not gui:
        common.append("--headless")
    result = run([*common, "--video", d/"board.avi", "--square", "0.036", "--csv", d/"poses.csv"])
    assert "initial=4" in result and "frames=60" in result, result
    poses = list(csv.DictReader((d/"poses.csv").open()))
    assert len(poses) == 60
    assert all(math.isfinite(float(row[k])) for row in poses for k in ("x", "y", "z", "qw", "qx", "qy", "qz"))
    assert max(int(row["matched"]) for row in poses) >= 3
    assert "frames=2" in run([*common, "--video", d/"board.avi", "--max-frames", "2"])
    run([*common, "--video", d/"blank.avi"], ok=False)
    run([*common, "--video", d/"board.avi", "--square", "-1"], ok=False)
    run([*common, "--video", d/"board.avi", "--cols", "8x"], ok=False)
    (d/"bad.xml").write_text('<?xml version="1.0"?><opencv_storage></opencv_storage>')
    run(["--calibration", d/"bad.xml", "--video", d/"board.avi", "--headless"], ok=False)
    if len(args) == 4:
        settings, sequence = args[2:4]
        result = run(["--settings", settings, "--sequence", sequence, "--headless", "--csv", d/"official.csv"])
        fields = dict(re.findall(r"(frames|initial|max_features|max_full|matched_frames)=(\d+)", result))
        assert int(fields["frames"]) == 1000, result
        assert int(fields["max_full"]) >= 8, result
        assert int(fields["matched_frames"]) >= 900, result
        rows = list(csv.DictReader((d/"official.csv").open()))
        assert len(rows) == 1000
        assert all(math.isfinite(float(r[k])) for r in rows for k in ("x","y","z","qw","qx","qy","qz"))
        print("Official sequence:", fields)
print("PASS: original MonoSLAM runner regressions")
