#ifndef BASE_H
#define BASE_H



#define SQRT2   1.4142135623730951f
#define SQRT3   1.7320508075688773f
#define PI      3.1415926535897932f

/* Per-unit bases: phase voltage 32 V RMS, phase current 3 A RMS (peak values). */
#define V_BASE      ((SQRT2) * 32.0f)           /* 45.2548 V peak */
#define I_BASE      ((SQRT2) * 3.0f)            /* 4.2426 A peak */
#define Z_BASE      (V_BASE / I_BASE)           /* V_BASE / I_BASE = 32/3 = 10.6667 Ohm */
#define TS_FAST     (20e-6f)                    /* 50 kHz fast-loop step (s) */

/**
 * @file    base.h
 * @brief   全局标幺基准值与系统物理常量定义（所有上层模块共享的唯一基准来源）。
 *
 * 【功能要求】
 * 1. 交流电压基准 V_BASE：定义为额定相电压峰值（V），例如额定相电压 30 V RMS 对应 V_BASE = 30*sqrt(2)。
 * 2. 交流电流基准 I_BASE：定义为额定相电流峰值（A），注意与交流电压基准匹配成统一系统容量。
 * 3. 直流母线电压基准 UDC_NOMINAL：额定母线电压（V），仅用于最终调制阶段把标幺交流电压换算为占空比，
 *    注意与 V_BASE 区分，禁止在 QPR 或电流环内混用。
 * 4. 阻抗基准 Z_BASE = V_BASE / I_BASE（单位欧姆 Ω），用于 QPR 和电流内环增益的标幺换算。
 * 5. 快环时间步长 TS_FAST = 20e-6f（50 kHz），慢环步长 TS_SLOW = 1e-3f（1 kHz，TIM1 需配成精确 1 kHz）。
 * 6. LCL 参数注释记录：L1 = 200 uH，L2 = 50 uH，C = 8.4 uF（与 Simulink/50khz参数.txt 对应）。
 */

/* TODO: 用户在此定义 #define V_BASE / I_BASE / Z_BASE / UDC_NOMINAL / TS_FAST / TS_SLOW */

#endif
