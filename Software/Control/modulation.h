#ifndef MODULATION_H
#define MODULATION_H

/**
 * @file    modulation.h
 * @brief   最终调制计算模块：把电流内环输出的标幺电压指令转换为三相占空比并调用底层 PWM 驱动。
 *
 * 【功能要求】
 * 1. 输入：内环输出电压标幺值 u_a_pu, u_b_pu, u_c_pu（由 α、β 经反 Clarke 变换得到，基值为 V_BASE）。
 *
 * 2. 调制系数换算（连接 V_BASE 与直流母线电压 Udc）：
 *    半桥在 50% 中性占空比下输出相电压平均值为 0，占空比偏离 0.5 时桥臂输出基波电压满足：
 *      u_phase_phys = (d - 0.5) * Udc / PWM_GAIN   （或 u_phase_phys = m * 0.5 * Udc，取决于模型 PWM_GAIN 定义）
 *    根据 Simulink/50khz参数.txt 中 PWM_gain_V_per_V = 1.01，反算标幺调制波 m_x：
 *      m_x = (u_x_pu * V_BASE) / (0.5f * UDC_NOMINAL) * 1.01f   （其中 0.5*Udc 为满调制基准）
 *
 * 3. 调制方式选择：
 *    - SPWM：零序注入 u0 = 0，d_x = 0.5f + 0.5f * m_x。
 *    - SVPWM：注入三次谐波零序分量 u0 = -0.5*(max(m_a,m_b,m_c) + min(m_a,m_b,m_c))，
 *      d_x = 0.5f + 0.5f * (m_x + u0)，可提升直流母线电压利用率 15%。
 *
 * 4. 限幅保护（必须）：
 *    占空比必须限制在安全窗口内（例如 [0.02f, 0.98f]），避免极限调制比下脉冲宽度小于死区时间（100 ns）
 *    或最小开通时间导致桥臂上下管驱动异常。
 *
 * 5. 输出接口：调用底层 user_driver.h 提供的内联函数 PWM_SetDuty_3Ph(d_a, d_b, d_c)
 *    （底层已实现对称居中 CMP1/CMP2 换算和预装载写入，无需在此直接操作 HRTIM 寄存器）。
 */

#include "base.h"
#include "user_driver.h"

/* TODO: 声明 Modulation_Init() 与 Modulation_OutputABC() / Modulation_OutputAlphaBeta() 接口 */

#endif
