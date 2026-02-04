cmake_minimum_required(VERSION 3.16)
project(stand_go2)

list(APPEND CMAKE_PREFIX_PATH "/opt/unitree_robotics/lib/cmake")
find_package(unitree_sdk2 REQUIRED)
find_package(OpenCV REQUIRED)

# stand_go2 示例
add_executable(stand_go2 stand_go2.cpp)
target_link_libraries(stand_go2 unitree_sdk2)

# depth_subscriber - 深度图像DDS订阅器
add_executable(depth_subscriber 
    depth_subscriber.cpp
    ${CMAKE_SOURCE_DIR}/../../simulate/src/msg/DepthImage_.cpp
)
target_link_libraries(depth_subscriber
    unitree_sdk2
    ${OpenCV_LIBS}
)
target_include_directories(depth_subscriber PRIVATE
    ${CMAKE_SOURCE_DIR}/../../simulate/src
)

# footforce_subscriber - 足端力DDS订阅器
add_executable(footforce_subscriber 
    footforce_subscriber.cpp
)
target_link_libraries(footforce_subscriber
    unitree_sdk2
)

# test_lowstate_footforce - 测试 LowState 中的 foot_force 字段
add_executable(test_lowstate_footforce
    test_lowstate_footforce.cpp
)
target_link_libraries(test_lowstate_footforce
    unitree_sdk2
)

SET(CMAKE_BUILD_TYPE Release)