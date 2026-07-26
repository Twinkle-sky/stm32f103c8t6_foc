/**
 ******************************************************************************
 * @file    foc_openloop.c
 * @brief   FOC 开环速度控制 — 位置生成器 + SVPWM
 ******************************************************************************
 * @attention
 *
 * ## 开环控制原理
 *
 *   target_speed (rad/s) × Ts (秒) → 机械角度增量
 *   → 电角度 = 机械角度 × 极对数
 *   → Park 逆变换 (Uq → Uα, Uβ)
 *   → Clarke 逆变换 (Uα, Uβ → Ua, Ub, Uc)
 *   → PWM 输出
 *
 * V/f 控制：Uq 幅值 = (speed / rated) × Vcc/2 + boost，低速小电压防过流。
 *
 ******************************************************************************
 */

#include "foc_openloop.h"
#include "tim.h"
#include "shell_port.h"
#include <stdlib.h>     /* atof */
#include <math.h>       /* sin, cos, fmod (newlib-nano 不带 float 版本) */

/* -------------------------------------------------------------------------- */
/*  常量                                                                      */
/* -------------------------------------------------------------------------- */

#ifndef PI
#define PI  3.14159265359f
#endif

#define SQRT3              1.7320508f   /**< √3                            */

#define POLE_PAIRS         7            /**< 电机极对数                     */
#define RATED_SPEED_RAD    100.0f       /**< 电机额定机械转速 (rad/s)       */
#define VOLTAGE_SUPPLY     12.0f        /**< 母线电压 (V)                  */
#define VOLTAGE_BOOST      0.5f         /**< 低速补偿电压 (V)              */
#define UQ_MAX             6.0f         /**< Uq 上限 = Vcc/2               */
#define PWM_PERIOD         3600         /**< PWM 周期 (TIM2 ARR = 3600-1)  */

/* 约束宏 */
#define _constrain(amt, low, high) \
    ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))

/* -------------------------------------------------------------------------- */
/*  全局状态                                                                  */
/* -------------------------------------------------------------------------- */

static float    g_target_speed;        /**< 当前目标转速 (rad/s)，0=停转    */
static float    shaft_angle;           /**< 当前机械角度 (rad)              */
static float    zero_electric_angle;   /**< 电角度零位偏移 (rad)            */
static uint32_t open_loop_timestamp;   /**< 上次迭代时间戳 (ms)             */

/* 电压中间变量 */
static float Ualpha, Ubeta, Ua, Ub, Uc;

/* -------------------------------------------------------------------------- */
/*  SVPWM                                                                     */
/* -------------------------------------------------------------------------- */

/**
 * @brief  归一化角度到 [0, 2π)
 */
static float _normalizeAngle(float angle)
{
    float a = (float)fmod((double)angle, 2.0 * PI);
    return (a >= 0.0f) ? a : (a + 2.0f * PI);
}

/**
 * @brief  输出 PWM 占空比到三相桥
 * @note   使用 TIM2 CH1/CH3/CH4 驱动三相上管，CH2 预留
 */
static void setPwm(float Ua, float Ub, float Uc)
{
    float dc_a = _constrain(Ua / VOLTAGE_SUPPLY, 0.0f, 1.0f);
    float dc_b = _constrain(Ub / VOLTAGE_SUPPLY, 0.0f, 1.0f);
    float dc_c = _constrain(Uc / VOLTAGE_SUPPLY, 0.0f, 1.0f);

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, (uint32_t)(dc_a * PWM_PERIOD));
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, (uint32_t)(dc_b * PWM_PERIOD));
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, (uint32_t)(dc_c * PWM_PERIOD));
}

/**
 * @brief  Park 逆变换 + Clarke 逆变换 → 三相 PWM
 */
static void setPhaseVoltage(float Uq, float Ud, float angle_el)
{
    angle_el = _normalizeAngle(angle_el + zero_electric_angle);

    /* Park 逆变换: dq → αβ */
    Ualpha = -Uq * (float)sin((double)angle_el);
    Ubeta  =  Uq * (float)cos((double)angle_el);
    (void)Ud;   /* 开环控制 Ud = 0 */

    /* Clarke 逆变换: αβ → abc，中点偏移 = Vcc/2 */
    Ua = Ualpha + VOLTAGE_SUPPLY * 0.5f;
    Ub = (SQRT3 * Ubeta - Ualpha) * 0.5f + VOLTAGE_SUPPLY * 0.5f;
    Uc = (-Ualpha - SQRT3 * Ubeta) * 0.5f + VOLTAGE_SUPPLY * 0.5f;

    setPwm(Ua, Ub, Uc);
}

/* -------------------------------------------------------------------------- */
/*  公共接口                                                                  */
/* -------------------------------------------------------------------------- */

void foc_openloop_init(void)
{
    /* ---- PWM 输出（TIM2 三相 + 一路预留）---- */
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);

    /* ---- 使能电机驱动芯片 ---- */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);
}

void foc_openloop_run(void)
{
    uint32_t now_ms = HAL_GetTick();

    /* ---- 首次调用：记录时间戳，跳过本次迭代 ---- */
    if (open_loop_timestamp == 0) {
        open_loop_timestamp = now_ms;
        return;
    }

    /* ---- 停转：输出零矢量（三相各 50% 占空比）---- */
    if (g_target_speed == 0.0f) {
        float half = VOLTAGE_SUPPLY * 0.5f;
        setPwm(half, half, half);
        open_loop_timestamp = now_ms;
        return;
    }

    /* ---- 限速：两次调用间隔至少 1ms ---- */
    if (now_ms - open_loop_timestamp < 1)
        return;

    /* ---- 计算时间间隔 (s) ---- */
    float Ts = (float)(now_ms - open_loop_timestamp) * 1e-3f;

    /* 异常保护：HAL_GetTick 约 70 分钟溢出 */
    if (Ts <= 0.0f || Ts > 0.5f) {
        Ts = 1e-3f;
    }

    /* ---- 位置生成 ---- */
    shaft_angle = _normalizeAngle(shaft_angle + g_target_speed * Ts);

    /* ---- V/f 控制 ---- */
    float speed_abs = (g_target_speed > 0.0f) ? g_target_speed : -g_target_speed;
    float Uq = speed_abs / RATED_SPEED_RAD * VOLTAGE_SUPPLY * 0.5f + VOLTAGE_BOOST;
    if (Uq > UQ_MAX) Uq = UQ_MAX;

    /* ---- SVPWM 输出 ---- */
    float angle_el = shaft_angle * (float)POLE_PAIRS;
    setPhaseVoltage(Uq, 0.0f, angle_el);

    /* ---- 保存时间戳 ---- */
    open_loop_timestamp = now_ms;
}

/* -------------------------------------------------------------------------- */
/*  Shell 命令                                                                */
/* -------------------------------------------------------------------------- */

/**
 * @brief  Shell 命令: foc_speed <rad/s>
 * @note   例: foc_speed 6.28  →  60 rpm
 *          foc_speed -3.14  →  30 rpm 反向
 *          foc_speed 0      →  停转
 */
static int foc_speed_cmd(int argc, char *argv[])
{
    if (argc < 2) {
        shellPrint(&shell, "usage: foc_speed <rad/s>\r\n");
        shellPrint(&shell, "  current: %.2f rad/s\r\n", (double)g_target_speed);
        return 0;
    }

    g_target_speed = (float)atof(argv[1]);

    /* 重置时间戳，避免停转后重启时角度跳变 */
    open_loop_timestamp = 0;

    shellPrint(&shell, "target speed: %.2f rad/s (%.0f rpm)\r\n",
               (double)g_target_speed,
               (double)(g_target_speed * 60.0f / (2.0f * PI)));

    return 0;
}
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN),
    foc_speed,
    foc_speed_cmd,
    "set open-loop speed (rad/s), 0=stop\r\n"
);
