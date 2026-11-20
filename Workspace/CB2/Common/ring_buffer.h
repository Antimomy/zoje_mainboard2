#ifndef __RING_BUFFER_H__
#define __RING_BUFFER_H__

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

#define RING_BUFFER_DEFAULT_SIZE    512U

/* ======== 结构体/类型定义 ======== */

/*************************************************************************
*    @brief        环形缓冲区结构体
*    @note         单生产者单消费者场景线程安全（无需锁）
*                  多生产者或多消费者场景需外部同步
**************************************************************************
*/
typedef struct {
    uint8_t *buffer;       /* 数据缓冲区指针 */
    uint16_t size;         /* 缓冲区总大小 */
    uint16_t head;         /* 写指针（生产者） */
    uint16_t tail;         /* 读指针（消费者） */
} ring_buffer_t;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化环形缓冲区
*    @param        rb   环形缓冲区实例指针
*    @param        buf  数据存储区指针
*    @param        size 缓冲区大小
*    @retval       None
*    @note         调用者负责分配 buf 内存
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void ring_buffer_init(ring_buffer_t *rb, uint8_t *buf, uint16_t size);

/*************************************************************************
*    @brief        获取缓冲区中可读取的字节数
*    @param        rb   环形缓冲区实例指针
*    @retval       可读取字节数
*    @note         None
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint16_t ring_buffer_available(ring_buffer_t *rb);

/*************************************************************************
*    @brief        获取缓冲区可写入的空闲字节数
*    @param        rb   环形缓冲区实例指针
*    @retval       可写入字节数
*    @note         实际可写入 = size - 1 - available（保留一个空位区分空/满）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint16_t ring_buffer_free(ring_buffer_t *rb);

/*************************************************************************
*    @brief        向缓冲区写入一个字节
*    @param        rb    环形缓冲区实例指针
*    @param        byte  待写入的字节
*    @retval       None
*    @note         缓冲区满时丢弃数据（静默丢弃）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void ring_buffer_put(ring_buffer_t *rb, uint8_t byte);

/*************************************************************************
*    @brief        从缓冲区读取一个字节
*    @param        rb   环形缓冲区实例指针
*    @retval       读取到的字节（缓冲区空时返回 0）
*    @note         调用前应先检查 ring_buffer_available() > 0
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t ring_buffer_get(ring_buffer_t *rb);

/*************************************************************************
*    @brief        重置环形缓冲区（清空数据）
*    @param        rb   环形缓冲区实例指针
*    @retval       None
*    @note         将读写指针均重置为 0，不清除缓冲区内容
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void ring_buffer_reset(ring_buffer_t *rb);

/*************************************************************************
*    @brief        查看缓冲区中指定偏移处的字节（不取出）
*    @param        rb     环形缓冲区实例指针
*    @param        offset 偏移量（从 tail 开始计数）
*    @retval       指定位置的字节
*    @note         offset 必须 < ring_buffer_available()
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t ring_buffer_peek(ring_buffer_t *rb, uint16_t offset);

#ifdef __cplusplus
}
#endif

#endif /* __RING_BUFFER_H__ */
