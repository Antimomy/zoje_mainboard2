#ifndef __BSP_GPIO_H__
#define __BSP_GPIO_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 -- 电机控制引脚 ======== */

#define BSP_POS_IN1_PORT    GPIOE
#define BSP_POS_IN1_PIN     GPIO_PIN_2
#define BSP_POS_IN2_PORT    GPIOE
#define BSP_POS_IN2_PIN     GPIO_PIN_3

#define BSP_JOY_IN1_PORT    GPIOC
#define BSP_JOY_IN1_PIN     GPIO_PIN_0
#define BSP_JOY_IN2_PORT    GPIOC
#define BSP_JOY_IN2_PIN     GPIO_PIN_1

#define BSP_VIB_IN1_PORT    GPIOC
#define BSP_VIB_IN1_PIN     GPIO_PIN_4
#define BSP_VIB_IN2_PORT    GPIOC
#define BSP_VIB_IN2_PIN     GPIO_PIN_5

/* ======== 宏定义 -- 限位/传感器输入引脚 ======== */

#define BSP_POS_LIMIT1_PORT GPIOE
#define BSP_POS_LIMIT1_PIN  GPIO_PIN_4
#define BSP_POS_LIMIT2_PORT GPIOE
#define BSP_POS_LIMIT2_PIN  GPIO_PIN_5

#define BSP_JOY_LIMIT1_PORT GPIOC
#define BSP_JOY_LIMIT1_PIN  GPIO_PIN_2
#define BSP_JOY_LIMIT2_PORT GPIOC
#define BSP_JOY_LIMIT2_PIN  GPIO_PIN_3

#define BSP_TT_DET_PORT     GPIOD
#define BSP_TT_DET_PIN      GPIO_PIN_0
#define BSP_BOX_DET_PORT    GPIOD
#define BSP_BOX_DET_PIN     GPIO_PIN_1
#define BSP_BOX_ZERO_PORT   GPIOD
#define BSP_BOX_ZERO_PIN    GPIO_PIN_2
#define BSP_NEEDLE_DET_PORT GPIOD
#define BSP_NEEDLE_DET_PIN  GPIO_PIN_3

/* CHG-051: 黑块检测输入（低电平有效，与 PE4 POS 限位1 共用 EXTI Line 4，端口源动态切换） */
#define BSP_BLACK_MARK_PORT GPIOD
#define BSP_BLACK_MARK_PIN  GPIO_PIN_4

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化 GPIO 安全态
*    @param        None
*    @retval       None
*    @note         电机控制引脚全部配置为推挽输出低电平（确保上电不误动作）
*                  电机限位开关引脚配置为带上拉输入（低电平有效）
*                  功能传感器引脚配置为浮空输入
*                  必须在 bsp_clock_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_gpio_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_GPIO_H__ */
