MCP4921 DAC Driver for Zephyr RTOS
This repository contains a high-performance driver for the Microchip MCP4921 (12-bit Voltage Output DAC) designed specifically for the Zephyr RTOS environment. It utilizes the standard Zephyr DAC API, making it easy to integrate into any project.

🚀 Key Features
- Full API Compliance: Implements the drivers/dac.h interface. Switch hardware without changing your application code.

- Device Tree Integration: Fully configurable via .dts files (SPI bus, CS pin, Gain, and LDAC).

- Hardware LDAC Support: Supports the optional LDAC (Latch DAC) pin for synchronized multi-device updates or low-latency output.

- Robust Error Handling: Validates channel IDs, resolution settings, and voltage values to prevent buffer overflows or protocol errors.

🛠 Hardware Configuration (Devicetree)

To use this driver, add the following node to your board’s .overlay file:
```
&spi1 {
    status = "okay";
    cs-gpios = <&gpiob 12 GPIO_ACTIVE_LOW>;

    mcp4921_0: mcp4921@0 {
        compatible = "microchip,mcp4921";
        reg = <0>;
        spi-max-frequency = <8000000>; 
        ldac-gpios = <&gpiob 13 GPIO_ACTIVE_LOW>; // Optional
        dac-gain = <1>; // 1 for 1x, 2 for 2x gain
        status = "okay";
    };
};

```

💻 Usage Example

```
#include <zephyr/kernel.h>
#include <zephyr/drivers/dac.h>

const struct device *dac_dev = DEVICE_DT_GET(DT_NODELABEL(mcp4921_0));

void main(void) {
    struct dac_channel_cfg channel_cfg = {
        .channel_id  = 0,
        .resolution  = 12,
        .buffered    = true
    };

    if (!device_is_ready(dac_dev)) {
        return;
    }

    dac_channel_setup(dac_dev, &channel_cfg);

    while (1) {
        // Output approx. 50% of VREF (2048/4095)
        dac_write_value(dac_dev, 0, 2048);
        k_sleep(K_MSEC(1000));
    }
}

```
📦 Prerequisites
Ensure the following configs are enabled in your prj.conf:

```
CONFIG_SPI=y
CONFIG_DAC=y
CONFIG_GPIO=y
CONFIG_MCP4921=y

```
