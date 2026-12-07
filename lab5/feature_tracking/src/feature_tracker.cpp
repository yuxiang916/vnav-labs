#include "feature_tracker.h"
#include <numeric>
void FeatureTracker::trackFeatures(const cv::Mat& first,const cv::Mat& second,std::pair<std::vector<cv::KeyPoint>,std::vector<cv::KeyPoint>>* matched){
  const auto start=std::chrono::steady_clock::now();const cv::Mat a=grayImage(first),b=grayImage(second);
  std::vector<cv::KeyPoint> k1,k2;cv::Mat d1,d2;
  detectKeypoints(a,&k1);detectKeypoints(b,&k2);describeKeypoints(a,&k1,&d1);describeKeypoints(b,&k2,&d2);
  std::vector<std::vector<cv::DMatch>> matches;std::vector<cv::DMatch> good;matchDescriptors(d1,d2,&matches,&good);
  std::vector<cv::KeyPoint> g1,g2;for(const auto& m:good){g1.push_back(k1.at(m.queryIdx));g2.push_back(k2.at(m.trainIdx));}
  std::vector<uchar> mask;inlierMaskComputation(g1,g2,&mask);int n=std::accumulate(mask.begin(),mask.end(),0);
  if(matched){matched->first.clear();matched->second.clear();for(size_t i=0;i<mask.size();++i)if(mask[i]){matched->first.push_back(g1[i]);matched->second.push_back(g2[i]);}}
  last_={double(k1.size()),double(k2.size()),double(matches.size()),double(good.size()),double(n),good.empty()?0.0:double(n)/good.size(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()};
  sum_.keypoints1+=last_.keypoints1;sum_.keypoints2+=last_.keypoints2;sum_.matches+=last_.matches;sum_.good+=last_.good;sum_.inliers+=last_.inliers;sum_.ratio+=last_.ratio;sum_.milliseconds+=last_.milliseconds;++samples_;
  if(!output_.empty()){
    cv::Mat image;cv::drawKeypoints(first,k1,image,cv::Scalar(0,255,0));cv::imwrite(output_+"_keypoints1.png",image);
    cv::drawKeypoints(second,k2,image,cv::Scalar(0,255,0));cv::imwrite(output_+"_keypoints2.png",image);
    std::vector<cv::DMatch> nearest;for(const auto& p:matches)if(!p.empty())nearest.push_back(p.front());
    cv::drawMatches(first,k1,second,k2,nearest,image);cv::imwrite(output_+"_nearest.png",image);
    cv::drawMatches(first,k1,second,k2,good,image);cv::imwrite(output_+"_ratio.png",image);
    cv::drawMatches(first,k1,second,k2,good,image,cv::Scalar(0,0,255),cv::Scalar::all(-1),{},cv::DrawMatchesFlags::NOT_DRAW_SINGLE_POINTS);
    std::vector<char> inliers(mask.begin(),mask.end());cv::drawMatches(first,k1,second,k2,good,image,cv::Scalar(0,255,0),cv::Scalar::all(-1),inliers,cv::DrawMatchesFlags::NOT_DRAW_SINGLE_POINTS|cv::DrawMatchesFlags::DRAW_OVER_OUTIMG);
    cv::imwrite(output_+"_inliers.png",image);
  }
}
void FeatureTracker::inlierMaskComputation(const std::vector<cv::KeyPoint>& a,const std::vector<cv::KeyPoint>& b,std::vector<uchar>* mask) const{
  std::vector<cv::Point2f> p,q;for(const auto& k:a)p.push_back(k.pt);for(const auto& k:b)q.push_back(k.pt);*mask=fundamentalInliers(p,q);
}
void FeatureTracker::printStats() const{
  if(!samples_)return;std::cout<<"samples="<<samples_<<" keypoints1="<<sum_.keypoints1/samples_<<" keypoints2="<<sum_.keypoints2/samples_<<" matches="<<sum_.matches/samples_<<" good="<<sum_.good/samples_<<" inliers="<<sum_.inliers/samples_<<" inlier_ratio="<<sum_.ratio/samples_<<" ms="<<sum_.milliseconds/samples_<<std::endl;
}
