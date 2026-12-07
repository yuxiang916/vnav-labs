#pragma once
#include "tracking_core.h"
class LKFeatureTracker {
public:
  void trackFeatures(const cv::Mat& frame);
  TrackingStats lastStats() const{return last_;}
  void setOutputPrefix(const std::string& p){output_=p;}
  void printStats() const;
private:
  cv::Mat previous_;TrackingStats last_,sum_;size_t samples_=0;std::string output_;
};
