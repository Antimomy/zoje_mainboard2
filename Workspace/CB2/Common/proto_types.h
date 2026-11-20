#ifndef __PROTO_TYPES_H__
#define __PROTO_TYPES_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 协议帧常量（V1.1 正式版协议，CHG-016） ======== */

#define FRAME_HEADER        0x68U   /* 帧头 */
#define FRAME_TAIL          0x16U   /* 帧尾 */
#define FRAME_MIN_LEN       9U      /* 最小帧长（数据区为空时: 头+TT+II+SS+TP+DL_H+DL_L+校验+尾） */
#define FRAME_OVERHEAD      9U      /* 帧固定开销（头+TT+II+SS+TP+DL_H+DL_L+校验+尾） */
#define FRAME_BUF_SIZE      1024U   /* 帧缓冲区大小（最长帧 = 9 + 1015 数据区） */
#define FRAME_CONTENT_MAX   (FRAME_BUF_SIZE - FRAME_OVERHEAD)  /* 数据区最大长度 = 1015 */

/* ======== 帧内字段索引（V1.1 正式版协议） ======== */

#define FRAME_IDX_HEADER    0U      /* 帧头 0x68 */
#define FRAME_IDX_DEVICE    1U      /* 目标设备 TT */
#define FRAME_IDX_ID        2U      /* 指令 ID II */
#define FRAME_IDX_SEQ       3U      /* 序列号 SS */
#define FRAME_IDX_TYPE      4U      /* 类型 TP (bit7=ACK请求, bit6-0=帧类别) */
#define FRAME_IDX_DL_H      5U      /* 数据区长度高8位 DL_H */
#define FRAME_IDX_DL_L      6U      /* 数据区长度低8位 DL_L */
#define FRAME_IDX_CONTENT   7U      /* 数据区起始偏移 */

/* ======== 设备地址 ======== */

#define DEV_ADDR_IPC            0x01U   /* 工控机（仅用于控制板回复目标） */
#define DEV_ADDR_CB1            0x02U   /* 控制板1 */
#define DEV_ADDR_CB2            0x04U   /* 控制板2 */
#define DEV_ADDR_BROADCAST_CB12 0x06U   /* CB1 + CB2 广播 */

/* ======== 帧类别 type & 0x7F ======== */

#define FRAME_TYPE_CONTROL      0x01U   /* 控制指令 (IPC -> 板) */
#define FRAME_TYPE_ACK          0x02U   /* ACK (板 -> IPC) */
#define FRAME_TYPE_COMPLETE     0x03U   /* 完成 (板 -> IPC) */
#define FRAME_TYPE_HEARTBEAT_REQ 0x04U  /* 心跳请求 (IPC -> CB1/CB2) */
#define FRAME_TYPE_HEARTBEAT_RSP 0x05U  /* 心跳回复 (CB1/CB2 -> IPC) */
#define FRAME_TYPE_EXCEPTION    0x06U   /* 异常上报 (板 -> IPC) */
#define FRAME_TYPE_EMERGENCY    0x07U   /* 紧急停止 (IPC -> 板) */
#define FRAME_TYPE_OTA_CMD      0x08U   /* OTA 指令 (IPC -> 板) */
#define FRAME_TYPE_OTA_DATA     0x09U   /* OTA 数据 (IPC -> 板) */
#define FRAME_TYPE_OTA_ACK      0x0AU   /* OTA 确认 (板 -> IPC) */
#define FRAME_TYPE_QUERY        0x0CU   /* 查询指令 (IPC -> 板) */

/* ======== ACK 请求标志 bit7 ======== */

#define FRAME_TYPE_ACK_REQUEST  0x80U   /* bit7=1: 发送帧要求 ACK */

/* ======== 指令 ID（CB2 处理，目标=0x04） ======== */

/* ---- 电机类 ---- */
#define CMD_ID_ROTARY_MOTOR     0x10U   /* 转盘电机旋转 */
#define CMD_ID_JOY_MOTOR        0x11U   /* 拨杆电机动作 */
#define CMD_ID_WASTE_WRAP       0x12U   /* 废针包裹电机（还针操作：电机+打印机协同） */
#define CMD_ID_VIB_MOTOR        0x13U   /* 震动电机控制 */
#define CMD_ID_POS_MOTOR        0x14U   /* 定位电机控制 */

/* ---- 配置类 ---- */
#define CMD_ID_SET_PRINT_CODE   0x15U   /* 设置吐纸打印编号序号 */
#define CMD_ID_NEEDLE_DISPENSE  0x16U   /* 领针复合出针 */
#define CMD_ID_PRINTER_CTRL     0x17U   /* 打印机独立控制 */
#define CMD_ID_PRINT_PAUSE      0x18U   /* 暂停打印 */
#define CMD_ID_PRINT_RESUME     0x19U   /* 继续打印 */
#define CMD_ID_WASTE_WRAP_CFG   0x1AU   /* 废针包裹电机参数设置 */
#define CMD_ID_ROTARY_CFG       0x1BU   /* 转盘电机参数设置 (CHG-032: DATA 4B 大端 = 速度 2B RPM + 电流 2B mA, 无方向字段) */
#define CMD_ID_ROTARY_TIMEOUT_CFG  0x1CU   /* 转盘超时配置 (CH0 ZDT) */
#define CMD_ID_POS_JOY_TIMEOUT_CFG 0x1DU   /* POS/JOY超时配置 */
#define CMD_ID_VIB_DURATION_CFG    0x1EU   /* VIB震动时长配置 (DATA 2B 大端, 单位毫秒 10-65534) */
#define CMD_ID_WRAP_PRINT_CYCLE    0x48U   /* 从包针打印端点补全一个周期 (CHG-033: 0x1F -> 0x48, 原值归 CB1 CMD_MOTOR_TIMEOUT_CFG 专段 0x20-0x3F) */

/* ---- 查询类 ---- */
#define CMD_ID_SENSOR_QUERY     0x40U   /* 传感器状态查询 */
#define CMD_ID_PRINTER_QUERY    0x46U   /* 打印机纸张状态查询 */
#define CMD_ID_VERSION_QUERY    0x2AU   /* 固件版本查询 */

/* ---- 调试/测试类 ---- */
#define CMD_ID_POS_TEST         0x50U   /* 定位电机测试 */
#define CMD_ID_JOY_TEST         0x51U   /* 拨杆电机测试 */
#define CMD_ID_VIB_TEST         0x52U   /* 震动电机测试 */
#define CMD_ID_WASTE_AGING      0x53U   /* 废针电机老化 */
#define CMD_ID_DEVICE_AGING     0x54U   /* 设备老化控制 */
#define CMD_ID_NEEDLE_AGING     0x55U   /* 出针老化（跳过落针检测） */
#define CMD_ID_AGING_STOP       0x56U   /* 老化优雅停止（归位到限位1） */

/* ---- OTA 类 ---- */
#define CMD_ID_OTA_ENTER        0x60U   /* 进入 OTA */
#define CMD_ID_OTA_DATA         0x61U   /* OTA 数据块 */
#define CMD_ID_OTA_VERIFY       0x62U   /* OTA 校验应用 */

/* ---- 系统类 ---- */
#define CMD_ID_EMERGENCY_STOP   0xF0U   /* 紧急停止 */
#define CMD_ID_HEARTBEAT_REQ    0xFEU   /* 心跳请求 */
#define CMD_ID_HEARTBEAT_RSP    0xFFU   /* 心跳回复 */

/* ======== 心跳回复数据区（CHG-027） ======== */

#define HEARTBEAT_SRC_CB2       0x04U   /* data[0] 来源标识：固定 0x04（CB2 标识） */
#define HEARTBEAT_STATUS_BUSY   0x01U   /* data[3] STATUS bit0=1: 忙 */
#define HEARTBEAT_STATUS_FAULT  0x02U   /* data[3] STATUS bit1: CHG-028 暂不使用 */
                                        /* bit1 固定为 0，无任何置位路径 */
                                        /* 保留定义仅维持位语义，勿删除/重编号 */

/* ======== 异常码 ======== */

/* 控制板固件主动上报的异常码 */
#define EXC_CB1_COMM_FAIL       0x01U   /* E001 控制板1 通信失败 */
#define EXC_CB2_COMM_FAIL       0x02U   /* E002 控制板2 通信失败 */
#define EXC_ROTARY_TIMEOUT      0x03U   /* E003 转盘定位超时 (CHG-033: 回零超时已并入本码) */
#define EXC_NEEDLE_JAM          0x04U   /* E004 拨杆卡针/落针超时 */
#define EXC_WASTE_TIMEOUT       0x05U   /* E005 废针包裹超时 */
#define EXC_PATCH_DOOR_OPEN_TO  0x06U   /* E006 补针仓门开门超时 */
#define EXC_PATCH_DOOR_CLOSE_TO 0x07U   /* E007 补针仓门关门超时 */
#define EXC_WASTE_DOOR_OPEN     0x08U   /* E008 废针仓门异常打开 */
#define EXC_MOTOR_OVERCURRENT   0x0FU   /* E015 电机过流保护触发 */
#define EXC_LIGHT_ABNORMAL      0x17U   /* E023 取针仓灯光异常 */
#define EXC_SENSOR_FAULT        0x18U   /* E024 传感器运行时故障（CB2 侧无发出点；0x18 已让渡给 CB1 E024，保留定义仅为历史一致性） */
#define EXC_WRAP_PAPER_EMPTY    0x19U   /* E025 包裹纸张耗尽 */
#define EXC_PRINT_FAIL          0x1AU   /* E026 吐纸打印编号保存失败/打印机构异常 */
#define EXC_WRAP_TRACK_LOST     0x1BU   /* E027 包裹色块跟踪丢失 */
#define EXC_FLASH_WRITE_FAIL    0x1DU   /* E029 Flash 写入失败 */

/* ---- E030~E034 领针异常细化（CHG-xxx） ---- */
#define EXC_ZDT_COMM_FAIL       0x1EU   /* E030 ZDT 步进驱动通信失败 */
#define EXC_POS_MOTOR_FAULT     0x1FU   /* E031 定位电机故障 */
#define EXC_JOY_MOTOR_FAULT     0x20U   /* E032 拨杆电机故障 */
#define EXC_VIB_MOTOR_FAULT     0x21U   /* E033 震动电机故障 */
#define EXC_PREHOME_FAIL        0x22U   /* E034 领针预检归位失败 */

/* ---- E035~E037 项目扩展异常段（CHG-033）----
 * 取值区间 0x2C-0x2E 经 CHG-033 裁定为"异常码空间"的扩展段；
 * 与 CB1 命令码段 0x23-0x2B 不重叠（命令码与异常码为独立编号空间）。
 */
#define EXC_TT_SENSOR_FAULT     0x2CU   /* E035 探针位置传感器异常 (CHG-033: 迁至 0x2C, 原值归还上位机 E028) */
#define EXC_DEVICE_BUSY         0x2DU   /* E036 设备忙（配置被拒）; CB2 侧预留，本固件无发出点 */
#define EXC_DATA_FORMAT_ERR     0x2EU   /* E037 数据格式错误/参数无效 (CHG-033: 取代 0x15 原局部宏的 0x10) */

/* 通用内部错误码（非协议异常，仅用于模块间传递） */
#define EXC_INTERNAL_PARAM      0xE0U   /* 参数无效（已映射到 E016/E010 语义） */
#define EXC_INTERNAL_CMD        0xE1U   /* 无效/未知命令（已映射到 E016 语义） */
#define EXC_INTERNAL_BUSY       0xE2U   /* 设备忙（协议无对应，默认丢弃不回复） */
#define EXC_INTERNAL_UNKNOWN    0xEFU   /* 未知内部错误 */

/* ======== 通用结果码 ======== */

#define RESULT_SUCCESS          0x00U   /* 成功 */
#define RESULT_FAIL             0x01U   /* 失败 */

/* ======== CB2 路由宏 ======== */

/*************************************************************************
*    @brief        判断帧目标是否为 CB2
*    @note         CB2 地址 = 0x04
*                  匹配条件: device & 0x04 != 0
*                  响应 0x04(仅CB2), 0x06(CB1+CB2广播)
*                  忽略 0x01(IPC), 0x02(CB1)
**************************************************************************
*/
#define CB2_IS_TARGET(dev)  (((dev) & DEV_ADDR_CB2) != 0U)

/*************************************************************************
*    @brief        判断帧类型是否为控制命令
**************************************************************************
*/
#define CB2_IS_CONTROL(type) ((((type) & 0x7FU) == FRAME_TYPE_CONTROL))

/*************************************************************************
*    @brief        判断帧类型是否为查询命令
**************************************************************************
*/
#define CB2_IS_QUERY(type)   ((((type) & 0x7FU) == FRAME_TYPE_QUERY))

/*************************************************************************
*    @brief        判断帧类型是否为紧急停止
**************************************************************************
*/
#define CB2_IS_EMERGENCY(type) ((((type) & 0x7FU) == FRAME_TYPE_EMERGENCY))

/*************************************************************************
*    @brief        获取帧类别（去除 bit7 ACK 标志）
**************************************************************************
*/
#define FRAME_CLASS(type)   ((type) & 0x7FU)

/*************************************************************************
*    @brief        判断是否有 ACK 请求标志
**************************************************************************
*/
#define FRAME_HAS_ACK_REQ(type) (((type) & FRAME_TYPE_ACK_REQUEST) != 0U)

#ifdef __cplusplus
}
#endif

#endif /* __PROTO_TYPES_H__ */
