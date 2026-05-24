#include "bsp.h"

#include "FreeRTOS.h"
#include "task.h"

#include <stdio.h>

/*************************************************************************
*		                          变量声明	
**************************************************************************
*/

#if JSCOPE_ENABLE == 1
#include <string.h>
char JScope_Buffer[JScope_Buffer_Size];
/**
     * t4 32位时间戳
     * i1 有符号8位整型
     * i2 有符号16位整型
     * i4 有符号32位整型
     * u1 无符号8位整型
     * u2 无符号16位整型
     * u4 无符号32位整型
     * exp:JScope_t4u1i4
     * 表示数据包格式为 32 位时间戳， 8 位无符号数和 32 位有符号数组成。并且数据顺序也是按照这个排列。
     */
char JScope_Format[] = "JScope_u2u2u2u2";
JScope_data JScope_Data;
#endif

/*************************************************************************
*	@brief 		BSP初始化
*	@param 		None
*	@retval		None
*	@note  		None
*	@author		HarryWang
*	@date  		2024/11/13
**************************************************************************
*/
void bsp_init(void)
{
    nvic_vector_table_set(NVIC_VECTTAB_FLASH, 0x2000);   // 中断向量表重映射
    nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);    // 设置16级抢占优先级，0级响应优先级，注意FreeRTOS中可控制抢占优先级为5-15级

    // 初始化SEGGER_RTT
    SEGGER_RTT_ConfigUpBuffer(0, "RTTUP", NULL, 0, SEGGER_RTT_MODE_NO_BLOCK_SKIP);     /* 配置通道0，上行配置*/
    SEGGER_RTT_ConfigDownBuffer(0, "RTTDOWN", NULL, 0, SEGGER_RTT_MODE_NO_BLOCK_SKIP); /* 配置通道0，下行配置*/

    // 若使用JScope则初始化
#if JSCOPE_ENABLE == 1
    SEGGER_RTT_ConfigUpBuffer(1, JScope_Format, JScope_Buffer, JScope_Buffer_Size, SEGGER_RTT_MODE_NO_BLOCK_SKIP);   // 通道1为JScope
#endif
    // 初始化看门狗
#if IWDG_START == 1
    iwdg_config(20);
#endif

    bsp_show_logo();
}

/*************************************************************************
*	@brief  	独立看门狗配置  
*	@param  	time: 看门狗超时时间，单位为秒
*	@return 	void
*	@note   	None
*	@author 	HarryWang
*	@date   	2024/07/18
**************************************************************************
*/
void iwdg_config(uint8_t time)
{
    uint32_t delay_time = 0;

    if (time >= 26) {
        time = 26;
    }

    delay_time = time * 157;
    fwdgt_config(delay_time, FWDGT_PSC_DIV256);

    fwdgt_counter_reload();
    fwdgt_write_disable();   //保护机制建议添加
    fwdgt_enable();
}

/*************************************************************************
*	@brief  	喂狗
*	@param  	void
*	@return 	void
*	@note   	None
*	@author 	HarryWang
*	@date   	2024/07/18
**************************************************************************
*/
void iwdg_reload_counter(void)
{
    /* uncock fwdgt write protect*/
    fwdgt_write_enable();   //保护机制建议添加
    fwdgt_counter_reload();
}

/*************************************************************************
*	@brief  	Debug信息输出
*	@param  	file: 文件名
*	@param  	line: 行号
*	@param  	format: 输出格式
*	@return 	void
*	@note   	最大输出长度为256字节，超出部分会被截断
*	@author 	HarryWang
*	@date   	2024/09/08
**************************************************************************
*/
void debug_info_internal(const char *file, int line, const char *format, ...)
{
    va_list args;
    int len;
    char buffer[256] = {0};
    va_start(args, format);
    len = vsnprintf(buffer, sizeof(buffer), format, args);
    if (len > 0) {
        SEGGER_RTT_printf(0, RTT_CTRL_TEXT_GREEN "[I] : %s(%s:%d)\r\n" RTT_CTRL_RESET, buffer, file, line);
    }
    va_end(args);
}

/*************************************************************************
*	@brief  	Debug警告信息输出
*	@param  	file: 文件名
*	@param  	line: 行号
*	@param  	format: 输出格式
*	@return 	void
*	@note   	None
*	@author 	HarryWang
*	@date   	2024/09/08
**************************************************************************
*/
void debug_warning_internal(const char *file, int line, const char *format, ...)
{
    va_list args;
    int len;
    char buffer[256] = {0};
    va_start(args, format);
    len = vsnprintf(buffer, sizeof(buffer), format, args);
    if (len > 0) {
        SEGGER_RTT_printf(0, RTT_CTRL_TEXT_YELLOW "[W] : %s (%s:%d)\r\n" RTT_CTRL_RESET, buffer, file, line);
    }
    va_end(args);
}

/*************************************************************************
*	@brief  	Debug错误信息输出
*	@param  	file: 文件名
*	@param  	line: 行号
*	@param  	format: 输出格式
*	@return     void
*	@note   	None
*	@author 	HarryWang
*	@date   	2024/09/08
**************************************************************************
*/
void debug_error_internal(const char *file, int line, const char *format, ...)
{
    va_list args;
    int len;
    char buffer[256] = {0};
    va_start(args, format);
    len = vsnprintf(buffer, sizeof(buffer), format, args);
    if (len > 0) {
        SEGGER_RTT_printf(0, RTT_CTRL_TEXT_RED "[E] : %s (%s:%d)\r\n" RTT_CTRL_RESET, buffer, file, line);
    }
    va_end(args);
}

/*************************************************************************
*	@brief  	SEGGER_RTT下行数据处理
*	@param  	void
*	@return 	void
*	@note   	需要在循环中调用，用于处理下行数据
*	@author 	HarryWang
*	@date   	2024/08/20
**************************************************************************
*/
void segger_rtt_rec_process(void)
{
    int GetKey;
    if (SEGGER_RTT_HasKey()) {
        GetKey = SEGGER_RTT_GetKey();
        if (GetKey == '1') {
            /* 在下方添加代码 */
        }
    }
}

#if JSCOPE_ENABLE == 1
/*************************************************************************
*	@brief  	SEGGER_RTT波形数据输出
*	@param  	data: JScope_data结构体指针
*	@return 	void
*	@note   	使用JScope
*	@author 	HarryWang
*	@date   	2024/08/20
**************************************************************************
*/
void segger_rtt_wave(JScope_data *data)
{
    SEGGER_RTT_Write(1, (const char *)data, sizeof(JScope_data));
}
#endif

/*************************************************************************
*	@brief  	重定向printf
*	@param  	ch - character
*	@param  	f - stream
*	@return 	None
*	@note   	重定向至JLink RTT输出
**************************************************************************
*/
int fputc(int ch, FILE *f)
{
    SEGGER_RTT_Write(0, (char *)&ch, 1);
    return ch;
}

/*************************************************************************
*	@brief  	显示Logo
*	@param  	void
*	@return 	void
*	@note   	None
*	@author 	HarryWang
*	@date   	2025/10/16
**************************************************************************
*/
void bsp_show_logo(void)
{
    SEGGER_RTT_printf(0, RTT_CTRL_TEXT_CYAN, "\r\n");
    SEGGER_RTT_printf(0, "----------------------------------\r\n");
    SEGGER_RTT_printf(0, "PPPoE Demo\r\n");
    SEGGER_RTT_printf(0, "Software Version: %s\r\n", SOFTWARE_VERSION);
    SEGGER_RTT_printf(0, "Hardware Version: %s\r\n", HARDWARE_VERSION);
    SEGGER_RTT_printf(0, "By thingcom team 2010 - 2026\r\n");
    SEGGER_RTT_printf(0, "----------------------------------\r\n");
    SEGGER_RTT_printf(0, RTT_CTRL_RESET "\r\n");
}
