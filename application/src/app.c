/**
 ******************************************************************************
 * @file    app.c
 * @brief   Application layer — FOC motor control + serial console
 ******************************************************************************
 */

#include "app.h"
#include "app_config.h"
#include "shell_port.h"
#include "as5600_port.h"
#include "foc_openloop.h"

/* -------------------------------------------------------------------------- */
/*  公共接口                                                                  */
/* -------------------------------------------------------------------------- */

void app_init(void)
{
    /* ---- 串口 Shell ---- */
    shell_port_init();

    /* ---- AS5600 角度传感器（DMA 连续采样）---- */
    AS5600_Read_Angle();
    HAL_Delay(100);

    /* ---- FOC 开环控制（PWM + 驱动使能，默认停转）---- */
    foc_openloop_init();
}

void app_run(void)
{
    /* ---- Shell 处理 ---- */
    shell_port_task();

    /* ---- FOC 开环迭代（转速由 shell 命令 foc_speed 设定）---- */
    foc_openloop_run();
}
