#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include <opencv2/calib3d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

int main(int argc, char* argv[]) {
    if (argc != 2)
        return 1;
    const std::string directory = argv[1];
    const cv::Size size(640, 480);
    const cv::Mat K = (cv::Mat_<double>(3, 3) << 700, 0, 320, 0, 720, 240, 0, 0, 1);
    const cv::Mat distortion = cv::Mat::zeros(1, 5, CV_64F);
    const double square = 0.0335;

    for (int view = 0; view < 18; ++view) {
        cv::Mat image(size, CV_8UC3, cv::Scalar(230, 230, 230));
        const cv::Vec3d rotation(0.22 * std::sin(view * 0.6),
                                0.25 * std::cos(view * 0.5), 0.08 * std::sin(view * 0.4));
        const cv::Vec3d translation(-0.134 + 0.025 * std::sin(view * 0.8),
                                   -0.134 + 0.02 * std::cos(view * 0.6),
                                   0.65 + 0.05 * std::sin(view * 0.3));
        for (int row = 0; row < 8; ++row) {
            for (int col = 0; col < 8; ++col) {
                const std::vector<cv::Point3d> corners{
                    {col * square, row * square, 0},
                    {(col + 1) * square, row * square, 0},
                    {(col + 1) * square, (row + 1) * square, 0},
                    {col * square, (row + 1) * square, 0}};
                std::vector<cv::Point2d> projected;
                cv::projectPoints(corners, rotation, translation, K, distortion, projected);
                std::vector<cv::Point> polygon;
                for (const auto& point : projected)
                    polygon.emplace_back(cvRound(point.x * 16), cvRound(point.y * 16));
                const int intensity = (row + col) % 2 ? 255 : 0;
                cv::fillConvexPoly(image, polygon, cv::Scalar::all(intensity), cv::LINE_AA, 4);
            }
        }
        if (!cv::imwrite(directory + cv::format("/frame_%03d.png", view), image))
            return 1;
    }
    for (int view = 18; view < 22; ++view)
        cv::imwrite(directory + cv::format("/frame_%03d.png", view),
                    cv::Mat::zeros(size, CV_8UC3));
    cv::imwrite(directory + "/blank_000.png", cv::Mat::zeros(size, CV_8UC3));
    cv::FileStorage fs(directory + "/reference.xml", cv::FileStorage::WRITE);
    fs << "Image_Size" << size;
    fs << "Intrinsic_Matrix" << K;
    fs << "Distortion_Coefficients" << distortion;
    fs.release();
    std::cout << "Generated 18 checkerboard views, 4 occluded frames and a reference calibration."
              << std::endl;
}
