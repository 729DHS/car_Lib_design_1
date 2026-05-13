/** 
 * @name         : pid_controller.c
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : PID控制器通用实现
 * @version      : 1.0
 */

#include "pid_controller.h"
#include <math.h>

void PID_Init(PID_Controller_t *pid, const PID_Config_t *config) {
    if (!pid || !config) {
        return;
    }
    
    pid->config = *config;
    PID_Reset(pid);
}

float PID_Compute(PID_Controller_t *pid, float setpoint, float feedback) {
    if (!pid) {
        return 0.0f;
    }
    
    // 更新设定值和反馈值
    pid->state.setpoint = setpoint;
    pid->state.feedback = feedback;
    
    // 计算误差
    pid->state.error = setpoint - feedback;
    
    // 积分项(带限幅)
    pid->state.integral += pid->state.error;
    if (pid->state.integral > pid->config.integral_max) {
        pid->state.integral = pid->config.integral_max;
    } else if (pid->state.integral < pid->config.integral_min) {
        pid->state.integral = pid->config.integral_min;
    }
    
    // 微分项
    pid->state.derivative = pid->state.error - pid->state.last_error;
    
    // PID输出计算
    float output = pid->config.kp * pid->state.error +
                   pid->config.ki * pid->state.integral +
                   pid->config.kd * pid->state.derivative;
    
    // 输出限幅
    if (output > pid->config.output_max) {
        output = pid->config.output_max;
    } else if (output < pid->config.output_min) {
        output = pid->config.output_min;
    }
    
    pid->state.output = output;
    pid->state.last_error = pid->state.error;
    
    return output;
}

void PID_Reset(PID_Controller_t *pid) {
    if (!pid) {
        return;
    }
    
    pid->state.error = 0.0f;
    pid->state.last_error = 0.0f;
    pid->state.integral = 0.0f;
    pid->state.derivative = 0.0f;
    pid->state.output = 0.0f;
}

void PID_SetLimits(PID_Controller_t *pid, float min, float max) {
    if (!pid) {
        return;
    }
    
    pid->config.output_min = min;
    pid->config.output_max = max;
}
