#include "motion_core.h"
#include <opencv2/calib3d.hpp>
#include <opengv/sac/Ransac.hpp>
#include <opengv/relative_pose/CentralRelativeAdapter.hpp>
#include <opengv/point_cloud/PointCloudAdapter.hpp>
#include <opengv/sac_problems/relative_pose/CentralRelativePoseSacProblem.hpp>
#include <opengv/sac_problems/relative_pose/TranslationOnlySacProblem.hpp>
#include <opengv/sac_problems/point_cloud/PointCloudSacProblem.hpp>
#include <chrono>
#include <cmath>
#include <limits>
#include <Eigen/SVD>

template<class Problem>
bool fitRansac(std::shared_ptr<Problem> problem,double threshold,opengv::transformation_t& T,int& inliers,bool refine=true,std::vector<int>* consensus=nullptr){
  opengv::sac::Ransac<Problem> fit;
  fit.sac_model_=problem;fit.threshold_=threshold;fit.max_iterations_=1000;fit.probability_=0.999;
  if(!fit.computeModel()||fit.inliers_.size()<3)return false;
  T=fit.model_coefficients_;inliers=fit.inliers_.size();
  if(consensus)*consensus=fit.inliers_;
  if(!refine)return T.allFinite();
  opengv::transformation_t optimized;
  problem->optimizeModelCoefficients(fit.inliers_,T,optimized);
  if(optimized.allFinite())T=optimized;
  return T.allFinite();
}
PoseResult estimateRelativePose(int method,const std::vector<cv::Point2f>& a,const std::vector<cv::Point2f>& b,
    const cv::Mat& da,const cv::Mat& db,const cv::Mat& K,const cv::Mat& D,const Eigen::Matrix3d& known){
  PoseResult result;const auto start=std::chrono::steady_clock::now();
  if(a.size()!=b.size()||a.size()<8)return result;
  std::vector<cv::Point2f> u,v;cv::undistortPoints(a,u,K,D);cv::undistortPoints(b,v,K,D);
  opengv::bearingVectors_t x,y;
  for(size_t i=0;i<a.size();++i){x.emplace_back(Eigen::Vector3d(u[i].x,u[i].y,1).normalized());y.emplace_back(Eigen::Vector3d(v[i].x,v[i].y,1).normalized());}
  opengv::transformation_t T;bool valid=false;
  const double f=(K.at<double>(0,0)+K.at<double>(1,1))/2;
  const double threshold=2*(1-std::cos(std::atan(2.0/f)));
  if(method==0||method==1){
    opengv::relative_pose::CentralRelativeAdapter adapter(x,y);
    using Problem=opengv::sac_problems::relative_pose::CentralRelativePoseSacProblem;
    auto problem=std::make_shared<Problem>(adapter,method==0?Problem::NISTER:Problem::EIGHTPT,false);
    valid=fitRansac(problem,threshold,T,result.inliers);
  }else if(method==2){
    opengv::relative_pose::CentralRelativeAdapter adapter(x,y);adapter.setR12(known);
    using Problem=opengv::sac_problems::relative_pose::TranslationOnlySacProblem;
    auto problem=std::make_shared<Problem>(adapter,false);
    std::vector<int> consensus;
    valid=fitRansac(problem,threshold,T,result.inliers,false,&consensus);
    if(valid){
      Eigen::MatrixXd normals(consensus.size(),3);
      for(size_t i=0;i<consensus.size();++i)normals.row(i)=x[consensus[i]].cross(known*y[consensus[i]]).transpose();
      Eigen::JacobiSVD<Eigen::MatrixXd> svd(normals,Eigen::ComputeFullV);
      Eigen::Vector3d translation=svd.matrixV().col(2);
      if(translation.dot(T.col(3))<0)translation=-translation;
      T.block<3,3>(0,0)=known;T.col(3)=translation;
    }
  }else if(method==3){
    opengv::points_t first,second;
    for(size_t i=0;i<a.size();++i){
      const int xa=std::floor(a[i].x),ya=std::floor(a[i].y),xb=std::floor(b[i].x),yb=std::floor(b[i].y);
      if(xa<0||ya<0||xb<0||yb<0||xa>=da.cols||ya>=da.rows||xb>=db.cols||yb>=db.rows)continue;
      const float za=da.at<float>(ya,xa),zb=db.at<float>(yb,xb);
      if(!std::isfinite(za)||!std::isfinite(zb)||za<=0||zb<=0||za>100||zb>100)continue;
      first.push_back(x[i]*(za/x[i].z()));second.push_back(y[i]*(zb/y[i].z()));
    }
    if(first.size()>=3){
      opengv::point_cloud::PointCloudAdapter adapter(first,second);
      using Problem=opengv::sac_problems::point_cloud::PointCloudSacProblem;
      auto problem=std::make_shared<Problem>(adapter,false);
      // OpenGV PointCloudSacProblem returns Euclidean distance in metres.
      valid=fitRansac(problem,0.03,T,result.inliers)&&result.inliers>=6;
    }
  }
  if(valid){
    result.rotation=T.block<3,3>(0,0);result.translation=T.col(3);
    if(method<3){
      const double norm=result.translation.norm();
      if(norm<1e-10)valid=false;else result.translation/=norm;
    }
    valid=valid&&std::abs(result.rotation.determinant()-1)<1e-3&&result.rotation.allFinite();
  }
  result.valid=valid;
  result.milliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  return result;
}
PoseError evaluateRelativePose(const PoseResult& estimate,const Eigen::Isometry3d& truth,bool unit){
  const auto R=truth.rotation();Eigen::Vector3d t=truth.translation();
  bool valid=estimate.valid&&(!unit||t.norm()>1e-6);
  if(unit&&t.norm()>1e-6)t.normalize();
  const double cosine=std::max(-1.,std::min(1.,((R.transpose()*estimate.rotation).trace()-1)/2));
  return {valid?(t-estimate.translation).norm():std::numeric_limits<double>::quiet_NaN(),
    (R-estimate.rotation).norm(),std::acos(cosine)*180/M_PI,valid};
}
