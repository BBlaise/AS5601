// Read the AS5601 once per second and print the angle in degrees at 115200 baud.
// Use an i2c_t3-compatible Teensy with SCL on pin 19 and SDA on pin 18.

#include "Arduino.h"
#include "i2c_t3.h"

#include "TeensyI2C.h"
#include "AS5601.h"

TeensyI2C i2c0(&Wire);
AS5601<TeensyI2C*> hall_sensor(&i2c0);

// Start I2C at 100 kHz and open the serial output.
void setup(){
    Wire.begin(I2C_MASTER, 0x00, I2C_PINS_18_19, I2C_PULLUP_EXT, 100000);
    delay(100);
    Serial.begin(115200);
}

// Print an angle reading and wait one second before sampling again.
void loop(){
    float angle = hall_sensor.readAngle();
    Serial.println(angle);
    delay(1000);
}
