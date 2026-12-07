#!/usr/bin/env bash
set -euo pipefail
prefix="${1:-$HOME/newlabs}"
mkdir -p "$prefix/src"
cd "$prefix/src"
for project in opencv opencv_contrib; do
  curl --fail --location --retry 3 "https://codeload.github.com/opencv/$project/tar.gz/refs/tags/4.5.5" -o "$project-4.5.5.tar.gz"
  tar -xzf "$project-4.5.5.tar.gz"
done
cmake -S opencv-4.5.5 -B opencv-build \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix/opencv" \
  -DOPENCV_EXTRA_MODULES_PATH="$prefix/src/opencv_contrib-4.5.5/modules" \
  -DOPENCV_ENABLE_NONFREE=ON \
  -DBUILD_LIST=core,imgproc,imgcodecs,features2d,calib3d,video,highgui,xfeatures2d \
  -DBUILD_TESTS=OFF -DBUILD_PERF_TESTS=OFF -DBUILD_EXAMPLES=OFF \
  -DBUILD_opencv_python2=OFF -DBUILD_opencv_python3=OFF \
  -DWITH_QT=OFF -DWITH_GTK=OFF -DWITH_FFMPEG=OFF -DWITH_GSTREAMER=OFF \
  -DWITH_IPP=OFF -DWITH_OPENCL=OFF -DWITH_ITT=OFF
cmake --build opencv-build -j2
cmake --install opencv-build
