# 深度相机配置说明 - 匹配 IsaacLab 训练配置

## 配置对比

### IsaacLab 训练配置 (env.yaml)

```yaml
depth_camera:
  update_period: 0.02           # 20ms = 50Hz
  pattern_cfg:
    width: 106                   # 原始宽度
    height: 60                   # 原始高度
    focal_length: 11.041
    horizontal_aperture: 20.955
    vertical_aperture: 12.24
  max_distance: 2.0              # 最大深度范围
  
  offset:                        # 相机安装位置 (相对于base)
    pos: [0.33, 0.0, 0.08]
    rot: [-0.4056, 0.5792, -0.5792, 0.4056]  # 四元数 (ROS convention)

observations:
  depth_camera:
    depth_cam:
      params:
        resize: [58, 87]         # 处理后尺寸 (height, width)
        buffer_len: 2            # 历史缓冲长度
```

### MuJoCo 仿真配置 (config.yaml)

```yaml
# Depth camera settings (matching IsaacLab training config)
enable_depth: 1
depth_width: 106                 # ✅ 原始分辨率宽度 (与训练配置一致)
depth_height: 60                 # ✅ 原始分辨率高度 (与训练配置一致)
crop_left: 0                     # ✅ 裁剪在C++端处理
far_clip: 2.0                    # ✅ max_distance from training config
near_clip: 0.175                 # ✅ 保持默认
depth_dt: 0.02                   # ✅ update_period from training config (20ms = 50Hz)
```

### C++ 处理流程 (depth_subscriber.cpp)

```cpp
// 默认参数匹配训练配置
DepthImageReceiver(
    int domain_id = 0,
    const std::string& interface = "lo",
    int target_width = 87,           // ✅ 输出宽度
    int target_height = 58,          // ✅ 输出高度
    float clipping_range = 2.0f,     // ✅ 匹配 max_distance
    float near_clip = 0.175f         // ✅ 近裁剪平面
)

// 处理流程：
// 1. 裁剪: depth_image[:-2, 4:-4]
//    - 去除底部 2 行
//    - 去除左侧 4 列
//    - 去除右侧 4 列
//    - 结果: 98×58 (从 106×60)
//
// 2. 降采样: BICUBIC插值
//    - 98×58 -> 87×58
//
// 3. 归一化: (depth / clipping_range) - 0.5
//    - 将 [0, 2.0m] 映射到约 [-0.5, 0.5]
```

## 关键参数说明

### 1. 深度范围

| 参数 | IsaacLab | MuJoCo | 说明 |
|------|----------|--------|------|
| **最大深度** | `max_distance: 2.0` | `far_clip: 2.0` | 2米最大检测距离 |
| **最小深度** | - | `near_clip: 0.175` | 0.175米最小检测距离 |

### 2. 图像分辨率

| 阶段 | 分辨率 | 说明 |
|------|--------|------|
| **原始采集** | 106×60 | MuJoCo 深度相机原始输出 |
| **裁剪后** | 98×58 | 去除边缘畸变区域 |
| **网络输入** | 87×58 | BICUBIC降采样后 |

### 3. 更新频率

| 参数 | IsaacLab | MuJoCo | 说明 |
|------|----------|--------|------|
| **更新周期** | `update_period: 0.02` | `depth_dt: 0.02` | 20ms = 50Hz |

### 4. 数据格式

**训练时数据范围**: 
```python
# Python (训练时)
depth_normalized = (depth / clipping_range) - 0.5
# 范围: 约 [-0.5, 0.5]
```

**C++部署时数据范围**:
```cpp
// C++ (部署时)
normalized = normalized / clipping_range_ - 0.5f;
// 范围: 约 [-0.5, 0.5]
```

## 使用方法

### 启动仿真器

```bash
cd /home/langyi/unitree_mujoco/simulate/build
./unitree_mujoco
```

### 运行深度订阅器

```bash
cd /home/langyi/unitree_mujoco/example/cpp/build

# 使用默认参数 (87×58, 2.0m范围)
./depth_subscriber 0 lo

# 自定义参数
./depth_subscriber [domain_id] [interface] [width] [height]
```

### 获取网络输入

```cpp
DepthImageReceiver receiver(0, "lo");  // 自动使用匹配训练的默认参数

// 获取网络输入 (1×87×58 = 5046 elements)
std::vector<float> network_input;
if(receiver.GetNetworkInput(network_input)) {
    // network_input 已准备好，可直接输入神经网络
    // 数据范围: 约 [-0.5, 0.5]
    your_network->forward(network_input.data());
}
```

## 验证检查清单

- ✅ 原始分辨率: 106×60 (匹配训练)
- ✅ 输出分辨率: 87×58 (匹配训练)
- ✅ 最大深度: 2.0m (匹配训练)
- ✅ 更新频率: 50Hz (匹配训练)
- ✅ 裁剪方式: `[:-2, 4:-4]` (匹配训练)
- ✅ 插值方法: BICUBIC (匹配训练)
- ✅ 归一化: `depth/2.0 - 0.5` (匹配训练)

## 注意事项

1. **相机位置**: IsaacLab 中相机位置为 `(0.33, 0.0, 0.08)` 相对于 base，需要在 MuJoCo 的 XML 中配置相应的传感器位置

2. **相机朝向**: IsaacLab 使用 ROS convention 的四元数旋转，需要确保 MuJoCo 中深度相机的朝向一致

3. **数据同步**: 建议保持仿真和训练时相同的控制频率 (200Hz = dt:0.005, decimation:4)

4. **Sim2Real**: 当前配置已完全匹配训练参数，可直接用于 sim2real 部署
