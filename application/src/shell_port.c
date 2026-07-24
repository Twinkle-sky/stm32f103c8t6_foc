/**
 ******************************************************************************
 * @file    shell_port.c
 * @brief   Letter_Shell bare-metal UART adapter for STM32F103 + HAL
 ******************************************************************************
 * @attention
 *
 * ## Architecture
 *
 *   UART1 RX ISR (HAL)            Main loop (app_run)
 *   ─────────────────             ──────────────────
 *   USART1_IRQHandler             shell_port_task()
 *     └─ HAL_UART_IRQHandler        └─ shellTask(&shell)
 *          └─ HAL_UART_RxCpltCallback    ├─ shell->read()  → ring buffer
 *               ├─ ring_buf_push()       └─ shell->write() → HAL_UART_Transmit
 *               └─ HAL_UART_Receive_IT  (re-arm)
 *
 * ## Design decisions
 *
 * - Ring buffer decouples ISR latency from shell processing.
 * - HAL_UART_RxCpltCallback is overridden here via __weak — no need to touch
 *   stm32f1xx_it.c (CubeMX auto-generated).
 * - Write path uses blocking HAL_UART_Transmit with a finite timeout so the
 *   shell never stalls the main loop indefinitely.
 * - SHELL_USING_CMD_EXPORT=1 — commands are registered via SHELL_EXPORT_CMD()
 *   and auto-collected by the linker (shell_sections.ld fragment).
 *
 ******************************************************************************
 */

#include "shell_port.h"
#include "stm32f1xx_hal.h"
#include "usart.h"          /* huart1 */

/* -------------------------------------------------------------------------- */
/*  Ring buffer (ISR ⇄ main-loop)                                            */
/* -------------------------------------------------------------------------- */

#define RX_RING_SIZE  64U            /* must be power of 2 for fast modulo */

static volatile char  rx_ring[RX_RING_SIZE];
static volatile uint8_t rx_head = 0; /* ISR writes here */
static volatile uint8_t rx_tail = 0; /* main loop reads here */

#define RING_MASK  (RX_RING_SIZE - 1U)

static inline void ring_push(char c)
{
    uint8_t next = (rx_head + 1) & RING_MASK;
    if (next != rx_tail) {
        rx_ring[rx_head] = c;
        rx_head = next;
    }
}

static inline int ring_pop(void)
{
    if (rx_head == rx_tail) return -1;
    char c = rx_ring[rx_tail];
    rx_tail = (rx_tail + 1) & RING_MASK;
    return (int)(unsigned char)c;
}

/* -------------------------------------------------------------------------- */
/*  Letter_Shell I/O adapters                                                 */
/* -------------------------------------------------------------------------- */

static signed short shell_write(char *data, unsigned short len)
{
    if (HAL_UART_Transmit(&huart1, (uint8_t *)data, len, 100) != HAL_OK) {
        return 0;
    }
    return (signed short)len;
}

static signed short shell_read(char *data, unsigned short len)
{
    (void)len;
    int c = ring_pop();
    if (c < 0) return -1;
    *data = (char)c;
    return 1;
}

/* -------------------------------------------------------------------------- */
/*  Shell instance                                                            */
/* -------------------------------------------------------------------------- */

#define SHELL_CMD_BUFFER_SIZE  128U

static char shell_buffer[SHELL_CMD_BUFFER_SIZE];
static uint8_t rx_byte;

Shell shell;

/* -------------------------------------------------------------------------- */
/*  User shell commands                                                        */
/* -------------------------------------------------------------------------- */
/*
 * Register commands with SHELL_EXPORT_CMD().  They are automatically
 * collected into the "shellCommand" linker section and discovered by
 * lettershell at init — no manual table merging needed.
 *
 * Signature:  int func(int argc, char *argv[])
 */

static int shell_cmd_test(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    shellPrint(&shell, "hello from FOC application!\r\n");
    return 0;
}
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN),
    test,
    shell_cmd_test,
    "print hello string\r\n"
);

/* -------------------------------------------------------------------------- */
/*  Public API                                                                */
/* -------------------------------------------------------------------------- */

void shell_port_init(void)
{
    /* Wire up I/O BEFORE shellInit — it outputs banner + prompt on init. */
    shell.read  = shell_read;
    shell.write = shell_write;

    shellInit(&shell, shell_buffer, sizeof(shell_buffer));

    /* Kick off UART RX interrupt (1 byte at a time). */
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

void shell_port_task(void)
{
    shellTask(&shell);
}

/* -------------------------------------------------------------------------- */
/*  HAL weak override — UART RX complete callback                             */
/* -------------------------------------------------------------------------- */

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        ring_push((char)rx_byte);
        HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
    }
}
