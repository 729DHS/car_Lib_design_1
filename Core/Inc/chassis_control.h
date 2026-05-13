/** 
 * @name         : chassis_control.h
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : 底盘控制层 - 小车运动控制(最高层业务逻辑)
 * @version      : 1.0
 */

#ifndef CHASSIS_CONTROL_H
#define CHASSIS_CONTROL_H

#include "motor_control.h"
#include "pid_controller.h"

// 底盘运动模式
typedef enum {
    CHASSIS_STOP = 0,
    CHASSIS_FORWARD,
    CHASSIS_BACKWARD,
    CHASSIS_TURN_LEFT,
    CHASSIS_TURN_RIGHT,
    CHASSIS_ROTATE_LEFT,
    CHASSIS_ROTATE_RIGHT
} ChassisMotion_t;

// 底盘速度结构体
typedef struct {
    float x_velocity;       // X轴速度 (前后)
    float y_velocity;       // Y轴速度 (左右,全向底盘使用)
    float angular_velocity; // 角速度 (旋转)
} ChassisVelocity_t;

// 底盘PID配置
typedef struct {
    float kp;
    float ki;
    float kd;
    float integral_limit;
} Chassis_PID_Config_t;

// 底盘控制器结构体
typedef struct {
    MotorController_t *left_motor;     // 左电机控制器
    MotorController_t *right_motor;    // 右电机控制器
    
    PID_Controller_t velocity_pid_x;   // X轴速度PID
    PID_Controller_t velocity_pid_y;   // Y轴速度PID
    PID_Controller_t angular_pid;      // 角速度PID
    
    ChassisVelocity_t target_velocity; // 目标速度
    ChassisVelocity_t current_velocity;// 当前速度
    
    uint8_t enabled;                   // 使能标志
} ChassisController_t;

// 创建底盘控制器
ChassisController_t* ChassisController_Create(MotorController_t *left_motor,
                                              MotorController_t *right_motor,
                                              const Chassis_PID_Config_t *vel_pid_config,
                                              const Chassis_PID_Config_t *angular_pid_config);

// 销毁底盘控制器
void ChassisController_Destroy(ChassisController_t *chassis);

// 设置运动模式
MotorStatus_t ChassisController_SetMotion(ChassisController_t *chassis, 
                                         ChassisMotion_t motion, 
                                         uint16_t speed);

// 设置速度矢量
MotorStatus_t ChassisController_SetVelocity(ChassisController_t *chassis,
                                           const ChassisVelocity_t *velocity);

// 停止底盘
MotorStatus_t ChassisController_Stop(ChassisController_t *chassis);

// 使能底盘
MotorStatus_t ChassisController_Enable(ChassisController_t *chassis);

// 禁用底盘
MotorStatus_t ChassisController_Disable(ChassisController_t *chassis);

// 更新底盘控制(需在定时中断或主循环中调用)
void ChassisController_Update(ChassisController_t *chassis,
                             int16_t left_speed_feedback,
                             int16_t right_speed_feedback);

// 获取当前速度
ChassisVelocity_t ChassisController_GetCurrentVelocity(ChassisController_t *chassis);

#endif /* CHASSIS_CONTROL_H */
