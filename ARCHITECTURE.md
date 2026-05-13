# 嵌入式分层架构设计 - 电机控制系统

## 📋 项目概述

本项目展示了一个高度解耦的嵌入式分层架构设计,适用于小车底盘、机器人等运动控制系统。通过函数指针和结构体实现各层之间的完全解耦,便于硬件移植和功能扩展。

## 🏗️ 架构设计

### 分层结构

```
┌─────────────────────────────────────────┐
│       应用层 (Application Layer)         │
│   main.c - 业务逻辑和任务调度             │
└──────────────┬──────────────────────────┘
               │ 调用接口
┌──────────────▼──────────────────────────┐
│    底盘控制层 (Chassis Control Layer)    │
│   chassis_control.h/c                    │
│   - 运动模式控制(前进/后退/转向等)        │
│   - 速度矢量控制                          │
│   - 差速运动学解算                        │
└──────────────┬──────────────────────────┘
               │ 通过函数指针调用
┌──────────────▼──────────────────────────┐
│    电机控制层 (Motor Control Layer)      │
│   motor_control.h/c                      │
│   - PID闭环速度控制                       │
│   - 开环/闭环模式切换                     │
│   - 电机状态管理                          │
└──────────────┬──────────────────────────┘
               │ 通过函数指针调用
┌──────────────▼──────────────────────────┐
│   电机抽象层 (Motor Abstraction Layer)   │
│   motor_driver.h                         │
│   - 统一的电机接口定义                    │
│   - 函数指针多态绑定                      │
└──────────────┬──────────────────────────┘
               │ 具体实现
┌──────────────▼──────────────────────────┐
│   硬件驱动层 (Hardware Driver Layer)     │
│   motor_pwm_driver.h/c                   │
│   - PWM+GPIO具体实现                      │
│   - STM32 HAL库调用                       │
└─────────────────────────────────────────┘

通用模块:
┌─────────────────────────────────────────┐
│   PID控制器 (Reusable Module)            │
│   pid_controller.h/c                     │
│   - 通用PID算法实现                       │
│   - 可被电机控制和底盘控制复用             │
└─────────────────────────────────────────┘
```

## 📁 文件说明

### 头文件 (Core/Inc/)

| 文件名 | 说明 |
|--------|------|
| `motor_driver.h` | 电机驱动抽象接口定义 |
| `motor_pwm_driver.h` | PWM电机驱动接口(PWM+GPIO实现) |
| `pid_controller.h` | 通用PID控制器接口 |
| `motor_control.h` | 电机控制器接口(带PID闭环) |
| `chassis_control.h` | 底盘控制器接口(最高层业务逻辑) |

### 源文件 (Core/Src/)

| 文件名 | 说明 |
|--------|------|
| `motor_pwm_driver.c` | PWM电机驱动实现 |
| `pid_controller.c` | PID控制器实现 |
| `motor_control.c` | 电机控制器实现 |
| `chassis_control.c` | 底盘控制器实现 |
| `motor.c` | 旧版本(已迁移,保留作参考) |
| `car_ctrl.c` | 旧版本(已迁移,保留作参考) |

## 🔑 核心设计理念

### 1. 函数指针实现多态

```c
// 电机驱动接口结构体
struct MotorDriver {
    void *hardware_handle;
    
    // 函数指针:底层硬件操作接口
    MotorStatus_t (*init)(MotorDriver_t *driver);
    MotorStatus_t (*set_speed)(MotorDriver_t *driver, int16_t speed);
    MotorStatus_t (*set_direction)(MotorDriver_t *driver, uint8_t forward);
    MotorStatus_t (*enable)(MotorDriver_t *driver, uint8_t enable);
    MotorStatus_t (*disable)(MotorDriver_t *driver);
    MotorState_t (*get_state)(MotorDriver_t *driver);
    void (*deinit)(MotorDriver_t *driver);
};
```

**优势**: 
- 上层代码不关心下层具体实现
- 可以轻松替换不同的驱动方式(PWM、步进电机、CAN总线等)
- 运行时动态绑定,支持热插拔

### 2. 结构体封装状态

```c
typedef struct {
    MotorDriver_t *driver;        // 底层驱动指针
    PID_Controller_t speed_pid;   // 速度PID控制器
    MotorControlMode_t mode;      // 控制模式
    int16_t target_speed;         // 目标速度
    int16_t current_speed;        // 当前速度
    uint8_t enabled;              // 使能标志
} MotorController_t;
```

**优势**:
- 所有状态集中管理
- 支持多个实例(左电机、右电机独立控制)
- 便于调试和监控

### 3. 分层解耦

每一层只依赖下一层的接口,不关心实现细节:

- **底盘控制层** → 调用 `MotorController_SetTargetSpeed()`
- **电机控制层** → 调用 `driver->set_speed()`
- **硬件驱动层** → 调用 `HAL_TIM_PWM_Start()`

## 💡 使用示例

### 完整初始化流程

```c
#include "chassis_control.h"

// 1. 配置电机PID参数
Motor_PID_Config_t motor_pid_cfg = {
    .kp = 1.5f,
    .ki = 0.3f,
    .kd = 0.1f,
    .integral_limit = 500.0f
};

// 2. 创建PWM电机驱动(硬件抽象层)
MotorDriver_t *left_driver = PWM_Motor_Create(&htim2, TIM_CHANNEL_1,
                                              GPIOA, GPIO_PIN_0,
                                              GPIOA, GPIO_PIN_1,
                                              1000);

MotorDriver_t *right_driver = PWM_Motor_Create(&htim3, TIM_CHANNEL_1,
                                               GPIOA, GPIO_PIN_2,
                                               GPIOA, GPIO_PIN_3,
                                               1000);

// 3. 创建电机控制器(控制层,带PID)
MotorController_t *left_ctrl = MotorController_Create(left_driver, &motor_pid_cfg);
MotorController_t *right_ctrl = MotorController_Create(right_driver, &motor_pid_cfg);

// 4. 配置底盘PID参数
Chassis_PID_Config_t vel_pid = {
    .kp = 2.0f, .ki = 0.5f, .kd = 0.2f, .integral_limit = 800.0f
};

Chassis_PID_Config_t ang_pid = {
    .kp = 3.0f, .ki = 0.8f, .kd = 0.3f, .integral_limit = 600.0f
};

// 5. 创建底盘控制器(应用层)
ChassisController_t *chassis = ChassisController_Create(left_ctrl, right_ctrl,
                                                        &vel_pid, &ang_pid);

// 6. 使能并开始运动
ChassisController_Enable(chassis);
ChassisController_SetMotion(chassis, CHASSIS_FORWARD, 500);
```

### 主循环更新

```c
while (1) {
    // 从编码器获取反馈速度
    int16_t left_feedback = get_left_encoder_speed();
    int16_t right_feedback = get_right_encoder_speed();
    
    // 更新底盘控制(PID计算和电机输出)
    ChassisController_Update(chassis, left_feedback, right_feedback);
    
    HAL_Delay(10);  // 10ms控制周期
}
```

### 动态控制示例

```c
// 方式1: 预定义运动模式
ChassisController_SetMotion(chassis, CHASSIS_TURN_LEFT, 300);

// 方式2: 速度矢量控制(更灵活)
ChassisVelocity_t vel = {
    .x_velocity = 500.0f,
    .y_velocity = 0.0f,
    .angular_velocity = 100.0f
};
ChassisController_SetVelocity(chassis, &vel);

// 停止
ChassisController_Stop(chassis);

// 禁用
ChassisController_Disable(chassis);
```

## 🔄 硬件移植指南

### 场景1: 更换电机驱动方式

如果要使用步进电机代替直流电机:

1. 创建新的驱动文件 `motor_stepper_driver.h/c`
2. 实现 `MotorDriver_t` 接口的所有函数指针
3. 修改创建函数:
   ```c
   MotorDriver_t *driver = Stepper_Motor_Create(...);
   ```
4. **上层代码完全不需要修改!**

### 场景2: 更换MCU平台

如果从STM32F103迁移到STM32F4:

1. 只需修改 `motor_pwm_driver.c` 中的HAL库调用
2. 其他所有文件无需改动

### 场景3: 添加新运动模式

在 `chassis_control.c` 中添加:

```c
case CHASSIS_STRAFE_LEFT:  // 全向底盘横向移动
    left_speed = -speed;
    right_speed = speed;
    break;
```

## ✨ 架构优势

### 1. 完全解耦
- 上层不依赖下层的具体实现
- 可以独立测试每一层
- 便于团队协作开发

### 2. 高度可移植
- 更换硬件只需重写驱动层
- 支持多种驱动方式并存
- 跨平台复用控制算法

### 3. 易于扩展
- 添加新电机类型:实现新的 `MotorDriver_t`
- 添加新运动模式:扩展 `ChassisMotion_t`
- 添加传感器融合:在Update中集成

### 4. 清晰的职责划分
- 硬件驱动层:只管硬件操作
- 电机控制层:只管单电机PID
- 底盘控制层:只管运动学解算
- 应用层:只管业务逻辑

### 5. 支持多种控制策略
- 开环控制:直接设置PWM
- 闭环控制:PID速度控制
- 可运行时切换模式

## 📊 性能优化建议

1. **控制周期**: 根据电机响应速度调整,一般5-20ms
2. **PID参数整定**: 先调P,再加I,最后加D
3. **积分限幅**: 防止积分饱和导致超调
4. **编码器滤波**: 对速度反馈进行低通滤波
5. **中断优先级**: 确保控制中断优先级高于通信中断

## 🛠️ 注意事项

1. **定时器配置**: 确保TIM2/TIM3已正确初始化
2. **GPIO配置**: 方向引脚和使能引脚需要配置为输出模式
3. **编码器接口**: 如果使用闭环控制,需要配置编码器接口
4. **电源管理**: 注意电机电流限制,避免过流保护
5. **安全保护**: 建议添加过流、过温、堵转等保护机制

## 📝 版本历史

- **v2.0** (2026-05-13): 完整分层架构重构
  - 新增函数指针多态机制
  - 新增PID控制器通用模块
  - 新增底盘控制层
  - 完善注释和文档
  
- **v1.0** (2026-05-13): 初始版本
  - 基础电机控制
  - 简单小车控制

## 👤 作者

729DHS - guo_114@outlook.com

## 📄 许可证

本项目遵循MIT许可证
