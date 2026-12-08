#!/usr/bin/env bash
set -euo pipefail
name="${1:?Specify orbslam:latest or kimera:latest}"
data="${2:?Specify directory containing MH_01_easy}"
root="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$root/output/orbslam" "$root/output/kimera"
docker run --rm --network=host \
  -v "$data:/datasets:ro" \
  -v "$root/output:/output:rw" \
  -v "$root/params:/kimera_params:ro" "$name"
