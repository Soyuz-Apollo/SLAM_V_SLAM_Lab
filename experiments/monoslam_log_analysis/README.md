# MonoSLAM tracking diagnostics

A small, dependency-free research utility for comparing feature-tracking logs from the lab's MonoSLAM C++ implementation. It consumes the existing console output (`Visible features: N/M`) without modifying the tracker or requiring a camera, Docker, or OpenCV.

## Quick start

Requires Python 3.9 or newer. From this directory:

```bash
python3 -m unittest -v
python3 analyze.py examples/synthetic.log
```

The example is intentionally synthetic, not a measured benchmark.

## Analyze actual runs

Run the existing MonoSLAM executable with your calibrated camera and parameters as usual, capturing stdout and stderr. For example, append `2>&1 | tee run-a.log` to your normal command. Repeat for a second run with the same sequence, changing only the parameter being investigated.

```bash
python3 analyze.py run-a.log run-b.log --threshold 0.3 --json comparison.json --csv-dir csv
```

The CLI prints a JSON report, optionally writes the same report to disk, and exports one CSV per input log. Use a fresh output directory or filenames on subsequent runs. Invalid records and missing samples are reported as errors rather than silently replaced.

## Metrics

- Sample count and zero-map/zero-visible sample counts.
- Mean and median visible features.
- Mean visible/map fraction over records with nonzero map size (unweighted across samples).
- Initial, final and peak map size and net change.
- Low-visibility fraction, contiguous low-visibility intervals and longest streak.

A low sample has a visibility fraction strictly below the selected threshold, or a zero-size map. Indices are one-based log record indices, not timestamps or guaranteed video frame numbers.

## Experimental methodology

Record implementation and commit SHA, sequence, calibration, command, machine and settings alongside each run. Keep the sequence and calibration constant when comparing parameter changes; repeat runs where possible. Retain the source logs locally and attach the JSON/CSV to an experiment record as appropriate.

Feature visibility measures tracker observations, not localization accuracy. A larger map does not establish better accuracy. No ground-truth trajectory, ATE/RPE, elapsed time, or FPS is inferred from this log format. The original process may stop early, and the analyzer cannot establish that all video frames were processed.

## Project scope

This utility is an AI-assisted addition prepared for the MonoSLAM research branch. It does not claim changes to the SLAM algorithm itself or measured performance improvements. Existing third-party code and licensing are untouched; this addition does not establish a license for the repository as a whole.
