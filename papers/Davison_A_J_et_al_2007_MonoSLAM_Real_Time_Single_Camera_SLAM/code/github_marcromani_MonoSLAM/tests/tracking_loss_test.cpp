#include <iostream>
#include <stdexcept>

#include <opencv2/imgproc.hpp>

#include "map.hpp"

namespace {

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

cv::Mat board() {
    cv::Mat image(480, 640, CV_8UC1, cv::Scalar(230));
    for (int row = 0; row < 8; ++row)
        for (int col = 0; col < 8; ++col)
            cv::rectangle(image, cv::Rect(200 + 30 * col, 120 + 30 * row, 30, 30),
                          cv::Scalar((row + col) % 2 ? 255 : 0), cv::FILLED);
    return image;
}

Map makeMap(const cv::Mat& image) {
    const cv::Mat K = (cv::Mat_<double>(3, 3) << 700, 0, 320, 0, 720, 240, 0, 0, 1);
    const cv::Mat distortion = cv::Mat::zeros(1, 5, CV_64F);
    const cv::Mat acceleration = (cv::Mat_<double>(6, 1) << .025, .025, .025, .6, .6, .6);
    const cv::Mat noise = (cv::Mat_<double>(2, 1) << 9, 9);
    Map map(K, distortion, image.size(), 22, 8, 18, .5, acceleration, noise);
    const std::vector<double> variance{
        .0001, .0001, .0001, 0, 0, 0, 0, .0001, .0001, .0001, .008, .008, .008};
    require(map.initMap(image, cv::Size(7, 7), .0335, variance), "Cannot initialize test board");
    return map;
}

void dimensions(const Map& map) {
    const int expected = 13 + 3 * static_cast<int>(map.features.size());
    require(map.x.rows == expected && map.x.cols == 1, "Feature/state size mismatch");
    require(map.P.rows == expected && map.P.cols == expected, "Feature/covariance size mismatch");
}

void update(Map& map, const cv::Mat& image) {
    cv::Mat color;
    cv::cvtColor(image, color, cv::COLOR_GRAY2BGR);
    map.update(image, color);
}

} // namespace

int main() {
    try {
        const cv::Mat image = board();
        Map lost = makeMap(image);
        const cv::Mat point = lost.x.rowRange(13, 16).clone();
        const Feature& first = lost.features[0];
        int u = -1, v = -1;
        const cv::Mat shifted = first.t + (cv::Mat_<double>(3, 1) << 100, 0, 0);
        require(lost.camera.warpPatch(point, first.normal, image, first.roi, first.R,
                                     first.t, first.R, shifted, u, v).empty(),
                "A patch projected outside the frame must be rejected");
        require(lost.camera.warpPatch(point, first.normal, cv::Mat(), first.roi,
                                     first.R, first.t, first.R, first.t, u, v).empty(),
                "An empty reference view must be rejected");
        const cv::Mat cameraCovariance = lost.P(cv::Rect(0, 0, 13, 13)).clone();
        // An unrenderable patch must be a failed measurement, not a cvtColor input.
        for (auto& feature : lost.features)
            feature.image = cv::Mat::zeros(image.size(), image.type());
        update(lost, image);
        require(lost.numVisibleFeatures == 0, "Empty patches should not match");
        dimensions(lost);
        update(lost, image);
        require(lost.features.empty(), "Repeatedly failed features should be removed");
        dimensions(lost);
        require(cv::norm(lost.P - cameraCovariance) == 0, "Camera covariance changed during pruning");
        update(lost, image);
        dimensions(lost);

        Map partial = makeMap(image);
        const cv::Mat survivingPositions = partial.x.rowRange(16, partial.x.rows).clone();
        partial.features[0].image = cv::Mat::zeros(image.size(), image.type());
        update(partial, image);
        update(partial, image);
        require(partial.features.size() == 4, "Expected one failed feature to be removed");
        dimensions(partial);
        require(cv::norm(partial.x.rowRange(13, partial.x.rows) - survivingPositions) < 1e-10,
                "Surviving features no longer match their state blocks");
        update(partial, image);
        dimensions(partial);
        std::cout << "PASS: empty templates, partial and complete feature loss." << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Tracking loss regression: " << error.what() << std::endl;
        return 1;
    }
}
