#include "bsp.h"
#include "FreeRTOS.h"
#include "task.h"

static TaskHandle_t app_task_create_handle = NULL;

/*************************************************************************
*    @brief         Application bootstrap task
*    @param         None
*    @retval        None
*    @note          按依赖顺序初始化所有模块
*    @author        HarryWang
*    @date          2025/10/30
**************************************************************************
*/
static void app_task_create(void *params)
{
    (void)params;

    debug_info("main: bootstrap complete");
    vTaskDelete(NULL);
}

/*************************************************************************
*    @brief         main函数
*    @param         None
*    @retval        None
*    @note          None
*    @author        HarryWang
*    @date          2025/10/30
**************************************************************************
*/
int main(void)
{
    BaseType_t status;

    bsp_init();

    status = xTaskCreate(app_task_create, "AppTaskCreate", (configMINIMAL_STACK_SIZE * 3U), NULL, (tskIDLE_PRIORITY + 1U), &app_task_create_handle);
    if (status == pdPASS) {
        vTaskStartScheduler();
        debug_error("Scheduler start failed");
    } else {
        debug_error("AppTaskCreate create failed (%ld)", (long)status);
    }

    while (1) {
        /* 正常情况下不会执行到这里 */
    }
}

/*************************************************************************
*    @brief         FreeRTOS堆栈溢出钩子
*    @param         xTask: 任务句柄
*    @param         pcTaskName: 任务名称
*    @retval        None
*    @note          None
*    @author        HarryWang
*    @date          2025/10/30
**************************************************************************
*/
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    debug_error("Stack overflow in task: %s", pcTaskName);
    while (1) {
        /* 堆栈溢出，系统无法继续运行 */
    }
}

/*************************************************************************
*    @brief         FreeRTOS内存分配失败钩子
*    @param         None
*    @retval        None
*    @note          当pvPortMalloc失败时调用此函数
*    @author        HarryWang
*    @date          2025/10/30
**************************************************************************
*/
void vApplicationMallocFailedHook(void)
{
    extern size_t xPortGetFreeHeapSize(void);
    extern size_t xPortGetMinimumEverFreeHeapSize(void);
    extern void vPortGetHeapStats(HeapStats_t * pxHeapStats);

    size_t free_heap = xPortGetFreeHeapSize();
    size_t min_free_heap = xPortGetMinimumEverFreeHeapSize();
    size_t total_heap = configTOTAL_HEAP_SIZE;
    size_t used_heap = total_heap - free_heap;
    size_t min_used_heap = total_heap - min_free_heap;
    float free_percent = (float)free_heap * 100.0f / (float)total_heap;
    float min_free_percent = (float)min_free_heap * 100.0f / (float)total_heap;
    HeapStats_t heap_stats;

    debug_error("Malloc failed! Free heap: %lu bytes, Min ever free: %lu bytes", free_heap, min_free_heap);
    vPortGetHeapStats(&heap_stats);

    debug_info("========== Heap Memory Analysis ==========");
    debug_info("Total Heap Size: %lu bytes (%lu KB)", total_heap, total_heap / 1024);
    debug_info("Current Free: %lu bytes (%lu KB, %.1f%%)", free_heap, free_heap / 1024, free_percent);
    debug_info("Current Used: %lu bytes (%lu KB, %.1f%%)", used_heap, used_heap / 1024, 100.0f - free_percent);
    debug_info("Min Ever Free: %lu bytes (%lu KB, %.1f%%)", min_free_heap, min_free_heap / 1024, min_free_percent);
    debug_info("Min Ever Used: %lu bytes (%lu KB, %.1f%%)", min_used_heap, min_used_heap / 1024, 100.0f - min_free_percent);
    debug_info("Largest Free Block: %lu bytes", heap_stats.xSizeOfLargestFreeBlockInBytes);
    debug_info("Smallest Free Block: %lu bytes", heap_stats.xSizeOfSmallestFreeBlockInBytes);
    debug_info("Number of Free Blocks: %lu", heap_stats.xNumberOfFreeBlocks);
    debug_info("Successful Allocations: %lu", heap_stats.xNumberOfSuccessfulAllocations);
    debug_info("Successful Frees: %lu", heap_stats.xNumberOfSuccessfulFrees);
    debug_info("===========================================");

    if (free_percent < 10.0f) {
        debug_warning("Heap memory is critically low! Only %.1f%% free", free_percent);
    } else if (free_percent < 20.0f) {
        debug_warning("Heap memory is low! Only %.1f%% free", free_percent);
    }

    if (min_free_percent < 5.0f) {
        debug_error("Heap memory has been critically low! Min ever free: %.1f%%", min_free_percent);
    }

    while (1) {
    }
}
