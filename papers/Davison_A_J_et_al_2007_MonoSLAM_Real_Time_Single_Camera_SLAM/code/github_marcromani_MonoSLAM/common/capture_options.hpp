#ifndef MONOSLAM_CAPTURE_OPTIONS_HPP
#define MONOSLAM_CAPTURE_OPTIONS_HPP

#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

#include <opencv2/highgui.hpp>
#include <opencv2/videoio.hpp>

namespace mono_cli {

struct CaptureOptions {
    std::string source = "0";
    bool video = false;
    bool headless = false;
    int maxFrames = 0;
};

inline bool integer(const std::string& text, int& value, int minimum = 1) {
    char* end = nullptr;
    errno = 0;
    const long parsed = std::strtol(text.c_str(), &end, 10);
    if (text.empty() || end == text.c_str() || *end || errno == ERANGE ||
        parsed < minimum || parsed > INT_MAX)
        return false;
    value = static_cast<int>(parsed);
    return true;
}

inline bool number(const std::string& text, double& value, double minimum = 0.0) {
    char* end = nullptr;
    errno = 0;
    value = std::strtod(text.c_str(), &end);
    return !text.empty() && end != text.c_str() && !*end && errno != ERANGE &&
           std::isfinite(value) && value >= minimum;
}

inline bool helpRequested(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i)
        if (std::string(argv[i]) == "-h" || std::string(argv[i]) == "--help")
            return true;
    return false;
}

inline bool diagnosticsRequested(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--diagnostics") {
            std::cout << cv::getBuildInformation() << std::endl;
            for (const char* key : {"DISPLAY", "WAYLAND_DISPLAY", "XDG_SESSION_TYPE",
                                    "QT_QPA_PLATFORM"}) {
                const char* value = std::getenv(key);
                std::cout << key << "=" << (value ? value : "(unset)") << std::endl;
            }
            return true;
        }
    }
    return false;
}

inline bool captureOption(int& i, int argc, char* argv[], CaptureOptions& options) {
    const std::string key = argv[i];
    if (key == "--headless") {
        options.headless = true;
        return true;
    }
    if (key != "--camera" && key != "--video" && key != "--max-frames") {
        std::cerr << "Unknown option: " << key << std::endl;
        return false;
    }
    if (++i >= argc) {
        std::cerr << "Missing value for " << key << std::endl;
        return false;
    }
    const std::string value = argv[i];
    if (key == "--max-frames") {
        if (!integer(value, options.maxFrames)) {
            std::cerr << "--max-frames must be a positive integer" << std::endl;
            return false;
        }
    } else {
        int cameraIndex;
        if (key == "--camera" && !integer(value, cameraIndex, 0) &&
            value.find("/dev/video") != 0) {
            std::cerr << "--camera expects a non-negative index or /dev/videoN" << std::endl;
            return false;
        }
        if (value.empty())
            return false;
        options.source = value;
        options.video = key == "--video";
    }
    return true;
}

inline bool openCapture(cv::VideoCapture& cap, const CaptureOptions& options) {
    int index;
    if (!options.video && integer(options.source, index, 0))
        cap.open(index);
    else
        cap.open(options.source);
    if (!cap.isOpened()) {
        std::cerr << "Could not open " << (options.video ? "video " : "camera ")
                  << options.source << std::endl;
        return false;
    }
    return true;
}

inline bool readFrame(cv::VideoCapture& cap, cv::Mat& frame, bool video) {
    for (int attempt = 0; attempt < (video ? 1 : 30); ++attempt) {
        if (cap.read(frame) && !frame.empty())
            return true;
        frame.release();
        if (!video)
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return false;
}

inline bool guiAvailable(const CaptureOptions& options) {
#ifdef __linux__
    if (!options.headless && !std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) {
        std::cerr << "No graphical session. Use --headless for video processing, "
                     "or run from a desktop terminal with DISPLAY configured." << std::endl;
        return false;
    }
#endif
    return true;
}

inline bool updateWindowVisibility(double visibility, bool& wasVisible) {
    if (visibility > 0)
        wasVisible = true;
    // Initial 0 and unsupported -1 are not a user closing an established window.
    return wasVisible && visibility == 0.0;
}

inline bool windowClosed(const std::string& name, bool& wasVisible) {
    try {
        return updateWindowVisibility(cv::getWindowProperty(name, cv::WND_PROP_VISIBLE),
                                      wasVisible);
    } catch (const cv::Exception&) {
        return false;
    }
}

} // namespace mono_cli

#endif
