#include "fast_feature_tracker.h"
FastFeatureTracker::FastFeatureTracker(){
  detector_=cv::FastFeatureDetector::create(20,true);
  descriptor_=cv::xfeatures2d::BriefDescriptorExtractor::create(32);
}
void FastFeatureTracker::detectKeypoints(const cv::Mat& image,std::vector<cv::KeyPoint>* points) const{
  detector_->detect(grayImage(image),*points);
  cv::KeyPointsFilter::retainBest(*points,1500);
}
void FastFeatureTracker::describeKeypoints(const cv::Mat& image,std::vector<cv::KeyPoint>* points,cv::Mat* descriptors) const{
  descriptor_->compute(grayImage(image),*points,*descriptors);
}
void FastFeatureTracker::matchDescriptors(const cv::Mat& a,const cv::Mat& b,std::vector<std::vector<cv::DMatch>>* pairs,std::vector<cv::DMatch>* good) const{
  matchFeatureDescriptors(a,b,pairs,good);
}
