#!/usr/bin/env python3
"""Fetch and verify Andrew Davison's original 1000-frame MonoSLAM sequence."""
import argparse
import hashlib
import pathlib
import shutil
import tarfile
import tempfile
import urllib.request

URL = "https://www.doc.ic.ac.uk/~ajd/Scene/Release/testseqmonoslam.tar.gz"
SHA256 = "78605cd814daf16d6c7393af9369ebcf76e85560ae94853e12f95b1cd38b3068"
p = argparse.ArgumentParser(description=__doc__)
p.add_argument("output", type=pathlib.Path, help="Parent directory, e.g. data/monoslam-original")
p.add_argument("--archive", type=pathlib.Path, help="Use an already downloaded archive (checksum still checked)")
args = p.parse_args()
target = args.output.resolve() / "TestSeqMonoSLAM"
if target.exists():
    p.error(f"{target} exists; refusing to overwrite data")
with tempfile.TemporaryDirectory(prefix="download-monoslam-") as tmp:
    archive = args.archive or pathlib.Path(tmp) / "example.tar.gz"
    if not args.archive:
        print("Downloading", URL)
        urllib.request.urlretrieve(URL, archive)
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    if digest != SHA256:
        raise SystemExit(f"Archive SHA-256 mismatch: {digest}; not extracting")
    with tarfile.open(archive, "r:gz") as tar:
        frames = [m for m in tar if m.isfile()]
        expected = {f"TestSeqMonoSLAM/rawoutput{i:04d}.pgm" for i in range(1000)}
        if len(frames) != 1000 or {m.name for m in frames} != expected or any(m.size > 1000000 for m in frames):
            raise SystemExit("Unexpected archive contents; not extracting")
        staging = pathlib.Path(tmp) / "TestSeqMonoSLAM"
        staging.mkdir()
        for m in frames:
            with tar.extractfile(m) as src, (staging / pathlib.PurePosixPath(m.name).name).open("wb") as dst:
                shutil.copyfileobj(src, dst)
        args.output.mkdir(parents=True, exist_ok=True)
        shutil.move(str(staging), str(target))
print(f"Verified {SHA256}\n1000 frames: {target}")
