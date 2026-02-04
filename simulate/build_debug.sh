#!/bin/bash
# Build debug version of unitree_mujoco
# Usage: ./build_debug.sh

cd "$(dirname "$0")"

echo "=========================================="
echo "Building Debug Version"
echo "=========================================="

# 创建 debug build 目录
mkdir -p build_debug
cd build_debug

# 使用 Debug 模式编译
cmake -DCMAKE_BUILD_TYPE=Debug ..

# 编译
make -j$(nproc) 2>&1 | tee build_debug.log

if [ $? -eq 0 ]; then
    echo ""
    echo "=========================================="
    echo "Build successful!"
    echo "Debug executable: build_debug/unitree_mujoco"
    echo ""
    echo "To run with GDB:"
    echo "  cd build_debug && gdb ./unitree_mujoco"
    echo ""
    echo "Or use the debug script:"
    echo "  ./debug_run.sh"
    echo "=========================================="
    
    # 复制到 build 目录作为备用
    cp unitree_mujoco ../build/unitree_mujoco_debug 2>/dev/null
else
    echo ""
    echo "=========================================="
    echo "Build FAILED! Check build_debug.log"
    echo "=========================================="
    exit 1
fi
