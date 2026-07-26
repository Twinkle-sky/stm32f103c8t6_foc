/**
 ******************************************************************************
 * @file    as5600_port.c
 * @brief   AS5600 HAL 适配层 — 将 HAL I2C 注入到纯协议驱动
 ******************************************************************************
 * @attention
 *
 * 本文件是 AS5600 驱动和 STM32 HAL 之间的胶水层。
 * 它把 HAL_I2C_Mem_Read / _Write / IsDeviceReady 包装成驱动期望的
 * 函数指针签名，注入到 AS5600_Dev 结构体中。
 *
 * 驱动层 (drivers/as5600/) 不包含任何 HAL 头文件，可以跨平台复用。
 *
 ******************************************************************************
 */

#include "as5600_port.h"
#include "as5600.h"
#include "shell_port.h"

/* AS5600 磁角度传感器 */
// static AS5600_Dev as5600;

/* ---- CubeMX 生成的 I2C1 句柄（在 firmware/Core/Src/i2c.c 中定义） ---- */
extern I2C_HandleTypeDef hi2c1;

/* -------------------------------------------------------------------------- */
/*  HAL → 驱动适配函数                                                         */
/* -------------------------------------------------------------------------- */
#if 0
/** I2C 超时，毫秒 */
#define PORT_I2C_TIMEOUT  10U

static int _hal_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t len)
{
    HAL_StatusTypeDef rc = HAL_I2C_Mem_Read(&hi2c1, addr, reg,
                                            I2C_MEMADD_SIZE_8BIT,
                                            buf, len, PORT_I2C_TIMEOUT);
    return (rc == HAL_OK) ? 0 : -1;
}

static int _hal_i2c_write(uint8_t addr, uint8_t reg,
                          const uint8_t *buf, uint8_t len)
{
    /* HAL 的 pData 参数未声明 const（接口设计缺陷），实际不会修改缓冲区 */
    HAL_StatusTypeDef rc = HAL_I2C_Mem_Write(&hi2c1, addr, reg,
                                             I2C_MEMADD_SIZE_8BIT,
                                             (uint8_t *)buf, len,
                                             PORT_I2C_TIMEOUT);
    return (rc == HAL_OK) ? 0 : -1;
}

static int _hal_i2c_probe(uint8_t addr, uint8_t trials, uint16_t timeout)
{
    HAL_StatusTypeDef rc = HAL_I2C_IsDeviceReady(&hi2c1, addr, trials,
                                                  timeout);
    return (rc == HAL_OK) ? 0 : -1;
}

/* -------------------------------------------------------------------------- */
/*  公共接口                                                                  */
/* -------------------------------------------------------------------------- */

void as5600_port_init(AS5600_Dev *dev, I2C_HandleTypeDef *hi2c)
{
    if (dev == NULL || hi2c == NULL) return;

    dev->i2c_addr = (uint8_t)(AS5600_I2C_ADDR_7BIT << 1);
    dev->read     = _hal_i2c_read;
    dev->write    = _hal_i2c_write;
    dev->probe    = _hal_i2c_probe;
}

#endif

uint8_t as5600_rx_data[2];
volatile uint16_t as5600_angle = 0;

/* -------------------------------------------------------------------------- */
/*  AS5600_Read_Angle，启动位置读取                                            */
/* -------------------------------------------------------------------------- */
void AS5600_Read_Angle(void)
{
    HAL_I2C_Mem_Read_DMA(&hi2c1,
                        ((0x36 << 1)|1),      // AS5600地址
                        0x0C,             // 角度寄存器
                        I2C_MEMADD_SIZE_8BIT,
                        as5600_rx_data,
                        2);
}

/* -------------------------------------------------------------------------- */
/*  HAL_I2C_MemRxCpltCallback                                                 */
/* -------------------------------------------------------------------------- */
void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if(hi2c->Instance == I2C1) {
        
        // 组合角度数据（高字节在前）
        as5600_angle = (as5600_rx_data[0] << 8) | as5600_rx_data[1];

        // 可以立即启动下一次读取（连续采样）
        AS5600_Read_Angle();
    }
}

/* -------------------------------------------------------------------------- */
/*  HAL_I2C_ErrorCallback                                                     */
/* -------------------------------------------------------------------------- */
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
    if(hi2c->Instance == I2C1) {
        // 发生错误时，延迟一段时间后重试
        HAL_Delay(1000);
        AS5600_Read_Angle();
    }
}

/* -------------------------------------------------------------------------- */
/*  as5600_test commands                                                      */
/* -------------------------------------------------------------------------- */
static int as5600_test(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    shellPrint(&shell, "angle: %u \r\n", as5600_angle);
    return 0;
}
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN),
    as5600_test,
    as5600_test,
    "as5600_test\r\n"
);