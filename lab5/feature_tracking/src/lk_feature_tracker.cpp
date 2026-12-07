#include "lk_feature_tracker.h"
#include <iostream>
#include <numeric>
void LKFeatureTracker::trackFeatures(const cv::Mat& frame){
  const cv::Mat current=grayImage(frame);
  if(previous_.empty()){previous_=current.clone();return;}
  const auto start=std::chrono::steady_clock::now();
  std::vector<cv::Point2f> a,b,back,p,q,detected;
  cv::goodFeaturesToTrack(previous_,a,1000,0.01,7,cv::Mat(),3,true,0.04);
  cv::goodFeaturesToTrack(current,detected,1000,0.01,7,cv::Mat(),3,true,0.04);
  std::vector<uchar> status,reverse;std::vector<float> errors,reverse_errors;
  if(!a.empty()){
    cv::calcOpticalFlowPyrLK(previous_,current,a,b,status,errors,cv::Size(21,21),3);
    cv::calcOpticalFlowPyrLK(current,previous_,b,back,reverse,reverse_errors,cv::Size(21,21),3);
    for(size_t i=0;i<a.size();++i)if(status[i]&&reverse[i]&&cv::norm(a[i]-back[i])<1.0&&b[i].x>=0&&b[i].y>=0&&b[i].x<current.cols&&b[i].y<current.rows){p.push_back(a[i]);q.push_back(b[i]);}
  }
  auto mask=fundamentalInliers(p,q);int n=std::accumulate(mask.begin(),mask.end(),0);
  last_={double(a.size()),double(detected.size()),double(a.size()),double(p.size()),double(n),p.empty()?0.:double(n)/p.size(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()};
  sum_.keypoints1+=last_.keypoints1;sum_.keypoints2+=last_.keypoints2;sum_.matches+=last_.matches;sum_.good+=last_.good;sum_.inliers+=last_.inliers;sum_.ratio+=last_.ratio;sum_.milliseconds+=last_.milliseconds;++samples_;
  if(!output_.empty()){
    cv::Mat view;cv::cvtColor(current,view,cv::COLOR_GRAY2BGR);
    for(size_t i=0;i<p.size();++i){auto color=mask[i]?cv::Scalar(0,255,0):cv::Scalar(0,0,255);cv::line(view,p[i],q[i],color,1);cv::circle(view,q[i],2,color,-1);}
    cv::imwrite(output_+"_tracks.png",view);
  }
  previous_=current.clone();
}
void LKFeatureTracker::printStats() const{
  if(samples_)std::cout<<"LK samples="<<samples_<<" matches="<<sum_.matches/samples_<<" good="<<sum_.good/samples_<<" inliers="<<sum_.inliers/samples_<<" ratio="<<sum_.ratio/samples_<<std::endl;
}
