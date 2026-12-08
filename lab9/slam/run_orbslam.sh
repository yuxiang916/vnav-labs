#!/usr/bin/env bash
set -euo pipefail
cd /workspace
mkdir -p /output/orbslam
export LD_LIBRARY_PATH="/usr/local/lib:${LD_LIBRARY_PATH:-}"
./ORB_SLAM3/Examples/Stereo-Inertial/stereo_inertial_euroc \
  ORB_SLAM3/Vocabulary/ORBvoc.txt \
  ORB_SLAM3/Examples/Stereo-Inertial/EuRoC.yaml \
  /datasets/MH_01_easy \
  ORB_SLAM3/Examples/Stereo-Inertial/EuRoC_TimeStamps/MH01.txt
test -s CameraTrajectory.txt
cp CameraTrajectory.txt KeyFrameTrajectory.txt /output/orbslam/
