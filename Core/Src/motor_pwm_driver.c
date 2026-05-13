/** 
 * @name         : motor_pwm_driver.c
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : PWM电机驱动实现 - STM32 HAL库具体实现
 * @version      : 3.0 (使用对象池管理)
 */

#include "motor_pwm_driver.h"
#include "object_pool.h"
#include <string.h>

// 静态函数声明
static MotorStatus_t pwm_motor_init(MotorDriver_t *driver);
static MotorStatus_t pwm_motor_set_speed(MotorDriver_t *driver, int16_t speed);
static MotorStatus_t pwm_motor_set_direction(MotorDriver_t *driver, uint8_t forward);
static MotorStatus_t pwm_motor_enable(MotorDriver_t *driver, uint8_t enable);
static MotorStatus_t pwm_motor_disable(MotorDriver_t *driver);
static MotorState_t pwm_motor_get_state(MotorDriver_t *driver);
static void pwm_motor_deinit(MotorDriver_t *driver);

static MotorStatus_t pwm_motor_init(MotorDriver_t *driver) {
    PWM_Motor_Driver_t *pwm_driver = (PWM_Motor_Driver_t *)driver;
    
    if (!pwm_driver || !pwm_driver->config.htim) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    // 启动PWM输出
    HAL_TIM_PWM_Start(pwm_driver->config.htim, pwm_driver->config.channel);
    
    // 初始化状态
    pwm_driver->state.current_speed = 0;
    pwm_driver->state.is_running = 0;
    pwm_driver->state.fault_flag = 0;
    
    return MOTOR_OK;
}

static MotorStatus_t pwm_motor_set_speed(MotorDriver_t *driver, int16_t speed) {
    PWM_Motor_Driver_t *pwm_driver = (PWM_Motor_Driver_t *)driver;
    
    if (!pwm_driver) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    // 限制速度范围
    if (speed > 1000) speed = 1000;
    if (speed < -1000) speed = -1000;
    
    // 计算PWM占空比
    uint16_t pwm_value = (uint16_t)((abs(speed) * pwm_driver->config.max_pwm) / 1000);
    
    // 设置方向
    if (speed >= 0) {
        HAL_GPIO_WritePin(pwm_driver->config.dir_port, pwm_driver->config.dir_pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(pwm_driver->config.dir_port, pwm_driver->config.dir_pin, GPIO_PIN_RESET);
    }
    
    // 设置PWM输出
    __HAL_TIM_SET_COMPARE(pwm_driver->config.htim, pwm_driver->config.channel, pwm_value);
    
    // 更新状态
    pwm_driver->state.current_speed = speed;
    pwm_driver->state.is_running = (speed != 0) ? 1 : 0;
    
    return MOTOR_OK;
}

static MotorStatus_t pwm_motor_set_direction(MotorDriver_t *driver, uint8_t forward) {
    PWM_Motor_Driver_t *pwm_driver = (PWM_Motor_Driver_t *)driver;
    
    if (!pwm_driver) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    HAL_GPIO_WritePin(pwm_driver->config.dir_port, pwm_driver->config.dir_pin, 
                     forward ? GPIO_PIN_SET : GPIO_PIN_RESET);
    
    return MOTOR_OK;
}

static MotorStatus_t pwm_motor_enable(MotorDriver_t *driver, uint8_t enable) {
    PWM_Motor_Driver_t *pwm_driver = (PWM_Motor_Driver_t *)driver;
    
    if (!pwm_driver) {
        return MOTOR_NOT_INITIALIZED;
    }
    
    // 设置使能引脚
    HAL_GPIO_WritePin(pwm_driver->config.en_port, pwm_driver->config.en_pin,
                     enable ? GPIO_PIN_SET : GPIO_PIN_RESET);
    
    pwm_driver->state.is_running = enable;
    
    return MOTOR_OK;
}

static MotorStatus_t pwm_motor_disable(MotorDriver_t *driver) {
    return pwm_motor_enable(driver, 0);
}

static MotorState_t pwm_motor_get_state(MotorDriver_t *driver) {
    PWM_Motor_Driver_t *pwm_driver = (PWM_Motor_Driver_t *)driver;
    
    if (!pwm_driver) {
        MotorState_t error_state = {0};
        return error_state;
    }
    
    return pwm_driver->state;
}

static void pwm_motor_deinit(MotorDriver_t *driver) {
    PWM_Motor_Driver_t *pwm_driver = (PWM_Motor_Driver_t *)driver;
    
    if (pwm_driver && pwm_driver->config.htim) {
        HAL_TIM_PWM_Stop(pwm_driver->config.htim, pwm_driver->config.channel);
    }
}

// 静态实例数组
static PWM_Motor_Driver_t driver_instances[MAX_MOTOR_DRIVERS];

MotorDriver_t* PWM_Motor_Create(TIM_HandleTypeDef *htim, uint32_t channel,
                                 GPIO_TypeDef *dir_port, uint16_t dir_pin,
                                 GPIO_TypeDef *en_port, uint16_t en_pin,
                                 uint16_t max_pwm) {
    // 从对象池分配槽位
    uint8_t slot = MotorDriverPool_Allocate();
    if (slot == 0xFF) {
        return NULL;  // 池已满
    }
    
    PWM_Motor_Driver_t *driver = &driver_instances[slot];
    
    // 清零结构体
    memset(driver, 0, sizeof(PWM_Motor_Driver_t));
    
    // 配置参数
    driver->config.htim = htim;
    driver->config.channel = channel;
    driver->config.dir_port = dir_port;
    driver->config.dir_pin = dir_pin;
    driver->config.en_port = en_port;
    driver->config.en_pin = en_pin;
    driver->config.max_pwm = max_pwm;
    
    // 初始化基类函数指针
    driver->base.hardware_handle = driver;
    driver->base.init = pwm_motor_init;
    driver->base.set_speed = pwm_motor_set_speed;
    driver->base.set_direction = pwm_motor_set_direction;
    driver->base.enable = pwm_motor_enable;
    driver->base.disable = pwm_motor_disable;
    driver->base.get_state = pwm_motor_get_state;
    driver->base.deinit = pwm_motor_deinit;
    
    return &driver->base;
}

void PWM_Motor_Destroy(MotorDriver_t *driver) {
    if (driver) {
        driver->deinit(driver);
        
        // 计算槽位索引并释放
        uint8_t slot = (uint8_t)(driver - (MotorDriver_t*)driver_instances);
        if (slot < MAX_MOTOR_DRIVERS) {
            MotorDriverPool_Free(slot);
        }
    }
}
