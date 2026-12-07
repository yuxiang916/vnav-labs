#pragma once
#include "tracking_core.h"
#include <iostream>
class FeatureTracker {
public:
  virtual ~FeatureTracker()=default;
  void trackFeatures(const cv::Mat&,const cv::Mat&,std::pair<std::vector<cv::KeyPoint>,std::vector<cv::KeyPoint>>* matched=nullptr);
  void printStats() const;
  TrackingStats lastStats() const{return last_;}
  void setOutputPrefix(const std::string& p){output_=p;}
protected:
  virtual void detectKeypoints(const cv::Mat&,std::vector<cv::KeyPoint>*) const=0;
  virtual void describeKeypoints(const cv::Mat&,std::vector<cv::KeyPoint>*,cv::Mat*) const=0;
  virtual void matchDescriptors(const cv::Mat&,const cv::Mat&,std::vector<std::vector<cv::DMatch>>*,std::vector<cv::DMatch>*) const=0;
  void inlierMaskComputation(const std::vector<cv::KeyPoint>&,const std::vector<cv::KeyPoint>&,std::vector<uchar>*) const;
private:
  TrackingStats last_,sum_;size_t samples_=0;std::string output_;
};
