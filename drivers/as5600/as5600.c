/**
 ******************************************************************************
 * @file    as5600.c
 * @brief   AS5600 12位磁角度传感器 — 纯协议驱动实现（零 HAL 依赖）
 ******************************************************************************
 * @attention
 *
 * 所有 I2C 操作通过 AS5600_Dev 结构体中的函数指针完成，不依赖任何
 * 特定 MCU 或 HAL 库。具体 I2C 实现由上层适配层（as5600_port.c）注入。
 *
 ******************************************************************************
 */

#include "as5600.h"
#include <stddef.h>

/* -------------------------------------------------------------------------- */
/*  内部辅助                                                                  */
/* -------------------------------------------------------------------------- */

#define I2C_TIMEOUT_MS  10U   /**< 默认 I2C 超时，毫秒 */

/* -------------------------------------------------------------------------- */
/*  底层寄存器读写（通过函数指针）                                            */
/* -------------------------------------------------------------------------- */

AS5600_Status AS5600_ReadByte(AS5600_Dev *dev, uint8_t reg, uint8_t *data)
{
    if (dev == NULL || dev->read == NULL || data == NULL) {
        return AS5600_ERR_PARAM;
    }
    int rc = dev->read(dev->i2c_addr, reg, data, 1);
    return (rc == 0) ? AS5600_OK : AS5600_ERR_I2C;
}

AS5600_Status AS5600_WriteByte(AS5600_Dev *dev, uint8_t reg, uint8_t data)
{
    if (dev == NULL || dev->write == NULL) {
        return AS5600_ERR_PARAM;
    }
    int rc = dev->write(dev->i2c_addr, reg, &data, 1);
    return (rc == 0) ? AS5600_OK : AS5600_ERR_I2C;
}

AS5600_Status AS5600_ReadWord(AS5600_Dev *dev, uint8_t reg, uint16_t *val)
{
    if (dev == NULL || dev->read == NULL || val == NULL) {
        return AS5600_ERR_PARAM;
    }
    uint8_t buf[2] = {0};
    int rc = dev->read(dev->i2c_addr, reg, buf, 2);
    if (rc != 0) {
        *val = 0;
        return AS5600_ERR_I2C;
    }
    /* AS5600 寄存器为大端序：高字节在前 */
    *val = ((uint16_t)buf[0] << 8) | buf[1];
    return AS5600_OK;
}

AS5600_Status AS5600_WriteWord(AS5600_Dev *dev, uint8_t reg, uint16_t val)
{
    if (dev == NULL || dev->write == NULL) {
        return AS5600_ERR_PARAM;
    }
    uint8_t buf[2];
    buf[0] = (uint8_t)(val >> 8);
    buf[1] = (uint8_t)(val & 0xFF);
    int rc = dev->write(dev->i2c_addr, reg, buf, 2);
    return (rc == 0) ? AS5600_OK : AS5600_ERR_I2C;
}

/* -------------------------------------------------------------------------- */
/*  上层 API                                                                  */
/* -------------------------------------------------------------------------- */

AS5600_Status AS5600_Init(AS5600_Dev *dev)
{
    if (dev == NULL || dev->probe == NULL) {
        return AS5600_ERR_PARAM;
    }
    int rc = dev->probe(dev->i2c_addr, 3, I2C_TIMEOUT_MS);
    return (rc == 0) ? AS5600_OK : AS5600_ERR_NOTFOUND;
}

uint16_t AS5600_ReadAngle(AS5600_Dev *dev, AS5600_Status *status)
{
    uint16_t val = 0;
    AS5600_Status s = AS5600_ReadWord(dev, AS5600_REG_ANGLE_H, &val);
    if (status != NULL) *status = s;
    if (s == AS5600_OK) val &= AS5600_ANGLE_MASK;
    return val;
}

uint16_t AS5600_ReadRawAngle(AS5600_Dev *dev, AS5600_Status *status)
{
    uint16_t val = 0;
    AS5600_Status s = AS5600_ReadWord(dev, AS5600_REG_RAW_ANGLE_H, &val);
    if (status != NULL) *status = s;
    if (s == AS5600_OK) val &= AS5600_ANGLE_MASK;
    return val;
}

uint8_t AS5600_ReadStatus(AS5600_Dev *dev, AS5600_Status *status)
{
    uint8_t val = 0;
    AS5600_Status s = AS5600_ReadByte(dev, AS5600_REG_STATUS, &val);
    if (status != NULL) *status = s;
    return val;
}

uint8_t AS5600_IsMagnetDetected(AS5600_Dev *dev, AS5600_Status *status)
{
    uint8_t s = AS5600_ReadStatus(dev, status);
    return (s & AS5600_STATUS_MD) ? 1 : 0;
}

uint8_t AS5600_ReadAGC(AS5600_Dev *dev, AS5600_Status *status)
{
    uint8_t val = 0;
    AS5600_Status s = AS5600_ReadByte(dev, AS5600_REG_AGC, &val);
    if (status != NULL) *status = s;
    return val;
}

uint16_t AS5600_ReadMagnitude(AS5600_Dev *dev, AS5600_Status *status)
{
    uint16_t val = 0;
    AS5600_Status s = AS5600_ReadWord(dev, AS5600_REG_MAGNITUDE_H, &val);
    if (status != NULL) *status = s;
    return val;
}
