/*********************************************************************
*                    SEGGER Microcontroller GmbH                     *
*        Solutions for real time microcontroller applications        *
**********************************************************************
*                                                                    *
*        (c) 1996 - 2020  SEGGER Microcontroller GmbH                *
*                                                                    *
*        Internet: www.segger.com    Support:  support@segger.com    *
*                                                                    *
**********************************************************************
*
*       SEGGER RTT * Real Time Transfer for embedded targets
*
**********************************************************************
*                                                                    *
*       All rights reserved.                                         *
*                                                                    *
*       SEGGER strongly recommends to not make any changes           *
*       to or modify the source code of this software in order to    *
*       stay compatible with the RTT protocol and J-Link.            *
*                                                                    *
*       Redistribution and use in source and binary forms, with or   *
*       without modification, are permitted provided that the        *
*       following condition is met:                                  *
*                                                                    *
*       o Redistributions of source code must retain the above       *
*         copyright notice, this condition and the following         *
*         disclaimer.                                                *
*                                                                    *
*       THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND       *
*       CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,  *
*       INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF     *
*       MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE     *
*       DISCLAIMED. IN NO EVENT SHALL SEGGER MICROCONTROLLER BE      *
*       LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,        *
*       EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT      *
*       LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;     *
*       LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)     *
*       HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN    *
*       CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE    *
*       OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS      *
*       SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. *
*                                                                    *
**********************************************************************
*                                                                    *
*       RTT version: 7.00                                            *
*                                                                    *
**********************************************************************

简要说明：
CB2 固件最小 SEGGER RTT 实现头文件。
定义 RTT 控制块结构体、缓冲区描述符和核心 API。
J-Link 通过扫描 RAM 查找 "SEGGER RTT" 字符串来发现控制块。
*/

#ifndef SEGGER_RTT_H
#define SEGGER_RTT_H

#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 模式定义 ======== */

/** 非阻塞模式：缓冲区满时跳过 */
#define SEGGER_RTT_MODE_NO_BLOCK_SKIP      0

/** 非阻塞模式：缓冲区满时截断 */
#define SEGGER_RTT_MODE_NO_BLOCK_TRIM      1

/** 阻塞模式：缓冲区满时等待 */
#define SEGGER_RTT_MODE_BLOCK_IF_FIFO_FULL  2

/* ======== 缓冲区描述符 ======== */

/*************************************************************************
*    @brief        上行缓冲区描述符（目标 -> 主机）
*    @note         J-Link 读取此结构确定缓冲区位置和读写偏移量
*************************************************************************/
typedef struct {
    const char *sName;          /**< 缓冲区名称 (可为 NULL)        */
    char       *pBuffer;       /**< 缓冲区数据存储区指针          */
    unsigned    SizeOfBuffer;  /**< 缓冲区总大小（字节）          */
    volatile unsigned WrOff;   /**< 写偏移（目标 MCU 写入位置）   */
    volatile unsigned RdOff;   /**< 读偏移（J-Link 读取位置）     */
    unsigned    Flags;         /**< 配置标志                      */
} SEGGER_RTT_BUFFER_UP;

/*************************************************************************
*    @brief        下行缓冲区描述符（主机 -> 目标）
*    @note         J-Link 写入此缓冲区，目标 MCU 读取
*************************************************************************/
typedef struct {
    const char *sName;          /**< 缓冲区名称 (可为 NULL)        */
    char       *pBuffer;       /**< 缓冲区数据存储区指针          */
    unsigned    SizeOfBuffer;  /**< 缓冲区总大小（字节）          */
    volatile unsigned WrOff;   /**< 写偏移（J-Link 写入位置）     */
    volatile unsigned RdOff;   /**< 读偏移（目标 MCU 读取位置）   */
    unsigned    Flags;         /**< 配置标志                      */
} SEGGER_RTT_BUFFER_DOWN;

/* ======== RTT 控制块 ======== */

/*************************************************************************
*    @brief        RTT 控制块结构体
*    @note         开头 16 字节为标识字符串 "SEGGER RTT"，
*                 J-Link 通过扫描 RAM 查找此签名定位控制块。
*                 紧接标识后为缓冲区和通道计数。
*************************************************************************/
typedef struct {
    char                    acID[16];          /**< "SEGGER RTT\0\0\0\0\0\0"     */
    int                     MaxNumUpBuffers;   /**< 上行缓冲区数量 (>= 1)        */
    int                     MaxNumDownBuffers; /**< 下行缓冲区数量 (>= 1)        */
    SEGGER_RTT_BUFFER_UP    aUp[1];            /**< 上行缓冲区数组               */
    SEGGER_RTT_BUFFER_DOWN  aDown[1];          /**< 下行缓冲区数组               */
} SEGGER_RTT_CB;

/* ======== API 声明 ======== */

/*************************************************************************
*    @brief        初始化 SEGGER RTT
*    @param        None
*    @retval       None
*    @note         设置控制块签名 "SEGGER RTT"、配置缓冲区和通道计数。
*                 必须在任何 SEGGER_RTT_Write 调用之前调用。
*                 应在 main() 的最早期初始化阶段调用，时钟配置之后即可。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
void SEGGER_RTT_Init(void);

/*************************************************************************
*    @brief        向 RTT 通道写入数据
*    @param        BufferIndex 上行通道索引 (0 为 printf 通道)
*    @param        pBuffer     源数据指针
*    @param        NumBytes    要写入的字节数
*    @retval       实际写入的字节数
*    @note         非阻塞写入：缓冲区空间不足时截断。
*                 多字节写入非原子操作，不应在 ISR 中调用。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
unsigned SEGGER_RTT_Write(unsigned BufferIndex, const char *pBuffer,
                          unsigned NumBytes);

/*************************************************************************
*    @brief        通过 RTT 通道输出格式化字符串
*    @param        BufferIndex 上行通道索引 (0 为 printf 通道)
*    @param        sFormat     printf 风格格式化字符串
*    @param        ...         可变参数列表
*    @retval       实际写入的字节数
*    @note         内部使用静态缓冲区格式化后调用 SEGGER_RTT_Write。
*                 格式化缓冲区大小由 RTT_PRINTF_BUF_SIZE 定义（默认 256）。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
int SEGGER_RTT_printf(unsigned BufferIndex, const char *sFormat, ...);

#ifdef __cplusplus
}
#endif

#endif /* SEGGER_RTT_H */
