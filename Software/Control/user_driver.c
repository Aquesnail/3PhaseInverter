/**
 * @file    user_driver.c
 * @brief   Low-level board driver: PWM preload helpers (in user_driver.h) and
 *          the 50 kHz ADC DMA fast-loop ISR.
 *
 *          Decoupling rule: this file NEVER includes upper-layer headers (such
 *          as current.h). Upper-layer control runs via a registered callback.
 */

#include "user_driver.h"

/* DMA targets (filled by DMA1 Channel1 & Channel2, triggered by HRTIM TRG1). */
uint32_t g_dma_adc12_buf[2] = {0u, 0u};
uint16_t g_dma_adc3_buf[2]  = {0u, 0u};

volatile uint32_t g_fast_count = 0u;

/* Registered upper-layer callback + opaque context pointer. */
static FastLoopCb_t s_fast_cb  = NULL;
static void        *s_fast_ctx = NULL;

void user_driver_set_fast_handler(FastLoopCb_t cb, void *ctx)
{
    s_fast_cb  = cb;
    s_fast_ctx = ctx;
}

/* PB5: logic-analyzer window for the 50 kHz fast loop. */
#define FAST_PORT   GPIOB
#define FAST_PIN    GPIO_PIN_5

/**
 * @brief  DMA1 Channel 2 (ADC3) interrupt — 50 kHz fast tick.
 *         Bare-metal flag clear + bounded sync on DMA1_Channel1 + callback.
 */
void DMA1_Channel2_IRQHandler(void)
{
    uint32_t flags = DMA1->ISR;

    /* Clear all DMA1 Channel 2 flags (CGIF2 also clears TC/HT/TE flags). */
    DMA1->IFCR = DMA_IFCR_CGIF2;

    if ((flags & DMA_ISR_TCIF2) != 0u)
    {
        /* Ensure DMA1_Channel1 (ADC1+ADC2, VERY_HIGH priority) has finished
         * writing this tick's samples before we read them. Bounded timeout
         * prevents hanging in ISR if hardware fails to trigger Ch1. */
        uint32_t tmo = 1000u;
        while (((DMA1->ISR & DMA_ISR_TCIF1) == 0u) && (tmo-- > 0u))
        {
            __NOP();
        }
        DMA1->IFCR = DMA_IFCR_CTCIF1;

        /* Timing window start: logic analyzer sees total fast-loop duration. */
        FAST_PORT->BSRR = FAST_PIN;

        FastAdcSample_t s;
        uint32_t w0 = g_dma_adc12_buf[0];
        uint32_t w1 = g_dma_adc12_buf[1];
        s.adc1[0] = (uint16_t)(w0 & 0xFFFFu);      /* ADC1 Rank1 */
        s.adc2[0] = (uint16_t)(w0 >> 16);          /* ADC2 Rank1 */
        s.adc1[1] = (uint16_t)(w1 & 0xFFFFu);      /* ADC1 Rank2 */
        s.adc2[1] = (uint16_t)(w1 >> 16);          /* ADC2 Rank2 */
        s.adc3[0] = g_dma_adc3_buf[0];
        s.adc3[1] = g_dma_adc3_buf[1];

        if (s_fast_cb != NULL)
        {
            s_fast_cb(&s, s_fast_ctx);
        }

        FAST_PORT->BSRR = ((uint32_t)FAST_PIN << 16u);
        g_fast_count++;
    }
}
