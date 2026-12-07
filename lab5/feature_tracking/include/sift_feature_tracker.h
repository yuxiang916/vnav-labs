#pragma once
#include "feature_tracker.h"
class SiftFeatureTracker: public FeatureTracker {
public:
  SiftFeatureTracker();
protected:
  void detectKeypoints(const cv::Mat&,std::vector<cv::KeyPoint>*) const override;
  void describeKeypoints(const cv::Mat&,std::vector<cv::KeyPoint>*,cv::Mat*) const override;
  void matchDescriptors(const cv::Mat&,const cv::Mat&,std::vector<std::vector<cv::DMatch>>*,std::vector<cv::DMatch>*) const override;
private:
  cv::Ptr<cv::Feature2D> detector_,descriptor_;
};
