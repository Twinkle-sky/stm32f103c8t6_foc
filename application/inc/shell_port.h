/**
 ******************************************************************************
 * @file    shell_port.h
 * @brief   Letter_Shell bare-metal UART adapter — public API
 ******************************************************************************
 * @attention
 *
 * This header exposes the shell instance and init/task functions so the
 * application layer can drive the serial console from app_init() / app_run().
 *
 * The implementation (shell_port.c) contains the low-level UART read/write
 * adapters and overrides HAL_UART_RxCpltCallback via the __weak mechanism —
 * no changes to firmware/ are required.
 *
 ******************************************************************************
 */

#ifndef __APP_SHELL_PORT_H__
#define __APP_SHELL_PORT_H__

#include "shell.h"   /* Shell typedef, shellInit/shellTask/shellPrint */

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Public shell instance ------------------------------------------------ */

/** Global shell instance — defined in shell_port.c */
extern Shell shell;

/* ---- Public API ----------------------------------------------------------- */

/**
 * @brief  Initialise the shell with UART1 as the transport.
 * @note   Must be called once after MX_USART1_UART_Init().
 *         Enables UART RX interrupt (1-byte reception).
 */
void shell_port_init(void);

/**
 * @brief  Feed the shell one iteration from the main loop.
 * @note   Call this repeatedly in the main while(1) loop.
 *         Each call pulls at most one character from the RX ring buffer
 *         and feeds it to the shell parser.
 */
void shell_port_task(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_SHELL_PORT_H__ */
