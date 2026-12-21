# SC16IS752-750-for-esphome
- nearly the same as Weikai Component
# implemented
- EFCR Mode, RS485 9-bit Data Mode
- ONLY Auto Direction
# not implemented
- Modem Mode (too slow), ESP32 direct is faster
- IRQ 

- ![entity](picture/sc16is752pinout.jpg "entity")
```yaml
external_components:
  - source: github://creepystefan/SC16IS752-750-for-esphome
    refresh: 0s
```
- 750
```yaml
sc16is750_i2c: #WITHOUT channel: option, allways 0
sc16is750_spi: #WITHOUT channel: option, allways 0

```
- Pin Mode GPIO`s 0 - 7
```yaml
binary_sensor:
  - platform: gpio
    name: "SC16IS Input 0"
    pin:
      sc16is752_spi: sc16is_spi_hub #or sc16is752_i2c
      number: 0
      mode:
        input: true

switch:
  - platform: gpio
    name: "SC16IS SPI Output 1"
    pin:
      sc16is752_spi: sc16is_spi_hub #or sc16is752_i2c
      number: 1
      mode:
        output: true
```
- I2C
```yaml
i2c:
  sda: 21
  scl: 22
  scan: true
  id: bus_i2c
  frequency: 800kHz

sc16is752_i2c:
  - id: sc16_i2c_hub
    address: 0x48     #Optional, default: 0x48
    crystal: 14745600 #Optional, default: 14745600
    uart:
      - id: uart_i2c_0
        channel: 0
        baud_rate: 9600
        data_bits: 8   # 5,6,7,8 ; default:8
        stop_bits: 1   # 1,2   ; at data_bits 5 and stop_bits:2 -> stop_bits are 1,5
        parity: NONE   # NONE, EVEN, ODD
      - id: uart_i2c_1
        channel: 1
        baud_rate: 115200
```

- SPI
```yaml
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
        data_bits: 8
        stop_bits: 1
        parity: NONE
      - id: uart_spi_1
        channel: 1
        baud_rate: 115200
```
EFCR RS485 9 Bit Mode

```yaml
sc16is752_spi:
  - id: sc16_spi_hub
    cs_pin: GPIO5
    crystal: 14745600
    uart:
      - id: uart_spi_0_efcr
        channel: 0
        baud_rate: 9600
        efcr_mode: true        
        
# in Action 
- uart.write:
    id: uart_spi_0_efcr
    data: [0x01, 0x03, 0x00, 0x55]

#0x01, 0x03 : address 0x03
#0x00, 0x55 : data 0x55
```
