# AS5601

Header-only C++ driver for the AS5601 magnetic rotary encoder. Read the absolute angle over I²C or configure the sensor's quadrature output. The application supplies the I²C bus object so the same driver works across microcontrollers.

## Install

Add [`src/AS5601.h`](src/AS5601.h) to your project. Use an I²C bus class with single-byte and buffered `i2cMasterRead()` and `i2cMasterWrite()` methods. The examples use [TeensyI2C](https://github.com/BBlaise/TeensyI2C), [STM32I2C](https://github.com/BBlaise/STM32I2C), or [MSP432I2C](https://github.com/BBlaise/MSP432I2C).

## Usage

After initializing your board's I²C peripheral, pass the bus wrapper to the driver. For example, with an initialized `STM32I2C i2c` object:

```cpp
#include "AS5601.h"

AS5601<STM32I2C*> hall_sensor(&i2c);
float angle = hall_sensor.readAngle();  // Absolute angle in degrees.
```

The driver uses the sensor's default 7-bit I²C address, `0x36`.

## Examples

- [Teensy angle](examples/teensy/as5601_teensy.cpp) — Prints the angle over serial once per second on an `i2c_t3`-compatible Teensy.
- [STM32L476RG angle](examples/stm32/as5601_STM32L476RG.cpp) — Prints the angle over USART2 once per second.
- [MSP432 angle](examples/msp432/as5601_msp432.cpp) — Prints the angle to `stdout` once per second.
- [Teensy quadrature configuration](examples/teensy/configure_as5601.cpp) — Configures two sensors and prints one sensor's A/B count using the Encoder library. The current `setABN()` writes the full ABN register.
