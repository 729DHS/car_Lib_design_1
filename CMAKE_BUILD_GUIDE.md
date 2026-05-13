# CMake 构建指南

## 📋 项目结构

```
Lib_design_1/
├── CMakeLists.txt              # 主构建文件
├── cmake/
│   └── stm32cubemx/
│       └── CMakeLists.txt     # CubeMX生成的构建配置
├── Core/
│   ├── Inc/                    # 头文件
│   │   ├── motor_driver.h
│   │   ├── motor_pwm_driver.h
│   │   ├── pid_controller.h
│   │   ├── motor_control.h
│   │   ├── chassis_control.h
│   │   └── object_pool.h
│   └── Src/                    # 源文件
│       ├── main.c
│       ├── motor_pwm_driver.c
│       ├── pid_controller.c
│       ├── motor_control.c
│       ├── chassis_control.c
│       └── object_pool.c
├── Drivers/                    # HAL驱动库
└── Middlewares/               # 中间件(DSP库)
```

## 🔧 构建系统配置

### CMakeLists.txt 结构

主CMakeLists.txt按模块组织源文件:

```cmake
# 电机驱动层
set(USER_MOTOR_DRIVER_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/motor_pwm_driver.c
)

# 通用模块
set(USER_COMMON_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/pid_controller.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/object_pool.c
)

# 电机控制层
set(USER_MOTOR_CONTROL_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/motor_control.c
)

# 底盘控制层
set(USER_CHASSIS_CONTROL_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/chassis_control.c
)
```

**优势**:
- ✅ 模块化组织,易于维护
- ✅ 添加新模块只需在对应列表中添加文件
- ✅ 构建时显示详细的模块信息

## 🚀 构建步骤

### 1. 配置构建环境

```bash
# 使用预设配置(推荐)
cmake --preset default

# 或手动配置
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake
```

### 2. 编译项目

```bash
# 使用预设
cmake --build --preset default

# 或手动构建
cmake --build build
```

### 3. 清理构建

```bash
# 清理构建目录
cmake --build build --target clean

# 或删除整个build目录
rm -rf build
```

## 📊 构建输出

成功构建后,会在`build/`目录生成:

```
build/
├── Lib_design_1.elf          # ELF可执行文件
├── Lib_design_1.bin          # BIN固件文件
├── Lib_design_1.hex          # HEX固件文件
├── Lib_design_1.map          # 内存映射文件
└── compile_commands.json     # 编译命令(用于IDE索引)
```

## 🔍 查看构建信息

### 查看编译命令

```bash
# 查看详细编译过程
cmake --build build --verbose
```

### 查看目标大小

```bash
# 使用ARM工具查看固件大小
arm-none-eabi-size build/Lib_design_1.elf

# 示例输出:
#    text    data     bss     dec     hex filename
#   15234     128    2048   17410    4402 Lib_design_1.elf
```

### 查看内存使用

```bash
# 查看详细的段信息
arm-none-eabi-objdump -h build/Lib_design_1.elf

# 关键段说明:
# .text  - 代码段(Flash)
# .data  - 已初始化数据(RAM)
# .bss   - 未初始化数据(RAM)
```

## ⚙️ 自定义构建选项

### 修改优化级别

编辑 `cmake/gcc-arm-none-eabi.cmake`:

```cmake
# Debug模式(默认)
set(CMAKE_C_FLAGS_DEBUG "-Og -g")

# Release模式(优化)
set(CMAKE_C_FLAGS_RELEASE "-O2")

# Size优化(最小化)
set(CMAKE_C_FLAGS_MINSIZEREL "-Os")
```

### 添加自定义宏定义

在CMakeLists.txt中:

```cmake
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    ENABLE_DEBUG_LOG=1
    MAX_MOTOR_COUNT=4
)
```

### 添加额外的包含路径

```cmake
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/User/Custom_Library/Inc
)
```

## 🐛 调试技巧

### 1. 启用详细输出

```cmake
# 在CMakeLists.txt中添加
set(CMAKE_VERBOSE_MAKEFILE ON)
```

### 2. 检查编译器标志

```bash
# 查看实际使用的编译标志
cmake --build build --target help
```

### 3. 验证源文件列表

构建时会显示:

```
-- User application sources:
--   Motor Driver: /path/to/motor_pwm_driver.c
--   Common Modules: /path/to/pid_controller.c;/path/to/object_pool.c
--   Motor Control: /path/to/motor_control.c
--   Chassis Control: /path/to/chassis_control.c
```

### 4. 检查依赖关系

```bash
# 生成依赖图(需要graphviz)
cmake --graphviz=deps.dot build
dot -Tpng deps.dot -o deps.png
```

## 📦 添加新模块

### 步骤1: 创建源文件

```
Core/Src/my_new_module.c
Core/Inc/my_new_module.h
```

### 步骤2: 更新CMakeLists.txt

```cmake
# 添加新的模块变量
set(USER_MY_MODULE_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/my_new_module.c
)

# 添加到总列表
set(USER_APPLICATION_SRCS
    ${USER_MOTOR_DRIVER_SRCS}
    ${USER_COMMON_SRCS}
    ${USER_MOTOR_CONTROL_SRCS}
    ${USER_CHASSIS_CONTROL_SRCS}
    ${USER_MY_MODULE_SRCS}  # 新增
)
```

### 步骤3: 重新构建

```bash
cmake --build build
```

## 🔗 链接外部库

### 添加静态库

```cmake
# 指定库搜索路径
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries
)

# 链接库
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx
    my_custom_library  # libmy_custom_library.a
)
```

### 添加头文件路径

```cmake
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/Inc
)
```

## 🎯 构建预设

查看 `CMakePresets.json`:

```json
{
  "version": 3,
  "configurePresets": [
    {
      "name": "default",
      "toolchainFile": "cmake/gcc-arm-none-eabi.cmake",
      "binaryDir": "${sourceDir}/build",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug"
      }
    }
  ]
}
```

### 创建Release预设

编辑 `CMakePresets.json`:

```json
{
  "name": "release",
  "displayName": "Release Build",
  "toolchainFile": "cmake/gcc-arm-none-eabi.cmake",
  "binaryDir": "${sourceDir}/build-release",
  "cacheVariables": {
    "CMAKE_BUILD_TYPE": "Release"
  }
}
```

使用:

```bash
cmake --preset release
cmake --build --preset release
```

## 📝 常见问题

### Q1: 找不到源文件

**错误**:
```
Cannot find source file: Core/Src/xxx.c
```

**解决**:
- 检查文件路径是否正确
- 确认文件确实存在
- 运行 `cmake --build build --verbose` 查看详细路径

### Q2: 头文件找不到

**错误**:
```
fatal error: xxx.h: No such file or directory
```

**解决**:
```cmake
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Inc
)
```

### Q3: 链接错误

**错误**:
```
undefined reference to `xxx_function'
```

**解决**:
- 确认源文件已添加到 `target_sources`
- 检查函数是否正确声明和定义
- 查看 `.map` 文件确认符号是否存在

### Q4: 内存不足

**错误**:
```
region `RAM' overflowed by XXX bytes
```

**解决**:
- 查看 `.map` 文件分析内存使用
- 减少静态变量大小
- 优化对象池配置
- 启用编译器优化 `-Os`

### Q5: 构建速度慢

**优化**:
```bash
# 使用并行构建
cmake --build build -j$(nproc)  # Linux
cmake --build build -j%NUMBER_OF_PROCESSORS%  # Windows

# 或使用ccache加速
sudo apt install ccache
export CC="ccache gcc"
```

## 🔧 VS Code集成

### 推荐扩展

- C/C++ (Microsoft)
- CMake Tools (Microsoft)
- Cortex-Debug (Marus)
- ARM Assembly (dantup)

### 配置 `.vscode/settings.json`

```json
{
  "cmake.configureOnOpen": true,
  "cmake.buildDirectory": "${workspaceFolder}/build",
  "C_Cpp.default.configurationProvider": "ms-vscode.cmake-tools"
}
```

### 配置 `.vscode/tasks.json`

```json
{
  "version": "2.0.0",
  "tasks": [
    {
      "label": "Build Firmware",
      "type": "shell",
      "command": "cmake",
      "args": ["--build", "${workspaceFolder}/build"],
      "group": "build"
    }
  ]
}
```

## 📊 性能优化建议

### 1. 使用LTO(链接时优化)

```cmake
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
```

### 2. 减小二进制大小

```cmake
# 移除未使用的符号
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -ffunction-sections -fdata-sections")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--gc-sections")
```

### 3. 启用浮点优化

```cmake
# STM32F103没有FPU,使用软件浮点
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -mfloat-abi=soft")
```

## 🎓 最佳实践

1. **始终使用版本控制** - 不要将 `build/` 目录加入Git
2. **定期清理构建** - 避免缓存问题
3. **使用预设配置** - 保持团队一致性
4. **检查编译警告** - 启用 `-Wall -Wextra`
5. **验证固件大小** - 确保不超过Flash/RAM限制
6. **保留compile_commands.json** - 便于IDE索引

## 📚 相关文档

- [ARCHITECTURE.md](ARCHITECTURE.md) - 架构设计说明
- [MEMORY_MANAGEMENT.md](MEMORY_MANAGEMENT.md) - 内存管理最佳实践
- [QUICK_REFERENCE.md](QUICK_REFERENCE.md) - API快速参考
- [CMake官方文档](https://cmake.org/documentation/)

---

**提示**: 将此文档加入书签,方便查阅!
