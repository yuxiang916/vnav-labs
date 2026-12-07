# LAB6 两视图位姿估计

`lab6` 为 C++/ROS 包，`tools` 包含数据同步导出、误差统计和真实数据 ROS 回放验证；`data/frames` 保存标定与清单，`results` 保存实验结果。完整原始数据和全部图像、深度文件不放进 Git。

使用老师提供的[办公室数据](https://drive.google.com/file/d/1TohOnfjR_FKf_y9wYTEkmv-XCuFPFRPt/view)。解压后目录内包含 `metadata.yaml` 与 `.db3`。全部 RGB 和注册深度各3890帧，图像时段236.950秒；CameraInfo 中 fx=fy=415.6921938165，cx=360，cy=240，畸变为零。

依赖和原生编译命令见 [lab6/README.md](lab6/README.md)。`LAB5_SOURCE_DIR` 指向本仓库的 `lab5/feature_tracking`。OpenCV 构建脚本在 `../lab5/tools/build_dependencies.sh`，OpenGV 构建脚本在 `tools/build_opengv.sh`。Python 导出与统计需要 rosbags==0.11.9、NumPy、SciPy、OpenCV、Matplotlib。

在仓库根目录执行：

```bash
python3 lab6/tools/导出同步数据.py /absolute/vnav-lab6-office
mkdir -p lab6/results
lab6/lab6/build/test_geometry
lab6/lab6/build/pose_benchmark lab6/data/frames/calibration.yml lab6/data/frames/frames.txt lab6/results/per_frame.csv | tee lab6/results/run.log
python3 lab6/tools/统计结果.py
```

导出会在 `lab6/data/frames` 写入灰度图和 float32 深度及当前机器的绝对路径清单。各方法复用同一组 SIFT 匹配：0=五点、1=八点、2=已知旋转两点、3=Arun。二维平移误差比较归一化方向；三维方法保留米制尺度。两点法的输入旋转来自真值；ROS 绝对位姿显示使用上一帧真值作为起点。

[实验报告](../reports/LAB6_实验报告.pdf) · [理论推导](theory.md)
