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
 *   main()                   app_init()
 *     MX_USART1_UART_Init()    └─ shell_port_init()   ← UART RX IT armed here
 *     app_init()               └─ (future: FOC init)
 *   while (1)
 *     (LED blink)             app_run()
 *     app_run()                 └─ shell_port_task()  ← drains RX ring buffer
 *
 * All CubeMX-generated files (main.c, stm32f1xx_it.c, usart.c, …) remain
 * UNTOUCHED.  The shell UART adapter lives entirely in shell_port.c and
 * overrides HAL_UART_RxCpltCallback via the linker's __weak mechanism.
 *
 ******************************************************************************
 */

#include "app.h"
#include "app_config.h"
#include "shell_port.h"

/* Public Functions -----------------------------------------------------------*/

/**
 * @brief  Application initialisation.
 * @note   Called once from main() after HAL init and peripheral config.
 */
void app_init(void)
{
    shell_port_init();
}

/**
 * @brief  Application main loop iteration.
 * @note   Called repeatedly from main()'s while(1).  Must be NON-BLOCKING
 *         so the shell and other periodic tasks get CPU time.
 */
void app_run(void)
{
    shell_port_task();
}
