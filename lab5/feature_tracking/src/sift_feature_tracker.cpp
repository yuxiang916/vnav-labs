#include "sift_feature_tracker.h"
SiftFeatureTracker::SiftFeatureTracker(){
  detector_=cv::SIFT::create();
  descriptor_=detector_;
}
void SiftFeatureTracker::detectKeypoints(const cv::Mat& image,std::vector<cv::KeyPoint>* points) const{
  detector_->detect(grayImage(image),*points);
  
}
void SiftFeatureTracker::describeKeypoints(const cv::Mat& image,std::vector<cv::KeyPoint>* points,cv::Mat* descriptors) const{
  descriptor_->compute(grayImage(image),*points,*descriptors);
}
void SiftFeatureTracker::matchDescriptors(const cv::Mat& a,const cv::Mat& b,std::vector<std::vector<cv::DMatch>>* pairs,std::vector<cv::DMatch>* good) const{
  matchFeatureDescriptors(a,b,pairs,good);
}
