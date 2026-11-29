#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "opencv2/calib3d/calib3d.hpp"
#include "opencv2/highgui/highgui.hpp"
#include "opencv2/imgproc/imgproc.hpp"

#include "camera.hpp"
#include "feature.hpp"
#include "map.hpp"
#include "quaternion.hpp"
#include "util.hpp"
#include "../common/capture_options.hpp"

using namespace cv;
using namespace std;

typedef chrono::duration<double, ratio<1, 1>> seconds_;
typedef chrono::high_resolution_clock clock_;

bool getOptions(int argc, char *argv[], string& cameraFile, int& patternRows, int& patternCols,
                double& squareSize, mono_cli::CaptureOptions& capture);
void printUsage(const char *execName);

int runMonoSLAM(int argc, char *argv[]) {

    string cameraFile;
    int patternRows, patternCols;
    double squareSize;
    mono_cli::CaptureOptions capture;

    if (mono_cli::helpRequested(argc, argv)) {
        printUsage(argv[0]);
        return 0;
    }
    if (mono_cli::diagnosticsRequested(argc, argv))
        return 0;
    if (!getOptions(argc, argv, cameraFile, patternRows, patternCols, squareSize, capture)) {

        printUsage(argv[0]);
        return 1;
    }
    if (!mono_cli::guiAvailable(capture))
        return 1;

    FileStorage fs(cameraFile, FileStorage::READ);

    if (!fs.isOpened()) {

        cerr << "Could not open \"" << cameraFile << "\": camera settings not loaded" << endl;
        return -1;
    }

    Size frameSize;
    Mat K, distCoeffs;

    fs["Image_Size"] >> frameSize;
    fs["Intrinsic_Matrix"] >> K;
    fs["Distortion_Coefficients"] >> distCoeffs;

    fs.release();
    if (frameSize.width <= 0 || frameSize.height <= 0 || K.rows != 3 || K.cols != 3 ||
        K.channels() != 1 || distCoeffs.total() != 5 || distCoeffs.channels() != 1) {
        cerr << "Invalid calibration: expected Image_Size, a 3x3 Intrinsic_Matrix "
                "and 5 Distortion_Coefficients." << endl;
        return 1;
    }
    K.convertTo(K, CV_64F);
    distCoeffs = distCoeffs.reshape(1, 1).clone();
    distCoeffs.convertTo(distCoeffs, CV_64F);
    if (!checkRange(K) || !checkRange(distCoeffs) ||
        K.at<double>(0, 0) <= 0 || K.at<double>(1, 1) <= 0) {
        cerr << "Calibration contains invalid focal lengths or non-finite values." << endl;
        return 1;
    }

    int patchSize = 22;
    int minDensity = 8;
    int maxDensity = 18;
    double failTolerance = 0.5;
    Mat accelerationVariances = (Mat_<double>(6, 1) << 0.025, 0.025, 0.025, 0.6, 0.6, 0.6);
    Mat measurementNoiseVariances = (Mat_<double>(2, 1) << 9, 9);

    // Создаём новую карту.
    Map map(K, distCoeffs, frameSize, patchSize, minDensity, maxDensity, failTolerance,
            accelerationVariances, measurementNoiseVariances);

    // Размер шахматного шаблона.
    Size patternSize(patternCols - 1, patternRows - 1);

    // Дисперсии начального состояния камеры.
    vector<double> var({0.0001, 0.0001, 0.0001,
                        0., 0., 0., 0.,
                        0.0001, 0.0001, 0.0001,
                        0.008, 0.008, 0.008,
                       });

    // Инициализируем устройство видеопотока.
    VideoCapture cap;
    if (!mono_cli::openCapture(cap, capture))
        return 1;

    if (!capture.video) {

        cap.set(CAP_PROP_FRAME_WIDTH, frameSize.width);
        cap.set(CAP_PROP_FRAME_HEIGHT, frameSize.height);
    }

    // Создаём окно.
    string window = "MonoSLAM";
    bool windowWasVisible = false;
    if (!capture.headless)
        namedWindow(window, WINDOW_AUTOSIZE);

    Mat frame, gray;

    bool init = false;
    int frameCount = 0;
    int trackingFrames = 0;
    const double fps = cap.get(CAP_PROP_FPS) > 0 ? cap.get(CAP_PROP_FPS) : 30.0;
    cout << "Input: " << capture.source << ". Looking for "
         << patternCols - 1 << "x" << patternRows - 1 << " INNER corners to initialize." << endl;

    chrono::time_point<clock_> t0;

    for (;;) {

        if (capture.maxFrames && frameCount >= capture.maxFrames) {
            cerr << "Frame limit reached before map initialization." << endl;
            break;
        }
        if (!mono_cli::readFrame(cap, frame, capture.video)) {
            cerr << (capture.video ? "End of video before map initialization." :
                                     "Camera did not provide a valid frame.") << endl;
            break;
        }
        ++frameCount;
        if (frame.size() != frameSize) {
            cerr << "Frame size " << frame.size() << " does not match calibration "
                 << frameSize << ". Calibrate at the same resolution." << endl;
            return 1;
        }

        t0 = clock_::now();

        if (!capture.headless)
            imshow(window, frame);

        cvtColor(frame, gray, COLOR_BGR2GRAY);

        if ((init = map.initMap(gray, patternSize, squareSize, var)))
            break;

        if (!capture.headless && (waitKey(1) == 27 ||
                                  mono_cli::windowClosed(window, windowWasVisible)))
            break;
    }

    if (!init) {
        cerr << "Map not initialized. Show the entire checkerboard with the requested "
                "number of inner corners." << endl;
        return 1;
    }
    cout << "Map initialized with " << map.features.size() << " features." << endl;

    chrono::time_point<clock_> t1;
    bool trackingWasLost = false;

    for (;;) {
        if (capture.maxFrames && frameCount >= capture.maxFrames)
            break;

        cout << "Visible features: "
             << map.numVisibleFeatures << "/" << map.features.size() << endl;

        map.trackNewCandidates(gray);

        if (!mono_cli::readFrame(cap, frame, capture.video)) {

            cerr << "Could not read a valid camera frame; stopping MonoSLAM" << endl;
            break;
        }
        ++frameCount;
        if (frame.size() != frameSize) {
            cerr << "Frame resolution changed; stopping MonoSLAM." << endl;
            return 1;
        }

        t1 = clock_::now();
        const double dt = capture.video ? 1.0 / fps :
            chrono::duration_cast<seconds_>(t1 - t0).count();
        t0 = t1;

        cvtColor(frame, gray, COLOR_BGR2GRAY);
        cvtColor(gray, frame, COLOR_GRAY2RGB);

        map.predict(dt);
        map.update(gray, frame);
        ++trackingFrames;
        const bool trackingLost = map.numVisibleFeatures == 0;
        if (trackingLost && !trackingWasLost) {
            cerr << "Tracking lost: no matched features. Pose is not visually corrected. "
                    "This implementation does not add new map points; if all features "
                    "are removed, restart with the checkerboard to initialize a new map." << endl;
        } else if (!trackingLost && trackingWasLost) {
            cout << "Tracking recovered." << endl;
        }
        trackingWasLost = trackingLost;
        if (trackingLost && !capture.headless)
            putText(frame, "TRACKING LOST: no matched features", Point(10, 25),
                    FONT_HERSHEY_SIMPLEX, 0.55, Scalar(0, 0, 255), 1);

        if (!capture.headless)
            imshow(window, frame);

        if (!capture.headless && (waitKey(1) == 27 ||
                                  mono_cli::windowClosed(window, windowWasVisible)))
            break;
    }
    if (!capture.headless)
        destroyAllWindows();
    cout << "Processed " << frameCount << " frames; tracking updates: " << trackingFrames << endl;
    return 0;
}

bool getOptions(int argc, char *argv[], string& cameraFile, int& patternRows, int& patternCols,
                double& squareSize, mono_cli::CaptureOptions& capture) {
    vector<string> positional;
    for (int i = 1; i < argc; ++i) {
        if (string(argv[i]).find("--") == 0) {
            if (!mono_cli::captureOption(i, argc, argv, capture))
                return false;
        } else {
            positional.push_back(argv[i]);
        }
    }
    if (positional.size() != 4)
        return false;
    cameraFile = positional[0];
    return mono_cli::integer(positional[1], patternRows, 3) &&
           mono_cli::integer(positional[2], patternCols, 3) &&
           mono_cli::number(positional[3], squareSize) && squareSize > 0;
}

void printUsage(const char *execName) {

    cout << "Usage: " << execName << " camera.xml rows cols square_size [options]\n"
         << "rows/cols count SQUARES, not inner corners. square_size is in meters.\n"
         << "  --camera 0|/dev/videoN  Camera source (default: 0)\n"
         << "  --video PATH           Video file or image sequence pattern\n"
         << "  --headless             Do not create GUI windows\n"
         << "  --max-frames N         Stop after N frames\n"
         << "  --diagnostics          Print OpenCV GUI build info and session variables\n"
         << "  -h, --help             Show this help\n";
}

int main(int argc, char* argv[]) {
    try {
        return runMonoSLAM(argc, argv);
    } catch (const exception& error) {
        cerr << "MonoSLAM failed: " << error.what() << endl;
        return 1;
    }
}
