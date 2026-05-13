/** 
 * @name         : motor_stepper_driver.h
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-14
 * @brief        : 步进电机驱动实现 - 脉冲+方向控制
 * @version      : 1.0
 */

#ifndef MOTOR_STEPPER_DRIVER_H
#define MOTOR_STEPPER_DRIVER_H

#include "motor_driver.h"
#include "stm32f1xx_hal.h"

// 步进电机配置结构体
typedef struct {
    TIM_HandleTypeDef *htim_pulse;   // 脉冲定时器 (产生STEP脉冲)
    uint32_t pulse_channel;          // 脉冲通道
    
    GPIO_TypeDef *dir_port;          // 方向控制端口
    uint16_t dir_pin;                // 方向控制引脚
    
    GPIO_TypeDef *en_port;           // 使能控制端口 (可选)
    uint16_t en_pin;                 // 使能控制引脚
    
    uint32_t steps_per_rev;          // 每转步数 (如200步/圈)
    uint8_t micro_step;              // 细分倍数 (如1, 2, 4, 8, 16)
} Stepper_Motor_Config_t;

// 步进电机驱动结构体
typedef struct {
    MotorDriver_t base;              // 继承基类
    Stepper_Motor_Config_t config;   // 硬件配置
    MotorState_t state;              // 状态
    
    uint32_t current_freq;           // 当前脉冲频率
    int32_t target_steps;            // 目标步数 (用于开环位置控制)
    int32_t current_steps;           // 当前累计步数
} Stepper_Motor_Driver_t;

// 创建步进电机驱动实例
MotorDriver_t* Stepper_Motor_Create(TIM_HandleTypeDef *htim, uint32_t channel,
                                    GPIO_TypeDef *dir_port, uint16_t dir_pin,
                                    GPIO_TypeDef *en_port, uint16_t en_pin,
                                    uint32_t steps_per_rev, uint8_t micro_step);

void Stepper_Motor_Destroy(MotorDriver_t *driver);

// 步进电机特有功能: 设置脉冲频率 (决定速度)
void Stepper_Motor_SetFrequency(Stepper_Motor_Driver_t *driver, uint32_t freq_hz);

#endif /* MOTOR_STEPPER_DRIVER_H */
