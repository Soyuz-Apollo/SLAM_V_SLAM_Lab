// SPDX-License-Identifier: LGPL-2.1-or-later
#include <opencv2/opencv.hpp>
#include <iostream>

int main(int argc, char** argv) {
  if (argc!=2) return 1;
  const std::string dir=argv[1];
  const cv::Size size(320,240);
  cv::VideoWriter video(dir+"/board.avi",cv::VideoWriter::fourcc('M','J','P','G'),30,size);
  cv::VideoWriter blank(dir+"/blank.avi",cv::VideoWriter::fourcc('M','J','P','G'),30,size);
  if (!video.isOpened() || !blank.isOpened()) return 1;
  const cv::Mat K=(cv::Mat_<double>(3,3)<<300,0,160,0,300,120,0,0,1);
  cv::FileStorage xml(dir+"/camera.xml",cv::FileStorage::WRITE);
  xml << "Image_Size" << size << "Intrinsic_Matrix" << K
    << "Distortion_Coefficients" << cv::Mat::zeros(1,5,CV_64F);
  xml.release();
  for(int frame=0;frame<60;++frame) {
    cv::Mat image(size,CV_8UC3,cv::Scalar::all(180));
    for(int y=0;y<8;++y) for(int x=0;x<8;++x)
      cv::rectangle(image,{88+x*18,48+y*18,18,18},cv::Scalar::all((x+y)%2?255:0),cv::FILLED);
    if(frame>=50) image.setTo(cv::Scalar::all(0));
    video.write(image);
    blank.write(cv::Mat::zeros(size,CV_8UC3));
  }
  std::cout << "Generated metric checkerboard video and calibration\n";
}
