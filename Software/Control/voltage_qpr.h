#ifndef VOLTAGE_QPR_H
#define VOLTAGE_QPR_H

/**
 * @file    voltage_qpr.h
 * @brief   电压外环：准比例谐振控制器（QPR）模块（在 αβ 静止坐标系下运行，α、β 各一个独立实例）。
 *
 * 【功能要求】
 * 1. 输入与输出（均为标幺值）：
 *    输入：电压误差 err_pu = v_ref_pu - vc_pu（以 V_BASE 为基）
 *    输出：电容电流参考 i_c_ref_pu（以 I_BASE 为基）。
 *
 * 2. 增益标幺换算（在 QPR_Init 中把物理增益换算成标幺增益）：
 *    原始物理参数参考 Simulink/50khz参数.txt（QPR 电压控制器）：
 *      Kpv_A_per_V = 0.006198678f
 *      Krv_A_per_V = 0.260599151f   // 注意核对模型谐振支路分子是 Kr*wc 还是 2*Kr*wc，两种定义差 2 倍
 *      omega0 = 2*pi*50 Hz（中心频率，固定 50 Hz 时 adaptive_center_enabled = false）
 *      omega_c（半带宽）= 2*pi*0.3 rad/s = 1.8849556 rad/s
 *    标幺化换算：Kpv_pu = Kpv * (V_BASE / I_BASE) = Kpv * Z_BASE；Krv_pu 同理乘 Z_BASE。
 *
 * 3. 离散化要求（在 QPR_Init 里用 Tustin 双线性变换 + 频率预畸变 pre-warping 计算系数）：
 *    预畸变保证在 omega0 处谐振峰值频率精确为 50 Hz（用 tan(omega0*Ts/2) 预畸变，Ts = 20 us）。
 *    离散谐振器标准差分方程（b0, a1, a2 三个系数，只与带宽、中心频率、离散步长有关）：
 *      r[n] = b0*(e[n] - e[n-2]) - a1*r[n-1] - a2*r[n-2]
 *    总 QPR 输出：out_pu = Kpv_pu * e[n] + resonant_scale * r[n]（其中谐振支路增益缩放系数按标幺 Krv_pu 算入 b0）。

 * 4. 必须实现的保护接口：
 *    - QPR_Reset(qpr)：清零所有历史状态（e1, e2, r1, r2），用于启停切换、软启动开始、故障保护时刻，
 *      防止谐振器内部残存能量在解封瞬间产生大冲击电流。
 *    - 抗饱和处理：当电流参考幅值超过允许上限 iref_max_pu 时，对谐振支路输出/状态做钳位（anti-windup）。
 *
 * 5. 性能要求：QPR_Step() 用 static inline __attribute__((always_inline)) 写在头文件里，
 *    α、β 两路每拍总计算量仅约十几次 float 乘加，耗时 < 1 us。
 */

#include "base.h"

/* TODO: 定义 QPR 结构体（kp, b0, a1, a2、状态 e1, e2, r1, r2、输出上下限限幅） */

/* TODO: 函数声明
 *  void QPR_Init(Qpr_t *q, float kpv_pu, float krv_pu, float omega0, float omega_c, float ts, float out_max_pu);
 *  void QPR_Reset(Qpr_t *q);
 *  static inline float QPR_Step(Qpr_t *q, float err_pu)  ... （在头文件内联实现）
 */

#endif
