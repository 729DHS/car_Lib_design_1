/** 
 * @name         : motor_driver.h
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : 电机驱动抽象层接口定义 - 硬件无关的通用接口
 * @version      : 1.0
 */

#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H

#include <stdint.h>

// 电机状态枚举
typedef enum {
    MOTOR_OK = 0,
    MOTOR_ERROR = -1,
    MOTOR_NOT_INITIALIZED = -2
} MotorStatus_t;

// 电机命令结构体
typedef struct {
    int16_t speed;      // 速度 (-1000 ~ 1000, 负数表示反转)
    uint8_t enable;     // 使能标志
} MotorCommand_t;

// 电机状态结构体
typedef struct {
    int16_t current_speed;
    uint8_t is_running;
    uint8_t fault_flag;
} MotorState_t;

// 前向声明
typedef struct MotorDriver MotorDriver_t;

// 电机驱动接口结构体(抽象基类)
struct MotorDriver {
    void *hardware_handle;  // 硬件相关句柄
    
    // 函数指针:底层硬件操作接口
    MotorStatus_t (*init)(MotorDriver_t *driver);
    MotorStatus_t (*set_speed)(MotorDriver_t *driver, int16_t speed);
    MotorStatus_t (*set_direction)(MotorDriver_t *driver, uint8_t forward);
    MotorStatus_t (*enable)(MotorDriver_t *driver, uint8_t enable);
    MotorStatus_t (*disable)(MotorDriver_t *driver);
    MotorState_t (*get_state)(MotorDriver_t *driver);
    void (*deinit)(MotorDriver_t *driver);
};

#endif /* MOTOR_DRIVER_H */
