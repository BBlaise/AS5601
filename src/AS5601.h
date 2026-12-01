/*
 * AS5601.h
 *
 *  Created on: Jun 8, 2020
 *      Author: Bryan
 */

#ifndef AS5601_H_
#define AS5601_H_

#include <stdint.h>

struct as5601_options{
	uint8_t default_address = 0b0110110;// 0x36;

	// Registers Addresses
	uint8_t ZMCO = 0x00;
	uint8_t ZPOS_MSB = 0x01;
	uint8_t ZPOS_LSB = 0x02;
	uint8_t CONF_MSB = 0x07;
	uint8_t CONF_LSB = 0x08;
	uint8_t ABN  = 0x09;
	uint8_t PUSHTHR = 0x0A;
	uint8_t RAW_ANGLE_MSB = 0x0C;
	uint8_t RAW_ANGLE_LSB = 0x0D;
	uint8_t ANGLE_MSB = 0x0E;
	uint8_t ANGLE_LSB = 0x0F;
	uint8_t STATUS = 0x0B;
	uint8_t AGC = 0x1A;
	uint8_t MAGNITUDE_MSB = 0x1B;
	uint8_t MAGNITUDE_LSB = 0x1C;
	uint8_t BURN = 0xFF;

	// Commands
	uint8_t burn_angle = 0x80;
	uint8_t burn_setting = 0x40;

	// CONF Mapping
	uint8_t PM_NOM = 0b00;
	uint8_t PM_LPM1 = 0b01;
	uint8_t PM_LPM2 = 0b10;
	uint8_t PM_LPM3 = 0b11;
	uint8_t HYST_OFF = 0b00;
	uint8_t HYST_1LSB = 0b01;
	uint8_t HYST_2LSB = 0b10;
	uint8_t HYST_3LSB = 0b11;
	uint8_t SF_16x = 0b00;
	uint8_t SF_8x = 0b01;
	uint8_t SF_4x = 0b10;
	uint8_t SF_2x = 0b11;

	// ABN Mapping
	uint8_t ABN8 = 0b0000;
	uint8_t ABN16 = 0b001;
	uint8_t ABN32 = 0b0010;
	uint8_t ABN64 = 0b0011;
	uint8_t ABN128 = 0b100;
	uint8_t ABN256 = 0b101;
	uint8_t ABN512 = 0b110;
	uint8_t ABN1024 = 0b0111;
	uint8_t ABN2048 = 0b1111;
};
// Return the shared register map and settings.
inline as5601_options& as5601Options(){
    static as5601_options options{};
    return options;
}

static as5601_options& as5601 = as5601Options();

template <typename i2c_ptr> class AS5601{
public:
	// Constructors and Deconstructors
	AS5601();
	AS5601(i2c_ptr p_i2c_);
	virtual ~AS5601();

	i2c_ptr p_i2c;		// pointer to I2C bus object

	// Methods
    void setDeviceAddress(uint8_t device_address_);
    uint8_t readABN(void);
    void setABN(uint8_t ABN_pulses_);
    uint16_t readCONF(void);
    void setCONF(uint8_t SF_, uint8_t PM_, uint8_t HYST_);
    void setZPOS(void);
    void setHYST(uint8_t HYST_);
    float readAngle(void);
    float setZeroAngle(void);
    float readRawAngle(void);
    float readMagnitude(void);
    uint8_t readSTATUS(void);
    int isMagnetDetected(void);

    // Members
    bool zeroed;
    bool negate = false;
    float magnitude;
    float angle;
    float angle_adjusted;
    float raw_angle;
    float zero_angle;
    float resolution;
    int n_pulses;

    // Accessors
    uint8_t getDeviceAddress(void);
    float getResolution(void);
private:
    uint8_t device_address;

    uint16_t conf;
    uint8_t status;
    uint8_t SF;
    uint8_t PM;
    uint8_t HYST;
};

// Constructors and Deconstructors
// Set the default sensor address for construction without a bus argument.
template <typename i2c_ptr> AS5601<i2c_ptr>::AS5601(){
	device_address = as5601Options().default_address;
	magnitude = 0;
	angle = 0;
	zeroed = false;
}

// Attach the supplied I2C bus and start with an assumed eight pulses per turn.
template <typename i2c_ptr> AS5601<i2c_ptr>::AS5601(i2c_ptr p_i2c_){
	p_i2c = p_i2c_;
	device_address = as5601Options().default_address;
	magnitude = 0;
	angle = 0;
	zeroed = false;
	n_pulses = 8;
}

// Destroy the driver while leaving the caller's I2C bus in place.
template <typename i2c_ptr> AS5601<i2c_ptr>::~AS5601(){}

// Methods
// Set the address used for future I2C transactions.
template <typename i2c_ptr> void AS5601<i2c_ptr>::setDeviceAddress(uint8_t device_address_){
    device_address = device_address_;
}

// Read the quadrature configuration register.
template <typename i2c_ptr> uint8_t AS5601<i2c_ptr>::readABN(void){
	uint8_t rx_byte = p_i2c->i2cMasterRead(device_address, as5601Options().ABN);
	return rx_byte;
}

// Select the quadrature resolution and write its register encoding.
template <typename i2c_ptr> void AS5601<i2c_ptr>::setABN(uint8_t ABN_pulses){
    // The register stores a code, while n_pulses stores the corresponding count per turn.
    if(ABN_pulses == as5601Options().ABN8) n_pulses = 8;
    else if(ABN_pulses == as5601Options().ABN16) n_pulses = 16;
    else if(ABN_pulses == as5601Options().ABN32) n_pulses = 32;
    else if(ABN_pulses == as5601Options().ABN64) n_pulses = 64;
    else if(ABN_pulses == as5601Options().ABN128) n_pulses = 128;
    else if(ABN_pulses == as5601Options().ABN256) n_pulses = 256;
    else if(ABN_pulses == as5601Options().ABN512) n_pulses = 512;
    else if(ABN_pulses == as5601Options().ABN1024) n_pulses = 1024;
    else if(ABN_pulses == as5601Options().ABN2048) n_pulses = 2048;
    else{
        //puts("ERROR: Invalid resolution specification");
        ABN_pulses = as5601Options().ABN2048;
        n_pulses = 2048;
    }

    // Convert pulses per turn to degrees per pulse.
    resolution = 360.0/n_pulses;

    uint8_t tx_byte = ABN_pulses;
    p_i2c->i2cMasterWrite(device_address, as5601Options().ABN, tx_byte);
}

// Read both configuration bytes and combine them in register order.
template <typename i2c_ptr> uint16_t AS5601<i2c_ptr>::readCONF(void){
    uint8_t rx_bytes[2] = {};
    p_i2c->i2cMasterRead(device_address, as5601Options().CONF_MSB, rx_bytes, 2);

    conf = rx_bytes[0] << 8 | rx_bytes[1];
    return conf;
}

// Read the current configuration, apply the requested fields, and write both bytes.
template <typename i2c_ptr> void  AS5601<i2c_ptr>::setCONF(uint8_t SF_, uint8_t PM_, uint8_t HYST_){
    SF = SF_;
    PM = PM_;
    HYST = HYST_;

    uint8_t tx_bytes[2] = {0, 0};
    conf = readCONF();
    // Split the current configuration into the two bytes used by the sensor.
    tx_bytes[0] = (conf >> 8) & 0x00FF;
    tx_bytes[1] = conf & 0x00FF;
    tx_bytes[0] &= ~0b11;
    tx_bytes[0] |= SF;
    tx_bytes[1] &= ~0b11;                 // Clear PM bits
    tx_bytes[1] |= PM;
    // This mask retains the existing HYST bits and clears the other low-byte bits.
    tx_bytes[1] &= 0b11 << 2;
    tx_bytes[1] |= HYST << 2;

    p_i2c->i2cMasterWrite(device_address, as5601Options().CONF_MSB, tx_bytes, 2);
}

// Reserve an entry point for setting the sensor's hardware zero.
template <typename i2c_ptr> void AS5601<i2c_ptr>::setZPOS(void){
}

// Cache the requested hysteresis and read back the current configuration.
template <typename i2c_ptr> void AS5601<i2c_ptr>::setHYST(uint8_t HYST_){
    HYST = HYST_;

    conf = readCONF();
}

// Read the magnitude register and scale the count to the 30–90 range.
template <typename i2c_ptr> float AS5601<i2c_ptr>::readMagnitude(void){
    uint8_t rx_bytes[2] = {0, 0};

    p_i2c->i2cMasterRead(device_address, as5601Options().MAGNITUDE_MSB, rx_bytes, 2);

    int mag = rx_bytes[0] << 8 | rx_bytes[1];
    int mag_min = 30;
    int mag_max = 90;
    magnitude = (float)(mag_max - mag_min) * mag / 4096 + mag_min;

    return magnitude;
}

// Read the processed angle in degrees, then apply the software offset and direction.
template <typename i2c_ptr> float AS5601<i2c_ptr>::readAngle(void){
    uint8_t rx_bytes[2] = {0, 0};

    p_i2c->i2cMasterRead(device_address, as5601Options().ANGLE_MSB, rx_bytes, 2);

    uint16_t ang = rx_bytes[0] << 8 | rx_bytes[1];
    // Convert the 4096 counts per revolution to degrees.
    angle = (float)(360) * ang / 4096;
    if(zeroed == true) angle = angle - zero_angle;// adjust before negation

    if(negate == true) angle = -angle;
    //if(zeroed == true) angle = angle - zero_angle; // adjust after negation

    return angle;
}

// Capture the processed angle in degrees as the software zero reference.
template <typename i2c_ptr> float AS5601<i2c_ptr>::setZeroAngle(void){
    uint8_t rx_bytes[2] = {0, 0};

    p_i2c->i2cMasterRead(device_address, as5601Options().ANGLE_MSB, rx_bytes, 2);

    uint16_t ang = rx_bytes[0] << 8 | rx_bytes[1];
    zero_angle = (float)(360) * ang / 4096;

    return zero_angle;
}

// Read the raw angle in degrees and apply the direction setting.
template <typename i2c_ptr> float AS5601<i2c_ptr>::readRawAngle(void){
    uint8_t rx_bytes[2] = {0, 0};

    p_i2c->i2cMasterRead(device_address, as5601Options().RAW_ANGLE_MSB, rx_bytes, 2);

    uint16_t raw_ang = rx_bytes[0] << 8 | rx_bytes[1];
    raw_angle = (float)(360) * raw_ang / 4096;

    if(negate == true) raw_angle = -raw_angle;

    return raw_angle;
}

// Read and cache the magnet status register.
template <typename i2c_ptr> uint8_t AS5601<i2c_ptr>::readSTATUS(void){
    status = p_i2c->i2cMasterRead(device_address, as5601Options().STATUS);

    return status;
}

// Classify the magnetic field as weak or absent (-1), in range (0), or strong (1).
template <typename i2c_ptr> int AS5601<i2c_ptr>::isMagnetDetected(void){
    int field_strength = -1;
    status = readSTATUS();

    // Check magnet detection first, then let the weak or strong flag override it.
    if((status >> 5) & 1){
        field_strength = 0;		// magnet in appropriate range
    }

    if((status >> 4) & 1){
    	field_strength = -1;		// magnetic field too weak
    }

    if((status >> 3) & 1){
        field_strength = 1;		// magnetic field too strong
    }

    return field_strength;
}

// Return the address used for I2C transactions.
template <typename i2c_ptr> uint8_t AS5601<i2c_ptr>::getDeviceAddress(void){
    return device_address;
}

// Return the cached quadrature resolution in degrees per pulse.
template <typename i2c_ptr> float AS5601<i2c_ptr>::getResolution(void){
    return resolution;
}

#endif /* AS5601_H_ */
