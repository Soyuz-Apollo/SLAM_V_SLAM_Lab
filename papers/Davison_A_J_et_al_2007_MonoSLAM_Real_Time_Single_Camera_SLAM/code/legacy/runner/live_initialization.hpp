// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <opencv2/opencv.hpp>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <unistd.h>

namespace original_runner {
struct Calibration {
  cv::Size size;
  cv::Mat K, distortion;
  explicit Calibration(const std::string& path) {
    if (path.empty()) return;
    cv::FileStorage file(path, cv::FileStorage::READ);
    if (!file.isOpened()) throw std::runtime_error("Cannot read calibration XML");
    file["Image_Size"] >> size;
    file["Intrinsic_Matrix"] >> K;
    file["Distortion_Coefficients"] >> distortion;
    if (size.width <= 0 || size.height <= 0 || K.rows != 3 || K.cols != 3 ||
        K.channels() != 1 || distortion.empty() || distortion.channels() != 1)
      throw std::runtime_error("Invalid calibration: expected Image_Size, Intrinsic_Matrix, Distortion_Coefficients");
    K.convertTo(K, CV_64F);
    distortion.convertTo(distortion, CV_64F);
    const auto n = distortion.total();
    if ((n != 4 && n != 5 && n != 8 && n != 12 && n != 14) ||
        !cv::checkRange(K) || !cv::checkRange(distortion) ||
        K.at<double>(0,0) <= 0 || K.at<double>(1,1) <= 0 ||
        K.at<double>(0,1) != 0 || K.at<double>(1,0) != 0 ||
        K.at<double>(2,0) != 0 || K.at<double>(2,1) != 0 || K.at<double>(2,2) != 1)
      throw std::runtime_error("Invalid pinhole calibration values");
  }
  cv::Mat prepare(const cv::Mat& input) const {
    cv::Mat gray, result;
    if (input.channels() == 1) gray = input;
    else cv::cvtColor(input, gray, cv::COLOR_BGR2GRAY);
    if (K.empty()) return gray;
    if (input.size() != size) throw std::runtime_error("Input size differs from calibration; recalibrate at this resolution");
    cv::undistort(gray, result, K, distortion, K);
    return result;
  }
};

// A metric board seeds four known points; all later mapping is SceneLib's.
class BoardInitialization {
  std::string directory;
public:
  ~BoardInitialization() {
    if (directory.empty()) return;
    for (int i=0; i<4; ++i) unlink((directory+"/patch"+std::to_string(i)+".pgm").c_str());
    unlink((directory+"/state.ini").c_str());
    rmdir(directory.c_str());
  }
  std::string create(const cv::Mat& gray, const Calibration& c,
                     const std::vector<cv::Point2f>& corners, int cols, int rows, double square) {
    std::vector<cv::Point3f> points;
    for (int y=0; y<rows-1; ++y)
      for (int x=0; x<cols-1; ++x) points.emplace_back(x*square,y*square,0);
    cv::Mat rvec, tvec, rotation;
    if (!cv::solvePnP(points, corners, c.K, cv::noArray(), rvec, tvec))
      throw std::runtime_error("Could not estimate initial checkerboard pose");
    cv::Rodrigues(rvec, rotation);
    std::vector<cv::Point2f> projected;
    cv::projectPoints(points, rvec, tvec, c.K, cv::noArray(), projected);
    if (cv::norm(corners, projected, cv::NORM_L2)/std::sqrt(double(points.size())) > 2)
      throw std::runtime_error("Checkerboard pose reprojection error exceeds 2 pixels");
    char pattern[] = "/tmp/monoslam-original-XXXXXX";
    const char* path = mkdtemp(pattern);
    if (!path) throw std::runtime_error("Cannot create temporary initialization directory");
    directory = path;
    std::ofstream out(directory+"/state.ini");
    if (!out) throw std::runtime_error("Cannot create initialization settings");
    out << std::setprecision(17)
      << "[Models]\nMotionModel=IMPULSE_THREED\nNewFeatureMeasurementModel=CAMERA_WIDE_LINE_INIT\n"
      << "[CAMERA_WIDE_POINT]\nCamera=RECTIFIED_CAMERA\n"
      << "[CAMERA_WIDE_LINE_INIT]\nCamera=RECTIFIED_CAMERA\n"
      << "[RECTIFIED_CAMERA]\nCameraParameters=" << gray.cols << ' ' << gray.rows << ' '
      << c.K.at<double>(0,2) << ' ' << c.K.at<double>(1,2) << ' '
      << c.K.at<double>(0,0) << ' ' << c.K.at<double>(1,1) << " 0 1\n"
      << "[IMPULSE_THREED]\n[InitialState]\nMotionModel=IMPULSE_THREED\n"
      << "xv=0 0 0 1 0 0 0 0 0 0 0 0 0\nPxx=";
    for(int r=0;r<13;++r) {
      for(int col=0;col<13;++col) out << ((r==col && r<3)?0.0004:0.0) << ' ';
      out << '\n';
    }
    const int indices[] = {0,cols-2,(rows-2)*(cols-1),int(points.size())-1};
    for(int j=0;j<4;++j) {
      const int idx=indices[j];
      const int x=cvRound(corners[idx].x), y=cvRound(corners[idx].y);
      if (x<5 || y<5 || x+5>=gray.cols || y+5>=gray.rows)
        throw std::runtime_error("Checkerboard corner too close to image border");
      const auto patch=directory+"/patch"+std::to_string(j)+".pgm";
      if (!cv::imwrite(patch,gray(cv::Rect(x-5,y-5,11,11)))) throw std::runtime_error("Cannot write seed patch");
      cv::Mat p=(cv::Mat_<double>(3,1)<<points[idx].x,points[idx].y,points[idx].z);
      cv::Mat pc=rotation*p+tvec;
      // SceneLib projects with negative fx/fy: rotate OpenCV axes by pi around z.
      out << "[KnownFeature" << j+1 << "]\nFeatureMeasurementModel=CAMERA_WIDE_POINT\nIdentifier="
        << patch << "\nyi=" << -pc.at<double>(0) << ' ' << -pc.at<double>(1) << ' ' << pc.at<double>(2)
        << "\nxp_orig=0 0 0 1 0 0 0\n";
    }
    out.close();
    if (!out) throw std::runtime_error("Cannot save initialization settings");
    return directory+"/state.ini";
  }
};
}
