#!/bin/sh
set -eu
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
python3 /opt/monoslam/tests/integration_test.py \
    /usr/local/bin/calibration /usr/local/bin/monoslam \
    /opt/monoslam/tests/generate_test_data "$work"
/opt/monoslam/tests/tracking_loss_test
