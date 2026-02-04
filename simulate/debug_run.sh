#!/bin/bash
# Debug script for unitree_mujoco
# Usage: ./debug_run.sh

cd "$(dirname "$0")"

# 设置核心转储
ulimit -c unlimited
echo "Core dump enabled (ulimit -c unlimited)"

# 创建日志目录
mkdir -p logs
LOG_FILE="logs/debug_$(date +%Y%m%d_%H%M%S).log"

echo "=========================================="
echo "MuJoCo Debug Run"
echo "Log file: $LOG_FILE"
echo "=========================================="

# 检查是否存在 debug 版本
if [ -f "build/unitree_mujoco_debug" ]; then
    EXECUTABLE="build/unitree_mujoco_debug"
else
    EXECUTABLE="build/unitree_mujoco"
fi

echo "Executable: $EXECUTABLE"
echo ""

# 使用 GDB 运行（如果可用）
if command -v gdb &> /dev/null; then
    echo "Running with GDB..."
    echo "Commands:"
    echo "  - Type 'run' to start"
    echo "  - When it crashes, type 'bt' for backtrace"
    echo "  - Type 'quit' to exit"
    echo ""
    
    gdb -ex "set logging file $LOG_FILE" \
        -ex "set logging enabled on" \
        -ex "set print thread-events off" \
        -ex "handle SIGPIPE nostop noprint pass" \
        -ex "run" \
        -ex "bt full" \
        -ex "info registers" \
        -ex "quit" \
        --args $EXECUTABLE 2>&1 | tee -a $LOG_FILE
else
    echo "GDB not found, running directly with output logging..."
    $EXECUTABLE 2>&1 | tee $LOG_FILE
fi

echo ""
echo "=========================================="
echo "Debug session ended"
echo "Log saved to: $LOG_FILE"
echo "=========================================="

# 检查是否有 core dump
if [ -f core* ]; then
    echo "Core dump found! Analyze with:"
    echo "  gdb $EXECUTABLE core"
fi
