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
CB2 固件使用 SEGGER RTT 进行 J-Link 实时日志输出。
本文件为 RTT 的板级配置（缓冲区大小）。
*/

#ifndef SEGGER_RTT_CONF_H
#define SEGGER_RTT_CONF_H

/* 上行缓冲区大小（目标 -> 主机），用于 printf 输出 */
#define BUFFER_SIZE_UP      (4096)

/* 下行缓冲区大小（主机 -> 目标），不常用 */
#define BUFFER_SIZE_DOWN    (16)

/* 默认写入模式：非阻塞，缓冲区满时跳过新数据，避免 RTT 写阻塞引起 IWDG 复位 */
#define SEGGER_RTT_MODE_DEFAULT  SEGGER_RTT_MODE_NO_BLOCK_SKIP

#endif /* SEGGER_RTT_CONF_H */
