# 深度图像 DDS 订阅器使用说明

## 简介

这是一个基于 Unitree SDK2 的深度图像 DDS 订阅器，支持从仿真环境和真实机器人获取深度相机数据。

## 编译

```bash
cd /home/langyi/unitree_mujoco/example/cpp
mkdir -p build && cd build
cmake ..
make depth_subscriber
```

## 运行

### 仿真环境

1. 启动仿真器（需要先在 `simulate/config.yaml` 中设置 `enable_depth: 1`）：
   ```bash
   cd /home/langyi/unitree_mujoco/simulate/build
   ./unitree_mujoco
   ```

2. 运行深度订阅器：
   ```bash
   cd /home/langyi/unitree_mujoco/example/cpp/build
   ./depth_subscriber 0 lo
   ```

### 真实机器人

```bash
./depth_subscriber 1 eth0
```

参数说明：
- 第一个参数：DDS domain_id（仿真用 0，实机用 1）
- 第二个参数：网络接口（本地用 "lo"，实机用 "eth0" 或 "wlan0"）

## 配置说明

### simulate/config.yaml

```yaml
# DDS 配置
domain_id: 0        # 仿真环境使用 0
interface: "lo"     # 仿真环境使用 "lo"

# 深度相机配置
enable_depth: 1     # 启用深度相机
depth_width: 320    # 深度图像宽度
depth_height: 240   # 深度图像高度
crop_left: 8        # 左侧裁剪像素
far_clip: 10.0      # 远裁剪平面（米）
near_clip: 0.175    # 近裁剪平面（米）
depth_dt: 0.1       # 深度图像发布频率（秒）
```

## 代码说明

### 核心功能

1. **DDS 订阅**：订阅 topic `"rt/depthimage"`
2. **数据格式**：
   - 消息类型：`unitree_go::msg::dds_::DepthImage_`
   - 深度值：归一化到 [0,1] 范围
   - 真实距离：`real_depth = normalized_value * (far_clip - near_clip) + near_clip`

3. **线程安全**：使用 `std::mutex` 保护共享数据

### 关键 API

```cpp
// 获取最新深度图
cv::Mat depth;
bool success = receiver.GetLatestDepth(depth);

// 将归一化深度值还原为真实距离
cv::Mat real_depth = DepthImageReceiver::DenormalizeDepth(depth, 0.175f, 10.0f);

// 访问特定像素的深度
float depth_at_center = real_depth.at<float>(cy, cx);  // 单位：米
```

## Sim2Real 切换

只需修改 domain_id 和 interface 参数即可在仿真和实机之间切换，无需修改代码。

| 环境 | domain_id | interface | 命令 |
|------|-----------|-----------|------|
| 仿真 | 0 | lo | `./depth_subscriber 0 lo` |
| 实机 | 1 | eth0 | `./depth_subscriber 1 eth0` |

## 注意事项

1. 确保 `simulate/config.yaml` 中 `enable_depth` 设置为 1
2. domain_id 需要与发布端保持一致
3. 仿真环境使用 "lo" 接口，实机使用 "eth0" 或对应的网络接口
4. 深度值已归一化，需要使用 `DenormalizeDepth()` 还原真实距离
5. 回调函数中避免耗时操作，数据处理应在主线程进行
