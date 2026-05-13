/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "chassis_control.h"
#include "motor_stepper_driver.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// 步进电机驱动实例 (4个轮子)
static MotorDriver_t *motor_fl = NULL; // Front Left
static MotorDriver_t *motor_fr = NULL; // Front Right
static MotorDriver_t *motor_bl = NULL; // Back Left
static MotorDriver_t *motor_br = NULL; // Back Right

// 电机控制器
static MotorController_t *ctrl_fl = NULL;
static MotorController_t *ctrl_fr = NULL;
static MotorController_t *ctrl_bl = NULL;
static MotorController_t *ctrl_br = NULL;

static ChassisController_t *chassis_ctrl = NULL;

// 定时器句柄声明(需要在stm32f1xx_hal_msp.c中定义)
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;
extern TIM_HandleTypeDef htim5;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  /* USER CODE BEGIN 2 */
  
  // ========== 初始化对象池管理器 ==========
  ObjectPool_Init();
  
  // ========== 4路步进电机初始化示例 ==========
  
  // 1. 配置步进电机参数 (假设是200步/圈, 16细分)
  // 注意: 步进电机通常不需要PID速度闭环，除非你有编码器反馈
  // 这里我们使用开环控制模式
  
  // FL: TIM2 CH1, PA0(DIR), PA1(EN/STEP depending on impl)
  motor_fl = Stepper_Motor_Create(&htim2, TIM_CHANNEL_1, GPIOA, GPIO_PIN_0, GPIOA, GPIO_PIN_1, 200, 16);
  // FR: TIM3 CH1, PA2, PA3
  motor_fr = Stepper_Motor_Create(&htim3, TIM_CHANNEL_1, GPIOA, GPIO_PIN_2, GPIOA, GPIO_PIN_3, 200, 16);
  // BL: TIM4 CH1, PB6, PB7
  motor_bl = Stepper_Motor_Create(&htim4, TIM_CHANNEL_1, GPIOB, GPIO_PIN_6, GPIOB, GPIO_PIN_7, 200, 16);
  // BR: TIM5 CH1, PB8, PB9
  motor_br = Stepper_Motor_Create(&htim5, TIM_CHANNEL_1, GPIOB, GPIO_PIN_8, GPIOB, GPIO_PIN_9, 200, 16);
  
  // 检查创建是否成功
  if (!motor_fl || !motor_fr || !motor_bl || !motor_br) {
      Error_Handler();
  }
  
  // 2. 创建控制器 (步进电机开环模式下, PID配置可以传NULL)
  ctrl_fl = MotorController_Create(motor_fl, NULL); 
  ctrl_fr = MotorController_Create(motor_fr, NULL);
  ctrl_bl = MotorController_Create(motor_bl, NULL);
  ctrl_br = MotorController_Create(motor_br, NULL);
  
  if (!ctrl_fl || !ctrl_fr || !ctrl_bl || !ctrl_br) {
      Error_Handler();
  }
  
  // 3. 使能所有电机
  MotorController_Enable(ctrl_fl);
  MotorController_Enable(ctrl_fr);
  MotorController_Enable(ctrl_bl);
  MotorController_Enable(ctrl_br);
  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    
    // ========== 主循环中的控制逻辑 ==========
    
    // 示例: 让小车前进
    // 步进电机的速度设置对应的是脉冲频率 (Steps per second or similar unit depending on driver impl)
    MotorController_SetTargetSpeed(ctrl_fl, 500);
    MotorController_SetTargetSpeed(ctrl_fr, 500);
    MotorController_SetTargetSpeed(ctrl_bl, 500);
    MotorController_SetTargetSpeed(ctrl_br, 500);
    
    HAL_Delay(10);
  }
  /* USER CODE END 3 */