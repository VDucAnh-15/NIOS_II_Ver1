#include "mpu6050.h"
#include "system.h"
#include "alt_types.h"
#include "sys/alt_stdio.h"
#include "i2c_master.h"

#define MPU6050_I2C_SPEED_DEFAULT_HZ 100000u

static i2c_master_t g_i2c = { 0 };
static const char *g_i2c_dev_name = I2C_0_NAME;
static alt_u32 g_i2c_speed_hz = MPU6050_I2C_SPEED_DEFAULT_HZ;

int mpu6050_i2c_master_setup(const char *dev_name, uint32_t speed_hz)
{
    if (dev_name == NULL || speed_hz == 0u) {
        return -1;
    }

    if (g_i2c.dev != NULL) {
        return -2;
    }

    g_i2c_dev_name = dev_name;
    g_i2c_speed_hz = (alt_u32)speed_hz;

    return 0;
}

static int i2c_init_once(void)
{
    int status;

    if (g_i2c.dev != NULL) {
        return 0;
    }

    status = i2c_master_open(&g_i2c, g_i2c_dev_name, g_i2c_speed_hz);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        alt_printf("I2C init failed status=0x%x\r\n", (unsigned int)status);
        return -1;
    }

    return 0;
}

static int mpu6050_write_reg(uint8_t reg, uint8_t value)
{
    int status;

    status = i2c_master_write_reg8(&g_i2c, MPU6050_ADDR, reg, value);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        alt_printf("I2C wr reg 0x%x failed st=0x%x %s\r\n",
                   (unsigned int)reg,
                   (unsigned int)status,
                   i2c_master_status_str((ALT_AVALON_I2C_STATUS_CODE)status));
        return -1;
    }

    return 0;
}

static int mpu6050_read_regs(uint8_t reg, uint8_t *buf, uint32_t len)
{
    int status;

    if (buf == NULL || len == 0u) {
        return -1;
    }

    status = i2c_master_write_read(&g_i2c, MPU6050_ADDR, &reg, 1u, buf, len);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        alt_printf("I2C rd reg 0x%x len=0x%x failed st=0x%x %s\r\n",
                   (unsigned int)reg,
                   (unsigned int)len,
                   (unsigned int)status,
                   i2c_master_status_str((ALT_AVALON_I2C_STATUS_CODE)status));
        return -1;
    }

    return 0;
}

int mpu6050_init(void)
{
    return mpu6050_init_with_config(MPU6050_DEFAULT_CLK_SRC,
                                    MPU6050_DEFAULT_SMPLRT_DIV,
                                    MPU6050_DEFAULT_DLPF_CFG,
                                    MPU6050_DEFAULT_GYRO_RANGE,
                                    MPU6050_DEFAULT_ACCEL_RANGE);
}

int mpu6050_init_with_config(uint8_t clk_src,
                             uint8_t smplrt_div,
                             uint8_t dlpf_cfg,
                             uint8_t gyro_range_cfg,
                             uint8_t accel_range_cfg)
{
    uint8_t whoami = 0u;

    if (i2c_init_once() != 0) {
        return -1;
    }

    if ((clk_src & ~0x07U) != 0U) {
        return -7;
    }

    if ((dlpf_cfg & ~0x07U) != 0U) {
        return -8;
    }

    if ((gyro_range_cfg & ~0x18U) != 0U) {
        return -9;
    }

    if ((accel_range_cfg & ~0x18U) != 0U) {
        return -10;
    }

    if (mpu6050_write_reg(MPU6050_REG_PWR_MGMT_1, clk_src) != 0) {
        return -2;
    }

    if (mpu6050_write_reg(MPU6050_REG_SMPLRT_DIV, smplrt_div) != 0) {
        return -3;
    }

    if (mpu6050_write_reg(MPU6050_REG_CONFIG, dlpf_cfg) != 0) {
        return -4;
    }

    if (mpu6050_write_reg(MPU6050_REG_GYRO_CONFIG, gyro_range_cfg) != 0) {
        return -5;
    }

    if (mpu6050_write_reg(MPU6050_REG_ACCEL_CONFIG, accel_range_cfg) != 0) {
        return -6;
    }

    if (mpu6050_read_whoami(&whoami) != 0) {
        return -11;
    }

    if (whoami != MPU6050_ADDR && whoami != MPU6050_ADDR_AD0_H) {
        return -12;
    }

    return 0;
}

int mpu6050_read_whoami(uint8_t *id)
{
    if (id == NULL) {
        return -1;
    }

    return mpu6050_read_regs(MPU6050_REG_WHO_AM_I, id, 1);
}

int mpu6050_read_accel_raw(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];

    if (ax == NULL || ay == NULL || az == NULL) {
        return -1;
    }

    if (mpu6050_read_regs(MPU6050_REG_ACCEL_XOUT_H, buf, 6) != 0) {
        return -2;
    }

    *ax = (int16_t)((buf[0] << 8) | buf[1]);
    *ay = (int16_t)((buf[2] << 8) | buf[3]);
    *az = (int16_t)((buf[4] << 8) | buf[5]);

    return 0;
}

int mpu6050_read_gyro_raw(int16_t *gx, int16_t *gy, int16_t *gz)
{
    uint8_t buf[6];

    if (gx == NULL || gy == NULL || gz == NULL) {
        return -1;
    }

    if (mpu6050_read_regs(MPU6050_REG_GYRO_XOUT_H, buf, 6) != 0) {
        return -2;
    }

    *gx = (int16_t)((buf[0] << 8) | buf[1]);
    *gy = (int16_t)((buf[2] << 8) | buf[3]);
    *gz = (int16_t)((buf[4] << 8) | buf[5]);

    return 0;
}
