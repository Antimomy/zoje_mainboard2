#ifndef BSP_H
#define BSP_H

#include "gd32f30x.h"
#include <stdio.h>
#include <stdint.h>
#include <SEGGER_RTT.h>
#include <stdarg.h>   // 用于va_list, va_start, va_end

/*************************************************************************
*		                          FreeRTOS	
**************************************************************************
*/

/* 请在下方添加bsp相关头文件 */

/*************************************************************************
*		                          变量声明	
**************************************************************************
*/

#define SOFTWARE_VERSION "0.1.3"
#define HARDWARE_VERSION "1.0.0"

#define IWDG_START             1
#define JSCOPE_ENABLE          0
#define JSCOPE_BUFFER_SIZE     256
#define DEBUG_INFO_PADDING     70
#define DEBUG_INFO_BUFFER_SIZE 200

/* 开关全局中断的宏 */
#define ENABLE_INT()  __set_PRIMASK(0) /* 使能全局中断 */
#define DISABLE_INT() __set_PRIMASK(1) /* 禁止全局中断 */

/* 返回值 */
#define TC_ERROR   0
#define TC_SUCCESS 1

#if JSCOPE_ENABLE == 1
//存放JScope数据的结构体
typedef struct {
    // 请按照JScope_Format的格式定义数据
    uint16_t data1;
    uint16_t data2;
    uint16_t data3;
    uint16_t data4;
} JScope_data;
extern JScope_data JScope_Data;
#endif

/*************************************************************************
*		                          函数声明	
**************************************************************************
*/

void bsp_init(void);
void iwdg_config(uint8_t time);
void iwdg_reload_counter(void);
void bsp_show_logo(void);

/* 内部函数声明 */
void debug_info_internal(const char *file, int line, const char *format, ...);
void debug_warning_internal(const char *file, int line, const char *format, ...);
void debug_error_internal(const char *file, int line, const char *format, ...);

/* 带文件名和行号的宏定义 */
#define debug_info(format, ...)    debug_info_internal(__FILE__, __LINE__, format, ##__VA_ARGS__)
#define debug_warning(format, ...) debug_warning_internal(__FILE__, __LINE__, format, ##__VA_ARGS__)
#define debug_error(format, ...)   debug_error_internal(__FILE__, __LINE__, format, ##__VA_ARGS__)

void segger_rtt_rec_process(void);
#if JSCOPE_ENABLE == 1
void segger_rtt_wave(JScope_data *data);
#endif

#endif   // __BSP_H
