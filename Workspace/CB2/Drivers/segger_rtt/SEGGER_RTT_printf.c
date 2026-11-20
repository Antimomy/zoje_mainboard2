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
SEGGER RTT 格式化输出实现。
提供 SEGGER_RTT_printf() 函数，支持标准 printf 格式的日志输出。
内部使用 vsnprintf 将格式化字符串写入静态缓冲区，再调用 SEGGER_RTT_Write 输出。
*/

#include "SEGGER_RTT.h"

#include <stdarg.h>
#include <stdio.h>

/* ======== 宏定义 ======== */

/** 格式化缓冲区大小 */
#define RTT_PRINTF_BUF_SIZE     (256U)

/* ======== 静态缓冲区 ======== */

/** 格式化用静态缓冲区（非线程安全，但嵌入式项目中日志通常单线程调用） */
static char _printf_buf[RTT_PRINTF_BUF_SIZE];

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        通过 RTT 通道输出格式化字符串
*    @param        BufferIndex 上行通道索引 (0 为 printf 通道)
*    @param        sFormat     printf 风格格式化字符串
*    @param        ...         可变参数列表
*    @retval       实际写入的字节数
*    @note         1. 内部使用 vsnprintf 格式化到静态缓冲区（256 字节）
*                 2. 格式化结果超出缓冲区时自动截断
*                 3. 格式化完成后调用 SEGGER_RTT_Write 输出
*                 4. 非线程安全：静态缓冲区在单线程日志场景下无需加锁
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
int SEGGER_RTT_printf(unsigned BufferIndex, const char *sFormat, ...)
{
    int      ret;
    unsigned numWritten;
    va_list  args;

    if (sFormat == NULL) {
        return 0;
    }

    /* 格式化到静态缓冲区 */
    va_start(args, sFormat);
    ret = vsnprintf(_printf_buf, RTT_PRINTF_BUF_SIZE, sFormat, args);
    va_end(args);

    /* vsnprintf 返回负数表示错误 */
    if (ret < 0) {
        return 0;
    }

    /* 计算实际可写入的字节数（不超过缓冲区容量-1） */
    if ((unsigned int)ret >= RTT_PRINTF_BUF_SIZE) {
        ret = (int)(RTT_PRINTF_BUF_SIZE - 1U);
    }

    /* 通过 RTT 发送 */
    numWritten = SEGGER_RTT_Write(BufferIndex, _printf_buf,
                                  (unsigned int)ret);

    return (int)numWritten;
}
