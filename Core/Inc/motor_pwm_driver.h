/** 
 * @name         : motor_pwm_driver.h
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : PWM电机驱动实现 - STM32 HAL库具体实现
 * @version      : 1.0
 */

#ifndef MOTOR_PWM_DRIVER_H
#define MOTOR_PWM_DRIVER_H

#include "motor_driver.h"
#include "stm32f1xx_hal.h"

// PWM电机配置结构体
typedef struct {
    TIM_HandleTypeDef *htim;      // 定时器句柄
    uint32_t channel;              // PWM通道
    GPIO_TypeDef *dir_port;        // 方向控制端口
    uint16_t dir_pin;              // 方向控制引脚
    GPIO_TypeDef *en_port;         // 使能控制端口
    uint16_t en_pin;               // 使能控制引脚
    uint16_t max_pwm;              // 最大PWM值
} PWM_Motor_Config_t;

// PWM电机驱动结构体(继承自MotorDriver_t)
typedef struct {
    MotorDriver_t base;            // 基类
    PWM_Motor_Config_t config;     // 硬件配置
    MotorState_t state;            // 电机状态
} PWM_Motor_Driver_t;

// 创建PWM电机驱动实例
MotorDriver_t* PWM_Motor_Create(TIM_HandleTypeDef *htim, uint32_t channel,
                                 GPIO_TypeDef *dir_port, uint16_t dir_pin,
                                 GPIO_TypeDef *en_port, uint16_t en_pin,
                                 uint16_t max_pwm);

// 销毁电机驱动实例
void PWM_Motor_Destroy(MotorDriver_t *driver);

#endif /* MOTOR_PWM_DRIVER_H */
