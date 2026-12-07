#include "tracking_core.h"
#include <iostream>
int main(int argc,char** argv){
  if(argc!=4){std::cerr<<"self_flow previous.png current.png output.png\n";return 1;}
  cv::Mat a=cv::imread(argv[1],cv::IMREAD_GRAYSCALE),b=cv::imread(argv[2],cv::IMREAD_GRAYSCALE);
  if(a.empty()||b.empty()||a.size()!=b.size())return 1;
  cv::Mat flow;cv::calcOpticalFlowFarneback(a,b,flow,0.5,3,15,3,5,1.2,0);
  std::vector<cv::Mat> xy;cv::split(flow,xy);cv::Mat magnitude,angle;
  cv::cartToPolar(xy[0],xy[1],magnitude,angle,true);
  cv::Mat h,s(a.size(),CV_8U,cv::Scalar(255)),v;
  angle.convertTo(h,CV_8U,0.5);cv::normalize(magnitude,v,0,255,cv::NORM_MINMAX,CV_8U);
  cv::Mat hsv,color;cv::merge(std::vector<cv::Mat>{h,s,v},hsv);cv::cvtColor(hsv,color,cv::COLOR_HSV2BGR);
  return cv::imwrite(argv[3],color)?0:1;
}
