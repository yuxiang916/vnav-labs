#include "motion_core.h"
#include <random>
#include <iostream>
#include <limits>
int main(){
  cv::setRNGSeed(314159);std::mt19937 rng(314159);std::uniform_real_distribution<double> xy(-1.5,1.5),z(4,8);
  cv::Mat K=(cv::Mat_<double>(3,3)<<415.692,0,360,0,415.692,240,0,0,1),D=cv::Mat::zeros(1,5,CV_64F);
  Eigen::Isometry3d T=Eigen::Isometry3d::Identity();T.linear()=Eigen::AngleAxisd(0.035,Eigen::Vector3d(0.2,1,0.1).normalized()).toRotationMatrix();T.translation()<<0.12,-0.03,0.02;
  std::vector<cv::Point2f> a,b;cv::Mat da(480,720,CV_32F,cv::Scalar(std::numeric_limits<float>::quiet_NaN())),db=da.clone();
  for(int i=0;i<100;++i){
    Eigen::Vector3d p(xy(rng),xy(rng),z(rng)),q=T.inverse()*p;
    cv::Point2f u(415.692*p.x()/p.z()+360,415.692*p.y()/p.z()+240),v(415.692*q.x()/q.z()+360,415.692*q.y()/q.z()+240);
    a.push_back(u);b.push_back(v);
    da.at<float>(int(u.y),int(u.x))=p.z()+0.004*std::sin(i);
    db.at<float>(int(v.y),int(v.x))=q.z()+0.004*std::cos(i);
  }
  for(int i=0;i<20;++i)b[i]=b[(i+25)%100];
  for(int method=0;method<4;++method){
    auto fit=estimateRelativePose(method,a,b,da,db,K,D,T.rotation());auto e=evaluateRelativePose(fit,T,method<3);
    std::cout<<method<<" valid="<<fit.valid<<" inliers="<<fit.inliers<<" translation_error="<<e.translation<<" rotation_deg="<<e.rotation_degrees<<std::endl;
    if(!fit.valid||e.rotation_degrees>1||e.translation>(method==3?0.02:0.2)||(method==2&&e.rotation_degrees>1e-5)||(method==3&&fit.inliers<70))return 1;
  }
  std::cout<<"GEOMETRY_TEST_PASS_WITH_20_PERCENT_OUTLIERS_AND_4MM_DEPTH_NOISE"<<std::endl;
}
