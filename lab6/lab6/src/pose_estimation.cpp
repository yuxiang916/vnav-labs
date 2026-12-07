#include "motion_core.h"
#include "sift_feature_tracker.h"
#include <ros/ros.h>
#include <sensor_msgs/Image.h>
#include <sensor_msgs/CameraInfo.h>
#include <nav_msgs/Odometry.h>
#include <geometry_msgs/PoseStamped.h>
#include <message_filters/subscriber.h>
#include <message_filters/synchronizer.h>
#include <message_filters/sync_policies/approximate_time.h>
#include <fstream>
#include <memory>
#include <iomanip>
#include <boost/function.hpp>
#include <boost/bind/bind.hpp>

cv::Mat rgbImage(const sensor_msgs::Image& m){
  if(m.encoding=="mono8")return cv::Mat(m.height,m.width,CV_8UC1,const_cast<unsigned char*>(m.data.data()),m.step).clone();
  if(m.encoding!="rgb8"&&m.encoding!="bgr8")throw std::runtime_error("Unsupported RGB encoding");
  cv::Mat image(m.height,m.width,CV_8UC3,const_cast<unsigned char*>(m.data.data()),m.step),out;
  cv::cvtColor(image,out,m.encoding=="rgb8"?cv::COLOR_RGB2GRAY:cv::COLOR_BGR2GRAY);return out;
}
cv::Mat depthImage(const sensor_msgs::Image& m){
  if(m.encoding=="32FC1")return cv::Mat(m.height,m.width,CV_32F,const_cast<unsigned char*>(m.data.data()),m.step).clone();
  if(m.encoding=="16UC1"){cv::Mat out;cv::Mat(m.height,m.width,CV_16U,const_cast<unsigned char*>(m.data.data()),m.step).convertTo(out,CV_32F,0.001);return out;}
  throw std::runtime_error("Unsupported depth encoding");
}
Eigen::Isometry3d cameraPose(const geometry_msgs::Pose& p){
  Eigen::Isometry3d body=Eigen::Isometry3d::Identity(),extrinsic=Eigen::Isometry3d::Identity();
  body.linear()=Eigen::Quaterniond(p.orientation.w,p.orientation.x,p.orientation.y,p.orientation.z).normalized().toRotationMatrix();
  body.translation()<<p.position.x,p.position.y,p.position.z;
  extrinsic.linear()<<0,0,1,-1,0,0,0,-1,0;extrinsic.translation()<<0,0.05,0;return body*extrinsic;
}
geometry_msgs::PoseStamped messagePose(const Eigen::Isometry3d& T,const ros::Time& stamp){
  geometry_msgs::PoseStamped p;p.header.stamp=stamp;p.header.frame_id="world";
  p.pose.position.x=T.translation().x();p.pose.position.y=T.translation().y();p.pose.position.z=T.translation().z();
  Eigen::Quaterniond q(T.rotation());q.normalize();p.pose.orientation.x=q.x();p.pose.orientation.y=q.y();p.pose.orientation.z=q.z();p.pose.orientation.w=q.w();return p;
}
int main(int argc,char** argv){
  ros::init(argc,argv,"pose_estimation");ros::NodeHandle nh("~");cv::setNumThreads(1);cv::setRNGSeed(314159);
  const int method=nh.param<int>("pose_estimator",0);if(method<0||method>3){ROS_ERROR("pose_estimator must be 0..3");return 1;}
  cv::Mat K=(cv::Mat_<double>(3,3)<<nh.param<double>("fx",415.69219381653056),0,nh.param<double>("cx",360),0,nh.param<double>("fy",415.69219381653056),nh.param<double>("cy",240),0,0,1);
  cv::Mat D=cv::Mat::zeros(1,5,CV_64F);
  std::vector<double> distortion;if(nh.getParam("distortion",distortion)&&!distortion.empty())D=cv::Mat(distortion).clone().reshape(1,1);
  auto calibration=nh.subscribe<sensor_msgs::CameraInfo>("/camera_info",1,[&](const sensor_msgs::CameraInfoConstPtr& info){
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)K.at<double>(i,j)=info->K[3*i+j];
    if(!info->D.empty())D=cv::Mat(info->D).clone().reshape(1,1);
  });
  auto estimated=nh.advertise<geometry_msgs::PoseStamped>("/camera_pose",10),truth_pub=nh.advertise<geometry_msgs::PoseStamped>("/gt_camera_pose",10);
  std::ofstream csv(nh.param<std::string>("output_csv","relative_pose_errors.csv"));
  csv<<"t,method,matches,inliers,success,translation_error,rotation_chordal,rotation_degrees\n"<<std::setprecision(12);
  SiftFeatureTracker tracker;cv::Mat previous,previous_depth;Eigen::Isometry3d previous_pose=Eigen::Isometry3d::Identity();
  using Policy=message_filters::sync_policies::ApproximateTime<sensor_msgs::Image,sensor_msgs::Image,nav_msgs::Odometry>;
  message_filters::Subscriber<sensor_msgs::Image> rgb(nh,"/rgb_images_topic",30),depth(nh,"/depth_images_topic",30);
  message_filters::Subscriber<nav_msgs::Odometry> odom(nh,"/ground_truth_pose",100);
  message_filters::Synchronizer<Policy> sync(Policy(100),rgb,depth,odom);
  sync.setMaxIntervalDuration(ros::Duration(0.03));
  auto callback=[&](const sensor_msgs::ImageConstPtr& r,const sensor_msgs::ImageConstPtr& d,const nav_msgs::OdometryConstPtr& o){
    try{
      cv::Mat image=rgbImage(*r),depthmap=depthImage(*d);Eigen::Isometry3d current_pose=cameraPose(o->pose.pose);
      truth_pub.publish(messagePose(current_pose,r->header.stamp));
      if(!previous.empty()){
        std::pair<std::vector<cv::KeyPoint>,std::vector<cv::KeyPoint>> matches;tracker.trackFeatures(previous,image,&matches);
        std::vector<cv::Point2f> a,b;cv::KeyPoint::convert(matches.first,a);cv::KeyPoint::convert(matches.second,b);
        Eigen::Isometry3d relative_truth=previous_pose.inverse()*current_pose;
        auto result=estimateRelativePose(method,a,b,previous_depth,depthmap,K,D,relative_truth.rotation());
        csv<<r->header.stamp.toSec()<<','<<method<<','<<a.size()<<','<<result.inliers<<','<<result.valid<<',';
        if(result.valid){
          auto error=evaluateRelativePose(result,relative_truth,method<3);csv<<error.translation<<','<<error.rotation_chordal<<','<<error.rotation_degrees;
          Eigen::Isometry3d relative=Eigen::Isometry3d::Identity();relative.linear()=result.rotation;
          relative.translation()=result.translation*(method<3?relative_truth.translation().norm():1.0);
          estimated.publish(messagePose(previous_pose*relative,r->header.stamp));
        }else csv<<"nan,nan,nan";
        csv<<'\n';csv.flush();
      }
      previous=image;previous_depth=depthmap;previous_pose=current_pose;
    }catch(const std::exception& e){ROS_ERROR_STREAM(e.what());}
  };
  boost::function<void(const sensor_msgs::ImageConstPtr&,const sensor_msgs::ImageConstPtr&,const nav_msgs::OdometryConstPtr&)> sync_callback=callback;
  sync.registerCallback(boost::bind(sync_callback,boost::placeholders::_1,boost::placeholders::_2,boost::placeholders::_3));ros::spin();return 0;
}
