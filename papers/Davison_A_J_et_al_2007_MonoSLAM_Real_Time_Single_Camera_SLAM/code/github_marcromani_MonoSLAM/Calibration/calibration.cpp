#include <chrono>
#include <csignal>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

#include "opencv2/calib3d/calib3d.hpp"
#include "opencv2/highgui/highgui.hpp"
#include "opencv2/imgproc/imgproc.hpp"
#include "../common/capture_options.hpp"

using namespace cv;
using namespace std;

typedef chrono::high_resolution_clock clock_;
typedef chrono::duration<double, ratio<1>> second_;

volatile sig_atomic_t stopRequested = 0;

void requestStop(int) {

    stopRequested = 1;
}

bool getOptions(int argc, char *argv[], int& rows, int& cols, double& squareSize, double& tol,
                string& filename, mono_cli::CaptureOptions& capture, int& targetSamples,
                double& sampleInterval);
void printUsage(const char *execName);

vector<Point3f> computeObjPoints(Size patternSize, double squareSize);
bool addCornerPoints(Mat& image, int rows, int cols, double squareSize,
                     vector<vector<Point2f>>& imagePoints,
                     vector<vector<Point3f>>& objectPoints);

int runCalibration(int argc, char *argv[]) {

    signal(SIGINT, requestStop);
    signal(SIGTERM, requestStop);

    int rows, cols;
    double squareSize, tol;
    string filename;
    mono_cli::CaptureOptions capture;
    int targetSamples = 20;
    double sampleInterval = 2.0;

    tol = 1.5; // Допустимая ошибка перепроецирования образца по умолчанию

    if (mono_cli::helpRequested(argc, argv)) {
        printUsage(argv[0]);
        return 0;
    }
    if (mono_cli::diagnosticsRequested(argc, argv))
        return 0;

    if (!getOptions(argc, argv, rows, cols, squareSize, tol, filename, capture,
                    targetSamples, sampleInterval)) {

        printUsage(argv[0]);
        return 1;
    }

    if (filename.find("/dev/") == 0) {
        cerr << "The last positional argument is an OUTPUT FILE, not a camera. "
                "Use camera.xml --camera /dev/video0 instead." << endl;
        return 1;
    }
    if (!mono_cli::guiAvailable(capture))
        return 1;

    if (filename.size() < 4 || filename.compare(filename.size() - 4, 4, ".xml") != 0)
        filename += string(".xml");

    cout << "Calibrating with a " << cols << "x" << rows
         << " chessboard with a square size of " << squareSize << " meters" << endl
         << "Sample reprojection error tolerance is set to " << tol << " pixels" << endl
         << "Camera settings will be saved to \"" << filename << "\"" << endl
         << "Looking for " << cols - 1 << "x" << rows - 1
         << " INNER corners (" << cols << "x" << rows << " SQUARES)." << endl
         << "Input: " << capture.source << endl
         << "Press S, Enter or Esc in the camera window to calibrate and save." << endl
         << "The program will save automatically after " << targetSamples
         << " accepted samples (at least 6 are required)." << endl;

    // Инициализируем устройство видеопотока.
    VideoCapture cap;
    if (!mono_cli::openCapture(cap, capture))
        return 1;

    // Создаём окно.
    string window = "Camera Calibration";
    bool windowWasVisible = false;
    if (!capture.headless)
        namedWindow(window, WINDOW_AUTOSIZE);

    Mat frame, patternFrame;
    vector<vector<Point2f>> imagePoints;
    vector<vector<Point3f>> objectPoints;

    // Создаём изображение для показа.
    if (!mono_cli::readFrame(cap, frame, capture.video)) {

        cerr << "Camera opened but did not provide a valid frame" << endl;
        return 1;
    }

    Mat showFrame = Mat::zeros(frame.rows, 2*frame.cols, frame.type());
    const Size imageSize = frame.size();
    const double fps = cap.get(CAP_PROP_FPS) > 0 ? cap.get(CAP_PROP_FPS) : 30.0;

    int i = 0;
    int frameCount = 0;
    chrono::time_point<clock_> t0 = clock_::now();
    double lastSampleTime = -sampleInterval;

    while (true) {

        if (frameCount > 0 && !mono_cli::readFrame(cap, frame, capture.video)) {
            cout << endl << (capture.video ? "End of video." : "Could not read a camera frame.")
                 << " Finishing capture." << endl;
            break;
        }
        ++frameCount;
        if (frame.size() != imageSize) {
            cerr << "Frame size changed during calibration; use one capture resolution." << endl;
            return 1;
        }

        if (showFrame.rows != frame.rows || showFrame.cols != 2 * frame.cols ||
            showFrame.type() != frame.type())
            showFrame = Mat::zeros(frame.rows, 2 * frame.cols, frame.type());

        frame.copyTo(showFrame(Rect(0, 0, frame.cols, frame.rows)));

        const double sampleTime = capture.video ? (frameCount - 1) / fps :
            chrono::duration_cast<second_>(clock_::now() - t0).count();

        // Оставляем несколько секунд между захватами шаблона.
        if (sampleTime - lastSampleTime >= sampleInterval) {

            frame.copyTo(patternFrame);

            if (addCornerPoints(patternFrame, rows, cols, squareSize, imagePoints, objectPoints)) {

                patternFrame.copyTo(showFrame(Rect(frame.cols, 0, frame.cols, frame.rows)));
                cout << ++i << " samples captured" << endl;
                lastSampleTime = sampleTime;

                if (i >= targetSamples) {

                    cout << endl << "Target sample count reached; calibrating and saving..." << endl;
                    break;
                }
            }
        }

        int key = -1;
        if (!capture.headless) {
            putText(showFrame, "Samples: " + to_string(i) + "/" + to_string(targetSamples) +
                    " | inner corners: " + to_string(cols - 1) + "x" + to_string(rows - 1),
                    Point(10, 25), FONT_HERSHEY_SIMPLEX, 0.55, Scalar(0, 0, 255), 1);
            imshow(window, showFrame);
            key = waitKey(1) & 0xff;
        }

        if (key == 27 || key == 10 || key == 13 || key == 's' || key == 'S') {

            cout << endl << "Finishing capture; calibrating and saving..." << endl;
            break;
        }

        if (!capture.headless && mono_cli::windowClosed(window, windowWasVisible)) {

            cout << endl << "Camera window closed; calibrating and saving..." << endl;
            break;
        }

        if (stopRequested) {

            cout << endl << "Stop requested; calibrating and saving..." << endl;
            break;
        }
        if (capture.maxFrames && frameCount >= capture.maxFrames)
            break;
    }

    cap.release();
    if (!capture.headless)
        destroyAllWindows();

    if (i < 6) {

        cerr << "Calibration canceled: captured " << i << " samples; at least 6 are required. "
             << "Show the entire board, check SQUARES versus INNER corners, and move it "
                "between different positions and tilts. No calibration was saved." << endl;
        return 1;
    }

    cout << endl;

    Mat cameraMat, distCoeffs, stdDevIntrinsics, stdDevExtrinsics, perViewErrors;
    vector<Mat> rvecs, tvecs;

    double rmse = calibrateCamera(objectPoints, imagePoints, imageSize, cameraMat, distCoeffs, rvecs, tvecs,
                                  stdDevIntrinsics, stdDevExtrinsics, perViewErrors);

    vector<vector<Point2f>> newImagePoints;
    vector<vector<Point3f>> newObjectPoints;

    // Удаляем образцы с высокой ошибкой перепроецирования.
    for (int i = 0; i < perViewErrors.rows; i++) {

        if (perViewErrors.at<double>(i, 0) < tol) {

            newImagePoints.push_back(imagePoints[i]);
            newObjectPoints.push_back(objectPoints[i]);
        }
    }

    if (newImagePoints.size() < 6) {

        cout << "Warning: fewer than 6 samples meet the reprojection-error tolerance; "
             << "saving the calibration computed from all samples" << endl;
    } else if (newImagePoints.size() < imagePoints.size()) {

        // Повторно калибруем камеру только по хорошим образцам.
        rmse = calibrateCamera(newObjectPoints, newImagePoints, imageSize, cameraMat, distCoeffs, rvecs, tvecs,
                               stdDevIntrinsics, stdDevExtrinsics, perViewErrors);

        cout << "Camera calibrated using only " << newImagePoints.size() << " samples" << endl;
    }

    cout << "Intrinsic matrix:" << endl
         << cameraMat << endl
         << "Distortion coeficients: " << distCoeffs << endl
         << "RMS reprojection error (pixels): " << rmse << endl;

    FileStorage fs(filename, FileStorage::WRITE);

    if (!fs.isOpened()) {

        cout << "Could not open \"" << filename << "\": camera settings not saved" << endl;
        return -1;
    }

    fs << "Image_Size" << imageSize;
    fs << "Intrinsic_Matrix" << cameraMat;
    fs << "Distortion_Coefficients" << distCoeffs;

    fs.release();

    ifstream savedFile(filename, ios::binary);

    if (!savedFile.good()) {

        cout << "Camera settings could not be verified at \"" << filename << "\"" << endl;
        return -1;
    }

    cout << "Camera settings saved to \"" << filename << "\"" << endl;
    return 0;
}

bool getOptions(int argc, char *argv[], int& rows, int& cols, double& squareSize, double& tol,
                string& filename, mono_cli::CaptureOptions& capture, int& targetSamples,
                double& sampleInterval) {
    vector<string> positional;
    for (int i = 1; i < argc; ++i) {
        const string arg = argv[i];
        if (arg == "--samples" || arg == "--sample-interval") {
            if (++i >= argc)
                return false;
            if (arg == "--samples" && !mono_cli::integer(argv[i], targetSamples, 6))
                return false;
            if (arg == "--sample-interval" && !mono_cli::number(argv[i], sampleInterval))
                return false;
        } else if (arg.find("--") == 0) {
            if (!mono_cli::captureOption(i, argc, argv, capture))
                return false;
        } else {
            positional.push_back(arg);
        }
    }
    if (positional.size() != 4 && positional.size() != 5)
        return false;
    if (!mono_cli::integer(positional[0], rows, 3) ||
        !mono_cli::integer(positional[1], cols, 3) ||
        !mono_cli::number(positional[2], squareSize) || squareSize == 0)
        return false;
    if (positional.size() == 5 &&
        (!mono_cli::number(positional[3], tol) || tol == 0))
        return false;
    filename = positional.back();
    return true;
}

void printUsage(const char *execName) {

    cout << "Usage: " << execName << " rows cols square_size [tol] output.xml [options]\n"
         << "rows/cols count SQUARES; the detected INNER corners are (cols-1)x(rows-1).\n"
         << "square_size is measured in meters. Default tolerance: 1.5 pixels.\n"
         << "  --camera 0|/dev/videoN  Camera source (default: 0)\n"
         << "  --video PATH           Video file or image sequence pattern\n"
         << "  --headless             Do not create GUI windows\n"
         << "  --samples N            Target views, at least 6 (default: 20)\n"
         << "  --sample-interval SEC  Delay between accepted views (default: 2)\n"
         << "  --max-frames N         Stop after N frames\n"
         << "  --diagnostics          Print OpenCV GUI build info and session variables\n"
         << "  -h, --help             Show this help\n";
}

vector<Point3f> computeObjPoints(Size patternSize, double squareSize) {

    vector<Point3f> objPoints;

    for (int i = 0; i < patternSize.height; i++) {

        for (int j = 0; j < patternSize.width; j++) {

            objPoints.push_back(Point3f(squareSize * j, squareSize * i, 0));
        }
    }

    return objPoints;
}

bool addCornerPoints(Mat& image, int rows, int cols, double squareSize,
                     vector<vector<Point2f>>& imagePoints,
                     vector<vector<Point3f>>& objectPoints) {

    if (image.empty())
        return false;

    int pointsPerRow = cols - 1;
    int pointsPerCol = rows - 1;

    Size patternSize(pointsPerRow, pointsPerCol);

    vector<Point2f> imgPoints;

    bool patternFound = findChessboardCorners(image, patternSize, imgPoints,
                        CALIB_CB_ADAPTIVE_THRESH +
                        CALIB_CB_NORMALIZE_IMAGE +
                        CALIB_CB_FAST_CHECK);

    if (patternFound) {

        Mat gray;

        cvtColor(image, gray, COLOR_BGR2GRAY);

        cornerSubPix(gray, imgPoints, Size(11, 11), Size(-1, -1),
                     TermCriteria(TermCriteria::EPS + TermCriteria::MAX_ITER, 30, 0.1));

        imagePoints.push_back(imgPoints);
        objectPoints.push_back(computeObjPoints(patternSize, squareSize));

        drawChessboardCorners(image, patternSize, imgPoints, patternFound);
    }

    return patternFound;
}

int main(int argc, char* argv[]) {
    try {
        return runCalibration(argc, argv);
    } catch (const exception& error) {
        cerr << "Calibration failed: " << error.what() << endl;
        return 1;
    }
}
