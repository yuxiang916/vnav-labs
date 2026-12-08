#!/usr/bin/env bash
set -euo pipefail
cd /workspace/Kimera-VIO
mkdir -p /output/kimera
export LD_LIBRARY_PATH="/usr/local/lib:${LD_LIBRARY_PATH:-}"
exec ./build/stereoVIOEuroc \
  --dataset_type=0 --dataset_path=/datasets/MH_01_easy \
  --initial_k=0 --final_k=3682 --params_folder_path=/kimera_params/ \
  --use_lcd=0 --vocabulary_path=vocabulary/ORBvoc.yml \
  --visualize=false --visualize_feature_tracks=false \
  --visualize_frontend_images=false --save_frontend_images=false \
  --log_output=true --log_euroc_gt_data=true --output_path=/output/kimera/ \
  --logtostderr=1 --colorlogtostderr=0 --v=0
