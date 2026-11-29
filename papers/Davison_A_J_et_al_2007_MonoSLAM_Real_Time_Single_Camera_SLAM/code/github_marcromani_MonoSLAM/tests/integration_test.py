"""Exercise the actual executables with deterministic synthetic camera views."""

from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET


def main():
    calibration, monoslam, generator = [str(Path(p).resolve()) for p in sys.argv[1:4]]
    work = Path(sys.argv[4]).resolve()
    work.mkdir(parents=True, exist_ok=True)
    gui = "--gui" in sys.argv[5:]
    mode = [] if gui else ["--headless"]
    checks = 0

    def run(arguments, success=True, contains=None):
        nonlocal checks
        process = subprocess.run(
            [str(a) for a in arguments], stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, timeout=45,
        )
        print("$", " ".join(str(a) for a in arguments))
        print(process.stdout)
        if (process.returncode == 0) != success:
            raise AssertionError(f"Unexpected exit code {process.returncode}")
        if contains and contains not in process.stdout:
            raise AssertionError(f"Missing diagnostic: {contains}")
        checks += 1
        return process.stdout

    run([generator, work])
    run([calibration, "--help"], contains="SQUARES")
    run([monoslam, "--help"], contains="--camera")
    run([calibration, 8, 8, 0.0335, 1.5, "/dev/video0"],
        success=False, contains="OUTPUT FILE")
    run([calibration, 8, 8, 0.0335, work / "invalid.xml", "--camera", -1],
        success=False, contains="non-negative")
    run([calibration, 8, 8, "nan", work / "invalid.xml"], success=False)
    run([calibration, 8, 8, 0.0335, work / "invalid.xml", "--samples", 5],
        success=False)

    output = work / "calibrated.xml"
    output.unlink(missing_ok=True)
    run([calibration, 8, 8, 0.0335, 1.5, output, "--video", work / "frame_%03d.png",
         "--sample-interval", 0, "--samples", 12, *mode],
        contains="Camera settings saved")
    tree = ET.parse(output).getroot()
    matrix = [float(x) for x in tree.find("Intrinsic_Matrix/data").text.split()]
    if abs(matrix[0] - 700) > 70 or abs(matrix[4] - 720) > 72:
        raise AssertionError(f"Synthetic focal lengths outside 10% tolerance: {matrix}")
    malformed = work / "malformed.xml"
    ET.ElementTree(ET.Element("opencv_storage")).write(malformed, encoding="utf-8",
                                                       xml_declaration=True,
                                                       short_empty_elements=False)
    run([monoslam, malformed, 8, 8, 0.0335, "--video", work / "frame_%03d.png",
         "--headless"], success=False, contains="Invalid calibration")
    tree.find("Image_Size").text = "320 240"
    wrong_size = work / "wrong_size.xml"
    ET.ElementTree(tree).write(wrong_size, encoding="utf-8", xml_declaration=True)
    run([monoslam, wrong_size, 8, 8, 0.0335, "--video", work / "frame_%03d.png",
         *mode], success=False, contains="does not match calibration")
    run([monoslam, output, 8, 8, 0.0335, "--video", work / "frame_%03d.png",
         "--max-frames", 8, *mode], contains="tracking updates: 7")
    loss_output = run(
        [monoslam, output, 8, 8, 0.0335, "--video", work / "frame_%03d.png",
         "--max-frames", 22, *mode], contains="tracking updates: 21",
    )
    if "Tracking lost: no matched features" not in loss_output:
        raise AssertionError("Complete occlusion must report tracking loss")
    run([monoslam, work / "reference.xml", 9, 9, 0.0335,
         "--video", work / "frame_%03d.png", "--max-frames", 1, *mode],
        success=False, contains="Map not initialized")

    empty_output = work / "empty.xml"
    empty_output.unlink(missing_ok=True)
    run([calibration, 8, 8, 0.0335, empty_output, "--video", work / "blank_%03d.png",
         "--sample-interval", 0, "--max-frames", 1, *mode],
        success=False, contains="captured 0 samples")
    if empty_output.exists():
        raise AssertionError("A failed calibration must not save an XML file")
    print(f"PASS: {checks} executable checks ({'GUI' if gui else 'headless'}). "
          "Synthetic smoke tests do not validate real-world SLAM accuracy.")


if __name__ == "__main__":
    main()
