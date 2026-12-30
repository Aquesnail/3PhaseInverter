/**
 * @file    modulation.c
 * @brief   标幺电压指令 -> 调制波 -> 三相占空比 -> 底层 PWM CMP 输出实现。
 */

#include "modulation.h"

/* TODO: 实现反 Clarke（若输入为 αβ）、母线电压比例换算、SVPWM/SPWM 零序注入、
 *       占空比安全限幅与 PWM_SetDuty_3Ph() 调用。 */
