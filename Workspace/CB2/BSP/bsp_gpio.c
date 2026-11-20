#include "bsp_gpio.h"

#include "gd32f30x.h"

/* ======== 私有函数声明 ======== */

static void bsp_gpio_motor_init(void);
static void bsp_gpio_sensor_init(void);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 GPIO 安全态
*    @param        None
*    @retval       None
*    @note         电机控制引脚全部配置为推挽输出低电平（确保上电不误动作）
*                  限位开关和传感器引脚配置为浮空输入
*                  必须在 bsp_clock_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_gpio_init(void)
{
    /* 先初始化电机控制引脚为输出低 -- 安全优先 */
    bsp_gpio_motor_init();

    /* 再初始化传感器/限位输入引脚 */
    bsp_gpio_sensor_init();
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        初始化电机控制 GPIO（安全态：全部输出低）
*    @param        None
*    @retval       None
*    @note         POS(PE2/PE3), JOY(PC0/PC1), VIB(PC4/PC5) ->
*                  推挽输出, 50MHz, 初始电平低
*                  安全原则：所有电机控制 GPIO 先配置为输出低，确保上电不误动作
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void bsp_gpio_motor_init(void)
{
    /* POS 定位电机: PE2(IN1), PE3(IN2) */
    gpio_init(BSP_POS_IN1_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, BSP_POS_IN1_PIN);
    gpio_init(BSP_POS_IN2_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, BSP_POS_IN2_PIN);
    gpio_bit_reset(BSP_POS_IN1_PORT, BSP_POS_IN1_PIN);
    gpio_bit_reset(BSP_POS_IN2_PORT, BSP_POS_IN2_PIN);

    /* JOY 针迹电机: PC0(IN1), PC1(IN2) */
    gpio_init(BSP_JOY_IN1_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, BSP_JOY_IN1_PIN);
    gpio_init(BSP_JOY_IN2_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, BSP_JOY_IN2_PIN);
    gpio_bit_reset(BSP_JOY_IN1_PORT, BSP_JOY_IN1_PIN);
    gpio_bit_reset(BSP_JOY_IN2_PORT, BSP_JOY_IN2_PIN);

    /* VIB 振动电机: PC4(IN1), PC5(IN2) */
    gpio_init(BSP_VIB_IN1_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, BSP_VIB_IN1_PIN);
    gpio_init(BSP_VIB_IN2_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, BSP_VIB_IN2_PIN);
    gpio_bit_reset(BSP_VIB_IN1_PORT, BSP_VIB_IN1_PIN);
    gpio_bit_reset(BSP_VIB_IN2_PORT, BSP_VIB_IN2_PIN);
}

/*************************************************************************
*    @brief        初始化限位开关和传感器输入 GPIO
*    @param        None
*    @retval       None
*    @note         电机限位 PE4/PE5/PC2/PC3 -> 带上拉输入（低电平有效）
*                  传感器 PD0~PD3 -> 浮空输入
*                  限位开关为光耦隔离输入，低电平 = 光耦导通 = 触发。
*                  内部上拉保证未触发时 GPIO 稳定读高，避免浮空误判。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void bsp_gpio_sensor_init(void)
{
    /* POS 限位: PE4, PE5 -- 带上拉，低电平有效（触发=GND） */
    gpio_init(BSP_POS_LIMIT1_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, BSP_POS_LIMIT1_PIN);
    gpio_init(BSP_POS_LIMIT2_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, BSP_POS_LIMIT2_PIN);

    /* JOY 限位: PC2, PC3 -- 带上拉，低电平有效（触发=GND） */
    gpio_init(BSP_JOY_LIMIT1_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, BSP_JOY_LIMIT1_PIN);
    gpio_init(BSP_JOY_LIMIT2_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, BSP_JOY_LIMIT2_PIN);

    /* 功能传感器: PD0(探针位置), PD1(盒子位置), PD2(盒子零点), PD3(针检测) */
    /* TODO: PD0~PD3 可能也需要上拉，待硬件确认传感器类型后调整 */
    gpio_init(BSP_TT_DET_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, BSP_TT_DET_PIN);
    gpio_init(BSP_BOX_DET_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, BSP_BOX_DET_PIN);
    gpio_init(BSP_BOX_ZERO_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, BSP_BOX_ZERO_PIN);
    gpio_init(BSP_NEEDLE_DET_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, BSP_NEEDLE_DET_PIN);
}
