#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "gd32f30x.h"
#include <stdint.h>

extern uint32_t SystemCoreClock;

/* ======== 基础配置项 ======== */

#define configUSE_PREEMPTION                    1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configUSE_TICKLESS_IDLE                 0
#define configCPU_CLOCK_HZ                      (SystemCoreClock)
#define configTICK_RATE_HZ                      1000U
#define configMAX_PRIORITIES                    32U
#define configMINIMAL_STACK_SIZE                128U
#define configMAX_TASK_NAME_LEN                 16U
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_TASK_NOTIFICATIONS            1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES   1U
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_ALTERNATIVE_API               0
#define configQUEUE_REGISTRY_SIZE               8U
#define configUSE_QUEUE_SETS                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_NEWLIB_REENTRANT              0
#define configENABLE_BACKWARD_COMPATIBILITY     0
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 0U
#define configSTACK_DEPTH_TYPE                  uint16_t
#define configMESSAGE_BUFFER_LENGTH_TYPE        size_t

/* ======== 内存分配相关定义 ======== */

#define configSUPPORT_STATIC_ALLOCATION           0
#define configSUPPORT_DYNAMIC_ALLOCATION          1
#define configTOTAL_HEAP_SIZE                     ((size_t)(39U * 1024U))
#define configAPPLICATION_ALLOCATED_HEAP          0
#define configSTACK_ALLOCATION_FROM_SEPARATE_HEAP 0

/* ======== 钩子函数相关定义 ======== */

#define configUSE_IDLE_HOOK                1
#define configUSE_TICK_HOOK                0
#define configCHECK_FOR_STACK_OVERFLOW     2
#define configUSE_MALLOC_FAILED_HOOK       1
#define configUSE_DAEMON_TASK_STARTUP_HOOK 0

/* ======== 运行时间和任务状态统计相关定义 ======== */

#define configGENERATE_RUN_TIME_STATS 0
#define configUSE_TRACE_FACILITY             1
#define configUSE_STATS_FORMATTING_FUNCTIONS 1

/* ======== 协程相关定义 ======== */

#define configUSE_CO_ROUTINES           0
#define configMAX_CO_ROUTINE_PRIORITIES 2U

/* ======== 软件定时器相关定义 ======== */

#define configUSE_TIMERS             1
#define configTIMER_TASK_PRIORITY    ((configMAX_PRIORITIES - 1U))
#define configTIMER_QUEUE_LENGTH     5U
#define configTIMER_TASK_STACK_DEPTH (configMINIMAL_STACK_SIZE * 2U)

/* ======== 可选函数使能 ======== */

#define INCLUDE_vTaskPrioritySet            1
#define INCLUDE_uxTaskPriorityGet           1
#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskSuspend                1
#define INCLUDE_xResumeFromISR              1
#define INCLUDE_vTaskDelayUntil             1
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_xTaskGetSchedulerState      1
#define INCLUDE_xTaskGetCurrentTaskHandle   1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_xTaskGetIdleTaskHandle      1
#define INCLUDE_eTaskGetState               1
#define INCLUDE_xEventGroupSetBitFromISR    1
#define INCLUDE_xTimerPendFunctionCall      1
#define INCLUDE_xTaskAbortDelay             1
#define INCLUDE_xTaskGetHandle              1
#define INCLUDE_xTaskResumeFromISR          1

/* ======== 中断嵌套行为配置 ======== */

#ifdef __NVIC_PRIO_BITS
#define configPRIO_BITS __NVIC_PRIO_BITS
#else
#define configPRIO_BITS 4
#endif

#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY      15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configKERNEL_INTERRUPT_PRIORITY              (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY         (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_API_CALL_INTERRUPT_PRIORITY        configMAX_SYSCALL_INTERRUPT_PRIORITY

/* ======== FreeRTOS 中断服务函数映射 ======== */

#define xPortPendSVHandler  PendSV_Handler
#define vPortSVCHandler     SVC_Handler
#define xPortSysTickHandler SysTick_Handler

/* ======== 任务优先级定义(数值越大优先级越高) ======== */

#define TASK_PRIO_EMERGENCY      (6U)
#define TASK_PRIO_RS485_RX       (5U)
#define TASK_PRIO_OTA            (5U)
#define TASK_PRIO_PROTOCOL       (4U)
#define TASK_PRIO_MOTOR_CTRL     (4U)
#define TASK_PRIO_AUTONOMOUS     (4U)
#define TASK_PRIO_MODBUS         (3U)
#define TASK_PRIO_ADC            (3U)
#define TASK_PRIO_PRINTER        (2U)
#define TASK_PRIO_PRINT          (3U)
#define TASK_PRIO_SENSOR         (2U)
#define TASK_PRIO_COMM_LOSS      (2U)
#define TASK_PRIO_IDLE           (0U)

/* ======== 任务栈大小定义(单位:字,1字=4字节) ======== */

#define TASK_STACK_EMERGENCY     (configMINIMAL_STACK_SIZE * 1U)        /*  512B */
#define TASK_STACK_ADC           (configMINIMAL_STACK_SIZE * 1U)        /*  512B */
#define TASK_STACK_SENSOR        (configMINIMAL_STACK_SIZE * 3U)        /* 1536B, MODBUS读需~550B栈 */
#define TASK_STACK_COMM_LOSS     (configMINIMAL_STACK_SIZE / 2U)        /*  256B */
#define TASK_STACK_IDLE          (configMINIMAL_STACK_SIZE / 2U)        /*  256B */
#define TASK_STACK_PRINTER       (configMINIMAL_STACK_SIZE * 3U / 2U)   /*  768B */
#define TASK_STACK_PRINT         (configMINIMAL_STACK_SIZE * 4U)        /* 2048B */
#define TASK_STACK_RS485_RX      (configMINIMAL_STACK_SIZE * 2U)        /* 1024B */
#define TASK_STACK_MOTOR_CTRL    (configMINIMAL_STACK_SIZE * 2U)        /* 1024B */
#define TASK_STACK_MODBUS        (configMINIMAL_STACK_SIZE * 2U)        /* 1024B */
#define TASK_STACK_OTA           (configMINIMAL_STACK_SIZE * 2U)        /* 1024B */
#define TASK_STACK_PROTOCOL      (configMINIMAL_STACK_SIZE * 4U)        /* 2048B */
#define TASK_STACK_AUTONOMOUS    (configMINIMAL_STACK_SIZE * 3U)        /* 1536B */

/* ======== 断言 ======== */

void vAssertCalled(const char *file, int line);

#define configASSERT(x)            \
    if ((x) == 0)                  \
    {                              \
        vAssertCalled(__FILE__, __LINE__); \
    }

#endif /* FREERTOS_CONFIG_H */
