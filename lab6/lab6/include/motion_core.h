#pragma once
#include <Eigen/Core>
#include <Eigen/Geometry>
#include <opencv2/core.hpp>
#include <vector>
#include <string>

struct PoseResult {
  bool valid=false;
  Eigen::Matrix3d rotation=Eigen::Matrix3d::Identity();
  Eigen::Vector3d translation=Eigen::Vector3d::Zero();
  int inliers=0;
  double milliseconds=0;
};
struct PoseError {double translation,rotation_chordal,rotation_degrees;bool translation_valid;};
PoseResult estimateRelativePose(int method,const std::vector<cv::Point2f>& previous,
  const std::vector<cv::Point2f>& current,const cv::Mat& previous_depth,const cv::Mat& current_depth,
  const cv::Mat& K,const cv::Mat& D,const Eigen::Matrix3d& known_rotation);
PoseError evaluateRelativePose(const PoseResult&,const Eigen::Isometry3d& ground_truth,bool unit_translation);
