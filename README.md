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
temperature after one second and then every five seconds. Each manufacturer
specific data payload is five bytes:

| Bytes | Meaning |
| --- | --- |
| 0–1 | `0xFF 0xFF` |
| 2 | Sensor type (`0x01`) |
| 3–4 | Signed temperature in hundredths of a degree Celsius, little-endian |

The `0xFF 0xFF` company identifier is a placeholder; use an assigned
Bluetooth SIG company identifier if one is required for your application.
