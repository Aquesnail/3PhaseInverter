#ifndef CONTROL_APP_H
#define CONTROL_APP_H

/**
 * @file    control_app.h
 * @brief   控制系统顶层状态机与运行模式管理（连接快环 50 kHz 与慢环 1 kHz）。
 *
 * 【功能要求】
 * 1. 运行状态机（供 current.c 的 50 kHz 快环回调在入口处查询/执行）：
 *      CTRL_IDLE   : 停机/待机。所有控制器状态清零，PWM 固定输出中性占空比 PWM_SAFE_DUTY（0.5）。
 *      CTRL_CALIB  : 零点自校准态（上电最初几十毫秒，调 SignalCond_CalibrateOffset 采集零漂）。
 *      CTRL_RAMP   : 软启动态。电压参考幅值按斜坡缓慢上升，QPR 与电流内环正常工作。
 *      CTRL_RUN    : 稳态闭环运行。
 *      CTRL_FAULT  : 故障保护态（过流、过压、欠压、超时或硬件保护触发）。锁死故障标志，输出中性占空比
 *                    或调底层关闭 PWM 输出，所有积分/谐振状态强制复位。
 *
 * 2. 快慢环分工接口：
 *    - Control_SlowLoopStep()：由 TIM1 更新中断（1 kHz）调用，执行：
 *        参考电压幅值斜坡（reference 模块）、慢速有效值/功率监测、慢速过压/欠压/过温保护、状态机迁移逻辑。
 *      慢环计算的标幺幅值 v_amp_pu、角频率 omega 写入共享变量供快环原子读取。
 *    - 快环 50 kHz 回调（CurrentLoop_Step）在 CTRL_RUN / CTRL_RAMP 状态下执行全闭环流水线。
 *
 * 3. 保护阈值集中配置：母线过压阈值、相电流峰值过流阈值、电容过压阈值（单位均为标幺 pu 或物理值，
 *    但必须注明量纲）。注意真正的高速硬件过流保护应优先使用 HRTIM 片内硬件 Fault 输入关断（延迟 < 100 ns），
 *    软件状态机保护作为第二道防线。
 */

#include "base.h"

typedef enum
{
    CTRL_IDLE = 0,
    CTRL_CALIB,
    CTRL_RAMP,
    CTRL_RUN,
    CTRL_FAULT
} ControlState_t;

/* TODO: 声明全局控制状态变量（或 extern volatile ControlState_t g_ctrl_state）及外部启停命令接口：
 *  void Control_AppInit(void);
 *  void Control_Start(void);   // 触发 IDLE -> CALIB -> RAMP -> RUN 迁移条件
 *  void Control_Stop(void);
 *  void Control_SlowLoopStep(void);  // 1 kHz 慢环调用
 */

#endif
