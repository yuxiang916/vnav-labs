# LAB9 SLAM 稀疏结构与轨迹评估

`slam` 保存 Dockerfile、参数和运行脚本；`tools` 保存稀疏结构验证、输入核验及 evo 轨迹评估程序；`results` 保存实际输出与图表。理论题见 [theory.md](theory.md)。

## 构建与完整数据

环境为 Ubuntu 20.04、Docker Engine。先准备完整 EuRoC `MH_01_easy`：左右相机各3682帧、IMU36820条；数据目录应为 `/absolute/data/MH_01_easy/mav0`。原始图像与 Docker 镜像不上传 Git。

```bash
cd lab9/slam
docker build -f Dockerfile.base -t vnav-base:latest .
docker build --memory=2200m --memory-swap=5500m -f Dockerfile_ORBSLAM3 -t orbslam:latest .
docker build --memory=2200m --memory-swap=5500m -f Dockerfile_KIMERA -t kimera:latest .
bash run_docker.sh orbslam:latest /absolute/data
bash run_docker.sh kimera:latest /absolute/data
```

两个镜像顺序构建。内存较少时需要足够交换区；本次虚拟机为4GB内存、6GB交换区。ORB-SLAM3 仅构建 `stereo_inertial_euroc`，其 Optimizer.cc 单独使用 O1 以控制编译内存，其余为 Release。Kimera 使用可用的 master，实际版本记录在 `results/environment.json`。

两个系统均采用双目惯性输入、关闭显示，并处理整个序列。Kimera 使用当前版本 EuRoC 参数，标准后端 `backend_type=0`，启用视觉相对位姿约束与立体视觉初值，关闭额外 IMU 时间对齐及简化 RANSAC。`autoInitialize=0` 使用首条真值状态初始化，后续不用真值更新。ORB-SLAM3 自动初始化。旧参数曾导致后端失效，报告只统计修正后的完整运行；Kimera 平移 RMSE 约3.33米，ORB-SLAM3约0.039米。

## 时间单位和对齐

安装 NumPy、SciPy、Matplotlib、Pillow、evo。在 `slam` 目录执行：

```bash
python3 fix_timestamps.py --groundtruth /absolute/data/MH_01_easy/mav0/state_groundtruth_estimate0/data.csv --output ../results/trajectories
```

程序根据实际时间戳数量级，将纳秒换为秒，转换 Kimera 的 wxyz 四元数列为 TUM 的 xyzw 列，并核查有效值、单调性和重复时间。原始输出保存在 `slam/output`。

在仓库根目录执行：

```bash
python3 lab9/tools/轨迹评估.py
python3 lab9/tools/验证稀疏矩阵.py
```

evo 使用最近时间关联，容许差0.01秒；分别作 SE(3) 对齐，固定尺度为1。误差和关联数量保存在 `results/trajectory_summary.json`，原始/对齐轨迹图和 APE 曲线保存在同一目录。

[实验报告](../reports/LAB9_实验报告.pdf) · [课程实验要求](https://vnav.mit.edu/labs_2023/lab9/exercises.html)
