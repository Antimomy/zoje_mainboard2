/*************************************************************************
*    @brief        废针包裹电机停止
*    @note         Ch1: 写 speed=0 到 0x00E6 (速度模式), 带完整 regs 日志用于诊断
**************************************************************************
*/
BaseType_t modbus_zdt_waste_wrap_stop(modbus_zdt_t *zdt)
{
    modbus_rtu_master_t *modbus_ctx;
    int result;

    if (zdt == NULL) {
        return pdFAIL;
    }

    modbus_ctx = (zdt->ch == (uint8_t)MODBUS_ZDT_CH0)
                 ? &g_modbus_zdt0 : &g_modbus_zdt1;

    if (zdt->ch == (uint8_t)MODBUS_ZDT_CH1) {
        uint16_t regs[5];

        regs[0] = MODBUS_ZDT_DIR_CW;
        regs[1] = zdt->accel;
        regs[2] = 0U;
        regs[3] = 0x0000U;
        regs[4] = 400U;

        LOG_INFO("[ZDT CH1 STOP] regs=[%04X %04X %04X %04X %04X]",
                 (unsigned int)regs[0], (unsigned int)regs[1],
                 (unsigned int)regs[2], (unsigned int)regs[3],
                 (unsigned int)regs[4]);

        zdt->modbus_busy = 1U;
        result = modbus_rtu_master_write_multi_regs(modbus_ctx,
            MODBUS_ZDT_REG_SPD_DIR, 5U, regs);
        zdt->modbus_busy = 0U;

        if (result < 0) {
            LOG_INFO("[ZDT CH1 STOP] FAIL: MODBUS write error=%d", result);
            return pdFAIL;
        }
    } else {
        /* Ch0: delegate to rotary_stop */
        result = (modbus_zdt_rotary_stop(zdt) == pdPASS) ? 0 : -1;
        if (result < 0) {
            return pdFAIL;
        }
    }

    zdt->state = MODBUS_ZDT_IDLE;
    LOG_INFO("[ZDT CH1 STOP] OK");

    return pdPASS;
}
