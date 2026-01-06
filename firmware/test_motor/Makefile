##############################################################################
# M3508 电机测试程序 Makefile
# 
# 使用方法:
#   make        - 编译工程
#   make flash  - 下载到开发板 (需要 st-flash 或 openocd)
#   make clean  - 清理编译文件
#   make debug  - 启动 GDB 调试
##############################################################################

######################################
# 目标名称
######################################
TARGET = test_motor

######################################
# 编译目录
######################################
BUILD_DIR = build

######################################
# 源文件
######################################
# C 源文件
C_SOURCES =  \
main.c \
can.c \
gpio.c \
tim.c \
stm32f4xx_it.c \
Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal.c \
Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_can.c \
Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_cortex.c \
Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c \
Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc.c \
Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc_ex.c \
Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr.c \
Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr_ex.c \
Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c \
Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c \
Core/Src/system_stm32f4xx.c

# ASM 启动文件
ASM_SOURCES =  \
startup_stm32f407xx.s

######################################
# 编译器
######################################
PREFIX = arm-none-eabi-
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc -x assembler-with-cpp
CP = $(PREFIX)objcopy
SZ = $(PREFIX)size
HEX = $(CP) -O ihex
BIN = $(CP) -O binary -S

######################################
# MCU 配置
######################################
CPU = -mcpu=cortex-m4
FPU = -mfpu=fpv4-sp-d16
FLOAT-ABI = -mfloat-abi=hard
MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)

######################################
# C 宏定义
######################################
C_DEFS =  \
-DUSE_HAL_DRIVER \
-DSTM32F407xx

######################################
# 头文件路径
######################################
C_INCLUDES =  \
-IInc \
-IDrivers/STM32F4xx_HAL_Driver/Inc \
-IDrivers/STM32F4xx_HAL_Driver/Inc/Legacy \
-IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
-IDrivers/CMSIS/Include

######################################
# 编译选项
######################################
ASFLAGS = $(MCU) -Wall -fdata-sections -ffunction-sections

CFLAGS = $(MCU) $(C_DEFS) $(C_INCLUDES) -Og -Wall -fdata-sections -ffunction-sections

# 调试信息
CFLAGS += -g -gdwarf-2

# 依赖文件生成
CFLAGS += -MMD -MP -MF"$(@:%.o=%.d)"

######################################
# 链接选项
######################################
# 链接脚本
LDSCRIPT = STM32F407IGHx_FLASH.ld

LIBS = -lc -lm -lnosys
LIBDIR = 
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) $(LIBDIR) $(LIBS) \
-Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections

######################################
# 编译规则
######################################
# 默认目标
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

# 对象文件列表
OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))

OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR) 
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(ASFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(HEX) $< $@
	
$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(BIN) $< $@
	
$(BUILD_DIR):
	mkdir -p $@

######################################
# 下载固件
######################################
# 使用 st-flash (需要安装 stlink 工具)
flash: $(BUILD_DIR)/$(TARGET).bin
	st-flash write $< 0x8000000

# 使用 OpenOCD
flash-openocd: $(BUILD_DIR)/$(TARGET).elf
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
	-c "program $< verify reset exit"

# 使用 JLink
flash-jlink: $(BUILD_DIR)/$(TARGET).bin
	JLinkExe -device STM32F407IG -if SWD -speed 4000 -autoconnect 1 \
	-CommanderScript jlink_flash.jlink

######################################
# 调试
######################################
debug: $(BUILD_DIR)/$(TARGET).elf
	arm-none-eabi-gdb -x gdbinit $<

######################################
# 清理
######################################
clean:
	rm -rf $(BUILD_DIR)

######################################
# 依赖
######################################
-include $(wildcard $(BUILD_DIR)/*.d)

######################################
# 帮助
######################################
help:
	@echo "可用命令:"
	@echo "  make          - 编译工程"
	@echo "  make flash    - 使用 st-flash 下载"
	@echo "  make flash-openocd - 使用 OpenOCD 下载"
	@echo "  make clean    - 清理编译文件"
	@echo "  make debug    - 启动 GDB 调试"
	@echo ""
	@echo "需要安装的工具:"
	@echo "  - arm-none-eabi-gcc (ARM 交叉编译器)"
	@echo "  - st-flash 或 openocd (固件下载)"

.PHONY: all clean flash flash-openocd flash-jlink debug help

