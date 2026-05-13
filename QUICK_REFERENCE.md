/**
 * @file        QUICK_REFERENCE.md
 * @brief       分层架构快速参考手册
 * @date        2026-05-13
 */

# 🚀 快速参考手册

## ⚠️ 重要说明:内存管理

**本项目已完全移除malloc/free,采用对象池模式!**

- ✅ 所有对象在编译时静态分配
- ✅ 使用对象池管理器动态分配/释放
- ✅ 无内存碎片风险
- ✅ 执行时间可预测
- ✅ 适合长期运行的嵌入式系统

详见 [MEMORY_MANAGEMENT.md](MEMORY_MANAGEMENT.md)

## 📌 API速查

### 电机驱动层 (motor_driver.h)

```c
// 创建PWM电机驱动
MotorDriver_t* PWM_Motor_Create(
    TIM_HandleTypeDef *htim,    // 定时器句柄
    uint32_t channel,            // PWM通道
    GPIO_TypeDef *dir_port,      // 方向端口
    uint16_t dir_pin,            // 方向引脚
    GPIO_TypeDef *en_port,       // 使能端口
    uint16_t en_pin,             // 使能引脚
    uint16_t max_pwm             // 最大PWM值
);

// 销毁驱动
void PWM_Motor_Destroy(MotorDriver_t *driver);
```

### 电机控制层 (motor_control.h)

```c
// 创建电机控制器
MotorController_t* MotorController_Create(
    MotorDriver_t *driver,              // 底层驱动
    const Motor_PID_Config_t *pid_cfg   // PID配置(NULL=开环)
);

// 设置目标速度 (-1000 ~ 1000)
MotorStatus_t MotorController_SetTargetSpeed(
    MotorController_t *ctrl, 
    int16_t speed
);

// 使能/禁用电机
MotorStatus_t MotorController_Enable(MotorController_t *ctrl);
MotorStatus_t MotorController_Disable(MotorController_t *ctrl);

// 更新控制(主循环中调用)
void MotorController_Update(
    MotorController_t *ctrl, 
    int16_t measured_speed  // 编码器反馈
);

// 获取状态
int16_t MotorController_GetCurrentSpeed(MotorController_t *ctrl);
MotorState_t MotorController_GetState(MotorController_t *ctrl);
```

### 底盘控制层 (chassis_control.h)

```c
// 创建底盘控制器
ChassisController_t* ChassisController_Create(
    MotorController_t *left_motor,
    MotorController_t *right_motor,
    const Chassis_PID_Config_t *vel_pid,     // 线速度PID
    const Chassis_PID_Config_t *angular_pid  // 角速度PID
);

// 运动模式控制
MotorStatus_t ChassisController_SetMotion(
    ChassisController_t *chassis,
    ChassisMotion_t motion,   // CHASSIS_FORWARD等
    uint16_t speed            // 0-1000
);

// 速度矢量控制
MotorStatus_t ChassisController_SetVelocity(
    ChassisController_t *chassis,
    const ChassisVelocity_t *velocity
);

// 基本控制
MotorStatus_t ChassisController_Enable(ChassisController_t *chassis);
MotorStatus_t ChassisController_Disable(ChassisController_t *chassis);
MotorStatus_t ChassisController_Stop(ChassisController_t *chassis);

// 更新控制(主循环中调用)
void ChassisController_Update(
    ChassisController_t *chassis,
    int16_t left_feedback,
    int16_t right_feedback
);

// 获取状态
ChassisVelocity_t ChassisController_GetCurrentVelocity(
    ChassisController_t *chassis
);
```

### PID控制器 (pid_controller.h)

```c
// 初始化PID
void PID_Init(PID_Controller_t *pid, const PID_Config_t *config);

// 计算PID输出
float PID_Compute(
    PID_Controller_t *pid,
    float setpoint,    // 设定值
    float feedback     // 反馈值
);

// 复位PID
void PID_Reset(PID_Controller_t *pid);

// 设置输出限幅
void PID_SetLimits(PID_Controller_t *pid, float min, float max);
```

## 🎯 常用运动模式

```c
typedef enum {
    CHASSIS_STOP = 0,         // 停止
    CHASSIS_FORWARD,          // 前进
    CHASSIS_BACKWARD,         // 后退
    CHASSIS_TURN_LEFT,        // 左转(差速)
    CHASSIS_TURN_RIGHT,       // 右转(差速)
    CHASSIS_ROTATE_LEFT,      // 原地左旋
    CHASSIS_ROTATE_RIGHT      // 原地右旋
} ChassisMotion_t;
```

## 🔧 典型代码模板

### 初始化模板

```c
// 在main()的USER CODE BEGIN 2中

// 1. 配置PID参数
Motor_PID_Config_t motor_pid = {
    .kp = 1.5f, .ki = 0.3f, .kd = 0.1f, .integral_limit = 500.0f
};

Chassis_PID_Config_t vel_pid = {
    .kp = 2.0f, .ki = 0.5f, .kd = 0.2f, .integral_limit = 800.0f
};

Chassis_PID_Config_t ang_pid = {
    .kp = 3.0f, .ki = 0.8f, .kd = 0.3f, .integral_limit = 600.0f
};

// 2. 创建驱动和控制器
MotorDriver_t *left_drv = PWM_Motor_Create(&htim2, TIM_CHANNEL_1,
                                           GPIOA, GPIO_PIN_0,
                                           GPIOA, GPIO_PIN_1, 1000);
MotorDriver_t *right_drv = PWM_Motor_Create(&htim3, TIM_CHANNEL_1,
                                            GPIOA, GPIO_PIN_2,
                                            GPIOA, GPIO_PIN_3, 1000);

MotorController_t *left_ctrl = MotorController_Create(left_drv, &motor_pid);
MotorController_t *right_ctrl = MotorController_Create(right_drv, &motor_pid);

ChassisController_t *chassis = ChassisController_Create(
    left_ctrl, right_ctrl, &vel_pid, &ang_pid
);

// 3. 使能并开始运动
ChassisController_Enable(chassis);
ChassisController_SetMotion(chassis, CHASSIS_FORWARD, 500);
```

### 主循环模板

```c
// 在while(1)的USER CODE BEGIN 3中

// 读取编码器(需要根据实际硬件实现)
int16_t left_speed = get_left_encoder_rpm();
int16_t right_speed = get_right_encoder_rpm();

// 更新控制
ChassisController_Update(chassis, left_speed, right_speed);

// 控制周期
HAL_Delay(10);
```

### 遥控器控制模板

```c
// 根据遥控指令切换运动模式
if (remote_forward) {
    ChassisController_SetMotion(chassis, CHASSIS_FORWARD, remote_speed);
} else if (remote_backward) {
    ChassisController_SetMotion(chassis, CHASSIS_BACKWARD, remote_speed);
} else if (remote_left) {
    ChassisController_SetMotion(chassis, CHASSIS_TURN_LEFT, remote_speed);
} else if (remote_right) {
    ChassisController_SetMotion(chassis, CHASSIS_TURN_RIGHT, remote_speed);
} else {
    ChassisController_Stop(chassis);
}
```

### 自主导航模板

```c
// 路径跟踪示例
typedef enum {
    STATE_IDLE,
    STATE_MOVING,
    STATE_TURNING,
    STATE_STOPPED
} RobotState_t;

RobotState_t state = STATE_IDLE;

switch (state) {
    case STATE_IDLE:
        if (start_command) {
            ChassisController_Enable(chassis);
            state = STATE_MOVING;
        }
        break;
        
    case STATE_MOVING:
        ChassisController_SetMotion(chassis, CHASSIS_FORWARD, 500);
        if (distance_to_target < 1.0f) {
            state = STATE_TURNING;
        }
        break;
        
    case STATE_TURNING:
        ChassisController_SetMotion(chassis, CHASSIS_ROTATE_RIGHT, 200);
        if (angle_error < 5.0f) {
            state = STATE_MOVING;
        }
        break;
        
    case STATE_STOPPED:
        ChassisController_Disable(chassis);
        break;
}
```

## ⚙️ PID参数整定指南

### 电机速度PID

```c
// 初始值建议
Motor_PID_Config_t pid = {
    .kp = 1.0f,           // 从较小值开始
    .ki = 0.1f,           // 积分要小,避免超调
    .kd = 0.05f,          // 微分可选
    .integral_limit = 500.0f  // 限制积分累积
};

// 整定步骤:
// 1. 设ki=0, kd=0, 逐渐增大kp直到系统稳定振荡
// 2. 将kp设为临界值的60%
// 3. 逐渐增大ki消除稳态误差
// 4. 如有需要,添加kd抑制超调
```

### 底盘速度PID

```c
// 通常比电机PID增益更大
Chassis_PID_Config_t vel_pid = {
    .kp = 2.0f,           // 线速度比例增益
    .ki = 0.5f,           // 线速度积分增益
    .kd = 0.2f,           // 线速度微分增益
    .integral_limit = 800.0f
};

Chassis_PID_Config_t ang_pid = {
    .kp = 3.0f,           // 角速度比例增益(通常更大)
    .ki = 0.8f,           // 角速度积分增益
    .kd = 0.3f,           // 角速度微分增益
    .integral_limit = 600.0f
};
```

## 🐛 常见问题排查

### 问题1: 电机不转

**检查清单**:
- [ ] GPIO是否正确初始化?
- [ ] 定时器PWM是否启动?
- [ ] 使能引脚是否为高电平?
- [ ] 速度值是否在-1000~1000范围内?

```c
// 调试代码
MotorState_t state = MotorController_GetState(left_ctrl);
printf("Running: %d, Speed: %d, Fault: %d\n", 
       state.is_running, state.current_speed, state.fault_flag);
```

### 问题2: PID不工作

**检查清单**:
- [ ] 是否提供了PID配置(非NULL)?
- [ ] 是否调用了Update函数?
- [ ] 编码器反馈是否正确?
- [ ] PID参数是否合理?

```c
// 检查PID状态
printf("Error: %.2f, Output: %.2f, Integral: %.2f\n",
       ctrl->speed_pid.state.error,
       ctrl->speed_pid.state.output,
       ctrl->speed_pid.state.integral);
```

### 问题3: 小车走偏

**原因**: 左右电机特性不一致

**解决方案**:
```c
// 方法1: 软件补偿
int16_t left_compensated = (int16_t)(left_speed * 1.05f);  // 左电机慢5%

// 方法2: 分别整定左右电机PID
Motor_PID_Config_t left_pid = {.kp = 1.5f, ...};
Motor_PID_Config_t right_pid = {.kp = 1.6f, ...};  // 稍微不同的参数
```

### 问题4: 响应太慢/太快

**调整控制周期**:
```c
// 更快响应: 减小延时
HAL_Delay(5);   // 5ms = 200Hz

// 更稳定: 增大延时
HAL_Delay(20);  // 20ms = 50Hz
```

## 📊 性能监控

### 添加运行统计

```c
// 在底盘控制器中添加统计
typedef struct {
    uint32_t update_count;
    float avg_error;
    float max_error;
    uint32_t fault_count;
} ChassisStats_t;

// 在Update中更新统计
void ChassisController_Update(...) {
    chassis->stats.update_count++;
    
    float error = fabs(chassis->target_velocity.x_velocity - 
                      chassis->current_velocity.x_velocity);
    chassis->stats.avg_error = (chassis->stats.avg_error * 0.99f) + (error * 0.01f);
    if (error > chassis->stats.max_error) {
        chassis->stats.max_error = error;
    }
}
```

## 🔐 安全保护建议

```c
// 1. 过流保护
if (current > MAX_CURRENT) {
    ChassisController_Disable(chassis);
    return MOTOR_ERROR;
}

// 2. 堵转检测
if (abs(target_speed) > 100 && abs(current_speed) < 10) {
    stall_counter++;
    if (stall_counter > 100) {  // 持续1秒堵转
        ChassisController_Disable(chassis);
    }
} else {
    stall_counter = 0;
}

// 3. 速度限幅
int16_t clamp_speed(int16_t speed) {
    if (speed > 1000) return 1000;
    if (speed < -1000) return -1000;
    return speed;
}

// 4. 看门狗
void watchdog_feed(void) {
    HAL_IWDG_Refresh(&hiwdg);
}
```

## 📚 扩展阅读

- [ARCHITECTURE.md](ARCHITECTURE.md) - 完整架构说明
- STM32 HAL库文档
- PID控制理论
- 差速运动学原理

---

**提示**: 将此文件加入书签,方便快速查阅!
