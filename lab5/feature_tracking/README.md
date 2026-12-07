# LAB5 特征跟踪

实现 SIFT、SURF、ORB、FAST+BRIEF 匹配与 Harris-LK 跟踪。SURF/BRIEF 需要编译启用 `OPENCV_ENABLE_NONFREE=ON` 的 OpenCV 4.5.5 与同版本 opencv_contrib。

## 离线运行

```bash
cmake -S . -B build -DLAB5_STANDALONE=ON -DOpenCV_DIR="$HOME/newlabs/opencv/lib/cmake/opencv4" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
mkdir -p results
./build/benchmark pair results images/box.png images/box_in_scene.png
./build/benchmark sequence results frames.txt
```

`frames.txt` 每行为 `相对时间秒 图像绝对路径`。程序逐对处理全部相邻帧；CSV 记录关键点数、近邻数、比值检验通过数、RANSAC 内点数和耗时。LK 要求相邻图像尺寸相同。固定随机种子 314159、OpenCV 单线程。

## ROS Noetic

将本目录放进 catkin 工作空间的 `src`，配置相同的 OpenCV 后执行 `catkin build lab_5`。环境中避免同时链接系统 OpenCV 4.2 与自编译 4.5.5。

```bash
source devel/setup.bash
roslaunch lab_5 two_frames_tracking.launch descriptor:=SIFT
roslaunch lab_5 video_tracking.launch path_to_dataset:=/absolute/input.bag descriptor:=LK
```

节点支持 `SIFT`、`SURF`、`ORB`、`FAST`、`LK`，话题通过 `image_topic` 参数设置。`self_flow image1 image2 output.png` 为 Farneback 稠密光流工具。

课程代码及图像来源：https://github.com/MIT-SPARK/VNAV-labs 。实验报告与结果见仓库 `reports` 和 `lab5/results`。
