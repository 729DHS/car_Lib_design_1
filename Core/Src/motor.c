/** 
 * @name         : motor.c
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13 15:06:32
 * @brief        : 电机控制模块 - 已迁移到新的分层架构
 * @version      : 2.0
 * @note         : 此文件保留作为兼容性参考,建议使用motor_control.h/c
 */

// 注意:此文件中的功能已迁移到以下新文件:
// - motor_driver.h: 电机驱动抽象接口
// - motor_pwm_driver.h/c: PWM电机驱动实现
// - motor_control.h/c: 带PID的电机控制器
// - pid_controller.h/c: 通用PID控制器

// 如需使用新功能,请参考以下示例:
/*
#include "motor_pwm_driver.h"
#include "motor_control.h"

// 创建PWM电机驱动
MotorDriver_t *driver = PWM_Motor_Create(&htim2, TIM_CHANNEL_1,
                                         GPIOA, GPIO_PIN_0,
                                         GPIOA, GPIO_PIN_1,
                                         1000);

// 配置PID参数
Motor_PID_Config_t pid_cfg = {
    .kp = 1.5f,
    .ki = 0.3f,
    .kd = 0.1f,
    .integral_limit = 500.0f
};

// 创建电机控制器(带PID闭环)
MotorController_t *controller = MotorController_Create(driver, &pid_cfg);

// 使能并设置速度
MotorController_Enable(controller);
MotorController_SetTargetSpeed(controller, 500);

// 在主循环或中断中更新
MotorController_Update(controller, measured_speed);
*/
