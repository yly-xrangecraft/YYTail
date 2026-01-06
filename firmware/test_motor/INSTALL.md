# 命令行编译与下载指南

## 🛠️ 需要安装的工具

### macOS 安装方法

```bash
# 1. 安装 Homebrew (如果没有)
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# 2. 安装 ARM 交叉编译器
brew install --cask gcc-arm-embedded

# 3. 安装 stlink 工具 (用于下载固件)
brew install stlink

# 4. (可选) 安装 OpenOCD
brew install openocd
```

### 验证安装

```bash
# 检查编译器
arm-none-eabi-gcc --version

# 检查 stlink
st-info --version
```

---

## 📥 下载 STM32 HAL 库

由于本工程依赖 STM32 HAL 库，需要先下载：

### 方法 1: 使用脚本自动下载

```bash
cd /Users/dcclxxvii/Desktop/大疆C款开发版驱动M3508电机项目/firmware/test_motor
./setup.sh
```

### 方法 2: 手动下载

1. 访问 https://github.com/STMicroelectronics/STM32CubeF4
2. 下载并解压
3. 将以下文件夹复制到工程目录:
   - `Drivers/STM32F4xx_HAL_Driver/`
   - `Drivers/CMSIS/`

---

## 🔨 编译

```bash
cd /Users/dcclxxvii/Desktop/大疆C款开发版驱动M3508电机项目/firmware/test_motor

# 编译
make

# 输出文件在 build/ 目录
ls build/
# test_motor.elf  test_motor.hex  test_motor.bin
```

---

## 📤 下载固件到开发板

### 连接 ST-Link

1. 使用 SWD 下载线连接开发板和 ST-Link
2. ST-Link 通过 USB 连接电脑
3. 给开发板上电 (24V)

### 下载命令

```bash
# 使用 st-flash
make flash

# 或使用 OpenOCD
make flash-openocd
```

### 手动下载

```bash
# st-flash
st-flash write build/test_motor.bin 0x8000000

# openocd
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
  -c "program build/test_motor.elf verify reset exit"
```

---

## 🔍 调试

```bash
# 终端 1: 启动 OpenOCD 服务器
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg

# 终端 2: 启动 GDB
arm-none-eabi-gdb build/test_motor.elf
(gdb) target remote :3333
(gdb) monitor reset halt
(gdb) load
(gdb) continue
```

---

## ❓ 常见问题

### Q: 提示 "arm-none-eabi-gcc: command not found"

```bash
# macOS
brew install --cask gcc-arm-embedded

# 或添加到 PATH
export PATH="/Applications/ARM/bin:$PATH"
```

### Q: st-flash 无法连接开发板

1. 检查 ST-Link 是否正确连接
2. 检查开发板是否上电
3. 尝试:
   ```bash
   st-info --probe
   ```

### Q: 编译报错找不到头文件

需要先下载 HAL 库，运行:
```bash
./setup.sh
```

---

## 📋 快速命令参考

| 命令 | 功能 |
|:-----|:-----|
| `make` | 编译工程 |
| `make clean` | 清理编译文件 |
| `make flash` | 下载固件 (st-flash) |
| `make flash-openocd` | 下载固件 (OpenOCD) |
| `make help` | 显示帮助 |

