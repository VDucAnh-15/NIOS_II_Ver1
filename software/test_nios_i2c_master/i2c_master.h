#ifndef I2C_MASTER_H
#define I2C_MASTER_H

#include <stdint.h>
#include "altera_avalon_i2c.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    ALT_AVALON_I2C_DEV_t *dev;
    uint32_t bus_hz;
} i2c_master_t;

int i2c_master_open(i2c_master_t *ctx, const char *dev_name, uint32_t bus_hz);
int i2c_master_set_bus_hz(i2c_master_t *ctx, uint32_t bus_hz);
int i2c_master_write(i2c_master_t *ctx, uint8_t addr7, const uint8_t *tx, uint32_t tx_len);
int i2c_master_read(i2c_master_t *ctx, uint8_t addr7, uint8_t *rx, uint32_t rx_len);
int i2c_master_write_read(i2c_master_t *ctx,
                          uint8_t addr7,
                          const uint8_t *tx,
                          uint32_t tx_len,
                          uint8_t *rx,
                          uint32_t rx_len);
int i2c_master_write_reg8(i2c_master_t *ctx, uint8_t addr7, uint8_t reg, uint8_t value);
int i2c_master_read_reg8(i2c_master_t *ctx, uint8_t addr7, uint8_t reg, uint8_t *value);
const char *i2c_master_status_str(ALT_AVALON_I2C_STATUS_CODE status);

#ifdef __cplusplus
}
#endif

#endif
