/** 
 * @name         : motor_control.h
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : 电机控制层 - 带PID闭环控制的电机管理
 * @version      : 1.0
 */

#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include "motor_driver.h"
#include "pid_controller.h"

// 电机控制模式
typedef enum {
    MOTOR_CTRL_MODE_OPEN_LOOP = 0,     // 开环控制
    MOTOR_CTRL_MODE_CLOSED_LOOP = 1    // 闭环控制
} MotorControlMode_t;

// 电机PID配置
typedef struct {
    float kp;
    float ki;
    float kd;
    float integral_limit;
} Motor_PID_Config_t;

// 电机控制器结构体
typedef struct {
    MotorDriver_t *driver;             // 底层驱动指针
    PID_Controller_t speed_pid;        // 速度PID控制器
    MotorControlMode_t mode;           // 控制模式
    int16_t target_speed;              // 目标速度
    int16_t current_speed;             // 当前速度
    uint8_t enabled;                   // 使能标志
} MotorController_t;

// 创建电机控制器
MotorController_t* MotorController_Create(MotorDriver_t *driver, 
                                          const Motor_PID_Config_t *pid_config);

// 销毁电机控制器
void MotorController_Destroy(MotorController_t *controller);

// 设置目标速度
MotorStatus_t MotorController_SetTargetSpeed(MotorController_t *controller, int16_t speed);

// 使能电机
MotorStatus_t MotorController_Enable(MotorController_t *controller);

// 禁用电机
MotorStatus_t MotorController_Disable(MotorController_t *controller);

// 获取当前速度
int16_t MotorController_GetCurrentSpeed(MotorController_t *controller);

// 获取电机状态
MotorState_t MotorController_GetState(MotorController_t *controller);

// 更新电机控制(需在定时中断或主循环中调用)
void MotorController_Update(MotorController_t *controller, int16_t measured_speed);

#endif /* MOTOR_CONTROL_H */
