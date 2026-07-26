/**
 ******************************************************************************
 * @file    as5600.h
 * @brief   AS5600 12位磁角度传感器 — 纯协议驱动（零 HAL 依赖）
 ******************************************************************************
 * @attention
 *
 * 本驱动不依赖任何特定 MCU 或 HAL 库。所有 I2C 通信通过函数指针完成，
 * 由上层适配层（如 application 中的 as5600_port.c）注入具体实现。
 *
 * ## 架构
 *
 *   application/as5600_port.c     →  本驱动
 *   ─────────────────────────         ──────
 *   HAL_I2C_Mem_Read    ──→  i2c_read_fn   ← AS5600_Dev 中的函数指针
 *   HAL_I2C_Mem_Write   ──→  i2c_write_fn
 *   HAL_I2C_IsDeviceReady ──→ i2c_probe_fn
 *
 * ## 快速上手
 *
 *   AS5600_Dev dev;
 *   as5600_port_init(&dev, &hi2c1);              // 适配层初始化
 *   AS5600_Status s = AS5600_Init(&dev);          // 探测设备
 *   uint16_t angle = AS5600_ReadAngle(&dev, &s);  // 读角度
 *
 * ## 引脚连接
 *
 *   PB6  →  SCL
 *   PB7  →  SDA
 *   VDD  →  3.3V / 5V
 *   GND  →  GND
 *
 ******************************************************************************
 */

#ifndef __AS5600_H__
#define __AS5600_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* -------------------------------------------------------------------------- */
/*  常量                                                                      */
/* -------------------------------------------------------------------------- */

/** AS5600 7位 I2C 地址 */
#define AS5600_I2C_ADDR_7BIT   0x36U

/** 角度分辨率：12位 → 每圈 4096 步 */
#define AS5600_ANGLE_MAX       4096U
#define AS5600_ANGLE_MASK      0x0FFFU

/* -------------------------------------------------------------------------- */
/*  寄存器映射                                                                */
/* -------------------------------------------------------------------------- */

#define AS5600_REG_ZMCO          0x00U   /**< 烧录次数（0~3）                */
#define AS5600_REG_ZPOS_H        0x01U   /**< 起始位置  [15:8]               */
#define AS5600_REG_ZPOS_L        0x02U   /**< 起始位置  [7:0]                */
#define AS5600_REG_MPOS_H        0x03U   /**< 停止位置  [15:8]               */
#define AS5600_REG_MPOS_L        0x04U   /**< 停止位置  [7:0]                */
#define AS5600_REG_MANG_H        0x05U   /**< 最大角度  [15:8]               */
#define AS5600_REG_MANG_L        0x06U   /**< 最大角度  [7:0]                */
#define AS5600_REG_CONF_H        0x07U   /**< 配置寄存器  [15:8]             */
#define AS5600_REG_CONF_L        0x08U   /**< 配置寄存器  [7:0]              */
#define AS5600_REG_RAW_ANGLE_H   0x0CU   /**< 原始角度  [15:8]               */
#define AS5600_REG_RAW_ANGLE_L   0x0DU   /**< 原始角度  [7:0]                */
#define AS5600_REG_ANGLE_H       0x0EU   /**< 缩放角度  [15:8]               */
#define AS5600_REG_ANGLE_L       0x0FU   /**< 缩放角度  [7:0]                */
#define AS5600_REG_STATUS        0x0BU   /**< 状态寄存器（磁铁检测等）       */
#define AS5600_REG_AGC           0x1AU   /**< 自动增益控制                   */
#define AS5600_REG_MAGNITUDE_H   0x1BU   /**< CORDIC 幅值  [15:8]            */
#define AS5600_REG_MAGNITUDE_L   0x1CU   /**< CORDIC 幅值  [7:0]             */
#define AS5600_REG_BURN          0xFFU   /**< 烧录指令（永久编程）           */

/* ---- 状态寄存器位 ---- */
#define AS5600_STATUS_MH         0x08U   /**< 磁铁过强  （AGC 已最小）       */
#define AS5600_STATUS_ML         0x10U   /**< 磁铁过弱  （AGC 已最大）       */
#define AS5600_STATUS_MD         0x20U   /**< 检测到磁铁                     */

/* ---- 配置寄存器位 ---- */
#define AS5600_CONF_PM_MASK      0x03U   /**< 功耗模式掩码 [1:0]            */
#define AS5600_CONF_PM_NOM       0x00U   /**< NOM  — 正常模式               */
#define AS5600_CONF_PM_LPM1      0x01U   /**< LPM1 — 低功耗模式 1            */
#define AS5600_CONF_PM_LPM2      0x02U   /**< LPM2 — 低功耗模式 2            */
#define AS5600_CONF_PM_LPM3      0x03U   /**< LPM3 — 低功耗模式 3            */
#define AS5600_CONF_HYST_MASK    0x0CU   /**< 迟滞掩码 [3:2]                */
#define AS5600_CONF_HYST_OFF     0x00U   /**< 无迟滞                         */
#define AS5600_CONF_HYST_1LSB    0x04U   /**< ±1 LSB                         */
#define AS5600_CONF_HYST_2LSB    0x08U   /**< ±2 LSB                         */
#define AS5600_CONF_HYST_3LSB    0x0CU   /**< ±3 LSB                         */
#define AS5600_CONF_OUTS_MASK    0x30U   /**< 输出模式掩码 [5:4]            */
#define AS5600_CONF_OUTS_ANALOG  0x00U   /**< 模拟输出 (0–VDD)               */
#define AS5600_CONF_OUTS_PWM     0x10U   /**< PWM 输出 (0–100%)              */
#define AS5600_CONF_PWM_MASK     0xC0U   /**< PWM 频率掩码 [7:6]            */
#define AS5600_CONF_PWM_115HZ    0x00U   /**< PWM 115 Hz                     */
#define AS5600_CONF_PWM_230HZ    0x40U   /**< PWM 230 Hz                     */
#define AS5600_CONF_PWM_460HZ    0x80U   /**< PWM 460 Hz                     */
#define AS5600_CONF_PWM_920HZ    0xC0U   /**< PWM 920 Hz                     */
#define AS5600_CONF_SF_MASK      0x0300U /**< 慢速滤波掩码 [9:8]            */
#define AS5600_CONF_SF_16X       0x0000U /**< 16× 慢速滤波                   */
#define AS5600_CONF_SF_8X        0x0100U /**< 8× 慢速滤波                    */
#define AS5600_CONF_SF_4X        0x0200U /**< 4× 慢速滤波                    */
#define AS5600_CONF_SF_2X        0x0300U /**< 2× 慢速滤波                    */
#define AS5600_CONF_FTH_MASK     0x1C00U /**< 快速滤波阈值掩码 [12:10]      */
#define AS5600_CONF_WD           0x2000U /**< 看门狗使能                     */

/* ---- 烧录指令 ---- */
#define AS5600_BURN_CMD          0x40U   /**< 烧录命令值                     */
#define AS5600_BURN_ANGLE        0x80U   /**< 烧录角度设置                   */
#define AS5600_MAX_BURN_COUNT    3U      /**< OTP 最大可编程次数             */

/* -------------------------------------------------------------------------- */
/*  类型定义                                                                  */
/* -------------------------------------------------------------------------- */

/** 驱动操作结果 */
typedef enum {
    AS5600_OK           = 0,  /**< 操作成功                               */
    AS5600_ERR_I2C      = 1,  /**< I2C 通信错误（NACK / 总线 / 超时等）   */
    AS5600_ERR_NOTFOUND = 2,  /**< 设备无应答                              */
    AS5600_ERR_PARAM    = 3,  /**< 无效参数                                */
    AS5600_ERR_BURNED   = 4,  /**< OTP 烧录次数已达上限 (ZMCO>=3)         */
} AS5600_Status;

/* -------------------------------------------------------------------------- */
/*  I2C 抽象接口（由适配层实现）                                              */
/* -------------------------------------------------------------------------- */

/**
 * @brief  I2C 读操作函数 — 从器件寄存器读取 len 字节到 buf。
 * @param  addr  器件 8位地址 (7位 << 1)
 * @param  reg   寄存器地址
 * @param  buf   输出缓冲区
 * @param  len   读取字节数
 * @return 0=成功，非0=失败
 */
typedef int (*as5600_i2c_read_fn)(uint8_t addr, uint8_t reg,
                                  uint8_t *buf, uint8_t len);

/**
 * @brief  I2C 写操作函数 — 向器件寄存器写入 len 字节。
 * @param  addr  器件 8位地址 (7位 << 1)
 * @param  reg   寄存器地址
 * @param  buf   数据缓冲区
 * @param  len   写入字节数
 * @return 0=成功，非0=失败
 */
typedef int (*as5600_i2c_write_fn)(uint8_t addr, uint8_t reg,
                                   const uint8_t *buf, uint8_t len);

/**
 * @brief  I2C 探测函数 — 检查器件是否在总线上应答。
 * @param  addr      器件 8位地址
 * @param  trials    重试次数
 * @param  timeout   超时时间（毫秒）
 * @return 0=设备在线，非0=无应答
 */
typedef int (*as5600_i2c_probe_fn)(uint8_t addr, uint8_t trials,
                                   uint16_t timeout);

/* -------------------------------------------------------------------------- */
/*  设备句柄                                                                  */
/* -------------------------------------------------------------------------- */

/** AS5600 设备实例 — 由适配层填充，传给所有驱动函数 */
typedef struct {
    uint8_t             i2c_addr;   /**< 8位 I2C 地址 (7位 << 1)          */
    as5600_i2c_read_fn  read;       /**< I2C 读函数指针                   */
    as5600_i2c_write_fn write;      /**< I2C 写函数指针                   */
    as5600_i2c_probe_fn probe;      /**< I2C 探测函数指针                 */
} AS5600_Dev;

/* -------------------------------------------------------------------------- */
/*  公共接口                                                                  */
/* -------------------------------------------------------------------------- */

/** @brief 探测设备，验证通信是否正常。 */
AS5600_Status AS5600_Init(AS5600_Dev *dev);

/** @brief 读取缩放后的角度（0~4095）。 */
uint16_t AS5600_ReadAngle(AS5600_Dev *dev, AS5600_Status *status);

/** @brief 读取原始角度（0~4095，未经缩放）。 */
uint16_t AS5600_ReadRawAngle(AS5600_Dev *dev, AS5600_Status *status);

/** @brief 读取状态寄存器。 */
uint8_t AS5600_ReadStatus(AS5600_Dev *dev, AS5600_Status *status);

/** @brief 检测磁铁是否存在。返回 1=检测到，0=未检测到。 */
uint8_t AS5600_IsMagnetDetected(AS5600_Dev *dev, AS5600_Status *status);

/** @brief 读取 AGC 值（0~255）。 */
uint8_t AS5600_ReadAGC(AS5600_Dev *dev, AS5600_Status *status);

/** @brief 读取 CORDIC 幅值（诊断用）。 */
uint16_t AS5600_ReadMagnitude(AS5600_Dev *dev, AS5600_Status *status);

/** @brief 读单个寄存器。 */
AS5600_Status AS5600_ReadByte(AS5600_Dev *dev, uint8_t reg, uint8_t *data);

/** @brief 写单个寄存器。 */
AS5600_Status AS5600_WriteByte(AS5600_Dev *dev, uint8_t reg, uint8_t data);

/** @brief 读 16 位大端寄存器对。 */
AS5600_Status AS5600_ReadWord(AS5600_Dev *dev, uint8_t reg, uint16_t *val);

/** @brief 写 16 位大端寄存器对。 */
AS5600_Status AS5600_WriteWord(AS5600_Dev *dev, uint8_t reg, uint16_t val);

#ifdef __cplusplus
}
#endif

#endif /* __AS5600_H__ */
