/** 
 * @name         : pid_controller.h
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : PID控制器通用实现 - 可复用模块
 * @version      : 1.0
 */

#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

#include <stdint.h>

// PID配置结构体
typedef struct {
    float kp;                      // 比例系数
    float ki;                      // 积分系数
    float kd;                      // 微分系数
    float output_max;              // 输出最大值
    float output_min;              // 输出最小值
    float integral_max;            // 积分限幅最大值
    float integral_min;            // 积分限幅最小值
} PID_Config_t;

// PID状态结构体
typedef struct {
    float setpoint;                // 设定值
    float feedback;                // 反馈值
    float error;                   // 当前误差
    float last_error;              // 上次误差
    float integral;                // 积分累积
    float derivative;              // 微分值
    float output;                  // 输出值
} PID_State_t;

// PID控制器结构体
typedef struct {
    PID_Config_t config;           // PID配置
    PID_State_t state;             // PID状态
} PID_Controller_t;

// PID初始化
void PID_Init(PID_Controller_t *pid, const PID_Config_t *config);

// PID计算
float PID_Compute(PID_Controller_t *pid, float setpoint, float feedback);

// PID复位
void PID_Reset(PID_Controller_t *pid);

// 设置输出限幅
void PID_SetLimits(PID_Controller_t *pid, float min, float max);

#endif /* PID_CONTROLLER_H */
