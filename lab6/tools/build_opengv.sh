#!/usr/bin/env bash
set -euo pipefail
prefix="${1:-$HOME/newlabs}"
mkdir -p "$prefix/src"
cd "$prefix/src"
curl --fail --location --retry 3 https://codeload.github.com/laurentkneip/opengv/tar.gz/refs/heads/master -o opengv.tar.gz
tar -xzf opengv.tar.gz
sed -i 's/-march=native//g' opengv-master/CMakeLists.txt
cmake -S opengv-master -B opengv-build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$prefix/opengv" -DBUILD_TESTS=OFF -DBUILD_PYTHON=OFF
cmake --build opengv-build -j2
cmake --install opengv-build
