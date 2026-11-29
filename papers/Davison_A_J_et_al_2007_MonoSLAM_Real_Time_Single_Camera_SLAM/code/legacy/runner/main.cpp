// SPDX-License-Identifier: LGPL-2.1-or-later
#include "MonoSLAM/monoslaminterface.h"
#include "MonoSLAM/model_creators.h"
#include "live_initialization.hpp"
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <unistd.h>

namespace {
std::string absolute(const std::string& path) {
  std::unique_ptr<char, decltype(&std::free)> resolved(realpath(path.c_str(), nullptr), &std::free);
  if (!resolved) throw std::runtime_error("Cannot resolve path: " + path);
  return resolved.get();
}

struct Options {
  std::string settings, sequence, video, camera, csv, calibration;
  bool headless = false;
  int max_frames = 0;
  double fps = 30;
  int cols = 8, rows = 8;
  double square = 0.036;
};

void help() {
  std::cout << "Author's MonoSLAM / SceneLib 1.0, OpenCV runner\n"
    "  --settings FILE --sequence DIRECTORY [--headless] [--max-frames N]\n"
    "  --settings FILE --video FILE | --camera INDEX_OR_DEVICE\n"
    "  --calibration camera.xml --camera INDEX_OR_DEVICE [--cols 8 --rows 8 --square 0.036]\n"
    "  --calibration camera.xml --video FILE (checkerboard in first frames)\n"
    "  Board dimensions count SQUARES, not inner corners. Square size is in metres.\n"
    "  --fps N (default 30; sequence timestep, or live fallback)\n"
    "  --csv FILE (poses in SceneLib coordinates and map statistics)\n"
    "Keys: Esc/q quit, Space pause/resume.\n";
}

Options parse(int argc, char** argv) {
  Options o;
  for (int i = 1; i < argc; ++i) {
    const std::string flag = argv[i];
    if (flag == "--headless") { o.headless = true; continue; }
    if (i + 1 == argc) throw std::runtime_error("Missing value: " + flag);
    const std::string value = argv[++i];
    if (flag == "--settings") o.settings = absolute(value);
    else if (flag == "--calibration") o.calibration = absolute(value);
    else if (flag == "--sequence") o.sequence = absolute(value);
    else if (flag == "--video") o.video = absolute(value);
    else if (flag == "--camera") o.camera = value;
    else if (flag == "--csv") o.csv = value;
    else if (flag == "--cols") { size_t n; o.cols = std::stoi(value, &n); if(n != value.size()) throw std::runtime_error("Invalid columns"); }
    else if (flag == "--rows") { size_t n; o.rows = std::stoi(value, &n); if(n != value.size()) throw std::runtime_error("Invalid rows"); }
    else if (flag == "--square") { size_t n; o.square = std::stod(value, &n); if(n != value.size()) throw std::runtime_error("Invalid square size"); }
    else if (flag == "--fps") { size_t n; o.fps = std::stod(value, &n); if(n != value.size()) throw std::runtime_error("Invalid fps"); }
    else if (flag == "--max-frames") { size_t n; o.max_frames = std::stoi(value, &n); if(n != value.size()) throw std::runtime_error("Invalid frame count"); }
    else throw std::runtime_error("Unknown argument: " + flag);
  }
  if (int(!o.settings.empty()) + int(!o.calibration.empty()) != 1 ||
      int(!o.sequence.empty()) + int(!o.video.empty()) + int(!o.camera.empty()) != 1)
    throw std::runtime_error("Provide either --settings or --calibration and exactly one input source; see --help");
  if (!o.calibration.empty() && !o.sequence.empty()) throw std::runtime_error("Calibration mode accepts --camera or --video");
  if (o.cols<3 || o.rows<3 || o.cols>100 || o.rows>100 || !std::isfinite(o.square) || o.square<=0)
    throw std::runtime_error("Invalid board dimensions or square size");
  if (o.max_frames < 0 || !std::isfinite(o.fps) || o.fps <= 0)
    throw std::runtime_error("Frame count must be nonnegative; fps must be positive and finite");
  return o;
}

class ConfigDirectory {
  std::string previous;
public:
  explicit ConfigDirectory(const std::string& config) : previous(absolute(".")) {
    const auto directory = config.substr(0, config.find_last_of('/'));
    if (chdir(directory.c_str()) != 0) throw std::runtime_error("Cannot enter settings directory");
  }
  ~ConfigDirectory() {
    if (chdir(previous.c_str()) != 0) std::cerr << "Could not restore working directory\n";
  }
};

int run(const Options& o) {
  std::ofstream csv;
  if (!o.csv.empty()) {
    csv.open(o.csv);
    if (!csv) throw std::runtime_error("Cannot create CSV: " + o.csv);
    csv << "frame,time,x,y,z,qw,qx,qy,qz,features,partial,matched\n" << std::setprecision(12);
  }
  std::vector<cv::String> files;
  original_runner::Calibration calibration(o.calibration);
  original_runner::BoardInitialization initialization;
  cv::VideoCapture capture;
  if (!o.sequence.empty()) {
    cv::glob(o.sequence + "/rawoutput*.pgm", files);
    if (files.empty()) throw std::runtime_error("No rawoutput*.pgm frames in sequence");
  } else if (!o.video.empty()) capture.open(o.video);
  else {
    const bool index = o.camera.find_first_not_of("0123456789") == std::string::npos;
    if (index) capture.open(std::stoi(o.camera));
    else capture.open(o.camera, cv::CAP_V4L2);
  }
  if (files.empty() && !capture.isOpened()) throw std::runtime_error("Cannot open video/camera");

  std::string settings=o.settings;
  cv::Mat pending;
  if (!o.calibration.empty()) {
    if (!o.camera.empty()) {
      capture.set(cv::CAP_PROP_FRAME_WIDTH, calibration.size.width);
      capture.set(cv::CAP_PROP_FRAME_HEIGHT, calibration.size.height);
    }
    const int limit=o.max_frames ? o.max_frames : 600;
    std::cout << "Waiting for " << o.cols-1 << 'x' << o.rows-1 << " INNER corners; square=" << o.square << " m" << std::endl;
    for (int attempt=0; attempt<limit; ++attempt) {
      if (!capture.read(pending) || pending.empty()) throw std::runtime_error("Input ended before board initialization");
      auto gray=calibration.prepare(pending);
      std::vector<cv::Point2f> corners;
      if (cv::findChessboardCorners(gray, {o.cols-1,o.rows-1}, corners,
          cv::CALIB_CB_ADAPTIVE_THRESH | cv::CALIB_CB_NORMALIZE_IMAGE)) {
        cv::cornerSubPix(gray, corners, {5,5}, {-1,-1},
          {cv::TermCriteria::EPS | cv::TermCriteria::COUNT,30,0.01});
        settings=initialization.create(gray,calibration,corners,o.cols,o.rows,o.square);
        break;
      }
      if (!o.headless) {
        cv::imshow("MonoSLAM SceneLib 1.0",gray);
        const int key=cv::waitKey(1)&255;
        if (key==27 || key=='q') return 0;
      }
    }
    if (settings.empty()) throw std::runtime_error("No checkerboard found within initialization frame limit");
  }
  ConfigDirectory directory(settings);
  {
    std::ifstream stream(settings);
    Settings config(stream);
    for(int i=1; ; ++i) {
      const auto* section=config.get_section("KnownFeature"+std::to_string(i));
      if(!section) break;
      const auto name=section->get_entry("Identifier");
      const auto patch=cv::imread(name,cv::IMREAD_GRAYSCALE);
      if(patch.empty() || patch.size()!=cv::Size(11,11))
        throw std::runtime_error("Initial feature patch must be a readable 11x11 image: "+name);
    }
  }
  MonoSLAM_Motion_Model_Creator motion;
  MonoSLAM_Feature_Measurement_Model_Creator measurement;
  MonoSLAMInterface slam(settings, &motion, &measurement, nullptr,
    10, 12, 1, 0.5, 5.0, 100, 0.3, 20, 0.05, 10);
  const auto initial = slam.GetNumberOfFeatures();
  if (!initial) throw std::runtime_error("Configuration has no known initial features");
  const int width = slam.GetCameraWidth(), height = slam.GetCameraHeight();
  VW::ImageMono<unsigned char> image(width, height);
  if (capture.isOpened()) { capture.set(cv::CAP_PROP_FRAME_WIDTH, width); capture.set(cv::CAP_PROP_FRAME_HEIGHT, height); }

  unsigned max_features = initial, max_full = initial, matched_frames = 0;
  int frame = 0;
  double previous_time = 0;
  double elapsed = 0;
  bool paused = false, stop = false;
  bool was_lost = false;
  while (!stop && (!o.max_frames || frame < o.max_frames)) {
    cv::Mat input, gray;
    if (!files.empty()) {
      if (frame == int(files.size())) break;
      input = cv::imread(files[frame], cv::IMREAD_GRAYSCALE);
      if (input.empty()) throw std::runtime_error("Unreadable sequence frame: " + std::string(files[frame]));
    } else if (!pending.empty()) { input=pending; pending.release(); }
    else if (!capture.read(input) || input.empty()) {
      if (!o.camera.empty()) throw std::runtime_error("Camera returned an empty frame; recording stopped");
      break;
    }
    if (input.cols != width || input.rows != height)
      throw std::runtime_error("Image size does not match CameraParameters; do not silently resize calibrated frames");
    gray = calibration.prepare(input);
    for (int y = 0; y < height; ++y)
      for (int x = 0; x < width; ++x) image.SetPixel(x, y, gray.at<unsigned char>(y,x));

    double dt = 1.0 / o.fps;
    const double now = cv::getTickCount() / cv::getTickFrequency();
    if (!o.camera.empty() && previous_time > 0) dt = now - previous_time;
    previous_time = now;
    if (dt > 0.5) throw std::runtime_error("Live frame gap exceeds 0.5 s; cannot safely continue EKF");
    if (frame>0) elapsed += dt;
    slam.GetRobotNoConst()->load_new_image(&image);
    slam.GoOneStep(&image, dt, true);
    const auto& state = slam.GetScene()->get_xv();
    for (unsigned j = 0; j < state.Size(); ++j)
      if (!std::isfinite(state[j])) throw std::runtime_error("Nonfinite camera state");
    const auto n=slam.GetScene()->get_total_state_size();
    VNL::Vector<double> total(n);
    VNL::Matrix<double> covariance(n,n);
    slam.GetSceneNoConst()->construct_total_state_and_covariance(total,covariance);
    for(unsigned r=0;r<n;++r) {
      if(!std::isfinite(total[r])) throw std::runtime_error("Nonfinite map state");
      for(unsigned c=0;c<n;++c)
        if(!std::isfinite(covariance(r,c))) throw std::runtime_error("Nonfinite EKF covariance");
    }
    const unsigned count = slam.GetNumberOfFeatures();
    const unsigned partial = slam.GetNumberOfPartiallyInitialisedFeatures();
    const unsigned matched = slam.GetNumberOfMatchedFeatures();
    if (matched==0 && !was_lost)
      std::cerr << "Tracking lost: pose is only predicted, not visually corrected; no global relocalization is available.\n";
    if (matched>0 && was_lost) std::cout << "Visual measurements recovered.\n";
    was_lost=matched==0;
    max_features = std::max(max_features, count);
    max_full = std::max(max_full, count - partial);
    matched_frames += matched > 0;
    if (csv.is_open()) {
      csv << frame << ',' << elapsed;
      for (unsigned j = 0; j < 7; ++j) csv << ',' << state[j];
      csv << ',' << count << ',' << partial << ',' << matched << '\n';
      if (!csv) throw std::runtime_error("CSV write failed");
    }
    if (frame % 30 == 0) std::cout << "Frame " << frame << ": full=" << count-partial
      << " partial=" << partial << " matched=" << matched << std::endl;
    if (!o.headless) {
      cv::Mat view;
      cv::cvtColor(gray, view, cv::COLOR_GRAY2BGR);
      for (auto* feature : slam.GetScene()->get_feature_list()) {
        if (!feature->get_successful_measurement_flag()) continue;
        const auto& h = feature->get_h();
        if (h.Size() == 2 && std::isfinite(h[0]) && std::isfinite(h[1]))
          cv::circle(view, cv::Point(cvRound(h[0]), cvRound(h[1])), 4, cv::Scalar(0,220,0), 1);
      }
      cv::putText(view, "Map " + std::to_string(count-partial) + " + " + std::to_string(partial)
        + " depth hypotheses; matched " + std::to_string(matched), {8,18}, cv::FONT_HERSHEY_SIMPLEX, 0.4, {0,240,240}, 1);
      cv::imshow("MonoSLAM SceneLib 1.0", view);
      do {
        const int key = cv::waitKey(paused ? 30 : 1) & 255;
        if (key == 27 || key == 'q') { stop = true; break; }
        if (key == ' ' && o.camera.empty()) paused = !paused;
        if (cv::getWindowProperty("MonoSLAM SceneLib 1.0", cv::WND_PROP_VISIBLE) == 0) { stop = true; break; }
      } while(paused);
    }
    ++frame;
  }
  if(csv.is_open()) { csv.close(); if(!csv) throw std::runtime_error("CSV flush failed"); }
  if (!o.headless) cv::destroyAllWindows();
  if (frame == 0) throw std::runtime_error("Input contained no frames");
  std::cout << "SUMMARY frames=" << frame << " initial=" << initial << " max_features=" << max_features
    << " max_full=" << max_full << " matched_frames=" << matched_frames << std::endl;
  return 0;
}
}

int main(int argc, char** argv) {
  try {
    if (argc == 1 || (argc == 2 && std::string(argv[1]) == "--help")) { help(); return 0; }
    return run(parse(argc, argv));
  } catch (const std::exception& e) {
    std::cerr << "MonoSLAM original failed: " << e.what() << '\n';
    return 1;
  }
}
