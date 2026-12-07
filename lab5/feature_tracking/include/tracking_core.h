#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/xfeatures2d.hpp>
#include <chrono>
#include <string>
#include <vector>
struct TrackingStats { double keypoints1=0,keypoints2=0,matches=0,good=0,inliers=0,ratio=0,milliseconds=0; };
inline cv::Mat grayImage(const cv::Mat& a){cv::Mat b;if(a.channels()==1)b=a;else cv::cvtColor(a,b,cv::COLOR_BGR2GRAY);return b;}
inline void matchFeatureDescriptors(const cv::Mat& a,const cv::Mat& b,std::vector<std::vector<cv::DMatch>>* matches,std::vector<cv::DMatch>* good){
  matches->clear();good->clear();if(a.empty()||b.rows<2)return;
  if(a.type()==CV_8U){cv::BFMatcher matcher(cv::NORM_HAMMING);matcher.knnMatch(a,b,*matches,2);}
  else{cv::FlannBasedMatcher matcher(cv::makePtr<cv::flann::KDTreeIndexParams>(5),cv::makePtr<cv::flann::SearchParams>(64));matcher.knnMatch(a,b,*matches,2);}
  for(const auto& p:*matches)if(p.size()==2&&p[0].distance<0.8f*p[1].distance)good->push_back(p[0]);
}
inline std::vector<uchar> fundamentalInliers(const std::vector<cv::Point2f>& a,const std::vector<cv::Point2f>& b){
  std::vector<uchar> mask(a.size(),0);if(a.size()<8||a.size()!=b.size())return mask;
  cv::Mat F=cv::findFundamentalMat(a,b,cv::FM_RANSAC,3.0,0.99,mask);
  if(F.empty()||mask.size()!=a.size())mask.assign(a.size(),0);return mask;
}
