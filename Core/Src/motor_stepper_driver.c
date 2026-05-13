/** 
 * @name         : motor_stepper_driver.c
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-14
 * @brief        : 步进电机驱动实现 - 脉冲+方向控制
 * @version      : 1.0
 */

#include "motor_stepper_driver.h"
#include "object_pool.h"
#include <string.h>
#include <math.h>

// 静态实例数组 (支持4个步进电机)
#define MAX_STEPPER_MOTORS 4
static Stepper_Motor_Driver_t stepper_instances[MAX_STEPPER_MOTORS];
static uint8_t stepper_usage[MAX_STEPPER_MOTORS] = {0};

// 静态函数声明
static MotorStatus_t stepper_init(MotorDriver_t *driver);
static MotorStatus_t stepper_set_speed(MotorDriver_t *driver, int16_t speed);
static MotorStatus_t stepper_set_direction(MotorDriver_t *driver, uint8_t forward);
static MotorStatus_t stepper_enable(MotorDriver_t *driver, uint8_t enable);
static MotorStatus_t stepper_disable(MotorDriver_t *driver);
static MotorState_t stepper_get_state(MotorDriver_t *driver);
static void stepper_deinit(MotorDriver_t *driver);

// 内部辅助函数: 根据速度计算脉冲频率
static uint32_t calculate_pulse_freq(int16_t speed_percent, uint32_t max_freq) {
    if (speed_percent == 0) return 0;
    // 速度百分比 (-1000 ~ 1000) 映射到频率
    return (uint32_t)((abs(speed_percent) * max_freq) / 1000);
}

static MotorStatus_t stepper_init(MotorDriver_t *driver) {
    Stepper_Motor_Driver_t *stepper = (Stepper_Motor_Driver_t *)driver;
    if (!stepper || !stepper->config.htim_pulse) return MOTOR_NOT_INITIALIZED;
    
    // 启动定时器PWM模式产生脉冲
    HAL_TIM_PWM_Start(stepper->config.htim_pulse, stepper->config.pulse_channel);
    
    stepper->state.is_running = 0;
    stepper->current_steps = 0;
    stepper->current_freq = 0;
    
    return MOTOR_OK;
}

static MotorStatus_t stepper_set_speed(MotorDriver_t *driver, int16_t speed) {
    Stepper_Motor_Driver_t *stepper = (Stepper_Motor_Driver_t *)driver;
    if (!stepper) return MOTOR_NOT_INITIALIZED;
    
    // 限制范围
    if (speed > 1000) speed = 1000;
    if (speed < -1000) speed = -1000;
    
    // 设置方向
    uint8_t forward = (speed >= 0) ? 1 : 0;
    HAL_GPIO_WritePin(stepper->config.dir_port, stepper->config.dir_pin, 
                     forward ? GPIO_PIN_SET : GPIO_PIN_RESET);
    
    // 计算并设置频率 (假设最大频率为10kHz, 可根据电机调整)
    uint32_t freq = calculate_pulse_freq(speed, 10000); 
    Stepper_Motor_SetFrequency(stepper, freq);
    
    stepper->state.current_speed = speed;
    stepper->state.is_running = (speed != 0) ? 1 : 0;
    
    return MOTOR_OK;
}

static MotorStatus_t stepper_set_direction(MotorDriver_t *driver, uint8_t forward) {
    Stepper_Motor_Driver_t *stepper = (Stepper_Motor_Driver_t *)driver;
    if (!stepper) return MOTOR_NOT_INITIALIZED;
    
    HAL_GPIO_WritePin(stepper->config.dir_port, stepper->config.dir_pin, 
                     forward ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return MOTOR_OK;
}

static MotorStatus_t stepper_enable(MotorDriver_t *driver, uint8_t enable) {
    Stepper_Motor_Driver_t *stepper = (Stepper_Motor_Driver_t *)driver;
    if (!stepper) return MOTOR_NOT_INITIALIZED;
    
    // 如果使能引脚存在
    if (stepper->config.en_port) {
        // 注意: 很多步进驱动器是低电平使能
        HAL_GPIO_WritePin(stepper->config.en_port, stepper->config.en_pin,
                         enable ? GPIO_PIN_RESET : GPIO_PIN_SET);
    }
    
    stepper->state.is_running = enable;
    return MOTOR_OK;
}

static MotorStatus_t stepper_disable(MotorDriver_t *driver) {
    return stepper_enable(driver, 0);
}

static MotorState_t stepper_get_state(MotorDriver_t *driver) {
    Stepper_Motor_Driver_t *stepper = (Stepper_Motor_Driver_t *)driver;
    return stepper ? stepper->state : (MotorState_t){0};
}

static void stepper_deinit(MotorDriver_t *driver) {
    Stepper_Motor_Driver_t *stepper = (Stepper_Motor_Driver_t *)driver;
    if (stepper && stepper->config.htim_pulse) {
        HAL_TIM_PWM_Stop(stepper->config.htim_pulse, stepper->config.pulse_channel);
    }
}

void Stepper_Motor_SetFrequency(Stepper_Motor_Driver_t *driver, uint32_t freq_hz) {
    if (!driver || !driver->config.htim_pulse || freq_hz == 0) return;
    
    // 通过改变定时器的ARR(自动重装载值)来改变频率
    // Freq = Timer_Clock / ((ARR+1) * (PSC+1))
    // 这里简化处理，实际需要根据你的TIM时钟频率计算
    uint32_t timer_clock = HAL_RCC_GetPCLK1Freq(); // 假设使用APB1定时器
    uint32_t arr = (timer_clock / freq_hz) - 1;
    
    __HAL_TIM_SET_AUTORELOAD(driver->config.htim_pulse, arr);
    driver->current_freq = freq_hz;
}

MotorDriver_t* Stepper_Motor_Create(TIM_HandleTypeDef *htim, uint32_t channel,
                                    GPIO_TypeDef *dir_port, uint16_t dir_pin,
                                    GPIO_TypeDef *en_port, uint16_t en_pin,
                                    uint32_t steps_per_rev, uint8_t micro_step) {
    // 寻找空闲槽位
    uint8_t slot = 0xFF;
    for (uint8_t i = 0; i < MAX_STEPPER_MOTORS; i++) {
        if (!stepper_usage[i]) {
            slot = i;
            stepper_usage[i] = 1;
            break;
        }
    }
    if (slot == 0xFF) return NULL;
    
    Stepper_Motor_Driver_t *driver = &stepper_instances[slot];
    memset(driver, 0, sizeof(Stepper_Motor_Driver_t));
    
    driver->config.htim_pulse = htim;
    driver->config.pulse_channel = channel;
    driver->config.dir_port = dir_port;
    driver->config.dir_pin = dir_pin;
    driver->config.en_port = en_port;
    driver->config.en_pin = en_pin;
    driver->config.steps_per_rev = steps_per_rev;
    driver->config.micro_step = micro_step;
    
    driver->base.hardware_handle = driver;
    driver->base.init = stepper_init;
    driver->base.set_speed = stepper_set_speed;
    driver->base.set_direction = stepper_set_direction;
    driver->base.enable = stepper_enable;
    driver->base.disable = stepper_disable;
    driver->base.get_state = stepper_get_state;
    driver->base.deinit = stepper_deinit;
    
    return &driver->base;
}

void Stepper_Motor_Destroy(MotorDriver_t *driver) {
    if (driver) {
        driver->deinit(driver);
        // 释放槽位
        uint8_t slot = (uint8_t)(driver - (MotorDriver_t*)stepper_instances);
        if (slot < MAX_STEPPER_MOTORS) stepper_usage[slot] = 0;
    }
}
