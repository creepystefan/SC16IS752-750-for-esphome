# SC16IS752-750-for-esphome
- only UART at moment
  
```yaml
external_components:
  - source: github://creepystefan/SC16IS752-750-for-esphome
    refresh: 0s
```
- I2C
```yaml
i2c:
  sda: 21
  scl: 22
  scan: true
  id: bus_i2c
  frequency: 800kHz
```

- SPI
```yaml
spi:
  sda: 21
  scl: 22
  scan: true
  id: bus_i2c
  frequency: 800kHz
```
