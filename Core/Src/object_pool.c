/** 
 * @name         : object_pool.c
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : 对象池管理器实现 - 嵌入式系统安全的内存管理
 * @version      : 1.0
 */

#include "object_pool.h"
#include <string.h>

// 静态存储区 - 所有对象在编译时分配
static uint8_t motor_driver_used[MAX_MOTOR_DRIVERS] = {0};
static uint8_t motor_controller_used[MAX_MOTOR_CONTROLLERS] = {0};
static uint8_t chassis_controller_used[MAX_CHASSIS_CTRL] = {0};

// 对象池统计
static MotorDriverPool_t motor_driver_pool = {0};
static MotorControllerPool_t motor_controller_pool = {0};
static ChassisControllerPool_t chassis_controller_pool = {0};

void ObjectPool_Init(void) {
    // 清零所有池
    memset(motor_driver_used, 0, sizeof(motor_driver_used));
    memset(motor_controller_used, 0, sizeof(motor_controller_used));
    memset(chassis_controller_used, 0, sizeof(chassis_controller_used));
    
    motor_driver_pool.used_count = 0;
    motor_controller_pool.used_count = 0;
    chassis_controller_pool.used_count = 0;
}

// ========== 电机驱动池管理 ==========

uint8_t MotorDriverPool_Allocate(void) {
    for (uint8_t i = 0; i < MAX_MOTOR_DRIVERS; i++) {
        if (!motor_driver_used[i]) {
            motor_driver_used[i] = 1;
            motor_driver_pool.used_count++;
            return i;  // 返回槽位索引
        }
    }
    return 0xFF;  // 池已满
}

void MotorDriverPool_Free(uint8_t index) {
    if (index < MAX_MOTOR_DRIVERS && motor_driver_used[index]) {
        motor_driver_used[index] = 0;
        if (motor_driver_pool.used_count > 0) {
            motor_driver_pool.used_count--;
        }
    }
}

uint8_t MotorDriverPool_GetUsedCount(void) {
    return motor_driver_pool.used_count;
}

// ========== 电机控制器池管理 ==========

uint8_t MotorControllerPool_Allocate(void) {
    for (uint8_t i = 0; i < MAX_MOTOR_CONTROLLERS; i++) {
        if (!motor_controller_used[i]) {
            motor_controller_used[i] = 1;
            motor_controller_pool.used_count++;
            return i;
        }
    }
    return 0xFF;
}

void MotorControllerPool_Free(uint8_t index) {
    if (index < MAX_MOTOR_CONTROLLERS && motor_controller_used[index]) {
        motor_controller_used[index] = 0;
        if (motor_controller_pool.used_count > 0) {
            motor_controller_pool.used_count--;
        }
    }
}

uint8_t MotorControllerPool_GetUsedCount(void) {
    return motor_controller_pool.used_count;
}

// ========== 底盘控制器池管理 ==========

uint8_t ChassisControllerPool_Allocate(void) {
    for (uint8_t i = 0; i < MAX_CHASSIS_CTRL; i++) {
        if (!chassis_controller_used[i]) {
            chassis_controller_used[i] = 1;
            chassis_controller_pool.used_count++;
            return i;
        }
    }
    return 0xFF;
}

void ChassisControllerPool_Free(uint8_t index) {
    if (index < MAX_CHASSIS_CTRL && chassis_controller_used[index]) {
        chassis_controller_used[index] = 0;
        if (chassis_controller_pool.used_count > 0) {
            chassis_controller_pool.used_count--;
        }
    }
}

uint8_t ChassisControllerPool_GetUsedCount(void) {
    return chassis_controller_pool.used_count;
}
