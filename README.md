# m3508-test

RoboMaster 开发板 C 型驱动 M3508 电机测试工程。

## 功能

通过 CAN 总线驱动 3 个 M3508 电机同向旋转。

## 硬件

| 项目 | 型号 |
|------|------|
| 主控 | RoboMaster Type C (STM32F407IGH6) |
| 电机 | M3508 × 3 |
| 电调 | C620 × 3 |
| 电源 | 24V |

## 接线

- 电调接 CAN1 总线
- 电调 ID 拨码：1, 2, 3

## 编译烧录

```bash
cd firmware/test_motor
pio run --target upload
```

## 预期现象

上电 3 秒后，三个电机以相同电流正转，绿色 LED 闪烁。

## 文档

- [操作手册](docs/操作手册.md) - AI 辅助开发经验
- [说明文档](docs/说明文档.md) - 技术细节
- [硬件资料](docs/) - 电机/电调/开发板技术手册

