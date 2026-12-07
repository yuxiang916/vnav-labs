# LAB6 两视图位姿估计

四种求解方法：0=Nistér 五点、1=八点、2=已知旋转两点、3=Arun 三维配准，均使用 OpenGV RANSAC。共用 LAB5 的 SIFT 跟踪实现。

## 依赖与编译

Ubuntu 20.04、ROS Noetic、Eigen 3、OpenGV、启用 nonfree 的 OpenCV 4.5.5。编译 OpenGV 时删除 `-march=native`，并与调用方使用一致的 Eigen 对齐设置。

```bash
cmake -S . -B build -DLAB6_STANDALONE=ON -DLAB5_SOURCE_DIR=/absolute/feature_tracking -DOpenCV_DIR="$HOME/newlabs/opencv/lib/cmake/opencv4" -DCMAKE_PREFIX_PATH="$HOME/newlabs/opengv" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
./build/test_geometry
./build/pose_benchmark calibration.yml frames.txt per_frame.csv
```

长序列中断后可在相同输入与参数下加 `--resume` 继续。程序保留完整帧对的4条方法记录，重新计算未完整写出的尾部帧对，并核对清单时间戳。

`calibration.yml` 使用 OpenCV FileStorage，包含 K、D。清单每行为 `时间秒 灰度图路径 深度文件路径 tx ty tz qx qy qz qw`，位姿为相机在世界坐标系中的真值。深度文件前 8 字节为小端 uint32 宽、高，之后为小端 float32 光轴深度，单位米。

## ROS 回放

将本目录及 LAB5 包放入同一 catkin 工作空间，配置 OpenCV 与 OpenGV 前缀后执行 `catkin build lab_5 lab_6`。

```bash
source devel/setup.bash
rosbags-convert --src /absolute/vnav-lab6-office --dst /absolute/office_ros1.bag
roslaunch lab_6 video_tracking.launch path_to_dataset:=/absolute/office_ros1.bag pose_estimator:=3 rate:=0.15
```

订阅 RGB、注册深度、CameraInfo 和机体真值；三路图像/深度/真值近似同步。节点发布 `/camera_pose` 与 `/gt_camera_pose` 并输出逐帧 CSV。外参采用课程给出的机体至左相机变换。两点法使用真值旋转；绝对位姿显示接在上一帧真值上，二维方法显示尺度由真值提供。

二维平移误差比较单位方向，无米制单位；Arun 保留尺度，平移误差单位为米，RANSAC 距离阈值0.03米，至少6个内点才输出结果。真值位移小于 1 微米时，二维平移方向误差记为 NaN；估计失败单独记录，不补成零误差。

`test_geometry` 用 20% 错误对应和4毫米幅度深度扰动检查四种方法的方向、旋转与三维尺度。`tools/ros_topic_check.py` 回放真实 RGB-D 片段检查四种 ROS 节点；完整数据评估由 `pose_benchmark` 执行。

课程来源：https://github.com/MIT-SPARK/VNAV-labs 。
