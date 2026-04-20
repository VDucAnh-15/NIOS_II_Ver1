#ifndef MPU6050_H
#define MPU6050_H

#include <stdint.h>

#define MPU6050_ADDR        0x68

#define MPU6050_ADDR_AD0_H  0x69

/* Self-test and offset registers */
#define MPU6050_REG_SELF_TEST_X       0x0D
#define MPU6050_REG_SELF_TEST_Y       0x0E
#define MPU6050_REG_SELF_TEST_Z       0x0F
#define MPU6050_REG_SELF_TEST_A       0x10
#define MPU6050_REG_XG_OFFS_USRH      0x13
#define MPU6050_REG_XG_OFFS_USRL      0x14
#define MPU6050_REG_YG_OFFS_USRH      0x15
#define MPU6050_REG_YG_OFFS_USRL      0x16
#define MPU6050_REG_ZG_OFFS_USRH      0x17
#define MPU6050_REG_ZG_OFFS_USRL      0x18

/* Sample rate and filter configuration */
#define MPU6050_REG_SMPLRT_DIV   0x19
#define MPU6050_REG_CONFIG       0x1A
#define MPU6050_REG_GYRO_CONFIG  0x1B
#define MPU6050_REG_ACCEL_CONFIG 0x1C

/* Motion detect / free-fall / zero-motion */
#define MPU6050_REG_FF_THR           0x1D
#define MPU6050_REG_FF_DUR           0x1E
#define MPU6050_REG_MOT_THR          0x1F
#define MPU6050_REG_MOT_DUR          0x20
#define MPU6050_REG_ZRMOT_THR        0x21
#define MPU6050_REG_ZRMOT_DUR        0x22

/* FIFO and I2C master control */
#define MPU6050_REG_FIFO_EN          0x23
#define MPU6050_REG_I2C_MST_CTRL     0x24
#define MPU6050_REG_I2C_SLV0_ADDR    0x25
#define MPU6050_REG_I2C_SLV0_REG     0x26
#define MPU6050_REG_I2C_SLV0_CTRL    0x27
#define MPU6050_REG_I2C_SLV1_ADDR    0x28
#define MPU6050_REG_I2C_SLV1_REG     0x29
#define MPU6050_REG_I2C_SLV1_CTRL    0x2A
#define MPU6050_REG_I2C_SLV2_ADDR    0x2B
#define MPU6050_REG_I2C_SLV2_REG     0x2C
#define MPU6050_REG_I2C_SLV2_CTRL    0x2D
#define MPU6050_REG_I2C_SLV3_ADDR    0x2E
#define MPU6050_REG_I2C_SLV3_REG     0x2F
#define MPU6050_REG_I2C_SLV3_CTRL    0x30
#define MPU6050_REG_I2C_SLV4_ADDR    0x31
#define MPU6050_REG_I2C_SLV4_REG     0x32
#define MPU6050_REG_I2C_SLV4_DO      0x33
#define MPU6050_REG_I2C_SLV4_CTRL    0x34
#define MPU6050_REG_I2C_SLV4_DI      0x35

/* Interrupt and status registers */
#define MPU6050_REG_I2C_MST_STATUS   0x36
#define MPU6050_REG_INT_PIN_CFG      0x37
#define MPU6050_REG_INT_ENABLE       0x38
#define MPU6050_REG_INT_STATUS       0x3A

/* Sensor data output registers */
#define MPU6050_REG_ACCEL_XOUT_H 0x3B
#define MPU6050_REG_ACCEL_XOUT_L 0x3C
#define MPU6050_REG_ACCEL_YOUT_H 0x3D
#define MPU6050_REG_ACCEL_YOUT_L 0x3E
#define MPU6050_REG_ACCEL_ZOUT_H 0x3F
#define MPU6050_REG_ACCEL_ZOUT_L 0x40
#define MPU6050_REG_TEMP_OUT_H   0x41
#define MPU6050_REG_TEMP_OUT_L   0x42
#define MPU6050_REG_GYRO_XOUT_H  0x43
#define MPU6050_REG_GYRO_XOUT_L  0x44
#define MPU6050_REG_GYRO_YOUT_H  0x45
#define MPU6050_REG_GYRO_YOUT_L  0x46
#define MPU6050_REG_GYRO_ZOUT_H  0x47
#define MPU6050_REG_GYRO_ZOUT_L  0x48

/* External sensor data */
#define MPU6050_REG_EXT_SENS_DATA_00 0x49
#define MPU6050_REG_EXT_SENS_DATA_01 0x4A
#define MPU6050_REG_EXT_SENS_DATA_02 0x4B
#define MPU6050_REG_EXT_SENS_DATA_03 0x4C
#define MPU6050_REG_EXT_SENS_DATA_04 0x4D
#define MPU6050_REG_EXT_SENS_DATA_05 0x4E
#define MPU6050_REG_EXT_SENS_DATA_06 0x4F
#define MPU6050_REG_EXT_SENS_DATA_07 0x50
#define MPU6050_REG_EXT_SENS_DATA_08 0x51
#define MPU6050_REG_EXT_SENS_DATA_09 0x52
#define MPU6050_REG_EXT_SENS_DATA_10 0x53
#define MPU6050_REG_EXT_SENS_DATA_11 0x54
#define MPU6050_REG_EXT_SENS_DATA_12 0x55
#define MPU6050_REG_EXT_SENS_DATA_13 0x56
#define MPU6050_REG_EXT_SENS_DATA_14 0x57
#define MPU6050_REG_EXT_SENS_DATA_15 0x58
#define MPU6050_REG_EXT_SENS_DATA_16 0x59
#define MPU6050_REG_EXT_SENS_DATA_17 0x5A
#define MPU6050_REG_EXT_SENS_DATA_18 0x5B
#define MPU6050_REG_EXT_SENS_DATA_19 0x5C
#define MPU6050_REG_EXT_SENS_DATA_20 0x5D
#define MPU6050_REG_EXT_SENS_DATA_21 0x5E
#define MPU6050_REG_EXT_SENS_DATA_22 0x5F
#define MPU6050_REG_EXT_SENS_DATA_23 0x60

/* Motion detect status and output control */
#define MPU6050_REG_MOT_DETECT_STATUS 0x61
#define MPU6050_REG_I2C_SLV0_DO       0x63
#define MPU6050_REG_I2C_SLV1_DO       0x64
#define MPU6050_REG_I2C_SLV2_DO       0x65
#define MPU6050_REG_I2C_SLV3_DO       0x66
#define MPU6050_REG_I2C_MST_DELAY_CTRL 0x67
#define MPU6050_REG_SIGNAL_PATH_RESET  0x68

/* Power management and user control */
#define MPU6050_REG_USER_CTRL    0x6A
#define MPU6050_REG_PWR_MGMT_1   0x6B
#define MPU6050_REG_PWR_MGMT_2   0x6C

/* FIFO access */
#define MPU6050_REG_FIFO_COUNTH  0x72
#define MPU6050_REG_FIFO_COUNTL  0x73
#define MPU6050_REG_FIFO_R_W     0x74
#define MPU6050_REG_WHO_AM_I     0x75

/* Clock source for PWR_MGMT_1 */
#define MPU6050_CLK_INTERNAL_8MHZ   0x00
#define MPU6050_CLK_PLL_XGYRO       0x01
#define MPU6050_CLK_PLL_YGYRO       0x02
#define MPU6050_CLK_PLL_ZGYRO       0x03

/* DLPF config value for CONFIG register (bits [2:0]) */
#define MPU6050_DLPF_BW_260HZ       0x00
#define MPU6050_DLPF_BW_184HZ       0x01
#define MPU6050_DLPF_BW_94HZ        0x02
#define MPU6050_DLPF_BW_44HZ        0x03
#define MPU6050_DLPF_BW_21HZ        0x04
#define MPU6050_DLPF_BW_10HZ        0x05
#define MPU6050_DLPF_BW_5HZ         0x06
#define MPU6050_DLPF_BW_2100HZ      0x07

/* Sample-rate divider presets (for 1kHz gyro output when DLPF enabled) */
#define MPU6050_SMPLRT_DIV_1000HZ   0x00
#define MPU6050_SMPLRT_DIV_500HZ    0x01
#define MPU6050_SMPLRT_DIV_250HZ    0x03
#define MPU6050_SMPLRT_DIV_200HZ    0x04
#define MPU6050_SMPLRT_DIV_125HZ    0x07
#define MPU6050_SMPLRT_DIV_100HZ    0x09
#define MPU6050_SMPLRT_DIV_50HZ     0x13
#define MPU6050_SMPLRT_DIV_25HZ     0x27

/* Accel range for ACCEL_CONFIG register (AFS_SEL bits [4:3]) */
#define MPU6050_ACCEL_RANGE_2G      (0x00 << 3)
#define MPU6050_ACCEL_RANGE_4G      (0x01 << 3)
#define MPU6050_ACCEL_RANGE_8G      (0x02 << 3)
#define MPU6050_ACCEL_RANGE_16G     (0x03 << 3)

/* Gyro range for GYRO_CONFIG register (FS_SEL bits [4:3]) */
#define MPU6050_GYRO_RANGE_250DPS   (0x00 << 3)
#define MPU6050_GYRO_RANGE_500DPS   (0x01 << 3)
#define MPU6050_GYRO_RANGE_1000DPS  (0x02 << 3)
#define MPU6050_GYRO_RANGE_2000DPS  (0x03 << 3)

/* Sensitivity constants */
#define MPU6050_ACCEL_LSB_PER_G_2G    16384
#define MPU6050_ACCEL_LSB_PER_G_4G     8192
#define MPU6050_ACCEL_LSB_PER_G_8G     4096
#define MPU6050_ACCEL_LSB_PER_G_16G    2048

#define MPU6050_GYRO_LSB_PER_DPS_250    131
#define MPU6050_GYRO_LSB_PER_DPS_500   65
#define MPU6050_GYRO_LSB_PER_DPS_1000  32
#define MPU6050_GYRO_LSB_PER_DPS_2000  16

/* Default init profile */
#define MPU6050_DEFAULT_CLK_SRC       MPU6050_CLK_INTERNAL_8MHZ
#define MPU6050_DEFAULT_SMPLRT_DIV    MPU6050_SMPLRT_DIV_125HZ
#define MPU6050_DEFAULT_DLPF_CFG      MPU6050_DLPF_BW_5HZ
#define MPU6050_DEFAULT_GYRO_RANGE    MPU6050_GYRO_RANGE_250DPS
#define MPU6050_DEFAULT_ACCEL_RANGE   MPU6050_ACCEL_RANGE_2G

int mpu6050_i2c_master_setup(const char *dev_name, uint32_t speed_hz);
int mpu6050_init_with_config(uint8_t clk_src,
							 uint8_t smplrt_div,
							 uint8_t dlpf_cfg,
							 uint8_t gyro_range_cfg,
							 uint8_t accel_range_cfg);
int mpu6050_init(void);
int mpu6050_read_whoami(uint8_t *id);
int mpu6050_read_accel_raw(int16_t *ax, int16_t *ay, int16_t *az);
int mpu6050_read_gyro_raw(int16_t *gx, int16_t *gy, int16_t *gz);

#endif
