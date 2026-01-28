#ifndef ZEPHYR_DRIVERS_DAC_MCP4921_H_
#define ZEPHYR_DRIVERS_DAC_MCP4921_H_

#include <zephyr/drivers/spi.h>



struct mcp4921_config {
    struct spi_dt_spec bus;     
    struct gpio_dt_spec ldac;  
    uint8_t gain;
};
struct mcp4921_data {
    uint8_t resolution;
    uint8_t channel_id;
    bool buffered;
};
#endif