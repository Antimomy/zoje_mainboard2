/*
                   _ooOoo_
                  o8888888o
                  88" . "88
                  (| -_- |)
                  O\  =  /O
               ____/`---'\____
             .'  \\|     |//  `.
            /  \\|||  :  |||//  \
           /  _||||| -:- |||||-  \
           |   | \\\  -  /// |   |
           | \_|  ''\---/''  |   |
           \  .-\__  `-`  ___/-. /
         ___`. .'  /--.--\  `. . __
      ."" '<  `.___\_<|>_/___.'  >'"".
     | | :  `- \`.;`\ _ /`;.`/ - ` : | |
     \  \ `-.   \_ __\ /__ _/   .-` /  /
======`-.____`-.___\_____/___.-`____.-'======
                   `=---='
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
            佛祖保佑       永无BUG
*/

#ifndef __COMMON_H__
#define __COMMON_H__

#include "bsp.h"

#include "FreeRTOS.h"
#include "queue.h"

#define APP_THREAD_NAME_LEN (configMAX_TASK_NAME_LEN)

/* 任务堆栈大小 */
#define APP_THREAD_STACK_CREATE (configMINIMAL_STACK_SIZE * 3U) /* 应用创建任务 */

/* 任务优先级，数字越小优先级越高 */
#define APP_THREAD_CREATE_PRIORITY (tskIDLE_PRIORITY + 1U) /* 应用创建任务优先级 */

#endif /* __COMMON_H__ */
