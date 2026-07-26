/**
 ******************************************************************************
 * @file    as5600_port.h
 * @brief   AS5600 HAL 适配层 — 将 HAL I2C 注入到纯协议驱动
 ******************************************************************************
 * @attention
 *
 * 本文件是 AS5600 驱动和 STM32 HAL 之间的胶水层。它把 HAL 的
 * I2C 函数包装成驱动期望的函数指针，注入到 AS5600_Dev 结构体中。
 *
 * ## 用法
 *
 *   AS5600_Dev as5600;
 *   as5600_port_init(&as5600, &hi2c1);
 *   AS5600_Init(&as5600);
 *
 ******************************************************************************
 */

#ifndef __APP_AS5600_PORT_H__
#define __APP_AS5600_PORT_H__

#include "as5600.h"
#include "stm32f1xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  用 HAL I2C 句柄初始化 AS5600 设备实例。
 * @param  dev   未初始化的 AS5600_Dev 指针
 * @param  hi2c  已配置的 HAL I2C 句柄（如 &hi2c1）
 */
void as5600_port_init(AS5600_Dev *dev, I2C_HandleTypeDef *hi2c);
void AS5600_Read_Angle(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_AS5600_PORT_H__ */
