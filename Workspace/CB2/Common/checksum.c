#include "checksum.h"
#include <stddef.h>
#include "SEGGER_RTT.h"

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        计算累加校验和
*    @param        data 数据指针
*    @param        len  数据长度（字节）
*    @retval       8位累加校验和（无符号取低8位）
*    @note         校验范围：帧头至数据区末尾（V1.1 正式版协议，不含校验和字段与帧尾）。
*                  即 7 + DL 字节（帧头+TT+II+SS+TP+DL_H+DL_L+数据区）。
*                  算法：uint8_t sum = 0; for(i=0;i<len;i++) sum += data[i];
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 更新校验范围注释适配 V1.1 正式版协议
**************************************************************************
*/
uint8_t checksum_calc(const uint8_t *data, uint16_t len)
{
    uint8_t  sum  = 0U;
    uint16_t i;

    if (data == NULL) {
        //SEGGER_RTT_printf(0, "[CHECKSUM] checksum_calc: data is NULL\n");
        return 0U;
    }

    for (i = 0U; i < len; i++) {
        sum += data[i];
    }

    //SEGGER_RTT_printf(0, "[CHECKSUM] checksum_calc: len=%d, result=0x%02X\n", len, sum);

    return sum;
}

/*************************************************************************
*    @brief        验证累加校验和
*    @param        data     数据指针（不含校验和字段，校验和由 expected 单独传入）
*    @param        len      校验数据长度（不含校验和字段的字节数）
*    @param        expected 期望的校验和值
*    @retval       1: 校验通过, 0: 校验失败
*    @note         对 data 前 len 字节计算累加校验和，与 expected 比较。
*                  典型调用: checksum_verify(frame, frame_len - 2, frame[frame_len - 2])
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 更新校验范围注释适配 V1.1 正式版协议
**************************************************************************
*/
uint8_t checksum_verify(const uint8_t *data, uint16_t len, uint8_t expected)
{
    uint8_t actual;
    uint16_t i;
    (void)i;

    if ((data == NULL) || (len == 0U)) {
        //SEGGER_RTT_printf(0, "[CHECKSUM] checksum_verify: invalid params (data=%p, len=%d)\n", data, len);
        return 0U;
    }

    /* 打印校验范围的前几个字节和后几个字节，便于诊断 */
    //SEGGER_RTT_printf(0, "[CHECKSUM] checksum_verify: len=%d, expected=0x%02X\n", len, expected);
    //SEGGER_RTT_printf(0, "[CHECKSUM] data range [0..%d]: ", len - 1);
    //for (i = 0U; i < len && i < 16U; i++) {
    //    SEGGER_RTT_printf(0, "%02X ", data[i]);
    //}
    //if (len > 16U) {
    //    SEGGER_RTT_printf(0, "... ");
    //}
    //SEGGER_RTT_printf(0, "\n");

    actual = checksum_calc(data, len);

    //SEGGER_RTT_printf(0, "[CHECKSUM] checksum_verify: calculated=0x%02X, expected=0x%02X, %s\n",
    //                  actual, expected, (actual == expected) ? "PASS" : "FAIL");

    return (actual == expected) ? 1U : 0U;
}
