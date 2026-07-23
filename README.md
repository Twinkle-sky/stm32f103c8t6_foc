# blink-f103

> STM32F103C8T6 固件工程

## 目录结构

```
blink-f103/
├── firmware/          # CubeMX 生成物（HAL/CMSIS/BSP/启动文件/链接脚本）
│   ├── Core/          #   └─ main.c, gpio.c, 中断服务, 系统配置
│   ├── Drivers/       #   └─ STM32 HAL 库 + CMSIS
│   ├── cmake/         #   └─ 工具链文件 + CubeMX CMake 辅助
│   └── firmware.ioc   #   └─ CubeMX 工程文件
├── application/       # 应用层（业务逻辑，与固件层解耦）
│   ├── inc/           #   └─ 公开头文件
│   ├── src/           #   └─ 业务代码
│   └── config/        #   └─ 应用配置
├── components/        # 第三方库（shell, logging 等）
├── drivers/           # 自定义硬件驱动 + 功能模块
├── docs/              # 设计文档、接口说明
├── hardware/          # 原理图、PCB、BOM
├── scripts/           # 烧录脚本、CI 辅助
├── CMakeLists.txt     # 顶层构建脚本
└── CMakePresets.json  # CMake 预设（Debug/Release）
```

## 注意事项

1. 需要将 GCC (arm-none-eabi)、CMake、Ninja、OpenOCD 放入系统 PATH；
2. GCC 最新版本可能存在不兼容问题，建议安装 13.3 版本；
3. 建议安装 CMake Tools、Cortex-Debug、clangd 三个 VSCode 插件；
4. 移动工程后 build 目录可能有绝对路径残留，删除 `build/` 重新 `cmake --preset Debug` 即可；

## 构建

```bash
# 配置（Debug）
cmake --preset Debug

# 编译
cmake --build build/Debug

# 烧录（ST-Link）
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
  -c "program build/Debug/firmware.elf verify reset exit"

# 烧录（Dap-Link）
openocd -f interface/cmsis-dap.cfg -f target/stm32f1x.cfg  \
  -c "program build/Debug/firmware.elf verify reset exit"
```
## CubeMX 重新生成

1. 在 CubeMX 中打开 `firmware/firmware.ioc`
2. 修改配置 → 重新生成代码
3. **不要**覆盖 USER CODE 标记内的手写代码
4. 检查 `main.c` 中 `app_init()` / `app_run()` 调用是否仍然存在

## License

MIT
