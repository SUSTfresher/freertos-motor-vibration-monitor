# FreeRTOS Motor Vibration Monitor

一个基于 STM32F103、FreeRTOS 和 Qt 的电机振动监测实验项目。

STM32 运行开环 FOC 电机控制、MPU6050 数据采集与振动特征计算；Qt 上位机通过 USB-TTL 串口设置目标速度，并实时显示三轴加速度、RMS 和 Peak 曲线。

> 注意：当前 `target` 是开环速度命令（rad/s），并非编码器测得的真实转速。项目尚未实现速度闭环控制。

## 功能

- FreeRTOS 多任务：电机控制、传感器采集、OLED 显示、UART 通信。
- SimpleFOC 风格三相 PWM 开环驱动无刷直流电机。
- MPU6050 三轴加速度采集，采样周期为 10 ms。
- 使用相邻采样差分 `Delta` 计算 100 个样本窗口（约 1 秒）的 RMS 与 Peak。
- SSD1306 OLED 显示 Ax、Ay、Az。
- UART 115200 bps 双向通信：Qt 可设定目标转速，STM32 连续上报传感器数据。
- Qt 6 上位机实时绘制 Ax、Ay、Az、RMS、Peak 历史曲线。

## 仓库结构

```text
rtos_demo/       STM32F103 + FreeRTOS 固件（Keil MDK 工程）
  Hardware/      MPU6050、OLED、UART、PWM 等硬件驱动
  SimpleFOC/     开环 FOC 电机控制代码
  User/main.c    任务创建、数据处理和串口协议
MotorMonitor/    Qt 6 上位机（CMake 工程）
```

## 硬件与接线

### STM32F103 引脚分配

| STM32 引脚 | 外设/模块引脚 | 用途 | 说明 |
| --- | --- | --- | --- |
| PA0 | 电机驱动器 INHA/相 A PWM | TIM2_CH1 | 三相 PWM |
| PA1 | 电机驱动器 INHB/相 B PWM | TIM2_CH2 | 三相 PWM |
| PA2 | 电机驱动器 INHC/相 C PWM | TIM2_CH3 | 三相 PWM |
| PA9 | USB-TTL RX | USART1_TX | STM32 向电脑发送数据 |
| PA10 | USB-TTL TX | USART1_RX | 电脑向 STM32 发送指令 |
| PB8 | OLED SCL | 软件 I2C 时钟 |
| PB9 | OLED SDA | 软件 I2C 数据 |
| PB10 | MPU6050 SCL | 软件 I2C 时钟 |
| PB11 | MPU6050 SDA | 软件 I2C 数据 |
| PB12 | 预留 | 电机驱动器 EN | 当前尚未接入软件使能逻辑 |
| 3.3V / GND | OLED、MPU6050、USB-TTL | 供电与共地 | 所有低压模块必须共地 |

### 电机驱动部分

| 连接 | 说明 |
| --- | --- |
| 三相 PWM | PA0、PA1、PA2 分别连接电机驱动板三路 PWM 输入；请按自己驱动板丝印核对相序。 |
| 电机相线 | 电机 U/V/W 接驱动板 U/V/W。若旋转方向不符合预期，可调整相线顺序或软件目标速度符号。 |
| 电机电源 | 驱动板电源使用独立 12 V 电源，不能由 STM32 的 3.3 V 供电。 |
| 地线 | STM32 GND、驱动板信号 GND、USB-TTL GND 必须相连。 |
| EN | 当前实验中 EN 接 3.3 V，驱动板上电即使能。后续建议改接 PB12，实现软件启停和故障急停。 |

### 现有引脚冲突

- `Hardware/LED.c` 中 LED 使用 PA1、PA2，但这两个引脚已被 TIM2 的电机 PWM 使用。当前 `main.c` 未调用 `LED_Init()`，因此没有实际冲突；不能再直接启用该 LED 驱动。
- `Hardware/Key.c` 旧代码中使用 PB11，而 PB11 现在已作为 MPU6050 的 SDA。当前 `main.c` 未调用 `Key_Init()`；后续要使用按键应迁移到空闲引脚。

## 软件架构

```text
MotorTask (priority 3, 1 ms)
    move(target)

SensorTask (priority 2, 10 ms)
    MPU6050 -> Delta/RMS/Peak -> Queue -> UART DATA frame

DisplayTask (priority 1)
    Queue -> OLED

UartTask (priority 1, 10 ms)
    UART command -> target
```

队列长度为 1，只保留最新传感器结果，OLED 任务不会因显示较慢而积压旧数据。

## 串口协议

串口参数：`115200, 8N1`。

### Qt/PC 发给 STM32

```text
T10\r\n
```

`T` 后面是开环目标速度，单位 rad/s。例如 `T6.28`、`T10`、`T0`。

### STM32 发给 Qt/PC

```text
DATA,target,Ax,Ay,Az,Delta,RMS,Peak\r\n
```

示例：

```text
DATA,12.00,5844,-4208,-14044,520,318,900
```

`Ax/Ay/Az` 是 MPU6050 原始加速度计数据；模块姿态会改变各轴重力投影的正负和静态偏置。

## 构建与运行

### STM32 固件

1. 使用 Keil MDK 打开 `rtos_demo/Project.uvprojx`。
2. 编译并下载到 STM32F103。
3. 接好 USB-TTL：`PA9 -> TTL RX`、`PA10 -> TTL TX`、`GND -> GND`。
4. 启动 Qt 上位机，连接正确 COM 口，设置目标速度。

### Qt 上位机

1. 使用 Qt Creator 打开 `MotorMonitor/CMakeLists.txt`。
2. 选择包含 Widgets、SerialPort、Charts 的 Qt 6 Desktop Kit。
3. 配置、编译、运行，连接 USB-TTL 对应的 COM 口。

## 后续计划

- 驱动板 EN 改接 PB12，实现上位机软件启停与急停。
- 分离原始加速度图和 RMS/Peak 趋势图，并增加报警阈值。
- 增加采集开始/暂停、CSV 数据导出和实验记录。
- 加入编码器或霍尔传感器，测量真实转速，完成闭环 PID 控制。
- 扩展通信协议：命令确认、状态上报和校验。
