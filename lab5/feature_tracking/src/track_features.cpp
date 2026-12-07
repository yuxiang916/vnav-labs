#include "sift_feature_tracker.h"
#include "surf_feature_tracker.h"
#include "orb_feature_tracker.h"
#include "fast_feature_tracker.h"
#include "lk_feature_tracker.h"
#include <ros/ros.h>
#include <sensor_msgs/Image.h>
#include <memory>

cv::Mat imageFromMessage(const sensor_msgs::Image& msg){
  const int channels=msg.encoding=="mono8"?1:3;
  if(msg.encoding!="mono8"&&msg.encoding!="bgr8"&&msg.encoding!="rgb8")throw std::runtime_error("Unsupported image encoding: "+msg.encoding);
  cv::Mat image(msg.height,msg.width,CV_MAKETYPE(CV_8U,channels),const_cast<unsigned char*>(msg.data.data()),msg.step);
  if(msg.encoding=="rgb8"){cv::Mat result;cv::cvtColor(image,result,cv::COLOR_RGB2BGR);return result;}
  return image.clone();
}
int main(int argc,char** argv){
  ros::init(argc,argv,"keypoint_trackers");ros::NodeHandle nh("~");
  cv::setNumThreads(1);cv::setRNGSeed(314159);
  const auto method=nh.param<std::string>("descriptor","SIFT");
  std::shared_ptr<FeatureTracker> tracker;std::shared_ptr<LKFeatureTracker> lk;
  if(method=="SIFT")tracker=std::make_shared<SiftFeatureTracker>();
  else if(method=="SURF")tracker=std::make_shared<SurfFeatureTracker>();
  else if(method=="ORB")tracker=std::make_shared<OrbFeatureTracker>();
  else if(method=="FAST")tracker=std::make_shared<FastFeatureTracker>();
  else if(method=="LK")lk=std::make_shared<LKFeatureTracker>();
  else{ROS_ERROR("Unknown feature method");return 1;}
  const auto prefix=nh.param<std::string>("output_prefix","");
  if(tracker)tracker->setOutputPrefix(prefix);if(lk)lk->setOutputPrefix(prefix);
  if(nh.param<int>("mode",0)==0){
    if(!tracker){ROS_ERROR("LK requires a sequence");return 1;}
    auto a=cv::imread(nh.param<std::string>("img1_path",""),cv::IMREAD_GRAYSCALE);
    auto b=cv::imread(nh.param<std::string>("img2_path",""),cv::IMREAD_GRAYSCALE);
    if(a.empty()||b.empty()){ROS_ERROR("Input images unreadable");return 1;}
    tracker->trackFeatures(a,b);tracker->printStats();return 0;
  }
  cv::Mat previous;
  auto callback=[&](const sensor_msgs::ImageConstPtr& msg){
    try{
      cv::Mat current=imageFromMessage(*msg);
      if(lk)lk->trackFeatures(current);else if(!previous.empty())tracker->trackFeatures(previous,current);
      previous=current.clone();
    }catch(const cv::Exception& e){ROS_ERROR_STREAM(e.what());}
  };
  auto sub=nh.subscribe<sensor_msgs::Image>(nh.param<std::string>("image_topic","/camera/image_raw"),100,callback);
  ros::spin();if(tracker)tracker->printStats();if(lk)lk->printStats();return 0;
}
