#include <stdint.h>
#include "alt_types.h"
#include "io.h"
#include "sys/alt_stdio.h"
#include "unistd.h"
#include "../test_nios_i2c_master_bsp/system.h"
#include "../test_nios_i2c_master_bsp/drivers/inc/altera_avalon_jtag_uart_regs.h"
#include "i2c_master.h"

#define I2C_BUS_HZ              100000u
#define IDLE_DELAY_US           1000000u
#define IRQ_POLL_DELAY_US       1000u

#define FPGA_CFG_SLAVE_ADDR                 0x26u

/* FPGA config-buffer slots written by Nios during phase-1 */
#define FPGA_CFG_REG_PWR_MGMT_1            0x00u
#define FPGA_CFG_REG_SMPLRT_DIV            0x01u
#define FPGA_CFG_REG_CONFIG                0x02u
#define FPGA_CFG_REG_GYRO_CONFIG           0x03u
#define FPGA_CFG_REG_ACCEL_CONFIG          0x04u
#define FPGA_CFG_REG_INT_ENABLE            0x05u
#define FPGA_CFG_REG_THRESHOLD_L           0x10u
#define FPGA_CFG_REG_THRESHOLD_H           0x11u
#define FPGA_CFG_REG_APPLY                 0xFFu

/* Actual MPU6050 register addresses, for reference/debug only */
#define MPU6050_I2C_ADDR                   0x68u
#define MPU6050_REG_SMPLRT_DIV             0x19u
#define MPU6050_REG_CONFIG                 0x1Au
#define MPU6050_REG_GYRO_CONFIG            0x1Bu
#define MPU6050_REG_ACCEL_CONFIG           0x1Cu
#define MPU6050_REG_ACCEL_XOUT_H           0x3Bu
#define MPU6050_REG_INT_ENABLE             0x38u
#define MPU6050_REG_PWR_MGMT_1             0x6Bu

/* User-selectable MPU6050 runtime configuration */
#define MPU6050_CFG_SAMPLE_RATE_HZ         50u
#define MPU6050_CFG_ACCEL_RANGE_G          8u
#define MPU6050_CFG_GYRO_RANGE_DPS         250u
#define MPU6050_CFG_THRESHOLD_RAW          5000u

/* MPU6050 runtime configuration used by FPGA phase-2 engine */
#define MPU6050_CFG_PWR_MGMT_1_WAKE        0x00u  /* clear sleep, internal clock */
#define MPU6050_CFG_DLPF_42HZ              0x03u  /* accel ~44Hz, gyro ~42Hz */
#define MPU6050_CFG_INT_DATA_RDY_EN        0x01u  /* bit0 = DATA_RDY_EN */

#define MPU6050_ACCEL_FS_2G                0x00u  /* AFS_SEL = 0 */
#define MPU6050_ACCEL_FS_4G                0x08u  /* AFS_SEL = 1 */
#define MPU6050_ACCEL_FS_8G                0x10u  /* AFS_SEL = 2 */
#define MPU6050_ACCEL_FS_16G               0x18u  /* AFS_SEL = 3 */

#define MPU6050_GYRO_FS_250DPS             0x00u  /* FS_SEL = 0 */
#define MPU6050_GYRO_FS_500DPS             0x08u  /* FS_SEL = 1 */
#define MPU6050_GYRO_FS_1000DPS            0x10u  /* FS_SEL = 2 */
#define MPU6050_GYRO_FS_2000DPS            0x18u  /* FS_SEL = 3 */

#if   MPU6050_CFG_SAMPLE_RATE_HZ == 1000u
#define MPU6050_CFG_SMPLRT_DIV_VALUE       0x00u
#elif MPU6050_CFG_SAMPLE_RATE_HZ == 500u
#define MPU6050_CFG_SMPLRT_DIV_VALUE       0x01u
#elif MPU6050_CFG_SAMPLE_RATE_HZ == 250u
#define MPU6050_CFG_SMPLRT_DIV_VALUE       0x03u
#elif MPU6050_CFG_SAMPLE_RATE_HZ == 200u
#define MPU6050_CFG_SMPLRT_DIV_VALUE       0x04u
#elif MPU6050_CFG_SAMPLE_RATE_HZ == 125u
#define MPU6050_CFG_SMPLRT_DIV_VALUE       0x07u
#elif MPU6050_CFG_SAMPLE_RATE_HZ == 100u
#define MPU6050_CFG_SMPLRT_DIV_VALUE       0x09u
#elif MPU6050_CFG_SAMPLE_RATE_HZ == 50u
#define MPU6050_CFG_SMPLRT_DIV_VALUE       0x13u
#else
#error Unsupported MPU6050_CFG_SAMPLE_RATE_HZ. Use 1000, 500, 250, 200, 125, 100, or 50.
#endif

#if   MPU6050_CFG_ACCEL_RANGE_G == 2u
#define MPU6050_CFG_ACCEL_FS_VALUE         MPU6050_ACCEL_FS_2G
#define MPU6050_CFG_ACCEL_RANGE_TEXT       "+/-2g"
#elif MPU6050_CFG_ACCEL_RANGE_G == 4u
#define MPU6050_CFG_ACCEL_FS_VALUE         MPU6050_ACCEL_FS_4G
#define MPU6050_CFG_ACCEL_RANGE_TEXT       "+/-4g"
#elif MPU6050_CFG_ACCEL_RANGE_G == 8u
#define MPU6050_CFG_ACCEL_FS_VALUE         MPU6050_ACCEL_FS_8G
#define MPU6050_CFG_ACCEL_RANGE_TEXT       "+/-8g"
#elif MPU6050_CFG_ACCEL_RANGE_G == 16u
#define MPU6050_CFG_ACCEL_FS_VALUE         MPU6050_ACCEL_FS_16G
#define MPU6050_CFG_ACCEL_RANGE_TEXT       "+/-16g"
#else
#error Unsupported MPU6050_CFG_ACCEL_RANGE_G. Use 2, 4, 8, or 16.
#endif

#if   MPU6050_CFG_GYRO_RANGE_DPS == 250u
#define MPU6050_CFG_GYRO_FS_VALUE          MPU6050_GYRO_FS_250DPS
#define MPU6050_CFG_GYRO_RANGE_TEXT        "+/-250dps"
#define MPU6050_GYRO_LSB_PER_DPS_NUM       131u
#define MPU6050_GYRO_LSB_PER_DPS_DEN       1u
#elif MPU6050_CFG_GYRO_RANGE_DPS == 500u
#define MPU6050_CFG_GYRO_FS_VALUE          MPU6050_GYRO_FS_500DPS
#define MPU6050_CFG_GYRO_RANGE_TEXT        "+/-500dps"
#define MPU6050_GYRO_LSB_PER_DPS_NUM       131u
#define MPU6050_GYRO_LSB_PER_DPS_DEN       2u
#elif MPU6050_CFG_GYRO_RANGE_DPS == 1000u
#define MPU6050_CFG_GYRO_FS_VALUE          MPU6050_GYRO_FS_1000DPS
#define MPU6050_CFG_GYRO_RANGE_TEXT        "+/-1000dps"
#define MPU6050_GYRO_LSB_PER_DPS_NUM       328u
#define MPU6050_GYRO_LSB_PER_DPS_DEN       10u
#elif MPU6050_CFG_GYRO_RANGE_DPS == 2000u
#define MPU6050_CFG_GYRO_FS_VALUE          MPU6050_GYRO_FS_2000DPS
#define MPU6050_CFG_GYRO_RANGE_TEXT        "+/-2000dps"
#define MPU6050_GYRO_LSB_PER_DPS_NUM       164u
#define MPU6050_GYRO_LSB_PER_DPS_DEN       10u
#else
#error Unsupported MPU6050_CFG_GYRO_RANGE_DPS. Use 250, 500, 1000, or 2000.
#endif

#define MPU6050_THRESHOLD_DEFAULT          MPU6050_CFG_THRESHOLD_RAW
#define IRQ_EXPORT_THRESHOLD_MSK 0x01u
#define IRQ_EXPORT_TRIGGER_MSK   0x02u


static void jtag_uart_puts_direct(const char *s)
{
    while (*s != '\0') {
        while ((IORD_ALTERA_AVALON_JTAG_UART_CONTROL(JTAG_UART_0_BASE) &
                ALTERA_AVALON_JTAG_UART_CONTROL_WSPACE_MSK) == 0u) {
        }

        IOWR_ALTERA_AVALON_JTAG_UART_DATA(JTAG_UART_0_BASE, (alt_u32)(alt_u8)(*s));
        s++;
    }
}

static void jtag_uart_put_u32_dec(alt_u32 value)
{
    char buf[11];
    alt_u32 pos = 0u;

    if (value == 0u) {
        jtag_uart_puts_direct("0");
        return;
    }

    while (value != 0u && pos < (alt_u32)sizeof(buf)) {
        buf[pos++] = (char)('0' + (value % 10u));
        value /= 10u;
    }

    while (pos != 0u) {
        pos--;
        while ((IORD_ALTERA_AVALON_JTAG_UART_CONTROL(JTAG_UART_0_BASE) &
                ALTERA_AVALON_JTAG_UART_CONTROL_WSPACE_MSK) == 0u) {
        }

        IOWR_ALTERA_AVALON_JTAG_UART_DATA(JTAG_UART_0_BASE, (alt_u32)(alt_u8)buf[pos]);
    }
}

static void idle_forever(void)
{
    while (1) {
        usleep(IDLE_DELAY_US);
    }
}

static alt_u8 irq_export_read(void)
{
    return (alt_u8)(IORD_32DIRECT(PIO_0_BASE, 0) & 0xFFu);
}

static void monitor_irq_export_forever(void)
{
    alt_u8 prev = irq_export_read();
    alt_u32 trigger_count = 0u;
    alt_u32 threshold_count = 0u;

    alt_printf("Phase-2: FPGA Verilog owns MPU6050. NIOS monitors irq_export.\r\n");
    alt_printf("irq_export bit0=threshold level, bit1=trigger pulse\r\n");

    while (1) {
        alt_u8 curr = irq_export_read();
        alt_u8 rising = (alt_u8)(curr & (alt_u8)(~prev));

        if ((rising & IRQ_EXPORT_TRIGGER_MSK) != 0u) {
            trigger_count++;
            alt_printf("IRQ_EXPORT trigger count=0x%x pio=0x%x\r\n",
                       (unsigned int)trigger_count,
                       (unsigned int)curr);
        }

        if ((rising & IRQ_EXPORT_THRESHOLD_MSK) != 0u) {
            threshold_count++;
            alt_printf("IRQ_EXPORT threshold high count=0x%x pio=0x%x\r\n",
                       (unsigned int)threshold_count,
                       (unsigned int)curr);
        }

        if (((prev & IRQ_EXPORT_THRESHOLD_MSK) != 0u) &&
            ((curr & IRQ_EXPORT_THRESHOLD_MSK) == 0u)) {
            alt_printf("IRQ_EXPORT threshold clear pio=0x%x\r\n",
                       (unsigned int)curr);
        }

        prev = curr;
        usleep(IRQ_POLL_DELAY_US);
    }
}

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

static int fpga_cfg_write8_named(i2c_master_t *ctx, alt_u8 reg, alt_u8 value, const char *name)
{
    alt_printf("CFG wr %s reg=0x%x val=0x%x\r\n",
               name,
               (unsigned int)reg,
               (unsigned int)value);

    return fpga_cfg_write8(ctx, reg, value);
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

static int fpga_stage_phase1_config(i2c_master_t *ctx, alt_u16 threshold)
{
    if (fpga_cfg_write8_named(ctx, FPGA_CFG_REG_PWR_MGMT_1,   MPU6050_CFG_PWR_MGMT_1_WAKE,  "PWR")   != 0) return -1;
    if (fpga_cfg_write8_named(ctx, FPGA_CFG_REG_SMPLRT_DIV,   MPU6050_CFG_SMPLRT_DIV_VALUE,   "SMPL")  != 0) return -2;
    if (fpga_cfg_write8_named(ctx, FPGA_CFG_REG_CONFIG,       MPU6050_CFG_DLPF_42HZ,         "DLPF")  != 0) return -3;
    if (fpga_cfg_write8_named(ctx, FPGA_CFG_REG_GYRO_CONFIG,  MPU6050_CFG_GYRO_FS_VALUE,     "GYRO")  != 0) return -4;
    if (fpga_cfg_write8_named(ctx, FPGA_CFG_REG_ACCEL_CONFIG, MPU6050_CFG_ACCEL_FS_VALUE,    "ACCEL") != 0) return -5;
    if (fpga_cfg_write8_named(ctx, FPGA_CFG_REG_INT_ENABLE,   MPU6050_CFG_INT_DATA_RDY_EN,   "INT")   != 0) return -6;
    if (fpga_cfg_write8_named(ctx, FPGA_CFG_REG_THRESHOLD_L, (alt_u8)(threshold & 0xFFu),        "TH_L") != 0) return -7;
    if (fpga_cfg_write8_named(ctx, FPGA_CFG_REG_THRESHOLD_H, (alt_u8)((threshold >> 8) & 0xFFu), "TH_H") != 0) return -8;

    return 0;
}

static int fpga_apply_phase1(i2c_master_t *ctx)
{
    return fpga_cfg_write8_named(ctx, FPGA_CFG_REG_APPLY, 0x01u, "APPLY");
}

static int fpga_verify_phase1_config(i2c_master_t *ctx, alt_u16 threshold)
{
    const alt_u8 regs[] = {
        FPGA_CFG_REG_PWR_MGMT_1,
        FPGA_CFG_REG_SMPLRT_DIV,
        FPGA_CFG_REG_CONFIG,
        FPGA_CFG_REG_GYRO_CONFIG,
        FPGA_CFG_REG_ACCEL_CONFIG,
        FPGA_CFG_REG_INT_ENABLE,
        FPGA_CFG_REG_THRESHOLD_L,
        FPGA_CFG_REG_THRESHOLD_H
    };
    const alt_u8 expected[] = {
        MPU6050_CFG_PWR_MGMT_1_WAKE,
        MPU6050_CFG_SMPLRT_DIV_VALUE,
        MPU6050_CFG_DLPF_42HZ,
        MPU6050_CFG_GYRO_FS_VALUE,
        MPU6050_CFG_ACCEL_FS_VALUE,
        MPU6050_CFG_INT_DATA_RDY_EN,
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

static int run_phase1(i2c_master_t *cfg_i2c, alt_u16 threshold)
{
    int status;

    alt_printf("\r\nPhase-1: NIOS I2C master -> FPGA config buffer\r\n");

    status = fpga_stage_phase1_config(cfg_i2c, threshold);
    if (status != 0) {
        alt_printf("FPGA phase-1 staging failed rc=0x%x\r\n", (unsigned int)status);
        return -1;
    }

    status = fpga_verify_phase1_config(cfg_i2c, threshold);
    if (status != 0) {
        alt_printf("Phase-1 verify failed rc=0x%x\r\n", (unsigned int)status);
        return -2;
    }

    status = fpga_apply_phase1(cfg_i2c);
    if (status != 0) {
        alt_printf("Phase-1 apply failed rc=0x%x\r\n", (unsigned int)status);
        return -3;
    }

    alt_printf("Phase-1 apply done. threshold=0x%x\r\n", (unsigned int)threshold);
    return 0;
}

static void release_i2c_control(i2c_master_t *ctx)
{
    if (ctx != NULL && ctx->dev != NULL) {
        alt_avalon_i2c_disable(ctx->dev);
        ctx->dev = NULL;
        ctx->bus_hz = 0u;
    }
}

int main(void)
{
    i2c_master_t cfg_i2c = { 0 };
    alt_u16 threshold = MPU6050_THRESHOLD_DEFAULT;
    int status;

    jtag_uart_puts_direct("\r\n[BOOT] main entered\r\n");
    alt_printf("\r\nNIOS config-only flow start\r\n");
    alt_printf("MPU6050 cfg: rate=");
    jtag_uart_put_u32_dec((alt_u32)MPU6050_CFG_SAMPLE_RATE_HZ);
    alt_printf("Hz accel=%s gyro=%s threshold_raw=",
               MPU6050_CFG_ACCEL_RANGE_TEXT,
               MPU6050_CFG_GYRO_RANGE_TEXT);
    jtag_uart_put_u32_dec((alt_u32)threshold);
    alt_printf(" raw=0x%x\r\n",
               (unsigned int)threshold);

    status = i2c_master_open(&cfg_i2c, I2C_0_NAME, I2C_BUS_HZ);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        jtag_uart_puts_direct("[BOOT] i2c_master_open failed\r\n");
        alt_printf("I2C open failed st=0x%x %s\r\n",
                   (unsigned int)status,
                   i2c_master_status_str((ALT_AVALON_I2C_STATUS_CODE)status));
        idle_forever();
    }

    jtag_uart_puts_direct("[BOOT] i2c_master_open ok\r\n");

    if (run_phase1(&cfg_i2c, threshold) != 0) {
        alt_printf("Phase-1 failed. Stop.\r\n");
        release_i2c_control(&cfg_i2c);
        idle_forever();
    }

    release_i2c_control(&cfg_i2c);
    monitor_irq_export_forever();

    return 0;
}
