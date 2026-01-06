#!/bin/bash
##############################################################################
# STM32 HAL 库下载脚本
# 自动下载并配置 STM32CubeF4 HAL 库
##############################################################################

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "========================================"
echo "  STM32 HAL 库下载与配置脚本"
echo "========================================"
echo ""

# 检查是否已存在
if [ -d "Drivers/STM32F4xx_HAL_Driver" ]; then
    echo "✅ HAL 库已存在，跳过下载"
    exit 0
fi

echo "📥 下载 STM32CubeF4..."
echo ""

# 创建临时目录
TEMP_DIR=$(mktemp -d)
trap "rm -rf $TEMP_DIR" EXIT

# 下载 STM32CubeF4 (只下载需要的部分)
CUBE_URL="https://github.com/STMicroelectronics/STM32CubeF4/archive/refs/heads/master.zip"

echo "下载中... (文件较大，请耐心等待)"
curl -L "$CUBE_URL" -o "$TEMP_DIR/cube.zip" --progress-bar

echo ""
echo "📦 解压中..."
unzip -q "$TEMP_DIR/cube.zip" -d "$TEMP_DIR"

echo ""
echo "📁 复制文件..."

# 创建目录结构
mkdir -p Drivers/STM32F4xx_HAL_Driver/Inc
mkdir -p Drivers/STM32F4xx_HAL_Driver/Src
mkdir -p Drivers/CMSIS/Device/ST/STM32F4xx/Include
mkdir -p Drivers/CMSIS/Include
mkdir -p Core/Src

# 复制 HAL 驱动
cp -r "$TEMP_DIR/STM32CubeF4-master/Drivers/STM32F4xx_HAL_Driver/Inc/"* Drivers/STM32F4xx_HAL_Driver/Inc/
cp -r "$TEMP_DIR/STM32CubeF4-master/Drivers/STM32F4xx_HAL_Driver/Src/"* Drivers/STM32F4xx_HAL_Driver/Src/

# 复制 CMSIS
cp -r "$TEMP_DIR/STM32CubeF4-master/Drivers/CMSIS/Device/ST/STM32F4xx/Include/"* Drivers/CMSIS/Device/ST/STM32F4xx/Include/
cp -r "$TEMP_DIR/STM32CubeF4-master/Drivers/CMSIS/Include/"* Drivers/CMSIS/Include/

# 复制启动文件
cp "$TEMP_DIR/STM32CubeF4-master/Drivers/CMSIS/Device/ST/STM32F4xx/Source/Templates/gcc/startup_stm32f407xx.s" .

# 复制 system 文件
cp "$TEMP_DIR/STM32CubeF4-master/Drivers/CMSIS/Device/ST/STM32F4xx/Source/Templates/system_stm32f4xx.c" Core/Src/

echo ""
echo "✅ HAL 库配置完成！"
echo ""
echo "现在可以运行:"
echo "  make        # 编译"
echo "  make flash  # 下载到开发板"
echo ""

