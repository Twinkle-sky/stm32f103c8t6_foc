/**
 ******************************************************************************
 * @file    foc_openloop.h
 * @brief   FOC 开环速度控制 — 公共接口
 ******************************************************************************
 * @attention
 *
 * 仅暴露两个接口给 app.c 调用：
 *
 *   app_init()               app_run()
 *   ─────────                ────────
 *   foc_openloop_init()      foc_openloop_run(speed)
 *     ├─ PWM 启动              ├─ 位置生成器
 *     ├─ 驱动芯片使能          ├─ Park / Clarke 逆变换
 *     └─ 时间戳初始化          └─ PWM 输出
 *
 ******************************************************************************
 */

#ifndef __FOC_OPENLOOP_H__
#define __FOC_OPENLOOP_H__

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  开环控制初始化。
 * @note   启动 TIM2 PWM 输出并使能电机驱动芯片，准备好时间戳。
 */
void foc_openloop_init(void);

/**
 * @brief  开环控制迭代 — 位置生成器 + SVPWM。
 * @note   应在主循环或定时中断中以固定频率调用。
 *         转速通过 shell 命令 `foc_speed <rad/s>` 设定，0 表示停转。
 */
void foc_openloop_run(void);

#ifdef __cplusplus
}
#endif

#endif /* __FOC_OPENLOOP_H__ */
