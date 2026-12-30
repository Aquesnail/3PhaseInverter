#ifndef SIGNAL_COND_H
#define SIGNAL_COND_H

/**
 * @file    signal_cond.h
 * @brief   ADC 采样数据处理、零漂校准与标幺化（FastAdcSample_t 原始码值 -> 标幺物理量）。
 *
 * ===================== 权威通道映射表（KiCad 网表逐引脚核实，2026-12） =====================
 * 全差分采样。电流 = 三相电感相电流（核心板 J21 座，Pair1/2/3，全部 Rank1）；
 * 电压 = 电容线电压（电压采样板 J1/J2 -> 核心板 J10 座，全部 Rank2）。
 * 原理图 PairN+ 网络恰好接 ADC 硬件 INP（通道号小）一侧，极性全部 +1，无需取反。
 *
 * | 物理量 | 座子针脚      | MCU 引脚      | ADC 通道/Rank        | FastAdcSample_t 字段 |
 * |--------|---------------|---------------|----------------------|----------------------|
 * | ia     | J21.2/3       | PC0/PC1       | ADC1 CH6 (IN6+/IN7-) | adc1[0]              |
 * | ib     | J21.5/6       | PC2/PC3       | ADC2 CH8 (IN8+/IN9-) | adc2[0]              |
 * | ic     | J21.8/9       | PE10/PE11     | ADC3 CH14(IN14+/15-) | adc3[0]              |
 * | Uab    | J10.2/3       | PA0/PA1       | ADC1 CH1 (IN1+/IN2-) | adc1[1]              |
 * | Uca    | J10.5/6       | PA6/PA7       | ADC2 CH3 (IN3+/IN4-) | adc2[1]  ← 第3路是CA! |
 * | Ubc    | J10.8/9       | PB1/PE9       | ADC3 CH1 (IN1+/IN2-) | adc3[1]              |
 *
 * 注意：电压板输出物理顺序是 AB、CA、BC（不是 AB/BC/CA）。本模块输出 u_line[3]
 * 已重排为标准 [Uab, Ubc, Uca]，下游可直接喂 transforms.h 的 line_to_phase()。
 *
 * ===================== 数据格式（重要！） =====================
 * STM32G4 差分 12bit 右对齐输出为【偏移二进制码】：无符号 0..4095，零点 = 2048。
 * 带符号值 = raw - 2048（范围 -2048..+2047）。绝不能强转 (int16_t)！
 * （依据 stm32g4xx_ll_adc.h: "ADC data ... unsigned and centered around middle code"）
 *
 * ===================== 标幺化 =====================
 * x_pu = (raw - offset) * (VREF / 4096) * sens_gain / BASE
 * 其中 sens_gain 为传感器链路增益（ADC 针脚处 1 物理单位对应多少伏），
 * 系数在 SignalCond_Init() 中预计算为 k_i / k_v，热路径只做一次减法一次乘法。
 * 本模块不做滤波：电流环快反馈不加滞后；电压环如需滤波由上层自行处理。
 */

#include "user_driver.h"
#include "base.h"

/* ---- 可配置参数（实测后修改） ---- */
#define SC_ADC_VREF        (3.3f)      /* VREF+ = LP5907 输出 +3.3VA，可实测修正 */
#define SC_ADC_MIDCODE     (2048.0f)   /* 12bit 差分零点码值 */
#define SC_ADC_FULLSCALE   (4096.0f)   /* 12bit 满量程码数 */
#define SC_I_SENS_V_PER_A  (1.0f)      /* TODO: 电流传感器灵敏度：1A 对应 ADC 针脚多少 V（占位） */
#define SC_V_SENS_V_PER_V  (1.0f)      /* TODO: 电压链路衰减比：1V 线电压对应 ADC 针脚多少 V（占位） */
#define SC_CALIB_SAMPLES   (1024u)     /* 零漂校准拍数（约 20 ms @ 50 kHz） */

/* ---- 输出：标幺物理量 ---- */
typedef struct
{
    float i_abc[3];     /* ia, ib, ic，标幺（基值 I_BASE，相电流峰值） */
    float u_line[3];    /* [0]=Uab, [1]=Ubc, [2]=Uca，标幺（基值 V_BASE，相电压峰值） */
} SignalPU_t;

/* ---- 模块状态 ---- */
typedef struct
{
    float    offset[6];     /* 6 通道零漂码值（校准平均值），顺序见下 */
    float    k_i;           /* 电流标幺系数 = VREF/4096 * SC_I_SENS_V_PER_A / I_BASE */
    float    k_v;           /* 电压标幺系数 = VREF/4096 * SC_V_SENS_V_PER_V / V_BASE */
    uint32_t calib_cnt;     /* 校准累计拍数 */
    int64_t  calib_sum[6];  /* 校准累加和 */
    uint8_t  ready;         /* 校准完成标志 */
} SignalCond_t;

/* offset/calib 通道顺序: [0]=adc1[0](ia) [1]=adc2[0](ib) [2]=adc3[0](ic)
 *                       [3]=adc1[1](Uab) [4]=adc2[1](Uca) [5]=adc3[1](Ubc) */
extern SignalCond_t g_signal_cond;

/** @brief 初始化：预计算 k_i/k_v、清零状态。启动时调用一次。 */
void SignalCond_Init(void);

/**
 * @brief 校准态每拍调用（CTRL_CALIB）：累加 6 通道原始码值。
 *        累计 SC_CALIB_SAMPLES 拍后求平均写入 offset[]，置 ready=1。
 *        ready 后重复调用安全（直接返回）。
 */
void SignalCond_CalibStep(const FastAdcSample_t *raw);

/** @brief 查询零漂校准是否完成。 */
static inline uint8_t SignalCond_Ready(void)
{
    return g_signal_cond.ready;
}

/**
 * @brief 50 kHz 热路径：原始码值 -> 扣零漂 -> 标幺化 -> 线电压重排为 AB/BC/CA。
 *        全内联展开，6 次减法 + 6 次乘法，Cortex-M4 FPU 下 < 0.5 us。
 */
static inline __attribute__((always_inline))
void SignalCond_Update(const FastAdcSample_t *raw, SignalPU_t *out)
{
    const float ki = g_signal_cond.k_i;
    const float kv = g_signal_cond.k_v;

    /* 电流（Rank1）：ia, ib, ic */
    out->i_abc[0] = ((float)raw->adc1[0] - g_signal_cond.offset[0]) * ki;
    out->i_abc[1] = ((float)raw->adc2[0] - g_signal_cond.offset[1]) * ki;
    out->i_abc[2] = ((float)raw->adc3[0] - g_signal_cond.offset[2]) * ki;

    /* 线电压（Rank2）：物理顺序 AB/CA/BC -> 重排为标准 AB/BC/CA */
    out->u_line[0] = ((float)raw->adc1[1] - g_signal_cond.offset[3]) * kv;  /* Uab */
    out->u_line[1] = ((float)raw->adc3[1] - g_signal_cond.offset[5]) * kv;  /* Ubc <- adc3 */
    out->u_line[2] = ((float)raw->adc2[1] - g_signal_cond.offset[4]) * kv;  /* Uca <- adc2 */
}

#endif
