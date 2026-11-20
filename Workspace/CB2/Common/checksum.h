#ifndef __CHECKSUM_H__
#define __CHECKSUM_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        计算累加校验和
*    @param        data 数据指针
*    @param        len  数据长度（字节）
*    @retval       8位累加校验和（无符号取低8位）
*    @note         校验范围：帧头至数据区末尾（V1.1 正式版协议，不含校验和字段与帧尾）。
*                  即 7 + DL 字节（帧头+TT+II+SS+TP+DL_H+DL_L+数据区）。
*                  算法：uint8_t sum = 0; for(i=0;i<len;i++) sum += data[i];
*                  典型调用: checksum_calc(frame, frame_len - 2)
*                  frame_len - 2 = 帧头到数据区末尾的字节数（不含校验和与帧尾）。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 更新校验范围注释适配 V1.1 正式版协议
**************************************************************************
*/
uint8_t checksum_calc(const uint8_t *data, uint16_t len);

/*************************************************************************
*    @brief        验证累加校验和
*    @param        data     数据指针（不含校验和字段，校验和由 expected 单独传入）
*    @param        len      校验数据长度（不含校验和字段的字节数）
*    @param        expected 期望的校验和值（从帧中读取的校验和字节）
*    @retval       1: 校验通过, 0: 校验失败
*    @note         对 data 前 len 字节计算累加校验和，与 expected 比较。
*                  典型调用: checksum_verify(frame, frame_len - 2, frame[frame_len - 2])
*                  frame_len - 2 = 校验范围（帧头到数据区末尾，不含校验和和帧尾）。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 更新校验范围注释适配 V1.1 正式版协议
**************************************************************************
*/
uint8_t checksum_verify(const uint8_t *data, uint16_t len, uint8_t expected);

#ifdef __cplusplus
}
#endif

#endif /* __CHECKSUM_H__ */
