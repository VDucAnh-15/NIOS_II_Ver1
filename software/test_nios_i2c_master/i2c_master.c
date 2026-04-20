#include "i2c_master.h"

static int i2c_master_validate(const i2c_master_t *ctx)
{
    if (ctx == NULL || ctx->dev == NULL) {
        return ALT_AVALON_I2C_BAD_ARG;
    }

    return ALT_AVALON_I2C_SUCCESS;
}

static int i2c_master_select_target(i2c_master_t *ctx, uint8_t addr7)
{
    int status;

    status = i2c_master_validate(ctx);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        return status;
    }

    if (addr7 > 0x7Fu) {
        return ALT_AVALON_I2C_BAD_ARG;
    }

    alt_avalon_i2c_master_target_set(ctx->dev, addr7);
    return ALT_AVALON_I2C_SUCCESS;
}

int i2c_master_open(i2c_master_t *ctx, const char *dev_name, uint32_t bus_hz)
{
    ALT_AVALON_I2C_MASTER_CONFIG_t cfg;
    ALT_AVALON_I2C_STATUS_CODE status;

    if (ctx == NULL || dev_name == NULL || bus_hz == 0u) {
        return ALT_AVALON_I2C_BAD_ARG;
    }

    ctx->dev = NULL;
    ctx->bus_hz = 0u;

    ctx->dev = alt_avalon_i2c_open(dev_name);
    if (ctx->dev == NULL) {
        return ALT_AVALON_I2C_ERROR;
    }

    alt_avalon_i2c_master_config_get(ctx->dev, &cfg);

    status = alt_avalon_i2c_master_config_speed_set(ctx->dev, &cfg, bus_hz);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        ctx->dev = NULL;
        return status;
    }

    alt_avalon_i2c_master_config_set(ctx->dev, &cfg);
    ctx->bus_hz = bus_hz;

    return ALT_AVALON_I2C_SUCCESS;
}

int i2c_master_set_bus_hz(i2c_master_t *ctx, uint32_t bus_hz)
{
    ALT_AVALON_I2C_MASTER_CONFIG_t cfg;
    ALT_AVALON_I2C_STATUS_CODE status;

    if (bus_hz == 0u) {
        return ALT_AVALON_I2C_BAD_ARG;
    }

    status = i2c_master_validate(ctx);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        return status;
    }

    alt_avalon_i2c_master_config_get(ctx->dev, &cfg);

    status = alt_avalon_i2c_master_config_speed_set(ctx->dev, &cfg, bus_hz);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        return status;
    }

    alt_avalon_i2c_master_config_set(ctx->dev, &cfg);
    ctx->bus_hz = bus_hz;

    return ALT_AVALON_I2C_SUCCESS;
}

int i2c_master_write(i2c_master_t *ctx, uint8_t addr7, const uint8_t *tx, uint32_t tx_len)
{
    int status;

    if (tx == NULL || tx_len == 0u) {
        return ALT_AVALON_I2C_BAD_ARG;
    }

    status = i2c_master_select_target(ctx, addr7);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        return status;
    }

    return alt_avalon_i2c_master_tx(ctx->dev,
                                    (const alt_u8 *)tx,
                                    (alt_u32)tx_len,
                                    ALT_AVALON_I2C_NO_INTERRUPTS);
}

int i2c_master_read(i2c_master_t *ctx, uint8_t addr7, uint8_t *rx, uint32_t rx_len)
{
    int status;

    if (rx == NULL || rx_len == 0u) {
        return ALT_AVALON_I2C_BAD_ARG;
    }

    status = i2c_master_select_target(ctx, addr7);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        return status;
    }

    return alt_avalon_i2c_master_rx(ctx->dev,
                                    (alt_u8 *)rx,
                                    (alt_u32)rx_len,
                                    ALT_AVALON_I2C_NO_INTERRUPTS);
}

int i2c_master_write_read(i2c_master_t *ctx,
                          uint8_t addr7,
                          const uint8_t *tx,
                          uint32_t tx_len,
                          uint8_t *rx,
                          uint32_t rx_len)
{
    int status;

    if (tx_len == 0u && rx_len == 0u) {
        return ALT_AVALON_I2C_BAD_ARG;
    }

    if (tx_len > 0u && tx == NULL) {
        return ALT_AVALON_I2C_BAD_ARG;
    }

    if (rx_len > 0u && rx == NULL) {
        return ALT_AVALON_I2C_BAD_ARG;
    }

    status = i2c_master_select_target(ctx, addr7);
    if (status != ALT_AVALON_I2C_SUCCESS) {
        return status;
    }

    if (tx_len == 0u) {
        return alt_avalon_i2c_master_rx(ctx->dev,
                                        (alt_u8 *)rx,
                                        (alt_u32)rx_len,
                                        ALT_AVALON_I2C_NO_INTERRUPTS);
    }

    if (rx_len == 0u) {
        return alt_avalon_i2c_master_tx(ctx->dev,
                                        (const alt_u8 *)tx,
                                        (alt_u32)tx_len,
                                        ALT_AVALON_I2C_NO_INTERRUPTS);
    }

    return alt_avalon_i2c_master_tx_rx(ctx->dev,
                                       (const alt_u8 *)tx,
                                       (alt_u32)tx_len,
                                       (alt_u8 *)rx,
                                       (alt_u32)rx_len,
                                       ALT_AVALON_I2C_NO_INTERRUPTS);
}

int i2c_master_write_reg8(i2c_master_t *ctx, uint8_t addr7, uint8_t reg, uint8_t value)
{
    uint8_t tx[2];

    tx[0] = reg;
    tx[1] = value;

    return i2c_master_write(ctx, addr7, tx, 2u);
}

int i2c_master_read_reg8(i2c_master_t *ctx, uint8_t addr7, uint8_t reg, uint8_t *value)
{
    return i2c_master_write_read(ctx, addr7, &reg, 1u, value, 1u);
}

const char *i2c_master_status_str(ALT_AVALON_I2C_STATUS_CODE status)
{
    switch (status) {
    case ALT_AVALON_I2C_SUCCESS:
        return "SUCCESS";
    case ALT_AVALON_I2C_ERROR:
        return "ERROR";
    case ALT_AVALON_I2C_TIMEOUT:
        return "TIMEOUT";
    case ALT_AVALON_I2C_BAD_ARG:
        return "BAD_ARG";
    case ALT_AVALON_I2C_RANGE:
        return "RANGE";
    case ALT_AVALON_I2C_NACK_ERR:
        return "NACK_ERR";
    case ALT_AVALON_I2C_ARB_LOST_ERR:
        return "ARB_LOST_ERR";
    case ALT_AVALON_I2C_BUSY:
        return "BUSY";
    default:
        return "UNKNOWN";
    }
}
