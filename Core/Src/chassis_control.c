/** 
 * @name         : chassis_control.c
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : 底盘控制层实现 - 小车运动控制
 * @version      : 3.0 (使用对象池管理)
 */

#include "chassis_control.h"
#include "object_pool.h"
#include <string.h>
#include <math.h>

// 差速运动学解算(内部函数)
static void calculate_differential_drive(ChassisController_t *chassis,
                                        float linear_vel,
                                        float angular_vel,
                                        int16_t *left_speed,
                                        int16_t *right_speed);

// 静态实例数组
static ChassisController_t chassis_instances[MAX_CHASSIS_CTRL];

ChassisController_t* ChassisController_Create(MotorController_t *left_motor,
                                              MotorController_t *right_motor,
                                              const Chassis_PID_Config_t *vel_pid_config,
                                              const Chassis_PID_Config_t *angular_pid_config) {
    if (!left_motor || !right_motor) {
        return NULL;
    }
    
    // 从对象池分配槽位
    uint8_t slot = ChassisControllerPool_Allocate();
    if (slot == 0xFF) {
        return NULL;  // 池已满
    }
    
    ChassisController_t *chassis = &chassis_instances[slot];
    
    // 清零结构体
    memset(chassis, 0, sizeof(ChassisController_t));
    
    chassis->left_motor = left_motor;
    chassis->right_motor = right_motor;
    chassis->enabled = 0;
    
    // 初始化速度参数
    chassis->target_velocity.x_velocity = 0.0f;
    chassis->target_velocity.y_velocity = 0.0f;
    chassis->target_velocity.angular_velocity = 0.0f;
    
    chassis->current_velocity.x_velocity = 0.0f;
    chassis->current_velocity.y_velocity = 0.0f;
    chassis->current_velocity.angular_velocity = 0.0f;
    
    // 初始化线速度PID
    if (vel_pid_config) {
        PID_Config_t pid_cfg = {
            .kp = vel_pid_config->kp,
            .ki = vel_pid_config->ki,
            .kd = vel_pid_config->kd,
            .output_max = 1000.0f,
            .output_min = -1000.0f,
            .integral_max = vel_pid_config->integral_limit,
            .integral_min = -vel_pid_config->integral_limit
        };
        PID_Init(&chassis->velocity_pid_x, &pid_cfg);
        PID_Init(&chassis->velocity_pid_y, &pid_cfg);
    }
    
    // 初始化角速度PID
    if (angular_pid_config) {
        PID_Config_t pid_cfg = {
            .kp = angular_pid_config->kp,
            .ki = angular_pid_config->ki,
            .kd = angular_pid_config->kd,
            .output_max = 1000.0f,
            .output_min = -1000.0f,
            .integral_max = angular_pid_config->integral_limit,
            .integral_min = -angular_pid_config->integral_limit
        };
        PID_Init(&chassis->angular_pid, &pid_cfg);
    }
    
    return chassis;
}

void ChassisController_Destroy(ChassisController_t *chassis) {
    if (chassis) {
        ChassisController_Disable(chassis);
        
        // 计算槽位索引并释放
        uint8_t slot = (uint8_t)(chassis - chassis_instances);
        if (slot < MAX_CHASSIS_CTRL) {
            ChassisControllerPool_Free(slot);
        }
    }
}

static void calculate_differential_drive(ChassisController_t *chassis,
                                        float linear_vel,
                                        float angular_vel,
                                        int16_t *left_speed,
                                        int16_t *right_speed) {
    // 差速运动学:左轮 = 线速度 - 角速度, 右轮 = 线速度 + 角速度
    float left = linear_vel - angular_vel;
    float right = linear_vel + angular_vel;
    
    // 限幅处理
    float max = fmaxf(fabsf(left), fabsf(right));
    if (max > 1000.0f) {
        left = left * 1000.0f / max;
        right = right * 1000.0f / max;
    }
    
    *left_speed = (int16_t)left;
    *right_speed = (int16_t)right;
}

MotorStatus_t ChassisController_SetMotion(ChassisController_t *chassis, 
                                         ChassisMotion_t motion, 
                                         uint16_t speed) {
    if (!chassis || !chassis->enabled) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    if (speed > 1000) speed = 1000;
    
    int16_t left_speed = 0;
    int16_t right_speed = 0;
    
    switch (motion) {
        case CHASSIS_STOP:
            left_speed = 0;
            right_speed = 0;
            break;
            
        case CHASSIS_FORWARD:
            left_speed = speed;
            right_speed = speed;
            break;
            
        case CHASSIS_BACKWARD:
            left_speed = -speed;
            right_speed = -speed;
            break;
            
        case CHASSIS_TURN_LEFT:
            left_speed = 0;
            right_speed = speed;
            break;
            
        case CHASSIS_TURN_RIGHT:
            left_speed = speed;
            right_speed = 0;
            break;
            
        case CHASSIS_ROTATE_LEFT:
            left_speed = -speed;
            right_speed = speed;
            break;
            
        case CHASSIS_ROTATE_RIGHT:
            left_speed = speed;
            right_speed = -speed;
            break;
            
        default:
            return MOTOR_ERROR;
    }
    
    MotorController_SetTargetSpeed(chassis->left_motor, left_speed);
    MotorController_SetTargetSpeed(chassis->right_motor, right_speed);
    
    return MOTOR_OK;
}

MotorStatus_t ChassisController_SetVelocity(ChassisController_t *chassis,
                                           const ChassisVelocity_t *velocity) {
    if (!chassis || !velocity || !chassis->enabled) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    chassis->target_velocity = *velocity;
    
    int16_t left_speed, right_speed;
    calculate_differential_drive(chassis, 
                                velocity->x_velocity,
                                velocity->angular_velocity,
                                &left_speed,
                                &right_speed);
    
    MotorController_SetTargetSpeed(chassis->left_motor, left_speed);
    MotorController_SetTargetSpeed(chassis->right_motor, right_speed);
    
    return MOTOR_OK;
}

MotorStatus_t ChassisController_Stop(ChassisController_t *chassis) {
    if (!chassis) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    ChassisVelocity_t zero_vel = {0.0f, 0.0f, 0.0f};
    return ChassisController_SetVelocity(chassis, &zero_vel);
}

MotorStatus_t ChassisController_Enable(ChassisController_t *chassis) {
    if (!chassis) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    MotorController_Enable(chassis->left_motor);
    MotorController_Enable(chassis->right_motor);
    
    PID_Reset(&chassis->velocity_pid_x);
    PID_Reset(&chassis->velocity_pid_y);
    PID_Reset(&chassis->angular_pid);
    
    chassis->enabled = 1;
    
    return MOTOR_OK;
}

MotorStatus_t ChassisController_Disable(ChassisController_t *chassis) {
    if (!chassis) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    ChassisController_Stop(chassis);
    
    MotorController_Disable(chassis->left_motor);
    MotorController_Disable(chassis->right_motor);
    
    chassis->enabled = 0;
    
    return MOTOR_OK;
}

void ChassisController_Update(ChassisController_t *chassis,
                             int16_t left_speed_feedback,
                             int16_t right_speed_feedback) {
    if (!chassis || !chassis->enabled) {
        return;
    }
    
    // 更新左右电机控制
    MotorController_Update(chassis->left_motor, left_speed_feedback);
    MotorController_Update(chassis->right_motor, right_speed_feedback);
    
    // 计算底盘当前速度
    float current_left = (float)MotorController_GetCurrentSpeed(chassis->left_motor);
    float current_right = (float)MotorController_GetCurrentSpeed(chassis->right_motor);
    
    chassis->current_velocity.x_velocity = (current_left + current_right) / 2.0f;
    chassis->current_velocity.angular_velocity = (current_right - current_left) / 2.0f;
}

ChassisVelocity_t ChassisController_GetCurrentVelocity(ChassisController_t *chassis) {
    if (!chassis) {
        ChassisVelocity_t zero = {0.0f, 0.0f, 0.0f};
        return zero;
    }
    return chassis->current_velocity;
}
