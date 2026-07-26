/**
 ******************************************************************************
 * @file    app.c
 * @brief   Application layer — FOC motor control with serial console
 ******************************************************************************
 * @attention
 *
 * ## Architecture
 *
 *   main.c (CubeMX)          app.c (business logic)
 *   ──────────────           ─────────────────────
 *   main()
 *     MX_USART1_UART_Init()
 *     MX_I2C1_Init()
 *     app_init()
 *       ├─ shell_port_init()     ← UART shell
 *       └─ as5600_port_init()    ← angle sensor
 *     while (1)
 *       app_run()
 *         ├─ shell_port_task()   ← drain RX ring buffer
 *         └─ (future) FOC loop
 *
 ******************************************************************************
 */

#include "app.h"
#include "app_config.h"
#include "i2c.h"            /* hi2c1 */
#include "shell_port.h"
#include "as5600_port.h"

/* -------------------------------------------------------------------------- */
/*  设备实例                                                                  */
/* -------------------------------------------------------------------------- */

/* -------------------------------------------------------------------------- */
/*  公共接口                                                                  */
/* -------------------------------------------------------------------------- */

void app_init(void)
{
    /* ---- 串口 Shell ---- */
    shell_port_init();

    /* ---- AS5600 角度传感器 ---- */
    AS5600_Read_Angle();
}

void app_run(void)
{
    /* ---- Shell 处理 ---- */
    shell_port_task();
}


