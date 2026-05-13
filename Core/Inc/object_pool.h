/** 
 * @name         : object_pool.h
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-13
 * @brief        : 对象池管理器 - 嵌入式系统安全的内存管理
 * @version      : 1.0
 */

#ifndef OBJECT_POOL_H
#define OBJECT_POOL_H

#include <stdint.h>
#include <stddef.h>

// 对象池配置
#define MAX_MOTOR_DRIVERS     4    // 最大电机驱动实例数
#define MAX_MOTOR_CONTROLLERS 4    // 最大电机控制器实例数
#define MAX_CHASSIS_CTRL      2    // 最大底盘控制器实例数

// 对象池状态
typedef enum {
    POOL_OK = 0,
    POOL_FULL = -1,
    POOL_EMPTY = -2,
    POOL_INVALID = -3
} PoolStatus_t;

// 通用对象池结构
typedef struct {
    void *pool_memory;           // 池内存指针
    size_t object_size;          // 单个对象大小
    uint8_t max_objects;         // 最大对象数
    uint8_t used_count;          // 已使用数量
    uint8_t *usage_bitmap;       // 使用位图(可选,用于复杂管理)
} ObjectPool_t;

// 电机驱动对象池
typedef struct {
    uint8_t pool[MAX_MOTOR_DRIVERS];  // 简化的位图管理
    uint8_t used_count;
} MotorDriverPool_t;

// 电机控制器对象池
typedef struct {
    uint8_t pool[MAX_MOTOR_CONTROLLERS];
    uint8_t used_count;
} MotorControllerPool_t;

// 底盘控制器对象池
typedef struct {
    uint8_t pool[MAX_CHASSIS_CTRL];
    uint8_t used_count;
} ChassisControllerPool_t;

// 初始化对象池
void ObjectPool_Init(void);

// 分配/释放对象槽位
uint8_t MotorDriverPool_Allocate(void);
void MotorDriverPool_Free(uint8_t index);

uint8_t MotorControllerPool_Allocate(void);
void MotorControllerPool_Free(uint8_t index);

uint8_t ChassisControllerPool_Allocate(void);
void ChassisControllerPool_Free(uint8_t index);

// 获取使用统计
uint8_t MotorDriverPool_GetUsedCount(void);
uint8_t MotorControllerPool_GetUsedCount(void);
uint8_t ChassisControllerPool_GetUsedCount(void);

#endif /* OBJECT_POOL_H */
