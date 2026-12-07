# LAB5 投影几何与特征跟踪

`feature_tracking` 为 C++ 与 ROS 包，`tools` 为数据导出和统计脚本，`results` 保存图像对及两段完整序列的逐帧结果。

| 输入 | 图像数 | 相邻帧对数 | 分辨率 |
| --- | --- | --- | --- |
| box 图像对 | 2 | 1 | 原始图像尺寸 |
| 424×240 序列 | 1584 | 1583 | 424×240 |
| 平滑航迹 | 1386 | 1385 | 720×480 |

依赖与 C++ 编译命令见 [feature_tracking/README.md](feature_tracking/README.md)。OpenCV 的源码构建配置保存在 `tools/build_dependencies.sh`，先安装 build-essential、cmake、curl、libjpeg-dev、libpng-dev、libtiff-dev。Python 数据处理需要 `rosbags==0.11.9`、NumPy、OpenCV、Matplotlib。原始数据从[课程实验页](https://vnav.mit.edu/labs/lab5/exercises.html)的数据链接下载；大体积 ROS 数据包及全部帧图像不放进 Git。

在仓库根目录执行：

```bash
python3 lab5/tools/导出序列.py /absolute/30fps_424x240_2018-10-01-18-35-06 lab5_30fps
python3 lab5/tools/导出序列.py /absolute/vnav-lab5-smooth-trajectory lab5_smooth
mkdir -p lab5/results/lab5_30fps lab5/results/lab5_smooth
lab5/feature_tracking/build/benchmark sequence lab5/results/lab5_30fps lab5/data/frames/lab5_30fps/frames.txt | tee lab5/results/lab5_30fps/run.log
lab5/feature_tracking/build/benchmark sequence lab5/results/lab5_smooth lab5/data/frames/lab5_smooth/frames.txt | tee lab5/results/lab5_smooth/run.log
python3 lab5/tools/统计结果.py
```

清单与数据说明保存在 `data/frames`。导出后清单会记录当前机器上的绝对图像路径。统计脚本要求全部帧对完成，结束日志需保存到各结果目录的 `run.log`。

SIFT、SURF 使用浮点描述子与 FLANN，ORB、FAST+BRIEF 使用 Hamming 距离；比值阈值0.8，基础矩阵 RANSAC 阈值3像素。Harris-LK 使用前后向检查与几何筛选。ROS 验证日志在 `results/ros_check`。

[实验报告](../reports/LAB5_实验报告.pdf) · [理论推导](theory.md)
