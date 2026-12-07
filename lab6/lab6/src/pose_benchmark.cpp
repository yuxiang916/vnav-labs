#include "motion_core.h"
#include "sift_feature_tracker.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <cmath>
#include <cstdio>
struct Frame{double t;std::string image,depth;Eigen::Isometry3d pose=Eigen::Isometry3d::Identity();};
cv::Mat readDepth(const std::string& file){
  std::ifstream in(file,std::ios::binary);uint32_t shape[2];in.read(reinterpret_cast<char*>(shape),8);
  if(!in||shape[0]>10000||shape[1]>10000)throw std::runtime_error("Invalid depth header: "+file);
  cv::Mat image(shape[1],shape[0],CV_32F);in.read(reinterpret_cast<char*>(image.data),image.total()*4);
  if(!in)throw std::runtime_error("Truncated depth: "+file);return image;
}
int main(int argc,char** argv){
  try{
    if(argc!=4&&(argc!=5||std::string(argv[4])!="--resume"))throw std::runtime_error("pose_benchmark calibration.yml frames.txt output.csv [--resume]");
    cv::setNumThreads(1);cv::setRNGSeed(314159);
    cv::FileStorage config(argv[1],cv::FileStorage::READ);cv::Mat K,D;config["K"]>>K;config["D"]>>D;
    if(K.empty())throw std::runtime_error("Missing camera intrinsics");
    std::vector<Frame> frames;std::ifstream list(argv[2]);Frame f;double tx,ty,tz,qx,qy,qz,qw;
    while(list>>f.t>>f.image>>f.depth>>tx>>ty>>tz>>qx>>qy>>qz>>qw){f.pose.setIdentity();f.pose.linear()=Eigen::Quaterniond(qw,qx,qy,qz).normalized().toRotationMatrix();f.pose.translation()<<tx,ty,tz;frames.push_back(f);}
    if(frames.size()<2)throw std::runtime_error("Not enough synchronized frames");
    const std::string header="frame,t,method,matches,inliers,success,translation_error,rotation_chordal,rotation_degrees,compute_ms,gt_translation_m";
    std::vector<std::string> saved;
    if(argc==5){
      std::ifstream existing(argv[3]);std::string line;
      if(!std::getline(existing,line)||line!=header)throw std::runtime_error("Invalid resume CSV header");
      while(std::getline(existing,line)){
        std::vector<std::string> fields;std::stringstream stream(line);std::string field;
        while(std::getline(stream,field,','))fields.push_back(field);
        if(fields.size()!=11)break; // Ignore an interrupted trailing row.
        const size_t frame=std::stoul(fields[0]);
        if(frame!=saved.size()/4+1||std::stoi(fields[2])!=int(saved.size()%4)||frame>=frames.size())throw std::runtime_error("Nonconsecutive resume CSV");
        if(std::abs(std::stod(fields[1])-frames[frame].t)>1e-6)throw std::runtime_error("Resume input timestamps differ");
        saved.push_back(line);
      }
      saved.resize(saved.size()/4*4);
    }
    const size_t completed=saved.size()/4;
    size_t successes[4]={0,0,0,0};
    for(size_t i=0;i<saved.size();++i){std::stringstream row(saved[i]);std::string item;for(int k=0;k<=5;++k)std::getline(row,item,',');successes[i%4]+=std::stoi(item);}
    const std::string checkpoint=std::string(argv[3])+".checkpoint";
    {std::ofstream pending(checkpoint);pending<<header<<'\n';for(const auto& line:saved)pending<<line<<'\n';if(!pending)throw std::runtime_error("Cannot write checkpoint");}
    if(std::rename(checkpoint.c_str(),argv[3])!=0)throw std::runtime_error("Cannot replace checkpoint CSV");
    SiftFeatureTracker tracker;std::ofstream out(argv[3],std::ios::app);out<<std::setprecision(12);
    cv::Mat prev=cv::imread(frames[completed].image,cv::IMREAD_GRAYSCALE),prev_depth=readDepth(frames[completed].depth);
    if(completed)std::cout<<"RESUMED_COMPLETE_PAIRS "<<completed<<std::endl;
    for(size_t i=completed+1;i<frames.size();++i){
      cv::Mat image=cv::imread(frames[i].image,cv::IMREAD_GRAYSCALE),depth=readDepth(frames[i].depth);
      if(image.empty()||prev.empty())throw std::runtime_error("Image unreadable");
      std::pair<std::vector<cv::KeyPoint>,std::vector<cv::KeyPoint>> matched;tracker.trackFeatures(prev,image,&matched);
      std::vector<cv::Point2f> a,b;cv::KeyPoint::convert(matched.first,a);cv::KeyPoint::convert(matched.second,b);
      Eigen::Isometry3d truth=frames[i-1].pose.inverse()*frames[i].pose;
      for(int method=0;method<4;++method){
        auto result=estimateRelativePose(method,a,b,prev_depth,depth,K,D,truth.rotation());
        PoseError error=evaluateRelativePose(result,truth,method<3);
        successes[method]+=result.valid;
        out<<i<<','<<frames[i].t<<','<<method<<','<<a.size()<<','<<result.inliers<<','<<result.valid<<',';
        if(result.valid)out<<error.translation<<','<<error.rotation_chordal<<','<<error.rotation_degrees;
        else out<<"nan,nan,nan";
        out<<','<<result.milliseconds<<','<<truth.translation().norm()<<'\n';
      }
      out.flush();prev=image;prev_depth=depth;
      if(i%100==0)std::cout<<"processed "<<i<<'/'<<frames.size()-1<<std::endl;
    }
    std::cout<<"LAB6_BENCHMARK_COMPLETE pairs="<<frames.size()-1<<" successes="<<successes[0]<<','<<successes[1]<<','<<successes[2]<<','<<successes[3]<<std::endl;
  }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
