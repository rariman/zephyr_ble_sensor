# Zephyr BLE Sensor

A Zephyr application for the nRF54L15 DK. It reads ambient temperature from
the configured Bosch BME280-compatible I2C sensor and advertises the reading
in non-connectable Bluetooth LE advertisements.

## Hardware configuration

The overlay `nrf54l15dk_nrf54l15_cpuapp.overlay` enables I2C controller
`i2c21` and configures the sensor at address `0x76`:

| Signal | nRF54L15 DK pin |
| --- | --- |
| SDA | P1.12 |
| SCL | P1.11 |

The bus uses standard-mode I2C (100 kHz). The sensor node uses the
`bosch,bme280` devicetree compatible, and `prj.conf` enables the I2C, sensor,
and BME280 driver support.

## Build and flash

Run these commands from the application directory in an initialized
nRF Connect SDK environment:

```sh
west build -b nrf54l15dk/nrf54l15/cpuapp --sysbuild -d build_54dk
west flash -d build_54dk
```

The build automatically applies the board-specific overlay.

## BLE advertisement data

The device advertises with the name `Test beacon`. The application samples
temperature after one second and then every five seconds. The service data
contains the 128-bit UUID `7639a585-9cf8-441f-b88b-ff4935980e71`, followed by
application data:

| Bytes | Meaning |
| --- | --- |
| 0–15 | 128-bit service UUID in Bluetooth little-endian byte order |
| 16 | Sensor type (`0x01`) |
| 17–18 | Signed temperature in hundredths of a degree Celsius, little-endian |
