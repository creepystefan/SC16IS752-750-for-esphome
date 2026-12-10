# SC16IS752-750-for-esphome

```yaml
external_components:
  - source: github://creepystefan/SC16IS752-750-for-esphome
    refresh: 0s
  
spi:
  clk_pin: GPIO18
  mosi_pin: GPIO23
  miso_pin: GPIO19

sc16is752_spi:
  - id: sc16_spi_hub
    cs_pin: GPIO5
    crystal: 14745600
    uart:
      - id: uart_spi_0
        channel: 0
        baud_rate: 9600
        data_bizs: 8
        stop_bits: 1
        PARITY: NONE
      - id: uart_spi_1
        channel: 1
        baud_rate: 115200


```
