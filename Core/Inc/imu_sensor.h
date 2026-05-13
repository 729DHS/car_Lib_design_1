/** 
 * @name         : imu_sensor.h
 * @author       : 729DHS   guo_114@outlook.com
 * @date         : 2026-05-14
 * @brief        : 惯性测量单元(IMU)抽象接口 - 为半闭环控制做准备
 * @version      : 1.0
 */

#ifndef IMU_SENSOR_H
#define IMU_SENSOR_H

#include <stdint.h>

typedef struct {
    float ax, ay, az;   // 加速度 (m/s^2)
    float gx, gy, gz;   // 角速度 (deg/s)
    float mx, my, mz;   // 磁场 (uT, 可选)
    float roll, pitch, yaw; // 欧拉角 (度)
} IMU_Data_t;

typedef struct IMU_Sensor IMU_Sensor_t;

struct IMU_Sensor {
    void *hardware_handle;
    
    int (*init)(IMU_Sensor_t *imu);
    int (*update)(IMU_Sensor_t *imu);          // 读取并解算数据
    IMU_Data_t (*get_data)(IMU_Sensor_t *imu); // 获取最新数据
    float (*get_yaw)(IMU_Sensor_t *imu);       // 获取航向角
};

#endif /* IMU_SENSOR_H */
