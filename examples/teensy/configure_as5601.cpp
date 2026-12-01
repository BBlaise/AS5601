// Configure the quadrature resolution of two AS5601 sensors on separate I2C buses.
// The serial monitor displays the second sensor's quadrature count every 250 ms.

// Teensy/Arduino Libraries
#include "Arduino.h"

#include "i2c_t3.h"

// C/C++ Libraries

// Custom Teensy Libraries
#include "TeensyI2C.h"

// Project Specific Libraries
#include "AS5601.h"			// hall effect sensor library
#include "Encoder.h"
// #include "odrive_controller.h"

// Function Prototypes
void timer0ISR(void);

// Pin Assignments
const int led_pin = 13;
const int encoder0A_pin = 5;		// A channel of AS5601 encoder0 (master)
const int encoder0B_pin = 6;		// B channel of AS5601 encoder0 (master)
const int encoder1A_pin = 7;		// A channel of AS5601 encoder1 (slave)
const int encoder1B_pin = 8;		// B channel of AS5601 encoder1 (slave)

// Objects
IntervalTimer timer0;
uint32_t timer0_period = 250;		// timer period [ms]
TeensyI2C i2c0(&Wire);
TeensyI2C i2c1(&Wire1);								// i2c bus for slave readings
AS5601 <TeensyI2C*> hall_sensor0(&i2c0);
AS5601 <TeensyI2C*> hall_sensor1(&i2c1);			// hall sensor for master
Encoder encoder0(encoder0A_pin, encoder0B_pin);	// knob encoder
Encoder encoder1(encoder1A_pin, encoder1B_pin);	// knob encoder

// Global Variables
float master_cpr = 0;
volatile int master_count = 0;
volatile float master_angle = 0;

float slave_cpr = 0;
volatile int slave_count = 0;
volatile float slave_angle = 0;

// Runtime Edits
//bool configure0 = true;
bool configure0 = true;
bool configure1 = true;

// Start both I2C buses, configure the encoders, and start periodic sampling.
void setup(){
	Wire.begin(I2C_MASTER, 0x00, I2C_PINS_18_19, I2C_PULLUP_EXT, 100000); // SCL = 19, SDA = 18, 100 kHz
	Wire1.begin(I2C_MASTER, 0x00, I2C_PINS_37_38, I2C_PULLUP_EXT, 100000); // SCL = 37, SDA = 38, 100kHz

	// Connect to Serial Monitor
	Serial.begin(115200);
	while(!Serial);

	Serial1.begin(115200);
	while(!Serial1);

	// odriveClearErrors();

	// Configure Master Hall Sensor/Encoder (AS5601)
	if (configure0 == true){
		hall_sensor0.setABN(as5601.ABN1024);
		//Serial.println(hall_sensor0.readMagnitude());
	}
	master_cpr = hall_sensor0.n_pulses;
	encoder0.write(0);

	// Configure Slave Hall Sensor/Encoder (AS5601)
	if (configure1 == true){
		hall_sensor1.setABN(as5601.ABN512);
		//Serial.println(hall_sensor1.readMagnitude());
	}
	slave_cpr = hall_sensor1.n_pulses;
	encoder1.write(0);						// reset

	// odriveWriteState(0, 3);
	// Serial.println("odrive calibrated");

	// Configure and Activate Timers
	timer0.priority(100);
	timer0.begin(timer0ISR, timer0_period*1000);  // IntervalTimer takes microseconds.
}

// Sampling runs from the interval timer.
void loop(){}

// Update the enabled quadrature counts and print the second sensor's count.
void timer0ISR(void){
	//blinkLED(led_pin, 150);

	if(configure0 == true){
		master_count = encoder0.read();
		//master_angle = master_count * 360 / master_cpr;
		//Serial.println(master_count);
	}

	if(configure1 == true){
		slave_count = encoder1.read();
		//slave_angle = slave_count * 360 / hall_sensor0.n_pulses;
		Serial.println(slave_count);
	}
}

// Pulse the debug LED for on_time milliseconds.
void blinkLED(int led_pin_, int on_time){
	digitalWrite(led_pin_, HIGH);
	delay(on_time);
	digitalWrite(led_pin_, LOW);
}
