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
CB2 固件最小 SEGGER RTT 实现。
提供 Init / Write 两个核心函数。printf 功能由 SEGGER_RTT_printf.c 单独实现。
RTT 控制块放在全局 .bss 段中，J-Link 通过扫描 RAM 查找签名定位。
*/

#include "SEGGER_RTT.h"
#include "SEGGER_RTT_Conf.h"

#include <string.h>

/* ======== 上行缓冲区数据存储区 ======== */

static char _acUpBuffer[BUFFER_SIZE_UP];

/* ======== 下行缓冲区数据存储区 ======== */

static char _acDownBuffer[BUFFER_SIZE_DOWN];

/* ======== RTT 控制块（全局变量） ======== */

/*************************************************************************
*    @brief        RTT 控制块全局实例
*    @note         此变量必须位于 RAM 中且不被初始化覆盖。
*                 J-Link 通过扫描 RAM 查找 "SEGGER RTT" 字符串定位此结构。
*                 当前实现为普通全局变量（零初始化段），
*                 复位后 WrOff/RdOff 归零，行为与预期一致。
*************************************************************************/
static SEGGER_RTT_CB _SEGGER_RTT;

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 SEGGER RTT
*    @param        None
*    @retval       None
*    @note         1. 设置控制块签名字符串 "SEGGER RTT"
*                 2. 配置上行/下行缓冲区数量和缓冲区指针
*                 3. 写偏移和读偏移初始化为 0
*                 必须在任何 SEGGER_RTT_Write 调用之前调用。
*                 通常在 main() 时钟配置之后立即调用。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
void SEGGER_RTT_Init(void)
{
    /* 设置签名字符串 "SEGGER RTT" + 6 字节 '\0' 填充 */
    (void)memcpy((void *)_SEGGER_RTT.acID, "SEGGER RTT", 10U);

    /* 填充剩余 6 字节为 '\0' */
    _SEGGER_RTT.acID[10] = '\0';
    _SEGGER_RTT.acID[11] = '\0';
    _SEGGER_RTT.acID[12] = '\0';
    _SEGGER_RTT.acID[13] = '\0';
    _SEGGER_RTT.acID[14] = '\0';
    _SEGGER_RTT.acID[15] = '\0';

    /* 通道计数 */
    _SEGGER_RTT.MaxNumUpBuffers   = 1;
    _SEGGER_RTT.MaxNumDownBuffers = 1;

    /* 上行通道 0 配置 */
    _SEGGER_RTT.aUp[0].sName        = "Terminal";
    _SEGGER_RTT.aUp[0].pBuffer      = _acUpBuffer;
    _SEGGER_RTT.aUp[0].SizeOfBuffer = BUFFER_SIZE_UP;
    _SEGGER_RTT.aUp[0].WrOff        = 0U;
    _SEGGER_RTT.aUp[0].RdOff        = 0U;
    _SEGGER_RTT.aUp[0].Flags        = SEGGER_RTT_MODE_NO_BLOCK_SKIP;

    /* 下行通道 0 配置 */
    _SEGGER_RTT.aDown[0].sName        = "Terminal";
    _SEGGER_RTT.aDown[0].pBuffer      = _acDownBuffer;
    _SEGGER_RTT.aDown[0].SizeOfBuffer = BUFFER_SIZE_DOWN;
    _SEGGER_RTT.aDown[0].WrOff        = 0U;
    _SEGGER_RTT.aDown[0].RdOff        = 0U;
    _SEGGER_RTT.aDown[0].Flags        = 0U;
}

/*************************************************************************
*    @brief        向 RTT 通道写入数据
*    @param        BufferIndex 上行通道索引 (0 为 printf 通道)
*    @param        pBuffer     源数据指针
*    @param        NumBytes    要写入的字节数
*    @retval       实际写入的字节数
*    @note         环形缓冲区写入逻辑：
*                 1. 参数校验：NULL/索引越界/零长度快速返回 0
*                 2. 计算当前可写空间 = BufSize - (WrOff - RdOff)
*                 3. 若空间不足，截断 NumBytes
*                 4. 从 WrOff 位置开始写入，自动回绕
*                 5. 更新 WrOff
*                 多字节写入非原子操作，不应在 ISR 上下文中调用。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
unsigned SEGGER_RTT_Write(unsigned BufferIndex, const char *pBuffer,
                          unsigned NumBytes)
{
    unsigned int rdOff;
    unsigned int wrOff;
    unsigned int numFree;
    unsigned int numToWrite;
    unsigned int rem;
    unsigned int i;
    char *pData;
    unsigned int size;

    /* 参数校验 */
    if ((pBuffer == NULL) || (NumBytes == 0U)) {
        return 0U;
    }

    if (BufferIndex >= (unsigned int)_SEGGER_RTT.MaxNumUpBuffers) {
        return 0U;
    }

    pData = _SEGGER_RTT.aUp[BufferIndex].pBuffer;
    size  = _SEGGER_RTT.aUp[BufferIndex].SizeOfBuffer;

    if ((pData == NULL) || (size == 0U)) {
        return 0U;
    }

    /* 读取当前的读/写偏移 */
    wrOff = _SEGGER_RTT.aUp[BufferIndex].WrOff;
    rdOff = _SEGGER_RTT.aUp[BufferIndex].RdOff;

    /* 计算可用空间 */
    if (wrOff >= rdOff) {
        /* 简单情况: WrOff >= RdOff */
        /* 可用空间 = (size - 1) - (wrOff - rdOff) */
        /* 始终保留 1 字节以防止满/空状态混淆 */
        numFree = (size - 1U) - (wrOff - rdOff);
    } else {
        /* WrOff < RdOff: 环形缓冲区回绕 */
        numFree = rdOff - wrOff - 1U;
    }

    /* 确定实际写入字节数 */
    numToWrite = (NumBytes > numFree) ? numFree : NumBytes;
    if (numToWrite == 0U) {
        return 0U;
    }

    /* 写入数据到环形缓冲区 */
    rem = size - wrOff;
    if (numToWrite > rem) {
        /* 写入会跨越缓冲区末尾，分两段写入 */
        for (i = 0U; i < rem; i++) {
            pData[wrOff + i] = pBuffer[i];
        }
        for (i = 0U; i < (numToWrite - rem); i++) {
            pData[i] = pBuffer[rem + i];
        }
    } else {
        /* 单段写入 */
        for (i = 0U; i < numToWrite; i++) {
            pData[wrOff + i] = pBuffer[i];
        }
    }

    /* 更新写偏移 */
    _SEGGER_RTT.aUp[BufferIndex].WrOff = (wrOff + numToWrite) % size;

    return numToWrite;
}
