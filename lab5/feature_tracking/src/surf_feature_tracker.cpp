#include "surf_feature_tracker.h"
SurfFeatureTracker::SurfFeatureTracker(){
  detector_=cv::xfeatures2d::SURF::create(400);
  descriptor_=detector_;
}
void SurfFeatureTracker::detectKeypoints(const cv::Mat& image,std::vector<cv::KeyPoint>* points) const{
  detector_->detect(grayImage(image),*points);
  
}
void SurfFeatureTracker::describeKeypoints(const cv::Mat& image,std::vector<cv::KeyPoint>* points,cv::Mat* descriptors) const{
  descriptor_->compute(grayImage(image),*points,*descriptors);
}
void SurfFeatureTracker::matchDescriptors(const cv::Mat& a,const cv::Mat& b,std::vector<std::vector<cv::DMatch>>* pairs,std::vector<cv::DMatch>* good) const{
  matchFeatureDescriptors(a,b,pairs,good);
}
