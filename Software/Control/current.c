/**
 * @file    current.c
 * @brief   50 kHz 快环主流水线装配入口（由底层 user_driver 回调触发）。
 *
 * 【功能要求】
 * 本文件只做“信号流向串联”，不写具体数学细节（细节分散在各子模块中）：
 *
 * 流水线顺序（每拍 20 us 内依次执行）：
 *   [0] 状态机判断：若非 CTRL_RAMP / CTRL_RUN，复位 QPR/积分状态并输出 PWM_SAFE_DUTY(0.5) 后返回。
 *   [1] 数据处理与标幺化（signal_cond）：FastAdcSample_t 原始码值 -> 扣零漂 -> 乘标幺系数 -> vc/i1/i2 标幺量。
 *   [2] 坐标变换（transforms.h）：线电压转相电压（若需要）+ Clarke 变换得到 vc_αβ_pu、i1_αβ_pu、i2_αβ_pu。
 *   [3] 电压参考获取（reference）：快环积分 θ 并读取慢环幅值，得到 v_ref_αβ_pu。
 *   [4] QPR 电压外环（voltage_qpr）：err = v_ref - vc，两路 α/β QPR 输出电容电流给定 ic_ref_αβ_pu，
 *       叠加负载电流前馈（可选）：i1_ref_αβ_pu = ic_ref_αβ_pu + i2_αβ_pu。
 *   [5] 电流内环（current_loop）：比例 + 电容电压前馈 u_inv_αβ_pu = Kpi_pu*(i1_ref - i1) + alpha_ff*vc。
 *   [6] 最终调制计算（modulation）：反 Clarke / SVPWM / 占空比限幅，调用底层 PWM_SetDuty_3Ph 写入 CMP1/CMP2。
 */

#include "current.h"

void CurrentLoop_Step(const FastAdcSample_t *sample, void *ctx)
{
    (void)sample;
    (void)ctx;

    /* TODO: 在此按 [0]~[6] 顺序组装整个 50 kHz 控制链 */
}
