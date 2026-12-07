#include "sift_feature_tracker.h"
#include "surf_feature_tracker.h"
#include "orb_feature_tracker.h"
#include "fast_feature_tracker.h"
#include "lk_feature_tracker.h"
#include <fstream>
#include <memory>
#include <iomanip>
#include <stdexcept>
void write(std::ofstream& out,const std::string& method,size_t index,double t,const TrackingStats& s){
  out<<method<<','<<index<<','<<std::setprecision(12)<<t<<','<<s.keypoints1<<','<<s.keypoints2<<','<<s.matches<<','<<s.good<<','<<s.inliers<<','<<s.ratio<<','<<s.milliseconds<<'\n';out.flush();
}
int main(int argc,char** argv){
  try{
    if(argc<4 || (std::string(argv[1])=="pair" && argc<5))throw std::runtime_error("benchmark pair output_directory image1 image2 OR benchmark sequence output_directory frames.txt");
    cv::setNumThreads(1);cv::setRNGSeed(314159);
    const std::string mode=argv[1],outdir=argv[2];
    std::vector<std::pair<double,std::string>> frames;
    if(mode=="pair")frames={{0,argv[3]},{1,argv[4]}};
    else if(mode=="sequence"){
      std::ifstream list(argv[3]);double t;std::string file;while(list>>t>>file)frames.emplace_back(t,file);
    }else throw std::runtime_error("Unknown mode");
    if(frames.size()<2)throw std::runtime_error("At least two frames required");
    std::vector<std::string> names={"SIFT","SURF","ORB","FAST_BRIEF"};
    std::vector<std::unique_ptr<FeatureTracker>> trackers;
    trackers.emplace_back(new SiftFeatureTracker);trackers.emplace_back(new SurfFeatureTracker);
    trackers.emplace_back(new OrbFeatureTracker);trackers.emplace_back(new FastFeatureTracker);
    LKFeatureTracker lk;
    std::ofstream out(outdir+"/per_frame.csv");if(!out)throw std::runtime_error("Output directory unavailable");
    out<<"method,frame,t,keypoints1,keypoints2,matches,good,inliers,inlier_ratio,compute_ms\n";
    cv::Mat previous=cv::imread(frames[0].second,cv::IMREAD_GRAYSCALE);if(previous.empty())throw std::runtime_error("First image unreadable");lk.trackFeatures(previous);
    for(size_t i=1;i<frames.size();++i){
      cv::Mat current=cv::imread(frames[i].second,cv::IMREAD_GRAYSCALE);if(current.empty())throw std::runtime_error("Image unreadable: "+frames[i].second);
      for(size_t j=0;j<trackers.size();++j){
        trackers[j]->setOutputPrefix(i==1||i==frames.size()/2?outdir+"/"+names[j]+"_"+std::to_string(i):"");
        trackers[j]->trackFeatures(previous,current);write(out,names[j],i,frames[i].first,trackers[j]->lastStats());
      }
      if(mode=="sequence"){
        lk.setOutputPrefix(i==1||i==frames.size()/2?outdir+"/LK_"+std::to_string(i):"");
        lk.trackFeatures(current);write(out,"HARRIS_LK",i,frames[i].first,lk.lastStats());
      }
      previous=current;
      if(i%100==0)std::cout<<"processed "<<i<<"/"<<frames.size()-1<<std::endl;
    }
    for(size_t j=0;j<trackers.size();++j){std::cout<<names[j]<<' ';trackers[j]->printStats();}lk.printStats();
    std::cout<<"LAB5_BENCHMARK_COMPLETE "<<frames.size()-1<<std::endl;
  }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
