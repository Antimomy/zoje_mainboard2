#include "ring_buffer.h"

/* ======== 公有函数实现 ======== */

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
void ring_buffer_init(ring_buffer_t *rb, uint8_t *buf, uint16_t size)
{
    if ((rb == NULL) || (buf == NULL) || (size == 0U)) {
        return;
    }

    rb->buffer = buf;
    rb->size   = size;
    rb->head   = 0U;
    rb->tail   = 0U;
}

/*************************************************************************
*    @brief        获取缓冲区中可读取的字节数
*    @param        rb   环形缓冲区实例指针
*    @retval       可读取字节数
*    @note         None
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint16_t ring_buffer_available(ring_buffer_t *rb)
{
    if (rb == NULL) {
        return 0U;
    }

    if (rb->head >= rb->tail) {
        return (rb->head - rb->tail);
    } else {
        return (rb->size - rb->tail + rb->head);
    }
}

/*************************************************************************
*    @brief        获取缓冲区可写入的空闲字节数
*    @param        rb   环形缓冲区实例指针
*    @retval       可写入字节数
*    @note         实际可写入 = size - 1 - available（保留一个空位区分空/满）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint16_t ring_buffer_free(ring_buffer_t *rb)
{
    uint16_t available;

    if (rb == NULL) {
        return 0U;
    }

    available = ring_buffer_available(rb);

    /* 保留一个字节避免 head == tail 时的空/满歧义 */
    return (rb->size - 1U - available);
}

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
void ring_buffer_put(ring_buffer_t *rb, uint8_t byte)
{
    uint16_t next_head;

    if (rb == NULL) {
        return;
    }

    next_head = rb->head + 1U;
    if (next_head >= rb->size) {
        next_head = 0U;
    }

    /* 缓冲区满，丢弃新数据 */
    if (next_head == rb->tail) {
        return;
    }

    rb->buffer[rb->head] = byte;
    rb->head = next_head;
}

/*************************************************************************
*    @brief        从缓冲区读取一个字节
*    @param        rb   环形缓冲区实例指针
*    @retval       读取到的字节（缓冲区空时返回 0）
*    @note         调用前应先检查 ring_buffer_available() > 0
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t ring_buffer_get(ring_buffer_t *rb)
{
    uint8_t byte;
    uint16_t next_tail;

    if (rb == NULL) {
        return 0U;
    }

    /* 缓冲区空，返回 0 */
    if (rb->head == rb->tail) {
        return 0U;
    }

    byte = rb->buffer[rb->tail];

    next_tail = rb->tail + 1U;
    if (next_tail >= rb->size) {
        next_tail = 0U;
    }
    rb->tail = next_tail;

    return byte;
}

/*************************************************************************
*    @brief        重置环形缓冲区（清空数据）
*    @param        rb   环形缓冲区实例指针
*    @retval       None
*    @note         将读写指针均重置为 0，不清除缓冲区内容
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void ring_buffer_reset(ring_buffer_t *rb)
{
    if (rb == NULL) {
        return;
    }

    rb->head = 0U;
    rb->tail = 0U;
}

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
uint8_t ring_buffer_peek(ring_buffer_t *rb, uint16_t offset)
{
    uint16_t pos;

    if (rb == NULL) {
        return 0U;
    }

    /* 检查偏移量是否有效 */
    if (offset >= ring_buffer_available(rb)) {
        return 0U;
    }

    pos = rb->tail + offset;
    if (pos >= rb->size) {
        pos -= rb->size;
    }

    return rb->buffer[pos];
}
