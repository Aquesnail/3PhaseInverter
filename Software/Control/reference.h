#ifndef REFERENCE_H
#define REFERENCE_H

/**
 * @file    reference.h
 * @brief   电压外环参考信号生成模块（幅值给定斜坡 + 相位生成 + sin/cos）。
 *
 * 【功能要求】
 * 1. 时间分层：
 *    - 慢环（1 kHz，TIM1 更新中断回调）负责更新目标电压幅值 v_amp_ref_pu（如从 0 软启动斜坡升至额定标幺幅值）
 *      以及基波角频率 omega（离网固定 2*pi*50 = 314.159 rad/s，或来自慢环锁相环/下垂环输出）。
 *    - 快环（50 kHz）只读取慢环给出的幅值和 omega（32 位 float 读取原子安全），并在快环内积分 theta：
 *        theta = theta + omega * TS_FAST，然后用 wrap_2pi 约束到 [0, 2π)。
 *      放在快环积分 theta 可避免 1 ms 阶梯更新相位带来的电压参考台阶畸变。
 *
 * 2. 输出参考电压（标幺值）：
 *      v_ref_alpha_pu = v_amp_pu * cos(theta)
 *      v_ref_beta_pu  = v_amp_pu * sin(theta)
 *    （如需三相 abc 域参考，也可由反 Clarke 生成 v_ref_a/b/c_pu。）
 *
 * 3. 正弦/余弦计算实现选择：
 *    前期调试可用标准库 cosf/sinf 或查表法；正式运行建议启用 STM32G474 硬件 CORDIC 加速器，
 *    一次写入 theta 同时读出 sin/cos（耗时 < 0.2 us），降低快环占用时间。
 */

#include "base.h"

/* TODO: 声明参考信号状态结构体（theta、omega、v_amp_target_pu、v_amp_current_pu、斜坡速率等）
 *       以及 Reference_Init()、Reference_StepSlow()（1 kHz 调用）、Reference_GetAlphaBetaFast()（50 kHz 调用）。 */

#endif
