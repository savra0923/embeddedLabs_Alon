# BME280 I²C Temperature Reader

This program reads the temperature from a BME280 sensor connected to a Raspberry Pi over I²C. It checks the sensor's chip ID, reads its factory temperature calibration values, starts a temperature measurement, and prints the compensated temperature in degrees Celsius.

## Hardware and software assumptions

- The target is a 64-bit ARM Linux system, such as the Raspberry Pi 5.
- The I²C bus is `/dev/i2c-1`.
- The BME280 I²C address is `0x76`.
- Linux I²C device support is enabled, and the user running the program can access `/dev/i2c-1`.
- The Buildroot AArch64 cross compiler is available as `aarch64-linux-gcc` (or the `CROSS_COMPILE` prefix can be overridden).

If `i2cdetect -y 1` shows the sensor at `0x77`, change `BME280_ADDR` in `i2c_BME280.c` from `0x76` to `0x77` and rebuild.

## Build

From this directory, run:

```sh
make clean all
```

The Makefile uses `aarch64-linux-gcc` by default and creates the ARM64 executable `i2c_BME280` in this directory. To use a cross compiler with another prefix:

```sh
make clean all CROSS_COMPILE=/path/to/toolchain/bin/aarch64-linux-
```

The resulting executable must be compatible with the target system's C library. Copy it to the Raspberry Pi, for example:

```sh
scp i2c_BME280 root@<pi-address>:/root/
```

## Run

On the Raspberry Pi:

```sh
./i2c_BME280
```

Example output:

```text
BME280 chip ID: 0x60
Temperature: 23.45 C
```

The measured temperature will vary. The program exits with an error if it cannot open the I²C device, communicate with the sensor, read its registers, or complete the measurement.

## What the program does

1. Opens `/dev/i2c-1` and selects the BME280 address.
2. Reads chip ID register `0xD0`; a BME280 should report `0x60`.
3. Reads the temperature calibration coefficients from registers `0x88–0x8D`.
4. Writes `0x21` to control register `0xF4` to start a forced temperature measurement with ×1 temperature oversampling.
5. Polls status register `0xF3` until the measurement finishes.
6. Reads the raw temperature from registers `0xFA–0xFC`, applies Bosch's integer compensation formula, and prints the result in °C.

## Clean build files

```sh
make clean
```
