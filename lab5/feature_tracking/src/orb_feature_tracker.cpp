#include "orb_feature_tracker.h"
OrbFeatureTracker::OrbFeatureTracker(){
  detector_=cv::ORB::create(1000);
  descriptor_=detector_;
}
void OrbFeatureTracker::detectKeypoints(const cv::Mat& image,std::vector<cv::KeyPoint>* points) const{
  detector_->detect(grayImage(image),*points);
  
}
void OrbFeatureTracker::describeKeypoints(const cv::Mat& image,std::vector<cv::KeyPoint>* points,cv::Mat* descriptors) const{
  descriptor_->compute(grayImage(image),*points,*descriptors);
}
void OrbFeatureTracker::matchDescriptors(const cv::Mat& a,const cv::Mat& b,std::vector<std::vector<cv::DMatch>>* pairs,std::vector<cv::DMatch>* good) const{
  matchFeatureDescriptors(a,b,pairs,good);
}
