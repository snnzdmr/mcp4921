#include "mcp4921.h"
#include <zephyr/drivers/dac.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>

#define DT_DRV_COMPAT microchip_mcp4921

static int mcp4921_write_value(const struct device *dev, uint8_t channel, uint32_t value)
{
    const struct mcp4921_config *config = dev->config;
    struct mcp4921_data *data = dev->data;
    if (channel != 0) {
        return -EINVAL;
    }
    if (value > 4095) {
        return -EINVAL;
    }

    bool gain_bit = (config->gain == 1);
    bool shdn_bit = true; /* 1 = Active, 0 = Shutdown */
    
    /*  Control bits: [A/B][BUF][GA][SHDN]
    *   A/B: 0 for MCP4921
    */
    uint8_t control = (data->channel_id << 3) | 
                      (data->buffered << 2)   | 
                      (gain_bit << 1)         | 
                      shdn_bit;

    uint8_t tx_data[2];

    tx_data[0] = (control << 4) | ((value >> 8) & 0x0F);
    tx_data[1] = value & 0xFF; 

    struct spi_buf tx_buf = { .buf = tx_data, .len = 2 };
    struct spi_buf_set tx_bufs = { .buffers = &tx_buf, .count = 1 };

    int ret = spi_write_dt(&config->bus, &tx_bufs);
    if (ret != 0) {
        return ret;
    }

    if (config->ldac.port != NULL) {
        gpio_pin_set_dt(&config->ldac, 1);
        k_busy_wait(1);
        gpio_pin_set_dt(&config->ldac, 0);
    }

    return ret;
}

static int mcp4921_channel_setup(const struct device *dev,
				 const struct dac_channel_cfg *cfg)
{
	struct mcp4921_data *data = dev->data;
	if (cfg->channel_id != 0) {
		return -EINVAL;
	}
	if (cfg->resolution != 12) {
		return -ENOTSUP;
	}

	data->buffered   = cfg->buffered;
    data->resolution = cfg->resolution;
    data->channel_id = cfg->channel_id;

	return 0;
}

static const struct dac_driver_api mcp4921_driver_api = {
    .channel_setup = mcp4921_channel_setup,
    .write_value = mcp4921_write_value,
};

static int mcp4921_init(const struct device *dev)
{
    const struct mcp4921_config *config = dev->config;
    struct mcp4921_data *data = dev->data;

    if (!spi_is_ready_dt(&config->bus)) {
        return -ENODEV;
    }
    if (config->ldac.port != NULL) {
        if (!gpio_is_ready_dt(&config->ldac)) {
            return -ENODEV;
        }
        gpio_pin_configure_dt(&config->ldac, GPIO_OUTPUT_INACTIVE);
    }
    data->resolution = 12; 
    data->channel_id = 0; 
    data->buffered = true; 

    return 0;
}

#define MCP4921_INST(inst)                                                      \
    static struct mcp4921_data mcp4921_data_##inst;                             \
    static const struct mcp4921_config mcp4921_config_##inst = {                \
        .bus = SPI_DT_SPEC_INST_GET(inst, SPI_OP_MODE_MASTER |                  \
                                     SPI_WORD_SET(8) | SPI_TRANSFER_MSB, 0),    \
        .ldac = GPIO_DT_SPEC_INST_GET_OR(inst, ldac_gpios,{0}),                 \
        .gain = DT_INST_PROP(inst, dac_gain),                                   \
    };                                                                          \
                                                                                \
    DEVICE_DT_INST_DEFINE(inst, mcp4921_init, NULL, &mcp4921_data_##inst,       \
                          &mcp4921_config_##inst, POST_KERNEL,                  \
                          CONFIG_DAC_INIT_PRIORITY, &mcp4921_driver_api);

DT_INST_FOREACH_STATUS_OKAY(MCP4921_INST)