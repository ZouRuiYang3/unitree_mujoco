#include <iostream>
#include <vector>
#include <opencv2/opencv.hpp>
#include <unitree/robot/channel/channel_subscriber.hpp>
#include <unitree/common/time/time_tool.hpp>
#include "msg/DepthImage_.hpp"

#define TOPIC_DEPTHIMAGE "rt/depthimage"

using namespace unitree::robot;
using namespace unitree::common;

class DepthImageReceiver
{
public:
    DepthImageReceiver(int domain_id = 0, const std::string& interface = "lo",
                      int target_width = 87, int target_height = 58,
                      float clipping_range = 2.0f, float near_clip = 0.175f)
        : depth_count_(0), 
          target_width_(target_width), 
          target_height_(target_height),
          clipping_range_(clipping_range),
          near_clip_(near_clip)
    {
        // 初始化 DDS
        ChannelFactory::Instance()->Init(domain_id, interface);
        std::cout << "DDS initialized: domain_id=" << domain_id 
                  << ", interface=" << interface << std::endl;
        
        // 创建订阅器
        depth_subscriber_.reset(
            new ChannelSubscriber<unitree_go::msg::dds_::DepthImage_>(TOPIC_DEPTHIMAGE)
        );
        depth_subscriber_->InitChannel(
            std::bind(&DepthImageReceiver::DepthImageHandler, this, std::placeholders::_1)
        );
        
        std::cout << "Subscribed to topic: " << TOPIC_DEPTHIMAGE << std::endl;
        std::cout << "Target network input size: 1×" << target_width_ << "×" << target_height_ << std::endl;
        std::cout << "Clipping range: " << clipping_range_ << " m" << std::endl;
        std::cout << "Using BICUBIC interpolation (matching PyTorch)" << std::endl;
    }
    
    ~DepthImageReceiver() = default;

private:
    // 裁剪深度图像 (参考Python: depth_image[:-2, 4:-4])
    cv::Mat CropDepthImage(const cv::Mat& depth_image)
    {
        // 去除底部2行，左右各去除4列
        int crop_bottom = 2;
        int crop_left = 4;
        int crop_right = 4;
        
        cv::Rect roi(crop_left, 0, 
                     depth_image.cols - crop_left - crop_right,
                     depth_image.rows - crop_bottom);
        return depth_image(roi).clone();
    }
    
    // 归一化深度图像 (参考Python: depth / clipping_range - 0.5)
    cv::Mat NormalizeDepthImage(const cv::Mat& depth_image)
    {
        cv::Mat normalized;
        // 将 [0, 1] 归一化范围转换为真实距离 [near_clip, far_clip]
        depth_image.convertTo(normalized, CV_32FC1, 
                             (clipping_range_ - near_clip_), near_clip_);
        // 再归一化: depth / clipping_range - 0.5
        normalized = normalized / clipping_range_ - 0.5f;
        return normalized;
    }
    
    // 完整的深度图像处理流程 (匹配Python的_process_depth_image)
    cv::Mat ProcessDepthImage(const cv::Mat& depth_image)
    {
        // 1. 裁剪
        cv::Mat cropped = CropDepthImage(depth_image);
        
        // 2. 降采样 (使用BICUBIC插值，匹配PyTorch的BICUBIC)
        cv::Mat resized;
        cv::resize(cropped, resized, 
                   cv::Size(target_width_, target_height_), 
                   0, 0, cv::INTER_CUBIC);  // INTER_CUBIC = BICUBIC插值
        
        // 3. 归一化
        cv::Mat normalized = NormalizeDepthImage(resized);
        
        return normalized;
    }

    void DepthImageHandler(const void* msg)
    {
        const unitree_go::msg::dds_::DepthImage_* depth_msg = 
            (const unitree_go::msg::dds_::DepthImage_*)msg;
        
        int width = depth_msg->width();
        int height = depth_msg->height();
        const auto& data = depth_msg->normalized_value();
        
        // 原始深度图 (已归一化到 [0,1])
        cv::Mat depth_image(height, width, CV_32FC1);
        for(int i = 0; i < height; ++i)
        {
            for(int j = 0; j < width; ++j)
            {
                depth_image.at<float>(i, j) = data[i * width + j];
            }
        }
        
        // 完整处理流程：裁剪 -> 降采样(BICUBIC) -> 归一化
        cv::Mat processed = ProcessDepthImage(depth_image);
        
        // 保存处理后的深度图
        {
            std::lock_guard<std::mutex> lock(depth_mutex_);
            latest_depth_original_ = depth_image.clone();
            latest_depth_processed_ = processed.clone();
        }
        
        depth_count_++;
        
        // 打印统计信息 (每10帧)
        if(depth_count_ % 10 == 0)
        {
            double min_val, max_val;
            cv::minMaxLoc(processed, &min_val, &max_val);
            std::cout << "[" << depth_count_ << "] Original: " << width << "×" << height
                      << " -> Processed: " << target_width_ << "×" << target_height_
                      << ", Range: [" << min_val << ", " << max_val << "]" << std::endl;
        }
        
        // 可视化网络输入 (归一化后，需要映射到[0,255])
        cv::Mat depth_viz;
        cv::Mat viz_temp = (processed + 0.5f) * 255.0f;  // 反归一化到[0,255]
        viz_temp.convertTo(depth_viz, CV_8UC1);
        cv::imshow("Depth Image (Network Input - Processed)", depth_viz);
        
        // 显示原始尺寸
        cv::Mat depth_viz_original;
        depth_image.convertTo(depth_viz_original, CV_8UC1, 255.0);
        cv::imshow("Depth Image (Original)", depth_viz_original);
        
        cv::waitKey(1);
    }

public:
    // 获取网络输入格式的深度图 (1×87×58 展平为一维数组)
    // 已经过裁剪、降采样(BICUBIC)、归一化处理
    bool GetNetworkInput(std::vector<float>& output)
    {
        std::lock_guard<std::mutex> lock(depth_mutex_);
        if(latest_depth_processed_.empty())
            return false;
        
        // 展平为一维数组: 1×87×58 = 5046 个元素
        int total_size = target_height_ * target_width_;
        output.resize(total_size);
        
        for(int i = 0; i < target_height_; ++i)
        {
            for(int j = 0; j < target_width_; ++j)
            {
                output[i * target_width_ + j] = latest_depth_processed_.at<float>(i, j);
            }
        }
        
        return true;
    }
    
    // 获取处理后的深度图 Mat (87×58, 已归一化)
    bool GetLatestDepth(cv::Mat& depth_out)
    {
        std::lock_guard<std::mutex> lock(depth_mutex_);
        if(latest_depth_processed_.empty())
            return false;
        
        depth_out = latest_depth_processed_.clone();
        return true;
    }
    
    // 获取原始分辨率深度图 Mat
    bool GetOriginalDepth(cv::Mat& depth_out)
    {
        std::lock_guard<std::mutex> lock(depth_mutex_);
        if(latest_depth_original_.empty())
            return false;
        
        depth_out = latest_depth_original_.clone();
        return true;
    }
    
    // 将归一化深度值还原为真实距离 (米)
    // 输入: 处理后的归一化值 (范围约 [-0.5, 0.5])
    // 输出: 真实距离 (米)
    cv::Mat DenormalizeDepth(const cv::Mat& normalized_depth)
    {
        cv::Mat real_depth;
        // 反归一化: (normalized + 0.5) * clipping_range
        real_depth = (normalized_depth + 0.5f) * clipping_range_;
        return real_depth;
    }

private:
    ChannelSubscriberPtr<unitree_go::msg::dds_::DepthImage_> depth_subscriber_;
    
    std::mutex depth_mutex_;
    cv::Mat latest_depth_original_;   // 原始分辨率 (320×240, 原始归一化值[0,1])
    cv::Mat latest_depth_processed_;  // 处理后的网络输入 (87×58, 归一化后约[-0.5,0.5])
    int depth_count_;
    int target_width_;
    int target_height_;
    float clipping_range_;  // 最大深度范围 (米)
    float near_clip_;       // 最近裁剪距离 (米)
};


int main(int argc, char** argv)
{
    // 参数: domain_id, interface, [target_width], [target_height]
    // 仿真: domain_id=0, interface="lo"
    // 实机: domain_id=1, interface="eth0"
    int domain_id = (argc > 1) ? std::atoi(argv[1]) : 0;
    std::string interface = (argc > 2) ? argv[2] : "lo";
    int target_width = (argc > 3) ? std::atoi(argv[3]) : 87;
    int target_height = (argc > 4) ? std::atoi(argv[4]) : 58;
    
    std::cout << "========================================" << std::endl;
    std::cout << "Depth Image for Neural Network Input" << std::endl;
    std::cout << "Processing: Crop -> BICUBIC Resize -> Normalize" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Usage: " << argv[0] << " [domain_id] [interface] [width] [height]" << std::endl;
    std::cout << "  Simulation: " << argv[0] << " 0 lo 87 58" << std::endl;
    std::cout << "  Real Robot: " << argv[0] << " 1 eth0 87 58" << std::endl;
    std::cout << "  Default network input: 1×87×58" << std::endl;
    std::cout << "========================================" << std::endl;
    
    // 创建接收器，指定网络输入尺寸
    DepthImageReceiver receiver(domain_id, interface, target_width, target_height);
    
    std::cout << "\nWaiting for depth images... (Press Ctrl+C to exit)\n" << std::endl;
    
    int loop_count = 0;
    
    // 主循环
    while(true)
    {
        sleep(1);
        loop_count++;
        
        // 方式1: 获取网络输入格式 (一维数组)
        std::vector<float> network_input;
        if(receiver.GetNetworkInput(network_input))
        {
            std::cout << "Network input ready: " << network_input.size() 
                      << " elements (1×" << target_width << "×" << target_height << ")" << std::endl;
            
            // 传递给你的神经网络推理
            // Example: your_network->forward(network_input.data());
            
            // 打印部分数据示例 (每10次)
            if(loop_count % 10 == 0) {
                std::cout << "  First 5 values: ";
                for(int i = 0; i < std::min(5, (int)network_input.size()); ++i) {
                    std::cout << network_input[i] << " ";
                }
                std::cout << std::endl;
            }
        }
        
        // 方式2: 获取 Mat 格式 (87×58, 已归一化)
        cv::Mat depth_87x58;
        if(receiver.GetLatestDepth(depth_87x58))
        {
            // 如果需要真实距离 (米)
            cv::Mat real_depth = receiver.DenormalizeDepth(depth_87x58);
            
            // 示例: 获取中心点距离
            int cx = depth_87x58.cols / 2;
            int cy = depth_87x58.rows / 2;
            float center_depth = real_depth.at<float>(cy, cx);
            std::cout << "Center depth: " << center_depth << " m (normalized: " 
                      << depth_87x58.at<float>(cy, cx) << ")" << std::endl;
        }
        
        // 如果需要原始高分辨率图像
        // cv::Mat depth_original;
        // if(receiver.GetOriginalDepth(depth_original)) {
        //     // 处理原始分辨率数据
        // }
    }
    
    return 0;
}
