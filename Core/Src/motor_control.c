/** 
 * @name         : motor_control.c
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : 电机控制层实现 - 带PID闭环控制
 * @version      : 3.0 (使用对象池管理)
 */

#include "motor_control.h"
#include "object_pool.h"
#include <string.h>

// 静态实例数组
static MotorController_t controller_instances[MAX_MOTOR_CONTROLLERS];

MotorController_t* MotorController_Create(MotorDriver_t *driver, 
                                          const Motor_PID_Config_t *pid_config) {
    if (!driver) {
        return NULL;
    }
    
    // 从对象池分配槽位
    uint8_t slot = MotorControllerPool_Allocate();
    if (slot == 0xFF) {
        return NULL;  // 池已满
    }
    
    MotorController_t *controller = &controller_instances[slot];
    
    // 清零结构体
    memset(controller, 0, sizeof(MotorController_t));
    
    controller->driver = driver;
    controller->mode = MOTOR_CTRL_MODE_OPEN_LOOP;
    controller->target_speed = 0;
    controller->current_speed = 0;
    controller->enabled = 0;
    
    // 如果提供了PID配置,则启用闭环控制
    if (pid_config) {
        PID_Config_t pid_cfg = {
            .kp = pid_config->kp,
            .ki = pid_config->ki,
            .kd = pid_config->kd,
            .output_max = 1000.0f,
            .output_min = -1000.0f,
            .integral_max = pid_config->integral_limit,
            .integral_min = -pid_config->integral_limit
        };
        PID_Init(&controller->speed_pid, &pid_cfg);
        controller->mode = MOTOR_CTRL_MODE_CLOSED_LOOP;
    }
    
    return controller;
}

void MotorController_Destroy(MotorController_t *controller) {
    if (controller) {
        MotorController_Disable(controller);
        
        // 计算槽位索引并释放
        uint8_t slot = (uint8_t)(controller - controller_instances);
        if (slot < MAX_MOTOR_CONTROLLERS) {
            MotorControllerPool_Free(slot);
        }
    }
}

MotorStatus_t MotorController_SetTargetSpeed(MotorController_t *controller, int16_t speed) {
    if (!controller || !controller->driver) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    controller->target_speed = speed;
    
    // 开环模式直接设置速度
    if (controller->mode == MOTOR_CTRL_MODE_OPEN_LOOP) {
        return controller->driver->set_speed(controller->driver, speed);
    }
    
    // 闭环模式下,PID会在Update中计算输出
    return MOTOR_OK;
}

MotorStatus_t MotorController_Enable(MotorController_t *controller) {
    if (!controller || !controller->driver) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    MotorStatus_t status = controller->driver->enable(controller->driver, 1);
    if (status == MOTOR_OK) {
        controller->enabled = 1;
        PID_Reset(&controller->speed_pid);
    }
    
    return status;
}

MotorStatus_t MotorController_Disable(MotorController_t *controller) {
    if (!controller || !controller->driver) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    MotorStatus_t status = controller->driver->disable(controller->driver);
    if (status == MOTOR_OK) {
        controller->enabled = 0;
        controller->target_speed = 0;
    }
    
    return status;
}

int16_t MotorController_GetCurrentSpeed(MotorController_t *controller) {
    if (!controller) {
        return 0;
    }
    return controller->current_speed;
}

MotorState_t MotorController_GetState(MotorController_t *controller) {
    MotorState_t state = {0};
    if (controller && controller->driver) {
        state = controller->driver->get_state(controller->driver);
    }
    return state;
}

void MotorController_Update(MotorController_t *controller, int16_t measured_speed) {
    if (!controller || !controller->driver || !controller->enabled) {
        return;
    }
    
    controller->current_speed = measured_speed;
    
    // 闭环模式下使用PID控制
    if (controller->mode == MOTOR_CTRL_MODE_CLOSED_LOOP) {
        float pid_output = PID_Compute(&controller->speed_pid, 
                                      (float)controller->target_speed,
                                      (float)measured_speed);
        
        controller->driver->set_speed(controller->driver, (int16_t)pid_output);
    }
}
