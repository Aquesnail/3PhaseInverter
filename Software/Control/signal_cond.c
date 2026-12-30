/**
 * @file    signal_cond.c
 * @brief   ADC 零漂校准与标幺系数初始化（热路径 SignalCond_Update 在头文件内联）。
 */

#include "signal_cond.h"

SignalCond_t g_signal_cond;

void SignalCond_Init(void)
{
    /* 预计算标幺系数（编译期常量折叠）：
     * 码值 -> 伏特: VREF / 4096；伏特 -> 物理量: / sens_gain；物理量 -> pu: / BASE */
    g_signal_cond.k_i = (SC_ADC_VREF / SC_ADC_FULLSCALE) * SC_I_SENS_V_PER_A / I_BASE;
    g_signal_cond.k_v = (SC_ADC_VREF / SC_ADC_FULLSCALE) * SC_V_SENS_V_PER_V / V_BASE;

    for (uint32_t i = 0u; i < 6u; i++)
    {
        g_signal_cond.offset[i]    = SC_ADC_MIDCODE;  /* 校准前默认零点 = 2048 */
        g_signal_cond.calib_sum[i] = 0;
    }
    g_signal_cond.calib_cnt = 0u;
    g_signal_cond.ready     = 0u;
}

void SignalCond_CalibStep(const FastAdcSample_t *raw)
{
    if (g_signal_cond.ready != 0u)
    {
        return;
    }

    /* 通道顺序与 offset[] 一致: ia, ib, ic, Uab, Uca, Ubc */
    g_signal_cond.calib_sum[0] += (int64_t)raw->adc1[0];
    g_signal_cond.calib_sum[1] += (int64_t)raw->adc2[0];
    g_signal_cond.calib_sum[2] += (int64_t)raw->adc3[0];
    g_signal_cond.calib_sum[3] += (int64_t)raw->adc1[1];
    g_signal_cond.calib_sum[4] += (int64_t)raw->adc2[1];
    g_signal_cond.calib_sum[5] += (int64_t)raw->adc3[1];

    g_signal_cond.calib_cnt++;

    if (g_signal_cond.calib_cnt >= SC_CALIB_SAMPLES)
    {
        for (uint32_t i = 0u; i < 6u; i++)
        {
            g_signal_cond.offset[i] =
                (float)g_signal_cond.calib_sum[i] / (float)SC_CALIB_SAMPLES;
        }
        g_signal_cond.ready = 1u;
    }
}
