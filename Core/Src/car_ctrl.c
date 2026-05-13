/** 
 * @name         : car_ctrl.c
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13 15:07:26
 * @brief        : 小车控制模块 - 已迁移到新的分层架构
 * @version      : 2.0
 * @note         : 此文件保留作为兼容性参考,建议使用chassis_control.h/c
 */

// 注意:此文件中的功能已迁移到以下新文件:
// - chassis_control.h/c: 完整的底盘控制器实现
// - 支持差速运动学、多种运动模式、PID闭环控制

// 如需使用新功能,请参考以下示例:
/*
#include "chassis_control.h"

// 先创建左右电机控制器(见motor.c示例)
MotorController_t *left_motor = ...;
MotorController_t *right_motor = ...;

// 配置底盘PID参数
Chassis_PID_Config_t vel_pid = {
    .kp = 2.0f,
    .ki = 0.5f,
    .kd = 0.2f,
    .integral_limit = 800.0f
};

Chassis_PID_Config_t ang_pid = {
    .kp = 3.0f,
    .ki = 0.8f,
    .kd = 0.3f,
    .integral_limit = 600.0f
};

// 创建底盘控制器
ChassisController_t *chassis = ChassisController_Create(left_motor, right_motor,
                                                        &vel_pid, &ang_pid);

// 使能底盘
ChassisController_Enable(chassis);

// 方式1: 使用预定义运动模式
ChassisController_SetMotion(chassis, CHASSIS_FORWARD, 500);

// 方式2: 使用速度矢量控制(更灵活)
ChassisVelocity_t vel = {
    .x_velocity = 500.0f,
    .y_velocity = 0.0f,
    .angular_velocity = 100.0f
};
ChassisController_SetVelocity(chassis, &vel);

// 在主循环或中断中更新(需要编码器反馈)
ChassisController_Update(chassis, left_encoder_speed, right_encoder_speed);

// 获取当前速度
ChassisVelocity_t current_vel = ChassisController_GetCurrentVelocity(chassis);
*/
