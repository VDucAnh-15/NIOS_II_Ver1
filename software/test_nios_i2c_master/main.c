#include <stdint.h>
#include "alt_types.h"
#include "sys/alt_stdio.h"
#include "unistd.h"
#include "../test_nios_i2c_master_bsp/system.h"
#include "i2c_master.h"

#define I2C_BUS_HZ              100000u
#define IDLE_DELAY_US           1000000u
#define INIT_WAIT_STEP_US       50000u
#define INIT_WAIT_MAX_STEPS     200u
#define SNAPSHOT_GAP_US         250000u
#define SNAPSHOT_RETRY_MAX      3u

#define FPGA_CFG_SLAVE_ADDR     0x26u

#define REG_CFG_PWR_MGMT_1      0x00u
#define REG_CFG_SMPLRT_DIV      0x01u
#define REG_CFG_CONFIG          0x02u
#define REG_CFG_GYRO_CONFIG     0x03u
#define REG_CFG_ACCEL_CONFIG    0x04u
#define REG_CFG_INT_ENABLE      0x05u

#define REG_THRESHOLD_L         0x10u
#define REG_THRESHOLD_H         0x11u
#define REG_STATUS              0x12u
#define REG_TELEM_BASE          0x20u
#define REG_TELEM_LEN           20u
#define REG_APPLY               0xFFu

#define CFG_PWR_MGMT_1          0x00u
#define CFG_SMPLRT_DIV          0x07u
#define CFG_DLPF_CFG            0x03u
#define CFG_GYRO_CONFIG         0x00u
#define CFG_ACCEL_CONFIG        0x00u
#define CFG_INT_ENABLE          0x01u

#define THRESHOLD_DEFAULT       1000u

static int fpga_cfg_write8(i2c_master_t *ctx, alt_u8 reg, alt_u8 value)
{
    int status = i2c_master_write_reg8(ctx, FPGA_CFG_SLAVE_ADDR, reg, value);

    if (status != ALT_AVALON_I2C_SUCCESS) {
        alt_printf("CFG wr reg=0x%x val=0x%x failed st=0x%x %s\r\n",
                   (unsigned int)reg,
                   (unsigned int)value,
                   (unsigned int)status,
                   i2c_master_status_str((ALT_AVALON_I2C_STATUS_CODE)status));
        return -1;
    }

    return 0;
}

static int fpga_send_phase1_config(i2c_master_t *ctx, alt_u16 threshold)
{
    if (fpga_cfg_write8(ctx, REG_CFG_PWR_MGMT_1,   CFG_PWR_MGMT_1)   != 0) return -1;
    if (fpga_cfg_write8(ctx, REG_CFG_SMPLRT_DIV,   CFG_SMPLRT_DIV)   != 0) return -2;
    if (fpga_cfg_write8(ctx, REG_CFG_CONFIG,       CFG_DLPF_CFG)     != 0) return -3;
    if (fpga_cfg_write8(ctx, REG_CFG_GYRO_CONFIG,  CFG_GYRO_CONFIG)  != 0) return -4;
    if (fpga_cfg_write8(ctx, REG_CFG_ACCEL_CONFIG, CFG_ACCEL_CONFIG) != 0) return -5;
    if (fpga_cfg_write8(ctx, REG_CFG_INT_ENABLE,   CFG_INT_ENABLE)   != 0) return -6;

    if (fpga_cfg_write8(ctx, REG_THRESHOLD_L, (alt_u8)(threshold & 0xFFu))       != 0) return -7;
    if (fpga_cfg_write8(ctx, REG_THRESHOLD_H, (alt_u8)((threshold >> 8) & 0xFFu)) != 0) return -8;

    // Mark configuration complete so FPGA starts phase-2 (MPU6050 runtime).
    if (fpga_cfg_write8(ctx, REG_APPLY, 0x01u) != 0) return -9;

    return 0;
}

static int fpga_cfg_read(i2c_master_t *ctx, alt_u8 reg, alt_u8 *buf, alt_u32 len)
{
    int status = i2c_master_write_read(ctx, FPGA_CFG_SLAVE_ADDR, &reg, 1u, buf, len);

    if (status != ALT_AVALON_I2C_SUCCESS) {
        alt_printf("CFG rd reg=0x%x len=0x%x failed st=0x%x %s\r\n",
                   (unsigned int)reg,
                   (unsigned int)len,
                   (unsigned int)status,
                   i2c_master_status_str((ALT_AVALON_I2C_STATUS_CODE)status));
        return -1;
    }

    return 0;
}

static int fpga_read_snapshot(i2c_master_t *ctx, alt_u8 *status, alt_u8 *telem)
{
    alt_u32 retry;

    for (retry = 0u; retry < SNAPSHOT_RETRY_MAX; retry++) {
        if (fpga_cfg_read(ctx, REG_STATUS, status, 1u) == 0 &&
            fpga_cfg_read(ctx, REG_TELEM_BASE, telem, REG_TELEM_LEN) == 0) {
            return 0;
        }

        usleep(1000u);
    }

    return -1;
}

static int fpga_verify_phase1_config(i2c_master_t *ctx, alt_u16 threshold)
{
    const alt_u8 regs[] = {
        REG_CFG_PWR_MGMT_1,
        REG_CFG_SMPLRT_DIV,
        REG_CFG_CONFIG,
        REG_CFG_GYRO_CONFIG,
        REG_CFG_ACCEL_CONFIG,
        REG_CFG_INT_ENABLE,
        REG_THRESHOLD_L,
        REG_THRESHOLD_H
    };
    const alt_u8 expected[] = {
        CFG_PWR_MGMT_1,
        CFG_SMPLRT_DIV,
        CFG_DLPF_CFG,
        CFG_GYRO_CONFIG,
        CFG_ACCEL_CONFIG,
        CFG_INT_ENABLE,
        (alt_u8)(threshold & 0xFFu),
        (alt_u8)((threshold >> 8) & 0xFFu)
    };

    alt_u8 value = 0u;
    alt_u32 idx;
    int mismatch = 0;

    for (idx = 0u; idx < (sizeof(regs) / sizeof(regs[0])); idx++) {
        if (fpga_cfg_read(ctx, regs[idx], &value, 1u) != 0) {
            alt_printf("CFG verify read failed reg=0x%x\r\n", (unsigned int)regs[idx]);
            return -1;
        }

        if (value != expected[idx]) {
            mismatch++;
            alt_printf("CFG[0x%x]=0x%x exp=0x%x NG\r\n",
                       (unsigned int)regs[idx],
                       (unsigned int)value,
                       (unsigned int)expected[idx]);
        } else {
            alt_printf("CFG[0x%x]=0x%x OK\r\n",
                       (unsigned int)regs[idx],
                       (unsigned int)value);
        }
    }

    if (mismatch == 0) {
        alt_printf("CFG verify: PASS\r\n");
    } else {
        alt_printf("CFG verify: FAIL mismatch=0x%x\r\n", (unsigned int)mismatch);
    }

    return mismatch;
}

static alt_u32 pack_u32_le(const alt_u8 *b)
{
    return ((alt_u32)b[0]) |
           ((alt_u32)b[1] << 8) |
           ((alt_u32)b[2] << 16) |
           ((alt_u32)b[3] << 24);
}

int main(void)
{
    i2c_master_t cfg_i2c = { 0 };
    alt_u16 threshold = THRESHOLD_DEFAULT;
    alt_u8 status_reg = 0u;
    alt_u8 status_snap1 = 0u;
    alt_u8 status_snap2 = 0u;
    alt_u8 init_ok = 0u;
    alt_u8 telem[REG_TELEM_LEN];
    alt_u8 telem_snap2[REG_TELEM_LEN];
    alt_u16 accel_x_raw;
    alt_u16 accel_y_raw;
    alt_u16 accel_z_raw;
    alt_u16 gyro_x_raw;
    alt_u16 gyro_y_raw;
    alt_u16 gyro_z_raw;
    alt_u32 sample_count_1;
    alt_u32 sample_count_2;
    alt_u32 distance_avg;
    alt_u32 step;
    int status;

    alt_printf("\r\nPhase-1: NIOS I2C master -> FPGA I2C slave\r\n");

    status = i2c_master_open(&cfg_i2c, I2C_0_NAME, I2C_BUS_HZ);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        alt_printf("I2C open failed st=0x%x %s\r\n",
                   (unsigned int)status,
                   i2c_master_status_str((ALT_AVALON_I2C_STATUS_CODE)status));
        while (1) {
            usleep(IDLE_DELAY_US);
        }
    }

    status = fpga_send_phase1_config(&cfg_i2c, threshold);
    if (status != 0) {
        alt_printf("FPGA phase-1 config failed rc=0x%x\r\n", (unsigned int)status);
        while (1) {
            usleep(IDLE_DELAY_US);
        }
    }

    alt_printf("Phase-1 config done. threshold=0x%x\r\n", (unsigned int)threshold);

    status = fpga_verify_phase1_config(&cfg_i2c, threshold);
    if (status < 0) {
        while (1) {
            usleep(IDLE_DELAY_US);
        }
    }

    alt_printf("Wait init_done(bit1) before telemetry confirm...\r\n");

    for (step = 0u; step < INIT_WAIT_MAX_STEPS; step++) {
        if (fpga_cfg_read(&cfg_i2c, REG_STATUS, &status_reg, 1u) != 0) {
            usleep(INIT_WAIT_STEP_US);
            continue;
        }

        if ((step % 10u) == 0u) {
            alt_printf("ST=0x%x waiting init...\r\n", (unsigned int)status_reg);
        }

        if ((status_reg & 0x04u) != 0u) {
            alt_printf("MPU error bit set. ST=0x%x\r\n", (unsigned int)status_reg);
            break;
        }

        if ((status_reg & 0x02u) != 0u) {
            init_ok = 1u;
            break;
        }

        usleep(INIT_WAIT_STEP_US);
    }

    if (!init_ok) {
        alt_printf("INIT not done. Verilog<->MPU phase-2 not confirmed.\r\n");
        while (1) {
            usleep(IDLE_DELAY_US);
        }
    }

    if (fpga_read_snapshot(&cfg_i2c, &status_snap1, telem) != 0) {
        alt_printf("Snapshot-1 read failed\r\n");
        while (1) {
            usleep(IDLE_DELAY_US);
        }
    }

    sample_count_1 = pack_u32_le(&telem[0]);
    distance_avg = pack_u32_le(&telem[16]);
    alt_printf("SNAP1 ST=0x%x CNT=0x%x AVG=0x%x\r\n",
               (unsigned int)status_snap1,
               (unsigned int)sample_count_1,
               (unsigned int)distance_avg);

    usleep(SNAPSHOT_GAP_US);

    if (fpga_read_snapshot(&cfg_i2c, &status_snap2, telem_snap2) != 0) {
        alt_printf("Snapshot-2 read failed\r\n");
        while (1) {
            usleep(IDLE_DELAY_US);
        }
    }

    sample_count_2 = pack_u32_le(&telem_snap2[0]);
    accel_x_raw = (alt_u16)(((alt_u16)telem_snap2[4] << 8) | telem_snap2[5]);
    accel_y_raw = (alt_u16)(((alt_u16)telem_snap2[6] << 8) | telem_snap2[7]);
    accel_z_raw = (alt_u16)(((alt_u16)telem_snap2[8] << 8) | telem_snap2[9]);
    gyro_x_raw  = (alt_u16)(((alt_u16)telem_snap2[10] << 8) | telem_snap2[11]);
    gyro_y_raw  = (alt_u16)(((alt_u16)telem_snap2[12] << 8) | telem_snap2[13]);
    gyro_z_raw  = (alt_u16)(((alt_u16)telem_snap2[14] << 8) | telem_snap2[15]);
    distance_avg = pack_u32_le(&telem_snap2[16]);

    alt_printf("SNAP2 ST=0x%x CNT=0x%x AVG=0x%x\r\n",
               (unsigned int)status_snap2,
               (unsigned int)sample_count_2,
               (unsigned int)distance_avg);

    if (sample_count_2 > sample_count_1) {
        alt_printf("CONFIRM: Verilog<->MPU6050 running (CNT increased).\r\n");
    } else {
        alt_printf("NOT CONFIRMED: CNT not increased. Check MPU wiring/pull-up/reset.\r\n");
    }

    alt_printf("ACC_RAW X=0x%x Y=0x%x Z=0x%x\r\n",
               (unsigned int)accel_x_raw,
               (unsigned int)accel_y_raw,
               (unsigned int)accel_z_raw);
    alt_printf("GYR_RAW X=0x%x Y=0x%x Z=0x%x\r\n",
               (unsigned int)gyro_x_raw,
               (unsigned int)gyro_y_raw,
               (unsigned int)gyro_z_raw);
    alt_printf("Done. Enter idle loop.\r\n");

    while (1) {
        usleep(IDLE_DELAY_US);
    }

    return 0;
}
