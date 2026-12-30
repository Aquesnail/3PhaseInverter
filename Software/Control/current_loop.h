#ifndef CURRENT_LOOP_H
#define CURRENT_LOOP_H

/**
 * @file    current_loop.h
 * @brief   电流内环模块：比例控制（P）+ 电容电压前馈（Capacitor Voltage Feedforward）。
 *
 * 【功能要求】
 * 1. 控制律（αβ 域或 abc 域均为纯代数运算，无积分状态）：
 *      u_inv_α_pu = Kpi_pu * (i1_ref_α_pu - i1_α_pu) + alpha_ff * vc_α_pu
 *      u_inv_β_pu = Kpi_pu * (i1_ref_β_pu - i1_β_pu) + alpha_ff * vc_β_pu
 *    输出为逆变桥侧指令电压标幺值 u_inv_pu（基准为 V_BASE）。
 *
 * 2. 增益参数（对应 Simulink/50khz参数.txt）：
 *    - 物理比例增益 Kpi_Ohm = 3.72 Ω。
 *      标幺化换算：Kpi_pu = Kpi_Ohm / Z_BASE = Kpi_Ohm * (I_BASE / V_BASE)。
 *      注意：方向与电压外环 QPR 相反（QPR 是乘 Z_BASE，内环是除以 Z_BASE）。
 *    - 电容电压前馈系数 alpha_ff：模型里 voltage_feedforward_alpha = 1.0。
 *      前馈物理项 α*vc_phys 与反馈项 u_phys 同为电压量纲，两边同时除以 V_BASE 后 α 仍为无量纲常数 1.0f。
 *
 * 3. 电流给定合成（LCL 特有环节）：
 *    QPR 电压外环输出对应的是电容电流 i_c_ref，而内环反馈的是逆变器侧电感电流 i1。
 *    严格关系为 i1 = i_c + i2（i2 为负载/网侧电流），推荐在此处或顶层组装：
 *      i1_ref_pu = i_qpr_out_pu + i2_load_pu   （负载电流前馈，能显著改善带载/非线性负载下电压外环动态）
 *    初版空载调试可先令 i2_load_pu = 0，验证后再开启。
 *
 * 4. 性能要求：纯内联单步计算，写在头文件中展开，避免函数调用。
 */

#include "base.h"

/* TODO: 定义电流内环参数/状态结构体（kpi_pu、alpha_ff、输出限幅等），以及 CurrentInner_Init / Step 接口 */

#endif
