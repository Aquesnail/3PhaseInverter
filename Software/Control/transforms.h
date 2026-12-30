#ifndef TRANSFORMS_H
#define TRANSFORMS_H

/**
 * @file    transforms.h
 * @brief   纯数学坐标变换与角度辅助函数（无状态、纯计算、全内联展开，不依赖任何硬件头文件）。
 *
 * 约定：
 *  - 所有 Clarke / 反 Clarke 均采用【等幅值（amplitude-invariant）】变换：
 *    三相平衡正弦峰值为 Um 时，变换后的 α/β 合成矢量幅值也为 Um。
 *  - 本文件自成一体（只包含 <math.h>），内部常量加 TRN_ 前缀，避免与 base.h 等处的宏重名。
 */

#include <math.h>

#define TRN_SQRT3      1.7320508075688772935f
#define TRN_SQRT3_HALF 0.8660254037844386468f   /* sqrt(3) / 2 */
#define TRN_TWO_PI     6.2831853071795864769f
#define TRN_PI         3.1415926535897932385f

#define TRN_INLINE     static inline __attribute__((always_inline))

/**
 * @brief  线电压 -> 相电压（三相三线制无中线、满足 u_a + u_b + u_c = 0）。
 * @param  u_ab  u_a - u_b
 * @param  u_bc  u_b - u_c
 * @param  u_ca  u_c - u_a
 * 公式：u_a = (u_ab - u_ca)/3, u_b = (u_bc - u_ab)/3, u_c = (u_ca - u_bc)/3
 */
TRN_INLINE void line_to_phase(float u_ab, float u_bc, float u_ca,
                              float *u_a, float *u_b, float *u_c)
{
    *u_a = (u_ab - u_ca) * (1.0f / 3.0f);
    *u_b = (u_bc - u_ab) * (1.0f / 3.0f);
    *u_c = (u_ca - u_bc) * (1.0f / 3.0f);
}

/**
 * @brief  Clarke 变换：三相 abc -> 两相静止 αβ（等幅值）。
 *         alpha = (2/3)*(a - 0.5*b - 0.5*c)
 *         beta  = (b - c)/sqrt(3)
 */
TRN_INLINE void clarke_abc_to_ab(float a, float b, float c,
                                 float *alpha, float *beta)
{
    *alpha = (2.0f / 3.0f) * a - (1.0f / 3.0f) * (b + c);
    *beta  = (b - c) * (1.0f / TRN_SQRT3);
}

/**
 * @brief  反 Clarke 变换：两相静止 αβ -> 三相 abc（等幅值）。
 *         a = alpha
 *         b = -0.5*alpha + (sqrt(3)/2)*beta
 *         c = -0.5*alpha - (sqrt(3)/2)*beta
 */
TRN_INLINE void clarke_ab_to_abc(float alpha, float beta,
                                 float *a, float *b, float *c)
{
    *a = alpha;
    *b = -0.5f * alpha + TRN_SQRT3_HALF * beta;
    *c = -0.5f * alpha - TRN_SQRT3_HALF * beta;
}

/**
 * @brief  正弦参考生成辅助：由 α 轴分量求平衡正交对（不需要时可不用）。
 *         给定单相正弦 v(t) 及其 90° 正交量（虚轴），直接填 αβ 时用 cos/sin 即可。
 */

/**
 * @brief  将角度 θ 约束到 [0, 2π)。
 *         正常快环每拍积分步长小（θ 总在 [0, 2π) 附近），只走一次判断分支，零除法开销；
 *         若输入偏差过大（如初值任意），回退用 fmodf 保证正确收敛。
 */
TRN_INLINE float wrap_2pi(float theta)
{
    if (theta >= TRN_TWO_PI || theta < 0.0f)
    {
        theta = fmodf(theta, TRN_TWO_PI);
        if (theta < 0.0f) {
            theta += TRN_TWO_PI;
        }
    }
    return theta;
}

/**
 * @brief  将角度 θ 约束到 [-π, +π)（适合 CORDIC 硬件 atan2/sincos 输入范围要求）。
 */
TRN_INLINE float wrap_pm_pi(float theta)
{
    if (theta >= TRN_PI || theta < -TRN_PI)
    {
        theta = fmodf(theta + TRN_PI, TRN_TWO_PI);
        if (theta < 0.0f) {
            theta += TRN_TWO_PI;
        }
        theta -= TRN_PI;
    }
    return theta;
}

#endif
