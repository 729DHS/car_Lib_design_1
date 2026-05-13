cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME Lib_design_1)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# ============================================================================
# User Application Sources - 分层架构模块
# ============================================================================

# 电机驱动层 (Motor Driver Layer)
set(USER_MOTOR_DRIVER_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/motor_pwm_driver.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/motor_stepper_driver.c  # 新增步进电机支持
)

# 通用模块 (Common Modules)
set(USER_COMMON_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/pid_controller.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/object_pool.c
)

# 传感器层 (Sensor Layer)
set(USER_SENSOR_SRCS
    # ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/imu_mpu6050.c  # 后续添加
)

# 电机控制层 (Motor Control Layer)
set(USER_MOTOR_CONTROL_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/motor_control.c
)

# 底盘控制层 (Chassis Control Layer)
set(USER_CHASSIS_CONTROL_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/chassis_control.c
)

# 合并所有用户源文件
set(USER_APPLICATION_SRCS
    ${USER_MOTOR_DRIVER_SRCS}
    ${USER_COMMON_SRCS}
    ${USER_MOTOR_CONTROL_SRCS}
    ${USER_CHASSIS_CONTROL_SRCS}
)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${USER_APPLICATION_SRCS}
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)

# Print build information
message(STATUS "User application sources:")
message(STATUS "  Motor Driver: ${USER_MOTOR_DRIVER_SRCS}")
message(STATUS "  Common Modules: ${USER_COMMON_SRCS}")
message(STATUS "  Motor Control: ${USER_MOTOR_CONTROL_SRCS}")
message(STATUS "  Chassis Control: ${USER_CHASSIS_CONTROL_SRCS}")
