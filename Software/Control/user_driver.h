#ifndef USER_DRIVER_H
#define USER_DRIVER_H

#pragma once

#include "hrtim.h"

/* ===================== PWM timing constants ===================== */
/* Timer A / E / F period in counts: MUL16 (2.72 GHz) / 54400 = 50 kHz.
 * Must stay in sync with Periode_TA / Periode_TE / Periode_TF in CubeMX. */
#define PWM_PERIOD_COUNTS       54400.0f
#define PWM_HALF_PERIOD_COUNTS  (PWM_PERIOD_COUNTS * 0.5f)

/* Default startup duty: 50% symmetric, three phases in phase -> 0 V line-line. */
#define PWM_SAFE_DUTY           0.5f

/* Duty limits. Narrow pulse intervals below the deadtime (~100 ns) or driver
 * minimum pulse width can be excluded here later, e.g. 0.005f / 0.995f. */
#define PWM_DUTY_MIN            0.0f
#define PWM_DUTY_MAX            1.0f

#define USER_DRV_FORCE_INLINE   static inline __attribute__((always_inline))

/**
 * @brief  Low-level raw CMP1 / CMP2 preload write (no float math, no HAL lock).
 * @param  timer_idx  HRTIM_TIMERINDEX_TIMER_A (0) / _E (4) / _F (5)
 * @param  cmp1       Compare 1 preload value (0 .. Period-1)
 * @param  cmp2       Compare 2 preload value (0 .. Period-1), cmp2 > cmp1
 */
USER_DRV_FORCE_INLINE void HRTIM_WriteCmp12(uint32_t timer_idx,
                                           uint32_t cmp1, uint32_t cmp2)
{
    HRTIM1->sTimerxRegs[timer_idx].CMP1xR = cmp1;
    HRTIM1->sTimerxRegs[timer_idx].CMP2xR = cmp2;
}

/**
 * @brief  Symmetric centered duty -> CMP1 (Set) and CMP2 (Reset).
 *         High pulse is centered at half period (27200):
 *           CMP1 = (1 - d) * PERIOD / 2
 *           CMP2 = PERIOD - CMP1
 *         Writes preload registers; takes effect on next Master update event.
 * @param  timer_idx  HRTIM_TIMERINDEX_TIMER_*
 * @param  duty       Duty cycle in [0.0, 1.0] (0.5 = 50%)
 */
USER_DRV_FORCE_INLINE void HRTIM_SetDutySymmetric(uint32_t timer_idx, float duty)
{
    if (duty < PWM_DUTY_MIN) {
        duty = PWM_DUTY_MIN;
    } else if (duty > PWM_DUTY_MAX) {
        duty = PWM_DUTY_MAX;
    }

    float cmp1 = (1.0f - duty) * PWM_HALF_PERIOD_COUNTS;
    float cmp2 = PWM_PERIOD_COUNTS - cmp1;

    HRTIM_WriteCmp12(timer_idx, (uint32_t)cmp1, (uint32_t)cmp2);
}

USER_DRV_FORCE_INLINE void PWM_SetDuty_A(float duty)
{
    HRTIM_SetDutySymmetric(HRTIM_TIMERINDEX_TIMER_A, duty);
}

USER_DRV_FORCE_INLINE void PWM_SetDuty_E(float duty)
{
    HRTIM_SetDutySymmetric(HRTIM_TIMERINDEX_TIMER_E, duty);
}

USER_DRV_FORCE_INLINE void PWM_SetDuty_F(float duty)
{
    HRTIM_SetDutySymmetric(HRTIM_TIMERINDEX_TIMER_F, duty);
}

/**
 * @brief  Set three-phase duty cycles in one call.
 *         Phase A -> Timer A (PA8/PA9)
 *         Phase E -> Timer E (PC8/PC9)
 *         Phase F -> Timer F (PC6/PC7)
 */
USER_DRV_FORCE_INLINE void PWM_SetDuty_3Ph(float da, float de, float df)
{
    PWM_SetDuty_A(da);
    PWM_SetDuty_E(de);
    PWM_SetDuty_F(df);
}

/* ===================== 50 kHz fast-loop ADC DMA buffers ===================== */
/* DMA targets filled by ADC1+ADC2 (dual mode -> 32-bit CDR words) and ADC3.
 * Declared here so main() can pass them to HAL_ADC_*Start_DMA and the ISR in
 * user_driver.c can read them directly without going through HAL callbacks. */
extern uint32_t g_dma_adc12_buf[2];     /* [0] = conv #1 {ADC2[31:16], ADC1[15:0]}, [1] = conv #2 */
extern uint16_t g_dma_adc3_buf[2];      /* ADC3 conv #1, #2 */

/* Fast-loop tick heartbeat counter (incremented every ADC3 DMA complete ISR). */
extern volatile uint32_t g_fast_count;

/* ===================== Decoupled fast-loop callback ===================== */
/* Sample bundle passed to the registered upper-layer control callback.
 * driver unpacks DMA packed words, so the upper layer never touches DMA layout. */
typedef struct {
    uint16_t adc1[2];   /* Rank1 = CH6 diff, Rank2 = CH1 diff (ADC1) */
    uint16_t adc2[2];   /* Rank1 = CH8 diff, Rank2 = CH3 diff (ADC2) */
    uint16_t adc3[2];   /* Rank1 = CH14 diff, Rank2 = CH1 diff (ADC3) */
} FastAdcSample_t;

typedef void (*FastLoopCb_t)(const FastAdcSample_t *sample, void *ctx);

/**
 * @brief  Register (or replace) the callback executed in the 50 kHz fast ISR.
 *         Must be called once at startup BEFORE HRTIM / ADC DMA are started.
 * @param  cb   Callback function, or NULL to disable callback execution.
 * @param  ctx  User context pointer forwarded to the callback (e.g. &g_curr_loop).
 */
void user_driver_set_fast_handler(FastLoopCb_t cb, void *ctx);

#endif